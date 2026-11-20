#include "sensor_input.h"

#include "bsp_gpio.h"
#include "bsp_exti.h"

#include "gd32f30x.h"

/* ======== 私有类型定义 ======== */

/*************************************************************************
*    @brief        单个传感器通道的消抖上下文
*    @note         维护原始电平、上一次电平、消抖稳态值和计数器
**************************************************************************
*/
typedef struct {
    uint32_t port;       /* GPIO 端口基地址 */
    uint32_t pin;        /* GPIO 引脚编号 */
    uint8_t  raw;        /* 最近一次 poll 采样值（0=低, 1=高） */
    uint8_t  prev;       /* 前一次 poll 采样值（用于变化检测） */
    uint8_t  debounced;  /* 消抖后稳态值（0=低, 1=高） */
    uint16_t counter;    /* 连续稳定计数 */
} sensor_input_ctx_t;

/* ======== 全局变量 ======== */

/* 消抖阈值：电平需稳定多少个 poll 周期才被接受 */
static uint16_t g_debounce_ticks = SENSOR_INPUT_DEFAULT_DEBOUNCE_TICKS;
static uint32_t g_box_edge_count_seen = 0U;

/* 全部 4 路传感器通道的消抖上下文，按 sensor_input_channel_t 枚举值索引 */
static sensor_input_ctx_t g_channels[SENSOR_INPUT_CHANNEL_MAX] = {
    {BSP_TT_DET_PORT,     BSP_TT_DET_PIN,     1U, 1U, 1U, 0U}, /* PD0: 探针 */
    {BSP_BOX_DET_PORT,    BSP_BOX_DET_PIN,    1U, 1U, 1U, 0U}, /* PD1: 盒子 */
    {BSP_BOX_ZERO_PORT,   BSP_BOX_ZERO_PIN,   1U, 1U, 1U, 0U}, /* PD2: 零点 */
    {BSP_NEEDLE_DET_PORT, BSP_NEEDLE_DET_PIN, 1U, 1U, 1U, 0U}  /* PD3: 落针 */
};

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        读取指定 GPIO 引脚电平
*    @param        port GPIO 端口基地址
*    @param        pin  GPIO 引脚编号
*    @retval       0 = 低电平, 1 = 高电平
*    @note         封装 gd32f30x_gpio 库的 gpio_input_bit_get()
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static uint8_t sensor_input_read_pin(uint32_t port, uint32_t pin);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化传感器输入模块
*    @param        debounce_ticks 消抖轮询次数（0 表示使用默认值 2）
*    @retval       pdPASS 成功
*    @note         读取所有通道当前 GPIO 电平并设为初始消抖稳态
*                  应在 bsp_gpio_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t sensor_input_init(uint16_t debounce_ticks)
{
    uint32_t i;

    /* 若调用者指定了有效消抖次数，则覆盖默认值 */
    if (debounce_ticks > 0U) {
        g_debounce_ticks = debounce_ticks;
    }

    /* 读取所有通道当前 GPIO 电平作为初始状态 */
    for (i = 0U; i < (uint32_t)SENSOR_INPUT_CHANNEL_MAX; i++) {
        g_channels[i].raw       = sensor_input_read_pin(g_channels[i].port, g_channels[i].pin);
        g_channels[i].prev      = g_channels[i].raw;
        g_channels[i].debounced = g_channels[i].raw;
        g_channels[i].counter   = 0U;
    }
    g_box_edge_count_seen = bsp_exti_box_position_edge_total_get();

    return pdPASS;
}

/*************************************************************************
*    @brief        轮询更新所有传感器通道消抖状态
*    @param        None
*    @retval       None
*    @note         应由周期性任务调用（建议 10ms 周期）
*                  每次调用读取全部 4 路 GPIO 并更新消抖计数器
*                  电平稳定达到 debounce_ticks 次后更新消抖稳态值
*                  无阻塞，仅执行 GPIO 读和计数器运算
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void sensor_input_poll(void)
{
    uint32_t i;
    uint8_t  raw;

    for (i = 0U; i < (uint32_t)SENSOR_INPUT_CHANNEL_MAX; i++) {
        /* 读取当前 GPIO 电平 */
        raw = sensor_input_read_pin(g_channels[i].port, g_channels[i].pin);
        g_channels[i].raw = raw;

        if (raw == g_channels[i].prev) {
            /* 电平与上一次一致，累加稳定计数器 */
            if (g_channels[i].counter < g_debounce_ticks) {
                g_channels[i].counter++;
            }
            /* 达到消抖阈值，更新稳态值并饱和计数器 */
            if (g_channels[i].counter >= g_debounce_ticks) {
                g_channels[i].debounced = raw;
                g_channels[i].counter   = g_debounce_ticks;
            }
        } else {
            /* 电平发生变化，复位计数器和前值 */
            g_channels[i].counter = 0U;
            g_channels[i].prev    = raw;
        }
    }
}

/*************************************************************************
*    @brief        获取指定传感器通道的消抖后触发状态
*    @param        channel 传感器通道
*    @retval       1 = 触发（光耦导通 / 传感器检测到目标）
*    @retval       0 = 未触发 或 channel 越界
*    @note         已做逻辑反转：光耦导通时 GPIO 低电平 → 返回 1
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_is_triggered(sensor_input_channel_t channel)
{
    if (channel >= SENSOR_INPUT_CHANNEL_MAX) {
        return 0U;
    }
    /* 光耦导通时 GPIO = 低电平(0)，触发状态取反 */
    return (g_channels[channel].debounced == 0U) ? 1U : 0U;
}

