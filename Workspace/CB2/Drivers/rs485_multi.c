/*************************************************************************
*    @file        rs485_multi.c
*    @brief       RS-485 多路复用层驱动实现
*    @note        对上层 (modbus_zdt, printer, task_rs485 等) 提供统一的
*                 通道化发送/接收 API: rs485_send / rs485_recv。
*                 - 发送: 通道分派到 bsp_uartX_send (阻塞发送)。
*                 - 接收: 通道分派到 bsp_uartX_recv (非阻塞)，
*                   带超时轮询支持。
*                 底层 bsp_uartX_send/recv/rx_available 封装了 tc_uart
*                 或原 bsp_uart 环形缓冲的具体实现，本层不感知。
*    @author      Antimomy
*    @date        2026/06/01
**************************************************************************
*/

#include "rs485_multi.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"

#include "task.h"

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        查询指定通道接收缓冲区的可用字节数
*    @param        ch RS-485 通道号
*    @retval       可用字节数 (0 表示无数据或通道无效)
*    @note         内部辅助函数，封装 bsp_uartX_rx_available() 调用
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
static uint16_t rs485_ch_rx_available(rs485_channel_t ch);

/*************************************************************************
*    @brief        从指定通道接收数据（非阻塞）
*    @param        ch       RS-485 通道号
*    @param        buf      接收缓冲区
*    @param        max_len  最大接收字节数
*    @retval       实际读取的字节数
*    @note         内部辅助函数，封装 bsp_uartX_recv() 调用
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
static uint16_t rs485_ch_recv(rs485_channel_t ch, uint8_t *buf, uint16_t max_len);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化全部 4 路 RS-485 UART
*    @param        None
*    @retval       pdPASS 初始化全部成功
*    @note         调用 bsp_uart0/1/2/3_init() 依次初始化 4 路 UART
*                  RS-485 方向控制由硬件自动完成，无需软件管理 DE/RE
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t rs485_multi_init(void)
{
    /* 依次初始化 4 路 RS-485 UART */
    bsp_uart0_init();  /* USART0: ZDT #1 转盘步进电机, 115200, Ch0 */
    bsp_uart1_init();  /* USART1: ZDT #2 废针包裹电机, 115200, Ch1 */
    bsp_uart2_init();  /* USART2: CB1 主通信链路,     115200, Ch2 */
    bsp_uart3_init();  /* UART3:  DP-EH900 打印机,      9600, Ch3 */

    return pdPASS;
}

/*************************************************************************
*    @brief        向指定 RS-485 通道发送数据
*    @param        ch   目标 RS-485 通道
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       0 发送成功
    @retval      -1 发送失败
*    @note         阻塞发送。通道分派到 bsp_uartX_send()。
*                  RS-485 方向控制由硬件自动切换。
*                  参数无效 (ch 越界 / data == NULL / len == 0) 时静默返回。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int rs485_send(rs485_channel_t ch, const uint8_t *data, uint16_t len)
{
    /* 参数校验 */
    if (ch >= RS485_CH_COUNT || data == NULL || len == 0U) {
        return -1;
    }

    /* 根据通道号分派到对应 BSP 发送函数 */
    switch (ch) {
    case RS485_CH0:
        bsp_uart0_send(data, len);
        break;
    case RS485_CH1:
        return bsp_uart1_send(data, len);
    case RS485_CH2:
        bsp_uart2_send(data, len);
        break;
    case RS485_CH3:
        bsp_uart3_send(data, len);
        break;
    default:
        return -1;
    }

    return 0;
}

