#include "tc_uart.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include <string.h>

/* ======== 常量定义 ======== */
#define TC_UART_DEFAULT_RX_RING_SIZE 1024U
#define TC_UART_DEFAULT_RX_DMA_SIZE  256U
#define TC_UART_DEFAULT_TX_DMA_SIZE  256U

/* ======== 私有类型定义 ======== */
typedef struct {
    uint32_t usart_periph;
    rcu_periph_enum rcu_usart;
    IRQn_Type usart_irqn;

    uint32_t dma_periph;
    rcu_periph_enum rcu_dma;
    dma_channel_enum dma_rx_channel;
    dma_channel_enum dma_tx_channel;
    IRQn_Type dma_rx_irqn;
    IRQn_Type dma_tx_irqn;
} tc_uart_hw_map_t;

struct tc_uart_handle {
    tc_uart_config_t cfg;
    const tc_uart_hw_map_t *hw;

    uint8_t *rx_ring_buffer;
    uint16_t rx_ring_size;
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    volatile uint32_t rx_overflow_cnt;

    uint8_t *rx_dma_buffer;
    uint16_t rx_dma_size;
    volatile uint16_t rx_dma_last_pos;

    uint8_t *tx_dma_buffer;
    uint16_t tx_dma_size;
    volatile uint8_t tx_dma_busy;

    SemaphoreHandle_t tx_lock;
    SemaphoreHandle_t tx_done_sem;
};

/* ======== 私有数据 ======== */
static const tc_uart_hw_map_t s_uart_hw_map[TC_UART_PORT_MAX] = {
    {
        USART0,
        RCU_USART0,
        USART0_IRQn,
        DMA0,
        RCU_DMA0,
        DMA_CH4,
        DMA_CH3,
        DMA0_Channel4_IRQn,
        DMA0_Channel3_IRQn,
    },
    {
        USART1,
        RCU_USART1,
        USART1_IRQn,
        DMA0,
        RCU_DMA0,
        DMA_CH5,
        DMA_CH6,
        DMA0_Channel5_IRQn,
        DMA0_Channel6_IRQn,
    },
    {
        USART2,
        RCU_USART2,
        USART2_IRQn,
        DMA0,
        RCU_DMA0,
        DMA_CH2,
        DMA_CH1,
        DMA0_Channel2_IRQn,
        DMA0_Channel1_IRQn,
    },
};

static tc_uart_handle_t *s_uart_handles[TC_UART_PORT_MAX] = {0};

/* ======== 私有函数声明 ======== */
static uint16_t tc_uart_ring_write(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint16_t *dropped);
static void tc_uart_emit_event(tc_uart_handle_t *uart, uint32_t event, uint16_t data_len);

static void tc_uart_gpio_init(const tc_uart_handle_t *uart);
static void tc_uart_usart_init(const tc_uart_handle_t *uart);
static void tc_uart_dma_rx_init(tc_uart_handle_t *uart);
static void tc_uart_dma_tx_init(tc_uart_handle_t *uart);
static void tc_uart_nvic_enable(const tc_uart_handle_t *uart);
static void tc_uart_nvic_disable(const tc_uart_handle_t *uart);

static void tc_uart_irq_usart(tc_uart_port_t port);
static void tc_uart_irq_dma_rx(tc_uart_port_t port);
static void tc_uart_irq_dma_tx(tc_uart_port_t port);
static void tc_uart_rx_drain_from_dma(tc_uart_handle_t *uart, uint32_t event_base);

static tc_uart_status_t tc_uart_take_lock(tc_uart_handle_t *uart, uint32_t timeout_ms);
static void tc_uart_give_lock(tc_uart_handle_t *uart);
static tc_uart_status_t tc_uart_wait_flag(uint32_t periph, usart_flag_enum flag, uint32_t timeout_ms);
static tc_uart_status_t tc_uart_write_polling(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms);
static tc_uart_status_t tc_uart_write_dma(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms);
static tc_uart_status_t tc_uart_wait_tx_done(tc_uart_handle_t *uart, uint32_t timeout_ms);

