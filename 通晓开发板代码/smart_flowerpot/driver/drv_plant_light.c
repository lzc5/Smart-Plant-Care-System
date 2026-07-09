/*
 * Copyright (c) 2024 SmartFlowerPot Project
 */

#include "drv_plant_light.h"
#include <stdio.h>
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_pwm.h"

#define PLANT_LIGHT_GPIO    GPIO0_PA3    /* PA3空闲, PC4释放给ADC水位 */
#define PLANT_LIGHT_PWM     EPWMDEV_PWM7_M0  /* PWM调光 */

static bool g_light_on = false;

void plant_light_init(void)
{
    /* GPIO模式 */
    unsigned int ret = IoTGpioInit(PLANT_LIGHT_GPIO);
    if (ret != IOT_SUCCESS) {
        printf("[Light] GPIO%d init fail:0x%x\n", PLANT_LIGHT_GPIO, ret);
        return;
    }
    IoTGpioSetDir(PLANT_LIGHT_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(PLANT_LIGHT_GPIO, IOT_GPIO_VALUE0);

    /* PWM模式 (可调亮度) */
    IoTPwmInit(PLANT_LIGHT_PWM);

    printf("[Light] Init OK\n");
}

void plant_light_on(void)
{
    IoTGpioSetOutputVal(PLANT_LIGHT_GPIO, IOT_GPIO_VALUE1);
    g_light_on = true;
    printf("[Light] ON\n");
}

void plant_light_off(void)
{
    IoTGpioSetOutputVal(PLANT_LIGHT_GPIO, IOT_GPIO_VALUE0);
    IoTPwmStop(PLANT_LIGHT_PWM);
    g_light_on = false;
    printf("[Light] OFF\n");
}

void plant_light_set_brightness(unsigned int duty)
{
    if (duty > 100) duty = 100;
    if (duty == 0) {
        plant_light_off();
        return;
    }
    IoTPwmStart(PLANT_LIGHT_PWM, duty, 1000);
    if (!g_light_on) {
        IoTGpioSetOutputVal(PLANT_LIGHT_GPIO, IOT_GPIO_VALUE1);
        g_light_on = true;
    }
    printf("[Light] Brightness=%u%%\n", duty);
}

bool plant_light_is_on(void)
{
    return g_light_on;
}
