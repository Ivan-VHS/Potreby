#include "combat_engine_v1.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace potreby {
namespace {

constexpr std::int32_t kBodyHalfWidth = 22;
constexpr std::int32_t kMinimumSeparation = kBodyHalfWidth * 2;
constexpr std::int32_t kMaximumHealth = 100000;
constexpr std::int32_t kMaximumDamage = 10000;
constexpr std::uint16_t kKnownButtons =
    ButtonLight | ButtonHeavy | ButtonSpecial | ButtonGuard | ButtonParry |
    ButtonThrow | ButtonDash | ButtonUp | ButtonDown | ButtonLeft |
    ButtonRight | ButtonTech;

std::uint32_t next_random(std::uint32_t& state) noexcept
{
    if (state == 0) state = 0x9e3779b9u;
    state ^= state << 13u;
    state ^= state >> 17u;
    state ^= state << 5u;
    return state;
}

std::uint64_t hash_byte(std::uint64_t hash, std::uint8_t value) noexcept
{
    return (hash ^ value) * 1099511628211ULL;
}

template <typename T>
std::uint64_t hash_integer(std::uint64_t hash, T value) noexcept
{
    using Unsigned = std::make_unsigned_t<T>;
    Unsigned bits = static_cast<Unsigned>(value);
    for (std::size_t index = 0; index < sizeof(T); ++index) {
        hash = hash_byte(hash, static_cast<std::uint8_t>(bits & 0xffu));
        bits >>= 8u;
    }
    return hash;
}

bool valid_rect(const CombatRect& rect) noexcept
{
    return rect.width > 0 && rect.height > 0 &&
           rect.width <= 4096 && rect.height <= 4096 &&
           std::abs(rect.x) <= 100000 && std::abs(rect.y) <= 100000;
}

std::int32_t clamp_int(std::int32_t value, std::int32_t minimum,
                       std::int32_t maximum) noexcept
{
    return std::max(minimum, std::min(value, maximum));
}

bool in_frame_window(std::uint32_t frame, std::uint16_t first,
                     std::uint16_t last) noexcept
{
    return last >= first && frame >= first && frame <= last;
}

bool can_block(HitLevel level, bool crouching) noexcept
{
    switch (level) {
    case HitLevel::Mid: return true;
    case HitLevel::Low: return crouching;
    case HitLevel::Overhead: return !crouching;
    case HitLevel::Throw: return false;
    }
    return false;
}

} // namespace

std::vector<std::string> validate_move(const MoveDefinition& move)
{
    std::vector<std::string> errors;
    const auto& frame = move.frames;
    const std::uint32_t active_end =
        static_cast<std::uint32_t>(frame.startup) + frame.active;
    const std::uint32_t total =
        active_end + frame.recovery;

    if (move.id.empty()) errors.emplace_back("move id must not be empty");
    if (move.command == ButtonNone || (move.command & ~kKnownButtons) != 0)
        errors.emplace_back("move command must contain known input bits");
    if (frame.startup == 0 || frame.active == 0 || frame.recovery == 0 ||
        total > 3600u) {
        errors.emplace_back("startup, active and recovery must be positive and bounded");
    }
    if (frame.damage < 0 || frame.damage > kMaximumDamage ||
        frame.chip_damage < 0 || frame.chip_damage > frame.damage ||
        frame.guard_damage < 0 || frame.guard_damage > 10000 ||
        frame.pushback < 0 || frame.pushback > 10000) {
        errors.emplace_back("damage, chip, guard damage or pushback is outside bounds");
    }
    if (frame.hitstop > 120 || frame.hitlag > 120 ||
        frame.hitstun > 3600 || frame.blockstun > 3600 ||
        frame.knockdown_ticks > 3600 || frame.wakeup_ticks > 3600) {
        errors.emplace_back("hitstop, hitlag or stun timing is outside bounds");
    }
    if (frame.cancel_last < frame.cancel_first ||
        (frame.cancel_last != 0 &&
         frame.cancel_last >= total)) {
        errors.emplace_back("cancel window is invalid for the move timeline");
    }
    if (frame.invulnerable_last < frame.invulnerable_first ||
        (frame.invulnerable_last != 0 &&
         frame.invulnerable_last >= total)) {
        errors.emplace_back("invulnerability window is invalid");
    }
    if (frame.armor_last < frame.armor_first ||
        (frame.armor_last != 0 && frame.armor_last >= total)) {
        errors.emplace_back("armor window is invalid");
    }
    if (frame.juggle_cost > 8 || frame.max_juggle > 16 ||
        frame.resource_cost > 1000 || frame.priority < -100 || frame.priority > 100 ||
        std::abs(frame.launch_x) > 10000 || frame.launch_y < 0 || frame.launch_y > 10000) {
        errors.emplace_back("juggle, resource cost or priority is outside bounds");
    }
    if (frame.ground_bounce && frame.launch_y <= 0) errors.emplace_back("ground bounce requires positive launch_y");
    if (move.min_range < 0 || move.max_range <= move.min_range ||
        move.max_range > 100000 || move.ai_weight > 10000 ||
        move.ai_cooldown > 255) {
        errors.emplace_back("move range or AI weighting is invalid");
    }
    for (const auto& box : frame.hitboxes) {
        if (!valid_rect(box.bounds) || box.first_frame > box.last_frame ||
            box.first_frame < frame.startup ||
            box.last_frame >= active_end) {
            errors.emplace_back("hitbox frame window or bounds are invalid");
            break;
        }
    }
    return errors;
}

std::vector<std::string> validate_moveset(const std::vector<MoveDefinition>& moves)
{
    std::vector<std::string> errors;
    if (moves.empty()) {
        errors.emplace_back("moveset must contain at least one move");
        return errors;
    }
    if (moves.size() > kMaxAiMoves) {
        errors.emplace_back("moveset exceeds the deterministic AI move limit");
        return errors;
    }

    for (std::size_t index = 0; index < moves.size(); ++index) {
        const auto move_errors = validate_move(moves[index]);
        const std::string prefix = "moves[" + std::to_string(index) + "]: ";
        for (const auto& error : move_errors) errors.push_back(prefix + error);
        for (std::size_t previous = 0; previous < index; ++previous) {
            if (moves[previous].id == moves[index].id) {
                errors.push_back(prefix + "duplicate move id '" + moves[index].id + "'");
                break;
            }
        }
    }
    return errors;
}

