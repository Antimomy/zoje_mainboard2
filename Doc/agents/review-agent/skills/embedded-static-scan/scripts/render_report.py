#!/usr/bin/env python3
"""Render normalized findings as Markdown, JSON, or SARIF."""

from __future__ import annotations

import argparse
import json
from collections import Counter
from pathlib import Path
from typing import Any


PRIORITY_ORDER = ("P0", "P1", "P2", "P3")
SUMMARY_FIELDS = [
    (("scanned_paths",), "scanned_paths"),
    (("excluded_paths",), "excluded_paths"),
    (("supplemental_paths",), "supplemental_paths"),
    (("project_type", "detected_project_type"), "project_type"),
    (("build_system", "build_systems", "detected_build_system"), "build_system"),
    (("toolchain", "detected_toolchain"), "toolchain"),
    (("analyzers",), "analyzers"),
    (("compile_metadata_quality",), "compile_metadata_quality"),
    (("total_issue_count",), "total_issue_count"),
]
COUNT_FIELDS = {
    "priority_counts": ("priority_counts", "issue_counts_by_priority"),
    "category_counts": ("category_counts", "issue_counts_by_category", "top_category_counts"),
    "module_counts": ("module_counts", "issue_counts_by_module", "top_module_counts"),
}


LABELS = {
    "en": {
        "title": "Embedded Static Scan Report",
        "scan_summary": "Scan Summary",
        "issues": "Full Issue List Sorted by Priority",
        "remediation": "Remediation Guidance",
        "limitations": "Limitations and Confidence Notes",
        "no_issues": "No issues were reported.",
        "not_available": "N/A",
        "yes": "Yes",
        "no": "No",
        "scanned_paths": "Scanned paths",
        "excluded_paths": "Excluded paths",
        "supplemental_paths": "Supplemental paths",
        "project_type": "Detected project type",
        "build_system": "Detected build system",
        "toolchain": "Detected toolchain",
        "analyzers": "Analyzer or analyzers used",
        "compile_metadata_quality": "Compile metadata quality",
        "total_issue_count": "Total issue count",
        "priority_counts": "Issue counts by priority",
        "category_counts": "Issue counts by category",
        "module_counts": "Issue counts by module",
        "additional_scan_metadata": "Additional scan metadata",
        "rule_id": "Rule",
        "tool": "Tool",
        "category": "Category",
        "module": "Module",
        "summary": "Summary",
        "risk": "Risk",
        "recommendation": "Recommendation",
        "confidence": "Confidence",
        "false_positive_likelihood": "False-positive likelihood",
        "sources": "Sources",
        "fingerprint": "Fingerprint",
        "priority_inferred": "Priority note",
        "priority_inferred_value": "Priority was inferred from category and severity.",
        "suppressed": "Suppressed",
        "suppression_reason": "Suppression reason",
    },
    "zh": {
        "title": "\u5d4c\u5165\u5f0f\u9759\u6001\u626b\u63cf\u62a5\u544a",
        "scan_summary": "\u626b\u63cf\u6458\u8981",
        "issues": "\u6309\u4f18\u5148\u7ea7\u6392\u5e8f\u7684\u95ee\u9898\u6e05\u5355",
        "remediation": "\u4fee\u590d\u5efa\u8bae\u603b\u89c8",
        "limitations": "\u9650\u5236\u4e0e\u7f6e\u4fe1\u5ea6\u8bf4\u660e",
        "no_issues": "\u672a\u62a5\u544a\u4efb\u4f55\u95ee\u9898\u3002",
        "not_available": "\u65e0",
        "yes": "\u662f",
        "no": "\u5426",
        "scanned_paths": "\u626b\u63cf\u8303\u56f4",
        "excluded_paths": "\u6392\u9664\u8303\u56f4",
        "supplemental_paths": "\u9644\u52a0\u8bf4\u660e\u8def\u5f84",
        "project_type": "\u5de5\u7a0b\u7c7b\u578b",
        "build_system": "\u6784\u5efa\u7cfb\u7edf",
        "toolchain": "\u5de5\u5177\u94fe\u7ebf\u7d22",
        "analyzers": "\u4f7f\u7528\u5206\u6790\u5668",
        "compile_metadata_quality": "\u7f16\u8bd1\u5143\u6570\u636e\u8d28\u91cf",
        "total_issue_count": "\u95ee\u9898\u603b\u6570",
        "priority_counts": "\u4f18\u5148\u7ea7\u7edf\u8ba1",
        "category_counts": "\u6309\u95ee\u9898\u7c7b\u522b\u7edf\u8ba1",
        "module_counts": "\u6309\u6a21\u5757\u7edf\u8ba1",
        "additional_scan_metadata": "\u5176\u4ed6\u626b\u63cf\u5143\u6570\u636e",
        "rule_id": "\u89c4\u5219 ID",
        "tool": "\u5de5\u5177",
        "category": "\u95ee\u9898\u7c7b\u522b",
        "module": "\u6240\u5c5e\u6a21\u5757",
        "summary": "\u539f\u59cb\u544a\u8b66",
        "risk": "\u98ce\u9669\u8bf4\u660e",
        "recommendation": "\u4fee\u590d\u5efa\u8bae",
        "confidence": "\u7f6e\u4fe1\u5ea6",
        "false_positive_likelihood": "\u8bef\u62a5\u53ef\u80fd\u6027",
        "sources": "\u6765\u6e90",
        "fingerprint": "\u6307\u7eb9",
        "priority_inferred": "\u4f18\u5148\u7ea7\u8bf4\u660e",
        "priority_inferred_value": "\u8be5\u95ee\u9898\u7684\u4f18\u5148\u7ea7\u6839\u636e\u95ee\u9898\u7c7b\u522b\u548c\u4e25\u91cd\u5ea6\u63a8\u65ad\u751f\u6210\u3002",
        "suppressed": "\u5df2\u6291\u5236",
        "suppression_reason": "\u6291\u5236\u539f\u56e0",
    },
}

