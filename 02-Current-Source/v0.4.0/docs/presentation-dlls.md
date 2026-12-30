# Presentation profile DLLs

Potreby supports an optional, narrowly scoped Windows presentation-profile DLL. It is not a combat plugin API and it cannot change fighters, movesets, planner cells, hit outcomes, round transitions, match seeds or the deterministic 60 Hz simulation.

## Build

The feature is disabled by default. Enable it only with a local Reaper checkout that provides the shared hash-pinned native-module loader:

```powershell
cmake -S . -B build/windows -A x64 -DBUILD_TESTING=ON `
  -DPOTREBY_ENABLE_VISUAL_MODULES=ON `
  -DPOTREBY_REAPER_SOURCE_DIR=C:/src/Reaper
cmake --build build/windows --config Release
ctest --test-dir build/windows -C Release --output-on-failure
```

## Load

Pass both explicit values when starting the Windows executable:

```text
Potreby.exe --visual-dll C:\\Potreby\\Visuals\\yellow-profile.dll --visual-sha256 <64-lowercase-hex-digest>
```

The path must be absolute and the digest must match the DLL bytes. There is no directory scanning, registry discovery or implicit plugin loading. If either option is missing or the pin fails, startup stops and the normal default palette remains untouched.

## ABI v1

The module exports `potreby_presentation_profile_v1` and returns a static `PotrebyPresentationProfileV1` descriptor. The descriptor contains:
- a stable ASCII module ID;
- an explicit presentation-only flag;
- accent and impact RGB values;
- a bounded screen-shake recommendation (maximum 12 pixels).

Unknown ABI versions, flags, malformed IDs, oversized descriptors or invalid shake values are rejected. The host copies the profile values and does not retain pointers into the DLL.

## Simulation boundary

The DLL supplies display metadata only. It has no callback into combat, no action-selection interface and no mutable access to player, fighter, planner or match state. The eight-slot round planner and deterministic combat engine remain the source of truth. Native DLL code executes inside the Windows process, so only explicitly trusted and hash-pinned modules should be used; hashing is integrity pinning, not sandboxing or publisher authentication.
