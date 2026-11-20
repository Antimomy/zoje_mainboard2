#include "motor_pos.h"

#include "servo_pwm.h"
#include "bsp_exti.h"
#include "bsp_gpio.h"
#include "bsp_rtt_log.h"

#include "gd32f30x.h"

/* ======== 常量定义 ======== */

/*
 * 限位开关有效电平定义
 * 光耦隔离输入: GPIO LOW(0) = 光耦导通 = 限位触发
 * 此约定与 CB1 一致 (REQ-JZB1-PER-008)
 */
#define MOTOR_POS_LIMIT_ACTIVE    0U

/* ======== 私有函数声明 ======== */

static void motor_pos_read_limits(motor_pos_t *motor);

static void motor_pos_transition_to(motor_pos_t *motor, motor_pos_state_t new_state);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 POS 定位舵机控制实例
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 限位超时时间 (ms)，0 表示禁用超时
*    @retval       None
*    @note         初始化后舵机处于中位安全位置 (45度/1500us)，状态为 IDLE；动作固定2秒
*                 必须先调用 servo_pwm_init() 完成 TIMER1 PWM 初始化
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_init(motor_pos_t *motor, uint16_t timeout_ms)
{
    if (motor == NULL) {
        return;
    }

    /* 设置舵机到安全中位位置 */
    servo_pos_set_pulse_us(SERVO_PWM_CENTER_PULSE_US);

    motor->state              = MOTOR_POS_IDLE;
    motor->tick_counter       = 0U;
    motor->limit1_db_cnt      = 0U;
    motor->limit2_db_cnt      = 0U;
    motor->limit1_state       = 0U;
    motor->limit2_state       = 0U;

    /* POS 动作时长固定为 2 秒；保留 timeout_ms 参数兼容旧调用。 */
    (void)timeout_ms;
    motor->timeout_ticks = MOTOR_POS_MOVE_DELAY_TICKS;
}

/*************************************************************************
*    @brief        设置 POS 舵机目标角度 (0-90 度)
*    @param        motor     电机控制实例指针
*    @param        angle_deg 目标角度 (0-90 度)
*    @retval       None
*    @note         设置舵机 PWM 脉冲，启动后由 motor_pos_poll() 计时2秒完成
*                 仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可设置
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_set_angle(motor_pos_t *motor, uint8_t angle_deg)
{
    uint16_t pulse_us;
    uint8_t  is_forward;

    if (motor == NULL) {
        return;
    }

    /* 仅在非运行态允许设置 */
    if ((motor->state == MOTOR_POS_RUNNING_FORWARD)
        || (motor->state == MOTOR_POS_RUNNING_REVERSE)) {
        return;
    }

    pulse_us = SERVO_PWM_DEG_TO_US(angle_deg);
    servo_pos_set_pulse_us(pulse_us);

    /* 根据角度自动决定方向: <=45 度为正向(朝限位1), >45 度为反向(朝限位2) */
    is_forward = (angle_deg <= MOTOR_POS_ANGLE_SAFE) ? 1U : 0U;

    if (is_forward != 0U) {
        motor_pos_transition_to(motor, MOTOR_POS_RUNNING_FORWARD);
    } else {
        motor_pos_transition_to(motor, MOTOR_POS_RUNNING_REVERSE);
    }

    motor->tick_counter  = 0U;
    motor->timeout_ticks = MOTOR_POS_MOVE_DELAY_TICKS;
    motor->limit1_db_cnt = 0U;
    motor->limit2_db_cnt = 0U;

    LOG_INFO("[POS] set_angle: %u deg -> %u us, direction=%s, running for %ums",
             (unsigned int)angle_deg, (unsigned int)pulse_us,
             (is_forward != 0U) ? "FWD" : "REV",
             (unsigned int)MOTOR_POS_MOVE_DELAY_MS);
}

