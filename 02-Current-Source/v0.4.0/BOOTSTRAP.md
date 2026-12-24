# Potreby 0.4.0 bootstrap

The expanded 14-fighter source snapshot is committed at `projects/potreby/source-package-v0.4.0.tar.xz`. Extract and build from the DAK repository root:

```sh
tar -xJf projects/potreby/source-package-v0.4.0.tar.xz -C projects/potreby
cmake -S projects/potreby -B build/potreby -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/potreby --parallel
ctest --test-dir build/potreby --output-on-failure
```

Requires a C++20 compiler, CMake 3.20+, X11 development files and libpng. The native host reads `assets/fighters/fighters_atlas.png`.

## Art provenance

The source archive contains the 14-entry portrait atlas and machine-readable index. The central Library collection holds all 14 individual crops, source compositions, and Vera’s five-pose reference strip. Unnamed portraits are not promoted into the roster.
