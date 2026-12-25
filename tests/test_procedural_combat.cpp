#include "procedural_combat.hpp"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>
using namespace potreby::combat;
namespace {
void expect(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
FighterPlan plan(std::initializer_list<Action> actions) {
    FighterPlan result{}; std::size_t i = 0;
    for (const auto action : actions) if (i < kCellCount) result.cells[i++] = action;
    while (i < kCellCount) result.cells[i++] = Action::Guard;
    return result;
}
void test_ring_and_combo_matrix() {
    expect(detect_combo(plan({Action::Hand,Action::Hand,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Foot}),0)==Combo::CrushRift,"cell zero must read cell seven on the left");
    expect(detect_combo(plan({Action::Guard,Action::Foot,Action::Hand,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard}),1)==Combo::SweepShift,"GUARD-FOOT-HAND triggers Sweep Shift");
    expect(detect_combo(plan({Action::Guard,Action::Guard,Action::Foot,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard}),1)==Combo::IronCounter,"GUARD-GUARD-FOOT triggers Iron Counter");
    expect(detect_combo(plan({Action::Hand,Action::Hand,Action::Hand,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard}),1)==Combo::ChainStorm,"HAND-HAND-HAND triggers Chain Storm");
    expect(detect_combo(plan({Action::Foot,Action::Foot,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard}),1)==Combo::HighWall,"FOOT-FOOT-GUARD triggers High Wall");
    expect(detect_combo(plan({Action::Hand,Action::Guard,Action::Hand,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard}),1)==Combo::SnapParry,"HAND-GUARD-HAND triggers Snap Parry");
}
void test_seeded_schedule_and_bounds() {
    Config cfg{}; cfg.seed=0x12345678u; CombatEngine a(cfg),b(cfg);
    auto p1=plan({Action::Hand,Action::Foot,Action::Guard,Action::Hand,Action::Foot,Action::Guard,Action::Hand,Action::Foot});
    auto p2=plan({Action::Guard,Action::Hand,Action::Foot,Action::Guard,Action::Hand,Action::Foot,Action::Guard,Action::Hand});
    expect(a.begin_round(p1,p2)&&b.begin_round(p1,p2),"plans must start");
    for(std::size_t i=0;i<kCellCount;++i){
        const auto& x=a.schedule()[i]; const auto& y=b.schedule()[i];
        expect(x.duration_seconds>=5&&x.duration_seconds<=15,"duration is 5..15 seconds");
        expect(x.duration_frames==x.duration_seconds*60,"fixed 60 Hz frame count");
        expect(x.step_count==15,"default schedule is fifteen micro-moves");
        expect(x.duration_seconds==y.duration_seconds,"same seed reproduces duration");
        for(std::size_t j=0;j<x.step_count;++j){
            expect(x.step_start_frames[j]<x.duration_frames,"micro-move starts inside phase");
            if(j>0)expect(x.step_start_frames[j]>x.step_start_frames[j-1],"boundaries are strictly increasing");
        }
    }
}
void test_aabb_is_strict() {
    expect(aabb_intersects({0,0,10,10},{9,9,10,10}),"overlapping boxes collide");
    expect(!aabb_intersects({0,0,10,10},{10,0,10,10}),"edge-only contact is not overlap");
    expect(!aabb_intersects({0,0,10,10},{0,10,10,10}),"vertical edge-only contact is not overlap");
}
void test_damage_and_defence() {
    auto hit=resolve_damage(Action::Hand,Combo::None,Combo::None,true,0);
    expect(hit.blocked&&hit.damage==2,"guard chip is 25 percent of an eight-point strike");
    hit=resolve_damage(Action::Hand,Combo::CrushRift,Combo::None,true,0);
    expect(!hit.blocked&&hit.unblockable&&hit.damage==17,"Crush Rift bypasses block");
    hit=resolve_damage(Action::Foot,Combo::SweepShift,Combo::None,false,0);
    expect(hit.damage==17&&hit.knockback==28,"Sweep Shift adds damage and pushback");
    hit=resolve_damage(Action::Hand,Combo::ChainStorm,Combo::None,false,2);
    expect(hit.damage==12,"Chain Storm adds four damage every third hit");
    hit=resolve_damage(Action::Hand,Combo::None,Combo::SnapParry,true,0);
    expect(hit.damage==0&&hit.counter_damage==8,"Snap Parry returns an eight-point counter");
    hit=resolve_damage(Action::Foot,Combo::None,Combo::IronCounter,true,0);
    expect(hit.damage==1&&hit.counter_damage==12,"Iron Counter caps chip and retaliates");
}
void test_round_replay_and_eight_cells() {
    Config cfg{}; cfg.seed=0xfeedbeefu; cfg.starting_hp=1000;
    auto guards=plan({Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard});
    CombatEngine a(cfg),b(cfg);
    expect(a.begin_round(guards,guards)&&b.begin_round(guards,guards),"both rounds must start");
    const std::uint64_t limit=8u*15u*60u+8u*20u; std::uint64_t ticks=0;
    while(!a.finished()&&ticks<limit){a.step_frame();b.step_frame();++ticks;expect(a.snapshot().checksum==b.snapshot().checksum,"same frame and seed must have matching checksum");}
    expect(a.finished()&&a.snapshot().cell_index==7,"round ends on cell seven");
    expect(a.snapshot().global_frame==b.snapshot().global_frame,"round completion frame is reproducible");
    expect(a.snapshot().players[0].hp==1000&&a.snapshot().players[1].hp==1000,"guard-only plan cannot cause phantom damage");
}
void test_geometric_hit_applies_chip() {
    Config cfg{};cfg.seed=7;cfg.starting_hp=100;cfg.arena_width=320;cfg.min_cell_seconds=5;cfg.max_cell_seconds=5;
    CombatEngine engine(cfg);
    auto hands=plan({Action::Hand,Action::Hand,Action::Hand,Action::Hand,Action::Hand,Action::Hand,Action::Hand,Action::Hand});
    auto guards=plan({Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard});
    expect(engine.begin_round(hands,guards),"attack/guard round must start");
    for(std::uint64_t f=0;f<engine.schedule()[0].duration_frames&&engine.snapshot().players[1].hp==100;++f)engine.step_frame();
    expect(engine.snapshot().players[1].hp==98,"one actual HAND/Guard overlap applies two chip HP");
    expect(engine.snapshot().players[0].hp==100,"plain Guard does not create a counter");
}
void test_invalid_inputs_fail_closed() {
    Config bad{};bad.steps_per_cell=19;bool threw=false;
    try{CombatEngine ignored(bad);}catch(const std::invalid_argument&){threw=true;}
    expect(threw,"steps outside 12..18 are rejected");
    CombatEngine engine;FighterPlan invalid{};invalid.cells[3]=static_cast<Action>(9);
    auto guards=plan({Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard,Action::Guard});
    expect(!engine.begin_round(invalid,guards),"unknown action enum is rejected");
}
void test_audio_event_json_contract() {
    Config config{};
    config.seed = 305419896u;
    CombatEngine engine(config);
    FighterPlan guards{};
    guards.cells.fill(Action::Guard);
    expect(engine.begin_round(guards, guards), "audio export fixture round must start");
    engine.step_frame();

    std::ostringstream output;
    expect(write_audio_request_json(engine, output), "valid audio event stream must serialize");
    const std::string json = output.str();
    expect(json.find("\"Seed\": 305419896") != std::string::npos,
           "audio request must preserve the deterministic seed");
    expect(json.find("\"Type\": \"RoundStarted\"") != std::string::npos,
           "audio request must include the round-start event");
    expect(json.find("\"Type\": \"MicroMoveStarted\"") != std::string::npos,
           "audio request must include frame-locked micro-move events");
    std::size_t micro_move_events = 0;
    for (const auto& event : engine.events())
        if (event.type == Event::MicroMoveStarted) ++micro_move_events;
    expect(micro_move_events == 2, "each micro-move must emit one event for each fighter");
    expect(!write_audio_request_json(engine, output, 1000u, 180u),
           "invalid audio sample rate must be rejected");
}

void test_fighter_specific_starting_hp() {
    Config config{};
    config.starting_hp = 100;
    config.starting_hp_player_one = 123;
    config.starting_hp_player_two = 89;
    const auto guards = plan({Action::Guard,Action::Guard,Action::Guard,Action::Guard,
        Action::Guard,Action::Guard,Action::Guard,Action::Guard});
    CombatEngine engine(config);
    expect(engine.begin_round(guards, guards), "different roster health values must start");
    const auto state = engine.snapshot();
    expect(state.players[0].hp == 123, "player one keeps its fighter-specific health");
    expect(state.players[1].hp == 89, "player two keeps its fighter-specific health");
}

}
int main(){
    try{
        test_ring_and_combo_matrix();test_seeded_schedule_and_bounds();test_aabb_is_strict();
        test_damage_and_defence();test_round_replay_and_eight_cells();test_geometric_hit_applies_chip();
        test_invalid_inputs_fail_closed();
        test_audio_event_json_contract();
        test_fighter_specific_starting_hp();
        std::cout<<"POTREBY PROCEDURAL COMBAT TESTS: PASS\n";return EXIT_SUCCESS;
    }catch(const std::exception& e){
        std::cerr<<"POTREBY PROCEDURAL COMBAT TESTS: FAIL: "<<e.what()<<'\n';return EXIT_FAILURE;
    }
}
