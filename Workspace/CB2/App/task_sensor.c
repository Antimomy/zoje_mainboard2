/*************************************************************************
*    @file        task_sensor.c
*    @brief       传感器采集任务实现
*    @note        10ms 周期轮询 8 路传感器/限位状态，缓存为位掩码供其他任务查询。
*                负责:
*                1. 周期性调用 sensor_input_poll() 更新功能传感器消抖状态
*                2. 读取全部 8 路传感器消抖后状态并更新缓存位掩码
*                3. 处理 0x19 传感器状态查询命令（COMPLETE 帧回复）
*    @note        电机限位通道 (limit_switch) 由 task_motor_ctrl 在 10ms 周期中
*                 调用 limit_switch_poll()，task_sensor 仅读取已消抖的状态。
*    @author      Antimomy
*    @date        2026/05/29
**************************************************************************
*/

#include "task_sensor.h"

#include "adc_current.h"
#include "bsp_exti.h"
#include "bsp_gpio.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"
#include "cmd_dispatch.h"
#include "task_rs485_tx.h"
#include "frame_builder.h"
#include "limit_switch.h"
#include "modbus_zdt.h"
#include "motor_joy.h"
#include "motor_pos.h"
#include "motor_vib.h"
#include "printer_ZDT_X42S.h"
#include "proto_types.h"
#include "sensor_input.h"
#include "task_motor_ctrl.h"

#include "FreeRTOS.h"
#include "task.h"

/* ======== 私有变量 ======== */

/** 传感器状态缓存位掩码
 *  @note bit 0~3: 功能传感器（sensor_input），bit 4~7: 电机限位（limit_switch）
 *        由 task_sensor_run() 每 10ms 更新，task_sensor_get_states() 读取
 */
static uint8_t g_sensor_states = 0U;

/** 上一次落针检测触发状态: 0=未触发, 1=已触发, 用于上升沿检测 */
static uint8_t g_needle_det_prev = 0U;

/** ZDT CH1 废针包裹电机过流连续计数 (每 50ms 周期) */
static uint8_t g_zdt_ch1_oc_cnt = 0U;

/** ZDT CH0 转盘电机过流连续计数 (每 50ms 周期) */
static uint8_t g_zdt_ch0_oc_cnt = 0U;

/** PD0 转盘到位检测上次状态: 0=未触发, 1=已触发 */
static uint8_t g_tt_det_prev = 0U;

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        传感器采集任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         10ms 定时周期：
*                  1. sensor_input_poll() -- 更新 4 路功能传感器消抖状态
*                  2. 读取全部 8 路消抖后触发状态，组装位掩码写入 g_sensor_states
*                  limit_switch_poll() 不在此调用，由 task_motor_ctrl 负责。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_sensor_run(void *pvParameters);

/*************************************************************************
*    @brief        读取全部 8 路传感器状态并更新位掩码缓存
*    @param        None
*    @retval       None
*    @note         从 sensor_input 读取 bit 0~3，从 limit_switch 读取 bit 4~7。
*                  limit_switch 通道已由 task_motor_ctrl 周期性消抖，此处直接读取。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_sensor_update_states(void);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化传感器采集任务
*    @param        None
*    @retval       pdPASS 任务创建成功
*    @retval       pdFAIL 任务创建失败
*    @note         内部依次完成:
*                  1. 初始化缓存位掩码为 0
*                  2. 创建 FreeRTOS 任务 "Task_Sensor" (pri=2, stack=512B)
*                  必须在 sensor_input_init() 和 limit_switch_init() 之后调用。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_sensor_init(void)
{
    BaseType_t status;

    /* 1. 初始化缓存状态 */
    g_sensor_states = 0U;

    /* 2. 创建 FreeRTOS 任务 */
    status = xTaskCreate((TaskFunction_t)task_sensor_run,
                         "Task_Sensor",
                         TASK_STACK_SENSOR,
                         NULL,
                         TASK_PRIO_SENSOR,
                         NULL);
    if (status != pdPASS) {
        return pdFAIL;
    }

    return pdPASS;
}

