/*
 * adc_current.h — 3 路电机电流采样驱动模块
 *
 * 硬件背景 (CB2, 用户确认 2026-06-03):
 *   CB2 使用 3 路 SGM321 运放 (U5:POS / U7:JOY / U9:VIB),
 *   配置为标准同相放大器, Rf=10K (反馈), Rg=1K (到 GND),
 *   增益 = 1 + 10K/1K = 10 (用户确认, 非之前的 11)。
 *   ADC(PA4/PA5/PA6) 读取的是经过 ×10 放大后的 ISEN 电压。
 *
 * 电流换算:
 *   采样电阻 RRS = 10mΩ, 等效采样电阻 = 0.1Ω
 *   零偏校准: 各通道零电流偏置由板端实测确定, 取值以 .c 为准
 *     CH0(POS)=418, CH1(JOY)=415, CH2(VIB)=414
 *   I_mA = ((raw_adc - offset) × 8059 + 500) / 1000
 *   = (raw_adc - offset) × 3300 / (4095 × 0.1)
 *
 * 过流保护:
 *   滑动窗口 (连续 10 次超标 = 100ms), 堵转阈值可运行时配置。
 */

#ifndef __ADC_CURRENT_H__
#define __ADC_CURRENT_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* 默认堵转电流阈值: 0.5A = 500mA (REQ-JZB1-PER-007) */
#define ADC_CURRENT_DEFAULT_STALL_MA   500U

/* 采样通道总数 */
#define ADC_CURRENT_CH_COUNT           3U

/* 过流判定窗口: 连续 10 次超标 = 100ms (10ms/次) */
#define ADC_CURRENT_OVERCURRENT_TICKS  10U

/* 电流均值滤波核大小 (环形缓冲长度) */
#define CURRENT_FILTER_KERNEL          5U

/* ======== 过流保护使能开关 (1=启用保护, 0=关闭) ======== */

/* ZDT CH0 转盘步进电机过流保护总开关
 *   0 = 关闭: 不做阈值比较、不上报异常帧、不执行停机动作,
 *             CH0 相电流采集与 RTT [CURRENT] 诊断日志保持有效
 *   1 = 启用: 恢复原有过流检测 + 异常帧上报 + 停机行为
 *   @note 2026-11-09 用户要求临时关闭以便现场验证, 未走 CHANGE 变更登记流程;
 *         保护关闭期间转盘电流安全仅由 ZDT 驱动器出厂 3000mA 堵转上限
 *         + Clog_Pro 兜底。恢复保护时将本宏改回 1U 即可, 无需改动其它代码。
 */
#define OCP_ENABLE_ZDT_CH0        0U

/* ======== 电机过流保护阈值 (单位: mA) ======== */
#define OCP_THRESHOLD_POS_MA      500U   /* POS定位电机过流阈值，默认500mA */
#define OCP_THRESHOLD_JOY_MA      500U   /* JOY拨杆电机过流阈值，默认500mA */
#define OCP_THRESHOLD_VIB_MA      500U   /* VIB震动电机过流阈值，默认500mA */
#define OCP_THRESHOLD_ZDT_CH1_MA  500U   /* ZDT CH1废针包裹步进电机过流阈值，默认500mA */
#define OCP_THRESHOLD_ZDT_CH0_MA  3000U  /* ZDT CH0转盘步进电机过流阈值，默认3000mA(2026-11-09 由500mA上调); 是否参与判定由 OCP_ENABLE_ZDT_CH0 管控 */

/* ======== 电机过流去抖次数 ======== */
#define OCP_DEBOUNCE_COUNT_DC     1U     /* 直流电机过流去抖次数(adc_current已做滑动窗口，检测到即触发) */
#define OCP_DEBOUNCE_COUNT_ZDT    3U     /* ZDT步进电机过流去抖次数(连续50ms周期超标次数) */

/* ======== 电机过流异常帧通道号编码 ======== */
#define OCP_CHANNEL_POS     0x01U   /* POS定位电机 */
#define OCP_CHANNEL_JOY     0x02U   /* JOY拨杆电机 */
#define OCP_CHANNEL_VIB     0x03U   /* VIB震动电机 */
#define OCP_CHANNEL_ZDT_CH1 0x04U   /* ZDT CH1废针包裹电机 */
#define OCP_CHANNEL_ZDT_CH0 0x05U   /* ZDT CH0转盘步进电机 */

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        电流采样通道枚举
*    @note         POS = PA4 (ADC01 CH4) 定位电机电流
*                  JOY = PA5 (ADC01 CH5) 针迹电机电流
*                  VIB = PA6 (ADC01 CH6) 振动电机电流
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
typedef enum {
    ADC_CURRENT_CH_POS = 0,     /* POS 定位电机电流 (PA4/ADC01_CH4) */
    ADC_CURRENT_CH_JOY = 1,     /* JOY 针迹电机电流 (PA5/ADC01_CH5) */
    ADC_CURRENT_CH_VIB = 2      /* VIB 振动电机电流 (PA6/ADC01_CH6) */
} adc_current_channel_t;

/* ======== 函数声明 ======== */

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
BaseType_t adc_current_init(uint16_t stall_threshold_ma);

/*************************************************************************
*    @brief        读取指定通道电流值 (mA), 含零偏校准
*    @param        channel 电流通道: ADC_CURRENT_CH_POS/ADC_CURRENT_CH_JOY/ADC_CURRENT_CH_VIB
*    @retval       电流值 (mA), 越界通道返回 0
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
uint16_t adc_current_read(adc_current_channel_t channel);

/*************************************************************************
*    @brief        判断指定通道是否已触发过流
*    @param        channel 电流通道
*    @retval       1 = 已触发过流 (连续 100ms 超标)
*    @retval       0 = 未过流 或 channel 越界
*    @note         过流标志一旦置位后锁存, 不随电流回落自动清除
*                  需调用 adc_current_clear_overcurrent() 手动清除
*                  (通常由电机控制层在停止/重新启动电机后调用)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t adc_current_is_overcurrent(adc_current_channel_t channel);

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
void adc_current_set_stall_threshold(uint16_t threshold_ma);

/*************************************************************************
*    @brief        清除指定通道的过流标志和计数器
*    @param        channel 电流通道
*    @retval       None
*    @note         通常在电机停止/重新启动后调用, 重新使能过流检测
*                 越界通道不做任何操作
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void adc_current_clear_overcurrent(adc_current_channel_t channel);

#ifdef __cplusplus
}
#endif

#endif /* __ADC_CURRENT_H__ */
