#include "tc_spi.h"

#include "FreeRTOS.h"
#include "task.h"

/* ================================ 私有宏定义 ================================ */
#define TC_SPI_INSTANCE_VALID(instance) ((instance) < TC_SPI_INSTANCE_MAX)

/* ================================ 私有函数声明 ================================ */
static uint32_t tc_spi_get_periph(tc_spi_instance_t instance);
static rcu_periph_enum tc_spi_get_rcc_periph(tc_spi_instance_t instance);
static void tc_spi_gpio_init(tc_spi_instance_t instance);
static void tc_spi_periph_init(tc_spi_instance_t instance, const tc_spi_config_t *config);
static tc_spi_status_t tc_spi_wait_flag(tc_spi_instance_t instance, uint32_t flag, uint32_t timeout);
#if TC_SPI_DMA_ENABLE
static uint32_t tc_spi_get_dma_periph(tc_spi_instance_t instance);
static dma_channel_enum tc_spi_get_tx_dma_channel(tc_spi_instance_t instance);
static dma_channel_enum tc_spi_get_rx_dma_channel(tc_spi_instance_t instance);
static rcu_periph_enum tc_spi_get_rcc_dma(tc_spi_instance_t instance);
static void tc_spi_dma_init(tc_spi_instance_t instance);
static tc_spi_status_t tc_spi_dma_wait_flag(tc_spi_instance_t instance, dma_channel_enum dma_channel, uint32_t flag, uint32_t timeout);

#endif

#if TC_SPI_DMA_ENABLE
static void tc_spi_dma_config_tx(tc_spi_instance_t instance, const uint8_t *buffer, uint16_t length);
static void tc_spi_dma_config_rx(tc_spi_instance_t instance, uint8_t *buffer, uint16_t length);
static void tc_spi_dma_start_tx(tc_spi_instance_t instance);
static void tc_spi_dma_start_rx(tc_spi_instance_t instance);
static void tc_spi_dma_stop_tx(tc_spi_instance_t instance);
static void tc_spi_dma_stop_rx(tc_spi_instance_t instance);
#endif

/* ================================ 私有函数实现 ================================ */

/*************************************************************************
*	@brief 		SPI延时函数
*	@param 		None
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
void tc_spi_delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/*************************************************************************
 *	@brief 		获取SPI外设地址
 *	@param 		instance SPI实例
 *	@retval		SPI外设地址
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static uint32_t tc_spi_get_periph(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0 : TC_SPI2;
}

#if TC_SPI_DMA_ENABLE
/*************************************************************************
 *	@brief 		获取DMA外设地址
 *	@param 		instance SPI实例
 *	@retval		DMA外设地址
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static uint32_t tc_spi_get_dma_periph(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0_TX_DMA : TC_SPI2_TX_DMA;
}

/*************************************************************************
*	@brief 		获取DMA TX通道
*	@param 		instance SPI实例
*	@retval		DMA通道
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/24
**************************************************************************
*/
static dma_channel_enum tc_spi_get_tx_dma_channel(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0_TX_DMA_CHANNEL : TC_SPI2_TX_DMA_CHANNEL;
}

/*************************************************************************
*	@brief 		获取DMA RX通道
*	@param 		instance SPI实例
*	@retval		DMA通道
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/24
**************************************************************************
*/
static dma_channel_enum tc_spi_get_rx_dma_channel(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0_RX_DMA_CHANNEL : TC_SPI2_RX_DMA_CHANNEL;
}

#endif

