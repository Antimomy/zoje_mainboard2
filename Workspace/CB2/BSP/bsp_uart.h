#ifndef __BSP_UART_H__
#define __BSP_UART_H__

#include <stdint.h>

#include "ring_buffer.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 -- USART0 引脚与通信参数 ======== */

#define BSP_USART0_TX_PORT      GPIOA
#define BSP_USART0_TX_PIN       GPIO_PIN_9
#define BSP_USART0_RX_PORT      GPIOA
#define BSP_USART0_RX_PIN       GPIO_PIN_10

#define BSP_USART0_BAUDRATE     115200U
#define BSP_USART0_RX_BUF_SIZE  512U

/* ======== 宏定义 -- USART1 引脚与通信参数 ======== */

#define BSP_USART1_TX_PORT      GPIOA
#define BSP_USART1_TX_PIN       GPIO_PIN_2
#define BSP_USART1_RX_PORT      GPIOA
#define BSP_USART1_RX_PIN       GPIO_PIN_3

#define BSP_USART1_BAUDRATE     115200U
#define BSP_USART1_RX_BUF_SIZE  512U

/* ======== 宏定义 -- USART2 引脚与通信参数 ======== */

#define BSP_USART2_TX_PORT      GPIOB
#define BSP_USART2_TX_PIN       GPIO_PIN_10
#define BSP_USART2_RX_PORT      GPIOB
#define BSP_USART2_RX_PIN       GPIO_PIN_11

#define BSP_USART2_BAUDRATE     115200U
#define BSP_USART2_RX_BUF_SIZE  512U

/* ======== 宏定义 -- UART3 引脚与通信参数 ======== */

#define BSP_UART3_TX_PORT       GPIOC
#define BSP_UART3_TX_PIN        GPIO_PIN_10
#define BSP_UART3_RX_PORT       GPIOC
#define BSP_UART3_RX_PIN        GPIO_PIN_11

#define BSP_UART3_BAUDRATE      9600U
#define BSP_UART3_RX_BUF_SIZE   512U

/* ======== 全局变量声明 ======== */

/*
 * USART0/1/2 环形缓冲区:
 * 当 TC_UART_DRIVER_ENABLED 定义时，USART0/1/2 由 tc_uart 接管（DMA + 内部环形缓冲），
 * 原 bsp_uart 的 g_uart0/1/2_rx_rb 不再存在。仅 UART3 始终保留 bsp_uart 驱动。
 */
#if !defined(TC_UART_DRIVER_ENABLED)

/** USART0 接收环形缓冲区 -- ISR 写入，ZDT 协议层读取 */
extern ring_buffer_t g_uart0_rx_rb;

/** USART1 接收环形缓冲区 -- ISR 写入，ZDT 协议层读取 */
extern ring_buffer_t g_uart1_rx_rb;

/** USART2 接收环形缓冲区 -- ISR 写入，协议层读取 */
extern ring_buffer_t g_uart2_rx_rb;

#endif /* !defined(TC_UART_DRIVER_ENABLED) */

/* ======== UART3 接收缓冲区声明 ======== */

#if !defined(TC_UART_DRIVER_ENABLED)
/** UART3 接收环形缓冲区 -- ISR 写入，打印机协议层读取 */
extern ring_buffer_t g_uart3_rx_rb;
#endif /* !defined(TC_UART_DRIVER_ENABLED) */

/* ======== tc_uart 句柄声明 ======== */

#if defined(TC_UART_DRIVER_ENABLED)

#include "tc_uart/tc_uart.h"

/** USART0 tc_uart 句柄 (RS-485 Ch0) */
extern tc_uart_handle_t *g_uart0_handle;

/** USART1 tc_uart 句柄 (RS-485 Ch1) */
extern tc_uart_handle_t *g_uart1_handle;

/** USART2 tc_uart 句柄 (RS-485 Ch2) */
extern tc_uart_handle_t *g_uart2_handle;

/** UART3 tc_uart 句柄 (RS-485 Ch3: Printer) */
extern tc_uart_handle_t *g_uart3_handle;

#endif /* TC_UART_DRIVER_ENABLED */

/* ======== 函数声明 ======== */

/* ---- USART0 (ZDT #1 转盘步进电机 RS-485 Ch0) ---- */