CombatPhase phase_for_frame(const MoveFrameData& frames,
                            std::uint32_t local_frame) noexcept
{
    if (local_frame < frames.startup) return CombatPhase::Startup;
    if (local_frame < static_cast<std::uint32_t>(frames.startup) + frames.active)
        return CombatPhase::Active;
    if (local_frame < static_cast<std::uint32_t>(frames.startup) +
                      frames.active + frames.recovery)
        return CombatPhase::Recovery;
    return CombatPhase::Neutral;
}

std::int32_t combo_scaled_damage(std::int32_t damage, std::uint32_t combo_hits,
                                 const CombatEngineConfig& config) noexcept
{
    if (damage <= 0) return 0;
    const std::uint32_t step = config.combo_scale_step_percent;
    const std::uint32_t floor = std::min<std::uint32_t>(
        config.combo_scale_floor_percent, 100u);
    const std::uint32_t reduction = std::min<std::uint32_t>(
        combo_hits * step, 100u - floor);
    const std::uint32_t scale = std::max(floor, 100u - reduction);
    return std::max<std::int32_t>(1, damage * static_cast<std::int32_t>(scale) / 100);
}

bool overlaps(const CombatRect& first, const CombatRect& second) noexcept
{
    if (first.width <= 0 || first.height <= 0 ||
        second.width <= 0 || second.height <= 0) return false;
    const std::int64_t first_right = static_cast<std::int64_t>(first.x) + first.width;
    const std::int64_t second_right = static_cast<std::int64_t>(second.x) + second.width;
    const std::int64_t first_top = static_cast<std::int64_t>(first.y) + first.height;
    const std::int64_t second_top = static_cast<std::int64_t>(second.y) + second.height;
    return first.x < second_right && second.x < first_right &&
           first.y < second_top && second.y < first_top;
}

std::size_t choose_weighted_move(std::uint32_t& random_state,
                                 const std::vector<AiMoveCandidate>& candidates,
                                 std::int32_t distance,
                                 std::size_t previous_move,
                                 std::uint32_t previous_repeat) noexcept
{
    std::uint64_t total_weight = 0;
    bool has_alternative = false;
    for (const auto& candidate : candidates) {
        if (candidate.weight == 0 || distance < candidate.min_range ||
            distance > candidate.max_range) continue;
        if (candidate.move_index != previous_move) has_alternative = true;
    }

    for (const auto& candidate : candidates) {
        if (candidate.weight == 0 || distance < candidate.min_range ||
            distance > candidate.max_range ||
            (has_alternative && candidate.move_index == previous_move)) continue;
        total_weight += candidate.weight;
    }
    if (total_weight == 0) return kNoMove;

    const std::uint64_t roll = next_random(random_state) % total_weight;
    std::uint64_t cursor = 0;
    for (const auto& candidate : candidates) {
        if (candidate.weight == 0 || distance < candidate.min_range ||
            distance > candidate.max_range ||
            (has_alternative && candidate.move_index == previous_move)) continue;
        cursor += candidate.weight;
        if (roll < cursor) return candidate.move_index;
    }

    // This branch is unreachable for a valid non-overflowing candidate sum.
    (void)previous_repeat;
    return kNoMove;
}

void CombatEngineV1::start(const CombatEngineConfig& config,
                           const FighterDefinition& player_one,
                           const FighterDefinition& player_two)
{
    const auto valid_fighter = [&config](const FighterDefinition& fighter) {
        if (fighter.name.empty() || fighter.max_health <= 0 ||
            fighter.max_health > kMaximumHealth ||
            fighter.max_guard <= 0 || fighter.max_guard > 10000 ||
            fighter.movement_speed < 0 || fighter.movement_speed > 100 ||
            fighter.gravity < 0 || fighter.gravity > 100 ||
            fighter.weight <= 0 || fighter.weight > 10000 ||
            fighter.start_x < 0 || fighter.start_x > config.arena_width) return false;
        if (fighter.hurtboxes.empty() || fighter.hurtboxes.size() > 16) return false;
        for (const auto& hurtbox : fighter.hurtboxes) {
            if (!valid_rect(hurtbox.bounds)) return false;
        }
        return validate_moveset(fighter.moves).empty();
    };

    if (config.arena_width < 300 || config.arena_width > 100000 ||
        config.round_ticks == 0 || config.round_ticks > 360000u ||
        config.input_buffer_ticks == 0 ||
        config.input_buffer_ticks > kInputHistorySize ||
        config.perfect_defend_window > 8 || config.parry_window == 0 ||
        config.parry_window > 12 ||
        config.combo_scale_floor_percent > 100 ||
        config.max_juggle_hits == 0 || config.max_juggle_hits > 16 ||
        !valid_fighter(player_one) || !valid_fighter(player_two)) {
        throw std::invalid_argument("Combat engine configuration or fighter data is invalid");
    }

    config_ = config;
    definitions_ = {player_one, player_two};
    fighters_ = {};
    events_.clear();
    event_sequence_ = 0;
    tick_ = 0;
    timer_ticks_ = config.round_ticks;
    random_state_ = config.seed == 0 ? 0x50545242u : config.seed;
    intro_remaining_ = config.intro_ticks;
    hitstop_ticks_ = 0;
    winner_ = -1;
    round_state_ = intro_remaining_ > 0 ? RoundState::Intro : RoundState::Active;

    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        auto& state = fighters_[index];
        const auto& definition = definitions_[index];
        state.health = definition.max_health;
        state.guard = definition.max_guard;
        state.x = clamp_int(definition.start_x, kBodyHalfWidth,
                            config.arena_width - kBodyHalfWidth);
        state.facing = index == 0 ? 1 : -1;
        state.state = 0;
        state.guard_age = 1000;
        state.input_history.fill(ButtonNone);
        state.move_cooldowns.fill(0);
    }
    update_facing();
    if (round_state_ == RoundState::Active)
        emit(CombatEventType::RoundStarted, 0, 1, 0, {});
}

