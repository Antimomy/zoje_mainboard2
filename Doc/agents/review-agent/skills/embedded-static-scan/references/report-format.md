# Report Format

Use this structure for the final scan report.

## Final Delivery Constraint

- The final human-facing report must be Chinese Markdown.
- The recommended final output filename is `embedded_static_scan_report.md` at project root.
- JSON and SARIF are optional supplementary outputs for CI and tooling, not replacements for the final Chinese Markdown report.

## 1. Scan Summary

Include:

- scanned paths
- excluded paths
- detected project type
- detected build system
- detected toolchain
- analyzer or analyzers used
- compile metadata quality
- total issue count
- issue counts by priority
- issue counts by category
- issue counts by module when practical

If confidence is materially reduced by missing flags, headers, or macros, say so in this section.

## 2. Full Issue List Sorted by Priority

List all issues. Do not truncate to top N unless the user explicitly asks.

Sort order:

1. priority: `P0`, `P1`, `P2`, `P3`
2. severity: `Critical`, `High`, `Medium`, `Low`
3. confidence: `High`, `Medium`, `Low`
4. file path
5. line number

For each issue include:

- priority and severity
- file and line
- rule id
- tool
- category
- summary
- risk
- recommendation
- confidence

Optional:

- module
- false-positive likelihood
- inferred-priority note
- fingerprint
- merged source rules or tools

If the issue is merged from multiple analyzers, keep one canonical entry and list the contributing tools and rule ids.

## 3. Remediation Guidance

Summarize:

- which issue groups should be fixed first
- which modules carry the most risk
- whether the pattern suggests structural problems
- whether more validation is needed through tests, sanitizer runs, static reconfiguration, or hardware-in-loop checks

## 4. Limitations and Confidence Notes

Always include limitations that affect trust in the results, such as:

- missing `compile_commands.json`
- unresolved include paths
- unresolved macros
- excluded directories
- vendor-specific syntax limitations
- fallback source-only analysis

## Machine-readable outputs

### JSON

Use a stable object shape where practical:

```json
{
  "scan": {
    "project_type": "rtos",
    "toolchain": ["gcc-arm-none-eabi"],
    "analyzers": ["cppcheck", "clang-tidy"],
    "format_version": 1
  },
  "remediation_guidance": [
    "Fix high-priority memory-safety issues first"
  ],
  "limitations": [
    "No compile_commands.json was available"
  ],
  "issues": []
}
```

If you plan to render Markdown from JSON with the bundled renderer, prefer storing:

- `scan` as a structured object rather than preformatted text
- `remediation_guidance` as a list of bullet-ready strings
- `limitations` as a list of bullet-ready strings
- `issues` using the normalized schema from this skill

The renderer can localize headings and common enums, but it does not machine-translate arbitrary issue prose. For final delivery, keep issue summaries, risk text, and recommendations in Chinese before rendering.

### SARIF

Prefer SARIF 2.1.0 structure when integration matters.

At minimum preserve:

- rule id
- level
- message
- file and line
- tool driver name
- fingerprints when available

## Example issue entry

```md
### P0

1. [Critical] src/driver/uart.c:128
   Rule: CWE-787
   Tool: cppcheck
   Category: Buffer Overflow
   Summary: transmit buffer write does not verify remaining capacity
   Risk: may corrupt adjacent memory and cause reset or undefined behavior
   Recommendation: validate requested length before copy and clamp to buffer size
   Confidence: High
```

## Renderer behavior

The bundled renderer at `scripts/render_report.py` should:

- render scan summary fields in a stable order instead of dumping a raw Python dictionary
- render count maps such as priority, category, and module counts as readable bullet lists
- render issue groups under `P0` through `P3` headings
- include optional fields such as `module`, `false_positive_likelihood`, `sources`, `fingerprint`, and suppression notes when present
- render optional top-level `remediation_guidance` and `limitations` sections when they exist
- support localized Markdown headings via `--lang en` or `--lang zh`
- default to Chinese Markdown output (`--lang zh`) for final-delivery workflows
- default to `utf-8-sig` for Chinese Markdown on Windows-friendly workflows unless overridden with `--encoding`

Example final Chinese Markdown render:

```bash
python scripts/render_report.py normalized.json --format markdown --output embedded_static_scan_report.md
```
