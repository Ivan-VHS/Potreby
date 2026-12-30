#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstdint>

namespace potreby {

struct CombatPlanningContext {
    int distance_units = 560;
    int own_health_permille = 1000;
    int opponent_health_permille = 1000;
    int difficulty = 1;
    std::array<CombatAction, kCombatCellCount> observed_opponent_plan{};
    std::uint32_t seed = 0x504C414Eu;
};

class CombatPlanner {
public:
    // Creates a reproducible eight-cell plan from the current match context.
    // The same context and seed always produce the same sequence.
    [[nodiscard]] static ProceduralCombat::Plan make_smart_plan(
        const CombatPlanningContext& context) noexcept;
};

} // namespace potreby
