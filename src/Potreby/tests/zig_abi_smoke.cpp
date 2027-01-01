#include "potreby/combat_simulation.hpp"
#include "ivhs_potreby_zig.h"

#include <cstdint>

int main()
{
    std::int32_t result = 0;
    if (ivhs_potreby_zig_abi_version() != 1u) return 1;
    if (ivhs_potreby_saturating_add_i32(1200, -200, &result) != 0u || result != 1000) return 2;
    if (ivhs_potreby_saturating_add_i32(INT32_MAX, 1, &result) != 2u || result != INT32_MAX) return 3;

    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) match.step({}, {});
    if (match.player_two().health != 920) return 4;
    return 0;
}
