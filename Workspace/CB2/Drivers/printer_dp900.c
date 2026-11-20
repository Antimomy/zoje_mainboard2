#include "printer_dp900.h"

#include "bsp_uart.h"

#include "task.h"

/* ======== 私有宏定义 ======== */

/* ESC/POS 命令字节常量 */
#define ESC                     0x1BU
#define GS                      0x1DU

/* 状态查询命令 */
#define CMD_STATUS_LEN          3U     /* GS r 1: 3 字节 */

/* ESC @ / 初始化命令 */
#define CMD_INIT_LEN            2U     /* ESC @: 2 字节 */

/* ESC d n / 进纸命令 */
#define CMD_FEED_LEN            3U     /* ESC d n: 3 字节 */

/* ESC J n / 打印并进纸命令 */
#define CMD_PRINT_FEED_LEN      3U     /* ESC J n: 3 字节 */

/* GS V m / 切纸命令 */
#define CMD_CUT_LEN             3U     /* GS V m: 3 字节 */

/* 打印机状态响应字节：纸张传感器 bit 位 */
#define PAPER_END_BIT_SHIFT     2U     /* Bit2-3: 纸尽传感器 */
#define PAPER_END_MASK          0x0CU  /* (1<<2 | 1<<3) */
#define PAPER_END_VALUE         0x0CU  /* 11 = 纸尽 */

/* 超时轮询 tick 数: 10ms * N = 2s */
#define STATUS_POLL_MAX         200U   /* 2000ms / 10ms */

/* ======== 私有类型定义 ======== */

/*************************************************************************
*    @brief        打印机内部上下文
*    @note         维护当前通道、状态和忙碌标志
**************************************************************************
*/
typedef struct {
    uint8_t          uart_ch;        /* RS-485 通道索引 */
    uint8_t          initialized;    /* 是否已完成初始化 (0=否, 1=是) */
    volatile uint8_t busy;           /* 忙碌标志 (0=空闲, 1=忙碌) */
    printer_state_t  cached_state;   /* 上次状态查询的缓存结果 */
} printer_ctx_t;

/* ======== 全局变量 ======== */

/** 打印机内部上下文 (单实例，单打印机) */
static printer_ctx_t g_printer = {0U, 0U, 0U, PRINTER_STATE_OFFLINE};

/* ======== 私有函数声明 ======== */

/*************************************************************************
*    @brief        校验打印机是否已初始化
*    @param        None
*    @retval       1 = 已初始化, 0 = 未初始化
*    @note         所有公有函数调用前检查
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static uint8_t printer_is_initialized(void);

/*************************************************************************
*    @brief        获取函数耗时的 tick 数
*    @param        start_tick 起始 tick 值
*    @param        elapsed_ms 输出已流逝的毫秒数
*    @retval       None
*    @note         处理 FreeRTOS tick 回绕
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void printer_elapsed(TickType_t start_tick, uint32_t *elapsed_ms);

/*************************************************************************
*    @brief        向打印机发送原始命令字节
*    @param        data 命令字节数组指针
*    @param        len  命令字节数
*    @retval       None
*    @note         当前直连 UART3 阻塞发送，后续由 rs485_multi 统一管理
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void printer_send_raw(const uint8_t *data, uint16_t len);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 DP-EH900 热敏打印机模块
*    @param        uart_ch RS-485 通道索引 (当前仅支持 PRINTER_CH_UART3)
*    @retval       pdPASS 初始化成功
*    @retval       pdFAIL 通道无效
*    @note         记录 RS-485 通道号，复位内部状态
*                  当前通过 bsp_uart3_send/recv 系列 API 操作 UART3
*                  后续 rs485_multi 完成后引入统一收发接口
*                  必须在 bsp_uart3_init() 之后、FreeRTOS 调度器启动后调用
*                  多通道支持预留：新增通道时扩展 PRINTER_CH_xx 宏
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_init(uint8_t uart_ch)
{
    /* 参数校验：当前仅支持 UART3 */
    if (uart_ch != PRINTER_CH_UART3) {
        return pdFAIL;
    }

    g_printer.uart_ch     = uart_ch;
    g_printer.initialized = 1U;
    g_printer.busy        = 0U;
    g_printer.cached_state = PRINTER_STATE_OFFLINE;

    /*
     * 上电后向打印机发送一次初始化命令，确保打印机处于已知状态。
     * 注意: 此发送在 FreeRTOS 调度器启动前调用时可能存在风险，
     * 因为 bsp_uart3_send 不依赖调度器（纯轮询），所以安全。
     */
    {
        const uint8_t init_cmd[CMD_INIT_LEN] = {ESC, 0x40U};
        printer_send_raw(init_cmd, CMD_INIT_LEN);
    }

    /* 初始化成功，将缓存状态设为正常 */
    g_printer.cached_state = PRINTER_STATE_OK;

    return pdPASS;
}

