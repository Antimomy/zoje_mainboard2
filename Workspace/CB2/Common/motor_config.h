#ifndef __MOTOR_CONFIG_H__
#define __MOTOR_CONFIG_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义（现场可调参数，修改后重新编译即可） ======== */

/** 废针电机基准速度 (0.1RPM 单位, 1500 = 150.0 RPM, 累计圈数=0 时的速度) */
#define MOTOR_CONFIG_BASE_SPEED          15U

/** 废针电机基准力矩电流 (mA, 累计圈数=0 时的电流) */
#define MOTOR_CONFIG_BASE_CURRENT        150U

/** 参数页总字数 (motor_config 8 words = 32B, print_code 已独立到 0x08046000) */
#define MOTOR_CONFIG_PAGE_WORDS     8U

/* ---- motor_config Flash 存储布局 (参数页内, offset 0 起, 共 8 words) ---- */
/** motor_config 数据起始 word 索引（print_code 已独立，本页从 word 0 起） */
#define MOTOR_CONFIG_WORD_IDX_CH1   0U   /* CH1 speed:16 | CH1 current:16 */
/** motor_config 累计圈数所在 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_REV   1U   /* CH1 cumulative_revolutions:32 */
/** 电机运行方向 word 索引 (CH1 dir:16 | CH0 dir:16) */
#define MOTOR_CONFIG_WORD_IDX_DIR   2U
/** CH0 参数 word 索引 (CH0 speed:16 | CH0 current:16) */
#define MOTOR_CONFIG_WORD_IDX_CH0   3U
/** motor_config magic 所在 word 索引 */
#define MOTOR_CONFIG_WORD_IDX_MAGIC 4U
/** ZDT 转盘 timeout 所在 word 索引 (position_timeout_s:16 | zero_timeout_s:16, 单位秒) */
#define MOTOR_CONFIG_WORD_IDX_ZDT_TO 5U

/** POS/JOY timeout 所在 word 索引 (POS timeout_s:16 | JOY timeout_s:16, 单位秒) */
#define MOTOR_CONFIG_WORD_IDX_DC_TO   6U

/** VIB duration 所在 word 索引 (VIB duration_ms:16 | reserved:16, 单位毫秒) */
#define MOTOR_CONFIG_WORD_IDX_VIB_DUR 7U

/* ---- 物理半径模型: 累计圈数→半径→速度/力矩补偿 ---- */
/**
 * 物理模型:
 *   废纸卷当前半径:  R = R₀ + N × t
 *     R₀: 初始卷径 (空轴半径, 0.1mm 单位, 如 100 = 10.0mm)
 *     t:  纸张厚度 (0.01mm 单位, 如 8 = 0.08mm/层)
 *     N:  累计圈数 = cumulative_revolutions / 10
 *
 *   速度补偿 (维持恒线速度):
 *     V = ω × R ≡ const,  即 ω ∝ 1/R
 *     实际速度 = 基准速度 × (R₀ / R)
 *     卷径越大 → 角速度越小，保持废纸线速度恒定，避免撕纸/堆纸
 *
 *   力矩补偿 (力臂增大需更大扭矩):
 *     τ ∝ R  (力臂 = 卷径)
 *     实际电流 = 基准电流 × (R / R₀)
 *     卷径越大 → 力矩需求越大，防止扭矩不足导致丢步
 *
 *   参数调优:
 *     现场只需调整 R₀ (空轴半径) 和 t (纸张厚度) 两个物理量,
 *     无需理解抽象的线性系数。全整数运算，避免浮点。
 *
 *   量纲说明:
 *     cumulative_revolutions 单位: 0.1圈
 *     R₀ 单位: 0.1mm, t 单位: 0.01mm
 *     内部统一到 0.1mm: R = R₀ + (cumulative_rev × t) / 100
 */

/** 初始卷径 (0.1mm 单位, 100 = 10.0mm 空轴半径) */
#define MOTOR_CONFIG_INITIAL_RADIUS       100U

/** 纸张厚度 (0.01mm 单位, 8 = 0.08mm/层, 常见热敏纸 ~0.06-0.10mm/层) */
#define MOTOR_CONFIG_PAPER_THICKNESS      8U

