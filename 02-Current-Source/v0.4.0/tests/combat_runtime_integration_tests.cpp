#include "procedural_combat.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

ProceduralCombatConfig make_config()
{
    ProceduralCombatConfig value{};
    value.player_one = {"One", 1000, 70, 86, 7, 100};
    value.player_two = {"Two", 1000, 65, 82, 7, 100};
    value.arena_width = 1280;
    value.player_one_start_x = 360;
    value.player_two_start_x = 920;
    value.min_cell_seconds = 5;
    value.max_cell_seconds = 5;
    value.seed = 0x50545242u;
    return value;
}

ProceduralCombat::Plan all(CombatAction action)
{
    ProceduralCombat::Plan plan{};
    plan.fill(action);
    return plan;
}

void test_live_input_priority_and_replay_digest()
{
    ProceduralCombat first;
    ProceduralCombat second;
    const auto player_one_plan = all(CombatAction::Hand);
    const auto player_two_plan = all(CombatAction::Guard);
    const auto config = make_config();

    first.start(config, player_one_plan, player_two_plan);
    second.start(config, player_one_plan, player_two_plan);

    for (auto* combat : {&first, &second}) {
        require(combat->queue_input(0, CombatAction::Foot, InputPriority::Normal),
                "The normal-priority foot command should queue");
        require(combat->queue_input(0, CombatAction::Guard, InputPriority::Emergency),
                "The emergency guard command should queue");
        combat->step_ticks(1);
        require(combat->player_one().guarding,
                "Emergency guard should override the locked plan on the next fixed tick");
        combat->step_ticks(1);
        require(!combat->player_one().guarding,
                "The lower-priority queued foot command should be consumed next");
        combat->step_ticks(118);
    }

    require(first.telemetry().frames == 120 && first.journaled_frames() == 120,
            "The live runtime should emit one telemetry and journal sample per fixed tick");
    require(first.telemetry().input_samples == 2 &&
            first.telemetry().maximum_input_delay_ticks <= 1,
            "Consumed live inputs should report their deterministic frame delay");
    require(first.state_hash() == second.state_hash(),
            "Identical plans and queued inputs should produce identical live state hashes");
    require(first.replay_digest() == second.replay_digest(),
            "Identical fixed-tick sessions should produce identical replay digests");
}

void test_invalid_live_commands_are_counted_as_dropped()
{
    ProceduralCombat combat;
    const auto guard_plan = all(CombatAction::Guard);
    combat.start(make_config(), guard_plan, guard_plan);
    require(!combat.queue_input(2, CombatAction::Hand),
            "A player index outside the two-fighter match must be rejected");
    require(!combat.queue_input(0, static_cast<CombatAction>(255)),
            "An unknown action must be rejected");
    require(combat.telemetry().dropped_inputs == 2,
            "Rejected live commands should be visible in telemetry");
}

} // namespace

int main()
{
    try {
        test_live_input_priority_and_replay_digest();
        test_invalid_live_commands_are_counted_as_dropped();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All combat runtime integration tests passed.\n";
    return 0;
}
