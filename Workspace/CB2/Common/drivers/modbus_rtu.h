#ifndef __MODBUS_RTU_H__
#define __MODBUS_RTU_H__

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

#define MODBUS_RTU_ADU_MAX          256U    /* MODBUS RTU 最大 ADU 长度（含地址和 CRC） */
#define MODBUS_RTU_RESP_MIN_LEN     4U      /* 最小有效响应帧长度（addr + func + 2B CRC） */
#define MODBUS_RTU_DEFAULT_TIMEOUT  5000U   /* 默认响应超时（毫秒） */
#define MODBUS_RTU_DEFAULT_RETRY    1U      /* 默认重试次数 */

/* MODBUS 规范限制 */
#define MODBUS_RTU_MAX_READ_REGS    125U    /* 0x03 最大读取寄存器数量 */
#define MODBUS_RTU_MAX_WRITE_REGS   123U    /* 0x10 最大写入寄存器数量 */

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        MODBUS 功能码定义
*    @note         CB2 作为主站仅需实现以下 4 个功能码
**************************************************************************
*/
typedef enum {
    MODBUS_FC_READ_HOLDING_REGS  = 0x03U,  /* 读保持寄存器 */
    MODBUS_FC_READ_INPUT_REGS    = 0x04U,  /* 读输入寄存器 */
    MODBUS_FC_WRITE_SINGLE_COIL  = 0x05U,  /* 写单线圈 */
    MODBUS_FC_WRITE_SINGLE_REG   = 0x06U,  /* 写单寄存器 */
    MODBUS_FC_WRITE_MULTI_REGS   = 0x10U,  /* 写多寄存器 */
} modbus_func_code_t;

/*************************************************************************
*    @brief        MODBUS RTU 错误码
*    @note         负值表示错误，0 表示成功
**************************************************************************
*/
typedef enum {
    MODBUS_RTU_OK               =  0,      /* 操作成功 */
    MODBUS_RTU_ERR_NULL         = -1,      /* 空指针参数 */
    MODBUS_RTU_ERR_PARAM        = -2,      /* 参数值非法（越界/零长度） */
    MODBUS_RTU_ERR_SEND         = -3,      /* 发送失败（send_fn 返回错误） */
    MODBUS_RTU_ERR_TIMEOUT      = -4,      /* 响应超时（含所有重试均超时） */
    MODBUS_RTU_ERR_RECV         = -5,      /* 接收失败（recv_fn 返回错误） */
    MODBUS_RTU_ERR_CRC          = -6,      /* CRC-16 校验失败 */
    MODBUS_RTU_ERR_EXCEPTION    = -7,      /* 从站返回异常响应 */
    MODBUS_RTU_ERR_FRAME        = -8,      /* 帧格式错误（长度不足/地址不匹配） */
} modbus_rtu_err_t;

/* ======== 类型定义 ======== */

