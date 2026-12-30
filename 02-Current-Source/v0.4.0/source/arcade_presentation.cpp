#include "arcade_presentation.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <new>
#include <utility>

namespace potreby {
namespace {

constexpr std::array<float, 16> kDirectionX{{
    1.000F, 0.924F, 0.707F, 0.383F, 0.000F, -0.383F, -0.707F, -0.924F,
    -1.000F, -0.924F, -0.707F, -0.383F, 0.000F, 0.383F, 0.707F, 0.924F
}};
constexpr std::array<float, 16> kDirectionY{{
    0.000F, 0.383F, 0.707F, 0.924F, 1.000F, 0.924F, 0.707F, 0.383F,
    0.000F, -0.383F, -0.707F, -0.924F, -1.000F, -0.924F, -0.707F, -0.383F
}};

std::uint32_t mix32(std::uint32_t value) noexcept
{
    value ^= value >> 16U;
    value *= 0x7feb352dU;
    value ^= value >> 15U;
    value *= 0x846ca68bU;
    value ^= value >> 16U;
    return value;
}

std::uint32_t event_random(std::uint32_t seed, std::uint64_t sequence,
                           std::uint32_t index, std::uint32_t hint) noexcept
{
    const auto low_sequence = static_cast<std::uint32_t>(sequence);
    const auto high_sequence = static_cast<std::uint32_t>(sequence >> 32U);
    return mix32(seed ^ low_sequence ^ (high_sequence * 0x9e3779b9U) ^
                 (index * 0x85ebca6bU) ^ hint);
}

float unit_range(std::uint32_t value) noexcept
{
    return static_cast<float>(value & 0xffffU) / 65535.0F;
}

int clamp_int(int value, int low, int high) noexcept
{
    return std::clamp(value, low, high);
}

std::uint8_t channel(std::uint32_t pixel, unsigned shift) noexcept
{
    return static_cast<std::uint8_t>((pixel >> shift) & 0xffU);
}

std::uint32_t pack_argb(std::uint8_t alpha, int red, int green, int blue) noexcept
{
    const auto r = static_cast<std::uint32_t>(clamp_int(red, 0, 255));
    const auto g = static_cast<std::uint32_t>(clamp_int(green, 0, 255));
    const auto b = static_cast<std::uint32_t>(clamp_int(blue, 0, 255));
    return (static_cast<std::uint32_t>(alpha) << 24U) | (r << 16U) | (g << 8U) | b;
}

int luminance(std::uint32_t pixel) noexcept
{
    return (static_cast<int>(channel(pixel, 16U)) * 54 +
            static_cast<int>(channel(pixel, 8U)) * 183 +
            static_cast<int>(channel(pixel, 0U)) * 19) / 256;
}

std::uint32_t sample_pixel(const std::vector<std::uint32_t>& pixels,
                           int width, int height, int x, int y) noexcept
{
    const int sx = clamp_int(x, 0, width - 1);
    const int sy = clamp_int(y, 0, height - 1);
    const auto index = static_cast<std::size_t>(sy) *
                       static_cast<std::size_t>(width) +
                       static_cast<std::size_t>(sx);
    return pixels[index];
}

int apply_gain(int value, int permille, int offset) noexcept
{
    return clamp_int(((value - 128) * permille) / 1000 + 128 + offset, 0, 255);
}

ArcadeColorRole event_color(ArcadeEventKind kind) noexcept
{
    switch (kind) {
    case ArcadeEventKind::Block: return ArcadeColorRole::Cyan;
    case ArcadeEventKind::Counter: return ArcadeColorRole::SignalYellow;
    case ArcadeEventKind::GuardBreak: return ArcadeColorRole::Violet;
    case ArcadeEventKind::Combo:
    case ArcadeEventKind::Signature: return ArcadeColorRole::SignalYellow;
    case ArcadeEventKind::Ultimate: return ArcadeColorRole::White;
    case ArcadeEventKind::WallSplat: return ArcadeColorRole::Ember;
    case ArcadeEventKind::Knockout:
    case ArcadeEventKind::Victory: return ArcadeColorRole::White;
    case ArcadeEventKind::Defeat: return ArcadeColorRole::Violet;
    case ArcadeEventKind::RoundStart:
    case ArcadeEventKind::CellStart:
    case ArcadeEventKind::AttackStart:
    case ArcadeEventKind::Impact:
    case ArcadeEventKind::Count: return ArcadeColorRole::Warm;
    }
    return ArcadeColorRole::Warm;
}

} // namespace

bool ArcadeSurface::valid() const noexcept
{
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) return false;
    const auto count = static_cast<std::uint64_t>(width) *
                       static_cast<std::uint64_t>(height);
    return count <= 16'777'216ULL &&
           pixels.size() == static_cast<std::size_t>(count);
}

