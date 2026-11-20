#ifndef __MOTOR_TB67H450_H__
#define __MOTOR_TB67H450_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        电机状态枚举
*    @note         None
**************************************************************************
*/
typedef enum {
    MOTOR_STOP      = 0,          /* 停止 (IN1=L, IN2=L) */
    MOTOR_FORWARD   = 1,          /* 正转 (IN1=H, IN2=L) */
    MOTOR_REVERSE   = 2,          /* 反转 (IN1=L, IN2=H) */
    MOTOR_BRAKE     = 3           /* 刹车 (IN1=H, IN2=H) */
} motor_state_t;

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        TB67H450 电机控制实例
*    @note         GPIO 操作通过回调函数注入，不直接操作寄存器
**************************************************************************
*/
typedef struct {
    void (*set_in1)(uint8_t level);    /* IN1 GPIO 设置回调 */
    void (*set_in2)(uint8_t level);    /* IN2 GPIO 设置回调 */
    motor_state_t state;               /* 当前电机状态 */
} motor_tb67h450_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 TB67H450 电机控制实例
*    @param        motor      电机控制实例指针
*    @param        set_in1_fn IN1 GPIO 设置回调函数
*    @param        set_in2_fn IN2 GPIO 设置回调函数
*    @retval       None
*    @note         回调函数需由上层（BSP 或 Driver）注入，实现 GPIO 写入
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_init(motor_tb67h450_t *motor,
                void (*set_in1_fn)(uint8_t level),
                void (*set_in2_fn)(uint8_t level));

/*************************************************************************
*    @brief        停止电机 (IN1=L, IN2=L)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         停止后 OUT1/OUT2 高阻，1ms 后自动 Standby
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_stop(motor_tb67h450_t *motor);

/*************************************************************************
*    @brief        电机正转 (IN1=H, IN2=L)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=H, OUT2=L
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_forward(motor_tb67h450_t *motor);

/*************************************************************************
*    @brief        电机反转 (IN1=L, IN2=H)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=L, OUT2=H
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_reverse(motor_tb67h450_t *motor);

/*************************************************************************
*    @brief        电机制动 (IN1=H, IN2=H)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=L, OUT2=L，线圈短接制动
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_brake(motor_tb67h450_t *motor);

/*************************************************************************
*    @brief        获取当前电机状态
*    @param        motor 电机控制实例指针
*    @retval       当前电机状态 (MOTOR_STOP / FORWARD / REVERSE / BRAKE)
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_state_t motor_get_state(motor_tb67h450_t *motor);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_TB67H450_H__ */
