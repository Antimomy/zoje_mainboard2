---
name: schematic-parser
description: >
  Parse Altium Designer PCB schematic PDFs to extract components (designator, pins, comment/value)
  and nets (name, connected pins), producing JSON and LLM-readable TXT output.
  TRIGGER when the user provides an Altium/AD/Protel schematic PDF, asks to "extract components",
  "parse schematic", "get all devices and connections", "BOM from PDF", "schematic to JSON",
  "PCB schematic analysis", or mentions PDF bookmarks with Components/Nets structure.
  Also trigger when user mentions 原理图, schDoc, or Smart PDF export analysis.
---

# Schematic PDF Parser

Parse Altium Designer Smart PDF exports to extract every component (with pins and
value/comment) and every net (with connected pins). Output is designed for LLM
consumption downstream.

## When to use

- User provides an Altium Designer Smart PDF (one generated with `File > Smart PDF`
  including Components and Nets bookmarks)
- User wants to know "what's connected to pin X" or "what net does this signal go to"
- User needs a structured BOM or netlist from a schematic PDF
- User wants to feed schematic data to another LLM for analysis or review

## Required dependencies

The script requires `PyPDF2`. If the user's project has no venv setup, create one
and install it:

```bash
python -m venv .venv
.venv/Scripts/pip install PyPDF2   # Windows
# or: .venv/bin/pip install PyPDF2  # macOS/Linux
```

## How to run

```bash
python parse_pdf.py <path-to-pdf> [--output-dir <dir>]
```

Defaults:
- `--output-dir` defaults to `./output/`
- Outputs: `<output-dir>/schematic_data.json` and `<output-dir>/schematic_data.txt`

## Output structure

### JSON (`schematic_data.json`)

```json
{
  "metadata": {
    "total_components": N,
    "total_nets": M,
    "r_count": N, "c_count": N, "u_count": N
  },
  "components": {
    "C1": {"pins": ["C1-1", "C1-2"], "comment": "100nF/50V/0603", "type": "R/C"},
    "U4": {"pins": ["U4-1", ...], "comment": "IC-GD32F303RET6", "type": "IC/Module"}
  },
  "nets": {
    "GND": {"pins": ["C4-1", "C5-1", ...]},
    "5V+":  {"pins": ["C10-2", ...]}
  }
}
```

### TXT (`schematic_data.txt`)

Four sections:
1. **Component table** — designator, type, pin count, comment
2. **Component pin details** — per-component pin listing
3. **Net connections** — per-net pin listing
4. **Pin-to-Net map** — every pin mapped to its connected net

## How it works

1. **Bookmark parsing** — reads the PDF outline tree (Components → pins, Nets → pins).
   This gives 100% accurate pin listings for every component, and 100% accurate
   pin-to-net mappings.

2. **Comment extraction** — reads the PDF raw text and matches each component
   designator to its value/comment by looking at adjacent text. This step is
   heuristic (Altium Designer PDF text layout is inconsistent) and may have
   occasional mismatches for components whose designators appear inside IC pin
   name definitions (e.g., "D2" matching inside "PD2/TIM2_ETI/...").

3. **Output generation** — combines bookmark-derived structural data with
   extracted comments.

## Known limitations

- Requires the PDF to have **Components** and **Nets** bookmarks (Smart PDF export
  with those options enabled)
- Comment extraction for some D-series diodes and Q-series transistors may be
  inaccurate if their designator text overlaps with MCU pin definition text blocks
- The PDF must be a single-page schematic print (multi-page untested)
- Encoded/garbled characters may appear for some Chinese text in the raw PDF stream

## What to tell the user after parsing

Summarize key statistics (component count, net count), highlight major ICs found
(U-series components with their part numbers), and note any components with empty
or suspicious comments. Remind the user that net/pin data is 100% accurate
(bookmark-derived) while comments are best-effort from text extraction.
