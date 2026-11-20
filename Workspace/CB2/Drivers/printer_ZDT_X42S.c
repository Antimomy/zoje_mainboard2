/*************************************************************************
*    @brief        ZDT_X42S 热敏打印机驱动（ESC/POS 协议）
 *    @note         支持黑色矩形光栅位图打印
*                  通过 UART3 (9600-8-N-1, RS-485 Ch3) 通信
*                  移植自 PPPoE 项目 printer_ZDT_X42S 模块
*                  替换 tc_uart 依赖为 CB2 bsp_uart3 接口
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/

#include "printer_ZDT_X42S.h"
#include "printer_common.h"
#include "task_print.h"

#include "bsp_iwdg.h"
#include "bsp_rtt_log.h"
#include "bsp_uart.h"

#include "FreeRTOS.h"
#include "task.h"

/* ======== 宏定义 ======== */

/* CHG-050：整纸宽光栅尺寸。打印机纸宽 384 dot = 48 字节，
 * 与 PrintBlackRectRows() 内部 width_bytes ≤ 48 的栈上限一致。
 * GS v 0 的 xL/xH 字段单位是字节，故 10 dot 这类非 8 倍数的宽度
 * 必须铺进整纸宽光栅再用位图内容表达，不能直接填进 xL/xH。 */
#define PRINTER_RASTER_W_DOTS   384U
#define PRINTER_RASTER_W_BYTES  (PRINTER_RASTER_W_DOTS / 8U)

/* ======== 全局变量 ======== */

/** 打印机初始化标志 (0 = 未初始化, 1 = 已初始化) */
static uint8_t g_printer_zdt_initialized = 0U;

/** 纸张状态缓存 (true = 有纸, false = 缺纸)，由 printer_monitor() 更新 */
static bool g_printer_paper_ok = true;

/* P1-7: 暂停标志通过 printer_common.h 访问函数封装，不再直接 extern */

/* P1-1: 连续未匹配签名计数，超过阈值才 flush 缓冲区 */
#define PRINTER_MONITOR_MISS_THRESHOLD  5U
static uint8_t g_printer_monitor_miss_count = 0U;

/* P1-6: RTT 日志速率限制计数器 */
#define PRINTER_MONITOR_RTT_INTERVAL    50U   /* 每 50 次调用打印一次 dump */
static uint8_t g_printer_monitor_rtt_skip = 0U;

/* ======== 暂停标志实现 ======== */

/** 打印机暂停标志：非0 时打印段间循环等待（printer_pause_is_requested 返回 true） */
static volatile uint8_t g_printer_paused = 0U;

/*************************************************************************
*    @brief        设置打印机暂停/继续状态
*    @param        pause   0=继续, 非0=暂停
*    @note         跨模块访问接口，替代直接 extern 访问暂停标志。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
void printer_pause_set(uint8_t pause)
{
    if (pause != 0U) {
        g_printer_paused = 1U;
    } else {
        g_printer_paused = 0U;
    }
}

/*************************************************************************
*    @brief        获取当前暂停标志值
*    @param        None
*    @retval       0  继续状态
*    @retval       非0 暂停状态
*    @note         替代跨模块 extern 引用。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
uint8_t printer_pause_get(void)
{
    return g_printer_paused;
}

/*************************************************************************
*    @brief        查询是否请求暂停
*    @param        None
*    @retval       true  暂停请求中
*    @retval       false 未暂停（继续）
*    @note         语义化包装。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
bool printer_pause_is_requested(void)
{
    return (g_printer_paused != 0U);
}

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        初始化 ZDT_X42S 热敏打印机 UART 通信接口
*    @param        None
*    @retval       None
*    @note         P2-1: 简化为 void 返回。函数从不失败，原 bool 返回的
*                  错误处理路径均为死代码。
*                  bsp_uart3_init() 在系统启动时已被调用（main.c 中
*                  rs485_multi_init 内部），此处仅标记驱动侧已初始化。
*    @author       Antimomy
*    @date         2026/06/05
*    @date         2026/06/16 P2-1: 改为 void
**************************************************************************
*/
void printer_uart_init(void)
{
    /*
     * 防重复初始化：若已初始化则直接返回。
     * bsp_uart3_init() 在系统启动时已被调用（main.c 中 rs485_multi_init 内部），
     * 首次调用时确保驱动侧标记已初始化状态。
     */
    if (g_printer_zdt_initialized != 0U) {
        return;
    }
    /* bsp_uart3_init() 已在 main.c 中 rs485_multi_init() 内部调用，
     * 此处仅标记驱动侧已初始化，不再重复初始化 UART3 硬件。 */
    g_printer_zdt_initialized = 1U;
}

