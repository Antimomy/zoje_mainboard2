/*************************************************************************
*    @file        task_autonomous.c
*    @brief       领针出针自治流程任务实现
*    @note        实现 CMD_LEAD_NEEDLE (0x16) 的自治状态机：
*                 转盘定位 → 偏移对准 → POS 锁定 → VIB 振动 → JOY 拨杆 → 落针检测
*                 → (循环至目标数量) → POS 释放
*                包含卡针重试逻辑 (最多 2 次)。
*                每个阶段有"首次进入"标记，避免重复启动。
*    @author      Antimomy
*    @date        2026/05/31
**************************************************************************
*/

#include "task_autonomous.h"

#include "bsp_exti.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "task_rs485_tx.h"
#include "frame_builder.h"
#include "modbus_zdt.h"
#include "proto_types.h"
#include "task_motor_ctrl.h"
#include "task_sensor.h"
#include "limit_switch.h"
#include "motor_joy.h"
#include "sensor_input.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stddef.h>

/* ======== 私有常量定义 ======== */

/** 完成/异常帧重复发送次数 (1=只发一次, IPC端有ACK重试) */
#define AUTON_FINAL_NOTIFY_REPEAT       5U

/** 完成/异常帧重复发送间隔 (ms) */
#define AUTON_FINAL_NOTIFY_INTERVAL_MS  81U

/* ======== 黑块停车时间参数 (CHG-051 §4.4 / §4.6 LOG-03) ========
 * 三个参数都必须是单一宏、集中在此处（LOG-03），禁止在函数体内写字面量。 */

/** T-SEARCH：进入 WAIT_BLOCK_1 起算的搜索超时 (ms)，§4.4 Q17「转 10s 超时」 */
#define BLK_T_SEARCH_MS                 60000U

/** T-SETTLE：发出停止后等待驱动器停稳的上限 (ms)，§4.4 遗留④ */
#define BLK_T_SETTLE_MS                 1000U

/** T-MINGAP：第 2 次窗口距第 1 次结束的最小间隔 (ms)，§4.4 遗留⑥ / LOG-03
 *  「先用 500ms」= 暂定值，可现场调；改此宏即调参，不得散落到函数体 */
#define BLK_T_MINGAP_MS                 500U

/** EMM 0xFE 停止帧没有 ACK，按固定间隔重复发送 3 次 */
#define BLK_STOP_RETRY_COUNT            3U
#define BLK_STOP_RETRY_INTERVAL_MS      100U

/* ======== 私有枚举定义 ======== */

/*************************************************************************
*    @brief        自治流程阶段枚举
**************************************************************************
*/
typedef enum {
    AUTONOMOUS_STAGE_IDLE           = 0,  /* 空闲，等待启动 */
    AUTONOMOUS_STAGE_PREHOME        = 1,  /* 保留编号的旧阶段，不再参与新流程 */
    AUTONOMOUS_STAGE_ZDT_GOTO       = 2,  /* ZDT 转盘定位中 */
    AUTONOMOUS_STAGE_ZDT_OFFSET     = 3,  /* ZDT 偏移对准中 */
    AUTONOMOUS_STAGE_POS_LOCK       = 4,  /* POS 定位锁紧中 */
    AUTONOMOUS_STAGE_VIB_VIBRATE    = 5,  /* VIB 振动中 */
    AUTONOMOUS_STAGE_JOY_RUN        = 6,  /* JOY 拨杆运行中 */
    AUTONOMOUS_STAGE_NEEDLE_DETECT  = 7,  /* 等待落针检测 */
    AUTONOMOUS_STAGE_POS_RELEASE    = 8,  /* POS 释放中 */
    AUTONOMOUS_STAGE_COMPLETE       = 9,  /* 流程完成 */
    AUTONOMOUS_STAGE_ERROR          = 10  /* 流程异常 */
} autonomous_stage_t;

/*************************************************************************
*    @brief        黑块双脉宽停车状态机 (CHG-051 §4.3 STOP-BLACK)
*    @note          IDLE → WAIT_BLOCK_1 → WAIT_GAP → (COMPARE 瞬时) → STOP_CH1
*                   → SETTLE → IDLE；旁路 EXIT-TIMEOUT / EXIT-MISMATCH 均由
*                   统一出口函数 blk_exit_to_idle() 回 IDLE。
*                   宽度测量不在本状态机内做，而由 EXTI4 ISR 在边沿时刻完成
*                   （§4.2 D-2），本状态机只消费 bsp_exti_black_mark_take_window()。
**************************************************************************
*/
typedef enum {
    BLK_STATE_IDLE         = 0,  /* 未进入黑块模式 */
    BLK_STATE_WAIT_BLOCK_1 = 1,  /* 等第 1 个完整窗口，起点 T-SEARCH */
    BLK_STATE_WAIT_GAP     = 2,  /* 等第 2 个窗口，且距第 1 次结束 ≥ T-MINGAP */
    BLK_STATE_STOP_CH1     = 3,  /* 发 0xFE 停止帧（瞬时态） */
    BLK_STATE_SETTLE       = 4   /* 等驱动器停稳，上限 T-SETTLE */
} blk_state_t;

/* ======== 私有变量 ======== */

/** ZDT #1 转盘电机实例 */
modbus_zdt_t g_autonomous_zdt;

/** 是否已初始化 */
static uint8_t g_autonomous_initialized = 0U;

/* ---- 任务上下文 ---- */

/** 当前指令ID */
static uint8_t g_active_cmd_id = 0U;

/** 当前指令的序列号（独立缓存，避免 g_cmd_active_seq 全局变量被后续命令覆盖） */
static uint8_t g_active_cmd_seq = 0U;

/** 目标针盒编号 (0-based, 0=零位, 范围 0~34) */
static uint16_t g_target_box = 0U;

/** 目标出针数量 */
static uint16_t g_needle_count = 0U;

/** 已出针计数 */
static uint16_t g_needle_done = 0U;

