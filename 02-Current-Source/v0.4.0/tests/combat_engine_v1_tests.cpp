#include "combat_engine_v1.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

MoveDefinition move(std::string id = "jab", std::uint16_t command = ButtonLight)
{
    MoveDefinition result{};
    result.id = std::move(id);
    result.command = command;
    result.frames.startup = 6;
    result.frames.active = 3;
    result.frames.recovery = 14;
    result.frames.damage = 70;
    result.frames.chip_damage = 4;
    result.frames.guard_damage = 12;
    result.frames.pushback = 24;
    return result;
}

FighterDefinition fighter(std::string name, int x, MoveDefinition attack = move())
{
    FighterDefinition result{};
    result.name = std::move(name);
    result.max_health = 1000;
    result.max_guard = 100;
    result.movement_speed = 5;
    result.gravity = 2;
    result.weight = 100;
    result.start_x = x;
    result.moves = {std::move(attack)};
    return result;
}

CombatEngineConfig config()
{
    CombatEngineConfig result{};
    result.arena_width = 1280;
    result.round_ticks = 600;
    result.seed = 1234567;
    result.input_buffer_ticks = 6;
    result.perfect_defend_window = 2;
    result.parry_window = 3;
    return result;
}

void start(CombatEngineV1& engine, const FighterDefinition& first,
           const FighterDefinition& second)
{
    engine.start(config(), first, second);
}

void advance_attacker_to_contact(CombatEngineV1& engine, std::uint16_t final_buttons = ButtonNone)
{
    for (int tick = 0; tick < 6; ++tick)
        engine.step({ButtonLight, 0, 0}, {});
    engine.step({ButtonNone, 0, 0}, {final_buttons, 0, 0});
}

void test_frame_phase_and_validation()
{
    MoveFrameData data{};
    data.startup = 5;
    data.active = 3;
    data.recovery = 11;
    require(phase_for_frame(data, 4) == CombatPhase::Startup, "frame 4 must be startup");
    require(phase_for_frame(data, 5) == CombatPhase::Active, "frame 5 must be active");
    require(phase_for_frame(data, 7) == CombatPhase::Active, "last active frame must be active");
    require(phase_for_frame(data, 8) == CombatPhase::Recovery, "recovery must start after active");
    require(phase_for_frame(data, 19) == CombatPhase::Neutral, "move must end after recovery");

    auto invalid = move();
    invalid.frames.startup = 0;
    require(!validate_move(invalid).empty(), "zero startup must be rejected");
    auto duplicate = move();
    require(validate_moveset({duplicate, duplicate}).size() >= 1,
            "duplicate move IDs must be rejected");
}

void test_hitbox_geometry_and_combo_scaling()
{
    require(overlaps({0, 0, 20, 20}, {19, 19, 20, 20}),
            "overlapping rectangles must intersect");
    require(!overlaps({0, 0, 20, 20}, {20, 0, 20, 20}),
            "touching rectangle edges must not intersect");
    auto cfg = config();
    require(combo_scaled_damage(100, 0, cfg) == 100, "first combo hit must retain full damage");
    require(combo_scaled_damage(100, 4, cfg) == 60, "combo damage must scale down by 10% per prior hit");
    require(combo_scaled_damage(100, 100, cfg) == 20, "combo damage must respect its floor");
}

void test_confirmed_hit_and_hitstop()
{
    CombatEngineV1 engine;
    auto one = fighter("One", 400);
    auto two = fighter("Two", 480, move("counter", ButtonHeavy));
    start(engine, one, two);
    advance_attacker_to_contact(engine);
    require(engine.fighter(1).health < 1000, "confirmed hit must reduce defender health");
    require(engine.fighter(1).state == CombatState::Hitstun,
            "confirmed grounded hit must enter hitstun");
    require(engine.hitstop_ticks() > 0, "confirmed hit must start hitstop");
    require(engine.fighter(1).recoverable_health == 0,
            "ordinary hit damage is not gray recoverable damage");
}

void test_guard_and_just_defend()
{
    CombatEngineV1 blocked;
    start(blocked, fighter("One", 400), fighter("Two", 480));
    for (int tick = 0; tick < 6; ++tick)
        blocked.step({ButtonLight, 0, 0}, {ButtonGuard, 0, 0});
    blocked.step({}, {ButtonGuard, 0, 0});
    require(blocked.fighter(1).health == 996, "ordinary guard must apply configured chip damage");
    require(blocked.fighter(1).guard < 100, "blocked hit must drain guard gauge");
    bool saw_block = false;
    for (const auto& event : blocked.events())
        saw_block = saw_block || event.type == CombatEventType::Block;
    require(saw_block, "ordinary block must emit a block event");

    CombatEngineV1 perfect;
    start(perfect, fighter("One", 400), fighter("Two", 480));
    for (int tick = 0; tick < 6; ++tick)
        perfect.step({ButtonLight, 0, 0}, {});
    perfect.step({}, {ButtonGuard, 0, 0});
    require(perfect.fighter(1).health == 1000, "just defend must negate chip damage");
    bool saw_just = false;
    for (const auto& event : perfect.events())
        saw_just = saw_just || event.type == CombatEventType::JustDefend;
    require(saw_just, "just defend must emit its distinct event");
}

