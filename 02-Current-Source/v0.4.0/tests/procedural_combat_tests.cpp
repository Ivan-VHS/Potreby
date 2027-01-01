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

class RecordingSignalSink final : public ICombatEventSink {
public:
    std::vector<CombatEvent> received;

    void on_combat_event(const CombatEvent& event) noexcept override
    {
        received.push_back(event);
    }
};

class RebindingSignalSink final : public ICombatEventSink {
public:
    ProceduralCombat* combat = nullptr;
    ICombatEventSink* late_sink = nullptr;
    bool last_bind_result = true;

    void on_combat_event(const CombatEvent& event) noexcept override
    {
        last_bind_result = combat->bind_signal(event.type, *late_sink);
    }
};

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
            "three hand strikes leave the next hand on the left; two kicks leave the next foot on the right");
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

void test_head_and_leg_contacts_report_distinct_hit_zones()
{
    ProceduralCombat head_combat;
    head_combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Hand));
    head_combat.step_ticks(30);
    bool head_hit = false;
    for (const auto& event : head_combat.events()) {
        if (event.type == CombatEventType::HitConnected &&
            event.message.find("[HEAD]") != std::string::npos) head_hit = true;
    }
    require(head_hit, "A clean hand contact should identify the head hurtbox");

    ProceduralCombat leg_combat;
    leg_combat.start(config(400, 520), all(CombatAction::Foot), all(CombatAction::Hand));
    leg_combat.step_ticks(40);
    bool leg_hit = false;
    for (const auto& event : leg_combat.events()) {
        if (event.type == CombatEventType::HitConnected &&
            event.message.find("[LEGS]") != std::string::npos) leg_hit = true;
    }
    require(leg_hit, "A clean foot contact should identify the leg hurtbox");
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

void test_signature_moves_activate_from_the_eight_cell_plan()
{
    auto value = config(400, 470);
    value.player_one.signature_input = "PKP";
    value.player_one.signature_name = "TEST SIGNATURE";
    value.player_one.signature_damage = 250;

    auto plan = all(CombatAction::Guard);
    plan[0] = CombatAction::Hand;
    plan[1] = CombatAction::Foot;
    plan[2] = CombatAction::Hand;

    ProceduralCombat combat;
    combat.start(value, plan, all(CombatAction::Guard));
    combat.step_ticks(700);

    bool route_activated = false;
    bool signature_attack_started = false;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::ComboActivated &&
            event.message.find("SIGNATURE — TEST SIGNATURE") != std::string::npos)
            route_activated = true;
        if (event.type == CombatEventType::AttackStarted &&
            event.message.find("SIGNATURE — TEST SIGNATURE") != std::string::npos)
            signature_attack_started = true;
    }
    require(route_activated,
            "A fighter's authored signature route must activate from the locked P/K/G cells");
    require(signature_attack_started,
            "The matched signature must become a real attack in the procedural round");
}

