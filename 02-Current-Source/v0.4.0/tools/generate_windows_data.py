#!/usr/bin/env python3
"""Generate validated Windows host tables from Potreby's versioned data.

fighters.v1.json is intentionally the first fourteen-character gameplay
manifest. The remaining fifteen active identities and their initial tactical
stats live in fighter_roster_30.json, so both sources are required.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any


def cpp_string(value: str) -> str:
    return "L" + json.dumps(value, ensure_ascii=True)


def accent_value(value: str) -> int:
    if not isinstance(value, str) or len(value) != 7 or not value.startswith("#"):
        raise ValueError(f"invalid fighter accent color: {value!r}")
    return int(value[1:], 16)


def collect_fighters(fighters_doc: dict[str, Any],
                     roster_doc: dict[str, Any]) -> list[dict[str, Any]]:
    source_entries = fighters_doc.get("fighters")
    originals = roster_doc.get("original_fighters")
    additions = roster_doc.get("added_fighters")

    if not isinstance(source_entries, list) or len(source_entries) not in (14, 29):
        raise ValueError("fighters.v1.json must contain either 14 original or all 29 active fighters")
    if not isinstance(originals, list) or len(originals) != 14:
        raise ValueError("fighter_roster_30.json must contain 14 original fighters")
    if not isinstance(additions, list) or len(additions) != 15:
        raise ValueError("fighter_roster_30.json must contain 15 added fighters")
    if roster_doc.get("active_named_fighters") != 29:
        raise ValueError("fighter_roster_30.json must declare exactly 29 active fighters")

    source_by_id = {
        str(entry.get("id", "")).strip(): entry
        for entry in source_entries
    }
    source_by_name = {
        str(entry.get("display_name_en") or entry.get("name") or "").strip().casefold(): entry
        for entry in source_entries
    }
    if "" in source_by_id or len(source_by_id) != len(source_entries):
        raise ValueError("fighter data contains missing or duplicate stable IDs")
    if "" in source_by_name or len(source_by_name) != len(source_entries):
        raise ValueError("fighter display names are missing or duplicated")

    roster_entries = originals + additions
    roster_ids = [str(entry.get("id", "")).strip() for entry in roster_entries]
    roster_names = [
        str(entry.get("display_name") or entry.get("name") or "").strip()
        for entry in roster_entries
    ]
    if len(set(roster_ids)) != 29 or any(not value for value in roster_ids):
        raise ValueError("the roster contains missing or duplicate stable IDs")
    if len(set(name.casefold() for name in roster_names)) != 29 or any(not name for name in roster_names):
        raise ValueError("the roster contains missing or duplicate display names")

    if len(source_entries) == 14:
        original_ids = [str(entry.get("id", "")).strip() for entry in originals]
        if set(source_by_id) != set(original_ids):
            raise ValueError("the 14-entry fighter manifest must match the original roster identities")
    else:
        source_ids = [str(entry.get("id", "")).strip() for entry in source_entries]
        if source_ids != roster_ids:
            raise ValueError("the 29-entry fighter manifest must match the complete roster order")
        source_names = [
            str(entry.get("display_name_en") or entry.get("name") or "").strip()
            for entry in source_entries
        ]
        if [name.casefold() for name in source_names] != [name.casefold() for name in roster_names]:
            raise ValueError("the 29-entry fighter manifest display names must match the roster")

    ordered: list[dict[str, Any]] = []
    for roster_entry in originals:
        fighter_id = str(roster_entry.get("id", "")).strip()
        display_name = str(
            roster_entry.get("display_name") or roster_entry.get("name") or ""
        ).strip()
        source = dict(source_by_id.get(fighter_id) or source_by_name.get(display_name.casefold()) or {})
        if not source:
            raise ValueError(f"{display_name}: original gameplay stats are missing")
        source["display_name_en"] = display_name
        source["portrait_index"] = int(source.get("portrait", {}).get("index", 0))
        source["expanded_portrait"] = False
        ordered.append(source)

    for entry in additions:
        fighter_id = str(entry.get("id", "")).strip()
        name = str(entry.get("display_name") or entry.get("name") or "").strip()
        source = source_by_id.get(fighter_id)
        if source is not None:
            source = dict(source)
            tactical = source.get("native_tactical")
            portrait = source.get("portrait")
            required_stats = ("hp", "punch", "kick", "speed_rating", "guard")
            if not isinstance(tactical, dict) or any(key not in tactical for key in required_stats):
                raise ValueError(f"{name}: the expanded fighter gameplay stats are incomplete")
            expected_index = int(entry.get("atlas_slot", 0)) - 1
            if expected_index < 0:
                raise ValueError(f"{name}: the expanded fighter atlas slot is invalid")
            if not isinstance(portrait, dict) or portrait.get("atlas") != "assets/fighters/combat_pose_atlas.png":
                raise ValueError(f"{name}: the expanded fighter must use the generated combat-pose atlas")
            portrait_index = int(portrait.get("index", -1))
            if portrait_index != expected_index:
                raise ValueError(f"{name}: expanded fighter atlas index does not match fighter_roster_30.json")
            source["display_name_en"] = name
            source["portrait_index"] = portrait_index
            source["expanded_portrait"] = True
            ordered.append(source)
            continue

        required_stats = ("hp", "punch", "kick", "speed", "guard")
        if not fighter_id or not name:
            raise ValueError("an added fighter is missing its id or display name")
        if any(key not in entry for key in required_stats):
            raise ValueError(f"{name}: the added-fighter roster stats are incomplete")

        ordered.append({
            "id": fighter_id,
            "name": name,
            "display_name_en": name,
            "alias": entry.get("alias", ""),
            "archetype": entry.get("archetype", "balanced"),
            "identity_accent": entry.get("identity_accent", "#FFE600"),
            "portrait_index": int(entry.get("atlas_slot", 1)) - 1,
            "expanded_portrait": True,
            "native_tactical": {
                "hp": entry["hp"],
                "punch": entry["punch"],
                "kick": entry["kick"],
                "speed_rating": entry["speed"],
                "guard": entry["guard"],
            },
        })

    ids = [str(entry["id"]) for entry in ordered]
    names = [
        str(entry.get("display_name_en") or entry.get("name") or "").strip()
        for entry in ordered
    ]
    if len(set(ids)) != 29 or len(set(names)) != 29 or any(not name for name in names):
        raise ValueError("the merged 29-fighter roster contains missing or duplicate identities")

    return ordered

def build_header(fighters_doc: dict[str, Any],
                 roster_doc: dict[str, Any],
                 arenas_doc: dict[str, Any]) -> str:
    fighters = collect_fighters(fighters_doc, roster_doc)
    arenas = arenas_doc.get("arenas")
    if not isinstance(arenas, list) or len(arenas) != 9:
        raise ValueError("arenas.v1.json must contain exactly 9 arenas")

    fighter_rows: list[str] = []
    for entry in fighters:
        name = str(entry.get("display_name_en") or entry.get("name") or "").strip()
        tactical = entry.get("native_tactical")
        if not isinstance(tactical, dict):
            raise ValueError(f"{name}: native_tactical stats are required")
        values = [
            int(tactical.get("hp", 1000)),
            int(tactical.get("punch", 68)),
            int(tactical.get("kick", 82)),
            int(tactical.get("speed_rating", 7)),
            int(tactical.get("guard", 100)),
        ]
        if any(value < 0 for value in values) or values[0] == 0:
            raise ValueError(f"{name}: combat stats are outside the supported range")
        alias = str(entry.get("alias") or "")
        archetype = str(entry.get("archetype") or "balanced")
        signature_input = str(tactical.get("signature_input") or "")
        signature_name = str(tactical.get("signature_name") or "")
        signature_damage = int(tactical.get("signature_damage", 0))
        desperation_input = str(tactical.get("desperation_input") or "")
        valid_symbols = set("PKG")
        if signature_input and (
            not 3 <= len(signature_input) <= 5 or
            not set(signature_input).issubset(valid_symbols) or
            not signature_name or not 1 <= signature_damage <= 10000
        ):
            raise ValueError(f"{name}: signature route data is invalid")
        if not signature_input and (signature_name or signature_damage):
            raise ValueError(f"{name}: signature name/damage require a signature input")
        if desperation_input and (
            len(desperation_input) != 5 or
            not set(desperation_input).issubset(valid_symbols)
        ):
            raise ValueError(f"{name}: desperation route must be exactly five P/K/G cells")
        color = accent_value(entry.get("identity_accent", "#FFE600"))
        portrait_index = int(entry.get("portrait_index", 0))
        expanded_portrait = bool(entry.get("expanded_portrait", False))
        if portrait_index < 0 or portrait_index >= (15 if expanded_portrait else 16):
            raise ValueError(f"{name}: portrait atlas index is outside the supported range")
        fighter_rows.append(
            "    {" + ", ".join([
                cpp_string(name), cpp_string(alias), cpp_string(archetype),
                str(portrait_index), "true" if expanded_portrait else "false",
                *[str(value) for value in values],
                cpp_string(signature_input), cpp_string(signature_name),
                str(signature_damage), cpp_string(desperation_input),
                f"0x{color:06X}u"
            ]) + "}"
        )

    arena_rows: list[str] = []
    arena_ids: set[int] = set()
    for entry in arenas:
        arena_id = int(entry.get("id", 0))
        name = str(entry.get("name_en") or "").strip()
        if arena_id <= 0 or arena_id in arena_ids or not name:
            raise ValueError("arena ids and English names must be unique and non-empty")
        arena_ids.add(arena_id)
        arena_rows.append(
            "    {" + ", ".join([
                cpp_string(name),
                cpp_string(str(entry.get("theme") or "arcade")),
                cpp_string(str(entry.get("signature_event") or "none")),
            ]) + "}"
        )

    return """// Generated from the original gameplay data, 29-fighter roster and arena manifests.
