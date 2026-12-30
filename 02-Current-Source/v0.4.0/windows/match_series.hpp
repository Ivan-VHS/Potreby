#pragma once
#include <algorithm>
#include <array>
#include <cstddef>

namespace potreby {

// Best-of-three. Draws consume a round but do not award a point.
class MatchSeries {
public:
    void reset() noexcept
    {
        wins_.fill(0);
        rounds_played_ = 0;
        winner_ = -1;
        finished_ = false;
    }

    void completeRound(int round_winner) noexcept
    {
        if (finished_ || rounds_played_ >= 3) return;
        if (round_winner == 0 || round_winner == 1)
            ++wins_[static_cast<std::size_t>(round_winner)];
        ++rounds_played_;

        if (wins_[0] >= 2) {
            winner_ = 0;
            finished_ = true;
        } else if (wins_[1] >= 2) {
            winner_ = 1;
            finished_ = true;
        } else if (rounds_played_ >= 3) {
            winner_ = wins_[0] == wins_[1] ? -1 : (wins_[0] > wins_[1] ? 0 : 1);
            finished_ = true;
        }
    }

    [[nodiscard]] bool finished() const noexcept { return finished_; }
    [[nodiscard]] int winner() const noexcept { return finished_ ? winner_ : -1; }
    [[nodiscard]] int roundNumber() const noexcept
    {
        return std::min(rounds_played_ + 1, 3);
    }
    [[nodiscard]] int roundsPlayed() const noexcept { return rounds_played_; }
    [[nodiscard]] int wins(int player) const noexcept
    {
        return player >= 0 && player < 2 ? wins_[static_cast<std::size_t>(player)] : 0;
    }

private:
    std::array<int, 2> wins_{};
    int rounds_played_ = 0;
    int winner_ = -1;
    bool finished_ = false;
};

} // namespace potreby
