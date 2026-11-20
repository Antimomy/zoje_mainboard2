#ifndef __SERVO_PWM_H__
#define __SERVO_PWM_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 舵机 PWM 频率: 50Hz (周期 20ms) */
#define SERVO_PWM_FREQ_HZ          50U

/** PWM 周期计数值: 20000 tick，1 tick = 1us */
#define SERVO_PWM_PERIOD_TICKS     20000U

/** 舵机脉冲宽度限制 (us) -- 硬件保护限幅 */
#define SERVO_PWM_MIN_PULSE_US     700U
#define SERVO_PWM_MAX_PULSE_US     2300U

/** 中位脉冲宽度 (us) -- 安全位置 */
#define SERVO_PWM_CENTER_PULSE_US  1500U

/** 工作行程脉冲宽度范围 (us) -- 90度工作行程 */
#define SERVO_PWM_WORK_MIN_US      1000U
#define SERVO_PWM_WORK_MAX_US      2000U

/** 工作行程角度范围 (度) */
#define SERVO_PWM_ANGLE_MIN_DEG    0U
#define SERVO_PWM_ANGLE_MAX_DEG    90U

/**
 * 微秒到角度换算: 1000-2000us 线性映射到 0-90度
 * @param us 脉冲宽度 (us), 范围 1000-2000
 * @retval   对应角度 (度), 范围 0-90
 */
#define SERVO_PWM_US_TO_DEG(us)    ((uint8_t)(((uint32_t)(us) - 1000U) * 90U / 1000U))

/**
 * 角度到微秒换算: 0-90度 线性映射到 1000-2000us
 * @param deg 角度 (度), 范围 0-90
 * @retval    对应脉冲宽度 (us), 范围 1000-2000
 */
#define SERVO_PWM_DEG_TO_US(deg)   ((uint16_t)(1000U + ((uint32_t)(deg) * 1000U / 90U)))

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化舵机 PWM 驱动 (TIMER1 双通道 50Hz)
*    @param        None
*    @retval       pdPASS 初始化成功
*    @note         配置 TIMER1_CH0 (PA0) 和 TIMER1_CH1 (PA1) 为 PWM 输出
*                  PWM 频率: 50Hz (20ms 周期)
*                  预分频: 120-1 (120MHz / 120 = 1MHz = 1us/tick)
*                  自动重载: 20000-1 (20000 * 1us = 20ms)
*                  初始占空比: 1500us (中位/安全位置)
*                  必须在 bsp_clock_init() 和 bsp_gpio_init() 之后调用
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
BaseType_t servo_pwm_init(void);

/*************************************************************************
*    @brief        设置 POS 定位舵机脉冲宽度
*    @param        us 脉冲宽度 (us), 范围 700-2300 (硬件限幅)
*    @retval       None
*    @note         直接更新 TIMER1_CH0 比较值，实时生效
*                 超限值自动钳位到 [SERVO_PWM_MIN_PULSE_US, SERVO_PWM_MAX_PULSE_US]
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void servo_pos_set_pulse_us(uint16_t us);

/** 调试接口：直接设置 POS PWM 比较值，范围 0~20000 tick，不执行舵机脉宽限幅 */
BaseType_t servo_pos_set_compare_debug(uint16_t ticks);

/** 关闭 POS 舵机 PWM 输出，释放保持力矩 */
void servo_pos_output_disable(void);

/*************************************************************************
*    @brief        设置 JOY 拨杆舵机脉冲宽度
*    @param        us 脉冲宽度 (us), 范围 700-2300 (硬件限幅)
*    @retval       None
*    @note         直接更新 TIMER1_CH1 比较值，实时生效
*                 超限值自动钳位到 [SERVO_PWM_MIN_PULSE_US, SERVO_PWM_MAX_PULSE_US]
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void servo_joy_set_pulse_us(uint16_t us);

/** 调试接口：直接设置 JOY PWM 比较值，范围 0~20000 tick，不执行舵机脉宽限幅 */
BaseType_t servo_joy_set_compare_debug(uint16_t ticks);

/** 关闭 JOY 舵机 PWM 输出，释放保持力矩 */
void servo_joy_output_disable(void);

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_PWM_H__ */
