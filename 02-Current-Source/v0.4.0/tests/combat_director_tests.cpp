#include "combat_director.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

std::array<CombatAction, kCombatCellCount> opponent_plan()
{
    return {{CombatAction::Hand, CombatAction::Hand, CombatAction::Hand,
             CombatAction::Foot, CombatAction::Hand, CombatAction::Guard,
             CombatAction::Hand, CombatAction::Foot}};
}

void test_cpu_plan_is_seeded_and_valid()
{
    PlanContext context{};
    context.opponent_plan = opponent_plan();
    context.difficulty = 3;
    context.distance_units = 82;
    context.meter = 1000;
    context.stamina = 90;

    RoundBridge bridge{};
    bridge.seed = 0x12345678u;
    bridge.random_state = bridge.seed;
    const PlannedRound first = CombatPlanDirector::make_cpu_plan(context, bridge);
    const PlannedRound second = CombatPlanDirector::make_cpu_plan(context, bridge);
    require(CombatPlanDirector::valid_round(first), "CPU plan must satisfy the complete round contract");
    require(CombatPlanDirector::actions(first.plan) == CombatPlanDirector::actions(second.plan),
            "same seed and context must produce an identical eight-slot plan");
    require(first.bridge.random_state == second.bridge.random_state,
            "same seed must consume the same pseudo-random sequence");
    require(first.bridge.next_slot == 8, "the bridge must advance to the exhausted slot sentinel");
}

void test_weights_are_normalized_and_anti_repeat_is_active()
{
    PlanContext context{};
    context.opponent_plan.fill(CombatAction::Hand);
    context.difficulty = 3;
    context.distance_units = 200;

    RoundBridge bridge{};
    bridge.seed = 7;
    bridge.random_state = 7;
    const PlannedRound plan = CombatPlanDirector::make_cpu_plan(context, bridge);
    for (const CellSlot& slot : plan.plan.cells) {
        require(slot.randomizer_weight_permille <= 1000,
                "each normalized randomizer weight must be within 0..1000");
    }
    for (std::size_t i = 2; i < plan.plan.cells.size(); ++i) {
        const auto a = plan.plan.cells[i - 2].action;
        const auto b = plan.plan.cells[i - 1].action;
        const auto c = plan.plan.cells[i].action;
        require(!(a == b && b == c), "anti-repeat must prevent runs longer than two identical cells");
    }
}

void test_action_adapter_and_reversal_validation()
{
    auto actions = opponent_plan();
    const PlannedRound plan = CombatPlanDirector::from_actions(actions, 11);
    require(CombatPlanDirector::actions(plan.plan) == actions,
            "legacy action arrays must round-trip through the richer plan");
    auto invalid = plan;
    invalid.plan.cells[0].forced_reversal = true;
    invalid.plan.cells[0].action = CombatAction::Hand;
    require(!CombatPlanDirector::valid_round(invalid),
            "forced reversal is only valid on a guard cell");
}

void test_frame_phases_and_late_cancel_window()
{
    const FrameData frame{6, 4, 18, 2};
    require(frame_phase_at(frame, 0) == FramePhase::Startup, "frame zero is startup");
    require(frame_phase_at(frame, 6) == FramePhase::Active, "startup boundary is active");
    require(frame_phase_at(frame, 10) == FramePhase::Recovery, "active boundary is recovery");
    require(frame_phase_at(frame, 27) == FramePhase::Recovery, "the final recovery ticks remain cancellable");
    require(cancel_window_open(frame, 27, true, true), "buffered changed action opens cancel window");
    require(!cancel_window_open(frame, 25, true, true), "cancel window must not open early");
    require(!cancel_window_open(frame, 27, false, true), "cancel needs a buffered input");
    require(!cancel_window_open(frame, 27, true, false), "same-action input is not a cancel");
}

void test_aabb_collision_returns_stable_contact_normal()
{
    const CollisionBox first{0, 0, 20, 20};
    const CollisionBox second{12, 4, 30, 18};
    const auto contact = detect_collision(first, second);
    require(contact.has_value(), "overlapping hit and hurt boxes must produce a contact");
    require(contact->normal_x == 1 && contact->normal_y == 0,
            "shallower horizontal penetration must produce a horizontal normal");
    require(contact->penetration == 8, "contact must report minimum overlap depth");
    require(!detect_collision(first, CollisionBox{20, 0, 35, 20}).has_value(),
            "touching edges are not overlapping boxes");
}

