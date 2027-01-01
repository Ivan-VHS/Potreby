# Potreby — Visual Help Atlas

> A visual guide to the tactical round-planning system, roster artwork, and native game builds.

## At a glance

Potreby is a native 2D fighting game. Each round is planned with exactly eight cells; each cell selects Hand, Foot, or Guard. The resulting plan is simulated automatically under the fixed-tick combat model.

## Gameplay and artwork

![Potreby gameplay preview](POTREBY_Impact_03_Illidia_vs_Blob.gif)

The animation is a gameplay preview. The sprite sheets and character atlases are **art/source references**, not proof that every move has a fully authored frame-by-frame animation. Additional material: [fighter preview](six_fighters_preview.png) · [8K impact contact sheet](POTREBY_8K_Impact_ContactSheet.jpg) · [selected character atlas](selected-character-atlas.webp).

## Round planning

```mermaid
flowchart LR
  A[Choose fighter] --> B[Fill 8 action cells]
  B --> C[Hand / Foot / Guard]
  C --> D[Automatic 60 Hz round simulation]
  D --> E[Round result]
  E --> F[Best-of-3 match state]
```

## Quick help

1. Read [README](README.md) for platform requirements and build instructions.
2. Use [archive overview](ARCHIVE_OVERVIEW.md) to understand the artwork and source archive.
3. Review [integration status](Potreby-INTEGRATION-STATUS.md) before relying on an external host.
4. Keep the canonical eight-cell round mechanic; do not replace it with real-time character controls.

## Useful links

[README](README.md) · [Archive overview](ARCHIVE_OVERVIEW.md) · [Integration status](Potreby-INTEGRATION-STATUS.md) · [Implementation report](IMPLEMENTATION-REPORT.md) · [Support](SUPPORT.md)