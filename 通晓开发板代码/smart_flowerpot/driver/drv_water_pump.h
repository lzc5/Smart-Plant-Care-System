/**
 * @file drv_water_pump.h
 * @brief 水泵A驱动 - L9110S PWM调速 + 定时定量
 */

#ifndef __DRV_WATER_PUMP_H__
#define __DRV_WATER_PUMP_H__

#include <stdbool.h>

void water_pump_init(void);
void water_pump_on(unsigned int duty);           /* duty: 0-100% */
void water_pump_off(void);
void water_pump_run_timed(unsigned int duty, unsigned int ms); /* duty%, ms */
bool water_pump_is_running(void);
void water_pump_set_duration(unsigned int seconds);
unsigned int water_pump_get_duration(void);
void water_pump_set_duty(unsigned int duty);
unsigned int water_pump_get_duty(void);

#endif
