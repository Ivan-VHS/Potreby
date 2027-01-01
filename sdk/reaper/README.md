# Reaper Provider SDK v1

- `include/reaper/typed_registry.h`: canonical typed operation ABI.
- `include/reaper/provider_sdk_v1.h`: native provider registration callback.
- `include/reaper/provider_runtime_contract_v1.h`: lifecycle and ownership contract.
- `contracts/system_contracts.v1.json`: machine-readable system contracts.

A native provider exports `int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host)` and calls `host->register_export(host->context, &descriptor)` for each operation it owns. Reaper fans the export out only to consumer repositories named in its verified manifest.

Handlers must delegate to this repository's canonical implementation. Do not copy another repository's algorithms. Native modules execute in-process: a digest pin verifies bytes, not publisher identity and not isolation. Keep the module loaded while any registered handler can run. A draft or source file is not a verified provider; binding requires manifest maturity `verified`.
