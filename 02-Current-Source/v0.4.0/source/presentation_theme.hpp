#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
inline constexpr Color panelShadow{3, 4, 6};
inline constexpr Color panelSurface{19, 22, 27};
inline constexpr Color panelOutline{61, 67, 77};
inline constexpr Color signalYellow{255, 230, 0};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 44;
inline constexpr int panelShadowOffset = 7;
inline constexpr int panelCornerInset = 12;
} // namespace ui

} // namespace potreby
