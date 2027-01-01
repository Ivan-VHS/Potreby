#include "music_player.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace potreby {
namespace {

constexpr MusicTrack kSambo{
    "sambo_arcade_fighting_anthem.mp3",
    "SAMBO / ARCADE FIGHTING ANTHEM"
};
constexpr MusicTrack kBoss{
    "boss_stage_protocol.mp3",
    "BOSS STAGE PROTOCOL"
};
constexpr MusicTrack kBossTwo{
    "boss_stage_protocol_2.mp3",
    "BOSS STAGE PROTOCOL 2"
};
constexpr MusicTrack kSlavic{
    "slavic_raijin.mp3",
    "SLAVIC RAIJIN"
};
constexpr MusicTrack kTerminal{
    "terminal_knockout.mp3",
    "TERMINAL KNOCKOUT"
};
constexpr MusicTrack kTerminalTwo{
    "terminal_knockout_2.mp3",
    "TERMINAL KNOCKOUT 2"
};

bool safe_track_name(std::string_view filename) noexcept
{
    if (filename.empty() || filename.find("..") != std::string_view::npos ||
        filename.find('/') != std::string_view::npos ||
        filename.find('\\') != std::string_view::npos ||
        filename.size() < 5 || filename.substr(filename.size() - 4) != ".mp3") {
        return false;
    }

    return std::all_of(filename.begin(), filename.end(), [](unsigned char value) {
        return std::isalnum(value) != 0 || value == '_' || value == '-' || value == '.';
    });
}

} // namespace

MusicTrack choose_music_track(
    MusicScreen screen,
    MusicMode mode,
    int arena_index,
    int story_stage) noexcept
{
    // Music is a gameplay system, not a menu soundtrack. A non-Fight
    // screen always resolves to silence. Training still gets its own in-game
    // theme because its active match uses MusicScreen::Fight.
    if (screen != MusicScreen::Fight) {
        return {};
    }

    if (mode == MusicMode::Training) {
        return kSambo;
    }

    switch (arena_index) {
    case 0: return kBoss;       // Factory Yard
    case 1: return kSlavic;     // Night Bridge
    case 2: return kSambo;      // Arcade Hall
    case 3: return kBossTwo;    // Harbor Crane
    case 4: return kTerminal;   // Underground Ring
    case 5: return kSlavic;     // Tower Rooftop
    case 6: return kSambo;      // Neon Dock
    case 7: return kTerminal;   // 16-Bit Rooftop
    case 8:
        // The final theme is reserved for the ninth node of Arcade mode.
        return mode == MusicMode::Arcade && story_stage >= 8 ? kTerminalTwo : kSambo;
    default:
        return kSambo;
    }
}

MusicPlayer::~MusicPlayer()
{
    stop();
}

void MusicPlayer::set_track(MusicTrack track)
{
    const std::string filename(track.filename);
    const std::string title(track.title);
    if (requested_filename_ == filename && track_title_ == title) {
        return;
    }

    stop_process();
    requested_filename_ = filename;
    track_title_ = title;
    current_path_.clear();
    failed_ = false;
    retry_after_ = {};

    if (enabled_ && !paused_) {
        launch();
    }
}

void MusicPlayer::set_enabled(bool enabled)
{
    if (enabled_ == enabled) {
        if (enabled && child_pid_ <= 0 && !failed_ && !requested_filename_.empty()) {
            launch();
        }
        return;
    }

    enabled_ = enabled;
    if (!enabled_) {
        stop_process();
        failed_ = false;
        return;
    }

    failed_ = false;
    retry_after_ = {};
    if (!paused_ && !requested_filename_.empty()) {
        launch();
    }
}

void MusicPlayer::set_paused(bool paused)
{
    if (paused_ == paused) {
        return;
    }

    paused_ = paused;
    if (child_pid_ > 0) {
        (void)::kill(child_pid_, paused_ ? SIGSTOP : SIGCONT);
    } else if (!paused_ && enabled_ && !failed_ && !requested_filename_.empty()) {
        launch();
    }
}

void MusicPlayer::set_volume(int volume)
{
    const int next_volume = std::clamp(volume, 0, 100);
    if (volume_ == next_volume) {
        return;
    }

    volume_ = next_volume;
    if (child_pid_ > 0) {
        stop_process();
    }
    if (enabled_ && !paused_ && !failed_ && !requested_filename_.empty()) {
        launch();
    }
}

