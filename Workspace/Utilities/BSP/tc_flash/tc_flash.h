#ifndef __TC_FLASH_H__
#define __TC_FLASH_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ======== 枚举定义 ======== */
typedef enum {
    TC_FLASH_STATUS_OK = 0,         /* 操作成功 */
    TC_FLASH_STATUS_INVALID_PARAM,  /* 参数无效 */
    TC_FLASH_STATUS_ERASE_FAILED,   /* 擦除失败 */
    TC_FLASH_STATUS_PROGRAM_FAILED, /* 编程失败 */
    TC_FLASH_STATUS_VERIFY_FAILED,  /* 校验失败 */
} tc_flash_status_t;

/* ======== 函数声明 ======== */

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
tc_flash_status_t tc_flash_read(uint32_t address, uint8_t *buffer, uint32_t length);

/*************************************************************************
*    @brief        向Flash指定地址写入数据（先擦除后写入）
*    @param        address Flash目标地址（必须半字对齐，即2字节对齐）
*    @param        data    源数据指针
*    @param        length  写入字节数
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         写入前擦除地址范围覆盖的所有页，写入后回读校验
*                 前512KB Flash使用2KB页，之后使用4KB页
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_write(uint32_t address, const uint8_t *data, uint32_t length);

/*************************************************************************
*    @brief        向Flash指定地址写入数据（不执行擦除操作）
*    @param        address Flash目标地址（必须半字对齐，即2字节对齐）
*    @param        data    源数据指针
*    @param        length  写入字节数
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         目标地址所在页必须已擦除，否则写入无效
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_write_no_erase(uint32_t address, const uint8_t *data, uint32_t length);

/*************************************************************************
*    @brief        擦除指定地址所在的Flash页
*    @param        address 页内任意地址
*    @retval       TC_FLASH_STATUS_OK 成功
*    @note         前512KB Flash页大小为2KB，之后页大小为4KB
*                 擦除后页内所有数据变为0xFF
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
tc_flash_status_t tc_flash_erase_page(uint32_t address);

/*************************************************************************
*    @brief        获取指定地址所在Flash页的大小
*    @param        address Flash地址
*    @retval       页大小（2048 或 4096）
*    @note         前512KB Flash使用2KB页，之后使用4KB页
*    @author       HarryWang
*    @date         2026/05/14
**************************************************************************
*/
uint32_t tc_flash_get_page_size(uint32_t address);

#ifdef __cplusplus
}
#endif

#endif /* __TC_FLASH_H__ */
