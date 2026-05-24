- [x] Human reviewed

# App/onenet Command Dispatch Modification Design

## 1. Purpose

The existing `onenet_manager` can parse OneNET command topics and has basic `system` and `passthrough` handling. It must be decoupled so cloud commands are dispatched to application modules instead of embedding VFD, OTA, and reboot behavior in `onenet_manager.c`.

This ports the old-project command categories from `Components/OneNet/onenet_data_handle.c`:

- `operation = "system"`
- `operation = "passthrough"`
- `operation = "update"`

## 2. Scope

In scope:

- Parse OneNET command JSON.
- Dispatch to registered handlers.
- Return `cmmdSucceed` or `cmmdFailed` to the command response topic.
- Route VFD writes to `App/data_collect`, not directly to `Drivers/vfd`.
- Route OTA update requests to `App/ota`.

Out of scope:

- MQTT packet implementation.
- VFD Modbus frame implementation.
- OTA HTTP downloader internals.

## 3. Files

```text
Workspace/Utilities/App/onenet/
├── onenet_command.h
├── onenet_command.c
└── onenet_manager.c          # modified to call onenet_command_handle()
```

## 4. Lower Interfaces Used

- `data_collect_enqueue_write()` for VFD write requests.
- `ota_http_download_start()` for gateway firmware update.
- `bsp_system_reset_request()` or equivalent reset abstraction from BSP.
- `cJSON` from existing OneNET utils.

## 5. Upper Interfaces Provided

```c
typedef enum {
    ONENET_CMD_RESULT_FAILED = 0,
    ONENET_CMD_RESULT_SUCCEED,
    ONENET_CMD_RESULT_ACCEPTED,
} onenet_cmd_result_t;

typedef struct {
    const char *topic;
    const uint8_t *payload;
    uint16_t payload_len;
    const char *cmd_id;
} onenet_cmd_context_t;

onenet_cmd_result_t onenet_command_handle(const onenet_cmd_context_t *ctx);
```

`onenet_manager.c` remains responsible for MQTT subscription and reply topic construction. `onenet_command.c` owns command semantics.

## 6. Command Mapping

### system

Input:

```json
{"operation":"system","cmmd":"reboot"}
```

Behavior:

- Validate `cmmd`.
- For `reboot`, request a delayed reset after command reply is queued.
- Do not reset synchronously inside MQTT callback context.

### update

Input:

```json
{
  "operation": "update",
  "object": 21,
  "fileUrl": "http://...",
  "fileMd5CheckSum": "...",
  "fileSize": "12345"
}
```

Behavior:

- `object == 21`: gateway OTA through `ota_http_download_start()`.
- `object == 31`: reserve for sub-device update; return failed until VFD firmware update is designed.
- Validate URL, MD5 hex, and file size.

### passthrough

Input options:

```json
{"operation":"passthrough","id":"1234","data":"010600010001..."}
```

or a structured VFD write command:

```json
{"operation":"passthrough","id":"1234","streamId":"SetSpeed","value":1500}
```

Behavior:

- If structured fields exist, enqueue a `data_collect_write_req_t` by `streamId` or register name.
- If only raw hex exists, validate Modbus PDU and enqueue a raw-write extension only if later required. The first implementation should prefer structured writes for decoupling.

## 7. Decoupling Rules

- `onenet_command` may know command JSON fields and application-level stream/register names.
- `onenet_command` must not assemble Modbus RTU frames.
- `onenet_manager` must not know VFD register names.
- `data_collect` executes writes in the polling task context.

## 8. Reply Policy

- Reply `cmmdSucceed` when the command is accepted into a queue or OTA starts successfully.
- Reply `cmmdFailed` when validation fails or target queue is full.
- For long operations, publish final operation result later through normal data-report metrics if needed.
