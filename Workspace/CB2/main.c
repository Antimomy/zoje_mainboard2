#include "adc_current.h"
#include "bsp_adc.h"
#include "bsp_clock.h"
#include "bsp_exti.h"
#include "bsp_gpio.h"
#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"

#include "FreeRTOS.h"
#include "timers.h"

#include "limit_switch.h"
#include "printer_dp900.h"
#include "rs485_multi.h"
#include "sensor_input.h"
#include "task_motor_ctrl.h"
#include "task_protocol.h"
#include "task_rs485.h"
#include "task_rs485_tx.h"
#include "task_sensor.h"
#include "task_autonomous.h"
#include "task_patch_needle.h"
#include "task_print.h"

#include "frame_builder.h"
#include "cmd_dispatch.h"
#include "modbus_zdt.h"
#include "proto_types.h"

#include "ota.h"
#include "print_code.h"

#include "SEGGER_RTT.h"

#include "FreeRTOS.h"
#include "task.h"

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        vApplicationIdleHook -- FreeRTOS空闲任务钩子
*    @param        None
*    @retval       None
*    @note         在空闲任务中喂狗，确保系统正常运行时不触发复位
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static TimerHandle_t g_iwdg_timer = NULL;

static void iwdg_timer_cb(TimerHandle_t xTimer)
{
    (void)xTimer;
    bsp_iwdg_feed();
}

void vApplicationIdleHook(void)
{
    bsp_iwdg_feed();
}

