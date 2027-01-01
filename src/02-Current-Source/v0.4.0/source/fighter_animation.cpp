#include "fighter_animation.hpp"

#include "procedural_combat.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace potreby {
namespace {
constexpr std::size_t clipIndex(AnimationClip clip) noexcept
{
    return static_cast<std::size_t>(clip);
}

constexpr std::array<std::size_t, clipIndex(AnimationClip::Count)> kRequiredFrames{{
    1, 6, 8, 8, 6, 4, 4, 4, 6, 6, 6, 4,
    3, 4, 5, 6, 7, 8, 9, 10, 8, 12, 4, 4,
    6, 6, 6, 6, 4, 4, 4
}};

AnimationClip comboClip(std::uint8_t combo_length) noexcept
{
    switch (combo_length) {
    case 3: return AnimationClip::Combo03;
    case 4: return AnimationClip::Combo04;
    case 5: return AnimationClip::Combo05;
    case 6: return AnimationClip::Combo06;
    case 7: return AnimationClip::Combo07;
    case 8: return AnimationClip::Combo08;
    case 9: return AnimationClip::Combo09;
    case 10: return AnimationClip::Combo10;
    default: return AnimationClip::PunchHand;
    }
}
} // namespace

AnimationCatalog::AnimationCatalog(std::size_t fighter_count) : fighters_(fighter_count)
{
    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        fighters_[index].id = "atlas_";
        if (index + 1 < 10) fighters_[index].id += "0";
        fighters_[index].id += std::to_string(index + 1);
    }
}

std::size_t AnimationCatalog::fighterCount() const noexcept { return fighters_.size(); }

const FighterAnimationSet* AnimationCatalog::fighter(std::size_t index) const noexcept
{
    return index < fighters_.size() ? &fighters_[index] : nullptr;
}

bool AnimationCatalog::hasClip(std::size_t fighter_index, AnimationClip clip) const noexcept
{
    if (fighter_index >= fighters_.size() || clip == AnimationClip::Count) return false;
    return !fighters_[fighter_index].clips[clipIndex(clip)].frames.empty();
}

bool AnimationCatalog::clipIsComplete(std::size_t fighter_index, AnimationClip clip) const noexcept
{
    if (!hasClip(fighter_index, clip)) return false;
    const auto& sequence = fighters_[fighter_index].clips[clipIndex(clip)];
    return sequence.frames.size() >= requiredFrameCount(clip);
}

bool AnimationCatalog::defineClip(std::size_t fighter_index, AnimationClip clip,
                                  std::vector<SpriteFrame> frames, bool loop,
                                  std::string* error)
{
    const auto fail = [error](std::string message) {
        if (error) *error = std::move(message);
        return false;
    };
    if (fighter_index >= fighters_.size()) return fail("fighter index is outside the catalog");
    if (clip == AnimationClip::Count) return fail("invalid animation clip");
    if (frames.empty()) return fail("animation clip must contain at least one frame");
    for (const auto& frame : frames) {
        if (frame.x < 0 || frame.y < 0 || frame.width <= 0 || frame.height <= 0)
            return fail("sprite frame has invalid source geometry");
        if (frame.duration_ticks == 0)
            return fail("sprite frame duration must be at least one tick");
    }
    auto& target = fighters_[fighter_index].clips[clipIndex(clip)];
    target.frames = std::move(frames);
    target.loop = loop;
    if (error) error->clear();
    return true;
}

void AnimationPlayer::bind(const AnimationCatalog& catalog, std::size_t fighter_index) noexcept
{
    catalog_ = &catalog;
    fighter_index_ = fighter_index;
    requested_clip_ = AnimationClip::ReadyPose;
    active_clip_ = AnimationClip::ReadyPose;
    frame_index_ = 0;
    frame_elapsed_ticks_ = 0;
    transition_source_clip_ = AnimationClip::ReadyPose;
    transition_source_frame_index_ = 0;
    transition_elapsed_ticks_ = kTransitionDurationTicks;
    using_fallback_ = false;
    finished_ = false;
    (void)play(AnimationClip::ReadyPose, true);
}

