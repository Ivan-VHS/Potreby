#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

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

} // namespace potreby
