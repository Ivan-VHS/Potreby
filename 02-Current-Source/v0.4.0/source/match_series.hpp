#pragma once

namespace potreby {

enum class MatchOutcome : int {
    Ongoing = -2,
    Draw = -1,
    PlayerOne = 0,
    PlayerTwo = 1
};

// A best-of-three series. Two round wins end the match early. If neither
// player reaches two wins after three rounds, cumulative remaining health
// is the deterministic tie-breaker.
class MatchSeries {
public:
    static constexpr int kMaximumRounds = 3;
    static constexpr int kWinsToTakeMatch = 2;

    void reset() noexcept;
    [[nodiscard]] MatchOutcome complete_round(
        int round_winner, int player_one_remaining_health,
        int player_two_remaining_health) noexcept;

    [[nodiscard]] bool finished() const noexcept;
    [[nodiscard]] int rounds_played() const noexcept;
    [[nodiscard]] int current_round() const noexcept;
    [[nodiscard]] int wins(int player) const noexcept;
    [[nodiscard]] int remaining_health_total(int player) const noexcept;
    [[nodiscard]] MatchOutcome outcome() const noexcept;

private:
    int rounds_played_ = 0;
    int wins_[2] = {0, 0};
    int remaining_health_[2] = {0, 0};
    MatchOutcome outcome_ = MatchOutcome::Ongoing;
};

} // namespace potreby
