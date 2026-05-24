#include "tc_adc.h"

#include "FreeRTOS.h"
#include "task.h"

/* ================================ 私有变量 ================================ */
/* ADC初始化标志 */
static uint8_t s_adc_initialized = 0;

/* ================================ 私有函数声明 ================================ */
static void tc_adc_delay_ms(uint32_t ms);
static tc_adc_status_t tc_adc_gpio_init(void);
static tc_adc_status_t tc_adc_peripheral_init(void);
static uint16_t tc_adc_read_single_channel(tc_adc_channel_t channel);

/*************************************************************************
*	@brief 		ADC延时函数
*	@param 		ms: 延时毫秒数
*	@retval		None
*	@note  		None
*	@author		HarryWang
*	@date  		2025/10/24
*	@copyright	Copyright (c) 2025 Thingcom
**************************************************************************
*/
void tc_adc_delay_ms(uint32_t ms)
{
    for (volatile uint32_t i = 0; i < ms * 1000; i++) {
        for (volatile uint32_t j = 0; j < 100; j++) {
            __NOP();
        }
    }
}

/*************************************************************************
*	@brief 		ADC GPIO初始化
*	@param 		None
*	@retval		tc_adc_status_t
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
static tc_adc_status_t tc_adc_gpio_init(void)
{
    /* 使能GPIO时钟 */
    rcu_periph_clock_enable(TC_ADC_RCC_GPIOB);
    rcu_periph_clock_enable(TC_ADC_RCC_GPIOC);

    /* 配置电池电量检测引脚 PB1 */
    gpio_init(TC_ADC_BATTERY_PORT, GPIO_MODE_AIN, GPIO_OSPEED_10MHZ, TC_ADC_BATTERY_PIN);

    /* 配置开关按键检测引脚 PC0 */
    gpio_init(TC_ADC_SWITCH_PORT, GPIO_MODE_AIN, GPIO_OSPEED_10MHZ, TC_ADC_SWITCH_PIN);

    /* 配置关机按键检测引脚 PC1 */
    gpio_init(TC_ADC_POWER_PORT, GPIO_MODE_AIN, GPIO_OSPEED_10MHZ, TC_ADC_POWER_PIN);

    return TC_ADC_STATUS_OK;
}

/*************************************************************************
*	@brief 		ADC外设初始化
*	@param 		None
*	@retval		tc_adc_status_t
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
static tc_adc_status_t tc_adc_peripheral_init(void)
{
    /* 使能ADC时钟 */
    rcu_periph_clock_enable(TC_ADC_RCC_APBPeriph_ADC);
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6);

    /* ADC模式配置 */
    adc_mode_config(ADC_MODE_FREE);

    /* ADC数据对齐配置 */
    adc_data_alignment_config(TC_ADC, ADC_DATAALIGN_RIGHT);

    /* ADC通道长度配置 */
    adc_channel_length_config(TC_ADC, ADC_REGULAR_CHANNEL, 1U);

    /* ADC触发配置 */
    adc_external_trigger_source_config(TC_ADC, ADC_REGULAR_CHANNEL, ADC0_1_2_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(TC_ADC, ADC_REGULAR_CHANNEL, ENABLE);

    /* 使能ADC接口 */
    adc_enable(TC_ADC);
    tc_adc_delay_ms(1U);

    /* ADC校准 */
    adc_calibration_enable(TC_ADC);

    return TC_ADC_STATUS_OK;
}

