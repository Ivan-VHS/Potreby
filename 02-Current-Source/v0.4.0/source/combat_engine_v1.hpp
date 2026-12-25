#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace potreby {

inline constexpr std::uint32_t kCombatEngineSchemaV1 = 1;
inline constexpr std::uint32_t kCombatEngineRateHz = 60;
inline constexpr std::size_t kInputHistorySize = 12;
inline constexpr std::size_t kMaxAiMoves = 64;
inline constexpr std::size_t kNoMove = std::numeric_limits<std::size_t>::max();

enum CombatButton : std::uint16_t {
    ButtonNone   = 0,
    ButtonLight  = 1u << 0,
    ButtonHeavy  = 1u << 1,
    ButtonSpecial= 1u << 2,
    ButtonGuard  = 1u << 3,
    ButtonParry  = 1u << 4,
    ButtonThrow  = 1u << 5,
    ButtonDash   = 1u << 6,
    ButtonUp     = 1u << 7,
    ButtonDown   = 1u << 8,
    ButtonLeft   = 1u << 9,
    ButtonRight  = 1u << 10,
    ButtonTech   = 1u << 11
};

[[nodiscard]] constexpr bool has_button(std::uint16_t buttons, CombatButton button) noexcept
{
    return (buttons & static_cast<std::uint16_t>(button)) != 0;
}

struct CombatInputFrame {
    std::uint16_t buttons = ButtonNone;
    std::int8_t horizontal = 0;
    std::int8_t vertical = 0;
};

enum class CombatPhase : std::uint8_t { Neutral, Startup, Active, Recovery };
enum class CombatState : std::uint8_t {
    Intro, Neutral, Startup, Active, Recovery, Guarding, Parrying,
    Hitstun, Blockstun, Airborne, Knockdown, Wakeup, GuardBreak, Defeated
};
enum class HitLevel : std::uint8_t { Mid, Low, Overhead, Throw };
enum class RoundState : std::uint8_t { Intro, Active, Finished };
enum class CombatEventType : std::uint8_t {
    RoundStarted, MoveStarted, MoveCancelled, Hit, Block, JustDefend, Parry,
    CounterHit, PunishCounter, ArmorAbsorbed, GuardBreak, Knockdown, TechRoll,
    Wakeup, WallBounce, GroundBounce, Clash, Trade, RoundFinished
};

struct CombatRect {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
};

struct HitboxFrame {
    std::uint16_t first_frame = 0;
    std::uint16_t last_frame = 0;
    CombatRect bounds{22, 58, 72, 54};
    HitLevel level = HitLevel::Mid;
};

struct MoveFrameData {
    std::uint16_t startup = 6;
    std::uint16_t active = 3;
    std::uint16_t recovery = 14;
    std::uint16_t cancel_first = 0;
    std::uint16_t cancel_last = 0;
    std::uint16_t hitstop = 4;
    std::uint16_t hitlag = 2;
    std::uint16_t hitstun = 18;
    std::uint16_t blockstun = 11;
    std::uint16_t knockdown_ticks = 0;
    std::uint16_t wakeup_ticks = 12;
    std::uint16_t invulnerable_first = 0;
    std::uint16_t invulnerable_last = 0;
    std::uint16_t armor_first = 0;
    std::uint16_t armor_last = 0;
    std::uint8_t armor_hits = 0;
    std::uint8_t juggle_cost = 1;
    std::uint8_t max_juggle = 3;
    std::uint16_t resource_cost = 0;
    std::int32_t damage = 70;
    std::int32_t chip_damage = 4;
    std::int32_t guard_damage = 12;
    std::int32_t pushback = 24;
    std::int32_t launch_x = 0;
    std::int32_t launch_y = 0;
    std::int32_t on_hit_advantage = 2;
    std::int32_t on_block_advantage = -2;
    std::int16_t priority = 0;
    bool unblockable = false;
    bool armor_break = false;
    bool hard_knockdown = false;
    bool wall_bounce = false;
    bool ground_bounce = false;
    std::vector<HitboxFrame> hitboxes;
};

