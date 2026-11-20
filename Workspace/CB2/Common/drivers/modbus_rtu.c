#include "modbus_rtu.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"

#include <stddef.h>
#include <stdint.h>

/* ======== 私有宏定义 ======== */

/* MODBUS RTU 帧内字段偏移 */
#define MODBUS_FRAME_ADDR_IDX       0U
#define MODBUS_FRAME_FUNC_IDX       1U
#define MODBUS_FRAME_DATA_IDX       2U

/* 功能码 0x03 请求帧固定长度（不含 CRC） */
#define MODBUS_REQ_LEN_03           6U    /* addr + func + reg(2) + count(2) */

/* 功能码 0x05/0x06 请求帧固定长度（不含 CRC） */
#define MODBUS_REQ_LEN_0506         6U    /* addr + func + addr(2) + val(2) */

/* 功能码 0x10 请求帧固定开销（不含 CRC 和可变数据） */
#define MODBUS_REQ_FIXED_10         7U    /* addr + func + start(2) + count(2) + byte_count(1) */

/* 响应帧期望长度 */
#define MODBUS_RESP_LEN_03_BASE     5U    /* addr + func + byte_count(1) + crc(2), 不含数据 */
#define MODBUS_RESP_LEN_ECHO        8U    /* addr + func + data(4) + crc(2) = 8, 用于 0x05/0x06/0x10 */
#define MODBUS_RESP_LEN_EXCEPTION   5U    /* addr + func|0x80 + code(1) + crc(2) = 5 */

/* CRC-16 多项式 */
#define MODBUS_CRC_POLY             0xA001U

/* CRC-16 初始值 */
#define MODBUS_CRC_INIT             0xFFFFU

/* ======== 私有 CRC 查找表 ======== */

