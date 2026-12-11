#include "servo_pwm.h"
#include "motor_joy.h"
#include "motor_pos.h"

#include "bsp_rtt_log.h"

#include "gd32f30x.h"

/* ======== 常量定义 ======== */

/*
 * TIMER1 时钟计算:
 *   TIMER1 挂在 APB1 总线, APB1 = 60MHz (AHB/2)
 *   APB1 预分频 = /2 (非 /1), 因此 TIMER 输入时钟 = APB1 * 2 = 120MHz
 *
 * 目标 PWM 频率: 50Hz (周期 20ms)
 *   预分频值: 120MHz / 120 = 1MHz => 1 tick = 1us
 *   自动重载: 1MHz / 50Hz = 20000
 *   PWM 周期 = 20000 * 1us = 20ms = 50Hz ✓
 *   脉冲宽度范围 700-2300us 对应 700-2300 tick
 */
#define SERVO_TMR_PSC          (120U - 1U)    /* 120MHz / 120 = 1MHz */
#define SERVO_TMR_PERIOD       (SERVO_PWM_PERIOD_TICKS - 1U)  /* 1MHz / 50Hz = 20000 */

/** 临时硬件诊断：PA0 固定高电平，PA1 固定低电平 */
#define SERVO_PWM_STATIC_LEVEL_DIAG  0U

/* ======== 私有函数声明 ======== */

static void servo_pwm_gpio_init(void);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化舵机 PWM 驱动 (TIMER1 双通道 50Hz)
*    @param        None
*    @retval       pdPASS 初始化成功
*    @note         配置流程:
*                  1. 使能 TIMER1 + GPIOA 时钟
*                  2. PA0/PA1 配置为 AF 推挽输出
*                  3. TIMER1 时基: 50Hz (20ms)
*                  4. CH0/CH1 PWM 模式 1, CH0 初始释放位, CH1 初始 0 度
*                  5. 使能 TIMER1 输出通道
*                  6. 使能 TIMER1 计数器
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
BaseType_t servo_pwm_init(void)
{
    timer_oc_parameter_struct timer_ocintpara;
    timer_parameter_struct timer_initpara;

    /* 1. 使能 TIMER1 和 GPIOA 时钟 */
    rcu_periph_clock_enable(RCU_TIMER1);
    rcu_periph_clock_enable(RCU_GPIOA);

    /* 2. 配置 PA0/PA1 为 AF 推挽输出 (TIMER1_CH0/CH1) */
    servo_pwm_gpio_init();

    /* 3. 复位 TIMER1 */
    timer_deinit(TIMER1);

    /* 4. 配置 TIMER1 时基 */
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = SERVO_TMR_PSC;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.period            = SERVO_TMR_PERIOD;
    timer_initpara.repetitioncounter = 0U;
    timer_init(TIMER1, &timer_initpara);

    /* 5. 配置 CH0/CH1 PWM 模式 1 */
    timer_channel_output_struct_para_init(&timer_ocintpara);
    timer_ocintpara.outputstate  = TIMER_CCX_ENABLE;
    /* 隔离芯片会反相：MCU 端使用低有效 PWM，隔离后恢复为舵机所需的高脉冲。 */
    timer_ocintpara.ocpolarity   = TIMER_OC_POLARITY_LOW;
    timer_ocintpara.ocidlestate  = TIMER_OC_IDLE_STATE_HIGH;

    /* CH0: PA0 -- POS 定位舵机 */
    timer_channel_output_config(TIMER1, TIMER_CH_0, &timer_ocintpara);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_0, TIMER_OC_MODE_PWM1);

    /* CH1: PA1 -- JOY 拨杆舵机 */
    timer_channel_output_config(TIMER1, TIMER_CH_1, &timer_ocintpara);
    timer_channel_output_mode_config(TIMER1, TIMER_CH_1, TIMER_OC_MODE_PWM1);

#if SERVO_PWM_STATIC_LEVEL_DIAG
    /* 诊断模式：CH0=100% 高电平，CH1=0% 低电平 */
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, 20000U);
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, 0U);
#else
    /* 启动计数前写入比较寄存器，首帧即为定位释放位和拨杆 0 度。 */
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0,
                                           SERVO_PWM_DEG_TO_US(MOTOR_POS_ANGLE_REVERSE));
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1,
                                           SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));
#endif
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_0, TIMER_OC_SHADOW_ENABLE);
    timer_channel_output_shadow_config(TIMER1, TIMER_CH_1, TIMER_OC_SHADOW_ENABLE);

    /* 7. 使能 TIMER1 自动重载预装载 */
    timer_auto_reload_shadow_enable(TIMER1);

    /* 8. 使能 TIMER1 */
    timer_enable(TIMER1);