/*************************************************************************
*	@brief 		获取SPI时钟使能宏
*	@param 		instance SPI实例
*	@retval		时钟使能宏
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static rcu_periph_enum tc_spi_get_rcc_periph(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0_RCC_APBPeriph_SPI : TC_SPI2_RCC_APBPeriph_SPI;
}

#if TC_SPI_DMA_ENABLE
/*************************************************************************
 *	@brief 		获取DMA时钟使能宏
 *	@param 		instance SPI实例
 *	@retval		DMA时钟使能宏
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static rcu_periph_enum tc_spi_get_rcc_dma(tc_spi_instance_t instance)
{
    return (instance == TC_SPI_INSTANCE_0) ? TC_SPI0_RCC_DMA : TC_SPI2_RCC_DMA;
}
#endif

/*************************************************************************
*	@brief 		初始化SPI GPIO
*	@param 		instance SPI实例
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_gpio_init(tc_spi_instance_t instance)
{
    if (instance == TC_SPI_INSTANCE_0) {
        /* 使能时钟 */
        rcu_periph_clock_enable(TC_SPI0_RCC_SCK_GPIO);
        rcu_periph_clock_enable(TC_SPI0_RCC_MISO_GPIO);
        rcu_periph_clock_enable(TC_SPI0_RCC_MOSI_GPIO);
        rcu_periph_clock_enable(TC_SPI0_RCC_CS_GPIO);
        rcu_periph_clock_enable(TC_SPI0_RCC_AF);

        /* 禁用SPI0重映射,默认为PA5,PA6,PA7为SPI0引脚 */
        gpio_pin_remap_config(GPIO_SPI0_REMAP, DISABLE);

        /* 初始化GPIO */
        gpio_init(TC_SPI0_SCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_SPI0_SCK_PIN);
        gpio_init(TC_SPI0_MOSI_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_SPI0_MOSI_PIN);
        gpio_init(TC_SPI0_MISO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, TC_SPI0_MISO_PIN);
        gpio_init(TC_SPI0_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TC_SPI0_CS_PIN);
    } else {
        // /* 使能AFIO时钟，用于配置SWD引脚重映射 */
        rcu_periph_clock_enable(RCU_AF);

        // /* 禁用SWD功能，释放PB3(SWDIO)/PB4(NJTRST)/PA13(SWCLK)/PA14(JTMS)/PA15(JTDI)引脚
        //  * 注意：禁用SWD后，需要通过Jlink重新识别芯片才能恢复调试功能
        //  * 但这样可以确保SPI2的PB3/PB4/PB5引脚正常工作 */
        gpio_pin_remap_config(GPIO_SWJ_SWDPENABLE_REMAP, ENABLE);

        /* 使能时钟 */
        rcu_periph_clock_enable(TC_SPI2_RCC_SCK_GPIO);
        rcu_periph_clock_enable(TC_SPI2_RCC_MISO_GPIO);
        rcu_periph_clock_enable(TC_SPI2_RCC_MOSI_GPIO);
        rcu_periph_clock_enable(TC_SPI2_RCC_CS_GPIO);
        rcu_periph_clock_enable(TC_SPI2_RCC_AF);

        /* 禁用SPI2重映射,默认为PB3,PB4,PB5为SPI2引脚 */
        gpio_pin_remap_config(GPIO_SPI2_REMAP, DISABLE);

        /* 初始化GPIO */
        gpio_init(TC_SPI2_SCK_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_SPI2_SCK_PIN);
        gpio_init(TC_SPI2_MOSI_PORT, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, TC_SPI2_MOSI_PIN);
        gpio_init(TC_SPI2_MISO_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, TC_SPI2_MISO_PIN);
        gpio_init(TC_SPI2_CS_PORT, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, TC_SPI2_CS_PIN);
    }
}

#if TC_SPI_DMA_ENABLE

