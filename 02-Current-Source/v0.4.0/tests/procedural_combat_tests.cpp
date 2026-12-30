#include "procedural_combat.hpp"

#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <limits>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

ProceduralCombatConfig config(int first_x = 400, int second_x = 470)
{
    ProceduralCombatConfig value{};
    value.player_one = {"One", 1000, 70, 86, 7, 100};
    value.player_two = {"Two", 1000, 65, 82, 7, 100};
    value.player_one_start_x = first_x;
    value.player_two_start_x = second_x;
    value.min_cell_seconds = 5;
    value.max_cell_seconds = 5;
    value.seed = 12345;
    return value;
}

ProceduralCombat::Plan all(CombatAction action)
{
    ProceduralCombat::Plan plan{};
    plan.fill(action);
    return plan;
}

void test_limb_side_sequences_alternate_independently()
{
    bool next_hand_right = true;
    bool next_foot_right = true;
    require(nextLimbSide(next_hand_right) == LimbSide::Right,
            "the first hand strike must use the right hand");
    require(nextLimbSide(next_hand_right) == LimbSide::Left,
            "the second hand strike must use the left hand");
    require(nextLimbSide(next_hand_right) == LimbSide::Right,
            "hand sequence must alternate back to the right hand");
    require(nextLimbSide(next_foot_right) == LimbSide::Right,
            "the first kick must use the right leg");
    require(nextLimbSide(next_foot_right) == LimbSide::Left,
            "the second kick must use the left leg");
    require(!next_hand_right && next_foot_right,
            "hand and leg alternation state must remain independent");
}

void test_eight_slots_and_three_action_vocabulary()
{
    ProceduralCombat combat;
    combat.start(config(), all(CombatAction::Hand), all(CombatAction::Guard));
    require(combat.active(), "Both locked plans should start the round");
    require(combat.current_cell() == 0, "The first cell should be active");
    require(combat.procedures_started(0) == 1, "The first procedure starts with the cell");
    require(std::string(ProceduralCombat::action_name(CombatAction::Hand)) == "HAND",
            "Hand action label should be stable");
    require(ProceduralCombat::action_code(CombatAction::Foot) == 'K',
            "Foot action code should map to the existing input vocabulary");
}

void test_each_cell_has_fifteen_procedural_phases()
{
    ProceduralCombat combat;
    combat.start(config(), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.step_ticks(300);
    require(combat.procedures_started(0) == kProceduresPerCell,
            "A five-second cell must start exactly fifteen procedures");
    require(combat.current_cell() == 1,
            "The next cell starts after the configured five-second duration");
    require(combat.procedures_started(1) == 1,
            "The first procedure of the next cell starts immediately");
}

void test_random_cell_windows_stay_within_five_to_fifteen_seconds()
{
    auto value = config(400, 900);
    value.max_cell_seconds = 15;
    ProceduralCombat combat;
    combat.start(value, all(CombatAction::Guard), all(CombatAction::Guard));

    for (std::size_t cell = 0; cell < kCombatCellCount; ++cell) {
        const int duration = combat.current_cell_duration_ticks();
        require(duration >= 5 * kCombatTicksPerSecond &&
                duration <= 15 * kCombatTicksPerSecond,
                "Every seeded cell window must remain inside the 5–15 second contract");
        combat.step_ticks(static_cast<std::size_t>(duration));
        require(combat.procedures_started(cell) == kProceduresPerCell,
                "Every full cell window must emit all fifteen procedure phases");
    }
    require(combat.finished(), "Eight generated cell windows should complete the round");
}

void test_guard_blocks_a_real_hitbox_without_health_damage()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(90);
    require(combat.player_two().health == 1000,
            "A guarding fighter must not lose health when the hitbox connects");
    bool blocked = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::AttackBlocked) blocked = true;
    }
    require(blocked, "A real contact against guard should emit a block event");
}

void test_out_of_range_attacks_do_not_invent_damage()
{
    ProceduralCombat combat;
    combat.start(config(100, 1180), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(60);
    require(combat.player_two().health == 1000,
            "No hurtbox intersection means no damage");
}

void test_connected_hit_reduces_health()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Hand));
    combat.step_ticks(30);
    require(combat.player_one().health < 1000 || combat.player_two().health < 1000,
            "An unblocked contact inside the hitbox should deal damage");
}

