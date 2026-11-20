/*************************************************************************
*    @file        bsp_uart.c
*    @brief       CB2 串口驱动层 -- 统一通过 bsp_uartX_* API 访问
*    @note
*                 双后端设计:
*                 - TC_UART_DRIVER_ENABLED 定义时: USART0/1/2 使用 tc_uart
*                   (DMA 循环接收 + 内部环形缓冲 + IDLE 帧检测 + FreeRTOS 互斥锁)
*                 - 未定义时: USART0/1/2/3 均使用原 bsp_uart
*                   (中断逐字节接收 + 外部 ring_buffer + RBNE/IDLE 中断)
*                 UART3 (打印机) 始终使用原 bsp_uart 驱动。
*
*                 调用层 (rs485_multi / task_rs485 / modbus_zdt 等) 通过
*                 bsp_uartX_init / bsp_uartX_send / bsp_uartX_recv /
*                 bsp_uartX_rx_available 统一 API 操作，不感知后端实现。
*    @author      Antimomy
*    @date        2026/06/01
**************************************************************************
*/

#include "bsp_uart.h"

#include "gd32f30x.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"

#include "FreeRTOS.h"
#include "task.h"

#if defined(TC_UART_DRIVER_ENABLED)
#include "tc_uart/tc_uart.h"
#endif

/* ********************************************************************** */
/* ======== tc_uart 路径：USART0/1/2/3 ======== */
/* ********************************************************************** */
#if defined(TC_UART_DRIVER_ENABLED)

/* ======== tc_uart 句柄定义 ======== */

/** USART0 tc_uart 句柄 (RS-485 Ch0: ZDT #1 转盘步进电机) */
tc_uart_handle_t *g_uart0_handle = NULL;

/** USART1 tc_uart 句柄 (RS-485 Ch1: ZDT #2 废针包裹电机) */
tc_uart_handle_t *g_uart1_handle = NULL;

/** USART2 tc_uart 句柄 (RS-485 Ch2: CB1 主通信链路) */
tc_uart_handle_t *g_uart2_handle = NULL;

/** UART3 tc_uart 句柄 (RS-485 Ch3: DP-EH900 打印机) */
tc_uart_handle_t *g_uart3_handle = NULL;

/* ======== USART0 (Ch0: ZDT #1 转盘步进电机) ======== */

/*************************************************************************
*    @brief        初始化 USART0 (ZDT #1 转盘步进电机 RS-485 Ch0)
*    @param        None
*    @retval       None
*    @note         通过 tc_uart_init() 初始化:
*                  端口 TC_UART_PORT0, PA9(TX)/PA10(RX)
*                  DMA0 CH4(RX 循环) + DMA0 CH3(TX)
*                  NVIC 抢占优先级 2 (仅次 USART2)
*                  默认: 环形缓冲 1024B, DMA 缓冲 256B
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
void bsp_uart0_init(void)
{
    tc_uart_config_t cfg;
    tc_uart_status_t status;

    tc_uart_default_config(&cfg, TC_UART_PORT0, BSP_USART0_BAUDRATE);
    /*
     * Ch0 ZDT #1: PRE4_SUB0 分组下抢占优先级 7 → NVIC=0x70
     * (>= configMAX_SYSCALL 0x50, FreeRTOS FromISR 安全)
     * 优先级排序: USART2(6) > USART0(7) > USART1(8)
     */
    cfg.irq_preempt_prio = 7U;
    cfg.irq_sub_prio     = 0U;

    status = tc_uart_init(&g_uart0_handle, &cfg);
    if (status == TC_UART_STATUS_OK) {
        LOG_INFO("USART0 (ZDT #1) init OK via tc_uart, 115200-8-N-1");
    } else {
        LOG_ERROR("USART0 (ZDT #1) init FAIL via tc_uart, status=%d",
                  (int)status);
    }
}

/*************************************************************************
*    @brief        USART0 阻塞发送 (封装 tc_uart_write)
*    @note         使用 5000ms 有限超时, 替代 WAIT_FOREVER 避免:
*                  - 触发 tc_uart_wait_tx_done 的轮询回落路径 (vTaskDelay + LOG)
*                  - WAIT_FOREVER 路径总是返回 OK, 掩盖真实 DMA 故障
*                  - 日志中 misleading 的 "timeout=1999" 输出
*                  5000ms 对齐 USART1 的发送超时, 足够完成任何 ZDT 命令。
**************************************************************************
*/
void bsp_uart0_send(const uint8_t *data, uint16_t len)
{
    tc_uart_status_t status;

    if ((data == NULL) || (len == 0U)) {
        return;
    }

    status = tc_uart_write(g_uart0_handle, data, len, 5000U);
    if (status != TC_UART_STATUS_OK) {
        LOG_WARN("[UART0-SEND] tc_uart_write TIMEOUT: len=%u, status=%d",
                 (unsigned int)len, (int)status);
    }
}

