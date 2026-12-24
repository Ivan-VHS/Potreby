#include "potreby/combat_simulation.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void test_attack_deals_damage() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) match.step({}, {});
    require(match.player_two().health == 920, "A successful attack should deal 80 damage");
    require(match.player_two().state == potreby::FighterState::Hitstun,
            "A hit target should enter hitstun");
}

void test_block_prevents_health_damage() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    potreby::InputFrame block{};
    block.block = true;
    match.step(attack, block);
    for (int frame = 0; frame < 6; ++frame) match.step({}, block);
    require(match.player_two().health == 1000, "Blocking should prevent health damage");
    require(match.player_two().state == potreby::FighterState::Blockstun,
            "A blocked target should enter blockstun");
}

void test_hitbox_solver_rejects_out_of_range_and_vertical_miss() {
    potreby::CombatSimulation far_match({"A", 100, 1000}, {"B", 800, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    far_match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) far_match.step({}, {});
    require(far_match.player_two().health == 1000, "An out-of-range attack should miss");

    potreby::MoveSpec high_attack{};
    high_attack.hitbox.vertical_offset = 300;
    high_attack.hitbox.height = 20;
    potreby::CombatSimulation vertical_match(
        {"A", 400, 1000}, {"B", 540, 1000}, high_attack);
    vertical_match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) vertical_match.step({}, {});
    require(vertical_match.player_two().health == 1000,
            "A vertically separated hitbox should not contact the hurtbox");
}

void test_pushboxes_keep_fighters_separated() {
    potreby::CombatSimulation match({"A", 500, 1000}, {"B", 500, 1000});
    const auto one = match.player_one();
    const auto two = match.player_two();
    require((two.position - one.position) >= potreby::Position{60},
            "Pushbox solver should separate overlapping fighters");
}

void test_hitstop_freezes_fighter_states_for_exact_ticks() {
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000});
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 5; ++frame) match.step({}, {});
    require(match.hitstop_remaining() == 4, "A successful contact should start four hitstop ticks");
    const auto frozen_state = match.player_two().state;
    const auto frozen_health = match.player_two().health;
    for (int frame = 0; frame < 4; ++frame) match.step({}, {});
    require(match.hitstop_remaining() == 0, "Hitstop should end on the declared boundary");
    require(match.player_two().state == frozen_state && match.player_two().health == frozen_health,
            "Fighter state and health should not advance during hitstop");
}

void test_simultaneous_attacks_can_trade() {
    potreby::MoveSpec move{};
    move.damage = 100;
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000}, move);
    potreby::InputFrame attack{};
    attack.attack = true;
    for (int frame = 0; frame < 7; ++frame) match.step(attack, attack);
    require(match.player_one().health == 900 && match.player_two().health == 900,
            "Simultaneous active hitboxes should resolve as a trade");
}

void test_round_stops_after_knockout() {
    potreby::MoveSpec lethal_move{};
    lethal_move.damage = 1000;
    potreby::CombatSimulation match({"A", 400, 1000}, {"B", 540, 1000}, lethal_move);
    potreby::InputFrame attack{};
    attack.attack = true;
    match.step(attack, {});
    for (int frame = 0; frame < 6; ++frame) match.step({}, {});
    require(match.round_over(), "The round should end when a fighter is knocked out");
    const auto final_tick = match.current_frame();
    match.step({}, {});
    require(match.current_frame() == final_tick, "A finished round should not advance");
}

void test_moveset_validator_reports_duplicate_ids_and_invalid_data() {
    potreby::Moveset moveset{};
    moveset.moves = {{"jab", {}}, {"jab", {.startup_frames = 0}}};
    const auto errors = potreby::validate_moveset(moveset);
    require(errors.size() >= 2, "Moveset validator should report duplicate IDs and invalid timing");
}

} // namespace

int main() {
    try {
        test_attack_deals_damage();
        test_block_prevents_health_damage();
        test_hitbox_solver_rejects_out_of_range_and_vertical_miss();
        test_pushboxes_keep_fighters_separated();
        test_hitstop_freezes_fighter_states_for_exact_ticks();
        test_simultaneous_attacks_can_trade();
        test_round_stops_after_knockout();
        test_moveset_validator_reports_duplicate_ids_and_invalid_data();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return 1;
    }
    std::cout << "All Potreby combat tests passed.\n";
    return 0;
}
