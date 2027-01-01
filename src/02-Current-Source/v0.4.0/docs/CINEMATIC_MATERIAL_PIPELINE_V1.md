# Potreby — Cinematic Material & Lighting Pipeline v1

**Status:** native CPU presentation implementation and forward-compatible contract  
**Targets:** Linux/X11 and Windows/GDI+ hosts  
**Gameplay authority:** unchanged; this module is presentation-only

## Purpose

This module applies a material and lighting model to the existing 2D fighting-game presentation. It is deliberately compatible with Potreby's current native C++20 renderer. It does not introduce a second 3D engine, an unused Vulkan dependency, or GPU shader source that the current host cannot compile.

The material evaluator lives in \`source/cinematic_materials.hpp/.cpp\`. Both native hosts can use the same material presets, bounded local-light evaluation, weather response, puddle mask, Fresnel approximation, emissive extraction, fog blending and ACES-style tone mapping. It is deterministic for identical inputs and does not allocate while shading a surface.

## Material profiles

The initial library includes concrete, painted metal, rusted metal, asphalt, wet asphalt, fabric, skin, water, neon glass and emissive lamps. Each profile defines albedo, roughness, metallic response, ambient-occlusion weight, normal/height contribution, emissive energy, base wetness and puddle strength.

The CPU 2D host does not sample actual normal/roughness/metallic/height texture maps. The profile values are renderer-ready material parameters, not a claim that source texture maps already exist. Authored map files must be added through the asset pipeline and checked for provenance, format, color space, atlas padding and pixel-art sampling rules before being marked ready.

## Lighting and reflections

- Directional key light and ambient fill provide a stable arena light model.
- A bounded list of up to 32 local lights provides warm industrial lamp and cool neon influence without an unbounded draw-time loop.
- A low-cost ambient-bounce tint approximates secondary color bleed for the current 2D host; it is not voxel cone tracing or physically complete multi-bounce GI.
- Roughness and metallic values shape a restrained specular response. Schlick Fresnel and deterministic low-point puddle masks modulate wet surfaces.
- Emissive energy is kept in linear scene values; a thresholded bright-pass value is exposed for the host's bloom compositor.
- Exponential depth fog blends toward an arena atmosphere color.

Procedurally drawn fighter fallback bodies also use the Skin, Fabric and PaintedMetal profiles. Authored fighter atlases continue to render with their original pixel palette and nearest-neighbour treatment; the material pass does not recolor source atlas pixels.

The current X11 and GDI+ hosts remain CPU 2D renderers. True volumetric ray marching, HDR render targets, temporal reprojection, ray-traced reflections, cascaded 3D shadow maps, virtual texturing, GPU particles and ray-tracing features require a separately qualified GPU backend. The shared surface/material API is intended to carry settings to such a backend later; it does not pretend those features are active today.

## Quality tiers

| Tier | Material light | Local lights | Fog | Bloom metric | Temporal FX |
|---|---|---|---|---|---|
| Economy | yes | off | off | off | off |
| Standard | yes | up to 4 | off | off | off |
| High | yes | up to 12 | on | on | off |
| Cinematic | yes | up to 32 | on | on | on |

The current host can consume the color, fog and bloom metric with deterministic primitive drawing. Bloom metric extraction is not itself a multi-pass HDR bloom image.

## Integration invariants

- The Reaper-owned fixed 60 Hz combat simulation remains authoritative.
- Rendering, materials, local lights, atmosphere and visual random seeds cannot change damage, hit resolution, plans, outcomes or replay data.
- Screen-space HUD, timer, life bars and action prompts do not receive arena camera shake or scene post-processing.
- Fighter silhouette, hit/guard readability, palettes, pixel snapping, atlas pivots and frame timing remain release requirements.
- Accessibility settings must be able to disable or reduce flashes, camera motion, bloom and temporal effects.

## Validation

\`cinematic_materials_tests.cpp\` checks profile semantics, deterministic puddle masks, bounded local-light work, wetness/Fresnel output, fog, emissive extraction, ACES display limits and hostile-value handling. Run with the existing CMake/CTest workflow:

\`\`\`sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
\`\`\`

Passing this unit test does not certify visual quality on all GPUs or imply that missing authored fighter sheets, arena layers or texture maps have been completed.
