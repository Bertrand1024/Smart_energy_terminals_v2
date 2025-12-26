/**
 ****************************************************************************************************
 * @file        modbus_tcp.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-23
 * @brief       Modbus TCP Server Task Implementation
 ****************************************************************************************************
 */

#include "modbus_tcp.h"
#include "system_config.h"  /* System-wide constants */
#include "lwip/opt.h"
#include "lwip/api.h"
#include "lwip/sys.h"
#include "sensor_task.h" /* Access to g_SensorData */
#include "relay/relay.h"
#include "storage/storage.h"
#include "ota/ota.h"  /* OTA Update Handler */
#include <string.h>
#include <stdio.h>

/* Modbus Constants */
#define MB_TCP_PORT             MODBUS_TCP_PORT
#define MB_TCP_TID              0
#define MB_TCP_PID              2
#define MB_TCP_LEN              4
#define MB_TCP_UID              6
#define MB_TCP_FUNC             7
#define MB_TCP_DATA_START       8
#define MB_TCP_MAX_CLIENTS      MODBUS_TCP_MAX_CLIENTS

/* Modbus Function Codes */
#define MB_FUNC_READ_HOLDING    0x03
#define MB_FUNC_READ_INPUT      0x04
#define MB_FUNC_WRITE_SINGLE    0x06
#define MB_FUNC_WRITE_MULTIPLE  0x10

/* Modbus Exception Codes */
#define MB_EX_ILLEGAL_FUNCTION  0x01
#define MB_EX_ILLEGAL_DATA_ADDR 0x02
#define MB_EX_ILLEGAL_DATA_VAL  0x03

/* Max ADU Size */
#define MB_TCP_ADU_MAX_SIZE     260

/* Static Modbus Parameters */
/* Global params from storage used instead of static defaults */
/* static float protection_current_threshold = 20.0f; */
/* static uint16_t auto_reclose_enabled = 0; */

/* History read index for paging */
static uint16_t g_history_read_index = 0;

/**
 * @brief       Send Modbus Exception
 */
static void modbus_send_exception(struct netconn *conn, uint8_t *req_adu, uint8_t exception_code)
{
    uint8_t rsp_adu[MB_TCP_ADU_MAX_SIZE];
    uint16_t tid = (req_adu[MB_TCP_TID] << 8) | req_adu[MB_TCP_TID + 1];
    
    /* Transaction ID */
    rsp_adu[0] = (tid >> 8) & 0xFF;
    rsp_adu[1] = tid & 0xFF;
    /* Protocol ID */
    rsp_adu[2] = 0;
    rsp_adu[3] = 0;
    /* Length (UID + FUNC + ExCode) = 3 */
    rsp_adu[4] = 0;
    rsp_adu[5] = 3;
    /* Unit ID */
    rsp_adu[6] = req_adu[MB_TCP_UID];
    /* Function Code | 0x80 */
    rsp_adu[7] = req_adu[MB_TCP_FUNC] | 0x80;
    /* Exception Code */
    rsp_adu[8] = exception_code;
    
    netconn_write(conn, rsp_adu, 9, NETCONN_COPY);
}

/**
 * @brief       Handle Function Code 0x04 (Read Input Registers)
 * @details     Map:
 *              0x0000: Voltage (Float)
 *              0x0002: Current (Float)
 *              0x0004: Power (Float)
 *              0x0006: Energy (Float)
 *              0x0008: Reserved (Float)
 *              0x000A: Timestamp (UINT32)
 */
