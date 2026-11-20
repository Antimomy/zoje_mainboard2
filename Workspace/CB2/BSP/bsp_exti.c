/*************************************************************************
*    @file        bsp_exti.c
*    @brief       EXTI 中断初始化与 ISR 实现
*    @note        当前仅包含 PD3 (EXTI Line 3) 落针检测下降沿中断。
*                  传感器经 EL357N 光耦，10K 上拉到 VDD，针经过时光耦导通
*                  -> PD3 拉低 -> 下降沿触发。
*    @author      Antimomy
*    @date        2026/06/30
**************************************************************************
*/

#include "bsp_exti.h"

#include "bsp_gpio.h"
#include "bsp_rtt_log.h"
#include "gd32f30x.h"

#include "FreeRTOS.h"
#include "task.h"

/* ======== 全局变量定义 ======== */

/** PD3 EXTI 待处理下降沿数量 */
volatile uint16_t g_needle_det_irq_count = 0U;

/** PE4 EXTI 下降沿中断标志 -- POS 限位1 (开门限位) */
volatile uint8_t g_limit_pos1_irq_flag = 0U;

/** PE5 EXTI 下降沿中断标志 -- POS 限位2 (关门限位) */
volatile uint8_t g_limit_pos2_irq_flag = 0U;

/** PC3 EXTI 下降沿中断标志 -- JOY 限位2 (反转限位，与 PD3 共用 EXTI3) */
volatile uint8_t g_limit_joy2_irq_flag = 0U;

/* PD1/PD2 双传感器窗口配对状态（EXTI ISR/回零任务写，回零任务读）。 */
#define BSP_EXTI_BOX_PAIR_NONE          0U
#define BSP_EXTI_BOX_PAIR_PD1           1U
#define BSP_EXTI_BOX_PAIR_PD2           2U

static volatile uint8_t g_box_home_pair_armed = 0U;
static volatile uint32_t g_box_position_edge_total = 0U;
static volatile uint8_t g_box_home_pair_candidate = BSP_EXTI_BOX_PAIR_NONE;
static volatile uint8_t g_box_home_pair_found = 0U;
static volatile uint32_t g_box_home_pair_first_cycles = 0U;
static volatile uint8_t g_box_home_pd1_low_prev = 0U;
static volatile uint8_t g_box_home_pd2_low_prev = 0U;
static volatile uint8_t g_box_zero_event_pending = 0U;
static uint8_t g_box_sensor_timebase_ready = 0U;
static volatile bsp_exti_box_home_diag_event_t g_box_home_diag_event;
static volatile uint8_t g_box_home_diag_pending = 0U;
static volatile uint16_t g_box_home_diag_dropped = 0U;

/** EXTI4 端口源归属 (CHG-051 §3.2 E-3a)：0 = PE4/POS 限位1，1 = PD4/黑块。
 *  GD32F30x 每条 EXTI Line 只能绑一个引脚，PD4 与 PE4 物理上不能同时占用 EXTI4，
 *  故由本标志让 ISR 判别当前沿来自哪个端口。仅由 bsp_exti_switch_to_pd4() /
 *  bsp_exti_pe4_restore() 写入，且必须先写本标志再切端口源。 */
static uint8_t g_exti4_owner = 0U;

static void bsp_exti_box_edge_record(uint8_t sensor_id);
static void bsp_exti_box_home_candidate_record(uint8_t sensor_id,
                                               uint32_t now_cycles);
static void bsp_exti_box_home_diag_push(uint8_t type,
                                        uint8_t first_sensor,
                                        uint8_t second_sensor,
                                        uint32_t first_cycles,
                                        uint32_t second_cycles);

/*************************************************************************
*    @brief        写入一条固定容量回零诊断事件
*    @param        type          诊断事件类型
*    @param        first_sensor  首沿或旧候选传感器
*    @param        second_sensor 次沿或替代候选传感器
*    @param        first_cycles  首沿DWT计数
*    @param        second_cycles 次沿/过期时DWT计数
*    @retval       None
*    @note         ISR调用，或由任务在临界区内调用；快照被覆盖时累计次数，不阻塞。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
static void bsp_exti_box_home_diag_push(uint8_t type,
                                        uint8_t first_sensor,
                                        uint8_t second_sensor,
                                        uint32_t first_cycles,
                                        uint32_t second_cycles)
{
    if (g_box_home_diag_pending != 0U
        && (g_box_home_diag_dropped < 0xFFFFU)) {
        g_box_home_diag_dropped++;
    }

    g_box_home_diag_event.type = type;
    g_box_home_diag_event.first_sensor = first_sensor;
    g_box_home_diag_event.second_sensor = second_sensor;
    g_box_home_diag_event.reserved = 0U;
    g_box_home_diag_event.first_cycles = first_cycles;
    g_box_home_diag_event.second_cycles = second_cycles;
    g_box_home_diag_pending = 1U;
}

/* ======== 黑块双脉宽测量 (CHG-051 §4.2 D-2 / §6.2 R-4 / R-5) ========
 * 宽度必须在**边沿时刻**由 ISR 测量，不能在 10 ms 轮询里测：
 * 第 2 次黑块约 20.8 ms，10 ms 轮询只有约 2 个采样点，量化误差 ±25%~50%
 * (§4.2 D-2 实现约束)。时间基准 xTaskGetTickCountFromISR()，
 * configTICK_RATE_HZ = 1000 ⇒ 1 tick = 1 ms。 */