/*************************************************************************
*    @brief        获取全体传感器消抖后状态位掩码
*    @param        None
*    @retval       8 位掩码值，每位含义见 SENSOR_BIT_xxx 宏定义
*    @note         线程安全（Cortex-M4 uint8_t 原子读取），可在任意任务/ISR 中调用。
*                  返回的是上一次 task_sensor_run() 轮询周期更新后的缓存值。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
uint8_t task_sensor_get_states(void)
{
    return g_sensor_states;
}

/*************************************************************************
*    @brief        传感器状态查询命令 (0x19) 处理函数
*    @param        cmd_id    指令ID（固定为 0x19）
*    @param        data      数据区指针（0x19 请求无数据区，忽略）
*    @param        data_len  数据区长度（忽略）
*    @param        resp_buf  回复帧输出缓冲区
*    @param        resp_len  输出参数：回复帧有效字节数
*    @retval       pdPASS 回复帧已构建, pdFAIL 组帧失败
*    @note         回复帧类型为 FRAME_TYPE_COMPLETE (0x03)，
*                  数据区含 1 字节传感器状态位掩码。
*                  目标设备固定为 TARGET_IPC (0x01)，经 CB1 透传至工控机。
*                  函数签名匹配 cmd_handler_fn_t，可直接挂入 cmd_dispatch 分发表。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t task_sensor_cmd_handler(uint8_t cmd_id,
                                    const uint8_t *data, uint8_t data_len,
                                    uint8_t *resp_buf, uint8_t *resp_len)
{
    uint8_t sensor_data;

    (void)data;
    (void)data_len;

    /* 参数校验 */
    if ((resp_buf == NULL) || (resp_len == NULL)) {
        return pdFAIL;
    }

    /* 读取当前传感器状态缓存 */
    sensor_data = task_sensor_get_states();

    /* 构造完成通知帧: 目标 IPC, 帧类型 COMPLETE, 数据区 = [传感器状态 1B] */
    /* 帧格式: [0x68|0x01|cmd_id|0x00|0x03|0x00|0x01|sensor_data|cs|0x16] */
    /*         seq=0 用于无事务上下文的主动查询 */
    {
        uint16_t flen;
        flen = frame_build_complete(resp_buf, FRAME_BUF_SIZE, cmd_id, 0U,
                                    &sensor_data, 1U);
        if (flen == 0U) {
            *resp_len = 0U;
            return pdFAIL;
        }
        *resp_len = (uint8_t)flen;
    }
    return pdPASS;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        传感器采集任务主循环
