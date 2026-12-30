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
inline constexpr Color panelSurface{18, 25, 35};
inline constexpr Color panelSurfaceRaised{31, 44, 60};
inline constexpr Color panelOutline{62, 79, 98};
inline constexpr Color panelOutlineActive{255, 146, 91};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{215, 225, 237};
inline constexpr Color signalYellow{244, 209, 94};
inline constexpr Color panelSurfaceInteractive{43, 60, 80};
inline constexpr Color textMuted{160, 177, 194};
// Reserved semantic signals; not used as decorative accents.
inline constexpr Color signalRed{220, 38, 38};
inline constexpr Color signalBlue{107, 70, 193};
inline constexpr int spacingUnit = 8;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 14;
inline constexpr Color panelSurfaceFloating{43, 60, 80};
inline constexpr Color panelHighlight{92, 120, 151};
inline constexpr Color accentEmber{255, 146, 91};
inline constexpr Color accentGold{244, 209, 94};
inline constexpr Color accentIce{112, 178, 248};
inline constexpr Color signalMint{113, 211, 160};
inline constexpr Color signalViolet{173, 139, 255};
inline constexpr int panelDepthLevels = 4;
inline constexpr int hoverMotionMs = 140;
inline constexpr int panelMotionMs = 220;
inline constexpr int transitionMotionMs = 360;
} // namespace ui

} // namespace potreby
