#include "tc_uart.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include <string.h>

#define TC_UART_DEFAULT_RX_RING_SIZE 1024U
#define TC_UART_DEFAULT_RX_DMA_SIZE  256U
#define TC_UART_DEFAULT_TX_DMA_SIZE  256U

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
    {
        UART3,
        RCU_UART3,
        UART3_IRQn,
        DMA1,
        RCU_DMA1,
        DMA_CH2,
        DMA_CH4,
        DMA1_Channel2_IRQn,
        DMA1_Channel3_Channel4_IRQn,
    },
};

static tc_uart_handle_t *s_uart_handles[TC_UART_PORT_MAX] = {0};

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

static TickType_t tc_uart_ms_to_ticks(uint32_t timeout_ms)
{
    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        return portMAX_DELAY;
    }
    return pdMS_TO_TICKS(timeout_ms);
}

static uint8_t tc_uart_scheduler_running(void)
{
    return (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) ? 1U : 0U;
}

static uint8_t tc_uart_get_periph_index(uint32_t periph)
{
    if (periph == USART0) return 0U;
    if (periph == USART1) return 1U;
    if (periph == USART2) return 2U;
    if (periph == UART3)  return 3U;
    return 0xFFU;
}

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

    /*
     * 默认 NVIC 优先级 = 6,0 → 0x60 (>= configMAX_SYSCALL 0x50),
     * FreeRTOS FromISR 安全。
     *
     * PRE4_SUB0 分组 (PRIGROUP=3, main.c 中显式设置) 下:
     * - 抢占优先级 4 位 (0~15), 子优先级 0 位 (总是 0)
     * - NVIC 优先级 = irq_preempt_prio << 4
     * - 6 << 4 = 0x60 >= 0x50 (configMAX_SYSCALL), 满足 FromISR 安全要求
     *
     * 调用方 (bsp_uart.c) 可按需覆写为更高数值 (=更低硬件优先级)。
     */
    cfg->irq_preempt_prio = 6U;
    cfg->irq_sub_prio = 0U;
}

