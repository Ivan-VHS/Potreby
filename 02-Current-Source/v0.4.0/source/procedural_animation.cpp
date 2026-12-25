#include "procedural_animation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace potreby {
namespace {

constexpr std::size_t action_index(PoseAction action) noexcept
{
    return static_cast<std::size_t>(action);
}

constexpr std::size_t joint_index(PoseJoint joint) noexcept
{
    return static_cast<std::size_t>(joint);
}

PosePoint& joint(SkeletonPose& pose, PoseJoint name) noexcept
{
    return pose.joints[joint_index(name)];
}

const PosePoint& joint(const SkeletonPose& pose, PoseJoint name) noexcept
{
    return pose.joints[joint_index(name)];
}

std::int16_t bounded_coordinate(int value) noexcept
{
    return static_cast<std::int16_t>(std::clamp(value, -512, 512));
}

void shift_joint(SkeletonPose& pose, PoseJoint name, int dx, int dy) noexcept
{
    auto& point = joint(pose, name);
    point.x = bounded_coordinate(static_cast<int>(point.x) + dx);
    point.y = bounded_coordinate(static_cast<int>(point.y) + dy);
}

SkeletonPose pose_for_action(PoseAction action, int phase) noexcept
{
    SkeletonPose pose = make_neutral_skeleton_pose();
    const int sign = (phase % 2 == 0) ? 1 : -1;
    switch (action) {
    case PoseAction::Idle:
        shift_joint(pose, PoseJoint::Chest, 0, sign);
        shift_joint(pose, PoseJoint::Head, 0, -sign);
        pose.scale_y_permille = static_cast<std::uint16_t>(1000 + sign * 8);
        break;
    case PoseAction::Walk:
        shift_joint(pose, PoseJoint::LeftFoot, sign * 8, 0);
        shift_joint(pose, PoseJoint::RightFoot, -sign * 8, 0);
        shift_joint(pose, PoseJoint::LeftKnee, sign * 4, -2);
        shift_joint(pose, PoseJoint::RightKnee, -sign * 4, 2);
        shift_joint(pose, PoseJoint::LeftHand, -sign * 5, 2);
        shift_joint(pose, PoseJoint::RightHand, sign * 5, -2);
        pose.body_rotation_degrees = static_cast<std::int16_t>(sign * 3);
        break;
    case PoseAction::Dash:
        shift_joint(pose, PoseJoint::Head, 7, 1);
        shift_joint(pose, PoseJoint::Chest, 5, 4);
        shift_joint(pose, PoseJoint::Hip, 2, 1);
        shift_joint(pose, PoseJoint::LeftHand, 8, -8);
        shift_joint(pose, PoseJoint::RightHand, 12, -3);
        pose.scale_x_permille = 1080;
        pose.scale_y_permille = 940;
        pose.body_rotation_degrees = -8;
        break;
    case PoseAction::Jump:
        shift_joint(pose, PoseJoint::Hip, 0, -5);
        shift_joint(pose, PoseJoint::LeftKnee, -5, -13);
        shift_joint(pose, PoseJoint::RightKnee, 5, -16);
        shift_joint(pose, PoseJoint::LeftFoot, -8, -18);
        shift_joint(pose, PoseJoint::RightFoot, 7, -19);
        shift_joint(pose, PoseJoint::LeftHand, -5, -12);
        shift_joint(pose, PoseJoint::RightHand, 6, -14);
        pose.scale_y_permille = phase == 0 ? 1080 : 1020;
        break;
    case PoseAction::LightAttack:
        shift_joint(pose, PoseJoint::Chest, 4, 0);
        shift_joint(pose, PoseJoint::RightShoulder, 9, -2);
        shift_joint(pose, PoseJoint::RightElbow, 22, -6);
        shift_joint(pose, PoseJoint::RightHand, 36, -7);
        shift_joint(pose, PoseJoint::LeftHand, -4, -5);
        pose.body_rotation_degrees = -9;
        pose.scale_x_permille = 1040;
        break;
    case PoseAction::HeavyAttack:
        shift_joint(pose, PoseJoint::Hip, 3, 0);
        shift_joint(pose, PoseJoint::Chest, 7, -1);
        shift_joint(pose, PoseJoint::RightShoulder, 6, -15);
        shift_joint(pose, PoseJoint::RightElbow, 16, -27);
        shift_joint(pose, PoseJoint::RightHand, 25, -38);
        shift_joint(pose, PoseJoint::LeftHand, -6, -4);
        pose.body_rotation_degrees = -14;
        pose.scale_x_permille = 1090;
        pose.scale_y_permille = 960;
        break;
    case PoseAction::Guard:
        shift_joint(pose, PoseJoint::LeftHand, 12, -16);
        shift_joint(pose, PoseJoint::RightHand, -12, -16);
        shift_joint(pose, PoseJoint::LeftElbow, 6, -8);
        shift_joint(pose, PoseJoint::RightElbow, -6, -8);
        shift_joint(pose, PoseJoint::Hip, 0, 4);
        pose.scale_y_permille = 960;
        break;
    case PoseAction::Parry:
        shift_joint(pose, PoseJoint::LeftHand, 19, -20);
        shift_joint(pose, PoseJoint::RightHand, -2, -12);
        shift_joint(pose, PoseJoint::Chest, 2, -3);
        pose.body_rotation_degrees = -4;
        break;
    case PoseAction::HitReact:
        shift_joint(pose, PoseJoint::Head, -8, -2);
        shift_joint(pose, PoseJoint::Chest, -7, 2);
        shift_joint(pose, PoseJoint::LeftHand, -13, -9);
        shift_joint(pose, PoseJoint::RightHand, 1, -7);
        pose.scale_x_permille = 940;
        pose.scale_y_permille = 1060;
        pose.body_rotation_degrees = 10;
        break;
    case PoseAction::Knockdown:
        shift_joint(pose, PoseJoint::Head, 8, 47);
        shift_joint(pose, PoseJoint::Neck, 6, 40);
        shift_joint(pose, PoseJoint::Chest, 0, 30);
        shift_joint(pose, PoseJoint::Hip, -3, 24);
        shift_joint(pose, PoseJoint::LeftKnee, -9, 21);
        shift_joint(pose, PoseJoint::RightKnee, 11, 17);
        shift_joint(pose, PoseJoint::LeftFoot, -22, 24);
        shift_joint(pose, PoseJoint::RightFoot, 23, 20);
        shift_joint(pose, PoseJoint::LeftHand, -18, 16);
        shift_joint(pose, PoseJoint::RightHand, 23, 13);
        break;
    case PoseAction::Wakeup:
        shift_joint(pose, PoseJoint::Hip, 0, 12 - phase * 4);
        shift_joint(pose, PoseJoint::Chest, 0, 8 - phase * 3);
        shift_joint(pose, PoseJoint::LeftHand, -5 + phase * 2, -7);
        shift_joint(pose, PoseJoint::RightHand, 7 - phase * 2, -7);
        pose.scale_y_permille = static_cast<std::uint16_t>(950 + phase * 25);
        break;
    case PoseAction::Count:
        break;
    }
    return pose;
}

SkeletonPose interpolate_pose(const SkeletonPose& from,
                               const SkeletonPose& to,
                               std::uint32_t numerator,
                               std::uint32_t denominator) noexcept
{
    if (denominator == 0 || numerator >= denominator) return to;
    const auto blend = [numerator, denominator](int a, int b) {
        const std::int64_t result =
            static_cast<std::int64_t>(a) * (denominator - numerator) +
            static_cast<std::int64_t>(b) * numerator;
        return static_cast<int>(result / denominator);
    };

    SkeletonPose result{};
    for (std::size_t index = 0; index < kProceduralJointCount; ++index) {
        result.joints[index].x = bounded_coordinate(blend(
            from.joints[index].x, to.joints[index].x));
        result.joints[index].y = bounded_coordinate(blend(
            from.joints[index].y, to.joints[index].y));
    }
    result.scale_x_permille = static_cast<std::uint16_t>(std::clamp(
        blend(from.scale_x_permille, to.scale_x_permille), 100, 3000));
    result.scale_y_permille = static_cast<std::uint16_t>(std::clamp(
        blend(from.scale_y_permille, to.scale_y_permille), 100, 3000));
    result.body_rotation_degrees = static_cast<std::int16_t>(std::clamp(
        blend(from.body_rotation_degrees, to.body_rotation_degrees), -180, 180));
    return result;
}

struct Raster {
    ProceduralSprite sprite;

