# CLAUDE.md — Hardware Directory Guide

This file defines the schematic management workflow for agents working in this directory.

## Skills

- `skills/schematic-parser/` — Parses Altium Designer Smart PDF exports to extract components and nets. Read `skills/schematic-parser/SKILL.md` for usage. Invoke via `python skills/schematic-parser/scripts/parse_pdf.py <pdf-path>`.

## Directory Structure

```
Doc/2.hardware/
├── CLAUDE.md              # This file
├── project_sch/           # Schematic PDFs organized by version
│   └── v1.0/
│       └── *.pdf
├── parser_output/         # /schematic-parser results, mirrored version layout
│   └── v1.0/
└── version_change/        # Per-version visualization + inter-version diffs
    ├── v1.0/
    │   └── schematic_visualization.md  # Board architecture & MCU pin map
    └── v1.0-to-v1.1.md    # Diff naming: <old>-to-<new>.md
```

## Entry Point

When routed here from the root CLAUDE.md, first scan `project_sch/` for all version folders. Compare against `parser_output/` to determine if a new version needs parsing, then proceed to the appropriate section below.

## Parsing a New Schematic Version

When a version folder exists in `project_sch/` (e.g., `v1.1/`) but is missing from `parser_output/`:

1. Invoke `/schematic-parser` on the PDF.
2. Write results to `parser_output/<version>/`.
3. Output must include:
   - Component list (part number, package, reference designator)
   - Netlist / connectivity (pin-to-pin connections)
   - Functional block breakdown (power, MCU, comms, sensors, etc.)
   - Key signal path descriptions

## Schematic Visualization (Required After Parsing)

After parsing a new schematic version, **automatically** generate a `schematic_visualization.md` file in `version_change/<version>/`. This document provides a human-readable summary of the entire board architecture, focused on the main control chip's peripheral pin assignments.

### Required Sections (in order)

1. **Header**: Board name, version, main MCU part number, and other key ICs.
2. **System Block Diagram**: ASCII art showing power flow, MCU, peripherals, external connectors, and level-shifter/interconnect topology.
3. **MCU Pin Assignment Table**: For every used pin, list the pin number, net name, connected components, and function. Group by category:
   - Power pins (VDD, VSS)
   - Clock & reset (HSE, NRST, button inputs)
   - Debug interface (SWD)
   - Each UART / communication peripheral
   - GPIO — control & status
   - Unconnected pins (list all)
4. **Peripheral IC Summary**: Table of every U-series IC with part number, package, and function.
5. **Power Tree**: ASCII tree from power input through each DC-DC/LDO stage to each voltage rail and its consumers.
6. **Key Module Connections**: For complex modules (e.g., 4G modem), list its interface pins and what they connect to.
7. **Connectivity Summary Table**: One table listing each interface, the MCU peripheral, MCU pins, external destination, and voltage level.
8. **Pin Usage Statistics**: Count and percentage of power, UART, SWD, GPIO, clock, reset, unconnected — total used vs. total pins.

### Writing Guidelines

- Use **net names** exactly as they appear in the parsed netlist (Section 3 of `schematic_data.txt`).
- Trace each signal through intermediate components (level shifters, transistors, protection devices) and describe the full path.
- Include component values (resistance, capacitance) where relevant for understanding the circuit.
- Keep ASCII diagrams compact but readable — prefer `│ ├ └ ─ ← ↔ ►` characters.
- Pin numbers must match the parsed data; never guess or infer from datasheets.
- Do not copy-paste raw netlist data; synthesize and group logically.
- Reference `version_change/v1.0/schematic_visualization.md` as the format template.

### When to Generate

- After every successful `schematic-parser` run that produces a new `parser_output/<version>/`.
- Also after re-parsing an existing version if the PDF was updated.
- If the file already exists, overwrite it with the updated analysis.

## Version Diffing

If a prior parsed version exists, diff them **after** parsing the new version:

### What to compare (substantive changes):
- Added / removed / replaced components (different part numbers, parameters)
- Topology changes (connectivity differs)
- Functional blocks added or removed
- Power / ground net changes
- Key signal pin remapping

### What to ignore (non-substantive):
- Pure reference designator renumbering (same component, different label)
- PDF formatting, fonts, annotations — anything not in the circuit itself
- Document metadata (version strings, dates, title blocks)

### Output
Write `version_change/<old>-to-<new>.md` with:
- **Version info**: old → new, PDF filenames
- **Summary**: one paragraph
- **Detailed changes**: grouped by functional block, each item noting the nature of the change
- **Firmware impact**: how the change may affect existing software

## Version Naming Convention

- Folders: `v<major>.<minor>` (e.g., `v1.0`, `v2.1`)
- `parser_output/` and `version_change/` mirror this structure

## Notes

- For large PDFs, prioritize component and net extraction; ignore visual rendering details.
- If a PDF is a scanned image (not vector), flag it in the output and fall back to a human-readable summary.
- Write all output files in English; keep technical terms untranslated.
