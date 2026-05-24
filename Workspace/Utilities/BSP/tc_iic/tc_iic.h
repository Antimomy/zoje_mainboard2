#ifndef TC_IIC_H
#define TC_IIC_H

#include "bsp.h"

/* ================================ 功能配置宏 ================================ */
#define I2C0_OWN_ADDRESS7 0x72   // I2C0 本机地址
#define I2C1_OWN_ADDRESS7 0x73   // I2C1 本机地址

/* 超时配置 */
#define TC_IIC_TIMEOUT_MS_COUNT 500

/* 错误重试次数阈值：连续错误超过此值触发总线硬件复位 */
#define TC_IIC_ERROR_RETRY_THRESHOLD 2

/* ================================ IIC实例枚举 ================================ */
typedef enum {
    TC_IIC_INSTANCE_0 = 0, /* I2C0 */
    TC_IIC_INSTANCE_1 = 1, /* I2C1 */
    TC_IIC_INSTANCE_MAX
} tc_iic_instance_t;

/* ================================ IIC状态枚举 ================================ */
typedef enum {
    TC_IIC_STATUS_OK = 0,       /* 操作成功 */
    TC_IIC_STATUS_ERROR,        /* 操作失败 */
    TC_IIC_STATUS_TIMEOUT,      /* 超时 */
    TC_IIC_STATUS_BUSY,         /* 忙状态 */
    TC_IIC_STATUS_INVALID_PARAM /* 无效参数 */
} tc_iic_status_t;

/* ================================ IIC配置结构体 ================================ */
typedef struct {
    uint32_t clock_speed; /* 时钟速度(Hz) */
    uint32_t duty_cycle;  /* 占空比 */
    uint8_t addr_format;  /* 地址格式(7位/10位) */
} tc_iic_config_t;

/* ================================ IIC0 硬件定义 ================================ */
#define TC_IIC0 I2C0

#define TC_IIC0_RCU      RCU_I2C0
#define TC_IIC0_GPIO_RCU RCU_GPIOB

#define TC_IIC0_SDA_PORT GPIOB
#define TC_IIC0_SDA_PIN  GPIO_PIN_7

#define TC_IIC0_SCL_PORT GPIOB
#define TC_IIC0_SCL_PIN  GPIO_PIN_6

/* ================================ IIC1 硬件定义 ================================ */
#define TC_IIC1 I2C1

#define TC_IIC1_RCU      RCU_I2C1
#define TC_IIC1_GPIO_RCU RCU_GPIOB

#define TC_IIC1_SDA_PORT GPIOB
#define TC_IIC1_SDA_PIN  GPIO_PIN_11

#define TC_IIC1_SCL_PORT GPIOB
#define TC_IIC1_SCL_PIN  GPIO_PIN_10

/* ================================ 函数声明 ================================ */

/* 初始化函数 */
tc_iic_status_t tc_iic_init(tc_iic_instance_t instance, const tc_iic_config_t *config);
tc_iic_status_t tc_iic_deinit(tc_iic_instance_t instance);

/* 基础读写函数(8位寄存器地址) */
tc_iic_status_t tc_iic_read_reg(tc_iic_instance_t instance, uint8_t slave_addr, uint8_t reg_addr, uint8_t *rx_buffer, uint16_t rx_length);
tc_iic_status_t tc_iic_write_reg(tc_iic_instance_t instance, uint8_t slave_addr, uint8_t reg_addr, uint8_t *tx_buffer, uint16_t tx_length);

#endif
