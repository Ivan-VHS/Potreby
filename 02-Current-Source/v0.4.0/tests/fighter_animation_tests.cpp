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
        auto blendCatalog=potreby::makePoseOnlyCatalog();
        std::vector<potreby::SpriteFrame> idleFrames,walkFrames;
        for(int i=0;i<6;++i)idleFrames.push_back({(i%5)*128,(i/5)*128,128,128,1});
        for(int i=0;i<8;++i)walkFrames.push_back({(i%5)*128,(i/5)*128,128,128,1});
        require(blendCatalog.defineClip(0,potreby::AnimationClip::Idle,idleFrames,true),
                "idle blend source clip must be accepted");
        require(blendCatalog.defineClip(0,potreby::AnimationClip::Walk,walkFrames,true),
                "walk blend target clip must be accepted");
        potreby::AnimationPlayer blended;
        blended.bind(blendCatalog,0);
        require(blended.play(potreby::AnimationClip::Idle),"idle clip must start");
        blended.advance(8);
        require(blended.play(potreby::AnimationClip::Walk),"walk clip must start");
        require(blended.transitioning()&&blended.previousFrame()!=nullptr,
                "clip change must retain the outgoing pose");
        blended.advance(4);
        require(blended.transitionProgress()>0.45f&&blended.transitionProgress()<0.55f,
                "eight tick blend must expose its midpoint");
        blended.advance(4);
        require(!blended.transitioning()&&blended.transitionProgress()==1.0f,
                "clip blend must finish after eight ticks");

    }catch(const std::exception& error){
        std::cerr<<"[FAIL] "<<error.what()<<'\n';
        return EXIT_FAILURE;
    }
    std::cout<<"Potreby fighter animation tests passed.\n";
    return EXIT_SUCCESS;
}