/*************************************************************************
 *	@brief 		初始化SPI DMA
 *	@param 		instance SPI实例
 *	@retval		None
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static void tc_spi_dma_init(tc_spi_instance_t instance)
{
    dma_parameter_struct dma_init_struct;
    uint32_t spi_periph = tc_spi_get_periph(instance);

    if (instance == TC_SPI_INSTANCE_0) {
        /* 使能DMA时钟 */
        rcu_periph_clock_enable(tc_spi_get_rcc_dma(instance));

        /* 初始化TX DMA */
        dma_deinit(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL);
        dma_init_struct.periph_addr = (uint32_t)(&SPI_DATA(spi_periph));      /* 外设地址 */
        dma_init_struct.memory_addr = 0;                                      /* 内存地址 */
        dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;                 /* 内存到外设 */
        dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;                 /* 内存数据宽度 */
        dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;             /* 外设数据宽度 */
        dma_init_struct.priority = DMA_PRIORITY_HIGH;                         /* 优先级中 */
        dma_init_struct.number = 0;                                           /* 数据个数 */
        dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;             /* 外设地址不增加 */
        dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;              /* 内存地址增加 */
        dma_init(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL, &dma_init_struct);   /* 初始化TX DMA */
        dma_circulation_disable(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL);      /* 禁用循环模式 */
        dma_memory_to_memory_disable(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL); /* 禁用内存到内存模式 */

        /* 初始化RX DMA */
        dma_deinit(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL);
        dma_init_struct.periph_addr = (uint32_t)(&SPI_DATA(spi_periph));      /* 外设地址 */
        dma_init_struct.memory_addr = 0;                                      /* 内存地址 */
        dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;                 /* 外设到内存 */
        dma_init_struct.priority = DMA_PRIORITY_HIGH;                         /* 优先级超高 */
        dma_init(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL, &dma_init_struct);   /* 初始化RX DMA */
        dma_circulation_disable(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL);      /* 禁用循环模式 */
        dma_memory_to_memory_disable(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL); /* 禁用内存到内存模式 */

        dma_channel_enable(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL);
        dma_channel_enable(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL);

    } else {
        /* 使能DMA时钟 */
        rcu_periph_clock_enable(tc_spi_get_rcc_dma(instance));

        /* 初始化TX DMA */
        dma_deinit(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL);
        dma_init_struct.periph_addr = (uint32_t)(&SPI_DATA(spi_periph));      /* 外设地址 */
        dma_init_struct.memory_addr = 0;                                      /* 内存地址 */
        dma_init_struct.direction = DMA_MEMORY_TO_PERIPHERAL;                 /* 内存到外设 */
        dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT;                 /* 内存数据宽度 */
        dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;             /* 外设数据宽度 */
        dma_init_struct.priority = DMA_PRIORITY_HIGH;                         /* 优先级中 */
        dma_init_struct.number = 0;                                           /* 数据个数 */
        dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;             /* 外设地址不增加 */
        dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;              /* 内存地址增加 */
        dma_init(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL, &dma_init_struct);   /* 初始化TX DMA */
        dma_circulation_disable(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL);      /* 禁用循环模式 */
        dma_memory_to_memory_disable(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL); /* 禁用内存到内存模式 */

        /* 初始化RX DMA */
        dma_deinit(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL);                   /* 初始化RX DMA */
        dma_init_struct.periph_addr = (uint32_t)(&SPI_DATA(spi_periph));      /* 外设地址 */
        dma_init_struct.memory_addr = 0;                                      /* 内存地址 */
        dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY;                 /* 外设到内存 */
        dma_init_struct.priority = DMA_PRIORITY_HIGH;                         /* 优先级超高 */
        dma_init(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL, &dma_init_struct);   /* 初始化RX DMA */
        dma_circulation_disable(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL);      /* 禁用循环模式 */
        dma_memory_to_memory_disable(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL); /* 禁用内存到内存模式 */

        dma_channel_enable(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL);
        dma_channel_enable(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL);
    }
}

/*************************************************************************
 *	@brief 		配置DMA发送
 *	@param 		instance SPI实例
 *	@param 		buffer 发送缓冲区
 *	@param 		length 长度
 *	@retval		None
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static void tc_spi_dma_config_tx(tc_spi_instance_t instance, const uint8_t *buffer, uint16_t length)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_memory_address_config(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL, (uint32_t)buffer);
        dma_transfer_number_config(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL, length);
    } else {
        dma_memory_address_config(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL, (uint32_t)buffer);
        dma_transfer_number_config(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL, length);
    }
}

/*************************************************************************
*	@brief 		配置DMA接收
*	@param 		instance SPI实例
*	@param 		buffer 接收缓冲区
*	@param 		length 长度
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_dma_config_rx(tc_spi_instance_t instance, uint8_t *buffer, uint16_t length)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_memory_address_config(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL, (uint32_t)buffer);
        dma_transfer_number_config(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL, length);
    } else {
        dma_memory_address_config(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL, (uint32_t)buffer);
        dma_transfer_number_config(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL, length);
    }
}

/*************************************************************************
*	@brief 		启动DMA发送
*	@param 		instance SPI实例
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_dma_start_tx(tc_spi_instance_t instance)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_channel_enable(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL);
    } else {
        dma_channel_enable(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL);
    }
}

/*************************************************************************
*	@brief 		启动DMA接收
*	@param 		instance SPI实例
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/

static void tc_spi_dma_start_rx(tc_spi_instance_t instance)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_channel_enable(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL);
    } else {
        dma_channel_enable(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL);
    }
}

/*************************************************************************
*	@brief 		停止DMA发送
*	@param 		instance SPI实例
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_dma_stop_tx(tc_spi_instance_t instance)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_channel_disable(TC_SPI0_TX_DMA, TC_SPI0_TX_DMA_CHANNEL);
    } else {
        dma_channel_disable(TC_SPI2_TX_DMA, TC_SPI2_TX_DMA_CHANNEL);
    }
}

/*************************************************************************
*	@brief 		停止DMA接收
*	@param 		instance SPI实例
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_dma_stop_rx(tc_spi_instance_t instance)
{
    if (instance == TC_SPI_INSTANCE_0) {
        dma_channel_disable(TC_SPI0_RX_DMA, TC_SPI0_RX_DMA_CHANNEL);
    } else {
        dma_channel_disable(TC_SPI2_RX_DMA, TC_SPI2_RX_DMA_CHANNEL);
    }
}
#endif

/*************************************************************************
*	@brief 		初始化SPI外设
*	@param 		instance SPI实例
*	@param 		config SPI配置
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
static void tc_spi_periph_init(tc_spi_instance_t instance, const tc_spi_config_t *config)
{
    uint32_t spi_periph = tc_spi_get_periph(instance);
    rcu_periph_enum rcc_periph = tc_spi_get_rcc_periph(instance);

    /* 使能SPI时钟 */
    rcu_periph_clock_enable(rcc_periph);

    /* 初始化SPI参数 */
    spi_parameter_struct spi_init_struct;
    spi_init_struct.trans_mode = config->trans_mode;
    spi_init_struct.device_mode = config->device_mode;
    spi_init_struct.frame_size = config->frame_size;
    spi_init_struct.clock_polarity_phase = config->clock_polarity_phase;
    spi_init_struct.nss = config->nss;
    spi_init_struct.prescale = config->prescale;
    spi_init_struct.endian = config->endian;

    spi_init(spi_periph, &spi_init_struct);

    /* 使能SPI */
    spi_enable(spi_periph);

