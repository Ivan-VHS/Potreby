#include "arcade_presentation.hpp"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

ArcadePresentationEvent event(std::uint64_t sequence, ArcadeEventKind kind,
                              std::uint16_t intensity = 800)
{
    ArcadePresentationEvent result{};
    result.sequence = sequence;
    result.tick = 0;
    result.kind = kind;
    result.actor = 0;
    result.center_x = 420;
    result.center_y = 310;
    result.facing = 1;
    result.intensity = intensity;
    result.combo_length = 6;
    result.seed_hint = 0xabcdef01U;
    return result;
}

void test_match_reset_is_complete()
{
    ArcadePresentationDirector director;
    director.begin_match(42U);
    require(director.current_tick() == 0U, "match reset must clear presentation tick");
    require(director.last_event_sequence() == 0U, "match reset must clear event cursor");
    require(director.sample().particle_count == 0U, "match reset must clear particles");
    require(director.sample().ring_count == 0U, "match reset must clear impact rings");
    require(director.dropped_particle_count() == 0U,
            "match reset must clear diagnostics");
}

void test_event_sequence_is_idempotent()
{
    ArcadePresentationDirector director;
    director.begin_match(123U);
    const auto first = event(1U, ArcadeEventKind::Impact);
    require(director.emit(first), "first event must be accepted");
    const auto count = director.sample().particle_count;
    require(!director.emit(first), "repeated sequence must be rejected");
    require(director.sample().particle_count == count,
            "duplicate event must not create duplicate effects");
    require(!director.emit(event(1U, ArcadeEventKind::Counter)),
            "event sequence cannot be reused with a different kind");
    require(!director.emit(event(0U, ArcadeEventKind::Impact)),
            "zero is reserved as an invalid event sequence");
}

void test_all_event_families_have_stable_names()
{
    constexpr ArcadeEventKind kinds[] = {
        ArcadeEventKind::RoundStart, ArcadeEventKind::CellStart,
        ArcadeEventKind::AttackStart, ArcadeEventKind::Impact,
        ArcadeEventKind::Block, ArcadeEventKind::Counter,
        ArcadeEventKind::GuardBreak, ArcadeEventKind::Combo,
        ArcadeEventKind::Signature, ArcadeEventKind::Ultimate,
        ArcadeEventKind::WallSplat, ArcadeEventKind::Knockout,
        ArcadeEventKind::Victory, ArcadeEventKind::Defeat
    };
    for (const auto kind : kinds) {
        const char* name = arcade_event_name(kind);
        require(name != nullptr && name[0] != '\0',
                "every presentation event needs a stable diagnostic name");
    }
}

void test_impact_builds_layered_arcade_feedback()
{
    ArcadePresentationDirector director;
    director.begin_match(9U);
    require(director.emit(event(1U, ArcadeEventKind::Impact)),
            "impact event must be accepted");
    const auto frame = director.sample();
    require(frame.camera.offset_x != 0.0F || frame.camera.offset_y != 0.0F,
            "impact must perturb the presentation camera");
    require(frame.flash_strength > 0.0F, "impact must produce a screen flash cue");
    require(frame.vignette_strength > 0.0F,
            "impact must produce a vignette cue");
    require(frame.chromatic_strength > 0.0F,
            "impact must produce a chromatic separation cue");
    require(frame.particle_count > 0U, "impact must spawn a particle burst");
    require(frame.ring_count > 0U, "impact must spawn a radial ring");
    require(frame.afterimage_count > 0U,
            "impact must create a short-lived afterimage");
}

void test_counter_is_stronger_than_regular_block()
{
    ArcadePresentationDirector block;
    ArcadePresentationDirector counter;
    block.begin_match(1U);
    counter.begin_match(1U);
    require(block.emit(event(1U, ArcadeEventKind::Block)), "block must be accepted");
    require(counter.emit(event(1U, ArcadeEventKind::Counter)), "counter must be accepted");
    const auto block_frame = block.sample();
    const auto counter_frame = counter.sample();
    require(counter_frame.flash_strength > block_frame.flash_strength,
            "counter feedback must be visually stronger than a regular block");
    require(counter_frame.camera.zoom > block_frame.camera.zoom,
            "counter must have a stronger camera punctuation cue");
    require(counter_frame.ring_count >= block_frame.ring_count,
            "counter must not lose its impact ring layer");
}

void test_ultimate_uses_bounded_high_intensity_feedback()
{
    ArcadePresentationDirector director;
    director.begin_match(77U);
    require(director.emit(event(1U, ArcadeEventKind::Ultimate)),
            "ultimate event must be accepted");
    const auto frame = director.sample();
    require(frame.flash_strength <= 1.0F && frame.vignette_strength <= 1.0F &&
            frame.chromatic_strength <= 1.0F,
            "ultimate post cues must stay inside normalized bounds");
    require(frame.particle_count <= kArcadeParticleCapacity,
            "ultimate burst must fit the fixed particle pool");
    require(frame.ring_count <= kArcadeRingCapacity,
            "ultimate rings must fit the fixed ring pool");
    require(frame.afterimage_count <= kArcadeAfterimageCapacity,
            "ultimate afterimage must fit the fixed pool");
}