/*************************************************************************
*    @brief        预计算的 CRC-16 查找表（256 项）
*    @note         多项式 0x8005（反转 0xA001），在编译时静态初始化
**************************************************************************
*/
static const uint16_t modbus_crc_table[256] = {
    0x0000U, 0xC0C1U, 0xC181U, 0x0140U, 0xC301U, 0x03C0U, 0x0280U, 0xC241U,
    0xC601U, 0x06C0U, 0x0780U, 0xC741U, 0x0500U, 0xC5C1U, 0xC481U, 0x0440U,
    0xCC01U, 0x0CC0U, 0x0D80U, 0xCD41U, 0x0F00U, 0xCFC1U, 0xCE81U, 0x0E40U,
    0x0A00U, 0xCAC1U, 0xCB81U, 0x0B40U, 0xC901U, 0x09C0U, 0x0880U, 0xC841U,
    0xD801U, 0x18C0U, 0x1980U, 0xD941U, 0x1B00U, 0xDBC1U, 0xDA81U, 0x1A40U,
    0x1E00U, 0xDEC1U, 0xDF81U, 0x1F40U, 0xDD01U, 0x1DC0U, 0x1C80U, 0xDC41U,
    0x1400U, 0xD4C1U, 0xD581U, 0x1540U, 0xD701U, 0x17C0U, 0x1680U, 0xD641U,
    0xD201U, 0x12C0U, 0x1380U, 0xD341U, 0x1100U, 0xD1C1U, 0xD081U, 0x1040U,
    0xF001U, 0x30C0U, 0x3180U, 0xF141U, 0x3300U, 0xF3C1U, 0xF281U, 0x3240U,
    0x3600U, 0xF6C1U, 0xF781U, 0x3740U, 0xF501U, 0x35C0U, 0x3480U, 0xF441U,
    0x3C00U, 0xFCC1U, 0xFD81U, 0x3D40U, 0xFF01U, 0x3FC0U, 0x3E80U, 0xFE41U,
    0xFA01U, 0x3AC0U, 0x3B80U, 0xFB41U, 0x3900U, 0xF9C1U, 0xF881U, 0x3840U,
    0x2800U, 0xE8C1U, 0xE981U, 0x2940U, 0xEB01U, 0x2BC0U, 0x2A80U, 0xEA41U,
    0xEE01U, 0x2EC0U, 0x2F80U, 0xEF41U, 0x2D00U, 0xEDC1U, 0xEC81U, 0x2C40U,
    0xE401U, 0x24C0U, 0x2580U, 0xE541U, 0x2700U, 0xE7C1U, 0xE681U, 0x2640U,
    0x2200U, 0xE2C1U, 0xE381U, 0x2340U, 0xE101U, 0x21C0U, 0x2080U, 0xE041U,
    0xA001U, 0x60C0U, 0x6180U, 0xA141U, 0x6300U, 0xA3C1U, 0xA281U, 0x6240U,
    0x6600U, 0xA6C1U, 0xA781U, 0x6740U, 0xA501U, 0x65C0U, 0x6480U, 0xA441U,
    0x6C00U, 0xACC1U, 0xAD81U, 0x6D40U, 0xAF01U, 0x6FC0U, 0x6E80U, 0xAE41U,
    0xAA01U, 0x6AC0U, 0x6B80U, 0xAB41U, 0x6900U, 0xA9C1U, 0xA881U, 0x6840U,
    0x7800U, 0xB8C1U, 0xB981U, 0x7940U, 0xBB01U, 0x7BC0U, 0x7A80U, 0xBA41U,
    0xBE01U, 0x7EC0U, 0x7F80U, 0xBF41U, 0x7D00U, 0xBDC1U, 0xBC81U, 0x7C40U,
    0xB401U, 0x74C0U, 0x7580U, 0xB541U, 0x7700U, 0xB7C1U, 0xB681U, 0x7640U,
    0x7200U, 0xB2C1U, 0xB381U, 0x7340U, 0xB101U, 0x71C0U, 0x7080U, 0xB041U,
    0x5000U, 0x90C1U, 0x9181U, 0x5140U, 0x9301U, 0x53C0U, 0x5280U, 0x9241U,
    0x9601U, 0x56C0U, 0x5780U, 0x9741U, 0x5500U, 0x95C1U, 0x9481U, 0x5440U,
    0x9C01U, 0x5CC0U, 0x5D80U, 0x9D41U, 0x5F00U, 0x9FC1U, 0x9E81U, 0x5E40U,
    0x5A00U, 0x9AC1U, 0x9B81U, 0x5B40U, 0x9901U, 0x59C0U, 0x5880U, 0x9841U,
    0x8801U, 0x48C0U, 0x4980U, 0x8941U, 0x4B00U, 0x8BC1U, 0x8A81U, 0x4A40U,
    0x4E00U, 0x8EC1U, 0x8F81U, 0x4F40U, 0x8D01U, 0x4DC0U, 0x4C80U, 0x8C41U,
    0x4400U, 0x84C1U, 0x8581U, 0x4540U, 0x8701U, 0x47C0U, 0x4680U, 0x8641U,
    0x8201U, 0x42C0U, 0x4380U, 0x8341U, 0x4100U, 0x81C1U, 0x8081U, 0x4040U
};

/* ======== 私有辅助函数声明 ======== */

/*************************************************************************
*    @brief        向帧缓冲区追加 16 位字（大端序）
*    @param        buf   目标缓冲区指针
*    @param        idx   当前写入位置（入/出，函数内更新）
*    @param        value 待写入的 16 位值
*    @retval       None
*    @note         idx 指向的位置将被写入高字节，idx+1 写入低字节
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void modbus_put_uint16_be(uint8_t *buf, uint16_t *idx, uint16_t value);

/*************************************************************************
*    @brief        构建请求帧并追加 CRC-16
*    @param        ctx        MODBUS 主站上下文指针
*    @param        func_code  功能码
*    @param        req        请求帧缓冲区（调用者提供）
*    @param        req_len    输出：请求帧总长度（含 CRC）
*    @param        ...        根据 func_code 不同，可变参数不同
*    @retval       0: 成功; 负值: 错误码
*    @note         内部使用，不对外暴露
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static int modbus_build_request(modbus_rtu_master_t *ctx,
                                uint8_t func_code,
                                uint8_t *req,
                                uint16_t *req_len,
                                uint16_t addr_val,
                                uint16_t count_or_val,
                                const uint16_t *data);

/*************************************************************************
*    @brief        执行一次完整的 MODBUS 事务（发送+接收+校验+重试）
*    @param        ctx         MODBUS 主站上下文指针
*    @param        req         请求帧缓冲区
*    @param        req_len     请求帧长度（含 CRC）
*    @param        resp        响应帧缓冲区
*    @param        resp_len    输出：响应帧实际长度（含 CRC）
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         内部包含超时重试和 CRC 校验
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static int modbus_transaction(modbus_rtu_master_t *ctx,
                              const uint8_t *req,
                              uint16_t req_len,
                              uint8_t *resp,
                              uint16_t *resp_len);

/* ======== 私有辅助函数实现 ======== */

