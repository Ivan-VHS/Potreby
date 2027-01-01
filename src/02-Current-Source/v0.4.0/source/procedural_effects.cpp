#include "procedural_effects.hpp"

#include <algorithm>
#include <cmath>

namespace potreby {
namespace {
constexpr std::uint64_t kPcgMultiplier = 6364136223846793005ULL;
constexpr std::uint64_t kDustStream = 0xD057A11D5EED0001ULL;
constexpr std::uint64_t kImpactStream = 0x1A2B3C4D5EED0002ULL;
constexpr std::uint64_t kDebrisStream = 0xDEB2155EED0003ULL;
constexpr std::uint64_t kGuardStream = 0x6A4D5EED0004ULL;
constexpr float kPi = 3.14159265358979323846F;
constexpr float kTau = 2.0F * kPi;
constexpr float kEpsilon = 0.0001F;

[[nodiscard]] float clamp_finite(float value, float low, float high) noexcept
{
    if (!std::isfinite(value)) return low;
    return std::clamp(value, low, high);
}

[[nodiscard]] std::uint32_t mix32(std::uint32_t value) noexcept
{
    value ^= value >> 16U;
    value *= 0x7FEB352DU;
    value ^= value >> 15U;
    value *= 0x846CA68BU;
    value ^= value >> 16U;
    return value;
}

[[nodiscard]] std::uint32_t coordinate_hash(std::int32_t x, std::int32_t y,
                                             std::uint32_t seed) noexcept
{
    return mix32(static_cast<std::uint32_t>(x) * 0x9E3779B9U ^
                 static_cast<std::uint32_t>(y) * 0x85EBCA6BU ^ seed);
}

[[nodiscard]] float hash_unit(std::int32_t x, std::int32_t y,
                              std::uint32_t seed) noexcept
{
    return static_cast<float>(coordinate_hash(x, y, seed) >> 8U) / 16777215.0F;
}

[[nodiscard]] float smooth_step(float value) noexcept
{
    const float t = std::clamp(value, 0.0F, 1.0F);
    return t * t * (3.0F - 2.0F * t);
}

[[nodiscard]] float value_noise(float x, float y, std::uint32_t seed) noexcept
{
    const float fx = std::floor(x);
    const float fy = std::floor(y);
    const auto ix = static_cast<std::int32_t>(fx);
    const auto iy = static_cast<std::int32_t>(fy);
    const float tx = smooth_step(x - fx);
    const float ty = smooth_step(y - fy);
    const float top_left = hash_unit(ix, iy, seed);
    const float top_right = hash_unit(ix + 1, iy, seed);
    const float bottom_left = hash_unit(ix, iy + 1, seed);
    const float bottom_right = hash_unit(ix + 1, iy + 1, seed);
    const float top = top_left + (top_right - top_left) * tx;
    const float bottom = bottom_left + (bottom_right - bottom_left) * tx;
    return top + (bottom - top) * ty;
}

[[nodiscard]] DeterministicRng& select_rng(FxParticleKind kind,
                                           DeterministicRng& dust,
                                           DeterministicRng& impact,
                                           DeterministicRng& debris,
                                           DeterministicRng& guard) noexcept
{
    switch (kind) {
    case FxParticleKind::Dust: return dust;
    case FxParticleKind::Impact: return impact;
    case FxParticleKind::Debris: return debris;
    case FxParticleKind::GuardSpark: return guard;
    }
    return dust;
}
} // namespace

void DeterministicRng::seed(std::uint64_t initial_state, std::uint64_t stream) noexcept
{
    state_ = 0U;
    increment_ = (stream << 1U) | 1U;
    (void)next_u32();
    state_ += initial_state;
    (void)next_u32();
}

std::uint32_t DeterministicRng::next_u32() noexcept
{
    const std::uint64_t old_state = state_;
    state_ = old_state * kPcgMultiplier + increment_;
    const std::uint32_t xorshifted = static_cast<std::uint32_t>(
        ((old_state >> 18U) ^ old_state) >> 27U);
    const std::uint32_t rotation = static_cast<std::uint32_t>(old_state >> 59U);
    return (xorshifted >> rotation) |
           (xorshifted << ((0U - rotation) & 31U));
}

float DeterministicRng::unit() noexcept
{
    return static_cast<float>(next_u32() >> 8U) / 16777216.0F;
}

float DeterministicRng::range(float minimum, float maximum) noexcept
{
    if (!std::isfinite(minimum) || !std::isfinite(maximum)) return 0.0F;
    if (maximum < minimum) std::swap(minimum, maximum);
    return minimum + unit() * (maximum - minimum);
}

void ProceduralEffects::reset(std::uint64_t seed_value) noexcept
{
    particle_count_ = 0U;
    replacement_cursor_ = 0U;
    replaced_particle_count_ = 0U;
    simulation_tick_ = 0U;
    accumulator_seconds_ = 0.0;
    camera_intensity_ = 0.0F;
    camera_phase_ = 0.0F;
    camera_age_ticks_ = 0U;
    camera_duration_ticks_ = 0U;
    dust_rng_.seed(seed_value ^ 0x9E3779B97F4A7C15ULL, kDustStream);
    impact_rng_.seed(seed_value ^ 0xD1B54A32D192ED03ULL, kImpactStream);
    debris_rng_.seed(seed_value ^ 0x94D049BB133111EBULL, kDebrisStream);
    guard_rng_.seed(seed_value ^ 0xBF58476D1CE4E5B9ULL, kGuardStream);
}

void ProceduralEffects::append_particle(const FxParticle& particle) noexcept
{
    if (particle_count_ < particles_.size()) {
        particles_[particle_count_++] = particle;
        return;
    }
    particles_[replacement_cursor_] = particle;
    replacement_cursor_ = (replacement_cursor_ + 1U) % particles_.size();
    ++replaced_particle_count_;
}

void ProceduralEffects::emit_burst(FxVec2 origin, std::uint32_t count,
                                   FxParticleKind kind, float strength) noexcept
{
    if (!std::isfinite(origin.x) || !std::isfinite(origin.y)) return;
    const float safe_strength = clamp_finite(strength, 0.0F, 8.0F);
    if (safe_strength <= 0.0F) return;
    auto& rng = select_rng(kind, dust_rng_, impact_rng_, debris_rng_, guard_rng_);
    const std::uint32_t bounded_count = std::min<std::uint32_t>(count, 512U);
    for (std::uint32_t index = 0U; index < bounded_count; ++index) {
        const float angle = rng.range(0.0F, kTau);
        float minimum_speed = 10.0F;
        float maximum_speed = 42.0F;
        float lifetime = rng.range(0.60F, 1.50F);
        float radius = rng.range(1.0F, 2.6F);
        switch (kind) {
        case FxParticleKind::Dust:
            minimum_speed = 12.0F;
            maximum_speed = 38.0F;
            lifetime = rng.range(0.65F, 1.65F);
            radius = rng.range(1.2F, 3.0F);
            break;
        case FxParticleKind::Impact:
            minimum_speed = 55.0F;
            maximum_speed = 165.0F;
            lifetime = rng.range(0.24F, 0.62F);
            radius = rng.range(1.8F, 4.0F);
            break;
        case FxParticleKind::Debris:
            minimum_speed = 28.0F;
            maximum_speed = 92.0F;
            lifetime = rng.range(0.45F, 1.20F);
            radius = rng.range(1.5F, 3.8F);
            break;
        case FxParticleKind::GuardSpark:
            minimum_speed = 60.0F;
            maximum_speed = 130.0F;
            lifetime = rng.range(0.12F, 0.34F);
            radius = rng.range(1.0F, 2.4F);
            break;
        }
        const float speed = rng.range(minimum_speed, maximum_speed) * safe_strength;
        const float upward_bias = kind == FxParticleKind::Dust ? -0.32F : -0.08F;
        FxParticle particle{};
        particle.position = origin;
        particle.velocity = {std::cos(angle) * speed,
                             std::sin(angle) * speed + upward_bias * speed};
        particle.lifetime_seconds = lifetime;
        particle.radius = radius * std::sqrt(safe_strength);
        particle.alpha = rng.range(0.48F, 0.92F);
        particle.rotation = rng.range(0.0F, kTau);
        particle.kind = kind;
        append_particle(particle);
    }
}

void ProceduralEffects::advance(double elapsed_seconds) noexcept
{
    if (!std::isfinite(elapsed_seconds) || elapsed_seconds <= 0.0) return;
    accumulator_seconds_ += std::min(elapsed_seconds, 0.25);
    constexpr double step_seconds = static_cast<double>(kFxTickSeconds);
    while (accumulator_seconds_ + 1.0e-7 >= step_seconds) {
        step_one_tick();
        accumulator_seconds_ -= step_seconds;
    }
    if (accumulator_seconds_ < 0.0) accumulator_seconds_ = 0.0;
}

void ProceduralEffects::advance_ticks(std::uint32_t ticks) noexcept
{
    for (std::uint32_t index = 0U; index < ticks; ++index) step_one_tick();
}

void ProceduralEffects::step_one_tick() noexcept
{
    ++simulation_tick_;
    constexpr float dt = kFxTickSeconds;
    constexpr float gravity = 72.0F;
    std::size_t write_index = 0U;
    for (std::size_t index = 0U; index < particle_count_; ++index) {
        FxParticle particle = particles_[index];
        particle.age_seconds += dt;
        if (particle.age_seconds >= particle.lifetime_seconds) continue;

        const auto cell_x = static_cast<std::int32_t>(std::floor(particle.position.x / 28.0F));
        const auto cell_y = static_cast<std::int32_t>(std::floor(particle.position.y / 28.0F));
        const auto noise = coordinate_hash(cell_x, cell_y,
            static_cast<std::uint32_t>(simulation_tick_ / 3U));
        const float turbulence_x = (static_cast<float>(noise & 0xFFFFU) / 32767.5F - 1.0F) * 7.0F;
        const float turbulence_y = (static_cast<float>((noise >> 16U) & 0xFFFFU) /
                                    32767.5F - 1.0F) * 5.0F;
        const float gravity_scale = particle.kind == FxParticleKind::Dust ? 0.22F :
                                    particle.kind == FxParticleKind::Debris ? 1.8F : 1.0F;
        particle.velocity.x += turbulence_x * dt;
        particle.velocity.y += (gravity * gravity_scale + turbulence_y) * dt;
        const float drag = particle.kind == FxParticleKind::Dust ? 0.992F : 0.982F;
        particle.velocity.x *= drag;
        particle.velocity.y *= drag;
        particle.position.x += particle.velocity.x * dt;
        particle.position.y += particle.velocity.y * dt;
        particle.rotation += dt * (particle.kind == FxParticleKind::Dust ? 1.1F : 3.2F);
        const float remaining = 1.0F - particle.age_seconds / particle.lifetime_seconds;
        particle.alpha = clamp_finite(remaining, 0.0F, 1.0F);
        particles_[write_index++] = particle;
    }
    particle_count_ = write_index;
    if (camera_age_ticks_ < camera_duration_ticks_) ++camera_age_ticks_;
}

void ProceduralEffects::trigger_camera_impulse(float intensity,
                                               std::uint32_t duration_ticks,
                                               std::uint64_t event_seed) noexcept
{
    const float safe_intensity = clamp_finite(intensity, 0.0F, 32.0F);
    if (safe_intensity <= 0.0F || duration_ticks == 0U) return;
    if (safe_intensity >= camera_intensity_ || camera_age_ticks_ >= camera_duration_ticks_) {
        camera_intensity_ = safe_intensity;
        camera_duration_ticks_ = std::max<std::uint32_t>(1U, duration_ticks);
        camera_age_ticks_ = 0U;
        const std::uint32_t mixed = mix32(static_cast<std::uint32_t>(event_seed) ^
            static_cast<std::uint32_t>(event_seed >> 32U));
        camera_phase_ = static_cast<float>(mixed) / 4294967295.0F * kTau;
    }
}

std::span<const FxParticle> ProceduralEffects::particles() const noexcept
{
    return {particles_.data(), particle_count_};
}

FxVec2 ProceduralEffects::camera_offset() const noexcept
{
    if (camera_duration_ticks_ == 0U || camera_age_ticks_ >= camera_duration_ticks_)
        return {};
    const float progress = static_cast<float>(camera_age_ticks_) /
                           static_cast<float>(camera_duration_ticks_);
    const float envelope = (1.0F - progress) * (1.0F - progress);
    const float phase = static_cast<float>(simulation_tick_) * 0.83F + camera_phase_;
    const float fine = std::sin(phase * 3.7F) * 0.24F * envelope;
    return {
        std::sin(phase) * camera_intensity_ * envelope + fine,
        std::cos(phase * 1.13F) * camera_intensity_ * envelope * 0.42F
    };
}

std::uint64_t ProceduralEffects::simulation_tick() const noexcept { return simulation_tick_; }
std::size_t ProceduralEffects::replaced_particle_count() const noexcept
{
    return replaced_particle_count_;
}

void SecondaryMotionChain::reset(FxVec2 anchor, std::size_t point_count,
                                 float segment_length) noexcept
{
    point_count_ = std::clamp<std::size_t>(point_count, 2U, kCapacity);
    segment_length_ = clamp_finite(segment_length, 0.5F, 64.0F);
    for (std::size_t index = 0U; index < point_count_; ++index) {
        const float distance = static_cast<float>(index) * segment_length_;
        const FxVec2 point{anchor.x - distance * 0.55F, anchor.y + distance * 0.82F};
        points_[index] = point;
        previous_[index] = point;
    }
    points_[0] = anchor;
    previous_[0] = anchor;
    initialized_ = true;
}

void SecondaryMotionChain::step(FxVec2 anchor, FxVec2 wind, FxVec2 gravity,
                                float dt, float damping) noexcept
{
    if (!std::isfinite(anchor.x) || !std::isfinite(anchor.y)) return;
    if (!initialized_) reset(anchor);
    dt = clamp_finite(dt, 0.0F, 0.05F);
    damping = clamp_finite(damping, 0.0F, 1.0F);
    if (dt <= 0.0F) {
        points_[0] = anchor;
        previous_[0] = anchor;
        return;
    }

    const float dt_squared = dt * dt;
    for (std::size_t index = 1U; index < point_count_; ++index) {
        const FxVec2 current = points_[index];
        const FxVec2 velocity{(current.x - previous_[index].x) * damping,
                              (current.y - previous_[index].y) * damping};
        previous_[index] = current;
        points_[index].x += velocity.x + (gravity.x + wind.x) * dt_squared;
        points_[index].y += velocity.y + (gravity.y + wind.y) * dt_squared;
    }

    constexpr std::size_t kConstraintIterations = 5U;
    for (std::size_t iteration = 0U; iteration < kConstraintIterations; ++iteration) {
        points_[0] = anchor;
        for (std::size_t index = 1U; index < point_count_; ++index) {
            const FxVec2 delta{points_[index].x - points_[index - 1U].x,
                               points_[index].y - points_[index - 1U].y};
            const float distance_squared = delta.x * delta.x + delta.y * delta.y;
            if (!std::isfinite(distance_squared) || distance_squared <= kEpsilon * kEpsilon) {
                points_[index].x = points_[index - 1U].x - segment_length_ * 0.55F;
                points_[index].y = points_[index - 1U].y + segment_length_ * 0.82F;
                continue;
            }
            const float distance = std::sqrt(distance_squared);
            const float correction = (distance - segment_length_) / distance;
            points_[index].x -= delta.x * correction;
            points_[index].y -= delta.y * correction;
        }
    }
    points_[0] = anchor;
}

std::span<const FxVec2> SecondaryMotionChain::points() const noexcept
{
    return {points_.data(), point_count_};
}
bool SecondaryMotionChain::initialized() const noexcept { return initialized_; }

SurfaceWeathering sample_surface_weathering(FxVec2 world_position,
                                             std::uint32_t object_seed) noexcept
{
    if (!std::isfinite(world_position.x) || !std::isfinite(world_position.y)) return {};
    world_position.x = std::clamp(world_position.x, -1000000.0F, 1000000.0F);
    world_position.y = std::clamp(world_position.y, -1000000.0F, 1000000.0F);
    const float coarse = value_noise(world_position.x * 0.018F,
                                     world_position.y * 0.018F,
                                     object_seed ^ 0xA341316CU);
    const float medium = value_noise(world_position.x * 0.071F,
                                     world_position.y * 0.071F,
                                     object_seed ^ 0xC8013EA4U);
    const float fine = value_noise(world_position.x * 0.24F,
                                   world_position.y * 0.24F,
                                   object_seed ^ 0xAD90777DU);
    const float scratch_signal = value_noise(world_position.x * 0.43F,
                                              world_position.y * 0.07F,
                                              object_seed ^ 0x7E95761EU);
    SurfaceWeathering result{};
    result.rust = std::clamp((coarse * 0.58F + medium * 0.30F + fine * 0.12F - 0.43F) * 1.8F,
                             0.0F, 1.0F);
    result.dust = std::clamp((medium * 0.62F + fine * 0.38F - 0.34F) * 1.55F,
                             0.0F, 1.0F);
    result.scratches = std::clamp((scratch_signal - 0.79F) * 4.7F, 0.0F, 1.0F);
    const float edge_signal = std::min({
        std::abs(world_position.x), std::abs(world_position.y),
        std::abs(world_position.x - 1280.0F), std::abs(world_position.y - 720.0F)
    });
    result.edge_wear = std::clamp(1.0F - edge_signal / 58.0F, 0.0F, 1.0F);
    return result;
}

} // namespace potreby