void ArcadePresentationDirector::begin_match(std::uint32_t seed) noexcept
{
    seed_ = seed == 0U ? 0x50545242U : seed;
    tick_ = 0;
    last_event_sequence_ = 0;
    next_particle_ = 0;
    next_afterimage_ = 0;
    next_ring_ = 0;
    dropped_particles_ = 0;
    dropped_rings_ = 0;
    camera_shake_ = 0.0F;
    camera_roll_ = 0.0F;
    camera_zoom_impulse_ = 0.0F;
    flash_ = 0.0F;
    vignette_ = 0.0F;
    chromatic_ = 0.0F;
    bloom_ = 0.0F;
    particles_.fill({});
    afterimages_.fill({});
    rings_.fill({});
}

void ArcadePresentationDirector::set_quality(std::uint8_t quality) noexcept
{
    quality_ = std::min<std::uint8_t>(quality, 3U);
}

bool ArcadePresentationDirector::emit(const ArcadePresentationEvent& event) noexcept
{
    if (event.sequence == 0U || event.sequence <= last_event_sequence_) return false;
    if (event.tick < tick_) return false;
    if (event.tick > tick_ && !advance_to(event.tick)) return false;
    last_event_sequence_ = event.sequence;

    const float power = static_cast<float>(
        std::min<std::uint16_t>(event.intensity, 1000U)) / 1000.0F;
    const float quality_scale = static_cast<float>(quality_) / 3.0F;
    const float scaled = power * quality_scale;
    const ArcadeColorRole color = event_color(event.kind);
    const std::size_t standard_burst = 16U;

    switch (event.kind) {
    case ArcadeEventKind::RoundStart:
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.018F);
        flash_ = std::max(flash_, 0.08F * scaled);
        spawn_ring(event, ArcadeColorRole::Cyan, 2.8F, 24U);
        break;
    case ArcadeEventKind::CellStart:
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.008F);
        break;
    case ArcadeEventKind::AttackStart:
        spawn_afterimage(event, ArcadeColorRole::Cyan, 8U);
        break;
    case ArcadeEventKind::Impact:
        camera_shake_ = std::max(camera_shake_, 2.5F + 7.5F * scaled);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.012F + 0.035F * scaled);
        flash_ = std::max(flash_, 0.12F + 0.34F * scaled);
        vignette_ = std::max(vignette_, 0.20F + 0.28F * scaled);
        chromatic_ = std::max(chromatic_, 0.12F + 0.35F * scaled);
        bloom_ = std::max(bloom_, 0.20F + 0.40F * scaled);
        spawn_burst(event, standard_burst, 2.0F + 4.8F * scaled,
                    color, 18U);
        spawn_ring(event, color, 3.0F + 4.0F * scaled, 16U);
        spawn_afterimage(event, color, 9U);
        break;
    case ArcadeEventKind::Block:
        camera_shake_ = std::max(camera_shake_, 1.4F + 2.0F * scaled);
        flash_ = std::max(flash_, 0.10F + 0.12F * scaled);
        chromatic_ = std::max(chromatic_, 0.08F);
        spawn_burst(event, standard_burst / 2U, 1.5F + 2.4F * scaled,
                    ArcadeColorRole::Cyan, 12U);
        spawn_ring(event, ArcadeColorRole::Cyan, 2.4F, 12U);
        break;
    case ArcadeEventKind::Counter:
        camera_shake_ = std::max(camera_shake_, 5.0F + 7.0F * scaled);
        camera_roll_ = std::max(camera_roll_, 0.8F + 2.2F * scaled);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.03F);
        flash_ = std::max(flash_, 0.28F + 0.32F * scaled);
        chromatic_ = std::max(chromatic_, 0.35F);
        bloom_ = std::max(bloom_, 0.52F);
        spawn_burst(event, standard_burst + 6U, 3.2F + 5.0F * scaled,
                    ArcadeColorRole::SignalYellow, 22U);
        spawn_ring(event, ArcadeColorRole::SignalYellow, 4.5F, 20U);
        spawn_afterimage(event, ArcadeColorRole::SignalYellow, 13U);
        break;
    case ArcadeEventKind::GuardBreak:
        camera_shake_ = std::max(camera_shake_, 7.0F + 5.0F * scaled);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.04F);
        flash_ = std::max(flash_, 0.30F);
        vignette_ = std::max(vignette_, 0.55F);
        bloom_ = std::max(bloom_, 0.48F);
        spawn_burst(event, standard_burst + 8U, 3.5F + 4.0F * scaled,
                    ArcadeColorRole::Violet, 24U);
        spawn_ring(event, ArcadeColorRole::Violet, 4.8F, 22U);
        break;
    case ArcadeEventKind::Combo:
        camera_shake_ = std::max(camera_shake_, 3.0F + 3.0F * scaled);
        flash_ = std::max(flash_, 0.16F + 0.16F * scaled);
        bloom_ = std::max(bloom_, 0.38F);
        spawn_burst(event, standard_burst, 2.5F + 3.5F * scaled,
                    ArcadeColorRole::Ember, 18U);
        if (event.combo_length >= 5U)
            spawn_ring(event, ArcadeColorRole::SignalYellow, 4.0F, 18U);
        break;
    case ArcadeEventKind::Signature:
        camera_shake_ = std::max(camera_shake_, 7.0F + 5.0F * scaled);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.045F);
        flash_ = std::max(flash_, 0.42F);
        vignette_ = std::max(vignette_, 0.62F);
        chromatic_ = std::max(chromatic_, 0.45F);
        bloom_ = std::max(bloom_, 0.68F);
        spawn_burst(event, standard_burst + 14U, 3.8F + 4.5F * scaled,
                    ArcadeColorRole::SignalYellow, 28U);
        spawn_ring(event, ArcadeColorRole::SignalYellow, 5.5F, 26U);
        spawn_afterimage(event, ArcadeColorRole::SignalYellow, 16U);
        break;
    case ArcadeEventKind::Ultimate:
        camera_shake_ = std::max(camera_shake_, 11.0F + 7.0F * scaled);
        camera_roll_ = std::max(camera_roll_, 2.6F);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.075F);
        flash_ = std::max(flash_, 0.68F);
        vignette_ = std::max(vignette_, 0.78F);
        chromatic_ = std::max(chromatic_, 0.72F);
        bloom_ = std::max(bloom_, 0.92F);
        spawn_burst(event, standard_burst + 24U, 4.2F + 6.0F * scaled,
                    ArcadeColorRole::White, 34U);
        spawn_ring(event, ArcadeColorRole::White, 6.5F, 30U);
        spawn_ring(event, ArcadeColorRole::SignalYellow, 4.3F, 25U);
        spawn_afterimage(event, ArcadeColorRole::White, 20U);
        break;
    case ArcadeEventKind::WallSplat:
        camera_shake_ = std::max(camera_shake_, 9.0F);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.052F);
        flash_ = std::max(flash_, 0.52F);
        vignette_ = std::max(vignette_, 0.65F);
        spawn_burst(event, standard_burst + 12U, 4.5F,
                    ArcadeColorRole::Ember, 28U);
        spawn_ring(event, ArcadeColorRole::Ember, 5.0F, 23U);
        break;
    case ArcadeEventKind::Knockout:
        camera_shake_ = std::max(camera_shake_, 10.0F);
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.08F);
        flash_ = std::max(flash_, 0.72F);
        vignette_ = std::max(vignette_, 0.9F);
        chromatic_ = std::max(chromatic_, 0.6F);
        spawn_burst(event, standard_burst + 20U, 4.8F,
                    ArcadeColorRole::White, 38U);
        spawn_ring(event, ArcadeColorRole::SignalYellow, 7.0F, 36U);
        break;
    case ArcadeEventKind::Victory:
        camera_zoom_impulse_ = std::max(camera_zoom_impulse_, 0.035F);
        flash_ = std::max(flash_, 0.24F);
        vignette_ = std::max(vignette_, 0.32F);
        spawn_burst(event, standard_burst + 8U, 2.8F,
                    ArcadeColorRole::SignalYellow, 46U);
        break;
    case ArcadeEventKind::Defeat:
        vignette_ = std::max(vignette_, 0.82F);
        spawn_burst(event, standard_burst / 2U, 1.6F,
                    ArcadeColorRole::Violet, 30U);
        break;
    }
    return true;
}

