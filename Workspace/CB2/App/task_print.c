/*************************************************************************
*    @file        task_print.c
*    @brief       独立打印任务实现 -- 队列驱动打印机异步执行
*    @note        功能:
*                 1. 从 g_print_queue 接收 print_job_t 消息
*                 2. PRINT_JOB_BLACKRECT: 调用 PRINTER_ZDT_X42S_PrintBlackRect()
*                 3. PRINT_JOB_STOP:     调用 printer_uart_stop(5)
*                 与 cmd_dispatch 完全解耦，队列满时 cmd_dispatch 返回
*                 EXC_INTERNAL_BUSY 异常帧，不阻塞协议处理。
*    @author      Antimomy
*    @date        2026/06/16
**************************************************************************
*/

#include "task_print.h"

#include "../Drivers/font/num_print.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "printer_ZDT_X42S.h"
#include "printer_common.h"

#include "FreeRTOS.h"
#include "task.h"

/* ======== 私有宏定义 ======== */

/** 端点位于区域内部时，一个周期最多需要 5 个打印作业。 */
#define TASK_PRINT_QUEUE_LENGTH  6U

/** 任务优先级：低于收帧/协议 (5/4)，高于 IDLE (0) */
#define TASK_PRINT_PRIORITY      3U

/** P0-3: 单个打印作业的最大执行时间（ticks），约 60 秒 */
#define TASK_PRINT_JOB_TIMEOUT_TICKS  (pdMS_TO_TICKS(60000U))

/* ======== 全局变量定义 ======== */

/** 打印任务消息队列 */
QueueHandle_t g_print_queue = NULL;
static volatile uint8_t g_wrap_cursor_valid = 0U;
static volatile uint8_t g_wrap_cursor = 0U;
static volatile uint16_t g_wrap_cursor_row = 0U;
static volatile uint8_t g_wrap_cursor_active = 0U;
static volatile uint8_t g_wrap_abort_requested = 0U;

void task_print_wrap_cursor_reset(void)
{
    g_wrap_cursor = 0U;
    g_wrap_cursor_row = 0U;
    g_wrap_cursor_valid = 1U;
}

uint8_t task_print_wrap_cursor_is_valid(void)
{
    return g_wrap_cursor_valid;
}

uint8_t task_print_wrap_cursor_get(void)
{
    return g_wrap_cursor;
}

uint16_t task_print_wrap_cursor_get_row(void)
{
    return g_wrap_cursor_row;
}

uint8_t task_print_wrap_cursor_is_active(void)
{
    return g_wrap_cursor_active;
}

void task_print_wrap_abort_set(uint8_t abort_requested)
{
    g_wrap_abort_requested = (abort_requested != 0U) ? 1U : 0U;
}

uint8_t task_print_wrap_abort_is_requested(void)
{
    return g_wrap_abort_requested;
}

void task_print_wrap_cursor_set(uint8_t stage, uint16_t row)
{
    g_wrap_cursor = stage;
    g_wrap_cursor_row = row;
    g_wrap_cursor_valid = 1U;
}

void task_print_wrap_cursor_update_row(uint16_t next_row)
{
    g_wrap_cursor_row = next_row;
}