/* ======== 公有函数实现 ======== */
/*************************************************************************
*    @brief        填充UART默认配置参数
*    @param        cfg      配置结构体指针（输出）
*    @param        port     UART端口号
*    @param        baudrate 波特率
*    @retval       None
*    @note         默认使能DMA发送和接收，使用PA9/PA10作为UART0引脚
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
void tc_uart_default_config(tc_uart_config_t *cfg, tc_uart_port_t port, uint32_t baudrate)
{
    if (cfg == NULL) {
        return;
    }

    memset(cfg, 0, sizeof(*cfg));
    cfg->port = port;
    cfg->baudrate = baudrate;
    cfg->word_length = USART_WL_8BIT;
    cfg->stop_bits = USART_STB_1BIT;
    cfg->parity = USART_PM_NONE;

    cfg->tx_dma_enable = 1U;
    cfg->rx_dma_enable = 1U;
    cfg->uart0_pinmux = TC_UART0_PINMUX_PA9_PA10;

    cfg->rx_ring_size = TC_UART_DEFAULT_RX_RING_SIZE;
    cfg->rx_dma_size = TC_UART_DEFAULT_RX_DMA_SIZE;
    cfg->tx_dma_size = TC_UART_DEFAULT_TX_DMA_SIZE;

    cfg->irq_preempt_prio = 6U;
    cfg->irq_sub_prio = 0U;
}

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
tc_uart_status_t tc_uart_init(tc_uart_handle_t **out_uart, const tc_uart_config_t *cfg)
{
    tc_uart_handle_t *uart;

    /* 基础参数校验：空指针、端口号超限、波特率为0 */
    if ((out_uart == NULL) || (cfg == NULL) || (cfg->port >= TC_UART_PORT_MAX) || (cfg->baudrate == 0U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

    /* 端口互斥检查：同一端口不允许重复初始化 */
    if (s_uart_handles[cfg->port] != NULL) {
        return TC_UART_STATUS_BUSY;
    }

    /* 各缓冲区大小最小值校验 */
    if (cfg->rx_ring_size < 2U) {
        return TC_UART_STATUS_INVALID_PARAM;
    }
    if ((cfg->rx_dma_enable != 0U) && (cfg->rx_dma_size < 2U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }
    if ((cfg->tx_dma_enable != 0U) && (cfg->tx_dma_size < 1U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

    /* 主Handle分配，含零初始化 */
    uart = (tc_uart_handle_t *)pvPortMalloc(sizeof(tc_uart_handle_t));
    if (uart == NULL) {
        return TC_UART_STATUS_NO_MEMORY;
    }
    memset(uart, 0, sizeof(*uart));

    uart->cfg = *cfg;
    uart->hw = &s_uart_hw_map[cfg->port];
    uart->rx_ring_size = cfg->rx_ring_size;
    uart->rx_dma_size = cfg->rx_dma_size;
    uart->tx_dma_size = cfg->tx_dma_size;

    /* RX环形缓冲区分配 */
    uart->rx_ring_buffer = (uint8_t *)pvPortMalloc(uart->rx_ring_size);
    if (uart->rx_ring_buffer == NULL) {
        vPortFree(uart);
        return TC_UART_STATUS_NO_MEMORY;
    }

    /* 可选RX DMA缓冲区分配 */
    if (cfg->rx_dma_enable != 0U) {
        uart->rx_dma_buffer = (uint8_t *)pvPortMalloc(uart->rx_dma_size);
        if (uart->rx_dma_buffer == NULL) {
            vPortFree(uart->rx_ring_buffer);
            vPortFree(uart);
            return TC_UART_STATUS_NO_MEMORY;
        }
    }

    /* 可选TX DMA缓冲区分配 */
    if (cfg->tx_dma_enable != 0U) {
        uart->tx_dma_buffer = (uint8_t *)pvPortMalloc(uart->tx_dma_size);
        if (uart->tx_dma_buffer == NULL) {
            if (uart->rx_dma_buffer != NULL) {
                vPortFree(uart->rx_dma_buffer);
            }
            vPortFree(uart->rx_ring_buffer);
            vPortFree(uart);
            return TC_UART_STATUS_NO_MEMORY;
        }
    }

    /* TX互斥锁创建，保证写操作的原子性 */
    uart->tx_lock = xSemaphoreCreateMutex();
    if (uart->tx_lock == NULL) {
        if (uart->tx_dma_buffer != NULL) {
            vPortFree(uart->tx_dma_buffer);
        }
        if (uart->rx_dma_buffer != NULL) {
            vPortFree(uart->rx_dma_buffer);
        }
        vPortFree(uart->rx_ring_buffer);
        vPortFree(uart);
        return TC_UART_STATUS_NO_MEMORY;
    }

    /* TX完成信号量创建（仅DMA模式需要） */
    if (cfg->tx_dma_enable != 0U) {
        uart->tx_done_sem = xSemaphoreCreateBinary();
        if (uart->tx_done_sem == NULL) {
            vSemaphoreDelete(uart->tx_lock);
            if (uart->tx_dma_buffer != NULL) {
                vPortFree(uart->tx_dma_buffer);
            }
            if (uart->rx_dma_buffer != NULL) {
                vPortFree(uart->rx_dma_buffer);
            }
            vPortFree(uart->rx_ring_buffer);
            vPortFree(uart);
            return TC_UART_STATUS_NO_MEMORY;
        }
    }

    /* 硬件初始化顺序：GPIO -> USART -> DMA -> NVIC */
    tc_uart_gpio_init(uart);
    tc_uart_usart_init(uart);

    if (cfg->rx_dma_enable != 0U) {
        tc_uart_dma_rx_init(uart);
    }
    if (cfg->tx_dma_enable != 0U) {
        tc_uart_dma_tx_init(uart);
    }

    s_uart_handles[cfg->port] = uart;
    tc_uart_nvic_enable(uart);

    *out_uart = uart;
    return TC_UART_STATUS_OK;
}

/*************************************************************************
*    @brief        反初始化UART并释放所有资源
*    @param        uart UART handle指针
*    @retval       None
*    @note         释放顺序与初始化相反：NVIC -> 中断禁用 -> DMA/USART关闭 -> 信号量/锁 -> 缓冲区 -> Handle
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
void tc_uart_deinit(tc_uart_handle_t *uart)
{
    if (uart == NULL) {
        return;
    }

    /* 从全局表中移除，阻止中断回调继续访问 */
    if ((uart->cfg.port < TC_UART_PORT_MAX) && (s_uart_handles[uart->cfg.port] == uart)) {
        s_uart_handles[uart->cfg.port] = NULL;
    }

    tc_uart_nvic_disable(uart);

    /* 关闭USART接收/空闲中断（不论是否使用DMA） */
    usart_interrupt_disable(uart->hw->usart_periph, USART_INT_IDLE);
    usart_interrupt_disable(uart->hw->usart_periph, USART_INT_RBNE);

    /* 关闭RX DMA */
    if (uart->cfg.rx_dma_enable != 0U) {
        usart_dma_receive_config(uart->hw->usart_periph, USART_RECEIVE_DMA_DISABLE);
        dma_interrupt_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_HTF | DMA_INT_FTF | DMA_INT_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel);
    }

    /* 关闭TX DMA */
    if (uart->cfg.tx_dma_enable != 0U) {
        usart_dma_transmit_config(uart->hw->usart_periph, USART_TRANSMIT_DMA_DISABLE);
        dma_interrupt_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FTF | DMA_INT_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
    }

    /* 关闭USART并释放时钟 */
    usart_disable(uart->hw->usart_periph);
    usart_deinit(uart->hw->usart_periph);
    rcu_periph_clock_disable(uart->hw->rcu_usart);

    /* 释放同步对象 */
    if (uart->tx_done_sem != NULL) {
        vSemaphoreDelete(uart->tx_done_sem);
    }
    if (uart->tx_lock != NULL) {
        vSemaphoreDelete(uart->tx_lock);
    }

    /* 释放DMA缓冲区（若已分配） */
    if (uart->tx_dma_buffer != NULL) {
        vPortFree(uart->tx_dma_buffer);
    }
    if (uart->rx_dma_buffer != NULL) {
        vPortFree(uart->rx_dma_buffer);
    }
    if (uart->rx_ring_buffer != NULL) {
        vPortFree(uart->rx_ring_buffer);
    }

    vPortFree(uart);
}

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
tc_uart_status_t tc_uart_write(tc_uart_handle_t *uart,
                               const uint8_t *data,
                               uint16_t len,
                               uint32_t timeout_ms)
{
    tc_uart_status_t status;

    if ((uart == NULL) || (data == NULL) || (len == 0U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

    /* 获取TX锁，防止多任务并发写 */
    status = tc_uart_take_lock(uart, timeout_ms);
    if (status != TC_UART_STATUS_OK) {
        return status;
    }

    /* 根据TX模式选择发送路径 */
    if (uart->cfg.tx_dma_enable != 0U) {
        status = tc_uart_write_dma(uart, data, len, timeout_ms);
    } else {
        status = tc_uart_write_polling(uart, data, len, timeout_ms);
    }

    tc_uart_give_lock(uart);
    return status;
}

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
uint16_t tc_uart_read(tc_uart_handle_t *uart, uint8_t *data, uint16_t max_len)
{
    uint16_t copied;
    uint16_t tail;

    if ((uart == NULL) || (data == NULL) || (max_len == 0U)) {
        return 0U;
    }

    copied = 0U;
    while (copied < max_len) {
        tail = uart->rx_tail;
        if (tail == uart->rx_head) {
            /* 缓冲区为空，退出 */
            break;
        }

        /* 从tail位置取出数据，tail前移（环形回绕） */
        data[copied] = uart->rx_ring_buffer[tail];
        tail++;
        if (tail >= uart->rx_ring_size) {
            tail = 0U;
        }
        uart->rx_tail = tail;
        copied++;
    }

    return copied;
}

/*************************************************************************
*    @brief        查询RX环形缓冲区中可读数据字节数
*    @param        uart UART handle指针
*    @retval       可读字节数
*    @note         处理head绕回tail的环形计数情况；head追上tail时视为空
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint16_t tc_uart_rx_available(const tc_uart_handle_t *uart)
{
    uint16_t head;
    uint16_t tail;

    if (uart == NULL) {
        return 0U;
    }

    head = uart->rx_head;
    tail = uart->rx_tail;

    /* head >= tail：连续区间；head < tail：跨越末尾，需加环形长度 */
    if (head >= tail) {
        return (uint16_t)(head - tail);
    }

    return (uint16_t)(uart->rx_ring_size - tail + head);
}

/*************************************************************************
*    @brief        查询RX缓冲区溢出次数
*    @param        uart UART handle指针
*    @retval       溢出事件累计次数
*    @note         溢出发生在DMA/中断往环形缓冲区写数据时缓冲区已满
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint32_t tc_uart_rx_overflow_count(const tc_uart_handle_t *uart)
{
    if (uart == NULL) {
        return 0U;
    }
    return uart->rx_overflow_cnt;
}

/* ======== 私有函数实现 ======== */
/*************************************************************************
*    @brief        将毫秒超时值转换为FreeRTOS心跳计数
*    @param        timeout_ms 超时时间（毫秒），TC_UART_WAIT_FOREVER表示永久等待
*    @retval       FreeRTOS心跳计数值，portMAX_DELAY表示永久等待
*    @note         仅在调度器运行状态下转换，否则返回0
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static TickType_t tc_uart_ms_to_ticks(uint32_t timeout_ms)
{
    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        return portMAX_DELAY;
    }
    return pdMS_TO_TICKS(timeout_ms);
}

/*************************************************************************
*    @brief        查询FreeRTOS调度器是否正在运行
*    @param        None
*    @retval       1U 调度器运行中，0U 调度器未运行
*    @note         用于区分中断上下文和任务上下文的超时等待逻辑
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static uint8_t tc_uart_scheduler_running(void)
{
    return (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) ? 1U : 0U;
}

/*************************************************************************
*    @brief        初始化UART对应GPIO引脚
*    @param        uart UART handle指针
*    @retval       None
*    @note         TX配置为复用推挽输出（50MHz），RX配置为上拉输入；PORT0支持引脚映射切换
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_gpio_init(const tc_uart_handle_t *uart)
{
    if (uart->cfg.port == TC_UART_PORT0) {
        rcu_periph_clock_enable(RCU_AF);

        if (uart->cfg.uart0_pinmux == TC_UART0_PINMUX_PB6_PB7) {
            /* 使用PB6/PB7重映射引脚 */
            rcu_periph_clock_enable(RCU_GPIOB);
            gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);
            gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
            gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_7);
        } else {
            /* 默认使用PA9/PA10 */
            rcu_periph_clock_enable(RCU_GPIOA);
            gpio_pin_remap_config(GPIO_USART0_REMAP, DISABLE);
            gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
            gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
        }
    } else if (uart->cfg.port == TC_UART_PORT1) {
        /* UART1使用PA2/PA3 */
        rcu_periph_clock_enable(RCU_AF);
        rcu_periph_clock_enable(RCU_GPIOA);
        gpio_pin_remap_config(GPIO_USART1_REMAP, DISABLE);
        gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
        gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
    } else {
        /* UART2使用PB10/PB11，关闭所有重映射 */
        rcu_periph_clock_enable(RCU_AF);
        rcu_periph_clock_enable(RCU_GPIOB);
        gpio_pin_remap_config(GPIO_USART2_PARTIAL_REMAP, DISABLE);
        gpio_pin_remap_config(GPIO_USART2_FULL_REMAP, DISABLE);
        gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
        gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    }
}

