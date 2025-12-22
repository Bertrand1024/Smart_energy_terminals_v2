/**
 ****************************************************************************************************
 * @file        freertos_demo.c
 * @author      ����ԭ���Ŷ�(ALIENTEK)
 * @version     V1.0
 * @date        2022-01-11
 * @brief       lwIP+FreeRTOS����ϵͳ��ֲʵ��
 * @license     Copyright (c) 2020-2032, �������������ӿƼ����޹�˾
 ****************************************************************************************************
 * @attention
 *
 * ʵ��ƽ̨:����ԭ�� ̽���� F407������
 * ������Ƶ:www.yuanzige.com
 * ������̳:www.openedv.com
 * ��˾��ַ:www.alientek.com
 * �����ַ:openedv.taobao.com
 *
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
#include <stdio.h>


/******************************************************************************************************/
/*FreeRTOS����*/

/* START_TASK ���� ����
 * ����: ������ �������ȼ� ��ջ��С ��������
 */
#define START_TASK_PRIO         5           /* �������ȼ� */
#define START_STK_SIZE          512         /* �����ջ��С (增加到512字=2KB) */
TaskHandle_t StartTask_Handler;             /* ������ */
void start_task(void *pvParameters);        /* ������ */

/* LWIP_DEMO ���� ����
 * ����: ������ �������ȼ� ��ջ��С ��������
 */
#define LWIP_DMEO_TASK_PRIO     11          /* �������ȼ� */
#define LWIP_DMEO_STK_SIZE      1024        /* �����ջ��С (增加到1024字=4KB) */
TaskHandle_t LWIP_Task_Handler;             /* ������ */
void lwip_demo_task(void *pvParameters);    /* ������ */

/* LED_TASK ���� ����
 * ����: ������ �������ȼ� ��ջ��С ��������
 */
#define LED_TASK_PRIO           10          /* �������ȼ� */
#define LED_STK_SIZE            256         /* �����ջ��С (增加到256字=1KB) */
TaskHandle_t LEDTask_Handler;               /* ������ */
void led_task(void *pvParameters);          /* ������ */

/* SENSOR_TASK ���� ����
 * ����: ������ �������ȼ� ��ջ��С ��������
 */
#define SENSOR_TASK_PRIO        9           /* �������ȼ� */
#define SENSOR_STK_SIZE         512         /* �����ջ��С (512字=2KB) */
TaskHandle_t SensorTask_Handler;            /* ������ */

/* ALARM_TASK ���� ����
 * ����: ������ �������ȼ� ��ջ��С ��������
 */
#define ALARM_TASK_PRIO         8           /* �������ȼ� */
#define ALARM_STK_SIZE          384         /* �����ջ��С (384字=1.5KB) */
TaskHandle_t AlarmTask_Handler;             /* ������ */
/******************************************************************************************************/


/**
 * @breif       ����UI
 * @param       mode :  bit0:0,������;1,����ǰ�벿��UI
 *                      bit1:0,������;1,���غ�벿��UI
 * @retval      ��
 */
void lwip_test_ui(uint8_t mode)
{
    uint8_t speed;
    uint8_t buf[30];
    
    if (mode & 1<< 0)
    {
        lcd_show_string(6, 10, 200, 32, 32, "STM32", DARKBLUE);
        lcd_show_string(6, 40, lcddev.width, 24, 24, "lwIP Ping Test", DARKBLUE);
        lcd_show_string(6, 70, 200, 16, 16, "ATOM@ALIENTEK", DARKBLUE);
    }
    
    if (mode & 1 << 1)
    {
        lcd_show_string(5, 110, 200, 16, 16, "lwIP Init Successed", MAGENTA);
        
        if (g_lwipdev.dhcpstatus == 2)
        {
            sprintf((char*)buf,"DHCP IP:%d.%d.%d.%d",g_lwipdev.ip[0],g_lwipdev.ip[1],g_lwipdev.ip[2],g_lwipdev.ip[3]);     /* ��ʾ��̬IP��ַ */
        }
        else
        {
            sprintf((char*)buf,"Static IP:%d.%d.%d.%d",g_lwipdev.ip[0],g_lwipdev.ip[1],g_lwipdev.ip[2],g_lwipdev.ip[3]);    /* ��ӡ��̬IP��ַ */
        }
        
        lcd_show_string(5, 130, 200, 16, 16, (char*)buf, MAGENTA);
        
        speed = ethernet_chip_get_speed();      /* �õ����� */
        
        if (speed)
        {
            lcd_show_string(5, 150, 200, 16, 16, "Ethernet Speed:100M", MAGENTA);
        }
        else
        {
            lcd_show_string(5, 150, 200, 16, 16, "Ethernet Speed:10M", MAGENTA);
        }
    }
}

