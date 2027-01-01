#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace potreby::combat {

using Frame = std::uint64_t;
inline constexpr std::uint32_t kSimulationRateHz = 60U;
inline constexpr std::int32_t kOneQ8 = 256;
inline constexpr std::uint8_t kAllBodySegments = 0x3fU;

enum class BodySegment : std::uint8_t {
    Head, Torso, LeftArm, RightArm, LeftLeg, RightLeg
};

enum class FramePhase : std::uint8_t {
    Idle, Startup, Active, Recovery
};

enum class Action : std::uint8_t {
    Neutral, MoveLeft, MoveRight, Guard, LightAttack, HeavyAttack
};

enum class EventType : std::uint8_t {
    MoveStarted, MoveCancelled, Hit, Blocked, JustGuard,
    HitStopStarted, LaunchStarted, LaunchApex, Knockout
};

struct Box {
    std::int32_t x_q8{};
    std::int32_t y_q8{};
    std::int32_t width_q8{};
    std::int32_t height_q8{};
};

struct SegmentBox {
    BodySegment segment{BodySegment::Torso};
    Box bounds{};
};

struct HurtboxSet {
    std::array<SegmentBox, 6> segments{};
    std::uint8_t count{};

    [[nodiscard]] static HurtboxSet standard() noexcept;
};

struct FrameData {
    std::uint16_t startup_frames{4};
    std::uint16_t active_frames{2};
    std::uint16_t recovery_frames{10};
    std::uint16_t cancel_window_frames{3};
    std::uint16_t hitstun_frames{12};
    std::uint16_t blockstun_frames{7};
    std::uint16_t hitstop_on_hit{5};
    std::uint16_t hitstop_on_block{3};
    std::uint16_t maximum_hits{1};
    std::int32_t damage{80};
    std::int32_t guard_damage{12};
    std::int32_t pushback_q8{45 * kOneQ8};
};

struct HitFrame {
    std::uint16_t active_frame{1};
    Box hitbox{};
    std::uint8_t target_mask{kAllBodySegments};
    std::uint16_t damage_scale_q8{kOneQ8};
};

struct FrameModifiers {
    std::uint16_t speed_scale_q8{kOneQ8};
    std::uint16_t hitstop_scale_q8{kOneQ8};
    std::uint16_t launch_scale_q8{kOneQ8};
    std::uint16_t hurtbox_scale_q8{kOneQ8};
    std::uint16_t cancel_extension_frames{};
    bool reverse_direction{};
};

struct FrameSubroutine {
    std::uint16_t first_frame{1};
    std::uint16_t last_frame{1};
    FrameModifiers modifiers{};
};

struct LaunchVector {
    std::int32_t horizontal_q8{};
    std::int32_t vertical_q8{};
    std::int32_t gravity_q8{16 * kOneQ8};
};

struct MoveDefinition {
    std::string_view id;
    FrameData frames{};
    std::array<HitFrame, 8> hit_frames{};
    std::uint8_t hit_frame_count{};
    std::array<FrameSubroutine, 8> subroutines{};
    std::uint8_t subroutine_count{};
    LaunchVector launch{};
};

[[nodiscard]] MoveDefinition make_light_move() noexcept;
[[nodiscard]] MoveDefinition make_heavy_move() noexcept;
[[nodiscard]] bool validate_move(const MoveDefinition& move) noexcept;
[[nodiscard]] Box adapt_legacy_hitbox(std::int32_t x, std::int32_t y,
                                      std::int32_t width, std::int32_t height) noexcept;

struct FighterConfig {
    std::uint32_t id{1U};
    std::int32_t maximum_health{1000};
    std::int32_t start_x_q8{200 * kOneQ8};
    std::int32_t start_y_q8{};
    HurtboxSet hurtboxes{HurtboxSet::standard()};
};

struct FighterView {
    std::uint32_t id{};
    std::int32_t health{};
    std::int32_t x_q8{};
    std::int32_t y_q8{};
    std::int32_t velocity_x_q8{};
    std::int32_t velocity_y_q8{};
    std::int8_t facing{1};
    FramePhase phase{FramePhase::Idle};
    std::uint16_t move_frame{};
    std::uint16_t hitstun_remaining{};
    bool guarding{};
    bool launched{};
    std::uint16_t style_points{};
    std::uint16_t hype_multiplier_q8{kOneQ8};
};

struct CombatEvent {
    EventType type{EventType::MoveStarted};
    Frame frame{};
    std::uint32_t sequence{};
    std::uint32_t source_fighter{};
    std::uint32_t target_fighter{};
    BodySegment segment{BodySegment::Torso};
    std::int32_t position_x_q8{};
    std::int32_t position_y_q8{};
    std::int32_t magnitude{};
    std::uint16_t hitstop_frames{};
    std::uint16_t cue_id{};
    std::string_view cue{};
};

struct ReplayStamp {
    Frame frame{};
    std::uint64_t state_hash{};
    std::string_view build_commit{"unknown"};
};

class FrameSequencer final {
public:
    [[nodiscard]] bool start(const MoveDefinition& move) noexcept;
    void advance() noexcept;
    void reset() noexcept;
    [[nodiscard]] bool cancel_window_open() const noexcept;
    [[nodiscard]] bool active_frame(std::uint16_t one_based_active_frame) const noexcept;
    [[nodiscard]] FramePhase phase() const noexcept;
    [[nodiscard]] std::uint16_t move_frame() const noexcept;
    [[nodiscard]] std::uint16_t active_frame_index() const noexcept;
    [[nodiscard]] const MoveDefinition* move() const noexcept;

private:
    MoveDefinition move_{};
    FramePhase phase_{FramePhase::Idle};
    std::uint16_t frame_{};
};

