#include "procedural_combat.hpp"
#include "procedural_combat_authoring.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace potreby {
namespace {
constexpr int kFighterHalfWidth = 24;
constexpr int kFighterBodyHeight = 136;
constexpr int kHandStartup = 6;
constexpr int kHandActive = 4;
constexpr int kHandRecovery = 18;
constexpr int kFootStartup = 10;
constexpr int kFootActive = 5;
constexpr int kFootRecovery = 24;
constexpr int kBlockStun = 8;
constexpr int kHitStun = 18;
constexpr int kJumpDuration = 34;
constexpr int kJumpApex = 82;
constexpr int kHandRange = 88;
constexpr int kFootRange = 148;

bool valid_action(CombatAction action) noexcept
{
    return action == CombatAction::Hand || action == CombatAction::Foot ||
           action == CombatAction::Guard;
}

void hash_u64(std::uint64_t& hash, std::uint64_t value) noexcept
{
    constexpr std::uint64_t prime = 1099511628211ull;
    for (unsigned int byte = 0; byte < 8; ++byte) {
        hash ^= static_cast<std::uint8_t>(value & 0xffu);
        hash *= prime;
        value >>= 8;
    }
}

void hash_string(std::uint64_t& hash, const std::string& value) noexcept
{
    constexpr std::uint64_t prime = 1099511628211ull;
    for (const unsigned char character : value) {
        hash ^= character;
        hash *= prime;
    }
    hash ^= 0xffu;
    hash *= prime;
}
} // namespace

void ProceduralCombat::start(const ProceduralCombatConfig& config,
                             const Plan& player_one_plan,
                             const Plan& player_two_plan)
{
    const PlannedRound player_one_round =
        CombatPlanDirector::from_actions(player_one_plan, config.seed);
    std::uint32_t second_seed = config.seed + 1u;
    if (second_seed == 0u) second_seed = 1u;
    const PlannedRound player_two_round =
        CombatPlanDirector::from_actions(player_two_plan, second_seed);
    start(config, player_one_round, player_two_round);
}

void ProceduralCombat::start(const ProceduralCombatConfig& config,
                             const PlannedRound& player_one_round,
                             const PlannedRound& player_two_round)
{
    const Plan player_one_plan = CombatPlanDirector::actions(player_one_round.plan);
    const Plan player_two_plan = CombatPlanDirector::actions(player_two_round.plan);
    if (!CombatPlanDirector::valid_round(player_one_round) ||
        !CombatPlanDirector::valid_round(player_two_round)) {
        throw std::invalid_argument("A procedural round requires two valid locked plans");
    }

    const auto valid_route = [](const std::string& route,
                                std::size_t minimum, std::size_t maximum) {
        return route.empty() ||
            (route.size() >= minimum && route.size() <= maximum &&
             std::all_of(route.begin(), route.end(), [](char action) {
                 return action == 'P' || action == 'K' || action == 'G';
             }));
    };
    const auto valid_fighter = [&](const FighterCombatDefinition& fighter) {
        const bool signature_is_valid = fighter.signature_input.empty()
            ? fighter.signature_damage == 0
            : (!fighter.signature_name.empty() &&
               fighter.signature_damage > 0 &&
               fighter.signature_damage <= 10000 &&
               valid_route(fighter.signature_input, 3, 5));
        return !fighter.name.empty() &&
               fighter.max_health > 0 && fighter.max_health <= 100000 &&
               fighter.hand_damage >= 0 && fighter.hand_damage <= 10000 &&
               fighter.foot_damage >= 0 && fighter.foot_damage <= 10000 &&
               fighter.movement_speed >= 0 && fighter.movement_speed <= 100 &&
               fighter.guard_strength >= 0 && fighter.guard_strength <= 200 &&
               signature_is_valid && valid_route(fighter.desperation_input, 5, 5);
    };
    if (!valid_fighter(config.player_one) || !valid_fighter(config.player_two) ||
        config.arena_width < 400 || config.arena_width > 100000 ||
        config.min_cell_seconds < 5 || config.max_cell_seconds > 15 ||
        config.min_cell_seconds > config.max_cell_seconds) {
        throw std::invalid_argument("Invalid procedural combat configuration");
    }
    if (std::any_of(player_one_plan.begin(), player_one_plan.end(),
                    [](CombatAction action) { return !valid_action(action); }) ||
        std::any_of(player_two_plan.begin(), player_two_plan.end(),
                    [](CombatAction action) { return !valid_action(action); })) {
        throw std::invalid_argument("A combat plan contains an unknown action");
    }

    config_ = config;
    plans_[0] = player_one_plan;
    plans_[1] = player_two_plan;
    const std::uint32_t plan_seed = config.seed == 0 ? 0x50545242u : config.seed;
    detailed_plans_[0] = CombatPlanDirector::from_actions(player_one_plan, plan_seed);
    detailed_plans_[1] = CombatPlanDirector::from_actions(
        player_two_plan, plan_seed ^ 0x9E3779B9u);
    telemetry_ = {};
    balance_telemetry_ = {};
    random_state_ = config.seed == 0 ? 0x50545242u : config.seed;
    event_sequence_ = 0;
    current_cell_ = 0;
    current_procedure_ = -1;
    cell_elapsed_ticks_ = 0;
    total_ticks_ = 0;
    hitstop_ticks_ = 0;
    fractional_ticks_ = 0.0;
    finished_ = false;
    active_ = true;
    winner_ = -1;
    procedure_counts_.fill(0);
    events_.clear();
    telemetry_.reset();
    balance_telemetry_ = CombatTelemetry{};
    frame_journal_.reset();
    for (auto& input_buffer : input_buffers_) input_buffer.clear();

    const std::array<FighterCombatDefinition, 2> definitions = {
        config.player_one, config.player_two
    };
    const std::array<int, 2> starts = {
        config.player_one_start_x, config.player_two_start_x
    };
    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        FighterRuntime fighter{};
        fighter.definition = definitions[index];
        fighter.state.name = definitions[index].name;
        fighter.state.health = definitions[index].max_health;
        fighter.state.guard_pressure = 0;
        fighter.state.guard_pressure_limit =
            guardPressureLimitFor(definitions[index].guard_strength);
        fighter.state.guard_break_ticks = 0;
        fighter.state.x = clamp(starts[index], kFighterHalfWidth,
                                config.arena_width - kFighterHalfWidth);
        fighter.state.facing = index == 0 ? 1 : -1;
        fighter.state.motion = CombatMotion::Idle;
        fighters_[index] = std::move(fighter);
    }

    update_facing();
    for (std::size_t cell = 0; cell < cell_duration_ticks_.size(); ++cell) {
        cell_duration_ticks_[cell] = random_between(
            config.min_cell_seconds * kCombatTicksPerSecond,
            config.max_cell_seconds * kCombatTicksPerSecond);
    }
    begin_cell();
}

