/*
 * Copyright (c) 2024 SmartFlowerPot Project
 */

#ifndef __SMART_FLOWERPOT_H__
#define __SMART_FLOWERPOT_H__

#include <stdbool.h>

/* ============ 控制阈值 ============ */
#define SOIL_DRY_THRESHOLD      30.0f
#define SOIL_WET_ENOUGH         70.0f
#define TDS_LOW_THRESHOLD       200.0f
#define TDS_EXCESS_THRESHOLD    1000.0f
#define LIGHT_LOW_THRESHOLD     500.0f
#define LIGHT_DAY_MIN_HOUR      6
#define LIGHT_DAY_MAX_HOUR      20
#define TEMP_HIGH_THRESHOLD     38.0f
#define TEMP_LOW_THRESHOLD      5.0f
#define HUMI_LOW_THRESHOLD      20.0f

/* 控制间隔 (毫秒) */
#define SENSOR_READ_INTERVAL    3000
#define CONTROL_CHECK_INTERVAL  5000
#define DISPLAY_REFRESH_MS      2000

/* 执行器参数 */
#define WATER_DURATION_SEC      5
#define FERT_VOLUME_ML          10
#define SOIL_LOOSEN_INTERVAL    3600

/* LCD 页面 */
#define PAGE_ENV     0
#define PAGE_SOIL    1
#define PAGE_FERT    2
#define PAGE_CTRL    3
#define PAGE_MAX     4

/* ============ 数据结构 ============ */

/* 传感器数据汇总 */
typedef struct {
    /* 环境 */
    float air_temp;
    float air_humi;
    float light_lux;
    /* 土壤 */
    float soil_moisture;
    float tds_ppm;
    float soil_n;           /* 氮 mg/kg */
    float soil_p;           /* 磷 mg/kg */
    float soil_k;           /* 钾 mg/kg */
    float soil_ph;          /* 酸碱度 */
    float salinity;         /* 盐分 mg/kg */
    /* 水肥 */
    bool  water_empty;
    float water_level;      /* 主水箱 */
    float fert_n_level;     /* 氮液箱 */
    float fert_pk_level;    /* 磷钾混合液箱 */
} flowerpot_sensor_data_t;

/* 执行器状态汇总 */
typedef struct {
    bool pump_water;       /* 水泵A: 浇水 */
    bool pump_n;           /* 水泵B: 氮液 */
    bool pump_pk;          /* 水泵C: 磷钾液 */
    bool light_on;         /* 补光灯 */
    bool motor_loosening;  /* 松土电机 */
} flowerpot_actuator_state_t;

/* 系统模式 */
typedef enum {
    MODE_AUTO,
    MODE_MANUAL,
    MODE_SLEEP
} flowerpot_mode_t;

/* ============ 全局API ============ */
void smart_flowerpot_example(void);

#endif /* __SMART_FLOWERPOT_H__ */
