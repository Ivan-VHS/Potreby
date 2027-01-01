#include "audio_runtime.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {
void require(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "audio runtime test failed: " << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    using potreby::audio::Scene;
    using potreby::audio::music_for_scene;

    const auto title = music_for_scene(Scene::Title, 0, 0);
    require(title.relative_path == "music/arcade_champion_anthem_a.wav",
            "title must use the bright arcade champion theme");

    const auto training = music_for_scene(Scene::Training, 8, 8);
    require(training.relative_path == "music/arcade_champion_anthem_b.wav",
            "training must use its separate practice variant");

    for (int arena = 0; arena < 9; ++arena) {
        const auto selection = music_for_scene(Scene::Fight, arena, 0);
        require(!selection.relative_path.empty(),
                "every shipped arena must resolve to a music path");
    }

    const auto finale = music_for_scene(Scene::Result, 8, 8);
    require(finale.relative_path == "music/final_round_fever_a.wav",
            "campaign finale must use the final-round anthem");

    potreby::audio::AudioDirector director;
    require(director.initialize("assets/audio"),
            "audio director should initialize without requiring a sound device");
    director.set_scene(Scene::Title, 0, 0);
    director.set_paused(true);
    director.set_paused(false);
    director.toggle_music();
    require(!director.music_enabled(), "music toggle should disable music");
    director.toggle_music();
    require(director.music_enabled(), "music toggle should re-enable music");
    director.set_master_volume(150);
    require(director.master_volume() == 100, "master volume must clamp to 100");
    director.update();
    director.stop();

    std::cout << "audio runtime tests: PASS\n";
    return 0;
}
