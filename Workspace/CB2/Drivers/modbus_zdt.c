/*************************************************************************
*    @file        modbus_zdt.c
*    @brief       ZDT 步进电机 MODBUS RTU 控制驱动实现
*    @note        通过 RS-485 控制 ZDT 步进电机驱动器。
*                Ch0 (ZDT #1 转盘): Emm 私有协议, 双模式运动
*                普通入口回零采用 PD2；领针/补针专用入口要求 PD1/PD2
*                所有回零采用混合判据：PD1/PD2命中在100ms内配对，或两者消抖电平同时为0；非零盒位定位不变。
*                Ch1 (ZDT #2 废针): CHG-051 §2 起同为 Emm 私有协议 (0xF6/0xFE/0xF3/0xF4)
*                负责:
*                1. Emm 发送/应答/停止 helper (通道参数化, CH0/CH1 共用一份)
*                2. rs485_multi 收发回调注入
*                3. 转盘回零判定与盒位定位 -> Ch0 Emm 帧
*                4. 废针包裹电机启停控制 -> Ch1 Emm 0xF6 速度帧 / 0xFE 停止帧
*                5. 紧急停止
*                6. 状态轮询
*    @author      Antimomy
*    @date        2026/06/03
**************************************************************************
*/

#include "modbus_zdt.h"

#include "adc_current.h"
#include "bsp_exti.h"
#include "modbus_rtu.h"
#include "ring_buffer.h"
#include "rs485_multi.h"
#include "sensor_input.h"
#include "motor_config.h"

#include "bsp_rtt_log.h"

#include <stddef.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

/* ======== 私有常量 ======== */

/* 一次首发 + 最多三次重发；应答超时沿用 EMM 200 ms 超时。 */
#define MODBUS_ZDT_EMM_MAX_RETRIES       3U

/* 领针/补针专用回零模式，不影响普通转盘定位入口。 */
#define MODBUS_ZDT_CH0_HOME_MODE_SENSOR  0U
#define MODBUS_ZDT_CH0_HOME_MODE_DUAL    2U
#define MODBUS_ZDT_HOME_DIAG_DRAIN_LIMIT  4U

/* ---- 转盘脉冲换算编译期自检 (CHG-047 §6.3: 不锁定具体数值, 允许现场标定) ---- */
#define ROTARY_STATIC_ASSERT(cond, tag)  typedef char rotary_assert_##tag[(cond) ? 1 : -1]

/* 1. 满圈闭合是定义性的: P_abs(盒数) == 整圈脉冲 */
ROTARY_STATIC_ASSERT(MODBUS_ZDT_ROTARY_PULSES_ABS(MODBUS_ZDT_BOX_COUNT)
                     == MODBUS_ZDT_ROTARY_PULSES_PER_TABLE_TURN, full_turn_closed);
/* 2. 零点映射为 0 */
ROTARY_STATIC_ASSERT(MODBUS_ZDT_ROTARY_PULSES_ABS(0U) == 0UL, zero_is_zero);
/* 3. 单调性: 相邻两盒脉冲严格递增 (要求 整圈脉冲 >= 盒数) */
ROTARY_STATIC_ASSERT(MODBUS_ZDT_ROTARY_PULSES_ABS(1U)
                     > MODBUS_ZDT_ROTARY_PULSES_ABS(0U), mono_step);
/* 4. 量程合理: 单盒 >= 100 脉冲 (防误改成小数或漏改前导) */
ROTARY_STATIC_ASSERT(MODBUS_ZDT_ROTARY_PULSES_ABS(1U) >= 100UL, plausible_box);

/* ======== 诊断开关 ======== */

/**
 * 废针包裹电机诊断旁路 (与 cmd_dispatch.c 的 WASTE_WRAP_DIAG_BYPASS 联动)
 * 1: 跳过 CH1 的 MODBUS 非阻塞读操作，用于隔离卡死问题
 * 0: 正常模式
 */
#define WASTE_WRAP_DIAG_BYPASS  0  /* 正常模式 */

/* ======== 私有变量 ======== */

/**
 * ZDT CH0 (USART0) 的 MODBUS 主站实例
 * @note 与 ZDT #1 转盘步进电机通信
 */
static modbus_rtu_master_t g_modbus_zdt0;

/**
 * ZDT CH1 (USART1) 的 MODBUS 主站实例
 * @note 与 ZDT #2 废针包裹电机通信
 */
static modbus_rtu_master_t g_modbus_zdt1;

/** RS-485 CH0 互斥锁: 保护 sensor 读电流 与 转盘控制 的并发访问 */
static SemaphoreHandle_t g_rs485_ch0_mutex = NULL;
static volatile uint32_t g_ch0_motion_generation = 0U;
static volatile uint8_t g_ch0_stop_pending = 0U;
static volatile uint8_t g_ch0_stop_failed = 0U;
static modbus_zdt_t *g_ch1_context = NULL;

/**
 * 转盘当前绝对针盒位置全局变量
 * @note 0xFF = 未校准 (需先执行回零到盒 0)
 *       0    = 零位/校准位
 *       1-33 = 针盒 2~34 (内部 0-based, 共 MODBUS_ZDT_BOX_COUNT=34 个盒位)
 *       由 modbus_zdt_poll() 在开环定时到期后回填 (BLK-036)
 *       可通过 modbus_zdt_set_current_box() 外部手动设置
 */
static volatile uint8_t g_ch0_current_box = 0xFFU;

/**
 * 转盘已校准标志
 * @note 0 = 未校准（上电默认）
 *       1 = 已校准（poll 校准分支成功时置位）
 *       在急停或手动停止时清零，表示"曾经完成过零位校准"。
 *       盒位信念 (g_ch0_current_box) 与本校准标志同时失效，见 CHG-044 §7.3。
 */
static uint8_t g_ch0_calibrated = 0U;

static BaseType_t modbus_zdt_ch0_start_prepare(uint32_t *generation);
static BaseType_t modbus_zdt_ch0_start_commit(modbus_zdt_t *zdt,
                                               uint32_t generation);
static uint8_t modbus_zdt_ch0_poll_epoch_check(modbus_zdt_t *zdt);
static void modbus_zdt_ch0_stop_begin(void);
static void modbus_zdt_ch0_stop_end(uint8_t failed);

/*************************************************************************
*    @brief        读取可启动的 CH0 停止代次
*    @param        generation 输出：本次运动应记录的代次
*    @retval       pdPASS 当前没有急停正在执行
*    @retval       pdFAIL 急停窗口内拒绝启动
*    @note         代次与 pending 在 FreeRTOS 临界区内读取。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static BaseType_t modbus_zdt_ch0_start_prepare(uint32_t *generation)
{
    BaseType_t result;

    if (generation == NULL) {
        return pdFAIL;
    }

    taskENTER_CRITICAL();
    if (g_ch0_stop_pending != 0U) {
        result = pdFAIL;
    } else {
        *generation = g_ch0_motion_generation;
        result = pdPASS;
    }
    taskEXIT_CRITICAL();

    return result;
}

/*************************************************************************
*    @brief        原子提交 CH0 启动状态并绑定停止代次
*    @param        zdt 控制实例
*    @param        generation 启动前读取的停止代次
*    @retval       pdPASS 当前代次有效，状态进入 BUSY
*    @retval       pdFAIL 启动期间发生急停，状态进入 FAULT
*    @note         防止急停期间旧启动代码随后又写回 BUSY。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static BaseType_t modbus_zdt_ch0_start_commit(modbus_zdt_t *zdt,
                                               uint32_t generation)
{
    BaseType_t result;

    taskENTER_CRITICAL();
    if ((g_ch0_stop_pending != 0U)
        || (generation != g_ch0_motion_generation)) {
        zdt->ch0_aging_active = 0U;
        zdt->ch0_is_timed = 0U;
        zdt->ch0_need_offset = 0U;
        zdt->ch0_move_steps = 0U;
        zdt->ch0_home_sensor_state = 0U;
        zdt->state = MODBUS_ZDT_FAULT;
        g_ch0_current_box = 0xFFU;
        g_ch0_calibrated = 0U;
        result = pdFAIL;
    } else {
        zdt->ch0_motion_generation = generation;
        zdt->state = MODBUS_ZDT_BUSY;
        result = pdPASS;
    }
    taskEXIT_CRITICAL();

    return result;
}

/*************************************************************************
*    @brief        校验 BUSY CH0 实例的急停代次
*    @param        zdt 正在轮询的控制实例
*    @retval       1 当前运动有效；0 急停仍执行；2 旧运动已取消
*    @note         旧代次只会被取消或置 FAULT，不允许继续到 DONE。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static uint8_t modbus_zdt_ch0_poll_epoch_check(modbus_zdt_t *zdt)
{
    uint8_t result;

    taskENTER_CRITICAL();
    if (g_ch0_stop_pending != 0U) {
        result = 0U;
    } else if (zdt->ch0_motion_generation != g_ch0_motion_generation) {
        zdt->ch0_aging_active = 0U;
        zdt->ch0_is_timed = 0U;
        zdt->ch0_need_offset = 0U;
        zdt->ch0_move_steps = 0U;
        zdt->ch0_home_sensor_state = 0U;
        zdt->state = (g_ch0_stop_failed != 0U)
            ? MODBUS_ZDT_FAULT : MODBUS_ZDT_IDLE;
        g_ch0_current_box = 0xFFU;
        g_ch0_calibrated = 0U;
        result = 2U;
    } else {
        result = 1U;
    }
    taskEXIT_CRITICAL();

    if (result == 2U) {
        LOG_WARN("[ZDT CH0] stale motion generation cancelled; state=%u",
                 (unsigned int)zdt->state);
    }
    return result;
}

/*************************************************************************
*    @brief        在代次仍有效时原子提交 CH0 完成或位置状态
*    @param        zdt 正在轮询的控制实例
*    @param        complete 1=提交 DONE，0=提交目标位置后的定时等待态
*    @param        update_box 1=同时回填盒位
*    @param        box 需要回填的盒号
*    @param        tick 定时等待态的 travel tick
*    @retval       1 状态已提交；0 急停处理中；2 旧代次已取消
*    @note         代次检查和状态/盒位回填在同一临界区，防止急停后迟到写回。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static uint8_t modbus_zdt_ch0_poll_commit(modbus_zdt_t *zdt,
                                          uint8_t complete,
                                          uint8_t update_box,
                                          uint8_t calibrated,
                                          uint8_t box,
                                          TickType_t tick)
{
    uint8_t result;

    taskENTER_CRITICAL();
    if (g_ch0_stop_pending != 0U) {
        result = 0U;
    } else if (zdt->ch0_motion_generation != g_ch0_motion_generation) {
        zdt->ch0_aging_active = 0U;
        zdt->ch0_is_timed = 0U;
        zdt->ch0_need_offset = 0U;
        zdt->ch0_move_steps = 0U;
        zdt->ch0_home_sensor_state = 0U;
        zdt->state = (g_ch0_stop_failed != 0U)
            ? MODBUS_ZDT_FAULT : MODBUS_ZDT_IDLE;
        g_ch0_current_box = 0xFFU;
        g_ch0_calibrated = 0U;
        result = 2U;
    } else {
        if (update_box != 0U) {
            zdt->current_box = box;
            g_ch0_current_box = box;
        }
        if (calibrated != 0U) {
            g_ch0_calibrated = 1U;
        }
        if (complete != 0U) {
            zdt->ch0_aging_active = 0U;
            zdt->ch0_is_timed = 0U;
            zdt->ch0_need_offset = 0U;
            zdt->ch0_move_steps = 0U;
            zdt->state = MODBUS_ZDT_DONE;
        } else {
            zdt->ch0_move_steps = 0U;
            zdt->travel_time_ms = tick;
            zdt->ch0_is_timed = 1U;
        }
        result = 1U;
    }
    taskEXIT_CRITICAL();

    if (result == 2U) {
        LOG_WARN("[ZDT CH0] stale motion generation rejected at state commit");
    }
    return result;
}

/*************************************************************************
*    @brief        开始使旧 CH0 运动代次失效
*    @param        None
*    @retval       None
*    @note         停止帧前在同一临界区置 pending 并递增运动代次。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static void modbus_zdt_ch0_stop_begin(void)
{
    taskENTER_CRITICAL();
    if (g_ch0_stop_pending == 0U) {
        g_ch0_stop_failed = 0U;
    }
    if (g_ch0_stop_pending < 0xFFU) {
        g_ch0_stop_pending++;
    }
    g_ch0_motion_generation++;
    taskEXIT_CRITICAL();
}

/*************************************************************************
*    @brief        完成 CH0 停止事务并释放 poll pending 门控
*    @param        failed 1=停止 ACK 未确认，0=ACK 已确认
*    @retval       None
*    @note         多个并发停止事务均结束后才允许 poll 继续。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static void modbus_zdt_ch0_stop_end(uint8_t failed)
{
    taskENTER_CRITICAL();
    if (failed != 0U) {
        g_ch0_stop_failed = 1U;
    }
    if (g_ch0_stop_pending > 0U) {
        g_ch0_stop_pending--;
    }
    taskEXIT_CRITICAL();
}

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        ZDT CH0 RS-485 发送回调 (匹配 modbus_rtu_send_fn_t)
*    @param        data  待发送数据指针
*    @param        len   数据长度
*    @retval       实际发送字节数
*    @note         封装 rs485_send(RS485_CH0, ...)
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static int zdt_ch0_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        ZDT CH0 RS-485 接收回调 (匹配 modbus_rtu_recv_fn_t)
*    @param        buf        接收缓冲区
*    @param        max_len    最大接收字节数
*    @param        timeout_ms 超时时间 (ms)
*    @retval       实际接收字节数
*    @note         封装 rs485_recv(RS485_CH0, ...)
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static int zdt_ch0_recv(uint8_t *buf, uint16_t max_len, uint32_t timeout_ms);

/*************************************************************************
*    @brief        ZDT CH1 RS-485 发送回调 (匹配 modbus_rtu_send_fn_t)
*    @param        data  待发送数据指针
*    @param        len   数据长度
*    @retval       实际发送字节数
*    @note         封装 rs485_send(RS485_CH1, ...)
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static int zdt_ch1_send(const uint8_t *data, uint16_t len);

/*************************************************************************
*    @brief        ZDT CH1 RS-485 接收回调 (匹配 modbus_rtu_recv_fn_t)
*    @param        buf        接收缓冲区
*    @param        max_len    最大接收字节数
*    @param        timeout_ms 超时时间 (ms)
*    @retval       实际接收字节数
*    @note         封装 rs485_recv(RS485_CH1, ...)
*    @author       Antimomy
*    @date         2026/05/31
**************************************************************************
*/
static int zdt_ch1_recv(uint8_t *buf, uint16_t max_len, uint32_t timeout_ms);

/*************************************************************************
*    @brief        Emm 清空接收缓冲区 (通道参数化)
*    @param        ch  目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @retval       None
*    @note         发送新命令前清空 UART 缓冲区中的残余数据。
*                 内部按 ch 选择 zdt_ch0_recv() / zdt_ch1_recv()。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_flush_rx() 参数化, CH0 行为不变
**************************************************************************
*/
static void emm_ch_flush_rx(modbus_zdt_ch_t ch);

/*************************************************************************
*    @brief        Emm 等待应答帧 (通道参数化)
*    @param        ch    目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        addr  从站地址
*    @param        func  功能码
*    @retval       true  收到有效应答
*    @retval       false 超时或数据无效
*    @note         轮询等待 [Addr][Func][0x02][0x6B] 应答帧。
*                 超时时间由 MODBUS_ZDT_EMM_ACK_TIMEOUT_MS 控制。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_wait_ack() 参数化, CH0 行为不变
**************************************************************************
*/
static uint8_t emm_ch_wait_ack(modbus_zdt_ch_t ch, uint8_t addr, uint8_t func);

/*************************************************************************
*    @brief        Emm 发送命令并等待应答 (通道参数化)
*    @param        ch    目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        cmd   命令帧数据
*    @param        len   命令帧长度
*    @param        addr  从站地址
*    @param        func  功能码
*    @param        ch0_lock_held  CH0互斥是否已由调用方持有
*    @retval       true  发送成功且收到有效应答
*    @retval       false 发送失败或应答超时
*    @note         组合发送、延迟、等待应答三步。
*                 CH0 默认持 g_rs485_ch0_mutex；停止重试可传已持锁状态避免递归锁，
*                 CH1 无互斥量 (CHG-051 §2.5 A-7 本轮不做),
 *                 由 CH1 控制实例的 modbus_busy 标志只读门控采样并发。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_send_and_check() 参数化
**************************************************************************
*/
static uint8_t emm_ch_send_and_check(modbus_zdt_ch_t ch, const uint8_t *cmd,
                                    uint16_t len, uint8_t addr, uint8_t func,
                                    uint8_t enforce_generation,
                                    uint32_t generation,
                                    uint32_t *edge_baseline);