/*************************************************************************
*    @brief        USART0 非阻塞接收 (封装 tc_uart_read)
**************************************************************************
*/
uint16_t bsp_uart0_recv(uint8_t *buf, uint16_t max_len)
{
    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }
    return tc_uart_read(g_uart0_handle, buf, max_len);
}

/*************************************************************************
*    @brief        USART0 接收可用字节数查询 (封装 tc_uart_rx_available)
**************************************************************************
*/
uint16_t bsp_uart0_rx_available(void)
{
    return tc_uart_rx_available(g_uart0_handle);
}

/* ======== USART1 (Ch1: ZDT #2 废针包裹电机) ======== */

/*************************************************************************
*    @brief        初始化 USART1 (ZDT #2 废针包裹电机 RS-485 Ch1)
**************************************************************************
*/
void bsp_uart1_init(void)
{
    tc_uart_config_t cfg;
    tc_uart_status_t status;

    tc_uart_default_config(&cfg, TC_UART_PORT1, BSP_USART1_BAUDRATE);
    /*
     * Ch1 ZDT #2: PRE4_SUB0 分组下抢占优先级 8 → NVIC=0x80
     * (>= configMAX_SYSCALL 0x50, FreeRTOS FromISR 安全)
     * 优先级排序: USART2(6) > USART0(7) > USART1(8)
     *
     * TX DMA 禁用: 第二次 DMA TX 操作会触发硬故障导致 IWDG 复位。
     * 改用轮询模式发送，8 bytes @115200 ≈ 0.7ms，对系统无影响。
     */
    cfg.irq_preempt_prio = 8U;
    cfg.irq_sub_prio     = 0U;
    cfg.tx_dma_enable    = 0U;  /* 轮询发送，避开 DMA 复用崩溃 */

    status = tc_uart_init(&g_uart1_handle, &cfg);
    if (status == TC_UART_STATUS_OK) {
        LOG_INFO("USART1 (ZDT #2) init OK via tc_uart, 115200-8-N-1");
    } else {
        LOG_ERROR("USART1 (ZDT #2) init FAIL via tc_uart, status=%d",
                  (int)status);
    }
}

/*************************************************************************
*    @brief        USART1 阻塞发送 (封装 tc_uart_write)
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       0 发送成功
*    @retval      -1 发送失败（超时或参数无效）
*    @note         使用 5000ms 有限超时, 替代 WAIT_FOREVER 避免永久阻塞。
*                  TC_UART_WAIT_FOREVER → 5000U 对齐其他 UART 发送超时。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int bsp_uart1_send(const uint8_t *data, uint16_t len)
{
    tc_uart_status_t status;

    if ((data == NULL) || (len == 0U)) {
        return -1;
    }

    status = tc_uart_write(g_uart1_handle, data, len, 5000U);
    if (status != TC_UART_STATUS_OK) {
        return -1;
    }

    return 0;
}

/*************************************************************************
*    @brief        USART1 非阻塞接收 (封装 tc_uart_read)
**************************************************************************
*/
uint16_t bsp_uart1_recv(uint8_t *buf, uint16_t max_len)
{
    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }
    return tc_uart_read(g_uart1_handle, buf, max_len);
}

/*************************************************************************
*    @brief        USART1 接收可用字节数查询 (封装 tc_uart_rx_available)
**************************************************************************
*/
uint16_t bsp_uart1_rx_available(void)
{
    return tc_uart_rx_available(g_uart1_handle);
}

/* ======== USART2 (Ch2: CB1 主通信链路) ======== */

