#include "procedural_combat_authoring.hpp"
#include "procedural_sprite.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace potreby;

void require(bool condition, const std::string& message)
{
    if (!condition) throw std::runtime_error(message);
}

int count(const ProceduralCombat::Plan& plan, CombatAction action)
{
    return static_cast<int>(std::count(plan.begin(), plan.end(), action));
}

void test_hitbox_profiles_are_specific_and_stable()
{
    const auto hand = combat_hitbox_profile(CombatAction::Hand);
    const auto foot = combat_hitbox_profile(CombatAction::Foot);
    const auto guard = combat_hitbox_profile(CombatAction::Guard);
    require(hand.forward_offset == 22 && hand.reach == 88 &&
            hand.bottom_offset == 68 && hand.top_offset == 122 &&
            hand.startup_ticks == 6 && hand.active_ticks == 4,
            "Hand hitbox must preserve its existing active-frame dimensions");
    require(foot.forward_offset == 22 && foot.reach == 148 &&
            foot.bottom_offset == 6 && foot.top_offset == 62 &&
            foot.startup_ticks == 10 && foot.active_ticks == 5,
            "Foot hitbox must preserve its existing active-frame dimensions");
    require(guard.reach == 0 && guard.active_ticks == 0,
            "Guard must not accidentally create an attack hitbox");
}

void test_hitbox_orientation_and_hurtbox()
{
    const auto right = build_attack_hitbox(CombatAction::Hand, 100, 1, 12);
    const auto left = build_attack_hitbox(CombatAction::Hand, 100, -1, 12);
    const auto hurt = build_fighter_hurtbox(190, 12);
    require(right.left == 122 && right.right == 188 &&
            right.bottom == 80 && right.top == 134,
            "Right-facing hand hitbox must use authored offsets");
    require(left.left == 12 && left.right == 78,
            "Left-facing hitbox must mirror without changing reach");
    require(hurt.left == 166 && hurt.right == 214 &&
            hurt.bottom == 12 && hurt.top == 148,
            "Fighter hurtbox must be centered on the body anchor");
}

void test_overlap_and_swept_overlap()
{
    const CombatAabb attack{20, 40, 20, 60};
    const CombatAabb target{35, 55, 10, 50};
    const CombatAabb miss{45, 65, 10, 50};
    require(combat_aabb_overlaps(attack, target), "Touching volumes should connect");
    require(!combat_aabb_overlaps(attack, miss), "Separated volumes should not connect");
    const CombatAabb previous{0, 10, 20, 30};
    const CombatAabb current{40, 50, 20, 30};
    const CombatAabb middle{20, 25, 20, 30};
    require(!combat_aabb_overlaps(previous, middle) &&
            !combat_aabb_overlaps(current, middle),
            "Swept test fixture must be clear at both endpoints");
    require(combat_swept_aabb_overlaps(previous, current, middle),
            "Swept hitbox must catch a fast attack crossing a target between ticks");
}

void test_smart_randomizer_is_seed_deterministic_and_valid()
{
    CombatTacticalProfile profile{68, 54, 62, 75, 88};
    const auto first = SmartCombatRandomizer::build_round(profile, 100, 100, 2, 0x12345678u);
    const auto second = SmartCombatRandomizer::build_round(profile, 100, 100, 2, 0x12345678u);
    require(first.actions == second.actions && first.checksum == second.checksum,
            "Same tactical inputs and seed must reproduce an identical plan");
    require(first.checksum == SmartCombatRandomizer::plan_checksum(first.actions),
            "Plan checksum must be independently reproducible");
    require(count(first.actions, CombatAction::Hand) > 0 &&
            count(first.actions, CombatAction::Foot) > 0,
            "Generated plans must retain both attack ranges");
    for (std::size_t i = 2; i < first.actions.size(); ++i) {
        require(!(first.actions[i] == first.actions[i - 1] &&
                  first.actions[i] == first.actions[i - 2]),
                "Smart planner must avoid three identical actions in a row");
    }
}

void test_randomizer_reads_opponent_tendencies()
{
    CombatTacticalProfile profile{50, 50, 50, 45, 100};
    ProceduralCombat::Plan hand_heavy{};
    hand_heavy.fill(CombatAction::Hand);
    const auto blind = SmartCombatRandomizer::build_round(profile, 100, 100, 2, 0xabc123u);
    const auto adapted = SmartCombatRandomizer::build_round(
        profile, 100, 100, 2, 0xabc123u, &hand_heavy);
    require(count(adapted.actions, CombatAction::Guard) >=
            count(blind.actions, CombatAction::Guard),
            "A hand-heavy opponent read should not reduce guard counter weight");
    require(adapted.intent == "COUNTER_READ",
            "Adaptive plans must expose the reason selected by the planner");
}