/*************************************************************************
*    @brief        main函数 -- CB2 固件入口
*    @param        None
*    @retval       返回值（正常情况不会返回）
*    @note         初始化序列（15 阶段）:
*                  0. RTT 日志初始化
*                  1. 时钟配置 (HXTAL 8MHz -> PLL -> 120MHz) + 输出系统时钟
*                  2. GPIO 安全态初始化 (所有电机输出低，限位/传感器带上拉输入)
*                  3. IWDG 看门狗使能
*                  4. USART2 预初始化 (485 Ch2 与 CB1 通信, 115200bps)
*                  5. rs485_multi_init() 多路 RS-485 通道初始化
*                     (USART0/1/2/UART3: ZDT#1/Ch0, ZDT#2/Ch1, CB1/Ch2, 打印机/Ch3)
*                  6. printer_init() 热敏打印机初始化 (UART3, 9600bps)
*                  7. task_rs485_init() RS-485 接收任务创建
*                     (帧解析 + 环形缓冲区消费，内部创建帧消息队列)
*                  8. task_protocol_init() 协议处理任务创建
*                     (帧验证 + 命令分派 + 回复发送)
*                  9. limit_switch_init() 限位开关模块初始化
*                  10. task_motor_ctrl_init() 电机控制任务创建
*                     (10ms周期，内部调用 limit_switch_poll() + 电机状态机)
*                  11. vTaskStartScheduler() FreeRTOS 调度器启动
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/

/*************************************************************************
*    @brief        开机转盘回零任务（一次性）
*    @note         等待传感器就绪 → 检查 PD0 → 回零到盒 0 → 自删除
**************************************************************************
*/
static void rotary_home_task(void *pvParameters)
{
    (void)pvParameters;

    /* 调度器已启动，立即喂狗确保 watchdog 不会在任务启动过程中超时 */
    bsp_iwdg_feed();

    /* 开机版本号打印，必须在任何其他日志之前 */
    LOG_INFO("[FW] Version: V%u.%u.%u", (unsigned int)CB2_FW_VERSION_MAJOR, (unsigned int)CB2_FW_VERSION_MINOR, (unsigned int)CB2_FW_VERSION_PATCH);

    /* 启动 IWDG 喂狗定时器（不能在调度器启动前调用 xTimerStart） */
    if (g_iwdg_timer != NULL) {
        (void)xTimerStart(g_iwdg_timer, 0U);
        LOG_INFO("[BOOT] IWDG timer started OK (200ms period)");
    }

    /* === 新增：延迟初始化（原在 main.c 预调度器阶段，移到这里释放预调度器堆） === */
    LOG_INFO("[BOOT] Delayed init: task_print_init...");
    if (task_print_init() != pdPASS) {
        LOG_INFO("[BOOT] Delayed init: task_print_init FAILED");
    }
    LOG_INFO("[BOOT] Delayed init: ota_task_init...");
    ota_task_init();
    LOG_INFO("[BOOT] Delayed init: complete, free_heap=%u",
             (unsigned int)xPortGetFreeHeapSize());
    /* === 新增结束 === */

    /* 等待系统就绪 (传感器、MODBUS 通道初始化完成 + RTT 连接) */
    vTaskDelay(pdMS_TO_TICKS(3000U));

    /* 检查 PD0: 高电平=异常，跳过回零 */
    if (gpio_input_bit_get(BSP_TT_DET_PORT, BSP_TT_DET_PIN) == SET) {
        uint8_t  exc_buf[32U];
        uint16_t exc_len;
        LOG_INFO("[BOOT] PD0=1 (abnormal), skip rotary home");
        exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                        CMD_ID_ROTARY_MOTOR, 0U,
                                        EXC_TT_SENSOR_FAULT, NULL, 0U);
        if (exc_len > 0U) {
            (void)rs485_tx_send(exc_buf, exc_len);
        }
        vTaskDelete(NULL);
        return;
    }

    LOG_INFO("[BOOT] Rotary home start...");

    /* 打印 PD0 当前状态 */
    {
        uint8_t pd0 = (gpio_input_bit_get(BSP_TT_DET_PORT, BSP_TT_DET_PIN) == SET) ? 1U : 0U;
        LOG_INFO("[BOOT] PD0=%u (%s)", (unsigned int)pd0,
                 (pd0 == 1U) ? "abnormal" : "normal");
    }

    /* 初始化全局 ZDT CH0 实例 (仅首次) */
    /* 使用 autonomous 已初始化的 ZDT CH0 实例 */
    {
        extern modbus_zdt_t g_autonomous_zdt;
        (void)g_autonomous_zdt;
    }
    /* 跳过重复 init, 复用 autonomous 实例 */
    if (0) {
        if (modbus_zdt_init(&g_autonomous_zdt, MODBUS_ZDT_CH0,
                            MODBUS_ZDT_DEFAULT_ADDR) != pdPASS) {
            LOG_INFO("[BOOT] Rotary home FAIL: init error");
            vTaskDelete(NULL);
            return;
        }
        LOG_INFO("[BOOT] ZDT CH0 init OK");
    }
    /* 使能电机 */
    /* 跳过 enable, 电机收到速度命令自动使能 */

    LOG_INFO("[BOOT] goto box 0: ch=%u addr=0x%02X state=%u speed=%uRPM accel=%u",
             (unsigned int)g_autonomous_zdt.ch,
             (unsigned int)g_autonomous_zdt.slave_addr,
             (unsigned int)g_autonomous_zdt.state,
             (unsigned int)g_autonomous_zdt.speed_hz,
             (unsigned int)g_autonomous_zdt.accel);

    /* 启动回零 (盒 0) */
    if (modbus_zdt_rotary_goto(&g_autonomous_zdt, 0U, OFFSET_MODE_NEEDLE) != pdPASS) {
        LOG_INFO("[BOOT] Rotary home FAIL: goto error (state=%u)",
                 (unsigned int)g_autonomous_zdt.state);
        vTaskDelete(NULL);
        return;
    }
    LOG_INFO("[BOOT] Goto box 0 started, polling...");

    /* 轮询等待到位 (最长 120s) */
    {
        uint32_t timeout = 0U;
        while (modbus_zdt_get_state(&g_autonomous_zdt) == MODBUS_ZDT_BUSY) {
            modbus_zdt_poll(&g_autonomous_zdt);
            vTaskDelay(pdMS_TO_TICKS(10U));
            bsp_iwdg_feed();
            timeout++;
            if ((timeout % 100U) == 0U) {  /* 每秒打印一次进度 */
                LOG_INFO("[BOOT] homing... %lus",
                         (unsigned long)(timeout / 100U));
            }
            if (timeout > 12000U) {  /* 120s (原 3000U/30s, 2026-11-12 用户裁定方向 C) */
                uint8_t  exc_buf[32U];
                uint16_t exc_len;
                LOG_INFO("[BOOT] Rotary home FAIL: timeout");
                (void)modbus_zdt_rotary_stop(&g_autonomous_zdt);
                LOG_INFO("[BOOT] Rotary home motor stopped after timeout");
                exc_len = frame_build_exception(exc_buf, sizeof(exc_buf),
                                                CMD_ID_ROTARY_MOTOR, 0U,
                                                EXC_ROTARY_TIMEOUT, NULL, 0U);
                if (exc_len > 0U) {
                    (void)rs485_tx_send(exc_buf, exc_len);
                }
                vTaskDelete(NULL);
                return;
            }
        }
    }

    if (modbus_zdt_get_state(&g_autonomous_zdt) == MODBUS_ZDT_DONE) {
        LOG_INFO("[BOOT] Rotary home OK (box 0)");
    } else {
        LOG_INFO("[BOOT] Rotary home FAIL: state=%u",
                 (unsigned int)modbus_zdt_get_state(&g_autonomous_zdt));
    }

    vTaskDelete(NULL);
}

