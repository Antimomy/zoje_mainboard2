#include "ota.h"
#include "bsp_flash.h"
#include "bsp_rtt_log.h"
#include "gd32f30x.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include <stddef.h>
#include <string.h>

/* ======== 编译时校验: 分区宏一致性 ======== */
#if !(OTA_APP_SIZE == 0x39000UL)
#error "OTA_APP_SIZE mismatch"
#endif

#if !(OTA_META_ADDR == 0x0803B000UL)
#error "OTA_META_ADDR mismatch"
#endif

#if !(OTA_DATA_ADDR == 0x0803B800UL)
#error "OTA_DATA_ADDR mismatch"
#endif

#if !(OTA_DOWNLOAD_ADDR == 0x08046000UL)
#error "OTA_DOWNLOAD_ADDR mismatch"
#endif

#if !(OTA_DOWNLOAD_SIZE == 0x39000UL)
#error "OTA_DOWNLOAD_SIZE mismatch"
#endif

/* ======== 编译时校验: 跨分区互斥（Q-12 根因修复 + C-2 分区, ADR-032/ADR-034）=======
 *
 *  把「分区表」从人工约定升级为编译期契约。以下断言保证:
 *    (a) BOOT / APP / META / DATA / DOWNLOAD / DATAPAGE 六个分区首尾相接、互不重叠;
 *    (b) 两个非易失数据页落在 OTA_DATAPAGE 区内且完整不越界;
 *    (c) 两个数据页不落入 OTA_DOWNLOAD 区（Q-12 的根因缺失项）。
 *  任一条不成立即编译失败，杜绝"地址漂移但无人察觉"。
 *
 *  放在 ota.c 而非 bsp_flash.h 的原因: ota.h 依赖 FreeRTOS.h，
 *  而 Bootloader 工程编译了共享的 bsp_flash.c 且不含 FreeRTOS 包含路径，
 *  若在 bsp_flash.h 中 #include "ota.h" 会连带破坏 Bootloader 的 bsp_flash.c 编译。
 */
#define OTA_FLASH_END_ADDR  (0x08080000UL)  /* 512KB Flash 结束地址（不含） */

/* (a) 分区首尾相接且不重叠 */
#if !((OTA_BOOT_ADDR + OTA_BOOT_SIZE) == OTA_APP_ADDR)
#error "Q-12: BOOT end != APP start (partition overlap/gap)"
#endif

#if !((OTA_APP_ADDR + OTA_APP_SIZE) == OTA_META_ADDR)
#error "Q-12: APP end != OTA_META start (partition overlap/gap)"
#endif

#if !((OTA_META_ADDR + OTA_META_SIZE) == OTA_DATA_ADDR)
#error "Q-12: OTA_META end != OTA_DATA start (partition overlap/gap)"
#endif

#if !((OTA_DATA_ADDR + OTA_DATA_SIZE) == OTA_DOWNLOAD_ADDR)
#error "Q-12: OTA_DATA end != OTA_DOWNLOAD start (partition overlap/gap)"
#endif

#if !((OTA_DOWNLOAD_ADDR + OTA_DOWNLOAD_SIZE) == OTA_DATAPAGE_ADDR)
#error "Q-12/C-2: OTA_DOWNLOAD end != OTA_DATAPAGE start (partition overlap/gap)"
#endif

#if !((OTA_DATAPAGE_ADDR + OTA_DATAPAGE_SIZE) == OTA_FLASH_END_ADDR)
#error "Q-12/C-2: OTA_DATAPAGE end != Flash end"
#endif

/* (b) 数据页在 OTA_DATAPAGE 区内且完整不越界（C-2: 不再允许落在 OTA_DATA 内） */
#if !((BSP_FLASH_PRINT_CODE_PAGE_ADDR >= OTA_DATAPAGE_ADDR) && \
      (BSP_FLASH_PARAM_PAGE_ADDR >= OTA_DATAPAGE_ADDR))
#error "C-2: data pages must start inside OTA_DATAPAGE"
#endif

