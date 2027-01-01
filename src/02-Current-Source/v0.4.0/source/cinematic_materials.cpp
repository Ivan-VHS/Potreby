#include "cinematic_materials.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace potreby::cinematic {
namespace {

constexpr float kEpsilon = 0.0001F;
constexpr float kPi = 3.14159265358979323846F;

struct Rgb {
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
};

[[nodiscard]] float clamp01(float value) noexcept
{
    if (!std::isfinite(value)) return 0.0F;
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float finiteClamp(float value, float low, float high) noexcept
{
    if (!std::isfinite(value)) return low;
    return std::clamp(value, low, high);
}

[[nodiscard]] float srgbToLinear(int channel) noexcept
{
    const float value = static_cast<float>(std::clamp(channel, 0, 255)) / 255.0F;
    return value <= 0.04045F ? value / 12.92F
                              : std::pow((value + 0.055F) / 1.055F, 2.4F);
}

[[nodiscard]] float linearToSrgb(float value) noexcept
{
    value = std::max(0.0F, std::isfinite(value) ? value : 0.0F);
    const float encoded = value <= 0.0031308F
        ? 12.92F * value
        : 1.055F * std::pow(value, 1.0F / 2.4F) - 0.055F;
    return clamp01(encoded);
}

[[nodiscard]] Rgb toLinear(Color color) noexcept
{
    return {srgbToLinear(color.r), srgbToLinear(color.g), srgbToLinear(color.b)};
}

[[nodiscard]] Color toDisplay(Rgb color) noexcept
{
    const auto channel = [](float value) {
        return static_cast<int>(std::lround(linearToSrgb(value) * 255.0F));
    };
    return {channel(color.r), channel(color.g), channel(color.b)};
}

[[nodiscard]] Rgb add(Rgb left, Rgb right) noexcept
{
    return {left.r + right.r, left.g + right.g, left.b + right.b};
}

[[nodiscard]] Rgb multiply(Rgb left, float amount) noexcept
{
    return {left.r * amount, left.g * amount, left.b * amount};
}

[[nodiscard]] Rgb multiply(Rgb left, Rgb right) noexcept
{
    return {left.r * right.r, left.g * right.g, left.b * right.b};
}

[[nodiscard]] Rgb mix(Rgb first, Rgb second, float amount) noexcept
{
    const float t = clamp01(amount);
    return add(multiply(first, 1.0F - t), multiply(second, t));
}

[[nodiscard]] float luminance(Rgb value) noexcept
{
    return value.r * 0.2126F + value.g * 0.7152F + value.b * 0.0722F;
}

[[nodiscard]] float dot(Vec2 left, Vec2 right) noexcept
{
    return left.x * right.x + left.y * right.y;
}

[[nodiscard]] Vec2 normalize(Vec2 value, Vec2 fallback) noexcept
{
    const float length_squared = dot(value, value);
    if (!std::isfinite(length_squared) || length_squared <= kEpsilon * kEpsilon)
        return fallback;
    const float inverse_length = 1.0F / std::sqrt(length_squared);
    return {value.x * inverse_length, value.y * inverse_length};
}

[[nodiscard]] std::uint32_t mixBits(std::uint32_t value) noexcept
{
    value ^= value >> 16U;
    value *= 0x7FEB352DU;
    value ^= value >> 15U;
    value *= 0x846CA68BU;
    value ^= value >> 16U;
    return value;
}

[[nodiscard]] float noise(Vec2 position, std::uint32_t seed) noexcept
{
    const float safe_x = finiteClamp(position.x, -1000000.0F, 1000000.0F);
    const float safe_y = finiteClamp(position.y, -1000000.0F, 1000000.0F);
    const auto x = static_cast<std::int32_t>(std::floor(safe_x / 19.0F));
    const auto y = static_cast<std::int32_t>(std::floor(safe_y / 19.0F));
    const std::uint32_t hash = mixBits(
        static_cast<std::uint32_t>(x) * 0x9E3779B9U ^
        static_cast<std::uint32_t>(y) * 0x85EBCA6BU ^ seed);
    return static_cast<float>(hash >> 8U) / 16777215.0F;
}

[[nodiscard]] float schlick(float cosine, float f0) noexcept
{
    const float one_minus = 1.0F - clamp01(cosine);
    const float fifth = one_minus * one_minus * one_minus * one_minus * one_minus;
    return f0 + (1.0F - f0) * fifth;
}

[[nodiscard]] Rgb aces(Rgb value, float exposure) noexcept
{
    const float safe_exposure = finiteClamp(exposure, 0.0F, 8.0F);
    const auto map = [safe_exposure](float channel) {
        const float x = std::max(0.0F, channel * safe_exposure);
        const float numerator = x * (2.51F * x + 0.03F);
        const float denominator = x * (2.43F * x + 0.59F) + 0.14F;
        return clamp01(numerator / std::max(denominator, kEpsilon));
    };
    return {map(value.r), map(value.g), map(value.b)};
}

} // namespace

MaterialProfile material_profile(SurfacePreset preset) noexcept
{
    switch (preset) {
    case SurfacePreset::Concrete:
        return {{112, 112, 108}, 0.91F, 0.0F, 0.88F, 0.48F, 0.16F,
                0.0F, {0, 0, 0}, 0.10F, 0.12F};
    case SurfacePreset::PaintedMetal:
        return {{70, 78, 86}, 0.43F, 0.62F, 0.92F, 0.24F, 0.08F,
                0.0F, {0, 0, 0}, 0.08F, 0.08F};
    case SurfacePreset::RustedMetal:
        return {{116, 68, 42}, 0.82F, 0.34F, 0.83F, 0.62F, 0.18F,
                0.0F, {0, 0, 0}, 0.04F, 0.06F};
    case SurfacePreset::Asphalt:
        return {{48, 51, 54}, 0.94F, 0.02F, 0.78F, 0.66F, 0.12F,
                0.0F, {0, 0, 0}, 0.02F, 0.18F};
    case SurfacePreset::WetAsphalt:
        return {{39, 43, 49}, 0.25F, 0.04F, 0.82F, 0.42F, 0.08F,
                0.0F, {0, 0, 0}, 0.72F, 0.48F};
    case SurfacePreset::Fabric:
        return {{74, 74, 80}, 0.96F, 0.0F, 0.95F, 0.38F, 0.05F,
                0.0F, {0, 0, 0}, 0.02F, 0.0F};
    case SurfacePreset::Skin:
        return {{177, 116, 91}, 0.72F, 0.0F, 0.94F, 0.18F, 0.02F,
                0.0F, {0, 0, 0}, 0.0F, 0.0F};
    case SurfacePreset::Water:
        return {{29, 67, 83}, 0.08F, 0.12F, 0.96F, 0.12F, 0.0F,
                0.0F, {0, 0, 0}, 1.0F, 0.85F};
    case SurfacePreset::NeonGlass:
        return {{34, 48, 72}, 0.16F, 0.22F, 0.93F, 0.10F, 0.0F,
                0.34F, {58, 180, 218}, 0.34F, 0.12F};
    case SurfacePreset::EmissiveLamp:
        return {{255, 204, 108}, 0.22F, 0.0F, 1.0F, 0.0F, 0.0F,
                2.6F, {255, 205, 115}, 0.0F, 0.0F};
    }
    return {};
}

QualitySettings quality_settings(QualityPreset preset) noexcept
{
    switch (preset) {
    case QualityPreset::Economy:
        return {true, false, false, false, false, 0U};
    case QualityPreset::Standard:
        return {true, true, false, false, false, 4U};
    case QualityPreset::High:
        return {true, true, true, true, false, 12U};
    case QualityPreset::Cinematic:
        return {true, true, true, true, true, 32U};
    }
    return {};
}

float aces_tone_map(float linear_value) noexcept
{
    return aces({linear_value, linear_value, linear_value}, 1.0F).r;
}

float deterministic_puddle_mask(Vec2 world_position, float elevation,
                                float strength, std::uint32_t seed) noexcept
{
    const float terrain_low = 1.0F - clamp01((finiteClamp(elevation, -1.0F, 2.0F) + 0.25F) / 1.25F);
    const float thresholded_noise = clamp01((noise(world_position, seed) - 0.24F) * 1.65F);
    return clamp01(terrain_low * thresholded_noise * finiteClamp(strength, 0.0F, 1.0F));
}

SurfaceOutput shade_surface(Color base_color, SurfacePreset preset,
                             const SurfaceInput& input,
                             const LightingEnvironment& environment,
                             std::span<const PointLight2D> point_lights,
                             QualityPreset quality) noexcept
{
    const MaterialProfile material = material_profile(preset);
    const QualitySettings quality_profile = quality_settings(quality);
    const Rgb albedo = toLinear(base_color);
    const Rgb ambient = toLinear(environment.ambient);
    const Rgb key_color = toLinear(environment.key_color);
    const Rgb fog_color = toLinear(environment.fog_color);
    const Rgb emissive_color = toLinear(material.emissive_color);

    const Vec2 normal = normalize(input.normal, {0.0F, -1.0F});
    const Vec2 view = normalize(input.view_direction, {0.0F, -1.0F});
    const Vec2 key_direction = normalize(environment.key_direction, {0.0F, -1.0F});
    const float ndotv = clamp01(dot(normal, view));
    const float ndotl = clamp01(dot(normal, key_direction));

    const float puddle = deterministic_puddle_mask(
        input.world_position, input.elevation, material.puddle_strength, input.seed);
    const float wetness = clamp01(material.base_wetness +
        finiteClamp(environment.weather_wetness, 0.0F, 1.0F) + puddle);
    const float roughness = std::clamp(material.roughness * (1.0F - wetness * 0.74F),
                                       0.045F, 1.0F);
    const float metallic = clamp01(material.metallic);
    const float ao = clamp01(material.ambient_occlusion);

    Rgb result = multiply(albedo, multiply(ambient, ao));
    if (quality_profile.surface_lighting) {
        const float diffuse = std::max(0.08F, ndotl) *
            finiteClamp(environment.key_intensity, 0.0F, 8.0F);
        result = add(result, multiply(multiply(albedo, key_color), diffuse));

        // A bounded screen-space ambient-bounce approximation. This is not
        // voxel GI; it preserves the warm/cool contribution in the CPU 2D host.
        const Rgb bounce_tint = mix(ambient, key_color, 0.38F);
        const float bounce_gain = 0.045F + (1.0F - roughness) * 0.07F;
        result = add(result, multiply(multiply(albedo, bounce_tint), bounce_gain));

        if (quality_profile.local_lights) {
            const std::size_t light_count = std::min<std::size_t>(
                point_lights.size(), quality_profile.max_local_lights);
            for (std::size_t index = 0; index < light_count; ++index) {
                const PointLight2D& light = point_lights[index];
                const float radius = finiteClamp(light.radius, 1.0F, 4096.0F);
                const float dx = finiteClamp(light.position.x - input.world_position.x,
                                             -8192.0F, 8192.0F);
                const float dy = finiteClamp(light.position.y - input.world_position.y,
                                             -8192.0F, 8192.0F);
                const float distance_squared = dx * dx + dy * dy;
                const float normalized_distance = std::sqrt(distance_squared) / radius;
                const float attenuation = 1.0F /
                    (1.0F + normalized_distance * normalized_distance * 4.0F);
                const Rgb light_color = toLinear(light.color);
                const float intensity = finiteClamp(light.intensity, 0.0F, 16.0F);
                const float contribution = attenuation * intensity * 0.22F;
                result = add(result, multiply(multiply(albedo, light_color), contribution));
            }
        }

        const float f0_dielectric = 0.04F;
        const float f0 = f0_dielectric * (1.0F - metallic) +
                         luminance(albedo) * metallic;
        const float fresnel = schlick(ndotv, f0);
        const float specular_power = 2.0F + (1.0F - roughness) * 126.0F;
        const Vec2 half_vector = normalize(
            {view.x + key_direction.x, view.y + key_direction.y}, normal);
        const float specular_shape = std::pow(clamp01(dot(normal, half_vector)),
                                              specular_power);
        const float specular_gain = (0.012F + (1.0F - roughness) * 0.12F) *
                                    (0.25F + fresnel);
        const Rgb specular_tint = mix(key_color, albedo, metallic);
        result = add(result, multiply(specular_tint, specular_shape * specular_gain));
        if (wetness > 0.0F) {
            result = add(result, multiply(key_color,
                wetness * fresnel * (0.025F + (1.0F - roughness) * 0.075F)));
        }
    }

    result = add(result, multiply(emissive_color, material.emissive));
    result = multiply(result, finiteClamp(environment.exposure, 0.0F, 8.0F));

    float fog_amount = 0.0F;
    if (quality_profile.fog) {
        const float density = finiteClamp(environment.fog_density, 0.0F, 2.0F);
        const float depth = finiteClamp(input.depth, 0.0F, 10000.0F);
        fog_amount = clamp01(1.0F - std::exp(-density * depth));
        result = mix(result, fog_color, fog_amount);
    }

    const float bloom_threshold = finiteClamp(environment.bloom_threshold, 0.0F, 8.0F);
    const float bloom_intensity = finiteClamp(environment.bloom_intensity, 0.0F, 8.0F);
    const float bright_pass = std::max(0.0F, luminance(result) - bloom_threshold);
    const float bloom = quality_profile.bloom
        ? finiteClamp(bright_pass * bloom_intensity, 0.0F, 8.0F)
        : 0.0F;

    const Rgb mapped = aces(result, 1.0F);
    return {toDisplay(mapped), wetness, puddle,
            schlick(ndotv, 0.04F * (1.0F - metallic) + luminance(albedo) * metallic),
            fog_amount, bloom};
}

} // namespace potreby::cinematic
