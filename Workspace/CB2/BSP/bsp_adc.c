#include "bsp_adc.h"

#include "bsp_rtt_log.h"
#include "gd32f30x.h"

/* ======== 宏定义 ======== */

/** TIMER2 预分频值: 120MHz / 1200 = 100KHz */
#define BSP_ADC_TMR_PSC     1199U

/** TIMER2 自动重载值: 100KHz / 1000 = 100Hz = 10ms */
#define BSP_ADC_TMR_PERIOD  999U

/* ======== 全局变量定义 ======== */

/**
 * ADC DMA 循环缓冲区
 * 索引 [0] = CH4 (PA4 POS), [1] = CH5 (PA5 JOY), [2] = CH6 (PA6 VIB)
 * 由 DMA0 CH0 循环写入, 任务层只读
 */
static uint16_t g_adc_values[BSP_ADC_CH_COUNT];

/* ======== 私有函数声明 ======== */

static void bsp_adc_gpio_init(void);
static void bsp_adc_clock_config(void);
static void bsp_adc_dma_config(void);
static void bsp_adc_periph_config(void);
static void bsp_adc_timer_config(void);
static void bsp_adc_nvic_config(void);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 ADC01 3 通道电流采样
*    @param        None
*    @retval       pdPASS 初始化成功
*    @note         ADC01 (ADC0) CH4/CH5/CH6 周期性触发扫描采样
*                  PA4: POS 定位电机电流, PA5: JOY 针迹电机电流, PA6: VIB 振动电机电流
*                  TIMER2_TRGO 外部触发, 10ms 周期, DMA0 CH0 循环传输
*                  ADC 时钟: APB2/6 = 20MHz, 采样时间: 55.5 周期
*                  使能 TIMER2 和 DMA0 总线时钟 (依赖 bsp_clock_init 的 ADC0 时钟)
*                  采样值存放于内部 g_adc_values[3] 数组, 通过 bsp_adc_get_value() 读取
*                  初始化后需调用 bsp_adc_start() 启动 10ms 周期采样
*                  必须注意: 连续模式(CONT)已禁用, 仅由 TIMER2 TRGO 触发单次扫描,
*                  避免了与 USART2 DMA (CH1/CH2) 的总线竞争
*                  必须在 bsp_clock_init() 之后, FreeRTOS 启动之前调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t bsp_adc_init(void)
{
    /* 1. 清零 DMA 缓冲区 */
    g_adc_values[0] = 0U;
    g_adc_values[1] = 0U;
    g_adc_values[2] = 0U;

    /* 2. 配置 GPIO 引脚为模拟输入 */
    bsp_adc_gpio_init();

    /* 3. 配置 ADC 时钟预分频器 */
    bsp_adc_clock_config();

    /* 4. 配置 DMA0 CH0 (必须先于 ADC 使能 DMA 请求) */
    bsp_adc_dma_config();

    /* 5. 配置 ADC01 外设 */
    bsp_adc_periph_config();

    /* 6. 配置 TIMER2 作为 ADC 外部触发源 */
    bsp_adc_timer_config();

    /* 7. 配置 NVIC 中断优先级 */
    bsp_adc_nvic_config();

    /* 8. 使能 ADC 外设 (必须先于校准, 校准要求 ADC 已上电) */
    adc_enable(ADC0);

    /* 9. ADC 校准 (复位校准寄存器 -> 执行校准) */
    adc_calibration_enable(ADC0);

    /* 10. 检查 ADC 状态寄存器关键位 (调试用) */
    {
        uint32_t ctl1 = ADC_CTL1(ADC0);
        uint32_t stat = ADC_STAT(ADC0);
        LOG_INFO("[ADC-INIT] CTL1=0x%08X STAT=0x%08X RDATA=0x%04X",
                 ctl1, stat, (uint16_t)ADC_RDATA(ADC0));
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        启动 ADC 连续采样
*    @param        None
*    @retval       None
*    @note         使能 ADC 外设并启动 TIMER2, 开始周期性 ADC 触发
*                  DMA 循环模式自动更新 g_adc_values[] 数组
*                  可在 bsp_adc_stop() 之后重新调用以恢复采样
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_adc_start(void)
{
    /* 使能 ADC 外设 (stop 时可能已禁用) */
    adc_enable(ADC0);

    /* 使能 TIMER2, 开始生成 TRGO 触发 ADC */
    timer_enable(TIMER2);

    /* 诊断: 确认 TIMER2 和 ADC 是否真正启动 */
    LOG_INFO("[ADC-START] TIMER2_CTL0=0x%08X CNT=%u ADC_STAT=0x%08X CTL1=0x%08X",
             (unsigned int)TIMER_CTL0(TIMER2),
             (unsigned int)TIMER_CNT(TIMER2),
             (unsigned int)ADC_STAT(ADC0),
             (unsigned int)ADC_CTL1(ADC0));
}

/*************************************************************************
*    @brief        停止 ADC 连续采样
*    @param        None
*    @retval       None
*    @note         停止 TIMER2 并禁用 ADC 转换
*                  DMA 缓冲区保留最后一次采样值
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_adc_stop(void)
{
    /* 停止 TIMER2, 停止 ADC 触发 */
    timer_disable(TIMER2);

    /* 禁用 ADC 外设 */
    adc_disable(ADC0);
}

/*************************************************************************
*    @brief        读取指定通道最近一次 ADC 采样值
*    @param        channel 逻辑通道索引: BSP_ADC_CH_POS(0) / BSP_ADC_CH_JOY(1) / BSP_ADC_CH_VIB(2)
*    @retval       12-bit ADC 采样值 (0-4095), 无效通道返回 0
*    @note         直接读取 DMA 循环缓冲区, 无需临界区保护
*                  (Cortex-M4 保证 16-bit 对齐内存读操作原子性)
*                  由 Task_ADC (10ms 周期) 或电机驱动层调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t bsp_adc_get_value(uint8_t channel)
{
    if (channel >= BSP_ADC_CH_COUNT) {
        return 0U;
    }

    return g_adc_values[channel];
}

/*************************************************************************
*    @brief        读取 DMA 缓冲区原始数据 (调试用)
*    @param        buf_ch0 输出: CH4 (PA4 POS) 的原始 ADC 值
*    @param        buf_ch1 输出: CH5 (PA5 JOY) 的原始 ADC 值
*    @param        buf_ch2 输出: CH6 (PA6 VIB) 的原始 ADC 值
*    @retval       None
*    @note         仅在调试模式下使用, 将内部 static g_adc_values[]
*                  数据导出供上层模块对比验证。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void bsp_adc_dump_raw(uint16_t *buf_ch0, uint16_t *buf_ch1, uint16_t *buf_ch2)
{
    if ((buf_ch0 != NULL) && (buf_ch1 != NULL) && (buf_ch2 != NULL)) {
        *buf_ch0 = g_adc_values[0];
        *buf_ch1 = g_adc_values[1];
        *buf_ch2 = g_adc_values[2];
    }
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 ADC GPIO 引脚为模拟输入
*    @param        None
*    @retval       None
*    @note         PA4 (CH4, POS 定位电机电流)
*                  PA5 (CH5, JOY 针迹电机电流)
*                  PA6 (CH6, VIB 振动电机电流)
*                  模拟模式不需要设置速度参数
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_gpio_init(void)
{
    /* PA4 -- ADC01 CH4: POS 定位电机电流 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_4);

    /* PA5 -- ADC01 CH5: JOY 针迹电机电流 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_5);

    /* PA6 -- ADC01 CH6: VIB 振动电机电流 */
    gpio_init(GPIOA, GPIO_MODE_AIN, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
}

/*************************************************************************
*    @brief        配置 ADC 时钟预分频器及所需外设时钟
*    @param        None
*    @retval       None
*    @note         APB2 = 120MHz, ADC 预分频 = /6, ADC_CLK = 20MHz
*                  并在此使能 TIMER2 (APB1) 和 DMA0 (AHB) 总线时钟
*                  ADC0 时钟已由 bsp_clock_init() 使能, 此处再次使能无副作用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_clock_config(void)
{
    /* ADC 预分频: APB2/6 = 120MHz/6 = 20MHz
     * 12 位转换时间: 12.5 ADC 周期 = 0.625us
     * 含 55.5 采样周期单通道: (55.5 + 12.5) = 68 周期 = 3.4us */
    rcu_adc_clock_config(RCU_CKADC_CKAPB2_DIV6);

    /* TIMER2 时钟: APB1 = 60MHz, 定时器倍频 = 120MHz (APB1 预分频 != 1) */
    rcu_periph_clock_enable(RCU_TIMER2);

    /* DMA0 时钟: AHB = 120MHz, ADC0 使用 DMA0 CH0 */
    rcu_periph_clock_enable(RCU_DMA0);
}