bool ProceduralCombat::queue_input(int player, CombatAction action,
                                   InputPriority priority) noexcept
{
    if (player < 0 || player >= static_cast<int>(input_buffers_.size()) ||
        !active_ || finished_ || !valid_action(action)) {
        telemetry_.record_event(CombatTelemetryEvent::InputDropped);
        return false;
    }

    BufferedCombatCommand command = BufferedCombatCommand::Hand;
    switch (action) {
    case CombatAction::Hand: command = BufferedCombatCommand::Hand; break;
    case CombatAction::Foot: command = BufferedCombatCommand::Foot; break;
    case CombatAction::Guard: command = BufferedCombatCommand::Guard; break;
    }
    const bool accepted = input_buffers_[static_cast<std::size_t>(player)].submit(
        command, static_cast<std::uint64_t>(total_ticks_), priority);
    if (!accepted) telemetry_.record_event(CombatTelemetryEvent::InputDropped);
    return accepted;
}

void ProceduralCombat::advance(double elapsed_seconds)
{
    if (!active_ || finished_ || !std::isfinite(elapsed_seconds) ||
        elapsed_seconds <= 0.0) {
        return;
    }

    // Bound catch-up after a stalled window; simulation remains fixed at 60 Hz.
    constexpr double kMaxCatchUpSeconds = 0.25;
    const double bounded_seconds = std::min(elapsed_seconds, kMaxCatchUpSeconds);
    fractional_ticks_ += bounded_seconds * static_cast<double>(kCombatTicksPerSecond);
    const auto ticks = static_cast<std::size_t>(fractional_ticks_);
    fractional_ticks_ -= static_cast<double>(ticks);
    step_ticks(ticks);
}

void ProceduralCombat::step_ticks(std::size_t ticks)
{
    for (std::size_t tick = 0; tick < ticks && active_ && !finished_; ++tick) step_fixed();
}

bool ProceduralCombat::try_cancel_recovery(int fighter_index, CombatAction next_action)
{
    if (!active() || fighter_index < 0 || fighter_index >= static_cast<int>(fighters_.size()) ||
        !valid_action(next_action)) return false;
    auto& fighter = fighters_[static_cast<std::size_t>(fighter_index)];
    if (fighter.state.attack_elapsed_ticks < 0 || fighter.state.health <= 0 ||
        fighter.cancel_window_ticks == 0) return false;
    const FrameData frame{static_cast<std::uint8_t>(fighter.attack_startup_ticks),
        static_cast<std::uint8_t>(fighter.attack_active_ticks),
        static_cast<std::uint8_t>(fighter.attack_recovery_ticks), fighter.cancel_window_ticks};
    const auto elapsed = static_cast<std::uint32_t>(fighter.state.attack_elapsed_ticks);
    if (frame_phase_at(frame, elapsed) != FramePhase::Recovery ||
        !cancel_window_open(frame, elapsed, true, next_action != fighter.attack_action)) return false;
    fighter.state.attack_elapsed_ticks = -1;
    fighter.state.attacking = false;
    fighter.state.hit_applied = false;
    fighter.cooldown_ticks = 0;
    start_attack(fighter, next_action);
    return true;
}

bool ProceduralCombat::active() const noexcept { return active_ && !finished_; }
bool ProceduralCombat::finished() const noexcept { return finished_; }
bool ProceduralCombat::draw() const noexcept { return finished_ && winner_ < 0; }
int ProceduralCombat::winner() const noexcept { return winner_; }
int ProceduralCombat::current_cell() const noexcept { return static_cast<int>(current_cell_); }
int ProceduralCombat::current_procedure() const noexcept { return current_procedure_; }
int ProceduralCombat::current_cell_duration_ticks() const noexcept
{
    return current_cell_ < cell_duration_ticks_.size() ? cell_duration_ticks_[current_cell_] : 0;
}
int ProceduralCombat::current_cell_elapsed_ticks() const noexcept { return cell_elapsed_ticks_; }
int ProceduralCombat::hitstop_ticks() const noexcept { return hitstop_ticks_; }
int ProceduralCombat::current_cell_duration_seconds() const noexcept
{
    return current_cell_duration_ticks() / kCombatTicksPerSecond;
}
int ProceduralCombat::completed_cells() const noexcept
{
    const int resolved = static_cast<int>(current_cell_) +
        (finished_ && current_cell_ < kCombatCellCount ? 1 : 0);
    return clamp(resolved, 0, static_cast<int>(kCombatCellCount));
}
int ProceduralCombat::procedures_started(std::size_t cell) const noexcept
{
    return cell < procedure_counts_.size() ? procedure_counts_[cell] : 0;
}
const FighterCombatState& ProceduralCombat::player_one() const noexcept { return fighters_[0].state; }
const FighterCombatState& ProceduralCombat::player_two() const noexcept { return fighters_[1].state; }
const std::vector<CombatEvent>& ProceduralCombat::events() const noexcept { return events_; }
const CombatEvent* ProceduralCombat::latest_event() const noexcept
{
    return events_.empty() ? nullptr : &events_.back();
}
CombatTelemetrySnapshot ProceduralCombat::telemetry() const noexcept
{
    return telemetry_.snapshot();
}
BalanceReport ProceduralCombat::balance_report() const noexcept
{
    return balance_telemetry_.report();
}
std::uint64_t ProceduralCombat::replay_digest() const noexcept
{
    return frame_journal_.digest();
}
std::uint64_t ProceduralCombat::journaled_frames() const noexcept
{
    return frame_journal_.total_records();
}

