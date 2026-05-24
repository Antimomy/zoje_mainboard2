- [x] Human reviewed

# App/data_collect Module Design

## 1. Purpose

`App/data_collect` owns VFD polling, write-command scheduling, report trigger judgement, and device online/offline state generation. It separates data acquisition from cloud packaging: it knows `vfd` and `data_point`, but does not know MQTT topics or JSON packet structure.

This ports old-project behavior from `Components/method_rs485`, `Components/device_point_infor`, and `Components/OneNet/onenet_applications.c`.

## 2. Scope

In scope:

- Create one FreeRTOS collection task.
- Poll VFD registers from `Drivers/vfd`.
- Apply first-upload, deadband, full-period, differential-period, and urgent-report rules.
- Queue VFD writes requested by cloud commands.
- Report VFD online/offline state.
- Register task alive tick with `App/wdt`.

Out of scope:

- Modbus frame details.
- OneNET MQTT topic handling.
- Flash low-level storage.
- OTA download.

## 3. Files

```text
Workspace/Utilities/App/data_collect/
├── data_collect.h
├── data_collect.c
├── data_point.h
└── data_point.c
```

## 4. Lower Interfaces Used

- `vfd_init()`, `vfd_read_by_desc()`, `vfd_write_by_name()`, `vfd_get_reg_table()`, `vfd_is_online()` from `Drivers/vfd`.
- `onenet_report_buffered()`, `onenet_report_buffered_string()`, `onenet_report_immediate()` from `App/onenet/onenet_data_report`.
- `onenet_manager_is_connected()` from `App/onenet`.
- `app_params_read()` and `app_params_write()` for VFD and point configuration.
- `wdt_register_task()` from `App/wdt`.
- FreeRTOS queue, mutex, and task APIs.

## 5. Upper Interfaces Provided

```c
typedef enum {
    DATA_COLLECT_STATUS_OK = 0,
    DATA_COLLECT_STATUS_ERR_PARAM,
    DATA_COLLECT_STATUS_ERR_NOT_INIT,
    DATA_COLLECT_STATUS_ERR_QUEUE_FULL,
    DATA_COLLECT_STATUS_ERR_NOT_FOUND,
} data_collect_status_t;

typedef struct {
    char reg_name[32];
    int32_t raw_value;
    uint32_t timeout_ms;
    uint32_t request_id;
} data_collect_write_req_t;

BaseType_t data_collect_init(void);
data_collect_status_t data_collect_enqueue_write(const data_collect_write_req_t *req);
void data_collect_task(void *params);
uint32_t data_collect_get_alive_tick(void);
bool data_collect_is_vfd_online(void);
```

## 6. data_point Responsibility

`data_point` maps VFD register names to OneNET metrics and report rules.

```c
typedef enum {
    DATA_POINT_VALUE_NUMERIC = 0,
    DATA_POINT_VALUE_STRING,
} data_point_value_type_t;

typedef struct {
    const char *reg_name;
    onenet_metric_id_t metric_id;
    const char *stream_id;
    int32_t deadband;
    bool urgent;
    data_point_value_type_t value_type;
} data_point_desc_t;

bool data_point_get_by_reg(const char *reg_name, const data_point_desc_t **out_desc);
const data_point_desc_t *data_point_get_table(uint16_t *out_count);
bool data_point_should_report(const data_point_desc_t *point, int32_t old_raw, int32_t new_raw, bool force);
```

`data_point.c` is the only file that maps register names to OneNET Stream IDs or `onenet_metric_id_t`.

## 7. Runtime Flow

1. Wait until `onenet_manager_is_connected()` is true.
2. If there is a pending write request, execute one write before the next read.
3. Poll VFD descriptors in priority order.
4. Update current value cache.
5. If device status changes, immediately report `deviceNetState`.
6. If first online, force all points to report once.
7. Otherwise apply report mode:
   - `reportTime == 0`: differential report every polling cycle.
   - `0 < reportTime < 100000`: full report every `reportTime` seconds.
   - `reportTime > 100000`: differential report every `reportTime - 100000` seconds.
8. Push selected values into `onenet_data_report`.

## 8. Write Command Flow

- Cloud command module calls `data_collect_enqueue_write()`.
- Queue item stores register name and raw value, not Modbus address.
- Collection task executes the write in its own context to avoid concurrent UART access.
- Write result is reported immediately through the metric mapped by `data_point`, or through a dedicated command-result metric if the stream ID is not a normal monitored point.

## 9. State Cache

Keep a per-point runtime state:

```c
typedef struct {
    const data_point_desc_t *point;
    int32_t last_raw;
    int32_t current_raw;
    bool has_last;
    bool dirty;
    uint32_t last_report_sec;
} data_collect_point_state_t;
```

Do not store this state in `vfd`. The driver remains stateless beyond communication health.

## 10. Task Parameters

- Task name: `data_collect`.
- Priority: `tskIDLE_PRIORITY + 2`.
- Stack: `768 words`.
- Poll base interval: `200 ms`, matching old `METHOD_485_POLLING_WAIT_TIMER_MS`.
- Write queue depth: 8.

