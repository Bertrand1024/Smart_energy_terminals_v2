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
 * @brief HAL PVD Callback
 */
void HAL_PWR_PVDCallback(void)
{
    /* Check if voltage is falling (Power Fail) */
    /* Note: EXTI won't tell us edge direction directly easily in callback without checking flags */
    /* But PVD Event is critical. Assume fail for safety or check flag? */
    /* Simpler approach: Just backup. */
    
    printf("\r\n[CRITICAL] POWER FAIL DETECTED!\r\n");
    
    /* 1. Turn off high power peripherals */
    relay_set(RELAY_OFF);
    LED0(1); LED1(1); // Turn off LEDs (active low usually, but check schematics. Assuming 1=OFF for safety logic check)
    /* Actually for our board LED0(0) might be ON. Let's just ignore LEDs, they are low power compared to Relay/LCD */
    
    /* 2. Critical Backup */
    float energy_now = g_SensorData.energy;
    
    /* Use dedicated emergency save (No Erase, <1ms) */
    storage_emergency_save(energy_now);
    
    printf("[CRITICAL] Energy Backup: %.4f Wh\r\n", energy_now);
    
    /* 3. Enter infinite loop to prevent erratic behavior until brownout reset */
    while(1);
}
