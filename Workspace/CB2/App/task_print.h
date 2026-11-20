/*************************************************************************
*    @file        task_print.h
*    @brief       独立打印任务模块 -- 队列驱动，与 cmd_dispatch 解耦
*    @note        收帧任务 -> cmd_dispatch -> 队列消息 -> 立即回 ACK
*                 打印任务 -> 从队列取消息 -> 独立执行打印 -> 段间检查暂停
*                 解决 0x17 命令在 cmd_dispatch 任务中同步阻塞执行
*                 导致打印期间收不到 0x18 暂停命令的问题。
*                 支持黑色方块打印（PRINT_JOB_BLACKRECT）和停止（PRINT_JOB_STOP）。
*    @author      Antimomy
*    @date        2026/06/16
**************************************************************************
*/

#ifndef __TASK_PRINT_H__
#define __TASK_PRINT_H__

#include <stdint.h>
#include <stdbool.h>

#include "FreeRTOS.h"
#include "queue.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 打印命令类型 ======== */

/*************************************************************************
*    @brief        打印命令类型枚举
*    @note         PRINT_JOB_NUMBER:           数字打印，数据在 number 字段中
*                  PRINT_JOB_BLACKRECT:        黑色方块打印，数据在 rect 字段中
*                  PRINT_JOB_STOP:             停止打印（进纸）
**************************************************************************
*/
typedef enum {
    PRINT_JOB_NUMBER          = 0x01,  /* 数字打印（GS v 0 光栅位图） */
    PRINT_JOB_BLACKRECT       = 0x02,  /* 黑色方块打印 */
    PRINT_JOB_STOP            = 0x00,  /* 停止打印 */
    PRINT_JOB_FEED            = 0x04,  /* 空行进纸（仅 LF，不切纸） */
    PRINT_JOB_WRAP_FEED_1     = 0x05,  /* 包针周期：黑块前进纸 */
    PRINT_JOB_WRAP_BLACKRECT  = 0x06,  /* 包针周期：黑块 */
    PRINT_JOB_WRAP_FEED_2     = 0x07,  /* 包针周期：编号前进纸 */
    PRINT_JOB_WRAP_NUMBER     = 0x08   /* 包针周期：编号 */
} print_cmd_t;

/* CHG-039 R-2 / R-4：0x48 与 0x17 action=0x03 改为在调用者上下文直接调用
 * task_print_wrap_layout()，不再经队列，因此未新增作业类型；
 * PRINT_JOB_WRAP_FEED_1/2 与 PRINT_JOB_WRAP_BLACKRECT/NUMBER 现仅由
 * 历史 0x48 断点续打路径使用，该路径已删除（见 cmd_dispatch.c 说明）。 */

/* ======== CHG-039：0x12 包针联动版面进纸高度 ======== */
/* 单位 dot（1 dot ≈ 0.125 mm，8 dot ≈ 1 mm）。203 dpi 下 1 mm = 8 dot。
 * 中间空行保持 30 dot；编号后短空行和尾空行按 2026-11-12 指令均设为约 2 cm。 */

#ifndef WRAP_PRINT_MID_FEED_DOTS
/** 黑块与编号之间的空行高度（30 dot ≈ 3.75 mm，取整一行） */
#define WRAP_PRINT_MID_FEED_DOTS    30U
#endif

#ifndef WRAP_PRINT_TRAIL_FEED_DOTS
/** 编号之后的尾空行高度（约 2 cm）
 *  CHG-050：本宏仍是整个版面最后一段，但其前插入了「短空行 + 小黑色块」
 *  两段，因此「编号之后紧接尾空行」不再成立（见下方 CHG-050 宏组）。 */
#define WRAP_PRINT_TRAIL_FEED_DOTS  160U
#endif

