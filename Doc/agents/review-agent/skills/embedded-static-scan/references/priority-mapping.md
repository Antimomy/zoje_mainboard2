# Priority Mapping

Use this reference when mapping tool output or inferred defect categories to `P0` through `P3`.

## Priority intent

- `P0`: immediate triage required because the issue plausibly causes crash, corruption, undefined behavior, severe race, or severe safety or security impact
- `P1`: high-value near-term fix because the issue is likely to cause functional instability, incorrect behavior, or field failures
- `P2`: meaningful defect or code smell with plausible runtime effect, but not usually an immediate release blocker
- `P3`: low-risk convention, readability, or non-critical maintainability issue

## Default category mapping

### Usually `P0`

- buffer overflow or out-of-bounds write
- use-after-free or invalid lifetime use
- undefined behavior in critical path
- severe ISR or task race condition
- invalid pointer dereference in non-defensive path
- corrupted state transition in boot, safety, watchdog, or reset flow
- dangerous register write caused by invalid masking or shifting

### Usually `P1`

- uninitialized variable use
- unchecked return value in initialization, IO, memory, or control path
- suspicious integer overflow affecting sizes, counters, or timeouts
- truncation or sign-conversion issue that affects protocol, register, or buffer logic
- null dereference with partial guarding
- missing timeout handling or failed recovery branch
- stack-heavy allocation likely to exceed target constraints

### Usually `P2`

- duplicate condition or unreachable branch
- suspicious comparison or always-true or always-false expression
- inconsistent state-machine handling outside safety-critical paths
- non-obvious macro side effect with limited observed impact
- risky cast or aliasing pattern without clear failure path

### Usually `P3`

- naming or style issue
- comment mismatch
- dead code with no operational impact
- convention-only standards violation
- low-signal maintainability warning

## Escalation rules

Raise the priority when any of these are true:

- the issue is in boot, startup, reset, watchdog, fault, safety, or security paths
- the issue touches memory-mapped hardware access
- the issue can affect interrupt behavior or synchronization
- the issue appears in code executed at high frequency or system-wide
- the project is resource-constrained and the defect risks timing or stack failure

## De-escalation rules

Lower the priority only when there is strong evidence that:

- the code is generated or out of scope
- the finding is likely a parser artifact
- the path is diagnostic-only and non-operational
- the rule is convention-only and does not affect behavior

If de-escalated, note the reason in the report.

## Tool severity mapping hints

When a tool provides severities only, a practical default mapping is:

- `error` or `critical` -> start at `P0` or `P1` depending on category
- `warning` -> start at `P1` or `P2`
- `style`, `convention`, or `info` -> start at `P3`

Do not use tool severity alone. Always consider embedded context and category.