struct MoveDefinition {
    std::string id;
    std::uint16_t command = ButtonLight;
    MoveFrameData frames{};
    std::int32_t min_range = 0;
    std::int32_t max_range = 180;
    std::uint16_t ai_weight = 100;
    std::uint16_t ai_cooldown = 0;
};

struct HurtboxDefinition {
    CombatRect bounds{-22, 0, 44, 136};
};

struct FighterDefinition {
    std::string name = "Fighter";
    std::int32_t max_health = 1000;
    std::int32_t max_guard = 100;
    std::int32_t movement_speed = 5;
    std::int32_t gravity = 2;
    std::int32_t weight = 100;
    std::int32_t start_x = 0;
    std::vector<HurtboxDefinition> hurtboxes{{}};
    std::vector<MoveDefinition> moves;
};

struct CombatEngineConfig {
    std::int32_t arena_width = 1280;
    std::uint32_t intro_ticks = 0;
    std::uint32_t round_ticks = 99u * kCombatEngineRateHz;
    std::uint32_t seed = 0x50545242u;
    std::uint16_t input_buffer_ticks = 6;
    std::uint8_t perfect_defend_window = 2;
    std::uint8_t parry_window = 3;
    std::uint8_t combo_scale_step_percent = 10;
    std::uint8_t combo_scale_floor_percent = 20;
    std::uint8_t max_juggle_hits = 5;
};

struct CombatEvent {
    std::uint64_t sequence = 0;
    std::uint32_t tick = 0;
    CombatEventType type = CombatEventType::MoveStarted;
    std::uint8_t actor = 0;
    std::uint8_t target = 0;
    std::int32_t damage = 0;
    std::string move_id;
};

struct CombatFighterSnapshot {
    std::int32_t health = 1000;
    std::int32_t guard = 100;
    CombatState state = CombatState::Neutral;
    std::int32_t recoverable_health = 0;
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t velocity_x = 0;
    std::int32_t velocity_y = 0;
    std::int32_t meter = 0;
    std::int32_t hitstun_ticks = 0;
    std::int32_t blockstun_ticks = 0;
    std::int32_t knockdown_ticks = 0;
    std::int32_t wakeup_ticks = 0;
    std::int32_t hitlag_ticks = 0;
    std::int32_t invulnerability_ticks = 0;
    std::int32_t parry_ticks = 0;
    std::int32_t guard_age = 1000;
    std::int32_t combo_hits = 0;
    std::int32_t juggle_hits = 0;
    std::int32_t armor_hits = 0;
    std::int32_t current_move = -1;
    std::int32_t move_frame = 0;
    std::int32_t previous_move = -1;
    std::int32_t previous_move_repeat = 0;
    std::int32_t facing = 1;
    std::int32_t state_ticks = 0;
    std::uint16_t previous_buttons = ButtonNone;
    std::uint16_t current_buttons = ButtonNone;
    std::array<std::uint16_t, kInputHistorySize> input_history{};
    std::array<std::uint8_t, kMaxAiMoves> move_cooldowns{};
    std::uint8_t history_cursor = 0;
    std::uint8_t history_count = 0;
    std::uint8_t tech_lockout = 0;
    bool guarding = false;
    bool crouching = false;
    bool has_hit_this_move = false;
    bool ground_bounce_pending = false;
};

struct CombatEngineSnapshot {
    std::uint32_t schema_version = kCombatEngineSchemaV1;
    std::uint32_t tick = 0;
    std::uint32_t timer_ticks = 0;
    std::uint32_t random_state = 0;
    std::uint32_t intro_remaining = 0;
    std::int32_t hitstop_ticks = 0;
    std::int32_t winner = -1;
    std::uint64_t event_sequence = 0;
    RoundState round_state = RoundState::Intro;
    std::array<CombatFighterSnapshot, 2> fighters{};
};

struct AiMoveCandidate {
    std::size_t move_index = 0;
    std::uint32_t weight = 0;
    std::int32_t min_range = 0;
    std::int32_t max_range = std::numeric_limits<std::int32_t>::max();
    std::uint16_t cooldown = 0;
};

