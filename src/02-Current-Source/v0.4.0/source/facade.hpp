#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace potreby {

enum class CombatFacadeOperation : std::uint8_t {
    Start,
    Advance,
    StepTicks,
    Snapshot,
    DescribeAction
};

struct CombatFacadeRequest final {
    CombatFacadeOperation operation{CombatFacadeOperation::Snapshot};
    ProceduralCombat* combat{nullptr};
    ProceduralCombatConfig config{};
    ProceduralCombat::Plan playerOnePlan{};
    ProceduralCombat::Plan playerTwoPlan{};
    double elapsedSeconds{0.0};
    std::size_t ticks{0u};
    CombatAction action{CombatAction::Hand};
};

struct CombatFacadeResponse final {
    bool success{false};
    std::string error;
    bool active{false};
    bool finished{false};
    bool draw{false};
    int winner{-1};
    int currentCell{-1};
    int currentProcedure{-1};
    int cellDurationTicks{0};
    int cellElapsedTicks{0};
    int hitstopTicks{0};
    int cellDurationSeconds{0};
    int completedCells{0};
    std::array<int, kCombatCellCount> proceduresStarted{};
    FighterCombatState playerOne{};
    FighterCombatState playerTwo{};
    std::vector<CombatEvent> events;
    bool hasLatestEvent{false};
    CombatEvent latestEvent{};
    std::string actionName;
    char actionCode{'?'};
};

/* One public command entry owns combat start, simulation and full snapshots. */
CombatFacadeResponse executeCombat(const CombatFacadeRequest& request);

} // namespace potreby
