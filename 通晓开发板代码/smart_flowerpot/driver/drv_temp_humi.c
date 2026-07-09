/*
 * RS485 温湿度传感器驱动 - Modbus RTU (USB转RS485自动流向)
 *
 * 硬件: UART1 (Type-C USB转RS485)
 * 从机地址: 0x02 (7合1用0x01)
 */
#include "drv_temp_humi.h"
#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "los_task.h"
#include "iot_errno.h"
#include "lz_hardware/uart.h"

#define RS485_UART_ID       2
#define MODBUS_SLAVE_ADDR   0x02
#define MODBUS_BAUD_RATE    9600
#define MODBUS_MAX_RETRY    3
#define MODBUS_FUNC_READ    0x03
#define REG_TEMPERATURE     0x0000
#define REG_HUMIDITY        0x0001

static bool g_sensor_online = false;
static unsigned int g_uart_id = RS485_UART_ID;

static unsigned short modbus_crc16(const unsigned char *buf, unsigned int len)
{
    unsigned short crc = 0xFFFF;
    for (unsigned int p = 0; p < len; p++) {
        crc ^= (unsigned short)buf[p];
        for (int i = 8; i != 0; i--) {
            if (crc & 0x0001) { crc >>= 1; crc ^= 0xA001; }
            else crc >>= 1;
        }
    }
    return crc;
}

unsigned int temp_humi_init(void)
{
    printf("[TempHumi] Using UART%d (init by soil_7in1)\n", g_uart_id);

    temp_humi_data_t test;
    if (temp_humi_read(&test) == 0) {
        g_sensor_online = true;
        printf("[TempHumi] Online! T=%.1f H=%.1f\n",
               test.temperature, test.humidity);
    } else {
        g_sensor_online = false;
        printf("[TempHumi] Not detected, using defaults\n");
    }
    return 0;
}

unsigned int temp_humi_read(temp_humi_data_t *out)
{
    unsigned char send[8], recv[32];
    int retry, rx_len;

    memset(out, 0, sizeof(*out));
    out->valid = false;

    for (retry = 0; retry < MODBUS_MAX_RETRY; retry++) {
        send[0] = MODBUS_SLAVE_ADDR;
        send[1] = MODBUS_FUNC_READ;
        send[2] = (REG_TEMPERATURE >> 8) & 0xFF;
        send[3] = REG_TEMPERATURE & 0xFF;
        send[4] = 0x00;
        send[5] = 0x02;
        unsigned short crc = modbus_crc16(send, 6);
        send[6] = crc & 0xFF;
        send[7] = (crc >> 8) & 0xFF;

        LzUartWrite(g_uart_id, send, 8);
        LOS_Msleep(80);

        memset(recv, 0, sizeof(recv));
        rx_len = LzUartRead(g_uart_id, recv, 32);

        if (rx_len < 7) continue;
        if (recv[0] != MODBUS_SLAVE_ADDR) continue;
        if (recv[1] != MODBUS_FUNC_READ) continue;

        unsigned char dlen = recv[2];
        if (dlen < 4) continue;
        unsigned short rcr = recv[3+dlen] | (recv[4+dlen] << 8);
        if (rcr != modbus_crc16(recv, 3+dlen)) continue;

        short tr = (short)((recv[3] << 8) | recv[4]);
        out->temperature = (float)tr / 10.0f;
        unsigned short hr = (recv[5] << 8) | recv[6];
        out->humidity = (float)hr / 10.0f;

        if (out->temperature < -40 || out->temperature > 85 ||
            out->humidity < 0 || out->humidity > 100) continue;

        out->valid = true;
        g_sensor_online = true;
        return 0;
    }
    g_sensor_online = false;
    return 1;
}

float temp_humi_read_temperature(void)
{
    temp_humi_data_t d;
    return (temp_humi_read(&d) == 0) ? d.temperature : 25.0f;
}

float temp_humi_read_humidity(void)
{
    temp_humi_data_t d;
    return (temp_humi_read(&d) == 0) ? d.humidity : 50.0f;
}

bool temp_humi_is_online(void) { return g_sensor_online; }
