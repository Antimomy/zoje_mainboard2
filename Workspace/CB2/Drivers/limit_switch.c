#include "limit_switch.h"

#include "bsp_gpio.h"
#include "bsp_rtt_log.h"

#include "gd32f30x.h"
#include "task.h"

/* ======== 私有类型定义 ======== */

/*************************************************************************
*    @brief        单个电机限位通道的消抖上下文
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
} limit_switch_ctx_t;

/* ======== 全局变量 ======== */

/* 消抖阈值：电平需稳定多少个 poll 周期才被接受 */
static uint16_t g_debounce_ticks = LIMIT_SWITCH_DEFAULT_DEBOUNCE_TICKS;

/* 心跳计数器：每 poll 周期自增，用于周期性诊断日志输出
 * [调试日志已注释，生产环境关闭]
static uint32_t g_poll_count = 0U;
*/

/* 全部 4 路电机限位通道的消抖上下文，按 limit_switch_channel_t 枚举值索引 */
static limit_switch_ctx_t g_channels[LIMIT_SWITCH_CHANNEL_MAX] = {
    {BSP_POS_LIMIT1_PORT, BSP_POS_LIMIT1_PIN, 1U, 1U, 1U, 0U}, /* PE4 */
    {BSP_POS_LIMIT2_PORT, BSP_POS_LIMIT2_PIN, 1U, 1U, 1U, 0U}, /* PE5 */
    {BSP_JOY_LIMIT1_PORT, BSP_JOY_LIMIT1_PIN, 1U, 1U, 1U, 0U}, /* PC2 */
    {BSP_JOY_LIMIT2_PORT, BSP_JOY_LIMIT2_PIN, 1U, 1U, 1U, 0U}  /* PC3 */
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
static uint8_t limit_switch_read_pin(uint32_t port, uint32_t pin);

/*************************************************************************
*    @brief        获取限位通道名称字符串
*    @param        channel 电机限位通道
*    @retval       通道名称常量字符串
*    @note         供 RTT 调试日志使用，将枚举值映射为可读名称
*                  当前调用点已随调试日志注释，保留函数定义以供后续恢复
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static const char *limit_switch_get_channel_name(limit_switch_channel_t channel);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化电机限位模块
*    @param        debounce_ticks 消抖轮询次数（0 表示使用默认值 2）
*    @retval       pdPASS 成功
*    @note         读取所有通道当前 GPIO 电平并设为初始消抖稳态
*                  应在 bsp_gpio_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t limit_switch_init(uint16_t debounce_ticks)
{
    uint32_t i;

    /* 若调用者指定了有效消抖次数，则覆盖默认值 */
    if (debounce_ticks > 0U) {
        g_debounce_ticks = debounce_ticks;
    }

    /* 读取所有通道当前 GPIO 电平作为初始状态 */
    for (i = 0U; i < (uint32_t)LIMIT_SWITCH_CHANNEL_MAX; i++) {
        g_channels[i].raw       = limit_switch_read_pin(g_channels[i].port, g_channels[i].pin);
        g_channels[i].prev      = g_channels[i].raw;
        g_channels[i].debounced = g_channels[i].raw;
        g_channels[i].counter   = 0U;
    }

    /* 打印初始化诊断信息：原始 GPIO 状态和消抖参数
     * [调试日志已注释，生产环境关闭]
    LOG_INFO("LIMIT init: raw PE4=%u PE5=%u PC2=%u PC3=%u, debounce=%u ticks",
             (unsigned int)g_channels[0].raw,
             (unsigned int)g_channels[1].raw,
             (unsigned int)g_channels[2].raw,
             (unsigned int)g_channels[3].raw,
             (unsigned int)g_debounce_ticks);
    */

    return pdPASS;
}

