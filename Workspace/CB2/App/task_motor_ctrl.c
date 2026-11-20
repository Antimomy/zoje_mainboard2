/*************************************************************************
*    @file        task_motor_ctrl.c
*    @brief       POS 定位电机控制任务实现
*    @note        10ms 周期巡检 POS 电机状态，在协议层与电机驱动之间做桥接。
*                负责:
*                1. 周期性调用 motor_pos_poll() 更新电机状态机
*                2. 周期性调用 limit_switch_poll() 更新全局限位消抖
*                3. 检测电机完成(DONE)/超时(TIMEOUT)/故障(FAULT)并异步上报
*                4. 向 cmd_dispatch 暴露统一的电机控制 API
*    @author      Antimomy
*    @date        2026/05/29
**************************************************************************
*/

#include "task_motor_ctrl.h"
#include "task_autonomous.h"

#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "task_rs485_tx.h"
#include "frame_builder.h"
#include "limit_switch.h"
#include "motor_config.h"
#include "motor_joy.h"
#include "motor_pos.h"
#include "modbus_zdt.h"
#include "motor_vib.h"
#include "proto_types.h"
#include "servo_pwm.h"

#include "FreeRTOS.h"
#include "task.h"

#include "gd32f30x.h"

/* ======== ZDT 实例外部声明（定义在 cmd_dispatch.c） ======== */

extern modbus_zdt_t g_cmd_zdt_rotary;
extern modbus_zdt_t g_cmd_zdt_wrap;

/* ======== 异步通知共享发送缓冲 ======== */

/*************************************************************************
*    @brief        异步通知帧共享发送缓冲（仅通知路径使用，勿作他用）
*    @note         本文件 5 个 *notify() 函数（POS/JOY/VIB/ZDT-CH0/ZDT-CH1）共用
*                  这一块 1024 B 缓冲，取代原先各自一份的函数内静态缓冲。
*                  安全性前提（本批已核实）：① 5 个函数均为本文件 static，唯一
*                  调用点是 task_motor_ctrl_run() 的 10 ms 循环体，串行执行，
*                  无 ISR / 无第二个任务访问；② rs485_tx_send() 在返回前就把
*                  数据 memcpy 进队列元素（task_rs485_tx.c），不保留调用方指针，
*                  故缓冲可安全复用。缓冲内容跨调用无保留价值，无需清空。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static uint8_t g_notify_frame_buf[FRAME_BUF_SIZE];

/* ======== 私有变量 ======== */

/** 待通知的指令ID：对应最近一次启动命令的 cmd_id，用于异步完成帧关联 */
static uint8_t g_pending_cmd_id = 0U;

/** 待通知的序列号（独立缓存，避免 g_cmd_active_seq 全局变量被后续命令覆盖） */
static uint8_t g_pending_cmd_seq = 0U;

/** 待通知标记：1 = 有未完成的异步操作，需要在状态变更时上报通知帧 */
static uint8_t g_notify_pending = 0U;

/** 上一次巡检时的电机状态：用于检测状态变更 */
static uint8_t g_prev_state = (uint8_t)MOTOR_POS_IDLE;

/* ---- JOY 电机异步通知跟踪 ---- */

/** JOY 待通知的指令ID */
static uint8_t g_joy_pending_cmd_id = 0U;

/** JOY 待通知的序列号（独立缓存） */
static uint8_t g_joy_pending_cmd_seq = 0U;

/** JOY 待通知标记 */
static uint8_t g_joy_notify_pending = 0U;

/** JOY 上一次巡检状态 */
static uint8_t g_joy_prev_state = (uint8_t)MOTOR_JOY_IDLE;

/* ---- VIB 电机异步通知跟踪 ---- */

/** VIB 待通知的指令ID */
static uint8_t g_vib_pending_cmd_id = 0U;

/** VIB 待通知的序列号 */
static uint8_t g_vib_pending_cmd_seq = 0U;

/** VIB 待通知标记 */
static uint8_t g_vib_notify_pending = 0U;

/** VIB 上一次巡检状态 */
static uint8_t g_vib_prev_state = (uint8_t)MOTOR_VIB_IDLE;

/* ---- ZDT CH0 转盘电机异步通知跟踪 ---- */

/** ZDT CH0 待通知的指令ID */
static uint8_t g_zdt0_pending_cmd_id = 0U;

/** ZDT CH0 待通知的序列号（独立缓存） */
static uint8_t g_zdt0_pending_cmd_seq = 0U;

/** ZDT CH0 待通知标记 */
static uint8_t g_zdt0_notify_pending = 0U;

/** ZDT CH0 上一次巡检状态 */
static uint8_t g_zdt0_prev_state = (uint8_t)MODBUS_ZDT_IDLE;

/* ---- ZDT CH1 废针包裹电机异步通知跟踪 ---- */

/** ZDT CH1 待通知的指令ID */
static uint8_t g_zdt1_pending_cmd_id = 0U;

/** ZDT CH1 待通知的序列号（独立缓存） */
static uint8_t g_zdt1_pending_cmd_seq = 0U;

/** ZDT CH1 待通知标记 */
static uint8_t g_zdt1_notify_pending = 0U;

/** ZDT CH1 上一次巡检状态 */
static uint8_t g_zdt1_prev_state = (uint8_t)MODBUS_ZDT_IDLE;

/* ======== 系统上电归位状态 ======== */

