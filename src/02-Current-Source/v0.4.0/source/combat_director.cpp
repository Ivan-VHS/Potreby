#include "combat_director.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace potreby {
namespace {
constexpr std::uint32_t kFallbackSeed = 0x6d2b79f5u;
constexpr std::uint16_t kMinimumDamageScale = 750;
constexpr std::uint16_t kMaximumDamageScale = 1250;
constexpr std::uint8_t kMaximumCancelWindow = 2;
constexpr std::uint32_t kSnapshotMagic = 0x42525450u; // "PTRB" in little-endian bytes.

std::uint32_t next_random(std::uint32_t& state) noexcept
{
    if (state == 0) state = kFallbackSeed;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}

std::size_t action_index(CombatAction action) noexcept
{
    return static_cast<std::size_t>(action);
}

std::array<std::uint16_t, 3> normalize_weights(const std::array<std::int32_t, 3>& raw) noexcept
{
    std::array<std::uint16_t, 3> normalized{};
    const std::int32_t total = std::accumulate(raw.begin(), raw.end(), 0);
    if (total <= 0) return {{334, 333, 333}};

    std::array<std::int32_t, 3> remainders{};
    std::int32_t assigned = 0;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const std::int32_t scaled = std::max(0, raw[i]) * 1000;
        normalized[i] = static_cast<std::uint16_t>(scaled / total);
        remainders[i] = scaled % total;
        assigned += normalized[i];
    }
    while (assigned < 1000) {
        const auto best = static_cast<std::size_t>(
            std::distance(remainders.begin(), std::max_element(remainders.begin(), remainders.end())));
        ++normalized[best];
        remainders[best] = -1;
        ++assigned;
    }
    return normalized;
}

void append_u8(std::vector<std::uint8_t>& out, std::uint8_t value)
{
    out.push_back(value);
}

void append_u16(std::vector<std::uint8_t>& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value & 0xffu));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xffu));
}

void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xffu));
}

void append_u64(std::vector<std::uint8_t>& out, std::uint64_t value)
{
    for (unsigned shift = 0; shift < 64; shift += 8)
        out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xffu));
}

void append_i32(std::vector<std::uint8_t>& out, std::int32_t value)
{
    append_u32(out, static_cast<std::uint32_t>(value));
}

class ByteReader {
public:
    explicit ByteReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool u8(std::uint8_t& value) noexcept
    {
        if (offset_ + 1 > bytes_.size()) return false;
        value = bytes_[offset_++];
        return true;
    }
    bool u16(std::uint16_t& value) noexcept
    {
        std::uint8_t a = 0, b = 0;
        if (!u8(a) || !u8(b)) return false;
        value = static_cast<std::uint16_t>(a | (static_cast<std::uint16_t>(b) << 8));
        return true;
    }
    bool u32(std::uint32_t& value) noexcept
    {
        value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8) {
            std::uint8_t part = 0;
            if (!u8(part)) return false;
            value |= static_cast<std::uint32_t>(part) << shift;
        }
        return true;
    }
    bool u64(std::uint64_t& value) noexcept
    {
        value = 0;
        for (unsigned shift = 0; shift < 64; shift += 8) {
            std::uint8_t part = 0;
            if (!u8(part)) return false;
            value |= static_cast<std::uint64_t>(part) << shift;
        }
        return true;
    }
    bool i32(std::int32_t& value) noexcept
    {
        std::uint32_t raw = 0;
        if (!u32(raw)) return false;
        value = static_cast<std::int32_t>(raw);
        return true;
    }
    [[nodiscard]] std::size_t offset() const noexcept { return offset_; }

private:
    std::span<const std::uint8_t> bytes_;
    std::size_t offset_ = 0;
};

std::uint32_t checksum(std::span<const std::uint8_t> bytes) noexcept
{
    std::uint32_t value = 2166136261u;
    for (const std::uint8_t byte : bytes) {
        value ^= byte;
        value *= 16777619u;
    }
    return value;
}

void append_bridge(std::vector<std::uint8_t>& out, const PlannedRound& round)
{
    append_u32(out, round.bridge.seed);
    append_i32(out, round.bridge.meter_remaining);
    append_u8(out, round.bridge.repeated_action_count);
    append_u16(out, round.bridge.damage_scaling_permille);
    append_u8(out, round.bridge.next_slot);
    append_u32(out, round.bridge.random_state);
    append_u8(out, round.plan.locked ? 1u : 0u);
    for (const CellSlot& slot : round.plan.cells) {
        append_u8(out, static_cast<std::uint8_t>(slot.action));
        append_u16(out, slot.randomizer_weight_permille);
        append_u8(out, slot.cancel_window_ticks);
        append_u8(out, slot.forced_reversal ? 1u : 0u);
    }
}