#if 0
/*************************************************************************
*    @brief        打印 QR 码（文本 + QR 码混合打印）
*    @param        m        QR 码型号 (0=Model1, 1=Model2, 2=Micro QR)
*    @param        n        QR 码大小 (1-16，数值越大尺寸越大)
*    @param        r        纠错等级 (0x30=L/7%, 0x31=M/15%, 0x32=Q/25%, 0x33=H/30%)
*    @param        data     待编码的数据指针（原始字节，可不以 '\0' 结尾）
*    @param        data_len 数据长度（字节）
*    @retval       true  命令序列发送成功
*    @retval       false 参数无效或打印机未初始化
*    @note         对应 ESC/POS QR 码命令序列:
*                  P2-2: 本函数使用打印机内置 QR 引擎（GS ( k 命令），
*                  已改用 qr_print_as_bitmap（本地编码 + GS v 0 光栅位图）。
*                  本函数保留以供兼容，不建议在新代码中使用。
*                  1. ESC @ 初始化打印机
*                  2. ESC a 1 居中对齐
*                  3. 打印 data 文本内容
*                  4. LF 换行
*                  5. GS ( k 选择 QR 码型号
*                  6. GS ( k 设置 QR 码大小
*                  7. GS ( k 设置纠错等级
*                  8. GS ( k 存储 QR 码数据
*                  9. GS ( k 打印 QR 码
*                  10. LF 换行
*                  各主要命令间插入 5ms 延迟以保证打印机处理时间
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool PRINTER_ZDT_X42S_PrintQr(uint8_t m, uint8_t n, uint8_t r,
                               const uint8_t *data, uint16_t data_len)
{
    uint8_t  cmd_init[]  = {0x1B, 0x40};
    uint8_t  cmd_model[] = {0x1D, 0x28, 0x6B, 0x04, 0x00, 0x31, 0x41, 0x00, 0x00};
    uint8_t  cmd_size[]  = {0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x43, 0x00};
    uint8_t  cmd_ecc[]   = {0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x45, 0x00};
    uint8_t  cmd_print[] = {0x1D, 0x28, 0x6B, 0x03, 0x00, 0x31, 0x51, 0x30};
    uint8_t  cmd_align[] = {0x1B, 0x61, 0x01};
    uint8_t  cmd_lf[]    = {0x0A};
    uint8_t  store_hdr[8];
    uint16_t store_len;
    uint8_t  pL;
    uint8_t  pH;

    /* 参数校验 */
    if ((data == NULL) || (data_len == 0U)) {
        return false;
    }
    if ((n < 1U) || (n > 16U)) {
        return false;
    }
    if ((r < 0x30U) || (r > 0x33U)) {
        return false;
    }
    /* P2-8: 校验 m 参数范围 (0=Model1, 1=Model2, 2=Micro QR) */
    if (m > 2U) {
        return false;
    }

    /* 确保打印机已初始化 */
    if (g_printer_zdt_initialized == 0U) {
        printer_uart_init();
    }

    /* 入口喂狗 — PrintQr 可能阻塞较久 */
    bsp_iwdg_feed();
    LOG_INFO("[PRINT-QR] ENTRY: m=%u n=%u r=%u data_len=%u",
             (unsigned int)m, (unsigned int)n, (unsigned int)r, (unsigned int)data_len);

    /* 设置 QR 码参数到命令数组 */
    cmd_model[7] = m;
    cmd_size[7]  = n;
    cmd_ecc[7]   = r;

    /* 计算存储命令长度和数据 */
    store_len = (uint16_t)(data_len + 3U);
    pL = (uint8_t)(store_len & 0xFFU);
    pH = (uint8_t)((store_len >> 8) & 0xFFU);

    /* 构造存储命令头: GS ( k pL pH 31 50 30 */
    store_hdr[0] = 0x1DU;
    store_hdr[1] = 0x28U;
    store_hdr[2] = 0x6BU;
    store_hdr[3] = pL;
    store_hdr[4] = pH;
    store_hdr[5] = 0x31U;
    store_hdr[6] = 0x50U;
    store_hdr[7] = 0x30U;

    /* ======== ESC/POS 10 步打印流程 (诊断日志已精简) ======== */

    /* STEP1: ESC @ 初始化打印机 */
    bsp_uart3_send(cmd_init, (uint16_t)sizeof(cmd_init));
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* STEP2: ESC a 1 居中对齐 */
    bsp_uart3_send(cmd_align, (uint16_t)sizeof(cmd_align));

    /* STEP3: 打印文本内容 */
    bsp_uart3_send(data, data_len);

    /* STEP4: LF 换行 */
    bsp_uart3_send(cmd_lf, (uint16_t)sizeof(cmd_lf));
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* 喂狗 — 文本发送完成 */
    bsp_iwdg_feed();

    /* STEP5: GS ( k 选择 QR 码型号 */
    bsp_uart3_send(cmd_model, (uint16_t)sizeof(cmd_model));
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* STEP6: GS ( k 设置 QR 码大小 */
    bsp_uart3_send(cmd_size, (uint16_t)sizeof(cmd_size));
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* 喂狗 — QR 参数设置过半 */
    bsp_iwdg_feed();

    /* STEP7: GS ( k 设置纠错等级 */
    bsp_uart3_send(cmd_ecc, (uint16_t)sizeof(cmd_ecc));
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* STEP8: GS ( k 存储 QR 码数据头 */
    bsp_uart3_send(store_hdr, (uint16_t)sizeof(store_hdr));

    /* STEP9: 存储 QR 码数据内容 */
    bsp_uart3_send(data, data_len);
    vTaskDelay(pdMS_TO_TICKS(5U));

    /* 喂狗 — 数据存储完成，即将打印 */
    bsp_iwdg_feed();

    /* STEP10: GS ( k 打印 QR 码 + LF */
    bsp_uart3_send(cmd_print, (uint16_t)sizeof(cmd_print));
    bsp_uart3_send(cmd_lf, (uint16_t)sizeof(cmd_lf));

    LOG_INFO("[PRINTER] PrintQr: size=%u data=\"%.*s\"", (unsigned int)n, (int)data_len, (const char *)data);
    return true;
}

/*************************************************************************
*    @brief        打印居中黑色矩形（GS v 0 光栅位图模式）
*    @param        rect_width    矩形宽度（点），必须为 8 的倍数
*    @param        rect_height   矩形高度（点）
*    @param        rect_segments 分段数（将高度均分发送，余数分配到前几段）
*    @retval       true  命令序列发送成功
*    @retval       false 参数无效或打印机未初始化
*    @note         对应 ESC/POS 命令:
*                  US w 0 开串口 → ESC a 1 居中 → GS v 0 光栅位图
*                  每行 byte = width / 8，全部字节填充 0xFF（全黑）
*                  逐行发送，行间 1s 间隔（10×100ms 喂狗+暂停检查）
*                  宽度字节数不得超过 48（line_buf 栈数组硬上限）
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
#endif

bool PRINTER_ZDT_X42S_PrintBlackRect(uint16_t rect_width,
                                      uint16_t rect_height,
                                      uint16_t rect_segments)
{
    (void)rect_segments;
    if (rect_height < 64U) {
        rect_height = 64U;
    }
    return PRINTER_ZDT_X42S_PrintBlackRectRows(rect_width, rect_height,
                                                0U, rect_height);
}

bool PRINTER_ZDT_X42S_PrintBlackRectRows(uint16_t rect_width,
                                          uint16_t rect_height,
                                          uint16_t start_row,
                                          uint16_t end_row)
{
    uint8_t  row_buf[8U + 48U];  /* GS v 0 header(8B) + bitmap data(≤48B)，合并一次发送 */
    uint16_t width_bytes;
    uint16_t row;
    uint8_t  i;

    /* 参数校验 */
    if ((rect_width == 0U) || (rect_height == 0U)
        || (start_row >= end_row) || (end_row > rect_height)) {
        return false;
    }
    if ((rect_width % 8U) != 0U) {
        return false;
    }

    width_bytes = (uint16_t)(rect_width / 8U);
    if (width_bytes > 48U) {
        return false;
    }

    /* 确保打印机已初始化 */
    if (g_printer_zdt_initialized == 0U) {
        printer_uart_init();
    }

    /* 入口喂狗 */
    bsp_iwdg_feed();

    /* 构造 GS v 0 header（前 8 字节固定部分） */
    row_buf[0U] = 0x1DU;
    row_buf[1U] = 0x76U;
    row_buf[2U] = 0x30U;
    row_buf[3U] = 0x00U;
    row_buf[4U] = (uint8_t)(width_bytes & 0xFFU);
    row_buf[5U] = (uint8_t)((width_bytes >> 8) & 0xFFU);
    row_buf[6U] = 0x01U;   /* 每段 1 行，走纸 1 dot */
    row_buf[7U] = 0x00U;

    /* header 之后全部填充 0xFF（黑） */
    for (i = 8U; i < (uint8_t)(8U + width_bytes); i++) {
        row_buf[i] = 0xFFU;
    }

    LOG_INFO("[PRINT-RECT] %ux%u rows=%u..%u, %u bytes/row",
             (unsigned int)rect_width, (unsigned int)rect_height,
             (unsigned int)start_row, (unsigned int)end_row,
             (unsigned int)width_bytes);

    /* 逐行发送：首行 US w 0 + ESC a 1 + GS v 0 + data 合并发送 */
    for (row = start_row; row < end_row; row++) {
        bsp_iwdg_feed();
        if (row == start_row) {
            /* 首行：US w 0(开串口) + ESC a 1(居中) + GS v 0 header + data */
            uint8_t first[3U + 3U + 8U + 48U];
            uint8_t fi;
            first[0U] = 0x1FU;  /* US  w 0  开串口 */
            first[1U] = 0x77U;
            first[2U] = 0x00U;
            first[3U] = 0x1BU;  /* ESC a 1  居中 */
            first[4U] = 0x61U;
            first[5U] = 0x01U;
            for (fi = 0U; fi < (uint8_t)(8U + width_bytes); fi++) {
                first[6U + fi] = row_buf[fi];
            }
            bsp_uart3_send(first, (uint16_t)(6U + 8U + width_bytes));
        } else {
            bsp_uart3_send(row_buf, (uint16_t)(8U + width_bytes));
        }

        if (task_print_wrap_cursor_is_active() != 0U) {
            task_print_wrap_cursor_update_row((uint16_t)(row + 1U));
        }

        /* CHG-039 R-3：中止判据不再受 cursor_active 门控 —— 同步整幅打印
         * （task_print_wrap_layout）不经队列、不置端点，若仍沿用旧门控则
         * 0xF0 急停要等整块黑块打完（384×64 约 3.8 s）才生效。现改为每行
         * 都检查，急停在下一个行边界即停。
         * 中止标志的清零归属（CHG-039 G4-R3 / P1-1，用户裁定「每次继续/
         * 开始都是重新开始」）：排队作业路径在 task_print_run() 取到作业
         * 后立即清 0；同步整幅路径由 cmd_wrap_wait_printer_idle() 在端点
         * 确认空闲后清 0。本函数执行期间不会有人清标志，逐行判据有效。
         * 生效时延（静态推算，未实测）：9600 bps 下一行数据 ≈58 ms 发送
         * + 行间 vTaskDelay 60 ms ⇒ 实际约 118~230 ms，**不是 60 ms**。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            return false;
        }

        /* CHG-039 G4-R3 / P1-2（用户裁定「暂停作废」）：暂停期间急停 → 立即收手。
         * 喂狗 + 暂停检查 */
        bsp_iwdg_feed();
        while (printer_pause_is_requested()) {
            if (task_print_wrap_abort_is_requested() != 0U) {
                return false;
            }
            vTaskDelay(pdMS_TO_TICKS(50U));
            bsp_iwdg_feed();
        }
        /* 行间延时 60ms (历史值曾为 100ms, 实际实现以本行为准) */
        vTaskDelay(pdMS_TO_TICKS(60U));
    }

    LOG_INFO("[PRINTER] PrintRect: %ux%u dots done",
             (unsigned int)rect_width, (unsigned int)rect_height);
    return true;
}

