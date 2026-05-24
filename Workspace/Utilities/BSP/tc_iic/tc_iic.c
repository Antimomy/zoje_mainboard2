#include "tc_iic.h"
#include "string.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* ================================ 私有宏定义 ================================ */
#define I2C0_OWN_ADDRESS7 0x72
#define I2C1_OWN_ADDRESS7 0x73

#define TC_IIC_INSTANCE_VALID(instance) ((instance) < TC_IIC_INSTANCE_MAX)

/* ================================ 私有变量 ================================ */
static SemaphoreHandle_t iic_mutex[TC_IIC_INSTANCE_MAX] = {NULL, NULL};
static uint16_t iic_error_cnt[TC_IIC_INSTANCE_MAX] = {0, 0};

/* ================================ 私有函数声明 ================================ */
static uint32_t tc_iic_get_periph(tc_iic_instance_t instance);
static rcu_periph_enum tc_iic_get_rcc_periph(tc_iic_instance_t instance);
static rcu_periph_enum tc_iic_get_rcc_gpio(tc_iic_instance_t instance);
static void tc_iic_gpio_init(tc_iic_instance_t instance);
static void tc_iic_periph_init(tc_iic_instance_t instance, const tc_iic_config_t *config);
static tc_iic_status_t tc_iic_wait_flag(tc_iic_instance_t instance, i2c_flag_enum flag, FlagStatus status, uint32_t timeout);
static tc_iic_status_t tc_iic_mutex_take(tc_iic_instance_t instance, uint32_t timeout);
static void tc_iic_mutex_give(tc_iic_instance_t instance);
static void tc_iic_bus_reset(tc_iic_instance_t instance);
static void tc_iic_error_recovery(tc_iic_instance_t instance);

static tc_iic_status_t tc_iic_read_one_byte(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data);
static tc_iic_status_t tc_iic_read_two_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data);
static tc_iic_status_t tc_iic_read_multi_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length);

static tc_iic_status_t tc_iic_read_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length);
static tc_iic_status_t tc_iic_send_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length);

/* ================================ 私有函数实现 ================================ */

/*************************************************************************
 *	@brief 		IIC延时函数
 *	@param 		ms 延时毫秒数
 *	@retval		None
 *	@note  		使用FreeRTOS延时，主动让出CPU资源
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
void tc_iic_delay_ms(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/*************************************************************************
 *	@brief 		IIC微秒延时函数
 *	@param 		us 延时微秒数
 *	@retval		None
 *	@note  		使用简单循环实现微秒级延时，120MHz系统时钟约30个循环=1us
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
void tc_iic_delay_us(uint32_t us)
{
    uint32_t delay = us * 30; /* 120MHz系统时钟，约30个循环周期=1us */
    while (delay--) {
        __NOP(); /* 空操作 */
    }
}

