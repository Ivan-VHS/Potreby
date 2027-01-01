#pragma once

#include "procedural_combat.hpp"

#include <cstdint>

namespace potreby {

enum class PlannerButton : std::uint8_t {
    Hand,
    Foot,
    Guard
};

[[nodiscard]] constexpr CombatAction combatActionForPlannerButton(
    PlannerButton button) noexcept
{
    switch (button) {
    case PlannerButton::Hand: return CombatAction::Hand;
    case PlannerButton::Foot: return CombatAction::Foot;
    case PlannerButton::Guard: return CombatAction::Guard;
    }
    return CombatAction::Guard;
}

[[nodiscard]] constexpr char combatActionCodeForPlannerButton(
    PlannerButton button) noexcept
{
    switch (button) {
    case PlannerButton::Hand: return 'P';
    case PlannerButton::Foot: return 'K';
    case PlannerButton::Guard: return 'G';
    }
    return 'G';
}

[[nodiscard]] constexpr PlannerButton plannerButtonFromCombatAction(
    CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return PlannerButton::Hand;
    case CombatAction::Foot: return PlannerButton::Foot;
    case CombatAction::Guard: return PlannerButton::Guard;
    }
    return PlannerButton::Guard;
}

} // namespace potreby
