# CI Modes

Use this reference when the user wants repeatable scanning behavior in local workflows or CI.

## Supported modes

### Local full scan

Use when:

- a developer wants an engineering review of the whole repository
- establishing a baseline
- validating scope and configuration

Behavior:

- scan all in-scope code for one chosen target profile
- emit Markdown for review
- optionally emit JSON and SARIF

### Incremental scan

Use when:

- reviewing a pull request
- checking only changed files or impacted modules
- preventing new high-priority issues from entering the codebase

Behavior:

- determine changed files from VCS or an explicit file list
- restrict analysis or report filtering to changed areas where practical
- compare against baseline if available

### Baseline scan

Use when:

- the repository already has many historical findings
- the team wants gradual adoption without blocking immediately

Behavior:

- scan the full repository
- store a machine-readable baseline
- separate existing findings from newly introduced findings in future runs

### CI gate

Use when:

- the team is ready to enforce quality thresholds

Recommended initial gate:

- fail on newly introduced `P0`
- fail on newly introduced `P1`
- warn but do not fail on existing baseline findings

Avoid failing immediately on total historical issue count unless the repository is already clean enough.

## Recommended rollout

1. Run a full baseline and review signal quality
2. Tune scope, suppressions, and priority mapping
3. Enable incremental scans in pull requests
4. Gate only on new `P0` and `P1`
5. Periodically refresh baseline and review tuning drift

## Output expectations

For automation, prefer:

- Markdown for human-readable summaries
- JSON for baseline comparison and downstream processing
- SARIF for code-hosting and security-platform ingestion
