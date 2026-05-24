#include "tc_i2s.h"

#include "bsp.h"

#include "FreeRTOS.h"
#include "task.h"

#include <string.h>

/* ================================ 私有结构体 ================================ */
typedef struct {
    uint8_t initialized;    /* 是否初始化 */
    uint8_t running;        /* 是否运行 */
    tc_i2s_config_t config; /* I2S配置 */
    uint16_t *dma_buffer;   /* DMA缓存指针 */
    uint32_t dma_length;    /* DMA长度 */
} tc_i2s_context_t;

/* ================================ 静态变量 ================================ */
static tc_i2s_context_t s_i2s_ctx = {0};

/* ================================ 私有函数声明 ================================ */
static tc_i2s_status_t tc_i2s_validate_config(const tc_i2s_config_t *config);
static void tc_i2s_gpio_init(void);
static void tc_i2s_amp_init(void);
static void tc_i2s_dma_config(uint16_t *buffer, uint32_t length);
static void tc_i2s_dma_disable(void);

/* ================================ 私有函数实现 ================================ */

/*************************************************************************
*	@brief 		校验I2S配置
*	@param 		config 配置指针
*	@retval		TC_I2S_STATUS_OK 或错误码
*	@note  		仅支持16bit数据位宽
**************************************************************************
*/
static tc_i2s_status_t tc_i2s_validate_config(const tc_i2s_config_t *config)
{
    if (config == NULL) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    if (config->sample_rate == 0U) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    if (config->data_bits != 16U) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    if (config->frame_format != I2S_FRAMEFORMAT_DT16B_CH16B && config->frame_format != I2S_FRAMEFORMAT_DT16B_CH32B) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    if (config->channel_count == 0U || config->channel_count > 2U) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		初始化I2S相关GPIO
*	@param 		None
*	@retval		None
**************************************************************************
*/
static void tc_i2s_gpio_init(void)
{
    rcu_periph_clock_enable(TC_I2S_RCU_GPIO_WS);
    rcu_periph_clock_enable(TC_I2S_RCU_GPIO_SCK);
    rcu_periph_clock_enable(TC_I2S_RCU_GPIO_SD);
    rcu_periph_clock_enable(TC_I2S_RCU_GPIO_MCK);
    rcu_periph_clock_enable(TC_I2S_RCU_AF);

    gpio_init(TC_I2S_WS_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_I2S_WS_PIN);
    gpio_init(TC_I2S_SCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_I2S_SCK_PIN);
    gpio_init(TC_I2S_SD_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_I2S_SD_PIN);
    gpio_init(TC_I2S_MCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_I2S_MCK_PIN);
}

/*************************************************************************
*	@brief 		初始化扬声器使能引脚
*	@param 		None
*	@retval		None
**************************************************************************
*/
static void tc_i2s_amp_init(void)
{
    rcu_periph_clock_enable(TC_I2S_RCU_AMP);
    gpio_init(TC_I2S_AMP_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TC_I2S_AMP_PIN);
    gpio_bit_set(TC_I2S_AMP_PORT, TC_I2S_AMP_PIN); /* 默认关闭功放(高电平关闭，低电平开启) */
}

/*************************************************************************
*	@brief 		配置DMA传输
*	@param 		buffer DMA缓存指针
*	@param 		length 传输长度(16bit半字数量)
*	@retval		None
**************************************************************************
*/
static void tc_i2s_dma_config(uint16_t *buffer, uint32_t length)
{
    dma_parameter_struct dma_init_struct;

    rcu_periph_clock_enable(TC_I2S_RCU_DMA);

    dma_channel_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL);
    dma_deinit(TC_I2S_DMA, TC_I2S_DMA_CHANNEL);

    dma_init_struct.periph_addr = (uint32_t)&SPI_DATA(TC_I2S_SPI); /* 外设地址 */
    dma_init_struct.memory_addr = (uint32_t)buffer;                /* 内存地址 */
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;          /* 内存到外设 */
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_16BIT;         /* 内存数据宽度 */
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;     /* 外设数据宽度 */
    dma_init_struct.number = length;                               /* 数据个数 */
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;      /* 外设地址不增加 */
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;       /* 内存地址增加 */
    dma_init_struct.priority = DMA_PRIORITY_HIGH;                  /* 优先级高 */

    dma_init(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, &dma_init_struct);   /* 初始化DMA */
    dma_circulation_enable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL);       /* 使能循环模式 */
    dma_memory_to_memory_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL); /* 禁用内存到内存模式 */

    dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_HTF); /* 清除半满中断标志 */
    dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_FTF); /* 清除满中断标志 */
    dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_ERR); /* 清除错误中断标志 */

    dma_interrupt_enable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_HTF); /* 使能半满中断 */
    dma_interrupt_enable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FTF); /* 使能满中断 */
    dma_interrupt_enable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_ERR); /* 使能错误中断 */

    nvic_irq_enable(TC_I2S_DMA_IRQ, TC_I2S_DMA_IRQ_PREEMPT_PRIORITY, TC_I2S_DMA_IRQ_SUB_PRIORITY); /* 使能DMA中断 */

    dma_channel_enable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL); /* 使能DMA通道 */
    spi_dma_enable(TC_I2S_SPI, SPI_DMA_TRANSMIT);       /* 使能SPI DMA发送 */
    i2s_enable(TC_I2S_SPI);                             /* 使能I2S */
}

