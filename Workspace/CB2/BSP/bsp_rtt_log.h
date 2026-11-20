/*************************************************************************
*    @file        bsp_rtt_log.h
*    @brief       CB2 固件 RTT 实时日志宏封装
*    @note        基于 SEGGER RTT 通道 0 输出，提供 LOG_INFO / LOG_WARN / LOG_ERROR
*                三个级别的日志宏。
*                使用方法：
*                #include "bsp_rtt_log.h"
*                LOG_INFO("System Clock: %d MHz", SystemCoreClock / 1000000);
*                LOG_ERROR("UART init failed");
*    @author      Antimomy
*    @date        2026/06/01
**************************************************************************
*/

#ifndef BSP_RTT_LOG_H
#define BSP_RTT_LOG_H

#include "SEGGER_RTT.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 日志宏 ======== */

/**
 * 信息级别日志
 * 用于启动通知、模块初始化完成、状态变更等常规信息
 */
#define LOG_INFO(fmt, ...)    SEGGER_RTT_printf(0, "[INFO] " fmt "\n", ##__VA_ARGS__)

/**
 * 警告级别日志
 * 用于可恢复的异常、参数越界、重试操作等
 */
#define LOG_WARN(fmt, ...)    SEGGER_RTT_printf(0, "[WARN] " fmt "\n", ##__VA_ARGS__)

/**
 * 错误级别日志
 * 用于初始化失败、通信超时、硬件故障等严重异常
 */
#define LOG_ERROR(fmt, ...)   SEGGER_RTT_printf(0, "[ERROR] " fmt "\n", ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* BSP_RTT_LOG_H */
