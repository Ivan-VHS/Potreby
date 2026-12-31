# Potreby Zig deterministic math

The Zig module exposes saturating signed 32-bit addition for deterministic
fixed-point simulation values. It avoids signed overflow and makes saturation
visible to the caller. It does not change combat rules, physics constants,
animation timing or the existing C#/C++ runtime.

Compiler: Zig 0.17.1 (stable). Run `zig fmt --check build.zig src/root.zig`,
`zig build test` and `zig build`. Link the static archive only for native
simulation paths that explicitly opt into the C ABI in
`include/ivhs_potreby_zig.h`.
