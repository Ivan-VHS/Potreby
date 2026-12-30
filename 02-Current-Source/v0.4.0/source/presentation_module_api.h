#ifndef POTREBY_PRESENTATION_MODULE_API_H
#define POTREBY_PRESENTATION_MODULE_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_PRESENTATION_ABI_VERSION 1U
#define POTREBY_PRESENTATION_ENTRYPOINT "potreby_presentation_profile_v1"
#define POTREBY_PRESENTATION_FLAG_ONLY 0x00000001U
#define POTREBY_PRESENTATION_MODULE_ID_CAPACITY 64U

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t flags;
    char module_id[POTREBY_PRESENTATION_MODULE_ID_CAPACITY];
    uint8_t accent_rgb[3];
    uint8_t impact_rgb[3];
    uint8_t reserved[2];
    uint16_t maximum_screen_shake_pixels;
} PotrebyPresentationProfileV1;

#ifdef __cplusplus
}
#endif

#endif