/** 本次窗口下降沿 tick (R-5，§4.2 D-2)。0 = 尚未记录任何下降沿。 */
static volatile uint32_t g_blk_t_fall_ms = 0U;

/** ISR 已发布的最近一次完整窗口宽度 (ms) (R-4)。
 *  0xFFFF = 空槽（宽度上界受 T-SEARCH 10 s 约束 ⇒ 真实宽度 ≤ 10000，
 *  0xFFFF 可安全作哨兵，见 §6.2 uint16_t 选型论证）。
 *  写入方 = 上升沿 ISR；读取并清槽方 = 黑块状态机任务（bsp_exti_black_mark_take_window）。
 *  16 位对齐单次写对 Cortex-M 是原子的，ISR 与任务并发不加临界区；
 *  任务侧「读取 → 清槽」之间被新窗口覆盖的概率受 T-MINGAP 500 ms 间隔抑制，
 *  属可接受损失（§4.5 L3 只接受第 1 个完整窗口）。 */
static volatile uint16_t g_blk_w2_ms = 0xFFFFU;

/* ======== 私有函数声明 ======== */

static void bsp_exti_pd4_init(void);
static void bsp_exti_pe4_restore(void);

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        把 EXTI4 切到 PD4（黑块检测），并初始化 PD4
*    @param        None
*    @retval       None
*    @note         CHG-051 §3.3。PD4 按用户裁定配内部上拉（黑块低电平有效）。
*                  顺序不可颠倒：先写 g_exti4_owner，再清残留标志，
*                  最后才 gpio_exti_source_select()。反序会让切换瞬间的
*                  已挂起沿在归属标志更新前进入 ISR 而被误判为 PE4。
*                  禁止在 ISR 内调用（内部含 gpio_init / 端口源重绑）。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static void bsp_exti_pd4_init(void)
{
    /* 使能 GPIOD 与 AFIO 时钟（若已在别处使能，此处幂等） */
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_AF);

    /* 黑块位低电平有效，输入模式内部上拉（用户裁定，CHG-051 Q6） */
    gpio_init(GPIOD, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, BSP_BLACK_MARK_PIN);

    /* 先声明归属，再切端口源（§3.2 硬约束 1） */
    g_exti4_owner = 1U;

    /* 丢弃切换瞬间的残留标志（§3.2 硬约束 2） */
    exti_interrupt_flag_clear(EXTI_4);

    /* 丢弃上一个黑块模式残留的时间戳与宽度（§4.4 RESET 纪律对齐） */
    g_blk_t_fall_ms = 0U;
    g_blk_w2_ms = 0xFFFFU;

    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOD, GPIO_PIN_SOURCE_4);
    /* CHG-051 §4.2 D-1：PD4 必须**双边沿**触发 —— 下降沿进窗口、上升沿出窗口。
     * 只用 EXTI_TRIG_FALLING 则上升沿永不进 ISR，宽度无法测量（D-2 要求
     * 宽度 = 上升沿时刻 − 下降沿时刻）。此为本批对第一步配置的唯一修改点，
     * PD4 电气配置（GPIO_MODE_IPU / 低电平有效）未变。 */
    exti_init(EXTI_4, EXTI_INTERRUPT, EXTI_TRIG_BOTH);
    nvic_irq_enable(EXTI4_IRQn, 5U, 0U);
}

