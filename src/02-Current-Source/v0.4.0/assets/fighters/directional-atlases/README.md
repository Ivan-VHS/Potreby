# Directional fighter pose atlases

These PNG files are generated at build time from the approved combat_pose_atlas.png source.

- One file per canonical fighter ID: ivan.png, mora.png, kurt.png, vita.png, r01.png, blop.png, shadow.png, skech.png, vera.png, leya.png, marta.png, nika.png, boris.png, max.png.
- Image size: 256×128 pixels.
- Frame 0 (x=0): existing source pose, facing right.
- Frame 1 (x=128): horizontal mirror, facing left.
- Transparency is preserved.
- manifest.json records frame rectangles and fighter bindings.

This is a directional pose export, not a complete animation pack. Each fighter currently has one authored pose; missing animation clips continue to use the existing procedural renderer. Slot 15 is an unassigned reserve and is intentionally omitted.

The source checkout does not store generated build output. Run the export script or build the CMake project to create these files.
