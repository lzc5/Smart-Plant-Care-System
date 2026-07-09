# ESP32-S3-EYE YOLO 训练拍照 Demo 说明

## 概述

本项目是一个基于 **ESP32-S3-EYE** 开发板的摄像头拍照系统，专为 **YOLO 目标检测模型训练** 采集图像数据而设计。设备启动 WiFi 热点，用户通过手机或电脑连接后可进行实时预览、拍照、连拍、下载和删除照片等操作。

---

## 硬件平台

| 组件 | 型号 | 说明 |
|------|------|------|
| 主控 | ESP32-S3-EYE | Espressif 官方开发板 (v2.x) |
| 摄像头 | OV2640 | 板载，DVP 8-bit 并行接口 |
| 存储 | MicroSD 卡 | SD_MMC 1-bit 模式 (CLK/CMD/D0) |
| LED | WS2812 RGB | GPIO 48（可选，代码中未使用） |
| 按键 | BOOT 按钮 | GPIO 0（可选用作硬件拍照键） |

---

## 文件说明

```
sketch_jul8a/
├── sketch_jul8a.ino    # 主程序：摄像头、WiFi、SD 卡、Web 服务
├── camera_pins.h       # 引脚定义：OV2640 摄像头 + SD 卡
├── web_ui.h            # Web 界面：HTML/CSS/JS 单页面应用
└── partitions.csv      # 分区表：16MB Flash 自定义分区
```

### 1. `sketch_jul8a.ino` — 主程序

核心功能模块：

| 模块 | 函数 | 功能 |
|------|------|------|
| **摄像头** | `initCamera()` | 初始化 OV2640，配置为 VGA (640×480) JPEG 输出 |
| **WiFi** | `initWiFi()` | 启动 AP 模式，SSID: `liu5`，IP: `192.168.4.1` |
| **SD 卡** | `initSDCard()` | 初始化 SD_MMC 1-bit 模式，创建 `/photos` 目录 |
| **计数器** | `readCounter()` / `saveCounter()` | 照片编号持久化到 SD 卡 `/photos/.counter` |
| **Web 路由** | 见下方路由表 | 处理所有 HTTP 请求 |

#### Web API 路由

| 路由 | 方法 | 功能 |
|------|------|------|
| `/` | GET | 主页 — Web 控制界面 |
| `/stream` | GET | MJPEG 实时预览流 |
| `/capture` | GET | 拍照（有 SD 卡存文件返回 JSON，无 SD 卡直接下载 JPEG） |
| `/list` | GET | 照片列表（JSON，含文件名、大小、SD 剩余空间） |
| `/photo?name=xxx` | GET | 下载指定照片 |
| `/delete?name=xxx` | GET | 删除指定照片 |
| `/status` | GET | 系统状态（JSON，含 SD 状态、照片数、分辨率） |

#### 初始化流程

```
[1/4] 摄像头 → [2/4] WiFi AP → [3/4] Web 服务器 → [4/4] SD 卡
```

> SD 卡放在最后初始化，即使未插卡，实时预览和 WiFi 也能正常工作。

---

### 2. `camera_pins.h` — 引脚定义

#### OV2640 摄像头引脚（DVP 8-bit 并行接口）

| 信号 | GPIO | 说明 |
|------|------|------|
| `PWDN` | -1 | 未连接 |
| `RESET` | -1 | 软件复位 |
| `XCLK` | 15 | 20MHz 主时钟 |
| `SIOD` | 4 | SCCB 数据 (SDA) |
| `SIOC` | 5 | SCCB 时钟 (SCL) |
| `D7` | 16 | Y9 — 数据位 7 |
| `D6` | 17 | Y8 — 数据位 6 |
| `D5` | 18 | Y7 — 数据位 5 |
| `D4` | 12 | Y6 — 数据位 4 |
| `D3` | 10 | Y5 — 数据位 3 |
| `D2` | 8 | Y4 — 数据位 2 |
| `D1` | 9 | Y3 — 数据位 1 |
| `D0` | 11 | Y2 — 数据位 0 |
| `VSYNC` | 6 | 垂直同步 |
| `HREF` | 7 | 水平参考 |
| `PCLK` | 13 | 像素时钟 |

#### SD 卡引脚（SD_MMC 1-bit 模式）

| 信号 | GPIO |
|------|------|
| CLK | 39 |
| CMD | 38 |
| D0 | 40 |

#### 其他板载外设

| 外设 | GPIO | 说明 |
|------|------|------|
| WS2812 RGB LED | 48 | ESP32-S3-EYE 板载，代码中未驱动 |
| BOOT 按钮 | 0 | 可用作硬件拍照键，代码中未使用 |

---

### 3. `web_ui.h` — Web 操作界面

