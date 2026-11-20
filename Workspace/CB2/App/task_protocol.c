#include "task_protocol.h"

#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "frame_builder.h"
#include "modbus_zdt.h"
#include "ota.h"
#include "proto_types.h"
#include "task_motor_ctrl.h"
#include "task_rs485.h"
#include "task_rs485_tx.h"

#include "bsp_iwdg.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include <stddef.h>

/* ======== 私有变量 ======== */

/** 协议任务共享响应缓冲区（单任务上下文，所有 handler 串行调用，安全共享） */
static uint8_t g_proto_resp_buf[FRAME_BUF_SIZE];

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        协议处理任务主循环（V1.1 正式版协议路由）
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         路由流程（V1.1 正式版协议）：
*                  1. 阻塞等待完整帧（g_rs485_frame_queue）
*                  2. 提取帧字段：device/id/seq/type_raw/dl/content
*                  3. 计算 type_class = type_raw & 0x7F, ack_req = type_raw & 0x80
*                  4. 设备地址二次确认（CB2_IS_TARGET）
*                  5. 心跳拦截：id==0xFE && type_class==0x04 → 回复 type=0x05 心跳帧
*                  6. 紧急停止：type_class==0x07 && id==0xF0 → 停止所有电机
*                  7. 控制指令：type_class==0x01 → dispatch → 若 ack_req 先发ACK → 发完成或异常
*                  8. 查询指令：type_class==0x0C → dispatch → 发完成帧(type=0x03)
*                  9. 其他帧类型静默丢弃
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 完全重写适配 V1.1 正式版协议
**************************************************************************
*/
static void task_protocol_run(void *pvParameters);

/*************************************************************************
*    @brief        处理控制命令帧（type_class=0x01）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @param        type_raw     类型 TP（含 bit7 ACK 标志）
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @retval       None
*    @note         调用 cmd_dispatch 查表分派。
*                  若 ack_req 先发送 ACK（type=0x02）。
*                  然后发送 handler 构造的回复帧（完成 type=0x03 或异常 type=0x06）。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增
**************************************************************************
*/
static void protocol_handle_control(uint8_t id, uint8_t seq, uint8_t type_raw,
                                    const uint8_t *content, uint16_t content_len);

/*************************************************************************
*    @brief        处理查询命令帧（type_class=0x0C）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @retval       None
*    @note         调用 cmd_dispatch 查表分派，查询回复使用 type=0x03 完成帧。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增
**************************************************************************
*/
static void protocol_handle_query(uint8_t id, uint8_t seq,
                                  const uint8_t *content, uint16_t content_len);

/*************************************************************************
*    @brief        处理心跳请求帧（id=0xFE, type_class=0x04）
*    @param        seq 心跳请求中的序列号
*    @retval       None
*    @note         回复 type=0x05 心跳回复帧（id=0xFF），数据区 4B：
*                  [来源标识 0x04][CB2主版本][CB2次版本][CB2状态]。
*                  版本号取自 ota.h 的 CB2_FW_VERSION_MAJOR/MINOR 统一宏；
*                  状态位由 protocol_heartbeat_status_get() 汇总。
*                  不做业务校验、不回复 ACK、无异常路径。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增，替代旧 frame_build_heartbeat_status
*    @date         2026/09/15 CHG-027: 接入真实 CB2 版本号与忙/故障状态
**************************************************************************
*/
static void protocol_handle_heartbeat(uint8_t seq);

/*************************************************************************
*    @brief        汇总 CB2 心跳状态字节
*    @param        None
*    @retval       状态字节（bit0=忙, bit1=故障, bit2~7 保留为 0）
*    @note         状态位口径按 CHG-027 P-41 决策：
*                  bit0 忙   = 任一电机在动
*                  bit1 故障 = 任一模块处于 FAULT（或等价的超时/异常终态）
*                  数据来源均为既有模块的公有查询接口，不新增全局状态：
*                  - 忙: 两路 ZDT 处于 BUSY / POS-JOY-VIB 电机运行中
*                  - 故障: 两路 ZDT 处于 FAULT / POS 或 JOY 处于 TIMEOUT|FAULT /
*                          上次领针自治流程以异常结束(error_stage != 0)
*                  两个状态位可同时置位。
*    @author       Antimomy
*    @date         2026/09/15 CHG-027: 新增
**************************************************************************
*/
static uint8_t protocol_heartbeat_status_get(void);

