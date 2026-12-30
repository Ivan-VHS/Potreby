#include "potreby/combat_runtime.hpp"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace potreby::combat {
namespace {

constexpr std::uint16_t kMinimumModifierQ8 = 64U;
constexpr std::uint16_t kMaximumModifierQ8 = 512U;
constexpr std::int32_t kMovementSpeedQ8 = 5 * kOneQ8;
constexpr std::int32_t kHorizontalFrictionQ8 = 240;

[[nodiscard]] std::int32_t saturate_i32(std::int64_t value) noexcept {
    return static_cast<std::int32_t>(std::clamp(
        value,
        static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::min()),
        static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max())));
}

[[nodiscard]] std::int32_t multiply_q8(std::int32_t value, std::uint16_t scale) noexcept {
    return saturate_i32((static_cast<std::int64_t>(value) * scale) / kOneQ8);
}

[[nodiscard]] std::uint16_t multiply_scale(std::uint16_t left,
                                           std::uint16_t right) noexcept {
    const auto result = (static_cast<std::uint32_t>(left) * right) / kOneQ8;
    return static_cast<std::uint16_t>(std::min<std::uint32_t>(result, kMaximumModifierQ8));
}

[[nodiscard]] bool valid_modifiers(const FrameModifiers& modifiers) noexcept {
    const auto valid_scale = [](std::uint16_t value) {
        return value >= kMinimumModifierQ8 && value <= kMaximumModifierQ8;
    };
    return valid_scale(modifiers.speed_scale_q8) &&
           valid_scale(modifiers.hitstop_scale_q8) &&
           valid_scale(modifiers.launch_scale_q8) &&
           valid_scale(modifiers.hurtbox_scale_q8) &&
           modifiers.cancel_extension_frames <= 8U;
}

[[nodiscard]] std::uint8_t segment_bit(BodySegment segment) noexcept {
    return static_cast<std::uint8_t>(1U << static_cast<std::uint8_t>(segment));
}

[[nodiscard]] bool boxes_overlap(const Box& left, std::int32_t left_x,
                                 std::int32_t left_y, const Box& right,
                                 std::int32_t right_x, std::int32_t right_y) noexcept {
    if (left.width_q8 <= 0 || left.height_q8 <= 0 ||
        right.width_q8 <= 0 || right.height_q8 <= 0) {
        return false;
    }
    const std::int64_t left_edge = static_cast<std::int64_t>(left_x) + left.x_q8;
    const std::int64_t right_edge = static_cast<std::int64_t>(right_x) + right.x_q8;
    const std::int64_t left_top = static_cast<std::int64_t>(left_y) + left.y_q8;
    const std::int64_t right_top = static_cast<std::int64_t>(right_y) + right.y_q8;
    return left_edge < right_edge + right.width_q8 &&
           right_edge < left_edge + left.width_q8 &&
           left_top < right_top + right.height_q8 &&
           right_top < left_top + left.height_q8;
}

[[nodiscard]] const char* event_name(EventType type) noexcept {
    switch (type) {
    case EventType::MoveStarted: return "move_started";
    case EventType::MoveCancelled: return "move_cancelled";
    case EventType::Hit: return "hit";
    case EventType::Blocked: return "blocked";
    case EventType::JustGuard: return "just_guard";
    case EventType::HitStopStarted: return "hitstop_started";
    case EventType::LaunchStarted: return "launch_started";
    case EventType::LaunchApex: return "launch_apex";
    case EventType::Knockout: return "knockout";
    }
    return "unknown";
}

[[nodiscard]] std::string safe_commit(std::string_view commit) {
    if (commit.empty() || commit.size() > 64U) return "unknown";
    for (const char character : commit) {
        const bool valid = (character >= '0' && character <= '9') ||
                           (character >= 'a' && character <= 'f') ||
                           (character >= 'A' && character <= 'F') ||
                           character == '-' || character == '_';
        if (!valid) return "unknown";
    }
    return std::string(commit);
}

[[nodiscard]] std::string safe_cue(std::string_view cue) {
    std::string value;
    value.reserve(std::min<std::size_t>(cue.size(), 48U));
    for (const char character : cue.substr(0U, 48U)) {
        const bool valid = (character >= 'a' && character <= 'z') ||
                           (character >= 'A' && character <= 'Z') ||
                           (character >= '0' && character <= '9') ||
                           character == '.' || character == '_' || character == '-';
        value.push_back(valid ? character : '_');
    }
    return value;
}

} // namespace