    void pixel(int x, int y, std::uint32_t color) noexcept
    {
        if (x < 0 || y < 0 || x >= sprite.width || y >= sprite.height) return;
        sprite.pixels[static_cast<std::size_t>(y) *
                      static_cast<std::size_t>(sprite.width) +
                      static_cast<std::size_t>(x)] = color;
    }

    void disk(int center_x, int center_y, int radius, std::uint32_t color) noexcept
    {
        const int squared = radius * radius;
        for (int y = -radius; y <= radius; ++y) {
            for (int x = -radius; x <= radius; ++x) {
                if (x * x + y * y <= squared) pixel(center_x + x, center_y + y, color);
            }
        }
    }

    void line(PosePoint first, PosePoint second, int thickness,
              std::uint32_t color) noexcept
    {
        const int dx = static_cast<int>(second.x) - first.x;
        const int dy = static_cast<int>(second.y) - first.y;
        const int steps = std::max(std::abs(dx), std::abs(dy));
        if (steps == 0) {
            disk(first.x, first.y, thickness / 2, color);
            return;
        }
        for (int step = 0; step <= steps; ++step) {
            const int x = static_cast<int>(first.x) + dx * step / steps;
            const int y = static_cast<int>(first.y) + dy * step / steps;
            disk(x, y, thickness / 2, color);
        }
    }
};

PosePoint transformed(const SkeletonPose& pose, PoseJoint name,
                      int width, int height) noexcept
{
    const auto& point = joint(pose, name);
    const int center_x = width / 2;
    const int floor_y = height * 7 / 8;
    const std::int64_t x_scaled = static_cast<std::int64_t>(point.x - 64) *
                                  pose.scale_x_permille / 1000;
    const std::int64_t y_scaled = static_cast<std::int64_t>(point.y - 112) *
                                  pose.scale_y_permille / 1000;
    return {
        bounded_coordinate(center_x + static_cast<int>(x_scaled)),
        bounded_coordinate(floor_y + static_cast<int>(y_scaled))
    };
}

void draw_bone(Raster& raster, PosePoint first, PosePoint second,
               const SpritePalette& palette, int width) noexcept
{
    raster.line(first, second, width + 4, palette.outline);
    raster.line(first, second, width, palette.primary);
}

void draw_joint(Raster& raster, PosePoint point, int radius,
                const SpritePalette& palette) noexcept
{
    raster.disk(point.x, point.y, radius + 2, palette.outline);
    raster.disk(point.x, point.y, radius, palette.secondary);
    raster.disk(point.x, point.y, std::max(1, radius / 2), palette.primary);
}

} // namespace

