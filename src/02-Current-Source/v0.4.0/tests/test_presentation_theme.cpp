#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;

    if (panelShadowOffset < 0 || panelShadowOffset > 8) return 1;
    if (minimumControlTarget < 48) return 2;
    if (focusOutlineWidth < 3) return 11;
    if (focusOutline.r != signalYellow.r || focusOutline.g != signalYellow.g
        || focusOutline.b != signalYellow.b) return 12;
    if (motionDuration(220, true) != 0 || motionDuration(220, false) != 220
        || motionDuration(-1, false) != 0) return 13;
    if (spacingUnit != 8) return 3;

    if (canvas.r != 10 || canvas.g != 10 || canvas.b != 10) return 4;
    if (signalYellow.r != 255 || signalYellow.g != 230 || signalYellow.b != 0) return 5;
    if (panelSurface.r != 26 || panelSurface.g != 26 || panelSurface.b != 26) return 6;
    if (panelSurfaceRaised.r != 42 || panelSurfaceRaised.g != 42 || panelSurfaceRaised.b != 42) return 7;
    if (textPrimary.r != 255 || textPrimary.g != 255 || textPrimary.b != 255) return 8;
    if (textSecondary.r < 200 || textSecondary.g < 200 || textSecondary.b < 200) return 9;
    if (panelOutlineActive.r != signalYellow.r || panelOutlineActive.g != signalYellow.g
        || panelOutlineActive.b != signalYellow.b) return 10;

    return 0;
}
