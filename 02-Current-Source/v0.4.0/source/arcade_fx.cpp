#include "arcade_fx.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace potreby {
namespace {

constexpr double kStepSeconds =
    1.0 / static_cast<double>(kArcadeFxTicksPerSecond);
constexpr double kMaximumFrameSeconds = 0.25;
constexpr std::uint32_t kMaximumStepsPerAdvance = 32U;
constexpr float kPi = 3.14159265358979323846F;
constexpr float kTau = 6.28318530717958647692F;

struct CueProfile {
    std::uint8_t particles;
    std::uint8_t rings;
    float speed_min;
    float speed_max;
    float life_min;
    float life_max;
    float shake;
    float flash;
    float zoom;
    float chromatic;
    float vignette;
    float bars;
    ArcadeFxColor fallback_color;
    ArcadeFxParticleKind particle_kind;
};

[[nodiscard]] CueProfile profileFor(ArcadeFxCue cue) noexcept
{
    switch (cue) {
    case ArcadeFxCue::Hit:
        return {20, 1, 90.0F, 270.0F, 0.20F, 0.48F,
                5.0F, 0.16F, 0.018F, 0.7F, 0.28F, 0.0F,
                {255, 226, 153}, ArcadeFxParticleKind::Spark};
    case ArcadeFxCue::Counter:
        return {30, 2, 130.0F, 360.0F, 0.25F, 0.62F,
                9.0F, 0.30F, 0.035F, 1.8F, 0.48F, 0.04F,
                {255, 230, 0}, ArcadeFxParticleKind::Spark};
    case ArcadeFxCue::Block:
        return {12, 1, 55.0F, 190.0F, 0.16F, 0.34F,
                2.4F, 0.07F, 0.0F, 0.2F, 0.12F, 0.0F,
                {175, 205, 245}, ArcadeFxParticleKind::Dust};
    case ArcadeFxCue::GuardBreak:
        return {38, 2, 150.0F, 440.0F, 0.32F, 0.78F,
                13.0F, 0.42F, 0.052F, 2.8F, 0.75F, 0.08F,
                {255, 91, 54}, ArcadeFxParticleKind::Shard};
    case ArcadeFxCue::Signature:
        return {48, 3, 110.0F, 390.0F, 0.42F, 0.92F,
                12.0F, 0.40F, 0.060F, 3.2F, 0.82F, 0.16F,
                {255, 230, 0}, ArcadeFxParticleKind::Ember};
    case ArcadeFxCue::Desperation:
        return {64, 4, 160.0F, 520.0F, 0.48F, 1.10F,
                18.0F, 0.58F, 0.085F, 4.2F, 0.96F, 0.24F,
                {255, 75, 44}, ArcadeFxParticleKind::Ember};
    case ArcadeFxCue::RoundFinish:
        return {58, 4, 120.0F, 460.0F, 0.65F, 1.35F,
                15.0F, 0.52F, 0.072F, 3.8F, 0.95F, 0.30F,
                {255, 230, 0}, ArcadeFxParticleKind::Shard};
    }
    return {0, 0, 0.0F, 0.0F, 0.0F, 0.0F,
            0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 0.0F,
            {255, 230, 0}, ArcadeFxParticleKind::Spark};
}

[[nodiscard]] bool isBlack(ArcadeFxColor color) noexcept
{
    return color.red == 0U && color.green == 0U && color.blue == 0U;
}

[[nodiscard]] float clampFinite(float value, float minimum,
                                float maximum) noexcept
{
    if (!std::isfinite(value)) return minimum;
    return std::clamp(value, minimum, maximum);
}

[[nodiscard]] float decay(float value, float rate,
                          float elapsed) noexcept
{
    return value * std::exp(-rate * elapsed);
}

} // namespace

ArcadePresentationFx::ArcadePresentationFx() noexcept
{
    reset();
}

void ArcadePresentationFx::reset(std::uint64_t visual_seed) noexcept
{
    random_state_ = visual_seed == 0U ? 0x9E3779B97F4A7C15ULL : visual_seed;
    last_event_sequence_ = 0U;
    accumulator_seconds_ = 0.0;
    camera_shake_amplitude_ = 0.0F;
    camera_phase_ = 0.0F;
    zoom_kick_ = 0.0F;
    frame_ = {};
    frame_.camera_zoom = 1.0F;
}

std::uint32_t ArcadePresentationFx::randomU32() noexcept
{
    // SplitMix64: deterministic visual randomness isolated from combat RNG.
    random_state_ += 0x9E3779B97F4A7C15ULL;
    std::uint64_t value = random_state_;
    value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
    value ^= value >> 31U;
    return static_cast<std::uint32_t>(value >> 32U);
}

float ArcadePresentationFx::randomUnit() noexcept
{
    constexpr float inverse_max = 1.0F / 4294967295.0F;
    return static_cast<float>(randomU32()) * inverse_max;
}

