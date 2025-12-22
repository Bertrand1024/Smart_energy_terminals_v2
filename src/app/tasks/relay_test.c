/**
 ****************************************************************************************************
 * @file        relay_test.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       继电器测试任务（用于调试）
 ****************************************************************************************************
 */

#include "relay_test.h"
#include "relay/relay.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

/**
 * @brief 继电器测试任务
 * @param pvParameters 未使用
 * 
 * 功能：每5秒切换一次继电器状态，用于测试继电器是否正常工作
 */
void relay_test_task(void *pvParameters)
{
    uint8_t state = 0;
    
    printf("[RelayTest] Task started - will toggle every 5 seconds\r\n");
    
    /* 等待系统稳定 */
    vTaskDelay(pdMS_TO_TICKS(3000));
    
    for (;;)
    {
        state = !state;
        
        if (state)
        {
            printf("[RelayTest] Setting relay ON...\r\n");
            relay_set(RELAY_ON);
        }
        else
        {
            printf("[RelayTest] Setting relay OFF...\r\n");
            relay_set(RELAY_OFF);
        }
        
        /* 等待5秒 */
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}
