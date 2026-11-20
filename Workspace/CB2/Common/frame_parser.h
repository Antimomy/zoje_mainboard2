#ifndef __FRAME_PARSER_H__
#define __FRAME_PARSER_H__

#include <stdint.h>
#include "proto_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

#define FRAME_PARSER_TIMEOUT_MS    100U    /* 帧间超时阈值 100ms */

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        帧解析器状态枚举（V1.1 正式版协议，基于 DL 的状态机）
*    @note         IDLE:              等待帧头 0x68
*                  HEAD_FOUND:        已检测帧头，正在收集固定头部
*                                    （TT/II/SS/TP/DL_H/DL_L 共 6 字节）
*                  COLLECTING:        已获取 DL，正在收集数据区 + CS + 帧尾
*                                    共 DL + 2 字节
*                  PARSE_VERIFY:      候选帧接收完成，等待上层验证校验和
*                  COMPLETE:          完整且校验通过的帧已就绪
*                  ERROR:             错误（超时/溢出/校验失败/帧长不合法）
**************************************************************************
*/
typedef enum {
    FRAME_PARSER_IDLE = 0,
    FRAME_PARSER_HEAD_FOUND,
    FRAME_PARSER_COLLECTING,
    FRAME_PARSER_VERIFY,
    FRAME_PARSER_COMPLETE,
    FRAME_PARSER_ERROR
} frame_parser_state_t;

/* ======== 错误码 ======== */

#define FRAME_PARSER_ERR_NONE           0U  /* 无错误 */
#define FRAME_PARSER_ERR_TIMEOUT        1U  /* 帧间超时（>100ms） */
#define FRAME_PARSER_ERR_OVERFLOW       2U  /* 缓冲区溢出 */
#define FRAME_PARSER_ERR_BAD_CHECKSUM   3U  /* 校验和不匹配 */
#define FRAME_PARSER_ERR_BAD_FRAME      4U  /* 帧长不合法（<9 字节或 DL>1015） */

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        帧解析器实例结构体
*    @note         非线程安全，调用方需自行保证单线程访问。
*                  V1.1 正式版协议含 DL 字段，解析器根据 DL 提前计算帧总长度。
**************************************************************************
*/
typedef struct {
    frame_parser_state_t state;             /* 当前解析状态 */
    uint8_t  buffer[FRAME_BUF_SIZE];        /* 帧数据缓冲区（最大 1024B） */
    uint16_t index;                         /* 当前写入位置（=已接收字节数） */
    uint16_t expected_len;                  /* DL 获取后计算的期望帧总长度（= 9 + DL） */
    uint32_t last_byte_tick;                /* 最后接收字节的时刻（ms） */
    uint8_t  error_code;                    /* 最后一次错误码 */
} frame_parser_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化帧解析器
*    @param        parser 帧解析器实例指针
*    @retval       None
*    @note         将解析器置为 IDLE 状态，清空缓冲区
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
void frame_parser_init(frame_parser_t *parser);

/*************************************************************************
*    @brief        向解析器喂入一个字节
*    @param        parser  帧解析器实例指针
*    @param        byte    接收到的字节
*    @param        tick_ms 当前系统毫秒时间戳，用于帧间超时检测
*    @retval       解析器当前状态
*    @note         若 parser 处于 COMPLETE 或 ERROR，首次调用会自动 reset 再处理。
*                 tick_ms 应为单调递增的毫秒计数器，由调用方提供。
*                 帧间超时：HEAD_FOUND 或 COLLECTING 状态下，相邻字节间隔 >100ms 触发错误。
*                 DL 获取后计算 expected_len = 9 + DL，直接批量接收，提高效率。
*                 VERIFY 状态下不自动验证校验和，由调用方主动调用 frame_parser_verify_checksum()。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 基于 DL 的状态机适配 V1.1 正式版协议
**************************************************************************
*/
frame_parser_state_t frame_parser_feed(frame_parser_t *parser,
                                        uint8_t byte, uint32_t tick_ms);

/*************************************************************************
*    @brief        对当前候选帧执行校验和验证
*    @param        parser 帧解析器实例指针
*    @retval       FRAME_PARSER_COMPLETE = 校验通过
*    @retval       FRAME_PARSER_ERROR    = 校验失败
*    @note         仅在 FRAME_PARSER_VERIFY 状态下调用有效。
*                  校验范围：buffer[0 .. index-3]（帧头到数据区末尾）。
*                  比对 buffer[index-2]（校验和字段）。
*                  校验通过进入 COMPLETE，失败进入 ERROR。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
frame_parser_state_t frame_parser_verify_checksum(frame_parser_t *parser);

/*************************************************************************
*    @brief        获取当前解析状态
*    @param        parser 帧解析器实例指针
*    @retval       当前状态枚举值
*    @note         线程安全的只读查询
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
frame_parser_state_t frame_parser_get_state(const frame_parser_t *parser);

/*************************************************************************
*    @brief        获取最后一次错误码
*    @param        parser 帧解析器实例指针
*    @retval       错误码
*    @note         仅在 FRAME_PARSER_ERROR 状态下有效
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
uint8_t frame_parser_get_error(const frame_parser_t *parser);

/*************************************************************************
*    @brief        取出帧数据指针
*    @param        parser 帧解析器实例指针
*    @param        len    输出参数：帧数据总长度（含帧头至帧尾全部字节）
*    @retval       指向帧数据缓冲区的只读指针
*    @note         在 VERIFY 状态下：返回缓冲区指针但不复位（peek 模式），
*                  用于调用方在校验前检查设备地址等字段。
*                  在 COMPLETE 状态下：返回缓冲区指针并自动复位解析器。
*                  返回的指针在下次 feed 或 reset 调用前有效。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
const uint8_t *frame_parser_get_frame(frame_parser_t *parser, uint16_t *len);

/*************************************************************************
*    @brief        手动复位帧解析器
*    @param        parser 帧解析器实例指针
*    @retval       None
*    @note         将解析器重置为 IDLE 状态，清空缓冲区和错误码。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
void frame_parser_reset(frame_parser_t *parser);

#ifdef __cplusplus
}
#endif

#endif /* __FRAME_PARSER_H__ */
