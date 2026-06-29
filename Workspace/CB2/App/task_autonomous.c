/*************************************************************************
*    @file        task_autonomous.c
*    @brief       领针出针自治流程任务实现
*    @note        实现 CMD_LEAD_NEEDLE (0x16) 的自治状态机：
*                 预检归位 → 转盘定位 → 偏移对准 → POS 锁定 → VIB 振动 → JOY 拨杆 → 落针检测
*                 → (循环至目标数量) → POS 释放
*                包含卡针重试逻辑 (最多 2 次)。
*                每个阶段有"首次进入"标记，避免重复启动。
*    @author      Antimomy
*    @date        2026/05/31
**************************************************************************
*/

#include "task_autonomous.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "frame_builder.h"
#include "modbus_zdt.h"
#include "proto_types.h"
#include "task_motor_ctrl.h"
#include "task_sensor.h"
#include "limit_switch.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stddef.h>

/* ======== 私有枚举定义 ======== */

/*************************************************************************
*    @brief        自治流程阶段枚举
**************************************************************************
*/
typedef enum {
    AUTONOMOUS_STAGE_IDLE           = 0,  /* 空闲，等待启动 */
    AUTONOMOUS_STAGE_PREHOME        = 1,  /* 预检归位：确认 POS/JOY 均在限位1 */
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

/** 目标针盒编号 (0-based, 0=零位) */
static uint16_t g_target_box = 0U;

/** 目标出针数量 */
static uint16_t g_needle_count = 0U;

/** 已出针计数 */
static uint16_t g_needle_done = 0U;

/** 落针检测锁存标志（锁存优先，避免瞬时信号丢失） */
static uint8_t g_needle_detected_latched = 0U;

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

    /* 进入第一个阶段: 预检归位 (POS/JOY 限位1), 完成后自动进入 ZDT_GOTO */
    autonomous_enter_stage(AUTONOMOUS_STAGE_PREHOME);

    return pdPASS;
}

uint8_t task_autonomous_is_idle(void)
{
    return (g_stage == AUTONOMOUS_STAGE_IDLE) ? 1U : 0U;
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
*    @retval       目标针盒编号 (0-based, 0~19)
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
            autonomous_handle_needle_detect();
            break;

        case AUTONOMOUS_STAGE_POS_RELEASE:
            autonomous_handle_pos_release();
            break;

        case AUTONOMOUS_STAGE_COMPLETE:
            autonomous_send_final_notify(0U);
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);
            break;

        case AUTONOMOUS_STAGE_ERROR:
            autonomous_send_final_notify(1U);
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);
            break;

        default:
            autonomous_enter_stage(AUTONOMOUS_STAGE_IDLE);
            break;
        }
    }
}