void test_parry_interrupts_attack()
{
    CombatEngineV1 engine;
    start(engine, fighter("One", 400), fighter("Two", 480));
    advance_attacker_to_contact(engine, ButtonParry);
    require(engine.fighter(1).health == 1000, "successful parry must prevent damage");
    require(engine.fighter(0).state == CombatState::Hitstun,
            "parried attacker must be punished with hitstun");
    bool saw_parry = false;
    for (const auto& event : engine.events())
        saw_parry = saw_parry || event.type == CombatEventType::Parry;
    require(saw_parry, "parry must emit a deterministic event");
}

void test_armor_and_invulnerability_windows()
{
    auto armor = move("armor", ButtonHeavy);
    armor.frames.startup = 8;
    armor.frames.active = 1;
    armor.frames.armor_first = 1;
    armor.frames.armor_last = 9;
    armor.frames.armor_hits = 1;
    armor.frames.damage = 0;
    armor.frames.chip_damage = 0;
    auto defender = fighter("Two", 480, armor);

    CombatEngineV1 armored;
    start(armored, fighter("One", 400), defender);
    for (int tick = 0; tick < 6; ++tick)
        armored.step({ButtonLight, 0, 0}, {ButtonHeavy, 0, 0});
    armored.step({}, {ButtonHeavy, 0, 0});
    require(armored.fighter(1).armor_hits == 0, "active armor must consume one armor charge");
    require(armored.fighter(1).health < 1000,
            "armor absorbs most damage but still permits its calibrated chip-through");
    bool saw_armor = false;
    for (const auto& event : armored.events())
        saw_armor = saw_armor || event.type == CombatEventType::ArmorAbsorbed;
    require(saw_armor, "armor contact must be observable");

    auto invulnerable = move("invulnerable", ButtonHeavy);
    invulnerable.frames.startup = 8;
    invulnerable.frames.active = 1;
    invulnerable.frames.invulnerable_first = 1;
    invulnerable.frames.invulnerable_last = 9;
    invulnerable.frames.damage = 0;
    invulnerable.frames.chip_damage = 0;
    CombatEngineV1 evade;
    start(evade, fighter("One", 400), fighter("Two", 480, invulnerable));
    for (int tick = 0; tick < 6; ++tick)
        evade.step({ButtonLight, 0, 0}, {ButtonHeavy, 0, 0});
    evade.step({}, {ButtonHeavy, 0, 0});
    require(evade.fighter(1).health == 1000,
            "explicit invulnerability frames must reject a hitbox contact");
}

void test_cancel_window_and_input_buffer()
{
    auto first = move("starter", ButtonLight);
    first.frames.cancel_first = 7;
    first.frames.cancel_last = 9;
    auto second = move("link", ButtonHeavy);
    second.frames.startup = 3;
    CombatEngineV1 engine;
    start(engine, fighter("One", 400, first), fighter("Two", 900));
    engine.step({ButtonLight, 0, 0}, {});
    for (int tick = 0; tick < 6; ++tick) engine.step({}, {});
    engine.step({ButtonHeavy, 0, 0}, {});
    require(engine.fighter(0).current_move == 1,
            "buffered heavy input inside the cancel window must start the link");
    bool saw_cancel = false;
    for (const auto& event : engine.events())
        saw_cancel = saw_cancel || event.type == CombatEventType::MoveCancelled;
    require(saw_cancel, "cancelled move transition must be recorded");
}

void test_knockdown_techroll_and_wakeup()
{
    auto launcher = move("sweep", ButtonLight);
    launcher.frames.knockdown_ticks = 30;
    launcher.frames.wakeup_ticks = 17;
    launcher.frames.hard_knockdown = true;
    CombatEngineV1 engine;
    start(engine, fighter("One", 400, launcher), fighter("Two", 480));
    for (int tick = 0; tick < 6; ++tick) engine.step({ButtonLight, 0, 0}, {});
    engine.step({}, {});
    require(engine.fighter(1).state == CombatState::Knockdown,
            "hard knockdown move must enter knockdown");
    engine.step({}, {ButtonTech, 0, 0});
    require(engine.fighter(1).state == CombatState::Wakeup,
            "tech input during knockdown must start a tech roll");
    bool saw_tech = false;
    for (const auto& event : engine.events())
        saw_tech = saw_tech || event.type == CombatEventType::TechRoll;
    require(saw_tech, "tech roll must emit an event");
    engine.step_ticks(8);
    require(engine.fighter(1).state == CombatState::Neutral,
            "tech-roll wakeup must recover to neutral after its fixed duration");
}