/*************************************************************************
*    @brief        把一个小尺寸实心黑块铺进整纸宽光栅打印（CHG-050）
*    @param        width_dots   黑块宽度（dot），1 ~ 384
*    @param        height_rows  黑块高度（行 = dot），1 ~ 64
*    @param        right_margin_dots  黑块右边缘到纸张右边缘的点数
*    @retval       true  命令序列发送成功
*    @retval       false 参数无效
*    @note         与 PRINTER_ZDT_X42S_PrintBlackRectRows() 的区别：
*                  1. 不把高度抬到 64（允许 10 行这种极小高度）；
*                  2. 光栅宽度固定为整纸宽 384 dot（48 字节），不是
*                     width_dots 向上取整 —— 因为 GS v 0 的 xL/xH 单位是
*                     字节，10 dot 无法表达；铺进整纸宽光栅后行宽恒定，
*                     落点完全由位图内容决定，也就不依赖 ESC a n 的对齐
*                     语义（该语义在 Doc/output/2.硬件/ 资料中缺失）；
*                  3. 黑点可只占一行光栅的一部分，其余位留白；
*                  4. 首行同样以 US w 0 开头，但**不**发 ESC a 1，
*                     避免被推成居中而破坏「靠某一端」的意图。
*                  横向位置按整纸宽坐标计算，right_margin_dots 为黑块右边距。
*                  逐行发送：每行 abort 判据、喂狗、暂停等待（急停可越出）、
*                  行间 60 ms 延时，与既有黑块函数一致。
*    @author       Antimomy
*    @date         2026/11/11
**************************************************************************
*/
bool PRINTER_ZDT_X42S_PrintEdgeBlock(uint16_t width_dots,
                                      uint16_t height_rows,
                                      uint16_t right_margin_dots)
{
    /* 整纸宽光栅：384 dot / 8 = 48 字节（与 PrintBlackRectRows 的硬上限一致） */
    uint8_t  row_buf[8U + 48U];
    uint16_t start_dot;
    uint16_t dot;
    uint16_t row;
    uint16_t b;
    uint8_t  r;
    uint8_t  i;

    /* 参数校验 */
    if ((width_dots == 0U) || (width_dots > PRINTER_RASTER_W_DOTS)
        || (right_margin_dots > PRINTER_RASTER_W_DOTS)
        || ((uint32_t)width_dots + (uint32_t)right_margin_dots > PRINTER_RASTER_W_DOTS)
        || (height_rows == 0U) || (height_rows > 64U)) {
        return false;
    }

    /* 确保打印机已初始化 */
    if (g_printer_zdt_initialized == 0U) {
        printer_uart_init();
    }

    /* 入口喂狗 */
    bsp_iwdg_feed();

    /* 构造 GS v 0 header：xL/xH = 48 字节（整纸宽），yL/yH = 1 行 */
    row_buf[0U] = 0x1DU;
    row_buf[1U] = 0x76U;
    row_buf[2U] = 0x30U;
    row_buf[3U] = 0x00U;
    row_buf[4U] = (uint8_t)(PRINTER_RASTER_W_BYTES & 0xFFU);
    row_buf[5U] = (uint8_t)((PRINTER_RASTER_W_BYTES >> 8U) & 0xFFU);
    row_buf[6U] = 0x01U;   /* 每段 1 行，走纸 1 dot */
    row_buf[7U] = 0x00U;

    /* 位图区先全部留白 */
    for (i = 0U; i < (uint8_t)PRINTER_RASTER_W_BYTES; i++) {
        row_buf[8U + i] = 0x00U;
    }

    /* 字符位图为适应纸面方向做了左右镜像，因此光栅低列对应纸面右侧。
     * 纸面右边距为 right_margin_dots 时，黑块直接从同编号的光栅列开始。 */
    start_dot = right_margin_dots;
    for (dot = start_dot; dot < (uint16_t)(start_dot + width_dots); dot++) {
        b = (uint16_t)(dot / 8U);
        r = (uint8_t)(7U - (uint8_t)(dot % 8U));
        row_buf[8U + b] |= (uint8_t)(0x01U << r);
    }

    LOG_INFO("[PRINT-EDGE] %ux%u dots right_margin=%u start_dot=%u tail_bytes=%02X %02X",
             (unsigned int)width_dots, (unsigned int)height_rows,
             (unsigned int)right_margin_dots, (unsigned int)start_dot,
             (unsigned int)row_buf[8U + PRINTER_RASTER_W_BYTES - 2U],
             (unsigned int)row_buf[8U + PRINTER_RASTER_W_BYTES - 1U]);

    for (row = 0U; row < height_rows; row++) {
        bsp_iwdg_feed();

        if (row == 0U) {
            /* 首行：US w 0(开串口) + GS v 0 header + data，合并一次发送。
             * 故意不发 ESC a n：光栅已是整纸宽，对齐命令对落点无影响，
             * 也就不依赖该命令的 n 取值语义（资料缺失，属二手资料依赖）。 */
            uint8_t first[3U + 8U + 48U];
            uint8_t fi;
            first[0U] = 0x1FU;  /* US  w 0  开串口 */
            first[1U] = 0x77U;
            first[2U] = 0x00U;
            for (fi = 0U; fi < (uint8_t)(8U + PRINTER_RASTER_W_BYTES); fi++) {
                first[3U + fi] = row_buf[fi];
            }
            bsp_uart3_send(first, (uint16_t)(3U + 8U + PRINTER_RASTER_W_BYTES));
        } else {
            bsp_uart3_send(row_buf, (uint16_t)(8U + PRINTER_RASTER_W_BYTES));
        }

        /* CHG-050：中止判据逐行检查，急停在下一个行边界即生效。
         * 中止标志的清零归属见 PrintBlackRectRows() 中的说明，本函数
         * 执行期间不会有人清标志，故判据有效。 */
        if (task_print_wrap_abort_is_requested() != 0U) {
            return false;
        }

        /* 喂狗 + 暂停检查（暂停期间急停 → 立即收手） */
        bsp_iwdg_feed();
        while (printer_pause_is_requested()) {
            if (task_print_wrap_abort_is_requested() != 0U) {
                return false;
            }
            vTaskDelay(pdMS_TO_TICKS(50U));
            bsp_iwdg_feed();
        }
        vTaskDelay(pdMS_TO_TICKS(60U));
    }

    LOG_INFO("[PRINTER] PrintEdgeBlock: %ux%u dots done",
             (unsigned int)width_dots, (unsigned int)height_rows);
    return true;
}

