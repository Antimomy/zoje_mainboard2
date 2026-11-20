#ifndef __OTA_H__
#define __OTA_H__

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ======== Flash分区规划（路线 C-2，2026-10-14 G0 裁定） ========
 *
 *  GD32F303VE Flash 总容量 512KB，页大小 2KB/页
 *
 *  +-----------+------------+------------+--------+------+------------------+
 *  | 分区      | 起始地址   | 结束地址   | 大小   | 页数 | 用途             |
 *  +-----------+------------+------------+--------+------+------------------+
 *  | BOOT      | 0x08000000 | 0x08001FFF | 8KB    |  4   | Bootloader程序区 |
 *  | APP       | 0x08002000 | 0x0803AFFF | 228KB  | 114  | 应用程序区       |
 *  | OTA_META  | 0x0803B000 | 0x0803B7FF | 2KB    |  1   | OTA元数据存储区  |
 *  | OTA_DATA  | 0x0803B800 | 0x08045FFF | 42KB   | 21   | 用户数据存储区   |
 *  | DOWNLOAD  | 0x08046000 | 0x0807EFFF | 228KB  | 114  | 固件下载暂存区   |
 *  | DATAPAGE  | 0x0807F000 | 0x0807FFFF | 4KB    |  2   | 非易失数据页区   |
 *  +-----------+------------+------------+--------+------+------------------+
 *  合计 8 + 228 + 2 + 42 + 228 + 4 = 512KB，首尾相接无空洞。
 *
 *  Flash总容量: 512KB (0x08000000 - 0x0807FFFF)
 *  页大小:      全部 2KB/页（GD32F303VE 512KB Flash，2KB 页）
 *
 *  非易失数据页（路线 C-2 新增 OTA_DATAPAGE 区承载，地址与原版本一致）:
 *      打印编号页 0x0807F000（BSP_FLASH_PRINT_CODE_PAGE_ADDR）
 *      电机参数页 0x0807F800（BSP_FLASH_PARAM_PAGE_ADDR）
 *      【C-2 不变式】数据页留在原址，现场电机参数与打印编号不丢失；
 *      数据页必须落在 OTA_DATAPAGE 区内、且与 OTA_DATA / DOWNLOAD 互斥，
 *      由 ota.c 编译期断言固化；DOWNLOAD 写入越界另由运行期检查拦截。
 *
 *  升级流程:
 *  APP侧: 下载固件到DOWNLOAD分区 -> 增量CRC累积 -> 写OTA元数据(含firmware_crc) -> 复位
 *  BOOT侧: 检测升级标志 -> CRC预校验DOWNLOAD -> 搬运固件(DOWNLOAD->APP) -> 清标志 -> 跳转APP
 *
 * ========
 */

/* ======== 分区地址常量 ======== */
#define OTA_BOOT_ADDR       (0x08000000UL)
#define OTA_BOOT_SIZE       (0x2000UL)  /*  8KB */

#define OTA_APP_ADDR        (0x08002000UL)
#define OTA_APP_SIZE        (0x39000UL) /* 228KB */

#define OTA_META_ADDR       (0x0803B000UL)
#define OTA_META_SIZE       (0x800UL)   /*  2KB */

#define OTA_DATA_ADDR       (0x0803B800UL)
#define OTA_DATA_SIZE       (0xA800UL)  /*  42KB */

#define OTA_DOWNLOAD_ADDR   (0x08046000UL)
#define OTA_DOWNLOAD_SIZE   (0x39000UL) /* 228KB */

#define OTA_DATAPAGE_ADDR   (0x0807F000UL)
#define OTA_DATAPAGE_SIZE   (0x1000UL)  /*   4KB，承载编号页/参数页 */

/* Flash页大小（GD32F303VE 全部 2KB/页） */
#define OTA_PAGE_SIZE       (2048UL)

/* 升级标志值 */
#define OTA_UPDATE_MAGIC        (0x4F544100UL)  /* "OTA\0" */
#define OTA_UPDATE_FLAG_VALUE   (0x56781234UL)  /* 有效升级标志 */

/* APP起始地址偏移（用于向量表偏移寄存器） */
#define OTA_APP_VECT_OFFSET     (0x2000UL)

/* ======== OTA 协议常量 ======== */

#define OTA_PACKET_MAX_DATA     (240U)          /* 单包数据区 <= 240B */
/* @warning 以下两项未启用 (Q-13, 2026-10-11 确认): 全工程无引用点。
 *          OTA 实现为「命令队列 + seq 严格递增校验 + 上一包幂等重发」,
 *          超时重传能力在上位机侧, 固件内不做超时/重传。改这两项宏无任何效果。 */
