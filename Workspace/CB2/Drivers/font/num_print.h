/*************************************************************************
*    @brief       数字/字母打印模块 — 使用字模以 GS v 0 光栅位图打印
*    @note        不依赖打印机内置字体引擎，MCU 本地渲染。
*                 支持多字符字符串，字符间自动留 4 点间距。
*                 渲染流程：4bpp 字模 → 1bpp GS v 0 光栅位图 → UART3 发送。
*                 支持字符: '0'~'9' + 'A'~'Z'。
*                 CHG-039 R-1(a)：小写 'a'~'z' 在打印侧自动归一化为大写，
*                 因此 0x12 / 0x48 / 0x17 三条打印路径都能打印小写编号。
*    @author       Antimomy
*    @date         2026/07/09
**************************************************************************
*/

#ifndef NUM_PRINT_H
#define NUM_PRINT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*************************************************************************
*    @brief        以 GS v 0 光栅位图模式打印字符串
*    @param        text        字符串（'0'~'9' / 'A'~'Z'；小写 'a'~'z' 自动转大写；
*                              无需以 '\0' 结尾）
*    @param        text_len    字符串长度
*    @param        scale       软件缩放倍数 (1~6)，每个像素放大 scale×scale 倍
*    @retval       true   成功
*    @retval       false  参数无效或发送失败
*    @note         使用 my_font_16 的 112px 字模，4bpp→1bpp 转换。
*                  逐行发送 GS v 0 头（每行 1 dot），行间喂狗并检查暂停。
*                  scale=1 时 112px 字模已足够大，建议保持 1x。
*                  纸宽 384 点时最多约 7 个字符。
*    @author       Antimomy
*    @date         2026/07/09
**************************************************************************
*/
bool num_print_string(const uint8_t *text, uint16_t text_len, uint8_t scale);

bool num_print_string_rows(const uint8_t *text, uint16_t text_len, uint8_t scale,
                           uint8_t start_row, uint8_t end_row);

#ifdef __cplusplus
}
#endif

#endif /* NUM_PRINT_H */
