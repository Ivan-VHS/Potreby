#include "music_player.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <unistd.h>

namespace {

class ScopedEnvironment final {
public:
    ScopedEnvironment(const char* name, const std::string& value)
        : name_(name)
    {
        if (const char* previous = std::getenv(name_.c_str())) {
            previous_ = previous;
        }
        if (::setenv(name_.c_str(), value.c_str(), 1) != 0) {
            throw std::runtime_error("setenv failed");
        }
    }

    ~ScopedEnvironment()
    {
        if (previous_) {
            (void)::setenv(name_.c_str(), previous_->c_str(), 1);
        } else {
            (void)::unsetenv(name_.c_str());
        }
    }

    ScopedEnvironment(const ScopedEnvironment&) = delete;
    ScopedEnvironment& operator=(const ScopedEnvironment&) = delete;

private:
    std::string name_;
    std::optional<std::string> previous_;
};

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "music player process test failed: " << message << '\n';
        std::exit(1);
    }
}

std::string read_file(const std::filesystem::path& path)
{
    std::ifstream input(path);
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

bool wait_for_launches(const std::filesystem::path& log_path, std::size_t expected)
{
    for (int attempt = 0; attempt < 200; ++attempt) {
        const std::string content = read_file(log_path);
        std::size_t count = 0;
        std::size_t position = 0;
        while ((position = content.find("BEGIN\n", position)) != std::string::npos) {
            ++count;
            position += 6;
        }
        if (count >= expected) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

} // namespace

int main(int argc, char** argv)
{
    using namespace potreby;
    if (argc != 2) {
        std::cerr << "usage: music_player_process_tests <fake-ffplay-path>\n";
        return 2;
    }

    const std::filesystem::path temp_root =
        std::filesystem::temp_directory_path() /
        ("potreby-music-player-" + std::to_string(static_cast<long long>(::getpid())));
    std::filesystem::remove_all(temp_root);
    std::filesystem::create_directories(temp_root);

    const auto track = choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 0, 0);
    const auto audio_path = temp_root / std::string(track.filename);
    {
        std::ofstream audio(audio_path, std::ios::binary);
        audio << "test audio fixture";
    }
    const auto log_path = temp_root / "fake-ffplay.log";

    try {
        ScopedEnvironment music_dir("POTREBY_MUSIC_DIR", temp_root.string());
        ScopedEnvironment ffplay("POTREBY_FFPLAY", argv[1]);
        ScopedEnvironment fake_log("POTREBY_FAKE_FFPLAY_LOG", log_path.string());

        {
            MusicPlayer player;
            player.set_track(track);
            require(player.requested_filename() == track.filename,
                    "selected filename should be retained");
            require(player.track_title() == track.title,
                    "selected title should be retained");
            player.set_enabled(true);
            require(wait_for_launches(log_path, 1), "fake ffplay should launch");
            require(player.playing(), "player should track its live child process");
            require(player.current_path() == audio_path, "resolved path should use POTREBY_MUSIC_DIR");

            player.set_paused(true);
            require(player.paused(), "pause state should be recorded");
            player.set_paused(false);
            require(!player.paused(), "resume state should be recorded");

            player.set_volume(140);
            require(player.volume() == 100, "volume should clamp to the 0..100 range");
            require(wait_for_launches(log_path, 2), "volume change should restart the player once");
            require(player.playing(), "restarted player should remain live");

            player.set_enabled(false);
            require(!player.playing(), "disabling music should stop its child process");
            player.set_enabled(true);
            require(wait_for_launches(log_path, 3), "re-enabling music should resume the selected track");
            player.stop();
            require(!player.playing(), "stop should reap the child process");
            require(player.requested_filename().empty(), "stop should clear the requested track");
        }

        MusicPlayer missing;
        missing.set_track(MusicTrack{"missing-track.mp3", "MISSING"});
        missing.set_enabled(true);
        require(missing.failed(), "missing audio assets should fail closed");
        require(!missing.playing(), "missing assets must not start a child process");
    } catch (const std::exception& error) {
        std::cerr << "music player process test error: " << error.what() << '\n';
        std::filesystem::remove_all(temp_root);
        return 1;
    }

    std::filesystem::remove_all(temp_root);
    std::cout << "music player process tests: PASS\n";
    return 0;
}