void test_neighbor_cells_unlock_a_combo()
{
    auto first = all(CombatAction::Guard);
    first[0] = CombatAction::Hand;
    first[1] = CombatAction::Hand;
    first[2] = CombatAction::Foot;
    ProceduralCombat combat;
    combat.start(config(400, 900), first, all(CombatAction::Guard));
    combat.step_ticks(300);
    bool combo = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("CROSS-STEP FINISH") != std::string::npos) combo = true;
    }
    require(combo, "Hand-Hand-Foot neighbours should activate the route at the middle cell");
}

void test_guard_combo_triggers_interrupting_counter()
{
    auto first = all(CombatAction::Hand);
    first[1] = CombatAction::Guard;
    first[2] = CombatAction::Hand;
    ProceduralCombat combat;
    combat.start(config(400, 470), first, all(CombatAction::Hand));
    combat.step_ticks(650);

    bool combo = false;
    bool counter = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("GUARD COUNTER") != std::string::npos) combo = true;
        if (event.type == CombatEventType::CounterConnected) counter = true;
    }
    require(combo, "Hand-Guard-Hand neighbours should arm a guard counter");
    require(counter, "A blocked attack must trigger the neighbour-cell counter");
}

void test_pushboxes_prevent_fighter_body_overlap()
{
    ProceduralCombat combat;
    combat.start(config(400, 400), all(CombatAction::Hand), all(CombatAction::Hand));
    combat.step_ticks(1);
    const int gap = std::abs(combat.player_two().x - combat.player_one().x);
    require(gap >= 48, "Fighter body pushboxes must keep the two bodies from overlapping");
}

