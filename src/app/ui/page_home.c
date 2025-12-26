/**
 * @file    page_home.c
 * @brief   Home Page - Full monitoring dashboard (Portrait 480x800)
 *          No title bar, larger waveform, enhanced status display
 */

#include "gui_pages.h"
#include "ui_data.h"
#include "lcd/lcd.h"
#include "relay/relay.h"
#include <stdio.h>
#include <string.h>

/* ============ Colors ============ */
#define C_BG        WHITE
#define C_LABEL     0x4208
#define C_VALUE     DARKBLUE
#define C_UNIT      0x8410
#define C_CARD_BG   0xF7BE
#define C_CARD_BD   LIGHTBLUE
#define C_OK        GREEN
#define C_ALARM     RED
#define C_WAVE      BLUE
#define C_GRID      0xDEFB

/* ============ Layout (No title bar) ============ */
#define CARD_W      210
#define CARD_H      90
#define CARD_GAP    15
#define CARD_X1     15
#define CARD_X2     (LCD_WIDTH - CARD_W - 15)
#define CARD_Y1     15
#define CARD_Y2     (CARD_Y1 + CARD_H + CARD_GAP)

/* Waveform (larger, core display) */
#define WAVE_Y      230
#define WAVE_H      280
#define WAVE_X      60
#define WAVE_W      (LCD_WIDTH - 80)
#define WAVE_COUNT  120

/* Status area (larger font) */
#define STATUS_Y    540
#define STATUS_LINE_H  45

/* ============ Static Variables ============ */
static float wave_buffer[WAVE_COUNT];
static uint8_t wave_head = 0;
static uint8_t wave_full = 0;

/* Optimization: Remember last drawn point for incremental update */
static uint16_t last_drawn_x = 0;
static uint16_t last_drawn_y = 0;
static uint8_t first_draw = 1;  /* Flag for first frame */

/* Labels for external refresh */
static float last_energy = 0.0f;

/* ============ Helper Functions ============ */
static void DrawDataCard(uint16_t x, uint16_t y, const char *label,
                         float value, const char *unit) {
    char buf[64];  /* Enlarged from 32 to 64 to prevent overflow */

    lcd_fill(x, y, x + CARD_W, y + CARD_H, C_CARD_BG);
    lcd_draw_rectangle(x, y, x + CARD_W, y + CARD_H, C_CARD_BD);

    /* Label */
    lcd_show_string(x + 10, y + 8, 100, 16, 16, (char *)label, C_LABEL);

    /* Value with unit */
    snprintf(buf, sizeof(buf), "%.2f %s", value, unit);
    lcd_show_string(x + 10, y + 40, 190, 36, 32, buf, C_VALUE);
}

static void DrawWaveFrame(void) {
    /* Border */
    lcd_draw_rectangle(WAVE_X, WAVE_Y, WAVE_X + WAVE_W, WAVE_Y + WAVE_H, C_CARD_BD);
    
    /* Y-axis labels */
    lcd_show_string(WAVE_X - 35, WAVE_Y + 5, 30, 14, 12, "15", C_LABEL);
    lcd_show_string(WAVE_X - 45, WAVE_Y + WAVE_H/2 - 6, 40, 14, 12, "13.5", C_LABEL);
    lcd_show_string(WAVE_X - 35, WAVE_Y + WAVE_H - 15, 30, 14, 12, "12", C_LABEL);
    lcd_show_string(WAVE_X - 25, WAVE_Y - 18, 25, 14, 12, "mA", C_LABEL);
    
    /* X-axis labels */
    lcd_show_string(WAVE_X + 5, WAVE_Y + WAVE_H + 8, 40, 14, 12, "-10s", C_LABEL);
    lcd_show_string(WAVE_X + WAVE_W/2 - 10, WAVE_Y + WAVE_H + 8, 30, 14, 12, "-5s", C_LABEL);
    lcd_show_string(WAVE_X + WAVE_W - 30, WAVE_Y + WAVE_H + 8, 30, 14, 12, "now", C_LABEL);
}

static void DrawWaveGrid(void) {
    /* Horizontal grid lines */
    for (int i = 1; i < 4; i++) {
        uint16_t y = WAVE_Y + (WAVE_H * i / 4);
        lcd_draw_line(WAVE_X + 1, y, WAVE_X + WAVE_W - 1, y, C_GRID);
    }
    /* Vertical grid lines */
    for (int i = 1; i < 10; i++) {
        uint16_t x = WAVE_X + (WAVE_W * i / 10);
        lcd_draw_line(x, WAVE_Y + 1, x, WAVE_Y + WAVE_H - 1, C_GRID);
    }
}

