/*
 * ESP32-S3-EYE + OV2640 — YOLO 训练拍照 Demo (v2)
 *
 * 功能:
 *   - OV2640 JPEG 拍照, 照片存 SD 卡, Web 下载到电脑
 *   - WiFi AP 模式 (手机/电脑连热点打开 http://192.168.4.1)
 *   - 实时 MJPEG 预览 + 单拍 + 连拍 + 下载 + 删除
 *
 * 硬件:  ESP32-S3-EYE (板载 OV2640 + MicroSD)
 * 依赖:  esp32-camera by Espressif (库管理器安装)
 * 分区:  Custom / 16MB Flash (需要 sketch 目录下的 partitions.csv)
 */

#include <Arduino.h>
#include "esp_camera.h"
#include "camera_pins.h"
#include "web_ui.h"

#include <WiFi.h>
#include <WebServer.h>
#include <SD_MMC.h>
#include <FS.h>

// ============================================================
// 配置
// ============================================================

#define WIFI_SSID       "liu5"
#define WIFI_PASSWORD   "a1213526063"

#define PHOTO_DIR       "/photos"
#define COUNTER_FILE    "/photos/.counter"

// ============================================================
// 全局变量
// ============================================================

WebServer  server(80);
bool       sdOk       = false;
uint32_t   photoCount = 0;

// ============================================================
// 初始化: 摄像头 (OV2640)
// ============================================================

bool initCamera() {
  camera_config_t cfg;
  memset(&cfg, 0, sizeof(cfg));

  cfg.pin_pwdn       = CAM_PIN_PWDN;
  cfg.pin_reset      = CAM_PIN_RESET;
  cfg.pin_xclk       = CAM_PIN_XCLK;
  cfg.pin_sccb_sda   = CAM_PIN_SIOD;
  cfg.pin_sccb_scl   = CAM_PIN_SIOC;
  cfg.pin_d7         = CAM_PIN_D7;
  cfg.pin_d6         = CAM_PIN_D6;
  cfg.pin_d5         = CAM_PIN_D5;
  cfg.pin_d4         = CAM_PIN_D4;
  cfg.pin_d3         = CAM_PIN_D3;
  cfg.pin_d2         = CAM_PIN_D2;
  cfg.pin_d1         = CAM_PIN_D1;
  cfg.pin_d0         = CAM_PIN_D0;
  cfg.pin_vsync      = CAM_PIN_VSYNC;
  cfg.pin_href       = CAM_PIN_HREF;
  cfg.pin_pclk       = CAM_PIN_PCLK;

  cfg.xclk_freq_hz   = 20000000;
  cfg.ledc_timer     = LEDC_TIMER_0;
  cfg.ledc_channel   = LEDC_CHANNEL_0;
  cfg.pixel_format   = PIXFORMAT_JPEG;
  cfg.frame_size     = FRAMESIZE_VGA;      // 640x480
  cfg.jpeg_quality   = 12;
  cfg.fb_count       = 2;
  cfg.fb_location    = CAMERA_FB_IN_PSRAM;
  cfg.grab_mode      = CAMERA_GRAB_WHEN_EMPTY;

  esp_err_t err = esp_camera_init(&cfg);
  if (err != ESP_OK) {
    Serial.printf("❌ 摄像头初始化失败: 0x%x\n", err);
    return false;
  }

  sensor_t *s = esp_camera_sensor_get();
  if (s) {
    s->set_brightness(s, 0);
    s->set_contrast(s, 0);
    s->set_saturation(s, 0);
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
    s->set_exposure_ctrl(s, 1);
    s->set_aec2(s, 1);
    s->set_gain_ctrl(s, 1);
    s->set_bpc(s, 0);
    s->set_wpc(s, 0);
    s->set_raw_gma(s, 1);
    s->set_lenc(s, 1);
    s->set_hmirror(s, 0);
    s->set_vflip(s, 0);
    s->set_dcw(s, 0);
    s->set_colorbar(s, 0);
    s->set_special_effect(s, 0);
  }

  Serial.println("✅ 摄像头就绪 — OV2640 @ VGA");
  return true;
}