HurtboxSet HurtboxSet::standard() noexcept {
    HurtboxSet result;
    result.count = 6U;
    result.segments = {{
        {BodySegment::Head,     {-10 * kOneQ8, 104 * kOneQ8, 20 * kOneQ8, 24 * kOneQ8}},
        {BodySegment::Torso,    {-16 * kOneQ8,  48 * kOneQ8, 32 * kOneQ8, 56 * kOneQ8}},
        {BodySegment::LeftArm,  {-29 * kOneQ8,  54 * kOneQ8, 13 * kOneQ8, 40 * kOneQ8}},
        {BodySegment::RightArm, { 16 * kOneQ8,  54 * kOneQ8, 13 * kOneQ8, 40 * kOneQ8}},
        {BodySegment::LeftLeg,  {-13 * kOneQ8,   0 * kOneQ8, 13 * kOneQ8, 48 * kOneQ8}},
        {BodySegment::RightLeg, {  0 * kOneQ8,   0 * kOneQ8, 13 * kOneQ8, 48 * kOneQ8}}
    }};
    return result;
}

MoveDefinition make_light_move() noexcept {
    MoveDefinition move;
    move.id = "light";
    move.frames = FrameData{
        4U, 2U, 10U, 3U, 11U, 7U, 5U, 3U, 1U,
        70, 10, 34 * kOneQ8
    };
    move.hit_frames[0] = HitFrame{
        1U, {18 * kOneQ8, 54 * kOneQ8, 58 * kOneQ8, 34 * kOneQ8},
        static_cast<std::uint8_t>(segment_bit(BodySegment::Head) |
                                  segment_bit(BodySegment::Torso) |
                                  segment_bit(BodySegment::LeftArm) |
                                  segment_bit(BodySegment::RightArm)),
        kOneQ8
    };
    move.hit_frame_count = 1U;
    move.subroutines[0] = FrameSubroutine{
        1U, 4U, FrameModifiers{288U, 256U, 256U, 256U, 1U, false}
    };
    move.subroutine_count = 1U;
    move.launch = {24 * kOneQ8, 72 * kOneQ8, 16 * kOneQ8};
    return move;
}

MoveDefinition make_heavy_move() noexcept {
    MoveDefinition move;
    move.id = "heavy";
    move.frames = FrameData{
        8U, 3U, 16U, 2U, 18U, 10U, 11U, 5U, 1U,
        145, 24, 62 * kOneQ8
    };
    move.hit_frames[0] = HitFrame{
        2U, {22 * kOneQ8, 46 * kOneQ8, 82 * kOneQ8, 48 * kOneQ8},
        static_cast<std::uint8_t>(segment_bit(BodySegment::Head) |
                                  segment_bit(BodySegment::Torso) |
                                  segment_bit(BodySegment::LeftArm) |
                                  segment_bit(BodySegment::RightArm)),
        288U
    };
    move.hit_frame_count = 1U;
    move.subroutines[0] = FrameSubroutine{
        8U, 11U, FrameModifiers{256U, 320U, 320U, 288U, 2U, false}
    };
    move.subroutine_count = 1U;
    move.launch = {46 * kOneQ8, 184 * kOneQ8, 16 * kOneQ8};
    return move;
}

bool validate_move(const MoveDefinition& move) noexcept {
    const auto& frames = move.frames;
    if (move.id.empty() || frames.startup_frames == 0U ||
        frames.active_frames == 0U || frames.recovery_frames == 0U ||
        frames.hitstun_frames == 0U || frames.blockstun_frames == 0U ||
        frames.maximum_hits == 0U || frames.damage < 0 || frames.guard_damage < 0 ||
        frames.pushback_q8 < 0 || frames.cancel_window_frames > frames.recovery_frames ||
        move.hit_frame_count == 0U || move.hit_frame_count > move.hit_frames.size() ||
        move.subroutine_count > move.subroutines.size() ||
        move.launch.gravity_q8 < 0) {
        return false;
    }

    const std::uint32_t total_frames =
        static_cast<std::uint32_t>(frames.startup_frames) +
        frames.active_frames + frames.recovery_frames;
    for (std::size_t index = 0; index < move.hit_frame_count; ++index) {
        const HitFrame& hit = move.hit_frames[index];
        if (hit.active_frame == 0U || hit.active_frame > frames.active_frames ||
            hit.target_mask == 0U || hit.hitbox.width_q8 <= 0 ||
            hit.hitbox.height_q8 <= 0) {
            return false;
        }
    }
    for (std::size_t index = 0; index < move.subroutine_count; ++index) {
        const FrameSubroutine& subroutine = move.subroutines[index];
        if (subroutine.first_frame == 0U ||
            subroutine.first_frame > subroutine.last_frame ||
            subroutine.last_frame > total_frames ||
            !valid_modifiers(subroutine.modifiers)) {
            return false;
        }
    }
    return true;
}

Box adapt_legacy_hitbox(std::int32_t x, std::int32_t y,
                        std::int32_t width, std::int32_t height) noexcept {
    return Box{x, y, std::max(0, width), std::max(0, height)};
}