/* ======== CHG-050：编号之后追加短空白、定位空白和靠右小黑块 ======== */
/* 需求原文（用户 2026-11-11，不得改写）：
 *   「现在在打印中添加 打印完字符块后打印空格然后打印 靠左 宽10个像素点
 *     搞10点的黑色块 再打印长空格」
 * PM 判读（已登记为 PM 结论、非用户原文）：
 *   (a)「打印空格」= 一条短进纸空行（与后文「再打印长空格」的尾空行相对），
 *      本项目不使用 ESC/POS 文本模式，编号走 GS v 0 光栅位图，故不是打印
 *      空格字符；
 *   (b)「宽10个像素点搞10点的」= 10 dot × 10 dot 的方块；但存在第二种读法
 *      （宽固定 10 dot、高度另行确定），因此宽度与高度拆成两个独立宏，
 *      改其中一个数字不需要动逻辑；
 *   (c)「靠左」= 贴纸左边缘（纸宽 384 dot），不是居中。
 * 四个宏相互独立，且与 WRAP_PRINT_MID_FEED_DOTS / WRAP_PRINT_TRAIL_FEED_DOTS
 * 互不共用。单位 dot（1 dot ≈ 0.125 mm，8 dot ≈ 1 mm）。均为编译期宏，不占 RAM。 */

#ifndef WRAP_PRINT_TAIL_GAP_FEED_DOTS
/** 编号与小黑色块之间的短空行高度（默认 160 dot ≈ 20 mm）
 *  可为 0：task_print_feed_dots(0) 表示「本段不走纸」（CHG-039 审核 P3-1
 *  已修复，0 不再回退成 WRAP_PRINT_MID_FEED_DOTS）。 */
#define WRAP_PRINT_TAIL_GAP_FEED_DOTS   30U
#endif

#ifndef WRAP_PRINT_TAIL_BLOCK_W_DOTS
/** 小黑色块宽度（dot）。默认 10 dot = 1.25 mm；与高度独立可调。
 *  不要求为 8 的倍数：GS v 0 的 xL/xH 单位是字节，10 无法直接填进去，
 *  驱动内部把 10 个点铺进整纸宽 384 dot(48 B) 的光栅行，其余位留白，
 *  纸面墨点宽度仍是 10 dot。 */
#define WRAP_PRINT_TAIL_BLOCK_W_DOTS    10U
#endif

#ifndef WRAP_PRINT_TAIL_BLOCK_H_DOTS
/** 小黑色块高度（dot）。默认 10 dot = 1.25 mm，与宽度独立可调。
 *  实现上等价于光栅行数：每发一行 GS v 0（yL=1）走纸 1 dot，10 行 = 10 dot。 */
#define WRAP_PRINT_TAIL_BLOCK_H_DOTS    10U
#endif

#ifndef WRAP_PRINT_TAIL_BLOCK_RIGHT_MARGIN_DOTS
/** 第二块右边缘距纸张右边缘 160 dot ≈ 20 mm。 */
#define WRAP_PRINT_TAIL_BLOCK_RIGHT_MARGIN_DOTS  160U
#endif

#ifndef WRAP_PRINT_BLOCK_START_DISTANCE_DOTS
/** 第一块起点到第二块起点的纵向距离：800 dot ≈ 100 mm。 */
#define WRAP_PRINT_BLOCK_START_DISTANCE_DOTS  800U
#endif

/* ======== 打印任务消息结构 ======== */

/*************************************************************************
*    @brief        打印任务队列消息结构
*    @note         cmd 字段区分作业类型：
*                  PRINT_JOB_NUMBER   -> 使用 number 字段
*                  PRINT_JOB_BLACKRECT -> 使用 rect 字段
*                  PRINT_JOB_STOP     -> 无需数据字段
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
typedef struct {
    print_cmd_t cmd;                     /* 命令类型 */
    uint16_t start_row;                  /* 范围打印起始行（含） */
    uint16_t end_row;                    /* 范围打印结束行（不含，0=完整） */
    uint8_t restore_cursor;              /* 完成后恢复指定端点（仅包针作业） */
    uint8_t restore_stage;
    uint16_t restore_row;
    struct {
        uint16_t width;                  /* 矩形宽度（点，8 的倍数） */
        uint16_t height;                 /* 矩形高度（点） */
        uint16_t segments;               /* 分段数 */
    } rect;                              /* 黑色方块打印作业 */
    struct {
        uint8_t data[32];                /* 数字字符串（仅 '0'~'9'） */
        uint8_t len;                     /* 字符串长度 */
        uint8_t scale;                   /* 缩放倍数 (1~6) */
    } number;                            /* 数字打印作业参数 */
} print_job_t;

