#!/usr/bin/env python3
"""Validate the Potreby runtime audio inventory and its safe path contract."""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SAFE_RELATIVE = re.compile(r"^[A-Za-z0-9_./-]+$")
CLIP_ID = re.compile(r"^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$")
EXPECTED_FIGHTERS = {
    "ivan","mora","kurt","vita","r01","blop","shadow","skech","vera","leya",
    "marta","nika","boris","max","sambo","utka","kloz","illidia","hellduck",
    "blob","reaper","nun","saintsi","fragile","luci","klipot","toolng",
    "reapercripple","oplague",
}
EXPECTED_CALLOUTS = {
    "welcome","choose_fighter","choose_arena","prepare_plan","plans_locked","ready",
    "round_one","round_two","final_round","fight","hand","foot","guard","counter",
    "clean_hit","perfect_guard","combo","signature_move","desperation","knockout",
    "winner","victory","defeat","draw","new_challenger","match_point","game_over",
}


class ManifestError(ValueError):
    pass


def validate_path(value: str) -> None:
    if not isinstance(value, str) or not SAFE_RELATIVE.fullmatch(value):
        raise ManifestError(f"invalid relative asset path: {value!r}")
    path = Path(value)
    if path.is_absolute() or ".." in path.parts or path.suffix.lower() != ".wav":
        raise ManifestError(f"unsafe/non-WAV asset path: {value!r}")


def validate(manifest: dict, asset_root: Path | None = None) -> dict:
    if manifest.get("schema") != "potreby.audio-runtime.v1":
        raise ManifestError("unexpected runtime audio schema")
    music = manifest.get("music")
    if not isinstance(music, list) or len(music) != 12:
        raise ManifestError("expected exactly 12 original/variant soundtrack records")
    for item in music:
        if not CLIP_ID.fullmatch(item.get("suno_id", "")):
            raise ManifestError("music record has an invalid Suno clip ID")
        validate_path(item.get("runtime_file"))
        validate_path(item.get("staging_file"))

    voices = manifest.get("fighter_voices")
    names = {item.get("fighter") for item in voices or []}
    if names != EXPECTED_FIGHTERS:
        raise ManifestError(
            f"fighter voice bank mismatch; missing={sorted(EXPECTED_FIGHTERS - names)}, "
            f"unexpected={sorted(names - EXPECTED_FIGHTERS)}"
        )
    if len(voices) != 29:
        raise ManifestError("fighter voice bank must contain exactly 29 entries")
    for item in voices:
        validate_path(item.get("runtime_file"))
        validate_path(item.get("staging_file"))
        if not CLIP_ID.fullmatch(item.get("suno_id", "")):
            raise ManifestError("fighter voice record has an invalid Suno clip ID")
        if not isinstance(item.get("expected_text"), str) or not item["expected_text"].strip():
            raise ManifestError("fighter voice record is missing expected spoken text")
        if item.get("timing"):
            try:
                start_s = float(item["timing"]["start_s"])
                end_s = float(item["timing"]["end_s"])
            except (KeyError, TypeError, ValueError) as exc:
                raise ManifestError("fighter voice has an invalid aligned timing") from exc
            if not (0 <= start_s < end_s and end_s - start_s <= 3.2):
                raise ManifestError("fighter voice has an invalid or excessive phrase span")
        if item.get("manual_review_required") and not item.get("review_reason"):
            raise ManifestError("fighter voice review flag must have a reason")

    announcer = manifest.get("announcer", {})
    if set(announcer) != {"en", "ru"}:
        raise ManifestError("English and Russian announcer banks are required")
    for language, bank in announcer.items():
        callouts = bank.get("callouts")
        if set(callouts or []) != EXPECTED_CALLOUTS or len(callouts or []) != 27:
            raise ManifestError(f"{language} announcer must include all 27 callouts")
        timings = bank.get("timings")
        if not isinstance(timings, list) or len(timings) != 27:
            raise ManifestError(f"{language} announcer must include 27 Suno-aligned phrase timings")
        for expected_key, timing in zip(callouts, timings):
            if timing.get("key") != expected_key:
                raise ManifestError(f"{language} announcer timing order does not match callout order")
            try:
                start_s = float(timing["start_s"])
                end_s = float(timing["end_s"])
            except (KeyError, TypeError, ValueError) as exc:
                raise ManifestError(f"{language} announcer has an invalid phrase timing") from exc
            if not (0 <= start_s < end_s):
                raise ManifestError(f"{language} announcer has a non-positive phrase span")
        if not CLIP_ID.fullmatch(bank.get("suno_id", "")):
            raise ManifestError(f"{language} announcer has an invalid Suno clip ID")
        validate_path(bank.get("staging_file"))

    crowd = manifest.get("crowd", {})
    if not CLIP_ID.fullmatch(crowd.get("suno_id", "")):
        raise ManifestError("crowd chant record has an invalid Suno clip ID")
    validate_path(crowd.get("staging_file"))
    validate_path(crowd.get("runtime_file"))

    effects = manifest.get("sound_effects", {})
    expected_packs = {
        "ui_blips", "combat_impacts", "guard_parry_counter", "round_start", "ko_victory"
    }
    if set(effects) != expected_packs:
        raise ManifestError("SFX pack set is incomplete")
    segment_names: set[str] = set()
    for item in effects.values():
        if not CLIP_ID.fullmatch(item.get("suno_id", "")):
            raise ManifestError("SFX record has an invalid Suno clip ID")
        validate_path(item.get("staging_file"))
        for segment in item.get("segments", []):
            if segment in segment_names:
                raise ManifestError(f"duplicate SFX output name: {segment}")
            segment_names.add(segment)

    expected_sfx = {
        "ui_move","ui_confirm","impact","guard","counter","round_start","ko","victory","defeat"
    }
    if segment_names != expected_sfx:
        raise ManifestError("SFX segment names do not match the runtime's cue contract")

    if asset_root is not None:
        required = [
            *(asset_root / item["runtime_file"] for item in music if item.get("status") == "active"),
            *(asset_root / item["runtime_file"] for item in voices),
            *(asset_root / crowd["runtime_file"],),
            *(asset_root / "announcer" / language / f"{callout}.wav"
              for language, bank in announcer.items() for callout in bank["callouts"]),
            *(asset_root / "sfx" / f"{name}.wav" for name in sorted(segment_names)),
        ]
        missing = [str(path) for path in required if not path.is_file() or path.is_symlink()]
        if missing:
            raise ManifestError(
                f"{len(missing)} runtime audio files are missing; first missing: {missing[0]}"
            )
    return {
        "music_records": len(music),
        "fighter_voices": len(voices),
        "announcer_languages": len(announcer),
        "announcer_phrases": sum(len(bank["callouts"]) for bank in announcer.values()),
        "sfx_one_shots": len(segment_names),
        "asset_files_checked": 0 if asset_root is None else len(required),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--asset-root", type=Path, default=None,
                        help="also verify every selected runtime WAV is present")
    args = parser.parse_args()
    try:
        manifest = json.loads(args.manifest.read_text("utf-8"))
        result = validate(manifest, args.asset_root)
    except (OSError, json.JSONDecodeError, ManifestError, KeyError, TypeError) as exc:
        print(f"audio manifest validation failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({"status":"PASS", **result}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