void test_invalid_signature_routes_are_rejected()
{
    auto value = config();
    value.player_one.signature_input = "PXP";
    value.player_one.signature_name = "INVALID";
    value.player_one.signature_damage = 250;

    ProceduralCombat combat;
    bool rejected = false;
    try {
        combat.start(value, all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "Signature routes must contain only the three allowed cell actions");
}

void test_simultaneous_contacts_resolve_as_a_trade()
{
    ProceduralCombat combat;
    combat.start(config(400, 470), all(CombatAction::Hand), all(CombatAction::Hand));
    combat.step_ticks(7);

    require(combat.player_one().health < 1000 && combat.player_two().health < 1000,
            "Both fighters whose active hitboxes connect on the same tick must take damage");

    int hit_events = 0;
    for (const auto& event : combat.events()) {
        if (event.type == CombatEventType::HitConnected) ++hit_events;
    }
    require(hit_events >= 2,
            "Contact collection must preserve both sides of a simultaneous trade");
}

void test_advance_matches_fixed_tick_partition()
{
    ProceduralCombat stepped;
    ProceduralCombat advanced;
    const auto plan = all(CombatAction::Guard);
    stepped.start(config(360, 920), plan, plan);
    advanced.start(config(360, 920), plan, plan);

    stepped.step_ticks(600);
    for (int frame = 0; frame < 40; ++frame) advanced.advance(0.25);

    require(stepped.player_one().health == advanced.player_one().health &&
            stepped.player_two().health == advanced.player_two().health &&
            stepped.player_one().x == advanced.player_one().x &&
            stepped.player_two().x == advanced.player_two().x &&
            stepped.current_cell() == advanced.current_cell() &&
            stepped.current_procedure() == advanced.current_procedure() &&
            stepped.current_cell_elapsed_ticks() == advanced.current_cell_elapsed_ticks(),
            "The same deterministic 60 Hz tick budget must produce the same combat state");
}


void test_debug_snapshot_exposes_authoritative_plan_phase_and_geometry()
{
    auto value = config(400, 470);
    ProceduralCombat combat;
    combat.start(value, all(CombatAction::Hand), all(CombatAction::Guard));

    const auto before = combat.debug_snapshot();
    require(before.active && !before.finished,
            "A newly started round must be reported as active");
    require(before.ticks_per_second == 60 && before.procedures_per_cell == 15,
            "The debug read model must expose the canonical fixed-step contract");
    require(before.cell_index == 0 && before.procedure_index == 0,
            "The debug read model must identify the first cell and procedure");
    require(before.selected_actions[0] == CombatAction::Hand &&
            before.selected_actions[1] == CombatAction::Guard,
            "The read model must preserve both locked action choices");

    combat.step_ticks(7);
    const auto after = combat.debug_snapshot();
    require(after.authoritative_tick == 7,
            "The read model must report the authoritative simulation tick");
    require(after.fighters[0].attack_phase == CombatAttackPhase::Active,
            "The read model must expose the attack startup/active/recovery phase");
    require(after.fighters[0].attacking && after.fighters[0].startup_ticks == 6 &&
            after.fighters[0].active_ticks == 4 &&
            after.fighters[0].recovery_ticks == 18,
            "Attack timing must match the active simulation constants");
    require(after.fighters[0].hitbox.left < after.fighters[0].hitbox.right &&
            after.fighters[0].hurtbox.left < after.fighters[0].hurtbox.right &&
            after.fighters[0].pushbox.left < after.fighters[0].pushbox.right,
            "The read model must expose valid hitbox, hurtbox and pushbox geometry");
    require(after.fighters[1].selected_action == CombatAction::Guard,
            "The opponent's selected action must remain inspectable");

    for (const auto& hurtbox : after.fighters[0].hurtboxes) {
        require(hurtbox.left < hurtbox.right && hurtbox.bottom < hurtbox.top,
                "Each independently tested hurt region must be visible to the inspector");
    }

    const auto events_before_read = combat.events().size();
    const auto tick_before_read = combat.current_cell_elapsed_ticks();
    const auto hash_before_read = combat.state_hash();
    (void)combat.debug_snapshot();
    require(combat.events().size() == events_before_read &&
            combat.current_cell_elapsed_ticks() == tick_before_read &&
            combat.state_hash() == hash_before_read,
            "Reading the debug snapshot must not mutate simulation state, hash or events");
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
    bool guard_break = false;
    constexpr std::size_t observation_ticks =
        kCombatCellCount * 5u * static_cast<std::size_t>(kCombatTicksPerSecond);
    for (std::size_t elapsed = 0;
         elapsed < observation_ticks && !guard_break;
         elapsed += 30u) {
        combat.step_ticks(30u);
        for (const auto& event : combat.events()) {
            if (event.type == CombatEventType::GuardBreak) {
                guard_break = true;
                break;
            }
        }
    }
    require(guard_break,
            "Repeated procedural blocks must eventually break a depleted guard");
    require(combat.player_two().guard_pressure_limit == guardPressureLimitFor(100),
            "Guard break must use the configured defensive capacity");
    require(combat.player_two().guard_pressure <= combat.player_two().guard_pressure_limit,
            "Guard pressure must remain bounded after a break");
}

void test_signal_vault_routes_tick_stamped_events_and_rejects_mutation_during_dispatch()
{
    ProceduralCombat combat;
    RecordingSignalSink first;
    RecordingSignalSink second;
    RecordingSignalSink late;
    RebindingSignalSink rebinding;
    rebinding.combat = &combat;
    rebinding.late_sink = &late;

    require(combat.bind_signal(CombatEventType::ProcedureStarted, rebinding),
            "The first typed event receptor should bind");
    require(combat.bind_signal(CombatEventType::ProcedureStarted, first),
            "A second typed event receptor should bind");
    require(combat.bind_signal(CombatEventType::ProcedureStarted, second),
            "A third typed event receptor should bind");
    require(!combat.bind_signal(CombatEventType::ProcedureStarted, first),
            "Binding the same receptor twice must not create duplicate delivery");
    require(!combat.bind_signal(static_cast<CombatEventType>(255), late),
            "Unknown event types must be rejected");

    combat.start(config(), all(CombatAction::Hand), all(CombatAction::Guard));
    combat.step_ticks(1);

    require(!first.received.empty(),
            "The live combat runtime must publish procedure events to typed receptors");
    require(first.received.size() == second.received.size(),
            "Every receptor bound to one event type must receive the same event count");
    for (std::size_t index = 0; index < first.received.size(); ++index) {
        const auto& lhs = first.received[index];
        const auto& rhs = second.received[index];
        require(lhs.type == CombatEventType::ProcedureStarted &&
                lhs.type == rhs.type && lhs.sequence == rhs.sequence && lhs.tick == rhs.tick,
                "Typed receptors must observe the same ordered event identity");
        require(lhs.tick > 0 && lhs.tick <= combat.debug_snapshot().authoritative_tick,
                "Published events must carry their authoritative simulation tick");
    }
    require(!rebinding.last_bind_result && late.received.empty(),
            "Subscription changes during dispatch must be rejected without changing the active pass");
}
 } // namespace