/*************************************************************************
*    @brief        配置 DMA0 CH0 用于 ADC 循环传输
*    @param        None
*    @retval       None
*    @note         DMA0 CH0 专用于 ADC0
*                  外设地址: ADC0_RDATA (固定, 16-bit 只读)
*                  内存地址: g_adc_values[3] (递增, 16-bit)
*                  循环模式: 使能, 计数 = 3 (每次扫描传输 3 个通道值)
*                  传输方向: 外设到内存
*                  优先级: 中等 (避免阻塞 USART DMA)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_dma_config(void)
{
    dma_parameter_struct dma_init_struct;

    /* 复位 DMA0 CH0 寄存器至默认值 */
    dma_deinit(DMA0, DMA_CH0);

    /* 用默认值填充 DMA 初始化结构体 */
    dma_struct_para_init(&dma_init_struct);

    /* 外设地址: ADC0 规则数据寄存器 */
    dma_init_struct.periph_addr  = (uint32_t)(&ADC_RDATA(ADC0));

    /* 内存地址: 3 通道采样值数组 */
    dma_init_struct.memory_addr  = (uint32_t)(g_adc_values);

    /* 传输方向: 从外设读取, 写入内存 */
    dma_init_struct.direction    = DMA_PERIPHERAL_TO_MEMORY;

    /* 外设地址固定 (ADC 数据寄存器地址不变) */
    dma_init_struct.periph_inc   = DMA_PERIPH_INCREASE_DISABLE;

    /* 内存地址递增 (g_adc_values[0] -> [1] -> [2]) */
    dma_init_struct.memory_inc   = DMA_MEMORY_INCREASE_ENABLE;

    /* 外设数据宽度: 16-bit (ADC 12-bit 右对齐) */
    dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;

    /* 内存数据宽度: 16-bit */
    dma_init_struct.memory_width = DMA_MEMORY_WIDTH_16BIT;

    /* 传输次数: 3 (CH4/CH5/CH6 各一次) */
    dma_init_struct.number       = BSP_ADC_CH_COUNT;

    /* DMA 通道优先级: 中等 (低于 USART DMA) */
    dma_init_struct.priority     = DMA_PRIORITY_MEDIUM;

    /* 应用 DMA 配置 */
    dma_init(DMA0, DMA_CH0, &dma_init_struct);

    /* 使能循环模式: 每次扫描完成后自动重新开始 */
    dma_circulation_enable(DMA0, DMA_CH0);

    /* 使能 DMA CH0 */
    dma_channel_enable(DMA0, DMA_CH0);
}