bool ArcadePresentationDirector::advance_to(std::uint64_t tick) noexcept
{
    if (tick <= tick_) return false;
    const std::uint64_t delta = tick - tick_;
    if (delta > 3600U) {
        for (auto& particle : particles_) particle.active = false;
        for (auto& image : afterimages_) image.active = false;
        for (auto& ring : rings_) ring.active = false;
        camera_shake_ = 0.0F;
        camera_roll_ = 0.0F;
        camera_zoom_impulse_ = 0.0F;
        flash_ = 0.0F;
        vignette_ = 0.0F;
        chromatic_ = 0.0F;
        bloom_ = 0.0F;
        tick_ = tick;
        return true;
    }
    while (tick_ < tick) {
        ++tick_;
        tick_effects();
    }
    return true;
}

void ArcadePresentationDirector::tick_effects() noexcept
{
    camera_shake_ *= 0.84F;
    camera_roll_ *= 0.82F;
    camera_zoom_impulse_ *= 0.88F;
    flash_ *= 0.82F;
    vignette_ *= 0.91F;
    chromatic_ *= 0.86F;
    bloom_ *= 0.88F;

    if (camera_shake_ < 0.025F) camera_shake_ = 0.0F;
    if (camera_roll_ < 0.01F) camera_roll_ = 0.0F;
    if (camera_zoom_impulse_ < 0.0005F) camera_zoom_impulse_ = 0.0F;
    if (flash_ < 0.002F) flash_ = 0.0F;
    if (vignette_ < 0.002F) vignette_ = 0.0F;
    if (chromatic_ < 0.002F) chromatic_ = 0.0F;
    if (bloom_ < 0.002F) bloom_ = 0.0F;

    for (auto& particle : particles_) {
        if (!particle.active) continue;
        ++particle.age_ticks;
        particle.x += particle.velocity_x;
        particle.y += particle.velocity_y;
        particle.velocity_y += particle.gravity;
        if (particle.age_ticks >= particle.lifetime_ticks) particle.active = false;
    }
    for (auto& image : afterimages_) {
        if (!image.active) continue;
        ++image.age_ticks;
        if (image.age_ticks >= image.lifetime_ticks) image.active = false;
    }
    for (auto& ring : rings_) {
        if (!ring.active) continue;
        ++ring.age_ticks;
        ring.radius += ring.radius_step;
        if (ring.age_ticks >= ring.lifetime_ticks) ring.active = false;
    }
}