bool CombatEngineV1::active() const noexcept { return round_state_ != RoundState::Finished; }
bool CombatEngineV1::finished() const noexcept { return round_state_ == RoundState::Finished; }
std::uint32_t CombatEngineV1::tick() const noexcept { return tick_; }
std::uint32_t CombatEngineV1::timer_ticks() const noexcept { return timer_ticks_; }
std::int32_t CombatEngineV1::hitstop_ticks() const noexcept { return hitstop_ticks_; }
std::int32_t CombatEngineV1::winner() const noexcept { return winner_; }
RoundState CombatEngineV1::round_state() const noexcept { return round_state_; }

const CombatFighterSnapshot& CombatEngineV1::fighter(std::size_t index) const
{
    if (index >= fighters_.size()) throw std::out_of_range("fighter index must be 0 or 1");
    return fighters_[index];
}
const std::vector<CombatEvent>& CombatEngineV1::events() const noexcept { return events_; }

void CombatEngineV1::emit(CombatEventType type, std::size_t actor, std::size_t target,
                          std::int32_t damage, const std::string& move_id)
{
    events_.push_back({++event_sequence_, tick_, type,
                       static_cast<std::uint8_t>(actor),
                       static_cast<std::uint8_t>(target), damage, move_id});
    if (events_.size() > 512) events_.erase(events_.begin(), events_.begin() + 128);
}

void CombatEngineV1::push_input(CombatFighterSnapshot& fighter,
                                const CombatInputFrame& input) noexcept
{
    fighter.input_history[fighter.history_cursor] =
        static_cast<std::uint16_t>(input.buttons & kKnownButtons);
    fighter.history_cursor = static_cast<std::uint8_t>(
        (fighter.history_cursor + 1u) % kInputHistorySize);
    fighter.history_count = static_cast<std::uint8_t>(
        std::min<std::size_t>(kInputHistorySize, fighter.history_count + 1u));
    fighter.current_buttons = static_cast<std::uint16_t>(input.buttons & kKnownButtons);
    fighter.crouching = has_button(input.buttons, ButtonDown) || input.vertical < 0;
}

bool CombatEngineV1::has_buffered_command(const CombatFighterSnapshot& fighter,
                                          std::uint16_t command) const noexcept
{
    if (command == ButtonNone) return false;
    const auto count = std::min<std::size_t>(
        fighter.history_count, config_.input_buffer_ticks);
    for (std::size_t age = 0; age < count; ++age) {
        const std::size_t index =
            (static_cast<std::size_t>(fighter.history_cursor) + kInputHistorySize - 1u - age) %
            kInputHistorySize;
        if ((fighter.input_history[index] & command) == command) return true;
    }
    return false;
}

std::size_t CombatEngineV1::matching_move(std::size_t fighter_index) const noexcept
{
    const auto& fighter = fighters_[fighter_index];
    const auto& moves = definitions_[fighter_index].moves;
    std::size_t selected = kNoMove;
    std::int16_t selected_priority = std::numeric_limits<std::int16_t>::min();

    for (std::size_t index = 0; index < moves.size(); ++index) {
        if (fighter.move_cooldowns[index] > 0 ||
            fighter.meter < moves[index].frames.resource_cost ||
            !has_buffered_command(fighter, moves[index].command)) continue;
        const auto priority = moves[index].frames.priority;
        if (selected == kNoMove || priority > selected_priority) {
            selected = index;
            selected_priority = priority;
        }
    }
    return selected;
}

bool CombatEngineV1::start_move(std::size_t fighter_index, std::size_t move_index,
                                bool cancelled)
{
    if (fighter_index >= fighters_.size() ||
        move_index >= definitions_[fighter_index].moves.size()) return false;
    auto& state = fighters_[fighter_index];
    const auto& move = definitions_[fighter_index].moves[move_index];
    if (state.meter < move.frames.resource_cost ||
        state.move_cooldowns[move_index] > 0) return false;

    state.meter -= move.frames.resource_cost;
    state.current_move = static_cast<std::int32_t>(move_index);
    state.move_frame = 0;
    state.has_hit_this_move = false;
    state.armor_hits = move.frames.armor_hits;
    state.invulnerability_ticks = 0;
    state.guarding = false;
    state.parry_ticks = 0;
    state.state = CombatState::Startup;
    state.state_ticks = 0;
    if (cancelled) {
        state.combo_hits = std::min(state.combo_hits + 1, 32);
        emit(CombatEventType::MoveCancelled, fighter_index, 1u - fighter_index, 0, move.id);
    } else {
        emit(CombatEventType::MoveStarted, fighter_index, 1u - fighter_index, 0, move.id);
    }
    return true;
}

