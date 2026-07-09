/*
 * 全闭环智能花盆 v2.0 - RK2206 LiteOS-M
 *
 * 线程: sensor_task / control_task / display_task / button_task
 * LCD: 环境/土壤/水肥 三页切换
 */

#include "smart_flowerpot.h"
#include "../driver/drv_soil_moisture.h"
#include "../driver/drv_tds.h"
#include "../driver/drv_water_level.h"
#include "../driver/drv_water_pump.h"
#include "../driver/drv_soil_motor.h"
#include "../driver/drv_plant_light.h"
#include "../driver/drv_temp_humi.h"
#include "../driver/drv_soil_7in1.h"
#include "../driver/drv_fert_pumps.h"
#include "../driver/gui_display.h"
#include "../driver/drv_remote.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ohos_init.h"
#include "los_task.h"
#include "los_queue.h"
#include "iot_errno.h"
#include "iot_adc.h"

/* ADC按键通道 (K3/K4/K5/K6) */
#define KEY_ADC_CHANNEL  7
#define KEY_RELEASE      0
/* 按键电压阈值 (V) */
#define V_K3_UP          0.2f    /* K3: ~10mV */
#define V_K6_RIGHT       0.7f    /* K6: ~0.55V */
#define V_K4_DOWN        1.2f    /* K4: ~1V */
#define V_K5_LEFT        1.8f    /* K5: ~1.65V */

/* 消息队列 */
#define MSG_QUEUE_LEN  4
#define MSG_ITEM_SIZE  sizeof(flowerpot_sensor_data_t)
static unsigned int g_sensor_queue = 0;

/* 全局状态 */
static flowerpot_mode_t          g_mode     = MODE_AUTO;
static flowerpot_actuator_state_t g_actuator = {0};
static unsigned int              g_sys_uptime = 0;
static unsigned int              g_sim_hour   = 8;
static int                       g_page       = PAGE_ENV;
static int                       g_ctrl_sel   = 0;

/* 前向声明 */
static void sensor_task(void *arg);
static void control_task(void *arg);
static void display_task(void *arg);
static void button_task(void *arg);
static void control_watering(const flowerpot_sensor_data_t *data);
static void control_fertilizing(const flowerpot_sensor_data_t *data);
static void control_lighting(const flowerpot_sensor_data_t *data);
static void control_soil_loosen(void);
static void check_alarms(const flowerpot_sensor_data_t *data);

/* 传感器读取 - 一次RS485查询获取所有数据 */
static void read_all_sensors(flowerpot_sensor_data_t *out)
{
    memset(out, 0, sizeof(*out));

    /* 7合1土壤传感器 RS485 (地址0x01, 一次读取8个寄存器) */
    soil_7in1_data_t soil;
    if (soil_7in1_read(&soil) == 0 && soil.valid) {
        out->soil_moisture = soil.soil_moisture;
        out->tds_ppm       = (float)soil.ec;
        out->soil_n        = (float)soil.nitrogen;
        out->soil_p        = (float)soil.phosphorus;
        out->soil_k        = (float)soil.potassium;
        out->soil_ph       = soil.ph;
        out->salinity      = (float)soil.salinity;
        out->air_temp      = soil.soil_temp;
    } else {
        out->soil_moisture = 65.0f;
        out->soil_n        = 100.0f;
        out->soil_p        = 40.0f;
        out->soil_k        = 150.0f;
        out->soil_ph       = 6.8f;
        out->tds_ppm       = 400.0f;
        out->air_temp      = 25.0f;
    }

    out->air_humi  = 50.0f;
    out->light_lux = 800.0f;

    /* 3路水位传感器 (PC4/PC5/PC6) */
    out->water_empty  = water_level_is_empty(TANK_WATER);
    out->water_level  = water_level_read_pct(TANK_WATER);
    out->fert_n_level = water_level_read_pct(TANK_N);
    out->fert_pk_level = water_level_read_pct(TANK_PK);
}