/*************************************************************************
*    @brief        进纸 n 行
*    @param        lines 进纸行数 (1-255)
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令: ESC d n (1B 64 n)
*                  阻塞发送，逐字节轮询 TBE 标志
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_feed(uint8_t lines)
{
    if (!printer_is_initialized()) {
        return pdFAIL;
    }

    /* 零行不做任何操作 */
    if (lines == 0U) {
        return pdFAIL;
    }

    g_printer.busy = 1U;

    {
        const uint8_t cmd[CMD_FEED_LEN] = {ESC, 0x64U, lines};
        printer_send_raw(cmd, CMD_FEED_LEN);
    }

    g_printer.busy = 0U;

    return pdPASS;
}

/*************************************************************************
*    @brief        打印并进纸 n 点行
*    @param        dots 点行数 (1-255)
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令: ESC J n (1B 4A n)
*                  打印缓冲区内容并进纸 n 个点行 (1 点行 = 1/8mm)
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_print_and_feed(uint8_t dots)
{
    if (!printer_is_initialized()) {
        return pdFAIL;
    }

    /* 零点行不做任何操作 */
    if (dots == 0U) {
        return pdFAIL;
    }

    g_printer.busy = 1U;

    {
        const uint8_t cmd[CMD_PRINT_FEED_LEN] = {ESC, 0x4AU, dots};
        printer_send_raw(cmd, CMD_PRINT_FEED_LEN);
    }

    g_printer.busy = 0U;

    return pdPASS;
}

/*************************************************************************
*    @brief        切纸
*    @param        mode 切纸模式: PRINTER_CUT_FULL(0) 全切, PRINTER_CUT_PARTIAL(1) 半切
*    @retval       pdPASS 命令发送成功
*    @retval       pdFAIL 参数无效、模式不支持或打印机未初始化
*    @note         对应 ESC/POS 命令: GS V m (1D 56 m)
*                  全切完全切断纸张，半切保留部分连接点便于撕纸
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
BaseType_t printer_cut(uint8_t mode)
{
    if (!printer_is_initialized()) {
        return pdFAIL;
    }

    /* 仅支持全切(0)和半切(1) */
    if (mode > PRINTER_CUT_PARTIAL) {
        return pdFAIL;
    }

    g_printer.busy = 1U;

    {
        const uint8_t cmd[CMD_CUT_LEN] = {GS, 0x56U, mode};
        printer_send_raw(cmd, CMD_CUT_LEN);
    }

    g_printer.busy = 0U;

    return pdPASS;
}

