#include "motor_config.h"
#include "bsp_flash.h"
#include "bsp_rtt_log.h"

#include <stddef.h>

/* ======== 私有常量 ======== */

/** motor_config 数据在参数页的字节偏移 (print_code 已独立，本页从 offset 0 起) */
#define MOTOR_CONFIG_FLASH_OFFSET   0U

/**
 * Flash 存储布局 (参数页内, offset 0 起, 共 8 words = 32B):
 *   word[0] (offset  0): CH1 speed:16 | CH1 current:16
 *   word[1] (offset  4): CH1 cumulative_revolutions (32-bit, 0.1圈单位)
 *   word[2] (offset  8): CH1 dir:16 | CH0 dir:16
 *   word[3] (offset 12): CH0 speed:16 | CH0 current:16
 *   word[4] (offset 16): magic 0xBEEFCAFF
 *   word[5] (offset 20): CH0 position_timeout_s:16 | CH0 zero_timeout_s:16
 *   word[6] (offset 24): POS timeout_s:16 | JOY timeout_s:16
 *   word[7] (offset 28): VIB duration_ms:16 | reserved:16
 */
#define MOTOR_CONFIG_FLASH_WORDS    8U

/** motor_config 数据起始 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_CH1   0U
/** motor_config 累计圈数所在 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_REV   1U
/** motor_config 方向 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_DIR   2U
/** motor_config CH0 参数 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_CH0   3U
/** motor_config magic 所在 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_MAGIC 4U
/** motor_config ZDT_TO 所在 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_ZDT_TO 5U

/** motor_config DC_TO 所在 word 索引 (POS timeout_s:16 | JOY timeout_s:16) */
#define MOTOR_CONFIG_WORD_IDX_DC_TO_LOCAL   6U

/** motor_config VIB_DUR 所在 word 索引 (VIB duration_ms:16 | reserved:16) */
#define MOTOR_CONFIG_WORD_IDX_VIB_DUR_LOCAL 7U

/**
 * Flash 数据有效性标记。
 * CHG-031: 由 0xBEEFCAFE 升级为 0xBEEFCAFF —— VIB 时长存储语义由"秒"改为"毫秒"，
 * 旧值无法解释，故更换整页 magic 使旧数据整体失效并回退默认值。
 * 副作用: 同页全部电机参数(CH0/CH1 速度、电流、方向、超时)被一并重置，用户已确认接受。
 */
