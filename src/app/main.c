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
    // usmart_dev.init(84);                /* 初始化USMART - removed */
    led_init();                         /* ��ʼ��LED */
    lcd_init();                         /* ��ʼ��LCD */
    key_init();                         /* ��ʼ������ */
    sram_init();                        /* SRAM��ʼ�� */
    
    my_mem_init(SRAMIN);                /* ��ʼ���ڲ�SRAM�ڴ�� */
    my_mem_init(SRAMEX);                /* ��ʼ���ⲿSRAM�ڴ�� */
    my_mem_init(SRAMCCM);               /* ��ʼ���ڲ�CCM�ڴ�� */


    freertos_demo();                    /* ����lwIP�������� */
}
