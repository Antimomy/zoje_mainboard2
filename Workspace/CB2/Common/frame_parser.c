#include "frame_parser.h"
#include "checksum.h"
#include "SEGGER_RTT.h"

#include "bsp_iwdg.h"

/* ======== 硬件无关的空指针返回 ======== */

#ifndef NULL
#define NULL ((void *)0)
#endif

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化帧解析器
*    @param        parser 帧解析器实例指针
*    @retval       None
*    @note         将解析器置为 IDLE 状态，清空缓冲区
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
void frame_parser_init(frame_parser_t *parser)
{
    if (parser == NULL) {
        return;
    }

    parser->state           = FRAME_PARSER_IDLE;
    parser->index           = 0U;
    parser->expected_len    = 0U;
    parser->last_byte_tick  = 0U;
    parser->error_code      = FRAME_PARSER_ERR_NONE;

    /* 缓冲区不主动清零，由 index 控制有效范围 */
}

/*************************************************************************
*    @brief        向解析器喂入一个字节
*    @param        parser  帧解析器实例指针
*    @param        byte    接收到的字节
*    @param        tick_ms 当前系统毫秒时间戳，用于帧间超时检测
*    @retval       解析器当前状态
*    @note         V1.1 正式版协议基于 DL 的 6 状态状态机:
*                  IDLE        → 搜帧头 0x68
*                  HEAD_FOUND  → 收集 6 字节固定头部, 获取 DL 后计算期望总长
*                  COLLECTING  → 按期望总长收集剩余字节, 收齐后验证帧尾 0x16
*                  VERIFY      → 等待上层校验和验证
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 基于 DL 的状态机适配 V1.1 正式版协议
**************************************************************************
*/
frame_parser_state_t frame_parser_feed(frame_parser_t *parser, uint8_t byte, uint32_t tick_ms)
{
    //SEGGER_RTT_printf(0, "[DIAG] FRAME_PARSE_ENTER\n");
    bsp_iwdg_feed();
    uint32_t tick_diff;

    if (parser == NULL) {
        return FRAME_PARSER_ERROR;
    }

    /* 若处于完成或错误状态，先自动复位再继续 */
    if ((parser->state == FRAME_PARSER_COMPLETE) || (parser->state == FRAME_PARSER_ERROR)) {
        frame_parser_reset(parser);
    }

    /* 帧间超时检测：HEAD_FOUND 或 COLLECTING 状态下检查字节间隔 */
    if ((parser->state == FRAME_PARSER_HEAD_FOUND) || (parser->state == FRAME_PARSER_COLLECTING)) {
        /* 处理 tick 回绕 */
        if (tick_ms >= parser->last_byte_tick) {
            tick_diff = tick_ms - parser->last_byte_tick;
        } else {
            tick_diff = (0xFFFFFFFFUL - parser->last_byte_tick) + tick_ms + 1UL;
        }

        if (tick_diff > FRAME_PARSER_TIMEOUT_MS) {
            parser->state       = FRAME_PARSER_ERROR;
            parser->error_code  = FRAME_PARSER_ERR_TIMEOUT;
            parser->last_byte_tick = tick_ms;
            return FRAME_PARSER_ERROR;
        }
    }

    /* 更新最后接收时刻 */
    parser->last_byte_tick = tick_ms;

    /* 根据当前状态处理字节 */
    switch (parser->state) {

    /* ====== IDLE: 等待帧头 0x68 ====== */
    case FRAME_PARSER_IDLE:
        if (byte == FRAME_HEADER) {
            parser->buffer[0] = byte;
            parser->index = 1U;
            parser->expected_len = 0U;
            parser->state = FRAME_PARSER_HEAD_FOUND;
        }
        /* 非帧头字节静默丢弃，保持 IDLE */
        break;

    /* ====== HEAD_FOUND: 已检测帧头，收集 6 字节固定头部（TT/II/SS/TP/DL_H/DL_L） ====== */
    case FRAME_PARSER_HEAD_FOUND:
        /* 存储字节 */
        if (parser->index < FRAME_BUF_SIZE) {
            parser->buffer[parser->index] = byte;
            parser->index++;
        } else {
            parser->state      = FRAME_PARSER_ERROR;
            parser->error_code = FRAME_PARSER_ERR_OVERFLOW;
            break;
        }

        /* 检查是否已收齐 7 字节（帧头 + 6 字节固定头 = TT/II/SS/TP/DL_H/DL_L） */
        if (parser->index >= FRAME_IDX_CONTENT) {
            uint16_t dl;

            /* 读取 DL = DL_H << 8 | DL_L */
            dl = ((uint16_t)parser->buffer[FRAME_IDX_DL_H] << 8)
               |  (uint16_t)parser->buffer[FRAME_IDX_DL_L];

            /* 校验 DL 范围: 0x0000 ~ 0x03F7 (1015) */
            if (dl > FRAME_CONTENT_MAX) {
                /* DL 超过最大数据区长度，帧非法 */
                parser->state      = FRAME_PARSER_ERROR;
                parser->error_code = FRAME_PARSER_ERR_BAD_FRAME;
                break;
            }

            /* 计算期望帧总长度 = 9 (固定开销) + DL */
            parser->expected_len = FRAME_OVERHEAD + dl;

            /* 进入 COLLECTING 状态：按期望总长收集剩余字节 */
            parser->state = FRAME_PARSER_COLLECTING;
        }
        /* 否则保持 HEAD_FOUND（还在收固定头部: TT/II/SS/TP/DL_H/DL_L） */
        break;

    /* ====== COLLECTING: 按期望总长收集数据区 + CS + 帧尾 ====== */
    case FRAME_PARSER_COLLECTING:
        /* 存储字节 */
        if (parser->index < FRAME_BUF_SIZE) {
            parser->buffer[parser->index] = byte;
            parser->index++;
        } else {
            parser->state      = FRAME_PARSER_ERROR;
            parser->error_code = FRAME_PARSER_ERR_OVERFLOW;
            break;
        }

        /* 检查是否收齐期望帧长度 */
        if (parser->index >= parser->expected_len) {
            /* 验证帧尾必须为 0x16 */
            if (parser->buffer[parser->index - 1U] == FRAME_TAIL) {
                parser->state = FRAME_PARSER_VERIFY;
            } else {
                /* 帧尾不匹配，非法帧 */
                parser->state      = FRAME_PARSER_ERROR;
                parser->error_code = FRAME_PARSER_ERR_BAD_FRAME;
            }
        }
        /* 否则保持 COLLECTING，继续收集 */
        break;

    /* ====== VERIFY: 等待上层验证校验和 ====== */
    case FRAME_PARSER_VERIFY:
        /* VERIFY 状态下不自动做任何处理，等待调用方主动调用
         * frame_parser_verify_checksum() 完成校验和验证 */
        break;

    /* ====== COMPLETE / ERROR: 不应到达此处（前面已自动复位） ====== */
    default:
        break;
    }

    return parser->state;
}

