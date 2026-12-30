#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace potreby::cinema {

enum class CombatEventKind : std::uint8_t {
    RoundStart,
    Movement,
    Hit,
    Block,
    Special,
    Knockout
};

enum class ShotKind : std::uint8_t {
    WideEstablish,
    TwoShot,
    Medium,
    ImpactCloseup,
    FinishHold
};

struct CombatCueEvent {
    std::uint32_t event_id{};
    std::uint64_t tick{};
    std::uint32_t fighter_id{};
    CombatEventKind kind{CombatEventKind::Movement};
    std::uint8_t intensity{};

    friend bool operator==(const CombatCueEvent&, const CombatCueEvent&) = default;
};

struct ShotGrid {
    std::uint32_t bpm{120};
    std::uint8_t subdivisions_per_beat{4};
};

struct ShotCue {
    std::uint32_t event_id{};
    std::uint32_t focus_fighter_id{};
    std::uint64_t start_tick{};
    std::uint64_t end_tick{};
    ShotKind kind{ShotKind::Medium};

    friend bool operator==(const ShotCue&, const ShotCue&) = default;
};

/*
 * Produces deterministic shot/cut metadata from already-authoritative combat
 * events. It does not render frames, generate art, or alter the game simulation.
 * The timeline uses the game's 60 logical ticks per second.
 */
bool buildShotTimeline(
    const std::vector<CombatCueEvent>& events,
    const ShotGrid& grid,
    std::vector<ShotCue>& output,
    std::string& error
);

} // namespace potreby::cinema
