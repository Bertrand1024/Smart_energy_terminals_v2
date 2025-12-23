/**
 * @file    ui_data.c
 * @brief   UI数据管理实现
 */

#include "ui_data.h"
#include <string.h>

/* 全局UI数据实例 */
ui_display_data_t g_ui_data = {
    .voltage = 0.0f,
    .current = 0.0f,
    .power = 0.0f,
    .energy = 0.0f,
    .alarm_active = 0,
    .relay_state = 0,
    .network_up = 0,
    .ip_addr = "0.0.0.0",
    .sample_rate = 10,
    .alarm_threshold = 20.0f,
    .brightness = 80
};

/* 能量清零回调 */
static ui_config_callback_t energy_reset_cb = NULL;

void UI_UpdateSensorData(float v, float i, float p, float e) {
    g_ui_data.voltage = v;
    g_ui_data.current = i;
    g_ui_data.power = p;
    g_ui_data.energy = e;
}

void UI_UpdateAlarmState(uint8_t active) {
    g_ui_data.alarm_active = active;
}

void UI_UpdateRelayState(uint8_t state) {
    g_ui_data.relay_state = state;
}

void UI_UpdateNetworkState(uint8_t up, const char *ip) {
    g_ui_data.network_up = up;
    if (ip) {
        strncpy(g_ui_data.ip_addr, ip, sizeof(g_ui_data.ip_addr) - 1);
        g_ui_data.ip_addr[sizeof(g_ui_data.ip_addr) - 1] = '\0';
    }
}

void UI_RegisterEnergyResetCallback(ui_config_callback_t cb) {
    energy_reset_cb = cb;
}

void UI_TriggerEnergyReset(void) {
    if (energy_reset_cb) {
        energy_reset_cb();
    }
}
