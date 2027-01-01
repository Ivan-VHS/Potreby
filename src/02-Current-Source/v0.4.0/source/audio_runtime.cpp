#include "audio_runtime.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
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

struct TrackEntry {
    std::string_view path;
    std::string_view title;
};

constexpr std::array<TrackEntry, 9> kArenaTracks{{
    {"music/eightfold_arena_arcade_remaster_a1.wav", "EIGHTFOLD / FACTORY YARD"},
    {"music/battle_circuit_b.wav", "BATTLE CIRCUIT / NIGHT BRIDGE"},
    {"music/battle_circuit_a.wav", "BATTLE CIRCUIT / ARCADE HALL"},
    {"music/eightfold_arena_arcade_remaster_b1.wav", "EIGHTFOLD / HARBOR CRANE"},
    {"music/eightfold_arena_arcade_remaster_b1.wav", "EIGHTFOLD / UNDERGROUND RING"},
    {"music/battle_circuit_b.wav", "BATTLE CIRCUIT / TOWER ROOFTOP"},
    {"music/arcade_champion_anthem_b.wav", "ARCADE CHAMPION / NEON DOCK"},
    {"music/eightfold_arena_arcade_remaster_b2.wav", "EIGHTFOLD / 16-BIT ROOFTOP"},
    {"music/final_round_fever_a.wav", "FINAL ROUND FEVER / METRO DEPOT"}
}};

std::string env_string(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string(value);
}

std::filesystem::path executable_directory() {
#ifdef _WIN32
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(),
                                             static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size()) return std::filesystem::current_path();
    buffer.resize(length);
    return std::filesystem::path(buffer).parent_path();
#else
    std::array<char, 4096> buffer{};
    const ssize_t length = ::readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
    if (length <= 0) return std::filesystem::current_path();
    return std::filesystem::path(std::string(buffer.data(),
                                             static_cast<std::size_t>(length))).parent_path();
#endif
}

#ifdef _WIN32
std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (length <= 0) return {};
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    (void)MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), length);
    return result;
}

std::wstring quote_argument(const std::wstring& value) {
    std::wstring result = L"\"";
    std::size_t backslashes = 0;
    for (const wchar_t ch : value) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'\"') {
            result.append(backslashes * 2 + 1, L'\\');
            result.push_back(ch);
            backslashes = 0;
        } else {
            result.append(backslashes, L'\\');
            backslashes = 0;
            result.push_back(ch);
        }
    }
    result.append(backslashes * 2, L'\\');
    result.push_back(L'\"');
    return result;
}
#endif

class ChildProcess final {
public:
    ChildProcess() = default;
    ~ChildProcess() { terminate(); }
    ChildProcess(const ChildProcess&) = delete;
    ChildProcess& operator=(const ChildProcess&) = delete;
    ChildProcess(ChildProcess&& other) noexcept { move_from(other); }
    ChildProcess& operator=(ChildProcess&& other) noexcept {
        if (this != &other) {
            terminate();
            move_from(other);
        }
        return *this;
    }