void test_eight_cells_end_the_round()
{
    ProceduralCombat combat;
    combat.start(config(400, 900), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.step_ticks(2400);
    require(combat.finished(), "Eight five-second cells should finish the round after 2400 ticks");
    require(combat.completed_cells() == 8, "A full round contains exactly eight cells");
}

void test_seed_replays_the_same_outcome()
{
    ProceduralCombat first;
    ProceduralCombat second;
    auto one = all(CombatAction::Hand);
    auto two = all(CombatAction::Foot);
    first.start(config(300, 950), one, two);
    second.start(config(300, 950), one, two);
    first.step_ticks(720);
    second.step_ticks(720);
    require(first.player_one().health == second.player_one().health &&
            first.player_two().health == second.player_two().health &&
            first.player_one().x == second.player_one().x &&
            first.player_two().x == second.player_two().x &&
            first.current_cell() == second.current_cell() &&
            first.current_procedure() == second.current_procedure(),
            "Identical seeds and plans must produce identical simulation states");
    require(first.events().size() == second.events().size(),
            "Identical seeds and plans must emit the same event count");
    for (std::size_t index = 0; index < first.events().size(); ++index) {
        const auto& left = first.events()[index];
        const auto& right = second.events()[index];
        require(left.sequence == right.sequence && left.type == right.type &&
                left.cell == right.cell && left.procedure == right.procedure &&
                left.actor == right.actor && left.damage == right.damage &&
                left.message == right.message,
                "Replay event stream must be identical for the same seed and input plan");
    }
}

void test_realtime_advance_is_fixed_step_and_capped_after_stalls()
{
    ProceduralCombat combat;
    combat.start(config(300, 950), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.advance(10.0);
    require(combat.current_cell_elapsed_ticks() == 15,
            "A stalled host frame must catch up no more than 250 ms / fifteen 60 Hz ticks");
    const int before = combat.current_cell_elapsed_ticks();
    combat.advance(std::numeric_limits<double>::infinity());
    combat.advance(std::numeric_limits<double>::quiet_NaN());
    require(combat.current_cell_elapsed_ticks() == before,
            "Non-finite elapsed time must not advance the authoritative simulation");
}

void test_invalid_fighter_stats_and_actions_are_rejected()
{
    auto bad_stats = config();
    bad_stats.player_one.hand_damage = -1;
    ProceduralCombat first;
    bool stats_rejected = false;
    try {
        first.start(bad_stats, all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        stats_rejected = true;
    }
    require(stats_rejected, "Negative fighter damage must be rejected before simulation");

    auto invalid_plan = all(CombatAction::Guard);
    invalid_plan[3] = static_cast<CombatAction>(255);
    ProceduralCombat second;
    bool action_rejected = false;
    try {
        second.start(config(), invalid_plan, all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        action_rejected = true;
    }
    require(action_rejected, "Unknown combat actions must be rejected before simulation");
}

void test_advance_caps_catch_up_and_ignores_invalid_time()
{
    ProceduralCombat combat;
    combat.start(config(400, 900), all(CombatAction::Guard), all(CombatAction::Guard));
    combat.advance(5.0);
    require(combat.current_cell_elapsed_ticks() == 15,
            "A stalled frame must advance by at most fifteen fixed ticks");
    combat.advance(std::numeric_limits<double>::quiet_NaN());
    combat.advance(-1.0);
    require(combat.current_cell_elapsed_ticks() == 15,
            "Non-finite and negative elapsed time must be ignored");
}

void test_block_contact_freezes_fighter_state_for_hitstop()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(7);
    require(combat.hitstop_ticks() > 0,
            "A confirmed block contact must enter a short hit-stop window");
    const int attack_frame = combat.player_one().attack_elapsed_ticks;
    combat.step_ticks(1);
    require(combat.player_one().attack_elapsed_ticks == attack_frame,
            "Fighter attack frames must freeze while hit-stop is active");
}

void test_guard_pressure_builds_on_blocks_and_recovers_on_offense()
{
    auto defender_plan = all(CombatAction::Guard);
    defender_plan[1] = CombatAction::Hand;

    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), defender_plan);
    combat.step_ticks(20);

    const int pressure_after_block = combat.player_two().guard_pressure;
    require(pressure_after_block > 0,
            "A confirmed block must accumulate guard pressure");
    require(combat.player_two().guard_pressure_limit == guardPressureLimitFor(100),
            "Guard pressure capacity must be derived from fighter guard strength");

    combat.step_ticks(300);
    const int pressure_before_offensive_cell = combat.player_two().guard_pressure;
    require(combat.current_cell() == 1,
            "The planned offensive action must begin in the second cell");
    combat.step_ticks(15);
    require(combat.player_two().guard_pressure < pressure_before_offensive_cell,
            "Selecting an offensive cell must let guard pressure recover");
}

void test_repeated_blocks_break_guard_without_changing_the_action_vocabulary()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(600);

    int blocked_count = 0;
    bool guard_break = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::AttackBlocked) ++blocked_count;
        if (event.type == CombatEventType::GuardBreak) guard_break = true;
    }
    const auto& defender = combat.player_two();
    const auto& attacker = combat.player_one();
    const std::string diagnostics =
        " (blocks=" + std::to_string(blocked_count) +
        ", pressure=" + std::to_string(defender.guard_pressure) +
        "/" + std::to_string(defender.guard_pressure_limit) +
        ", gap=" + std::to_string(std::abs(defender.x - attacker.x)) +
        ", cell=" + std::to_string(combat.current_cell()) +
        ", defending=" + std::to_string(defender.guarding) +
        ", attack=" + std::to_string(attacker.attack_elapsed_ticks) + ")";
    require(guard_break,
            "Repeated procedural blocks must eventually break a depleted guard" + diagnostics);
    require(combat.player_two().guard_pressure_limit == guardPressureLimitFor(100),
            "Guard break must use the configured defensive capacity");
    require(combat.player_two().guard_pressure <= combat.player_two().guard_pressure_limit,
            "Guard pressure must remain bounded after a break");
}