#if !((BSP_FLASH_PARAM_PAGE_ADDR + BSP_FLASH_PARAM_PAGE_SIZE) <= \
      (OTA_DATAPAGE_ADDR + OTA_DATAPAGE_SIZE))
#error "C-2: param page must end inside OTA_DATAPAGE"
#endif

#if !((BSP_FLASH_PRINT_CODE_PAGE_ADDR + OTA_PAGE_SIZE) <= \
      (OTA_DATAPAGE_ADDR + OTA_DATAPAGE_SIZE))
#error "C-2: print_code page must end inside OTA_DATAPAGE"
#endif

/* (c) 数据页与 OTA_DOWNLOAD 区互斥（两个方向都不允许重叠） */
#if !((BSP_FLASH_PRINT_CODE_PAGE_ADDR >= (OTA_DOWNLOAD_ADDR + OTA_DOWNLOAD_SIZE)) || \
      ((BSP_FLASH_PRINT_CODE_PAGE_ADDR + OTA_PAGE_SIZE) <= OTA_DOWNLOAD_ADDR))
#error "Q-12: print_code page overlaps OTA_DOWNLOAD region"
#endif

#if !((BSP_FLASH_PARAM_PAGE_ADDR >= (OTA_DOWNLOAD_ADDR + OTA_DOWNLOAD_SIZE)) || \
      ((BSP_FLASH_PARAM_PAGE_ADDR + BSP_FLASH_PARAM_PAGE_SIZE) <= OTA_DOWNLOAD_ADDR))
#error "Q-12: param page overlaps OTA_DOWNLOAD region"
#endif

/* 数据页之间的互斥（两页不重叠） */
#if !((BSP_FLASH_PRINT_CODE_PAGE_ADDR + OTA_PAGE_SIZE) <= BSP_FLASH_PARAM_PAGE_ADDR)
#error "Q-12: print_code page overlaps param page"
#endif

/* ======== 常量定义 ======== */
#define CRC32_POLYNOMIAL (0xEDB88320UL)

/* ======== OTA App 状态机 ======== */

typedef enum {
    OTA_APP_STATE_IDLE = 0,         /* 空闲, 阻塞等待队列命令 */
    OTA_APP_STATE_RECEIVING,        /* 数据接收中 */
    OTA_APP_STATE_ERROR,            /* OTA 异常终止 */
} ota_app_state_t;

/* 页缓冲满页标志
 * @warning 下面两个宏当前**无引用点** (Q-14, 2026-10-11 确认):
 *          实际页缓冲 s_ota_ctx.page_buf[] 只声明了 OTA_PAGE_SIZE (2048B),
 *          即"逐页累积写", 并未使用 OTA_PAGE_BUF_PAGES(4) 的多页缓冲。
 *          切勿按 OTA_PAGE_BUF_SIZE(8192) 对该缓冲做 memcpy/索引, 会越界。
 *          若将来改用多页缓冲, 必须同步把 page_buf[] 的尺寸改过来。 */
#define OTA_PAGE_BUF_PAGES          (4U)
#define OTA_PAGE_BUF_SIZE           (OTA_PAGE_SIZE * OTA_PAGE_BUF_PAGES)

/* OTA App 上下文 (OtaTask 私有) */
static struct {
    ota_app_state_t state;
    uint32_t        fw_size;            /* 固件总大小 */
    uint32_t        fw_crc;             /* 期望的固件 CRC32 */
    uint32_t        total_received;     /* 已接收字节数 */
    uint32_t        computed_crc;       /* 增量累积计算的 CRC32 */

    /* 页缓冲累积写 */
    uint8_t         page_buf[OTA_PAGE_SIZE];
    uint32_t        page_buf_offset;    /* 当前页缓冲填充字节数 */
    uint32_t        page_addr;          /* 当前页 Flash 目标地址 */
} s_ota_ctx;

/* OTA 命令队列 */
static QueueHandle_t ota_cmd_queue = NULL;

/* OtaTask 存活 tick (供 WDT 监控) */
volatile TickType_t ota_task_alive = 0;

