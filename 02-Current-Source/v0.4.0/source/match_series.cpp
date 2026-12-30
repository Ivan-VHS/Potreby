#include "match_series.hpp"

#include <stdexcept>

namespace potreby {

void MatchSeries::begin(const ProceduralCombatConfig& config)
{
    config_ = config;
    match_seed_ = config.seed == 0 ? 0x50545242u : config.seed;
    wins_.fill(0);
    rounds_played_ = 0;
    last_round_winner_ = -1;
    match_winner_ = -1;
    phase_ = MatchPhase::Planning;
    initialized_ = true;
}

void MatchSeries::start_round(const ProceduralCombat::Plan& player_one_plan,
                              const ProceduralCombat::Plan& player_two_plan)
{
    if (!initialized_) {
        throw std::logic_error("A match must be initialized before starting a round");
    }
    if (phase_ != MatchPhase::Planning || rounds_played_ >= 3) {
        throw std::logic_error("The match is not accepting a round plan");
    }

    // Round seeds are stable and independent of presentation frame timing.
    config_.seed = match_seed_ +
        static_cast<std::uint32_t>(rounds_played_) * 0x9E3779B9u;
    combat_.start(config_, player_one_plan, player_two_plan);
    phase_ = MatchPhase::Fighting;
}

void MatchSeries::prepare_next_round()
{
    if (phase_ != MatchPhase::RoundResult || rounds_played_ >= 3) {
        throw std::logic_error("There is no next round to prepare");
    }
    phase_ = MatchPhase::Planning;
    last_round_winner_ = -1;
}

void MatchSeries::advance(double elapsed_seconds)
{
    if (phase_ != MatchPhase::Fighting) return;
    combat_.advance(elapsed_seconds);
    if (combat_.finished()) collect_round_result();
}

void MatchSeries::step_ticks(std::size_t ticks)
{
    if (phase_ != MatchPhase::Fighting) return;
    combat_.step_ticks(ticks);
    if (combat_.finished()) collect_round_result();
}

void MatchSeries::collect_round_result()
{
    if (phase_ != MatchPhase::Fighting || !combat_.finished()) return;

    last_round_winner_ = combat_.winner();
    ++rounds_played_;
    if (last_round_winner_ >= 0 && last_round_winner_ < 2) {
        ++wins_[static_cast<std::size_t>(last_round_winner_)];
    }

    if (wins_[0] >= 2) {
        match_winner_ = 0;
        phase_ = MatchPhase::MatchResult;
    } else if (wins_[1] >= 2) {
        match_winner_ = 1;
        phase_ = MatchPhase::MatchResult;
    } else if (rounds_played_ >= 3) {
        match_winner_ = wins_[0] == wins_[1]
            ? -1 : (wins_[0] > wins_[1] ? 0 : 1);
        phase_ = MatchPhase::MatchResult;
    } else {
        phase_ = MatchPhase::RoundResult;
    }
}

MatchPhase MatchSeries::phase() const noexcept { return phase_; }

int MatchSeries::current_round() const noexcept
{
    if (phase_ == MatchPhase::Planning || phase_ == MatchPhase::Fighting)
        return rounds_played_ + 1;
    return rounds_played_;
}

int MatchSeries::rounds_played() const noexcept { return rounds_played_; }

int MatchSeries::wins(int player) const noexcept
{
    return player >= 0 && player < 2 ? wins_[static_cast<std::size_t>(player)] : 0;
}

int MatchSeries::last_round_winner() const noexcept { return last_round_winner_; }

int MatchSeries::winner() const noexcept
{
    return phase_ == MatchPhase::MatchResult ? match_winner_ : -1;
}

bool MatchSeries::match_finished() const noexcept
{
    return phase_ == MatchPhase::MatchResult;
}

bool MatchSeries::is_draw() const noexcept
{
    return match_finished() && match_winner_ < 0;
}

bool MatchSeries::round_active() const noexcept
{
    return phase_ == MatchPhase::Fighting && combat_.active();
}

const ProceduralCombat& MatchSeries::combat() const noexcept { return combat_; }
ProceduralCombat& MatchSeries::combat() noexcept { return combat_; }

} // namespace potreby