/*************************************************************************
 *	@brief 		获取IIC外设地址
 *	@param 		instance IIC实例
 *	@retval		IIC外设地址
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static uint32_t tc_iic_get_periph(tc_iic_instance_t instance)
{
    return (instance == TC_IIC_INSTANCE_0) ? TC_IIC0 : TC_IIC1;
}

/*************************************************************************
 *	@brief 		获取IIC时钟使能宏
 *	@param 		instance IIC实例
 *	@retval		时钟使能宏
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static rcu_periph_enum tc_iic_get_rcc_periph(tc_iic_instance_t instance)
{
    return (instance == TC_IIC_INSTANCE_0) ? TC_IIC0_RCU : TC_IIC1_RCU;
}

/*************************************************************************
 *	@brief 		获取GPIO时钟使能宏
 *	@param 		instance IIC实例
 *	@retval		GPIO时钟使能宏
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static rcu_periph_enum tc_iic_get_rcc_gpio(tc_iic_instance_t instance)
{
    return (instance == TC_IIC_INSTANCE_0) ? TC_IIC0_GPIO_RCU : TC_IIC1_GPIO_RCU;
}

/*************************************************************************
 *	@brief 		初始化IIC GPIO
 *	@param 		instance IIC实例
 *	@retval		None
 *	@note  		GPIO需要分别初始化SCL和SDA引脚
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static void tc_iic_gpio_init(tc_iic_instance_t instance)
{
    if (instance == TC_IIC_INSTANCE_0) {
        rcu_periph_clock_enable(tc_iic_get_rcc_gpio(instance));
        /* 分别初始化SCL和SDA引脚 */
        gpio_init(TC_IIC0_SDA_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_2MHZ, TC_IIC0_SDA_PIN);
        gpio_init(TC_IIC0_SCL_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_2MHZ, TC_IIC0_SCL_PIN);
    } else {
        rcu_periph_clock_enable(tc_iic_get_rcc_gpio(instance));
        /* 分别初始化SCL和SDA引脚 */
        gpio_init(TC_IIC1_SDA_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_2MHZ, TC_IIC1_SDA_PIN);
        gpio_init(TC_IIC1_SCL_PORT, GPIO_MODE_AF_OD, GPIO_OSPEED_2MHZ, TC_IIC1_SCL_PIN);
    }
}

/*************************************************************************
 *	@brief 		初始化IIC外设
 *	@param 		instance IIC实例
 *	@param 		config IIC配置
 *	@retval		None
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static void tc_iic_periph_init(tc_iic_instance_t instance, const tc_iic_config_t *config)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);
    rcu_periph_enum rcc_periph = tc_iic_get_rcc_periph(instance);

    rcu_periph_clock_enable(rcc_periph);
    i2c_deinit(iic_periph);
    i2c_clock_config(iic_periph, config->clock_speed, config->duty_cycle);
    if (instance == TC_IIC_INSTANCE_0) {
        i2c_mode_addr_config(iic_periph, I2C_I2CMODE_ENABLE, config->addr_format, I2C0_OWN_ADDRESS7);
    } else {
        i2c_mode_addr_config(iic_periph, I2C_I2CMODE_ENABLE, config->addr_format, I2C1_OWN_ADDRESS7);
    }
    i2c_enable(iic_periph);
    i2c_ack_config(iic_periph, I2C_ACK_ENABLE);
}

/*************************************************************************
 *	@brief 		等待IIC标志位
 *	@param 		instance IIC实例
 *	@param 		flag 标志位
 *	@param 		status 期望状态(SET/RESET)
 *	@param 		timeout 超时计数（循环次数）
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_TIMEOUT 超时
 *	@note  		使用1us延时，超时时间约为timeout微秒
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static tc_iic_status_t tc_iic_wait_flag(tc_iic_instance_t instance, i2c_flag_enum flag, FlagStatus status, uint32_t timeout)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);
    uint32_t count = 0;

    while (i2c_flag_get(iic_periph, flag) != status) {
        tc_iic_delay_us(1); /* 延时1毫秒 */
        // tc_iic_delay_ms(1); /* 延时1毫秒 */

        count++;
        if (count > timeout) {
            return TC_IIC_STATUS_TIMEOUT;
        }
    }
    return TC_IIC_STATUS_OK;
}

