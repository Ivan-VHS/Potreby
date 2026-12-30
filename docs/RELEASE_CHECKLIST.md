# Potreby native Linux/X11 build checklist

- [ ] Version and release notes are approved.
- [ ] Code and dependency license notices are included in the package.
- [ ] Every bundled media asset has verified redistribution rights; until then the portrait atlas and archival media stay out of the package.
- [ ] Clean Linux x86_64 configure/build succeeds from the repository root.
- [ ] Native CTest checks pass, including fighter catalog, routes and combat mechanics.
- [ ] `potreby --help`, `--version` and `--self-test` pass without an X11 display.
- [ ] Interactive game window starts in an X11 session.
- [ ] CPack TGZ contains the executable, README and Apache License 2.0.
- [ ] GitHub Actions uploads the executable and TGZ only after tests pass.
- [ ] The release notes state the Linux/X11 platform boundary and do not claim DAK desktop certification, Windows/macOS, online PvP, rollback or final sprite animation without separate verification.
- [ ] DAK desktop integration is tested in the matching DAK source/runtime before a DAK-specific release is claimed.
