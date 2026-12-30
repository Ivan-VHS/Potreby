## Change summary

Describe the user-visible or engineering change in a few sentences.

## Combat / replay behavior affected

Describe any affected combat, replay, deterministic simulation or roster contracts. Write `Not applicable` when unrelated.

## Scope and risk

- [ ] One focused change with a clear owner and rollback path.
- [ ] No generated build output, local credentials or unrelated files.
- [ ] Public contracts, manifests and documentation are updated where needed.

## Verification

- [ ] The Potreby Fast Gate passes for the current commit.
- [ ] Relevant specialized checks pass (Reaper, UI, browser, security, asset or release checks).
- [ ] Clean CMake configure/build and CTest were run locally when the fast gate is not yet available.
- [ ] Any skipped check or known limitation is explained below.

## Merge policy

- Add `automerge` only for small, reversible changes after reviewing the diff.
- Add `full-ci` for release, toolchain, build-system, broad data/asset, or other high-risk changes.
- Do not add `automerge` to release, migration, dependency, security-policy or destructive changes without explicit review.

## Compatibility and known limitations

State affected compatibility surfaces, risks and the simplest rollback.
