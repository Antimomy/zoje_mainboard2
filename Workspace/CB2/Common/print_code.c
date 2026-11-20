#include "print_code.h"
#include "bsp_flash.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"

#include <stddef.h>

/* ======== 私有常量 ======== */

/** Flash 数据有效性标记 */
#define PRINT_CODE_MAGIC         0xA5C3F01EU

/** 每个 slot 占用 16 字节 = 4 words */
#define PRINT_CODE_SLOT_WORDS    4U

/** 2048 字节页 / 16 字节 = 128 个 slot */
#define PRINT_CODE_SLOT_COUNT    128U

/** 空闲 slot 标记：sequence_number = 0xFFFFFFFF（Flash 擦除后默认值） */
#define PRINT_CODE_SLOT_EMPTY    0xFFFFFFFFU

/** 数字字符 '0' 的 ASCII 值 */
#define ASCII_ZERO               0x30U

/** 数字字符 '9' 的 ASCII 值 */
#define ASCII_NINE               0x39U

/* ======== Slot 布局 ========
 *
 * 每个 slot 4 words，共 128 个 slot 填充整页 2048 字节：
 *
 *   word[0]: sequence_number (uint32_t, 0xFFFFFFFF = 空闲)
 *   word[1]: magic (PRINT_CODE_MAGIC)
 *   word[2]: code[0..3] (4 字母, little-endian)
 *   word[3]: code[4..7] (4 数字, little-endian)
 *
 * 写入策略：追加到下一个空闲 slot，写满 128 个才擦除。
 * 读取策略：扫描全部 slot，取 magic 有效且 sequence_number 最大的。
 */

/* ======== 私有全局变量 ======== */

/** RAM 缓存：开机从 Flash 加载一次，热路径只读缓存不读 Flash */
static uint8_t g_print_code_cache[PRINT_CODE_LEN];

/** 缓存有效性标志：print_code_init() 成功加载后置 true */
static bool g_print_code_cache_valid = false;

/* ======== 私有函数声明 ======== */

static bool print_code_validate_format(const uint8_t code[PRINT_CODE_LEN]);

static void print_code_pack(uint32_t flash_words[PRINT_CODE_SLOT_WORDS],
                            uint32_t seq,
                            const uint8_t code[PRINT_CODE_LEN]);

static bool print_code_unpack(uint8_t code[PRINT_CODE_LEN],
                              uint32_t *seq,
                              const uint32_t flash_words[PRINT_CODE_SLOT_WORDS]);

/*************************************************************************
*    @brief        读取指定 slot 的 4 words 到缓冲区
*    @param        index       slot 索引 (0~127)
*    @param        words       输出缓冲区（4 words）
*    @retval       None
*    @note         地址 = BSP_FLASH_PRINT_CODE_PAGE_ADDR + index * 16
**************************************************************************
*/
static void print_code_read_slot(uint32_t index, uint32_t words[PRINT_CODE_SLOT_WORDS]);

/*************************************************************************
*    @brief        写入 4 words 到指定 slot（slot 所在区域必须已擦除）
*    @param        index       slot 索引 (0~127)
*    @param        words       待写入的 4 words
*    @retval       true  写入成功
*    @retval       false 写入失败
**************************************************************************
*/
static bool print_code_write_slot(uint32_t index,
                                  const uint32_t words[PRINT_CODE_SLOT_WORDS]);

/*************************************************************************
*    @brief        扫描全部 128 个 slot，找到最新有效记录
*    @param        code  输出：8 字节打印编号
*    @param        seq   输出：最新记录的 sequence_number
*    @retval       true  找到有效记录
*    @retval       false 没有任何有效记录
**************************************************************************
*/
static bool print_code_find_latest(uint8_t code[PRINT_CODE_LEN], uint32_t *seq);

/*************************************************************************
*    @brief        扫描全部 128 个 slot，找到第一个空闲 slot 的索引
*    @param        index  输出：空闲 slot 索引
*    @retval       true  找到空闲 slot
*    @retval       false 全部写满
**************************************************************************
*/
static bool print_code_find_empty(uint32_t *index);

/*************************************************************************
*    @brief        擦除 print_code 专用 Flash 页
*    @param        None
*    @retval       true  擦除成功
*    @retval       false 擦除失败
**************************************************************************
*/
static bool print_code_erase_page(void);

/* ======== 私有函数实现 ======== */

