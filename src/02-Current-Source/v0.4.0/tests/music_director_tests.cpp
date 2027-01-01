#include "music_player.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "music director test failed: " << message << '\n';
        std::exit(1);
    }
}

void require_silent(MusicTrack track, std::string_view context)
{
    require(track.filename.empty() && track.title.empty(), context);
}
} // namespace

int main()
{
    using namespace potreby;

    // Menu and transition screens must never start a background soundtrack.
    require_silent(choose_music_track(MusicScreen::Title, MusicMode::Arcade, 0, 0),
                   "title menu must remain silent");
    require_silent(choose_music_track(MusicScreen::Select, MusicMode::Arcade, 0, 0),
                   "fighter selection must remain silent");
    require_silent(choose_music_track(MusicScreen::Plan, MusicMode::Arcade, 0, 0),
                   "round planning must remain silent");
    require_silent(choose_music_track(MusicScreen::Result, MusicMode::Arcade, 8, 8),
                   "result screen must remain silent");
    require_silent(choose_music_track(MusicScreen::Training, MusicMode::Training, 0, 0),
                   "training lobby must remain silent");
    require_silent(choose_music_track(MusicScreen::Gallery, MusicMode::Arcade, 8, 8),
                   "gallery must remain silent");

    // The actual Training match is gameplay and receives the practice theme.
    const MusicTrack training_fight =
        choose_music_track(MusicScreen::Fight, MusicMode::Training, 3, 4);
    require(training_fight.filename == "sambo_arcade_fighting_anthem.mp3",
            "active Training gameplay should use the SAMBO practice theme");

    constexpr std::array<std::string_view, 9> versus_tracks{
        "boss_stage_protocol.mp3",
        "slavic_raijin.mp3",
        "sambo_arcade_fighting_anthem.mp3",
        "boss_stage_protocol_2.mp3",
        "terminal_knockout.mp3",
        "slavic_raijin.mp3",
        "sambo_arcade_fighting_anthem.mp3",
        "terminal_knockout.mp3",
        "sambo_arcade_fighting_anthem.mp3"
    };
    std::array<bool, 6> observed{};
    constexpr std::array<std::string_view, 6> all_tracks{
        "boss_stage_protocol.mp3",
        "boss_stage_protocol_2.mp3",
        "sambo_arcade_fighting_anthem.mp3",
        "slavic_raijin.mp3",
        "terminal_knockout.mp3",
        "terminal_knockout_2.mp3"
    };

    for (int arena = 0; arena < 9; ++arena) {
        const MusicTrack track = choose_music_track(
            MusicScreen::Fight, MusicMode::Versus, arena, 0);
        require(track.filename == versus_tracks[static_cast<std::size_t>(arena)],
                "each versus arena must resolve to its documented gameplay theme");
        require(!track.title.empty(), "every gameplay arena must resolve to a display title");
        for (std::size_t index = 0; index < all_tracks.size(); ++index) {
            if (track.filename == all_tracks[index]) {
                observed[index] = true;
            }
        }
    }

    const MusicTrack arcade_pre_final =
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 8, 7);
    require(arcade_pre_final.filename == "sambo_arcade_fighting_anthem.mp3",
            "the finale theme must not start before the final campaign node");

    const MusicTrack arcade_final =
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 8, 8);
    require(arcade_final.filename == "terminal_knockout_2.mp3",
            "the ninth Arcade node should select Terminal Knockout 2");
    observed[5] = true;

    for (bool was_used : observed) {
        require(was_used, "all six supplied tracks must be used by gameplay routing");
    }

    std::cout << "music director tests: PASS\n";
    return 0;
}