/*************************************************************************
*    @brief        获取指定传感器通道的原始 GPIO 电平（无消抖）
*    @param        channel 传感器通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         直接读取内存缓存的上一次 poll 采样值，不重新读 GPIO
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_get_raw(sensor_input_channel_t channel)
{
    if (channel >= SENSOR_INPUT_CHANNEL_MAX) {
        return 0U;
    }
    return g_channels[channel].raw;
}

/*************************************************************************
*    @brief        获取指定传感器通道的消抖后原始电平
*    @param        channel 传感器通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         返回消抖后的稳定电平值，未经逻辑反转
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_get_debounced(sensor_input_channel_t channel)
{
    if (channel >= SENSOR_INPUT_CHANNEL_MAX) {
        return 0U;
    }
    return g_channels[channel].debounced;
}

/*************************************************************************
*    @brief        复位指定传感器通道的消抖状态
*    @param        channel 传感器通道
*    @retval       None
*    @note         重新读取 GPIO 并设为初始消抖稳态，计数器归零
*                  常用于自治流程启动后重新检测传感器
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void sensor_input_reset(sensor_input_channel_t channel)
{
    uint8_t current_level;

    if (channel >= SENSOR_INPUT_CHANNEL_MAX) {
        return;
    }

    current_level = sensor_input_read_pin(g_channels[channel].port,
                                          g_channels[channel].pin);
    g_channels[channel].raw       = current_level;
    g_channels[channel].prev      = current_level;
    g_channels[channel].debounced = current_level;
    g_channels[channel].counter   = 0U;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        读取指定 GPIO 引脚电平
*    @param        port GPIO 端口基地址
*    @param        pin  GPIO 引脚编号
*    @retval       0 = 低电平, 1 = 高电平
*    @note         封装 gpio_input_bit_get()，统一 FlagStatus 到 uint8_t 转换
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static uint8_t sensor_input_read_pin(uint32_t port, uint32_t pin)
{
    FlagStatus level;

    level = gpio_input_bit_get(port, pin);

    return (level == SET) ? 1U : 0U;
}

/* ======== 盒传感器轮询计数（task_sensor 10ms 周期调用） ======== */

#include "bsp_rtt_log.h"

/** 兼容旧 uint8 查询的盒边沿计数，由任务按 EXTI1 总数差值更新。 */
static volatile uint8_t g_box_count = 0U;

/** 零位已找到标志 */
static volatile uint8_t g_box_zero_found = 0U;

/*************************************************************************
*    @brief        盒传感器轮询处理 (task_sensor 10ms 周期调用)
*    @param        None
*    @retval       None
*    @note         PD2 零位仍基于 sensor_input_is_triggered() 消抖结果；PD1盒边沿
*                  从 EXTI1 单调事件总数取差并在任务上下文更新旧 uint8 查询/日志。
*                  PD1计数沿由下降沿中断提供，不再依赖10ms轮询采到低电平。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void sensor_input_process_box(void)
{
    uint8_t box_zero_now;
    uint32_t edge_total;
    uint32_t edge_delta;

    box_zero_now = sensor_input_is_triggered(SENSOR_INPUT_BOX_ZERO);
    edge_total = bsp_exti_box_position_edge_total_get();

    /* PD2 零位检测 (低电平=触发) */
    if (box_zero_now != 0U && g_box_zero_found == 0U) {
        g_box_zero_found = 1U;
        g_box_count = 0U;
        g_box_edge_count_seen = edge_total;
        LOG_INFO("[SENSOR] Zero found");
    }

    /* 聚合消费沿差，避免连续脉冲产生大量日志阻塞传感器任务。 */
    edge_delta = edge_total - g_box_edge_count_seen;
    if (edge_delta > 0U) {
        g_box_count = (uint8_t)(g_box_count + edge_delta);
        LOG_INFO("[SENSOR] Box edges -> delta=%lu count=%u total=%lu",
                 (unsigned long)edge_delta, (unsigned int)g_box_count,
                 (unsigned long)edge_total);
    }
    g_box_edge_count_seen = edge_total;
}

/*************************************************************************
*    @brief        获取当前盒计数
*    @param        None
*    @retval       盒边沿计数 (0=零位; 共 34 盒; 自由累加，仅 PD2 首次触发时清零)
*    @note         None
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
uint8_t sensor_input_get_box_count(void)
{
    return g_box_count;
}

/*************************************************************************
*    @brief        获取零位已找到标志
*    @param        None
*    @retval       1=已找到零位, 0=未找到
*    @note         None
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
uint8_t sensor_input_get_box_zero_found(void)
{
    return g_box_zero_found;
}

/*************************************************************************
*    @brief        重置盒计数状态 (rotary_goto 启动时调用)
*    @param        None
*    @retval       None
*    @note         清零 zero_found 和 box_count。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void sensor_input_reset_box_state(void)
{
    g_box_zero_found = 0U;
    g_box_count = 0U;
    g_box_edge_count_seen = bsp_exti_box_position_edge_total_get();
}