/*************************************************************************
*    @brief        启动 POS 舵机正转（朝限位1/PE4 方向）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         将舵机转到 MOTOR_POS_ANGLE_FORWARD 角度 (0度/1000us)，固定运行2秒
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_start_forward(motor_pos_t *motor)
{
    uint16_t pulse_us;

    if (motor == NULL) {
        return;
    }

    /* 仅在非运行态允许启动 */
    if ((motor->state == MOTOR_POS_RUNNING_FORWARD)
        || (motor->state == MOTOR_POS_RUNNING_REVERSE)) {
        return;
    }

    pulse_us = SERVO_PWM_DEG_TO_US(MOTOR_POS_ANGLE_FORWARD);

    /* 设置舵机到正向角度 */
    servo_pos_set_pulse_us(pulse_us);

    motor_pos_transition_to(motor, MOTOR_POS_RUNNING_FORWARD);
    motor->tick_counter  = 0U;
    motor->timeout_ticks = MOTOR_POS_MOVE_DELAY_TICKS;
    motor->limit1_db_cnt = 0U;
    motor->limit2_db_cnt = 0U;

    LOG_INFO("[POS] forward: angle=%u deg -> %u us, timed %ums",
             (unsigned int)MOTOR_POS_ANGLE_FORWARD, (unsigned int)pulse_us,
             (unsigned int)MOTOR_POS_MOVE_DELAY_MS);
}

/*************************************************************************
*    @brief        启动 POS 舵机反转（朝限位2/PE5 方向）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         将舵机转到 MOTOR_POS_ANGLE_REVERSE 角度 (90度/2000us)，固定运行2秒
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_start_reverse(motor_pos_t *motor)
{
    uint16_t pulse_us;

    if (motor == NULL) {
        return;
    }

    /* 仅在非运行态允许启动 */
    if ((motor->state == MOTOR_POS_RUNNING_FORWARD)
        || (motor->state == MOTOR_POS_RUNNING_REVERSE)) {
        return;
    }

    pulse_us = SERVO_PWM_DEG_TO_US(MOTOR_POS_ANGLE_REVERSE);

    /* 设置舵机到反向角度 */
    servo_pos_set_pulse_us(pulse_us);

    motor_pos_transition_to(motor, MOTOR_POS_RUNNING_REVERSE);
    motor->tick_counter  = 0U;
    motor->timeout_ticks = MOTOR_POS_MOVE_DELAY_TICKS;
    motor->limit1_db_cnt = 0U;
    motor->limit2_db_cnt = 0U;

    LOG_INFO("[POS] reverse: angle=%u deg -> %u us, timed %ums",
             (unsigned int)MOTOR_POS_ANGLE_REVERSE, (unsigned int)pulse_us,
             (unsigned int)MOTOR_POS_MOVE_DELAY_MS);
}

/*************************************************************************
*    @brief        停止 POS 舵机状态机并保持当前位置
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         保留当前 PWM 脉宽以维持机械位置，停止后状态回到 IDLE
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_stop(motor_pos_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor_pos_transition_to(motor, MOTOR_POS_IDLE);
    motor->tick_counter       = 0U;
    motor->limit1_db_cnt      = 0U;
    motor->limit2_db_cnt      = 0U;
}

/*************************************************************************
*    @brief        POS 舵机制动（关闭 PWM 输出）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         关闭 PWM 以释放舵机保持力矩，下一次设定脉宽时自动重新使能
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_brake(motor_pos_t *motor)
{
    if (motor == NULL) {
        return;
    }

    servo_pos_output_disable();

    motor_pos_transition_to(motor, MOTOR_POS_IDLE);
    motor->tick_counter       = 0U;
    motor->limit1_db_cnt      = 0U;
    motor->limit2_db_cnt      = 0U;
}

/*************************************************************************
*    @brief        POS 旧超时接口（兼容保留，实际动作时长固定2秒）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定动作时长为2秒
*    @retval       None
*    @note         参数不改变固定动作时长
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_set_timeout_ms(motor_pos_t *motor, uint16_t timeout_ms)
{
    if (motor == NULL) {
        return;
    }

    (void)timeout_ms;
    motor->timeout_ticks = MOTOR_POS_MOVE_DELAY_TICKS;
}

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次。限位只采样供兼容查询接口，
*                 不参与完成或故障判定；运行满固定2秒后进入 DONE。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_poll(motor_pos_t *motor)
{
    if (motor == NULL) {
        return;
    }

    /* EXTI 加速：限位中断已触发，立即读 GPIO 确认，加速消抖 */
    if (g_limit_pos1_irq_flag != 0U) {
        g_limit_pos1_irq_flag = 0U;
        if (gpio_input_bit_get(BSP_POS_LIMIT1_PORT, BSP_POS_LIMIT1_PIN) == RESET) {
            motor->limit1_db_cnt = MOTOR_POS_DEBOUNCE_TICKS;
        }
    }
    if (g_limit_pos2_irq_flag != 0U) {
        g_limit_pos2_irq_flag = 0U;
        if (gpio_input_bit_get(BSP_POS_LIMIT2_PORT, BSP_POS_LIMIT2_PIN) == RESET) {
            motor->limit2_db_cnt = MOTOR_POS_DEBOUNCE_TICKS;
        }
    }

    /* 仅在运行状态下执行巡检 */
    if ((motor->state != MOTOR_POS_RUNNING_FORWARD)
        && (motor->state != MOTOR_POS_RUNNING_REVERSE)) {
        return;
    }

    /* 步骤 1 & 2: 读取并消抖限位开关 */
    motor_pos_read_limits(motor);

    /* 限位只保留状态采样供旧查询接口使用，不参与动作结束或故障判定。 */
    motor->tick_counter++;
    if (motor->tick_counter >= MOTOR_POS_MOVE_DELAY_TICKS) {
        LOG_INFO("[POS] %s timed done after %ums",
                 (motor->state == MOTOR_POS_RUNNING_FORWARD) ? "FORWARD" : "REVERSE",
                 (unsigned int)MOTOR_POS_MOVE_DELAY_MS);
        motor_pos_transition_to(motor, MOTOR_POS_DONE);
    }
}

