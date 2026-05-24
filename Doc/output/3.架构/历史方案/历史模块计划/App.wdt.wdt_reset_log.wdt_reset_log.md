- [x] Human reviewed

# App/wdt Reset Log Modification Design

## 1. Purpose

The old project contains `bsp_wdg_log` to record reset diagnostics. The new `App/wdt` already monitors task alive ticks, but it does not persist which task caused a watchdog reset. Add a reset-log path using `App/app_params` slot 4.

## 2. Scope

In scope:

- Detect stuck monitored task before feeding the hardware watchdog.
- Write the task name and timestamp to `APP_PARAMS_SLOT_WDT_LOG`.
- Provide read API for later cloud upload or debugging.

Out of scope:

- Hardware watchdog driver.
- OneNET report formatting.
- Flash storage implementation details.

## 3. Lower Interfaces Used

- `app_params_append_wdt_log()` from `App/app_params`.
- `ntp_get_unix_time()` or existing RTC/time API if available. If time is unavailable, write `0`.
- Existing `iwdg_reload_counter()` from BSP remains unchanged.

## 4. Upper Interfaces Provided

Extend `wdt.h`:

```c
typedef struct {
    char task_name[16];
    uint32_t timestamp;
    uint32_t sequence;
} wdt_reset_log_entry_t;

bool wdt_get_last_reset_log(wdt_reset_log_entry_t *out_entry);
uint32_t wdt_get_reset_log_count(void);
```

## 5. Behavior

- On each WDT check cycle, compare the monitored task alive tick with the last check tick.
- If a task exceeds the configured stale threshold:
  - append one reset-log entry;
  - do not repeatedly write the same stuck task every cycle;
  - stop feeding the hardware watchdog or request reset according to existing policy.
- On normal boot, the log remains available through `wdt_get_last_reset_log()`.

## 6. Decoupling Rules

- `wdt` knows monitored task names but not Flash addresses.
- `app_params` stores bytes but does not interpret task health.
- Cloud upload of reset logs should be handled by `robot_monitor` or a later gateway diagnostics module, not by `wdt`.

