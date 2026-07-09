/*
 * 3路水位 - LM393 DO数字引脚
 *   主水箱:DO→PB1  氮液箱:DO→PA0  磷钾箱:DO→PA1
 */
#include "drv_water_level.h"
#include <stdio.h>
#include "iot_gpio.h"

static const GpioID g_do_pin[TANK_MAX] = {
    GPIO0_PB1, GPIO0_PA0, GPIO0_PA1
};

unsigned int water_level_init(void)
{
    for (int i = 0; i < TANK_MAX; i++) {
        IoTGpioInit(g_do_pin[i]);
        IoTGpioSetDir(g_do_pin[i], IOT_GPIO_DIR_IN);
    }
    printf("[WaterLvl] DO: PB1=水 PA0=氮 PA1=PK\n");
    return 0;
}

bool water_level_is_empty(tank_id_t tank)
{
    if (tank >= TANK_MAX) return true;
    IotGpioValue val = IOT_GPIO_VALUE0;
    IoTGpioGetInputVal(g_do_pin[tank], &val);
    return (val == IOT_GPIO_VALUE0);
}

float water_level_read_pct(tank_id_t tank)
{
    return water_level_is_empty(tank) ? 0.0f : 100.0f;
}
