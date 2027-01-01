#include "music_player.hpp"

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
    require(title.filename == "SAMBO — Arcade Fighting Anthem (Remastered)(1).mp3",
            "title screen should use the SAMBO theme");
    require(title.title == "SAMBO / ARCADE FIGHTING ANTHEM",
            "title screen should expose a stable display title");

    const MusicTrack training = choose_music_track(MusicScreen::Training, MusicMode::Versus, 4, 3);
    require(training.filename == title.filename,
            "training should use the common practice theme");

    const MusicTrack gallery = choose_music_track(MusicScreen::Gallery, MusicMode::Arcade, 8, 8);
    require(gallery.filename == title.filename,
            "gallery should not inherit the final-arena track");

    const MusicTrack select = choose_music_track(MusicScreen::Select, MusicMode::Arcade, 0, 0);
    const MusicTrack plan = choose_music_track(MusicScreen::Plan, MusicMode::Arcade, 0, 0);
    require(select.filename == plan.filename,
            "select and plan should agree on the chosen arena theme");

    const MusicTrack arcade_final = choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 2, 8);
    require(arcade_final.filename == "Terminal Knockout 2 (Remastered) (1)(1).mp3",
            "late arcade stage should select the final-stage theme");

    const MusicTrack versus_final = choose_music_track(MusicScreen::Fight, MusicMode::Versus, 2, 8);
    require(versus_final.filename != arcade_final.filename,
            "versus mode must not activate the arcade campaign finale theme");

    const MusicTrack result = choose_music_track(MusicScreen::Result, MusicMode::Arcade, 8, 8);
    require(result.filename == arcade_final.filename,
            "final-stage result screen should preserve the final-stage theme");

    for (int arena = 0; arena < 9; ++arena) {
        const MusicTrack track = choose_music_track(MusicScreen::Fight, MusicMode::Versus, arena, 0);
        require(!track.filename.empty(), "each arena must resolve to a non-empty track");
        require(!track.title.empty(), "each arena must resolve to a non-empty display title");
    }

    std::cout << "music director tests: PASS\n";
    return 0;
}