tc_uart_status_t tc_uart_init(tc_uart_handle_t **out_uart, const tc_uart_config_t *cfg)
{
    tc_uart_handle_t *uart;

    if ((out_uart == NULL) || (cfg == NULL) || (cfg->port >= TC_UART_PORT_MAX) || (cfg->baudrate == 0U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

    if (s_uart_handles[cfg->port] != NULL) {
        return TC_UART_STATUS_BUSY;
    }

    if (cfg->rx_ring_size < 2U) {
        return TC_UART_STATUS_INVALID_PARAM;
    }
    if ((cfg->rx_dma_enable != 0U) && (cfg->rx_dma_size < 2U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }
    if ((cfg->tx_dma_enable != 0U) && (cfg->tx_dma_size < 1U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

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

    uart->rx_ring_buffer = (uint8_t *)pvPortMalloc(uart->rx_ring_size);
    if (uart->rx_ring_buffer == NULL) {
        vPortFree(uart);
        return TC_UART_STATUS_NO_MEMORY;
    }

    if (cfg->rx_dma_enable != 0U) {
        uart->rx_dma_buffer = (uint8_t *)pvPortMalloc(uart->rx_dma_size);
        if (uart->rx_dma_buffer == NULL) {
            vPortFree(uart->rx_ring_buffer);
            vPortFree(uart);
            return TC_UART_STATUS_NO_MEMORY;
        }
    }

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

void tc_uart_deinit(tc_uart_handle_t *uart)
{
    if (uart == NULL) {
        return;
    }

    if ((uart->cfg.port < TC_UART_PORT_MAX) && (s_uart_handles[uart->cfg.port] == uart)) {
        s_uart_handles[uart->cfg.port] = NULL;
    }

    tc_uart_nvic_disable(uart);

    usart_interrupt_disable(uart->hw->usart_periph, USART_INT_IDLE);
    usart_interrupt_disable(uart->hw->usart_periph, USART_INT_RBNE);

    if (uart->cfg.rx_dma_enable != 0U) {
        usart_dma_receive_config(uart->hw->usart_periph, USART_RECEIVE_DMA_DISABLE);
        dma_interrupt_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_HTF | DMA_INT_FTF | DMA_INT_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel);
    }

    if (uart->cfg.tx_dma_enable != 0U) {
        usart_dma_transmit_config(uart->hw->usart_periph, USART_TRANSMIT_DMA_DISABLE);
        dma_interrupt_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FTF | DMA_INT_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
    }

    usart_disable(uart->hw->usart_periph);
    usart_deinit(uart->hw->usart_periph);

    rcu_periph_clock_disable(uart->hw->rcu_usart);

    if (uart->tx_done_sem != NULL) {
        vSemaphoreDelete(uart->tx_done_sem);
    }
    if (uart->tx_lock != NULL) {
        vSemaphoreDelete(uart->tx_lock);
    }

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

tc_uart_status_t tc_uart_write(tc_uart_handle_t *uart,
                               const uint8_t *data,
                               uint16_t len,
                               uint32_t timeout_ms)
{
    tc_uart_status_t status;

    if ((uart == NULL) || (data == NULL) || (len == 0U)) {
        return TC_UART_STATUS_INVALID_PARAM;
    }

    status = tc_uart_take_lock(uart, timeout_ms);
    if (status != TC_UART_STATUS_OK) {
        return status;
    }

    if (uart->cfg.tx_dma_enable != 0U) {
        status = tc_uart_write_dma(uart, data, len, timeout_ms);
    } else {
        status = tc_uart_write_polling(uart, data, len, timeout_ms);
    }

    tc_uart_give_lock(uart);

    return status;
}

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
            break;
        }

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

uint16_t tc_uart_rx_available(const tc_uart_handle_t *uart)
{
    uint16_t head;
    uint16_t tail;

    if (uart == NULL) {
        return 0U;
    }

    head = uart->rx_head;
    tail = uart->rx_tail;

    if (head >= tail) {
        return (uint16_t)(head - tail);
    }

    return (uint16_t)(uart->rx_ring_size - tail + head);
}

uint32_t tc_uart_rx_overflow_count(const tc_uart_handle_t *uart)
{
    if (uart == NULL) {
        return 0U;
    }
    return uart->rx_overflow_cnt;
}

uint16_t tc_uart_peek(const tc_uart_handle_t *uart, uint8_t *data, uint16_t offset, uint16_t max_len)
{
    uint16_t copied;
    uint16_t avail;
    uint16_t idx;

    if ((uart == NULL) || (data == NULL) || (max_len == 0U)) {
        return 0U;
    }

    avail = tc_uart_rx_available(uart);
    if (offset >= avail) {
        return 0U;
    }

    copied = 0U;
    while ((copied < max_len) && ((offset + copied) < avail)) {
        idx = (uint16_t)(uart->rx_tail + offset + copied);
        if (idx >= uart->rx_ring_size) {
            idx = (uint16_t)(idx - uart->rx_ring_size);
        }
        data[copied] = uart->rx_ring_buffer[idx];
        copied++;
    }

    return copied;
}

void tc_uart_flush_rx(tc_uart_handle_t *uart)
{
    if (uart != NULL) {
        uart->rx_head = 0U;
        uart->rx_tail = 0U;
    }
}

static void tc_uart_gpio_init(const tc_uart_handle_t *uart)
{
    if (uart->cfg.port == TC_UART_PORT0) {
        rcu_periph_clock_enable(RCU_AF);

        if (uart->cfg.uart0_pinmux == TC_UART0_PINMUX_PB6_PB7) {
            rcu_periph_clock_enable(RCU_GPIOB);
            gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);
            gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
            gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_7);
        } else {
            rcu_periph_clock_enable(RCU_GPIOA);
            gpio_pin_remap_config(GPIO_USART0_REMAP, DISABLE);
            gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
            gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
        }
    } else if (uart->cfg.port == TC_UART_PORT1) {
        rcu_periph_clock_enable(RCU_AF);
        rcu_periph_clock_enable(RCU_GPIOA);
        gpio_pin_remap_config(GPIO_USART1_REMAP, DISABLE);
        gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
        gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
    } else if (uart->cfg.port == TC_UART_PORT3) {
        rcu_periph_clock_enable(RCU_AF);
        rcu_periph_clock_enable(RCU_GPIOC);
        gpio_init(GPIOC, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
        gpio_init(GPIOC, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    } else {
        rcu_periph_clock_enable(RCU_AF);
        rcu_periph_clock_enable(RCU_GPIOB);
        gpio_pin_remap_config(GPIO_USART2_PARTIAL_REMAP, ENABLE);
        gpio_pin_remap_config(GPIO_USART2_FULL_REMAP, DISABLE);
        gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
        gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    }
}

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

    usart_interrupt_enable(uart->hw->usart_periph, USART_INT_IDLE);
    if (uart->cfg.rx_dma_enable == 0U) {
        usart_interrupt_enable(uart->hw->usart_periph, USART_INT_RBNE);
    }

    usart_enable(uart->hw->usart_periph);
}

static void tc_uart_dma_rx_init(tc_uart_handle_t *uart)
{
    dma_parameter_struct dma_cfg;

    rcu_periph_clock_enable(uart->hw->rcu_dma);

    dma_deinit(uart->hw->dma_periph, uart->hw->dma_rx_channel);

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
    dma_circulation_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel);
    dma_memory_to_memory_disable(uart->hw->dma_periph, uart->hw->dma_rx_channel);

    dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF | DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
    dma_interrupt_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_HTF | DMA_INT_FTF | DMA_INT_ERR);

    usart_dma_receive_config(uart->hw->usart_periph, USART_RECEIVE_DMA_ENABLE);
    dma_channel_enable(uart->hw->dma_periph, uart->hw->dma_rx_channel);
}

static void tc_uart_dma_tx_init(tc_uart_handle_t *uart)
{
    dma_parameter_struct dma_cfg;

    rcu_periph_clock_enable(uart->hw->rcu_dma);

    /*
     * DMA1 CH3 与 CH4 共享 NVIC 中断线 (DMA1_Channel3_4_IRQHandler)。
     * 若 CH3 有残留中断标志，共享 ISR 会死循环 → IWDG 复位。
     * 在配置 CH4 前先重置 CH3 以清除任何残留状态。
     */
    if (uart->hw->dma_periph == DMA1) {
        dma_deinit(DMA1, DMA_CH3);
    }

    dma_deinit(uart->hw->dma_periph, uart->hw->dma_tx_channel);

    dma_cfg.periph_addr = (uint32_t)&USART_DATA(uart->hw->usart_periph);
    dma_cfg.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
    dma_cfg.memory_addr = (uint32_t)uart->tx_dma_buffer;
    dma_cfg.memory_width = DMA_MEMORY_WIDTH_8BIT;
    dma_cfg.number = 0U;
    dma_cfg.priority = DMA_PRIORITY_HIGH;
    dma_cfg.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_cfg.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_cfg.direction = DMA_MEMORY_TO_PERIPHERAL;

    dma_init(uart->hw->dma_periph, uart->hw->dma_tx_channel, &dma_cfg);
    dma_circulation_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
    dma_memory_to_memory_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

    dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
    dma_interrupt_enable(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FTF | DMA_INT_ERR);

    usart_dma_transmit_config(uart->hw->usart_periph, USART_TRANSMIT_DMA_ENABLE);
    dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
}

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
        head = uart->rx_head;
        next = (uint16_t)(head + 1U);
        if (next >= uart->rx_ring_size) {
            next = 0U;
        }

        if (next == uart->rx_tail) {
            local_drop++;
            continue;
        }

        uart->rx_ring_buffer[head] = data[i];
        uart->rx_head = next;
        written++;
    }

    if (local_drop > 0U) {
        uart->rx_overflow_cnt += local_drop;
    }

    if (dropped != NULL) {
        *dropped = local_drop;
    }

    return written;
}