/*************************************************************************
*    @brief        Emm 发送速度模式命令 (通道参数化)
*    @param        ch         目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        addr       从站地址
*    @param        dir        方向 (0=CW, 非0=CCW)
*    @param        speed_rpm  速度 (RPM)
*    @param        acc        加速度档位 (0-255)
*    @param        sync_flag  同步标志 (0x00=立即, 0x01=缓存)
*    @retval       true  发送成功且收到应答
*    @retval       false 通信失败
*    @note         帧格式: [Addr][0xF6][Dir][SpeedHi][SpeedLo][Acc][Sync][0x6B]
*                 注意 speed_rpm 是 RPM, 不是 0.1RPM (CHG-051 §2.3)。
*                 CH1 发送失败 (zdt_ch1_send 返回 -1) 会直接返回 false (契约 C-3)。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_send_speed() 参数化
**************************************************************************
*/
static uint8_t emm_ch_send_speed(modbus_zdt_ch_t ch, uint8_t addr, uint8_t dir,
                                uint16_t speed_rpm, uint8_t acc,
                                 uint8_t sync_flag, uint32_t generation,
                                 uint32_t *edge_baseline);
static uint8_t emm_ch_send_home_speed(uint8_t addr, uint8_t dir,
                                      uint16_t speed_rpm, uint8_t acc,
                                      uint8_t sync_flag,
                                      uint32_t generation);
static void modbus_zdt_home_diag_drain(void);

/*************************************************************************
*    @brief        Emm 发送停止帧并等待 ACK (通道参数化)
*    @param        ch         目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        addr       从站地址
*    @param        sync_flag  同步标志 (0x00=立即, 0x01=缓存)
*    @retval       pdPASS 收到有效 ACK
*    @retval       pdFAIL 发送失败或 ACK 超时
*    @note         停止帧格式 [Addr][0xFE][0x98][Sync][0x6B]；最多重发 3 次。
*                 CH0 使用互斥量，CH1 不加互斥 (A-7 本轮不做)。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static BaseType_t emm_ch_send_stop_with_retry(modbus_zdt_ch_t ch, uint8_t addr,
                                               uint8_t sync_flag);

/*************************************************************************
*    @brief        单向盒数 (沿 zdt->dir 方向从 from 到 to 需经过的盒位数)
*    @param        from_box  起始盒号 (内部 0-based, 0=零位)
*    @param        to_box    目标盒号 (内部 0-based, 0=零位)
*    @retval       0..(MODBUS_ZDT_BOX_COUNT-1); 0 表示目标即当前盒
*    @note         仅用于日志/诊断与最坏行程统计, 不参与脉冲换算
*                 (脉冲必须由 rotary_boxes_to_pulses() 按绝对映射计算)。
*                 定义域 [0, 33], 中间量最大 34+33=67, uint8_t 不溢出。
*    @author       Antimomy
*    @date         2026/11/11
**************************************************************************
*/
static uint8_t rotary_forward_steps(uint8_t from_box, uint8_t to_box);

/*************************************************************************
*    @brief        盒号对 -> 相对电机脉冲数 (绝对映射相减, 零漂移)
*    @param        from_box  起始盒号 (内部 0-based, 0=零位)
*    @param        to_box    目标盒号 (内部 0-based, 0=零位)
*    @retval       相对脉冲数 = P_abs(to_box) - P_abs(from_box)
*    @note         入参是"盒号对", 不是 Δk。必须用两个绝对值的差,
*                 禁止改成 (Δk×P+N/2)/N 的增量式 (BLK-025: 逐盒走每圈 +2 脉冲)。
*                 调用方须保证 from_box != to_box (结果非 0),
*                 modbus_zdt_rotary_position() 会拒绝 pulses == 0。
*    @author       Antimomy
*    @date         2026/11/11
**************************************************************************
*/

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 ZDT MODBUS 控制实例
**************************************************************************
*/
BaseType_t modbus_zdt_init(modbus_zdt_t *zdt, modbus_zdt_ch_t ch,
                           uint8_t slave_addr)
{
    modbus_rtu_master_t *modbus_ctx;
    modbus_rtu_send_fn_t send_fn;
    modbus_rtu_recv_fn_t recv_fn;

    if (zdt == NULL) {
        return pdFAIL;
    }
    if ((ch != MODBUS_ZDT_CH0) && (ch != MODBUS_ZDT_CH1)) {
        return pdFAIL;
    }
    if ((slave_addr == 0U) || (slave_addr > 247U)) {
        return pdFAIL;
    }

    /* 选择通道对应的 MODBUS 主站实例和收发回调 */
    if (ch == MODBUS_ZDT_CH0) {
        modbus_ctx = &g_modbus_zdt0;
        send_fn    = zdt_ch0_send;
        recv_fn    = zdt_ch0_recv;
    } else {
        modbus_ctx = &g_modbus_zdt1;
        send_fn    = zdt_ch1_send;
        recv_fn    = zdt_ch1_recv;
    }

    if (modbus_rtu_master_init(modbus_ctx, slave_addr,
            send_fn, recv_fn,
            MODBUS_ZDT_TIMEOUT_MS, MODBUS_ZDT_RETRY_COUNT) < 0) {
        return pdFAIL;
    }

    /* CH0: 创建 RS-485 互斥锁 (仅首次) */
    if (ch == MODBUS_ZDT_CH0 && g_rs485_ch0_mutex == NULL) {
        g_rs485_ch0_mutex = xSemaphoreCreateMutex();
        if (g_rs485_ch0_mutex == NULL) {
            return pdFAIL;
        }
    }

    zdt->ch          = (uint8_t)ch;
    zdt->slave_addr  = slave_addr;
    zdt->state       = MODBUS_ZDT_IDLE;
    zdt->current_box = 0U;
    zdt->target_box       = 0U;
    if (ch == MODBUS_ZDT_CH0) {
        taskENTER_CRITICAL();
        zdt->ch0_motion_generation = g_ch0_motion_generation;
        taskEXIT_CRITICAL();
    } else {
        g_ch1_context = zdt;
    }

    /* 按通道设置不同的默认参数 */
    if (ch == MODBUS_ZDT_CH0) {
        /* Ch0 转盘: Emm 私有协议速度模式, speed=RPM, accel=档位(0-255) */
        zdt->speed_hz          = MODBUS_ZDT_EMM_DEFAULT_SPEED;  /* 100 RPM */
        zdt->max_current_ma    = 0U;
        zdt->phase_current_ma  = 0U;       /* 实际相电流, 待 poll/read 更新 */
        zdt->accel             = MODBUS_ZDT_EMM_DEFAULT_ACCEL;  /* 100 档 */
        zdt->travel_time_ms    = 0U;
        zdt->poll_count        = 0U;
        zdt->move_pulses       = 0U;
        zdt->move_direction    = MODBUS_ZDT_DIR_CW;
        zdt->dir               = MODBUS_ZDT_ROTARY_DIR_FLIP(MODBUS_ZDT_ROTARY_STEP_DIR);  /* CHG-042 */
        zdt->ch0_target_box   = 0U;
        zdt->ch0_box_count    = 0U;
        zdt->ch0_zero_found   = 0U;
        zdt->ch0_move_steps   = 0U;
        zdt->ch0_edge_count   = 0U;
        zdt->ch0_prev_box_det = 0U;
        zdt->ch0_is_timed     = 0U;
        zdt->ch0_home_sensor_state = 0U;
        zdt->ch0_enabled      = 0U;    /* 初始未使能 */
        zdt->ch0_aging_active = 0U;
        zdt->ch0_timeout_reason = MODBUS_ZDT_TIMEOUT_REASON_NONE;
        zdt->position_timeout_ms = MODBUS_ZDT_ROTARY_POSITION_TIMEOUT_MS;
        zdt->zero_timeout_ms     = MODBUS_ZDT_ROTARY_ZERO_TIMEOUT_MS;
    } else {
        /* Ch1 废针包裹: 速度模式 (0x10), speed 为 0.1RPM */
        zdt->speed_hz         = 3000U;    /* 3000 x 0.1 = 300.0 RPM */
        zdt->max_current_ma   = 2000U;    /* 2000 mA 力矩限制 */
        zdt->phase_current_ma = 0U;       /* 实际相电流, 待 poll 更新 */
        zdt->accel            = MODBUS_ZDT_DEFAULT_ACCEL;      /* 1000 RPM/s */
        zdt->travel_time_ms   = 0U;
        zdt->poll_count       = 0U;
        zdt->move_pulses      = 0U;
        zdt->move_direction   = MODBUS_ZDT_DIR_CW;
        zdt->dir              = MODBUS_ZDT_WASTE_WRAP_DIR;
    }
    zdt->waste_wrap_pulses   = 800U;

    /* 从 Flash 加载参数覆盖编译期默认值 */
    {
        uint16_t load_ch1_speed;
        uint16_t load_ch1_current;
        uint32_t load_ch1_rev;
        uint16_t load_ch1_dir;
        uint16_t load_ch0_dir;
        uint16_t load_ch0_speed;
        uint16_t load_ch0_current;
        uint16_t load_ch0_position_timeout_s;
        uint16_t load_ch0_zero_timeout_s;
        uint16_t load_pos_timeout_s;
        uint16_t load_joy_timeout_s;
        uint16_t load_vib_duration_ms;   /* 本处仅作 load_all 出参占位, 单位毫秒 (CHG-031) */

        if (motor_config_load_all(&load_ch1_speed, &load_ch1_current, &load_ch1_rev,
                                   &load_ch1_dir, &load_ch0_dir,
                                   &load_ch0_speed, &load_ch0_current,
                                   &load_ch0_position_timeout_s, &load_ch0_zero_timeout_s,
                                   &load_pos_timeout_s, &load_joy_timeout_s,
                                   &load_vib_duration_ms)) {
            if (ch == MODBUS_ZDT_CH0) {
                zdt->dir                = MODBUS_ZDT_ROTARY_DIR_FLIP(load_ch0_dir);  /* CHG-042: Flash 有效老设备同样反转 */
                zdt->speed_hz           = load_ch0_speed;
                zdt->max_current_ma     = load_ch0_current;
                /* CHG-048 T-C-4: CH0 两个超时字段刻意不读 Flash, 开机值只由固件宏决定;
                 * 0x1C 运行期 setter 仍当场改字段并立即生效, 只是重启后回到宏值 */
            } else {
                zdt->dir           = load_ch1_dir;
                zdt->speed_hz      = load_ch1_speed;
                zdt->max_current_ma = load_ch1_current;
            }
            LOG_INFO("[ZDT] init: loaded config from Flash, ch=%u dir=%u speed=%u current=%u",
                     (unsigned int)ch, (unsigned int)zdt->dir, (unsigned int)zdt->speed_hz,
                     (unsigned int)zdt->max_current_ma);
        } else {
            LOG_INFO("[ZDT] init: no valid Flash config, using defaults");
        }

        /* CHG-048 T-C-4: 两个 CH0 超时出参只维持 load_all 签名, 值不参与决策;
         * 显式 (void) 标记为刻意丢弃, 避免 set-but-never-used 告警 */
        (void)load_ch0_position_timeout_s;
        (void)load_ch0_zero_timeout_s;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        转盘旋转至指定针盒编号 (双模式: 回零走速度模式, 定位走位置模式)
*    @param        zdt          ZDT 控制实例指针
*    @param        target_box   目标针盒编号 (0-33, 0=零位)
*    @param        offset_mode  偏移模式 (OFFSET_MODE_NORMAL 或 OFFSET_MODE_NEEDLE)
*    @param        dual_sensor_home  历史兼容参数；所有零位请求均使用双传感器判据
*    @retval       pdPASS  命令发送成功, 电机开始旋转
*    @retval       pdFAIL  参数无效 / 电机忙 / 未校准 / 发帧失败
*    @note         target_box == 0 时使用速度模式回零，所有入口使用混合判据：PD1/PD2
*                 任意顺序传感器命中在100ms内配对，或两者消抖原始电平均为0；单独PD2不完成回零。
*                 target_box != 0 时保留现有普通针盒定位判据与流程。
*                 方向唯一来源为 zdt->dir (CHG-046, 已含整机取反, 不得再套 FLIP)。
*                 首次使用必须先回零到盒 0 建立零点。
*                 到达针盒后由 poll() 的两段式处理应用偏移角度。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/06/11 CHG-028: 增加 offset_mode 参数支持偏移角度
*    @date         2026/11/11 CHG-046: 改为单向模型, 删除双向最短路径选路,
*                  方向来源统一为 zdt->dir (G0 裁定「1 a 2 统一」)
*    @date         2026/11/13 CHG-054: 增加领针/补针双传感器回零入口
**************************************************************************
*/
static BaseType_t modbus_zdt_rotary_goto_internal(
    modbus_zdt_t *zdt, uint8_t target_box,
    modbus_zdt_offset_mode_t offset_mode, uint8_t dual_sensor_home)
{
    uint16_t dir;
    uint8_t steps;
    uint8_t send_ok;
    uint32_t motion_generation;
    TickType_t now;

    if (zdt == NULL) {
        return pdFAIL;
    }
    /* 所有零位请求统一使用双沿配对或双传感器同时低电平判据。 */
    if (target_box == 0U) {
        dual_sensor_home = 1U;
    }
    if (target_box >= MODBUS_ZDT_BOX_COUNT) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        return pdFAIL;
    }
    if (modbus_zdt_ch0_start_prepare(&motion_generation) != pdPASS) {
        return pdFAIL;
    }

    if ((dual_sensor_home != 0U) && (zdt->state == MODBUS_ZDT_BUSY)) {
        return pdFAIL;
    }

    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    /* ---- 未校准状态：只接受回零 ---- */
    if ((g_ch0_current_box == 0xFFU) && (target_box != 0U)) {
        return pdFAIL;  /* 必须先 rotary_goto(0) 校准 */
    }

    /* ---- 已在目标位置：短路，不发帧 (CHG-047 §5.4: 绝对映射下此处必为 0 脉冲) ---- */
    if ((target_box != 0U)
        && (dual_sensor_home == 0U)
        && (g_ch0_current_box != 0xFFU)
        && (target_box == g_ch0_current_box)) {
        taskENTER_CRITICAL();
        if ((g_ch0_stop_pending != 0U)
            || (motion_generation != g_ch0_motion_generation)) {
            zdt->state = MODBUS_ZDT_FAULT;
            g_ch0_current_box = 0xFFU;
            g_ch0_calibrated = 0U;
            taskEXIT_CRITICAL();
            return pdFAIL;
        }
        zdt->ch0_motion_generation = motion_generation;
        zdt->state = MODBUS_ZDT_DONE;
        taskEXIT_CRITICAL();
        return pdPASS;
    }

    /* 方向唯一来源 = zdt->dir（已含 CHG-042 整机取反，此处不得再套 FLIP） */
    dir = zdt->dir;

    if (target_box == 0U) {
        /* ======== 回零分支: 速度模式，停止判据由入口模式决定 ======== */
        LOG_INFO("[ZDT HOME] START: dir=%u speed=%u timeout=%ums",
                 (unsigned int)dir, (unsigned int)zdt->speed_hz,
                 (unsigned int)zdt->zero_timeout_ms);

        zdt->ch0_target_box   = 0U;
        zdt->ch0_move_steps   = 0U;   /* 0 = 回零模式标志，poll() 按模式判定 */
        zdt->ch0_is_timed     = (dual_sensor_home != 0U)
            ? MODBUS_ZDT_CH0_HOME_MODE_DUAL
            : MODBUS_ZDT_CH0_HOME_MODE_SENSOR;
        zdt->ch0_home_sensor_state = 0U;
        zdt->move_direction   = dir;
        zdt->ch0_offset_mode  = (uint8_t)offset_mode;
        zdt->ch0_need_offset  = 0U;   /* 回零校准不偏移 */

        if (dual_sensor_home == 0U) {
            bsp_exti_box_zero_event_clear();
        }
        /* 专用发送路径在取得RS-485锁后、TX紧前启用下降沿诊断，避免锁等待进入诊断区间。 */
        if (dual_sensor_home != 0U) {
            send_ok = emm_ch_send_home_speed(zdt->slave_addr, dir,
                zdt->speed_hz, (uint8_t)zdt->accel,
                MODBUS_ZDT_EMM_SYNC_IMMEDIATE, motion_generation);
        } else {
            send_ok = emm_ch_send_speed(MODBUS_ZDT_CH0, zdt->slave_addr, dir,
                zdt->speed_hz, (uint8_t)zdt->accel,
                MODBUS_ZDT_EMM_SYNC_IMMEDIATE, motion_generation, NULL);
        }
        if (send_ok == 0U) {
            if (dual_sensor_home != 0U) {
                LOG_WARN("[ZDT HOME DIAG] start command failed before home detection");
            }
            bsp_exti_box_home_pair_disarm();
            zdt->ch0_is_timed = MODBUS_ZDT_CH0_HOME_MODE_SENSOR;
            zdt->ch0_home_sensor_state = 0U;
            zdt->state = MODBUS_ZDT_FAULT;
            return pdFAIL;
        }

        zdt->poll_count = 0U;
        now = xTaskGetTickCount();
        /* 回零无估算行程；由双沿配对或双传感器同时低电平确认。 */
        zdt->travel_time_ms     = now + pdMS_TO_TICKS(zdt->zero_timeout_ms);
        zdt->ch0_deadline_tick  = now + pdMS_TO_TICKS(zdt->zero_timeout_ms);
        zdt->ch0_timeout_reason = MODBUS_ZDT_TIMEOUT_REASON_ZERO;
        return modbus_zdt_ch0_start_commit(zdt, motion_generation);
    }

    /* ======== 定位分支: 位置模式 0xFD, 绝对映射脉冲, 驱动器自行停止 ======== */
    steps = rotary_forward_steps(g_ch0_current_box, target_box);

    zdt->ch0_target_box   = target_box;
    zdt->ch0_offset_mode  = (uint8_t)offset_mode;
    zdt->ch0_timeout_reason = MODBUS_ZDT_TIMEOUT_REASON_POSITION;
    zdt->poll_count       = 0U;

    LOG_INFO("[ZDT CH0] GOTO: cur=%u target=%u steps=%u pulses=%lu dir=%u",
             (unsigned int)g_ch0_current_box, (unsigned int)target_box,
             (unsigned int)steps, 0UL, (unsigned int)dir);

    /* 复用既有位置模式通道: 内部负责发帧、ch0_is_timed/travel_time_ms、BUSY,
     * 并会把 ch0_move_steps / ch0_need_offset 清零 (该通道默认是"相对脉冲、
     * 不建立盒号信念"的运动)。盒位定位是两个例外, 必须在调用**成功之后**
     * 重新置位, 否则 poll() 的 DONE 分支不会回填 g_ch0_current_box。 */
    if (!emm_ch_send_speed(MODBUS_ZDT_CH0, zdt->slave_addr, (uint8_t)dir,
                           zdt->speed_hz, (uint8_t)zdt->accel,
                           MODBUS_ZDT_EMM_SYNC_IMMEDIATE, motion_generation,
                           &zdt->ch0_edge_count)) {
        zdt->state = MODBUS_ZDT_FAULT;
        return pdFAIL;
    }

    zdt->ch0_move_steps = steps;
    zdt->ch0_is_timed = 0U;
    zdt->ch0_deadline_tick = xTaskGetTickCount()
        + pdMS_TO_TICKS(zdt->position_timeout_ms);
    zdt->ch0_timeout_reason = MODBUS_ZDT_TIMEOUT_REASON_POSITION;
    zdt->move_direction = dir;
    zdt->ch0_need_offset = 1U;
    return modbus_zdt_ch0_start_commit(zdt, motion_generation);
}

/*************************************************************************
*    @brief        转盘旋转至指定针盒编号（普通定位/回零入口）
*    @param        zdt          ZDT 控制实例指针
*    @param        target_box   目标针盒编号
*    @param        offset_mode  偏移模式
*    @retval       pdPASS 命令已启动或目标已完成
*    @retval       pdFAIL 参数无效、电机忙或命令发送失败
*    @note         非零定位保持既有行为；target_box=0 时由PD1/PD2双沿100ms内配对，
*                 或两路消抖原始电平均为0确认回零。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_goto(modbus_zdt_t *zdt, uint8_t target_box,
                                  modbus_zdt_offset_mode_t offset_mode)
{
    return modbus_zdt_rotary_goto_internal(zdt, target_box, offset_mode, 0U);
}

/*************************************************************************
*    @brief        双传感器回零兼容入口
*    @param        zdt          ZDT 控制实例指针
*    @param        offset_mode  偏移模式
*    @retval       pdPASS 命令已启动或两个传感器已确认零位
*    @retval       pdFAIL 参数无效、电机忙或命令发送失败
*    @note         普通target_box=0入口也采用相同双传感器判据；非零针盒定位不受影响。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_goto_dual_sensor_home(
    modbus_zdt_t *zdt, modbus_zdt_offset_mode_t offset_mode)
{
    return modbus_zdt_rotary_goto_internal(zdt, 0U, offset_mode, 1U);
}

/*************************************************************************
*    @brief        Emm CH0 发送位置模式命令 (私有)
*    @note         帧格式 (13B): [Addr][0xFD][Dir][SpeedH][SpeedL][Acc]
*                                [Pulse3][Pulse2][Pulse1][Pulse0][Mode][Sync][0x6B]
*                 脉冲/转 = 3200 (1.8°步进, 16细分)
**************************************************************************
*/
static uint8_t emm_ch0_send_position(uint8_t addr, uint8_t dir,
                                      uint32_t pulses, uint16_t speed_rpm,
                                      uint8_t acc, uint8_t mode,
                                      uint8_t sync_flag,
                                      uint32_t generation)
{
    uint8_t cmd[13];

    cmd[0]  = addr;
    cmd[1]  = MODBUS_ZDT_EMM_FUNC_POS;
    cmd[2]  = (dir != 0U) ? 1U : 0U;
    cmd[3]  = (uint8_t)((speed_rpm >> 8) & 0xFFU);
    cmd[4]  = (uint8_t)(speed_rpm & 0xFFU);
    cmd[5]  = acc;
    cmd[6]  = (uint8_t)((pulses >> 24) & 0xFFU);
    cmd[7]  = (uint8_t)((pulses >> 16) & 0xFFU);
    cmd[8]  = (uint8_t)((pulses >> 8) & 0xFFU);
    cmd[9]  = (uint8_t)(pulses & 0xFFU);
    cmd[10] = mode;
    cmd[11] = sync_flag;
    cmd[12] = MODBUS_ZDT_EMM_TAIL_BYTE;

    return emm_ch_send_and_check(MODBUS_ZDT_CH0, cmd, (uint16_t)sizeof(cmd),
                                 addr, MODBUS_ZDT_EMM_FUNC_POS, 1U, generation,
                                 NULL);
}

/*************************************************************************
*    @brief        转盘相对位置移动 (Emm 位置模式, CH0 专用)
*    @note         驱动器内部闭环自动定位完成, 无需外部传感器。
*                 脉冲/转 = 3200 (1.8°步进电机, 16细分)。
*                 根据实测，ZDT 闭环步进电机必须先使能才能响应位置命令。
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_position(modbus_zdt_t *zdt, uint16_t dir,
                                       uint32_t pulses, uint16_t speed_rpm)
{
    uint32_t motion_generation;

    if (zdt == NULL) {
        LOG_ERROR("[ZDT] rotary_position: zdt=NULL");
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        LOG_ERROR("[ZDT] rotary_position: bad ch=%u", (unsigned int)zdt->ch);
        return pdFAIL;
    }
    if (modbus_zdt_ch0_start_prepare(&motion_generation) != pdPASS) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        LOG_WARN("[ZDT] rotary_position: BUSY, reject");
        return pdFAIL;
    }
    if (pulses == 0UL || pulses > 0xFFFFFFFFUL) {
        LOG_ERROR("[ZDT] rotary_position: bad pulses=%lu", (unsigned long)pulses);
        return pdFAIL;
    }
    if (speed_rpm < 1U || speed_rpm > 3000U) {
        LOG_ERROR("[ZDT] rotary_position: bad speed=%u", (unsigned int)speed_rpm);
        return pdFAIL;
    }

    /* 复位上一次运动遗留的盒位标志: 本函数是"相对脉冲"运动通道, 调用方
     * (领针 / 自治 / 0x10 2B) 并不建立盒号信念, 只有 rotary_goto() 在调用
     * 成功后重新置位 ch0_move_steps / ch0_need_offset (BLK-036 §8.2/§8.6)。
     * 若不在此清零, emergency_stop 后的一次相对运动会用陈旧盒号回填
     * g_ch0_current_box, 把 §7.3 的"打断即置 0xFF"重新复活成错误信念。 */
    zdt->ch0_move_steps  = 0U;
    zdt->ch0_need_offset = 0U;

    if (!emm_ch0_send_position(zdt->slave_addr, (uint8_t)(dir != 0U ? 1U : 0U),
                                pulses, speed_rpm, (uint8_t)zdt->accel,
                                0x00U,  /* 相对上一目标位置运动 */
                                MODBUS_ZDT_EMM_SYNC_IMMEDIATE,
                                motion_generation)) {
        LOG_ERROR("[ZDT] rotary_position: emm_ch0_send_position failed (pulses=%lu speed=%u)",
                  (unsigned long)pulses, (unsigned int)speed_rpm);
        zdt->state = MODBUS_ZDT_FAULT;
        return pdFAIL;
    }

    /* 驱动器闭环自动定位，按脉冲数和转速估算完成时间 + 500ms 余量 */
    zdt->ch0_is_timed = 1U;
    zdt->travel_time_ms = xTaskGetTickCount()
        + pdMS_TO_TICKS((uint32_t)((pulses * 60000UL) / ((uint32_t)speed_rpm * 3200UL)) + 500UL);
    /* FAULT 时限必须独立于 DONE 时限 (CHG-044 §8.3)，否则定时分支先 DONE 后
     * 永远判不到超时。所有调用方 (rotary_goto / 领针 / 自治 / 偏移) 共用此设置。 */
    zdt->ch0_deadline_tick = xTaskGetTickCount()
        + pdMS_TO_TICKS(zdt->position_timeout_ms);
    zdt->move_direction = dir;
    return modbus_zdt_ch0_start_commit(zdt, motion_generation);
}

