#!/usr/bin/env python3
"""Validate the repository's Continuity Evidence Ledger (structural checks only)."""
from __future__ import annotations

import argparse
import json
import os
import sys
from collections import Counter
from pathlib import Path, PurePosixPath
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_LEDGER = ROOT / "docs" / "CONTINUITY_EVIDENCE_LEDGER_V1.json"
VALID_STATUSES = {"implemented", "partial", "planned", "blocked"}


def _safe_path(root: Path, raw: Any, label: str, errors: list[str]) -> Path | None:
    if not isinstance(raw, str) or not raw.strip():
        errors.append(f"{label}: expected a non-empty repository-relative path")
        return None
    path = PurePosixPath(raw)
    if path.is_absolute() or ".." in path.parts:
        errors.append(f"{label}: path must stay inside the repository: {raw}")
        return None
    candidate = (root / Path(*path.parts)).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError:
        errors.append(f"{label}: path escapes repository: {raw}")
        return None
    return candidate


def validate_ledger(
    data: Any,
    root: Path = ROOT,
    expected_repository: str | None = None,
) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["ledger root must be a JSON object"]
    if data.get("schema_version") != 1:
        errors.append("schema_version must equal 1")

    repository = data.get("repository")
    if not isinstance(repository, str) or repository.count("/") != 1:
        errors.append("repository must use owner/name form")
    elif expected_repository and repository != expected_repository:
        errors.append(
            f"repository mismatch: ledger says {repository}, expected {expected_repository}"
        )

    doctrine_path = _safe_path(root, data.get("doctrine_path"), "doctrine_path", errors)
    if doctrine_path is not None and not doctrine_path.is_file():
        errors.append(f"doctrine file is missing: {data.get('doctrine_path')}")

    interpretation = data.get("interpretation")
    if not isinstance(interpretation, str) or not interpretation.strip():
        errors.append("interpretation must explain the evidence boundary")

    controls = data.get("controls")
    if not isinstance(controls, list):
        errors.append("controls must be an array")
        return errors
    expected_ids = [f"C{number:03d}" for number in range(1, 101)]
    ids = [item.get("id") if isinstance(item, dict) else None for item in controls]
    if ids != expected_ids:
        errors.append("controls must contain C001-C100 exactly once and in order")

    for index, control in enumerate(controls, start=1):
        label = f"controls[{index}]"
        if not isinstance(control, dict):
            errors.append(f"{label}: expected an object")
            continue
        for field in ("id", "area", "requirement", "owner", "verification_command", "next_step"):
            value = control.get(field)
            if not isinstance(value, str) or not value.strip():
                errors.append(f"{label}.{field}: expected a non-empty string")

        status = control.get("status")
        if not isinstance(status, str) or status not in VALID_STATUSES:
            errors.append(f"{label}.status: unsupported status {status!r}")

        command = control.get("verification_command")
        evidence = control.get("candidate_evidence")
        if not isinstance(evidence, list):
            errors.append(f"{label}.candidate_evidence: expected an array")
            evidence = []
        for evidence_index, item in enumerate(evidence, start=1):
            evidence_label = f"{label}.candidate_evidence[{evidence_index}]"
            if not isinstance(item, dict):
                errors.append(f"{evidence_label}: expected an object")
                continue
            candidate = _safe_path(root, item.get("path"), evidence_label, errors)
            if candidate is not None and not candidate.exists():
                errors.append(f"{evidence_label}: candidate path does not exist")
            meaning = item.get("meaning")
            if not isinstance(meaning, str) or not meaning.strip():
                errors.append(f"{evidence_label}.meaning: expected a non-empty explanation")

        if isinstance(status, str) and status in {"partial", "implemented"}:
            if not isinstance(command, str) or "UNASSIGNED" in command.upper():
                errors.append(f"{label}: promoted status requires an assigned verification command")
            if not evidence:
                errors.append(f"{label}: promoted status requires reviewed evidence references")

    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ledger", type=Path, default=DEFAULT_LEDGER)
    parser.add_argument("--repository", default=os.environ.get("GITHUB_REPOSITORY"))
    args = parser.parse_args(argv)
    try:
        data = json.loads(args.ledger.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"continuity-ledger: FAIL — {exc}", file=sys.stderr)
        return 1

    expected = args.repository
    if expected is None and isinstance(data, dict):
        expected = data.get("repository")
    errors = validate_ledger(data, args.ledger.resolve().parents[1], expected)
    if errors:
        for error in errors:
            print(f"::error::{error}", file=sys.stderr)
        print(f"continuity-ledger: FAIL — {len(errors)} structural error(s)", file=sys.stderr)
        return 1

    counts = Counter(item["status"] for item in data["controls"])
    summary = ", ".join(f"{status}={counts.get(status, 0)}" for status in sorted(VALID_STATUSES))
    print(f"{data['repository']}: ledger structure OK — 100 controls; {summary}.")
    print("Scope: schema, safe paths and evidence references only; no product-readiness claim.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