/** 上一次完成时的实际出针数（空闲查询时保留） */
static uint16_t g_last_needle_count = 0U;

/** 落针检测锁存标志（锁存优先，避免瞬时信号丢失） */
static uint8_t g_needle_detected_latched = 0U;

/** 出针老化模式：跳过落针检测阶段 */
uint8_t g_aging_skip_needle_detect = 0U;

/** 当前阶段 */
static autonomous_stage_t g_stage = AUTONOMOUS_STAGE_IDLE;

/**
 * 当前阶段首次进入标记
 * @note 1 = 刚进入当前阶段（需执行启动操作），0 = 已启动（等待完成）
 */
static uint8_t g_phase_entry = 0U;

/** 卡针重试计数 (当前轮次) */
static uint8_t g_jam_retry = 0U;

/** 落针检测超时计数器 (tick 数) */
static uint16_t g_drop_detect_timer = 0U;

/** JOY 运行中是否已提前检测到落针 (0=未提前掉落, 1=已提前掉落) */
static uint8_t g_needle_dropped_early = 0U;

/** 触发 ERROR 的阶段编号（0=无错误） */
static uint8_t g_error_stage = 0U;

/* ---- 黑块双脉宽停车 (CHG-051 §6.2 R-2/R-3/R-6/R-7，预算内静态量) ---- */

/** 状态机当前态 (R-2, 1 B) */
static blk_state_t g_blk_state = BLK_STATE_IDLE;

/** 第 1 次黑块宽度 (R-3, 2 B)，单位 ms */
static uint16_t g_blk_w1_ms = 0U;

/** 进入 WAIT_BLOCK_1 的时刻 (R-6, 4 B)，T-SEARCH 计时基准，单位 tick(1 ms) */
static uint32_t g_blk_t_search_ms = 0U;

/** 发出停止帧的时刻 (R-7, 4 B)，T-SETTLE 计时基准，单位 tick(1 ms) */
static uint32_t g_blk_t_stop_ms = 0U;
static uint8_t g_blk_stop_retries_left = 0U;
static uint8_t g_blk_stop_to_settle = 0U;

/* ======== 私有函数声明 ======== */

static void task_autonomous_run(void *pvParameters);
static void autonomous_handle_zdt_goto(void);
static void autonomous_handle_prehome(void);
static void autonomous_handle_zdt_offset(void);
static void autonomous_handle_pos_lock(void);
static void autonomous_handle_vib(void);
static void autonomous_handle_joy(void);
static void autonomous_handle_needle_detect(void);
static void autonomous_handle_pos_release(void);
static void autonomous_send_final_notify(uint8_t is_error);
static uint16_t autonomous_take_needle_events(void);
static uint16_t autonomous_record_needle_events(void);

void task_waste_black_monitor_start(void);
void task_waste_black_monitor_poll(void);
static void blk_exit_to_idle(const char *reason, uint8_t send_stop);

/*************************************************************************
*    @brief        进入新阶段并标记首次进入
*    @param        new_stage 目标阶段
*    @retval       None
*    @note         设置 g_stage 和 g_phase_entry = 1
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static void autonomous_enter_stage(autonomous_stage_t new_stage);

/* ======== 公有函数实现 ======== */

BaseType_t task_autonomous_init(void)
{
    BaseType_t status;

    /* 初始化 ZDT 转盘电机 (CH0, 默认地址 0x01) */
    if (modbus_zdt_init(&g_autonomous_zdt, MODBUS_ZDT_CH0,
                        MODBUS_ZDT_DEFAULT_ADDR) != pdPASS) {
        //LOG_ERROR("[AUTO] init failed: ZDT init error");
        return pdFAIL;
    }

    /* 初始化任务上下文 */
    g_active_cmd_id     = 0U;
    g_active_cmd_seq    = 0U;
    g_target_box        = 0U;
    g_needle_count      = 0U;
    g_needle_done       = 0U;
    g_stage             = AUTONOMOUS_STAGE_IDLE;
    g_phase_entry       = 0U;
    g_jam_retry         = 0U;
    g_drop_detect_timer = 0U;
    g_needle_dropped_early = 0U;
    g_error_stage          = 0U;
    g_needle_detected_latched = 0U;

    g_autonomous_initialized = 1U;

    /* 创建 FreeRTOS 任务 */
    status = xTaskCreate((TaskFunction_t)task_autonomous_run,
                         "Task_Autonomous",
                         TASK_STACK_AUTONOMOUS,
                         NULL,
                         TASK_PRIO_AUTONOMOUS,
                         NULL);
    if (status != pdPASS) {
        g_autonomous_initialized = 0U;
        //LOG_ERROR("[AUTO] init failed: xTaskCreate returned %ld", (long)status);
        return pdFAIL;
    }

    //LOG_INFO("[AUTO] init OK, task created");
    return pdPASS;
}

BaseType_t task_autonomous_start(uint8_t cmd_id, uint8_t seq, uint16_t box_num,
                                 uint16_t needle_count)
{
    if (g_autonomous_initialized == 0U) {
        //LOG_ERROR("[AUTO] start rejected: not initialized");
        return pdFAIL;
    }
    if (g_stage != AUTONOMOUS_STAGE_IDLE) {
        //LOG_WARN("[AUTO] start rejected: busy, current stage=%u", (unsigned int)g_stage);
        return pdFAIL;
    }
    /* ---- G-2 跨实例互斥 (BLK-044, CHG-048 §7 第 18 条) ----
     * 协议侧转盘实例正在定位时, CH0 转盘已被占用, 自治流程必须干净拒绝:
     * 不提前赋值 g_active_cmd_id / g_target_box / g_needle_count。
     * 本函数不组异常帧, 由调用方 cmd_dispatch.c 回落既有 EXC_INTERNAL_BUSY。 */
    if (g_cmd_zdt_rotary.state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }
    if (box_num >= MODBUS_ZDT_BOX_COUNT) {
        //LOG_ERROR("[AUTO] start rejected: box_num=%u >= %u",
        //          (unsigned int)box_num, (unsigned int)MODBUS_ZDT_BOX_COUNT);
        return pdFAIL;
    }
    if (needle_count == 0U) {
        //LOG_ERROR("[AUTO] start rejected: needle_count=0");
        return pdFAIL;
    }

    g_active_cmd_id = cmd_id;
    g_active_cmd_seq = seq;
    g_target_box    = box_num;
    g_needle_count  = needle_count;
    g_needle_done          = 0U;
    g_jam_retry            = 0U;
    g_needle_dropped_early = 0U;
    g_error_stage          = 0U;
    g_needle_detected_latched = 0U;

    //LOG_INFO("[AUTO] start OK: cmd=0x%02X box=%u count=%u",
    //         (unsigned int)cmd_id, (unsigned int)box_num, (unsigned int)needle_count);

    /* 直接进入转盘定位；POS/JOY 限位归位不再作为领针启动前置条件。 */
    autonomous_enter_stage(AUTONOMOUS_STAGE_ZDT_GOTO);

    return pdPASS;
}