void ArcadePresentationDirector::spawn_burst(
    const ArcadePresentationEvent& event, std::size_t count, float speed,
    ArcadeColorRole color, std::uint16_t lifetime) noexcept
{
    if (quality_ == 0U) return;
    if (quality_ == 1U) count = (count + 2U) / 3U;
    else if (quality_ == 2U) count = (count * 2U + 2U) / 3U;
    count = std::min(count, kArcadeParticleCapacity);
    for (std::size_t index = 0; index < count; ++index) {
        const auto slot = next_particle_++ % particles_.size();
        if (particles_[slot].active) ++dropped_particles_;
        const auto random = event_random(seed_, event.sequence,
            static_cast<std::uint32_t>(index), event.seed_hint);
        const auto direction = static_cast<std::size_t>(random & 15U);
        const float factor = 0.45F + unit_range(random >> 4U) * 0.75F;
        const float size = 1.1F + unit_range(random >> 12U) * 2.9F;
        particles_[slot] = ArcadeParticle{
            static_cast<float>(event.center_x),
            static_cast<float>(event.center_y),
            kDirectionX[direction] * speed * factor,
            kDirectionY[direction] * speed * factor,
            0.045F + unit_range(random >> 20U) * 0.085F,
            size,
            0U,
            std::max<std::uint16_t>(lifetime, 1U),
            color,
            true
        };
    }
}

void ArcadePresentationDirector::spawn_ring(
    const ArcadePresentationEvent& event, ArcadeColorRole color,
    float radius_step, std::uint16_t lifetime) noexcept
{
    const auto slot = next_ring_++ % rings_.size();
    if (rings_[slot].active) ++dropped_rings_;
    rings_[slot] = ArcadeImpactRing{
        event.center_x, event.center_y, 2.0F, radius_step, 0U,
        std::max<std::uint16_t>(lifetime, 1U),
        std::min<std::uint16_t>(event.intensity, 1000U), color, true
    };
}