bool AnimationPlayer::play(AnimationClip clip, bool restart_if_same) noexcept
{
    if (!catalog_ || clip == AnimationClip::Count || !catalog_->fighter(fighter_index_))
        return false;
    const bool same_request = requested_clip_ == clip;
    AnimationClip resolved = clip;
    using_fallback_ = false;
    if (!catalog_->hasClip(fighter_index_, resolved)) {
        resolved = AnimationClip::ReadyPose;
        using_fallback_ = resolved != clip;
    }
    if (!catalog_->hasClip(fighter_index_, resolved)) {
        requested_clip_ = clip;
        finished_ = true;
        return false;
    }
    if (!restart_if_same && same_request && active_clip_ == resolved && !finished_)
        return true;
    const bool can_blend = hasFrame() &&
        (active_clip_ != resolved || restart_if_same || finished_);
    if (can_blend) {
        transition_source_clip_ = active_clip_;
        transition_source_frame_index_ = frame_index_;
        transition_elapsed_ticks_ = 0;
    } else {
        transition_source_clip_ = resolved;
        transition_source_frame_index_ = 0;
        transition_elapsed_ticks_ = kTransitionDurationTicks;
    }
    requested_clip_ = clip;
    active_clip_ = resolved;
    frame_index_ = 0;
    frame_elapsed_ticks_ = 0;
    finished_ = false;
    return true;
}

void AnimationPlayer::advance(std::uint32_t ticks) noexcept
{
    if (!catalog_ || ticks == 0) return;
    if (transition_elapsed_ticks_ < kTransitionDurationTicks) {
        transition_elapsed_ticks_ = std::min(kTransitionDurationTicks,
            transition_elapsed_ticks_ + ticks);
    }
    if (finished_) return;
    const auto* set = catalog_->fighter(fighter_index_);
    if (!set) return;
    const auto& sequence = set->clips[clipIndex(active_clip_)];
    if (sequence.frames.empty()) {
        finished_ = true;
        return;
    }
    while (ticks > 0 && !finished_) {
        const auto duration = static_cast<std::uint32_t>(sequence.frames[frame_index_].duration_ticks);
        const auto remaining = duration > frame_elapsed_ticks_ ? duration - frame_elapsed_ticks_ : 0U;
        const auto consumed = std::min(ticks, remaining);
        frame_elapsed_ticks_ += consumed;
        ticks -= consumed;
        if (frame_elapsed_ticks_ < duration) break;
        frame_elapsed_ticks_ = 0;
        if (frame_index_ + 1 < sequence.frames.size()) ++frame_index_;
        else if (sequence.loop) frame_index_ = 0;
        else {
            frame_index_ = sequence.frames.size() - 1;
            finished_ = true;
        }
    }
}

bool AnimationPlayer::hasFrame() const noexcept { return currentFrame() != nullptr; }

const SpriteFrame* AnimationPlayer::currentFrame() const noexcept
{
    if (!catalog_) return nullptr;
    const auto* set = catalog_->fighter(fighter_index_);
    if (!set) return nullptr;
    const auto& sequence = set->clips[clipIndex(active_clip_)];
    if (sequence.frames.empty() || frame_index_ >= sequence.frames.size()) return nullptr;
    return &sequence.frames[frame_index_];
}

AnimationClip AnimationPlayer::requestedClip() const noexcept { return requested_clip_; }
AnimationClip AnimationPlayer::activeClip() const noexcept { return active_clip_; }
bool AnimationPlayer::usingFallback() const noexcept { return using_fallback_; }
bool AnimationPlayer::finished() const noexcept { return finished_; }
std::size_t AnimationPlayer::frameIndex() const noexcept { return frame_index_; }

bool AnimationPlayer::transitioning() const noexcept
{
    if (!catalog_ || transition_elapsed_ticks_ >= kTransitionDurationTicks) return false;
    const auto* set = catalog_->fighter(fighter_index_);
    if (!set) return false;
    const auto& frames = set->clips[clipIndex(transition_source_clip_)].frames;
    return transition_source_frame_index_ < frames.size();
}

float AnimationPlayer::transitionProgress() const noexcept
{
    return std::clamp(static_cast<float>(transition_elapsed_ticks_) /
                      static_cast<float>(kTransitionDurationTicks), 0.0f, 1.0f);
}

