#include "motor_joy.h"

#include "servo_pwm.h"
#include "bsp_rtt_log.h"

/* ======== 私有函数声明 ======== */

static void motor_joy_transition_to(motor_joy_t *motor, motor_joy_state_t new_state);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 JOY 拨杆舵机控制实例
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 单程限位超时时间 (ms)，0 表示禁用超时
*    @retval       None
*    @note         初始化后舵机处于正向初始位置 (0度/1000us)，状态为 IDLE
*                 超时时间作用于每次单向运行（正转或反转），非整个往返
*                 必须先调用 servo_pwm_init() 完成 TIMER1 初始化
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_init(motor_joy_t *motor, uint16_t timeout_ms)
{
    if (motor == NULL) {
        return;
    }

    /* 上电停在 0 度不拨动位置 */
    servo_joy_set_pulse_us(SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));

    motor->state              = MOTOR_JOY_IDLE;
    motor->tick_counter       = 0U;
    motor->round_trips_total  = 0U;
    motor->trip_completed_cnt = 0U;

    /* JOY 每个方向动作固定 2 秒；保留 timeout_ms 参数兼容旧调用。 */
    (void)timeout_ms;
    motor->timeout_ticks = MOTOR_JOY_MOVE_DELAY_TICKS;
}

/*************************************************************************
*    @brief        启动 JOY 舵机往返序列
*    @param        motor       电机控制实例指针
*    @param        round_trips 往返次数 (0 = 无效，直接返回)
*    @retval       None
*    @note         每次往返为 0度运行2秒 -> 90度运行2秒 -> 0度运行2秒
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_start(motor_joy_t *motor, uint16_t round_trips)
{
    if (motor == NULL) {
        return;
    }

    if (round_trips == 0U) {
        return;
    }

    /* 仅在非运行态允许启动 */
    if ((motor->state == MOTOR_JOY_RUNNING_FORWARD)
        || (motor->state == MOTOR_JOY_RUNNING_REVERSE)) {
        return;
    }

    /* 设置舵机到正向角度 (朝限位1/PC2) */
    servo_joy_set_pulse_us(SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));

    motor_joy_transition_to(motor, MOTOR_JOY_RUNNING_FORWARD);
    motor->tick_counter       = 0U;
    motor->timeout_ticks      = MOTOR_JOY_MOVE_DELAY_TICKS;
    motor->round_trips_total  = round_trips;
    motor->trip_completed_cnt = 0U;

    LOG_INFO("[JOY] started: round_trips=%u, angle=%u deg -> %u us, each leg %ums",
             (unsigned int)round_trips,
             (unsigned int)MOTOR_JOY_ANGLE_FORWARD,
             (unsigned int)SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD),
             (unsigned int)MOTOR_JOY_MOVE_DELAY_MS);
}

/*************************************************************************
*    @brief        启动 JOY 舵机单程正转（单程归位模式）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定运行2秒
*    @retval       None
*    @note         启动后正转固定运行2秒后进入 DONE 状态
*                 不会切换方向往返，用于 PREHOME/HOMING 等归位场景
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_forward_to_limit(motor_joy_t *motor, uint16_t timeout_ms)
{
    if (motor == NULL) return;

    if ((motor->state == MOTOR_JOY_RUNNING_FORWARD)
        || (motor->state == MOTOR_JOY_RUNNING_REVERSE)) {
        return;
    }

    /* 设置舵机到正向角度 (朝限位1/PC2) */
    servo_joy_set_pulse_us(SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));

    motor_joy_transition_to(motor, MOTOR_JOY_RUNNING_FORWARD);
    motor->tick_counter       = 0U;
    motor->round_trips_total  = 0U;   /* 0 = 单程模式：到 LIMIT1 即 DONE */
    motor->trip_completed_cnt = 0U;

    (void)timeout_ms;
    motor->timeout_ticks = MOTOR_JOY_MOVE_DELAY_TICKS;

    LOG_INFO("[JOY] timed forward start: angle=%u deg, duration=%ums",
             (unsigned int)MOTOR_JOY_ANGLE_FORWARD,
             (unsigned int)MOTOR_JOY_MOVE_DELAY_MS);
}

