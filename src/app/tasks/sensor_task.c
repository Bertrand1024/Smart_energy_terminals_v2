/**
 ****************************************************************************************************
 * @file        sensor_task.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       传感器数据采集任务实现
 ****************************************************************************************************
 */

#include "sensor_task.h"
#include "ina226/ina226.h"
#include "storage/storage.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

/* 滑动平均滤波器参数 */
#define FILTER_SIZE 10

/* 滤波器缓冲区 */
static float voltage_buf[FILTER_SIZE] = {0};
static float current_buf[FILTER_SIZE] = {0};
static float power_buf[FILTER_SIZE] = {0};
static uint8_t filter_index = 0;

/* 电能累计 */
static float total_energy_wh = 0.0f;
static uint32_t last_time_ms = 0;

/* 数据队列 */
QueueHandle_t xQueue_Data = NULL;
QueueHandle_t xQueue_GUI  = NULL;

/* 全局传感器数据 (供Modbus读取) */
sensor_data_t g_SensorData = {0};

/**
 * @brief 能量累计清零 (供Modbus调用)
 */
void sensor_reset_energy(void)
{
    taskENTER_CRITICAL();
    total_energy_wh = 0.0f;
    g_SensorData.energy = 0.0f;
    taskEXIT_CRITICAL();
    printf("[Sensor] Energy reset to 0\r\n");
}

/**
 * @brief 滑动平均滤波
 * @param buf 缓冲区
 * @param new_value 新值
 * @return 滤波后的值
 */
static float moving_average(float *buf, float new_value)
{
    buf[filter_index] = new_value;
    
    float sum = 0.0f;
    for (int i = 0; i < FILTER_SIZE; i++)
    {
        sum += buf[i];
    }
    
    return sum / FILTER_SIZE;
}

/**
 * @brief 传感器数据采集任务
 * @param pvParameters 未使用
 */
void sensor_task(void *pvParameters)
{
    INA226_Data_t raw_data;
    sensor_data_t sensor_data;
    
    printf("[Sensor] Task started\r\n");
    
    /* 立即创建数据队列 (队列长度10) */
    xQueue_Data = xQueueCreate(10, sizeof(sensor_data_t));
    xQueue_GUI  = xQueueCreate(10, sizeof(sensor_data_t));
    if (xQueue_Data == NULL || xQueue_GUI == NULL)
    {
        printf("[Sensor] Queue create failed!\r\n");
        vTaskDelete(NULL);
        return;
    }
    printf("[Sensor] Queues created (Alarm & GUI)\r\n");
    
    /* 等待系统稳定 (延时2秒) */
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    /* 初始化INA226 */
    if (ina226_init() != 0)
    {
        printf("[Sensor] INA226 init failed!\r\n");
        vTaskDelete(NULL);
        return;
    }
    printf("[Sensor] INA226 initialized\r\n");
    
    /* 初始化时间戳 */
    last_time_ms = xTaskGetTickCount();
    
    /* 恢复上次保存的电能值 */
    total_energy_wh = g_SysParam.last_energy;
    printf("[Sensor] Energy Restored: %.4f Wh\r\n", total_energy_wh);
    
    /* 任务循环 - 20ms周期 */
    for (;;)
    {
        /* 读取INA226原始数据 */
        if (ina226_read_data(&raw_data) == 0)
        {
            /* 滑动平均滤波 */
            float filtered_voltage = moving_average(voltage_buf, raw_data.voltage);
            float filtered_current = moving_average(current_buf, raw_data.current);
            float filtered_power = moving_average(power_buf, raw_data.power);
            
            /* 计算电能累计 (Wh) */
            uint32_t current_time_ms = xTaskGetTickCount();
            
            /* Guard against time rollover or reset to prevent massive energy jumps */
            if (current_time_ms < last_time_ms)
            {
                last_time_ms = current_time_ms; // Reset baseline
            }
            
            float delta_time_h = (current_time_ms - last_time_ms) / 3600000.0f;
            total_energy_wh += filtered_power * delta_time_h;
            last_time_ms = current_time_ms;
             
            /* 更新滤波器索引 */
            filter_index = (filter_index + 1) % FILTER_SIZE;
            
            /* 填充传感器数据 */
            sensor_data.voltage = filtered_voltage;
            sensor_data.current = filtered_current;
            sensor_data.power = filtered_power;
            sensor_data.energy = total_energy_wh;
            sensor_data.timestamp = current_time_ms;
            
            /* 更新全局数据 (临界区保护) */
            taskENTER_CRITICAL();
            g_SensorData = sensor_data;
            taskEXIT_CRITICAL();
            
            /* 发送到报警队列 */
            if (uxQueueSpacesAvailable(xQueue_Data) == 0)
            {
                sensor_data_t dummy;
                xQueueReceive(xQueue_Data, &dummy, 0);
            }
            xQueueSend(xQueue_Data, &sensor_data, 0);

            /* 发送到GUI队列 */
            if (uxQueueSpacesAvailable(xQueue_GUI) == 0)
            {
                sensor_data_t dummy;
                xQueueReceive(xQueue_GUI, &dummy, 0);
            }
            xQueueSend(xQueue_GUI, &sensor_data, 0);
            
            /* 调试输出 (每1秒输出一次) */
            static uint32_t last_print = 0;
            if (current_time_ms - last_print >= 1000)
            {
                printf("[DATA] %.2fV | %.3fA | %.2fW | %.4fWh\r\n",
                       filtered_voltage, filtered_current, filtered_power, total_energy_wh);
                last_print = current_time_ms;
            }
            
            /* 历史数据存储 (每10秒，用于测试) */
            #define SAVE_INTERVAL_MS 10000 
            static uint32_t last_save = 0;
            if (current_time_ms - last_save >= SAVE_INTERVAL_MS)
            {
                /* 1. 写入历史记录 (Sector 1-3) */
                sensor_record_t record;
                record.timestamp = current_time_ms;
                record.voltage = filtered_voltage;
                record.current = filtered_current;
                record.power = filtered_power;
                record.energy = total_energy_wh;
                storage_write_history(&record);
                
                /* 2. 更新系统参数 (Sector 0) - 用于上电恢复 */
                storage_backup_energy(total_energy_wh);
                
                last_save = current_time_ms;
            }
        }
        else
        {
            printf("[Sensor] INA226 read error!\r\n");
        }
        
        /* 20ms周期延时 */
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