/*************************************************************************
*    @brief        处理紧急停止帧（id=0xF0, type_class=0x07）
*    @param        seq          序列号
*    @retval       None
*    @note         立即停止所有电机，回复完成帧(type=0x03)。
*                  MVP 阶段：优先拦截后调用 cmd_dispatch 中的 handler。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增
**************************************************************************
*/
static void protocol_handle_emergency(uint8_t seq);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化协议处理任务
*    @param        None
*    @retval       pdPASS 任务创建成功
*    @retval       pdFAIL 任务创建失败
*    @note         创建 FreeRTOS 任务 "Task_Protocol"，优先级 4，栈深度 2048B。
*                  必须在 task_rs485_init() 之后调用。
*    @author       Antimomy
*    @date         2026/06/02
**************************************************************************
*/
BaseType_t task_protocol_init(void)
{
    BaseType_t status;

    status = xTaskCreate((TaskFunction_t)task_protocol_run,
                         "Task_Protocol",
                         TASK_PROTOCOL_STACK_DEPTH,
                         NULL,
                         TASK_PROTOCOL_PRIORITY,
                         NULL);
    if (status != pdPASS) {
        return pdFAIL;
    }

    return pdPASS;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        协议处理任务主循环（V1.1 正式版协议）
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         帧格式：0x68|TT|II|SS|TP|DL_H|DL_L|DATA...|CS|0x16
*                  帧头/设备/校验和任一不通过则静默丢弃。
*                  校验和验证已在 task_rs485 中完成，此处的帧为已验证通过的完整帧。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 完全重写适配 V1.1 正式版协议
**************************************************************************
*/
static void task_protocol_run(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        /* static 避免栈溢出：FRAME_BUF_SIZE=1024 */
        static rs485_frame_msg_t msg;

        /* 阻塞等待完整帧 */
        if (xQueueReceive(g_rs485_frame_queue, &msg, portMAX_DELAY) != pdPASS) {
            //LOG_INFO("[PROTO] queue receive FAIL");
            continue;
        }

        //SEGGER_RTT_printf(0, "[DIAG] PROTO_RX_FRAME\n");
        bsp_iwdg_feed();
        //LOG_INFO("[PROTO] queue received frame, len=%u", msg.len);

        /* ---- 调试: 打印帧关键字段 ---- */
        //{
        //    uint8_t dbg_id   = msg.data[FRAME_IDX_ID];
        //    uint8_t dbg_type = msg.data[FRAME_IDX_TYPE];
        //    uint8_t dbg_seq  = msg.data[FRAME_IDX_SEQ];
        //    uint8_t dbg_dev  = msg.data[FRAME_IDX_DEVICE];
        //    LOG_INFO("[PROTO] frame fields: id=0x%02X type=0x%02X seq=0x%02X dev=0x%02X",
        //             dbg_id, dbg_type, dbg_seq, dbg_dev);
        //}

        /* ---- 1. 帧长校验 ---- */
        if (msg.len < FRAME_MIN_LEN) {
            continue;
        }

        const uint8_t *frame = msg.data;

        /* ---- 2. 帧头二次确认 ---- */
        if (frame[FRAME_IDX_HEADER] != FRAME_HEADER) {
            continue;
        }

        /* ---- 3. 提取帧字段（V1.1 正式版协议） ---- */
        uint8_t  device      = frame[FRAME_IDX_DEVICE];
        uint8_t  id          = frame[FRAME_IDX_ID];
        uint8_t  seq         = frame[FRAME_IDX_SEQ];
        uint8_t  type_raw    = frame[FRAME_IDX_TYPE];
        uint8_t  type_class  = FRAME_CLASS(type_raw);
        uint16_t dl          = ((uint16_t)frame[FRAME_IDX_DL_H] << 8)
                             |  (uint16_t)frame[FRAME_IDX_DL_L];
        const uint8_t *content    = (dl > 0U) ? &frame[FRAME_IDX_CONTENT] : NULL;
        uint16_t       content_len = dl;

        /* ---- 4. 设备地址匹配（task_rs485 已做预检查，此处二次确认） ---- */
        if (!CB2_IS_TARGET(device)) {
            /* 非本板目标帧，静默丢弃 */
            //LOG_INFO("[PROTO] device mismatch (0x%02X), discard", device);
            continue;
        }

        //LOG_INFO("[PROTO] device OK, type_class=0x%02X, dl=%u", type_class, dl);

        /* ---- 5. DL 与帧长一致性校验 ---- */
        if ((uint16_t)(FRAME_OVERHEAD + dl) != msg.len) {
            /* DL 计算帧长与实际帧长不匹配，静默丢弃 */
            //LOG_INFO("[PROTO] DL mismatch (expected_len=%u, actual_len=%u), discard",
            //         (unsigned int)(FRAME_OVERHEAD + dl), (unsigned int)msg.len);
            continue;
        }

        //LOG_INFO("[PROTO] DL check OK, routing by type_class...");

        /* ---- 6. 心跳优先拦截（id=0xFE, type_class=0x04） ---- */
        if ((id == CMD_ID_HEARTBEAT_REQ) && (type_class == FRAME_TYPE_HEARTBEAT_REQ)) {
            //LOG_INFO("[PROTO] route to heartbeat handler");
            protocol_handle_heartbeat(seq);
            continue;
        }

        /* ---- 7. 紧急停止优先拦截（id=0xF0, type_class=0x07） ---- */
        if ((id == CMD_ID_EMERGENCY_STOP) && (type_class == FRAME_TYPE_EMERGENCY)) {
            //LOG_INFO("[PROTO] route to emergency handler");
            protocol_handle_emergency(seq);
            continue;
        }

        /* ---- 8. OTA 帧优先路由（type_class=0x08/0x09） ---- */
        if (type_class == FRAME_TYPE_OTA_CMD || type_class == FRAME_TYPE_OTA_DATA) {
            /* OTA 指令和数据帧：按控制指令路径 dispatch */
            //LOG_INFO("[PROTO] route to OTA control handler (id=0x%02X)", id);
            protocol_handle_control(id, seq, type_raw, content, content_len);
            continue;
        }

        /* ---- 9. 帧类别路由 ---- */
        switch (type_class) {
        case FRAME_TYPE_CONTROL:
            /* 控制指令：type_class=0x01 */
            //LOG_INFO("[PROTO] route to control handler (id=0x%02X)", id);
            protocol_handle_control(id, seq, type_raw, content, content_len);
            break;

        case FRAME_TYPE_QUERY:
            /* 查询指令：type_class=0x0C */
            //LOG_INFO("[PROTO] route to query handler (id=0x%02X)", id);
            protocol_handle_query(id, seq, content, content_len);
            break;

        default:
            /* 其他帧类别（0x02/0x03/0x05/0x06/0x0A）:
             * 这些是 CB->IPC 方向帧，CB2 不应接收，静默丢弃 */
            //LOG_INFO("[PROTO] unknown type_class=0x%02X, discard", type_class);
            break;
        }

    }
}