SEVERITY_LABELS = {
    "en": {"Critical": "Critical", "High": "High", "Medium": "Medium", "Low": "Low"},
    "zh": {"Critical": "\u4e25\u91cd", "High": "\u9ad8", "Medium": "\u4e2d", "Low": "\u4f4e"},
}
CONFIDENCE_LABELS = {
    "en": {"High": "High", "Medium": "Medium", "Low": "Low"},
    "zh": {"High": "\u9ad8", "Medium": "\u4e2d", "Low": "\u4f4e"},
}
BOOLEAN_LABELS = {
    "en": {True: "Yes", False: "No"},
    "zh": {True: "\u662f", False: "\u5426"},
}
CATEGORY_LABELS = {
    "zh": {
        "Dead Code": "\u6b7b\u4ee3\u7801/\u65e0\u6548\u4ee3\u7801",
        "Style": "\u98ce\u683c\u4e0e\u53ef\u7ef4\u62a4\u6027",
        "Out Of Bounds Access": "\u8d8a\u754c\u8bbf\u95ee",
        "Duplicate Condition": "\u91cd\u590d\u6761\u4ef6/\u6b7b\u5206\u652f",
        "Suspicious Assignment": "\u53ef\u7591\u8d4b\u503c",
        "Null Pointer Dereference": "\u7a7a\u6307\u9488\u89e3\u5f15\u7528",
        "Suspicious Comparison": "\u53ef\u7591\u6bd4\u8f83",
        "Format String Type Mismatch": "\u683c\u5f0f\u5316\u53c2\u6570\u7c7b\u578b\u4e0d\u5339\u914d",
        "Ineffective Assignment": "\u65e0\u6548\u8d4b\u503c",
        "Undefined Behavior": "\u672a\u5b9a\u4e49\u884c\u4e3a",
        "Uncategorized": "\u672a\u5206\u7c7b\u95ee\u9898",
    }
}


def _labels(lang: str) -> dict[str, str]:
    return LABELS[lang]


def _translate(mapping: dict[str, dict[str, str]], lang: str, value: Any) -> str:
    return mapping.get(lang, {}).get(str(value), str(value))


def _format_bool(value: bool, lang: str) -> str:
    return BOOLEAN_LABELS[lang][value]


def _format_value(value: Any, lang: str) -> str:
    if value is None:
        return _labels(lang)["not_available"]
    if isinstance(value, bool):
        return _format_bool(value, lang)
    if isinstance(value, dict):
        items = list(value.items())
        if all(isinstance(key, str) for key, _ in items):
            if all(key in PRIORITY_ORDER for key, _ in items):
                items.sort(key=lambda item: PRIORITY_ORDER.index(item[0]))
            else:
                items.sort(key=lambda item: str(item[0]))
        return ", ".join(f"{key}={_format_value(item, lang)}" for key, item in items)
    if isinstance(value, (list, tuple, set)):
        return ", ".join(_format_value(item, lang) for item in value)
    return str(value)