void test_quality_zero_disables_particles_but_keeps_camera_semantics()
{
    ArcadePresentationDirector director;
    director.begin_match(10U);
    director.set_quality(0U);
    require(director.emit(event(1U, ArcadeEventKind::Impact)),
            "event must still be registered at quality zero");
    const auto frame = director.sample();
    require(frame.particle_count == 0U,
            "lowest quality must skip particle generation");
    require(director.emit(event(2U, ArcadeEventKind::Ultimate)),
            "quality-zero ultimate still records the combat cue");
    require(director.sample().particle_count == 0U,
            "quality zero must not leak high-tier ultimate particles");
    require(frame.camera.zoom >= 1.0F,
            "lowest quality must preserve core camera feedback");
}

void test_tick_partition_is_deterministic()
{
    ArcadePresentationDirector whole;
    ArcadePresentationDirector partitioned;
    whole.begin_match(0x12345678U);
    partitioned.begin_match(0x12345678U);
    const auto cue = event(1U, ArcadeEventKind::Signature);
    require(whole.emit(cue) && partitioned.emit(cue),
            "both directors must accept the same event");
    whole.advance_to(27U);
    partitioned.advance_to(8U);
    partitioned.advance_to(19U);
    partitioned.advance_to(27U);

    const auto a = whole.sample();
    const auto b = partitioned.sample();
    require(a.tick == b.tick, "partitioning must not change the presentation tick");
    require(a.camera.offset_x == b.camera.offset_x &&
            a.camera.offset_y == b.camera.offset_y,
            "camera sampling must be deterministic for a fixed tick");
    require(a.flash_strength == b.flash_strength &&
            a.vignette_strength == b.vignette_strength,
            "envelope decay must be partition invariant");
    require(a.particle_count == b.particle_count &&
            a.ring_count == b.ring_count,
            "fixed-tick effect pools must be partition invariant");
    for (std::size_t index = 0; index < a.particle_count; ++index) {
        require(a.particles[index].x == b.particles[index].x &&
                a.particles[index].y == b.particles[index].y,
                "particle trajectories must be deterministic");
    }
}

void test_clock_is_monotonic_and_large_gap_is_bounded()
{
    ArcadePresentationDirector director;
    director.begin_match(2U);
    require(director.advance_to(12U), "clock must advance forward");
    require(!director.advance_to(7U), "clock must reject a rewind");
    require(director.current_tick() == 12U,
            "a rejected rewind must not mutate clock state");
    require(director.advance_to(5000U), "large gaps must be handled without unbounded catch-up");
    require(director.current_tick() == 5000U,
            "large-gap recovery must land on the requested tick");
    const auto frame = director.sample();
    require(frame.particle_count == 0U && frame.ring_count == 0U,
            "a long suspended frame must expire transient effects");
}

void test_rejects_out_of_order_event()
{
    ArcadePresentationDirector director;
    director.begin_match(15U);
    require(director.emit(event(5U, ArcadeEventKind::Impact)), "first event accepted");
    require(!director.emit(event(4U, ArcadeEventKind::Counter)),
            "out-of-order event must be rejected");
    require(director.last_event_sequence() == 5U,
            "rejected event must not move sequence cursor backwards");
}

void test_particle_and_ring_pools_are_fixed_capacity()
{
    ArcadePresentationDirector director;
    director.begin_match(88U);
    std::uint64_t sequence = 1U;
    for (int index = 0; index < 40; ++index) {
        auto cue = event(sequence++, ArcadeEventKind::Ultimate);
        cue.center_x = 200 + index * 4;
        cue.center_y = 300;
        require(director.emit(cue), "each unique event must be accepted");
        director.advance_to(director.current_tick() + 1U);
    }
    const auto frame = director.sample();
    require(frame.particle_count <= kArcadeParticleCapacity,
            "particle pool must never exceed its fixed capacity");
    require(frame.ring_count <= kArcadeRingCapacity,
            "ring pool must never exceed its fixed capacity");
    require(director.dropped_particle_count() > 0U,
            "overwriting a live particle must be observable");
    require(director.dropped_ring_count() > 0U,
            "overwriting a live ring must be observable");
}

void test_postprocessor_rejects_invalid_surfaces_without_mutation()
{
    ArcadeSurface invalid{};
    invalid.width = 4;
    invalid.height = 4;
    invalid.pixels.resize(3U, 0xff112233U);
    const auto before = invalid.pixels;
    ArcadePostProcessSettings settings{};
    settings.enabled = true;
    require(!ArcadePostProcessor::apply(invalid, settings),
            "pixel count mismatch must be rejected");
    require(invalid.pixels == before,
            "invalid surface rejection must not mutate input pixels");
}