/*************************************************************************
*    @brief        归位步骤枚举
*    @note         HOMING_INIT → POS 限位1 → JOY 限位1 → DONE
*                 任何步骤超时/故障进入 HOMING_FAULT，跳过后继续常规巡检
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
typedef enum {
    HOMING_INIT        = 0,  /* 初始状态：等待启动 POS */
    HOMING_POS_LIMIT1  = 1,  /* POS 电机正转至限位1（PE4） */
    HOMING_JOY_LIMIT1  = 2,  /* JOY 电机正转至限位1（PC2） */
    HOMING_DONE        = 3,  /* 归位完成 */
    HOMING_FAULT       = 4   /* 归位失败（超时或限位异常） */
} homing_step_t;

/** 归位状态机当前步骤 */
static homing_step_t g_homing_step = HOMING_INIT;

/* ======== 全局变量 ======== */

/* ---- POS 往返测试内部状态 ---- */

/** POS 往返测试：请求的总往返次数（0 = 单次模式，非往返） */
static uint16_t g_pos_trip_total = 0U;

/** POS 往返测试：已完成往返次数 */
static uint16_t g_pos_trip_done = 0U;

/** POS 往返测试：当前阶段方向，0=forward->limit1, 1=reverse->limit2 */
static uint8_t g_pos_trip_dir = 0U;

/** POS 定位电机控制实例 (PE2/PE3 控制 + PE4/PE5 限位) */
motor_pos_t g_motor_pos;

/** JOY 针迹电机控制实例 (PC0/PC1 控制 + PC2/PC3 限位) */
motor_joy_t g_motor_joy;

/** VIB 振动电机控制实例 (PC4/PC5 控制) */
motor_vib_t g_motor_vib;

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        POS 电机控制任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         10ms 定时周期：
*                  1. motor_pos_poll() -- 更新 POS 电机限位消抖和超时保护
*                  2. limit_switch_poll() -- 更新全部 8 路传感器消抖状态
*                  3. motor_ctrl_check_and_notify() -- 检测状态变更并异步上报
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_motor_ctrl_run(void *pvParameters);

