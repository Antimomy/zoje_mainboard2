/*************************************************************************
*    @file        printer_common.h
*    @brief       打印机模块公共接口 -- 暂停标志访问封装
*    @note        提供 printer_pause_set/get/is_requested 访问函数，
 *                 供打印驱动及打印任务共享暂停状态。
*    @author      Antimomy
*    @date        2026/06/16
**************************************************************************
*/

#ifndef __PRINTER_COMMON_H__
#define __PRINTER_COMMON_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*************************************************************************
*    @brief        设置打印机暂停/继续状态
*    @param        pause   0=继续, 非0=暂停
*    @note         段间检查暂停标志的模块应调用此函数而非直接访问全局变量。
*                  已发送到打印机缓冲区的数据无法撤回。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
void printer_pause_set(uint8_t pause);

/*************************************************************************
*    @brief        获取当前暂停标志值
*    @param        None
*    @retval       0  继续状态
*    @retval       非0 暂停状态
*    @note         替代跨模块 direct extern 引用。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
uint8_t printer_pause_get(void);

/*************************************************************************
*    @brief        查询是否请求暂停
*    @param        None
*    @retval       true  暂停请求中
*    @retval       false 未暂停（继续）
*    @note         语义化包装，段间检查用。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
bool printer_pause_is_requested(void);

#ifdef __cplusplus
}
#endif

#endif /* __PRINTER_COMMON_H__ */
