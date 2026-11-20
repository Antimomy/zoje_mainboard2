/*************************************************************************
*    @file        task_patch_needle.c
*    @brief       补针自治流程任务实现
*    @note        实现 CMD_ID_PATCH_NEEDLE (0x40) 的自治状态机：
*                 转盘定位到目标盒 → 偏移旋转对准补针仓 → 完成
*    @author      Antimomy
*    @date        2026/06/04
**************************************************************************
*/

#include "task_patch_needle.h"

#include "bsp_exti.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "task_rs485_tx.h"
#include "frame_builder.h"
#include "modbus_zdt.h"
#include "proto_types.h"

#include "FreeRTOS.h"
#include "task.h"

#include <stddef.h>

/* ======== 私有枚举 ======== */

typedef enum {
    PATCH_STAGE_IDLE    = 0,
    PATCH_STAGE_ZDT     = 1,  /* 转盘定位到目标盒 */
    PATCH_STAGE_OFFSET  = 2,  /* 偏移旋转对准补针仓 */
    PATCH_STAGE_COMPLETE= 3,
    PATCH_STAGE_ERROR   = 4
} patch_stage_t;

/* ======== 私有变量 ======== */

static modbus_zdt_t g_patch_zdt;
static uint8_t g_patch_initialized = 0U;
static uint8_t g_active_cmd_id     = 0U;
static uint8_t g_active_cmd_seq    = 0U;
static uint8_t g_target_box        = 0U;
static patch_stage_t g_stage       = PATCH_STAGE_IDLE;
static uint8_t g_phase_entry       = 0U;

/* ======== 私有函数声明 ======== */

static void task_patch_run(void *pvParameters);
static void patch_enter_stage(patch_stage_t new_stage);
static void patch_send_final_notify(uint8_t is_error);

/* ======== 公有函数 ======== */

BaseType_t task_patch_needle_init(void)
{
    if (modbus_zdt_init(&g_patch_zdt, MODBUS_ZDT_CH0,
                        MODBUS_ZDT_DEFAULT_ADDR) != pdPASS) {
        LOG_INFO("[PATCH] INIT FAIL: modbus_zdt_init");
        return pdFAIL;
    }
    g_active_cmd_id     = 0U;
    g_active_cmd_seq    = 0U;
    g_target_box        = 0U;
    g_stage             = PATCH_STAGE_IDLE;
    g_phase_entry       = 0U;
    g_patch_initialized = 1U;

    if (xTaskCreate((TaskFunction_t)task_patch_run, "Task_Patch",
                    TASK_STACK_PATCH, NULL, TASK_PRIO_PATCH, NULL) != pdPASS) {
        g_patch_initialized = 0U;
        LOG_INFO("[PATCH] INIT FAIL: xTaskCreate");
        return pdFAIL;
    }
    LOG_INFO("[PATCH] INIT OK");
    return pdPASS;
}

BaseType_t task_patch_needle_start(uint8_t cmd_id, uint8_t seq, uint8_t box_num)
{
    LOG_INFO("[PATCH] start req: init=%u stage=%u box=%u cur_box=0x%02X",
             (unsigned int)g_patch_initialized, (unsigned int)g_stage,
             (unsigned int)box_num,
             (unsigned int)modbus_zdt_get_current_box());

    if (g_patch_initialized == 0U) {
        LOG_INFO("[PATCH] FAIL: not initialized");
        return pdFAIL;
    }
    if (g_stage != PATCH_STAGE_IDLE) {
        LOG_INFO("[PATCH] FAIL: busy, stage=%u", (unsigned int)g_stage);
        return pdFAIL;
    }
    /* 内部 0-based, 范围 0~33（MODBUS_ZDT_BOX_COUNT=34；协议 1-based 转换在 cmd_dispatch 层完成） */
    if (box_num >= MODBUS_ZDT_BOX_COUNT) {
        LOG_INFO("[PATCH] FAIL: box %u out of range", (unsigned int)box_num);
        return pdFAIL;
    }
    /* 不再在此检查校准状态，由 ZDT 阶段自动校准 */

    g_active_cmd_id = cmd_id;
    g_active_cmd_seq = seq;
    g_target_box    = box_num;

    /* CHG-051 §3.8 B-5 补针入口（2026-11-12）：真正起转之前把 EXTI4 端口源切到 PD4。
     * 🔴 位置纪律：必须在**所有拒绝分支之后**（未初始化 / 忙 / 盒号越界三个 return
     * 均已在上方返回），否则拒绝路径会把 PE4 限位 1 降级而本次根本没有启动电机 ——
     * 与 0x12 还针入口「所有拒绝分支之后、waste_wrap_start() 之前」同一纪律，
     * 也与领针 blk_arm() 放在 task_autonomous_start() 末尾同一位置语义。 */
    bsp_exti_switch_to_pd4();

    patch_enter_stage(PATCH_STAGE_ZDT);
    return pdPASS;
}

uint8_t task_patch_needle_is_idle(void)
{
    return (g_stage == PATCH_STAGE_IDLE) ? 1U : 0U;
}

/* ======== 私有函数 ======== */