/*************************************************************************
*    @brief        查询打印机当前状态
*    @retval       printer_state_t 打印机状态枚举值
*    @note         发送 GS r 1 (1D 72 01) 查询纸张传感器状态
*                  接收 1 字节状态回复，超时 2 秒判定为离线
*                  返回前根据状态字节映射到 printer_state_t:
*                  - 收到有效回复 → 检查缺纸位 → OK 或 PAPER_OUT
*                  - 超时无回复 → OFFLINE
*                  - 未初始化 → OFFLINE
*                  状态查询期间每 10ms 轮询一次环形缓冲区
*                  调用前会清空接收环形缓冲区以丢弃旧数据
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
printer_state_t printer_get_state(void)
{
    const uint8_t status_cmd[CMD_STATUS_LEN] = {GS, 0x72U, 0x01U};
    uint16_t      poll_count;
    uint8_t       status_byte;
    uint8_t       paper_end_flag;
    TickType_t    start_tick;
    (void)start_tick;

    if (!printer_is_initialized()) {
        return PRINTER_STATE_OFFLINE;
    }

    /* 清空接收环形缓冲区，丢弃旧响应数据 */
    bsp_uart3_flush_rx();

    /* 发送状态查询命令 */
    printer_send_raw(status_cmd, CMD_STATUS_LEN);

    /*
     * 轮询等待响应：每 10ms 检查一次环形缓冲区
     * 最大等待 2000ms (STATUS_POLL_MAX * 10ms)
     */
    start_tick = xTaskGetTickCount();
    for (poll_count = 0U; poll_count < STATUS_POLL_MAX; poll_count++) {
        if (bsp_uart3_rx_available() > 0U) {
            /* 收到响应字节 */
            status_byte = bsp_uart3_get_byte();
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(PRINTER_STATUS_POLL_MS));
    }

    /* 超时判定离线 */
    if (poll_count >= STATUS_POLL_MAX) {
        g_printer.cached_state = PRINTER_STATE_OFFLINE;
        return PRINTER_STATE_OFFLINE;
    }

    /* 解析状态字节 */
    /*
     * 标准 ESC/POS GS r 1 返回纸张传感器状态:
     * Bit 0-1: 纸将尽传感器 (0=正常, 3=纸将尽)
     * Bit 2-3: 纸尽传感器   (0=正常, 3=纸尽)
     * Bit 4:   未使用 (固定 1)
     * Bit 5-7: 未使用
     *
     * 仅检查纸尽位 (Bit 2-3)，纸将尽暂不触发报警。
     */
    paper_end_flag = (status_byte & PAPER_END_MASK) >> PAPER_END_BIT_SHIFT;

    if (paper_end_flag == (PAPER_END_VALUE >> PAPER_END_BIT_SHIFT)) {
        g_printer.cached_state = PRINTER_STATE_PAPER_OUT;
    } else {
        g_printer.cached_state = PRINTER_STATE_OK;
    }

    return g_printer.cached_state;
}

/*************************************************************************
*    @brief        扫描环形缓冲区，识别打印机主动上报（无需发送命令）
*    @param        None
*    @retval       PRINTER_STATE_PAPER_OUT 检测到缺纸上报 (EF 23 1A)
*    @retval       PRINTER_STATE_OK        检测到有纸上报 (FE 23 12)
*    @retval       PRINTER_STATE_OFFLINE   未检测到任何上报
*    @note         打印机缺纸时自动每秒上报 EF 23 1A，装纸后上报 FE 23 12（一次）
*                  本函数通过 bsp_uart3_peek_byte 扫描 3 字节签名，
*                  匹配成功后消费对应字节并更新缓存状态，未匹配时不消费数据。
*                  可在主循环或定时任务中高频调用（不产生 RS-485 总线流量）。
*                  扫描策略：从 tail 起逐字节搜索 0xEF/0xFE 起始符，
*                  若后续 2 字节匹配签名则消费整组；仅首字节命中而后续
*                  不匹配时跳过首字节继续扫描，避免死锁在噪声字节上。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
printer_state_t printer_poll_auto_report(void)
{
    uint16_t avail;
    uint16_t scan;
    uint16_t i;
    uint8_t  b0;
    uint8_t  b1;
    uint8_t  b2;

    if (!printer_is_initialized()) {
        return PRINTER_STATE_OFFLINE;
    }

    avail = bsp_uart3_rx_available();

    /* 至少需要 3 字节才能匹配完整签名 (EF/FE + 23 + 1A/12) */
    if (avail < 3U) {
        return PRINTER_STATE_OFFLINE;
    }

    /*
     * 从队首 (tail) 开始逐字节扫描起始符。
     * scan 范围限定在 avail - 2，确保后续 2 字节可 peek。
     */
    for (scan = 0U; scan < (uint16_t)(avail - 2U); scan++) {
        b0 = bsp_uart3_peek_byte(scan);

        /* 起始符必须为 EF (缺纸) 或 FE (有纸) */
        if ((b0 != PRINTER_AUTO_PAPER_OUT) && (b0 != PRINTER_AUTO_PAPER_OK)) {
            continue;
        }

        b1 = bsp_uart3_peek_byte((uint16_t)(scan + 1U));
        b2 = bsp_uart3_peek_byte((uint16_t)(scan + 2U));

        /* 第 2 字节固定为 0x23 */
        if (b1 != PRINTER_AUTO_REPORT_TAIL_1) {
            continue;
        }

        /* 根据起始符校验第 3 字节 */
        if ((b0 == PRINTER_AUTO_PAPER_OUT) && (b2 == PRINTER_AUTO_REPORT_TAIL_0)) {
            /* 缺纸: EF 23 1A — 每秒重复上报 */
        } else if ((b0 == PRINTER_AUTO_PAPER_OK) && (b2 == PRINTER_AUTO_REPORT_TAIL_2)) {
            /* 有纸: FE 23 12 — 装纸后仅上报一次 */
        } else {
            /* 起始符/0x23 命中但尾字节不符：跳过起始符继续 */
            continue;
        }

        /* 消费 scan 个无效字节 + 3 字节签名 */
        for (i = 0U; i < scan; i++) {
            (void)bsp_uart3_get_byte();
        }
        (void)bsp_uart3_get_byte();  /* EF 或 FE */
        (void)bsp_uart3_get_byte();  /* 23     */
        b2 = bsp_uart3_get_byte();   /* 1A 或 12 */

        /* 更新缓存状态 */
        if (b2 == PRINTER_AUTO_REPORT_TAIL_0) {
            g_printer.cached_state = PRINTER_STATE_PAPER_OUT;
        } else {
            g_printer.cached_state = PRINTER_STATE_OK;
        }

        return g_printer.cached_state;
    }

    return PRINTER_STATE_OFFLINE;
}