/*************************************************************************
*    @brief        废针包裹电机启动 (Ch1 速度模式 0x10)
*    @warning      ⚠️ 操作 g_modbus_zdt1 全局上下文。
*                  modbus_busy 标志防止 modbus_zdt_poll 并发,
*                  但 task_sensor 的 read_current_nb/speed_nb/position_nb
*                  绕过该保护直接访问同一上下文, 并发时导致 IWDG 复位。
*                  📌 2026-11-12 R-8: 上述绕过已被三个 *_nb 采样函数入口的
 *                  CH1 控制实例的 modbus_busy 只读门控堵住 (写事务期间直接
*                  放弃本次采样)。本函数启动前探针读与 200ms 重试间隔仍不在
*                  modbus_busy 覆盖范围内, 需 O-10 裁定的 M-A 互斥才能闭合。
**************************************************************************
*/
BaseType_t modbus_zdt_waste_wrap_start(modbus_zdt_t *zdt)
{
    modbus_rtu_master_t *modbus_ctx;
    uint16_t regs[5];
    uint16_t speed_rpm;
    uint8_t acc;
    int result;

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH1) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    modbus_ctx = &g_modbus_zdt1;

    /*
     * Pre-start check: read actual speed to detect if motor is still
     * decelerating from a previous STOP. If speed > 0, the motor has not
     * fully stopped yet -- reject the START to avoid MODBUS timeout race
     * (ZDT physical deceleration lag causes write timeout, even though the
     * command bytes eventually reach the drive).
     */
    {
        uint32_t saved_timeout;

        saved_timeout = modbus_ctx->response_timeout_ms;
        modbus_ctx->response_timeout_ms = 100U;

        if (modbus_rtu_master_read_holding_regs(modbus_ctx, 0x0044U, 2U, regs) >= 0) {
            if (regs[1] > 0U) {
                LOG_INFO("[ZDT CH1 START] motor already running at %u.%u RPM, adopting...",
                         (unsigned int)(regs[1] / 10U),
                         (unsigned int)(regs[1] % 10U));
                modbus_ctx->response_timeout_ms = saved_timeout;
                zdt->state = MODBUS_ZDT_BUSY;
                return pdPASS;
            }
        }
        /* Read failed -- motor may have already stopped or comm glitch, continue anyway */

        modbus_ctx->response_timeout_ms = saved_timeout;
    }

    /*
     * ==== CHG-051 §2 A-2：以下 Modbus 五寄存器写法已由 EMM 0xF6 取代，
     *      按「被取代 ≠ 从未存在」保留（原实现见下方注释，禁止恢复编译分支）。
     * 速度模式写 5 个寄存器 (功能码 0x10, 起始地址 0x00E6):
     * [0] 方向     (0x00E6): CW=0x0000 / CCW=0x0001
     * [1] 加速度   (0x00E7): 0-65535 RPM/s
     * [2] 速度     (0x00E8): 0-30000 (0.1RPM)
     * [3] 同步标志 (0x00E9): 0x0000=立即执行
     * [4] 最大电流 (0x00EA): 0-5000 mA
     *
     * 原实现（modbus_zdt.c，CHG-051 前）：
     *     regs[0] = zdt->dir;
     *     regs[1] = zdt->accel;
     *     regs[2] = zdt->speed_hz;       // Ch1: 0.1RPM 单位
     *     regs[3] = 0x0000U;             // 立即执行
     *     regs[4] = zdt->max_current_ma; // 电流 mA
     *     ret = modbus_rtu_master_write_multi_regs(modbus_ctx,
     *               MODBUS_ZDT_REG_SPD_DIR, 5U, regs);
     *
     * ⚠️ 能力丢失披露（CHG-051 §2.6，不得声称「电流仍受控」）：
     *    EMM 0xF6 速度帧没有电流字段，CH1 的最大电流限制（0x00EA）随之消失，
     *    电机只按驱动器自身电流环工作；max_current_ma 字段保留但不再下发。
     */

    /* 速度量纲换算 (CHG-051 §2.3)：speed_hz 在 CH1 上仍是 0.1RPM，
     * EMM 0xF6 的 spd 字段是 RPM，故必须 /10，漏掉会转速 ×10。 */
    speed_rpm = (uint16_t)(zdt->speed_hz / 10U);

    /* 加速度量纲换算 (CHG-051 §2.3)：accel 在 CH1 上是 RPM/s (默认 1000)，
     * EMM 0xF6 的 acc 只有一个 uint8 档位 (0-255)。不能直接 (uint8_t) 截断
     * (1000 会变成 232)，此处显式饱和到 255 档。 */
    acc = (zdt->accel > 255U) ? 255U : (uint8_t)zdt->accel;

    LOG_INFO("[ZDT CH1 START] addr=0x%02X dir=%u accel=%u(%uRPM/s clamped) speed=%uRPM cur=N/A(EMM)",
             (unsigned int)zdt->slave_addr,
             (unsigned int)zdt->dir, (unsigned int)acc,
             (unsigned int)zdt->accel, (unsigned int)speed_rpm);

    zdt->ch1_stop_count = 0U;       /* 重置停止检测计数器 */
    {
        uint8_t retry;

        result = -1;
        for (retry = 0U; retry < 2U; retry++) {
            /* RS-485 CH1 事务开始：置忙标志，让 *_nb 采样函数本次直接放弃 */
            zdt->modbus_busy = 1U;
            /* EMM 速度启动帧: [addr][0xF6][dir][spd_hi][spd_lo][acc][sync][0x6B]
             * 发送失败/应答超时由 emm_ch_send_speed() 返回 0，此处转 -1 重试 */
            result = emm_ch_send_speed(MODBUS_ZDT_CH1, zdt->slave_addr,
                                       (uint8_t)zdt->dir, speed_rpm, acc,
                                       MODBUS_ZDT_EMM_SYNC_IMMEDIATE, 0U, NULL)
                     ? 0 : -1;
            zdt->modbus_busy = 0U;           /* RS-485 CH1 事务结束, 清除忙标志 */
            if (result >= 0) {
                break;  /* success */
            }
            LOG_INFO("[ZDT CH1 START] FAIL: EMM 0xF6 send/ack error");
            if (retry == 0U) {
                vTaskDelay(pdMS_TO_TICKS(200U));  /* 首次失败: 等电机物理停转再重试 */
            }
        }
        if (result < 0) {
            /* 两次都失败才进入 FAULT */
            zdt->state = MODBUS_ZDT_FAULT;
            return pdFAIL;
        }
    }

    zdt->state = MODBUS_ZDT_BUSY;

    return pdPASS;
}

/*************************************************************************
*    @brief        废针包裹电机停止
*    @note         Ch0: 委托给 rotary_stop 通过 Emm 停止帧停止。
*                 Ch1: 写 0x9800 到 0x00FE 急停命令寄存器。
*                 0x9800: 高字节 0x98=停止命令码, 低字节 0x00=立即执行。
*                 注意: 必须是 0x9800, 不是 0x0098 (命令码无效).
*                 之前错误地写了 speed=0 到速度模式寄存器 0x00E8,
*                 ZDT 速度模式下 speed=0 不会停止电机（只是目标速度设为 0）。
**************************************************************************
*/
BaseType_t modbus_zdt_waste_wrap_stop(modbus_zdt_t *zdt)
{
    int result;

    if (zdt == NULL) {
        return pdFAIL;
    }

    if (zdt->ch == (uint8_t)MODBUS_ZDT_CH1) {

        /*
         * CH1 停止: 写 0x9800 到 0x00FE (功能码 0x06 写单寄存器).
         * 0x9800: 高字节 0x98=停止命令码, 低字节 0x00=立即执行.
         * 这是 ZDT 标准停止命令, 驱动器收到后立即执行急停刹车。
         * 刹车后电机保持使能状态（保持力矩）, 如需彻底松轴需额外调用
         * modbus_zdt_disable_ch1()。
         */

        LOG_INFO("[ZDT CH1 STOP] Sending stop cmd 0x9800 to reg 0x00FE");

        zdt->modbus_busy = 1U;           /* 设置忙标志, 防止 poll 并发读 */
        /* EMM 0xFE 停止帧应答为 [Addr][0xFE][0x02][0x6B]；超时后重发，
         * 最多额外重发 3 次，只有收到有效应答才报告成功。 */
        result = (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH1, zdt->slave_addr,
                                               MODBUS_ZDT_EMM_SYNC_IMMEDIATE) == pdPASS)
                 ? 0 : -1;
        zdt->modbus_busy = 0U;           /* 清除忙标志 */

        if (result < 0) {
            LOG_INFO("[ZDT CH1 STOP] FAIL: MODBUS write error=%d", result);
            return pdFAIL;
        }
    } else {
        /* Ch0: 委托给 rotary_stop */
        result = (modbus_zdt_rotary_stop(zdt) == pdPASS) ? 0 : -1;
        if (result < 0) {
            return pdFAIL;
        }
    }

    zdt->state = MODBUS_ZDT_IDLE;
    LOG_INFO("[ZDT CH1 STOP] OK");

    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT 紧急停止