void test_low_health_changes_tactical_weights()
{
    CombatTacticalProfile profile{75, 35, 50, 55, 80};
    const auto healthy = SmartCombatRandomizer::build_round(profile, 100, 100, 2, 0x414141u);
    const auto under_pressure = SmartCombatRandomizer::build_round(profile, 12, 100, 2, 0x414141u);
    require(count(under_pressure.actions, CombatAction::Guard) >=
            count(healthy.actions, CombatAction::Guard),
            "Low health should increase or preserve defensive choices");
    require(under_pressure.intent == "SURVIVE_AND_PUNISH",
            "Low-health tactical state should be explicit");
}

void test_invalid_randomizer_input_fails_closed()
{
    bool rejected = false;
    try {
        (void)SmartCombatRandomizer::build_round({101, 50, 50, 50, 50},
            100, 100, 1, 77u);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "Out-of-range tactical profiles must be rejected");
}

void test_animation_blending_is_continuous_and_motion_specific()
{
    ProceduralAnimationMixer mixer;
    mixer.reset(CombatMotion::Idle);
    mixer.advance(0.2);
    const float idle_hand_x = mixer.pose().joints[static_cast<std::size_t>(SpriteJoint::HandFront)].x;
    mixer.set_state(CombatMotion::Attacking, CombatAction::Hand, 10, 6, 4, 18);
    require(mixer.blend_weight() == 0.0f,
            "A new animation state must begin at zero transition weight");
    mixer.advance(0.06);
    const float midpoint_hand_x = mixer.pose().joints[static_cast<std::size_t>(SpriteJoint::HandFront)].x;
    require(mixer.blend_weight() > 0.0f && mixer.blend_weight() < 1.0f,
            "Animation mixer must expose an in-between blend weight");
    require(std::abs(midpoint_hand_x - idle_hand_x) < 80.0f,
            "Blended pose must not teleport to the destination pose");
    mixer.advance(0.1);
    const float attack_hand_x = mixer.pose().joints[static_cast<std::size_t>(SpriteJoint::HandFront)].x;
    require(mixer.blend_weight() == 1.0f && attack_hand_x > idle_hand_x + 15.0f,
            "Completed blend must reach the authored attack pose");

    mixer.set_state(CombatMotion::Guarding, CombatAction::Guard, -1, 0, 0, 0);
    mixer.advance(0.2);
    require(mixer.motion() == CombatMotion::Guarding,
            "Mixer must retain the active motion state");
    require(mixer.pose().joints[static_cast<std::size_t>(SpriteJoint::HandFront)].y > 90.0f,
            "Guard pose must raise the front hand instead of reusing idle pose");
}

void test_sprite_builder_generates_individual_draw_primitives()
{
    ProceduralAnimationMixer mixer;
    mixer.reset(CombatMotion::Idle);
    const auto idle = ProceduralSpriteBuilder::build(mixer.pose(), 0);
    mixer.set_state(CombatMotion::Attacking, CombatAction::Foot, 12, 10, 5, 24);
    mixer.advance(0.2);
    const auto kick = ProceduralSpriteBuilder::build(mixer.pose(), 3);
    require(idle.size() >= 16 && kick.size() >= 16,
            "Procedural sprite generation must emit a complete limb/body primitive set");
    require(idle.front().kind == SpritePrimitiveKind::Polygon &&
            idle.front().color == SpriteColorRole::Body,
            "Generated sprite must include a body silhouette");
    require(idle != kick,
            "Different pose and roster motif inputs must yield different drawing data");
}

} // namespace

int main()
{
    try {
        test_hitbox_profiles_are_specific_and_stable();
        test_hitbox_orientation_and_hurtbox();
        test_overlap_and_swept_overlap();
        test_smart_randomizer_is_seed_deterministic_and_valid();
        test_randomizer_reads_opponent_tendencies();
        test_low_health_changes_tactical_weights();
        test_invalid_randomizer_input_fails_closed();
        test_animation_blending_is_continuous_and_motion_specific();
        test_sprite_builder_generates_individual_draw_primitives();
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << error.what() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "All procedural system tests passed.\n";
    return EXIT_SUCCESS;
}
