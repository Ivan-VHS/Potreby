#include "shot_timeline.hpp"

#include <algorithm>
#include <limits>
#include <unordered_set>

namespace potreby::cinema {
namespace {

constexpr std::uint64_t kTicksPerMinute = 60u * 60u;
constexpr std::size_t kMaximumEvents = 128u;
constexpr std::uint32_t kMinimumBpm = 30u;
constexpr std::uint32_t kMaximumBpm = 300u;
constexpr std::uint8_t kMaximumSubdivisions = 16u;
constexpr std::uint64_t kMaximumEventTick = 1000000000u;

struct ShotShape {
    ShotKind kind;
    std::uint32_t beats;
};

bool shapeFor(CombatEventKind event, ShotShape& shape) {
    switch (event) {
    case CombatEventKind::RoundStart:
        shape = {ShotKind::WideEstablish, 4u};
        return true;
    case CombatEventKind::Movement:
        shape = {ShotKind::TwoShot, 2u};
        return true;
    case CombatEventKind::Hit:
    case CombatEventKind::Special:
        shape = {ShotKind::ImpactCloseup, 1u};
        return true;
    case CombatEventKind::Block:
        shape = {ShotKind::Medium, 1u};
        return true;
    case CombatEventKind::Knockout:
        shape = {ShotKind::FinishHold, 4u};
        return true;
    }
    return false;
}

bool gridTick(
    std::uint64_t subdivisionIndex,
    std::uint64_t denominator,
    std::uint64_t& tick
) {
    if (subdivisionIndex > (std::numeric_limits<std::uint64_t>::max() - denominator / 2u) /
                               kTicksPerMinute) {
        return false;
    }
    const auto numerator = subdivisionIndex * kTicksPerMinute + denominator / 2u;
    tick = numerator / denominator;
    return true;
}

bool quantizedStart(
    std::uint64_t eventTick,
    std::uint64_t denominator,
    std::uint64_t& subdivisionIndex,
    std::uint64_t& startTick
) {
    if (eventTick > (std::numeric_limits<std::uint64_t>::max() - kTicksPerMinute / 2u) /
                        denominator) {
        return false;
    }
    subdivisionIndex =
        (eventTick * denominator + kTicksPerMinute / 2u) / kTicksPerMinute;
    return gridTick(subdivisionIndex, denominator, startTick);
}

} // namespace

bool buildShotTimeline(
    const std::vector<CombatCueEvent>& events,
    const ShotGrid& grid,
    std::vector<ShotCue>& output,
    std::string& error
) {
    output.clear();
    error.clear();

    if (grid.bpm < kMinimumBpm || grid.bpm > kMaximumBpm ||
        grid.subdivisions_per_beat == 0u ||
        grid.subdivisions_per_beat > kMaximumSubdivisions) {
        error = "shot grid is outside the supported tempo/subdivision range";
        return false;
    }
    if (events.size() > kMaximumEvents) {
        error = "combat event count exceeds the bounded shot planner capacity";
        return false;
    }

    const std::uint64_t denominator =
        static_cast<std::uint64_t>(grid.bpm) * grid.subdivisions_per_beat;
    std::unordered_set<std::uint32_t> eventIds;
    eventIds.reserve(events.size());

    std::uint64_t previousTick = 0u;
    std::uint64_t previousGridTick = 0u;
    bool first = true;

    for (const auto& event : events) {
        if (event.event_id == 0u || event.fighter_id == 0u ||
            event.intensity > 100u || event.tick > kMaximumEventTick) {
            error = "combat event contains invalid identity, intensity, or timeline tick";
            output.clear();
            return false;
        }
        if (!eventIds.insert(event.event_id).second) {
            error = "combat event identifiers must be unique";
            output.clear();
            return false;
        }
        if (!first && event.tick <= previousTick) {
            error = "combat events must be strictly ordered by logical tick";
            output.clear();
            return false;
        }
        first = false;
        previousTick = event.tick;

        ShotShape shape{};
        if (!shapeFor(event.kind, shape)) {
            error = "combat event kind is not supported by the shot planner";
            output.clear();
            return false;
        }

        std::uint64_t subdivisionIndex = 0u;
        std::uint64_t startTick = 0u;
        if (!quantizedStart(event.tick, denominator, subdivisionIndex, startTick)) {
            error = "shot start tick overflow";
            output.clear();
            return false;
        }
        if (!output.empty() && startTick <= previousGridTick) {
            error = "two combat events quantize to the same shot-grid position";
            output.clear();
            return false;
        }

        const std::uint64_t durationSubdivisions =
            static_cast<std::uint64_t>(shape.beats) * grid.subdivisions_per_beat;
        if (subdivisionIndex > std::numeric_limits<std::uint64_t>::max() -
                                   durationSubdivisions) {
            error = "shot duration index overflow";
            output.clear();
            return false;
        }
        std::uint64_t endTick = 0u;
        if (!gridTick(subdivisionIndex + durationSubdivisions, denominator, endTick) ||
            endTick <= startTick) {
            error = "shot duration is below one logical tick or overflowed";
            output.clear();
            return false;
        }

        output.push_back({event.event_id, event.fighter_id, startTick, endTick, shape.kind});
        previousGridTick = startTick;
    }

    for (std::size_t index = 0u; index + 1u < output.size(); ++index) {
        if (output[index].end_tick > output[index + 1u].start_tick) {
            output[index].end_tick = output[index + 1u].start_tick;
        }
        if (output[index].end_tick <= output[index].start_tick) {
            error = "shot grid produced an empty or overlapping cut";
            output.clear();
            return false;
        }
    }
    return true;
}

} // namespace potreby::cinema
