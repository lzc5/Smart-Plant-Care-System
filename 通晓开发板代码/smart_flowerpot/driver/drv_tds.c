/*
 * Copyright (c) 2024 SmartFlowerPot Project
 */

#include "drv_tds.h"
#include <stdio.h>
#include <math.h>
#include "iot_errno.h"
#include "iot_adc.h"

#define TDS_ADC_CHANNEL     6       /* GPIO0_PC6 - avoid LCD SPI conflict */
#define ADC_VREF            3.3f    /* ADC参考电压 */
#define ADC_RESOLUTION      1024.0f /* 10位ADC */

unsigned int tds_dev_init(void)
{
    unsigned int ret = IoTAdcInit(TDS_ADC_CHANNEL);
    if (ret != IOT_SUCCESS) {
        printf("[TDS] ADC%d init fail:0x%x\n", TDS_ADC_CHANNEL, ret);
        return ret;
    }
    printf("[TDS] Init OK (ADC%d)\n", TDS_ADC_CHANNEL);
    return IOT_SUCCESS;
}

unsigned int tds_read_raw(void)
{
    unsigned int data = 0;
    IoTAdcGetVal(TDS_ADC_CHANNEL, &data);
    return data;
}

float tds_read_ppm(float temperature)
{
    unsigned int raw  = tds_read_raw();
    float        voltage = (float)raw * ADC_VREF / ADC_RESOLUTION;

    /* TDS传感器传递函数: V_out = 2.5 + 0.001 * TDS (25°C)
     * 推导: TDS = (V - 2.5) / 0.001
     * 温度补偿: TDS_corrected = TDS_raw / (1 + 0.02*(T - 25))
     */
    float tds_raw = (voltage - 2.5f) / 0.001f;
    if (tds_raw < 0.0f) tds_raw = 0.0f;

    float compensation = 1.0f + 0.02f * (temperature - 25.0f);
    return tds_raw / compensation;
}

nutrient_level_t tds_evaluate_nutrient(float tds_ppm)
{
    if (tds_ppm < 200.0f)  return NUTRIENT_LOW;
    if (tds_ppm < 500.0f)  return NUTRIENT_MODERATE;
    if (tds_ppm < 1000.0f) return NUTRIENT_GOOD;
    return NUTRIENT_EXCESSIVE;
}

const char *tds_nutrient_str(nutrient_level_t level)
{
    switch (level) {
    case NUTRIENT_LOW:       return "缺肥";
    case NUTRIENT_MODERATE:  return "适中";
    case NUTRIENT_GOOD:      return "充足";
    case NUTRIENT_EXCESSIVE: return "过浓";
    default:                 return "未知";
    }
}