/*************************************************************************
*    @brief        对当前候选帧执行校验和验证
*    @param        parser 帧解析器实例指针
*    @retval       FRAME_PARSER_COMPLETE = 校验通过
*    @retval       FRAME_PARSER_ERROR    = 校验失败
*    @note         仅在 FRAME_PARSER_VERIFY 状态下调用有效。
*                  校验范围：buffer[0 .. index-3]（帧头到数据区末尾）。
*                  比对 buffer[index-2]（校验和字段）。
*                  校验失败后直接进入 ERROR，不回溯搜索下一个 0x68。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
frame_parser_state_t frame_parser_verify_checksum(frame_parser_t *parser)
{
    uint16_t checksum_len;
    uint8_t  checksum_byte;
    uint16_t i;
    (void)i;

    if (parser == NULL) {
        //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: parser is NULL\n");
        return FRAME_PARSER_ERROR;
    }

    if (parser->state != FRAME_PARSER_VERIFY) {
        //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: not in VERIFY state (state=%d)\n", parser->state);
        return parser->state;
    }

    if (parser->index < FRAME_MIN_LEN) {
        //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: frame too short (index=%d, min=%d)\n",
        //                  parser->index, FRAME_MIN_LEN);
        parser->state      = FRAME_PARSER_ERROR;
        parser->error_code = FRAME_PARSER_ERR_BAD_FRAME;
        return FRAME_PARSER_ERROR;
    }

    /* 校验范围：帧头到数据区末尾（不含校验和字段和帧尾） */
    /* buffer[0 .. index-3] 为校验范围, buffer[index-2] 为校验和字段, buffer[index-1] 为帧尾 */
    checksum_byte = parser->buffer[parser->index - 2U];
    checksum_len  = parser->index - 2U;

    //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: frame_len=%d, checksum_len=%d, checksum_byte=0x%02X\n",
    //                  parser->index, checksum_len, checksum_byte);

    /* 打印完整帧数据，便于对照 */
    //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: full frame [0..%d]: ", parser->index - 1);
    //for (i = 0U; i < parser->index; i++) {
    //    SEGGER_RTT_printf(0, "%02X ", parser->buffer[i]);
    //}
    //SEGGER_RTT_printf(0, "\n");

    if (checksum_verify(parser->buffer, checksum_len, checksum_byte) == 0U) {
        /* 校验和不匹配：进入 ERROR，下次 feed 自动复位 */
        //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: checksum FAIL\n");
        parser->state      = FRAME_PARSER_ERROR;
        parser->error_code = FRAME_PARSER_ERR_BAD_CHECKSUM;
        return FRAME_PARSER_ERROR;
    }

    /* 校验通过 */
    //SEGGER_RTT_printf(0, "[FRAME-PARSER] verify_checksum: checksum PASS\n");
    parser->state = FRAME_PARSER_COMPLETE;
    return FRAME_PARSER_COMPLETE;
}

