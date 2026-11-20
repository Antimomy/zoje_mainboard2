#ifndef __BSP_FLASH_H__
#define __BSP_FLASH_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 宏定义 ======== */

/* ======== 非易失数据页地址（路线 C-2，2026-10-14 G0 裁定）=======
 *
 *  问题背景（Q-12，2026-10-12）：两页原先取 0x0807F000 / 0x0807F800，
 *  落在 OTA_DOWNLOAD 分区尾部 4KB。OTA 下载时 APP 侧逐页擦写 DOWNLOAD 区
 *  （ota_app_write_page() -> bsp_flash_write_bytes()），固件 bin 一旦超过
 *  229,376 B 即静默擦掉编号页、超过 231,424 B 再擦掉参数页，全链路无报错。
 *
 *  Q-12 曾提出方案 A：把两页迁入 OTA_DATA 分区末两页（0x08046000 /
 *  0x08046800）。路线 C-2（2026-10-14 G0 裁定）否决该破坏性迁移，改为
 *  **数据页留原址**，在 Flash 尾部新增独立分区 OTA_DATAPAGE
 *  （4KB，0x0807F000-0x0807FFFF）承载两页，同时收窄 OTA_DATA 区并以
 *  OTA_DOWNLOAD 区（起点下移至 0x08046000）把两者严格隔开：
 *
 *      OTA_DATA     0x0803B800 ── 42KB ── 0x08045FFF
 *      OTA_DOWNLOAD 0x08046000 ── 228KB ─ 0x0807EFFF
 *      OTA_DATAPAGE 0x0807F000 ── 4KB ─── 0x0807FFFF ─┬─ 编号页 0x0807F000 (2KB)
 *                                                     └─ 参数页 0x0807F800 (2KB)
 *
 *  现场影响：地址与旧版本一致，电机参数（速度/电流/方向/超时等）与打印编号
 *  均不丢失，升级后无需由上位机重发 0x1A~0x1E 重配参数或用 0x15 重设编号。
 *  下载越界防护由 ota_app_write_page() 的运行期上界检查承担，
 *  分区互斥由 Common/ota.c 的编译期断言固化。
 */
#define BSP_FLASH_PARAM_PAGE_ADDR       0x0807F800U  /* OTA_DATAPAGE 内第 2 页（末页） */
#define BSP_FLASH_PARAM_PAGE_SIZE       2048U

/** print_code 追加式日志页地址（OTA_DATAPAGE 区内，参数页之下相邻一页）
 *  @note print_code 从参数页独立，减少擦写频率
 */
#define BSP_FLASH_PRINT_CODE_PAGE_ADDR  0x0807F000U  /* OTA_DATAPAGE 内第 1 页 */

/* ======== 数据页自洽编译期断言（仅用本文件内宏，不引入 ota.h）======= */
/* 页对齐 + 两页相邻不重叠；跨分区约束见 Common/ota.c 的跨分区断言块 */
#if ((BSP_FLASH_PRINT_CODE_PAGE_ADDR % 2048U) != 0U)
#error "BSP_FLASH_PRINT_CODE_PAGE_ADDR not page aligned (2KB)"
#endif

#if ((BSP_FLASH_PARAM_PAGE_ADDR % 2048U) != 0U)
#error "BSP_FLASH_PARAM_PAGE_ADDR not page aligned (2KB)"
#endif

#if !((BSP_FLASH_PRINT_CODE_PAGE_ADDR + 2048U) <= BSP_FLASH_PARAM_PAGE_ADDR)
#error "print_code page and param page must not overlap"
#endif

/* 写保护边界：Bootloader 区域（0x08000000 - 0x08001FFF）禁止擦除/写入 */
#define BSP_FLASH_BOOT_START       0x08000000UL
#define BSP_FLASH_BOOT_END         0x08001FFFUL

/* 全局 Flash 空间边界 */
#define BSP_FLASH_BASE_ADDR        0x08000000UL
#define BSP_FLASH_TOTAL_SIZE       (512UL * 1024UL)  /* GD32F303VE 512KB */

/* ======== 函数声明 ======== */

/*************************************************************************
*    @brief        擦除参数存储页
*    @param        None
*    @retval       true  擦除成功
*    @retval       false 擦除失败
*    @note         擦除操作耗时约 20-40ms，期间 CPU 暂停
*                  擦除前会关闭全局中断，完成后恢复
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool bsp_flash_erase_param_page(void);

/*************************************************************************
*    @brief        按字写入 Flash
*    @param        addr       写入起始地址（必须在已擦除的页内）
*    @param        data       待写入的字数组指针
*    @param        word_count 写入字数
*    @retval       true  写入成功
*    @retval       false 写入失败（编程错误或写保护错误）
*    @note         写入前需要先擦除目标页
*                  写入期间会关闭全局中断，完成后恢复
*                  addr 和 data 必须 4 字节对齐
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool bsp_flash_write_words(uint32_t addr, const uint32_t *data, uint16_t word_count);

/*************************************************************************
*    @brief        按字读取 Flash
*    @param        addr       读取起始地址（必须 4 字节对齐）
*    @param        data       输出缓冲区指针
*    @param        word_count 读取字数
*    @retval       None
*    @note         GD32 Flash 可直接通过指针解引用读取，无需特殊时序
*                  addr 和 data 必须 4 字节对齐
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
void bsp_flash_read_words(uint32_t addr, uint32_t *data, uint16_t word_count);

/*************************************************************************
*    @brief        按字节从 Flash 读取
*    @param        addr   Flash 源地址（无需对齐）
*    @param        buf    输出缓冲区指针
*    @param        len    读取字节数
*    @retval       true   读取成功
*    @retval       false  参数无效或地址越界
*    @note         直接通过 volatile 指针逐字节读取，无对齐要求
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
bool bsp_flash_read_bytes(uint32_t addr, uint8_t *buf, uint32_t len);

/*************************************************************************
*    @brief        按字节写入 Flash（含擦除+编程+回读校验）
*    @param        addr   Flash 目标地址（必须半字对齐）
*    @param        data   源数据指针
*    @param        len    写入字节数
*    @retval       true   写入成功
*    @retval       false  参数无效、地址越界、写保护或编程/校验失败
*    @note         内部自动擦除地址范围覆盖的所有页
*                 半字编程，末尾不足半字用 0xFF 补齐
*                 写入期间关全局中断，完成后恢复
*                 禁止擦除/写入 Bootloader 区 0x08000000-0x08001FFF
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
bool bsp_flash_write_bytes(uint32_t addr, const uint8_t *data, uint32_t len);

/*************************************************************************
*    @brief        擦除指定地址所在的 Flash 页
*    @param        addr   页内任意地址
*    @retval       true   擦除成功
*    @retval       false  地址越界、写保护或擦除失败
*    @note         擦除期间关全局中断，完成后恢复
*                 禁止擦除 Bootloader 区 0x08000000-0x08001FFF
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
bool bsp_flash_erase_page(uint32_t addr);

/*************************************************************************
*    @brief        获取指定地址所在 Flash 页的大小
*    @param        addr   Flash 地址
*    @retval       页大小（GD32F303VE 全区域 2048 字节/页）
*    @note         addr 参数保留，全区域统一 2KB 页
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
uint32_t bsp_flash_get_page_size(uint32_t addr);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_FLASH_H__ */