bool FrameSequencer::start(const MoveDefinition& move) noexcept {
    if (!validate_move(move)) return false;
    move_ = move;
    frame_ = 0U;
    phase_ = FramePhase::Startup;
    return true;
}

void FrameSequencer::advance() noexcept {
    if (phase_ == FramePhase::Idle) return;
    const std::uint32_t total =
        static_cast<std::uint32_t>(move_.frames.startup_frames) +
        move_.frames.active_frames + move_.frames.recovery_frames;
    if (frame_ >= total) {
        reset();
        return;
    }
    ++frame_;
    if (frame_ <= move_.frames.startup_frames) {
        phase_ = FramePhase::Startup;
    } else if (frame_ <= static_cast<std::uint32_t>(move_.frames.startup_frames) +
                            move_.frames.active_frames) {
        phase_ = FramePhase::Active;
    } else {
        phase_ = FramePhase::Recovery;
    }
}

void FrameSequencer::reset() noexcept {
    phase_ = FramePhase::Idle;
    frame_ = 0U;
}

bool FrameSequencer::cancel_window_open() const noexcept {
    if (phase_ != FramePhase::Recovery) return false;
    const std::uint16_t extension = [&] {
        std::uint16_t result = 0U;
        for (std::size_t index = 0; index < move_.subroutine_count; ++index) {
            const auto& subroutine = move_.subroutines[index];
            if (frame_ >= subroutine.first_frame && frame_ <= subroutine.last_frame) {
                result = static_cast<std::uint16_t>(std::min<unsigned>(
                    8U, result + subroutine.modifiers.cancel_extension_frames));
            }
        }
        return result;
    }();
    const std::uint32_t total =
        static_cast<std::uint32_t>(move_.frames.startup_frames) +
        move_.frames.active_frames + move_.frames.recovery_frames;
    const std::uint32_t window = std::min<std::uint32_t>(
        move_.frames.recovery_frames,
        static_cast<std::uint32_t>(move_.frames.cancel_window_frames) + extension);
    return window > 0U && frame_ >= total - window + 1U;
}

bool FrameSequencer::active_frame(std::uint16_t one_based_active_frame) const noexcept {
    return phase_ == FramePhase::Active &&
           active_frame_index() == one_based_active_frame;
}

FramePhase FrameSequencer::phase() const noexcept { return phase_; }
std::uint16_t FrameSequencer::move_frame() const noexcept { return frame_; }

std::uint16_t FrameSequencer::active_frame_index() const noexcept {
    if (phase_ != FramePhase::Active || frame_ <= move_.frames.startup_frames) return 0U;
    return static_cast<std::uint16_t>(frame_ - move_.frames.startup_frames);
}

const MoveDefinition* FrameSequencer::move() const noexcept {
    return phase_ == FramePhase::Idle ? nullptr : &move_;
}

void StyleMeter::register_hit(std::uint16_t damage, bool clean_cancel) noexcept {
    const std::uint32_t gain = 12U + std::min<std::uint32_t>(damage / 12U, 18U) +
                               (clean_cancel ? 8U : 0U);
    points_ = static_cast<std::uint16_t>(std::min<std::uint32_t>(1000U, points_ + gain));
}

void StyleMeter::register_whiff() noexcept {
    points_ = static_cast<std::uint16_t>(points_ > 18U ? points_ - 18U : 0U);
}

void StyleMeter::register_just_guard() noexcept {
    points_ = static_cast<std::uint16_t>(std::min<std::uint32_t>(1000U, points_ + 24U));
}

std::uint16_t StyleMeter::points() const noexcept { return points_; }

std::uint16_t StyleMeter::multiplier_q8() const noexcept {
    if (points_ >= 600U) return 320U;
    if (points_ >= 300U) return 288U;
    if (points_ >= 120U) return 272U;
    return kOneQ8;
}

ComboSuggestion HeuristicComboSynthesizer::suggest(
    std::int32_t distance_q8, std::uint16_t style_points,
    bool hit_confirmed, bool cancel_window_open) noexcept {
    if (distance_q8 < 0) distance_q8 = -distance_q8;
    if (!hit_confirmed || !cancel_window_open) {
        return {Action::Neutral, 0};
    }
    const std::int32_t distance = distance_q8 / kOneQ8;
    if (distance > 92) return {Action::MoveRight, 35 + style_points / 40};
    if (style_points >= 300U && distance < 58) {
        return {Action::HeavyAttack, 110 + style_points / 10};
    }
    return {Action::LightAttack, 70 + style_points / 20};
}

