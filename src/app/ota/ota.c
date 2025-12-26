/**
 * @file ota.c
 * @brief OTA Update Handler Implementation
 */

#include "ota.h"
#include "stm32f4xx.h"
#include "storage/storage.h"
#include <string.h>
#include <stdio.h>

/* Global OTA State */
ota_state_t g_OtaState = {0};

/* ============ Private Functions ============ */

/**
 * @brief Calculate CRC32
 */
static uint32_t ota_calc_crc32(const uint8_t *data, uint32_t len)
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
 * @brief Unlock Flash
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
 * @brief Wait for Flash operation
 */
static void flash_wait(void)
{
    while (FLASH->SR & FLASH_SR_BSY) { __NOP(); }
}

/**
 * @brief Erase Flash sector by number
 */
static int flash_erase_sector(uint8_t sector)
{
    flash_wait();
    
    /* Check for errors */
    if (FLASH->SR & (FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR))
    {
        FLASH->SR = FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR;
    }
    
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1; /* 32-bit */
    FLASH->CR &= ~FLASH_CR_SNB;
    FLASH->CR |= (sector << FLASH_CR_SNB_Pos);
    FLASH->CR |= FLASH_CR_SER;
    FLASH->CR |= FLASH_CR_STRT;
    
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_SER;
    
    return 0;
}

/**
 * @brief Program Flash word
 */
static int flash_program_word(uint32_t addr, uint32_t data)
{
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_PSIZE;
    FLASH->CR |= FLASH_CR_PSIZE_1;
    FLASH->CR |= FLASH_CR_PG;
    
    *(volatile uint32_t *)addr = data;
    
    flash_wait();
    
    FLASH->CR &= ~FLASH_CR_PG;
    
    /* Verify */
    if (*(volatile uint32_t *)addr != data)
    {
        return -1;
    }
    
    return 0;
}

/**
 * @brief Write OTA metadata to Flash
 */
static int write_metadata(ota_metadata_t *meta)
{
    flash_unlock();
    
    /* Erase metadata sector (Sector 8) */
    flash_erase_sector(8);
    
    /* Write metadata word by word */
    uint32_t *src = (uint32_t *)meta;
    uint32_t dst = OTA_META_ADDR;
    
    for (uint32_t i = 0; i < sizeof(ota_metadata_t) / 4; i++)
    {
        flash_program_word(dst + i * 4, src[i]);
    }
    
    flash_lock();
    
    return 0;
}

/* ============ Public API ============ */

/**
 * @brief Erase App Slot B (Sectors 6-7)
 */
int ota_erase_slot_b(void)
{
    printf("[OTA] Erasing Slot B...\r\n");
    g_OtaState.status = OTA_STATUS_BUSY;
    
    flash_unlock();
    
    /* Erase Sector 6 (128KB) */
    flash_erase_sector(6);
    printf("[OTA] Sector 6 erased\r\n");
    
    /* Erase Sector 7 (128KB) */
    flash_erase_sector(7);
    printf("[OTA] Sector 7 erased\r\n");
    
    flash_lock();
    
    /* Reset state */
    g_OtaState.write_addr = APP_B_ADDR;
    g_OtaState.bytes_written = 0;
    g_OtaState.status = OTA_STATUS_OK;
    
    printf("[OTA] Slot B ready for firmware\r\n");
    return 0;
}

/**
 * @brief Write data to Slot B
 */
int ota_write_data(uint32_t addr, const uint8_t *data, uint16_t len)
{
    /* Validate address range */
    if (addr < APP_B_ADDR || addr + len > APP_B_ADDR + APP_B_SIZE)
    {
        printf("[OTA] Write addr out of range: 0x%08X\r\n", (unsigned int)addr);
        return -1;
    }
    
    g_OtaState.status = OTA_STATUS_BUSY;
    
    flash_unlock();
    
    /* Write 4 bytes at a time */
    for (uint16_t i = 0; i < len; i += 4)
    {
        uint32_t word = 0xFFFFFFFF;
        uint16_t copy_len = (len - i >= 4) ? 4 : (len - i);
        memcpy(&word, &data[i], copy_len);
        
        if (flash_program_word(addr + i, word) != 0)
        {
            flash_lock();
            g_OtaState.status = OTA_STATUS_ERROR;
            return -1;
        }
    }
    
    flash_lock();
    
    g_OtaState.bytes_written += len;
    g_OtaState.status = OTA_STATUS_OK;
    
    return 0;
}

/**
 * @brief Verify firmware and set OTA pending flag
 */
int ota_verify_and_prepare(uint32_t size, uint32_t crc)
{
    printf("[OTA] Verifying firmware: size=%u, crc=0x%08X\r\n", (unsigned int)size, (unsigned int)crc);
    g_OtaState.status = OTA_STATUS_BUSY;
    
    /* Calculate CRC of Slot B */
    uint32_t calc_crc = ota_calc_crc32((const uint8_t *)APP_B_ADDR, size);
    
    if (calc_crc != crc)
    {
        printf("[OTA] CRC mismatch: expected 0x%08X, got 0x%08X\r\n", 
               (unsigned int)crc, (unsigned int)calc_crc);
        g_OtaState.status = OTA_STATUS_ERROR;
        return -1;
    }
    
    printf("[OTA] CRC OK, writing metadata...\r\n");
    
    /* Write OTA metadata */
    ota_metadata_t meta = {
        .magic = OTA_MAGIC,
        .flags = OTA_FLAG_PENDING | OTA_FLAG_VALID,
        .app_size = size,
        .app_crc = crc,
        .version = 0,
        .reserved = {0, 0, 0}
    };
    
    write_metadata(&meta);
    
    g_OtaState.status = OTA_STATUS_OK;
    printf("[OTA] Ready for reboot\r\n");
    
    return 0;
}

/**
 * @brief Trigger system reboot
 */
void ota_reboot(void)
{
    printf("[OTA] Rebooting...\r\n");
    
    /* Delay for UART flush */
    for (volatile int i = 0; i < 1000000; i++) { __NOP(); }
    
    /* Trigger system reset */
    NVIC_SystemReset();
}