/*************************************************************************
*    @brief        初始化 USART2 (CB1 主通信链路)
**************************************************************************
*/
void bsp_uart2_init(void)
{
    tc_uart_config_t cfg;
    tc_uart_status_t status;

    tc_uart_default_config(&cfg, TC_UART_PORT2, BSP_USART2_BAUDRATE);
    /*
     * Ch2 主通信链路: PRE4_SUB0 分组下抢占优先级 6 → NVIC=0x60
     * (>= configMAX_SYSCALL 0x50, FreeRTOS FromISR 安全)
     * 优先级排序: USART2(6) > USART0(7) > USART1(8)
     *
     * 根因修复历史 (CB2-FIX-HANG-002/B/C):
     * C: PRE2_SUB2(PRIGROUP=5)下 nvic_irq_enable 子优先级在 [0,3]
     *    范围内递增子优先级无效 (GD32 固件库 Bug, NVIC IP 寄存器
     *    低 4 位填写错误)。PRE4_SUB0 下子优先级位数为 0, 完全消除该问题。
     * B: PRE2_SUB2 下 sub=0 → NVIC=0x40, 低于 configMAX_SYSCALL(0x50),
     *    DMA TX ISR 可抢占临界区, 破坏内核数据结构。
     * A: PRE2_SUB2 下 sub=1 → NVIC=0x50 为边界值, 实际运行仍崩溃。
     */
    cfg.irq_preempt_prio = 6U;
    cfg.irq_sub_prio     = 0U;

    status = tc_uart_init(&g_uart2_handle, &cfg);
    if (status == TC_UART_STATUS_OK) {
        LOG_INFO("USART2 (CB1 link) init OK via tc_uart, 115200-8-N-1");
    } else {
        LOG_ERROR("USART2 (CB1 link) init FAIL via tc_uart, status=%d",
                  (int)status);
    }
}

/*************************************************************************
*    @brief        USART2 阻塞发送 (封装 tc_uart_write)
**************************************************************************
*/
void bsp_uart2_send(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return;
    }

    (void)tc_uart_write(g_uart2_handle, data, len, TC_UART_WAIT_FOREVER);
}

/*************************************************************************
*    @brief        USART2 非阻塞接收 (封装 tc_uart_read)
**************************************************************************
*/
uint16_t bsp_uart2_recv(uint8_t *buf, uint16_t max_len)
{
    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }
    return tc_uart_read(g_uart2_handle, buf, max_len);
}

/*************************************************************************
*    @brief        USART2 接收可用字节数查询 (封装 tc_uart_rx_available)
**************************************************************************
*/
uint16_t bsp_uart2_rx_available(void)
{
    return tc_uart_rx_available(g_uart2_handle);
}

/* ======== UART3 (Ch3: DP-EH900 打印机 RS-485) ======== */

void bsp_uart3_init(void)
{
    tc_uart_config_t cfg;
    tc_uart_status_t status;

    tc_uart_default_config(&cfg, TC_UART_PORT3, BSP_UART3_BAUDRATE);
    /*
     * PRE4_SUB0 分组下, irq_preempt_prio 必须 >= 5 (NVIC 0x50),
     * 等于 configMAX_SYSCALL_INTERRUPT_PRIORITY, 否则 ISR 中
     * xSemaphoreGiveFromISR() 触发 FreeRTOS 优先级断言 → while(1)
     * → IWDG 复位。
     *
     * 优先级排序: UART3_DMA(5) > USART2(6) > USART0(7) > USART1(8)
     */
    cfg.irq_preempt_prio = 5U;
    cfg.irq_sub_prio     = 0U;
    cfg.rx_dma_enable    = 1U;
    cfg.tx_dma_enable    = 1U;

    status = tc_uart_init(&g_uart3_handle, &cfg);
    if (status == TC_UART_STATUS_OK) {
        LOG_INFO("UART3 (Printer DP900) init OK via tc_uart, 9600-8-N-1");
    } else {
        LOG_ERROR("UART3 (Printer DP900) init FAIL via tc_uart, status=%d",
                  (int)status);
    }
}