/*************************************************************************
*    @brief        轮询更新所有电机限位通道消抖状态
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
void limit_switch_poll(void)
{
    uint32_t i;
    uint8_t  raw;
    uint8_t  old_debounced;
    /* [调试日志已注释，生产环境关闭]
    static uint8_t first_enter = 1U;

    // 首次进入 poll 时输出确认日志：证明本函数已被调度执行
    if (first_enter != 0U) {
        first_enter = 0U;
        LOG_INFO("LIMIT poll entered (first call), tick=%lu",
                 (unsigned long)xTaskGetTickCount());
    }
    */

    /* 心跳计数器：每递增 100 次（约 1 秒）输出诊断日志
     * [调试日志已注释，生产环境关闭]
    g_poll_count++;
    if ((g_poll_count % 100U) == 0U) {
        LOG_INFO("LIMIT heartbeat: tick=%lu, raw={%u,%u,%u,%u}, db={%u,%u,%u,%u}",
                 (unsigned long)xTaskGetTickCount(),
                 (unsigned int)g_channels[0].raw,
                 (unsigned int)g_channels[1].raw,
                 (unsigned int)g_channels[2].raw,
                 (unsigned int)g_channels[3].raw,
                 (unsigned int)g_channels[0].debounced,
                 (unsigned int)g_channels[1].debounced,
                 (unsigned int)g_channels[2].debounced,
                 (unsigned int)g_channels[3].debounced);
    }*/

    for (i = 0U; i < (uint32_t)LIMIT_SWITCH_CHANNEL_MAX; i++) {
        /* 读取当前 GPIO 电平 */
        raw = limit_switch_read_pin(g_channels[i].port, g_channels[i].pin);
        g_channels[i].raw = raw;

        if (raw == g_channels[i].prev) {
            /* 电平与上一次一致，累加稳定计数器 */
            if (g_channels[i].counter < g_debounce_ticks) {
                g_channels[i].counter++;
            }
            /* 达到消抖阈值，更新稳态值并饱和计数器 */
            if (g_channels[i].counter >= g_debounce_ticks) {
                old_debounced = g_channels[i].debounced;
                g_channels[i].debounced = raw;
                g_channels[i].counter   = g_debounce_ticks;
                /* 消抖后电平稳定翻转，打印 RTT 日志（含原始 GPIO 读数）
                 * [调试日志已注释，生产环境关闭]
                if (old_debounced != raw) {
                    LOG_INFO("LIMIT %s %s (raw=%u), tick=%lu",
                             limit_switch_get_channel_name((limit_switch_channel_t)i),
                             (raw == 0U) ? "TRIGGERED" : "RELEASED",
                             (unsigned int)raw,
                             (unsigned long)xTaskGetTickCount());
                }*/
                (void)old_debounced;
            }
        } else {
            /* 电平发生变化，复位计数器和前值 */
            g_channels[i].counter = 0U;
            g_channels[i].prev    = raw;
        }
    }
}

/*************************************************************************
*    @brief        获取指定电机限位通道的消抖后触发状态
*    @param        channel 电机限位通道
*    @retval       1 = 触发（光耦导通 / 限位到达）
*    @retval       0 = 未触发 或 channel 越界
*    @note         已做逻辑反转：光耦导通时 GPIO 低电平 → 返回 1
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_is_triggered(limit_switch_channel_t channel)
{
    if (channel >= LIMIT_SWITCH_CHANNEL_MAX) {
        return 0U;
    }
    /* 光耦导通时 GPIO = 低电平(0)，触发状态取反 */
    return (g_channels[channel].debounced == 0U) ? 1U : 0U;
}

/*************************************************************************
*    @brief        获取指定电机限位通道的原始 GPIO 电平（无消抖）
*    @param        channel 电机限位通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         直接读取内存缓存的上一次 poll 采样值，不重新读 GPIO
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_get_raw(limit_switch_channel_t channel)
{
    if (channel >= LIMIT_SWITCH_CHANNEL_MAX) {
        return 0U;
    }
    return g_channels[channel].raw;
}

/*************************************************************************
*    @brief        获取指定电机限位通道的消抖后原始电平
*    @param        channel 电机限位通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         返回消抖后的稳定电平值，未经逻辑反转
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_get_debounced(limit_switch_channel_t channel)
{
    if (channel >= LIMIT_SWITCH_CHANNEL_MAX) {
        return 0U;
    }
    return g_channels[channel].debounced;
}

/*************************************************************************
*    @brief        复位指定电机限位通道的消抖状态
*    @param        channel 电机限位通道
*    @retval       None
*    @note         重新读取 GPIO 并设为初始消抖稳态，计数器归零
*                  常用于电机启动后重新检测限位
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void limit_switch_reset(limit_switch_channel_t channel)
{
    uint8_t current_level;

    if (channel >= LIMIT_SWITCH_CHANNEL_MAX) {
        return;
    }

    current_level = limit_switch_read_pin(g_channels[channel].port,
                                          g_channels[channel].pin);
    g_channels[channel].raw       = current_level;
    g_channels[channel].prev      = current_level;
    g_channels[channel].debounced = current_level;
    g_channels[channel].counter   = 0U;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        获取限位通道名称字符串
*    @param        channel 电机限位通道
*    @retval       通道名称常量字符串
*    @note         供 RTT 调试日志使用，将枚举值映射为可读名称
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
#if 0
static const char *limit_switch_get_channel_name(limit_switch_channel_t channel)
{
    switch (channel) {
        case LIMIT_SWITCH_POS_LIMIT1: return "POS_LIMIT1(PE4)";
        case LIMIT_SWITCH_POS_LIMIT2: return "POS_LIMIT2(PE5)";
        case LIMIT_SWITCH_JOY_LIMIT1: return "JOY_LIMIT1(PC2)";
        case LIMIT_SWITCH_JOY_LIMIT2: return "JOY_LIMIT2(PC3)";
        default:                      return "UNKNOWN";
    }
}
#endif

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
static uint8_t limit_switch_read_pin(uint32_t port, uint32_t pin)
{
    FlagStatus level;

    level = gpio_input_bit_get(port, pin);

    return (level == SET) ? 1U : 0U;
}
