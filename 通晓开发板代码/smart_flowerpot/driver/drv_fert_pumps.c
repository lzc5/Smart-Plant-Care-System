/*
 * 施肥泵驱动 - 3路水泵 (B=氮/C=磷/D=钾), L9110 GPIO模式
 */
#include "drv_fert_pumps.h"
#include <stdio.h>
#include "ohos_init.h"
#include "los_task.h"
#include "lz_hardware/gpio.h"
#include "lz_hardware/pinctrl.h"

/* 每个泵两个引脚: IN1(方向) + IN2(速度) */
static const GpioID g_fert_pins[FERT_MAX][2] = {
    {GPIO0_PB0, GPIO0_PB6},   /* 水泵B: 氮 */
    {GPIO0_PA0, GPIO0_PA1},   /* 水泵C: PK */
    {GPIO0_PA2, GPIO0_PA3},   /* 水泵D: 备用 */
};

static bool g_fert_running[FERT_MAX] = {false, false, false};

void fert_pump_init(fert_pump_t id)
{
    if (id >= FERT_MAX) return;
    GpioID in1 = g_fert_pins[id][0];
    GpioID in2 = g_fert_pins[id][1];

    PinctrlSet(in1, MUX_GPIO, PULL_NONE, DRIVE_LEVEL0);
    PinctrlSet(in2, MUX_GPIO, PULL_NONE, DRIVE_LEVEL0);
    LzGpioInit(in1); LzGpioSetDir(in1, LZGPIO_DIR_OUT);
    LzGpioSetVal(in1, LZGPIO_LEVEL_LOW);
    LzGpioInit(in2); LzGpioSetDir(in2, LZGPIO_DIR_OUT);
    LzGpioSetVal(in2, LZGPIO_LEVEL_LOW);

    g_fert_running[id] = false;
    printf("[FertPump%d] init OK (IN1=%d IN2=%d)\n", id, in1, in2);
}

void fert_pump_on(fert_pump_t id)
{
    if (id >= FERT_MAX) return;
    GpioID in1 = g_fert_pins[id][0];
    GpioID in2 = g_fert_pins[id][1];
    LzGpioSetVal(in2, LZGPIO_LEVEL_LOW);   /* IN2低 */
    LzGpioSetVal(in1, LZGPIO_LEVEL_HIGH);  /* IN1高 → 正转 */
    g_fert_running[id] = true;
    printf("[FertPump%d] ON\n", id);
}

void fert_pump_off(fert_pump_t id)
{
    if (id >= FERT_MAX) return;
    GpioID in1 = g_fert_pins[id][0];
    GpioID in2 = g_fert_pins[id][1];
    LzGpioSetVal(in1, LZGPIO_LEVEL_LOW);
    LzGpioSetVal(in2, LZGPIO_LEVEL_LOW);
    g_fert_running[id] = false;
    printf("[FertPump%d] OFF\n", id);
}

bool fert_pump_is_running(fert_pump_t id)
{
    return (id < FERT_MAX) ? g_fert_running[id] : false;
}

void fert_pump_run_once(fert_pump_t id, unsigned int ms)
{
    fert_pump_on(id);
    LOS_Msleep(ms);
    fert_pump_off(id);
}

/* 定量施肥: ml=目标毫升, flow_rate=ml/s (需校准) */
void fert_pump_run_ml(fert_pump_t id, unsigned int ml, float flow_rate)
{
    if (flow_rate <= 0) flow_rate = 28.0f;  /* 默认同水泵A */
    unsigned int ms = (unsigned int)((float)ml / flow_rate * 1000.0f);
    printf("[FertPump%d] Dispensing %uml (%ums)\n", id, ml, ms);
    fert_pump_run_once(id, ms);
}