/*************************************************************************
*    @brief        紧急停止打印机
*    @param        None
*    @retval       None
*    @note         发送 ESC @ (1B 40) 初始化命令以复位打印机
*                  清空接收环形缓冲区，复位内部状态
*                  用于紧急停止 (0xF0) 或通信失联安全模式
*                  应在 10ms 内完成（满足 50ms 紧急停止约束）
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
void printer_stop(void)
{
    const uint8_t init_cmd[CMD_INIT_LEN] = {ESC, 0x40U};

    if (!printer_is_initialized()) {
        return;
    }

    /* 发送复位命令以中止打印 */
    printer_send_raw(init_cmd, CMD_INIT_LEN);

    /* 清空接收环形缓冲区 */
    bsp_uart3_flush_rx();

    /* 复位内部状态 */
    g_printer.busy         = 0U;
    g_printer.cached_state = PRINTER_STATE_OK;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        校验打印机是否已初始化
*    @param        None
*    @retval       1 = 已初始化, 0 = 未初始化
*    @note         所有公有函数调用前检查
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static uint8_t printer_is_initialized(void)
{
    return g_printer.initialized;
}

/*************************************************************************
*    @brief        获取函数耗时的 tick 数
*    @param        start_tick 起始 tick 值
*    @param        elapsed_ms 输出已流逝的毫秒数
*    @retval       None
*    @note         处理 FreeRTOS tick 回绕
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
#if 0
static void printer_elapsed(TickType_t start_tick, uint32_t *elapsed_ms)
{
    TickType_t current_tick;
    TickType_t diff;

    if (elapsed_ms == NULL) {
        return;
    }

    current_tick = xTaskGetTickCount();

    if (current_tick >= start_tick) {
        diff = current_tick - start_tick;
    } else {
        /* tick 回绕处理 */
        diff = (TickType_t)(-1U) - start_tick + current_tick + 1U;
    }

    *elapsed_ms = (uint32_t)(diff * (uint32_t)portTICK_PERIOD_MS);
}
#endif

/*************************************************************************
*    @brief        向打印机发送原始命令字节
*    @param        data 命令字节数组指针
*    @param        len  命令字节数
*    @retval       None
*    @note         当前直连 UART3 阻塞发送，后续由 rs485_multi 统一管理
*    @author       Antimomy
*    @date         2026/05/29
**************************************************************************
*/
static void printer_send_raw(const uint8_t *data, uint16_t len)
{
    if ((data == NULL) || (len == 0U)) {
        return;
    }

    /* 当前阶段直连 UART3 发送，后续通过 rs485_multi 通道统一管理 */
    bsp_uart3_send(data, len);
}
