#include "combat_planner.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_seeded_plan_is_repeatable()
{
    potreby::CombatPlanningContext context{};
    context.distance_units = 110;
    context.own_health_permille = 280;
    context.opponent_health_permille = 620;
    context.difficulty = 2;
    context.seed = 0x12345678u;
    context.observed_opponent_plan.fill(potreby::CombatAction::Hand);

    const auto first = potreby::CombatPlanner::make_smart_plan(context);
    const auto second = potreby::CombatPlanner::make_smart_plan(context);
    require(first == second, "identical contexts and seeds must replay the same plan");
    require(std::any_of(first.begin(), first.end(), [](auto action) {
        return action == potreby::CombatAction::Guard;
    }), "a useful plan must retain a defensive answer");
    require(std::any_of(first.begin(), first.end(), [](auto action) {
        return action != potreby::CombatAction::Guard;
    }), "a useful plan must retain an attack option");
}

void test_context_and_seed_change_the_plan_distribution()
{
    int close_hand = 0;
    int long_foot = 0;
    int counter_guard = 0;
    for (std::uint32_t seed = 1; seed <= 96; ++seed) {
        potreby::CombatPlanningContext close{};
        close.distance_units = 90;
        close.own_health_permille = 1000;
        close.opponent_health_permille = 1000;
        close.difficulty = 0;
        close.seed = seed;
        close.observed_opponent_plan.fill(potreby::CombatAction::Foot);
        const auto close_plan = potreby::CombatPlanner::make_smart_plan(close);
        close_hand += static_cast<int>(std::count(
            close_plan.begin(), close_plan.end(), potreby::CombatAction::Hand));

        auto far = close;
        far.distance_units = 900;
        far.seed = seed + 1000;
        const auto far_plan = potreby::CombatPlanner::make_smart_plan(far);
        long_foot += static_cast<int>(std::count(
            far_plan.begin(), far_plan.end(), potreby::CombatAction::Foot));

        auto reads = close;
        reads.difficulty = 2;
        reads.seed = seed + 2000;
        reads.observed_opponent_plan.fill(potreby::CombatAction::Hand);
        const auto read_plan = potreby::CombatPlanner::make_smart_plan(reads);
        counter_guard += static_cast<int>(std::count(
            read_plan.begin(), read_plan.end(), potreby::CombatAction::Guard));
    }
    require(close_hand > 96, "close-range contexts should favor hand pressure");
    require(long_foot > 96, "long-range contexts should favor foot reach");
    require(counter_guard > 96, "high-difficulty reads should answer hand pressure with guard");
}

void test_plan_never_contains_unknown_actions()
{
    potreby::CombatPlanningContext context{};
    context.distance_units = -40;
    context.own_health_permille = 5000;
    context.opponent_health_permille = -5;
    context.difficulty = 99;
    context.seed = 0;
    const auto plan = potreby::CombatPlanner::make_smart_plan(context);
    for (const auto action : plan) {
        require(action == potreby::CombatAction::Hand ||
                action == potreby::CombatAction::Foot ||
                action == potreby::CombatAction::Guard,
                "planner output must stay inside the combat action vocabulary");
    }
}

} // namespace

int main()
{
    try {
        test_seeded_plan_is_repeatable();
        test_context_and_seed_change_the_plan_distribution();
        test_plan_never_contains_unknown_actions();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "Potreby smart combat planner tests passed.\n";
    return EXIT_SUCCESS;
}
