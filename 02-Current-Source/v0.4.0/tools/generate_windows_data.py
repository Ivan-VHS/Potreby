#!/usr/bin/env python3
"""Generate the Windows host's compile-time roster and arena tables.

The JSON manifests remain the source of truth. This tool deliberately rejects
partial or malformed game data instead of silently shipping a truncated roster.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path


def cpp_string(value: str) -> str:
    return "L" + json.dumps(value, ensure_ascii=True)


def accent_value(value: str) -> int:
    if not isinstance(value, str) or len(value) != 7 or not value.startswith("#"):
        raise ValueError(f"invalid fighter accent color: {value!r}")
    return int(value[1:], 16)


def build_header(fighters_doc: dict, arenas_doc: dict) -> str:
    fighters = fighters_doc.get("fighters")
    arenas = arenas_doc.get("arenas")
    if not isinstance(fighters, list) or len(fighters) != 29:
        raise ValueError("fighters.v1.json must contain exactly 29 playable fighters")
    if not isinstance(arenas, list) or len(arenas) != 9:
        raise ValueError("arenas.v1.json must contain exactly 9 arenas")

    names: set[str] = set()
    fighter_rows: list[str] = []
    for entry in fighters:
        name = str(entry.get("display_name_en") or entry.get("name") or "").strip()
        if not name or name in names:
            raise ValueError(f"fighter name is missing or duplicated: {name!r}")
        names.add(name)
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
        color = accent_value(entry.get("identity_accent", "#FFE600"))
        fighter_rows.append(
            "    {" + ", ".join([
                cpp_string(name), cpp_string(alias), cpp_string(archetype),
                *[str(value) for value in values], f"0x{color:06X}u"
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

    return """// Generated from data/fighters.v1.json and data/arenas.v1.json.
// Do not edit by hand; run tools/generate_windows_data.py.
#pragma once

#include <array>
#include <cstdint>

namespace potreby::windows_host {

struct FighterEntry {
    const wchar_t* name;
    const wchar_t* alias;
    const wchar_t* archetype;
    int max_health;
    int hand_damage;
    int foot_damage;
    int movement_speed;
    int guard_strength;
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
    parser.add_argument("--arenas", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    fighters_doc = json.loads(args.fighters.read_text(encoding="utf-8"))
    arenas_doc = json.loads(args.arenas.read_text(encoding="utf-8"))
    result = build_header(fighters_doc, arenas_doc)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(result, encoding="utf-8", newline="\n")
    print(f"Generated {len(fighters_doc['fighters'])} fighters and "
          f"{len(arenas_doc['arenas'])} arenas: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
