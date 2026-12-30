#pragma once

#include "procedural_combat.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace potreby {

enum class MatchPhase : std::uint8_t {
    Planning,
    Fighting,
    RoundResult,
    MatchResult
};

// Best-of-three match lifecycle. Each round receives a newly locked pair of
// eight-cell plans; the underlying round simulation remains deterministic.
class MatchSeries {
public:
    void begin(const ProceduralCombatConfig& config);
    void start_round(const ProceduralCombat::Plan& player_one_plan,
                     const ProceduralCombat::Plan& player_two_plan);
    void prepare_next_round();
    void advance(double elapsed_seconds);
    void step_ticks(std::size_t ticks);

    [[nodiscard]] MatchPhase phase() const noexcept;
    [[nodiscard]] int current_round() const noexcept;
    [[nodiscard]] int rounds_played() const noexcept;
    [[nodiscard]] int wins(int player) const noexcept;
    [[nodiscard]] int last_round_winner() const noexcept;
    [[nodiscard]] int winner() const noexcept;
    [[nodiscard]] bool match_finished() const noexcept;
    [[nodiscard]] bool is_draw() const noexcept;
    [[nodiscard]] bool round_active() const noexcept;
    [[nodiscard]] const ProceduralCombat& combat() const noexcept;
    [[nodiscard]] ProceduralCombat& combat() noexcept;

private:
    ProceduralCombatConfig config_{};
    ProceduralCombat combat_{};
    std::array<int, 2> wins_{};
    MatchPhase phase_ = MatchPhase::Planning;
    int rounds_played_ = 0;
    int last_round_winner_ = -1;
    int match_winner_ = -1;
    std::uint32_t match_seed_ = 0;
    bool initialized_ = false;

    void collect_round_result();
};

} // namespace potreby