单页面应用 (SPA)，整个 HTML/CSS/JS 以 C++ Raw String Literal 形式嵌入 Flash，**无需 SPIFFS 文件系统**。

#### 界面功能

| 区域 | 功能 |
|------|------|
| **顶部状态栏** | SD 卡状态徽章、PSRAM 状态 |
| **实时预览** | MJPEG 视频流，断线自动重连（3 秒间隔） |
| **拍照按钮** | 单张拍照，有拍照闪光动画 |
| **连拍控制** | 下拉选择 ×1/×3/×5/×10，连拍间隔 400ms |
| **照片画廊** | 缩略图网格展示，悬停显示下载/删除按钮 |
| **下载全部** | 批量下载所有照片（间隔 300ms 避免浏览器拦截） |
| **底部状态栏** | 预览状态指示灯、IP 地址、SD 剩余空间、照片总数 |
| **Toast 提示** | 操作结果反馈（成功/失败） |

#### 设计特点

- 🌑 **暗色主题**：以 `#0f0f1a` 为背景，`#ff4757` 红为主色调
- 📱 **响应式布局**：适配手机和桌面浏览器
- 🔄 **自动刷新**：每 10 秒轮询照片列表
- ⚡ **拍照动画**：白色闪光覆盖层 (400ms 淡出)
- 📥 **双模式支持**：有 SD 卡时存文件，无 SD 卡时直接触发浏览器下载

---

### 4. `partitions.csv` — 分区表

适用于 **16MB Flash** 的 ESP32-S3：

```
# Name     Type   SubType  Offset     Size       Flags
nvs        data   nvs      0x9000     0x5000      (20KB)
otadata    data   ota      0xe000     0x2000      (8KB)
app0       app    ota_0    0x10000    0xC00000    (12MB)
spiffs     data   spiffs   0xC10000   0x3F0000    (~4MB)
```

| 分区 | 大小 | 用途 |
|------|------|------|
| `nvs` | 20 KB | WiFi 凭证等非易失存储 |
| `otadata` | 8 KB | OTA 升级数据 |
| `app0` | 12 MB | 固件程序（含 Web UI 嵌入） |
| `spiffs` | ~4 MB | SPIFFS 文件系统（本 Demo 未使用） |

---

## 使用方式

### 1. Arduino IDE 配置

```
开发板：ESP32S3 Dev Module
Flash Size：16MB (128Mb)
Partition Scheme：Custom (选择 sketch 目录下的 partitions.csv)
PSRAM：OPI PSRAM
USB CDC On Boot：Enabled（方便查看串口日志）
```

### 2. 依赖库

在 Arduino 库管理器中安装：
- **esp32-camera** by Espressif Systems

### 3. 运行步骤

1. **编译上传** 代码到 ESP32-S3-EYE
2. **插入 MicroSD 卡**（推荐 FAT32 格式）
3. **打开串口监视器**（115200 baud）查看初始化日志
4. **用手机/电脑连接 WiFi**：SSID `liu5`，密码 `a1213526063`
5. **浏览器打开** `http://192.168.4.1`
6. **开始拍照** 🎉

### 4. WiFi 配置

如需修改 WiFi 名称和密码，编辑 `sketch_jul8a.ino` 中的宏定义：

```cpp
#define WIFI_SSID       "liu5"
#define WIFI_PASSWORD   "a1213526063"
```

### 5. 照片存储路径

所有照片保存在 SD 卡的 `/photos/` 目录下，命名格式为 `IMG_0001.jpg`、`IMG_0002.jpg`……编号自动递增并通过 `/photos/.counter` 文件持久化，重启不会重置。

---

## 拍照参数

| 参数 | 值 | 说明 |
|------|-----|------|
| 分辨率 | VGA (640×480) | JPEG 格式 |
| JPEG 质量 | 12 | 0-63，越小越清晰（该库特殊） |
| 帧缓冲 | 2 (PSRAM) | 双缓冲 |
| 摄像头时钟 | 20 MHz | |
| 白平衡 | 自动 | |
| 曝光控制 | 自动 | |
| 增益控制 | 自动 | |
| 镜像/翻转 | 关闭 | 如需水平/垂直翻转可修改 `set_hmirror`/`set_vflip` |

---

## 注意事项

1. **必须使用 16MB Flash** 的 ESP32-S3 模组，否则需调整分区表
2. **SD 卡非必须**：不插卡时拍照会直接触发浏览器下载（直传模式），但预览正常
3. **WiFi 是 AP 模式**，连接后会断开局域网，手机可能提示"无法上网"——正常现象
4. **同时只能一个客户端** 查看 MJPEG 流，多个客户端会导致流中断
5. **照片编号** 存储在 SD 卡上，格式化 SD 卡后编号会重新从 1 开始
