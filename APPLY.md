# Potreby release-quality calibration integration

Base repository: `Ivan-VHS/Potreby`  
Base commit: `ba95ff70437e05be2639970550b89cc53a30b841a770283575ece01f85e95ba4`  
Target branch: `codex/release-quality-calibration-20261225`

This package contains complete repository-relative replacement/new files and a guarded installer. It is designed to be applied to the exact inspected branch, not copied into an arbitrary newer checkout.

## Safe installation

1. Extract this archive outside the Potreby checkout.
2. In a terminal, run a dry run:

   ```sh
   python apply_overlay.py --repo /path/to/Potreby
   ```

3. Apply after the base commit, remote, branch and original-file hashes pass validation:

   ```sh
   python apply_overlay.py --repo /path/to/Potreby --apply
   ```

4. To stage the changed paths for review as part of the same operation:

   ```sh
   python apply_overlay.py --repo /path/to/Potreby --apply --stage
   ```

The installer fails closed if the checkout is not at the inspected commit, is not on the dedicated branch, has a different origin, or any replaced file differs from the inspected version. It writes backups under the checkout's `.git` directory; it never commits or pushes automatically.

## Local verification

```sh
python tools/validate_ecosystem_calibration.py
python -m unittest discover -s tools -p 'test_*.py' -v
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DPOTREBY_ENABLE_HARDENING=ON -DPOTREBY_ENABLE_IPO=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure --repeat until-fail:3
```

A real build, X11 runtime smoke test, GitHub Actions run and release publication are still required before publishing a stable release.