/*************************************************************************
*    @brief        向帧缓冲区追加 16 位字（大端序）
*    @param        buf   目标缓冲区指针
*    @param        idx   当前写入位置（入/出）
*    @param        value 待写入的 16 位值
*    @retval       None
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void modbus_put_uint16_be(uint8_t *buf, uint16_t *idx, uint16_t value)
{
    buf[*idx]       = (uint8_t)(value >> 8);
    buf[*idx + 1U]  = (uint8_t)(value & 0xFFU);
    *idx += 2U;
}

/*************************************************************************
*    @brief        构建请求帧并追加 CRC-16
*    @param        ctx        MODBUS 主站上下文指针
*    @param        func_code  功能码
*    @param        req        请求帧缓冲区
*    @param        req_len    输出：请求帧总长度（含 CRC）
*    @param        addr_val   寄存器/线圈起始地址
*    @param        count_or_val 寄存器数量或寄存器值/线圈值
*    @param        data       写多寄存器时的数据指针（其他功能码为 NULL）
*    @retval       0: 成功; 负值: 错误码
*    @note         帧格式: [Addr][Func][Data...][CRC-Lo][CRC-Hi]
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static int modbus_build_request(modbus_rtu_master_t *ctx,
                                uint8_t func_code,
                                uint8_t *req,
                                uint16_t *req_len,
                                uint16_t addr_val,
                                uint16_t count_or_val,
                                const uint16_t *data)
{
    uint16_t idx;
    uint16_t crc;
    uint16_t i;

    if ((ctx == NULL) || (req == NULL) || (req_len == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }

    idx = 0U;

    /* 从站地址 */
    req[idx] = ctx->slave_addr;
    idx++;

    /* 功能码 */
    req[idx] = func_code;
    idx++;

    /* 根据功能码填充数据区 */
    switch (func_code) {
    case MODBUS_FC_READ_HOLDING_REGS:
    case MODBUS_FC_READ_INPUT_REGS:
        /* [Addr][03/04][StartHi][StartLo][QuantityHi][QuantityLo] */
        modbus_put_uint16_be(req, &idx, addr_val);       /* 起始地址 */
        modbus_put_uint16_be(req, &idx, count_or_val);   /* 寄存器数量 */
        break;

    case MODBUS_FC_WRITE_SINGLE_COIL:
        /* [Addr][05][CoilHi][CoilLo][ValueHi][ValueLo] */
        modbus_put_uint16_be(req, &idx, addr_val);       /* 线圈地址 */
        /* 线圈值: 非0 → 0xFF00 (ON), 0 → 0x0000 (OFF) */
        if (count_or_val != 0U) {
            modbus_put_uint16_be(req, &idx, 0xFF00U);
        } else {
            modbus_put_uint16_be(req, &idx, 0x0000U);
        }
        break;

    case MODBUS_FC_WRITE_SINGLE_REG:
        /* [Addr][06][RegHi][RegLo][ValueHi][ValueLo] */
        modbus_put_uint16_be(req, &idx, addr_val);       /* 寄存器地址 */
        modbus_put_uint16_be(req, &idx, count_or_val);   /* 寄存器值 */
        break;

    case MODBUS_FC_WRITE_MULTI_REGS:
        /* [Addr][10][StartHi][StartLo][QuantityHi][QuantityLo][ByteCount][Data...] */
        if ((data == NULL) || (count_or_val == 0U)) {
            return MODBUS_RTU_ERR_NULL;
        }
        modbus_put_uint16_be(req, &idx, addr_val);       /* 起始地址 */
        modbus_put_uint16_be(req, &idx, count_or_val);   /* 寄存器数量 */
        req[idx] = (uint8_t)(count_or_val * 2U);          /* 字节数 */
        idx++;
        for (i = 0U; i < count_or_val; i++) {
            modbus_put_uint16_be(req, &idx, data[i]);     /* 数据（大端） */
        }
        break;

    default:
        return MODBUS_RTU_ERR_PARAM;
    }

    /* 计算并追加 CRC-16 */
    crc = modbus_rtu_crc16(req, idx);
    req[idx]       = (uint8_t)(crc & 0xFFU);        /* CRC-Lo */
    req[idx + 1U]  = (uint8_t)(crc >> 8);           /* CRC-Hi */
    idx += 2U;

    *req_len = idx;
    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        执行一次完整的 MODBUS 事务
