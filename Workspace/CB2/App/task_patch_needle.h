#ifndef __TASK_PATCH_NEEDLE_H__
#define __TASK_PATCH_NEEDLE_H__

/*
 * ======== 未启用模块告警 (Q-21, 2026-10-11 标注) ========
 * 本模块在 CB2 主工程中**仅初始化、不启动**:
 *   - main.c:398 调用了 task_patch_needle_init()（创建 "Task_Patch" 任务）。
 *   - task_patch_needle_start() 在主工程**无任何调用点**，Build/Listings/CB2.map:2578-2579
 *     显示 task_patch_needle_start / task_patch_needle_is_idle 已被 linker 裁剪。
 *   - 0x16 领针复合出针（App/task_autonomous.c）已覆盖「转盘定位 → 偏移对准」流程，
 *     proto_types.h 中亦无独立的补针命令 ID（原 0x40 现为 CMD_ID_SENSOR_QUERY）。
 * 后果: 任务常驻空跑（每 10ms 只调 modbus_zdt_poll 后直接返回），
 *       下面 6 个 PATCH_NEEDLE_xxx / TASK_PATCH_xxx 参数**不影响任何实机行为**。
 * 处理建议: 保留代码不删，待 PM/用户裁定是彻底移除还是恢复为独立补针流程。
 * ====================================================
 */

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 补针任务轮询周期 (ms) */
#define TASK_PATCH_PERIOD_MS            10U

/** 补针仓偏移脉冲数 (可调) */
#define PATCH_NEEDLE_OFFSET_PULSES      8000U

/** 补针偏移速度 (RPM) */
#define PATCH_NEEDLE_OFFSET_SPEED       20U

/** 补针偏移方向: CW=0x0000, CCW=0x0001 */
#define PATCH_NEEDLE_OFFSET_DIR         0x0000U

/** 脉冲每转 (用于时间估算, 与驱动器微步设置匹配) */
#define PATCH_NEEDLE_PULSES_PER_REV     3200U   /* 1.8°步进, 16细分 */
/**
 * 补针自治任务
 * @note 流程: ZDT 转盘定位到目标盒 → 偏移角度对准补针仓 → 完成
 *       任务优先级: TASK_PRIO_PATCH = 3
 *       任务栈深度: TASK_STACK_PATCH = 2048B (128字 × 4B/字)
 *       @warning 当前 CB2 主工程该任务空跑, start() 无调用点, 见文件头 Q-21 告警
 */

/* ======== 函数声明 ======== */

/* task config */
#define TASK_PRIO_PATCH                 3U
#define TASK_STACK_PATCH                ((configSTACK_DEPTH_TYPE)(configMINIMAL_STACK_SIZE * 4U))

BaseType_t task_patch_needle_init(void);
BaseType_t task_patch_needle_start(uint8_t cmd_id, uint8_t seq, uint8_t box_num);
uint8_t task_patch_needle_is_idle(void);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_PATCH_NEEDLE_H__ */