/* ======== 私有函数声明 ======== */
static void        ota_crc32_accumulate(uint32_t *crc, const uint8_t *data, uint32_t length);
static void        ota_app_task(void *params);
static ota_status_t ota_app_write_page(const uint8_t *data, uint32_t len);
static void        ota_ctx_reset(void);

/* ======== CRC32实现 ======== */

/*************************************************************************
*    @brief        增量 CRC32 累积计算
*    @param        crc    CRC32 累积值指针（输入输出）
*    @param        data   数据指针
*    @param        length 数据长度
*    @note         用于 ota_app_write_page 中每包写入前同步更新 computed_crc
*                 完成所有累积后，最终 crc ^ 0xFFFFFFFFUL 为标准 CRC32 值
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
static void ota_crc32_accumulate(uint32_t *crc, const uint8_t *data, uint32_t length)
{
    for (uint32_t i = 0U; i < length; i++) {
        *crc ^= data[i];
        for (uint32_t j = 0U; j < 8U; j++) {
            if ((*crc & 1U) != 0U) {
                *crc = (*crc >> 1U) ^ CRC32_POLYNOMIAL;
            } else {
                *crc >>= 1U;
            }
        }
    }
}

/*************************************************************************
*    @brief        计算 CRC32 校验值（标准 CRC32）
*    @param        data   数据指针
*    @param        length 数据长度
*    @retval       32位 CRC 校验值
*    @note         位计算版，零额外 ROM 开销
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
uint32_t ota_crc32(const uint8_t *data, uint32_t length)
{
    uint32_t crc = 0xFFFFFFFFUL;

    for (uint32_t i = 0U; i < length; i++) {
        crc ^= data[i];
        for (uint32_t j = 0U; j < 8U; j++) {
            if ((crc & 1U) != 0U) {
                crc = (crc >> 1U) ^ CRC32_POLYNOMIAL;
            } else {
                crc >>= 1U;
            }
        }
    }

    return crc ^ 0xFFFFFFFFUL;
}

/* ======== 通用接口实现 ======== */

/*************************************************************************
*    @brief        读取OTA元数据
*    @param        meta 元数据结构体指针（输出）
*    @retval       OTA_STATUS_OK 成功
*    @note         从Flash OTA_META分区原始读取，不做校验
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_meta_read(ota_meta_t *meta)
{
    if (meta == NULL) {
        return OTA_STATUS_ERR_PARAM;
    }

    if (!bsp_flash_read_bytes(OTA_META_ADDR, (uint8_t *)meta, sizeof(ota_meta_t))) {
        return OTA_STATUS_ERR_FLASH;
    }

    return OTA_STATUS_OK;
}

/*************************************************************************
*    @brief        写入OTA元数据（含擦除）
*    @param        meta 元数据结构体指针
*    @retval       OTA_STATUS_OK 成功
*    @note         自动计算header_crc后写入Flash，写入前擦除整个OTA_META页
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_meta_write(ota_meta_t *meta)
{
    if (meta == NULL) {
        return OTA_STATUS_ERR_PARAM;
    }

    /* 内部拷贝，计算CRC时header_crc字段置0 */
    ota_meta_t write_meta = *meta;
    write_meta.header_crc = 0U;
    write_meta.header_crc = ota_crc32((const uint8_t *)&write_meta, sizeof(write_meta));

    if (!bsp_flash_write_bytes(OTA_META_ADDR, (const uint8_t *)&write_meta, sizeof(write_meta))) {
        return OTA_STATUS_ERR_FLASH;
    }

    return OTA_STATUS_OK;
}

/*************************************************************************
*    @brief        校验OTA元数据有效性
*    @param        meta 元数据结构体指针
*    @retval       true 有效
*    @retval       false 无效
*    @note         校验魔术字和header_crc
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
bool ota_meta_is_valid(const ota_meta_t *meta)
{
    if (meta == NULL) {
        return false;
    }

    if (meta->magic != OTA_UPDATE_MAGIC) {
        return false;
    }

    ota_meta_t temp = *meta;
    temp.header_crc = 0U;
    uint32_t calc_crc = ota_crc32((const uint8_t *)&temp, sizeof(temp));

    return (calc_crc == meta->header_crc);
}

/* ======== App侧接口实现 ======== */

