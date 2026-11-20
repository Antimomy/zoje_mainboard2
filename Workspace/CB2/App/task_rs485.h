#ifndef __TASK_RS485_H__
#define __TASK_RS485_H__

#include <stdint.h>

#include "proto_types.h"

#include "FreeRTOS.h"
#include "queue.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

#define TASK_RS485_PRIORITY            5U
#define TASK_RS485_STACK_DEPTH         ((configSTACK_DEPTH_TYPE)(configMINIMAL_STACK_SIZE * 2U))
#define TASK_RS485_FRAME_QUEUE_LENGTH  8U

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        RS-485 帧消息结构体（V1.1 正式版协议）
*    @note         用于 FreeRTOS 队列在 task_rs485 与 task_protocol 之间传递完整帧。
*                  缓冲区大小为 FRAME_BUF_SIZE (1024B)，足够容纳最长帧。
**************************************************************************
*/
typedef struct {
    uint8_t  data[FRAME_BUF_SIZE];      /* 帧数据缓冲区（最大 1024B） */
    uint16_t len;                       /* 帧数据有效长度（字节） */
} rs485_frame_msg_t;

/* ======== 全局变量声明 ======== */

/** RS-485 帧消息队列句柄，task_protocol 通过此队列接收完整帧 */
extern QueueHandle_t g_rs485_frame_queue;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 RS-485 接收任务模块
*    @param        None
*    @retval       pdPASS 初始化成功（队列和任务均已创建）
*    @retval       pdFAIL 初始化失败（队列创建失败或任务创建失败）
*    @note         初始化内部帧解析器、创建帧消息队列、创建 FreeRTOS 任务。
*                  必须在 bsp_uart2_init() 之后、FreeRTOS 调度器启动前调用。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
BaseType_t task_rs485_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_RS485_H__ */
