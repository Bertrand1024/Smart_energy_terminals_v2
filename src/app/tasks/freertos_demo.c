/**
 ****************************************************************************************************
 * @file        freertos_demo.c
 * @author      Smart Energy Terminal Team
 * @version     V2.0
 * @date        2025-12-22
 * @brief       FreeRTOS + lwIP + V1 Style GUI Task Integration
 ****************************************************************************************************
 */

#include "freertos_demo.h"
#include "led/led.h"
#include "lcd/lcd.h"
#include "usart/usart.h"
#include "delay/delay.h"
#include "lwip_comm.h"
#include "lwipopts.h"
#include "FreeRTOS.h"
#include "task.h"
#include "sensor_task.h"
#include "alarm_task.h"
#include "gui_task.h"
#include "modbus_tcp.h"
#include <stdio.h>

/* Task Priorities */
#define START_TASK_PRIO         5
#define LWIP_DMEO_TASK_PRIO     11
#define LED_TASK_PRIO           10
#define SENSOR_TASK_PRIO        9
#define ALARM_TASK_PRIO         8
#define GUI_TASK_PRIO           7

/* Task Stack Sizes (Words) */
#define START_STK_SIZE          512
#define LWIP_DMEO_STK_SIZE      1024
#define LED_STK_SIZE            256
#define SENSOR_STK_SIZE         512
#define ALARM_STK_SIZE          384
#define GUI_STK_SIZE            512

/* Task Handlers */
TaskHandle_t StartTask_Handler;
TaskHandle_t LWIP_Task_Handler;
TaskHandle_t LEDTask_Handler;
TaskHandle_t SensorTask_Handler;
TaskHandle_t AlarmTask_Handler;
TaskHandle_t GUITask_Handler;
TaskHandle_t ModbusTask_Handler;

/* Task Prototypes */
void start_task(void *pvParameters);
void lwip_demo_task(void *pvParameters);
void led_task(void *pvParameters);

/**
 * @brief       Initialize FreeRTOS
 */
void freertos_demo(void)
{
    xTaskCreate((TaskFunction_t )start_task,
                (const char *   )"start_task",
                (uint16_t       )START_STK_SIZE,
                (void *         )NULL,
                (UBaseType_t    )START_TASK_PRIO,
                (TaskHandle_t * )&StartTask_Handler);

    vTaskStartScheduler();
}

/**
 * @brief       Start Task: Initializes network and application tasks
 */
void start_task(void *pvParameters)
{
    printf("[RTOS] Scheduler started\r\n");
    
    printf("[lwIP] Initializing network stack...\r\n");
    while (lwip_comm_init() != 0)
    {
        printf("[lwIP] Init failed! Retrying...\r\n");
        vTaskDelay(pdMS_TO_TICKS(500));
        LED1_TOGGLE();
    }
    printf("[lwIP] Network stack ready\r\n");
    
    /* Display Network Config */
    printf("\r\n========================================\r\n");
    printf("   Network Configuration\r\n");
    printf("========================================\r\n");
    printf("IP Address   : %d.%d.%d.%d\r\n", g_lwipdev.ip[0], g_lwipdev.ip[1], g_lwipdev.ip[2], g_lwipdev.ip[3]);
    printf("MAC Address  : %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
           g_lwipdev.mac[0], g_lwipdev.mac[1], g_lwipdev.mac[2],
           g_lwipdev.mac[3], g_lwipdev.mac[4], g_lwipdev.mac[5]);
    uint8_t speed = ethernet_chip_get_speed();
    printf("Link Speed   : %s\r\n", speed ? "100 Mbps" : "10 Mbps");
    printf("========================================\r\n\r\n");
    
    printf("[RTOS] Creating application tasks...\r\n");
    taskENTER_CRITICAL();

    /* Create Application Tasks */
    xTaskCreate(lwip_demo_task, "lwip_task",   LWIP_DMEO_STK_SIZE, NULL, LWIP_DMEO_TASK_PRIO, &LWIP_Task_Handler);
    xTaskCreate(led_task,       "led_task",    LED_STK_SIZE,       NULL, LED_TASK_PRIO,       &LEDTask_Handler);
    xTaskCreate(sensor_task,    "sensor_task", SENSOR_STK_SIZE,    NULL, SENSOR_TASK_PRIO,    &SensorTask_Handler);
    xTaskCreate(alarm_task,     "alarm_task",  ALARM_STK_SIZE,     NULL, ALARM_TASK_PRIO,     &AlarmTask_Handler);
    xTaskCreate(gui_task,       "gui_task",    GUI_STK_SIZE,       NULL, GUI_TASK_PRIO,       &GUITask_Handler);
    xTaskCreate(modbus_task,    "modbus",      MODBUS_STK_SIZE,    NULL, MODBUS_TASK_PRIO,    &ModbusTask_Handler);

    printf("Tasks created: lwIP, LED, Sensor, Alarm, GUI, Modbus\r\n");
    printf("System Ready!\r\n");
    
    vTaskDelete(StartTask_Handler);
    taskEXIT_CRITICAL();
}

/**
 * @brief       lwIP processing task
 */
void lwip_demo_task(void *pvParameters)
{
    while (1)
    {
        /* Placeholder for potential custom periodic network logic */
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * @brief       LED Heartbeat task
 */
void led_task(void *pvParameters)
{
    while (1)
    {
        LED1_TOGGLE();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
