#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace potreby {

inline constexpr std::size_t kMaxProceduralFxParticles = 1024;
inline constexpr float kFxTickSeconds = 1.0F / 60.0F;

enum class FxParticleKind : std::uint8_t { Dust, Impact, Debris, GuardSpark };

struct FxVec2 {
    float x = 0.0F;
    float y = 0.0F;
};

struct FxParticle {
    FxVec2 position{};
    FxVec2 velocity{};
    float age_seconds = 0.0F;
    float lifetime_seconds = 1.0F;
    float radius = 1.0F;
    float alpha = 1.0F;
    float rotation = 0.0F;
    FxParticleKind kind = FxParticleKind::Dust;
};

struct SurfaceWeathering {
    float rust = 0.0F;
    float dust = 0.0F;
    float scratches = 0.0F;
    float edge_wear = 0.0F;
};

class DeterministicRng {
public:
    void seed(std::uint64_t initial_state, std::uint64_t stream) noexcept;
    [[nodiscard]] std::uint32_t next_u32() noexcept;
    [[nodiscard]] float unit() noexcept;
    [[nodiscard]] float range(float minimum, float maximum) noexcept;
private:
    std::uint64_t state_ = 0U;
    std::uint64_t increment_ = 1U;
};

class ProceduralEffects {
public:
    void reset(std::uint64_t seed) noexcept;
    void emit_burst(FxVec2 origin, std::uint32_t count,
                    FxParticleKind kind, float strength = 1.0F) noexcept;
    void advance(double elapsed_seconds) noexcept;
    void advance_ticks(std::uint32_t ticks) noexcept;
    void trigger_camera_impulse(float intensity, std::uint32_t duration_ticks,
                                std::uint64_t event_seed) noexcept;

    [[nodiscard]] std::span<const FxParticle> particles() const noexcept;
    [[nodiscard]] FxVec2 camera_offset() const noexcept;
    [[nodiscard]] std::uint64_t simulation_tick() const noexcept;
    [[nodiscard]] std::size_t replaced_particle_count() const noexcept;

private:
    void step_one_tick() noexcept;
    void append_particle(const FxParticle& particle) noexcept;

    std::array<FxParticle, kMaxProceduralFxParticles> particles_{};
    std::size_t particle_count_ = 0U;
    std::size_t replacement_cursor_ = 0U;
    std::size_t replaced_particle_count_ = 0U;
    DeterministicRng dust_rng_{};
    DeterministicRng impact_rng_{};
    DeterministicRng debris_rng_{};
    DeterministicRng guard_rng_{};
    std::uint64_t simulation_tick_ = 0U;
    double accumulator_seconds_ = 0.0;
    float camera_intensity_ = 0.0F;
    float camera_phase_ = 0.0F;
    std::uint32_t camera_age_ticks_ = 0U;
    std::uint32_t camera_duration_ticks_ = 0U;
};

class SecondaryMotionChain {
public:
    static constexpr std::size_t kCapacity = 8U;
    void reset(FxVec2 anchor, std::size_t point_count = 6U,
               float segment_length = 8.0F) noexcept;
    void step(FxVec2 anchor, FxVec2 wind, FxVec2 gravity,
              float dt = kFxTickSeconds, float damping = 0.985F) noexcept;
    [[nodiscard]] std::span<const FxVec2> points() const noexcept;
    [[nodiscard]] bool initialized() const noexcept;
private:
    std::array<FxVec2, kCapacity> points_{};
    std::array<FxVec2, kCapacity> previous_{};
    std::size_t point_count_ = 0U;
    float segment_length_ = 8.0F;
    bool initialized_ = false;
};

[[nodiscard]] SurfaceWeathering sample_surface_weathering(
    FxVec2 world_position, std::uint32_t object_seed) noexcept;

} // namespace potreby