static void modbus_handle_04(struct netconn *conn, uint8_t *req_adu)
{
    uint16_t start_addr = (req_adu[MB_TCP_DATA_START] << 8) | req_adu[MB_TCP_DATA_START + 1];
    uint16_t quantity   = (req_adu[MB_TCP_DATA_START + 2] << 8) | req_adu[MB_TCP_DATA_START + 3];
    
    /* Validate quantity */
    if (quantity < 1 || quantity > 125)
    {
        modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
        return;
    }
    
    /* Validate address range (Max address 0x000B, count=12 registers) */
    if (start_addr + quantity > 12)
    {
        modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_ADDR);
        return;
    }
    
    sensor_data_t local_data;
    /* Copysafe read from global data */
    taskENTER_CRITICAL();
    local_data = g_SensorData;
    taskEXIT_CRITICAL();
    
    /* Prepare Response */
    uint8_t rsp_adu[MB_TCP_ADU_MAX_SIZE];
    uint16_t tid = (req_adu[MB_TCP_TID] << 8) | req_adu[MB_TCP_TID + 1];
    
    /* MBAP Header */
    rsp_adu[0] = (tid >> 8) & 0xFF;
    rsp_adu[1] = tid & 0xFF;
    rsp_adu[2] = 0;
    rsp_adu[3] = 0;
    uint16_t len = 3 + (quantity * 2); /* UID + FUNC + ByteCount + Data */
    rsp_adu[4] = (len >> 8) & 0xFF;
    rsp_adu[5] = len & 0xFF;
    
    /* PDU */
    rsp_adu[6] = req_adu[MB_TCP_UID];
    rsp_adu[7] = 0x04;
    rsp_adu[8] = quantity * 2;
    
    uint8_t *p_data = &rsp_adu[9];
    
    for (int i = 0; i < quantity; i++)
    {
        uint16_t reg_addr = start_addr + i;
        uint32_t val32 = 0;
        float valf = 0.0f;
        
        /* Map Registers */
        switch (reg_addr)
        {
            case 0: valf = local_data.voltage; goto FLOAT_CONVERT;
            case 1: valf = local_data.voltage; goto FLOAT_CONVERT_LOW;
            case 2: valf = local_data.current; goto FLOAT_CONVERT;
            case 3: valf = local_data.current; goto FLOAT_CONVERT_LOW;
            case 4: valf = local_data.power;   goto FLOAT_CONVERT;
            case 5: valf = local_data.power;   goto FLOAT_CONVERT_LOW;
            case 6: valf = local_data.energy;  goto FLOAT_CONVERT;
            case 7: valf = local_data.energy;  goto FLOAT_CONVERT_LOW;
            case 10: /* Timestamp High */
                val32 = local_data.timestamp;
                p_data[i*2]     = (val32 >> 24) & 0xFF;
                p_data[i*2 + 1] = (val32 >> 16) & 0xFF;
                break;
            case 11: /* Timestamp Low */
                val32 = local_data.timestamp;
                p_data[i*2]     = (val32 >> 8) & 0xFF;
                p_data[i*2 + 1] = (val32 >> 0) & 0xFF;
                break;
            default:
                p_data[i*2] = 0;
                p_data[i*2+1] = 0;
                break;
        FLOAT_CONVERT:
            memcpy(&val32, &valf, sizeof(float)); /* IEEE-754 copy */
            /* High Word (Big Endian) */
            p_data[i*2]     = (val32 >> 24) & 0xFF;
            p_data[i*2 + 1] = (val32 >> 16) & 0xFF;
            break;
        FLOAT_CONVERT_LOW:
             /* Low Word (Big Endian) */
             /* We need to re-read the float to get the raw bits again for the second 'case' if sequential access is not guaranteed, 
                but iterating i guarantees we hit case 0 then case 1. 
                Wait, this switch logic is slightly flawed for 32-bit splitting in a loop.
                Correct approach: Process registers.
              */
             /* Re-implementing simplified logic below inside loop */
             break;
        }
        
        /* Better Switch Logic for 32-bit split */
        if (reg_addr == 0) {
            memcpy(&val32, &local_data.voltage, 4);
            p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
        } else if (reg_addr == 1) {
             memcpy(&val32, &local_data.voltage, 4);
             p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
        } else if (reg_addr == 2) {
            memcpy(&val32, &local_data.current, 4);
            p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
        } else if (reg_addr == 3) {
             memcpy(&val32, &local_data.current, 4);
             p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
        } else if (reg_addr == 4) {
            memcpy(&val32, &local_data.power, 4);
            p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
        } else if (reg_addr == 5) {
             memcpy(&val32, &local_data.power, 4);
             p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
        } else if (reg_addr == 6) {
            memcpy(&val32, &local_data.energy, 4);
            p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
        } else if (reg_addr == 7) {
             memcpy(&val32, &local_data.energy, 4);
             p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
        } else if (reg_addr == 10) {
            val32 = local_data.timestamp;
            p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
        } else if (reg_addr == 11) {
             val32 = local_data.timestamp;
             p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
        }
    }
    
    netconn_write(conn, rsp_adu, 9 + quantity * 2, NETCONN_COPY);
}

