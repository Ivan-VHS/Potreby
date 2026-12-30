#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace potreby {

inline constexpr std::size_t kProceduralJointCount = 16;

enum class PoseAction : std::uint8_t {
    Idle, Walk, Dash, Jump, LightAttack, HeavyAttack, Guard, Parry,
    HitReact, Knockdown, Wakeup, Count
};

enum class PoseJoint : std::uint8_t {
    Head, Neck, Chest, Hip,
    LeftShoulder, LeftElbow, LeftHand,
    RightShoulder, RightElbow, RightHand,
    LeftHip, LeftKnee, LeftFoot,
    RightHip, RightKnee, RightFoot
};

struct PosePoint {
    std::int16_t x = 0;
    std::int16_t y = 0;

    friend bool operator==(const PosePoint&, const PosePoint&) = default;
};

struct SkeletonPose {
    std::array<PosePoint, kProceduralJointCount> joints{};
    std::uint16_t scale_x_permille = 1000;
    std::uint16_t scale_y_permille = 1000;
    std::int16_t body_rotation_degrees = 0;
};

struct PoseKeyframe {
    SkeletonPose pose{};
    std::uint16_t duration_ticks = 4;
};

struct ProceduralAnimationClip {
    std::string id;
    std::vector<PoseKeyframe> frames;
    bool loop = true;
};

class ProceduralAnimationSet {
public:
    [[nodiscard]] bool define_clip(PoseAction action,
                                   ProceduralAnimationClip clip,
                                   std::string* error = nullptr);
    [[nodiscard]] const ProceduralAnimationClip* clip(PoseAction action) const noexcept;
    [[nodiscard]] bool complete(PoseAction action) const noexcept;

private:
    std::array<ProceduralAnimationClip,
        static_cast<std::size_t>(PoseAction::Count)> clips_{};
};

class ProceduralAnimator {
public:
    void bind(const ProceduralAnimationSet& animations) noexcept;
    [[nodiscard]] bool play(PoseAction action, std::uint16_t blend_ticks = 4,
                            bool restart_if_same = false) noexcept;
    void advance(std::uint32_t ticks = 1) noexcept;
    [[nodiscard]] SkeletonPose sample() const noexcept;
    [[nodiscard]] PoseAction action() const noexcept;
    [[nodiscard]] PoseAction previous_action() const noexcept;
    [[nodiscard]] std::uint32_t frame_tick() const noexcept;
    [[nodiscard]] std::uint16_t blend_elapsed() const noexcept;

private:
    const ProceduralAnimationSet* animations_ = nullptr;
    PoseAction action_ = PoseAction::Idle;
    PoseAction previous_action_ = PoseAction::Idle;
    std::uint32_t frame_tick_ = 0;
    std::uint32_t previous_frame_tick_ = 0;
    std::uint16_t blend_duration_ = 0;
    std::uint16_t blend_elapsed_ = 0;

    [[nodiscard]] SkeletonPose sample_action(PoseAction action,
                                              std::uint32_t tick) const noexcept;
};

struct SpritePalette {
    std::uint32_t outline = 0xff17191du;
    std::uint32_t primary = 0xfff1f1eau;
    std::uint32_t secondary = 0xff898b8eu;
    std::uint32_t accent = 0xffffdf00u;
    std::uint32_t shadow = 0xff3c3f43u;
};

struct ProceduralSprite {
    int width = 0;
    int height = 0;
    std::vector<std::uint32_t> pixels;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::uint32_t pixel(int x, int y) const noexcept;
};

class ProceduralSpriteGenerator {
public:
    [[nodiscard]] static ProceduralSprite render(
        const SkeletonPose& pose, const SpritePalette& palette = {},
        int width = 128, int height = 128);
    [[nodiscard]] static ProceduralSprite scale_nearest(
        const ProceduralSprite& source, int width, int height);
    static void palette_swap(ProceduralSprite& sprite,
                             const SpritePalette& from,
                             const SpritePalette& to) noexcept;
};

[[nodiscard]] ProceduralAnimationSet make_default_procedural_animations();
[[nodiscard]] SkeletonPose make_neutral_skeleton_pose() noexcept;
[[nodiscard]] const char* pose_action_name(PoseAction action) noexcept;

} // namespace potreby