static bool print_code_validate_format(const uint8_t code[PRINT_CODE_LEN])
{
    uint8_t i;

    if (code == NULL) {
        return false;
    }

    /* 校验字母段：前 4 字节必须是 A-Z 或 a-z */
    for (i = 0U; i < PRINT_CODE_ALPHA_LEN; i++) {
        uint8_t c = code[i];
        if (!(((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z')))) {
            return false;
        }
    }

    /* 校验数字段：后 4 字节必须是 0-9 */
    for (i = PRINT_CODE_ALPHA_LEN; i < PRINT_CODE_LEN; i++) {
        uint8_t c = code[i];
        if ((c < '0') || (c > '9')) {
            return false;
        }
    }

    return true;
}

static void print_code_pack(uint32_t flash_words[PRINT_CODE_SLOT_WORDS],
                            uint32_t seq,
                            const uint8_t code[PRINT_CODE_LEN])
{
    flash_words[0] = seq;
    flash_words[1] = PRINT_CODE_MAGIC;

    /* word[2] = code[0..3] (little-endian) */
    flash_words[2] = ((uint32_t)code[0U] << 0U)
                   | ((uint32_t)code[1U] << 8U)
                   | ((uint32_t)code[2U] << 16U)
                   | ((uint32_t)code[3U] << 24U);

    /* word[3] = code[4..7] (little-endian) */
    flash_words[3] = ((uint32_t)code[4U] << 0U)
                   | ((uint32_t)code[5U] << 8U)
                   | ((uint32_t)code[6U] << 16U)
                   | ((uint32_t)code[7U] << 24U);
}

static bool print_code_unpack(uint8_t code[PRINT_CODE_LEN],
                              uint32_t *seq,
                              const uint32_t flash_words[PRINT_CODE_SLOT_WORDS])
{
    if (flash_words[1] != PRINT_CODE_MAGIC) {
        return false;
    }

    if (seq != NULL) {
        *seq = flash_words[0];
    }

    code[0U] = (uint8_t)(flash_words[2] & 0xFFU);
    code[1U] = (uint8_t)((flash_words[2] >> 8U) & 0xFFU);
    code[2U] = (uint8_t)((flash_words[2] >> 16U) & 0xFFU);
    code[3U] = (uint8_t)((flash_words[2] >> 24U) & 0xFFU);

    code[4U] = (uint8_t)(flash_words[3] & 0xFFU);
    code[5U] = (uint8_t)((flash_words[3] >> 8U) & 0xFFU);
    code[6U] = (uint8_t)((flash_words[3] >> 16U) & 0xFFU);
    code[7U] = (uint8_t)((flash_words[3] >> 24U) & 0xFFU);

    return true;
}

static void print_code_read_slot(uint32_t index,
                                  uint32_t words[PRINT_CODE_SLOT_WORDS])
{
    uint32_t addr;

    addr = BSP_FLASH_PRINT_CODE_PAGE_ADDR + (index * PRINT_CODE_SLOT_WORDS * 4U);
    bsp_flash_read_words(addr, words, PRINT_CODE_SLOT_WORDS);
}

static bool print_code_write_slot(uint32_t index,
                                   const uint32_t words[PRINT_CODE_SLOT_WORDS])
{
    uint32_t addr;

    /* 地址 4 字节对齐校验（slot 16 字节对齐，自然满足） */
    addr = BSP_FLASH_PRINT_CODE_PAGE_ADDR + (index * PRINT_CODE_SLOT_WORDS * 4U);

    return bsp_flash_write_words(addr, words, PRINT_CODE_SLOT_WORDS);
}

static bool print_code_find_latest(uint8_t code[PRINT_CODE_LEN], uint32_t *seq)
{
    uint32_t       i;
    uint32_t       max_seq;
    int32_t        latest_idx;
    uint32_t       slot[PRINT_CODE_SLOT_WORDS];

    max_seq   = 0U;
    latest_idx = -1;

    for (i = 0U; i < PRINT_CODE_SLOT_COUNT; i++) {
        /* 每 16 个 slot 喂一次狗，防止 128 slot 全扫描触发 IWDG 复位 */
        if ((i % 16U) == 15U) {
            bsp_iwdg_feed();
        }
        print_code_read_slot(i, slot);

        /* 跳过空闲 slot */
        if (slot[0] == PRINT_CODE_SLOT_EMPTY) {
            continue;
        }

        /* 检查 magic */
        if (slot[1] != PRINT_CODE_MAGIC) {
            continue;
        }

        /* 找最大 sequence_number */
        if (slot[0] >= max_seq) {
            max_seq    = slot[0];
            latest_idx = (int32_t)i;
        }
    }

    if (latest_idx < 0) {
        return false;
    }

    /* 读取最新记录并解包 */
    print_code_read_slot((uint32_t)latest_idx, slot);
    (void)print_code_unpack(code, seq, slot);

    return true;
}

static bool print_code_find_empty(uint32_t *index)
{
    uint32_t i;
    uint32_t slot[PRINT_CODE_SLOT_WORDS];

    for (i = 0U; i < PRINT_CODE_SLOT_COUNT; i++) {
        print_code_read_slot(i, slot);
        if (slot[0] == PRINT_CODE_SLOT_EMPTY) {
            *index = i;
            return true;
        }
    }

    return false;  /* 全部写满 */
}

static bool print_code_erase_page(void)
{
    uint32_t addr;

    addr = BSP_FLASH_PRINT_CODE_PAGE_ADDR;

    /* 擦除整个 2KB 页（耗时约 20-40ms） */
    if (!bsp_flash_erase_page(addr)) {
        LOG_INFO("[PRINT_CODE] erase page at 0x%08X FAILED", (unsigned int)addr);
        return false;
    }

    LOG_INFO("[PRINT_CODE] page erased at 0x%08X", (unsigned int)addr);
    return true;
}

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        设置包裹编号（4字母 + 4数字），追加写入 Flash
*    @param        code 8 字节 ASCII 数组
*    @retval       true  成功
*    @retval       false 格式错误或 Flash 写入失败
*    @note         追加式日志: 写入下一个空闲 slot，写满 128 个才擦除。
*                  与上一个有效记录的 code 相同时跳过写入。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
bool print_code_set(const uint8_t code[PRINT_CODE_LEN])
{
    uint32_t flash_words[PRINT_CODE_SLOT_WORDS];
    uint32_t empty_idx;
    uint32_t new_seq;
    uint32_t old_seq;
    uint8_t  old_code[PRINT_CODE_LEN];

    if (code == NULL) {
        return false;
    }

    /* 格式校验 */
    if (!print_code_validate_format(code)) {
        return false;
    }

    /* 比对当前最新有效记录，相同则跳过
     * Flash 无记录时 old_seq=0, old_code 未初始化但 match 走不到 memcmp
     */
    if (print_code_find_latest(old_code, &old_seq)) {
        uint8_t i;
        uint8_t match;

        match = 1U;
        for (i = 0U; i < PRINT_CODE_LEN; i++) {
            if (old_code[i] != code[i]) {
                match = 0U;
                break;
            }
        }
        if (match != 0U) {
            LOG_INFO("[PRINT_CODE] set: unchanged, skip Flash write");
            /* 仍更新 RAM 缓存 */
            for (i = 0U; i < PRINT_CODE_LEN; i++) {
                g_print_code_cache[i] = code[i];
            }
            g_print_code_cache_valid = true;
            return true;
        }
    }

    /* 找空闲 slot，写满则擦除整页 */
    if (!print_code_find_empty(&empty_idx)) {
        LOG_INFO("[PRINT_CODE] page full (128 slots), erasing...");
        if (!print_code_erase_page()) {
            return false;
        }
        empty_idx = 0U;
        old_seq   = 0U;  /* 擦除后作为首次写入 */
    }

    /* 计算新序号：上一个有效记录的 seq + 1（首次为 0） */
    if (empty_idx == 0U && old_seq == 0U) {
        /* 擦除后或 Flash 全空，尝试从已有记录确定起始 seq */
        uint8_t tmp_code[PRINT_CODE_LEN];
        if (print_code_find_latest(tmp_code, &old_seq)) {
            new_seq = old_seq + 1U;
        } else {
            new_seq = 0U;
        }
    } else {
        new_seq = old_seq + 1U;
    }

    /* 打包并写入 */
    print_code_pack(flash_words, new_seq, code);

    LOG_INFO("[PRINT_CODE] set: slot=%u seq=%u code=\"%c%c%c%c%c%c%c%c\"",
             (unsigned int)empty_idx, (unsigned int)new_seq,
             (char)code[0], (char)code[1], (char)code[2], (char)code[3],
             (char)code[4], (char)code[5], (char)code[6], (char)code[7]);

    if (!print_code_write_slot(empty_idx, flash_words)) {
        LOG_INFO("[PRINT_CODE] set: WRITE FAILED at slot %u", (unsigned int)empty_idx);
        return false;
    }

    LOG_INFO("[PRINT_CODE] set: OK");

    /* 同步更新 RAM 缓存 */
    {
        uint8_t i;
        for (i = 0U; i < PRINT_CODE_LEN; i++) {
            g_print_code_cache[i] = code[i];
        }
        g_print_code_cache_valid = true;
    }

    return true;
}

/*************************************************************************
*    @brief        从 Flash 加载当前包裹编号（扫描最新记录）
*    @param        code 输出缓冲区（至少 8 字节）
*    @retval       true  成功
*    @retval       false Flash 数据无效
*    @note         扫描全部 128 个 slot，取 magic 有效且 seq 最大的记录
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
bool print_code_load(uint8_t code[PRINT_CODE_LEN])
{
    uint32_t seq;

    if (code == NULL) {
        return false;
    }

    if (!print_code_find_latest(code, &seq)) {
        LOG_INFO("[PRINT_CODE] load: no valid record in %u slots",
                 (unsigned int)PRINT_CODE_SLOT_COUNT);
        return false;
    }

    LOG_INFO("[PRINT_CODE] load: OK, seq=%u code=\"%c%c%c%c%c%c%c%c\"",
             (unsigned int)seq,
             (char)code[0], (char)code[1], (char)code[2], (char)code[3],
             (char)code[4], (char)code[5], (char)code[6], (char)code[7]);

    return true;
}

/*************************************************************************
*    @brief        开机初始化：从 Flash 加载编号到 RAM 缓存
*    @param        None
*    @retval       true  Flash 有有效编号，缓存已填充
*    @retval       false Flash 无有效编号，缓存标记无效
*    @note         在 main.c 初始化阶段调用一次，不阻塞启动。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
bool print_code_init(void)
{
    uint8_t code[PRINT_CODE_LEN];
    if (print_code_load(code)) {
        uint8_t i;
        for (i = 0U; i < PRINT_CODE_LEN; i++) {
            g_print_code_cache[i] = code[i];
        }
        g_print_code_cache_valid = true;
        LOG_INFO("[PRINT_CODE] init: cache loaded, code=\"%c%c%c%c%c%c%c%c\"",
                 (char)code[0], (char)code[1], (char)code[2], (char)code[3],
                 (char)code[4], (char)code[5], (char)code[6], (char)code[7]);
        return true;
    }

    g_print_code_cache_valid = false;
    LOG_INFO("[PRINT_CODE] init: no valid code in Flash");
    return false;
}

/*************************************************************************
*    @brief        从 RAM 缓存获取当前包裹编号（不读 Flash）
*    @param        out 输出缓冲区（至少 8 字节）
*    @retval       true  缓存有效，已复制到 out
*    @retval       false 缓存无效
*    @note         替换热路径上的 print_code_load() 调用。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
bool print_code_get_current(uint8_t out[PRINT_CODE_LEN])
{
    uint8_t i;

    if (out == NULL) {
        return false;
    }

    if (!g_print_code_cache_valid) {
        return false;
    }

    for (i = 0U; i < PRINT_CODE_LEN; i++) {
        out[i] = g_print_code_cache[i];
    }
    return true;
}

/*************************************************************************
*    @brief        自动递增 4 位数字部分并追加写入 Flash
*    @param        None
*    @retval       true  成功
*    @retval       false 缓存无效或 Flash 写入失败
*    @note         递增规则：从最末位开始 +1，进位传播。
*                  9999 回绕为 0000。
*                  从 RAM 缓存读取编号，递增后追加写入（不原地覆盖）。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
bool print_code_increment(void)
{
    uint8_t  code[PRINT_CODE_LEN];
    int8_t   pos;

    /* 从缓存读取当前编号（不读 Flash） */
    if (!print_code_get_current(code)) {
        LOG_INFO("[PRINT_CODE] increment: cache invalid");
        return false;
    }

    LOG_INFO("[PRINT_CODE] increment: before=\"%c%c%c%c%c%c%c%c\"",
             (char)code[0], (char)code[1], (char)code[2], (char)code[3],
             (char)code[4], (char)code[5], (char)code[6], (char)code[7]);

    /* 从数字段末尾（索引 7）向前进位递增 */
    pos = (int8_t)(PRINT_CODE_LEN - 1U);  /* pos = 7 */
    while (pos >= (int8_t)PRINT_CODE_ALPHA_LEN) {  /* pos >= 4 */
        if (code[(uint8_t)pos] < ASCII_NINE) {
            /* 当前位不是 '9'，直接 +1 结束 */
            code[(uint8_t)pos]++;
            break;
        } else {
            /* 当前位是 '9'，变为 '0'，进位到上一位 */
            code[(uint8_t)pos] = ASCII_ZERO;
            pos--;
            /* 如果所有数字位都是 '9'，回绕到 0000 */
            if (pos < (int8_t)PRINT_CODE_ALPHA_LEN) {
                /* 所有位已归零，无需额外操作 */
                break;
            }
        }
    }

    /* 追加写入 Flash（新 slot，不擦除） */
    return print_code_set(code);
}
