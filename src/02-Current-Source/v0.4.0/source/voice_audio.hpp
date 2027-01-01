#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace potreby::audio {

enum class VoiceStyle : std::uint8_t {
    Male = 0,
    Female = 1
};

enum class VoiceCue : std::uint8_t {
    Impact = 0,
    Counter,
    GuardBreak,
    Signature,
    Ultimate,
    Victory,
    Defeat
};

// Presentation-only voice playback. It never advances or mutates combat state.
class VoiceAudio final {
public:
    VoiceAudio() noexcept = default;
    ~VoiceAudio();

    VoiceAudio(const VoiceAudio&) = delete;
    VoiceAudio& operator=(const VoiceAudio&) = delete;

    [[nodiscard]] bool open(const std::filesystem::path& asset_root) noexcept;
    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool enabled() const noexcept { return enabled_; }
    void set_enabled(bool enabled) noexcept;

    [[nodiscard]] std::size_t clip_count(VoiceStyle style) const noexcept;

    // Default: player one uses the lower register; player two uses the higher.
    // POTREBY_PLAYER_ONE_VOICE / POTREBY_PLAYER_TWO_VOICE can override this
    // with "male" or "female" without changing fighter or combat data.
    [[nodiscard]] static VoiceStyle style_for_player(std::uint8_t player) noexcept;

    [[nodiscard]] bool play_for_player(std::uint8_t player,
                                       VoiceCue cue,
                                       std::uint64_t event_sequence) noexcept;
    [[nodiscard]] bool play(VoiceStyle style,
                            VoiceCue cue,
                            std::uint8_t actor,
                            std::uint64_t event_sequence) noexcept;

    void stop() noexcept;

private:
    std::filesystem::path asset_root_;
    std::vector<std::filesystem::path> male_clips_;
    std::vector<std::filesystem::path> female_clips_;
    std::string player_executable_ = "ffplay";
    bool enabled_ = true;
    std::uint64_t selection_sequence_ = 0;
    std::chrono::steady_clock::time_point last_started_{};

#ifdef _WIN32
    void* process_handle_ = nullptr;
#else
    std::int64_t process_id_ = -1;
#endif

    void reap_finished() noexcept;
    [[nodiscard]] bool spawn(const std::filesystem::path& clip) noexcept;
};

} // namespace potreby::audio