std::uint64_t ProceduralCombat::state_hash() const noexcept
{
    std::uint64_t hash = 14695981039346656037ull;
    const auto add_int = [&hash](int value) {
        hash_u64(hash, static_cast<std::uint64_t>(static_cast<std::int64_t>(value)));
    };

    hash_u64(hash, static_cast<std::uint64_t>(total_ticks_));
    hash_u64(hash, static_cast<std::uint64_t>(current_cell_));
    add_int(current_procedure_);
    add_int(cell_elapsed_ticks_);
    add_int(hitstop_ticks_);
    hash_u64(hash, random_state_);
    hash_u64(hash, event_sequence_);
    hash_u64(hash, std::bit_cast<std::uint64_t>(fractional_ticks_));
    hash_u64(hash, config_.seed);
    add_int(config_.player_one_start_x);
    add_int(config_.player_two_start_x);
    hash_u64(hash, active_ ? 1u : 0u);
    hash_u64(hash, finished_ ? 1u : 0u);
    add_int(winner_);
    add_int(config_.arena_width);
    add_int(config_.min_cell_seconds);
    add_int(config_.max_cell_seconds);

    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        const auto& fighter = fighters_[index];
        const auto& state = fighter.state;
        hash_string(hash, fighter.definition.name);
        add_int(fighter.definition.max_health);
        add_int(fighter.definition.hand_damage);
        add_int(fighter.definition.foot_damage);
        add_int(fighter.definition.movement_speed);
        add_int(fighter.definition.guard_strength);
        hash_string(hash, fighter.definition.signature_input);
        hash_string(hash, fighter.definition.signature_name);
        add_int(fighter.definition.signature_damage);
        hash_string(hash, fighter.definition.desperation_input);
        hash_string(hash, state.name);
        add_int(state.health);
        add_int(state.x);
        add_int(state.jump_height);
        add_int(state.jump_elapsed_ticks);
        add_int(state.jump_total_ticks);
        add_int(state.facing);
        add_int(state.stun_ticks);
        add_int(state.guard_pressure);
        add_int(state.guard_pressure_limit);
        add_int(state.guard_break_ticks);
        add_int(state.recovery_ticks);
        add_int(state.recovery_elapsed_ticks);
        add_int(state.recovery_total_ticks);
        add_int(state.attack_elapsed_ticks);
        add_int(state.attack_total_ticks);
        add_int(static_cast<int>(state.attack_side));
        hash_u64(hash, fighter.next_hand_right ? 1u : 0u);
        hash_u64(hash, fighter.next_foot_right ? 1u : 0u);
        hash_u64(hash, state.guarding ? 1u : 0u);
        hash_u64(hash, state.attacking ? 1u : 0u);
        hash_u64(hash, state.hit_applied ? 1u : 0u);
        hash_u64(hash, state.special_attack ? 1u : 0u);
        hash_u64(hash, state.ultimate_attack ? 1u : 0u);
        hash_u64(hash, static_cast<std::uint64_t>(state.attack_action));
        hash_u64(hash, static_cast<std::uint64_t>(state.motion));
        add_int(fighter.cooldown_ticks);
        add_int(fighter.jump_remaining_ticks);
        add_int(fighter.jump_total_ticks);
        add_int(fighter.jump_apex);
        add_int(fighter.attack_startup_ticks);
        add_int(fighter.attack_active_ticks);
        add_int(fighter.attack_recovery_ticks);
        add_int(fighter.attack_damage);
        add_int(fighter.knockback);
        add_int(fighter.tactical_variant);
        add_int(fighter.combo_damage_percent);
        add_int(fighter.combo_counter_damage);
        add_int(fighter.pending_special_damage);
        hash_u64(hash, fighter.pending_special_unblockable ? 1u : 0u);
        hash_u64(hash, fighter.attack_unblockable ? 1u : 0u);
        hash_string(hash, fighter.pending_special_name);
        hash_string(hash, fighter.active_combo_name);
        hash_u64(hash, static_cast<std::uint64_t>(fighter.attack_action));
        hash_u64(hash, fighter.combo_active ? 1u : 0u);
        hash_u64(hash, fighter.forced_reversal ? 1u : 0u);
        hash_u64(hash, fighter.cancel_window_ticks);
        hash_u64(hash, fighter.previous_hitbox_valid ? 1u : 0u);
        add_int(fighter.previous_hitbox_left);
        add_int(fighter.previous_hitbox_right);
        add_int(fighter.previous_hitbox_bottom);
        add_int(fighter.previous_hitbox_top);
        hash_u64(hash, fighter.action_override.has_value() ? 1u : 0u);
        if (fighter.action_override.has_value()) {
            hash_u64(hash, static_cast<std::uint64_t>(*fighter.action_override));
        }
        hash_u64(hash, input_buffers_[index].digest());
        for (const auto action : plans_[index]) {
            hash_u64(hash, static_cast<std::uint64_t>(action));
        }
        const auto& detailed = detailed_plans_[index];
        hash_u64(hash, detailed.plan.locked ? 1u : 0u);
        for (const CellSlot& slot : detailed.plan.cells) {
            hash_u64(hash, static_cast<std::uint64_t>(slot.action));
            hash_u64(hash, slot.randomizer_weight_permille);
            hash_u64(hash, slot.cancel_window_ticks);
            hash_u64(hash, slot.forced_reversal ? 1u : 0u);
        }
        hash_u64(hash, detailed.bridge.seed);
        add_int(detailed.bridge.meter_remaining);
        hash_u64(hash, detailed.bridge.repeated_action_count);
        hash_u64(hash, detailed.bridge.damage_scaling_permille);
        hash_u64(hash, detailed.bridge.next_slot);
        hash_u64(hash, detailed.bridge.random_state);
    }
    for (std::size_t index = 0; index < cell_duration_ticks_.size(); ++index) {
        add_int(cell_duration_ticks_[index]);
        add_int(procedure_counts_[index]);
    }
    return hash;
}

CombatDebugSnapshot ProceduralCombat::debug_snapshot() const
{
    CombatDebugSnapshot snapshot;
    snapshot.authoritative_tick = static_cast<std::uint64_t>(total_ticks_);
    snapshot.cell_elapsed_ticks = cell_elapsed_ticks_;
    snapshot.hitstop_ticks = hitstop_ticks_;
    snapshot.active = active();
    snapshot.finished = finished_;

    if (current_cell_ < kCombatCellCount) {
        snapshot.cell_index = static_cast<int>(current_cell_);
        snapshot.procedure_index = current_procedure_;
        snapshot.cell_duration_ticks = cell_duration_ticks_[current_cell_];
        snapshot.selected_actions = {
            plans_[0][current_cell_],
            plans_[1][current_cell_]
        };
    } else {
        snapshot.cell_index = static_cast<int>(kCombatCellCount);
        snapshot.procedure_index = -1;
    }

    for (std::size_t index = 0; index < fighters_.size(); ++index) {
        const auto& fighter = fighters_[index];
        const auto& state = fighter.state;
        auto& view = snapshot.fighters[index];

        view.name = fighter.definition.name;
        view.selected_action = snapshot.selected_actions[index];
        view.motion = state.motion;
        view.health = state.health;
        view.max_health = fighter.definition.max_health;
        view.x = state.x;
        view.jump_height = state.jump_height;
        view.facing = state.facing;
        view.attack_elapsed_ticks = state.attack_elapsed_ticks;
        view.startup_ticks = fighter.attack_startup_ticks;
        view.active_ticks = fighter.attack_active_ticks;
        view.recovery_ticks = fighter.attack_recovery_ticks;
        view.guard_pressure = state.guard_pressure;
        view.guard_pressure_limit = state.guard_pressure_limit;
        view.guarding = state.guarding;
        view.attacking = state.attacking;
        view.hit_applied = state.hit_applied;
        view.special_attack = state.special_attack;
        view.ultimate_attack = state.ultimate_attack;
        view.combo_name = fighter.active_combo_name;

        const bool has_attack = state.attacking && state.attack_elapsed_ticks >= 0;
        if (!has_attack) {
            view.attack_phase = CombatAttackPhase::None;
        } else if (state.attack_elapsed_ticks < fighter.attack_startup_ticks) {
            view.attack_phase = CombatAttackPhase::Startup;
        } else if (state.attack_elapsed_ticks <
                   fighter.attack_startup_ticks + fighter.attack_active_ticks) {
            view.attack_phase = CombatAttackPhase::Active;
        } else {
            view.attack_phase = CombatAttackPhase::Recovery;
        }

        const Rect hit = make_hitbox(fighter);
        const Rect hurt = make_hurtbox(fighter);
        const Rect push{
            state.x - kFighterHalfWidth,
            state.x + kFighterHalfWidth,
            state.jump_height,
            state.jump_height + kFighterBodyHeight
        };
        view.hitbox = {hit.left, hit.right, hit.bottom, hit.top};
        view.hurtbox = {hurt.left, hurt.right, hurt.bottom, hurt.top};
        const std::array<BodyRegion, 3> hurtbox_regions{
            BodyRegion::Head, BodyRegion::Torso, BodyRegion::Legs
        };
        for (std::size_t region = 0; region < hurtbox_regions.size(); ++region) {
            const Rect box = make_hurtbox(fighter, hurtbox_regions[region]);
            view.hurtboxes[region] = {
                box.left, box.right, box.bottom, box.top
            };
        }
        view.pushbox = {push.left, push.right, push.bottom, push.top};
        view.hitbox_active = has_attack &&
            state.attack_elapsed_ticks >= fighter.attack_startup_ticks &&
            state.attack_elapsed_ticks <
                fighter.attack_startup_ticks + fighter.attack_active_ticks &&
            !state.hit_applied;
    }

    return snapshot;
}

