#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;
    if (panelShadowOffset < 0 || panelShadowOffset > 16) return 1;
    if (minimumControlTarget < 44) return 2;
    if (spacingUnit != 8) return 3;

    if (signalYellow.r != 255 || signalYellow.g != 218 || signalYellow.b != 52) return 4;
    if (panelSurface.r != 15 || panelSurface.g != 16 || panelSurface.b != 22) return 5;
    if (panelSurfaceRaised.r != 34 || panelSurfaceRaised.g != 30 || panelSurfaceRaised.b != 39) return 6;
    if (textPrimary.r != 255 || textPrimary.g != 255 || textPrimary.b != 255) return 7;
    if (textSecondary.r < 220 || textSecondary.g < 220 || textSecondary.b < 220) return 8;
    if (panelOutlineActive.r != signalYellow.r || panelOutlineActive.g != signalYellow.g
        || panelOutlineActive.b != signalYellow.b) return 9;

    return 0;
}