/*************************************************************************
*    @brief        检测电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_notify_pending == 1 且状态发生变更时上报：
*                  DONE    → 发送 FRAME_TYPE_COMPLETE 帧（目标 IPC 0x01）
*                  TIMEOUT → 发送 FRAME_TYPE_ERROR 帧（异常码 ERR_POS_TIMEOUT）
*                  FAULT   → 发送 FRAME_TYPE_ERROR 帧（异常码 ERR_UNKNOWN）
*                  主动 stop/brake 会清除 g_notify_pending，不会触发通知。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void motor_ctrl_check_and_notify(void);

/*************************************************************************
*    @brief        VIB 电机 IN1 (PC4) GPIO 设置回调
*    @param        level 输出电平: 0 = 低电平, 非 0 = 高电平
*    @retval       None
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static void vib_set_in1(uint8_t level);

/*************************************************************************
*    @brief        VIB 电机 IN2 (PC5) GPIO 设置回调
*    @param        level 输出电平: 0 = 低电平, 非 0 = 高电平
*    @retval       None
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static void vib_set_in2(uint8_t level);

/*************************************************************************
*    @brief        检测 JOY 电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_joy_notify_pending == 1 且状态发生变更时上报。
*                  DONE → COMPLETE, TIMEOUT → ERROR, FAULT → ERROR
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static void motor_ctrl_check_joy_notify(void);

/*************************************************************************
*    @brief        检测 VIB 电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_vib_notify_pending == 1 且状态发生变更时上报。
*                  DONE → COMPLETE
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static void motor_ctrl_check_vib_notify(void);

/*************************************************************************
*    @brief        检测 ZDT CH0 转盘电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_zdt0_notify_pending == 1 且状态发生变更时上报。
*                  DONE → COMPLETE, FAULT → ERROR(ERR_MOTOR_TIMEOUT)
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
static void motor_ctrl_check_zdt0_notify(void);

/*************************************************************************
*    @brief        检测 ZDT CH1 废针包裹电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_zdt1_notify_pending == 1 且状态发生变更时上报。
*                  DONE → COMPLETE 帧, FAULT → EXCEPTION 帧 (EXC_WASTE_TIMEOUT)
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static void motor_ctrl_check_zdt1_notify(void);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 POS 电机控制任务模块
*    @param        None
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 任务创建失败
*    @note         初始化步骤:
*                  1. 注入 GPIO 回调并初始化电机实例（超时已禁用）
*                  2. 创建 FreeRTOS 任务 (pri=4, stack=1024B)
*                  必须在 bsp_gpio_init() 和 limit_switch_init() 之后调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_motor_ctrl_init(void)
{
    BaseType_t status;

    /* 0. 初始化舵机 PWM 驱动 (TIMER1, PA0/PA1)
     * 必须在 POS/JOY 电机初始化之前调用 */
    servo_pwm_init();

    /* 1. 初始化电机实例 (POS/JOY 为舵机模式, VIB 仍为 TB67H450)
     * 超时 50s: 适配常开/常闭两种限位开关，超时走 FAULT/TIMEOUT 上报而非无限等待 */
    motor_pos_init(&g_motor_pos, MOTOR_POS_DEFAULT_TIMEOUT);
    motor_joy_init(&g_motor_joy, MOTOR_JOY_DEFAULT_TIMEOUT);
    motor_vib_init(&g_motor_vib, vib_set_in1, vib_set_in2, MOTOR_VIB_DEFAULT_DURATION);

    /* 1a. 从 Flash 加载 POS/JOY/VIB 持久化参数并覆盖默认值 */
    {
        uint16_t load_pos_timeout_s;
        uint16_t load_joy_timeout_s;
        uint16_t load_vib_duration_ms;
        uint16_t tmp_speed, tmp_current, tmp_dir;
        uint32_t tmp_rev;
        uint16_t tmp_ch0_dir, tmp_ch0_speed, tmp_ch0_current;
        uint16_t tmp_pos_to, tmp_zero_to;

        if (motor_config_load_all(&tmp_speed, &tmp_current, &tmp_rev,
                                  &tmp_dir, &tmp_ch0_dir,
                                  &tmp_ch0_speed, &tmp_ch0_current,
                                  &tmp_pos_to, &tmp_zero_to,
                                  &load_pos_timeout_s, &load_joy_timeout_s,
                                  &load_vib_duration_ms)) {
            motor_pos_set_timeout_ms(&g_motor_pos, load_pos_timeout_s * 1000U);
            motor_joy_set_timeout_ms(&g_motor_joy, load_joy_timeout_s * 1000U);
            /* CHG-031: VIB 时长已按毫秒持久化, 不再乘 1000 */
            motor_vib_set_duration(&g_motor_vib, load_vib_duration_ms);
        }
    }

    /* 2. 私有变量初始状态 */
    g_pending_cmd_id    = 0U;
    g_pending_cmd_seq   = 0U;
    g_notify_pending    = 0U;
    g_prev_state        = (uint8_t)MOTOR_POS_IDLE;

    g_joy_pending_cmd_id = 0U;
    g_joy_pending_cmd_seq = 0U;
    g_joy_notify_pending = 0U;
    g_joy_prev_state     = (uint8_t)MOTOR_JOY_IDLE;

    g_vib_pending_cmd_id = 0U;
    g_vib_notify_pending = 0U;
    g_vib_prev_state     = (uint8_t)MOTOR_VIB_IDLE;

    /* 3. 创建 FreeRTOS 任务 */
    status = xTaskCreate((TaskFunction_t)task_motor_ctrl_run,
                         "Task_MotorCtrl",
                         TASK_STACK_MOTOR_CTRL,
                         NULL,
                         TASK_PRIO_MOTOR_CTRL,
                         NULL);
    if (status != pdPASS) {
        return pdFAIL;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        启动 POS 电机往返序列（用于 0x50 测试指令）
*    @param        cmd_id      关联的指令ID
*    @param        round_trips 往返次数 (1 次往返 = 正转至限位1 → 反转至限位2)
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙）或参数无效，拒绝新命令
*    @note         非阻塞：函数立即返回，电机完成后自动发送完成通知帧。
*                  仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动。
*                  调用方应先回复 ACK 帧，后续由任务异步发送 COMPLETE 帧。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos(uint8_t cmd_id, uint16_t round_trips)
{
    motor_pos_state_t state;

    if (round_trips == 0U) {
        return pdFAIL;
    }

    state = g_motor_pos.state;

    /* 电机忙检查：运行中不可重复启动 */
    if ((state == MOTOR_POS_RUNNING_FORWARD)
        || (state == MOTOR_POS_RUNNING_REVERSE)) {
        return pdFAIL;
    }

    LOG_INFO("[MOTOR] pos_start: round_trips=%u", round_trips);

    /* 保存往返参数供 check_and_notify 使用 */
    g_pos_trip_total = round_trips;
    g_pos_trip_done  = 0U;
    g_pos_trip_dir   = 0U;  /* 从 forward→limit1 开始 */

    /* 启动 POS 舵机正转 (朝限位1/PE4 方向) */
    motor_pos_start_forward(&g_motor_pos);

    /* 状态已在 motor_pos_start_forward 内部设置，此处覆盖往返通知 */
    g_motor_pos.state              = MOTOR_POS_RUNNING_FORWARD;
    g_motor_pos.tick_counter       = 0U;
    g_motor_pos.limit1_db_cnt      = 0U;
    g_motor_pos.limit2_db_cnt      = 0U;

    /* 记录上下文，用于后续异步完成通知 */
    g_pending_cmd_id = cmd_id;
    g_notify_pending = 1U;
    g_prev_state     = (uint8_t)MOTOR_POS_RUNNING_FORWARD;

    return pdPASS;
}

/*************************************************************************
*    @brief        启动 POS 电机正转（定位/锁定方向）
*    @param        cmd_id 关联的指令ID
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         非阻塞：函数立即返回，电机完成后自动发送完成通知帧。
*                  仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动。
*                  调用方应先回复 ACK 帧，后续由任务异步发送 COMPLETE 帧。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos_forward(uint8_t cmd_id, uint8_t seq, uint8_t enable_notify)
{
    motor_pos_state_t state;

    state = g_motor_pos.state;

    /* 电机忙检查：运行中不可重复启动 */
    if ((state == MOTOR_POS_RUNNING_FORWARD)
        || (state == MOTOR_POS_RUNNING_REVERSE)) {
        return pdFAIL;
    }

    /* 清除往返模式 */
    g_pos_trip_total = 0U;

    LOG_INFO("[MOTOR] pos_forward start");

    motor_pos_start_forward(&g_motor_pos);

    /* 仅在 enable_notify 时记录上下文，用于后续异步完成通知 */
    if (enable_notify != 0U) {
        g_pending_cmd_id = cmd_id;
        g_pending_cmd_seq = seq;
        g_notify_pending = 1U;
        g_prev_state     = (uint8_t)MOTOR_POS_RUNNING_FORWARD;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        启动 POS 电机反转（释放/归位方向）
*    @param        cmd_id 关联的指令ID
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         非阻塞：函数立即返回，电机完成后自动发送完成通知帧。
*                  仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos_reverse(uint8_t cmd_id, uint8_t seq, uint8_t enable_notify)
{
    motor_pos_state_t state;

    state = g_motor_pos.state;

    if ((state == MOTOR_POS_RUNNING_FORWARD)
        || (state == MOTOR_POS_RUNNING_REVERSE)) {
        return pdFAIL;
    }

    /* 清除往返模式 */
    g_pos_trip_total = 0U;

    LOG_INFO("[MOTOR] pos_reverse start");

    motor_pos_start_reverse(&g_motor_pos);

    if (enable_notify != 0U) {
        g_pending_cmd_id = cmd_id;
        g_pending_cmd_seq = seq;
        g_notify_pending = 1U;
        g_prev_state     = (uint8_t)MOTOR_POS_RUNNING_REVERSE;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        停止 POS 电机（滑行停止）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         同步操作：电机立即停止并回到 IDLE 状态。
*                  清除待通知标记，不触发异步完成/异常帧。
*                  任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_stop_pos(void)
{
    motor_pos_stop(&g_motor_pos);

    /* 主动停止不需要异步完成通知 */
    g_notify_pending  = 0U;
    g_prev_state      = (uint8_t)MOTOR_POS_IDLE;
    g_pos_trip_total  = 0U;

    return pdPASS;
}

/*************************************************************************
*    @brief        POS 舵机制动（关闭 PWM 输出）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         关闭 PWM 并释放保持力矩；stop 则保持当前位置。
*                  清除待通知标记，不触发异步完成/异常帧。
*                  任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_brake_pos(void)
{
    motor_pos_brake(&g_motor_pos);

    g_notify_pending = 0U;
    g_prev_state     = (uint8_t)MOTOR_POS_IDLE;
    g_pos_trip_total = 0U;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取当前 POS 电机运行状态
*    @param        None
*    @retval       当前状态枚举值 (motor_pos_state_t)
*    @note         线程安全（仅读取结构体成员），可在任意任务/ISR 中调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_pos_state_t motor_ctrl_get_pos_state(void)
{
    return motor_pos_get_state(&g_motor_pos);
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        POS 电机控制任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         使用 vTaskDelayUntil 保证严格的 10ms 周期。
*                  每个周期依次执行：
*                  1. motor_pos_poll() → POS 电机状态机更新
*                     （内部完成限位消抖、超时保护、双限位故障检测）
*                  2. limit_switch_poll() → 全局 8 路传感器消抖更新
*                  3. motor_ctrl_check_and_notify() → 检测状态变更并异步上报
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_motor_ctrl_run(void *pvParameters)
{
    uint16_t cycle = 0U;

    (void)pvParameters;

    /* ===================================================================
     * 系统上电归位序列
     *
     * 在进入常规 10ms 巡检循环前，依次将 POS 和 JOY 电机驱动至各自的
     * 固定延时 2 秒完成每个动作，不依赖限位输入。
     *
     * 顺序：先 POS 正转 2 秒，再 JOY 正转 2 秒。
     * =================================================================== */
    g_homing_step = HOMING_INIT;

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(TASK_MOTOR_CTRL_PERIOD_MS));

        /* 更新全局限位开关消抖状态 */
        limit_switch_poll();
        /* PC2/Joy LIMIT1 无 EXTI，启动归位前也保持 10 ms 轮询采样。 */
        motor_joy_poll(&g_motor_joy);

        switch (g_homing_step) {
        case HOMING_INIT:
            /* 启动 POS 正转，固定运行 2 秒 */
            motor_pos_start_forward(&g_motor_pos);
            g_homing_step = HOMING_POS_LIMIT1;
            LOG_INFO("[HOMING] POS forward timed start (2s)");
            break;

        case HOMING_POS_LIMIT1:
            /* 巡检 POS 固定延时状态机 */
            motor_pos_poll(&g_motor_pos);

            if (g_motor_pos.state == MOTOR_POS_DONE) {
                /* POS 延时完成 → 停止并回到 IDLE */
                motor_pos_stop(&g_motor_pos);
                LOG_INFO("[HOMING] POS 2s elapsed");

                /* 启动 JOY 单程正转 2 秒 */
                motor_joy_forward_to_limit(&g_motor_joy, MOTOR_JOY_DEFAULT_TIMEOUT);
                g_homing_step = HOMING_JOY_LIMIT1;

            } else if ((g_motor_pos.state == MOTOR_POS_TIMEOUT)
                    || (g_motor_pos.state == MOTOR_POS_FAULT)) {
                /* POS 超时或限位异常 */
                LOG_INFO("[HOMING] POS failed: state=%d",
                         (int)g_motor_pos.state);
                g_homing_step = HOMING_FAULT;
            } else if (g_motor_pos.state == MOTOR_POS_IDLE) {
                /* POS 被外部停止（stop/brake），归零失败 */
                LOG_INFO("[HOMING] POS externally stopped (IDLE), homing fault");
                g_homing_step = HOMING_FAULT;
            }
            break;

        case HOMING_JOY_LIMIT1:
            if (g_motor_joy.state == MOTOR_JOY_DONE) {
                motor_joy_stop(&g_motor_joy);
                LOG_INFO("[HOMING] JOY 2s elapsed, homing complete");
                g_homing_step = HOMING_DONE;

            } else if ((g_motor_joy.state == MOTOR_JOY_TIMEOUT)
                    || (g_motor_joy.state == MOTOR_JOY_FAULT)) {
                motor_joy_brake(&g_motor_joy);
                LOG_INFO("[HOMING] JOY LIMIT1 failed: state=%d",
                         (int)g_motor_joy.state);
                g_homing_step = HOMING_FAULT;
            } else if (g_motor_joy.state == MOTOR_JOY_IDLE) {
                /* JOY 被外部停止（stop/brake），归零失败 */
                motor_joy_brake(&g_motor_joy);
                LOG_INFO("[HOMING] JOY externally stopped (IDLE), homing fault");
                g_homing_step = HOMING_FAULT;
            }
            break;

        case HOMING_DONE:
        case HOMING_FAULT:
        default:
            break;
        }

        /* 归位完成或失败 → 跳出，进入常规主循环 */
        if ((g_homing_step == HOMING_DONE) || (g_homing_step == HOMING_FAULT)) {
            break;
        }
    }

    /* ===================================================================
     * 常规 10ms 巡检循环
     * =================================================================== */
    for (;;) {
        /* 绝对延迟: 无论本次循环耗时多久，保证让出 CPU 给空闲任务 */
        vTaskDelay(pdMS_TO_TICKS(TASK_MOTOR_CTRL_PERIOD_MS));
        cycle++;

        /* 1. 巡检 POS 电机状态机 */
        motor_pos_poll(&g_motor_pos);

        /* 2. 巡检 JOY 电机状态机 */
        motor_joy_poll(&g_motor_joy);

        /* 3. 巡检 VIB 电机状态机 */
        motor_vib_poll(&g_motor_vib);

        /* 4. 巡检全局限位开关模块 */
        limit_switch_poll();

        /* 5. 检测状态变更并异步上报通知帧 */
        motor_ctrl_check_and_notify();
        motor_ctrl_check_joy_notify();
        motor_ctrl_check_vib_notify();

        /* 6. 巡检 ZDT CH0 转盘电机 MODBUS 状态 */
        modbus_zdt_poll(&g_cmd_zdt_rotary);
        bsp_iwdg_feed();
        motor_ctrl_check_zdt0_notify();
        /* 📌 2026-11-12 乙方案：CH1 异步通知巡检紧跟 CH0 通知之后
         *    （A6 批曾整函数删除，本批以共享缓冲方式恢复，不新增 RAM）。
         * ⚠️ 现状未变（本批未授权改驱动调用面）：本循环仍不调用
         *    modbus_zdt_poll(&g_cmd_zdt_wrap)，因此 modbus_zdt.c 中 CH1 的
         *    「连续 3 次读到 0 转速 → DONE」分支当前不可达，本通知函数实际
         *    只能看到 BUSY→IDLE（default 分支，不组帧）。是否让 CH1 真正产出
         *    COMPLETE/EXCEPTION 帧由 PM 裁定，本批不自行改语义。 */
        motor_ctrl_check_zdt1_notify();
        /* 黑块检测状态机暂时停用。 */
        /* task_waste_black_monitor_poll(); */
        bsp_iwdg_feed();

        /*
         * 7. 巡检 ZDT CH1 废针包裹电机 MODBUS 状态
         * 每 10 周期 (100ms) 非阻塞读取电流+转速+位置
         * 仅在电机运行时读取，避免与 0x12 命令并发访问 g_modbus_zdt1
         */
    }
}

/*************************************************************************
*    @brief        检测电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         状态变更通知规则：
*                  DONE    → 发送 COMPLETE 帧（目标 TARGET_IPC, 无数据区）
*                  TIMEOUT → 发送 ERROR 帧（异常码 ERR_POS_TIMEOUT=0x06）
*                  FAULT   → 发送 ERROR 帧（异常码 ERR_UNKNOWN=0x00）
*                  仅在 g_notify_pending==1 且状态发生变化时上报一次。
*                  通知帧经 rs485_tx_send() 入队，由 task_rs485_tx 串行化发送。
*                  目标固定为 0x01(IPC)。多任务竞态已通过 TX 队列消除。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void motor_ctrl_check_and_notify(void)
{
    uint8_t            current_state;
    uint16_t           resp_len;
    /* ~~static uint8_t resp_buf[FRAME_BUF_SIZE];（原注：static 避免栈溢出）~~
       📌 2026-11-12 乙方案：改用文件级共享缓冲 g_notify_frame_buf，净 RAM −3072 B */

    /* 无待通知的异步操作，直接返回 */
    if (g_notify_pending == 0U) {
        return;
    }

    current_state = (uint8_t)g_motor_pos.state;

    /* 状态未变更，无需上报 */
    if (current_state == g_prev_state) {
        return;
    }

    /* 状态已变更，更新跟踪值并清除待通知标记 */
    g_prev_state     = current_state;
    g_notify_pending = 0U;

    switch (current_state) {
    case (uint8_t)MOTOR_POS_DONE:
        /* 单次模式 or 往返模式？ */
        if (g_pos_trip_total > 0U) {
            /* 往返模式: 根据当前方向决定下一步 */
            if (g_pos_trip_dir == 0U) {
                /* forward→limit1 完成, 启动 reverse→limit2 */
                LOG_INFO("[MOTOR] trip forward done, starting reverse");
                motor_pos_start_reverse(&g_motor_pos);
                g_pos_trip_dir   = 1U;
                g_notify_pending = 1U;
                g_prev_state     = (uint8_t)MOTOR_POS_RUNNING_REVERSE;
            } else {
                /* reverse→limit2 完成, 一次往返结束 */
                g_pos_trip_done++;
                LOG_INFO("[MOTOR] trip %u/%u done",
                         (unsigned int)g_pos_trip_done, (unsigned int)g_pos_trip_total);
                if (g_pos_trip_done >= g_pos_trip_total) {
                    /* 全部往返完成 → 发送通知帧 */
                    LOG_INFO("[MOTOR] all trips completed");
                    g_pos_trip_total = 0U;
                    resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                                    g_pending_cmd_id, g_pending_cmd_seq,
                                                    NULL, 0U);
                    if (resp_len > 0U) {
                        (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
                    }
                } else {
                    /* 还有剩余往返, 启动下一轮 forward */
                    LOG_INFO("[MOTOR] starting next trip forward");
                    motor_pos_start_forward(&g_motor_pos);
                    g_pos_trip_dir   = 0U;
                    g_notify_pending = 1U;
                    g_prev_state     = (uint8_t)MOTOR_POS_RUNNING_FORWARD;
                }
            }
        } else {
            /* 单次模式: 直接发送完成通知 */
            resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                            g_pending_cmd_id, g_pending_cmd_seq,
                                            NULL, 0U);
            if (resp_len > 0U) {
                (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
            }
        }
        break;

    case (uint8_t)MOTOR_POS_TIMEOUT:
        g_pos_trip_total = 0U;
        /* 电机超时 → 发送异常通知帧 */
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_pending_cmd_id, g_pending_cmd_seq,
                                         EXC_INTERNAL_UNKNOWN, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;

    case (uint8_t)MOTOR_POS_FAULT:
        g_pos_trip_total = 0U;
        /* 电机故障 → 发送异常通知帧 */
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_pending_cmd_id, g_pending_cmd_seq,
                                         EXC_INTERNAL_UNKNOWN, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;

    default:
        /* IDLE / RUNNING_FORWARD / RUNNING_REVERSE 不触发通知 */
        break;
    }
}

