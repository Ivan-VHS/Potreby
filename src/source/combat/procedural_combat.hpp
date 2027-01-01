#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <iosfwd>

namespace potreby::combat {
inline constexpr std::size_t kCellCount = 8;
inline constexpr std::size_t kMaxStepsPerCell = 18;
inline constexpr std::uint32_t kSimulationHz = 60;
enum class Action : std::uint8_t { Hand = 0, Foot = 1, Guard = 2 };
enum class Combo : std::uint8_t { None = 0, CrushRift, SweepShift, IronCounter, ChainStorm, HighWall, SnapParry };
enum class Event : std::uint8_t { RoundStarted, CellStarted, MicroMoveStarted, AttackConnected, AttackBlocked, CounterConnected, CellFinished, RoundFinished };
struct FighterPlan { std::array<Action, kCellCount> cells{}; };
struct Config {
    std::uint32_t seed{0x50545242u};
    std::uint16_t starting_hp{100};
    std::uint16_t starting_hp_player_one{};
    std::uint16_t starting_hp_player_two{};
    std::uint8_t steps_per_cell{15}, min_cell_seconds{5}, max_cell_seconds{15};
    std::uint16_t arena_width{1280}, hurtbox_width{48}, hurtbox_height{64};
    std::uint16_t hand_reach{64}, foot_reach{84}, hand_damage{8}, foot_damage{11};
    std::uint16_t hand_startup_frames{4}, foot_startup_frames{8};
    std::uint16_t hand_active_frames{3}, foot_active_frames{4};
    std::uint16_t hand_recovery_frames{8}, foot_recovery_frames{12};
    std::uint16_t attacker_hitstop_frames{3}, defender_hitstop_frames{5};
    std::uint16_t backdash_frames{8}, backdash_speed{11};
    std::uint16_t jump_trigger_distance{140}, guard_backdash_distance{48}, hitbox_height{18};
};
struct CellSchedule {
    std::uint8_t duration_seconds{};
    std::uint16_t duration_frames{};
    std::uint8_t step_count{};
    std::array<std::uint16_t, kMaxStepsPerCell> step_start_frames{};
};
struct Aabb { double x{}, y{}, width{}, height{}; };
struct DamageOutcome { bool connected{}, blocked{}, unblockable{}; std::uint16_t damage{}, counter_damage{}, knockback{}; };
struct PlayerSnapshot {
    std::uint16_t hp{}; double x{}, y{};
    Action action{Action::Guard}; Combo combo{Combo::None};
    bool guarding{}, airborne{}; std::uint16_t hitstop_frames{};
    std::uint32_t successful_hits{};
};
struct Snapshot {
    std::uint64_t global_frame{}; std::uint8_t cell_index{}, micro_step{};
    bool active{}, finished{}; std::uint32_t checksum{};
    std::array<PlayerSnapshot, 2> players{};
};
struct CombatEvent {
    Event type{}; std::uint64_t frame{};
    std::uint8_t cell{}, micro_step{}, attacker{};
    std::uint16_t damage{}, counter_damage{}; Combo combo{Combo::None};
};
[[nodiscard]] bool action_valid(Action action) noexcept;
[[nodiscard]] Combo detect_combo(const FighterPlan& plan, std::size_t cell_index) noexcept;
[[nodiscard]] bool aabb_intersects(const Aabb& first, const Aabb& second) noexcept;
[[nodiscard]] DamageOutcome resolve_damage(Action attack, Combo attacker_combo, Combo defender_combo,
    bool guarding, std::uint32_t hit_index, const Config& config = {}) noexcept;
class CombatEngine {
public:
    explicit CombatEngine(Config config = {});
    [[nodiscard]] bool begin_round(const FighterPlan& player_one, const FighterPlan& player_two);
    void step_frame();
    [[nodiscard]] bool active() const noexcept { return active_; }
    [[nodiscard]] bool finished() const noexcept { return finished_; }
    [[nodiscard]] const Config& config() const noexcept { return config_; }
    [[nodiscard]] const std::array<CellSchedule, kCellCount>& schedule() const noexcept { return schedule_; }
    [[nodiscard]] const std::vector<CombatEvent>& events() const noexcept { return events_; }
    [[nodiscard]] Snapshot snapshot() const noexcept;
private:
    struct FighterState {
        std::uint16_t hp{}, hitstop{}, startup{}, active_left{}, recovery{}, backdash{};
        double x{}, jump_y{}, jump_vy{}, vx{};
        Action action{Action::Guard}; Combo combo{Combo::None};
        std::uint32_t hits{}; std::uint8_t last_jump_step{255};
        bool guarding{}, airborne{}, pending{};
    };
    [[nodiscard]] std::uint32_t random32() noexcept;
    void build_schedule(); void start_cell(); void start_micro_move();
    void move_fighters(); void resolve_attacks();
    [[nodiscard]] Aabb hurtbox(std::size_t player) const noexcept;
    [[nodiscard]] Aabb hitbox(std::size_t attacker) const noexcept;
    void emit(Event type, std::uint8_t attacker = 0, std::uint16_t damage = 0,
              std::uint16_t counter = 0, Combo combo = Combo::None);
    void update_checksum() noexcept;
    Config config_{}; FighterPlan plans_[2]{};
    std::array<std::array<Combo, kCellCount>, 2> combos_{};
    std::array<CellSchedule, kCellCount> schedule_{};
    std::array<FighterState, 2> fighters_{};
    std::vector<CombatEvent> events_{};
    std::uint32_t rng_{}, checksum_{2166136261u};
    std::uint64_t frame_{}; std::uint16_t frame_in_cell_{};
    std::uint8_t cell_{}, micro_step_{}; bool active_{}, finished_{};
};

// Writes the exact JSON event contract consumed by Ventu.PotrebyAudio.
[[nodiscard]] bool write_audio_request_json(const CombatEngine& engine, std::ostream& output,
    std::uint32_t sample_rate = 48000, std::uint16_t tail_milliseconds = 180);
} // namespace potreby::combat
