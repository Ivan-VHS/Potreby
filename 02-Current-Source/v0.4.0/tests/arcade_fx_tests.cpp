#include "arcade_fx.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

using namespace potreby;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

bool nearlyEqual(float left, float right, float epsilon = 0.0001F)
{
    return std::abs(left - right) <= epsilon;
}

void test_reset_is_empty_and_restores_camera()
{
    ArcadePresentationFx effects;
    require(effects.frame().particle_count == 0U, "reset should clear particles");
    require(effects.frame().ring_count == 0U, "reset should clear rings");
    require(nearlyEqual(effects.frame().camera_zoom, 1.0F),
            "camera zoom should begin at neutral scale");

    (void)effects.trigger(1U, ArcadeFxCue::Hit, 200.0F, 300.0F);
    effects.advance(0.10);
    effects.reset(99U);
    require(effects.frame().particle_count == 0U, "reset should remove active particles");
    require(effects.frame().ring_count == 0U, "reset should remove active rings");
    require(effects.lastEventSequence() == 0U, "reset should reopen the event sequence");
    require(nearlyEqual(effects.frame().camera_offset_x, 0.0F),
            "reset should clear camera impulse");
}

void test_event_sequence_is_idempotent()
{
    ArcadePresentationFx effects;
    require(effects.trigger(7U, ArcadeFxCue::Counter, 100.0F, 200.0F),
            "first event should be accepted");
    const auto first_count = effects.frame().particle_count;
    require(first_count > 0U, "counter should emit particles");
    require(!effects.trigger(7U, ArcadeFxCue::Counter, 100.0F, 200.0F),
            "duplicate event should not be emitted twice");
    require(!effects.trigger(6U, ArcadeFxCue::Hit, 100.0F, 200.0F),
            "stale event should be ignored");
    require(effects.frame().particle_count == first_count,
            "duplicate events must not change particle count");
}

void test_visual_randomness_is_reproducible()
{
    ArcadePresentationFx left;
    ArcadePresentationFx right;
    left.reset(0x12345678ULL);
    right.reset(0x12345678ULL);
    const ArcadeFxColor accent{226U, 82U, 41U};

    require(left.trigger(1U, ArcadeFxCue::Desperation, 320.0F, 420.0F,
                         1.4F, accent), "left event should be accepted");
    require(right.trigger(1U, ArcadeFxCue::Desperation, 320.0F, 420.0F,
                          1.4F, accent), "right event should be accepted");

    for (int index = 0; index < 24; ++index) {
        left.advance(1.0 / 60.0);
        right.advance(1.0 / 60.0);
    }

    const auto& a = left.frame();
    const auto& b = right.frame();
    require(a.particle_count == b.particle_count,
            "same seed and cues should preserve active particle count");
    require(a.ring_count == b.ring_count,
            "same seed and cues should preserve active ring count");
    require(nearlyEqual(a.camera_offset_x, b.camera_offset_x),
            "camera x should be deterministic");
    require(nearlyEqual(a.camera_offset_y, b.camera_offset_y),
            "camera y should be deterministic");
    for (std::size_t index = 0; index < kArcadeFxParticleCapacity; ++index) {
        const auto& one = a.particles[index];
        const auto& two = b.particles[index];
        require(one.active == two.active, "particle slot occupancy should match");
        if (!one.active) continue;
        require(nearlyEqual(one.x, two.x), "particle x should be deterministic");
        require(nearlyEqual(one.y, two.y), "particle y should be deterministic");
        require(nearlyEqual(one.life_seconds, two.life_seconds),
                "particle lifetime should be deterministic");
    }
}

void test_particle_and_ring_budgets_are_hard_bounded()
{
    ArcadePresentationFx effects;
    effects.reset(123U);
    for (std::uint64_t sequence = 1U; sequence <= 100U; ++sequence) {
        const auto cue = (sequence % 3U == 0U)
            ? ArcadeFxCue::Desperation : ArcadeFxCue::Counter;
        (void)effects.trigger(sequence, cue, 600.0F, 420.0F, 2.0F);
    }

    require(effects.frame().particle_count <= kArcadeFxParticleCapacity,
            "particle count must stay inside the fixed allocation");
    require(effects.frame().ring_count <= kArcadeFxRingCapacity,
            "ring count must stay inside the fixed allocation");
    require(effects.frame().particle_count == kArcadeFxParticleCapacity,
            "stress sequence should exercise particle replacement");
    require(effects.frame().ring_count == kArcadeFxRingCapacity,
            "stress sequence should exercise ring replacement");
}