/* ======== JOY 电机控制 API 实现 ======== */

/*************************************************************************
*    @brief        启动 JOY 针迹电机往返序列
**************************************************************************
*/
BaseType_t motor_ctrl_start_joy(uint8_t cmd_id, uint8_t seq, uint16_t round_trips)
{
    motor_joy_state_t state;

    if (round_trips == 0U) {
        return pdFAIL;
    }

    state = g_motor_joy.state;

    /* 电机忙检查 */
    if ((state == MOTOR_JOY_RUNNING_FORWARD)
        || (state == MOTOR_JOY_RUNNING_REVERSE)) {
        return pdFAIL;
    }

    motor_joy_start(&g_motor_joy, round_trips);

    g_joy_pending_cmd_id = cmd_id;
    g_joy_pending_cmd_seq = seq;
    g_joy_notify_pending = 1U;
    g_joy_prev_state     = (uint8_t)MOTOR_JOY_RUNNING_FORWARD;

    return pdPASS;
}

/*************************************************************************
*    @brief        停止 JOY 电机
**************************************************************************
*/
BaseType_t motor_ctrl_stop_joy(void)
{
    motor_joy_stop(&g_motor_joy);

    g_joy_notify_pending = 0U;
    g_joy_prev_state     = (uint8_t)MOTOR_JOY_IDLE;

    return pdPASS;
}

