#ifndef __STORAGE_H
#define __STORAGE_H

#include <stdint.h>

/* Magic Number to validate flash content */
#define STORAGE_MAGIC       0x5A5A5A5B

/* Address Map */
#define ADDR_SYS_PARAM      0x000000    /* Sector 0: System Parameters */
#define ADDR_HIST_DATA      0x001000    /* Sector 1-2: Historical Data */
#define ADDR_BACKUP         0x003000    /* Sector 3: Emergency Backup */

typedef struct {
    uint32_t magic;           /* Magic Number */
    uint32_t relay_state;     /* 0: OFF, 1: ON */
    float    protection_curr; /* Protection Current Threshold (A) */
    uint16_t auto_reclose;    /* 0: Disabled, 1: Enabled */
    float    last_energy;     /* Power-fail backup energy (Wh) */
    uint16_t history_head;    /* Circular Buffer Head Index */
    uint16_t reserved;        /* Alignment */
    uint32_t crc;             /* Simple Checksum */
} sys_param_t;

extern sys_param_t g_SysParam;

/* Circular Buffer for Sensor History */
typedef struct {
    uint32_t timestamp; /* SysTick or RTC */
    float    voltage;   /* Voltage (V) */
    float    current;   /* Current (A) */
    float    power;     /* Power (W) */
    float    energy;    /* Cumulative Energy (Wh) */
} sensor_record_t;

/* APIs */
void storage_init(void);
void storage_save_param(void);
void storage_load_param(void);
void storage_backup_energy(float energy);
void storage_emergency_save(float energy);
void storage_write_history(sensor_record_t *record);
uint16_t storage_read_history(sensor_record_t *buffer, uint16_t count);
uint16_t storage_get_history_count(void);
uint16_t storage_get_history_head(void);
void storage_read_history_at(uint16_t index, sensor_record_t *record);

#endif