/**
 * @brief       Handle Function Code 0x03 (Read Holding Registers)
 * @details     Map:
 *              0x0064 (40101): Relay Control (0/1)
 *              0x0065 (40102): Protection Curr (Float)
 *              0x0067 (40104): Auto Reclose (0/1)
 */
static void modbus_handle_03(struct netconn *conn, uint8_t *req_adu)
{
    uint16_t start_addr = (req_adu[MB_TCP_DATA_START] << 8) | req_adu[MB_TCP_DATA_START + 1];
    uint16_t quantity   = (req_adu[MB_TCP_DATA_START + 2] << 8) | req_adu[MB_TCP_DATA_START + 3];
    
    /* Validate quantity */
    if (quantity < 1 || quantity > 125)
    {
        modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
        return;
    }
    
    /* Prepare Response */
    uint8_t rsp_adu[MB_TCP_ADU_MAX_SIZE];
    uint16_t tid = (req_adu[MB_TCP_TID] << 8) | req_adu[MB_TCP_TID + 1];
    
    /* MBAP Header */
    rsp_adu[0] = (tid >> 8) & 0xFF;
    rsp_adu[1] = tid & 0xFF;
    rsp_adu[2] = 0;
    rsp_adu[3] = 0;
    uint16_t len = 3 + (quantity * 2); /* UID + FUNC + ByteCount + Data */
    rsp_adu[4] = (len >> 8) & 0xFF;
    rsp_adu[5] = len & 0xFF;
    
    /* PDU */
    rsp_adu[6] = req_adu[MB_TCP_UID];
    rsp_adu[7] = 0x03;
    rsp_adu[8] = quantity * 2;
    
    uint8_t *p_data = &rsp_adu[9];
    
    for (int i = 0; i < quantity; i++)
    {
        uint16_t reg_addr = start_addr + i;
        uint32_t val32 = 0;

        /* Map Sensor Data (Only 0x00-0x0B, same as FC04) */
        if (reg_addr < MODBUS_INPUT_COUNT)
        {
             sensor_data_t local_data;
             taskENTER_CRITICAL();
             local_data = g_SensorData;
             taskEXIT_CRITICAL();

             if (reg_addr == 0) {
                 memcpy(&val32, &local_data.voltage, 4);
                 p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
             } else if (reg_addr == 1) {
                  memcpy(&val32, &local_data.voltage, 4);
                  p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
             } else if (reg_addr == 2) {
                 memcpy(&val32, &local_data.current, 4);
                 p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
             } else if (reg_addr == 3) {
                  memcpy(&val32, &local_data.current, 4);
                  p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
             } else if (reg_addr == 4) {
                 memcpy(&val32, &local_data.power, 4);
                 p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
             } else if (reg_addr == 5) {
                  memcpy(&val32, &local_data.power, 4);
                  p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
             } else if (reg_addr == 6) {
                 memcpy(&val32, &local_data.energy, 4);
                 p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
             } else if (reg_addr == 7) {
                  memcpy(&val32, &local_data.energy, 4);
                  p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
             } else if (reg_addr == 10) {
                 val32 = local_data.timestamp;
                 p_data[i*2] = (val32 >> 24) & 0xFF; p_data[i*2+1] = (val32 >> 16) & 0xFF;
             } else if (reg_addr == 11) {
                  val32 = local_data.timestamp;
                  p_data[i*2] = (val32 >> 8) & 0xFF; p_data[i*2+1] = (val32 & 0xFF);
             } else {
                 p_data[i*2] = 0; p_data[i*2+1] = 0;
             }
             continue;
        }

        if (reg_addr == MODBUS_HOLDING_RELAY) /* Relay State */
        {
            p_data[i*2] = 0;
            p_data[i*2+1] = relay_get();
        }
        else if (reg_addr == MODBUS_HOLDING_PROT_CURR_H) /* Protection Curr High */
        {
            memcpy(&val32, &g_SysParam.protection_curr, 4);
            p_data[i*2] = (val32 >> 24) & 0xFF;
            p_data[i*2+1] = (val32 >> 16) & 0xFF;
        }
        else if (reg_addr == MODBUS_HOLDING_PROT_CURR_L) /* Protection Curr Low */
        {
            memcpy(&val32, &g_SysParam.protection_curr, 4);
            p_data[i*2] = (val32 >> 8) & 0xFF;
            p_data[i*2+1] = (val32 & 0xFF);
        }
        else if (reg_addr == MODBUS_HOLDING_AUTO_RECLOSE) /* Auto Reclose */
        {
            p_data[i*2] = (g_SysParam.auto_reclose >> 8) & 0xFF;
            p_data[i*2+1] = (g_SysParam.auto_reclose & 0xFF);
        }
        /* History Registers 0x80-0x8F */
        else if (reg_addr == 0x0080) /* History Count */
        {
            uint16_t count = storage_get_history_count();
            p_data[i*2] = (count >> 8) & 0xFF;
            p_data[i*2+1] = count & 0xFF;
        }
        else if (reg_addr == 0x0081) /* History Head */
        {
            uint16_t head = storage_get_history_head();
            p_data[i*2] = (head >> 8) & 0xFF;
            p_data[i*2+1] = head & 0xFF;
        }
        else if (reg_addr == 0x0082) /* Read Index (returns current read index) */
        {
            p_data[i*2] = (g_history_read_index >> 8) & 0xFF;
            p_data[i*2+1] = g_history_read_index & 0xFF;
        }
        else if (reg_addr >= MODBUS_HIST_DATA_BASE && reg_addr <= 0x0114) /* History Data (max 300 records = 3000 registers) */
        {
            /* Each sensor_record_t = 10 registers: timestamp(2) + V(2) + I(2) + P(2) + E(2) */
            /* Register 0x83-0x8C = record 0, 0x8D-0x96 = record 1, etc */
            uint16_t record_offset = (reg_addr - MODBUS_HIST_DATA_BASE) / 10;
            uint16_t reg_in_record = (reg_addr - MODBUS_HIST_DATA_BASE) % 10;
            uint16_t target_index = (g_history_read_index + record_offset) % HIST_MAX_RECORDS;
            
            sensor_record_t record;
            storage_read_history_at(target_index, &record);
            
            uint32_t val32 = 0;
            switch (reg_in_record) {
                case 0: /* timestamp high */
                    val32 = record.timestamp;
                    p_data[i*2] = (val32 >> 24) & 0xFF;
                    p_data[i*2+1] = (val32 >> 16) & 0xFF;
                    break;
                case 1: /* timestamp low */
                    val32 = record.timestamp;
                    p_data[i*2] = (val32 >> 8) & 0xFF;
                    p_data[i*2+1] = val32 & 0xFF;
                    break;
                case 2: /* voltage high */
                    memcpy(&val32, &record.voltage, 4);
                    p_data[i*2] = (val32 >> 24) & 0xFF;
                    p_data[i*2+1] = (val32 >> 16) & 0xFF;
                    break;
                case 3: /* voltage low */
                    memcpy(&val32, &record.voltage, 4);
                    p_data[i*2] = (val32 >> 8) & 0xFF;
                    p_data[i*2+1] = val32 & 0xFF;
                    break;
                case 4: /* current high */
                    memcpy(&val32, &record.current, 4);
                    p_data[i*2] = (val32 >> 24) & 0xFF;
                    p_data[i*2+1] = (val32 >> 16) & 0xFF;
                    break;
                case 5: /* current low */
                    memcpy(&val32, &record.current, 4);
                    p_data[i*2] = (val32 >> 8) & 0xFF;
                    p_data[i*2+1] = val32 & 0xFF;
                    break;
                case 6: /* power high */
                    memcpy(&val32, &record.power, 4);
                    p_data[i*2] = (val32 >> 24) & 0xFF;
                    p_data[i*2+1] = (val32 >> 16) & 0xFF;
                    break;
                case 7: /* power low */
                    memcpy(&val32, &record.power, 4);
                    p_data[i*2] = (val32 >> 8) & 0xFF;
                    p_data[i*2+1] = val32 & 0xFF;
                    break;
                case 8: /* energy high */
                    memcpy(&val32, &record.energy, 4);
                    p_data[i*2] = (val32 >> 24) & 0xFF;
                    p_data[i*2+1] = (val32 >> 16) & 0xFF;
                    break;
                case 9: /* energy low */
                    memcpy(&val32, &record.energy, 4);
                    p_data[i*2] = (val32 >> 8) & 0xFF;
                    p_data[i*2+1] = val32 & 0xFF;
                    break;
            }
        }
        else
        {
            /* Check if within range but not explicitly defined - return 0 */
             p_data[i*2] = 0;
             p_data[i*2+1] = 0;
        }
    }
    
    netconn_write(conn, rsp_adu, 9 + quantity * 2, NETCONN_COPY);
}

