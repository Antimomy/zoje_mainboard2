#ifndef __TC_UART_H
#define __TC_UART_H

#include "gd32f30x.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TC_UART_WAIT_FOREVER 0xFFFFFFFFUL

#define TC_UART_EVENT_RX_DATA     BIT(0)
#define TC_UART_EVENT_RX_IDLE     BIT(1)
#define TC_UART_EVENT_RX_OVERFLOW BIT(2)
#define TC_UART_EVENT_TX_DONE     BIT(3)
#define TC_UART_EVENT_RX_ERROR    BIT(4)
#define TC_UART_EVENT_TX_ERROR    BIT(5)

typedef enum {
    TC_UART_STATUS_OK = 0,
    TC_UART_STATUS_ERROR,
    TC_UART_STATUS_INVALID_PARAM,
    TC_UART_STATUS_NO_MEMORY,
    TC_UART_STATUS_BUSY,
    TC_UART_STATUS_TIMEOUT
} tc_uart_status_t;

typedef enum {
    TC_UART_PORT0 = 0,
    TC_UART_PORT1,
    TC_UART_PORT2,
    TC_UART_PORT3,
    TC_UART_PORT_MAX
} tc_uart_port_t;

typedef enum {
    TC_UART0_PINMUX_PA9_PA10 = 0,
    TC_UART0_PINMUX_PB6_PB7
} tc_uart0_pinmux_t;

typedef struct tc_uart_handle tc_uart_handle_t;

typedef void (*tc_uart_event_cb_t)(tc_uart_handle_t *uart,
                                   uint32_t event,
                                   uint16_t data_len,
                                   void *user_arg);

typedef struct {
    tc_uart_port_t port;
    uint32_t baudrate;
    uint32_t word_length;
    uint32_t stop_bits;
    uint32_t parity;
    uint8_t tx_dma_enable;
    uint8_t rx_dma_enable;
    tc_uart0_pinmux_t uart0_pinmux;
    uint16_t rx_ring_size;
    uint16_t rx_dma_size;
    uint16_t tx_dma_size;
    uint8_t irq_preempt_prio;
    uint8_t irq_sub_prio;
    tc_uart_event_cb_t event_cb;
    void *event_cb_arg;
} tc_uart_config_t;

void tc_uart_default_config(tc_uart_config_t *cfg, tc_uart_port_t port, uint32_t baudrate);

tc_uart_status_t tc_uart_init(tc_uart_handle_t **out_uart, const tc_uart_config_t *cfg);
void tc_uart_deinit(tc_uart_handle_t *uart);

tc_uart_status_t tc_uart_write(tc_uart_handle_t *uart, const uint8_t *data, uint16_t len, uint32_t timeout_ms);

uint16_t tc_uart_read(tc_uart_handle_t *uart, uint8_t *data, uint16_t max_len);
uint16_t tc_uart_peek(const tc_uart_handle_t *uart, uint8_t *data, uint16_t offset, uint16_t max_len);
uint16_t tc_uart_rx_available(const tc_uart_handle_t *uart);
void     tc_uart_flush_rx(tc_uart_handle_t *uart);
uint32_t tc_uart_rx_overflow_count(const tc_uart_handle_t *uart);

#ifdef __cplusplus
}
#endif

#endif