void test_disabled_postprocessing_is_a_noop()
{
    ArcadeSurface surface{};
    surface.width = 2;
    surface.height = 2;
    surface.pixels = {0xff112233U, 0xff445566U,
                      0xff778899U, 0xffaabbccU};
    const auto before = surface.pixels;
    ArcadePostProcessSettings settings{};
    settings.enabled = false;
    ArcadePostProcessReport report{};
    require(ArcadePostProcessor::apply(surface, settings, &report),
            "disabled pass must accept a valid surface");
    require(surface.pixels == before, "disabled pass must not alter pixels");
    require(!report.applied && report.pixels_processed == 0U,
            "disabled pass must report a no-op");
}

void test_postprocessor_preserves_alpha_and_changes_enabled_frame()
{
    ArcadeSurface surface{};
    surface.width = 7;
    surface.height = 7;
    surface.pixels.assign(49U, 0xffeeeeeeU);
    surface.pixels[24U] = 0x80ffffffU;
    const auto before = surface.pixels;

    ArcadePostProcessSettings settings{};
    settings.enabled = true;
    settings.scanline_strength = 160U;
    settings.vignette_strength = 420U;
    settings.bloom_strength = 400U;
    settings.chromatic_shift = 2U;
    settings.contrast_permille = 1120U;
    settings.saturation_permille = 1040U;

    ArcadePostProcessReport report{};
    require(ArcadePostProcessor::apply(surface, settings, &report),
            "valid image must pass through the postprocessor");
    require(report.applied && report.pixels_processed == 49U,
            "postprocess report must describe the processed frame");
    require(surface.pixels != before,
            "enabled postprocess must create a visible pixel change");
    require((surface.pixels[24U] >> 24U) == 0x80U,
            "postprocess must preserve source alpha");
}

void test_postprocessor_is_deterministic()
{
    ArcadeSurface first{};
    first.width = 9;
    first.height = 5;
    for (std::uint32_t index = 0; index < 45U; ++index)
        first.pixels.push_back(0xff000000U | ((index * 47U) & 0x00ffffffU));
    ArcadeSurface second = first;

    ArcadePostProcessSettings settings{};
    settings.enabled = true;
    settings.scanline_strength = 120U;
    settings.vignette_strength = 310U;
    settings.bloom_strength = 240U;
    settings.chromatic_shift = 1U;
    require(ArcadePostProcessor::apply(first, settings),
            "first frame must process");
    require(ArcadePostProcessor::apply(second, settings),
            "second frame must process");
    require(first.pixels == second.pixels,
            "same source and settings must produce bit-identical output");
}

void test_postprocessor_clamps_extreme_settings()
{
    ArcadeSurface surface{};
    surface.width = 3;
    surface.height = 3;
    surface.pixels.assign(9U, 0xffffffffU);
    ArcadePostProcessSettings settings{};
    settings.enabled = true;
    settings.scanline_strength = 65535U;
    settings.vignette_strength = 65535U;
    settings.bloom_strength = 65535U;
    settings.chromatic_shift = 65535U;
    settings.pixel_grid = 255U;
    settings.red_offset = 30000;
    settings.green_offset = -30000;
    settings.blue_offset = 30000;
    require(ArcadePostProcessor::apply(surface, settings),
            "out-of-range settings must clamp safely");
    for (const auto pixel : surface.pixels) {
        require((pixel >> 24U) == 0xffU,
                "clamped processing must preserve alpha at every pixel");
    }
}

void test_surface_dimensions_and_pixel_capacity_are_checked()
{
    ArcadeSurface too_large{};
    too_large.width = 5000;
    too_large.height = 1;
    too_large.pixels.resize(5000U);
    require(!too_large.valid(), "oversized surface must be rejected");

    ArcadeSurface correct{};
    correct.width = 3;
    correct.height = 2;
    correct.pixels.resize(6U);
    require(correct.valid(), "exact ARGB buffer must be accepted");
}

} // namespace

int main()
{
    try {
        test_match_reset_is_complete();
        test_event_sequence_is_idempotent();
        test_all_event_families_have_stable_names();
        test_impact_builds_layered_arcade_feedback();
        test_counter_is_stronger_than_regular_block();
        test_ultimate_uses_bounded_high_intensity_feedback();
        test_quality_zero_disables_particles_but_keeps_camera_semantics();
        test_tick_partition_is_deterministic();
        test_clock_is_monotonic_and_large_gap_is_bounded();
        test_rejects_out_of_order_event();
        test_particle_and_ring_pools_are_fixed_capacity();
        test_postprocessor_rejects_invalid_surfaces_without_mutation();
        test_disabled_postprocessing_is_a_noop();
        test_postprocessor_preserves_alpha_and_changes_enabled_frame();
        test_postprocessor_is_deterministic();
        test_postprocessor_clamps_extreme_settings();
        test_surface_dimensions_and_pixel_capacity_are_checked();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby arcade presentation tests passed.\n";
    return 0;
}