// ============================================================
// 初始化: SD 卡 (SD_MMC 1-bit 模式)
// ============================================================

bool initSDCard() {
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_D0);

  bool ok = SD_MMC.begin("/sdcard", true, false, 20000);
  if (!ok) {
    Serial.println("⚠️  SD 卡未检测到 — 照片无法保存");
    Serial.println("    (实时预览正常, 请插入 SD 卡后重启)");
    return false;
  }

  uint64_t total = SD_MMC.totalBytes();
  Serial.printf("✅ SD 卡就绪 — %.1f GB\n",
                total / (1024.0 * 1024.0 * 1024.0));

  if (!SD_MMC.exists(PHOTO_DIR)) {
    if (!SD_MMC.mkdir(PHOTO_DIR)) {
      Serial.println("⚠️  无法创建 /photos 目录");
      return false;
    }
    Serial.printf("📁 创建目录: %s\n", PHOTO_DIR);
  }

  return true;
}

// ============================================================
// 照片计数器 (存 SD 卡)
// ============================================================

uint32_t readCounter() {
  if (!sdOk) return 0;
  File f = SD_MMC.open(COUNTER_FILE, FILE_READ);
  if (!f) return 0;
  uint32_t v = f.readString().toInt();
  f.close();
  Serial.printf("📄 计数器: %u\n", v);
  return v;
}

void saveCounter(uint32_t count) {
  if (!sdOk) return;
  File f = SD_MMC.open(COUNTER_FILE, FILE_WRITE);
  if (f) { f.print(count); f.close(); }
}

void syncCounter() {
  if (!sdOk) return;
  File root = SD_MMC.open(PHOTO_DIR);
  if (!root || !root.isDirectory()) return;

  uint32_t maxNum = 0;
  File f = root.openNextFile();
  while (f) {
    String name = f.name();
    int idx = name.indexOf("IMG_");
    if (idx >= 0) {
      uint32_t num = name.substring(idx + 4, idx + 8).toInt();
      if (num > maxNum) maxNum = num;
    }
    f = root.openNextFile();
  }
  root.close();

  if (maxNum > photoCount) {
    photoCount = maxNum;
    saveCounter(photoCount);
    Serial.printf("📄 计数器同步: %u\n", photoCount);
  }
}

String getNextFilename() {
  photoCount++;
  saveCounter(photoCount);
  char buf[64];
  snprintf(buf, sizeof(buf), "%s/IMG_%04u.jpg", PHOTO_DIR, photoCount);
  return String(buf);
}

// ============================================================
// 初始化: WiFi AP
// ============================================================

void initWiFi() {
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
  if (!ok) {
    Serial.println("❌ WiFi AP 启动失败!");
    return;
  }

  IPAddress localIP(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(localIP, localIP, subnet);

  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.printf("  📶 SSID: %s\n", WIFI_SSID);
  Serial.printf("  🔑 密码: %s\n", WIFI_PASSWORD);
  Serial.printf("  🌐 http://%s\n", WiFi.softAPIP().toString().c_str());
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
}

// ============================================================
// 工具
// ============================================================

void sendJSON(int code, const String &json) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(code, "application/json", json);
}

// ============================================================
// Web 路由
// ============================================================

// --- 主页 ---
void handleRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send(200, "text/html; charset=utf-8", INDEX_HTML);
}

// --- MJPEG 实时预览 ---
void handleStream() {
  WiFiClient client = server.client();

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: multipart/x-mixed-replace; boundary=FRAME");
  client.println("Cache-Control: no-cache");
  client.println("Connection: close");
  client.println();

  while (client.connected()) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) { delay(5); continue; }

    client.print("\r\n--FRAME\r\nContent-Type: image/jpeg\r\nContent-Length: ");
    client.print(fb->len);
    client.print("\r\n\r\n");
    client.write(fb->buf, fb->len);

    esp_camera_fb_return(fb);
    server.handleClient();
    delay(50);
  }
}

