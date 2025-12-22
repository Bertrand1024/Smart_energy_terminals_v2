/**
 * @file gui_task.c
 * @brief LCD GUI显示任务 - 修复波形重叠和闪烁
 */

#include "gui_task.h"
#include "sensor_task.h"
#include "alarm_task.h"
#include "relay/relay.h"
#include "lcd/lcd.h"
#include "lwip/netif.h"
#include "lwip_comm.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <string.h>

extern struct netif g_lwip_netif;

/* ============ 颜色定义 ============ */
#define COLOR_BG        WHITE
#define COLOR_TITLE     BLUE
#define COLOR_LABEL     BLACK
#define COLOR_VALUE     DARKBLUE
#define COLOR_OK        GREEN
#define COLOR_ALARM     RED
#define COLOR_BORDER    LIGHTBLUE
#define COLOR_GRID      LGRAY
#define COLOR_WAVE      BLUE

/* ============ 布局参数 ============ */
#define TITLE_Y         10
#define DATA_START_Y    60
#define DATA_LINE_H     45
#define LABEL_X         20
#define VALUE_X         140
#define UNIT_X          280
#define STATUS_Y        250
#define NET_Y           320

/* ============ 波形参数 ============ */
#define WAVE_GRAPH_X      50      /* 波形区域左边界 */
#define WAVE_GRAPH_Y      420     /* 波形区域上边界 */
#define WAVE_GRAPH_W      700     /* 波形区域宽度 */
#define WAVE_GRAPH_H      180     /* 波形区域高度 */
#define WAVE_DATA_COUNT   100     /* 环形缓冲区数据点数 */
#define WAVE_MIN_MA       12.0f   /* Y轴最小值 (mA) */
#define WAVE_MAX_MA       15.0f   /* Y轴最大值 (mA) */

/* ============ 状态变量 ============ */
static sensor_data_t gui_sensor_data = {0};
static uint8_t gui_alarm_status = 0;
static uint8_t gui_relay_state = 0;
static uint8_t gui_initialized = 0;

/* 状态缓存 - 仅在变化时重绘 */
static uint8_t last_relay_state = 0xFF;
static uint8_t last_alarm_status = 0xFF;
static uint8_t last_link_up = 0xFF;
static uint32_t last_ip_addr = 0xFFFFFFFF;

/* ============ 波形环形缓冲区 ============ */
static float wave_buffer[WAVE_DATA_COUNT];  /* 存储电流值 (安培) */
static uint16_t wave_head = 0;              /* 写入位置 */
static uint8_t wave_full = 0;               /* 缓冲区是否已满 */

/* ============================================================================
 *                              波形绘制核心函数
 * ============================================================================ */

/**
 * @brief 将电流值(mA)映射到Y像素坐标
 * @param current_mA 电流值(毫安)
 * @return Y坐标
 */
static uint16_t WaveGraph_MapToY(float current_mA) {
    /* 边界保护 */
    if (current_mA < WAVE_MIN_MA) current_mA = WAVE_MIN_MA;
    if (current_mA > WAVE_MAX_MA) current_mA = WAVE_MAX_MA;
    
    /* 计算比例 (0.0 ~ 1.0) */
    float ratio = (current_mA - WAVE_MIN_MA) / (WAVE_MAX_MA - WAVE_MIN_MA);
    
    /* 映射到屏幕Y坐标 (注意：屏幕Y轴向下增长，所以要反转) */
    uint16_t y = WAVE_GRAPH_Y + WAVE_GRAPH_H - 2 - (uint16_t)(ratio * (WAVE_GRAPH_H - 4));
    
    return y;
}

/**
 * @brief 绘制波形区域的网格线
 */
static void WaveGraph_DrawGrid(void) {
    /* 绘制3条水平网格线 (25%, 50%, 75%) */
    for (int i = 1; i < 4; i++) {
        uint16_t y = WAVE_GRAPH_Y + (WAVE_GRAPH_H * i / 4);
        lcd_draw_line(WAVE_GRAPH_X + 1, y, WAVE_GRAPH_X + WAVE_GRAPH_W - 1, y, COLOR_GRID);
    }
}

/**
 * @brief 绘制波形区域的静态框架 (只在初始化时调用一次)
 */
