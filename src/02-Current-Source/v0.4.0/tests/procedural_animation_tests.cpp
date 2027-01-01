#include "procedural_animation.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_default_clip_catalog()
{
    const auto animations = make_default_procedural_animations();
    for (std::uint8_t action = 0;
         action < static_cast<std::uint8_t>(PoseAction::Count); ++action) {
        const auto typed = static_cast<PoseAction>(action);
        require(animations.clip(typed) != nullptr,
                "default catalog must define every gameplay pose");
        require(animations.complete(typed),
                "each default action must contain enough keyframes for blending");
    }
    require(std::string(pose_action_name(PoseAction::HeavyAttack)) == "heavy_attack",
            "pose action names must be stable identifiers");
}

void test_clip_validation()
{
    ProceduralAnimationSet animations;
    std::string error;
    ProceduralAnimationClip valid{};
    valid.id = "custom";
    valid.frames.push_back({make_neutral_skeleton_pose(), 3});
    require(animations.define_clip(PoseAction::Idle, valid, &error),
            "a valid one-frame clip may be used for fixed poses");
    require(error.empty(), "successful clip definition must clear error text");

    ProceduralAnimationClip invalid{};
    invalid.id = "bad";
    invalid.frames.push_back({make_neutral_skeleton_pose(), 0});
    require(!animations.define_clip(PoseAction::Walk, invalid, &error),
            "zero-duration keyframes must be rejected");
    require(!error.empty(), "rejected clips must explain the validation failure");
    require(animations.clip(PoseAction::Walk) == nullptr,
            "failed clip definition must not mutate the catalog");
}

void test_integer_tween_and_transition_blending()
{
    const auto animations = make_default_procedural_animations();
    ProceduralAnimator animator;
    animator.bind(animations);

    const auto idle_start = animator.sample();
    require(animator.play(PoseAction::HeavyAttack, 6),
            "animator must accept a valid action with a blend window");
    const auto blend_start = animator.sample();
    require(blend_start.joints == idle_start.joints,
            "blend must begin from the previous pose without a discontinuity");

    animator.advance(3);
    const auto halfway = animator.sample();
    require(halfway.joints != idle_start.joints,
            "midpoint of a transition must interpolate toward the new pose");
    require(animator.blend_elapsed() == 3,
            "blend progression must use fixed integer ticks");

    animator.advance(3);
    require(animator.blend_elapsed() == 6,
            "blend must finish at its authored tick boundary");
    require(animator.action() == PoseAction::HeavyAttack,
            "the requested action must remain authoritative after blending");
}

void test_fixed_tick_clip_playback()
{
    const auto animations = make_default_procedural_animations();
    ProceduralAnimator animator;
    animator.bind(animations);
    require(animator.play(PoseAction::Walk, 0), "walk clip must start");
    animator.advance(16);
    const auto at_start = animator.sample();
    animator.advance(16);
    const auto after_loop = animator.sample();
    require(at_start.joints == after_loop.joints,
            "looping clips must return to the same pose after a full cycle");
    require(animator.frame_tick() == 32,
            "animation clock must advance in integer ticks, not render delta");
}

void test_procedural_pixel_sprite_and_nearest_scaling()
{
    const SpritePalette palette{};
    const auto sprite = ProceduralSpriteGenerator::render(
        make_neutral_skeleton_pose(), palette, 128, 128);
    require(sprite.valid(), "procedural skeleton must rasterize to a valid RGBA buffer");
    require(sprite.width == 128 && sprite.height == 128,
            "sprite dimensions must match requested output");
    require(sprite.pixel(0, 0) == 0,
            "transparent background must remain transparent");
    require(sprite.pixel(64, 28) != 0,
            "head and upper skeleton must produce visible pixels");

    const auto scaled = ProceduralSpriteGenerator::scale_nearest(sprite, 64, 64);
    require(scaled.valid(), "nearest-neighbor scaling must produce a valid image");
    require(scaled.pixel(32, 14) == sprite.pixel(64, 28),
            "nearest-neighbor scaling must preserve exact source palette values");
    require(!ProceduralSpriteGenerator::render(make_neutral_skeleton_pose(),
            palette, 8, 8).valid(),
            "sprite generation must reject unusably small dimensions");
}

void test_palette_swap_preserves_geometry()
{
    const SpritePalette original{};
    SpritePalette alternate = original;
    alternate.primary = 0xff202124u;
    alternate.accent = 0xfff7f7f2u;

    auto sprite = ProceduralSpriteGenerator::render(
        make_neutral_skeleton_pose(), original, 128, 128);
    const auto before = sprite.pixels;
    ProceduralSpriteGenerator::palette_swap(sprite, original, alternate);
    require(sprite.valid(), "palette swap must preserve image dimensions");
    require(sprite.pixels.size() == before.size(),
            "palette swap must not change sprite geometry");
    require(std::find(sprite.pixels.begin(), sprite.pixels.end(), alternate.primary) !=
            sprite.pixels.end(),
            "primary color must be replaced in the generated sprite");
    require(std::find(sprite.pixels.begin(), sprite.pixels.end(), alternate.accent) !=
            sprite.pixels.end(),
            "accent color must be replaced in the generated sprite");
}

} // namespace

int main()
{
    try {
        test_default_clip_catalog();
        test_clip_validation();
        test_integer_tween_and_transition_blending();
        test_fixed_tick_clip_playback();
        test_procedural_pixel_sprite_and_nearest_scaling();
        test_palette_swap_preserves_geometry();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby procedural animation tests passed.\n";
    return 0;
}