/*************************************************************************
 *	@brief 		获取互斥锁
 *	@param 		instance IIC实例
 *	@param 		timeout 超时时间(ms)
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_TIMEOUT 超时
 *	@note  		保证多从机访问的互斥性
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static tc_iic_status_t tc_iic_mutex_take(tc_iic_instance_t instance, uint32_t timeout)
{
    if (iic_mutex[instance] == NULL) {
        return TC_IIC_STATUS_OK;
    }
    if (xSemaphoreTake(iic_mutex[instance], pdMS_TO_TICKS(timeout)) != pdTRUE) {
        return TC_IIC_STATUS_TIMEOUT;
    }
    return TC_IIC_STATUS_OK;
}

/*************************************************************************
 *	@brief 		释放互斥锁
 *	@param 		instance IIC实例
 *	@retval		None
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static void tc_iic_mutex_give(tc_iic_instance_t instance)
{
    if (iic_mutex[instance] != NULL) {
        xSemaphoreGive(iic_mutex[instance]);
    }
}

/*************************************************************************
 *	@brief 		IIC总线硬件复位（9时钟序列）
 *	@param 		instance IIC实例
 *	@retval		None
 *	@note  		当从机卡住并持续拉低SDA时，通过GPIO发9个时钟脉冲释放从机，
 *              再手动产生STOP条件，最后重新初始化I2C外设。
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static void tc_iic_bus_reset(tc_iic_instance_t instance)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);
    uint32_t scl_port, sda_port;
    uint32_t scl_pin, sda_pin;

    if (instance == TC_IIC_INSTANCE_0) {
        scl_port = TC_IIC0_SCL_PORT;
        scl_pin = TC_IIC0_SCL_PIN;
        sda_port = TC_IIC0_SDA_PORT;
        sda_pin = TC_IIC0_SDA_PIN;
    } else {
        scl_port = TC_IIC1_SCL_PORT;
        scl_pin = TC_IIC1_SCL_PIN;
        sda_port = TC_IIC1_SDA_PORT;
        sda_pin = TC_IIC1_SDA_PIN;
    }

    /* 禁用I2C外设，切换为GPIO控制 */
    debug_warning("IIC: bus reset start on instance %d", instance);
    i2c_disable(iic_periph);
    gpio_init(scl_port, GPIO_MODE_OUT_OD, GPIO_OSPEED_50MHZ, scl_pin);
    gpio_init(sda_port, GPIO_MODE_OUT_OD, GPIO_OSPEED_50MHZ, sda_pin);
    gpio_bit_set(scl_port, scl_pin);
    gpio_bit_set(sda_port, sda_pin);
    tc_iic_delay_us(10);

    /* 发9个时钟脉冲，驱动从机完成当前字节并释放SDA */
    for (int i = 0; i < 9; i++) {
        gpio_bit_reset(scl_port, scl_pin);
        tc_iic_delay_us(5);
        gpio_bit_set(scl_port, scl_pin);
        tc_iic_delay_us(5);
        if (gpio_input_bit_get(sda_port, sda_pin) == SET) {
            break; /* SDA已释放，从机恢复正常 */
        }
    }

    /* 手动产生STOP条件：SCL高时，SDA由低变高 */
    gpio_bit_reset(sda_port, sda_pin);
    tc_iic_delay_us(5);
    gpio_bit_set(scl_port, scl_pin);
    tc_iic_delay_us(5);
    gpio_bit_set(sda_port, sda_pin);
    tc_iic_delay_us(10);

    /* 恢复为I2C复用开漏模式，重新初始化外设 */
    gpio_init(scl_port, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, scl_pin);
    gpio_init(sda_port, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, sda_pin);

    tc_iic_config_t config = {
        .clock_speed = 100000,
        .duty_cycle = I2C_DTCY_2,
        .addr_format = I2C_ADDFORMAT_7BITS};
    tc_iic_periph_init(instance, &config);
    debug_info("IIC: bus reset done on instance %d", instance);
}