// --- 拍照 ---
void handleCapture() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    sendJSON(500, "{\"success\":false,\"error\":\"Camera grab failed\"}");
    return;
  }

  uint32_t fbSize = fb->len;

  // === 有 SD 卡: 存文件 → 返回 JSON ===
  if (sdOk) {
    String filename = getNextFilename();
    bool saved = false;

    File file = SD_MMC.open(filename.c_str(), FILE_WRITE);
    if (file) {
      size_t written = file.write(fb->buf, fbSize);
      file.close();
      saved = (written == fbSize);
      if (saved) {
        Serial.printf("📸 %s (%u bytes)\n", filename.c_str(), fbSize);
      }
    }

    esp_camera_fb_return(fb);

    char json[256];
    if (saved) {
      snprintf(json, sizeof(json),
               "{\"success\":true,\"name\":\"%s\",\"size\":%u,\"count\":%u}",
               filename.c_str() + strlen(PHOTO_DIR) + 1, fbSize, photoCount);
    } else {
      snprintf(json, sizeof(json),
               "{\"success\":false,\"error\":\"SD write failed\"}");
    }
    sendJSON(saved ? 200 : 500, json);
    return;
  }

  // === 无 SD 卡: 直接返回 JPEG 下载 ===
  photoCount++;  // 仅用于文件名编号
  char downloadName[32];
  snprintf(downloadName, sizeof(downloadName), "IMG_%04u.jpg", photoCount);

  Serial.printf("📸 直传: %s (%u bytes)\n", downloadName, fbSize);

  // 直接写 HTTP 响应 (绕过 server.send 不支持 binary+size 的限制)
  WiFiClient client = server.client();
  String header;
  header  = "HTTP/1.1 200 OK\r\n";
  header += "Content-Type: image/jpeg\r\n";
  header += "Content-Disposition: attachment; filename=\"";
  header += downloadName;
  header += "\"\r\n";
  header += "Access-Control-Allow-Origin: *\r\n";
  header += "Content-Length: ";
  header += String(fbSize);
  header += "\r\n";
  header += "Connection: close\r\n";
  header += "\r\n";

  client.write((const uint8_t*)header.c_str(), header.length());
  client.write(fb->buf, fbSize);
  client.flush();

  esp_camera_fb_return(fb);
}

// --- 照片列表 ---
void handleList() {
  String json = "{\"photos\":[";
  int count = 0;

  if (sdOk) {
    File root = SD_MMC.open(PHOTO_DIR);
    if (root && root.isDirectory()) {
      File f = root.openNextFile();
      bool first = true;
      while (f) {
        if (!f.isDirectory() && String(f.name()).endsWith(".jpg")) {
          if (!first) json += ",";
          first = false;
          const char *fn = strrchr(f.name(), '/');
          fn = fn ? fn + 1 : f.name();
          char entry[128];
          snprintf(entry, sizeof(entry),
                   "{\"name\":\"%s\",\"size\":%u}", fn, (unsigned)f.size());
          json += entry;
          count++;
        }
        f = root.openNextFile();
      }
      root.close();
    }
  }

  json += "],\"count\":" + String(count);
  json += ",\"sd_ok\":" + String(sdOk ? "true" : "false");
  if (sdOk) {
    uint64_t free = SD_MMC.totalBytes() - SD_MMC.usedBytes();
    json += ",\"sd_free_mb\":" + String((unsigned)(free / (1024 * 1024)));
  }
  json += "}";
  sendJSON(200, json);
}

