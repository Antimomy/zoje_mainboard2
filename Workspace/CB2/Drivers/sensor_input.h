#ifndef __SENSOR_INPUT_H__
#define __SENSOR_INPUT_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* 默认消抖轮询次数：2 次 x 10ms 轮询周期 = 20ms 消抖 */
#define SENSOR_INPUT_DEFAULT_DEBOUNCE_TICKS  2U

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        功能传感器通道枚举
*    @note         共 4 路光耦隔离输入（功能传感器用，不含电机限位）
*                  光耦导通时 GPIO 为低电平，sensor_input_is_triggered()
*                  已做逻辑反转（低电平 = 触发）
*    @note         电机限位通道（PE4/PE5/PC2/PC3）由 limit_switch 模块管理
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
typedef enum {
    SENSOR_INPUT_TT_DET     = 0,  /* PD0: 探针位置检测 */
    SENSOR_INPUT_BOX_DET,         /* PD1: 盒子位置检测 */
    SENSOR_INPUT_BOX_ZERO,        /* PD2: 盒子零点检测 */
    SENSOR_INPUT_NEEDLE_DET,      /* PD3: 落针检测 */
    SENSOR_INPUT_CHANNEL_MAX
} sensor_input_channel_t;

/* ======== 函数声明 ======== */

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
BaseType_t sensor_input_init(uint16_t debounce_ticks);

/*************************************************************************
*    @brief        轮询更新所有传感器通道消抖状态
*    @param        None
*    @retval       None
*    @note         应由周期性任务调用（建议 10ms 周期，与 Task_Sensor 一致）
*                  每次调用读取全部 4 路 GPIO 并更新消抖计数器
*                  电平稳定达到 debounce_ticks 次后更新消抖稳态值
*                  无阻塞，仅执行 GPIO 读和计数器运算
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void sensor_input_poll(void);

/*************************************************************************
*    @brief        获取指定传感器通道的消抖后触发状态
*    @param        channel 传感器通道
*    @retval       1 = 触发（光耦导通 / 传感器检测到目标）
*    @retval       0 = 未触发 或 channel 越界
*    @note         已做逻辑反转：光耦导通时 GPIO 低电平 → 返回 1
*                  依赖 sensor_input_poll() 周期性更新消抖状态
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_is_triggered(sensor_input_channel_t channel);

/*************************************************************************
*    @brief        获取指定传感器通道的原始 GPIO 电平（无消抖）
*    @param        channel 传感器通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         直接读取内存缓存的上一次 poll 采样值，不重新读 GPIO
*                  返回前校验 channel 范围，越界返回 0
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_get_raw(sensor_input_channel_t channel);

/*************************************************************************
*    @brief        获取指定传感器通道的消抖后原始电平
*    @param        channel 传感器通道
*    @retval       GPIO 电平值（0 = 低电平, 1 = 高电平）
*    @note         返回消抖后的稳定电平值，未经逻辑反转
*                  与 sensor_input_is_triggered() 的区别：
*                  get_debounced 返回原始电平（0=低），is_triggered 返回逻辑值（1=触发）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t sensor_input_get_debounced(sensor_input_channel_t channel);

/*************************************************************************
*    @brief        复位指定传感器通道的消抖状态
*    @param        channel 传感器通道
*    @retval       None
*    @note         重新读取 GPIO 并设为初始消抖稳态，计数器归零
*                  常用于自治流程启动后重新检测传感器（避免残留消抖状态误判）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void sensor_input_reset(sensor_input_channel_t channel);

/* ======== 盒传感器下降沿计数接口 ======== */

/*************************************************************************
*    @brief        盒传感器事件处理 (task_sensor 10ms 周期调用)
*    @param        None
*    @retval       None
*    @note         基于消抖结果检测 PD2 零位；PD1 盒边沿来自 EXTI1 下降沿累计数，
*                  在任务上下文更新兼容计数与日志。
*                  盒数口径 34 盒；计数自由累加，仅 PD2 首次触发时清零。
*                  调用前需确保 sensor_input_poll() 已执行。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void sensor_input_process_box(void);

/*************************************************************************
*    @brief        获取当前盒计数
*    @param        None
*    @retval       盒边沿计数 (0=零位; 共 34 盒; 计数沿 = 进入感应区(触发);
*                  自由累加，仅 PD2 首次触发时清零)
*    @note         None
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
uint8_t sensor_input_get_box_count(void);

/*************************************************************************
*    @brief        获取零位已找到标志
*    @param        None
*    @retval       1=已找到零位, 0=未找到
*    @note         None
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
uint8_t sensor_input_get_box_zero_found(void);

/*************************************************************************
*    @brief        重置盒计数状态 (rotary_goto 启动时调用)
*    @param        None
*    @retval       None
*    @note         清零 zero_found 和 box_count。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void sensor_input_reset_box_state(void);

#ifdef __cplusplus
}
#endif

#endif /* __SENSOR_INPUT_H__ */
