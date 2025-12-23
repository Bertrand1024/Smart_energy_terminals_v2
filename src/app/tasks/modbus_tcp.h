/**
 ****************************************************************************************************
 * @file        modbus_tcp.h
 * @author      Smart Energy Terminal Team
 * @version     V1.0
 * @date        2025-12-23
 * @brief       Modbus TCP Server Task Header
 ****************************************************************************************************
 */

#ifndef __MODBUS_TCP_H
#define __MODBUS_TCP_H

#include "FreeRTOS.h"
#include "task.h"

/* Modbus TCP Task Configuration */
#define MODBUS_TASK_PRIO        6       /* Lower than GUI(7) and Sensor(9) but running */
#define MODBUS_STK_SIZE         1024    /* Adequate for TCP buffer handling */

/* Function Prototypes */
void modbus_task(void *pvParameters);

#endif /* __MODBUS_TCP_H */