bool ProceduralAnimationSet::define_clip(PoseAction action,
                                         ProceduralAnimationClip clip_value,
                                         std::string* error)
{
    const auto fail = [error](const char* message) {
        if (error) *error = message;
        return false;
    };
    const auto index = action_index(action);
    if (index >= clips_.size()) return fail("invalid pose action");
    if (clip_value.id.empty()) return fail("animation clip id must not be empty");
    if (clip_value.frames.empty() || clip_value.frames.size() > 256)
        return fail("animation clip must contain 1..256 frames");
    for (const auto& frame : clip_value.frames) {
        if (frame.duration_ticks == 0)
            return fail("pose keyframe duration must be positive");
        if (frame.pose.scale_x_permille < 100 || frame.pose.scale_x_permille > 3000 ||
            frame.pose.scale_y_permille < 100 || frame.pose.scale_y_permille > 3000 ||
            frame.pose.body_rotation_degrees < -180 ||
            frame.pose.body_rotation_degrees > 180)
            return fail("pose transform is outside supported bounds");
        for (const auto& point : frame.pose.joints) {
            if (point.x < -512 || point.x > 512 || point.y < -512 || point.y > 512)
                return fail("joint coordinate is outside supported bounds");
        }
    }
    clips_[index] = std::move(clip_value);
    if (error) error->clear();
    return true;
}

