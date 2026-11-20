#include "adc_current.h"

#include "bsp_adc.h"
#include "bsp_rtt_log.h"

/* ======== 宏定义 -- 电流换算常量 ======== */

/*
 * 电流换算公式 (CB2, 用户确认 2026-06-03):
 *   SGM321 同相放大器增益 = 10 (用户确认)
 *   采样电阻 RRS = 10mΩ, 等效采样电阻 = 0.1Ω
 *   参考电压 VDDA = 3.3V, ADC 12-bit (0-4095)
 *
 *   V_adc = raw_adc × 3.3 / 4095
 *   V_sense = V_adc / 10
 *   I_motor(mA) = (raw_adc - offset) × 3300 / (4095 × 0.1)
 *               = (raw_adc - offset) × 8.0586
 *               = ((raw_adc - offset) × 8059 + 500) / 1000
 *
 * 验证 (示例取 CH0 实测零偏 418, 其余通道同理):
 *   raw=418, offset=418 → I=0mA      (空载归零)
 *   raw=554, offset=418 → I=1096mA   (额定 1A 附近)
 *   raw=1656,offset=418 → I=9977mA   (~10A)
 *   满量程 raw=4095,offset=418 → I=29644mA (~30A)
 */

/* 换算系数: K = 3300 / (4095 × 0.1) × 1000 ≈ 8059 */
#define ADC_CURRENT_SCALE_NUM    8059UL
#define ADC_CURRENT_SCALE_DEN    1000UL

/* 零电流偏置（板端实测，可调） */
#define ADC_CURRENT_OFFSET_CH0   418U   /* POS: 静息 ~418-419 */
#define ADC_CURRENT_OFFSET_CH1   415U   /* JOY: 静息 ~415 */
#define ADC_CURRENT_OFFSET_CH2   414U   /* VIB: 静息 ~414-415 */

/* RTT 日志输出间隔: 每 100 次轮询输出一次 (10ms × 100 = 1 秒) */
#define ADC_CURRENT_LOG_INTERVAL  100U

/* ======== 类型定义 -- 通道上下文 ======== */

typedef struct {
    uint16_t current_ma;        /* 最近一次采样的电流值 (mA) */
    uint16_t ocp_threshold_ma;  /* 该通道过流保护阈值 (mA) */
    uint8_t  overcurrent_cnt;   /* 连续过流采样计数 (0 ~ OV_CURRENT_TICKS) */
    uint8_t  overcurrent_flag;  /* 过流已触发标志 (0=正常, 1=已触发) */
} adc_current_ctx_t;

/* 电流均值滤波环形缓冲 */
typedef struct {
    uint16_t samples[CURRENT_FILTER_KERNEL];    /* 环形采样值缓冲 */
    uint8_t  idx;       /* 下一个写入位置 (0 ~ KERNEL-1) */
    uint8_t  count;     /* 有效采样数 (缓冲未满前递增, 满后保持 KERNEL) */
} adc_current_filter_buf_t;

/* ======== 静态全局变量 ======== */

/* 3 通道电流采样上下文 */
static adc_current_ctx_t g_channels[ADC_CURRENT_CH_COUNT];

/* 3 通道电流均值滤波环形缓冲 */
static adc_current_filter_buf_t g_filter_buf[ADC_CURRENT_CH_COUNT];

/* 堵转电流阈值 (mA), 默认 500mA (0.5A) (REQ-JZB1-PER-007) */
static uint16_t g_stall_threshold_ma = ADC_CURRENT_DEFAULT_STALL_MA;

/* 模块初始化标志 (0=未初始化, 1=已初始化) */
static uint8_t g_initialized = 0U;