Action AIComboDirector::choose(const FighterView& self,
                               const FighterView& opponent) noexcept {
    if (self.health <= 0 || opponent.health <= 0) return Action::Neutral;
    const std::int64_t raw_distance = static_cast<std::int64_t>(opponent.x_q8) - self.x_q8;
    const std::int64_t distance = raw_distance < 0 ? -raw_distance : raw_distance;

    if (self.hitstun_remaining > 0U) return Action::Neutral;
    if (opponent.phase == FramePhase::Active && distance < 96 * kOneQ8) {
        return Action::Guard;
    }
    if (self.phase == FramePhase::Recovery) return Action::Neutral;
    if (distance > 110 * kOneQ8) {
        return opponent.x_q8 < self.x_q8 ? Action::MoveLeft : Action::MoveRight;
    }
    if (self.style_points >= 300U && distance < 60 * kOneQ8) {
        return Action::HeavyAttack;
    }
    return Action::LightAttack;
}

FrameTuningDecision AdaptiveFrameTuningEngine::observe(
    std::uint32_t frame_cost_us, std::uint32_t frame_budget_us) noexcept {
    if (frame_budget_us == 0U) {
        decision_.frame_budget_exceeded = true;
        decision_.defer_background_effects = true;
        decision_.particle_budget_percent = 0U;
        decision_.visual_quality_q8 = 64U;
        return decision_;
    }

    const std::uint64_t sample_q8 = static_cast<std::uint64_t>(frame_cost_us) * kOneQ8;
    smoothed_cost_q8_ = smoothed_cost_q8_ == 0U
        ? sample_q8
        : (smoothed_cost_q8_ * 7U + sample_q8) / 8U;
    const bool overloaded = frame_cost_us > frame_budget_us ||
        smoothed_cost_q8_ > static_cast<std::uint64_t>(frame_budget_us) * kOneQ8;
    decision_.frame_budget_exceeded = overloaded;

    if (overloaded) {
        recovery_streak_ = 0U;
        if (overload_streak_ < 8U) ++overload_streak_;
        if (overload_streak_ >= 2U) {
            const std::uint16_t reduction = decision_.visual_quality_q8 > 24U ? 24U : 0U;
            decision_.visual_quality_q8 = static_cast<std::uint16_t>(
                std::max<std::uint16_t>(64U,
                    static_cast<std::uint16_t>(decision_.visual_quality_q8 - reduction)));
            decision_.particle_budget_percent = static_cast<std::uint8_t>(
                decision_.visual_quality_q8 * 100U / kOneQ8);
            decision_.defer_background_effects = overload_streak_ >= 3U;
        }
    } else {
        overload_streak_ = 0U;
        if (recovery_streak_ < 8U) ++recovery_streak_;
        if (recovery_streak_ >= 4U) {
            decision_.visual_quality_q8 = static_cast<std::uint16_t>(
                std::min<unsigned>(kOneQ8, decision_.visual_quality_q8 + 8U));
            decision_.particle_budget_percent = static_cast<std::uint8_t>(
                decision_.visual_quality_q8 * 100U / kOneQ8);
            if (decision_.visual_quality_q8 == kOneQ8) {
                decision_.defer_background_effects = false;
            }
        }
    }
    return decision_;
}

void AdaptiveFrameTuningEngine::reset() noexcept {
    smoothed_cost_q8_ = 0U;
    overload_streak_ = 0U;
    recovery_streak_ = 0U;
    decision_ = {};
}

void CombatTimeline::clear() noexcept {
    events_.clear();
    last_frame_ = 0U;
}

bool CombatTimeline::append(const CombatEvent& event) {
    if (event.frame < last_frame_) return false;
    events_.push_back(event);
    last_frame_ = event.frame;
    return true;
}

std::span<const CombatEvent> CombatTimeline::events() const noexcept { return events_; }
Frame CombatTimeline::last_frame() const noexcept { return last_frame_; }

CombatRuntime::CombatRuntime(FighterConfig player_one, FighterConfig player_two,
                             RuntimeConfig config, MoveDefinition light,
                             MoveDefinition heavy)
    : config_(config), light_(light), heavy_(heavy) {
    if (config_.tick_rate_hz != kSimulationRateHz || config_.arena_width_q8 <= 0 ||
        config_.gravity_q8 < 0 || config_.event_limit == 0U) {
        throw std::invalid_argument("Combat runtime configuration violates the 60 Hz bounded contract");
    }
    if (!validate_move(light_) || !validate_move(heavy_)) {
        throw std::invalid_argument("Combat runtime received invalid move frame data");
    }
    const auto valid_fighter = [](const FighterConfig& fighter) {
        return fighter.id != 0U && fighter.maximum_health > 0 &&
               fighter.hurtboxes.count > 0U &&
               fighter.hurtboxes.count <= fighter.hurtboxes.segments.size();
    };
    if (!valid_fighter(player_one) || !valid_fighter(player_two) ||
        player_one.id == player_two.id) {
        throw std::invalid_argument("Combat runtime fighter identities or hurtboxes are invalid");
    }

    const auto initialize = [this](FighterRuntime& target, FighterConfig source) {
        source.start_x_q8 = std::clamp(source.start_x_q8, 0, config_.arena_width_q8);
        target.config = source;
        target.health = source.maximum_health;
        target.x_q8 = source.start_x_q8;
        target.y_q8 = std::max(0, source.start_y_q8);
    };
    initialize(player_one_, player_one);
    initialize(player_two_, player_two);
    last_events_.reserve(16U);
    update_facing();
}