/* ======== 全局队列句柄声明 ======== */

/** 打印任务消息队列，由 task_print_init 创建 */
extern QueueHandle_t g_print_queue;

/* RAM-only 包针打印端点：0=黑块前进纸，1=黑块，2=编号前进纸，3=编号。 */
void task_print_wrap_cursor_reset(void);
uint8_t task_print_wrap_cursor_is_valid(void);
uint8_t task_print_wrap_cursor_get(void);
uint16_t task_print_wrap_cursor_get_row(void);
void task_print_wrap_cursor_set(uint8_t stage, uint16_t row);
void task_print_wrap_cursor_update_row(uint16_t next_row);
uint8_t task_print_wrap_cursor_is_active(void);
void task_print_wrap_abort_set(uint8_t abort_requested);
uint8_t task_print_wrap_abort_is_requested(void);

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        初始化打印任务模块
*    @param        None
*    @retval       pdPASS 初始化成功（队列创建 + 任务创建）
*    @retval       pdFAIL 队列或任务创建失败
*    @note         创建 6 槽消息队列和独立打印任务。
*                  打印任务栈 2048B，优先级 3。
*                  在 FreeRTOS 调度器启动前调用。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
BaseType_t task_print_init(void);

/*************************************************************************
*    @brief        按指定点数据发送空行进纸（ESC J）
*    @param        dots  进纸点数（1 dot ≈ 0.125 mm）；传 0 表示本段不走纸
*                        （不发送任何字节，直接返回）
*    @retval       None
*    @note         CHG-039 引入：包针联动版面需要「中间空行」和「尾空行」
*                  两种不同高度。内部仍按每 10 dot 一次发送（与历史
*                  ESC J 10 ×N 行为一致），每次发送后 100 ms 延时并处理
*                  打印机暂停请求、喂狗。可在任意任务上下文同步调用。
*                  不经过 g_print_queue，不参与断点续打端点。
*                  契约（CHG-039 审核 P3-1 修复后）：dots == 0 表示本段不走纸，
*                  函数不发送任何字节即返回，不再回退成 WRAP_PRINT_MID_FEED_DOTS。
**************************************************************************
*/
void task_print_feed_dots(uint16_t dots);

/*************************************************************************
*    @brief        同步打印一整幅包针联动版面（不经队列）
*    @param        width       黑块宽度（点，8 的倍数）
*    @param        height      黑块高度（点，内部不足 64 按 64 处理）
*    @param        segments    黑块分段数
*    @param        number      编号字符串（'0'~'9'/'A'~'Z'）
*    @param        number_len  编号长度
*    @retval       None
*    @note         CHG-050 后版面顺序（六段）：
*                    ① 实心黑块
*                    ② 中间空行  WRAP_PRINT_MID_FEED_DOTS
*                    ③ 编号
*                    ④ 短空行    WRAP_PRINT_TAIL_GAP_FEED_DOTS
*                    ⑤ 定位空白：自动补足第一块起点至第二块起点 100 mm
*                    ⑥ 小尺寸实心黑块 WRAP_PRINT_TAIL_BLOCK_W/H_DOTS
*                      靠右放置，右边距由 WRAP_PRINT_TAIL_BLOCK_RIGHT_MARGIN_DOTS 控制
*                    ⑦ 尾空行    WRAP_PRINT_TRAIL_FEED_DOTS
*                      （默认 800 dot ≈ 100 mm，约 8 s；位于电机启动之前）
*                  在调用者任务上下文同步执行，不经过 g_print_queue，
*                  不参与 g_wrap_cursor 断点续打。调用者需自行保证该
*                  上下文能承受数秒级阻塞。
**************************************************************************
*/
void task_print_wrap_layout(uint16_t width, uint16_t height, uint16_t segments,
                            const uint8_t *number, uint8_t number_len);

#ifdef __cplusplus
}
#endif

#endif /* __TASK_PRINT_H__ */
