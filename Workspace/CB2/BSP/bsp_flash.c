#include "bsp_flash.h"

#include "bsp_rtt_log.h"
#include "gd32f30x.h"

#include <stddef.h>
#include <string.h>

/* ======== 私有函数声明 ======== */

/* 以半字为单位写入缓冲区数据（调用者保证 Flash 已解锁且中断已关） */
static bool bsp_flash_program_halfwords(uint32_t addr, const uint8_t *data, uint32_t len);

/* 清除 FMC 状态标志 */
static void bsp_flash_clear_fmc_flags(void);

/* 检查地址是否在 Bootloader 写保护区内 */
static inline bool bsp_flash_is_boot_protected(uint32_t addr, uint32_t len);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        擦除参数存储页
*    @param        None
*    @retval       true  擦除成功
*    @retval       false 擦除失败
*    @note         擦除操作耗时约 20-40ms，期间 CPU 暂停
*                  擦除前会关闭全局中断，防止中断中访问 Flash 导致 HardFault
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool bsp_flash_erase_param_page(void)
{
    fmc_state_enum status;

    /* 关闭全局中断，防止 Flash 操作期间被中断抢占 */
    __disable_irq();

    /* 解锁 FMC */
    fmc_unlock();

    /* 页擦除 */
    status = fmc_page_erase(BSP_FLASH_PARAM_PAGE_ADDR);

    /* 等待操作完成并获取最终状态 */
    status = fmc_bank0_ready_wait(0xFFFFFFFFU);

    /* 锁定 FMC */
    fmc_lock();

    /* 恢复全局中断 */
    __enable_irq();

    return (status == FMC_READY);
}

/*************************************************************************
*    @brief        按字写入 Flash
*    @param        addr       写入起始地址（必须在已擦除的页内）
*    @param        data       待写入的字数组指针
*    @param        word_count 写入字数
*    @retval       true  写入成功
*    @retval       false 写入失败（编程错误或写保护错误）
*    @note         写入前需要先擦除目标页
*                  写入期间会关闭全局中断，完成后恢复
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
bool bsp_flash_write_words(uint32_t addr, const uint32_t *data, uint16_t word_count)
{
    fmc_state_enum status;
    uint16_t       i;

    if ((data == NULL) || (word_count == 0U)) {
        return false;
    }

    /* 关闭全局中断 */
    __disable_irq();

    /* 解锁 FMC */
    fmc_unlock();

    /* 逐字编程 */
    for (i = 0U; i < word_count; i++) {
        status = fmc_word_program(addr + ((uint32_t)i * 4U), data[i]);

        /* 等待操作完成 */
        status = fmc_bank0_ready_wait(0xFFFFFFFFU);

        if (status != FMC_READY) {
            /* 编程失败，锁定并退出 */
            fmc_lock();
            __enable_irq();
            return false;
        }
    }

    /* 锁定 FMC */
    fmc_lock();

    /* 恢复全局中断 */
    __enable_irq();

    return true;
}

/*************************************************************************
*    @brief        按字读取 Flash
*    @param        addr       读取起始地址（必须 4 字节对齐）
*    @param        data       输出缓冲区指针
*    @param        word_count 读取字数
*    @retval       None
*    @note         GD32 Flash 可直接通过指针解引用读取，无需特殊时序
*    @author       Antimomy
*    @date         2026/06/05
**************************************************************************
*/
void bsp_flash_read_words(uint32_t addr, uint32_t *data, uint16_t word_count)
{
    uint16_t       i;
    const uint32_t *src;

    if ((data == NULL) || (word_count == 0U)) {
        return;
    }

    src = (const uint32_t *)addr;

    for (i = 0U; i < word_count; i++) {
        data[i] = src[i];
    }

    LOG_INFO("[FLASH] read addr=0x%08X words=%u", (unsigned int)addr, (unsigned int)word_count);
}

