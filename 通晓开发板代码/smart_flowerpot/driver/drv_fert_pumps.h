/**
 * @file drv_fert_pumps.h
 * @brief 施肥泵驱动 - 水泵B(氮)/C(磷)/D(钾), L9110 GPIO模式
 *
 * 接线:
 *   水泵B(氮): PB0(IN1_dir)  PB6(IN2_speed)
 *   水泵C(磷): PA0(IN1_dir)  PA1(IN2_speed)
 *   水泵D(钾): PA2(IN1_dir)  PA3(IN2_speed)
 */
#ifndef __DRV_FERT_PUMPS_H__
#define __DRV_FERT_PUMPS_H__

#include <stdbool.h>

typedef enum { FERT_N=0, FERT_P=1, FERT_K=2, FERT_MAX=3 } fert_pump_t;

void fert_pump_init(fert_pump_t id);
void fert_pump_on(fert_pump_t id);
void fert_pump_off(fert_pump_t id);
bool fert_pump_is_running(fert_pump_t id);
void fert_pump_run_once(fert_pump_t id, unsigned int ms);
void fert_pump_run_ml(fert_pump_t id, unsigned int ml, float flow_rate);  /* 定量ml */

#endif
