#include "shot_timeline.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace potreby::cinema;

static void test_beat_aligned_shots_are_deterministic() {
    const std::vector<CombatCueEvent> events = {
        {1u, 0u, 1u, CombatEventKind::RoundStart, 10u},
        {2u, 30u, 1u, CombatEventKind::Movement, 20u},
        {3u, 45u, 2u, CombatEventKind::Hit, 90u},
        {4u, 90u, 2u, CombatEventKind::Knockout, 100u}
    };
    ShotGrid grid{120u, 4u};
    std::vector<ShotCue> first;
    std::vector<ShotCue> second;
    std::string error;

    assert(buildShotTimeline(events, grid, first, error));
    assert(buildShotTimeline(events, grid, second, error));
    assert(first.size() == events.size());
    assert(first == second);
    assert(first.front().kind == ShotKind::WideEstablish);
    assert(first[2].kind == ShotKind::ImpactCloseup);
    assert(first.back().kind == ShotKind::FinishHold);
    for (std::size_t i = 0; i < first.size(); ++i) {
        assert(first[i].event_id == events[i].event_id);
        assert(first[i].end_tick > first[i].start_tick);
        if (i + 1u < first.size()) assert(first[i].end_tick <= first[i + 1u].start_tick);
    }
}

static void test_invalid_grid_and_event_sequences_fail_closed() {
    std::vector<ShotCue> output;
    std::string error;
    const std::vector<CombatCueEvent> events = {
        {1u, 10u, 1u, CombatEventKind::Hit, 80u}
    };
    assert(!buildShotTimeline(events, ShotGrid{0u, 4u}, output, error));
    assert(output.empty());
    assert(!error.empty());

    const std::vector<CombatCueEvent> unsorted = {
        {1u, 20u, 1u, CombatEventKind::Hit, 80u},
        {2u, 10u, 2u, CombatEventKind::Block, 20u}
    };
    assert(!buildShotTimeline(unsorted, ShotGrid{120u, 4u}, output, error));

    const std::vector<CombatCueEvent> duplicate = {
        {1u, 10u, 1u, CombatEventKind::Hit, 80u},
        {1u, 20u, 2u, CombatEventKind::Block, 20u}
    };
    assert(!buildShotTimeline(duplicate, ShotGrid{120u, 4u}, output, error));
}

static void test_event_limit_and_shot_metadata() {
    std::vector<CombatCueEvent> events;
    for (std::uint32_t i = 0u; i < 130u; ++i) {
        events.push_back({i + 1u, static_cast<std::uint64_t>(i) * 15u, 1u,
                          CombatEventKind::Movement, 10u});
    }
    std::vector<ShotCue> output;
    std::string error;
    assert(!buildShotTimeline(events, ShotGrid{120u, 4u}, output, error));

    const std::vector<CombatCueEvent> special = {
        {7u, 30u, 2u, CombatEventKind::Special, 100u}
    };
    assert(buildShotTimeline(special, ShotGrid{120u, 4u}, output, error));
    assert(output.size() == 1u);
    assert(output[0].kind == ShotKind::ImpactCloseup);
    assert(output[0].focus_fighter_id == 2u);
}

int main() {
    test_beat_aligned_shots_are_deterministic();
    test_invalid_grid_and_event_sequences_fail_closed();
    test_event_limit_and_shot_metadata();
    std::cout << "Potreby shot timeline tests passed\n";
    return 0;
}