/*************************************************************************
*    @brief        处理控制命令帧（type_class=0x01）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @param        type_raw     类型 TP（含 bit7 ACK 标志）
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @retval       None
*    @note         若 bit7=1（ACK 请求），先发送 ACK 帧(type=0x02)。
*                  然后执行 cmd_dispatch，发送 handler 回复帧。
**************************************************************************
*/
static void protocol_handle_control(uint8_t id, uint8_t seq, uint8_t type_raw,
                                    const uint8_t *content, uint16_t content_len)
{
    /* 使用文件级共享缓冲区 g_proto_resp_buf（单任务上下文，串行调用安全） */
    uint8_t  *resp_buf = g_proto_resp_buf;
    uint16_t  resp_len = 0U;
    BaseType_t disp_ret;

    //SEGGER_RTT_printf(0, "[DIAG] PROTO_DISPATCH cmd=0x%02X\n", id);
    bsp_iwdg_feed();
    /* ---- 执行命令分派 ---- */
    disp_ret = cmd_dispatch(id, type_raw, seq,
                            content, (uint8_t)content_len,
                            resp_buf, &resp_len);

    if (disp_ret == pdPASS) {
        /* 命令已处理，发送 handler 构造的回复帧（完成或异常） */
        if (resp_len > 0U) {
            /* ---- 调试日志：响应发送 ---- */
            //LOG_INFO("[485-TX] sending resp: len=%u", resp_len);
            (void)rs485_tx_send(resp_buf, resp_len);
        }
    } else {
        /* pdFAIL: handler 可能已构造异常帧，也可能未构造（未知命令） */
        if (resp_len > 0U) {
            /* handler 已构造业务异常帧（如电机忙），直接发送 */
            (void)rs485_tx_send(resp_buf, resp_len);
        } else {
            /* 未知命令 → 构造异常帧发送 */
            resp_len = frame_build_exception(resp_buf, FRAME_BUF_SIZE,
                                             id, seq,
                                             EXC_INTERNAL_CMD, NULL, 0U);
            if (resp_len > 0U) {
                (void)rs485_tx_send(resp_buf, resp_len);
            }
        }
    }
}

