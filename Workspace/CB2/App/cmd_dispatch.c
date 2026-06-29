#include "cmd_dispatch.h"

#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "frame_builder.h"
#include "limit_switch.h"
#include "modbus_zdt.h"
#include "motor_config.h"
#include "ota.h"
#include "print_code.h"
#include "printer_ZDT_X42S.h"
#include "printer_common.h"
#include "qr_print.h"
#include "proto_types.h"
#include "sensor_input.h"
#include "task_autonomous.h"
#include "task_patch_needle.h"
#include "task_motor_ctrl.h"
#include "task_print.h"

#include <stddef.h>

/* FreeRTOS 延时（LF 发送后等待打印机处理） */
#include "FreeRTOS.h"
#include "task.h"

/* ======== 私有类型定义 ======== */

/*************************************************************************
*    @brief        命令分发表条目（V1.1 正式版协议）
*    @note         id:              指令 ID
*                  accept_types:    接受的帧类别掩码（bit0=0x01 控制, bit1=0x0C 查询）
*                  handler_control: type=0x01 控制命令处理函数
*                  handler_query:   type=0x0C 查询命令处理函数
**************************************************************************
*/
typedef struct {
    uint8_t              id;
    uint8_t              accept_types;
    cmd_handler_v2_fn_t  handler_control;
    cmd_handler_v2_fn_t  handler_query;
} cmd_entry_v2_t;

/* ======== 类型掩码 ======== */

#define CMD_ACCEPT_CONTROL  0x01U   /* 接受 0x01 控制命令 */
#define CMD_ACCEPT_QUERY    0x02U   /* 接受 0x0C 查询命令 */

/* ======== 诊断开关 ======== */

/**
 * 废针包裹电机诊断旁路
 * 1: 跳过所有 MODBUS/ZDT 实际操作，直接返回 ACK，用于隔离卡死问题在 MODBUS 通信层还是协议层
 * 0: 正常模式
 */
#define WASTE_WRAP_DIAG_BYPASS  0

/* ======== 全局变量 ======== */

/* ======== OTA pkt_seq 会话状态 ======== */

/* 期望的下一个 0x61 数据包 seq（在 0x60 进入时重置为 0） */
static uint16_t s_ota_expected_seq = 0U;
/* OTA 会话是否有效（seq 校验失败或未初始化时标记为 false） */
static bool s_ota_session_valid = false;

/* ======== 私有函数声明 ======== */

/* 0x10 转盘电机旋转 (控制) — 由旧 0x00 电机参数设置重构 */
static BaseType_t cmd_handler_rotary_motor(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len);

/* 0x10 转盘电机状态查询 */
static BaseType_t cmd_handler_rotary_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                   const uint8_t *content, uint8_t content_len,
                                                   uint8_t *resp_buf, uint16_t *resp_len);

/* 0x11 拨杆电机动作 (控制) — 由旧 0x01 电机控制拆分 */
static BaseType_t cmd_handler_joy_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len);

/* 0x11 拨杆电机状态查询 */
static BaseType_t cmd_handler_joy_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len);

/* 0x12 废针包裹电机 (控制) — 由旧 0x50 还针流程重构 */
static BaseType_t cmd_handler_waste_wrap(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len);

/* 0x12 废针包裹电机 (查询) */
static BaseType_t cmd_handler_waste_wrap_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len);

/* 0x13 震动电机控制 (控制) — 由旧 0x01 电机控制拆分 */
static BaseType_t cmd_handler_vib_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len);

/* 0x13 震动电机状态查询 */
static BaseType_t cmd_handler_vib_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len);

/* 0x14 定位电机控制 (控制) — 由旧 0x01 电机控制拆分 */
static BaseType_t cmd_handler_pos_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len);

/* 0x14 定位电机状态查询 */
static BaseType_t cmd_handler_pos_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len);

/* 0x15 设置吐纸打印编号序号 (控制) — TODO 桩 */
static BaseType_t cmd_handler_set_print_code(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len);

/* 0x16 领针复合出针 (控制) — 由旧 0x60 领针流程 + 旧 0x40 补针流程合并 */
static BaseType_t cmd_handler_needle_dispense_ctrl(uint8_t id, uint8_t type, uint8_t seq,
                                                    const uint8_t *content, uint8_t content_len,
                                                    uint8_t *resp_buf, uint16_t *resp_len);

/* 0x16 领针复合出针 (查询) */
static BaseType_t cmd_handler_needle_dispense_query(uint8_t id, uint8_t type, uint8_t seq,
                                                     const uint8_t *content, uint8_t content_len,
                                                     uint8_t *resp_buf, uint16_t *resp_len);

/* 0x17 打印机独立控制 (控制) -- 队列异步模式 */
static BaseType_t cmd_handler_printer_independent(uint8_t id, uint8_t type, uint8_t seq,
                                                   const uint8_t *content, uint8_t content_len,
                                                   uint8_t *resp_buf, uint16_t *resp_len);

/* 0x18 暂停打印 (控制) */
static BaseType_t cmd_handler_print_pause(uint8_t id, uint8_t type, uint8_t seq,
                                           const uint8_t *content, uint8_t content_len,
                                           uint8_t *resp_buf, uint16_t *resp_len);

/* 0x19 继续打印 (控制) */
static BaseType_t cmd_handler_print_resume(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len);

/* 0x40 传感器状态查询 (查询) — TODO 桩 */
static BaseType_t cmd_handler_sensor_query(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len);

/* 0x50 定位电机测试 (控制) — TODO 桩 */
static BaseType_t cmd_handler_pos_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len);

/* 0x51 拨杆电机测试 (控制) — TODO 桩 */
static BaseType_t cmd_handler_joy_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len);

/* 0x52 震动电机测试 (控制) — TODO 桩 */
static BaseType_t cmd_handler_vib_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len);

/* 0x53 废针电机老化 (控制) — TODO 桩 */
static BaseType_t cmd_handler_waste_aging(uint8_t id, uint8_t type, uint8_t seq,
                                           const uint8_t *content, uint8_t content_len,
                                           uint8_t *resp_buf, uint16_t *resp_len);

/* 0x54 设备老化控制 (控制) — 由旧 0x70 老化重构 */
static BaseType_t cmd_handler_device_aging_ctrl(uint8_t id, uint8_t type, uint8_t seq,
                                                 const uint8_t *content, uint8_t content_len,
                                                 uint8_t *resp_buf, uint16_t *resp_len);

/* 0x54 设备老化控制 (查询) */
static BaseType_t cmd_handler_device_aging_query(uint8_t id, uint8_t type, uint8_t seq,
                                                  const uint8_t *content, uint8_t content_len,
                                                  uint8_t *resp_buf, uint16_t *resp_len);

/* 0xF0 紧急停止 (紧急停止) — TODO 桩，由 task_protocol 提前拦截 */
static BaseType_t cmd_handler_emergency_stop(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len);

/* ---- OTA 命令处理函数 ---- */

/* 0x60 进入 OTA */
static BaseType_t cmd_handler_ota_enter(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len);

/* 0x61 OTA 数据块 */
static BaseType_t cmd_handler_ota_data(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len);

/* 0x62 OTA 校验应用 */
static BaseType_t cmd_handler_ota_verify(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len);

/* ======== 命令分发表 ======== */

/*************************************************************************
*    @brief        命令分发表（V1.1 正式版协议 CB2 命令集）
*    @note         按 id 升序排列。
*                  心跳（Id=0xFE/0xFF）不在此表中，由 task_protocol 单独拦截。
*                  紧急停止（Id=0xF0）虽在此表中，但 task_protocol 在路由中优先拦截。
**************************************************************************
*/
static const cmd_entry_v2_t g_cmd_table[] = {
    /* Id                      类型              控制处理                    查询处理 */
    { CMD_ID_ROTARY_MOTOR,    CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_rotary_motor,       cmd_handler_rotary_motor_query },
    { CMD_ID_JOY_MOTOR,       CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_joy_motor,          cmd_handler_joy_motor_query },
    { CMD_ID_WASTE_WRAP,      CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_waste_wrap, cmd_handler_waste_wrap_query },
    { CMD_ID_VIB_MOTOR,       CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_vib_motor,          cmd_handler_vib_motor_query },
    { CMD_ID_POS_MOTOR,       CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_pos_motor,          cmd_handler_pos_motor_query },
    { CMD_ID_SET_PRINT_CODE,  CMD_ACCEPT_CONTROL, cmd_handler_set_print_code,     NULL },
    { CMD_ID_NEEDLE_DISPENSE, CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_needle_dispense_ctrl, cmd_handler_needle_dispense_query },
    { CMD_ID_PRINTER_CTRL,    CMD_ACCEPT_CONTROL, cmd_handler_printer_independent, NULL },
    { CMD_ID_PRINT_PAUSE,     CMD_ACCEPT_CONTROL, cmd_handler_print_pause,         NULL },
    { CMD_ID_PRINT_RESUME,    CMD_ACCEPT_CONTROL, cmd_handler_print_resume,        NULL },
    { CMD_ID_SENSOR_QUERY,    CMD_ACCEPT_QUERY,   NULL,                           cmd_handler_sensor_query },
    { CMD_ID_POS_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_pos_test,           NULL },
    { CMD_ID_JOY_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_joy_test,           NULL },
    { CMD_ID_VIB_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_vib_test,           NULL },
    { CMD_ID_WASTE_AGING,     CMD_ACCEPT_CONTROL, cmd_handler_waste_aging,        NULL },
    { CMD_ID_DEVICE_AGING,    CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_device_aging_ctrl, cmd_handler_device_aging_query },
    { CMD_ID_OTA_ENTER,       CMD_ACCEPT_CONTROL, cmd_handler_ota_enter,         NULL },
    { CMD_ID_OTA_DATA,        CMD_ACCEPT_CONTROL, cmd_handler_ota_data,          NULL },
    { CMD_ID_OTA_VERIFY,      CMD_ACCEPT_CONTROL, cmd_handler_ota_verify,        NULL },
    { CMD_ID_EMERGENCY_STOP,  CMD_ACCEPT_CONTROL, cmd_handler_emergency_stop,     NULL },
};

/* ======== 分发表条目数 ======== */

#define CMD_TABLE_SIZE  (sizeof(g_cmd_table) / sizeof(g_cmd_table[0]))

/* ======== ZDT 转盘电机 MODBUS 控制实例 ======== */

/** ZDT #1 转盘步进电机控制实例 (CH0, USART0), 首次使用时懒初始化 */
modbus_zdt_t g_cmd_zdt_rotary = {0};

/** ZDT CH0 懒初始化标志: 0=未初始化, 1=已初始化 */
static uint8_t g_zdt_rotary_initialized = 0U;

/** ZDT #2 废针包裹电机控制实例 (CH1, USART1), 首次使用时懒初始化 */
modbus_zdt_t g_cmd_zdt_wrap = {0};

