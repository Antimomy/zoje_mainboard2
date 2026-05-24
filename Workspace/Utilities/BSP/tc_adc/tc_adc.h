#ifndef TC_ADC_H
#define TC_ADC_H

#include "bsp.h"

/* ================================ ADC硬件定义 ================================ */
/* ADC外设 */
#define TC_ADC ADC0

/* ADC时钟配置 */
#define TC_ADC_RCC_APBPeriph_ADC RCU_ADC0
#define TC_ADC_RCC_GPIOB         RCU_GPIOB
#define TC_ADC_RCC_GPIOC         RCU_GPIOC

/* ADC采样时间配置 */
#define TC_ADC_SAMPLE_TIME ADC_SAMPLETIME_55POINT5

/* ADC超时配置 */
#define TC_ADC_TIMEOUT_MS 100 /* ADC转换超时时间(毫秒) */

/* ADC电压转换配置 */
#define TC_ADC_VREF            (3.3f)                                                            /* 参考电压3.3V */
#define TC_ADC_RESOLUTION      (4096U)                                                           /* 12位ADC分辨率 */
#define TC_ADC_VOLTAGE_DIVIDER (21.0f)                                                           /* 电压分压倍数 */
#define TC_ADC_VOLTAGE_SCALE   (TC_ADC_VREF / (float)TC_ADC_RESOLUTION * TC_ADC_VOLTAGE_DIVIDER) /* 电压转换系数 = VREF / ADC_RESOLUTION * VOLTAGE_DIVIDER */
#define TC_ADC_VOLTAGE_DEFAULT (TC_ADC_VREF / (float)TC_ADC_RESOLUTION)                          /* 默认电压转换系数 = VREF / ADC_RESOLUTION */

/* ================================ ADC通道定义 ================================ */
/* 电池电量检测 - PB1 ADC01_IN9 */
#define TC_ADC_BATTERY_PORT    GPIOB
#define TC_ADC_BATTERY_PIN     GPIO_PIN_1
#define TC_ADC_BATTERY_CHANNEL ADC_CHANNEL_9

/* 开关按键检测 - PC0 ADC012_IN10 */
#define TC_ADC_SWITCH_PORT    GPIOC
#define TC_ADC_SWITCH_PIN     GPIO_PIN_1
#define TC_ADC_SWITCH_CHANNEL ADC_CHANNEL_11

/* 关机按键检测 - PC1 ADC012_IN11 */
#define TC_ADC_POWER_PORT    GPIOC
#define TC_ADC_POWER_PIN     GPIO_PIN_0
#define TC_ADC_POWER_CHANNEL ADC_CHANNEL_10

/* ================================ ADC状态枚举 ================================ */
typedef enum {
    TC_ADC_STATUS_OK = 0,       /* 操作成功 */
    TC_ADC_STATUS_ERROR,        /* 操作失败 */
    TC_ADC_STATUS_TIMEOUT,      /* 超时 */
    TC_ADC_STATUS_INVALID_PARAM /* 无效参数 */
} tc_adc_status_t;

/* ================================ ADC通道枚举 ================================ */
typedef enum {
    TC_ADC_CHANNEL_BATTERY = 0, /* 电池电量检测 */
    TC_ADC_CHANNEL_SWITCH,      /* 开关按键检测 */
    TC_ADC_CHANNEL_POWER,       /* 关机按键检测 */
    TC_ADC_CHANNEL_MAX
} tc_adc_channel_t;

/* ================================ 函数声明 ================================ */

/* 初始化函数 */
tc_adc_status_t tc_adc_init(void);
tc_adc_status_t tc_adc_deinit(void);

/* 电压获取函数 - 直接返回电压值 */
float tc_adc_get_voltage(tc_adc_channel_t channel);

#endif /* TC_ADC_H */