/*************************************************************************
*    @brief        把 EXTI4 端口源还原到 PE4（POS 限位1）
*    @param        None
*    @retval       None
*    @note         CHG-051 §3.3。PE4 必须逐字还原为 IN_FLOATING + OSPEED_50MHZ，
*                  与 bsp_exti_limits_init() 完全一致。
*                  禁止为「与 PD4 对称」改成 GPIO_MODE_IPU —— 限位是安全相关
*                  输入，浮空改上拉会改变触发门限（§3.3 / §8.1 第 3 条）。
*                  禁止在 ISR 内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
static void bsp_exti_pe4_restore(void)
{
    /* 先声明归属，再切端口源（§3.2 硬约束 1） */
    g_exti4_owner = 0U;

    /* 丢弃切换瞬间的残留标志（§3.2 硬约束 2） */
    exti_interrupt_flag_clear(EXTI_4);

    /* 离开黑块模式：清本机的黑块宽度/时间戳（§4.4 出口纪律，任何出口一致） */
    g_blk_t_fall_ms = 0U;
    g_blk_w2_ms = 0xFFFFU;

    /* 必须与 bsp_exti_limits_init() 中 PE4 的配置逐字一致 */
    gpio_init(BSP_POS_LIMIT1_PORT, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              BSP_POS_LIMIT1_PIN);

    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOE, GPIO_PIN_SOURCE_4);
    exti_init(EXTI_4, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    nvic_irq_enable(EXTI4_IRQn, 5U, 0U);
}

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 PD3 EXTI Line 3 下降沿中断
*    @param        None
*    @retval       None
*    @note         配置 PD3 为浮空输入，连接到 EXTI Line 3，下降沿触发。
*                  中断优先级 NVIC pri=5, sub=0 (PRE4_SUB0 分组下 NVIC=0x50)。
*                  中断不调用任何 FreeRTOS API，仅累加 g_needle_det_irq_count。
*                  必须在 bsp_gpio_init() 之后调用。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
void bsp_exti_needle_det_init(void)
{
    /* 使能 GPIOD 和 AFIO 时钟 */
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_AF);

    /* 配置 PD3 为浮空输入（光耦上拉输出，浮空即可） */
    gpio_init(GPIOD, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    /* 将 PD3 连接到 EXTI Line 3 */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOD, GPIO_PIN_SOURCE_3);

    /* 配置 EXTI Line 3：下降沿触发，中断模式 */
    exti_init(EXTI_3, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_3);

    /* 配置 NVIC：PRE4_SUB0 分组下 pri=5 => NVIC=0x50，等于 configMAX_SYSCALL */
    nvic_irq_enable(EXTI3_IRQn, 5U, 0U);
}

/*************************************************************************
*    @brief        初始化限位开关 EXTI 中断（PE4/PE5/PC3）
*    @param        None
*    @retval       None
*    @note         配置 PE4→EXTI4, PE5→EXTI5 和 PC3→EXTI3（与 PD3 共用）。
*                  PC2/Joy LIMIT1 保持 GPIO 输入，由 motor_joy_poll 每 10 ms 轮询；
*                  EXTI2 固定给 PD2 零位传感器，PD1 固定给 EXTI1。
*                  必须在 bsp_gpio_init() 之后调用。
*    @author       Code Agent
*    @date         2026/07/10
**************************************************************************
*/
void bsp_exti_limits_init(void)
{
    /* 使能 GPIOE、GPIOC 和 AFIO 时钟 */
    rcu_periph_clock_enable(RCU_GPIOE);
    rcu_periph_clock_enable(RCU_GPIOC);
    rcu_periph_clock_enable(RCU_AF);

    /* PE4/PE5 配置为浮空输入（光耦输出，外部已有上拉） */
    gpio_init(GPIOE, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              GPIO_PIN_4 | GPIO_PIN_5);

    /* PC2/PC3 配置为浮空输入 */
    gpio_init(GPIOC, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              GPIO_PIN_2 | GPIO_PIN_3);

    /* ======== PE4 → EXTI4: POS LIMIT1 (开门限位) ======== */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOE, GPIO_PIN_SOURCE_4);
    exti_init(EXTI_4, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_4);
    nvic_irq_enable(EXTI4_IRQn, 5U, 0U);

    /* ======== PE5 → EXTI5: POS LIMIT2 (关门限位) ======== */
    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOE, GPIO_PIN_SOURCE_5);
    exti_init(EXTI_5, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_5);
    nvic_irq_enable(EXTI5_9_IRQn, 5U, 0U);

    /* PC3 的 EXTI3 配置保留在 bsp_exti_needle_det_init() 中（PD3 已占用 EXTI3）。
     * PC3 限位电平在 EXTI3_IRQHandler 中附加检查。PC2 只轮询，不绑定 EXTI。
     */
}