/** 累计圈数 Flash 存储周期 (单位: 0.1圈, 100 = 10.0圈)
 *  @deprecated 已废弃, 全工程无引用点 (Q-7, 2026-10-11 确认)。
 *              实际保存时机为 CH1 每次 DONE 无条件写 Flash
 *              (task_motor_ctrl.c 存圈数调用点), 并不按本周期节流。
 *              改本宏无任何效果; 若需恢复节流以降低 Flash 磨损, 需另行派单。 */
#define MOTOR_CONFIG_FLASH_SAVE_INTERVAL_REV  100U

/* ---- 转盘偏移角度配置 ---- */
/**
 * ZDT 转盘旋转偏移角度（0x10 转盘电机旋转）
 * @note 单位: 度 (°), 支持小数点后 1 位精度
 *       到达针盒后顺时针偏移该角度
 *       角度转脉冲数公式: pulses = (angle * 3200) / 360
 *       1 圈 = 3200 脉冲 = 360°
 *       默认 0.0° (无偏移), 可根据实际机械结构调整
 *       当前值 0.0° 表示关闭到位后偏移 (变更 CHG-TBD), 恢复偏移只需改回角度
 */
#define MODBUS_ZDT_OFFSET_NORMAL  0.0f

/**
 * 转盘 CH0 方向反转: 0=正常(默认), 1=反转. 仅影响 CH0 转盘, 不影响 CH1 废针电机
 * @note CHG-042: 除 0x10 的 2B 步数模式 (cmd_dispatch.c 内联判断) 外, 再覆盖
 *       CH0 的初始化默认方向、Flash 有效方向、未校准回零方向
 *       (modbus_zdt.c), 上述三处经 MODBUS_ZDT_ROTARY_DIR_FLIP() 取反,
 *       使 Flash 有效的现场老设备同样反转。
 */
#define MODBUS_ZDT_ROTARY_DIR_INVERT  1

/**
 * CH0 方向取反 (CW <-> CCW), 是否生效由 MODBUS_ZDT_ROTARY_DIR_INVERT 决定
 * @note 纯编译期表达式, 不占 RAM, 不改结构体。方向编码 CW=0 / CCW=1, 故按 0/非0 互换。
 *       本头文件属 Common 层, 不引用 Drivers/modbus_zdt.h 的方向常量, 避免反向依赖。
 */
#if (MODBUS_ZDT_ROTARY_DIR_INVERT != 0)
#define MODBUS_ZDT_ROTARY_DIR_FLIP(d)  (((d) != 0U) ? 0U : 1U)
#else
#define MODBUS_ZDT_ROTARY_DIR_FLIP(d)  (d)
#endif

/**
 * ZDT 转盘旋转偏移角度（0x16 领针复合出针）
 * @note 单位: 度 (°), 支持小数点后  1 位精度
 *       到达针盒后顺时针偏移该角度
 *       角度转脉冲数公式: pulses = (angle * 3200) / 360
 *       默认 0.0° (无偏移), 可根据实际机械结构调整
 *       当前值 0.0° 表示关闭到位后偏移 (变更 CHG-TBD), 恢复偏移只需改回角度
 */
#define MODBUS_ZDT_OFFSET_NEEDLE  0.0f

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        保存废针电机全部配置到 Flash (速度 + 电流 + 累计圈数)
*    @param        speed                   速度 (0.1RPM 单位, 范围 1-30000)
*    @param        current_ma              力矩电流 (mA, 范围 1-5000)
*    @param        cumulative_revolutions  累计圈数 (32-bit, 0.1圈单位, 掉电保持)
*    @retval       true  保存成功
*    @retval       false Flash 写入失败
*    @note         按布局读写 Flash(8 words, magic 在 word[4], ZDT_TO 在 word[5],
*                 DC_TO 在 word[6], VIB_DUR 在 word[7])。
*                 print_code 已独立到 0x08046000（OTA_DATA 区内），本页只存 motor_config 数据。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_save(uint16_t speed, uint16_t current_ma, uint32_t cumulative_revolutions);