void test_cue_hierarchy_has_distinct_visual_weight()
{
    ArcadePresentationFx light;
    ArcadePresentationFx heavy;
    ArcadePresentationFx blocked;
    light.reset(1U);
    heavy.reset(1U);
    blocked.reset(1U);

    (void)light.trigger(1U, ArcadeFxCue::Hit, 400.0F, 420.0F, 1.0F);
    (void)heavy.trigger(1U, ArcadeFxCue::Desperation, 400.0F, 420.0F, 1.0F);
    (void)blocked.trigger(1U, ArcadeFxCue::Block, 400.0F, 420.0F, 1.0F);

    require(heavy.frame().hit_flash > light.frame().hit_flash,
            "desperation should have a stronger flash envelope than a normal hit");
    require(light.frame().hit_flash > blocked.frame().hit_flash,
            "a clean hit should read stronger than a routine block");
    require(heavy.frame().cinematic_bars > light.frame().cinematic_bars,
            "desperation should activate stronger cinematic framing");
    require(heavy.frame().camera_zoom > blocked.frame().camera_zoom,
            "high-impact cues should carry a stronger camera impulse");
}

void test_invalid_time_and_positions_remain_finite()
{
    ArcadePresentationFx effects;
    (void)effects.trigger(1U, ArcadeFxCue::GuardBreak,
                         std::numeric_limits<float>::quiet_NaN(),
                         std::numeric_limits<float>::infinity(),
                         std::numeric_limits<float>::quiet_NaN());
    effects.advance(std::numeric_limits<double>::quiet_NaN());
    effects.advance(-1.0);
    effects.advance(10.0);

    const auto& frame = effects.frame();
    require(std::isfinite(frame.camera_offset_x), "camera x must remain finite");
    require(std::isfinite(frame.camera_offset_y), "camera y must remain finite");
    require(std::isfinite(frame.camera_zoom), "camera zoom must remain finite");
    for (const auto& particle : frame.particles) {
        if (!particle.active) continue;
        require(std::isfinite(particle.x) && std::isfinite(particle.y),
                "particle coordinates must remain finite");
        require(std::isfinite(particle.life_seconds),
                "particle lifetime must remain finite");
    }
}

void test_lifetimes_expire_without_negative_counters()
{
    ArcadePresentationFx effects;
    (void)effects.trigger(1U, ArcadeFxCue::Hit, 200.0F, 400.0F);
    require(effects.frame().particle_count > 0U, "hit should create particles");
    for (int index = 0; index < 20; ++index) effects.advance(0.10);
    require(effects.frame().particle_count == 0U,
            "particles should expire after their configured lifetime");
    require(effects.frame().ring_count == 0U,
            "rings should expire after their configured lifetime");
}

void test_default_accent_uses_cue_palette()
{
    ArcadePresentationFx hit;
    ArcadePresentationFx block;
    (void)hit.trigger(1U, ArcadeFxCue::Hit, 100.0F, 100.0F);
    (void)block.trigger(1U, ArcadeFxCue::Block, 100.0F, 100.0F);
    const auto hitColor = hit.frame().particles[0].color;
    const auto blockColor = block.frame().particles[0].color;
    require(hitColor.red == 255U && hitColor.green == 226U,
            "normal hit should use the warm contact palette by default");
    require(blockColor.red == 175U && blockColor.blue == 245U,
            "block should use the cool defensive palette by default");
}

void test_fixed_step_is_independent_of_render_partition()
{
    ArcadePresentationFx one_frame;
    ArcadePresentationFx many_frames;
    one_frame.reset(0xABCDEFU);
    many_frames.reset(0xABCDEFU);
    (void)one_frame.trigger(1U, ArcadeFxCue::Signature, 500.0F, 410.0F, 1.25F);
    (void)many_frames.trigger(1U, ArcadeFxCue::Signature, 500.0F, 410.0F, 1.25F);

    one_frame.advance(0.20);
    for (int index = 0; index < 12; ++index) many_frames.advance(1.0 / 60.0);

    const auto& a = one_frame.frame();
    const auto& b = many_frames.frame();
    require(a.particle_count == b.particle_count,
            "equal elapsed time should preserve particle count");
    require(a.ring_count == b.ring_count,
            "equal elapsed time should preserve ring count");
    require(nearlyEqual(a.camera_offset_x, b.camera_offset_x, 0.002F),
            "equal elapsed time should preserve camera motion");
    require(nearlyEqual(a.camera_zoom, b.camera_zoom, 0.002F),
            "equal elapsed time should preserve camera zoom");
}

} // namespace

int main()
{
    try {
        test_reset_is_empty_and_restores_camera();
        test_event_sequence_is_idempotent();
        test_visual_randomness_is_reproducible();
        test_particle_and_ring_budgets_are_hard_bounded();
        test_cue_hierarchy_has_distinct_visual_weight();
        test_invalid_time_and_positions_remain_finite();
        test_lifetimes_expire_without_negative_counters();
        test_default_accent_uses_cue_palette();
        test_fixed_step_is_independent_of_render_partition();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Potreby arcade presentation FX tests passed.\n";
    return EXIT_SUCCESS;
}
