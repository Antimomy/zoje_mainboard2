#ifndef __MODBUS_ZDT_H__
#define __MODBUS_ZDT_H__

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** MODBUS ZDT 单次通信超时 (ms) */
#define MODBUS_ZDT_TIMEOUT_MS       500U

/** MODBUS ZDT 通信重试次数 */
#define MODBUS_ZDT_RETRY_COUNT      3U

/** ZDT 从站默认地址 */
#define MODBUS_ZDT_DEFAULT_ADDR     0x01U

/**
 * ZDT 针盒数 (内部编号 0-33: 0=零位/1 号盒, 1-33=针盒 2~34)
 * @note 共 34 个位置（含零位），BLK-036 / CHG-044 ① 由 35 降为 34
 *       协议层为 1-based 1~34：1 号盒 = 零位，0xFF = 未校准
 *       可通过 modbus_zdt_set_current_box() 外部调整当前位置
 *       环形取模、上界校验、协议入参校验均以此为唯一出处
 */
#define MODBUS_ZDT_BOX_COUNT        34U

/* ======== 转盘传动链常量 (CHG-044 §6.1 + CHG-047 可调参数) ========
 * 传动链: 电机 3200 脉冲/圈 (1.8° 步距 × 16 细分)
 *         → 外部减速箱 4:1
 *         → 链轮 17 齿, 每齿对应 2 个盒位 → 链轮一圈 = 34 盒位
 * 推导: 每盒 = 3200 × 4 ÷ 17 = 12800/17 ≈ 752.94 电机脉冲 (整数无解)
 *       整圈(34 盒) = 34 × 12800/17 = 25600 电机脉冲 = 8 电机圈 = 2 链轮圈
 *
 * 注意: 上述 3200 / 4:1 / 17 / 34 四项中, 细分、减速比、齿数三项为用户口述、
 *       无图纸佐证 (BLK-021 / BLK-028)。现场实测若与理论不符, 只改下面这一个数。
 */

/**
 * 转盘链轮整圈 (= 全部 MODBUS_ZDT_BOX_COUNT 个盒位) 对应的电机脉冲总数
 * @note 唯一可调旋钮。改此值即整链线性缩放, 所有盒位同步修正。
 *       理论值 25600 = 3200 脉冲/圈 × 4 (减速比) × 2 (整圈 8 电机圈 / 4 = 2 链轮圈)。
 *       实测反推方法见 Doc/output/3.架构/CHG-047-每盒转角可调参数设计.md §7。
 *       用 #ifndef 包裹, 允许在 Keil Target 的 C/C++ → Preprocessor Symbols 中覆盖。
 * @warning 不得据此定义"每盒脉冲"派生宏后累加 (BLK-025: 753×34=25602 漂移)
 */
#ifndef MODBUS_ZDT_ROTARY_PULSES_PER_TABLE_TURN
#define MODBUS_ZDT_ROTARY_PULSES_PER_TABLE_TURN   25600UL
#endif

/**
 * 盒号 → 距零位的绝对电机脉冲数 (四舍五入, 单次取整, 与历史路径无关)
 * @param k  内部盒号 (0-based, 0=零位, 取值 0..MODBUS_ZDT_BOX_COUNT)
 * @retval   绝对脉冲数; k=0 → 0, k=BOX_COUNT → PULSES_PER_TABLE_TURN
 * @note 纯整数表达式, 零 RAM, 无静态量。分子上界
 *       (34 × 25600 + 17) = 870 417, uint32_t 安全。
 * @warning 运动量必须用两个绝对值的差 (P_abs(to) - P_abs(from)),
 *          禁止改用 (Δk × P + N/2)/N 的增量式 — 增量式逐盒走会每圈 +2 脉冲
 */
#define MODBUS_ZDT_ROTARY_PULSES_ABS(k) \
    ((((uint32_t)(k) * MODBUS_ZDT_ROTARY_PULSES_PER_TABLE_TURN) \
      + (MODBUS_ZDT_BOX_COUNT / 2UL)) / MODBUS_ZDT_BOX_COUNT)

/** 转盘定位超时 (ms): 转盘移到指定针盒的最大允许时间 (原 600000U/600s, 2026-11-12 方向 C) */
#define MODBUS_ZDT_ROTARY_POSITION_TIMEOUT_MS   120000U
/** 转盘回零超时 (ms): 转盘寻找零位传感器的最大允许时间 (原 600000U/600s, 2026-11-12 方向 C) */
#define MODBUS_ZDT_ROTARY_ZERO_TIMEOUT_MS       120000U

/** 转盘超时原因: 未超时 */
#define MODBUS_ZDT_TIMEOUT_REASON_NONE          0U
/** 转盘超时原因: 定位超时 (移动到指定针盒超时) */
#define MODBUS_ZDT_TIMEOUT_REASON_POSITION      1U
/** 转盘超时原因: 回零超时 (寻找零位传感器超时) */
#define MODBUS_ZDT_TIMEOUT_REASON_ZERO          2U

/* ======== ~~Ch0~~ Emm 协议常量 ========
 * 📌 2026-11-12 CHG-051：本组常量现已 **CH0 + CH1 共用**（CH1 废针包裹电机
 *    同迁 Emm 私有协议），节标题不再局限于 Ch0。常量值未改。 */
