#ifndef __LIMIT_SWITCH_H__
#define __LIMIT_SWITCH_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* 默认消抖轮询次数：2 次 x 10ms 轮询周期 = 20ms 消抖 */
#define LIMIT_SWITCH_DEFAULT_DEBOUNCE_TICKS  2U

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        电机限位通道枚举
*    @note         共 4 路光耦隔离输入（电机限位用）
*                  光耦导通时 GPIO 为低电平，limit_switch_is_triggered()
*                  已做逻辑反转（低电平 = 触发）
*    @note         非电机限位的功能传感器（PD0~PD3）由 sensor_input 模块管理
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
typedef enum {
    LIMIT_SWITCH_POS_LIMIT1 = 0,     /* PE4: POS 电机限位1（开门） */
    LIMIT_SWITCH_POS_LIMIT2,         /* PE5: POS 电机限位2（关门） */
    LIMIT_SWITCH_JOY_LIMIT1,         /* PC2: JOY 电机限位1 */
    LIMIT_SWITCH_JOY_LIMIT2,         /* PC3: JOY 电机限位2 */
    LIMIT_SWITCH_CHANNEL_MAX
} limit_switch_channel_t;

/* ======== 函数声明 ======== */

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
BaseType_t limit_switch_init(uint16_t debounce_ticks);

/*************************************************************************
*    @brief        轮询更新所有电机限位通道消抖状态
*    @param        None
*    @retval       None
*    @note         应由周期性任务调用（建议 10ms 周期，与 Task_MotorCtrl 一致）
*                  每次调用读取全部 4 路 GPIO 并更新消抖计数器
*                  电平稳定达到 debounce_ticks 次后更新消抖稳态值
*                  无阻塞，仅执行 GPIO 读和计数器运算
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void limit_switch_poll(void);

/*************************************************************************
*    @brief        获取指定电机限位通道的消抖后触发状态
*    @param        channel 电机限位通道
*    @retval       1 = 触发（光耦导通 / 限位到达）
*    @retval       0 = 未触发 或 channel 越界
*    @note         已做逻辑反转：光耦导通时 GPIO 低电平 → 返回 1
*                  依赖 limit_switch_poll() 周期性更新消抖状态
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_is_triggered(limit_switch_channel_t channel);

/*************************************************************************
*    @brief        获取指定电机限位通道的原始 GPIO 电平（无消抖）
*    @param        channel 电机限位通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         直接读取内存缓存的上一次 poll 采样值，不重新读 GPIO
*                  返回前校验 channel 范围，越界返回 0
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_get_raw(limit_switch_channel_t channel);

/*************************************************************************
*    @brief        获取指定电机限位通道的消抖后原始电平
*    @param        channel 电机限位通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         返回消抖后的稳定电平值，未经逻辑反转
*                  与 limit_switch_is_triggered() 的区别：
*                  get_debounced 返回原始电平（0=低），is_triggered 返回逻辑值（1=触发）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t limit_switch_get_debounced(limit_switch_channel_t channel);

/*************************************************************************
*    @brief        复位指定电机限位通道的消抖状态
*    @param        channel 电机限位通道
*    @retval       None
*    @note         重新读取 GPIO 并设为初始消抖稳态，计数器归零
*                  常用于电机启动后重新检测限位（避免残留消抖状态误判）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void limit_switch_reset(limit_switch_channel_t channel);

#ifdef __cplusplus
}
#endif

#endif /* __LIMIT_SWITCH_H__ */
