#!/usr/bin/env python3
"""Normalize static-analysis findings into a common priority-sorted schema."""

from __future__ import annotations

import json
import sys
from pathlib import Path


PRIORITY_ORDER = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
SEVERITY_ORDER = {"Critical": 0, "High": 1, "Medium": 2, "Low": 3}
CONFIDENCE_ORDER = {"High": 0, "Medium": 1, "Low": 2}

CATEGORY_DEFAULT_PRIORITY = {
    "Buffer Overflow": "P0",
    "Out Of Bounds Write": "P0",
    "Race Condition": "P0",
    "Undefined Behavior": "P0",
    "Uninitialized Variable": "P1",
    "Integer Overflow": "P1",
    "Unchecked Return Value": "P1",
    "Suspicious Cast": "P2",
    "Dead Code": "P3",
    "Style": "P3",
}


def normalize_issue(raw: dict) -> dict:
    category = raw.get("category", "Uncategorized")
    priority = raw.get("priority") or CATEGORY_DEFAULT_PRIORITY.get(category, "P2")
    return {
        "priority": priority,
        "severity": raw.get("severity", "Medium"),
        "confidence": raw.get("confidence", "Medium"),
        "file": raw.get("file", ""),
        "line": int(raw.get("line", 0) or 0),
        "rule_id": raw.get("rule_id", raw.get("rule", "UNKNOWN")),
        "tool": raw.get("tool", "unknown"),
        "category": category,
        "module": raw.get("module", ""),
        "summary": raw.get("summary", raw.get("message", "")),
        "risk": raw.get("risk", ""),
        "recommendation": raw.get("recommendation", ""),
        "false_positive_likelihood": raw.get("false_positive_likelihood", ""),
        "fingerprint": raw.get("fingerprint", ""),
        "sources": raw.get("sources", []),
        "suppressed": bool(raw.get("suppressed", False)),
        "suppression_reason": raw.get("suppression_reason", ""),
        "priority_inferred": "priority" not in raw,
    }


def sort_key(issue: dict) -> tuple:
    return (
        PRIORITY_ORDER.get(issue["priority"], 9),
        SEVERITY_ORDER.get(issue["severity"], 9),
        CONFIDENCE_ORDER.get(issue["confidence"], 9),
        issue["file"],
        issue["line"],
    )


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: normalize_report.py <input.json>", file=sys.stderr)
        return 2

    input_path = Path(sys.argv[1])
    data = json.loads(input_path.read_text(encoding="utf-8"))

    if isinstance(data, dict) and "issues" in data:
        raw_issues = data["issues"]
    elif isinstance(data, list):
        raw_issues = data
    else:
        print("input must be a list of issues or an object with an 'issues' field", file=sys.stderr)
        return 2

    issues = [normalize_issue(item) for item in raw_issues]
    issues.sort(key=sort_key)

    json.dump({"issues": issues, "total": len(issues)}, sys.stdout, indent=2)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