#if SERVO_PWM_STATIC_LEVEL_DIAG
    LOG_INFO("[SERVO-DIAG] PA0=100%% HIGH, PA1=0%% LOW");
#else
    LOG_INFO("[SERVO] PWM init OK: 50Hz, CH0=PA0/%uus, CH1=PA1/%uus, inverted for isolator",
             (unsigned int)SERVO_PWM_DEG_TO_US(MOTOR_POS_ANGLE_REVERSE),
             (unsigned int)SERVO_PWM_DEG_TO_US(MOTOR_JOY_ANGLE_FORWARD));
#endif

    return pdPASS;
}

/*************************************************************************
*    @brief        设置 POS 定位舵机脉冲宽度
*    @param        us 脉冲宽度 (us), 范围 700-2300
*    @retval       None
*    @note         超限值自动钳位到 [SERVO_PWM_MIN_PULSE_US, SERVO_PWM_MAX_PULSE_US]
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void servo_pos_set_pulse_us(uint16_t us)
{
#if SERVO_PWM_STATIC_LEVEL_DIAG
    (void)us;
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, 20000U);
    timer_channel_output_state_config(TIMER1, TIMER_CH_0, TIMER_CCX_ENABLE);
    return;
#else
    /* 钳位限幅保护 */
    if (us < SERVO_PWM_MIN_PULSE_US) {
        us = SERVO_PWM_MIN_PULSE_US;
    }
    if (us > SERVO_PWM_MAX_PULSE_US) {
        us = SERVO_PWM_MAX_PULSE_US;
    }

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, (uint32_t)us);
    timer_channel_output_state_config(TIMER1, TIMER_CH_0, TIMER_CCX_ENABLE);
#endif
}

BaseType_t servo_pos_set_compare_debug(uint16_t ticks)
{
    if (ticks > SERVO_PWM_PERIOD_TICKS) {
        return pdFAIL;
    }

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, (uint32_t)ticks);
    timer_channel_output_state_config(TIMER1, TIMER_CH_0, TIMER_CCX_ENABLE);
    return pdPASS;
}

void servo_pos_output_disable(void)
{
#if SERVO_PWM_STATIC_LEVEL_DIAG
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_0, 20000U);
    timer_channel_output_state_config(TIMER1, TIMER_CH_0, TIMER_CCX_ENABLE);
#else
    timer_channel_output_state_config(TIMER1, TIMER_CH_0, TIMER_CCX_DISABLE);
#endif
}

/*************************************************************************
*    @brief        设置 JOY 拨杆舵机脉冲宽度
*    @param        us 脉冲宽度 (us), 范围 700-2300
*    @retval       None
*    @note         超限值自动钳位到 [SERVO_PWM_MIN_PULSE_US, SERVO_PWM_MAX_PULSE_US]
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void servo_joy_set_pulse_us(uint16_t us)
{
#if SERVO_PWM_STATIC_LEVEL_DIAG
    (void)us;
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, 0U);
    timer_channel_output_state_config(TIMER1, TIMER_CH_1, TIMER_CCX_ENABLE);
    return;
#else
    /* 钳位限幅保护 */
    if (us < SERVO_PWM_MIN_PULSE_US) {
        us = SERVO_PWM_MIN_PULSE_US;
    }
    if (us > SERVO_PWM_MAX_PULSE_US) {
        us = SERVO_PWM_MAX_PULSE_US;
    }

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, (uint32_t)us);
    timer_channel_output_state_config(TIMER1, TIMER_CH_1, TIMER_CCX_ENABLE);
#endif
}

BaseType_t servo_joy_set_compare_debug(uint16_t ticks)
{
    if (ticks > SERVO_PWM_PERIOD_TICKS) {
        return pdFAIL;
    }

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, (uint32_t)ticks);
    timer_channel_output_state_config(TIMER1, TIMER_CH_1, TIMER_CCX_ENABLE);
    return pdPASS;
}

void servo_joy_output_disable(void)
{
#if SERVO_PWM_STATIC_LEVEL_DIAG
    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, 0U);
    timer_channel_output_state_config(TIMER1, TIMER_CH_1, TIMER_CCX_ENABLE);
#else
    timer_channel_output_state_config(TIMER1, TIMER_CH_1, TIMER_CCX_DISABLE);
#endif
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        配置 PA0/PA1 为 TIMER1_CH0/CH1 复用推挽输出
*    @param        None
*    @retval       None
*    @note         PA0: TIMER1_CH0 (默认映射, 无需 AFIO 重映射)
*                  PA1: TIMER1_CH1 (默认映射, 无需 AFIO 重映射)
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
static void servo_pwm_gpio_init(void)
{
    /* PA0 -- TIMER1_CH0 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0);

    /* PA1 -- TIMER1_CH1 */
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1);
}
