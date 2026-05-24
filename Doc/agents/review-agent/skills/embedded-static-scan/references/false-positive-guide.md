# False Positive Guide

Use this reference when deciding whether to suppress, down-rank, or keep findings.

## Default rule

Prefer keeping uncertain findings with reduced confidence over deleting them.

## Common embedded noise sources

### Startup and low-level boot code

Patterns:

- intentional forever loops
- partial initialization before data and bss setup
- direct vector-table layout
- compiler or linker attributes

Guidance:

- do not apply normal application-code assumptions blindly
- keep only findings that still indicate clear safety or correctness risk

### Vendor SDK and generated code

Patterns:

- unconventional macros
- register overlays
- generated enum or config tables
- naming or style violations with no local ownership

Guidance:

- exclude by default if unmodified
- if modified by the project team, label clearly as vendor-derived or generated

### Register access macros

Patterns:

- macros that expand to volatile dereferences
- write-only or read-clear status registers
- bitfield-like access wrappers

Guidance:

- be careful with duplicate evaluation warnings
- treat side-effect hazards seriously when the same macro is used more than once in a single expression

### Intentional forever loops

Patterns:

- idle loop
- scheduler loop
- fault trap loop
- watchdog recovery hold loop

Guidance:

- do not report as dead code or infinite loop defect by default
- keep findings only if the loop misses a required hardware or safety action

### Compiler extensions

Patterns:

- section attributes
- packed or aligned attributes
- inline assembly
- target intrinsics

Guidance:

- avoid escalating syntax-driven noise
- keep warnings about alignment, aliasing, or data layout if they still indicate real runtime risk

## Confidence labels

Use these labels consistently:

- `High`: strong evidence of a real defect
- `Medium`: plausible defect, but some target or macro context may affect the conclusion
- `Low`: likely tool noise or context-sensitive finding that needs manual review

## Suppression behavior

Only suppress when at least one is true:

- the file is explicitly out of scope
- the code is generated and unowned
- the warning is clearly caused by unsupported syntax rather than semantics
- the pattern is known-good and documented in the project context

When suppressing, note that suppression in the summary if it materially changes counts.
