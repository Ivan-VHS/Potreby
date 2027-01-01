#include "potreby/reaper_provider.h"
#include "potreby/combat_runtime.hpp"

#include <cstdint>
#include <limits>

uint32_t potreby_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == POTREBY_REAPER_PROVIDER_ABI_VERSION ? UINT32_C(1) : UINT32_C(0);
}

int32_t potreby_reaper_move_valid_v1(uint32_t move_id) {
    if (move_id == 1U) {
        return potreby::combat::validate_move(potreby::combat::make_light_move()) ? 1 : 0;
    }
    if (move_id == 2U) {
        return potreby::combat::validate_move(potreby::combat::make_heavy_move()) ? 1 : 0;
    }
    return -1;
}

uint32_t potreby_reaper_tick_rate_v1(void) {
    return potreby::combat::kSimulationRateHz;
}

uint64_t potreby_reaper_state_hash_after_v1(
    uint32_t player_one_action,
    uint32_t player_two_action,
    uint32_t steps
) {
    constexpr uint32_t kMaximumSteps = 100000U;
    if (player_one_action > static_cast<uint32_t>(potreby::combat::Action::HeavyAttack) ||
        player_two_action > static_cast<uint32_t>(potreby::combat::Action::HeavyAttack) ||
        steps > kMaximumSteps) {
        return std::numeric_limits<uint64_t>::max();
    }

    potreby::combat::CombatRuntime runtime;
    const auto first = static_cast<potreby::combat::Action>(player_one_action);
    const auto second = static_cast<potreby::combat::Action>(player_two_action);
    for (uint32_t index = 0U; index < steps; ++index) {
        runtime.step(first, second);
    }
    return runtime.state_hash();
}
