#include "procedural_combat_authoring.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace potreby {
namespace {
constexpr CombatHitboxProfile kHandProfile{22, 88, 68, 122, 6, 4};
constexpr CombatHitboxProfile kFootProfile{22, 148, 6, 62, 10, 5};

class SeededRandom {
public:
    explicit SeededRandom(std::uint32_t seed) noexcept
        : state_(seed == 0 ? 0x50545242u : seed) {}

    [[nodiscard]] std::uint32_t next() noexcept
    {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return state_;
    }

    [[nodiscard]] std::uint32_t bounded(std::uint32_t bound) noexcept
    {
        if (bound <= 1u) return 0u;
        const std::uint32_t threshold = static_cast<std::uint32_t>(-bound) % bound;
        for (;;) {
            const std::uint32_t value = next();
            if (value >= threshold) return value % bound;
        }
    }

private:
    std::uint32_t state_;
};

[[nodiscard]] bool valid_action(CombatAction action) noexcept
{
    return action == CombatAction::Hand || action == CombatAction::Foot ||
           action == CombatAction::Guard;
}

[[nodiscard]] int clamp_percent(int value) noexcept
{
    return std::clamp(value, 0, 100);
}

[[nodiscard]] int action_index(CombatAction action) noexcept
{
    return static_cast<int>(action);
}


[[nodiscard]] int counter_adjustment(CombatAction candidate,
                                     const std::array<int, 3>& observed,
                                     int adaptation) noexcept
{
    if (adaptation <= 0) return 0;
    const int total = std::max(1, observed[0] + observed[1] + observed[2]);
    int pressure = 0;
    if (candidate == CombatAction::Guard) pressure = observed[action_index(CombatAction::Hand)];
    else if (candidate == CombatAction::Hand) pressure = observed[action_index(CombatAction::Foot)];
    else pressure = observed[action_index(CombatAction::Guard)];
    return (pressure * adaptation * 36) / (total * 100);
}

} // namespace

CombatHitboxProfile combat_hitbox_profile(CombatAction action) noexcept
{
    if (action == CombatAction::Foot) return kFootProfile;
    if (action == CombatAction::Hand) return kHandProfile;
    return {0, 0, 0, 0, 0, 0};
}

CombatAabb build_attack_hitbox(CombatAction action, int x,
                               int facing, int jump_height) noexcept
{
    const CombatHitboxProfile profile = combat_hitbox_profile(action);
    if (profile.reach <= 0 || (facing != -1 && facing != 1)) return {};
    const int first = x + facing * profile.forward_offset;
    const int last = x + facing * profile.reach;
    return {std::min(first, last), std::max(first, last),
            jump_height + profile.bottom_offset,
            jump_height + profile.top_offset};
}

CombatAabb build_fighter_hurtbox(int x, int jump_height,
                                 int half_width, int body_height) noexcept
{
    const int safe_half_width = std::max(0, half_width);
    const int safe_height = std::max(0, body_height);
    return {x - safe_half_width, x + safe_half_width,
            jump_height, jump_height + safe_height};
}

bool combat_aabb_overlaps(const CombatAabb& first,
                          const CombatAabb& second) noexcept
{
    return first.left < second.right && first.right > second.left &&
           first.bottom < second.top && first.top > second.bottom;
}

bool combat_swept_aabb_overlaps(const CombatAabb& previous,
                                const CombatAabb& current,
                                const CombatAabb& target) noexcept
{
    // A conservative swept bound closes the tunnelling gap for fast authoring attacks without changing the discrete 60 Hz simulation contract.
    const CombatAabb swept{
        std::min(previous.left, current.left),
        std::max(previous.right, current.right),
        std::min(previous.bottom, current.bottom),
        std::max(previous.top, current.top)
    };
    return combat_aabb_overlaps(swept, target);
}

std::uint32_t SmartCombatRandomizer::plan_checksum(
    const ProceduralCombat::Plan& plan) noexcept
{
    std::uint32_t hash = 2166136261u;
    for (const CombatAction action : plan) {
        hash ^= static_cast<std::uint32_t>(action);
        hash *= 16777619u;
    }
    return hash;
}

