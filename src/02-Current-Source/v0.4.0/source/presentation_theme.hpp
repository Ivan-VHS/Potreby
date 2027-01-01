#pragma once

namespace potreby {

struct Color {
    int r;
    int g;
    int b;
};

namespace ui {
// Potreby's native game chrome: matte black, chalk white and signal yellow.
// Semantic combat feedback (damage / warning) may use its own status colors.
inline constexpr Color canvas{10, 10, 10};
inline constexpr Color panelShadow{0, 0, 0};
inline constexpr Color panelSurface{26, 26, 26};
inline constexpr Color panelSurfaceRaised{42, 42, 42};
inline constexpr Color panelOutline{56, 56, 56};
inline constexpr Color panelOutlineActive{255, 230, 0};
inline constexpr Color textPrimary{255, 255, 255};
inline constexpr Color textSecondary{204, 204, 204};
inline constexpr Color signalYellow{255, 230, 0};
inline constexpr Color panelSurfaceInteractive{48, 48, 48};
inline constexpr Color textMuted{150, 150, 150};
inline constexpr Color signalRed{220, 38, 38};
inline constexpr Color signalBlue{107, 70, 193};
inline constexpr int spacingUnit = 8;
inline constexpr int controlHeight = 44;
inline constexpr int compactControlHeight = 40;
inline constexpr int panelGap = 16;
inline constexpr int cardRadius = 12;
inline constexpr int panelRadius = 16;
inline constexpr int windowRadius = 20;
inline constexpr int displayFontSize = 28;
inline constexpr int headingFontSize = 20;
inline constexpr int bodyFontSize = 16;
inline constexpr int captionFontSize = 12;
inline constexpr int minimumControlTarget = 48;
inline constexpr int focusOutlineWidth = 3;
inline constexpr Color focusOutline{255, 230, 0};

constexpr int motionDuration(int normalDurationMs, bool reducedMotion) noexcept
{
    return reducedMotion ? 0 : (normalDurationMs < 0 ? 0 : normalDurationMs);
}
inline constexpr int panelShadowOffset = 3;
inline constexpr int panelCornerInset = 14;
inline constexpr Color panelSurfaceFloating{48, 48, 48};
inline constexpr Color panelHighlight{78, 78, 78};
inline constexpr Color panelSurfaceInset{16, 16, 16};
inline constexpr Color panelOutlineQuiet{56, 56, 56};
inline constexpr Color textDisabled{132, 132, 132};
inline constexpr Color signalWarning{235, 178, 74};
inline constexpr Color signalSuccess{113, 211, 160};
inline constexpr Color signalInfo{132, 178, 220};
inline constexpr Color accentEmber{255, 230, 0};
inline constexpr Color accentGold{212, 175, 55};
inline constexpr Color accentIce{255, 255, 255};
inline constexpr Color signalMint{113, 211, 160};
inline constexpr Color signalViolet{173, 139, 255};
inline constexpr int panelDepthLevels = 4;
inline constexpr int hoverMotionMs = 140;
inline constexpr int panelMotionMs = 220;
inline constexpr int transitionMotionMs = 360;
inline constexpr int reducedMotionDurationMs = 0;
inline constexpr int ecoMotionDurationMs = 80;
} // namespace ui

} // namespace potreby