/*************************************************************************
*    @brief        初始化USART外设
*    @param        uart UART handle指针
*    @retval       None
*    @note         使能接收和发送；空闲中断始终使能（用于DMA模式帧检测）；非DMA模式额外使能RBNE中断
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_usart_init(const tc_uart_handle_t *uart)
{
    rcu_periph_clock_enable(uart->hw->rcu_usart);

    usart_deinit(uart->hw->usart_periph);
    usart_baudrate_set(uart->hw->usart_periph, uart->cfg.baudrate);
    usart_word_length_set(uart->hw->usart_periph, uart->cfg.word_length);
    usart_stop_bit_set(uart->hw->usart_periph, uart->cfg.stop_bits);
    usart_parity_config(uart->hw->usart_periph, uart->cfg.parity);

    usart_receive_config(uart->hw->usart_periph, USART_RECEIVE_ENABLE);
    usart_transmit_config(uart->hw->usart_periph, USART_TRANSMIT_ENABLE);

    /* 空闲中断始终使能：DMA模式下用于帧边界检测 */
    usart_interrupt_enable(uart->hw->usart_periph, USART_INT_IDLE);
    /* 非DMA模式使用RBNE中断直接接收字节 */
    if (uart->cfg.rx_dma_enable == 0U) {
        usart_interrupt_enable(uart->hw->usart_periph, USART_INT_RBNE);
    }

    usart_enable(uart->hw->usart_periph);
}