void CombatRuntime::step(Action player_one_action, Action player_two_action) {
    ++frame_;
    last_events_.clear();

    if (hitstop_remaining_ > 0U) {
        --hitstop_remaining_;
        return;
    }

    update_fighter(player_one_, player_one_action);
    update_fighter(player_two_, player_two_action);
    update_facing();
    update_physics(player_one_);
    update_physics(player_two_);
    resolve_contacts();
}

void CombatRuntime::update_fighter(FighterRuntime& fighter, Action action) {
    if (fighter.health <= 0) return;
    if (fighter.hitstun_remaining > 0U) {
        --fighter.hitstun_remaining;
        fighter.guarding = false;
        return;
    }
    if (fighter.blockstun_remaining > 0U) {
        --fighter.blockstun_remaining;
        fighter.guarding = false;
        return;
    }

    const bool was_guarding = fighter.guarding;
    fighter.guarding = action == Action::Guard && fighter.sequencer.phase() == FramePhase::Idle;
    if (fighter.guarding) {
        fighter.guard_age = was_guarding
            ? static_cast<std::uint16_t>(std::min<unsigned>(65535U, fighter.guard_age + 1U))
            : 1U;
    } else {
        fighter.guard_age = 0U;
    }

    const bool wants_attack = action == Action::LightAttack || action == Action::HeavyAttack;
    if (wants_attack) {
        const MoveDefinition& selected = action == Action::HeavyAttack ? heavy_ : light_;
        const bool cancelling = fighter.sequencer.phase() != FramePhase::Idle;
        const bool cancel_allowed = cancelling && fighter.hit_confirmed &&
                                    fighter.sequencer.cancel_window_open();
        if (!cancelling || cancel_allowed) {
            if (cancelling) {
                emit(CombatEvent{EventType::MoveCancelled, frame_, 0U,
                    fighter.config.id, 0U, BodySegment::Torso,
                    fighter.x_q8, fighter.y_q8, 0, 0U, 0U, "combat.cancel"});
            }
            (void)fighter.sequencer.start(selected);
            fighter.hits_this_move = 0U;
            fighter.hit_confirmed = false;
            fighter.hurtbox_scale_q8 = kOneQ8;
            fighter.guarding = false;
            emit(CombatEvent{EventType::MoveStarted, frame_, 0U,
                fighter.config.id, 0U, BodySegment::Torso,
                fighter.x_q8, fighter.y_q8, 0, 0U,
                action == Action::HeavyAttack ? 102U : 101U,
                action == Action::HeavyAttack ? "combat.move.heavy" : "combat.move.light"});
        } else if (fighter.sequencer.phase() == FramePhase::Idle) {
            fighter.style.register_whiff();
        }
    } else if (fighter.sequencer.phase() == FramePhase::Idle && !fighter.guarding) {
        if (action == Action::MoveLeft) {
            fighter.x_q8 = std::max(0, fighter.x_q8 - kMovementSpeedQ8);
        } else if (action == Action::MoveRight) {
            fighter.x_q8 = std::min(config_.arena_width_q8,
                                    saturate_i32(static_cast<std::int64_t>(fighter.x_q8) +
                                                 kMovementSpeedQ8));
        }
    }

    if (fighter.sequencer.phase() != FramePhase::Idle) {
        const MoveDefinition* active_move = fighter.sequencer.move();
        if (active_move != nullptr) {
            fighter.sequencer.advance();
            const FrameModifiers modifiers = active_modifiers(fighter);
            fighter.hurtbox_scale_q8 = modifiers.hurtbox_scale_q8;
        }
    }
}

void CombatRuntime::update_physics(FighterRuntime& fighter) {
    if (!fighter.launched) return;
    const std::int32_t previous_velocity_y = fighter.velocity_y_q8;
    fighter.x_q8 = std::clamp(
        saturate_i32(static_cast<std::int64_t>(fighter.x_q8) + fighter.velocity_x_q8),
        0, config_.arena_width_q8);
    fighter.y_q8 = std::max(0, saturate_i32(
        static_cast<std::int64_t>(fighter.y_q8) + fighter.velocity_y_q8));
    fighter.velocity_y_q8 = saturate_i32(
        static_cast<std::int64_t>(fighter.velocity_y_q8) - config_.gravity_q8);
    fighter.velocity_x_q8 = multiply_q8(fighter.velocity_x_q8, kHorizontalFrictionQ8);

    if (!fighter.apex_reported && previous_velocity_y > 0 && fighter.velocity_y_q8 <= 0) {
        fighter.apex_reported = true;
        emit(CombatEvent{EventType::LaunchApex, frame_, 0U,
            fighter.config.id, 0U, BodySegment::Torso,
            fighter.x_q8, fighter.y_q8, fighter.velocity_y_q8, 0U, 0U,
            "combat.launch.apex"});
    }
    if (fighter.y_q8 == 0 && fighter.velocity_y_q8 <= 0) {
        fighter.launched = false;
        fighter.velocity_x_q8 = 0;
        fighter.velocity_y_q8 = 0;
    }
}