/**
 * @breif       freertos_demo
 * @param       ��
 * @retval      ��
 */
void freertos_demo(void)
{
    /* start_task���� */
    xTaskCreate((TaskFunction_t )start_task,
                (const char *   )"start_task",
                (uint16_t       )START_STK_SIZE,
                (void *         )NULL,
                (UBaseType_t    )START_TASK_PRIO,
                (TaskHandle_t * )&StartTask_Handler);

    vTaskStartScheduler(); /* ����������� */
}

/**
 * @brief       start_task
 * @param       pvParameters : �������(δ�õ�)
 * @retval      ��
 */
void start_task(void *pvParameters)
{
    pvParameters = pvParameters;
    
    printf("[RTOS] Scheduler started\r\n");
    
    g_lwipdev.lwip_display_fn = lwip_test_ui;
    
    g_lwipdev.lwip_display_fn = lwip_test_ui;
    
    lwip_test_ui(1);    /* ���غ�ǰ����UI */
    
    printf("[lwIP] Initializing network stack...\r\n");
    
    while (lwip_comm_init() != 0)
    {
        printf("[lwIP] Init failed! Retrying...\r\n");
        lcd_show_string(30, 110, 200, 16, 16, "lwIP Init failed!!", RED);
        delay_ms(500);
        lcd_fill(30, 50, 200 + 30, 50 + 16, WHITE);
        lcd_show_string(30, 110, 200, 16, 16, "Retrying...       ", RED);
        delay_ms(500);
        LED1_TOGGLE();
    }
    
    printf("[lwIP] Network stack ready\r\n");
    
    /* ��ʾ��ʼ���ɹ� */
    lwip_test_ui(2);    /* ���غ�벿��UI */
    
    /* 打印网络配置信息 */
    printf("\r\n");
    printf("========================================\r\n");
    printf("   Network Configuration\r\n");
    printf("========================================\r\n");
    
#if LWIP_DHCP
    printf("DHCP         : Enabled\r\n");
    printf("Status       : Waiting for DHCP...\r\n");
    
    /* ���DHCP��ʹ�ܣ��ȴ�DHCP��ȡ�ɹ�/��ʱ */
    while ((g_lwipdev.dhcpstatus != 2)&&(g_lwipdev.dhcpstatus != 0XFF))
    {
        vTaskDelay(5);
    }
    
    if (g_lwipdev.dhcpstatus == 2)
    {
        printf("DHCP Status  : Success\r\n");
    }
    else
    {
        printf("DHCP Status  : Timeout (using static IP)\r\n");
    }
#else
    printf("DHCP         : Disabled\r\n");
#endif
    
    printf("IP Address   : %d.%d.%d.%d\r\n", g_lwipdev.ip[0], g_lwipdev.ip[1], g_lwipdev.ip[2], g_lwipdev.ip[3]);
    printf("Netmask      : %d.%d.%d.%d\r\n", g_lwipdev.netmask[0], g_lwipdev.netmask[1], g_lwipdev.netmask[2], g_lwipdev.netmask[3]);
    printf("Gateway      : %d.%d.%d.%d\r\n", g_lwipdev.gateway[0], g_lwipdev.gateway[1], g_lwipdev.gateway[2], g_lwipdev.gateway[3]);
    printf("MAC Address  : %02X:%02X:%02X:%02X:%02X:%02X\r\n", 
           g_lwipdev.mac[0], g_lwipdev.mac[1], g_lwipdev.mac[2],
           g_lwipdev.mac[3], g_lwipdev.mac[4], g_lwipdev.mac[5]);
    
    uint8_t speed = ethernet_chip_get_speed();
    printf("Link Speed   : %s\r\n", speed ? "100 Mbps" : "10 Mbps");
    printf("========================================\r\n\r\n");
    
    printf("[RTOS] Creating application tasks...\r\n");
    
    taskENTER_CRITICAL();           /* �����ٽ��� */

    /* ����lwIP���� */
    xTaskCreate((TaskFunction_t )lwip_demo_task,
                (const char*    )"lwip_demo_task",
                (uint16_t       )LWIP_DMEO_STK_SIZE, 
                (void*          )NULL,
                (UBaseType_t    )LWIP_DMEO_TASK_PRIO,
                (TaskHandle_t*  )&LWIP_Task_Handler);
    printf("  - lwIP task (Priority: %d, Stack: %d bytes)\r\n", LWIP_DMEO_TASK_PRIO, LWIP_DMEO_STK_SIZE * 4);

    /* LED�������� */
    xTaskCreate((TaskFunction_t )led_task,
                (const char*    )"led_task",
                (uint16_t       )LED_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )LED_TASK_PRIO,
                (TaskHandle_t*  )&LEDTask_Handler);
    printf("  - LED task (Priority: %d, Stack: %d bytes)\r\n", LED_TASK_PRIO, LED_STK_SIZE * 4);
    
    /* �������ݲɼ����� */
    xTaskCreate((TaskFunction_t )sensor_task,
                (const char*    )"sensor_task",
                (uint16_t       )SENSOR_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )SENSOR_TASK_PRIO,
                (TaskHandle_t*  )&SensorTask_Handler);
    printf("  - Sensor task (Priority: %d, Stack: %d bytes)\r\n", SENSOR_TASK_PRIO, SENSOR_STK_SIZE * 4);
    
    /* ���������� */
    xTaskCreate((TaskFunction_t )alarm_task,
                (const char*    )"alarm_task",
                (uint16_t       )ALARM_STK_SIZE,
                (void*          )NULL,
                (UBaseType_t    )ALARM_TASK_PRIO,
                (TaskHandle_t*  )&AlarmTask_Handler);
    printf("  - Alarm task (Priority: %d, Stack: %d bytes)\r\n", ALARM_TASK_PRIO, ALARM_STK_SIZE * 4);
    
    printf("\r\n");
    printf("========================================\r\n");
    printf("   System Ready!\r\n");
    printf("========================================\r\n");
    printf("You can now ping: %d.%d.%d.%d\r\n", g_lwipdev.ip[0], g_lwipdev.ip[1], g_lwipdev.ip[2], g_lwipdev.ip[3]);
    printf("========================================\r\n\r\n");
                
    vTaskDelete(StartTask_Handler); /* ɾ����ʼ���� */
    taskEXIT_CRITICAL();            /* �˳��ٽ��� */
    
}

/**
 * @brief       lwIP��������
 * @param       pvParameters : �������(δ�õ�)
 * @retval      ��
 */
void lwip_demo_task(void *pvParameters)
{
    pvParameters = pvParameters;
    
    uint8_t t = 0;
    
    while (1)
    {
        t ++;
        
        if ((t % 40) == 0)
        {
            LED0_TOGGLE();    /* ��תһ��LED0 */
        }
        
        vTaskDelay(5);
    }
}

/**
 * @brief       ϵͳ������
 * @param       pvParameters : �������(δ�õ�)
 * @retval      ��
 */
void led_task(void *pvParameters)
{
    pvParameters = pvParameters;
    
    while (1)
    {
        LED1_TOGGLE();
        vTaskDelay(1000);
    }
}