float ArcadePresentationFx::randomRange(float minimum, float maximum) noexcept
{
    return minimum + (maximum - minimum) * randomUnit();
}

void ArcadePresentationFx::spawnParticle(float x, float y, float velocity_x,
                                         float velocity_y, float life, float size,
                                         ArcadeFxColor color,
                                         ArcadeFxParticleKind kind,
                                         float rotation,
                                         float angular_velocity) noexcept
{
    std::size_t slot = frame_.particles.size();
    float weakest_remaining = std::numeric_limits<float>::max();

    for (std::size_t index = 0; index < frame_.particles.size(); ++index) {
        const auto& candidate = frame_.particles[index];
        if (!candidate.active) {
            slot = index;
            break;
        }
        const float remaining = candidate.life_seconds /
                                std::max(0.001F, candidate.total_life_seconds);
        if (remaining < weakest_remaining) {
            weakest_remaining = remaining;
            slot = index;
        }
    }

    if (slot == frame_.particles.size()) return;
    auto& particle = frame_.particles[slot];
    const bool was_active = particle.active;
    particle.x = x;
    particle.y = y;
    particle.velocity_x = velocity_x;
    particle.velocity_y = velocity_y;
    particle.life_seconds = life;
    particle.total_life_seconds = life;
    particle.size = size;
    particle.rotation = rotation;
    particle.angular_velocity = angular_velocity;
    particle.color = color;
    particle.kind = kind;
    particle.active = true;
    if (!was_active) ++frame_.particle_count;
}

void ArcadePresentationFx::spawnRing(float x, float y, float radius,
                                     float expansion_speed, float life,
                                     float thickness, ArcadeFxColor color,
                                     std::uint8_t style) noexcept
{
    std::size_t slot = frame_.rings.size();
    float weakest_remaining = std::numeric_limits<float>::max();

    for (std::size_t index = 0; index < frame_.rings.size(); ++index) {
        const auto& candidate = frame_.rings[index];
        if (!candidate.active) {
            slot = index;
            break;
        }
        const float remaining = candidate.life_seconds /
                                std::max(0.001F, candidate.total_life_seconds);
        if (remaining < weakest_remaining) {
            weakest_remaining = remaining;
            slot = index;
        }
    }

    if (slot == frame_.rings.size()) return;
    auto& ring = frame_.rings[slot];
    const bool was_active = ring.active;
    ring.x = x;
    ring.y = y;
    ring.radius = radius;
    ring.expansion_speed = expansion_speed;
    ring.life_seconds = life;
    ring.total_life_seconds = life;
    ring.thickness = thickness;
    ring.color = color;
    ring.style = style;
    ring.active = true;
    if (!was_active) ++frame_.ring_count;
}

bool ArcadePresentationFx::trigger(std::uint64_t event_sequence,
                                   ArcadeFxCue cue, float x, float y,
                                   float intensity,
                                   ArcadeFxColor accent) noexcept
{
    if (event_sequence == 0U || event_sequence <= last_event_sequence_) {
        return false;
    }
    last_event_sequence_ = event_sequence;

    x = clampFinite(x, -10000.0F, 10000.0F);
    y = clampFinite(y, -10000.0F, 10000.0F);
    intensity = clampFinite(intensity, 0.15F, 2.5F);
    const CueProfile profile = profileFor(cue);
    if (isBlack(accent)) accent = profile.fallback_color;

    const float speed_scale = 0.72F + intensity * 0.28F;
    const float life_scale = 0.88F + intensity * 0.12F;
    const int particle_count = static_cast<int>(std::lround(
        static_cast<float>(profile.particles) * (0.62F + intensity * 0.38F)));

    for (int index = 0; index < particle_count; ++index) {
        const float angle = randomRange(-kPi * 0.92F, -kPi * 0.08F);
        const float speed = randomRange(profile.speed_min, profile.speed_max) *
                            speed_scale;
        const float horizontal_bias = randomRange(-0.28F, 0.28F);
        const float vx = std::cos(angle) * speed + horizontal_bias * speed;
        const float vy = std::sin(angle) * speed;
        const float life = randomRange(profile.life_min, profile.life_max) *
                           life_scale;
        const float size = randomRange(1.2F, 4.4F) * std::sqrt(intensity);
        const float rotation = randomRange(0.0F, kTau);
        const float spin = randomRange(-8.0F, 8.0F);
        ArcadeFxParticleKind kind = profile.particle_kind;
        if ((cue == ArcadeFxCue::Signature || cue == ArcadeFxCue::Desperation) &&
            (index % 5) == 0) {
            kind = ArcadeFxParticleKind::Spark;
        }
        spawnParticle(x + randomRange(-5.0F, 5.0F),
                      y + randomRange(-4.0F, 4.0F),
                      vx, vy, life, size, accent, kind, rotation, spin);
    }

    for (std::uint8_t index = 0; index < profile.rings; ++index) {
        const float offset = static_cast<float>(index) * 5.0F;
        const float life = 0.20F + static_cast<float>(index) * 0.065F +
                           profile.life_min * 0.35F;
        spawnRing(x, y, 7.0F + offset,
                  (cue == ArcadeFxCue::Block ? 115.0F : 185.0F) *
                      (0.8F + intensity * 0.2F),
                  life, 1.0F + static_cast<float>(index % 2U),
                  accent, static_cast<std::uint8_t>(index % 3U));
    }

    camera_shake_amplitude_ = std::min(
        22.0F, std::max(camera_shake_amplitude_, profile.shake * intensity));
    zoom_kick_ = std::min(0.12F, std::max(zoom_kick_, profile.zoom * intensity));
    frame_.camera_zoom = std::clamp(1.0F + zoom_kick_, 1.0F, 1.12F);
    frame_.hit_flash = std::max(frame_.hit_flash,
                                std::min(0.72F, profile.flash * intensity));
    frame_.flash_x = x;
    frame_.flash_y = y;
    frame_.chromatic_shift = std::max(
        frame_.chromatic_shift,
        std::min(5.0F, profile.chromatic * intensity));
    frame_.vignette = std::max(frame_.vignette, profile.vignette);
    frame_.scanline_strength = std::max(
        frame_.scanline_strength,
        cue == ArcadeFxCue::Block ? 0.10F : 0.24F);
    frame_.cinematic_bars = std::max(frame_.cinematic_bars, profile.bars);
    return true;
}