static void tc_uart_emit_event(tc_uart_handle_t *uart, uint32_t event, uint16_t data_len)
{
    if ((uart->cfg.event_cb != NULL) && (event != 0U)) {
        uart->cfg.event_cb(uart, event, data_len, uart->cfg.event_cb_arg);
    }
}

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

    pos = (uint16_t)(uart->rx_dma_size - dma_transfer_number_get(uart->hw->dma_periph, uart->hw->dma_rx_channel));
    last = uart->rx_dma_last_pos;

    written = 0U;
    dropped = 0U;

    if (pos != last) {
        if (pos > last) {
            written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[last], (uint16_t)(pos - last), &tmp_drop);
            dropped += tmp_drop;
        } else {
            written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[last], (uint16_t)(uart->rx_dma_size - last), &tmp_drop);
            dropped += tmp_drop;
            if (pos > 0U) {
                written += tc_uart_ring_write(uart, &uart->rx_dma_buffer[0], pos, &tmp_drop);
                dropped += tmp_drop;
            }
        }
        uart->rx_dma_last_pos = pos;
    }

    event = event_base;
    if (written > 0U) {
        event |= TC_UART_EVENT_RX_DATA;
    }
    if (dropped > 0U) {
        event |= TC_UART_EVENT_RX_OVERFLOW;
    }

    tc_uart_emit_event(uart, event, written);
}

