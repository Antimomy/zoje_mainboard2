#ifndef __TC_UART_H__
#define __TC_UART_H__

#include "gd32f30x.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */
#define TC_UART_WAIT_FOREVER 0xFFFFFFFFUL

#define TC_UART_EVENT_RX_DATA     BIT(0) /* RX环形缓冲区中有新数据 */
#define TC_UART_EVENT_RX_IDLE     BIT(1) /* USART空闲线检测到（一帧接收完毕） */
#define TC_UART_EVENT_RX_OVERFLOW BIT(2) /* RX环形缓冲区溢出丢弃 */
#define TC_UART_EVENT_TX_DONE     BIT(3) /* TX DMA传输完成 */
#define TC_UART_EVENT_RX_ERROR    BIT(4) /* RX错误（溢出/噪声/帧/奇偶） */
#define TC_UART_EVENT_TX_ERROR    BIT(5) /* TX DMA传输错误 */

/* ======== 枚举定义 ======== */
typedef enum {
    TC_UART_STATUS_OK = 0,        /* 操作成功 */
    TC_UART_STATUS_ERROR,         /* 通用错误 */
    TC_UART_STATUS_INVALID_PARAM, /* 参数无效 */
    TC_UART_STATUS_NO_MEMORY,     /* 内存分配失败 */
    TC_UART_STATUS_BUSY,          /* 端口已被占用或资源忙 */
    TC_UART_STATUS_TIMEOUT,       /* 操作超时 */
} tc_uart_status_t;

typedef enum {
    TC_UART_PORT0 = 0, /* UART0 */
    TC_UART_PORT1,     /* UART1 */
    TC_UART_PORT2,     /* UART2 */
    TC_UART_PORT_MAX,  /* 端口总数（无效值） */
} tc_uart_port_t;

typedef enum {
    TC_UART0_PINMUX_PA9_PA10 = 0, /* 默认：PA9=TX, PA10=RX */
    TC_UART0_PINMUX_PB6_PB7,      /* 重映射：PB6=TX, PB7=RX */
} tc_uart0_pinmux_t;

/* ======== 类型定义 ======== */
typedef struct tc_uart_handle tc_uart_handle_t;

/*************************************************************************
*    @brief        UART事件回调函数类型
*    @param        uart      UART handle指针
*    @param        event     事件掩码（TC_UART_EVENT_*）
*    @param        data_len  关联数据长度（如RX可用字节数）
*    @param        user_arg  用户自定义参数（来自tc_uart_config_t.event_cb_arg）
*    @retval       None
*    @note         回调在中断或调用上下文执行，应避免耗时操作
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
typedef void (*tc_uart_event_cb_t)(tc_uart_handle_t *uart, uint32_t event, uint16_t data_len, void *user_arg);

/*************************************************************************
*    @brief        UART初始化配置结构体
*    @note         所有字段由tc_uart_default_config填充默认值后可按需修改
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
typedef struct {
    tc_uart_port_t port;            /* UART端口号 */
    uint32_t baudrate;              /* 波特率 */
    uint32_t word_length;           /* 数据位长度（USART_WL_8BIT等） */
    uint32_t stop_bits;             /* 停止位（USART_STB_1BIT等） */
    uint32_t parity;                /* 校验方式（USART_PM_NONE等） */
    uint8_t tx_dma_enable;          /* TX DMA使能：1=使能，0=禁用 */
    uint8_t rx_dma_enable;          /* RX DMA使能：1=使能，0=禁用 */
    tc_uart0_pinmux_t uart0_pinmux; /* UART0引脚映射选择 */
    uint16_t rx_ring_size;          /* RX环形缓冲区大小（字节），最小2 */
    uint16_t rx_dma_size;           /* RX DMA临时缓冲区大小（字节），最小2 */
    uint16_t tx_dma_size;           /* TX DMA缓冲区大小（字节），最小1 */
    uint8_t irq_preempt_prio;       /* 中断抢占优先级 */
    uint8_t irq_sub_prio;           /* 中断子优先级 */
    tc_uart_event_cb_t event_cb;    /* 事件回调函数（可为NULL） */
    void *event_cb_arg;             /* 回调函数用户参数 */
} tc_uart_config_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        填充UART默认配置参数
*    @param        cfg       配置结构体指针（输出）
*    @param        port      UART端口号
*    @param        baudrate  波特率
*    @retval       None
*    @note         默认使能DMA发送和接收，使用PA9/PA10作为UART0引脚
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
void tc_uart_default_config(tc_uart_config_t *cfg, tc_uart_port_t port, uint32_t baudrate);

/*************************************************************************
*    @brief        初始化UART实例
*    @param        out_uart  Handle输出指针（输出）
*    @param        cfg       完整配置参数（输入）
*    @retval       TC_UART_STATUS_OK 成功
*    @retval       TC_UART_STATUS_INVALID_PARAM 参数无效
*    @retval       TC_UART_STATUS_BUSY 端口已被占用
*    @retval       TC_UART_STATUS_NO_MEMORY 内存分配失败
*    @note         分配TX锁、RX环形缓冲区、DMA缓冲区，按序初始化GPIO/USART/DMA/NVIC
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_uart_status_t tc_uart_init(tc_uart_handle_t **out_uart, const tc_uart_config_t *cfg);

/*************************************************************************
*    @brief        反初始化UART并释放所有资源
*    @param        uart  UART handle指针
*    @retval       None
*    @note         释放顺序与初始化相反：NVIC -> 中断禁用 -> DMA/USART关闭 -> 信号量/锁 -> 缓冲区 -> Handle
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
void tc_uart_deinit(tc_uart_handle_t *uart);

/*************************************************************************
*    @brief        发送数据（阻塞式）
*    @param        uart       UART handle指针
*    @param        data       数据缓冲区（输入）
*    @param        len        数据长度（字节）
*    @param        timeout_ms 超时时间（毫秒），TC_UART_WAIT_FOREVER表示永久等待
*    @retval       TC_UART_STATUS_OK 成功
*    @retval       TC_UART_STATUS_INVALID_PARAM 参数无效
*    @retval       TC_UART_STATUS_TIMEOUT 超时
*    @retval       TC_UART_STATUS_BUSY 调度器未运行且锁不可用
*    @note         根据配置自动选择DMA模式或轮询模式；内部通过互斥锁保证写原子性
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_uart_status_t tc_uart_write(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms);

/*************************************************************************
*    @brief        从RX环形缓冲区读取数据
*    @param        uart     UART handle指针
*    @param        data     数据接收缓冲区（输出）
*    @param        max_len  最大读取字节数
*    @retval       实际读取的字节数
*    @note         采用FIFO顺序读取；读取过程移动tail指针，不移动head；线程安全（中断写/主线程读）
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint16_t tc_uart_read(tc_uart_handle_t *uart, uint8_t *data, uint16_t max_len);

/*************************************************************************
*    @brief        查询RX环形缓冲区中可读数据字节数
*    @param        uart  UART handle指针
*    @retval       可读字节数
*    @note         处理head绕回tail的环形计数情况；head追上tail时视为空
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint16_t tc_uart_rx_available(const tc_uart_handle_t *uart);

/*************************************************************************
*    @brief        查询RX缓冲区溢出次数
*    @param        uart  UART handle指针
*    @retval       溢出事件累计次数
*    @note         溢出发生在DMA/中断往环形缓冲区写数据时缓冲区已满
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint32_t tc_uart_rx_overflow_count(const tc_uart_handle_t *uart);

#ifdef __cplusplus
}
#endif

#endif /* __TC_UART_H__ */
