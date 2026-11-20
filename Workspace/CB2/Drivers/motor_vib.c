#include "motor_vib.h"

#include "bsp_rtt_log.h"

/* ======== 私有函数声明 ======== */

static void motor_vib_transition_to(motor_vib_t *motor, motor_vib_state_t new_state);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 VIB 振动电机控制实例
*    @param        motor       电机控制实例指针
*    @param        set_in1_fn  IN1 (PC4) GPIO 设置回调函数
*    @param        set_in2_fn  IN2 (PC5) GPIO 设置回调函数
*    @param        duration_ms 振动持续时长 (ms)，0 表示持续运行直到主动停止
*    @retval       None
*    @note         初始化后电机处于停止状态，状态为 IDLE
*                 回调函数由 BSP 层注入，实现 GPIO 写入（gpio_bit_set/reset）
*                 duration_ms == 0 时持续运行，需调用 motor_vib_stop() 主动停止
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_init(motor_vib_t *motor,
                    void (*set_in1_fn)(uint8_t level),
                    void (*set_in2_fn)(uint8_t level),
                    uint16_t duration_ms)
{
    if ((motor == NULL) || (set_in1_fn == NULL) || (set_in2_fn == NULL)) {
        return;
    }

    /* 初始化基类（内部会设置 IN1=L, IN2=L 停止态） */
    motor_init(&motor->base, set_in1_fn, set_in2_fn);

    motor->state         = MOTOR_VIB_IDLE;
    motor->tick_counter  = 0U;
    motor->reverse_phase = 0U;

    /* 振动时长计算: 向上取整换算为 tick 数 (轮询周期 10ms)
     * duration_ms == 0 时持续运行直到主动停止
     * 非 0 时向上取整, 保证 1-9ms 也得到 1 tick (10ms), 不会归零成"持续运行" */
    if (duration_ms == 0U) {
        motor->duration_ticks = 0U;  /* 0 = 持续运行 */
    } else {
        motor->duration_ticks = (duration_ms + (MOTOR_VIB_POLL_PERIOD_MS - 1U))
                              / MOTOR_VIB_POLL_PERIOD_MS;
    }
}

/*************************************************************************
*    @brief        启动 VIB 电机振动
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         仅在 IDLE/DONE 状态时可启动
*                 运行中不可重复调用（需先 stop 再启动）
*                 启动后需周期性调用 motor_vib_poll() 检查计时
*                 振动方向：前半程正转 (IN1=H, IN2=L), 半程后由 poll 切换为反转
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_start(motor_vib_t *motor)
{
    if (motor == NULL) {
        return;
    }

    /* 仅在非运行态允许启动 */
    if (motor->state == MOTOR_VIB_RUNNING) {
        return;
    }

    /* 每次启动都从正转阶段开始 */
    motor->reverse_phase = 0U;

    /* 驱动基类正转: IN1=H, IN2=L */
    motor_forward(&motor->base);

    motor_vib_transition_to(motor, MOTOR_VIB_RUNNING);
    motor->tick_counter = 0U;
}

/*************************************************************************
*    @brief        停止 VIB 电机
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         任何状态均可调用，停止后状态回到 IDLE
*                 复位 tick_counter 与 reverse_phase（下次启动从正转开始）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_stop(motor_vib_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor_stop(&motor->base);

    motor_vib_transition_to(motor, MOTOR_VIB_IDLE);
    motor->tick_counter  = 0U;
    motor->reverse_phase = 0U;
}

/*************************************************************************
*    @brief        VIB 电机制动（快速停止）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         任何状态均可调用，制动后状态回到 IDLE
*                 与 stop 的区别：制动使用 IN1=H, IN2=H（线圈短接制动）
*                 复位 tick_counter 与 reverse_phase
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_brake(motor_vib_t *motor)
{
    if (motor == NULL) {
        return;
    }

    motor_brake(&motor->base);

    motor_vib_transition_to(motor, MOTOR_VIB_IDLE);
    motor->tick_counter  = 0U;
    motor->reverse_phase = 0U;
}

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次
*                 仅在 RUNNING 状态下执行：
*                 1. tick_counter 累加
*                 2. 首次到达半程 (duration_ticks/2) 时切换为反转，仅触发一次
*                 3. 当 tick_counter >= duration_ticks → 自动停止 → 状态变为 DONE
*                 duration_ticks == 0（持续运行）不参与计时与换向，保持正转
*                 非运行状态直接返回，不做任何操作
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_poll(motor_vib_t *motor)
{
    if (motor == NULL) {
        return;
    }

    /* 仅在运行状态下执行计时 */
    if (motor->state != MOTOR_VIB_RUNNING) {
        return;
    }

    /* duration_ticks == 0 表示持续运行直到主动停止, 不参与计时与换向 */
    if (motor->duration_ticks == 0U) {
        return;
    }

    motor->tick_counter++;

    /* ======== 半程换向: 前半程正转, 后半程反转 ======== */
    {
        uint16_t half_ticks = (uint16_t)(motor->duration_ticks / 2U);

        /* half_ticks == 0 (总时长仅 1 tick) 时拆不开, 保持正转不翻转 */
        if ((motor->reverse_phase == 0U) && (half_ticks > 0U)
            && (motor->tick_counter >= half_ticks)) {
            motor->reverse_phase = 1U;
            motor_reverse(&motor->base);
            LOG_INFO("[VIB] half-time: switch to REVERSE, ticks=%u/%u",
                     (unsigned int)motor->tick_counter,
                     (unsigned int)motor->duration_ticks);
        }
    }

    if (motor->tick_counter >= motor->duration_ticks) {
        LOG_INFO("[VIB] DONE: duration reached, ticks=%u/%u",
                 (unsigned int)motor->tick_counter,
                 (unsigned int)motor->duration_ticks);
        motor_stop(&motor->base);
        motor_vib_transition_to(motor, MOTOR_VIB_DONE);
    }
}

/*************************************************************************
*    @brief        获取当前 VIB 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_VIB_IDLE
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_vib_state_t motor_vib_get_state(motor_vib_t *motor)
{
    if (motor == NULL) {
        return MOTOR_VIB_IDLE;
    }

    return motor->state;
}

/*************************************************************************
*    @brief        设置振动持续时长
*    @param        motor       电机控制实例指针
*    @param        duration_ms 振动持续时长 (ms)，0 表示持续运行直到主动停止
*    @retval       None
*    @note         可在运行时调用，对正在运行的振动立即生效（下次 poll 用新阈值判定）
*                 CHG-031: tick 换算改为向上取整，1-9ms 不再归零成"持续运行"
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_set_duration(motor_vib_t *motor, uint16_t duration_ms)
{
    if (motor == NULL) {
        return;
    }

    if (duration_ms == 0U) {
        motor->duration_ticks = 0U;  /* 0 = 持续运行直到主动停止 */
        return;
    }

    /* 向上取整: 1-9ms 也占满 1 个 tick, 避免向零取整退化为"持续运行" */
    motor->duration_ticks = (duration_ms + (MOTOR_VIB_POLL_PERIOD_MS - 1U))
                          / MOTOR_VIB_POLL_PERIOD_MS;
}

/* ======== 私有函数实现 ======== */

static void motor_vib_transition_to(motor_vib_t *motor, motor_vib_state_t new_state)
{
    static const char *names[] = {"IDLE", "RUN", "DONE"};
    motor_vib_state_t old = motor->state;
    if (old != new_state) {
        LOG_INFO("[VIB] %s -> %s", names[old], names[new_state]);
    }
    motor->state = new_state;
}