const ProceduralAnimationClip* ProceduralAnimationSet::clip(PoseAction action) const noexcept
{
    const auto index = action_index(action);
    if (index >= clips_.size() || clips_[index].frames.empty()) return nullptr;
    return &clips_[index];
}

bool ProceduralAnimationSet::complete(PoseAction action) const noexcept
{
    const auto* sequence = clip(action);
    return sequence && sequence->frames.size() >= 2;
}

void ProceduralAnimator::bind(const ProceduralAnimationSet& animations) noexcept
{
    animations_ = &animations;
    action_ = PoseAction::Idle;
    previous_action_ = PoseAction::Idle;
    frame_tick_ = 0;
    previous_frame_tick_ = 0;
    blend_duration_ = 0;
    blend_elapsed_ = 0;
}

bool ProceduralAnimator::play(PoseAction action, std::uint16_t blend_ticks,
                              bool restart_if_same) noexcept
{
    if (!animations_ || !animations_->clip(action)) return false;
    if (action == action_ && !restart_if_same) return true;

    previous_action_ = action_;
    previous_frame_tick_ = frame_tick_;
    action_ = action;
    frame_tick_ = 0;
    blend_duration_ = blend_ticks;
    blend_elapsed_ = 0;
    return true;
}

void ProceduralAnimator::advance(std::uint32_t ticks) noexcept
{
    if (!animations_ || ticks == 0) return;
    frame_tick_ += ticks;
    if (blend_elapsed_ < blend_duration_) {
        const std::uint32_t next = static_cast<std::uint32_t>(blend_elapsed_) + ticks;
        blend_elapsed_ = static_cast<std::uint16_t>(
            std::min<std::uint32_t>(blend_duration_, next));
    }
    previous_frame_tick_ += ticks;
}

SkeletonPose ProceduralAnimator::sample_action(PoseAction action,
                                                std::uint32_t tick) const noexcept
{
    if (!animations_) return make_neutral_skeleton_pose();
    const auto* sequence = animations_->clip(action);
    if (!sequence || sequence->frames.empty()) return make_neutral_skeleton_pose();

    std::uint32_t total = 0;
    for (const auto& frame : sequence->frames) total += frame.duration_ticks;
    if (total == 0) return sequence->frames.front().pose;
    if (sequence->loop) tick %= total;
    else tick = std::min(tick, total - 1u);

    for (std::size_t index = 0; index < sequence->frames.size(); ++index) {
        const auto duration = sequence->frames[index].duration_ticks;
        if (tick < duration) {
            const auto& current = sequence->frames[index].pose;
            if (index + 1 < sequence->frames.size() || sequence->loop) {
                const std::size_t next_index = (index + 1) % sequence->frames.size();
                return interpolate_pose(current,
                    sequence->frames[next_index].pose, tick, duration);
            }
            return current;
        }
        tick -= duration;
    }
    return sequence->frames.back().pose;
}

SkeletonPose ProceduralAnimator::sample() const noexcept
{
    const auto current = sample_action(action_, frame_tick_);
    if (blend_duration_ == 0 || blend_elapsed_ >= blend_duration_)
        return current;
    const auto previous = sample_action(previous_action_, previous_frame_tick_);
    return interpolate_pose(previous, current, blend_elapsed_, blend_duration_);
}

PoseAction ProceduralAnimator::action() const noexcept { return action_; }
PoseAction ProceduralAnimator::previous_action() const noexcept { return previous_action_; }
std::uint32_t ProceduralAnimator::frame_tick() const noexcept { return frame_tick_; }
std::uint16_t ProceduralAnimator::blend_elapsed() const noexcept { return blend_elapsed_; }

bool ProceduralSprite::valid() const noexcept
{
    return width > 0 && height > 0 &&
        pixels.size() == static_cast<std::size_t>(width) *
                         static_cast<std::size_t>(height);
}

std::uint32_t ProceduralSprite::pixel(int x, int y) const noexcept
{
    if (!valid() || x < 0 || y < 0 || x >= width || y >= height) return 0;
    return pixels[static_cast<std::size_t>(y) *
                  static_cast<std::size_t>(width) +
                  static_cast<std::size_t>(x)];
}

