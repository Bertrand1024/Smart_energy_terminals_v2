/**
 ****************************************************************************************************
 * @file        alarm_task.c
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       报警管理任务实现
 ****************************************************************************************************
 */

#include "alarm_task.h"
#include "relay/relay.h"
#include "sensor_task.h"
#include "system_config.h"  /* For default threshold definitions */
#include "storage/storage.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

/* Default alarm thresholds (can be overridden by Modbus/config) */
static alarm_threshold_t alarm_threshold = {
    .voltage_max = ALARM_DEF_VOLTAGE_MAX,
    .voltage_min = ALARM_DEF_VOLTAGE_MIN,
    .current_min = ALARM_DEF_CURRENT_MIN,
    .power_max = ALARM_DEF_POWER_MAX,
};

/* 报警动作配置 */
static alarm_action_t alarm_action = {
    .relay_enable = 1,     /* 启用继电器断电 */
    .led_enable = 1,       /* 启用LED闪烁 */
    .buzzer_enable = 0,    /* 蜂鸣器暂未实现 */
};

/* 当前报警状态 */
static uint8_t alarm_status = ALARM_NONE;

/* 报警持续计数（防抖） */
static uint8_t alarm_counter[4] = {0};
#define ALARM_DEBOUNCE_COUNT 3  /* 连续3次才触发 */

/**
 * @brief 报警系统初始化
 */
void alarm_init(void)
{
    alarm_status = ALARM_NONE;
    memset(alarm_counter, 0, sizeof(alarm_counter));
    printf("[INFO] Alarm system ready\r\n");
    printf("[INFO] Limits: V[%.1f-%.1f] I_min[%.3f] P_max[%.1f]\r\n",
           alarm_threshold.voltage_min, alarm_threshold.voltage_max,
           alarm_threshold.current_min, alarm_threshold.power_max);
}

/**
 * @brief 设置报警阈值
 */
void alarm_set_threshold(alarm_threshold_t *threshold)
{
    if (threshold != NULL)
    {
        memcpy(&alarm_threshold, threshold, sizeof(alarm_threshold_t));
        printf("[Alarm] Threshold updated\r\n");
    }
}

/**
 * @brief 获取报警阈值
 */
void alarm_get_threshold(alarm_threshold_t *threshold)
{
    if (threshold != NULL)
    {
        memcpy(threshold, &alarm_threshold, sizeof(alarm_threshold_t));
    }
}

/**
 * @brief 检查报警条件（基于电流阈值控制继电器）
 * @param data 传感器数据
 * @return 报警状态位
 * 
 * 逻辑：当负载1电流 <= 0.013A时，断开负载2（继电器OFF）+ 欠流报警
 *       当负载1电流 > 0.013A时，开启负载2（继电器ON）
 */
uint8_t alarm_check(sensor_data_t *data)
{
    static uint8_t last_relay_state = 0xFF;  /* 记录上次继电器状态，避免重复打印 */
    uint8_t new_alarm = ALARM_NONE;
    
    /* 1. 过压检测 */
    if (data->voltage > alarm_threshold.voltage_max)
    {
        alarm_counter[0]++;
        if (alarm_counter[0] >= ALARM_DEBOUNCE_COUNT)
        {
            new_alarm |= ALARM_OVER_VOLTAGE;
            alarm_counter[0] = ALARM_DEBOUNCE_COUNT;
        }
    }
    else
    {
        alarm_counter[0] = 0;
    }
    
    /* 2. 欠压检测 */
    if (data->voltage < alarm_threshold.voltage_min)
    {
        alarm_counter[1]++;
        if (alarm_counter[1] >= ALARM_DEBOUNCE_COUNT)
        {
            new_alarm |= ALARM_UNDER_VOLTAGE;
            alarm_counter[1] = ALARM_DEBOUNCE_COUNT;
        }
    }
    else
    {
        alarm_counter[1] = 0;
    }
    
    /* 3. 欠流检测 + 继电器控制 */
    if (data->current <= alarm_threshold.current_min)
    {
        alarm_counter[2]++;
        if (alarm_counter[2] >= ALARM_DEBOUNCE_COUNT)
        {
            new_alarm |= ALARM_UNDER_CURRENT;
            alarm_counter[2] = ALARM_DEBOUNCE_COUNT;
            
            /* 欠流：断开负载2 */
            if (last_relay_state != RELAY_OFF)
            {
                relay_set(RELAY_OFF);
                printf("[WARN] Under-current (%.3fA) -> Relay OFF (Load 2 Disconnected)\r\n", 
                       data->current);
                last_relay_state = RELAY_OFF;
            }
        }
    }
    else
    {
        alarm_counter[2] = 0;
        
        /* 电流正常：开启负载2 */
        if (last_relay_state != RELAY_ON)
        {
            relay_set(RELAY_ON);
            printf("[INFO] Current normal (%.3fA) -> Relay ON (Load 2 Connected)\r\n", 
                   data->current);
            last_relay_state = RELAY_ON;
        }
    }
    
    /* 4. 过功率检测 */
    if (data->power > alarm_threshold.power_max)
    {
        alarm_counter[3]++;
        if (alarm_counter[3] >= ALARM_DEBOUNCE_COUNT)
        {
            new_alarm |= ALARM_OVER_POWER;
            alarm_counter[3] = ALARM_DEBOUNCE_COUNT;
        }
    }
    else
    {
        alarm_counter[3] = 0;
    }
    
    /* 更新报警状态 */
    if (new_alarm != alarm_status)
    {
        alarm_status = new_alarm;
        if (alarm_status != ALARM_NONE)
        {
            printf("[ALARM] Status=0x%02X: ", alarm_status);
            if (alarm_status & ALARM_OVER_VOLTAGE)  printf("过压 ");
            if (alarm_status & ALARM_UNDER_VOLTAGE) printf("欠压 ");
            if (alarm_status & ALARM_UNDER_CURRENT) printf("欠流 ");
            if (alarm_status & ALARM_OVER_POWER)    printf("过功率 ");
            printf("\r\n");
        }
        else
        {
            printf("[INFO] Alarm cleared\r\n");
        }
    }
    
    return alarm_status;
}

/**
 * @brief 获取当前报警状态
 */
uint8_t alarm_get_status(void)
{
    return alarm_status;
}

/**
 * @brief 清除报警状态
 */
void alarm_clear(void)
{
    alarm_status = ALARM_NONE;
    memset(alarm_counter, 0, sizeof(alarm_counter));
    relay_set(RELAY_ON);  /* 恢复供电 */
    printf("[Alarm] Status cleared\r\n");
}

/**
 * @brief 报警管理任务
 * @param pvParameters 未使用
 */
void alarm_task(void *pvParameters)
{
    sensor_data_t sensor_data;
    
    /* Waiting for data... */
    
    /* 等待传感器任务创建队列 */
    while (xQueue_Data == NULL)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    printf("[Alarm] Queue ready\r\n");
    
    /* 初始化报警系统 */
    alarm_init();
    
    /* 任务循环 - 100ms周期 */
    for (;;)
    {
        /* 从队列读取传感器数据 */
        if (xQueueReceive(xQueue_Data, &sensor_data, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            /* 检查报警条件 */
            alarm_check(&sensor_data);
        }
        
        /* 100ms周期 */
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