/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        打印任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         无限循环从队列取消息，按 cmd 类型分派：
*                  - PRINT_JOB_BLACKRECT:      先确保打印机初始化，调 PrintBlackRect
*                  - PRINT_JOB_STOP:           调 printer_uart_stop(5)
*                  每完成一个作业喂狗一次。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
static void task_print_run(void *pvParameters);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化打印任务模块
*    @param        None
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 队列或任务创建失败
*    @note         依次创建队列和任务。
*                  队列深度 6，消息尺寸 sizeof(print_job_t)。
*                  任务栈 TASK_STACK_PRINT(2048B)，优先级 TASK_PRIO_PRINT(3)。
*                  须在 vTaskStartScheduler() 之前调用。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
BaseType_t task_print_init(void)
{
    /* 创建打印任务消息队列 */
    g_print_queue = xQueueCreate(TASK_PRINT_QUEUE_LENGTH, sizeof(print_job_t));
    if (g_print_queue == NULL) {
        LOG_INFO("[TASK-PRINT] FAIL: xQueueCreate returned NULL");
        return pdFAIL;
    }

    LOG_INFO("[TASK-PRINT] queue created (len=%u, item_size=%u)",
             (unsigned int)TASK_PRINT_QUEUE_LENGTH,
             (unsigned int)sizeof(print_job_t));

    /* 创建独立打印任务 */
    BaseType_t ret = xTaskCreate(task_print_run,
                                 "Task_Print",
                                 TASK_STACK_PRINT,
                                 NULL,
                                 TASK_PRIO_PRINT,
                                 NULL);
    if (ret != pdPASS) {
        LOG_INFO("[TASK-PRINT] FAIL: xTaskCreate returned %d", (int)ret);
        return pdFAIL;
    }

    LOG_INFO("[TASK-PRINT] init OK: prio=%u, stack=%u bytes",
             (unsigned int)TASK_PRIO_PRINT,
             (unsigned int)(TASK_STACK_PRINT * 4U));

    return pdPASS;
}

/* ======== 私有函数实现 ========
 * 版面顺序（CHG-050 后为 6 段）：
 *   ① 实心黑块 → ② 中间空行 → ③ 编号
 *   → ④ 短空行 → ⑤ 定位空白 → ⑥ 靠右小尺寸黑块 → ⑦ 尾空行
 */

/*************************************************************************
*    @brief        按点数据发送 ESC J 空行进纸（同步执行）
*    @param        dots  进纸点数；0 表示该段不走纸（函数直接返回）
*    @retval       None
*    @note         CHG-039：0x12 包针联动版面由「中间空行 + 尾空行」组成，
*                  两者高度各自可配。历史实现固定 ESC J 10 × 3 = 30 dot，
*                  本函数把它拆成「每 10 dot 一条 ESC J」，最后不足 10 dot
*                  的部分用 ESC J (余数) 补足，保持行间 100 ms 节流。
*                  每次发送后处理打印机暂停请求并喂狗。
*                  不读写 g_wrap_cursor 端点，不经过 g_print_queue。
*                  契约（P3-1 修复后）：dots == 0 即「本段不走纸」，不发送
*                  任何字节、不延时、不初始化打印机，直接返回。修复前该值
*                  被静默替换成 WRAP_PRINT_MID_FEED_DOTS，导致把某段的宏配成
*                  0 反而打出 30 dot 且无任何告警（CHG-039 代码审核 P3-1）。
**************************************************************************
*/
void task_print_feed_dots(uint16_t dots)
{
    uint8_t  esc_j[3];

    /* P3-1：0 表示「本段不走纸」，不得回退成任何默认高度，否则把某段宏
     * 配成 0 会静默打出中间空行高度。此处提前返回，零字节输出。 */
    if (dots == 0U) {
        LOG_INFO("[TASK-PRINT] FEED_DOTS: 0 dot, skip feed");
        return;
    }

    LOG_INFO("[TASK-PRINT] FEED_DOTS: %u dot", (unsigned int)dots);

    printer_uart_init();

    esc_j[0] = 0x1BU;   /* ESC */
    esc_j[1] = 0x4AU;   /* J   n dot 进纸 */

    /* ESC J 的 n 为单字节，分段发送但不插入软件延时，让打印机连续走纸。 */
    while (dots > 0U) {
        uint8_t chunk = (uint8_t)((dots > 255U) ? 255U : dots);
        esc_j[2] = chunk;
        bsp_uart3_send(esc_j, 3U);
        bsp_iwdg_feed();
        dots = (uint16_t)(dots - chunk);
        while (printer_pause_is_requested()) {
            if (task_print_wrap_abort_is_requested() != 0U) return;
            vTaskDelay(pdMS_TO_TICKS(50U));
            bsp_iwdg_feed();
        }
        if (task_print_wrap_abort_is_requested() != 0U) return;
    }

    LOG_INFO("[TASK-PRINT] FEED_DOTS: done");
}

