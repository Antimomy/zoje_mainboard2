#ifndef __BSP_IWDG_H__
#define __BSP_IWDG_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化独立看门狗
*    @param        None
*    @retval       None
*    @note         IWDG 超时约 1.5s
*                  LSI 40KHz, 预分频 64, 重载值 937
*                  超时计算: (1/40000) * 64 * 937 ≈ 1.50s
*                  必须在 bsp_clock_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_iwdg_init(void);

/*************************************************************************
*    @brief        喂狗 -- 重载 IWDG 计数器
*    @param        None
*    @retval       None
*    @note         由 FreeRTOS 空闲任务钩子周期性调用
*                  调用间隔必须小于 IWDG 超时时间 (1.5s)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_iwdg_feed(void);

/*************************************************************************
*    @brief        检查上次复位的复位源并打印
*    @param        None
*    @retval       None
*    @note         在 boot 早期调用（RTT 初始化之后即可）。
*                 读取 RCU_RSTSCK 寄存器判断复位源，
*                 打印后清除复位标志，避免下次误判。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void bsp_iwdg_print_reset_source(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_IWDG_H__ */
