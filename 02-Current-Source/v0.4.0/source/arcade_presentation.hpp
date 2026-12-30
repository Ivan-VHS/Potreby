#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace potreby {

inline constexpr std::size_t kArcadeParticleCapacity = 192;
inline constexpr std::size_t kArcadeAfterimageCapacity = 12;
inline constexpr std::size_t kArcadeRingCapacity = 12;

enum class ArcadeEventKind : std::uint8_t {
    RoundStart,
    CellStart,
    AttackStart,
    Impact,
    Block,
    Counter,
    GuardBreak,
    Combo,
    Signature,
    Ultimate,
    WallSplat,
    Knockout,
    Victory,
    Defeat,
    Count
};

enum class ArcadeColorRole : std::uint8_t {
    Warm,
    SignalYellow,
    Cyan,
    Violet,
    White,
    Ember,
    Count
};

struct ArcadePresentationEvent {
    std::uint64_t sequence = 0;
    std::uint64_t tick = 0;
    ArcadeEventKind kind = ArcadeEventKind::Impact;
    int actor = -1;
    int center_x = 0;
    int center_y = 0;
    int facing = 1;
    std::uint16_t intensity = 500;
    std::uint8_t combo_length = 0;
    std::uint32_t seed_hint = 0;
};

struct ArcadeParticle {
    float x = 0.0F;
    float y = 0.0F;
    float velocity_x = 0.0F;
    float velocity_y = 0.0F;
    float gravity = 0.0F;
    float size = 1.0F;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    ArcadeColorRole color = ArcadeColorRole::Warm;
    bool active = false;
};

struct ArcadeAfterimage {
    int x = 0;
    int y = 0;
    int fighter_index = -1;
    int facing = 1;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    std::uint16_t intensity = 0;
    ArcadeColorRole color = ArcadeColorRole::Cyan;
    bool active = false;
};

struct ArcadeImpactRing {
    int x = 0;
    int y = 0;
    float radius = 2.0F;
    float radius_step = 1.0F;
    std::uint16_t age_ticks = 0;
    std::uint16_t lifetime_ticks = 1;
    std::uint16_t intensity = 0;
    ArcadeColorRole color = ArcadeColorRole::Warm;
    bool active = false;
};

struct ArcadeCameraFrame {
    float offset_x = 0.0F;
    float offset_y = 0.0F;
    float zoom = 1.0F;
    float roll_degrees = 0.0F;
};

struct ArcadePostProcessSettings {
    std::uint16_t scanline_strength = 0;
    std::uint16_t vignette_strength = 0;
    std::uint16_t bloom_strength = 0;
    std::uint16_t chromatic_shift = 0;
    std::uint16_t contrast_permille = 1000;
    std::uint16_t saturation_permille = 1000;
    std::int16_t red_offset = 0;
    std::int16_t green_offset = 0;
    std::int16_t blue_offset = 0;
    std::uint8_t pixel_grid = 1;
    bool enabled = false;
};

struct ArcadePresentationFrame {
    std::uint64_t tick = 0;
    ArcadeCameraFrame camera{};
    ArcadePostProcessSettings post{};
    float flash_strength = 0.0F;
    float vignette_strength = 0.0F;
    float chromatic_strength = 0.0F;
    std::array<ArcadeParticle, kArcadeParticleCapacity> particles{};
    std::array<ArcadeAfterimage, kArcadeAfterimageCapacity> afterimages{};
    std::array<ArcadeImpactRing, kArcadeRingCapacity> rings{};
    std::size_t particle_count = 0;
    std::size_t afterimage_count = 0;
    std::size_t ring_count = 0;
};

struct ArcadeSurface {
    int width = 0;
    int height = 0;
    // Pixels are packed as 0xAARRGGBB. Alpha is preserved by every pass.
    std::vector<std::uint32_t> pixels;

    [[nodiscard]] bool valid() const noexcept;
};

struct ArcadePostProcessReport {
    std::size_t pixels_processed = 0;
    std::size_t bright_samples = 0;
    bool applied = false;
};

class ArcadePresentationDirector {
public:
    void begin_match(std::uint32_t seed) noexcept;
    void set_quality(std::uint8_t quality) noexcept;

    // Events are idempotent by sequence. Duplicate or out-of-order events are rejected.
    [[nodiscard]] bool emit(const ArcadePresentationEvent& event) noexcept;

    // Presentation uses its own monotonic integer clock; it never writes combat state.
    [[nodiscard]] bool advance_to(std::uint64_t tick) noexcept;
    [[nodiscard]] ArcadePresentationFrame sample() const noexcept;

    [[nodiscard]] std::uint64_t current_tick() const noexcept;
    [[nodiscard]] std::uint64_t last_event_sequence() const noexcept;
    [[nodiscard]] std::uint32_t dropped_particle_count() const noexcept;
    [[nodiscard]] std::uint32_t dropped_ring_count() const noexcept;

private:
    std::uint32_t seed_ = 0x50545242u;
    std::uint8_t quality_ = 3;
    std::uint64_t tick_ = 0;
    std::uint64_t last_event_sequence_ = 0;
    std::size_t next_particle_ = 0;
    std::size_t next_afterimage_ = 0;
    std::size_t next_ring_ = 0;
    std::uint32_t dropped_particles_ = 0;
    std::uint32_t dropped_rings_ = 0;
    float camera_shake_ = 0.0F;
    float camera_roll_ = 0.0F;
    float camera_zoom_impulse_ = 0.0F;
    float flash_ = 0.0F;
    float vignette_ = 0.0F;
    float chromatic_ = 0.0F;
    float bloom_ = 0.0F;
    std::array<ArcadeParticle, kArcadeParticleCapacity> particles_{};
    std::array<ArcadeAfterimage, kArcadeAfterimageCapacity> afterimages_{};
    std::array<ArcadeImpactRing, kArcadeRingCapacity> rings_{};

    void spawn_burst(const ArcadePresentationEvent& event,
                     std::size_t count, float speed,
                     ArcadeColorRole color, std::uint16_t lifetime) noexcept;
    void spawn_ring(const ArcadePresentationEvent& event,
                    ArcadeColorRole color, float radius_step,
                    std::uint16_t lifetime) noexcept;
    void spawn_afterimage(const ArcadePresentationEvent& event,
                          ArcadeColorRole color,
                          std::uint16_t lifetime) noexcept;
    void tick_effects() noexcept;
};

class ArcadePostProcessor {
public:
    // A safe CPU reference path for off-screen frames, screenshots and low-resolution
    // render targets. Host renderers may use native shaders instead.
    [[nodiscard]] static bool apply(
        ArcadeSurface& surface,
        const ArcadePostProcessSettings& settings,
        ArcadePostProcessReport* report = nullptr);
};

[[nodiscard]] const char* arcade_event_name(ArcadeEventKind kind) noexcept;

} // namespace potreby
