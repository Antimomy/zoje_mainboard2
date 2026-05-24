# Context Template for CLAUDE.md / AGENT.md

Paste this block into workspace root `CLAUDE.md` or `AGENT.md`:

```text
KEIL_UV4=D:/Keil_v5/UV4/UV4.exe
SEGGER_DIR=D:/SEGGER/JLink_V798f
SEGGER_RTT_VIEWER=D:/SEGGER/JLink_V798f/JLinkRTTViewer.exe
TARGET_DEVICE=GD32F303CC
UVPROJX=User/PPPoE.uvprojx
UV_TARGET=PPPoE
JLINK_IF=swd
JLINK_SPEED=4000
RTT_CHANNEL=0
RTT_DEFAULT_SEC=90
# Optional if multiple probes are connected
# JLINK_SN=580000000
```

Rules:
- Use one `KEY=VALUE` per line.
- Use `/` or `\\` in paths; avoid relative paths for tool binaries.
- Keep keys in the workspace root document (not nested under headings only visible in another file).
