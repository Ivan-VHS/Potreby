#pragma once

#include "procedural_combat.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace potreby {

class RoundPlan {
public:
    using Plan = ProceduralCombat::Plan;

    void reset() noexcept
    {
        actions_.fill(CombatAction::Guard);
        assigned_.fill(false);
        cursor_ = 0;
        locked_ = false;
    }

    [[nodiscard]] bool select(std::size_t slot) noexcept
    {
        if (locked_ || slot >= kCombatCellCount) return false;
        cursor_ = slot;
        return true;
    }

    [[nodiscard]] bool assignCurrent(CombatAction action) noexcept
    {
        return assign(cursor_, action);
    }

    [[nodiscard]] bool assign(std::size_t slot, CombatAction action) noexcept
    {
        if (locked_ || slot >= kCombatCellCount || !validAction(action)) return false;
        actions_[slot] = action;
        assigned_[slot] = true;
        selectNextEmpty(slot);
        return true;
    }

    [[nodiscard]] bool lock() noexcept
    {
        if (locked_ || !complete()) return false;
        locked_ = true;
        return true;
    }

    [[nodiscard]] bool load(const Plan& plan) noexcept
    {
        if (locked_) return false;
        for (const CombatAction action : plan) {
            if (!validAction(action)) return false;
        }
        actions_ = plan;
        assigned_.fill(true);
        cursor_ = kCombatCellCount - 1;
        locked_ = true;
        return true;
    }

    [[nodiscard]] bool assigned(std::size_t slot) const noexcept
    {
        return slot < kCombatCellCount && assigned_[slot];
    }

    [[nodiscard]] bool unassign(std::size_t slot) noexcept
    {
        if (locked_ || slot >= kCombatCellCount || !assigned_[slot]) return false;
        assigned_[slot] = false;
        actions_[slot] = CombatAction::Guard;
        cursor_ = slot;
        return true;
    }

    [[nodiscard]] bool complete() const noexcept
    {
        return std::all_of(assigned_.begin(), assigned_.end(),
                           [](bool value) { return value; });
    }

    [[nodiscard]] std::size_t filledCount() const noexcept
    {
        return static_cast<std::size_t>(
            std::count(assigned_.begin(), assigned_.end(), true));
    }

    [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }
    [[nodiscard]] bool locked() const noexcept { return locked_; }
    [[nodiscard]] const Plan& actions() const noexcept { return actions_; }
    [[nodiscard]] CombatAction action(std::size_t slot) const noexcept
    {
        return slot < kCombatCellCount ? actions_[slot] : CombatAction::Guard;
    }

private:
    Plan actions_{};
    std::array<bool, kCombatCellCount> assigned_{};
    std::size_t cursor_ = 0;
    bool locked_ = false;

    [[nodiscard]] static constexpr bool validAction(CombatAction action) noexcept
    {
        return action == CombatAction::Hand ||
               action == CombatAction::Foot ||
               action == CombatAction::Guard;
    }

    void selectNextEmpty(std::size_t after) noexcept
    {
        for (std::size_t offset = 1; offset <= kCombatCellCount; ++offset) {
            const std::size_t candidate = (after + offset) % kCombatCellCount;
            if (!assigned_[candidate]) {
                cursor_ = candidate;
                return;
            }
        }
        cursor_ = after;
    }
};

} // namespace potreby
