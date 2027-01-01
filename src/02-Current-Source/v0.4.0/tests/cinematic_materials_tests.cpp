#include "cinematic_materials.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

bool close(float left, float right, float epsilon = 0.0001F)
{
    return std::abs(left - right) <= epsilon;
}
}

int main()
{
    using namespace potreby;
    using namespace potreby::cinematic;

    try {
        const auto concrete = material_profile(SurfacePreset::Concrete);
        const auto wet_asphalt = material_profile(SurfacePreset::WetAsphalt);
        const auto lamp = material_profile(SurfacePreset::EmissiveLamp);
        require(concrete.roughness > 0.8F, "concrete must retain a rough micro-surface");
        require(wet_asphalt.roughness < concrete.roughness,
                "wet asphalt must be more reflective than dry concrete");
        require(lamp.emissive > 1.0F, "lamp material must carry HDR-style emissive energy");

        const std::array<PointLight2D, 2> lights{{
            {{100.0F, 100.0F}, {255, 196, 92}, 3.0F, 180.0F},
            {{180.0F, 80.0F}, {58, 180, 218}, 2.0F, 130.0F}
        }};
        LightingEnvironment environment;
        environment.ambient = {36, 42, 54};
        environment.key_color = {255, 211, 140};
        environment.key_intensity = 0.7F;
        environment.fog_density = 0.002F;
        environment.weather_wetness = 0.24F;
        SurfaceInput input;
        input.world_position = {124.0F, 182.0F};
        input.depth = 24.0F;
        input.elevation = 0.08F;
        input.seed = 0x504F5452U;

        const auto shaded_a = shade_surface({72, 76, 82}, SurfacePreset::WetAsphalt,
                                            input, environment, lights);
        const auto shaded_b = shade_surface({72, 76, 82}, SurfacePreset::WetAsphalt,
                                            input, environment, lights);
        require(shaded_a.display_color.r == shaded_b.display_color.r &&
                shaded_a.display_color.g == shaded_b.display_color.g &&
                shaded_a.display_color.b == shaded_b.display_color.b,
                "same inputs must produce identical rendered material output");
        require(shaded_a.wetness > 0.0F && shaded_a.fresnel >= 0.0F &&
                shaded_a.fresnel <= 1.0F, "wetness and Fresnel values must be bounded");
        require(shaded_a.fog > 0.0F, "fog must increase with non-zero depth and density");
        require(std::isfinite(shaded_a.bloom) && shaded_a.bloom >= 0.0F,
                "bloom extraction must remain finite and non-negative");

        const float puddle_a = deterministic_puddle_mask({24.0F, 18.0F}, 0.0F, 0.8F, 77U);
        const float puddle_b = deterministic_puddle_mask({24.0F, 18.0F}, 0.0F, 0.8F, 77U);
        const float puddle_dry = deterministic_puddle_mask({24.0F, 18.0F}, 0.9F, 0.8F, 77U);
        require(close(puddle_a, puddle_b), "puddle mask must be deterministic");
        require(puddle_a >= puddle_dry, "lower terrain must not receive less puddle coverage");

        require(aces_tone_map(0.0F) == 0.0F, "ACES curve must preserve black");
        require(aces_tone_map(4.0F) <= 1.0F, "ACES output must remain in display range");
        require(quality_settings(QualityPreset::Economy).max_local_lights == 0U,
                "economy quality must avoid local light loops");
        require(quality_settings(QualityPreset::Cinematic).max_local_lights == 32U,
                "cinematic quality must expose a bounded local-light budget");

        LightingEnvironment hostile = environment;
        hostile.exposure = 1000000.0F;
        hostile.fog_density = -40.0F;
        hostile.weather_wetness = 12.0F;
        const auto safe = shade_surface({255, 255, 255}, SurfacePreset::EmissiveLamp,
                                        input, hostile, lights, QualityPreset::Cinematic);
        require(safe.display_color.r >= 0 && safe.display_color.r <= 255 &&
                safe.display_color.g >= 0 && safe.display_color.g <= 255 &&
                safe.display_color.b >= 0 && safe.display_color.b <= 255,
                "all display channels must be clamped");
        require(std::isfinite(safe.wetness) && std::isfinite(safe.fog),
                "invalid environment values must not escape as NaN or infinity");
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Potreby cinematic-material tests passed.\n";
    return EXIT_SUCCESS;
}