/*************************************************************************
*    @brief        获取当前 POS 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_POS_FAULT
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
motor_pos_state_t motor_pos_get_state(motor_pos_t *motor)
{
    if (motor == NULL) {
        return MOTOR_POS_FAULT;
    }

    return motor->state;
}

/*************************************************************************
*    @brief        查询指定限位是否已触发（消抖后稳定值）
*    @param        motor 电机控制实例指针
*    @param        limit 限位编号
*    @retval       1 = 限位已触发
*    @retval       0 = 限位未触发 或 参数无效
*    @note         调用前必须先周期性调用 motor_pos_poll() 更新消抖状态
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
uint8_t motor_pos_is_limit_triggered(motor_pos_t *motor, motor_pos_limit_t limit)
{
    if (motor == NULL) {
        return 0U;
    }

    if (limit == MOTOR_POS_LIMIT_OPEN) {
        return (motor->limit1_db_cnt >= MOTOR_POS_DEBOUNCE_TICKS) ? 1U : 0U;
    } else if (limit == MOTOR_POS_LIMIT_CLOSE) {
        return (motor->limit2_db_cnt >= MOTOR_POS_DEBOUNCE_TICKS) ? 1U : 0U;
    }

    return 0U;
}

/* ======== 私有函数实现 ======== */

static void motor_pos_transition_to(motor_pos_t *motor, motor_pos_state_t new_state)
{
    static const char *names[] = {"IDLE", "FWD", "REV", "DONE", "TIMEOUT", "FAULT"};
    motor_pos_state_t old = motor->state;
    if (old != new_state) {
        LOG_INFO("[POS] servo %s -> %s", names[old], names[new_state]);
    }
    motor->state = new_state;
}

/*************************************************************************
*    @brief        读取并消抖两路限位开关
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         PE4 (开门限位): limit1_db_cnt, limit1_state
*                 PE5 (关门限位): limit2_db_cnt, limit2_state
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
static void motor_pos_read_limits(motor_pos_t *motor)
{
    uint8_t raw1;
    uint8_t raw2;

    /* 读取原始 GPIO 状态 */
    raw1 = (gpio_input_bit_get(BSP_POS_LIMIT1_PORT, BSP_POS_LIMIT1_PIN) == RESET) ? 0U : 1U;
    raw2 = (gpio_input_bit_get(BSP_POS_LIMIT2_PORT, BSP_POS_LIMIT2_PIN) == RESET) ? 0U : 1U;

    /* PE4 消抖: raw == ACTIVE(0) -> 累加消抖计数, 否则清零 */
    if (raw1 == MOTOR_POS_LIMIT_ACTIVE) {
        if (motor->limit1_db_cnt < MOTOR_POS_DEBOUNCE_TICKS) {
            motor->limit1_db_cnt++;
        }
    } else {
        motor->limit1_db_cnt = 0U;
    }
    motor->limit1_state = raw1;

    /* PE5 消抖 */
    if (raw2 == MOTOR_POS_LIMIT_ACTIVE) {
        if (motor->limit2_db_cnt < MOTOR_POS_DEBOUNCE_TICKS) {
            motor->limit2_db_cnt++;
        }
    } else {
        motor->limit2_db_cnt = 0U;
    }
    motor->limit2_state = raw2;
}

/*************************************************************************
*    @brief        检查运行超时
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         每次 poll 调用时 tick_counter 累加 1
*                 当 tick_counter >= timeout_ticks 时自动停止舵机并置 TIMEOUT 状态
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
