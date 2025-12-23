/**
 ****************************************************************************************************
 * @file        sensor_task.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       传感器数据采集任务
 ****************************************************************************************************
 */

#ifndef __SENSOR_TASK_H
#define __SENSOR_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdint.h>

/* 传感器数据结构 */
typedef struct {
    float voltage;      /* 电压 (V) */
    float current;      /* 电流 (A) */
    float power;        /* 功率 (W) */
    float energy;       /* 电能 (Wh) */
    uint32_t timestamp; /* 时间戳 (ms) */
} sensor_data_t;

/* 外部变量 */
extern QueueHandle_t xQueue_Data;
extern QueueHandle_t xQueue_GUI;
extern sensor_data_t g_SensorData; /* Global Sensor Data for Modbus */

/* 函数声明 */
void sensor_task(void *pvParameters);

#endif /* __SENSOR_TASK_H */
