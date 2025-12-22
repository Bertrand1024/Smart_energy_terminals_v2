/**
 ****************************************************************************************************
 * @file        i2c.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-22
 * @brief       I2C驱动
 ****************************************************************************************************
 */

#ifndef __I2C_H
#define __I2C_H

#include "sys/sys.h"

/* 外部变量 */
extern I2C_HandleTypeDef hi2c1;

/* 函数声明 */
void i2c_init(void);

#endif /* __I2C_H */
