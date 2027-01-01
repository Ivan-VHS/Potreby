#include "voice_audio.hpp"

#include <algorithm>
#include <cstdlib>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <spawn.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace potreby::audio {
namespace {

[[nodiscard]] bool load_clips(
    const std::filesystem::path& directory,
    std::vector<std::filesystem::path>& clips) noexcept
{
    clips.clear();
    std::error_code error;
    if (!std::filesystem::is_directory(directory, error) || error) return false;

    try {
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension() != ".ogg") continue;
            clips.push_back(entry.path());
        }
        std::sort(clips.begin(), clips.end());
    } catch (...) {
        clips.clear();
        return false;
    }
    return !clips.empty();
}

[[nodiscard]] const char* environment_voice_style(std::uint8_t player) noexcept
{
    return std::getenv(player == 0U
        ? "POTREBY_PLAYER_ONE_VOICE" : "POTREBY_PLAYER_TWO_VOICE");
}

#ifdef _WIN32
[[nodiscard]] std::wstring quote_argument(const std::wstring& value)
{
    std::wstring quoted;
    quoted.reserve(value.size() + 2U);
    quoted.push_back(L'"');
    for (const wchar_t character : value) {
        if (character == L'"') quoted.push_back(L'\\');
        quoted.push_back(character);
    }
    quoted.push_back(L'"');
    return quoted;
}
#endif

} // namespace

VoiceAudio::~VoiceAudio()
{
    stop();
}

bool VoiceAudio::open(const std::filesystem::path& asset_root) noexcept
{
    try {
        stop();
        asset_root_ = asset_root;
        selection_sequence_ = 0U;
        last_started_ = {};

        const char* configured_player = std::getenv("POTREBY_FFPLAY");
        player_executable_ =
            (configured_player != nullptr && *configured_player != '\0')
                ? configured_player : "ffplay";

        const bool male_loaded = load_clips(
            asset_root_ / "lines" / "male", male_clips_);
        const bool female_loaded = load_clips(
            asset_root_ / "lines" / "female", female_clips_);
        return male_loaded && female_loaded;
    } catch (...) {
        male_clips_.clear();
        female_clips_.clear();
        return false;
    }
}

bool VoiceAudio::ready() const noexcept
{
    return !male_clips_.empty() && !female_clips_.empty();
}

void VoiceAudio::set_enabled(bool enabled) noexcept
{
    enabled_ = enabled;
    if (!enabled_) stop();
}

std::size_t VoiceAudio::clip_count(VoiceStyle style) const noexcept
{
    return style == VoiceStyle::Male ? male_clips_.size() : female_clips_.size();
}

VoiceStyle VoiceAudio::style_for_player(std::uint8_t player) noexcept
{
    const char* configured = environment_voice_style(player);
    if (configured != nullptr) {
        if (configured[0] == 'f' || configured[0] == 'F') {
            return VoiceStyle::Female;
        }
        if (configured[0] == 'm' || configured[0] == 'M') {
            return VoiceStyle::Male;
        }
    }
    return player == 0U ? VoiceStyle::Male : VoiceStyle::Female;
}

bool VoiceAudio::play_for_player(std::uint8_t player,
                                 VoiceCue cue,
                                 std::uint64_t event_sequence) noexcept
{
    return play(style_for_player(player), cue, player, event_sequence);
}

