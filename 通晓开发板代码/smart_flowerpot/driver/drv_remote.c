/*
 * 智能花盆 WiFi + MQTT 远程监控模块
 *
 * 手机端: 安装 MQTT Dashboard, 连接 broker.emqx.io:1883
 *   订阅 flowerpot/sensor 查看数据
 *   订阅 flowerpot/status 查看状态
 *   发布 flowerpot/cmd 发送控制指令
 */

#include "drv_remote.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <poll.h>
#include "MQTTClient.h"
#include "ohos_init.h"
#include "los_task.h"
#include "lwip/ip_addr.h"
#include "config_network.h"

/* ========== WiFi ========== */
static int   g_wifi_ok = 0;
static char  g_ip[16] = {0};

static int wifi_get_info(WifiLinkedInfo *info)
{
    int retry = 15;
    memset(info, 0, sizeof(WifiLinkedInfo));
    while (retry--) {
        if (GetLinkedInfo(info) == WIFI_SUCCESS &&
            info->connState == WIFI_CONNECTED && info->ipAddress != 0) {
            snprintf(g_ip, sizeof(g_ip), "%s", inet_ntoa(*(struct in_addr *)&info->ipAddress));
            return 0;
        }
        LOS_Msleep(1000);
    }
    return -1;
}

static int wifi_do_connect(const char *ssid, const char *pass)
{
    WifiLinkedInfo info;
    uint8_t mac[6] = {0x00, 0xdc, 0xb6, 0x90, 0x00, 0x02};

    printf("[WiFi] Connecting to %s...\n", ssid);
    FlashInit();
    set_wifi_config_mac(printf, mac);
    set_wifi_config_route_ssid(printf, (uint8_t *)ssid);
    set_wifi_config_route_passwd(printf, (uint8_t *)pass);
    SetWifiModeOff();
    SetWifiModeOn();

    if (wifi_get_info(&info) == 0) {
        g_wifi_ok = 1;
        printf("[WiFi] OK! IP=%s\n", g_ip);
        return 0;
    }
    g_wifi_ok = 0;
    printf("[WiFi] FAIL!\n");
    return -1;
}

/* ========== MQTT ========== */
static Network    g_net;
static MQTTClient g_cli;
static int        g_mqtt_ok = 0;
static volatile remote_cmd_t g_cmd;
static unsigned char g_sendBuf[512];
static unsigned char g_readBuf[512];

static void mqtt_msg_cb(MessageData *md)
{
    if (!md || !md->message || !md->message->payload) return;
    char buf[128];
    int n = md->message->payloadlen;
    if (n > (int)sizeof(buf)-1) n = sizeof(buf)-1;
    memcpy(buf, md->message->payload, n);
    buf[n] = '\0';
    printf("[MQTT] Rx: %s\n", buf);

    /* 解析指令 */
    /* 定量浇水 */
    if (strstr(buf, "\"water_ml\":")) {
        char *p = strstr(buf, "\"water_ml\":");
        int ml = atoi(p + 11);
        if (ml > 0) g_cmd.water_cmd = ml;  /* ml值>10表示定量 */
    } else if (strstr(buf, "\"water\":1")) { g_cmd.water_cmd = 1; }
    else if (strstr(buf, "\"water\":0"))   { g_cmd.water_cmd = 2; }
    /* 定量施肥 */
    if (strstr(buf, "\"fert_n_ml\":")) {
        char *p = strstr(buf, "\"fert_n_ml\":");
        int ml = atoi(p + 12);
        if (ml > 0) g_cmd.fert_cmd = ml;
    } else if (strstr(buf, "\"fert\":1"))  { g_cmd.fert_cmd = 1; }
    if (strstr(buf, "\"fert_p_ml\":")) {
        char *p = strstr(buf, "\"fert_p_ml\":");
        int ml = atoi(p + 12);
        if (ml > 0) g_cmd.fert_p_cmd = ml;
    }
    if (strstr(buf, "\"fert_k_ml\":")) {
        char *p = strstr(buf, "\"fert_k_ml\":");
        int ml = atoi(p + 12);
        if (ml > 0) g_cmd.fert_k_cmd = ml;
    }
    /* 灯光 */
    if (strstr(buf, "\"light\":1"))      { g_cmd.light_cmd = 1; }
    else if (strstr(buf, "\"light\":0")) { g_cmd.light_cmd = 2; }
    /* 页面/模式 */
    if (strstr(buf, "\"page\":0"))       { g_cmd.page_cmd  = 0; }
    else if (strstr(buf, "\"page\":1"))  { g_cmd.page_cmd  = 1; }
    else if (strstr(buf, "\"page\":2"))  { g_cmd.page_cmd  = 2; }
    if (strstr(buf, "\"mode\":\"auto\""))  { g_cmd.mode_cmd = MODE_AUTO; }
    else if (strstr(buf, "\"mode\":\"manual\"")) { g_cmd.mode_cmd = MODE_MANUAL; }
    else if (strstr(buf, "\"mode\":\"sleep\""))  { g_cmd.mode_cmd = MODE_SLEEP; }
}

int remote_init(void)
{
    memset((void*)&g_cmd, 0, sizeof(g_cmd));
    g_cmd.water_cmd  = -1;
    g_cmd.light_cmd  = -1;
    g_cmd.fert_cmd   = -1;
    g_cmd.fert_p_cmd = -1;
    g_cmd.fert_k_cmd = -1;
    g_cmd.page_cmd   = -1;
    g_cmd.mode_cmd   = -1;
    return 0;
}