    [[nodiscard]] bool start(const std::string& player,
                             const std::filesystem::path& audio_path,
                             int volume, bool loop) noexcept {
        terminate();
        // A prior Windows pause stops the child process rather than
        // suspending it. Never carry the old paused flag into a new process.
        paused_ = false;
        if (player.empty() || !std::filesystem::is_regular_file(audio_path)) return false;
#ifdef _WIN32
        const std::wstring exe = widen(player);
        const std::wstring path = audio_path.wstring();
        if (exe.empty() || path.empty()) return false;
        std::wstring command = quote_argument(exe) +
            L" -nodisp -autoexit -loglevel error -volume " +
            std::to_wstring(std::clamp(volume, 0, 100));
        if (loop) command += L" -loop 0";
        command += L" " + quote_argument(path);
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        std::vector<wchar_t> writable(command.begin(), command.end());
        writable.push_back(L'\0');
        if (!CreateProcessW(exe.c_str(), writable.data(), nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
            return false;
        }
        process_ = process;
        active_ = true;
        return true;
#else
        const std::string path = audio_path.string();
        const std::string level = std::to_string(std::clamp(volume, 0, 100));
        std::vector<std::string> arguments{
            player, "-nodisp", "-autoexit", "-loglevel", "error",
            "-volume", level
        };
        if (loop) {
            arguments.emplace_back("-loop");
            arguments.emplace_back("0");
        }
        arguments.push_back(path);
        std::vector<char*> argv;
        argv.reserve(arguments.size() + 1);
        for (auto& argument : arguments) argv.push_back(argument.data());
        argv.push_back(nullptr);

        pid_t child = -1;
        const int spawn_error = ::posix_spawnp(
            &child, player.c_str(), nullptr, nullptr, argv.data(), ::environ);
        if (spawn_error != 0) return false;
        pid_ = child;
        active_ = true;
        return true;
#endif
    }

    void pause(bool value) noexcept {
        if (!active_ || paused_ == value) return;
#ifdef _WIN32
        // Windows' portable fallback is restart-on-resume. This avoids
        // suspending only one thread of ffplay and leaving audio running.
        if (value) {
            terminate();
        }
#else
        if (::kill(pid_, value ? SIGSTOP : SIGCONT) == 0) paused_ = value;
#endif
        paused_ = value;
    }

    void update() noexcept {
        if (!active_) return;
#ifdef _WIN32
        const DWORD result = WaitForSingleObject(process_.hProcess, 0);
        if (result == WAIT_OBJECT_0 || result == WAIT_FAILED) close_handles();
#else
        int status = 0;
        const pid_t result = ::waitpid(pid_, &status, WNOHANG);
        if (result == pid_ || (result < 0 && errno != EINTR)) {
            pid_ = -1;
            active_ = false;
            paused_ = false;
        }
#endif
    }

    void terminate() noexcept {
        if (!active_) {
            paused_ = false;
            return;
        }
#ifdef _WIN32
        (void)TerminateProcess(process_.hProcess, 0);
        (void)WaitForSingleObject(process_.hProcess, 1000);
        close_handles();
#else
        (void)::kill(pid_, SIGTERM);
        int status = 0;
        for (int attempt = 0; attempt < 20; ++attempt) {
            const pid_t result = ::waitpid(pid_, &status, WNOHANG);
            if (result == pid_ || (result < 0 && errno != EINTR)) {
                pid_ = -1;
                break;
            }
            ::usleep(10000);
        }
        if (pid_ > 0) {
            (void)::kill(pid_, SIGKILL);
            (void)::waitpid(pid_, &status, 0);
            pid_ = -1;
        }
        active_ = false;
        paused_ = false;
#endif
    }

    [[nodiscard]] bool active() const noexcept { return active_; }

private:
#ifdef _WIN32
    void close_handles() noexcept {
        if (process_.hThread) CloseHandle(process_.hThread);
        if (process_.hProcess) CloseHandle(process_.hProcess);
        process_ = {};
        active_ = false;
        paused_ = false;
    }
    PROCESS_INFORMATION process_{};
#else
    pid_t pid_{-1};
#endif
    bool active_{false};
    bool paused_{false};

    void move_from(ChildProcess& other) noexcept {
#ifdef _WIN32
        process_ = other.process_;
        other.process_ = {};
#else
        pid_ = other.pid_;
        other.pid_ = -1;
#endif
        active_ = other.active_;
        paused_ = other.paused_;
        other.active_ = false;
        other.paused_ = false;
    }
};

} // namespace

MusicSelection music_for_scene(Scene scene, int arena_index,
                               int story_stage) noexcept {
    if (scene == Scene::Title || scene == Scene::CharacterSelect ||
        scene == Scene::ArenaSelect) {
        return {"music/arcade_champion_anthem_a.wav", "ARCADE CHAMPION"};
    }
    if (scene == Scene::Training || scene == Scene::Gallery) {
        return {"music/arcade_champion_anthem_b.wav", "ARCADE PRACTICE"};
    }
    if (scene == Scene::Planner) {
        return {"music/arcade_champion_anthem_a.wav", "PLAN EIGHT"};
    }
    if (scene == Scene::Result && story_stage >= 8) {
        return {"music/final_round_fever_a.wav", "FINAL ROUND FEVER"};
    }
    const std::size_t index = static_cast<std::size_t>(
        std::clamp(arena_index, 0, static_cast<int>(kArenaTracks.size() - 1)));
    return {kArenaTracks[index].path, kArenaTracks[index].title};
}

struct AudioDirector::Impl {
    std::filesystem::path root;
    std::string player{"ffplay"};
    ChildProcess music;
    std::vector<ChildProcess> one_shots;
    std::string current_music;
    int music_retry_frames{0};
    int master_volume{75};
    bool initialized{false};
    bool music_on{true};
    bool sfx_on{true};
    bool voice_on{true};
    bool paused{false};