static void WaveGraph_DrawFrame(void) {
    char buf[16];
    
    /* 标题 */
    lcd_show_string(WAVE_GRAPH_X, WAVE_GRAPH_Y - 25, 150, 16, 16, "Current (mA)", COLOR_TITLE);
    
    /* 外边框 */
    lcd_draw_rectangle(WAVE_GRAPH_X, WAVE_GRAPH_Y, 
                       WAVE_GRAPH_X + WAVE_GRAPH_W, WAVE_GRAPH_Y + WAVE_GRAPH_H, COLOR_BORDER);
    
    /* Y轴刻度标签 */
    snprintf(buf, sizeof(buf), "%.0f", WAVE_MAX_MA);
    lcd_show_string(WAVE_GRAPH_X - 25, WAVE_GRAPH_Y + 2, 25, 12, 12, buf, COLOR_LABEL);
    
    snprintf(buf, sizeof(buf), "%.1f", (WAVE_MAX_MA + WAVE_MIN_MA) / 2.0f);
    lcd_show_string(WAVE_GRAPH_X - 35, WAVE_GRAPH_Y + WAVE_GRAPH_H / 2 - 6, 35, 12, 12, buf, COLOR_LABEL);
    
    snprintf(buf, sizeof(buf), "%.0f", WAVE_MIN_MA);
    lcd_show_string(WAVE_GRAPH_X - 25, WAVE_GRAPH_Y + WAVE_GRAPH_H - 14, 25, 12, 12, buf, COLOR_LABEL);
    
    /* 网格线 */
    WaveGraph_DrawGrid();
    
    /* X轴时间标签 */
    lcd_show_string(WAVE_GRAPH_X + 5, WAVE_GRAPH_Y + WAVE_GRAPH_H + 5, 50, 16, 16, "-10s", COLOR_LABEL);
    lcd_show_string(WAVE_GRAPH_X + WAVE_GRAPH_W - 40, WAVE_GRAPH_Y + WAVE_GRAPH_H + 5, 50, 16, 16, "now", COLOR_LABEL);
}

/**
 * @brief 添加新的电流数据点到环形缓冲区
 * @param current_A 电流值(安培)
 */
static void WaveGraph_AddPoint(float current_A) {
    wave_buffer[wave_head] = current_A;
    wave_head++;
    if (wave_head >= WAVE_DATA_COUNT) {
        wave_head = 0;
        wave_full = 1;
    }
}

/**
 * @brief 绘制波形曲线 (核心函数 - 修复重叠问题)
 * @note  采用"先清除，后绘制"的策略，确保无残影
 */
static void WaveGraph_Draw(void) {
    /* 获取有效数据点数 */
    int data_count = wave_full ? WAVE_DATA_COUNT : wave_head;
    if (data_count < 2) return;
    
    /* ====== 步骤1：清除波形区域内部 (保留边框) ====== */
    lcd_fill(WAVE_GRAPH_X + 1, WAVE_GRAPH_Y + 1, 
             WAVE_GRAPH_X + WAVE_GRAPH_W - 1, WAVE_GRAPH_Y + WAVE_GRAPH_H - 1, 
             COLOR_BG);
    
    /* ====== 步骤2：重绘网格线 ====== */
    WaveGraph_DrawGrid();
    
    /* ====== 步骤3：绘制波形曲线 ====== */
    /* 计算每个数据点之间的X像素间隔 */
    /* WAVE_GRAPH_W=700, WAVE_DATA_COUNT=100, 每点约7像素 */
    uint16_t x_step = (WAVE_GRAPH_W - 4) / WAVE_DATA_COUNT;
    if (x_step < 1) x_step = 1;
    
    /* 从最旧的数据开始绘制 (环形缓冲区的head是下一个写入位置，所以head是最旧的) */
    int start_idx = wave_full ? wave_head : 0;
    
    uint16_t prev_x = 0, prev_y = 0;
    int points_drawn = 0;
    
    for (int i = 0; i < data_count; i++) {
        /* 计算环形缓冲区中的实际索引 */
        int buf_idx = (start_idx + i) % WAVE_DATA_COUNT;
        
        /* 计算X坐标 */
        uint16_t x = WAVE_GRAPH_X + 2 + i * x_step;
        
        /* 超出边界检查 */
        if (x >= WAVE_GRAPH_X + WAVE_GRAPH_W - 2) break;
        
        /* 计算Y坐标 (电流从安培转换为毫安) */
        float current_mA = wave_buffer[buf_idx] * 1000.0f;
        uint16_t y = WaveGraph_MapToY(current_mA);
        
        /* Y坐标边界保护 */
        if (y < WAVE_GRAPH_Y + 2) y = WAVE_GRAPH_Y + 2;
        if (y > WAVE_GRAPH_Y + WAVE_GRAPH_H - 2) y = WAVE_GRAPH_Y + WAVE_GRAPH_H - 2;
        
        /* 从第二个点开始画线段 */
        if (points_drawn > 0) {
            lcd_draw_line(prev_x, prev_y, x, y, COLOR_WAVE);
        }
        
        prev_x = x;
        prev_y = y;
        points_drawn++;
    }
}

