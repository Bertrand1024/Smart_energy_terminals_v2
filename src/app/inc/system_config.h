/**
 * @file system_config.h
 * @brief System-wide Configuration and Constants
 */

#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============ History Storage Configuration ============ */
#define HIST_MAX_RECORDS        300     /* Maximum history records (must match firmware) */
#define HIST_RECORD_SIZE        40      /* Size of sensor_record_t in bytes */
#define HIST_DATA_SECTOR        1       /* Starting sector for history data */

/* ============ Modbus Register Map ============ */
/* Input Registers (Read-Only, Function 0x04) */
#define MODBUS_INPUT_VOLTAGE_H     0x00   /* Voltage High Word (Float32) */
#define MODBUS_INPUT_VOLTAGE_L     0x01   /* Voltage Low Word */
#define MODBUS_INPUT_CURRENT_H     0x02   /* Current High Word (Float32) */
#define MODBUS_INPUT_CURRENT_L     0x03   /* Current Low Word */
#define MODBUS_INPUT_POWER_H       0x04   /* Power High Word (Float32) */
#define MODBUS_INPUT_POWER_L       0x05   /* Power Low Word */
#define MODBUS_INPUT_ENERGY_H      0x06   /* Energy High Word (Float32) */
#define MODBUS_INPUT_ENERGY_L      0x07   /* Energy Low Word */
#define MODBUS_INPUT_RESERVED_H    0x08   /* Reserved */
#define MODBUS_INPUT_RESERVED_L    0x09
#define MODBUS_INPUT_TIMESTAMP_H   0x0A   /* Timestamp High Word (UINT32) */
#define MODBUS_INPUT_TIMESTAMP_L   0x0B   /* Timestamp Low Word */
#define MODBUS_INPUT_COUNT         12     /* Total input registers (0x00-0x0B) */

/* Holding Registers (Read-Write, Function 0x03/0x06/0x10) */
#define MODBUS_HOLDING_RELAY       0x64   /* Relay Control (0=OFF, 1=ON) */
#define MODBUS_HOLDING_PROT_CURR_H 0x65   /* Protection Current Threshold High (Float32) */
#define MODBUS_HOLDING_PROT_CURR_L 0x66   /* Protection Current Threshold Low */
#define MODBUS_HOLDING_AUTO_RECLOSE 0x67  /* Auto Reclose Enable (0=Disable, 1=Enable) */
#define MODBUS_HOLDING_ENERGY_RESET 0x68  /* Energy Reset (Write 1 to reset) */

/* History Registers (Read-Only) */
#define MODBUS_HIST_COUNT          0x80   /* History Record Count */
#define MODBUS_HIST_HEAD           0x81   /* History Head Index */
#define MODBUS_HIST_READ_IDX       0x82   /* History Read Index (R/W) */
#define MODBUS_HIST_DATA_BASE      0x83   /* First History Data Register */

/* OTA Registers */
#define MODBUS_OTA_CMD             0x100  /* OTA Command */
#define MODBUS_OTA_ADDR_H          0x101  /* Write Address High Word */
#define MODBUS_OTA_ADDR_L          0x102  /* Write Address Low Word */
#define MODBUS_OTA_LEN             0x103  /* Data Length for Next Write */
#define MODBUS_OTA_CRC_L           0x104  /* Expected CRC Low Word */
#define MODBUS_OTA_CRC_H           0x105  /* Expected CRC High Word */
#define MODBUS_OTA_VERIFY_BASE     0x106  /* Verify Command (4 registers) */
#define MODBUS_OTA_DATA_BASE       0x110  /* OTA Data Write Base Address */

/* OTA Commands */
#define OTA_CMD_ERASE              1
#define OTA_CMD_VERIFY             2
#define OTA_CMD_REBOOT             4
#define OTA_CMD_GET_STATUS         5

/* ============ Storage Configuration ============ */
#define STORAGE_MAGIC              0x5A5A5A5B

/* ============ Thresholds ============ */
#define ALARM_DEF_VOLTAGE_MAX      4.0f    /* Default over-voltage threshold (V) */
#define ALARM_DEF_VOLTAGE_MIN      3.0f    /* Default under-voltage threshold (V) */
#define ALARM_DEF_CURRENT_MIN      0.013f  /* Default under-current threshold (A) */
#define ALARM_DEF_POWER_MAX        2.0f    /* Default over-power threshold (W) */

/* ============ TCP Configuration ============ */
#define MODBUS_TCP_PORT            502
#define MODBUS_TCP_TIMEOUT_MS      30000   /* 30 seconds timeout */
#define MODBUS_TCP_MAX_CLIENTS     2       /* Maximum concurrent connections */

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CONFIG_H */
