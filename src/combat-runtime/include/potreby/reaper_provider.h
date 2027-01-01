#ifndef POTREBY_REAPER_PROVIDER_H
#define POTREBY_REAPER_PROVIDER_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(POTREBY_REAPER_PROVIDER_BUILD)
#    define POTREBY_REAPER_PROVIDER_API __declspec(dllexport)
#  else
#    define POTREBY_REAPER_PROVIDER_API __declspec(dllimport)
#  endif
#else
#  define POTREBY_REAPER_PROVIDER_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_REAPER_PROVIDER_ABI_VERSION UINT32_C(1)

POTREBY_REAPER_PROVIDER_API uint32_t potreby_reaper_provider_abi_compatible_v1(uint32_t requested_abi);
POTREBY_REAPER_PROVIDER_API int32_t potreby_reaper_move_valid_v1(uint32_t move_id);
POTREBY_REAPER_PROVIDER_API uint32_t potreby_reaper_tick_rate_v1(void);
/* Returns a deterministic state hash; UINT64_MAX means invalid action/step input. */
POTREBY_REAPER_PROVIDER_API uint64_t potreby_reaper_state_hash_after_v1(
    uint32_t player_one_action,
    uint32_t player_two_action,
    uint32_t steps
);

#ifdef __cplusplus
}
#endif

#endif