/*************************************************************************
*	@brief 		读取单个ADC通道
*	@param 		channel: ADC通道
*	@retval		uint16_t ADC原始值
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
static uint16_t tc_adc_read_single_channel(tc_adc_channel_t channel)
{
    uint8_t adc_channel;
    uint16_t adc_value = 0;
    uint16_t timeout_count = 0;
    const uint16_t timeout_limit = TC_ADC_TIMEOUT_MS; /* 减少超时计数，提高效率 */

    /* 根据通道选择对应的ADC通道 */
    switch (channel) {
        case TC_ADC_CHANNEL_BATTERY:
            adc_channel = TC_ADC_BATTERY_CHANNEL;
            break;
        case TC_ADC_CHANNEL_SWITCH:
            adc_channel = TC_ADC_SWITCH_CHANNEL;
            break;
        case TC_ADC_CHANNEL_POWER:
            adc_channel = TC_ADC_POWER_CHANNEL;
            break;
        default:
            return 0;
    }

    /* 配置ADC通道 */
    adc_regular_channel_config(TC_ADC, 0, adc_channel, TC_ADC_SAMPLE_TIME);

    /* 启动软件触发 */
    adc_software_trigger_enable(TC_ADC, ADC_REGULAR_CHANNEL);

    /* 等待转换完成，带超时保护 */
    timeout_count = 0;
    while (!adc_flag_get(TC_ADC, ADC_FLAG_EOC)) {
        timeout_count++;
        if (timeout_count > timeout_limit) {
            debug_error("tc_adc_read_single_channel: adc conversion timeout");
            return 0;
        }
        for (volatile uint32_t i = 0; i < 100; i++) {
            __NOP();
        }
    }

    /* 读取ADC值 */
    adc_value = adc_regular_data_read(TC_ADC);

    return adc_value;
}

/*************************************************************************
*	@brief 		ADC初始化
*	@param 		None
*	@retval		tc_adc_status_t
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
tc_adc_status_t tc_adc_init(void)
{
    tc_adc_status_t status;

    if (s_adc_initialized) {
        debug_warning("tc_adc_init: ADC already initialized");
        return TC_ADC_STATUS_OK;
    }

    /* GPIO初始化 */
    status = tc_adc_gpio_init();
    if (status != TC_ADC_STATUS_OK) {
        debug_error("tc_adc_init: GPIO init failed");
        return status;
    }

    /* 外设初始化 */
    status = tc_adc_peripheral_init();
    if (status != TC_ADC_STATUS_OK) {
        debug_error("tc_adc_init: peripheral init failed");
        return status;
    }

    s_adc_initialized = 1;

    return TC_ADC_STATUS_OK;
}

/*************************************************************************
*	@brief 		ADC去初始化
*	@param 		None
*	@retval		tc_adc_status_t
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
tc_adc_status_t tc_adc_deinit(void)
{
    if (!s_adc_initialized) {
        debug_warning("tc_adc_deinit: ADC not initialized");
        return TC_ADC_STATUS_OK;
    }

    /* 禁用ADC */
    adc_disable(TC_ADC);

    /* 禁用ADC时钟 */
    rcu_periph_clock_disable(TC_ADC_RCC_APBPeriph_ADC);

    s_adc_initialized = 0;
    debug_info("tc_adc_deinit: ADC deinitialized");

    return TC_ADC_STATUS_OK;
}

/*************************************************************************
*	@brief 		获取指定通道的电压值
*	@param 		channel: ADC通道
*	@retval		float 电压值(V)
*	@note  		None
*	@author		HarryWang
*	@date  		2024/12/19
**************************************************************************
*/
float tc_adc_get_voltage(tc_adc_channel_t channel)
{
    uint16_t adc_value;

    if (!s_adc_initialized) {
        debug_error("tc_adc_get_voltage: adc not initialized");
        return 0.0f;
    }

    if (channel >= TC_ADC_CHANNEL_MAX) {
        debug_error("tc_adc_get_voltage: invalid channel %d", channel);
        return 0.0f;
    }

    /* 读取ADC值 */
    adc_value = tc_adc_read_single_channel(channel);

    /* 转换为电压值：使用预计算的转换系数 */
    if (channel == TC_ADC_CHANNEL_BATTERY) {
        return (float)adc_value * TC_ADC_VOLTAGE_SCALE;
    }
    return (float)adc_value * TC_ADC_VOLTAGE_DEFAULT;
}