#define MOTOR_CONFIG_MAGIC          0xBEEFCAFFU

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        保存两路电机全部配置到 Flash (含 POS/JOY/VIB 持久化)
*    @param        ch1_speed               CH1 废针电机速度 (0.1RPM, 范围 1-30000)
*    @param        ch1_current              CH1 废针电机力矩电流 (mA, 范围 0-5000)
*    @param        ch1_rev                  CH1 累计圈数 (0.1圈单位)
*    @param        ch1_dir                  CH1 废针电机方向 (CW/CCW)
*    @param        ch0_dir                  CH0 转盘电机方向 (CW/CCW)
*    @param        ch0_speed                CH0 转盘电机速度 (RPM, 范围 1-3000)
*    @param        ch0_current              CH0 转盘电机电流 (mA, 范围 0-5000)
*    @param        ch0_position_timeout_s   CH0 转盘定位超时 (秒)
*    @param        ch0_zero_timeout_s       CH0 转盘回零超时 (秒)
*    @param        pos_timeout_s            POS 定位电机超时 (秒)
*    @param        joy_timeout_s            JOY 拨杆电机超时 (秒)
*    @param        vib_duration_ms          VIB 震动电机时长 (毫秒, 10-65534)
*    @retval       true  保存成功
*    @retval       false Flash 写入失败
*    @note         按新布局读写 Flash(8 words, magic 在 word[4], ZDT_TO 在 word[5],
*                 DC_TO 在 word[6], VIB_DUR 在 word[7])。
*                 print_code 已独立，本页只存 motor_config 数据。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
bool motor_config_save_all(uint16_t ch1_speed, uint16_t ch1_current, uint32_t ch1_rev,
                           uint16_t ch1_dir, uint16_t ch0_dir,
                           uint16_t ch0_speed, uint16_t ch0_current,
                           uint16_t ch0_position_timeout_s, uint16_t ch0_zero_timeout_s,
                           uint16_t pos_timeout_s, uint16_t joy_timeout_s,
                           uint16_t vib_duration_ms)
{
    uint32_t flash_words[MOTOR_CONFIG_PAGE_WORDS];

    /* 读取当前 Flash 数据 */
    bsp_flash_read_words(BSP_FLASH_PARAM_PAGE_ADDR, flash_words,
                         MOTOR_CONFIG_PAGE_WORDS);

    LOG_INFO("[MOTOR_CFG] save_all: CH1 speed=%u.%u RPM, current=%u mA, rev=%lu, dir=%u | CH0 speed=%u RPM, current=%u mA, dir=%u | ZDT_TO pos=%u s, zero=%u s | POS_TO=%u s, JOY_TO=%u s, VIB_DUR=%u ms",
             (unsigned int)(ch1_speed / 10U), (unsigned int)(ch1_speed % 10U),
             (unsigned int)ch1_current,
             (unsigned long)ch1_rev,
             (unsigned int)ch1_dir,
             (unsigned int)ch0_speed,
             (unsigned int)ch0_current,
             (unsigned int)ch0_dir,
             (unsigned int)ch0_position_timeout_s,
             (unsigned int)ch0_zero_timeout_s,
             (unsigned int)pos_timeout_s,
             (unsigned int)joy_timeout_s,
             (unsigned int)vib_duration_ms);

    /* 打包 motor_config 数据 (8 words) */
    flash_words[MOTOR_CONFIG_WORD_IDX_CH1]   = (uint32_t)ch1_speed
                                              | ((uint32_t)ch1_current << 16U);
    flash_words[MOTOR_CONFIG_WORD_IDX_REV]   = ch1_rev;
    flash_words[MOTOR_CONFIG_WORD_IDX_DIR]   = (uint32_t)ch1_dir
                                              | ((uint32_t)ch0_dir << 16U);
    flash_words[MOTOR_CONFIG_WORD_IDX_CH0]   = (uint32_t)ch0_speed
                                              | ((uint32_t)ch0_current << 16U);
    flash_words[MOTOR_CONFIG_WORD_IDX_MAGIC] = MOTOR_CONFIG_MAGIC;
    flash_words[MOTOR_CONFIG_WORD_IDX_ZDT_TO] = (uint32_t)ch0_position_timeout_s
                                               | ((uint32_t)ch0_zero_timeout_s << 16U);
    flash_words[MOTOR_CONFIG_WORD_IDX_DC_TO_LOCAL]   = (uint32_t)pos_timeout_s
                                                     | ((uint32_t)joy_timeout_s << 16U);
    flash_words[MOTOR_CONFIG_WORD_IDX_VIB_DUR_LOCAL] = (uint32_t)vib_duration_ms;

    /* 擦除整页 */
    if (!bsp_flash_erase_param_page()) {
        LOG_INFO("[MOTOR_CFG] save_all: ERASE FAILED");
        return false;
    }

    /* 写回全部 8 words */
    if (!bsp_flash_write_words(BSP_FLASH_PARAM_PAGE_ADDR, flash_words,
                               MOTOR_CONFIG_PAGE_WORDS)) {
        LOG_INFO("[MOTOR_CFG] save_all: WRITE FAILED");
        return false;
    }

    LOG_INFO("[MOTOR_CFG] save_all: OK");
    return true;
}