/*************************************************************************
*	@brief 		关闭DMA传输
*	@param 		None
*	@retval		None
**************************************************************************
*/
static void tc_i2s_dma_disable(void)
{
    dma_channel_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL);
    dma_interrupt_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_HTF);
    dma_interrupt_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FTF);
    dma_interrupt_disable(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_ERR);
    spi_dma_disable(TC_I2S_SPI, SPI_DMA_TRANSMIT);
    i2s_disable(TC_I2S_SPI);
}

/* ================================ 公共函数实现 ================================ */

/*************************************************************************
*	@brief 		I2S初始化
*	@param 		config I2S配置
*	@retval		TC_I2S_STATUS_OK 成功
**************************************************************************
*/
tc_i2s_status_t tc_i2s_init(const tc_i2s_config_t *config)
{
    tc_i2s_status_t status;

    if (s_i2s_ctx.initialized) {
        return TC_I2S_STATUS_BUSY;
    }

    status = tc_i2s_validate_config(config);
    if (status != TC_I2S_STATUS_OK) {
        return status;
    }

    tc_i2s_gpio_init();
    tc_i2s_amp_init();

    rcu_periph_clock_enable(TC_I2S_RCU_SPI);

    spi_i2s_deinit(TC_I2S_SPI);
    i2s_init(TC_I2S_SPI, I2S_MODE_MASTERTX, I2S_STD_PHILLIPS, I2S_CKPL_LOW);
    i2s_psc_config(TC_I2S_SPI, config->sample_rate, config->frame_format, (config->enable_mclk != 0U) ? I2S_MCKOUT_ENABLE : I2S_MCKOUT_DISABLE);

    memset(&s_i2s_ctx, 0, sizeof(s_i2s_ctx));
    s_i2s_ctx.initialized = 1U;
    s_i2s_ctx.config = *config;

    tc_i2s_amp_disable();

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		I2S反初始化
*	@param 		None
*	@retval		TC_I2S_STATUS_OK
**************************************************************************
*/
tc_i2s_status_t tc_i2s_deinit(void)
{
    if (!s_i2s_ctx.initialized) {
        return TC_I2S_STATUS_NOT_INITIALIZED;
    }

    tc_i2s_stop();

    spi_i2s_deinit(TC_I2S_SPI);
    tc_i2s_amp_disable();

    memset(&s_i2s_ctx, 0, sizeof(s_i2s_ctx));

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		启动I2S DMA传输
*	@param 		buffer DMA缓存地址
*	@param 		length 半字数量
*	@retval		状态码
**************************************************************************
*/
tc_i2s_status_t tc_i2s_start(uint16_t *buffer, uint32_t length)
{
    if (!s_i2s_ctx.initialized) {
        return TC_I2S_STATUS_NOT_INITIALIZED;
    }

    if (buffer == NULL || length < 2U || (length % 2U) != 0U) {
        return TC_I2S_STATUS_INVALID_PARAM;
    }

    if (s_i2s_ctx.running) {
        return TC_I2S_STATUS_BUSY;
    }

    taskENTER_CRITICAL();              /* 进入临界区 */
    s_i2s_ctx.dma_buffer = buffer;     /* 设置DMA缓存指针 */
    s_i2s_ctx.dma_length = length;     /* 设置DMA长度 */
    tc_i2s_dma_config(buffer, length); /* 配置DMA */
    s_i2s_ctx.running = 1U;            /* 设置运行状态 */
    taskEXIT_CRITICAL();               /* 退出临界区 */

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		停止I2S DMA传输
*	@param 		None
*	@retval		状态码
**************************************************************************
*/
tc_i2s_status_t tc_i2s_stop(void)
{
    if (!s_i2s_ctx.initialized) {
        return TC_I2S_STATUS_NOT_INITIALIZED;
    }

    if (!s_i2s_ctx.running) {
        return TC_I2S_STATUS_OK;
    }

    taskENTER_CRITICAL();             /* 进入临界区 */
    tc_i2s_dma_disable();             /* 关闭DMA传输 */
    nvic_irq_disable(TC_I2S_DMA_IRQ); /* 禁用DMA中断 */
    s_i2s_ctx.running = 0U;           /* 设置运行状态 */
    s_i2s_ctx.dma_buffer = NULL;      /* 设置DMA缓存指针 */
    s_i2s_ctx.dma_length = 0U;        /* 设置DMA长度 */
    taskEXIT_CRITICAL();              /* 退出临界区 */

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		更新回调函数
*	@param 		callback 回调指针
*	@param 		user_data 用户数据
*	@retval		状态码
**************************************************************************
*/
tc_i2s_status_t tc_i2s_register_callback(tc_i2s_callback_t callback, void *user_data)
{
    if (!s_i2s_ctx.initialized) {
        return TC_I2S_STATUS_NOT_INITIALIZED;
    }

    s_i2s_ctx.config.callback = callback;
    s_i2s_ctx.config.user_data = user_data;

    return TC_I2S_STATUS_OK;
}

/*************************************************************************
*	@brief 		开启功放
*	@param 		None
*	@retval		None
**************************************************************************
*/
void tc_i2s_amp_enable(void)
{
    /* 低电平开启功放 */
    gpio_bit_reset(TC_I2S_AMP_PORT, TC_I2S_AMP_PIN);
}

/*************************************************************************
*	@brief 		关闭功放
*	@param 		None
*	@retval		None
**************************************************************************
*/
void tc_i2s_amp_disable(void)
{
    /* 高电平关闭功放 */
    gpio_bit_set(TC_I2S_AMP_PORT, TC_I2S_AMP_PIN);
}

/*************************************************************************
*	@brief 		DMA中断服务函数
*	@param 		None
*	@retval		None
**************************************************************************
*/
void tc_i2s_dma_irq_handler(void)
{
    /* 检查运行状态，避免在停止过程中继续触发回调 */
    if (!s_i2s_ctx.running) {
        /* 清除可能的残留标志，避免中断持续触发 */
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_HTF);
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_FTF);
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_ERR);
        return;
    }

    /* 半满中断标志被触发 */
    if (dma_interrupt_flag_get(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_HTF)) {
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_HTF);
        if (s_i2s_ctx.config.callback != NULL && s_i2s_ctx.running) {
            s_i2s_ctx.config.callback(TC_I2S_EVENT_HALF_COMPLETE, s_i2s_ctx.config.user_data);
        }
    }

    /* 满中断标志被触发 */
    if (dma_interrupt_flag_get(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_FTF)) {
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_FTF);
        if (s_i2s_ctx.config.callback != NULL && s_i2s_ctx.running) {
            s_i2s_ctx.config.callback(TC_I2S_EVENT_FULL_COMPLETE, s_i2s_ctx.config.user_data);
        }
    }

    /* 错误中断标志被触发 */
    if (dma_interrupt_flag_get(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_ERR)) {
        dma_interrupt_flag_clear(TC_I2S_DMA, TC_I2S_DMA_CHANNEL, DMA_INT_FLAG_ERR);
        if (s_i2s_ctx.config.callback != NULL && s_i2s_ctx.running) {
            s_i2s_ctx.config.callback(TC_I2S_EVENT_ERROR, s_i2s_ctx.config.user_data);
        }
    }
}