/*************************************************************************
*    @brief        配置 ADC01 外设参数
*    @param        None
*    @retval       None
*    @note         ADC0 配置: 独立模式, 扫描模式, 外部触发 (连续模式已禁用)
*                  规则组序列: CH4(rank0) -> CH5(rank1) -> CH6(rank2)
*                  采样时间: 55.5 周期 (每通道约 2.775us @20MHz)
*                  数据对齐: 右对齐 (低 12 位有效)
*                  分辨率: 12-bit
*                  外部触发: TIMER2 TRGO
*                  使能 DMA 请求
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_periph_config(void)
{
    /* 复位 ADC0 到默认状态 */
    adc_deinit(ADC0);

    /* ADC 独立模式 (不与其他 ADC 同步) */
    adc_mode_config(ADC_MODE_FREE);

    /* 使能扫描模式: 依次转换规则组中配置的所有通道 */
    adc_special_function_config(ADC0, ADC_SCAN_MODE, ENABLE);

    /* 禁用连续模式: 每次 TIMER2 TRGO 触发一次 3 通道扫描
     * 连续模式与外触发同时使能会导致首次触发后 ADC 以最大速率连续转换,
     * 生成过量 DMA 请求 (98KHz vs 预期 100Hz), 与 USART2 DMA (CH1/CH2) 形成总线仲裁竞争,
     * 最终其占 AHB 总线导致 USART2 发送期间触发看门狗复位。 */
    adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, DISABLE);

    /* 数据右对齐: 12 位采样值放在低 12 位 (0x0000-0x0FFF) */
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);

    /* 分辨率: 12-bit */
    adc_resolution_config(ADC0, ADC_RESOLUTION_12B);

    /* 规则组通道序列长度: 3 */
    adc_channel_length_config(ADC0, ADC_REGULAR_CHANNEL, 3U);

    /* 配置规则组通道序列
     * Rank 0: CH4 (PA4) -- POS 定位电机电流, 采样时间 55.5 周期 */
    adc_regular_channel_config(ADC0, 0U, ADC_CHANNEL_4, ADC_SAMPLETIME_55POINT5);

    /* Rank 1: CH5 (PA5) -- JOY 针迹电机电流, 采样时间 55.5 周期 */
    adc_regular_channel_config(ADC0, 1U, ADC_CHANNEL_5, ADC_SAMPLETIME_55POINT5);

    /* Rank 2: CH6 (PA6) -- VIB 振动电机电流, 采样时间 55.5 周期 */
    adc_regular_channel_config(ADC0, 2U, ADC_CHANNEL_6, ADC_SAMPLETIME_55POINT5);

    /* 配置外部触发源: TIMER2 TRGO
     * 每次 TIMER2 溢出时触发 ADC 开始一次扫描 */
    adc_external_trigger_source_config(ADC0, ADC_REGULAR_CHANNEL,
                                       ADC0_1_EXTTRIG_REGULAR_T2_TRGO);

    /* 使能规则组外部触发 */
    adc_external_trigger_config(ADC0, ADC_REGULAR_CHANNEL, ENABLE);

    /* 使能 DMA 请求: 每次规则组转换完成后产生 DMA 请求 */
    adc_dma_mode_enable(ADC0);
}