void CombatEngineV1::update_fighter(std::size_t fighter_index,
                                    const CombatInputFrame& input)
{
    auto& state = fighters_[fighter_index];
    const auto& definition = definitions_[fighter_index];
    const auto& opponent = fighters_[1u - fighter_index];
    if (state.health <= 0) {
        state.state = CombatState::Defeated;
        return;
    }
    for (auto& cooldown : state.move_cooldowns) {
        if (cooldown > 0) --cooldown;
    }
    if (state.tech_lockout > 0) --state.tech_lockout;
    if (state.hitlag_ticks > 0) {
        --state.hitlag_ticks;
        return;
    }

    const bool guard_pressed = has_button(input.buttons, ButtonGuard);
    const bool parry_pressed = has_button(input.buttons, ButtonParry);
    const bool guard_started = guard_pressed && !has_button(state.previous_buttons, ButtonGuard);
    if (guard_started) state.guard_age = 0;
    else if (state.guard_age < 1000) ++state.guard_age;
    const bool parry_started = parry_pressed &&
        !has_button(state.previous_buttons, ButtonParry);
    if (parry_started) state.parry_ticks = std::max<std::int32_t>(
        state.parry_ticks, config_.parry_window);
    else if (state.parry_ticks > 0) --state.parry_ticks;

    if (state.state == CombatState::Hitstun) {
        if (state.hitstun_ticks > 0) --state.hitstun_ticks;
        if (state.hitstun_ticks == 0) {
            state.state = state.y > 0 ? CombatState::Airborne : CombatState::Neutral;
            state.state_ticks = 0;
        }
        return;
    }
    if (state.state == CombatState::Blockstun) {
        if (state.blockstun_ticks > 0) --state.blockstun_ticks;
        if (state.blockstun_ticks == 0) {
            state.state = CombatState::Neutral;
            state.state_ticks = 0;
        }
        return;
    }
    if (state.state == CombatState::Knockdown) {
        if (has_button(input.buttons, ButtonTech) && state.tech_lockout == 0) {
            state.knockdown_ticks = 0;
            state.wakeup_ticks = 6;
            state.tech_lockout = 18;
            state.state = CombatState::Wakeup;
            state.velocity_x = -state.facing * 5;
            emit(CombatEventType::TechRoll, fighter_index, 1u - fighter_index, 0, {});
        } else if (state.knockdown_ticks > 0) {
            --state.knockdown_ticks;
        }
        if (state.knockdown_ticks == 0 && state.state == CombatState::Knockdown) {
            if (state.wakeup_ticks <= 0) state.wakeup_ticks = 8;
            state.state = CombatState::Wakeup;
        }
        return;
    }
    if (state.state == CombatState::Wakeup) {
        if (state.wakeup_ticks > 0) --state.wakeup_ticks;
        if (state.wakeup_ticks == 0) {
            state.state = CombatState::Neutral;
            state.juggle_hits = 0;
            emit(CombatEventType::Wakeup, fighter_index, 1u - fighter_index, 0, {});
        }
        return;
    }
    if (state.state == CombatState::GuardBreak) {
        if (state.state_ticks > 0) --state.state_ticks;
        if (state.state_ticks == 0) {
            state.guard = std::max(1, definition.max_guard / 3);
            state.state = CombatState::Neutral;
        }
        return;
    }

    if (state.y > 0 || state.state == CombatState::Airborne) {
        state.state = CombatState::Airborne;
        return;
    }

    if (state.current_move >= 0) {
        const auto move_index = static_cast<std::size_t>(state.current_move);
        const auto& move = definition.moves[move_index];
        const auto& frame = move.frames;
        const bool cancel_open = frame.cancel_last >= frame.cancel_first &&
            frame.cancel_last != 0 &&
            in_frame_window(static_cast<std::uint32_t>(state.move_frame),
                            frame.cancel_first, frame.cancel_last);
        const auto next_move = matching_move(fighter_index);
        if (cancel_open && next_move != kNoMove && start_move(fighter_index, next_move, true))
            return;

        const auto phase = phase_for_frame(frame, static_cast<std::uint32_t>(state.move_frame));
        switch (phase) {
        case CombatPhase::Startup: state.state = CombatState::Startup; break;
        case CombatPhase::Active: state.state = CombatState::Active; break;
        case CombatPhase::Recovery: state.state = CombatState::Recovery; break;
        case CombatPhase::Neutral: state.current_move = -1; state.state = CombatState::Neutral; break;
        }
        return;
    }

    if (parry_started && !state.guarding) {
        state.state = CombatState::Parrying;
    } else if (guard_pressed) {
        state.guarding = true;
        state.state = CombatState::Guarding;
    } else {
        state.guarding = false;
        state.state = CombatState::Neutral;
    }

    const auto next_move = matching_move(fighter_index);
    if (next_move != kNoMove && start_move(fighter_index, next_move, false)) return;

    if (state.state == CombatState::Guarding || state.state == CombatState::Parrying) return;

    const std::int32_t direction = input.horizontal != 0
        ? (input.horizontal > 0 ? 1 : -1)
        : (has_button(input.buttons, ButtonRight) ? 1 :
           has_button(input.buttons, ButtonLeft) ? -1 : 0);
    if (direction != 0) {
        const std::int32_t speed = has_button(input.buttons, ButtonDash)
            ? definition.movement_speed * 2 : definition.movement_speed;
        state.x = clamp_int(state.x + direction * speed, kBodyHalfWidth,
                            config_.arena_width - kBodyHalfWidth);
        state.state = CombatState::Neutral;
    }
    if (opponent.health <= 0) state.state = CombatState::Neutral;
}

void CombatEngineV1::resolve_contacts()
{
    struct Contact {
        std::size_t attacker = 0;
        std::size_t defender = 1;
        std::size_t move = 0;
        HitboxFrame hitbox{};
    };
    std::array<Contact, 2> contacts{};
    std::size_t count = 0;

    for (std::size_t attacker = 0; attacker < 2; ++attacker) {
        const auto& state = fighters_[attacker];
        if (state.current_move < 0 || state.has_hit_this_move) continue;
        const auto move_index = static_cast<std::size_t>(state.current_move);
        const auto& move = definitions_[attacker].moves[move_index];
        const auto& frame = move.frames;
        if (phase_for_frame(frame, static_cast<std::uint32_t>(state.move_frame)) !=
            CombatPhase::Active) continue;

        HitboxFrame active_box{};
        bool found_box = frame.hitboxes.empty();
        if (frame.hitboxes.empty()) {
            active_box.first_frame = frame.startup;
            active_box.last_frame = static_cast<std::uint16_t>(
                frame.startup + frame.active - 1u);
            active_box.bounds = {22, 58, std::max(24, move.max_range - 22), 56};
        } else {
            for (const auto& box : frame.hitboxes) {
                if (in_frame_window(static_cast<std::uint32_t>(state.move_frame),
                                    box.first_frame, box.last_frame)) {
                    active_box = box;
                    found_box = true;
                    break;
                }
            }
        }
        if (!found_box) continue;

        const std::size_t defender = 1u - attacker;
        const auto world_box = world_hitbox(attacker, active_box);
        bool connected = false;
        for (const auto& hurtbox : definitions_[defender].hurtboxes) {
            if (overlaps(world_box, world_hurtbox(defender, hurtbox))) {
                connected = true;
                break;
            }
        }
        if (!connected) continue;

        contacts[count++] = {attacker, defender, move_index, active_box};
    }

    if (count == 2) {
        const auto& first = definitions_[contacts[0].attacker].moves[contacts[0].move];
        const auto& second = definitions_[contacts[1].attacker].moves[contacts[1].move];
        const int difference = first.frames.priority - second.frames.priority;
        if (std::abs(difference) >= 3) {
            const std::size_t loser = difference > 0 ? 1u : 0u;
            const std::size_t winner = 1u - loser;
            const auto& winning_move = definitions_[contacts[winner].attacker].moves[contacts[winner].move];
            if (!winning_move.frames.armor_break) {
                emit(CombatEventType::Clash, contacts[winner].attacker,
                     contacts[loser].attacker, 0, winning_move.id);
                count = 1;
                contacts[0] = contacts[winner];
            }
        } else {
            emit(CombatEventType::Trade, contacts[0].attacker, contacts[1].attacker, 0, {});
        }
    }

    for (std::size_t index = 0; index < count; ++index) {
        const auto& contact = contacts[index];
        const auto& move = definitions_[contact.attacker].moves[contact.move];
        apply_contact(contact.attacker, contact.defender, move, contact.hitbox);
    }
}

