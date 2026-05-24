- [x] Human reviewed

# App/onenet Data Report VFD Extension Design

## 1. Purpose

The current `onenet_data_report` module only defines gateway metrics and generic user placeholders. It must be extended so `App/data_collect` can report VFD values without constructing JSON or topic payloads itself.

## 2. Scope

In scope:

- Add VFD metric IDs.
- Add `deviceNetState`.
- Provide string-to-metric lookup for `data_point`.
- Preserve existing buffered and immediate report APIs.

Out of scope:

- VFD polling.
- Deadband comparison.
- Modbus register mapping.

## 3. Lower Interfaces Used

No new lower interface. Continue using `onenet_manager_upload_data()` internally.

## 4. Upper Interfaces Provided

Existing APIs remain:

```c
bool onenet_report_buffered(onenet_metric_id_t id, double value);
bool onenet_report_buffered_string(onenet_metric_id_t id, const char *str_value);
bool onenet_report_immediate(onenet_metric_id_t id, double value);
bool onenet_report_immediate_string(onenet_metric_id_t id, const char *str_value);
```

Add lookup API:

```c
bool onenet_metric_from_stream_id(const char *stream_id, onenet_metric_id_t *out_id);
const char *onenet_metric_to_stream_id(onenet_metric_id_t id);
```

## 5. Metric Additions

Add the following enum values before `ONENET_METRIC_COUNT`:

```c
ONENET_METRIC_DEVICE_NET_STATE,
ONENET_METRIC_OPERATION_MODE,
ONENET_METRIC_MOTOR_STATE,
ONENET_METRIC_SET_SPEED,
ONENET_METRIC_SET_PRESSURE,
ONENET_METRIC_DIRECTION_SWITCH,
ONENET_METRIC_H915,
ONENET_METRIC_P933,
ONENET_METRIC_P935,
ONENET_METRIC_OUT_CUR,
ONENET_METRIC_OUT_VOL,
ONENET_METRIC_SPEED,
ONENET_METRIC_BUS_VOL,
ONENET_METRIC_TOTAL_TIME,
ONENET_METRIC_CUR_TIME,
ONENET_METRIC_MOTOR_TEMP,
ONENET_METRIC_CUR_PRESSURE,
ONENET_METRIC_FAULT_CODE,
```

Stream ID mapping must match the architecture document and old `point_table.c` names exactly:

- `deviceNetState`
- `OperationMode`
- `MotorState`
- `SetSpeed`
- `SetPressure`
- `DirectionSwitch`
- `H915`
- `P933`
- `P935`
- `OutCur`
- `OutVol`
- `Speed`
- `BusVol`
- `TotalTime`
- `CurTime`
- `MotorTemp`
- `CurPressure`
- `FaultCode`

## 6. Decoupling Rules

- `onenet_data_report` maps metric IDs to Stream IDs and builds OneNET JSON.
- `data_point` maps VFD register names to metric IDs.
- `data_collect` decides when to report.
- No module outside `onenet_data_report` should manually build the OneNET `dp` JSON.