static void tc_uart_irq_usart(tc_uart_port_t port)
{
    tc_uart_handle_t *uart;
    uint32_t event;
    uint8_t data_byte;
    uint16_t dropped;

    if (port == (tc_uart_port_t)TC_UART_PORT2) {
        SEGGER_RTT_printf(0, "[DIAG] TC_IRQ_USART_P2\n");
        bsp_iwdg_feed();
    }

    if (port >= TC_UART_PORT_MAX) {
        return;
    }

    uart = s_uart_handles[port];
    if (uart == NULL) {
        return;
    }

    if ((uart->cfg.rx_dma_enable == 0U) && (usart_interrupt_flag_get(uart->hw->usart_periph, USART_INT_FLAG_RBNE) != RESET)) {
        data_byte = (uint8_t)usart_data_receive(uart->hw->usart_periph);
        dropped = 0U;
        tc_uart_ring_write(uart, &data_byte, 1U, &dropped);
        if (dropped > 0U) {
            tc_uart_emit_event(uart, TC_UART_EVENT_RX_OVERFLOW, 0U);
        }
    }

    if (usart_interrupt_flag_get(uart->hw->usart_periph, USART_INT_FLAG_IDLE) != RESET) {
        (void)USART_STAT0(uart->hw->usart_periph);
        (void)usart_data_receive(uart->hw->usart_periph);
        usart_interrupt_flag_clear(uart->hw->usart_periph, USART_INT_FLAG_IDLE);

        if (uart->cfg.rx_dma_enable != 0U) {
            tc_uart_rx_drain_from_dma(uart, TC_UART_EVENT_RX_IDLE);
        } else {
            tc_uart_emit_event(uart, TC_UART_EVENT_RX_IDLE, 0U);
        }
    }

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

static void tc_uart_irq_dma_rx(tc_uart_port_t port)
{
    tc_uart_handle_t *uart;
    uint8_t need_drain;

    if (port == (tc_uart_port_t)TC_UART_PORT2) {
        SEGGER_RTT_printf(0, "[DIAG] TC_DMA_RX_P2\n");
        bsp_iwdg_feed();
    }

    if (port >= TC_UART_PORT_MAX) {
        return;
    }

    uart = s_uart_handles[port];
    if ((uart == NULL) || (uart->cfg.rx_dma_enable == 0U)) {
        return;
    }

    need_drain = 0U;

    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_HTF);
        need_drain = 1U;
    }

    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_FTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_FTF);
        need_drain = 1U;
    }

    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_ERR) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_rx_channel, DMA_INT_FLAG_ERR);
        tc_uart_emit_event(uart, TC_UART_EVENT_RX_ERROR, 0U);
    }

    if (need_drain != 0U) {
        tc_uart_rx_drain_from_dma(uart, 0U);
    }
}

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

    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_ERR) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_ERR);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
        uart->tx_dma_busy = 0U;
        if (uart->tx_done_sem != NULL) {
            xSemaphoreGiveFromISR(uart->tx_done_sem, &high_task_woken);
        }
        tc_uart_emit_event(uart, TC_UART_EVENT_TX_ERROR, 0U);
    }

    if (dma_interrupt_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF) != RESET) {
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF);
        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

        /* 等待 USART 移位寄存器清空。
         * 正常耗时约 1 字节时间 (87us @115200)。
         * 使用计数超时防止极端情况下 TC 不置位导致 ISR 永久阻塞。
         * ISR 死锁会阻止 SysTick(prio 15) 抢占，导致 FreeRTOS 调度停摆、看门狗复位。 */
        {
            uint32_t tc_guard = 200000U; /* ~1.6ms @120MHz, 足够 10+ 字节 */
            while ((usart_flag_get(uart->hw->usart_periph, USART_FLAG_TC) == RESET)
                   && (tc_guard > 0U)) {
                tc_guard--;
            }
            if (tc_guard > 0U) {
                usart_flag_clear(uart->hw->usart_periph, USART_FLAG_TC);
            }
            /* 超时后跳过 TC 清除，硬件方向控制自动处理 DE/RE 时序 */
        }

        uart->tx_dma_busy = 0U;

        if (uart->tx_done_sem != NULL) {
            xSemaphoreGiveFromISR(uart->tx_done_sem, &high_task_woken);
        }

        tc_uart_emit_event(uart, TC_UART_EVENT_TX_DONE, 0U);
    }

    portYIELD_FROM_ISR(high_task_woken);
}