void CombatEngineV1::apply_contact(std::size_t attacker_index,
                                   std::size_t defender_index,
                                   const MoveDefinition& move,
                                   const HitboxFrame& hitbox)
{
    auto& attacker = fighters_[attacker_index];
    auto& defender = fighters_[defender_index];
    const auto& frame = move.frames;
    if (attacker.has_hit_this_move || defender.health <= 0) return;

    const bool has_invulnerability_window = defender.current_move >= 0 &&
        (definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
             .frames.invulnerable_first != 0 ||
         definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
             .frames.invulnerable_last != 0);
    const bool defender_invulnerable = defender.invulnerability_ticks > 0 ||
        (has_invulnerability_window &&
         in_frame_window(static_cast<std::uint32_t>(defender.move_frame),
             definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
                 .frames.invulnerable_first,
             definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
                 .frames.invulnerable_last));
    if (defender_invulnerable) return;

    const bool facing_attacker = defender.facing == (attacker.x >= defender.x ? 1 : -1);
    const bool can_guard = defender.guarding && facing_attacker &&
                           can_block(hitbox.level, defender.crouching) &&
                           !frame.unblockable;
    const bool parry = defender.parry_ticks > 0 && facing_attacker;
    const bool just_defend = can_guard &&
        defender.guard_age <= config_.perfect_defend_window;
    const bool armor_active = defender.current_move >= 0 &&
        defender.armor_hits > 0 &&
        (definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
             .frames.armor_first != 0 ||
         definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
             .frames.armor_last != 0) &&
        in_frame_window(static_cast<std::uint32_t>(defender.move_frame),
            definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
                .frames.armor_first,
            definitions_[defender_index].moves[static_cast<std::size_t>(defender.current_move)]
                .frames.armor_last) &&
        !frame.armor_break;

    attacker.has_hit_this_move = true;
    attacker.hitlag_ticks = std::max(attacker.hitlag_ticks, static_cast<int>(frame.hitlag));
    attacker.meter = std::min(1000, attacker.meter + 30);

    if (parry) {
        defender.parry_ticks = 0;
        defender.meter = std::min(1000, defender.meter + 65);
        defender.state = CombatState::Neutral;
        defender.guarding = false;
        attacker.current_move = -1;
        attacker.move_frame = 0;
        attacker.state = CombatState::Hitstun;
        attacker.hitstun_ticks = std::max(6, static_cast<int>(frame.blockstun));
        attacker.velocity_x = -attacker.facing * std::max(3, frame.pushback / 2);
        hitstop_ticks_ = std::max(hitstop_ticks_, 6);
        emit(CombatEventType::Parry, defender_index, attacker_index, 0, move.id);
        return;
    }

    if (armor_active) {
        --defender.armor_hits;
        const std::int32_t absorbed_damage = std::max(1, frame.damage / 5);
        defender.health = std::max(1, defender.health - absorbed_damage);
        defender.recoverable_health = std::min(
            definitions_[defender_index].max_health - defender.health,
            defender.recoverable_health + absorbed_damage);
        hitstop_ticks_ = std::max(hitstop_ticks_, static_cast<int>(frame.hitstop / 2));
        emit(CombatEventType::ArmorAbsorbed, attacker_index, defender_index,
             absorbed_damage, move.id);
        return;
    }

    if (can_guard) {
        const std::int32_t chip = just_defend ? 0 : frame.chip_damage;
        defender.health = std::max(1, defender.health - chip);
        defender.recoverable_health = std::min(
            definitions_[defender_index].max_health - defender.health,
            defender.recoverable_health + chip);
        defender.guard = std::max(0, defender.guard - frame.guard_damage);
        defender.blockstun_ticks = std::max<std::int32_t>(
            1, frame.blockstun + std::max(0, frame.on_block_advantage));
        defender.state = CombatState::Blockstun;
        defender.current_move = -1;
        defender.move_frame = 0;
        defender.guarding = true;
        defender.velocity_x = attacker.facing * std::max(1, frame.pushback / 2);
        hitstop_ticks_ = std::max(hitstop_ticks_, static_cast<int>(
            just_defend ? frame.hitstop : frame.hitstop / 2));
        if (defender.guard == 0) {
            defender.state = CombatState::GuardBreak;
            defender.state_ticks = 48;
            defender.blockstun_ticks = 0;
            defender.guarding = false;
            emit(CombatEventType::GuardBreak, attacker_index, defender_index, chip, move.id);
        } else if (just_defend) {
            defender.meter = std::min(1000, defender.meter + 40);
            emit(CombatEventType::JustDefend, defender_index, attacker_index, 0, move.id);
        } else {
            emit(CombatEventType::Block, attacker_index, defender_index, chip, move.id);
        }
        return;
    }

    const bool counter = defender.state == CombatState::Startup ||
                         defender.state == CombatState::Recovery ||
                         defender.current_move >= 0;
    const bool punish = defender.state == CombatState::Recovery;
    std::int32_t damage = combo_scaled_damage(frame.damage,
        static_cast<std::uint32_t>(std::max(0, attacker.combo_hits)), config_);
    if (counter) damage = damage * 125 / 100;
    if (defender.y > 0) {
        const std::int32_t juggle_limit = std::min<std::int32_t>(
            config_.max_juggle_hits, frame.max_juggle);
        if (defender.juggle_hits >= juggle_limit ||
            defender.juggle_hits + frame.juggle_cost > juggle_limit) {
            damage = damage * 80 / 100;
        } else {
            defender.juggle_hits += frame.juggle_cost;
        }
    } else {
        defender.juggle_hits = 0;
    }

    const bool at_wall = defender.x <= kMinimumSeparation ||
        defender.x >= config_.arena_width - kMinimumSeparation;
    const std::int32_t authored_impulse = frame.launch_x != 0
        ? std::abs(frame.launch_x) : std::max(1, frame.pushback);
    const std::int32_t weighted_impulse = std::max(1,
        authored_impulse * 100 / std::max(1, definitions_[defender_index].weight));
    if (at_wall && frame.wall_bounce) {
        defender.velocity_x = -attacker.facing * std::max(5, weighted_impulse);
        emit(CombatEventType::WallBounce, attacker_index, defender_index, 0, move.id);
    } else {
        defender.velocity_x = attacker.facing * weighted_impulse;
    }
    defender.velocity_y = std::max(0, frame.launch_y);
    defender.ground_bounce_pending = frame.ground_bounce && frame.launch_y > 0;
    defender.health = std::max(0, defender.health - damage);
    defender.current_move = -1;
    defender.move_frame = 0;
    defender.guarding = false;
    defender.parry_ticks = 0;
    defender.hitstun_ticks = frame.hitstun;
    defender.state_ticks = 0;
    defender.recoverable_health = 0;

    if (defender.health == 0) {
        defender.state = CombatState::Defeated;
    } else if (frame.hard_knockdown || frame.knockdown_ticks > 0) {
        defender.state = CombatState::Knockdown;
        defender.knockdown_ticks = frame.knockdown_ticks;
        defender.wakeup_ticks = frame.wakeup_ticks;
        defender.hitstun_ticks = 0;
        defender.velocity_y = 0;
        emit(CombatEventType::Knockdown, attacker_index, defender_index, damage, move.id);
    } else if (defender.velocity_y > 0) {
        defender.state = CombatState::Airborne;
    } else {
        defender.state = CombatState::Hitstun;
    }

    attacker.combo_hits = std::min(attacker.combo_hits + 1, 32);
    attacker.meter = std::min(1000, attacker.meter + damage / 2);
    defender.hitlag_ticks = frame.hitlag;
    hitstop_ticks_ = std::max(hitstop_ticks_, static_cast<int>(frame.hitstop));
    emit(punish ? CombatEventType::PunishCounter :
         counter ? CombatEventType::CounterHit : CombatEventType::Hit,
         attacker_index, defender_index, damage, move.id);
}

