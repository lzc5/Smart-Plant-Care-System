/**
 * @file gui_display.h
 * @brief 智能花盆 LCD 多页显示 (环境/土壤/水肥)
 */
#ifndef __GUI_DISPLAY_H__
#define __GUI_DISPLAY_H__

#include "../app/smart_flowerpot.h"

/* PAGE_* 定义在 smart_flowerpot.h */

void gui_display_init(void);
void gui_display_show_page(int page, const flowerpot_sensor_data_t *s,
                           const flowerpot_actuator_state_t *a,
                           int wifi_ok, const char *ip,
                           int ctrl_sel);

#endif
