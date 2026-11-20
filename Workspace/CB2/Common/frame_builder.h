#ifndef __FRAME_BUILDER_H__
#define __FRAME_BUILDER_H__

#include <stdint.h>
#include "proto_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        通用帧组帧函数（V1.1 正式版协议）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        device       目标设备地址（发往目标）
*    @param        id           指令 ID
*    @param        seq          序列号 SS
*    @param        type         类型 TP（bit7=ACK请求标志, bit6-0=帧类别）
*    @param        content      数据区数据指针（content_len=0 时可传 NULL）
*    @param        content_len  数据区长度（0~1015）
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         帧结构：[0x68|TT|II|SS|TP|DL_H|DL_L|DATA...|CS|0x16]
*                  校验范围：帧头(0x68)至数据区末尾（7+DL 字节）。
*                  CS 由函数自动计算填入。
*                  DL 会自动从 content_len 计算并填充 DL_H/DL_L（大端序）。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议，新增 seq 和 DL 字段
**************************************************************************
*/
uint16_t frame_build(uint8_t *buf, uint16_t buf_size,
                     uint8_t device, uint8_t id, uint8_t seq, uint8_t type,
                     const uint8_t *content, uint16_t content_len);

/*************************************************************************
*    @brief        快捷组帧：ACK 帧（type=0x02）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID（与请求帧相同）
*    @param        seq          序列号（与请求帧相同）
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_ACK(0x02), 数据区为空(0B)。
*                  帧格式：[0x68|0x01|id|seq|0x02|0x00|0x00|CS|0x16]
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 协议，新增 seq，数据区固定为空
**************************************************************************
*/
uint16_t frame_build_ack(uint8_t *buf, uint16_t buf_size,
                         uint8_t id, uint8_t seq);

/*************************************************************************
*    @brief        快捷组帧：完成帧（type=0x03）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID（与请求帧相同）
*    @param        seq          序列号（与请求帧相同）
*    @param        content      数据区数据指针（content_len=0 时可传 NULL）
*    @param        content_len  数据区长度
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_COMPLETE(0x03)。
*                  用于命令执行完成后的回复，查询回复也使用此帧类型。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 协议，新增 seq
**************************************************************************
*/
uint16_t frame_build_complete(uint8_t *buf, uint16_t buf_size,
                              uint8_t id, uint8_t seq,
                              const uint8_t *content, uint16_t content_len);

/*************************************************************************
*    @brief        快捷组帧：异常上报帧（type=0x06）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID（关联指令 ID，无关联时填 0x00）
*    @param        seq          序列号（关联事务序列号，主动异常可为 0x00）
*    @param        err_code     异常码（见 EXC_* 定义）
*    @param        extra        附加信息（extra_len=0 时可传 NULL）
*    @param        extra_len    附加信息长度
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_EXCEPTION(0x06)。
*                  数据区格式：[异常码 1B][附加信息 N]。
*                  指令执行失败或主动异常上报。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增，替代旧 frame_build_error
**************************************************************************
*/
uint16_t frame_build_exception(uint8_t *buf, uint16_t buf_size,
                               uint8_t id, uint8_t seq,
                               uint8_t err_code,
                               const uint8_t *extra, uint16_t extra_len);

/*************************************************************************
*    @brief        快捷组帧：心跳回复帧（type=0x05）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        seq          序列号（回显心跳请求帧的 SS）
*    @param        fw_major     CB2 固件主版本号
*    @param        fw_minor     CB2 固件次版本号
*    @param        status       CB2 状态字节（bit0=忙, bit1=故障, bit2~7=0）
*    @retval       组帧成功返回帧总长度（13B），失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), id=0xFF, type=0x05, 数据区固定 4B。
*                  数据区: [来源标识 0x04][CB2主版本 1B][CB2次版本 1B][CB2状态 1B]
*                  来源标识 0x04 由函数内部固定填充，调用方无需传入。
*                  帧结构: [0x68|0x01|0xFF|SS|0x05|0x00|0x04|04|VER_H|VER_L|STA|CS|0x16]
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增，替代旧 frame_build_heartbeat_status
*    @date         2026/09/15 CHG-027: 数据区语义改为 CB2 自身版本+状态
**************************************************************************
*/
uint16_t frame_build_heartbeat_reply(uint8_t *buf, uint16_t buf_size,
                                     uint8_t seq,
                                     uint8_t fw_major, uint8_t fw_minor,
                                     uint8_t status);

#ifdef __cplusplus
}
#endif

#endif /* __FRAME_BUILDER_H__ */