static tc_uart_status_t tc_uart_take_lock(tc_uart_handle_t *uart, uint32_t timeout_ms)
{
    TickType_t ticks;

    if (uart->tx_lock == NULL) {
        return TC_UART_STATUS_OK;
    }

    /* 避免 WAIT_FOREVER 导致永久阻塞不喂狗, 使用 500ms 有限超时 */
    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        timeout_ms = 500U;
    }

    if (tc_uart_scheduler_running() != 0U) {
        ticks = tc_uart_ms_to_ticks(timeout_ms);
        if (xSemaphoreTake(uart->tx_lock, ticks) != pdTRUE) {
            SEGGER_RTT_printf(0, "[TC-UART] take_lock TIMEOUT: periph=USART%d, waited=%dms\n",
                              (int)uart->cfg.port, (int)timeout_ms);
            return TC_UART_STATUS_TIMEOUT;
        }
    } else {
        if (xSemaphoreTake(uart->tx_lock, 0U) != pdTRUE) {
            SEGGER_RTT_printf(0, "[TC-UART] take_lock BUSY: periph=USART%d\n",
                              (int)uart->cfg.port);
            return TC_UART_STATUS_BUSY;
        }
    }

    return TC_UART_STATUS_OK;
}

static void tc_uart_give_lock(tc_uart_handle_t *uart)
{
    if (uart->tx_lock != NULL) {
        (void)xSemaphoreGive(uart->tx_lock);
    }
}

static tc_uart_status_t tc_uart_wait_flag(uint32_t periph, usart_flag_enum flag, uint32_t timeout_ms)
{
    TickType_t start_tick;
    TickType_t timeout_tick;
    uint32_t guard;
    uint8_t periph_index;

    periph_index = tc_uart_get_periph_index(periph);

    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        uint32_t guard_count = 5000000U;  /* 软件超时保护: ~40ms @120MHz */
        SEGGER_RTT_printf(0, "[TC-UART] wait_flag FOREVER: periph=USART%d, flag=%d\n",
                          (int)periph_index, (int)flag);
        while (usart_flag_get(periph, flag) == RESET) {
            if (--guard_count == 0U) {
                SEGGER_RTT_printf(0, "[TC-UART] wait_flag FOREVER TIMEOUT: periph=USART%d, count=%lu\n",
                                  (int)periph_index, (unsigned long)guard_count);
                return TC_UART_STATUS_TIMEOUT;
            }
            if ((guard_count % 100000U) == 0U) {
                bsp_iwdg_feed();    /* 约每8ms @120MHz喂一次狗 */
            }
        }
        return TC_UART_STATUS_OK;
    }

    if (tc_uart_scheduler_running() != 0U) {
        uint32_t feed_count = 0U;

        timeout_tick = tc_uart_ms_to_ticks(timeout_ms);
        start_tick = xTaskGetTickCount();

        while (usart_flag_get(periph, flag) == RESET) {
            if ((timeout_tick == 0U) || ((xTaskGetTickCount() - start_tick) >= timeout_tick)) {
                SEGGER_RTT_printf(0, "[TC-UART] wait_flag TIMEOUT: periph=USART%d, flag=%d, waited=%dms\n",
                                  (int)periph_index, (int)flag, (int)timeout_ms);
                return TC_UART_STATUS_TIMEOUT;
            }
            feed_count++;
            /* 每 ~800us 喂一次狗，不 yield（保持USART时序） */
            if ((feed_count % 100000U) == 0U) {
                bsp_iwdg_feed();
            }
        }
        return TC_UART_STATUS_OK;
    }

    if (timeout_ms == 0U) {
        return (usart_flag_get(periph, flag) == RESET) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
    }

    guard = timeout_ms * 16000U;
    while ((usart_flag_get(periph, flag) == RESET) && (guard > 0U)) {
        guard--;
    }

    if (usart_flag_get(periph, flag) == RESET) {
        SEGGER_RTT_printf(0, "[TC-UART] wait_flag TIMEOUT: periph=USART%d, flag=%d, waited=%dms\n",
                          (int)periph_index, (int)flag, (int)timeout_ms);
        return TC_UART_STATUS_TIMEOUT;
    }
    return TC_UART_STATUS_OK;
}

