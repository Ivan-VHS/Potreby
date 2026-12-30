#include "arcade_presentation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace potreby {
namespace {

constexpr float kPi = 3.14159265358979323846F;
constexpr float kGravity = 0.075F;

float clamped_unit(float value) noexcept
{
    return std::clamp(value, 0.0F, 1.0F);
}

std::uint16_t safe_lifetime(std::uint16_t value) noexcept
{
    return std::max<std::uint16_t>(1U, value);
}

} // namespace

float ArcadeParticle::opacity() const noexcept
{
    if (!active || lifetime_ticks == 0) return 0.0F;
    const float progress = static_cast<float>(age_ticks) /
                           static_cast<float>(lifetime_ticks);
    return clamped_unit(1.0F - progress);
}

float ArcadeImpactRing::opacity() const noexcept
{
    if (!active || lifetime_ticks == 0) return 0.0F;
    const float progress = static_cast<float>(age_ticks) /
                           static_cast<float>(lifetime_ticks);
    return clamped_unit(1.0F - progress);
}

float ArcadeCombatCallout::opacity() const noexcept
{
    if (!active || lifetime_ticks == 0U) return 0.0F;
    const float progress = static_cast<float>(age_ticks) /
                           static_cast<float>(lifetime_ticks);
    constexpr float kHoldProgress = 0.18F;
    if (progress <= kHoldProgress) return 1.0F;
    return std::clamp(1.0F - (progress - kHoldProgress) /
                      (1.0F - kHoldProgress), 0.0F, 1.0F);
}

void ArcadePresentation::reset(std::uint32_t seed) noexcept
{
    frame_ = {};
    random_state_ = seed == 0 ? 0x50545242u : seed;
    last_event_sequence_ = 0;
    previous_x_.fill(0.0F);
    previous_y_.fill(0.0F);
    has_previous_sample_.fill(false);
    particle_cursor_ = 0;
    ring_cursor_ = 0;
    afterimage_cursor_ = 0;
    callout_cursor_ = 0;
    shake_impulse_ = 0.0F;
    zoom_impulse_ = 0.0F;
}

void ArcadePresentation::set_settings(ArcadePresentationSettings settings) noexcept
{
    switch (settings.quality) {
    case ArcadeEffectQuality::Economy:
    case ArcadeEffectQuality::Standard:
    case ArcadeEffectQuality::Cinematic:
        break;
    default:
        settings.quality = ArcadeEffectQuality::Standard;
        break;
    }

    settings_ = settings;
    const bool restrained_motion = settings_.reduced_motion;
    const bool restrained_flashes = settings_.reduce_flashes || restrained_motion;
    if (restrained_flashes) {
        frame_.impact_flash = std::min(frame_.impact_flash, 0.12F);
        frame_.chromatic_offset = std::min(frame_.chromatic_offset, 0.35F);
    }
    if (!settings_.camera_shake || restrained_motion) {
        shake_impulse_ = 0.0F;
        zoom_impulse_ = 0.0F;
        frame_.camera_offset_x = 0.0F;
        frame_.camera_offset_y = 0.0F;
        frame_.camera_zoom = 1.0F;
    }
    if (!settings_.motion_trails || restrained_motion) {
        for (auto& image : frame_.afterimages) image.active = false;
        frame_.afterimage_count = 0;
    }
}

const ArcadePresentationSettings& ArcadePresentation::settings() const noexcept
{
    return settings_;
}

const ArcadePresentationFrame& ArcadePresentation::frame() const noexcept
{
    return frame_;
}

std::uint64_t ArcadePresentation::last_event_sequence() const noexcept
{
    return last_event_sequence_;
}

std::uint32_t ArcadePresentation::next_random() noexcept
{
    // Xorshift32 is intentionally local to presentation. Visual randomness
    // never consumes the simulation's random stream.
    if (random_state_ == 0) random_state_ = 0x50545242u;
    random_state_ ^= random_state_ << 13U;
    random_state_ ^= random_state_ >> 17U;
    random_state_ ^= random_state_ << 5U;
    return random_state_;
}

