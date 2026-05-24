#!/usr/bin/env python3
"""Detect common embedded project characteristics from a repository tree."""

from __future__ import annotations

import json
import sys
from pathlib import Path


BUILD_MARKERS = {
    "compile_commands.json": "compile_commands",
    "CMakeLists.txt": "cmake",
    "Makefile": "make",
}

IDE_SUFFIXES = {
    ".uvprojx": "keil",
    ".uvoptx": "keil",
    ".ewp": "iar",
    ".eww": "iar",
    ".project": "eclipse",
}

TOOLCHAIN_HINTS = {
    "arm-none-eabi": "gcc-arm-none-eabi",
    "clang": "clang",
    "iar": "iar",
    "iccarm": "iar",
    "keil": "keil",
    "armcc": "keil",
    "armclang": "armclang",
}

PROJECT_HINTS = {
    "freertos": "rtos",
    "threadx": "rtos",
    "cmsis": "mcu-platform",
    "bsp": "bsp-heavy",
    "startup_": "bare-metal-startup",
    ".ld": "linker-script",
}


def detect(root: Path) -> dict:
    build_systems: set[str] = set()
    ide_projects: set[str] = set()
    toolchain_hints: set[str] = set()
    project_hints: set[str] = set()
    excluded_candidates = []

    for path in root.rglob("*"):
        if not path.is_file():
            continue

        name = path.name
        lowered = str(path).lower()

        marker = BUILD_MARKERS.get(name)
        if marker:
            build_systems.add(marker)

        suffix_marker = IDE_SUFFIXES.get(path.suffix.lower())
        if suffix_marker:
            ide_projects.add(suffix_marker)

        for token, label in TOOLCHAIN_HINTS.items():
            if token in lowered:
                toolchain_hints.add(label)

        for token, label in PROJECT_HINTS.items():
            if token in lowered:
                project_hints.add(label)

        if any(part.lower() in {"build", "out", "generated", "third_party"} for part in path.parts):
            excluded_candidates.append(str(path))

    return {
        "root": str(root),
        "build_systems": sorted(build_systems),
        "ide_projects": sorted(ide_projects),
        "toolchain_hints": sorted(toolchain_hints),
        "project_hints": sorted(project_hints),
        "excluded_candidates": excluded_candidates[:50],
    }


def main() -> int:
    root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd().resolve()
    result = detect(root)
    json.dump(result, sys.stdout, indent=2)
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