bool VoiceAudio::play(VoiceStyle style,
                      VoiceCue cue,
                      std::uint8_t actor,
                      std::uint64_t event_sequence) noexcept
{
    if (!enabled_ || event_sequence == 0U || !ready()) return false;

    reap_finished();
#ifdef _WIN32
    if (process_handle_ != nullptr) return false;
#else
    if (process_id_ > 0) return false;
#endif

    const auto now = std::chrono::steady_clock::now();
    if (last_started_ != std::chrono::steady_clock::time_point{} &&
        now - last_started_ < std::chrono::milliseconds(420)) {
        return false;
    }

    const auto& clips = style == VoiceStyle::Male ? male_clips_ : female_clips_;
    if (clips.empty()) return false;

    const std::uint64_t cue_salt =
        (static_cast<std::uint64_t>(cue) + 1U) * 0x9E3779B185EBCA87ULL;
    const std::uint64_t actor_salt =
        (static_cast<std::uint64_t>(actor) + 1U) * 0xC2B2AE3D27D4EB4FULL;
    const std::uint64_t mixed = event_sequence ^ cue_salt ^ actor_salt ^
        (++selection_sequence_ * 0x165667B19E3779F9ULL);
    const std::size_t index = static_cast<std::size_t>(mixed % clips.size());

    if (!spawn(clips[index])) return false;
    last_started_ = now;
    return true;
}

bool VoiceAudio::spawn(const std::filesystem::path& clip) noexcept
{
#ifdef _WIN32
    try {
        const std::wstring executable =
            std::filesystem::path(player_executable_).wstring();
        const std::wstring file = clip.wstring();
        std::wstring command = quote_argument(executable) +
            L" -nodisp -autoexit -hide_banner -loglevel quiet -volume 78 -vn -i " +
            quote_argument(file);

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr,
                            FALSE, CREATE_NO_WINDOW, nullptr, nullptr,
                            &startup, &process)) {
            return false;
        }
        CloseHandle(process.hThread);
        process_handle_ = process.hProcess;
        return true;
    } catch (...) {
        return false;
    }
#else
    try {
        const std::string file = clip.string();
        char* const arguments[] = {
            player_executable_.data(),
            const_cast<char*>("-nodisp"),
            const_cast<char*>("-autoexit"),
            const_cast<char*>("-hide_banner"),
            const_cast<char*>("-loglevel"),
            const_cast<char*>("quiet"),
            const_cast<char*>("-volume"),
            const_cast<char*>("78"),
            const_cast<char*>("-vn"),
            const_cast<char*>("-i"),
            const_cast<char*>(file.c_str()),
            nullptr
        };

        pid_t child = -1;
        const int result = posix_spawnp(&child, player_executable_.c_str(),
                                        nullptr, nullptr, arguments, environ);
        if (result != 0) return false;
        process_id_ = static_cast<std::int64_t>(child);
        return true;
    } catch (...) {
        return false;
    }
#endif
}

void VoiceAudio::reap_finished() noexcept
{
#ifdef _WIN32
    if (process_handle_ == nullptr) return;
    DWORD exit_code = STILL_ACTIVE;
    const auto process = static_cast<HANDLE>(process_handle_);
    if (GetExitCodeProcess(process, &exit_code) != 0 &&
        exit_code != STILL_ACTIVE) {
        CloseHandle(process);
        process_handle_ = nullptr;
    }
#else
    if (process_id_ <= 0) return;
    int status = 0;
    const pid_t child = static_cast<pid_t>(process_id_);
    const pid_t result = waitpid(child, &status, WNOHANG);
    if (result == child || (result < 0 && errno == ECHILD)) {
        process_id_ = -1;
    }
#endif
}

void VoiceAudio::stop() noexcept
{
#ifdef _WIN32
    if (process_handle_ == nullptr) return;
    const auto process = static_cast<HANDLE>(process_handle_);
    DWORD exit_code = STILL_ACTIVE;
    if (GetExitCodeProcess(process, &exit_code) != 0 &&
        exit_code == STILL_ACTIVE) {
        (void)TerminateProcess(process, 0U);
        (void)WaitForSingleObject(process, 1000U);
    }
    CloseHandle(process);
    process_handle_ = nullptr;
#else
    if (process_id_ <= 0) return;
    const pid_t child = static_cast<pid_t>(process_id_);
    (void)kill(child, SIGTERM);
    int status = 0;
    (void)waitpid(child, &status, 0);
    process_id_ = -1;
#endif
}

} // namespace potreby::audio