const SpriteFrame* AnimationPlayer::previousFrame() const noexcept
{
    if (!transitioning()) return nullptr;
    const auto* set = catalog_->fighter(fighter_index_);
    const auto& frames = set->clips[clipIndex(transition_source_clip_)].frames;
    return &frames[transition_source_frame_index_];
}

bool AnimationPlayer::productionReady() const noexcept
{
    return catalog_ && !using_fallback_ && catalog_->clipIsComplete(fighter_index_, requested_clip_);
}

bool AnimationPlayer::shouldUseProceduralFallback() const noexcept
{
    return !productionReady();
}

std::string_view animationClipName(AnimationClip clip) noexcept
{
    constexpr std::array<std::string_view, clipIndex(AnimationClip::Count)> names{{
        "ready_pose", "idle", "walk", "run", "dash", "jump_start", "jump_flight", "jump_land",
        "backstep", "punch_hand", "kick_foot", "guard", "combo_03", "combo_04", "combo_05",
        "combo_06", "combo_07", "combo_08", "combo_09", "combo_10", "special", "ultimate",
        "hit_react", "combo_react", "fall", "defeat", "taunt", "mockery", "greeting", "reaction",
        "random_pose"
    }};
    const auto index = clipIndex(clip);
    return index < names.size() ? names[index] : std::string_view{"unknown"};
}

std::size_t requiredFrameCount(AnimationClip clip) noexcept
{
    const auto index = clipIndex(clip);
    return index < kRequiredFrames.size() ? kRequiredFrames[index] : 0;
}

SpriteFrame poseFrameForSlot(std::size_t slot) noexcept
{
    if (slot >= kFighterSpriteSlots) return {};
    return {
        static_cast<int>(slot % static_cast<std::size_t>(kSpriteAtlasColumns)) * kSpriteAtlasCellWidth,
        static_cast<int>(slot / static_cast<std::size_t>(kSpriteAtlasColumns)) * kSpriteAtlasCellHeight,
        kSpriteAtlasCellWidth, kSpriteAtlasCellHeight, 60
    };
}

AnimationClip clipForCombatMotion(CombatMotion motion, CombatAction action,
                                  std::uint8_t combo_length,
                                  bool special_move, bool ultimate_move) noexcept
{
    if (ultimate_move) return AnimationClip::Ultimate;
    if (special_move) return AnimationClip::Special;
    if (combo_length >= 3 && combo_length <= 10) return comboClip(combo_length);
    switch (motion) {
    case CombatMotion::Idle: return AnimationClip::Idle;
    case CombatMotion::Advancing: return AnimationClip::Walk;
    case CombatMotion::Running: return AnimationClip::Run;
    case CombatMotion::Retreating: return AnimationClip::Backstep;
    case CombatMotion::JumpStarting: return AnimationClip::JumpStart;
    case CombatMotion::Jumping: return AnimationClip::JumpFlight;
    case CombatMotion::JumpLanding: return AnimationClip::JumpLand;
    case CombatMotion::Dashing: return AnimationClip::Dash;
    // The legacy atlas contract has no separate crouch/parry/get-up strips yet.
    // The native procedural motion rig still renders those states distinctly.
    case CombatMotion::Crouching: return AnimationClip::Guard;
    case CombatMotion::Attacking:
        return action == CombatAction::Foot ? AnimationClip::KickFoot : AnimationClip::PunchHand;
    case CombatMotion::Guarding:
    case CombatMotion::Parrying: return AnimationClip::Guard;
    case CombatMotion::Falling: return AnimationClip::Fall;
    case CombatMotion::Hitstun: return AnimationClip::HitReact;
    case CombatMotion::Recovering: return AnimationClip::Reaction;
    case CombatMotion::Knockout: return AnimationClip::Defeat;
    }
    return AnimationClip::Idle;
}

AnimationCatalog makePoseOnlyCatalog(std::size_t fighter_count,
                                      std::size_t atlas_roster_offset)
{
    if (atlas_roster_offset > fighter_count ||
        kFighterSpriteSlots > fighter_count - atlas_roster_offset)
        return AnimationCatalog{};
    AnimationCatalog catalog(fighter_count);
    for (std::size_t slot = 0; slot < kFighterSpriteSlots; ++slot) {
        const std::size_t fighter_index = atlas_roster_offset + slot;
        if (!catalog.defineClip(fighter_index, AnimationClip::ReadyPose,
                                {poseFrameForSlot(slot)}, true))
            return AnimationCatalog{};
    }
    return catalog;
}