/*************************************************************************
*    @brief        从 Flash 加载两路电机全部配置 (含 POS/JOY/VIB 持久化)
*    @param        ch1_speed               输出: CH1 速度
*    @param        ch1_current             输出: CH1 电流
*    @param        ch1_rev                 输出: CH1 累计圈数
*    @param        ch1_dir                 输出: CH1 方向
*    @param        ch0_dir                 输出: CH0 方向
*    @param        ch0_speed               输出: CH0 速度
*    @param        ch0_current             输出: CH0 电流
*    @param        ch0_position_timeout_s  输出: CH0 定位超时 (秒), Flash 无效时返回默认值
*    @param        ch0_zero_timeout_s      输出: CH0 回零超时 (秒), Flash 无效时返回默认值
*    @param        pos_timeout_s           输出: POS 定位电机超时 (秒), Flash 无效时返回默认 50
*    @param        joy_timeout_s           输出: JOY 拨杆电机超时 (秒), Flash 无效时返回默认 50
*    @param        vib_duration_ms         输出: VIB 震动电机时长 (毫秒), Flash 无效时返回默认 60000
*    @retval       true  Flash 数据有效
*    @retval       false magic 不匹配, 已填入默认值
*    @note         通过 motor_magic (0xBEEFCAFF) 判断数据有效性。
*                 ZDT_TO word[5] 在 magic 之后，旧版 Flash 无此字段时使用默认值。
*                 DC_TO word[6], VIB_DUR word[7] 同理，旧版无此字段时返回默认值。
*                 CHG-031: VIB_DUR 单位由秒改为毫秒，故 magic 一并升级，旧页整体失效。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
bool motor_config_load_all(uint16_t *ch1_speed, uint16_t *ch1_current, uint32_t *ch1_rev,
                           uint16_t *ch1_dir, uint16_t *ch0_dir,
                           uint16_t *ch0_speed, uint16_t *ch0_current,
                           uint16_t *ch0_position_timeout_s, uint16_t *ch0_zero_timeout_s,
                           uint16_t *pos_timeout_s, uint16_t *joy_timeout_s,
                           uint16_t *vib_duration_ms)
{
    uint32_t flash_words[MOTOR_CONFIG_FLASH_WORDS];

    if ((ch1_speed == NULL) || (ch1_current == NULL) || (ch1_rev == NULL)
        || (ch1_dir == NULL) || (ch0_dir == NULL)
        || (ch0_speed == NULL) || (ch0_current == NULL)
        || (ch0_position_timeout_s == NULL) || (ch0_zero_timeout_s == NULL)
        || (pos_timeout_s == NULL) || (joy_timeout_s == NULL)
        || (vib_duration_ms == NULL)) {
        return false;
    }

    /* 读取 motor_config 所在的 8 个 word (offset 0, 共 32B) */
    bsp_flash_read_words(BSP_FLASH_PARAM_PAGE_ADDR + MOTOR_CONFIG_FLASH_OFFSET,
                         flash_words, MOTOR_CONFIG_FLASH_WORDS);

    /* 检查 magic 标记 (在 flash_words[4] 处, 即 word[4] = offset 16) */
    if (flash_words[MOTOR_CONFIG_WORD_IDX_MAGIC - MOTOR_CONFIG_WORD_IDX_CH1] != MOTOR_CONFIG_MAGIC) {
        LOG_INFO("[MOTOR_CFG] load_all: magic mismatch, using defaults");
        *ch1_speed    = MOTOR_CONFIG_BASE_SPEED;
        *ch1_current  = MOTOR_CONFIG_BASE_CURRENT;
        *ch1_rev      = 0U;
        *ch1_dir      = 1U;                        /* MODBUS_ZDT_DIR_CCW */
        *ch0_dir      = 0U;                        /* MODBUS_ZDT_DIR_CW */
        *ch0_speed    = 10U;                       /* MODBUS_ZDT_EMM_DEFAULT_SPEED */
        *ch0_current  = 0U;
        *ch0_position_timeout_s = 120U;            /* 默认 120 秒 (原 600U, 2026-11-12 方向 C) */
        *ch0_zero_timeout_s     = 120U;            /* 默认 120 秒 (原 600U, 2026-11-12 方向 C) */
        *pos_timeout_s  = 50U;                     /* 默认 50 秒 */
        *joy_timeout_s  = 50U;                     /* 默认 50 秒 */
        *vib_duration_ms = 60000U;                 /* 默认 60000 毫秒 = 60 秒 */
        return false;
    }

    /* 解包数据 */
    *ch1_speed    = (uint16_t)(flash_words[0U] & 0xFFFFU);
    *ch1_current  = (uint16_t)((flash_words[0U] >> 16U) & 0xFFFFU);
    *ch1_rev      = flash_words[1U];
    *ch1_dir      = (uint16_t)(flash_words[2U] & 0xFFFFU);
    *ch0_dir      = (uint16_t)((flash_words[2U] >> 16U) & 0xFFFFU);
    *ch0_speed    = (uint16_t)(flash_words[3U] & 0xFFFFU);
    *ch0_current  = (uint16_t)((flash_words[3U] >> 16U) & 0xFFFFU);
    *ch0_position_timeout_s = (uint16_t)(flash_words[5U] & 0xFFFFU);
    *ch0_zero_timeout_s     = (uint16_t)((flash_words[5U] >> 16U) & 0xFFFFU);

    /* 解包 DC_TO (flash_words[6], 即全局 word[6]): 0xFFFF 表从未写入, 用默认值 */
    {
        uint16_t raw_pos = (uint16_t)(flash_words[6U] & 0xFFFFU);
        uint16_t raw_joy = (uint16_t)((flash_words[6U] >> 16U) & 0xFFFFU);
        *pos_timeout_s  = (raw_pos == 0xFFFFU) ? 50U : raw_pos;
        *joy_timeout_s  = (raw_joy == 0xFFFFU) ? 50U : raw_joy;
    }

    /* 解包 VIB_DUR (flash_words[7], 即全局 word[7], 单位毫秒) */
    {
        uint16_t raw_vib = (uint16_t)(flash_words[7U] & 0xFFFFU);
        *vib_duration_ms  = (raw_vib == 0xFFFFU) ? 60000U : raw_vib;
    }

    LOG_INFO("[MOTOR_CFG] load_all: OK, CH1 speed=%u.%u RPM, current=%u mA, rev=%lu, dir=%u | CH0 speed=%u RPM, current=%u mA, dir=%u | ZDT_TO pos=%u s, zero=%u s | POS_TO=%u s, JOY_TO=%u s, VIB_DUR=%u ms",
             (unsigned int)(*ch1_speed / 10U), (unsigned int)(*ch1_speed % 10U),
             (unsigned int)*ch1_current,
             (unsigned long)*ch1_rev,
             (unsigned int)*ch1_dir,
             (unsigned int)*ch0_speed,
             (unsigned int)*ch0_current,
             (unsigned int)*ch0_dir,
             (unsigned int)*ch0_position_timeout_s,
             (unsigned int)*ch0_zero_timeout_s,
             (unsigned int)*pos_timeout_s,
             (unsigned int)*joy_timeout_s,
             (unsigned int)*vib_duration_ms);

    return true;
}