uint8_t task_autonomous_is_idle(void)
{
    return (g_stage == AUTONOMOUS_STAGE_IDLE) ? 1U : 0U;
}

void task_autonomous_abort(void)
{
    bsp_exti_box_home_pair_disarm();
    bsp_exti_box_zero_event_clear();

    /* 强制退出自治流程，回到 IDLE */
    autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);

    /* CHG-051 B-6：流程被强退时若仍处于黑块模式，必须走统一出口回切 PE4。
     * 停止帧由急停流程负责，此处不重复发（send_stop = 0）。 */
}

/*************************************************************************
*    @brief        获取自治流程当前阶段
*    @param        None
*    @retval       当前阶段编号 (0=IDLE, 1=PREHOME, 2=ZDT_GOTO, ..., 9=COMPLETE, 10=ERROR)
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_stage(void)
{
    return (uint8_t)g_stage;
}

/*************************************************************************
*    @brief        获取目标针盒编号
*    @param        None
*    @retval       目标针盒编号 (0-based, 0~34)
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_target_box(void)
{
    return (uint8_t)g_target_box;
}

/*************************************************************************
*    @brief        获取目标出针总数
*    @param        None
*    @retval       目标出针总数
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_needle_count(void)
{
    return (uint8_t)g_needle_count;
}

/*************************************************************************
*    @brief        获取已完成出针数
*    @param        None
*    @retval       已完成出针数
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint16_t task_autonomous_get_needle_done(void)
{
    return g_needle_done;
}

/*************************************************************************
*    @brief        获取上一次完成时的实际出针数
*    @param        None
*    @retval       上一次完成/异常时的实际出针数
*    @note         线程安全（仅读取内部 static 变量）。
*                 系统空闲时可通过此函数获取上次忙时的完成针数。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
uint16_t task_autonomous_get_last_needle_count(void)
{
    return g_last_needle_count;
}

/*************************************************************************
*    @brief        获取触发 ERROR 的阶段编号
*    @param        None
*    @retval       触发错误的阶段编号，0=无错误
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
uint8_t task_autonomous_get_error_stage(void)
{
    return g_error_stage;
}

/*************************************************************************
*    @brief        查询落针检测状态（锁存优先，避免瞬时信号丢失）
*    @param        None
*    @retval       1 = 检测到落针, 0 = 未检测到
*    @note         先返回锁存标志 g_needle_detected_latched，
*                 若锁存无效则实时读取传感器。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
uint8_t task_autonomous_is_needle_detected(void)
{
    if (g_needle_detected_latched != 0U) {
        return 1U;
    }
    return sensor_input_is_triggered(SENSOR_INPUT_NEEDLE_DET);
}

/* ======== 私有函数实现 ======== */

static const char *g_stage_names[] = {
    "IDLE", "PREHOME", "ZDT_GOTO", "ZDT_OFFSET", "POS_LOCK",
    "VIB_VIBRATE", "JOY_RUN", "NEEDLE_DETECT",
    "POS_RELEASE", "COMPLETE", "ERROR"
};

static void autonomous_enter_stage(autonomous_stage_t new_stage)
{
    g_stage       = new_stage;
    g_phase_entry = 1U;
    if (new_stage < (autonomous_stage_t)(sizeof(g_stage_names) / sizeof(g_stage_names[0]))) {
        LOG_INFO("[AUTO] stage -> %s", g_stage_names[new_stage]);
    } else {
        LOG_INFO("[AUTO] stage -> UNKNOWN(%u)", (unsigned int)new_stage);
    }
}

static uint16_t autonomous_take_needle_events(void)
{
    uint16_t events;

    taskENTER_CRITICAL();
    events = g_needle_det_irq_count;
    g_needle_det_irq_count = 0U;
    taskEXIT_CRITICAL();

    return events;
}

static uint16_t autonomous_record_needle_events(void)
{
    uint16_t events;

    events = autonomous_take_needle_events();
    if (events == 0U) {
        return 0U;
    }

    if (events > (uint16_t)(0xFFFFU - g_needle_done)) {
        g_needle_done = 0xFFFFU;
    } else {
        g_needle_done = (uint16_t)(g_needle_done + events);
    }
    g_needle_detected_latched = 1U;
    g_jam_retry = 0U;
    LOG_INFO("[AUTO] needle drop: events=%u, total=%u",
             (unsigned int)events, (unsigned int)g_needle_done);

    return events;
}

/* ======== 黑块双脉宽停车状态机实现 (CHG-051 §4.3 / §4.4) ======== */

