/*
 * @Author: 胡明豪 huminghao@henu.edu.cn
 * @Date: 2025-12-22 15:31:17
 * @LastEditors: 胡明豪 huminghao@henu.edu.cn
 * @LastEditTime: 2025-12-22 15:31:37
 * @FilePath: \Smart_energy_terminals_v2\src\bsp\i2c\i2c.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
/**
 ****************************************************************************************************
 * @file        i2c.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       I2C驱动实现
 ****************************************************************************************************
 */

#include "i2c/i2c.h"
#include <stdio.h>

/* I2C1句柄 */
I2C_HandleTypeDef hi2c1;

/**
 * @brief       初始化I2C1
 * @param       无
 * @retval      无
 */
void i2c_init(void)
{
    /* I2C1配置 */
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 400000;                     /* 400kHz */
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    
    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        printf("[I2C] Init failed!\r\n");
        while(1);
    }
}

/**
 * @brief       I2C MSP初始化回调
 * @param       i2cHandle: I2C句柄
 * @retval      无
 */
void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    if(i2cHandle->Instance == I2C1)
    {
        /* 使能GPIOB时钟 */
        __HAL_RCC_GPIOB_CLK_ENABLE();
        
        /**I2C1 GPIO配置
         * PB6 ------> I2C1_SCL
         * PB7 ------> I2C1_SDA
         */
        GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
        
        /* 使能I2C1时钟 */
        __HAL_RCC_I2C1_CLK_ENABLE();
    }
}

/**
 * @brief       I2C MSP反初始化回调
 * @param       i2cHandle: I2C句柄
 * @retval      无
 */
void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{
    if(i2cHandle->Instance == I2C1)
    {
        /* 禁用I2C1时钟 */
        __HAL_RCC_I2C1_CLK_DISABLE();
        
        /**I2C1 GPIO反初始化
         * PB6 ------> I2C1_SCL
         * PB7 ------> I2C1_SDA
         */
        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6);
        HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);
    }
}