    [[nodiscard]] std::filesystem::path resolve(std::string_view relative) const {
        const std::filesystem::path path{std::string(relative)};
        if (path.is_absolute()) return {};
        for (const auto& part : path) if (part == "..") return {};
        return root / path;
    }

    void play(std::string_view relative, int volume, bool loop = false) noexcept {
        try {
            const auto path = resolve(relative);
            std::error_code error;
            if (path.empty() || !std::filesystem::is_regular_file(path, error) || error) return;
            ChildProcess child;
            if (one_shots.size() >= 24) {
                one_shots.front().terminate();
                one_shots.erase(one_shots.begin());
            }
            if (child.start(player, path, master_volume * volume / 100, loop)) {
                one_shots.push_back(std::move(child));
            }
        } catch (...) {
            // Audio failure must never escape into the game/event loop.
        }
    }

    void update() noexcept {
        const bool music_was_active = music.active();
        music.update();
        if (music_was_active && !music.active()) music_retry_frames = 300;
        else if (music_retry_frames > 0) --music_retry_frames;
        for (auto& child : one_shots) child.update();
        one_shots.erase(std::remove_if(one_shots.begin(), one_shots.end(),
            [](const ChildProcess& child) { return !child.active(); }), one_shots.end());
    }

    void set_music(std::string_view relative) noexcept {
        try {
            if (!music_on || relative.empty()) {
                music.terminate();
                current_music.clear();
                music_retry_frames = 0;
                return;
            }
            if (paused) {
                music.terminate();
                current_music.assign(relative);
                return;
            }
            if (current_music == relative &&
                (music.active() || music_retry_frames > 0)) return;
            music.terminate();
            current_music.assign(relative);
            const auto path = resolve(relative);
            std::error_code error;
            if (!path.empty() && std::filesystem::is_regular_file(path, error) && !error) {
                if (!music.start(player, path, master_volume, true)) {
                    // Keep the requested path while backing off; otherwise a
                    // missing FFplay executable would be retried every host tick.
                    music_retry_frames = 300;
                } else {
                    music_retry_frames = 0;
                }
            } else {
                current_music.clear();
            }
        } catch (...) {
            music.terminate();
            current_music.clear();
            music_retry_frames = 300;
        }
    }
};

AudioDirector::AudioDirector() noexcept = default;
AudioDirector::~AudioDirector() { stop(); }

bool AudioDirector::initialize(std::filesystem::path asset_root) noexcept {
    try {
        if (!impl_) impl_ = std::make_unique<Impl>();
        if (!asset_root.empty()) {
            impl_->root = std::move(asset_root);
        } else if (const std::string override_root = env_string("POTREBY_AUDIO_DIR");
                   !override_root.empty()) {
            impl_->root = std::filesystem::path(override_root);
        } else {
            const auto executable_assets = executable_directory() / "assets" / "audio";
            const auto working_assets = std::filesystem::current_path() / "assets" / "audio";
#ifdef POTREBY_INSTALL_AUDIO_DIR
            const auto installed_assets = std::filesystem::u8path(POTREBY_INSTALL_AUDIO_DIR);
#else
            const std::filesystem::path installed_assets{};
#endif
            if (std::filesystem::is_directory(executable_assets)) {
                impl_->root = executable_assets;
            } else if (!installed_assets.empty() &&
                       std::filesystem::is_directory(installed_assets)) {
                impl_->root = installed_assets;
            } else if (std::filesystem::is_directory(working_assets)) {
                impl_->root = working_assets;
            } else {
                impl_->root = executable_assets;
            }
        }
        const std::string configured_player = env_string("POTREBY_FFPLAY");
        if (!configured_player.empty()) impl_->player = configured_player;
        impl_->initialized = true;
        return true;
    } catch (...) {
        if (impl_) impl_->initialized = false;
        return false;
    }
}

void AudioDirector::set_scene(Scene scene, int arena_index,
                              int story_stage) noexcept {
    if (!impl_ || !impl_->initialized) return;
    const auto selected = music_for_scene(scene, arena_index, story_stage);
    impl_->set_music(selected.relative_path);
}

void AudioDirector::set_paused(bool paused) noexcept {
    if (!impl_ || !impl_->initialized || impl_->paused == paused) return;
    impl_->paused = paused;
    try {
        if (paused) {
            impl_->music.pause(true);
        } else {
            impl_->music.terminate();
            const std::string selected = impl_->current_music;
            impl_->current_music.clear();
            impl_->set_music(selected);
        }
    } catch (...) {
        impl_->music.terminate();
        impl_->current_music.clear();
    }
}

