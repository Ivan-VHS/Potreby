#include "match_series.hpp"

namespace potreby {

void MatchSeries::reset() noexcept
{
    rounds_played_ = 0;
    wins_[0] = wins_[1] = 0;
    remaining_health_[0] = remaining_health_[1] = 0;
    outcome_ = MatchOutcome::Ongoing;
}

MatchOutcome MatchSeries::complete_round(
    int round_winner, int player_one_remaining_health,
    int player_two_remaining_health) noexcept
{
    if (finished() || rounds_played_ >= kMaximumRounds ||
        round_winner < -1 || round_winner > 1 ||
        player_one_remaining_health < 0 || player_two_remaining_health < 0) {
        return outcome_;
    }

    ++rounds_played_;
    remaining_health_[0] += player_one_remaining_health;
    remaining_health_[1] += player_two_remaining_health;
    if (round_winner >= 0) ++wins_[round_winner];

    if (wins_[0] >= kWinsToTakeMatch) {
        outcome_ = MatchOutcome::PlayerOne;
    } else if (wins_[1] >= kWinsToTakeMatch) {
        outcome_ = MatchOutcome::PlayerTwo;
    } else if (rounds_played_ == kMaximumRounds) {
        if (wins_[0] > wins_[1]) {
            outcome_ = MatchOutcome::PlayerOne;
        } else if (wins_[1] > wins_[0]) {
            outcome_ = MatchOutcome::PlayerTwo;
        } else if (remaining_health_[0] > remaining_health_[1]) {
            outcome_ = MatchOutcome::PlayerOne;
        } else if (remaining_health_[1] > remaining_health_[0]) {
            outcome_ = MatchOutcome::PlayerTwo;
        } else {
            outcome_ = MatchOutcome::Draw;
        }
    }

    return outcome_;
}

bool MatchSeries::finished() const noexcept
{
    return outcome_ != MatchOutcome::Ongoing;
}

int MatchSeries::rounds_played() const noexcept { return rounds_played_; }

int MatchSeries::current_round() const noexcept
{
    return rounds_played_ < kMaximumRounds ? rounds_played_ + 1 : kMaximumRounds;
}

int MatchSeries::wins(int player) const noexcept
{
    return player >= 0 && player < 2 ? wins_[player] : 0;
}

int MatchSeries::remaining_health_total(int player) const noexcept
{
    return player >= 0 && player < 2 ? remaining_health_[player] : 0;
}

MatchOutcome MatchSeries::outcome() const noexcept { return outcome_; }

} // namespace potreby
