#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace potreby {

// Forward declarations keep the shared telemetry core independent of the plan model.
enum class CombatAction : std::uint8_t;
struct BalanceReport;

enum class BufferedCombatCommand : std::uint8_t {
    Hand = 0,
    Foot = 1,
    Guard = 2
};

enum class InputPriority : std::uint8_t {
    Background = 0,
    Normal = 1,
    Defensive = 2,
    Emergency = 3
};

struct BufferedCombatInput {
    BufferedCombatCommand command = BufferedCombatCommand::Hand;
    std::uint64_t submitted_tick = 0;
    std::uint32_t sequence = 0;
    InputPriority priority = InputPriority::Normal;
};

// A small fixed-capacity, allocation-free frame buffer. Higher-priority inputs
// win; equal-priority inputs retain FIFO order. Stale inputs never execute.
class CombatInputBuffer {
public:
    static constexpr std::size_t kCapacity = 16;

    [[nodiscard]] bool submit(BufferedCombatCommand command,
                              std::uint64_t tick,
                              InputPriority priority = InputPriority::Normal,
                              std::uint64_t debounce_ticks = 2) noexcept;
    [[nodiscard]] std::optional<BufferedCombatInput> pop(
        std::uint64_t current_tick, std::uint64_t max_age_ticks = 8) noexcept;
    void clear() noexcept;

    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::uint64_t digest() const noexcept;

private:
    std::array<BufferedCombatInput, kCapacity> entries_{};
    std::array<std::uint64_t, 3> last_command_ticks_{};
    std::array<bool, 3> has_last_command_{};
    std::size_t size_ = 0;
    std::uint32_t next_sequence_ = 1;

    [[nodiscard]] static bool valid_command(BufferedCombatCommand command) noexcept;
    [[nodiscard]] static bool valid_priority(InputPriority priority) noexcept;
    void erase_at(std::size_t index) noexcept;
};

enum class CombatTelemetryEvent : std::uint8_t {
    AttackStarted,
    HitConnected,
    AttackBlocked,
    CounterConnected,
    Cancelled,
    InputDropped
};

struct CombatTelemetrySnapshot {
    std::uint64_t frames = 0;
    std::uint64_t attacks = 0;
    std::uint64_t hits = 0;
    std::uint64_t blocks = 0;
    std::uint64_t counters = 0;
    std::uint64_t cancellations = 0;
    std::uint64_t dropped_inputs = 0;
    std::uint64_t total_damage = 0;
    std::uint64_t input_delay_ticks = 0;
    std::uint64_t input_samples = 0;
    std::uint64_t maximum_input_delay_ticks = 0;
    std::uint64_t distance_sum = 0;
    int minimum_distance = 0;
    int maximum_distance = 0;
    int average_distance = 0;
    int maximum_hit_damage = 0;
};

// Integer-only counters keep the telemetry independent of wall-clock timing.
class CombatRuntimeTelemetry {
public:
    void reset() noexcept;
    void record_frame(int distance_units) noexcept;
    void record_event(CombatTelemetryEvent event, int damage = 0) noexcept;
    void record_input_delay(std::uint64_t ticks) noexcept;
    [[nodiscard]] CombatTelemetrySnapshot snapshot() const noexcept;

    // Plan-balance counters share this same instance with frame/input telemetry.
    void record_choice(CombatAction action) noexcept;
    void record_hit(CombatAction action, std::uint32_t damage) noexcept;
    void record_block() noexcept;
    void record_whiff(CombatAction action) noexcept;
    [[nodiscard]] BalanceReport report(
        std::uint16_t dominant_share_threshold_permille = 550) const noexcept;

private:
    CombatTelemetrySnapshot data_{};
    std::array<std::uint32_t, 3> action_counts_{};
    std::array<std::uint64_t, 3> action_damage_{};
    std::uint32_t hit_count_ = 0;
    std::uint32_t block_count_ = 0;
    std::uint32_t whiff_count_ = 0;
    std::uint64_t total_damage_ = 0;
};

struct CombatFrameRecord {
    std::uint64_t tick = 0;
    std::uint64_t state_hash = 0;
    std::uint64_t chain_hash = 0;
};

// Bounded frame history plus an unbounded rolling digest. The digest is useful
// for deterministic replay comparisons even after old records leave the ring.
class CombatFrameJournal {
public:
    static constexpr std::size_t kCapacity = 512;

    void reset() noexcept;
    [[nodiscard]] bool append(std::uint64_t tick, std::uint64_t state_hash) noexcept;
    [[nodiscard]] std::optional<CombatFrameRecord> record_at(
        std::size_t chronological_index) const noexcept;
    [[nodiscard]] std::size_t retained_size() const noexcept;
    [[nodiscard]] std::uint64_t total_records() const noexcept;
    [[nodiscard]] std::uint64_t digest() const noexcept;
    [[nodiscard]] std::uint64_t last_tick() const noexcept;

private:
    std::array<CombatFrameRecord, kCapacity> records_{};
    std::size_t head_ = 0;
    std::size_t size_ = 0;
    std::uint64_t total_records_ = 0;
    std::uint64_t last_tick_ = 0;
    std::uint64_t digest_ = 14695981039346656037ull;
};

} // namespace potreby
