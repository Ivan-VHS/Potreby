#pragma once

namespace potreby {

struct Color { int r; int g; int b; };

namespace ui {
// Arena Ember — native presentation tokens. Fighter and stage art retain authored colors.
inline constexpr Color panelShadow{9, 9, 12};
inline constexpr Color panelSurface{27, 28, 38};
inline constexpr Color panelSurfaceRaised{40, 43, 56};
inline constexpr Color panelOutline{65, 68, 81};
inline constexpr Color panelOutlineActive{255, 117, 91};
inline constexpr Color textPrimary{247, 245, 255};
inline constexpr Color textSecondary{218, 217, 230};
// Kept as signalYellow for source compatibility; value is Arena Ember coral.
inline constexpr Color signalYellow{255, 117, 91};
inline constexpr Color panelSurfaceInteractive{55, 57, 72};
inline constexpr Color textMuted{164, 165, 183};
inline constexpr Color signalRed{228, 111, 113};
inline constexpr Color signalBlue{142, 155, 255};
inline constexpr int spacingUnit = 4;
inline constexpr int minimumControlTarget = 48;
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 12;
} // namespace ui
} // namespace potreby