float ArcadePresentation::random_unit() noexcept
{
    constexpr float scale = 1.0F / 16777215.0F;
    return static_cast<float>(next_random() & 0x00ffffffU) * scale;
}

float ArcadePresentation::random_signed() noexcept
{
    return random_unit() * 2.0F - 1.0F;
}

std::size_t ArcadePresentation::particle_limit() const noexcept
{
    switch (settings_.quality) {
    case ArcadeEffectQuality::Economy: return 28;
    case ArcadeEffectQuality::Standard: return 72;
    case ArcadeEffectQuality::Cinematic: return kArcadeParticleCapacity;
    }
    return 72;
}

std::size_t ArcadePresentation::burst_scale() const noexcept
{
    switch (settings_.quality) {
    case ArcadeEffectQuality::Economy: return 1;
    case ArcadeEffectQuality::Standard: return 2;
    case ArcadeEffectQuality::Cinematic: return 3;
    }
    return 2;
}

float ArcadePresentation::impact_x(const CombatDebugSnapshot& snapshot,
                                   int actor) noexcept
{
    const auto& first = snapshot.fighters[0];
    const auto& second = snapshot.fighters[1];
    if (actor < 0 || actor > 1) {
        return (static_cast<float>(first.x) +
                static_cast<float>(second.x)) * 0.5F;
    }
    const auto& source = snapshot.fighters[static_cast<std::size_t>(actor)];
    const auto& target = snapshot.fighters[static_cast<std::size_t>(1 - actor)];
    return (static_cast<float>(source.x) +
            static_cast<float>(target.x)) * 0.5F;
}

float ArcadePresentation::impact_y(const CombatDebugSnapshot& snapshot,
                                   int actor) noexcept
{
    if (actor < 0 || actor > 1) return 430.0F;
    const auto& first = snapshot.fighters[static_cast<std::size_t>(actor)];
    const auto& second = snapshot.fighters[static_cast<std::size_t>(1 - actor)];
    const float height = (static_cast<float>(first.jump_height) +
                          static_cast<float>(second.jump_height)) * 0.5F;
    return std::clamp(430.0F - height, 170.0F, 510.0F);
}

void ArcadePresentation::spawn_burst(float x, float y, std::size_t count,
                                     ArcadeParticleStyle style, float power,
                                     std::uint8_t palette) noexcept
{
    if (count == 0 || particle_limit() == 0) return;
    const std::size_t scaled_count = std::min(
        count * burst_scale(), particle_limit());
    const float safe_power = std::clamp(power, 0.2F, 5.0F);

    for (std::size_t index = 0; index < scaled_count; ++index) {
        std::size_t attempts = 0;
        while (attempts < kArcadeParticleCapacity &&
               frame_.particles[particle_cursor_].active &&
               frame_.particle_count < particle_limit()) {
            particle_cursor_ = (particle_cursor_ + 1U) %
                               kArcadeParticleCapacity;
            ++attempts;
        }

        auto& particle = frame_.particles[particle_cursor_];
        const float angle = random_unit() * (2.0F * kPi);
        const float speed = (0.45F + random_unit() * 2.2F) * safe_power;
        particle.x = x + random_signed() * 5.0F;
        particle.y = y + random_signed() * 5.0F;
        particle.velocity_x = std::cos(angle) * speed;
        particle.velocity_y = std::sin(angle) * speed - safe_power * 0.35F;
        particle.radius = 1.0F + random_unit() * (style == ArcadeParticleStyle::Shard ? 2.2F : 1.8F);
        particle.rotation = random_unit() * 360.0F;
        particle.rotation_speed = random_signed() * 12.0F;
        particle.age_ticks = 0;
        particle.lifetime_ticks = static_cast<std::uint16_t>(
            14U + static_cast<unsigned int>(random_unit() * 29.0F));
        particle.style = style;
        particle.palette = static_cast<std::uint8_t>(palette % 5U);
        particle.active = true;
        particle_cursor_ = (particle_cursor_ + 1U) %
                           kArcadeParticleCapacity;
    }
    refresh_counts();
}

