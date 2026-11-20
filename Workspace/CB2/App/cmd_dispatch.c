#include "cmd_dispatch.h"

#include "bsp_exti.h"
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
#include "proto_types.h"
#include "sensor_input.h"
#include "servo_pwm.h"
#include "task_autonomous.h"
#include "task_patch_needle.h"
#include "task_motor_ctrl.h"
#include "task_print.h"

#include "motor_pos.h"
#include "motor_joy.h"

#include <stddef.h>

/* FreeRTOS 延时（LF 发送后等待打印机处理） */
#include "FreeRTOS.h"
#include "task.h"

#include <string.h>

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

/* CHG-039 R-2：0x48 改为同步整幅打印后，原 42 行编号高度的断点续打
 * 分区宏 WRAP_PRINT_NUMBER_ROWS 已无消费者，随断点续打一并移除。 */
static uint16_t s_wrap_print_width = 384U;
static uint16_t s_wrap_print_height = 64U;
static uint16_t s_wrap_print_segments = 1U;
static uint8_t s_wrap_print_number[32] = {'0','0','0','0','0','0','0','0'};
static uint8_t s_wrap_print_number_len = PRINT_CODE_LEN;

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

static BaseType_t cmd_handler_wrap_print_cycle(uint8_t id, uint8_t type, uint8_t seq,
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
/* 0x55 出针老化 (控制) — 跳过落针检测 */
static BaseType_t cmd_handler_needle_aging(uint8_t id, uint8_t type, uint8_t seq,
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

/* 0x1A 废针包裹电机参数设置 (控制) */
static BaseType_t cmd_handler_waste_wrap_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len);

/* 0x1B 转盘电机参数设置 (控制) */
static BaseType_t cmd_handler_rotary_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len);

/* 0x40 传感器状态查询 (查询) */
static BaseType_t cmd_handler_sensor_query(uint8_t id, uint8_t type, uint8_t seq,
                                            const uint8_t *content, uint8_t content_len,
                                            uint8_t *resp_buf, uint16_t *resp_len);

/* 0x46 打印机纸张状态查询 (查询) */
static BaseType_t cmd_handler_printer_query(uint8_t id, uint8_t type, uint8_t seq,
                                             const uint8_t *content, uint8_t content_len,
                                             uint8_t *resp_buf, uint16_t *resp_len);

/* 0x2A 固件版本查询 (查询) */
static BaseType_t cmd_handler_version_query(uint8_t id, uint8_t type, uint8_t seq,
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
static BaseType_t cmd_handler_aging_stop(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len);

/* 0xF0 紧急停止 (紧急停止) */
static BaseType_t cmd_handler_emergency_stop(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len);

/* 0x1C 转盘超时配置 (控制) */
static BaseType_t cmd_handler_rotary_timeout_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                                   const uint8_t *content, uint8_t content_len,
                                                   uint8_t *resp_buf, uint16_t *resp_len);

/* 0x1D POS/JOY超时配置 (控制) */
static BaseType_t cmd_handler_pos_joy_timeout_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                                    const uint8_t *content, uint8_t content_len,
                                                    uint8_t *resp_buf, uint16_t *resp_len);

/* 0x1E VIB震动时长配置 (控制) */
static BaseType_t cmd_handler_vib_duration_cfg(uint8_t id, uint8_t type, uint8_t seq,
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
    { CMD_ID_WASTE_WRAP_CFG,  CMD_ACCEPT_CONTROL, cmd_handler_waste_wrap_cfg,      NULL },
    { CMD_ID_ROTARY_CFG,      CMD_ACCEPT_CONTROL, cmd_handler_rotary_cfg,          NULL },
    { CMD_ID_ROTARY_TIMEOUT_CFG,  CMD_ACCEPT_CONTROL, cmd_handler_rotary_timeout_cfg,  NULL },
    { CMD_ID_POS_JOY_TIMEOUT_CFG, CMD_ACCEPT_CONTROL, cmd_handler_pos_joy_timeout_cfg, NULL },
    { CMD_ID_VIB_DURATION_CFG,    CMD_ACCEPT_CONTROL, cmd_handler_vib_duration_cfg,    NULL },
    { CMD_ID_WRAP_PRINT_CYCLE,    CMD_ACCEPT_CONTROL, cmd_handler_wrap_print_cycle,    NULL },
    { CMD_ID_SENSOR_QUERY,    CMD_ACCEPT_QUERY,   NULL,                           cmd_handler_sensor_query },
    { CMD_ID_PRINTER_QUERY,   CMD_ACCEPT_QUERY,   NULL,                           cmd_handler_printer_query },
    { CMD_ID_VERSION_QUERY,   CMD_ACCEPT_QUERY,   NULL,                           cmd_handler_version_query },
    { CMD_ID_POS_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_pos_test,           NULL },
    { CMD_ID_JOY_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_joy_test,           NULL },
    { CMD_ID_VIB_TEST,        CMD_ACCEPT_CONTROL, cmd_handler_vib_test,           NULL },
    { CMD_ID_WASTE_AGING,     CMD_ACCEPT_CONTROL, cmd_handler_waste_aging,        NULL },
    { CMD_ID_DEVICE_AGING,    CMD_ACCEPT_CONTROL | CMD_ACCEPT_QUERY, cmd_handler_device_aging_ctrl, cmd_handler_device_aging_query },
    { CMD_ID_NEEDLE_AGING,    CMD_ACCEPT_CONTROL, cmd_handler_needle_aging,       NULL },
    { CMD_ID_AGING_STOP,      CMD_ACCEPT_CONTROL, cmd_handler_aging_stop,         NULL },
    { CMD_ID_OTA_ENTER,       CMD_ACCEPT_CONTROL, cmd_handler_ota_enter,         NULL },
    { CMD_ID_OTA_DATA,        CMD_ACCEPT_CONTROL, cmd_handler_ota_data,          NULL },
    { CMD_ID_OTA_VERIFY,      CMD_ACCEPT_CONTROL, cmd_handler_ota_verify,        NULL },
    { CMD_ID_EMERGENCY_STOP,  CMD_ACCEPT_CONTROL, cmd_handler_emergency_stop,     NULL },
};

/* ======== 分发表条目数 ======== */

#define CMD_TABLE_SIZE  (sizeof(g_cmd_table) / sizeof(g_cmd_table[0]))

/* ======== 电机实例外部引用 (定义在 task_motor_ctrl.c) ======== */

extern motor_pos_t g_motor_pos;
extern motor_joy_t g_motor_joy;
extern motor_vib_t g_motor_vib;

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
            if (((type_class == FRAME_TYPE_CONTROL) || (type_class == FRAME_TYPE_EMERGENCY)
                 || (type_class == FRAME_TYPE_OTA_CMD) || (type_class == FRAME_TYPE_OTA_DATA))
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
*                               - 1B模式: [针盒编号 1B] (协议 1-based 1~35, 0x01=1号盒/零位, 0x23=35号盒)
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

    /* ---- G-1 跨实例互斥 (BLK-044, CHG-048 §7 第 18 条) ----
     * 自治领针流程运行期间, CH0 转盘与 g_ch0_current_box 由自治实例占用,
     * 协议侧必须干净拒绝: 不下发任何 MODBUS 帧、不改任何实例状态。
     * 放在 PD0 探针检查之前, 使「自治占用中」优先于「探针故障」报出。 */
    if (task_autonomous_is_idle() == 0U) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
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

        /* 速度 (使用 ZDT 实例当前配置速度) */
        speed_rpm = (uint16_t)g_cmd_zdt_rotary.speed_hz;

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

        /* Return ACK first; COMPLETE is sent after the motor reaches DONE. */
        motor_ctrl_set_zdt0_pending(id, seq);
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
//        LOG_INFO("[CMD-ROTARY] EXIT: 2B mode ACK sent, resp_len=%u", len);
        return pdPASS;
    }

    /* ---- 1B模式: 按针盒编号定位 (协议 1-based 1~34) ---- */