void bsp_uart3_send(const uint8_t *data, uint16_t len)
{
    uint16_t offset;
    uint16_t chunk;
    uint16_t i;

    if ((data == NULL) || (len == 0U)) {
        return;
    }

    SEGGER_RTT_printf(0, "[UART3-TX] %u bytes:", (unsigned int)len);
    for (i = 0U; i < len; i++) {
        SEGGER_RTT_printf(0, " %02X", data[i]);
    }
    SEGGER_RTT_printf(0, "\n");

    /*
     * 分块发送，每 64 字节喂一次狗。
     * 9600 baud 下 64 字节 ≈ 67ms，远小于 IWDG 超时。
     *
     * P0-2: 曾计划用有限超时替代 TC_UART_WAIT_FOREVER。
     * ⚠ 当前实现（见下方 tc_uart_write 调用）**仍为 TC_UART_WAIT_FOREVER**
     * —— UART3 DMA ISR 不触发，只能走轮询路径，有限超时不可用。
     * 因此「每块 5 秒超时」的旧表述不成立（CHG-039 审核 P3-4）。
     * ⚠ 本处曾写「bsp_iwdg_feed() 仅在块间正常路径调用，不在轮询循环内，
     * 保证硬件挂起时 IWDG 能正常复位」——**该表述错误，已更正**（G4-R3 复审
     * P3-A）：实际 `BSP/tc_uart/tc_uart.c:1071` 在轮询等 DMA 完成期间**每轮
     * 都喂狗**，且 `:1075` 在 poll_guard 耗尽后**仍返回 TC_UART_STATUS_OK**。
     * 即硬件挂起时 IWDG **不会**复位，且上层会看到「发送成功」——
     * 与本文件块间喂狗无关。该缺陷已登记于 BLK-020 P2-2，本轮只更正注释，
     * 不改行为（协议与超时语义均未动）。
     *
     * P2-4: RS-485 方向控制由 tc_uart DMA 硬件自动管理，
     * 无需软件切换 DE/RE 引脚。
     */
    offset = 0U;
    while (offset < len) {
        chunk = (uint16_t)(len - offset);
        if (chunk > 64U) {
            chunk = 64U;
        }
        tc_uart_status_t st = tc_uart_write(g_uart3_handle, &data[offset], chunk, TC_UART_WAIT_FOREVER);  /* UART3 DMA ISR不触发，必须用FOREVER走轮询路径 */
        if (st != TC_UART_STATUS_OK) {
            LOG_INFO("[UART3-TX] FAIL: tc_uart_write timeout/err at offset=%u, status=%d",
                     (unsigned int)offset, (int)st);
            return;
        }
        offset = (uint16_t)(offset + chunk);
        if (offset < len) {
            bsp_iwdg_feed();
        }
    }
}

uint16_t bsp_uart3_recv(uint8_t *buf, uint16_t max_len)
{
    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }
    return tc_uart_read(g_uart3_handle, buf, max_len);
}

uint16_t bsp_uart3_rx_available(void)
{
    return tc_uart_rx_available(g_uart3_handle);
}

uint8_t bsp_uart3_peek_byte(uint16_t offset)
{
    uint8_t byte = 0U;
    (void)tc_uart_peek(g_uart3_handle, &byte, offset, 1U);
    return byte;
}

uint8_t bsp_uart3_get_byte(void)
{
    uint8_t byte = 0U;
    (void)tc_uart_read(g_uart3_handle, &byte, 1U);
    return byte;
}

void bsp_uart3_flush_rx(void)
{
    tc_uart_flush_rx(g_uart3_handle);
}

#else /* !defined(TC_UART_DRIVER_ENABLED) */

/* ********************************************************************** */
/* ======== 原 bsp_uart 路径：USART0/1/2 (中断 + 外部环形缓冲) ======== */
/* ********************************************************************** */

/* ======== USART0/1/2 全局变量 ======== */

/** USART0 接收环形缓冲区数据存储区 (ZDT #1 Ch0) */
static uint8_t g_uart0_rx_buf[BSP_USART0_RX_BUF_SIZE];

/** USART0 接收环形缓冲区 -- ISR 写入，ZDT 协议层读取 */
ring_buffer_t g_uart0_rx_rb;

/** USART1 接收环形缓冲区数据存储区 (ZDT #2 Ch1) */
static uint8_t g_uart1_rx_buf[BSP_USART1_RX_BUF_SIZE];

/** USART1 接收环形缓冲区 -- ISR 写入，ZDT 协议层读取 */
ring_buffer_t g_uart1_rx_rb;

/** USART2 接收环形缓冲区数据存储区 */
static uint8_t g_uart2_rx_buf[BSP_USART2_RX_BUF_SIZE];

/** USART2 接收环形缓冲区 -- ISR 写入，协议层读取 */
ring_buffer_t g_uart2_rx_rb;

/* ======== USART0/1/2 私有函数声明 ======== */

static void bsp_uart0_gpio_init(void);
static void bsp_uart0_config(void);
static void bsp_uart0_nvic_init(void);

static void bsp_uart1_gpio_init(void);
static void bsp_uart1_config(void);
static void bsp_uart1_nvic_init(void);

static void bsp_uart2_gpio_init(void);
static void bsp_uart2_config(void);
static void bsp_uart2_nvic_init(void);

/* ======== USART0/1/2 公有函数实现 -- 初始化 ======== */

