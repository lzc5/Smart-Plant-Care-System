/**
 * @file drv_remote.h
 * @brief 智能花盆 WiFi + MQTT 远程监控模块
 *
 * 手机App: 安装 MQTT Dashboard 等 App, 连接公共 broker
 *   Broker: broker.emqx.io:1883
 *
 * 发布主题 (花盆→手机):
 *   flowerpot/sensor  - 传感器数据 JSON
 *   flowerpot/status  - 执行器状态 JSON
 *
 * 订阅主题 (手机→花盆):
 *   flowerpot/cmd     - 控制指令 JSON
 *
 * 指令格式:
 *   {"water":1}          浇水开(默认100ml)
 *   {"water":0}          浇水关
 *   {"water_ml":100}     定量浇水100ml
 *   {"water_ml":200}     定量浇水200ml
 *   {"light":1}          补光开
 *   {"light":0}          补光关
 *   {"fert_n_ml":50}     施氮液50ml
 *   {"fert_p_ml":30}     施磷液30ml
 *   {"fert_k_ml":20}     施钾液20ml
 *   {"mode":"auto"}      切换模式
 *   {"page":0}           切换LCD页面
 */
#ifndef __DRV_REMOTE_H__
#define __DRV_REMOTE_H__

#include "../app/smart_flowerpot.h"

/* WiFi 配置 - 修改为你的 WiFi */
#define WIFI_SSID     "liu"
#define WIFI_PASS     "a1213526063"

/* MQTT 服务器 */
#define MQTT_BROKER   "mfe71c9b.ala.dedicated.aliyun.emqxcloud.cn"
#define MQTT_PORT     1883
#define MQTT_CLIENT   "flowerpot_rk2206"
#define MQTT_USER     "lzc"
#define MQTT_PASS     "526063"
#define MQTT_TOPIC_SENSOR  "flowerpot/sensor"
#define MQTT_TOPIC_STATUS  "flowerpot/status"
#define MQTT_TOPIC_CMD     "flowerpot/cmd"
#define MQTT_TOPIC_EVENT   "flowerpot/event"

/* 云端命令 (-1=无指令, 1=开, 2=关, >0=定量ml) */
typedef struct {
    int water_cmd;      /* -1=无, 1=开, 2=关, >10=定量ml */
    int light_cmd;      /* -1=无, 1=开, 2=关 */
    int fert_cmd;       /* -1=无, 1=施氮一次 */
    int fert_p_cmd;     /* -1=无, >0=施磷ml */
    int fert_k_cmd;     /* -1=无, >0=施钾ml */
    int page_cmd;       /* -1=无, 0/1/2=切页 */
    int mode_cmd;       /* -1=无, 0=auto, 1=manual, 2=sleep */
} remote_cmd_t;

/* API */
int  remote_init(void);
int  remote_connect(void);
int  remote_publish_sensor(const flowerpot_sensor_data_t *s);
int  remote_publish_status(const flowerpot_actuator_state_t *a, int mode);
int  remote_get_cmd(remote_cmd_t *cmd);
int  remote_is_connected(void);
int  remote_is_wifi_ok(void);
char* remote_get_ip(void);
int  remote_publish_event(const char *action, int value);
void remote_disconnect(void);

#endif