/* ========== ADC按键线程 (K3上/K4下/K5左/K6右) ========== */
static void button_task(void *arg)
{
    (void)arg;
    unsigned int ret;
    ret = IoTAdcInit(KEY_ADC_CHANNEL);
    if (ret != IOT_SUCCESS) {
        printf("[SFP] ADC key init fail:0x%x\n", ret);
        return;
    }
    printf("[SFP] ADC key task started (ch%d, K3/K4/K5/K6)\n", KEY_ADC_CHANNEL);

    int pressed = 0;
    while (1) {
        unsigned int data = 0;
        IoTAdcGetVal(KEY_ADC_CHANNEL, &data);
        float v = (float)data * 3.3f / 1024.0f;

        if (v > 3.2f) {
            pressed = 0;
        } else if (g_page == PAGE_CTRL) {
            /* 控制页模式: 上下选择, 左右开关 */
            if (v < V_K3_UP && !pressed) {
                pressed = 1;
                g_ctrl_sel = (g_ctrl_sel - 1 + 4) % 4;
                printf("[SFP] K3 UP -> sel %d\n", g_ctrl_sel);
            } else if (v > 0.4f && v < V_K6_RIGHT && !pressed) {
                pressed = 1;
                /* K6: 切换开关 */
                if (g_ctrl_sel == 0) {
                    if (g_actuator.pump_water) water_pump_off();
                    else water_pump_run_timed(60, 3600);  /* 60% PWM, 5秒≈100ml */
                    g_actuator.pump_water = !g_actuator.pump_water;
                } else if (g_ctrl_sel == 1) {
                    if (g_actuator.pump_n) fert_pump_off(FERT_N);
                    else fert_pump_run_once(FERT_N, 5000);
                    g_actuator.pump_n = !g_actuator.pump_n;
                } else if (g_ctrl_sel == 2) {
                    if (g_actuator.pump_pk) fert_pump_off(FERT_P);
                    else fert_pump_run_once(FERT_P, 5000);
                    g_actuator.pump_pk = !g_actuator.pump_pk;
                } else if (g_ctrl_sel == 3) {
                    if (g_actuator.light_on) plant_light_off();
                    else plant_light_set_brightness(80);
                    g_actuator.light_on = !g_actuator.light_on;
                }
                printf("[SFP] K6 TOGGLE sel %d\n", g_ctrl_sel);
            } else if (v > 0.8f && v < V_K4_DOWN && !pressed) {
                pressed = 1;
                g_ctrl_sel = (g_ctrl_sel + 1) % 4;
                printf("[SFP] K4 DOWN -> sel %d\n", g_ctrl_sel);
            } else if (v > 1.3f && v < V_K5_LEFT && !pressed) {
                pressed = 1;
                g_ctrl_sel = (g_ctrl_sel - 1 + 4) % 4;
                printf("[SFP] K5 LEFT -> sel %d\n", g_ctrl_sel);
            }
        } else {
            /* 正常页面切换 */
            if (v < V_K3_UP && !pressed) {
                pressed = 1;
                g_page = (g_page - 1 + PAGE_MAX) % PAGE_MAX;
            } else if (v > 0.4f && v < V_K6_RIGHT && !pressed) {
                pressed = 1;
                g_page = (g_page + 1) % PAGE_MAX;
            } else if (v > 0.8f && v < V_K4_DOWN && !pressed) {
                pressed = 1;
                g_page = (g_page + 1) % PAGE_MAX;
            } else if (v > 1.3f && v < V_K5_LEFT && !pressed) {
                pressed = 1;
                g_page = (g_page - 1 + PAGE_MAX) % PAGE_MAX;
            }
        }
        LOS_Msleep(50);
    }
}

