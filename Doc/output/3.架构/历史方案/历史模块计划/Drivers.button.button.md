- [x] Human reviewed

# Drivers/button Module Design

## 1. Purpose

`Drivers/button` provides the factory-test key abstraction. Application modules must not hardcode MCU ports and pins for button reads.

The need comes from the hardware architecture and the old-project production-test key initialization in `bsp.c`.

## 2. Scope

In scope:

- Initialize the factory-test key GPIO.
- Read debounced factory-test key state.
- Provide raw key state for low-level diagnostics.

Out of scope:

- LED blink policy.
- LED GPIO control.
- Factory-test procedure.
- Cloud command parsing.
- System reset handling.

## 3. Files

```text
Workspace/Utilities/Drivers/button/
├── button.h
└── button.c
```

## 4. Hardware Mapping

| Signal | MCU pin | Active level | Purpose |
|---|---|---:|---|
| Factory key | PA4 | Low | Enter factory test |

`Drivers/button` must not own LEDs or Cat1 reset. PB12/PB13 LED handling should be planned separately if needed, and PB7 remains owned by `Drivers/eg800z`.

## 5. Upper Interfaces Provided

```c
typedef enum {
    BUTTON_ID_FACTORY = 0,
    BUTTON_ID_COUNT,
} button_id_t;

typedef enum {
    BUTTON_STATE_RELEASED = 0,
    BUTTON_STATE_PRESSED,
} button_state_t;

typedef struct {
    uint32_t debounce_ms;
} button_config_t;

void button_get_default_config(button_config_t *cfg);
void button_init(const button_config_t *cfg);
button_state_t button_get_state(button_id_t id);
bool button_is_pressed(button_id_t id);
bool button_is_factory_pressed(void);
```

## 6. Lower Interfaces Used

- GD32 standard peripheral GPIO APIs.
- Existing `debug_*` macros for diagnostics.

## 7. Decoupling Rules

- `App/factory_test` reads key state through `button_is_factory_pressed()`.
- `Drivers/button` exposes only button state; it does not decide whether factory-test mode should run.
- `Drivers/button` must not expose GPIO ports or pins to application code.
