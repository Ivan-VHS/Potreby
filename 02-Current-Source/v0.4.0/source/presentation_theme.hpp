#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
// UTKA UI 2027: matte black surfaces, chalk typography and one signal accent.
inline constexpr Color panelShadow{2, 2, 2};
inline constexpr Color panelSurface{26, 26, 26};
inline constexpr Color panelSurfaceRaised{42, 42, 42};
inline constexpr Color panelOutline{58, 58, 58};
inline constexpr Color panelOutlineActive{212, 175, 55};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{238, 238, 238};
inline constexpr Color signalYellow{212, 175, 55};
inline constexpr Color panelSurfaceInteractive{51, 51, 51};
inline constexpr Color textMuted{138, 138, 138};
// Reserved semantic signals; not used as decorative accents.
inline constexpr Color signalRed{220, 38, 38};
inline constexpr Color signalBlue{107, 70, 193};
inline constexpr int spacingUnit = 8;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 12;
} // namespace ui

} // namespace potreby
