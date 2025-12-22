/**
 ****************************************************************************************************
 * @file        ina226.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       INA226电流/功率监测芯片驱动实现
 ****************************************************************************************************
 */

#include "ina226/ina226.h"
#include <stdio.h>

/* I2C句柄（需要在CubeMX中配置I2C1） */
extern I2C_HandleTypeDef hi2c1;

/* 分流电阻值 (根据硬件修改) */
#define SHUNT_RESISTOR_OHM  0.01f   /* 10mΩ */
#define MAX_EXPECTED_CURRENT 20.0f  /* 最大预期电流 20A */

static uint16_t calibration_value;

/**
 * @brief       写INA226寄存器
 * @param       reg: 寄存器地址
 * @param       value: 写入的值
 * @retval      0: 成功, 1: 失败
 */
static uint8_t ina226_write_reg(uint8_t reg, uint16_t value)
{
    uint8_t buf[2] = { value >> 8, value & 0xFF };
    
    if (HAL_I2C_Mem_Write(&hi2c1, INA226_ADDR, reg, 1, buf, 2, 100) != HAL_OK)
    {
        return 1;
    }
    
    return 0;
}

/**
 * @brief       读INA226寄存器
 * @param       reg: 寄存器地址
 * @param       value: 读取的值
 * @retval      0: 成功, 1: 失败
 */
static uint8_t ina226_read_reg(uint8_t reg, uint16_t *value)
{
    uint8_t buf[2];
    
    if (HAL_I2C_Mem_Read(&hi2c1, INA226_ADDR, reg, 1, buf, 2, 100) != HAL_OK)
    {
        return 1;
    }
    
    *value = (buf[0] << 8) | buf[1];
    return 0;
}

/**
 * @brief       初始化INA226
 * @param       无
 * @retval      0: 成功, 1: 失败
 */
uint8_t ina226_init(void)
{
    uint16_t mfg_id;
    
    /* 1. 验证芯片ID */
    mfg_id = ina226_read_mfg_id();
    if (mfg_id != 0x5449)
    {
        printf("[INA226] Chip ID error: 0x%04X (expected 0x5449)\r\n", mfg_id);
        return 1;
    }
    
    printf("[INA226] Chip ID: 0x%04X\r\n", mfg_id);
    
    /* 2. 配置寄存器 (平均次数、转换时间) */
    /* AVG=4, VBUS=1.1ms, VSHUNT=1.1ms, 连续模式 */
    uint16_t config = 0x4127;
    if (ina226_write_reg(INA226_REG_CONFIG, config) != 0)
    {
        printf("[INA226] Config write failed\r\n");
        return 1;
    }
    
    /* 3. 计算并写入校准值 */
    /* CAL = 0.00512 / (Current_LSB * R_shunt) */
    /* Current_LSB = Max_Expected_Current / 32768 */
    float current_lsb = MAX_EXPECTED_CURRENT / 32768.0f;
    calibration_value = (uint16_t)(0.00512f / (current_lsb * SHUNT_RESISTOR_OHM));
    
    if (ina226_write_reg(INA226_REG_CALIB, calibration_value) != 0)
    {
        printf("[INA226] Calibration write failed\r\n");
        return 1;
    }
    
    printf("[INA226] Initialized (CAL=0x%04X)\r\n", calibration_value);
    return 0;
}

/**
 * @brief       读取INA226数据
 * @param       data: 数据结构指针
 * @retval      0: 成功, 1: 失败
 */
uint8_t ina226_read_data(INA226_Data_t *data)
{
    uint16_t raw;
    float current_lsb = MAX_EXPECTED_CURRENT / 32768.0f;
    
    /* 读总线电压 (LSB = 1.25mV) */
    if (ina226_read_reg(INA226_REG_BUS_V, &raw) != 0) return 1;
    data->voltage = raw * 0.00125f;
    
    /* 读电流 */
    if (ina226_read_reg(INA226_REG_CURRENT, &raw) != 0) return 1;
    data->current = (int16_t)raw * current_lsb;
    
    /* 读功率 (LSB = 25 * Current_LSB) */
    if (ina226_read_reg(INA226_REG_POWER, &raw) != 0) return 1;
    data->power = raw * 25.0f * current_lsb;
    
    /* 读分流电压 (LSB = 2.5μV) */
    if (ina226_read_reg(INA226_REG_SHUNT_V, &raw) != 0) return 1;
    data->shunt_mv = (int16_t)raw * 0.0025f;
    
    return 0;
}

/**
 * @brief       读取制造商ID
 * @param       无
 * @retval      制造商ID
 */
uint16_t ina226_read_mfg_id(void)
{
    uint16_t id = 0;
    ina226_read_reg(INA226_REG_MFG_ID, &id);
    return id;
}

/**
 * @brief       读取芯片ID
 * @param       无
 * @retval      芯片ID
 */
uint16_t ina226_read_die_id(void)
{
    uint16_t id = 0;
    ina226_read_reg(INA226_REG_DIE_ID, &id);
    return id;
}
