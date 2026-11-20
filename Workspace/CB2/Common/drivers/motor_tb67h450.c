#include "motor_tb67h450.h"

/* ======== 常量定义 ======== */

/* TB67H450 控制真值表:
 * (IN1, IN2) = (L, L) = 停止
 * (IN1, IN2) = (H, L) = 正转
 * (IN1, IN2) = (L, H) = 反转
 * (IN1, IN2) = (H, H) = 刹车
 */
#define IN1_LOW   0U
#define IN1_HIGH  1U
#define IN2_LOW   0U
#define IN2_HIGH  1U

/* ======== 公有函数实现 ======== */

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
                void (*set_in2_fn)(uint8_t level))
{
    if ((motor == NULL) || (set_in1_fn == NULL) || (set_in2_fn == NULL)) {
        return;
    }

    motor->set_in1 = set_in1_fn;
    motor->set_in2 = set_in2_fn;
    motor->state   = MOTOR_STOP;

    /* 初始化为停止状态 (IN1=L, IN2=L) */
    motor->set_in1(IN1_LOW);
    motor->set_in2(IN2_LOW);
}

/*************************************************************************
*    @brief        停止电机 (IN1=L, IN2=L)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         停止后 OUT1/OUT2 高阻，1ms 后自动 Standby
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_stop(motor_tb67h450_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->set_in1(IN1_LOW);
    motor->set_in2(IN2_LOW);
    motor->state = MOTOR_STOP;
}

/*************************************************************************
*    @brief        电机正转 (IN1=H, IN2=L)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=H, OUT2=L
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_forward(motor_tb67h450_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->set_in1(IN1_HIGH);
    motor->set_in2(IN2_LOW);
    motor->state = MOTOR_FORWARD;
}

/*************************************************************************
*    @brief        电机反转 (IN1=L, IN2=H)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=L, OUT2=H
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_reverse(motor_tb67h450_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->set_in1(IN1_LOW);
    motor->set_in2(IN2_HIGH);
    motor->state = MOTOR_REVERSE;
}

/*************************************************************************
*    @brief        电机制动 (IN1=H, IN2=H)
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         OUT1=L, OUT2=L，线圈短接制动
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_brake(motor_tb67h450_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor->set_in1(IN1_HIGH);
    motor->set_in2(IN2_HIGH);
    motor->state = MOTOR_BRAKE;
}

/*************************************************************************
*    @brief        获取当前电机状态
*    @param        motor 电机控制实例指针
*    @retval       当前电机状态 (MOTOR_STOP / FORWARD / REVERSE / BRAKE)
*    @note         参数为 NULL 时返回 MOTOR_STOP
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_state_t motor_get_state(motor_tb67h450_t *motor)
{
    if (motor == NULL) {
        return MOTOR_STOP;
    }

    return motor->state;
}