*    @note         Ch0: 通过 RS-485 直接发送 Emm 停止帧。
*                 Ch1: 同样发送 Emm 停止帧（CHG-051 §2 A-5 补齐）。
*                 任何状态均可调用, 调用后状态强制置为 IDLE。
**************************************************************************
*/
BaseType_t modbus_zdt_emergency_stop(modbus_zdt_t *zdt)
{
    int result;
    uint8_t ch0_stop_started = 0U;

    if (zdt == NULL) {
        return pdFAIL;
    }

    LOG_INFO("[ZDT ESTOP] ch=%u addr=0x%02X state=%u",
             (unsigned int)zdt->ch, (unsigned int)zdt->slave_addr,
             (unsigned int)zdt->state);

    if (zdt->ch == (uint8_t)MODBUS_ZDT_CH0) {
        modbus_zdt_ch0_stop_begin();
        ch0_stop_started = 1U;
        bsp_exti_box_home_pair_disarm();
        bsp_exti_box_zero_event_clear();
        LOG_INFO("[ZDT ESTOP] CH0: sending Emm stop frame...");
        result = (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                   MODBUS_ZDT_EMM_SYNC_IMMEDIATE) == pdPASS) ? 0 : -1;
        zdt->ch0_aging_active = 0U;
        zdt->ch0_is_timed     = 0U;
        zdt->ch0_need_offset  = 0U;
        zdt->ch0_move_steps   = 0U;
        zdt->ch0_home_sensor_state = 0U;
        /* CHG-044 §7.3: 急停中断运动, 盒位信念失效, 必须置未校准并清校准标志,
         * 否则下次非零定位会基于错误盒号做绝对脉冲差算。 */
        g_ch0_current_box     = 0xFFU;
        g_ch0_calibrated      = 0U;
        if (result < 0) {
            LOG_ERROR("[ZDT ESTOP] CH0 stop ACK failed; stop unconfirmed");
            zdt->state = MODBUS_ZDT_FAULT;
            modbus_zdt_ch0_stop_end(1U);
            return pdFAIL;
        }
    } else {
        /* 原实现（已由 EMM 0xFE 停止帧取代，CHG-051 §2 A-5 补齐）：
         *   result = modbus_rtu_master_write_single_reg(modbus_ctx,
         *       0x00FEU, 0x9800U); */
        result = (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH1, zdt->slave_addr,
                   MODBUS_ZDT_EMM_SYNC_IMMEDIATE) == pdPASS) ? 0 : -1;
    }

    if (result < 0) {
        /* 紧急停止即使通信失败也标记为 IDLE */
        zdt->state = MODBUS_ZDT_IDLE;
        if (ch0_stop_started != 0U) {
            modbus_zdt_ch0_stop_end(1U);
        }
        return pdFAIL;
    }

    zdt->state = MODBUS_ZDT_IDLE;
    if (ch0_stop_started != 0U) {
        modbus_zdt_ch0_stop_end(0U);
    }

    return pdPASS;
}

/* CH1 (MODBUS 寄存器 0x0027) 相电流均值滤波环形缓冲 */
static uint16_t s_zdt_ch1_current_buf[CURRENT_FILTER_KERNEL];
static uint8_t  s_zdt_ch1_current_idx;
static uint8_t  s_zdt_ch1_current_count;

/*************************************************************************
*    @brief        非阻塞读取 CH1 相电流
*    @param        None
*    @retval       实际相电流 (mA), 超时或通信失败返回 0
*    @note         使用 5ms 短超时, 读不到立刻返回, 不阻塞调用者。
*                 适用于传感器轮询等周期严格的任务。
*                 返回值经过 CURRENT_FILTER_KERNEL 均值滤波。
*
*    @warning      ⚠️ 直接操作 g_modbus_zdt1 全局上下文, 无互斥保护！
*                  与 0x12 命令的 modbus_zdt_waste_wrap_start 共享同一上下文,
*                  并发调用会覆盖 slave_addr / response_timeout_ms 导致通信异常。
*                  📌 2026-11-12 R-8: 已在下方入口加只读的 modbus_busy 门控,
*                  写事务期间本次采样直接放弃, 覆盖了「写帧 vs 读帧」这一主要冲突。
*                  仍未覆盖: response_timeout_ms 的存-改-存竞态 (两个任务各自
*                  保存/恢复同一字段), 需 O-10 裁定的 M-A 互斥才能彻底闭合。
**************************************************************************
*/
uint16_t modbus_zdt_read_current_nb(void)
{
#if WASTE_WRAP_DIAG_BYPASS
    return 0U;    /* 诊断旁路 */
#endif
    modbus_rtu_master_t *ctx = &g_modbus_zdt1;
    uint32_t saved_timeout;
    uint16_t regs[2];
    int result;

    /* R-8 并发保护 (零新增静态量): CH1 MODBUS 写事务进行中时本次读直接放弃。
     * 仅本侧只读该标志, 绝不回写 —— 回写会与写事务的 1/0 赋值互相覆盖,
     * 反而制造新的竞态。本函数是非阻塞采样, 丢一次样本只影响 50ms 电流
     * 窗口, 不影响过流判定语义 (连续 N 次超标才触发, 计数不受影响)。 */
    if ((g_ch1_context != NULL) && (g_ch1_context->modbus_busy != 0U)) {
        return 0U;
    }

    /* 安全校验: MODBUS 上下文是否已初始化 (send_fn 非空) */
    if (ctx->send_fn == NULL) {
        /* SEGGER_RTT_printf(0, "[ZDT-CH1] read_current_nb: NOT INIT, lazy init...\n"); */
        if (modbus_rtu_master_init(ctx, MODBUS_ZDT_DEFAULT_ADDR,
                zdt_ch1_send, zdt_ch1_recv,
                MODBUS_ZDT_TIMEOUT_MS, MODBUS_ZDT_RETRY_COUNT) < 0) {
            /* SEGGER_RTT_printf(0, "[ZDT-CH1] read_current_nb: lazy init FAILED\n"); */
            return 0U;
        }
        if (g_ch1_context != NULL) {
            g_ch1_context->slave_addr = MODBUS_ZDT_DEFAULT_ADDR;
        }
    }

    /* SEGGER_RTT_printf(0, "[ZDT-CH1] read_current_nb: enter\n"); */

    saved_timeout = ctx->response_timeout_ms;
    ctx->response_timeout_ms = 5U;   /* 5ms 超时, 读不到就跳过 */

    result = modbus_rtu_master_read_holding_regs(ctx, 0x0027U, 1U, regs);

    ctx->response_timeout_ms = saved_timeout;

    /* SEGGER_RTT_printf(0, "[ZDT-CH1] read_current_nb: exit result=%d\n", result); */

    if (result >= 0) {
        uint16_t raw_current = regs[0];
        uint16_t filtered;
        uint8_t  i;
        uint32_t sum;
        uint8_t  start;

        /* 写入环形缓冲 */
        s_zdt_ch1_current_buf[s_zdt_ch1_current_idx] = raw_current;
        s_zdt_ch1_current_idx = (uint8_t)((s_zdt_ch1_current_idx + 1U) % CURRENT_FILTER_KERNEL);
        if (s_zdt_ch1_current_count < CURRENT_FILTER_KERNEL) {
            s_zdt_ch1_current_count++;
        }

        /* 计算均值 (四舍五入) */
        start = (s_zdt_ch1_current_count < CURRENT_FILTER_KERNEL) ? 0U : s_zdt_ch1_current_idx;
        sum = 0U;
        for (i = 0U; i < s_zdt_ch1_current_count; i++) {
            sum += s_zdt_ch1_current_buf[(uint8_t)((start + i) % CURRENT_FILTER_KERNEL)];
        }
        filtered = (uint16_t)((sum + (s_zdt_ch1_current_count / 2U)) / s_zdt_ch1_current_count);

        if (g_ch1_context != NULL) {
            g_ch1_context->phase_current_ma = filtered;
        }
        return filtered;
    }
    return 0U;
}

/* CH0 (Emm 协议 0x27) 相电流均值滤波环形缓冲 */
static uint16_t s_zdt_ch0_current_buf[CURRENT_FILTER_KERNEL];
static uint8_t  s_zdt_ch0_current_idx;
static uint8_t  s_zdt_ch0_current_count;

/*************************************************************************
*    @brief        非阻塞读取 CH0 相电流 (Emm 协议)
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH0)
*    @retval       相电流 (mA), 超时或通信失败返回 0
*    @note         通过 Emm 协议发送 [Addr][0x27][0x6B] 命令。
*                 响应格式: [Addr][0x27][CH][CL][0x6B], 电流 = (CH << 8) | CL (mA, 大端序)。
*                 使用 5ms 短超时, 读不到立刻返回, 不阻塞调用者。
*                 返回值经过 CURRENT_FILTER_KERNEL 均值滤波后写入
*                 zdt->phase_current_ma 供外部查询。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
uint16_t modbus_zdt_read_current_ch0_nb(modbus_zdt_t *zdt)
{
    uint8_t cmd[3];
    uint8_t rx[8];
    int     got;

    if (zdt == NULL) {
        return 0U;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        return 0U;
    }

    /* 未初始化的实例不发送 (slave_addr==0 表示从未被 modbus_zdt_init 初始化) */
    /* TODO: 临时绕过，用于验证 RS-485 链路。如未初始化则用默认地址 0x01 */
    if (zdt->slave_addr == 0U) {
        zdt->slave_addr = MODBUS_ZDT_DEFAULT_ADDR;
    }

    /* 构造 Emm 协议命令帧: [Addr][0x27][0x6B] */
    cmd[0] = zdt->slave_addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_READ_CURRENT;
    cmd[2] = MODBUS_ZDT_EMM_TAIL_BYTE;

    /* RS-485 CH0 互斥: 等待转盘命令完成后再读 */
    if (g_rs485_ch0_mutex != NULL) {
        if (xSemaphoreTake(g_rs485_ch0_mutex, pdMS_TO_TICKS(10U)) != pdPASS) {
            return 0U;  /* 100ms 内拿不到锁 → 忙, 本次跳过 */
        }
    }

    /* 发送前清空接收缓冲区, 避免残留数据干扰 */
    emm_ch_flush_rx(MODBUS_ZDT_CH0);

    if (zdt_ch0_send(cmd, (uint16_t)sizeof(cmd)) != (int)sizeof(cmd)) {
        if (g_rs485_ch0_mutex != NULL) { xSemaphoreGive(g_rs485_ch0_mutex); }
        return 0U;
    }

    /* 等待驱动器响应 (1ms 延时确保驱动器处理完命令) */
    vTaskDelay(pdMS_TO_TICKS(1U));

    /* 非阻塞: 5ms 短超时接收, 读不到立刻返回 */
    got = zdt_ch0_recv(rx, (uint16_t)sizeof(rx), 5U);

    if (g_rs485_ch0_mutex != NULL) { xSemaphoreGive(g_rs485_ch0_mutex); }
    if (got >= 5) {
        uint16_t i;
        for (i = 0U; (i + 4U) < (uint16_t)got; i++) {
            if ((rx[i] == zdt->slave_addr)
                && (rx[i + 1U] == MODBUS_ZDT_EMM_FUNC_READ_CURRENT)
                && (rx[i + 4U] == MODBUS_ZDT_EMM_TAIL_BYTE)) {
                uint16_t raw_current = ((uint16_t)rx[i + 2U] << 8U) | rx[i + 3U];
                uint16_t filtered;
                uint8_t  j;
                uint32_t sum;
                uint8_t  start;

                /* 写入环形缓冲 */
                s_zdt_ch0_current_buf[s_zdt_ch0_current_idx] = raw_current;
                s_zdt_ch0_current_idx = (uint8_t)((s_zdt_ch0_current_idx + 1U) % CURRENT_FILTER_KERNEL);
                if (s_zdt_ch0_current_count < CURRENT_FILTER_KERNEL) {
                    s_zdt_ch0_current_count++;
                }

                /* 计算均值 (四舍五入) */
                start = (s_zdt_ch0_current_count < CURRENT_FILTER_KERNEL) ? 0U : s_zdt_ch0_current_idx;
                sum = 0U;
                for (j = 0U; j < s_zdt_ch0_current_count; j++) {
                    sum += s_zdt_ch0_current_buf[(uint8_t)((start + j) % CURRENT_FILTER_KERNEL)];
                }
                filtered = (uint16_t)((sum + (s_zdt_ch0_current_count / 2U)) / s_zdt_ch0_current_count);

                zdt->phase_current_ma = filtered;
                return filtered;
            }
        }
    }
    return 0U;
}

/*************************************************************************
*    @brief        非阻塞读取 CH1 实时转速
*    @param        None
*    @retval       实际转速 (0.1RPM), 超时或通信失败返回 0
*    @note         X 模式用 0x03, 5ms 短超时。转速单位 0.1RPM。
**************************************************************************
*/
uint16_t modbus_zdt_read_speed_nb(void)
{
#if WASTE_WRAP_DIAG_BYPASS
    return 0U;    /* 诊断旁路 */
#endif
    modbus_rtu_master_t *ctx = &g_modbus_zdt1;
    uint32_t saved_timeout;
    uint16_t regs[2];
    int result;

    if ((g_ch1_context == NULL)
        || (g_ch1_context->state != MODBUS_ZDT_BUSY)) {
        return 0U;
    }

    /* R-8 并发保护 (零新增静态量): CH1 MODBUS 写事务进行中时本次读直接放弃。
     * 仅本侧只读该标志, 绝不回写 —— 回写会与写事务的 1/0 赋值互相覆盖,
     * 反而制造新的竞态。
     * 返回 0U 在本函数语义中是「读不到/未运行」, 而 modbus_zdt_poll() 的 CH1
     * 分支用 0U 累加 ch1_stop_count (连续 3 次判 DONE)。调用侧 poll 已在自身
     * 同名字段上做过一次 modbus_busy == 0 门控, 这里再判一次是为了覆盖「两次
     * 判断之间被写事务任务抢占」的窄窗口; 该窗口需连续 3 个 poll 周期都恰好
     * 命中才会误判 DONE, 实际不可达, 但严格意义上不是零概率, 故如实记录。 */
    if (g_ch1_context->modbus_busy != 0U) {
        return 0U;
    }

    saved_timeout = ctx->response_timeout_ms;
    ctx->response_timeout_ms = 5U;

    result = modbus_rtu_master_read_holding_regs(ctx, 0x0044U, 2U, regs);  /* 手册 (44)=0x44 */

    ctx->response_timeout_ms = saved_timeout;

    if (result >= 0) {
        return (uint16_t)((int16_t)regs[1]);  /* regs[0]=符号, regs[1]=转速(0.1RPM) */
    }
    return 0U;
}

/*************************************************************************
*    @brief        非阻塞读取 CH1 实时位置
*    @param        pos  输出: 32-bit 有符号位置值 (X 固件: 0.1° 单位)
*    @retval       true 读取成功, false 超时/故障/电机非 BUSY
**************************************************************************
*/
bool modbus_zdt_read_position_nb(int32_t *pos)
{
#if WASTE_WRAP_DIAG_BYPASS
    return false;    /* 诊断旁路 */
#endif
    modbus_rtu_master_t *ctx = &g_modbus_zdt1;
    uint32_t saved_timeout;
    uint16_t regs[3];
    int result;

    if ((pos == NULL) || (g_ch1_context == NULL)
        || (g_ch1_context->state != MODBUS_ZDT_BUSY)) {
        return false;
    }

    /* R-8 并发保护 (零新增静态量): CH1 MODBUS 写事务进行中时本次读直接放弃。
     * 仅本侧只读该标志, 绝不回写 —— 回写会与写事务的 1/0 赋值互相覆盖,
     * 反而制造新的竞态。返回 false 表示本周期无有效位置, 不产生假位置值。 */
    if (g_ch1_context->modbus_busy != 0U) {
        return false;
    }

    saved_timeout = ctx->response_timeout_ms;
    ctx->response_timeout_ms = 5U;

    result = modbus_rtu_master_read_holding_regs(ctx, 0x0046U, 3U, regs);

    ctx->response_timeout_ms = saved_timeout;

    if (result >= 0) {
        /* X 固件: regs[0]=符号, regs[1]=位置(16-bit 0.1°), regs[2] 未使用 */
        *pos = (int32_t)((int16_t)regs[1]);
        return true;
    }
    return false;
}

