/*************************************************************************
*    @file        task_rs485.c
*    @brief       RS-485 接收任务实现（V1.1 正式版协议适配）
*    @note        从 USART2 (Ch2 CB1 主通信链路) 接收字节 -> 帧解析 ->
*                 设备预检 -> 校验和验证 -> 完整帧投递到 FreeRTOS 队列。
*
*                 V1.1 正式版协议变更：
*                 - 帧格式含 DL 字段，解析器基于 DL 计算期望帧长
*                 - 帧内字段顺序：0x68|TT|II|SS|TP|DL_H|DL_L|DATA|CS|0x16
*                 - 设备地址预检查在 PARSE_VERIFY 状态下进行，不匹配直接丢弃
*                 - 校验和验证由 frame_parser_verify_checksum() 显式调用
*
*                 批量读取优化: 每次从环形缓冲区读取最多 64 字节到本地缓冲,
*                 然后逐字节喂入帧解析器, 减少函数调用开销。
*    @author      Antimomy
*    @date        2026/06/02
*    @date        2026/06/05 CHG-016: 适配 V1.1 正式版协议
**************************************************************************
*/

#include "task_rs485.h"

#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "frame_parser.h"
#include "task_print.h"

#include "bsp_iwdg.h"

#include <string.h>

/* ======== 私有常量 ======== */

/** 批量读取本地缓冲区大小（字节） */
#define RS485_BATCH_BUF_SIZE    64U

/* ======== 私有变量定义 ======== */

/** RS-485 帧解析器实例（仅 task_rs485 任务访问，单线程安全） */
static frame_parser_t g_rs485_parser;

/* ======== 全局变量定义 ======== */

