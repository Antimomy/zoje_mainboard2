# CLAUDE.md — Software Architecture Directory Guide

This file defines the architecture documentation workflow. It captures lessons learned from creating `software architecture.md` for the VFD gateway project and serves as a template for future projects.

## Purpose of the Architecture Document

`software architecture.md` is a **module-level design document**, not a code description. Its purpose is:

1. **Define the folder architecture** — where each module lives, what it owns, and how modules interact
2. **Document data contracts** — what data flows between modules, in what format, under what conditions
3. **Capture business rules** — polling sequences, reporting thresholds, protocol mappings extracted from reference projects
4. **Plan flash/parameter layouts** — what is persisted, why, and how it survives power loss

The document should be sufficient for a developer to implement any module without reading the reference code.

## Document Structure

```
1. System Overview
   - One paragraph: what the device does, what it connects to

2. Hardware Platform
   - Pin assignment table (from schematic visualization)
   - All used peripherals with signal paths
   - Flash layout diagram

3. Architecture Flow Design ← CORE SECTION
   - Design principles (decoupling rules)
   - Folder tree with every module listed
   - Layer diagram showing module interactions
   - Key interfaces between layers (what data crosses boundaries)

4. Cloud Protocol (OneNET or equivalent)
   - Topic definitions
   - Complete uplink data catalog with trigger conditions
   - Complete downlink command catalog with payload fields
   - JSON format for data upload

5. Downstream Device Protocol (Modbus or equivalent)
   - Physical layer settings
   - Complete register map table (address, name, type, deadband, description)
   - Polling sequence flowchart
   - Reporting trigger condition summary table

6. Flash Parameter Planning
   - Slot layout diagram
   - Each slot: field names, sizes, purpose, source (which old project module)
   - JSON/config format examples

7. Key Design Decisions
   - Why certain modules are placed where they are
   - Why certain decoupling choices were made
```

## How to Create This Document

### Step 1: Analyze the Reference Project

Before writing anything, thoroughly read the old project's source code. Focus on extracting:

- **Data flow**: trace one data point from hardware → driver → processing → cloud
- **Reporting conditions**: find every `if` that gates an upload; understand the timing
- **Protocol details**: register addresses, function codes, CRC variants, timing constants
- **Flash storage**: find every address macro; understand what's stored and why
- **Configuration tables**: device JSON, monitoring point arrays, compile-time constants

Write notes, not code. Record business rules in plain language.

### Step 2: Design the Folder Architecture

This is the most important step. The folder structure IS the design. Rules:

1. **Drivers/ owns hardware objects** — each driver encapsulates a physical device (4G module, VFD, sensor). It exposes a data API (read/write/get_status) and hides protocol details (AT commands, Modbus frames, CRC).

2. **App/ owns business logic** — application tasks that consume driver data and produce cloud messages. App modules never touch hardware registers or UART buffers directly.

3. **Separation of collection and reporting** — the task that reads sensor data should NOT know about MQTT topics or JSON format. The task that uploads data should NOT know where the data came from. A thin mapping layer (e.g., `data_point.c/h`) bridges the two.

4. **Each module has a single responsibility** — if a module does two unrelated things, split it.

Validate the design by asking: "If I swap the 4G module for Ethernet, how many files change?" The answer should be: only files in `Drivers/`.

### Step 3: Document Data Contracts

For each module boundary, describe:
- What data is passed (structure, not function signature)
- When it is passed (polling cycle, event, timer)
- What format (JSON, binary struct, typed value)

### Step 4: Extract Business Rules

From the reference project, extract every rule that affects behavior:

- "Heartbeat every 60 seconds, but only when send queue is idle"
- "RSSI is reported with heartbeat, but only when value changed"
- "Register 0x5001 has deadband 20, skipped every 20 poll cycles"
- "First upload after connect reports ALL points regardless of deadband"

These rules are the value of the document. Without them, the developer must reverse-engineer the reference code.

### Step 5: Plan Flash Layout

List every piece of data that survives power loss:
- Device credentials (from registration)
- Device configuration (Modbus station, baudrate, etc.)
- Monitoring point configuration (register map, deadbands)
- Operational logs (watchdog resets, disconnect reasons)
- Factory test results

For each, specify: slot/page assignment, data format, write trigger, read timing.

## What to Avoid

- **Do not describe function names or code structure** from the old project — the new project will have different code
- **Do not describe API signatures** — this is a design document, not a header file
- **Do not include implementation details** like buffer sizes, mutex timeout values, or task stack sizes unless they encode a business rule
- **Do not describe disabled/legacy features** unless they inform the current design
- **Do not reference old project file paths** — the new project has a different folder structure

## What to Keep from Old Projects

