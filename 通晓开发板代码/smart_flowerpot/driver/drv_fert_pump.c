/*
 * Copyright (c) 2024 SmartFlowerPot Project
 */

#include "drv_fert_pump.h"
#include <stdio.h>
#include "iot_errno.h"
#include "iot_gpio.h"

#define FERT_PUMP_GPIO      GPIO0_PB7    /* 液肥泵继电器 */
#define DEFAULT_VOLUME_ML   10           /* 默认施肥量 */

static bool         g_fert_running = false;
static unsigned int g_volume_ml    = DEFAULT_VOLUME_ML;

void fert_pump_init(void)
{
    unsigned int ret = IoTGpioInit(FERT_PUMP_GPIO);
    if (ret != IOT_SUCCESS) {
        printf("[FertPump] GPIO%d init fail:0x%x\n", FERT_PUMP_GPIO, ret);
        return;
    }
    IoTGpioSetDir(FERT_PUMP_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(FERT_PUMP_GPIO, IOT_GPIO_VALUE0);
    printf("[FertPump] Init OK (volume=%uml)\n", g_volume_ml);
}

void fert_pump_on(void)
{
    IoTGpioSetOutputVal(FERT_PUMP_GPIO, IOT_GPIO_VALUE1);
    g_fert_running = true;
    printf("[FertPump] ON\n");
}

void fert_pump_off(void)
{
    IoTGpioSetOutputVal(FERT_PUMP_GPIO, IOT_GPIO_VALUE0);
    g_fert_running = false;
    printf("[FertPump] OFF\n");
}

bool fert_pump_is_running(void)
{
    return g_fert_running;
}

void fert_pump_set_volume(unsigned int ml)
{
    g_volume_ml = ml;
}
