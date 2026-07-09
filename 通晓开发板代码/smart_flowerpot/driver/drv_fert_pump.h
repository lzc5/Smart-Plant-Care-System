/**
 * @file drv_fert_pump.h
 * @brief 液体肥料泵驱动 (GPIO继电器控制)
 */

#ifndef __DRV_FERT_PUMP_H__
#define __DRV_FERT_PUMP_H__

#include <stdbool.h>

void fert_pump_init(void);
void fert_pump_on(void);
void fert_pump_off(void);
bool fert_pump_is_running(void);
void fert_pump_set_volume(unsigned int ml); /* 设定施肥量(毫升) */

#endif
