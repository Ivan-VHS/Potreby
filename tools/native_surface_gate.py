#!/usr/bin/env python3
"""Fail when browser files enter the active Potreby shipping source tree.

The repository also contains independent design archives and integration snapshots.
Those files are not inputs to the Potreby executable and must not be mistaken for
its runtime. The gate therefore inspects only the active versioned game source.
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import PurePosixPath

FORBIDDEN_SUFFIXES = {
    ".html", ".htm", ".xhtml", ".css",
    ".js", ".mjs", ".cjs", ".jsx", ".tsx",
}
FORBIDDEN_PACKAGE_FILES = {"package.json", "package-lock.json"}
ACTIVE_PRODUCT_ROOT = "02-Current-Source/v0.4.0/"


def tracked_paths() -> list[str]:
    try:
        result = subprocess.run(
            ["git", "ls-files", "-z"],
            check=True,
            capture_output=True,
        )
    except (OSError, subprocess.CalledProcessError) as exc:
        raise RuntimeError(f"cannot enumerate tracked repository files: {exc}") from exc
    return [part.decode("utf-8", errors="surrogateescape")
            for part in result.stdout.split(b"\0") if part]


def main() -> int:
    try:
        paths = tracked_paths()
    except RuntimeError as exc:
        print(f"Native surface gate: {exc}", file=sys.stderr)
        return 2

    violations = []
    for raw_path in paths:
        if not raw_path.startswith(ACTIVE_PRODUCT_ROOT):
            continue
        path = PurePosixPath(raw_path)
        if path.suffix.lower() in FORBIDDEN_SUFFIXES:
            violations.append(f"browser file in active Potreby source: {raw_path}")
        if path.name.lower() in FORBIDDEN_PACKAGE_FILES:
            violations.append(f"JavaScript package manifest in active Potreby source: {raw_path}")

    if violations:
        print("Native-only surface gate failed:")
        for violation in violations:
            print(f"- {violation}")
        return 1

    print(f"Native-only surface gate passed: active Potreby source tree checked across {len(paths)} tracked repository paths.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
