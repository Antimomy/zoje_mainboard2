#ifndef __BSP_EXTI_H__
#define __BSP_EXTI_H__

#define BSP_EXTI_BOX_PAIR_WINDOW_MS       100U

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 全局变量声明 ======== */

/** PD3 EXTI Line 3 待处理下降沿数量，由 ISR 累加，自治任务批量消费 */
extern volatile uint16_t g_needle_det_irq_count;

/** PE4 EXTI Line 4 下降沿中断标志 -- POS 限位1 (开门限位) */
extern volatile uint8_t g_limit_pos1_irq_flag;

/** PE5 EXTI Line 5 下降沿中断标志 -- POS 限位2 (关门限位) */
extern volatile uint8_t g_limit_pos2_irq_flag;

/** PC3 EXTI Line 3 下降沿中断标志（与 PD3 共用 EXTI3）-- JOY 限位2 (反转限位) */
extern volatile uint8_t g_limit_joy2_irq_flag;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 PD3 EXTI Line 3 下降沿中断
*    @param        None
*    @retval       None
*    @note         配置 PD3 为浮空输入，连接到 EXTI Line 3，下降沿触发。
*                  中断优先级 NVIC pri=5, sub=0 (PRE4_SUB0 分组下 NVIC=0x50)。
*                  中断不调用任何 FreeRTOS API，仅累加 g_needle_det_irq_count。
*                  必须在 bsp_gpio_init() 之后调用。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
void bsp_exti_needle_det_init(void);

/*************************************************************************
*    @brief        初始化限位开关 EXTI 中断（PE4/PE5/PC3）
*    @param        None
*    @retval       None
*    @note         配置 PE4→EXTI4, PE5→EXTI5, PC3→EXTI3（与PD3共用）。
*                  PC2/Joy LIMIT1 由轮询检测；PD1/PD2 的 EXTI1/2 由
*                  bsp_exti_box_sensor_init() 固定配置。NVIC pri=5, sub=0。
*                  必须在 bsp_gpio_init() 之后调用。
*    @author       Code Agent
*    @date         2026/07/10
**************************************************************************
*/
void bsp_exti_limits_init(void);

/*************************************************************************
*    @brief        初始化 PD1/PD2 盒传感器下降沿 EXTI 与 DWT 微秒时基
*    @param        None
*    @retval       1 = 初始化成功，0 = DWT 周期计数器不可用
*    @note         PD1 固定映射 EXTI1，PD2 固定映射 EXTI2；PC2 不再使用 EXTI2，
*                  JOY 限位1继续由 10 ms 电平轮询检测。DWT CYCCNT 以 SystemCoreClock
*                  计数，供硬件边沿时间戳使用；调用必须在 bsp_clock_init() 后。
**************************************************************************
*/
uint8_t bsp_exti_box_sensor_init(void);

/*************************************************************************
*    @brief        读取 PD1 EXTI 位置下降沿累计数
*    @param        None
*    @retval       32 位 PD1 EXTI 事件累计数
*    @note         仅由 EXTI1 pending 清除后累加；不受回零捕获 arm/disarm 或 PD2 事件清理影响。
*                  ISR不再读取GPIO电平确认，短脉冲也会计入。计数自然回绕。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
uint32_t bsp_exti_box_position_edge_total_get(void);

/*************************************************************************
*    @brief        清空并启用 PD1/PD2 双传感器捕获
*    @param        None
*    @retval       1 = 捕获已启用，0 = DWT未就绪
*    @note         记录 arm 时原始电平；若一路已低则作为窗口首个候选，
*                  后续由下降沿或轮询低电平锁存另一传感器，100ms内配对。
**************************************************************************
*/
uint8_t bsp_exti_box_home_pair_arm(void);

/*************************************************************************
*    @brief        轮询锁存 PD1/PD2 原始低电平并取走配对结果
*    @param        None
*    @retval       1 = 捕获到配对，0 = 尚无配对
*    @note         EXTI边沿和轮询检测到的高到低变化共用100ms窗口；超时候选会被清除。
**************************************************************************
*/
uint8_t bsp_exti_box_home_pair_take(void);

