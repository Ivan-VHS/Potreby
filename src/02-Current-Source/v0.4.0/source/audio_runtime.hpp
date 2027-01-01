#pragma once

#include <filesystem>
#include <memory>
#include <string_view>

namespace potreby::audio {

enum class Scene {
    Title,
    CharacterSelect,
    ArenaSelect,
    Planner,
    Fight,
    Result,
    Training,
    Gallery
};

struct MusicSelection {
    std::string_view relative_path;
    std::string_view title;
};

[[nodiscard]] MusicSelection music_for_scene(
    Scene scene, int arena_index, int story_stage) noexcept;

class AudioDirector final {
public:
    AudioDirector() noexcept;
    ~AudioDirector();

    AudioDirector(const AudioDirector&) = delete;
    AudioDirector& operator=(const AudioDirector&) = delete;
    AudioDirector(AudioDirector&&) = delete;
    AudioDirector& operator=(AudioDirector&&) = delete;

    [[nodiscard]] bool initialize(
        std::filesystem::path asset_root = {}) noexcept;

    void set_scene(Scene scene, int arena_index, int story_stage) noexcept;
    void set_paused(bool paused) noexcept;
    void toggle_music() noexcept;
    void toggle_sfx() noexcept;
    void toggle_voice() noexcept;
    void set_master_volume(int percent) noexcept;
    void update() noexcept;
    void stop() noexcept;

    void play_ui_move() noexcept;
    void play_ui_confirm() noexcept;
    void play_combat_event(std::string_view event_name) noexcept;
    void play_fighter_bark(std::string_view fighter_id) noexcept;
    void play_announcer(std::string_view callout,
                        std::string_view language = "en") noexcept;
    void play_crowd_chant() noexcept;

    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool music_enabled() const noexcept;
    [[nodiscard]] bool sfx_enabled() const noexcept;
    [[nodiscard]] bool voice_enabled() const noexcept;
    [[nodiscard]] int master_volume() const noexcept;
    [[nodiscard]] const std::filesystem::path& asset_root() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace potreby::audio