// Do not edit by hand; run tools/generate_windows_data.py.
#pragma once

#include <array>
#include <cstdint>

namespace potreby::windows_host {

struct FighterEntry {
    const wchar_t* name;
    const wchar_t* alias;
    const wchar_t* archetype;
    int portrait_index;
    bool expanded_portrait;
    int max_health;
    int hand_damage;
    int foot_damage;
    int movement_speed;
    int guard_strength;
    const wchar_t* signature_input;
    const wchar_t* signature_name;
    int signature_damage;
    const wchar_t* desperation_input;
    std::uint32_t accent;
};

struct ArenaEntry {
    const wchar_t* name;
    const wchar_t* theme;
    const wchar_t* signature_event;
};

inline constexpr std::array<FighterEntry, 29> kFighters{{
""" + ",\n".join(fighter_rows) + """
}};

inline constexpr std::array<ArenaEntry, 9> kArenas{{
""" + ",\n".join(arena_rows) + """
}};

} // namespace potreby::windows_host
"""


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--fighters", required=True, type=Path)
    parser.add_argument("--roster", required=True, type=Path)
    parser.add_argument("--arenas", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    fighters_doc = json.loads(args.fighters.read_text(encoding="utf-8"))
    roster_doc = json.loads(args.roster.read_text(encoding="utf-8"))
    arenas_doc = json.loads(args.arenas.read_text(encoding="utf-8"))
    result = build_header(fighters_doc, roster_doc, arenas_doc)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(result, encoding="utf-8", newline="\n")
    print(f"Generated 29 fighters and 9 arenas: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