/*************************************************************************
*    @brief        处理预检归位阶段 (PREHOME)
*    @note         先检查 POS 是否在 LIMIT1 (PE4)：
*                  - 不在 → forward 驱动至触发
*                  - 已就在 → 跳过
*                  再检查 JOY 是否在 LIMIT1 (PC2)：
*                  - 不在 → 基类 forward 驱动至触发（绕过往返逻辑）
*                  - 已就在 → 跳过
*                  单步超时 5s → ERROR。
*                  完成后进入 ZDT_GOTO。
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
static void autonomous_handle_prehome(void)
{
    /* 0=POS 步骤待完成, 1=POS 已完成(可进入JOY步骤) */
    static uint8_t g_prehome_pos_done = 0U;
    /* tick 计数器: 0=待启动, 1=已启动/计时中 */
    static uint16_t g_prehome_tick = 0U;

    if (g_phase_entry != 0U) {
        /* 首次进入: 初始化子状态 */
        g_phase_entry      = 0U;
        g_prehome_pos_done = 0U;
        g_prehome_tick     = 0U;
        LOG_INFO("[AUTO] Stage PREHOME: check POS/JOY limit1");
    }

    /* ---- Step 1: POS 限位1 检查/驱动 ---- */
    if (g_prehome_pos_done == 0U) {
        if (limit_switch_is_triggered(LIMIT_SWITCH_POS_LIMIT1)) {
            /* 已在限位1，跳过 POS 步骤 */
            LOG_INFO("[AUTO] PREHOME: POS already at LIMIT1");
            g_prehome_pos_done = 1U;
            g_prehome_tick     = 0U;
            /* 不 return，继续检查 JOY */
        } else if (g_prehome_tick == 0U) {
            /* 启动 POS 正转至 LIMIT1 (无异步通知) */
            g_prehome_tick = 1U;
            LOG_INFO("[AUTO] PREHOME: start POS forward to LIMIT1");
            if (motor_ctrl_start_pos_forward(0x00U, 0U, 0U) != pdPASS) {
                g_error_stage = (uint8_t)g_stage;
                autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
                return;
            }
            return;  /* 等待 POS 运行完成 */
        } else {
            /* 等待 POS 到达限位1 (超时/故障由 motor_pos_poll 检测) */
            motor_pos_state_t pos_state = motor_ctrl_get_pos_state();
            if (pos_state == MOTOR_POS_DONE) {
                motor_ctrl_stop_pos();
                LOG_INFO("[AUTO] PREHOME: POS reached LIMIT1");
                g_prehome_pos_done = 1U;
                g_prehome_tick     = 0U;
                /* 不 return，继续检查 JOY */
            } else if ((pos_state == MOTOR_POS_TIMEOUT)
                       || (pos_state == MOTOR_POS_FAULT)) {
                motor_ctrl_stop_pos();
                LOG_INFO("[AUTO] PREHOME: POS failed state=%d",
                         (int)pos_state);
                g_error_stage = (uint8_t)g_stage;
                autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
                return;
            } else {
                return;  /* 运行中，等待 */
            }
        }
    }

    /* ---- Step 2: JOY 限位1 检查/驱动 ---- */
    if (limit_switch_is_triggered(LIMIT_SWITCH_JOY_LIMIT1)) {
        /* 已在限位1，归位完成 */
        LOG_INFO("[AUTO] PREHOME: JOY already at LIMIT1, done");
        autonomous_enter_stage(AUTONOMOUS_STAGE_ZDT_GOTO);
        return;
    }

    if (g_prehome_tick == 0U) {
        g_prehome_tick = 1U;
        LOG_INFO("[AUTO] PREHOME: start JOY forward to LIMIT1");
        motor_joy_forward_to_limit(&g_motor_joy, 5000U);
        return;
    }

    /* 通过正规状态机轮询 JOY 状态 */
    {
        motor_joy_state_t joy_state = motor_ctrl_get_joy_state();
        if (joy_state == MOTOR_JOY_DONE) {
            motor_ctrl_stop_joy();
            LOG_INFO("[AUTO] PREHOME: JOY reached LIMIT1, done");
            autonomous_enter_stage(AUTONOMOUS_STAGE_ZDT_GOTO);
        } else if ((joy_state == MOTOR_JOY_TIMEOUT)
                   || (joy_state == MOTOR_JOY_FAULT)) {
            motor_ctrl_stop_joy();
            LOG_INFO("[AUTO] PREHOME: JOY LIMIT1 failed state=%d", (int)joy_state);
            g_error_stage = (uint8_t)g_stage;
            autonomous_enter_stage(AUTONOMOUS_STAGE_ERROR);
        }
    }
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
            if (modbus_zdt_rotary_goto(&g_autonomous_zdt, 0U, OFFSET_MODE_NEEDLE) != pdPASS) {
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

        if (modbus_zdt_rotary_goto(&g_autonomous_zdt, (uint8_t)g_target_box, OFFSET_MODE_NEEDLE) != pdPASS) {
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
            autonomous_enter_stage(AUTONOMOUS_STAGE_ZDT_OFFSET);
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
        /* 首次进入: 启动 VIB 振动 300ms */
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

        if (g_joy_returning == 0U) {
            /* ---- 拨针往返中 ---- */
            /* JOY 运行中监控 PD3：记录落针但不中断电机 */
            if ((task_sensor_get_states() & SENSOR_BIT_NEEDLE_DET) != 0U) {
                if (g_needle_dropped_early == 0U) {
                    g_needle_dropped_early = 1U;
                    g_needle_done++;
                    g_jam_retry = 0U;
                }
            }

            if (joy_state == MOTOR_JOY_DONE) {
                /* 拨针完成，JOY 停在 LIMIT2，启动归位到 LIMIT1 */
                motor_ctrl_stop_joy();
                g_joy_returning = 1U;
                LOG_INFO("[AUTO] JOY dispense done, returning to LIMIT1");
                motor_joy_forward_to_limit(&g_motor_joy, 5000U);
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
*    @brief        处理落针检测阶段
**************************************************************************
*/
static void autonomous_handle_needle_detect(void)
{
    uint8_t sensor_states;

    if (g_phase_entry != 0U) {
        g_phase_entry = 0U;

        /* 优先检查：JOY 阶段是否已提前检测到落针 */
        if (g_needle_dropped_early != 0U) {
            g_needle_dropped_early = 0U;
            /* 跳过等待，直接进入循环判断 */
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

    /* 读取 PD3 落针检测状态 */
    sensor_states = task_sensor_get_states();

    if ((sensor_states & SENSOR_BIT_NEEDLE_DET) != 0U) {
        /* 落针检测到: 本轮出针成功 */
        g_needle_done++;
        g_needle_detected_latched = 1U;
        //LOG_INFO("[AUTO] Needle drop detected! %u/%u",
        //         (unsigned int)g_needle_done, (unsigned int)g_needle_count);
        g_jam_retry            = 0U;
        g_drop_detect_timer    = 0U;
        g_needle_dropped_early = 0U;

        /* 检查是否已完成所有出针 */
        if (g_needle_done >= g_needle_count) {
            /* 全部完成，进入 POS 释放阶段 */
            autonomous_enter_stage(AUTONOMOUS_STAGE_POS_RELEASE);
        } else {
            /* 继续下一轮: 重新 VIB 振动 */
            autonomous_enter_stage(AUTONOMOUS_STAGE_VIB_VIBRATE);
        }
        return;
    }

    /* 检查超时 (500ms = 50 ticks) */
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
        bsp_uart2_send(resp_buf, (uint16_t)resp_len);
    }
}