/*************************************************************************
*    @brief        初始化 USART2 (CB1 主通信链路)
**************************************************************************
*/
void bsp_uart2_init(void)
{
    /* 1. 初始化接收环形缓冲区 */
    ring_buffer_init(&g_uart2_rx_rb, g_uart2_rx_buf, BSP_USART2_RX_BUF_SIZE);

    /* 2. 配置 GPIO 引脚 */
    bsp_uart2_gpio_init();

    /* 3. 配置 USART2 外设参数 */
    bsp_uart2_config();

    /* 4. 配置 NVIC 中断优先级 */
    bsp_uart2_nvic_init();

    /* 5. 使能 USART2 */
    usart_enable(USART2);

    LOG_INFO("USART2 (CB1 link) init OK, 115200-8-N-1");
}

/*************************************************************************
*    @brief        初始化 USART0 (ZDT #1 转盘步进电机 RS-485 Ch0)
**************************************************************************
*/
void bsp_uart0_init(void)
{
    /* 1. 初始化接收环形缓冲区 */
    ring_buffer_init(&g_uart0_rx_rb, g_uart0_rx_buf, BSP_USART0_RX_BUF_SIZE);

    /* 2. 配置 GPIO 引脚 */
    bsp_uart0_gpio_init();

    /* 3. 配置 USART0 外设参数 */
    bsp_uart0_config();

    /* 4. 配置 NVIC 中断优先级 */
    bsp_uart0_nvic_init();

    /* 5. 使能 USART0 */
    usart_enable(USART0);

    LOG_INFO("USART0 (ZDT #1) init OK, 115200-8-N-1");
}

/*************************************************************************
*    @brief        初始化 USART1 (ZDT #2 废针包裹电机 RS-485 Ch1)
**************************************************************************
*/
void bsp_uart1_init(void)
{
    /* 1. 初始化接收环形缓冲区 */
    ring_buffer_init(&g_uart1_rx_rb, g_uart1_rx_buf, BSP_USART1_RX_BUF_SIZE);

    /* 2. 配置 GPIO 引脚 */
    bsp_uart1_gpio_init();

    /* 3. 配置 USART1 外设参数 */
    bsp_uart1_config();

    /* 4. 配置 NVIC 中断优先级 */
    bsp_uart1_nvic_init();

    /* 5. 使能 USART1 */
    usart_enable(USART1);

    LOG_INFO("USART1 (ZDT #2) init OK, 115200-8-N-1");
}

/* ======== USART0/1/2 公有函数实现 -- 阻塞发送 ======== */

/*************************************************************************
*    @brief        USART2 阻塞发送
**************************************************************************
*/
void bsp_uart2_send(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == NULL) || (len == 0U)) {
        return;
    }

    for (i = 0U; i < len; i++) {
        /* 等待发送缓冲区为空 */
        while (RESET == usart_flag_get(USART2, USART_FLAG_TBE)) {
        }
        usart_data_transmit(USART2, data[i]);
    }

    /* 等待最后一字节发送完成（含移位寄存器） */
    while (RESET == usart_flag_get(USART2, USART_FLAG_TC)) {
    }
}

/*************************************************************************
*    @brief        USART0 阻塞发送
**************************************************************************
*/
void bsp_uart0_send(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == NULL) || (len == 0U)) {
        return;
    }

    for (i = 0U; i < len; i++) {
        /* 等待发送缓冲区为空 */
        while (RESET == usart_flag_get(USART0, USART_FLAG_TBE)) {
        }
        usart_data_transmit(USART0, data[i]);
    }

    /* 等待最后一字节发送完成（含移位寄存器） */
    while (RESET == usart_flag_get(USART0, USART_FLAG_TC)) {
    }
}

/*************************************************************************
*    @brief        USART1 阻塞发送 (轮询模式, 非 tc_uart 路径)
*    @param        data 待发送数据指针
*    @param        len  发送字节数
*    @retval       0 发送成功
*    @retval      -1 参数无效
*    @note         轮询模式无超时机制, 硬件异常时会永久阻塞。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
int bsp_uart1_send(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if ((data == NULL) || (len == 0U)) {
        return -1;
    }

    for (i = 0U; i < len; i++) {
        /* 等待发送缓冲区为空 */
        while (RESET == usart_flag_get(USART1, USART_FLAG_TBE)) {
        }
        usart_data_transmit(USART1, data[i]);
    }

    /* 等待最后一字节发送完成（含移位寄存器） */
    while (RESET == usart_flag_get(USART1, USART_FLAG_TC)) {
    }

    return 0;
}