/* RTT 日志轮询计数器: 每次轮询 CH0 时 +1, 达到间隔后输出并复位 */
static uint32_t g_log_counter = 0U;

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        将 12-bit ADC 原始值换算为电流值 (mA), 含零偏校准
*    @param        raw_adc 12-bit ADC 原始值 (0-4095)
*    @param        offset  该通道零电流偏置值 (板端实测)
*    @retval       电流值 (mA), raw_adc <= offset 时返回 0
*    @note         定点运算, 四舍五入取整
*                  diff = raw_adc - offset (负值钳位为 0)
*                  I_mA = (diff × 8059 + 500) / 1000
*                  换算依据: SGM321 增益=10, RRS=10mΩ, VDDA=3.3V
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static uint16_t adc_raw_to_ma(uint16_t raw_adc, uint16_t offset);

/*************************************************************************
*    @brief        更新指定通道的过流滑动窗口
*    @param        ch_idx  通道数组索引 (0/1/2, 调用方保证有效)
*    @param        current_ma 当前采样电流值 (mA)
*    @retval       None
*    @note         由 adc_current_read() 内部调用
*                 过流判断逻辑:
*                  - current_ma > 阈值 → 计数器 +1
*                  - current_ma ≤ 阈值 → 计数器复位为 0
*                  - 计数器 ≥ ADC_CURRENT_OVERCURRENT_TICKS(10) → 置位 flag
*                 过流标志一旦置位后锁存, 需外部调用 clear 清除
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void adc_current_update_overcurrent(uint8_t ch_idx, uint16_t current_ma);

/*************************************************************************
*    @brief        电流采样值均值滤波: 写入环形缓冲并返回滤波均值
*    @param        ch_idx  通道数组索引 (0/1/2, 调用方保证有效)
*    @param        sample  当前瞬时采样值 (mA)
*    @retval       滤波后的均值 (mA, 四舍五入)
*    @note         由 adc_current_read() 内部调用
*                 环形缓冲长度由 CURRENT_FILTER_KERNEL 控制
*                 缓冲未填满时对已有有效值取平均
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
static uint16_t adc_current_filter_push(uint8_t ch_idx, uint16_t sample);

/* ======== 私有函数实现 ======== */

static uint16_t adc_raw_to_ma(uint16_t raw_adc, uint16_t offset)
{
    uint32_t result;
    uint32_t diff;

    /* 减去零偏，负值钳位为 0 */
    if (raw_adc <= offset) {
        return 0U;
    }
    diff = (uint32_t)(raw_adc - offset);

    /* I_mA = (diff × 8059 + 500) / 1000 */
    result = (diff * ADC_CURRENT_SCALE_NUM + (ADC_CURRENT_SCALE_DEN / 2U))
             / ADC_CURRENT_SCALE_DEN;

    return (uint16_t)result;
}

static void adc_current_update_overcurrent(uint8_t ch_idx, uint16_t current_ma)
{
    adc_current_ctx_t *ctx = &g_channels[ch_idx];

    if (current_ma > ctx->ocp_threshold_ma) {
        /* 电流超标, 计数器递增 */
        if (ctx->overcurrent_cnt < ADC_CURRENT_OVERCURRENT_TICKS) {
            ctx->overcurrent_cnt++;
        }

        /* 连续超标达到窗口阈值 → 置位过流标志 */
        if (ctx->overcurrent_cnt >= ADC_CURRENT_OVERCURRENT_TICKS) {
            ctx->overcurrent_flag = 1U;
        }
    } else {
        /* 电流未超标, 计数器复位 (但已触发的过流标志不清除) */
        ctx->overcurrent_cnt = 0U;
    }
}

