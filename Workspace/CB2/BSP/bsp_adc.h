#ifndef __BSP_ADC_H__
#define __BSP_ADC_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 -- ADC 逻辑通道索引 ======== */

#define BSP_ADC_CH_POS      0U   /* PA4: ADC01 CH4, POS 定位电机电流采样 */
#define BSP_ADC_CH_JOY      1U   /* PA5: ADC01 CH5, JOY 针迹电机电流采样 */
#define BSP_ADC_CH_VIB      2U   /* PA6: ADC01 CH6, VIB 振动电机电流采样 */

#define BSP_ADC_CH_COUNT    3U   /* 采样通道总数 */

/* ======== 函数声明 ======== */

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
*                  注意: 连续模式已禁用, 仅由 TIMER2 TRGO 触发单次扫描,
*                  避免与 USART2 DMA 的总线竞争
*                  必须在 bsp_clock_init() 之后, FreeRTOS 启动之前调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t bsp_adc_init(void);

/*************************************************************************
*    @brief        启动 ADC 连续采样
*    @param        None
*    @retval       None
*    @note         使能 TIMER2, 启动周期性 ADC 触发
*                  DMA 循环模式自动更新 g_adc_values[] 数组
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_adc_start(void);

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
void bsp_adc_stop(void);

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
uint16_t bsp_adc_get_value(uint8_t channel);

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
void bsp_adc_dump_raw(uint16_t *buf_ch0, uint16_t *buf_ch1, uint16_t *buf_ch2);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ADC_H__ */