void CombatRuntime::update_facing() noexcept {
    if (player_one_.x_q8 < player_two_.x_q8) {
        player_one_.facing = 1;
        player_two_.facing = -1;
    } else if (player_one_.x_q8 > player_two_.x_q8) {
        player_one_.facing = -1;
        player_two_.facing = 1;
    }
}

FrameModifiers CombatRuntime::active_modifiers(const FighterRuntime& fighter) const noexcept {
    FrameModifiers result;
    const MoveDefinition* move = fighter.sequencer.move();
    if (move == nullptr) return result;

    const std::uint16_t current_frame = fighter.sequencer.move_frame();
    for (std::size_t index = 0; index < move->subroutine_count; ++index) {
        const FrameSubroutine& subroutine = move->subroutines[index];
        if (current_frame < subroutine.first_frame || current_frame > subroutine.last_frame) {
            continue;
        }
        result.speed_scale_q8 = multiply_scale(result.speed_scale_q8,
                                               subroutine.modifiers.speed_scale_q8);
        result.hitstop_scale_q8 = multiply_scale(result.hitstop_scale_q8,
                                                 subroutine.modifiers.hitstop_scale_q8);
        result.launch_scale_q8 = multiply_scale(result.launch_scale_q8,
                                                subroutine.modifiers.launch_scale_q8);
        result.hurtbox_scale_q8 = multiply_scale(result.hurtbox_scale_q8,
                                                 subroutine.modifiers.hurtbox_scale_q8);
        result.cancel_extension_frames = static_cast<std::uint16_t>(std::min<unsigned>(
            8U, result.cancel_extension_frames +
                subroutine.modifiers.cancel_extension_frames));
        result.reverse_direction = result.reverse_direction !=
                                   subroutine.modifiers.reverse_direction;
    }
    return result;
}

bool CombatRuntime::overlaps_hitbox(const FighterRuntime& attacker,
                                    const FighterRuntime& defender,
                                    const HitFrame& hit_frame,
                                    const FrameModifiers& modifiers,
                                    BodySegment& segment) const noexcept {
    Box hitbox = hit_frame.hitbox;
    const std::int8_t direction = modifiers.reverse_direction
        ? static_cast<std::int8_t>(-attacker.facing) : attacker.facing;
    if (direction < 0) {
        hitbox.x_q8 = saturate_i32(-static_cast<std::int64_t>(hitbox.x_q8) -
                                   hitbox.width_q8);
    }
    const FrameModifiers defender_modifiers = active_modifiers(defender);
    for (std::size_t index = 0; index < defender.config.hurtboxes.count; ++index) {
        const SegmentBox& target = defender.config.hurtboxes.segments[index];
        if ((hit_frame.target_mask & segment_bit(target.segment)) == 0U) continue;
        Box hurtbox = target.bounds;
        hurtbox.width_q8 = multiply_q8(hurtbox.width_q8,
                                      defender_modifiers.hurtbox_scale_q8);
        hurtbox.height_q8 = multiply_q8(hurtbox.height_q8,
                                       defender_modifiers.hurtbox_scale_q8);
        if (boxes_overlap(hitbox, attacker.x_q8, attacker.y_q8,
                          hurtbox, defender.x_q8, defender.y_q8)) {
            segment = target.segment;
            return true;
        }
    }
    return false;
}