/* ========== 传感器采集线程 ========== */
static void sensor_task(void *arg)
{
    (void)arg;
    printf("[SFP] Sensor task started\n");
    water_level_init();
    soil_7in1_init();       /* RS485→UART2, 不干扰UART1(debug) */
    temp_humi_init();       /* RS485→UART2, 复用soil_7in1的UART初始化 */

    flowerpot_sensor_data_t data;
    read_all_sensors(&data);
    LOS_QueueWrite(g_sensor_queue, &data, MSG_ITEM_SIZE, LOS_WAIT_FOREVER);

    while (1) {
        read_all_sensors(&data);
        LOS_QueueWrite(g_sensor_queue, &data, MSG_ITEM_SIZE, LOS_WAIT_FOREVER);
        LOS_Msleep(SENSOR_READ_INTERVAL);
    }
}

/* ========== 控制决策线程 ========== */
static void control_task(void *arg)
{
    (void)arg;
    printf("[SFP] Control task started\n");
    water_pump_init();
    fert_pump_init(FERT_N);
    fert_pump_init(FERT_P);  /* PK合用, FERT_P通道 */
    plant_light_init();

    flowerpot_sensor_data_t data;
    while (1) {
        if (LOS_QueueRead(g_sensor_queue, &data,
                          MSG_ITEM_SIZE, CONTROL_CHECK_INTERVAL) == LOS_OK) {
            if (g_mode == MODE_AUTO) {
                /* 手动+MQTT控制, 自动决策已禁用 */
                control_lighting(&data);
                check_alarms(&data);
            }
        }
        g_sys_uptime += CONTROL_CHECK_INTERVAL / 1000;
        g_sim_hour = (g_sim_hour + CONTROL_CHECK_INTERVAL / 1000 / 3600) % 24;
    }
}

/* 浇水 */
static void control_watering(const flowerpot_sensor_data_t *data)
{
    if (data->water_empty) {
        if (g_actuator.pump_water) { water_pump_off(); g_actuator.pump_water = false; }
        return;
    }
    if (data->soil_moisture < SOIL_DRY_THRESHOLD && !g_actuator.pump_water) {
        printf("[SFP] Watering...\n");
        water_pump_on(80);
        g_actuator.pump_water = true;
    } else if (data->soil_moisture >= SOIL_WET_ENOUGH && g_actuator.pump_water) {
        water_pump_off();
        g_actuator.pump_water = false;
        printf("[SFP] Water stop.\n");
    }
}

/* 补肥 */
static void control_fertilizing(const flowerpot_sensor_data_t *data)
{
    if (data->water_empty) return;
    if (data->tds_ppm < TDS_LOW_THRESHOLD && !g_actuator.pump_n) {
        printf("[SFP] Fertilizing...\n");
        g_actuator.pump_n = true;
        fert_pump_run_once(FERT_N, 5000);
        g_actuator.pump_n = false;
    }
}

/* 补光 */
static void control_lighting(const flowerpot_sensor_data_t *data)
{
    bool day = (g_sim_hour >= LIGHT_DAY_MIN_HOUR && g_sim_hour < LIGHT_DAY_MAX_HOUR);
    if (data->light_lux < LIGHT_LOW_THRESHOLD && day && !g_actuator.light_on) {
        unsigned int b = (unsigned int)((1.0f - data->light_lux/LIGHT_LOW_THRESHOLD)*100);
        if (b > 100) b = 100;
        plant_light_set_brightness(b);
        g_actuator.light_on = true;
    } else if ((data->light_lux >= LIGHT_LOW_THRESHOLD || !day) && g_actuator.light_on) {
        plant_light_off();
        g_actuator.light_on = false;
    }
}

/* 松土 */
static void control_soil_loosen(void)
{
    static unsigned int last = 0;
    if (g_sys_uptime - last < SOIL_LOOSEN_INTERVAL) return;
    if (g_actuator.pump_n || soil_motor_is_running()) return;
    g_actuator.motor_loosening = true;
    soil_motor_loosen_once(3000);
    g_actuator.motor_loosening = false;
    last = g_sys_uptime;
}

