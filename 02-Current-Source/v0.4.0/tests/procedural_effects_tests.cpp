#include "procedural_effects.hpp"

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
bool close(float left, float right, float epsilon = 0.00001F)
{
    return std::abs(left - right) <= epsilon;
}
}

int main()
{
    using namespace potreby;
    try {
        DeterministicRng first;
        DeterministicRng second;
        first.seed(0x123456789ABCDEF0ULL, 0x55AAULL);
        second.seed(0x123456789ABCDEF0ULL, 0x55AAULL);
        for (int index = 0; index < 1000; ++index)
            require(first.next_u32() == second.next_u32(), "PCG stream must be reproducible");

        DeterministicRng reference;
        reference.seed(42U, 54U);
        constexpr std::array<std::uint32_t, 5> pcg_reference{
            0xA15C02B7U, 0x7B47F409U, 0xBA1D3330U, 0x83D2F293U, 0xBFA4784BU
        };
        for (const std::uint32_t expected : pcg_reference)
            require(reference.next_u32() == expected, "PCG32 must match the reference sequence");

        ProceduralEffects a;
        ProceduralEffects b;
        a.reset(0xCAFEBABEULL);
        b.reset(0xCAFEBABEULL);
        a.emit_burst({320.0F, 420.0F}, 48U, FxParticleKind::Impact, 1.0F);
        b.emit_burst({320.0F, 420.0F}, 48U, FxParticleKind::Impact, 1.0F);
        a.emit_burst({320.0F, 420.0F}, 22U, FxParticleKind::Dust, 0.7F);
        b.emit_burst({320.0F, 420.0F}, 22U, FxParticleKind::Dust, 0.7F);
        a.advance_ticks(45U);
        b.advance_ticks(45U);
        require(a.simulation_tick() == b.simulation_tick(), "effect tick must be reproducible");
        require(a.particles().size() == b.particles().size(), "particle count must be reproducible");
        for (std::size_t index = 0U; index < a.particles().size(); ++index) {
            const auto& left = a.particles()[index];
            const auto& right = b.particles()[index];
            require(close(left.position.x, right.position.x) &&
                    close(left.position.y, right.position.y) &&
                    close(left.alpha, right.alpha),
                    "particle state must be deterministic for the same seed and inputs");
        }

        ProceduralEffects split_stream_a;
        ProceduralEffects split_stream_b;
        split_stream_a.reset(77U);
        split_stream_b.reset(77U);
        split_stream_a.emit_burst({0.0F, 0.0F}, 90U, FxParticleKind::Dust);
        split_stream_a.emit_burst({0.0F, 0.0F}, 8U, FxParticleKind::Impact);
        split_stream_b.emit_burst({0.0F, 0.0F}, 8U, FxParticleKind::Impact);
        for (std::size_t index = 0U; index < 8U; ++index) {
            const auto& left = split_stream_a.particles()[90U + index];
            const auto& right = split_stream_b.particles()[index];
            require(close(left.velocity.x, right.velocity.x) &&
                    close(left.velocity.y, right.velocity.y),
                    "dust emissions must not perturb the impact RNG stream");
        }

        ProceduralEffects bounded;
        bounded.reset(13U);
        for (int index = 0; index < 12; ++index)
            bounded.emit_burst({1.0F, 2.0F}, 128U, FxParticleKind::Debris);
        require(bounded.particles().size() == kMaxProceduralFxParticles,
                "particle pool must remain bounded");
        require(bounded.replaced_particle_count() > 0U,
                "pool overflow must be observable rather than allocating indefinitely");

        bounded.trigger_camera_impulse(18.0F, 30U, 0xDEADBEEFULL);
        const FxVec2 initial_camera = bounded.camera_offset();
        require(std::isfinite(initial_camera.x) && std::isfinite(initial_camera.y),
                "camera impulse must remain finite");
        bounded.advance_ticks(31U);
        const FxVec2 settled_camera = bounded.camera_offset();
        require(close(settled_camera.x, 0.0F) && close(settled_camera.y, 0.0F),
                "camera impulse must decay to zero");

        const FxVec2 surface_point{320.0F, 180.0F};
        const auto weather_a = sample_surface_weathering(surface_point, 0x51A7U);
        const auto weather_b = sample_surface_weathering(surface_point, 0x51A7U);
        const auto weather_other = sample_surface_weathering(surface_point, 0x51A8U);
        require(close(weather_a.rust, weather_b.rust) &&
                close(weather_a.dust, weather_b.dust) &&
                close(weather_a.scratches, weather_b.scratches),
                "surface weathering must be stable for the same seed and coordinates");
        require(!close(weather_a.rust, weather_other.rust) ||
                !close(weather_a.scratches, weather_other.scratches),
                "object seeds must produce distinct weathering patterns");

        SecondaryMotionChain cloth;
        cloth.reset({100.0F, 100.0F}, 6U, 9.0F);
        cloth.step({100.0F, 100.0F}, {22.0F, 0.0F}, {0.0F, 160.0F});
        const auto points = cloth.points();
        require(points.size() == 6U, "secondary chain must preserve configured point count");
        require(close(points.front().x, 100.0F) && close(points.front().y, 100.0F),
                "secondary chain root must remain pinned to its attachment");
        for (const auto& point : points)
            require(std::isfinite(point.x) && std::isfinite(point.y),
                    "secondary motion must never emit non-finite points");

        SecondaryMotionChain coincident;
        coincident.reset({0.0F, 0.0F}, 5U, 8.0F);
        coincident.step({0.0F, 0.0F}, {0.0F, 0.0F}, {0.0F, 0.0F});
        for (const auto& point : coincident.points())
            require(std::isfinite(point.x) && std::isfinite(point.y),
                    "zero-length constraints must be handled safely");

        ProceduralEffects accumulated;
        accumulated.reset(9U);
        accumulated.emit_burst({2.0F, 3.0F}, 10U, FxParticleKind::Dust);
        accumulated.advance(0.10);
        accumulated.advance(0.15);
        require(accumulated.simulation_tick() == 15U,
                "variable render deltas must resolve through the fixed 60 Hz step");
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "Potreby procedural-effects tests passed.\n";
    return EXIT_SUCCESS;
}