/**
 * @brief       Handle Function Code 0x06 (Write Single Register)
 * @details     Map:
 *              0x0064 (40101): Relay Control (0/1)
 *              0x0065 (40102): Protection Curr (Float items require 0x10 usually)
 */
static void modbus_handle_06(struct netconn *conn, uint8_t *req_adu)
{
    uint16_t reg_addr = (req_adu[MB_TCP_DATA_START] << 8) | req_adu[MB_TCP_DATA_START + 1];
    uint16_t reg_val  = (req_adu[MB_TCP_DATA_START + 2] << 8) | req_adu[MB_TCP_DATA_START + 3];
    /* uint16_t tid = (req_adu[MB_TCP_TID] << 8) | req_adu[MB_TCP_TID + 1]; */ /* Unused */
    
    if (reg_addr == MODBUS_HOLDING_RELAY) /* Relay Control */
    {
        if (reg_val == 1)
        {
            printf("[Modbus] Relay ON\r\n");
            relay_set(RELAY_ON);
            g_SysParam.relay_state = 1;
            storage_save_param();
        }
        else if (reg_val == 0)
        {
            printf("[Modbus] Relay OFF\r\n");
            relay_set(RELAY_OFF);
            g_SysParam.relay_state = 0;
            storage_save_param();
        }
        else
        {
             modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
             return;
        }
    }
    else if (reg_addr == MODBUS_HOLDING_AUTO_RECLOSE) /* Auto Reclose */
    {
        g_SysParam.auto_reclose = reg_val;
        storage_save_param();
        printf("[Modbus] Auto Reclose: %d\r\n", reg_val);
    }
    else if (reg_addr == MODBUS_HOLDING_ENERGY_RESET) /* Energy Reset */
    {
        if (reg_val == 1)
        {
            printf("[Modbus] Energy Reset + History Clear\r\n");
            g_SysParam.last_energy = 0.0f;
            g_SysParam.history_head = 0;  /* Reset history index */
            storage_save_param();
            
            /* Also reset runtime accumulator */
            extern void sensor_reset_energy(void);
            sensor_reset_energy();
            
            /* Erase history Flash sectors (async-safe since we're in task context) */
            extern void W25Q128_EraseSector(uint32_t sector);
            W25Q128_EraseSector(0x001000 / 4096);  /* Sector 1 */
            W25Q128_EraseSector(0x002000 / 4096);  /* Sector 2 */
            printf("[Modbus] History Sectors Erased\r\n");
        }
    }
    else if (reg_addr == MODBUS_HIST_READ_IDX) /* Set History Read Index */
    {
        if (reg_val < 720)
        {
            g_history_read_index = reg_val;
            printf("[Modbus] History Read Index: %d\r\n", reg_val);
        }
        else
        {
            modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
            return;
        }
    }
    /* ========== OTA Registers 0x100-0x105 ========== */
    else if (reg_addr == MODBUS_OTA_CMD) /* OTA Command */
    {
        switch (reg_val)
        {
            case OTA_CMD_ERASE:
                ota_erase_slot_b();
                break;
            case OTA_CMD_VERIFY:
                /* Verify triggered via FC10 with size/crc params */
                break;
            case OTA_CMD_REBOOT:
                /* Send response first, then reboot */
                netconn_write(conn, req_adu, 12, NETCONN_COPY);
                ota_reboot();
                return; /* Never reaches here */
            case OTA_CMD_GET_STATUS:
                /* Status returned via read */
                break;
            default:
                break;
        }
    }
    else if (reg_addr == MODBUS_OTA_ADDR_H) /* OTA_ADDR_H */
    {
        g_OtaState.write_addr = (g_OtaState.write_addr & 0x0000FFFF) | ((uint32_t)reg_val << 16);
    }
    else if (reg_addr == MODBUS_OTA_ADDR_L) /* OTA_ADDR_L */
    {
        g_OtaState.write_addr = (g_OtaState.write_addr & 0xFFFF0000) | reg_val;
    }
    else if (reg_addr == MODBUS_OTA_LEN) /* OTA_LEN (for next write) */
    {
        g_OtaState.total_size = reg_val;
    }
    else if (reg_addr == MODBUS_OTA_CRC_L) /* OTA_CRC_L */
    {
        g_OtaState.expected_crc = (g_OtaState.expected_crc & 0xFFFF0000) | reg_val;
    }
    else if (reg_addr == MODBUS_OTA_CRC_H) /* OTA_CRC_H */
    {
        g_OtaState.expected_crc = (g_OtaState.expected_crc & 0x0000FFFF) | ((uint32_t)reg_val << 16);
    }
    else
    {
         modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_ADDR);
         return;
    }
    
    /* Echo Response (Same as Request for FC06) */
    netconn_write(conn, req_adu, 12, NETCONN_COPY);
}

