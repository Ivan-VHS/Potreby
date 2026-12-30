#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
inline constexpr Color panelShadow{2, 2, 2};
inline constexpr Color panelSurface{14, 14, 14};
inline constexpr Color panelSurfaceRaised{24, 24, 24};
inline constexpr Color panelOutline{58, 58, 58};
inline constexpr Color panelOutlineActive{255, 230, 0};
inline constexpr Color textPrimary{247, 247, 242};
inline constexpr Color textSecondary{181, 181, 174};
inline constexpr Color signalYellow{255, 230, 0};
inline constexpr Color signalRed{217, 74, 79};
inline constexpr Color signalBlue{70, 154, 213};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 44;
inline constexpr int panelShadowOffset = 7;
inline constexpr int panelCornerInset = 12;
} // namespace ui

} // namespace potreby