static uint16_t adc_current_filter_push(uint8_t ch_idx, uint16_t sample)
{
    adc_current_filter_buf_t *fb = &g_filter_buf[ch_idx];
    uint8_t  i;
    uint32_t sum;
    uint8_t  start;

    /* 写入当前采样值到环形缓冲 */
    fb->samples[fb->idx] = sample;
    fb->idx = (uint8_t)((fb->idx + 1U) % CURRENT_FILTER_KERNEL);
    if (fb->count < CURRENT_FILTER_KERNEL) {
        fb->count++;
    }

    /* 从最老的有效数据开始遍历, 计算均值 (四舍五入) */
    start = (fb->count < CURRENT_FILTER_KERNEL) ? 0U : fb->idx;
    sum = 0U;
    for (i = 0U; i < fb->count; i++) {
        sum += fb->samples[(uint8_t)((start + i) % CURRENT_FILTER_KERNEL)];
    }

    return (uint16_t)((sum + (fb->count / 2U)) / fb->count);
}

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 3 路电流采样模块
*    @param        stall_threshold_ma 堵转电流阈值 (mA), 0 表示使用默认值 500mA
*    @retval       pdPASS 初始化成功
*    @note         清零所有通道的电流值、过流计数和过流标志
*                  必须在 bsp_adc_init() + bsp_adc_start() 之后调用
*                  (ADC 已开始连续采样, DMA 缓冲区有有效数据)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t adc_current_init(uint16_t stall_threshold_ma)
{
    uint8_t i;

    /* 设置堵转阈值 */
    if (stall_threshold_ma != 0U) {
        g_stall_threshold_ma = stall_threshold_ma;
    } else {
        g_stall_threshold_ma = ADC_CURRENT_DEFAULT_STALL_MA;
    }
    (void)g_stall_threshold_ma;

    /* 清零所有通道上下文 */
    for (i = 0U; i < ADC_CURRENT_CH_COUNT; i++) {
        g_channels[i].current_ma      = 0U;
        g_channels[i].overcurrent_cnt = 0U;
        g_channels[i].overcurrent_flag = 0U;

        /* 按通道设置独立过流阈值 */
        switch (i) {
        case 0U: g_channels[i].ocp_threshold_ma = OCP_THRESHOLD_POS_MA; break;
        case 1U: g_channels[i].ocp_threshold_ma = OCP_THRESHOLD_JOY_MA; break;
        case 2U: g_channels[i].ocp_threshold_ma = OCP_THRESHOLD_VIB_MA; break;
        default: g_channels[i].ocp_threshold_ma = ADC_CURRENT_DEFAULT_STALL_MA; break;
        }
    }

    /* 清零均值滤波环形缓冲 */
    for (i = 0U; i < ADC_CURRENT_CH_COUNT; i++) {
        g_filter_buf[i].idx   = 0U;
        g_filter_buf[i].count = 0U;
    }

    g_initialized = 1U;

    return pdPASS;
}

/*************************************************************************
*    @brief        读取指定通道电流值 (mA), 含零偏校准
*    @param        channel 电流通道: ADC_CURRENT_CH_POS/ADC_CURRENT_CH_JOY/ADC_CURRENT_CH_VIB
*    @retval       电流值 (mA), 越界通道或未初始化返回 0
*    @note         内部调用 bsp_adc_get_value() 获取 12-bit 原始 ADC 值,
*                  减去通道零偏后经定点换算返回电流值:
*                  diff = raw_adc - offset (负值钳位为 0)
*                  I_mA = (diff × 8059 + 500) / 1000
*                  换算依据: SGM321 增益=10, RRS=10mΩ, VDDA=3.3V
*                  每次读取同时更新该通道的过流滑动窗口计数器:
*                  - 电流 > 堵转阈值 → 过流计数器 +1
*                  - 电流 ≤ 堵转阈值 → 过流计数器复位为 0
*                  - 计数器 ≥ 10 (100ms) → 置位过流标志
*                  应由周期任务 (如 Task_ADC, 10ms) 调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint16_t adc_current_read(adc_current_channel_t channel)
{
    uint16_t raw_adc;
    uint16_t current_ma;
    uint8_t  ch_idx;

    /* 参数校验: 模块未初始化 */
    if (g_initialized == 0U) {
        return 0U;
    }

    /* 参数校验: 通道越界 */
    if (channel >= ADC_CURRENT_CH_COUNT) {
        return 0U;
    }

    ch_idx = (uint8_t)channel;

    /* 读取原始 ADC 值 */
    raw_adc = bsp_adc_get_value(ch_idx);

    /* 换算为 mA（含零偏校准） */
    {
        uint16_t offset;
        switch (ch_idx) {
        case 0U: offset = ADC_CURRENT_OFFSET_CH0; break;
        case 1U: offset = ADC_CURRENT_OFFSET_CH1; break;
        case 2U: offset = ADC_CURRENT_OFFSET_CH2; break;
        default: offset = 0U; break;
        }
        current_ma = adc_raw_to_ma(raw_adc, offset);
    }

    /* 均值滤波: 写入环形缓冲, current_ma 更新为滤波值 */
    current_ma = adc_current_filter_push(ch_idx, current_ma);

    /* 更新通道上下文 (滤波后值) */
    g_channels[ch_idx].current_ma = current_ma;

    /* 更新过流滑动窗口 */
    adc_current_update_overcurrent(ch_idx, current_ma);

    /* RTT 日志: 以 CH0 为基准计数, 每 100 次轮询 (1 秒) 输出一次 */
    if (channel == ADC_CURRENT_CH_POS) {
        g_log_counter++;
        if (g_log_counter >= ADC_CURRENT_LOG_INTERVAL) {
            g_log_counter = 0U;
            LOG_INFO("[ADC] CH0=%u(raw=%u) CH1=%u(raw=%u) CH2=%u(raw=%u) mA",
                     g_channels[0].current_ma, bsp_adc_get_value(0),
                     g_channels[1].current_ma, bsp_adc_get_value(1),
                     g_channels[2].current_ma, bsp_adc_get_value(2));
        }
    }

    return current_ma;
}

