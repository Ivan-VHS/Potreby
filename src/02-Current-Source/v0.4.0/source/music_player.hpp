#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>
#include <sys/types.h>

namespace potreby {

enum class MusicScreen {
    Title,
    Training,
    Gallery,
    Select,
    Plan,
    Fight,
    Result,
};

enum class MusicMode {
    Arcade,
    Versus,
    Training,
};

struct MusicTrack {
    std::string_view filename;
    std::string_view title;
};

[[nodiscard]] MusicTrack choose_music_track(
    MusicScreen screen,
    MusicMode mode,
    int arena_index,
    int story_stage) noexcept;

class MusicPlayer final {
public:
    MusicPlayer() = default;
    ~MusicPlayer();

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;
    MusicPlayer(MusicPlayer&&) = delete;
    MusicPlayer& operator=(MusicPlayer&&) = delete;

    void set_track(MusicTrack track);
    void set_enabled(bool enabled);
    void set_paused(bool paused);
    void set_volume(int volume);
    void update();
    void stop() noexcept;

    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    [[nodiscard]] bool paused() const noexcept { return paused_; }
    [[nodiscard]] bool failed() const noexcept { return failed_; }
    [[nodiscard]] bool playing() const noexcept { return child_pid_ > 0; }
    [[nodiscard]] int volume() const noexcept { return volume_; }
    [[nodiscard]] const std::string& track_title() const noexcept { return track_title_; }
    [[nodiscard]] const std::filesystem::path& current_path() const noexcept { return current_path_; }
    [[nodiscard]] const std::string& requested_filename() const noexcept { return requested_filename_; }

private:
    [[nodiscard]] std::filesystem::path resolve_track(std::string_view filename) const;
    void launch();
    void stop_process() noexcept;

    std::string requested_filename_;
    std::string track_title_;
    std::filesystem::path current_path_;
    pid_t child_pid_ = -1;
    int volume_ = 70;
    bool enabled_ = false;
    bool paused_ = false;
    bool failed_ = false;
    std::chrono::steady_clock::time_point process_started_at_{};
    std::chrono::steady_clock::time_point retry_after_{};
};

} // namespace potreby
