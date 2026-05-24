# TC UART BSP 快速上手

本模块为 `GD32F303Cx` 的串口 BSP，支持：

- `USART0 / USART1 / USART2`
- 每路独立选择 `TX DMA`、`RX DMA`
- `RX DMA` 采用 **循环 DMA + 空闲中断(IDLE) + DMA 半传输/全传输中断**
- 缓冲区在 `tc_uart_init()` 时动态分配（`pvPortMalloc`）

---

## 1. 头文件与核心类型

头文件：`tc_uart.h`

关键类型：

- `tc_uart_config_t`: 串口配置
- `tc_uart_handle_t`: 串口句柄（由 `tc_uart_init` 输出）
- `tc_uart_status_t`: API 返回状态
- `tc_uart_event_cb_t`: 事件回调（在中断上下文触发）

---

## 2. 初始化 API

### 2.1 默认配置

```c
void tc_uart_default_config(tc_uart_config_t *cfg, tc_uart_port_t port, uint32_t baudrate);
```

功能：

- 生成一份可用默认配置（8N1、DMA 默认开启、默认中断优先级等）

### 2.2 初始化

```c
tc_uart_status_t tc_uart_init(tc_uart_handle_t **out_uart, const tc_uart_config_t *cfg);
```

功能：

- 初始化 GPIO/USART/DMA/NVIC
- 动态申请 RX ring / RX DMA / TX DMA 缓冲区
- 安装并启用对应中断链路

### 2.3 反初始化

```c
void tc_uart_deinit(tc_uart_handle_t *uart);
```

功能：

- 关闭对应串口与中断
- 释放动态内存

---

## 3. 发送 API

```c
tc_uart_status_t tc_uart_write(tc_uart_handle_t *uart,
                               const uint8_t *data,
                               uint16_t len,
                               uint32_t timeout_ms);
```

功能：

- 发送数据
- 若开启 TX DMA：内部按 DMA 分块发送并等待完成
- 若关闭 TX DMA：轮询发送

参数：

- `timeout_ms`: 超时时间，`TC_UART_WAIT_FOREVER` 表示永久等待

---

## 4. 接收 API

### 4.1 读取接收数据

```c
uint16_t tc_uart_read(tc_uart_handle_t *uart, uint8_t *data, uint16_t max_len);
```

功能：

- 从内部 RX ring 读取最多 `max_len` 字节
- 返回实际读取字节数

### 4.2 查询可读长度

```c
uint16_t tc_uart_rx_available(const tc_uart_handle_t *uart);
```

功能：

- 获取 RX ring 中当前可读字节数

### 4.3 查询溢出计数

```c
uint32_t tc_uart_rx_overflow_count(const tc_uart_handle_t *uart);
```

功能：

- 返回累计 ring 溢出丢包次数

---

## 5. 事件回调（可选）

配置项：`tc_uart_config_t.event_cb`

事件位：

- `TC_UART_EVENT_RX_DATA`
- `TC_UART_EVENT_RX_IDLE`
- `TC_UART_EVENT_RX_OVERFLOW`
- `TC_UART_EVENT_TX_DONE`
- `TC_UART_EVENT_RX_ERROR`
- `TC_UART_EVENT_TX_ERROR`

注意：

- 回调在中断上下文执行，不要在回调里做阻塞操作。

---

## 6. 初始化用例

## 6.1 UART0 (PA9/PA10, 9600, DMA)

```c
tc_uart_handle_t *uart0 = NULL;
tc_uart_config_t cfg;

tc_uart_default_config(&cfg, TC_UART_PORT0, 9600U);
cfg.uart0_pinmux = TC_UART0_PINMUX_PA9_PA10;
cfg.tx_dma_enable = 1U;
cfg.rx_dma_enable = 1U;
cfg.rx_ring_size = 1024U;
cfg.rx_dma_size = 256U;
cfg.tx_dma_size = 256U;

tc_uart_init(&uart0, &cfg);
```

## 6.2 UART1 (PA2/PA3, 115200, DMA)

```c
tc_uart_handle_t *uart1 = NULL;
tc_uart_config_t cfg;

tc_uart_default_config(&cfg, TC_UART_PORT1, 115200U);
cfg.tx_dma_enable = 1U;
cfg.rx_dma_enable = 1U;
tc_uart_init(&uart1, &cfg);
```

## 6.3 UART2 (PB10/PB11, 115200, DMA)

```c
tc_uart_handle_t *uart2 = NULL;
tc_uart_config_t cfg;

tc_uart_default_config(&cfg, TC_UART_PORT2, 115200U);
cfg.tx_dma_enable = 1U;
cfg.rx_dma_enable = 1U;
tc_uart_init(&uart2, &cfg);
```

---

## 7. 发送/接收用例

```c
uint8_t tx_data[] = {0x01, 0x02, 0x03, 0x04};
uint8_t rx_buf[128];
uint16_t rx_len;

/* 发送 */
tc_uart_write(uart1, tx_data, sizeof(tx_data), 100U);

/* 接收 */
rx_len = tc_uart_read(uart1, rx_buf, sizeof(rx_buf));
if (rx_len > 0U) {
    /* 处理收到的数据 */
}
```

---

## 8. DMA 相关说明

- TX DMA：
  - 启用后 `tc_uart_write()` 自动走 DMA
  - 驱动内部处理 DMA 完成同步与超时

- RX DMA：
  - 开启循环 DMA 持续搬运到 DMA 缓冲区
  - 在 `DMA HT/FT` 与 `USART IDLE` 触发时搬运到 RX ring
  - 通过 `tc_uart_read()` 从 RX ring 取走数据

- 性能建议：
  - 高速口适当增大 `rx_ring_size`、`rx_dma_size`
  - 若关注突发包完整性，优先使用 `IDLE + RX DMA` 模式

---

## 9. 常见问题

- `TC_UART_STATUS_NO_MEMORY`：
  - FreeRTOS 堆不足，增大 `configTOTAL_HEAP_SIZE` 或减小 UART 缓冲区

- RX 丢包（`overflow_count` 增长）：
  - 提高上层读取频率
  - 增大 `rx_ring_size`

- 回调中出现阻塞问题：
  - 事件回调在 ISR 执行，改为置标志/发队列给任务处理