*    @param        ctx         MODBUS 主站上下文指针
*    @param        req         请求帧缓冲区
*    @param        req_len     请求帧长度
*    @param        resp        响应帧缓冲区
*    @param        resp_len    输出：响应帧实际长度
*    @retval       0: 成功; 负值: 错误码
*    @note         自动处理重试、CRC 校验、从站地址校验、异常响应检测
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static int modbus_transaction(modbus_rtu_master_t *ctx,
                              const uint8_t *req,
                              uint16_t req_len,
                              uint8_t *resp,
                              uint16_t *resp_len)
{
    uint8_t  attempt;
    int      ret;
    int      recv_len;
    uint8_t  resp_func;

    if ((ctx == NULL) || (req == NULL) || (resp == NULL) || (resp_len == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }

    if ((req_len < MODBUS_RTU_RESP_MIN_LEN) || (req_len > MODBUS_RTU_ADU_MAX)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    /* 总尝试次数 = 1（首次） + retry_count（重试） */
    for (attempt = 0U; attempt <= ctx->retry_count; attempt++) {

        /* 每次尝试前喂狗，避免长时间阻塞引发 IWDG 复位 */
        bsp_iwdg_feed();

        /* 发送请求帧 */
        ret = ctx->send_fn(req, req_len);
        if (ret < 0) {
            LOG_INFO("[MODBUS] TX FAIL: ret=%d", ret);
            return MODBUS_RTU_ERR_SEND;
        }
        LOG_INFO("[MODBUS] TX(%u): %02X %02X %02X %02X %02X %02X %02X %02X",
                 (unsigned int)req_len,
                 (unsigned int)req[0U], (unsigned int)req[1U],
                 (unsigned int)req[2U], (unsigned int)req[3U],
                 (unsigned int)req[4U], (unsigned int)req[5U],
                 (unsigned int)req[6U], (unsigned int)req[7U]);

#if 0  /* ====== 诊断：跳过MODBUS接收，构造假响应 ====== */
        {
            uint8_t _func = req[MODBUS_FRAME_FUNC_IDX];
            uint8_t _addr = ctx->slave_addr;
            SEGGER_RTT_printf(0, "[ZDT-RX] DIAG: skip recv, fake resp func=0x%02X\n", _func);
            if (_func == 0x10U) {
                /* 写多寄存器: [addr][func][addr_H][addr_L][cnt_H][cnt_L] = 6字节 + CRC */
                resp[0] = _addr;
                resp[1] = _func;
                resp[2] = req[2];  /* start addr H */
                resp[3] = req[3];  /* start addr L */
                resp[4] = req[4];  /* reg count H */
                resp[5] = req[5];  /* reg count L */
                *resp_len = 6U;
            } else if (_func == 0x03U || _func == 0x04U) {
                /* 读寄存器: [addr][func][byte_cnt][data...] 但这里简化：返回足够长度 */
                resp[0] = _addr;
                resp[1] = _func;
                resp[2] = 2U;  /* byte count = 2 */
                resp[3] = 0x00U;
                resp[4] = 0x00U;
                *resp_len = 5U;
            } else {
                resp[0] = _addr;
                resp[1] = _func;
                *resp_len = 2U;
            }
            /* 补充 CRC */
            {
                uint16_t _crc = modbus_rtu_crc16(resp, *resp_len);
                resp[*resp_len]     = (uint8_t)(_crc & 0xFFU);
                resp[*resp_len + 1] = (uint8_t)((_crc >> 8) & 0xFFU);
                *resp_len += 2U;
            }
            resp_func = _func;
            SEGGER_RTT_printf(0, "[ZDT-RX] OK: attempt=%d, func=0x%02X, len=%d (DIAG)\n",
                             (int)attempt, resp_func, (int)*resp_len);
            return MODBUS_RTU_OK;
        }
#else
        /* 接收响应帧 */
        recv_len = ctx->recv_fn(resp, MODBUS_RTU_ADU_MAX, ctx->response_timeout_ms);
        if (recv_len <= 0) {
            LOG_INFO("[MODBUS] RX timeout/error: recv_len=%d", recv_len);
            continue;
        }
        LOG_INFO("[MODBUS] RX(%d): %02X %02X %02X %02X %02X %02X %02X %02X",
                 recv_len,
                 (unsigned int)resp[0U], (unsigned int)resp[1U],
                 (unsigned int)resp[2U], (unsigned int)resp[3U],
                 (unsigned int)resp[4U], (unsigned int)resp[5U],
                 (unsigned int)resp[6U], (unsigned int)resp[7U]);

        /* 最小长度校验 */
        if ((uint16_t)recv_len < MODBUS_RTU_RESP_MIN_LEN) {
            continue;
        }

        /* CRC-16 校验 */
        if (modbus_rtu_crc16(resp, (uint16_t)recv_len) != 0x0000U) {
            continue;
        }

        /* 从站地址校验 */
        if (resp[MODBUS_FRAME_ADDR_IDX] != ctx->slave_addr) {
            continue;
        }

        /* 检查是否为异常响应 */
        resp_func = resp[MODBUS_FRAME_FUNC_IDX];
        if ((resp_func & 0x80U) != 0U) {
            if ((uint16_t)recv_len >= MODBUS_RESP_LEN_EXCEPTION) {
                ctx->exception_code = resp[MODBUS_FRAME_DATA_IDX];
                return MODBUS_RTU_ERR_EXCEPTION;
            }
            continue;
        }

        /* 功能码必须匹配 */
        if (resp_func != req[MODBUS_FRAME_FUNC_IDX]) {
            continue;
        }

        /* 成功 */
#endif
        *resp_len = (uint16_t)recv_len;
        return MODBUS_RTU_OK;
    }

    /* 所有重试均失败 */
    return MODBUS_RTU_ERR_TIMEOUT;
}

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        计算 MODBUS CRC-16 校验值
*    @param        data 数据指针
*    @param        len  数据长度（字节）
*    @retval       16 位 CRC 校验值
*    @note         多项式: 0x8005（反转 0xA001），初始值: 0xFFFF
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t modbus_rtu_crc16(const uint8_t *data, uint16_t len)
{
    uint16_t crc;
    uint16_t i;
    uint8_t  idx;

    if ((data == NULL) || (len == 0U)) {
        return 0x0000U;
    }

    crc = MODBUS_CRC_INIT;

    for (i = 0U; i < len; i++) {
        idx  = (uint8_t)((crc ^ data[i]) & 0xFFU);
        crc  = (crc >> 8) ^ modbus_crc_table[idx];
    }

    return crc;
}

/*************************************************************************
*    @brief        初始化 MODBUS RTU 主站通信上下文
*    @param        ctx            通信上下文指针
*    @param        slave_addr     从站 MODBUS 地址 (1-247)
*    @param        send_fn        UART 发送回调
*    @param        recv_fn        UART 接收回调
*    @param        timeout_ms     响应超时（毫秒）
*    @param        retry_count    重试次数
*    @retval       0: 成功; 负值: 错误码
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_init(modbus_rtu_master_t *ctx,
                           uint8_t slave_addr,
                           modbus_rtu_send_fn_t send_fn,
                           modbus_rtu_recv_fn_t recv_fn,
                           uint32_t timeout_ms,
                           uint8_t retry_count)
{
    if ((ctx == NULL) || (send_fn == NULL) || (recv_fn == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }

    /* 从站地址: MODBUS 规范 1-247 */
    if ((slave_addr < 1U) || (slave_addr > 247U)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    ctx->slave_addr          = slave_addr;
    ctx->send_fn             = send_fn;
    ctx->recv_fn             = recv_fn;
    ctx->response_timeout_ms = (timeout_ms > 0U) ? timeout_ms : MODBUS_RTU_DEFAULT_TIMEOUT;
    ctx->retry_count         = (retry_count > 0U) ? retry_count : MODBUS_RTU_DEFAULT_RETRY;
    ctx->exception_code      = 0U;

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        读取保持寄存器（功能码 0x03）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        reg_addr   起始寄存器地址
*    @param        reg_count  读取寄存器数量 (1-125)
*    @param        buf        输出缓冲区
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_read_holding_regs(modbus_rtu_master_t *ctx,
                                        uint16_t reg_addr,
                                        uint16_t reg_count,
                                        uint16_t *buf)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_len;
    uint16_t resp_len;
    uint16_t i;
    uint16_t byte_count;
    uint16_t expected_len;
    int      ret;

    /* 参数校验 */
    if ((ctx == NULL) || (buf == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }
    if ((reg_count == 0U) || (reg_count > MODBUS_RTU_MAX_READ_REGS)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    /* 构建请求帧 */
    ret = modbus_build_request(ctx, MODBUS_FC_READ_HOLDING_REGS,
                               req, &req_len, reg_addr, reg_count, NULL);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 执行事务 */
    ret = modbus_transaction(ctx, req, req_len, resp, &resp_len);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 解析响应: [Addr][03][ByteCount][Data...][CRC-Lo][CRC-Hi] */
    if (resp_len < MODBUS_RESP_LEN_03_BASE) {
        return MODBUS_RTU_ERR_FRAME;
    }

    byte_count   = resp[MODBUS_FRAME_DATA_IDX];
    expected_len = MODBUS_RESP_LEN_03_BASE + byte_count;

    if ((resp_len != expected_len) || ((byte_count % 2U) != 0U)) {
        return MODBUS_RTU_ERR_FRAME;
    }
    if (byte_count != (reg_count * 2U)) {
        return MODBUS_RTU_ERR_FRAME;
    }

    for (i = 0U; i < reg_count; i++) {
        buf[i]  = ((uint16_t)resp[MODBUS_FRAME_DATA_IDX + 1U + (i * 2U)]) << 8;
        buf[i] |=  (uint16_t)resp[MODBUS_FRAME_DATA_IDX + 2U + (i * 2U)];
    }

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        读取输入寄存器（功能码 0x04）
*    @note         帧格式与 0x03 完全一致，仅功能码不同。
*                 用于 ZDT 驱动中部分只读寄存器 (如 0x0035 实时转速)。
**************************************************************************
*/
int modbus_rtu_master_read_input_regs(modbus_rtu_master_t *ctx,
                                      uint16_t reg_addr,
                                      uint16_t reg_count,
                                      uint16_t *buf)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_len;
    uint16_t resp_len;
    uint16_t i;
    uint16_t byte_count;
    uint16_t expected_len;
    int      ret;

    if ((ctx == NULL) || (buf == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }
    if ((reg_count == 0U) || (reg_count > MODBUS_RTU_MAX_READ_REGS)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    ret = modbus_build_request(ctx, MODBUS_FC_READ_INPUT_REGS,
                               req, &req_len, reg_addr, reg_count, NULL);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    ret = modbus_transaction(ctx, req, req_len, resp, &resp_len);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    if (resp_len < MODBUS_RESP_LEN_03_BASE) {
        return MODBUS_RTU_ERR_FRAME;
    }

    byte_count   = resp[MODBUS_FRAME_DATA_IDX];
    expected_len = MODBUS_RESP_LEN_03_BASE + byte_count;

    if ((resp_len != expected_len) || ((byte_count % 2U) != 0U)) {
        return MODBUS_RTU_ERR_FRAME;
    }
    if (byte_count != (reg_count * 2U)) {
        return MODBUS_RTU_ERR_FRAME;
    }

    for (i = 0U; i < reg_count; i++) {
        buf[i]  = ((uint16_t)resp[MODBUS_FRAME_DATA_IDX + 1U + (i * 2U)]) << 8;
        buf[i] |=  (uint16_t)resp[MODBUS_FRAME_DATA_IDX + 2U + (i * 2U)];
    }

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        写单线圈（功能码 0x05）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        coil_addr  线圈地址
*    @param        value      线圈值: 0 = OFF, 非0 = ON
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_single_coil(modbus_rtu_master_t *ctx,
                                        uint16_t coil_addr,
                                        uint8_t value)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_len;
    uint16_t resp_len;
    int      ret;

    /* 参数校验 */
    if (ctx == NULL) {
        return MODBUS_RTU_ERR_NULL;
    }

    /* 构建请求帧 */
    ret = modbus_build_request(ctx, MODBUS_FC_WRITE_SINGLE_COIL,
                               req, &req_len, coil_addr, (uint16_t)value, NULL);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 执行事务 */
    ret = modbus_transaction(ctx, req, req_len, resp, &resp_len);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 0x05 响应为原帧回显: [Addr][05][CoilHi][CoilLo][ValHi][ValLo][CRC-Lo][CRC-Hi] */
    if (resp_len != MODBUS_RESP_LEN_ECHO) {
        return MODBUS_RTU_ERR_FRAME;
    }

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        写单寄存器（功能码 0x06）
*    @param        ctx      MODBUS 主站上下文指针
*    @param        reg_addr 寄存器地址
*    @param        value    寄存器值 (16 位)
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_single_reg(modbus_rtu_master_t *ctx,
                                       uint16_t reg_addr,
                                       uint16_t value)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_len;
    uint16_t resp_len;
    int      ret;

    /* 参数校验 */
    if (ctx == NULL) {
        return MODBUS_RTU_ERR_NULL;
    }

    /* 构建请求帧 */
    ret = modbus_build_request(ctx, MODBUS_FC_WRITE_SINGLE_REG,
                               req, &req_len, reg_addr, value, NULL);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 执行事务 */
    ret = modbus_transaction(ctx, req, req_len, resp, &resp_len);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 0x06 响应为原帧回显: [Addr][06][RegHi][RegLo][ValHi][ValLo][CRC-Lo][CRC-Hi] */
    if (resp_len != MODBUS_RESP_LEN_ECHO) {
        return MODBUS_RTU_ERR_FRAME;
    }

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        写多寄存器（功能码 0x10）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        reg_addr   起始寄存器地址
*    @param        reg_count  写入寄存器数量 (1-123)
*    @param        data       待写入的数据数组
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_multi_regs(modbus_rtu_master_t *ctx,
                                       uint16_t reg_addr,
                                       uint16_t reg_count,
                                       const uint16_t *data)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_len;
    uint16_t resp_len;
    int      ret;

    /* 参数校验 */
    if ((ctx == NULL) || (data == NULL)) {
        return MODBUS_RTU_ERR_NULL;
    }
    if ((reg_count == 0U) || (reg_count > MODBUS_RTU_MAX_WRITE_REGS)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    /* 构建请求帧 */
    ret = modbus_build_request(ctx, MODBUS_FC_WRITE_MULTI_REGS,
                               req, &req_len, reg_addr, reg_count, data);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 执行事务 */
    ret = modbus_transaction(ctx, req, req_len, resp, &resp_len);
    if (ret != MODBUS_RTU_OK) {
        return ret;
    }

    /* 0x10 响应: [Addr][10][StartHi][StartLo][QuantityHi][QuantityLo][CRC-Lo][CRC-Hi] */
    if (resp_len != MODBUS_RESP_LEN_ECHO) {
        return MODBUS_RTU_ERR_FRAME;
    }

    return MODBUS_RTU_OK;
}

/*************************************************************************
*    @brief        获取最近一次从站异常响应码
*    @param        ctx MODBUS 主站上下文指针
*    @retval       从站异常码 (0-255)
*    @note         None
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t modbus_rtu_master_get_exception_code(modbus_rtu_master_t *ctx)
{
    if (ctx == NULL) {
        return 0U;
    }
    return ctx->exception_code;
}

/*************************************************************************
*    @brief        发送自定义功能码命令（非标准 MODBUS），自动追加 CRC16
*    @param        ctx             MODBUS 主站上下文指针
*    @param        function_code   自定义功能码
*    @param        req_data        请求数据区指针
*    @param        req_data_len    请求数据区长度
*    @param        resp_data       响应数据区输出缓冲（可为 NULL）
*    @param        resp_data_max   响应数据区缓冲最大容量
*    @param        resp_data_len   输出：实际响应数据区长度
*    @retval       0: 成功; 负值: 错误码
*    @note         帧格式: [Addr][Func][ReqData...][CRC-Lo][CRC-Hi]
*                 不检查 bit7 异常响应标志（自定义功能码可能本身已设 bit7）。
*                 响应数据区不含地址、功能码、CRC（仅中间数据部分）。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
int modbus_rtu_master_send_custom(modbus_rtu_master_t *ctx,
                                   uint8_t function_code,
                                   const uint8_t *req_data,
                                   uint8_t req_data_len,
                                   uint8_t *resp_data,
                                   uint8_t resp_data_max,
                                   uint8_t *resp_data_len)
{
    uint8_t  req[MODBUS_RTU_ADU_MAX];
    uint8_t  resp[MODBUS_RTU_ADU_MAX];
    uint16_t req_total_len;
    uint16_t crc;
    uint8_t  attempt;
    int      ret;
    int      recv_len;
    uint8_t  resp_func;
    uint16_t i;
    uint16_t data_len;

    /* 参数校验 */
    if (ctx == NULL) {
        return MODBUS_RTU_ERR_NULL;
    }
    if ((req_data == NULL) && (req_data_len > 0U)) {
        return MODBUS_RTU_ERR_NULL;
    }
    /* 帧总长: 1(addr) + 1(func) + req_data_len + 2(CRC) <= MODBUS_RTU_ADU_MAX */
    if (req_data_len > (MODBUS_RTU_ADU_MAX - 4U)) {
        return MODBUS_RTU_ERR_PARAM;
    }

    /* 构建请求帧: [Addr][Func][ReqData...] */
    req[0] = ctx->slave_addr;
    req[1] = function_code;
    for (i = 0U; i < req_data_len; i++) {
        req[2U + i] = req_data[i];
    }
    req_total_len = 2U + req_data_len;

    /* 追加 CRC16 */
    crc = modbus_rtu_crc16(req, req_total_len);
    req[req_total_len]      = (uint8_t)(crc & 0xFFU);        /* CRC-Lo */
    req[req_total_len + 1U] = (uint8_t)(crc >> 8);          /* CRC-Hi */
    req_total_len += 2U;

    /* 发送 + 接收 + 重试循环 */
    for (attempt = 0U; attempt <= ctx->retry_count; attempt++) {

        /* 每次尝试前喂狗，避免长时间阻塞引发 IWDG 复位 */
        bsp_iwdg_feed();

        /* 发送请求帧 */
        ret = ctx->send_fn(req, req_total_len);
        if (ret < 0) {
            /* 发送失败不重试，直接返回错误 */
            return MODBUS_RTU_ERR_SEND;
        }

        /* 接收响应帧 */
        recv_len = ctx->recv_fn(resp, MODBUS_RTU_ADU_MAX, ctx->response_timeout_ms);
        if (recv_len < (int)MODBUS_RTU_RESP_MIN_LEN) {
            /* recv_len <= 0: 超时或接收错误; 0 < recv_len < 4: 长度不足 */
            continue;
        }

        /* CRC-16 校验：对完整帧（含 CRC 字节）计算应得 0x0000 */
        if (modbus_rtu_crc16(resp, (uint16_t)recv_len) != 0x0000U) {
            continue;
        }

        /* 从站地址校验 */
        if (resp[MODBUS_FRAME_ADDR_IDX] != ctx->slave_addr) {
            continue;
        }

        /* 功能码校验（自定义功能码直接比对，不检查 bit7 异常标志） */
        resp_func = resp[MODBUS_FRAME_FUNC_IDX];
        if (resp_func != function_code) {
            continue;
        }

        /* 提取响应数据区（去除地址、功能码、CRC） */
        if ((resp_data != NULL) && (resp_data_len != NULL)) {
            data_len = (uint16_t)recv_len - 4U;  /* -addr(1) -func(1) -crc(2) */
            if (data_len > resp_data_max) {
                data_len = resp_data_max;
            }
            for (i = 0U; i < data_len; i++) {
                resp_data[i] = resp[MODBUS_FRAME_DATA_IDX + i];
            }
            *resp_data_len = (uint8_t)data_len;
        }

        return MODBUS_RTU_OK;
    }

    /* 所有重试均失败 */
    return MODBUS_RTU_ERR_TIMEOUT;
}