/* 告警 */
static void check_alarms(const flowerpot_sensor_data_t *data)
{
    if (data->water_empty) printf("[SFP] ALARM: Water empty!\n");
    if (data->air_temp > TEMP_HIGH_THRESHOLD) printf("[SFP] ALARM: High temp!\n");
    if (data->air_temp < TEMP_LOW_THRESHOLD)  printf("[SFP] ALARM: Low temp!\n");
    if (data->tds_ppm > TDS_EXCESS_THRESHOLD) printf("[SFP] ALARM: Nutrient excess!\n");
}

/* ========== LCD 显示线程 ========== */
static void display_task(void *arg)
{
    (void)arg;
    printf("[SFP] Display task started\n");
    gui_display_init();

    flowerpot_sensor_data_t data;
    int last_page = -1;

    /* 先取一次初始数据 */
    if (LOS_QueueRead(g_sensor_queue, &data, MSG_ITEM_SIZE, LOS_WAIT_FOREVER) == LOS_OK) {
        gui_display_show_page(g_page, &data, &g_actuator,
                              remote_is_wifi_ok(), remote_get_ip(), g_ctrl_sel);
        last_page = g_page;
    }

    while (1) {
        if (LOS_QueueRead(g_sensor_queue, &data, MSG_ITEM_SIZE,
            (g_page == PAGE_CTRL) ? 150 : 200) == LOS_OK) {
            gui_display_show_page(g_page, &data, &g_actuator,
                                  remote_is_wifi_ok(), remote_get_ip(), g_ctrl_sel);
            last_page = g_page;
        } else if (g_page != last_page || g_page == PAGE_CTRL) {
            /* 页面切换或控制页时立即重绘 */
            gui_display_show_page(g_page, &data, &g_actuator,
                                  remote_is_wifi_ok(), remote_get_ip(), g_ctrl_sel);
            last_page = g_page;
        }
        LOS_Msleep((g_page == PAGE_CTRL) ? 30 : 50);
    }
}

