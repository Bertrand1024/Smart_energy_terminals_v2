/**
 * @file gui_task.h
 * @brief Smart Energy Terminal GUI 任务 (V1 风格复刻版)
 */

#ifndef __GUI_TASK_H
#define __GUI_TASK_H

#include <stdint.h>

/* GUI 刷新周期 (ms) */
#define GUI_REFRESH_PERIOD  100

/* API 接口 */
void GUI_Init(void);
void GUI_Update(void);

/* FreeRTOS 任务入口 */
void gui_task(void *pvParameters);

#endif /* __GUI_TASK_H */