/*************************************************************************
*    @brief        设置升级标志并写入元数据
*    @param        version 固件版本号
*    @param        size    固件大小（字节数）
*    @param        crc     固件数据 CRC32
*    @retval       OTA_STATUS_OK 成功
*    @note         firmware_crc 用于 Bootloader 搬运前校验 DOWNLOAD 区数据完整性
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_set_update_flag(uint32_t version, uint32_t size, uint32_t crc)
{
    if (size == 0U || size > OTA_DOWNLOAD_SIZE) {
        return OTA_STATUS_ERR_PARAM;
    }

    ota_meta_t meta = {0};
    meta.magic = OTA_UPDATE_MAGIC;
    meta.update_flag = OTA_UPDATE_FLAG_VALUE;
    meta.firmware_version = version;
    meta.firmware_size = size;
    meta.firmware_crc = crc;

    return ota_meta_write(&meta);
}

/*************************************************************************
*    @brief        清除升级标志
*    @param         None
*    @retval       OTA_STATUS_OK 成功
*    @note         擦除OTA_META页，所有元数据恢复为0xFF（无效状态）
*                 此函数由Bootloader在成功拷贝固件后调用
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_clear_update_flag(void)
{
    if (!bsp_flash_erase_page(OTA_META_ADDR)) {
        return OTA_STATUS_ERR_FLASH;
    }

    return OTA_STATUS_OK;
}

/* ======== Boot侧接口实现 ======== */

/*************************************************************************
*    @brief        检查是否存在待升级固件
*    @param        meta 元数据结构体指针（输出，可传NULL仅检测标志）
*    @retval       OTA_STATUS_OK 有待升级固件
*    @retval       OTA_STATUS_NO_UPDATE 无待升级固件
*    @note         校验顺序: update_flag -> magic -> header_crc -> firmware_size
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_check_update(ota_meta_t *meta)
{
    ota_meta_t local_meta;
    ota_status_t status = ota_meta_read(&local_meta);
    if (status != OTA_STATUS_OK) {
        return status;
    }

    /* 检查升级标志 */
    if (local_meta.update_flag != OTA_UPDATE_FLAG_VALUE) {
        return OTA_STATUS_NO_UPDATE;
    }

    /* 校验元数据完整性 */
    if (local_meta.magic != OTA_UPDATE_MAGIC) {
        return OTA_STATUS_ERR_MAGIC;
    }

    if (!ota_meta_is_valid(&local_meta)) {
        return OTA_STATUS_ERR_CRC;
    }

    /* 校验固件大小 */
    if (local_meta.firmware_size == 0U || local_meta.firmware_size > OTA_DOWNLOAD_SIZE) {
        return OTA_STATUS_ERR_SIZE;
    }

    if (meta != NULL) {
        *meta = local_meta;
    }

    return OTA_STATUS_OK;
}

/*************************************************************************
*    @brief        搬运固件（DOWNLOAD分区 -> APP分区）
*    @param        meta 已校验的元数据结构体指针
*    @retval       OTA_STATUS_OK 搬运成功
*    @note         以页为单位逐页搬运
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
ota_status_t ota_copy_firmware(const ota_meta_t *meta)
{
    if (meta == NULL || meta->firmware_size > OTA_DOWNLOAD_SIZE) {
        return OTA_STATUS_ERR_PARAM;
    }

    uint8_t page_buf[OTA_PAGE_SIZE];
    uint32_t remaining = meta->firmware_size;
    uint32_t src_addr = OTA_DOWNLOAD_ADDR;
    uint32_t dst_addr = OTA_APP_ADDR;

    while (remaining > 0U) {
        uint32_t chunk = (remaining > OTA_PAGE_SIZE) ? OTA_PAGE_SIZE : remaining;

        /* 从DOWNLOAD分区读取一页数据 */
        if (!bsp_flash_read_bytes(src_addr, page_buf, chunk)) {
            return OTA_STATUS_ERR_FLASH;
        }

        /* 写入APP分区（内部含页擦除、编程、回读校验） */
        if (!bsp_flash_write_bytes(dst_addr, page_buf, chunk)) {
            return OTA_STATUS_ERR_FLASH;
        }

        src_addr += chunk;
        dst_addr += chunk;
        remaining -= chunk;
    }

    return OTA_STATUS_OK;
}

