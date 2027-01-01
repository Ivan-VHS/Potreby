#pragma once

#include "presentation_theme.hpp"

#include <cstdint>
#include <span>

namespace potreby::cinematic {

struct Vec2 {
    float x = 0.0F;
    float y = 0.0F;
};

enum class SurfacePreset : std::uint8_t {
    Concrete,
    PaintedMetal,
    RustedMetal,
    Asphalt,
    WetAsphalt,
    Fabric,
    Skin,
    Water,
    NeonGlass,
    EmissiveLamp
};

enum class QualityPreset : std::uint8_t {
    Economy,
    Standard,
    High,
    Cinematic
};

struct MaterialProfile {
    Color albedo{128, 128, 128};
    float roughness = 0.8F;
    float metallic = 0.0F;
    float ambient_occlusion = 1.0F;
    float normal_strength = 0.25F;
    float height_scale = 0.0F;
    float emissive = 0.0F;
    Color emissive_color{0, 0, 0};
    float base_wetness = 0.0F;
    float puddle_strength = 0.0F;
};

struct PointLight2D {
    Vec2 position{};
    Color color{255, 230, 150};
    float intensity = 0.0F;
    float radius = 1.0F;
};

struct LightingEnvironment {
    Color ambient{86, 92, 104};
    Color key_color{255, 220, 160};
    Vec2 key_direction{0.0F, -1.0F};
    float key_intensity = 0.45F;
    Color fog_color{42, 48, 58};
    float fog_density = 0.0F;
    float weather_wetness = 0.0F;
    float exposure = 1.0F;
    float bloom_threshold = 0.78F;
    float bloom_intensity = 0.65F;
};

struct SurfaceInput {
    Vec2 world_position{};
    Vec2 normal{0.0F, -1.0F};
    Vec2 view_direction{0.0F, -1.0F};
    float depth = 0.0F;
    float elevation = 0.5F;
    std::uint32_t seed = 0U;
};

// Display output is tone-mapped sRGB. bloom is a scalar bright-pass
// contribution for a host compositor; it is not a rendered HDR bloom buffer.
struct SurfaceOutput {
    Color display_color{0, 0, 0};
    float wetness = 0.0F;
    float puddle_mask = 0.0F;
    float fresnel = 0.0F;
    float fog = 0.0F;
    float bloom = 0.0F;
};

struct QualitySettings {
    bool surface_lighting = true;
    bool local_lights = true;
    bool fog = true;
    bool bloom = false;
    bool temporal_effects = false;
    std::uint8_t max_local_lights = 0U;
};

[[nodiscard]] MaterialProfile material_profile(SurfacePreset preset) noexcept;
[[nodiscard]] QualitySettings quality_settings(QualityPreset preset) noexcept;

[[nodiscard]] SurfaceOutput shade_surface(
    Color base_color,
    SurfacePreset preset,
    const SurfaceInput& input,
    const LightingEnvironment& environment,
    std::span<const PointLight2D> point_lights = {},
    QualityPreset quality = QualityPreset::High) noexcept;

[[nodiscard]] float aces_tone_map(float linear_value) noexcept;
[[nodiscard]] float deterministic_puddle_mask(
    Vec2 world_position, float elevation, float strength,
    std::uint32_t seed) noexcept;

} // namespace potreby::cinematic