/*************************************************************************
*    @brief        初始化RX DMA通道
*    @param        uart UART handle指针
*    @retval       None
*    @note         DMA循环模式使能，DMA从USART_DATA寄存器搬运到内存缓冲区；半满/全满/错误均产生中断
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_dma_rx_init(tc_uart_handle_t *uart)
{
    dma_parameter_struct dma_cfg;

    rcu_periph_clock_enable(uart->hw->rcu_dma);

    dma_deinit(uart->hw->dma_periph, uart->hw->dma_rx_channel);

    /* USART_DATA为外设地址，固定不递增；内存地址递增 */
    dma_cfg.periph_addr = (uint32_t)&USART_DATA(uart->hw->usart_periph);
    dma_cfg.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_cfg.memory_addr = (uint32_t)uart->rx_dma_buffer;
    dma_cfg.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_cfg.number = uart->rx_dma_size;
    dma_cfg.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_cfg.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_cfg.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_cfg.direction = DMA_PERIPHERAL_TO_MEMORY;

    dma_init(uart->hw->dma_periph, uart->hw->dma_rx_channel, &dma_cfg);
    dma_circulation_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel); /* 循环模式：缓冲区填满后从头继续 */
    dma_memory_to_memory_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel);

    dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF | DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
    dma_interrupt_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_HTF | DMA_INT_FTF | DMA_INT_ERR);

    usart_dma_receive_config(uart->hw->usart_periph, USART_RECEIVE_DMA_ENABLE);
    dma_channel_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel);
}

/*************************************************************************
*    @brief        初始化TX DMA通道
*    @param        uart UART handle指针
*    @retval       None
*    @note         DMA非循环模式，每次发送前配置number；初始channel关闭，由write_dma触发使能
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_dma_tx_init(tc_uart_handle_t *uart)
{
    dma_parameter_struct dma_cfg;

    rcu_periph_clock_enable(uart->hw->rcu_dma);

    dma_deinit(uart->hw->dma_periph, uart->hw->dma_tx_channel);

    dma_cfg.periph_addr = (uint32_t)&USART_DATA(uart->hw->usart_periph);
    dma_cfg.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_cfg.memory_addr = (uint32_t)uart->tx_dma_buffer;
    dma_cfg.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_cfg.number = 0U; /* 初始为0，实际在write_dma中按需配置 */
    dma_cfg.priority = DMA_PRIORITY_HIGH;
    dma_cfg.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_cfg.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_cfg.direction = DMA_MEMORY_TO_PERIPHERAL;

    dma_init(uart->hw->dma_periph, uart->hw->dma_tx_channel, &dma_cfg);
    dma_circulation_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel); /* 非循环：每次传输需重新配置 */
    dma_memory_to_memory_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

    dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
    dma_interrupt_enable(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FTF | DMA_INT_ERR);

    usart_dma_transmit_config(uart->hw->usart_periph, USART_TRANSMIT_DMA_ENABLE);
    dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel); /* 初始关闭，由write_dma按次使能 */
}