/*************************************************************************
*    @brief        保存废针电机全部配置到 Flash (速度 + 电流 + 累计圈数)
*    @param        speed                   速度 (0.1RPM 单位, 范围 1-30000)
*    @param        current_ma              力矩电流 (mA, 范围 1-5000)
*    @param        cumulative_revolutions  累计圈数 (32-bit, 0.1圈单位, 掉电保持)
*    @retval       true  保存成功
*    @retval       false Flash 写入失败
*    @note         委托给 motor_config_save_all(), 保持旧 API 兼容。
*                 其他参数从 Flash 加载后保留原值。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_save(uint16_t speed, uint16_t current_ma, uint32_t cumulative_revolutions)
{
    uint16_t load_ch1_speed;
    uint16_t load_ch1_current;
    uint32_t load_ch1_rev;
    uint16_t load_ch1_dir;
    uint16_t load_ch0_dir;
    uint16_t load_ch0_speed;
    uint16_t load_ch0_current;
    uint16_t load_ch0_position_timeout_s;
    uint16_t load_ch0_zero_timeout_s;
    uint16_t load_pos_timeout_s;
    uint16_t load_joy_timeout_s;
    uint16_t load_vib_duration_ms;

    LOG_INFO("[MOTOR_CFG] save (old API): speed=%u.%u RPM, current=%u mA, rev=%lu (0.1rev)",
             (unsigned int)(speed / 10U), (unsigned int)(speed % 10U),
             (unsigned int)current_ma,
             (unsigned long)cumulative_revolutions);

    /* 加载现有 Flash 参数，保留旧 API 未涉及的字段 */
    if (!motor_config_load_all(&load_ch1_speed, &load_ch1_current, &load_ch1_rev,
                                &load_ch1_dir, &load_ch0_dir,
                                &load_ch0_speed, &load_ch0_current,
                                &load_ch0_position_timeout_s, &load_ch0_zero_timeout_s,
                                &load_pos_timeout_s, &load_joy_timeout_s,
                                &load_vib_duration_ms)) {
        /* Flash 无效，用默认值 */
        load_ch1_dir   = 1U;       /* MODBUS_ZDT_DIR_CCW */
        load_ch0_dir   = 0U;       /* MODBUS_ZDT_DIR_CW */
        load_ch0_speed = 10U;      /* MODBUS_ZDT_EMM_DEFAULT_SPEED */
        load_ch0_current = 0U;
        load_ch0_position_timeout_s = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C 统一 120s */
        load_ch0_zero_timeout_s     = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C 统一 120s */
        load_pos_timeout_s  = 50U;
        load_joy_timeout_s  = 50U;
        load_vib_duration_ms = 60000U;
    }

    return motor_config_save_all(speed, current_ma, cumulative_revolutions,
                                  load_ch1_dir, load_ch0_dir,
                                  load_ch0_speed, load_ch0_current,
                                  load_ch0_position_timeout_s, load_ch0_zero_timeout_s,
                                  load_pos_timeout_s, load_joy_timeout_s,
                                  load_vib_duration_ms);
}