void MusicPlayer::update()
{
    if (child_pid_ > 0) {
        int status = 0;
        const pid_t result = ::waitpid(child_pid_, &status, WNOHANG);
        if (result == child_pid_) {
            child_pid_ = -1;
            const auto now = std::chrono::steady_clock::now();
            const auto lifetime = now - process_started_at_;

            if ((WIFEXITED(status) && WEXITSTATUS(status) == 127) ||
                lifetime < std::chrono::milliseconds(500)) {
                // A missing decoder or a rapid startup failure must not spin
                // the host's 60 Hz loop or flood the process table.
                failed_ = true;
                retry_after_ = now + std::chrono::seconds(2);
            } else {
                // ffplay exits after EOF; start the same immutable track again
                // to provide gap-bounded looping without a custom decoder.
                failed_ = false;
                retry_after_ = now;
            }
        } else if (result < 0 && errno != EINTR) {
            child_pid_ = -1;
            failed_ = true;
            retry_after_ = std::chrono::steady_clock::now() +
                           std::chrono::seconds(2);
        }
    }

    const auto now = std::chrono::steady_clock::now();
    if (enabled_ && !paused_ && child_pid_ <= 0 && !failed_ &&
        !requested_filename_.empty() && now >= retry_after_) {
        launch();
    }
}

void MusicPlayer::stop() noexcept
{
    stop_process();
    requested_filename_.clear();
    track_title_.clear();
    current_path_.clear();
    paused_ = false;
    failed_ = false;
    retry_after_ = {};
}

std::filesystem::path MusicPlayer::resolve_track(std::string_view filename) const
{
    if (!safe_track_name(filename)) {
        return {};
    }

    std::vector<std::filesystem::path> directories;
    if (const char* override_dir = std::getenv("POTREBY_MUSIC_DIR");
        override_dir != nullptr && *override_dir != '\0') {
        directories.emplace_back(override_dir);
    } else {
#ifdef POTREBY_MUSIC_BUILD_DIR
        directories.emplace_back(POTREBY_MUSIC_BUILD_DIR);
#endif
#ifdef POTREBY_MUSIC_INSTALL_DIR
        directories.emplace_back(POTREBY_MUSIC_INSTALL_DIR);
#endif
        std::error_code current_path_error;
        const auto working_directory = std::filesystem::current_path(current_path_error);
        if (!current_path_error) {
            directories.emplace_back(working_directory / "Audio" / "MP3");
        }
        if (const char* home = std::getenv("HOME"); home != nullptr && *home != '\0') {
            directories.emplace_back(
                std::filesystem::path(home) / ".local" / "share" /
                "potreby" / "Audio" / "MP3");
        }
    }

    for (const auto& directory : directories) {
        const auto candidate = directory / std::string(filename);
        std::error_code error;
        if (std::filesystem::is_regular_file(candidate, error) && !error) {
            return candidate;
        }
    }
    return {};
}

void MusicPlayer::launch()
{
    if (!enabled_ || paused_ || requested_filename_.empty() || child_pid_ > 0) {
        return;
    }

    current_path_ = resolve_track(requested_filename_);
    if (current_path_.empty()) {
        failed_ = true;
        std::cerr << "POTREBY music: missing or unsafe track '"
                  << requested_filename_
                  << "'; set POTREBY_MUSIC_DIR to the Audio/MP3 folder.\n";
        return;
    }

    const char* configured_player = std::getenv("POTREBY_FFPLAY");
    const std::string player =
        configured_player != nullptr && *configured_player != '\0'
            ? configured_player
            : "ffplay";
    const std::string volume = std::to_string(volume_);
    const std::string audio_path = current_path_.string();

    const pid_t child = ::fork();
    if (child == 0) {
        (void)::setpgid(0, 0);
        char* const arguments[] = {
            const_cast<char*>(player.c_str()),
            const_cast<char*>("-nodisp"),
            const_cast<char*>("-nostats"),
            const_cast<char*>("-loglevel"),
            const_cast<char*>("error"),
            const_cast<char*>("-autoexit"),
            const_cast<char*>("-volume"),
            const_cast<char*>(volume.c_str()),
            const_cast<char*>(audio_path.c_str()),
            nullptr
        };
        ::execvp(arguments[0], arguments);
        ::_exit(127);
    }

    if (child < 0) {
        failed_ = true;
        std::cerr << "POTREBY music: cannot start ffplay: " << errno << '\n';
        return;
    }

    (void)::setpgid(child, child);
    child_pid_ = child;
    process_started_at_ = std::chrono::steady_clock::now();
    failed_ = false;
}

void MusicPlayer::stop_process() noexcept
{
    if (child_pid_ <= 0) {
        return;
    }

    const pid_t child = child_pid_;
    if (::kill(-child, SIGTERM) != 0) {
        (void)::kill(child, SIGTERM);
    }

    int status = 0;
    bool reaped = false;
    for (int attempt = 0; attempt < 50; ++attempt) {
        const pid_t result = ::waitpid(child, &status, WNOHANG);
        if (result == child || (result < 0 && errno == ECHILD)) {
            reaped = true;
            break;
        }
        if (result < 0 && errno != EINTR) {
            reaped = true;
            break;
        }
        ::usleep(10000);
    }

    if (!reaped) {
        if (::kill(-child, SIGKILL) != 0) {
            (void)::kill(child, SIGKILL);
        }
        while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {
        }
    }

    child_pid_ = -1;
}

} // namespace potreby
