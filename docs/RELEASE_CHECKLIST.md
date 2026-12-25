# Potreby Linux/X11 release and installation checklist

- [ ] Version and release notes are approved; the release tag exactly matches the CMake project version.
- [ ] Code and dependency license notices are included in the package.
- [ ] Every bundled media asset has verified redistribution rights; until then the portrait atlas and archival media stay out of the package.
- [ ] Clean Linux x86_64 configure/build succeeds from the repository root.
- [ ] Debug, hardened Release and AddressSanitizer/UndefinedBehaviorSanitizer configurations build successfully.
- [ ] Native CTest checks pass repeatedly, including combat, replay, catalog and procedural combat tests.
- [ ] Project data, ecosystem-calibration manifest and repository/release helper tests pass.
- [ ] `potreby --help`, `--version` and `--self-test` pass without an X11 display.
- [ ] Interactive game window starts under Xvfb and in an X11 session.
- [ ] CPack TGZ contains exactly the executable, README and Apache License 2.0.
- [ ] Release verifier confirms safe archive paths/types/sizes, executable permissions, ELF64 little-endian x86_64 architecture, and byte-for-byte executable identity.
- [ ] Release manifest records source ref/SHA, platform, artifact sizes/hashes and package inventory.
- [ ] SHA256SUMS contains the binary, archive and release-manifest checksums.
- [ ] GitHub Actions uploads the executable, verified installable TGZ, manifest and checksums only after tests pass.
- [ ] Release notes state the Linux/X11 platform boundary and do not claim DAK desktop certification, Windows/macOS, online PvP, rollback or final sprite animation without separate verification.
- [ ] DAK desktop integration is tested in the matching DAK source/runtime before a DAK-specific release is claimed.

## Installation acceptance

- [ ] A tagged GitHub Release contains `Potreby-<version>-Linux-x86_64.tar.gz` and matching `SHA256SUMS` entries.
- [ ] On a clean Linux x86_64 host, `python3 tools/install_potreby.py --release <tag>` downloads and verifies the published package without compiling source.
- [ ] Installed files are placed under `~/.local/opt/potreby/<tag>/` and the launcher is available as `~/.local/bin/potreby`.
- [ ] `~/.local/bin/potreby --version` and `~/.local/bin/potreby --self-test` pass after installation.
- [ ] Missing or invalid release assets and checksum mismatches stop installation without leaving a partial destination.
