## Change summary

Describe the problem and the smallest change that solves it.

## Change area

- [ ] Combat simulation or public API
- [ ] Fighter / move / arena data
- [ ] Reaper source
- [ ] DAK integration contract
- [ ] Renderer / UI / visual assets
- [ ] Build, tests, CI, or developer tooling
- [ ] Documentation / archive metadata

## Verification

- [ ] I ran the relevant CMake configure and build.
- [ ] I ran CTest with failure output enabled.
- [ ] I ran `python tools/validate_data.py` when project data or manifests changed.
- [ ] I added or updated a test for changed combat behavior.
- [ ] I checked that the change does not depend on render-frame timing.
- [ ] I verified schema references and stable IDs.

## Assets and binary files

- [ ] Every new asset has a recorded source and permission/license status.
- [ ] Binary files are intentional; generated build output is not committed.
- [ ] Historical or placeholder art is not described as final production content.
- [ ] Audio files, if referenced, remain archival unless an approved runtime integration is implemented separately.

## Compatibility and limits

- [ ] I documented data migration or schema compatibility when applicable.
- [ ] I listed checks that could not be run and why.
- [ ] I did not claim Reaper, DAK runtime, replay, online, audio, or platform support without executable verification.

## Reviewer notes

List known trade-offs, follow-up work, and any unresolved design decision.
