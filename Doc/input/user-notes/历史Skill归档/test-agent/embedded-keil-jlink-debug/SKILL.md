---
name: embedded-keil-jlink-debug
description: Automate embedded firmware build, flash, and RTT log monitoring for Keil uVision projects with SEGGER J-Link. Use when working on MCU projects that need repeatable CLI debugging flow: discover .uvprojx, validate CLAUDE.md or AGENT.md toolchain settings, run Keil build/download, and open RTT Viewer or RTT Logger.
---

# Embedded Keil Jlink Debug

## Overview

Use this skill to run a deterministic Keil + J-Link debug loop from the workspace root:

1. Discover the Keil project (`*.uvprojx`).
2. Check `CLAUDE.md` or `AGENT.md` for required toolchain fields.
3. Build with Keil CLI and inspect log outputs.
4. Download to target via Keil CLI.
5. View or capture RTT logs via SEGGER tools.

Run `scripts/check_context.ps1` before running the main flow.

## Required Context Contract

Store toolchain and board settings in `CLAUDE.md` or `AGENT.md` using key-value lines.

Required keys:
- `KEIL_UV4`
- `SEGGER_DIR`
- `TARGET_DEVICE`

Recommended keys:
- `SEGGER_RTT_VIEWER`
- `UVPROJX`
- `UV_TARGET`
- `JLINK_IF`
- `JLINK_SPEED`
- `RTT_CHANNEL`
- `JLINK_SN`
- `RTT_DEFAULT_SEC`

Use the template in `references/context-template.md`.

If required keys are missing, stop and ask the user to add the template block first.

## Workflow

### 1) Validate Project Context

Run:

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/check_context.ps1 -Workspace (Get-Location)
```

If the script reports missing keys, request the user to update `CLAUDE.md` or `AGENT.md` exactly with the template format.

### 2) Build / Flash / RTT

Run:

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/embedded_flow.ps1 -Workspace (Get-Location) -Mode build-flash-rtt-viewer
```

Use `-DryRun` to print commands without executing build/flash/RTT tools.

Modes:
- `build`
- `build-flash`
- `build-flash-rtt-viewer`
- `build-flash-rtt-logger`
- `rtt-viewer`
- `rtt-logger`

The script writes logs to `.codex-embedded/` under workspace root.

Timed RTT capture options:
- `-RttDurationSec <seconds>`: Explicit capture duration from user.
- `-DebugGoal "<goal>"`: Auto-estimate duration when explicit seconds are not given.
- `RTT_DEFAULT_SEC=<seconds>` in `CLAUDE.md`/`AGENT.md`: Project default capture duration.

Example (explicit 90 seconds):

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/embedded_flow.ps1 -Workspace (Get-Location) -Mode build-flash-rtt-logger -RttDurationSec 90
```

Example (auto-estimate from goal):

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/embedded_flow.ps1 -Workspace (Get-Location) -Mode build-flash-rtt-logger -DebugGoal "network registration"
```

## Operational Rules

- Prefer `-j0` for quiet non-GUI Keil invocation.
- Treat Keil error level `0` and `1` as build success (`1` means warnings only).
- If build fails, do not flash.
- If flash fails, do not start RTT.
- Use `JLinkRTTLogger.exe` for automation-friendly log files; use `JLinkRTTViewer.exe` for interactive windowed viewing.
- Never run RTT logging without a stop condition.
- Prefer explicit `-RttDurationSec` from user; otherwise estimate duration from `-DebugGoal` and stop automatically.

## Resources

- `scripts/check_context.ps1`: Discover project file and validate required context fields.
- `scripts/embedded_flow.ps1`: Execute build, flash, and RTT monitoring flow.
- `references/context-template.md`: Copy-paste template for `CLAUDE.md` / `AGENT.md`.
- `references/command-notes.md`: Command notes and source-backed options.