void ArcadePresentationDirector::spawn_afterimage(
    const ArcadePresentationEvent& event, ArcadeColorRole color,
    std::uint16_t lifetime) noexcept
{
    const auto slot = next_afterimage_++ % afterimages_.size();
    afterimages_[slot] = ArcadeAfterimage{
        event.center_x, event.center_y, event.actor,
        event.facing < 0 ? -1 : 1, 0U,
        std::max<std::uint16_t>(lifetime, 1U),
        std::min<std::uint16_t>(event.intensity, 1000U), color, true
    };
}

ArcadePresentationFrame ArcadePresentationDirector::sample() const noexcept
{
    ArcadePresentationFrame result{};
    result.tick = tick_;
    const std::uint32_t noise_x = mix32(seed_ ^ static_cast<std::uint32_t>(tick_));
    const std::uint32_t noise_y = mix32(seed_ ^ static_cast<std::uint32_t>(tick_ >> 1U) ^
                                        0xa511e9b3U);
    const float signed_x = static_cast<float>(static_cast<int>(noise_x % 2001U) - 1000) / 1000.0F;
    const float signed_y = static_cast<float>(static_cast<int>(noise_y % 2001U) - 1000) / 1000.0F;
    result.camera.offset_x = signed_x * camera_shake_;
    result.camera.offset_y = signed_y * camera_shake_ * 0.58F;
    result.camera.zoom = std::clamp(1.0F + camera_zoom_impulse_, 1.0F, 1.12F);
    result.camera.roll_degrees = std::clamp(signed_x * camera_roll_, -3.0F, 3.0F);
    result.flash_strength = std::clamp(flash_, 0.0F, 1.0F);
    result.vignette_strength = std::clamp(vignette_, 0.0F, 1.0F);
    result.chromatic_strength = std::clamp(chromatic_, 0.0F, 1.0F);
    result.post.enabled = quality_ >= 2U;
    result.post.scanline_strength = quality_ >= 2U ? 110U : 0U;
    result.post.vignette_strength = static_cast<std::uint16_t>(
        std::clamp(vignette_ * 420.0F, 0.0F, 420.0F));
    result.post.bloom_strength = static_cast<std::uint16_t>(
        std::clamp(bloom_ * 380.0F, 0.0F, 380.0F));
    result.post.chromatic_shift = static_cast<std::uint16_t>(
        std::clamp(chromatic_ * 2.0F, 0.0F, 2.0F));
    result.post.contrast_permille = 1020U;
    result.post.saturation_permille = static_cast<std::uint16_t>(
        1000U + static_cast<unsigned>(result.post.bloom_strength) / 5U);

    for (const auto& particle : particles_) {
        if (!particle.active || result.particle_count >= result.particles.size()) continue;
        result.particles[result.particle_count++] = particle;
    }
    for (const auto& image : afterimages_) {
        if (!image.active || result.afterimage_count >= result.afterimages.size()) continue;
        result.afterimages[result.afterimage_count++] = image;
    }
    for (const auto& ring : rings_) {
        if (!ring.active || result.ring_count >= result.rings.size()) continue;
        result.rings[result.ring_count++] = ring;
    }
    return result;
}

std::uint64_t ArcadePresentationDirector::current_tick() const noexcept
{
    return tick_;
}

std::uint64_t ArcadePresentationDirector::last_event_sequence() const noexcept
{
    return last_event_sequence_;
}

std::uint32_t ArcadePresentationDirector::dropped_particle_count() const noexcept
{
    return dropped_particles_;
}

std::uint32_t ArcadePresentationDirector::dropped_ring_count() const noexcept
{
    return dropped_rings_;
}

