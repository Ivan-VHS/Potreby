#pragma once

#include "combat_systems.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace potreby {

inline constexpr std::size_t kCombatCellCount = 8;
inline constexpr int kCombatTicksPerSecond = 60;
inline constexpr std::uint32_t kDefaultCombatSeed = 0x50545242u;

enum class CombatAction : std::uint8_t { Hand = 0, Foot = 1, Guard = 2 };
enum class FramePhase : std::uint8_t { Startup, Active, Recovery, Neutral };
enum class LensProfileKind : std::uint8_t { Helios, Industar };

struct CellSlot {
    CombatAction action = CombatAction::Guard;
    std::uint16_t randomizer_weight_permille = 1000;
    std::uint8_t cancel_window_ticks = 0;
    bool forced_reversal = false;
};

struct CombatPlan {
    std::array<CellSlot, kCombatCellCount> cells{};
    bool locked = true;
};

// The bridge carries deterministic state from plan drafting into execution.
struct RoundBridge {
    std::uint32_t seed = kDefaultCombatSeed;
    std::int32_t meter_remaining = 1000;
    std::uint8_t repeated_action_count = 0;
    std::uint16_t damage_scaling_permille = 1000;
    std::uint8_t next_slot = 0;
    std::uint32_t random_state = kDefaultCombatSeed;
};

struct PlannedRound {
    CombatPlan plan{};
    RoundBridge bridge{};
};

struct PlanContext {
    std::array<CombatAction, kCombatCellCount> opponent_plan{};
    std::uint8_t difficulty = 1; // 1 readable, 2 adaptive, 3 tactical.
    std::int32_t distance_units = 160;
    std::int32_t meter = 1000;
    std::int32_t stamina = 100;
    bool opponent_attacking = false;
};

struct FrameData {
    std::uint8_t startup_ticks = 0;
    std::uint8_t active_ticks = 0;
    std::uint8_t recovery_ticks = 0;
    std::uint8_t cancel_window_ticks = 0;
};

struct CollisionBox {
    std::int32_t left = 0;
    std::int32_t top = 0;
    std::int32_t right = 0;
    std::int32_t bottom = 0;
};

struct CollisionContact {
    std::int8_t normal_x = 0;
    std::int8_t normal_y = 0;
    std::int32_t penetration = 0;
};

struct LensProfile {
    LensProfileKind kind = LensProfileKind::Helios;
    std::uint16_t bokeh_knockdown_threshold_permille = 720;
    std::uint16_t vignette_radius_permille = 900;
    std::uint16_t vignette_strength_permille = 150;
    std::uint8_t chromatic_shift_limit_pixels = 1;
};

struct ImpactOpticsCue {
    bool enable_bokeh = false;
    std::uint16_t vignette_radius_permille = 1000;
    std::uint16_t vignette_strength_permille = 0;
    std::uint8_t chromatic_shift_pixels = 0;
};

struct BalanceReport {
    std::array<std::uint16_t, 3> action_share_permille{};
    CombatAction most_used_action = CombatAction::Guard;
    std::uint32_t selected_cells = 0;
    std::uint32_t hit_count = 0;
    std::uint32_t block_count = 0;
    std::uint32_t whiff_count = 0;
    std::uint64_t total_damage = 0;
    bool needs_review = false;
};

class CombatBalanceTelemetry {
public:
    void record_choice(CombatAction action) noexcept;
    void record_hit(CombatAction action, std::uint32_t damage) noexcept;
    void record_block() noexcept;
    void record_whiff(CombatAction action) noexcept;
    [[nodiscard]] BalanceReport report(std::uint16_t dominant_share_threshold_permille = 550) const noexcept;

private:
    std::array<std::uint32_t, 3> action_counts_{};
    std::array<std::uint64_t, 3> action_damage_{};
    std::uint32_t hit_count_ = 0;
    std::uint32_t block_count_ = 0;
    std::uint32_t whiff_count_ = 0;
    std::uint64_t total_damage_ = 0;
};

struct RoundSnapshot {
    std::uint32_t version = 1;
    std::uint64_t tick = 0;
    std::array<std::int32_t, 2> health{{1000, 1000}};
    std::array<PlannedRound, 2> players{};
};

class CombatPlanDirector {
public:
    [[nodiscard]] static PlannedRound from_actions(
        const std::array<CombatAction, kCombatCellCount>& actions,
        std::uint32_t seed = kDefaultCombatSeed,
        std::int32_t meter = 1000,
        std::uint16_t damage_scaling_permille = 1000);

    [[nodiscard]] static PlannedRound make_cpu_plan(
        const PlanContext& context, RoundBridge bridge);

    [[nodiscard]] static std::array<CombatAction, kCombatCellCount> actions(
        const CombatPlan& plan) noexcept;
    [[nodiscard]] static bool valid_action(CombatAction action) noexcept;
    [[nodiscard]] static bool valid_plan(const CombatPlan& plan) noexcept;
    [[nodiscard]] static bool valid_bridge(const RoundBridge& bridge) noexcept;
    [[nodiscard]] static bool valid_round(const PlannedRound& round) noexcept;
};

[[nodiscard]] FramePhase frame_phase_at(const FrameData& data, std::uint32_t elapsed_ticks) noexcept;
[[nodiscard]] bool cancel_window_open(const FrameData& data,
                                      std::uint32_t elapsed_ticks,
                                      bool has_buffered_input,
                                      bool changes_action) noexcept;
[[nodiscard]] std::optional<CollisionContact> detect_collision(
    const CollisionBox& first, const CollisionBox& second) noexcept;
[[nodiscard]] LensProfile make_lens_profile(LensProfileKind kind) noexcept;
[[nodiscard]] ImpactOpticsCue make_impact_optics_cue(
    const LensProfile& profile, std::uint16_t severity_permille,
    bool knockdown) noexcept;

[[nodiscard]] std::vector<std::uint8_t> serialize_snapshot(const RoundSnapshot& snapshot);
[[nodiscard]] bool deserialize_snapshot(std::span<const std::uint8_t> bytes,
                                         RoundSnapshot& snapshot,
                                         std::string* error = nullptr) noexcept;

} // namespace potreby
