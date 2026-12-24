#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;
    if (panelShadowOffset < 0 || panelShadowOffset > 16) return 1;
    if (minimumControlTarget < 44) return 2;
    if (spacingUnit != 4) return 3;
    if (signalYellow.r != 255 || signalYellow.g != 230 || signalYellow.b != 0) return 4;
    if (panelSurface.r != 14 || panelSurface.g != 14 || panelSurface.b != 14) return 5;
    if (textPrimary.r < 240 || textPrimary.g < 240 || textPrimary.b < 230) return 6;
    if (panelOutlineActive.r != 255 || panelOutlineActive.g != 230 || panelOutlineActive.b != 0) return 7;
    return 0;
}
