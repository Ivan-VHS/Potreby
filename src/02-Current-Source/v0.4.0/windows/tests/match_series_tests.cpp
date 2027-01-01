#include "match_series.hpp"

#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

void test_two_wins_finish_early()
{
    potreby::MatchSeries series;
    series.completeRound(0);
    require(!series.finished(), "one round cannot finish a best-of-three series");
    require(series.roundNumber() == 2, "round two should follow round one");
    series.completeRound(0);
    require(series.finished() && series.winner() == 0, "two wins decide the series");
    require(series.roundsPlayed() == 2, "series should stop after two wins");
}

void test_third_round_decides_one_one_score()
{
    potreby::MatchSeries series;
    series.completeRound(0);
    series.completeRound(1);
    require(!series.finished(), "one-one score requires the deciding round");
    require(series.roundNumber() == 3, "third round should be next");
    series.completeRound(1);
    require(series.finished() && series.winner() == 1, "third round decides the winner");
    require(series.roundsPlayed() == 3, "series has three rounds");
}

void test_draw_consumes_round_without_awarding_a_win()
{
    potreby::MatchSeries series;
    series.completeRound(-1);
    require(series.wins(0) == 0 && series.wins(1) == 0, "draw awards no point");
    series.completeRound(0);
    series.completeRound(1);
    require(series.finished() && series.winner() == -1,
            "one win each and one draw finishes as a draw");
}

void test_completed_series_is_immutable_until_reset()
{
    potreby::MatchSeries series;
    series.completeRound(1);
    series.completeRound(1);
    series.completeRound(0);
    require(series.winner() == 1, "first two wins decide the series");
    require(series.roundsPlayed() == 2, "later completion cannot add a round");
    series.reset();
    require(!series.finished() && series.wins(0) == 0 && series.wins(1) == 0,
            "reset restores a clean series");
    require(series.roundNumber() == 1, "reset returns to round one");
}
}

int main()
{
    try {
        test_two_wins_finish_early();
        test_third_round_decides_one_one_score();
        test_draw_consumes_round_without_awarding_a_win();
        test_completed_series_is_immutable_until_reset();
        std::cout << "Potreby match-series tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Potreby match-series test failure: " << error.what() << '\n';
        return 1;
    }
}