class StyleMeter final {
public:
    void register_hit(std::uint16_t damage, bool clean_cancel) noexcept;
    void register_whiff() noexcept;
    void register_just_guard() noexcept;
    [[nodiscard]] std::uint16_t points() const noexcept;
    [[nodiscard]] std::uint16_t multiplier_q8() const noexcept;
private:
    std::uint16_t points_{};
};

struct ComboSuggestion {
    Action action{Action::Neutral};
    std::int32_t score{};
};

class HeuristicComboSynthesizer final {
public:
    [[nodiscard]] static ComboSuggestion suggest(std::int32_t distance_q8,
                                                 std::uint16_t style_points,
                                                 bool hit_confirmed,
                                                 bool cancel_window_open) noexcept;
};

class AIComboDirector final {
public:
    [[nodiscard]] static Action choose(const FighterView& self,
                                       const FighterView& opponent) noexcept;
};

struct FrameTuningDecision {
    std::uint16_t visual_quality_q8{kOneQ8};
    std::uint8_t particle_budget_percent{100U};
    bool defer_background_effects{};
    bool frame_budget_exceeded{};
};

class AdaptiveFrameTuningEngine final {
public:
    [[nodiscard]] FrameTuningDecision observe(std::uint32_t frame_cost_us,
                                               std::uint32_t frame_budget_us) noexcept;
    void reset() noexcept;
    [[nodiscard]] static constexpr std::uint32_t authoritative_tick_rate_hz() noexcept {
        return kSimulationRateHz;
    }
private:
    std::uint64_t smoothed_cost_q8_{};
    std::uint8_t overload_streak_{};
    std::uint8_t recovery_streak_{};
    FrameTuningDecision decision_{};
};

class CombatTimeline final {
public:
    void clear() noexcept;
    [[nodiscard]] bool append(const CombatEvent& event);
    [[nodiscard]] std::span<const CombatEvent> events() const noexcept;
    [[nodiscard]] Frame last_frame() const noexcept;
private:
    std::vector<CombatEvent> events_;
    Frame last_frame_{};
};

struct RuntimeConfig {
    std::uint32_t tick_rate_hz{kSimulationRateHz};
    std::int32_t arena_width_q8{1000 * kOneQ8};
    std::int32_t gravity_q8{16 * kOneQ8};
    std::uint16_t just_guard_window_frames{2};
    std::uint32_t event_limit{65536U};
};

class CombatRuntime final {
public:
    CombatRuntime(FighterConfig player_one = {},
                  FighterConfig player_two = FighterConfig{2U, 1000,
                      800 * kOneQ8, 0, HurtboxSet::standard()},
                  RuntimeConfig config = {},
                  MoveDefinition light = make_light_move(),
                  MoveDefinition heavy = make_heavy_move());

    void step(Action player_one_action, Action player_two_action);
    [[nodiscard]] FighterView player_one() const noexcept;
    [[nodiscard]] FighterView player_two() const noexcept;
    [[nodiscard]] Frame frame() const noexcept;
    [[nodiscard]] std::uint16_t hitstop_remaining() const noexcept;
    [[nodiscard]] std::uint64_t state_hash() const noexcept;
    [[nodiscard]] std::span<const CombatEvent> last_events() const noexcept;
    [[nodiscard]] const CombatTimeline& timeline() const noexcept;
    [[nodiscard]] bool event_overflowed() const noexcept;

private:
    struct FighterRuntime {
        FighterConfig config{};
        std::int32_t health{};
        std::int32_t x_q8{};
        std::int32_t y_q8{};
        std::int32_t velocity_x_q8{};
        std::int32_t velocity_y_q8{};
        std::int8_t facing{1};
        std::uint16_t hitstun_remaining{};
        std::uint16_t blockstun_remaining{};
        std::uint16_t guard_age{};
        std::uint16_t hits_this_move{};
        std::uint16_t hurtbox_scale_q8{kOneQ8};
        bool guarding{};
        bool launched{};
        bool hit_confirmed{};
        bool apex_reported{};
        FrameSequencer sequencer{};
        StyleMeter style{};
    };

    RuntimeConfig config_{};
    MoveDefinition light_{};
    MoveDefinition heavy_{};
    FighterRuntime player_one_{};
    FighterRuntime player_two_{};
    Frame frame_{};
    std::uint16_t hitstop_remaining_{};
    std::uint32_t event_sequence_{};
    bool event_overflowed_{};
    CombatTimeline timeline_{};
    std::vector<CombatEvent> last_events_;

    void update_fighter(FighterRuntime& fighter, Action action);
    void update_physics(FighterRuntime& fighter);
    void update_facing() noexcept;
    void resolve_contacts();
    void apply_contact(FighterRuntime& attacker, FighterRuntime& defender,
                       const HitFrame& hit_frame, BodySegment segment,
                       bool blocked, bool just_guard,
                       const FrameModifiers& modifiers);
    [[nodiscard]] FrameModifiers active_modifiers(const FighterRuntime& fighter) const noexcept;
    [[nodiscard]] bool overlaps_hitbox(const FighterRuntime& attacker,
                                       const FighterRuntime& defender,
                                       const HitFrame& hit_frame,
                                       const FrameModifiers& modifiers,
                                       BodySegment& segment) const noexcept;
    [[nodiscard]] FighterView view(const FighterRuntime& fighter) const noexcept;
    void emit(CombatEvent event);
};

[[nodiscard]] std::string dump_replay(const ReplayStamp& stamp,
                                      std::span<const CombatEvent> events);

} // namespace potreby::combat