void test_fighter_signature_activates_from_the_eight_cell_plan()
{
    auto value = config(400, 470);
    value.min_cell_seconds = 5;
    value.max_cell_seconds = 5;
    value.seed = 0x5159474Eu;
    value.player_one.signature_input = "PKP";
    value.player_one.signature_name = "YELLOW LINE";
    value.player_one.signature_damage = 252;
    auto plan = all(CombatAction::Guard);
    plan[0] = CombatAction::Hand;
    plan[1] = CombatAction::Foot;
    plan[2] = CombatAction::Hand;

    ProceduralCombat combat;
    combat.start(value, plan, all(CombatAction::Guard));
    combat.step_ticks(700);

    bool route_activated = false;
    bool special_attack_started = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("SIGNATURE — YELLOW LINE") != std::string::npos) {
            route_activated = true;
        }
        if (event.type == CombatEventType::AttackStarted &&
            event.message.find("SIGNATURE — YELLOW LINE") != std::string::npos) {
            special_attack_started = true;
        }
    }
    require(route_activated,
            "A fighter signature must activate from its committed Hand/Foot/Guard route");
    require(special_attack_started,
            "An activated signature must become a real attack in the planned cell");
}

void test_fighter_signature_and_desperation_routes_are_validated()
{
    auto value = config();
    value.player_one.signature_input = "PXP";
    value.player_one.signature_name = "INVALID";
    value.player_one.signature_damage = 250;
    ProceduralCombat invalid_signature;
    bool signature_rejected = false;
    try {
        invalid_signature.start(value, all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        signature_rejected = true;
    }
    require(signature_rejected, "Signature routes must contain only P/K/G actions");

    value.player_one.signature_input.clear();
    value.player_one.signature_name.clear();
    value.player_one.signature_damage = 0;
    value.player_one.desperation_input = "GPKP";
    ProceduralCombat invalid_desperation;
    bool desperation_rejected = false;
    try {
        invalid_desperation.start(value, all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        desperation_rejected = true;
    }
    require(desperation_rejected,
            "Desperation routes must contain exactly five P/K/G actions");
}

void test_one_hundred_headless_rounds_complete_all_cells()
{
    for (std::uint32_t seed = 1; seed <= 100u; ++seed) {
        auto value = config(360, 920);
        value.max_cell_seconds = 15;
        value.seed = seed;
        ProceduralCombat combat;
        const auto guarded_plan = all(CombatAction::Guard);
        combat.start(value, guarded_plan, guarded_plan);

        while (combat.active()) {
            const auto cell = static_cast<std::size_t>(combat.current_cell());
            const int remaining = combat.current_cell_duration_ticks() -
                                  combat.current_cell_elapsed_ticks();
            require(remaining > 0, "An active cell must have remaining fixed ticks");
            combat.step_ticks(static_cast<std::size_t>(remaining));
            require(combat.procedures_started(cell) == kProceduresPerCell,
                    "Every completed cell must execute fifteen procedures");
        }

        require(combat.finished() && combat.completed_cells() == 8,
                "Each seeded headless round must finish all eight cells");
        require(combat.player_one().health == value.player_one.max_health &&
                combat.player_two().health == value.player_two.max_health,
                "Guard-only headless rounds must not invent damage");
    }
}

} // namespace

int main()
{
    try {
        test_limb_side_sequences_alternate_independently();
        test_eight_slots_and_three_action_vocabulary();
        test_each_cell_has_fifteen_procedural_phases();
        test_random_cell_windows_stay_within_five_to_fifteen_seconds();
        test_guard_blocks_a_real_hitbox_without_health_damage();
        test_out_of_range_attacks_do_not_invent_damage();
        test_connected_hit_reduces_health();
        test_neighbor_cells_unlock_a_combo();
        test_guard_combo_triggers_interrupting_counter();
        test_pushboxes_prevent_fighter_body_overlap();
        test_eight_cells_end_the_round();
        test_seed_replays_the_same_outcome();
    test_realtime_advance_is_fixed_step_and_capped_after_stalls();
        test_invalid_fighter_stats_and_actions_are_rejected();
        test_advance_caps_catch_up_and_ignores_invalid_time();
        test_block_contact_freezes_fighter_state_for_hitstop();
        test_guard_pressure_builds_on_blocks_and_recovers_on_offense();
        test_repeated_blocks_break_guard_without_changing_the_action_vocabulary();
        test_fighter_signature_activates_from_the_eight_cell_plan();
        test_fighter_signature_and_desperation_routes_are_validated();
        test_one_hundred_headless_rounds_complete_all_cells();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All procedural Potreby combat tests passed.\n";
    return 0;
}