/* ======== USART0/1/2 公有函数实现 -- 非阻塞接收/查询 ======== */

uint16_t bsp_uart0_recv(uint8_t *buf, uint16_t max_len)
{
    uint16_t read_count = 0U;

    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }

    while ((read_count < max_len) && (ring_buffer_available(&g_uart0_rx_rb) > 0U)) {
        buf[read_count] = ring_buffer_get(&g_uart0_rx_rb);
        read_count++;
    }

    return read_count;
}

uint16_t bsp_uart0_rx_available(void)
{
    return ring_buffer_available(&g_uart0_rx_rb);
}

uint16_t bsp_uart1_recv(uint8_t *buf, uint16_t max_len)
{
    uint16_t read_count = 0U;

    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }

    while ((read_count < max_len) && (ring_buffer_available(&g_uart1_rx_rb) > 0U)) {
        buf[read_count] = ring_buffer_get(&g_uart1_rx_rb);
        read_count++;
    }

    return read_count;
}

uint16_t bsp_uart1_rx_available(void)
{
    return ring_buffer_available(&g_uart1_rx_rb);
}

void bsp_uart1_flush_rx(void)
{
    ring_buffer_reset(&g_uart1_rx_rb);
}

uint16_t bsp_uart2_recv(uint8_t *buf, uint16_t max_len)
{
    uint16_t read_count = 0U;

    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }

    while ((read_count < max_len) && (ring_buffer_available(&g_uart2_rx_rb) > 0U)) {
        buf[read_count] = ring_buffer_get(&g_uart2_rx_rb);
        read_count++;
    }

    return read_count;
}

uint16_t bsp_uart2_rx_available(void)
{
    SEGGER_RTT_printf(0, "[DIAG] BSP_UART2_RX_ENTER\n");
    bsp_iwdg_feed();
    return ring_buffer_available(&g_uart2_rx_rb);
}

/* ======== USART0/1/2 私有函数实现 -- GPIO ======== */

static void bsp_uart2_gpio_init(void)
{
    /* PB10 -- USART2 TX: 复用推挽输出 */
    gpio_init(BSP_USART2_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART2_TX_PIN);

    /* PB11 -- USART2 RX: 复用推挽输出 (USART 外设接管输入) */
    gpio_init(BSP_USART2_RX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART2_RX_PIN);
}

static void bsp_uart0_gpio_init(void)
{
    /* PA9 -- USART0 TX: 复用推挽输出 */
    gpio_init(BSP_USART0_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART0_TX_PIN);

    /* PA10 -- USART0 RX: 复用推挽输出 (USART 外设接管输入) */
    gpio_init(BSP_USART0_RX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART0_RX_PIN);
}

static void bsp_uart1_gpio_init(void)
{
    /* PA2 -- USART1 TX: 复用推挽输出 */
    gpio_init(BSP_USART1_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART1_TX_PIN);

    /* PA3 -- USART1 RX: 复用推挽输出 (USART 外设接管输入) */
    gpio_init(BSP_USART1_RX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_USART1_RX_PIN);
}

/* ======== USART0/1/2 私有函数实现 -- 通信参数 ======== */

static void bsp_uart2_config(void)
{
    usart_deinit(USART2);
    usart_baudrate_set(USART2, 115200U);
    usart_word_length_set(USART2, USART_WL_8BIT);
    usart_stop_bit_set(USART2, USART_STB_1BIT);
    usart_parity_config(USART2, USART_PM_NONE);
    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART2, USART_RECEIVE_ENABLE);
    usart_interrupt_enable(USART2, USART_INT_RBNE);
    usart_interrupt_enable(USART2, USART_INT_IDLE);
}

static void bsp_uart0_config(void)
{
    usart_deinit(USART0);
    usart_baudrate_set(USART0, 115200U);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_interrupt_enable(USART0, USART_INT_RBNE);
    usart_interrupt_enable(USART0, USART_INT_IDLE);
}

static void bsp_uart1_config(void)
{
    usart_deinit(USART1);
    usart_baudrate_set(USART1, 115200U);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_interrupt_enable(USART1, USART_INT_RBNE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);
}

/* ======== USART0/1/2 私有函数实现 -- NVIC ======== */

static void bsp_uart2_nvic_init(void)
{
    /* preempt=1, sub=2 → NVIC=0x58, >= configMAX_SYSCALL(0x50) */
    nvic_irq_enable(USART2_IRQn, 1U, 2U);
}