/* ============================================================================
 *                              GUI 界面函数
 * ============================================================================ */

/**
 * @brief 绘制静态界面框架
 */
static void GUI_DrawStaticFrame(void) {
    lcd_clear(COLOR_BG);
    
    /* 标题 */
    lcd_show_string(80, TITLE_Y, 320, 32, 32, "Energy Monitor", COLOR_TITLE);
    lcd_draw_line(10, 50, lcddev.width - 10, 50, COLOR_BORDER);
    
    /* 数据标签 */
    lcd_show_string(LABEL_X, DATA_START_Y + DATA_LINE_H * 0, 120, 24, 24, "Voltage:", COLOR_LABEL);
    lcd_show_string(LABEL_X, DATA_START_Y + DATA_LINE_H * 1, 120, 24, 24, "Current:", COLOR_LABEL);
    lcd_show_string(LABEL_X, DATA_START_Y + DATA_LINE_H * 2, 120, 24, 24, "Power:", COLOR_LABEL);
    lcd_show_string(LABEL_X, DATA_START_Y + DATA_LINE_H * 3, 120, 24, 24, "Energy:", COLOR_LABEL);
    
    /* 单位 */
    lcd_show_string(UNIT_X, DATA_START_Y + DATA_LINE_H * 0, 40, 24, 24, "V", COLOR_VALUE);
    lcd_show_string(UNIT_X, DATA_START_Y + DATA_LINE_H * 1, 40, 24, 24, "mA", COLOR_VALUE);
    lcd_show_string(UNIT_X, DATA_START_Y + DATA_LINE_H * 2, 40, 24, 24, "mW", COLOR_VALUE);
    lcd_show_string(UNIT_X, DATA_START_Y + DATA_LINE_H * 3, 40, 24, 24, "Wh", COLOR_VALUE);
    
    /* 分隔线 */
    lcd_draw_line(10, STATUS_Y - 10, lcddev.width - 10, STATUS_Y - 10, COLOR_BORDER);
    
    /* 状态标签 */
    lcd_show_string(LABEL_X, STATUS_Y, 80, 24, 24, "Relay:", COLOR_LABEL);
    lcd_show_string(LABEL_X, STATUS_Y + 35, 80, 24, 24, "Alarm:", COLOR_LABEL);
    
    /* 分隔线 */
    lcd_draw_line(10, NET_Y - 10, lcddev.width - 10, NET_Y - 10, COLOR_BORDER);
    
    /* 网络标签 */
    lcd_show_string(LABEL_X, NET_Y, 60, 24, 24, "Net:", COLOR_LABEL);
    lcd_show_string(LABEL_X, NET_Y + 35, 40, 24, 24, "IP:", COLOR_LABEL);
    
    /* 波形区域分隔线 */
    lcd_draw_line(10, WAVE_GRAPH_Y - 35, lcddev.width - 10, WAVE_GRAPH_Y - 35, COLOR_BORDER);
    
    /* 波形区域框架 */
    WaveGraph_DrawFrame();
}

/**
 * @brief 更新数值显示 (使用固定宽度覆盖避免闪烁)
 */
static void GUI_UpdateValues(void) {
    char buf[20];
    
    snprintf(buf, sizeof(buf), "%-8.2f", gui_sensor_data.voltage);
    lcd_show_string(VALUE_X, DATA_START_Y + DATA_LINE_H * 0, 120, 24, 24, buf, COLOR_VALUE);
    
    snprintf(buf, sizeof(buf), "%-8.1f", gui_sensor_data.current * 1000);
    lcd_show_string(VALUE_X, DATA_START_Y + DATA_LINE_H * 1, 120, 24, 24, buf, COLOR_VALUE);
    
    snprintf(buf, sizeof(buf), "%-8.1f", gui_sensor_data.power * 1000);
    lcd_show_string(VALUE_X, DATA_START_Y + DATA_LINE_H * 2, 120, 24, 24, buf, COLOR_VALUE);
    
    snprintf(buf, sizeof(buf), "%-8.3f", gui_sensor_data.energy);
    lcd_show_string(VALUE_X, DATA_START_Y + DATA_LINE_H * 3, 120, 24, 24, buf, COLOR_VALUE);
}

/**
 * @brief 更新状态显示 (仅在变化时重绘)
 */
