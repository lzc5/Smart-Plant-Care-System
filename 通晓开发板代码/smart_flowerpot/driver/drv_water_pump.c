/*
 * 水泵A驱动 - L9110S, LzPwm调速 + 定时定量
 * 接线: PB4→IN1, PB5→IN2(PWM)
 * 控制: IN1=高+IN2=PWM→正转抽水 / IN1=低→停止
 */
#include "drv_water_pump.h"
#include <stdio.h>
#include "ohos_init.h"
#include "los_task.h"
#include "lz_hardware/gpio.h"
#include "lz_hardware/pinctrl.h"
#include "lz_hardware/pwm.h"

#define PUMP_IA1_GPIO       GPIO0_PB4
#define PUMP_IA2_PWM_CHN    LZ_HARDWARE_PWM_CHN1  /* PB5对应PWM通道1 */
#define PWM_FREQ            1000                   /* 1kHz */
#define DEFAULT_DUTY        60                     /* 默认60%占空比 */
#define DEFAULT_DURATION    5                      /* 默认5秒 */

static bool g_pump_running = false;
static unsigned int g_duration_sec = DEFAULT_DURATION;
static unsigned int g_duty = DEFAULT_DUTY;

void water_pump_init(void)
{
    /* IN1方向引脚 */
    PinctrlSet(PUMP_IA1_GPIO, MUX_GPIO, PULL_NONE, DRIVE_LEVEL0);
    LzGpioInit(PUMP_IA1_GPIO);
    LzGpioSetDir(PUMP_IA1_GPIO, LZGPIO_DIR_OUT);
    LzGpioSetVal(PUMP_IA1_GPIO, LZGPIO_LEVEL_LOW);

    /* IN2 PWM */
    PinctrlSet(GPIO0_PB5, MUX_FUNC1, PULL_NONE, DRIVE_LEVEL0);  /* PB5 PWM功能 */
    LzPwmInit(PUMP_IA2_PWM_CHN);

    g_pump_running = false;
    printf("[Pump] Init OK (PB4=DIR, PB5=PWM_CH1, duty=%u%%, freq=%uHz)\n",
           g_duty, PWM_FREQ);
}

void water_pump_on(unsigned int duty)
{
    if (duty > 100) duty = 100;
    if (duty == 0) duty = g_duty;
    g_duty = duty;

    LzGpioSetVal(PUMP_IA1_GPIO, LZGPIO_LEVEL_HIGH);   /* IN1高=正转 */
    LzPwmStart(PUMP_IA2_PWM_CHN, duty, PWM_FREQ);      /* PWM调速 */
    g_pump_running = true;
    printf("[Pump] ON (duty=%u%%)\n", duty);
}

void water_pump_off(void)
{
    LzPwmStop(PUMP_IA2_PWM_CHN);                       /* 停止PWM */
    LzGpioSetVal(PUMP_IA1_GPIO, LZGPIO_LEVEL_LOW);     /* IN1低 */
    g_pump_running = false;
    printf("[Pump] OFF\n");
}

/* 定时定量抽水: duty=PWM%, ms=毫秒 */
void water_pump_run_timed(unsigned int duty, unsigned int ms)
{
    if (ms == 0) ms = DEFAULT_DURATION * 1000;
    printf("[Pump] Timed run: duty=%u%%, %ums\n", duty, ms);
    water_pump_on(duty);
    LOS_Msleep(ms);
    water_pump_off();
    printf("[Pump] Timed run done\n");
}

bool water_pump_is_running(void) { return g_pump_running; }
void water_pump_set_duration(unsigned int s) { g_duration_sec = s; }
unsigned int water_pump_get_duration(void) { return g_duration_sec; }
void water_pump_set_duty(unsigned int d) { if (d <= 100) g_duty = d; }
unsigned int water_pump_get_duty(void) { return g_duty; }