/*************************************************************************
*    @brief        关闭并清除 PD1/PD2 双传感器窗口捕获
*    @param        None
*    @retval       None
*    @note         所有业务回零退出路径都应调用。
**************************************************************************
*/
void bsp_exti_box_home_pair_disarm(void);

/*************************************************************************
*    @brief        清除待处理的普通 PD2 零位下降沿事件
*    @param        None
*    @retval       None
*    @note         普通回零开始前调用，避免复用此前的旧沿。
**************************************************************************
*/
void bsp_exti_box_zero_event_clear(void);

/*************************************************************************
*    @brief        取走普通回零的 PD2 下降沿事件
*    @param        None
*    @retval       1 = 新 PD2 下降沿，0 = 无事件
*    @note         双传感器配对模式独立，不通过本接口报告事件。
**************************************************************************
*/
uint8_t bsp_exti_box_zero_event_take(void);

/* ======== 回零判定诊断事件（ISR更新快照，任务上下文消费） ======== */
typedef enum {
    BSP_EXTI_BOX_HOME_DIAG_ARM_BASELINE = 0,
    BSP_EXTI_BOX_HOME_DIAG_FIRST_ACTIVE,
    BSP_EXTI_BOX_HOME_DIAG_PAIR_PASS,
    BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_REPLACED,
    BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_EXPIRED,
    BSP_EXTI_BOX_HOME_DIAG_PD2_ZERO_EDGE
} bsp_exti_box_home_diag_type_t;

typedef struct {
    uint8_t type;
    uint8_t first_sensor;
    uint8_t second_sensor;
    uint8_t reserved;
    uint32_t first_cycles;
    uint32_t second_cycles;
} bsp_exti_box_home_diag_event_t;

/* ARM_BASELINE 事件字段：first_sensor=arm时PD1原始值，second_sensor=PD2原始值，
 * second_cycles=初始低电平候选编号（0=无，1=PD1，2=PD2）。 */

/*************************************************************************
*    @brief        读取并清除回零判定诊断快照
*    @param        event  事件输出
*    @param        dropped_count 自上次读取后被新诊断快照覆盖的事件数
*    @retval       1 = 返回快照，2 = 仅返回覆盖计数，0 = 无新诊断
*    @note         仅任务上下文调用；单条固定快照，不动态分配；ISR不执行日志或IO。
**************************************************************************
*/
uint8_t bsp_exti_box_home_diag_take(bsp_exti_box_home_diag_event_t *event,
                                    uint16_t *dropped_count);

/*************************************************************************
*    @brief        把 EXTI4 端口源切到 PD4（黑块检测）
*    @param        None
*    @retval       None
*    @note         CHG-051。PD4 配内部上拉，下降沿触发，NVIC pri=5 sub=0。
*                  执行后 PE4 仍可读电平，但不再触发 EXTI4 中断。
*                  禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_switch_to_pd4(void);

/*************************************************************************
*    @brief        把 EXTI4 端口源切回 PE4（POS 限位1）
*    @param        None
*    @retval       None
*    @note         CHG-051。逐字还原 PE4 为浮空输入（与 bsp_exti_limits_init 一致）。
*                  任何离开黑块模式的出口都必须调用。
*                  禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_switch_to_pe4(void);

/*************************************************************************
*    @brief        取走最近一次完整黑块窗口宽度（任务上下文）
*    @param        width_ms 输出：窗口宽度，单位 ms（可为 NULL，仅清槽）
*    @retval       1 = 取到新窗口
*    @retval       0 = 无新窗口
*    @note         CHG-051 §4.2 D-2。宽度由 EXTI4 ISR 在 PD4 上升沿测量
*                  （1 tick = 1 ms），任务侧取走即清槽。
*                  宽度 0 是合法值，不得当「无窗口」处理。
*                  禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
uint8_t bsp_exti_black_mark_take_window(uint16_t *width_ms);

/*************************************************************************
*    @brief        清空黑块测量的时间戳与宽度槽（任务上下文）
*    @param        None
*    @retval       None
*    @note         CHG-051 §4.4 出口纪律。禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_black_mark_clear(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_EXTI_H__ */