void test_ground_bounce_uses_fixed_physics_ticks()
{
    auto bounce = move("launcher", ButtonLight);
    bounce.frames.launch_y = 10;
    bounce.frames.ground_bounce = true;
    bounce.frames.pushback = 14;
    CombatEngineV1 engine;
    start(engine, fighter("One", 400, bounce), fighter("Two", 480));
    for (int tick = 0; tick < 6; ++tick) engine.step({ButtonLight, 0, 0}, {});
    engine.step({}, {});
    engine.step_ticks(24);
    bool saw_bounce = false;
    for (const auto& event : engine.events())
        saw_bounce = saw_bounce || event.type == CombatEventType::GroundBounce;
    require(saw_bounce, "airborne contact tagged for ground bounce must rebound on landing");
    require(engine.fighter(1).y > 0 || engine.fighter(1).velocity_y > 0,
            "ground bounce must re-launch the fighter on the fixed physics clock");
}

void test_wall_bounce_and_stage_bounds()
{
    auto wall_move = move("wall_driver", ButtonLight);
    wall_move.max_range = 220;
    wall_move.frames.wall_bounce = true;
    wall_move.frames.pushback = 32;
    CombatEngineV1 engine;
    start(engine, fighter("One", 1060, wall_move), fighter("Two", 1258));
    for (int tick = 0; tick < 6; ++tick) engine.step({ButtonLight, 0, 0}, {});
    engine.step({}, {});
    bool saw_wall = false;
    for (const auto& event : engine.events())
        saw_wall = saw_wall || event.type == CombatEventType::WallBounce;
    require(saw_wall, "wall contact with wall-bounce move must emit wall-bounce event");
    require(engine.fighter(1).x <= 1258 && engine.fighter(0).x >= 22,
            "fighters must remain inside stage bounds");
}

void test_deterministic_weighted_ai_and_anti_repeat()
{
    std::vector<AiMoveCandidate> candidates{
        {0, 100, 0, 200, 12},
        {1, 100, 0, 200, 12},
        {2, 0, 0, 200, 12}
    };
    std::uint32_t first_seed = 77;
    std::uint32_t second_seed = 77;
    const auto first = choose_weighted_move(first_seed, candidates, 80, kNoMove, 0);
    const auto duplicate = choose_weighted_move(second_seed, candidates, 80, kNoMove, 0);
    require(first == duplicate, "same seed must select the same AI action");
    const auto next = choose_weighted_move(first_seed, candidates, 80, first, 0);
    require(next != first, "AI anti-repeat filter must choose an eligible alternative");
    require(choose_weighted_move(first_seed, candidates, 900, kNoMove, 0) == kNoMove,
            "AI must not select a move outside its authored range");
}

void test_snapshot_roundtrip_and_deterministic_replay()
{
    auto one = fighter("One", 400);
    auto two = fighter("Two", 480);
    CombatEngineV1 clean;
    CombatEngineV1 replay;
    start(clean, one, two);
    start(replay, one, two);

    for (int tick = 0; tick < 6; ++tick) {
        const CombatInputFrame input{tick == 0 ? ButtonLight : ButtonNone, 0, 0};
        clean.step(input, {});
        replay.step(input, {});
    }
    const auto snapshot = clean.save_state();
    const auto saved_hash = clean.state_hash();
    clean.step({}, {});
    clean.load_state(snapshot);
    require(clean.state_hash() == saved_hash, "restored snapshot must reproduce exact state hash");

    for (int tick = 0; tick < 80; ++tick) {
        const CombatInputFrame p1{tick == 10 ? ButtonHeavy : ButtonNone, 0, 0};
        const CombatInputFrame p2{tick == 28 ? ButtonGuard : ButtonNone, 0, 0};
        clean.step(p1, p2);
        replay.step(p1, p2);
    }
    require(clean.state_hash() == replay.state_hash(),
            "identical input timeline and seed must remain deterministic");

    auto invalid = clean.save_state();
    invalid.fighters[0].health = -1;
    const auto before = clean.state_hash();
    bool rejected = false;
    try {
        clean.load_state(invalid);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected && clean.state_hash() == before,
            "invalid snapshot must be rejected transactionally");
}

void test_round_timer_finishes_match()
{
    auto cfg = config();
    cfg.round_ticks = 3;
    CombatEngineV1 engine;
    engine.start(cfg, fighter("One", 400), fighter("Two", 900));
    engine.step_ticks(3);
    require(engine.finished(), "round timer expiration must finish the round");
    require(engine.timer_ticks() == 0, "expired timer must not underflow");
}

} // namespace

int main()
{
    try {
        test_frame_phase_and_validation();
        test_hitbox_geometry_and_combo_scaling();
        test_confirmed_hit_and_hitstop();
        test_guard_and_just_defend();
        test_parry_interrupts_attack();
        test_armor_and_invulnerability_windows();
        test_cancel_window_and_input_buffer();
        test_knockdown_techroll_and_wakeup();
        test_ground_bounce_uses_fixed_physics_ticks();
        test_wall_bounce_and_stage_bounds();
        test_deterministic_weighted_ai_and_anti_repeat();
        test_snapshot_roundtrip_and_deterministic_replay();
        test_round_timer_finishes_match();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby deterministic frame-engine tests passed.\n";
    return 0;
}