/*************************************************************************
*    @brief        跳转到应用程序
*    @param        app_addr 应用程序起始地址
*    @note         关中断 -> 设MSP -> 跳转复位向量
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
void ota_jump_to_app(uint32_t app_addr)
{
    typedef void (*app_func_t)(void);

    uint32_t stack_top = *(volatile uint32_t *)app_addr;
    /* 检查栈顶地址是否在SRAM范围内 */
    if (!((stack_top >= 0x20000000UL && stack_top < 0x20010000UL) ||
          (stack_top >= 0x10000000UL && stack_top < 0x10008000UL))) {
        while (1) {
        }
    }

    uint32_t reset_vector = *(volatile uint32_t *)(app_addr + 4U);
    app_func_t app_entry = (app_func_t)reset_vector;

    __disable_irq();

    __set_MSP(stack_top);
    app_entry();

    /* 不应执行到此处 */
    while (1) {
    }
}

/* ======== OTA App 上下文重置 ======== */

/*************************************************************************
*    @brief        重置 OTA App 共享上下文
*    @param        None
*    @note         每次 OTA 进入前调用
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
static void ota_ctx_reset(void)
{
    memset(&s_ota_ctx, 0, sizeof(s_ota_ctx));
    s_ota_ctx.state      = OTA_APP_STATE_IDLE;
    s_ota_ctx.page_addr  = OTA_DOWNLOAD_ADDR;
    s_ota_ctx.computed_crc = 0xFFFFFFFFUL;  /* CRC32 初始值 */
}

/* ======== OTA 数据写入 ======== */

/*************************************************************************
*    @brief        将数据块累积写入 Flash 页缓冲（含增量 CRC 计算）
*    @param        data  数据指针
*    @param        len   数据长度
*    @retval       OTA_STATUS_OK 成功
*    @retval       OTA_STATUS_ERR_FLASH 写入失败
*    @retval       OTA_STATUS_ERR_SIZE 写页越出 DOWNLOAD 区上界（C-2 R-1）
*    @note         自动处理跨页分割，满页后调用 bsp_flash_write_bytes 写入 Flash
*                  写页前校验整页落在 OTA_DOWNLOAD 区内，越界不写页、不推进地址
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
static ota_status_t ota_app_write_page(const uint8_t *data, uint32_t len)
{
    uint32_t pos = s_ota_ctx.page_buf_offset;
    uint32_t remaining = len;
    uint32_t copied = 0U;

    while (copied < len) {
        uint32_t space = OTA_PAGE_SIZE - pos;
        uint32_t chunk = (remaining > space) ? space : remaining;

        memcpy(&s_ota_ctx.page_buf[pos], &data[copied], chunk);

        /* 每包数据同步累积 CRC32 */
        ota_crc32_accumulate(&s_ota_ctx.computed_crc, &data[copied], chunk);

        pos   += chunk;
        copied += chunk;
        remaining -= chunk;

        if (pos >= OTA_PAGE_SIZE) {
            /* R-1 运行期上界保护（C-2）: 即将写入的整页必须完整落在 DOWNLOAD 区内，
             * 越界则拒绝写页且不推进 page_addr，避免擦掉相邻的 DATAPAGE 数据页 */
            if ((s_ota_ctx.page_addr + OTA_PAGE_SIZE) >
                (OTA_DOWNLOAD_ADDR + OTA_DOWNLOAD_SIZE)) {
                return OTA_STATUS_ERR_SIZE;
            }
            if (!bsp_flash_write_bytes(s_ota_ctx.page_addr,
                                       s_ota_ctx.page_buf,
                                       OTA_PAGE_SIZE)) {
                return OTA_STATUS_ERR_FLASH;
            }
            s_ota_ctx.page_addr += OTA_PAGE_SIZE;
            pos = 0U;
        }
    }

    s_ota_ctx.page_buf_offset = pos;
    return OTA_STATUS_OK;
}