/*************************************************************************
*    @brief        进入黑块模式的进入点（CHG-051 §3.7 B-5）
*    @param        None
*    @retval       None
*    @note         把 EXTI4 端口源切到 PD4 并起 T-SEARCH。必须在任务上下文调用。
*                  切换后 PE4(POS 限位1) 的 EXTI 中断降级（G2-E1 已接受），
*                  但 PE4 电平仍可读，limit_switch / motor_pos_poll 的轮询不受影响。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void task_waste_black_monitor_start(void)
{
    bsp_exti_switch_to_pd4();
    bsp_exti_black_mark_clear();

    g_blk_w1_ms       = 0U;
    g_blk_t_stop_ms   = 0U;
    g_blk_t_search_ms = (uint32_t)xTaskGetTickCount();
    g_blk_stop_retries_left = 0U;
    g_blk_stop_to_settle = 0U;
    g_blk_state       = BLK_STATE_WAIT_BLOCK_1;

    LOG_INFO("[BLK] state -> WAIT_BLOCK_1 (T-SEARCH=%u ms)",
             (unsigned int)BLK_T_SEARCH_MS);
}

/*************************************************************************
*    @brief        黑块状态机统一出口（CHG-051 §3.7 B-6）
*    @param        reason    出口原因（日志用，不可为 NULL）
*    @param        send_stop 1 = 出口还需向 CH1 发 0xFE 停止帧，0 = 已由调用方停过
*    @retval       None
*    @note         🔴 任何一次 g_blk_state → IDLE 都必须经由本函数（SETTLE 结束 /
*                  EXIT-MISMATCH / EXIT-TIMEOUT / 0xF0 RESET），禁止只在 0xF0
*                  分支里写回切。
*                  顺序按 PM 裁定（架构 §4.4 P3-5）：**先回切 PE4，再发 0xFE**。
*                  bsp_exti_switch_to_pe4() 内部自带 g_exti4_owner == 0U 早退，
*                  未进过 PD4 时不会误清真实的 PE4 限位沿。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static void blk_exit_to_idle(const char *reason, uint8_t send_stop)
{
    /* ① 先回切 PE4（B-6 的唯一落点） */
    bsp_exti_switch_to_pe4();

    /* ② 停止帧没有驱动器 ACK：发送首帧后进入 STOP_CH1，后续由 10ms
     * 巡检循环每隔 100ms 重发一次，最多重发 3 次，避免在电机任务里阻塞。 */
    if (send_stop != 0U) {
        (void)modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
        bsp_exti_black_mark_clear();
        g_blk_w1_ms = 0U;
        g_blk_t_search_ms = 0U;
        g_blk_t_stop_ms = (uint32_t)xTaskGetTickCount();
        g_blk_stop_retries_left = BLK_STOP_RETRY_COUNT;
        g_blk_stop_to_settle = 0U;
        g_blk_state = BLK_STATE_STOP_CH1;
        LOG_INFO("[BLK] stop sent (%s), retries=%u interval=%u ms",
                 (reason != NULL) ? reason : "?",
                 (unsigned int)BLK_STOP_RETRY_COUNT,
                 (unsigned int)BLK_STOP_RETRY_INTERVAL_MS);
        return;
    }

    /* ③ 清本机宽度 / 时间戳 / 重发状态（§4.4 RESET 纪律） */
    bsp_exti_black_mark_clear();
    g_blk_w1_ms       = 0U;
    g_blk_t_search_ms = 0U;
    g_blk_t_stop_ms   = 0U;
    g_blk_stop_retries_left = 0U;
    g_blk_stop_to_settle = 0U;
    g_blk_state       = BLK_STATE_IDLE;

    LOG_INFO("[BLK] exit -> IDLE (%s)", (reason != NULL) ? reason : "?");
}

void task_waste_black_monitor_stop(void)
{
    if (g_blk_state != BLK_STATE_IDLE) {
        blk_exit_to_idle("WASTE-STOP", 0U);
    }
}

