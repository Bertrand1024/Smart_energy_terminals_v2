/**
 ****************************************************************************************************
 * @file        relay.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       继电器控制驱动实现
 ****************************************************************************************************
 */

#include "relay/relay.h"
#include <stdio.h>

/* 继电器引脚定义 (根据硬件修改) */
/* 假设使用PG0，需要在CubeMX中配置为GPIO_Output */
#define RELAY_PORT  GPIOG
#define RELAY_PIN   GPIO_PIN_0

/* 继电器触发电平 (根据跳线帽HL设置) */
#define RELAY_ACTIVE_HIGH  0  /* 1=高电平触发, 0=低电平触发 */

static relay_state_t current_state = RELAY_OFF;

/**
 * @brief       初始化继电器
 * @param       无
 * @retval      无
 */
void relay_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* 使能GPIOG时钟 */
    __HAL_RCC_GPIOG_CLK_ENABLE();
    
    /* 配置PG0为输出 */
    GPIO_InitStruct.Pin = RELAY_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(RELAY_PORT, &GPIO_InitStruct);
    
    /* 设置初始状态为OFF */
    relay_set(RELAY_OFF);
}

/**
 * @brief       设置继电器状态
 * @param       state: RELAY_ON 或 RELAY_OFF
 * @retval      无
 */
void relay_set(relay_state_t state)
{
    current_state = state;
    
#if RELAY_ACTIVE_HIGH
    /* 高电平触发 */
    if (state == RELAY_ON)
    {
        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_RESET);
    }
#else
    /* 低电平触发 */
    if (state == RELAY_ON)
    {
        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(RELAY_PORT, RELAY_PIN, GPIO_PIN_SET);
    }
#endif
}

/**
 * @brief       获取继电器状态
 * @param       无
 * @retval      当前状态
 */
relay_state_t relay_get(void)
{
    return current_state;
}

/**
 * @brief       翻转继电器状态
 * @param       无
 * @retval      无
 */
void relay_toggle(void)
{
    relay_set(current_state == RELAY_ON ? RELAY_OFF : RELAY_ON);
}