/* ========== 远程监控线程 (WiFi + MQTT) ========== */
static void remote_task(void *arg)
{
    (void)arg;
    printf("[SFP] Remote task started\n");
    remote_init();

    int retry = 0;
    while (remote_connect() != 0 && retry < 3) {
        printf("[SFP] Remote retry %d/3...\n", ++retry);
        LOS_Msleep(3000);
    }
    if (!remote_is_connected()) {
        printf("[SFP] Remote offline, running standalone\n");
        return;
    }

    remote_cmd_t cmd;

    while (1) {
        float sum_temp=0, sum_humi=0, sum_light=0, sum_soil=0, sum_tds=0;
        float sum_salt=0, sum_n=0, sum_p=0, sum_k=0, sum_ph=0;
        float sum_water=0, sum_fert_n=0, sum_fert_pk=0;
        int sum_empty=0, n=0;

        for (int i = 0; i < 12 && remote_is_connected(); i++) {
            flowerpot_sensor_data_t d;
            read_all_sensors(&d);
            sum_temp+=d.air_temp; sum_humi+=d.air_humi; sum_light+=d.light_lux;
            sum_soil+=d.soil_moisture; sum_tds+=d.tds_ppm; sum_salt+=d.salinity;
            sum_n+=d.soil_n; sum_p+=d.soil_p; sum_k+=d.soil_k; sum_ph+=d.soil_ph;
            sum_water+=d.water_level; sum_fert_n+=d.fert_n_level; sum_fert_pk+=d.fert_pk_level;
            if(d.water_empty) sum_empty++;
            n++;

            for (int j = 0; j < 2 && remote_is_connected(); j++) {
                LOS_Msleep(5000);
                remote_get_cmd(&cmd);
                if (cmd.water_cmd == 1 || cmd.water_cmd > 10) {
                    unsigned int ml = (cmd.water_cmd>10) ? (unsigned)cmd.water_cmd : 100;
                    water_pump_run_timed(60, (unsigned)(ml/28.0f*1000));
                    remote_publish_event("water_done", ml);
                } else if (cmd.water_cmd == 2) { water_pump_off(); g_actuator.pump_water=false; }
                if (cmd.light_cmd==1){plant_light_set_brightness(80);g_actuator.light_on=true;}
                else if(cmd.light_cmd==2){plant_light_off();g_actuator.light_on=false;}
                if (cmd.fert_cmd>10){fert_pump_run_ml(FERT_N,(unsigned)cmd.fert_cmd,28);remote_publish_event("fert_n_done",cmd.fert_cmd);}
                else if(cmd.fert_cmd==1){fert_pump_run_once(FERT_N,5000);remote_publish_event("fert_n_done",0);}
                if (cmd.fert_p_cmd>0){fert_pump_run_ml(FERT_P,(unsigned)cmd.fert_p_cmd,28);remote_publish_event("fert_p_done",cmd.fert_p_cmd);}
                if(cmd.page_cmd>=0&&cmd.page_cmd<PAGE_MAX) g_page=cmd.page_cmd;
                if(cmd.mode_cmd>=0) g_mode=(flowerpot_mode_t)cmd.mode_cmd;
            }
        }

        if (n > 0 && remote_is_connected()) {
            flowerpot_sensor_data_t avg;
            memset(&avg, 0, sizeof(avg));
            avg.air_temp=sum_temp/n; avg.air_humi=sum_humi/n; avg.light_lux=sum_light/n;
            avg.soil_moisture=sum_soil/n; avg.tds_ppm=sum_tds/n; avg.salinity=sum_salt/n;
            avg.soil_n=sum_n/n; avg.soil_p=sum_p/n; avg.soil_k=sum_k/n; avg.soil_ph=sum_ph/n;
            avg.water_empty=(sum_empty>n/2); avg.water_level=sum_water/n;
            avg.fert_n_level=sum_fert_n/n; avg.fert_pk_level=sum_fert_pk/n;
            printf("[SFP] MQTT pub (avg %d samples): T=%.1f H=%.1f S=%.1f PH=%.1f\n",
                   n, avg.air_temp, avg.air_humi, avg.soil_moisture, avg.soil_ph);
            remote_publish_sensor(&avg);
            remote_publish_status(&g_actuator, g_mode);
        }
    }
}

/* ========== 入口 ========== */
void smart_flowerpot_example(void)
{
    unsigned int ret, tid;
    TSK_INIT_PARAM_S task = {0};

    printf("\n=== Smart FlowerPot v2.0 ===\n\n");

    ret = LOS_QueueCreate("sfp_q", MSG_QUEUE_LEN, &g_sensor_queue, 0, MSG_ITEM_SIZE);
    if (ret != LOS_OK) { printf("Queue fail\n"); return; }

    task.uwStackSize = 4096;
    task.usTaskPrio  = 24;
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)sensor_task;
    task.pcName = "sfp_sens";  LOS_TaskCreate(&tid, &task);

    task.usTaskPrio  = 23;
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)control_task;
    task.pcName = "sfp_ctrl";  LOS_TaskCreate(&tid, &task);

    task.usTaskPrio  = 25;
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)display_task;
    task.pcName = "sfp_disp";  LOS_TaskCreate(&tid, &task);

    task.usTaskPrio  = 26;
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)button_task;
    task.pcName = "sfp_btn";   LOS_TaskCreate(&tid, &task);

    task.usTaskPrio  = 22;
    task.uwStackSize = 16384; /* WiFi+MQTT need large stack */
    task.pfnTaskEntry = (TSK_ENTRY_FUNC)remote_task;
    task.pcName = "sfp_net";   LOS_TaskCreate(&tid, &task);

    printf("[SFP] All tasks running. K3-K6=pages, MQTT=remote\n");
}

APP_FEATURE_INIT(smart_flowerpot_example);
