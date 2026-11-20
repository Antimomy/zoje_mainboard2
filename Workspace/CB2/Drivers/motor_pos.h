#ifndef __MOTOR_POS_H__
#define __MOTOR_POS_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        POS 定位电机运行状态枚举
*    @note         供 Task_MotorCtrl 状态机巡检使用
**************************************************************************
*/
typedef enum {
    MOTOR_POS_IDLE            = 0,  /* 空闲 */
    MOTOR_POS_RUNNING_FORWARD = 1,  /* 正转定位中（固定 2 秒） */
    MOTOR_POS_RUNNING_REVERSE = 2,  /* 反转释放中（固定 2 秒） */
    MOTOR_POS_DONE            = 3,  /* 固定延时动作完成 */
    MOTOR_POS_TIMEOUT         = 4,  /* 超时故障 */
    MOTOR_POS_FAULT           = 5   /* 其他故障（限位同时有效等） */
} motor_pos_state_t;

/*************************************************************************
*    @brief        POS 限位开关索引枚举
*    @note         OPEN 对应 PE4（开门限位/定位限位）
*                 CLOSE 对应 PE5（关门限位/释放限位）
**************************************************************************
*/
typedef enum {
    MOTOR_POS_LIMIT_OPEN  = 0,  /* PE4 开门限位 */
    MOTOR_POS_LIMIT_CLOSE = 1   /* PE5 关门限位 */
} motor_pos_limit_t;

/* ======== 常量定义 ======== */

#define MOTOR_POS_DEBOUNCE_TICKS   2U      /* 消抖: 20ms / 10ms 轮询周期 = 2 tick */
#define MOTOR_POS_DEFAULT_TIMEOUT  MOTOR_POS_MOVE_DELAY_MS /* 兼容参数；固定动作时长2s */
#define MOTOR_POS_POLL_PERIOD_MS   10U     /* 轮询周期 10ms */
#define MOTOR_POS_MOVE_DELAY_MS    2000U   /* 每次定位舵机动作固定运行 2 秒 */
#define MOTOR_POS_MOVE_DELAY_TICKS (MOTOR_POS_MOVE_DELAY_MS / MOTOR_POS_POLL_PERIOD_MS)

/** 舵机预设角度 (度) */
#define MOTOR_POS_ANGLE_FORWARD    0U      /* 正转方向角度 (朝限位1/PE4) */
#define MOTOR_POS_ANGLE_REVERSE    90U     /* 反转方向角度 (朝限位2/PE5) */
#define MOTOR_POS_ANGLE_SAFE       45U     /* 安全位置角度 (中位) */

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        POS 定位电机控制实例 (舵机版本)
*    @note         通过 servo_pwm 驱动 PA0(TIMER1_CH0) 控制 POS 定位舵机
*                 动作完成由固定 2 秒延时判定；PE4/PE5 不参与完成判定
*                 不再依赖 TB67H450 H 桥驱动器
**************************************************************************
*/
typedef struct {
    motor_pos_state_t state;           /* 当前运行状态 */
    uint16_t          tick_counter;    /* 运行 tick 计数器 */
    uint16_t          timeout_ticks;   /* 固定动作时长 tick 数（2 秒） */
    uint8_t           limit1_db_cnt;   /* PE4 限位消抖计数器 */
    uint8_t           limit2_db_cnt;   /* PE5 限位消抖计数器 */
    uint8_t           limit1_state;    /* PE4 消抖后稳定值: 0=触发/1=未触发 */
    uint8_t           limit2_state;    /* PE5 消抖后稳定值: 0=触发/1=未触发 */
} motor_pos_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 POS 定位舵机控制实例
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定动作时长为 2 秒
*    @retval       None
*    @note         初始化后舵机处于中位安全位置 (45度/1500us)，状态为 IDLE
*                 timeout_ms 不影响固定动作时长
*                 必须先调用 servo_pwm_init() 完成 TIMER1 初始化
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_init(motor_pos_t *motor, uint16_t timeout_ms);

/*************************************************************************
*    @brief        设置 POS 舵机目标角度 (0-90 度)
*    @param        motor     电机控制实例指针
*    @param        angle_deg 目标角度 (0-90 度)
*    @retval       None
*    @note         设置舵机 PWM 脉冲，启动后需 motor_pos_poll() 等待固定 2 秒
*                 0 度 = 1000us (朝限位1/PE4 方向)
*                 90 度 = 2000us (朝限位2/PE5 方向)
*                 仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可调用
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_set_angle(motor_pos_t *motor, uint8_t angle_deg);

/*************************************************************************
*    @brief        启动 POS 舵机正转（朝限位1/PE4 方向）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         将舵机转到 MOTOR_POS_ANGLE_FORWARD 角度 (0度/1000us)
*                 固定运行 2 秒后进入 DONE，不依赖限位输入
*                 仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_start_forward(motor_pos_t *motor);

/*************************************************************************
*    @brief        启动 POS 舵机反转（朝限位2/PE5 方向）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         将舵机转到 MOTOR_POS_ANGLE_REVERSE 角度 (90度/2000us)
*                 固定运行 2 秒后进入 DONE，不依赖限位输入
*                 仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_start_reverse(motor_pos_t *motor);

/*************************************************************************
*    @brief        停止 POS 舵机状态机并保持当前位置
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         保留当前 PWM 脉宽，以维持当前位置和保持力矩
*                 任何状态均可调用，停止后状态回到 IDLE
*                 复位 tick_counter 和消抖计数器
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_stop(motor_pos_t *motor);

/*************************************************************************
*    @brief        POS 舵机制动（关闭 PWM 输出）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         关闭 PWM 以释放舵机保持力矩
*                 保留 brake API 兼容性
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_brake(motor_pos_t *motor);

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次
*                 仅在 RUNNING_FORWARD 或 RUNNING_REVERSE 状态下执行：
*                 tick_counter 达到固定 2 秒动作时长后进入 DONE；限位输入不参与控制
*                 非运行状态直接返回，不做任何操作
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_poll(motor_pos_t *motor);

/*************************************************************************
*    @brief        获取当前 POS 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_POS_FAULT
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
motor_pos_state_t motor_pos_get_state(motor_pos_t *motor);

/*************************************************************************
*    @brief        查询指定限位是否已触发（消抖后稳定值）
*    @param        motor 电机控制实例指针
*    @param        limit 限位编号
*    @retval       1 = 限位已触发
*    @retval       0 = 限位未触发 或 参数无效
*    @note         调用前必须先周期性调用 motor_pos_poll() 更新消抖状态
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
uint8_t motor_pos_is_limit_triggered(motor_pos_t *motor, motor_pos_limit_t limit);

/*************************************************************************
*    @brief        POS 旧超时接口（兼容保留，实际动作时长固定 2 秒）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定动作时长为 2 秒
*    @retval       None
*    @note         参数不改变固定动作时长
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_pos_set_timeout_ms(motor_pos_t *motor, uint16_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_POS_H__ */
