/*
 * camera_pins.h — ESP32-S3-EYE 摄像头与 SD 卡引脚定义
 *
 * 适用硬件: Espressif ESP32-S3-EYE (v2.x)
 * 摄像头: OV2640 (板载)
 * SD 卡: MicroSD 卡槽 (SD_MMC 1-bit 模式)
 *
 * 如果你使用的是其他开发板，请根据实际接线修改以下引脚定义。
 */

#ifndef CAMERA_PINS_H
#define CAMERA_PINS_H

// ============================================================
// OV2640 摄像头引脚 (DVP 8-bit 并行接口)
// ============================================================

#define CAM_PIN_PWDN   -1   // Power Down — ESP32-S3-EYE 未连接
#define CAM_PIN_RESET  -1   // Reset — ESP32-S3-EYE 未连接 (软件复位)

#define CAM_PIN_XCLK   15   // 主时钟输出 (20MHz → OV2640)
#define CAM_PIN_SIOD    4   // SCCB 串行数据 (SDA)
#define CAM_PIN_SIOC    5   // SCCB 串行时钟 (SCL)

#define CAM_PIN_D7     16   // Y9 — 数据位 7
#define CAM_PIN_D6     17   // Y8 — 数据位 6
#define CAM_PIN_D5     18   // Y7 — 数据位 5
#define CAM_PIN_D4     12   // Y6 — 数据位 4
#define CAM_PIN_D3     10   // Y5 — 数据位 3
#define CAM_PIN_D2      8   // Y4 — 数据位 2
#define CAM_PIN_D1      9   // Y3 — 数据位 1
#define CAM_PIN_D0     11   // Y2 — 数据位 0

#define CAM_PIN_VSYNC   6   // 垂直同步信号
#define CAM_PIN_HREF    7   // 水平参考信号
#define CAM_PIN_PCLK   13   // 像素时钟输入

// ============================================================
// SD 卡引脚 (SD_MMC 1-bit 模式)
// ============================================================
// 1-bit 模式仅需 CLK + CMD + D0 三根信号线，
// 速度约 20MB/s，完全满足照片写入需求，稳定性最佳。

#define SDMMC_CLK      39
#define SDMMC_CMD      38
#define SDMMC_D0       40

// ============================================================
// 板载外设引脚 (可选)
// ============================================================

#define PIN_LED        48   // WS2812 RGB LED (仅 ESP32-S3-EYE)
#define PIN_BTN         0   // BOOT 按钮 (可用作硬件拍照键)

#endif // CAMERA_PINS_H
