#ifndef __TASK_MOTOR_CTRL_H__
#define __TASK_MOTOR_CTRL_H__

#include "FreeRTOS.h"
#include "motor_joy.h"
#include "motor_pos.h"
#include "motor_vib.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 电机控制任务轮询周期 (ms) */
#define TASK_MOTOR_CTRL_PERIOD_MS   10U

/* 任务优先级和栈大小已在 FreeRTOSConfig.h 中定义: */
/* TASK_PRIO_MOTOR_CTRL = 4 */
/* TASK_STACK_MOTOR_CTRL = 1024B */

/* ======== 全局变量声明 ======== */

/** POS 定位电机控制实例，供 cmd_dispatch、紧急停止等其他模块访问 */
extern motor_pos_t g_motor_pos;

/** JOY 针迹电机控制实例，供 cmd_dispatch、紧急停止等其他模块访问 */
extern motor_joy_t g_motor_joy;

/** VIB 振动电机控制实例，供 cmd_dispatch、紧急停止等其他模块访问 */
extern motor_vib_t g_motor_vib;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化电机控制任务模块
*    @param        None
*    @retval       pdPASS 初始化成功（舵机PWM初始化 + 实例初始化 + 任务已创建）
*    @retval       pdFAIL 任务创建失败
*    @note         内部依次完成:
*                  1. 初始化舵机 PWM 驱动 (TIMER1, PA0/PA1)
*                  2. 初始化 POS/JOY 舵机实例 (servo_pwm 驱动)
*                  3. 初始化 VIB 实例 (TB67H450, PC4/PC5)
*                  4. 创建 FreeRTOS 任务 "Task_MotorCtrl" (pri=4, stack=1024B)
*                  必须在 bsp_gpio_init() 和 limit_switch_init() 之后调用
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_motor_ctrl_init(void);

/*************************************************************************
*    @brief        启动 POS 电机往返序列（用于 0x50 测试指令）
*    @param        cmd_id      关联的指令ID（用于异步完成通知帧匹配）
*    @param        round_trips 往返次数 (1 次往返 = 正转至限位1 → 反转至限位2)
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         异步执行：函数立即返回，电机运行结果通过异步帧通知。
*                  调用方（cmd_dispatch）应在调用成功后回复 ACK 帧。
*                  电机完成后 task_motor_ctrl 会自动发送 COMPLETE 帧。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos(uint8_t cmd_id, uint16_t round_trips);

/*************************************************************************
*    @brief        启动 POS 电机正转（定位/锁定方向）
*    @param        cmd_id 关联的指令ID（用于异步完成通知帧匹配）
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         异步执行：函数立即返回，电机运行结果通过异步帧通知。
*                  调用方（cmd_dispatch）应在调用成功后回复 ACK 帧。
*                  电机完成后 task_motor_ctrl 会自动发送 COMPLETE 帧。
*                  运行中不可重复启动，需先调用 motor_ctrl_stop_pos()。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos_forward(uint8_t cmd_id, uint8_t seq, uint8_t enable_notify);

/*************************************************************************
*    @brief        启动 POS 电机反转（释放/归位方向）
*    @param        cmd_id        关联的指令ID（用于异步完成通知帧匹配）
*    @param        enable_notify 1=电机完成时自动发送 COMPLETE/ERROR 帧
*                               0=不发送（调用方自行管理通知）
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         异步执行：函数立即返回。enable_notify=1 时电机完成后
*                  task_motor_ctrl 会自动发送 COMPLETE 帧；enable_notify=0
*                  时不发送任何帧，由调用方（如自治状态机）自行管理通知。
*                  运行中不可重复启动，需先调用 motor_ctrl_stop_pos()。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_start_pos_reverse(uint8_t cmd_id, uint8_t seq, uint8_t enable_notify);

/*************************************************************************
*    @brief        停止 POS 电机（滑行停止）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         同步执行：电机立即停止。
*                  任何状态均可调用。
*                  调用后待通知标记被清除，不会触发异步完成帧。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_stop_pos(void);

/*************************************************************************
*    @brief        POS 舵机制动（关闭 PWM 输出）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         与 stop 的区别：stop 保持当前位置，brake 关闭 PWM 并释放保持力矩。
*                  任何状态均可调用。
*                  调用后待通知标记被清除。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t motor_ctrl_brake_pos(void);

/*************************************************************************
*    @brief        获取当前 POS 电机运行状态
*    @param        None
*    @retval       当前状态枚举值，参见 motor_pos_state_t 定义:
*                  IDLE(0) / RUNNING_FORWARD(1) / RUNNING_REVERSE(2)
*                  / DONE(3) / TIMEOUT(4) / FAULT(5)
*    @note         线程安全（仅读取内存变量），可在任意任务/ISR 中调用。
*                  供 cmd_dispatch 查询电机忙闲状态使用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
motor_pos_state_t motor_ctrl_get_pos_state(void);

/* ======== JOY 电机控制 API ======== */

