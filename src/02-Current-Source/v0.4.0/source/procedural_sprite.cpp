#include "procedural_sprite.hpp"

#include <algorithm>
#include <cmath>

namespace potreby {
namespace {

[[nodiscard]] float smoothstep(float value) noexcept
{
    const float t = std::clamp(value, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

[[nodiscard]] SpritePoint point(float x, float y) noexcept { return {x, y}; }

[[nodiscard]] std::size_t index(SpriteJoint joint) noexcept
{
    return static_cast<std::size_t>(joint);
}

void set_joint(ProceduralPose& pose, SpriteJoint joint,
               float x, float y) noexcept
{
    pose.joints[index(joint)] = point(x, y);
}

[[nodiscard]] ProceduralPose make_pose(CombatMotion motion,
                                       CombatAction action,
                                       double phase,
                                       int attack_elapsed,
                                       int startup,
                                       int active,
                                       int recovery) noexcept
{
    ProceduralPose pose{};
    const float cycle = static_cast<float>(phase * 2.0);
    const float stride = std::sin(cycle) * 8.0f;
    const float lift = std::max(0.0f, std::sin(cycle)) * 5.0f;

    float lean = 0.0f;
    float arm_front_x = 27.0f;
    float arm_front_y = 78.0f;
    float arm_back_x = -29.0f;
    float arm_back_y = 80.0f;
    float leg_front_x = 18.0f;
    float leg_back_x = -18.0f;
    float leg_front_y = 0.0f;
    float leg_back_y = 0.0f;
    float squash = 1.0f;

    switch (motion) {
    case CombatMotion::Idle:
        lean = std::sin(cycle * 0.5f) * 1.5f;
        arm_front_y += std::sin(cycle) * 2.0f;
        arm_back_y -= std::sin(cycle) * 2.0f;
        break;
    case CombatMotion::Advancing:
        lean = 8.0f;
        leg_front_x += stride;
        leg_back_x -= stride;
        leg_front_y = lift;
        leg_back_y = std::max(0.0f, -std::sin(cycle) * 3.0f);
        arm_front_x += stride * 0.45f;
        arm_back_x -= stride * 0.45f;
        break;
    case CombatMotion::Retreating:
        lean = -7.0f;
        leg_front_x -= stride * 0.65f;
        leg_back_x += stride * 0.65f;
        arm_front_x -= 4.0f;
        arm_back_x += 3.0f;
        break;
    case CombatMotion::Jumping:
        lean = 2.0f;
        leg_front_x = 22.0f;
        leg_back_x = -22.0f;
        leg_front_y = 10.0f;
        leg_back_y = 15.0f;
        arm_front_y = 93.0f;
        arm_back_y = 96.0f;
        break;
    case CombatMotion::Attacking: {
        const int total = std::max(1, startup + active + recovery);
        const float t = static_cast<float>(std::clamp(attack_elapsed, 0, total)) /
                        static_cast<float>(total);
        const float active_start = static_cast<float>(std::max(0, startup)) /
                                   static_cast<float>(total);
        const float active_end = static_cast<float>(std::max(0, startup + active)) /
                                 static_cast<float>(total);
        if (action == CombatAction::Hand) {
            const float extension = t < active_start
                ? smoothstep(t / std::max(0.01f, active_start))
                : t < active_end ? 1.0f
                : 1.0f - smoothstep((t - active_end) /
                    std::max(0.01f, 1.0f - active_end));
            lean = 11.0f * extension;
            arm_front_x = 58.0f + 35.0f * extension;
            arm_front_y = 82.0f - 5.0f * extension;
            arm_back_x = -23.0f;
            arm_back_y = 91.0f;
        } else {
            const float extension = t < active_start
                ? smoothstep(t / std::max(0.01f, active_start))
                : t < active_end ? 1.0f
                : 1.0f - smoothstep((t - active_end) /
                    std::max(0.01f, 1.0f - active_end));
            lean = 4.0f * extension;
            leg_front_x = 28.0f + 42.0f * extension;
            leg_front_y = 23.0f * extension;
            arm_front_x = 39.0f;
            arm_front_y = 91.0f;
        }
        break;
    }
    case CombatMotion::Guarding:
        lean = -3.0f;
        arm_front_x = 18.0f;
        arm_front_y = 111.0f;
        arm_back_x = -13.0f;
        arm_back_y = 102.0f;
        squash = 0.96f;
        break;
    case CombatMotion::Hitstun:
        lean = -14.0f;
        arm_front_x = 44.0f;
        arm_front_y = 112.0f;
        arm_back_x = -47.0f;
        arm_back_y = 105.0f;
        leg_front_x = 26.0f;
        leg_back_x = -28.0f;
        break;
    case CombatMotion::Knockout:
        lean = -25.0f;
        squash = 0.72f;
        arm_front_x = 53.0f;
        arm_front_y = 42.0f;
        arm_back_x = -55.0f;
        arm_back_y = 39.0f;
        leg_front_x = 42.0f;
        leg_back_x = -38.0f;
        leg_front_y = 5.0f;
        leg_back_y = 3.0f;
        break;
    }

    pose.torso_lean = lean;
    pose.body_scale_y = squash;
    const float head_x = lean * 0.32f;
    set_joint(pose, SpriteJoint::Head, head_x, 139.0f);
    set_joint(pose, SpriteJoint::Neck, lean * 0.55f, 111.0f);
    set_joint(pose, SpriteJoint::ShoulderBack, -23.0f + lean * 0.6f, 100.0f);
    set_joint(pose, SpriteJoint::ElbowBack, arm_back_x - 12.0f, arm_back_y - 23.0f);
    set_joint(pose, SpriteJoint::HandBack, arm_back_x, arm_back_y);
    set_joint(pose, SpriteJoint::ShoulderFront, 22.0f + lean * 0.6f, 100.0f);
    set_joint(pose, SpriteJoint::ElbowFront, arm_front_x - 12.0f, arm_front_y - 21.0f);
    set_joint(pose, SpriteJoint::HandFront, arm_front_x, arm_front_y);
    set_joint(pose, SpriteJoint::HipBack, -13.0f + lean * 0.3f, 45.0f);
    set_joint(pose, SpriteJoint::KneeBack, leg_back_x - 1.0f, 22.0f + leg_back_y);
    set_joint(pose, SpriteJoint::FootBack, leg_back_x - 4.0f, leg_back_y);
    set_joint(pose, SpriteJoint::HipFront, 13.0f + lean * 0.3f, 45.0f);
    set_joint(pose, SpriteJoint::KneeFront, leg_front_x + 2.0f, 22.0f + leg_front_y);
    set_joint(pose, SpriteJoint::FootFront, leg_front_x + 4.0f, leg_front_y);
    return pose;
}

[[nodiscard]] SpritePoint mix_point(SpritePoint from, SpritePoint to,
                                    float weight) noexcept
{
    return {from.x + (to.x - from.x) * weight,
            from.y + (to.y - from.y) * weight};
}

[[nodiscard]] SpritePrimitive make_line(SpritePoint first, SpritePoint second,
                                        SpriteColorRole color,
                                        float thickness) noexcept
{
    SpritePrimitive primitive{};
    primitive.kind = SpritePrimitiveKind::Line;
    primitive.color = color;
    primitive.first = first;
    primitive.second = second;
    primitive.thickness = thickness;
    return primitive;
}

[[nodiscard]] SpritePrimitive make_circle(SpritePoint center, float radius,
                                          SpriteColorRole color) noexcept
{
    SpritePrimitive primitive{};
    primitive.kind = SpritePrimitiveKind::Circle;
    primitive.color = color;
    primitive.first = center;
    primitive.radius = radius;
    return primitive;
}

[[nodiscard]] SpritePrimitive make_polygon(
    const std::array<SpritePoint, 5>& points, std::size_t count,
    SpriteColorRole color) noexcept
{
    SpritePrimitive primitive{};
    primitive.kind = SpritePrimitiveKind::Polygon;
    primitive.color = color;
    primitive.points = points;
    primitive.point_count = std::min(count, primitive.points.size());
    return primitive;
}

} // namespace

void ProceduralAnimationMixer::reset(CombatMotion motion) noexcept
{
    motion_ = motion;
    action_ = CombatAction::Hand;
    attack_elapsed_ticks_ = -1;
    startup_ticks_ = 0;
    active_ticks_ = 0;
    recovery_ticks_ = 0;
    phase_ = 0.0;
    blend_elapsed_ = blend_duration_;
    previous_pose_ = make_pose(motion_, action_, phase_, -1, 0, 0, 0);
    current_pose_ = previous_pose_;
}

void ProceduralAnimationMixer::set_state(CombatMotion motion,
                                         CombatAction action,
                                         int attack_elapsed_ticks,
                                         int startup_ticks,
                                         int active_ticks,
                                         int recovery_ticks) noexcept
{
    const bool changed = motion_ != motion || action_ != action ||
        (motion == CombatMotion::Attacking &&
         attack_elapsed_ticks_ < 0 && attack_elapsed_ticks >= 0);
    motion_ = motion;
    action_ = action;
    attack_elapsed_ticks_ = attack_elapsed_ticks;
    startup_ticks_ = std::max(0, startup_ticks);
    active_ticks_ = std::max(0, active_ticks);
    recovery_ticks_ = std::max(0, recovery_ticks);
    if (changed) {
        previous_pose_ = current_pose_;
        blend_elapsed_ = 0.0f;
    }
}

void ProceduralAnimationMixer::advance(double elapsed_seconds) noexcept
{
    if (!std::isfinite(elapsed_seconds) || elapsed_seconds <= 0.0) return;
    const double bounded = std::min(elapsed_seconds, 0.25);
    phase_ += bounded;
    const ProceduralPose target = evaluate_pose();
    blend_elapsed_ = std::min(blend_duration_,
        blend_elapsed_ + static_cast<float>(bounded));
    const float weight = smoothstep(blend_elapsed_ / blend_duration_);
    for (std::size_t i = 0; i < current_pose_.joints.size(); ++i) {
        current_pose_.joints[i] = mix_point(previous_pose_.joints[i], target.joints[i], weight);
    }
    current_pose_.torso_lean = previous_pose_.torso_lean +
        (target.torso_lean - previous_pose_.torso_lean) * weight;
    current_pose_.body_scale_y = previous_pose_.body_scale_y +
        (target.body_scale_y - previous_pose_.body_scale_y) * weight;
    if (blend_elapsed_ >= blend_duration_) {
        previous_pose_ = target;
        current_pose_ = target;
    }
}

const ProceduralPose& ProceduralAnimationMixer::pose() const noexcept
{
    return current_pose_;
}

float ProceduralAnimationMixer::blend_weight() const noexcept
{
    return smoothstep(blend_elapsed_ / blend_duration_);
}

CombatMotion ProceduralAnimationMixer::motion() const noexcept { return motion_; }

ProceduralPose ProceduralAnimationMixer::evaluate_pose() const noexcept
{
    return make_pose(motion_, action_, phase_, attack_elapsed_ticks_,
                     startup_ticks_, active_ticks_, recovery_ticks_);
}

std::vector<SpritePrimitive> ProceduralSpriteBuilder::build(
    const ProceduralPose& pose, int character_motif)
{
    const auto joint = [&](SpriteJoint which) { return pose.joints[index(which)]; };
    const SpritePoint head = joint(SpriteJoint::Head);
    const SpritePoint shoulder_back = joint(SpriteJoint::ShoulderBack);
    const SpritePoint shoulder_front = joint(SpriteJoint::ShoulderFront);
    const SpritePoint hip_back = joint(SpriteJoint::HipBack);
    const SpritePoint hip_front = joint(SpriteJoint::HipFront);
    const SpritePoint neck = joint(SpriteJoint::Neck);
    const auto torso_point = [&](SpritePoint source) {
        return point(source.x, 45.0f + (source.y - 45.0f) * pose.body_scale_y);
    };

    std::vector<SpritePrimitive> output;
    output.reserve(28);
    output.push_back(make_polygon({torso_point(shoulder_back), torso_point(shoulder_front),
        torso_point(point(hip_front.x + 8.0f, hip_front.y - 3.0f)),
        torso_point(point(hip_back.x - 8.0f, hip_back.y - 3.0f)), {}},
        4, SpriteColorRole::Body));
    output.push_back(make_line(neck, shoulder_back, SpriteColorRole::Outline, 12.0f));
    output.push_back(make_line(neck, shoulder_front, SpriteColorRole::Outline, 12.0f));

    output.push_back(make_line(shoulder_back, joint(SpriteJoint::ElbowBack),
                               SpriteColorRole::Outline, 13.0f));
    output.push_back(make_line(joint(SpriteJoint::ElbowBack), joint(SpriteJoint::HandBack),
                               SpriteColorRole::Outline, 12.0f));
    output.push_back(make_line(shoulder_front, joint(SpriteJoint::ElbowFront),
                               SpriteColorRole::Outline, 14.0f));
    output.push_back(make_line(joint(SpriteJoint::ElbowFront), joint(SpriteJoint::HandFront),
                               SpriteColorRole::Outline, 13.0f));

    output.push_back(make_line(hip_back, joint(SpriteJoint::KneeBack),
                               SpriteColorRole::Outline, 17.0f));
    output.push_back(make_line(joint(SpriteJoint::KneeBack), joint(SpriteJoint::FootBack),
                               SpriteColorRole::Outline, 16.0f));
    output.push_back(make_line(hip_front, joint(SpriteJoint::KneeFront),
                               SpriteColorRole::Outline, 18.0f));
    output.push_back(make_line(joint(SpriteJoint::KneeFront), joint(SpriteJoint::FootFront),
                               SpriteColorRole::Outline, 16.0f));

    output.push_back(make_circle(head, 18.0f, SpriteColorRole::Skin));
    output.push_back(make_circle(point(head.x, head.y + 8.0f), 19.0f,
        character_motif == 6 ? SpriteColorRole::Outline : SpriteColorRole::Accent));
    output.push_back(make_circle(joint(SpriteJoint::HandBack), 7.5f, SpriteColorRole::Accent));
    output.push_back(make_circle(joint(SpriteJoint::HandFront), 8.5f, SpriteColorRole::Accent));
    output.push_back(make_circle(joint(SpriteJoint::FootBack), 8.0f, SpriteColorRole::Accent));
    output.push_back(make_circle(joint(SpriteJoint::FootFront), 8.0f, SpriteColorRole::Accent));

    // Every roster entry gets a compact silhouette accent; runtime motif, not a source-art statement.
    const float ornament = static_cast<float>((character_motif % 5 + 5) % 5);
    const SpritePoint ornament_left = point(head.x - 12.0f - ornament, head.y + 12.0f);
    const SpritePoint ornament_right = point(head.x + 12.0f + ornament, head.y + 12.0f);
    output.push_back(make_line(ornament_left, ornament_right,
                               SpriteColorRole::Accent, 4.0f));
    output.push_back(make_line(point(-17.0f, 62.0f), point(18.0f, 58.0f),
                               SpriteColorRole::Accent, 5.0f));
    return output;
}

} // namespace potreby