/*************************************************************************
*    @brief        非阻塞查询打印机是否有纸（仅扫描环形缓冲区已接收数据）
*    @param        None
*    @retval       true  有纸或未检测到异常，可以打印
*    @retval       false 明确检测到缺纸上报 (EF 23 1A) 或未初始化
*    @note         不发任何命令，零总线流量，立即返回。
*                  打印机缺纸时每秒自动上报 EF 23 1A，
*                  本函数通过 bsp_uart3_peek_byte 扫描签名，
*                  命中则消费并返回 false，未命中则假定有纸返回 true。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
void printer_monitor(void)
{
    uint16_t avail;
    uint16_t scan;
    uint16_t i;
    uint8_t  b0, b1, b2;
    bool     found;

    if (g_printer_zdt_initialized == 0U) {
        return;
    }

    avail = bsp_uart3_rx_available();
    if (avail < 3U) {
        /* P1-1: 数据不足时不清空缓冲区，等待下次积累 */
        g_printer_monitor_miss_count = 0U;
        return;
    }

    /* P1-6: 速率限制 -- 每 PRINTER_MONITOR_RTT_INTERVAL 次调用打印一次 dump */
    g_printer_monitor_rtt_skip++;
    if (g_printer_monitor_rtt_skip >= PRINTER_MONITOR_RTT_INTERVAL) {
        g_printer_monitor_rtt_skip = 0U;
        {
            uint16_t j;
            SEGGER_RTT_printf(0, "[UART3-RX] %u bytes:", (unsigned int)avail);
            for (j = 0U; j < avail && j < 32U; j++) {
                SEGGER_RTT_printf(0, " %02X", bsp_uart3_peek_byte(j));
            }
            if (avail > 32U) {
                SEGGER_RTT_printf(0, " ...(+%u)", (unsigned int)(avail - 32U));
            }
            SEGGER_RTT_printf(0, "\n");
        }
    }

    found = false;
    for (scan = 0U; scan < (uint16_t)(avail - 2U); scan++) {
        b0 = bsp_uart3_peek_byte(scan);
        b1 = bsp_uart3_peek_byte((uint16_t)(scan + 1U));
        b2 = bsp_uart3_peek_byte((uint16_t)(scan + 2U));

        if ((b0 == 0xEFU) && (b1 == 0x23U) && (b2 == 0x1AU)) {
            found = true;
            break;
        }
        if ((b0 == 0xFEU) && (b1 == 0x23U) && (b2 == 0x12U)) {
            found = true;
            break;
        }
    }

    if (!found) {
        /* P1-1: 连续未匹配计数，超过阈值才 flush，避免丢弃跨调用边界的签名 */
        g_printer_monitor_miss_count++;
        if (g_printer_monitor_miss_count >= PRINTER_MONITOR_MISS_THRESHOLD) {
            bsp_uart3_flush_rx();
            g_printer_monitor_miss_count = 0U;
        }
        return;
    }

    /* 匹配成功，重置 miss 计数 */
    g_printer_monitor_miss_count = 0U;

    /* 消费 scan 个无效字节 + 3 字节签名 */
    for (i = 0U; i < scan; i++) {
        (void)bsp_uart3_get_byte();
    }
    (void)bsp_uart3_get_byte();
    (void)bsp_uart3_get_byte();
    b2 = bsp_uart3_get_byte();

    if (b2 == 0x1AU) {
        if (g_printer_paper_ok) {
            g_printer_paper_ok = false;
            LOG_INFO("[PRINTER] <<< PAPER OUT >>>");
        }
    } else {
        if (!g_printer_paper_ok) {
            g_printer_paper_ok = true;
            LOG_INFO("[PRINTER] paper loaded OK");
        }
    }
}

