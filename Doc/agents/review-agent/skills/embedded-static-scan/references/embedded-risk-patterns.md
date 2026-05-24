# Embedded Risk Patterns

Use this reference when interpreting findings in embedded contexts.

## High-signal categories

### Concurrency and interrupt interaction

Watch for:

- shared variables used by ISR and non-ISR code without atomic protection
- read-modify-write sequences on shared state
- multi-byte variables accessed from different contexts without protection
- flags that rely on `volatile` but still lack synchronization

Typical impact:

- stale reads
- torn values
- lost events
- state corruption

### Memory safety

Watch for:

- unchecked buffer writes
- pointer arithmetic around peripheral buffers
- out-of-bounds access
- invalid use of stack-based temporary buffers
- use-after-scope patterns via stored pointers

Typical impact:

- corrupted state
- unexpected resets
- silent data corruption

### Integer and bitwise safety

Watch for:

- signed and unsigned mixing
- truncation on register or protocol field packing
- overflow in timeout, counter, or tick math
- left shifts on signed values
- shifts larger than type width

Typical impact:

- incorrect protocol behavior
- bad timeout logic
- invalid register configuration

### Initialization and control flow

Watch for:

- partial initialization on one branch
- default cases that hide illegal states
- missing error handling after initialization failures
- watchdog or reset paths that assume impossible states

Typical impact:

- nondeterministic behavior
- lockups
- broken recovery paths

### Hardware access semantics

Watch for:

- missing `volatile` on memory-mapped registers or shared flags
- overuse of `volatile` as a substitute for synchronization
- macros with side effects used multiple times in expressions
- alignment-sensitive casts
- aliasing assumptions in register overlays

Typical impact:

- incorrect hardware interaction
- undefined behavior
- unstable behavior across compiler settings

### Resource constraints

Watch for:

- large stack allocations
- recursion in firmware paths
- unchecked dynamic allocation
- excessive copying in tight memory environments

Typical impact:

- stack overflow
- fragmentation
- timing instability

## Priority hints

Use these only as guidance, not as rigid rules.

- probable memory corruption or severe race: usually `P0`
- uninitialized use, dangerous arithmetic, unchecked failure in critical path: usually `P1`
- suspicious but not clearly failing logic: usually `P2`
- style-only or convention-only issues: usually `P3`

Always account for system role. A medium defect in a boot path, safety path, or watchdog path may deserve higher priority than the same defect in a diagnostic helper.