/* ======== OtaTask 常驻任务 ======== */

/*************************************************************************
*    @brief        OtaTask 常驻任务主循环
*    @param        params 任务参数 (未使用)
*    @note         阻塞等待 ota_cmd_queue 中的命令
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
static void ota_app_task(void *params)
{
    (void)params;

    while (1) {
        /* 持续更新存活 tick (WDT 监控) */
        ota_task_alive = xTaskGetTickCount();

        ota_cmd_msg_t msg;
        /* 阻塞等待队列命令 (100ms 超时) */
        if (xQueueReceive(ota_cmd_queue, &msg, pdMS_TO_TICKS(100)) == pdTRUE) {
            switch (msg.type) {

            case OTA_CMD_ENTER:
                /* ---- 进入 OTA 命令 ---- */
                if (msg.params.enter.fw_size == 0U ||
                    msg.params.enter.fw_size > OTA_DOWNLOAD_SIZE) {
                    break;
                }
                ota_ctx_reset();
                s_ota_ctx.fw_size = msg.params.enter.fw_size;
                s_ota_ctx.fw_crc  = msg.params.enter.fw_crc;
                s_ota_ctx.state   = OTA_APP_STATE_RECEIVING;
                break;

            case OTA_CMD_DATA:
                /* ---- 数据包命令 ---- */
                if (s_ota_ctx.state != OTA_APP_STATE_RECEIVING) {
                    break;
                }
                if (msg.params.data.data == NULL || msg.params.data.len == 0U ||
                    msg.params.data.len > OTA_PACKET_MAX_DATA) {
                    break;
                }
                /* R-2 长度一致性保护（C-2）: 累计接收量不得超过 ENTER 声明的固件大小，
                 * 超限立即终止，避免上位机多发数据导致 DOWNLOAD 区越界写入 */
                if ((s_ota_ctx.total_received + msg.params.data.len) > s_ota_ctx.fw_size) {
                    s_ota_ctx.state = OTA_APP_STATE_ERROR;
                    break;
                }
                if (ota_app_write_page(msg.params.data.data,
                                       msg.params.data.len) != OTA_STATUS_OK) {
                    s_ota_ctx.state = OTA_APP_STATE_ERROR;
                    break;
                }
                s_ota_ctx.total_received += msg.params.data.len;
                break;

            case OTA_CMD_VERIFY:
                /* ---- 校验命令 ---- */
                if (s_ota_ctx.state != OTA_APP_STATE_RECEIVING) {
                    break;
                }

                /* 写入最后不完整页 (如有) */
                if (s_ota_ctx.page_buf_offset > 0U) {
                    if (!bsp_flash_write_bytes(s_ota_ctx.page_addr,
                                               s_ota_ctx.page_buf,
                                               s_ota_ctx.page_buf_offset)) {
                        s_ota_ctx.state = OTA_APP_STATE_ERROR;
                        break;
                    }
                }

                /* 计算最终 CRC32 */
                {
                    uint32_t final_crc = s_ota_ctx.computed_crc ^ 0xFFFFFFFFUL;
                    if (final_crc == msg.params.verify.crc32) {
                        /* 校验通过 -> 写 OTA_META -> 复位 */
                        ota_status_t set_result;
                        set_result = ota_set_update_flag((CB2_FW_VERSION_MAJOR << 16) | (CB2_FW_VERSION_MINOR << 8) | CB2_FW_VERSION_PATCH, s_ota_ctx.fw_size, final_crc);
                        if (set_result == OTA_STATUS_OK) {
                            LOG_INFO("[OTA] Verify OK, firmware_crc=0x%08X, resetting...", (unsigned int)final_crc);
                            NVIC_SystemReset();
                        } else {
                            LOG_ERROR("[OTA] ota_set_update_flag failed");
                            s_ota_ctx.state = OTA_APP_STATE_ERROR;
                        }
                    } else {
                        LOG_ERROR("[OTA] CRC mismatch: expected=0x%08X, computed=0x%08X",
                                  (unsigned int)msg.params.verify.crc32,
                                  (unsigned int)final_crc);
                        s_ota_ctx.state = OTA_APP_STATE_ERROR;
                    }
                }
                break;

            default:
                break;
            }
        }
    }
}