[[nodiscard]] std::vector<std::string> validate_move(const MoveDefinition& move);
[[nodiscard]] std::vector<std::string> validate_moveset(const std::vector<MoveDefinition>& moves);
[[nodiscard]] CombatPhase phase_for_frame(const MoveFrameData& frames,
                                           std::uint32_t local_frame) noexcept;
[[nodiscard]] std::int32_t combo_scaled_damage(std::int32_t damage, std::uint32_t combo_hits,
                                                const CombatEngineConfig& config) noexcept;
[[nodiscard]] bool overlaps(const CombatRect& first, const CombatRect& second) noexcept;
[[nodiscard]] std::size_t choose_weighted_move(std::uint32_t& random_state,
                                                const std::vector<AiMoveCandidate>& candidates,
                                                std::int32_t distance,
                                                std::size_t previous_move,
                                                std::uint32_t previous_repeat) noexcept;

class CombatEngineV1 {
public:
    void start(const CombatEngineConfig& config,
               const FighterDefinition& player_one,
               const FighterDefinition& player_two);

    void step(const CombatInputFrame& player_one, const CombatInputFrame& player_two);
    void step_ticks(std::uint32_t ticks);

    [[nodiscard]] bool active() const noexcept;
    [[nodiscard]] bool finished() const noexcept;
    [[nodiscard]] std::uint32_t tick() const noexcept;
    [[nodiscard]] std::uint32_t timer_ticks() const noexcept;
    [[nodiscard]] std::int32_t hitstop_ticks() const noexcept;
    [[nodiscard]] std::int32_t winner() const noexcept;
    [[nodiscard]] RoundState round_state() const noexcept;
    [[nodiscard]] const CombatFighterSnapshot& fighter(std::size_t index) const;
    [[nodiscard]] const std::vector<CombatEvent>& events() const noexcept;
    [[nodiscard]] std::size_t choose_ai_move(std::size_t fighter_index) noexcept;
    [[nodiscard]] CombatEngineSnapshot save_state() const noexcept;
    void load_state(const CombatEngineSnapshot& snapshot);
    [[nodiscard]] std::uint64_t state_hash() const noexcept;

private:
    CombatEngineConfig config_{};
    std::array<FighterDefinition, 2> definitions_{};
    std::array<CombatFighterSnapshot, 2> fighters_{};
    std::vector<CombatEvent> events_;
    std::uint32_t tick_ = 0;
    std::uint32_t timer_ticks_ = 0;
    std::uint32_t random_state_ = 0;
    std::uint32_t intro_remaining_ = 0;
    std::int32_t hitstop_ticks_ = 0;
    std::int32_t winner_ = -1;
    std::uint64_t event_sequence_ = 0;
    RoundState round_state_ = RoundState::Finished;

    void emit(CombatEventType type, std::size_t actor, std::size_t target,
              std::int32_t damage, const std::string& move_id);
    void push_input(CombatFighterSnapshot& fighter, const CombatInputFrame& input) noexcept;
    [[nodiscard]] bool has_buffered_command(const CombatFighterSnapshot& fighter,
                                            std::uint16_t command) const noexcept;
    [[nodiscard]] std::size_t matching_move(std::size_t fighter_index) const noexcept;
    [[nodiscard]] bool start_move(std::size_t fighter_index, std::size_t move_index,
                                  bool cancelled);
    void update_fighter(std::size_t fighter_index, const CombatInputFrame& input);
    void resolve_contacts();
    void apply_contact(std::size_t attacker_index, std::size_t defender_index,
                       const MoveDefinition& move, const HitboxFrame& hitbox);
    void advance_physics(std::size_t fighter_index,
                         CombatFighterSnapshot& fighter,
                         const FighterDefinition& definition);
    void resolve_pushboxes() noexcept;
    void update_facing() noexcept;
    void finish_round() noexcept;
    [[nodiscard]] CombatRect world_hitbox(std::size_t fighter_index,
                                          const HitboxFrame& hitbox) const noexcept;
    [[nodiscard]] CombatRect world_hurtbox(std::size_t fighter_index,
                                           const HurtboxDefinition& hurtbox) const noexcept;
};

} // namespace potreby
