/**
 * @file ota.h
 * @brief OTA Update Handler for Application Firmware
 */

#ifndef OTA_H
#define OTA_H

#include <stdint.h>
#include "boot_config.h"

/* OTA Command Register Values */
#define OTA_CMD_IDLE        0
#define OTA_CMD_ERASE       1
#define OTA_CMD_WRITE       2
#define OTA_CMD_VERIFY      3
#define OTA_CMD_REBOOT      4
#define OTA_CMD_GET_STATUS  5

/* OTA Status Values */
#define OTA_STATUS_IDLE     0
#define OTA_STATUS_BUSY     1
#define OTA_STATUS_OK       2
#define OTA_STATUS_ERROR    3

/* OTA State Structure */
typedef struct {
    uint8_t  status;        /* Current status */
    uint32_t write_addr;    /* Current write address in Slot B */
    uint32_t total_size;    /* Total firmware size */
    uint32_t expected_crc;  /* Expected CRC32 */
    uint32_t bytes_written; /* Bytes written so far */
} ota_state_t;

extern ota_state_t g_OtaState;

/* API */
int ota_erase_slot_b(void);
int ota_write_data(uint32_t addr, const uint8_t *data, uint16_t len);
int ota_verify_and_prepare(uint32_t size, uint32_t crc);
void ota_reboot(void);

#endif /* OTA_H */