void ArcadePresentation::spawn_ring(float x, float y, float maximum_radius,
                                    float thickness, std::uint16_t lifetime,
                                    std::uint8_t palette) noexcept
{
    auto& ring = frame_.rings[ring_cursor_];
    ring.x = x;
    ring.y = y;
    ring.radius = 2.0F;
    ring.maximum_radius = std::clamp(maximum_radius, 4.0F, 420.0F);
    ring.thickness = std::clamp(thickness, 1.0F, 16.0F);
    ring.age_ticks = 0;
    ring.lifetime_ticks = safe_lifetime(lifetime);
    ring.palette = static_cast<std::uint8_t>(palette % 5U);
    ring.active = true;
    ring_cursor_ = (ring_cursor_ + 1U) % kArcadeRingCapacity;
    refresh_counts();
}

void ArcadePresentation::spawn_afterimage(
    std::size_t player, const CombatDebugFighter& fighter) noexcept
{
    if (!settings_.motion_trails || settings_.reduced_motion ||
        player >= 2U) return;

    auto& image = frame_.afterimages[afterimage_cursor_];
    image.x = static_cast<float>(fighter.x);
    image.y = 505.0F - static_cast<float>(fighter.jump_height);
    image.alpha = 0.58F;
    image.player = static_cast<std::uint8_t>(player);
    image.facing = static_cast<std::int8_t>(fighter.facing >= 0 ? 1 : -1);
    image.palette = static_cast<std::uint8_t>(player == 0U ? 0U : 1U);
    image.active = true;
    afterimage_cursor_ = (afterimage_cursor_ + 1U) %
                         kArcadeAfterimageCapacity;
    refresh_counts();
}

void ArcadePresentation::spawn_callout(
    ArcadeCalloutKind kind, float x, float y, int value,
    std::uint8_t player, std::uint8_t palette) noexcept
{
    ArcadeCombatCallout* selected = nullptr;
    for (std::size_t attempt = 0; attempt < kArcadeCalloutCapacity; ++attempt) {
        const std::size_t index = (callout_cursor_ + attempt) % kArcadeCalloutCapacity;
        if (!frame_.callouts[index].active) {
            selected = &frame_.callouts[index];
            callout_cursor_ = (index + 1U) % kArcadeCalloutCapacity;
            break;
        }
    }
    if (selected == nullptr) {
        selected = &frame_.callouts[0];
        for (auto& candidate : frame_.callouts) {
            if (candidate.age_ticks > selected->age_ticks) selected = &candidate;
        }
        callout_cursor_ = (static_cast<std::size_t>(
            selected - frame_.callouts.data()) + 1U) % kArcadeCalloutCapacity;
    }

    selected->x = std::clamp(x, 0.0F, 1280.0F);
    selected->y = std::clamp(y, 145.0F, 570.0F);
    selected->value = std::clamp(value, 0, 99999);
    selected->age_ticks = 0;
    selected->lifetime_ticks = 48U;
    selected->kind = kind;
    selected->palette = static_cast<std::uint8_t>(palette % 5U);
    selected->player = player == 1U ? 1U : 0U;
    selected->active = true;
    refresh_counts();
}

