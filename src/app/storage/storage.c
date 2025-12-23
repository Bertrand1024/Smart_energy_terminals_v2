#include "storage/storage.h"
#include "w25q128/w25q128.h"
#include <string.h>
#include <stdio.h>

sys_param_t g_SysParam;

/* Default Parameters */
static const sys_param_t default_param = {
    .magic = STORAGE_MAGIC,
    .relay_state = 0,         /* Default OFF */
    .protection_curr = 20.0f, /* Default 20A */
    .auto_reclose = 0,        /* Default Disabled */
    .last_energy = 0.0f,
    .history_head = 0,
    .reserved = 0,
    .crc = 0
};

/**
 * @brief Calculate simple checksum
 */
static uint32_t storage_calc_crc(sys_param_t *param)
{
    uint32_t sum = 0;
    uint8_t *p = (uint8_t*)param;
    /* Sum everything except last 4 bytes (CRC itself) */
    for (int i = 0; i < sizeof(sys_param_t) - 4; i++)
    {
        sum += p[i];
    }
    return sum;
}

/**
 * @brief Initialize Storage
 *        Load parameters from Flash. If invalid, load defaults and save.
 */
void storage_init(void)
{
    printf("[Storage] Initializing...\r\n");
    storage_load_param();
    
    if (g_SysParam.magic != STORAGE_MAGIC)
    {
        printf("[Storage] Invalid Magic (0x%X). Factory Resetting...\r\n", g_SysParam.magic);
        
        /* 1. Restore Defaults to RAM */
        memcpy(&g_SysParam, &default_param, sizeof(sys_param_t));
        
        /* 2. Erase All Persistent Sectors to ensure clean state */
        /* Sector 0 is handled by `storage_save_param` overwriting it, but explicitly: */
        /* Sector 3 (Backup): Must erase so we don't restore old PVD data */
        W25Q128_EraseSector(ADDR_BACKUP / 4096);
        /* Sector 1-2 (History): Erase for clean history */
        W25Q128_EraseSector(ADDR_HIST_DATA / 4096);
        W25Q128_EraseSector((ADDR_HIST_DATA / 4096) + 1);
        
        printf("[Storage] All Data Cleared (Params, History, Backup).\r\n");
        
        /* 3. Save Defaults */
        storage_save_param();
    }
    else
    {
        uint32_t cal_crc = storage_calc_crc(&g_SysParam);
        if (cal_crc != g_SysParam.crc)
        {
             printf("[Storage] CRC Mismatch! Restoring Defaults...\r\n");
             memcpy(&g_SysParam, &default_param, sizeof(sys_param_t));
             storage_save_param();
        }
        else
        {
            printf("[Storage] Parameters Loaded:\r\n");
            printf("  Relay: %d\r\n", g_SysParam.relay_state);
            printf("  Prot : %.2f A\r\n", g_SysParam.protection_curr);
            printf("  Auto : %d\r\n", g_SysParam.auto_reclose);
        }
    }
    
    /* 2. Check Emergency Backup (Sector 2) */
    /* Strategy: PVD writes float to 0x002000 WITHOUT Erase. */
    float backup_energy = 0.0f;
    W25Q128_Read((uint8_t*)&backup_energy, ADDR_BACKUP, 4);
    
    /* Check if valid float (Not NaN/Inf and reasonable range, e.g. < 1e9) */
    /* 0xFFFFFFFF as float is NaN. */
    if (backup_energy > 0.01f && backup_energy < 1000000.0f)
    {
        /* Restore unless we have newer data? No, this IS the newest. */
        /* Update SysParam's last_energy too for consistency */
        g_SysParam.last_energy = backup_energy;
        printf("[Storage] Found Emergency Backup: %.4f Wh. Restoring...\r\n", backup_energy);
    }
    else
    {
        printf("[Storage] No Valid Emergency Backup (%.4f)\r\n", backup_energy);
    }
    
    /* 3. Prepare Emergency Sector (Erase NOW so it is ready for PVD) */
    /* This takes ~45ms, safe to do at startup */
    W25Q128_EraseSector(ADDR_BACKUP / 4096);
    printf("[Storage] Emergency Sector Erased (Ready for PVD)\r\n");
}

