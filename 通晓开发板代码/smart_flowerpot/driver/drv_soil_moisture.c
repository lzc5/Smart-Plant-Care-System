/*
 * Copyright (c) 2024 SmartFlowerPot Project
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

#include "drv_soil_moisture.h"
#include <stdio.h>
#include "los_task.h"
#include "iot_errno.h"
#include "iot_adc.h"

#define SOIL_ADC_CHANNEL    4       /* GPIO0_PC4 - avoid LCD SPI conflict */
#define DEFAULT_DRY_ADC     300     /* 干燥校准值 */
#define DEFAULT_WET_ADC     950     /* 湿润校准值 */

static unsigned int g_dry_adc = DEFAULT_DRY_ADC;
static unsigned int g_wet_adc = DEFAULT_WET_ADC;

unsigned int soil_moisture_init(void)
{
    unsigned int ret = IoTAdcInit(SOIL_ADC_CHANNEL);
    if (ret != IOT_SUCCESS) {
        printf("[Soil] ADC%d init fail:0x%x\n", SOIL_ADC_CHANNEL, ret);
        return ret;
    }
    printf("[Soil] Init OK (ADC%d)\n", SOIL_ADC_CHANNEL);
    return IOT_SUCCESS;
}

unsigned int soil_moisture_read_raw(void)
{
    unsigned int data = 0;
    IoTAdcGetVal(SOIL_ADC_CHANNEL, &data);
    return data;
}

float soil_moisture_read_percent(void)
{
    unsigned int raw = soil_moisture_read_raw();
    if (g_wet_adc == g_dry_adc) return 0.0f;
    if (raw <= g_dry_adc) return 0.0f;
    if (raw >= g_wet_adc) return 100.0f;
    return (float)(raw - g_dry_adc) / (float)(g_wet_adc - g_dry_adc) * 100.0f;
}

void soil_moisture_calibrate_dry(void)
{
    unsigned int total = 0;
    printf("[Soil] Calibrating DRY...\n");
    for (int i = 0; i < 10; i++) {
        total += soil_moisture_read_raw();
        LOS_Msleep(50);
    }
    g_dry_adc = total / 10;
    printf("[Soil] DRY ADC = %u\n", g_dry_adc);
}

void soil_moisture_calibrate_wet(void)
{
    unsigned int total = 0;
    printf("[Soil] Calibrating WET...\n");
    for (int i = 0; i < 10; i++) {
        total += soil_moisture_read_raw();
        LOS_Msleep(50);
    }
    g_wet_adc = total / 10;
    printf("[Soil] WET ADC = %u\n", g_wet_adc);
}