static void bsp_uart0_nvic_init(void)
{
    nvic_irq_enable(USART0_IRQn, 2U, 0U);
}

static void bsp_uart1_nvic_init(void)
{
    nvic_irq_enable(USART1_IRQn, 3U, 0U);
}

/* ======== USART0/1/2 ISR 实现 ======== */

/*
 * NOTE: USART0/1/2 ISR handlers are conditionally compiled.
 * If TC_UART_DRIVER_ENABLED is defined, tc_uart (DMA + IDLE) driver
 * provides its own ISR handlers for USART0/1/2 and DMA0_Channel1~6.
 * These legacy bsp_uart ISRs are excluded to avoid duplicate symbol errors.
 * UART3 ISR is always compiled (tc_uart does not support UART3).
 */

void USART2_IRQHandler(void)
{
    SEGGER_RTT_printf(0, "[DIAG] USART2_IRQ_ENTER\n");
    bsp_iwdg_feed();
    if (SET == usart_interrupt_flag_get(USART2, USART_INT_FLAG_RBNE)) {
        uint8_t byte = (uint8_t)(usart_data_receive(USART2) & 0xFFU);
        ring_buffer_put(&g_uart2_rx_rb, byte);
    }

    if (SET == usart_interrupt_flag_get(USART2, USART_INT_FLAG_RBNE_ORERR)) {
        usart_flag_clear(USART2, USART_FLAG_ORERR);
    }

    if (SET == usart_interrupt_flag_get(USART2, USART_INT_FLAG_IDLE)) {
        (void)usart_data_receive(USART2);
    }
}

void USART0_IRQHandler(void)
{
    if (SET == usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE)) {
        uint8_t byte = (uint8_t)(usart_data_receive(USART0) & 0xFFU);
        ring_buffer_put(&g_uart0_rx_rb, byte);
    }

    if (SET == usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE_ORERR)) {
        usart_flag_clear(USART0, USART_FLAG_ORERR);
    }

    if (SET == usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE)) {
        (void)usart_data_receive(USART0);
    }
}

void USART1_IRQHandler(void)
{
    if (SET == usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE)) {
        uint8_t byte = (uint8_t)(usart_data_receive(USART1) & 0xFFU);
        ring_buffer_put(&g_uart1_rx_rb, byte);
    }

    if (SET == usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE_ORERR)) {
        usart_flag_clear(USART1, USART_FLAG_ORERR);
    }

    if (SET == usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE)) {
        (void)usart_data_receive(USART1);
    }
}

/* ********************************************************************** */
/* ======== UART3 路径（原 bsp_uart -- 打印机 Ch3）======== */
/* ********************************************************************** */

/* ======== UART3 全局变量 ======== */

/** UART3 接收环形缓冲区数据存储区 (打印机 Ch3) */
static uint8_t g_uart3_rx_buf[BSP_UART3_RX_BUF_SIZE];

/** UART3 接收环形缓冲区 -- ISR 写入，打印机协议层读取 */
ring_buffer_t g_uart3_rx_rb;

/* ======== UART3 私有函数声明 ======== */

static void bsp_uart3_gpio_init(void);
static void bsp_uart3_config(void);
static void bsp_uart3_nvic_init(void);

/* ======== UART3 公有函数实现 -- 初始化 ======== */

void bsp_uart3_init(void)
{
    ring_buffer_init(&g_uart3_rx_rb, g_uart3_rx_buf, BSP_UART3_RX_BUF_SIZE);
    bsp_uart3_gpio_init();
    bsp_uart3_config();
    bsp_uart3_nvic_init();
    usart_enable(UART3);
    LOG_INFO("UART3 (Printer DP900) init OK, 9600-8-N-1");
}

/* ======== UART3 公有函数实现 -- 阻塞发送 ======== */