/*************************************************************************
*    @brief        初始化 PD1/PD2 盒传感器下降沿 EXTI 与 DWT 微秒时基
*    @param        None
*    @retval       1 = 初始化成功，0 = DWT 周期计数器不可用
*    @note         PD1 固定映射 EXTI1，PD2 固定映射 EXTI2。DWT CYCCNT 以
*                  SystemCoreClock 计数；不得在别处复用 DWT 周期计数器。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
uint8_t bsp_exti_box_sensor_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOD);
    rcu_periph_clock_enable(RCU_AF);

    /* PD1/PD2 继续作为现有功能传感器输入，光耦外部已有上拉。 */
    gpio_init(GPIOD, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ,
              GPIO_PIN_1 | GPIO_PIN_2);

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    __DSB();
    __ISB();
    g_box_sensor_timebase_ready =
        ((DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) != 0U)
        && (SystemCoreClock >= 1000000U)
        ? 1U : 0U;

    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOD, GPIO_PIN_SOURCE_1);
    exti_init(EXTI_1, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_1);
    nvic_irq_enable(EXTI1_IRQn, 5U, 0U);

    gpio_exti_source_select(GPIO_PORT_SOURCE_GPIOD, GPIO_PIN_SOURCE_2);
    exti_init(EXTI_2, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_2);
    nvic_irq_enable(EXTI2_IRQn, 5U, 0U);

    LOG_INFO("[EXTI] BOX sensors: PD1->EXTI1, PD2->EXTI2, DWT=%u core_hz=%u",
             (unsigned int)g_box_sensor_timebase_ready,
             (unsigned int)SystemCoreClock);
    return g_box_sensor_timebase_ready;
}

/*************************************************************************
*    @brief        读取 PD1 EXTI 位置下降沿累计数
*    @param        None
*    @retval       单调递增的 32 位 PD1 EXTI 事件总数
*    @note         计数仅由 EXTI1 ISR 增加，不受回零捕获与 PD2 事件清理影响。
*    @author       Code Agent
*    @date         2026/11/14
**************************************************************************
*/
uint32_t bsp_exti_box_position_edge_total_get(void)
{
    return g_box_position_edge_total;
}

/*************************************************************************
*    @brief        清空并启用 PD1/PD2 双传感器窗口捕获
*    @param        None
*    @retval       1 = 捕获已启用，0 = DWT未就绪
*    @note         记录启动基线；单路已低时将其作为窗口候选，另一传感器的下降沿
*                  或轮询低电平可在100ms内完成配对。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
uint8_t bsp_exti_box_home_pair_arm(void)
{
    uint8_t raw_pd1;
    uint8_t raw_pd2;
    uint8_t initial_candidate = BSP_EXTI_BOX_PAIR_NONE;
    uint32_t now_cycles;

    if (g_box_sensor_timebase_ready == 0U) {
        return 0U;
    }

    taskENTER_CRITICAL();
    g_box_home_diag_pending = 0U;
    g_box_home_diag_dropped = 0U;
    exti_interrupt_disable(EXTI_1);
    exti_interrupt_disable(EXTI_2);
    exti_interrupt_flag_clear(EXTI_1);
    exti_interrupt_flag_clear(EXTI_2);
    now_cycles = DWT->CYCCNT;
    raw_pd1 = (gpio_input_bit_get(GPIOD, GPIO_PIN_1) == RESET) ? 0U : 1U;
    raw_pd2 = (gpio_input_bit_get(GPIOD, GPIO_PIN_2) == RESET) ? 0U : 1U;
    g_box_home_pair_armed = 0U;
    g_box_zero_event_pending = 0U;
    if ((raw_pd1 == 0U) && (raw_pd2 != 0U)) {
        initial_candidate = BSP_EXTI_BOX_PAIR_PD1;
    } else if ((raw_pd2 == 0U) && (raw_pd1 != 0U)) {
        initial_candidate = BSP_EXTI_BOX_PAIR_PD2;
    }
    g_box_home_pair_candidate = initial_candidate;
    g_box_home_pair_first_cycles = (initial_candidate != BSP_EXTI_BOX_PAIR_NONE)
                                   ? now_cycles : 0U;
    g_box_home_pd1_low_prev = (raw_pd1 == 0U) ? 1U : 0U;
    g_box_home_pd2_low_prev = (raw_pd2 == 0U) ? 1U : 0U;
    g_box_home_pair_found = 0U;
    bsp_exti_box_home_diag_push(
        (uint8_t)BSP_EXTI_BOX_HOME_DIAG_ARM_BASELINE,
        raw_pd1, raw_pd2, now_cycles, initial_candidate);
    g_box_home_pair_armed = 1U;
    exti_interrupt_enable(EXTI_1);
    exti_interrupt_enable(EXTI_2);
    taskEXIT_CRITICAL();
    return 1U;
}

/*************************************************************************
*    @brief        轮询锁存 PD1/PD2 原始低电平并取走配对结果
*    @param        None
*    @retval       1 = 捕获到配对，0 = 尚无配对
*    @note         EXTI边沿与轮询低电平共用100ms DWT时间戳窗口；unsigned差值可处理回绕。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
uint8_t bsp_exti_box_home_pair_take(void)
{
    uint8_t found;
    uint8_t pd1_low;
    uint8_t pd2_low;
    uint32_t now_cycles;
    uint32_t elapsed_cycles;
    uint32_t window_cycles;

    taskENTER_CRITICAL();
    now_cycles = DWT->CYCCNT;
    if ((g_box_home_pair_armed != 0U) && (g_box_home_pair_found == 0U)) {
        window_cycles = (SystemCoreClock / 1000U) * BSP_EXTI_BOX_PAIR_WINDOW_MS;
        if (g_box_home_pair_candidate != BSP_EXTI_BOX_PAIR_NONE) {
            elapsed_cycles = now_cycles - g_box_home_pair_first_cycles;
            if (elapsed_cycles > window_cycles) {
                bsp_exti_box_home_diag_push(
                    (uint8_t)BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_EXPIRED,
                    g_box_home_pair_candidate, BSP_EXTI_BOX_PAIR_NONE,
                    g_box_home_pair_first_cycles, now_cycles);
                g_box_home_pair_candidate = BSP_EXTI_BOX_PAIR_NONE;
                g_box_home_pair_first_cycles = 0U;
            }
        }
        /* EXTI catches short pulses; raw-level polling latches a held-low sensor
         * and also covers a sensor that was already low when capture was armed. */
        pd1_low = (gpio_input_bit_get(GPIOD, GPIO_PIN_1) == RESET) ? 1U : 0U;
        pd2_low = (gpio_input_bit_get(GPIOD, GPIO_PIN_2) == RESET) ? 1U : 0U;
        if ((pd1_low != 0U) && (g_box_home_pd1_low_prev == 0U)) {
            bsp_exti_box_home_candidate_record(BSP_EXTI_BOX_PAIR_PD1,
                                               now_cycles);
        }
        if ((g_box_home_pair_found == 0U) && (pd2_low != 0U)
            && (g_box_home_pd2_low_prev == 0U)) {
            bsp_exti_box_home_candidate_record(BSP_EXTI_BOX_PAIR_PD2,
                                               now_cycles);
        }
        g_box_home_pd1_low_prev = pd1_low;
        g_box_home_pd2_low_prev = pd2_low;
    }
    found = g_box_home_pair_found;
    taskEXIT_CRITICAL();
    return found;
}

