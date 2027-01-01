#include "native_game_input.hpp"

#include <cstdlib>
#include <iostream>

int main()
{
    using namespace potreby;
    if (combatActionForPlannerButton(PlannerButton::Hand) != CombatAction::Hand)
        return EXIT_FAILURE;
    if (combatActionForPlannerButton(PlannerButton::Foot) != CombatAction::Foot)
        return EXIT_FAILURE;
    if (combatActionForPlannerButton(PlannerButton::Guard) != CombatAction::Guard)
        return EXIT_FAILURE;
    if (combatActionCodeForPlannerButton(PlannerButton::Hand) != 'P' ||
        combatActionCodeForPlannerButton(PlannerButton::Foot) != 'K' ||
        combatActionCodeForPlannerButton(PlannerButton::Guard) != 'G')
        return EXIT_FAILURE;
    if (plannerButtonFromCombatAction(CombatAction::Hand) != PlannerButton::Hand ||
        plannerButtonFromCombatAction(CombatAction::Foot) != PlannerButton::Foot ||
        plannerButtonFromCombatAction(CombatAction::Guard) != PlannerButton::Guard)
        return EXIT_FAILURE;
    std::cout << "POTREBY NATIVE INPUT CONTRACT: PASS\n";
    return EXIT_SUCCESS;
}
