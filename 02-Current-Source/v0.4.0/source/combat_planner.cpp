#include "combat_planner.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace potreby {
namespace {

class DeterministicRandom {
public:
    explicit DeterministicRandom(std::uint32_t seed) noexcept
        : state_(seed == 0 ? 0x504C414Eu : seed) {}

    [[nodiscard]] std::uint32_t next() noexcept
    {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return state_;
    }

private:
    std::uint32_t state_;
};

constexpr std::size_t action_index(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return 0;
    case CombatAction::Foot: return 1;
    case CombatAction::Guard: return 2;
    }
    return 2;
}

constexpr CombatAction counter_for(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return CombatAction::Guard;
    case CombatAction::Foot: return CombatAction::Hand;
    case CombatAction::Guard: return CombatAction::Foot;
    }
    return CombatAction::Guard;
}

} // namespace

ProceduralCombat::Plan CombatPlanner::make_smart_plan(
    const CombatPlanningContext& context) noexcept
{
    ProceduralCombat::Plan plan{};
    DeterministicRandom random(context.seed);

    const int distance = std::clamp(context.distance_units, 0, 100000);
    const int own_health = std::clamp(context.own_health_permille, 0, 1000);
    const int opponent_health = std::clamp(context.opponent_health_permille, 0, 1000);
    const int difficulty = std::clamp(context.difficulty, 0, 2);

    std::array<int, 3> base_weights{};
    if (distance > 360) {
        base_weights = {25, 47, 22}; // Close the gap with long-reach pressure.
    } else if (distance < 145) {
        base_weights = {45, 18, 33}; // Hand pressure or defend the pocket.
    } else {
        base_weights = {37, 34, 25};
    }

    if (own_health < 350) {
        base_weights[2] += 22;
        base_weights[1] = std::max(8, base_weights[1] - 7);
    } else if (opponent_health < 250) {
        base_weights[0] += 8;
        base_weights[1] += 10;
        base_weights[2] = std::max(8, base_weights[2] - 8);
    }

    for (std::size_t slot = 0; slot < plan.size(); ++slot) {
        std::array<int, 3> weights = base_weights;
        const CombatAction observed = context.observed_opponent_plan[slot];
        const std::size_t counter_index = action_index(counter_for(observed));

        // Higher difficulty reads more of the locked opponent sequence.
        const int read_bonus = 8 + difficulty * 15;
        weights[counter_index] += read_bonus;
        weights[action_index(observed)] = std::max(
            5, weights[action_index(observed)] - (5 + difficulty * 5));

        if (slot > 0 && plan[slot - 1] == plan[slot - 1]) {
            const std::size_t previous = action_index(plan[slot - 1]);
            weights[previous] = std::max(3, weights[previous] - 9);
        }
        if (slot > 1 && plan[slot - 1] == plan[slot - 2]) {
            const std::size_t repeated = action_index(plan[slot - 1]);
            weights[repeated] = std::max(1, weights[repeated] - 18);
        }

        // Small route bonuses make useful three-action strings more likely
        // without forcing a combo or making the sequence predictable.
        if (slot >= 2 && plan[slot - 2] == CombatAction::Hand &&
            plan[slot - 1] == CombatAction::Hand) {
            weights[action_index(CombatAction::Foot)] += 16;
        }
        if (slot >= 2 && plan[slot - 2] == CombatAction::Foot &&
            plan[slot - 1] == CombatAction::Hand) {
            weights[action_index(CombatAction::Foot)] += 12;
        }
        if (slot >= 2 && plan[slot - 2] == CombatAction::Hand &&
            plan[slot - 1] == CombatAction::Guard) {
            weights[action_index(CombatAction::Hand)] += 12;
        }

        const int total = weights[0] + weights[1] + weights[2];
        int pick = static_cast<int>(random.next() % static_cast<std::uint32_t>(total));
        std::size_t selected = 0;
        while (selected + 1 < weights.size() && pick >= weights[selected]) {
            pick -= weights[selected];
            ++selected;
        }
        constexpr std::array<CombatAction, 3> actions{
            CombatAction::Hand, CombatAction::Foot, CombatAction::Guard
        };
        plan[slot] = actions[selected];
    }

    // Keep the plan tactically usable: it must contain an attack and one
    // defensive option even under an unusually unlucky random sequence.
    const bool has_attack = std::any_of(plan.begin(), plan.end(), [](CombatAction action) {
        return action != CombatAction::Guard;
    });
    const bool has_guard = std::any_of(plan.begin(), plan.end(), [](CombatAction action) {
        return action == CombatAction::Guard;
    });
    if (!has_attack) plan[3] = distance > 360 ? CombatAction::Foot : CombatAction::Hand;
    if (!has_guard) plan[7] = CombatAction::Guard;

    return plan;
}

} // namespace potreby
