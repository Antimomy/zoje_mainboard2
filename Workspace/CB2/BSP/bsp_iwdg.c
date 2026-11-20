#include "bsp_iwdg.h"

#include "bsp_rtt_log.h"
#include "gd32f30x.h"

/* ======== 常量定义 ======== */

/* IWDG 超时配置: 预分频 64, 重载 937, 超时 ≈ 1.50s */
#define BSP_IWDG_PRESCALER    FWDGT_PSC_DIV64
#define BSP_IWDG_RELOAD       937U

/* ======== 公有函数实现 ======== */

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
void bsp_iwdg_init(void)
{
    /* 使能 LSI 时钟（IWDG 使用独立 LSI 40KHz） */
    rcu_osci_on(RCU_IRC40K);

    /* 等待 LSI 稳定 */
    while (RESET == rcu_flag_get(RCU_FLAG_IRC40KSTB)) {
    }

    /* 使能 FWDGT 写访问 */
    fwdgt_write_enable();

    /* 配置 IWDG 预分频器 */
    fwdgt_prescaler_value_config((uint16_t)BSP_IWDG_PRESCALER);

    /* 配置 IWDG 重载值 */
    fwdgt_reload_value_config((uint16_t)BSP_IWDG_RELOAD);

    /* 重载计数器 */
    fwdgt_counter_reload();

    /* 使能 IWDG */
    fwdgt_enable();
}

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
void bsp_iwdg_feed(void)
{
    /* 直接写 IWDG 密钥寄存器重载计数器 */
    FWDGT_CTL = 0xAAAAU;
}

/*************************************************************************
*    @brief        检查上次复位的复位源并打印
**************************************************************************
*/
void bsp_iwdg_print_reset_source(void)
{
    uint32_t rst_sck = RCU_RSTSCK;

    LOG_INFO("[RST-SRC] RCU_RSTSCK=0x%08X", (unsigned int)rst_sck);

    if ((rst_sck & RCU_RSTSCK_FWDGTRSTF) != 0U) {
        LOG_INFO("[RST-SRC] *** IWDG reset ***");
    }
    if ((rst_sck & RCU_RSTSCK_WWDGTRSTF) != 0U) {
        LOG_INFO("[RST-SRC] *** WWDGT reset ***");
    }
    if ((rst_sck & RCU_RSTSCK_EPRSTF) != 0U) {
        LOG_INFO("[RST-SRC] External NRST pin reset");
    }
    if ((rst_sck & RCU_RSTSCK_PORRSTF) != 0U) {
        LOG_INFO("[RST-SRC] Power-on reset (POR)");
    }
    if ((rst_sck & RCU_RSTSCK_SWRSTF) != 0U) {
        LOG_INFO("[RST-SRC] Software reset");
    }
    if ((rst_sck & RCU_RSTSCK_LPRSTF) != 0U) {
        LOG_INFO("[RST-SRC] Low-power reset");
    }

    /* clear all reset flags */
    RCU_RSTSCK |= RCU_RSTSCK_RSTFC;
}
