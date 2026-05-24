# Command Notes

## Keil uVision CLI

Typical build:

```powershell
D:/Keil_v5/UV4/UV4.exe -j0 -b User/PPPoE.uvprojx -tPPPoE -o .codex-embedded/build.log
```

Typical flash download:

```powershell
D:/Keil_v5/UV4/UV4.exe -j0 -f User/PPPoE.uvprojx -tPPPoE -o .codex-embedded/flash.log
```

Build HTML log commonly appears at:

```text
User/Objects/PPPoE.build_log.htm
```

## SEGGER RTT

Interactive viewer:

```powershell
D:/SEGGER/JLink_V798f/JLinkRTTViewer.exe --autoconnect --connection usb --device GD32F303CC --interface swd --speed 4000
```

File logger:

```powershell
D:/SEGGER/JLink_V798f/JLinkRTTLogger.exe -Device GD32F303CC -If SWD -Speed 4000 -RTTChannel 0 .codex-embedded/rtt.log
```

Use RTT Logger when the workflow needs deterministic text-file capture.

Timed capture with the skill script:

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/embedded_flow.ps1 -Workspace (Get-Location) -Mode build-flash-rtt-logger -RttDurationSec 90
```

Auto-estimate capture time from goal text:

```powershell
powershell -ExecutionPolicy Bypass -File C:/Users/HarryWang/.codex/skills/embedded-keil-jlink-debug/scripts/embedded_flow.ps1 -Workspace (Get-Location) -Mode build-flash-rtt-logger -DebugGoal "network registration"
```