def _first_present(container: dict[str, Any], keys: tuple[str, ...]) -> Any | None:
    for key in keys:
        if key in container and container[key] not in (None, "", [], {}):
            return container[key]
    return None


def _localized_category(lang: str, value: str) -> str:
    return CATEGORY_LABELS.get(lang, {}).get(value, value)


def _sorted_count_items(value: dict[str, Any]) -> list[tuple[str, Any]]:
    items = list(value.items())
    if all(key in PRIORITY_ORDER for key, _ in items):
        return sorted(items, key=lambda item: PRIORITY_ORDER.index(item[0]))
    return sorted(items, key=lambda item: (-int(item[1]), str(item[0])))


def _append_count_block(lines: list[str], title: str, counts: dict[str, Any], lang: str) -> None:
    if not counts:
        return
    lines.append(title + ":")
    for key, value in _sorted_count_items(counts):
        label = _localized_category(lang, key)
        lines.append(f"- {label}: {_format_value(value, lang)}")
    lines.append("")


def _normalize_summary_counts(scan: dict[str, Any], issues: list[dict[str, Any]]) -> dict[str, dict[str, Any]]:
    priority_counts = _first_present(scan, COUNT_FIELDS["priority_counts"])
    category_counts = _first_present(scan, COUNT_FIELDS["category_counts"])
    module_counts = _first_present(scan, COUNT_FIELDS["module_counts"])

    if priority_counts is None:
        priority_counts = dict(Counter(issue.get("priority", "") for issue in issues if issue.get("priority")))
    if category_counts is None:
        category_counts = dict(Counter(issue.get("category", "") for issue in issues if issue.get("category")))
    if module_counts is None:
        module_counts = dict(Counter(issue.get("module", "") for issue in issues if issue.get("module")))

    return {
        "priority_counts": priority_counts,
        "category_counts": category_counts,
        "module_counts": module_counts,
    }


def _render_summary(lines: list[str], scan: dict[str, Any], issues: list[dict[str, Any]], lang: str) -> None:
    labels = _labels(lang)
    lines.append(f"## {labels['scan_summary']}")
    lines.append("")

    counts = _normalize_summary_counts(scan, issues)
    known_scan_keys = set()

    for keys, label_key in SUMMARY_FIELDS:
        value = _first_present(scan, keys)
        if value is None and label_key == "total_issue_count":
            value = len(issues)
        if value is None:
            continue
        known_scan_keys.update(keys)
        lines.append(f"- {labels[label_key]}: {_format_value(value, lang)}")

    if counts["priority_counts"]:
        lines.append(f"- {labels['priority_counts']}: {_format_value(counts['priority_counts'], lang)}")
    lines.append("")

    _append_count_block(lines, labels["category_counts"], counts["category_counts"], lang)
    _append_count_block(lines, labels["module_counts"], counts["module_counts"], lang)

    extra_keys = sorted(
        key
        for key in scan
        if key not in known_scan_keys
        and key not in COUNT_FIELDS["priority_counts"]
        and key not in COUNT_FIELDS["category_counts"]
        and key not in COUNT_FIELDS["module_counts"]
    )
    if extra_keys:
        lines.append(labels["additional_scan_metadata"] + ":")
        for key in extra_keys:
            pretty_key = key.replace("_", " ")
            lines.append(f"- {pretty_key}: {_format_value(scan[key], lang)}")
        lines.append("")


