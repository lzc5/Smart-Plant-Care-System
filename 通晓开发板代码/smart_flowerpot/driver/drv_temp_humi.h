/**
 * @file drv_temp_humi.h
 * @brief RS485 温湿度传感器驱动 (Modbus RTU协议)
 *
 * 适用传感器型号 (RS485接口, Modbus RTU):
 *   - 建大仁科 RS-WS-N01-2 温湿度变送器
 *   - 类似Modbus温湿度传感器模块
 *
 * Modbus RTU 通信参数:
 *   - 默认地址: 0x01
 *   - 波特率: 9600 bps
 *   - 数据位: 8, 停止位: 1, 校验: 无
 *   - 功能码: 0x03 (读保持寄存器) 或 0x04 (读输入寄存器)
 *
 * 寄存器映射:
 *   - 0x0000: 温度值 (实际值×10, 有符号16位)
 *     例: 285 = 28.5°C, -50 = -5.0°C
 *   - 0x0001: 湿度值 (实际值×10, 无符号16位)
 *     例: 550 = 55.0%RH
 *
 * RS485 硬件接线 (RK2206):
 *   - UART1_M1 RX  (GPIO0_PA6) -> RS485模块 RO
 *   - UART1_M1 TX  (GPIO0_PA7) -> RS485模块 DI
 *   - GPIO0_PA5               -> RS485模块 DE/RE (收发方向控制)
 *   - VCC (3.3V/5V)           -> RS485模块 VCC
 *   - GND                     -> 共地
 */

#ifndef __DRV_TEMP_HUMI_H__
#define __DRV_TEMP_HUMI_H__

#include <stdbool.h>

/**
 * @brief 温湿度数据结构
 */
typedef struct {
    float temperature;   /* 温度 °C */
    float humidity;      /* 湿度 %RH */
    bool  valid;         /* 数据是否有效 */
} temp_humi_data_t;

/**
 * @brief 初始化RS485温湿度传感器
 * @note 配置UART和RS485方向控制引脚
 * @return 0=成功, 其他=失败
 */
unsigned int temp_humi_init(void);

/**
 * @brief 读取温湿度数据
 * @param out 输出数据指针
 * @return 0=成功, 其他=失败
 */
unsigned int temp_humi_read(temp_humi_data_t *out);

/**
 * @brief 读取温度值 (便捷函数)
 * @return 温度 °C, 传感器故障时返回默认值 25.0
 */
float temp_humi_read_temperature(void);

/**
 * @brief 读取湿度值 (便捷函数)
 * @return 湿度 %RH, 传感器故障时返回默认值 50.0
 */
float temp_humi_read_humidity(void);

/**
 * @brief 检查传感器是否在线
 * @return true=在线, false=离线
 */
bool temp_humi_is_online(void);

#endif /* __DRV_TEMP_HUMI_H__ */
