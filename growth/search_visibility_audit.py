#!/usr/bin/env python3
"""Offline Markdown visibility and repository-link audit using only Python's standard library."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

SKIP_DIRS = {".git", ".venv", "venv", "build", "dist", "node_modules"}
LINK_RE = re.compile(r"!?\[([^\]]*)\]\(([^)]+)\)")
RAW_HTML_RE = re.compile(r"</?[A-Za-z][^>]*>")
FORBIDDEN_WEB_SUFFIXES = {".html", ".htm", ".css", ".js", ".mjs", ".cjs", ".jsx"}


def markdown_links(text: str):
    for match in LINK_RE.finditer(text):
        label = match.group(1).strip()
        destination = match.group(2).strip().split()[0].strip("<>")
        yield label, destination, match.start(), match.group(0).startswith("!")


def audit(path: Path, root: Path) -> list[str]:
    issues: list[str] = []
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        return [f"{path}: unable to read Markdown: {exc}"]

    label = path.relative_to(root).as_posix()
    headings = [line for line in text.splitlines() if line.lstrip().startswith("#")]
    if not headings:
        issues.append(f"{label}: missing a Markdown title heading")
    elif not headings[0].lstrip().startswith("# "):
        issues.append(f"{label}: first heading should be a level-one title")

    opening = "\n".join(text.splitlines()[:18]).strip()
    if len(re.sub(r"[#>*_\-\s]", "", opening)) < 80:
        issues.append(f"{label}: opening summary is too short for useful repository context")

    for match in RAW_HTML_RE.finditer(text):
        line = text.count("\n", 0, match.start()) + 1
        issues.append(f"{label}:{line}: raw HTML is not allowed in native-first documentation")

    for link_label, destination, offset, is_image in markdown_links(text):
        line = text.count("\n", 0, offset) + 1
        if destination.startswith(("#", "https://", "http://", "mailto:", "tel:")):
            continue
        parsed = urlsplit(destination)
        relative = unquote(parsed.path)
        if not relative:
            continue
        target = (path.parent / relative).resolve()
        if root.resolve() not in target.parents and target != root.resolve():
            issues.append(f"{label}:{line}: link escapes repository root: {destination}")
            continue
        if target.suffix.lower() in FORBIDDEN_WEB_SUFFIXES:
            issues.append(f"{label}:{line}: link points to retired browser file: {destination}")
            continue
        if not target.exists():
            issues.append(f"{label}:{line}: linked repository resource does not exist: {destination}")
        if is_image and not link_label:
            issues.append(f"{label}:{line}: image reference is missing descriptive alt text")

    return issues


def discover(root: Path, requested: list[str]) -> list[Path]:
    if requested:
        candidates = [
            Path(item) if Path(item).is_absolute() else root / item
            for item in requested
        ]
    else:
        candidates = [
            root / "README.md",
            root / "PROJECT_ATLAS.md",
            root / "product-site" / "README.md",
            root / "ui" / "2027" / "README.md",
        ]
    files: list[Path] = []
    for candidate in candidates:
        if candidate.is_file() and candidate.suffix.lower() == ".md":
            files.append(candidate)
        elif candidate.is_dir():
            for path in candidate.rglob("*.md"):
                if any(part in SKIP_DIRS for part in path.parts):
                    continue
                files.append(path)
    return sorted(set(files))


def main() -> int:
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("paths", nargs="*", help="Markdown files or directories; defaults to core product guides")
    cli.add_argument("--strict", action="store_true", help="return exit code 1 when any issue is found")
    args = cli.parse_args()

    root = Path.cwd().resolve()
    files = discover(root, args.paths)
    if not files:
        print("No Markdown documentation files selected.")
        return 0

    issues: list[str] = []
    for path in files:
        issues.extend(audit(path, root))

    print(f"Audited {len(files)} Markdown file(s).")
    if issues:
        for issue in issues:
            print(f"WARNING: {issue}")
        print(f"Found {len(issues)} issue(s).")
        return 1 if args.strict else 0
    print("Markdown visibility and local-link checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