void CombatRuntime::resolve_contacts() {
    struct Contact {
        FighterRuntime* attacker{};
        FighterRuntime* defender{};
        HitFrame hit_frame{};
        FrameModifiers modifiers{};
        BodySegment segment{BodySegment::Torso};
        bool blocked{};
        bool just_guard{};
    };
    std::array<Contact, 16> contacts{};
    std::size_t contact_count = 0U;

    const auto collect = [this, &contacts, &contact_count](
        FighterRuntime& attacker, FighterRuntime& defender) {
        const MoveDefinition* move = attacker.sequencer.move();
        if (move == nullptr || attacker.hits_this_move >= move->frames.maximum_hits) return;
        const std::uint16_t active_index = attacker.sequencer.active_frame_index();
        const FrameModifiers modifiers = active_modifiers(attacker);
        for (std::size_t index = 0; index < move->hit_frame_count; ++index) {
            const HitFrame& hit_frame = move->hit_frames[index];
            if (hit_frame.active_frame != active_index || contact_count >= contacts.size()) continue;
            BodySegment segment{};
            if (!overlaps_hitbox(attacker, defender, hit_frame, modifiers, segment)) continue;
            const bool blocked = defender.guarding;
            const bool just_guard = blocked && defender.guard_age > 0U &&
                                    defender.guard_age <= config_.just_guard_window_frames;
            contacts[contact_count++] = Contact{
                &attacker, &defender, hit_frame, modifiers, segment, blocked, just_guard
            };
            break;
        }
    };

    collect(player_one_, player_two_);
    collect(player_two_, player_one_);

    for (std::size_t index = 0; index < contact_count; ++index) {
        const Contact& contact = contacts[index];
        apply_contact(*contact.attacker, *contact.defender,
                      contact.hit_frame, contact.segment,
                      contact.blocked, contact.just_guard, contact.modifiers);
    }
}

void CombatRuntime::apply_contact(FighterRuntime& attacker, FighterRuntime& defender,
                                  const HitFrame& hit_frame, BodySegment segment,
                                  bool blocked, bool just_guard,
                                  const FrameModifiers& modifiers) {
    const MoveDefinition* move = attacker.sequencer.move();
    if (move == nullptr) return;
    ++attacker.hits_this_move;
    attacker.hit_confirmed = !blocked || just_guard;

    const std::uint32_t hype = attacker.style.multiplier_q8();
    std::int64_t damage = static_cast<std::int64_t>(move->frames.damage) *
                          hit_frame.damage_scale_q8 * hype /
                          (static_cast<std::int64_t>(kOneQ8) * kOneQ8);
    if (blocked) damage = just_guard ? damage / 4 : 0;
    damage = std::max<std::int64_t>(0, damage);

    const std::uint16_t hitstop_base = blocked
        ? move->frames.hitstop_on_block : move->frames.hitstop_on_hit;
    const auto hitstop = static_cast<std::uint16_t>(std::max<std::int64_t>(
        1, static_cast<std::int64_t>(hitstop_base) *
               modifiers.hitstop_scale_q8 / kOneQ8));
    hitstop_remaining_ = std::max(hitstop_remaining_, hitstop);

    if (blocked) {
        defender.blockstun_remaining = move->frames.blockstun_frames;
        defender.guarding = false;
        if (just_guard) {
            defender.style.register_just_guard();
            emit(CombatEvent{EventType::JustGuard, frame_, 0U,
                defender.config.id, attacker.config.id, segment,
                defender.x_q8, defender.y_q8, static_cast<std::int32_t>(damage),
                hitstop, 201U, "combat.defense.just_guard"});
        }
        emit(CombatEvent{EventType::Blocked, frame_, 0U,
            attacker.config.id, defender.config.id, segment,
            defender.x_q8, defender.y_q8, move->frames.guard_damage,
            hitstop, 202U, "combat.impact.block"});
    } else {
        defender.health = std::max(0, defender.health - saturate_i32(damage));
        defender.hitstun_remaining = move->frames.hitstun_frames;
        defender.guarding = false;
        const bool clean_cancel = attacker.sequencer.move_frame() <=
                                  move->frames.startup_frames + move->frames.active_frames + 2U;
        attacker.style.register_hit(static_cast<std::uint16_t>(
            std::min<std::int64_t>(damage, 65535)), clean_cancel);
        const std::int32_t launch_scale = multiply_q8(1, modifiers.launch_scale_q8);
        defender.velocity_x_q8 = multiply_q8(
            move->launch.horizontal_q8 * attacker.facing, modifiers.launch_scale_q8);
        defender.velocity_y_q8 = multiply_q8(
            move->launch.vertical_q8, modifiers.launch_scale_q8);
        if (defender.velocity_x_q8 == 0 && defender.velocity_y_q8 == 0) {
            defender.velocity_x_q8 = multiply_q8(
                move->frames.pushback_q8 * attacker.facing, modifiers.launch_scale_q8);
        }
        (void)launch_scale;
        defender.launched = defender.velocity_x_q8 != 0 || defender.velocity_y_q8 != 0;
        defender.apex_reported = false;
        emit(CombatEvent{EventType::Hit, frame_, 0U,
            attacker.config.id, defender.config.id, segment,
            defender.x_q8, defender.y_q8, saturate_i32(damage),
            hitstop, move == &heavy_ ? 102U : 101U,
            move == &heavy_ ? "combat.impact.heavy" : "combat.impact.light"});
        if (defender.launched) {
            emit(CombatEvent{EventType::LaunchStarted, frame_, 0U,
                attacker.config.id, defender.config.id, segment,
                defender.x_q8, defender.y_q8, defender.velocity_y_q8,
                hitstop, 203U, "combat.launch.start"});
        }
        if (defender.health == 0) {
            emit(CombatEvent{EventType::Knockout, frame_, 0U,
                attacker.config.id, defender.config.id, segment,
                defender.x_q8, defender.y_q8, 0, hitstop, 204U,
                "combat.round.knockout"});
        }
    }

    emit(CombatEvent{EventType::HitStopStarted, frame_, 0U,
        attacker.config.id, defender.config.id, segment,
        defender.x_q8, defender.y_q8, hitstop, hitstop, 205U,
        "combat.hitstop"});
}

