#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace potreby {

struct CombatAabb {
    int left = 0;
    int right = 0;
    int bottom = 0;
    int top = 0;
};

struct CombatHitboxProfile {
    int forward_offset = 22;
    int reach = 0;
    int bottom_offset = 0;
    int top_offset = 0;
    int startup_ticks = 0;
    int active_ticks = 0;
};

[[nodiscard]] CombatHitboxProfile combat_hitbox_profile(CombatAction action) noexcept;
[[nodiscard]] CombatAabb build_attack_hitbox(CombatAction action, int x,
                                              int facing, int jump_height) noexcept;
[[nodiscard]] CombatAabb build_fighter_hurtbox(int x, int jump_height,
                                                int half_width = 24,
                                                int body_height = 136) noexcept;
[[nodiscard]] bool combat_aabb_overlaps(const CombatAabb& first,
                                        const CombatAabb& second) noexcept;
[[nodiscard]] bool combat_swept_aabb_overlaps(const CombatAabb& previous,
                                              const CombatAabb& current,
                                              const CombatAabb& target) noexcept;

struct CombatTacticalProfile {
    int aggression = 55;
    int discipline = 50;
    int range_control = 50;
    int combo_bias = 50;
    int adaptation = 50;
};

struct ProceduralRoundBlueprint {
    ProceduralCombat::Plan actions{};
    std::uint32_t seed = 0;
    std::uint32_t checksum = 0;
    std::string intent;
};

class SmartCombatRandomizer {
public:
    // observed_opponent_plan is a read of the opponent's previous public plan,
    // not hidden input. The same seed and inputs always produce the same plan.
    [[nodiscard]] static ProceduralRoundBlueprint build_round(
        const CombatTacticalProfile& profile,
        int own_health_percent,
        int opponent_health_percent,
        int difficulty,
        std::uint32_t seed,
        const ProceduralCombat::Plan* observed_opponent_plan = nullptr);

    [[nodiscard]] static std::uint32_t plan_checksum(
        const ProceduralCombat::Plan& plan) noexcept;
};

} // namespace potreby
