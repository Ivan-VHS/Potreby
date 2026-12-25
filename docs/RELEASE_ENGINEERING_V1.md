# Potreby release engineering v1

## Supported artifact

The release contract qualifies one target: the Linux x86_64 native C++20/X11 game package. It does not certify Windows, macOS, DAK-native boot, online PvP, rollback, final sprite animation or a production audio runtime.

The installer contract remains: Potreby-<version>-Linux-x86_64.tar.gz, binary potreby-linux-x86_64 and SHA256SUMS. The archive has a root-relative layout (`bin/` and `share/`) without CPack's default top-level wrapper directory. It installs the executable, README and license only. Historical or candidate art is not silently redistributed.

## Build and publication flow

1. Initialize Git with SHA-256 object format and fetch the exact event commit. Standard actions/checkout initializes SHA-1 and cannot check out this repository's 64-character object IDs.
2. Compare version declarations in root CMake, active runtime CMake and project.json.
3. For a tag release, require the tag to be exactly v<source-version>.
4. Configure explicit Release with BUILD_TESTING=ON, build the target and run CTest with --no-tests=error.
5. Validate authoritative game data, CLI, packaged executable and X11 window under Xvfb.
6. Build the CPack TGZ; reject unsafe paths, links and special files; extract into a temporary directory and run help/version/self-test on the packaged binary.
7. Record source commit, tool versions, target, checks and SHA-256 digests in RELEASE-MANIFEST.json.
8. Generate SHA256SUMS for binary, package and manifest, then verify all three before upload.
9. Publisher rechecks downloaded checksums before attaching assets to GitHub Release.

The `tools/release_quality.py` tool uses only the Python standard library. Its nine tests cover source version drift, tag mismatch, traversal/absolute/drive-qualified archive paths, link rejection, end-to-end package/manifest verification and tamper detection. The suite is registered in CTest as `potreby.release-quality` when Python is available; CI installs Python and treats an empty CTest suite as a failure.

## Version discipline

The current baseline is 0.4.0. A new version must be changed consistently in root CMake, active runtime CMake and project.json. A mismatched tag is blocked. Workflow dispatch from a branch produces a candidate artifact but does not publish a GitHub Release; publication requires a tag event.

## Evidence and limitations

A successful workflow proves only the exact commit, target and checks recorded in its manifest. A digest gives integrity, not a code-signing or provenance attestation. CPack and checksums do not make the build hermetic or establish bit-for-bit reproducibility. No release is published merely because a workflow definition exists; the tag workflow must complete and attach assets.
