#include "match_series.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

ProceduralCombatConfig config()
{
    ProceduralCombatConfig value{};
    value.player_one = {"VAYN", 1000, 10000, 100, 7, 100};
    value.player_two = {"MORVA", 1000, 0, 0, 5, 100};
    value.arena_width = 1280;
    value.player_one_start_x = 400;
    value.player_two_start_x = 470;
    value.min_cell_seconds = 5;
    value.max_cell_seconds = 5;
    value.seed = 0x20261230u;
    return value;
}

ProceduralCombat::Plan all(CombatAction action)
{
    ProceduralCombat::Plan plan{};
    plan.fill(action);
    return plan;
}

void test_match_requires_a_round_plan()
{
    MatchSeries match;
    match.begin(config());
    require(match.phase() == MatchPhase::Planning,
            "A new match must open in the planning phase");
    require(match.current_round() == 1 && match.rounds_played() == 0,
            "The first plan belongs to round one");
    require(!match.match_finished(), "A new match must not be finished");
}

void test_round_winner_can_close_the_match_in_two_rounds()
{
    MatchSeries match;
    match.begin(config());
    const auto attack = all(CombatAction::Hand);

    match.start_round(attack, attack);
    match.step_ticks(120);
    require(match.phase() == MatchPhase::RoundResult,
            "A completed first round must require a new plan");
    require(match.rounds_played() == 1 && match.wins(0) == 1,
            "The first round winner must be recorded exactly once");

    match.prepare_next_round();
    require(match.phase() == MatchPhase::Planning &&
            match.current_round() == 2,
            "The second round must return to planning");
    match.start_round(attack, attack);
    match.step_ticks(120);

    require(match.match_finished() && match.winner() == 0,
            "The first player winning two rounds must close a best-of-three match");
    require(match.rounds_played() == 2 && match.wins(0) == 2,
            "A best-of-three match should stop as soon as a player reaches two wins");
}

void test_match_caps_at_three_rounds_and_can_draw()
{
    auto value = config();
    value.player_one.hand_damage = 68;
    value.player_two.hand_damage = 68;
    MatchSeries match;
    match.begin(value);
    const auto guard = all(CombatAction::Guard);

    for (int round = 0; round < 3; ++round) {
        if (round > 0) match.prepare_next_round();
        match.start_round(guard, guard);
        match.step_ticks(2400);
        if (round < 2) {
            require(match.phase() == MatchPhase::RoundResult,
                    "A tied round must not end the whole match early");
        }
    }

    require(match.match_finished() && match.is_draw(),
            "Three tied rounds must produce a match draw");
    require(match.rounds_played() == 3 &&
            match.wins(0) == 0 && match.wins(1) == 0,
            "A drawn three-round series must retain a zero-zero score");
}

void test_invalid_phase_transitions_are_rejected()
{
    MatchSeries match;
    bool rejected = false;
    try {
        match.start_round(all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::logic_error&) {
        rejected = true;
    }
    require(rejected, "Starting a round before begin must be rejected");

    match.begin(config());
    match.start_round(all(CombatAction::Guard), all(CombatAction::Guard));
    rejected = false;
    try {
        match.start_round(all(CombatAction::Guard), all(CombatAction::Guard));
    } catch (const std::logic_error&) {
        rejected = true;
    }
    require(rejected, "A second plan must not overwrite an active round");
}

} // namespace

int main()
{
    try {
        test_match_requires_a_round_plan();
        test_round_winner_can_close_the_match_in_two_rounds();
        test_match_caps_at_three_rounds_and_can_draw();
        test_invalid_phase_transitions_are_rejected();
    } catch (const std::exception& error) {
        std::cerr << "match series test failed: " << error.what() << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "All match series tests passed.\n";
    return EXIT_SUCCESS;
}