/*************************************************************************
*    @brief        使能UART及DMA中断
*    @param        uart UART handle指针
*    @retval       None
*    @note         USART中断始终使能；DMA中断根据配置条件使能；使用配置的优先级
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_nvic_enable(const tc_uart_handle_t *uart)
{
    nvic_irq_enable(uart->hw->usart_irqn, uart->cfg.irq_preempt_prio, uart->cfg.irq_sub_prio);

    if (uart->cfg.rx_dma_enable != 0U) {
        nvic_irq_enable(uart->hw->dma_rx_irqn, uart->cfg.irq_preempt_prio, uart->cfg.irq_sub_prio);
    }
    if (uart->cfg.tx_dma_enable != 0U) {
        nvic_irq_enable(uart->hw->dma_tx_irqn, uart->cfg.irq_preempt_prio, uart->cfg.irq_sub_prio);
    }
}

/*************************************************************************
*    @brief        禁用UART及DMA中断
*    @param        uart UART handle指针
*    @retval       None
*    @note         USART中断始终禁用；DMA中断根据配置条件禁用
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_nvic_disable(const tc_uart_handle_t *uart)
{
    nvic_irq_disable(uart->hw->usart_irqn);

    if (uart->cfg.rx_dma_enable != 0U) {
        nvic_irq_disable(uart->hw->dma_rx_irqn);
    }
    if (uart->cfg.tx_dma_enable != 0U) {
        nvic_irq_disable(uart->hw->dma_tx_irqn);
    }
}

/*************************************************************************
*    @brief        往RX环形缓冲区写入数据
*    @param        uart     UART handle指针
*    @param        data     数据源指针（输入）
*    @param        len      数据长度
*    @param        dropped  丢弃字节数输出指针（可为NULL）
*    @retval       实际写入字节数
*    @note         head追赶tail时判定为溢出，数据被丢弃而非覆盖；调用方需对中断上下文做保护
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static uint16_t tc_uart_ring_write(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint16_t *dropped)
{
    uint16_t i;
    uint16_t written;
    uint16_t local_drop;
    uint16_t head;
    uint16_t next;

    written = 0U;
    local_drop = 0U;

    for (i = 0U; i < len; i++) {
        /* 计算下一个head位置（环形回绕） */
        head = uart->rx_head;
        next = (uint16_t)(head + 1U);
        if (next >= uart->rx_ring_size) {
            next = 0U;
        }

        /* 缓冲区满：next追上tail，丢弃该字节 */
        if (next == uart->rx_tail) {
            local_drop++;
            continue;
        }

        /* 写入数据并推进head */
        uart->rx_ring_buffer[head] = data[i];
        uart->rx_head = next;
        written++;
    }

    /* 累计溢出计数 */
    if (local_drop > 0U) {
        uart->rx_overflow_cnt += local_drop;
    }

    if (dropped != NULL) {
        *dropped = local_drop;
    }

    return written;
}

/*************************************************************************
*    @brief        触发UART事件回调
*    @param        uart      UART handle指针
*    @param        event     事件掩码（TC_UART_EVENT_*）
*    @param        data_len  关联数据长度（如RX可用字节数）
*    @retval       None
*    @note         event为0时不触发回调；回调在中断或调用上下文执行
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_emit_event(tc_uart_handle_t *uart, uint32_t event, uint16_t data_len)
{
    if ((uart->cfg.event_cb != NULL) && (event != 0U)) {
        uart->cfg.event_cb(uart, event, data_len, uart->cfg.event_cb_arg);
    }
}

/*************************************************************************
*    @brief        从DMA缓冲区将接收数据转储到环形缓冲区
*    @param        uart       UART handle指针
*    @param        event_base 基础事件掩码（入口事件，如IDLE帧事件）
*    @retval       None
*    @note         处理DMA循环缓冲区跨越末尾的边界情况；区分新数据事件和溢出事件
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_rx_drain_from_dma(tc_uart_handle_t *uart, uint32_t event_base)
{
    uint16_t pos;
    uint16_t last;
    uint16_t written;
    uint16_t dropped;
    uint16_t tmp_drop;
    uint32_t event;

    if ((uart == NULL) || (uart->cfg.rx_dma_enable == 0U)) {
        return;
    }

    /* 通过剩余传输计数推算当前DMA位置：pos = size - remaining */
    pos = (uint16_t)(uart->rx_dma_size - dma_transfer_number_get(uart->hw->dma_periph, uart->hw->dma_rx_channel));
    last = uart->rx_dma_last_pos;

    written = 0U;
    dropped = 0U;

    if (pos != last) {
        /* pos > last：数据未跨越末尾，直接copy [last, pos) */
        if (pos > last) {
            written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[last], (uint16_t)(pos - last), &tmp_drop);
            dropped += tmp_drop;
        } else {
            /* pos < last：数据跨越DMA缓冲区末尾，分两段copy [last, end) + [0, pos) */
            written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[last], (uint16_t)(uart->rx_dma_size - last), &tmp_drop);
            dropped += tmp_drop;
            if (pos > 0U) {
                written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[0], pos, &tmp_drop);
                dropped += tmp_drop;
            }
        }
        uart->rx_dma_last_pos = pos;
    }

    /* 组装事件：基础事件 + 新数据事件 + 溢出事件 */
    event = event_base;
    if (written > 0U) {
        event |= TC_UART_EVENT_RX_DATA;
    }
    if (dropped > 0U) {
        event |= TC_UART_EVENT_RX_OVERFLOW;
    }

    tc_uart_emit_event(uart, event, written);
}

