# Engineering Standard 2027 — Potreby adoption

**Baseline:** [Ivan-VHS Engineering Standard 2027](https://github.com/Ivan-VHS/Reaper/blob/main/.github/ENGINEERING_STANDARD_2027.md), v1.0, 2026-12-28. This record supplements `AGENTS.md`, the C++20/X11 product scope and the explicit separation between active v0.4.0 and historical v0.1.0.

## Repository-specific acceptance rules

1. Keep v0.4.0 as the active product. Historical v0.1.0 remains an isolated compatibility/conformance target; do not mix its sources, generated data or build outputs into the active project.
2. Preserve the 29-fighter roster, eight-cell combat planner, deterministic 60 Hz simulation target, versioned fighter/arena data, sprite manifests, atlas slot mapping and release-package identity.
3. Keep simulation deterministic; wall-clock time is for presentation scheduling only. Pin seeds and test replay consistency.
4. Treat all assets as fallible. Validate manifests and atlas bounds; use documented fallback behavior for missing optional frames and never leave stale/undefined rendering.
5. Test malformed data, out-of-range fighter references, missing media, invalid frame timing, input conflicts and package corruption.
6. Keep C++20/X11-first boundaries, declared CMake targets and the existing source-module layout. Preserve licenses and attribution for every asset.
7. A completed build is not proof of complete animation coverage, authored motion clips or release-package integrity.

## Existing verification and first improvements

- Recursive tree snapshot: **658 entries**; **13** workflow definitions.
- `AGENTS.md` specifies Debug and Release CMake builds, CTest with `--no-tests=error`, data/asset/ecosystem validators and repository-audit checks. Preserve these as release evidence.
- Keep historical v0.1.0 conformance and sanitizer checks separate from active v0.4.0. Verify the archive and executable against the same source SHA before claiming a qualified release.

## GitHub protection gap observed

The active API-visible main ruleset includes PR requirements and blocks non-fast-forward updates, but it requires **0 approvals** and **0 status checks**. Classic branch protection could not be read by the connected integration (HTTP 403), so any additional protection remains unverified.

**Required settings follow-up:** retain PR/non-fast-forward protection, configure real Debug/Release and contract checks as required contexts, and use an independent approval where available without making a single-maintainer workflow impossible.
