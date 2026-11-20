#ifndef __PRINTER_DP900_H__
#define __PRINTER_DP900_H__

/*
 * ======== 未启用模块告警 (Q-11, 2026-10-11 标注) ========
 * 本驱动为 DP-EH900 打印机备用实现, **当前 CB2 主工程未启用**:
 *   - 实际在用的打印机驱动是 Drivers/printer_ZDT_X42S.c (热敏打印机, UART3)。
 *   - Build/Listings/CB2.map:2628-2634 显示 printer_cut / printer_feed /
 *     printer_get_state / printer_print_and_feed / printer_stop /
 *     printer_poll_auto_report 均被 linker 裁剪 (未被任何代码引用)。
 *   - 仅 printer_init() 因 main.c:315 调用一次而保留 (main.c 该调用同样待清理)。
 * 后果: 本头文件内的所有宏 (PRINTER_STATUS_TIMEOUT_MS / PRINTER_STATUS_POLL_MS /
 *       PRINTER_FEED_MAX_LINES / PRINTER_DOTS_MAX / PRINTER_CUT_* 等)
 *       **均不影响实机行为**, 按这些参数调参无效。
 * 处理建议: 保留代码不删, 待 PM/Arch 裁定是彻底移除还是继续留作备用。
 * ====================================================
 */

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* 状态查询超时 (ms) */
#define PRINTER_STATUS_TIMEOUT_MS     2000U

/* 状态查询轮询间隔 (ms) */
#define PRINTER_STATUS_POLL_MS        10U

/* 切纸模式 */
#define PRINTER_CUT_FULL              0U   /* 全切 */
#define PRINTER_CUT_PARTIAL           1U   /* 半切 */

/* 进纸行数最大值 */
#define PRINTER_FEED_MAX_LINES        255U

/* 打印并进纸点行最大值 */
#define PRINTER_DOTS_MAX              255U

/* RS-485 通道索引 (用于 rs485_multi 对接) */
#define PRINTER_CH_UART3              0U   /* 当前仅支持 UART3 */

/* 打印机主动上报签名（3 字节） */
#define PRINTER_AUTO_PAPER_OUT        0xEFU  /* 缺纸上报首字节 */
#define PRINTER_AUTO_PAPER_OK         0xFEU  /* 有纸上报首字节 */
#define PRINTER_AUTO_REPORT_TAIL_1    0x23U  /* 上报签名第 2 字节 */
#define PRINTER_AUTO_REPORT_TAIL_0    0x1AU  /* 缺纸签名尾字节 */
#define PRINTER_AUTO_REPORT_TAIL_2    0x12U  /* 有纸签名尾字节 */

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        打印机状态枚举
*    @note         对应 DP-EH900 热敏打印机的工作状态
**************************************************************************
*/
typedef enum {
    PRINTER_STATE_OK        = 0,  /* 正常，可打印 */
    PRINTER_STATE_PAPER_OUT = 1,  /* 缺纸 */
    PRINTER_STATE_PAPER_JAM = 2,  /* 卡纸 */
    PRINTER_STATE_OVERHEAT  = 3,  /* 过热 */
    PRINTER_STATE_OFFLINE   = 4,  /* 离线（通信超时 / 未初始化） */
    PRINTER_STATE_BUSY      = 5   /* 忙碌（正在执行操作） */
} printer_state_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 DP-EH900 热敏打印机模块
*    @param        uart_ch RS-485 通道索引 (当前仅支持 PRINTER_CH_UART3)
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 通道无效
*    @note         记录 RS-485 通道号，复位内部状态
*                  当前通过 bsp_uart3_send/recv 系列 API 操作 UART3
*                  后续 rs485_multi 完成后引入统一收发接口
*                  必须在 bsp_uart3_init() 之后、FreeRTOS 调度器启动后调用
*                  多通道支持预留：新增通道时扩展 PRINTER_CH_xx 宏
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_init(uint8_t uart_ch);

/*************************************************************************
*    @brief        进纸 n 行
*    @param        lines 进纸行数 (1-255)
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令: ESC d n (1B 64 n)
*                  阻塞发送，逐字节轮询 TBE 标志
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_feed(uint8_t lines);

/*************************************************************************
*    @brief        打印并进纸 n 点行
*    @param        dots 点行数 (1-255)
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令: ESC J n (1B 4A n)
*                  打印缓冲区内容并进纸 n 个点行 (1 点行 = 1/8mm)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_print_and_feed(uint8_t dots);

/*************************************************************************
*    @brief        切纸
*    @param        mode 切纸模式: PRINTER_CUT_FULL(0) 全切, PRINTER_CUT_PARTIAL(1) 半切
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效、模式不支持或打印机未初始化
*    @note         对应 ESC/POS 命令: GS V m (1D 56 m)
*                  全切完全切断纸张，半切保留部分连接点便于撕纸
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_cut(uint8_t mode);

/*************************************************************************
*    @brief        查询打印机当前状态
*    @retval       printer_state_t 打印机状态枚举值
*    @note         发送 GS r 1 (1D 72 01) 查询纸张传感器状态
*                  接收 1 字节状态回复，超时 2 秒判定为离线
*                  返回前根据状态字节映射到 printer_state_t:
*                  - 收到有效回复 → 检查缺纸位 → OK 或 PAPER_OUT
*                  - 超时无回复 → OFFLINE
*                  - 未初始化 → OFFLINE
*                  状态查询期间每 10ms 轮询一次环形缓冲区
*                  调用前会清空接收环形缓冲区以丢弃旧数据
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
printer_state_t printer_get_state(void);

/*************************************************************************
*    @brief        扫描环形缓冲区，识别打印机主动上报（无需发送命令）
*    @param        None
*    @retval       PRINTER_STATE_PAPER_OUT 检测到缺纸上报 (EF 23 1A)
*    @retval       PRINTER_STATE_OK        检测到有纸上报 (FE 23 12)
*    @retval       PRINTER_STATE_OFFLINE   未检测到任何上报
*    @note         打印机缺纸时自动每秒上报 EF 23 1A，装纸后上报 FE 23 12（一次）
*                  本函数通过 bsp_uart3_peek_byte 扫描 3 字节签名，
*                  匹配成功后消费对应字节并更新缓存状态，未匹配时不消费数据。
*                  可在主循环或定时任务中高频调用（不产生 RS-485 总线流量）。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
printer_state_t printer_poll_auto_report(void);

/*************************************************************************
*    @brief        紧急停止打印机
*    @param        None
*    @retval       None
*    @note         发送 ESC @ (1B 40) 初始化命令以复位打印机
*                  清空接收环形缓冲区，复位内部状态
*                  用于紧急停止 (0xF0) 或通信失联安全模式
*                  应在 10ms 内完成（满足 50ms 紧急停止约束）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void printer_stop(void);

#ifdef __cplusplus
}
#endif

#endif /* __PRINTER_DP900_H__ */
