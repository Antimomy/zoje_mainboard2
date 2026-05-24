/*************************************************************************
*	@file     tc_pid.h
*	@brief    PID控制器头文件
*	@details  提供PID控制算法,用于电机精确控制
*	@author   移植自ESP32平台
*	@date     2025/11/04
**************************************************************************
*/

#ifndef TC_PID_H
#define TC_PID_H

#include "bsp.h"

/* PID参数定义 */
#define PID_INTEGRAL_LIMIT 1000.0f  /* 积分项最大累积值，防止积分饱和 */

/* PID控制器结构体 */
typedef struct {
    float kp;   /* 比例系数 */
    float ki;   /* 积分系数 */
    float kd;   /* 微分系数 */

    float target;       /* 目标值 */
    float actual;       /* 实际值 */
    float error;        /* 误差 */
    float last_error;   /* 上次误差 */
    float error_sum;    /* 误差累积 */

    float output;       /* 输出值 */
    float output_max;   /* 输出最大值 */
    float output_min;   /* 输出最小值 */

    uint8_t initialized;   /* 初始化标志 */
} pid_controller_t;

/* 函数声明 */
void pid_init(pid_controller_t *pid, float kp, float ki, float kd, float output_min, float output_max);
float pid_calculate(pid_controller_t *pid, float target, float actual);
void pid_reset(pid_controller_t *pid);

#endif /* TC_PID_H */
