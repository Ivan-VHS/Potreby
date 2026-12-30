#include "presentation_module_api.h"

#if defined(_WIN32)
#define POTREBY_EXPORT __declspec(dllexport)
#else
#define POTREBY_EXPORT __attribute__((visibility("default")))
#endif

namespace {
const PotrebyPresentationProfileV1 PROFILE{
    POTREBY_PRESENTATION_ABI_VERSION,
    static_cast<std::uint32_t>(sizeof(PotrebyPresentationProfileV1)),
    POTREBY_PRESENTATION_FLAG_ONLY,
    "fixture.no-combat",
    {255u, 230u, 0u},
    {255u, 96u, 64u},
    {0u, 0u},
    8u
};
}

extern "C" POTREBY_EXPORT const PotrebyPresentationProfileV1*
potreby_presentation_profile_v1()
{
    return &PROFILE;
}