/*************************************************************************
*    @brief        从 Flash 加载废针电机全部配置
*    @param        speed                   输出: 速度 (0.1RPM), Flash 无效时返回默认值
*    @param        current_ma              输出: 力矩电流 (mA), Flash 无效时返回默认值
*    @param        cumulative_revolutions  输出: 累计圈数 (0.1圈单位), Flash 无效时返回 0
*    @retval       true  Flash 数据有效
*    @retval       false magic 不匹配, 已填入默认值
*    @note         通过 motor_magic (0xBEEFCAFF) 判断数据有效性。
*                 首次上电或从未保存过时自动使用默认值。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_load(uint16_t *speed, uint16_t *current_ma, uint32_t *cumulative_revolutions);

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
                           uint16_t vib_duration_ms);

/*************************************************************************
*    @brief        从 Flash 加载两路电机全部配置 (含 POS/JOY/VIB 持久化)
*    @param        ch1_speed               输出: CH1 速度
*    @param        ch1_current              输出: CH1 电流
*    @param        ch1_rev                  输出: CH1 累计圈数
*    @param        ch1_dir                  输出: CH1 方向
*    @param        ch0_dir                  输出: CH0 方向
*    @param        ch0_speed               输出: CH0 速度
*    @param        ch0_current             输出: CH0 电流
*    @param        ch0_position_timeout_s  输出: CH0 定位超时 (秒), Flash 无效时返回默认值
*    @param        ch0_zero_timeout_s      输出: CH0 回零超时 (秒), Flash 无效时返回默认值
*    @param        pos_timeout_s           输出: POS 定位电机超时 (秒), Flash 无效时返回默认 50
*    @param        joy_timeout_s           输出: JOY 拨杆电机超时 (秒), Flash 无效时返回默认 50
*    @param        vib_duration_ms         输出: VIB 震动电机时长 (毫秒), Flash 无效时返回默认 60000
*    @retval       true  Flash 数据有效
*    @retval       false magic 不匹配, 已填入默认值
*    @note         通过 motor_magic 判断数据有效性。
*                 ZDT_TO word[5] 在 magic 之后，旧版 Flash 无此字段时使用默认值。
*                 DC_TO word[6], VIB_DUR word[7] 同理，旧版无此字段时返回默认值。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
bool motor_config_load_all(uint16_t *ch1_speed, uint16_t *ch1_current, uint32_t *ch1_rev,
                           uint16_t *ch1_dir, uint16_t *ch0_dir,
                           uint16_t *ch0_speed, uint16_t *ch0_current,
                           uint16_t *ch0_position_timeout_s, uint16_t *ch0_zero_timeout_s,
                           uint16_t *pos_timeout_s, uint16_t *joy_timeout_s,
                           uint16_t *vib_duration_ms);

/*************************************************************************
*    @brief        重置累计圈数为零并保存到 Flash
*    @param        None
*    @retval       true  保存成功
*    @retval       false Flash 写入失败
*    @note         换针带(更换废纸卷)时调用，清零累计圈数。
*                 内部先加载当前 speed/current，以 rev=0 写回。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool motor_config_reset_revolutions(void);

/*************************************************************************
*    @brief        根据累计圈数和物理半径模型计算实际速度
*    @param        base_speed              基准速度 (0.1RPM, 空轴时的角速度)
*    @param        cumulative_revolutions  累计圈数 (0.1圈单位)
*    @retval       实际应发送给电机的速度值 (0.1RPM)
*    @note         物理模型: ω ∝ 1/R, 维持恒线速度 V ≡ const
*                 当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位)
*                 实际速度 = 基准速度 × R₀ / R
*                 含义: 基准速度 = 空轴角速度, 卷径增大后自动降速
*                 结果下限 10 (1.0 RPM), 上限 30000
**************************************************************************
*/
uint16_t motor_config_calc_speed(uint16_t base_speed, uint32_t cumulative_revolutions);

/*************************************************************************
*    @brief        根据累计圈数和物理半径模型计算实际电流
*    @param        base_current            基准电流 (mA, 空轴时的力矩电流)
*    @param        cumulative_revolutions  累计圈数 (0.1圈单位)
*    @retval       实际应发送给电机的电流值 (mA)
*    @note         物理模型: τ ∝ R, 力臂增大需更大扭矩
*                 当前半径 R = R₀ + (cumulative_rev × t) / 100 (0.1mm 单位)
*                 实际电流 = 基准电流 × R / R₀
*                 含义: 基准电流 = 空轴力矩, 卷径增大后自动增大力矩
*                 结果上限 5000 (不超驱动器最大值)
**************************************************************************
*/
uint16_t motor_config_calc_current(uint16_t base_current, uint32_t cumulative_revolutions);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_CONFIG_H__ */
