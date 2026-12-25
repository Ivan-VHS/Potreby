# Potreby release quality v1

The release workflow publishes only after the native Linux x86_64 executable and CPack TGZ pass the same verification contract.

## Required gates

1. Configure and build from the repository root using the active `02-Current-Source/v0.4.0` target.
2. Run CTest and the authoritative `tools/validate_data.py` check.
3. Confirm the interactive X11 application remains alive under Xvfb for the smoke-test window; CLI tests remain display-independent.
4. Verify the staged executable is an executable ELF64 x86_64 binary and reports its version through `--version`.
5. Verify the CPack TGZ's single `Potreby-<version>-Linux-x86_64/` root and require exactly `bin/potreby`, `share/doc/potreby/README.md` and `share/doc/potreby/LICENSE` beneath it; reject traversal paths, out-of-root entries, links, special files, duplicate paths and oversized payloads.
6. Compare the packaged executable byte-for-byte (SHA-256) with the staged executable.
7. Require `SHA256SUMS` to contain exactly the staged executable and install archive, and verify both digests before upload.
8. Emit `RELEASE-MANIFEST.json` with source commit, tag, target architecture, artifact sizes/digests, package entries and passing verifier gates. Publish a detached `RELEASE-MANIFEST.json.sha256` sidecar and verify it as well as `SHA256SUMS` before upload. This is a CI-produced verification report; it is not a signed SLSA/in-toto provenance statement.

## Deliberate limits

This pipeline certifies a Linux x86_64/X11 package only. Duck host integration, Reaper/C++ differential parity, Windows/macOS, online PvP, audio, final sprite animation and clean-host installation remain separate acceptance tasks. A package check is not a runtime certification of those surfaces.

Run the local verifier contract tests with:

```sh
python -m unittest discover -s tools/tests -p 'test_verify_release.py' -v
```
