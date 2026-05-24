#!/usr/bin/env python3
"""Run cppcheck with embedded-friendly defaults and emit machine-readable output."""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path


def build_command(args: argparse.Namespace) -> list[str]:
    cmd = [
        "cppcheck",
        "--enable=warning,style,performance,portability",
        "--inline-suppr",
        "--xml",
        "--xml-version=2",
    ]
    if args.compile_commands:
        cmd.append(f"--project={args.compile_commands}")
    for path in args.include:
        cmd.append(f"-I{path}")
    for define in args.define:
        cmd.append(f"-D{define}")
    for pattern in args.exclude:
        cmd.append(f"-i{pattern}")
    cmd.extend(args.paths)
    return cmd


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="+")
    parser.add_argument("--compile-commands")
    parser.add_argument("--include", action="append", default=[])
    parser.add_argument("--define", action="append", default=[])
    parser.add_argument("--exclude", action="append", default=[])
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    if shutil.which("cppcheck") is None:
        print("cppcheck not found in PATH", file=sys.stderr)
        return 127

    cmd = build_command(args)
    result = subprocess.run(cmd, capture_output=True, text=True, check=False)

    payload = {
        "tool": "cppcheck",
        "command": cmd,
        "returncode": result.returncode,
        "stdout": result.stdout,
        "stderr": result.stderr,
    }
    Path(args.output).write_text(json.dumps(payload, indent=2), encoding="utf-8")
    return 0 if result.returncode in {0, 1} else result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