/*************************************************************************
*    @brief        在任务上下文消费并打印回零诊断快照
*    @param        None
*    @retval       None
*    @note         每次最多处理4条快照；ISR仅写固定字段，不调用日志或IO。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
static void modbus_zdt_home_diag_drain(void)
{
    bsp_exti_box_home_diag_event_t event;
    uint16_t overwritten_count;
    uint8_t result;
    uint8_t processed;
    uint32_t elapsed_cycles;
    uint32_t elapsed_ms;

    for (processed = 0U; processed < MODBUS_ZDT_HOME_DIAG_DRAIN_LIMIT;
         processed++) {
        result = bsp_exti_box_home_diag_take(&event, &overwritten_count);
        if (overwritten_count != 0U) {
            LOG_WARN("[ZDT HOME DIAG] %u earlier snapshots coalesced",
                     (unsigned int)overwritten_count);
        }
        if (result == 0U) {
            break;
        }
        if (result == 2U) {
            continue;
        }

        switch ((bsp_exti_box_home_diag_type_t)event.type) {
        case BSP_EXTI_BOX_HOME_DIAG_ARM_BASELINE:
            LOG_INFO("[ZDT HOME DIAG] arm baseline raw_PD1=%u raw_PD2=%u initial_candidate=%lu (0=none,1=PD1,2=PD2) cycles=%lu",
                     (unsigned int)event.first_sensor,
                     (unsigned int)event.second_sensor,
                     (unsigned long)event.second_cycles,
                     (unsigned long)event.first_cycles);
            break;
        case BSP_EXTI_BOX_HOME_DIAG_FIRST_ACTIVE:
            LOG_INFO("[ZDT HOME DIAG] first PD%u active (edge/level) cycles=%lu",
                     (unsigned int)event.first_sensor,
                     (unsigned long)event.first_cycles);
            break;
        case BSP_EXTI_BOX_HOME_DIAG_PAIR_PASS:
            elapsed_cycles = event.second_cycles - event.first_cycles;
            elapsed_ms = elapsed_cycles / (SystemCoreClock / 1000U);
            LOG_INFO("[ZDT HOME DIAG] latched PASS first=PD%u@%lu second=PD%u@%lu delta=%lums/%lu cycles (limit=%ums)",
                     (unsigned int)event.first_sensor,
                     (unsigned long)event.first_cycles,
                     (unsigned int)event.second_sensor,
                     (unsigned long)event.second_cycles,
                     (unsigned long)elapsed_ms,
                     (unsigned long)elapsed_cycles,
                     (unsigned int)BSP_EXTI_BOX_PAIR_WINDOW_MS);
            break;
        case BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_REPLACED:
            elapsed_cycles = event.second_cycles - event.first_cycles;
            LOG_INFO("[ZDT HOME DIAG] candidate expired/replaced old=PD%u@%lu new=PD%u@%lu elapsed=%lu cycles",
                     (unsigned int)event.first_sensor,
                     (unsigned long)event.first_cycles,
                     (unsigned int)event.second_sensor,
                     (unsigned long)event.second_cycles,
                     (unsigned long)elapsed_cycles);
            break;
        case BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_EXPIRED:
            elapsed_cycles = event.second_cycles - event.first_cycles;
            LOG_INFO("[ZDT HOME DIAG] candidate timeout PD%u elapsed=%lu cycles",
                     (unsigned int)event.first_sensor,
                     (unsigned long)elapsed_cycles);
            break;
        case BSP_EXTI_BOX_HOME_DIAG_PD2_ZERO_EDGE:
            LOG_INFO("[ZDT SENSOR DIAG] PD2 falling edge while dual capture disarmed (diagnostic only; no home pass), cycles=%lu",
                     (unsigned long)event.first_cycles);
            break;
        default:
            LOG_WARN("[ZDT HOME DIAG] unknown event type=%u",
                     (unsigned int)event.type);
            break;
        }
    }
}

/*************************************************************************
*    @brief        轮询 ZDT 电机状态
*    @note         CH0 (Emm 双模式):
*                 所有回零 = 速度模式 + PD1/PD2传感器命中100ms内配对或消抖电平同时为0。
*                 普通非零盒位定位与偏移不变。
*                 两条路径均有独立 FAULT 兜底 (ch0_deadline_tick), 判定顺序
*                 固定为"先 FAULT 后 DONE"(CHG-044 §8.3), 超时后状态置为 FAULT
*                 等待上层通知处理。
*                 ~~CH1 (MODBUS 速度模式): 读转速寄存器 0x0044 判断停止~~
*                 ~~(连续 3 次读到 0 转速 → DONE)。~~
*                 ~~@note 旧注释误写为状态寄存器 0x2106, 实际实现见 L1250, 已于 2026-10-11 更正。~~
*                 📌 2026-11-12 CHG-051：CH1 已迁 Emm 私有协议，且本函数**从不被用于
*                 CH1** —— CH1运行状态仅通过初始化时登记的控制实例读取，
*                 故下面「连续 3 次读到 0 转速 → DONE」的 CH1 分支不可达
*                 （task_motor_ctrl.c 亦已就地注明该现状）。CH1 无位置/状态回读
*                 （EMM 速度模式无回读字段），停止判据只能由上层主动调用状态查询。
*                 📌 另：原「实际实现见 L1250」为行号引用，行号不可靠，以符号内容为准。
**************************************************************************
*/
void modbus_zdt_poll(modbus_zdt_t *zdt)
{
    uint8_t epoch_status;

    if (zdt == NULL) {
        return;
    }

    /* 仅在运动状态时轮询 */
    if (zdt->state != MODBUS_ZDT_BUSY) {
        modbus_zdt_home_diag_drain();
        return;
    }

    if (zdt->ch == (uint8_t)MODBUS_ZDT_CH0) {
        epoch_status = modbus_zdt_ch0_poll_epoch_check(zdt);
        if (epoch_status != 1U) {
            return;
        }
    }

    if ((zdt->ch != (uint8_t)MODBUS_ZDT_CH0)
        || ((zdt->ch0_is_timed != MODBUS_ZDT_CH0_HOME_MODE_DUAL)
            && (zdt->ch0_timeout_reason != MODBUS_ZDT_TIMEOUT_REASON_ZERO))) {
        modbus_zdt_home_diag_drain();
    }

    if (zdt->ch == (uint8_t)MODBUS_ZDT_CH0) {
        uint8_t box_zero;
        uint8_t edge_pair = 0U;
        uint8_t both_sensors_low;

        zdt->poll_count++;

        /*
         * 每 5 个 poll 周期读取一次 CH0 相电流 (Emm 协议, 非阻塞)
         * 已由 task_sensor.c:324 无条件每 50ms 执行, 此处冗余。
         * 保留代码但不执行, 待长期验证稳定后移除。
         */
        if ((zdt->poll_count % 5U) == 0U) {
            /* (void)modbus_zdt_read_current_ch0_nb(zdt); */  /* 冗余: task_sensor 已覆盖 */
        }

        /* ---- 老化模式：定时停止（忽略传感器） ---- */
        if (zdt->ch0_aging_active != 0U) {
            if (xTaskGetTickCount() >= zdt->travel_time_ms) {
                LOG_INFO("[ZDT CH0 AGING] Timer expired, sending stop");
                if (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                        MODBUS_ZDT_EMM_SYNC_IMMEDIATE) != pdPASS) {
                    LOG_ERROR("[ZDT CH0 AGING] stop ACK failed; motor stop unconfirmed");
                    zdt->state = MODBUS_ZDT_FAULT;
                    zdt->ch0_aging_active = 0U;
                    zdt->ch0_is_timed = 0U;
                    return;
                }
                if (modbus_zdt_ch0_poll_commit(zdt, 1U, 0U, 0U,
                        0U, 0U) != 1U) {
                    return;
                }
                LOG_INFO("[ZDT CH0 AGING] Completed: motor stopped");
            }
            return;
        }

        /* PD1 闭环盒位定位使用独立的 EXTI1 下降沿累计数。 */
        if ((zdt->ch0_is_timed == 0U) && (zdt->ch0_move_steps != 0U)) {
            uint32_t edges = bsp_exti_box_position_edge_total_get()
                             - zdt->ch0_edge_count;
            TickType_t now = xTaskGetTickCount();

            if (now >= zdt->ch0_deadline_tick) {
                LOG_WARN("[ZDT CH0] PD1 position timeout: target=%u edges=%lu/%u",
                         (unsigned int)zdt->ch0_target_box,
                         (unsigned long)edges, (unsigned int)zdt->ch0_move_steps);
                (void)emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                                                  MODBUS_ZDT_EMM_SYNC_IMMEDIATE);
                g_ch0_current_box = 0xFFU;
                g_ch0_calibrated = 0U;
                zdt->ch0_move_steps = 0U;
                zdt->ch0_need_offset = 0U;
                zdt->state = MODBUS_ZDT_FAULT;
                return;
            }

            if (edges >= zdt->ch0_move_steps) {
                if (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                        MODBUS_ZDT_EMM_SYNC_IMMEDIATE) != pdPASS) {
                    LOG_ERROR("[ZDT CH0] target reached but stop ACK failed; not advancing");
                    g_ch0_current_box = 0xFFU;
                    g_ch0_calibrated = 0U;
                    zdt->ch0_move_steps = 0U;
                    zdt->ch0_need_offset = 0U;
                    zdt->state = MODBUS_ZDT_FAULT;
                    return;
                }
                if (modbus_zdt_ch0_poll_commit(zdt, 0U, 1U, 0U,
                        zdt->ch0_target_box, now) != 1U) {
                    return;
                }
                LOG_INFO("[ZDT CH0] PD1 target reached: box=%u edges=%lu",
                         (unsigned int)zdt->ch0_target_box, (unsigned long)edges);
            }
            return;
        }

        /* ======== 定位/偏移定时模式 (位置模式 0xFD, 开环判到位) ========
         * 判据: 脉冲已下发 + 估算行程时长已走完 (BLK-019), 不是"已确认到达"。
         * 判定顺序固定「先 FAULT 后 DONE」(CHG-044 §8.3): 若先判 DONE 再判超时,
         * 卡死但时限已到的场景会被误报为完成 (审核 P2-4)。 */
        if (zdt->ch0_is_timed == 1U) {
            TickType_t now = xTaskGetTickCount();
            uint8_t was_box_motion = (zdt->ch0_move_steps != 0U) ? 1U : 0U;

            /* ---- FAULT 兜底: 独立时限 ch0_deadline_tick ---- */
            if (now >= zdt->ch0_deadline_tick) {
                if (zdt->ch0_timeout_reason == MODBUS_ZDT_TIMEOUT_REASON_ZERO) {
                    LOG_WARN("[ZDT HOME] TIMEOUT! PD2 never triggered in %ums",
                             (unsigned int)zdt->zero_timeout_ms);
                } else {
                    LOG_WARN("[ZDT CH0] Position timeout! target=%u reason=%u",
                             (unsigned int)zdt->ch0_target_box,
                             (unsigned int)zdt->ch0_timeout_reason);
                }
                (void)emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                                                  MODBUS_ZDT_EMM_SYNC_IMMEDIATE);
                /* §7.3: 运动被中途打断, 位置信念失效, 下次非零定位强制先回零 */
                g_ch0_current_box    = 0xFFU;
                g_ch0_calibrated     = 0U;
                zdt->ch0_is_timed    = 0U;
                zdt->ch0_need_offset = 0U;
                zdt->state           = MODBUS_ZDT_FAULT;
                return;
            }

            /* ---- DONE 截止未到: 继续等待 ---- */
            if (now < zdt->travel_time_ms) {
                return;
            }

            /* ---- 主行程估算时长已走完: 两段式偏移 (§8.6) ---- */
            if (zdt->ch0_need_offset != 0U) {
                float    offset_angle;
                uint32_t offset_pulses;

                /* 根据偏移模式选择偏移角度 */
                if (zdt->ch0_offset_mode == (uint8_t)OFFSET_MODE_NEEDLE) {
                    offset_angle = MODBUS_ZDT_OFFSET_NEEDLE;
                } else {
                    offset_angle = MODBUS_ZDT_OFFSET_NORMAL;
                }

                /* 角度转脉冲数: pulses = (angle * 3200) / 360
                 * @note 若标定值为 0.0f, offset_pulses 为 0, 下方 if 分支不进入,
                 *       本条偏移命令被**静默跳过**(无日志、无异常),
                 *       与「已标定为 0 度」在现象上无法区分。见疑点 Q-8 */
                offset_pulses = (uint32_t)((offset_angle * 3200.0f) / 360.0f);

                if (offset_pulses > 0U) {
                    LOG_INFO("[ZDT CH0] Applying offset: mode=%u angle=%.1f pulses=%u",
                             zdt->ch0_offset_mode, (double)offset_angle,
                             (unsigned int)offset_pulses);

                    /* 偏移是机械标定角, 方向必须随整机取反, 故用 FLIP 包裹的
                     * 显式常量, 不得裸写 DIR_CW (审核 P2-3 第四方向源)。 */
                    if (emm_ch0_send_position(zdt->slave_addr,
                                               (uint8_t)MODBUS_ZDT_ROTARY_DIR_FLIP(
                                                   MODBUS_ZDT_DIR_CW),
                                               offset_pulses,
                                               zdt->speed_hz,
                                               (uint8_t)zdt->accel,
                                               0x00U,  /* 相对上一目标位置运动 */
                                                MODBUS_ZDT_EMM_SYNC_IMMEDIATE,
                                                zdt->ch0_motion_generation)) {
                        /* 第二段重新武装两个时限, 仍保持 BUSY;
                         * 注意此刻不回填 g_ch0_current_box (偏移尚未走完) */
                        if (modbus_zdt_ch0_poll_epoch_check(zdt) != 1U) {
                            return;
                        }
                        now = xTaskGetTickCount();
                        taskENTER_CRITICAL();
                        zdt->ch0_need_offset = 0U;
                        zdt->travel_time_ms  = now
                            + pdMS_TO_TICKS((uint32_t)((offset_pulses * 60000UL)
                                / ((uint32_t)zdt->speed_hz * 3200UL)) + 500UL);
                        zdt->ch0_deadline_tick = now
                            + pdMS_TO_TICKS(zdt->position_timeout_ms);
                        taskEXIT_CRITICAL();
                        LOG_INFO("[ZDT CH0] Offset command sent, waiting for completion");
                        return;
                    }
                    LOG_WARN("[ZDT CH0] Offset command failed, skip offset");
                }
            }

            /* ---- DONE: 主行程 (含偏移) 完成 ----
             * ch0_move_steps != 0 表示本次运动由 rotary_goto() 发起的盒位定位,
             * 只有这种运动完成后才能回填盒号信念; 领针/自治/手动偏移等
             * 非盒位运动 (ch0_move_steps == 0) 只置 DONE, 不得改写全局盒号。 */
            if (modbus_zdt_ch0_poll_commit(zdt, 1U, 0U, 0U,
                    0U, 0U) != 1U) {
                return;
            }
            if (was_box_motion != 0U) {
                LOG_INFO("[ZDT CH0] Travel time elapsed, box %u DONE (open-loop)",
                         (unsigned int)zdt->ch0_target_box);
            } else {
                LOG_INFO("[ZDT CH0] Travel time elapsed, non-box motion DONE (open-loop)");
            }
            return;
        }

        /* ======== 回零混合判据：100ms内双传感器命中，或 PD1/PD2 同时低电平 ======== */
        if (zdt->ch0_is_timed == MODBUS_ZDT_CH0_HOME_MODE_DUAL) {
            edge_pair = bsp_exti_box_home_pair_take();
        } else {
            edge_pair = bsp_exti_box_zero_event_take();
        }
        /* 光耦输入为低有效。使用消抖后的原始电平，两个传感器同时为 0
         * 即独立确认零位，不要求本次回零期间必须捕获到下降沿。 */
        both_sensors_low =
            (sensor_input_get_debounced(SENSOR_INPUT_BOX_DET) == 0U)
            && (sensor_input_get_debounced(SENSOR_INPUT_BOX_ZERO) == 0U);
        box_zero = (edge_pair != 0U) || (both_sensors_low != 0U);
        /* ---- FAULT 兜底: 回零超时 ---- */
        if (xTaskGetTickCount() >= zdt->ch0_deadline_tick) {
            (void)emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                                              MODBUS_ZDT_EMM_SYNC_IMMEDIATE);
            bsp_exti_box_home_pair_disarm();
            modbus_zdt_home_diag_drain();
            if (zdt->ch0_is_timed == MODBUS_ZDT_CH0_HOME_MODE_DUAL) {
                LOG_WARN("[ZDT HOME DIAG] timeout: no edge pair or simultaneous low level within %ums; edge window=%ums",
                         (unsigned int)zdt->zero_timeout_ms,
                         (unsigned int)BSP_EXTI_BOX_PAIR_WINDOW_MS);
                LOG_WARN("[ZDT HOME DIAG] timeout levels: PD1 raw=%u stable=%u; PD2 raw=%u stable=%u",
                         (unsigned int)sensor_input_get_raw(SENSOR_INPUT_BOX_DET),
                         (unsigned int)sensor_input_get_debounced(SENSOR_INPUT_BOX_DET),
                         (unsigned int)sensor_input_get_raw(SENSOR_INPUT_BOX_ZERO),
                         (unsigned int)sensor_input_get_debounced(SENSOR_INPUT_BOX_ZERO));
                LOG_WARN("[ZDT HOME] TIMEOUT! hybrid PD1/PD2 zero condition not met within %ums",
                         (unsigned int)zdt->zero_timeout_ms);
            } else {
                LOG_WARN("[ZDT HOME DIAG] timeout: no PD2 edge or simultaneous low level within %ums",
                         (unsigned int)zdt->zero_timeout_ms);
                LOG_WARN("[ZDT HOME] TIMEOUT! zero condition not met within %ums",
                         (unsigned int)zdt->zero_timeout_ms);
            }
            /* §7.3: 回零被打断, 位置信念失效 */
            g_ch0_current_box    = 0xFFU;
            g_ch0_calibrated     = 0U;
            zdt->ch0_is_timed    = 0U;
            zdt->ch0_need_offset = 0U;
            zdt->ch0_home_sensor_state = 0U;
            zdt->state           = MODBUS_ZDT_FAULT;
            return;
        }

        if (box_zero == 0U) {
            modbus_zdt_home_diag_drain();
        }

        /* 每 50 个 poll 周期打印一次 PD2 状态和剩余时间 */
        if ((box_zero == 0U) && ((zdt->poll_count % 50U) == 0U)) {
            uint32_t remaining = 0U;
            TickType_t now = xTaskGetTickCount();
            if (now < zdt->ch0_deadline_tick) {
                remaining = (uint32_t)((zdt->ch0_deadline_tick - now) * portTICK_PERIOD_MS);
            }
            if (zdt->ch0_is_timed == MODBUS_ZDT_CH0_HOME_MODE_DUAL) {
                LOG_INFO("[ZDT HOME] active_PD1=%u active_PD2=%u poll=%u remaining=%ums",
                         (unsigned int)sensor_input_is_triggered(SENSOR_INPUT_BOX_DET),
                         (unsigned int)sensor_input_is_triggered(SENSOR_INPUT_BOX_ZERO),
                         (unsigned int)zdt->poll_count,
                         (unsigned int)remaining);
            } else {
                LOG_INFO("[ZDT HOME] PD2=%u(raw=%u) poll=%u remaining=%ums",
                         (unsigned int)box_zero,
                         (unsigned int)sensor_input_get_raw(SENSOR_INPUT_BOX_ZERO),
                         (unsigned int)zdt->poll_count,
                         (unsigned int)remaining);
            }
        }

        if (box_zero != 0U) {
            if (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                    MODBUS_ZDT_EMM_SYNC_IMMEDIATE) != pdPASS) {
                bsp_exti_box_home_pair_disarm();
                modbus_zdt_home_diag_drain();
                g_ch0_current_box = 0xFFU;
                g_ch0_calibrated = 0U;
                zdt->ch0_is_timed = 0U;
                zdt->ch0_need_offset = 0U;
                zdt->ch0_home_sensor_state = 0U;
                zdt->state = MODBUS_ZDT_FAULT;
                LOG_ERROR("[ZDT HOME] sensor condition met but stop ACK failed; home rejected");
                return;
            }
            if (modbus_zdt_ch0_poll_commit(zdt, 1U, 1U, 1U,
                    0U, 0U) != 1U) {
                return;
            }
            bsp_exti_box_home_pair_disarm();
            modbus_zdt_home_diag_drain();
            if (both_sensors_low != 0U) {
                LOG_INFO("[ZDT HOME DIAG] PD1/PD2 simultaneously low (debounced); home accepted");
                LOG_INFO("[ZDT HOME] dual-sensor level detected! Stopping motor...");
            } else if (edge_pair != 0U) {
                LOG_INFO("[ZDT HOME DIAG] PD1/PD2 activations latched within %ums",
                         (unsigned int)BSP_EXTI_BOX_PAIR_WINDOW_MS);
                LOG_INFO("[ZDT HOME] dual-sensor window detected! Stopping motor...");
            } else {
                LOG_INFO("[ZDT HOME] PD2 triggered! Stopping motor...");
            }
            LOG_INFO("[ZDT CH0] Calibrated to box 0");
            return;
        }

    } else {
        /* CH1: 非阻塞读相电流 + 停止检测 */
        /* 只在 MODBUS 写事务空闲时读取, 避免并发冲突 */
        if (zdt->modbus_busy == 0U) {
            (void)modbus_zdt_read_current_nb();

            /* ~~检测电机是否已停止: 读转速寄存器 0x0044 (0.1RPM 单位)~~
               连续 3 次读到 0 转速才判定停止, 避免加速过程/偶发通信失败导致误判
               📌 2026-11-12 CHG-051: 上面「读 0x0044 判停止」是旧 Modbus 读路径;
               CH1 已迁 Emm 私有协议, 无任何位置/状态回读字段, 且本分支因
               CH1控制实例与 poll 状态读取分离 —— 代码按
               「被取代 ≠ 从未存在」保留, 不改动其行为。 */
            if (modbus_zdt_read_speed_nb() == 0U) {
                zdt->ch1_stop_count++;
                if (zdt->ch1_stop_count >= 3U) {
                    LOG_INFO("[ZDT CH1] Speed=0 for %u polls, state -> DONE",
                             (unsigned int)zdt->ch1_stop_count);
                    zdt->state = MODBUS_ZDT_DONE;
                    zdt->ch1_stop_count = 0U;
                }
            } else {
                zdt->ch1_stop_count = 0U;
            }
        }
    }
}