int main()
{
    try {
        test_eight_slots_and_three_action_vocabulary();
        test_each_cell_has_fifteen_procedural_phases();
        test_random_cell_windows_stay_within_five_to_fifteen_seconds();
        test_guard_blocks_a_real_hitbox_without_health_damage();
        test_out_of_range_attacks_do_not_invent_damage();
        test_connected_hit_reduces_health();
        test_head_and_leg_contacts_report_distinct_hit_zones();
        test_neighbor_cells_unlock_a_combo();
        test_guard_combo_triggers_interrupting_counter();
        test_pushboxes_prevent_fighter_body_overlap();
        test_eight_cells_end_the_round();
        test_seed_replays_the_same_outcome();
        test_invalid_fighter_stats_and_actions_are_rejected();
        test_advance_caps_catch_up_and_ignores_invalid_time();
        test_block_contact_freezes_fighter_state_for_hitstop();
        test_guard_pressure_builds_on_blocks_and_recovers_on_offense();
        test_repeated_blocks_break_guard_without_changing_the_action_vocabulary();
        test_signature_moves_activate_from_the_eight_cell_plan();
        test_invalid_signature_routes_are_rejected();
        test_simultaneous_contacts_resolve_as_a_trade();
        test_advance_matches_fixed_tick_partition();
        test_debug_snapshot_exposes_authoritative_plan_phase_and_geometry();
        test_one_hundred_headless_rounds_complete_all_cells();
        test_signal_vault_routes_tick_stamped_events_and_rejects_mutation_during_dispatch();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All procedural Potreby combat tests passed.\n";
    return 0;
}
