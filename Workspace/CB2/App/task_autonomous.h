#ifndef __TASK_AUTONOMOUS_H__
#define __TASK_AUTONOMOUS_H__

#include <stdint.h>

#include "FreeRTOS.h"
#include "modbus_zdt.h"

extern modbus_zdt_t g_autonomous_zdt;

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 自治任务轮询周期 (ms) */
#define TASK_AUTONOMOUS_PERIOD_MS   10U

/** 缺省振动时长 (ms) */
#define AUTONOMOUS_VIB_DURATION_MS  1000U

/** 落针检测超时 (ms) */
#define AUTONOMOUS_NEEDLE_DROP_TIMEOUT_MS   30*1000U

/** 卡针最大重试次数 */
#define AUTONOMOUS_JAM_MAX_RETRY    2U

/** 领针偏移脉冲数 (可调) */
#define AUTONOMOUS_ZDT_OFFSET_PULSES      10U

/** 领针偏移速度 (RPM) */
#define AUTONOMOUS_ZDT_OFFSET_SPEED       20U

/** 领针偏移方向: CW=0x0000, CCW=0x0001 */
#define AUTONOMOUS_ZDT_OFFSET_DIR         0x0000U

/**
 * 领针出针自治状态机
 * @note 任务优先级: TASK_PRIO_AUTONOMOUS = 4
 *       任务栈深度: TASK_STACK_AUTONOMOUS = 1536B
 */

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化领针出针自治任务
*    @param        None
*    @retval       pdPASS 任务创建成功
*    @retval       pdFAIL 任务创建失败
*    @note         创建 FreeRTOS 任务 "Task_Autonomous" (pri=4, stack=1536B)。
*                  该任务管理 CMD_ID_COLLECT_NEEDLE (0x60) 的自治流程（V2.0 新协议）。
*                  必须在 task_motor_ctrl_init(), task_sensor_init(),
*                  modbus_zdt_init() 之后调用。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t task_autonomous_init(void);

/*************************************************************************
*    @brief        启动领针出针自治流程
*    @param        cmd_id       关联的指令ID
*    @param        box_num      目标针盒编号 (0-based, 0=零位)
*    @param        needle_count 出针数量
*    @retval       pdPASS 流程启动成功
*    @retval       pdFAIL 流程忙或参数无效
*    @note         启动后 task_autonomous 开始自治执行。
*                  调用方应先回复 ACK 帧，完成后任务自动发送 COMPLETE 帧。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
BaseType_t task_autonomous_start(uint8_t cmd_id, uint8_t seq, uint16_t box_num,
                                 uint16_t needle_count);

/*************************************************************************
*    @brief        查询自治流程是否空闲
*    @param        None
*    @retval       1 = 空闲（可启动新流程）, 0 = 忙
*    @note         线程安全。
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
uint8_t task_autonomous_is_idle(void);

/*************************************************************************
*    @brief        获取自治流程当前阶段
*    @param        None
*    @retval       当前阶段编号 (0=IDLE, 1=PREHOME, 2=ZDT_GOTO, ..., 9=COMPLETE, 10=ERROR)
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_stage(void);

/*************************************************************************
*    @brief        获取目标针盒编号
*    @param        None
*    @retval       目标针盒编号 (0-based, 0~19)
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_target_box(void);

/*************************************************************************
*    @brief        获取目标出针总数
*    @param        None
*    @retval       目标出针总数
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint8_t task_autonomous_get_needle_count(void);

/*************************************************************************
*    @brief        获取已完成出针数
*    @param        None
*    @retval       已完成出针数
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
uint16_t task_autonomous_get_needle_done(void);

/*************************************************************************
*    @brief        获取触发 ERROR 的阶段编号
*    @param        None
*    @retval       触发错误的阶段编号 (1=PREHOME, ..., 8=POS_RELEASE),
*                  0 = 无错误或未进入 ERROR 状态
*    @note         线程安全（仅读取内部 static 变量）。
*    @author       Antimomy
*    @date         2026/06/26
**************************************************************************
*/
uint8_t task_autonomous_get_error_stage(void);

/*************************************************************************
*    @brief        查询落针检测状态（锁存优先，避免瞬时信号丢失）
*    @param        None
*    @retval       1 = 检测到落针, 0 = 未检测到
*    @note         先返回自治任务内部的锁存标志，
*                 若锁存无效则实时读取传感器。
*    @author       Antimomy
*    @date         2026/06/29
**************************************************************************
*/
uint8_t task_autonomous_is_needle_detected(void);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_AUTONOMOUS_H__ */
