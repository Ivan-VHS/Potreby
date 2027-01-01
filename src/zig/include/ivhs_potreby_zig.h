#ifndef IVHS_POTREBY_ZIG_H
#define IVHS_POTREBY_ZIG_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1: 0 exact result, 1 null output, 2 saturated high, 3 saturated low. */
uint32_t ivhs_potreby_zig_abi_version(void);
uint8_t ivhs_potreby_saturating_add_i32(int32_t left, int32_t right, int32_t *out);
#ifdef __cplusplus
}
#endif
#endif
