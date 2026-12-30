#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace potreby {

// Presentation-only state. It consumes read-only combat snapshots and events;
// it must never feed values back into ProceduralCombat.
inline constexpr std::size_t kArcadeParticleCapacity = 128;
inline constexpr std::size_t kArcadeRingCapacity = 12;
inline constexpr std::size_t kArcadeAfterimageCapacity = 12;
inline constexpr std::size_t kArcadeCalloutCapacity = 8;
inline constexpr std::uint32_t kArcadePresentationMaxCatchUpTicks = 30;

enum class ArcadeEffectQuality : std::uint8_t {
    Economy,
    Standard,
    Cinematic
};

enum class ArcadeParticleStyle : std::uint8_t {
    Spark,
    Shard,
    Dust,
    Energy,
    Ember
};

struct ArcadePresentationSettings {
    ArcadeEffectQuality quality = ArcadeEffectQuality::Cinematic;
    bool reduced_motion = false;
    bool reduce_flashes = false;
    bool camera_shake = true;
    bool motion_trails = true;
    bool scanlines = true;
};

struct ArcadeParticle {
    float x = 0.0F;
    float y = 0.0F;
    float velocity_x = 0.0F;
    float velocity_y = 0.0F;
    float radius = 1.0F;
    float rotation = 0.0F;
    float rotation_speed = 0.0F;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    ArcadeParticleStyle style = ArcadeParticleStyle::Spark;
    std::uint8_t palette = 0;
    bool active = false;

    [[nodiscard]] float opacity() const noexcept;
};

struct ArcadeImpactRing {
    float x = 0.0F;
    float y = 0.0F;
    float radius = 0.0F;
    float maximum_radius = 1.0F;
    float thickness = 1.0F;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    std::uint8_t palette = 0;
    bool active = false;

    [[nodiscard]] float opacity() const noexcept;
};

struct ArcadeAfterimage {
    float x = 0.0F;
    float y = 0.0F;
    float alpha = 0.0F;
    std::uint8_t player = 0;
    std::int8_t facing = 1;
    std::uint8_t palette = 0;
    bool active = false;
};

enum class ArcadeCalloutKind : std::uint8_t {
    Damage, Counter, Block, GuardBreak, Signature, Ultimate, Round
};

struct ArcadeCombatCallout {
    float x = 0.0F;
    float y = 0.0F;
    int value = 0;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    ArcadeCalloutKind kind = ArcadeCalloutKind::Damage;
    std::uint8_t palette = 0;
    std::uint8_t player = 0;
    bool active = false;

    [[nodiscard]] float opacity() const noexcept;
};

struct ArcadePresentationFrame {
    std::array<ArcadeParticle, kArcadeParticleCapacity> particles{};
    std::array<ArcadeImpactRing, kArcadeRingCapacity> rings{};
    std::array<ArcadeAfterimage, kArcadeAfterimageCapacity> afterimages{};
    std::array<ArcadeCombatCallout, kArcadeCalloutCapacity> callouts{};
    std::size_t particle_count = 0;
    std::size_t ring_count = 0;
    std::size_t afterimage_count = 0;
    std::size_t callout_count = 0;
    std::uint64_t simulation_tick = 0;
    float camera_offset_x = 0.0F;
    float camera_offset_y = 0.0F;
    float camera_zoom = 1.0F;
    float impact_flash = 0.0F;
    float chromatic_offset = 0.0F;
    float vignette = 0.0F;
    float scanline_strength = 0.0F;
    float motion_blur_strength = 0.0F;
    float hitstop_strength = 0.0F;
};

class ArcadePresentation {
public:
    ArcadePresentation() = default;

    void reset(std::uint32_t seed) noexcept;
    void set_settings(ArcadePresentationSettings settings) noexcept;
    [[nodiscard]] const ArcadePresentationSettings& settings() const noexcept;

    // Call after advancing the combat simulation. Repeated calls with the same
    // snapshot and event stream are idempotent. The event sequence cursor is
    // reset for every new round via reset().
    void synchronize(const CombatDebugSnapshot& snapshot,
                     const std::vector<CombatEvent>& events) noexcept;

    [[nodiscard]] const ArcadePresentationFrame& frame() const noexcept;
    [[nodiscard]] std::uint64_t last_event_sequence() const noexcept;

private:
    ArcadePresentationSettings settings_{};
    ArcadePresentationFrame frame_{};
    std::uint32_t random_state_ = 0x50545242u;
    std::uint64_t last_event_sequence_ = 0;
    std::array<float, 2> previous_x_{};
    std::array<float, 2> previous_y_{};
    std::array<bool, 2> has_previous_sample_{};
    std::size_t particle_cursor_ = 0;
    std::size_t ring_cursor_ = 0;
    std::size_t afterimage_cursor_ = 0;
    std::size_t callout_cursor_ = 0;
    float shake_impulse_ = 0.0F;
    float zoom_impulse_ = 0.0F;

    [[nodiscard]] std::uint32_t next_random() noexcept;
    [[nodiscard]] float random_unit() noexcept;
    [[nodiscard]] float random_signed() noexcept;
    [[nodiscard]] std::size_t particle_limit() const noexcept;
    [[nodiscard]] std::size_t burst_scale() const noexcept;

    void process_event(const CombatEvent& event,
                       const CombatDebugSnapshot& snapshot) noexcept;
    void spawn_burst(float x, float y, std::size_t count,
                     ArcadeParticleStyle style, float power,
                     std::uint8_t palette) noexcept;
    void spawn_ring(float x, float y, float maximum_radius,
                    float thickness, std::uint16_t lifetime,
                    std::uint8_t palette) noexcept;
    void spawn_afterimage(std::size_t player,
                          const CombatDebugFighter& fighter) noexcept;
    void spawn_callout(ArcadeCalloutKind kind, float x, float y,
                       int value, std::uint8_t player,
                       std::uint8_t palette) noexcept;
    void fixed_step(const CombatDebugSnapshot& snapshot) noexcept;
    void update_effects() noexcept;
    void refresh_counts() noexcept;
    [[nodiscard]] static float impact_x(const CombatDebugSnapshot& snapshot,
                                        int actor) noexcept;
    [[nodiscard]] static float impact_y(const CombatDebugSnapshot& snapshot,
                                        int actor) noexcept;
};

} // namespace potreby
