/**
 * @file    page_settings.c
 * @brief   Settings Page - System configuration (Portrait 480x800)
 *          Layout matches the reference image
 */

#include "gui_pages.h"
#include "ui_data.h"
#include "lcd/lcd.h"
#include "storage/storage.h"
#include <stdio.h>
#include <string.h>

/* ============ Colors ============ */
#define C_BG        WHITE
#define C_TITLE_BG  BLUE
#define C_TITLE     WHITE
#define C_LABEL     0x4208
#define C_VALUE     DARKBLUE
#define C_ROW_BG    0xF7BE
#define C_ROW_BD    LIGHTBLUE
#define C_BTN       RED
#define C_BTN_OK    GREEN
#define C_SLIDER_BG 0xDEFB
#define C_SLIDER_FG BLUE

/* ============ Layout ============ */
#define TITLE_H     50
#define ROW_X       15
#define ROW_W       (LCD_WIDTH - 30)
#define ROW_H       90
#define ROW_GAP     15
#define FIRST_ROW_Y 70

/* ============ Menu Items ============ */
typedef struct {
    const char *label;
    const char *value;
    uint8_t type; /* 0=normal, 1=button, 2=slider */
} menu_item_t;

static menu_item_t menu_items[] = {
    { "Sampling Rate",   "10 Hz",      0 },
    { "Current Alarm",   "20.0 mA",    0 },
    { "Brightness",      "80%",        2 },
    { "Energy Reset",    "Execute",    1 },
    { "Network",         ">",          0 }
};
#define MENU_COUNT (sizeof(menu_items) / sizeof(menu_items[0]))

/* ============ Button Touch State ============ */
static uint8_t btn_pressed = 0;

/* ============ Energy Reset Handler ============ */
static void btn_clear_event_handler(void) {
    printf("[Settings] Energy Reset triggered\r\n");
    
    /* 1. Reset energy accumulator */
    g_ui_data.energy = 0.0f;
    
    /* 2. Save to Flash */
    g_SysParam.last_energy = 0.0f;
    storage_save_param();
    
    /* 3. Refresh Home page energy display */
    GUI_RefreshHomeEnergy();
    
    printf("[Settings] Energy reset complete, saved to Flash\r\n");
}

/* ============ Draw Functions ============ */
static void DrawMenuItem(int index, uint8_t highlight) {
    uint16_t y = FIRST_ROW_Y + index * (ROW_H + ROW_GAP);
    menu_item_t *item = &menu_items[index];
    
    lcd_fill(ROW_X, y, ROW_X + ROW_W, y + ROW_H, C_ROW_BG);
    lcd_draw_rectangle(ROW_X, y, ROW_X + ROW_W, y + ROW_H, C_ROW_BD);
    
    /* Label - larger font */
    lcd_show_string(ROW_X + 20, y + 32, 200, 28, 24, (char *)item->label, C_LABEL);
    
    if (item->type == 1) { /* Execute Button */
        uint16_t btn_color = highlight ? C_BTN_OK : C_BTN;
        const char *btn_text = highlight ? "Done!" : "Execute";
        
        lcd_fill(ROW_X + ROW_W - 130, y + 25, ROW_X + ROW_W - 20, y + ROW_H - 25, btn_color);
        lcd_show_string(ROW_X + ROW_W - 115, y + 35, 90, 24, 20, (char *)btn_text, WHITE);
    } else if (item->type == 2) { /* Slider */
        /* Slider track */
        lcd_fill(ROW_X + 200, y + 38, ROW_X + 350, y + 52, C_SLIDER_BG);
        /* Slider fill (80%) */
        lcd_fill(ROW_X + 200, y + 38, ROW_X + 320, y + 52, C_SLIDER_FG);
        /* Value */
        lcd_show_string(ROW_X + ROW_W - 60, y + 32, 50, 24, 20, (char *)item->value, C_VALUE);
    } else { /* Normal value */
        lcd_show_string(ROW_X + ROW_W - 100, y + 32, 90, 24, 20, (char *)item->value, C_VALUE);
    }
}

/* ============ Page Callbacks ============ */
static void Settings_Init(void) {
    btn_pressed = 0;
}

static void Settings_Enter(void) {
    lcd_clear(C_BG);
    
    /* Title bar */
    lcd_fill(0, 0, LCD_WIDTH, TITLE_H, C_TITLE_BG);
    lcd_show_string(20, 12, 200, 28, 24, "Settings", C_TITLE);
    
    /* Menu items */
    for (int i = 0; i < MENU_COUNT; i++) {
        DrawMenuItem(i, 0);
    }
    
    btn_pressed = 0;
}

static void Settings_Exit(void) {
}

static void Settings_Process(void) {
}

static void Settings_OnData(sensor_data_t *data) {
    /* Settings page doesn't respond to sensor data */
}

static void Settings_OnTouch(uint16_t x, uint16_t y, uint8_t action) {
    /* Check which row was touched */
    for (int i = 0; i < MENU_COUNT; i++) {
        uint16_t row_y = FIRST_ROW_Y + i * (ROW_H + ROW_GAP);
        
        if (y >= row_y && y <= row_y + ROW_H && x >= ROW_X && x <= ROW_X + ROW_W) {
            printf("[Settings] Touched: %s\r\n", menu_items[i].label);
            
            /* Handle Energy Reset button */
            if (i == 3 && menu_items[i].type == 1) {
                /* Call the event handler */
                btn_clear_event_handler();
                
                /* Visual feedback */
                DrawMenuItem(i, 1);
                btn_pressed = 1;
            }
            
            break;
        }
    }
}

/* ============ Page Structure ============ */
ui_page_t page_settings = {
    .id = PAGE_SETTINGS,
    .name = "Settings",
    .init = Settings_Init,
    .enter = Settings_Enter,
    .exit = Settings_Exit,
    .process = Settings_Process,
    .ontouch = Settings_OnTouch,
    .on_data = Settings_OnData
};