/** ZDT CH1 懒初始化标志: 0=未初始化, 1=已初始化 */
static uint8_t g_zdt_wrap_initialized = 0U;

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        命令分派入口（V1.1 正式版协议）
*    @param        id           指令 ID
*    @param        type         类型 TP（bit6-0 帧类别: 0x01=控制, 0x0C=查询）
*    @param        seq          序列号 SS
*    @param        content      数据区指针
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出参数：回复帧有效长度
*    @retval       pdPASS 命令已查表匹配并执行, pdFAIL 未知命令
*    @note         线性查表，表项较少，无需哈希或二分。
*                  提取 type & 0x7F 帧类别后匹配 handler。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议，新增 seq、更新命令表
**************************************************************************
*/
BaseType_t cmd_dispatch(uint8_t id, uint8_t type, uint8_t seq,
                        const uint8_t *content, uint8_t content_len,
                        uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t i;
    uint8_t type_class;

    /* 参数校验 */
    if ((resp_buf == NULL) || (resp_len == NULL)) {
        return pdFAIL;
    }

    /* 初始化输出 */
    *resp_len = 0U;

    /* 提取帧类别（去除 bit7 ACK 标志） */
    type_class = FRAME_CLASS(type);

    /* 线性查表分派 */
    for (i = 0U; i < CMD_TABLE_SIZE; i++) {
        if (g_cmd_table[i].id == id) {
            cmd_handler_v2_fn_t handler = NULL;

            /* 根据帧类别选择对应 handler */
            if (((type_class == FRAME_TYPE_CONTROL) || (type_class == FRAME_TYPE_OTA_CMD) || (type_class == FRAME_TYPE_OTA_DATA))
                && ((g_cmd_table[i].accept_types & CMD_ACCEPT_CONTROL) != 0U)) {
                handler = g_cmd_table[i].handler_control;
            } else if ((type_class == FRAME_TYPE_QUERY) && ((g_cmd_table[i].accept_types & CMD_ACCEPT_QUERY) != 0U)) {
                handler = g_cmd_table[i].handler_query;
            }

            if (handler != NULL) {
                return handler(id, type, seq, content, content_len, resp_buf, resp_len);
            } else {
                return pdFAIL;
            }
        }
    }

    /* 未知命令 */
    return pdFAIL;
}

/* ======== 0x10 转盘电机旋转 (控制) ======== */

