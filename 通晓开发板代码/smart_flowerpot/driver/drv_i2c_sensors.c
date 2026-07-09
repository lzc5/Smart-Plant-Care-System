/*
 * 板载I2C传感器: SHT30(温湿度) + BH1750(光照)
 * I2C0_M2: PA0=SDA, PA1=SCL
 * SHT30=0x44, BH1750=0x23
 */
#include "drv_i2c_sensors.h"
#include <stdio.h>
#include <string.h>
#include "iot_errno.h"
#include "iot_i2c.h"
#include "los_task.h"

#define I2C_PORT          EI2C0_M2
#define SHT30_ADDR        0x44
#define BH1750_ADDR       0x23

static uint8_t sht30_crc8(uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++)
            crc = (crc & 0x80) ? ((crc << 1) ^ 0x31) : (crc << 1);
    }
    return crc;
}

unsigned int i2c_sensors_init(void)
{
    unsigned int ret = IoTI2cInit(I2C_PORT, EI2C_FRE_400K);
    if (ret != IOT_SUCCESS) {
        printf("[I2C] Init fail:0x%x\n", ret);
        return ret;
    }
    printf("[I2C] PA0=SDA PA1=SCL OK\n");

    /* BH1750: 连续高分辨率模式 */
    uint8_t cmd = 0x10;
    IoTI2cWrite(I2C_PORT, BH1750_ADDR, &cmd, 1);

    /* SHT30测试 */
    float t, h;
    if (read_sht30(&t, &h) == 0)
        printf("[I2C] SHT30 OK T=%.1f°C H=%.1f%%\n", t, h);

    printf("[I2C] Sensors ready\n");
    return 0;
}

int read_sht30(float *temp, float *humi)
{
    uint8_t cmd[2] = {0x22, 0x36};  /* 高重复性, 每秒2次 */
    uint8_t data[6] = {0};

    IoTI2cWrite(I2C_PORT, SHT30_ADDR, cmd, 2);
    LOS_Msleep(20);
    unsigned int ret = IoTI2cRead(I2C_PORT, SHT30_ADDR, data, 6);
    if (ret != 0) return -1;

    /* 验证CRC */
    if (sht30_crc8(data, 2) != data[2]) return -1;
    if (sht30_crc8(data + 3, 2) != data[5]) return -1;

    uint16_t raw_t = (data[0] << 8) | data[1];
    uint16_t raw_h = (data[3] << 8) | data[4];

    *temp = -45.0f + 175.0f * (float)raw_t / 65535.0f;
    *humi = 100.0f * (float)raw_h / 65535.0f;

    if (*humi > 100.0f) *humi = 100.0f;
    return 0;
}

unsigned int read_bh1750_lux(void)
{
    uint8_t data[2] = {0};
    unsigned int ret = IoTI2cRead(I2C_PORT, BH1750_ADDR, data, 2);
    if (ret != 0) return 0;

    uint16_t raw = (data[0] << 8) | data[1];
    return (unsigned int)((float)raw / 1.2f);  /* 高分辨率模式 */
}
