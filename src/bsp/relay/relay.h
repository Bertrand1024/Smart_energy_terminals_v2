/**
 ****************************************************************************************************
 * @file        relay.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       继电器控制驱动
 ****************************************************************************************************
 */

#ifndef __RELAY_H
#define __RELAY_H

#include "sys/sys.h"

/* 继电器状态 */
typedef enum {
    RELAY_OFF = 0,  /* 断开 */
    RELAY_ON = 1    /* 吸合 */
} relay_state_t;

/* 函数声明 */
void relay_init(void);                  /* 初始化继电器 */
void relay_set(relay_state_t state);    /* 设置继电器状态 */
relay_state_t relay_get(void);          /* 获取继电器状态 */
void relay_toggle(void);                /* 翻转继电器状态 */

#endif /* __RELAY_H */
