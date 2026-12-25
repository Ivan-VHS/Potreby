#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <atomic>
#include <cstdint>

namespace potreby::audio {

class LiveAudio final {
public:
    LiveAudio() noexcept = default;
    ~LiveAudio();
    LiveAudio(const LiveAudio&) = delete;
    LiveAudio& operator=(const LiveAudio&) = delete;

    [[nodiscard]] bool open() noexcept;
    [[nodiscard]] bool ready() const noexcept { return device_ != 0; }
    [[nodiscard]] bool submit(const combat::CombatEvent& event) noexcept;

private:
    struct Command {
        std::uint8_t type{};
        std::uint8_t player{};
        std::uint16_t damage{};
        std::uint16_t counter_damage{};
        std::uint8_t combo{};
    };

    struct Voice {
        bool active{};
        std::uint8_t type{};
        std::uint32_t position{};
        std::uint32_t length{};
        std::uint32_t noise_state{};
        double phase{};
        float frequency{};
        float frequency_end{};
        float gain{};
        float pan{};
    };

    static constexpr std::uint32_t kQueueCapacity = 256;
    static constexpr std::size_t kVoiceCount = 24;
    static constexpr std::uint32_t kSampleRate = 48000;

    static void audio_callback(void* userdata, unsigned char* stream, int length) noexcept;
    void render(float* output, std::size_t frame_count) noexcept;
    void start_voice(const Command& command) noexcept;
    [[nodiscard]] bool enqueue(const Command& command) noexcept;

    std::uint32_t device_{};
    std::uint32_t sample_rate_{kSampleRate};
    bool audio_initialized_{};
    std::array<Command, kQueueCapacity> queue_{};
    std::atomic<std::uint32_t> write_index_{0};
    std::atomic<std::uint32_t> read_index_{0};
    std::array<Voice, kVoiceCount> voices_{};
    std::uint32_t voice_sequence_{0};
};

} // namespace potreby::audio
