#include "presentation_theme.hpp"

int main()
{
    using namespace potreby::ui;

    if (panelShadowOffset < 0 || panelShadowOffset > 8) return 1;
    if (minimumControlTarget < 44) return 2;
    if (spacingUnit != 8) return 3;

    if (signalYellow.r != 255 || signalYellow.g != 117 || signalYellow.b != 91) return 4;
    if (panelSurface.r != 27 || panelSurface.g != 28 || panelSurface.b != 38) return 5;
    if (panelSurfaceRaised.r != 40 || panelSurfaceRaised.g != 43 || panelSurfaceRaised.b != 56) return 6;
    if (textPrimary.r != 247 || textPrimary.g != 245 || textPrimary.b != 255) return 7;
    if (textSecondary.r != 218 || textSecondary.g != 217 || textSecondary.b != 230) return 8;
    if (panelOutlineActive.r != signalYellow.r || panelOutlineActive.g != signalYellow.g
        || panelOutlineActive.b != signalYellow.b) return 9;


    if (spatialUiContract != "reaper.ui-spatial.v1") return 10;
    if (!spatialMaterialCatalogValid() || spatialMaterialCatalog.size() != 4) return 11;
    if (!spatialRendererRequiresCapabilitySnapshot) return 12;
    if (spatialRendererFallback != "x11-native-presentation") return 13;
    if (spatialMaterialCatalog[1].metallic < 0.9F) return 14;
    if (spatialMaterialCatalog[1].roughness >= 0.3F) return 15;

    return 0;
}
