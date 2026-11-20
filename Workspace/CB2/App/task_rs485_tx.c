/*************************************************************************
*    @file        task_rs485_tx.c
*    @brief       RS-485 TX 队列发送任务实现
*    @note        实现 RS-485 TX 队列 + 专用 TX 串行化任务：
*                 1. 多任务生产者调用 rs485_tx_send() 将帧入队
*                 2. task_rs485_tx_run() 作为唯一消费者，串行化调用 bsp_uart2_send()
*                 3. 紧急场景使用 rs485_tx_send_emergency() 旁路队列直接发送
*                 目的：消除多任务同时调用 bsp_uart2_send() 导致的竞态条件。
*    @author      Antimomy
*    @date        2026/06/29
**************************************************************************
*/

#include "task_rs485_tx.h"

#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "bsp_iwdg.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stddef.h>
#include <string.h>

/* ======== 全局变量定义 ======== */

/** TX 队列句柄 */
QueueHandle_t g_rs485_tx_queue = NULL;

/** TX 任务句柄 */
TaskHandle_t  g_rs485_tx_task_handle = NULL;

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        RS-485 TX 发送任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         阻塞等待 TX 队列消息 → 校验长度 → 喂狗 → 调用 bsp_uart2_send()。
*                  作为唯一调用 bsp_uart2_send() 的任务，消除多任务竞态。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
static void task_rs485_tx_run(void *pvParameters);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 RS-485 TX 模块
*    @param        None
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 队列或任务创建失败
*    @note         创建 TX 队列（深度 4，元素 sizeof(rs485_tx_msg_t)=258B）和 TX 任务。
*                  必须在 bsp_uart2_init() 之后、调度器启动前调用。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
BaseType_t task_rs485_tx_init(void)
{
    /* 创建 TX 队列：4 个槽位，每个 258B（256B 数据 + 2B 长度） */
    g_rs485_tx_queue = xQueueCreate(TASK_RS485_TX_QUEUE_LENGTH, sizeof(rs485_tx_msg_t));
    if (g_rs485_tx_queue == NULL) {
        return pdFAIL;
    }

    /* 创建 TX 发送任务 */
    if (xTaskCreate((TaskFunction_t)task_rs485_tx_run,
                    "Task_Rs485Tx",
                    TASK_RS485_TX_STACK_DEPTH,
                    NULL,
                    TASK_RS485_TX_PRIORITY,
                    &g_rs485_tx_task_handle) != pdPASS) {
        vQueueDelete(g_rs485_tx_queue);
        g_rs485_tx_queue = NULL;
        return pdFAIL;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        发送帧（入队，非阻塞）
*    @param        data 帧数据指针
*    @param        len  帧长度
*    @retval       pdPASS 入队成功
*    @retval       pdFAIL 入队失败（队列满超时或参数非法）
*    @note         将待发送帧拷贝到 TX 消息结构体后入队。
*                  队列满时等待最多 RS485_TX_ENQUEUE_TIMEOUT_MS，超时后丢弃。
*                  data 和 len 不允许为 NULL/0。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
BaseType_t rs485_tx_send(const uint8_t *data, uint16_t len)
{
    rs485_tx_msg_t msg;

    /* 参数校验 */
    if (data == NULL) {
        return pdFAIL;
    }
    if (len == 0U || len > RS485_TX_MSG_MAX_SIZE) {
        return pdFAIL;
    }

    /* 填充消息结构体 */
    (void)memcpy(msg.data, data, (size_t)len);
    msg.len = len;

    /* 入队 */
    if (xQueueSend(g_rs485_tx_queue, &msg, pdMS_TO_TICKS(RS485_TX_ENQUEUE_TIMEOUT_MS)) != pdPASS) {
        LOG_INFO("[TX] queue full, frame dropped (len=%u)", (unsigned int)len);
        return pdFAIL;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        紧急发送帧（旁路队列，临界区保护）
*    @param        data 帧数据指针
*    @param        len  帧长度
*    @retval       None
*    @note         用于紧急停止等需要立即发送的场景。
*                  挂起 TX 任务后直接调用 bsp_uart2_send()，通过临界区保护
*                  防止与 TX 任务中的发送操作冲突。
*                  MVP 阶段暂不使用，保留接口以备升级。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
void rs485_tx_send_emergency(const uint8_t *data, uint16_t len)
{
    if (data == NULL || len == 0U) {
        return;
    }

    /* 挂起 TX 任务，防止其同时操作 UART2 */
    (void)vTaskSuspend(g_rs485_tx_task_handle);

    /* 临界区保护，直接阻塞发送 */
    taskENTER_CRITICAL();
    bsp_uart2_send(data, len);
    taskEXIT_CRITICAL();

    /* 恢复 TX 任务 */
    (void)vTaskResume(g_rs485_tx_task_handle);
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        RS-485 TX 发送任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         阻塞等待 TX 队列消息。
*                  收到消息后：校验长度 → 喂狗 → bsp_uart2_send()。
*                  作为唯一调用 bsp_uart2_send() 的任务，消除多任务竞态。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
static void task_rs485_tx_run(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        rs485_tx_msg_t msg;

        /* 阻塞等待 TX 队列消息 */
        if (xQueueReceive(g_rs485_tx_queue, &msg, portMAX_DELAY) != pdPASS) {
            continue;
        }

        /* 有效性检查 */
        if (msg.len == 0U || msg.len > RS485_TX_MSG_MAX_SIZE) {
            continue;
        }

        /* 喂狗 */
        bsp_iwdg_feed();

        /* 阻塞发送（唯一调用者，天然无竞态） */
        bsp_uart2_send(msg.data, msg.len);
    }
}