/*************************************************************************
*    @brief        获取当前解析状态
*    @param        parser 帧解析器实例指针
*    @retval       当前状态枚举值
*    @note         线程安全的只读查询
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
frame_parser_state_t frame_parser_get_state(const frame_parser_t *parser)
{
    if (parser == NULL) {
        return FRAME_PARSER_ERROR;
    }

    return parser->state;
}

/*************************************************************************
*    @brief        获取最后一次错误码
*    @param        parser 帧解析器实例指针
*    @retval       错误码
*    @note         仅在 FRAME_PARSER_ERROR 状态下有效
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
uint8_t frame_parser_get_error(const frame_parser_t *parser)
{
    if (parser == NULL) {
        return FRAME_PARSER_ERR_NONE;
    }

    return parser->error_code;
}

/*************************************************************************
*    @brief        取出帧数据指针
*    @param        parser 帧解析器实例指针
*    @param        len    输出参数：帧数据总长度
*    @retval       指向帧数据缓冲区的只读指针
*    @note         在 VERIFY 状态下：返回缓冲区指针但不复位（peek 模式）。
*                  在 COMPLETE 状态下：返回缓冲区指针并自动复位解析器。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
const uint8_t *frame_parser_get_frame(frame_parser_t *parser, uint16_t *len)
{
    if ((parser == NULL) || (len == NULL)) {
        return NULL;
    }

    /* 在 VERIFY 状态下：允许 peek（不复位），用于上层检查设备地址等字段 */
    if (parser->state == FRAME_PARSER_VERIFY) {
        *len = parser->index;
        return parser->buffer;
    }

    /* 仅在 COMPLETE 状态下执行取出并复位 */
    if (parser->state != FRAME_PARSER_COMPLETE) {
        *len = 0U;
        return NULL;
    }

    *len = parser->index;
    /* 记录帧数据指针（reset 前取出） */
    {
        const uint8_t *frame = parser->buffer;

        /* 取出帧后自动复位，准备接收下一帧 */
        frame_parser_reset(parser);

        return frame;
    }
}

/*************************************************************************
*    @brief        手动复位帧解析器
*    @param        parser 帧解析器实例指针
*    @retval       None
*    @note         将解析器重置为 IDLE 状态，清空缓冲区和错误码。
*                  last_byte_tick 保持原值，避免复位后立即收到数据触发虚假超时。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
void frame_parser_reset(frame_parser_t *parser)
{
    if (parser == NULL) {
        return;
    }

    parser->state         = FRAME_PARSER_IDLE;
    parser->index         = 0U;
    parser->expected_len  = 0U;
    parser->error_code    = FRAME_PARSER_ERR_NONE;
    /* last_byte_tick 保持原值，避免复位后立即收到数据触发虚假超时 */
}
