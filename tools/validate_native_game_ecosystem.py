#!/usr/bin/env python3
"""Validate Potreby's curated native-game language and technology catalog."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MANIFEST = ROOT / "Manifests" / "native-game-ecosystem.v1.json"
EXPECTED_SCHEMA = "potreby.native-game-ecosystem.v1"
EXPECTED_LANGUAGE_COUNT = 50
ALLOWED_ADOPTION = {
    "current_core",
    "interop_candidate",
    "offline_tooling",
    "tooling_only",
    "existing_non_core",
    "shader_candidate",
    "research_only",
}


def load_manifest(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as stream:
        value = json.load(stream)
    if not isinstance(value, dict):
        raise ValueError("manifest root must be a JSON object")
    return value


def validate(data: dict[str, Any]) -> list[str]:
    errors: list[str] = []

    if data.get("schema") != EXPECTED_SCHEMA:
        errors.append(f"schema must be {EXPECTED_SCHEMA!r}")

    languages = data.get("languages")
    if not isinstance(languages, list):
        errors.append("languages must be an array")
        languages = []

    declared_count = data.get("language_catalog_count")
    if declared_count != EXPECTED_LANGUAGE_COUNT:
        errors.append(f"language_catalog_count must be {EXPECTED_LANGUAGE_COUNT}")
    if len(languages) != EXPECTED_LANGUAGE_COUNT:
        errors.append(f"languages must contain exactly {EXPECTED_LANGUAGE_COUNT} entries; got {len(languages)}")

    seen_ids: set[str] = set()
    for index, entry in enumerate(languages, start=1):
        prefix = f"languages[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{prefix} must be an object")
            continue

        for field in ("id", "name", "free_implementation", "proposed_role", "adoption"):
            if not isinstance(entry.get(field), str) or not entry[field].strip():
                errors.append(f"{prefix}.{field} must be a non-empty string")

        item_id = entry.get("id")
        if isinstance(item_id, str):
            if item_id in seen_ids:
                errors.append(f"duplicate language id: {item_id}")
            seen_ids.add(item_id)

        adoption = entry.get("adoption")
        if isinstance(adoption, str) and adoption not in ALLOWED_ADOPTION:
            errors.append(f"{prefix}.adoption has unsupported value {adoption!r}")

    policy = data.get("policy")
    if not isinstance(policy, dict):
        errors.append("policy must be an object")
    else:
        if policy.get("authoritative_runtime") != "C++20":
            errors.append("authoritative_runtime must remain C++20")
        if policy.get("web_runtime") != "forbidden for game UI, presentation and gameplay runtime":
            errors.append("web_runtime policy must keep web UI/runtime excluded")

    candidates = data.get("native_technology_candidates")
    if not isinstance(candidates, list) or not candidates:
        errors.append("native_technology_candidates must be a non-empty array")
        candidates = []

    seen_tools: set[str] = set()
    for index, entry in enumerate(candidates, start=1):
        prefix = f"native_technology_candidates[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{prefix} must be an object")
            continue
        for field in ("id", "name", "role", "license", "status", "url"):
            if not isinstance(entry.get(field), str) or not entry[field].strip():
                errors.append(f"{prefix}.{field} must be a non-empty string")
        item_id = entry.get("id")
        if isinstance(item_id, str):
            if item_id in seen_tools:
                errors.append(f"duplicate technology id: {item_id}")
            seen_tools.add(item_id)
        if entry.get("runtime_required") is not False:
            errors.append(f"{prefix}.runtime_required must be false until separately qualified")

    contracts = data.get("game_contracts")
    if not isinstance(contracts, dict):
        errors.append("game_contracts must be an object")
    else:
        expected = {
            "fixed_step_hz": 60,
            "combat_plan_slots": 8,
            "combat_actions": ["Hand", "Foot", "Guard"],
            "fighter_catalog_size": 29,
            "render_and_inference_must_not_advance_simulation": True,
        }
        for key, value in expected.items():
            if contracts.get(key) != value:
                errors.append(f"game_contracts.{key} must remain {value!r}")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--manifest",
        type=Path,
        default=DEFAULT_MANIFEST,
        help="path to the JSON manifest (defaults to the repository manifest)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="validate only; retained for consistency with repository tooling",
    )
    args = parser.parse_args()

    try:
        data = load_manifest(args.manifest)
    except (OSError, json.JSONDecodeError, ValueError) as exc:
        print(f"ERROR: cannot load manifest: {exc}", file=sys.stderr)
        return 2

    errors = validate(data)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    print(
        f"OK: {EXPECTED_LANGUAGE_COUNT} unique language entries; "
        f"{len(data['native_technology_candidates'])} technology candidates; "
        "native runtime policy and game invariants are valid."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
