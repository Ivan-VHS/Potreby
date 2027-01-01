#!/usr/bin/env python3
"""Reject browser runtime files only inside the active native Potreby product tree.

Integrated repository snapshots, archival material, design references, and
root-level documentation are not Potreby application surfaces.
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
ACTIVE_PRODUCT_PREFIX = "02-Current-Source/v0.4.0/"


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
    active_paths = [raw_path for raw_path in paths
                    if raw_path.startswith(ACTIVE_PRODUCT_PREFIX)]
    if not active_paths:
        print(
            f"Native surface gate: active product tree not found: {ACTIVE_PRODUCT_PREFIX}",
            file=sys.stderr,
        )
        return 2

    for raw_path in active_paths:
        path = PurePosixPath(raw_path)
        if path.suffix.lower() in FORBIDDEN_SUFFIXES:
            violations.append(f"browser file: {raw_path}")
        if path.name.lower() in FORBIDDEN_PACKAGE_FILES:
            violations.append(f"JavaScript package manifest: {raw_path}")

    if violations:
        print("Native-only surface gate failed:")
        for violation in violations:
            print(f"- {violation}")
        return 1

    print(f"Native-only surface gate passed: {len(active_paths)} active-product files, no HTML/CSS/JavaScript runtime files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
