- [x] Human reviewed

# App/factory_test Module Design

## 1. Purpose

`App/factory_test` implements the production self-test flow triggered by the PA4 factory-test key. It records the result in `app_params` and can report the result after the gateway connects to OneNET.

This preserves the old project's production-test concept while fitting the new VFD gateway architecture.

## 2. Scope

In scope:

- Detect factory-test key during boot or early application startup.
- Test LEDs, Cat1 status, OneNET connectivity readiness, and VFD Modbus communication.
- Persist result and timestamp.
- Expose result to other modules.

Out of scope:

- Low-level GPIO.
- VFD frame details.
- OneNET JSON formatting.

## 3. Files

```text
Workspace/Utilities/App/factory_test/
├── factory_test.h
└── factory_test.c
```

## 4. Lower Interfaces Used

- `button_is_factory_pressed()` from `Drivers/button`.
- `eg800z_is_link_up()`, `eg800z_get_imei()`, `eg800z_get_iccid()` from `Drivers/eg800z`.
- `vfd_read_by_name()` from `Drivers/vfd`.
- `app_params_read()` and `app_params_write()` for `APP_PARAMS_SLOT_FACTORY_TEST`.
- Optional `onenet_report_immediate_string()` for uploading the result after connection.

## 5. Upper Interfaces Provided

```c
typedef enum {
    FACTORY_TEST_RESULT_NOT_TESTED = 0x0000,
    FACTORY_TEST_RESULT_PASS       = 0x5555,
    FACTORY_TEST_RESULT_FAIL_LED   = 0x1001,
    FACTORY_TEST_RESULT_FAIL_CAT1  = 0x1002,
    FACTORY_TEST_RESULT_FAIL_VFD   = 0x1003,
} factory_test_result_t;

BaseType_t factory_test_init(void);
bool factory_test_should_enter(void);
factory_test_result_t factory_test_run(void);
factory_test_result_t factory_test_get_last_result(void);
```

## 6. Flow

1. On startup, call `factory_test_should_enter()`.
2. If PA4 is pressed low for a debounce window, enter test mode.
3. Cat1 test: verify module identity information can be read or PPP link is up.
4. VFD test: read `MotorState` or `FaultCode`.
5. Store result and timestamp in `APP_PARAMS_SLOT_FACTORY_TEST`.
6. Return to normal startup or reset depending on production policy.

## 7. Decoupling Rules

- Factory test calls public module APIs only.
- It must not parse Modbus frames.
- It must not build OneNET payloads.
- It must not decide app parameter flash addresses.