/*************************************************************************
*    @brief        USART中断处理函数
*    @param        port UART端口号
*    @retval       None
*    @note         处理非DMA模式的字节接收、空闲帧检测（DMA模式下触发转储）、错误标志（溢出/噪声/帧/奇偶）
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_irq_usart(tc_uart_port_t port)
{
    tc_uart_handle_t *uart;
    uint32_t event;
    uint8_t data_byte;
    uint16_t dropped;

    if (port >= TC_UART_PORT_MAX) {
        return;
    }

    uart = s_uart_handles[port];
    if (uart == NULL) {
        return;
    }

    /* 非DMA模式：RBNE中断直接接收字节 */
    if ((uart->cfg.rx_dma_enable == 0U) && (usart_interrupt_flag_get(uart->hw->usart_periph, USART_INT_FLAG_RBNE) != RESET)) {
        data_byte = (uint8_t)usart_data_receive(uart->hw->usart_periph);
        dropped = 0U;
        tc_uart_ring_write(uart, &data_byte, 1U, &dropped);
        if (dropped > 0U) {
            tc_uart_emit_event(uart, TC_UART_EVENT_RX_OVERFLOW, 0U);
        }
    }

    /* 空闲中断：表示一帧数据接收完毕（DMA模式触发数据转储） */
    if (usart_interrupt_flag_get(uart->hw->usart_periph, USART_INT_FLAG_IDLE) != RESET) {
        (void)USART_STAT0(uart->hw->usart_periph);
        (void)usart_data_receive(uart->hw->usart_periph); /* 读STAT0和DATA清除IDLE标志 */
        usart_interrupt_flag_clear(uart->hw->usart_periph, USART_INT_FLAG_IDLE);

        if (uart->cfg.rx_dma_enable != 0U) {
            /* DMA模式：将DMA缓冲区数据转储到环形缓冲区 */
            tc_uart_rx_drain_from_dma(uart, TC_UART_EVENT_RX_IDLE);
        } else {
            tc_uart_emit_event(uart, TC_UART_EVENT_RX_IDLE, 0U);
        }
    }

    /* 错误标志处理：溢出/噪声/帧/奇偶错误 */
    event = 0U;
    if (usart_flag_get(uart->hw->usart_periph, USART_FLAG_ORERR) != RESET) {
        (void)usart_data_receive(uart->hw->usart_periph);
        usart_flag_clear(uart->hw->usart_periph, USART_FLAG_ORERR);
        event |= TC_UART_EVENT_RX_ERROR;
    }
    if (usart_flag_get(uart->hw->usart_periph, USART_FLAG_NERR) != RESET) {
        (void)usart_data_receive(uart->hw->usart_periph);
        usart_flag_clear(uart->hw->usart_periph, USART_FLAG_NERR);
        event |= TC_UART_EVENT_RX_ERROR;
    }
    if (usart_flag_get(uart->hw->usart_periph, USART_FLAG_FERR) != RESET) {
        (void)usart_data_receive(uart->hw->usart_periph);
        usart_flag_clear(uart->hw->usart_periph, USART_FLAG_FERR);
        event |= TC_UART_EVENT_RX_ERROR;
    }
    if (usart_flag_get(uart->hw->usart_periph, USART_FLAG_PERR) != RESET) {
        (void)usart_data_receive(uart->hw->usart_periph);
        usart_flag_clear(uart->hw->usart_periph, USART_FLAG_PERR);
        event |= TC_UART_EVENT_RX_ERROR;
    }

    if (event != 0U) {
        tc_uart_emit_event(uart, event, 0U);
    }
}

/*************************************************************************
*    @brief        RX DMA中断处理函数
*    @param        port UART端口号
*    @retval       None
*    @note         半满(HTF)和全满(FTF)中断均触发环形缓冲区转储；错误中断单独上报
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_irq_dma_rx(tc_uart_port_t port)
{
    tc_uart_handle_t *uart;
    uint8_t need_drain;

    if (port >= TC_UART_PORT_MAX) {
        return;
    }

    uart = s_uart_handles[port];
    if ((uart == NULL) || (uart->cfg.rx_dma_enable == 0U)) {
        return;
    }

    need_drain = 0U;

    /* 半满中断：DMA循环缓冲区前半部分已满，触发转储 */
    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF);
        need_drain = 1U;
    }

    /* 全满中断：DMA循环缓冲区全部填满，触发转储 */
    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_FTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_FTF);
        need_drain = 1U;
    }

    /* DMA传输错误 */
    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_ERR) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_ERR);
        tc_uart_emit_event(uart, TC_UART_EVENT_RX_ERROR, 0U);
    }

    if (need_drain != 0U) {
        tc_uart_rx_drain_from_dma(uart, 0U);
    }
}