bool read_bridge(ByteReader& reader, PlannedRound& round) noexcept
{
    std::uint8_t locked = 0;
    if (!reader.u32(round.bridge.seed) || !reader.i32(round.bridge.meter_remaining) ||
        !reader.u8(round.bridge.repeated_action_count) ||
        !reader.u16(round.bridge.damage_scaling_permille) ||
        !reader.u8(round.bridge.next_slot) || !reader.u32(round.bridge.random_state) ||
        !reader.u8(locked)) return false;
    if (locked > 1) return false;
    round.plan.locked = locked != 0;
    for (CellSlot& slot : round.plan.cells) {
        std::uint8_t action = 0;
        std::uint8_t reversal = 0;
        if (!reader.u8(action) || !reader.u16(slot.randomizer_weight_permille) ||
            !reader.u8(slot.cancel_window_ticks) || !reader.u8(reversal)) return false;
        if (action > static_cast<std::uint8_t>(CombatAction::Guard) || reversal > 1) return false;
        slot.action = static_cast<CombatAction>(action);
        slot.forced_reversal = reversal != 0;
    }
    return true;
}

} // namespace

PlannedRound CombatPlanDirector::from_actions(
    const std::array<CombatAction, kCombatCellCount>& actions,
    std::uint32_t seed, std::int32_t meter,
    std::uint16_t damage_scaling_permille)
{
    PlannedRound result{};
    result.bridge.seed = seed == 0 ? kDefaultCombatSeed : seed;
    result.bridge.random_state = result.bridge.seed;
    result.bridge.meter_remaining = std::clamp(meter, 0, 1000);
    result.bridge.damage_scaling_permille = std::clamp(
        damage_scaling_permille, kMinimumDamageScale, kMaximumDamageScale);
    for (std::size_t i = 0; i < actions.size(); ++i) {
        if (!valid_action(actions[i])) throw std::invalid_argument("Unknown action in combat plan");
        result.plan.cells[i] = {actions[i], 1000, 0, false};
    }
    result.plan.locked = true;
    return result;
}