static void patch_enter_stage(patch_stage_t new_stage)
{
    static const char *names[] = {"IDLE", "ZDT", "OFFSET", "COMPLETE", "ERROR"};
    LOG_INFO("[PATCH] %s -> %s", names[g_stage], names[new_stage]);
    g_stage       = new_stage;
    g_phase_entry = 1U;
}

static void task_patch_run(void *pvParameters)
{
    TickType_t xLastWakeTime;
    (void)pvParameters;
    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(TASK_PATCH_PERIOD_MS));
        modbus_zdt_poll(&g_patch_zdt);

        switch (g_stage) {
        case PATCH_STAGE_IDLE:
            break;

        case PATCH_STAGE_ZDT:
        {
            /* 校准跟踪: 0=未校准/正常, 1=已校准完成待前往目标 */
            static uint8_t s_calibrated = 0U;

            if (g_phase_entry != 0U) {
                g_phase_entry = 0U;
                LOG_INFO("[PATCH] Stage ZDT_GOTO: box %u", (unsigned int)g_target_box);

                /* 未校准且目标非零: 自动先回零 */
                if (modbus_zdt_get_current_box() == 0xFFU && g_target_box != 0U) {
                    if (modbus_zdt_rotary_goto_dual_sensor_home(
                            &g_patch_zdt, OFFSET_MODE_NORMAL) != pdPASS) {
                        patch_enter_stage(PATCH_STAGE_ERROR);
                    } else {
                        s_calibrated = 1U;
                    }
                    break;
                }
                if (((g_target_box == 0U)
                     ? modbus_zdt_rotary_goto_dual_sensor_home(
                           &g_patch_zdt, OFFSET_MODE_NORMAL)
                     : modbus_zdt_rotary_goto(&g_patch_zdt, g_target_box,
                           OFFSET_MODE_NORMAL)) != pdPASS) {
                    patch_enter_stage(PATCH_STAGE_ERROR);
                } else {
                    s_calibrated = 0U;
                }
            } else {
                if (modbus_zdt_get_state(&g_patch_zdt) == MODBUS_ZDT_DONE) {
                    if (s_calibrated != 0U && g_target_box != 0U) {
                        s_calibrated = 0U;
                        g_phase_entry = 1U;
                    } else {
                        patch_enter_stage(PATCH_STAGE_OFFSET);
                    }
                } else if (modbus_zdt_get_state(&g_patch_zdt) == MODBUS_ZDT_FAULT) {
                    patch_enter_stage(PATCH_STAGE_ERROR);
                }
            }
        }
        break;

        case PATCH_STAGE_OFFSET:
            if (g_phase_entry != 0U) {
                g_phase_entry = 0U;
                LOG_INFO("[PATCH] Stage OFFSET: pulses=%u dir=%s speed=%u",
                         (unsigned int)PATCH_NEEDLE_OFFSET_PULSES,
                         (PATCH_NEEDLE_OFFSET_DIR == 0x0000U) ? "CW" : "CCW",
                         (unsigned int)PATCH_NEEDLE_OFFSET_SPEED);
                if (modbus_zdt_rotary_position(&g_patch_zdt,
                        PATCH_NEEDLE_OFFSET_DIR,
                        PATCH_NEEDLE_OFFSET_PULSES,
                        PATCH_NEEDLE_OFFSET_SPEED) != pdPASS) {
                    patch_enter_stage(PATCH_STAGE_ERROR);
                }
            } else {
                if (modbus_zdt_get_state(&g_patch_zdt) == MODBUS_ZDT_DONE) {
                    patch_enter_stage(PATCH_STAGE_COMPLETE);
                } else if (modbus_zdt_get_state(&g_patch_zdt) == MODBUS_ZDT_FAULT) {
                    patch_enter_stage(PATCH_STAGE_ERROR);
                }
            }
            break;

        case PATCH_STAGE_COMPLETE:
            patch_send_final_notify(0U);
            patch_enter_stage(PATCH_STAGE_IDLE);
            break;

        case PATCH_STAGE_ERROR:
            patch_send_final_notify(1U);
            patch_enter_stage(PATCH_STAGE_IDLE);
            break;

        default:
            patch_enter_stage(PATCH_STAGE_IDLE);
            break;
        }
    }
}

static void patch_send_final_notify(uint8_t is_error)
{
    uint8_t  buf[FRAME_BUF_SIZE];
    uint16_t len;

    if (is_error != 0U) {
        LOG_INFO("[PATCH] ERROR: target box %u", (unsigned int)g_target_box);
        len = frame_build_exception(buf, FRAME_BUF_SIZE,
                                    g_active_cmd_id, g_active_cmd_seq,
                                    EXC_NEEDLE_JAM, NULL, 0U);
    } else {
        uint8_t data[2];
        LOG_INFO("[PATCH] COMPLETE: box %u", (unsigned int)g_target_box);
        data[0] = RESULT_SUCCESS;
        data[1] = g_target_box;
        len = frame_build_complete(buf, FRAME_BUF_SIZE,
                                   g_active_cmd_id, g_active_cmd_seq,
                                   data, 2U);
    }
    if (len > 0U) {
        (void)rs485_tx_send(buf, (uint16_t)len);
    }
}