const char* ProceduralCombat::action_name(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return "HAND";
    case CombatAction::Foot: return "FOOT";
    case CombatAction::Guard: return "GUARD";
    }
    return "UNKNOWN";
}
char ProceduralCombat::action_code(CombatAction action) noexcept
{
    switch (action) {
    case CombatAction::Hand: return 'P';
    case CombatAction::Foot: return 'K';
    case CombatAction::Guard: return 'G';
    }
    return '?';
}

std::uint32_t ProceduralCombat::random_u32() noexcept
{
    // xorshift32: deterministic and part of the replay contract.
    random_state_ ^= random_state_ << 13;
    random_state_ ^= random_state_ >> 17;
    random_state_ ^= random_state_ << 5;
    return random_state_;
}
int ProceduralCombat::random_between(int minimum, int maximum) noexcept
{
    if (maximum <= minimum) return minimum;
    const auto span = static_cast<std::uint32_t>(maximum - minimum + 1);
    return minimum + static_cast<int>(random_u32() % span);
}
int ProceduralCombat::clamp(int value, int minimum, int maximum) noexcept
{
    return std::max(minimum, std::min(value, maximum));
}
int ProceduralCombat::sign(int value) noexcept { return (value > 0) - (value < 0); }
int ProceduralCombat::distance(const FighterCombatState& first,
                               const FighterCombatState& second) noexcept
{
    return std::abs(second.x - first.x);
}
bool ProceduralCombat::overlaps(const Rect& first, const Rect& second) noexcept
{
    const CollisionBox a{first.left, first.bottom, first.right, first.top};
    const CollisionBox b{second.left, second.bottom, second.right, second.top};
    return detect_collision(a, b).has_value();
}
ProceduralCombat::Rect ProceduralCombat::make_hurtbox(
    const FighterRuntime& fighter) const noexcept
{
    const Rect head = make_hurtbox(fighter, BodyRegion::Head);
    const Rect torso = make_hurtbox(fighter, BodyRegion::Torso);
    const Rect legs = make_hurtbox(fighter, BodyRegion::Legs);
    return {
        std::min({head.left, torso.left, legs.left}),
        std::max({head.right, torso.right, legs.right}),
        std::min({head.bottom, torso.bottom, legs.bottom}),
        std::max({head.top, torso.top, legs.top})
    };
}

ProceduralCombat::Rect ProceduralCombat::make_hurtbox(
    const FighterRuntime& fighter, BodyRegion region) const noexcept
{
    const int x = fighter.state.x;
    const int elevation = fighter.state.jump_height;
    switch (region) {
    case BodyRegion::Head:
        return {x - 15, x + 15, elevation + 103, elevation + 134};
    case BodyRegion::Torso:
        return {x - 24, x + 24, elevation + 51, elevation + 111};
    case BodyRegion::Legs:
        return {x - 21, x + 21, elevation, elevation + 63};
    }
    return {x - kFighterHalfWidth, x + kFighterHalfWidth,
            elevation, elevation + kFighterBodyHeight};
}
ProceduralCombat::Rect ProceduralCombat::make_hitbox(const FighterRuntime& fighter) const noexcept
{
    const CombatAabb hitbox = build_attack_hitbox(
        fighter.attack_action, fighter.state.x, fighter.state.facing,
        fighter.state.jump_height);
    return {hitbox.left, hitbox.right, hitbox.bottom, hitbox.top};
}

ProceduralCombat::ComboInfo ProceduralCombat::combo_for_cell(int player,
                                                              std::size_t cell) const
{
    const auto player_index = static_cast<std::size_t>(player);
    const auto& plan = plans_[player_index];
    const auto& fighter = fighters_[player_index];
    const auto& definition = fighter.definition;

    const auto route_ends_here = [&](const std::string& route) {
        if (route.empty() || route.size() > cell + 1) return false;
        const std::size_t start = cell + 1 - route.size();
        for (std::size_t offset = 0; offset < route.size(); ++offset) {
            if (action_code(plan[start + offset]) != route[offset]) return false;
        }
        return true;
    };

    const std::string signature_name = definition.signature_name.empty()
        ? definition.name : definition.signature_name;
    if (fighter.state.health * 100 <= definition.max_health * 35 &&
        route_ends_here(definition.desperation_input)) {
        return {"DESPERATION — " + signature_name, 100, 0, 280, true};
    }
    if (definition.signature_damage > 0 &&
        route_ends_here(definition.signature_input)) {
        return {"SIGNATURE — " + signature_name, 100, 0,
                definition.signature_damage, false};
    }

    const auto previous = plan[(cell + kCombatCellCount - 1) % kCombatCellCount];
    const auto current = plan[cell];
    const auto next = plan[(cell + 1) % kCombatCellCount];
    if (previous == CombatAction::Hand && current == CombatAction::Hand &&
        next == CombatAction::Foot) return {"CROSS-STEP FINISH", 128, 0};
    if (previous == CombatAction::Foot && current == CombatAction::Hand &&
        next == CombatAction::Foot) return {"SWITCHBACK", 132, 0};
    if (previous == CombatAction::Hand && current == CombatAction::Guard &&
        next == CombatAction::Hand) return {"GUARD COUNTER", 100, 44};
    if (previous == CombatAction::Guard && current == CombatAction::Foot &&
        next == CombatAction::Hand) return {"RISING ENTRY", 130, 0};
    if (previous == CombatAction::Foot && current == CombatAction::Foot &&
        next == CombatAction::Hand) return {"DOUBLE STEP FINISH", 135, 0};
    if (previous == CombatAction::Hand && current == CombatAction::Foot &&
        next == CombatAction::Hand) return {"THREE-BEAT PRESSURE", 125, 0};
    return {};
}

void ProceduralCombat::emit(CombatEventType type, int actor, int damage, std::string message)
{
    switch (type) {
    case CombatEventType::AttackStarted:
        telemetry_.record_event(CombatTelemetryEvent::AttackStarted, damage);
        break;
    case CombatEventType::HitConnected:
        telemetry_.record_event(CombatTelemetryEvent::HitConnected, damage);
        break;
    case CombatEventType::AttackBlocked:
        telemetry_.record_event(CombatTelemetryEvent::AttackBlocked, damage);
        break;
    case CombatEventType::CounterConnected:
        telemetry_.record_event(CombatTelemetryEvent::CounterConnected, damage);
        break;
    default:
        break;
    }
    events_.push_back({++event_sequence_, type, static_cast<int>(current_cell_),
                       current_procedure_, actor, damage, std::move(message)});
    if (events_.size() > 160) events_.erase(events_.begin(), events_.begin() + 32);
}

