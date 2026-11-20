#ifndef __MOTOR_JOY_H__
#define __MOTOR_JOY_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */

/*************************************************************************
*    @brief        JOY 拨杆电机运行状态枚举
*    @note         供 Task_MotorCtrl 状态机巡检使用
**************************************************************************
*/
typedef enum {
    MOTOR_JOY_IDLE            = 0,  /* 空闲 */
    MOTOR_JOY_RUNNING_FORWARD = 1,  /* 正转运行中（固定 2 秒） */
    MOTOR_JOY_RUNNING_REVERSE = 2,  /* 反转运行中（固定 2 秒） */
    MOTOR_JOY_DONE            = 3,  /* 全部往返完成 */
    MOTOR_JOY_TIMEOUT         = 4,  /* 超时故障 */
    MOTOR_JOY_FAULT           = 5   /* 其他故障（限位同时有效等） */
} motor_joy_state_t;

/*************************************************************************
*    @brief        JOY 限位开关索引枚举
*    @note         LIMIT1 对应 PC2（正转方向限位）
*                  LIMIT2 对应 PC3（反转方向限位）
**************************************************************************
*/
typedef enum {
    MOTOR_JOY_LIMIT1 = 0,  /* PC2 限位1 */
    MOTOR_JOY_LIMIT2 = 1   /* PC3 限位2 */
} motor_joy_limit_t;

/* ======== 常量定义 ======== */

#define MOTOR_JOY_DEBOUNCE_TICKS   2U      /* 消抖: 20ms / 10ms 轮询周期 = 2 tick */
#define MOTOR_JOY_DEFAULT_TIMEOUT  MOTOR_JOY_MOVE_DELAY_MS /* 兼容参数；固定动作时长2s */
#define MOTOR_JOY_POLL_PERIOD_MS   10U     /* 轮询周期 10ms */
#define MOTOR_JOY_MOVE_DELAY_MS    2000U   /* 每个方向动作固定运行 2 秒 */
#define MOTOR_JOY_MOVE_DELAY_TICKS (MOTOR_JOY_MOVE_DELAY_MS / MOTOR_JOY_POLL_PERIOD_MS)

/** 舵机预设角度 (度) */
#define MOTOR_JOY_ANGLE_FORWARD    0U      /* 正转方向角度 (朝限位1/PC2) */
#define MOTOR_JOY_ANGLE_REVERSE    90U     /* 反转方向角度 (朝限位2/PC3) */
#define MOTOR_JOY_ANGLE_SAFE       45U     /* 安全位置角度 (中位) */

/* ======== 结构体/类型定义 ======== */

/*************************************************************************
*    @brief        JOY 拨杆电机控制实例 (舵机版本)
*    @note         通过 servo_pwm 驱动 PA1(TIMER1_CH1) 控制 JOY 拨杆舵机
*                 动作切换和完成由固定 2 秒延时判定；PC2/PC3 不参与控制
*                 不再依赖 TB67H450 H 桥驱动器
*
*                 往返逻辑: 正转 2 秒 -> 反转 2 秒 = 完成 1 次往返。
*                 可指定多次往返（round_trips_total）。
*                 每次方向切换时复位 tick_counter。
**************************************************************************
*/
typedef struct {
    motor_joy_state_t state;              /* 当前运行状态 */
    uint16_t          tick_counter;       /* 运行 tick 计数器 */
    uint16_t          timeout_ticks;      /* 固定动作时长 tick 数（2 秒） */
    uint8_t           limit1_db_cnt;      /* PC2 限位消抖计数器 */
    uint8_t           limit2_db_cnt;      /* PC3 限位消抖计数器 */
    uint8_t           limit1_state;       /* PC2 消抖后稳定值: 0=触发/1=未触发 */
    uint8_t           limit2_state;       /* PC3 消抖后稳定值: 0=触发/1=未触发 */
    uint16_t          round_trips_total;  /* 请求的往返总次数 (start 时由调用方指定) */
    uint16_t          trip_completed_cnt; /* 已完成往返次数（每次反转定时结束后累加） */
} motor_joy_t;

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化 JOY 拨杆舵机控制实例
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前每方向动作固定 2 秒
*    @retval       None
*    @note         初始化后舵机处于中位安全位置 (45度/1500us)，状态为 IDLE
*                 timeout_ms 不影响固定动作时长
*                 必须先调用 servo_pwm_init() 完成 TIMER1 初始化
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_init(motor_joy_t *motor, uint16_t timeout_ms);

/*************************************************************************
*    @brief        启动 JOY 舵机往返序列
*    @param        motor       电机控制实例指针
*    @param        round_trips 往返次数 (0 = 无效，直接返回)
*    @retval       None
*    @note         仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动
*                 启动后先转正向角度，需周期性调用 motor_joy_poll()；每个方向运行 2 秒
*                 每次往返: 正转 2 秒 -> 反转 2 秒
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_start(motor_joy_t *motor, uint16_t round_trips);

/*************************************************************************
*    @brief        启动 JOY 舵机单程正转（单程归位模式）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前单程动作固定 2 秒
*    @retval       None
*    @note         仅在 IDLE/DONE/TIMEOUT/FAULT 状态时可启动
*                 启动后正转 2 秒自动进入 DONE 状态
*                 不会像 motor_joy_start 那样切换方向往返
*                 用于 PREHOME/HOMING 等归位场景
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_forward_to_limit(motor_joy_t *motor, uint16_t timeout_ms);

/*************************************************************************
*    @brief        停止 JOY 舵机状态机并保持当前位置
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         保留当前 PWM 脉宽，以维持当前位置和保持力矩
*                 任何状态均可调用，停止后状态回到 IDLE
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_stop(motor_joy_t *motor);

/*************************************************************************
*    @brief        JOY 舵机制动（关闭 PWM 输出）
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         关闭 PWM 以释放舵机保持力矩
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_brake(motor_joy_t *motor);

/*************************************************************************
*    @brief        周期轮询函数
*    @param        motor 电机控制实例指针
*    @retval       None
*    @note         由 Task_MotorCtrl 每 10ms 调用一次
*                 仅在 RUNNING_FORWARD 或 RUNNING_REVERSE 状态下执行：
*                 每个运行方向持续固定 2 秒；JOY 往返流程按定时切换方向和完成次数。
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_poll(motor_joy_t *motor);

/*************************************************************************
*    @brief        获取当前 JOY 电机运行状态
*    @param        motor 电机控制实例指针
*    @retval       当前状态枚举值
*    @note         参数为 NULL 时返回 MOTOR_JOY_FAULT
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
motor_joy_state_t motor_joy_get_state(motor_joy_t *motor);

/*************************************************************************
*    @brief        查询指定限位是否已触发（消抖后稳定值）
*    @param        motor 电机控制实例指针
*    @param        limit 限位编号
*    @retval       1 = 限位已触发
*    @retval       0 = 限位未触发 或 参数无效
*    @note         调用前必须先周期性调用 motor_joy_poll() 更新消抖状态
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
uint8_t motor_joy_is_limit_triggered(motor_joy_t *motor, motor_joy_limit_t limit);

/*************************************************************************
*    @brief        JOY 旧超时接口（兼容保留，实际动作时长固定 2 秒）
*    @param        motor      电机控制实例指针
*    @param        timeout_ms 兼容旧接口，当前固定动作时长为 2 秒
*    @retval       None
*    @note         参数不改变固定动作时长
*    @author       Code Agent
*    @date         2026/07/20
**************************************************************************
*/
void motor_joy_set_timeout_ms(motor_joy_t *motor, uint16_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* __MOTOR_JOY_H__ */
