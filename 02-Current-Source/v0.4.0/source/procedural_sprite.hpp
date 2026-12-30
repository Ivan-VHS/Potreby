#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <vector>

namespace potreby {

struct SpritePoint {
    float x = 0.0f;
    float y = 0.0f;
    bool operator==(const SpritePoint&) const = default;
};

enum class SpriteJoint : std::size_t {
    Head, Neck,
    ShoulderBack, ElbowBack, HandBack,
    ShoulderFront, ElbowFront, HandFront,
    HipBack, KneeBack, FootBack,
    HipFront, KneeFront, FootFront,
    Count
};

struct ProceduralPose {
    std::array<SpritePoint, static_cast<std::size_t>(SpriteJoint::Count)> joints{};
    float torso_lean = 0.0f;
    float body_scale_y = 1.0f;
};

enum class SpritePrimitiveKind : std::uint8_t { Line, Circle, Polygon };
enum class SpriteColorRole : std::uint8_t { Outline, Body, Accent, Skin };

struct SpritePrimitive {
    SpritePrimitiveKind kind = SpritePrimitiveKind::Line;
    SpriteColorRole color = SpriteColorRole::Body;
    SpritePoint first{};
    SpritePoint second{};
    std::array<SpritePoint, 5> points{};
    std::size_t point_count = 0;
    float radius = 0.0f;
    float thickness = 1.0f;
    bool operator==(const SpritePrimitive&) const = default;
};

class ProceduralAnimationMixer {
public:
    void reset(CombatMotion motion = CombatMotion::Idle) noexcept;
    void set_state(CombatMotion motion, CombatAction action,
                   int attack_elapsed_ticks, int startup_ticks,
                   int active_ticks, int recovery_ticks) noexcept;
    void advance(double elapsed_seconds) noexcept;
    [[nodiscard]] const ProceduralPose& pose() const noexcept;
    [[nodiscard]] float blend_weight() const noexcept;
    [[nodiscard]] CombatMotion motion() const noexcept;

private:
    CombatMotion motion_ = CombatMotion::Idle;
    CombatAction action_ = CombatAction::Hand;
    int attack_elapsed_ticks_ = -1;
    int startup_ticks_ = 0;
    int active_ticks_ = 0;
    int recovery_ticks_ = 0;
    double phase_ = 0.0;
    float blend_elapsed_ = 0.12f;
    float blend_duration_ = 0.12f;
    ProceduralPose previous_pose_{};
    ProceduralPose current_pose_{};

    [[nodiscard]] ProceduralPose evaluate_pose() const noexcept;
};

class ProceduralSpriteBuilder {
public:
    [[nodiscard]] static std::vector<SpritePrimitive> build(
        const ProceduralPose& pose, int character_motif);
};

} // namespace potreby
