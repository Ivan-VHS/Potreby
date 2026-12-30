#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
// Potreby native HUD: neutral black surfaces, white type and one signal-yellow accent.
inline constexpr Color panelShadow{0, 0, 0};
inline constexpr Color panelSurface{14, 14, 14};
inline constexpr Color panelSurfaceRaised{36, 36, 36};
inline constexpr Color panelOutline{66, 66, 66};
inline constexpr Color signalYellow{255, 214, 0};
inline constexpr Color panelOutlineActive{255, 214, 0};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{224, 224, 224};
inline constexpr Color panelSurfaceInteractive{48, 48, 48};
inline constexpr Color textMuted{160, 160, 160};
// Semantic signals are reserved for real combat or system states, never decoration.
inline constexpr Color signalRed{220, 38, 38};
inline constexpr Color signalBlue{107, 70, 193};
inline constexpr int spacingUnit = 8;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 14;
inline constexpr Color panelSurfaceFloating{28, 28, 28};
inline constexpr Color panelHighlight{80, 80, 80};
inline constexpr Color accentEmber{255, 214, 0};
inline constexpr Color accentGold{255, 214, 0};
inline constexpr Color accentIce{232, 232, 232};
inline constexpr Color signalMint{113, 211, 160};
inline constexpr Color signalViolet{173, 139, 255};
inline constexpr int panelDepthLevels = 4;
inline constexpr int hoverMotionMs = 140;
inline constexpr int panelMotionMs = 220;
inline constexpr int transitionMotionMs = 360;
} // namespace ui

} // namespace potreby
