#ifndef __PRINTER_ZDT_X42S_H__
#define __PRINTER_ZDT_X42S_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* 默认打印机 RS-485 设备地址（多机通信预留） */
#define ZDT_X42S_ADDR1 0x01U
#define ZDT_X42S_ADDR2 0x02U

/* 电机方向位（预留，适配不同机械安装方向） */
#define ZDT_X42S_DIR_CW  0U
#define ZDT_X42S_DIR_CCW 1U

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 ZDT_X42S 热敏打印机 UART 通信接口
*    @param        None
*    @retval       None
*    @note         通过 bsp_uart3_init() 配置 UART3 (9600-8-N-1, RS-485 Ch3)
*                  必须在 bsp_clock_init() 之后、FreeRTOS 调度器启动后调用
*                  与 DP-EH900 共享同一 UART3 物理链路，不可同时初始化两个驱动
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
void printer_uart_init(void);

/*************************************************************************
*    @brief        打印居中黑色矩形（GS v 0 光栅位图模式）
*    @param        rect_width    矩形宽度（点），必须为 8 的倍数
*    @param        rect_height   矩形高度（点）
*    @param        rect_segments 分段数（将高度均分发送，余数分配到前几段）
*    @retval       true  命令序列发送成功
*    @retval       false 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令:
*                  US w 0 开串口 → ESC a 1 居中 → GS v 0 光栅位图
*                  每行 byte = width/8，全部字节填充 0xFF（全黑）
*                  逐行发送，行间 1s 延迟（10×100ms 喂狗），
*                  行间检查暂停标志。宽度字节数不得超过 48。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool PRINTER_ZDT_X42S_PrintBlackRect(uint16_t rect_width,
                                      uint16_t rect_height,
                                      uint16_t rect_segments);

bool PRINTER_ZDT_X42S_PrintBlackRectRows(uint16_t rect_width,
                                          uint16_t rect_height,
                                          uint16_t start_row,
                                          uint16_t end_row);

/*************************************************************************
*    @brief        把一个小尺寸实心黑块铺进整纸宽光栅打印
*    @param        width_dots   黑块宽度（dot），1 ~ 384
*    @param        height_rows  黑块高度（行 = dot），1 ~ 64
*    @param        right_margin_dots  黑块右边缘到纸张右边缘的点数
*    @retval       true  命令序列发送成功
*    @retval       false 参数无效
*    @note         CHG-050 新增，供 0x12 包针版面打印指定右边距的小黑块。
*                  与 PrintBlackRectRows 的差别：不把高度抬到 64；光栅宽度
*                  固定为整纸宽 384 dot(48B)，因为 GS v 0 的 xL/xH 单位是
*                  字节，10 dot 无法直接表达，只能铺进整纸宽光栅再靠位图
*                  内容决定落点；不发 ESC a n，落点不依赖其 n 取值语义。
*                  按整纸宽坐标放置黑块，支持精确设置右边距。
*                  逐行 abort 判据 + 喂狗 + 暂停等待 + 行间 60 ms。
*    @author       Antimomy
*    @date         2026/11/11
**************************************************************************
*/
bool PRINTER_ZDT_X42S_PrintEdgeBlock(uint16_t width_dots,
                                      uint16_t height_rows,
                                      uint16_t right_margin_dots);

/*************************************************************************
*    @brief        后台监控：扫描环形缓冲区中的打印机自动上报并更新缓存
*    @param        None
*    @retval       None
*    @note         应在 10~100ms 周期任务中调用。
*                  通过 bsp_uart3_peek_byte 扫描 EF 23 1A / FE 23 12 签名，
*                  匹配后消费字节、更新内部缓存，
*                  并在状态变化时通过 LOG_INFO 输出到 JLink RTT。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
void printer_monitor(void);

/*************************************************************************
*    @brief        主动查询打印机纸张状态（发送 10 04 01 并等待响应）
*    @param        None
*    @retval       true  有纸 (FE 23 12)
*    @retval       false 缺纸 (EF 23 1A)、超时或未初始化
*    @note         发送 10 04 01 后等待最多 200ms。
*                  485 TX 完后硬件自动切 RX，保证能收到回复。
*                  建议 500ms~1s 调用一次。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
bool printer_query_paper(void);

/*************************************************************************
*    @brief        查询纸张状态（读取缓存，立即返回）
*    @param        None
*    @retval       true  有纸，可以打印
*    @retval       false 缺纸或打印机未初始化
*    @note         不扫描缓冲区，不发命令，直接返回缓存值。
*                  缓存由 printer_monitor() 在后台更新。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
bool printer_check_paper(void);

/*************************************************************************
*    @brief        查询打印机当前是否缺纸（读取缓存，立即返回）
*    @param        None
*    @retval       true  当前缺纸
*    @retval       false 有纸
*    @note         不发任何命令，零总线流量，立即返回。
*                  缓存由 printer_monitor() 在后台更新。
*                  用于 App 层周期性上报缺纸异常。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
bool printer_is_paper_out(void);

/*************************************************************************
*    @brief        停止打印：进纸
*    @param        feed_lines  进纸行数（建议 4-5 行）
*    @retval       true  命令发送成功
*    @retval       false 打印机未初始化
*    @note         对应 ESC/POS 命令序列:
*                  ESC d n 进纸 → vTaskDelay 200ms 等待 → ESC d n 进纸（无切刀）
*                  各打印机命令通过 bsp_uart3_send() 直接发送
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool printer_uart_stop(uint8_t feed_lines);

#ifdef __cplusplus
}
#endif

#endif /* __PRINTER_ZDT_X42S_H__ */