FighterView CombatRuntime::view(const FighterRuntime& fighter) const noexcept {
    return FighterView{
        fighter.config.id, fighter.health, fighter.x_q8, fighter.y_q8,
        fighter.velocity_x_q8, fighter.velocity_y_q8, fighter.facing,
        fighter.sequencer.phase(), fighter.sequencer.move_frame(),
        fighter.hitstun_remaining, fighter.guarding, fighter.launched,
        fighter.style.points(), fighter.style.multiplier_q8()
    };
}

FighterView CombatRuntime::player_one() const noexcept { return view(player_one_); }
FighterView CombatRuntime::player_two() const noexcept { return view(player_two_); }
Frame CombatRuntime::frame() const noexcept { return frame_; }
std::uint16_t CombatRuntime::hitstop_remaining() const noexcept { return hitstop_remaining_; }
std::span<const CombatEvent> CombatRuntime::last_events() const noexcept { return last_events_; }
const CombatTimeline& CombatRuntime::timeline() const noexcept { return timeline_; }
bool CombatRuntime::event_overflowed() const noexcept { return event_overflowed_; }

std::uint64_t CombatRuntime::state_hash() const noexcept {
    std::uint64_t hash = 14695981039346656037ULL;
    const auto add = [&hash](std::uint64_t value) {
        for (unsigned shift = 0U; shift < 64U; shift += 8U) {
            hash = (hash ^ static_cast<std::uint8_t>(value >> shift)) * 1099511628211ULL;
        }
    };
    add(frame_);
    add(hitstop_remaining_);
    const auto add_fighter = [&add](const FighterRuntime& fighter) {
        add(fighter.config.id);
        add(static_cast<std::uint32_t>(fighter.health));
        add(static_cast<std::uint32_t>(fighter.x_q8));
        add(static_cast<std::uint32_t>(fighter.y_q8));
        add(static_cast<std::uint32_t>(fighter.velocity_x_q8));
        add(static_cast<std::uint32_t>(fighter.velocity_y_q8));
        add(static_cast<std::uint8_t>(fighter.facing));
        add(static_cast<std::uint8_t>(fighter.sequencer.phase()));
        add(fighter.sequencer.move_frame());
        add(fighter.hitstun_remaining);
        add(fighter.blockstun_remaining);
        add(fighter.guard_age);
        add(fighter.hits_this_move);
        add(fighter.hurtbox_scale_q8);
        add(static_cast<std::uint8_t>(fighter.guarding));
        add(static_cast<std::uint8_t>(fighter.launched));
        add(static_cast<std::uint8_t>(fighter.hit_confirmed));
        add(fighter.style.points());
    };
    add_fighter(player_one_);
    add_fighter(player_two_);
    return hash;
}

void CombatRuntime::emit(CombatEvent event) {
    if (event_overflowed_) return;
    if (last_events_.size() >= config_.event_limit) {
        event_overflowed_ = true;
        return;
    }
    event.frame = frame_;
    event.sequence = ++event_sequence_;
    last_events_.push_back(event);
    if (!timeline_.append(event)) event_overflowed_ = true;
}

std::string dump_replay(const ReplayStamp& stamp,
                        std::span<const CombatEvent> events) {
    std::ostringstream output;
    output << "POTREBY-REPLAY-DUMP 1\n"
           << "build_commit=" << safe_commit(stamp.build_commit) << '\n'
           << "frame=" << stamp.frame << '\n'
           << "state_hash=" << std::hex << std::setw(16) << std::setfill('0')
           << stamp.state_hash << std::dec << '\n'
           << "event_count=" << events.size() << '\n';
    for (const CombatEvent& event : events) {
        output << "event=" << event.frame << ',' << event.sequence << ','
               << event_name(event.type) << ',' << event.source_fighter << ','
               << event.target_fighter << ','
               << static_cast<unsigned>(event.segment) << ','
               << event.position_x_q8 << ',' << event.position_y_q8 << ','
               << event.magnitude << ',' << event.hitstop_frames << ','
               << event.cue_id << ',' << safe_cue(event.cue) << '\n';
    }
    return output.str();
}

} // namespace potreby::combat