/*************************************************************************
*    @brief        黑块状态机周期推进（10 ms 调用一次）
*    @param        None
*    @retval       None
*    @note         CHG-051 §4.3。本函数只用 10 ms 轮询处理**超时与状态迁移**，
*                  宽度已在 ISR 边沿时刻测好（§4.2 D-2 禁止用轮询测宽度）。
*                  IDLE 时直接返回，不发停止帧、不触发回切。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void task_waste_black_monitor_poll(void)
{
    uint32_t now = (uint32_t)xTaskGetTickCount();
    uint16_t width = 0U;

    switch (g_blk_state) {
    case BLK_STATE_IDLE:
        break;

    case BLK_STATE_WAIT_BLOCK_1:
        if (bsp_exti_black_mark_take_window(&width) != 0U) {
            g_blk_w1_ms = width;
            g_blk_state = BLK_STATE_WAIT_GAP;
            /* 记第 1 次结束时刻（T-MINGAP 起点）；g_blk_t_search_ms 保持不变，
             * 因为 T-SEARCH 按 §4.4 从**进入 WAIT_BLOCK_1** 起算，不重算。 */
            g_blk_t_stop_ms = now;
            LOG_INFO("[BLK] W1=%u ms, state -> WAIT_GAP", (unsigned int)width);
        } else if ((uint32_t)(now - g_blk_t_search_ms) > (uint32_t)BLK_T_SEARCH_MS) {
            blk_exit_to_idle("EXIT-TIMEOUT", 1U);
        } else {
            /* 仍在搜索窗口内 */
        }
        break;

    case BLK_STATE_WAIT_GAP:
        /* T-MINGAP 未到之前一律不接受第 2 个窗口（§4.4 / §4.5 L3 ①）。
         * 到点后只接受第 1 个完整窗口作为 W2（§4.5 L3 ②）。
         * 起点 = 第 1 个窗口结束时刻，记在 g_blk_t_stop_ms（该量在 SETTLE
         * 之前空闲，复用可避免为 W1 结束时刻另立变量，RAM 增量 0 B）。 */
        if ((uint32_t)(now - g_blk_t_stop_ms) < (uint32_t)BLK_T_MINGAP_MS) {
            /* 节流中：清掉期间产生的窗口，不作 W2 */
            (void)bsp_exti_black_mark_take_window(NULL);
            break;
        }
        if (bsp_exti_black_mark_take_window(&width) == 0U) {
            /* 等第 2 个窗口；总时限仍按 §4.4「从进入 WAIT_BLOCK_1 起算 10 s」 */
            if ((uint32_t)(now - g_blk_t_search_ms) > (uint32_t)BLK_T_SEARCH_MS) {
                blk_exit_to_idle("EXIT-TIMEOUT", 1U);
            }
            break;
        }

        LOG_INFO("[BLK] W2=%u ms (W1=%u ms)", (unsigned int)width,
                 (unsigned int)g_blk_w1_ms);

        if (g_blk_w1_ms > width) {
            /* D-5 通过：按 PM 裁定（§4.4 P3-5）先回切 PE4，再发 0xFE，
             * 然后进 SETTLE 等驱动器停稳，计时到点由统一出口回 IDLE。 */
            bsp_exti_switch_to_pe4();
            (void)modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
            g_blk_t_stop_ms = now;
            g_blk_stop_retries_left = BLK_STOP_RETRY_COUNT;
            g_blk_stop_to_settle = 1U;
            g_blk_state     = BLK_STATE_STOP_CH1;
            LOG_INFO("[BLK] PASS (W1>W2), stop sent, retries=%u interval=%u ms",
                     (unsigned int)BLK_STOP_RETRY_COUNT,
                     (unsigned int)BLK_STOP_RETRY_INTERVAL_MS);
        } else {
            /* D-5 判据不符：发停止帧后直接退出，不进 SETTLE（§4.4 / O-9） */
            blk_exit_to_idle("EXIT-MISMATCH", 1U);
        }
        break;

    case BLK_STATE_STOP_CH1:
        if ((uint32_t)(now - g_blk_t_stop_ms) < (uint32_t)BLK_STOP_RETRY_INTERVAL_MS) {
            break;
        }
        if (g_blk_stop_retries_left > 0U) {
            (void)modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
            g_blk_stop_retries_left--;
            g_blk_t_stop_ms = now;
            LOG_INFO("[BLK] stop retry sent, remaining=%u",
                     (unsigned int)g_blk_stop_retries_left);
        } else if (g_blk_stop_to_settle != 0U) {
            g_blk_stop_to_settle = 0U;
            g_blk_t_stop_ms = now;
            g_blk_state = BLK_STATE_SETTLE;
            LOG_INFO("[BLK] stop retries complete, state -> SETTLE");
        } else {
            blk_exit_to_idle("STOP-RETRIES-DONE", 0U);
        }
        break;

    case BLK_STATE_SETTLE:
        if ((uint32_t)(now - g_blk_t_stop_ms) >= (uint32_t)BLK_T_SETTLE_MS) {
            blk_exit_to_idle("SETTLE-END", 0U);
        }
        break;

    default:
        blk_exit_to_idle("EXIT-BAD-STATE", 0U);
        break;
    }
}

/* ======== 公有函数实现 ======== */

/* ======== 任务主体 ======== */

static void task_autonomous_run(void *pvParameters)
{
    TickType_t xLastWakeTime;

    (void)pvParameters;

    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&xLastWakeTime,
                        pdMS_TO_TICKS(TASK_AUTONOMOUS_PERIOD_MS));

        bsp_iwdg_feed();

        /* 周期轮询 ZDT 状态 (用于获取到位完成信号) */
        modbus_zdt_poll(&g_autonomous_zdt);

        switch (g_stage) {
        case AUTONOMOUS_STAGE_IDLE:
            break;

        case AUTONOMOUS_STAGE_PREHOME:
            autonomous_handle_prehome();
            break;

        case AUTONOMOUS_STAGE_ZDT_GOTO:
            autonomous_handle_zdt_goto();
            break;

        case AUTONOMOUS_STAGE_ZDT_OFFSET:
            autonomous_handle_zdt_offset();
            break;

        case AUTONOMOUS_STAGE_POS_LOCK:
            autonomous_handle_pos_lock();
            break;

        case AUTONOMOUS_STAGE_VIB_VIBRATE:
            autonomous_handle_vib();
            break;

        case AUTONOMOUS_STAGE_JOY_RUN:
            autonomous_handle_joy();
            break;

        case AUTONOMOUS_STAGE_NEEDLE_DETECT:
            if (g_active_cmd_id == CMD_ID_NEEDLE_AGING) {
                /* 0x55 出针老化：跳过落针检测，直接计为完成并进释放阶段 */
                g_needle_done++;
                autonomous_enter_stage(AUTONOMOUS_STAGE_POS_RELEASE);
            } else {
                autonomous_handle_needle_detect();
            }
            break;

        case AUTONOMOUS_STAGE_POS_RELEASE:
            autonomous_handle_pos_release();
            break;

        case AUTONOMOUS_STAGE_COMPLETE:
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);  /* 先切 IDLE，再发通知 */
            autonomous_send_final_notify(0U);
            break;

        case AUTONOMOUS_STAGE_ERROR:
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);
            autonomous_send_final_notify(1U);
            break;

        default:
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);
            break;
        }
    }
}

/*************************************************************************
*    @brief        兼容处理遗留的 PREHOME 阶段
*    @note         POS/JOY 限位前置归位已取消；若仍进入此阶段则直接前往 ZDT_GOTO。
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
static void autonomous_handle_prehome(void)
{
    /* 兼容遗留阶段编号，但不再检查或驱动 POS/JOY 限位归位。 */
    LOG_INFO("[AUTO] PREHOME bypassed; POS/JOY limit homing disabled");
    autonomous_enter_stage(AUTONOMOUS_STAGE_ZDT_GOTO);
}

