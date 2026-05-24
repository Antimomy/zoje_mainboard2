- [x] Human reviewed

# Drivers/vfd Module Design

## 1. Purpose

`Drivers/vfd` encapsulates all VFD communication details. Application modules must not depend on Modbus frame format, CRC layout, UART timing, or register addresses directly.

This module ports the old project logic from `Components/method_rs485`, `Components/tool/modbus_*`, and `Components/device_point_infor/point_table.c`, but reshapes it as a driver object under the new architecture.

## 2. Scope

In scope:

- RS485 Modbus RTU master for one VFD device.
- Read holding registers with function code `0x03`.
- Write one register with `0x06`; reserve multi-register write `0x10`.
- CRC16 validation.
- Register metadata table for VFD register name to Modbus address mapping.
- Connection state and timeout counters.

Out of scope:

- OneNET Stream ID mapping.
- Report trigger rules and deadband comparison.
- Cloud command parsing.
- Persistent configuration storage.

## 3. Files

```text
Workspace/Utilities/Drivers/vfd/
├── vfd.h
├── vfd.c
├── vfd_modbus.h
├── vfd_modbus.c
├── vfd_crc.h
├── vfd_crc.c
├── vfd_reg_table.h
└── vfd_reg_table.c
```

## 4. Lower Interfaces Used

- `tc_uart_default_config()`, `tc_uart_init()`, `tc_uart_write()`, `tc_uart_read()`, `tc_uart_rx_available()` from `BSP/tc_uart`.
- FreeRTOS mutex or critical section primitives for serializing request/response transactions.
- `debug_*` logging macros from existing BSP/common logging.

UART configuration defaults:

- Port: `TC_UART_PORT1`.
- Baudrate: `9600`.
- Format: `8N1`.
- Timeout: `1000 ms` per transaction.
- Poll gap: at least Modbus RTU 3.5 character times; use a conservative `5 ms` before judging frame completion.

## 5. Upper Interfaces Provided

```c
typedef enum {
    VFD_STATUS_OK = 0,
    VFD_STATUS_ERR_PARAM,
    VFD_STATUS_ERR_NOT_INIT,
    VFD_STATUS_ERR_UART,
    VFD_STATUS_ERR_TIMEOUT,
    VFD_STATUS_ERR_CRC,
    VFD_STATUS_ERR_EXCEPTION,
    VFD_STATUS_ERR_NOT_FOUND,
} vfd_status_t;

typedef enum {
    VFD_VALUE_U16 = 0,
    VFD_VALUE_S16,
    VFD_VALUE_U32,
    VFD_VALUE_S32,
} vfd_value_type_t;

typedef struct {
    uint8_t slave_id;
    tc_uart_port_t uart_port;
    uint32_t baudrate;
    uint32_t timeout_ms;
} vfd_config_t;

typedef struct {
    const char *name;
    uint16_t address;
    uint16_t words;
    vfd_value_type_t type;
    float scale;
    uint16_t default_deadband;
    bool urgent_report;
} vfd_reg_desc_t;

void vfd_get_default_config(vfd_config_t *cfg);
vfd_status_t vfd_init(const vfd_config_t *cfg);
vfd_status_t vfd_read_by_name(const char *reg_name, int32_t *raw_value);
vfd_status_t vfd_read_by_desc(const vfd_reg_desc_t *desc, int32_t *raw_value);
vfd_status_t vfd_write_by_name(const char *reg_name, int32_t raw_value);
vfd_status_t vfd_get_reg_desc(const char *reg_name, const vfd_reg_desc_t **out_desc);
const vfd_reg_desc_t *vfd_get_reg_table(uint16_t *out_count);
bool vfd_is_online(void);
uint32_t vfd_get_comm_error_count(void);
```

## 6. Register Table

Initial register table is based on the old `monitor_point_info[]` and architecture document:

| Name | Address | Words | Deadband | Notes |
|---|---:|---:|---:|---|
| `OperationMode` | `0xF001` | 1 | 0 | Control source |
| `P002` | `0xF002` | 1 | 0 | VFD parameter |
| `P003` | `0xF003` | 1 | 0 | VFD parameter |
| `DirectionSwitch` | `0xF00A` | 1 | 0 | Direction |
| `MotorState` | `0x3000` | 1 | 0 | Run/stop |
| `SetSpeed` | `0x4000` | 1 | 0 | Speed setting |
| `SetPressure` | `0x4000` | 1 | 0 | Pressure setting, same old-project address |
| `H915` | `0xA90F` | 1 | 0 | Dry-run protection |
| `P933` | `0xF921` | 1 | 0 | Wake-up definition |
| `P935` | `0xF923` | 1 | 0 | Sleep definition |
| `OutCur` | `0x5001` | 1 | 20 | Unit 0.01 A |
| `OutVol` | `0x5002` | 1 | 10 | Unit 1 V |
| `Speed` | `0x5003` | 1 | 10 | Speed |
| `BusVol` | `0x5004` | 1 | 100 | Unit 0.1 V |
| `TotalTime` | `0xF70C` | 1 | 0 | Unit 1 h |
| `CurTime` | `0x5015` | 1 | 50 | Unit 0.1 min |
| `MotorTemp` | `0xF70A` | 1 | 2 | Unit 1 C |
| `CurPressure` | `0x5011` | 1 | 10 | Current pressure |
| `FaultCode` | `0x3100` | 1 | 0 | Urgent report |

## 7. Modbus Rules

- Request frame: `[slave][func][addr_hi][addr_lo][qty_hi][qty_lo][crc_lo][crc_hi]`.
- Response frame for read: `[slave][func][byte_count][data...][crc_lo][crc_hi]`.
- CRC is Modbus CRC16, low byte first.
- A Modbus exception response must return `VFD_STATUS_ERR_EXCEPTION`.
- The driver sends one request at a time; callers do not manage bus arbitration.

## 8. Decoupling Rules

- `vfd.c` exposes only register names, descriptors, and raw values.
- `vfd_modbus.c` owns frame packing/unpacking.
- `vfd_crc.c` owns CRC.
- `vfd_reg_table.c` is the only place that knows VFD register addresses.
- `App/data_collect` may iterate descriptors but must not hardcode Modbus addresses.

## 9. Implementation Notes

- Keep one static driver context and protect it with a mutex.
- Clear pending RX bytes before sending a new request.
- Treat CRC error and timeout as communication failure; after N consecutive failures, `vfd_is_online()` returns false.
- When `vfd_read_by_name()` succeeds after an offline period, mark device online so `App/data_collect` can trigger online state reporting.

