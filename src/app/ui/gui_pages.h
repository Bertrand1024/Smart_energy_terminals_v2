#ifndef __GUI_PAGES_H
#define __GUI_PAGES_H

#include <stdint.h>
#include "sensor_task.h"

/* ============ Screen Parameters (Portrait 480x800) ============ */
#define LCD_WIDTH       480
#define LCD_HEIGHT      800
#define NAV_BAR_Y       720
#define NAV_BAR_H       80
#define CONTENT_HEIGHT  NAV_BAR_Y

/* ============ Page IDs (Simplified: Home + Settings) ============ */
typedef enum {
    PAGE_HOME = 0,
    PAGE_SETTINGS,
    PAGE_COUNT
} page_id_t;

/* ============ Page Interface ============ */
typedef struct {
    page_id_t id;
    const char *name;
    void (*init)(void);
    void (*enter)(void);
    void (*exit)(void);
    void (*process)(void);
    void (*ontouch)(uint16_t x, uint16_t y, uint8_t action);
    void (*on_data)(sensor_data_t *data);
} ui_page_t;

/* ============ Manager APIs ============ */
void GUI_InitManager(void);
void GUI_Process(void);
void GUI_UpdateSensorData(sensor_data_t *data);
sensor_data_t *GUI_GetSensorData(void);
void GUI_NavigateTo(page_id_t page_id);
page_id_t GUI_GetCurrentPage(void);

/* ============ UI Components ============ */
void GUI_DrawNavBar(void);

/* ============ Energy Reset (accessible from Settings) ============ */
void GUI_ResetEnergy(void);
void GUI_RefreshHomeEnergy(void);

#endif /* __GUI_PAGES_H */
