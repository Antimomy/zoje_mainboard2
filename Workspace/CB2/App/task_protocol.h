#ifndef __TASK_PROTOCOL_H__
#define __TASK_PROTOCOL_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 协议处理任务优先级
 *  @note 低于 task_rs485（5），确保 RS-485 接收任务优先执行。
 *        优先级 4 与 TASK_PRIO_PROTOCOL 一致。
 */
#define TASK_PROTOCOL_PRIORITY         4U

/** 协议处理任务栈深度（字）
 *  @note 协议处理需要帧缓冲区（FRAME_BUF_SIZE=1024B）和函数调用栈，
 *        MODBUS 事务阻塞等深调用链需更大余量，
 *        分配 4 * configMINIMAL_STACK_SIZE = 2048B 以避免栈溢出。
 */
#define TASK_PROTOCOL_STACK_DEPTH      ((configSTACK_DEPTH_TYPE)(configMINIMAL_STACK_SIZE * 4U))

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化协议处理任务（V1.1 正式版协议）
*    @param        None
*    @retval       pdPASS 任务创建成功
*    @retval       pdFAIL 任务创建失败
*    @note         创建 task_protocol FreeRTOS 任务。
*                  该任务从 g_rs485_frame_queue 获取完整帧，
*                  路由分派：心跳 0xFE → 心跳回复, 紧急停止 0xF0 → 立即停止,
*                  控制 0x01 → cmd_dispatch, 查询 0x0C → cmd_dispatch。
*                  必须在 task_rs485_init() 之后、FreeRTOS 调度器启动前调用。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议
**************************************************************************
*/
BaseType_t task_protocol_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_PROTOCOL_H__ */