void ArcadePresentationFx::advance(double elapsed_seconds) noexcept
{
    if (!std::isfinite(elapsed_seconds) || elapsed_seconds <= 0.0) return;
    accumulator_seconds_ += std::min(elapsed_seconds, kMaximumFrameSeconds);

    std::uint32_t steps = 0U;
    while (accumulator_seconds_ + 1.0e-12 >= kStepSeconds &&
           steps < kMaximumStepsPerAdvance) {
        step();
        accumulator_seconds_ -= kStepSeconds;
        ++steps;
    }

    // A pathological host stall must never create an unbounded catch-up loop.
    if (steps == kMaximumStepsPerAdvance &&
        accumulator_seconds_ >= kStepSeconds) {
        accumulator_seconds_ = std::fmod(accumulator_seconds_, kStepSeconds);
    }
}

void ArcadePresentationFx::step() noexcept
{
    const float elapsed = static_cast<float>(kStepSeconds);

    for (auto& particle : frame_.particles) {
        if (!particle.active) continue;
        particle.life_seconds -= elapsed;
        if (particle.life_seconds <= 0.0F) {
            particle.life_seconds = 0.0F;
            particle.active = false;
            if (frame_.particle_count > 0U) --frame_.particle_count;
            continue;
        }

        particle.velocity_y += 520.0F * elapsed;
        particle.velocity_x *= 0.994F;
        particle.velocity_y *= 0.997F;
        particle.x += particle.velocity_x * elapsed;
        particle.y += particle.velocity_y * elapsed;
        particle.rotation += particle.angular_velocity * elapsed;
    }

    for (auto& ring : frame_.rings) {
        if (!ring.active) continue;
        ring.life_seconds -= elapsed;
        if (ring.life_seconds <= 0.0F) {
            ring.life_seconds = 0.0F;
            ring.active = false;
            if (frame_.ring_count > 0U) --frame_.ring_count;
            continue;
        }
        ring.radius += ring.expansion_speed * elapsed;
    }

    camera_phase_ += elapsed * 37.0F;
    camera_shake_amplitude_ = decay(camera_shake_amplitude_, 13.5F, elapsed);
    zoom_kick_ = decay(zoom_kick_, 10.0F, elapsed);
    frame_.hit_flash = decay(frame_.hit_flash, 10.5F, elapsed);
    frame_.chromatic_shift = decay(frame_.chromatic_shift, 8.5F, elapsed);
    frame_.vignette = decay(frame_.vignette, 3.2F, elapsed);
    frame_.scanline_strength = decay(frame_.scanline_strength, 2.0F, elapsed);
    frame_.cinematic_bars = decay(frame_.cinematic_bars, 1.9F, elapsed);

    frame_.camera_offset_x =
        std::sin(camera_phase_ * 1.73F) * camera_shake_amplitude_;
    frame_.camera_offset_y =
        std::sin(camera_phase_ * 2.31F + 0.73F) *
        camera_shake_amplitude_ * 0.46F;
    frame_.camera_zoom = std::clamp(1.0F + zoom_kick_, 1.0F, 1.12F);
}

const ArcadeFxFrame& ArcadePresentationFx::frame() const noexcept
{
    return frame_;
}

std::uint64_t ArcadePresentationFx::lastEventSequence() const noexcept
{
    return last_event_sequence_;
}

} // namespace potreby
