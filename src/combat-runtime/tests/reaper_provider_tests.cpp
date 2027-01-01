#include "potreby/reaper_provider.h"

#include <cassert>
#include <cstdint>
#include <limits>

int main() {
    assert(potreby_reaper_provider_abi_compatible_v1(1U) == 1U);
    assert(potreby_reaper_provider_abi_compatible_v1(2U) == 0U);
    assert(potreby_reaper_tick_rate_v1() == 60U);

    assert(potreby_reaper_move_valid_v1(1U) == 1);
    assert(potreby_reaper_move_valid_v1(2U) == 1);
    assert(potreby_reaper_move_valid_v1(0U) == -1);

    const auto neutral = potreby_reaper_state_hash_after_v1(0U, 0U, 60U);
    const auto moving = potreby_reaper_state_hash_after_v1(1U, 0U, 60U);
    assert(neutral != std::numeric_limits<std::uint64_t>::max());
    assert(moving != std::numeric_limits<std::uint64_t>::max());
    assert(neutral != moving);
    assert(neutral == potreby_reaper_state_hash_after_v1(0U, 0U, 60U));

    assert(potreby_reaper_state_hash_after_v1(99U, 0U, 1U) ==
           std::numeric_limits<std::uint64_t>::max());
    assert(potreby_reaper_state_hash_after_v1(0U, 0U, 100001U) ==
           std::numeric_limits<std::uint64_t>::max());
    return 0;
}