PlannedRound CombatPlanDirector::make_cpu_plan(const PlanContext& context,
                                                RoundBridge bridge)
{
    if (context.difficulty < 1 || context.difficulty > 3 ||
        context.distance_units < 0 || context.distance_units > 100000 ||
        context.meter < 0 || context.meter > 1000 ||
        context.stamina < 0 || context.stamina > 100) {
        throw std::invalid_argument("Invalid CPU plan context");
    }
    for (const CombatAction action : context.opponent_plan) {
        if (!valid_action(action)) throw std::invalid_argument("Invalid opponent action in CPU context");
    }
    if (bridge.seed == 0) bridge.seed = kDefaultCombatSeed;
    if (bridge.random_state == 0) bridge.random_state = bridge.seed;
    bridge.meter_remaining = std::clamp(context.meter, 0, 1000);
    bridge.damage_scaling_permille = std::clamp(
        bridge.damage_scaling_permille, kMinimumDamageScale, kMaximumDamageScale);

    std::array<std::int32_t, 3> opponent_counts{};
    for (const CombatAction action : context.opponent_plan)
        ++opponent_counts[action_index(action)];
    const auto dominant_it = std::max_element(opponent_counts.begin(), opponent_counts.end());
    const auto dominant = static_cast<CombatAction>(std::distance(opponent_counts.begin(), dominant_it));
    const CombatAction counter = dominant == CombatAction::Hand ? CombatAction::Guard :
        dominant == CombatAction::Foot ? CombatAction::Hand : CombatAction::Foot;

    std::array<std::int32_t, 3> base_weights{{360, 340, 300}};
    if (context.distance_units < 96) {
        base_weights[0] += 180;
        base_weights[1] -= 90;
        base_weights[2] -= 90;
    } else if (context.distance_units > 220) {
        base_weights[0] -= 100;
        base_weights[1] += 150;
        base_weights[2] -= 50;
    } else {
        base_weights[1] += 45;
        base_weights[2] -= 25;
    }
    if (context.opponent_attacking) base_weights[2] += 180;

    const std::int32_t read_bonus = context.difficulty == 1 ? 0 :
        context.difficulty == 2 ? 90 : 180;
    base_weights[action_index(counter)] += read_bonus;
    if (context.difficulty == 3 && opponent_counts[action_index(dominant)] >= 4)
        base_weights[action_index(counter)] += 90;
    if (context.stamina < 20) {
        base_weights[2] += 120;
        base_weights[1] -= 60;
        base_weights[0] -= 60;
    }

    PlannedRound result{};
    result.bridge = bridge;
    CombatAction previous = CombatAction::Guard;
    std::uint8_t repeat_count = 0;
    for (std::size_t slot_index = 0; slot_index < kCombatCellCount; ++slot_index) {
        std::array<std::int32_t, 3> weights = base_weights;
        const CombatAction predicted = context.opponent_plan[slot_index];
        if (context.difficulty >= 2) {
            if (predicted == CombatAction::Hand) weights[action_index(CombatAction::Guard)] += 110;
            else if (predicted == CombatAction::Foot) weights[action_index(CombatAction::Hand)] += 110;
            else weights[action_index(CombatAction::Foot)] += 110;
        }
        // repeat_count == 1 means the previous two slots already match.
        // Remove that action entirely so a third identical choice is impossible.
        if (repeat_count >= 1) weights[action_index(previous)] = 0;
        for (auto& weight : weights) weight = std::max(0, weight);
        if (std::accumulate(weights.begin(), weights.end(), 0) == 0)
            weights = {{334, 333, 333}};

        const auto normalized = normalize_weights(weights);
        const std::uint32_t roll = next_random(result.bridge.random_state) % 1000u;
        std::uint32_t cumulative = 0;
        std::size_t selected = 2;
        for (std::size_t action = 0; action < normalized.size(); ++action) {
            cumulative += normalized[action];
            if (roll < cumulative) {
                selected = action;
                break;
            }
        }
        const auto action = static_cast<CombatAction>(selected);
        const std::uint8_t cancel_window =
            context.stamina >= 40 && context.difficulty >= 2 && slot_index > 0 && action != previous
                ? kMaximumCancelWindow : 0;
        const bool forced_reversal = action == CombatAction::Guard &&
            context.difficulty >= 2 && predicted != CombatAction::Guard &&
            result.bridge.meter_remaining >= 80;
        result.plan.cells[slot_index] = {
            action, normalized[selected], cancel_window, forced_reversal
        };

        if (slot_index > 0 && action == previous)
            repeat_count = static_cast<std::uint8_t>(std::min<unsigned>(8u, repeat_count + 1u));
        else repeat_count = 0;
        previous = action;
        result.bridge.repeated_action_count = repeat_count;
        result.bridge.next_slot = static_cast<std::uint8_t>(slot_index + 1);
        const std::int32_t cost = (action == CombatAction::Hand ? 25 :
            action == CombatAction::Foot ? 40 : 0) + (forced_reversal ? 80 : 0);
        result.bridge.meter_remaining = std::max(0, result.bridge.meter_remaining - cost);
    }
    result.plan.locked = true;
    return result;
}

std::array<CombatAction, kCombatCellCount> CombatPlanDirector::actions(
    const CombatPlan& plan) noexcept
{
    std::array<CombatAction, kCombatCellCount> result{};
    for (std::size_t i = 0; i < result.size(); ++i) result[i] = plan.cells[i].action;
    return result;
}

bool CombatPlanDirector::valid_action(CombatAction action) noexcept
{
    return action == CombatAction::Hand || action == CombatAction::Foot ||
           action == CombatAction::Guard;
}

bool CombatPlanDirector::valid_plan(const CombatPlan& plan) noexcept
{
    if (!plan.locked) return false;
    for (const CellSlot& slot : plan.cells) {
        if (!valid_action(slot.action) || slot.randomizer_weight_permille > 1000 ||
            slot.cancel_window_ticks > kMaximumCancelWindow ||
            (slot.forced_reversal && slot.action != CombatAction::Guard)) return false;
    }
    return true;
}

bool CombatPlanDirector::valid_bridge(const RoundBridge& bridge) noexcept
{
    return bridge.meter_remaining >= 0 && bridge.meter_remaining <= 1000 &&
        bridge.repeated_action_count <= 8 &&
        bridge.damage_scaling_permille >= kMinimumDamageScale &&
        bridge.damage_scaling_permille <= kMaximumDamageScale && bridge.next_slot <= 8 &&
        bridge.random_state != 0;
}

