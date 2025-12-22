/**
 ****************************************************************************************************
 * @file        alarm_task.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       报警管理任务
 ****************************************************************************************************
 */

#ifndef __ALARM_TASK_H
#define __ALARM_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include "sensor_task.h"

/* 报警类型位定义 */
typedef enum {
    ALARM_NONE          = 0x00,  /* 无报警 */
    ALARM_OVER_VOLTAGE  = 0x01,  /* 过压 */
    ALARM_UNDER_VOLTAGE = 0x02,  /* 欠压 */
    ALARM_UNDER_CURRENT = 0x04,  /* 欠流（电流过低） */
    ALARM_OVER_POWER    = 0x08,  /* 过功率 */
} alarm_type_t;

/* 报警阈值配置 */
typedef struct {
    float voltage_max;   /* 过压阈值 (V) */
    float voltage_min;   /* 欠压阈值 (V) */
    float current_min;   /* 欠流阈值 (A) - 电流低于此值触发报警 */
    float power_max;     /* 过功率阈值 (W) */
} alarm_threshold_t;

/* 报警动作配置 */
typedef struct {
    uint8_t relay_enable;    /* 是否触发继电器断电 */
    uint8_t led_enable;      /* 是否触发LED闪烁 */
    uint8_t buzzer_enable;   /* 是否触发蜂鸣器（预留） */
} alarm_action_t;

/* 函数声明 */
void alarm_init(void);
void alarm_set_threshold(alarm_threshold_t *threshold);
void alarm_get_threshold(alarm_threshold_t *threshold);
uint8_t alarm_check(sensor_data_t *data);
uint8_t alarm_get_status(void);
void alarm_clear(void);
void alarm_task(void *pvParameters);

#endif /* __ALARM_TASK_H */