/*************************************************************************
*    @brief        处理 ZDT 转盘定位阶段
*    @note         首次未校准时自动先回零 (box 0)，再前往目标盒。
**************************************************************************
*/
static void autonomous_handle_zdt_goto(void)
{
    modbus_zdt_state_t zdt_state;

    /** 0=正常, 1=已校准完成待前往目标 */
    static uint8_t g_zdt_calibrated = 0U;

    zdt_state = modbus_zdt_get_state(&g_autonomous_zdt);

    if (g_phase_entry != 0U) {
        /* ZDT 正在上电校准/回零中，等待完成，不消耗重试次数 */
        if (zdt_state == MODBUS_ZDT_BUSY) {
            return;  /* 下个 10ms tick 再试，不修改 g_phase_entry */
        }

        /* 首次进入: 启动 ZDT 旋转 */
        g_phase_entry = 0U;

        //LOG_INFO("[AUTO] Stage ZDT_GOTO: target box %u", (unsigned int)g_target_box);

        /* 未校准且目标非零: 自动先回零 */
        if (modbus_zdt_get_current_box() == 0xFFU && g_target_box != 0U) {
            if (modbus_zdt_rotary_goto_dual_sensor_home(
                    &g_autonomous_zdt, OFFSET_MODE_NEEDLE) != pdPASS) {
                if (g_jam_retry < AUTONOMOUS_JAM_MAX_RETRY) {
                    g_jam_retry++;
                    g_phase_entry = 1U;
                } else {
                    g_error_stage = (uint8_t)g_stage;
                    autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
                }
                return;
            }
            g_jam_retry      = 0U;
            g_zdt_calibrated = 1U;
            return;
        }

        if (((g_target_box == 0U)
             ? modbus_zdt_rotary_goto_dual_sensor_home(
                   &g_autonomous_zdt, OFFSET_MODE_NEEDLE)
             : modbus_zdt_rotary_goto(&g_autonomous_zdt,
                   (uint8_t)g_target_box, OFFSET_MODE_NEEDLE)) != pdPASS) {
            if (g_jam_retry < AUTONOMOUS_JAM_MAX_RETRY) {
                g_jam_retry++;
                g_phase_entry = 1U;
            } else {
                g_error_stage = (uint8_t)g_stage;
                autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
            }
            return;
        }
        g_jam_retry      = 0U;
        g_zdt_calibrated = 0U;
    } else {
        /* 等待完成 */
        if (zdt_state == MODBUS_ZDT_DONE) {
            /* 校准刚完成，继续前往目标盒 */
            if (g_zdt_calibrated != 0U && g_target_box != 0U) {
                g_zdt_calibrated = 0U;
                g_phase_entry    = 1U;
                return;
            }
            /* CHG-TBD: 关闭 10 脉冲偏移微调, 到位后直接进入 POS_LOCK
             * (ZDT_OFFSET 阶段枚举与处理函数保留, 便于日后恢复) */
            autonomous_enter_stage(AUTONOMOUS_STAGE_POS_LOCK);
        } else if (zdt_state == MODBUS_ZDT_FAULT) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
    }
}

/*************************************************************************
*    @brief        处理 ZDT 偏移对准阶段
*    @note         通过 Emm 位置模式微调转盘角度，对齐领针机构。 告诉 ZDT 目标偏移量，ZDT 内部计算实际旋转角度并执行。
**************************************************************************
*/
static void autonomous_handle_zdt_offset(void)
{
    if (g_phase_entry != 0U) {
        g_phase_entry = 0U;
        //LOG_INFO("[AUTO] Stage ZDT_OFFSET: pulses=%u dir=%s speed=%u",
        //         (unsigned int)AUTONOMOUS_ZDT_OFFSET_PULSES,
        //         (AUTONOMOUS_ZDT_OFFSET_DIR == 0x0000U) ? "CW" : "CCW",
        //         (unsigned int)AUTONOMOUS_ZDT_OFFSET_SPEED);
        if (modbus_zdt_rotary_position(&g_autonomous_zdt,
                AUTONOMOUS_ZDT_OFFSET_DIR,
                AUTONOMOUS_ZDT_OFFSET_PULSES,
                AUTONOMOUS_ZDT_OFFSET_SPEED) != pdPASS) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
    } else {
        if (modbus_zdt_get_state(&g_autonomous_zdt) == MODBUS_ZDT_DONE) {
            autonomous_enter_stage(AUTONOMOUS_STAGE_POS_LOCK);
        } else if (modbus_zdt_get_state(&g_autonomous_zdt) == MODBUS_ZDT_FAULT) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
    }
}

/*************************************************************************
*    @brief        处理 POS 锁定阶段
**************************************************************************
*/
static void autonomous_handle_pos_lock(void)
{
    motor_pos_state_t pos_state;

    pos_state = motor_ctrl_get_pos_state();

    if (g_phase_entry != 0U) {
        /* 首次进入: 启动 POS 反转锁定 (朝 LIMIT2/PE5 运动，不触发异步通知) */
        g_phase_entry = 0U;

        //LOG_INFO("[AUTO] Stage POS_LOCK");

        if (motor_ctrl_start_pos_reverse(0x00U, 0U, 0U) != pdPASS) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
            return;
        }
        /* POS 已启动，等待 RUNNING → DONE 转换 */
    } else {
        /* 等待完成 */
        if (pos_state == MOTOR_POS_DONE) {
            motor_ctrl_stop_pos();

            /* POS 锁定完成：清空 EXTI 中断标志，确保只响应锁紧之后的落针信号 */
            (void)autonomous_take_needle_events();

            autonomous_enter_stage(AUTONOMOUS_STAGE_VIB_VIBRATE);
        } else if ((pos_state == MOTOR_POS_TIMEOUT)
                   || (pos_state == MOTOR_POS_FAULT)) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
        /* RUNNING 状态继续等待 */
    }
}

/*************************************************************************
*    @brief        处理 VIB 振动阶段
**************************************************************************
*/
static void autonomous_handle_vib(void)
{
    motor_vib_state_t vib_state;

    vib_state = motor_ctrl_get_vib_state();

    if (g_phase_entry != 0U) {
        /* 首次进入: 启动 VIB 振动 AUTONOMOUS_VIB_DURATION_MS (=3000ms) */
        g_phase_entry = 0U;

        //LOG_INFO("[AUTO] Stage VIB_VIBRATE");

        if (motor_ctrl_start_vib(0x00U, AUTONOMOUS_VIB_DURATION_MS) != pdPASS) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
            return;
        }
        /* VIB 已启动，等待 RUNNING → DONE 转换 */
    } else {
        /* 等待完成 */
        if (vib_state == MOTOR_VIB_DONE) {
            motor_ctrl_stop_vib();
            autonomous_enter_stage(AUTONOMOUS_STAGE_JOY_RUN);
        }
        /* RUNNING 状态继续等待 */
    }
}

