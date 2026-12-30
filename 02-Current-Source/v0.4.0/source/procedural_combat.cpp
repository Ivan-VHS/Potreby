#include "procedural_combat.hpp"

#include <algorithm>
#include <cmath>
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
} // namespace

void ProceduralCombat::start(const ProceduralCombatConfig& config,
                             const Plan& player_one_plan,
                             const Plan& player_two_plan)
{
    const auto valid_route = [](const std::string& route, std::size_t minimum,
                                std::size_t maximum) {
        return route.empty() || (route.size() >= minimum && route.size() <= maximum &&
            std::all_of(route.begin(), route.end(), [](char action) {
                return action == 'P' || action == 'K' || action == 'G';
            }));
    };
    const auto valid_fighter = [&](const FighterCombatDefinition& fighter) {
        const bool signature_is_valid = fighter.signature_input.empty()
            ? fighter.signature_damage == 0
            : (!fighter.signature_name.empty() && fighter.signature_damage > 0 &&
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
    return first.left < second.right && first.right > second.left &&
           first.bottom < second.top && first.top > second.bottom;
}
ProceduralCombat::Rect ProceduralCombat::make_hurtbox(const FighterRuntime& fighter) const noexcept
{
    return {fighter.state.x - kFighterHalfWidth, fighter.state.x + kFighterHalfWidth,
            fighter.state.jump_height, fighter.state.jump_height + kFighterBodyHeight};
}
ProceduralCombat::Rect ProceduralCombat::make_hitbox(const FighterRuntime& fighter) const noexcept
{
    const int facing = fighter.state.facing;
    if (fighter.attack_action == CombatAction::Foot) {
        const int first = fighter.state.x + facing * 22;
        const int second = fighter.state.x + facing * kFootRange;
        return {std::min(first, second), std::max(first, second),
                fighter.state.jump_height + 6, fighter.state.jump_height + 62};
    }
    const int first = fighter.state.x + facing * 22;
    const int second = fighter.state.x + facing * kHandRange;
    return {std::min(first, second), std::max(first, second),
            fighter.state.jump_height + 68, fighter.state.jump_height + 122};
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
    for (auto& fighter : fighters_) {
        fighter.combo_active = false;
        fighter.combo_damage_percent = 100;
        fighter.combo_counter_damage = 0;
        fighter.pending_special_damage = 0;
        fighter.pending_special_unblockable = false;
        fighter.pending_special_name.clear();
        fighter.active_combo_name.clear();
        fighter.state.guarding = false;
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
        fighter.tactical_variant = static_cast<int>(random_u32() % 5u);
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
        update_facing();
        update_fighter(0);
        update_fighter(1);
        resolve_pushboxes();
        update_facing();
        resolve_contacts();
    }

    if (fighters_[0].state.health <= 0 || fighters_[1].state.health <= 0) {
        finish_round();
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
            return;
        }
        begin_cell();
    }
}

void ProceduralCombat::update_fighter(int index)
{
    auto& fighter = fighters_[static_cast<std::size_t>(index)];
    auto& opponent = fighters_[static_cast<std::size_t>(1 - index)];
    auto& state = fighter.state;
    const auto action = plans_[static_cast<std::size_t>(index)][current_cell_];
    if (state.health <= 0) {
        state.motion = CombatMotion::Knockout;
        state.guarding = false;
        return;
    }

    // Guard pressure cools only when the player commits to an offensive cell.
    // This makes repeated blocking a real tactical trade-off, not a free answer.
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
    if (state.recovery_ticks > 0) {
        --state.recovery_ticks;
        state.guarding = false;
        state.motion = CombatMotion::Recovering;
        update_jump(fighter);
        return;
    }
    update_jump(fighter);

    const auto current_jump_motion = [&]() noexcept {
        if (fighter.jump_remaining_ticks <= 0) return CombatMotion::Idle;
        const int elapsed = fighter.jump_total_ticks - fighter.jump_remaining_ticks;
        if (elapsed < 5) return CombatMotion::JumpStarting;
        if (fighter.jump_remaining_ticks <= 4) return CombatMotion::JumpLanding;
        return CombatMotion::Jumping;
    };

    if (state.attack_elapsed_ticks >= 0) {
        ++state.attack_elapsed_ticks;
        state.attacking = true;
        state.guarding = false;
        state.motion = CombatMotion::Attacking;
        const int attack_total = fighter.attack_startup_ticks +
                                 fighter.attack_active_ticks +
                                 fighter.attack_recovery_ticks;
        if (state.attack_elapsed_ticks >= attack_total) {
            state.attack_elapsed_ticks = -1;
            state.attacking = false;
            state.hit_applied = false;
            state.special_attack = false;
            state.ultimate_attack = false;
            fighter.attack_unblockable = false;
            fighter.cooldown_ticks = 8;
            state.motion = fighter.jump_remaining_ticks > 0
                ? current_jump_motion() : CombatMotion::Idle;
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
        if (fighter.jump_remaining_ticks > 0) state.motion = current_jump_motion();
        else if (state.motion != CombatMotion::Dashing &&
                 state.motion != CombatMotion::Running &&
                 state.motion != CombatMotion::Crouching)
            state.motion = CombatMotion::Guarding;
        return;
    }

    state.guarding = false;
    const int reach = action == CombatAction::Hand ? kHandRange - 8 : kFootRange - 8;
    if (gap > reach) {
        if (gap > 360 && fighter.tactical_variant <= 1 &&
            fighter.jump_remaining_ticks == 0) start_jump(fighter, direction, false);
        const bool dash = gap > 430 && fighter.tactical_variant >= 4 &&
                          fighter.jump_remaining_ticks == 0;
        const bool run = gap > 230 && fighter.definition.movement_speed >= 7 &&
                         fighter.tactical_variant >= 2 && fighter.tactical_variant < 4 &&
                         fighter.jump_remaining_ticks == 0;
        move_toward(fighter, direction, fighter.jump_remaining_ticks > 0 ? 2 : (dash ? 3 : (run ? 2 : 0)));
        state.motion = fighter.jump_remaining_ticks > 0 ? current_jump_motion()
            : (dash ? CombatMotion::Dashing : (run ? CombatMotion::Running : CombatMotion::Advancing));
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
    else state.motion = fighter.jump_remaining_ticks > 0
        ? current_jump_motion() : CombatMotion::Idle;
}

void ProceduralCombat::update_jump(FighterRuntime& fighter) noexcept
{
    if (fighter.jump_remaining_ticks <= 0 || fighter.jump_total_ticks <= 0) {
        fighter.state.jump_height = 0;
        fighter.state.jump_elapsed_ticks = fighter.state.jump_total_ticks;
        return;
    }
    const int elapsed = fighter.jump_total_ticks - fighter.jump_remaining_ticks;
    const int numerator = 4 * fighter.jump_apex * elapsed *
                          (fighter.jump_total_ticks - elapsed);
    const int denominator = fighter.jump_total_ticks * fighter.jump_total_ticks;
    fighter.state.jump_height = denominator > 0 ? numerator / denominator : 0;
    --fighter.jump_remaining_ticks;
    fighter.state.jump_elapsed_ticks = std::min(fighter.jump_total_ticks, elapsed + 1);
    if (fighter.jump_remaining_ticks == 0) fighter.state.jump_height = 0;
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
    fighter.state.motion = CombatMotion::JumpStarting;
}

void ProceduralCombat::start_attack(FighterRuntime& fighter, CombatAction action)
{
    fighter.attack_action = action;
    fighter.state.attack_action = action;
    if (action == CombatAction::Hand) {
        fighter.state.attack_side = nextLimbSide(fighter.next_hand_right);
    } else {
        fighter.state.attack_side = nextLimbSide(fighter.next_foot_right);
    }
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
    fighter.state.attack_total_ticks = fighter.attack_startup_ticks +
        fighter.attack_active_ticks + fighter.attack_recovery_ticks;
    fighter.knockback = action == CombatAction::Hand ? 20 : 34;
    fighter.state.attack_elapsed_ticks = 0;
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
        if (!overlaps(make_hitbox(attacker), make_hurtbox(defender))) continue;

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
    // Contacts are collected before either fighter is changed so simultaneous hits trade.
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
        hitstop_ticks_ = std::max(hitstop_ticks_, 2);
        defender.state.stun_ticks = std::max(1, kBlockStun - defender.definition.guard_strength / 80);
        defender.state.motion = contact.counter ? CombatMotion::Parrying : CombatMotion::Guarding;
        defender.state.guarding = true;
        defender.state.x = clamp(defender.state.x + attacker.state.facing * 4,
                                 kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);

        if (contact.counter) {
            // A planned Guard-Counter route vents pressure as its tactical reward.
            defender.state.guard_pressure = std::max(
                0, defender.state.guard_pressure - defender.state.guard_pressure_limit / 5);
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
    hitstop_ticks_ = std::max(hitstop_ticks_, damage >= 120 ? 6 : 4);
    const bool wall_splat = defender.state.x <= 92 ||
                            defender.state.x >= config_.arena_width - 92;
    if (wall_splat) damage = damage * 125 / 100;
    defender.state.health = std::max(0, defender.state.health - damage);
    defender.state.stun_ticks = kHitStun;
    defender.state.attack_elapsed_ticks = -1;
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
        ? CombatMotion::Knockout : CombatMotion::Falling;
    defender.state.recovery_ticks = defender.state.health == 0 ? 0 : 7;
    defender.state.recovery_elapsed_ticks = 0;
    defender.state.recovery_total_ticks = defender.state.health == 0 ? 0 : 7;
    defender.state.guarding = false;
    defender.state.x = clamp(defender.state.x + attacker.state.facing * attacker.knockback,
                             kFighterHalfWidth, config_.arena_width - kFighterHalfWidth);
    emit(CombatEventType::HitConnected, contact.attacker, damage,
         attacker_name + " " + action_name(attacker.attack_action) +
         " HITS " + defender_name + " — " + std::to_string(damage) +
         (wall_splat ? " / WALL SPLAT" : ""));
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