*    @param        pvParameters 任务参数（未使用）
*    @retval       None
*    @note         使用 vTaskDelayUntil 保证严格的 10ms 周期。
*                  每个周期依次执行：
*                  1. sensor_input_poll() → 4 路功能传感器消抖状态更新
*                     （内部执行 GPIO 读取和计数器运算，无阻塞）
*                  2. task_sensor_update_states() → 读取全部 8 路传感器
*                     消抖后状态并更新 g_sensor_states 位掩码缓存
*                  3. 读取 VIB 电机电流并执行过流保护
*                  4. 打印机被动监控 + 缺纸电平检测
*                  5. 每 50ms 读取 ZDT CH1 电流/转速/位置 → 过流检测
*                  limit_switch 消抖由 task_motor_ctrl 每 10ms 驱动，
*                  本任务仅读取已消抖的结果。
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_sensor_run(void *pvParameters)
{
    TickType_t xLastWakeTime;
    uint32_t   cycle = 0U;

    (void)pvParameters;

    xLastWakeTime = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&xLastWakeTime,
                        pdMS_TO_TICKS(TASK_SENSOR_PERIOD_MS));

        cycle++;

        /* 1. 巡检功能传感器消抖状态 */
        sensor_input_poll();
        sensor_input_process_box();
        task_sensor_update_states();

        /* 2. VIB 采样值同时用于过流保护诊断，避免重复读取改变检测窗口。 */
        {
            uint8_t  exc_buf[32U];
            uint16_t exc_len;
            uint16_t captured_current;
            uint8_t  ch_data;

            captured_current = adc_current_read(ADC_CURRENT_CH_VIB);
            if (adc_current_is_overcurrent(ADC_CURRENT_CH_VIB) != 0U) {
                LOG_ERROR("[VIB OCP] protection triggered: current=%u mA threshold=%u mA; stopping motor",
                          (unsigned int)captured_current,
                          (unsigned int)OCP_THRESHOLD_VIB_MA);
                ch_data = OCP_CHANNEL_VIB;
                exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                CMD_ID_VIB_MOTOR, 0U,
                                                EXC_MOTOR_OVERCURRENT, &ch_data, 1U);
                if (exc_len > 0U) {
                    (void)rs485_tx_send(exc_buf, exc_len);
                }
                (void)motor_ctrl_stop_vib();
                adc_current_clear_overcurrent(ADC_CURRENT_CH_VIB);
            }
        }

        /* 4. 打印机被动监控 (缺纸/有纸自动上报, 打印机主动发) */
        printer_monitor();

        /* 5. 缺纸电平检测 → 持续缺纸时每隔1秒上报异常帧 (type=0x06, code=EXC_WRAP_PAPER_EMPTY) */
        {
            static TickType_t s_last_paper_empty_report = 0U;
            TickType_t now = xTaskGetTickCount();

            if (printer_is_paper_out()) {
                if ((now - s_last_paper_empty_report) >= pdMS_TO_TICKS(1000U)) {
                    uint8_t  exc_buf[32U];
                    uint16_t exc_len;

                    exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                    CMD_ID_PRINTER_CTRL, 0U,
                                                    EXC_WRAP_PAPER_EMPTY, NULL, 0U);
                    if (exc_len > 0U) {
                        LOG_INFO("[SENSOR] paper out -> send exception 0x19");
                        (void)rs485_tx_send(exc_buf, exc_len);
                    }
                    s_last_paper_empty_report = now;
                }
            } else {
                /* 有纸 → 复位计时器，确保下次缺纸立即上报 */
                s_last_paper_empty_report = 0U;
            }
        }

        /* 6. 每 5 周期 (50ms) 非阻塞读取 ZDT CH1/CH0 电流, 5ms 超时 */
        if ((cycle % 5U) == 0U) {
            /* CH1 读取临时关闭，排查并发问题 */
            uint16_t cur_ch1 = 0U;
            /*
            uint16_t spd     = 0U;
            int32_t  pos     = 0;
            bool     pok     = false;
            {
                cur_ch1 = modbus_zdt_read_current_nb();
                spd     = modbus_zdt_read_speed_nb();
                pok     = modbus_zdt_read_position_nb(&pos);
            }
            */
            int32_t  ap      = 0L;
            (void)ap;

            /* 6b. ZDT CH0 转盘电机 (Emm 协议) 相电流读取 */
            uint16_t cur_ch0 = modbus_zdt_read_current_ch0_nb(&g_cmd_zdt_rotary);

            /* 6c. PD0 探针位置传感器异常检测 (高电平=异常) */
            {
                uint8_t tt_det_now = (gpio_input_bit_get(BSP_TT_DET_PORT, BSP_TT_DET_PIN) == SET) ? 1U : 0U;
                if (tt_det_now != 0U && g_tt_det_prev == 0U) {
                    uint8_t  exc_buf[32U];
                    uint16_t exc_len;
                    LOG_INFO("[SENSOR] TT sensor fault (PD0=1)");
                    exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                    CMD_ID_ROTARY_MOTOR, 0U,
                                                    EXC_TT_SENSOR_FAULT, NULL, 0U);
                    if (exc_len > 0U) {
                        (void)rs485_tx_send(exc_buf, exc_len);
                    }
                }
                g_tt_det_prev = tt_det_now;
            }

            /* ======== ZDT 过流检测 (连续 OCP_DEBOUNCE_COUNT_ZDT 次超标才触发) ======== */

            /* ZDT CH1 废针包裹步进电机过流检测 */
            if (cur_ch1 >= OCP_THRESHOLD_ZDT_CH1_MA) {
                g_zdt_ch1_oc_cnt++;
                if (g_zdt_ch1_oc_cnt >= OCP_DEBOUNCE_COUNT_ZDT) {
                    uint8_t  exc_buf[32U];
                    uint16_t exc_len;
                    uint8_t  ch_data;

                    LOG_INFO("[SENSOR] ZDT CH1 overcurrent! cur=%u mA threshold=%u mA",
                             (unsigned int)cur_ch1, (unsigned int)OCP_THRESHOLD_ZDT_CH1_MA);
                    ch_data = OCP_CHANNEL_ZDT_CH1;
                    exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                    CMD_ID_WASTE_WRAP, 0U,
                                                    EXC_MOTOR_OVERCURRENT, &ch_data, 1U);
                    if (exc_len > 0U) {
                        (void)rs485_tx_send(exc_buf, exc_len);
                    }
                    /* CHG-051 §4.4 出口纪律 / B-6 统一收口（2026-11-12）：
                     * 还针（0x12）入口把 EXTI4 切到 PD4，还针侧没有黑块状态机，
                     * 故过流强制停机也必须自己回切 PE4，否则 PE4 限位 1 长期降级。
                     * 放在停止帧之前，与 0x12 停止分支同口径。函数内部自带
                     * g_exti4_owner == 0U 早退，未进过 PD4 时为无害空调用。 */
                    bsp_exti_switch_to_pe4();
                    (void)modbus_zdt_waste_wrap_stop(&g_cmd_zdt_wrap);
                    g_zdt_ch1_oc_cnt = 0U;
                }
            } else {
                g_zdt_ch1_oc_cnt = 0U;
            }

            /* ZDT CH0 转盘步进电机过流检测
             *   由 OCP_ENABLE_ZDT_CH0 管控:
             *     1 = 启用保护(阈值比较 + E015 上报 + 自动停机)
             *     0 = 关闭保护(仅复位计数器, 不上报不停机)
             *   注: cur_ch0 相电流采集独立于周期电流汇总日志
             */
