/**
 * @file drv_soil_7in1.h
 * @brief RS485 7合1土壤传感器驱动 (Modbus RTU)
 *
 * 传感器型号: 7合1土壤综合传感器 (RS485接口)
 * 从机地址: 0x01 (默认, 与空气温湿度传感器不同地址避免冲突)
 *
 * 寄存器映射 (功能码0x03, 起始地址0x0000, 长度8):
 *   寄存器0: 土壤温度  (÷10, 负数为补码, °C)
 *   寄存器1: 土壤湿度  (÷10, %)
 *   寄存器2: 电导率EC  (uS/cm)
 *   寄存器3: 盐分      (mg/kg)
 *   寄存器4: 氮 N      (mg/kg)
 *   寄存器5: 磷 P      (mg/kg)
 *   寄存器6: 钾 K      (mg/kg)
 *   寄存器7: PH值      (÷10)
 */

#ifndef __DRV_SOIL_7IN1_H__
#define __DRV_SOIL_7IN1_H__

#include <stdbool.h>

/* 7合1传感器数据 */
typedef struct {
    float soil_temp;       /* 土壤温度 °C */
    float soil_moisture;   /* 土壤湿度 % */
    unsigned int ec;       /* 电导率 uS/cm */
    unsigned int salinity; /* 盐分 mg/kg */
    unsigned int nitrogen; /* 氮 N mg/kg */
    unsigned int phosphorus; /* 磷 P mg/kg */
    unsigned int potassium;  /* 钾 K mg/kg */
    float ph;              /* PH值 */
    bool  valid;           /* 数据有效 */
} soil_7in1_data_t;

/* API */
unsigned int soil_7in1_init(void);
unsigned int soil_7in1_read(soil_7in1_data_t *out);
bool soil_7in1_is_online(void);

/* 便捷读取 */
float soil_7in1_read_moisture(void);
float soil_7in1_read_temp(void);
float soil_7in1_read_ph(void);
unsigned int soil_7in1_read_nitrogen(void);
unsigned int soil_7in1_read_phosphorus(void);
unsigned int soil_7in1_read_potassium(void);
unsigned int soil_7in1_read_ec(void);

#endif