/**
 * @brief       Handle Function Code 0x10 (Write Multiple Registers)
 * @details     Map:
 *              0x0065-0x0066: Protection Current Threshold (Float)
 */
static void modbus_handle_10(struct netconn *conn, uint8_t *req_adu)
{
    uint16_t start_addr = (req_adu[MB_TCP_DATA_START] << 8) | req_adu[MB_TCP_DATA_START + 1];
    uint16_t quantity   = (req_adu[MB_TCP_DATA_START + 2] << 8) | req_adu[MB_TCP_DATA_START + 3];
    uint8_t byte_count  = req_adu[MB_TCP_DATA_START + 4];
    
    /* Validate quantity and byte count */
    if (quantity < 1 || quantity > 123 || byte_count != quantity * 2)
    {
        modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
        return;
    }
    
    /* Handle threshold write (registers MODBUS_HOLDING_PROT_CURR_H/L) */
    if (start_addr == MODBUS_HOLDING_PROT_CURR_H && quantity == 2)
    {
        /* Parse Float32 from 2 registers (Big Endian) */
        uint32_t val32 = ((uint32_t)req_adu[MB_TCP_DATA_START + 5] << 24) |
                         ((uint32_t)req_adu[MB_TCP_DATA_START + 6] << 16) |
                         ((uint32_t)req_adu[MB_TCP_DATA_START + 7] << 8)  |
                         ((uint32_t)req_adu[MB_TCP_DATA_START + 8]);
        float threshold;
        memcpy(&threshold, &val32, 4);
        
        /* Validate range */
        if (threshold >= 0.0f && threshold <= 100.0f)
        {
            g_SysParam.protection_curr = threshold;
            storage_save_param();
            printf("[Modbus] Threshold set to %.2f mA\r\n", threshold);
        }
        else
        {
            modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
            return;
        }
    }
    /* ========== OTA Verify Command (MODBUS_OTA_VERIFY_BASE: size_h, size_l, crc_h, crc_l) ========== */
    else if (start_addr == MODBUS_OTA_VERIFY_BASE && quantity == 4)
    {
        /* Parse firmware size and CRC */
        uint32_t size = ((uint32_t)req_adu[MB_TCP_DATA_START + 5] << 24) |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 6] << 16) |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 7] << 8)  |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 8]);
        uint32_t crc  = ((uint32_t)req_adu[MB_TCP_DATA_START + 9] << 24) |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 10] << 16) |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 11] << 8)  |
                        ((uint32_t)req_adu[MB_TCP_DATA_START + 12]);
        
        if (ota_verify_and_prepare(size, crc) != 0)
        {
            modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
            return;
        }
    }
    /* ========== OTA Data Write (MODBUS_OTA_DATA_BASE) ========== */
    else if (start_addr == MODBUS_OTA_DATA_BASE)
    {
        /* Use pre-set address from FC06 registers 0x101-0x102 */
        uint32_t addr = g_OtaState.write_addr;
        uint16_t len = g_OtaState.total_size > 0 ? g_OtaState.total_size : byte_count;
        
        /* Extract data from request */
        uint8_t *data = &req_adu[MB_TCP_DATA_START + 5];
        
        printf("[OTA] FC10 Write: addr=0x%08X, len=%u, bc=%u\r\n", 
               (unsigned int)addr, len, byte_count);
        
        if (ota_write_data(addr, data, len) != 0)
        {
            modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_VAL);
            return;
        }
        
        /* Auto-increment write address for next chunk */
        g_OtaState.write_addr += len;
    }
    else
    {
        modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_DATA_ADDR);
        return;
    }
    
    /* Build Response */
    uint8_t rsp_adu[12];
    uint16_t tid = (req_adu[MB_TCP_TID] << 8) | req_adu[MB_TCP_TID + 1];
    
    rsp_adu[0] = (tid >> 8) & 0xFF;
    rsp_adu[1] = tid & 0xFF;
    rsp_adu[2] = 0;
    rsp_adu[3] = 0;
    rsp_adu[4] = 0;
    rsp_adu[5] = 6;
    rsp_adu[6] = req_adu[MB_TCP_UID];
    rsp_adu[7] = 0x10;
    rsp_adu[8] = (start_addr >> 8) & 0xFF;
    rsp_adu[9] = start_addr & 0xFF;
    rsp_adu[10] = (quantity >> 8) & 0xFF;
    rsp_adu[11] = quantity & 0xFF;
    
    netconn_write(conn, rsp_adu, 12, NETCONN_COPY);
}