/*************************************************************************
*    @brief        主动查询打印机纸张状态（发送 GS r 1 并等待响应）
*    @param        None
*    @retval       true  有纸
*    @retval       false 缺纸、超时或未初始化
*    @note         标准 ESC/POS 命令: GS r 1 (1D 72 01)，返回 1 字节状态。
*                  Bit 2-3 为纸尽传感器: 11 = 纸尽, 其他 = 有纸。
*                  等待最多 200ms，收到后更新 g_printer_paper_ok 并打日志。
*                  建议 500ms~1s 调用一次。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
bool printer_query_paper(void)
{
    const uint8_t cmd_open[]  = {0x1FU, 0x77U, 0x00U};  /* US w 0: 打开串口 */
    const uint8_t cmd_query[] = {0x1DU, 0x72U, 0x01U};  /* GS r 1: 查询状态 */
    uint8_t       status_byte;
    TickType_t    start_tick;
    uint32_t      elapsed;

    if (g_printer_zdt_initialized == 0U) {
        return false;
    }

    /* 清空旧数据 */
    bsp_uart3_flush_rx();

    /* 先打开串口（确保打印机可以发送数据） */
    bsp_uart3_send(cmd_open, (uint16_t)sizeof(cmd_open));
    vTaskDelay(pdMS_TO_TICKS(10U));

    /* 发送查询命令 */
    bsp_uart3_send(cmd_query, (uint16_t)sizeof(cmd_query));

    /* 等待 1 字节响应，最多 200ms */
    start_tick = xTaskGetTickCount();
    for (;;) {
        if (bsp_uart3_rx_available() >= 1U) {
            break;
        }
        {
            TickType_t now = xTaskGetTickCount();
            elapsed = (uint32_t)((now >= start_tick)
                ? (now - start_tick) * (uint32_t)portTICK_PERIOD_MS
                : ((TickType_t)(-1U) - start_tick + now + 1U) * (uint32_t)portTICK_PERIOD_MS);
        }
        if (elapsed >= 200U) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(5U));
    }

    status_byte = bsp_uart3_get_byte();

    /* 检查 Bit 2-3: 纸尽传感器 (11 = 缺纸) */
    if ((status_byte & 0x0CU) == 0x0CU) {
        if (g_printer_paper_ok) {
            g_printer_paper_ok = false;
            LOG_INFO("[PRINTER] query: <<< PAPER OUT >>> (status=0x%02X)",
                     (unsigned int)status_byte);
        }
        return false;
    }

    if (!g_printer_paper_ok) {
        g_printer_paper_ok = true;
        LOG_INFO("[PRINTER] query: paper OK (status=0x%02X)",
                 (unsigned int)status_byte);
    }
    return true;
}