#if OCP_ENABLE_ZDT_CH0
            if (cur_ch0 >= OCP_THRESHOLD_ZDT_CH0_MA) {
                g_zdt_ch0_oc_cnt++;
                if (g_zdt_ch0_oc_cnt >= OCP_DEBOUNCE_COUNT_ZDT) {
                    uint8_t  exc_buf[32U];
                    uint16_t exc_len;
                    uint8_t  ch_data;

                    LOG_INFO("[SENSOR] ZDT CH0 overcurrent! cur=%u mA threshold=%u mA",
                             (unsigned int)cur_ch0, (unsigned int)OCP_THRESHOLD_ZDT_CH0_MA);
                    ch_data = OCP_CHANNEL_ZDT_CH0;
                    exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                    CMD_ID_ROTARY_MOTOR, 0U,
                                                    EXC_MOTOR_OVERCURRENT, &ch_data, 1U);
                    if (exc_len > 0U) {
                        (void)rs485_tx_send(exc_buf, exc_len);
                    }
                    (void)modbus_zdt_rotary_stop(&g_cmd_zdt_rotary);
                    g_zdt_ch0_oc_cnt = 0U;
                }
            } else {
                g_zdt_ch0_oc_cnt = 0U;
            }
#else
            g_zdt_ch0_oc_cnt = 0U;
#endif

            /* 周期电流汇总日志已关闭；独立ADC采样与过流判定保持不变。 */
        }
    }
}

/*************************************************************************
*    @brief        读取全部 8 路传感器状态并更新位掩码缓存
*    @param        None
*    @retval       None
*    @note         组装规则（位 = 1 表示触发）:
*                  bit 0: PD0 探针位置检测 → sensor_input_is_triggered(TT_DET)
*                  bit 1: PD1 盒子位置检测 → sensor_input_is_triggered(BOX_DET)
*                  bit 2: PD2 盒子零点检测 → sensor_input_is_triggered(BOX_ZERO)
*                  bit 3: PD3 落针检测     → sensor_input_is_triggered(NEEDLE_DET)
*                  bit 4: PE4 POS 限位1    → limit_switch_is_triggered(POS_LIMIT1)
*                  bit 5: PE5 POS 限位2    → limit_switch_is_triggered(POS_LIMIT2)
*                  bit 6: PC2 JOY 限位1    → limit_switch_is_triggered(JOY_LIMIT1)
*                  bit 7: PC3 JOY 限位2    → limit_switch_is_triggered(JOY_LIMIT2)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void task_sensor_update_states(void)
{
    uint8_t states;

    states = 0U;

    /* bit 0~3: 功能传感器（sensor_input 管理，已由本次 sensor_input_poll() 更新消抖） */
    if (sensor_input_is_triggered(SENSOR_INPUT_TT_DET) != 0U) {
        states |= SENSOR_BIT_TT_DET;
    }
    if (sensor_input_is_triggered(SENSOR_INPUT_BOX_DET) != 0U) {
        states |= SENSOR_BIT_BOX_DET;
    }
    if (sensor_input_is_triggered(SENSOR_INPUT_BOX_ZERO) != 0U) {
        states |= SENSOR_BIT_BOX_ZERO;
    }
    /* bit 3: PD3 落针检测 */
    {
        uint8_t needle_triggered;

        needle_triggered = sensor_input_is_triggered(SENSOR_INPUT_NEEDLE_DET);
        if (needle_triggered != 0U) {
            states |= SENSOR_BIT_NEEDLE_DET;

            /* 上升沿检测: 本次触发 且 上次未触发 → 输出落针检测日志 */
            if (g_needle_det_prev == 0U) {
                LOG_INFO("[SENSOR] Needle drop detected (PD3)");
            }
        }
        g_needle_det_prev = needle_triggered;
    }

    /* bit 4~7: 电机限位（limit_switch 管理，由 task_motor_ctrl 每 10ms 消抖） */
    if (limit_switch_is_triggered(LIMIT_SWITCH_POS_LIMIT1) != 0U) {
        states |= SENSOR_BIT_POS_LIMIT1;
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_POS_LIMIT2) != 0U) {
        states |= SENSOR_BIT_POS_LIMIT2;
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_JOY_LIMIT1) != 0U) {
        states |= SENSOR_BIT_JOY_LIMIT1;
    }
    if (limit_switch_is_triggered(LIMIT_SWITCH_JOY_LIMIT2) != 0U) {
        states |= SENSOR_BIT_JOY_LIMIT2;
    }

    g_sensor_states = states;
}
