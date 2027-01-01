#!/usr/bin/env python3
"""Regression gate for the single Potreby build and launch entrypoint."""

from __future__ import annotations

import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> int:
    root_cmake = ROOT / "CMakeLists.txt"
    require(root_cmake.is_file(), "repository-root CMakeLists.txt is missing")

    source_cmake = ROOT / "src/02-Current-Source/v0.4.0/CMakeLists.txt"
    require(source_cmake.is_file(), "active v0.4.0 native source CMakeLists.txt is missing")

    cmake_text = root_cmake.read_text(encoding="utf-8")
    require(
        re.search(r"project\s*\(\s*Potreby\s+VERSION\s+\d+\.\d+\.\d+", cmake_text) is not None,
        "root CMake project must declare a semantic Potreby version",
    )
    require("include(CTest)" in cmake_text, "root CMake must enable CTest")
    require(
        re.search(r'add_subdirectory\s*\(\s*["\']?src/02-Current-Source/v0\.4\.0', cmake_text)
        is not None,
        "root CMake must include the active v0.4.0 native source",
    )
    require(
        "function(potreby_enable_warnings" in cmake_text,
        "root CMake must define the warning policy before adding the native source",
    )

    runner = ROOT / "scripts/run-potreby.sh"
    require(runner.is_file(), "scripts/run-potreby.sh is missing")
    runner_text = runner.read_text(encoding="utf-8")
    require(
        re.search(r'cmake\s+-S\s+"?\$\{?REPO_ROOT\}?"?', runner_text) is not None,
        "canonical launcher must configure CMake from the repository root",
    )
    require(
        re.search(r'REPO_ROOT=.*dirname', runner_text) is not None,
        "canonical launcher must resolve the repository root from its own location",
    )

    root_launcher = ROOT / "run-potreby.sh"
    require(root_launcher.is_file(), "repository-root run-potreby.sh wrapper is missing")
    wrapper_text = root_launcher.read_text(encoding="utf-8")
    require(
        "scripts/run-potreby.sh" in wrapper_text and 'exec ' in wrapper_text,
        "root launcher must delegate to the canonical scripts launcher",
    )

    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    require(
        "bash run-potreby.sh" in readme,
        "README quick start must match the repository-root launcher",
    )

    print("POTREBY_SINGLE_BUILD_ENTRYPOINT:PASS")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (AssertionError, OSError) as exc:
        print(f"POTREBY_SINGLE_BUILD_ENTRYPOINT:FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
