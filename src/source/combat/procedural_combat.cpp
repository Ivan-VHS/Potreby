#include "procedural_combat.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <type_traits>

namespace potreby::combat {
namespace {
constexpr std::uint32_t kFnvPrime = 16777619u;
constexpr std::uint32_t kFallbackSeed = 0x6d2b79f5u;
constexpr double kGroundY = 720.0;
constexpr double kJumpVelocity = -14.0;
constexpr double kGravity = 1.0;
void hash_byte(std::uint32_t& hash, std::uint8_t value) noexcept { hash = (hash ^ value) * kFnvPrime; }
template <typename T> void hash_integer(std::uint32_t& hash, T value) noexcept {
    using U = std::make_unsigned_t<T>;
    const U bits = static_cast<U>(value);
    for (std::size_t i = 0; i < sizeof(T); ++i)
        hash_byte(hash, static_cast<std::uint8_t>((bits >> (i * 8u)) & 0xffu));
}
std::int32_t fixed_milli(double value) noexcept {
    const double scaled = std::round(value * 1000.0);
    return static_cast<std::int32_t>(std::clamp(scaled,
        static_cast<double>(std::numeric_limits<std::int32_t>::min()),
        static_cast<double>(std::numeric_limits<std::int32_t>::max())));
}
}

bool action_valid(Action action) noexcept {
    return action == Action::Hand || action == Action::Foot || action == Action::Guard;
}
Combo detect_combo(const FighterPlan& plan, std::size_t i) noexcept {
    if (i >= kCellCount) return Combo::None;
    const auto l = plan.cells[(i + 7u) % 8u], c = plan.cells[i], r = plan.cells[(i + 1u) % 8u];
    if (l == Action::Foot && c == Action::Hand && r == Action::Hand) return Combo::CrushRift;
    if (l == Action::Guard && c == Action::Foot && r == Action::Hand) return Combo::SweepShift;
    if (l == Action::Guard && c == Action::Guard && r == Action::Foot) return Combo::IronCounter;
    if (l == Action::Hand && c == Action::Hand && r == Action::Hand) return Combo::ChainStorm;
    if (l == Action::Foot && c == Action::Foot && r == Action::Guard) return Combo::HighWall;
    if (l == Action::Hand && c == Action::Guard && r == Action::Hand) return Combo::SnapParry;
    return Combo::None;
}
bool aabb_intersects(const Aabb& a, const Aabb& b) noexcept {
    if (a.width <= 0 || a.height <= 0 || b.width <= 0 || b.height <= 0) return false;
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}
DamageOutcome resolve_damage(Action attack, Combo attacker_combo, Combo defender_combo,
                             bool guarding, std::uint32_t hit_index, const Config& cfg) noexcept {
    DamageOutcome out{};
    if (!action_valid(attack) || attack == Action::Guard) return out;
    std::uint32_t damage = attack == Action::Hand ? cfg.hand_damage : cfg.foot_damage;
    if (attacker_combo == Combo::CrushRift) { damage += 9u; out.unblockable = true; }
    else if (attacker_combo == Combo::SweepShift && attack == Action::Foot) { damage += 6u; out.knockback = 28; }
    else if (attacker_combo == Combo::ChainStorm && attack == Action::Hand && (hit_index + 1u) % 3u == 0u) damage += 4u;
    else if (attacker_combo == Combo::HighWall && attack == Action::Foot) damage += 5u;
    out.connected = true;
    if (guarding && !out.unblockable) {
        out.blocked = true;
        damage = (damage + 3u) / 4u;
        if (defender_combo == Combo::IronCounter) { damage = std::min<std::uint32_t>(damage, 1u); out.counter_damage = 12; }
        else if (defender_combo == Combo::SnapParry) { damage = 0; out.counter_damage = 8; }
    }
    out.damage = static_cast<std::uint16_t>(damage);
    return out;
}
CombatEngine::CombatEngine(Config config) : config_(config), rng_(config.seed) {
    if (config_.steps_per_cell < 12 || config_.steps_per_cell > 18) throw std::invalid_argument("steps_per_cell must be within 12..18");
    if (config_.min_cell_seconds < 5 || config_.max_cell_seconds > 15 || config_.min_cell_seconds > config_.max_cell_seconds)
        throw std::invalid_argument("cell duration must be within 5..15 seconds");
    if (config_.starting_hp == 0 || config_.hurtbox_width == 0 || config_.hurtbox_height == 0 ||
        config_.arena_width < config_.hurtbox_width * 2u) throw std::invalid_argument("invalid arena dimensions or starting HP");
    if (rng_ == 0) rng_ = kFallbackSeed;
}
std::uint32_t CombatEngine::random32() noexcept {
    rng_ ^= rng_ << 13u; rng_ ^= rng_ >> 17u; rng_ ^= rng_ << 5u;
    if (rng_ == 0) rng_ = kFallbackSeed;
    return rng_;
}
void CombatEngine::build_schedule() {
    const auto span = static_cast<std::uint32_t>(config_.max_cell_seconds - config_.min_cell_seconds + 1u);
    for (auto& item : schedule_) {
        item.duration_seconds = static_cast<std::uint8_t>(config_.min_cell_seconds + random32() % span);
        item.duration_frames = static_cast<std::uint16_t>(item.duration_seconds * kSimulationHz);
        item.step_count = config_.steps_per_cell; item.step_start_frames.fill(0);
        for (std::size_t step = 0; step < item.step_count; ++step)
            item.step_start_frames[step] = static_cast<std::uint16_t>((static_cast<std::uint32_t>(item.duration_frames) * step) / item.step_count);
    }
}
bool CombatEngine::begin_round(const FighterPlan& one, const FighterPlan& two) {
    if (active_) return false;
    for (std::size_t i = 0; i < kCellCount; ++i)
        if (!action_valid(one.cells[i]) || !action_valid(two.cells[i])) return false;
    plans_[0] = one; plans_[1] = two;
    for (std::size_t p = 0; p < 2; ++p)
        for (std::size_t i = 0; i < kCellCount; ++i) combos_[p][i] = detect_combo(plans_[p], i);
    fighters_ = {}; fighters_[0].hp = config_.starting_hp_player_one > 0 ? config_.starting_hp_player_one : config_.starting_hp;
    fighters_[1].hp = config_.starting_hp_player_two > 0 ? config_.starting_hp_player_two : config_.starting_hp;
    fighters_[0].x = config_.arena_width * 0.28; fighters_[1].x = config_.arena_width * 0.72;
    events_.clear(); frame_ = 0; frame_in_cell_ = 0; cell_ = micro_step_ = 0;
    active_ = true; finished_ = false; checksum_ = 2166136261u;
    build_schedule(); emit(Event::RoundStarted); start_cell(); update_checksum();
    return true;
}
void CombatEngine::start_cell() {
    frame_in_cell_ = 0; micro_step_ = 0;
    for (std::size_t p = 0; p < 2; ++p) {
        auto& f = fighters_[p]; f.action = plans_[p].cells[cell_]; f.combo = combos_[p][cell_];
        f.guarding = f.action == Action::Guard; f.pending = false;
        f.startup = f.active_left = f.recovery = f.backdash = 0; f.vx = 0; f.last_jump_step = 255;
    }
    emit(Event::CellStarted);
}
void CombatEngine::start_micro_move() {
    for (std::size_t p = 0; p < 2; ++p) {
        auto& f = fighters_[p]; f.action = plans_[p].cells[cell_]; f.combo = combos_[p][cell_];
        f.guarding = f.action == Action::Guard;
        if (f.guarding) {
            f.pending = false;
            if (std::abs(fighters_[0].x - fighters_[1].x) < config_.guard_backdash_distance) {
                f.backdash = config_.backdash_frames; f.vx = (p == 0 ? -1.0 : 1.0) * config_.backdash_speed;
            }
        } else if (f.recovery > 0 || f.hitstop > 0) {
            f.pending = false;
        } else {
            f.pending = true;
            f.startup = f.action == Action::Hand ? config_.hand_startup_frames : config_.foot_startup_frames;
            f.active_left = f.action == Action::Hand ? config_.hand_active_frames : config_.foot_active_frames;
            if (f.combo == Combo::CrushRift && f.action == Action::Hand)
                f.startup = static_cast<std::uint16_t>(std::max<int>(1, f.startup - 2));
        }
        emit(Event::MicroMoveStarted, static_cast<std::uint8_t>(p), 0, 0, f.combo);
    }
}
void CombatEngine::move_fighters() {
    for (std::size_t p = 0; p < 2; ++p) {
        auto& f = fighters_[p];
        if (f.hitstop > 0) { --f.hitstop; continue; }
        if (f.recovery > 0) { --f.recovery; continue; }
        const double delta = fighters_[1u - p].x - f.x, gap = std::abs(delta), dir = delta >= 0 ? 1.0 : -1.0;
        if (f.backdash > 0) { f.x += f.vx; --f.backdash; }
        else if (gap > config_.jump_trigger_distance && f.action != Action::Guard) {
            const std::uint8_t step = micro_step_ == 0 ? 0 : static_cast<std::uint8_t>(micro_step_ - 1u);
            if (!f.airborne && f.last_jump_step != step && step % 5u == 0u) {
                f.last_jump_step = step; f.airborne = true; f.jump_vy = kJumpVelocity; f.vx = dir * 9.0;
            }
            f.x += f.airborne ? f.vx : dir * 5.0;
        } else if (gap > config_.guard_backdash_distance) {
            const double speed = f.action == Action::Hand ? 5.0 : f.action == Action::Foot ? 4.0 : 1.5;
            f.x += dir * speed;
        }
        f.x = std::clamp(f.x, config_.hurtbox_width / 2.0, static_cast<double>(config_.arena_width) - config_.hurtbox_width / 2.0);
        if (f.airborne) { f.jump_y += f.jump_vy; f.jump_vy += kGravity; if (f.jump_y >= 0) { f.jump_y = f.jump_vy = 0; f.airborne = false; } }
    }
}
Aabb CombatEngine::hurtbox(std::size_t p) const noexcept {
    const auto& f = fighters_[p];
    return {f.x - config_.hurtbox_width / 2.0, kGroundY - config_.hurtbox_height + f.jump_y,
        static_cast<double>(config_.hurtbox_width), static_cast<double>(config_.hurtbox_height)};
}
Aabb CombatEngine::hitbox(std::size_t p) const noexcept {
    const auto& f = fighters_[p]; const double dir = fighters_[1u-p].x >= f.x ? 1.0 : -1.0;
    const double reach = f.action == Action::Hand ? config_.hand_reach : config_.foot_reach;
    const double x = dir > 0 ? f.x + config_.hurtbox_width / 2.0 : f.x - config_.hurtbox_width / 2.0 - reach;
    return {x, kGroundY - 34.0 + f.jump_y, reach, static_cast<double>(config_.hitbox_height)};
}
void CombatEngine::resolve_attacks() {
    for (std::size_t p = 0; p < 2; ++p) {
        auto& f = fighters_[p]; if (!f.pending || f.hitstop > 0 || f.recovery > 0) continue;
        if (f.startup > 0) { --f.startup; if (f.startup > 0) continue; }
        auto& target = fighters_[1u-p];
        if (!aabb_intersects(hitbox(p), hurtbox(1u-p))) {
            if (f.active_left > 0) --f.active_left;
            if (f.active_left == 0) { f.pending = false; f.recovery = f.action == Action::Hand ? config_.hand_recovery_frames : config_.foot_recovery_frames; }
            continue;
        }
        const auto hit = resolve_damage(f.action, f.combo, target.combo, target.guarding, f.hits, config_);
        if (!hit.connected) { f.pending = false; continue; }
        target.hp = target.hp > hit.damage ? static_cast<std::uint16_t>(target.hp-hit.damage) : 0;
        ++f.hits; f.hitstop = config_.attacker_hitstop_frames; target.hitstop = config_.defender_hitstop_frames;
        if (hit.knockback > 0) target.x = std::clamp(target.x + (p == 0 ? 1.0 : -1.0)*hit.knockback,
            config_.hurtbox_width / 2.0, static_cast<double>(config_.arena_width)-config_.hurtbox_width / 2.0);
        f.pending = false; f.active_left = 0; f.recovery = f.action == Action::Hand ? config_.hand_recovery_frames : config_.foot_recovery_frames;
        emit(hit.blocked ? Event::AttackBlocked : Event::AttackConnected, static_cast<std::uint8_t>(p), hit.damage, hit.counter_damage, f.combo);
        if (hit.counter_damage > 0) {
            f.hp = f.hp > hit.counter_damage ? static_cast<std::uint16_t>(f.hp-hit.counter_damage) : 0;
            emit(Event::CounterConnected, static_cast<std::uint8_t>(1u-p), 0, hit.counter_damage, target.combo);
        }
    }
}
void CombatEngine::step_frame() {
    if (!active_ || finished_) return;
    const auto& current = schedule_[cell_];
    if (micro_step_ < current.step_count && frame_in_cell_ >= current.step_start_frames[micro_step_]) {
        start_micro_move(); ++micro_step_;
    }
    move_fighters(); resolve_attacks(); ++frame_; ++frame_in_cell_;
    if (fighters_[0].hp == 0 || fighters_[1].hp == 0) { active_ = false; finished_ = true; emit(Event::RoundFinished); }
    else if (frame_in_cell_ >= current.duration_frames) {
        emit(Event::CellFinished);
        if (cell_ == 7) { active_ = false; finished_ = true; emit(Event::RoundFinished); }
        else { ++cell_; start_cell(); }
    }
    update_checksum();
}
void CombatEngine::emit(Event type, std::uint8_t attacker, std::uint16_t damage, std::uint16_t counter, Combo combo) {
    events_.push_back({type, frame_, cell_, micro_step_, attacker, damage, counter, combo});
}
void CombatEngine::update_checksum() noexcept {
    std::uint32_t hash = 2166136261u;
    hash_integer(hash, frame_); hash_integer(hash, cell_); hash_integer(hash, micro_step_);
    hash_integer(hash, frame_in_cell_); hash_integer(hash, rng_);
    hash_integer(hash, static_cast<std::uint8_t>(active_)); hash_integer(hash, static_cast<std::uint8_t>(finished_));
    for (const auto& f : fighters_) {
        hash_integer(hash, f.hp); hash_integer(hash, fixed_milli(f.x)); hash_integer(hash, fixed_milli(f.jump_y));
        hash_integer(hash, f.hitstop); hash_integer(hash, f.startup); hash_integer(hash, f.active_left);
        hash_integer(hash, f.recovery); hash_integer(hash, f.backdash); hash_integer(hash, f.hits);
        hash_integer(hash, static_cast<std::uint8_t>(f.action)); hash_integer(hash, static_cast<std::uint8_t>(f.combo));
        hash_integer(hash, static_cast<std::uint8_t>(f.guarding)); hash_integer(hash, static_cast<std::uint8_t>(f.airborne));
        hash_integer(hash, static_cast<std::uint8_t>(f.pending));
    }
    checksum_ = hash;
}
Snapshot CombatEngine::snapshot() const noexcept {
    Snapshot out{}; out.global_frame = frame_; out.cell_index = cell_; out.micro_step = micro_step_;
    out.active = active_; out.finished = finished_; out.checksum = checksum_;
    for (std::size_t p = 0; p < 2; ++p) {
        const auto& f = fighters_[p]; auto& row = out.players[p];
        row.hp = f.hp; row.x = f.x; row.y = f.jump_y; row.action = f.action; row.combo = f.combo;
        row.guarding = f.guarding; row.airborne = f.airborne; row.hitstop_frames = f.hitstop; row.successful_hits = f.hits;
    }
    return out;
}
namespace {
const char* audio_event_name(Event value) noexcept {
    switch (value) {
        case Event::RoundStarted: return "RoundStarted";
        case Event::CellStarted: return "CellStarted";
        case Event::MicroMoveStarted: return "MicroMoveStarted";
        case Event::AttackConnected: return "AttackConnected";
        case Event::AttackBlocked: return "AttackBlocked";
        case Event::CounterConnected: return "CounterConnected";
        case Event::CellFinished: return "CellFinished";
        case Event::RoundFinished: return "RoundFinished";
    }
    return "Unknown";
}
const char* audio_combo_name(Combo value) noexcept {
    switch (value) {
        case Combo::None: return "COMBO_NONE";
        case Combo::CrushRift: return "COMBO_CRUSH_RIFT";
        case Combo::SweepShift: return "COMBO_SWEEP_SHIFT";
        case Combo::IronCounter: return "COMBO_IRON_COUNTER";
        case Combo::ChainStorm: return "COMBO_CHAIN_STORM";
        case Combo::HighWall: return "COMBO_HIGH_WALL";
        case Combo::SnapParry: return "COMBO_SNAP_PARRY";
    }
    return "COMBO_NONE";
}
}

bool write_audio_request_json(const CombatEngine& engine, std::ostream& output,
                              std::uint32_t sample_rate, std::uint16_t tail_milliseconds) {
    if (sample_rate < 8000u || sample_rate > 192000u ||
        tail_milliseconds < 20u || tail_milliseconds > 2000u) return false;
    output << "{\n"
           << "  \"Seed\": " << engine.config().seed << ",\n"
           << "  \"SampleRate\": " << sample_rate << ",\n"
           << "  \"TailMilliseconds\": " << tail_milliseconds << ",\n"
           << "  \"Events\": [\n";
    const auto& events = engine.events();
    for (std::size_t index = 0; index < events.size(); ++index) {
        const auto& item = events[index];
        const char* event_name = audio_event_name(item.type);
        if (event_name[0] == 'U') return false;
        output << "    { \"Frame\": " << item.frame
               << ", \"Type\": \"" << event_name
               << "\", \"Player\": " << static_cast<unsigned>(item.attacker)
               << ", \"Damage\": " << item.damage
               << ", \"CounterDamage\": " << item.counter_damage
               << ", \"Combo\": \"" << audio_combo_name(item.combo) << "\" }";
        if (index + 1u != events.size()) output << ',';
        output << '\n';
    }
    output << "  ]\n}\n";
    return output.good();
}
} // namespace potreby::combat