/*************************************************************************
*    @brief        停止 JOY 舵机状态机并保持当前位置
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         保留当前 PWM 脉宽以维持机械位置
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_stop(motor_joy_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor_joy_transition_to(motor, MOTOR_JOY_IDLE);
    motor->tick_counter       = 0U;
    motor->timeout_ticks      = MOTOR_JOY_MOVE_DELAY_TICKS;
    motor->round_trips_total  = 0U;
    motor->trip_completed_cnt = 0U;
}

/*************************************************************************
*    @brief        JOY 舵机制动（关闭 PWM 输出）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         关闭 PWM 以释放舵机保持力矩，下一次设定脉宽时自动重新使能
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_brake(motor_joy_t *motor)
{
    if (motor == NULL) {
        return;
    }

    servo_joy_output_disable();

    motor_joy_transition_to(motor, MOTOR_JOY_IDLE);
    motor->tick_counter       = 0U;
    motor->round_trips_total  = 0U;
    motor->trip_completed_cnt = 0U;
}

/*************************************************************************
*    @brief        JOY 旧超时接口（兼容保留，实际动作时长固定2秒）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定动作时长为2秒
*    @retval       None
*    @note         参数不改变固定动作时长
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_set_timeout_ms(motor_joy_t *motor, uint16_t timeout_ms)
{
    if (motor == NULL) {
        return;
    }

    (void)timeout_ms;
    motor->timeout_ticks = MOTOR_JOY_MOVE_DELAY_TICKS;
}

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次，每个方向固定运行 2 秒。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_poll(motor_joy_t *motor)
{
    if (motor == NULL) {
        return;
    }

    /* 仅在运行状态下推进定时往返状态机 */
    if ((motor->state != MOTOR_JOY_RUNNING_FORWARD)
        && (motor->state != MOTOR_JOY_RUNNING_REVERSE)) {
        return;
    }

    motor->tick_counter++;
    if (motor->tick_counter < MOTOR_JOY_MOVE_DELAY_TICKS) {
        return;
    }

    /* 单程归位模式到时直接完成。 */
    if (motor->state == MOTOR_JOY_RUNNING_FORWARD) {
        if (motor->round_trips_total == 0U) {
            LOG_INFO("[JOY] FORWARD timed done after %ums (single-trip mode)",
                     (unsigned int)MOTOR_JOY_MOVE_DELAY_MS);
            motor_joy_transition_to(motor, MOTOR_JOY_DONE);
            return;
        }

        /* 完成反向行程后的回零正向行程，到达 0 度后结束本次往返。 */
        if (motor->trip_completed_cnt >= motor->round_trips_total) {
            LOG_INFO("[JOY] returned to FORWARD after %ums; all trips completed=%u",
                     (unsigned int)MOTOR_JOY_MOVE_DELAY_MS,
                     (unsigned int)motor->trip_completed_cnt);
            motor_joy_transition_to(motor, MOTOR_JOY_DONE);
            return;
        }

        LOG_INFO("[JOY] FORWARD timed done after %ums; switching to REVERSE",
                 (unsigned int)MOTOR_JOY_MOVE_DELAY_MS);
        servo_joy_set_pulse_us(SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_REVERSE));
        motor_joy_transition_to(motor, MOTOR_JOY_RUNNING_REVERSE);
        motor->tick_counter = 0U;
        return;
    }

    /* MOTOR_JOY_RUNNING_REVERSE */
    motor->trip_completed_cnt++;
    LOG_INFO("[JOY] REVERSE timed done after %ums; trip=%u/%u, returning FORWARD",
             (unsigned int)MOTOR_JOY_MOVE_DELAY_MS,
             (unsigned int)motor->trip_completed_cnt,
             (unsigned int)motor->round_trips_total);
    servo_joy_set_pulse_us(SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));
    motor_joy_transition_to(motor, MOTOR_JOY_RUNNING_FORWARD);
    motor->tick_counter = 0U;
}

/*************************************************************************
*    @brief        获取当前 JOY 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_JOY_FAULT
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
motor_joy_state_t motor_joy_get_state(motor_joy_t *motor)
{
    if (motor == NULL) {
        return MOTOR_JOY_FAULT;
    }

    return motor->state;
}


/* ======== 私有函数实现 ======== */

static void motor_joy_transition_to(motor_joy_t *motor, motor_joy_state_t new_state)
{
    static const char *names[] = {"IDLE", "FWD", "REV", "DONE", "TIMEOUT", "FAULT"};
    motor_joy_state_t old = motor->state;
    if (old != new_state) {
        LOG_INFO("[JOY] servo %s -> %s", names[old], names[new_state]);
    }
    motor->state = new_state;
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
