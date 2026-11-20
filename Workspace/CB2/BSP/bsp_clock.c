#include "bsp_clock.h"

#include "gd32f30x.h"
#include "bsp_rtt_log.h"

/*************************************************************************
*    @brief        初始化系统时钟
*    @param        None
*    @retval       None
*    @note         配置：HXTAL 8MHz -> PLL x15 -> SYSCLK=120MHz
*                  APB1=60MHz, APB2=120MHz
*                  使能 GPIOA~G, USART0/1/2, UART3, ADC01, TIMER 时钟
*                  必须在所有外设操作之前调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void bsp_clock_init(void)
{
    /* 使能 HXTAL 8MHz 外部晶振 */
    rcu_osci_on(RCU_HXTAL);
    if (SUCCESS == rcu_osci_stab_wait(RCU_HXTAL)) {
        /* HXTAL 稳定后才配置 PLL */
    }

    /* PLL 配置：HXTAL 8MHz x 15 = 120MHz */
    rcu_pll_config(RCU_PLLSRC_HXTAL_IRC48M, RCU_PLL_MUL15);
    rcu_osci_on(RCU_PLL_CK);
    if (SUCCESS == rcu_osci_stab_wait(RCU_PLL_CK)) {
        /* PLL 锁定后才切换系统时钟 */
    }

    /* 系统时钟切换到 PLL */
    rcu_system_clock_source_config(RCU_CKSYSSRC_PLL);

    /* AHB = SYSCLK / 1 = 120MHz */
    rcu_ahb_clock_config(RCU_AHB_CKSYS_DIV1);

    /* APB1 = AHB / 2 = 60MHz */
    rcu_apb1_clock_config(RCU_APB1_CKAHB_DIV2);

    /* APB2 = AHB / 1 = 120MHz */
    rcu_apb2_clock_config(RCU_APB2_CKAHB_DIV1);

    /* 更新全局时钟频率变量（FreeRTOS 使用） */
    SystemCoreClockUpdate();

    /* ======== 外设时钟使能 ======== */

    /* GPIO 端口时钟 (APB2) */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_GPIOE);

    /* USART 时钟 */
    rcu_periph_clock_enable(RCU_USART0);   /* APB2: ZDT 转盘步进电机 RS-485 */
    rcu_periph_clock_enable(RCU_USART1);   /* APB1: ZDT 废针包裹电机 RS-485 */
    rcu_periph_clock_enable(RCU_USART2);   /* APB1: CB1 主通信 RS-485 */
    rcu_periph_clock_enable(RCU_UART3);    /* APB1: DP-EH900 打印机 RS-485 */

    /* ADC 时钟 */
    rcu_periph_clock_enable(RCU_ADC0);     /* APB2: ADC01 3路电流采样 */

    /* 定时器时钟 */
    rcu_periph_clock_enable(RCU_TIMER0);   /* APB2: 通用定时器 */

    /* 时钟初始化完成，输出系统频率 */
    LOG_INFO("System Clock: %d MHz", (int)(SystemCoreClock / 1000000U));
}
