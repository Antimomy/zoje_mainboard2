/*************************************************************************
*    @brief       数字/字母打印模块 — 4bpp 字模 → 1bpp GS v 0 光栅位图
*    @note        参照 parse_lv_font.py 的 get_glyph_pixels() 解码逻辑。
*                 位流连续打包，每像素 4bits MSB first，
*                 bit_index = (y*w + x) * 4。
*                 非零像素 → 黑(1)，零 → 白(0)。
*                 支持字符: '0'~'9' + 'A'~'Z'
*    @author      Antimomy
*    @date        2026/07/09
**************************************************************************
*/

#include "num_print.h"
#include "my_font_16.h"
#include "printer_common.h"
#include "task_print.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"

#include "FreeRTOS.h"
#include "task.h"

#include <string.h>

/* 最大字符数（最宽字符 61px + 4 间距 = 65，纸宽 384 点 → 最多约 5 字）
 * 但系统支持最多 10 个字符，超宽时贴左打印 */
#define NUM_PRINT_MAX_CHARS   10U

/* 单行最大字节数（10 字 × 61px + 9 间距×4 = 646 点 → 81 字节，取整 = 96） */
#define NUM_PRINT_MAX_ROW_BYTES  96U
#define NUM_PRINT_BITMAP_BYTES  (NUM_PRINT_MAX_ROW_BYTES * FONT_GLYPH_H_MAX)

/* 热敏纸宽度（dots） */
#define PAPER_WIDTH_DOTS  384U

/* 字间间距（点数） */
#define NUM_PRINT_CHAR_GAP     4U

/* 最大缩放倍数 */
#define NUM_PRINT_MAX_SCALE  1U

/* Floyd-Steinberg 误差扩散：当前行 / 下一行 双缓冲区 */
static int16_t fs_curr[NUM_PRINT_MAX_ROW_BYTES * 8U];  /* 当前行像素值+误差 */
static int16_t fs_next[NUM_PRINT_MAX_ROW_BYTES * 8U];  /* 下一行累积误差 */
static uint8_t num_print_bitmap[NUM_PRINT_BITMAP_BYTES];

/* ======== 4bpp 位流解码（匹配 parse_lv_font.py） ======== */

/*************************************************************************
*    @brief        从 4bpp 打包位流中读取一个像素的值
*    @param        bitmap    原始位图字节数组（glyph_bitmap）
*    @param        x, y      像素坐标（列, 行）
*    @param        w         字模宽度
*    @retval       0~15 的灰度值（4bpp），0=白, 15=最黑
*    @note         bit_index = (y * w + x) * 4，MSB first。
*                  跨字节边界时拼接两个字节。
*    @author       Antimomy
*    @date         2026/07/09
**************************************************************************
*/
static uint8_t glyph_get_pixel(const uint8_t *bitmap, uint8_t x, uint8_t y, uint8_t w)
{
    uint16_t bit_idx;
    uint16_t byte_idx;
    uint8_t  bit_off;

    bit_idx  = (uint16_t)(((uint16_t)y * (uint16_t)w) + (uint16_t)x) * 4U;
    byte_idx = bit_idx / 8U;
    bit_off  = (uint8_t)(bit_idx % 8U);

    /* 从 bit_off 位置读取 4 bits */
    if (bit_off <= 4U) {
        /* 4 bits 完全在当前字节内 */
        return (bitmap[byte_idx] >> (4U - bit_off)) & 0x0FU;
    } else {
        /* 跨越字节边界：低 bit_off 位在当前字节，剩余在下一字节 */
        uint8_t lo_bits = 8U - bit_off;              /* 当前字节贡献的位数 */
        uint8_t hi_bits = 4U - lo_bits;               /* 下一字节贡献的位数 */
        uint8_t val;
        val  = (bitmap[byte_idx] & ((1U << lo_bits) - 1U)) << hi_bits;
        val |= (bitmap[byte_idx + 1U] >> (8U - hi_bits)) & ((1U << hi_bits) - 1U);
        return val;
    }
}

/* ======== 公有函数 ======== */

