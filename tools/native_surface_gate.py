#!/usr/bin/env python3
"""Reject browser product surfaces while allowing repository tooling scripts."""

from __future__ import annotations

import subprocess
import sys
from pathlib import PurePosixPath

FORBIDDEN_SUFFIXES = {
    ".html", ".htm", ".xhtml", ".css",
    ".js", ".mjs", ".cjs", ".jsx", ".tsx",
}
SCRIPT_SUFFIXES = {".js", ".mjs", ".cjs"}
FORBIDDEN_PACKAGE_FILES = {"package.json", "package-lock.json"}
TOOLING_PATH_MARKERS = ("/.github/scripts/", "/tools/")


def is_tooling_script(raw_path: str) -> bool:
    path = PurePosixPath(raw_path)
    normalized = "/" + path.as_posix().lower().lstrip("/") + "/"
    return path.suffix.lower() in SCRIPT_SUFFIXES and any(
        marker in normalized for marker in TOOLING_PATH_MARKERS
    )


def is_forbidden_browser_file(raw_path: str) -> bool:
    path = PurePosixPath(raw_path)
    suffix = path.suffix.lower()
    if suffix not in FORBIDDEN_SUFFIXES:
        return False
    return not is_tooling_script(raw_path)


def tracked_paths() -> list[str]:
    try:
        result = subprocess.run(
            ["git", "ls-files", "-z"],
            check=True,
            capture_output=True,
        )
    except (OSError, subprocess.CalledProcessError) as exc:
        raise RuntimeError(f"cannot enumerate tracked repository files: {exc}") from exc
    return [
        decoded
        for part in result.stdout.split(b"\0")
        if part
        for decoded in [part.decode("utf-8", errors="surrogateescape")]
        if PurePosixPath(decoded).parts[0] != "integrated"
    ]


def self_test() -> None:
    assert is_forbidden_browser_file("app/index.html")
    assert is_forbidden_browser_file("ui/theme.css")
    assert is_forbidden_browser_file("site/app.js")
    assert not is_forbidden_browser_file("integrated/DAK/.github/scripts/browser-visual-regression.mjs")
    assert not is_forbidden_browser_file("integrated/DAK/.github/scripts/pno-independent-review.mjs")
    assert not is_forbidden_browser_file("integrated/Reaper/tools/validate_repo_lang_symbiosis.mjs")
    assert not is_forbidden_browser_file("native/main.cpp")
    print("native surface gate self-test: PASS")


def main() -> int:
    if len(sys.argv) > 1:
        if sys.argv[1] == "--self-test" and len(sys.argv) == 2:
            self_test()
            return 0
        print("usage: native_surface_gate.py [--self-test]", file=sys.stderr)
        return 2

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
        if is_forbidden_browser_file(raw_path):
            violations.append(f"browser product surface: {raw_path}")
        if path.name.lower() in FORBIDDEN_PACKAGE_FILES:
            violations.append(f"JavaScript package manifest in active Potreby source: {raw_path}")

    if violations:
        print("Native-only surface gate failed:")
        for violation in violations:
            print(f"- {violation}")
        return 1

    print(
        f"Native-only surface gate passed: {len(paths)} tracked files, "
        "no browser product surfaces or JavaScript package manifests."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
