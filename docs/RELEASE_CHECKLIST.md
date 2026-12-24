# Release checklist

- [ ] Version and release notes are approved.
- [ ] Source license and every redistributed asset's rights are verified.
- [ ] No credentials, local paths or temporary build files are included.
- [ ] Clean Windows and Linux builds pass.
- [ ] CTest passes, including replay smoke and resource validation.
- [ ] `potreby_replay_diff` can inspect generated `.rply` files.
- [ ] Runtime audio assignments contain only approved WAV payloads.
- [ ] README and known limitations match the shipped build.
- [ ] Banner and exactly three gameplay preview frames are genuine captures from the release candidate.
- [ ] Duck platform integration is tested on the declared target version.
- [ ] CPack/release artifact is generated only after build and smoke tests pass.