/*************************************************************************
 *	@brief 		IIC错误恢复
 *	@param 		instance IIC实例
 *	@retval		None
 *	@note  		连续错误超过阈值时，执行总线硬件复位（9时钟序列）
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
static void tc_iic_error_recovery(tc_iic_instance_t instance)
{
    if (iic_error_cnt[instance] > TC_IIC_ERROR_RETRY_THRESHOLD) {
        tc_iic_bus_reset(instance);
        iic_error_cnt[instance] = 0;
    }
}

/*************************************************************************
*	@brief 		读取一个字节
*	@param 		instance IIC实例
*	@param 		addr 从机地址
*	@param 		reg_addr 寄存器地址
*	@param 		data 接收数据缓冲区
*	@retval		TC_IIC_STATUS_OK 成功
*	@retval		TC_IIC_STATUS_TIMEOUT 超时
*	@note  		None
*	@author		HarryWang
*	@date  		2025/10/17
**************************************************************************
*/
static tc_iic_status_t tc_iic_read_one_byte(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);

    /* 等待总线空闲 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_I2CBSY, RESET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C bus is busy");
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号 */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C start failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送地址 */
    i2c_master_addressing(iic_periph, addr << 1, I2C_TRANSMITTER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 等待数据缓冲区为空 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data buffer is not empty after send address");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送寄存器地址 */
    i2c_data_transmit(iic_periph, reg_addr);
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C register address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号 */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C start failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送从机地址 */
    i2c_master_addressing(iic_periph, addr << 1, I2C_RECEIVER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* N=1,不发送ACK */
    i2c_ack_config(iic_periph, I2C_ACK_DISABLE);

    /* 清除地址发送标志位 */
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 发送停止信号 */
    i2c_stop_on_bus(iic_periph);

    /* 等待数据接收完成 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_RBNE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data receive failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 读取数据 */
    *data = i2c_data_receive(iic_periph);

    uint32_t count = 0;
    while (I2C_CTL0(iic_periph) & 0x0200) {
        tc_iic_delay_us(1);
        count++;
        if (count > TC_IIC_TIMEOUT_MS_COUNT) {
            debug_error("IIC: I2C bus is not idle after receive data");
            i2c_stop_on_bus(iic_periph);
            return TC_IIC_STATUS_TIMEOUT;
        }
    }

    i2c_ack_config(iic_periph, I2C_ACK_ENABLE);

    return TC_IIC_STATUS_OK;
}

/*************************************************************************
*	@brief 		读取两个字节
*	@param 		instance IIC实例
*	@param 		addr 从机地址
*	@param 		reg_addr 寄存器地址
*	@param 		data 接收数据缓冲区
*	@retval		TC_IIC_STATUS_OK 成功
*	@retval		TC_IIC_STATUS_TIMEOUT 超时
*	@note  		None
*	@author		HarryWang
*	@date  		2025/10/17
**************************************************************************
*/
static tc_iic_status_t tc_iic_read_two_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);

    /* 等待总线空闲 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_I2CBSY, RESET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C bus is busy");
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号 */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C start failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送从机地址（写模式） */
    i2c_master_addressing(iic_periph, addr << 1, I2C_TRANSMITTER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 等待数据缓冲区为空 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data buffer is not empty after send address");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送寄存器地址 */
    i2c_data_transmit(iic_periph, reg_addr);
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C register address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 配置ACK位置为下一个字节(N=2时的特殊配置) */
    i2c_ackpos_config(iic_periph, I2C_ACKPOS_NEXT);

    /* 发送起始信号(重新起始) */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C restart failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送从机地址（读模式） */
    i2c_master_addressing(iic_periph, addr << 1, I2C_RECEIVER);

    /* N=2,在清除ADDSEND前禁用ACK */
    i2c_ack_config(iic_periph, I2C_ACK_DISABLE);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 清除地址发送标志位 */
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 等待两字节传输完成(BTC标志位) */
    if (tc_iic_wait_flag(instance, I2C_FLAG_BTC, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data transfer failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 等待第一个数据字节接收完成 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_RBNE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data receive failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 读取第一个字节 */
    data[0] = i2c_data_receive(iic_periph);

    /* 等待第二个数据字节接收完成 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_RBNE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data receive failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 读取第二个字节 */
    data[1] = i2c_data_receive(iic_periph);

    /* 发送停止信号 */
    i2c_stop_on_bus(iic_periph);

    /* 等待停止信号发送完成 */
    uint32_t count = 0;
    while (I2C_CTL0(iic_periph) & 0x0200) {
        tc_iic_delay_us(1);
        count++;
        if (count > TC_IIC_TIMEOUT_MS_COUNT) {
            debug_error("IIC: I2C bus is not idle after receive data");
            return TC_IIC_STATUS_TIMEOUT;
        }
    }

    /* 恢复ACK位置为当前字节 */
    i2c_ackpos_config(iic_periph, I2C_ACKPOS_CURRENT);

    /* 重新使能ACK */
    i2c_ack_config(iic_periph, I2C_ACK_ENABLE);

    return TC_IIC_STATUS_OK;
}

/*************************************************************************
*	@brief 		读取多个字节(N>2)
*	@param 		instance IIC实例
*	@param 		addr 从机地址
*	@param 		reg_addr 寄存器地址
*	@param 		data 接收数据缓冲区
*	@param 		length 接收数据长度(必须>2)
*	@retval		TC_IIC_STATUS_OK 成功
*	@retval		TC_IIC_STATUS_TIMEOUT 超时
*	@note  		适用于读取3个及以上字节的场景
*	@author		HarryWang
*	@date  		2025/10/17
**************************************************************************
*/
static tc_iic_status_t tc_iic_read_multi_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);
    uint16_t i = 0;

    /* 等待总线空闲 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_I2CBSY, RESET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C bus is busy");
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号 */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C start failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送从机地址（写模式） */
    i2c_master_addressing(iic_periph, addr << 1, I2C_TRANSMITTER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 等待数据缓冲区为空 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data buffer is not empty after send address");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送寄存器地址 */
    i2c_data_transmit(iic_periph, reg_addr);
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C register address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号(重新起始) */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C restart failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送从机地址（读模式） */
    i2c_master_addressing(iic_periph, addr << 1, I2C_RECEIVER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 循环接收数据 */
    for (i = 0; i < length; i++) {
        /* 接收到倒数第二个数据后，配置为NACK */
        if ((length - 2) == i) {
            /* 等待字节传输完成 */
            if (tc_iic_wait_flag(instance, I2C_FLAG_BTC, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
                debug_error("IIC: I2C data transfer failed");
                i2c_stop_on_bus(iic_periph);
                return TC_IIC_STATUS_TIMEOUT;
            }
            /* 禁用ACK */
            i2c_ack_config(iic_periph, I2C_ACK_DISABLE);
        }

        /* 等待数据接收完成 */
        if (tc_iic_wait_flag(instance, I2C_FLAG_RBNE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
            debug_error("IIC: I2C data receive failed");
            i2c_stop_on_bus(iic_periph);
            return TC_IIC_STATUS_TIMEOUT;
        }

        /* 读取数据 */
        data[i] = i2c_data_receive(iic_periph);
    }

    /* 发送停止信号 */
    i2c_stop_on_bus(iic_periph);

    /* 等待停止信号发送完成 */
    uint32_t count = 0;
    while (I2C_CTL0(iic_periph) & 0x0200) {
        tc_iic_delay_us(1);
        count++;
        if (count > TC_IIC_TIMEOUT_MS_COUNT) {
            debug_error("IIC: I2C bus is not idle after receive data");
            return TC_IIC_STATUS_TIMEOUT;
        }
    }

    /* 重新使能ACK */
    i2c_ack_config(iic_periph, I2C_ACK_ENABLE);

    return TC_IIC_STATUS_OK;
}

static tc_iic_status_t tc_iic_read_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length)
{
    switch (length) {
        case 1:
            return tc_iic_read_one_byte(instance, addr, reg_addr, data);
        case 2:
            return tc_iic_read_two_bytes(instance, addr, reg_addr, data);
        default:
            return tc_iic_read_multi_bytes(instance, addr, reg_addr, data, length);
    }
}

static tc_iic_status_t tc_iic_send_bytes(tc_iic_instance_t instance, uint8_t addr, uint8_t reg_addr, uint8_t *data, uint16_t length)
{
    uint32_t iic_periph = tc_iic_get_periph(instance);

    /* 等待总线空闲 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_I2CBSY, RESET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C bus is busy");
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送起始信号 */
    i2c_start_on_bus(iic_periph);
    if (tc_iic_wait_flag(instance, I2C_FLAG_SBSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C start failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送地址 */
    i2c_master_addressing(iic_periph, addr << 1, I2C_TRANSMITTER);
    if (tc_iic_wait_flag(instance, I2C_FLAG_ADDSEND, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    i2c_flag_clear(iic_periph, I2C_FLAG_ADDSEND);

    /* 等待数据缓冲区为空 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data buffer is not empty after send address");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送寄存器地址 */
    i2c_data_transmit(iic_periph, reg_addr);
    if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C register address send failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }

    /* 发送数据 */
    for (uint16_t i = 0; i < length; i++) {
        i2c_data_transmit(iic_periph, data[i]);
        /* 等待数据缓冲区为空 */
        if (tc_iic_wait_flag(instance, I2C_FLAG_TBE, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
            debug_error("IIC: I2C data buffer is not empty after send data");
            i2c_stop_on_bus(iic_periph);
            return TC_IIC_STATUS_TIMEOUT;
        }
    }

    /* 等待数据传输完成 */
    if (tc_iic_wait_flag(instance, I2C_FLAG_BTC, SET, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: I2C data transfer failed");
        i2c_stop_on_bus(iic_periph);
        return TC_IIC_STATUS_TIMEOUT;
    }
    /* 发送停止信号 */
    i2c_stop_on_bus(iic_periph);

    /* 等待停止信号发送完成 */
    uint32_t count = 0;
    while (I2C_CTL0(iic_periph) & 0x0200) {
        tc_iic_delay_us(1);
        count++;
        if (count > TC_IIC_TIMEOUT_MS_COUNT) {
            debug_error("IIC: I2C bus is not idle after send stop signal");
            return TC_IIC_STATUS_TIMEOUT;
        }
    }

    return TC_IIC_STATUS_OK;
}

/* ================================ 公共函数实现 ================================ */

/*************************************************************************
 *	@brief 		初始化IIC
 *	@param 		instance IIC实例
 *	@param 		config IIC配置
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_INVALID_PARAM 无效参数
 *	@note  		创建互斥锁，保证多从机访问的互斥性
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
tc_iic_status_t tc_iic_init(tc_iic_instance_t instance, const tc_iic_config_t *config)
{
    if (!TC_IIC_INSTANCE_VALID(instance) || config == NULL) {
        return TC_IIC_STATUS_INVALID_PARAM;
    }

    tc_iic_gpio_init(instance);
    tc_iic_periph_init(instance, config);

    /* 初始化时执行一次总线复位，防止上次异常复位导致从机卡住 */
    tc_iic_bus_reset(instance);

    if (iic_mutex[instance] == NULL) {
        iic_mutex[instance] = xSemaphoreCreateMutex();
        if (iic_mutex[instance] == NULL) {
            return TC_IIC_STATUS_ERROR;
        }
    }

    iic_error_cnt[instance] = 0;
    return TC_IIC_STATUS_OK;
}

/*************************************************************************
 *	@brief 		反初始化IIC
 *	@param 		instance IIC实例
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_INVALID_PARAM 无效参数
 *	@note  		None
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
tc_iic_status_t tc_iic_deinit(tc_iic_instance_t instance)
{
    if (!TC_IIC_INSTANCE_VALID(instance)) {
        return TC_IIC_STATUS_INVALID_PARAM;
    }

    uint32_t iic_periph = tc_iic_get_periph(instance);
    rcu_periph_enum rcc_periph = tc_iic_get_rcc_periph(instance);

    i2c_disable(iic_periph);
    rcu_periph_clock_disable(rcc_periph);

    if (iic_mutex[instance] != NULL) {
        vSemaphoreDelete(iic_mutex[instance]);
        iic_mutex[instance] = NULL;
    }

    return TC_IIC_STATUS_OK;
}

/*************************************************************************
 *	@brief 		读取寄存器(8位寄存器地址)
 *	@param 		instance IIC实例
 *	@param 		slave_addr 从机地址(7位地址，不含读写位)
 *	@param 		reg_addr 寄存器地址(8位)
 *	@param 		rx_buffer 接收缓冲区
 *	@param 		rx_length 接收长度
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_INVALID_PARAM 无效参数
 *	@retval		TC_IIC_STATUS_TIMEOUT 超时
 *	@note  		适用于大多数传感器/EEPROM
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
tc_iic_status_t tc_iic_read_reg(tc_iic_instance_t instance, uint8_t slave_addr, uint8_t reg_addr, uint8_t *rx_buffer, uint16_t rx_length)
{
    tc_iic_status_t status;

    if (!TC_IIC_INSTANCE_VALID(instance) || rx_buffer == NULL || rx_length == 0) {
        return TC_IIC_STATUS_INVALID_PARAM;
    }

    if (tc_iic_mutex_take(instance, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        return TC_IIC_STATUS_TIMEOUT;
    }

    tc_iic_error_recovery(instance);

    status = tc_iic_read_bytes(instance, slave_addr, reg_addr, rx_buffer, rx_length);

    if (status == TC_IIC_STATUS_OK) {
        iic_error_cnt[instance] = 0;
    } else {
        iic_error_cnt[instance]++;
        if (status == TC_IIC_STATUS_TIMEOUT) {
            /* 读寄存器过程中出现超时，立即执行总线复位，避免总线长时间处于BUSY状态 */
            debug_warning("IIC: read_reg timeout, do bus reset (instance=%d, addr=0x%02X, reg=0x%02X)", instance, slave_addr, reg_addr);
            tc_iic_bus_reset(instance);
        }
    }

    tc_iic_mutex_give(instance);
    return status;
}

/*************************************************************************
 *	@brief 		写入寄存器(8位寄存器地址)
 *	@param 		instance IIC实例
 *	@param 		slave_addr 从机地址(7位地址，不含读写位)
 *	@param 		reg_addr 寄存器地址(8位)
 *	@param 		tx_buffer 发送缓冲区
 *	@param 		tx_length 发送长度
 *	@retval		TC_IIC_STATUS_OK 成功
 *	@retval		TC_IIC_STATUS_INVALID_PARAM 无效参数
 *	@retval		TC_IIC_STATUS_TIMEOUT 超时
 *	@note  		适用于大多数传感器/EEPROM
 *	@author		HarryWang
 *	@date  		2025/10/16
 **************************************************************************
 */
tc_iic_status_t tc_iic_write_reg(tc_iic_instance_t instance, uint8_t slave_addr, uint8_t reg_addr, uint8_t *tx_buffer, uint16_t tx_length)
{
    tc_iic_status_t status;

    if (!TC_IIC_INSTANCE_VALID(instance) || tx_buffer == NULL || tx_length == 0) {
        debug_error("IIC: Invalid parameter");
        return TC_IIC_STATUS_INVALID_PARAM;
    }

    if (tc_iic_mutex_take(instance, TC_IIC_TIMEOUT_MS_COUNT) != TC_IIC_STATUS_OK) {
        debug_error("IIC: Mutex take failed");
        return TC_IIC_STATUS_TIMEOUT;
    }

    tc_iic_error_recovery(instance);

    status = tc_iic_send_bytes(instance, slave_addr, reg_addr, tx_buffer, tx_length);

    if (status == TC_IIC_STATUS_OK) {
        iic_error_cnt[instance] = 0;
    } else {
        iic_error_cnt[instance]++;
        if (status == TC_IIC_STATUS_TIMEOUT) {
            /* 写寄存器过程中出现超时，立即执行总线复位，避免总线长时间处于BUSY状态 */
            debug_warning("IIC: write_reg timeout, do bus reset (instance=%d, addr=0x%02X, reg=0x%02X)", instance, slave_addr, reg_addr);
            tc_iic_bus_reset(instance);
        }
    }

    tc_iic_mutex_give(instance);
    return status;
}
