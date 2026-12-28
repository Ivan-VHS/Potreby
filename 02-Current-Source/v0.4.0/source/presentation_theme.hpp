#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
// UTKA UI 2027: matte black surfaces, chalk typography and one signal accent.
inline constexpr Color panelShadow{4, 5, 10};
inline constexpr Color panelSurface{15, 16, 22};
inline constexpr Color panelSurfaceRaised{34, 30, 39};
inline constexpr Color panelOutline{78, 71, 90};
inline constexpr Color panelOutlineActive{255, 218, 52};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{218, 219, 230};
inline constexpr Color signalYellow{255, 218, 52};
inline constexpr Color panelSurfaceInteractive{48, 43, 55};
inline constexpr Color textMuted{177, 180, 196};
// Combat HUD materials: recessed graphite, machined bevel and separate damage signals.
inline constexpr Color panelEdgeHighlight{126, 121, 139};
inline constexpr Color panelEdgeLowlight{7, 8, 13};
inline constexpr Color signalCombo{255, 154, 83};
inline constexpr Color signalGuard{94, 174, 255};
inline constexpr Color signalPerfect{124, 224, 161};
// Reserved semantic signals; not used as decorative accents.
inline constexpr Color signalRed{217, 116, 108};
inline constexpr Color signalBlue{125, 153, 173};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 12;
} // namespace ui

} // namespace potreby
