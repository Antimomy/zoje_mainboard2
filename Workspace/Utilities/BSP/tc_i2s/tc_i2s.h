#ifndef TC_I2S_H
#define TC_I2S_H

#include "gd32f30x.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ================================ 硬件资源定义 ================================ */
#define TC_I2S_SPI     SPI1
#define TC_I2S_RCU_SPI RCU_SPI1

#define TC_I2S_RCU_GPIO_WS  RCU_GPIOB
#define TC_I2S_RCU_GPIO_SCK RCU_GPIOB
#define TC_I2S_RCU_GPIO_SD  RCU_GPIOB
#define TC_I2S_RCU_GPIO_MCK RCU_GPIOC
#define TC_I2S_RCU_AF       RCU_AF

#define TC_I2S_WS_PORT GPIOB
#define TC_I2S_WS_PIN  GPIO_PIN_12 /* LRCK */

#define TC_I2S_SCK_PORT GPIOB
#define TC_I2S_SCK_PIN  GPIO_PIN_13 /* SCLK */

#define TC_I2S_SD_PORT GPIOB
#define TC_I2S_SD_PIN  GPIO_PIN_15 /* DSDIN */

#define TC_I2S_MCK_PORT GPIOC
#define TC_I2S_MCK_PIN  GPIO_PIN_6 /* MCLK */

#define TC_I2S_DMA         DMA0
#define TC_I2S_DMA_CHANNEL DMA_CH4
#define TC_I2S_RCU_DMA     RCU_DMA0
#define TC_I2S_DMA_IRQ     DMA0_Channel4_IRQn

#define TC_I2S_AMP_PORT GPIOE
#define TC_I2S_AMP_PIN  GPIO_PIN_7
#define TC_I2S_RCU_AMP  RCU_GPIOE

/* 默认中断优先级配置
 * 优先级5：符合FreeRTOS规则（≥ configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY）
 * 通过三缓冲预读机制避免FATFS互斥锁阻塞，确保音频流畅
 */
#define TC_I2S_DMA_IRQ_PREEMPT_PRIORITY 5U
#define TC_I2S_DMA_IRQ_SUB_PRIORITY     0U

/* ================================ 枚举定义 ================================ */
typedef enum {
    TC_I2S_STATUS_OK = 0,
    TC_I2S_STATUS_INVALID_PARAM,
    TC_I2S_STATUS_BUSY,
    TC_I2S_STATUS_ERROR,
    TC_I2S_STATUS_NOT_INITIALIZED
} tc_i2s_status_t;

typedef enum {
    TC_I2S_EVENT_HALF_COMPLETE = 0, /* 半满中断 */
    TC_I2S_EVENT_FULL_COMPLETE,     /* 满中断 */
    TC_I2S_EVENT_ERROR              /* 错误中断 */
} tc_i2s_event_t;

/* ================================ 回调函数声明 ================================ */
typedef void (*tc_i2s_callback_t)(tc_i2s_event_t event, void *user_data);

/* ================================ 配置结构体 ================================ */
typedef struct {
    uint32_t sample_rate;       /* 采样率，单位Hz */
    uint32_t frame_format;      /* 帧格式，I2S_FRAMEFORMAT_* */
    uint8_t channel_count;      /* 通道数（用于上层校验） */
    uint8_t data_bits;          /* 每通道位宽，当前仅支持16bit */
    uint8_t enable_mclk;        /* 是否输出MCLK */
    tc_i2s_callback_t callback; /* DMA回调 */
    void *user_data;            /* 回调用户数据 */
} tc_i2s_config_t;

/* ================================ 函数声明 ================================ */
tc_i2s_status_t tc_i2s_init(const tc_i2s_config_t *config);
tc_i2s_status_t tc_i2s_deinit(void);

tc_i2s_status_t tc_i2s_start(uint16_t *buffer, uint32_t length);
tc_i2s_status_t tc_i2s_stop(void);

tc_i2s_status_t tc_i2s_register_callback(tc_i2s_callback_t callback, void *user_data);

void tc_i2s_amp_enable(void);
void tc_i2s_amp_disable(void);

void tc_i2s_dma_irq_handler(void);

#ifdef __cplusplus
}
#endif

#endif /* TC_I2S_H */
