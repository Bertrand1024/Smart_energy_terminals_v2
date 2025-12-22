/**
 ****************************************************************************************************
 * @file        relay_test.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       继电器测试任务头文件
 ****************************************************************************************************
 */

#ifndef __RELAY_TEST_H
#define __RELAY_TEST_H

#include "FreeRTOS.h"
#include "task.h"

/* 函数声明 */
void relay_test_task(void *pvParameters);

#endif /* __RELAY_TEST_H */