/*************************************************************************
*    @brief        从 Flash 加载废针电机全部配置
*    @param        speed                   输出: 速度 (0.1RPM), Flash 无效时返回默认值
*    @param        current_ma              输出: 力矩电流 (mA), Flash 无效时返回默认值
*    @param        cumulative_revolutions  输出: 累计圈数 (0.1圈单位), Flash 无效时返回 0
*    @retval       true  Flash 数据有效
*    @retval       false magic 不匹配, 已填入默认值
*    @note         委托给 motor_config_load_all(), 保持旧 API 兼容。
*                 首次上电自动使用默认值。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_load(uint16_t *speed, uint16_t *current_ma, uint32_t *cumulative_revolutions)
{
    uint16_t ch1_dir;
    uint16_t ch0_dir;
    uint16_t ch0_speed;
    uint16_t ch0_current;
    uint16_t ch0_position_timeout_s;
    uint16_t ch0_zero_timeout_s;
    uint16_t pos_timeout_s;
    uint16_t joy_timeout_s;
    uint16_t vib_duration_ms;
    bool     ret;

    if ((speed == NULL) || (current_ma == NULL) || (cumulative_revolutions == NULL)) {
        return false;
    }

    ret = motor_config_load_all(speed, current_ma, cumulative_revolutions,
                                &ch1_dir, &ch0_dir,
                                &ch0_speed, &ch0_current,
                                &ch0_position_timeout_s, &ch0_zero_timeout_s,
                                &pos_timeout_s, &joy_timeout_s,
                                &vib_duration_ms);
    if (!ret) {
        /* 默认值已由 load_all 填入 */
    }

    return ret;
}

/*************************************************************************
*    @brief        重置累计圈数为零并保存到 Flash
*    @param        None
*    @retval       true  保存成功
*    @retval       false Flash 读取或写入失败
*    @note         换针带(更换废纸卷)时调用，清零累计圈数。
*                 内部先加载当前 speed/current，以 rev=0 写回。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_reset_revolutions(void)
{
    uint16_t speed;
    uint16_t current_ma;
    uint32_t rev_unused;

    /* 加载当前 speed/current (忽略累计圈数) */
    if (!motor_config_load(&speed, &current_ma, &rev_unused)) {
        /* 即使 magic 不匹配也会返回默认值，继续保存 */
    }

    LOG_INFO("[MOTOR_CFG] reset_rev: clearing rev (was %lu, 0.1rev)",
             (unsigned long)rev_unused);

    /* 以 rev=0 写回 */
    return motor_config_save(speed, current_ma, 0U);
}