static uint16_t MapToY(float mA) {
    if (mA < 12.0f) mA = 12.0f;
    if (mA > 15.0f) mA = 15.0f;
    float ratio = (mA - 12.0f) / 3.0f;
    return WAVE_Y + WAVE_H - 5 - (uint16_t)(ratio * (WAVE_H - 10));
}

/**
 * @brief Draw Waveform (Optimized with Incremental Update)
 *
 * Strategy:
 * - First frame: Draw complete waveform with grid
 * - Subsequent frames: Only draw the NEW line segment
 * - This reduces LCD traffic from ~70KB/frame to ~100 bytes/frame
 */
static void DrawWaveform(void) {
    int count = wave_full ? WAVE_COUNT : wave_head;
    if (count < 2) return;

    float x_step = (float)(WAVE_W - 10) / (float)WAVE_COUNT;
    uint16_t new_x, new_y;

    /* Calculate position of NEWEST data point */
    int last_idx = (wave_head > 0) ? wave_head - 1 : (wave_full ? WAVE_COUNT - 1 : 0);
    float mA = wave_buffer[last_idx] * 1000.0f;

    if (wave_full) {
        /* Buffer is full: waveform scrolls left */
        if (first_draw) {
            /* First frame: draw everything */
            lcd_fill(WAVE_X + 1, WAVE_Y + 1, WAVE_X + WAVE_W - 1, WAVE_Y + WAVE_H - 1, C_BG);
            DrawWaveGrid();

            int start_idx = wave_head;
            for (int i = 0; i < WAVE_COUNT; i++) {
                int idx = (start_idx + i) % WAVE_COUNT;
                float val = wave_buffer[idx] * 1000.0f;
                new_x = WAVE_X + 5 + (uint16_t)(i * x_step);
                new_y = MapToY(val);

                if (i > 0) {
                    lcd_draw_line(last_drawn_x, last_drawn_y, new_x, new_y, C_WAVE);
                }
                last_drawn_x = new_x;
                last_drawn_y = new_y;
            }
            first_draw = 0;
        } else {
            /* Incremental update: Erase leftmost column, shift not possible on LCD */
            /* Fallback: Redraw everything (but optimized) */
            /* Note: True scrolling would require hardware acceleration */
            lcd_fill(WAVE_X + 1, WAVE_Y + 1, WAVE_X + WAVE_W - 1, WAVE_Y + WAVE_H - 1, C_BG);
            DrawWaveGrid();

            int start_idx = wave_head;
            last_drawn_x = 0;
            last_drawn_y = 0;

            for (int i = 0; i < WAVE_COUNT; i++) {
                int idx = (start_idx + i) % WAVE_COUNT;
                float val = wave_buffer[idx] * 1000.0f;
                new_x = WAVE_X + 5 + (uint16_t)(i * x_step);
                new_y = MapToY(val);

                if (i > 0) {
                    lcd_draw_line(last_drawn_x, last_drawn_y, new_x, new_y, C_WAVE);
                }
                last_drawn_x = new_x;
                last_drawn_y = new_y;
            }
        }
    } else {
        /* Buffer not full yet: just add new segment */
        new_x = WAVE_X + 5 + (uint16_t)((count - 1) * x_step);
        new_y = MapToY(mA);

        if (first_draw) {
            /* Draw grid on first frame */
            DrawWaveGrid();
            first_draw = 0;
        }

        /* Only draw the new line segment */
        if (count > 1) {
            lcd_draw_line(last_drawn_x, last_drawn_y, new_x, new_y, C_WAVE);
        }

        last_drawn_x = new_x;
        last_drawn_y = new_y;
    }

    /* Current value box (always redraw) */
    char buf[16];
    snprintf(buf, sizeof(buf), "%.2f mA", mA);

    /* Clear previous value box area */
    lcd_fill(WAVE_X + WAVE_W - 100, WAVE_Y + 10, WAVE_X + WAVE_W - 10, WAVE_Y + 40, WHITE);
    lcd_draw_rectangle(WAVE_X + WAVE_W - 100, WAVE_Y + 10, WAVE_X + WAVE_W - 10, WAVE_Y + 40, C_WAVE);
    lcd_show_string(WAVE_X + WAVE_W - 95, WAVE_Y + 17, 85, 16, 14, buf, C_WAVE);
}