/*************************************************************************
*    @brief        UART 发送回调函数类型
*    @param        data 待发送数据指针
*    @param        len  数据长度（字节）
*    @retval       >=0: 实际发送字节数; <0: 发送错误
*    @note         由上层（rs485_multi）实现并注入
**************************************************************************
*/
typedef int (*modbus_rtu_send_fn_t)(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        UART 接收回调函数类型
*    @param        buf        接收缓冲区指针
*    @param        max_len    最大接收字节数
*    @param        timeout_ms 超时时间（毫秒），0 表示不等待
*    @retval       >0: 实际接收到字节数; 0: 超时无数据; <0: 接收错误
*    @note         由上层（rs485_multi）实现并注入
**************************************************************************
*/
typedef int (*modbus_rtu_recv_fn_t)(uint8_t *buf, uint16_t max_len, uint32_t timeout_ms);

/*************************************************************************
*    @brief        MODBUS RTU 主站通信上下文
*    @note         通过回调函数注入 UART 操作，不依赖具体硬件
*                  一个实例对应一个从站设备
**************************************************************************
*/
typedef struct {
    uint8_t                slave_addr;           /* 从站地址 (1-247) */
    modbus_rtu_send_fn_t   send_fn;              /* UART 发送回调 */
    modbus_rtu_recv_fn_t   recv_fn;              /* UART 接收回调 */
    uint32_t               response_timeout_ms;  /* 响应超时（毫秒） */
    uint8_t                retry_count;          /* 重试次数 */
    uint8_t                exception_code;       /* 最近一次异常码（从站返回） */
} modbus_rtu_master_t;

/* ======== CRC-16 公有函数 ======== */

/*************************************************************************
*    @brief        计算 MODBUS CRC-16 校验值
*    @param        data 数据指针
*    @param        len  数据长度（字节）
*    @retval       16 位 CRC 校验值
*    @note         多项式: 0x8005（反转 0xA001），初始值: 0xFFFF
*                  验证方法: 对包含 CRC 的完整帧计算应得 0x0000
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t modbus_rtu_crc16(const uint8_t *data, uint16_t len);

/* ======== 初始化函数 ======== */

/*************************************************************************
*    @brief        初始化 MODBUS RTU 主站通信上下文
*    @param        ctx            通信上下文指针
*    @param        slave_addr     从站 MODBUS 地址 (1-247)
*    @param        send_fn        UART 发送回调函数
*    @param        recv_fn        UART 接收回调函数
*    @param        timeout_ms     响应超时（毫秒）,
*                                 传入 0 使用默认值 5000ms
*    @param        retry_count    超时重试次数,
*                                 传入 0 使用默认值 1
*    @retval       0: 成功; 负值: 错误码
*    @note         回调函数需由上层（rs485_multi）注入
*                  send_fn 和 recv_fn 不能为 NULL
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_init(modbus_rtu_master_t *ctx,
                           uint8_t slave_addr,
                           modbus_rtu_send_fn_t send_fn,
                           modbus_rtu_recv_fn_t recv_fn,
                           uint32_t timeout_ms,
                           uint8_t retry_count);

/* ======== MODBUS 操作函数 ======== */

/*************************************************************************
*    @brief        读取保持寄存器（功能码 0x03）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        reg_addr   起始寄存器地址 (0-65535)
*    @param        reg_count  读取寄存器数量 (1-125)
*    @param        buf        输出缓冲区，存放读取到的寄存器值
*                             调用者确保 buf 长度 >= reg_count
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         自动处理 CRC 校验、超时重试、异常响应检测
*                  返回 MODBUS_RTU_ERR_EXCEPTION 时可通过
*                  modbus_rtu_master_get_exception_code() 查询异常码
*                  最大读取 125 个寄存器（MODBUS 规范限制）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_read_holding_regs(modbus_rtu_master_t *ctx,
                                        uint16_t reg_addr,
                                        uint16_t reg_count,
                                        uint16_t *buf);

int modbus_rtu_master_read_input_regs(modbus_rtu_master_t *ctx,
                                      uint16_t reg_addr,
                                      uint16_t reg_count,
                                      uint16_t *buf);

/*************************************************************************
*    @brief        写单线圈（功能码 0x05）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        coil_addr  线圈地址 (0-65535)
*    @param        value      线圈值: 0 = OFF (0x0000), 非0 = ON (0xFF00)
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         从站返回原帧作为确认
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_single_coil(modbus_rtu_master_t *ctx,
                                        uint16_t coil_addr,
                                        uint8_t value);

/*************************************************************************
*    @brief        写单寄存器（功能码 0x06）
*    @param        ctx      MODBUS 主站上下文指针
*    @param        reg_addr 寄存器地址 (0-65535)
*    @param        value    寄存器值 (16 位)
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         从站返回原帧作为确认
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_single_reg(modbus_rtu_master_t *ctx,
                                       uint16_t reg_addr,
                                       uint16_t value);

/*************************************************************************
*    @brief        写多寄存器（功能码 0x10）
*    @param        ctx        MODBUS 主站上下文指针
*    @param        reg_addr   起始寄存器地址 (0-65535)
*    @param        reg_count  写入寄存器数量 (1-123)
*    @param        data       待写入的数据数组
*                             调用者确保 data 长度 >= reg_count
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         最大写入 123 个寄存器（MODBUS 规范限制）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int modbus_rtu_master_write_multi_regs(modbus_rtu_master_t *ctx,
                                       uint16_t reg_addr,
                                       uint16_t reg_count,
                                       const uint16_t *data);

/*************************************************************************
*    @brief        获取最近一次从站异常响应码
*    @param        ctx MODBUS 主站上下文指针
*    @retval       从站异常码 (0-255)，无异常时返回 0
*    @note         仅在 modbus_rtu_master_* 返回 MODBUS_RTU_ERR_EXCEPTION
*                  后调用有效
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t modbus_rtu_master_get_exception_code(modbus_rtu_master_t *ctx);

/*************************************************************************
*    @brief        发送自定义功能码命令（非标准 MODBUS），自动追加 CRC16
*    @param        ctx             MODBUS 主站上下文指针
*    @param        function_code   自定义功能码 (非标准 MODBUS 功能码)
*    @param        req_data        请求数据区指针（不含地址、功能码、CRC）
*    @param        req_data_len    请求数据区长度 (0-252)
*    @param        resp_data       响应数据区输出缓冲（不含地址、功能码、CRC）
*                                  可为 NULL（不需要响应数据时）
*    @param        resp_data_max   响应数据区缓冲最大容量
*    @param        resp_data_len   输出：实际响应数据区长度
*    @retval       0: 成功; 负值: modbus_rtu_err_t 错误码
*    @note         用于非标准 MODBUS 功能码（如 ZDT Emm 速度模式 0xF6）。
*                 帧格式: [Addr][Func][ReqData...][CRC-Lo][CRC-Hi]
*                 响应格式: [Addr][Func][RespData...][CRC-Lo][CRC-Hi]
*                 CRC16 自动计算和校验，自动重试。
*                 自定义功能码不检查 bit7 异常响应标志。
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
                                   uint8_t *resp_data_len);

#ifdef __cplusplus
}
#endif

#endif /* __MODBUS_RTU_H__ */
