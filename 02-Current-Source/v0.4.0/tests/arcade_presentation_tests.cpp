#include "arcade_presentation.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace potreby;

void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

CombatDebugSnapshot snapshot_at(std::uint64_t tick)
{
    CombatDebugSnapshot snapshot{};
    snapshot.authoritative_tick = tick;
    snapshot.active = true;
    snapshot.cell_index = 2;
    snapshot.procedure_index = 7;
    snapshot.fighters[0].name = "P1";
    snapshot.fighters[0].x = 420 + static_cast<int>(tick % 19U);
    snapshot.fighters[0].jump_height = static_cast<int>(tick % 7U);
    snapshot.fighters[0].facing = 1;
    snapshot.fighters[0].motion = CombatMotion::Attacking;
    snapshot.fighters[0].attack_phase = CombatAttackPhase::Active;
    snapshot.fighters[0].hitbox_active = true;
    snapshot.fighters[1].name = "P2";
    snapshot.fighters[1].x = 820 - static_cast<int>(tick % 13U);
    snapshot.fighters[1].facing = -1;
    snapshot.fighters[1].motion = CombatMotion::Hitstun;
    snapshot.hitstop_ticks = tick % 11U == 0U ? 3 : 0;
    return snapshot;
}

CombatEvent event_with(std::uint64_t sequence, CombatEventType type,
                       int damage = 120, std::string message = {})
{
    CombatEvent event{};
    event.sequence = sequence;
    event.type = type;
    event.cell = 2;
    event.procedure = 7;
    event.actor = 0;
    event.damage = damage;
    event.message = std::move(message);
    return event;
}

void test_hit_feedback_and_event_idempotence()
{
    ArcadePresentation presentation;
    presentation.reset(0x12345678U);
    const auto snapshot = snapshot_at(1);
    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::HitConnected)
    };
    presentation.synchronize(snapshot, events);

    const auto first = presentation.frame();
    require(first.particle_count > 0, "a hit must create impact particles");
    require(first.ring_count > 0, "a hit must create a shock ring");
    require(first.camera_zoom > 1.0F, "a hit must create a bounded camera impulse");
    require(first.impact_flash > 0.0F, "a hit must expose a post-processing flash");
    require(first.callout_count == 1U, "a hit must create one damage callout");
    require(first.callouts[0].kind == ArcadeCalloutKind::Damage &&
            first.callouts[0].value == 120,
            "damage callout must preserve the confirmed event value");
    require(presentation.last_event_sequence() == 1,
            "the event cursor must advance exactly to the latest sequence");

    presentation.synchronize(snapshot, events);
    const auto& second = presentation.frame();
    require(second.particle_count == first.particle_count,
            "replaying a consumed event must not duplicate particles");
    require(second.ring_count == first.ring_count,
            "replaying a consumed event must not duplicate rings");
    require(std::abs(second.camera_offset_x - first.camera_offset_x) < 0.0001F,
            "a duplicate sync at an unchanged simulation tick must be idempotent");
}

void test_counter_and_guard_break_layering()
{
    ArcadePresentation presentation;
    presentation.reset(0xA11CEU);
    std::vector<CombatEvent> events{
        event_with(1, CombatEventType::AttackBlocked, 0),
        event_with(2, CombatEventType::CounterConnected, 220),
        event_with(3, CombatEventType::GuardBreak, 0)
    };
    presentation.synchronize(snapshot_at(0), events);

    const auto& frame = presentation.frame();
    require(frame.particle_count > 0, "combat impacts must produce particles");
    require(frame.ring_count >= 3, "counter and guard break must layer impact rings");
    require(frame.vignette > 0.0F, "guard break must trigger a short vignette pulse");
    require(frame.callout_count == 3U,
            "block, counter and guard break each create one semantic callout");
    bool found_block = false;
    bool found_counter = false;
    bool found_guard_break = false;
    for (const auto& callout : frame.callouts) {
        if (!callout.active) continue;
        found_block |= callout.kind == ArcadeCalloutKind::Block && callout.value == 0;
        found_counter |= callout.kind == ArcadeCalloutKind::Counter && callout.value == 220;
        found_guard_break |= callout.kind == ArcadeCalloutKind::GuardBreak;
    }
    require(found_block && found_counter && found_guard_break,
            "defense callouts must preserve event semantics and actual values");
    require(frame.chromatic_offset > 0.0F,
            "heavy impacts must expose a chromatic post-FX parameter");
}

