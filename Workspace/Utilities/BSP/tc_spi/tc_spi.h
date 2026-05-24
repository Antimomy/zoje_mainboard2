#ifndef __BSP_SPI_H
#define __BSP_SPI_H

#include "gd32f30x.h"
#include <stdint.h>

/* ================================ 功能配置宏 ================================ */
/* DMA功能开关 - 1:启用DMA模式, 0:仅轮询模式 */
#define TC_SPI_DMA_ENABLE 1

/* 超时配置 */
#define TC_SPI_TIMEOUT_MS_COUNT 10

/* 最大传输长度限制 */
#define TC_SPI_MAX_TRANSFER_SIZE 4096

/* ================================ SPI实例枚举 ================================ */
typedef enum {
    TC_SPI_INSTANCE_0 = 0, /* SPI0 */
    TC_SPI_INSTANCE_2 = 1, /* SPI2 */
    TC_SPI_INSTANCE_MAX
} tc_spi_instance_t;

/* ================================ SPI模式枚举 ================================ */
typedef enum {
    TC_SPI_MODE_POLLING = 0, /* 轮询模式 */
    TC_SPI_MODE_DMA = 1      /* DMA模式 */
} tc_spi_mode_t;

/* ================================ SPI状态枚举 ================================ */
typedef enum {
    TC_SPI_STATUS_OK = 0,       /* 操作成功 */
    TC_SPI_STATUS_ERROR,        /* 操作失败 */
    TC_SPI_STATUS_TIMEOUT,      /* 超时 */
    TC_SPI_STATUS_BUSY,         /* 忙状态 */
    TC_SPI_STATUS_INVALID_PARAM /* 无效参数 */
} tc_spi_status_t;

/* ================================ SPI配置结构体 ================================ */
typedef struct {
    uint32_t trans_mode;           /* 传输模式 */
    uint32_t device_mode;          /* 设备模式 */
    uint32_t frame_size;           /* 帧大小 */
    uint32_t clock_polarity_phase; /* 时钟极性和相位 */
    uint32_t nss;                  /* 片选模式 */
    uint32_t prescale;             /* 预分频 */
    uint32_t endian;               /* 字节序 */
} tc_spi_config_t;

/* ================================ SPI0 硬件定义 ================================ */
#define TC_SPI0 SPI0

#define TC_SPI0_RCC_APBPeriph_SPI RCU_SPI0
#define TC_SPI0_RCC_SCK_GPIO      RCU_GPIOA
#define TC_SPI0_RCC_MISO_GPIO     RCU_GPIOA
#define TC_SPI0_RCC_MOSI_GPIO     RCU_GPIOA
#define TC_SPI0_RCC_CS_GPIO       RCU_GPIOC
#define TC_SPI0_RCC_AF            RCU_AF

#define TC_SPI0_SCK_PORT GPIOA
#define TC_SPI0_SCK_PIN  GPIO_PIN_5

#define TC_SPI0_MISO_PORT GPIOA
#define TC_SPI0_MISO_PIN  GPIO_PIN_6

#define TC_SPI0_MOSI_PORT GPIOA
#define TC_SPI0_MOSI_PIN  GPIO_PIN_7

#define TC_SPI0_CS_PORT GPIOC
#define TC_SPI0_CS_PIN  GPIO_PIN_5

#define TC_SPI0_TX_DMA         DMA0
#define TC_SPI0_TX_DMA_CHANNEL DMA_CH2
#define TC_SPI0_RX_DMA         DMA0
#define TC_SPI0_RX_DMA_CHANNEL DMA_CH1

#define TC_SPI0_RCC_DMA RCU_DMA0

/* ================================ SPI2 硬件定义 ================================ */
#define TC_SPI2 SPI2

#define TC_SPI2_RCC_APBPeriph_SPI RCU_SPI2
#define TC_SPI2_RCC_SCK_GPIO      RCU_GPIOB
#define TC_SPI2_RCC_MISO_GPIO     RCU_GPIOB
#define TC_SPI2_RCC_MOSI_GPIO     RCU_GPIOB
#define TC_SPI2_RCC_CS_GPIO       RCU_GPIOB
#define TC_SPI2_RCC_AF            RCU_AF

#define TC_SPI2_SCK_PORT GPIOB
#define TC_SPI2_SCK_PIN  GPIO_PIN_3

#define TC_SPI2_MISO_PORT GPIOB
#define TC_SPI2_MISO_PIN  GPIO_PIN_4

#define TC_SPI2_MOSI_PORT GPIOB
#define TC_SPI2_MOSI_PIN  GPIO_PIN_5

#define TC_SPI2_CS_PORT GPIOB
#define TC_SPI2_CS_PIN  GPIO_PIN_8

#define TC_SPI2_TX_DMA         DMA1
#define TC_SPI2_TX_DMA_CHANNEL DMA_CH1
#define TC_SPI2_RX_DMA         DMA1
#define TC_SPI2_RX_DMA_CHANNEL DMA_CH0

#define TC_SPI2_RCC_DMA RCU_DMA1

/* ================================ 片选控制宏 ================================ */
#define TC_SPI_CS_LOW(instance) \
    ((instance) == TC_SPI_INSTANCE_0 ? gpio_bit_reset(TC_SPI0_CS_PORT, TC_SPI0_CS_PIN) : gpio_bit_reset(TC_SPI2_CS_PORT, TC_SPI2_CS_PIN))

#define TC_SPI_CS_HIGH(instance) \
    ((instance) == TC_SPI_INSTANCE_0 ? gpio_bit_set(TC_SPI0_CS_PORT, TC_SPI0_CS_PIN) : gpio_bit_set(TC_SPI2_CS_PORT, TC_SPI2_CS_PIN))

/* ================================ 函数声明 ================================ */

/* 初始化函数 */
tc_spi_status_t tc_spi_init(tc_spi_instance_t instance, const tc_spi_config_t *config);
tc_spi_status_t tc_spi_deinit(tc_spi_instance_t instance);

/* 基础读写函数 */
tc_spi_status_t tc_spi_write_byte(tc_spi_instance_t instance, uint8_t data);
tc_spi_status_t tc_spi_read_byte(tc_spi_instance_t instance, uint8_t *data);
tc_spi_status_t tc_spi_transfer_byte(tc_spi_instance_t instance, uint8_t data);

/* DMA传输函数 */
#if TC_SPI_DMA_ENABLE
tc_spi_status_t tc_spi_write_buffer_dma(tc_spi_instance_t instance, const uint8_t *buffer, uint16_t length);
tc_spi_status_t tc_spi_read_buffer_dma(tc_spi_instance_t instance, uint8_t *buffer, uint16_t length);
tc_spi_status_t tc_spi_transfer_buffer_dma(tc_spi_instance_t instance, const uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t length);
#endif

#endif
