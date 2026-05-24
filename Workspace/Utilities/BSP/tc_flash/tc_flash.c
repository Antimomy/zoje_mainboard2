#include "tc_flash.h"

#include "bsp.h"
#include "gd32f30x_fmc.h"

/* ======== 常量定义 ======== */
#define TC_FLASH_BASE_ADDRESS    (0x08000000UL)
#define TC_FLASH_TOTAL_SIZE      (1024UL * 1024UL) /* GD32F30x_XD GD32F303CGT6 1MB */
#define TC_FLASH_BOUNDARY_512K   (512UL * 1024UL) /* 前512K与之后页大小分界 */
#define TC_FLASH_PAGE_SIZE_SMALL (2048UL)         /* 前512KB：2KB/页 */
#define TC_FLASH_PAGE_SIZE_LARGE (4096UL)         /* 后512KB：4KB/页 */

/* ======== 私有函数声明 ======== */
static tc_flash_status_t tc_flash_program_buffer(uint32_t address, const uint8_t *buffer, uint32_t length);
static void tc_flash_clear_flags(void);
static void tc_flash_enter_critical(uint32_t *primask);
static void tc_flash_exit_critical(uint32_t primask);

/* ======== 公有函数实现 ======== */

/*************************************************************************
*    @brief        从Flash指定地址读取数据
*    @param        address Flash源地址
*    @param        buffer  目标缓冲区指针（输出）
*    @param        length  读取字节数
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         无对齐要求，支持任意地址和长度
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_read(uint32_t address, uint8_t *buffer, uint32_t length)
{
    if (buffer == NULL || length == 0U) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }

    if (address < TC_FLASH_BASE_ADDRESS
        || (address + length) > (TC_FLASH_BASE_ADDRESS + TC_FLASH_TOTAL_SIZE)) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }

    while (length > 0U) {
        *buffer++ = *((volatile uint8_t *)address++);
        length--;
    }

    return TC_FLASH_STATUS_OK;
}

/*************************************************************************
*    @brief        向Flash指定地址写入数据（先擦除后写入）
*    @param        address Flash目标地址（必须半字对齐）
*    @param        data    源数据指针
*    @param        length  写入字节数
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         写入前擦除地址范围覆盖的所有页，写入后回读校验
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_write(uint32_t address, const uint8_t *data, uint32_t length)
{
    tc_flash_status_t status = TC_FLASH_STATUS_OK;
    uint32_t primask = 0U;

    /* 参数校验 */
    if (data == NULL || length == 0U) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }
    /* 地址必须半字对齐 */
    if ((address & 0x01U) != 0U) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }
    /* 地址范围校验 */
    if (address < TC_FLASH_BASE_ADDRESS
        || (address + length) > (TC_FLASH_BASE_ADDRESS + TC_FLASH_TOTAL_SIZE)) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }

    tc_flash_enter_critical(&primask);
    fmc_unlock();
    tc_flash_clear_flags();

    /* 擦除地址范围覆盖的所有页 */
    {
        uint32_t erase_addr = address;
        uint32_t end_addr = address + length;

        while (erase_addr < end_addr) {
            if (fmc_page_erase(erase_addr) != FMC_READY) {
                status = TC_FLASH_STATUS_ERASE_FAILED;
                goto cleanup;
            }
            /* 推进到下一页边界 */
            uint32_t page_size = tc_flash_get_page_size(erase_addr);
            erase_addr = (erase_addr & ~(page_size - 1U)) + page_size;
        }
    }

    /* 编程写入 */
    status = tc_flash_program_buffer(address, data, length);
    if (status != TC_FLASH_STATUS_OK) {
        goto cleanup;
    }

    /* 回读校验（内联逐字节比较，避免引入memcmp库依赖） */
    {
        const uint8_t *verify = (const uint8_t *)address;
        for (uint32_t i = 0U; i < length; i++) {
            if (verify[i] != data[i]) {
                status = TC_FLASH_STATUS_VERIFY_FAILED;
                break;
            }
        }
    }

cleanup:
    fmc_lock();
    tc_flash_exit_critical(primask);
    return status;
}