// --- 下载照片 ---
void handlePhoto() {
  if (!sdOk) {
    sendJSON(503, "{\"success\":false,\"error\":\"SD not available\"}");
    return;
  }
  String name = server.arg("name");
  if (name.isEmpty() || name.indexOf('/') >= 0 || name.indexOf('\\') >= 0) {
    sendJSON(400, "{\"success\":false,\"error\":\"Invalid name\"}");
    return;
  }
  String path = String(PHOTO_DIR) + "/" + name;
  if (!SD_MMC.exists(path)) {
    sendJSON(404, "{\"success\":false,\"error\":\"Not found\"}");
    return;
  }
  File file = SD_MMC.open(path, FILE_READ);
  if (!file) {
    sendJSON(500, "{\"success\":false,\"error\":\"Open failed\"}");
    return;
  }
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + name + "\"");
  server.streamFile(file, "image/jpeg");
  file.close();
  Serial.printf("📥 下载: %s\n", name.c_str());
}

// --- 删除照片 ---
void handleDelete() {
  if (!sdOk) {
    sendJSON(503, "{\"success\":false,\"error\":\"SD not available\"}");
    return;
  }
  String name = server.arg("name");
  if (name.isEmpty() || name.indexOf('/') >= 0 || name.indexOf('\\') >= 0) {
    sendJSON(400, "{\"success\":false,\"error\":\"Invalid name\"}");
    return;
  }
  String path = String(PHOTO_DIR) + "/" + name;
  if (!SD_MMC.exists(path)) {
    sendJSON(404, "{\"success\":false,\"error\":\"Not found\"}");
    return;
  }
  if (SD_MMC.remove(path)) {
    Serial.printf("🗑  删除: %s\n", name.c_str());
    sendJSON(200, "{\"success\":true}");
  } else {
    sendJSON(500, "{\"success\":false,\"error\":\"Delete failed\"}");
  }
}

// --- 系统状态 ---
void handleStatus() {
  char json[256];
  snprintf(json, sizeof(json),
           "{\"sd_ok\":%s,\"photos\":%u,\"resolution\":\"VGA\"}",
           sdOk ? "true" : "false", photoCount);
  sendJSON(200, json);
}

// ============================================================
// Setup & Loop
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("╔══════════════════════════════════════════╗");
  Serial.println("║  ESP32-S3-EYE  YOLO 拍照 Demo v2       ║");
  Serial.println("╚══════════════════════════════════════════╝");
  Serial.println();

  // --- 1. 摄像头 ---
  Serial.println("[1/4] 初始化摄像头...");
  if (!initCamera()) {
    Serial.println("💀 摄像头初始化失败, 5秒后重启");
    delay(5000);
    ESP.restart();
  }

  // --- 2. WiFi (先于 SD 卡, 确保 Web 服务尽快可用) ---
  Serial.println("[2/4] 启动 WiFi...");
  initWiFi();

  // --- 3. 注册路由 + 启动 Web Server ---
  Serial.println("[3/4] 启动 Web 服务器...");
  server.on("/",        HTTP_GET, handleRoot);
  server.on("/stream",  HTTP_GET, handleStream);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/list",    HTTP_GET, handleList);
  server.on("/photo",   HTTP_GET, handlePhoto);
  server.on("/delete",  HTTP_GET, handleDelete);
  server.on("/status",  HTTP_GET, handleStatus);
  server.begin();
  Serial.println("✅ Web 服务器已启动");

  // --- 4. SD 卡 (放在最后, 失败不影响预览和 WiFi) ---
  Serial.println("[4/4] 初始化 SD 卡...");
  Serial.flush();  // 确保上面日志发出去了
  delay(100);

  sdOk = initSDCard();
  if (sdOk) {
    photoCount = readCounter();
    syncCounter();
    Serial.println("✅ SD 卡就绪, 拍照功能正常");
  } else {
    Serial.println("⚠️  SD 卡不可用 — 预览正常, 拍照需插卡后重启");
  }

  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
  Serial.println("  系统就绪! 浏览器打开:");
  Serial.printf("  👉 http://%s\n", WiFi.softAPIP().toString().c_str());
  Serial.println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
}

void loop() {
  server.handleClient();
  delay(1);
}