/*************************************************************************
*    @brief        JOY 电机制动
**************************************************************************
*/
BaseType_t motor_ctrl_brake_joy(void)
{
    motor_joy_brake(&g_motor_joy);

    g_joy_notify_pending = 0U;
    g_joy_prev_state     = (uint8_t)MOTOR_JOY_IDLE;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取 JOY 电机状态
**************************************************************************
*/
motor_joy_state_t motor_ctrl_get_joy_state(void)
{
    return motor_joy_get_state(&g_motor_joy);
}

/* ======== VIB 电机控制 API 实现 ======== */

/*************************************************************************
*    @brief        启动 VIB 振动电机
**************************************************************************
*/
BaseType_t motor_ctrl_start_vib(uint8_t cmd_id, uint16_t duration_ms)
{
    motor_vib_state_t state;

    (void)cmd_id;

    state = g_motor_vib.state;

    if (state == MOTOR_VIB_RUNNING) {
        return pdFAIL;
    }

    /* 设置振动时长 (0 表示持续运行直到主动停止) */
    if (duration_ms > 0U) {
        motor_vib_set_duration(&g_motor_vib, duration_ms);
    }

    motor_vib_start(&g_motor_vib);

    return pdPASS;
}

/*************************************************************************
*    @brief        停止 VIB 电机
**************************************************************************
*/
BaseType_t motor_ctrl_stop_vib(void)
{
    motor_vib_stop(&g_motor_vib);

    return pdPASS;
}

/*************************************************************************
*    @brief        VIB 电机制动
**************************************************************************
*/
BaseType_t motor_ctrl_brake_vib(void)
{
    motor_vib_brake(&g_motor_vib);

    return pdPASS;
}

/*************************************************************************
*    @brief        获取 VIB 电机状态
**************************************************************************
*/
motor_vib_state_t motor_ctrl_get_vib_state(void)
{
    return motor_vib_get_state(&g_motor_vib);
}

/* ======== ZDT 异步通知追踪 API ======== */

/*************************************************************************
*    @brief        设置 ZDT CH0 转盘电机异步通知待发送
*    @param        cmd_id 关联的指令ID
*    @retval       None
*    @note         由 cmd_handler_motor_ctrl 在 modbus_zdt_rotary_goto 成功后调用。
*                  task_motor_ctrl 的 10ms 巡检会在状态变更时自动发送 D1/A1 帧。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void motor_ctrl_set_zdt0_pending(uint8_t cmd_id, uint8_t seq)
{
    g_zdt0_pending_cmd_id = cmd_id;
    g_zdt0_pending_cmd_seq = seq;
    g_zdt0_notify_pending = 1U;
    g_zdt0_prev_state     = (uint8_t)MODBUS_ZDT_BUSY;
}

/*************************************************************************
*    @brief        设置 ZDT CH1 废针包裹电机异步通知待发送
*    @param        cmd_id 关联的指令ID
*    @param        seq    序列号 SS（用于异步通知帧原样返回）
*    @retval       None
*    @note         由 cmd_handler_return_needle_ctrl 在 modbus_zdt_waste_wrap_start 成功后调用。
*                  task_motor_ctrl 的 10ms 巡检会在状态变更时自动发送 D1/A1 帧。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/06/22 BUGFIX: 新增 seq 参数，异步通知使用独立缓存的 seq
**************************************************************************
*/
void motor_ctrl_set_zdt1_pending(uint8_t cmd_id, uint8_t seq)
{
    g_zdt1_pending_cmd_id = cmd_id;
    g_zdt1_pending_cmd_seq = seq;
    g_zdt1_notify_pending = 1U;
    g_zdt1_prev_state     = (uint8_t)MODBUS_ZDT_BUSY;
}

void motor_ctrl_set_vib_pending(uint8_t cmd_id, uint8_t seq)
{
    g_vib_pending_cmd_id = cmd_id;
    g_vib_pending_cmd_seq = seq;
    g_vib_notify_pending = 1U;
    g_vib_prev_state     = (uint8_t)MOTOR_VIB_RUNNING;
}

/* ======== JOY/VIB 异步通知检查 ======== */

/*************************************************************************
*    @brief        检测 JOY 电机状态变更并发送异步通知帧
**************************************************************************
*/
static void motor_ctrl_check_joy_notify(void)
{
    uint8_t  current_state;
    uint16_t resp_len;
    /* ~~static uint8_t resp_buf[FRAME_BUF_SIZE];（原注：static 避免栈溢出）~~
       📌 2026-11-12 乙方案：改用文件级共享缓冲 g_notify_frame_buf */

    if (g_joy_notify_pending == 0U) {
        return;
    }

    current_state = (uint8_t)g_motor_joy.state;

    if (current_state == g_joy_prev_state) {
        return;
    }

    switch (current_state) {
    case (uint8_t)MOTOR_JOY_DONE:
        g_joy_prev_state     = current_state;
        g_joy_notify_pending = 0U;
        resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                        g_joy_pending_cmd_id, g_joy_pending_cmd_seq,
                                        NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;

    case (uint8_t)MOTOR_JOY_TIMEOUT:
        g_joy_prev_state     = current_state;
        g_joy_notify_pending = 0U;
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_joy_pending_cmd_id, g_joy_pending_cmd_seq,
                                         EXC_INTERNAL_UNKNOWN, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;

    case (uint8_t)MOTOR_JOY_FAULT:
        g_joy_prev_state     = current_state;
        g_joy_notify_pending = 0U;
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_joy_pending_cmd_id, g_joy_pending_cmd_seq,
                                         EXC_INTERNAL_UNKNOWN, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;

    default:
        /* 中间状态 (FWD→REV / REV→FWD): 只更新 prev, 保持 pending */
        g_joy_prev_state = current_state;
        break;
    }
}

/*************************************************************************
*    @brief        检测 VIB 电机状态变更并发送异步通知帧
**************************************************************************
*/
static void motor_ctrl_check_vib_notify(void)
{
    uint8_t  current_state;
    uint16_t resp_len;
    /* ~~static uint8_t resp_buf[FRAME_BUF_SIZE];（原注：static 避免栈溢出）~~
       📌 2026-11-12 乙方案：改用文件级共享缓冲 g_notify_frame_buf */

    if (g_vib_notify_pending == 0U) {
        return;
    }

    current_state = (uint8_t)g_motor_vib.state;
    if (current_state == g_vib_prev_state) {
        return;
    }

    g_vib_prev_state     = current_state;
    g_vib_notify_pending = 0U;

    if (current_state == (uint8_t)MOTOR_VIB_DONE) {
        resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                        g_vib_pending_cmd_id, g_vib_pending_cmd_seq,
                                        NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
    }
}

/* ======== ZDT 异步通知检查 ======== */

/*************************************************************************
*    @brief        检测 ZDT CH0 转盘电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_zdt0_notify_pending == 1 且状态发生变更时上报。
*                  DONE → COMPLETE 帧, FAULT → ERROR 帧 (ERR_MOTOR_TIMEOUT)
*                  通知帧经 rs485_tx_send() 入队，由 task_rs485_tx 串行化发送。
*                  目标固定为 TARGET_IPC。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
static void motor_ctrl_check_zdt0_notify(void)
{
    uint8_t  current_state;
    uint8_t  err_code;
    uint16_t resp_len;
    /* ~~static uint8_t resp_buf[FRAME_BUF_SIZE];（原注：static 避免栈溢出）~~
       📌 2026-11-12 乙方案：改用文件级共享缓冲 g_notify_frame_buf */

    if (g_zdt0_notify_pending == 0U) {
        return;
    }

    current_state = (uint8_t)g_cmd_zdt_rotary.state;
    if (current_state == g_zdt0_prev_state) {
        return;
    }

    g_zdt0_prev_state     = current_state;
    g_zdt0_notify_pending = 0U;

    switch (current_state) {
    case (uint8_t)MODBUS_ZDT_DONE:
        resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                        g_zdt0_pending_cmd_id, g_zdt0_pending_cmd_seq,
                                        NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;
    case (uint8_t)MODBUS_ZDT_FAULT:
        /* CHG-033: 回零超时与定位超时统一上报 E003 转盘定位超时
         * (原回零超时上报 E009, 该码已从协议表释放, 对应宏亦已删除)
         * ch0_timeout_reason 不再参与码值选择, 仅由 modbus_zdt.c 用于区分日志措辞 */
        err_code = EXC_ROTARY_TIMEOUT;
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_zdt0_pending_cmd_id, g_zdt0_pending_cmd_seq,
                                         err_code, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;
    default:
        break;
    }
}

