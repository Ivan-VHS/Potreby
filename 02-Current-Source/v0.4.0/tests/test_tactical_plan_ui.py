from __future__ import annotations

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "source" / "main.cpp").read_text(encoding="utf-8")


def _function_body(signature: str, next_signature: str) -> str:
    start = SOURCE.find(signature)
    if start < 0:
        raise AssertionError(f"Missing function: {signature}")
    end = SOURCE.find(next_signature, start + len(signature))
    if end < 0:
        raise AssertionError(f"Missing following function: {next_signature}")
    return SOURCE[start:end]


def test_round_plans_are_exactly_eight_actions_per_player() -> None:
    assert "std::array<CombatAction,8> combatPlanOne{},combatPlanTwo{};" in SOURCE
    assert "std::array<char,10> seq1{},seq2{}; int n1=0,n2=0;" in SOURCE
    add_input = _function_body("void addInput(int who,char c)", "void planKey(KeySym k)")
    assert "if(n>=8)return;" in add_input
    assert "if(c!='P'&&c!='K'&&c!='G')return;" in add_input


def test_local_round_starts_only_after_both_eight_cell_plans_are_complete() -> None:
    plan_key = _function_body("void planKey(KeySym k)", "void handle(KeySym k)")
    normalized = re.sub(r"\s+", "", plan_key)
    assert "if(k==XK_Return){if(n1==8&&(!player2Local||n2==8))startResolution();return;}" in normalized


def test_fight_resolution_has_no_live_combat_action_input() -> None:
    start = SOURCE.find("case Screen::Fight:")
    end = SOURCE.find("break;case Screen::Result:", start)
    assert start >= 0 and end > start
    fight_handler = SOURCE[start:end]
    assert "queue_input" not in fight_handler
    assert "addInput(" not in fight_handler
    assert "paused=!paused" in fight_handler
    assert "paused=false" in fight_handler


def test_retired_atlas_screen_and_input_state_are_not_present() -> None:
    assert "Screen::Atlas" not in SOURCE
    assert "atlasFighter" not in SOURCE
    assert "atlasClipIndex" not in SOURCE
    assert "atlasFaceRight" not in SOURCE