/*************************************************************************
*    @brief        转盘电机旋转处理
*    @param        id           指令 ID（固定为 0x10）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：
*                               - 1B模式: [针盒编号 1B] (0x00=归零位, 1-31=目标针盒)
*                               - 2B模式: [保留 1B][步数 1B] (步数!=0 时按脉冲相对旋转)
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         异步型命令: 懒初始化 ZDT CH0 → ZDT 传感器定位或按步数相对旋转。
*                  - 1B模式 (针盒定位): 调用 modbus_zdt_rotary_goto() 传感器定位
*                  - 2B模式 (步数旋转): 调用 modbus_zdt_rotary_position() 按脉冲旋转
*                  启动成功后回复 ACK，完成/异常由 task_motor_ctrl 异步发送。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议
*    @date         2026/06/11 CHG-027: 支持数据区第2字节步数参数
**************************************************************************
*/
static BaseType_t cmd_handler_rotary_motor(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    box_num;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

    /* ---- 调试日志：函数入口 ---- */
//    LOG_INFO("[CMD-ROTARY] ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);
    if (content != NULL && content_len > 0U) {
        if (content_len == 1U) {
//            LOG_INFO("[CMD-ROTARY] content[0]=0x%02X", content[0]);
        } else if (content_len >= 2U) {
//            LOG_INFO("[CMD-ROTARY] content[0]=0x%02X, content[1]=0x%02X",
//                     content[0], content[1]);
        }
    }

    /* 参数校验: 至少需要 1 字节 */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[CMD-ROTARY] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* PD0 探针位置传感器异常: 低电平=触发, 拒接转盘指令 */
    if (gpio_input_bit_get(BSP_TT_DET_PORT, BSP_TT_DET_PIN) == SET) {
        LOG_INFO("[CMD-ROTARY] TT sensor fault, command rejected");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_TT_SENSOR_FAULT, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 懒初始化 ZDT CH0 */
    if (g_zdt_rotary_initialized == 0U) {
//        LOG_INFO("[CMD-ROTARY] ZDT CH0 not initialized, calling modbus_zdt_init...");
        ret = modbus_zdt_init(&g_cmd_zdt_rotary, MODBUS_ZDT_CH0,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret != pdPASS) {
//            LOG_INFO("[CMD-ROTARY] FAIL: modbus_zdt_init returned pdFAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        g_zdt_rotary_initialized = 1U;
//        LOG_INFO("[CMD-ROTARY] ZDT CH0 initialized successfully");
    }

    /* 判断旋转模式: 2B模式 (步数旋转) vs 1B模式 (针盒定位) */
//    LOG_INFO("[CMD-ROTARY] Mode check: content_len=%u, content[1]=0x%02X",
//             content_len, (content_len >= 2U) ? content[1U] : 0x00U);
    if ((content_len >= 2U) && (content[1U] != 0U)) {
//        LOG_INFO("[CMD-ROTARY] Enter 2B mode (step rotation)");
        /* ---- 2B模式: 按步数相对旋转 ---- */
        uint8_t  step_param = content[1U];
        uint32_t pulses;
        uint16_t dir;
        uint16_t speed_rpm;

//        LOG_INFO("[CMD-ROTARY] 2B mode: step_param=0x%02X", step_param);

        /* 步数参数换算为脉冲数 (临时假设: 1 step = 1 pulse, 待确认) */
        pulses = (uint32_t)step_param;

        /* 方向 (临时假设: 固定 CW, 待确认是否从第1字节编码) */
        dir = MODBUS_ZDT_ROTARY_STEP_DIR;

        /* 转盘 CH0 方向反转开关（仅影响 CH0，不影响 CH1） */
        if (MODBUS_ZDT_ROTARY_DIR_INVERT) {
            dir = (dir == MODBUS_ZDT_DIR_CW) ? MODBUS_ZDT_DIR_CCW : MODBUS_ZDT_DIR_CW;
        }

        /* 速度 (临时假设: 使用默认速度 10 RPM, 待确认) */
        speed_rpm = MODBUS_ZDT_EMM_DEFAULT_SPEED;

//        LOG_INFO("[CMD-ROTARY] calling modbus_zdt_rotary_position (dir=%u, pulses=%u, speed=%u)...",
//                 dir, (unsigned int)pulses, speed_rpm);

        /* 启动 ZDT 按步数相对旋转 */
        ret = modbus_zdt_rotary_position(&g_cmd_zdt_rotary, dir, pulses, speed_rpm);
        if (ret != pdPASS) {
//            LOG_INFO("[CMD-ROTARY] FAIL: modbus_zdt_rotary_position returned pdFAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

//        LOG_INFO("[CMD-ROTARY] modbus_zdt_rotary_position SUCCESS, registering async notify");

        /* 注册异步通知追踪 */
        motor_ctrl_set_zdt0_pending(id, seq);

        /* 异步型: 回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[CMD-ROTARY] EXIT: 2B mode ACK sent, resp_len=%u", len);
        return pdPASS;
    }

    /* ---- 1B模式: 按针盒编号定位 (原逻辑, 向后兼容) ---- */
//    LOG_INFO("[CMD-ROTARY] Enter 1B mode (box positioning)");
    box_num = content[0U];
//    LOG_INFO("[CMD-ROTARY] 1B mode: box_num=0x%02X", box_num);

    /* 校验针盒编号: 0-31 (0-based, 0=归零位/回零) */
    if (box_num >= MODBUS_ZDT_BOX_COUNT) {
//        LOG_INFO("[CMD-ROTARY] FAIL: box_num out of range (0x%02X >= %u)",
//                 box_num, (unsigned int)MODBUS_ZDT_BOX_COUNT);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[CMD-ROTARY] calling modbus_zdt_rotary_goto (box_num=%u, offset_mode=NORMAL)...", box_num);

    /* 启动 ZDT 转盘旋转至目标针盒（0x10 使用 OFFSET_MODE_NORMAL） */
    ret = modbus_zdt_rotary_goto(&g_cmd_zdt_rotary, box_num, OFFSET_MODE_NORMAL);
    if (ret != pdPASS) {
//        LOG_INFO("[CMD-ROTARY] FAIL: modbus_zdt_rotary_goto returned pdFAIL");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[CMD-ROTARY] modbus_zdt_rotary_goto SUCCESS, registering async notify");

    /* 注册异步通知追踪（使用新 ID 0x10） */
    motor_ctrl_set_zdt0_pending(id, seq);

    /* 异步型: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[CMD-ROTARY] EXIT: 1B mode ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x10 转盘电机状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        转盘电机状态查询 - 返回电机运行状态和当前针盒位置
*    @param        id           指令 ID（固定为 0x10）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 3 字节：
*                  [0] 结果: 0x00=成功
*                  [1] 状态: 0x00=空闲, 0x01=运行中, 0x02=完成, 0x03=故障
*                  [2] 当前针盒: 0x00=零位, 0x01-0x13=盒1-19, 0xFF=未校准
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static BaseType_t cmd_handler_rotary_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                   const uint8_t *content, uint8_t content_len,
                                                   uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  status_data[3U];
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

    /* 字节 0: 结果 */
    status_data[0U] = 0x00U;  /* 成功 */

    /* 字节 1: 转盘电机运行状态（枚举值直接对应协议定义） */
    status_data[1U] = (uint8_t)modbus_zdt_get_state(&g_cmd_zdt_rotary);

    /* 字节 2: 当前针盒编号（0=零位, 1-19=针盒, 0xFF=未校准） */
    status_data[2U] = modbus_zdt_get_current_box();

    /* 回复完成帧 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 3U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x11 拨杆电机动作 (控制, 异步型) ======== */

/*************************************************************************
*    @brief        拨杆电机动作处理
*    @param        id           指令 ID（固定为 0x11）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[次数 1B]，每次动作拨出 1 根针
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效或电机忙
**************************************************************************
*/
static BaseType_t cmd_handler_joy_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    times;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

    /* 参数校验: 至少需要 1 字节 [次数] */
    if ((content == NULL) || (content_len < 1U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    times = content[0U];
    if (times == 0U) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 启动 JOY 拨杆电机往返序列 */
    ret = motor_ctrl_start_joy(id, seq, (uint16_t)times);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 异步型: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x11 拨杆电机状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        拨杆电机状态查询 - 返回电机运行状态
*    @param        id           指令 ID（固定为 0x11）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 2 字节：
*                  [0] 结果: 0x00=成功
*                  [1] 状态: 0x00=空闲, 0x01=运行中, 0x02=完成, 0x03=超时, 0x04=故障
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static BaseType_t cmd_handler_joy_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t      status_data[2U];
    uint16_t     len;
    motor_joy_state_t joy_state;

    (void)type;
    (void)content;
    (void)content_len;

    /* 字节 0: 结果 */
    status_data[0U] = 0x00U;  /* 成功 */

    /* 字节 1: 拨杆电机运行状态映射 */
    joy_state = motor_ctrl_get_joy_state();
    switch (joy_state) {
        case MOTOR_JOY_IDLE:
            status_data[1U] = 0x00U;  /* 空闲 */
            break;
        case MOTOR_JOY_RUNNING_FORWARD:
        case MOTOR_JOY_RUNNING_REVERSE:
            status_data[1U] = 0x01U;  /* 运行中 */
            break;
        case MOTOR_JOY_DONE:
            status_data[1U] = 0x02U;  /* 完成 */
            break;
        case MOTOR_JOY_TIMEOUT:
            status_data[1U] = 0x03U;  /* 超时 */
            break;
        case MOTOR_JOY_FAULT:
            status_data[1U] = 0x04U;  /* 故障 */
            break;
        default:
            status_data[1U] = 0x04U;  /* 默认故障 */
            break;
    }

    /* 回复完成帧 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 2U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x12 废针包裹电机（还针操作：电机旋转 + 循环打印协同）(控制, 异步型) ======== */

/*************************************************************************
*    @brief        废针包裹电机处理 — 还针操作：ZDT CH1 电机旋转 + 热敏打印机循环打印 QR/黑块协同
*    @param        id           指令 ID（固定为 0x12）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[0x02][距离 2B 大端, 单位 0.01mm]
*    @param        content_len  数据区长度（期望 >= 3）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         仅接受 action=0x01/0x02/0x03:
*                  - action=0x01 或 0x02, remain>0 且电机未运行: 懒初始化 ZDT CH1 → 加载 Flash 配置
*                    → 启动电机 → 队列 PRINT_JOB_FORMATTED_LOOP（对齐 0x17 action=0x04 格式化循环打印）
*                    → 回复 ACK (启动)
*                  - action=0x01 或 0x02, remain>0 且电机运行中: 清暂停标志
*                    → 若循环已退出则重新队列, 回复 ACK (继续, 对齐 0x19 继续打印)
*                  - action=0x03: printer_pause_set(1) 暂停循环打印（对齐 0x18 暂停打印）
*                    → 停电机 → 回复 ACK (暂停)
*                  - remain=0: g_print_loop_stop=1 让循环自行退出清理（对齐 0x17 action=0x00 停止）
*                    → 停电机 → 回复完成帧 (停止)
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/03 接入 modbus_zdt CH1 废针包裹电机驱动
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议
*    @date         2026/06/18 统一为 distance-update 语义, 移除分离的 start/stop
**************************************************************************
*/
static BaseType_t cmd_handler_waste_wrap(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t   remain;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

//    LOG_INFO("[WASTE_WRAP] ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 需要 3 字节 [action][distance_H][distance_L]
     * action=0x01 启动, action=0x02 距离更新/继续/恢复,
     * action=0x03 暂停（对齐 0x18 暂停打印语义） */
    if ((content == NULL) || (content_len < 3U)) {
//        LOG_INFO("[WASTE_WRAP] FAIL: bad params");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    if (content[0U] != 0x01U && content[0U] != 0x02U && content[0U] != 0x03U) {
//        LOG_INFO("[WASTE_WRAP] FAIL: invalid action=0x%02X", content[0U]);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    remain = ((uint16_t)content[1U] << 8U) | (uint16_t)content[2U];
//    LOG_INFO("[WASTE_WRAP] DIST_UPDATE: remain=%u", (unsigned int)remain);

    /* ---- action=0x03 或 remain=0: 暂停/停止 ---- */
    if ((content[0U] == 0x03U) || (remain == 0U)) {
        printer_pause_set(1U);
        if (remain == 0U) {
            g_print_loop_stop = 1U;
        }
        /* 仅当电机曾被 CB2 的 0x12 启动过，才发 MODBUS 停止 */
        if (g_cmd_zdt_wrap.state == MODBUS_ZDT_BUSY) {
#if !WASTE_WRAP_DIAG_BYPASS
            modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
#endif
        }
        g_cmd_zdt_wrap.state = MODBUS_ZDT_IDLE;

        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq, NULL, 0U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* ---- remain > 0: 完整启动（电机发送 + 循环打印） ---- */

    /* ---- 若电机已在运行，恢复循环打印 ---- */
    if (g_cmd_zdt_wrap.state == MODBUS_ZDT_BUSY) {
        printer_pause_set(0U);
        if (g_print_loop_active == 0U) {
            print_job_t job;
            job.cmd = PRINT_JOB_FORMATTED_LOOP;
            (void)xQueueSend(g_print_queue, &job, 0U);
        }
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

#if !WASTE_WRAP_DIAG_BYPASS
    /* ---- 懒初始化 ZDT CH1 ---- */
    if (g_zdt_wrap_initialized == 0U) {
        LOG_INFO("[WASTE_WRAP] ZDT CH1 init start");
        ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret != pdPASS) {
            LOG_INFO("[WASTE_WRAP] FAIL: modbus_zdt_init CH1 failed");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        g_zdt_wrap_initialized = 1U;
        LOG_INFO("[WASTE_WRAP] ZDT CH1 init OK");
    }

    /* ---- 诊断：MODBUS 地址扫描（仅 BYPASS 模式启用） ---- */
#if WASTE_WRAP_DIAG_BYPASS
    modbus_zdt_diag_scan_addr();
#endif

    /* ---- 电机参数 ---- */
    {
        uint16_t base_speed;
        uint16_t base_current;
        uint32_t cumulative_rev;
        uint16_t actual_speed;
        uint16_t actual_current;

        motor_config_load(&base_speed, &base_current, &cumulative_rev);

#if MODBUS_ZDT_WASTE_WRAP_SPEED != 0U
        actual_speed = MODBUS_ZDT_WASTE_WRAP_SPEED;
        (void)cumulative_rev;
#else
        actual_speed = motor_config_calc_speed(base_speed, cumulative_rev);
#endif

#if MODBUS_ZDT_WASTE_WRAP_CURRENT != 0U
        actual_current = MODBUS_ZDT_WASTE_WRAP_CURRENT;
#else
        actual_current = motor_config_calc_current(base_current, cumulative_rev);
#endif

//        LOG_INFO("[WASTE_WRAP] motor: speed=%u.%uRPM current=%umA",
//                 (unsigned int)(actual_speed / 10U), (unsigned int)(actual_speed % 10U),
//                 (unsigned int)actual_current);

        if (modbus_zdt_set_speed(&g_cmd_zdt_wrap, actual_speed) != pdPASS) {
//            LOG_INFO("[WASTE_WRAP] WARN: set_speed failed");
        }
        if (modbus_zdt_set_max_current(&g_cmd_zdt_wrap, actual_current) != pdPASS) {
//            LOG_INFO("[WASTE_WRAP] WARN: set_max_current failed");
        }
        if (modbus_zdt_set_accel(&g_cmd_zdt_wrap, MODBUS_ZDT_WASTE_WRAP_ACCEL) != pdPASS) {
//            LOG_INFO("[WASTE_WRAP] WARN: set_accel failed");
        }
    }

    /* ---- 启动废针包裹电机 (MODBUS 速度模式 + 力矩控制) ---- */
    LOG_INFO("[WASTE_WRAP] motor start...");
    ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
    if (ret != pdPASS) {
        LOG_INFO("[WASTE_WRAP] FAIL: motor start failed");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }
//    LOG_INFO("[WASTE_WRAP] motor start OK");
#else
    /* ---- 诊断旁路：跳过 MODBUS 通信，手动标记 BUSY ---- */
//    LOG_INFO("[WASTE_WRAP] DIAG: skip MODBUS, set state=BUSY");
    g_zdt_wrap_initialized = 1U;
    g_cmd_zdt_wrap.state = MODBUS_ZDT_BUSY;
#endif

    /* 注册异步通知追踪 (安全兜底: 正常由距离=0 停止, 异步通知仅故障时触发) */
    motor_ctrl_set_zdt1_pending(id, seq);

    /* ---- 启动循环打印 ---- */
    g_print_loop_stop = 0U;
    printer_pause_set(0U);
    {
        print_job_t job;

        if (g_print_queue == NULL) {
//            LOG_INFO("[WASTE_WRAP] FAIL: print queue not initialized");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        if (uxQueueSpacesAvailable(g_print_queue) == 0U) {
//            LOG_INFO("[WASTE_WRAP] FAIL: print queue full");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        job.cmd = PRINT_JOB_FORMATTED_LOOP;
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
//            LOG_INFO("[WASTE_WRAP] FAIL: queue send failed");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
//        LOG_INFO("[WASTE_WRAP] loop print started");
    }

    /* 回复 ACK (启动确认) */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[WASTE_WRAP] EXIT: START ACK sent");
    return pdPASS;
}

/* ======== 0x12 废针包裹电机（还针操作）状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        废针包裹电机状态查询 - 返回电机运行状态、打印循环状态和故障标志
*    @param        id           指令 ID（固定为 0x12）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 3 字节：
*                  [0] 电机运行状态: 0x00=空闲, 0x01=运行中
*                  [1] 打印循环状态: 0x00=无循环, 0x01=循环运行中, 0x02=暂停中
*                  [2] 故障标志:     0x00=正常, 0x01=MODBUS通信故障, 0x02=打印机故障
*                  即时型命令：直接回复完成帧。
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static BaseType_t cmd_handler_waste_wrap_query(uint8_t id, uint8_t type, uint8_t seq,
                                                 const uint8_t *content, uint8_t content_len,
                                                 uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  status_data[3U];
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

    /* ---- 字节 0: 电机运行状态 ---- */
    if (g_cmd_zdt_wrap.state == MODBUS_ZDT_BUSY) {
        status_data[0U] = 0x01U;  /* 运行中 */
    } else {
        status_data[0U] = 0x00U;  /* 空闲（含 IDLE / DONE / FAULT 均视为空闲） */
    }

    /* ---- 字节 1: 打印循环状态 ---- */
    if (g_print_loop_active == 0U) {
        status_data[1U] = 0x00U;  /* 无循环 */
    } else if (printer_pause_get() != 0U) {
        status_data[1U] = 0x02U;  /* 暂停中 */
    } else {
        status_data[1U] = 0x01U;  /* 循环运行中 */
    }

    /* ---- 字节 2: 故障标志 ---- */
    if (g_cmd_zdt_wrap.state == MODBUS_ZDT_FAULT) {
        status_data[2U] = 0x01U;  /* MODBUS 通信故障 */
    } else {
        status_data[2U] = 0x00U;  /* 正常 */
    }

    /* 回复完成帧（查询回复使用 type=0x03） */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 3U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x13 震动电机控制 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        震动电机控制处理
*    @param        id           指令 ID（固定为 0x13）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[动作 1B] 0x01=启动, 0x00=停止
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         即时型命令: 立即回复完成帧。
*                  震动电机启动后按设定时长运行，完成后自动停止。
**************************************************************************
*/
static BaseType_t cmd_handler_vib_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t   duration_ms;
    uint16_t   len;
    BaseType_t ret;
    uint8_t    result_data[1U];

    (void)type;

//    LOG_INFO("[VIB-MOTOR] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 需要 2 字节 [时长H][时长L] */
    if ((content == NULL) || (content_len < 2U)) {
//        LOG_INFO("[VIB-MOTOR] Handler FAIL: content is NULL or length < 2");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析时长参数（大端序，单位：毫秒） */
    duration_ms = ((uint16_t)content[0U] << 8) | (uint16_t)content[1U];
//    LOG_INFO("[VIB-MOTOR] Handler: duration_ms=%u", duration_ms);

    if (duration_ms > 0U) {
        /* 启动震动电机（自定义时长） */
//        LOG_INFO("[VIB-MOTOR] Handler: action=START, calling motor_ctrl_start_vib(id=0x%02X, duration=%u)", id, duration_ms);
        ret = motor_ctrl_start_vib(id, duration_ms);
        if (ret != pdPASS) {
//            LOG_INFO("[VIB-MOTOR] Handler FAIL: motor_ctrl_start_vib returned FAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
//        LOG_INFO("[VIB-MOTOR] Handler: motor_ctrl_start_vib SUCCESS");
    } else {
        /* duration_ms=0 表示停止 */
//        LOG_INFO("[VIB-MOTOR] Handler: action=STOP (duration=0), calling motor_ctrl_stop_vib");
        ret = motor_ctrl_stop_vib();
        if (ret != pdPASS) {
//            LOG_INFO("[VIB-MOTOR] Handler FAIL: motor_ctrl_stop_vib returned FAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
//        LOG_INFO("[VIB-MOTOR] Handler: motor_ctrl_stop_vib SUCCESS");
    }

    /* 即时型: 回复完成帧 */
//    LOG_INFO("[VIB-MOTOR] Handler: building complete frame, result=SUCCESS");
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x13 震动电机状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        震动电机状态查询 - 返回电机运行状态
*    @param        id           指令 ID（固定为 0x13）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 2 字节：
*                  [0] 结果: 0x00=成功
*                  [1] 状态: 0x00=空闲, 0x01=运行中, 0x02=完成
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static BaseType_t cmd_handler_vib_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t      status_data[2U];
    uint16_t     len;
    motor_vib_state_t vib_state;

    (void)type;
    (void)content;
    (void)content_len;

    /* 字节 0: 结果 */
    status_data[0U] = 0x00U;  /* 成功 */

    /* 字节 1: 震动电机运行状态映射 */
    vib_state = motor_ctrl_get_vib_state();
    switch (vib_state) {
        case MOTOR_VIB_IDLE:
            status_data[1U] = 0x00U;  /* 空闲 */
            break;
        case MOTOR_VIB_RUNNING:
            status_data[1U] = 0x01U;  /* 运行中 */
            break;
        case MOTOR_VIB_DONE:
            status_data[1U] = 0x02U;  /* 完成 */
            break;
        default:
            status_data[1U] = 0x00U;  /* 默认空闲 */
            break;
    }

    /* 回复完成帧 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 2U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x14 定位电机控制 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        定位电机控制处理
*    @param        id           指令 ID（固定为 0x14）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[动作 1B] 0x01=锁定, 0x00=释放
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         即时型命令: 0x01→POS 电机正转(锁定), 0x00→POS 电机反转(释放)。
**************************************************************************
*/
static BaseType_t cmd_handler_pos_motor(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    action;
    uint16_t   len;
    BaseType_t ret;
    uint8_t    result_data[1U];

    (void)type;

    /* ---- 调试日志：定位电机处理函数入口 ---- */
//    LOG_INFO("[POS] handler entry: content_len=%u", content_len);

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    action = content[0U];

    /* ---- 调试日志：动作类型 ---- */
//    LOG_INFO("[POS] action=0x%02X", action);

    if (action == 0x01U) {
        /* 锁定: POS 电机正转 */
        ret = motor_ctrl_start_pos_forward(id, seq, 1U);
    } else if (action == 0x00U) {
        /* 释放: POS 电机反转 */
        ret = motor_ctrl_start_pos_reverse(id, seq, 1U);
    } else {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 即时型: 回复完成帧 */
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x14 定位电机状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        定位电机状态查询 - 返回电机运行状态
*    @param        id           指令 ID（固定为 0x14）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 2 字节：
*                  [0] 结果: 0x00=成功
*                  [1] 状态: 0x00=空闲, 0x01=运行中, 0x02=完成, 0x03=超时, 0x04=故障
*    @author       Antimomy
*    @date         2026/06/24
**************************************************************************
*/
static BaseType_t cmd_handler_pos_motor_query(uint8_t id, uint8_t type, uint8_t seq,
                                                const uint8_t *content, uint8_t content_len,
                                                uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t      status_data[2U];
    uint16_t     len;
    motor_pos_state_t pos_state;

    (void)type;
    (void)content;
    (void)content_len;

    /* 字节 0: 结果 */
    status_data[0U] = 0x00U;  /* 成功 */

    /* 字节 1: 定位电机运行状态映射 */
    pos_state = motor_ctrl_get_pos_state();
    switch (pos_state) {
        case MOTOR_POS_IDLE:
            status_data[1U] = 0x00U;  /* 空闲 */
            break;
        case MOTOR_POS_RUNNING_FORWARD:
        case MOTOR_POS_RUNNING_REVERSE:
            status_data[1U] = 0x01U;  /* 运行中 */
            break;
        case MOTOR_POS_DONE:
            status_data[1U] = 0x02U;  /* 完成 */
            break;
        case MOTOR_POS_TIMEOUT:
            status_data[1U] = 0x03U;  /* 超时 */
            break;
        case MOTOR_POS_FAULT:
            status_data[1U] = 0x04U;  /* 故障 */
            break;
        default:
            status_data[1U] = 0x04U;  /* 默认故障 */
            break;
    }

    /* 回复完成帧 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 2U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x15 设置吐纸打印编号序号 (控制) ======== */

/** 0x15 协议异常码: 格式错误 */
#define EXC_PRINT_FORMAT_ERR  0x10U

/*************************************************************************
*    @brief        设置吐纸打印编号序号处理
*    @param        id           指令 ID（固定为 0x15）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[字母段 4B][数字段 6B] 共 10B ASCII
*    @param        content_len  数据区长度（期望 >= 10）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功, pdFAIL 格式错误或保存失败
*    @note         将包裹编号（4字母+6数字）保存到 CB2 Flash，掉电不丢。
*                  字母 A-Z/a-z, 数字 0-9。
*                  格式错误回复异常码 0x10，保存失败回复异常码 0x1A。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/05 完整实现：Flash 存储、格式校验、异常码上报
**************************************************************************
*/
static BaseType_t cmd_handler_set_print_code(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  result_data[1U];
    uint8_t  i;

    (void)type;

    /* 参数校验：至少需要 10 字节 */
    if ((content == NULL) || (content_len < 10U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_PRINT_FORMAT_ERR, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 校验字母段：content[0..3] 必须是 A-Z 或 a-z */
    for (i = 0U; i < PRINT_CODE_ALPHA_LEN; i++) {
        uint8_t c = content[i];
        if (!(((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z')))) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_PRINT_FORMAT_ERR, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 校验数字段：content[4..9] 必须是 0-9 */
    for (i = PRINT_CODE_ALPHA_LEN; i < PRINT_CODE_LEN; i++) {
        if ((content[i] < '0') || (content[i] > '9')) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_PRINT_FORMAT_ERR, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 保存到 Flash */
    if (!print_code_set(content)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_PRINT_FAIL, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 回复完成帧 */
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x16 领针复合出针 - 控制 (异步型) ======== */

/*************************************************************************
*    @brief        领针复合出针控制处理
*    @param        id           指令 ID（固定为 0x16）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[针盒编号 1B][出针数量 2B 大端]
*    @param        content_len  数据区长度（期望 >= 3）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         异步型命令: 启动领针自治流程（ZDT定位→POS锁紧→振动→拨杆→落针检测→释放）。
*                  由旧 0x60 领针流程 + 旧 0x40 补针流程合并。
**************************************************************************
*/
static BaseType_t cmd_handler_needle_dispense_ctrl(uint8_t id, uint8_t type, uint8_t seq,
                                                    const uint8_t *content, uint8_t content_len,
                                                    uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  box_num;
    uint16_t needle_count;
    uint16_t len;

    (void)type;

    /* 参数校验: 至少需要 3 字节 [针盒编号 1B][出针数量 2B 大端] */
    if ((content == NULL) || (content_len < 3U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    box_num = content[0U];
    if (content_len >= 4U) {
        /* DL>=4: [box][reserved][count_H][count_L] */
        needle_count = ((uint16_t)content[2U] << 8) | (uint16_t)content[3U];
    } else {
        /* DL=3:  [box][count_H][count_L] */
        needle_count = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
    }

    /* 校验出针数量 */
    if (needle_count == 0U) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 校验针盒编号: 0-31 (0-based, 0=零位/回零) */
    if (box_num >= MODBUS_ZDT_BOX_COUNT) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 启动领针自治流程: ZDT定位→POS锁紧→振动→拨杆→落针检测→POS释放 */
    if (task_autonomous_start(id, seq, (uint16_t)box_num, needle_count) != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 异步型: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x16 领针复合出针 - 查询 ======== */

static BaseType_t cmd_handler_needle_dispense_query(uint8_t id, uint8_t type, uint8_t seq,
                                                     const uint8_t *content, uint8_t content_len,
                                                     uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  status_data[6U];
    uint16_t len;
    uint8_t  is_busy;
    uint8_t  stage;
    uint8_t  error_stage;

    (void)type;
    (void)content;
    (void)content_len;

    is_busy = task_autonomous_is_idle() ? 0x00U : 0x01U;
    stage   = task_autonomous_get_stage();
    error_stage = task_autonomous_get_error_stage();

    /* [0] 空闲/忙: 0x00=空闲, 0x01=忙 */
    status_data[0U] = is_busy;

    if (is_busy == 0x00U) {
        /* 空闲：其余字段填 0 */
        status_data[1U] = 0x00U;  /* 阶段=IDLE */
        status_data[2U] = 0x00U;  /* 针盒=0 */
        status_data[3U] = 0x00U;  /* 已完成计数高字节=0 */
        status_data[4U] = 0x00U;  /* 已完成计数低字节=0 */
        status_data[5U] = 0x00U;  /* 错误阶段=0 */
    } else {
        uint8_t  target_box = task_autonomous_get_target_box();
        uint16_t done       = task_autonomous_get_needle_done();

        /* [1] 当前阶段 (0=IDLE...10=ERROR) */
        status_data[1U] = stage;

        /* [2] 目标针盒 (0-19) */
        status_data[2U] = target_box;

        /* [3-4] 已完成出针数 uint16 大端 (CHG-023: 目标总数由IPC保存) */
        status_data[3U] = (uint8_t)(done >> 8U);
        status_data[4U] = (uint8_t)(done & 0xFFU);

        /* [5] 错误阶段：正常运行时=0，ERROR 时=触发错误的阶段号 */
        status_data[5U] = error_stage;
    }

    /* 回复完成帧（查询回复使用 type=0x03） */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               status_data, 6U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x17 打印机独立控制 (控制, 队列异步型) ======== */

/*************************************************************************
*    @brief        打印机独立控制处理 -- 队列异步模式
*    @param        id           指令 ID（固定为 0x17）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：
*                               [动作 1B] 后续参数同旧版格式
*                               动作 0x01=打印QR码：
*                                 - 若 content_len > 1：content[1..] 作为 QR 内容
*                                 - 若 content_len == 1：从 Flash 读取 print_code 作为 QR 内容
*                               动作 0x02=打印黑色方块：
*                                 - 格式同旧版 (width/height/segments)
*                               动作 0x03=完整序列：
*                                 - 队列两个作业：PRINT_JOB_QR + PRINT_JOB_BLACKRECT
*                                 - QR 内容使用已保存编号或 IPC 数据
*                               动作 0x04=格式化循环打印：
*                                 - 队列一个 PRINT_JOB_FORMATTED_LOOP 作业
*                                 - 无需额外参数，使用 Flash 中的 print_code
*                                 - 循环：回车→QR→回车→黑块→回车，支持暂停/停止
*                               动作 0x00=停止（进纸+切纸）
*                               - 若格式化循环正在运行，设置 g_print_loop_stop=1
*                               - 否则队列 PRINT_JOB_STOP
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         队列异步型命令：构造 print_job_t 消息发到 g_print_queue，
*                  立即回复 ACK 后返回，不等待打印完成。
*                  打印由独立任务 task_print 串行处理，段间检查 0x18 暂停标志。
*                  队列满时返回 EXC_INTERNAL_BUSY 异常帧。
*                  不再包含 bsp_uart3_send/vTaskDelay，打印机初始化移至打印任务。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
static BaseType_t cmd_handler_printer_independent(uint8_t id, uint8_t type, uint8_t seq,
                                                    const uint8_t *content, uint8_t content_len,
                                                    uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  action;
    uint16_t len;
    uint8_t  i;

    (void)type;

//    LOG_INFO("[PRINTER-INDEP] ENTRY: action=0x%02X, seq=0x%02X, content_len=%u",
//             (unsigned int)((content != NULL && content_len > 0U) ? content[0U] : 0xFFU),
//             seq, content_len);
    bsp_iwdg_feed();

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[PRINTER-INDEP] FAIL: content is NULL or length < 1");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 检查队列是否已创建 */
    if (g_print_queue == NULL) {
//        LOG_INFO("[PRINTER-INDEP] FAIL: print queue not initialized");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_UNKNOWN, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    action = content[0U];
//    LOG_INFO("[PRINTER-INDEP] action=0x%02X", action);

    /* ---- 动作 0x01: 打印 QR 码 ---- */
    if (action == 0x01U) {
        print_job_t job;
        bool        should_increment = false;  /* P1-3: 跟踪是否需自增编号 */

        job.cmd = PRINT_JOB_QR;
        job.qr.scale    = 6U;
        job.qr.segments = 13U;

        if (content_len > 1U) {
            /* 使用 IPC 传入的 QR 内容 */
            uint16_t copy_len = (uint16_t)(content_len - 1U);
            if (copy_len > (uint16_t)sizeof(job.qr.data)) {
                /* P1-2: 截断时写警告日志并返回错误 */
//                LOG_INFO("[PRINTER-INDEP] FAIL: QR content length %u exceeds max %u",
//                         (unsigned int)copy_len, (unsigned int)sizeof(job.qr.data));
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_PARAM, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            for (i = 0U; i < copy_len; i++) {
                job.qr.data[i] = content[1U + i];
            }
            job.qr.len = copy_len;
//            LOG_INFO("[PRINTER-INDEP] QR from IPC: len=%u", (unsigned int)copy_len);
        } else {
            /* 从 Flash 读取当前 print_code 构造 QR 内容: "PN:XXXXXX" */
            uint8_t print_code[PRINT_CODE_LEN];

            /* P1-4: 先检查队列可用性再执行 Flash 操作（关中断丢 RX） */
            if (uxQueueSpacesAvailable(g_print_queue) == 0U) {
//                LOG_INFO("[PRINTER-INDEP] FAIL: queue full, skip print_code setup");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }

            if (print_code_get_current(print_code)) {
                job.qr.data[0U] = 'P';
                job.qr.data[1U] = 'N';
                job.qr.data[2U] = ':';
                for (i = 0U; i < PRINT_CODE_LEN; i++) {
                    job.qr.data[3U + i] = print_code[i];
                }
                job.qr.len = 3U + PRINT_CODE_LEN;
                should_increment = true;        /* 标记需要自增，入队成功后执行 */
//                LOG_INFO("[PRINTER-INDEP] QR from print_code (hex): %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
//                         (unsigned int)print_code[0], (unsigned int)print_code[1],
//                         (unsigned int)print_code[2], (unsigned int)print_code[3],
//                         (unsigned int)print_code[4], (unsigned int)print_code[5],
//                         (unsigned int)print_code[6], (unsigned int)print_code[7],
//                         (unsigned int)print_code[8], (unsigned int)print_code[9]);
//                LOG_INFO("[PRINTER-INDEP] QR from print_code: \"PN:%.*s\"",
//                         (int)PRINT_CODE_LEN, (const char *)print_code);
            } else {
                /* Flash 无有效编号，fallback */
                const uint8_t test_qr[] = "NOCODE";
                for (i = 0U; i < (uint8_t)(sizeof(test_qr) - 1U); i++) {
                    job.qr.data[i] = test_qr[i];
                }
                job.qr.len = (uint16_t)(sizeof(test_qr) - 1U);
//                LOG_INFO("[PRINTER-INDEP] print_code invalid, using fallback \"NOCODE\"");
            }
        }

        /* 发送到队列 */
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: queue full, cannot send QR job");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* P1-3: 入队成功后才自增编号 */
        if (should_increment) {
            (void)print_code_increment();
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[PRINTER-INDEP] EXIT: QR job queued, ACK sent");
        return pdPASS;
    }

    /* ---- 动作 0x02: 打印黑色方块 ---- */
    if (action == 0x02U) {
        print_job_t job;

        /* 参数校验：至少需要 action(1) + width(2) + height(2) + segments(1) = 6 字节 */
        if (content_len < 6U) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: content_len=%u < 6 for BLACK_RECT", content_len);
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        job.cmd = PRINT_JOB_BLACKRECT;
        job.rect.width    = (uint16_t)((uint16_t)content[1U] << 8U) | (uint16_t)content[2U];
        job.rect.height   = (uint16_t)((uint16_t)content[3U] << 8U) | (uint16_t)content[4U];
        job.rect.segments = (uint16_t)content[5U];

        /* 参数校验：宽度必须是 8 的倍数 */
        if ((job.rect.width == 0U) || ((job.rect.width % 8U) != 0U)) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: width=%u invalid (must be >0 and multiple of 8)",
//                     (unsigned int)job.rect.width);
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 参数校验：高度 > 0 */
        if (job.rect.height == 0U) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: height=0");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 参数校验：分段数 >= 1 */
        if (job.rect.segments == 0U) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: segments=0");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 发送到队列 */
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: queue full, cannot send BLACK_RECT job");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[PRINTER-INDEP] EXIT: BLACK_RECT job queued, ACK sent");
        return pdPASS;
    }

    /* ---- 动作 0x03: 完整序列（QR + 黑色方块） ---- */
    if (action == 0x03U) {
        print_job_t job_qr;
        print_job_t job_rect;
        BaseType_t  qr_queued    = pdFALSE;
        BaseType_t  rect_queued  = pdFALSE;     /* P0-1: 跟踪 blackrect 入队状态 */
        uint8_t     qr_has_data  = 0U;
        bool        increment_code = false;      /* P1-5: 入队成功后才自增 */

        /*
         * 构造 PRINT_JOB_QR 消息
         * 先准备 QR 数据，再依次入队
         */
        job_qr.cmd = PRINT_JOB_QR;
        job_qr.qr.scale    = 6U;
        job_qr.qr.segments = 13U;

        if (content_len > 1U) {
            /* 使用 IPC 传入的 QR 内容 */
            uint16_t copy_len = (uint16_t)(content_len - 1U);
            if (copy_len > (uint16_t)sizeof(job_qr.qr.data)) {
                /* P1-2: 截断时写警告日志并返回错误 */
//                LOG_INFO("[PRINTER-INDEP] FAIL: FULLSEQ QR content length %u exceeds max %u",
//                         (unsigned int)copy_len, (unsigned int)sizeof(job_qr.qr.data));
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_PARAM, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            for (i = 0U; i < copy_len; i++) {
                job_qr.qr.data[i] = content[1U + i];
            }
            job_qr.qr.len = copy_len;
            qr_has_data = 1U;
//            LOG_INFO("[PRINTER-INDEP] FULLSEQ QR from IPC: len=%u", (unsigned int)copy_len);
        } else {
            /* 从 Flash 读取当前 print_code */
            uint8_t print_code[PRINT_CODE_LEN];

            /* P1-4: 先检查队列可用性再执行 Flash 操作（关中断丢 RX） */
            if (uxQueueSpacesAvailable(g_print_queue) == 0U) {
//                LOG_INFO("[PRINTER-INDEP] FAIL: FULLSEQ queue full, skip print_code setup");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }

            if (print_code_get_current(print_code)) {
                job_qr.qr.data[0U] = 'P';
                job_qr.qr.data[1U] = 'N';
                job_qr.qr.data[2U] = ':';
                for (i = 0U; i < PRINT_CODE_LEN; i++) {
                    job_qr.qr.data[3U + i] = print_code[i];
                }
                job_qr.qr.len = 3U + PRINT_CODE_LEN;
                qr_has_data = 1U;
                increment_code = true;          /* 标记需要自增，但先不入队 */
//                LOG_INFO("[PRINTER-INDEP] FULLSEQ QR from print_code: \"PN:%.*s\"",
//                         (int)PRINT_CODE_LEN, (const char *)print_code);
            } else {
                /* Flash 无有效编号，fallback */
                const uint8_t test_qr[] = "NOCODE";
                for (i = 0U; i < (uint8_t)(sizeof(test_qr) - 1U); i++) {
                    job_qr.qr.data[i] = test_qr[i];
                }
                job_qr.qr.len = (uint16_t)(sizeof(test_qr) - 1U);
                qr_has_data = 1U;
//                LOG_INFO("[PRINTER-INDEP] FULLSEQ print_code invalid, using fallback \"NOCODE\"");
            }
        }

        /* 先入队 QR 作业 */
        if (qr_has_data != 0U) {
            if (xQueueSend(g_print_queue, &job_qr, 0U) == pdPASS) {
                qr_queued = pdTRUE;
                /* P1-5: 入队成功后才自增编号 */
                if (increment_code) {
                    (void)print_code_increment();
                }
//                LOG_INFO("[PRINTER-INDEP] FULLSEQ QR job queued");
            } else {
//                LOG_INFO("[PRINTER-INDEP] FULLSEQ QR queue full, skip QR");
            }
        }

        /* 再入队黑色方块作业（固定参数 — P2-6: IPC 传入的 content 参数被忽略） */
        job_rect.cmd = PRINT_JOB_BLACKRECT;
        job_rect.rect.width    = 384U;
        job_rect.rect.height   = 200U;
        job_rect.rect.segments = 4U;

        if (xQueueSend(g_print_queue, &job_rect, 0U) == pdPASS) {
            rect_queued = pdTRUE;               /* P0-1: 跟踪入队状态 */
//            LOG_INFO("[PRINTER-INDEP] FULLSEQ blackrect job queued");
        } else {
//            LOG_INFO("[PRINTER-INDEP] FULLSEQ blackrect queue full");
        }

        /* P0-1: 使用 rect_queued 替代 job_rect.cmd 恒等条件 */
        if ((qr_queued == pdFALSE) && (rect_queued == pdFALSE)) {
            /* QR 和 blackrect 均未入队，全面失败 */
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
//            LOG_INFO("[PRINTER-INDEP] FAIL: FULLSEQ queue full, no jobs queued");
            return pdFAIL;
        }

        /* 立即回复 ACK（至少一个作业已入队） */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[PRINTER-INDEP] EXIT: FULLSEQ jobs queued, ACK sent");
        return pdPASS;
    }

    /* ---- 动作 0x04: 格式化循环打印（回车+QR+回车+黑块+回车，循环） ---- */
    if (action == 0x04U) {
        print_job_t job;

        /* 参数校验：不需要额外参数，使用 Flash 中的 print_code */
//        LOG_INFO("[PRINTER-INDEP] FORMATTED_LOOP: action=0x04");

        /* P1-4: 先检查队列可用性再执行 Flash 操作 */
        if (uxQueueSpacesAvailable(g_print_queue) == 0U) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: FORMATTED_LOOP queue full");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        job.cmd = PRINT_JOB_FORMATTED_LOOP;

        /* 发送到队列 */
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
//            LOG_INFO("[PRINTER-INDEP] FAIL: FORMATTED_LOOP queue full, cannot send");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[PRINTER-INDEP] EXIT: FORMATTED_LOOP job queued, ACK sent");

        return pdPASS;
    }

    /* ---- 动作 0x00: 停止（进纸+切纸） ---- */
    if (action == 0x00U) {
        /* 如果格式化循环打印正在运行，设置停止标志，循环退出时自行切纸 */
        if (g_print_loop_active != 0U) {
//            LOG_INFO("[PRINTER-INDEP] STOP: loop active, setting g_print_loop_stop=1");
            g_print_loop_stop = 1U;
            /* 不回复 ACK，循环退出时自行切纸 */
            *resp_len = 0U;
            return pdPASS;
        }

        /* 否则保持原有行为：队列 PRINT_JOB_STOP */
        {
            print_job_t job;

            job.cmd = PRINT_JOB_STOP;

            if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
//                LOG_INFO("[PRINTER-INDEP] FAIL: queue full, cannot send STOP job");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }

            /* 立即回复 ACK */
            len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
            if (len == 0U) { *resp_len = 0U; return pdFAIL; }
            *resp_len = len;
//            LOG_INFO("[PRINTER-INDEP] EXIT: STOP job queued, ACK sent");
            return pdPASS;
        }
    }

    /* 无效动作 */
//    LOG_INFO("[PRINTER-INDEP] FAIL: invalid action=0x%02X", action);
    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                EXC_INTERNAL_PARAM, NULL, 0U);
    if (len > 0U) { *resp_len = len; }
    return pdFAIL;
}

/* ======== 0x18 暂停打印 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        暂停打印处理
*    @param        id           指令 ID（固定为 0x18）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：可选，当前忽略
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         即时型命令: 调用 qr_print_set_pause(1) 设置暂停标志，
*                  打印机在段间检查标志并暂停等待。同步 ACK 回复。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
static BaseType_t cmd_handler_print_pause(uint8_t id, uint8_t type, uint8_t seq,
                                           const uint8_t *content, uint8_t content_len,
                                           uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

//    LOG_INFO("[PRINT-PAUSE] ENTRY: id=0x%02X, seq=0x%02X", id, seq);

    qr_print_set_pause(1U);

    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[PRINT-PAUSE] EXIT: ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x19 继续打印 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        继续打印处理
*    @param        id           指令 ID（固定为 0x19）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：可选，当前忽略
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         即时型命令: 调用 qr_print_set_pause(0) 清除暂停标志，
*                  打印机在段间检查标志后恢复打印。同步 ACK 回复。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
static BaseType_t cmd_handler_print_resume(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

//    LOG_INFO("[PRINT-RESUME] ENTRY: id=0x%02X, seq=0x%02X", id, seq);

    qr_print_set_pause(0U);

    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[PRINT-RESUME] EXIT: ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x40 传感器状态查询 (查询) ======== */

/*************************************************************************
*    @brief        传感器状态查询处理
*    @param        id           指令 ID（固定为 0x40）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：无（查询所有传感器）
*    @param        content_len  数据区长度（期望为 0）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功, pdFAIL 参数无效
*    @note         查询全部 8 路传感器状态：
*                  bit0=TT_DET(PD0), bit1=BOX_DET(PD1), bit2=BOX_ZERO(PD2), bit3=Needle_DET(PD3)
*                  bit4=POS_LIM1(PE4), bit5=POS_LIM2(PE5), bit6=JOY_LIM1(PC2), bit7=JOY_LIM2(PC3)
*                  1=触发/导通, 0=未触发
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/11 CHG-025: 补全传感器状态查询实现，接入 sensor_input + limit_switch
**************************************************************************
*/
static BaseType_t cmd_handler_sensor_query(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  sensor_status;

    (void)type;
    (void)content;
    (void)content_len;

    /* 读取 4 路功能传感器状态（PD0/PD1/PD2/PD3） */
    sensor_status = 0U;
    if (sensor_input_is_triggered(SENSOR_INPUT_TT_DET) != 0U) {
        sensor_status |= (1U << 0U);  /* bit0: TT_DET */
    }
    if (sensor_input_is_triggered(SENSOR_INPUT_BOX_DET) != 0U) {
        sensor_status |= (1U << 1U);  /* bit1: BOX_DET */
    }
    if (sensor_input_is_triggered(SENSOR_INPUT_BOX_ZERO) != 0U) {
        sensor_status |= (1U << 2U);  /* bit2: BOX_ZERO */
    }
    /* bit3: Needle_DET 落针检测（锁存优先，避免瞬时信号丢失） */
    if (task_autonomous_is_needle_detected() != 0U) {
        sensor_status |= (1U << 3U);
    }

    /* 读取 4 路电机限位开关状态（PE4/PE5/PC2/PC3） */
    if (limit_switch_is_triggered(LIMIT_SWITCH_POS_LIMIT1) != 0U) {
        sensor_status |= (1U << 4U);  /* bit4: POS_LIMIT1 */
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_POS_LIMIT2) != 0U) {
        sensor_status |= (1U << 5U);  /* bit5: POS_LIMIT2 */
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_JOY_LIMIT1) != 0U) {
        sensor_status |= (1U << 6U);  /* bit6: JOY_LIMIT1 */
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_JOY_LIMIT2) != 0U) {
        sensor_status |= (1U << 7U);  /* bit7: JOY_LIMIT2 */
    }

    /* 回复完成帧，数据区 1 字节传感器状态位掩码 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               &sensor_status, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x50 定位电机测试 (控制, 异步型) ======== */

/*************************************************************************
*    @brief        定位电机往复测试处理
*    @param        id           指令 ID（固定为 0x50）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[往复次数 1B]，默认 0x03
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效或电机忙
*    @note         异步型命令: 启动 POS 电机往复测试（正转→反转循环）。
*                  往复次数：1 次往复 = 正转至限位 → 反转至限位。
*                  启动成功后回复 ACK，完成/异常由 task_motor_ctrl 异步发送。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_pos_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    times;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

//    LOG_INFO("[POS-TEST] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 1 字节 [往复次数] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[POS-TEST] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    times = content[0U];
    if (times == 0U) {
//        LOG_INFO("[POS-TEST] FAIL: times=0");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[POS-TEST] calling motor_ctrl_start_pos (times=%u)...", times);

    /* 启动 POS 定位电机往返序列 */
    ret = motor_ctrl_start_pos(id, (uint16_t)times);
    if (ret != pdPASS) {
//        LOG_INFO("[POS-TEST] FAIL: motor_ctrl_start_pos returned pdFAIL");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[POS-TEST] motor_ctrl_start_pos SUCCESS");

    /* 异步型: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[POS-TEST] EXIT: ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x51 拨杆电机测试 (控制, 异步型) ======== */

/*************************************************************************
*    @brief        拨杆电机往复测试处理
*    @param        id           指令 ID（固定为 0x51）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[往复次数 1B]，默认 0x03
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效或电机忙
*    @note         异步型命令: 启动 JOY 拨杆电机往复测试。
*                  往复次数：1 次往复 = 正转至限位1 → 反转至限位2。
*                  启动成功后回复 ACK，完成/异常由 task_motor_ctrl 异步发送。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_joy_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    times;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

//    LOG_INFO("[JOY-TEST] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 1 字节 [往复次数] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[JOY-TEST] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    times = content[0U];
    if (times == 0U) {
//        LOG_INFO("[JOY-TEST] FAIL: times=0");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[JOY-TEST] calling motor_ctrl_start_joy (times=%u)...", times);

    /* 启动 JOY 拨杆电机往返序列 */
    ret = motor_ctrl_start_joy(id, seq, (uint16_t)times);
    if (ret != pdPASS) {
//        LOG_INFO("[JOY-TEST] FAIL: motor_ctrl_start_joy returned pdFAIL");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[JOY-TEST] motor_ctrl_start_joy SUCCESS");

    /* 异步型: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[JOY-TEST] EXIT: ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x52 震动电机测试 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        震动电机持续测试处理
*    @param        id           指令 ID（固定为 0x52）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区启动：[动作 1B (0x01)][持续秒数 1B]
*                              数据区停止：[动作 1B (0x00)]
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功, pdFAIL 参数无效或电机忙
*    @note         即时型命令: 立即回复完成帧。
*                  启动时：动作=0x01 + 持续秒数（秒数转换为毫秒）。
*                  停止时：动作=0x00，立即停止震动电机。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_vib_test(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    action;
    uint16_t   duration_ms;
    uint16_t   len;
    BaseType_t ret;
    uint8_t    result_data[1U];

    (void)type;

//    LOG_INFO("[VIB-TEST] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[VIB-TEST] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    action = content[0U];
//    LOG_INFO("[VIB-TEST] action=0x%02X", action);

    if (action == 0x00U) {
        /* 停止震动电机 */
//        LOG_INFO("[VIB-TEST] action=STOP, calling motor_ctrl_stop_vib");
        ret = motor_ctrl_stop_vib();
        if (ret != pdPASS) {
//            LOG_INFO("[VIB-TEST] FAIL: motor_ctrl_stop_vib returned pdFAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
//        LOG_INFO("[VIB-TEST] motor_ctrl_stop_vib SUCCESS");
    } else if (action == 0x01U) {
        /* 启动震动电机 */
        if (content_len < 2U) {
//            LOG_INFO("[VIB-TEST] FAIL: content_len < 2 for START action");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 持续秒数，单位：秒，转换为毫秒 */
        duration_ms = (uint16_t)content[1U] * 1000U;
//        LOG_INFO("[VIB-TEST] action=START, duration=%u sec (%u ms)",
//                 content[1U], duration_ms);

        ret = motor_ctrl_start_vib(id, duration_ms);
        if (ret != pdPASS) {
//            LOG_INFO("[VIB-TEST] FAIL: motor_ctrl_start_vib returned pdFAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
//        LOG_INFO("[VIB-TEST] motor_ctrl_start_vib SUCCESS");
    } else {
//        LOG_INFO("[VIB-TEST] FAIL: invalid action=0x%02X", action);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 即时型: 回复完成帧 */
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[VIB-TEST] EXIT: COMPLETE sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x53 废针电机老化 (控制, 异步型) ======== */

/*************************************************************************
*    @brief        废针电机老化测试处理
*    @param        id           指令 ID（固定为 0x53）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区启动：[动作 1B (0x01)][时长秒数 2B 大端]
*                              数据区停止：[动作 1B (0x00)]
*    @param        content_len  数据区长度（期望 >= 1）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效或电机忙
*    @note         异步型命令: 启动废针包裹电机长时间运行（老化测试）。
*                  启动时：动作=0x01 + 时长秒数（2字节大端）。
*                  停止时：动作=0x00，立即停止废针包裹电机。
*                  启动成功后回复 ACK，完成/异常由 task_motor_ctrl 异步发送。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_waste_aging(uint8_t id, uint8_t type, uint8_t seq,
                                           const uint8_t *content, uint8_t content_len,
                                           uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    action;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

//    LOG_INFO("[WASTE-AGING] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[WASTE-AGING] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    action = content[0U];
//    LOG_INFO("[WASTE-AGING] action=0x%02X", action);

    /* 停止废针包裹电机 */
    if (action == 0x00U) {
//        LOG_INFO("[WASTE-AGING] action=STOP, calling modbus_zdt_waste_wrap_stop");

        /* 懒初始化检查 */
        if (g_zdt_wrap_initialized == 0U) {
//            LOG_INFO("[WASTE-AGING] ZDT CH1 not initialized, calling modbus_zdt_init...");
            ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                                  MODBUS_ZDT_DEFAULT_ADDR);
            if (ret != pdPASS) {
//                LOG_INFO("[WASTE-AGING] FAIL: modbus_zdt_init returned pdFAIL");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_UNKNOWN, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            g_zdt_wrap_initialized = 1U;
//            LOG_INFO("[WASTE-AGING] ZDT CH1 initialized successfully");
        }

        ret = modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
        if (ret != pdPASS) {
//            LOG_INFO("[WASTE-AGING] WARN: modbus_zdt_waste_wrap_stop returned pdFAIL (non-blocking)");
        }

        /* 回复完成帧 */
        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq, NULL, 0U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[WASTE-AGING] EXIT: STOP complete, resp_len=%u", len);
        return pdPASS;
    }

    /* 启动废针包裹电机 */
    if (action == 0x01U) {
        uint16_t duration_sec;

        if (content_len < 3U) {
//            LOG_INFO("[WASTE-AGING] FAIL: content_len < 3 for START action");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 时长秒数 (大端序) */
        duration_sec = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
//        LOG_INFO("[WASTE-AGING] action=START, duration=%u sec", duration_sec);

        /* 懒初始化 ZDT CH1 */
        if (g_zdt_wrap_initialized == 0U) {
//            LOG_INFO("[WASTE-AGING] ZDT CH1 not initialized, calling modbus_zdt_init...");
            ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                                  MODBUS_ZDT_DEFAULT_ADDR);
            if (ret != pdPASS) {
//                LOG_INFO("[WASTE-AGING] FAIL: modbus_zdt_init returned pdFAIL");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_UNKNOWN, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            g_zdt_wrap_initialized = 1U;
//            LOG_INFO("[WASTE-AGING] ZDT CH1 initialized successfully");
        }

        /* 启动废针包裹电机（速度模式） */
//        LOG_INFO("[WASTE-AGING] calling modbus_zdt_waste_wrap_start...");
        ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
        if (ret != pdPASS) {
//            LOG_INFO("[WASTE-AGING] FAIL: modbus_zdt_waste_wrap_start returned pdFAIL");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

//        LOG_INFO("[WASTE-AGING] modbus_zdt_waste_wrap_start SUCCESS, registering async notify");

        /* 注册异步通知追踪 */
        motor_ctrl_set_zdt1_pending(id, seq);

        /* 异步型: 回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[WASTE-AGING] EXIT: START ACK sent, resp_len=%u", len);
        return pdPASS;
    }

    /* 无效动作 */
//    LOG_INFO("[WASTE-AGING] FAIL: invalid action=0x%02X", action);
    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                EXC_INTERNAL_PARAM, NULL, 0U);
    if (len > 0U) { *resp_len = len; }
    return pdFAIL;
}

/* ======== 0x54 设备老化控制 - 控制 (异步型) ======== */

/*************************************************************************
*    @brief        设备老化控制处理
*    @param        id           指令 ID（固定为 0x54）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区启动：[动作 1B (0x01)][时长秒数 2B 大端][设备掩码 1B]
*                              数据区停止：[动作 1B (0x00)]
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         异步型命令: 启动设备老化测试（广播指令，CB1 和 CB2 各自回复）。
*                  设备掩码：bit0=转盘电机，bit1=拨杆电机，bit2-7 预留。
*                  CB2 负责：转盘电机 (ZDT CH0)、拨杆电机 (JOY)。
*                  启动成功后回复 ACK，完成后回复完成帧。
*                  注意：本命令属于广播指令（目标 0x06），CB1 和 CB2 同时响应。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_device_aging_ctrl(uint8_t id, uint8_t type, uint8_t seq,
                                                 const uint8_t *content, uint8_t content_len,
                                                 uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t    action;
    uint16_t   len;
    BaseType_t ret;

    (void)type;

//    LOG_INFO("[DEVICE-AGING] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
//        LOG_INFO("[DEVICE-AGING] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    action = content[0U];
//    LOG_INFO("[DEVICE-AGING] action=0x%02X", action);

    /* 停止老化 */
    if (action == 0x00U) {
//        LOG_INFO("[DEVICE-AGING] action=STOP, stopping all aging motors");

        /* 停止转盘电机（如已初始化） */
        if (g_zdt_rotary_initialized != 0U) {
            (void)modbus_zdt_emergency_stop(&g_cmd_zdt_rotary);
//            LOG_INFO("[DEVICE-AGING] ZDT CH0 stopped");
        }

        /* 停止拨杆电机 */
        (void)motor_ctrl_brake_joy();
//        LOG_INFO("[DEVICE-AGING] JOY motor stopped");

        /* 回复完成帧 */
        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq, NULL, 0U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[DEVICE-AGING] EXIT: STOP complete, resp_len=%u", len);
        return pdPASS;
    }

    /* 启动老化 */
    if (action == 0x01U) {
        uint16_t duration_sec;
        uint8_t  device_mask;

        if (content_len < 4U) {
//            LOG_INFO("[DEVICE-AGING] FAIL: content_len < 4 for START action");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 解析参数 */
        duration_sec = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
        device_mask  = content[3U];
//        LOG_INFO("[DEVICE-AGING] action=START, duration=%u sec, device_mask=0x%02X",
//                 duration_sec, device_mask);

        /* CB2 负责：bit0=转盘电机，bit1=拨杆电机 */
        if ((device_mask & 0x01U) != 0U) {
//            LOG_INFO("[DEVICE-AGING] mask bit0 SET -> starting rotary motor aging");

            /* 启动转盘电机老化（懒初始化） */
            if (g_zdt_rotary_initialized == 0U) {
//                LOG_INFO("[DEVICE-AGING] ZDT CH0 not initialized, calling modbus_zdt_init...");
                ret = modbus_zdt_init(&g_cmd_zdt_rotary, MODBUS_ZDT_CH0,
                                      MODBUS_ZDT_DEFAULT_ADDR);
                if (ret != pdPASS) {
//                    LOG_INFO("[DEVICE-AGING] FAIL: modbus_zdt_init CH0 returned pdFAIL");
                    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                                EXC_INTERNAL_UNKNOWN, NULL, 0U);
                    if (len > 0U) { *resp_len = len; }
                    return pdFAIL;
                }
                g_zdt_rotary_initialized = 1U;
//                LOG_INFO("[DEVICE-AGING] ZDT CH0 initialized successfully (speed=%u RPM, accel=%u)",
//                         g_cmd_zdt_rotary.speed_hz, (unsigned int)g_cmd_zdt_rotary.accel);
            } else {
//                LOG_INFO("[DEVICE-AGING] ZDT CH0 already initialized (speed=%u RPM, accel=%u)",
//                         g_cmd_zdt_rotary.speed_hz, (unsigned int)g_cmd_zdt_rotary.accel);
            }

            /* 检查电机当前状态 */
            {
                modbus_zdt_state_t st = g_cmd_zdt_rotary.state;
//                LOG_INFO("[DEVICE-AGING] ZDT CH0 state=%s (%u)",
//                         (st == MODBUS_ZDT_IDLE) ? "IDLE" :
//                         (st == MODBUS_ZDT_BUSY) ? "BUSY" :
//                         (st == MODBUS_ZDT_DONE) ? "DONE" :
//                         (st == MODBUS_ZDT_FAULT) ? "FAULT" : "UNKNOWN",
//                         (unsigned int)st);
                if (st == MODBUS_ZDT_BUSY) {
//                    LOG_INFO("[DEVICE-AGING] ZDT CH0 is BUSY, cannot start aging");
                    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                                EXC_INTERNAL_BUSY, NULL, 0U);
                    if (len > 0U) { *resp_len = len; }
                    return pdFAIL;
                }
            }

            /* 启动转盘电机老化（Emm 速度模式持续旋转 duration_sec 秒） */
//            LOG_INFO("[DEVICE-AGING] calling modbus_zdt_rotary_aging_start(duration=%u sec=%lu ms)...",
//                     duration_sec, (unsigned long)duration_sec * 1000UL);
            ret = modbus_zdt_rotary_aging_start(&g_cmd_zdt_rotary,
                                                 (uint32_t)duration_sec * 1000UL);
            if (ret != pdPASS) {
//                LOG_INFO("[DEVICE-AGING] FAIL: modbus_zdt_rotary_aging_start returned pdFAIL");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_UNKNOWN, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
//            LOG_INFO("[DEVICE-AGING] ZDT CH0 aging started SUCCESS");

            /* 注册异步通知追踪（老化完成后自动发送完成帧） */
            motor_ctrl_set_zdt0_pending(id, seq);
//            LOG_INFO("[DEVICE-AGING] async notify registered for ZDT CH0");
        } else {
//            LOG_INFO("[DEVICE-AGING] mask bit0 NOT set -> skipping rotary motor");
        }

        if ((device_mask & 0x02U) != 0U) {
            /* TODO: 启动拨杆电机老化逻辑（往复循环） */
//            LOG_INFO("[DEVICE-AGING] mask bit1 SET -> skipping JOY (TODO)");
        } else {
//            LOG_INFO("[DEVICE-AGING] mask bit1 NOT set -> skipping JOY");
        }

        /* 异步型: 回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[DEVICE-AGING] EXIT: START ACK sent, resp_len=%u", len);
        return pdPASS;
    }

    /* 无效动作 */
//    LOG_INFO("[DEVICE-AGING] FAIL: invalid action=0x%02X", action);
    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                EXC_INTERNAL_PARAM, NULL, 0U);
    if (len > 0U) { *resp_len = len; }
    return pdFAIL;
}

/* ======== 0x54 设备老化控制 - 查询 ======== */

/*************************************************************************
*    @brief        设备老化状态查询处理
*    @param        id           指令 ID（固定为 0x54）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（无数据区）
*    @param        content_len  数据区长度（期望为 0）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功
*    @note         查询当前设备老化测试状态。
*                  状态值：0x00=正常/空闲，0x01=老化运行中。
*                  目前简化实现，返回固定空闲状态。
*    @author       Antimomy
*    @date         2026/06/11
**************************************************************************
*/
static BaseType_t cmd_handler_device_aging_query(uint8_t id, uint8_t type, uint8_t seq,
                                                  const uint8_t *content, uint8_t content_len,
                                                  uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t  status_data;
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

//    LOG_INFO("[DEVICE-AGING-QUERY] Handler ENTRY: id=0x%02X, seq=0x%02X",
//             id, seq);

    /* TODO: 读取实际老化测试状态（需要状态机支持） */
    status_data = 0x00U;  /* 0x00 = 正常/空闲 */

//    LOG_INFO("[DEVICE-AGING-QUERY] returning status=0x%02X", status_data);

    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               &status_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[DEVICE-AGING-QUERY] EXIT: COMPLETE sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0xF0 紧急停止 (紧急停止) ======== */

/*************************************************************************
*    @brief        紧急停止处理
*    @param        id           指令 ID（固定为 0xF0）
*    @param        type         类型 TP（FRAME_TYPE_EMERGENCY=0x07）
*    @param        seq          序列号 SS
*    @param        content      数据区（无数据区）
*    @param        content_len  数据区长度（期望为 0）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         立即停止所有电机：POS 制动、JOY 制动、VIB 停止 + ZDT 急停。
*                 回复完成帧。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/11 CHG-025: 补全 ZDT CH0/CH1 紧急停止实现
**************************************************************************
*/
static BaseType_t cmd_handler_emergency_stop(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  result_data[1U];

    (void)type;
    (void)content;
    (void)content_len;

    /* 立即停止所有板载直流电机 */
    (void)motor_ctrl_brake_pos();
    (void)motor_ctrl_brake_joy();
    (void)motor_ctrl_stop_vib();

    /* ZDT 步进电机紧急停止 */
    if (g_zdt_rotary_initialized != 0U) {
        (void)modbus_zdt_emergency_stop(&g_cmd_zdt_rotary);
    }
    if (g_zdt_wrap_initialized != 0U) {
        (void)modbus_zdt_emergency_stop(&g_cmd_zdt_wrap);
    }

    /* 回复完成帧 */
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== OTA 命令处理 ======== */

/*************************************************************************
*    @brief        进入 OTA 命令处理（0x60）
*    @param        id           指令 ID（固定为 0x60）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[fw_size 4B大端][crc32 4B大端] = 8B
*    @param        content_len  数据区长度（期望 >= 8）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         回复 OTA_ACK 帧(type=0x0A)，data=[result 1B]
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static BaseType_t cmd_handler_ota_enter(uint8_t id, uint8_t type, uint8_t seq,
                                         const uint8_t *content, uint8_t content_len,
                                         uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;

    (void)type;

//    LOG_INFO("[OTA-ENTER] ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 重置 pkt_seq 会话状态，首次 0x61 期望 seq=0 */
    s_ota_expected_seq = 0U;
    s_ota_session_valid = true;

    if ((content == NULL) || (content_len < 8U)) {
//        LOG_INFO("[OTA-ENTER] FAIL: invalid param");
        uint8_t result = (uint8_t)OTA_STATUS_ERR_PARAM;
        len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                          FRAME_TYPE_OTA_ACK, &result, 1U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* 解析大端 4B 固件大小 + 4B CRC32 */
    uint32_t ota_fw_size = ((uint32_t)content[0] << 24U) |
                           ((uint32_t)content[1] << 16U) |
                           ((uint32_t)content[2] <<  8U) |
                           (uint32_t)content[3];
    uint32_t ota_crc32_val = ((uint32_t)content[4] << 24U) |
                             ((uint32_t)content[5] << 16U) |
                             ((uint32_t)content[6] <<  8U) |
                             (uint32_t)content[7];

//    LOG_INFO("[OTA-ENTER] fw_size=%lu, fw_crc=0x%08X",
//             (unsigned long)ota_fw_size, (unsigned int)ota_crc32_val);

    bool send_ok = ota_send_enter(ota_fw_size, ota_crc32_val);

    uint8_t result = send_ok ? (uint8_t)OTA_STATUS_OK
                             : (uint8_t)OTA_STATUS_ERR_PARAM;
    len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                      FRAME_TYPE_OTA_ACK, &result, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[OTA-ENTER] EXIT: result=0x%02X, resp_len=%u", result, len);
    return pdPASS;
}

/*************************************************************************
*    @brief        OTA 数据块命令处理（0x61）
*    @param        id           指令 ID（固定为 0x61）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[seq 2B大端][payload 1-1013B]
*    @param        content_len  数据区长度（期望 >= 3）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         回复 OTA_ACK 帧(type=0x0A)，data=[seq 2B大端][result 1B]
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static BaseType_t cmd_handler_ota_data(uint8_t id, uint8_t type, uint8_t seq,
                                        const uint8_t *content, uint8_t content_len,
                                        uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;

    (void)type;

//    LOG_INFO("[OTA-DATA] ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    if ((content == NULL) || (content_len < 3U)) {
//        LOG_INFO("[OTA-DATA] FAIL: invalid param");
        uint8_t resp_data[3] = {0, 0, 0x01U};
        len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                          FRAME_TYPE_OTA_ACK, resp_data, 3U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* 解析大端 2B 包序号 */
    uint16_t ota_seq = ((uint16_t)content[0] << 8U) |
                        (uint16_t)content[1];
    uint16_t ota_payload_len = content_len - 2U;
    uint8_t  result_code;

//    LOG_INFO("[OTA-DATA] ota_seq=%u, payload_len=%u", ota_seq, ota_payload_len);

    /* pkt_seq 前置校验 */
    if (!s_ota_session_valid) {
        result_code = 0x05U;  /* 会话无效 */
//        LOG_INFO("[OTA-DATA] session invalid");
    } else if (ota_seq == s_ota_expected_seq) {
        /* 正常顺序：写入数据并推进期望序号 */
        s_ota_expected_seq = ota_seq + 1U;
        bool send_ok = ota_send_data(ota_seq, &content[2], ota_payload_len);
        result_code = send_ok ? 0x00U : 0x01U;
//        LOG_INFO("[OTA-DATA] send_data seq=%u, result=%u", ota_seq, result_code);
    } else if (ota_seq == s_ota_expected_seq - 1U) {
        /* 幂等重传：IPC 重发了上一包（上一包 ACK 丢失），直接回复 OK */
        result_code = 0x00U;
//        LOG_INFO("[OTA-DATA] retry seq=%u (already processed), ACK OK", ota_seq);
    } else {
        result_code = 0x05U;  /* 序列号跳变/回退 */
        s_ota_session_valid = false;
//        LOG_INFO("[OTA-DATA] seq mismatch: expected=%u, got=%u",
//                 s_ota_expected_seq, ota_seq);
    }

    /* 回复数据: [包序号 2B 大端][结果 1B] */
    uint8_t resp_data[3];
    resp_data[0] = (uint8_t)(ota_seq >> 8U);
    resp_data[1] = (uint8_t)(ota_seq & 0xFFU);
    resp_data[2] = result_code;
    len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                      FRAME_TYPE_OTA_ACK, resp_data, 3U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[OTA-DATA] EXIT: result=0x%02X, resp_len=%u", result_code, len);
    return pdPASS;
}

/*************************************************************************
*    @brief        OTA 校验应用命令处理（0x62）
*    @param        id           指令 ID（固定为 0x62）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[crc32 4B大端] = 4B
*    @param        content_len  数据区长度（期望 >= 4）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令接受, pdFAIL 参数无效
*    @note         回复 OTA_ACK 帧(type=0x0A)，data=[version 2B大端]
*                 会话状态复位
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static BaseType_t cmd_handler_ota_verify(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;

    (void)type;

//    LOG_INFO("[OTA-VERIFY] ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    if ((content == NULL) || (content_len < 4U)) {
//        LOG_INFO("[OTA-VERIFY] FAIL: invalid param");
        uint8_t resp_data[2] = {0, 0};
        len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                          FRAME_TYPE_OTA_ACK, resp_data, 2U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    bool session_was_valid = s_ota_session_valid;

    /* 解析大端 4B CRC32 */
    uint32_t ota_crc32_val = ((uint32_t)content[0] << 24U) |
                             ((uint32_t)content[1] << 16U) |
                             ((uint32_t)content[2] <<  8U) |
                             (uint32_t)content[3];

//    LOG_INFO("[OTA-VERIFY] ota_crc32=0x%08X, session_valid=%u",
//             (unsigned int)ota_crc32_val, session_was_valid);

    if (session_was_valid) {
        (void)ota_send_verify(ota_crc32_val);
    }

    /* 会话状态复位 */
    s_ota_session_valid = false;
    s_ota_expected_seq = 0U;

    /* 回复数据: [version 2B 大端] */
    uint8_t resp_data[2];
    if (session_was_valid) {
        /* 当前硬编码版本 0x0001 */
        resp_data[0] = 0U;
        resp_data[1] = 1U;
    } else {
        /* 会话无效，版本号填 0 */
        resp_data[0] = 0U;
        resp_data[1] = 0U;
    }
    len = frame_build(resp_buf, FRAME_BUF_SIZE, DEV_ADDR_IPC, id, seq,
                      FRAME_TYPE_OTA_ACK, resp_data, 2U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[OTA-VERIFY] EXIT: version=%u.%u, resp_len=%u",
//             resp_data[0], resp_data[1], len);
    return pdPASS;
}
