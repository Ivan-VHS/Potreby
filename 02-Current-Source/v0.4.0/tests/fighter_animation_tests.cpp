#include "fighter_animation.hpp"
#include "procedural_combat.hpp"
#include <cstdlib>
#include <iostream>
#include <vector>
#include <stdexcept>
#include <string>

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
        constexpr std::size_t original_count=14, active_roster_count=29;
        const auto expanded=potreby::makePoseOnlyCatalog(active_roster_count,original_count);
        require(expanded.fighterCount()==active_roster_count,"expanded catalog must cover all named fighters");
        for(std::size_t i=0;i<original_count;++i)
            require(!expanded.hasClip(i,potreby::AnimationClip::ReadyPose),
                    "original fighters must retain the old renderer");
        for(std::size_t i=original_count;i<active_roster_count;++i){
            require(expanded.hasClip(i,potreby::AnimationClip::ReadyPose),
                    "each new fighter must receive its atlas pose");
            require(!expanded.hasClip(i,potreby::AnimationClip::Walk),
                    "one still is not a walk animation");
        }
        potreby::AnimationPlayer added;
        added.bind(expanded,original_count);
        require(added.play(potreby::AnimationClip::Walk)&&added.usingFallback()&&added.currentFrame()!=nullptr,
                "missing motion clips must fall back without dropping the new fighter pose");
        potreby::AnimationPlayer player;
        player.bind(catalog,0);
        require(player.play(potreby::AnimationClip::Walk),"missing clip must resolve to ready pose");
        require(player.usingFallback()&&player.shouldUseProceduralFallback(),"missing frames require fallback");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Attacking,potreby::CombatAction::Foot)
                ==potreby::AnimationClip::KickFoot,"foot attacks map to kick");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Attacking,potreby::CombatAction::Hand,7)
                ==potreby::AnimationClip::Combo07,"seven-link combo maps correctly");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Running, potreby::CombatAction::Hand)
                == potreby::AnimationClip::Run, "running must map to the run clip");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::JumpStarting, potreby::CombatAction::Guard)
                == potreby::AnimationClip::JumpStart, "jump start must map to its clip");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::JumpLanding, potreby::CombatAction::Guard)
                == potreby::AnimationClip::JumpLand, "jump landing must map to its clip");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Dashing, potreby::CombatAction::Guard)
                == potreby::AnimationClip::Dash, "dash must map to the dash clip");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Crouching, potreby::CombatAction::Guard)
                == potreby::AnimationClip::Guard, "crouch must use the safe guard-pose fallback");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Parrying, potreby::CombatAction::Guard)
                == potreby::AnimationClip::Guard, "parry must use the safe guard-pose fallback");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Falling, potreby::CombatAction::Guard)
                == potreby::AnimationClip::Fall, "falling must map to the fall clip");
        require(potreby::clipForCombatMotion(potreby::CombatMotion::Recovering, potreby::CombatAction::Guard)
                == potreby::AnimationClip::Reaction, "recovery must map to the reaction clip");

        auto authored_catalog = potreby::makePoseOnlyCatalog();
        std::vector<potreby::SpriteFrame> authored_idle;
        for (std::size_t frame = 0;
             frame < potreby::requiredFrameCount(potreby::AnimationClip::Idle);
             ++frame) {
            authored_idle.push_back(potreby::SpriteFrame{
                static_cast<int>(frame * 128U), 0, 128, 128, 4,
                7, static_cast<int>(frame * 128U), 128});
        }
        std::string authored_error;
        require(authored_catalog.defineClip(
                    0, potreby::AnimationClip::Idle, authored_idle, true,
                    &authored_error),
                "authored frame sequence must register with AnimationCatalog");
        require(authored_catalog.clipIsComplete(0, potreby::AnimationClip::Idle),
                "complete authored sequence must pass the clip contract");
        potreby::AnimationPlayer authored_player;
        authored_player.bind(authored_catalog, 0);
        require(authored_player.play(potreby::AnimationClip::Idle),
                "AnimationPlayer must accept the generated authored clip");
        require(authored_player.productionReady(),
                "registered authored clip must be production-ready");
        require(authored_player.currentFrame() != nullptr &&
                    authored_player.currentFrame()->atlas_page == 7 &&
                    authored_player.currentFrame()->left_x == 0 &&
                    authored_player.currentFrame()->left_y == 128,
                "AnimationPlayer must preserve atlas-page and left-facing frame metadata");

        const potreby::SpriteFrame legacy_frame{};
        require(legacy_frame.atlas_page == 0 &&
                    legacy_frame.left_x == -1 &&
                    legacy_frame.left_y == -1,
                "legacy frames must retain page-zero and safe mirror defaults");


    }catch(const std::exception& error){
        std::cerr<<"[FAIL] "<<error.what()<<'\n';
        return EXIT_FAILURE;
    }
    std::cout<<"Potreby fighter animation tests passed.\n";
    return EXIT_SUCCESS;
}