void ProceduralCombat::begin_cell()
{
    if (current_cell_ >= kCombatCellCount) {
        finish_round();
        return;
    }
    cell_elapsed_ticks_ = 0;
    current_procedure_ = -1;
    for (std::size_t player = 0; player < fighters_.size(); ++player) {
        auto& fighter = fighters_[player];
        fighter.action_override.reset();
        fighter.combo_active = false;
        fighter.combo_damage_percent = 100;
        fighter.combo_counter_damage = 0;
        fighter.pending_special_damage = 0;
        fighter.pending_special_unblockable = false;
        fighter.pending_special_name.clear();
        fighter.active_combo_name.clear();
        fighter.state.guarding = false;
        const CellSlot& slot = detailed_plans_[player].plan.cells[current_cell_];
        fighter.cancel_window_ticks = slot.cancel_window_ticks;
        fighter.forced_reversal = slot.forced_reversal;
        if (slot.forced_reversal) fighter.combo_counter_damage = 44;
        balance_telemetry_.record_choice(slot.action);
        RoundBridge& bridge = detailed_plans_[player].bridge;
        bridge.next_slot = static_cast<std::uint8_t>(current_cell_ + 1);
        if (current_cell_ == 0 || slot.action != detailed_plans_[player].plan.cells[current_cell_ - 1].action)
            bridge.repeated_action_count = 0;
        else bridge.repeated_action_count = static_cast<std::uint8_t>(
            std::min<unsigned>(8u, static_cast<unsigned>(bridge.repeated_action_count) + 1u));
    }
    emit(CombatEventType::CellStarted, -1, 0,
         "CELL " + std::to_string(current_cell_ + 1) + "/8 — P1 " +
         action_name(plans_[0][current_cell_]) + " / P2 " +
         action_name(plans_[1][current_cell_]) + " — " +
         std::to_string(current_cell_duration_seconds()) + " SEC");
    begin_procedure(0);
}

void ProceduralCombat::begin_procedure(int procedure)
{
    current_procedure_ = procedure;
    ++procedure_counts_[current_cell_];
    for (int player = 0; player < 2; ++player) {
        auto& fighter = fighters_[static_cast<std::size_t>(player)];
        const auto& opponent = fighters_[static_cast<std::size_t>(1 - player)];
        const CombatAction action = plans_[static_cast<std::size_t>(player)][current_cell_];
        const int gap = distance(fighter.state, opponent.state);
        const bool incoming_threat = opponent.state.attacking &&
            opponent.state.attack_elapsed_ticks >= opponent.attack_startup_ticks - 2;
        std::array<int, 5> variant_weights{8, 8, 8, 8, 8};
        if (gap > 330) variant_weights[1] += 28;           // Prefer chase/jump choices at range.
        if (gap < 155) variant_weights[2] += 14;           // Favor close-range angle changes.
        if (incoming_threat) {
            variant_weights[0] += 34;
            variant_weights[3] += 12;
        }
        if (fighter.state.health * 100 < fighter.definition.max_health * 35) {
            variant_weights[0] += 12;
            variant_weights[3] += 20;
        }
        if (action == CombatAction::Guard) {
            variant_weights[0] += 12;
            if (gap > 390) variant_weights[1] += 22;
        } else if (action == CombatAction::Foot && gap < 130) {
            variant_weights[2] += 12;
        } else if (action == CombatAction::Hand && gap < 55) {
            variant_weights[4] += 24;
        }
        const int total_weight = std::accumulate(
            variant_weights.begin(), variant_weights.end(), 0);
        int selection = random_between(0, total_weight - 1);
        fighter.tactical_variant = 0;
        while (fighter.tactical_variant + 1 < static_cast<int>(variant_weights.size()) &&
               selection >= variant_weights[static_cast<std::size_t>(fighter.tactical_variant)]) {
            selection -= variant_weights[static_cast<std::size_t>(fighter.tactical_variant)];
            ++fighter.tactical_variant;
        }
        if (procedure == 0) {
            const ComboInfo combo = combo_for_cell(player, current_cell_);
            if (!combo.name.empty()) {
                fighter.active_combo_name = combo.name;
                if (combo.special_damage > 0) {
                    fighter.pending_special_damage = combo.special_damage;
                    fighter.pending_special_unblockable = combo.unblockable;
                    fighter.pending_special_name = combo.name;
                } else {
                    fighter.combo_active = true;
                    fighter.combo_damage_percent = combo.damage_percent;
                    fighter.combo_counter_damage = combo.counter_damage;
                }
                emit(CombatEventType::ComboActivated, player, 0,
                     std::string("P") + std::to_string(player + 1) + " " + combo.name);
            }
        }
    }
    emit(CombatEventType::ProcedureStarted, -1, 0,
         "PROCEDURE " + std::to_string(procedure + 1) + "/15");
}

void ProceduralCombat::step_fixed()
{
    if (!active_ || finished_) return;
    ++total_ticks_;
    ++cell_elapsed_ticks_;
    if (hitstop_ticks_ > 0) {
        // The authoritative clock continues, but fighter state and movement freeze.
        --hitstop_ticks_;
    } else {
        // Preserve the outgoing box before facing or movement can change it.
        for (auto& fighter : fighters_) {
            fighter.previous_hitbox_valid = fighter.state.attacking &&
                fighter.state.attack_elapsed_ticks >= 0;
            if (fighter.previous_hitbox_valid) {
                const Rect previous = make_hitbox(fighter);
                fighter.previous_hitbox_left = previous.left;
                fighter.previous_hitbox_right = previous.right;
                fighter.previous_hitbox_bottom = previous.bottom;
                fighter.previous_hitbox_top = previous.top;
            }
        }
        update_facing();
        update_fighter(0);
        update_fighter(1);
        resolve_pushboxes();
        update_facing();
        resolve_contacts();
    }

    if (fighters_[0].state.health <= 0 || fighters_[1].state.health <= 0) {
        finish_round();
        record_frame();
        return;
    }

    const int duration = cell_duration_ticks_[current_cell_];
    const int procedure = std::min(kProceduresPerCell - 1,
        (cell_elapsed_ticks_ * kProceduresPerCell) / duration);
    if (procedure != current_procedure_) begin_procedure(procedure);

    if (cell_elapsed_ticks_ >= duration) {
        emit(CombatEventType::CellCompleted, -1, 0,
             "CELL " + std::to_string(current_cell_ + 1) + "/8 COMPLETE");
        ++current_cell_;
        if (current_cell_ >= kCombatCellCount) {
            finish_round();
            record_frame();
            return;
        }
        begin_cell();
    }
    record_frame();
}

void ProceduralCombat::record_frame() noexcept
{
    const int gap = std::abs(fighters_[1].state.x - fighters_[0].state.x);
    telemetry_.record_frame(gap);
    (void)frame_journal_.append(static_cast<std::uint64_t>(total_ticks_), state_hash());
}

