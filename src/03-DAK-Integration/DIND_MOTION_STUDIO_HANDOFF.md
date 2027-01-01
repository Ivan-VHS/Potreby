# Potreby × DIND Motion Studio — deterministic fighter-pose hand-off

**Status:** source-verified contract; no live DIND exporter is implemented in this repository yet.

Potreby remains the owner of its fighter roster, combat timing and native motion runtime. DIND may consume deterministic fighter pose tracks as an animation source after a dedicated exporter is implemented and qualified.

## Source timing must remain split

- Combat simulation: **60 Hz**.
- Skeletal pose samples: **12 Hz**.
- Each declared clip contains 4–16 pose samples.
- 29 named fighters, 33 clips per fighter and 957 declared clip tracks.
- Attack poses retain separate right-hand, left-hand, right-leg and left-leg clip identities.

The 60 Hz combat clock and 12 Hz pose sampling clock are not interchangeable. A future exporter must preserve both and carry the source commit and clip timing.

## Coordinate and asset boundaries

The source poses are character-local vector/skeletal samples with a pelvis baseline, X anatomical left/right, Y downward and design-pixel units before renderer scaling. Facing is a horizontal transform; it does not relabel the anatomical side of a limb.

The current motion library is **not** a set of artist-authored RGBA frame sheets. It uses runtime-generated skeletal/vector tracks. The source atlas provides reference art only. DIND must not infer raster alpha, photoreal anatomy, skin detail or production sprite sheets from the existence of a skeletal clip.

The machine-readable contract is [dind-potreby-motion-export.v1.json](dind-potreby-motion-export.v1.json).

## Export acceptance

A future adapter must prove deterministic sampling, preserve fighter IDs and side-specific attack identity, explicitly convert units if required, and pass frame-order/bounds tests. Raster replacement requires separate RGBA transparency, anatomy, facing and adjacent-frame QA.

## Ownership

Potreby owns source movement and combat state. DIND owns imported animation tracks, scene composition and video rendering. Reaper owns its project validator and declarative render plan; it does not become a second motion runtime.
