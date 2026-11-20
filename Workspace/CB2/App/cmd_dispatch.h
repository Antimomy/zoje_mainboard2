#ifndef __CMD_DISPATCH_H__
#define __CMD_DISPATCH_H__

#include <stdint.h>

#include "FreeRTOS.h"
#include "modbus_zdt.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 类型定义 ======== */

/*************************************************************************
*    @brief        命令处理函数类型（V1.1 正式版协议）
*    @param        id           指令 ID（帧中 FRAME_IDX_ID 字段值）
*    @param        type         类型 TP（bit7=ACK请求标志, bit6-0=帧类别）
*    @param        seq          序列号 SS（用于回复帧原样返回）
*    @param        content      数据区起始指针（content_len 为 0 时可传 NULL）
*    @param        content_len  数据区长度（**实际有效范围 0~255**，见下方 @warning）
*    @param        resp_buf     回复帧输出缓冲区（调用方保证至少 FRAME_BUF_SIZE 字节）
*    @param        resp_len     输出参数：回复帧有效字节数（0 表示无需回复）
*    @retval       pdPASS 命令处理成功, pdFAIL 处理失败
*    @note         处理函数内部使用 frame_builder 系列函数构造回复帧。
*                  回复帧目标地址统一为 DEV_ADDR_IPC(0x01)，经 CB1 透传。
*                  异步型命令回复 ACK 后由后台任务独立发送完成帧或异常帧。
*    @warning      content_len 为 uint8_t，与协议层允许的 FRAME_CONTENT_MAX(1015)
*                  不一致 (Q-15)。task_protocol.c 传参处有 (uint8_t) 强转，
*                  DL>255 的帧会被**静默截断**长度，命令解析结果不可预期。
*                  当前所有命令 DL 均 ≤255，尚未实际触发。修此问题需把
*                  content_len 全链路改为 uint16_t，属公共 API 变更，
*                  须经 PM/Arch 裁定后再动，本次仅标注不修改。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 新增 seq 参数适配 V1.1 正式版协议
**************************************************************************
*/
typedef BaseType_t (*cmd_handler_v2_fn_t)(uint8_t id, uint8_t type, uint8_t seq,
                                           const uint8_t *content, uint8_t content_len,
                                           uint8_t *resp_buf, uint16_t *resp_len);

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        命令分派入口（V1.1 正式版协议）
*    @param        id           指令 ID
*    @param        type         类型 TP（bit6-0 帧类别: 0x01=控制, 0x0C=查询）
*    @param        seq          序列号 SS
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区（至少 FRAME_BUF_SIZE 字节）
*    @param        resp_len     输出参数：回复帧有效长度（0 表示无回复帧）
*    @retval       pdPASS 命令已查表匹配并执行, pdFAIL 未知命令
*    @note         查表分派：遍历内建 g_cmd_table 查找匹配 id，
*                  根据 type 选择对应的 handler 调用。
*                  未知命令返回 pdFAIL，由调用方（task_protocol）处理。
*                  心跳（Id=0xFE/0xFF）不进入此函数，由 task_protocol 提前拦截。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 新增 seq 参数, 适配 V1.1 正式版协议
**************************************************************************
*/
BaseType_t cmd_dispatch(uint8_t id, uint8_t type, uint8_t seq,
                        const uint8_t *content, uint8_t content_len,
                        uint8_t *resp_buf, uint16_t *resp_len);

#ifdef __cplusplus
}
#endif

/* ======== 全局变量声明 ======== */

/** ZDT #1 转盘步进电机控制实例 (CH0, USART0), 定义在 cmd_dispatch.c */
extern modbus_zdt_t g_cmd_zdt_rotary;

/** ZDT #2 废针包裹电机控制实例 (CH1, USART1), 定义在 cmd_dispatch.c */
extern modbus_zdt_t g_cmd_zdt_wrap;

#endif /* __CMD_DISPATCH_H__ */