bool ArcadePostProcessor::apply(
    ArcadeSurface& surface, const ArcadePostProcessSettings& settings,
    ArcadePostProcessReport* report)
{
    if (report) *report = {};
    if (!surface.valid()) return false;
    if (!settings.enabled) return true;

    std::vector<std::uint32_t> source;
    try {
        source = surface.pixels;
    } catch (const std::bad_alloc&) {
        return false;
    }

    const int width = surface.width;
    const int height = surface.height;
    const int contrast = std::clamp<int>(settings.contrast_permille, 500, 1600);
    const int saturation = std::clamp<int>(settings.saturation_permille, 0, 1600);
    const int chroma = std::clamp<int>(settings.chromatic_shift, 0, 3);
    const int scanline = std::clamp<int>(settings.scanline_strength, 0, 500);
    const int vignette = std::clamp<int>(settings.vignette_strength, 0, 800);
    const int bloom = std::clamp<int>(settings.bloom_strength, 0, 800);
    const int grid = std::clamp<int>(settings.pixel_grid, 1, 8);

    std::size_t bright_samples = 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int sample_x = (x / grid) * grid;
            const int sample_y = (y / grid) * grid;
            const std::uint32_t base = sample_pixel(source, width, height,
                                                     sample_x, sample_y);
            const std::uint32_t red_source = chroma == 0 ? base :
                sample_pixel(source, width, height, sample_x - chroma, sample_y);
            const std::uint32_t blue_source = chroma == 0 ? base :
                sample_pixel(source, width, height, sample_x + chroma, sample_y);

            int red = channel(red_source, 16U);
            int green = channel(base, 8U);
            int blue = channel(blue_source, 0U);

            if (bloom > 0) {
                const std::uint32_t right = sample_pixel(source, width, height, sample_x + 1, sample_y);
                const std::uint32_t left = sample_pixel(source, width, height, sample_x - 1, sample_y);
                const std::uint32_t down = sample_pixel(source, width, height, sample_x, sample_y + 1);
                const std::uint32_t up = sample_pixel(source, width, height, sample_x, sample_y - 1);
                const int bright = std::max({
                    luminance(base), luminance(right), luminance(left),
                    luminance(down), luminance(up)
                });
                if (bright > 184) {
                    const int glow = ((bright - 184) * bloom) / 1000;
                    red += glow;
                    green += glow;
                    blue += glow;
                    ++bright_samples;
                }
            }

            red = apply_gain(red, contrast, settings.red_offset);
            green = apply_gain(green, contrast, settings.green_offset);
            blue = apply_gain(blue, contrast, settings.blue_offset);
            const int gray = (red * 54 + green * 183 + blue * 19) / 256;
            red = clamp_int(gray + ((red - gray) * saturation) / 1000, 0, 255);
            green = clamp_int(gray + ((green - gray) * saturation) / 1000, 0, 255);
            blue = clamp_int(gray + ((blue - gray) * saturation) / 1000, 0, 255);

            if (scanline > 0 && (y & 1) != 0) {
                const int multiplier = 1000 - scanline;
                red = (red * multiplier) / 1000;
                green = (green * multiplier) / 1000;
                blue = (blue * multiplier) / 1000;
            }

            if (vignette > 0) {
                const int dx = std::abs((2 * x + 1) - width);
                const int dy = std::abs((2 * y + 1) - height);
                const int radius = std::min(1000,
                    (dx * 500 / std::max(1, width)) +
                    (dy * 500 / std::max(1, height)));
                const int falloff = std::max(250, 1000 - std::max(0, radius - 380) * vignette / 620);
                red = (red * falloff) / 1000;
                green = (green * falloff) / 1000;
                blue = (blue * falloff) / 1000;
            }

            const auto alpha = channel(base, 24U);
            const auto destination = static_cast<std::size_t>(y) *
                                     static_cast<std::size_t>(width) +
                                     static_cast<std::size_t>(x);
            surface.pixels[destination] = pack_argb(
                alpha, red, green, blue);
        }
    }

    if (report) {
        report->pixels_processed = surface.pixels.size();
        report->bright_samples = bright_samples;
        report->applied = true;
    }
    return true;
}

const char* arcade_event_name(ArcadeEventKind kind) noexcept
{
    switch (kind) {
    case ArcadeEventKind::RoundStart: return "round_start";
    case ArcadeEventKind::CellStart: return "cell_start";
    case ArcadeEventKind::AttackStart: return "attack_start";
    case ArcadeEventKind::Impact: return "impact";
    case ArcadeEventKind::Block: return "block";
    case ArcadeEventKind::Counter: return "counter";
    case ArcadeEventKind::GuardBreak: return "guard_break";
    case ArcadeEventKind::Combo: return "combo";
    case ArcadeEventKind::Signature: return "signature";
    case ArcadeEventKind::Ultimate: return "ultimate";
    case ArcadeEventKind::WallSplat: return "wall_splat";
    case ArcadeEventKind::Knockout: return "knockout";
    case ArcadeEventKind::Victory: return "victory";
    case ArcadeEventKind::Defeat: return "defeat";
    }
    return "unknown";
}

} // namespace potreby
