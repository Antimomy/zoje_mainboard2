/*!
    \file    gd32f30x_it.c
    \brief   interrupt service routines

   \version 2024-12-20, V3.0.1, firmware for GD32F30x
*/

/*
    Copyright (c) 2024, GigaDevice Semiconductor Inc.

    Redistribution and use in source and binary forms, with or without modification, 
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this 
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice, 
       this list of conditions and the following disclaimer in the documentation 
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors 
       may be used to endorse or promote products derived from this software without 
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" 
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED 
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, 
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT 
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR 
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, 
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) 
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY 
OF SUCH DAMAGE.
*/

#include "gd32f30x_it.h"

#include "SEGGER_RTT.h"

/* ======== 宏定义 -- Fault 异常寄存器地址 ======== */

/* Cortex-M4 System Control Block (SCB) 寄存器 */
#define SCB_CFSR    (*(volatile uint32_t *)0xE000ED28U)  /* 可配置故障状态寄存器 */
#define SCB_HFSR    (*(volatile uint32_t *)0xE000ED2CU)  /* HardFault 状态寄存器 */
#define SCB_MMFAR   (*(volatile uint32_t *)0xE000ED34U)  /* MemManage 故障地址寄存器 */
#define SCB_BFAR    (*(volatile uint32_t *)0xE000ED38U)  /* BusFault 地址寄存器 */

/* 子状态寄存器字段 (CFSR 内部的 MFSR/BFSR/UFSR) */
#define SCB_CFSR_MFSR   (SCB_CFSR & 0xFFU)               /* MemManage 故障 */
#define SCB_CFSR_BFSR   ((SCB_CFSR >> 8) & 0xFFU)        /* BusFault */
#define SCB_CFSR_UFSR   ((SCB_CFSR >> 16) & 0xFFFFU)     /* UsageFault */

/* HFSR 字段 */
#define SCB_HFSR_VECTTBL (1U << 1)   /* 向量表总线故障 */
#define SCB_HFSR_FORCED  (1U << 30)  /* 已升级为 HardFault */

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        故障处理器通用 RTT 日志输出
*    @param        name   故障名称字符串
*    @param        forced 是否为已升级 HardFault (1=是, 0=否)
*    @retval       None
*    @note         读取 SCB 故障寄存器并通过 RTT 通道 0 输出诊断信息。
*                 使用 SEGGER_RTT_printf 直接输出（纯内存写入，无阻塞）。
*                 进入此函数时中断已关闭，输出后进入死循环等待 IWDG 复位。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
static void fault_handler_log(const char *name, uint8_t forced);

/*************************************************************************
*    @brief        故障处理器通用死循环
*    @param        None
*    @retval       None (永不返回)
*    @note         中断关闭状态下死循环。IWDG 独立于 CPU，约 1.5s 后硬复位。
*                 不可调用 LOG_INFO/WARN/ERROR 等可能依赖 FreeRTOS 的宏。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
static void fault_handler_trap(void);

/* ======== 公有函数实现 ======== */