/* ======== 公有 API 实现 ======== */

/*************************************************************************
*    @brief        创建常驻 OtaTask
*    @param        None
*    @note         创建 ota_cmd_queue 和 OtaTask
*                 必须在 FreeRTOS 调度器启动前调用
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
void ota_task_init(void)
{
    /* 创建 OTA 命令队列 (4 个元素) */
    if (ota_cmd_queue == NULL) {
        ota_cmd_queue = xQueueCreate(4U, sizeof(ota_cmd_msg_t));
    }
    if (ota_cmd_queue == NULL) {
        LOG_ERROR("[OTA] Failed to create ota_cmd_queue");
        while (1) {
        }
    }

    /* 重置上下文 */
    ota_ctx_reset();

    /* 创建常驻 OtaTask (优先级 idle+2, 低于 CmdTask) */
    BaseType_t ret = xTaskCreate(ota_app_task,
                                 "OtaTask",
                                 configMINIMAL_STACK_SIZE * 4U,
                                 NULL,
                                 tskIDLE_PRIORITY + 2U,
                                 NULL);
    if (ret != pdPASS) {
        LOG_ERROR("[OTA] Failed to create OtaTask");
        while (1) {
        }
    }

    LOG_INFO("[OTA] ota_task_init OK");
}

/*************************************************************************
*    @brief        发送 OTA 进入命令 (0x60)
*    @param        fw_size 固件大小（字节）
*    @param        fw_crc  固件 CRC32 校验值
*    @retval       true  消息已入队
*    @retval       false 队列满或参数无效
*    @note         非阻塞，xQueueSend 后立即返回
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
bool ota_send_enter(uint32_t fw_size, uint32_t fw_crc)
{
    if (ota_cmd_queue == NULL) {
        return false;
    }

    if (fw_size == 0U || fw_size > OTA_DOWNLOAD_SIZE) {
        return false;
    }

    ota_cmd_msg_t msg;
    msg.type = OTA_CMD_ENTER;
    msg.params.enter.fw_size = fw_size;
    msg.params.enter.fw_crc  = fw_crc;

    return (xQueueSend(ota_cmd_queue, &msg, 0U) == pdTRUE);
}

/*************************************************************************
*    @brief        发送 OTA 数据包命令 (0x61)
*    @param        seq  数据块序号
*    @param        data 数据指针 (<= OTA_PACKET_MAX_DATA 字节)
*    @param        len  数据长度
*    @retval       true  消息已入队
*    @retval       false 队列满或参数无效
*    @note         非阻塞，xQueueSend 后立即返回
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
bool ota_send_data(uint16_t seq, const uint8_t *data, uint16_t len)
{
    if (ota_cmd_queue == NULL) {
        return false;
    }

    if (data == NULL || len == 0U || len > OTA_PACKET_MAX_DATA) {
        return false;
    }

    ota_cmd_msg_t msg;
    msg.type = OTA_CMD_DATA;
    msg.params.data.seq = seq;
    msg.params.data.len = len;
    memcpy(msg.params.data.data, data, len);

    return (xQueueSend(ota_cmd_queue, &msg, 0U) == pdTRUE);
}

/*************************************************************************
*    @brief        发送 OTA 校验命令 (0x62)
*    @param        crc32 期望的固件 CRC32
*    @retval       true  消息已入队
*    @retval       false 队列满或参数无效
*    @note         非阻塞，xQueueSend 后立即返回
*    @author       HarryWang (port)
*    @date         2026/06/15
**************************************************************************
*/
bool ota_send_verify(uint32_t crc32)
{
    if (ota_cmd_queue == NULL) {
        return false;
    }

    ota_cmd_msg_t msg;
    msg.type = OTA_CMD_VERIFY;
    msg.params.verify.crc32 = crc32;

    return (xQueueSend(ota_cmd_queue, &msg, 0U) == pdTRUE);
}
