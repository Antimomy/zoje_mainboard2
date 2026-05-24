# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

**All CLAUDE.md files in this repo must be written in English.**

## Build System

- **IDE**: Keil MDK uVision 5 (`D:/Keil_v5/UV4/UV4.exe`)
- **Project**: `Workspace/User/Mainboard.uvprojx` (target: Mainboard)
- **Toolchain**: ARMCC V5.05 (ARM-ADS)
- **Device**: GD32F303CGT6 (Cortex-M4F, 1024KB Flash, 96KB SRAM)
- **Output**: `Workspace/User/output/Mainboard.bin` (fromelf post-build step)
- **Flash**: J-Link via Segger DLL, SWD interface

KEIL_UV4=D:/Keil_v5/UV4/UV4.exe
SEGGER_DIR=D:/SEGGER/JLink_V798f
SEGGER_RTT_VIEWER=D:/SEGGER/JLink_V798f/JLinkRTTViewer.exe
TARGET_DEVICE=GD32F303CC
UVPROJX=Workspace/User/Mainboard.uvprojx
UV_TARGET=Mainboard
JLINK_IF=swd
JLINK_SPEED=4000
RTT_CHANNEL=0
RTT_DEFAULT_SEC=90

## Git Workflow

- **After every code change, automatically commit** with a concise message describing the fix/feature and the reason.
- Message format: conventional commits (`feat:`, `fix:`, `refactor:`).
- Always include `Co-Authored-By: HarryWang` trailer.

## Code Style

All `.c` and `.h` files **must** follow `Doc/5.coding/Code style.md`. Key rules:

- **Doxygen comments** on every function (including `static`): `@brief`, `@param`, `@note`, `@author HarryWang`, `@date YYYY/MM/DD`. `@retval` for non-void.
- **Include order** (blank-line separated groups): own header → project headers (alpha) → middleware (FreeRTOS, lwIP) → standard libs (`<...>` alpha).
- **Section separators**: `/* ======== Name ======== */` matching the content order.
- **Naming**: `snake_case` functions with module prefix (`onenet_manager_init`), `UPPER_SNAKE_CASE` macros, `_t` suffix types.
- **4-space indentation**, function brace on new line, control-flow brace same line.
- **Unsigned constants** use `U`/`UL` suffix (e.g., `0U`, `10000U`).
- **Enum first value** explicitly `= 0`.

## Documentation

- Each module under `Workspace/Utilities/App/<module>/` must have a **README.md**.
- README sections: 概述, 目录结构/架构, API 参考 (table), 使用示例, 扩展指南, 依赖.
- Reference the OTA README (`ota/README.md`) and onenet README (`onenet/README.md`) as templates.

## Architecture

```
Workspace/
├── User/                          # Application entry + Keil project files
│   ├── main.c                     # bsp_init → tasks: wdt, eg800z, ntp, onenet
│   ├── Mainboard.uvprojx          # Keil project (source groups + include paths)
│   └── Mainboard.uvoptx           # Keil project options (debug, flash)
├── Firmware/                      # GD32F30x HAL (CMSIS + StdPeriph + DSP)
├── Middleware/                     # FreeRTOS + lwIP (with PPP)
├── Utilities/
│   ├── BSP/                       # Board support: bsp.c/h, tc_flash, tc_uart, SEGGER_RTT
│   ├── Drivers/eg800z/            # 4G modem driver (AT commands, PPP)
│   └── App/                       # Application modules
│       ├── common.h               # Task stack/priority definitions, shared macros
│       ├── onenet/                 # OneNET cloud communication (MQTT)
│       │   ├── mqtt/               # Pure MQTT protocol stack (zero platform deps)
│       │   ├── onenet_manager.*    # OneNET adapter (topics, commands, callbacks)
│       │   ├── onenet_register.*   # Device registration (lwIP netconn HTTP)
│       │   └── utils/              # cJSON, sha1, onenet_auth
│       ├── ota/                    # OTA firmware update
│       │   ├── ota.h/c             # Boot+App shared: metadata, flash ops, jump
│       │   ├── ota_http_download.* # App-side HTTP download to DOWNLOAD partition
│       │   └── utils/tiny_md5.*    # MD5 for firmware verification
│       ├── ntp/                    # NTP time sync
│       ├── wdt/                    # Watchdog task monitor
│       ├── app_params/            # Flash parameter storage (OneNET credentials)
│       └── ota/                    # (see above)
├── Doc/                            # Design docs, requirements, code style
│   ├── 2.hardware/                 # Schematics & hardware version tracking (see folder CLAUDE.md)
│   ├── 5.coding/                   # Code style + embedded build/flash skills (see folder CLAUDE.md)
│   └── ...
```

## Doc Routing

- **Hardware / schematic topics** → read `Doc/2.hardware/CLAUDE.md` first. Triggers: hardware, schematic, circuit, PCB, component, pinout, wiring, BOM, gerber, 硬件, 原理图, 电路图.
- **Build, flash, debug, or Keil topics** → read `Doc/5.coding/CLAUDE.md` first. Triggers: build, compile, flash, download, debug, RTT, J-Link, Keil, uVision.```