void ProceduralCombat::update_fighter(int index)
{
    auto& fighter = fighters_[static_cast<std::size_t>(index)];
    auto& opponent = fighters_[static_cast<std::size_t>(1 - index)];
    auto& state = fighter.state;
    const auto buffered = input_buffers_[static_cast<std::size_t>(index)].pop(
        static_cast<std::uint64_t>(total_ticks_));
    if (buffered.has_value()) {
        switch (buffered->command) {
        case BufferedCombatCommand::Hand:
            fighter.action_override = CombatAction::Hand;
            break;
        case BufferedCombatCommand::Foot:
            fighter.action_override = CombatAction::Foot;
            break;
        case BufferedCombatCommand::Guard:
            fighter.action_override = CombatAction::Guard;
            break;
        }
        const auto delay = static_cast<std::uint64_t>(total_ticks_) - buffered->submitted_tick;
        telemetry_.record_input_delay(delay);
    }
    const auto action = fighter.action_override.value_or(
        plans_[static_cast<std::size_t>(index)][current_cell_]);
    if (state.recovery_ticks > 0) {
        ++state.recovery_elapsed_ticks;
        --state.recovery_ticks;
        if (state.recovery_ticks == 0)
            state.recovery_elapsed_ticks = state.recovery_total_ticks;
    }
    if (state.health <= 0) {
        state.motion = CombatMotion::Knockout;
        state.guarding = false;
        return;
    }

    // Guard pressure cools only when the player commits to an offensive cell.
    if (action != CombatAction::Guard && state.guard_pressure > 0) {
        state.guard_pressure = std::max(0, state.guard_pressure - 8);
    }
    if (state.guard_break_ticks > 0) {
        --state.guard_break_ticks;
        state.guarding = false;
        state.motion = state.guard_break_ticks > kGuardBreakDurationTicks / 2
            ? CombatMotion::Falling : CombatMotion::Hitstun;
        update_jump(fighter);
        return;
    }

    if (fighter.cooldown_ticks > 0) --fighter.cooldown_ticks;
    if (state.stun_ticks > 0) {
        --state.stun_ticks;
        state.guarding = state.guarding && action == CombatAction::Guard;
        if (state.guarding) {
            if (state.motion != CombatMotion::Parrying)
                state.motion = CombatMotion::Guarding;
        } else {
            state.motion = state.stun_ticks > kHitStun / 2
                ? CombatMotion::Falling : CombatMotion::Hitstun;
        }
        update_jump(fighter);
        return;
    }

    if (fighter.cooldown_ticks > 0) --fighter.cooldown_ticks;
    if (state.stun_ticks > 0) {
        --state.stun_ticks;
        state.guarding = state.motion == CombatMotion::Guarding && action == CombatAction::Guard;
        state.motion = state.guarding ? CombatMotion::Guarding : CombatMotion::Hitstun;
        update_jump(fighter);
        return;
    }
    update_jump(fighter);

    if (state.attack_elapsed_ticks >= 0) {
        ++state.attack_elapsed_ticks;
        state.attacking = true;
        state.guarding = false;
        state.motion = CombatMotion::Attacking;
        const int attack_total = fighter.attack_startup_ticks +
                                 fighter.attack_active_ticks +
                                 fighter.attack_recovery_ticks;
        if (state.attack_elapsed_ticks >= attack_total) {
            if (!state.hit_applied) balance_telemetry_.record_whiff(fighter.attack_action);
            state.attack_elapsed_ticks = -1;
            state.attack_startup_ticks = 0;
            state.attack_active_ticks = 0;
            state.attack_recovery_ticks = 0;
            state.attack_total_ticks = 0;
            state.attacking = false;
            state.hit_applied = false;
            state.special_attack = false;
            state.ultimate_attack = false;
            fighter.attack_unblockable = false;
            fighter.cooldown_ticks = 8;
            state.motion = state.jump_height > 0 ? CombatMotion::Jumping : CombatMotion::Idle;
        }
        return;
    }

    const int direction = sign(opponent.state.x - state.x);
    state.guarding = action == CombatAction::Guard;
    const int gap = distance(state, opponent.state);
    // Treat the full startup window as a readable threat. Waiting until the
    // active window lets a Guard cell retreat before its first real block.
    const bool opponent_threatening = opponent.state.attacking &&
        opponent.state.attack_elapsed_ticks >= 0;

    if (action == CombatAction::Guard) {
        // A committed Guard cell must hold its defensive posture when an attack
        // is already threatening. Evasive movement is reserved for neutral space;
        // otherwise a fighter could bypass guard pressure by auto-dodging every
        // incoming strike instead of actually blocking it.
        if (opponent_threatening && gap < 170) {
            state.motion = CombatMotion::Guarding;
        } else if (gap > 270) {
            if (gap > 390 && fighter.tactical_variant == 1 &&
                fighter.jump_remaining_ticks == 0) start_jump(fighter, direction, false);
            const bool dash = gap > 430 && fighter.tactical_variant >= 4 &&
                              fighter.jump_remaining_ticks == 0;
            const bool run = gap > 300 && fighter.definition.movement_speed >= 7 &&
                             fighter.tactical_variant >= 2 && fighter.tactical_variant < 4 &&
                             fighter.jump_remaining_ticks == 0;
            move_toward(fighter, direction, dash ? 3 : (run ? 2 : 0));
            if (dash) state.motion = CombatMotion::Dashing;
            else if (run) state.motion = CombatMotion::Running;
        } else if (gap < 142 && fighter.tactical_variant == 4) {
            // A low guard is a presentation variation, not an automatic retreat.
            // Pushbox resolution already keeps fighter bodies from overlapping.
            state.motion = CombatMotion::Crouching;
            return;
        }
        state.motion = state.jump_height > 0 ? CombatMotion::Jumping : CombatMotion::Guarding;
        return;
    }

    if (fighter.tactical_variant == 3 && gap < 180 &&
        fighter.jump_remaining_ticks == 0 &&
        (opponent_threatening ||
         fighter.state.health * 100 < fighter.definition.max_health * 35)) {
        start_jump(fighter, -direction, true);
        state.motion = CombatMotion::Jumping;
        return;
    }

    state.guarding = false;
    const int reach = action == CombatAction::Hand ? kHandRange - 8 : kFootRange - 8;
    if (gap > reach) {
        if (gap > 360 && fighter.tactical_variant <= 1 &&
            fighter.jump_remaining_ticks == 0) start_jump(fighter, direction, false);
        move_toward(fighter, direction, fighter.jump_remaining_ticks > 0 ? 2 : 0);
        state.motion = fighter.jump_remaining_ticks > 0
            ? CombatMotion::Jumping : CombatMotion::Advancing;
        return;
    }
    if (action == CombatAction::Foot && gap < 92) {
        move_away(fighter, direction, 1);
        state.motion = CombatMotion::Retreating;
        return;
    }
    if (action == CombatAction::Hand && gap < 42 && fighter.tactical_variant == 4) {
        move_away(fighter, direction);
        state.motion = CombatMotion::Retreating;
        return;
    }
    if (fighter.cooldown_ticks == 0) start_attack(fighter, action);
    else state.motion = state.jump_height > 0 ? CombatMotion::Jumping : CombatMotion::Idle;
}

