#include "gui_pages.h"
#include "ui_data.h"
#include "lcd/lcd.h"
#include "touch/touch.h"
#include "storage/storage.h"
#include <stdio.h>

/* ============ External Pages ============ */
extern ui_page_t page_home;
extern ui_page_t page_settings;

/* ============ State ============ */
static ui_page_t *current_page = NULL;
static ui_page_t *pages[PAGE_COUNT];
static sensor_data_t g_current_sensor_data = {0};

/* ============ Colors ============ */
#define NAV_BG_COLOR    0x9E7D
#define NAV_ACTIVE      RED
#define NAV_TEXT        BLACK

/* ============ Manager Init ============ */
void GUI_InitManager(void) {
    pages[PAGE_HOME] = &page_home;
    pages[PAGE_SETTINGS] = &page_settings;
    
    for (int i = 0; i < PAGE_COUNT; i++) {
        if (pages[i] && pages[i]->init) {
            pages[i]->init();
        }
    }
    
    GUI_NavigateTo(PAGE_HOME);
}

/* ============ Navigation ============ */
void GUI_NavigateTo(page_id_t page_id) {
    if (page_id >= PAGE_COUNT) return;
    
    if (current_page && current_page->exit) {
        current_page->exit();
    }
    
    current_page = pages[page_id];
    
    if (current_page && current_page->enter) {
        current_page->enter();
    }
    
    GUI_DrawNavBar();
}

page_id_t GUI_GetCurrentPage(void) {
    return current_page ? current_page->id : PAGE_HOME;
}

/* ============ Process Loop ============ */
void GUI_Process(void) {
    tp_dev.scan(0);
    
    if (tp_dev.sta & TP_PRES_DOWN) {
        uint16_t x = tp_dev.x[0];
        uint16_t y = tp_dev.y[0];
        
        /* Nav bar touch (2 buttons) */
        if (y >= NAV_BAR_Y) {
            uint16_t btn_w = LCD_WIDTH / 2;
            if (x < btn_w) {
                GUI_NavigateTo(PAGE_HOME);
            } else {
                GUI_NavigateTo(PAGE_SETTINGS);
            }
            return;
        }
        
        /* Page touch */
        if (current_page && current_page->ontouch) {
            current_page->ontouch(x, y, 1);
        }
    }
    
    if (current_page && current_page->process) {
        current_page->process();
    }
}

/* ============ Data Update ============ */
void GUI_UpdateSensorData(sensor_data_t *data) {
    if (data) {
        g_current_sensor_data = *data;
        
        if (current_page && current_page->on_data) {
            current_page->on_data(data);
        }
    }
}

sensor_data_t *GUI_GetSensorData(void) {
    return &g_current_sensor_data;
}

/* ============ Energy Reset ============ */
void GUI_ResetEnergy(void) {
    g_ui_data.energy = 0.0f;
    g_SysParam.last_energy = 0.0f;
    storage_save_param();
    
    /* Refresh if on home page */
    GUI_RefreshHomeEnergy();
}

/* ============ Navigation Bar (2 tabs: Home / Settings) ============ */
void GUI_DrawNavBar(void) {
    uint16_t btn_w = LCD_WIDTH / 2;
    
    lcd_fill(0, NAV_BAR_Y, LCD_WIDTH, LCD_HEIGHT, NAV_BG_COLOR);
    
    const char *labels[] = {"Home", "Settings"};
    
    for (int i = 0; i < 2; i++) {
        uint16_t x = i * btn_w + btn_w / 2 - 32;
        uint16_t y = NAV_BAR_Y + (NAV_BAR_H / 2) - 12;
        uint16_t color = (current_page && current_page->id == i) ? NAV_ACTIVE : NAV_TEXT;
        
        /* Active highlight */
        if (current_page && current_page->id == i) {
            lcd_fill(i * btn_w + 15, NAV_BAR_Y + 12, (i + 1) * btn_w - 15, NAV_BAR_Y + NAV_BAR_H - 12, WHITE);
            lcd_draw_rectangle(i * btn_w + 15, NAV_BAR_Y + 12, (i + 1) * btn_w - 15, NAV_BAR_Y + NAV_BAR_H - 12, NAV_ACTIVE);
        }
        
        lcd_show_string(x, y, 80, 24, 20, (char *)labels[i], color);
        
        /* Separator */
        if (i < 1) {
            lcd_draw_line(btn_w, NAV_BAR_Y + 15, btn_w, NAV_BAR_Y + NAV_BAR_H - 15, WHITE);
        }
    }
}