int main(void)
{
    BaseType_t status;

    /* 第0阶段：RTT 日志初始化 -- 纯 RAM 操作，无需硬件时钟，最早调用 */
    SEGGER_RTT_Init();

    /* 打印上次复位源 */
    bsp_iwdg_print_reset_source();

    /*
     * 使能 MemManage / BusFault / UsageFault 异常处理。
     *
     * Cortex-M4 复位后 SCB SHCSR 的这三个使能位默认为 0，
     * 即 MemManage / BusFault / UsageFault 全部向上升级为 HardFault(FORCED)，
     * 此时 HardFault_Handler 的 HFSR_FORCED=1，但无法分辨原始异常类型和地址。
     *
     * 使能后，对应异常直接进入专用 Handler，提供更精确的故障诊断：
     *   MemManage_Handler:  MPU 保护违规（访问禁止区域）
     *   BusFault_Handler:   总线事务错误（地址/响应/时序）
     *   UsageFault_Handler: 未定义指令、对齐错误、除零等
     */
    SCB->SHCSR |= (SCB_SHCSR_MEMFAULTENA_Msk |
                   SCB_SHCSR_BUSFAULTENA_Msk |
                   SCB_SHCSR_USGFAULTENA_Msk);

    /* 第1阶段：时钟配置 -- 必须在所有外设操作之前 */
    /* 注意：bsp_clock_init() 末尾输出 LOG_INFO("System Clock: ...") */
    bsp_clock_init();

    /*
     * NVIC 优先级分组必须在首次 nvic_irq_enable() 调用前显式设置。
     *
     * GD32 固件库 gd32f30x_misc.c 的 nvic_irq_enable() 在 SCB->AIRCR
     * PRIGROUP 为复位值 0x000 时落入 else fallback 分支，主动调用
     * nvic_priority_group_set(NVIC_PRIGROUP_PRE2_SUB2) 设置 PRIGROUP=5。
     *
     * FreeRTOS CM4F 端口要求 PRIGROUP <= 3 (即 PRE4_SUB0 或更粗粒度)。
     * PRIGROUP=5 时，vPortValidateInterruptPriority() 的断言
     * (0x500 <= 0x300) 失败，进入 while(1) 死循环，IWDG ~1.5s 后复位。
     *
     * 解决方案: 在此处显式设置 PRE4_SUB0 (PRIGROUP=3, 4位抢占/0位子),
     * 后续所有 nvic_irq_enable() 调用均匹配 PRE4_SUB0 分支，不再改变分组。
     */
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);

    /* 设置向量表偏移为 APP 起始地址（0x08002000） */
    nvic_vector_table_set(NVIC_VECTTAB_FLASH, OTA_APP_VECT_OFFSET);

    LOG_INFO("CB2 Boot OK, FreeRTOS starting...");
    LOG_INFO("[FW] Version: V%u.%u.%u", (unsigned int)CB2_FW_VERSION_MAJOR, (unsigned int)CB2_FW_VERSION_MINOR, (unsigned int)CB2_FW_VERSION_PATCH);

    /* 第2阶段：GPIO 安全态 -- 电机控制引脚输出低，防止上电误动作 */
    bsp_gpio_init();

    /* 第2.5阶段：PD3 EXTI 下降沿中断初始化 -- 落针检测替代轮询 */
    bsp_exti_needle_det_init();

    /* 第2.6阶段：限位开关 EXTI 初始化；PC2/Joy LIMIT1 保留10ms轮询 */
    bsp_exti_limits_init();

    /* 第2.7阶段：PD1/PD2 固定 EXTI1/2 下降沿与 DWT 高分辨率时基 */
    if (bsp_exti_box_sensor_init() == 0U) {
        LOG_ERROR("[BOOT] Box sensor DWT timebase unavailable; dual-home start will be rejected");
    }

    /* 第3阶段：看门狗使能 -- 超时约1.5s，后续由空闲任务钩子喂狗 */
    bsp_iwdg_init();

    /*
     * MSP 栈水位检查 -- 记录启动时主栈使用量。
     * 栈顶从向量表首字读取（Cortex-M 向量表[0] = 初始 SP）。
     * 用于判断中断嵌套深度是否安全、是否需要增大 Stack_Size。
     */
    {
        uint32_t msp_current;
        uint32_t stack_top;

        msp_current = __get_MSP();
        stack_top   = *(uint32_t *)SCB->VTOR;      /* APP 向量表首字 = __initial_sp */
        LOG_INFO("[BOOT] MSP: current=0x%08X top=0x%08X used=%u",
                 (unsigned int)msp_current,
                 (unsigned int)stack_top,
                 (unsigned int)(stack_top - msp_current));
    }

    /* 第4阶段：多路 RS-485 通道初始化 (USART0/1/2/UART3)
     * 必须在 bsp_gpio_init() 之后（RS-485 DE/RE 收发器 GPIO 已初始化）
     * 覆盖: Ch0=ZDT#1 转盘, Ch1=ZDT#2 废针, Ch2=CB1 主链路, Ch3=打印机 */
    rs485_multi_init();
    bsp_iwdg_feed();

    /* 第5阶段：热敏打印机初始化 (UART3, 9600bps)
     * @note 此处调用的是 DP-EH900 备用驱动 printer_dp900.c 的 printer_init()，
     *       当前工程实际使用的打印机驱动是 printer_ZDT_X42S.c（由 task_print 自行
     *       printer_uart_init() 初始化）。DP-EH900 其余函数已被 linker 全部裁剪，
     *       见 Build/Listings/CB2.map:2628-2634 与疑点 Q-11。本行仅发送一次 ESC @ 复位。 */
    printer_init(PRINTER_CH_UART3);
    bsp_iwdg_feed();

    /* 第6阶段：ADC 硬件初始化 -- TIMER2+DMA0+ADC01 3通道电流采样
     * 必须在 bsp_gpio_init() 之后（ADC GPIO 已配置）
     * 之后调用 bsp_adc_start() 启动 TIMER2 周期触发 (10ms) */
    bsp_adc_init();
    bsp_adc_start();
    bsp_iwdg_feed();

    /* 第7阶段：ADC 电流采样驱动初始化
     * 必须在 bsp_adc_init() + bsp_adc_start() 之后
     * @warning 实参 2000 当前**不生效**：adc_current_init() 仅把它写入 g_stall_threshold_ma，
     *          而 adc_current.c 全程未消费该变量（L207 显式 (void) 弃用）。
     *          三路 DC 通道（POS/JOY/VIB）的过流阈值实际取自
     *          adc_current.h 的 OCP_THRESHOLD_POS/JOY/VIB_MA（当前均 500mA）。
     *          调整 DC 过流阈值请改上述宏，改此处无效。见盘点疑点 Q-2 */
    adc_current_init(2000U);
    bsp_iwdg_feed();

    /* 第8阶段：RS-485 接收任务初始化 -- 帧解析 + 环形缓冲区消费 */
    status = task_rs485_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_rs485_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第8.5阶段：RS-485 TX 队列与发送任务初始化 -- 串行化发送 */
    status = task_rs485_tx_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_rs485_tx_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第9阶段：协议处理任务初始化 -- 帧验证 + 命令分派 + 回复发送 */
    status = task_protocol_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_protocol_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第10阶段：限位开关模块初始化 */
    limit_switch_init(0U);
    bsp_iwdg_feed();

    /* 第11阶段：电机控制任务初始化 */
    status = task_motor_ctrl_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_motor_ctrl_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第12阶段：传感器输入模块初始化 */
    sensor_input_init(0U);
    bsp_iwdg_feed();

    /* 第13阶段：传感器任务初始化 */
    status = task_sensor_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_sensor_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第14阶段：领针自治任务初始化 */
    status = task_autonomous_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_autonomous_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第14.5阶段：补针自治任务初始化 */
    status = task_patch_needle_init();
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] task_patch_needle_init failed\n");
        while (1) {
        }
    }
    bsp_iwdg_feed();

    /* 第14.55阶段：打印编号缓存预加载 */
    (void)print_code_init();
    bsp_iwdg_feed();

    /* 第14.7阶段：IWDG 喂狗定时器（200ms 周期，对 1.5s 超时留充足余量） */
    g_iwdg_timer = xTimerCreate("IWDG", pdMS_TO_TICKS(200U), pdTRUE,
                                (void *)0, iwdg_timer_cb);
    if (g_iwdg_timer != NULL) {
        (void)xTimerStart(g_iwdg_timer, 0U);
        LOG_INFO("[BOOT] IWDG timer created OK (200ms period)");
    } else {
        LOG_INFO("[BOOT] IWDG timer create FAILED (heap exhausted!)");
    }

    /* 第14.8阶段：开机转盘回零任务（一次性） */
    status = xTaskCreate(rotary_home_task, "RotaryHome",
                         (configSTACK_DEPTH_TYPE)(configMINIMAL_STACK_SIZE * 2U), NULL,
                         (tskIDLE_PRIORITY + 3U), NULL);
    if (status != pdPASS) {
        SEGGER_RTT_printf(0, "[FATAL] xTaskCreate(RotaryHome) failed\n");
        while (1) {
        }
    }

    /* 第15阶段：调度器启动前最后一次喂狗，确保 IWDG 有充足时间接管 */
    bsp_iwdg_feed();

    LOG_INFO("[BOOT] entering vTaskStartScheduler...");

    /* FreeRTOS 调度器启动 */
    vTaskStartScheduler();

    /* 调度器启动失败时才到达此处 */
    LOG_INFO("[BOOT] vTaskStartScheduler RETURNED (FATAL!)");
    while (1) {
        bsp_iwdg_feed();   /* 即使调度器失败也持续喂狗，方便调试观察 */
    }
}

/*************************************************************************
*    @brief        FreeRTOS 堆栈溢出钩子
*    @param        xTask       任务句柄
*    @param        pcTaskName  任务名称
*    @retval       None
*    @note         堆栈溢出时触发，记录错误后死循环等待看门狗复位
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;

    SEGGER_RTT_printf(0, "[FATAL] Stack overflow: task=%s\n",
                      (pcTaskName != NULL) ? pcTaskName : "<null>");

    while (1) {
    }
}

/*************************************************************************
*    @brief        FreeRTOS 内存分配失败钩子
*    @param        None
*    @retval       None
*    @note         pvPortMalloc 失败时触发
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void vApplicationMallocFailedHook(void)
{
    SEGGER_RTT_printf(0, "[FATAL] Malloc failed: free_heap=%u\n",
                      (unsigned int)xPortGetFreeHeapSize());
    while (1) {
    }
}

void vAssertCalled(const char *file, int line)
{
    SEGGER_RTT_printf(0, "[FATAL] ASSERT: %s:%d\n",
                      (file != NULL) ? file : "<null>", line);
    __disable_irq();
    while (1) {
    }
}
