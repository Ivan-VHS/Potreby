#ifndef REAPER_PROVIDER_RUNTIME_CONTRACT_V1_H
#define REAPER_PROVIDER_RUNTIME_CONTRACT_V1_H
#include <stdint.h>
#include "reaper/provider_sdk_v1.h"
/* Reaper owns loading, provenance, registration, sealing, binding and dispatch.
 * Providers own canonical algorithms and expose only thin typed adapters.
 * Native modules execute in-process; SHA-256 is an integrity pin, not a sandbox
 * or publisher identity. Keep modules open while registered handlers exist.
 * Bindings become callable only after the host seals the registries. */
#define REAPER_PROVIDER_RUNTIME_CONTRACT_ABI_VERSION UINT32_C(1)
#define REAPER_PROVIDER_RUNTIME_ENTRYPOINT REAPER_PROVIDER_SDK_ENTRYPOINT
#endif
