#include "match_series.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using potreby::MatchOutcome;
using potreby::MatchSeries;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_two_rounds_win_early()
{
    MatchSeries series;
    require(series.current_round() == 1, "a new series starts at round one");
    require(series.complete_round(0, 840, 650) == MatchOutcome::Ongoing,
            "one round win does not finish a best-of-three");
    require(series.current_round() == 2, "the second round follows the first");
    require(series.complete_round(0, 760, 540) == MatchOutcome::PlayerOne,
            "two round wins finish the series early");
    require(series.rounds_played() == 2, "the third round is not required");
    require(series.complete_round(1, 0, 900) == MatchOutcome::PlayerOne,
            "a finished series rejects later results");
    require(series.rounds_played() == 2, "rejected results do not mutate the series");
}

void test_third_round_decides_the_winner()
{
    MatchSeries series;
    (void)series.complete_round(0, 700, 500);
    (void)series.complete_round(1, 450, 700);
    require(series.complete_round(1, 300, 800) == MatchOutcome::PlayerTwo,
            "the third round completes a one-to-two score");
    require(series.rounds_played() == 3, "a series has at most three rounds");
}

void test_health_is_the_last_tie_breaker()
{
    MatchSeries series;
    (void)series.complete_round(-1, 800, 800);
    (void)series.complete_round(0, 650, 500);
    require(series.complete_round(1, 300, 250) == MatchOutcome::PlayerOne,
            "equal round wins are resolved by total remaining health");
}

void test_equal_score_and_health_is_a_match_draw()
{
    MatchSeries series;
    (void)series.complete_round(-1, 700, 700);
    (void)series.complete_round(0, 600, 500);
    require(series.complete_round(1, 500, 600) == MatchOutcome::Draw,
            "identical series totals remain a draw");
}

void test_invalid_round_result_is_ignored()
{
    MatchSeries series;
    require(series.complete_round(2, 100, 100) == MatchOutcome::Ongoing,
            "unknown winner values are rejected");
    require(series.complete_round(0, -1, 100) == MatchOutcome::Ongoing,
            "negative health values are rejected");
    require(series.rounds_played() == 0, "invalid input leaves the state untouched");
}

} // namespace

int main()
{
    try {
        test_two_rounds_win_early();
        test_third_round_decides_the_winner();
        test_health_is_the_last_tie_breaker();
        test_equal_score_and_health_is_a_match_draw();
        test_invalid_round_result_is_ignored();
        std::cout << "match-series: all checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "match-series: " << error.what() << '\n';
        return 1;
    }
}