bool CombatPlanDirector::valid_round(const PlannedRound& round) noexcept
{
    return valid_plan(round.plan) && valid_bridge(round.bridge);
}

FramePhase frame_phase_at(const FrameData& data, std::uint32_t elapsed_ticks) noexcept
{
    const std::uint32_t startup = data.startup_ticks;
    const std::uint32_t active_end = startup + data.active_ticks;
    const std::uint32_t total = active_end + data.recovery_ticks;
    if (elapsed_ticks >= total) return FramePhase::Neutral;
    if (elapsed_ticks < startup) return FramePhase::Startup;
    if (elapsed_ticks < active_end) return FramePhase::Active;
    return FramePhase::Recovery;
}

bool cancel_window_open(const FrameData& data, std::uint32_t elapsed_ticks,
                        bool has_buffered_input, bool changes_action) noexcept
{
    if (!has_buffered_input || !changes_action || data.cancel_window_ticks == 0 ||
        data.recovery_ticks == 0) return false;
    const std::uint32_t total = static_cast<std::uint32_t>(data.startup_ticks) +
        data.active_ticks + data.recovery_ticks;
    const std::uint32_t window = std::min<std::uint32_t>(data.cancel_window_ticks,
                                                         data.recovery_ticks);
    return elapsed_ticks >= total - window && elapsed_ticks < total;
}

std::optional<CollisionContact> detect_collision(const CollisionBox& first,
                                                  const CollisionBox& second) noexcept
{
    if (first.left >= first.right || first.top >= first.bottom ||
        second.left >= second.right || second.top >= second.bottom) return std::nullopt;
    const std::int32_t overlap_x = std::min(first.right, second.right) -
                                   std::max(first.left, second.left);
    const std::int32_t overlap_y = std::min(first.bottom, second.bottom) -
                                   std::max(first.top, second.top);
    if (overlap_x <= 0 || overlap_y <= 0) return std::nullopt;
    const std::int64_t center_first_x = static_cast<std::int64_t>(first.left) + first.right;
    const std::int64_t center_second_x = static_cast<std::int64_t>(second.left) + second.right;
    const std::int64_t center_first_y = static_cast<std::int64_t>(first.top) + first.bottom;
    const std::int64_t center_second_y = static_cast<std::int64_t>(second.top) + second.bottom;
    if (overlap_x <= overlap_y) {
        const std::int8_t normal = center_first_x <= center_second_x ? 1 : -1;
        return CollisionContact{normal, 0, overlap_x};
    }
    const std::int8_t normal = center_first_y <= center_second_y ? 1 : -1;
    return CollisionContact{0, normal, overlap_y};
}

LensProfile make_lens_profile(LensProfileKind kind) noexcept
{
    if (kind == LensProfileKind::Industar)
        return {kind, 780, 860, 190, 2};
    return {LensProfileKind::Helios, 720, 900, 150, 1};
}

ImpactOpticsCue make_impact_optics_cue(const LensProfile& profile,
                                        std::uint16_t severity_permille,
                                        bool knockdown) noexcept
{
    const auto severity = std::min<std::uint16_t>(severity_permille, 1000);
    ImpactOpticsCue cue{};
    cue.enable_bokeh = knockdown || severity >= profile.bokeh_knockdown_threshold_permille;
    cue.vignette_radius_permille = std::clamp<std::uint16_t>(
        profile.vignette_radius_permille, std::uint16_t{700}, std::uint16_t{1000});
    cue.vignette_strength_permille = static_cast<std::uint16_t>(
        static_cast<std::uint32_t>(profile.vignette_strength_permille) * severity / 1000u);
    cue.chromatic_shift_pixels = severity >= 600
        ? static_cast<std::uint8_t>(std::min<unsigned>(profile.chromatic_shift_limit_pixels, 2u))
        : 0;
    return cue;
}

void CombatBalanceTelemetry::record_choice(CombatAction action) noexcept
{
    if (!CombatPlanDirector::valid_action(action)) return;
    ++action_counts_[action_index(action)];
}

void CombatBalanceTelemetry::record_hit(CombatAction action, std::uint32_t damage) noexcept
{
    if (!CombatPlanDirector::valid_action(action)) return;
    ++hit_count_;
    action_damage_[action_index(action)] += damage;
    total_damage_ += damage;
}