/*************************************************************************
*    @brief        关闭并清除 PD1/PD2 双传感器窗口捕获
*    @param        None
*    @retval       None
*    @note         关闭 EXTI 线并清 pending 后撤销候选，避免残留沿影响下次回零。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
void bsp_exti_box_home_pair_disarm(void)
{
    taskENTER_CRITICAL();
    exti_interrupt_disable(EXTI_1);
    exti_interrupt_disable(EXTI_2);
    exti_interrupt_flag_clear(EXTI_1);
    exti_interrupt_flag_clear(EXTI_2);
    g_box_home_pair_armed = 0U;
    g_box_home_pair_candidate = BSP_EXTI_BOX_PAIR_NONE;
    g_box_home_pair_first_cycles = 0U;
    g_box_home_pair_found = 0U;
    g_box_home_pd1_low_prev = 0U;
    g_box_home_pd2_low_prev = 0U;
    exti_interrupt_flag_clear(EXTI_1);
    exti_interrupt_flag_clear(EXTI_2);
    exti_interrupt_enable(EXTI_1);
    exti_interrupt_enable(EXTI_2);
    taskEXIT_CRITICAL();
}

/*************************************************************************
*    @brief        清除待处理的普通 PD2 零位下降沿事件
*    @param        None
*    @retval       None
*    @note         清除硬件 pending 与软件事件，防止回零开始前的旧沿被消费。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
void bsp_exti_box_zero_event_clear(void)
{
    taskENTER_CRITICAL();
    exti_interrupt_disable(EXTI_2);
    exti_interrupt_flag_clear(EXTI_2);
    g_box_zero_event_pending = 0U;
    exti_interrupt_flag_clear(EXTI_2);
    exti_interrupt_enable(EXTI_2);
    taskEXIT_CRITICAL();
}

/*************************************************************************
*    @brief        取走普通回零的 PD2 下降沿事件
*    @param        None
*    @retval       1 = 新 PD2 下降沿，0 = 无事件
*    @note         双传感器配对模式独立，不通过本接口报告事件。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
uint8_t bsp_exti_box_zero_event_take(void)
{
    uint8_t pending;

    taskENTER_CRITICAL();
    pending = g_box_zero_event_pending;
    g_box_zero_event_pending = 0U;
    taskEXIT_CRITICAL();
    return pending;
}

/*************************************************************************
*    @brief        读取并清除回零诊断快照
*    @param        event          事件输出指针
*    @param        dropped_count  被后续快照覆盖的事件数输出指针
*    @retval       1 = 返回快照，2 = 仅返回覆盖计数，0 = 无新诊断
*    @note         仅任务上下文调用；临界区内复制单条定长快照，不执行日志或IO。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
uint8_t bsp_exti_box_home_diag_take(bsp_exti_box_home_diag_event_t *event,
                                    uint16_t *dropped_count)
{
    uint8_t result;

    if ((event == NULL) || (dropped_count == NULL)) {
        return 0U;
    }

    taskENTER_CRITICAL();
    *dropped_count = g_box_home_diag_dropped;
    g_box_home_diag_dropped = 0U;
    if (g_box_home_diag_pending == 0U) {
        result = (*dropped_count != 0U) ? 2U : 0U;
    } else {
        event->type = g_box_home_diag_event.type;
        event->first_sensor = g_box_home_diag_event.first_sensor;
        event->second_sensor = g_box_home_diag_event.second_sensor;
        event->reserved = g_box_home_diag_event.reserved;
        event->first_cycles = g_box_home_diag_event.first_cycles;
        event->second_cycles = g_box_home_diag_event.second_cycles;
        g_box_home_diag_pending = 0U;
        result = 1U;
    }
    taskEXIT_CRITICAL();
    return result;
}

/*************************************************************************
*    @brief        记录 PD1/PD2 硬件下降沿并完成窗口配对
*    @param        sensor_id  1=PD1，2=PD2
*    @retval       None
*    @note         仅 EXTI1/EXTI2 ISR 调用；DWT CYCCNT 32 位回绕采用 unsigned 差值。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
static void bsp_exti_box_edge_record(uint8_t sensor_id)
{
    uint32_t now_cycles;

    if (sensor_id == BSP_EXTI_BOX_PAIR_PD2) {
        if (g_box_home_pair_armed == 0U) {
            now_cycles = DWT->CYCCNT;
            g_box_zero_event_pending = 1U;
            bsp_exti_box_home_diag_push(
                (uint8_t)BSP_EXTI_BOX_HOME_DIAG_PD2_ZERO_EDGE,
                BSP_EXTI_BOX_PAIR_NONE, BSP_EXTI_BOX_PAIR_PD2,
                now_cycles, 0U);
            return;
        }
    } else if (g_box_home_pair_armed == 0U) {
        return;
    }

    if (g_box_home_pair_found != 0U) {
        return;
    }

    now_cycles = DWT->CYCCNT;
    bsp_exti_box_home_candidate_record(sensor_id, now_cycles);
}

/* Both EXTI edges and task-level low samples share one 100 ms latch window. */
static void bsp_exti_box_home_candidate_record(uint8_t sensor_id,
                                               uint32_t now_cycles)
{
    uint32_t elapsed_cycles;
    uint32_t window_cycles;

    if ((g_box_home_pair_armed == 0U) || (g_box_home_pair_found != 0U)) {
        return;
    }

    window_cycles = (SystemCoreClock / 1000U) * BSP_EXTI_BOX_PAIR_WINDOW_MS;
    if (g_box_home_pair_candidate == BSP_EXTI_BOX_PAIR_NONE) {
        g_box_home_pair_candidate = sensor_id;
        g_box_home_pair_first_cycles = now_cycles;
        bsp_exti_box_home_diag_push(
            (uint8_t)BSP_EXTI_BOX_HOME_DIAG_FIRST_ACTIVE,
            sensor_id, BSP_EXTI_BOX_PAIR_NONE, now_cycles, 0U);
        return;
    }

    elapsed_cycles = now_cycles - g_box_home_pair_first_cycles;
    if (elapsed_cycles > window_cycles) {
        bsp_exti_box_home_diag_push(
            (uint8_t)BSP_EXTI_BOX_HOME_DIAG_CANDIDATE_REPLACED,
            g_box_home_pair_candidate, sensor_id,
            g_box_home_pair_first_cycles, now_cycles);
        g_box_home_pair_candidate = sensor_id;
        g_box_home_pair_first_cycles = now_cycles;
    } else if (g_box_home_pair_candidate != sensor_id) {
        bsp_exti_box_home_diag_push(
            (uint8_t)BSP_EXTI_BOX_HOME_DIAG_PAIR_PASS,
            g_box_home_pair_candidate, sensor_id,
            g_box_home_pair_first_cycles, now_cycles);
        g_box_home_pair_found = 1U;
    }
}