ProceduralSprite ProceduralSpriteGenerator::render(const SkeletonPose& pose,
                                                    const SpritePalette& palette,
                                                    int width, int height)
{
    if (width < 16 || height < 16 || width > 2048 || height > 2048)
        return {};

    ProceduralSprite sprite{};
    sprite.width = width;
    sprite.height = height;
    sprite.pixels.assign(static_cast<std::size_t>(width) *
                         static_cast<std::size_t>(height), 0x00000000u);
    Raster raster{std::move(sprite)};

    const auto point = [&pose, width, height](PoseJoint name) {
        return transformed(pose, name, width, height);
    };
    const std::array<std::pair<PoseJoint, PoseJoint>, 11> bones{{
        {PoseJoint::Head, PoseJoint::Neck},
        {PoseJoint::Neck, PoseJoint::Chest},
        {PoseJoint::Chest, PoseJoint::Hip},
        {PoseJoint::Chest, PoseJoint::LeftShoulder},
        {PoseJoint::LeftShoulder, PoseJoint::LeftElbow},
        {PoseJoint::LeftElbow, PoseJoint::LeftHand},
        {PoseJoint::Chest, PoseJoint::RightShoulder},
        {PoseJoint::RightShoulder, PoseJoint::RightElbow},
        {PoseJoint::RightElbow, PoseJoint::RightHand},
        {PoseJoint::Hip, PoseJoint::LeftHip},
        {PoseJoint::Hip, PoseJoint::RightHip}
    }};
    for (const auto& bone : bones) {
        draw_bone(raster, point(bone.first), point(bone.second),
                  palette, std::max(2, width / 22));
    }
    const std::array<std::pair<PoseJoint, PoseJoint>, 4> legs{{
        {PoseJoint::LeftHip, PoseJoint::LeftKnee},
        {PoseJoint::LeftKnee, PoseJoint::LeftFoot},
        {PoseJoint::RightHip, PoseJoint::RightKnee},
        {PoseJoint::RightKnee, PoseJoint::RightFoot}
    }};
    for (const auto& bone : legs) {
        draw_bone(raster, point(bone.first), point(bone.second),
                  palette, std::max(3, width / 18));
    }

    const PosePoint chest = point(PoseJoint::Chest);
    const PosePoint hip = point(PoseJoint::Hip);
    raster.line({static_cast<std::int16_t>(chest.x - width / 10), chest.y},
                {static_cast<std::int16_t>(hip.x - width / 9), hip.y},
                std::max(5, width / 7), palette.outline);
    raster.line({static_cast<std::int16_t>(chest.x - width / 10), chest.y},
                {static_cast<std::int16_t>(hip.x - width / 9), hip.y},
                std::max(2, width / 10), palette.primary);
    raster.line({static_cast<std::int16_t>(chest.x + width / 10), chest.y},
                {static_cast<std::int16_t>(hip.x + width / 9), hip.y},
                std::max(5, width / 7), palette.outline);
    raster.line({static_cast<std::int16_t>(chest.x + width / 10), chest.y},
                {static_cast<std::int16_t>(hip.x + width / 9), hip.y},
                std::max(2, width / 10), palette.primary);

    const int head_radius = std::max(5, width / 13);
    const PosePoint head = point(PoseJoint::Head);
    raster.disk(head.x, head.y, head_radius + 3, palette.outline);
    raster.disk(head.x, head.y, head_radius, palette.primary);
    raster.disk(head.x + head_radius / 2, head.y - head_radius / 2,
                std::max(2, head_radius / 3), palette.accent);

    const std::array<PoseJoint, 12> detail_joints{{
        PoseJoint::Neck, PoseJoint::Chest, PoseJoint::Hip,
        PoseJoint::LeftShoulder, PoseJoint::LeftElbow, PoseJoint::LeftHand,
        PoseJoint::RightShoulder, PoseJoint::RightElbow, PoseJoint::RightHand,
        PoseJoint::LeftKnee, PoseJoint::RightKnee, PoseJoint::LeftFoot
    }};
    for (std::size_t index = 0; index < detail_joints.size(); ++index) {
        draw_joint(raster, point(detail_joints[index]),
                   std::max(2, width / (index == 2 ? 18 : 26)), palette);
    }
    draw_joint(raster, point(PoseJoint::RightFoot),
               std::max(2, width / 26), palette);
    const PosePoint belt_left{static_cast<std::int16_t>(hip.x - width / 9),
                              static_cast<std::int16_t>(hip.y)};
    const PosePoint belt_right{static_cast<std::int16_t>(hip.x + width / 9),
                               static_cast<std::int16_t>(hip.y)};
    raster.line(belt_left, belt_right, std::max(3, width / 20), palette.accent);
    return std::move(raster.sprite);
}

