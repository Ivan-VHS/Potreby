#include "fighter_animation.hpp"
#include "procedural_combat.hpp"
#include <cstdlib>
#include <iostream>
#include <vector>
#include <stdexcept>

namespace {
void require(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
}
int main(){
    try{
        const auto catalog=potreby::makePoseOnlyCatalog();
        require(catalog.fighterCount()==15,"catalog must contain fifteen source slots");
        for(std::size_t i=0;i<15;++i){
            require(catalog.hasClip(i,potreby::AnimationClip::ReadyPose),"ready pose missing");
            require(!catalog.hasClip(i,potreby::AnimationClip::Walk),"single pose is not a walk cycle");
        }
        const auto last=potreby::poseFrameForSlot(14);
        require(last.x==512&&last.y==256,"slot fifteen must map to final 128px cell");
        potreby::AnimationPlayer player;
        player.bind(catalog,0);
        require(player.play(potreby::AnimationClip::Walk),"missing clip must resolve to ready pose");
        require(player.usingFallback()&&player.shouldUseProceduralFallback(),"missing frames require fallback");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Attacking,potreby::CombatAction::Foot)
                ==potreby::AnimationClip::KickFoot,"foot attacks map to kick");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Attacking,potreby::CombatAction::Hand,7)
                ==potreby::AnimationClip::Combo07,"seven-link combo maps correctly");
        potreby::ProceduralAnimationMixer mixer;
        potreby::ProceduralPoseInput poseInput{};
        poseInput.motion=potreby::CombatMotion::Idle;
        poseInput.action=potreby::CombatAction::Hand;
        mixer.update(poseInput,1);
        const float idleHand=mixer.pose().front_hand.x;
        poseInput.motion=potreby::CombatMotion::Attacking;
        poseInput.attack_elapsed_ticks=6;
        poseInput.attack_startup_ticks=6;
        poseInput.attack_active_ticks=4;
        poseInput.attack_recovery_ticks=18;
        poseInput.combo_length=4;
        mixer.update(poseInput,1);
        const float transitionHand=mixer.pose().front_hand.x;
        mixer.update(poseInput,12);
        const float attackHand=mixer.pose().front_hand.x;
        require(transitionHand>idleHand,"attack overlay should begin blending on the first simulation tick");
        require(attackHand>transitionHand,"attack pose should converge toward its authored extension");
        poseInput.motion=potreby::CombatMotion::Guarding;
        mixer.update(poseInput,30);
        require(mixer.pose().front_hand.y<-90.0F,"guard pose should blend both hands into a high cover");
    }catch(const std::exception& error){
        std::cerr<<"[FAIL] "<<error.what()<<'\n';
        return EXIT_FAILURE;
    }
    std::cout<<"Potreby fighter animation tests passed.\n";
    return EXIT_SUCCESS;
}
