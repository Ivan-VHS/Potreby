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
} // namespace

int main()
{
    using namespace potreby;

    const MusicTrack title = choose_music_track(MusicScreen::Title, MusicMode::Arcade, 0, 0);
    require(title.filename == "sambo_arcade_fighting_anthem.mp3",
            "title screen should use the normalized SAMBO theme");
    require(title.title == "SAMBO / ARCADE FIGHTING ANTHEM",
            "title screen should expose a stable display title");

    const MusicTrack training = choose_music_track(MusicScreen::Training, MusicMode::Versus, 4, 3);
    require(training.filename == title.filename, "training should use the practice theme");
    const MusicTrack training_flow =
        choose_music_track(MusicScreen::Fight, MusicMode::Training, 3, 4);
    require(training_flow.filename == title.filename,
            "the Training mode should keep its practice theme during the session");

    const MusicTrack gallery = choose_music_track(MusicScreen::Gallery, MusicMode::Arcade, 8, 8);
    require(gallery.filename == title.filename, "gallery should not inherit the finale theme");

    const MusicTrack select = choose_music_track(MusicScreen::Select, MusicMode::Arcade, 0, 0);
    const MusicTrack plan = choose_music_track(MusicScreen::Plan, MusicMode::Arcade, 0, 0);
    require(select.filename == plan.filename, "select and plan should agree on the arena theme");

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
    for (int arena = 0; arena < 9; ++arena) {
        const MusicTrack track = choose_music_track(
            MusicScreen::Fight, MusicMode::Versus, arena, 0);
        require(track.filename == versus_tracks[static_cast<std::size_t>(arena)],
                "each arena should resolve to its documented non-finale theme");
        require(!track.title.empty(), "each arena should resolve to a display title");
    }

    const MusicTrack arcade_pre_final =
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 8, 7);
    require(arcade_pre_final.filename == "sambo_arcade_fighting_anthem.mp3",
            "the finale theme must not start before the final campaign node");

    const MusicTrack arcade_final =
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 8, 8);
    require(arcade_final.filename == "terminal_knockout_2.mp3",
            "the ninth Arcade node should select Terminal Knockout 2");

    const MusicTrack result =
        choose_music_track(MusicScreen::Result, MusicMode::Arcade, 8, 8);
    require(result.filename == arcade_final.filename,
            "the final result screen should preserve the finale theme");

    std::cout << "music director tests: PASS\n";
    return 0;
}
