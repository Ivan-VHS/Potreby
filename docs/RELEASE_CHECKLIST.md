# Potreby Linux/X11 release and installation checklist

- [ ] Version and release notes are approved.
- [ ] Code and dependency license notices are included in the package.
- [ ] Every bundled media asset has verified redistribution rights; until then the portrait atlas and archival media stay out of the package.
- [ ] Clean Linux x86_64 configure/build succeeds from the repository root.
- [ ] Native CTest checks pass, including fighter catalog, routes and combat mechanics.
- [ ] `potreby --help`, `--version` and `--self-test` pass without an X11 display.
- [ ] Interactive game window starts in an X11 session.
- [ ] CPack TGZ contains the executable, README and Apache License 2.0.
- [ ] GitHub Actions uploads the executable, installable TGZ and SHA256SUMS only after tests pass.
- [ ] The release notes state the Linux/X11 platform boundary and do not claim DAK desktop certification, Windows/macOS, online PvP, rollback or final sprite animation without separate verification.
- [ ] DAK desktop integration is tested in the matching DAK source/runtime before a DAK-specific release is claimed.

## Installation acceptance

- [ ] A tagged GitHub Release contains `Potreby-<version>-Linux-x86_64.tar.gz` and a matching `SHA256SUMS` entry.
- [ ] On a clean Linux x86_64 host, `python3 tools/install_potreby.py --release <tag>` downloads and verifies the published package without compiling source.
- [ ] The installed application is placed under `~/.local/opt/potreby/<tag>/` and the launcher is available as `~/.local/bin/potreby`.
- [ ] `~/.local/bin/potreby --version` and `~/.local/bin/potreby --self-test` pass after installation.
- [ ] Missing or invalid release assets and checksum mismatches stop installation without leaving a partial destination.