#define OTA_PACKET_TIMEOUT_MS   (5000U)         /* 数据包超时 5S (未启用, 见上) */
#define OTA_MAX_RETRY           (3U)            /* 单包最大重传次数 (未启用, 见上) */

/* ======== CB2 固件版本号（统一宏定义，修改版本时只改此处） ======== */
#define CB2_FW_VERSION_MAJOR   (0U)            /* 主版本号 */
#define CB2_FW_VERSION_MINOR   (1U)            /* 次版本号 */
#define CB2_FW_VERSION_PATCH   (13U)           /* 修订版本号 (CHG-031: 10U -> 11U; CHG-032: 11U -> 12U; CHG-033: 12U -> 13U) */

/* ======== 枚举定义 ======== */
typedef enum {
    OTA_STATUS_OK = 0,      /* 操作成功 */
    OTA_STATUS_ERR_PARAM,   /* 参数无效 */
    OTA_STATUS_ERR_FLASH,   /* Flash操作失败 */
    OTA_STATUS_ERR_MAGIC,   /* 魔术字无效 */
    OTA_STATUS_ERR_CRC,     /* 元数据CRC校验失败 */
    OTA_STATUS_ERR_SIZE,    /* 固件大小超限 */
    OTA_STATUS_TIMEOUT,     /* 超时 */
    OTA_STATUS_NO_UPDATE,   /* 无待升级固件 */
} ota_status_t;

/* ======== OTA 队列消息类型 ======== */

typedef enum {
    OTA_CMD_NONE = 0,
    OTA_CMD_ENTER,      /* 进入 OTA，附带 fw_size, fw_crc */
    OTA_CMD_DATA,       /* 数据包，附带 seq, data, len */
    OTA_CMD_VERIFY,     /* 校验，附带 crc32 */
} ota_cmd_type_t;

typedef struct {
    ota_cmd_type_t type;
    union {
        struct {
            uint32_t fw_size;
            uint32_t fw_crc;
        } enter;
        struct {
            uint16_t seq;
            uint8_t  data[OTA_PACKET_MAX_DATA];
            uint16_t len;
        } data;
        struct {
            uint32_t crc32;
        } verify;
    } params;
} ota_cmd_msg_t;

/* ======== 全局变量声明 ======== */

/* OtaTask 存活 tick 指针（供 WDT 监控, 非 OTA 期间持续更新） */
extern volatile TickType_t ota_task_alive;

/* ======== 结构体定义 ======== */

/*************************************************************************
*    @brief        OTA元数据结构体 (含 firmware_crc)
*    @note         存储在OTA_META分区（0x0803B000），结构体大小 24 字节
*                 header_crc计算时将该字段值临时置0
**************************************************************************
*/
typedef struct {
    uint32_t magic;             /* 魔术字 0x4F544100 ("OTA\0") */
    uint32_t header_crc;        /* 元数据自身CRC32（计算时本字段置0） */
    uint32_t update_flag;       /* 升级标志：0=无更新，0x56781234=有待升级固件 */
    uint32_t firmware_version;  /* 固件版本号 */
    uint32_t firmware_size;     /* 固件大小（字节数） */
    uint32_t firmware_crc;      /* 固件数据CRC32（Bootloader预校验使用） */
} ota_meta_t;                   /* 总大小: 24 字节 */

typedef char ota_meta_t_size_assert[(sizeof(ota_meta_t) == 24) ? 1 : -1];

/* ======== 函数声明 ======== */

/* --- 通用接口（Bootloader与App共用） --- */

ota_status_t ota_meta_read(ota_meta_t *meta);

ota_status_t ota_meta_write(ota_meta_t *meta);

bool ota_meta_is_valid(const ota_meta_t *meta);

/* --- CRC32 工具函数（位计算版，APP 和 Bootloader 共用） --- */

uint32_t ota_crc32(const uint8_t *data, uint32_t length);

/* --- App侧接口（应用程序使用） --- */

ota_status_t ota_set_update_flag(uint32_t version, uint32_t size, uint32_t crc);

ota_status_t ota_clear_update_flag(void);

/* --- OtaTask 常驻接口 (App 侧) --- */

void ota_task_init(void);

/* --- CmdTask 调用: OTA 命令非阻塞发送 --- */

bool ota_send_enter(uint32_t fw_size, uint32_t fw_crc);

bool ota_send_data(uint16_t seq, const uint8_t *data, uint16_t len);

bool ota_send_verify(uint32_t crc32);

/* --- Boot侧接口（Bootloader使用） --- */

ota_status_t ota_check_update(ota_meta_t *meta);

ota_status_t ota_copy_firmware(const ota_meta_t *meta);

void ota_jump_to_app(uint32_t app_addr);

#ifdef __cplusplus
}
#endif

#endif /* __OTA_H__ */