void CombatEngineV1::advance_physics(std::size_t fighter_index,
                                     CombatFighterSnapshot& fighter,
                                     const FighterDefinition& definition)
{
    const auto apply_ground_friction = [&fighter, this]() {
        if (fighter.velocity_x > 0) --fighter.velocity_x;
        else if (fighter.velocity_x < 0) ++fighter.velocity_x;
        fighter.x = clamp_int(fighter.x, kBodyHalfWidth,
                              config_.arena_width - kBodyHalfWidth);
    };

    if (fighter.y <= 0 && fighter.velocity_y <= 0) {
        fighter.y = 0;
        fighter.velocity_y = 0;
        if (fighter.velocity_x != 0) fighter.x += fighter.velocity_x;
        apply_ground_friction();
        return;
    }

    fighter.x += fighter.velocity_x;
    fighter.y += fighter.velocity_y;
    fighter.velocity_y -= std::max(0, definition.gravity);
    fighter.x = clamp_int(fighter.x, kBodyHalfWidth,
                          config_.arena_width - kBodyHalfWidth);
    if (fighter.y <= 0 && fighter.velocity_y <= 0) {
        fighter.y = 0;
        fighter.velocity_y = 0;
        if (fighter.ground_bounce_pending) {
            fighter.ground_bounce_pending = false;
            fighter.velocity_y = std::max(4, definition.gravity * 4);
            fighter.state = CombatState::Airborne;
            emit(CombatEventType::GroundBounce, fighter_index, 1u - fighter_index, 0, {});
        } else if (fighter.state == CombatState::Airborne ||
                   fighter.state == CombatState::Hitstun) {
            fighter.state = CombatState::Knockdown;
            fighter.knockdown_ticks = std::max(1, fighter.knockdown_ticks);
            fighter.hitstun_ticks = 0;
        }
    }
}

void CombatEngineV1::resolve_pushboxes() noexcept
{
    const std::int32_t delta = fighters_[1].x - fighters_[0].x;
    const std::int32_t distance = std::abs(delta);
    if (distance >= kMinimumSeparation) return;
    const std::int32_t overlap = kMinimumSeparation - distance;
    const std::int32_t first_share = overlap / 2;
    const std::int32_t second_share = overlap - first_share;
    const std::int32_t direction = delta >= 0 ? 1 : -1;
    fighters_[0].x = clamp_int(fighters_[0].x - direction * first_share,
        kBodyHalfWidth, config_.arena_width - kBodyHalfWidth);
    fighters_[1].x = clamp_int(fighters_[1].x + direction * second_share,
        kBodyHalfWidth, config_.arena_width - kBodyHalfWidth);
}

void CombatEngineV1::update_facing() noexcept
{
    if (fighters_[0].x <= fighters_[1].x) {
        fighters_[0].facing = 1;
        fighters_[1].facing = -1;
    } else {
        fighters_[0].facing = -1;
        fighters_[1].facing = 1;
    }
}

