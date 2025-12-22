/**
 ****************************************************************************************************
 * @file        ina226.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       INA226电流/功率监测芯片驱动
 ****************************************************************************************************
 */

#ifndef __INA226_H
#define __INA226_H

#include "sys/sys.h"
#include <stdint.h>

/* I2C地址 (A0=GND, A1=GND) */
#define INA226_ADDR         (0x40 << 1)

/* 寄存器地址 */
#define INA226_REG_CONFIG   0x00
#define INA226_REG_SHUNT_V  0x01
#define INA226_REG_BUS_V    0x02
#define INA226_REG_POWER    0x03
#define INA226_REG_CURRENT  0x04
#define INA226_REG_CALIB    0x05
#define INA226_REG_MASK     0x06
#define INA226_REG_ALERT    0x07
#define INA226_REG_MFG_ID   0xFE  /* 应返回 0x5449 */
#define INA226_REG_DIE_ID   0xFF  /* 应返回 0x2260 */

/* 数据结构 */
typedef struct {
    float voltage;    /* 总线电压 (V) */
    float current;    /* 电流 (A) */
    float power;      /* 功率 (W) */
    float shunt_mv;   /* 分流电压 (mV) */
} INA226_Data_t;

/* 函数声明 */
uint8_t ina226_init(void);                      /* 初始化INA226 */
uint8_t ina226_read_data(INA226_Data_t *data);  /* 读取数据 */
uint16_t ina226_read_mfg_id(void);              /* 读取制造商ID */
uint16_t ina226_read_die_id(void);              /* 读取芯片ID */

#endif /* __INA226_H */
