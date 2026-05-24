/*************************************************************************
*	@file     tc_pid.c
*	@brief    PID控制器实现
*	@details  提供PID控制算法,用于电机精确控制
*	@author   移植自ESP32平台
*	@date     2025/11/04
**************************************************************************
*/

#include "tc_pid.h"

/*************************************************************************
*	@brief 		PID控制器初始化
*	@param 		pid: PID控制器结构体指针
*	@param 		kp: 比例系数
*	@param 		ki: 积分系数
*	@param 		kd: 微分系数
*	@param 		output_min: 输出最小值
*	@param 		output_max: 输出最大值
*	@retval		None
*	@note  		None
**************************************************************************
*/
void pid_init(pid_controller_t *pid, float kp, float ki, float kd, float output_min, float output_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;

    pid->target = 0.0f;     /* 目标值 */
    pid->actual = 0.0f;     /* 实际值 */
    pid->error = 0.0f;      /* 误差 */
    pid->last_error = 0.0f; /* 上次误差 */
    pid->error_sum = 0.0f;  /* 误差累积 */

    pid->output = 0.0f;
    pid->output_max = output_max; /* 输出最大值 */
    pid->output_min = output_min; /* 输出最小值 */

    pid->initialized = 1; /* 初始化标志 */
}

/*************************************************************************
*	@brief 		PID控制器计算
*	@param 		pid: PID控制器结构体指针
*	@param 		target: 目标值
*	@param 		actual: 实际值
*	@retval		float: PID输出值
*	@note  		None
**************************************************************************
*/
float pid_calculate(pid_controller_t *pid, float target, float actual)
{
    float p_term, i_term, d_term;

    if (!pid->initialized) {
        debug_error("PID not initialized!");
        return 0.0f;
    }

    pid->target = target;
    pid->actual = actual;

    /* 计算误差 */
    pid->error = pid->target - pid->actual;

    /* 计算比例项 */
    p_term = pid->kp * pid->error;

    /* 计算积分项 */
    pid->error_sum += pid->error;
    
    /* 积分项限幅，防止积分饱和 */
    if (pid->error_sum > PID_INTEGRAL_LIMIT) {
        pid->error_sum = PID_INTEGRAL_LIMIT;
    } else if (pid->error_sum < -PID_INTEGRAL_LIMIT) {
        pid->error_sum = -PID_INTEGRAL_LIMIT;
    }
    
    i_term = pid->ki * pid->error_sum;

    /* 计算微分项 */
    d_term = pid->kd * (pid->error - pid->last_error);
    pid->last_error = pid->error;

    /* 计算输出 */
    pid->output = p_term + i_term + d_term;

    /* 限制输出范围 */
    if (pid->output > pid->output_max) {
        pid->output = pid->output_max;
    } else if (pid->output < pid->output_min) {
        pid->output = pid->output_min;
    }

    return pid->output;
}

/*************************************************************************
*	@brief 		PID控制器重置
*	@param 		pid: PID控制器结构体指针
*	@retval		None
*	@note  		None
**************************************************************************
*/
void pid_reset(pid_controller_t *pid)
{
    pid->error = 0.0f;
    pid->last_error = 0.0f;
    pid->error_sum = 0.0f;
    pid->output = 0.0f;
}
