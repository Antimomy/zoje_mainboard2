#ifndef __RS485_MULTI_H__
#define __RS485_MULTI_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        RS-485 通道枚举
*    @note         CB2 共 4 路 RS-485，分别连接不同外设
*                  RS485_CH0: USART0, ZDT #1 转盘步进电机, 115200
*                  RS485_CH1: USART1, ZDT #2 废针包裹电机, 115200
*                  RS485_CH2: USART2, CB1 主通信链路, 115200
*                  RS485_CH3: UART3,  DP-EH900 打印机, 9600
**************************************************************************
*/
typedef enum {
    RS485_CH0 = 0,  /* USART0: ZDT #1 转盘步进电机, 115200 */
    RS485_CH1 = 1,  /* USART1: ZDT #2 废针包裹电机, 115200 */
    RS485_CH2 = 2,  /* USART2: CB1 主通信链路, 115200 */
    RS485_CH3 = 3   /* UART3:  DP-EH900 打印机, 9600 */
} rs485_channel_t;

/* ======== 常量定义 ======== */

#define RS485_CH_COUNT          4U             /* RS-485 通道总数 */

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化全部 4 路 RS-485 UART
*    @param        None
*    @retval       pdPASS 初始化全部成功
*    @retval       pdFAIL 初始化失败（已初始化则重复调用安全）
*    @note         调用 bsp_uart0/1/2/3_init() 依次初始化 4 路 UART
*                  RS-485 方向控制由硬件自动完成，无需软件管理 DE/RE
*                  必须在 bsp_clock_init() 之后调用
*                  必在 FreeRTOS 调度器启动之前调用（init 内部无阻塞）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t rs485_multi_init(void);

/*************************************************************************
*    @brief        向指定 RS-485 通道发送数据
*    @param        ch   目标 RS-485 通道
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       None
*    @note         阻塞发送，逐字节轮询 TBE 标志后写入数据寄存器
*                  RS-485 方向控制由硬件自动切换
*                  参数无效 (ch 越界 / data == NULL / len == 0) 时静默返回
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int rs485_send(rs485_channel_t ch, const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        从指定 RS-485 通道接收数据（带超时）
*    @param        ch         源 RS-485 通道
*    @param        buf        接收缓冲区（输出）
*    @param        max_len    缓冲区最大长度
*    @param        timeout_ms 等待超时 (ms)，0 表示非阻塞立即返回
*    @retval       实际读取的字节数 (0 表示超时或无数据)
*    @note         从对应通道的 ring_buffer 中读取已接收数据
*                  timeout_ms=0: 非阻塞模式，立即返回当前可用数据量
*                  timeout_ms>0: 阻塞等待至少 1 字节，超时后返回已读字节数
*                  每次调用最多读取 max_len 字节
*                  参数无效 (ch 越界 / buf == NULL / max_len == 0) 时返回 0
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t rs485_recv(rs485_channel_t ch, uint8_t *buf, uint16_t max_len,
                    uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* __RS485_MULTI_H__ */
