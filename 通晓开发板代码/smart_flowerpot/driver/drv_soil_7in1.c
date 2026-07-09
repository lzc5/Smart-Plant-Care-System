/*
 * RS485 7合1土壤传感器驱动 - Modbus RTU
 * UART2: PB2(RX) PB3(TX), DE/RE: PB7
 * MAX485供电: 5V
 * 传感器: 地址0x02, 9600bps, 寄存器1-based
 */
#include "drv_soil_7in1.h"
#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "los_task.h"
#include "iot_gpio.h"
#include "iot_uart.h"

#define UART_ID           EUART2_M1
#define RS485_DE_RE       GPIO0_PB7
#define SLAVE_ADDR        0x02
#define BAUD_RATE         9600
#define MAX_RETRY         3
#define REG_COUNT         8

static bool g_online = false;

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

unsigned int soil_7in1_init(void)
{
    printf("[Soil7in1] Init start (UART2 PB2/PB3 DE=PB7)\n");
    IoTGpioInit(RS485_DE_RE);
    IoTGpioSetDir(RS485_DE_RE, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(RS485_DE_RE, IOT_GPIO_VALUE0);

    IotUartAttribute attr;
    attr.baudRate = BAUD_RATE;
    attr.dataBits = IOT_UART_DATA_BIT_8;
    attr.stopBits = IOT_UART_STOP_BIT_1;
    attr.parity   = IOT_UART_PARITY_NONE;
    attr.rxBlock  = IOT_UART_BLOCK_STATE_NONE_BLOCK;
    attr.txBlock  = IOT_UART_BLOCK_STATE_NONE_BLOCK;
    attr.pad      = 0;
    IoTUartInit(UART_ID, &attr);
    printf("[Soil7in1] HW init done, reading...\n");

    soil_7in1_data_t test;
    if (soil_7in1_read(&test) == 0 && test.valid) {
        g_online = true;
        printf("[Soil7in1] OK! T=%.1f Moist=%.1f PH=%.1f N=%u P=%u K=%u\n",
               test.soil_temp, test.soil_moisture, test.ph,
               test.nitrogen, test.phosphorus, test.potassium);
    } else {
        printf("[Soil7in1] Not detected\n");
    }
    return 0;
}

unsigned int soil_7in1_read(soil_7in1_data_t *out)
{
    unsigned char send[8], recv[32];
    int retry, rx_len;

    memset(out, 0, sizeof(*out));
    out->valid = false;

    for (retry = 0; retry < MAX_RETRY; retry++) {
        send[0] = SLAVE_ADDR;
        send[1] = 0x03;
        send[2] = 0x00;
        send[3] = 0x00;  /* 和说明书一致:起始地址0x0000 */
        send[4] = 0x00;
        send[5] = REG_COUNT;
        unsigned short crc = modbus_crc16(send, 6);
        send[6] = crc & 0xFF;
        send[7] = (crc >> 8) & 0xFF;

        IoTGpioSetOutputVal(RS485_DE_RE, IOT_GPIO_VALUE1);
        IoTUartWrite(UART_ID, send, 8);
        LOS_Msleep(10);
        IoTGpioSetOutputVal(RS485_DE_RE, IOT_GPIO_VALUE0);

        LOS_Msleep(100);
        memset(recv, 0, sizeof(recv));
        rx_len = IoTUartRead(UART_ID, recv, 32);

        if (rx_len < 21) continue;
        if (recv[0] != SLAVE_ADDR) continue;
        if (recv[1] != 0x03) continue;
        if (recv[2] < 16) continue;

        unsigned short rcv_crc = recv[3 + 16] | (recv[4 + 16] << 8);
        if (rcv_crc != modbus_crc16(recv, 3 + 16)) continue;

        unsigned short reg[8];
        for (int i = 0; i < 8; i++)
            reg[i] = (recv[3 + i*2] << 8) | recv[4 + i*2];

        if (reg[0] > 0x8000)
            out->soil_temp = -((float)(0xFFFF - reg[0] + 1) / 10.0f);
        else
            out->soil_temp = (float)((short)reg[0]) / 10.0f;

        out->soil_moisture = (float)reg[1] / 10.0f;
        out->ec = reg[2];
        out->salinity = reg[3];
        out->nitrogen = reg[4];
        out->phosphorus = reg[5];
        out->potassium = reg[6];
        out->ph = (float)reg[7] / 10.0f;
        out->valid = true;
        g_online = true;

        static int first = 1;
        if (first) { first = 0;
            printf("[Soil7in1] RAW: %04X %04X %04X %04X %04X %04X %04X %04X\n",
                   reg[0],reg[1],reg[2],reg[3],reg[4],reg[5],reg[6],reg[7]);
            printf("[Soil7in1] T=%.1f Moist=%.1f EC=%u Salt=%u N=%u P=%u K=%u PH=%.1f\n",
                   out->soil_temp, out->soil_moisture, out->ec, out->salinity,
                   out->nitrogen, out->phosphorus, out->potassium, out->ph);
        }
        return 0;
    }
    g_online = false;
    return 1;
}

bool soil_7in1_is_online(void) { return g_online; }

static soil_7in1_data_t g_cache;
static int g_cache_valid = 0;

static void refresh_cache(void) {
    if (soil_7in1_read(&g_cache) != 0) g_cache_valid = 0;
    else g_cache_valid = 1;
}

float soil_7in1_read_moisture(void)    { refresh_cache(); return g_cache_valid ? g_cache.soil_moisture : 0.0f; }
float soil_7in1_read_temp(void)        { refresh_cache(); return g_cache_valid ? g_cache.soil_temp : 25.0f; }
float soil_7in1_read_ph(void)          { refresh_cache(); return g_cache_valid ? g_cache.ph : 7.0f; }
unsigned int soil_7in1_read_nitrogen(void)  { refresh_cache(); return g_cache_valid ? g_cache.nitrogen : 0; }
unsigned int soil_7in1_read_phosphorus(void){ refresh_cache(); return g_cache_valid ? g_cache.phosphorus : 0; }
unsigned int soil_7in1_read_potassium(void) { refresh_cache(); return g_cache_valid ? g_cache.potassium : 0; }
unsigned int soil_7in1_read_ec(void)        { refresh_cache(); return g_cache_valid ? g_cache.ec : 0; }