bool printer_check_paper(void)
{
    if (g_printer_zdt_initialized == 0U) {
        return false;
    }
    return g_printer_paper_ok;
}

/*************************************************************************
*    @brief        查询打印机当前是否缺纸（读取缓存，立即返回）
*    @param        None
*    @retval       true  当前缺纸
*    @retval       false 有纸
*    @note         不发任何命令，零总线流量，立即返回。
*                  缓存由 printer_monitor() 在后台更新。
*                  用于 App 层周期性上报缺纸异常。
*    @author       Antimomy
*    @date         2026/06/14
**************************************************************************
*/
bool printer_is_paper_out(void)
{
    if (g_printer_zdt_initialized == 0U) {
        return false;
    }
    return !g_printer_paper_ok;
}

/*************************************************************************
*    @brief        停止打印：进纸
*    @param        feed_lines  进纸行数（建议 4-5 行）
*    @retval       true  命令发送成功
*    @retval       false 打印机未初始化
*    @note         对应 ESC/POS 命令: ESC d n 进纸 → ESC d n 进纸（无切刀）
*                  各命令间插入 vTaskDelay 200ms 以保证进纸完成后再切纸
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool printer_uart_stop(uint8_t feed_lines)
{
    uint8_t cmd_feed[] = {0x1B, 0x33, 0x01,                      /* ESC 3 1: 行距1点 */
                          0x1B, 0x64, 0x00,                      /* ESC d n: 走纸n点 */
                          0x1B, 0x32};                           /* ESC 2: 恢复默认行距 */

    /* 确保打印机已初始化 */
    if (g_printer_zdt_initialized == 0U) {
        printer_uart_init();
    }

    /* 入口喂狗 — 进纸可能阻塞 */
    bsp_iwdg_feed();

    /* 设置走纸点数 */
    cmd_feed[5U] = feed_lines;

    /* 走纸 feed_lines 点 */
    bsp_uart3_send(cmd_feed, (uint16_t)sizeof(cmd_feed));

    LOG_INFO("[PRINTER] Stop: feed %u dots", (unsigned int)feed_lines);
    return true;
}
