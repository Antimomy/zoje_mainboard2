#!/usr/bin/env python3
"""Run clang-tidy against explicit files using a compile database when available."""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("files", nargs="+")
    parser.add_argument("--compile-commands", required=True)
    parser.add_argument("--checks", default="*")
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    if shutil.which("clang-tidy") is None:
        print("clang-tidy not found in PATH", file=sys.stderr)
        return 127

    cmd = [
        "clang-tidy",
        f"-p={args.compile_commands}",
        f"-checks={args.checks}",
        *args.files,
        "--",
    ]
    result = subprocess.run(cmd, capture_output=True, text=True, check=False)

    payload = {
        "tool": "clang-tidy",
        "command": cmd,
        "returncode": result.returncode,
        "stdout": result.stdout,
        "stderr": result.stderr,
    }
    Path(args.output).write_text(json.dumps(payload, indent=2), encoding="utf-8")
    return 0 if result.returncode in {0, 1} else result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