/*************************************************************************
*    @brief        把 EXTI4 端口源切到 PD4（黑块检测）
*    @param        None
*    @retval       None
*    @note         CHG-051 §3.2。切到 PD4 后 PE4 仍可读电平，但不再触发 EXTI4
*                  中断（降级已由用户接受）。由黑块/领针模式进入点调用。
*                  禁止在 ISR 内调用（内部含 gpio_init / 端口源重绑）。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_switch_to_pd4(void)
{
    bsp_exti_pd4_init();
    LOG_INFO("[EXTI4] -> PD4 (black mark)");
}

/*************************************************************************
*    @brief        把 EXTI4 端口源切回 PE4（POS 限位1）
*    @param        None
*    @retval       None
*    @note         CHG-051 §3.2 / §4.4。任何离开黑块模式的出口都必须调用本函数
*                  （通过 / 判据不符 / 搜索超时 / 停稳结束 / 0xF0 急停）。
*                  内部先判 g_exti4_owner：未切到过 PD4 时直接返回，避免无谓
*                  重配 PE4 并清掉一次真实限位沿（§3.7 B-6 的调用条件在此收口，
*                  调用方无需另读归属标志）。
*                  禁止在 ISR 内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_switch_to_pe4(void)
{
    if (g_exti4_owner == 0U) {
        return;
    }

    bsp_exti_pe4_restore();
    LOG_INFO("[EXTI4] -> PE4 (pos limit1)");
}

/*************************************************************************
*    @brief        取走最近一次完整黑块窗口宽度（任务上下文）
*    @param        width_ms 输出：窗口宽度，单位 ms（可为 NULL，仅清槽）
*    @retval       1 = 取到新窗口，0 = 无新窗口
*    @note         CHG-051 §4.2 D-2 / §6.2 R-4。ISR 在上升沿写入，
*                  任务侧取走即清槽（读-清在同一临界区内，避免丢窗口）。
*                  宽度 0 是合法值（下降沿与上升沿同一 tick，§4.5 L3 ③），
*                  不得当「无窗口」丢弃 —— 有无窗口只看返回值。
*                  禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
uint8_t bsp_exti_black_mark_take_window(uint16_t *width_ms)
{
    uint8_t  got = 0U;
    uint16_t w   = 0U;

    taskENTER_CRITICAL();
    if (g_blk_w2_ms != 0xFFFFU) {
        w = g_blk_w2_ms;
        g_blk_w2_ms = 0xFFFFU;
        got = 1U;
    }
    taskEXIT_CRITICAL();

    if ((got != 0U) && (width_ms != NULL)) {
        *width_ms = w;
    }

    return got;
}

/*************************************************************************
*    @brief        清空黑块测量的时间戳与宽度槽（任务上下文）
*    @param        None
*    @retval       None
*    @note         CHG-051 §4.4 出口纪律：任何离开黑块模式的出口都必须清本机
*                  的宽度/时间戳（0xF0 急停尤其要求）。端口源回切由
*                  bsp_exti_switch_to_pe4() 内部一并清，本函数用于「不切端口源
*                  但要丢弃测量」的场景。
*                  禁止在中断服务函数内调用。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void bsp_exti_black_mark_clear(void)
{
    taskENTER_CRITICAL();
    g_blk_t_fall_ms = 0U;
    g_blk_w2_ms = 0xFFFFU;
    taskEXIT_CRITICAL();
}

/* ======== 中断服务函数 ======== */

