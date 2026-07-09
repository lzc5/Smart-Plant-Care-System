/**
 * @file drv_i2c_sensors.h
 * @brief 板载I2C传感器: SHT30(温湿度) + BH1750(光照)
 * I2C总线: EI2C0_M2 (PA0=SDA, PA1=SCL)
 */
#ifndef __DRV_I2C_SENSORS_H__
#define __DRV_I2C_SENSORS_H__

unsigned int i2c_sensors_init(void);
int  read_sht30(float *temp, float *humi);
unsigned int read_bh1750_lux(void);

#endif
