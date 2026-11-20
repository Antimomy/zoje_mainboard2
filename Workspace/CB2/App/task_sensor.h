#ifndef __TASK_SENSOR_H__
#define __TASK_SENSOR_H__

#include <stdint.h>

#include "FreeRTOS.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/**
 * 传感器轮询周期 (ms)
 * @note 与 sensor_input 消抖设计对齐：2 ticks x 10ms = 20ms 消抖时间
 */
#define TASK_SENSOR_PERIOD_MS  10U

/* ======== 传感器状态位掩码定义 ======== */

/* 功能传感器位 (bit 0~3, 对应 PD0~PD3) */
#define SENSOR_BIT_TT_DET       (1U << 0)  /* PD0: 探针位置检测 */
#define SENSOR_BIT_BOX_DET      (1U << 1)  /* PD1: 盒子位置检测 */
#define SENSOR_BIT_BOX_ZERO     (1U << 2)  /* PD2: 盒子零点检测 */
#define SENSOR_BIT_NEEDLE_DET   (1U << 3)  /* PD3: 落针检测 */

/* 电机限位状态位 (bit 4~7, 对应 PE4/PE5/PC2/PC3) */
#define SENSOR_BIT_POS_LIMIT1   (1U << 4)  /* PE4: POS 电机限位1（开门） */
#define SENSOR_BIT_POS_LIMIT2   (1U << 5)  /* PE5: POS 电机限位2（关门） */
#define SENSOR_BIT_JOY_LIMIT1   (1U << 6)  /* PC2: JOY 电机限位1 */
#define SENSOR_BIT_JOY_LIMIT2   (1U << 7)  /* PC3: JOY 电机限位2 */

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化传感器采集任务
*    @param        None
*    @retval       pdPASS 任务创建成功
*    @retval       pdFAIL 任务创建失败
*    @note         创建 FreeRTOS 任务 "Task_Sensor" (pri=2, stack=512B)。
*                  该任务以 10ms 周期轮询 sensor_input_poll() 更新消抖状态，
*                  并将全部 8 路传感器状态缓存为位掩码供其他任务查询。
*                  必须在 sensor_input_init() 和 limit_switch_init() 之后、
*                  FreeRTOS 调度器启动前调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_sensor_init(void);

/*************************************************************************
*    @brief        获取全体传感器消抖后状态位掩码
*    @param        None
*    @retval       8 位掩码值，每位含义见 SENSOR_BIT_xxx 宏定义
*    @note         bit 0~3: 功能传感器（sensor_input 管理）
*                  bit 4~7: 电机限位（limit_switch 管理）
*                  每位 = 1 表示对应传感器已触发（光耦导通 / 限位到达）。
*                  线程安全（uint8_t 单字节原子读取），可在任意任务/ISR 中调用。
*                  依赖任务周期性调用 sensor_input_poll() 更新消抖状态。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t task_sensor_get_states(void);

/*************************************************************************
*    @brief        传感器状态查询命令 (0x19) 处理函数
*    @param        cmd_id    指令ID（固定为 0x19）
*    @param        data      数据区指针（0x19 请求无数据区，忽略）
*    @param        data_len  数据区长度（忽略）
*    @param        resp_buf  回复帧输出缓冲区（调用方保证 >= FRAME_BUF_SIZE 字节）
*    @param        resp_len  输出参数：回复帧有效字节数（0 表示组帧失败）
*    @retval       pdPASS 回复帧已构建, pdFAIL 组帧失败
*    @note         函数签名匹配 cmd_handler_fn_t，可直接挂入 cmd_dispatch 分发表。
*                  回复帧类型为 FRAME_TYPE_COMPLETE (0x03)，
*                  数据区含 1 字节传感器状态位掩码（定义见 SENSOR_BIT_xxx），
*                  目标设备固定为 TARGET_IPC (0x01)。
*                  CMD_SENSOR_QUERY = 0x19 已在 proto_types.h 中定义。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_sensor_cmd_handler(uint8_t cmd_id,
                                    const uint8_t *data, uint8_t data_len,
                                    uint8_t *resp_buf, uint8_t *resp_len);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_SENSOR_H__ */
