/**
 ****************************************************************************************************
 * @file        main.c
 * @author      Smart Energy Terminal Team
 * @version     V2.0
 * @date        2025-12-22
 * @brief       系统主入口
 ****************************************************************************************************
 */

#include "sys/sys.h"
#include "usart/usart.h"
#include "delay/delay.h"
#include "led/led.h"
#include "lcd/lcd.h"
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "key/key.h"
#include "sram/sram.h"
#include "malloc.h"
#include "i2c/i2c.h"
#include "relay/relay.h"
#include "freertos_demo.h"

int main(void)
{
    HAL_Init();
    sys_stm32_clock_init(336, 8, 2, 7);
    delay_init(168);
    usart_init(115200);
    
    printf("\r\n");
    printf("╔═══════════════════════════════════════════════════════╗\r\n");
    printf("║          Smart Energy Terminal V2.0 (RTOS)            ║\r\n");
    printf("╚═══════════════════════════════════════════════════════╝\r\n");
    printf("[SYS] CPU Clock    : 168 MHz\r\n");
    printf("[SYS] UART Baudrate: 115200 bps\r\n");
    printf("---------------------------------------------------------\r\n");
    
    led_init();
    lcd_init();
    key_init();
    sram_init();
    
    my_mem_init(SRAMIN);
    my_mem_init(SRAMEX);
    my_mem_init(SRAMCCM);
    
    i2c_init();
    relay_init();
    
    printf("[OK] Hardware peripherals initialized\r\n");
    printf("[OK] Memory pools & I2C Bus ready\r\n");
    printf("[OK] Relay controller active\r\n");
    printf("---------------------------------------------------------\r\n");
    printf("[RTOS] Starting kernels...\r\n\r\n");

    freertos_demo();
    return 0;
}

/* FreeRTOS Hooks */

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    printf("\r\n[CRITICAL] Stack overflow in task: %s\r\n", pcTaskName);
    while(1);
}

void vApplicationMallocFailedHook(void)
{
    printf("\r\n[CRITICAL] Memory allocation failed!\r\n");
    while(1);
}