/*************************************************************************
*    @brief        获取当前 ZDT 电机运行状态
**************************************************************************
*/
modbus_zdt_state_t modbus_zdt_get_state(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return MODBUS_ZDT_FAULT;
    }
    return zdt->state;
}

/*************************************************************************
*    @brief        设置 ZDT 电机运行速度
**************************************************************************
*/
BaseType_t modbus_zdt_set_speed(modbus_zdt_t *zdt, uint16_t speed_hz)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (speed_hz < 1U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->speed_hz = speed_hz;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取 ZDT 电机运行速度
**************************************************************************
*/
uint16_t modbus_zdt_get_speed(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return 0U;
    }
    return zdt->speed_hz;
}

/*************************************************************************
*    @brief        设置 ZDT 电机运行方向
*    @param        zdt   ZDT 控制实例指针
*    @param        dir   运行方向: MODBUS_ZDT_DIR_CW(0) 或 MODBUS_ZDT_DIR_CCW(1)
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_dir(modbus_zdt_t *zdt, uint16_t dir)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (dir > MODBUS_ZDT_DIR_CCW) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->dir = dir;

    return pdPASS;
}

/*************************************************************************
*    @brief        设置 ZDT 转盘定位超时 (ms)
*    @param        zdt         ZDT 控制实例指针
*    @param        timeout_ms  定位超时 (ms), 范围 1-65535000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_position_timeout(modbus_zdt_t *zdt, uint32_t timeout_ms)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (timeout_ms == 0U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->position_timeout_ms = timeout_ms;
    return pdPASS;
}

/*************************************************************************
*    @brief        设置 ZDT 转盘回零超时 (ms)
*    @param        zdt         ZDT 控制实例指针
*    @param        timeout_ms  回零超时 (ms), 范围 1-65535000
*    @retval       pdPASS 设置成功
*    @retval       pdFAIL 参数无效或电机正忙
*    @note         仅在电机 IDLE 状态可修改。
*    @author       Code Agent
*    @date         2026/07/01
**************************************************************************
*/
BaseType_t modbus_zdt_set_zero_timeout(modbus_zdt_t *zdt, uint32_t timeout_ms)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (timeout_ms == 0U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->zero_timeout_ms = timeout_ms;
    return pdPASS;
}

/*************************************************************************
*    @brief        设置 ZDT 电机最大电流 (力矩限制)
**************************************************************************
*/
BaseType_t modbus_zdt_set_max_current(modbus_zdt_t *zdt, uint16_t current_ma)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (current_ma > 5000U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->max_current_ma = current_ma;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取 ZDT 电机最大电流
**************************************************************************
*/
uint16_t modbus_zdt_get_max_current(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return 0U;
    }
    return zdt->max_current_ma;
}

/*************************************************************************
*    @brief        获取 ZDT 电机实际相电流
**************************************************************************
*/
uint16_t modbus_zdt_get_phase_current(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return 0U;
    }
    return zdt->phase_current_ma;
}

/*************************************************************************
*    @brief        设置 ZDT 电机加速度
**************************************************************************
*/
BaseType_t modbus_zdt_set_accel(modbus_zdt_t *zdt, uint16_t accel)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    /* Ch0/Ch1 速度模式: 1-65535 RPM/s.
     * 统一上限校验 65535，下限不限制以支持 accel=0 直接启动。
     */
    if (accel > 65535U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->accel = accel;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取 ZDT 电机加速度
**************************************************************************
*/
uint16_t modbus_zdt_get_accel(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return 0U;
    }
    return zdt->accel;
}

/*************************************************************************
*    @brief        设置废针包裹脉冲数
**************************************************************************
*/
BaseType_t modbus_zdt_set_wrap_pulses(modbus_zdt_t *zdt, uint16_t pulses)
{
    if (zdt == NULL) {
        return pdFAIL;
    }
    if (pulses < 1U) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }

    zdt->waste_wrap_pulses = pulses;

    return pdPASS;
}

/*************************************************************************
*    @brief        获取废针包裹脉冲数
**************************************************************************
*/
uint16_t modbus_zdt_get_wrap_pulses(modbus_zdt_t *zdt)
{
    if (zdt == NULL) {
        return 0U;
    }
    return zdt->waste_wrap_pulses;
}

/*************************************************************************
*    @brief        获取转盘当前绝对针盒位置
*    @param        None
*    @retval       0xFF = 未校准 (需先执行回零到盒 0)
*    @retval       0 = 零位/校准位, 1-33 = 针盒 2~34
*    @note         全局变量 g_ch0_current_box，uint8_t 原子读取，线程安全。
*    @author       Antimomy
*    @date         2026/06/04
**************************************************************************
*/
uint8_t modbus_zdt_get_current_box(void)
{
    return g_ch0_current_box;
}

/*************************************************************************
*    @brief        查询转盘是否已通过零位传感器完成校准
*    @param        None
*    @retval       0 = 未校准（上电默认，或急停/停止后清零）
*    @retval       1 = 已校准（poll 校准模式成功时置位）
*    @note         全局持久标志，表示"曾经完成过零位校准"。
*                 急停/主动停止时与 g_ch0_current_box 同时失效 (CHG-044 §7.3)。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
uint8_t modbus_zdt_is_calibrated(void)
{
    return g_ch0_calibrated;
}

/*************************************************************************
*    @brief        外部设置转盘当前绝对针盒位置
*    @param        box 当前针盒编号 (0=零位, 1-34=针盒, 0xFF=未校准)
*    @retval       None
*    @note         用于上电后已知位置时跳过校准、或手动校正位置。
*                 传入 >= MODBUS_ZDT_BOX_COUNT 的值将被忽略。
*                 传入 0xFF 强制回到未校准状态。
*    @author       Antimomy
*    @date         2026/06/04
**************************************************************************
*/
void modbus_zdt_set_current_box(uint8_t box)
{
    if ((box < MODBUS_ZDT_BOX_COUNT) || (box == 0xFFU)) {
        g_ch0_current_box = box;
    }
}

/*************************************************************************
*    @brief        读取 ZDT 实时位置 (编码器反馈, 功能码 0x03)
*    @param        zdt       ZDT 实例指针 (须为 MODBUS_ZDT_CH1)
*    @param        position  输出: 32-bit 有符号位置值 (分辨率 0.1度)
*    @retval       pdPASS 读取成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         读取寄存器 0x0036 起的 3 个寄存器:
*                 regs[0] = 方向 (0x0000=CW, 0x0001=CCW)
*                 regs[1] = 位置高 16 位
*                 regs[2] = 位置低 16 位
*                 组合为 32-bit 有符号值。
*                 仅支持 CH1 (ZDT 废针包裹电机)。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
BaseType_t modbus_zdt_read_position(modbus_zdt_t *zdt, int32_t *position)
{
    uint16_t regs[3U];
    int result;
    modbus_rtu_master_t *ctx;

    if ((zdt == NULL) || (position == NULL)) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH1) {
        return pdFAIL;
    }

    ctx = &g_modbus_zdt1;

    /* R-8 并发保护 (零新增静态量): 与 modbus_zdt_waste_wrap_start/_stop 的
     * CH1 写事务共享 g_modbus_zdt1。写事务忙时本次阻塞读直接放弃, 返回
     * pdFAIL 让调用者自行重试, 不产生假位置值。仅只读该标志, 绝不回写。 */
    if (zdt->modbus_busy != 0U) {
        return pdFAIL;
    }

    result = modbus_rtu_master_read_holding_regs(ctx,
        MODBUS_ZDT_REG_POSITION, 3U, regs);
    if (result < 0) {
        return pdFAIL;
    }

    /* regs[0]=方向, regs[1]=高16位, regs[2]=低16位 */
    *position = (int32_t)(((uint32_t)regs[1U] << 16U) | regs[2U]);

    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT CH0 使能 (Emm 协议 0xF3)
*    @note         根据实测，ZDT 闭环步进电机必须先使能才能响应位置命令 (0xFD)。
*                 注意：HW Agent 分析文档指出 Emm 0xFD 位置模式无需先使能，
*                 但实测电机不转，怀疑文档与实际驱动器行为不符。
**************************************************************************
*/
BaseType_t modbus_zdt_enable_ch0(modbus_zdt_t *zdt)
{
    uint8_t cmd[5];

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        return pdFAIL;
    }

    /* 已使能，跳过 */
    if (zdt->ch0_enabled != 0U) {
        return pdPASS;
    }

    /* 帧格式: [Addr][0xF3][0x01][0x00][0x6B] */
    cmd[0] = zdt->slave_addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_ENABLE;
    cmd[2] = 0x01U;  /* 使能参数 */
    cmd[3] = 0x00U;  /* 保留字节 */
    cmd[4] = MODBUS_ZDT_EMM_TAIL_BYTE;

    if (!emm_ch_send_and_check(MODBUS_ZDT_CH0, cmd, (uint16_t)sizeof(cmd),
                               zdt->slave_addr, MODBUS_ZDT_EMM_FUNC_ENABLE,
                               0U, 0U, NULL)) {
        return pdFAIL;
    }

    zdt->ch0_enabled = 1U;
    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT CH0 失能 (Emm 协议 0xF4)
