#ifndef TASK_RS485_TX_H
#define TASK_RS485_TX_H

#include "FreeRTOS.h"
#include "queue.h"

/* ======== 宏定义 ======== */

/** TX 消息缓冲区大小：256B 足够容纳所有 CB2 响应帧 */
#define RS485_TX_MSG_MAX_SIZE         256U

/** TX 队列深度 */
#define TASK_RS485_TX_QUEUE_LENGTH    8U

/** TX 任务栈深度 */
#define TASK_RS485_TX_STACK_DEPTH     ((configSTACK_DEPTH_TYPE)(configMINIMAL_STACK_SIZE * 2U))

/** TX 任务优先级（比 task_protocol 低一级） */
#define TASK_RS485_TX_PRIORITY        5U

/** 入队超时：正常帧等待 50ms 后丢弃 */
#define RS485_TX_ENQUEUE_TIMEOUT_MS   50U

/* ======== 类型定义 ======== */

/*************************************************************************
*    @brief        RS-485 TX 消息结构体
*    @note         比 RX 消息 (rs485_frame_msg_t, 1026B) 更小，节省队列内存。
*                  (4 x (256 + 2) = 1032B)
**************************************************************************
*/
typedef struct {
    uint8_t  data[RS485_TX_MSG_MAX_SIZE];   /* 帧数据缓冲区 */
    uint16_t len;                            /* 帧数据有效长度 */
} rs485_tx_msg_t;

/* ======== 全局变量声明 ======== */

/** TX 队列句柄（全局，供所有生产者访问） */
extern QueueHandle_t g_rs485_tx_queue;

/** TX 任务句柄（全局，供紧急发送旁路使用） */
extern TaskHandle_t  g_rs485_tx_task_handle;

/* ======== 公有函数声明 ======== */

/*************************************************************************
*    @brief        初始化 RS-485 TX 模块
*    @param        None
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 队列或任务创建失败
*    @note         创建 TX 队列 + TX 发送任务。
*                  必须在 bsp_uart2_init() 之后、调度器启动前调用。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
BaseType_t task_rs485_tx_init(void);

/*************************************************************************
*    @brief        发送帧（入队，非阻塞）
*    @param        data 帧数据指针
*    @param        len  帧长度
*    @retval       pdPASS 入队成功
*    @retval       pdFAIL 入队失败（队列满超时）
*    @note         将待发送帧入队，由 task_rs485_tx 异步发送。
*                  队列满时等待最多 RS485_TX_ENQUEUE_TIMEOUT_MS，超时后丢弃。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
BaseType_t rs485_tx_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        紧急发送帧（旁路队列，临界区保护）
*    @param        data 帧数据指针
*    @param        len  帧长度
*    @retval       None
*    @note         用于紧急停止等需要立即发送的场景。
*                  直接调用 bsp_uart2_send()，通过临界区避免与 TX 任务冲突。
*                  注意：此函数会阻塞直到发送完成。
*                  根据 MVP 简化方案，当前未使用，预留接口。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
void rs485_tx_send_emergency(const uint8_t *data, uint16_t len);

#endif /* TASK_RS485_TX_H */
