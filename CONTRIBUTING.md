# Contributing to Potreby

Potreby is a native C++20/X11 fighting-game project. The active product source is under `02-Current-Source/v0.4.0`; historical prototypes and integration material must remain clearly separated from the active product.

## Development requirements
- CMake 3.20 or newer.
- C++20 compiler.
- X11 and libpng development headers.
- Python 3 for repository validation.
- Node.js 20 or newer for the sprite runtime checks.

## Build and verify
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
npm test
npm run check
```

## Engineering expectations
- Keep combat simulation deterministic and preserve the documented 60 Hz simulation contract.
- Keep fighter identity, roster slots, sprite manifests, and motion clips versioned and validated.
- Do not claim an animation or asset is authored when only a placeholder, atlas, or contract exists.
- Preserve third-party notices and verify redistribution rights for artwork, audio, fonts, and other assets.
- Add regression tests for combat logic, data validation, serialization, and platform-sensitive behavior.
- Update docs and changelog entries when user-visible behavior changes.

## Pull requests
Explain the gameplay or tooling impact, include acceptance criteria, list exact tests run, and attach screenshots or clips only when they contain no private or unlicensed material.

## Shared Ivan-VHS style contract

Apply the shared [Ivan-VHS / Infernal Systems Manifesto](IVAN_VHS_STYLE_MANIFESTO.md) and repository [AI context](SYSTEM_CONTEXT.prompt). This shared layer supplements, and never weakens, this repository's local architecture, safety, security, licensing, API/ABI, source-of-truth and verification requirements. Reuse existing capabilities before introducing new subsystems; keep side effects, resource limits and maturity evidence explicit; update tests and documentation with affected contracts.

## Local shared-style check

Run the contract guard directly with `bash scripts/validate_ivan_vhs_style.sh`. For automatic local execution, install the development-only pre-commit tool and activate the repository hook:

```sh
python -m pip install pre-commit
pre-commit install
pre-commit run --all-files
```

The same repository-contract guard runs in GitHub Actions. Pre-commit is a development tool, not an application/runtime dependency.