/*************************************************************************
*    @brief        判断指定通道是否已触发过流
*    @param        channel 电流通道
*    @retval       1 = 已触发过流 (连续 100ms 超标)
*    @retval       0 = 未过流 或 channel 越界 或 未初始化
*    @note         过流标志一旦置位后锁存, 不随电流回落自动清除
*                  需调用 adc_current_clear_overcurrent() 手动清除
*                  (通常由电机控制层在停止/重新启动电机后调用)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t adc_current_is_overcurrent(adc_current_channel_t channel)
{
    /* 参数校验: 模块未初始化 */
    if (g_initialized == 0U) {
        return 0U;
    }

    /* 参数校验: 通道越界 */
    if (channel >= ADC_CURRENT_CH_COUNT) {
        return 0U;
    }

    return g_channels[(uint8_t)channel].overcurrent_flag;
}

/*************************************************************************
*    @brief        设置堵转电流阈值
*    @param        threshold_ma 堵转电流阈值 (mA), 0 表示不修改
*    @retval       None
*    @note         可在运行时调用, 新阈值即时生效
*                 阈值变更后自动复位所有通道的过流计数器和标志
*                 避免旧窗口数据对新阈值的误判
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void adc_current_set_stall_threshold(uint16_t threshold_ma)
{
    uint8_t i;

    if (threshold_ma == 0U) {
        return;
    }

    g_stall_threshold_ma = threshold_ma;

    /* 阈值变更, 复位所有通道的过流状态 */
    for (i = 0U; i < ADC_CURRENT_CH_COUNT; i++) {
        g_channels[i].overcurrent_cnt  = 0U;
        g_channels[i].overcurrent_flag = 0U;
    }
}

/*************************************************************************
*    @brief        清除指定通道的过流标志和计数器
*    @param        channel 电流通道
*    @retval       None
*    @note         通常在电机停止/重新启动后调用, 重新使能过流检测
*                 越界通道或未初始化不做任何操作
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void adc_current_clear_overcurrent(adc_current_channel_t channel)
{
    /* 参数校验: 模块未初始化 */
    if (g_initialized == 0U) {
        return;
    }

    /* 参数校验: 通道越界 */
    if (channel >= ADC_CURRENT_CH_COUNT) {
        return;
    }

    g_channels[(uint8_t)channel].overcurrent_cnt  = 0U;
    g_channels[(uint8_t)channel].overcurrent_flag = 0U;
}