CombatRect CombatEngineV1::world_hitbox(std::size_t fighter_index,
                                         const HitboxFrame& hitbox) const noexcept
{
    const auto& fighter = fighters_[fighter_index];
    CombatRect world = hitbox.bounds;
    world.x = fighter.facing > 0
        ? fighter.x + hitbox.bounds.x
        : fighter.x - hitbox.bounds.x - hitbox.bounds.width;
    world.y = fighter.y + hitbox.bounds.y;
    return world;
}

CombatRect CombatEngineV1::world_hurtbox(std::size_t fighter_index,
                                          const HurtboxDefinition& hurtbox) const noexcept
{
    const auto& fighter = fighters_[fighter_index];
    CombatRect world = hurtbox.bounds;
    world.x = fighter.x + hurtbox.bounds.x;
    world.y = fighter.y + hurtbox.bounds.y;
    return world;
}

void CombatEngineV1::finish_round() noexcept
{
    if (round_state_ == RoundState::Finished) return;
    const auto first_health = fighters_[0].health;
    const auto second_health = fighters_[1].health;
    if (first_health == 0 && second_health == 0) winner_ = -1;
    else if (first_health == 0) winner_ = 1;
    else if (second_health == 0) winner_ = 0;
    else if (first_health > second_health) winner_ = 0;
    else if (second_health > first_health) winner_ = 1;
    else winner_ = -1;
    round_state_ = RoundState::Finished;
    emit(CombatEventType::RoundFinished, winner_ < 0 ? 0u : static_cast<std::size_t>(winner_),
         winner_ < 0 ? 1u : 1u - static_cast<std::size_t>(winner_), 0, {});
}

void CombatEngineV1::step(const CombatInputFrame& player_one,
                          const CombatInputFrame& player_two)
{
    if (finished()) return;
    ++tick_;
    push_input(fighters_[0], player_one);
    push_input(fighters_[1], player_two);

    if (round_state_ == RoundState::Intro) {
        if (intro_remaining_ > 0) --intro_remaining_;
        if (intro_remaining_ == 0) {
            round_state_ = RoundState::Active;
            emit(CombatEventType::RoundStarted, 0, 1, 0, {});
        }
        for (auto& fighter : fighters_) fighter.previous_buttons = fighter.current_buttons;
        return;
    }

    if (timer_ticks_ > 0) --timer_ticks_;
    if (hitstop_ticks_ > 0) {
        --hitstop_ticks_;
        for (auto& fighter : fighters_) {
            if (fighter.hitlag_ticks > 0) --fighter.hitlag_ticks;
        }
        if (timer_ticks_ == 0) finish_round();
        for (auto& fighter : fighters_) fighter.previous_buttons = fighter.current_buttons;
        return;
    }

    update_facing();
    update_fighter(0, player_one);
    update_fighter(1, player_two);
    resolve_contacts();

    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        auto& fighter = fighters_[index];
        if (fighter.current_move >= 0) {
            const auto& move = definitions_[index].moves[
                static_cast<std::size_t>(fighter.current_move)];
            ++fighter.move_frame;
            if (phase_for_frame(move.frames,
                    static_cast<std::uint32_t>(fighter.move_frame)) == CombatPhase::Neutral) {
                fighter.current_move = -1;
                fighter.move_frame = 0;
                fighter.state = CombatState::Neutral;
            }
        }
        if (fighter.invulnerability_ticks > 0) --fighter.invulnerability_ticks;
        if (fighter.y > 0 || fighter.velocity_x != 0 || fighter.velocity_y != 0)
            advance_physics(index, fighter, definitions_[index]);
    }

    resolve_pushboxes();
    update_facing();
    for (auto& fighter : fighters_) fighter.previous_buttons = fighter.current_buttons;

    if (fighters_[0].health == 0 || fighters_[1].health == 0 || timer_ticks_ == 0)
        finish_round();
}

void CombatEngineV1::step_ticks(std::uint32_t ticks)
{
    for (std::uint32_t index = 0; index < ticks && active(); ++index) step({}, {});
}

std::size_t CombatEngineV1::choose_ai_move(std::size_t fighter_index) noexcept
{
    if (fighter_index >= fighters_.size()) return kNoMove;
    const std::size_t opponent_index = 1u - fighter_index;
    const auto& state = fighters_[fighter_index];
    const auto& opponent = fighters_[opponent_index];
    const auto& moves = definitions_[fighter_index].moves;
    std::vector<AiMoveCandidate> candidates;
    candidates.reserve(moves.size());

    for (std::size_t index = 0; index < moves.size(); ++index) {
        const auto& move = moves[index];
        if (state.move_cooldowns[index] > 0 ||
            state.meter < move.frames.resource_cost) continue;
        candidates.push_back({index, move.ai_weight, move.min_range,
                              move.max_range, move.ai_cooldown});
    }
    const auto choice = choose_weighted_move(random_state_, candidates,
        std::abs(opponent.x - state.x),
        state.previous_move < 0 ? kNoMove : static_cast<std::size_t>(state.previous_move),
        static_cast<std::uint32_t>(state.previous_move_repeat));
    if (choice == kNoMove || choice >= moves.size()) return kNoMove;

    if (state.previous_move == static_cast<std::int32_t>(choice))
        ++fighters_[fighter_index].previous_move_repeat;
    else
        fighters_[fighter_index].previous_move_repeat = 0;
    fighters_[fighter_index].previous_move = static_cast<std::int32_t>(choice);
    fighters_[fighter_index].move_cooldowns[choice] = static_cast<std::uint8_t>(
        std::min<std::uint16_t>(moves[choice].ai_cooldown, 255));
    return choice;
}

CombatEngineSnapshot CombatEngineV1::save_state() const noexcept
{
    return {kCombatEngineSchemaV1, tick_, timer_ticks_, random_state_,
            intro_remaining_, hitstop_ticks_, winner_, event_sequence_,
            round_state_, fighters_};
}

