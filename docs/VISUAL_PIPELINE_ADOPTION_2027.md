# Potreby Visual Adoption 2027

The executable work for this branch is in \`src/02-Current-Source/v0.4.0\`:

- \`source/cinematic_materials.hpp/.cpp\` provides the shared deterministic 2D material evaluator.
- \`source/main.cpp\` and \`source/windows_main.cpp\` consume it in their native arena rendering paths.
- \`assets/materials/material-library.v1.json\` records ten versioned surface profiles.
- \`tests/cinematic_materials_tests.cpp\` and CTest exercise bounds, repeatability, fog, wet surfaces, Fresnel, emissive extraction and tone mapping.
- \`docs/CINEMATIC_MATERIAL_PIPELINE_V1.md\` records supported behavior and the boundary to future GPU work.

Do not label current CPU primitive effects as real volumetric rendering, HDR framebuffer bloom, voxel GI, ray tracing, TAA or GPU particles. Those need a real backend, content and measured evidence. Full-body character animation and production arena layers remain separate art-completion gates. Gameplay plans, deterministic combat, hitboxes and frame data remain unchanged.