static tc_uart_status_t tc_uart_write_polling(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    uint16_t i;
    tc_uart_status_t status;

    /* SEGGER_RTT_printf(0, "[TC-UART] write_polling START: periph=USART%d, len=%d\n",
                      (int)uart->cfg.port, (int)len); */

    for (i = 0U; i < len; i++) {
        status = tc_uart_wait_flag(uart->hw->usart_periph, USART_FLAG_TBE, timeout_ms);
        if (status != TC_UART_STATUS_OK) {
            SEGGER_RTT_printf(0, "[TC-UART] wait TBE TIMEOUT: periph=USART%d, byte=%d/%d\n",
                              (int)uart->cfg.port, (int)(i + 1U), (int)len);
            return status;
        }
        usart_data_transmit(uart->hw->usart_periph, data[i]);
    }

    status = tc_uart_wait_flag(uart->hw->usart_periph, USART_FLAG_TC, timeout_ms);
    if (status != TC_UART_STATUS_OK) {
        SEGGER_RTT_printf(0, "[TC-UART] wait TC TIMEOUT: periph=USART%d, after %d bytes\n",
                          (int)uart->cfg.port, (int)len);
        return status;
    }

    /* SEGGER_RTT_printf(0, "[TC-UART] write_polling DONE: periph=USART%d\n",
                      (int)uart->cfg.port); */
    return TC_UART_STATUS_OK;
}

