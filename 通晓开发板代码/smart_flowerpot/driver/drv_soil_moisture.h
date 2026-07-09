/*
 * Copyright (c) 2024 SmartFlowerPot Project
 * Licensed under the Apache License, Version 2.0 (the "License");
 */

/**
 * @file drv_soil_moisture.h
 * @brief 土壤湿度传感器驱动 (电容式/电阻式探头, ADC采集)
 *
 * 工作原理: 土壤含水量越高 -> 导电/介电常数越大 -> ADC读数越高
 * 映射: 百分比 = (raw - dry_val) / (wet_val - dry_val) * 100
 */

#ifndef __DRV_SOIL_MOISTURE_H__
#define __DRV_SOIL_MOISTURE_H__

unsigned int soil_moisture_init(void);
unsigned int soil_moisture_read_raw(void);
float        soil_moisture_read_percent(void);
void         soil_moisture_calibrate_dry(void);
void         soil_moisture_calibrate_wet(void);

#endif