void ArcadePresentation::process_event(
    const CombatEvent& event, const CombatDebugSnapshot& snapshot) noexcept
{
    const float x = impact_x(snapshot, event.actor);
    const float y = impact_y(snapshot, event.actor);
    const int bounded_damage = std::clamp(event.damage, 0, 600);
    const float intensity = 1.0F +
        static_cast<float>(bounded_damage) / 240.0F;
    const bool restrained_flashes = settings_.reduce_flashes ||
                                    settings_.reduced_motion;

    switch (event.type) {
    case CombatEventType::HitConnected:
        spawn_burst(x, y, 8U + static_cast<std::size_t>(bounded_damage / 18),
                    ArcadeParticleStyle::Spark, intensity, 0U);
        spawn_ring(x, y, 54.0F + static_cast<float>(bounded_damage) * 0.32F,
                   3.0F, 22U, 0U);
        spawn_callout(ArcadeCalloutKind::Damage, x, y - 34.0F,
                      bounded_damage, static_cast<std::uint8_t>(event.actor == 1 ? 1 : 0), 0U);
        shake_impulse_ = std::max(shake_impulse_, 4.0F + intensity * 3.0F);
        zoom_impulse_ = std::max(zoom_impulse_, std::min(0.035F, intensity * 0.009F));
        frame_.impact_flash = std::max(frame_.impact_flash,
            restrained_flashes ? 0.07F : 0.16F + intensity * 0.035F);
        frame_.chromatic_offset = std::max(frame_.chromatic_offset,
            restrained_flashes ? 0.08F : 0.4F + intensity * 0.3F);
        frame_.motion_blur_strength = std::max(frame_.motion_blur_strength, 0.32F);
        break;

    case CombatEventType::CounterConnected:
        spawn_burst(x, y, 15U + static_cast<std::size_t>(bounded_damage / 14),
                    ArcadeParticleStyle::Energy, intensity * 1.18F, 1U);
        spawn_ring(x, y, 96.0F + static_cast<float>(bounded_damage) * 0.38F,
                   5.0F, 30U, 1U);
        spawn_ring(x, y, 48.0F, 2.0F, 18U, 0U);
        spawn_callout(ArcadeCalloutKind::Counter, x, y - 42.0F,
                      bounded_damage, static_cast<std::uint8_t>(event.actor == 1 ? 1 : 0), 1U);
        shake_impulse_ = std::max(shake_impulse_, 9.0F + intensity * 4.0F);
        zoom_impulse_ = std::max(zoom_impulse_, 0.045F);
        frame_.impact_flash = std::max(frame_.impact_flash,
            restrained_flashes ? 0.09F : 0.28F);
        frame_.chromatic_offset = std::max(frame_.chromatic_offset,
            restrained_flashes ? 0.1F : 1.1F);
        frame_.motion_blur_strength = std::max(frame_.motion_blur_strength, 0.62F);
        break;

    case CombatEventType::AttackBlocked:
        spawn_burst(x, y, 5U, ArcadeParticleStyle::Spark, 0.72F, 2U);
        spawn_ring(x, y, 34.0F, 2.0F, 15U, 2U);
        spawn_callout(ArcadeCalloutKind::Block, x, y - 28.0F,
                      0, static_cast<std::uint8_t>(event.actor == 1 ? 1 : 0), 1U);
        shake_impulse_ = std::max(shake_impulse_, 2.4F);
        break;

    case CombatEventType::GuardBreak:
        spawn_burst(x, y, 18U, ArcadeParticleStyle::Shard, 1.65F, 3U);
        spawn_ring(x, y, 116.0F, 6.0F, 36U, 3U);
        spawn_ring(x, y, 68.0F, 3.0F, 22U, 0U);
        spawn_callout(ArcadeCalloutKind::GuardBreak, x, y - 42.0F,
                      0, static_cast<std::uint8_t>(event.actor == 1 ? 1 : 0), 3U);
        shake_impulse_ = std::max(shake_impulse_, 13.0F);
        zoom_impulse_ = std::max(zoom_impulse_, 0.052F);
        frame_.impact_flash = std::max(frame_.impact_flash,
            restrained_flashes ? 0.1F : 0.34F);
        frame_.chromatic_offset = std::max(frame_.chromatic_offset,
            restrained_flashes ? 0.12F : 1.35F);
        frame_.vignette = std::max(frame_.vignette, 0.6F);
        frame_.motion_blur_strength = std::max(frame_.motion_blur_strength, 0.74F);
        break;

    case CombatEventType::ComboActivated: {
        const bool signature = event.message.find("SIGNATURE") != std::string::npos;
        const bool desperation = event.message.find("DESPERATION") != std::string::npos;
        const float power = signature || desperation ? 1.7F : 1.0F;
        const ArcadeParticleStyle style = signature || desperation
            ? ArcadeParticleStyle::Energy : ArcadeParticleStyle::Ember;
        spawn_burst(x, y - 18.0F, signature || desperation ? 18U : 8U,
                    style, power, signature ? 4U : 1U);
        if (signature || desperation) {
            spawn_callout(desperation ? ArcadeCalloutKind::Ultimate
                                      : ArcadeCalloutKind::Signature,
                          x, y - 46.0F, 0,
                          static_cast<std::uint8_t>(event.actor == 1 ? 1 : 0),
                          desperation ? 3U : 4U);
            spawn_ring(x, y, 140.0F, 4.0F, 38U, 4U);
            shake_impulse_ = std::max(shake_impulse_, 8.5F);
            zoom_impulse_ = std::max(zoom_impulse_, 0.032F);
        }
        break;
    }

    case CombatEventType::RoundCompleted:
        spawn_burst(640.0F, 330.0F, 28U, ArcadeParticleStyle::Ember,
                    1.35F, 4U);
        spawn_ring(640.0F, 340.0F, 220.0F, 3.0F, 48U, 4U);
        spawn_callout(ArcadeCalloutKind::Round, 640.0F, 285.0F,
                      0, 0U, 4U);
        break;

    case CombatEventType::CellStarted:
    case CombatEventType::ProcedureStarted:
    case CombatEventType::AttackStarted:
    case CombatEventType::CellCompleted:
        break;
    }
}