/*************************************************************************
*    @brief        处理 JOY 拨杆阶段
*    @note         两阶段策略：
*                 阶段0（g_joy_returning==0）：正常往返拨针（LIMIT1→LIMIT2），
*                 过程中监控落针传感器。
*                 阶段1（g_joy_returning==1）：拨针完成后归位到 LIMIT1，
*                 再进入落针检测阶段。
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
static void autonomous_handle_joy(void)
{
    motor_joy_state_t joy_state;
    /* 0=拨针往返中, 1=拨针完成正归位到LIMIT1 */
    static uint8_t g_joy_returning = 0U;

    if (g_phase_entry != 0U) {
        g_phase_entry = 0U;
        g_joy_returning = 0U;

        if (motor_ctrl_start_joy(0x00U, 0U, 1U) != pdPASS) {
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
            return;
        }
    } else {
        joy_state = motor_ctrl_get_joy_state();

        /* 拨出及归位期间都及时累计 PD3 下降沿事件 */
        if ((g_active_cmd_id != CMD_ID_NEEDLE_AGING)
            && (autonomous_record_needle_events() != 0U)) {
            g_needle_dropped_early = 1U;
        }

        if (g_joy_returning == 0U) {
            /* ---- 拨针往返中 ---- */
            if (joy_state == MOTOR_JOY_DONE) {
                /* 拨针完成，JOY 停在 LIMIT2，启动归位到 LIMIT1 */
                motor_ctrl_stop_joy();
                g_joy_returning = 1U;
                LOG_INFO("[AUTO] JOY dispense done, returning to LIMIT1");
                motor_joy_forward_to_limit(&g_motor_joy, MOTOR_JOY_DEFAULT_TIMEOUT);
                return;
            } else if ((joy_state == MOTOR_JOY_TIMEOUT)
                       || (joy_state == MOTOR_JOY_FAULT)) {
                g_error_stage = (uint8_t)g_stage;
                autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
                return;
            }
        } else {
            /* ---- 归位到 LIMIT1 ---- */
            if (joy_state == MOTOR_JOY_DONE) {
                motor_ctrl_stop_joy();
                g_joy_returning = 0U;
                g_drop_detect_timer = 0U;
                LOG_INFO("[AUTO] JOY returned to LIMIT1");
                autonomous_enter_stage(AUTONOMOUS_STAGE_NEEDLE_DETECT);
            } else if ((joy_state == MOTOR_JOY_TIMEOUT)
                       || (joy_state == MOTOR_JOY_FAULT)) {
                motor_ctrl_stop_joy();
                g_joy_returning = 0U;
                g_error_stage = (uint8_t)g_stage;
                autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
            }
        }
    }
}

/*************************************************************************
*    @brief        处理落针检测阶段（中断模式）
*    @note         PD3 EXTI 下降沿中断累加 g_needle_det_irq_count，
*                  本函数批量消费事件。POS_LOCK 完成后已清空计数，
*                  确保只响应锁紧之后的落针信号。5s 超时兜底。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
static void autonomous_handle_needle_detect(void)
{
    if (g_phase_entry != 0U) {
        g_phase_entry = 0U;

        /* 优先检查：JOY 阶段是否已提前检测到落针 */
        if (g_needle_dropped_early != 0U) {
            g_needle_dropped_early = 0U;

            /* 补收 JOY 归位期间到达的落针事件后直接进入循环判断 */
            (void)autonomous_record_needle_events();

            /* 直接进入循环判断 */
            if (g_needle_done >= g_needle_count) {
                autonomous_enter_stage(AUTONOMOUS_STAGE_POS_RELEASE);
            } else {
                autonomous_enter_stage(AUTONOMOUS_STAGE_VIB_VIBRATE);
            }
            return;
        }

        //LOG_INFO("[AUTO] Stage NEEDLE_DETECT (%u/%u)",
        //         (unsigned int)(g_needle_done + 1U), (unsigned int)g_needle_count);
    }

    g_drop_detect_timer++;

    /* 批量消费 PD3 下降沿，每个传感器事件计为一根针 */
    if (autonomous_record_needle_events() != 0U) {
        //LOG_INFO("[AUTO] Needle drop detected! %u/%u",
        //         (unsigned int)g_needle_done, (unsigned int)g_needle_count);
        g_drop_detect_timer    = 0U;
        g_needle_dropped_early = 0U;

        /* 检查是否已完成所有出针 */
        if (g_needle_done >= g_needle_count) {
            /* 全部完成，进入 POS 释放阶段 */
            autonomous_enter_stage(AUTONOMOUS_STAGE_POS_RELEASE);
        } else {
            /* 继续下一轮：重新 VIB 振动 */
            autonomous_enter_stage(AUTONOMOUS_STAGE_VIB_VIBRATE);
        }
        return;
    }

    /* 检查超时 (5s = 500 ticks) */
    if (g_drop_detect_timer >= (AUTONOMOUS_NEEDLE_DROP_TIMEOUT_MS
                                / TASK_AUTONOMOUS_PERIOD_MS)) {
        /* 超时未检测到落针 → 卡针 */
        if (g_jam_retry < AUTONOMOUS_JAM_MAX_RETRY) {
            /* 超时重试 */
            g_jam_retry++;
            g_drop_detect_timer = 0U;
            //LOG_INFO("[AUTO] Needle timeout, retry %u/%u",
            //         (unsigned int)g_jam_retry, (unsigned int)AUTONOMOUS_JAM_MAX_RETRY);
            autonomous_enter_stage(AUTONOMOUS_STAGE_VIB_VIBRATE);
        } else {
            /* 超过最大重试次数，上报异常 */
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
    }
}

