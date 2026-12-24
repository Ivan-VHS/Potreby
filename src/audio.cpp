#include "potreby/audio.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace potreby {

std::size_t Pcm16Clip::frame_count() const noexcept {
    if (channels == 0) return 0;
    return samples.size() / channels;
}

std::uint16_t AudioEnvelope::gain_at(std::uint64_t frame,
                                     std::uint64_t total_frames) const noexcept {
    if (total_frames == 0 || frame >= total_frames) return 0;
    const std::uint64_t remaining = total_frames - frame;
    std::uint64_t gain = peak_q15;
    if (attack_frames > 0 && frame < attack_frames) {
        gain = (static_cast<std::uint64_t>(peak_q15) * (frame + 1U)) / attack_frames;
    } else {
        gain = sustain_q15;
    }
    if (release_frames > 0 && remaining <= release_frames) {
        const std::uint64_t release_gain =
            (static_cast<std::uint64_t>(sustain_q15) * (remaining - 1U)) / release_frames;
        gain = std::min(gain, release_gain);
    }
    return static_cast<std::uint16_t>(std::min<std::uint64_t>(gain, 32767U));
}

std::vector<std::int16_t> AudioMixer::mix(std::span<const AudioVoice> voices,
                                         std::uint64_t timeline_start,
                                         std::size_t output_frames,
                                         std::uint16_t output_channels) const {
    if (output_channels != 1 && output_channels != 2) {
        throw std::invalid_argument("AudioMixer supports one or two output channels");
    }
    if (output_frames > std::numeric_limits<std::size_t>::max() / output_channels) {
        throw std::length_error("audio output buffer is too large");
    }

    std::vector<std::int64_t> accumulation(output_frames * output_channels, 0);
    for (const AudioVoice& voice : voices) {
        if (voice.clip == nullptr) continue;
        const Pcm16Clip& clip = *voice.clip;
        if (clip.sample_rate_hz == 0 || (clip.channels != 1 && clip.channels != 2)) {
            throw std::invalid_argument("audio clip format must be mono or stereo PCM16");
        }
        if (clip.samples.size() % clip.channels != 0) {
            throw std::invalid_argument("audio clip sample count is not channel-aligned");
        }
        const std::size_t source_frames = clip.frame_count();
        for (std::size_t frame = 0; frame < output_frames; ++frame) {
            const std::uint64_t absolute = timeline_start + frame;
            if (absolute < voice.start_frame) continue;
            const std::uint64_t age = absolute - voice.start_frame;
            if (age >= source_frames) continue;
            const std::uint32_t envelope = voice.envelope.gain_at(age, source_frames);
            const std::uint32_t gain =
                (static_cast<std::uint32_t>(voice.gain_q15) * envelope) / 32767U;
            const std::size_t source_index = static_cast<std::size_t>(age) * clip.channels;
            for (std::uint16_t channel = 0; channel < output_channels; ++channel) {
                std::int32_t sample = 0;
                if (clip.channels == 1) {
                    sample = clip.samples[source_index];
                } else if (output_channels == 1) {
                    sample = (static_cast<std::int32_t>(clip.samples[source_index]) +
                              static_cast<std::int32_t>(clip.samples[source_index + 1U])) / 2;
                } else {
                    sample = clip.samples[source_index + channel];
                }
                accumulation[frame * output_channels + channel] +=
                    (static_cast<std::int64_t>(sample) * gain) / 32767;
            }
        }
    }

    std::vector<std::int16_t> output(accumulation.size());
    for (std::size_t index = 0; index < accumulation.size(); ++index) {
        const auto bounded = std::clamp<std::int64_t>(
            accumulation[index], std::numeric_limits<std::int16_t>::min(),
            std::numeric_limits<std::int16_t>::max());
        output[index] = static_cast<std::int16_t>(bounded);
    }
    return output;
}

} // namespace potreby
