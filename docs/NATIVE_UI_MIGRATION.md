# Native UI migration — Potreby

**Branch:** `native-ui/migration-20261228`  
**Inventory:** 4 HTML, 2 CSS, 10 JavaScript files.

## HTML entry points

- `PROJECT_ATLAS.html`
- `Potreby_Combo_Arena.html`
- `product-site/index.html`
- `ui/2027/index.html`

## Native destination

- **C++20:** the combat simulation and presentation core remain the authoritative gameplay implementation.
- **Native presentation:** connect the UI to the existing C++ game model and replay interfaces; avoid reimplementing combat rules in the view layer.
- **C# .NET 10:** use the existing `csharp/Potreby.Presentation.csproj` only for cross-language presentation contracts and conformance, not as an independent simulation engine.
- **Atlas and product content:** move text and feature catalogues to Markdown/JSON; static art remains SVG/PNG.

## Acceptance criteria

Deterministic seeded combat, replay verification, bounded animation/sprite work, input validation, pause/resume, accessible controls and a clear separation between simulation state and rendering. Visual prototypes must not be mistaken for a functioning game build.

**Status:** native C++ core and C# presentation contract identified; full UI parity for Combo Arena and the 2027 interface remains to be implemented and tested before retiring HTML.