ProceduralSprite ProceduralSpriteGenerator::scale_nearest(
    const ProceduralSprite& source, int width, int height)
{
    if (!source.valid() || width < 1 || height < 1 ||
        width > 4096 || height > 4096) return {};
    ProceduralSprite result{};
    result.width = width;
    result.height = height;
    result.pixels.resize(static_cast<std::size_t>(width) *
                         static_cast<std::size_t>(height));
    for (int y = 0; y < height; ++y) {
        const int source_y = y * source.height / height;
        for (int x = 0; x < width; ++x) {
            const int source_x = x * source.width / width;
            result.pixels[static_cast<std::size_t>(y) *
                          static_cast<std::size_t>(width) +
                          static_cast<std::size_t>(x)] = source.pixel(source_x, source_y);
        }
    }
    return result;
}

void ProceduralSpriteGenerator::palette_swap(ProceduralSprite& sprite,
                                              const SpritePalette& from,
                                              const SpritePalette& to) noexcept
{
    if (!sprite.valid()) return;
    for (auto& pixel : sprite.pixels) {
        if (pixel == from.outline) pixel = to.outline;
        else if (pixel == from.primary) pixel = to.primary;
        else if (pixel == from.secondary) pixel = to.secondary;
        else if (pixel == from.accent) pixel = to.accent;
        else if (pixel == from.shadow) pixel = to.shadow;
    }
}

ProceduralAnimationSet make_default_procedural_animations()
{
    ProceduralAnimationSet animations;
    const auto add = [&animations](PoseAction action, const char* id,
                                  int frames, int duration, bool loop) {
        ProceduralAnimationClip clip_value{};
        clip_value.id = id;
        clip_value.loop = loop;
        for (int frame = 0; frame < frames; ++frame) {
            clip_value.frames.push_back({
                pose_for_action(action, frame),
                static_cast<std::uint16_t>(duration)
            });
        }
        return animations.define_clip(action, std::move(clip_value));
    };

    (void)add(PoseAction::Idle, "idle", 4, 8, true);
    (void)add(PoseAction::Walk, "walk", 4, 4, true);
    (void)add(PoseAction::Dash, "dash", 4, 3, true);
    (void)add(PoseAction::Jump, "jump", 3, 5, false);
    (void)add(PoseAction::LightAttack, "light_attack", 3, 3, false);
    (void)add(PoseAction::HeavyAttack, "heavy_attack", 4, 4, false);
    (void)add(PoseAction::Guard, "guard", 2, 6, true);
    (void)add(PoseAction::Parry, "parry", 2, 3, false);
    (void)add(PoseAction::HitReact, "hit_react", 2, 4, false);
    (void)add(PoseAction::Knockdown, "knockdown", 2, 8, false);
    (void)add(PoseAction::Wakeup, "wakeup", 3, 5, false);
    return animations;
}

SkeletonPose make_neutral_skeleton_pose() noexcept
{
    SkeletonPose pose{};
    pose.joints = {{
        {64, 18}, {64, 34}, {64, 52}, {64, 82},
        {47, 43}, {37, 56}, {31, 70},
        {81, 43}, {92, 56}, {100, 70},
        {54, 84}, {49, 101}, {44, 116},
        {74, 84}, {80, 101}, {86, 116}
    }};
    return pose;
}

const char* pose_action_name(PoseAction action) noexcept
{
    constexpr std::array<const char*, action_index(PoseAction::Count)> names{{
        "idle", "walk", "dash", "jump", "light_attack", "heavy_attack",
        "guard", "parry", "hit_react", "knockdown", "wakeup"
    }};
    const auto index = action_index(action);
    return index < names.size() ? names[index] : "unknown";
}

} // namespace potreby