/**
 * @brief Save Parameters to Flash (Sector 0)
 */
void storage_save_param(void)
{
    g_SysParam.magic = STORAGE_MAGIC;
    g_SysParam.crc = storage_calc_crc(&g_SysParam);
    
    /* Erase Sector 0 and Write */
    /* Note: W25Q128_Write in our driver handles Sector Erase if aligned/needed, 
       but for critical config it's safer to explicitly erase or trust the driver's read-modify-write logic.
       Our W25Q128_Write implements R-M-W logic if not aligned 4K, or erase if aligned.
       Since we write to 0x000000, it SHOULD erase the first sector. 
       However, sys_param_t is small (< 256 bytes).
       Let's trust W25Q128_Write implementation we ported.
    */
    W25Q128_Write((uint8_t*)&g_SysParam, ADDR_SYS_PARAM, sizeof(sys_param_t));
    printf("[Storage] Parameters Saved.\r\n");
}

/**
 * @brief Load Parameters from Flash
 */
void storage_load_param(void)
{
    W25Q128_Read((uint8_t*)&g_SysParam, ADDR_SYS_PARAM, sizeof(sys_param_t));
}

/**
 * @brief Critical Backup for Power Fail
 *        Updates local energy and forces immediate save.
 * @param energy: Current accumulated energy
 */
void storage_backup_energy(float energy)
{
    g_SysParam.last_energy = energy;
    storage_save_param();
}

/**
 * @brief Emergency Save (Fast, No Erase)
 *        Writes 4 bytes to 0x002000. Takes <1ms.
 */
void storage_emergency_save(float energy)
{
    /* Directly write to ADDR_BACKUP. Sector MUST be pre-erased (done in init) */
    /* WriteNoCheck handles PageProgram */
    W25Q128_WriteNoCheck((uint8_t*)&energy, ADDR_BACKUP, 4);
}

/**
 * @brief Write History Record (Circular Buffer)
 *        Sector 1..15 are used for history (Total 15 Sectors = 15*4096 = 61440 bytes).
 *        Record Size = 8 bytes.
 *        Capacity = 7680 records.
 *        30 days * 24 hours = 720 records. Plenty of space.
 *        We will use Sector 1 (0x001000) simply for now.
 *        Sector 1 Size = 4096 / 8 = 512 records. (Wait, need more for 720).
 *        Let's use Sector 1 and 2 (0x001000 - 0x002FFF). Total 8192 bytes = 1024 records.
 */
#define HIST_START_ADDR  0x001000
#define HIST_MAX_RECORDS 720 
#define HIST_RECORD_SZ   sizeof(energy_record_t)

/* Simple static index for demo purposes. Ideally saved in SysParam or searched at startup. */
/* static uint16_t head_index = 0; */ /* Removed in favor of g_SysParam.history_head */

void storage_write_history(float energy, uint32_t timestamp)
{
    energy_record_t record;
    record.timestamp = timestamp;
    record.energy_val = energy;
    
    /* Calculate Address */
    uint32_t addr = HIST_START_ADDR + (g_SysParam.history_head * HIST_RECORD_SZ);
    
    /* Write Record */
    W25Q128_Write((uint8_t*)&record, addr, HIST_RECORD_SZ);
    
    printf("[Storage] History Saved @ %d: Time=%u, E=%.4f\r\n", g_SysParam.history_head, timestamp, energy);
    
    /* Increment and Wrap */
    g_SysParam.history_head++;
    if (g_SysParam.history_head >= HIST_MAX_RECORDS)
    {
        g_SysParam.history_head = 0;
    }
    
    /* Save updated head index */
    storage_save_param();
}

uint16_t storage_read_history(energy_record_t *buffer, uint16_t count)
{
    /* Read 'count' records starting from 0 (Simplification) */
    /* Ideally read from tail to head. For now, dump physical order */
    if (count > HIST_MAX_RECORDS) count = HIST_MAX_RECORDS;
    
    W25Q128_Read((uint8_t*)buffer, HIST_START_ADDR, count * HIST_RECORD_SZ);
    return count;
}
