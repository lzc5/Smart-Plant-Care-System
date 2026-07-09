/*
 * 施肥/松土电机驱动 - L9110S B通道, LzGpio API
 * 接线: PB0→IB1(IN3), PB6→IB2(IN4)
 * 控制: IB1=高+IB2=低=正转 / IB1=低+IB2=低=停止
 */
#include "drv_soil_motor.h"
#include <stdio.h>
#include "ohos_init.h"
#include "los_task.h"
#include "lz_hardware/gpio.h"
#include "lz_hardware/pinctrl.h"
#include "lz_hardware/errno.h"

#define MOTOR_IB1_GPIO      GPIO0_PB0
#define MOTOR_IB2_GPIO      GPIO0_PB6
#define SOIL_LOOSEN_MS      3000
#define FERT_PUMP_MS        5000

static bool g_motor_running = false;
static motor_use_type_t g_motor_type = MOTOR_USE_SOIL_LOOSEN;

void soil_motor_init(motor_use_type_t use_type)
{
    g_motor_type = use_type;

    PinctrlSet(MOTOR_IB1_GPIO, MUX_GPIO, PULL_NONE, DRIVE_LEVEL0);
    PinctrlSet(MOTOR_IB2_GPIO, MUX_GPIO, PULL_NONE, DRIVE_LEVEL0);

    LzGpioInit(MOTOR_IB1_GPIO);
    LzGpioSetDir(MOTOR_IB1_GPIO, LZGPIO_DIR_OUT);
    LzGpioSetVal(MOTOR_IB1_GPIO, LZGPIO_LEVEL_LOW);

    LzGpioInit(MOTOR_IB2_GPIO);
    LzGpioSetDir(MOTOR_IB2_GPIO, LZGPIO_DIR_OUT);
    LzGpioSetVal(MOTOR_IB2_GPIO, LZGPIO_LEVEL_LOW);

    g_motor_running = false;
    printf("[SoilMotor] LzGpio init OK (PB0=IN3_dir PB6=IN4_speed)\n");
}

void soil_motor_on(unsigned int speed)
{
    (void)speed;
    LzGpioSetVal(MOTOR_IB2_GPIO, LZGPIO_LEVEL_LOW);   /* IN4低 */
    LzGpioSetVal(MOTOR_IB1_GPIO, LZGPIO_LEVEL_HIGH);  /* IN3高 */
    g_motor_running = true;
    printf("[SoilMotor] ON (PB0=H PB6=L)\n");
}

void soil_motor_off(void)
{
    LzGpioSetVal(MOTOR_IB1_GPIO, LZGPIO_LEVEL_LOW);
    LzGpioSetVal(MOTOR_IB2_GPIO, LZGPIO_LEVEL_LOW);
    g_motor_running = false;
    printf("[SoilMotor] OFF\n");
}

bool soil_motor_is_running(void) { return g_motor_running; }

void soil_motor_loosen_once(unsigned int ms)
{
    if (ms == 0) ms = SOIL_LOOSEN_MS;
    soil_motor_on(70);
    LOS_Msleep(ms);
    soil_motor_off();
}

void soil_motor_fert_once(unsigned int ms)
{
    if (ms == 0) ms = FERT_PUMP_MS;
    soil_motor_on(60);
    LOS_Msleep(ms);
    soil_motor_off();
}
