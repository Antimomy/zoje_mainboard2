# tc_flash - GD32F30x Flash 驱动模块

## 概述

`tc_flash` 是对 GD32F30x 系列 MCU 内部 Flash 的底层驱动封装，提供**与上层应用解耦**的通用 Flash 读写擦除接口。上层应用（如 OTA、参数存储等）通过统一的 API 访问 Flash，不依赖任何业务逻辑。

## 硬件特性

| 项目 | 参数 |
|------|------|
| MCU | GD32F303RET6 |
| Flash 总容量 | 512KB（0x08000000 - 0x0807FFFF） |
| 页大小（前 512KB） | 2KB/页 |
| 页大小（后段） | 4KB/页（本模块自动识别） |
| 编程单位 | 半字（2 字节） |
| 写入对齐要求 | 地址必须半字对齐（偶数地址） |

## API 参考

### 状态码

```c
typedef enum {
    TC_FLASH_STATUS_OK = 0,         // 操作成功
    TC_FLASH_STATUS_INVALID_PARAM,  // 参数无效
    TC_FLASH_STATUS_ERASE_FAILED,   // 擦除失败
    TC_FLASH_STATUS_PROGRAM_FAILED, // 编程失败
    TC_FLASH_STATUS_VERIFY_FAILED,  // 回读校验失败
} tc_flash_status_t;
```

### 函数列表

| 函数 | 功能 | 擦除 | 校验 |
|------|------|------|------|
| `tc_flash_read()` | 读取 Flash 指定地址数据 | - | - |
| `tc_flash_write()` | 写入数据（先擦后写） | 自动擦除覆盖的所有页 | 回读 memcmp |
| `tc_flash_write_no_erase()` | 写入数据（不擦除） | 调用者保证已擦除 | 无 |
| `tc_flash_erase_page()` | 擦除指定地址所在页 | 单页擦除 | - |
| `tc_flash_get_page_size()` | 获取地址所在页大小 | - | - |

### 使用示例

```c
#include "tc_flash.h"

// 1. 读取 Flash
uint8_t buf[256];
tc_flash_status_t ret = tc_flash_read(0x0803B000, buf, sizeof(buf));

// 2. 写入 Flash（自动擦除 + 编程 + 校验）
uint8_t data[] = {0x12, 0x34, 0x56, 0x78};
ret = tc_flash_write(0x0803B000, data, sizeof(data));

// 3. 无需擦除的增量写入（目标区必须已擦除）
ret = tc_flash_write_no_erase(0x0803B004, data, sizeof(data));

// 4. 擦除单页
ret = tc_flash_erase_page(0x0803B000);

// 5. 查询页大小
uint32_t page_size = tc_flash_get_page_size(0x08000000); // 返回 2048
```

### 注意事项

- 所有写入操作必须在临界区内执行（内部自动关中断），确保 Flash 操作期间不被中断
- `tc_flash_write()` 会擦除并重写地址范围覆盖的**所有页**，页内原有数据将丢失
- 写入不足半字（奇数长度）时，末字节高位补 `0xFF`（Flash 擦除态），不影响原值
- `tc_flash_write_no_erase()` 要求目标区已预先擦除为 `0xFF`，否则写入无效