int remote_connect(void)
{
    /* WiFi */
    if (wifi_do_connect(WIFI_SSID, WIFI_PASS) != 0) {
        printf("[Remote] WiFi failed, retry in AP mode\n");
        /* fallback: start AP so user can configure */
        return -1;
    }

    /* MQTT */
    int rc;
    NetworkInit(&g_net);
    rc = NetworkConnect(&g_net, MQTT_BROKER, MQTT_PORT);
    if (rc != 0) { printf("[MQTT] Net fail:%d\n", rc); return -1; }

    MQTTClientInit(&g_cli, &g_net, 3000, g_sendBuf, 512, g_readBuf, 512);
    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.clientID.cstring = MQTT_CLIENT;
    data.username.cstring = MQTT_USER;
    data.password.cstring = MQTT_PASS;
    data.keepAliveInterval = 60;
    data.cleansession = 1;

    rc = MQTTConnect(&g_cli, &data);
    if (rc != 0) { printf("[MQTT] Conn fail:%d\n", rc); return -1; }

    /* 订阅控制指令 */
    rc = MQTTSubscribe(&g_cli, MQTT_TOPIC_CMD, 1, mqtt_msg_cb);
    if (rc != 0) { printf("[MQTT] Sub fail:%d\n", rc); return -1; }

    g_mqtt_ok = 1;
    printf("[Remote] Online! %s:%d\n", MQTT_BROKER, MQTT_PORT);
    printf("[Remote] Phone: subscribe %s to see data\n", MQTT_TOPIC_SENSOR);
    return 0;
}

int remote_publish_sensor(const flowerpot_sensor_data_t *s)
{
    if (!g_mqtt_ok) return -1;
    MQTTMessage msg;
    char payload[320];
    snprintf(payload, sizeof(payload),
        "{\"temp\":%.1f,\"humi\":%.1f,\"light\":%.0f,"
        "\"soil\":%.1f,\"tds\":%.0f,\"salt\":%.0f,\"n\":%.0f,\"p\":%.0f,\"k\":%.0f,\"ph\":%.1f,"
        "\"water_level\":%.0f,\"water_empty\":%d,"
        "\"fert_n\":%.0f,\"fert_pk\":%.0f}",
        s->air_temp, s->air_humi, s->light_lux,
        s->soil_moisture, s->tds_ppm, s->salinity, s->soil_n, s->soil_p, s->soil_k, s->soil_ph,
        s->water_level, s->water_empty ? 1 : 0,
        s->fert_n_level, s->fert_pk_level);
    msg.qos = 1;
    msg.retained = 0;
    msg.payload = payload;
    msg.payloadlen = strlen(payload);
    MQTTPublish(&g_cli, MQTT_TOPIC_SENSOR, &msg);
    return 0;
}

int remote_publish_status(const flowerpot_actuator_state_t *a, int mode)
{
    if (!g_mqtt_ok) return -1;
    MQTTMessage msg;
    char payload[160];
    const char *ms = (mode == MODE_AUTO ? "auto" : (mode == MODE_MANUAL ? "manual" : "sleep"));
    snprintf(payload, sizeof(payload),
        "{\"water\":%d,\"light\":%d,\"fert\":%d,\"motor\":%d,\"mode\":\"%s\"}",
        a->pump_water ? 1 : 0, a->light_on ? 1 : 0,
        a->pump_n ? 1 : 0, a->motor_loosening ? 1 : 0, ms);
    msg.qos = 1;
    msg.retained = 0;
    msg.payload = payload;
    msg.payloadlen = strlen(payload);
    MQTTPublish(&g_cli, MQTT_TOPIC_STATUS, &msg);
    return 0;
}

int remote_get_cmd(remote_cmd_t *cmd)
{
    memcpy(cmd, (void*)&g_cmd, sizeof(remote_cmd_t));
    /* 清除已读取的命令 */
    memset((void*)&g_cmd, 0, sizeof(g_cmd));
    g_cmd.water_cmd  = -1;
    g_cmd.light_cmd  = -1;
    g_cmd.fert_cmd   = -1;
    g_cmd.fert_p_cmd = -1;
    g_cmd.fert_k_cmd = -1;
    g_cmd.page_cmd   = -1;
    g_cmd.mode_cmd   = -1;
    return 0;
}

int remote_publish_event(const char *action, int value)
{
    if (!g_mqtt_ok) return -1;
    MQTTMessage msg;
    char payload[80];
    snprintf(payload, sizeof(payload), "{\"event\":\"%s\",\"ml\":%d}", action, value);
    msg.qos = 1;
    msg.retained = 0;
    msg.payload = payload;
    msg.payloadlen = strlen(payload);
    MQTTPublish(&g_cli, MQTT_TOPIC_EVENT, &msg);
    printf("[MQTT] Event: %s\n", payload);
    return 0;
}

int remote_is_connected(void) { return g_mqtt_ok; }
int  remote_is_wifi_ok(void)   { return g_wifi_ok; }
char* remote_get_ip(void)      { return g_ip; }
void remote_disconnect(void)
{
    if (g_mqtt_ok) { MQTTDisconnect(&g_cli); NetworkDisconnect(&g_net); g_mqtt_ok = 0; }
}