/*************************************************************************
*    @brief        打印字符串（GS v 0 光栅位图）
*    @param        text        字符串
*    @param        text_len    字符个数
*    @param        scale       缩放倍数（1~6）
*    @retval       true  成功
*    @retval       false 参数非法
*    @note         支持 '0'~'9' + 'A'~'Z'。
*                  字符间自动插 NUM_PRINT_CHAR_GAP 点白间距。
*                  4bpp 字模 → 1bpp（非零→黑），
*                  再经 GS v 0 逐行发送到打印机。
*    @author       Antimomy
*    @date         2026/07/09
**************************************************************************
*/
bool num_print_string_rows(const uint8_t *text, uint16_t text_len, uint8_t scale,
                           uint8_t start_row, uint8_t end_row)
{
    uint16_t i, ch_idx;
    uint8_t  row;
    uint16_t total_w;
    uint8_t  row_buf[NUM_PRINT_MAX_ROW_BYTES];
    const num_glyph_dsc_t *dsc;

    /* CHG-039 R-1(a)：打印侧小写→大写归一化缓冲。
     * 字库只有 '0'~'9' + 'A'~'Z'，入参为 const 不可原地改写，
     * 故最多 10 个字符拷贝到本地缓冲（NUM_PRINT_MAX_CHARS = 10，共 10 字节栈）。 */
    uint8_t  text_norm[NUM_PRINT_MAX_CHARS];
    const uint8_t *src;

    /* GS v 0 行头 */
    uint8_t row_header[8];
    uint16_t scaled_wb;
    uint16_t left_margin;
    uint16_t bitmap_len;
    uint8_t  send_buf[6U + 8U + NUM_PRINT_BITMAP_BYTES];

    /* ---- 参数校验 ---- */
    if ((text == NULL) || (text_len == 0U) || (text_len > NUM_PRINT_MAX_CHARS)) {
        LOG_INFO("[NUM-PRINT] FAIL: text_len=%u", (unsigned int)text_len);
        return false;
    }
    if ((scale < 1U) || (scale > NUM_PRINT_MAX_SCALE)) {
        LOG_INFO("[NUM-PRINT] FAIL: scale=%u", (unsigned int)scale);
        return false;
    }
    if ((start_row >= end_row) || (end_row > FONT_GLYPH_H_MAX)) {
        LOG_INFO("[NUM-PRINT] FAIL: rows=%u..%u",
                 (unsigned int)start_row, (unsigned int)end_row);
        return false;
    }

    /* CHG-039 R-1(a)：小写字母归一化为大写。
     * 用户裁定走打印侧映射（不在写入侧拒绝小写打印码）：
     * 这样 0x12 / 0x48 / 0x17 三条打印路径全部受益，
     * 且已存小写码的现场设备不需要重新烧写打印码。
     * 注意：这里只映射 'a'~'z'，其余字符仍按原样送往下游校验拒绝。 */
    for (i = 0U; i < text_len; i++) {
        uint8_t ch = text[i];
        if ((ch >= (uint8_t)'a') && (ch <= (uint8_t)'z')) {
            ch = (uint8_t)(ch - (uint8_t)'a' + (uint8_t)'A');
        }
        text_norm[i] = ch;
    }
    src = text_norm;

    /* 验证所有字符都是数字或大写字母，并计算总宽度 */
    total_w = 0U;
    for (i = 0U; i < text_len; i++) {
        if (!((src[i] >= '0' && src[i] <= '9') ||
              (src[i] >= 'A' && src[i] <= 'Z'))) {
            LOG_INFO("[NUM-PRINT] FAIL: invalid char '%c' at pos %u",
                     (char)src[i], (unsigned int)i);
            return false;
        }
        dsc = num_font_get_glyph((char)src[i]);
        total_w += (uint16_t)dsc->box_w + (uint16_t)(dsc->ofs_x > 0 ? dsc->ofs_x : 0);
    }
    /* 字间间距 */
    total_w += (uint16_t)(text_len - 1U) * NUM_PRINT_CHAR_GAP;

    /* 块宽固定 384（全纸宽），ESC a 1 不起作用，完全靠手动边距居中 */
    left_margin = (PAPER_WIDTH_DOTS - total_w) / 2U;
    total_w = PAPER_WIDTH_DOTS;

    scaled_wb = ((uint16_t)total_w * scale + 7U) / 8U;
    if (scaled_wb > (uint16_t)NUM_PRINT_MAX_ROW_BYTES) {
        LOG_INFO("[NUM-PRINT] FAIL: scaled_wb=%u > %u",
                 (unsigned int)scaled_wb, (unsigned int)NUM_PRINT_MAX_ROW_BYTES);
        return false;
    }

    /* ---- 构造 GS v 0 行头 ---- */
    row_header[0] = 0x1DU;
    row_header[1] = 0x76U;
    row_header[2] = 0x30U;
    row_header[3] = 0x00U;
    row_header[4] = (uint8_t)(scaled_wb & 0xFFU);
    row_header[5] = (uint8_t)((scaled_wb >> 8U) & 0xFFU);
    row_header[6] = 0x01U;   /* yL=1 每行 1 dot */
    row_header[7] = 0x00U;

    LOG_INFO("[NUM-PRINT] start: text_len=%u scale=%u total_w=%u scaled_wb=%u",
             (unsigned int)text_len, (unsigned int)scale,
             (unsigned int)total_w, (unsigned int)scaled_wb);

    (void)memset(num_print_bitmap, 0, sizeof(num_print_bitmap));
    /* ---- 合成整幅位图（180度整体翻转：上下颠倒 + 左右镜像） ---- */
    for (row = 0U; row < FONT_GLYPH_H_MAX; row++) {
        uint8_t glyph_row = FONT_GLYPH_H_MAX - 1U - row;  /* 上下翻转：从字模底部往上取行 */
        uint16_t px, gap;
        bsp_iwdg_feed();

        /* 拼接整行 1bpp 数据 */
        (void)memset(row_buf, 0x00, sizeof(row_buf));
        px = left_margin;

        /* 首行清零两个缓冲区 */
        if (row == 0U) {
            uint16_t pxi;
            for (pxi = 0U; pxi < total_w; pxi++) {
                fs_curr[pxi] = 0;
                fs_next[pxi] = 0;
            }
        } else {
            /* 下一行：把上轮 fs_next 搬入 fs_curr，清零 fs_next */
            uint16_t pxi;
            for (pxi = 0U; pxi < total_w; pxi++) {
                fs_curr[pxi] = fs_next[pxi];
                fs_next[pxi] = 0;
            }
        }

        /* Pass 1: 解码所有 4bpp 值（px 从 left_margin 起，居中） */
        for (ch_idx = 0U; ch_idx < text_len; ch_idx++) {
            uint8_t col;
            dsc = num_font_get_glyph((char)src[ch_idx]);
            if (glyph_row >= dsc->box_h) {
                px += (uint16_t)dsc->box_w + (uint16_t)(dsc->ofs_x > 0 ? dsc->ofs_x : 0) + NUM_PRINT_CHAR_GAP;
                continue;
            }
            if (dsc->ofs_x > 0) {
                uint8_t sx;
                for (sx = 0U; sx < (uint8_t)dsc->ofs_x; sx++) {
                    fs_curr[px] += 0;
                    px++;
                }
            }
            for (col = 0U; col < dsc->box_w; col++) {
                uint8_t p = glyph_get_pixel(glyph_bitmap + dsc->bitmap_index, col, glyph_row, dsc->box_w);
                fs_curr[px] += (int16_t)p;
                px++;
            }
            px += NUM_PRINT_CHAR_GAP;
        }

        /* Pass 2: Floyd-Steinberg 误差扩散 → row_buf（写入位置左右镜像） */
        (void)memset(row_buf, 0x00, sizeof(row_buf));
        for (px = 0U; px < total_w; px++) {
            int16_t old_val, new_val, err16;
            old_val = fs_curr[px];
            if (old_val < 0)  old_val = 0;
            if (old_val > 15) old_val = 15;
            new_val = (old_val >= 5) ? 15 : 0;
            if (new_val == 15) {
                uint16_t write_px = total_w - 1U - px;  /* 左右镜像，total_w 已含 left_margin */
                uint16_t b = write_px / 8U;
                uint8_t  r = 7U - (uint8_t)(write_px % 8U);
                row_buf[b] |= (uint8_t)(0x01U << r);
            }
            err16 = old_val - new_val;
            if (px + 1U < total_w)
                fs_curr[px + 1U] += (int16_t)((err16 * 7 + 8) / 16);
            if (px > 0U)
                fs_next[px - 1U] += (int16_t)((err16 * 3 + 8) / 16);
            fs_next[px]       += (int16_t)((err16 * 5 + 8) / 16);
            if (px + 1U < total_w)
                fs_next[px + 1U] += (int16_t)((err16 * 1 + 8) / 16);
        }

        /* 强制清除字间间距区域（px 从 left_margin 起，与 Pass 1 对齐） */
        px = left_margin;
        for (ch_idx = 0U; ch_idx < text_len; ch_idx++) {
            dsc = num_font_get_glyph((char)src[ch_idx]);
            px += (uint16_t)dsc->box_w + (uint16_t)(dsc->ofs_x > 0 ? dsc->ofs_x : 0);
            for (gap = 0U; gap < NUM_PRINT_CHAR_GAP && px < total_w; gap++) {
                uint16_t write_px = total_w - 1U - px;  /* total_w 已含 left_margin */
                row_buf[write_px / 8U] &= (uint8_t)(~(1U << (7U - (uint8_t)(write_px % 8U))));
                px++;
            }
        }

        /* CHG-039 G4-R3 / P3-3：中止判据必须放在下面的 continue 之前。
         * 部分区间调用（start_row > 0）时 continue 会跳过行尾的判据，
         * 导致被跳过的行数较多时急停迟迟不生效。当前整幅路径传
         * 0..FONT_GLYPH_H_MAX 不会走到这个分支，此处为防御性补齐。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            return false;
        }

        if ((row >= start_row) && (row < end_row)) {
            (void)memcpy(&num_print_bitmap[(uint16_t)row * scaled_wb], row_buf, scaled_wb);
        }

        /* CHG-039 R-3：中止判据不再受 cursor_active 门控 —— 同步整幅打印
         * （task_print_wrap_layout）不经队列、不置端点，若仍沿用旧门控则
         * 0xF0 急停要等整个编号光栅打完才生效。现改为每行都检查，急停在
         * 下一个行边界即停。
         * 中止标志的清零归属（CHG-039 G4-R3 / P1-1，用户裁定「每次继续/
         * 开始都是重新开始」）：排队作业路径在 task_print_run() 取到作业
         * 后立即清 0；同步整幅路径由 cmd_wrap_wait_printer_idle() 在端点
         * 确认空闲后清 0。两条路径都不会在本函数执行中清标志，故这里的
         * 逐行判据不会被「新命令进门控」抹掉。
         * 生效时延（静态推算，未实测）：约 115~230 ms（首行字段跨两个
         * 64 B 发送块，单块 ≤64 B × 1.04 ms ≈ 67 ms）。 */
    }

    if (task_print_wrap_abort_is_requested() != 0U) return false;
    while (printer_pause_is_requested()) {
        if (task_print_wrap_abort_is_requested() != 0U) return false;
        vTaskDelay(pdMS_TO_TICKS(60U));
        bsp_iwdg_feed();
    }
    row_header[6] = (uint8_t)(end_row - start_row);
    row_header[7] = 0U;
    bitmap_len = (uint16_t)(end_row - start_row) * scaled_wb;
    send_buf[0] = 0x1FU; send_buf[1] = 0x77U; send_buf[2] = 0x00U;
    send_buf[3] = 0x1BU; send_buf[4] = 0x61U; send_buf[5] = 0x01U;
    (void)memcpy(&send_buf[6], row_header, 8U);
    (void)memcpy(&send_buf[14], &num_print_bitmap[(uint16_t)start_row * scaled_wb], bitmap_len);
    bsp_iwdg_feed();
    bsp_uart3_send(send_buf, (uint16_t)(14U + bitmap_len));
    if (task_print_wrap_cursor_is_active() != 0U)
        task_print_wrap_cursor_update_row(end_row);

    LOG_INFO("[NUM-PRINT] OK: text_len=%u scale=%u",
             (unsigned int)text_len, (unsigned int)scale);
    return true;
}

bool num_print_string(const uint8_t *text, uint16_t text_len, uint8_t scale)
{
    return num_print_string_rows(text, text_len, scale,
                                 0U, FONT_GLYPH_H_MAX);
}