void ArcadePresentation::update_effects() noexcept
{
    for (auto& particle : frame_.particles) {
        if (!particle.active) continue;
        if (particle.age_ticks < particle.lifetime_ticks)
            ++particle.age_ticks;
        if (particle.age_ticks >= particle.lifetime_ticks) {
            particle.active = false;
            continue;
        }
        particle.x += particle.velocity_x;
        particle.y += particle.velocity_y;
        particle.velocity_x *= 0.986F;
        particle.velocity_y = particle.velocity_y * 0.986F + kGravity;
        particle.rotation += particle.rotation_speed;
        particle.rotation_speed *= 0.992F;
    }

    for (auto& ring : frame_.rings) {
        if (!ring.active) continue;
        if (ring.age_ticks < ring.lifetime_ticks) ++ring.age_ticks;
        if (ring.age_ticks >= ring.lifetime_ticks) {
            ring.active = false;
            continue;
        }
        const float progress = static_cast<float>(ring.age_ticks) /
                               static_cast<float>(ring.lifetime_ticks);
        const float eased = 1.0F - (1.0F - progress) * (1.0F - progress);
        ring.radius = 2.0F + (ring.maximum_radius - 2.0F) * eased;
        ring.thickness = std::max(0.65F, ring.thickness * 0.985F);
    }

    for (auto& image : frame_.afterimages) {
        if (!image.active) continue;
        image.alpha *= 0.79F;
        if (image.alpha < 0.035F) image.active = false;
    }

    for (auto& callout : frame_.callouts) {
        if (!callout.active) continue;
        if (callout.age_ticks < callout.lifetime_ticks) ++callout.age_ticks;
        if (callout.age_ticks >= callout.lifetime_ticks) {
            callout.active = false;
            continue;
        }
        if (!settings_.reduced_motion) callout.y -= 0.78F;
    }

    shake_impulse_ *= 0.79F;
    if (shake_impulse_ < 0.08F) shake_impulse_ = 0.0F;
    zoom_impulse_ *= 0.84F;
    if (zoom_impulse_ < 0.0005F) zoom_impulse_ = 0.0F;

    if (settings_.camera_shake && !settings_.reduced_motion) {
        frame_.camera_offset_x = random_signed() * shake_impulse_;
        frame_.camera_offset_y = random_signed() * shake_impulse_ * 0.52F;
        frame_.camera_zoom = 1.0F + zoom_impulse_;
    } else {
        frame_.camera_offset_x = 0.0F;
        frame_.camera_offset_y = 0.0F;
        frame_.camera_zoom = 1.0F;
    }

    frame_.impact_flash *= restrained_flashes ? 0.68F : 0.76F;
    frame_.chromatic_offset *= 0.79F;
    frame_.vignette *= 0.965F;
    frame_.motion_blur_strength *= 0.82F;
    frame_.hitstop_strength *= 0.72F;
    frame_.scanline_strength = settings_.scanlines && !settings_.reduced_motion
        ? 0.035F : 0.0F;
    if (frame_.impact_flash < 0.004F) frame_.impact_flash = 0.0F;
    if (frame_.chromatic_offset < 0.01F) frame_.chromatic_offset = 0.0F;
    if (frame_.vignette < 0.01F) frame_.vignette = 0.0F;
    if (frame_.motion_blur_strength < 0.01F) frame_.motion_blur_strength = 0.0F;
    if (frame_.hitstop_strength < 0.01F) frame_.hitstop_strength = 0.0F;
    refresh_counts();
}

