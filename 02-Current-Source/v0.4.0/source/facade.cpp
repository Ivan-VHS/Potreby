#include "facade.hpp"

#include <cmath>
#include <stdexcept>

namespace potreby {
namespace {
constexpr std::size_t kMaxFacadeTicks =
    kCombatCellCount * 15u * static_cast<std::size_t>(kCombatTicksPerSecond);
}

CombatFacadeResponse executeCombat(const CombatFacadeRequest& request) {
    CombatFacadeResponse response;

    if (request.operation == CombatFacadeOperation::DescribeAction) {
        response.actionName = ProceduralCombat::action_name(request.action);
        response.actionCode = ProceduralCombat::action_code(request.action);
        response.success = response.actionName != "UNKNOWN" && response.actionCode != '?';
        if (!response.success) response.error = "unsupported combat action";
        return response;
    }

    if (request.combat == nullptr) {
        response.error = "combat simulation instance is required";
        return response;
    }

    switch (request.operation) {
    case CombatFacadeOperation::Start:
        try {
            request.combat->start(
                request.config, request.playerOnePlan, request.playerTwoPlan);
        } catch (const std::invalid_argument& error) {
            response.error = error.what();
            return response;
        }
        break;

    case CombatFacadeOperation::Advance:
        if (!std::isfinite(request.elapsedSeconds) || request.elapsedSeconds < 0.0) {
            response.error = "elapsed time must be finite and non-negative";
            return response;
        }
        request.combat->advance(request.elapsedSeconds);
        break;

    case CombatFacadeOperation::StepTicks:
        if (request.ticks > kMaxFacadeTicks) {
            response.error = "tick request exceeds the maximum bounded match duration";
            return response;
        }
        request.combat->step_ticks(request.ticks);
        break;

    case CombatFacadeOperation::Snapshot:
        break;

    case CombatFacadeOperation::DescribeAction:
        break;
    default:
        response.error = "unsupported combat facade operation";
        return response;
    }

    response.active = request.combat->active();
    response.finished = request.combat->finished();
    response.draw = request.combat->draw();
    response.winner = request.combat->winner();
    response.currentCell = request.combat->current_cell();
    response.currentProcedure = request.combat->current_procedure();
    response.cellDurationTicks = request.combat->current_cell_duration_ticks();
    response.cellElapsedTicks = request.combat->current_cell_elapsed_ticks();
    response.hitstopTicks = request.combat->hitstop_ticks();
    response.cellDurationSeconds = request.combat->current_cell_duration_seconds();
    response.completedCells = request.combat->completed_cells();
    for (std::size_t cell = 0u; cell < kCombatCellCount; ++cell) {
        response.proceduresStarted[cell] = request.combat->procedures_started(cell);
    }
    response.playerOne = request.combat->player_one();
    response.playerTwo = request.combat->player_two();
    response.events = request.combat->events();
    if (const auto* latest = request.combat->latest_event()) {
        response.latestEvent = *latest;
        response.hasLatestEvent = true;
    }
    response.success = true;
    return response;
}

} // namespace potreby