#define MODBUS_ZDT_EMM_TAIL_BYTE        0x6BU   /* Emm 帧固定尾字节 */
#define MODBUS_ZDT_EMM_FUNC_SPEED       0xF6U   /* 速度模式 */
#define MODBUS_ZDT_EMM_FUNC_READ_CURRENT 0x27U  /* 读取相电流 (用户协议: Addr 26 6B) */
#define MODBUS_ZDT_EMM_FUNC_POS         0xFDU   /* 位置模式 (相对脉冲) */
#define MODBUS_ZDT_EMM_FUNC_STOP        0xFEU   /* 停止 */
#define MODBUS_ZDT_EMM_FUNC_ENABLE      0xF3U   /* 使能 */
#define MODBUS_ZDT_EMM_FUNC_DISABLE     0xF4U   /* 失能 */
#define MODBUS_ZDT_EMM_RESP_SUCCESS     0x02U   /* 成功响应码 */
#define MODBUS_ZDT_EMM_ACK_TIMEOUT_MS   200U    /* 响应超时 (ms) */
#define MODBUS_ZDT_EMM_DEFAULT_SPEED    10U     /* 默认速度 RPM (2026-11-10 由 100 下调, 仅 Flash 无效时生效) */
#define MODBUS_ZDT_EMM_DEFAULT_ACCEL    100U     /* 默认加速度档位 (0-255) */
#define MODBUS_ZDT_EMM_ACCEL_MAX        255U    /* 加速度档位最大值 */
#define MODBUS_ZDT_EMM_SYNC_IMMEDIATE   0x00U   /* 立即执行 */
#define MODBUS_ZDT_EMM_SYNC_CACHED      0x01U   /* 先缓存 */

/*
 * ZDT 驱动器 MODBUS 寄存器地址
 * ~~======== 位置模式寄存器 (仅 Ch1 使用) ========~~
 * 📌 2026-11-12 CHG-051：这两个是 **Modbus 回读寄存器**，与「位置模式」无关
 *    （CH0 的位置模式走 EMM 0xFD，不读它们）。CH1 已迁 EMM，EMM 速度模式无回读字段：
 *    - `0x0036` 只被 CH1 旧 Modbus 读路径引用，现无存活调用点；
 *    - `0x003A` 仍被诊断函数 modbus_zdt_diag_scan_addr() 下发读取（线上仍会有该帧），
 *      属遗留诊断路径，不在 CHG-051 范围内。
 *    宏值未改，保留供旧实现注释参考。
 */
#define MODBUS_ZDT_REG_STATUS       0x003AU  /* 运行状态标志 bit0=Ens_TF 使能/停止 */
#define MODBUS_ZDT_REG_POSITION     0x0036U  /* 编码器位置 (功能码 0x03, 读 3 个寄存器, 32-bit 有符号, 0.1度/计数) */

/*
 * 位置值换算
 *   ZDT 位置值单位: 0.1度, 1圈 = 360.0度 = 3600 (0.1度单位)
 *   0.1圈 = 36 (0.1度单位)
 *   累计圈数 (0.1圈单位) = pos_abs / 36
 */
#define MODBUS_ZDT_POS_TO_REV_TENTHS(pos_abs)  ((uint32_t)(pos_abs) / 36U)

/*
 * ======== 速度模式寄存器 ~~(Ch0 转盘 + Ch1 废针包裹共用)~~ ========
 * ~~@note 功能码 0x10 写多寄存器，起始地址 0x00E6，连续 5 个寄存器~~
 * ~~      写成功后立即启动运动，无需额外使能/启动命令~~
 * 📌 2026-11-12 CHG-051：本组五个寄存器宏**已无存活下发路径**，仅作历史与旧实现
 *    注释参考（旧写法以注释保留在 modbus_zdt.c 的 modbus_zdt_waste_wrap_start() 内）。
 *    CH0 转盘早已改 EMM，CH1 废针包裹亦已迁 EMM —— CH1 现行路径为 EMM 速度帧 0xF6
 *    （8 字节：[addr][0xF6][dir][spd_hi][spd_lo][acc][sync][0x6B]）。
 *    EMM 速度帧没有电流字段 ⇒ 0x00EA「最大电流」不再下发驱动器。
 *    宏值本身未改（改值属运行行为变更，须另行裁定）。
 */
#define MODBUS_ZDT_REG_SPD_DIR      0x00E6U  /* 方向: CW=0x0000 / CCW=0x0001 */
#define MODBUS_ZDT_REG_SPD_ACCEL    0x00E7U  /* 加速度: 0-65535 RPM/s */
#define MODBUS_ZDT_REG_SPD_SPEED    0x00E8U  /* 速度: 0-30000 (0.1RPM), 即 0-3000.0 RPM */
#define MODBUS_ZDT_REG_SPD_SYNC     0x00E9U  /* 同步标志: 0x0000=立即执行 / 0x0001=缓存 */
#define MODBUS_ZDT_REG_SPD_CURRENT  0x00EAU  /* ~~最大电流: 0-5000 mA, 力矩限制~~ 📌 CHG-051: 不再下发 */

/* 方向 (Ch0/Ch1 速度模式统一用 16 位) */
#define MODBUS_ZDT_DIR_CW           0x0000U  /* 正转 (顺时针) */
#define MODBUS_ZDT_DIR_CCW          0x0001U  /* 反转 (逆时针) */