/*************************************************************************
*    @brief        从指定 RS-485 通道接收数据（带超时）
*    @param        ch         源 RS-485 通道
*    @param        buf        接收缓冲区（输出）
*    @param        max_len    缓冲区最大长度
*    @param        timeout_ms 等待超时 (ms)，0 表示非阻塞立即返回
*    @retval       实际读取的字节数 (0 表示超时或无数据)
*    @note         底层通过 bsp_uartX_recv/rx_available 访问环形缓冲区。
*                  timeout_ms=0: 非阻塞模式，立即返回当前可用数据量。
*                  timeout_ms>0: 阻塞等待至少 1 字节，超时后返回已读字节数。
*                  每次调用最多读取 max_len 字节。
*                  参数无效 (ch 越界 / buf == NULL / max_len == 0) 时返回 0。
*                  FreeRTOS tick 回绕由 TickType_t 差值运算自动处理。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t rs485_recv(rs485_channel_t ch, uint8_t *buf, uint16_t max_len,
                    uint32_t timeout_ms)
{
    TickType_t start_ticks;
    TickType_t timeout_ticks;
    uint16_t   read_count = 0U;

    /* 参数校验 */
    if (ch >= RS485_CH_COUNT || buf == NULL || max_len == 0U) {
        return 0U;
    }

    /* 非阻塞模式：立即读取并返回 */
    if (timeout_ms == 0U) {
        return rs485_ch_recv(ch, buf, max_len);
    }

    /* 阻塞模式：等待至少一个字节到达或超时 */
    timeout_ticks = pdMS_TO_TICKS(timeout_ms);
    start_ticks = xTaskGetTickCount();

    while (rs485_ch_rx_available(ch) == 0U) {
        /* 每次轮询喂狗，防止长时间等待触发 IWDG 复位 */
        bsp_iwdg_feed();

        /* 检查是否超时 */
        if ((xTaskGetTickCount() - start_ticks) >= timeout_ticks) {
            /* uint32_t waited = ...; */
            /* SEGGER_RTT_printf(0, "[ZDT-RX] rs485_recv TIMEOUT: ..."); */
            return 0U;
        }
        /* 1ms 轮询间隔，让出 CPU 给其他任务 */
        vTaskDelay(pdMS_TO_TICKS(1U));
    }

    /*
     * MODBUS RTU 帧间隔: 3.5 字符 @115200 ≈ 3ms。ZDT 驱动响应帧内
     * 可能存在微小间隔导致 USART IDLE 提前触发，用 5ms 确保完整帧到达。
     * 分 5 次 1ms 等待，每次喂狗，防止累积延迟导致 IWDG 超时。
     */
    {
        uint8_t settle;
        for (settle = 0U; settle < 5U; settle++) {
            bsp_iwdg_feed();
            vTaskDelay(pdMS_TO_TICKS(1U));
        }
    }

    /* 数据到达后，尽可能多读（不超过 max_len） */
    read_count = rs485_ch_recv(ch, buf, max_len);

    if ((read_count == 0U) && (rs485_ch_rx_available(ch) == 0U)) {
        /* SEGGER_RTT_printf(0, "[ZDT-RX] rs485_recv PARTIAL: ..."); */
    }

    return read_count;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        查询指定通道接收缓冲区的可用字节数
**************************************************************************
*/
static uint16_t rs485_ch_rx_available(rs485_channel_t ch)
{
    switch (ch) {
    case RS485_CH0:
        return bsp_uart0_rx_available();
    case RS485_CH1:
        return bsp_uart1_rx_available();
    case RS485_CH2:
        return bsp_uart2_rx_available();
    case RS485_CH3:
        return bsp_uart3_rx_available();
    default:
        return 0U;
    }
}

/*************************************************************************
*    @brief        从指定通道接收数据（非阻塞）
*    @param        ch       RS-485 通道号
*    @param        buf      接收缓冲区（输出）
*    @param        max_len  最大接收字节数
*    @retval       实际读取的字节数
*    @note         读取后打印 hex dump 日志，格式 [485-RX CHn] N bytes: XX XX ...
*                  仅在读取到数据时打印（len > 0），避免刷屏。
*                  日志在任务上下文中输出（本函数由任务上下文调用），不在 ISR 中。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static uint16_t rs485_ch_recv(rs485_channel_t ch, uint8_t *buf, uint16_t max_len)
{
    uint16_t read_count;

    switch (ch) {
    case RS485_CH0:
        read_count = bsp_uart0_recv(buf, max_len);
        break;
    case RS485_CH1:
        read_count = bsp_uart1_recv(buf, max_len);
        break;
    case RS485_CH2:
        read_count = bsp_uart2_recv(buf, max_len);
        break;
    case RS485_CH3:
        read_count = bsp_uart3_recv(buf, max_len);
        break;
    default:
        return 0U;
    }

    /* ZDT-CH0/CH1 RX 已在 modbus_zdt.c 层打印，此处不再重复 */
    /*
    if (read_count > 0U) {
        uint16_t i;
        LOG_INFO("[485-RX CH%d] %d bytes:", (int)ch, read_count);
        for (i = 0U; i < read_count; i++) {
            SEGGER_RTT_printf(0, " %02X", buf[i]);
        }
        SEGGER_RTT_printf(0, "\n");
    }
    */

    return read_count;
}