#if TC_SPI_DMA_ENABLE
    /* 使能SPI DMA */
    spi_dma_enable(spi_periph, SPI_DMA_TRANSMIT);
    spi_dma_enable(spi_periph, SPI_DMA_RECEIVE);
#endif
}

/*************************************************************************
 *	@brief 		等待SPI标志位
 *	@param 		instance SPI实例
 *	@param 		flag 标志位
 *	@param 		timeout 超时计数
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_TIMEOUT 超时
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
static tc_spi_status_t tc_spi_wait_flag(tc_spi_instance_t instance, uint32_t flag, uint32_t timeout)
{
    uint32_t spi_periph = tc_spi_get_periph(instance);
    uint32_t count = 0;

    while (spi_i2s_flag_get(spi_periph, flag) == RESET) {
        tc_spi_delay_ms(1);
        count++;
        if (count > timeout) {
            return TC_SPI_STATUS_TIMEOUT;
        }
    }

    return TC_SPI_STATUS_OK;
}

#if TC_SPI_DMA_ENABLE
/*************************************************************************
*	@brief 		等待DMA标志位
*	@param 		instance SPI实例
*	@param 		dma_channel DMA通道
*	@param 		flag 标志位
*	@param 		timeout 超时计数
*	@retval		TC_SPI_STATUS_OK 成功
*	@retval		TC_SPI_STATUS_TIMEOUT 超时
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/24
**************************************************************************
*/
static tc_spi_status_t tc_spi_dma_wait_flag(tc_spi_instance_t instance, dma_channel_enum dma_channel, uint32_t flag, uint32_t timeout)
{
    uint32_t dma_periph = tc_spi_get_dma_periph(instance);
    uint32_t count = 0;

    while (dma_flag_get(dma_periph, dma_channel, flag) == RESET) {
        tc_spi_delay_ms(1);
        count++;
        if (count > timeout) {
            return TC_SPI_STATUS_TIMEOUT;
        }
    }

    return TC_SPI_STATUS_OK;
}
#endif

/* ================================ 公共函数实现 ================================ */

/*************************************************************************
 *	@brief 		初始化SPI
 *	@param 		instance SPI实例
 *	@param 		config SPI配置
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_init(tc_spi_instance_t instance, const tc_spi_config_t *config)
{
    if (!TC_SPI_INSTANCE_VALID(instance) || config == NULL) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    /* 初始化GPIO */
    tc_spi_gpio_init(instance);

#if TC_SPI_DMA_ENABLE
    /* 初始化DMA */
    tc_spi_dma_init(instance);