void ArcadePresentation::fixed_step(const CombatDebugSnapshot& snapshot) noexcept
{
    update_effects();
    frame_.simulation_tick = snapshot.authoritative_tick;

    if (snapshot.hitstop_ticks > 0) {
        frame_.hitstop_strength = std::max(frame_.hitstop_strength, 0.55F);
    }

    if (!settings_.motion_trails || settings_.reduced_motion) return;
    if ((snapshot.authoritative_tick % 2U) != 0U) return;

    for (std::size_t player = 0; player < 2U; ++player) {
        const auto& fighter = snapshot.fighters[player];
        const float x = static_cast<float>(fighter.x);
        const float y = 505.0F - static_cast<float>(fighter.jump_height);
        const bool expressive_motion =
            fighter.motion == CombatMotion::Attacking ||
            fighter.motion == CombatMotion::Hitstun ||
            fighter.motion == CombatMotion::Jumping ||
            fighter.motion == CombatMotion::Knockout;
        const float dx = has_previous_sample_[player]
            ? x - previous_x_[player] : 0.0F;
        const float dy = has_previous_sample_[player]
            ? y - previous_y_[player] : 0.0F;
        if (expressive_motion && has_previous_sample_[player] &&
            (std::abs(dx) + std::abs(dy) >= 2.0F)) {
            spawn_afterimage(player, fighter);
        }
        previous_x_[player] = x;
        previous_y_[player] = y;
        has_previous_sample_[player] = true;
    }
}

void ArcadePresentation::refresh_counts() noexcept
{
    frame_.particle_count = 0;
    for (const auto& particle : frame_.particles) {
        if (particle.active) ++frame_.particle_count;
    }
    frame_.ring_count = 0;
    for (const auto& ring : frame_.rings) {
        if (ring.active) ++frame_.ring_count;
    }
    frame_.afterimage_count = 0;
    for (const auto& image : frame_.afterimages) {
        if (image.active) ++frame_.afterimage_count;
    }
    frame_.callout_count = 0;
    for (const auto& callout : frame_.callouts) {
        if (callout.active) ++frame_.callout_count;
    }
}

void ArcadePresentation::synchronize(
    const CombatDebugSnapshot& snapshot,
    const std::vector<CombatEvent>& events) noexcept
{
    for (const auto& event : events) {
        if (event.sequence <= last_event_sequence_) continue;
        process_event(event, snapshot);
        last_event_sequence_ = event.sequence;
    }

    const std::uint64_t previous_tick = frame_.simulation_tick;
    const std::uint64_t target_tick = snapshot.authoritative_tick;
    if (target_tick < previous_tick) {
        // A new round must call reset(). Recover safely from a stale host rather
        // than allowing unsigned tick underflow to create an unbounded loop.
        frame_.simulation_tick = target_tick;
        return;
    }

    const std::uint64_t elapsed = target_tick - previous_tick;
    const std::uint64_t steps = std::min<std::uint64_t>(
        elapsed, kArcadePresentationMaxCatchUpTicks);
    for (std::uint64_t step = 0; step < steps; ++step) {
        fixed_step(snapshot);
    }
    frame_.simulation_tick = target_tick;
    if (elapsed > kArcadePresentationMaxCatchUpTicks) {
        // Drop excess visual catch-up. Simulation time remains authoritative;
        // presentation must not spiral after a suspended/minimized window.
        previous_x_.fill(static_cast<float>(snapshot.fighters[0].x));
        previous_y_.fill(505.0F);
        has_previous_sample_.fill(false);
    }
    refresh_counts();
}

} // namespace potreby