void CombatBalanceTelemetry::record_block() noexcept { ++block_count_; }

void CombatBalanceTelemetry::record_whiff(CombatAction action) noexcept
{
    if (CombatPlanDirector::valid_action(action)) ++whiff_count_;
}

BalanceReport CombatBalanceTelemetry::report(std::uint16_t dominant_share_threshold_permille) const noexcept
{
    BalanceReport result{};
    result.hit_count = hit_count_;
    result.block_count = block_count_;
    result.whiff_count = whiff_count_;
    result.total_damage = total_damage_;
    result.selected_cells = std::accumulate(action_counts_.begin(), action_counts_.end(), 0u);
    const auto dominant = std::max_element(action_counts_.begin(), action_counts_.end());
    const auto dominant_index = static_cast<std::size_t>(
        std::distance(action_counts_.begin(), dominant));
    result.most_used_action = static_cast<CombatAction>(dominant_index);
    if (result.selected_cells > 0) {
        for (std::size_t i = 0; i < action_counts_.size(); ++i) {
            result.action_share_permille[i] = static_cast<std::uint16_t>(
                static_cast<std::uint64_t>(action_counts_[i]) * 1000u / result.selected_cells);
        }
        result.needs_review = result.action_share_permille[dominant_index] >
            std::min<std::uint16_t>(dominant_share_threshold_permille, 1000);
    }
    return result;
}

std::vector<std::uint8_t> serialize_snapshot(const RoundSnapshot& snapshot)
{
    if (snapshot.version != 1) throw std::invalid_argument("Unsupported Potreby snapshot version");
    for (std::size_t i = 0; i < snapshot.players.size(); ++i) {
        if (!CombatPlanDirector::valid_round(snapshot.players[i]) ||
            snapshot.health[i] < 0 || snapshot.health[i] > 100000)
            throw std::invalid_argument("Invalid Potreby snapshot state");
    }
    std::vector<std::uint8_t> bytes;
    bytes.reserve(160);
    append_u32(bytes, kSnapshotMagic);
    append_u32(bytes, snapshot.version);
    append_u64(bytes, snapshot.tick);
    append_i32(bytes, snapshot.health[0]);
    append_i32(bytes, snapshot.health[1]);
    append_bridge(bytes, snapshot.players[0]);
    append_bridge(bytes, snapshot.players[1]);
    append_u32(bytes, checksum(bytes));
    return bytes;
}

bool deserialize_snapshot(std::span<const std::uint8_t> bytes,
                          RoundSnapshot& snapshot, std::string* error) noexcept
{
    const auto fail = [error](const char* message) {
        if (error) *error = message;
        return false;
    };
    if (bytes.size() < 4 + 4 + 8 + 8 + 4) return fail("snapshot is truncated");
    const std::uint32_t stored_checksum =
        static_cast<std::uint32_t>(bytes[bytes.size() - 4]) |
        (static_cast<std::uint32_t>(bytes[bytes.size() - 3]) << 8) |
        (static_cast<std::uint32_t>(bytes[bytes.size() - 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[bytes.size() - 1]) << 24);
    if (checksum(bytes.first(bytes.size() - 4)) != stored_checksum)
        return fail("snapshot checksum mismatch");

    ByteReader reader(bytes.first(bytes.size() - 4));
    std::uint32_t magic = 0;
    RoundSnapshot candidate{};
    if (!reader.u32(magic) || !reader.u32(candidate.version) ||
        !reader.u64(candidate.tick) || !reader.i32(candidate.health[0]) ||
        !reader.i32(candidate.health[1])) return fail("snapshot header is truncated");
    if (magic != kSnapshotMagic) return fail("snapshot magic is invalid");
    if (candidate.version != 1) return fail("snapshot version is unsupported");
    if (!read_bridge(reader, candidate.players[0]) || !read_bridge(reader, candidate.players[1]))
        return fail("snapshot player data is truncated or malformed");
    if (reader.offset() != bytes.size() - 4) return fail("snapshot has unexpected trailing data");
    for (std::size_t i = 0; i < candidate.players.size(); ++i) {
        if (!CombatPlanDirector::valid_round(candidate.players[i]) ||
            candidate.health[i] < 0 || candidate.health[i] > 100000)
            return fail("snapshot contains invalid combat state");
    }
    snapshot = candidate;
    if (error) error->clear();
    return true;
}

} // namespace potreby
