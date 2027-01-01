# Support

This document describes how to get help with Potreby.

## Before opening a request
1. Read the README and the relevant documentation under `02-Current-Source/v0.4.0/docs/`.
2. Search existing GitHub Issues for the same behavior.
3. Include the version/commit, Linux distribution, compiler/CMake versions, and a minimal reproducible example.

## Where to ask
- **Bug reports:** open a GitHub Issue with reproduction steps, expected and actual behavior, and sanitized logs.
- **Fighter, combat, or asset proposals:** describe the intended player-facing behavior, data/asset contract, and acceptance criteria.
- **Build or packaging issues:** include CMake/CTest output and the platform/architecture.
- **Security vulnerabilities:** do not use a public Issue; follow [SECURITY.md](SECURITY.md).

## Local verification
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build --build-config Release --output-on-failure --no-tests=error
python tools/validate_data.py
npm test
npm run check
```

Support is maintainer-led. Response times are not guaranteed, and a report does not create a support contract or commitment to implement a proposal.
