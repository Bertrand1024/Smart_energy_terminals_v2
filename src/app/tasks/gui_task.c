/**
 * @file gui_task.c
 * @brief LCD GUI显示任务 - 修复波形重叠和闪烁
 */

#include "gui_task.h"
#include "sensor_task.h"
#include "alarm_task.h"
#include "relay/relay.h"
#include "lcd/lcd.h"
#include "touch/touch.h"
#include "ui/gui_pages.h"
#include "lwip/netif.h"
#include "lwip_comm.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

extern struct netif g_lwip_netif;

/* ============ 状态变量 ============ */
static sensor_data_t gui_sensor_data = {0};
static uint8_t gui_initialized = 0;

/* Legacy Waveform and GUI functions removed */

/* ============================================================================
 *                              公共接口
 * ============================================================================ */

#include "ui/gui_pages.h"

// ...

void GUI_Init(void) {
    lcd_clear(WHITE);

    /* 初始化触摸屏 */
    if (tp_init() == 0) {
        printf("[GUI] Touch Initialized (GT9147)\r\n");
    } else {
        printf("[GUI] Touch Init Failed!\r\n");
    }
    
    /* 初始化页面管理器 */
    GUI_InitManager();
    
    gui_initialized = 1;
    printf("[GUI] Initialized (New Framework)\r\n");
}

void GUI_Update(void) {
    if (!gui_initialized) return;
    
    /* GUI 处理循环 (触摸和页面逻辑) */
    GUI_Process();
}

/**
 * @brief GUI任务入口
 */
void gui_task(void *pvParameters) {
    printf("[GUI] Task started\r\n");
    
    /* 减少等待时间，加快LCD显示 */
    vTaskDelay(pdMS_TO_TICKS(500));
    
    GUI_Init();
    
    for (;;) {
        /* 尝试从队列获取传感器数据 */
        if (xQueueReceive(xQueue_GUI, &gui_sensor_data, 0)) {
            GUI_UpdateSensorData(&gui_sensor_data);
        }
        
        /* 更新GUI */
        GUI_Update();
        
        /* 刷新率 */
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