static tc_uart_status_t tc_uart_wait_tx_done(tc_uart_handle_t *uart, uint32_t timeout_ms)
{
    TickType_t ticks;
    uint32_t guard;

    if (timeout_ms == TC_UART_WAIT_FOREVER) {
        /*
         * DMA1 CH4 (UART3 TX) ISR 不触发, 统一用轮询 FTF 兜底。
         * 调度器运行中用 vTaskDelay 让出 CPU, 未运行时用软件延时。
         *
         * 注意: "poll=N" 中的 N 是 while 循环迭代次数, N=1 表示 DMA ISR
         * 在第一次 vTaskDelay 期间正常触发, 非异常。 "guard=1999" 表示
         * 还有 1999 次轮询余量, 非超时错误。
         */
        {
            uint8_t  sched = tc_uart_scheduler_running();
            uint32_t poll_guard = 2000U; /* 2000 × 2ms = 4s 安全网 */
            uint32_t poll_cnt = 0U;
            /* LOG_INFO("[TC-UART-DMA] TX_POLL start: periph=%d", (int)uart->cfg.port); */
            while (uart->tx_dma_busy != 0U) {
                poll_cnt++;
                if ((poll_cnt % 500U) == 0U) {
                    LOG_INFO("[TC-UART-DMA] TX_POLL poll=%lu periph=%d busy=%d",
                             (unsigned long)poll_cnt, (int)uart->cfg.port, (int)uart->tx_dma_busy);
                }
                if (dma_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel,
                                 DMA_FLAG_FTF) != RESET) {
                    dma_interrupt_flag_clear(uart->hw->dma_periph,
                                             uart->hw->dma_tx_channel,
                                             DMA_INT_FLAG_FTF);
                    dma_channel_disable(uart->hw->dma_periph,
                                        uart->hw->dma_tx_channel);
                    {
                        uint32_t tc_guard = 200000U;
                        while ((usart_flag_get(uart->hw->usart_periph,
                                               USART_FLAG_TC) == RESET)
                               && (tc_guard > 0U)) {
                            tc_guard--;
                        }
                        if (tc_guard > 0U) {
                            usart_flag_clear(uart->hw->usart_periph,
                                             USART_FLAG_TC);
                        }
                    }
                    uart->tx_dma_busy = 0U;
                    if (uart->tx_done_sem != NULL) {
                        (void)xSemaphoreGive(uart->tx_done_sem);
                    }
                    break;
                }
                if (dma_flag_get(uart->hw->dma_periph, uart->hw->dma_tx_channel,
                                 DMA_FLAG_ERR) != RESET) {
                    dma_interrupt_flag_clear(uart->hw->dma_periph,
                                             uart->hw->dma_tx_channel,
                                             DMA_INT_FLAG_ERR);
                    dma_channel_disable(uart->hw->dma_periph,
                                        uart->hw->dma_tx_channel);
                    uart->tx_dma_busy = 0U;
                    if (uart->tx_done_sem != NULL) {
                        (void)xSemaphoreGive(uart->tx_done_sem);
                    }
                    break;
                }
                if (--poll_guard == 0U) {
                    dma_channel_disable(uart->hw->dma_periph,
                                        uart->hw->dma_tx_channel);
                    uart->tx_dma_busy = 0U;
                    break;
                }
                if (sched != 0U) {
                    vTaskDelay(pdMS_TO_TICKS(2U));
                } else {
                    volatile uint32_t _d;
                    for (_d = 0U; _d < 40000U; _d++) { __NOP(); }
                }
                bsp_iwdg_feed();  /* 轮询等DMA完成期间喂狗，防止IWDG复位 */
            }
            /* LOG_INFO("[TC-UART-DMA] TX_POLL done"); */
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

    guard = timeout_ms * 16000U;
    while ((uart->tx_dma_busy != 0U) && (guard > 0U)) {
        guard--;
        /* 每 50000 次迭代喂一次狗，防止 IWDG 复位 */
        if ((guard % 50000U) == 0U) {
            bsp_iwdg_feed();
        }
    }

    return (uart->tx_dma_busy != 0U) ? TC_UART_STATUS_TIMEOUT : TC_UART_STATUS_OK;
}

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
        chunk = (remain > uart->tx_dma_size) ? uart->tx_dma_size : remain;

        memcpy(uart->tx_dma_buffer, &data[offset], chunk);

        if (uart->tx_done_sem != NULL) {
            while (xSemaphoreTake(uart->tx_done_sem, 0U) == pdTRUE) {
            }
        }

        dma_channel_disable(uart->hw->dma_periph, uart->hw->dma_tx_channel);
        dma_interrupt_flag_clear(uart->hw->dma_periph, uart->hw->dma_tx_channel, DMA_INT_FLAG_FTF | DMA_INT_FLAG_ERR);
        dma_memory_address_config(uart->hw->dma_periph, uart->hw->dma_tx_channel, (uint32_t)uart->tx_dma_buffer);
        dma_transfer_number_config(uart->hw->dma_periph, uart->hw->dma_tx_channel, chunk);

        uart->tx_dma_busy = 1U;

        dma_channel_enable(uart->hw->dma_periph, uart->hw->dma_tx_channel);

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
    SEGGER_RTT_printf(0, "[DIAG] TC_USART2_IRQ\n");
    bsp_iwdg_feed();
    tc_uart_irq_usart(TC_UART_PORT2);
}

void DMA0_Channel1_IRQHandler(void)
{
    tc_uart_irq_dma_tx(TC_UART_PORT2);
}

void DMA0_Channel2_IRQHandler(void)
{
    SEGGER_RTT_printf(0, "[DIAG] TC_DMA_CH2_RX\n");
    bsp_iwdg_feed();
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

void UART3_IRQHandler(void)
{
    tc_uart_irq_usart(TC_UART_PORT3);
}

void DMA1_Channel2_IRQHandler(void)
{
    tc_uart_irq_dma_rx(TC_UART_PORT3);
}

void DMA1_Channel3_4_IRQHandler(void)
{
    tc_uart_irq_dma_tx(TC_UART_PORT3);
}