/**
 * @brief       Process Modbus Request
 */
static void modbus_process_request(struct netconn *conn, struct netbuf *buf)
{
    void *data;
    u16_t len;
    
    netbuf_data(buf, &data, &len);
    
    if (len < 7) return; /* Too short */
    
    uint8_t *req_adu = (uint8_t *)data;
    uint8_t func_code = req_adu[MB_TCP_FUNC];
    
    switch (func_code)
    {
        case MB_FUNC_READ_HOLDING:
            modbus_handle_03(conn, req_adu);
            break;
        case MB_FUNC_READ_INPUT:
            modbus_handle_04(conn, req_adu);
            break;
        case MB_FUNC_WRITE_SINGLE:
            modbus_handle_06(conn, req_adu);
            break;
        case MB_FUNC_WRITE_MULTIPLE:
            modbus_handle_10(conn, req_adu);
            break;
        default:
            modbus_send_exception(conn, req_adu, MB_EX_ILLEGAL_FUNCTION);
            break;
    }
}

/**
 * @brief       Modbus TCP Task
 */
void modbus_task(void *pvParameters)
{
    struct netconn *conn, *newconn;
    err_t err;
    
    printf("[Modbus] Task started. Listening on TCP 502...\r\n");
    
    /* Create new TCP connection handle */
    conn = netconn_new(NETCONN_TCP);
    if (conn != NULL)
    {
        /* Bind to port 502 */
        err = netconn_bind(conn, IP_ADDR_ANY, MB_TCP_PORT);
        if (err == ERR_OK)
        {
            /* Put the connection into LISTEN state */
            netconn_listen(conn);
            
            /* Loop forever handling connections */
            for (;;)
            {
                /* Accept new connection */
                err = netconn_accept(conn, &newconn);
                if (err == ERR_OK)
                {
                    ip_addr_t remote_addr;
                    u16_t remote_port;
                    netconn_getaddr(newconn, &remote_addr, &remote_port, 0);  /* 0 = remote */
                    printf("[Modbus] Client connected from %s port %u\r\n",
                           ipaddr_ntoa(&remote_addr), remote_port);

                    /* Set receive timeout (30 seconds) */
                    netconn_set_recvtimeout(newconn, MODBUS_TCP_TIMEOUT_MS);

                    /* Process internal connection loop */
                    struct netbuf *buf;
                    while ((err = netconn_recv(newconn, &buf)) == ERR_OK)
                    {
                        modbus_process_request(newconn, buf);
                        netbuf_delete(buf);
                    }
                    
                    /* Close and delete connection */
                    netconn_close(newconn);
                    netconn_delete(newconn);
                    printf("[Modbus] Client disconnected\r\n");
                }
            }
        }
        else
        {
            printf("[Modbus] Bind failed! err=%d\r\n", err);
            netconn_delete(conn);
        }
    }
    else
    {
        printf("[Modbus] Create conn failed!\r\n");
    }
    
    /* Should not reach here */
    vTaskDelete(NULL);
}