/*************************************************************************
*    @brief        向Flash指定地址写入数据（不执行擦除）
*    @param        address Flash目标地址（必须半字对齐）
*    @param        data    源数据指针
*    @param        length  写入字节数
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         目标区域必须预先擦除（全为0xFF），否则写入数据不可靠
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_write_no_erase(uint32_t address, const uint8_t *data, uint32_t length)
{
    tc_flash_status_t status = TC_FLASH_STATUS_OK;
    uint32_t primask = 0U;

    /* 参数校验 */
    if (data == NULL || length == 0U) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }
    /* 地址必须半字对齐 */
    if ((address & 0x01U) != 0U) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }
    /* 地址范围校验 */
    if (address < TC_FLASH_BASE_ADDRESS
        || (address + length) > (TC_FLASH_BASE_ADDRESS + TC_FLASH_TOTAL_SIZE)) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }

    tc_flash_enter_critical(&primask);
    fmc_unlock();
    tc_flash_clear_flags();

    status = tc_flash_program_buffer(address, data, length);

    fmc_lock();
    tc_flash_exit_critical(primask);
    return status;
}

/*************************************************************************
*    @brief        擦除指定地址所在的Flash页
*    @param        address 页内任意地址
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         前512KB Flash页大小2KB，之后4KB
*                 擦除后页内数据全部变为0xFF
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_erase_page(uint32_t address)
{
    tc_flash_status_t status = TC_FLASH_STATUS_OK;
    uint32_t primask = 0U;

    /* 地址范围校验 */
    if (address < TC_FLASH_BASE_ADDRESS
        || address >= (TC_FLASH_BASE_ADDRESS + TC_FLASH_TOTAL_SIZE)) {
        return TC_FLASH_STATUS_INVALID_PARAM;
    }

    tc_flash_enter_critical(&primask);
    fmc_unlock();
    tc_flash_clear_flags();

    if (fmc_page_erase(address) != FMC_READY) {
        status = TC_FLASH_STATUS_ERASE_FAILED;
    }

    fmc_lock();
    tc_flash_exit_critical(primask);
    return status;
}

/*************************************************************************
*    @brief        获取指定地址所在Flash页的大小
*    @param        address Flash地址
*    @retval       页大小（2048 或 4096）
*    @note         前512KB使用2KB页，之后使用4KB页
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint32_t tc_flash_get_page_size(uint32_t address)
{
    if ((address - TC_FLASH_BASE_ADDRESS) < TC_FLASH_BOUNDARY_512K) {
        return TC_FLASH_PAGE_SIZE_SMALL;
    }
    return TC_FLASH_PAGE_SIZE_LARGE;
}

/* ======== 私有函数实现 ======== */

/*************************************************************************
*    @brief        以半字为单位写入缓冲区数据
*    @param        address Flash地址（调用者保证半字对齐）
*    @param        buffer  数据指针
*    @param        length  数据长度
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         不足半字时用0xFF补齐，0xFF为Flash擦除态，写入不影响原值
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static tc_flash_status_t tc_flash_program_buffer(uint32_t address, const uint8_t *buffer, uint32_t length)
{
    for (uint32_t offset = 0U; offset < length; offset += 2U) {
        uint16_t half_word = buffer[offset];

        if ((offset + 1U) < length) {
            half_word |= (uint16_t)buffer[offset + 1U] << 8U;
        } else {
            /* 末字节不足半字时高位补0xFF（Flash擦除态，写入无效） */
            half_word |= 0xFF00U;
        }

        if (fmc_halfword_program(address + offset, half_word) != FMC_READY) {
            return TC_FLASH_STATUS_PROGRAM_FAILED;
        }
    }

    return TC_FLASH_STATUS_OK;
}

/*************************************************************************
*    @brief        清除FMC状态标志位
*    @param         None
*    @note          None
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_flash_clear_flags(void)
{
    fmc_flag_clear(FMC_FLAG_BANK0_END);
    fmc_flag_clear(FMC_FLAG_BANK0_PGERR);
    fmc_flag_clear(FMC_FLAG_BANK0_WPERR);
}

/*************************************************************************
*    @brief        进入临界区，保存并屏蔽全局中断
*    @param        primask PRIMASK原始值（输出）
*    @note          None
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_flash_enter_critical(uint32_t *primask)
{
    if (primask == NULL) {
        return;
    }

    *primask = __get_PRIMASK();
    __disable_irq();
}

/*************************************************************************
*    @brief        退出临界区，恢复全局中断状态
*    @param        primask PRIMASK原始值（由tc_flash_enter_critical保存）
*    @note          None
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
static void tc_flash_exit_critical(uint32_t primask)
{
    if (primask == 0U) {
        __enable_irq();
    }
}
