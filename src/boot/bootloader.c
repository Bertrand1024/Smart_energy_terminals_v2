/**
 * @file bootloader.c
 * @brief Minimal OTA Bootloader for STM32F407ZGT6
 * 
 * This bootloader:
 * 1. Checks OTA metadata for pending update
 * 2. If pending, verifies CRC32 of App Slot B
 * 3. If valid, copies Slot B to Slot A
 * 4. Clears OTA flags
 * 5. Jumps to App A
 */

#include "boot_config.h"
#include "stm32f4xx.h"
#include <string.h>

/* ============ Private Functions ============ */

/**
 * @brief Calculate CRC32 (Software implementation)
 */
uint32_t boot_calc_crc32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFF;
    
    for (uint32_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (int j = 0; j < 8; j++)
        {
            if (crc & 1)
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            else
                crc >>= 1;
        }
    }
    
    return ~crc;
}

/**
 * @brief Jump to application
 */
void boot_jump_to_app(uint32_t app_addr)
{
    /* Get stack pointer and reset handler from app vector table */
    uint32_t app_sp = *(volatile uint32_t *)app_addr;
    uint32_t app_reset = *(volatile uint32_t *)(app_addr + 4);
    
    /* Sanity check: SP should be in RAM range */
    if ((app_sp & 0x2FF00000) != 0x20000000)
    {
        /* Invalid app, stay in bootloader */
        while (1) { __NOP(); }
    }
    
    /* Disable interrupts */
    __disable_irq();
    
    /* Set vector table offset */
    SCB->VTOR = app_addr;
    
    /* Set stack pointer */
    __set_MSP(app_sp);
    
    /* Jump to app reset handler */
    void (*app_entry)(void) = (void (*)(void))app_reset;
    app_entry();
    
    /* Should never reach here */
    while (1) { __NOP(); }
}

/**
 * @brief Verify application CRC32
 */
int boot_verify_app(uint32_t addr, uint32_t size, uint32_t expected_crc)
{
    uint32_t calc_crc = boot_calc_crc32((const uint8_t *)addr, size);
    return (calc_crc == expected_crc) ? 1 : 0;
}

/**
 * @brief Unlock Flash for programming
 */
static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK)
    {
        FLASH->KEYR = 0x45670123;
        FLASH->KEYR = 0xCDEF89AB;
    }
}

/**
 * @brief Lock Flash
 */
static void flash_lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

/**
 * @brief Wait for Flash operation to complete
 */
static void flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) { __NOP(); }
}

/**
 * @brief Erase Flash sector
 */
static void flash_erase_sector(uint8_t sector)
{
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1; /* 32-bit parallelism */
    FLASH->CR &= ~FLASH_CR_SNB;
    FLASH->CR |= (sector << FLASH_CR_SNB_Pos);
    FLASH->CR |= FLASH_CR_SER;
    FLASH->CR |= FLASH_CR_STRT;
    
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_SER;
}

/**
 * @brief Program Flash word (32-bit)
 */
static void flash_program_word(uint32_t addr, uint32_t data)
{
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1; /* 32-bit */
    FLASH->CR |= FLASH_CR_PG;
    
    *(volatile uint32_t *)addr = data;
    
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_PG;
}

/**
 * @brief Copy App from Slot B to Slot A
 */
void boot_copy_app(uint32_t src, uint32_t dst, uint32_t size)
{
    flash_unlock();
    
    /* Erase Sectors 1-5 (App A) */
    for (uint8_t s = 1; s <= 5; s++)
    {
        flash_erase_sector(s);
    }
    
    /* Copy data word by word */
    for (uint32_t i = 0; i < size; i += 4)
    {
        uint32_t word = *(volatile uint32_t *)(src + i);
        flash_program_word(dst + i, word);
    }
    
    flash_lock();
}

/**
 * @brief Erase OTA metadata sector
 */
void boot_erase_metadata(void)
{
    flash_unlock();
    flash_erase_sector(8); /* Sector 8 = OTA_META_ADDR */
    flash_lock();
}

/**
 * @brief Read OTA metadata
 */
static void read_metadata(ota_metadata_t *meta)
{
    memcpy(meta, (const void *)OTA_META_ADDR, sizeof(ota_metadata_t));
}

/* ============ Main Bootloader Entry ============ */

int main(void)
{
    /* Minimal system init */
    SystemInit();
    
    /* Read OTA metadata */
    ota_metadata_t meta;
    read_metadata(&meta);
    
    /* Check if OTA update is pending */
    if (meta.magic == OTA_MAGIC && (meta.flags & OTA_FLAG_PENDING))
    {
        /* Verify App B CRC */
        if (boot_verify_app(APP_B_ADDR, meta.app_size, meta.app_crc))
        {
            /* Copy App B -> App A */
            boot_copy_app(APP_B_ADDR, APP_A_ADDR, meta.app_size);
            
            /* Clear metadata */
            boot_erase_metadata();
        }
        else
        {
            /* CRC failed, clear metadata and boot old app */
            boot_erase_metadata();
        }
    }
    
    /* Jump to App A */
    boot_jump_to_app(APP_A_ADDR);
    
    /* Should never reach here */
    return 0;
}