/*!
    \brief      this function handles NMI exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void NMI_Handler(void)
{
}

/*!
    \brief      this function handles HardFault exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void HardFault_Handler(void)
{
    uint32_t hfsr;
    uint8_t  forced;

    hfsr   = SCB_HFSR;
    forced = (hfsr & SCB_HFSR_FORCED) ? 1U : 0U;

    fault_handler_log("HardFault", forced);
    fault_handler_trap();
}

/*!
    \brief      this function handles MemManage exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void MemManage_Handler(void)
{
    fault_handler_log("MemManage", 0U);
    fault_handler_trap();
}

/*!
    \brief      this function handles BusFault exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void BusFault_Handler(void)
{
    fault_handler_log("BusFault", 0U);
    fault_handler_trap();
}

/*!
    \brief      this function handles UsageFault exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void UsageFault_Handler(void)
{
    fault_handler_log("UsageFault", 0U);
    fault_handler_trap();
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        故障处理器通用 RTT 日志输出
**************************************************************************
*/
static void fault_handler_log(const char *name, uint8_t forced)
{
    uint32_t cfsr;
    uint32_t hfsr;
    uint32_t mfsr;
    uint32_t bfsr;
    uint32_t ufsr;
    uint32_t mmfar;
    uint32_t bfar;
    uint32_t stacked_pc;
    uint32_t stacked_lr;

    /* 读取所有故障状态寄存器 */
    cfsr  = SCB_CFSR;
    hfsr  = SCB_HFSR;
    mfsr  = SCB_CFSR_MFSR;
    bfsr  = SCB_CFSR_BFSR;
    ufsr  = SCB_CFSR_UFSR;
    mmfar = SCB_MMFAR;
    bfar  = SCB_BFAR;

    /* 从栈帧提取 PC 和 LR (异常进入时 CPU 自动压栈的 8 字) */
    stacked_pc = ((uint32_t *)__get_MSP())[6];
    stacked_lr = ((uint32_t *)__get_MSP())[5];

    /* 通过 RTT 通道 0 输出故障诊断信息
     * SEGGER_RTT_printf 内部纯内存写入，不依赖堆/标准库/中断，
     * 可在故障 ISR 上下文中安全调用 */
    SEGGER_RTT_printf(0,
        "[FAULT] %s%s HFSR=0x%08X CFSR=0x%08X "
        "MFSR=0x%02X BFSR=0x%02X UFSR=0x%04X "
        "MMFAR=0x%08X BFAR=0x%08X PC=0x%08X LR=0x%08X\n",
        name,
        (forced != 0U) ? "(FORCED)" : "",
        (unsigned int)hfsr,
        (unsigned int)cfsr,
        (unsigned int)mfsr,
        (unsigned int)bfsr,
        (unsigned int)ufsr,
        (unsigned int)mmfar,
        (unsigned int)bfar,
        (unsigned int)stacked_pc,
        (unsigned int)stacked_lr);
}

/*************************************************************************
*    @brief        故障处理器通用死循环 + 系统复位
**************************************************************************
*/
static void fault_handler_trap(void)
{
    /*
     * 短暂延时让 SEGGER RTT 缓冲区内容有机会被 J-Link 读取输出。
     * 使用纯寄存器操作，不依赖任何外设时钟或中断。
     * 1000000 次 __NOP() 约 1ms @ 120MHz (Cortex-M4 平均 1 cycle/NOP ~0.008us)
     * 实际约 0.25M NOP/ms 含循环开销，此处取值偏保守。
     */
    for (volatile uint32_t i = 0U; i < 1000000U; i++) {
        __NOP();
    }

    /*
     * 触发 NVIC 系统复位，不等 IWDG (1.5s)。
     * 注意: NVIC_SystemReset() 在 CMSIS 中实现为写 AIRCR.SYSRESETREQ，
     * 需要系统总线正常工作。若总线故障导致此调用不生效，
     * 后续的 while(1) 死循环 + IWDG 后备复位依然有效。
     */
    NVIC_SystemReset();

    /* 安全兜底 -- 复位失败则死循环等 IWDG */
    while (1) {
    }
}

///*!
//    \brief      this function handles SVC exception
//    \param[in]  none
//    \param[out] none
//    \retval     none
//*/
//void SVC_Handler(void)
//{
//}

/*!
    \brief      this function handles DebugMon exception
    \param[in]  none
    \param[out] none
    \retval     none
*/
void DebugMon_Handler(void)
{
}

///*!
//    \brief      this function handles PendSV exception
//    \param[in]  none
//    \param[out] none
//    \retval     none
//*/
//void PendSV_Handler(void)
//{
//}

///*!
//    \brief      this function handles SysTick exception
//    \param[in]  none
//    \param[out] none
//    \retval     none
//*/
//void SysTick_Handler(void)
//{
//}