ProceduralRoundBlueprint SmartCombatRandomizer::build_round(
    const CombatTacticalProfile& requested_profile,
    int own_health_percent,
    int opponent_health_percent,
    int difficulty,
    std::uint32_t seed,
    const ProceduralCombat::Plan* observed_opponent_plan)
{
    const auto in_range = [](int value) { return value >= 0 && value <= 100; };
    if (!in_range(requested_profile.aggression) ||
        !in_range(requested_profile.discipline) ||
        !in_range(requested_profile.range_control) ||
        !in_range(requested_profile.combo_bias) ||
        !in_range(requested_profile.adaptation) ||
        difficulty < 0 || difficulty > 2) {
        throw std::invalid_argument("Invalid smart combat randomizer profile");
    }

    const int own_hp = clamp_percent(own_health_percent);
    const int opponent_hp = clamp_percent(opponent_health_percent);
    const int adaptation = difficulty == 0 ? 0 :
        requested_profile.adaptation * (difficulty == 1 ? 60 : 100) / 100;
    std::array<int, 3> observed{};
    if (observed_opponent_plan != nullptr) {
        for (const CombatAction action : *observed_opponent_plan) {
            if (!valid_action(action)) {
                throw std::invalid_argument("Observed opponent plan contains an unknown action");
            }
            ++observed[action_index(action)];
        }
    }

    CombatTacticalProfile profile = requested_profile;
    if (own_hp < 35) {
        profile.discipline = std::min(100, profile.discipline + (35 - own_hp));
        profile.aggression = std::max(5, profile.aggression - (35 - own_hp) / 2);
    }
    if (opponent_hp < 30) {
        profile.aggression = std::min(100, profile.aggression + (30 - opponent_hp));
        profile.combo_bias = std::min(100, profile.combo_bias + 15);
    }

    SeededRandom random(seed);
    ProceduralRoundBlueprint result{};
    result.seed = seed == 0 ? 0x50545242u : seed;
    std::array<int, 3> own_counts{};

    for (std::size_t slot = 0; slot < result.actions.size(); ++slot) {
        const int previous = slot > 0 ? action_index(result.actions[slot - 1]) : -1;
        const int before_previous = slot > 1 ? action_index(result.actions[slot - 2]) : -1;
        std::array<int, 3> weights{};
        weights[0] = 18 + profile.aggression * 2 / 3 + profile.combo_bias / 5;
        weights[1] = 16 + profile.range_control * 2 / 3 + profile.combo_bias / 6;
        weights[2] = 12 + profile.discipline * 2 / 3;

        // Fight-state priorities: preserve health while behind, close the match
        // when ahead, but never let a defensive loop dominate the whole plan.
        if (own_hp < 35) weights[2] += (35 - own_hp) * 2;
        if (opponent_hp < 30) {
            weights[0] += (30 - opponent_hp) * 2;
            weights[1] += (30 - opponent_hp);
        }
        if (slot > 0 && previous == action_index(CombatAction::Hand) &&
            profile.combo_bias >= 35) weights[1] += profile.combo_bias / 3;
        if (slot > 0 && previous == action_index(CombatAction::Foot) &&
            profile.combo_bias >= 35) weights[0] += profile.combo_bias / 3;

        if (adaptation > 0 && observed_opponent_plan != nullptr) {
            for (int action = 0; action < 3; ++action) {
                weights[static_cast<std::size_t>(action)] += counter_adjustment(
                    static_cast<CombatAction>(action), observed, adaptation);
            }
        }

        if (previous >= 0) weights[static_cast<std::size_t>(previous)] /= 2;
        if (previous >= 0 && previous == before_previous) {
            weights[static_cast<std::size_t>(previous)] = 0;
        }
        // Keep Guard useful, not a no-op: cap it to one third of the generated
        // sequence once the plan already contains two defensive commitments.
        if (own_counts[2] >= 3) weights[2] = 0;

        int total_weight = 0;
        for (int& weight : weights) {
            weight = std::max(0, weight);
            total_weight += weight;
        }
        if (total_weight <= 0) {
            weights = {1, 1, 1};
            if (previous >= 0) weights[static_cast<std::size_t>(previous)] = 0;
            total_weight = weights[0] + weights[1] + weights[2];
        }

        int roll = static_cast<int>(random.bounded(static_cast<std::uint32_t>(total_weight)));
        int selected = 0;
        for (; selected < 2; ++selected) {
            if (roll < weights[static_cast<std::size_t>(selected)]) break;
            roll -= weights[static_cast<std::size_t>(selected)];
        }
        result.actions[slot] = static_cast<CombatAction>(selected);
        ++own_counts[static_cast<std::size_t>(selected)];
    }

    // A usable plan always offers at least one offensive answer and avoids a
    // degenerate all-Guard result, while retaining the deterministic seed.
    if (own_counts[0] + own_counts[1] == 0) result.actions[3] = CombatAction::Hand;
    if (own_counts[2] == 0 && own_hp < 25) result.actions[6] = CombatAction::Guard;

    result.checksum = plan_checksum(result.actions);
    if (own_hp < 35) result.intent = "SURVIVE_AND_PUNISH";
    else if (opponent_hp < 30) result.intent = "CLOSE_OUT";
    else if (adaptation > 0 && observed_opponent_plan != nullptr) result.intent = "COUNTER_READ";
    else result.intent = "BALANCED_PRESSURE";
    return result;
}

} // namespace potreby