//    LOG_INFO("[CMD-ROTARY] Enter 1B mode (box positioning)");

    /* 校验针盒编号: 协议 1-based 1~34(1=零位/1 号盒), 0x00 为兼容回零别名;
     * 0x23(35) 及以上拒绝 (MODBUS_ZDT_BOX_COUNT=34, BLK-036) */
    if (content[0U] > MODBUS_ZDT_BOX_COUNT) {
//        LOG_INFO("[CMD-ROTARY] FAIL: box_num out of range (0x%02X > %u)",
//                 content[0U], (unsigned int)MODBUS_ZDT_BOX_COUNT);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 协议 1-based → 内部 0-based */
    box_num = (content[0U] == 0U) ? 0U : (uint8_t)(content[0U] - 1U);
//    LOG_INFO("[CMD-ROTARY] 1B mode: box_num=0x%02X", box_num);

//    LOG_INFO("[CMD-ROTARY] calling modbus_zdt_rotary_goto (box_num=%u, offset_mode=NORMAL)...", box_num);

    /* 归零命令日志 */
    if (box_num == 0U) {
        LOG_INFO("[CMD] Received HOME command (0x10 box=1 or compat 0x00)");   /* 协议 1 号盒 = 零位 */
    }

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

    /* Return ACK first; COMPLETE is sent after the motor reaches DONE. */
    motor_ctrl_set_zdt0_pending(id, seq);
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
*                  [2] 当前针盒: 0x01=1号盒/零位 ... 0x23=35号盒, 0xFF=未校准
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

    /* 字节 2: 当前针盒编号（协议 1-based: 0x01=1号盒/零位 ... 0x23=35号盒, 0xFF=未校准） */
    {
        uint8_t cur = modbus_zdt_get_current_box();
        status_data[2U] = (cur == 0xFFU) ? 0xFFU : (uint8_t)(cur + 1U);
    }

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

/* ======== 0x12 废针包裹电机（还针操作）(控制, 异步型) ======== */

/*************************************************************************
*    @brief        执行一幅 0x12 包针联动版面（CHG-039，同步、不经队列）
*    @param        pw          黑块宽度（点，8 的倍数，上限 384）
*    @param        ph          黑块高度（点）
*    @param        seg         黑块分段数
*    @param        dlen        显式编号长度，0 = 读 Flash 当前打印码
*    @param        content     协议数据区（编号在 content[9..]）
*    @param        content_len 协议数据区长度
*    @retval       pdPASS 参数合法，已调用同步打印（底层打印失败不回传，
*                          见 CHG-039 审核 P2-1：task_print_wrap_layout 与
*                          PRINTER_ZDT_X42S_PrintBlackRect 均返回 void）
*    @retval       pdFAIL 参数非法，未打印
*    @note         版面顺序由 task_print_wrap_layout() 保证：
*                  实心黑块 → 中间空行 → 编号 → 尾空行。
*                  同时缓存版面参数，供 0x48 断点续打沿用。
*    @author       Antimomy
*    @date         2026/11/10 CHG-039 引入
**************************************************************************
*/
static BaseType_t cmd_wrap_print_once(uint16_t pw, uint16_t ph, uint8_t seg,
                                      uint8_t dlen, const uint8_t *content,
                                      uint16_t content_len)
{
    uint8_t number[32];
    uint8_t number_len = 0U;
    uint8_t k;

    /* pw 上限 384 dot = 纸宽，也是 PrintBlackRectRows() 的硬上限：
     * 超过 384 时底层 (width_bytes > 48) 会静默 return false，
     * 表现为「黑块一行不打、电机照常启动、回 ACK」。必须在此前置拒绝。 */
    if ((pw == 0U) || ((pw % 8U) != 0U) || (pw > 384U) || (ph == 0U)
        || (seg == 0U) || (dlen > 10U)) {
        return pdFAIL;
    }
    if ((dlen != 0U) && ((uint16_t)(9U + dlen) > content_len)) {
        return pdFAIL;
    }

    if (dlen == 0U) {
        uint8_t code[PRINT_CODE_LEN];
        if (print_code_get_current(code)) {
            for (k = 0U; k < PRINT_CODE_LEN; k++) { number[k] = code[k]; }
        } else {
            for (k = 0U; k < PRINT_CODE_LEN; k++) { number[k] = (uint8_t)'0'; }
        }
        number_len = PRINT_CODE_LEN;
    } else {
        for (k = 0U; k < dlen; k++) { number[k] = content[9U + k]; }
        number_len = dlen;
    }

    /* 缓存版面参数（0x48 断点续打沿用） */
    s_wrap_print_width      = pw;
    s_wrap_print_height     = (ph < 64U) ? 64U : ph;
    s_wrap_print_segments   = seg;
    s_wrap_print_number_len = number_len;
    for (k = 0U; k < number_len; k++) { s_wrap_print_number[k] = number[k]; }

    task_print_wrap_layout(pw, ph, seg, number, number_len);
    return pdPASS;
}

/*************************************************************************
*    @brief        判断打印端点是否忙（有光栅行在输出 / 队列中还有作业）
*    @param        None
*    @retval       pdTRUE  端点忙，此时整幅打印会与在途作业争用 UART3
*    @retval       pdFALSE 端点空闲
*    @note         CHG-039 审核 P2-4：工程内没有整幅版面级的互斥，
*                  互斥粒度最细只到 tc_uart.c 的单次 tc_uart_write，
*                  不足以保护一幅版面（编号光栅数据会跨两个 64 B 发送块）。
*                  故三条同步打印路径在打印前都必须先过本判断。
*    @author       Antimomy
*    @date         2026/11/10 CHG-039 R-5 做法① 引入
**************************************************************************
*/
static BaseType_t cmd_wrap_printer_busy(void)
{
    if (task_print_wrap_cursor_is_active() != 0U) {
        return pdTRUE;
    }
    if ((g_print_queue != NULL)
        && (uxQueueMessagesWaiting(g_print_queue) != 0U)) {
        return pdTRUE;
    }
    return pdFALSE;
}

/*************************************************************************
*    @brief        等打印端点空闲（CHG-039 R-5 做法①：忙则等待，超时回 BUSY）
*    @param        None
*    @retval       pdPASS 端点已空闲，可以整幅打印
*    @retval       pdFAIL 等待超时，端点仍被占用
*    @note         等待上限 50 × 10 ms = 500 ms，每轮喂狗。
*                  **只等不排队**：等不到由调用方回 EXC_INTERNAL_BUSY，
*                  不把本次打印塞进 g_print_queue（避免「假成功、事后乱打」）。
*                  0x12 / 0x48 / 0x17 action=0x03 三条路径共用本函数，
*                  保证门控行为只有一处实现。
*                  **CHG-039 G4-R3 起兼管中止标志归属（P1-1 / P2-1）**：
*                  进入时端点已空闲 → 清掉历史残留的中止标志（新的一次 = 重新开始）；
*                  等待期间一旦发现中止标志已置位 → 立即 pdFAIL，不打印、
*                  由调用方决定不启动电机。端点忙时绝不清标志，避免抹掉急停。
*    @author       Antimomy
*    @date         2026/11/10 CHG-039 R-5 做法① 引入
*    @date         2026/11/11 CHG-039 G4-R3 补中止标志归属与急停优先判断
**************************************************************************
*/
static BaseType_t cmd_wrap_wait_printer_idle(void)
{
    uint8_t wait_count;

    /* CHG-039 G4-R3（用户裁定「每次继续/开始都是重新开始」/ P1-1 归属）：
     * 若**进入时端点已空闲**，说明上一条打印已经结束，残留的中止标志
     * （例如 0x12 remain=0 停电机时置的 1）属于历史，清零 —— 否则新的一幅
     * 会「一行不打却回 ACK 成功」。
     * 端点**仍在忙时不清**：此时标志可能是正在收手的作业或刚到的急停，
     * 清掉就等于抹掉急停（P2-1）。 */
    if (cmd_wrap_printer_busy() == pdFALSE) {
        task_print_wrap_abort_set(0U);
    }

    for (wait_count = 0U; wait_count < 50U; wait_count++) {
        if (cmd_wrap_printer_busy() == pdFALSE) {
            /* 端点刚释放：等待期间到达的急停必须生效，不得当作残留抹掉（P2-1）。 */
            if (task_print_wrap_abort_is_requested() != 0U) {
                LOG_INFO("[WRAP-GATE] aborted while waiting printer idle");
                return pdFAIL;
            }
            return pdPASS;
        }
        /* CHG-039 G4-R3 / P2-1：等待窗口最长 500 ms，期间到达的急停必须生效。
         * 发现中止标志已置位即回 BUSY —— 不打印，由调用方决定不启动电机。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            LOG_INFO("[WRAP-GATE] aborted while waiting printer idle");
            return pdFAIL;
        }
        vTaskDelay(pdMS_TO_TICKS(10U));
        bsp_iwdg_feed();
    }

    /* 最后一轮等待期间端点可能刚好释放，故超时后再判一次。
     * 同样先判急停：端点刚释放时到达的急停不得被当成「可以打印」。 */
    if (cmd_wrap_printer_busy() != pdFALSE) {
        return pdFAIL;
    }
    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[WRAP-GATE] aborted while waiting printer idle");
        return pdFAIL;
    }
    return pdPASS;
}

/*************************************************************************
*    @brief        废针包裹电机处理 — 还针操作：ZDT CH1 电机旋转
*    @param        id           指令 ID（固定为 0x12）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[action 1B][距离 2B 大端, 单位 0.01mm]
*    @param        content_len  数据区长度（期望 >= 3）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         remain=0: 停止电机 → 作废在途打印 → 回复完成帧
*                  📌 2026-11-12 CHG-051 §3.8 + 用户裁定「03分支改成跟停止一样」：
*                  action=0x03 **无论 remain 取值**都进入与 remain=0 完全相同的
*                  停止逻辑；本函数同时是还针（0x12）的黑块模式进入点（B-5），
*                  在真正启动电机前切 EXTI4→PD4，并在所有停机出口先回切 PE4。
*                  remain>0 且电机已在运行: 同步补打一幅版面（不重启电机）→ 回复 ACK
*                  remain>0 且电机空闲:   同步打印一整幅版面 → 启动电机 → 回复 ACK
*                  CHG-039: 版面改为「实心黑块 → 中间空行 → 编号 → 尾空行」，
*                  打印在电机启动之前完成，且不经 g_print_queue。
*                  CHG-039 R-5 做法①: 两条打印分支在打印前都先等打印端点
*                  空闲（最长 500 ms），等不到回 EXC_INTERNAL_BUSY 且不启动
*                  电机，避免与在途 0x17/0x48 版面在 UART3 上交错（审核 P2-4）。
*    @author       Antimomy
*    @date         2026/06/02
*    @date         2026/06/03 接入 modbus_zdt CH1 废针包裹电机驱动
*    @date         2026/06/05 CHG-016: 适配 V1.1 正式版协议
*    @date         2026/06/18 统一为 distance-update 语义, 移除分离的 start/stop
*    @date         2026/11/10 CHG-039: 版面重排 + 先打印后开电机 + 不经队列
*    @date         2026/11/10 CHG-039 R-5: 打印前补端点空闲门控（P2-4）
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
     * ~~action=0x03 暂停（对齐 0x18 暂停打印语义）~~
     * 📌 2026-11-12 用户裁定「03分支改成跟停止一样」：action=0x03 与 remain=0
     *    等价 = 停止（旧注释的「暂停」从未被实现，以下各分支也从未读过
     *    content[0]，故本次不改写 remain，只把 0x03 并入停止判据）。
     * action 合法性校验只接受 0x01 / 0x02 / 0x03。 */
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

    /* ---- 停止分支: action=0x03 **或** remain=0 ----
     * 📌 2026-11-12 用户裁定「03分支改成跟停止一样」：原判据仅 remain==0，
     *    而 content[0] 在合法性校验之后不再参与任何分支，导致 IPC 发 0x03
     *    + remain>0 时落进启动/补打分支（旧注释的「暂停」是空头承诺）。
     *    此处只扩判据，**不改写 remain 的值**（保留原始取值，避免掩盖事实）。
     *    ⚠️ action=0x03 + remain>0 若把正在卷的料直接停掉属预期语义（用户裁定）。 */
    if ((content[0U] == 0x03U) || (remain == 0U)) {
        /* 懒初始化（MCU 重启后 g_cmd_zdt_wrap 归零，ch=CH0 会发错通道） */
        if (g_zdt_wrap_initialized == 0U) {
            (void)modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                                  MODBUS_ZDT_DEFAULT_ADDR);
            g_zdt_wrap_initialized = 1U;
        }
        /* CHG-051 §4.4 出口纪律 / PM 裁定 P3-5：**先回切 PE4，再发停止帧**。
         * 还针侧没有黑块状态机（blk_state_machine_poll 只在自治任务里跑），
         * 故本文件的停机出口必须自己回切。函数内部自带 g_exti4_owner==0 早退，
         * 未进过 PD4 时不会误清真实的 PE4 限位沿，可无条件调用。 */
        task_waste_black_monitor_stop();
        bsp_exti_switch_to_pe4();
#if !WASTE_WRAP_DIAG_BYPASS
        ret = modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
#endif
        g_cmd_zdt_wrap.state = MODBUS_ZDT_IDLE;

        /* 中止仍在队列中的作业，避免停止后又打印出半幅版面。
         * CHG-039 R-2 起 0x48 不再从 RAM 端点续打，故此处不再保存端点。 */
        task_print_wrap_abort_set(1U);
        if (g_print_queue != NULL) {
            (void)xQueueReset(g_print_queue);
        }
        printer_pause_set(0U);

        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq, NULL, 0U);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* ---- remain > 0: 启动（电机发送） ---- */

    /* ---- 电机已在运行：再同步打印一幅后纯 ACK（不重启电机） ---- */
    if (g_cmd_zdt_wrap.state == MODBUS_ZDT_BUSY) {
        if (content_len >= 9U) {
            uint16_t pw   = ((uint16_t)content[3U] << 8U) | content[4U];
            uint16_t ph   = ((uint16_t)content[5U] << 8U) | content[6U];
            uint8_t  seg  = content[7U];
            uint8_t  dlen = content[8U];

            /* CHG-039 R-5 做法①：先等端点空闲，避免与在途 0x17/0x48 版面
             * 在 UART3 上交错（P2-4）。等不到回 BUSY，电机保持运行不变。
             * 门控在 printer_pause_set(0) 之前：等待失败时不得清掉别的路径
             * 正在生效的暂停请求。中止标志清理由门控入口统一完成（P1-1）。 */
            if (cmd_wrap_wait_printer_idle() != pdPASS) {
                LOG_INFO("[WASTE_WRAP] BUSY: printer endpoint occupied, skip patch print");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }

            printer_pause_set(0U);

            if (cmd_wrap_print_once(pw, ph, seg, dlen, content, content_len) != pdPASS) {
                LOG_INFO("[WASTE_WRAP] BUSY: print params invalid (%ux%u seg=%u dlen=%u)",
                         (unsigned int)pw, (unsigned int)ph,
                         (unsigned int)seg, (unsigned int)dlen);
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_PARAM, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
        }
        /* CHG-039 G4-R3 / P2-3：打印期间被急停中止时不得回 ACK 成功 ——
         * 与主路径（下方 cmd_wrap_print_once 之后）同口径回 EXC_INTERNAL_BUSY。
         * 本分支不发电机命令，故无需额外处理电机状态。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            LOG_INFO("[WASTE_WRAP] ABORTED by emergency stop, patch print discarded");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* === CHG-039：先同步打印一整幅版面，再启动卷纸电机 === */
    {
        uint16_t pw   = 384U;   /* 默认全宽 */
        uint16_t ph   = 64U;    /* 默认 8mm */
        uint8_t  seg  = 1U;     /* 默认 1 段 */
        uint8_t  dlen = 0U;     /* 默认 Flash 读编号 */

        /* 若 IPC 显式传入打印参数，则覆盖默认值 */
        if (content_len >= 9U) {
            pw   = ((uint16_t)content[3U] << 8U) | content[4U];
            ph   = ((uint16_t)content[5U] << 8U) | content[6U];
            seg  = content[7U];
            dlen = content[8U];
        }

        /* CHG-039 R-5 做法①：先等打印端点空闲再整幅打印（P2-4）。
         * 等不到回 BUSY 且**不启动电机** —— 与「参数非法不启动电机」同一策略：
         * 没打出来就不该继续走动送针，否则会出现「纸上空白但料已送出」。
         * 注意：门控放在 printer_pause_set(0) 之前 ——
         * 等待失败时不能顺手清掉别的路径正在生效的暂停请求。
         * 中止标志的清理由 cmd_wrap_wait_printer_idle() 入口统一完成
         * （CHG-039 G4-R3 / P1-1），此处不再清，避免抹掉刚到的急停（P2-1）。 */
        if (cmd_wrap_wait_printer_idle() != pdPASS) {
            LOG_INFO("[WASTE_WRAP] BUSY: printer endpoint occupied, motor not started");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        printer_pause_set(0U);
        task_print_wrap_cursor_reset();

        if (cmd_wrap_print_once(pw, ph, seg, dlen, content, content_len) != pdPASS) {
            /* 打印参数非法：不启动电机，直接回报参数异常 */
            LOG_INFO("[WASTE_WRAP] FAIL: print params invalid (%ux%u seg=%u dlen=%u)",
                     (unsigned int)pw, (unsigned int)ph,
                     (unsigned int)seg, (unsigned int)dlen);
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* CHG-039 R-3：整幅打印期间收到 0xF0 急停（task_rs485 就地置中止标志），
         * 版面已作废。此时**不再启动卷纸电机** —— 急停语义是「就地停」，
         * 不能在急停后又把电机转起来；回可重试的 BUSY，下一次重新整幅打印。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            LOG_INFO("[WASTE_WRAP] ABORTED by emergency stop, motor not started");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        LOG_INFO("[WASTE_WRAP] print done: %ux%u seg=%u, then start motor",
                 (unsigned int)pw, (unsigned int)ph, (unsigned int)seg);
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

    /* ---- 电机参数 (实际速度和电流需游出作用域供 L3 恢复使用) ---- */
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

    if (modbus_zdt_set_speed(&g_cmd_zdt_wrap, actual_speed) != pdPASS) {
//        LOG_INFO("[WASTE_WRAP] WARN: set_speed failed");
    }
    if (modbus_zdt_set_max_current(&g_cmd_zdt_wrap, actual_current) != pdPASS) {
//        LOG_INFO("[WASTE_WRAP] WARN: set_max_current failed");
    }
    if (modbus_zdt_set_accel(&g_cmd_zdt_wrap, MODBUS_ZDT_WASTE_WRAP_ACCEL) != pdPASS) {
//        LOG_INFO("[WASTE_WRAP] WARN: set_accel failed");
    }

    /* CHG-051 §3.8 B-5 还针入口：真正启动电机之前把 EXTI4 端口源切到 PD4。
     * 🔴 位置纪律：必须在**所有拒绝分支之后**（参数校验、端点门控、打印参数
     * 非法、打印期间急停中止均已在上面 return），否则拒绝路径会把 PE4 限位 1
     * 降级而本次根本没有启动电机 —— 与领针 blk_arm() 放在
     * task_autonomous_start() 末尾同一纪律。
     * 补打分支（BUSY）与停止分支均不经过此处，均不切 PD4。 */
    /* ---- 启动废针包裹电机 (MODBUS 速度模式 + 力矩控制) [L1+L3 保底重试] ---- */
    LOG_INFO("[WASTE_WRAP] motor start...");

    ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
    if (ret != pdPASS) {
        uint8_t l1_retry;

        LOG_INFO("[WASTE_WRAP] L1 retry #1 failed");

        /* L1: 简单重试, 最多 3 次, 间隔 100ms */
        for (l1_retry = 0U; l1_retry < 3U; l1_retry++) {
            vTaskDelay(pdMS_TO_TICKS(100U));
            ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
            if (ret == pdPASS) {
                LOG_INFO("[WASTE_WRAP] L1 retry #%u OK",
                         (unsigned int)(l1_retry + 2U));
                break;
            }
            LOG_INFO("[WASTE_WRAP] L1 retry #%u failed",
                     (unsigned int)(l1_retry + 2U));
        }
    }

    if (ret != pdPASS) {
        /* L3: 3 次 L1 重试均失败, 执行故障复位 + 重新初始化 */
        LOG_INFO("[WASTE_WRAP] L1 exhausted, L3 recovery...");

        /* L3-1: 急停清除驱动器故障状态 */
        modbus_zdt_emergency_stop(&g_cmd_zdt_wrap);
        vTaskDelay(pdMS_TO_TICKS(50U));

        /* L3-2: 失能再使能 CH1, 复位驱动器内部状态 */
        modbus_zdt_disable_ch1(&g_cmd_zdt_wrap);
        vTaskDelay(pdMS_TO_TICKS(50U));
        modbus_zdt_enable_ch1(&g_cmd_zdt_wrap);
        vTaskDelay(pdMS_TO_TICKS(50U));

        /* L3-3: 重新初始化 MODBUS 上下文 */
        g_zdt_wrap_initialized = 0U;
        ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret == pdPASS) {
            g_zdt_wrap_initialized = 1U;

            /* 重新设置电机参数 (modbus_zdt_init 已重置结构体字段为默认值) */
            (void)modbus_zdt_set_speed(&g_cmd_zdt_wrap, actual_speed);
            (void)modbus_zdt_set_max_current(&g_cmd_zdt_wrap, actual_current);
            (void)modbus_zdt_set_accel(&g_cmd_zdt_wrap, MODBUS_ZDT_WASTE_WRAP_ACCEL);

            vTaskDelay(pdMS_TO_TICKS(100U));
            ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
            if (ret == pdPASS) {
                LOG_INFO("[WASTE_WRAP] L3 recovery OK");
            }
        }
    }

    if (ret != pdPASS) {
        /* 全部恢复尝试失败, 返回异常 */
        LOG_INFO("[WASTE_WRAP] FAIL: motor start failed after L1+L3 recovery");
        /* CHG-051 §4.4：本次已切 PD4 但电机没转起来，属于「不会再有黑块出口」
         * 的停机路径 —— 必须在此回切 PE4，否则 PE4 限位 1 会一直降级。
         * L3 内的紧急停止也已停过 CH1，此处无需再发停止帧。 */
        task_waste_black_monitor_stop();
        bsp_exti_switch_to_pe4();
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }
#else
    /* ---- 诊断旁路：跳过 MODBUS 通信，手动标记 BUSY ---- */
//    LOG_INFO("[WASTE_WRAP] DIAG: skip MODBUS, set state=BUSY");
    g_zdt_wrap_initialized = 1U;
    g_cmd_zdt_wrap.state = MODBUS_ZDT_BUSY;
#endif

    /* 0x12 还针电机确认启动后，才进入 PD4 黑块监测；领针任务不再启动该状态机。 */
    /* 黑块检测状态机暂时停用：还针仅启动废针电机，不进入 PD4 黑块停车流程。 */
    /* task_waste_black_monitor_start(); */

    /* 注册异步通知追踪 (安全兜底: 正常由距离=0 停止, 异步通知仅故障时触发) */
    motor_ctrl_set_zdt1_pending(id, seq);

    /* CHG-039：打印已在电机启动之前同步完成，此处只回 ACK。 */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;

    return pdPASS;
}

/* ======== 0x1F 包针打印周期补全 (控制, 同步打印型) ======== */
/*************************************************************************
*    @brief        0x48 包针打印补打 — CHG-039 R-2：取消断点续打，改直接打印
*    @param        见 cmd_dispatch 统一签名
*    @retval       pdPASS 已同步打印并回 ACK
*    @retval       pdFAIL 端点忙 / 参数异常，回异常帧
*    @note         用户裁定（CHG-039 R-2）：保留 0x48 指令 ID，但不再做
*                  stage/row 断点续打，也不再经 g_print_queue；
*                  改为在协议任务上下文同步打印**整幅新版面**
*                  （实心黑块 → 中间空行 → 编号 → 尾空行），
*                  版面参数沿用 0x12 缓存的 s_wrap_print_*。
*                  代价（与 0x12 相同）：打印期间 task_protocol 被占用。
*    @author       Antimomy
*    @date         2026/11/10 CHG-039 R-2 改写
**************************************************************************
*/
static BaseType_t cmd_handler_wrap_print_cycle(uint8_t id, uint8_t type, uint8_t seq,
                                               const uint8_t *content, uint8_t content_len,
                                               uint8_t *resp_buf, uint16_t *resp_len)
{
    uint8_t number[32];
    uint8_t k;
    uint16_t len;

    (void)type;
    (void)content;
    (void)content_len;

    if (g_print_queue == NULL) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 同步打印没有作业级互斥，这里做端点空闲等待：
     * 若有在途 0x17 队列作业或光栅行正在输出，等其退出再整幅打印，
     * 避免两条路径同时往 UART3 写导致版面撕裂（CHG-039 审核 P2-4）。
     * 实现统一到 cmd_wrap_wait_printer_idle()，与 0x12 / 0x17 共用。 */
    if (cmd_wrap_wait_printer_idle() != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 版面参数：沿用在 0x12 缓存的值（未收到 0x12 时为模块默认值）。 */
    for (k = 0U; k < s_wrap_print_number_len; k++) {
        number[k] = s_wrap_print_number[k];
    }

    /* 门控返回 pdPASS 即意味着「端点空闲且此刻没有中止标志」，
     * 中止标志的清零已由 cmd_wrap_wait_printer_idle() 完成（G4-R3 / P1-1）。 */
    printer_pause_set(0U);

    task_print_wrap_layout(s_wrap_print_width, s_wrap_print_height,
                           s_wrap_print_segments, number,
                           s_wrap_print_number_len);

    /* CHG-039 G4-R3 / P2-3：打印期间被急停中止时，版面已作废。
     * 不得回 ACK 成功 —— 否则上位机无法区分「打完」与「被打断」。
     * 与 0x12 的处置一致：回可重试的 EXC_INTERNAL_BUSY。 */
    if (task_print_wrap_abort_is_requested() != 0U) {
        LOG_INFO("[PRINTER-INDEP] ABORTED by emergency stop, wrap number not printed");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x12 废针包裹电机（还针操作）状态查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        废针包裹电机状态查询 - 返回电机运行状态和故障标志
*    @param        id           指令 ID（固定为 0x12）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（查询命令通常无数据，可为 NULL）
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         查询响应数据区 3 字节：
*                  [0] 电机运行状态: 0x00=空闲, 0x01=运行中
*                  [1] 保留:       0x00（原打印循环状态，QR/格式化循环已移除）
*                  [2] 故障标志:     0x00=正常, 0x01=MODBUS通信故障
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

    /* ---- 字节 1: 打印状态（QR/格式化循环已移除，始终无循环） ---- */
    status_data[1U] = 0x00U;  /* 无循环 */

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
        /* 启动震动电机（异步：ACK 后等跑完再上报 COMPLETE） */
        ret = motor_ctrl_start_vib(id, duration_ms);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        /* 注册异步通知：motor_ctrl 巡检到 DONE 时自动发送 COMPLETE */
        motor_ctrl_set_vib_pending(id, seq);
        /* 异步型: 先回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    } else {
        /* duration_ms=0 表示停止 */
        ret = motor_ctrl_stop_vib();
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        /* 即时型: 停止成功直接回复完成帧 */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }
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

    /* 异步型: 回复 ACK，完成由 motor_ctrl_check_and_notify 上报 */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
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

/*************************************************************************
*    @brief        设置吐纸打印编号序号处理
*    @param        id           指令 ID（固定为 0x15）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[字母段 4B][数字段 4B] 共 8B ASCII
*    @param        content_len  数据区长度（期望 >= 8）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功, pdFAIL 格式错误或保存失败
*    @note         将包裹编号（4字母+4数字）保存到 CB2 Flash，掉电不丢。
*                  字母 A-Z/a-z, 数字 0-9。
*                  格式错误回复异常码 0x2E (E037, 原 0x10)，保存失败回复异常码 0x1A (E026)。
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

    /* 参数校验：至少需要 8 字节 */
    if ((content == NULL) || (content_len < 8U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_DATA_FORMAT_ERR, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 校验字母段：content[0..3] 必须是 A-Z 或 a-z */
    for (i = 0U; i < PRINT_CODE_ALPHA_LEN; i++) {
        uint8_t c = content[i];
        if (!(((c >= 'A') && (c <= 'Z')) || ((c >= 'a') && (c <= 'z')))) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_DATA_FORMAT_ERR, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 校验数字段：content[4..7] 必须是 0-9 */
    for (i = PRINT_CODE_ALPHA_LEN; i < PRINT_CODE_LEN; i++) {
        if ((content[i] < '0') || (content[i] > '9')) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_DATA_FORMAT_ERR, NULL, 0U);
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

    /* 校验针盒编号: 协议 1-based 1~34(1=零位/1 号盒), 0x00 为兼容回零别名;
     * 0x23(35) 及以上拒绝 (MODBUS_ZDT_BOX_COUNT=34, BLK-036) */
    if (content[0U] > MODBUS_ZDT_BOX_COUNT) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 协议 1-based → 内部 0-based */
    box_num = (content[0U] == 0U) ? 0U : (uint8_t)(content[0U] - 1U);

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

/* ======== 0x55 出针老化命令 (跳过落针检测) ======== */

/*************************************************************************
*    @brief        出针老化控制处理（跳过落针检测）
*    @param        id           指令 ID（固定为 0x55）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：[针盒编号 1B][出针数量 2B 大端]
*    @param        content_len  数据区长度（期望 >= 3）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         与 0x16 的区别：跳过 NEEDLE_DETECT 阶段，
*                  JOY_RUN 完成后直接进 POS_RELEASE。
*                  老化模式下建议出针数量为 1。
*    @author       Antimomy
*    @date         2026/07/01
**************************************************************************
*/
static BaseType_t cmd_handler_needle_aging(uint8_t id, uint8_t type, uint8_t seq,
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

    if (content_len >= 4U) {
        /* DL>=4: [box][reserved][count_H][count_L] */
        needle_count = ((uint16_t)content[2U] << 8) | (uint16_t)content[3U];
    } else {
        /* DL=3:  [box][count_H][count_L] */
        needle_count = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
    }

    /* 校验针盒编号: 协议 1-based 1~34(1=零位/1 号盒), 0x00 为兼容回零别名;
     * 0x23(35) 及以上拒绝 (MODBUS_ZDT_BOX_COUNT=34, BLK-036) */
    if (content[0U] > MODBUS_ZDT_BOX_COUNT) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 协议 1-based → 内部 0-based */
    box_num = (content[0U] == 0U) ? 0U : (uint8_t)(content[0U] - 1U);

    /* 老化模式: count=0 表示只跑电机流程不计数 */
    if (needle_count == 0U) {
        needle_count = 1U;
    }

    /* 启动领针自治流程，内部根据 g_active_cmd_id==0x55 自动跳过落针检测 */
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
        /* 空闲：其余字段填实际状态 */
        status_data[1U] = 0x00U;               /* 阶段=IDLE */
        /* [2] 当前针盒: 协议 1-based 1~35, 0xFF=未校准 */
        {
            uint8_t cur = modbus_zdt_get_current_box();
            status_data[2U] = (cur == 0xFFU) ? 0xFFU : (uint8_t)(cur + 1U);
        }
        status_data[3U] = 0x00U;               /* 已完成计数高字节=0 */
        status_data[4U] = 0x00U;               /* 已完成计数低字节=0 */
        status_data[5U] = modbus_zdt_is_calibrated();   /* 校准标志: 0=未校准, 1=已校准 */
    } else {
        uint16_t done = task_autonomous_get_needle_done();

        /* [1] 当前阶段 (0=IDLE...10=ERROR) */
        status_data[1U] = stage;

        /* [2] 当前针盒 (协议 1-based 1~35, 0xFF=未校准) */
        {
            uint8_t cur = modbus_zdt_get_current_box();
            status_data[2U] = (cur == 0xFFU) ? 0xFFU : (uint8_t)(cur + 1U);
        }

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
*                               [动作 1B] 后续参数
*                               动作 0x00=停止（进纸）
*                                 - 队列 PRINT_JOB_STOP
*                               动作 0x01=数字打印：
*                                 - content[1..] 数字字符串 '0'~'9'（可选，省略时取 Flash 后4位）
*                               动作 0x02=打印黑色方块：
*                                 - content[1-2] width 大端 (8的倍数)
*                                 - content[3-4] height 大端
*                                 - content[5] segments
*                               动作 0x03=还针组合打印（黑块+数字，不切纸）：
*                                 - content[1-2] rect width 大端 (8的倍数)
*                                 - content[3-4] rect height 大端
*                                 - content[5] rect segments
*                                 - content[6+] 数字字符串 '0'~'9'
*                                 - 自动依次入队：BLACKRECT → NUMBER → STOP
*    @param        content_len  数据区长度
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @note         队列异步型命令：构造 print_job_t 消息发到 g_print_queue，
*                  立即回复 ACK 后返回，不等待打印完成。
*                  打印由独立任务 task_print 串行处理，段间检查暂停标志。
*                  队列满时返回 EXC_INTERNAL_BUSY 异常帧。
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

    LOG_INFO("[PRINTER-INDEP] ENTRY: action=0x%02X, seq=0x%02X, content_len=%u",
             (unsigned int)((content != NULL && content_len > 0U) ? content[0U] : 0xFFU),
             (unsigned int)seq, (unsigned int)content_len);
    bsp_iwdg_feed();

    /* 参数校验: 至少需要 1 字节 [动作] */
    if ((content == NULL) || (content_len < 1U)) {
        LOG_INFO("[PRINTER-INDEP] FAIL: content NULL or len<1");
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

    /* ---- 动作 0x01: 数字打印（取代旧 QR 码） ---- */
    if (action == 0x01U) {
        print_job_t job;

        job.cmd = PRINT_JOB_NUMBER;
        job.number.scale = 1U;          /* 默认缩放 1x（无缩放测试精度） */

        if (content_len > 1U) {
            /* 使用 IPC 传入的数字字符串 */
            uint16_t copy_len = (uint16_t)(content_len - 1U);
            LOG_INFO("[PRINTER-INDEP] NUMBER from IPC: copy_len=%u, data[0..%u]=%02X %02X %02X %02X",
                     (unsigned int)copy_len, (unsigned int)(copy_len - 1U),
                     (unsigned int)content[1U], (unsigned int)(copy_len > 1U ? content[2U] : 0U),
                     (unsigned int)(copy_len > 2U ? content[3U] : 0U), (unsigned int)(copy_len > 3U ? content[4U] : 0U));
            if (copy_len > (uint16_t)sizeof(job.number.data)) {
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_PARAM, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            for (i = 0U; i < copy_len; i++) {
                job.number.data[i] = content[1U + i];
            }
            job.number.len = (uint8_t)copy_len;
        } else {
            /* 从 Flash 读取当前 print_code，取后 4 位数字 */
            LOG_INFO("[PRINTER-INDEP] NUMBER from FLASH fallback");
            uint8_t print_code[PRINT_CODE_LEN];

            if (uxQueueSpacesAvailable(g_print_queue) == 0U) {
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }

            if (print_code_get_current(print_code)) {
                /* print_code 格式: 前4字母 + 后4数字，取后 4 位 */
                job.number.data[0U] = print_code[4U];
                job.number.data[1U] = print_code[5U];
                job.number.data[2U] = print_code[6U];
                job.number.data[3U] = print_code[7U];
                job.number.len = 4U;
            } else {
                /* Flash 无有效编号，fallback */
                job.number.data[0U] = '0';
                job.number.data[1U] = '0';
                job.number.data[2U] = '0';
                job.number.data[3U] = '0';
                job.number.len = 4U;
            }
        }

        /* 发送到队列。
         * CHG-039 G4-R3 / P1-1（用户裁定「每次继续/开始都是重新开始」）：
         * 中止标志的清理放在 task_print_run() 每个作业开始处，不在此处清 ——
         * 若当前有作业正在收手，这里清会把它重新激活（反向回归）。
         * 协议层（命令 ID / 帧格式 / 队列机制）未做任何修改。 */
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* ---- 动作 0x02: 打印黑色方块 ---- */
    if (action == 0x02U) {
        print_job_t job;

        /* 参数校验：至少需要 action(1) + width(2) + height(2) + segments(1) = 6 字节 */
        if (content_len < 6U) {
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
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 参数校验：高度 > 0 */
        if (job.rect.height == 0U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 参数校验：分段数 >= 1 */
        if (job.rect.segments == 0U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 发送到队列。
         * CHG-039 G4-R3 / P1-1：中止标志清理由 task_print_run() 在作业开始处
         * 统一完成，此处不清（避免把正在收手的作业重新激活）。 */
        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* ---- 动作 0x03: 还针组合打印（CHG-039 R-4：统一新版面，同步打印） ---- */
    if (action == 0x03U) {
        uint16_t width;
        uint16_t height;
        uint16_t segments;
        uint8_t number[32];
        uint8_t number_len = 0U;

        /* 参数校验: action(1)+width(2)+height(2)+segments(1)+digits(>=1) >= 7 字节 */
        if (content_len < 7U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* ---- 解析黑块参数 ---- */
        width    = (uint16_t)((uint16_t)content[1U] << 8U) | (uint16_t)content[2U];
        height   = (uint16_t)((uint16_t)content[3U] << 8U) | (uint16_t)content[4U];
        segments = (uint16_t)content[5U];

        /* 校验：宽度必须是 8 的倍数、> 0、且不超过纸宽 384 dot。
         * 上界与 0x12 的 cmd_wrap_print_once() 保持同一口径：
         * 超过 384 时 PrintBlackRectRows() 会静默 return false。 */
        if ((width == 0U) || ((width % 8U) != 0U) || (width > 384U)) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 校验：高度 > 0 */
        if (height == 0U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 校验：分段数 >= 1 */
        if (segments == 0U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* ---- 准备编号 ---- */
        {
            uint16_t digit_len = (uint16_t)(content_len - 6U);

            if (digit_len > 0U) {
                /* 使用 IPC 传入的编号字符串。
                 * 上限 10 与 num_print_string_rows() 的 NUM_PRINT_MAX_CHARS 一致：
                 * 超过 10 字符字模渲染会直接 return false，表现为「只有黑块和空行、
                 * 编号一个点都不打，但照样回 ACK」的静默失败，必须在此前置拒绝。 */
                if (digit_len > 10U) {
                    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                                EXC_INTERNAL_PARAM, NULL, 0U);
                    if (len > 0U) { *resp_len = len; }
                    return pdFAIL;
                }
                for (i = 0U; i < digit_len; i++) {
                    number[i] = content[6U + i];
                }
                number_len = (uint8_t)digit_len;
            } else {
                /* 从 Flash 读取当前 print_code，打印全部 8 位（4字母+4数字，fallback） */
                uint8_t print_code[PRINT_CODE_LEN];

                if (print_code_get_current(print_code)) {
                    for (i = 0U; i < PRINT_CODE_LEN; i++) {
                        number[i] = print_code[i];
                    }
                } else {
                    for (i = 0U; i < PRINT_CODE_LEN; i++) {
                        number[i] = '0';
                    }
                }
                number_len = PRINT_CODE_LEN;
            }
        }

        /* 端点空闲等待：避免与在途队列作业 / 光栅行同时在 UART3 上输出。
         * 只等不排：等不到就回 BUSY，不把本次打印塞进队列。
         * CHG-039 R-5 做法①：实现统一到 cmd_wrap_wait_printer_idle()。 */
        if (cmd_wrap_wait_printer_idle() != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 统一新版面（CHG-039 R-4）：实心黑块 → 中间空行 → 编号 → 尾空行。
         * 直接调用 task_print_wrap_layout()，与 0x12 完全同一实现，
         * 因此尾部空行高度由 WRAP_PRINT_TRAIL_FEED_DOTS 宏控制。
         * 不切纸：切纸由 IPC 单独发 0x17 action=0x00 控制。
         * 中止标志已在 cmd_wrap_wait_printer_idle() 入口清 0（G4-R3 / P1-1）。 */
        printer_pause_set(0U);
        task_print_wrap_layout(width, height, segments,
                               number, number_len);

        /* CHG-039 G4-R3 / P2-3：中止后不得回 ACK 成功（同 0x12 口径）。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            LOG_INFO("[PRINTER-INDEP] ABORTED by emergency stop, action=0x03 discarded");
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

    /* ---- 动作 0x00: 停止（进纸） ---- */
    if (action == 0x00U) {
        print_job_t job;

        job.cmd = PRINT_JOB_STOP;

        if (xQueueSend(g_print_queue, &job, 0U) != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 立即回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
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
*    @note         即时型命令: 调用 printer_pause_set(1) 设置暂停标志，
*                  打印机在黑块打印段间检查标志并暂停等待。同步 ACK 回复。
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

    printer_pause_set(1U);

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
*    @note         即时型命令: 调用 printer_pause_set(0) 清除暂停标志，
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

    printer_pause_set(0U);

    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
//    LOG_INFO("[PRINT-RESUME] EXIT: ACK sent, resp_len=%u", len);
    return pdPASS;
}

/* ======== 0x1A 废针包裹电机参数设置 (控制, 即时型) ======== */

/*************************************************************************
*    @brief        废针包裹电机参数设置处理 — 通过上位机在线配置方向/速度/电流
*    @param        id           指令 ID（固定为 0x1A）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区 5 字节：
*                               [0] 方向: 0x00=CW, 非0=CCW
*                               [1-2] 速度: 大端 uint16 (0.1RPM, 1-30000)
*                               [3-4] 电流: 大端 uint16 (mA, 0-5000)
*    @param        content_len  数据区长度（期望 >= 5）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 参数设置成功, pdFAIL 参数无效
*    @note         即时型命令：设置成功后立即保存到 Flash。
*                 废针包裹电机为 CH1 (g_cmd_zdt_wrap)。
*                 懒初始化：如 ZDT CH1 未初始化则先 init。
*                 保存调用 motor_config_save_all() 保留转盘参数不变。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
static BaseType_t cmd_handler_waste_wrap_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                              const uint8_t *content, uint8_t content_len,
                                              uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t   len;
    uint16_t   dir;
    uint16_t   speed;
    uint16_t   current;
    BaseType_t ret;

    (void)type;

    /* 参数校验: 需要 5 字节 [dir][speed_H][speed_L][current_H][current_L] */
    if ((content == NULL) || (content_len < 5U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析方向 */
    dir = (content[0U] == 0U) ? MODBUS_ZDT_DIR_CW : MODBUS_ZDT_DIR_CCW;

    /* 解析速度 (大端) */
    speed = ((uint16_t)content[1U] << 8U) | (uint16_t)content[2U];
    if ((speed < 1U) || (speed > 30000U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析电流 (大端) */
    current = ((uint16_t)content[3U] << 8U) | (uint16_t)content[4U];
    if (current > 5000U) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 懒初始化 ZDT CH1 */
    if (g_zdt_wrap_initialized == 0U) {
        ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        g_zdt_wrap_initialized = 1U;
    }

    /* 依次设置方向、速度、电流 (均在 IDLE 状态校验) */
    ret = modbus_zdt_set_dir(&g_cmd_zdt_wrap, dir);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    ret = modbus_zdt_set_speed(&g_cmd_zdt_wrap, speed);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    ret = modbus_zdt_set_max_current(&g_cmd_zdt_wrap, current);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 全部成功 → 保存到 Flash (保持转盘参数不变, 先加载后覆盖) */
    {
        uint16_t ch0_dir;
        uint16_t ch0_speed;
        uint16_t ch0_current;
        uint16_t ch1_speed;
        uint16_t ch1_current;
        uint32_t ch1_rev;
        uint16_t load_ch1_dir;
        uint16_t ch0_position_timeout_s;
        uint16_t ch0_zero_timeout_s;
        uint16_t dummy_pos_to;
        uint16_t dummy_joy_to;
        uint16_t dummy_vib_dur;

        if (motor_config_load_all(&ch1_speed, &ch1_current, &ch1_rev,
                                   &load_ch1_dir, &ch0_dir,
                                   &ch0_speed, &ch0_current,
                                   &ch0_position_timeout_s, &ch0_zero_timeout_s,
                                   &dummy_pos_to, &dummy_joy_to,
                                   &dummy_vib_dur)) {
            /* Flash 有效: 覆盖废针参数, 保留转盘参数 + 超时参数 */
        } else {
            /* Flash 无效: 转盘用默认值 */
            ch0_dir     = 0U;
            ch0_speed   = 10U;
            ch0_current = 0U;
            ch1_rev     = 0U;
            ch0_position_timeout_s = 120U;  /* 原 60U, 2026-11-12 用户裁定方向 C */
            ch0_zero_timeout_s     = 120U;  /* 原 60U, 2026-11-12 用户裁定方向 C */
        }

        ret = motor_config_save_all(speed, current, ch1_rev,
                                     dir, ch0_dir,
                                     ch0_speed, ch0_current,
                                     ch0_position_timeout_s, ch0_zero_timeout_s,
                                     dummy_pos_to, dummy_joy_to,
                                     dummy_vib_dur) ? pdPASS : pdFAIL;
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_FLASH_WRITE_FAIL, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x1B 转盘电机参数设置 (控制, 即时型, CHG-032 删除方向字段) ======== */

/*************************************************************************
*    @brief        转盘电机参数设置处理 — 通过上位机在线配置速度/电流
*    @param        id           指令 ID（固定为 0x1B）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区 4 字节：
*                               [0-1] 速度: 大端 uint16 (RPM, 1-3000)
*                               [2-3] 电流: 大端 uint16 (mA, 0-5000)
*    @param        content_len  数据区长度（必须严格等于 4，多一字节即报错）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 参数设置成功, pdFAIL 参数无效
*    @note         即时型命令：设置成功后立即保存到 Flash。
*                 转盘电机为 CH0 (g_cmd_zdt_rotary)。
*                 懒初始化：如 ZDT CH0 未初始化则先 init。
*                 保存调用 motor_config_save_all() 保留废针参数不变。
*                 CHG-032: 删除方向字段，DATA 区 5B→4B，DL 0x0005→0x0004，
*                 整帧 14B→13B。转盘转向不再由上位机维护，沿用 Flash 现值
*                 （save_all 的 CH0 方向实参取 load_all 读出的 load_ch0_dir，
*                 不写 0/默认值，避免静默改变转向）。
*                 CHG-032: 长度必须严格等于 4，防止旧 5B 帧被静默误解析
*                 （旧 5B 帧 68 04 1B 01 81 00 05 00 0B 13 13 88 C7 16 在新代码下
*                 会解析出 speed=11RPM/current=4883mA 且两条范围校验均通过，
*                 从而回 ACK 但速度静默错误；上位机改造期间必须显式报错）。
*    @author       Code Agent
*    @date         2026/07/01
*    @date         2026/09/16 CHG-032: 删除方向字段
**************************************************************************
*/
static BaseType_t cmd_handler_rotary_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t   len;
    uint16_t   speed;
    uint16_t   current;
    BaseType_t ret;

    (void)type;

    /* 参数校验: 必须严格等于 4 字节 [speed_H][speed_L][current_H][current_L]
     * CHG-032: 长度必须严格等于 4，防止旧 5B 帧被静默误解析
     * （旧 5B 帧会解析出 speed=11RPM/current=4883mA 并通过范围校验，
     *  进而回 ACK 但速度静默错误；此处一律以 0xE0 报错） */
    if ((content == NULL) || (content_len != 4U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析速度 (大端, 单位 RPM) */
    speed = ((uint16_t)content[0U] << 8U) | (uint16_t)content[1U];
    if ((speed < 1U) || (speed > 3000U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析电流 (大端) */
    current = ((uint16_t)content[2U] << 8U) | (uint16_t)content[3U];
    if (current > 5000U) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 懒初始化 ZDT CH0 */
    if (g_zdt_rotary_initialized == 0U) {
        ret = modbus_zdt_init(&g_cmd_zdt_rotary, MODBUS_ZDT_CH0,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        g_zdt_rotary_initialized = 1U;
    }

    /* 依次设置速度、电流 (均在 IDLE 状态校验)
     * CHG-032: 方向字段已从协议删除, 不再调用 modbus_zdt_set_dir(),
     * BUSY 判定仅依据 set_speed / set_max_current 两项返回值。 */
    ret = modbus_zdt_set_speed(&g_cmd_zdt_rotary, speed);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    ret = modbus_zdt_set_max_current(&g_cmd_zdt_rotary, current);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 全部成功 → 保存到 Flash (保持废针参数不变, 先加载后覆盖) */
    {
        uint16_t ch1_speed;
        uint16_t ch1_current;
        uint32_t ch1_rev;
        uint16_t ch1_dir;
        uint16_t load_ch0_dir;
        uint16_t load_ch0_speed;
        uint16_t load_ch0_current;
        uint16_t ch0_position_timeout_s;
        uint16_t ch0_zero_timeout_s;
        uint16_t dummy_pos_to;
        uint16_t dummy_joy_to;
        uint16_t dummy_vib_dur;

        if (motor_config_load_all(&ch1_speed, &ch1_current, &ch1_rev,
                                   &ch1_dir, &load_ch0_dir,
                                   &load_ch0_speed, &load_ch0_current,
                                   &ch0_position_timeout_s, &ch0_zero_timeout_s,
                                   &dummy_pos_to, &dummy_joy_to,
                                   &dummy_vib_dur)) {
            /* Flash 有效: 覆盖转盘速度/电流, 保留废针参数 + 超时参数
             * CHG-032: load_ch0_dir 为本命令 CH0 方向的唯一来源, 原样回写 */
        } else {
            /* Flash 无效: 废针用默认值; CH0 方向回退出厂默认 CW
             * (load_all 在 magic 不匹配时已填入 0U, 此处显式赋值以便阅读) */
            ch1_speed    = 3000U;
            ch1_current  = 2000U;
            ch1_rev      = 0U;
            ch1_dir      = 1U;
            load_ch0_dir = 0U;
            ch0_position_timeout_s = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
            ch0_zero_timeout_s     = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
        }

        ret = motor_config_save_all(ch1_speed, ch1_current, ch1_rev,
                                     ch1_dir, load_ch0_dir,
                                     speed, current,
                                     ch0_position_timeout_s, ch0_zero_timeout_s,
                                     dummy_pos_to, dummy_joy_to,
                                     dummy_vib_dur) ? pdPASS : pdFAIL;
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_FLASH_WRITE_FAIL, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x1C 转盘超时配置 (控制, 即时型+Flash持久化) ======== */

/*************************************************************************
*    @brief        转盘超时配置 — 通过上位机在线配置 CH0 定位超时和回零超时
*    @param        id           指令 ID（固定为 0x1C）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区 4 字节：
*                               [0-1] 针盒定位超时: 大端 uint16 (秒, 1-65535)
*                               [2-3] 回零超时: 大端 uint16 (秒, 1-65535)
*    @param        content_len  数据区长度（期望 >= 4）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 设置成功, pdFAIL 参数无效
*    @note         即时型命令：设置成功后立即保存到 Flash。
*                 ZDT CH0 (g_cmd_zdt_rotary), 懒初始化。
*                 保存调用 motor_config_save_all() 保留其他参数不变。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
static BaseType_t cmd_handler_rotary_timeout_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                                   const uint8_t *content, uint8_t content_len,
                                                   uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t   len;
    uint16_t   position_timeout_s;
    uint16_t   zero_timeout_s;
    BaseType_t ret;

    (void)type;

    /* 参数校验: 需要 4 字节 [pos_H][pos_L][zero_H][zero_L] */
    if ((content == NULL) || (content_len < 4U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析定位超时 (大端, 单位秒) */
    position_timeout_s = ((uint16_t)content[0U] << 8U) | (uint16_t)content[1U];
    if ((position_timeout_s < 1U) || (position_timeout_s > 65535U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析回零超时 (大端, 单位秒) */
    zero_timeout_s = ((uint16_t)content[2U] << 8U) | (uint16_t)content[3U];
    if ((zero_timeout_s < 1U) || (zero_timeout_s > 65535U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 懒初始化 ZDT CH0 */
    if (g_zdt_rotary_initialized == 0U) {
        ret = modbus_zdt_init(&g_cmd_zdt_rotary, MODBUS_ZDT_CH0,
                              MODBUS_ZDT_DEFAULT_ADDR);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_UNKNOWN, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        g_zdt_rotary_initialized = 1U;
    }

    /* 设置定位超时 (转换秒→毫秒) */
    ret = modbus_zdt_set_position_timeout(&g_cmd_zdt_rotary,
                                          (uint32_t)position_timeout_s * 1000U);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 设置回零超时 (转换秒→毫秒) */
    ret = modbus_zdt_set_zero_timeout(&g_cmd_zdt_rotary,
                                      (uint32_t)zero_timeout_s * 1000U);
    if (ret != pdPASS) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_BUSY, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 全部成功 → 保存到 Flash (保持其他参数不变, 先加载后覆盖) */
    {
        uint16_t ch1_speed;
        uint16_t ch1_current;
        uint32_t ch1_rev;
        uint16_t ch1_dir;
        uint16_t ch0_dir;
        uint16_t ch0_speed;
        uint16_t ch0_current;
        uint16_t dummy_pos_timeout;
        uint16_t dummy_zero_timeout;
        uint16_t dummy_pos_to;
        uint16_t dummy_joy_to;
        uint16_t dummy_vib_dur;

        if (motor_config_load_all(&ch1_speed, &ch1_current, &ch1_rev,
                                   &ch1_dir, &ch0_dir,
                                   &ch0_speed, &ch0_current,
                                   &dummy_pos_timeout, &dummy_zero_timeout,
                                   &dummy_pos_to, &dummy_joy_to,
                                   &dummy_vib_dur)) {
            /* Flash 有效: 覆盖超时参数, 保留其他参数 */
        } else {
            /* Flash 无效: 其他参数用默认值 */
            ch1_speed   = 3000U;
            ch1_current = 2000U;
            ch1_rev     = 0U;
            ch1_dir     = 1U;
            ch0_dir     = 0U;
            ch0_speed   = 10U;
            ch0_current = 0U;
        }

        ret = motor_config_save_all(ch1_speed, ch1_current, ch1_rev,
                                     ch1_dir, ch0_dir,
                                     ch0_speed, ch0_current,
                                     position_timeout_s, zero_timeout_s,
                                     dummy_pos_to, dummy_joy_to,
                                     dummy_vib_dur) ? pdPASS : pdFAIL;
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_FLASH_WRITE_FAIL, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x1D POS/JOY超时配置 (控制, 即时型, 已持久化: Flash word[6]) ======== */

/*************************************************************************
*    @brief        POS/JOY超时配置 — 通过上位机在线配置定位电机和拨杆电机超时
*    @param        id           指令 ID（固定为 0x1D）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区 4 字节：
*                               [0-1] POS定位电机超时: 大端 uint16 (秒, 1-65535)
*                               [2-3] JOY拨杆电机超时: 大端 uint16 (秒, 1-65535)
*    @param        content_len  数据区长度（期望 >= 4）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 设置成功, pdFAIL 参数无效
*    @note         POS/JOY 超时设置后**立即持久化到 Flash**（word[6]）:
*                  成功设置电机超时后调用 motor_config_save_all() 写回整页参数，
*                  掉电/复位后由 task_motor_ctrl 开机加载恢复。
*                  (旧注释误写"不持久化到 Flash"，2026-10-11 按实现更正，见 Q-16)
*                 操作 g_motor_pos / g_motor_joy (定义在 task_motor_ctrl.c)。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
static BaseType_t cmd_handler_pos_joy_timeout_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                                    const uint8_t *content, uint8_t content_len,
                                                    uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint16_t pos_timeout_s;
    uint16_t joy_timeout_s;

    (void)type;

    /* 参数校验: 需要 4 字节 [pos_H][pos_L][joy_H][joy_L] */
    if ((content == NULL) || (content_len < 4U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析 POS 定位电机超时 (大端, 单位秒) */
    pos_timeout_s = ((uint16_t)content[0U] << 8U) | (uint16_t)content[1U];
    if ((pos_timeout_s < 1U) || (pos_timeout_s > 65535U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析 JOY 拨杆电机超时 (大端, 单位秒) */
    joy_timeout_s = ((uint16_t)content[2U] << 8U) | (uint16_t)content[3U];
    if ((joy_timeout_s < 1U) || (joy_timeout_s > 65535U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 设置 POS 电机超时 (转换秒→毫秒) */
    motor_pos_set_timeout_ms(&g_motor_pos, pos_timeout_s * 1000U);

    /* 设置 JOY 电机超时 (转换秒→毫秒) */
    motor_joy_set_timeout_ms(&g_motor_joy, joy_timeout_s * 1000U);

    /* 全部成功 → 保存到 Flash (保持其他参数不变, 先加载后覆盖) */
    {
        uint16_t ch1_speed;
        uint16_t ch1_current;
        uint32_t ch1_rev;
        uint16_t ch1_dir;
        uint16_t ch0_dir;
        uint16_t ch0_speed;
        uint16_t ch0_current;
        uint16_t ch0_pos_to;
        uint16_t ch0_zero_to;
        uint16_t dummy_load_pos_to;
        uint16_t dummy_load_joy_to;
        uint16_t dummy_vib_dur;

        if (motor_config_load_all(&ch1_speed, &ch1_current, &ch1_rev,
                                   &ch1_dir, &ch0_dir,
                                   &ch0_speed, &ch0_current,
                                   &ch0_pos_to, &ch0_zero_to,
                                   &dummy_load_pos_to, &dummy_load_joy_to,
                                   &dummy_vib_dur)) {
            /* Flash 有效: 覆盖 POS/JOY 超时, 保留其他参数 */
        } else {
            /* Flash 无效: 其他参数用默认值 */
            ch1_speed   = 3000U;
            ch1_current = 2000U;
            ch1_rev     = 0U;
            ch1_dir     = 1U;
            ch0_dir     = 0U;
            ch0_speed   = 10U;
            ch0_current = 0U;
            ch0_pos_to  = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
            ch0_zero_to = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
        }

        if (!motor_config_save_all(ch1_speed, ch1_current, ch1_rev,
                                    ch1_dir, ch0_dir,
                                    ch0_speed, ch0_current,
                                    ch0_pos_to, ch0_zero_to,
                                    pos_timeout_s, joy_timeout_s,
                                    dummy_vib_dur)) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_FLASH_WRITE_FAIL, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
    return pdPASS;
}

/* ======== 0x1E VIB震动时长配置 (控制, 即时型, 持久化) ======== */

/*************************************************************************
*    @brief        VIB震动时长配置 — 通过上位机在线配置震动电机运行时长
*    @param        id           指令 ID（固定为 0x1E）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区 2 字节：
*                               [0-1] 震动时长: 大端 uint16 (毫秒, 10-65534)
*    @param        content_len  数据区长度（期望 >= 2）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 设置成功, pdFAIL 参数无效
*    @note         CHG-031: 单位由"秒"改为"毫秒"，不再做秒→毫秒换算。
*                 上限 65534 而非 65535: 0xFFFF 是 Flash 的"从未写入"哨兵
*                 (见 motor_config.c load_all 的 raw_vib 回退)，用 65535 会无法持久化。
*                 下限 10: duration_ticks = duration_ms / 10，0 tick 被视为"持续运行"。
*                 操作 g_motor_vib (定义在 task_motor_ctrl.c)。
*                 委托给 motor_vib_set_duration() 设置电机 duration_ticks。
*                 成功后将时长写入 Flash (保持其他参数不变, 先加载后覆盖)。
*    @author       Code Agent
*    @date         2026/09/16
**************************************************************************
*/
static BaseType_t cmd_handler_vib_duration_cfg(uint8_t id, uint8_t type, uint8_t seq,
                                                 const uint8_t *content, uint8_t content_len,
                                                 uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint16_t duration_ms;

    (void)type;

    /* 参数校验: 需要 2 字节 [dur_H][dur_L] */
    if ((content == NULL) || (content_len < 2U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 解析震动时长 (大端, 单位毫秒) */
    duration_ms = ((uint16_t)content[0U] << 8U) | (uint16_t)content[1U];
    if ((duration_ms < 10U) || (duration_ms > 65534U)) {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 设置 VIB 电机震动时长 (参数已是毫秒, 直接下发) */
    motor_vib_set_duration(&g_motor_vib, duration_ms);

    /* 全部成功 → 保存到 Flash (保持其他参数不变, 先加载后覆盖) */
    {
        uint16_t ch1_speed;
        uint16_t ch1_current;
        uint32_t ch1_rev;
        uint16_t ch1_dir;
        uint16_t ch0_dir;
        uint16_t ch0_speed;
        uint16_t ch0_current;
        uint16_t ch0_pos_to;
        uint16_t ch0_zero_to;
        uint16_t dummy_pos_to;
        uint16_t dummy_joy_to;
        uint16_t dummy_vib_dur;

        if (motor_config_load_all(&ch1_speed, &ch1_current, &ch1_rev,
                                   &ch1_dir, &ch0_dir,
                                   &ch0_speed, &ch0_current,
                                   &ch0_pos_to, &ch0_zero_to,
                                   &dummy_pos_to, &dummy_joy_to,
                                   &dummy_vib_dur)) {
            /* Flash 有效: 覆盖 VIB 时长, 保留其他参数 */
        } else {
            /* Flash 无效: 其他参数用默认值 */
            ch1_speed   = 3000U;
            ch1_current = 2000U;
            ch1_rev     = 0U;
            ch1_dir     = 1U;
            ch0_dir     = 0U;
            ch0_speed   = 10U;
            ch0_current = 0U;
            ch0_pos_to  = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
            ch0_zero_to = 120U;  /* 原 600U, 2026-11-12 用户裁定方向 C */
        }

        if (!motor_config_save_all(ch1_speed, ch1_current, ch1_rev,
                                    ch1_dir, ch0_dir,
                                    ch0_speed, ch0_current,
                                    ch0_pos_to, ch0_zero_to,
                                    dummy_pos_to, dummy_joy_to,
                                    duration_ms)) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_FLASH_WRITE_FAIL, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    }

    /* 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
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

/* ======== 0x46 打印机纸张状态查询 (查询) ======== */

/*************************************************************************
*    @brief        打印机纸张状态查询处理
*    @param        id           指令 ID（固定为 0x46）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（忽略）
*    @param        content_len  数据区长度（忽略）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 成功
*    @note         调用 printer_check_paper() 读取纸张状态缓存，不发起总线通信。
*                  返回 1 字节: 0x00=缺纸, 0x01=有纸。
*    @author       Antimomy
*    @date         2026/07/08
**************************************************************************
*/
static BaseType_t cmd_handler_printer_query(uint8_t id, uint8_t type, uint8_t seq,
                                             const uint8_t *content, uint8_t content_len,
                                             uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  paper_status;

    (void)type;
    (void)content;
    (void)content_len;

    /* 读取纸张状态：true=有纸, false=缺纸 */
    paper_status = printer_check_paper() ? 0x01U : 0x00U;

    /* 回复完成帧 */
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                               &paper_status, 1U);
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
    uint16_t   times;
    uint16_t   len;
    BaseType_t ret;
    uint8_t    debug_resp[3U];

    (void)type;

    /* 调试子命令：[0x02][比较值高字节][比较值低字节]，范围 0~20000。 */
    if ((content != NULL) && (content_len == 3U) && (content[0U] == 0x02U)) {
        uint16_t ticks = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
        uint16_t duty_x100;

        if (ticks > SERVO_PWM_PERIOD_TICKS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        (void)motor_ctrl_stop_pos();
        ret = servo_pos_set_compare_debug(ticks);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        duty_x100 = (uint16_t)(((uint32_t)ticks * 10000U) / SERVO_PWM_PERIOD_TICKS);
        LOG_INFO("[SERVO-DEBUG] POS PA0 compare=%u us, duty=%u.%02u%%",
                 (unsigned int)ticks,
                 (unsigned int)(duty_x100 / 100U),
                 (unsigned int)(duty_x100 % 100U));

        debug_resp[0U] = 0x02U;
        debug_resp[1U] = (uint8_t)(ticks >> 8);
        debug_resp[2U] = (uint8_t)ticks;
        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                                   debug_resp, sizeof(debug_resp));
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

//    LOG_INFO("[POS-TEST] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 2 字节 [往复次数 uint16 大端] */
    if ((content == NULL) || (content_len < 2U)) {
//        LOG_INFO("[POS-TEST] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    times = ((uint16_t)content[0U] << 8) | (uint16_t)content[1U];
    if (times == 0U) {
//        LOG_INFO("[POS-TEST] FAIL: times=0");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[POS-TEST] calling motor_ctrl_start_pos (times=%u)...", times);

    /* 启动 POS 定位电机往返序列 */
    ret = motor_ctrl_start_pos(id, times);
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
    uint16_t   times;
    uint16_t   len;
    BaseType_t ret;
    uint8_t    debug_resp[3U];

    (void)type;

    /* 调试子命令：[0x02][比较值高字节][比较值低字节]，范围 0~20000。 */
    if ((content != NULL) && (content_len == 3U) && (content[0U] == 0x02U)) {
        uint16_t ticks = ((uint16_t)content[1U] << 8) | (uint16_t)content[2U];
        uint16_t duty_x100;

        if (ticks > SERVO_PWM_PERIOD_TICKS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        (void)motor_ctrl_stop_joy();
        ret = servo_joy_set_compare_debug(ticks);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        duty_x100 = (uint16_t)(((uint32_t)ticks * 10000U) / SERVO_PWM_PERIOD_TICKS);
        LOG_INFO("[SERVO-DEBUG] JOY PA1 compare=%u us, duty=%u.%02u%%",
                 (unsigned int)ticks,
                 (unsigned int)(duty_x100 / 100U),
                 (unsigned int)(duty_x100 % 100U));

        debug_resp[0U] = 0x02U;
        debug_resp[1U] = (uint8_t)(ticks >> 8);
        debug_resp[2U] = (uint8_t)ticks;
        len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq,
                                   debug_resp, sizeof(debug_resp));
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    }

//    LOG_INFO("[JOY-TEST] Handler ENTRY: id=0x%02X, seq=0x%02X, content_len=%u",
//             id, seq, content_len);

    /* 参数校验: 至少需要 2 字节 [往复次数 uint16 大端] */
    if ((content == NULL) || (content_len < 2U)) {
//        LOG_INFO("[JOY-TEST] FAIL: invalid param (content=%p, content_len=%u)",
//                 (void*)content, content_len);
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    times = ((uint16_t)content[0U] << 8) | (uint16_t)content[1U];
    if (times == 0U) {
//        LOG_INFO("[JOY-TEST] FAIL: times=0");
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

//    LOG_INFO("[JOY-TEST] calling motor_ctrl_start_joy (times=%u)...", times);

    /* 启动 JOY 拨杆电机往返序列 */
    ret = motor_ctrl_start_joy(id, seq, times);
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
*    @warning      **单位陷阱 (Q-17)**：本命令(0x52)的时长字段单位是**秒**，
*                  而 0x13 和 0x1E 的时长字段单位是**毫秒**。三者混用会造成
*                  1000 倍的时长偏差（例如同样发 60，本命令=60s，0x1E=60ms）。
*                  是否统一语义需 PM/Arch 裁定，本次不改协议字段语义。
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
        ret = motor_ctrl_stop_vib();
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
    } else if (action == 0x01U) {
        /* 启动震动电机 */
        if (content_len < 2U) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_PARAM, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }

        /* 持续秒数，单位：秒，转换为毫秒 */
        duration_ms = (uint16_t)content[1U] * 1000U;

        ret = motor_ctrl_start_vib(id, duration_ms);
        if (ret != pdPASS) {
            len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                        EXC_INTERNAL_BUSY, NULL, 0U);
            if (len > 0U) { *resp_len = len; }
            return pdFAIL;
        }
        /* 注册异步通知：motor_ctrl 巡检到 DONE 时自动发送 COMPLETE */
        motor_ctrl_set_vib_pending(id, seq);
        /* 异步型: 先回复 ACK */
        len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
        if (len == 0U) { *resp_len = 0U; return pdFAIL; }
        *resp_len = len;
        return pdPASS;
    } else {
        len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                    EXC_INTERNAL_PARAM, NULL, 0U);
        if (len > 0U) { *resp_len = len; }
        return pdFAIL;
    }

    /* 停止/无效动作: 回复 ACK */
    len = frame_build_ack(resp_buf, FRAME_BUF_SIZE, id, seq);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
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
*    @warning      **时长参数当前不生效 (Q-18)**：启动分支解析出的 duration_sec
*                  随即被 (void) 丢弃，固件**不注册任何定时停止**；停止条件依赖
*                  modbus_zdt_poll 的「连续 3 次读到 0 转速」判定，与时长无关。
*                  因此发「老化 60s」实际会一直转到收到 0x53 停止命令或急停。
*                  是否为设计意图（老化由外部停止）需 PM/用户裁定，本次不改行为。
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

        /* CHG-051 §4.4 出口纪律 / B-6 统一收口（2026-11-12）：
         * 本命令自身从不切 PD4，正常情况下这里是无害空调用；但若「还针（0x12）
         * 跑到一半 → IPC 发本命令停止 CH1」，EXTI4 仍停在 PD4，PE4 限位 1
         * 保持降级。还针侧**没有黑块状态机**（blk_state_machine_poll 只在自治
         * 任务里跑），故 CH1 的每个停机出口必须自己回切 —— 本处正是收口点。
         * bsp_exti_switch_to_pe4() 内部自带 g_exti4_owner == 0U 早退，
         * 未进过 PD4 时不会误清真实的 PE4 限位沿，可无条件调用。
         * 顺序按 P3-5 纪律：先回切 PE4，再发停止帧。 */
        bsp_exti_switch_to_pe4();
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
        (void)duration_sec;   /* Q-18: 时长参数被丢弃, 无定时停止, 见函数头 @warning */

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
*                  设备掩码：bit0=转盘电机，bit1=拨杆电机，bit2=废针包裹电机，bit3=打印机循环打印，bit4-7 预留。
*                  CB2 负责：转盘电机 (ZDT CH0)、拨杆电机 (JOY)、废针包裹电机 (ZDT CH1)、打印机循环打印。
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

        /* CHG-051 §4.4 出口纪律 / B-6 统一收口（2026-11-12）：
         * 本命令自身从不切 PD4，正常老化停止时这里是无害空调用；但若「还针（0x12）
         * 跑到一半 → IPC 发本命令停止整机老化」，EXTI4 仍停在 PD4，PE4 限位 1
         * 保持降级。还针侧**没有黑块状态机**（blk_state_machine_poll 只在自治
         * 任务里跑），故 CH1 的每个停机出口必须自己回切 —— 本处正是收口点。
         * 位置口径与 0xF0 急停一致：放在 g_zdt_wrap_initialized 判断**之外**，
         * 因 bsp_exti_switch_to_pe4() 内部自带 g_exti4_owner == 0U 早退，
         * 未进过 PD4 时是无害空调用；放外层可无条件收口，不依赖 CH1 是否初始化。 */
        task_waste_black_monitor_stop();
        bsp_exti_switch_to_pe4();

        /* 停止废针包裹电机（如已初始化） */
        if (g_zdt_wrap_initialized != 0U) {
            (void)modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
//            LOG_INFO("[DEVICE-AGING] ZDT CH1 stopped");
        }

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

        /* CB2 负责：bit0=转盘电机，bit1=拨杆电机，bit2=废针包裹电机，bit3=预留（原打印机循环打印已移除），bit4-7 预留 */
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
            /* 启动拨杆电机老化（往复循环） */
            ret = motor_ctrl_start_joy(id, seq, 65535U);
            if (ret != pdPASS) {
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
//            LOG_INFO("[DEVICE-AGING] JOY aging started");
        } else {
//            LOG_INFO("[DEVICE-AGING] mask bit1 NOT set -> skipping JOY");
        }

        if ((device_mask & 0x04U) != 0U) {
//            LOG_INFO("[DEVICE-AGING] mask bit2 SET -> starting waste wrap motor aging");

            /* 启动废针包裹电机老化（懒初始化） */
            if (g_zdt_wrap_initialized == 0U) {
                ret = modbus_zdt_init(&g_cmd_zdt_wrap, MODBUS_ZDT_CH1,
                                      MODBUS_ZDT_DEFAULT_ADDR);
                if (ret != pdPASS) {
//                    LOG_INFO("[DEVICE-AGING] FAIL: modbus_zdt_init CH1 failed");
                    len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                                EXC_INTERNAL_UNKNOWN, NULL, 0U);
                    if (len > 0U) { *resp_len = len; }
                    return pdFAIL;
                }
                g_zdt_wrap_initialized = 1U;
//                LOG_INFO("[DEVICE-AGING] ZDT CH1 initialized");
            }

            /* 使用当前配置启动废针包裹电机老化（速度/电流/加速度通过 0x1A 预先设置） */
            ret = modbus_zdt_waste_wrap_start(&g_cmd_zdt_wrap);
            if (ret != pdPASS) {
//                LOG_INFO("[DEVICE-AGING] FAIL: modbus_zdt_waste_wrap_start failed");
                len = frame_build_exception(resp_buf, FRAME_BUF_SIZE, id, seq,
                                            EXC_INTERNAL_BUSY, NULL, 0U);
                if (len > 0U) { *resp_len = len; }
                return pdFAIL;
            }
            motor_ctrl_set_zdt1_pending(id, seq);
//            LOG_INFO("[DEVICE-AGING] ZDT CH1 aging started");
        } else {
//            LOG_INFO("[DEVICE-AGING] mask bit2 NOT set -> skipping waste wrap");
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

/* ======== 0x56 老化优雅停止 ======== */

/*************************************************************************
*    @brief        老化优雅停止处理：各电机归位到限位1
*    @param        id           指令 ID（固定为 0x56）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区（无数据区）
*    @param        content_len  数据区长度（期望为 0）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功
*    @note         POS/JOY 制动后归位到限位1，VIB 停止；转盘与出针流程不干预。
*                  该函数仅为固定逻辑，无异步完成帧。
*    @warning      **JOY 归位超时用的是编译期常量 (Q-19)**：下方调用点传
*                  MOTOR_JOY_DEFAULT_TIMEOUT(50000ms)，而非 Flash word[6] 中
*                  0x1D 配置的 JOY 超时值。若现场把 JOY 超时改为 5000ms，
*                  本命令归位仍会等满 50s。修此需改读 g_motor_joy.timeout_ticks
*                  或 Flash 加载值，属运行行为变更，待 PM/Arch 裁定。
*    @author       Antimomy
*    @date         2026/06/11
*    @date         2026-10-11 补充注释块与 Q-19 标注
**************************************************************************
*/
static BaseType_t cmd_handler_aging_stop(uint8_t id, uint8_t type, uint8_t seq,
                                          const uint8_t *content, uint8_t content_len,
                                          uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  result_data[1U];

    (void)type;
    (void)content;
    (void)content_len;

    LOG_INFO("[AGING-STOP] graceful stop: returning motors to limit1...");

    /* POS 制动后回到限位 1 */
    (void)motor_ctrl_brake_pos();
    motor_pos_start_forward(&g_motor_pos);
    LOG_INFO("[AGING-STOP] POS -> LIMIT1");

    /* JOY 制动后回到限位 1 (超时用编译期常量, 不读 Flash, 见函数头 Q-19) */
    (void)motor_ctrl_brake_joy();
    motor_joy_forward_to_limit(&g_motor_joy, MOTOR_JOY_DEFAULT_TIMEOUT);
    LOG_INFO("[AGING-STOP] JOY -> LIMIT1");

    /* VIB 停止 */
    (void)motor_ctrl_stop_vib();
    LOG_INFO("[AGING-STOP] VIB stopped");

    /* 转盘：不干预，等当前 0x10 完成自然停在针盒位 */
    /* 出针流程：不干预，跑完当前轮自然到 COMPLETE */

    /* 回复完成帧 */
    result_data[0] = RESULT_SUCCESS;
    len = frame_build_complete(resp_buf, FRAME_BUF_SIZE, id, seq, result_data, 1U);
    if (len == 0U) { *resp_len = 0U; return pdFAIL; }
    *resp_len = len;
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

    LOG_INFO("[ESTOP] START: stopping all motors...");

    /* 立即停止所有板载直流电机 */
    (void)motor_ctrl_brake_pos();
    (void)motor_ctrl_brake_joy();
    (void)motor_ctrl_stop_vib();
    LOG_INFO("[ESTOP] DC motors: brake POS/JOY, stop VIB done");

    /* ZDT 步进电机紧急停止 */
    LOG_INFO("[ESTOP] ZDT cmd_rotary init=%u state=%u",
             (unsigned int)g_zdt_rotary_initialized,
             (unsigned int)g_cmd_zdt_rotary.state);
    if (g_zdt_rotary_initialized != 0U) {
        (void)modbus_zdt_emergency_stop(&g_cmd_zdt_rotary);
        LOG_INFO("[ESTOP] ZDT cmd_rotary: emergency_stop sent, new state=%u",
                 (unsigned int)g_cmd_zdt_rotary.state);
    }

    LOG_INFO("[ESTOP] ZDT cmd_wrap init=%u state=%u",
             (unsigned int)g_zdt_wrap_initialized,
             (unsigned int)g_cmd_zdt_wrap.state);
    /* CHG-051 §4.4 出口纪律 / B-6 统一收口（2026-11-12）：
     * 还针（0x12）进入点会把 EXTI4 端口源切到 PD4，而还针侧**没有黑块状态机**
     * （blk_state_machine_poll 只在自治任务里跑，且其 g_blk_state 与还针无关），
     * 故还针流程的每一个 CH1 停机出口都必须自己回切 PE4 —— 否则急停后
     * PE4 限位 1 会一直保持降级，要等**下一条 0x12 停止帧**才恢复
     * （安全功能失效窗口，本轮正是补齐该缺口）。
     * 本调用放在 g_zdt_wrap_initialized 判断**之外**：bsp_exti_switch_to_pe4()
     * 内部自带 g_exti4_owner == 0U 早退，未进过 PD4 时是无害空调用，
     * 放在外层可无条件收口，比嵌进 if 内更彻底（不依赖 CH1 是否初始化）。
     * 顺序按 P3-5 纪律：**先回切 PE4，再发急停帧**，与 0x12 停止分支同口径，
     * 便于阅读与审计；对 emergency_stop 本身而言两者实际无先后依赖。 */
    task_waste_black_monitor_stop();
    bsp_exti_switch_to_pe4();
    if (g_zdt_wrap_initialized != 0U) {
        (void)modbus_zdt_emergency_stop(&g_cmd_zdt_wrap);
        LOG_INFO("[ESTOP] ZDT cmd_wrap: emergency_stop sent, new state=%u",
                 (unsigned int)g_cmd_zdt_wrap.state);
    }

    LOG_INFO("[ESTOP] ZDT autonomous state=%u ch=%u",
             (unsigned int)g_autonomous_zdt.state,
             (unsigned int)g_autonomous_zdt.ch);
    (void)modbus_zdt_emergency_stop(&g_autonomous_zdt);
    LOG_INFO("[ESTOP] ZDT autonomous: emergency_stop sent, new state=%u",
             (unsigned int)g_autonomous_zdt.state);

    /* 退出出针流程，切回 IDLE */
    task_autonomous_abort();
    LOG_INFO("[ESTOP] autonomous aborted");

    /* CHG-039 G4-R3（用户裁定「急停就直接让他停了即可，下次重新打印」）：
     * 丢弃仍在打印队列中的作业 —— 被停掉的那一幅作废，不允许急停后
     * 再把残留作业继续打出来。中止标志**不在此处清**：它由下一条打印
     * 命令在自己的入口统一清 0（ownership 见 cmd_wrap_wait_printer_idle /
     * 0x17 入队点），此处清会误伤正在收手的队列打印。 */
    if (g_print_queue != NULL) {
        (void)xQueueReset(g_print_queue);
    }
    LOG_INFO("[ESTOP] pending print jobs discarded");

    /* CHG-039 G4-R3 / P1-2（用户裁定「暂停作废」）：急停后 0x18 的暂停
     * 状态一并作废，否则后续打印会卡在暂停轮询里等 0x19，而 0x19 也走
     * 同一条协议任务，形成不可自愈的阻塞。 */
    printer_pause_set(0U);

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
        /* 使用 ota.h 中统一宏定义的固件版本号 */
        resp_data[0] = CB2_FW_VERSION_MAJOR;
        resp_data[1] = CB2_FW_VERSION_MINOR;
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

/* ======== 0x2A 固件版本查询 (查询, 即时型) ======== */

/*************************************************************************
*    @brief        固件版本查询处理
*    @param        id           指令 ID（固定为 0x2A）
*    @param        type         类型 TP
*    @param        seq          序列号 SS
*    @param        content      数据区：无
*    @param        content_len  数据区长度（期望为 0）
*    @param        resp_buf     回复帧输出缓冲区
*    @param        resp_len     输出：回复帧长度
*    @retval       pdPASS 命令执行成功, pdFAIL 参数无效
*    @note         回复 type=0x03(FRAME_TYPE_COMPLETE)，data=[MAJOR 1B][MINOR 1B][PATCH 1B]
*    @author       Code Agent
*    @date         2026/07/22
**************************************************************************
*/
static BaseType_t cmd_handler_version_query(uint8_t id, uint8_t type, uint8_t seq,
                                             const uint8_t *content, uint8_t content_len,
                                             uint8_t *resp_buf, uint16_t *resp_len)
{
    uint16_t len;
    uint8_t  version_data[3];

    (void)type;
    (void)content;
    (void)content_len;

    /* 组装版本号：MAJOR / MINOR / PATCH 各 1 字节 */
    version_data[0] = (uint8_t)CB2_FW_VERSION_MAJOR;
    version_data[1] = (uint8_t)CB2_FW_VERSION_MINOR;
    version_data[2] = (uint8_t)CB2_FW_VERSION_PATCH;

    /* 构建完成帧 type=0x03, 目标=IPC */
    len = frame_build(resp_buf, FRAME_BUF_SIZE,
                      DEV_ADDR_IPC, id, seq,
                      FRAME_TYPE_COMPLETE,
                      version_data, sizeof(version_data));
    if (len == 0U) {
        *resp_len = 0U;
        return pdFAIL;
    }
    *resp_len = len;
    return pdPASS;
}