/*************************************************************************
*    @brief        初始化 USART0 (ZDT #1 转盘步进电机 RS-485 Ch0)
*    @param        None
*    @retval       None
*    @note         引脚: PA9(TX) / PA10(RX), RS-485 Ch0 -> P9
*                  参数: 115200-8-N-1
*                  TC_UART_DRIVER_ENABLED 时使用 tc_uart (DMA + 内部环形缓冲)，
*                  否则使用原 bsp_uart (中断 + 外部环形缓冲 g_uart0_rx_rb)。
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart0_init(void);

/*************************************************************************
*    @brief        USART0 阻塞发送
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       None
*    @note         TC_UART_DRIVER_ENABLED 时通过 tc_uart_write DMA/轮询发送，
*                  否则逐字节轮询 TBE 标志发送。
*                  后续多任务共用时通过 tc_uart 内部互斥锁保护。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart0_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        USART0 非阻塞接收
*    @param        buf     接收缓冲区
*    @param        max_len 最大接收字节数
*    @retval       实际读取的字节数
*    @note         TC_UART_DRIVER_ENABLED 时封装 tc_uart_read()，
*                  否则从 g_uart0_rx_rb 环形缓冲区读取。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart0_recv(uint8_t *buf, uint16_t max_len);

/*************************************************************************
*    @brief        USART0 接收可用字节数查询
*    @param        None
*    @retval       环形缓冲区中可读字节数
*    @note         TC_UART_DRIVER_ENABLED 时封装 tc_uart_rx_available()，
*                  否则返回 g_uart0_rx_rb 可用字节数。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart0_rx_available(void);

/* ---- USART1 (ZDT #2 废针包裹电机 RS-485 Ch1) ---- */

/*************************************************************************
*    @brief        初始化 USART1 (ZDT #2 废针包裹电机 RS-485 Ch1)
*    @param        None
*    @retval       None
*    @note         引脚: PA2(TX) / PA3(RX), RS-485 Ch1 -> P14
*                  参数: 115200-8-N-1
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart1_init(void);

/*************************************************************************
*    @brief        USART1 阻塞发送
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       0 发送成功
*    @retval      -1 发送失败（超时或参数无效）
*    @note         后续多任务共用时通过 tc_uart 内部互斥锁保护。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int bsp_uart1_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        USART1 非阻塞接收
*    @param        buf     接收缓冲区
*    @param        max_len 最大接收字节数
*    @retval       实际读取的字节数
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart1_recv(uint8_t *buf, uint16_t max_len);

/*************************************************************************
*    @brief        USART1 接收可用字节数查询
*    @param        None
*    @retval       环形缓冲区中可读字节数
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart1_rx_available(void);
void     bsp_uart1_flush_rx(void);

/* ---- USART2 (CB1 主通信链路 RS-485 Ch2) ---- */

/*************************************************************************
*    @brief        初始化 USART2 (CB1 主通信链路)
*    @param        None
*    @retval       None
*    @note         引脚: PB10(TX) / PB11(RX), RS-485 Ch2
*                  参数: 115200-8-N-1
*                  RS-485 方向控制由硬件自动完成 (MMBT3904)
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart2_init(void);

/*************************************************************************
*    @brief        USART2 阻塞发送
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       None
*    @note         当前 M1 阶段仅 task_protocol 调用，单线程安全。
*                  后续多任务共用时通过 tc_uart 内部互斥锁保护。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart2_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        USART2 非阻塞接收
*    @param        buf     接收缓冲区
*    @param        max_len 最大接收字节数
*    @retval       实际读取的字节数
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart2_recv(uint8_t *buf, uint16_t max_len);

/*************************************************************************
*    @brief        USART2 接收可用字节数查询
*    @param        None
*    @retval       环形缓冲区中可读字节数
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart2_rx_available(void);

/* ---- UART3 (DP-EH900 打印机 RS-485 Ch3) ---- */

/*************************************************************************
*    @brief        初始化 UART3 (DP-EH900 打印机 RS-485 Ch3)
*    @param        None
*    @retval       None
*    @note         引脚: PC10(TX) / PC11(RX), RS-485 Ch3 -> P17
*                  参数: 9600-8-N-1
*                  挂载 APB1 (60MHz)
*                  RS-485 方向控制由硬件自动完成
*                  使能 Rx 中断，接收字节写入 g_uart3_rx_rb 环形缓冲区
*                  同时初始化 g_uart3_rx_rb 环形缓冲区实例
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart3_init(void);

/*************************************************************************
*    @brief        UART3 阻塞发送
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       None
*    @note         逐字节轮询发送，等待 TBE 标志后写入数据寄存器，
*                  全部字节发送完成后等待 TC 标志确认传输完毕。
*                  后续多任务共用时需增加互斥保护。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_uart3_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        UART3 非阻塞接收
*    @param        buf     接收缓冲区
*    @param        max_len 最大接收字节数
*    @retval       实际读取的字节数
*    @note         从 g_uart3_rx_rb 环形缓冲区读取。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart3_recv(uint8_t *buf, uint16_t max_len);

/*************************************************************************
*    @brief        UART3 接收可用字节数查询
*    @param        None
*    @retval       环形缓冲区中可读字节数
*    @note         返回 g_uart3_rx_rb 环形缓冲区可用字节数。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t bsp_uart3_rx_available(void);

uint8_t  bsp_uart3_peek_byte(uint16_t offset);
uint8_t  bsp_uart3_get_byte(void);
void     bsp_uart3_flush_rx(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_UART_H__ */