/*************************************************************************
*    @brief        检测 ZDT CH1 废针包裹电机状态变更并发送异步通知帧
*    @param        None
*    @retval       None
*    @note         仅在 g_zdt1_notify_pending == 1 且状态发生变更时上报一次。
*                  DONE  → COMPLETE 帧；FAULT → EXCEPTION 帧，异常码取
*                  EXC_WASTE_TIMEOUT (0x05 废针包裹超时)。
*                  ⚠️ 异常码口径偏离 CH0 模板，待 PM 确认：CH0 用
*                  EXC_ROTARY_TIMEOUT (E003 转盘定位超时)，本函数用 E005。
*                  理由：E003 语义专指「转盘定位」，套到废针包裹电机属误标；
*                  E005 是 proto_types.h 中既有的「废针包裹超时」码，全树
*                  此前无人引用，正是为此通道预留。两码均为既有定义，
*                  本批未新增、未改任何异常码定义。
*                  帧用共享缓冲 g_notify_frame_buf 组装后交 rs485_tx_send()
*                  入队，绝不使用函数内静态 1024 B 缓冲。
*                  📌 A6 批曾删除，本批按用户裁定「乙方案」以共享缓冲方式恢复，
*                  净 RAM 较 A6 前减少 3072 B（4×1024 → 1×1024）。
*                  ⚠️ 现状提示（本批未改任何驱动/调用面，仅记录事实）：全树未对
*                  g_cmd_zdt_wrap 调用 modbus_zdt_poll()，故 CH1 的
*                  BUSY→DONE 迁移当前不可达，COMPLETE 帧实际发不出去；
*                  可观测迁移只剩 BUSY→IDLE（各停机出口，本函数 default 分支
*                  不组帧）与 start 失败时的 FAULT（该路径在调用方注册 pending
*                  之前就已 return，本函数看不到）。是否让 CH1 真正上报由 PM
*                  裁定，本批不自行改状态迁移语义。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static void motor_ctrl_check_zdt1_notify(void)
{
    uint8_t  current_state;
    uint16_t resp_len;

    if (g_zdt1_notify_pending == 0U) {
        return;
    }

    current_state = (uint8_t)g_cmd_zdt_wrap.state;
    if (current_state == g_zdt1_prev_state) {
        return;
    }

    g_zdt1_prev_state     = current_state;
    g_zdt1_notify_pending = 0U;

    switch (current_state) {
    case (uint8_t)MODBUS_ZDT_DONE:
        resp_len = frame_build_complete(g_notify_frame_buf, FRAME_BUF_SIZE,
                                        g_zdt1_pending_cmd_id, g_zdt1_pending_cmd_seq,
                                        NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;
    case (uint8_t)MODBUS_ZDT_FAULT:
        resp_len = frame_build_exception(g_notify_frame_buf, FRAME_BUF_SIZE,
                                         g_zdt1_pending_cmd_id, g_zdt1_pending_cmd_seq,
                                         EXC_WASTE_TIMEOUT, NULL, 0U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(g_notify_frame_buf, (uint16_t)resp_len);
        }
        break;
    default:
        break;
    }
}

/* ======== GPIO 回调函数 ======== */

/* ======== VIB GPIO 回调函数 ======== */

/*************************************************************************
*    @brief        VIB 电机 IN1 (PC4) GPIO 设置回调
**************************************************************************
*/
static void vib_set_in1(uint8_t level)
{
    if (level != 0U) {
        gpio_bit_set(BSP_VIB_IN1_PORT, BSP_VIB_IN1_PIN);
    } else {
        gpio_bit_reset(BSP_VIB_IN1_PORT, BSP_VIB_IN1_PIN);
    }
}

/*************************************************************************
*    @brief        VIB 电机 IN2 (PC5) GPIO 设置回调
**************************************************************************
*/
static void vib_set_in2(uint8_t level)
{
    if (level != 0U) {
        gpio_bit_set(BSP_VIB_IN2_PORT, BSP_VIB_IN2_PIN);
    } else {
        gpio_bit_reset(BSP_VIB_IN2_PORT, BSP_VIB_IN2_PIN);
    }
}
