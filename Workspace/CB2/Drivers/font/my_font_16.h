/*******************************************************************************
 * @brief   数字+字母 0-9, A-Z 字模接口（4bpp，--no-compress 非压缩）
 * @note    源自 lv_font_conv --no-compress 输出，位流连续打包。
 *          每像素 4bits MSB first，bit_index = (y * w + x) * 4。
 *          参照 parse_lv_font.py 的 get_glyph_pixels() 逻辑解码。
 * @author  Antimomy
 * @date    2026/07/10
 ******************************************************************************/

#ifndef MY_FONT_16_H
#define MY_FONT_16_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 字模总数（10 数字 + 26 字母） */
#define FONT_GLYPH_COUNT      36U

/** 数字在 font_glyphs 表中的起始索引 */
#define FONT_GLYPH_DIGIT_IDX   0U

/** 字母在 font_glyphs 表中的起始索引 */
#define FONT_GLYPH_LETTER_IDX 10U

/** 最大字模高度（'Q' box_h=42） */
#define FONT_GLYPH_H_MAX  42U

/** 字模描述符 */
typedef struct {
    uint16_t bitmap_index;  /* 在 glyph_bitmap 中的起始字节偏移 */
    uint8_t  box_w;         /* 字模宽度（像素） */
    uint8_t  box_h;         /* 字模高度（像素） */
    int8_t   ofs_x;         /* X 方向偏移 */
} num_glyph_dsc_t;

/** 0-9 + A-Z 的字模描述符表 */
extern const num_glyph_dsc_t font_glyphs[FONT_GLYPH_COUNT];

/** 字形非压缩 4bpp 位图数据 */
extern const uint8_t glyph_bitmap[];
extern const uint16_t glyph_bitmap_len;

/**
 * @brief  获取字符的字模描述符
 * @param  c    '0'~'9' 或 'A'~'Z'
 * @return 描述符指针，非法字符返回 NULL
 */
const num_glyph_dsc_t* num_font_get_glyph(char c);

#ifdef __cplusplus
}
#endif

#endif /* MY_FONT_16_H */
