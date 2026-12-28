# Potreby — one native application

The production product is one C++20 executable: `potreby`.

## Entry point

- Root build: `CMakeLists.txt`
- Active application source: `02-Current-Source/v0.4.0`
- Native entry point: `02-Current-Source/v0.4.0/source/main.cpp`
- Runtime executable: `build/bin/potreby`
- One-command local launch: `bash run-potreby.sh`

## Internal modules

The CMake application target links the combat simulation, fighter animation and motion, X11 sprite-atlas presentation, and soundtrack player into the same executable. Their source files stay separate so each boundary remains testable; they are not independent applications.

## Data and supporting resources

Fighter/arena data, sprite manifests, pose atlases, motion libraries, soundtrack assets, schemas, and release metadata are inputs to the main application or its validation pipeline. Tests, build scripts, documentation, historical snapshots and integration contracts support engineering and delivery; they are not runtime applications.

## Source boundaries

Only `02-Current-Source/v0.4.0` is the active production application. The historical `Potreby/` compatibility source and archived prototypes remain separate and must not be merged into the active runtime without a separately reviewed migration.

## Launch contract

`bash run-potreby.sh` configures the root CMake project, builds only the `potreby` application target, and starts the produced executable. Set `POTREBY_BUILD_DIR`, `CMAKE_BUILD_TYPE`, `BUILD_TESTING` or `CMAKE_BUILD_PARALLEL_LEVEL` to override local build defaults. Runtime arguments are passed through unchanged.