/*************************************************************************
*    @brief        EXTI Line 3 中断服务函数
*    @param        None
*    @retval       None
*    @note         由 PD3 下降沿触发，清除中断标志后累加 g_needle_det_irq_count。
*                  不在 ISR 内调用任何 FreeRTOS API。
*    @author       Antimomy
*    @date         2026/06/30
**************************************************************************
*/
void EXTI3_IRQHandler(void)
{
    if (exti_interrupt_flag_get(EXTI_3) != RESET) {
        exti_interrupt_flag_clear(EXTI_3);

        /* PD3: 落针检测（光耦导通时拉低）-- 主触发源 */
        if (gpio_input_bit_get(BSP_NEEDLE_DET_PORT, BSP_NEEDLE_DET_PIN) == RESET) {
            if (g_needle_det_irq_count < 0xFFFFU) {
                g_needle_det_irq_count++;
            }
        }

        /* PC3: JOY LIMIT2 -- 与 PD3 共用 EXTI Line 3
         *
         * 注意：GD32F30x 的每个 EXTI Line 只能连接一个 GPIO 引脚，
         * PD3 已占用 EXTI3（由 bsp_exti_needle_det_init 配置）。
         * PC3 无法独立触发 EXTI3 中断，因此在 PD3 触发时附加检查 PC3 电平。
         * PC3 限位的 EXTI 加速为主要依赖 10ms 轮询 + 此处的附加检测。
         */
        if (gpio_input_bit_get(BSP_JOY_LIMIT2_PORT, BSP_JOY_LIMIT2_PIN) == RESET) {
            g_limit_joy2_irq_flag = 1U;
        }
    }
}

