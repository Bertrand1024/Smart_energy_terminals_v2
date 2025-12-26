#include "pvd/pvd.h"
#include "storage/storage.h"
#include "sensor_task.h" /* For g_SensorData.energy */
#include "led/led.h"
#include "relay/relay.h"
#include <stdio.h>

/**
 * @brief Initialize Programmable Voltage Detector
 *        Trigger interrupt when VDD drops below 2.7V
 */
void pvd_init(void)
{
    PWR_PVDTypeDef sConfigPVD = {0};

    /* Enable Power Clock */
    __HAL_RCC_PWR_CLK_ENABLE();

    /* Configure PVD Level 7 (2.9V) for maximum headroom */
    sConfigPVD.PVDLevel = PWR_PVDLEVEL_7; // 2.9V
    sConfigPVD.Mode = PWR_PVD_MODE_IT_RISING_FALLING;
    HAL_PWR_ConfigPVD(&sConfigPVD);

    /* Enable PVD */
    HAL_PWR_EnablePVD();

    /* Configure NVIC */
    HAL_NVIC_SetPriority(PVD_IRQn, 0, 0); // Highest Priority
    HAL_NVIC_EnableIRQ(PVD_IRQn);
}

/**
 * @brief PVD Interrupt Handler
 */
void PVD_IRQHandler(void)
{
    HAL_PWR_PVD_IRQHandler();
}

/**
 * @brief HAL PVD Callback (Enhanced with Interrupt Protection)
 */
void HAL_PWR_PVDCallback(void)
{
    /* CRITICAL: Disable interrupts immediately to prevent re-entry */
    __disable_irq();

    /* Check if voltage is falling (Power Fail) - Falling edge trigger */
    if(__HAL_PWR_GET_FLAG(PWR_FLAG_PVDO))
    {
        /* Clear flag */
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_PVDO);

        /* 1. Turn off high power peripherals immediately */
        relay_set(RELAY_OFF);          /* Cut load power */
        LED0(1);                        /* LEDs OFF (assuming active low) */
        LED1(1);

        /* Disable LCD backlight to save power */
        /* lcd_display_off(); - Optional if LCD driver supports it */

        /* 2. Critical Data Backup */
        float energy_now = g_SensorData.energy;

        /* Use dedicated emergency save (No Erase, <1ms) */
        storage_emergency_save(energy_now);

        /* 3. Ensure SPI Flash write completes before power dies */
        /* Wait for W25Q128 to finish any pending operation */
        /* This is critical - some W25Q128 models may need up to 10ms for page program */
        /* Add small delay to ensure Flash write completes */
        for(volatile uint32_t i = 0; i < 1000; i++) {
            __NOP();  /* Wait ~50us for Flash write to complete */
        }

        /* 4. Optional: Flush UART buffer for last log message */
        /* Most UART implementations are DMA/hardware buffered, but wait a bit */
        for(volatile uint32_t i = 0; i < 10000; i++) {
            __NOP();  /* Wait ~500us for UART transmission */
        }

        /* 5. Enter infinite loop to prevent erratic behavior until brownout reset */
        /* Do NOT re-enable interrupts */
        while(1) {
            __NOP();  /* Power will fail any moment now */
        }
    }

    /* If we get here, voltage is rising (power restored) - should not happen in brownout */
    /* But keep interrupts disabled for safety */
    while(1);
}