namespace {

ProceduralPose buildProceduralPose(const ProceduralPoseInput& input) noexcept
{
    ProceduralPose pose{};
    const float phase = static_cast<float>(input.simulation_tick % 120U) * 0.05235988F;
    const float breath = std::sin(phase) * 1.5F;

    pose.head.y += breath;
    pose.shoulder.y += breath * 0.7F;
    pose.hip.y += breath * 0.35F;

    if (input.motion == CombatMotion::Advancing ||
        input.motion == CombatMotion::Retreating) {
        const float stride = std::sin(phase * 2.8F);
        const float direction = input.motion == CombatMotion::Advancing ? 1.0F : -1.0F;
        const float swing = stride * 14.0F;
        pose.front_knee.x += swing * direction;
        pose.front_knee.y -= std::max(0.0F, stride) * 7.0F;
        pose.front_foot.x += swing * 1.25F * direction;
        pose.front_foot.y -= std::max(0.0F, stride) * 10.0F;
        pose.rear_knee.x -= swing * direction;
        pose.rear_knee.y -= std::max(0.0F, -stride) * 7.0F;
        pose.rear_foot.x -= swing * 1.25F * direction;
        pose.rear_foot.y -= std::max(0.0F, -stride) * 10.0F;
        pose.front_hand.y -= stride * 6.0F;
        pose.rear_hand.y += stride * 6.0F;
        pose.shoulder.x += direction * 3.0F;
    }

    if (input.motion == CombatMotion::Guarding) {
        pose.front_elbow = {22.0F, -86.0F};
        pose.front_hand = {30.0F, -109.0F};
        pose.rear_elbow = {-19.0F, -82.0F};
        pose.rear_hand = {-24.0F, -103.0F};
        pose.shoulder.y -= 3.0F;
    }

    if (input.motion == CombatMotion::Jumping) {
        pose.front_elbow = {31.0F, -84.0F};
        pose.front_hand = {45.0F, -103.0F};
        pose.rear_elbow = {-28.0F, -78.0F};
        pose.rear_hand = {-42.0F, -94.0F};
        pose.front_knee = {27.0F, -22.0F};
        pose.front_foot = {38.0F, -42.0F};
        pose.rear_knee = {-20.0F, -18.0F};
        pose.rear_foot = {-31.0F, -34.0F};
        pose.shoulder.y -= 2.0F;
    }

    if (input.motion == CombatMotion::Attacking && input.attack_elapsed_ticks >= 0) {
        const int startup = std::max(1, input.attack_startup_ticks);
        const int active_end = startup + std::max(1, input.attack_active_ticks);
        const int total = active_end + std::max(1, input.attack_recovery_ticks);
        const int elapsed = std::clamp(input.attack_elapsed_ticks, 0, total);
        float extension = 0.0F;
        if (elapsed < startup) {
            const float windup = static_cast<float>(elapsed) / static_cast<float>(startup);
            extension = -11.0F * windup;
        } else if (elapsed < active_end) {
            extension = 56.0F;
        } else {
            const float recovery = static_cast<float>(elapsed - active_end) /
                                   static_cast<float>(std::max(1, total - active_end));
            extension = 56.0F * (1.0F - recovery);
        }
        const float combo_boost = input.combo_length >= 3U ? 1.0F +
            static_cast<float>(std::min<std::uint8_t>(input.combo_length, 10U) - 3U) * 0.018F
            : 1.0F;
        if (input.action == CombatAction::Foot) {
            pose.front_knee = {27.0F + extension * 0.28F, -25.0F};
            pose.front_foot = {37.0F + extension * combo_boost, -15.0F};
            pose.front_elbow = {17.0F, -51.0F};
            pose.front_hand = {25.0F, -31.0F};
            pose.rear_hand = {-42.0F, -73.0F};
            pose.shoulder.x -= 4.0F;
        } else {
            pose.front_elbow = {28.0F + extension * 0.34F, -72.0F};
            pose.front_hand = {42.0F + extension * combo_boost, -64.0F};
            pose.rear_elbow = {-28.0F, -83.0F};
            pose.rear_hand = {-36.0F, -101.0F};
            pose.shoulder.x += extension * 0.11F;
            pose.head.x += extension * 0.045F;
        }
    }

    if (input.motion == CombatMotion::Hitstun) {
        pose.head.x -= 16.0F;
        pose.head.y += 7.0F;
        pose.shoulder.x -= 15.0F;
        pose.shoulder.y += 5.0F;
        pose.hip.x -= 5.0F;
        pose.front_elbow = {35.0F, -44.0F};
        pose.front_hand = {48.0F, -23.0F};
        pose.rear_elbow = {-36.0F, -47.0F};
        pose.rear_hand = {-50.0F, -29.0F};
    }

    if (input.motion == CombatMotion::Knockout) {
        pose.head = {-17.0F, -80.0F};
        pose.shoulder = {-12.0F, -57.0F};
        pose.hip = {-5.0F, -28.0F};
        pose.front_elbow = {28.0F, -29.0F};
        pose.front_hand = {43.0F, -12.0F};
        pose.rear_elbow = {-27.0F, -25.0F};
        pose.rear_hand = {-43.0F, -10.0F};
        pose.front_knee = {27.0F, -7.0F};
        pose.front_foot = {39.0F, 1.0F};
        pose.rear_knee = {-22.0F, -6.0F};
        pose.rear_foot = {-35.0F, 1.0F};
    }

    if (input.stun_ticks > 0 && input.motion != CombatMotion::Knockout) {
        const float recoil = std::min(1.0F, static_cast<float>(input.stun_ticks) / 18.0F);
        pose.head.x -= recoil * 5.0F;
        pose.shoulder.x -= recoil * 4.0F;
    }

    if (input.combo_length >= 3U && input.motion == CombatMotion::Attacking) {
        pose.shoulder.y -= 2.0F;
    }
    return pose;
}

PosePoint blendPoint(PosePoint current, PosePoint target, float amount) noexcept
{
    return {
        current.x + (target.x - current.x) * amount,
        current.y + (target.y - current.y) * amount
    };
}

ProceduralPose blendPose(const ProceduralPose& current,
                         const ProceduralPose& target, float amount) noexcept
{
    ProceduralPose result{};
    result.head = blendPoint(current.head, target.head, amount);
    result.shoulder = blendPoint(current.shoulder, target.shoulder, amount);
    result.hip = blendPoint(current.hip, target.hip, amount);
    result.front_elbow = blendPoint(current.front_elbow, target.front_elbow, amount);
    result.front_hand = blendPoint(current.front_hand, target.front_hand, amount);
    result.rear_elbow = blendPoint(current.rear_elbow, target.rear_elbow, amount);
    result.rear_hand = blendPoint(current.rear_hand, target.rear_hand, amount);
    result.front_knee = blendPoint(current.front_knee, target.front_knee, amount);
    result.front_foot = blendPoint(current.front_foot, target.front_foot, amount);
    result.rear_knee = blendPoint(current.rear_knee, target.rear_knee, amount);
    result.rear_foot = blendPoint(current.rear_foot, target.rear_foot, amount);
    return result;
}

} // namespace

void ProceduralAnimationMixer::update(const ProceduralPoseInput& input,
                                      std::uint32_t ticks) noexcept
{
    if (ticks == 0U) return;
    const ProceduralPose target = buildProceduralPose(input);
    if (!initialized_) {
        pose_ = target;
        initialized_ = true;
    } else {
        const float time_constant = input.motion != last_motion_ ? 2.0F : 4.5F;
        const float elapsed = static_cast<float>(std::min<std::uint32_t>(ticks, 120U));
        const float amount = std::clamp(1.0F - std::exp(-elapsed / time_constant),
                                        0.0F, 1.0F);
        pose_ = blendPose(pose_, target, amount);
    }
    last_motion_ = input.motion;
}

void ProceduralAnimationMixer::reset() noexcept
{
    pose_ = ProceduralPose{};
    initialized_ = false;
    last_motion_ = CombatMotion::Idle;
}

const ProceduralPose& ProceduralAnimationMixer::pose() const noexcept
{
    return pose_;
}

} // namespace potreby
