#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;
    if (panelShadowOffset < 0 || panelShadowOffset > 16) return 1;
    if (minimumControlTarget < 44) return 2;
    if (spacingUnit != 4) return 3;
    if (signalYellow.r != 255 || signalYellow.g != 230 || signalYellow.b != 0) return 4;
    if (panelSurface.r >= panelSurface.g + 30) return 5;
    return 0;
}