- **Register maps and protocol constants** — these are hardware facts, not code
- **Reporting catalogs** — what data goes to the cloud, under what conditions
- **Timing parameters that encode business logic** — heartbeat interval, poll cycle time, reconnect backoff
- **Flash parameter formats** — what is stored and why
- **JSON structures for cloud communication** — topic formats, payload schemas

## Lessons Learned

1. **The first version will be wrong.** The VFD gateway document took 3 major rewrites: first was a code catalog (wrong), second was a data flow description (closer), third was a module design (correct). Start by understanding what NOT to write.

2. **Folder architecture forces design decisions.** Once you decide that `vfd/` goes in `Drivers/` and `data_collect/` goes in `App/`, you have committed to an interface between them. The document should describe that interface.

3. **Hardware documents are inputs, not outputs.** The schematic visualization (`Doc/2.hardware/version_change/v1.0/schematic_visualization.md`) provides the pin table. The architecture document references it, not duplicates it.

4. **Business rules are the hardest to extract.** They are scattered across the old code in `if` statements, timer constants, and configuration arrays. Finding and documenting them all is the bulk of the work.

5. **Write for a developer who has never seen the old project.** They should be able to implement any module from this document alone.

## ModulePlan Document Rules

`Doc/3.architecture/ModulePlan` is used for module-level implementation plans after the top-level architecture is defined. These documents are review gates: they describe what should be built, but they do not mean code may be written until a human has reviewed them.

### File Naming

Keep `ModulePlan` as a flat directory. Do not create recursive subdirectories for module plans.

Because Windows file names cannot contain `/` or `\`, encode the target source relative path with dots:

| Target source module | ModulePlan file name |
|---|---|
| `App/app_params/app_params.md` | `App.app_params.app_params.md` |
| `App/data_collect/data_collect.md` | `App.data_collect.data_collect.md` |
| `Drivers/vfd/vfd.md` | `Drivers.vfd.vfd.md` |
| `Drivers/button/button.md` | `Drivers.button.button.md` |

The file name should correspond to the planned module's relative path, not to a broad category. Avoid names such as `vfd.md` or `board_io.md` when the target module path is more specific.

### Review Gate

Every ModulePlan document must start with:

```markdown
- [ ] Human reviewed
```

Only after a human changes or confirms this checkbox should the implementation plan be executed. Do not silently treat an unreviewed plan as approved.

### Required Content

Each ModulePlan document should include:

1. **Purpose**: why the module exists and what old-project behavior it ports.
2. **Scope**: explicit in-scope and out-of-scope responsibilities.
3. **Files**: planned files under `Workspace/Utilities/...`.
4. **Lower interfaces used**: what this module depends on from lower layers.
5. **Upper interfaces provided**: what this module exposes upward.
6. **Runtime flow or state model**: task flow, queue flow, or state transitions when relevant.
7. **Decoupling rules**: what this module must not know or own.

Interface sections should be concrete enough for implementation, but still design-level. Function signatures are acceptable in ModulePlan documents when they define the planned contract. This is different from the top-level `software architecture.md`, which should stay more architectural.

### Layering Rules

- `Drivers/` modules own physical devices or low-level external interfaces. Examples: `Drivers/vfd`, `Drivers/eg800z`, `Drivers/button`.
- `App/` modules own business logic, scheduling, cloud command semantics, reporting decisions, and persistent parameter interpretation.
- `BSP/` remains board and MCU support. Do not introduce broad "board_io" catch-all plans unless the actual source module is intended to live in BSP.
- If only a factory-test button is needed, plan it as `Drivers/button`, not `BSP/board_io`.
- LED handling should be planned as a separate module only when the product needs explicit LED behavior. Do not mix LED, reset, and button behavior into one convenience module.

### Reference Project Comparison

When finding missing modules, compare old and new projects by behavior, not by folder names. Mark a feature as already covered if the new project has an equivalent module with the same responsibility, even if the implementation is different.

For this VFD gateway, the known comparison conclusions are:

- Existing in the new project: `Drivers/eg800z`, `App/onenet`, `App/onenet/mqtt`, `App/onenet/onenet_data_report`, `App/ota`, `App/ntp`, `App/wdt`, `App/app_params` base storage.
- Missing or needing design before implementation: `Drivers/vfd`, `App/data_collect`, `App/app_params` slot extensions, OneNET command dispatch decoupling, VFD data-report metric extension, `Drivers/button`, factory test flow, and WDT reset-log persistence.

### Naming and Responsibility Lessons

- Do not use a name that implies a broader responsibility than the module should own. The rejected `board_io` name mixed button, LED, and reset concerns; `button` is narrower and clearer.
- Keep cloud parsing separate from device communication. OneNET command handling may enqueue a VFD write request, but it must not build Modbus frames.
- Keep collection separate from reporting. `data_collect` decides when a value should report; `onenet_data_report` decides how to package it for OneNET.
- Keep register addresses in the driver-side VFD register table; keep Stream IDs in the data-point or report mapping layer.
