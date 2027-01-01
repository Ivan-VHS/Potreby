#include "facade.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testOneCommandOwnsStartAdvanceAndSnapshot() {
    potreby::ProceduralCombat combat;
    potreby::CombatFacadeRequest request;
    request.operation = potreby::CombatFacadeOperation::Start;
    request.combat = &combat;
    request.config.player_one.name = "Player One";
    request.config.player_two.name = "Player Two";
    request.config.seed = 42u;
    request.playerOnePlan.fill(potreby::CombatAction::Hand);
    request.playerTwoPlan.fill(potreby::CombatAction::Guard);

    auto started = potreby::executeCombat(request);
    require(started.success && started.active, "start should be routed through the facade");
    require(started.playerOne.name == "Player One", "facade should return fighter state");
    require(started.hasLatestEvent, "facade should expose the latest combat event");

    request.operation = potreby::CombatFacadeOperation::Advance;
    request.elapsedSeconds = 0.5;
    auto advanced = potreby::executeCombat(request);
    require(advanced.success, "advance should be routed through the facade");
    require(advanced.cellElapsedTicks > 0, "elapsed time should advance the simulation");

    request.operation = potreby::CombatFacadeOperation::StepTicks;
    request.ticks = 3u;
    auto stepped = potreby::executeCombat(request);
    require(stepped.success, "fixed ticks should be routed through the facade");

    request.operation = potreby::CombatFacadeOperation::Snapshot;
    auto snapshot = potreby::executeCombat(request);
    require(snapshot.success, "snapshot should be routed through the facade");
    require(snapshot.events.size() >= 1u, "snapshot should include the event ledger");
    require(snapshot.proceduresStarted[0] >= 1, "snapshot should include per-cell procedure counts");
}

void testOneCommandHandlesActionDescriptionAndInvalidInput() {
    potreby::CombatFacadeRequest request;
    request.operation = potreby::CombatFacadeOperation::DescribeAction;
    request.action = potreby::CombatAction::Foot;
    auto result = potreby::executeCombat(request);
    require(result.success && !result.actionName.empty() && result.actionCode != '?',
            "action metadata should be routed through the facade");

    request.operation = potreby::CombatFacadeOperation::Advance;
    request.elapsedSeconds = -1.0;
    potreby::ProceduralCombat combat;
    request.combat = &combat;
    require(!potreby::executeCombat(request).success,
            "negative elapsed time must be rejected by the facade");

    request.operation = potreby::CombatFacadeOperation::Start;
    request.combat = &combat;
    request.config.min_cell_seconds = 1;
    const auto invalidStart = potreby::executeCombat(request);
    require(!invalidStart.success && !invalidStart.error.empty(),
            "invalid match setup must become a domain error instead of escaping as an exception");

    request.operation = potreby::CombatFacadeOperation::StepTicks;
    request.config = {};
    request.ticks = 7201u;
    require(!potreby::executeCombat(request).success,
            "oversized tick requests must be rejected before simulation work");

    request.elapsedSeconds = 0.0;
    request.combat = nullptr;
    require(!potreby::executeCombat(request).success,
            "missing simulation must be rejected by the facade");
}
}

int main() {
    testOneCommandOwnsStartAdvanceAndSnapshot();
    testOneCommandHandlesActionDescriptionAndInvalidInput();
    std::cout << "Potreby combat facade tests passed\n";
    return EXIT_SUCCESS;
}