/*************************************************************************
*    @brief        EXTI Line 1 中断服务函数（PD1 盒位置传感器）
*    @param        None
*    @retval       None
*    @note         下降沿在硬件沿时刻读取 DWT 时间戳，只更新盒位配对状态。
*                  普通盒位定位逻辑不消费本事件。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
void EXTI1_IRQHandler(void)
{
    if (exti_interrupt_flag_get(EXTI_1) != RESET) {
        exti_interrupt_flag_clear(EXTI_1);
        g_box_position_edge_total++;
        if (gpio_input_bit_get(GPIOD, GPIO_PIN_1) == RESET) {
            bsp_exti_box_edge_record(BSP_EXTI_BOX_PAIR_PD1);
        }
    }
}

/*************************************************************************
*    @brief        EXTI Line 2 中断服务函数（PD2 盒零位传感器）
*    @param        None
*    @retval       None
*    @note         回零期间参与PD1/PD2双沿配对；捕获未启用时仅记录PD2诊断事件。
*                  PC2/Joy LIMIT1 不再使用 EXTI2，继续由 10 ms 电平轮询检测。
*    @author       Code Agent
*    @date         2026/11/13
**************************************************************************
*/
void EXTI2_IRQHandler(void)
{
    if (exti_interrupt_flag_get(EXTI_2) != RESET) {
        exti_interrupt_flag_clear(EXTI_2);
        if (gpio_input_bit_get(GPIOD, GPIO_PIN_2) == RESET) {
            bsp_exti_box_edge_record(BSP_EXTI_BOX_PAIR_PD2);
        }
    }
}

/*************************************************************************
*    @brief        EXTI Line 4 中断服务函数
*    @param        None
*    @retval       None
*    @note         CHG-051 §3.2 / §3.7 B-1：EXTI4 由 PE4(POS 限位1) 与 PD4(黑块)
*                  分时复用，GD32F30x 每条 EXTI Line 只能绑一个引脚，故必须先
*                  清标志，再按 g_exti4_owner 判别归属，最后才按对应引脚电平判别。
*                  未做归属判别时，PD4 的下降沿会把 g_limit_pos1_irq_flag 误置 1。
*                  消抖在 motor_pos_poll() 中完成。
*    @author       Code Agent
*    @date         2026/11/12
**************************************************************************
*/
void EXTI4_IRQHandler(void)
{
    if (exti_interrupt_flag_get(EXTI_4) != RESET) {
        exti_interrupt_flag_clear(EXTI_4);

        if (g_exti4_owner == 0U) {
            /* PE4: POS 限位1 (开门限位) */
            if (gpio_input_bit_get(BSP_POS_LIMIT1_PORT, BSP_POS_LIMIT1_PIN) == RESET) {
                g_limit_pos1_irq_flag = 1U;
            }
        } else {
            /* PD4: 黑块窗口边沿 —— 双边沿触发（§4.2 D-1）。
             * 下降沿：进入低电平窗口，记录时刻；上升沿：离开窗口，算宽度。
             * 宽度必须在边沿时刻测量（§4.2 D-2），不能交给 10 ms 轮询。
             * 禁止在本分支内调用 bsp_exti_switch_to_* (含 gpio_init)，见 §8.1 第 9 条。 */
            TickType_t blk_now = xTaskGetTickCountFromISR();

            if (gpio_input_bit_get(BSP_BLACK_MARK_PORT, BSP_BLACK_MARK_PIN) == RESET) {
                /* 低电平 = 黑块窗口起点（正逻辑由内部上拉 + 低有效裁定保证） */
                g_blk_t_fall_ms = (uint32_t)blk_now;
            } else if (g_blk_t_fall_ms != 0U) {
                /* 高电平 = 窗口结束；宽度 = 上升 − 下降，不做容差、不取整（D-2）。
                 * g_blk_t_fall_ms == 0 表示没有配对的下降沿（切换后残留沿），丢弃。 */
                uint32_t width_ms = (uint32_t)blk_now - g_blk_t_fall_ms;

                g_blk_t_fall_ms = 0U;
                g_blk_w2_ms = (width_ms > 0xFFFFU) ? 0xFFFFU : (uint16_t)width_ms;
            } else {
                /* 无配对下降沿的上升沿：丢弃，不产生窗口 */
            }
        }
    }
}

/*************************************************************************
*    @brief        EXTI Lines 5-9 中断服务函数（仅处理 EXTI5）
*    @param        None
*    @retval       None
*    @note         由 PE5 (POS LIMIT2/关门限位) 下降沿触发，仅置位 g_limit_pos2_irq_flag。
*                  EXTI5-9 共用此 Handler，只处理 Line 5。
*                  消抖在 motor_pos_poll() 中完成。
*    @author       Code Agent
*    @date         2026/07/10
**************************************************************************
*/
void EXTI5_9_IRQHandler(void)
{
    if (exti_interrupt_flag_get(EXTI_5) != RESET) {
        exti_interrupt_flag_clear(EXTI_5);
        if (gpio_input_bit_get(BSP_POS_LIMIT2_PORT, BSP_POS_LIMIT2_PIN) == RESET) {
            g_limit_pos2_irq_flag = 1U;
        }
    }
}
