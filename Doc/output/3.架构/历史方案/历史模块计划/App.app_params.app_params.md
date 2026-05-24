- [x] Human reviewed

# App/app_params Modification Design

## 1. Purpose

The current `App/app_params` module has the slot mechanism but only defines OneNET credentials and a placeholder robot slot. It must be extended to persist the old-project configuration data needed by VFD collection, point mapping, factory test, and watchdog diagnostics.

## 2. Current State

Existing public API remains valid:

```c
app_params_status_t app_params_read(uint32_t slot, void *params, uint32_t size);
app_params_status_t app_params_write(uint32_t slot, const void *params, uint32_t size);
bool app_params_is_valid(uint32_t slot, uint32_t size);
```

The modification should extend slot definitions and data structures without changing the generic read/write API.

## 3. Slot Plan

| Slot | Macro | Data type | Purpose |
|---:|---|---|---|
| 0 | `APP_PARAMS_SLOT_ONENET` | `app_params_onenet_t` | OneNET product/device credentials |
| 1 | `APP_PARAMS_SLOT_VFD_CONFIG` | `app_params_vfd_config_t` | VFD communication and report mode |
| 2 | `APP_PARAMS_SLOT_POINT_CONFIG` | `app_params_point_config_t` | Monitor point configuration JSON |
| 3 | `APP_PARAMS_SLOT_FACTORY_TEST` | `app_params_factory_test_t` | Factory test result |
| 4 | `APP_PARAMS_SLOT_WDT_LOG` | `app_params_wdt_log_t` | Last watchdog reset records |

Remove or rename `APP_PARAMS_SLOT_ROBOT` because this product is now a VFD gateway, not the old robot placeholder.

## 4. Data Structures

```c
#define APP_PARAMS_DEVICE_CONFIG_JSON_LEN 512U
#define APP_PARAMS_POINT_CONFIG_JSON_LEN  1536U
#define APP_PARAMS_HW_VERSION_LEN         8U
#define APP_PARAMS_WDT_TASK_NAME_LEN      16U
#define APP_PARAMS_WDT_LOG_COUNT          10U

typedef struct {
    char device_id[16];
    uint8_t slave_id;
    uint32_t baudrate;
    uint8_t wordlength;
    uint8_t stopbits;
    uint8_t parity;
    uint32_t report_time;
    char device_config_json[APP_PARAMS_DEVICE_CONFIG_JSON_LEN];
    uint16_t crc16;
} app_params_vfd_config_t;

typedef struct {
    char point_config_json[APP_PARAMS_POINT_CONFIG_JSON_LEN];
    uint16_t crc16;
} app_params_point_config_t;

typedef struct {
    uint16_t test_result;
    uint32_t test_timestamp;
    char hw_version[APP_PARAMS_HW_VERSION_LEN];
} app_params_factory_test_t;

typedef struct {
    char task_name[APP_PARAMS_WDT_TASK_NAME_LEN];
    uint32_t timestamp;
    uint32_t sequence;
} app_params_wdt_log_entry_t;

typedef struct {
    uint32_t write_index;
    app_params_wdt_log_entry_t entries[APP_PARAMS_WDT_LOG_COUNT];
} app_params_wdt_log_t;
```

## 5. Lower Interfaces Used

No new lower dependency is required. Continue to use `BSP/tc_flash`.

Optional helper:

```c
uint16_t app_params_crc16(const uint8_t *data, uint32_t len);
```

This helper can share the same CRC implementation as `Drivers/vfd/vfd_crc` only if dependency direction remains clean. Prefer keeping a small private CRC in `app_params` to avoid making storage depend on a device driver.

## 6. Upper Interfaces Provided

Keep the generic API and add typed wrappers only for common slots:

```c
app_params_status_t app_params_read_vfd_config(app_params_vfd_config_t *cfg);
app_params_status_t app_params_write_vfd_config(const app_params_vfd_config_t *cfg);
app_params_status_t app_params_read_point_config(app_params_point_config_t *cfg);
app_params_status_t app_params_write_point_config(const app_params_point_config_t *cfg);
app_params_status_t app_params_append_wdt_log(const app_params_wdt_log_entry_t *entry);
```

Typed wrappers should be thin. They must not parse JSON or decide defaults.

## 7. Default Handling

If a slot is invalid:

- `App/data_collect` provides runtime defaults for VFD configuration and point table.
- `App/factory_test` treats missing factory-test slot as "not tested".
- `App/wdt` treats missing log slot as an empty log.
- `App/onenet` treats missing credentials as "need registration".

`app_params` itself should not know module-level default semantics.

## 8. Compatibility Notes

- The existing slot storage format can remain: signature + payload + checksum.
- Slot sizes must be checked against one Flash page minus metadata.
- Do not store pointers in any persisted structure.
- Persist JSON as fixed-size byte arrays with guaranteed NUL termination after read.