/*************************************************************************
*    @brief        根据累计圈数和物理半径模型计算实际速度
*    @param        base_speed              基准速度 (0.1RPM, 空轴时的角速度)
*    @param        cumulative_revolutions  累计圈数 (0.1圈单位)
*    @retval       实际应发送给电机的速度值 (0.1RPM)
*    @note         物理模型: ω ∝ 1/R, 维持恒线速度 V ≡ const
*                 当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位)
*                 实际速度 = 基准速度 × R₀ / R (全整数运算)
*                 卷径增大 → 角速度降低，保持废纸线速度恒定
*                 结果下限 10, 上限 30000
*    @author       Antimomy
*    @date         2026/06/06
**************************************************************************
*/
uint16_t motor_config_calc_speed(uint16_t base_speed, uint32_t cumulative_revolutions)
{
    uint32_t radius_01mm;
    uint32_t result;

    /* 计算当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位)
     * cumulative_revolutions: 0.1圈单位, t: 0.01mm 单位
     * 换算: (cumulative_rev × t) / 100 → 0.1mm 单位增量 */
    radius_01mm = (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS
                + (cumulative_revolutions * (uint32_t)MOTOR_CONFIG_PAPER_THICKNESS) / 100U;

    /* 防除零: R 至少为 R₀ (正常情况下 R >= R₀, 此处防御性编程) */
    if (radius_01mm == 0U) {
        radius_01mm = (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS;
    }

    /* 角速度 ∝ 1/R: speed = base_speed × R₀ / R */
    result = ((uint32_t)base_speed * (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS) / radius_01mm;

    /* 钳位 */
    if (result < 10U) {
        result = 10U;
    }
    if (result > 30000U) {
        result = 30000U;
    }

    return (uint16_t)result;
}

/*************************************************************************
*    @brief        根据累计圈数和物理半径模型计算实际电流
*    @param        base_current            基准电流 (mA, 空轴时的力矩电流)
*    @param        cumulative_revolutions  累计圈数 (0.1圈单位)
*    @retval       实际应发送给电机的电流值 (mA)
*    @note         物理模型: τ ∝ R, 力臂增大需更大扭矩
*                 当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位)
*                 实际电流 = 基准电流 × R / R₀ (全整数运算)
*                 卷径增大 → 力矩需求增大，防止扭矩不足导致丢步
*                 结果上限 5000, 半径乘法有防溢出保护
*    @author       Antimomy
*    @date         2026/06/06
**************************************************************************
*/
uint16_t motor_config_calc_current(uint16_t base_current, uint32_t cumulative_revolutions)
{
    uint32_t radius_01mm;
    uint32_t result;

    /* 计算当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位) */
    radius_01mm = (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS
                + (cumulative_revolutions * (uint32_t)MOTOR_CONFIG_PAPER_THICKNESS) / 100U;

    /* 防除零: R 至少为 R₀ */
    if (radius_01mm == 0U) {
        radius_01mm = (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS;
    }

    /* 防止电流计算乘法溢出 (base_current × R 需在 uint32_t 范围内)
     * 限制 R 上限 100000 (10.0m), 远超物理可能, 仍有充足余量 */
    if (radius_01mm > 100000U) {
        radius_01mm = 100000U;
    }

    /* 力矩 ∝ R: current = base_current × R / R₀ */
    result = ((uint32_t)base_current * radius_01mm) / (uint32_t)MOTOR_CONFIG_INITIAL_RADIUS;

    /* 钳位: 不超驱动器最大电流 */
    if (result > 5000U) {
        result = 5000U;
    }

    return (uint16_t)result;
}
