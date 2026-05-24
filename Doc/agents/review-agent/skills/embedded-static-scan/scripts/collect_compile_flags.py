#!/usr/bin/env python3
"""Collect compile flags from common embedded build metadata."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from xml.etree import ElementTree


INCLUDE_RE = re.compile(r"(?P<flag>-I\s*[^ \t\r\n]+)")
DEFINE_RE = re.compile(r"(?P<flag>-D\s*[^ \t\r\n]+)")
STD_RE = re.compile(r"(?P<flag>-(?:std|ansi)=[^ \t\r\n]+)")
TARGET_RE = re.compile(r"(?P<flag>--target=[^ \t\r\n]+|-mcpu=[^ \t\r\n]+|-march=[^ \t\r\n]+)")


def parse_text_flags(text: str) -> dict[str, list[str]]:
    return {
        "includes": [m.group("flag").replace(" ", "") for m in INCLUDE_RE.finditer(text)],
        "defines": [m.group("flag").replace(" ", "") for m in DEFINE_RE.finditer(text)],
        "standards": [m.group("flag") for m in STD_RE.finditer(text)],
        "targets": [m.group("flag") for m in TARGET_RE.finditer(text)],
    }


def parse_keil_project(path: Path) -> dict[str, list[str]]:
    text = path.read_text(encoding="utf-8", errors="ignore")
    return parse_text_flags(text)


def parse_iar_project(path: Path) -> dict[str, list[str]]:
    root = ElementTree.fromstring(path.read_text(encoding="utf-8", errors="ignore"))
    text = " ".join(node.text or "" for node in root.iter())
    return parse_text_flags(text)


def collect(root: Path) -> dict:
    findings = []
    for path in root.rglob("*"):
        if not path.is_file():
            continue
        name = path.name
        suffix = path.suffix.lower()
        parsed = None

        if name in {"Makefile", "CMakeCache.txt"} or suffix in {".mk", ".log", ".txt"}:
            parsed = parse_text_flags(path.read_text(encoding="utf-8", errors="ignore"))
        elif suffix in {".uvprojx", ".uvoptx"}:
            parsed = parse_keil_project(path)
        elif suffix in {".ewp", ".eww"}:
            parsed = parse_iar_project(path)

        if parsed and any(parsed.values()):
            findings.append(
                {
                    "file": str(path),
                    "includes": sorted(set(parsed["includes"])),
                    "defines": sorted(set(parsed["defines"])),
                    "standards": sorted(set(parsed["standards"])),
                    "targets": sorted(set(parsed["targets"])),
                }
            )

    return {"root": str(root), "sources": findings}


def main() -> int:
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd().resolve()
    json.dump(collect(root), sys.stdout, indent=2)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
