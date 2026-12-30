#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace potreby {

// Bounded, renderer-agnostic presentation state. This module never reads or
// mutates combat state and is advanced independently from the authoritative
// 60 Hz simulation.
inline constexpr std::size_t kArcadeFxParticleCapacity = 384;
inline constexpr std::size_t kArcadeFxRingCapacity = 24;
inline constexpr std::uint32_t kArcadeFxTicksPerSecond = 120;

enum class ArcadeFxCue : std::uint8_t {
    Hit, Counter, Block, GuardBreak, Signature, Desperation, RoundFinish
};

enum class ArcadeFxParticleKind : std::uint8_t {
    Spark, Ember, Dust, Shard
};

struct ArcadeFxColor {
    std::uint8_t red = 255;
    std::uint8_t green = 230;
    std::uint8_t blue = 0;
};

struct ArcadeFxParticle {
    float x = 0.0F;
    float y = 0.0F;
    float velocity_x = 0.0F;
    float velocity_y = 0.0F;
    float life_seconds = 0.0F;
    float total_life_seconds = 0.0F;
    float size = 1.0F;
    float rotation = 0.0F;
    float angular_velocity = 0.0F;
    ArcadeFxColor color{};
    ArcadeFxParticleKind kind = ArcadeFxParticleKind::Spark;
    bool active = false;
};

struct ArcadeFxRing {
    float x = 0.0F;
    float y = 0.0F;
    float radius = 0.0F;
    float expansion_speed = 0.0F;
    float life_seconds = 0.0F;
    float total_life_seconds = 0.0F;
    float thickness = 1.0F;
    ArcadeFxColor color{};
    std::uint8_t style = 0;
    bool active = false;
};

struct ArcadeFxFrame {
    std::array<ArcadeFxParticle, kArcadeFxParticleCapacity> particles{};
    std::array<ArcadeFxRing, kArcadeFxRingCapacity> rings{};
    std::size_t particle_count = 0;
    std::size_t ring_count = 0;

    float camera_offset_x = 0.0F;
    float camera_offset_y = 0.0F;
    float camera_zoom = 1.0F;
    float flash_x = 0.0F;
    float flash_y = 0.0F;
    float chromatic_shift = 0.0F;
    float hit_flash = 0.0F;
    float vignette = 0.0F;
    float scanline_strength = 0.0F;
    float cinematic_bars = 0.0F;
};

class ArcadePresentationFx {
public:
    ArcadePresentationFx() noexcept;

    // Resets presentation state for a new round. The seed affects visual
    // randomness only; it is not part of combat determinism or replay hashes.
    void reset(std::uint64_t visual_seed = 0x505452425F465831ULL) noexcept;

    // Event sequence numbers are monotonic within a round. Duplicate or stale
    // events are rejected so a repeated render pass cannot emit cues twice.
    [[nodiscard]] bool trigger(std::uint64_t event_sequence,
                               ArcadeFxCue cue,
                               float x,
                               float y,
                               float intensity = 1.0F,
                               ArcadeFxColor accent = {}) noexcept;

    // Advances presentation at a fixed 120 Hz accumulator. Frame stalls are
    // bounded and the authoritative combat clock remains completely separate.
    void advance(double elapsed_seconds) noexcept;

    [[nodiscard]] const ArcadeFxFrame& frame() const noexcept;
    [[nodiscard]] std::uint64_t lastEventSequence() const noexcept;

private:
    std::uint64_t random_state_ = 0;
    std::uint64_t last_event_sequence_ = 0;
    double accumulator_seconds_ = 0.0;
    float camera_shake_amplitude_ = 0.0F;
    float camera_phase_ = 0.0F;
    float zoom_kick_ = 0.0F;
    ArcadeFxFrame frame_{};

    [[nodiscard]] std::uint32_t randomU32() noexcept;
    [[nodiscard]] float randomUnit() noexcept;
    [[nodiscard]] float randomRange(float minimum, float maximum) noexcept;

    void spawnParticle(float x, float y, float velocity_x, float velocity_y,
                       float life, float size, ArcadeFxColor color,
                       ArcadeFxParticleKind kind, float rotation,
                       float angular_velocity) noexcept;
    void spawnRing(float x, float y, float radius, float expansion_speed,
                   float life, float thickness, ArcadeFxColor color,
                   std::uint8_t style) noexcept;
    void step() noexcept;
};

} // namespace potreby