*    @note         失能后电机解除锁定，可手动转动。
**************************************************************************
*/
BaseType_t modbus_zdt_disable_ch0(modbus_zdt_t *zdt)
{
    uint8_t cmd[5];

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        return pdFAIL;
    }

    /* 已失能，跳过 */
    if (zdt->ch0_enabled == 0U) {
        return pdPASS;
    }

    /* 帧格式: [Addr][0xF4][0x00][0x00][0x6B] */
    cmd[0] = zdt->slave_addr;
    cmd[1] = 0xF4U;  /* 失能功能码 */
    cmd[2] = 0x00U;  /* 失能参数 */
    cmd[3] = 0x00U;  /* 保留字节 */
    cmd[4] = MODBUS_ZDT_EMM_TAIL_BYTE;

    if (!emm_ch_send_and_check(MODBUS_ZDT_CH0, cmd, (uint16_t)sizeof(cmd),
                               zdt->slave_addr, 0xF4U, 0U, 0U, NULL)) {
        return pdFAIL;
    }

    zdt->ch0_enabled = 0U;
    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT CH1 使能 (Emm 协议 0xF3, CHG-051 §2 A-4)
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH1)
*    @retval       pdPASS 使能命令发送成功
*    @retval       pdFAIL 参数无效、通信失败或无应答
*    @note         帧格式逐字取自 modbus_zdt_enable_ch0():
*                 [Addr][0xF3][0x01][0x00][0x6B]，需等待驱动器 ACK。
*                 原 Modbus 写法保留在函数体内注释中，禁止恢复编译分支。
*    @author       Code Agent
*    @date         2026/06/25
*    @date         2026/11/12 CHG-051: Modbus 0x10/0x00F3 → Emm 0xF3
**************************************************************************
*/
BaseType_t modbus_zdt_enable_ch1(modbus_zdt_t *zdt)
{
    uint8_t cmd[5];

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH1) {
        return pdFAIL;
    }

    /*
     * ==== 原实现（Modbus 0x10 写多寄存器 0x00F3，已由 Emm 0xF3 取代）====
     * MODBUS 功能码 0x10 写多寄存器, 起始地址 0x00F3, 2 个寄存器:
     * regs[0] = 0xAB01: 高字节 0xAB=固定前缀, 低字节 0x01=使能
     * regs[1] = 0x0000: 高字节 0x00=立即执行, 低字节保留
     *     regs[0] = 0xAB01U;
     *     regs[1] = 0x0000U;
     *     zdt->modbus_busy = 1U;
     *     result = modbus_rtu_master_write_multi_regs(modbus_ctx,
     *         0x00F3U, 2U, regs);
     *     zdt->modbus_busy = 0U;
     * ==== 现行实现见下方 Emm 0xF3 帧 ==== */

    emm_ch_flush_rx(MODBUS_ZDT_CH1);

    /* 帧格式: [Addr][0xF3][0x01][0x00][0x6B] */
    cmd[0] = zdt->slave_addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_ENABLE;
    cmd[2] = 0x01U;  /* 使能参数 */
    cmd[3] = 0x00U;  /* 保留字节 */
    cmd[4] = MODBUS_ZDT_EMM_TAIL_BYTE;

    if (!emm_ch_send_and_check(MODBUS_ZDT_CH1, cmd, (uint16_t)sizeof(cmd),
                               zdt->slave_addr, MODBUS_ZDT_EMM_FUNC_ENABLE,
                               0U, 0U, NULL)) {
        return pdFAIL;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT CH1 失能 (Emm 协议 0xF4, CHG-051 §2 A-4)
*    @param        zdt  ZDT 控制实例指针 (须为 MODBUS_ZDT_CH1)
*    @retval       pdPASS 失能命令发送成功
*    @retval       pdFAIL 参数无效、通信失败或无应答
*    @note         帧格式逐字取自 modbus_zdt_disable_ch0():
*                 [Addr][0xF4][0x00][0x00][0x6B]，需等待驱动器 ACK。
*                 失能后电机彻底释放轴（松轴），可手动自由转动。
*                 原 Modbus 写法保留在函数体内注释中，禁止恢复编译分支。
*    @author       Code Agent
*    @date         2026/06/25
*    @date         2026/11/12 CHG-051: Modbus 0x10/0x00F3 → Emm 0xF4
**************************************************************************
*/
BaseType_t modbus_zdt_disable_ch1(modbus_zdt_t *zdt)
{
    uint8_t cmd[5];

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH1) {
        return pdFAIL;
    }

    /*
     * ==== 原实现（Modbus 0x10 写多寄存器 0x00F3，已由 Emm 0xF4 取代）====
     * regs[0] = 0xAB00: 高字节 0xAB=固定前缀, 低字节 0x00=失能
     * regs[1] = 0x0000: 高字节 0x00=立即执行, 低字节保留
     *     regs[0] = 0xAB00U;
     *     regs[1] = 0x0000U;
     *     zdt->modbus_busy = 1U;
     *     result = modbus_rtu_master_write_multi_regs(modbus_ctx,
     *         0x00F3U, 2U, regs);
     *     zdt->modbus_busy = 0U;
     * ==== 现行实现见下方 Emm 0xF4 帧 ==== */

    emm_ch_flush_rx(MODBUS_ZDT_CH1);

    /* 帧格式: [Addr][0xF4][0x00][0x00][0x6B] */
    cmd[0] = zdt->slave_addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_DISABLE;
    cmd[2] = 0x00U;  /* 失能参数 */
    cmd[3] = 0x00U;  /* 保留字节 */
    cmd[4] = MODBUS_ZDT_EMM_TAIL_BYTE;

    if (!emm_ch_send_and_check(MODBUS_ZDT_CH1, cmd, (uint16_t)sizeof(cmd),
                               zdt->slave_addr, MODBUS_ZDT_EMM_FUNC_DISABLE,
                               0U, 0U, NULL)) {
        return pdFAIL;
    }

    return pdPASS;
}

/* ======== 私有函数实现 ======== */

/* ---- 转盘盒号换算私有函数 (BLK-036 / CHG-047) ---- */

/*************************************************************************
*    @brief        单向盒数 (沿 zdt->dir 方向从 from 到 to 需经过的盒位数)
*    @param        from_box  起始盒号 (内部 0-based, 0=零位)
*    @param        to_box    目标盒号 (内部 0-based, 0=零位)
*    @retval       0..(MODBUS_ZDT_BOX_COUNT-1); 0 表示目标即当前盒,
*                  返回 MODBUS_ZDT_BOX_COUNT-1 表示最坏单方向行程
*    @note         仅用于日志/诊断与最坏行程统计, 不参与脉冲换算。
*                 定义域 [0, 33], 中间量最大 34+33=67, uint8_t 不溢出。
*    @author       Antimomy
*    @date         2026/11/11
**************************************************************************
*/
static uint8_t rotary_forward_steps(uint8_t from_box, uint8_t to_box)
{
    return (uint8_t)((to_box + MODBUS_ZDT_BOX_COUNT - from_box)
                     % MODBUS_ZDT_BOX_COUNT);
}

/*************************************************************************
*    @brief        盒号对 -> 相对电机脉冲数 (绝对映射, 零漂移, 支持跨零回绕)
*    @param        from_box  起始盒号 (内部 0-based, 0=零位)
*    @param        to_box    目标盒号 (内部 0-based, 0=零位)
*    @retval       沿递增方向的相对脉冲数 = ΔP_abs; 单方向恒为正
*    @note         入参是"盒号对", 不是 Δk。必须用两个绝对值的差:
*                 同一目标盒号在任何历史路径下脉冲位置相同, 满圈零残差。
*                 禁止改成 (Δk×P+N/2)/N 的增量式 — 增量式逐盒走每圈 +2 脉冲
*                 (BLK-025: 753×34 = 25602 ≠ 25600)。
*                 调用方须保证 from_box != to_box, 否则返回 0 会被
*                 modbus_zdt_rotary_position() 拒绝。
*
*                 BLK-040 (CHG-051 同批修复): to_box < from_box 表示目标在
*                 绝对映射上跨过了零位, 直接相减会让 uint32 下溢成一个天文数字
*                 (例: from=30,to=2 得 4294946214 而不是 4518)。此处改为
*                 「一圈的总脉冲 - P_abs(from) + P_abs(to)」, 与 rotary_goto()
*                 的盒号语义 (0 是零位) 一致。
*                 注意: 基数是 MODBUS_ZDT_ROTARY_PULSES_ABS(MODBUS_ZDT_BOX_COUNT)
*                 即 34 盒对应的整圈脉冲, 不是 P 本身; 用 P 做基数会多出
*                 P_abs(34)-P_abs(0) 的舍入残差。
*    @author       Antimomy
*    @date         2026/11/11
*    @date         2026/11/12 BLK-040: 跨零回绕分支, 修复 uint32 下溢
**************************************************************************
*/
/* ---- Emm 协议私有函数 (CHG-051 §2 A-1: 通道参数化, 不再有 CH0 专用副本) ---- */

/*************************************************************************
*    @brief        Emm 清空接收缓冲区 (通道参数化)
*    @param        ch  目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @retval       None
*    @note         发送新命令前清空 UART 缓冲区中的残余数据。
*                 内部按 ch 选择 zdt_ch0_recv() / zdt_ch1_recv()。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_flush_rx() 参数化, CH0 行为不变
**************************************************************************
*/
static void emm_ch_flush_rx(modbus_zdt_ch_t ch)
{
    uint8_t dump[32];
    int avail;
    do {
        avail = (ch == MODBUS_ZDT_CH1)
                ? zdt_ch1_recv(dump, (uint16_t)sizeof(dump), 0U)
                : zdt_ch0_recv(dump, (uint16_t)sizeof(dump), 0U);
    } while (avail > 0);
}

/*************************************************************************
*    @brief        Emm 等待应答帧 (通道参数化)
*    @param        ch    目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        addr  从站地址
*    @param        func  功能码
*    @retval       true  收到有效应答
*    @retval       false 超时或数据无效
*    @note         轮询等待 [Addr][Func][0x02][0x6B] 应答帧。
*                 超时时间由 MODBUS_ZDT_EMM_ACK_TIMEOUT_MS 控制。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_wait_ack() 参数化, CH0 行为不变
**************************************************************************
*/
static uint8_t emm_ch_wait_ack(modbus_zdt_ch_t ch, uint8_t addr, uint8_t func)
{
    uint8_t rx[32];
    uint32_t elapsed_ms = 0U;

    while (elapsed_ms < MODBUS_ZDT_EMM_ACK_TIMEOUT_MS) {
        int got = (ch == MODBUS_ZDT_CH1)
                  ? zdt_ch1_recv(rx, (uint16_t)sizeof(rx), 10U)
                  : zdt_ch0_recv(rx, (uint16_t)sizeof(rx), 10U);
        if (got >= 4) {
            uint16_t i;
            for (i = 0U; (uint16_t)(i + 3U) < (uint16_t)got; i++) {
                if ((rx[i] == addr)
                    && (rx[i + 1U] == func)
                    && (rx[i + 2U] == MODBUS_ZDT_EMM_RESP_SUCCESS)
                    && (rx[i + 3U] == MODBUS_ZDT_EMM_TAIL_BYTE)) {
                    return 1U;
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10U));
        elapsed_ms += 10U;
    }

    return 0U;
}

/*************************************************************************
*    @brief        Emm 发送命令并等待应答 (通道参数化)
*    @param        ch    目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        cmd   命令帧数据
*    @param        len   命令帧长度
*    @param        addr  从站地址
*    @param        func  功能码
*    @retval       true  发送成功且收到有效应答
*    @retval       false 发送失败或应答超时
*    @note         组合发送、延迟、等待应答三步。
*                 CH0 持 g_rs485_ch0_mutex；CH1 无互斥量 (CHG-051 §2.5 A-7 本轮不做),
*                 由 CH1 控制实例的 modbus_busy 标志只读门控避免与采样并发。
*                 CH1 的 zdt_ch1_send() 失败返回 -1, 此处按长度不等判失败并向上传播 (契约 C-3)。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_send_and_check() 参数化
**************************************************************************
*/
static uint8_t emm_ch_send_and_check_once(modbus_zdt_ch_t ch, const uint8_t *cmd,
                                         uint16_t len, uint8_t addr, uint8_t func,
                                          uint8_t ch0_lock_held,
                                          uint8_t enforce_generation,
                                          uint32_t generation,
                                          uint32_t **pending_edge_baseline)
{
    uint8_t result;
    uint8_t start_allowed = 1U;
    uint8_t lock_acquired_here = 0U;
    int sent;

    if ((cmd == NULL) || (len == 0U)) {
        return 0U;
    }

    /* RS-485 CH0 互斥: 等待 sensor 读电流完成后才发命令 (仅 CH0 有互斥量) */
    if ((ch == MODBUS_ZDT_CH0) && (g_rs485_ch0_mutex != NULL)
        && (ch0_lock_held == 0U)) {
        if (xSemaphoreTake(g_rs485_ch0_mutex, pdMS_TO_TICKS(100U)) != pdPASS) {
            return 0U;
        }
        lock_acquired_here = 1U;
    }

    if ((ch == MODBUS_ZDT_CH0) && (enforce_generation != 0U)) {
        taskENTER_CRITICAL();
        start_allowed = ((g_ch0_stop_pending == 0U)
                         && (generation == g_ch0_motion_generation)) ? 1U : 0U;
        taskEXIT_CRITICAL();
        if (start_allowed == 0U) {
            if (lock_acquired_here != 0U) {
                xSemaphoreGive(g_rs485_ch0_mutex);
            }
            return 0U;
        }
    }

    /* CH0清RX必须与本次发送和ACK等待在同一互斥区，不能被急停ACK并发打断。 */
    if (ch == MODBUS_ZDT_CH0) {
        emm_ch_flush_rx(ch);
    }

    if ((ch == MODBUS_ZDT_CH0) && (pending_edge_baseline != NULL)
        && (*pending_edge_baseline != NULL)) {
        **pending_edge_baseline = bsp_exti_box_position_edge_total_get();
        *pending_edge_baseline = NULL;
    }

    sent = (ch == MODBUS_ZDT_CH1) ? zdt_ch1_send(cmd, len)
                                  : zdt_ch0_send(cmd, len);
    if (sent != (int)len) {
        if (lock_acquired_here != 0U) {
            xSemaphoreGive(g_rs485_ch0_mutex);
        }
        return 0U;
    }

    vTaskDelay(pdMS_TO_TICKS(1U));

    result = emm_ch_wait_ack(ch, addr, func);

    if (lock_acquired_here != 0U) {
        xSemaphoreGive(g_rs485_ch0_mutex);
    }

    return result;
}

/* CH0 commands use one initial transmission plus at most three retries.
 * CH1 retains its existing single-attempt behavior. */
static uint8_t emm_ch_send_and_check(modbus_zdt_ch_t ch, const uint8_t *cmd,
                                    uint16_t len, uint8_t addr, uint8_t func,
                                    uint8_t enforce_generation,
                                    uint32_t generation,
                                    uint32_t *edge_baseline)
{
    uint8_t retries;
    uint8_t result = 0U;
    uint32_t *pending_edge_baseline = edge_baseline;
    uint8_t max_retries = (ch == MODBUS_ZDT_CH0)
                          ? MODBUS_ZDT_EMM_MAX_RETRIES : 0U;

    for (retries = 0U; retries <= max_retries; retries++) {
        if ((retries > 0U) && (ch == MODBUS_ZDT_CH1)) {
            /* Discard a late ACK from the previous attempt before retransmission. */
            emm_ch_flush_rx(ch);
            LOG_WARN("[ZDT ACK] CH%u no ACK, retry %u/%u",
                     (unsigned int)ch, (unsigned int)retries,
                     (unsigned int)max_retries);
        }
        result = emm_ch_send_and_check_once(ch, cmd, len, addr, func, 0U,
                                            enforce_generation, generation,
                                            &pending_edge_baseline);
        if (result != 0U) {
            if (retries > 0U) {
                LOG_INFO("[ZDT ACK] CH%u ACK received after retry %u",
                         (unsigned int)ch, (unsigned int)retries);
            }
            return 1U;
        }
    }

    LOG_ERROR("[ZDT ACK] CH%u failed after %u attempts",
              (unsigned int)ch, (unsigned int)(max_retries + 1U));
    return 0U;
}

/*************************************************************************
*    @brief        Emm 发送速度模式命令 (通道参数化)
*    @param        ch         目标通道 (MODBUS_ZDT_CH0 / MODBUS_ZDT_CH1)
*    @param        addr       从站地址
*    @param        dir        方向 (0=CW, 非0=CCW)
*    @param        speed_rpm  速度 (RPM)
*    @param        acc        加速度档位 (0-255)
*    @param        sync_flag  同步标志 (0x00=立即, 0x01=缓存)
*    @retval       true  发送成功且收到应答
*    @retval       false 通信失败
*    @note         帧格式: [Addr][0xF6][Dir][SpeedHi][SpeedLo][Acc][Sync][0x6B]
*                 注意 speed_rpm 是 RPM, 不是 0.1RPM (CHG-051 §2.3)。
*    @author       Antimomy
*    @date         2026/06/03
*    @date         2026/11/12 CHG-051 §2 A-1: 由 emm_ch0_send_speed() 参数化
**************************************************************************
*/
static uint8_t emm_ch_send_speed(modbus_zdt_ch_t ch, uint8_t addr, uint8_t dir,
                                uint16_t speed_rpm, uint8_t acc,
                                 uint8_t sync_flag, uint32_t generation,
                                 uint32_t *edge_baseline)
{
    uint8_t cmd[8];

    cmd[0] = addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_SPEED;
    cmd[2] = (dir != 0U) ? 1U : 0U;
    cmd[3] = (uint8_t)((speed_rpm >> 8) & 0xFFU);
    cmd[4] = (uint8_t)(speed_rpm & 0xFFU);
    cmd[5] = acc;
    cmd[6] = sync_flag;
    cmd[7] = MODBUS_ZDT_EMM_TAIL_BYTE;

    return emm_ch_send_and_check(ch, cmd, (uint16_t)sizeof(cmd),
                                 addr, MODBUS_ZDT_EMM_FUNC_SPEED,
                                 (ch == MODBUS_ZDT_CH0) ? 1U : 0U, generation,
                                 edge_baseline);
}

/*************************************************************************
*    @brief        先取得CH0互斥，再arm双沿并立即发送回零速度帧
*    @param        addr       从站地址
*    @param        dir        方向 (0=CW, 非0=CCW)
*    @param        speed_rpm  速度 (RPM)
*    @param        acc        加速度档位 (0-255)
*    @param        sync_flag  同步标志 (0x00=立即, 0x01=缓存)
*    @retval       1 = 捕获已arm且命令收到有效应答；0 = 捕获/发送/应答失败
*    @note         pair arm发生在互斥锁获取后、UART发送紧前；失败路径disarm并释放互斥锁。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
static uint8_t emm_ch_send_home_speed(uint8_t addr, uint8_t dir,
                                      uint16_t speed_rpm, uint8_t acc,
                                      uint8_t sync_flag,
                                      uint32_t generation)
{
    uint8_t cmd[8];
    uint8_t result;
    BaseType_t stop_result;
    int sent;
    uint8_t retries;
    uint8_t max_retries = MODBUS_ZDT_EMM_MAX_RETRIES;

    cmd[0] = addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_SPEED;
    cmd[2] = (dir != 0U) ? 1U : 0U;
    cmd[3] = (uint8_t)((speed_rpm >> 8) & 0xFFU);
    cmd[4] = (uint8_t)(speed_rpm & 0xFFU);
    cmd[5] = acc;
    cmd[6] = sync_flag;
    cmd[7] = MODBUS_ZDT_EMM_TAIL_BYTE;

    if ((g_rs485_ch0_mutex != NULL)
        && (xSemaphoreTake(g_rs485_ch0_mutex, pdMS_TO_TICKS(100U)) != pdPASS)) {
        return 0U;
    }

    taskENTER_CRITICAL();
    result = ((g_ch0_stop_pending == 0U)
              && (generation == g_ch0_motion_generation)) ? 1U : 0U;
    taskEXIT_CRITICAL();
    if (result == 0U) {
        if (g_rs485_ch0_mutex != NULL) {
            xSemaphoreGive(g_rs485_ch0_mutex);
        }
        return 0U;
    }

    emm_ch_flush_rx(MODBUS_ZDT_CH0);
    LOG_INFO("[ZDT HOME DIAG] arming PD1/PD2 dual-sensor capture");
    if (bsp_exti_box_home_pair_arm() == 0U) {
        LOG_WARN("[ZDT HOME DIAG] capture rejected: DWT timebase unavailable");
        if (g_rs485_ch0_mutex != NULL) {
            xSemaphoreGive(g_rs485_ch0_mutex);
        }
        return 0U;
    }

    result = 0U;
    for (retries = 0U; retries <= max_retries; retries++) {
        if (retries > 0U) {
            /* Keep capture armed; clear only stale UART bytes before the retry. */
            emm_ch_flush_rx(MODBUS_ZDT_CH0);
            LOG_WARN("[ZDT HOME DIAG] speed ACK missing; retry %u/%u",
                     (unsigned int)retries, (unsigned int)max_retries);
        }
        sent = zdt_ch0_send(cmd, (uint16_t)sizeof(cmd));
        if (sent != (int)sizeof(cmd)) {
            LOG_WARN("[ZDT HOME DIAG] speed frame TX failed, attempt %u/%u",
                     (unsigned int)(retries + 1U),
                     (unsigned int)(max_retries + 1U));
            continue;
        }
        vTaskDelay(pdMS_TO_TICKS(1U));
        result = emm_ch_wait_ack(MODBUS_ZDT_CH0, addr,
                                 MODBUS_ZDT_EMM_FUNC_SPEED);
        if (result != 0U) {
            break;
        }
    }
    if (result == 0U) {
        /* 释放速度帧事务持有的锁，再统一走带 ACK 的停止入口。 */
        bsp_exti_box_home_pair_disarm();
        if (g_rs485_ch0_mutex != NULL) {
            xSemaphoreGive(g_rs485_ch0_mutex);
        }
        stop_result = emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, addr,
            MODBUS_ZDT_EMM_SYNC_IMMEDIATE);
        if (stop_result == pdPASS) {
            LOG_WARN("[ZDT HOME DIAG] speed ACK failed; stop ACK confirmed");
        } else {
            LOG_ERROR("[ZDT HOME DIAG] speed ACK and stop ACK failed");
        }
    } else if (g_rs485_ch0_mutex != NULL) {
        xSemaphoreGive(g_rs485_ch0_mutex);
    }
    modbus_zdt_home_diag_drain();
    return result;
}