/** RS-485 帧消息队列句柄 */
QueueHandle_t g_rs485_frame_queue = NULL;

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        RS-485 接收任务主循环
*    @param        pvParameters 任务参数（本任务未使用）
*    @retval       None
*    @note         从 USART2 环形缓冲区批量读取字节，逐字节喂入帧解析器，
*                 在 VERIFY 状态下进行设备预检和校验和验证，
*                 完整帧通过 FreeRTOS 队列发送至 task_protocol。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
static void task_rs485_run(void *pvParameters);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 RS-485 接收任务模块
*    @param        None
*    @retval       pdPASS 初始化成功（队列和任务均已创建）
*    @retval       pdFAIL 初始化失败
*    @note         初始化内部帧解析器、创建帧消息队列、创建 FreeRTOS 任务。
*                  必须在 bsp_uart2_init() 之后、FreeRTOS 调度器启动前调用。
*                  失败时自动清理已分配资源。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
BaseType_t task_rs485_init(void)
{
    BaseType_t status;

    /* 初始化帧解析器为 IDLE 状态 */
    frame_parser_init(&g_rs485_parser);

    /* 创建帧消息队列（按值传递，每个消息 sizeof(rs485_frame_msg_t) 字节） */
    g_rs485_frame_queue = xQueueCreate(TASK_RS485_FRAME_QUEUE_LENGTH,
                                       sizeof(rs485_frame_msg_t));
    if (g_rs485_frame_queue == NULL) {
        return pdFAIL;
    }

    /* 创建 RS-485 接收任务 */
    status = xTaskCreate((TaskFunction_t)task_rs485_run,
                         "Task_RS485",
                         TASK_RS485_STACK_DEPTH,
                         NULL,
                         TASK_RS485_PRIORITY,
                         NULL);
    if (status != pdPASS) {
        /* 任务创建失败，清理已创建的队列 */
        vQueueDelete(g_rs485_frame_queue);
        g_rs485_frame_queue = NULL;
        return pdFAIL;
    }

    return pdPASS;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        RS-485 接收任务主循环（V1.1 正式版协议适配）
*    @param        pvParameters 任务参数（本任务未使用）
*    @retval       None
*    @note         循环逻辑（V1.1 正式版协议）：
*                  1. 从 USART2 批量读取可用字节
*                  2. 逐字节喂入帧解析器（基于 DL 的状态机）
*                  3. VERIFY 状态：peek 帧，设备预检，CB2 目标则验证校验和
*                  4. COMPLETE 状态：复制到队列消息发送至 task_protocol
*                  5. ERROR 状态：由解析器自动复位，不额外处理
*                  6. 无数据时 vTaskDelay(1ms) 让出 CPU
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议
**************************************************************************
*/
static void task_rs485_run(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        /* 每个循环周期喂狗，确保即使空闲任务被饿死时 watchdog 仍能得到服务 */
        bsp_iwdg_feed();

        /* 批量消费环形缓冲区中所有可用字节 */
        uint16_t avail = bsp_uart2_rx_available();

        if (avail > 0U) {
            uint8_t local_buf[RS485_BATCH_BUF_SIZE];


            do {
                uint16_t to_read;
                uint16_t read;
                uint16_t bi;

                to_read = (avail > RS485_BATCH_BUF_SIZE) ? RS485_BATCH_BUF_SIZE : avail;
                /* SEGGER_RTT_printf(0, "[DIAG] RS485_READ_BYTE\n"); */
                bsp_iwdg_feed();
                read    = bsp_uart2_recv(local_buf, to_read);

                /* 逐字节喂入帧解析器 */
                for (bi = 0U; bi < read; bi++) {
                    TickType_t          tick  = xTaskGetTickCount();
                    frame_parser_state_t state;

                    /* 喂入一个字节 */
                    state = frame_parser_feed(&g_rs485_parser,
                                              local_buf[bi],
                                              (uint32_t)tick);

                    /* ---- V1.1 正式版协议: 处理 VERIFY 状态 ---- */
                    if (state == FRAME_PARSER_VERIFY) {
                        uint16_t       frame_len = 0U;
                        const uint8_t *frame;

                        /* Peek 帧数据（VERIFY 状态下 get_frame 不复位解析器） */
                        frame = frame_parser_get_frame(&g_rs485_parser, &frame_len);

                        if ((frame != NULL) && (frame_len >= FRAME_MIN_LEN)) {
                            uint8_t device = frame[FRAME_IDX_DEVICE];

                            /* 设备地址预检查：不是给 CB2 的帧直接丢弃 */
                            if (CB2_IS_TARGET(device)) {
                                /* ---- 打印接收到的原始帧 ---- */
                                {
                                    uint16_t i;
                                    SEGGER_RTT_printf(0, "[485-RX] len=%u: ", frame_len);
                                    for (i = 0U; i < frame_len; i++) {
                                        SEGGER_RTT_printf(0, "%02X", frame[i]);
                                        if (i < frame_len - 1U) {
                                            SEGGER_RTT_printf(0, " ");
                                        }
                                    }
                                    SEGGER_RTT_printf(0, "\n");
                                }

                                /* 设备匹配，执行校验和验证 */
                                state = frame_parser_verify_checksum(&g_rs485_parser);

                                if (state == FRAME_PARSER_COMPLETE) {
                                    /* 校验通过，获取已确认帧（此调用会复位解析器） */
                                    uint16_t       confirmed_len = 0U;
                                    const uint8_t *confirmed_frame;
                                    uint8_t        prev_abort = 0U;

                                    confirmed_frame = frame_parser_get_frame(
                                        &g_rs485_parser, &confirmed_len);

                                    if ((confirmed_frame != NULL) && (confirmed_len > 0U)) {
                                        /* static 避免栈溢出：FRAME_BUF_SIZE=1024, msg 约 1KB */
                                        static rs485_frame_msg_t msg;

                                        /* CHG-039 R-3「急停就直接让他停了即可，下次重新打印」：
                                         * 同步整幅打印期间 task_protocol 被 task_print_wrap_layout()
                                         * 阻塞，队列里的 0xF0 取不出来。本任务优先级(5)高于协议任务(4)，
                                         * 且独立于协议循环，故在此就地置打印中止标志，让正在输出的
                                         * 黑块/编号在下一个行边界停下（界面上被停掉那一幅作废，
                                         * 下次下发 0x12/0x48/0x17 重新整幅打印）。
                                         * 只置标志、不做别的动作：电机急停仍由随后的协议路径统一执行。 */
                                        if ((confirmed_len >= FRAME_MIN_LEN)
                                            && (confirmed_frame[FRAME_IDX_ID] == CMD_ID_EMERGENCY_STOP)
                                            && (FRAME_CLASS(confirmed_frame[FRAME_IDX_TYPE])
                                                == FRAME_TYPE_EMERGENCY)) {
                                            /* CHG-039 G4-R3 / P2-2：记下置位前的值，
                                             * 若随后入队失败（队列满）则回滚，否则中止标志
                                             * 会在没有协议任务去执行急停的情况下永久闩死。 */
                                            prev_abort = task_print_wrap_abort_is_requested();
                                            task_print_wrap_abort_set(1U);

                                            (void)memcpy(msg.data, confirmed_frame, confirmed_len);
                                            msg.len = confirmed_len;

                                            /* 发送到协议处理队列（非阻塞，队列满时丢弃） */
                                            if (xQueueSend(g_rs485_frame_queue, &msg, 0U) != pdPASS) {
                                                /* 帧被丢弃 → 本次置位回滚，避免标志闩死。
                                                 * 注意：急停帧未送达即电机不会停，属既有
                                                 * 「队列满即丢弃」策略，本轮不改协议层。 */
                                                task_print_wrap_abort_set(prev_abort);
                                                LOG_INFO("[RS485] ESTOP frame dropped: protocol queue full, abort flag restored");
                                            }
                                        } else {
                                            (void)memcpy(msg.data, confirmed_frame, confirmed_len);
                                            msg.len = confirmed_len;

                                            /* 发送到协议处理队列（非阻塞，队列满时丢弃） */
                                            (void)xQueueSend(g_rs485_frame_queue, &msg, 0U);
                                        }
                                    }
                                }
                                /* else: 校验失败，parser 进入 ERROR，下次 feed 自动复位 */
                            } else {
                                /* 不是给 CB2 的帧，直接丢弃 */
                                frame_parser_reset(&g_rs485_parser);
                            }
                        }
                    }
                    /* 错误状态不额外处理：
                     * frame_parser_feed 在下次调用时检测到 COMPLETE/ERROR
                     * 状态会自动调用 frame_parser_reset 复位 */
                }

                /* 检查是否还有新数据到达 */
                avail = bsp_uart2_rx_available();

                /* 仍有数据待处理时让出 CPU，避免饿死 idle 任务（喂狗） */
                if (avail > 0U) {
                    taskYIELD();
                }
            } while (avail > 0U);
        }

        /* 环形缓冲区无数据时让出 CPU 1ms，降低空闲功耗 */
        vTaskDelay(pdMS_TO_TICKS(1U));
    }
}
