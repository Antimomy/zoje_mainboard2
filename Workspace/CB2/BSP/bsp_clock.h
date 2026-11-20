#ifndef __BSP_CLOCK_H__
#define __BSP_CLOCK_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化系统时钟
*    @param        None
*    @retval       None
*    @note         配置：HXTAL 8MHz -> PLL x15 -> SYSCLK=120MHz
*                   APB1=60MHz, APB2=120MHz
*                   使能 GPIOA~G, USART0/1/2, UART3, ADC01, TIMER 时钟
*                   必须在所有外设操作之前调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_clock_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_CLOCK_H__ */
