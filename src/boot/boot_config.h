/**
 * @file boot_config.h
 * @brief OTA Bootloader Configuration for STM32F407ZGT6
 * 
 * Flash Layout (1MB):
 *   Sector 0  (16KB)  0x08000000 - Bootloader
 *   Sector 1-5 (240KB) 0x08004000 - App Slot A (Main)
 *   Sector 6-7 (256KB) 0x08040000 - App Slot B (Update)
 *   Sector 8  (128KB) 0x08080000 - OTA Metadata
 */

#ifndef BOOT_CONFIG_H
#define BOOT_CONFIG_H

#include <stdint.h>

/* ============ Flash Partition Addresses ============ */
#define BOOT_ADDR           0x08000000  /* Bootloader (16KB, Sector 0) */
#define APP_A_ADDR          0x08004000  /* Main App (240KB, Sector 1-5) */
#define APP_B_ADDR          0x08040000  /* Update Slot (256KB, Sector 6-7) */
#define OTA_META_ADDR       0x08080000  /* OTA Metadata (128KB, Sector 8) */

#define APP_A_SIZE          (240 * 1024)
#define APP_B_SIZE          (256 * 1024)
#define OTA_META_SIZE       (128 * 1024)

/* ============ OTA Metadata Structure ============ */
#define OTA_MAGIC           0x4F544155  /* "OTAU" */
#define OTA_FLAG_PENDING    0x01
#define OTA_FLAG_VALID      0x02
#define OTA_FLAG_FAILED     0x04

typedef struct {
    uint32_t magic;         /* OTA_MAGIC if valid */
    uint32_t flags;         /* OTA_FLAG_xxx */
    uint32_t app_size;      /* Size of firmware in Slot B */
    uint32_t app_crc;       /* CRC32 of firmware in Slot B */
    uint32_t version;       /* Firmware version (optional) */
    uint32_t reserved[3];   /* Padding to 32 bytes */
} ota_metadata_t;

/* ============ CRC32 Polynomial ============ */
#define CRC32_POLYNOMIAL    0xEDB88320

/* ============ Function Prototypes ============ */
uint32_t boot_calc_crc32(const uint8_t *data, uint32_t len);
void boot_jump_to_app(uint32_t app_addr);
int boot_verify_app(uint32_t addr, uint32_t size, uint32_t expected_crc);
void boot_copy_app(uint32_t src, uint32_t dst, uint32_t size);
void boot_erase_metadata(void);

#endif /* BOOT_CONFIG_H */