/*************************************************************************
*    @brief        启动 JOY 针迹电机往返序列
*    @param        cmd_id      关联的指令ID（用于异步完成通知帧匹配）
*    @param        round_trips 往返次数 (1 次往返 = 正转至限位1 → 反转至限位2)
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机当前处于运行中（忙），拒绝新命令
*    @note         异步执行：函数立即返回，电机运行结果通过异步帧通知。
*                  调用方（cmd_dispatch）应在调用成功后回复 ACK 帧。
*                  电机完成后 task_motor_ctrl 会自动发送 COMPLETE 帧。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_start_joy(uint8_t cmd_id, uint8_t seq, uint16_t round_trips);

/*************************************************************************
*    @brief        停止 JOY 电机（滑行停止）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         同步执行：电机立即停止。任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_stop_joy(void);

/*************************************************************************
*    @brief        JOY 舵机制动（关闭 PWM 输出）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         关闭 PWM 并释放保持力矩，任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_brake_joy(void);

/*************************************************************************
*    @brief        获取当前 JOY 电机运行状态
*    @param        None
*    @retval       当前状态枚举值 (motor_joy_state_t)
*    @note         线程安全。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
motor_joy_state_t motor_ctrl_get_joy_state(void);

/* ======== VIB 电机控制 API ======== */

/*************************************************************************
*    @brief        启动 VIB 振动电机
*    @param        cmd_id      关联的指令ID
*    @param        duration_ms 振动持续时长 (ms)，0 表示持续运行直到主动停止
*    @retval       pdPASS 电机已成功启动
*    @retval       pdFAIL 电机忙，拒绝新命令
*    @note         启动后函数立即返回，电机按设定时长振动后自动停止。
*                  调用方应即时回复 COMPLETE 帧（VIB 为即时型命令）。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_start_vib(uint8_t cmd_id, uint16_t duration_ms);

/*************************************************************************
*    @brief        停止 VIB 电机
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         同步执行。任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_stop_vib(void);

/*************************************************************************
*    @brief        VIB 电机制动（快速停止）
*    @param        None
*    @retval       pdPASS 操作成功
*    @note         任何状态均可调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t motor_ctrl_brake_vib(void);

/*************************************************************************
*    @brief        获取当前 VIB 电机运行状态
*    @param        None
*    @retval       当前状态枚举值 (motor_vib_state_t)
*    @note         线程安全。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
motor_vib_state_t motor_ctrl_get_vib_state(void);

/* ======== ZDT 异步通知追踪 API ======== */

/*************************************************************************
*    @brief        设置 ZDT CH0 转盘电机异步通知待发送
*    @param        cmd_id 关联的指令ID（用于异步完成通知帧匹配）
*    @retval       None
*    @note         由 cmd_handler_motor_ctrl 在 modbus_zdt_rotary_goto 成功后调用。
*                  task_motor_ctrl 的 10ms 巡检会在状态变更时自动发送 D1/A1 帧。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void motor_ctrl_set_zdt0_pending(uint8_t cmd_id, uint8_t seq);

/*************************************************************************
*    @brief        设置 ZDT CH1 废针包裹电机异步通知待发送
*    @param        cmd_id 关联的指令ID（用于异步完成通知帧匹配）
*    @retval       None
*    @note         由 cmd_handler_return_needle_ctrl 在 modbus_zdt_waste_wrap_start 成功后调用。
*                  task_motor_ctrl 的 10ms 巡检会在状态变更时自动发送 D1/A1 帧。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
void motor_ctrl_set_zdt1_pending(uint8_t cmd_id, uint8_t seq);

void motor_ctrl_set_vib_pending(uint8_t cmd_id, uint8_t seq);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_MOTOR_CTRL_H__ */
