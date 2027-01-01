#include "combat_systems.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_priority_and_fifo_order()
{
    CombatInputBuffer buffer;
    require(buffer.submit(BufferedCombatCommand::Hand, 10, InputPriority::Normal),
            "The first command should enter the buffer");
    require(buffer.submit(BufferedCombatCommand::Foot, 11, InputPriority::Defensive),
            "A distinct command should enter the buffer");
    require(buffer.submit(BufferedCombatCommand::Guard, 11, InputPriority::Emergency),
            "A high-priority defensive command should enter the buffer");

    const auto first = buffer.pop(11);
    require(first && first->command == BufferedCombatCommand::Guard,
            "Emergency input must be consumed before lower-priority commands");
    const auto second = buffer.pop(11);
    require(second && second->command == BufferedCombatCommand::Foot,
            "The remaining defensive command should be consumed next");
    const auto third = buffer.pop(11);
    require(third && third->command == BufferedCombatCommand::Hand,
            "Equal-priority commands must preserve FIFO order");
    require(buffer.empty(), "Consuming the queue should leave it empty");
}

void test_debounce_and_expiry()
{
    CombatInputBuffer buffer;
    require(buffer.submit(BufferedCombatCommand::Hand, 20),
            "Initial hand input should be accepted");
    require(!buffer.submit(BufferedCombatCommand::Hand, 21),
            "Repeated input inside the debounce window should be rejected");
    require(buffer.submit(BufferedCombatCommand::Hand, 22),
            "Repeated input after the debounce window should be accepted");
    const auto expired = buffer.pop(31, 8);
    require(!expired && buffer.empty(), "Expired inputs must never be executed");
}

void test_full_queue_only_evicts_lower_priority()
{
    CombatInputBuffer buffer;
    for (std::uint64_t tick = 1; tick <= CombatInputBuffer::kCapacity; ++tick) {
        const auto command = static_cast<BufferedCombatCommand>((tick - 1) % 3);
        require(buffer.submit(command, tick, InputPriority::Normal, 0),
                "The fixed-capacity queue should accept entries while space remains");
    }
    require(!buffer.submit(BufferedCombatCommand::Hand, 40, InputPriority::Normal, 0),
            "A full queue must reject an equal-priority replacement");
    require(buffer.submit(BufferedCombatCommand::Guard, 41, InputPriority::Emergency, 0),
            "A full queue may evict a lower-priority input for an emergency command");
    require(buffer.size() == CombatInputBuffer::kCapacity,
            "Replacing a queue entry must not change its bounded capacity");
}

void test_telemetry_uses_integer_frame_metrics()
{
    CombatTelemetry telemetry;
    telemetry.record_frame(80);
    telemetry.record_frame(120);
    telemetry.record_frame(100);
    telemetry.record_event(CombatTelemetryEvent::AttackStarted);
    telemetry.record_event(CombatTelemetryEvent::HitConnected, 75);
    telemetry.record_event(CombatTelemetryEvent::AttackBlocked);
    telemetry.record_event(CombatTelemetryEvent::CounterConnected, 30);
    telemetry.record_input_delay(3);
    telemetry.record_input_delay(5);

    const auto report = telemetry.snapshot();
    require(report.frames == 3 && report.average_distance == 100,
            "Average distance should be derived from deterministic integer samples");
    require(report.minimum_distance == 80 && report.maximum_distance == 120,
            "Telemetry should preserve minimum and maximum range");
    require(report.attacks == 1 && report.hits == 1 && report.blocks == 1 &&
            report.counters == 1 && report.total_damage == 105,
            "Combat event totals should aggregate without losing event classes");
    require(report.input_samples == 2 && report.input_delay_ticks == 8 &&
            report.maximum_input_delay_ticks == 5,
            "Input-delay telemetry should preserve total and peak latency");
}

void test_frame_journal_is_monotonic_and_bounded()
{
    CombatFrameJournal journal;
    require(!journal.append(0, 111), "Tick zero is not a valid completed frame");
    require(journal.append(1, 111), "The first frame should be recorded");
    require(!journal.append(1, 222), "Duplicate ticks must be rejected");
    require(!journal.append(0, 222), "Out-of-order ticks must be rejected");
    for (std::uint64_t tick = 2; tick <= CombatFrameJournal::kCapacity + 3; ++tick) {
        require(journal.append(tick, tick * 17), "Increasing frame ticks should append");
    }
    require(journal.retained_size() == CombatFrameJournal::kCapacity,
            "The frame ring must remain bounded");
    require(journal.total_records() == CombatFrameJournal::kCapacity + 3,
            "The rolling digest should count all recorded frames");
    const auto oldest = journal.record_at(0);
    const auto newest = journal.record_at(journal.retained_size() - 1);
    require(oldest && oldest->tick == 4, "The ring should evict the oldest completed frames");
    require(newest && newest->tick == CombatFrameJournal::kCapacity + 3,
            "The newest frame should remain available");
    require(journal.digest() != 14695981039346656037ull,
            "A populated journal should have a non-empty rolling digest");
}

void test_identical_frame_journals_have_identical_digests()
{
    CombatFrameJournal left;
    CombatFrameJournal right;
    for (std::uint64_t tick = 1; tick <= 120; ++tick) {
        const std::uint64_t state = (tick * 0x9e3779b97f4a7c15ull) ^ (tick >> 2);
        require(left.append(tick, state) && right.append(tick, state),
                "Identical deterministic frames should be accepted");
    }
    require(left.digest() == right.digest(),
            "The same ordered frame hashes must produce the same replay digest");
}

} // namespace

int main()
{
    try {
        test_priority_and_fifo_order();
        test_debounce_and_expiry();
        test_full_queue_only_evicts_lower_priority();
        test_telemetry_uses_integer_frame_metrics();
        test_frame_journal_is_monotonic_and_bounded();
        test_identical_frame_journals_have_identical_digests();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All combat systems tests passed.\n";
    return 0;
}