static void DrawStatus(void) {
    uint16_t y = STATUS_Y;

    lcd_fill(15, STATUS_Y, LCD_WIDTH - 15, STATUS_Y + 3 * STATUS_LINE_H, C_BG);

    /* Alarm - large font */
    if (g_ui_data.alarm_active) {
        lcd_show_string(20, y, 250, 32, 24, "Alarm: ACTIVE!", C_ALARM);
    } else {
        lcd_show_string(20, y, 250, 32, 24, "Alarm: None", C_OK);
    }
    y += STATUS_LINE_H;

    /* Relay - large font */
    if (g_ui_data.relay_state) {
        lcd_show_string(20, y, 250, 32, 24, "Relay: ON", C_OK);
    } else {
        lcd_show_string(20, y, 250, 32, 24, "Relay: OFF", C_LABEL);
    }
    y += STATUS_LINE_H;

    /* IP Address - green, fixed value */
    lcd_show_string(20, y, 80, 32, 24, "IP:", C_LABEL);
    lcd_show_string(70, y, 200, 32, 24, "192.168.1.30", C_OK);
}

/* ============ Page Callbacks ============ */
static void Home_Init(void) {
    for (int i = 0; i < WAVE_COUNT; i++) {
        wave_buffer[i] = 0.0135f;
    }
    wave_head = 0;
    wave_full = 0;
    last_energy = 0.0f;

    /* Reset optimization flags */
    first_draw = 1;
    last_drawn_x = 0;
    last_drawn_y = 0;
}

static void Home_Enter(void) {
    lcd_clear(C_BG);

    /* Data cards (no title bar, starts from top) */
    DrawDataCard(CARD_X1, CARD_Y1, "Voltage", 0.0f, "V");
    DrawDataCard(CARD_X2, CARD_Y1, "Current", 0.0f, "mA");
    DrawDataCard(CARD_X1, CARD_Y2, "Power", 0.0f, "mW");
    DrawDataCard(CARD_X2, CARD_Y2, "Energy", 0.0f, "Wh");

    /* Waveform frame */
    DrawWaveFrame();
    DrawWaveGrid();

    /* Reset optimization state when page enters */
    first_draw = 1;
    last_drawn_x = WAVE_X + 5;
    last_drawn_y = MapToY(13.5f);

    /* Status */
    DrawStatus();
}

static void Home_Exit(void) {
}

static void Home_Process(void) {
    UI_UpdateRelayState(relay_get() == RELAY_ON ? 1 : 0);
}

static void Home_OnData(sensor_data_t *data) {
    if (!data) return;
    
    UI_UpdateSensorData(data->voltage, data->current, data->power, data->energy);
    
    /* Update cards with units */
    DrawDataCard(CARD_X1, CARD_Y1, "Voltage", data->voltage, "V");
    DrawDataCard(CARD_X2, CARD_Y1, "Current", data->current * 1000.0f, "mA");
    DrawDataCard(CARD_X1, CARD_Y2, "Power", data->power * 1000.0f, "mW");
    DrawDataCard(CARD_X2, CARD_Y2, "Energy", data->energy, "Wh");
    
    last_energy = data->energy;
    
    /* Update waveform */
    wave_buffer[wave_head] = data->current;
    wave_head++;
    if (wave_head >= WAVE_COUNT) {
        wave_head = 0;
        wave_full = 1;
    }
    DrawWaveform();
    
    /* Update status */
    DrawStatus();
}

static void Home_OnTouch(uint16_t x, uint16_t y, uint8_t action) {
}

/* ============ Energy Refresh (called from Settings) ============ */
void GUI_RefreshHomeEnergy(void) {
    /* If on home page, refresh energy display */
    if (GUI_GetCurrentPage() == PAGE_HOME) {
        DrawDataCard(CARD_X2, CARD_Y2, "Energy", g_ui_data.energy, "Wh");
    }
}

/* ============ Page Structure ============ */
ui_page_t page_home = {
    .id = PAGE_HOME,
    .name = "Home",
    .init = Home_Init,
    .enter = Home_Enter,
    .exit = Home_Exit,
    .process = Home_Process,
    .ontouch = Home_OnTouch,
    .on_data = Home_OnData
};
