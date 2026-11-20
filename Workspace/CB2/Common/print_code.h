#ifndef __PRINT_CODE_H__
#define __PRINT_CODE_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/** 包裹编号总长度 */
#define PRINT_CODE_LEN        8U
/** 字母段长度 */
#define PRINT_CODE_ALPHA_LEN  4U
/** 数字段长度 */
#define PRINT_CODE_DIGIT_LEN  4U

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        设置包裹编号（4字母 + 4数字），校验后保存到 Flash
*    @param        code 8 字节 ASCII 数组
*    @retval       true  成功
*    @retval       false 格式错误或 Flash 写入失败
*    @note         前 4 字节必须是 ASCII 字母 (A-Z/a-z)
*                  后 4 字节必须是 ASCII 数字 (0-9)
*                  Flash 写入前会擦除参数页
*                  成功后同步更新 RAM 缓存
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool print_code_set(const uint8_t code[PRINT_CODE_LEN]);

/*************************************************************************
*    @brief        从 Flash 加载当前包裹编号
*    @param        code 输出缓冲区（至少 8 字节）
*    @retval       true  成功
*    @retval       false Flash 数据无效（从未设置或数据损坏）
*    @note         通过 magic 标记判断数据有效性。
*                  热路径建议改用 print_code_get_current() 读取 RAM 缓存。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool print_code_load(uint8_t code[PRINT_CODE_LEN]);

/*************************************************************************
*    @brief        开机初始化：从 Flash 加载编号到 RAM 缓存
*    @param        None
*    @retval       true  Flash 有有效编号，缓存已填充
*    @retval       false Flash 无有效编号，缓存标记无效
*    @note         必须在第一次调用 print_code_get_current() 之前调用。
*                  通常在 main.c 初始化阶段调用一次。
*                  读取失败时缓存保持无效状态，不阻塞启动。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
bool print_code_init(void);

/*************************************************************************
*    @brief        从 RAM 缓存获取当前包裹编号（不读 Flash）
*    @param        out 输出缓冲区（至少 8 字节）
*    @retval       true  缓存有效，已复制到 out
*    @retval       false 缓存无效（未调用 init 或 init 失败）
*    @note         替换热路径上的 print_code_load() 调用，
*                  避免每次读取 Flash。
*    @author       Antimomy
*    @date         2026/06/16
**************************************************************************
*/
bool print_code_get_current(uint8_t out[PRINT_CODE_LEN]);

/*************************************************************************
*    @brief        自动递增 4 位数字部分并写回 Flash
*    @param        None
*    @retval       true  成功
*    @retval       false 缓存无效或 Flash 写入失败
*    @note         递增规则：从第 8 个字符（索引 7，最末位）开始 +1，
*                  进位传播到第 5 个字符（索引 4，数字段起始）。
*                  9999 回绕为 0000。
*                  从 RAM 缓存读取编号，递增后通过 print_code_set() 写回 Flash，
*                  set() 内部自动同步缓存。
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool print_code_increment(void);

#ifdef __cplusplus
}
#endif

#endif /* __PRINT_CODE_H__ */
