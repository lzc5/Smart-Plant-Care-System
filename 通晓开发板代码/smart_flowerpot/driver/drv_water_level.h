/**
 * @file drv_water_level.h
 * @brief 3路水位检测 - LM393 DO数字引脚 (最终方案)
 *   主水箱:DO→PB1  氮液箱:DO→PA0  磷钾箱:DO→PA1
 *   DO低=有水(读1), DO高=无水(读0)
 */
#ifndef __DRV_WATER_LEVEL_H__
#define __DRV_WATER_LEVEL_H__

#include <stdbool.h>

typedef enum { TANK_WATER=0, TANK_N=1, TANK_PK=2, TANK_MAX=3 } tank_id_t;

unsigned int water_level_init(void);
bool         water_level_is_empty(tank_id_t tank);
float        water_level_read_pct(tank_id_t tank);

#endif