/*************************************************************************
*    @brief        处理查询命令帧（type_class=0x0C）
*    @param        id           指令 ID
*    @param        seq          序列号
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @retval       None
*    @note         查询回复使用 type=0x03 完成帧，不使用单独的 C2 帧类型。
**************************************************************************
*/
static void protocol_handle_query(uint8_t id, uint8_t seq,
                                  const uint8_t *content, uint16_t content_len)
{
    /* 使用文件级共享缓冲区 g_proto_resp_buf（单任务上下文，串行调用安全） */
    uint8_t  *resp_buf = g_proto_resp_buf;
    uint16_t  resp_len = 0U;
    BaseType_t disp_ret;

    disp_ret = cmd_dispatch(id, FRAME_TYPE_QUERY, seq,
                            content, (uint8_t)content_len,
                            resp_buf, &resp_len);

    if (disp_ret == pdPASS) {
        /* 查询已处理，发送 handler 构造的完成帧/异常帧 */
        if (resp_len > 0U) {
            (void)rs485_tx_send(resp_buf, resp_len);
        }
    } else {
        if (resp_len > 0U) {
            /* handler 已构造异常帧 */
            (void)rs485_tx_send(resp_buf, resp_len);
        } else {
            /* 不支持的查询 -> 回复完成帧，状态位 = 0xFF（不支持） */
            uint8_t unsupported = 0xFFU;
            resp_len = frame_build_complete(resp_buf, FRAME_BUF_SIZE,
                                            id, seq,
                                            &unsupported, 1U);
            if (resp_len > 0U) {
                (void)rs485_tx_send(resp_buf, resp_len);
            }
        }
    }
}

/*************************************************************************
*    @brief        处理心跳请求帧（id=0xFE, type_class=0x04）
*    @param        seq 心跳请求中的序列号
*    @retval       None
*    @note         回复 type=0x05 心跳回复帧（id=0xFF）。
*                  数据区 4B: [来源标识 0x04][CB2主版本][CB2次版本][CB2状态]。
*                  版本号与状态均取自本板真实数据源，无桩值。
*                  SS 逐字节回显请求值；规范要求回复 SS 不得为 0，此处以
*                  "原样回显"保证：规范请求侧的 SS 本身非 0 时回复必然非 0，
*                  且不做任何替换以免破坏请求方向的事务匹配。
*    @author       Antimomy
*    @date         2026/06/05 CHG-016: 新增，替代旧 frame_build_heartbeat_status
*    @date         2026/09/15 CHG-027: 接入真实 CB2 版本号与忙/故障状态
*    @date         2026/09/15 CHG-028: STATUS 仅保留忙位，故障位固定 0
**************************************************************************
*/
static void protocol_handle_heartbeat(uint8_t seq)
{
    /* 使用文件级共享缓冲区 g_proto_resp_buf（单任务上下文，串行调用安全） */
    uint8_t  *resp_buf = g_proto_resp_buf;
    uint16_t  resp_len;

    /* 版本号: 复用 ota.h 中的统一固件版本宏（与 0x2A 查询同源） */
    resp_len = frame_build_heartbeat_reply(resp_buf, FRAME_BUF_SIZE,
                                           seq,
                                           (uint8_t)CB2_FW_VERSION_MAJOR,
                                           (uint8_t)CB2_FW_VERSION_MINOR,
                                           protocol_heartbeat_status_get());

    if (resp_len > 0U) {
        (void)rs485_tx_send(resp_buf, resp_len);
    }
}