def _render_issue(lines: list[str], issue: dict[str, Any], index: int, lang: str) -> None:
    labels = _labels(lang)
    severity = _translate(SEVERITY_LABELS, lang, issue.get("severity", ""))
    category = _localized_category(lang, issue.get("category", ""))
    confidence = _translate(CONFIDENCE_LABELS, lang, issue.get("confidence", ""))
    file_path = issue.get("file", "")
    line_no = issue.get("line", 0)

    lines.append(f"{index}. [{severity}] {file_path}:{line_no}")
    lines.append(f"   {labels['rule_id']}: `{issue.get('rule_id', '')}`")
    lines.append(f"   {labels['tool']}: `{issue.get('tool', '')}`")
    lines.append(f"   {labels['category']}: `{category}`")
    if issue.get("module"):
        lines.append(f"   {labels['module']}: `{issue['module']}`")
    lines.append(f"   {labels['summary']}: {issue.get('summary', '')}")
    if issue.get("risk"):
        lines.append(f"   {labels['risk']}: {issue['risk']}")
    if issue.get("recommendation"):
        lines.append(f"   {labels['recommendation']}: {issue['recommendation']}")
    lines.append(f"   {labels['confidence']}: `{confidence}`")
    if issue.get("false_positive_likelihood"):
        fp_value = _translate(CONFIDENCE_LABELS, lang, issue["false_positive_likelihood"])
        lines.append(f"   {labels['false_positive_likelihood']}: `{fp_value}`")
    if issue.get("sources"):
        lines.append(f"   {labels['sources']}: {_format_value(issue['sources'], lang)}")
    if issue.get("fingerprint"):
        lines.append(f"   {labels['fingerprint']}: `{issue['fingerprint']}`")
    if issue.get("priority_inferred"):
        lines.append(f"   {labels['priority_inferred']}: {labels['priority_inferred_value']}")
    if issue.get("suppressed"):
        lines.append(f"   {labels['suppressed']}: `{_format_bool(True, lang)}`")
        if issue.get("suppression_reason"):
            lines.append(f"   {labels['suppression_reason']}: {issue['suppression_reason']}")
    lines.append("")


def _render_guidance_section(lines: list[str], title: str, value: Any) -> None:
    if not value:
        return
    lines.append(f"## {title}")
    lines.append("")
    if isinstance(value, str):
        lines.append(value)
        lines.append("")
        return
    if isinstance(value, dict):
        for key, item in value.items():
            lines.append(f"- {key}: {item}")
        lines.append("")
        return
    for item in value:
        lines.append(f"- {item}")
    lines.append("")


def render_markdown(data: dict, lang: str) -> str:
    labels = _labels(lang)
    lines = [f"# {labels['title']}", ""]

    scan = data.get("scan", {})
    issues = data.get("issues", [])

    _render_summary(lines, scan, issues, lang)

    lines.append(f"## {labels['issues']}")
    lines.append("")

    if not issues:
        lines.append(labels["no_issues"])
        lines.append("")
    else:
        current_priority = None
        for index, issue in enumerate(issues, start=1):
            if issue.get("priority") != current_priority:
                current_priority = issue.get("priority")
                lines.append(f"## {current_priority}")
                lines.append("")
            _render_issue(lines, issue, index, lang)

    _render_guidance_section(lines, labels["remediation"], data.get("remediation_guidance"))
    _render_guidance_section(
        lines,
        labels["limitations"],
        data.get("limitations") or data.get("limitations_and_confidence"),
    )

    return "\n".join(lines).rstrip() + "\n"


def render_sarif(data: dict) -> dict:
    results = []
    for issue in data.get("issues", []):
        results.append(
            {
                "ruleId": issue["rule_id"],
                "level": issue["severity"].lower(),
                "message": {"text": issue["summary"]},
                "locations": [
                    {
                        "physicalLocation": {
                            "artifactLocation": {"uri": issue["file"]},
                            "region": {"startLine": issue["line"]},
                        }
                    }
                ],
                "properties": {
                    "priority": issue["priority"],
                    "tool": issue["tool"],
                    "confidence": issue["confidence"],
                },
            }
        )
    return {
        "version": "2.1.0",
        "runs": [
            {
                "tool": {"driver": {"name": "embedded-static-scan"}},
                "results": results,
            }
        ],
    }


def _output_encoding(output_format: str, lang: str, explicit: str | None) -> str:
    if explicit:
        return explicit
    if output_format == "markdown" and lang == "zh":
        return "utf-8-sig"
    return "utf-8"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("input")
    parser.add_argument("--format", choices=["markdown", "json", "sarif"], required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument(
        "--lang",
        choices=["en", "zh"],
        default="zh",
        help="Output language for markdown labels. Defaults to zh.",
    )
    parser.add_argument(
        "--encoding",
        help="Output encoding. Defaults to utf-8, or utf-8-sig for zh markdown.",
    )
    args = parser.parse_args()

    data = json.loads(Path(args.input).read_text(encoding="utf-8-sig"))
    output_path = Path(args.output)
    encoding = _output_encoding(args.format, args.lang, args.encoding)

    if args.format == "markdown":
        output_path.write_text(render_markdown(data, args.lang), encoding=encoding)
    elif args.format == "json":
        output_path.write_text(json.dumps(data, indent=2, ensure_ascii=False), encoding=encoding)
    else:
        output_path.write_text(json.dumps(render_sarif(data), indent=2, ensure_ascii=False), encoding=encoding)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