/*************************************************************************
*    @brief        同步打印一整幅包针联动版面（CHG-039 / CHG-050）
*    @param        见 task_print.h
*    @retval       None
*    @note         CHG-050 后版面顺序：
*                  ① 实心黑块 → ② 中间空行 → ③ 编号
*                  → ④ 短空行 → ⑤ 定位空白 → ⑥ 靠右小尺寸黑块 → ⑦ 尾空行。
*                  全部在调用者上下文同步完成，不使用消息队列。
**************************************************************************
*/
void task_print_wrap_layout(uint16_t width, uint16_t height, uint16_t segments,
                            const uint8_t *number, uint8_t number_len)
{
    LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: %ux%u seg=%u num_len=%u",
             (unsigned int)width, (unsigned int)height,
             (unsigned int)segments, (unsigned int)number_len);

    /* CHG-039 R-3（用户裁定「急停就直接让他停了即可，下次重新打印」）：
     * 整幅同步打印期间由 task_rs485 就地置中止标志（协议任务此时被本函数
     * 阻塞，取不出队列里的 0xF0），黑块/编号/空行的循环内均有中止判据，
     * 下一个行边界即停。此处不动 g_wrap_cursor_active —— 该标志由
     * task_print_run() 的排队作业独占维护，复用会引入跨任务写竞争。
     * 不新增任何静态/全局变量，print_job_t 尺寸不变（BLK-016）。 */

    /* ① 黑块打印暂时关闭。 */
    printer_uart_init();
    bsp_iwdg_feed();
    /* (void)PRINTER_ZDT_X42S_PrintBlackRect(width, height, segments); */
    bsp_iwdg_feed();

    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after black rect");
        return;
    }

    /* ② 中间空行（空气高度可调） */
    task_print_feed_dots(WRAP_PRINT_MID_FEED_DOTS);

    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after mid feed");
        return;
    }

    /* ③ 编号 */
    if ((number != NULL) && (number_len > 0U)) {
        (void)num_print_string(number, number_len, 1U);
    }
    bsp_iwdg_feed();

    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after number");
        return;
    }

    /* ④ 短空行（CHG-050：编号与小尺寸黑块之间的空格）
     * 传 0 即「本段不走纸」（CHG-039 审核 P3-1 已修，0 不再回退成
     * 中间空行高度），因此本段可用把宏配成 0 的方式整段关闭。 */
    task_print_feed_dots(WRAP_PRINT_TAIL_GAP_FEED_DOTS);

    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after tail gap feed");
        return;
    }

    /* 黑块打印关闭时不走第二块定位空白。 */

    /* ⑦ 靠右小尺寸实心黑块（CHG-050）
     * 宽度 10 dot 不是 8 的倍数，无法直接作为 GS v 0 的 xL/xH（该字段
     * 单位是字节），由驱动侧铺进整纸宽 384 dot 光栅后用位图内容表达。
     * 右边缘距纸张右边缘由 WRAP_PRINT_TAIL_BLOCK_RIGHT_MARGIN_DOTS 控制。 */
    /* (void)PRINTER_ZDT_X42S_PrintEdgeBlock(
              (uint16_t)WRAP_PRINT_TAIL_BLOCK_W_DOTS,
              (uint16_t)WRAP_PRINT_TAIL_BLOCK_H_DOTS,
              (uint16_t)WRAP_PRINT_TAIL_BLOCK_RIGHT_MARGIN_DOTS); */
    bsp_iwdg_feed();

    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after edge block");
        return;
    }

    /* ⑧ 尾空行（高度由 WRAP_PRINT_TRAIL_FEED_DOTS 决定） */
    task_print_feed_dots(WRAP_PRINT_TRAIL_FEED_DOTS);

    /* CHG-039 G4-R3 / P3-2：尾空行期间也可能被急停中止，此处补判据，
     * 否则日志会打出 "done" 掩盖「其实没打完」的事实。 */
    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: aborted after trail feed");
        return;
    }

    LOG_INFO("[TASK-PRINT] WRAP-LAYOUT: done");
}

