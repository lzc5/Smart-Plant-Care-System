/**
 * @file drv_plant_light.h
 * @brief 植物补光灯驱动 - 全光谱LED (GPIO/PWM可调)
 *
 * 补光策略: 当日光不足(BH1750<阈值)且处于白天时段，自动开启补光
 */

#ifndef __DRV_PLANT_LIGHT_H__
#define __DRV_PLANT_LIGHT_H__

#include <stdbool.h>

void plant_light_init(void);
void plant_light_on(void);
void plant_light_off(void);
void plant_light_set_brightness(unsigned int duty); /* PWM调光 0-100 */
bool plant_light_is_on(void);

#endif
