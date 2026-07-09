/**
 * @file drv_soil_motor.h
 * @brief 松土/施肥电机驱动 (L9110S 电机驱动芯片, B通道)
 *
 * L9110S B通道可复用为:
 *   1. 松土电机 (微型振动电机/减速电机)
 *   2. 液体肥料泵 (与A通道水泵独立控制)
 *
 * L9110S B通道控制逻辑:
 *   IB1(IN3)  IB2(IN4)  状态
 *     0         0       停止
 *     1         0       正转
 *     0         1       反转
 *     PWM       0       正转调速
 *
 * 硬件连接:
 *   IB1 -> GPIO (方向/开关控制)
 *   IB2 -> PWM  (速度控制, 可选)
 */

#ifndef __DRV_SOIL_MOTOR_H__
#define __DRV_SOIL_MOTOR_H__

#include <stdbool.h>

/* 电机用途选择 */
typedef enum {
    MOTOR_USE_SOIL_LOOSEN = 0,   /* 松土电机 */
    MOTOR_USE_FERT_PUMP   = 1,   /* 液肥泵 */
} motor_use_type_t;

/**
 * @brief 初始化L9110S B通道
 * @param use_type 电机用途 (松土/施肥)
 */
void soil_motor_init(motor_use_type_t use_type);

/**
 * @brief 启动电机
 * @param speed 速度百分比 0-100
 */
void soil_motor_on(unsigned int speed);

/**
 * @brief 停止电机
 */
void soil_motor_off(void);

/**
 * @brief 查询电机运行状态
 * @return true=运行中, false=停止
 */
bool soil_motor_is_running(void);

/**
 * @brief 执行一次松土操作 (自动启停)
 * @param duration_ms 运行时长(毫秒)
 */
void soil_motor_loosen_once(unsigned int duration_ms);

/**
 * @brief 执行一次施肥操作 (自动启停)
 * @param duration_ms 运行时长(毫秒)
 */
void soil_motor_fert_once(unsigned int duration_ms);

#endif /* __DRV_SOIL_MOTOR_H__ */