/* ---- 还针(废针包裹)电机参数 ---- */
/** 废针包裹电机方向: MODBUS_ZDT_DIR_CW=正转, MODBUS_ZDT_DIR_CCW=反转 */
#define MODBUS_ZDT_WASTE_WRAP_DIR       MODBUS_ZDT_DIR_CCW
/** 转盘步进电机方向 (速度模式步进); 注意: 实际下发方向另由 motor_config.h 的 MODBUS_ZDT_ROTARY_DIR_FLIP() 决定 (CHG-042) */
#define MODBUS_ZDT_ROTARY_STEP_DIR    MODBUS_ZDT_DIR_CW
/*
 * @warning 调试用固定值覆盖开关 (Q-6, 2026-10-11 标注)
 *   下面两个宏非 0 时, cmd_dispatch.c 的 0x12 包裹启动分支会走 #if 分支,
 *   ~~直接用宏值下发~~, **完全跳过 motor_config 卷径补偿模型**:
 *       actual_speed   = MODBUS_ZDT_WASTE_WRAP_SPEED    (cmd_dispatch.c:898-903)
 *       actual_current = MODBUS_ZDT_WASTE_WRAP_CURRENT  (cmd_dispatch.c:905-909)
 *   后果: 上位机通过 0x1A 设定的速度/电流虽会写入 Flash, 但不参与实际下发。
 *   关闭条件: 把两者都改为 0U, 即恢复 motor_config_calc_speed/current() 卷径补偿。
 *   是否关闭属运行行为变更, 需 PM/用户裁定后方可改值。
 *   📌 2026-11-12 CHG-051：CH1 已迁 Emm 私有协议，「直接用宏值下发」只对速度仍成立
 *      （EMM 0xF6 有速度字段）；电流已不是可下发量 —— EMM 0xF6 无电流字段，
 *      actual_current 虽仍被赋值并传入 modbus_zdt_set_max_current()，但该函数只存
 *      结构体字段、不再下发 0x00EA（§2.6 能力丢失，已由架构披露，非缺陷）。
 *      宏值本身未改，两个宏仍为存活配置项。
 *   📌 另：上面 cmd_dispatch.c 的 898-903 / 905-909 为旧行号，行号不可靠，
 *      按符号内容定位（现位于 0x12 包裹启动分支的 #if 覆盖段内）。
 */
/** 废针包裹电机速度 (0.1RPM, 0=使用 motor_config 卷径补偿; 非0=固定覆盖, 见上方警告) */
#define MODBUS_ZDT_WASTE_WRAP_SPEED     100U
/** 废针包裹电机力矩电流 (mA, 0=使用 motor_config 卷径补偿; 非0=固定覆盖, 见上方警告) */
#define MODBUS_ZDT_WASTE_WRAP_CURRENT   150U
/** 废针包裹电机加速度 (RPM/s)
 *  @note CHG-051 §2 A-8: 该值是 Modbus 量纲 (RPM/s), 而 EMM 0xF6 的 acc 字段
 *        只有一个 uint8 档位 (0-255)。CH1 迁到 EMM 后下发前必须显式饱和钳位
 *        `(acc > 255U) ? 255U : (uint8_t)acc`, 不得直接 `(uint8_t)` 截断
 *        (1000 会被静默截成 232)。此处数值 1000U 本身不改, 改值属运行行为变更。 */
#define MODBUS_ZDT_WASTE_WRAP_ACCEL     1000U

/* 默认参数 */
#define MODBUS_ZDT_DEFAULT_ACCEL    1000U    /* 默认加速度 RPM/s (Ch1 速度模式)
                                              * 📌 CHG-051: 该 RPM/s 值下发前须饱和钳位到 EMM acc 的 uint8 档位 */

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        ZDT 电机运行状态枚举
*    @note         供 modbus_zdt_poll() 状态机使用
**************************************************************************
*/
typedef enum {
    MODBUS_ZDT_IDLE     = 0,  /* �	��闲 */
    MODBUS_ZDT_BUSY     = 1,  /* 运动中 */
    MODBUS_ZDT_DONE     = 2,  /* 运动完成 */
    MODBUS_ZDT_FAULT    = 3   /* 故障 */
} modbus_zdt_state_t;

/*************************************************************************
*    @brief        ZDT 通道编号枚举
*    @note         CH0 = RS485_CH0 (USART0), ZDT #1 转盘步进电机
*                  CH1 = RS485_CH1 (USART1), ZDT #2 废针包裹电机
**************************************************************************
*/
typedef enum {
    MODBUS_ZDT_CH0 = 0,  /* ZDT #1 转盘步进电机 */
    MODBUS_ZDT_CH1 = 1   /* ZDT #2 废针包裹电机 */
} modbus_zdt_ch_t;

