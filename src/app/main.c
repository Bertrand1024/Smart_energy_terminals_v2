/*
 * @Author: 胡明豪 huminghao@henu.edu.cn
 * @Date: 2025-12-21 18:12:36
 * @LastEditors: 胡明豪 huminghao@henu.edu.cn
 * @LastEditTime: 2025-12-22 14:32:48
 * @FilePath: \Smart_energy_terminals_v2\src\app\main.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
/**
 ****************************************************************************************************
 * @file        main.c
 * @author      ����ԭ���Ŷ�(ALIENTEK)
 * @version     V1.0
 * @date        2022-5-04
 * @brief       lwIP+FreeRTOS����ϵͳ��ֲ ʵ��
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

#include "sys/sys.h"
#include "usart/usart.h"
#include "delay/delay.h"
#include "led/led.h"
#include "lcd/lcd.h"
#include <stdio.h>
// #include "usmart.h"  // USMART removed - optional debug tool
#include "key/key.h"
#include "sram/sram.h"
#include "malloc.h"
#include "freertos_demo.h"


int main(void)
{
    HAL_Init();                         /* ��ʼ��HAL�� */
    sys_stm32_clock_init(336, 8, 2, 7); /* ����ʱ��,168Mhz */
    delay_init(168);                    /* ��ʱ��ʼ�� */
    usart_init(115200);                 /* ���ڳ�ʼ��Ϊ115200 */
    
    /* 串口调试信息 */
    printf("\r\n========================================\r\n");
    printf("  Smart Energy Terminal V2.0\r\n");
    printf("  System Initializing...\r\n");
    printf("========================================\r\n");
    printf("CPU Clock: 168MHz\r\n");
    printf("USART1: 115200 bps\r\n");
    
    // usmart_dev.init(84);                /* 初始化USMART - removed */
    led_init();                         /* ��ʼ��LED */
    printf("LED: OK\r\n");
    
    lcd_init();                         /* ��ʼ��LCD */
    printf("LCD: OK\r\n");
    
    key_init();                         /* ��ʼ������ */
    printf("KEY: OK\r\n");
    
    sram_init();                        /* SRAM��ʼ�� */
    printf("External SRAM: OK\r\n");
    
    my_mem_init(SRAMIN);                /* ��ʼ���ڲ�SRAM�ڴ�� */
    printf("Internal RAM Pool: OK (20KB)\r\n");
    
    my_mem_init(SRAMEX);                /* ��ʼ���ⲿSRAM�ڴ�� */
    printf("External SRAM Pool: OK (800KB)\r\n");
    
    my_mem_init(SRAMCCM);               /* ��ʼ���ڲ�CCM�ڴ�� */
    printf("CCM RAM Pool: OK (40KB)\r\n");
    
    printf("\r\nStarting FreeRTOS + lwIP...\r\n");
    printf("========================================\r\n\r\n");

    freertos_demo();                    /* ����lwIP�������� */
}
