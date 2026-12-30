#!/usr/bin/env python3
"""Build and validate the Markdown-only Project Atlas using Python's standard library."""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "project-atlas" / "atlas.json"
OUTPUT = ROOT / "PROJECT_ATLAS.md"
SCHEMA = "project-atlas.v1"


def load_manifest() -> dict:
    try:
        data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise ValueError("project-atlas/atlas.json is missing") from exc
    except json.JSONDecodeError as exc:
        raise ValueError(f"Invalid Atlas JSON: {exc}") from exc

    if data.get("schema") != SCHEMA or data.get("version") != 1:
        raise ValueError(f"Expected {SCHEMA} version 1")
    required = ("repository", "summary", "flow", "modules", "sources",
                "verification", "boundaries", "ecosystem")
    for key in required:
        if key not in data:
            raise ValueError(f"Missing manifest field: {key}")

    repo = data["repository"]
    if not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", str(repo.get("full_name", ""))):
        raise ValueError("repository.full_name must use owner/name form")
    if not repo.get("name") or not repo.get("subtitle") or not data.get("summary"):
        raise ValueError("repository.name, subtitle and summary are required")

    ids = [item.get("id") for item in data["modules"]]
    if not ids or any(not item for item in ids) or len(ids) != len(set(ids)):
        raise ValueError("modules must have unique non-empty ids")

    for section in ("flow", "modules", "sources", "verification", "boundaries", "ecosystem"):
        if not isinstance(data[section], list):
            raise ValueError(f"{section} must be an array")

    for section in ("modules", "sources"):
        for item in data[section]:
            path = item.get("path")
            if not path:
                raise ValueError(f"Every {section} entry needs a path")
            candidate = Path(path)
            if candidate.is_absolute() or ".." in candidate.parts:
                raise ValueError(f"Unsafe repository path: {path}")
            resolved = (ROOT / candidate).resolve()
            if ROOT.resolve() not in resolved.parents and resolved != ROOT.resolve():
                raise ValueError(f"Path escapes repository root: {path}")
            if not resolved.exists():
                raise ValueError(f"Referenced path does not exist: {path}")

    for item in data["verification"]:
        if not item.get("label") or not item.get("command"):
            raise ValueError("Every verification entry needs label and command")
    for item in data["ecosystem"]:
        if not item.get("name") or not re.fullmatch(
            r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", str(item.get("full_name", ""))
        ):
            raise ValueError("Every ecosystem edge needs name and owner/repository")
    return data


def cell(value: object) -> str:
    """Escape values for a Markdown table cell."""
    return str(value).replace("|", "\\|").replace("\r", " ").replace("\n", " ")


def render_markdown(data: dict) -> str:
    repo = data["repository"]
    full_name = repo["full_name"]
    lines = [
        f"# {repo['name']} — Project Atlas",
        "",
        f"> {repo['subtitle']}",
        "",
        f"**Repository:** [{full_name}](https://github.com/{full_name})  ",
        f"**Type:** {repo.get('kind', 'Native application')}  ",
        f"**Mission:** {data['summary']}",
        "",
        "## System flow",
        "",
    ]
    for index, item in enumerate(data["flow"], 1):
        lines.append(f"{index:02d}. **{item['label']}** — {item['detail']}")

    lines.extend([
        "",
        "## Native product modules",
        "",
        "| Module | Layer | Responsibility | Source |",
        "|---|---|---|---|",
    ])
    for item in data["modules"]:
        path = item["path"]
        lines.append(
            f"| **{cell(item['title'])}** | {cell(item['layer'])} | "
            f"{cell(item['description'])} | [{cell(path)}]({path}) |"
        )

    lines.extend([
        "",
        "## Source of truth",
        "",
        "| Source | Kind | Purpose | Path |",
        "|---|---|---|---|",
    ])
    for item in data["sources"]:
        path = item["path"]
        lines.append(
            f"| **{cell(item['label'])}** | {cell(item.get('kind', 'source'))} | "
            f"{cell(item.get('note', ''))} | [{cell(path)}]({path}) |"
        )

    lines.extend(["", "## Verification", ""])
    for item in data["verification"]:
        lines.extend([
            f"### {item['label']}",
            "",
            f"> {item['command']}",
            "",
            item.get("scope", ""),
            "",
        ])

    lines.extend(["## Boundaries", ""])
    for item in data["boundaries"]:
        lines.extend([f"### {item['title']}", "", item["detail"], ""])

    lines.extend([
        "## Ecosystem links",
        "",
        "| Repository | Responsibility |",
        "|---|---|",
    ])
    for item in data["ecosystem"]:
        full = item["full_name"]
        lines.append(
            f"| [{cell(item['name'])}](https://github.com/{full}) | "
            f"{cell(item['role'])} |"
        )

    lines.extend([
        "",
        "---",
        "",
        "Generated from project-atlas/atlas.json by tools/project_atlas.py.",
        "This is a Markdown-only architecture map. Application interfaces are owned by native product modules.",
        "",
    ])
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Validate or build the repository's Markdown-only Project Atlas."
    )
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("validate", help="Validate the manifest and referenced repository paths.")
    commands.add_parser("build", help="Generate PROJECT_ATLAS.md.")
    commands.add_parser("check", help="Verify the committed Markdown map matches the manifest.")
    args = parser.parse_args()

    try:
        data = load_manifest()
        expected = render_markdown(data)
        if args.command == "validate":
            print(
                f"Atlas valid: {data['repository']['full_name']} "
                f"({len(data['modules'])} modules, {len(data['sources'])} sources)"
            )
            return 0
        if args.command == "build":
            OUTPUT.write_text(expected, encoding="utf-8", newline="\n")
            print(f"Built {OUTPUT.relative_to(ROOT)}")
            return 0
        if not OUTPUT.exists():
            print("Atlas Markdown is missing. Run: python tools/project_atlas.py build", file=sys.stderr)
            return 1
        actual = OUTPUT.read_text(encoding="utf-8")
        if actual != expected:
            print("Atlas Markdown differs from the manifest. Run: python tools/project_atlas.py build", file=sys.stderr)
            return 1
        print(f"Atlas manifest and Markdown map are consistent: {OUTPUT.relative_to(ROOT)}")
        return 0
    except (OSError, ValueError) as exc:
        print(f"Project Atlas error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