/*************************************************************************
*    @brief        ZDT 转盘偏移模式枚举
*    @note         用于区分不同命令的偏移角度配置
*                  OFFSET_MODE_NORMAL: 0x10 转盘电机旋转命令
*                  OFFSET_MODE_NEEDLE: 0x16 领针复合出针命令
**************************************************************************
*/
typedef enum {
    OFFSET_MODE_NORMAL = 0,  /* 0x10 转盘电机旋转（使用 MODBUS_ZDT_OFFSET_NORMAL） */
    OFFSET_MODE_NEEDLE = 1   /* 0x16 领针复合出针（使用 MODBUS_ZDT_OFFSET_NEEDLE） */
} modbus_zdt_offset_mode_t;

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        ZDT 步进电机控制实例
*    @note         ~~通过 MODBUS RTU 协议控制 ZDT 步进电机驱动器。~~
*                 📌 2026-11-12 CHG-051：两通道现均以 Emm 私有协议短帧控制 ZDT
*                 驱动器（CH0 转盘 + CH1 废针包裹），Modbus RTU 仅残留在旧实现注释
*                 与已无存活调用点的回读函数中。
*                 Ch0 (ZDT #1 转盘): Emm 私有协议, speed_hz 单位 RPM。
*                 所有 target_box=0 回零入口均由PD1/PD2下降沿100ms内配对，或两路消抖原始
*                 电平均为0确认；
*                 普通非零盒位定位不变。
*                 ~~Ch1 (ZDT #2 废针): MODBUS 速度模式 (0x10), 寄存器 0x00E6-0x00EA。~~
*                 📌 2026-11-12 CHG-051：Ch1 (ZDT #2 废针) 已迁 Emm 私有协议，
*                 速度帧 0xF6 (8 字节) / 停止帧 0xFE / 使能 0xF3 / 失能 0xF4；
*                 不再使用 0x00E6-0x00EA 五个寄存器，也无 Modbus 回读路径。
*                 1. modbus_zdt_init() 实例化 (Ch0 不需要 MODBUS 主站)
*                 2. modbus_zdt_rotary_goto() 盒位定位并以 Emm 帧启动 (Ch0)
*                 3. modbus_zdt_waste_wrap_start/stop() 包裹电机控制 (Ch1)
*                 用户可通过 modbus_zdt_get_state() 查询状态。
*                 对于异步操作，调用方需周期性调用 modbus_zdt_poll()
*                 或在独立任务中轮询完成状态。
**************************************************************************
*/
typedef struct modbus_zdt_s {
    uint8_t                     ch;                 /* ZDT 通道 (0 或 1) */
    uint8_t                     slave_addr;         /* MODBUS 从站地址 */
    modbus_zdt_state_t          state;              /* 当前运行状态 */
    uint16_t                    current_box;         /* 当前针盒编号 (0-based: 0=零位/1 号盒, 1-33=针盒) */
    uint16_t                    target_box;          /* 目标针盒编号 (0-based: 0=零位/1 号盒, 1-33=针盒) */
    uint16_t                    speed_hz;            /* 速度: Ch0=RPM 默认 10, Ch1=0.1RPM 默认 3000
                                                       * 📌 CHG-051: Ch1 侧为旧 Modbus 存储量纲, 启动时 /10 换算成 RPM 再填 EMM 0xF6 */
    uint16_t                    dir;                 /* 运行方向: MODBUS_ZDT_DIR_CW(0) / MODBUS_ZDT_DIR_CCW(1) */
    uint16_t                    max_current_ma;      /* 最大电流 mA, Ch0=不使用(Emm无电流参数), Ch1 默认 2000 (范围 0-5000)
                                                       * 📌 CHG-051: Ch1 迁 Emm 后该值不再下发给驱动器, 仅保留存储/查询 */
    uint16_t                    accel;               /* 加速度: Ch0=档位 0-255 默认 10, Ch1=RPM/s 默认 1000 */
    uint16_t                    phase_current_ma;     /* ~~Ch1 实际相电流 (mA), 由 poll 从寄存器 0x0027 读取并更新~~
                                                       * 📌 CHG-051: 实际由 read_current_nb()/read_current_ch0_nb() 更新;
                                                       * CH1 已无存活 poll 调用点, 故「由 poll 更新」不再成立 */
    uint16_t                    waste_wrap_pulses;   /* Ch1 包裹脉冲数, 速度模式下不使用, 保留字段, 默认 800 */

    /* ---- CH0 定位时限 (CHG-044 §8.3: DONE 与 FAULT 必须两个独立时刻) ---- */
    uint32_t                    travel_time_ms;      /* DONE 截止 tick: now + 估算行程 + 500ms; 老化模式存停止 tick */
    uint32_t                    ch0_deadline_tick;   /* FAULT 截止 tick: now + position/zero_timeout_ms (§8.3) */
    uint32_t                    poll_count;          /* 巡检计数 (每次 poll +1)，仅用于日志节流 */
    uint16_t                    move_pulses;         /* 保留字段: 当前无读写 (BLK-036 后不参与判据) */
    uint16_t                    move_direction;      /* 当前运动方向 (CW/CCW), 仅诊断/日志用 */

    /* ---- CH0 盒位定位与回零状态 ---- */
    uint8_t                     ch0_target_box;      /* 目标针盒编号 (0-33, 0=零位/校准) */
    uint8_t                     ch0_box_count;       /* 保留字段: 传感器层 PD1 总盒边沿计数 */
    uint8_t                     ch0_zero_found;      /* 保留字段: 传感器层 PD2 零位状态 */
    uint8_t                     ch0_move_steps;      /* 本次定位所需 PD1 边沿数 */
    uint32_t                    ch0_edge_count;      /* 本次定位启动前 PD1 EXTI 累计总数快照 */
    uint8_t                     ch0_prev_box_det;    /* 弃用: PD1 边沿检测遗留, 恒 0 */
    uint8_t                     ch0_is_timed;        /* 1=位置偏移定时, 0=普通传感器, 2=业务双传感器回零 */
    uint8_t                     ch0_home_sensor_state; /* 双传感器模式: PD1/PD2上次状态 + 首个触发源 */
    uint8_t                     ch0_enabled;         /* CH0 使能状态标志 (1=已使能, 0=未使能) */
    uint8_t                     ch0_offset_mode;     /* 偏移模式 (OFFSET_MODE_NORMAL 或 OFFSET_MODE_NEEDLE) */
    uint8_t                     ch0_need_offset;     /* 1=到位后需要偏移, 0=不需要偏移 */
    uint8_t                     ch0_aging_active;    /* 1=老化模式（持续旋转，定时停止，传感器不干预） */
    uint8_t                     ch0_timeout_reason;  /* 超时原因 (MODBUS_ZDT_TIMEOUT_REASON_*), poll 设置, notify 读取 */
    uint32_t                    ch0_motion_generation; /* CH0启动代次；急停作废旧代次，poll据此取消旧运动 */

    /* ---- 超时配置 (CH0 转盘, 可运行时配置并通过 Flash 持久化) ---- */
    uint32_t                    position_timeout_ms; /* 针盒定位超时 (ms), 默认 120000 */
    uint32_t                    zero_timeout_ms;     /* 回零超时 (ms), 默认 120000 */

    /* ---- ~~CH1 MODBUS~~ CH1 并发控制 ----
     * 📌 2026-11-12 CHG-051：CH1 已无 Modbus 写事务，modbus_busy 现仅作 EMM 事务
     *    「忙」门控使用（语义未变：1=事务进行中）。ch1_stop_count 服务的是
     *    poll() 中已不可达的「连续 3 次读到 0 转速 → DONE」分支，字段保留不删。 */
    uint8_t                     modbus_busy;         /* ~~CH1 MODBUS 写事务忙标志~~ 现为 CH1 EMM 事务忙标志: 1=进行中, poll 跳过读 */
    uint8_t                     ch1_stop_count;      /* CH1 连续读到 0 转速的次数, 用于去抖判定电机停止 */
} modbus_zdt_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 ZDT MODBUS 控制实例
*    @param        zdt         ZDT 控制实例指针
*    @param        ch          ZDT 通道编号 (MODBUS_ZDT_CH0 或 MODBUS_ZDT_CH1)
*    @param        slave_addr  MODBUS 从站地址 (1-247, 默认 MODBUS_ZDT_DEFAULT_ADDR)
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 参数无效或初始化失败
*    @note         CH1 内部创建 modbus_rtu_master 实例并注入 rs485_multi 收发回调。
*                 CH0 仅存储参数，不创建 MODBUS 主站（使用 Emm 协议直接 RS-485）。
*                 必须在 rs485_multi_init() 之后调用。
*                 CH0 → RS485_CH0 (USART0), CH1 → RS485_CH1 (USART1)
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t modbus_zdt_init(modbus_zdt_t *zdt, modbus_zdt_ch_t ch,
                           uint8_t slave_addr);

/*************************************************************************
*    @brief        转盘旋转至指定针盒编号（目标为0时统一双传感器回零）
*    @param        zdt          ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @param        target_box   目标针盒编号 (0-33, 0=零位, 1-33=针盒)
*    @param        offset_mode  偏移模式 (OFFSET_MODE_NORMAL 或 OFFSET_MODE_NEEDLE)
*    @retval       pdPASS 命令发送成功，电机开始旋转
*    @retval       pdFAIL 参数无效、电机忙、或未校准(需先 rotary_goto(0))
*    @note         target_box == 0 时使用PD1/PD2下降沿100ms配对，或两路消抖原始电平均为0；
*                 modbus_zdt_rotary_goto_dual_sensor_home() 保留为兼容入口。
*                 target_box != 0 的普通盒位定位逻辑与判据保持现状。
*                 方向 = zdt->dir (已含整机取反，不得再套 FLIP)。
*                 - 仅支持 CH0 (ZDT #1 转盘电机)
*                 调用后需周期性调用 modbus_zdt_poll() 判断运动是否完成。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/06/11 CHG-028: 增加 offset_mode 参数支持偏移角度
*    @date         2026/11/13 CHG-054: 领针/补针新增专用双传感器回零入口
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_goto(modbus_zdt_t *zdt, uint8_t target_box,
                                   modbus_zdt_offset_mode_t offset_mode);

/*************************************************************************
*    @brief        双传感器回零兼容入口
*    @param        zdt          ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @param        offset_mode  偏移模式（与现有回零入口保持兼容）
*    @retval       pdPASS 命令发送成功，电机开始回零或已确认零位
*    @retval       pdFAIL 参数无效、电机忙或命令发送失败
*    @note         所有回零入口统一采用混合判据：PD1、PD2下降沿在100ms内配对，
*                 或两路消抖原始电平均为0。
*                  普通 modbus_zdt_rotary_goto() 的 target_box=0 也执行相同判据。
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_goto_dual_sensor_home(
    modbus_zdt_t *zdt, modbus_zdt_offset_mode_t offset_mode);

/*************************************************************************
*    @brief        转盘相对位置移动 (Emm 位置模式, CH0 专用)
*    @param        zdt      ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @param        dir      方向 (CW/CCW)
*    @param        pulses    脉冲数 (32-bit)
*    @param        speed_rpm 运行速度 (RPM, 1-3000)
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效或电机忙
*    @note         通过 RS-485 发送 Emm 位置模式帧 (13B)。
*                 帧格式: [Addr][0xFD][Dir][SpeedH][SpeedL][Acc]
*                         [Pulse3][Pulse2][Pulse1][Pulse0][Mode][Sync][0x6B]
*                 脉冲/转 = 3200 (1.8°步进电机, 16细分)。
*                 驱动器内部闭环自动完成定位，通过 ch0_is_timed 定时等待完成。
*    @author       Antimomy
*    @date         2026/06/04
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_position(modbus_zdt_t *zdt, uint16_t dir,
                                       uint32_t pulses, uint16_t speed_rpm);

/*************************************************************************
*    @brief        废针包裹电机启动
*    @param        zdt  ZDT 控制实例指针（须为 MODBUS_ZDT_CH1）
*    @retval       pdPASS 启动成功
*    @retval       pdFAIL 参数无效或通道不匹配
*    @note         仅支持 CH1 (ZDT #2 废针包裹电机)。
*                 ~~配置包裹运动参数（速度/力矩/距离），启动电机旋转。~~
*                 ~~调用后需周期性调用 modbus_zdt_poll() 查询状态。~~
*                 📌 2026-11-12 CHG-051：现以 EMM 速度帧 0xF6 启动
*                 （[addr][0xF6][dir][spd_hi][spd_lo][acc][sync][0x6B]），只带
*                 方向/速度/加速度，**不再有力矩（电流）与距离参数**（见 §2.6 能力丢失）。
*                 且全工程无任何调用点把 &g_cmd_zdt_wrap 传给 modbus_zdt_poll()，
*                 「调用后周期性 poll 查询状态」不成立；状态只能由上层主动查询。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t modbus_zdt_waste_wrap_start(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        废针包裹电机停止
*    @param        zdt  ZDT 控制实例指针
*    @retval       pdPASS 停止命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         Ch0 委托给 modbus_zdt_rotary_stop() (Emm 停止帧)。
*                 ~~Ch1: 写 0x9800 到 0x00FE 急停命令寄存器。~~
*                 ~~0x9800: 高字节 0x98=停止命令码, 低字节 0x00=立即执行。~~
*                 📌 2026-11-14：Ch1 已改发 Emm 停止帧
*                 [addr][0xFE][0x98][sync][0x6B]，与 Ch0 共用 ACK+重试接口。
*                 任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t modbus_zdt_waste_wrap_stop(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        ZDT 紧急停止
*    @param        zdt  ZDT 控制实例指针
*    @retval       pdPASS 紧急停止命令发送成功
*    @retval       pdFAIL 通信失败
*    @note         Ch0: 通过 RS-485 发送 Emm 停止帧，等待 ACK 并最多重发 3 次。
*                 ~~Ch1: 写 0x9800 到 0x00FE 急停命令寄存器。~~
*                 📌 2026-11-14：Ch1 同样通过 ACK+重试停止接口。
*                 任何状态均可调用。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_emergency_stop(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        轮询 ZDT 电机状态
*    @param        zdt  ZDT 控制实例指针
*    @retval       None
*    @note         CH0 (Emm 速度模式, 传感器定位): 读取 PD2 零位/PD1 盒边沿传感器,
*                 到达目标盒号后通过共享 ACK+重试接口发送 Emm 停止帧。
*                 ~~CH1 (MODBUS 速度模式): 发送 MODBUS 读保持寄存器查询状态寄存器。~~
*                 📌 2026-11-12 CHG-051：CH1 已迁 Emm 私有协议，且本函数实际
*                 **不会被用于 CH1** —— 全工程无任何调用点把 &g_cmd_zdt_wrap 传给
*                 modbus_zdt_poll()，故该分支不可达（详见 modbus_zdt.c 内同处注释）。
*                 CH1 无位置/状态回读（EMM 速度模式无回读字段）。
*                 根据状态更新 state。
*                 应在周期性任务中调用（建议 10ms 周期）。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void modbus_zdt_poll(modbus_zdt_t *zdt);

uint16_t modbus_zdt_read_current_nb(void);
uint16_t modbus_zdt_read_current_ch0_nb(modbus_zdt_t *zdt);
uint16_t modbus_zdt_read_speed_nb(void);
bool     modbus_zdt_read_position_nb(int32_t *pos);

/*************************************************************************
*    @brief        获取当前 ZDT 电机运行状态
*    @param        zdt  ZDT 控制实例指针
*    @retval       当前状态枚举值
*    @note         线程安全（仅读取结构体成员）。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
modbus_zdt_state_t modbus_zdt_get_state(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        全部 ZDT 通道紧急停止
*    @param        None
*    @retval       None
*    @note         同时对 ZDT #1 (CH0) 和 ZDT #2 (CH1) 发送紧急停止指令。
*                 供紧急停止 (0xF0) 处理使用。
*                 任何状态均可调用，内部忽略通信失败。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
void modbus_zdt_emergency_stop_all(void);

/*************************************************************************
*    @brief        诊断：扫描 MODBUS 从站地址 0x01~0x07
*    @note         依次尝试地址 1~7 读状态寄存器 0x003A，打印在线地址。
*                  扫描完成后恢复默认地址。
**************************************************************************
*/
void modbus_zdt_diag_scan_addr(void);

/*************************************************************************
*    @brief        ZDT 转盘电机停止 (CH0 专用)
*    @param        zdt  ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @retval       pdPASS 停止命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         通过 RS-485 直接发送 Emm 停止帧。
*                 任何状态均可调用，调用后状态强制置为 IDLE。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_stop(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        设置 ZDT 电机运行速度
*    @param        zdt       ZDT 控制实例指针
*    @param        speed_hz  Ch0: 运行速度 (RPM), Ch1: 运行速度 (0.1RPM), 允许范围 1-30000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*                 忙时返回 pdFAIL 以避免运行中参数冲突。
*                 Ch0: 速度单位为 RPM (Emm 协议直接使用)。
*                 ~~Ch1: 速度单位为 0.1RPM (MODBUS 寄存器单位)。~~
*                 📌 2026-11-12 CHG-051：「0.1RPM」只是本结构体 speed_hz 字段的
*                 内部存储量纲（沿用旧 Modbus 寄存器单位，未改值），并非下发量纲。
*                 CH1 迁 EMM 后，start() 内以 speed_hz / 10U 换算成 RPM 填入
*                 EMM 速度帧 0xF6 的 spd 字段，故 0.1RPM 单位仅对旧实现有效。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_set_speed(modbus_zdt_t *zdt, uint16_t speed_hz);

/*************************************************************************
*    @brief        设置 ZDT 电机运行方向
*    @param        zdt   ZDT 控制实例指针
*    @param        dir   运行方向: MODBUS_ZDT_DIR_CW(0) 或 MODBUS_ZDT_DIR_CCW(1)
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_dir(modbus_zdt_t *zdt, uint16_t dir);

/*************************************************************************
*    @brief        设置 ZDT 转盘定位超时 (ms)
*    @param        zdt         ZDT 控制实例指针
*    @param        timeout_ms  定位超时 (ms), 范围 1-65535000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_position_timeout(modbus_zdt_t *zdt, uint32_t timeout_ms);

/*************************************************************************
*    @brief        设置 ZDT 转盘回零超时 (ms)
*    @param        zdt         ZDT 控制实例指针
*    @param        timeout_ms  回零超时 (ms), 范围 1-65535000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_zero_timeout(modbus_zdt_t *zdt, uint32_t timeout_ms);

/*************************************************************************
*    @brief        获取 ZDT 电机运行速度
*    @param        zdt  ZDT 控制实例指针
*    @retval       ~~Ch0: 当前速度 (RPM), Ch1: 当前速度 (0.1RPM)~~
*                  📌 2026-11-12 CHG-051: Ch0 当前速度 (RPM)；Ch1 仍按 0.1RPM 存储，
*                  但该值只是本实例字段的旧量纲，与 EMM 下发无关。
*    @note         None
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
uint16_t modbus_zdt_get_speed(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        设置 ZDT 电机最大电流 (力矩限制)
*    @param        zdt           ZDT 控制实例指针
*    @param        current_ma    最大电流 (mA), 范围 0-5000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         ~~Ch0/Ch1 速度模式: 直接写入 0x00EA 电流限制寄存器。~~
*                  📌 2026-11-12 CHG-051：本函数**只把参数存进 zdt->max_current_ma**，
*                  从不下发任何寄存器（原描述与实现不符，实现见 modbus_zdt.c 的
*                  modbus_zdt_set_max_current()）。两通道现均为 EMM 协议，EMM 速度帧
*                  无电流字段 ⇒ 该值当前不参与驱动器限流，仅保留供查询/日志。
*                  仅在电机 IDLE 状态可修改。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_set_max_current(modbus_zdt_t *zdt, uint16_t current_ma);

/*************************************************************************
*    @brief        获取 ZDT 电机最大电流
*    @param        zdt  ZDT 控制实例指针
*    @retval       当前最大电流 (mA)
*    @note         None
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t modbus_zdt_get_max_current(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        获取 ZDT 电机实际相电流
*    @param        zdt  ZDT 控制实例指针
*    @retval       ~~当前实际相电流 (mA), 由 poll 周期性从寄存器 0x0027 更新~~
*                  📌 2026-11-12 CHG-051: 当前实际相电流 (mA)。0x0027 的读取实际发生在
*                  modbus_zdt_read_current_nb() / modbus_zdt_read_current_ch0_nb() 内，
*                  不是 modbus_zdt_poll()；CH1 侧现存无存活采样调用点，故该值可能长期
*                  保持初值 0（不代表驱动器实时电流）。
*    @note         与 modbus_zdt_get_max_current() 不同, 此函数返回的是
*                 驱动器上报的实际运行相电流, 而非设定的电流限制值。
*                 仅在 CH1 (废针包裹电机) 上有效, CH0 返回 0。
*    @author       Antimomy
*    @date         2026/06/13
**************************************************************************
*/
uint16_t modbus_zdt_get_phase_current(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        设置 ZDT 电机加速度
*    @param        zdt         ZDT 控制实例指针
*    @param        accel       Ch0: 加速度档位 (0-255), Ch1: 加速度 (RPM/s, 1-65535)
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*                 Ch0: accel 为 Emm 协议档位, 越大加速越快。
*                 Ch1: 允许 accel=0 (直接启动), 不建议使用 0。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_set_accel(modbus_zdt_t *zdt, uint16_t accel);

/*************************************************************************
*    @brief        获取 ZDT 电机加速度
*    @param        zdt  ZDT 控制实例指针
*    @retval       当前加速度 (RPM/s)
*    @note         None
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t modbus_zdt_get_accel(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        设置废针包裹脉冲数
*    @param        zdt    ZDT 控制实例指针 (须为 MODBUS_ZDT_CH1)
*    @param        pulses 包裹运行脉冲数, 允许范围 >= 1
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         速度模式下此参数不参与实际控制, 保留用于兼容。
*                 仅在电机 IDLE 状态可修改。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_wrap_pulses(modbus_zdt_t *zdt, uint16_t pulses);

/*************************************************************************
*    @brief        获取废针包裹脉冲数
*    @param        zdt  ZDT 控制实例指针
*    @retval       当前包裹脉冲数 (速度模式下仅作参考)
*    @note         速度模式下此值不参与实际控制。
*    @author       Antimomy
*    @date         2026/06/01
**************************************************************************
*/
uint16_t modbus_zdt_get_wrap_pulses(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        获取转盘当前绝对针盒位置
*    @param        None
*    @retval       0xFF = 未校准 (需先执行回零)
*    @retval       0 = 零位/校准位
*    @retval       1-33 = 内部盒 1-33 (协议 1-based 时为 2~34 号盒)
*    @note         全局变量，线程安全（uint8_t 原子读取）。
*    @author       Antimomy
*    @date         2026/06/04
**************************************************************************
*/
uint8_t modbus_zdt_get_current_box(void);

/*************************************************************************
*    @brief        外部设置转盘当前绝对针盒位置
*    @param        box 当前针盒编号 (0=零位, 1-33=针盒, 0xFF=未校准)
*    @retval       None
*    @note         用于上电后已知位置时跳过校准、或手动校正位置。
*                 传入 0xFF 强制回到未校准状态，下次 rotary_goto(非0) 将拒绝执行。
*    @author       Antimomy
*    @date         2026/06/04
**************************************************************************
*/
void modbus_zdt_set_current_box(uint8_t box);

/*************************************************************************
*    @brief        查询转盘是否已通过零位传感器完成校准
*    @param        None
*    @retval       0 = 未校准（上电默认，或急停/停止后清零）
*    @retval       1 = 已校准（poll 校准模式成功时置位）
*    @note         全局持久标志：在校准成功时置 1，急停/主动停止/超时时清零，
*                 表示"曾经完成过零位校准"。清零时 g_ch0_current_box 同步置
*                 0xFF (CHG-044 §7.3, 运动被打断即位置信念失效)。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
uint8_t modbus_zdt_is_calibrated(void);

/*************************************************************************
*    @brief        读取 ZDT 实时位置 (编码器反馈)
*    @param        zdt       ZDT 实例指针 (须为 MODBUS_ZDT_CH1)
*    @param        position  输出: 32-bit 有符号位置值 (分辨率 0.1度)
*    @retval       pdPASS 读取成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         ~~通过 MODBUS 功能码 0x03 读取寄存器 0x0036 (3 个寄存器)。~~
*                 ~~regs[0]=方向, regs[1]=高16位, regs[2]=低16位。~~
*                 📌 2026-11-12 CHG-051：CH1 已迁 Emm 私有协议，EMM 速度模式无位置
*                 回读字段；实现侧仍保留旧 Modbus 读 0x0036 的代码路径，但当前
*                 无存活调用点（task_sensor.c 内该采样调用已被注释关闭）。
*                 本函数不得用于 CH0（EMM 定位由 ch0_is_timed 判定，不读编码器）。
*                 累计圈数 (0.1圈单位) = MODBUS_ZDT_POS_TO_REV_TENTHS(|position|)
*                 仅支持 CH1 (ZDT 废针包裹电机)。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
BaseType_t modbus_zdt_read_position(modbus_zdt_t *zdt, int32_t *position);

/*************************************************************************
*    @brief        ZDT CH0 使能 (Emm 协议 0xF3)
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH0)
*    @retval       pdPASS 使能命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         发送 Emm 使能命令，帧格式: [Addr][0xF3][0x01][0x00][0x6B]
*                 成功后设置 ch0_enabled = 1。
*                 根据实测，ZDT 闭环步进电机必须先使能才能响应位置命令 (0xFD)。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
BaseType_t modbus_zdt_enable_ch0(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        ZDT CH0 失能 (Emm 协议 0xF4)
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH0)
*    @retval       pdPASS 失能命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         发送 Emm 失能命令，帧格式: [Addr][0xF4][0x00][0x00][0x6B]
*                 成功后设置 ch0_enabled = 0。
*                 失能后电机解除锁定，可手动转动。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
BaseType_t modbus_zdt_disable_ch0(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        ZDT CH0 连续旋转模式启动（老化测试）
*    @param        zdt          ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @param        duration_ms  老化持续时长 (ms)
*    @retval       pdPASS 启动成功
*    @retval       pdFAIL 参数无效或电机忙
*    @note         发送 Emm 速度命令，电机持续旋转直到以下条件之一满足：
*                 - 老化时长到期（modbus_zdt_poll 自动检测并停止）
*                 - 外部调用 modbus_zdt_emergency_stop / modbus_zdt_rotary_stop
*                 老化模式下 modbus_zdt_poll 不依赖传感器判断停止。
*                 调用后需周期性调用 modbus_zdt_poll() 使定时停止生效。
*    @author       Antimomy
*    @date         2026/06/12
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_aging_start(modbus_zdt_t *zdt, uint32_t duration_ms);

/*************************************************************************
*    @brief        ZDT CH1 使能 ~~(MODBUS 0x10 写多寄存器 0x00F3)~~
*                  📌 2026-11-12 CHG-051: 已改 Emm 协议 0xF3
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH1)
*    @retval       pdPASS 使能命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         ~~写 regs[0]=0xAB01, regs[1]=0x0000 到 0x00F3。~~
*                  📌 2026-11-12 CHG-051：改发 Emm 使能帧
*                  [addr][0xF3][0x01][0x00][0x6B]，走 emm_ch_send_and_check()，
*                  需等 ACK 0x02（200 ms 超时）。原 Modbus 写法已以注释保留在
*                  modbus_zdt_enable_ch1() 函数体内。
*                  使能后电机进入锁定状态，保持力矩。
*    @author       Code Agent
*    @date         2026/06/25
**************************************************************************
*/
BaseType_t modbus_zdt_enable_ch1(modbus_zdt_t *zdt);

/*************************************************************************
*    @brief        ZDT CH1 失能 ~~(MODBUS 0x10 写多寄存器 0x00F3)~~
*                  📌 2026-11-12 CHG-051: 已改 Emm 协议 0xF4
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH1)
*    @retval       pdPASS 失能命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         ~~写 regs[0]=0xAB00, regs[1]=0x0000 到 0x00F3。~~
*                  📌 2026-11-12 CHG-051：改发 Emm 失能帧
*                  [addr][0xF4][0x00][0x00][0x6B]，走 emm_ch_send_and_check()，
*                  需等 ACK 0x02（200 ms 超时）。原 Modbus 写法已以注释保留在
*                  modbus_zdt_disable_ch1() 函数体内。
*                  失能后电机彻底释放轴（松轴），可手动自由转动。
*    @author       Code Agent
*    @date         2026/06/25
**************************************************************************
*/
BaseType_t modbus_zdt_disable_ch1(modbus_zdt_t *zdt);

#ifdef __cplusplus
}
#endif

#endif /* __MODBUS_ZDT_H__ */
