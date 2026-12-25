#include "live_audio.hpp"

#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace potreby::audio {
namespace {
constexpr double kTau = 6.28318530717958647692;

float clamp_gain(float value) noexcept {
    return std::clamp(value, 0.0f, 0.95f);
}
}

LiveAudio::~LiveAudio() {
    if (device_ != 0) {
        SDL_PauseAudioDevice(device_, 1);
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }
    if (audio_initialized_) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        audio_initialized_ = false;
    }
}

bool LiveAudio::open() noexcept {
    if (device_ != 0) return true;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    audio_initialized_ = true;

    SDL_AudioSpec desired{};
    desired.freq = static_cast<int>(kSampleRate);
    desired.format = AUDIO_F32SYS;
    desired.channels = 2;
    desired.samples = 256;
    desired.callback = &LiveAudio::audio_callback;
    desired.userdata = this;

    SDL_AudioSpec obtained{};
    const SDL_AudioDeviceID opened = SDL_OpenAudioDevice(
        nullptr, 0, &desired, &obtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
    if (opened == 0 || obtained.format != AUDIO_F32SYS || obtained.channels != 2 ||
        obtained.freq < 8000 || obtained.freq > 192000) {
        if (opened != 0) SDL_CloseAudioDevice(opened);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        audio_initialized_ = false;
        return false;
    }
    device_ = opened;
    sample_rate_ = static_cast<std::uint32_t>(obtained.freq);
    SDL_PauseAudioDevice(device_, 0);
    return true;
}

bool LiveAudio::enqueue(const Command& command) noexcept {
    const std::uint32_t write = write_index_.load(std::memory_order_relaxed);
    const std::uint32_t read = read_index_.load(std::memory_order_acquire);
    if (write - read >= kQueueCapacity) return false;
    queue_[write % kQueueCapacity] = command;
    write_index_.store(write + 1u, std::memory_order_release);
    return true;
}

bool LiveAudio::submit(const combat::CombatEvent& event) noexcept {
    if (device_ == 0) return false;
    const auto type = static_cast<std::uint8_t>(event.type);
    if (type > static_cast<std::uint8_t>(combat::Event::RoundFinished)) return false;
    Command command{};
    command.type = type;
    command.player = static_cast<std::uint8_t>(event.attacker > 1u ? 0u : event.attacker);
    command.damage = event.damage;
    command.counter_damage = event.counter_damage;
    command.combo = static_cast<std::uint8_t>(event.combo);
    return enqueue(command);
}

void LiveAudio::audio_callback(void* userdata, unsigned char* stream, int length) noexcept {
    if (userdata == nullptr || stream == nullptr || length <= 0) return;
    auto* self = static_cast<LiveAudio*>(userdata);
    const auto byte_count = static_cast<std::size_t>(length);
    std::memset(stream, 0, byte_count);
    auto* output = reinterpret_cast<float*>(stream);
    self->render(output, byte_count / (sizeof(float) * 2u));
}

void LiveAudio::start_voice(const Command& command) noexcept {
    Voice* selected = nullptr;
    const std::uint32_t voice_id = voice_sequence_++;
    for (auto& voice : voices_) {
        if (!voice.active) { selected = &voice; break; }
    }
    if (selected == nullptr) {
        selected = &voices_[voice_id % kVoiceCount];
    }

    static constexpr float base_frequency[] = {
        330.0f, 780.0f, 980.0f, 92.0f, 1320.0f, 186.0f, 520.0f, 280.0f
    };
    static constexpr std::uint32_t duration_ms[] = {130u, 48u, 24u, 82u, 64u, 105u, 68u, 180u};
    const std::size_t type = std::min<std::size_t>(command.type, 7u);
    const float damage_boost = std::min(0.18f, static_cast<float>(command.damage) / 90.0f);
    const float combo_boost = command.combo == static_cast<std::uint8_t>(combat::Combo::None) ? 0.0f : 0.06f;
    const float counter_boost = command.counter_damage > 0 ? 0.12f : 0.0f;
    const float base_gain[] = {0.30f, 0.20f, 0.105f, 0.75f, 0.60f, 0.72f, 0.22f, 0.58f};

    selected->active = true;
    selected->type = command.type;
    selected->position = 0;
    selected->length = sample_rate_ * duration_ms[type] / 1000u;
    selected->noise_state = 0x9e3779b9u ^ (voice_id * 0x85ebca6bu) ^
                            (static_cast<std::uint32_t>(command.player) << 24u);
    if (selected->noise_state == 0u) selected->noise_state = 0x6d2b79f5u;
    selected->phase = 0.0;
    selected->frequency = base_frequency[type];
    selected->frequency_end = type == 3u ? 48.0f : base_frequency[type] * 0.58f;
    selected->gain = clamp_gain(base_gain[type] + damage_boost + combo_boost + counter_boost);
    selected->pan = command.player == 0u ? -0.26f : 0.26f;
}

void LiveAudio::render(float* output, std::size_t frame_count) noexcept {
    std::uint32_t read = read_index_.load(std::memory_order_relaxed);
    const std::uint32_t write = write_index_.load(std::memory_order_acquire);
    while (read != write) {
        start_voice(queue_[read % kQueueCapacity]);
        ++read;
    }
    read_index_.store(read, std::memory_order_release);

    for (std::size_t frame = 0; frame < frame_count; ++frame) {
        float left = 0.0f;
        float right = 0.0f;
        for (auto& voice : voices_) {
            if (!voice.active) continue;
            const float progress = static_cast<float>(voice.position) /
                                   static_cast<float>(std::max(1u, voice.length));
            const float envelope = (1.0f - progress) * (1.0f - progress);
            voice.noise_state ^= voice.noise_state << 13u;
            voice.noise_state ^= voice.noise_state >> 17u;
            voice.noise_state ^= voice.noise_state << 5u;
            const float noise = static_cast<float>(voice.noise_state & 0xffffu) / 32767.5f - 1.0f;
            const double frequency = static_cast<double>(voice.frequency) +
                (static_cast<double>(voice.frequency_end - voice.frequency) * progress);
            const float tonal = static_cast<float>(std::sin(voice.phase));
            voice.phase += kTau * frequency / static_cast<double>(sample_rate_);
            const float noise_mix = voice.type == static_cast<std::uint8_t>(combat::Event::AttackBlocked) ? 0.42f : 0.30f;
            const float sample = (tonal * (1.0f - noise_mix) + noise * noise_mix) *
                                 envelope * voice.gain;
            const float pan_left = std::sqrt(0.5f * (1.0f - voice.pan));
            const float pan_right = std::sqrt(0.5f * (1.0f + voice.pan));
            left += sample * pan_left;
            right += sample * pan_right;
            ++voice.position;
            if (voice.position >= voice.length) voice.active = false;
        }
        output[frame * 2u] = std::clamp(left / (1.0f + std::abs(left) * 0.25f), -0.92f, 0.92f);
        output[frame * 2u + 1u] = std::clamp(right / (1.0f + std::abs(right) * 0.25f), -0.92f, 0.92f);
    }
}

} // namespace potreby::audio
