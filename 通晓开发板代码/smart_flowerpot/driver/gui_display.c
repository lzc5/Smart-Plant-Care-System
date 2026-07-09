/*
 * Smart FlowerPot LCD - 4-page display with control page
 */
#include "gui_display.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>
#include "los_task.h"

#define TITLE_H  32
#define ROW_H    36
#define DATA_Y   (TITLE_H + 4)
#define BOT_Y    222
#define FONT_SZ  16

static char g_buf[32];
static int  g_last_page = -1;
static int  g_last_states[4] = {-1, -1, -1, -1};  /* 5个控制项 */
static int  g_last_ctrl_sel = -1;

static const uint8_t L_START[]  = "智能花盆启动中";
static const uint8_t L_ENV[]    = "环境监测";
static const uint8_t L_SOIL[]   = "土壤监测";
static const uint8_t L_FERT[]   = "水肥管理";
static const uint8_t L_CTRL[]   = "手动控制";
static const uint8_t L_TEMP[]   = "环境温度";
static const uint8_t L_HUMI[]   = "环境湿度";
static const uint8_t L_LIGHT[]  = "光照强度";
static const uint8_t L_SMOIST[] = "土壤湿度";
static const uint8_t L_NITRO[]  = "氮浓度";
static const uint8_t L_PHOS[]   = "磷浓度";
static const uint8_t L_POTA[]   = "钾浓度";
static const uint8_t L_PH[]     = "土壤PH";
static const uint8_t L_WATER[]  = "水箱水位";
static const uint8_t L_FERTN[]  = "氮肥液位";
static const uint8_t L_PK[]  = "磷钾液位";
static const uint8_t L_FERTK[]  = "钾肥液位";
static const uint8_t L_HINT[]   = "上下键切换页面";
static const uint8_t L_HINT2[]  = "上下选 K6开关";

static void draw_title(const uint8_t *title, int page, int wifi_ok, const char *ip)
{
    lcd_fill(0, 0, LCD_W, TITLE_H, LCD_DARKBLUE);
    lcd_show_chinese(4, 6, (uint8_t *)title, LCD_WHITE, LCD_DARKBLUE, FONT_SZ, 0);
    if (wifi_ok && ip && ip[0]) {
        lcd_show_string(170, 2, (const uint8_t *)"WiFi", LCD_GREEN, LCD_DARKBLUE, 12, 0);
        lcd_show_string(170, 15, (const uint8_t *)ip, LCD_GREEN, LCD_DARKBLUE, 12, 0);
    } else {
        lcd_show_string(182, 8, (const uint8_t *)"WiFi:NO", LCD_RED, LCD_DARKBLUE, 12, 0);
    }
    snprintf(g_buf, sizeof(g_buf), "%d/%d", page + 1, PAGE_MAX);
    lcd_show_string(LCD_W - 36, 8, (const uint8_t *)g_buf, LCD_WHITE, LCD_DARKBLUE, 12, 0);
}

static void draw_row(int row, const uint8_t *label, const char *val, const char *unit, uint16_t vc)
{
    int y = DATA_Y + row * ROW_H;
    uint16_t bg = (row & 1) ? LCD_BLACK : 0x1082;
    lcd_fill(0, y, LCD_W, y + ROW_H - 2, bg);
    lcd_show_chinese(6, y + 6, (uint8_t *)label, LCD_CYAN, bg, FONT_SZ, 1);
    lcd_show_string(110, y + 8, (const uint8_t *)val, vc, bg, FONT_SZ, 1);
    lcd_show_string(220, y + 8, (const uint8_t *)unit, LCD_GRAY, bg, 12, 1);
}

static void draw_bottom(const uint8_t *hint)
{
    lcd_fill(0, BOT_Y, LCD_W, LCD_H, LCD_DARKBLUE);
    lcd_show_chinese(40, BOT_Y + 3, (uint8_t *)hint, LCD_WHITE, LCD_DARKBLUE, 16, 0);
}

void gui_display_init(void)
{
    lcd_init();
    lcd_fill(0, 0, LCD_W, LCD_H, LCD_BLACK);
    lcd_show_chinese(50, 90, (uint8_t *)L_START, LCD_GREEN, LCD_BLACK, 16, 1);
    lcd_show_string(80, 120, (const uint8_t *)"Smart FlowerPot", LCD_GRAY, LCD_BLACK, 16, 1);
    LOS_Msleep(2000);
    g_last_page = -1;
}

