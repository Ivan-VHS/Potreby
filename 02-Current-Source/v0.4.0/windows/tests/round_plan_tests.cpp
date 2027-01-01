#include "round_plan.hpp"

#include <iostream>
#include <stdexcept>

namespace {
using namespace potreby;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_plan_starts_empty_and_cannot_lock_early()
{
    RoundPlan plan;
    require(plan.filledCount() == 0, "new plan starts empty");
    require(!plan.complete(), "new plan is incomplete");
    require(!plan.lock(), "an empty plan cannot be locked");
    require(!plan.locked(), "failed lock leaves plan editable");
    for (std::size_t slot = 0; slot < kCombatCellCount; ++slot)
        require(!plan.assigned(slot), "all cells start unassigned");
}

void test_assignment_moves_to_next_empty_cell()
{
    RoundPlan plan;
    require(plan.assignCurrent(CombatAction::Hand), "first hand assignment succeeds");
    require(plan.cursor() == 1, "cursor advances to the next empty cell");
    require(plan.assignCurrent(CombatAction::Foot), "second foot assignment succeeds");
    require(plan.cursor() == 2, "cursor keeps advancing in order");

    for (std::size_t slot = 2; slot < kCombatCellCount; ++slot) {
        const CombatAction action = (slot % 2 == 0)
            ? CombatAction::Guard : CombatAction::Hand;
        require(plan.assignCurrent(action), "valid action assignment succeeds");
    }
    require(plan.complete(), "eight assigned cells complete the plan");
    require(plan.filledCount() == kCombatCellCount, "all eight cells are counted");
    require(plan.action(0) == CombatAction::Hand, "first action is preserved");
    require(plan.action(1) == CombatAction::Foot, "second action is preserved");
}

void test_selected_cell_can_be_revised_before_lock()
{
    RoundPlan plan;
    require(plan.assign(0, CombatAction::Hand), "initial action assignment succeeds");
    require(plan.select(0), "an assigned cell remains selectable");
    require(plan.assignCurrent(CombatAction::Guard), "selected cell can be revised");
    require(plan.action(0) == CombatAction::Guard, "revision replaces the prior action");
    require(plan.filledCount() == 1, "revision does not double-count a cell");
    require(plan.cursor() == 1, "revision resumes at the next unfilled cell");
}

void test_only_three_defined_actions_are_accepted()
{
    RoundPlan plan;
    const auto unknown = static_cast<CombatAction>(99);
    require(!plan.assignCurrent(unknown), "unknown action values are rejected");
    require(plan.filledCount() == 0, "invalid action does not fill a cell");
    require(plan.assignCurrent(CombatAction::Hand), "hand action is accepted");
    require(plan.assignCurrent(CombatAction::Foot), "foot action is accepted");
    require(plan.assignCurrent(CombatAction::Guard), "guard action is accepted");
}

void test_lock_makes_plan_immutable_until_reset()
{
    RoundPlan plan;
    for (std::size_t slot = 0; slot < kCombatCellCount; ++slot) {
        const auto action = static_cast<CombatAction>(slot % 3);
        require(plan.assign(slot, action), "all legal actions fill their slots");
    }
    require(plan.lock(), "a complete plan can be locked");
    const auto snapshot = plan.actions();
    require(plan.locked(), "successful lock is observable");
    require(!plan.assignCurrent(CombatAction::Hand), "locked plan rejects assignment");
    require(!plan.assign(0, CombatAction::Foot), "locked plan rejects replacement");
    require(!plan.select(0), "locked plan rejects cursor changes");
    require(plan.actions() == snapshot, "locked plan contents remain unchanged");
}

void test_cpu_plan_load_validates_and_locks_atomically()
{
    RoundPlan plan;
    ProceduralCombat::Plan cpu{};
    cpu.fill(CombatAction::Guard);
    cpu[3] = CombatAction::Foot;
    require(plan.load(cpu), "a valid complete CPU plan loads");
    require(plan.locked() && plan.complete(), "loaded CPU plan is immediately sealed");
    require(plan.actions() == cpu, "loaded CPU plan is preserved");

    RoundPlan invalid;
    cpu[2] = static_cast<CombatAction>(99);
    require(!invalid.load(cpu), "CPU plan with an unknown action is rejected");
    require(invalid.filledCount() == 0 && !invalid.locked(),
            "invalid CPU plan must not partially mutate builder state");
}

void test_unassign_reopens_one_cell_without_resetting_the_round()
{
    RoundPlan plan;
    require(plan.assign(0, CombatAction::Hand), "first action is assigned");
    require(plan.assign(1, CombatAction::Foot), "second action is assigned");
    require(plan.assign(2, CombatAction::Guard), "third action is assigned");
    require(plan.unassign(1), "one editable cell can be cleared");
    require(!plan.assigned(1), "cleared cell becomes unassigned");
    require(plan.action(1) == CombatAction::Guard, "cleared cell returns to neutral guard");
    require(plan.filledCount() == 2, "clearing one cell decrements the filled count");
    require(plan.cursor() == 1, "cursor returns to the cleared cell");
    require(!plan.unassign(1), "an already empty cell cannot be cleared twice");
    require(!plan.unassign(kCombatCellCount), "out-of-range cell cannot be cleared");
    require(plan.assigned(0) && plan.assigned(2), "other planned actions are preserved");
}

void test_reset_returns_to_an_empty_editable_plan()
{
    RoundPlan plan;
    for (std::size_t slot = 0; slot < kCombatCellCount; ++slot)
        require(plan.assign(slot, CombatAction::Guard), "guard assignment succeeds");
    require(plan.lock(), "complete plan locks");
    plan.reset();
    require(!plan.locked() && !plan.complete(), "reset unlocks and clears the plan");
    require(plan.filledCount() == 0 && plan.cursor() == 0,
            "reset clears count and returns cursor to first cell");
}
}

int main()
{
    try {
        test_plan_starts_empty_and_cannot_lock_early();
        test_assignment_moves_to_next_empty_cell();
        test_selected_cell_can_be_revised_before_lock();
        test_only_three_defined_actions_are_accepted();
        test_lock_makes_plan_immutable_until_reset();
        test_cpu_plan_load_validates_and_locks_atomically();
        test_unassign_reopens_one_cell_without_resetting_the_round();
        test_reset_returns_to_an_empty_editable_plan();
        std::cout << "Potreby round-plan tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Potreby round-plan test failure: " << error.what() << '\n';
        return 1;
    }
}