/*************************************************************************
*    @brief        配置 TIMER2 作为 ADC 外部触发定时器
*    @param        None
*    @retval       None
*    @note         TIMER2 时钟: 120MHz (APB1 x2)
*                  预分频: 1199 => 120MHz / 1200 = 100KHz
*                  自动重载: 999 => 100KHz / 1000 = 100Hz = 10ms 周期
*                  TRGO 输出: 更新事件 (每次溢出产生一次 TRGO)
*                  TIMER2 初始状态为停止, 由 bsp_adc_start() 启动
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_timer_config(void)
{
    timer_parameter_struct timer_init_struct;

    /* 复位 TIMER2 到默认状态 */
    timer_deinit(TIMER2);

    /* 用默认值填充定时器初始化结构体 */
    timer_struct_para_init(&timer_init_struct);

    /* 预分频值: 120MHz / (1199+1) = 100KHz */
    timer_init_struct.prescaler         = BSP_ADC_TMR_PSC;

    /* 边沿对齐模式 (向上计数) */
    timer_init_struct.alignedmode       = TIMER_COUNTER_EDGE;

    /* 向上计数 */
    timer_init_struct.counterdirection  = TIMER_COUNTER_UP;

    /* 时钟分频: 不分频 */
    timer_init_struct.clockdivision     = TIMER_CKDIV_DIV1;

    /* 自动重载值: 100KHz / (999+1) = 100Hz = 10ms */
    timer_init_struct.period            = BSP_ADC_TMR_PERIOD;

    /* 重复计数器: 0 (每次溢出都产生更新事件) */
    timer_init_struct.repetitioncounter = 0U;

    /* 应用定时器配置 */
    timer_init(TIMER2, &timer_init_struct);

    /* 使能自动重载影子寄存器 (预装载) */
    timer_auto_reload_shadow_enable(TIMER2);

    /* TRGO 输出选择: 更新事件 (计数器溢出时产生触发输出) */
    timer_master_output_trigger_source_select(TIMER2, TIMER_TRI_OUT_SRC_UPDATE);

    /* TIMER2 初始状态: 停止 (由 bsp_adc_start() 启动) */
}

/*************************************************************************
*    @brief        ADC 和 DMA 的 NVIC 中断预配置 (当前禁用)
*    @param        None
*    @retval       None
*    @note         DMA0 CH0 / ADC0_1 中断源均未使能:
*                  - DMA0 CH0: FTFIE/HTFIE/ERRIE = 0 (bsp_adc_dma_config)
*                  - ADC0_1: 无 adc_interrupt_enable 调用
*                  当前版本仅通过 DMA 循环模式自动更新缓冲区,
*                  任务层通过 spinlock-free 内存读取获取采样值。
*                  若未来需要中断驱动模式 (EOC/HTF/FTF),
*                  需首先在 tc_uart.c 中实现 DMA0_Channel0_IRQHandler
*                  和 ADC0_1_IRQHandler (弱定义默认死循环)。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void bsp_adc_nvic_config(void)
{
    /* 当前版本未使能任何 ADC/DMA 中断源, 无需配置 NVIC。
     * 保留此函数作为未来中断驱动模式的预留挂钩。
     * 如需使能, 取消以下注释并实现对应的 ISR Handler:
     *
     * nvic_irq_enable(DMA0_Channel0_IRQn, 1U, 1U);
     * nvic_irq_enable(ADC0_1_IRQn, 1U, 1U);
     */
}
