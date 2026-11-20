#ifndef __MOTOR_VIB_H__
#define __MOTOR_VIB_H__

#include <stdint.h>

#include "motor_tb67h450.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        VIB 振动电机运行状态枚举
*    @note         供 Task_MotorCtrl 状态机巡检使用
**************************************************************************
*/
typedef enum {
    MOTOR_VIB_IDLE    = 0,  /* 空闲 */
    MOTOR_VIB_RUNNING = 1,  /* 振动运行中 */
    MOTOR_VIB_DONE    = 2   /* 振动完成 */
} motor_vib_state_t;

/* ======== 常量定义 ======== */

/* 默认振动时长 (ms)，60000ms = 60s
 * ⚠️ 毫秒域量程上限为 65534（65535 = 0xFFFF 是 Flash「从未写入」哨兵，不可用），当前值已占 91.5%。
 *    本宏 ×3 = 180000ms 超出 uint16 毫秒域，硬写常量会在多处 uint16 形参/出参处被静默截断为
 *    48928ms（48.9s，比现值更短，且 armcc 默认不报警）。若确需更长时长，须先扩宽毫秒域
 *    （Flash word[7] 高 16 位为保留位 + `0x1E` 协议 2B→4B），属协议契约变更。
 *    另注：本宏只是上电 Flash 加载前的兜底值；实际运行时长会被 `0x13` / `0x1E` / `0x16` 的显式传参覆盖。 */
#define MOTOR_VIB_DEFAULT_DURATION  60000U
#define MOTOR_VIB_POLL_PERIOD_MS    10U    /* 轮询周期 10ms */

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        VIB 振动电机控制实例
*    @note         基于 TB67H450 基类扩展，增加软定时自动停止
*                 电机控制通过 motor_tb67h450_t 基类的回调注入实现
*                 无限位开关，通过软件定时控制振动时长
*
*                 动作: 前半程正转 → 后半程反转 → 到达 duration_ms 自动停止
*                 总时长不变: 前 duration_ticks/2 个 tick 正转, 其余 tick 反转
*                 振动时长可通过 motor_vib_set_duration() 运行时调整
**************************************************************************
*/
typedef struct {
    motor_tb67h450_t base;           /* TB67H450 基类实例 */
    motor_vib_state_t state;         /* 当前运行状态 */
    uint16_t          tick_counter;  /* 运行 tick 计数器 */
    uint16_t          duration_ticks; /* 振动时长阈值 (tick 数 = ceil(duration_ms / 10)) */
    uint8_t           reverse_phase; /* 方向阶段: 0=前半程正转, 1=后半程反转 */
} motor_vib_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 VIB 振动电机控制实例
*    @param        motor       电机控制实例指针
*    @param        set_in1_fn  IN1 (PC4) GPIO 设置回调函数
*    @param        set_in2_fn  IN2 (PC5) GPIO 设置回调函数
*    @param        duration_ms 振动持续时长 (ms)，0 表示持续运行直到主动停止
*    @retval       None
*    @note         初始化后电机处于停止状态，状态为 IDLE
*                 回调函数由 BSP 层注入，实现 GPIO 写入（gpio_bit_set/reset）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_init(motor_vib_t *motor,
                    void (*set_in1_fn)(uint8_t level),
                    void (*set_in2_fn)(uint8_t level),
                    uint16_t duration_ms);

/*************************************************************************
*    @brief        启动 VIB 电机振动
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         仅在 IDLE/DONE 状态时可启动
*                 运行中不可重复调用（需先 stop 再启动）
*                 启动后需周期性调用 motor_vib_poll() 检查计时
*                 振动方向：前半程正转 (IN1=H, IN2=L), 到达半程后切换为反转 (IN1=L, IN2=H)
*                 每次启动都从正转阶段开始（reverse_phase 复位为 0）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_start(motor_vib_t *motor);

/*************************************************************************
*    @brief        停止 VIB 电机
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         任何状态均可调用，停止后状态回到 IDLE
*                 复位 tick_counter
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_stop(motor_vib_t *motor);

/*************************************************************************
*    @brief        VIB 电机制动（快速停止）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         任何状态均可调用，制动后状态回到 IDLE
*                 与 stop 的区别：制动使用 IN1=H, IN2=H（线圈短接制动）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_brake(motor_vib_t *motor);

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次
*                 仅在 RUNNING 状态下执行：
*                 1. tick_counter 累加
*                 2. 首次到达半程 (duration_ticks/2) 时切换为反转，仅触发一次
*                 3. 当 tick_counter >= duration_ticks → 自动停止 → 状态变为 DONE
*                 duration_ticks == 0（持续运行）不参与计时与换向，保持正转
*                 非运行状态直接返回，不做任何操作
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_poll(motor_vib_t *motor);

/*************************************************************************
*    @brief        获取当前 VIB 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_VIB_IDLE
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_vib_state_t motor_vib_get_state(motor_vib_t *motor);

/*************************************************************************
*    @brief        设置振动持续时长
*    @param        motor       电机控制实例指针
*    @param        duration_ms 振动持续时长 (ms)，0 表示持续运行直到主动停止
*    @retval       None
*    @note         可在运行时调用，对正在运行的振动立即生效
*                 (poll 下一次判定即采用新 duration_ticks，无需重新 start)
*                 CHG-031: tick 换算为向上取整，1-9ms 也占 1 tick，不会退化为"持续运行"
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void motor_vib_set_duration(motor_vib_t *motor, uint16_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_VIB_H__ */
