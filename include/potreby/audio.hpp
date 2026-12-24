#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace potreby {

struct Pcm16Clip {
    std::uint32_t sample_rate_hz = 48000;
    std::uint16_t channels = 2;
    std::vector<std::int16_t> samples;

    [[nodiscard]] std::size_t frame_count() const noexcept;
};

struct AudioEnvelope {
    std::uint32_t attack_frames = 0;
    std::uint32_t release_frames = 0;
    std::uint16_t peak_q15 = 32767;
    std::uint16_t sustain_q15 = 32767;

    [[nodiscard]] std::int16_t gain_at(std::uint64_t frame,
                                        std::uint64_t total_frames) const noexcept;
};

struct AudioVoice {
    const Pcm16Clip* clip = nullptr;
    std::uint64_t start_frame = 0;
    std::uint16_t gain_q15 = 32767;
    AudioEnvelope envelope{};
};

class AudioMixer final {
public:
    // Mixes to interleaved PCM16. Mono sources are duplicated to stereo;
    // stereo sources are averaged for mono output. No floating-point math.
    [[nodiscard]] std::vector<std::int16_t> mix(std::span<const AudioVoice> voices,
                                            std::uint64_t timeline_start,
                                            std::size_t output_frames,
                                          std::uint16_t output_channels) const;
};

} // namespace potreby
