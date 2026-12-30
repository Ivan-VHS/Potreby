#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;

    if (panelShadowOffset < 0 || panelShadowOffset > 8) return 1;
    if (minimumControlTarget < 48) return 2;
    if (spacingUnit != 8) return 3;

    if (canvas.r != 10 || canvas.g != 10 || canvas.b != 10) return 4;
    if (signalYellow.r != 255 || signalYellow.g != 230 || signalYellow.b != 0) return 5;
    if (panelSurface.r != 26 || panelSurface.g != 26 || panelSurface.b != 26) return 6;
    if (panelSurfaceRaised.r != 42 || panelSurfaceRaised.g != 42 || panelSurfaceRaised.b != 42) return 7;
    if (textPrimary.r != 255 || textPrimary.g != 255 || textPrimary.b != 255) return 8;
    if (textSecondary.r < 200 || textSecondary.g < 200 || textSecondary.b < 200) return 9;
    if (panelOutlineActive.r != signalYellow.r || panelOutlineActive.g != signalYellow.g
        || panelOutlineActive.b != signalYellow.b) return 10;


    if (spatialUiContract != "reaper.ui-spatial.v1") return 10;
    if (!spatialMaterialCatalogValid() || spatialMaterialCatalog.size() != 4) return 11;
    if (!spatialRendererRequiresCapabilitySnapshot) return 12;
    if (spatialRendererFallback != "x11-native-presentation") return 13;
    if (spatialMaterialCatalog[1].metallic < 0.9F) return 14;
    if (spatialMaterialCatalog[1].roughness >= 0.3F) return 15;

    return 0;
}