void test_lens_profiles_produce_bounded_impact_cues()
{
    const LensProfile helios = make_lens_profile(LensProfileKind::Helios);
    const LensProfile industar = make_lens_profile(LensProfileKind::Industar);
    require(helios.chromatic_shift_limit_pixels == 1,
            "Helios should keep chromatic shift subtle");
    require(industar.chromatic_shift_limit_pixels == 2,
            "Industar may use a slightly stronger impact shift");
    const auto soft = make_impact_optics_cue(helios, 200, false);
    const auto heavy = make_impact_optics_cue(industar, 900, true);
    require(!soft.enable_bokeh && soft.chromatic_shift_pixels == 0,
            "light contacts must not trigger heavy optical effects");
    require(heavy.enable_bokeh && heavy.chromatic_shift_pixels <= 2,
            "knockdown cues must enable bokeh within the profile shift limit");
    require(heavy.vignette_radius_permille >= 700 &&
            heavy.vignette_radius_permille <= 1000,
            "vignette radius must remain in the safe normalized range");
}

void test_telemetry_exposes_action_skew_and_contact_outcomes()
{
    CombatBalanceTelemetry telemetry;
    for (int i = 0; i < 6; ++i) telemetry.record_choice(CombatAction::Hand);
    telemetry.record_choice(CombatAction::Foot);
    telemetry.record_choice(CombatAction::Guard);
    telemetry.record_hit(CombatAction::Hand, 70);
    telemetry.record_hit(CombatAction::Foot, 90);
    telemetry.record_block();
    telemetry.record_whiff(CombatAction::Guard);
    const BalanceReport report = telemetry.report();
    require(report.selected_cells == 8 && report.hit_count == 2 &&
            report.block_count == 1 && report.whiff_count == 1,
            "telemetry must retain plan and contact totals");
    require(report.most_used_action == CombatAction::Hand && report.needs_review,
            "dominant action share must raise a balance review signal");
    require(report.total_damage == 160, "damage telemetry must aggregate hit damage");
}

void test_snapshot_round_trip_and_corruption_detection()
{
    RoundSnapshot source{};
    source.tick = 987654;
    source.health = {{812, 743}};
    source.players[0] = CombatPlanDirector::from_actions(opponent_plan(), 19, 600, 1040);
    auto second_actions = opponent_plan();
    second_actions[0] = CombatAction::Guard;
    source.players[1] = CombatPlanDirector::from_actions(second_actions, 23, 400, 980);

    const std::vector<std::uint8_t> bytes = serialize_snapshot(source);
    RoundSnapshot restored{};
    std::string error;
    require(deserialize_snapshot(bytes, restored, &error), "valid snapshot must deserialize: " + error);
    require(restored.tick == source.tick && restored.health == source.health,
            "snapshot scalar state must round-trip exactly");
    require(restored.players[0].bridge.seed == source.players[0].bridge.seed &&
            CombatPlanDirector::actions(restored.players[1].plan) == second_actions,
            "both deterministic plans must round-trip exactly");

    auto corrupted = bytes;
    corrupted[12] ^= 0x40u;
    require(!deserialize_snapshot(corrupted, restored, &error),
            "checksum must reject a modified snapshot");
    require(error.find("checksum") != std::string::npos,
            "snapshot failure must explain the checksum mismatch");
}

} // namespace

int main()
{
    try {
        test_cpu_plan_is_seeded_and_valid();
        test_weights_are_normalized_and_anti_repeat_is_active();
        test_action_adapter_and_reversal_validation();
        test_frame_phases_and_late_cancel_window();
        test_aabb_collision_returns_stable_contact_normal();
        test_lens_profiles_produce_bounded_impact_cues();
        test_telemetry_exposes_action_skew_and_contact_outcomes();
        test_snapshot_round_trip_and_corruption_detection();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All combat director tests passed.\n";
    return 0;
}