void CombatEngineV1::load_state(const CombatEngineSnapshot& snapshot)
{
    const auto valid_fighter = [this](const CombatFighterSnapshot& fighter,
                                      std::size_t index) {
        const auto& definition = definitions_[index];
        if (fighter.health < 0 || fighter.health > definition.max_health ||
            fighter.guard < 0 || fighter.guard > definition.max_guard ||
            fighter.recoverable_health < 0 ||
            fighter.recoverable_health > definition.max_health - fighter.health ||
            fighter.x < kBodyHalfWidth ||
            fighter.x > config_.arena_width - kBodyHalfWidth ||
            fighter.y < 0 || fighter.y > 100000 ||
            (fighter.facing != -1 && fighter.facing != 1) ||
            fighter.current_move < -1 ||
            fighter.current_move >= static_cast<std::int32_t>(definition.moves.size()) ||
            (fighter.current_buttons & ~kKnownButtons) != 0 ||
            (fighter.previous_buttons & ~kKnownButtons) != 0 ||
            fighter.history_cursor >= kInputHistorySize ||
            fighter.history_count > kInputHistorySize ||
            fighter.combo_hits < 0 || fighter.combo_hits > 32 ||
            fighter.juggle_hits < 0 || fighter.juggle_hits > 16 ||
            fighter.meter < 0 || fighter.meter > 1000 ||
            fighter.armor_hits < 0 || fighter.armor_hits > 16) return false;
        if ((fighter.health == 0) != (fighter.state == CombatState::Defeated)) return false;
        if (fighter.current_move >= 0) {
            const auto& move = definition.moves[
                static_cast<std::size_t>(fighter.current_move)];
            if (fighter.move_frame < 0 ||
                static_cast<std::uint32_t>(fighter.move_frame) >=
                    static_cast<std::uint32_t>(move.frames.startup) +
                    move.frames.active + move.frames.recovery) return false;
        } else if (fighter.move_frame != 0) {
            return false;
        }
        const auto state_value = static_cast<std::uint8_t>(fighter.state);
        return state_value <= static_cast<std::uint8_t>(CombatState::Defeated);
    };

    if (snapshot.schema_version != kCombatEngineSchemaV1 ||
        snapshot.timer_ticks > config_.round_ticks ||
        snapshot.hitstop_ticks < 0 || snapshot.hitstop_ticks > 120 ||
        static_cast<std::uint8_t>(snapshot.round_state) >
            static_cast<std::uint8_t>(RoundState::Finished) ||
        snapshot.winner < -1 || snapshot.winner > 1 ||
        !valid_fighter(snapshot.fighters[0], 0) ||
        !valid_fighter(snapshot.fighters[1], 1)) {
        throw std::invalid_argument("combat snapshot is incompatible or invalid");
    }

    // Validate before mutating so a bad rollback packet cannot partially restore the match.
    fighters_ = snapshot.fighters;
    tick_ = snapshot.tick;
    timer_ticks_ = snapshot.timer_ticks;
    random_state_ = snapshot.random_state == 0 ? 0x9e3779b9u : snapshot.random_state;
    intro_remaining_ = snapshot.intro_remaining;
    hitstop_ticks_ = snapshot.hitstop_ticks;
    winner_ = snapshot.winner;
    event_sequence_ = snapshot.event_sequence;
    round_state_ = snapshot.round_state;
    events_.clear();
    event_sequence_ = 0;
}

std::uint64_t CombatEngineV1::state_hash() const noexcept
{
    std::uint64_t hash = 14695981039346656037ULL;
    hash = hash_integer(hash, kCombatEngineSchemaV1);
    hash = hash_integer(hash, tick_);
    hash = hash_integer(hash, timer_ticks_);
    hash = hash_integer(hash, random_state_);
    hash = hash_integer(hash, intro_remaining_);
    hash = hash_integer(hash, hitstop_ticks_);
    hash = hash_integer(hash, winner_);
    hash = hash_integer(hash, event_sequence_);
    hash = hash_integer(hash, static_cast<std::uint8_t>(round_state_));

    for (const auto& fighter : fighters_) {
        hash = hash_integer(hash, fighter.health);
        hash = hash_integer(hash, fighter.guard);
        hash = hash_integer(hash, fighter.recoverable_health);
        hash = hash_integer(hash, fighter.x);
        hash = hash_integer(hash, fighter.y);
        hash = hash_integer(hash, fighter.velocity_x);
        hash = hash_integer(hash, fighter.velocity_y);
        hash = hash_integer(hash, fighter.meter);
        hash = hash_integer(hash, fighter.hitstun_ticks);
        hash = hash_integer(hash, fighter.blockstun_ticks);
        hash = hash_integer(hash, fighter.knockdown_ticks);
        hash = hash_integer(hash, fighter.wakeup_ticks);
        hash = hash_integer(hash, fighter.hitlag_ticks);
        hash = hash_integer(hash, fighter.invulnerability_ticks);
        hash = hash_integer(hash, fighter.parry_ticks);
        hash = hash_integer(hash, fighter.guard_age);
        hash = hash_integer(hash, fighter.combo_hits);
        hash = hash_integer(hash, fighter.juggle_hits);
        hash = hash_integer(hash, fighter.armor_hits);
        hash = hash_integer(hash, fighter.current_move);
        hash = hash_integer(hash, fighter.move_frame);
        hash = hash_integer(hash, fighter.previous_move);
        hash = hash_integer(hash, fighter.previous_move_repeat);
        hash = hash_integer(hash, fighter.facing);
        hash = hash_integer(hash, fighter.state_ticks);
        hash = hash_integer(hash, fighter.state);
        hash = hash_integer(hash, fighter.previous_buttons);
        hash = hash_integer(hash, fighter.current_buttons);
        hash = hash_integer(hash, fighter.history_cursor);
        hash = hash_integer(hash, fighter.history_count);
        hash = hash_integer(hash, fighter.tech_lockout);
        hash = hash_byte(hash, static_cast<std::uint8_t>(fighter.guarding));
        hash = hash_byte(hash, static_cast<std::uint8_t>(fighter.crouching));
        hash = hash_byte(hash, static_cast<std::uint8_t>(fighter.has_hit_this_move));
        hash = hash_byte(hash, static_cast<std::uint8_t>(fighter.ground_bounce_pending));
        for (const auto input : fighter.input_history) hash = hash_integer(hash, input);
        for (const auto cooldown : fighter.move_cooldowns) hash = hash_integer(hash, cooldown);
    }
    return hash;
}

} // namespace potreby
