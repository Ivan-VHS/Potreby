#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace potreby {

struct Color { int r; int g; int b; };

namespace ui {
// UTKA UI 2027: matte black surfaces, chalk typography and one signal accent.
inline constexpr Color panelShadow{4, 9, 18};
inline constexpr Color panelSurface{14, 14, 14};
inline constexpr Color panelSurfaceRaised{36, 36, 36};
inline constexpr Color panelOutline{58, 58, 58};
inline constexpr Color panelOutlineActive{255, 214, 0};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{228, 228, 228};
inline constexpr Color signalYellow{255, 214, 0};
inline constexpr Color panelSurfaceInteractive{46, 46, 46};
inline constexpr Color textMuted{184, 184, 184};
// Reserved semantic signals; not used as decorative accents.
inline constexpr Color signalRed{220, 38, 38};
inline constexpr Color signalBlue{107, 70, 193};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 14;
inline constexpr Color panelSurfaceFloating{46, 46, 46};
inline constexpr Color panelHighlight{72, 72, 72};
inline constexpr Color accentEmber{255, 214, 0};
inline constexpr Color accentGold{255, 214, 0};
inline constexpr Color accentIce{228, 228, 228};
inline constexpr Color signalMint{113, 211, 160};
inline constexpr Color signalViolet{173, 139, 255};
inline constexpr int panelDepthLevels = 4;
inline constexpr int hoverMotionMs = 140;
inline constexpr int panelMotionMs = 220;
inline constexpr int transitionMotionMs = 360;
} // namespace ui

/*
 * Renderer-neutral PBR intent for menu and inspection surfaces.
 * The current X11 host remains the fallback; these tokens are consumed only
 * by a capability-checked Reaper Spatial UI adapter when one is available.
 */
struct SpatialMaterialToken {
    std::string_view id;
    std::array<float, 3> albedoLinear;
    float metallic;
    float roughness;
    float ambientOcclusion;
    std::array<float, 3> emissiveLinear;
};

inline constexpr std::string_view spatialUiContract = "reaper.ui-spatial.v1";
inline constexpr std::string_view spatialRendererFallback = "x11-native-presentation";
inline constexpr bool spatialRendererRequiresCapabilitySnapshot = true;

inline constexpr std::array<SpatialMaterialToken, 4> spatialMaterialCatalog{{
    {"potreby-graphite", {0.012F, 0.014F, 0.017F}, 0.08F, 0.82F, 1.0F, {0.0F, 0.0F, 0.0F}},
    {"potreby-sovereign-gold", {0.546F, 0.352F, 0.100F}, 0.94F, 0.24F, 1.0F, {0.0F, 0.0F, 0.0F}},
    {"potreby-ceramic", {0.78F, 0.80F, 0.82F}, 0.02F, 0.46F, 1.0F, {0.0F, 0.0F, 0.0F}},
    {"potreby-active-signal", {0.78F, 0.58F, 0.12F}, 0.18F, 0.36F, 1.0F, {0.01F, 0.006F, 0.0F}}
}};

constexpr bool spatialMaterialTokenValid(const SpatialMaterialToken& material) noexcept {
    if (material.id.empty() || material.metallic < 0.0F || material.metallic > 1.0F ||
        material.roughness < 0.04F || material.roughness > 1.0F ||
        material.ambientOcclusion < 0.0F || material.ambientOcclusion > 1.0F) {
        return false;
    }
    for (const float channel : material.albedoLinear) {
        if (channel < 0.0F || channel > 1.0F) return false;
    }
    for (const float channel : material.emissiveLinear) {
        if (channel < 0.0F || channel > 16.0F) return false;
    }
    return true;
}

constexpr bool spatialMaterialCatalogValid() noexcept {
    for (std::size_t index = 0; index < spatialMaterialCatalog.size(); ++index) {
        if (!spatialMaterialTokenValid(spatialMaterialCatalog[index])) return false;
        for (std::size_t other = index + 1; other < spatialMaterialCatalog.size(); ++other) {
            if (spatialMaterialCatalog[index].id == spatialMaterialCatalog[other].id) return false;
        }
    }
    return true;
}

static_assert(spatialMaterialCatalogValid(), "Potreby spatial UI material catalog must be valid");
} // namespace ui
} // namespace potreby
