# Platform compatibility

## Current host support

| Platform | Application host | Portable C++ gameplay core |
|---|---|---|
| Windows x64 | Native Win32 host; MSVC build and package checks | Qualified by the native Windows workflow |
| Linux x86_64 | Native X11 host; X11 and libpng are required | Qualified by Linux CI |
| macOS arm64 | No native desktop host is claimed yet | C++20 simulation, fighter motion, fighter animation and match-series contracts are compiled and tested |

The macOS workflow intentionally builds only the portable core. It does not install XQuartz, emulate Win32, or claim a working macOS application window. A native macOS host must be implemented as a separate presentation adapter before the desktop application can be listed as supported on macOS.

## Portable-core qualification

```sh
cmake -S tests/portable-core -B build/portable-core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/portable-core --config Release --parallel
ctest --test-dir build/portable-core -C Release --output-on-failure
```

The portable test project links the existing combat, motion, animation and match-series sources directly. It deliberately avoids the platform-specific Win32 and X11 frontends, keeping a single implementation owner for game rules.