#endif

    /* 初始化SPI外设 */
    tc_spi_periph_init(instance, config);

    /* 片选拉高 */
    TC_SPI_CS_HIGH(instance);

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
 *	@brief 		反初始化SPI
 *	@param 		instance SPI实例
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_deinit(tc_spi_instance_t instance)
{
    if (!TC_SPI_INSTANCE_VALID(instance)) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    uint32_t spi_periph = tc_spi_get_periph(instance);
    rcu_periph_enum rcc_periph = tc_spi_get_rcc_periph(instance);

    /* 禁用SPI */
    spi_disable(spi_periph);

    /* 禁用SPI时钟 */
    rcu_periph_clock_disable(rcc_periph);

#if TC_SPI_DMA_ENABLE
    /* 禁用DMA */
    if (instance == TC_SPI_INSTANCE_0) {
        tc_spi_dma_stop_tx(instance);
        tc_spi_dma_stop_rx(instance);
        rcu_periph_clock_disable(TC_SPI0_RCC_DMA);
    } else {
        tc_spi_dma_stop_tx(instance);
        tc_spi_dma_stop_rx(instance);
        rcu_periph_clock_disable(TC_SPI2_RCC_DMA);
    }
#endif

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
 *	@brief 		写入一个字节
 *	@param 		instance SPI实例
 *	@param 		data 数据
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_write_byte(tc_spi_instance_t instance, uint8_t data)
{
    if (!TC_SPI_INSTANCE_VALID(instance)) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    uint32_t spi_periph = tc_spi_get_periph(instance);

    /* 等待发送缓冲区空 */
    if (tc_spi_wait_flag(instance, SPI_FLAG_TBE, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }

    /* 发送数据 */
    // spi_i2s_data_transmit(spi_periph, data);
    SPI_DATA(spi_periph) = (uint32_t)data;

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
 *	@brief 		读取一个字节
 *	@param 		instance SPI实例
 *	@param 		data 数据指针
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@retval		TC_SPI_STATUS_TIMEOUT 超时
 *	@note  		修复：主动发送数据来产生时钟信号
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_read_byte(tc_spi_instance_t instance, uint8_t *data)
{
    if (!TC_SPI_INSTANCE_VALID(instance) || data == NULL) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    uint32_t spi_periph = tc_spi_get_periph(instance);

    /* 等待接收缓冲区非空 */
    if (tc_spi_wait_flag(instance, SPI_FLAG_RBNE, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }

    /* 接收数据 */
    // *data = spi_i2s_data_receive(spi_periph);
    *data = ((uint16_t)SPI_DATA(spi_periph));

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
*	@brief 		SPI传输一个字节（发送并接收）
*	@param 		instance SPI实例
*	@param 		data 发送数据
*	@retval		接收数据
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
uint8_t tc_spi_transfer_byte(tc_spi_instance_t instance, uint8_t data)
{
    uint8_t rx_data = 0;

    /* 发送数据 */
    if (tc_spi_write_byte(instance, data) == TC_SPI_STATUS_OK) {
        /* 接收数据 */
        tc_spi_read_byte(instance, &rx_data);
    }

    return rx_data;
}

#if TC_SPI_DMA_ENABLE

/*************************************************************************
 *	@brief 		DMA写入缓冲区
 *	@param 		instance SPI实例
 *	@param 		buffer 缓冲区
 *	@param 		length 长度
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@retval		TC_SPI_STATUS_BUSY 忙
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_write_buffer_dma(tc_spi_instance_t instance, const uint8_t *buffer, uint16_t length)
{
    if (!TC_SPI_INSTANCE_VALID(instance) || buffer == NULL || length == 0 || length > TC_SPI_MAX_TRANSFER_SIZE) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    dma_channel_enum dma_channel = tc_spi_get_tx_dma_channel(instance);
    uint32_t dma_periph = tc_spi_get_dma_periph(instance);

    /* 关闭通道并清标志 */
    dma_channel_disable(dma_periph, dma_channel);
    dma_flag_clear(dma_periph, dma_channel, DMA_FLAG_FTF);
    dma_flag_clear(dma_periph, dma_channel, DMA_FLAG_HTF);

    /* 配置地址/长度 */
    tc_spi_dma_config_tx(instance, buffer, length);

    /* 启动通道 */
    tc_spi_dma_start_tx(instance);

    /* 等待传输完成 */
    if (tc_spi_dma_wait_flag(instance, dma_channel, DMA_FLAG_FTF, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
 *	@brief 		DMA读取缓冲区
 *	@param 		instance SPI实例
 *	@param 		buffer 缓冲区
 *	@param 		length 长度
 *	@retval		TC_SPI_STATUS_OK 成功
 *	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
 *	@retval		TC_SPI_STATUS_BUSY 忙
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/09/23
 **************************************************************************
 */
tc_spi_status_t tc_spi_read_buffer_dma(tc_spi_instance_t instance, uint8_t *buffer, uint16_t length)
{
    if (!TC_SPI_INSTANCE_VALID(instance) || buffer == NULL || length == 0 || length > TC_SPI_MAX_TRANSFER_SIZE) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }

    dma_channel_enum dma_channel = tc_spi_get_rx_dma_channel(instance);
    uint32_t dma_periph = tc_spi_get_dma_periph(instance);

    /* 关闭通道并清标志 */
    dma_channel_disable(dma_periph, dma_channel);
    dma_flag_clear(dma_periph, dma_channel, DMA_FLAG_FTF);
    dma_flag_clear(dma_periph, dma_channel, DMA_FLAG_HTF);

    /* 配置DMA */
    tc_spi_dma_config_rx(instance, buffer, length);

    /* 启动DMA传输 */
    tc_spi_dma_start_rx(instance);

    /* 等待传输完成 */
    if (tc_spi_dma_wait_flag(instance, dma_channel, DMA_FLAG_FTF, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }

    return TC_SPI_STATUS_OK;
}

/*************************************************************************
*	@brief 		DMA传输缓冲区
*	@param 		instance SPI实例
*	@param 		tx_buffer 发送缓冲区
*	@param 		rx_buffer 接收缓冲区
*	@param 		length 长度
*	@retval		TC_SPI_STATUS_OK 成功
*	@retval		TC_SPI_STATUS_INVALID_PARAM 无效参数
*	@retval		TC_SPI_STATUS_BUSY 忙
*	@note  		None
*	@author		HarryWang
*	@date  		2025/09/23
**************************************************************************
*/
tc_spi_status_t tc_spi_transfer_buffer_dma(tc_spi_instance_t instance, const uint8_t *tx_buffer, uint8_t *rx_buffer, uint16_t length)
{
    if (!TC_SPI_INSTANCE_VALID(instance) || tx_buffer == NULL || rx_buffer == NULL || length == 0 || length > TC_SPI_MAX_TRANSFER_SIZE) {
        return TC_SPI_STATUS_INVALID_PARAM;
    }
    dma_channel_enum dma_channel_tx = tc_spi_get_tx_dma_channel(instance);
    dma_channel_enum dma_channel_rx = tc_spi_get_rx_dma_channel(instance);
    uint32_t dma_periph_tx = tc_spi_get_dma_periph(instance);
    uint32_t dma_periph_rx = tc_spi_get_dma_periph(instance);

    /* 关闭通道并清标志 */
    dma_channel_disable(dma_periph_tx, dma_channel_tx);
    dma_flag_clear(dma_periph_tx, dma_channel_tx, DMA_FLAG_FTF);
    dma_flag_clear(dma_periph_tx, dma_channel_tx, DMA_FLAG_HTF);

    /* 关闭通道并清标志 */
    dma_channel_disable(dma_periph_rx, dma_channel_rx);
    dma_flag_clear(dma_periph_rx, dma_channel_rx, DMA_FLAG_FTF);
    dma_flag_clear(dma_periph_rx, dma_channel_rx, DMA_FLAG_HTF);

    /* 配置地址/长度 */
    tc_spi_dma_config_tx(instance, tx_buffer, length);
    tc_spi_dma_config_rx(instance, rx_buffer, length);

    /* 启动通道 */
    tc_spi_dma_start_tx(instance);
    tc_spi_dma_start_rx(instance);

    /* 等待传输完成 */
    if (tc_spi_dma_wait_flag(instance, dma_channel_tx, DMA_FLAG_FTF, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }
    /* 等待传输完成 */
    if (tc_spi_dma_wait_flag(instance, dma_channel_rx, DMA_FLAG_FTF, TC_SPI_TIMEOUT_MS_COUNT) != TC_SPI_STATUS_OK) {
        return TC_SPI_STATUS_TIMEOUT;
    }

    return TC_SPI_STATUS_OK;
}

#endif