/*************************************************************************
*    @brief        TX DMA中断处理函数
*    @param        port UART端口号
*    @retval       None
*    @note         FTF表示DMA传输完成；需等待USART TC标志确保数据完全发送；错误时也释放信号量并关闭通道
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_irq_dma_tx(tc_uart_port_t port)
{
    tc_uart_handle_t *uart;
    BaseType_t high_task_woken;

    if (port >= TC_UART_PORT_MAX) {
        return;
    }

    uart = s_uart_handles[port];
    if ((uart == NULL) || (uart->cfg.tx_dma_enable == 0U)) {
        return;
    }

    high_task_woken = pdFALSE;

    /* DMA传输错误 */
    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_ERR) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
        uart->tx_dma_busy = 0U;
        if (uart->tx_done_sem != NULL) {
            xSemaphoreGiveFromISR(uart->tx_done_sem, &high_task_woken);
        }
        tc_uart_emit_event(uart, TC_UART_EVENT_TX_ERROR, 0U);
    }

    /* DMA全传输完成(FTF)：数据已从内存搬运到USART，但USART可能还在移位发送 */
    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

        /* 等待USART发送完成（TC标志）确保数据真正发送完毕 */
        while (usart_flag_get(uart->hw->usart_periph, USART_FLAG_TC) == RESET) {
        }
        usart_flag_clear(uart->hw->usart_periph, USART_FLAG_TC);

        uart->tx_dma_busy = 0U;
        if (uart->tx_done_sem != NULL) {
            xSemaphoreGiveFromISR(uart->tx_done_sem, &high_task_woken);
        }

        tc_uart_emit_event(uart, TC_UART_EVENT_TX_DONE, 0U);
    }

    portYIELD_FROM_ISR(high_task_woken);
}

/*************************************************************************
*    @brief        获取TX互斥锁
*    @param        uart       UART handle指针
*    @param        timeout_ms 超时时间（毫秒）
*    @retval       TC_UART_STATUS_OK 成功
*    @retval       TC_UART_STATUS_TIMEOUT 超时（调度器运行状态）
*    @retval       TC_UART_STATUS_BUSY 锁不可用（调度器未运行状态）
*    @note         调度器未运行时采用零等待，避免死锁；内部通过信号量实现
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_uart_status_t tc_uart_take_lock(tc_uart_handle_t *uart, uint32_t timeout_ms)
{
    TickType_t ticks;

    if (uart->tx_lock == NULL) {
        return TC_UART_STATUS_OK;
    }

    if (tc_uart_scheduler_running() != 0U) {
        ticks = tc_uart_ms_to_ticks(timeout_ms);
        if (xSemaphoreTake(uart->tx_lock, ticks) != pdTRUE) {
            return TC_UART_STATUS_TIMEOUT;
        }
    } else {
        /* 调度器未运行（中断上下文/早期初始化）：零等待尝试获取锁 */
        if (xSemaphoreTake(uart->tx_lock, 0U) != pdTRUE) {
            return TC_UART_STATUS_BUSY;
        }
    }

    return TC_UART_STATUS_OK;
}

/*************************************************************************
*    @brief        释放TX互斥锁
*    @param        uart UART handle指针
*    @retval       None
*    @note         在信号量未创建（tx_lock为NULL）时无需释放
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_uart_give_lock(tc_uart_handle_t *uart)
{
    if (uart->tx_lock != NULL) {
        (void)xSemaphoreGive(uart->tx_lock);
    }
}

/*************************************************************************
*    @brief        等待USART标志位
*    @param        periph     USART外设基地址
*    @param        flag       目标标志
*    @param        timeout_ms 超时时间（毫秒），TC_UART_WAIT_FOREVER表示永久等待
*    @retval       TC_UART_STATUS_OK 标志置起
*    @retval       TC_UART_STATUS_TIMEOUT 超时
*    @note         三种上下文分支：调度器运行(任务)、零等待查询、无调度器轮询；无调度器时使用guard计数延时
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_uart_status_t tc_uart_wait_flag(uint32_t periph, usart_flag_enum flag, uint32_t timeout_ms)
{
    TickType_t start_tick;
    TickType_t timeout_tick;
    uint32_t guard;

    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        while (usart_flag_get(periph, flag) == RESET) {
        }
        return TC_UART_STATUS_OK;
    }

    if (tc_uart_scheduler_running() != 0U) {
        /* 调度器运行：任务上下文，使用心跳计数超时 */
        timeout_tick = tc_uart_ms_to_ticks(timeout_ms);
        start_tick = xTaskGetTickCount();

        while (usart_flag_get(periph, flag) == RESET) {
            if ((timeout_tick == 0U) || ((xTaskGetTickCount() - start_tick) >= timeout_tick)) {
                return TC_UART_STATUS_TIMEOUT;
            }
        }
        return TC_UART_STATUS_OK;
    }

    if (timeout_ms == 0U) {
        return (usart_flag_get(periph, flag) == RESET) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
    }

    /* 无调度器（中断/裸机）：使用busy-wait，guard ≈ timeout_ms * 16000个循环 */
    guard = timeout_ms * 16000U;
    while ((usart_flag_get(periph, flag) == RESET) && (guard > 0U)) {
        guard--;
    }

    return (usart_flag_get(periph, flag) == RESET) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
}

/*************************************************************************
*    @brief        轮询方式发送数据
*    @param        uart       UART handle指针
*    @param        data       数据缓冲区（输入）
*    @param        len        数据长度
*    @param        timeout_ms 单字节等待超时时间
*    @retval       TC_UART_STATUS_OK 成功
*    @retval       TC_UART_STATUS_TIMEOUT 等待TBE/TC超时
*    @note         每个字节等待TBE（发送缓冲空）；最后字节额外等待TC（发送移位完成）
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_uart_status_t tc_uart_write_polling(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    uint16_t i;
    tc_uart_status_t status;

    for (i = 0U; i < len; i++) {
        /* 等待发送缓冲区空（TBE） */
        status = tc_uart_wait_flag(uart->hw->usart_periph, USART_FLAG_TBE, timeout_ms);
        if (status != TC_UART_STATUS_OK) {
            return status;
        }
        usart_data_transmit(uart->hw->usart_periph, data[i]);
    }

    /* 等待最后一次传输移位完成（TC） */
    return tc_uart_wait_flag(uart->hw->usart_periph, USART_FLAG_TC, timeout_ms);
}

