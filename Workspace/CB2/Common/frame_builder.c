#include "frame_builder.h"
#include "checksum.h"

#include <string.h>

/* ======== 私有常量 ======== */

/** 异常帧附加信息最大长度（异常码 1B + 附加信息最多 127B = 128B 数据区） */
#define EXCEPTION_EXTRA_MAX  128U

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        通用帧组帧函数（V1.1 正式版协议）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        device       目标设备地址
*    @param        id           指令 ID
*    @param        seq          序列号 SS
*    @param        type         类型 TP
*    @param        content      数据区数据指针
*    @param        content_len  数据区长度（0~1015）
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         帧结构：[0x68|TT|II|SS|TP|DL_H|DL_L|DATA...|CS|0x16]
*                  DL_H/DL_L 由 content_len 自动填充大端序。
*                  校验范围：帧头至数据区末尾（7+DL 字节）。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 完全重写适配 V1.1 正式版协议
**************************************************************************
*/
uint16_t frame_build(uint8_t *buf, uint16_t buf_size,
                     uint8_t device, uint8_t id, uint8_t seq, uint8_t type,
                     const uint8_t *content, uint16_t content_len)
{
    uint16_t total_len;
    uint16_t csum_pos;

    /* 参数校验 */
    if (buf == NULL) {
        return 0U;
    }
    if (content_len > FRAME_CONTENT_MAX) {
        return 0U;
    }
    if ((content_len > 0U) && (content == NULL)) {
        return 0U;
    }

    total_len = FRAME_OVERHEAD + content_len;
    if (total_len > buf_size) {
        return 0U;
    }

    /* 构造帧固定字段 */
    buf[FRAME_IDX_HEADER] = FRAME_HEADER;
    buf[FRAME_IDX_DEVICE] = device;
    buf[FRAME_IDX_ID]     = id;
    buf[FRAME_IDX_SEQ]    = seq;
    buf[FRAME_IDX_TYPE]   = type;

    /* 填充 DL_H (高8位) + DL_L (低8位) — 大端序 */
    buf[FRAME_IDX_DL_H]   = (uint8_t)((content_len >> 8) & 0xFFU);
    buf[FRAME_IDX_DL_L]   = (uint8_t)(content_len & 0xFFU);

    /* 填充数据区 */
    if (content_len > 0U) {
        (void)memcpy(&buf[FRAME_IDX_CONTENT], content, content_len);
    }

    /* 计算并填入累加校验和（校验范围：帧头至数据区末尾，7+DL 字节） */
    csum_pos = total_len - 2U;
    buf[csum_pos] = checksum_calc(buf, (uint16_t)csum_pos);

    /* 填入帧尾 */
    buf[total_len - 1U] = FRAME_TAIL;

    return total_len;
}

/*************************************************************************
*    @brief        快捷组帧：ACK 帧（type=0x02）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_ACK(0x02), 数据区为空。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 协议
**************************************************************************
*/
uint16_t frame_build_ack(uint8_t *buf, uint16_t buf_size,
                         uint8_t id, uint8_t seq)
{
    return frame_build(buf, buf_size,
                       DEV_ADDR_IPC, id, seq, FRAME_TYPE_ACK,
                       NULL, 0U);
}

/*************************************************************************
*    @brief        快捷组帧：完成帧（type=0x03）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @param        content      数据区数据指针
*    @param        content_len  数据区长度
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_COMPLETE(0x03)。
*                  查询回复也使用此帧类型。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 协议
**************************************************************************
*/
uint16_t frame_build_complete(uint8_t *buf, uint16_t buf_size,
                              uint8_t id, uint8_t seq,
                              const uint8_t *content, uint16_t content_len)
{
    return frame_build(buf, buf_size,
                       DEV_ADDR_IPC, id, seq, FRAME_TYPE_COMPLETE,
                       content, content_len);
}

/*************************************************************************
*    @brief        快捷组帧：异常上报帧（type=0x06）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        id           指令 ID（关联指令 ID，无关联时填 0x00）
*    @param        seq          序列号
*    @param        err_code     异常码
*    @param        extra        附加信息
*    @param        extra_len    附加信息长度
*    @retval       组帧成功返回帧总长度，失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), 类型=FRAME_TYPE_EXCEPTION(0x06)。
*                  数据区=[err_code 1B][extra N]
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增
**************************************************************************
*/
uint16_t frame_build_exception(uint8_t *buf, uint16_t buf_size,
                               uint8_t id, uint8_t seq,
                               uint8_t err_code,
                               const uint8_t *extra, uint16_t extra_len)
{
    uint16_t total_data_len;
    /* static 避免栈溢出：异常帧数据区最大 128B，单任务线程安全 */
    static uint8_t data_buf[EXCEPTION_EXTRA_MAX + 1U];

    /* 参数校验: 附加信息不能超出最大值减 1（给异常码留 1 字节） */
    if (extra_len > EXCEPTION_EXTRA_MAX) {
        return 0U;
    }
    if ((extra_len > 0U) && (extra == NULL)) {
        return 0U;
    }

    /* 组装数据区: [异常码 1B][附加信息 N] */
    total_data_len = 1U + extra_len;
    data_buf[0] = err_code;
    if (extra_len > 0U) {
        (void)memcpy(&data_buf[1U], extra, extra_len);
    }

    return frame_build(buf, buf_size,
                       DEV_ADDR_IPC, id, seq, FRAME_TYPE_EXCEPTION,
                       data_buf, total_data_len);
}

/*************************************************************************
*    @brief        快捷组帧：心跳回复帧（type=0x05）
*    @param        buf          输出缓冲区指针
*    @param        buf_size     缓冲区容量（字节）
*    @param        seq          序列号（回显心跳请求帧的 SS）
*    @param        fw_major     CB2 固件主版本号
*    @param        fw_minor     CB2 固件次版本号
*    @param        status       CB2 状态字节（bit0=忙, bit1=故障, bit2~7=0）
*    @retval       组帧成功返回帧总长度（13B），失败返回 0
*    @note         目标=DEV_ADDR_IPC(0x01), id=0xFF, type=0x05, 数据区=4B 固定。
*                  数据区排布: [来源标识 1B][CB2主版本 1B][CB2次版本 1B][CB2状态 1B]
*                  来源标识由本函数内部固定填 HEARTBEAT_SRC_CB2(0x04)，调用方无需传入。
*                  帧结构: [0x68|0x01|0xFF|SS|0x05|0x00|0x04|04|VER_H|VER_L|STA|CS|0x16]
*                  校验范围: 偏移 0~10（不含 CS 与帧尾），由 frame_build 统一计算。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增
*    @date         2026/09/15 CHG-027: 数据区语义改为 CB2 自身版本+状态，来源标识内置 0x04
**************************************************************************
*/
uint16_t frame_build_heartbeat_reply(uint8_t *buf, uint16_t buf_size,
                                     uint8_t seq,
                                     uint8_t fw_major, uint8_t fw_minor,
                                     uint8_t status)
{
    uint8_t data[4U];

    data[0] = HEARTBEAT_SRC_CB2;   /* 来源标识固定 0x04（CB2），不随调用方变化 */
    data[1] = fw_major;
    data[2] = fw_minor;
    data[3] = status;

    return frame_build(buf, buf_size,
                       DEV_ADDR_IPC, CMD_ID_HEARTBEAT_RSP, seq,
                       FRAME_TYPE_HEARTBEAT_RSP,
                       data, 4U);
}