/*************************************************************************
*    @brief        处理 POS 释放阶段
**************************************************************************
*/
static void autonomous_handle_pos_release(void)
{
    motor_pos_state_t pos_state;

    if (g_active_cmd_id != CMD_ID_NEEDLE_AGING) {
        (void)autonomous_record_needle_events();
    }

    pos_state = motor_ctrl_get_pos_state();

    if (g_phase_entry != 0U) {
        /* 首次进入: 启动 POS 正转释放 (朝 LIMIT1/PE4 运动) */
        g_phase_entry = 0U;

        //LOG_INFO("[AUTO] Stage POS_RELEASE");

        if (motor_ctrl_start_pos_forward(0x00U, 0U, 0U) != pdPASS) {
            /* 释放失败，仍标记为完成 */
            autonomous_enter_stage(AUTONOMOUS_STAGE_COMPLETE);
            return;
        }
        /* POS 已启动释放，等待完成 */
    } else {
        /* 等待完成 */
        if ((pos_state == MOTOR_POS_DONE)
            || (pos_state == MOTOR_POS_TIMEOUT)
            || (pos_state == MOTOR_POS_FAULT)) {
            motor_ctrl_stop_pos();
            autonomous_enter_stage(AUTONOMOUS_STAGE_COMPLETE);
        }
        /* RUNNING 状态继续等待 */
    }
}

/*************************************************************************
*    @brief        发送最终的完成/异常通知帧
**************************************************************************
*/
static void autonomous_send_final_notify(uint8_t is_error)
{
    /* static 避免栈溢出：FRAME_BUF_SIZE=1024 */
    static uint8_t resp_buf[FRAME_BUF_SIZE];
    uint16_t       resp_len;

    /* 正常模式最终上报前补收释放阶段末尾到达的落针事件 */
    if (g_active_cmd_id != CMD_ID_NEEDLE_AGING) {
        (void)autonomous_record_needle_events();
    }

    /* 保存本次实际出针数（空闲查询时保留给上层） */
    g_last_needle_count = g_needle_done;
    LOG_INFO("[AUTO] needle report: count=%u, result=%s",
             (unsigned int)g_needle_done,
             (is_error != 0U) ? "error" : "success");

    if (is_error != 0U) {
        /* 异常: 根据 g_error_stage 选择对应的异常码 */
        uint8_t exc_code;
        uint8_t extra[2U];
        uint8_t extra_len;

        switch (g_error_stage) {
            case 1U:  /* PREHOME */
                exc_code = EXC_PREHOME_FAIL;
                extra_len = 0U;
                break;

            case 2U:  /* ZDT_GOTO */
            case 3U:  /* ZDT_OFFSET */
                exc_code = EXC_ZDT_COMM_FAIL;
                extra[0] = g_error_stage;  /* 2 或 3，区分 GOTO/OFFSET */
                extra_len = 1U;
                break;

            case 4U:  /* POS_LOCK */
                exc_code = EXC_POS_MOTOR_FAULT;
                extra[0] = 0x01U;  /* 故障类型: 0x01=超时 */
                extra_len = 1U;
                break;

            case 5U:  /* VIB_VIBRATE */
                exc_code = EXC_VIB_MOTOR_FAULT;
                extra_len = 0U;
                break;

            case 6U:  /* JOY_RUN */
                exc_code = EXC_JOY_MOTOR_FAULT;
                extra[0] = 0x01U;  /* 故障类型: 0x01=超时 */
                extra_len = 1U;
                break;

            case 7U:  /* NEEDLE_DETECT — 卡针，保留 E004 */
                exc_code = EXC_NEEDLE_JAM;
                extra[0] = (uint8_t)(g_needle_done + 1U);  /* 故障点序号 */
                extra[1] = (uint8_t)(g_needle_done & 0xFFU);  /* 已出针数 */
                extra_len = 2U;
                break;

            case 8U:  /* POS_RELEASE */
                exc_code = EXC_POS_MOTOR_FAULT;
                extra[0] = 0x02U;  /* 故障类型: 0x02=释放失败(已完成出针) */
                extra_len = 1U;
                break;

            default:
                exc_code = EXC_NEEDLE_JAM;
                extra[0] = (uint8_t)(g_needle_done + 1U);
                extra[1] = (uint8_t)(g_needle_done & 0xFFU);
                extra_len = 2U;
                break;
        }

        resp_len = frame_build_exception(resp_buf, FRAME_BUF_SIZE,
                                         g_active_cmd_id, g_active_cmd_seq,
                                         exc_code,
                                         extra, extra_len);
    } else {
        /* 正常完成: 数据区 = [结果 1B][实际出针数 2B 大端][状态 1B] */
        uint8_t complete_data[4U];

        //LOG_INFO("[AUTO] COMPLETE! needle_done=%u/%u",
        //         (unsigned int)g_needle_done, (unsigned int)g_needle_count);

        complete_data[0] = RESULT_SUCCESS;
        complete_data[1] = (uint8_t)(g_needle_done >> 8U);
        complete_data[2] = (uint8_t)(g_needle_done & 0xFFU);
        complete_data[3] = 0x01U;  /* 状态: OK */

        resp_len = frame_build_complete(resp_buf, FRAME_BUF_SIZE,
                                        g_active_cmd_id, g_active_cmd_seq,
                                        complete_data, 4U);
    }

    if (resp_len > 0U) {
        /* 连发 5 次，间隔 85ms，提高接收成功率 */
        for (uint32_t i = 0U; i < AUTON_FINAL_NOTIFY_REPEAT; i++) {
            (void)rs485_tx_send(resp_buf, (uint16_t)resp_len);
            if (i < (AUTON_FINAL_NOTIFY_REPEAT - 1U)) {
                vTaskDelay(pdMS_TO_TICKS(AUTON_FINAL_NOTIFY_INTERVAL_MS));
            }
        }
    }
}