/*************************************************************************
*    @brief        等待TX DMA传输完成
*    @param        uart       UART handle指针
*    @param        timeout_ms 超时时间，TC_UART_WAIT_FOREVER表示永久等待
*    @retval       TC_UART_STATUS_OK 传输完成
*    @retval       TC_UART_STATUS_TIMEOUT 超时
*    @retval       TC_UART_STATUS_ERROR 信号量操作失败
*    @note         三种路径：调度器+信号量（任务阻塞）、无调度器轮询tx_dma_busy标志
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_uart_status_t tc_uart_wait_tx_done(tc_uart_handle_t *uart, uint32_t timeout_ms)
{
    TickType_t ticks;
    uint32_t guard;

    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        if ((tc_uart_scheduler_running() != 0U) && (uart->tx_done_sem != NULL)) {
            if (xSemaphoreTake(uart->tx_done_sem, portMAX_DELAY) != pdTRUE) {
                return TC_UART_STATUS_ERROR;
            }
            return TC_UART_STATUS_OK;
        }

        /* 无信号量时轮询tx_dma_busy标志 */
        while (uart->tx_dma_busy != 0U) {
        }
        return TC_UART_STATUS_OK;
    }

    if ((tc_uart_scheduler_running() != 0U) && (uart->tx_done_sem != NULL)) {
        ticks = tc_uart_ms_to_ticks(timeout_ms);
        if (xSemaphoreTake(uart->tx_done_sem, ticks) != pdTRUE) {
            return TC_UART_STATUS_TIMEOUT;
        }
        return TC_UART_STATUS_OK;
    }

    if (timeout_ms == 0U) {
        return (uart->tx_dma_busy != 0U) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
    }

    /* 无调度器：busy-wait轮询tx_dma_busy */
    guard = timeout_ms * 16000U;
    while ((uart->tx_dma_busy != 0U) && (guard > 0U)) {
        guard--;
    }

    return (uart->tx_dma_busy != 0U) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
}

/*************************************************************************
*    @brief        DMA方式发送数据
*    @param        uart       UART handle指针
*    @param        data       数据缓冲区（输入）
*    @param        len        数据长度
*    @param        timeout_ms 单次传输超时时间
*    @retval       TC_UART_STATUS_OK 成功
*    @retval       TC_UART_STATUS_ERROR DMA缓冲区未分配
*    @retval       TC_UART_STATUS_TIMEOUT 传输超时
*    @note         数据长度超过tx_dma_size时分块传输；每次传输前清空信号量防止前次遗留；关闭channel后重新配置
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_uart_status_t tc_uart_write_dma(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    uint16_t remain;
    uint16_t offset;
    uint16_t chunk;
    tc_uart_status_t status;

    if ((uart->tx_dma_buffer == NULL) || (uart->tx_dma_size == 0U)) {
        return TC_UART_STATUS_ERROR;
    }

    remain = len;
    offset = 0U;

    while (remain > 0U) {
        /* 分块：每次传输不超过tx_dma_size */
        chunk = (remain > uart->tx_dma_size) ? uart->tx_dma_size : remain;

        /* 复制数据到DMA缓冲区 */
        memcpy(uart->tx_dma_buffer, &data[offset], chunk);

        /* 清空已完成信号量（防止前次传输残留信号导致立即返回） */
        if (uart->tx_done_sem != NULL) {
            while (xSemaphoreTake(uart->tx_done_sem, 0U) == pdTRUE) {
            }
        }

        /* 重新配置DMA传输参数 */
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
        dma_memory_address_config(uart->hw->dma_periph, uart->hw->dma_tx_channel, (uint32_t)uart->tx_dma_buffer);
        dma_transfer_number_config(uart->hw->dma_periph, uart->hw->dma_tx_channel, chunk);

        uart->tx_dma_busy = 1U;
        dma_channel_enable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

        /* 等待本次传输完成 */
        status = tc_uart_wait_tx_done(uart, timeout_ms);
        if (status != TC_UART_STATUS_OK) {
            dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
            uart->tx_dma_busy = 0U;
            return status;
        }

        offset = (uint16_t)(offset + chunk);
        remain = (uint16_t)(remain - chunk);
    }

    return TC_UART_STATUS_OK;
}

void USART0_IRQHandler(void)
{
    tc_uart_irq_usart(TC_UART_PORT0);
}

void USART1_IRQHandler(void)
{
    tc_uart_irq_usart(TC_UART_PORT1);
}

void USART2_IRQHandler(void)
{
    tc_uart_irq_usart(TC_UART_PORT2);
}

void DMA0_Channel1_IRQHandler(void)
{
    tc_uart_irq_dma_tx(TC_UART_PORT2);
}

void DMA0_Channel2_IRQHandler(void)
{
    tc_uart_irq_dma_rx(TC_UART_PORT2);
}

void DMA0_Channel3_IRQHandler(void)
{
    tc_uart_irq_dma_tx(TC_UART_PORT0);
}

void DMA0_Channel4_IRQHandler(void)
{
    tc_uart_irq_dma_rx(TC_UART_PORT0);
}

void DMA0_Channel5_IRQHandler(void)
{
    tc_uart_irq_dma_rx(TC_UART_PORT1);
}

void DMA0_Channel6_IRQHandler(void)
{
    tc_uart_irq_dma_tx(TC_UART_PORT1);
}