void test_same_seed_same_visual_stream()
{
    ArcadePresentation first;
    ArcadePresentation second;
    first.reset(0xCAFEU);
    second.reset(0xCAFEU);
    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::HitConnected, 140),
        event_with(2, CombatEventType::CounterConnected, 210),
        event_with(3, CombatEventType::ComboActivated, 0, "SIGNATURE ROUTE")
    };

    for (std::uint64_t tick = 0; tick <= 48; ++tick) {
        const auto snapshot = snapshot_at(tick);
        first.synchronize(snapshot, events);
        second.synchronize(snapshot, events);
        const auto& a = first.frame();
        const auto& b = second.frame();
        require(a.particle_count == b.particle_count &&
                a.ring_count == b.ring_count &&
                a.afterimage_count == b.afterimage_count,
                "identical seed and event streams must keep identical effect counts");
        require(std::abs(a.camera_offset_x - b.camera_offset_x) < 0.00001F &&
                std::abs(a.camera_offset_y - b.camera_offset_y) < 0.00001F,
                "identical seed and ticks must keep identical camera shake");
        require(std::abs(a.impact_flash - b.impact_flash) < 0.00001F,
                "identical seed and ticks must keep identical flash state");
    }
}

void test_tick_partition_invariance()
{
    ArcadePresentation one_step;
    ArcadePresentation partitioned;
    one_step.reset(0xBEEFU);
    partitioned.reset(0xBEEFU);
    ArcadePresentationSettings settings{};
    settings.motion_trails = false;
    one_step.set_settings(settings);
    partitioned.set_settings(settings);

    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::CounterConnected, 200)
    };
    one_step.synchronize(snapshot_at(0), events);
    partitioned.synchronize(snapshot_at(0), events);
    one_step.synchronize(snapshot_at(30), events);
    partitioned.synchronize(snapshot_at(10), events);
    partitioned.synchronize(snapshot_at(20), events);
    partitioned.synchronize(snapshot_at(30), events);

    const auto& a = one_step.frame();
    const auto& b = partitioned.frame();
    require(a.particle_count == b.particle_count && a.ring_count == b.ring_count,
            "visual effects must depend on simulation ticks, not host frame grouping");
    require(std::abs(a.camera_offset_x - b.camera_offset_x) < 0.00001F &&
            std::abs(a.camera_offset_y - b.camera_offset_y) < 0.00001F,
            "camera impulses must remain stable under tick partitioning");
    require(std::abs(a.camera_zoom - b.camera_zoom) < 0.00001F,
            "camera zoom must remain stable under tick partitioning");
}

void test_accessibility_and_quality_budget()
{
    ArcadePresentation presentation;
    presentation.reset(0xFACEU);
    ArcadePresentationSettings settings{};
    settings.quality = ArcadeEffectQuality::Economy;
    settings.reduced_motion = true;
    presentation.set_settings(settings);

    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::GuardBreak),
        event_with(2, CombatEventType::CounterConnected, 280)
    };
    presentation.synchronize(snapshot_at(1), events);
    const auto& frame = presentation.frame();
    require(frame.particle_count <= 28U,
            "economy quality must respect the fixed particle budget");
    require(frame.afterimage_count == 0,
            "reduced-motion mode must disable afterimages");
    require(std::abs(frame.camera_offset_x) < 0.00001F &&
            std::abs(frame.camera_offset_y) < 0.00001F &&
            std::abs(frame.camera_zoom - 1.0F) < 0.00001F,
            "reduced-motion mode must suppress camera translation and zoom");
    require(frame.impact_flash <= 0.12F,
            "reduced-motion mode must cap impact flashes");
}