static void task_print_run(void *pvParameters)
{
    print_job_t job;

    (void)pvParameters;

    LOG_INFO("[TASK-PRINT] task started, waiting for jobs...");

    for (;;) {
        /* 阻塞等待队列消息 */
        if (xQueueReceive(g_print_queue, &job, portMAX_DELAY) != pdPASS) {
            continue;
        }

        /* CHG-039 G4-R3 / P1-1（用户裁定「每次继续/开始都是重新开始」）：
         * 每个队列作业开始即视为一次全新的开始，清掉上一条命令残留的中止标志。
         * 否则 0x12 remain=0 停电机置的 1 会让后续单点打印一行不打却回 ACK
         * 成功（P1-1 假成功）。同步整幅路径的清零点在
         * cmd_wrap_wait_printer_idle()（端点已空闲时才清，忙时不清以免抹掉急停）。
         * 清理紧贴 xQueueReceive，尽量缩短「已取到作业但还没清标志」的窗口；
         * 作业开始后到达的急停仍会在逐行判据处生效，不会被这次清零吞掉。
         * 协议层（命令 ID / 帧格式 / 回执语义）未做任何修改。 */
        task_print_wrap_abort_set(0U);

        LOG_INFO("[TASK-PRINT] received job: cmd=%u", (unsigned int)job.cmd);

        /* P0-3: 记录作业开始时间，用于超时监督 */
        TickType_t job_start = xTaskGetTickCount();

        switch (job.cmd) {
        case PRINT_JOB_NUMBER:
        case PRINT_JOB_WRAP_NUMBER:
            /* 数字打印：使用 num_print_string 以 GS v 0 光栅位图打印 */
            LOG_INFO("[TASK-PRINT] NUMBER: len=%u, scale=%u, data[0..3]=%02X %02X %02X %02X",
                     (unsigned int)job.number.len,
                     (unsigned int)job.number.scale,
                     (unsigned int)job.number.data[0],
                     (unsigned int)job.number.data[1],
                     (unsigned int)job.number.data[2],
                     (unsigned int)job.number.data[3]);
            printer_uart_init();
            bsp_iwdg_feed();
            if (job.cmd == PRINT_JOB_WRAP_NUMBER) {
                task_print_wrap_cursor_set(3U, job.start_row);
                g_wrap_cursor_active = 1U;
            }
            if ((job.cmd == PRINT_JOB_WRAP_NUMBER) && (job.end_row != 0U)) {
                (void)num_print_string_rows(job.number.data, job.number.len,
                                            job.number.scale, (uint8_t)job.start_row,
                                            (uint8_t)job.end_row);
            } else {
                (void)num_print_string(job.number.data,
                                        job.number.len,
                                        job.number.scale);
            }
            LOG_INFO("[TASK-PRINT] NUMBER: done");
            if ((job.cmd == PRINT_JOB_WRAP_NUMBER)
                && (task_print_wrap_abort_is_requested() == 0U)) {
                if (job.restore_cursor != 0U) {
                    task_print_wrap_cursor_set(job.restore_stage, job.restore_row);
                } else {
                    task_print_wrap_cursor_set(0U, 0U);
                }
            }
            g_wrap_cursor_active = 0U;
            break;

        case PRINT_JOB_BLACKRECT:
        case PRINT_JOB_WRAP_BLACKRECT:
            /* 黑色方块打印：先确保打印机初始化，再执行黑块打印 */
            LOG_INFO("[TASK-PRINT] BLACKRECT: %ux%u, seg=%u",
                     (unsigned int)job.rect.width,
                     (unsigned int)job.rect.height,
                     (unsigned int)job.rect.segments);
            printer_uart_init();
            bsp_iwdg_feed();
            if (job.cmd == PRINT_JOB_WRAP_BLACKRECT) {
                task_print_wrap_cursor_set(1U, job.start_row);
                g_wrap_cursor_active = 1U;
            }
            if ((job.cmd == PRINT_JOB_WRAP_BLACKRECT) && (job.end_row != 0U)) {
                (void)PRINTER_ZDT_X42S_PrintBlackRectRows(job.rect.width,
                                                            job.rect.height,
                                                            job.start_row,
                                                            job.end_row);
            } else {
                (void)PRINTER_ZDT_X42S_PrintBlackRect(job.rect.width,
                                                        job.rect.height,
                                                        job.rect.segments);
            }
            LOG_INFO("[TASK-PRINT] BLACKRECT: done");
            if ((job.cmd == PRINT_JOB_WRAP_BLACKRECT)
                && (task_print_wrap_abort_is_requested() == 0U)) {
                if (job.restore_cursor != 0U) {
                    task_print_wrap_cursor_set(job.restore_stage, job.restore_row);
                } else {
                    task_print_wrap_cursor_set(2U, 0U);
                }
            }
            g_wrap_cursor_active = 0U;
            break;

        case PRINT_JOB_STOP:
            /* 停止打印：进纸（无切刀） */
            LOG_INFO("[TASK-PRINT] STOP: feed 5 lines");
            (void)printer_uart_stop(5U);
            LOG_INFO("[TASK-PRINT] STOP: done");
            break;

        case PRINT_JOB_FEED:
        case PRINT_JOB_WRAP_FEED_1:
        case PRINT_JOB_WRAP_FEED_2:
            /* 空行进纸：ESC J 10dot/次×3 = 30dot ≈ 一行, 每次1.25mm 间暂停检查 */
            LOG_INFO("[TASK-PRINT] FEED: ESC J x3 (30dot)");
            printer_uart_init();
            {
                uint8_t i;
                uint8_t esc_j[3] = {0x1BU, 0x4AU, 0x0AU};  /* ESC J 10 = 1.25mm */
                for (i = 0U; i < 3U; i++) {
                    if ((job.cmd != PRINT_JOB_FEED)
                        && (task_print_wrap_abort_is_requested() != 0U)) {
                        break;
                    }
                    bsp_uart3_send(esc_j, 3U);
                    bsp_iwdg_feed();
                    /* CHG-039 G4-R3 / P1-2：暂停期间急停 → 暂停作废、立即收手 */
                    while (printer_pause_is_requested()) {
                        if (task_print_wrap_abort_is_requested() != 0U) {
                            break;
                        }
                        vTaskDelay(pdMS_TO_TICKS(50U));
                        bsp_iwdg_feed();
                    }
                    vTaskDelay(pdMS_TO_TICKS(100U));
                }
            }
            LOG_INFO("[TASK-PRINT] FEED: done");
            if (task_print_wrap_abort_is_requested() == 0U) {
                if (job.cmd == PRINT_JOB_WRAP_FEED_1) { task_print_wrap_cursor_set(1U, 0U); }
                if (job.cmd == PRINT_JOB_WRAP_FEED_2) { task_print_wrap_cursor_set(3U, 0U); }
            }
            break;

        default:
            LOG_INFO("[TASK-PRINT] WARN: unknown cmd=%u", (unsigned int)job.cmd);
            break;
        }

        /* P0-3: 检查作业是否超时 */
        {
            TickType_t job_elapsed = xTaskGetTickCount() - job_start;
            if (job_elapsed >= TASK_PRINT_JOB_TIMEOUT_TICKS) {
                LOG_INFO("[TASK-PRINT] WARN: job cmd=%u exceeded timeout (%lu ticks, limit %lu)",
                         (unsigned int)job.cmd,
                         (unsigned long)job_elapsed,
                         (unsigned long)TASK_PRINT_JOB_TIMEOUT_TICKS);
            }
        }

        /* 每完成一个作业喂狗 */
        bsp_iwdg_feed();
    }
}
