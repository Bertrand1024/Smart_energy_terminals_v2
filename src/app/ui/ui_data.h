/**
 * @file    ui_data.h
 * @brief   UI数据结构定义 - 实现UI与硬件解耦
 */

#ifndef __UI_DATA_H
#define __UI_DATA_H

#include <stdint.h>

/**
 * @brief UI显示数据结构
 * 所有需要在LCD上显示的数据都通过此结构传递
 */
typedef struct {
    /* 传感器数据 */
    float voltage;          /* 电压 (V) */
    float current;          /* 电流 (A) */
    float power;            /* 功率 (W) */
    float energy;           /* 电能 (Wh) */
    
    /* 系统状态 */
    uint8_t alarm_active;   /* 报警状态 0=正常 1=报警 */
    uint8_t relay_state;    /* 继电器状态 0=OFF 1=ON */
    uint8_t network_up;     /* 网络连接 0=断开 1=连接 */
    char ip_addr[16];       /* IP地址字符串 */
    
    /* 配置参数 */
    uint8_t sample_rate;    /* 采样频率 (Hz) */
    float alarm_threshold;  /* 报警阈值 (mA) */
    uint8_t brightness;     /* 屏幕亮度 (%) */
} ui_display_data_t;

/* 全局UI数据实例 (在gui_manager.c中定义) */
extern ui_display_data_t g_ui_data;

/* 数据更新接口 */
void UI_UpdateSensorData(float v, float i, float p, float e);
void UI_UpdateAlarmState(uint8_t active);
void UI_UpdateRelayState(uint8_t state);
void UI_UpdateNetworkState(uint8_t up, const char *ip);

/* 配置回调 */
typedef void (*ui_config_callback_t)(void);
void UI_RegisterEnergyResetCallback(ui_config_callback_t cb);
void UI_TriggerEnergyReset(void);

#endif /* __UI_DATA_H */