void gui_display_show_page(int page, const flowerpot_sensor_data_t *s,
                           const flowerpot_actuator_state_t *a,
                           int wifi_ok, const char *ip, int ctrl_sel)
{
    /* 控制页每次都刷新(开关状态会变), 其他页跳过相同页 */
    if (page == g_last_page && page != PAGE_CTRL) return;

    /* 离开控制页时标记下次全量绘制 */
    if (page != PAGE_CTRL) g_last_states[0] = -1;

    /* 控制页增量刷新不清屏, 其他页全量绘制 */
    int ctrl_partial = (page == PAGE_CTRL && g_last_page == PAGE_CTRL && g_last_states[0] != -1);
    if (!ctrl_partial)
        lcd_fill(0, 0, LCD_W, LCD_H, LCD_BLACK);

    g_last_page = page;

    switch (page) {
    case PAGE_ENV:
        draw_title(L_ENV, page, wifi_ok, ip);
        snprintf(g_buf, sizeof(g_buf), "%.1f", s->air_temp);
        draw_row(0, L_TEMP, g_buf, "C", LCD_YELLOW);
        snprintf(g_buf, sizeof(g_buf), "%.1f", s->air_humi);
        draw_row(1, L_HUMI, g_buf, "%RH", LCD_YELLOW);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->light_lux);
        draw_row(2, L_LIGHT, g_buf, "lux", LCD_YELLOW);
        draw_bottom(L_HINT);
        break;

    case PAGE_SOIL:
        draw_title(L_SOIL, page, wifi_ok, ip);
        snprintf(g_buf, sizeof(g_buf), "%.1f", s->soil_moisture);
        draw_row(0, L_SMOIST, g_buf, "%", LCD_GREEN);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->soil_n);
        draw_row(1, L_NITRO, g_buf, "mg/kg", LCD_WHITE);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->soil_p);
        draw_row(2, L_PHOS, g_buf, "mg/kg", LCD_WHITE);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->soil_k);
        draw_row(3, L_POTA, g_buf, "mg/kg", LCD_WHITE);
        snprintf(g_buf, sizeof(g_buf), "%.1f", s->soil_ph);
        draw_row(4, L_PH, g_buf, "", LCD_WHITE);
        draw_bottom(L_HINT);
        break;

    case PAGE_FERT:
        draw_title(L_FERT, page, wifi_ok, ip);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->water_level);
        draw_row(0, L_WATER, g_buf, "%", s->water_empty ? LCD_RED : LCD_GREEN);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->fert_n_level);
        draw_row(1, L_FERTN, g_buf, "%", LCD_WHITE);
        snprintf(g_buf, sizeof(g_buf), "%.0f", s->fert_pk_level);
        draw_row(2, L_PK, g_buf, "%", LCD_WHITE);
        draw_bottom(L_HINT);
        break;

    case PAGE_CTRL:
        {
            const uint8_t *items[] = {(uint8_t *)"水泵A", (uint8_t *)"水泵B", (uint8_t *)"水泵C(PK)", (uint8_t *)"补光灯"};
            int states[] = {a->pump_water, a->pump_n, a->pump_pk, a->light_on};
            int first_draw = (g_last_states[0] == -1);

            if (first_draw) {
                /* 首次进入：全量绘制 */
                draw_title(L_CTRL, page, wifi_ok, ip);
                for (int i = 0; i < 4; i++) {
                    int y = DATA_Y + i * ROW_H + 8;
                    if (i == ctrl_sel)
                        lcd_show_string(6, y, (const uint8_t *)">", LCD_YELLOW, LCD_BLACK, 16, 0);
                    lcd_show_chinese(22, y, (uint8_t *)items[i], LCD_WHITE, LCD_BLACK, 16, 1);
                    lcd_show_chinese(110, y, (uint8_t *)(states[i] ? "开" : "关"),
                        states[i] ? LCD_GREEN : LCD_GRAY, LCD_BLACK, 16, 0);
                }
                draw_bottom(L_HINT2);
            } else {
                /* 增量刷新：只更新变化的部分 */
                for (int i = 0; i < 4; i++) {
                    /* 光标移动 */
                    if (i == ctrl_sel && i != g_last_ctrl_sel) {
                        int y_old = DATA_Y + g_last_ctrl_sel * ROW_H + 8;
                        lcd_show_string(6, y_old, (const uint8_t *)" ", LCD_BLACK, LCD_BLACK, 16, 0);
                        int y_new = DATA_Y + i * ROW_H + 8;
                        lcd_show_string(6, y_new, (const uint8_t *)">", LCD_YELLOW, LCD_BLACK, 16, 0);
                    }
                    /* 开关状态变化 */
                    if (states[i] != g_last_states[i]) {
                        int y = DATA_Y + i * ROW_H + 8;
                        lcd_show_chinese(110, y, (uint8_t *)(states[i] ? "开" : "关"),
                            states[i] ? LCD_GREEN : LCD_GRAY, LCD_BLACK, 16, 0);
                    }
                }
            }
            /* 保存状态 */
            for (int i = 0; i < 4; i++) g_last_states[i] = states[i];
            g_last_ctrl_sel = ctrl_sel;
        }
        break;
    }
}