void ProceduralCombat::update_jump(FighterRuntime& fighter) noexcept
{
    fighter.state.jump_total_ticks = fighter.jump_total_ticks;
    if (fighter.jump_remaining_ticks <= 0 || fighter.jump_total_ticks <= 0) {
        fighter.state.jump_height = 0;
        fighter.state.jump_elapsed_ticks = fighter.jump_total_ticks;
        return;
    }
    const int elapsed = fighter.jump_total_ticks - fighter.jump_remaining_ticks;
    fighter.state.jump_elapsed_ticks = elapsed;
    const int numerator = 4 * fighter.jump_apex * elapsed *
                          (fighter.jump_total_ticks - elapsed);
    const int denominator = fighter.jump_total_ticks * fighter.jump_total_ticks;
    fighter.state.jump_height = denominator > 0 ? numerator / denominator : 0;
    --fighter.jump_remaining_ticks;
    if (fighter.jump_remaining_ticks == 0) {
        fighter.state.jump_height = 0;
        fighter.state.jump_elapsed_ticks = fighter.jump_total_ticks;
    }
}
void ProceduralCombat::move_toward(FighterRuntime& fighter, int direction,
                                   int extra_speed) noexcept
{
    const int speed = std::max(2, fighter.definition.movement_speed / 3) + extra_speed;
    fighter.state.x = clamp(fighter.state.x + direction * speed,
                            kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
}
void ProceduralCombat::move_away(FighterRuntime& fighter, int direction,
                                 int extra_speed) noexcept
{
    const int speed = std::max(2, fighter.definition.movement_speed / 3) + extra_speed;
    fighter.state.x = clamp(fighter.state.x - direction * speed,
                            kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
}
void ProceduralCombat::start_jump(FighterRuntime& fighter, int direction,
                                  bool retreat) noexcept
{
    if (fighter.jump_remaining_ticks > 0) return;
    fighter.jump_total_ticks = kJumpDuration;
    fighter.jump_remaining_ticks = kJumpDuration;
    fighter.state.jump_total_ticks = kJumpDuration;
    fighter.state.jump_elapsed_ticks = 0;
    fighter.jump_apex = retreat ? kJumpApex / 2 : kJumpApex;
    const int horizontal_burst = std::max(4, fighter.definition.movement_speed / 2);
    fighter.state.x = clamp(fighter.state.x + direction * horizontal_burst,
                            kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
    fighter.state.motion = CombatMotion::Jumping;
}

void ProceduralCombat::start_attack(FighterRuntime& fighter, CombatAction action)
{
    fighter.attack_action = action;
    fighter.attack_startup_ticks = action == CombatAction::Hand ? kHandStartup : kFootStartup;
    fighter.attack_active_ticks = action == CombatAction::Hand ? kHandActive : kFootActive;
    fighter.attack_recovery_ticks = action == CombatAction::Hand ? kHandRecovery : kFootRecovery;
    fighter.attack_damage = action == CombatAction::Hand
        ? fighter.definition.hand_damage : fighter.definition.foot_damage;
    fighter.attack_unblockable = false;
    const bool signature_attack = fighter.pending_special_damage > 0;
    const bool special_is_unblockable = fighter.pending_special_unblockable;
    std::string special_name;
    if (signature_attack) {
        fighter.attack_damage = fighter.pending_special_damage;
        fighter.attack_unblockable = special_is_unblockable;
        special_name = fighter.pending_special_name;
        fighter.attack_startup_ticks = std::max(3, fighter.attack_startup_ticks - 2);
        fighter.attack_active_ticks += 2;
        fighter.attack_recovery_ticks += 4;
        fighter.pending_special_damage = 0;
        fighter.pending_special_unblockable = false;
        fighter.pending_special_name.clear();
    } else if (fighter.combo_active) {
        fighter.attack_damage = fighter.attack_damage * fighter.combo_damage_percent / 100;
        fighter.attack_startup_ticks = std::max(3, fighter.attack_startup_ticks - 2);
    }
    // Close-range variant 2 commits to a quicker entry rather than another neutral roll.
    if (fighter.tactical_variant == 2)
        fighter.attack_startup_ticks = std::max(2, fighter.attack_startup_ticks - 1);
    fighter.knockback = action == CombatAction::Hand ? 20 : 34;
    fighter.state.attack_side = action == CombatAction::Hand
        ? nextLimbSide(fighter.next_hand_right)
        : nextLimbSide(fighter.next_foot_right);
    fighter.state.attack_total_ticks = fighter.attack_startup_ticks +
        fighter.attack_active_ticks + fighter.attack_recovery_ticks;
    fighter.state.attack_action = action;
    fighter.state.attack_elapsed_ticks = 0;
    fighter.state.attack_startup_ticks = fighter.attack_startup_ticks;
    fighter.state.attack_active_ticks = fighter.attack_active_ticks;
    fighter.state.attack_recovery_ticks = fighter.attack_recovery_ticks;
    fighter.state.attacking = true;
    fighter.state.hit_applied = false;
    fighter.state.special_attack = signature_attack && !special_is_unblockable;
    fighter.state.ultimate_attack = signature_attack && special_is_unblockable;
    fighter.state.guarding = false;
    fighter.state.motion = CombatMotion::Attacking;
    std::string attack_message = fighter.definition.name + " STARTS " + action_name(action);
    if (signature_attack) attack_message += " — " + special_name;
    emit(CombatEventType::AttackStarted,
         static_cast<int>(&fighter - fighters_.data()), 0, std::move(attack_message));
}

void ProceduralCombat::resolve_contacts()
{
    std::array<Contact, 2> contacts{};
    std::size_t contact_count = 0;
    for (int attacker_index = 0; attacker_index < 2; ++attacker_index) {
        auto& attacker = fighters_[static_cast<std::size_t>(attacker_index)];
        auto& defender = fighters_[static_cast<std::size_t>(1 - attacker_index)];
        const int elapsed = attacker.state.attack_elapsed_ticks;
        const bool active_window = elapsed >= attacker.attack_startup_ticks &&
            elapsed < attacker.attack_startup_ticks + attacker.attack_active_ticks;
        if (!attacker.state.attacking || attacker.state.hit_applied || !active_window) continue;

        const Rect hitbox = make_hitbox(attacker);
        const std::array<BodyRegion, 2> preferred_regions =
            attacker.attack_action == CombatAction::Foot
                ? std::array<BodyRegion, 2>{BodyRegion::Legs, BodyRegion::Torso}
                : std::array<BodyRegion, 2>{BodyRegion::Head, BodyRegion::Torso};
        BodyRegion connected_region = BodyRegion::Torso;
        bool connected = false;
        for (const BodyRegion region : preferred_regions) {
            if (overlaps(hitbox, make_hurtbox(defender, region))) {
                connected_region = region;
                connected = true;
                break;
            }
        }
        if (!connected) continue;

        const bool blocked = defender.state.guarding &&
            defender.state.facing == -attacker.state.facing &&
            !attacker.attack_unblockable;
        const int damage = blocked ? 0 : attacker.attack_damage;
        contacts[contact_count++] = {
            attacker_index, 1 - attacker_index, damage, blocked,
            blocked && (defender.combo_counter_damage > 0 ||
                        defender.pending_special_damage > 0)
        };
    }
    // Gather both sides before mutating either fighter so simultaneous hits still trade.
    for (std::size_t index = 0; index < contact_count; ++index) apply_contact(contacts[index]);
}

void ProceduralCombat::apply_contact(const Contact& contact)
{
    auto& attacker = fighters_[static_cast<std::size_t>(contact.attacker)];
    auto& defender = fighters_[static_cast<std::size_t>(contact.defender)];
    attacker.state.hit_applied = true;
    const std::string attacker_name = attacker.definition.name;
    const std::string defender_name = defender.definition.name;

    if (contact.blocked) {
        balance_telemetry_.record_block();
        hitstop_ticks_ = std::max(hitstop_ticks_, 2);
        defender.state.stun_ticks = std::max(
            1, kBlockStun - defender.definition.guard_strength / 80);
        defender.state.motion = contact.counter
            ? CombatMotion::Parrying : CombatMotion::Guarding;
        defender.state.guarding = true;
        defender.state.x = clamp(defender.state.x + attacker.state.facing * 4,
                                 kFighterHalfWidth,
                                 config_.arena_width - kFighterHalfWidth);

        if (contact.counter) {
            defender.state.guard_pressure = std::max(
                0, defender.state.guard_pressure -
                    defender.state.guard_pressure_limit / 5);
        } else {
            const int pressure = 90 + attacker.attack_damage / 4;
            defender.state.guard_pressure = std::min(
                defender.state.guard_pressure_limit,
                defender.state.guard_pressure + pressure);
        }

        emit(CombatEventType::AttackBlocked, contact.defender, 0,
             defender_name + " BLOCKS " + attacker_name + " — 0 DAMAGE");

        if (!contact.counter &&
            defender.state.guard_pressure >= defender.state.guard_pressure_limit) {
            defender.state.guard_pressure = defender.state.guard_pressure_limit / 3;
            defender.state.guard_break_ticks = kGuardBreakDurationTicks;
            defender.state.stun_ticks = 0;
            defender.state.guarding = false;
            defender.state.attacking = false;
            defender.state.attack_elapsed_ticks = -1;
            defender.state.hit_applied = false;
            defender.state.motion = CombatMotion::Falling;
            defender.state.recovery_ticks = 0;
            defender.state.recovery_elapsed_ticks = 0;
            defender.state.recovery_total_ticks = 0;
            defender.cooldown_ticks = 8;
            hitstop_ticks_ = std::max(hitstop_ticks_, 8);
            emit(CombatEventType::GuardBreak, contact.defender, 0,
                 defender_name + " GUARD BREAK — OPEN FOR PUNISH");
            return;
        }

        if (contact.counter) {
            int counter_damage = std::max(1, defender.combo_counter_damage);
            std::string counter_name;
            if (defender.pending_special_damage > 0) {
                counter_damage = std::max(counter_damage,
                    std::max(1, defender.pending_special_damage / 5));
                counter_name = defender.pending_special_name;
                defender.pending_special_damage = 0;
                defender.pending_special_unblockable = false;
                defender.pending_special_name.clear();
            }
            hitstop_ticks_ = std::max(hitstop_ticks_, 6);
            attacker.state.health = std::max(0, attacker.state.health - counter_damage);
            attacker.state.stun_ticks = kHitStun / 2;
            attacker.state.attack_elapsed_ticks = -1;
            attacker.state.attack_startup_ticks = 0;
            attacker.state.attack_active_ticks = 0;
            attacker.state.attack_recovery_ticks = 0;
            attacker.state.attacking = false;
            attacker.state.hit_applied = false;
            attacker.state.special_attack = false;
            attacker.state.ultimate_attack = false;
            attacker.attack_unblockable = false;
            attacker.state.motion = CombatMotion::Falling;
            attacker.state.recovery_ticks = 5;
            attacker.state.recovery_elapsed_ticks = 0;
            attacker.state.recovery_total_ticks = 5;
            attacker.cooldown_ticks = 8;
            std::string counter_message = defender_name + " COUNTER — " +
                std::to_string(counter_damage);
            if (!counter_name.empty()) counter_message += " — " + counter_name;
            emit(CombatEventType::CounterConnected, contact.defender, counter_damage,
                 std::move(counter_message));
        }

        return;
    }

    int damage = std::max(1, contact.damage);
    balance_telemetry_.record_hit(attacker.attack_action, static_cast<std::uint32_t>(damage));
    hitstop_ticks_ = std::max(hitstop_ticks_, damage >= 120 ? 6 : 4);
    const bool wall_splat = defender.state.x <= 92 ||
                            defender.state.x >= config_.arena_width - 92;
    if (wall_splat) damage = damage * 125 / 100;
    defender.state.health = std::max(0, defender.state.health - damage);
    defender.state.stun_ticks = kHitStun;
    defender.state.attack_elapsed_ticks = -1;
    defender.state.attack_startup_ticks = 0;
    defender.state.attack_active_ticks = 0;
    defender.state.attack_recovery_ticks = 0;
    defender.state.attacking = false;
    defender.state.hit_applied = false;
    defender.state.special_attack = false;
    defender.state.ultimate_attack = false;
    defender.attack_unblockable = false;
    defender.pending_special_damage = 0;
    defender.pending_special_unblockable = false;
    defender.pending_special_name.clear();
    defender.cooldown_ticks = 8;
    defender.state.motion = defender.state.health == 0
        ? CombatMotion::Knockout : CombatMotion::Hitstun;
    defender.state.guarding = false;
    defender.state.x = clamp(defender.state.x + attacker.state.facing * attacker.knockback,
                             kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
    const char* region_name = "TORSO";
    if (contact.body_region == BodyRegion::Head) region_name = "HEAD";
    else if (contact.body_region == BodyRegion::Legs) region_name = "LEGS";
    emit(CombatEventType::HitConnected, contact.attacker, damage,
         attacker_name + " " + action_name(attacker.attack_action) +
         " HITS " + defender_name + " [" + region_name + "] — " +
         std::to_string(damage) + (wall_splat ? " / WALL SPLAT" : ""));
}

void ProceduralCombat::finish_round()
{
    if (finished_) return;
    active_ = false;
    finished_ = true;
    const int first_health = fighters_[0].state.health;
    const int second_health = fighters_[1].state.health;
    if (first_health <= 0 && second_health <= 0) winner_ = -1;
    else if (first_health <= 0) winner_ = 1;
    else if (second_health <= 0) winner_ = 0;
    else if (first_health > second_health) winner_ = 0;
    else if (second_health > first_health) winner_ = 1;
    else winner_ = -1;
    emit(CombatEventType::RoundCompleted, winner_, 0,
         winner_ < 0 ? "ROUND COMPLETE — DRAW" :
         "ROUND COMPLETE — PLAYER " + std::to_string(winner_ + 1) + " WINS");
}
void ProceduralCombat::resolve_pushboxes() noexcept
{
    const int required_distance = kFighterHalfWidth * 2;
    const int delta = fighters_[1].state.x - fighters_[0].state.x;
    const int current_distance = std::abs(delta);
    if (current_distance >= required_distance) return;

    const int overlap = required_distance - current_distance;
    const int first_share = overlap / 2;
    const int second_share = overlap - first_share;
    const int direction = delta >= 0 ? 1 : -1;
    fighters_[0].state.x = clamp(
        fighters_[0].state.x - direction * first_share,
        kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
    fighters_[1].state.x = clamp(
        fighters_[1].state.x + direction * second_share,
        kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
}

void ProceduralCombat::update_facing() noexcept
{
    if (fighters_[0].state.x <= fighters_[1].state.x) {
        fighters_[0].state.facing = 1;
        fighters_[1].state.facing = -1;
    } else {
        fighters_[0].state.facing = -1;
        fighters_[1].state.facing = 1;
    }
}

} // namespace potreby