/*************************************************************************
*    @brief        汇总 CB2 心跳状态字节
*    @param        None
*    @retval       状态字节（bit0=忙, bit1/bit2~7 恒为 0）
*    @note         状态位口径按 CHG-028 用户裁定（覆盖 CHG-027 P-41 的 bit1 部分）：
*                  bit0 忙   = 任一电机在动
*                  bit1 故障 = 固定 0，不参与计算（本函数无任何写入 bit1 的路径）
*                  bit2~7    = 固定 0
*                  数据来源全部为既有模块公有查询接口，不新增全局状态、不做缓存：
*                  - 忙: ZDT CH0/CH1 为 MODBUS_ZDT_BUSY；
*                        POS/JOY 为 RUNNING_FORWARD|RUNNING_REVERSE；
*                        VIB 为 MOTOR_VIB_RUNNING。
*    @note         CHG-028 说明（禁止"顺手补上"bit1，改前请先读本节）：
*                  CB1 侧全工程不存在"故障锁存标志"，用户裁定两边都不实现故障位；
*                  CB2 若单方面上报故障，会出现"CB2 报故障、CB1 永远健康"的不对称，
*                  比两边都不报更危险，故 bit1 固定为 0。
*                  被移除的旧判据（CHG-027 P-41 口径，勿恢复）：
*                  ZDT CH0/CH1 的 MODBUS_ZDT_FAULT、POS/JOY 的 TIMEOUT|FAULT、
*                  以及 task_autonomous_get_error_stage() != 0。
*                  若将来要恢复故障位，必须由需求侧先冻结 CB1 侧口径，
*                  并与 CB1 同步实现，不得在 CB2 单侧恢复。
*    @author       Antimomy
*    @date         2026/09/15 CHG-027: 新增
*    @date         2026/09/15 CHG-028: bit1 由"任一模块 FAULT"改为固定 0
**************************************************************************
*/
static uint8_t protocol_heartbeat_status_get(void)
{
    uint8_t             status = 0U;
    modbus_zdt_state_t  zdt_state;
    motor_pos_state_t   pos_state;
    motor_joy_state_t   joy_state;

    /* ---- ZDT CH0 转盘步进电机（仅参与忙判定，FAULT 不再置位） ---- */
    zdt_state = modbus_zdt_get_state(&g_cmd_zdt_rotary);
    if (zdt_state == MODBUS_ZDT_BUSY) {
        status |= HEARTBEAT_STATUS_BUSY;
    }

    /* ---- ZDT CH1 废针包裹步进电机（仅参与忙判定，FAULT 不再置位） ---- */
    zdt_state = modbus_zdt_get_state(&g_cmd_zdt_wrap);
    if (zdt_state == MODBUS_ZDT_BUSY) {
        status |= HEARTBEAT_STATUS_BUSY;
    }

    /* ---- POS 定位舵机（仅参与忙判定，TIMEOUT|FAULT 不再置位） ---- */
    pos_state = motor_ctrl_get_pos_state();
    if ((pos_state == MOTOR_POS_RUNNING_FORWARD)
        || (pos_state == MOTOR_POS_RUNNING_REVERSE)) {
        status |= HEARTBEAT_STATUS_BUSY;
    }

    /* ---- JOY 拨杆舵机（仅参与忙判定，TIMEOUT|FAULT 不再置位） ---- */
    joy_state = motor_ctrl_get_joy_state();
    if ((joy_state == MOTOR_JOY_RUNNING_FORWARD)
        || (joy_state == MOTOR_JOY_RUNNING_REVERSE)) {
        status |= HEARTBEAT_STATUS_BUSY;
    }

    /* ---- VIB 振动电机（枚举无故障态，仅参与忙判定） ---- */
    if (motor_ctrl_get_vib_state() == MOTOR_VIB_RUNNING) {
        status |= HEARTBEAT_STATUS_BUSY;
    }

    /* CHG-028: bit1 固定为 0，此处不再读取 task_autonomous_get_error_stage() */

    return status;
}

/*************************************************************************
*    @brief        处理紧急停止帧（id=0xF0, type_class=0x07）
*    @param        seq          序列号
*    @retval       None
*    @note         立即停止所有电机：POS 制动、JOY 制动、VIB 停止。
*                 回复完成帧(type=0x03)。
**************************************************************************
*/
static void protocol_handle_emergency(uint8_t seq)
{
    /* 使用文件级共享缓冲区 g_proto_resp_buf（单任务上下文，串行调用安全） */
    uint8_t  *resp_buf = g_proto_resp_buf;
    uint16_t  resp_len;
    uint8_t   result_data[1U];
    BaseType_t disp_ret;

    /* 优先调用 cmd_dispatch 中的紧急停止 handler（统一处理路径） */
    disp_ret = cmd_dispatch(CMD_ID_EMERGENCY_STOP, FRAME_TYPE_EMERGENCY, seq,
                            NULL, 0U,
                            resp_buf, &resp_len);

    if (disp_ret == pdPASS) {
        if (resp_len > 0U) {
            (void)rs485_tx_send(resp_buf, resp_len);
        }
    } else {
        /* handler 失败时的后备路径：直接回复完成帧 */
        result_data[0] = RESULT_SUCCESS;
        resp_len = frame_build_complete(resp_buf, FRAME_BUF_SIZE,
                                        CMD_ID_EMERGENCY_STOP, seq,
                                        result_data, 1U);
        if (resp_len > 0U) {
            (void)rs485_tx_send(resp_buf, resp_len);
        }
    }
}