static void GUI_UpdateStatus(void) {
    if (gui_relay_state != last_relay_state) {
        lcd_fill(100, STATUS_Y, 200, STATUS_Y + 28, COLOR_BG);
        if (gui_relay_state == RELAY_ON) {
            lcd_fill_circle(180, STATUS_Y + 12, 8, COLOR_OK);
            lcd_show_string(100, STATUS_Y, 60, 24, 24, "ON", COLOR_OK);
        } else {
            lcd_fill_circle(180, STATUS_Y + 12, 8, COLOR_ALARM);
            lcd_show_string(100, STATUS_Y, 60, 24, 24, "OFF", COLOR_ALARM);
        }
        last_relay_state = gui_relay_state;
    }
    
    if (gui_alarm_status != last_alarm_status) {
        lcd_fill(100, STATUS_Y + 35, 280, STATUS_Y + 63, COLOR_BG);
        if (gui_alarm_status == ALARM_NONE) {
            lcd_show_string(100, STATUS_Y + 35, 100, 24, 24, "Normal", COLOR_OK);
        } else {
            char alarm_str[24] = "";
            if (gui_alarm_status & ALARM_OVER_VOLTAGE)  strcat(alarm_str, "OV ");
            if (gui_alarm_status & ALARM_UNDER_VOLTAGE) strcat(alarm_str, "UV ");
            if (gui_alarm_status & ALARM_UNDER_CURRENT) strcat(alarm_str, "UC ");
            if (gui_alarm_status & ALARM_OVER_POWER)    strcat(alarm_str, "OP");
            lcd_show_string(100, STATUS_Y + 35, 150, 24, 24, alarm_str, COLOR_ALARM);
        }
        last_alarm_status = gui_alarm_status;
    }
}

/**
 * @brief 更新网络状态 (仅在变化时重绘)
 */
static void GUI_UpdateNetwork(void) {
    char buf[20];
    uint8_t link_up = netif_is_link_up(&g_lwip_netif) ? 1 : 0;
    uint32_t ip_addr = g_lwip_netif.ip_addr.addr;
    
    if (link_up != last_link_up) {
        lcd_fill(80, NET_Y, 200, NET_Y + 28, COLOR_BG);
        if (link_up) {
            lcd_show_string(80, NET_Y, 120, 24, 24, "Link UP", COLOR_OK);
        } else {
            lcd_show_string(80, NET_Y, 120, 24, 24, "Link DOWN", COLOR_ALARM);
        }
        last_link_up = link_up;
    }
    
    if (ip_addr != last_ip_addr) {
        lcd_fill(60, NET_Y + 35, 260, NET_Y + 63, COLOR_BG);
        snprintf(buf, sizeof(buf), "%d.%d.%d.%d",
                 ip4_addr1(&g_lwip_netif.ip_addr),
                 ip4_addr2(&g_lwip_netif.ip_addr),
                 ip4_addr3(&g_lwip_netif.ip_addr),
                 ip4_addr4(&g_lwip_netif.ip_addr));
        lcd_show_string(60, NET_Y + 35, 200, 24, 24, buf, COLOR_VALUE);
        last_ip_addr = ip_addr;
    }
}

/* ============================================================================
 *                              公共接口
 * ============================================================================ */

void GUI_Init(void) {
    /* 初始化波形缓冲区 */
    float init_current = 0.0135f;  /* 13.5mA = 0.0135A */
    for (int i = 0; i < WAVE_DATA_COUNT; i++) {
        wave_buffer[i] = init_current;
    }
    wave_head = 0;
    wave_full = 0;
    
    /* 重置状态缓存 */
    last_relay_state = 0xFF;
    last_alarm_status = 0xFF;
    last_link_up = 0xFF;
    last_ip_addr = 0xFFFFFFFF;
    
    /* 绘制静态框架 */
    GUI_DrawStaticFrame();
    
    gui_initialized = 1;
    printf("[GUI] Initialized (800x480 waveform)\r\n");
}

void GUI_Update(void) {
    if (!gui_initialized) return;
    
    /* 获取当前状态 */
    gui_relay_state = relay_get();
    gui_alarm_status = alarm_get_status();
    
    /* 添加新的波形数据点 */
    WaveGraph_AddPoint(gui_sensor_data.current);
    
    /* 更新各区域 */
    GUI_UpdateValues();
    GUI_UpdateStatus();
    GUI_UpdateNetwork();
    
    /* 绘制波形 (每帧都重绘) */
    WaveGraph_Draw();
}

/**
 * @brief GUI任务入口
 */
void gui_task(void *pvParameters) {
    printf("[GUI] Task started\r\n");
    
    /* 减少等待时间，加快LCD显示 */
    vTaskDelay(pdMS_TO_TICKS(500));
    
    GUI_Init();
    
    for (;;) {
        /* 尝试从队列获取传感器数据 */
        xQueueReceive(xQueue_GUI, &gui_sensor_data, 0);
        
        /* 更新GUI */
        GUI_Update();
        
        /* 10Hz 刷新率 (100ms) */
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
