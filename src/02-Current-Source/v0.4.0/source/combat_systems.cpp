#include "combat_systems.hpp"

#include <algorithm>
#include <limits>

namespace potreby {
namespace {
constexpr std::uint64_t kFnvPrime = 1099511628211ull;

void hash_u64(std::uint64_t& hash, std::uint64_t value) noexcept
{
    for (unsigned int byte = 0; byte < 8; ++byte) {
        hash ^= static_cast<std::uint8_t>(value & 0xffu);
        hash *= kFnvPrime;
        value >>= 8;
    }
}
} // namespace

bool CombatInputBuffer::valid_command(BufferedCombatCommand command) noexcept
{
    return command == BufferedCombatCommand::Hand ||
           command == BufferedCombatCommand::Foot ||
           command == BufferedCombatCommand::Guard;
}

bool CombatInputBuffer::valid_priority(InputPriority priority) noexcept
{
    return priority == InputPriority::Background || priority == InputPriority::Normal ||
           priority == InputPriority::Defensive || priority == InputPriority::Emergency;
}

bool CombatInputBuffer::submit(BufferedCombatCommand command, std::uint64_t tick,
                               InputPriority priority,
                               std::uint64_t debounce_ticks) noexcept
{
    if (!valid_command(command) || !valid_priority(priority)) return false;
    const auto command_index = static_cast<std::size_t>(command);
    if (has_last_command_[command_index]) {
        const auto previous_tick = last_command_ticks_[command_index];
        if (tick < previous_tick || tick - previous_tick < debounce_ticks) return false;
    }

    std::size_t destination = size_;
    if (size_ == kCapacity) {
        std::size_t lowest_index = 0;
        for (std::size_t index = 1; index < size_; ++index) {
            const auto candidate_priority = static_cast<std::uint8_t>(entries_[index].priority);
            const auto lowest_priority = static_cast<std::uint8_t>(entries_[lowest_index].priority);
            if (candidate_priority < lowest_priority ||
                (candidate_priority == lowest_priority &&
                 entries_[index].sequence < entries_[lowest_index].sequence)) {
                lowest_index = index;
            }
        }
        if (static_cast<std::uint8_t>(priority) <=
            static_cast<std::uint8_t>(entries_[lowest_index].priority)) {
            return false;
        }
        destination = lowest_index;
    } else {
        ++size_;
    }

    entries_[destination] = {command, tick, next_sequence_++, priority};
    last_command_ticks_[command_index] = tick;
    has_last_command_[command_index] = true;
    return true;
}

std::optional<BufferedCombatInput> CombatInputBuffer::pop(
    std::uint64_t current_tick, std::uint64_t max_age_ticks) noexcept
{
    for (std::size_t index = 0; index < size_;) {
        const auto submitted = entries_[index].submitted_tick;
        if (current_tick >= submitted && current_tick - submitted > max_age_ticks) {
            erase_at(index);
        } else {
            ++index;
        }
    }

    std::size_t selected = size_;
    for (std::size_t index = 0; index < size_; ++index) {
        if (entries_[index].submitted_tick > current_tick) continue;
        if (selected == size_) {
            selected = index;
            continue;
        }
        const auto candidate_priority = static_cast<std::uint8_t>(entries_[index].priority);
        const auto selected_priority = static_cast<std::uint8_t>(entries_[selected].priority);
        if (candidate_priority > selected_priority ||
            (candidate_priority == selected_priority &&
             (entries_[index].submitted_tick < entries_[selected].submitted_tick ||
              (entries_[index].submitted_tick == entries_[selected].submitted_tick &&
               entries_[index].sequence < entries_[selected].sequence)))) {
            selected = index;
        }
    }

    if (selected == size_) return std::nullopt;
    const auto result = entries_[selected];
    erase_at(selected);
    return result;
}

void CombatInputBuffer::erase_at(std::size_t index) noexcept
{
    if (index >= size_) return;
    for (std::size_t next = index + 1; next < size_; ++next) {
        entries_[next - 1] = entries_[next];
    }
    --size_;
    entries_[size_] = {};
}

void CombatInputBuffer::clear() noexcept
{
    entries_.fill({});
    last_command_ticks_.fill(0);
    has_last_command_.fill(false);
    size_ = 0;
    next_sequence_ = 1;
}

std::size_t CombatInputBuffer::size() const noexcept { return size_; }
bool CombatInputBuffer::empty() const noexcept { return size_ == 0; }

std::uint64_t CombatInputBuffer::digest() const noexcept
{
    std::uint64_t hash = 14695981039346656037ull;
    hash_u64(hash, static_cast<std::uint64_t>(size_));
    hash_u64(hash, next_sequence_);
    for (std::size_t index = 0; index < size_; ++index) {
        const auto& entry = entries_[index];
        hash_u64(hash, static_cast<std::uint64_t>(entry.command));
        hash_u64(hash, entry.submitted_tick);
        hash_u64(hash, entry.sequence);
        hash_u64(hash, static_cast<std::uint64_t>(entry.priority));
    }
    for (std::size_t index = 0; index < has_last_command_.size(); ++index) {
        hash_u64(hash, has_last_command_[index] ? 1u : 0u);
        hash_u64(hash, last_command_ticks_[index]);
    }
    return hash;
}

void CombatTelemetry::reset() noexcept
{
    data_ = {};
    action_counts_.fill(0);
    action_damage_.fill(0);
    hit_count_ = 0;
    block_count_ = 0;
    whiff_count_ = 0;
    total_damage_ = 0;
}

void CombatRuntimeTelemetry::record_frame(int distance_units) noexcept
{
    if (distance_units < 0) return;
    if (data_.frames == 0) {
        data_.minimum_distance = distance_units;
        data_.maximum_distance = distance_units;
    } else {
        data_.minimum_distance = std::min(data_.minimum_distance, distance_units);
        data_.maximum_distance = std::max(data_.maximum_distance, distance_units);
    }
    ++data_.frames;
    data_.distance_sum += static_cast<std::uint64_t>(distance_units);
    data_.average_distance = static_cast<int>(data_.distance_sum / data_.frames);
}

void CombatRuntimeTelemetry::record_event(CombatTelemetryEvent event, int damage) noexcept
{
    switch (event) {
    case CombatTelemetryEvent::AttackStarted:
        ++data_.attacks;
        break;
    case CombatTelemetryEvent::HitConnected:
        ++data_.hits;
        if (damage > 0) {
            data_.total_damage += static_cast<std::uint64_t>(damage);
            data_.maximum_hit_damage = std::max(data_.maximum_hit_damage, damage);
        }
        break;
    case CombatTelemetryEvent::AttackBlocked:
        ++data_.blocks;
        break;
    case CombatTelemetryEvent::CounterConnected:
        ++data_.counters;
        if (damage > 0) {
            data_.total_damage += static_cast<std::uint64_t>(damage);
            data_.maximum_hit_damage = std::max(data_.maximum_hit_damage, damage);
        }
        break;
    case CombatTelemetryEvent::Cancelled:
        ++data_.cancellations;
        break;
    case CombatTelemetryEvent::InputDropped:
        ++data_.dropped_inputs;
        break;
    }
}

void CombatRuntimeTelemetry::record_input_delay(std::uint64_t ticks) noexcept
{
    if (data_.input_delay_ticks <= std::numeric_limits<std::uint64_t>::max() - ticks) {
        data_.input_delay_ticks += ticks;
    }
    ++data_.input_samples;
    data_.maximum_input_delay_ticks = std::max(data_.maximum_input_delay_ticks, ticks);
}

CombatTelemetrySnapshot CombatRuntimeTelemetry::snapshot() const noexcept { return data_; }

void CombatFrameJournal::reset() noexcept
{
    records_.fill({});
    head_ = 0;
    size_ = 0;
    total_records_ = 0;
    last_tick_ = 0;
    digest_ = 14695981039346656037ull;
}

bool CombatFrameJournal::append(std::uint64_t tick, std::uint64_t state_hash) noexcept
{
    if (tick == 0 || tick <= last_tick_) return false;
    std::uint64_t next_digest = digest_;
    hash_u64(next_digest, tick);
    hash_u64(next_digest, state_hash);

    const std::size_t slot = (head_ + size_) % kCapacity;
    records_[slot] = {tick, state_hash, next_digest};
    if (size_ < kCapacity) {
        ++size_;
    } else {
        head_ = (head_ + 1) % kCapacity;
    }
    digest_ = next_digest;
    last_tick_ = tick;
    ++total_records_;
    return true;
}

std::optional<CombatFrameRecord> CombatFrameJournal::record_at(
    std::size_t chronological_index) const noexcept
{
    if (chronological_index >= size_) return std::nullopt;
    const auto slot = (head_ + chronological_index) % kCapacity;
    return records_[slot];
}

std::size_t CombatFrameJournal::retained_size() const noexcept { return size_; }
std::uint64_t CombatFrameJournal::total_records() const noexcept { return total_records_; }
std::uint64_t CombatFrameJournal::digest() const noexcept { return digest_; }
std::uint64_t CombatFrameJournal::last_tick() const noexcept { return last_tick_; }

} // namespace potreby