void AudioDirector::toggle_music() noexcept {
    if (!impl_) return;
    impl_->music_on = !impl_->music_on;
    if (!impl_->music_on) {
        impl_->music.terminate();
        impl_->current_music.clear();
    }
}

void AudioDirector::toggle_sfx() noexcept {
    if (impl_) impl_->sfx_on = !impl_->sfx_on;
}

void AudioDirector::toggle_voice() noexcept {
    if (impl_) impl_->voice_on = !impl_->voice_on;
}

void AudioDirector::set_master_volume(int percent) noexcept {
    if (impl_) impl_->master_volume = std::clamp(percent, 0, 100);
}

void AudioDirector::update() noexcept {
    if (impl_ && impl_->initialized) impl_->update();
}

void AudioDirector::stop() noexcept {
    if (!impl_) return;
    impl_->music.terminate();
    for (auto& child : impl_->one_shots) child.terminate();
    impl_->one_shots.clear();
    impl_->current_music.clear();
    impl_->initialized = false;
}

void AudioDirector::play_ui_move() noexcept {
    if (impl_ && impl_->initialized && impl_->sfx_on)
        impl_->play("sfx/ui_move.wav", 48);
}

void AudioDirector::play_ui_confirm() noexcept {
    if (impl_ && impl_->initialized && impl_->sfx_on)
        impl_->play("sfx/ui_confirm.wav", 64);
}

void AudioDirector::play_combat_event(std::string_view event_name) noexcept {
    if (!impl_ || !impl_->initialized || !impl_->sfx_on) return;
    if (event_name == "guard" || event_name == "block") impl_->play("sfx/guard.wav", 70);
    else if (event_name == "counter" || event_name == "parry") impl_->play("sfx/counter.wav", 78);
    else if (event_name == "ko") impl_->play("sfx/ko.wav", 90);
    else if (event_name == "victory") impl_->play("sfx/victory.wav", 82);
    else if (event_name == "defeat") impl_->play("sfx/defeat.wav", 72);
    else if (event_name == "round_start") impl_->play("sfx/round_start.wav", 72);
    else impl_->play("sfx/impact.wav", 62);
}

void AudioDirector::play_fighter_bark(std::string_view fighter_id) noexcept {
    if (!impl_ || !impl_->initialized || !impl_->voice_on || fighter_id.empty()) return;
    try {
        for (const char ch : fighter_id) {
            const bool safe = (ch >= 'a' && ch <= 'z') ||
                              (ch >= '0' && ch <= '9') || ch == '_';
            if (!safe) return;
        }
        impl_->play(std::string("voices/") + std::string(fighter_id) +
                    "_battle_bark.wav", 84);
    } catch (...) {
        // Missing/invalid voice paths are non-fatal presentation failures.
    }
}

void AudioDirector::play_announcer(std::string_view callout,
                                   std::string_view language) noexcept {
    if (!impl_ || !impl_->initialized || !impl_->voice_on) return;
    try {
        if (language != "en" && language != "ru") language = "en";
        for (const char ch : callout) {
            const bool safe = (ch >= 'a' && ch <= 'z') ||
                              (ch >= '0' && ch <= '9') || ch == '_';
            if (!safe) return;
        }
        impl_->play(std::string("announcer/") + std::string(language) +
                    "/" + std::string(callout) + ".wav", 90);
    } catch (...) {
        // Text/audio cue failures never affect game state.
    }
}

void AudioDirector::play_crowd_chant() noexcept {
    if (impl_ && impl_->initialized && impl_->voice_on)
        impl_->play("announcer/crowd_chants.wav", 58);
}

bool AudioDirector::ready() const noexcept {
    return impl_ && impl_->initialized;
}
bool AudioDirector::music_enabled() const noexcept { return impl_ && impl_->music_on; }
bool AudioDirector::sfx_enabled() const noexcept { return impl_ && impl_->sfx_on; }
bool AudioDirector::voice_enabled() const noexcept { return impl_ && impl_->voice_on; }
int AudioDirector::master_volume() const noexcept {
    return impl_ ? impl_->master_volume : 0;
}
const std::filesystem::path& AudioDirector::asset_root() const noexcept {
    static const std::filesystem::path empty;
    return impl_ ? impl_->root : empty;
}

} // namespace potreby::audio