/*************************************************************************
*    @brief        按字节从 Flash 读取
*    @param        addr   Flash 源地址（无需对齐）
*    @param        buf    输出缓冲区指针
*    @param        len    读取字节数
*    @retval       true   读取成功
*    @retval       false  参数无效或地址越界
*    @note         直接通过 volatile 指针逐字节读取
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
bool bsp_flash_read_bytes(uint32_t addr, uint8_t *buf, uint32_t len)
{
    if (buf == NULL || len == 0U) {
        return false;
    }

    if (addr < BSP_FLASH_BASE_ADDR ||
        (addr + len) > (BSP_FLASH_BASE_ADDR + BSP_FLASH_TOTAL_SIZE)) {
        return false;
    }

    for (uint32_t i = 0U; i < len; i++) {
        buf[i] = *((volatile uint8_t *)addr + i);
    }

    return true;
}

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
bool bsp_flash_write_bytes(uint32_t addr, const uint8_t *data, uint32_t len)
{
    bool ok = true;

    /* 参数校验 */
    if (data == NULL || len == 0U) {
        return false;
    }
    /* 地址必须半字对齐 */
    if ((addr & 0x01U) != 0U) {
        return false;
    }
    /* 地址范围校验 */
    if (addr < BSP_FLASH_BASE_ADDR ||
        (addr + len) > (BSP_FLASH_BASE_ADDR + BSP_FLASH_TOTAL_SIZE)) {
        return false;
    }
    /* Bootloader 区写保护 */
    if (bsp_flash_is_boot_protected(addr, len)) {
        return false;
    }

    /* 关全局中断，防止 Flash 操作期间被中断抢占 */
    __disable_irq();

    /* 解锁 FMC */
    fmc_unlock();
    bsp_flash_clear_fmc_flags();

    /* 擦除地址范围覆盖的所有页 */
    {
        uint32_t erase_addr = addr;
        uint32_t end_addr = addr + len;

        while (erase_addr < end_addr) {
            fmc_state_enum fmc_st = fmc_page_erase(erase_addr);
            fmc_st = fmc_bank0_ready_wait(0xFFFFFFFFU);
            if (fmc_st != FMC_READY) {
                ok = false;
                goto cleanup;
            }
            /* 推进到下一页边界 */
            uint32_t page_size = bsp_flash_get_page_size(erase_addr);
            erase_addr = (erase_addr & ~(page_size - 1U)) + page_size;
        }
    }

    /* 半字编程写入 */
    if (!bsp_flash_program_halfwords(addr, data, len)) {
        ok = false;
        goto cleanup;
    }

    /* 回读校验 */
    {
        const uint8_t *verify = (const uint8_t *)addr;
        for (uint32_t i = 0U; i < len; i++) {
            if (verify[i] != data[i]) {
                ok = false;
                break;
            }
        }
    }

cleanup:
    fmc_lock();
    __enable_irq();
    return ok;
}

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
bool bsp_flash_erase_page(uint32_t addr)
{
    fmc_state_enum status;

    /* 地址范围校验 */
    if (addr < BSP_FLASH_BASE_ADDR ||
        addr >= (BSP_FLASH_BASE_ADDR + BSP_FLASH_TOTAL_SIZE)) {
        return false;
    }
    /* Bootloader 区写保护 */
    if (addr < 0x08002000UL) {
        return false;
    }

    /* 关全局中断 */
    __disable_irq();

    /* 解锁 FMC */
    fmc_unlock();
    bsp_flash_clear_fmc_flags();

    /* 页擦除 */
    status = fmc_page_erase(addr);
    status = fmc_bank0_ready_wait(0xFFFFFFFFU);

    /* 锁定 FMC */
    fmc_lock();

    /* 恢复全局中断 */
    __enable_irq();

    return (status == FMC_READY);
}

/*************************************************************************
*    @brief        获取指定地址所在 Flash 页的大小
*    @param        addr   Flash 地址（未使用，全区域统一 2KB）
*    @retval       2048
*    @note         GD32F303VE 全区域 2KB/页
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
uint32_t bsp_flash_get_page_size(uint32_t addr)
{
    (void)addr;
    return BSP_FLASH_PARAM_PAGE_SIZE;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        以半字为单位写入缓冲区数据
*    @param        addr   Flash 地址（调用者保证半字对齐）
*    @param        data   数据指针
*    @param        len    数据长度
*    @retval       true   写入成功
*    @retval       false  编程失败
*    @note         不足半字时用 0xFF 补齐
*                 调用者保证 Flash 已解锁
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static bool bsp_flash_program_halfwords(uint32_t addr, const uint8_t *data, uint32_t len)
{
    for (uint32_t offset = 0U; offset < len; offset += 2U) {
        uint16_t half_word = data[offset];

        if ((offset + 1U) < len) {
            half_word |= (uint16_t)data[offset + 1U] << 8U;
        } else {
            /* 末字节不足半字时高位补 0xFF（Flash 擦除态，写入无效） */
            half_word |= 0xFF00U;
        }

        fmc_state_enum status = fmc_halfword_program(addr + offset, half_word);
        status = fmc_bank0_ready_wait(0xFFFFFFFFU);
        if (status != FMC_READY) {
            return false;
        }
    }

    return true;
}

/*************************************************************************
*    @brief        清除 FMC 状态标志
*    @param        None
*    @note          None
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static void bsp_flash_clear_fmc_flags(void)
{
    fmc_flag_clear(FMC_FLAG_BANK0_END);
    fmc_flag_clear(FMC_FLAG_BANK0_PGERR);
    fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
}

/*************************************************************************
*    @brief        检查地址范围是否与 Bootloader 保护区重叠
*    @param        addr  起始地址
*    @param        len   长度
*    @retval       true  重叠（写保护）
*    @retval       false 安全
*    @note         Bootloader 保护区: 0x08000000 - 0x08001FFF
*    @author       Code Agent
*    @date         2026/06/15
**************************************************************************
*/
static inline bool bsp_flash_is_boot_protected(uint32_t addr, uint32_t len)
{
    uint32_t end = addr + len - 1U;
    /* 若范围与 [BSP_FLASH_BOOT_START, BSP_FLASH_BOOT_END] 重叠 */
    return (addr <= BSP_FLASH_BOOT_END && end >= BSP_FLASH_BOOT_START);
}