void bsp_uart3_send(const uint8_t *data, uint16_t len)
{
    uint16_t i;
    TickType_t start;
    TickType_t now;
    uint32_t elapsed_ms;

    if ((data == NULL) || (len == 0U)) {
        return;
    }

    SEGGER_RTT_printf(0, "[UART3-TX] %u bytes:", (unsigned int)len);
    for (i = 0U; i < len; i++) {
        SEGGER_RTT_printf(0, " %02X", (unsigned int)data[i]);
    }
    SEGGER_RTT_printf(0, "\n");

    /*
     * P0-2: 移除发送循环内的 bsp_iwdg_feed()，增加超时保护。
     * 硬件挂起时 IWDG 可正常复位系统，不再被喂狗掩盖。
     * 每字节 TBE 等待超时 100ms，TC 等待超时 500ms。
     */
    for (i = 0U; i < len; i++) {
        start = xTaskGetTickCount();
        while (RESET == usart_flag_get(UART3, USART_FLAG_TBE)) {
            now = xTaskGetTickCount();
            elapsed_ms = (uint32_t)((now >= start)
                ? (now - start) * (uint32_t)portTICK_PERIOD_MS
                : ((TickType_t)(-1U) - start + now + 1U) * (uint32_t)portTICK_PERIOD_MS);
            if (elapsed_ms >= 100U) {
                LOG_INFO("[UART3-TX] FAIL: TBE timeout at byte %u/%u",
                         (unsigned int)(i + 1U), (unsigned int)len);
                return;
            }
        }
        usart_data_transmit(UART3, data[i]);
    }

    start = xTaskGetTickCount();
    while (RESET == usart_flag_get(UART3, USART_FLAG_TC)) {
        now = xTaskGetTickCount();
        elapsed_ms = (uint32_t)((now >= start)
            ? (now - start) * (uint32_t)portTICK_PERIOD_MS
            : ((TickType_t)(-1U) - start + now + 1U) * (uint32_t)portTICK_PERIOD_MS);
        if (elapsed_ms >= 500U) {
            LOG_INFO("[UART3-TX] FAIL: TC timeout after %u bytes", (unsigned int)len);
            return;
        }
    }

    SEGGER_RTT_printf(0, "[UART3-TX] done, TC reached\n");
}

/* ======== UART3 公有函数实现 -- 非阻塞接收/查询 ======== */

uint16_t bsp_uart3_recv(uint8_t *buf, uint16_t max_len)
{
    uint16_t read_count = 0U;

    if ((buf == NULL) || (max_len == 0U)) {
        return 0U;
    }

    while ((read_count < max_len) && (ring_buffer_available(&g_uart3_rx_rb) > 0U)) {
        buf[read_count] = ring_buffer_get(&g_uart3_rx_rb);
        read_count++;
    }

    return read_count;
}

uint16_t bsp_uart3_rx_available(void)
{
    return ring_buffer_available(&g_uart3_rx_rb);
}

uint8_t bsp_uart3_peek_byte(uint16_t offset)
{
    return ring_buffer_peek(&g_uart3_rx_rb, offset);
}

uint8_t bsp_uart3_get_byte(void)
{
    return ring_buffer_get(&g_uart3_rx_rb);
}

void bsp_uart3_flush_rx(void)
{
    ring_buffer_reset(&g_uart3_rx_rb);
}

/* ======== UART3 私有函数实现 -- GPIO ======== */

static void bsp_uart3_gpio_init(void)
{
    gpio_init(BSP_UART3_TX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_UART3_TX_PIN);
    gpio_init(BSP_UART3_RX_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, BSP_UART3_RX_PIN);
}

/* ======== UART3 私有函数实现 -- 通信参数 ======== */

static void bsp_uart3_config(void)
{
    usart_deinit(UART3);
    usart_baudrate_set(UART3, 9600U);
    usart_word_length_set(UART3, USART_WL_8BIT);
    usart_stop_bit_set(UART3, USART_STB_1BIT);
    usart_parity_config(UART3, USART_PM_NONE);
    usart_transmit_config(UART3, USART_TRANSMIT_ENABLE);
    usart_receive_config(UART3, USART_RECEIVE_ENABLE);
    usart_interrupt_enable(UART3, USART_INT_RBNE);
    usart_interrupt_enable(UART3, USART_INT_IDLE);
}

/* ======== UART3 私有函数实现 -- NVIC ======== */

static void bsp_uart3_nvic_init(void)
{
    nvic_irq_enable(UART3_IRQn, 4U, 0U);
}

/* ======== UART3 ISR ======== */

void UART3_IRQHandler(void)
{
    if (SET == usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE)) {
        uint8_t byte = (uint8_t)(usart_data_receive(UART3) & 0xFFU);
        SEGGER_RTT_printf(0, "[UART3-RX] 0x%02X\n", (unsigned int)byte);
        ring_buffer_put(&g_uart3_rx_rb, byte);
    }

    if (SET == usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE_ORERR)) {
        usart_flag_clear(UART3, USART_FLAG_ORERR);
    }

    if (SET == usart_interrupt_flag_get(UART3, USART_INT_FLAG_IDLE)) {
        (void)usart_data_receive(UART3);
    }
}

#endif /* TC_UART_DRIVER_ENABLED */
