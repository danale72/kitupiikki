#!/usr/bin/env python3
# Copyright (C) 2026 Kitsas contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fail if tracked C/C++ sources under kitsas/ and unittest/ are not clang-format clean."""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_DIRS = ("kitsas", "unittest")
EXTENSIONS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".m", ".mm"}


def find_clang_format(explicit: str | None) -> str:
    if explicit:
        return explicit
    for name in ("clang-format-18", "clang-format"):
        from shutil import which

        path = which(name)
        if path:
            return path
    sys.stderr.write("clang-format-18 (or clang-format) not found on PATH\n")
    sys.exit(2)


def list_sources() -> list[Path]:
    files: list[Path] = []
    for dirname in SOURCE_DIRS:
        base = ROOT / dirname
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if path.is_file() and path.suffix.lower() in EXTENSIONS:
                files.append(path)
    files.sort()
    return files


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--clang-format",
        dest="clang_format",
        help="Path to clang-format binary (default: clang-format-18 on PATH)",
    )
    parser.add_argument(
        "--fix",
        action="store_true",
        help="Rewrite files in place instead of dry-run",
    )
    args = parser.parse_args()

    clang_format = find_clang_format(args.clang_format)
    sources = list_sources()
    if not sources:
        sys.stderr.write("No C/C++ sources found under kitsas/ or unittest/\n")
        return 1

    version = subprocess.check_output([clang_format, "--version"], text=True).strip()
    print(f"Using {clang_format}: {version}")
    print(f"Checking {len(sources)} files against {ROOT / '.clang-format'}")

    # Batch to stay under ARG_MAX on large trees.
    batch_size = 80
    failed = False
    for i in range(0, len(sources), batch_size):
        batch = sources[i : i + batch_size]
        cmd = [clang_format, f"--style=file:{ROOT / '.clang-format'}"]
        if args.fix:
            cmd.append("-i")
        else:
            cmd.extend(["--dry-run", "--Werror"])
        cmd.extend(str(p) for p in batch)
        env = os.environ.copy()
        proc = subprocess.run(cmd, cwd=ROOT, env=env)
        if proc.returncode != 0:
            failed = True
            if not args.fix:
                break

    if failed and not args.fix:
        sys.stderr.write(
            "clang-format check failed. Fix with:\n"
            "  python3 tools/check_clang_format.py --fix\n"
        )
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