void test_fixed_capacity_and_expiry()
{
    ArcadePresentation presentation;
    presentation.reset(0xD00DU);
    std::vector<CombatEvent> events;
    for (std::uint64_t sequence = 1; sequence <= 40; ++sequence) {
        events.push_back(event_with(sequence, CombatEventType::GuardBreak));
    }
    presentation.synchronize(snapshot_at(0), events);
    const auto& full = presentation.frame();
    require(full.particle_count <= kArcadeParticleCapacity,
            "particle storage must stay within its compile-time capacity");
    require(full.ring_count <= kArcadeRingCapacity,
            "ring storage must stay within its compile-time capacity");
    require(full.afterimage_count <= kArcadeAfterimageCapacity,
            "afterimage storage must stay within its compile-time capacity");
    require(full.callout_count <= kArcadeCalloutCapacity,
            "callout storage must stay within its compile-time capacity");

    for (std::uint64_t tick = 30; tick <= 180; tick += 30) {
        presentation.synchronize(snapshot_at(tick), events);
    }
    const auto& expired = presentation.frame();
    require(expired.particle_count == 0,
            "particles must expire through simulation ticks without draw calls");
    require(expired.ring_count == 0,
            "impact rings must expire through simulation ticks without draw calls");
    require(expired.callout_count == 0,
            "combat callouts must expire through simulation ticks without draw calls");
}

void test_stale_snapshot_does_not_underflow()
{
    ArcadePresentation presentation;
    presentation.reset(0x777U);
    presentation.synchronize(snapshot_at(24), {});
    require(presentation.frame().simulation_tick == 24,
            "a valid snapshot must advance the presentation clock");
    presentation.synchronize(snapshot_at(12), {});
    require(presentation.frame().simulation_tick == 12,
            "a stale host snapshot must not create an unsigned catch-up loop");
}

void test_settings_survive_round_reset_and_motion_toggle()
{
    ArcadePresentation presentation;
    presentation.reset(0x5151U);

    ArcadePresentationSettings settings{};
    settings.quality = ArcadeEffectQuality::Economy;
    settings.camera_shake = true;
    settings.motion_trails = true;
    settings.reduce_flashes = false;
    settings.reduced_motion = true;
    presentation.set_settings(settings);

    require(presentation.settings().camera_shake &&
            presentation.settings().motion_trails &&
            !presentation.settings().reduce_flashes,
            "reduced-motion must not overwrite the user's independent FX preferences");

    presentation.reset(0x5252U);
    require(presentation.settings().quality == ArcadeEffectQuality::Economy &&
            presentation.settings().reduced_motion,
            "round reset must preserve quality and accessibility settings");

    settings = presentation.settings();
    settings.reduced_motion = false;
    presentation.set_settings(settings);
    require(presentation.settings().camera_shake &&
            presentation.settings().motion_trails &&
            !presentation.settings().reduce_flashes,
            "disabling reduced-motion must restore the user's original FX preferences");

    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::HitConnected, 120)
    };
    presentation.synchronize(snapshot_at(1), events);
    require(presentation.frame().camera_zoom > 1.0F,
            "camera shake must become available again after reduced-motion is disabled");
    require(presentation.frame().impact_flash > 0.12F,
            "flash intensity must return to the independent flash preference");
}

void test_callout_motion_respects_reduced_motion()
{
    ArcadePresentation presentation;
    presentation.reset(0xC0110U);
    ArcadePresentationSettings settings{};
    settings.reduced_motion = true;
    settings.motion_trails = false;
    presentation.set_settings(settings);
    const std::vector<CombatEvent> events{
        event_with(1, CombatEventType::HitConnected, 90)
    };
    presentation.synchronize(snapshot_at(0), events);
    const auto before = presentation.frame().callouts[0];
    presentation.synchronize(snapshot_at(12), events);
    const auto after = presentation.frame().callouts[0];
    require(after.active, "callout remains visible during its bounded lifetime");
    require(std::abs(after.y - before.y) < 0.0001F,
            "reduced-motion disables floating callout translation");
    require(after.opacity() >= 0.0F && after.opacity() <= 1.0F,
            "callout fade remains in normalized range");
}

} // namespace

int main()
{
    try {
        test_hit_feedback_and_event_idempotence();
        test_counter_and_guard_break_layering();
        test_same_seed_same_visual_stream();
        test_tick_partition_invariance();
        test_accessibility_and_quality_budget();
        test_fixed_capacity_and_expiry();
        test_stale_snapshot_does_not_underflow();
        test_settings_survive_round_reset_and_motion_toggle();
        test_callout_motion_respects_reduced_motion();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }

    std::cout << "All Potreby arcade-presentation tests passed.\n";
    return 0;
}