/*************************************************************************
*    @brief        发送 Emm 停止帧并等待有效 ACK
*    @param        ch         目标通道
*    @param        addr       从站地址
*    @param        sync_flag  同步标志 (0x00=立即, 0x01=缓存)
*    @retval       pdPASS 收到停止 ACK
*    @retval       pdFAIL 发送失败或重试后仍未收到 ACK
*    @note         首次发送后最多额外重发 MODBUS_ZDT_EMM_MAX_RETRIES 次；CH0/CH1 停止场景共用此入口。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
static BaseType_t emm_ch_send_stop_with_retry(modbus_zdt_ch_t ch, uint8_t addr,
                                               uint8_t sync_flag)
{
    uint8_t cmd[5];
    uint8_t retries;
    uint8_t ack_received;
    uint8_t lock_acquired;

    cmd[0] = addr;
    cmd[1] = MODBUS_ZDT_EMM_FUNC_STOP;
    cmd[2] = 0x98U;
    cmd[3] = sync_flag;
    cmd[4] = MODBUS_ZDT_EMM_TAIL_BYTE;

    for (retries = 0U; retries <= MODBUS_ZDT_EMM_MAX_RETRIES; retries++) {
        lock_acquired = 0U;
        if ((ch == MODBUS_ZDT_CH0) && (g_rs485_ch0_mutex != NULL)) {
            if (xSemaphoreTake(g_rs485_ch0_mutex, pdMS_TO_TICKS(100U)) != pdPASS) {
                LOG_WARN("[ZDT STOP] CH0 mutex unavailable, attempt %u/%u",
                         (unsigned int)(retries + 1U),
                         (unsigned int)(MODBUS_ZDT_EMM_MAX_RETRIES + 1U));
                continue;
            }
            lock_acquired = 1U;
        }

        /* 清RX、TX和等待ACK作为同一CH0互斥事务，避免读电流抢走停止ACK。 */
        /* 清掉前次迟到的 ACK，避免把旧回包误认为本次发送的应答。 */
        emm_ch_flush_rx(ch);
        ack_received = emm_ch_send_and_check_once(ch, cmd, (uint16_t)sizeof(cmd),
            addr, MODBUS_ZDT_EMM_FUNC_STOP, lock_acquired, 0U, 0U, NULL);
        if (lock_acquired != 0U) {
            xSemaphoreGive(g_rs485_ch0_mutex);
        }
        if (ack_received != 0U) {
            if (retries > 0U) {
                LOG_INFO("[ZDT STOP] ACK received after retry %u",
                         (unsigned int)retries);
            }
            return pdPASS;
        }
        LOG_INFO("[ZDT STOP] no ACK, attempt %u/%u",
                 (unsigned int)(retries + 1U),
                 (unsigned int)(MODBUS_ZDT_EMM_MAX_RETRIES + 1U));
    }

    LOG_ERROR("[ZDT STOP] CH%u failed after %u attempts",
              (unsigned int)ch, (unsigned int)(MODBUS_ZDT_EMM_MAX_RETRIES + 1U));
    return pdFAIL;
}

/*************************************************************************
*    @brief        全部 ZDT 通道紧急停止
**************************************************************************
*/
void modbus_zdt_emergency_stop_all(void)
{
    BaseType_t ch0_stop_result;
    uint8_t ch0_stop_started = 1U;

    /*
     * Ch0: Emm 协议停止帧
     * Ch1: Emm 协议停止帧 (CHG-051 §2 A-5), 地址取 g_modbus_zdt1.slave_addr
     * 两个通道均经同一 ACK+重试接口发送；本 void API 用日志报告失败。
     * 原 CH1 实现（已由 Emm 0xFE 停止帧取代）：
     *   (void)modbus_rtu_master_write_single_reg(&g_modbus_zdt1,
     *       0x00FEU, 0x9800U);
     */
    modbus_zdt_ch0_stop_begin();
    bsp_exti_box_home_pair_disarm();
    bsp_exti_box_zero_event_clear();
    ch0_stop_result = emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0,
        MODBUS_ZDT_DEFAULT_ADDR, MODBUS_ZDT_EMM_SYNC_IMMEDIATE);
    if (ch0_stop_result != pdPASS) {
        LOG_ERROR("[ZDT ESTOP] CH0 stop ACK failed; stop unconfirmed");
    }
    if (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH1, g_modbus_zdt1.slave_addr,
            MODBUS_ZDT_EMM_SYNC_IMMEDIATE) != pdPASS) {
        LOG_ERROR("[ZDT ESTOP] CH1 stop ACK failed; stop unconfirmed");
    }

    /* 急停后校准状态与盒位信念同时失效, 需重新回零 (CHG-044 §7.3) */
    g_ch0_current_box = 0xFFU;
    g_ch0_calibrated  = 0U;
    if (ch0_stop_started != 0U) {
        modbus_zdt_ch0_stop_end((ch0_stop_result == pdPASS) ? 0U : 1U);
    }
}

/*************************************************************************
*    @brief        ZDT 转盘电机停止 (CH0 专用)
*    @param        zdt  ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @retval       pdPASS 停止命令发送成功
*    @retval       pdFAIL 参数无效或通信失败
*    @note         通过 RS-485 直接发送 Emm 停止帧。
*                 任何状态均可调用，调用后状态强制置为 IDLE。
*                 主动停止会打断未完成的运动，盒位信念失效，按 CHG-044 §7.3
*                 将 g_ch0_current_box 置 0xFF 并清 g_ch0_calibrated；
*                 恢复使用前必须先 rotary_goto(0) 重新回零校准。
*    @author       Antimomy
*    @date         2026/06/03
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_stop(modbus_zdt_t *zdt)
{
    if (zdt == NULL) return pdFAIL;
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) return pdFAIL;
    modbus_zdt_ch0_stop_begin();
    bsp_exti_box_home_pair_disarm();
    bsp_exti_box_zero_event_clear();
    if (emm_ch_send_stop_with_retry(MODBUS_ZDT_CH0, zdt->slave_addr,
                                    MODBUS_ZDT_EMM_SYNC_IMMEDIATE) != pdPASS) {
        LOG_INFO("[ZDT CH0 STOP] failed: no ACK after retries");
        zdt->ch0_aging_active = 0U;
        zdt->ch0_is_timed = 0U;
        zdt->ch0_need_offset = 0U;
        zdt->ch0_move_steps = 0U;
        zdt->ch0_home_sensor_state = 0U;
        zdt->state = MODBUS_ZDT_FAULT;
        g_ch0_current_box = 0xFFU;
        g_ch0_calibrated = 0U;
        modbus_zdt_ch0_stop_end(1U);
        return pdFAIL;
    }
    zdt->ch0_aging_active = 0U;
    zdt->ch0_is_timed     = 0U;
    zdt->ch0_need_offset = 0U;
    zdt->state           = MODBUS_ZDT_IDLE;
    zdt->ch0_move_steps  = 0U;
    zdt->ch0_edge_count  = 0U;

    /* 主动停止打断运动, 盒位信念失效 (CHG-044 §7.3), 需重新回零 */
    g_ch0_current_box = 0xFFU;
    g_ch0_calibrated  = 0U;
    modbus_zdt_ch0_stop_end(0U);

    return pdPASS;
}

/*************************************************************************
*    @brief        ZDT CH0 连续旋转模式启动（老化测试）
*    @param        zdt          ZDT 控制实例指针（须为 MODBUS_ZDT_CH0）
*    @param        duration_ms  老化持续时长 (ms)
*    @retval       pdPASS 启动成功
*    @retval       pdFAIL 参数无效或电机忙
*    @note         发送 Emm 速度命令使电机持续旋转，定时到期后自动停止。
*                 老化模式下 modbus_zdt_poll 不依赖传感器判断停止。
*    @author       Antimomy
*    @date         2026/06/12
**************************************************************************
*/
BaseType_t modbus_zdt_rotary_aging_start(modbus_zdt_t *zdt, uint32_t duration_ms)
{
    uint32_t motion_generation;

    if (zdt == NULL) {
        return pdFAIL;
    }
    if (zdt->ch != (uint8_t)MODBUS_ZDT_CH0) {
        return pdFAIL;
    }
    if (zdt->state == MODBUS_ZDT_BUSY) {
        return pdFAIL;
    }
    if (duration_ms == 0UL) {
        return pdFAIL;
    }
    if (modbus_zdt_ch0_start_prepare(&motion_generation) != pdPASS) {
        LOG_WARN("[ZDT CH0 AGING] rejected while stop is pending");
        return pdFAIL;
    }

    LOG_INFO("[ZDT CH0 AGING] ENTRY: duration=%lu ms, speed=%u RPM, accel=%u",
             (unsigned long)duration_ms, zdt->speed_hz, (unsigned int)zdt->accel);

    /* 发送 Emm 速度模式命令启动持续旋转。
     * 方向唯一来源 = zdt->dir (BLK-035 裁定「2 a」: 老化并入统一方向源)。
     * zdt->dir 在 init (:318) / 配置加载 (:367) 处已套过 CHG-042 整机取反,
     * 此处再套 FLIP 会把取反抹掉 → 严禁写成 FLIP(...) 形式。 */
    if (!emm_ch_send_speed(MODBUS_ZDT_CH0, zdt->slave_addr, zdt->dir,
                           zdt->speed_hz, (uint8_t)zdt->accel,
                           MODBUS_ZDT_EMM_SYNC_IMMEDIATE, motion_generation,
                           NULL)) {
        LOG_INFO("[ZDT CH0 AGING] FAIL: emm_ch_send_speed returned 0");
        zdt->state = MODBUS_ZDT_FAULT;
        return pdFAIL;
    }

    LOG_INFO("[ZDT CH0 AGING] emm_ch_send_speed SUCCESS, setting aging timer");

    /* 记录老化状态，poll() 将使用定时模式在 duration_ms 后自动停止 */
    zdt->ch0_is_timed     = 1U;
    zdt->travel_time_ms   = xTaskGetTickCount() + pdMS_TO_TICKS(duration_ms);
    zdt->ch0_aging_active = 1U;
    if (modbus_zdt_ch0_start_commit(zdt, motion_generation) != pdPASS) {
        LOG_ERROR("[ZDT CH0 AGING] start cancelled by concurrent emergency stop");
        return pdFAIL;
    }

    LOG_INFO("[ZDT CH0 AGING] STARTED: deadline tick=%lu",
             (unsigned long)zdt->travel_time_ms);

    return pdPASS;
}

/* ======== RS-485 收发回调函数 ======== */

/*************************************************************************
*    @brief        ZDT CH0 RS-485 发送回调
**************************************************************************
*/
static int zdt_ch0_send(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return 0;
    }

    rs485_send(RS485_CH0, data, len);

    return (int)len;
}

/*************************************************************************
*    @brief        ZDT CH0 RS-485 接收回调
**************************************************************************
*/
static int zdt_ch0_recv(uint8_t *buf, uint16_t max_len, uint32_t timeout_ms)
{
    int got;
    if ((buf == NULL) || (max_len == 0U)) {
        return 0;
    }

    got = (int)rs485_recv(RS485_CH0, buf, max_len, timeout_ms);
    return got;
}

/*************************************************************************
*    @brief        ZDT CH1 RS-485 发送回调
**************************************************************************
*/
static int zdt_ch1_send(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return 0;
    }

    if (rs485_send(RS485_CH1, data, len) != 0) {
        return -1;  /* 发送失败，由 modbus_rtu 层做 MODBUS_RTU_ERR_SEND 处理 */
    }

    return (int)len;
}

/*************************************************************************
*    @brief        ZDT CH1 RS-485 接收回调
**************************************************************************
*/
static int zdt_ch1_recv(uint8_t *buf, uint16_t max_len, uint32_t timeout_ms)
{
    int got;
    if ((buf == NULL) || (max_len == 0U)) {
        return 0;
    }

    got = (int)rs485_recv(RS485_CH1, buf, max_len, timeout_ms);
    return got;
}

/*************************************************************************
*    @brief        诊断：扫描 MODBUS 从站地址 0x01~0x07
*    @note         读寄存器 0x003A(运行状态)，找到即打印地址和状态值。
*                  扫描完成后恢复为默认地址 MODBUS_ZDT_DEFAULT_ADDR。
**************************************************************************
*/
void modbus_zdt_diag_scan_addr(void)
{
    uint8_t addr;

    LOG_INFO("[ZDT-DIAG] scanning MODBUS addr 0x01~0x07...");
    for (addr = 1U; addr <= 7U; addr++) {
        uint16_t status_reg = 0xFFFFU;
        int      r;

        g_modbus_zdt1.slave_addr = addr;
        r = modbus_rtu_master_read_holding_regs(&g_modbus_zdt1,
                0x003AU, 1U, &status_reg);
        if (r >= 0) {
            LOG_INFO("[ZDT-DIAG] FOUND ZDT at addr=0x%02X status=0x%04X",
                     (unsigned int)addr, (unsigned int)status_reg);
        }
    }
    g_modbus_zdt1.slave_addr = MODBUS_ZDT_DEFAULT_ADDR;
    LOG_INFO("[ZDT-DIAG] scan done, restore addr=0x%02X",
             (unsigned int)MODBUS_ZDT_DEFAULT_ADDR);
}
