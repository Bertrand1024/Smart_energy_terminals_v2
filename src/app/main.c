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
#include "relay/relay.h"
#include "spi/spi.h"
#include "w25q128/w25q128.h"
#include "storage/storage.h"
#include "pvd/pvd.h"
#include "sensor_task.h"
#include "freertos_demo.h"

int main(void)
{
    /* Set Vector Table Offset to 0x4000 (App Start Address) */
    SCB->VTOR = 0x08004000;
    
    /* Re-enable interrupts (disabled by bootloader) */
    __enable_irq();

    HAL_Init();
    sys_stm32_clock_init(336, 8, 2, 7);
    delay_init(168);
    usart_init(115200);
    
    printf("\r\n");
    printf("╔═══════════════════════════════════════════════════════╗\r\n");
    printf("║          Smart Energy Terminal  V2.1 OTA Test         ║\r\n");
    printf("╚═══════════════════════════════════════════════════════╝\r\n");
    printf("[SYS] CPU Clock    : 168 MHz\r\n");
    printf("[SYS] UART Baudrate: 115200 bps\r\n");
    printf("---------------------------------------------------------\r\n");
    
    led_init();
    lcd_init();
    key_init();
    sram_init();

    /* Test External SRAM before using it */
    uint32_t *extsram_test = (uint32_t*)0x68000000;
    uint32_t test_pattern = 0xA5A5A5A5;
    uint32_t test_read = 0;

    *extsram_test = test_pattern;
    test_read = *extsram_test;

    if (test_read == test_pattern) {
        printf("[OK] External SRAM Detected (1MB)\r\n");
        my_mem_init(SRAMIN);
        my_mem_init(SRAMEX);
        my_mem_init(SRAMCCM);
    } else {
        printf("[ERR] External SRAM NOT DETECTED!\r\n");
        printf("[ERR] W:0x%08X R:0x%08X\r\n", test_pattern, test_read);
        printf("[SYS] Running in INTERNAL SRAM ONLY mode!\r\n");
        /* Only initialize internal SRAM */
        my_mem_init(SRAMIN);
        my_mem_init(SRAMCCM);
        /* DO NOT initialize SRAMEX - it would cause HardFault */
    }

    i2c_init();
    relay_init();
    spi1_init();

    printf("[OK] Hardware peripherals initialized\r\n");
    
    if (W25Q128_Init() == 0)
    {
        printf("[OK] W25Q128 Found, ID: 0x%04X\r\n", W25Q128_ReadID());
        storage_init();
        
        /* Apply System Parameters */
        if (g_SysParam.relay_state) relay_set(RELAY_ON);
        else relay_set(RELAY_OFF);
        
        /* Restore Energy Backup */
        if (g_SysParam.last_energy > 0.1f)
        {
            g_SensorData.energy = g_SysParam.last_energy;
            printf("[INFO] Energy Restored: %.4f Wh\r\n", g_SensorData.energy);
        }
        
        printf("[INFO] Relay State Restored: %s\r\n", g_SysParam.relay_state ? "ON" : "OFF");
        
        /* Initialize PVD for Power Fail Protection */
        pvd_init();
    }
    else
    {
        printf("[ERR] W25Q128 Not Found! Storage Disabled.\r\n");
    }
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
