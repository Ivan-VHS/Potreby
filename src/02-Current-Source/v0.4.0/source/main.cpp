// Potreby 0.4.0 — expanded 29-fighter native fighting-game presentation.
// C++20 / X11 host with a shared pixel portrait atlas; VANTA remains the deterministic 60 Hz action target.
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <png.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
#include <stdexcept>
#include <sys/types.h>
#include <unistd.h>
#include "presentation_theme.hpp"
#include "cinematic_materials.hpp"
#include "arcade_presentation.hpp"
#include "procedural_combat.hpp"
#include "combat_planner.hpp"
#include "fighter_animation.hpp"
#include "fighter_sprite_atlas_x11.hpp"
#include "native_policy.hpp"
#include "native_game_input.hpp"
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
#include "animation_content_registry.hpp"
#endif

#ifndef POTREBY_VERSION
#define POTREBY_VERSION "0.4.0"
#endif

namespace potreby {
constexpr int SW=1280, SH=720;
using Clock=std::chrono::steady_clock;
enum class Passive{Ivan,Mora,Generic};
struct Fighter{
 const char* name; const char* alias; const char* archetype; const char* home;
 int hp,punch,kick,speed,guard; Color ink,accent; int sketch; Passive passive;
 const char* signature; const char* signatureName; int signatureDamage,signaturePriority; const char* mechanic; const char* desperation;
};
struct Arena{const char* name; const char* era; Color sky,ground,glow; const char* finisher;};
struct Move{
 std::string code,label; int damage,priority,kind;
 int inputCount=1; int spamPenalty=0; bool unblockable=false; bool fakeOut=false;
 bool lowAttack=false; bool evade=false;
};
enum class Screen{Title,Select,Plan,Fight,Result,Training,Gallery};
enum class Mode{Arcade,Versus,Training};

// Original 14 roster entries remain intact; the additional 15 are the new atlas-backed fighter set.
// Ivan and Mora retain their established passives; added balance values are first-pass gameplay defaults.
constexpr std::size_t kOriginalFighterCount=14;
constexpr std::size_t kRosterCapacity=30;
const std::array<Fighter,29> FIGHTERS={{
 {"Ivan","THE YELLOW STANDARD","All-rounder / Counter boxer","Factory Yard",1000,68,82,7,100,{22,24,29},{255,230,0},0,Passive::Ivan,"PKP","YELLOW LINE",252,8,"Two-input links gain priority; clean rhythm routes reward timing","PGKPK"},
 {"Mora","THE VIOLET SHIFT","Trickster / Control specialist","Night Bridge",960,62,85,8,98,{34,28,52},{177,145,255},1,Passive::Mora,"KPGK","MORA SHIFT",268,9,"Signature evades low pressure; close guard reflects a measured counter","GPKKP"},
 {"Kurt","THE GLASS CANNON","Technical / Feint specialist","Arcade Hall",940,74,67,7,92,{30,44,62},{94,165,230},2,Passive::Generic,"PPKK","GLASS BREAK",242,8,"Feints chain into a high-priority punish; guard stability is deliberately low","KPGPP"},
 {"Vita","THE BLUE GUARD","Armored / Counter defender","Tower Rooftop",980,66,78,8,95,{26,44,63},{80,170,255},3,Passive::Generic,"KKPG","BLUE SENTINEL",250,8,"Stable guard absorbs pressure; heavy attacks recover more slowly","GPGKP"},
 {"R-01","THE IRON PROTOCOL","Heavy / Mechanical zoner","Factory Yard",1080,78,70,4,110,{45,50,56},{255,220,44},4,Passive::Generic,"PGGKP","IRON PULSE",278,9,"High guard and heavy impact; slow movement and costly evasions","KGPKG"},
 {"Blop","THE GOLDEN GRIN","Power / Brawler grappler","Harbor Crane",1030,75,72,5,102,{49,31,26},{255,181,64},5,Passive::Generic,"KKK","GOLD RUSH",260,8,"Heavy contact adds knockback; vulnerable to evasive control","PKKGP"},
 {"Shadow","THE BLACK VEIL","Evasive / Ambush specialist","Underground Ring",930,70,83,8,86,{20,18,34},{177,145,255},6,Passive::Generic,"GGPK","VOID STEP",246,9,"Guard-to-strike transitions gain priority; low health and guard","KPPGK"},
 {"Skech","THE NIGHT SKETCH","Trick / Range disruption","Night Bridge",1010,80,62,5,108,{25,29,38},{210,220,248},7,Passive::Generic,"GPK","INK TRAP",244,8,"Short-range traps interrupt predictable pressure; weak chase speed","PKPGG"},
 {"Vera","THE CLEAN ANSWER","Counter / Just-Guard expert","Metro Depot",970,73,79,7,105,{38,31,31},{255,211,75},8,Passive::Generic,"PKGK","CLEAN ANSWER",258,9,"Perfect guard opens a stronger counter window; rewards timing","GPKPG"},
 {"Leia","THE SIDEWIND","Agile / Angle-breaker","Neon Dock",945,60,82,9,88,{56,45,35},{221,194,136},9,Passive::Generic,"KPK","SIDEWIND",236,8,"High movement speed and evasive low routes; weaker raw power","PGKKP"},
 {"Marta","THE RED CIRCUIT","Pressure / Combo technician","Arcade Hall",950,78,68,7,92,{38,32,43},{245,129,79},10,Passive::Generic,"PKKG","RED CIRCUIT",254,8,"Multi-hit pressure builds meter faster; vulnerable to heavy attacks","GPPKG"},
 {"Nika","THE SILENT EDGE","Mid-range / Whiff punisher","Night Bridge",980,71,84,8,94,{28,27,33},{187,180,205},11,Passive::Generic,"KGP","SILENT EDGE",250,9,"Clean sidesteps open a longer counter window; standard guard","PKGKP"},
 {"Boris","THE LAST SIP","Heavy / Endurance bruiser","Factory Yard",1080,82,66,4,108,{235,238,240},{255,230,0},12,Passive::Generic,"PPGK","LAST SIP",270,8,"High endurance and punish damage; slow startup and movement","GKKPG"},
 {"Max","THE PINK MIRAGE","Rushdown / Stylish mix-up","Neon Dock",930,76,78,9,88,{37,26,45},{244,80,188},13,Passive::Generic,"KKPGK","PINK MIRAGE",265,9,"Fast mix-ups and stronger chase; vulnerable when blocked","PPPKG"}
,

 {"SAMBO","THE IRON GRAPPLER","Sambo / Counter grappler","Factory Yard",1060,82,78,6,101,{29,44,64},{232,73,55},14,Passive::Generic,"PGKP","SAMBO SLAM",276,9,"Clean hand-to-leg links build a heavy throw punish; slower chase speed","GPKPK"},
 {"UTKA","THE QUICK WING","Agile / Rushdown feinter","Arcade Hall",950,64,84,9,91,{42,35,25},{255,202,48},15,Passive::Generic,"KPPG","WING FLASH",244,9,"Fast step-ins and evasive low routes; lighter guard under sustained pressure","PKGKP"},
 {"KLOZ","THE TACTICAL MIND","Technical / Trap builder","Metro Depot",970,76,70,6,104,{50,43,34},{191,151,95},16,Passive::Generic,"GPKK","GEAR LOCK",250,8,"Guard feints add priority to the next hand strike; weak raw chase","GKKPK"},
 {"ILLIDIA","THE BLUE VECTOR","Agile / Precision striker","Tower Rooftop",955,70,87,9,90,{28,55,82},{91,169,235},17,Passive::Generic,"PKPP","AZURE DRIVE",252,9,"Fast angle changes feed high-kick pressure; lower guard stability","KGPKP"},
 {"HELLDUCK","THE STEEL WALL","Heavy / Armored machine","Factory Yard",1130,86,72,3,118,{64,70,77},{230,190,74},18,Passive::Generic,"GKPK","CORE BREAKER",286,9,"High endurance and guard; slow starts and vulnerable to repeated sidesteps","PPGKP"},
 {"BLOB","THE BIG IMPACT","Power / Heavy brawler","Harbor Crane",1100,88,68,4,106,{48,32,26},{244,164,55},19,Passive::Generic,"PPKP","GOLD KNUCKLE",290,8,"Heavy hand contact pushes the opponent back; slow recovery after a miss","KPGPK"},
 {"REAPER","THE VIOLET HUNT","Evasive / Ambush rushdown","Underground Ring",930,73,86,9,89,{42,29,55},{179,111,231},20,Passive::Generic,"GPPK","SCYTHE STEP",254,9,"Backstep into strike gains priority; low health and guard","PKKGP"},
 {"NUN","THE QUIET END","Defensive / Punish specialist","Night Bridge",1010,66,77,5,120,{24,25,31},{177,184,194},21,Passive::Generic,"KPGP","VEIL COUNTER",248,9,"Stable guard opens measured punish windows; poor chase speed","GPKKG"},
 {"SAINTSI","THE GOLDEN FORM","Balanced / Chain technician","Tower Rooftop",975,76,80,8,97,{45,37,29},{200,184,112},22,Passive::Generic,"PGGKK","GOLDEN FORM",270,8,"Clean alternating links build pressure without sacrificing defense","GGPKP"},
 {"FRAGILE","THE BREAKING POINT","Counter / Evasive recovery","Neon Dock",940,67,84,9,90,{54,39,42},{224,123,154},23,Passive::Generic,"PKGKG","GLASS TURN",248,9,"Quick recovery and angle breaks punish overextended attacks","KPGKP"},
 {"LUCI","THE CIRCUIT SPARK","Technical / Rhythm pressure","Arcade Hall",960,79,74,8,94,{31,47,51},{88,193,191},24,Passive::Generic,"GPKGP","CIRCUIT POP",258,8,"Rhythm links gain priority when hand and foot inputs alternate","PPKGP"},
 {"KLIPOT","THE PURPLE THREAD","Control / Mid-range specialist","Night Bridge",955,72,86,7,98,{49,34,64},{172,132,218},25,Passive::Generic,"KPKG","PURPLE THREAD",254,9,"Mid-range foot routes interrupt predictable approaches; modest raw health","PKPGK"},
 {"TOOLNG","THE WORKSHOP BRUTE","Heavy / Utility grappler","Factory Yard",1090,84,71,4,110,{46,47,42},{225,190,74},26,Passive::Generic,"PPPK","WRENCH DRIVER",282,8,"Heavy hand chains cause high stagger; slow movement and startup","KPGGP"},
 {"REAPERCRIPPLE","THE PINK RIOT","Rushdown / Stylish mix-up","Neon Dock",935,81,76,9,88,{61,34,53},{232,91,166},27,Passive::Generic,"PKKPG","PINK RIOT",268,9,"Fast mix-ups and strong chase; vulnerable when blocked cleanly","PGKGP"},
 {"OPLAGUE","THE TOXIC VEIL","Control / Debuff specialist","Underground Ring",985,74,82,6,104,{31,49,37},{119,177,92},28,Passive::Generic,"GKKP","PLAGUE MARK",258,8,"Marked opponents lose pressure on repeated guard; balanced movement","KPGGK"}
}};
const std::array<Arena,9> ARENAS={{
 {"FACTORY YARD","INDUSTRIAL / NIGHT",{18,22,28},{28,32,38},{255,230,0},"CRANE BREAK"},
 {"NIGHT BRIDGE","CITY / NIGHT",{18,24,40},{28,34,52},{177,145,255},"NEON RUSH"},
 {"ARCADE HALL","CITY / INDOOR",{12,28,32},{22,42,46},{65,225,224},"ARCADE SHOCK"},
 {"HARBOR CRANE","HARBOR / DUSK",{30,38,46},{48,47,48},{255,185,92},"CARGO DROP"},
 {"UNDERGROUND RING","UNDERGROUND",{26,24,29},{40,36,42},{240,240,232},"RING OUT"},
 {"TOWER ROOFTOP","ROOFTOP / WIND",{27,32,48},{38,43,60},{255,230,0},"SKYLINE BREAK"},
 {"NEON DOCK","HARBOR / RAIN",{15,25,36},{27,39,54},{90,170,255},"DOCKSIDE IMPACT"},
 {"16-BIT ROOFTOP","ARCADE / NIGHT",{26,21,43},{42,33,63},{177,145,255},"PIXEL CRASH"},
 {"METRO DEPOT","METRO / LATE",{21,27,33},{34,40,46},{255,230,0},"LAST TRAIN"}
}};

class Game{
 Display* d=nullptr; Window w=0; GC gc=0; XFontStruct* font=nullptr; XFontStruct* titleFont=nullptr; XImage* portraitAtlas=nullptr; Atom wmDelete{};
 FighterSpriteAtlasX11 combatSpriteAtlas;
 AnimationCatalog combatAnimationCatalog=makePoseOnlyCatalog(FIGHTERS.size(),kOriginalFighterCount);
 AnimationPlayer combatSpritePlayerOne,combatSpritePlayerTwo;
 ProceduralAnimationMixer proceduralPosePlayerOne,proceduralPosePlayerTwo;
 double combatAnimationTickAccumulator=0.0;
 std::unordered_map<unsigned,unsigned long> colorCache;
 Screen screen=Screen::Title; Mode mode=Mode::Arcade;
 int p1=0,p2=1,arena=0; int round=1,cell=0,wins=0,losses=0,storyStage=0;
 int hp1=1000,hp2=1000; bool p1Won=false,paused=false,player2Local=false,debugOverlay=false;
 std::array<char,10> seq1{},seq2{}; int n1=0,n2=0;
 std::array<CombatAction,8> combatPlanOne{},combatPlanTwo{};
 PlannedRound plannedRoundOne{},plannedRoundTwo{};
 LensProfile activeLensProfile=make_lens_profile(LensProfileKind::Helios);
 ImpactOpticsCue lastOpticsCue{};
 ProceduralCombat proceduralCombat;
 ai::NativePolicyWorker nativePolicy{};
 std::uint64_t lastCombatEventSequence=0;
 int lastPlanner=1;
 std::vector<Move> moves1,moves2; std::vector<std::string> log;
 ProceduralEffects proceduralEffects;
 SecondaryMotionChain capeOne,capeTwo;
 combat::CombatEngine combatEngine{};
 combat::Snapshot combatView{};
 combat::FighterPlan planOne{},planTwo{};
 audio::LiveAudio liveAudio{};
 std::size_t combatEventCursor=0;
 int selectedSlotOne=0,selectedSlotTwo=0;
 bool combatReady=false;
 double combatAccumulator=0.0;
 std::uint64_t cellStartFrame=0;
 std::array<float,2> poseTimer{};
 std::array<combat::Action,2> poseAction={combat::Action::Guard,combat::Action::Guard};
 bool burnNextP1=false,burnNextP2=false;
 int arenaDamageStage=0,p1X=360,p2X=920,cpuDifficulty=1;
 bool nightPreset=false;
 Clock::time_point last=Clock::now(),fightClock=Clock::now(),hitFreezeUntil{},slowMoUntil{};
 float anim=0,shake=0,hitFlash=0; std::string titleMessage="PRESS ENTER";
 std::filesystem::path savePath; unsigned seed=0x50545242u;
 int W=SW,H=SH;
 unsigned long color(Color c){unsigned key=((unsigned)c.r<<16)|((unsigned)c.g<<8)|(unsigned)c.b;auto it=colorCache.find(key);if(it!=colorCache.end())return it->second;XColor xc;xc.red=(unsigned short)(c.r*257);xc.green=(unsigned short)(c.g*257);xc.blue=(unsigned short)(c.b*257);xc.flags=DoRed|DoGreen|DoBlue;XAllocColor(d,DefaultColormap(d,DefaultScreen(d)),&xc);colorCache.emplace(key,xc.pixel);return xc.pixel;}
 void set(Color c){XSetForeground(d,gc,color(c));}
 void rect(int x,int y,int ww,int hh,Color c,bool fill=true){set(c);if(fill)XFillRectangle(d,w,gc,x,y,ww,hh);else XDrawRectangle(d,w,gc,x,y,ww,hh);}
 void line(int x1,int y1,int x2,int y2,Color c,int width=2){set(c);XSetLineAttributes(d,gc,width,LineSolid,CapRound,JoinRound);XDrawLine(d,w,gc,x1,y1,x2,y2);}
 void circle(int x,int y,int r,Color c,bool fill=true){set(c);if(fill)XFillArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);else XDrawArc(d,w,gc,x-r,y-r,r*2,r*2,0,360*64);}
 void poly(std::vector<XPoint> pts,Color c,bool fill=true){set(c);if(fill)XFillPolygon(d,w,gc,pts.data(),(int)pts.size(),Convex,CoordModeOrigin);else XDrawLines(d,w,gc,pts.data(),(int)pts.size(),CoordModeOrigin);}
 XFontStruct* fontForSize(int size) const { return size>=18 && titleFont ? titleFont : (font ? font : titleFont); }
 void text(int x,int y,const std::string&s,Color c,int size=14){if(c.r+c.g+c.b<360)c={235,238,242};set(c);XFontStruct* selected=fontForSize(size);if(selected)XSetFont(d,gc,selected->fid);XDrawString(d,w,gc,x,y,s.c_str(),(int)s.size());}
 void center(int y,const std::string&s,Color c,int size=14){XFontStruct* selected=fontForSize(size);int width=selected?XTextWidth(selected,s.c_str(),(int)s.size()):(int)s.size()*8;text((W-width)/2,y,s,c,size);}
 void panel(int x,int y,int ww,int hh){
  rect(x+ui::panelShadowOffset,y+ui::panelShadowOffset,ww,hh,ui::panelShadow);
  // Floating rim, recessed face and a fine specular lip create four visible
  // material levels without competing with the fighter artwork.
  rect(x,y,ww,hh,ui::panelSurfaceFloating);
  if(ww>4&&hh>4)rect(x+1,y+1,ww-2,hh-2,ui::panelSurface);
  if(ww>6&&hh>8)rect(x+2,y+2,ww-4,3,ui::panelHighlight);
  if(ww>2&&hh>6)rect(x+1,y+1,ww-2,2,ui::panelSurfaceRaised);
  rect(x,y,ww,hh,ui::panelOutline,false);
  line(x+ui::panelCornerInset,y+1,x+ww-ui::panelCornerInset,y+1,ui::signalYellow,2);
  line(x+2,y+hh-2,x+ww-3,y+hh-2,ui::panelShadow,1);
}
 void label(int x,int y,const std::string&s){text(x,y,s,{255,230,0});}
 void loadPortraitAtlas(){
  std::filesystem::path path;
  if(const char* explicitPath=std::getenv("POTREBY_FIGHTER_ATLAS");explicitPath&&*explicitPath)path=explicitPath;
#ifdef POTREBY_ASSET_DIR
  if(path.empty())path=std::filesystem::path(POTREBY_ASSET_DIR)/"fighters_atlas.png";
#endif
  if(path.empty())path="assets/fighters/fighters_atlas.png";
  png_image image{};image.version=PNG_IMAGE_VERSION;
  if(!png_image_begin_read_from_file(&image,path.string().c_str()))return;
  image.format=PNG_FORMAT_RGB;
  if(image.width!=256||image.height!=256){png_image_free(&image);return;}
  std::vector<png_byte> pixels(PNG_IMAGE_SIZE(image));
  if(!png_image_finish_read(&image,nullptr,pixels.data(),0,nullptr)){png_image_free(&image);return;}
  const int width=(int)image.width,height=(int)image.height;
  const int depth=DefaultDepth(d,DefaultScreen(d));
  char* storage=(char*)std::calloc((size_t)width*(size_t)height,4u);
  if(!storage){png_image_free(&image);return;}
  portraitAtlas=XCreateImage(d,DefaultVisual(d,DefaultScreen(d)),(unsigned)depth,ZPixmap,0,storage,(unsigned)width,(unsigned)height,32,0);
  if(!portraitAtlas){std::free(storage);png_image_free(&image);return;}
  for(int y=0;y<height;y++)for(int x=0;x<width;x++){
   const std::size_t offset=((std::size_t)y*(std::size_t)width+(std::size_t)x)*3u;
   XPutPixel(portraitAtlas,x,y,color({pixels[offset],pixels[offset+1],pixels[offset+2]}));
  }
  png_image_free(&image);
 }
 void loadCombatSpriteAtlas(){
  std::filesystem::path path;
  if(const char* explicitPath=std::getenv("POTREBY_COMBAT_SPRITE_ATLAS");explicitPath&&*explicitPath)path=explicitPath;
#ifdef POTREBY_ASSET_DIR
  if(path.empty())path=std::filesystem::path(POTREBY_ASSET_DIR)/"combat_pose_atlas.png";
#endif
  if(path.empty())path="assets/fighters/combat_pose_atlas.png";
#ifdef POTREBY_COMBAT_SPRITE_ATLAS_DEFAULT
  if(!std::filesystem::exists(path))path=POTREBY_COMBAT_SPRITE_ATLAS_DEFAULT;
#endif
#ifdef POTREBY_INSTALL_ASSET_DIR
  if(!std::filesystem::exists(path))path=std::filesystem::path(POTREBY_INSTALL_ASSET_DIR)/"combat_pose_atlas.png";
#endif
  if(!std::filesystem::exists(path))path="/usr/share/potreby/assets/fighters/combat_pose_atlas.png";
  std::vector<std::filesystem::path> atlasPages{path};
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
  std::filesystem::path pageListPath{POTREBY_AUTHORED_ANIMATION_PAGE_LIST};
  if(!std::filesystem::is_regular_file(pageListPath)){
#ifdef POTREBY_INSTALL_ASSET_DIR
   pageListPath=std::filesystem::path(POTREBY_INSTALL_ASSET_DIR)/
       "authored-atlases"/"atlas-pages.txt";
#else
   pageListPath=path.parent_path()/"authored-atlases"/"atlas-pages.txt";
#endif
  }
  std::ifstream pageList(pageListPath);
  std::string pageName;
  while(std::getline(pageList,pageName)){
   if(!pageName.empty()&&pageName.back()=='\r')pageName.pop_back();
   if(!pageName.empty()&&pageName.front()!='#')
    atlasPages.push_back(pageListPath.parent_path()/pageName);
  }
#endif
  std::string error;
  if(!combatSpriteAtlas.loadPages(d,DefaultScreen(d),atlasPages,&error))
   std::cerr<<"POTREBY sprite atlas: "<<error<<"\n";
 }
 void drawPortrait(int x,int y,int fighter){
  if(fighter<0||fighter>=(int)FIGHTERS.size())return;
  if(static_cast<std::size_t>(fighter)>=kOriginalFighterCount){
   const auto atlasSlot=static_cast<std::size_t>(fighter)-kOriginalFighterCount;
   if(combatSpriteAtlas.loaded()&&combatSpriteAtlas.drawScaled(w,gc,poseFrameForSlot(atlasSlot),x+32,y+62,60,60,false))return;
   const Fighter& person=FIGHTERS[static_cast<std::size_t>(fighter)];
   const std::string initials=std::string(person.name).substr(0,2);
   rect(x,y,64,64,{12,15,21});rect(x,y,64,64,person.accent,false);
   circle(x+32,y+30,21,person.ink,false);
   text(x+32-(int)initials.size()*4,y+36,initials,person.accent,20);
   line(x+10,y+49,x+54,y+49,person.accent,2);
   return;
  }
  if(!portraitAtlas){
   const Fighter&person=FIGHTERS[(std::size_t)fighter];
   const std::string initials=std::string(person.name).substr(0,2);
   rect(x,y,64,64,{12,15,21});
   rect(x,y,64,64,person.accent,false);
   circle(x+32,y+30,21,person.ink,false);
   text(x+32-(int)initials.size()*4,y+36,initials,person.accent,20);
   line(x+10,y+49,x+54,y+49,person.accent,2);
   return;
  }
  const int sx=(fighter%4)*64,sy=(fighter/4)*64;
  XPutImage(d,w,gc,portraitAtlas,sx,sy,x,y,64,64);
 }
 std::string hpBar(int hp){return std::to_string(std::max(0,hp));}
 std::filesystem::path dataPath(){
  const char* xdg=std::getenv("XDG_DATA_HOME");
  if(xdg&&*xdg)return std::filesystem::path(xdg)/"potreby";
  const char* home=std::getenv("HOME");
  return std::filesystem::path(home&&*home?home:".")/".local/share/potreby";
 }
 std::filesystem::path legacyProfilePath(){
  const char* xdg=std::getenv("XDG_DATA_HOME");
  const char* home=std::getenv("HOME");
  const std::filesystem::path homeDir(home&&*home?home:".");
  const std::filesystem::path candidates[]={
   (xdg&&*xdg?std::filesystem::path(xdg):homeDir/".local/share")/"potreby/profile.dat",
   homeDir/".local/share/potreby/profile.dat",
   homeDir/".potreby/profile.dat"
  };
  for(const auto& candidate:candidates){std::error_code ec;if(std::filesystem::is_regular_file(candidate,ec))return candidate;}
  return {};
 }
 void loadProfile(){
  const auto dir=dataPath();
  std::filesystem::create_directories(dir);
  savePath=dir/"profile.dat";
  std::error_code ec;
  if(!std::filesystem::exists(savePath,ec)){
   const auto legacy=legacyProfilePath();
   if(!legacy.empty())std::filesystem::copy_file(legacy,savePath,std::filesystem::copy_options::none,ec);
  }
  std::ifstream f(savePath);
  int loadedWins=0,loadedLosses=0;
  if(f&&(f>>loadedWins>>loadedLosses)&&loadedWins>=0&&loadedLosses>=0){wins=loadedWins;losses=loadedLosses;}
 }
 void saveProfile(){std::filesystem::create_directories(savePath.parent_path());auto tmp=savePath;tmp+=".tmp";{std::ofstream f(tmp);f<<wins<<" "<<losses<<"\n";}std::filesystem::rename(tmp,savePath);}
 void addLog(const std::string&s){log.push_back(s);if(log.size()>6)log.erase(log.begin());}
 int maxHp(int who)const{return FIGHTERS[who].hp;}
 void bindCombatSpritePlayers(){
  combatSpritePlayerOne.bind(combatAnimationCatalog,static_cast<std::size_t>(p1));
  combatSpritePlayerTwo.bind(combatAnimationCatalog,static_cast<std::size_t>(p2));
  proceduralPosePlayerOne.reset();proceduralPosePlayerTwo.reset();
 }
 std::uint8_t plannedComboLength(const std::array<CombatAction,8>& plan,int slot)const{
  if(slot<0||slot>=8)return 0;
  const CombatAction action=plan[static_cast<std::size_t>(slot)];
  if(action==CombatAction::Guard)return 0;
  int first=slot,lastSlot=slot;
  while(first>0&&plan[static_cast<std::size_t>(first-1)]==action)--first;
  while(lastSlot<7&&plan[static_cast<std::size_t>(lastSlot+1)]==action)++lastSlot;
  const int length=lastSlot-first+1;
  return length>=3&&length<=10?static_cast<std::uint8_t>(length):0;
 }
 void updateCombatSpritePlayers(double frameDt){
  const auto& one=proceduralCombat.player_one();
  const auto& two=proceduralCombat.player_two();
  const int activeCell=std::clamp(proceduralCombat.current_cell(),0,7);
  const auto cellIndex=static_cast<std::size_t>(activeCell);
  const std::uint8_t comboOne=one.motion==CombatMotion::Attacking?plannedComboLength(combatPlanOne,activeCell):std::uint8_t{0};
  const std::uint8_t comboTwo=two.motion==CombatMotion::Attacking?plannedComboLength(combatPlanTwo,activeCell):std::uint8_t{0};
  (void)combatSpritePlayerOne.play(clipForCombatMotion(
      one.motion,combatPlanOne[cellIndex],comboOne,one.special_attack,one.ultimate_attack));
  (void)combatSpritePlayerTwo.play(clipForCombatMotion(
      two.motion,combatPlanTwo[cellIndex],comboTwo,two.special_attack,two.ultimate_attack));
  const auto ticks=static_cast<std::uint32_t>(std::max<long>(0L,std::lround(frameDt*kCombatTicksPerSecond)));
  combatSpritePlayerOne.advance(ticks);
  combatSpritePlayerTwo.advance(ticks);

  const auto simulationTick = proceduralCombat.debug_snapshot().authoritative_tick;
  ProceduralPoseInput firstPose{};
  firstPose.motion = one.motion;
  firstPose.action = combatPlanOne[cellIndex];
  firstPose.attack_elapsed_ticks = one.attack_elapsed_ticks;
  firstPose.attack_startup_ticks = one.attack_startup_ticks;
  firstPose.attack_active_ticks = one.attack_active_ticks;
  firstPose.attack_recovery_ticks = one.attack_recovery_ticks;
  firstPose.jump_height = one.jump_height;
  firstPose.stun_ticks = one.stun_ticks;
  firstPose.combo_length = comboOne;
  firstPose.simulation_tick = simulationTick;
  proceduralPosePlayerOne.update(firstPose, ticks);

  ProceduralPoseInput secondPose{};
  secondPose.motion = two.motion;
  secondPose.action = combatPlanTwo[cellIndex];
  secondPose.attack_elapsed_ticks = two.attack_elapsed_ticks;
  secondPose.attack_startup_ticks = two.attack_startup_ticks;
  secondPose.attack_active_ticks = two.attack_active_ticks;
  secondPose.attack_recovery_ticks = two.attack_recovery_ticks;
  secondPose.jump_height = two.jump_height;
  secondPose.stun_ticks = two.stun_ticks;
  secondPose.combo_length = comboTwo;
  secondPose.simulation_tick = simulationTick;
  proceduralPosePlayerTwo.update(secondPose, ticks);
 }
 static const char* motionName(CombatMotion motion){
  switch(motion){
   case CombatMotion::Idle:return "IDLE";
   case CombatMotion::Advancing:return "ADVANCING";
   case CombatMotion::Running:return "RUNNING";
   case CombatMotion::Retreating:return "RETREATING";
   case CombatMotion::JumpStarting:return "JUMP START";
   case CombatMotion::Jumping:return "JUMPING";
   case CombatMotion::JumpLanding:return "JUMP LAND";
   case CombatMotion::Dashing:return "DASHING";
   case CombatMotion::Crouching:return "CROUCHING";
   case CombatMotion::Attacking:return "ATTACKING";
   case CombatMotion::Guarding:return "GUARDING";
   case CombatMotion::Parrying:return "PARRYING";
   case CombatMotion::Falling:return "FALLING";
   case CombatMotion::Hitstun:return "HITSTUN";
   case CombatMotion::Recovering:return "RECOVERING";
   case CombatMotion::Knockout:return "KNOCKOUT";
  }
  return "UNKNOWN";
 }
 static CombatAction decodeCombatAction(char action){
  if(action=='P')return CombatAction::Hand;
  if(action=='K')return CombatAction::Foot;
  return CombatAction::Guard;
 }
 void makeParticles(float x,float y,int count,int kind){
  const auto particleKind=kind==0?FxParticleKind::Impact:
      kind==1?FxParticleKind::GuardSpark:FxParticleKind::Debris;
  proceduralEffects.emit_burst({x,y},static_cast<std::uint32_t>(std::max(0,count)),particleKind,
                                kind==2?1.2f:1.0f);
 }
 void resetRoundMechanics(){
  burnNextP1=burnNextP2=false;
 }
 void initFight(){hp1=maxHp(p1);hp2=maxHp(p2);round=1;cell=0;n1=n2=0;seq1.fill(0);seq2.fill(0);moves1.clear();moves2.clear();proceduralEffects.reset((static_cast<std::uint64_t>(seed)<<32U)^static_cast<std::uint64_t>(p1+1)*0x9e3779b9ULL^static_cast<std::uint64_t>(p2+1)*0x85ebca6bULL^static_cast<std::uint64_t>(round));capeOne.reset({360.0F,415.0F},6U,9.0F);capeTwo.reset({920.0F,415.0F},6U,9.0F);log.clear();arenaDamageStage=0;p1X=360;p2X=920;slowMoUntil=Clock::time_point{};resetRoundMechanics();combatPlanOne.fill(CombatAction::Guard);combatPlanTwo.fill(CombatAction::Guard);lastCombatEventSequence=0;combatAnimationTickAccumulator=0.0;proceduralPosePlayerOne.reset();proceduralPosePlayerTwo.reset();bindCombatSpritePlayers();addLog(FIGHTERS[p1].name+std::string(" VS ")+FIGHTERS[p2].name+" — EIGHT CELLS. THREE ACTIONS.");screen=Screen::Plan;fightClock=Clock::now();}
 static bool isAttack(const Move&m){return m.kind!=0&&m.kind!=6&&m.kind!=7;}
 static bool isJustGuard(const Move&defender,const Move&attacker){return defender.kind==0&&isAttack(attacker)&&!attacker.unblockable&&attacker.inputCount==4;}
 std::vector<Move> resolve(const std::array<char,10>&s,int who,int currentHp){
  std::array<int,10> heat{};int streak=0;char previous=0;
  for(int k=0;k<10;k++){
   char c=s[k];if(c!='P'&&c!='K'&&c!='G'){streak=0;previous=0;continue;}
   if(c==previous)++streak;else{previous=c;streak=1;}
   heat[k]=std::max(0,streak-3);
  }
  std::vector<Move> out;int i=0;
  auto push=[&](std::string code,std::string label,int damage,int priority,int kind,int count,bool low=false,bool evade=false,bool fake=false,bool unblockable=false){
   Move m{std::move(code),std::move(label),damage,priority,kind};m.inputCount=count;m.lowAttack=low;m.evade=evade;m.fakeOut=fake;m.unblockable=unblockable;
   for(int j=i;j<std::min(10,i+count);j++)m.spamPenalty+=heat[j];
   if(m.spamPenalty>0){int rate=15;if(FIGHTERS[who].passive==Passive::VAYN&&m.code.find('P')!=std::string::npos)rate=10;m.damage=m.damage*std::max(0,100-rate*m.spamPenalty)/100;m.priority=std::max(1,m.priority-m.spamPenalty);m.label+=" / OVERHEAT";}
   out.push_back(std::move(m));i+=count;
  };
  bool desperation=currentHp*100<maxHp(who)*35;
  while(i<10){auto at=[&](int n){return i+n<10?s[i+n]:0;};
   const char*sig=FIGHTERS[who].signature;const int sigLen=(int)std::char_traits<char>::length(sig);
   if(desperation&&i+5<=10&&std::equal(FIGHTERS[who].desperation,FIGHTERS[who].desperation+5,s.begin()+i))push(FIGHTERS[who].desperation,"DESPERATION RHYTHM",280,8,5,5,false,false,false,true);
   else if(sigLen>0&&i+sigLen<=10&&std::equal(sig,sig+sigLen,s.begin()+i))push(sig,FIGHTERS[who].signatureName,FIGHTERS[who].signatureDamage,FIGHTERS[who].signaturePriority,(sigLen>=4?4:3),sigLen,sig[0]=='K');
   else if(at(0)=='P'&&at(1)=='K'&&at(2)=='P'&&at(3)=='K')push("PKPK","POLYSYLLABIC BARRAGE",340,9,4,4);
   else if(at(0)=='P'&&at(1)=='K'&&at(2)=='K')push("PKK","AERIAL DIVE",230,7,3,3);
   else if(at(0)=='K'&&at(1)=='P')push("KP","SWEEP & STRIKE",165,6,2,2,true);
   else if(at(0)=='P'&&at(1)=='P')push("PP","BOXER RHYTHM",145,5,2,2);
   else if(at(0)=='G'&&at(1)=='K')push("GK","ACROBATIC EVADE",110,8,2,2,false,true);
   else if(at(0)=='F')push("F","FAKE-OUT",0,1,6,1,false,false,true);
   else if(at(0)=='P')push("P","JAB",60,3,1,1);
   else if(at(0)=='K')push("K","LOW KICK",75,4,1,1,true);
   else if(at(0)=='G')push("G","ABSOLUTE GUARD",0,10,0,1);
   else {++i;}
  }
  // Preserve the one-shot Fake-Out and five-input comeback routes while
  // compressing only ordinary adjacent cells into the legacy 8-cell track.
  while(out.size()>8){
   std::size_t mergeAt=out.size();
   for(std::size_t j=out.size()-1;j>0;j--){if(!out[j].fakeOut&&!out[j-1].fakeOut&&out[j].kind!=5&&out[j-1].kind!=5){mergeAt=j-1;break;}}
   if(mergeAt==out.size())break;
   Move tail=out[mergeAt+1];Move&head=out[mergeAt];head.code+="+"+tail.code;head.label="RHYTHM LINK";head.damage=std::min(420,head.damage+tail.damage*3/4);head.priority=std::max(head.priority,tail.priority);head.inputCount+=tail.inputCount;head.spamPenalty+=tail.spamPenalty;head.lowAttack=false;head.evade=false;head.unblockable=head.unblockable||tail.unblockable;out.erase(out.begin()+static_cast<std::ptrdiff_t>(mergeAt+1));
  }
  while(out.size()<8)out.push_back({"G","GUARD",0,10,0,0});
  return out;
 }
 std::uint32_t proceduralRoundSeed() const noexcept{
  return static_cast<std::uint32_t>(seed)^
      (static_cast<std::uint32_t>(p1+1)*0x9e3779b9u)^
      (static_cast<std::uint32_t>(p2+1)*0x85ebca6bu)^
      static_cast<std::uint32_t>(round);
 }
 void cpuPlan(){
  CombatPlanningContext context{};
  context.distance_units=std::abs(p2X-p1X);
  context.own_health_permille=std::clamp(hp2*1000/maxHp(p2),0,1000);
  context.opponent_health_permille=std::clamp(hp1*1000/maxHp(p1),0,1000);
  context.difficulty=cpuDifficulty;
  context.seed=static_cast<std::uint32_t>(seed)^
      (static_cast<std::uint32_t>(p1+1)*0x9e3779b9u)^
      (static_cast<std::uint32_t>(p2+1)*0x85ebca6bu)^
      static_cast<std::uint32_t>(round*31+arena);
  for(std::size_t i=0;i<kCombatCellCount;++i)
   context.observed_opponent_plan[i]=decodeCombatAction(seq1[i]);
  const auto fallbackPlan=CombatPlanner::make_smart_plan(context);
  ai::NativePolicyObservation policyObservation{};
  policyObservation.distance_units=context.distance_units;
  policyObservation.own_health_permille=context.own_health_permille;
  policyObservation.opponent_health_permille=context.opponent_health_permille;
  policyObservation.difficulty=context.difficulty;
  policyObservation.observed_opponent_plan=context.observed_opponent_plan;
  const auto policyPrediction=nativePolicy.predict(policyObservation);
  const auto& plan=policyPrediction.succeeded()?policyPrediction.plan:fallbackPlan;
  seq2.fill(0);
  for(std::size_t i=0;i<plan.size();++i)
   seq2[i]=ProceduralCombat::action_code(plan[i]);
  n2=8;
 }
 void startResolution(){
  if(n1!=8||(player2Local&&n2!=8))return;
  if(!player2Local)cpuPlan();
  for(int i=0;i<8;i++){
   combatPlanOne[static_cast<std::size_t>(i)]=decodeCombatAction(seq1[static_cast<std::size_t>(i)]);
   combatPlanTwo[static_cast<std::size_t>(i)]=decodeCombatAction(seq2[static_cast<std::size_t>(i)]);
  }
  ProceduralCombatConfig config{};
  config.player_one={FIGHTERS[p1].name,std::max(1,hp1),FIGHTERS[p1].punch,FIGHTERS[p1].kick,FIGHTERS[p1].speed,FIGHTERS[p1].guard};
  config.player_two={FIGHTERS[p2].name,std::max(1,hp2),FIGHTERS[p2].punch,FIGHTERS[p2].kick,FIGHTERS[p2].speed,FIGHTERS[p2].guard};
  config.player_one.signature_input=FIGHTERS[p1].signature;
  config.player_one.signature_name=FIGHTERS[p1].signatureName;
  config.player_one.signature_damage=FIGHTERS[p1].signatureDamage;
  config.player_one.desperation_input=FIGHTERS[p1].desperation;
  config.player_two.signature_input=FIGHTERS[p2].signature;
  config.player_two.signature_name=FIGHTERS[p2].signatureName;
  config.player_two.signature_damage=FIGHTERS[p2].signatureDamage;
  config.player_two.desperation_input=FIGHTERS[p2].desperation;
  config.arena_width=W;config.player_one_start_x=360;config.player_two_start_x=920;
  config.min_cell_seconds=5;config.max_cell_seconds=15;
  config.seed=static_cast<std::uint32_t>(seed)^
      (static_cast<std::uint32_t>(p1+1)*0x9e3779b9u)^
      (static_cast<std::uint32_t>(p2+1)*0x85ebca6bu)^
      static_cast<std::uint32_t>(round);
  arcadePresentation.reset(config.seed);
  plannedRoundOne=CombatPlanDirector::from_actions(
      combatPlanOne,config.seed^0x50314c4eu,maxHp(p1));
  if(player2Local)plannedRoundTwo=CombatPlanDirector::from_actions(
      combatPlanTwo,config.seed^0x50324c4eu,maxHp(p2));
  activeLensProfile=make_lens_profile(
      (arena==0||arena==3||arena==8)?LensProfileKind::Industar:LensProfileKind::Helios);
  lastOpticsCue={};
  presentationTick=0;
  arcadePresentation.begin_match(config.seed);
  proceduralCombat.start(config,plannedRoundOne,plannedRoundTwo);
  cell=0;screen=Screen::Fight;fightClock=Clock::now();log.clear();lastCombatEventSequence=0;
  addLog("ROUND "+std::to_string(round)+" — PROCEDURAL FIGHT!");
  if(!player2Local)addLog("CPU TACTIC — "+cpuPlanIntent);
  syncProceduralCombat();
 }
 void syncProceduralCombat(){
  if(!proceduralCombat.active()&&!proceduralCombat.finished())return;
  const auto& one=proceduralCombat.player_one();
  const auto& two=proceduralCombat.player_two();
  hp1=one.health;hp2=two.health;p1X=one.x;p2X=two.x;
  cell=std::min(7,proceduralCombat.current_cell());
  for(const auto& event:proceduralCombat.events()){
   if(event.sequence<=lastCombatEventSequence)continue;
   lastCombatEventSequence=event.sequence;
   addLog(event.message);
  }
  arcadePresentation.synchronize(proceduralCombat.debug_snapshot(), proceduralCombat.events());
  if(proceduralCombat.finished()){
   if(proceduralCombat.draw()){
    if(hp1<=0&&hp2<=0){hp1=maxHp(p1);hp2=maxHp(p2);}
    ++round;addLog("ROUND DRAW — PLAN AGAIN");initNextRound();
   }else{
    finish(proceduralCombat.winner()==0);
   }
  }
 }
 void recordMatch(){
  std::filesystem::create_directories(savePath.parent_path());
  std::ofstream f(savePath.parent_path()/"last_match.log");
  f<<"potreby.match.v4\n"<<FIGHTERS[p1].name<<" vs "<<FIGHTERS[p2].name<<"\n"<<ARENAS[arena].name<<"\n";
  for(int i=0;i<8;i++)f<<i+1<<": "<<ProceduralCombat::action_code(combatPlanOne[static_cast<std::size_t>(i)])
     <<" / "<<ProceduralCombat::action_code(combatPlanTwo[static_cast<std::size_t>(i)])<<"\n";
  const auto balance=proceduralCombat.balance_report();
  f<<"lens="<<(activeLensProfile.kind==LensProfileKind::Helios?"helios":"industar")<<"\n";
  f<<"telemetry.cells="<<balance.selected_cells<<" hits="<<balance.hit_count
   <<" blocks="<<balance.block_count<<" whiffs="<<balance.whiff_count
   <<" damage="<<balance.total_damage<<"\n";
  f<<"telemetry.action_share_permille="<<balance.action_share_permille[0]<<"," 
   <<balance.action_share_permille[1]<<","<<balance.action_share_permille[2]
   <<" review="<<(balance.needs_review?"true":"false")<<"\n";
  f<<"winner="<<(p1Won?FIGHTERS[p1].name:FIGHTERS[p2].name)<<"\n";
 }
 void finish(bool playerWin){p1Won=playerWin;screen=Screen::Result;if(playerWin)wins++;else losses++;saveProfile();recordMatch();}
 void successfulBlock(bool defenderLeft,const Move&incoming){
  int defender=defenderLeft?p1:p2;
  int defenderX=defenderLeft?p1X:p2X;
  int attackerX=defenderLeft?p2X:p1X;
  if(FIGHTERS[defender].passive==Passive::MORVA&&std::abs(defenderX-attackerX)<=270){
   int&attackerHp=defenderLeft?hp2:hp1;
   attackerHp=std::max(0,attackerHp-18);
   addLog("MORVA: VIOLET GUARD / 18 REFLECT");
   makeParticles(static_cast<float>(defenderLeft?defenderX+40:defenderX-40),430.0f,8,0);
  }
  (void)incoming;
 }
 void applyPassive(Move&m,int fighter,bool left,int currentHp){
  if(!isAttack(m))return;
  const Fighter&f=FIGHTERS[fighter];
  if(f.passive==Passive::VAYN&&m.inputCount==2){m.priority++;m.label+=" / VAYN RHYTHM";}
  if(f.passive==Passive::VAYN&&m.code==f.signature)m.damage=m.damage*108/100;
  if(f.passive==Passive::MORVA&&m.evade)m.priority++;
  if(f.passive==Passive::MORVA&&m.code==f.signature){m.evade=true;m.label+=" / PHASE SHIFT";}
  if(f.passive==Passive::MORVA&&(cell==3||cell==7))m.priority=std::max(1,11-m.priority);
  if(f.passive==Passive::VAYN&&currentHp*100<maxHp(fighter)*35&&m.inputCount==5){m.damage=m.damage*115/100;m.unblockable=true;m.label+=" / LAST STAND";}
  (void)left;
 }
 void hit(bool left,Move m,const Move&defenderMove){
  if(!isAttack(m))return;
  int&target=left?hp2:hp1;
  int source=left?p1:p2;
  int victim=left?p2:p1;
  if(defenderMove.kind==0&&!m.unblockable){
   addLog("BLOCK! NO DAMAGE");
   makeParticles(left?860:420,425,9,1);
   successfulBlock(!left,m);
   return;
  }
  if(FIGHTERS[victim].passive==Passive::MORVA&&(cell==1||cell==2)&&m.lowAttack){
   addLog("MORVA: LOW-LINE PHASE EVADE");
   makeParticles(left?860:420,420,10,0);
   return;
  }
  int dmg=m.damage;
  if(m.code=="P")dmg=FIGHTERS[source].punch;
  else if(m.code=="K")dmg=FIGHTERS[source].kick;
  if(m.code=="PKPK"&&cell==7&&target<maxHp(victim)*15/100){
   dmg=420;
   addLog("FINISHER — "+std::string(ARENAS[arena].finisher));
   hitFlash=1.0f;
  }
  bool wallSplat=false;
  if(cell>=6){
   if(left&&p2X>=W-205){wallSplat=true;p2X=std::max(W-285,p2X-70);}
   else if(!left&&p1X<=205){wallSplat=true;p1X=std::min(285,p1X+70);}
  }
  if(wallSplat){dmg=dmg*125/100;shake=20;addLog("WALL-SPLAT +25% DAMAGE");}
  else {
   const int pushDistance=44+(m.code.find('K')!=std::string::npos?12:0);
   if(left)p2X=std::min(W-160,p2X+pushDistance);else p1X=std::max(160,p1X-pushDistance);
  }
  int guard=FIGHTERS[victim].guard;
  if(!m.unblockable)dmg=dmg*100/(100+std::max(0,guard-90)/4);
  target=std::max(0,target-std::max(1,dmg));
  shake=std::max(shake,12.0f);hitFlash=.8f;
  makeParticles(static_cast<float>(left?std::max(0,p2X-60):std::min(W,p1X+60)),420.0f,18,m.kind);
  const int freeze=(m.kind>=3?145:80);
  hitFreezeUntil=Clock::now()+std::chrono::milliseconds(freeze);
  addLog(std::string(left?FIGHTERS[p1].name:FIGHTERS[p2].name)+"  "+m.label+"  -"+std::to_string(std::max(1,dmg)));
 }
 void justGuard(bool defenderLeft){
  int&attackerHp=defenderLeft?hp2:hp1;
  const int defender=defenderLeft?p1:p2;
  const int counter=FIGHTERS[defender].passive==Passive::VAYN?145:120;
  attackerHp=std::max(0,attackerHp-counter);
  slowMoUntil=Clock::now()+std::chrono::milliseconds(900);
  hitFreezeUntil=Clock::now()+std::chrono::milliseconds(120);
  hitFlash=1.0f;shake=18;
  makeParticles(static_cast<float>(defenderLeft?p1X:p2X),410.0f,22,0);
  addLog("JUST GUARD — COUNTER "+std::to_string(counter));
 }
 void resolveCell(){
  if(cell>=8)return;
  Move a=moves1[cell],b=moves2[cell];
  if(burnNextP1){a={"—","INITIATIVE LOST",0,0,7,0};burnNextP1=false;addLog("P1 LOSES ONE INITIATIVE CELL");}
  if(burnNextP2){b={"—","INITIATIVE LOST",0,0,7,0};burnNextP2=false;addLog("P2 LOSES ONE INITIATIVE CELL");}
  applyPassive(a,p1,true,hp1);applyPassive(b,p2,false,hp2);
  if(a.fakeOut&&b.kind==0){burnNextP2=true;addLog("P1 FAKE-OUT: P2 INITIATIVE BURNED");}
  if(b.fakeOut&&a.kind==0){burnNextP1=true;addLog("P2 FAKE-OUT: P1 INITIATIVE BURNED");}
  if(isJustGuard(a,b)){successfulBlock(true,b);justGuard(true);}
  else if(isJustGuard(b,a)){successfulBlock(false,a);justGuard(false);}
  else if(isAttack(a)&&a.unblockable&&b.kind==0){hit(true,a,b);}
  else if(isAttack(b)&&b.unblockable&&a.kind==0){hit(false,b,a);}
  else if(a.kind==0&&isAttack(b)){successfulBlock(true,b);addLog("P1 GUARD / BLOCK");}
  else if(b.kind==0&&isAttack(a)){successfulBlock(false,a);addLog("P2 GUARD / BLOCK");}
  else if(a.evade&&isAttack(b)){hit(true,a,b);addLog("P1 EVADE / COUNTER");}
  else if(b.evade&&isAttack(a)){hit(false,b,a);addLog("P2 EVADE / COUNTER");}
  else if(a.kind==0&&b.kind==0){addLog("DOUBLE GUARD — STALEMATE");}
  else if(a.priority>b.priority){hit(true,a,b);}
  else if(b.priority>a.priority){hit(false,b,a);}
  else{hit(true,a,b);if(hp1>0&&hp2>0)hit(false,b,a);}
  if(hp1<=0||hp2<=0){if(hp1<=0&&hp2<=0)finish(false);else finish(hp1>0);return;}
  cell++;if(cell>=8){if(hp1==hp2){if(round%3==0&&arenaDamageStage<3)++arenaDamageStage;round++;addLog("DRAW — NEXT ROUND");initNextRound();}else finish(hp1>hp2);}
 }
 void initNextRound(){n1=n2=0;seq1.fill(0);seq2.fill(0);combatPlanOne.fill(CombatAction::Guard);combatPlanTwo.fill(CombatAction::Guard);lastCombatEventSequence=0;moves1.clear();moves2.clear();p1X=360;p2X=920;resetRoundMechanics();cell=0;screen=Screen::Plan;fightClock=Clock::now();}

 void drawPaper(){
  const Color top={13,16,19},bottom={6,8,11};
  for(int band=0;band<16;band++){const int y=band*H/16;const int r=top.r+(bottom.r-top.r)*band/15;const int g=top.g+(bottom.g-top.g)*band/15;const int b=top.b+(bottom.b-top.b)*band/15;rect(0,y,W,H/16+1,{r,g,b});}
  for(int y=36;y<H;y+=36)line(0,y,W,y,{28,32,36},1);
  for(int x=60;x<W;x+=240)line(x,0,x,H,{17,21,24},1);
  line(0,7,W,7,{255,199,20},2);line(0,H-8,W,H-8,{67,74,78},1);
 }
 void drawLogo(int y){
  center(y,"P O T R E B Y",{245,246,248},24);
  text(115,y+28,"ARCADE FIGHTING SYSTEM   /   DUCK",{255,199,20},10);
 }
 void drawHero(){rect(680,120,500,440,{17,20,26});rect(690,130,480,420,{9,12,18});drawScene(720,220,400,280,arena);drawFighterArt(830,450,0,true,1.8f);drawFighterArt(1030,450,1,false,1.7f);line(925,180,955,490,{255,230,0},2);}
 void drawTitle(){
  drawPaper();drawLogo(95);
  text(115,240,"29 NAMED FIGHTERS. 30 ROSTER SLOTS.",{245,246,248},20);
  text(115,278,"CHOOSE YOUR FIGHTER. WRITE THE LAST PANEL.",{255,199,20},16);
  text(115,333,"A TACTICAL ARCADE FIGHTER BUILT AROUND THREE BUTTONS.",{176,182,191},14);
  text(115,362,"LOCK EIGHT CELLS. WATCH A PROCEDURAL FIGHT UNFOLD.",{176,182,191},14);
  panel(115,415,480,205);
  text(142,455,"01   ARCADE / STORY RUN",{245,246,248},16);
  text(142,493,"02   LOCAL VERSUS",{245,246,248},16);
  text(142,531,"03   TRAINING DOJO",{245,246,248},16);
  text(142,569,"04   FIGHTER GALLERY",{245,246,248},16);
  text(142,600,"1–4: SELECT MODE     ENTER: ARCADE     ESC: QUIT",{255,199,20},12);
  drawHero();
  text(850,590,"WINS  "+std::to_string(wins)+"     LOSSES  "+std::to_string(losses),{245,246,248});
  text(115,666,"ROSTER: 29 NAMED FIGHTERS / 30 SLOTS",{176,182,191});
 }
 void drawSelect(){
  drawPaper();label(34,43,"FIGHTER SELECT / 29 NAMED — 30 SLOTS");
  text(34,72,"P1: ARROWS OR A/D   P2: I/J/K/L   [ ]: ARENA   1-3: CPU   TAB: DAY/NIGHT   ENTER: LOCK IN",{190,196,205});
  text(34,99,"P1  "+std::string(FIGHTERS[p1].name),{255,230,0});
  text(220,99,"P2 / CPU  "+std::string(FIGHTERS[p2].name),{177,145,255});
  constexpr int columns=10,cardWidth=117,cardHeight=136;
  for(int i=0;i<(int)FIGHTERS.size();++i){
   const int col=i%columns,row=i/columns,x=14+col*125,y=122+row*147;
   const Fighter& f=FIGHTERS[static_cast<std::size_t>(i)];
   Color bg={23,26,32};if(i==p1)bg={59,53,27};else if(i==p2)bg={50,41,67};
   rect(x,y,cardWidth,cardHeight,bg);
   rect(x,y,cardWidth,cardHeight,i==p1?Color{255,230,0}:i==p2?Color{177,145,255}:Color{70,75,84},false);
   drawPortrait(x+26,y+3,i);
   text(x+5,y+78,f.name,{245,246,248},12);
   text(x+5,y+96,std::string(f.alias).substr(0,14),f.accent,10);
   text(x+5,y+113,std::string(f.archetype).substr(0,14),{190,196,205},10);
   text(x+5,y+131,"HP "+std::to_string(f.hp)+" P"+std::to_string(f.punch)+" K"+std::to_string(f.kick),{210,214,220},9);
  }
  const int reserveX=14+9*125,reserveY=122+2*147;
  rect(reserveX,reserveY,cardWidth,cardHeight,{16,18,22});
  rect(reserveX,reserveY,cardWidth,cardHeight,{82,88,96},false);
  text(reserveX+24,reserveY+34,"30",{145,151,159},20);
  text(reserveX+7,reserveY+75,"RESERVE SLOT",{180,185,192},10);
  text(reserveX+7,reserveY+97,"NO PROFILE",{122,128,136},10);
  text(reserveX+7,reserveY+120,"NOT SELECTABLE",{122,128,136},9);
  panel(34,576,1204,104);
  text(55,604,"ARENA: "+std::string(ARENAS[arena].name),{245,246,248});
  text(480,604,"CPU: "+std::to_string(cpuDifficulty+1),{190,196,205});
  text(700,604,nightPreset?"NIGHT PRESET":"DAY PRESET",{255,230,0});
  text(55,632,"P1 "+std::string(FIGHTERS[p1].signatureName)+" ["+FIGHTERS[p1].signature+"]",FIGHTERS[p1].accent);
  text(650,632,"P2 "+std::string(FIGHTERS[p2].signatureName)+" ["+FIGHTERS[p2].signature+"]",FIGHTERS[p2].accent);
  text(55,660,"29 ACTIVE FIGHTERS / SLOT 30 RESERVED",{130,137,146},10);
 } void drawPlan(){
  drawPaper();label(52,48,"PROCEDURAL PLAN / 8 CELLS");
  text(52,79,"P = HAND ATTACK     K = FOOT ATTACK     G = GUARD     ENTER = LOCK BOTH PLANS",{60,58,50});
  text(52,128,std::string(player2Local?"PLAYER ONE":"PLAYER")+"  "+std::string(FIGHTERS[p1].name)+"     "+std::to_string(n1)+" / 8",{174,48,37});
  drawInput(52,150,seq1,n1,{238,195,174});
  if(player2Local){
   text(52,275,"PLAYER TWO  "+std::string(FIGHTERS[p2].name)+"     "+std::to_string(n2)+" / 8",{45,78,120});
   drawInput(52,300,seq2,n2,{185,204,222});
  }else{
   panel(52,280,520,94);text(76,317,"CPU TACTICS: ADAPTIVE",{33,33,33});
   text(76,346,"CPU locks a hidden eight-cell plan.",{91,83,73});
  }
  panel(650,126,570,478);
  text(678,162,"PROCEDURAL COMBAT / 60 HZ",{33,33,33});
  text(678,202,"8 CELLS  /  3 ACTIONS  /  BOTH PLANS LOCKED",{125,47,40});
  text(678,240,"EACH CELL: 5–15 SECONDS",{45,75,125});
  text(678,274,"15 PROCEDURAL DECISION PHASES",{59,102,58});
  text(678,308,"HAND: CONTINUOUS CLOSE-RANGE PRESSURE",{33,33,33});
  text(678,342,"FOOT: RANGE CONTROL AND HEAVY CONTACT",{33,33,33});
  text(678,376,"GUARD: BLOCK, RETREAT AND EVADE",{33,33,33});
  text(678,424,"HITBOX × HURTBOX = DAMAGE",{170,53,42});
  text(678,458,"NO CONTACT = NO HEALTH LOSS",{85,77,65});
  text(678,502,"NEIGHBOR CELLS UNLOCK COMBO ROUTES",{33,33,33});
  text(678,536,"P1: Z / X / C     P2: N / M / COMMA",{174,48,37});
  text(678,570,"ENTER: START WHEN BOTH PLANS ARE 8 / 8",{85,77,65});
  text(678,596,"BACKSPACE: REMOVE LAST CHOICE",{85,77,65});
 }
 void drawInput(int x,int y,const std::array<char,10>&s,int n,Color bg){
  for(int i=0;i<8;i++){
   int xx=x+i*61;const char action=i<n?s[static_cast<std::size_t>(i)]:0;
   Color fill=action=='P'?Color{239,195,175}:action=='K'?Color{188,207,229}:action=='G'?Color{202,219,186}:bg;
   rect(xx,y,52,70,fill);rect(xx,y,52,70,{32,32,32},false);
   text(xx+19,y+43,action?std::string(1,action):"-",{35,35,35});
  }
  text(x,y+92,"LOCK ALL 8 CELLS",{96,86,72});
 }
 void drawArenaBackground(){
  const auto& fx=arcadeFx.frame();
  const float zoom=fx.camera_zoom;
  const int stageWidth=std::max(1,static_cast<int>(std::lround(static_cast<float>(W)*zoom)));
  const int stageHeight=std::max(1,static_cast<int>(std::lround(static_cast<float>(H)*zoom)));
  const int stageX=(W-stageWidth)/2+static_cast<int>(std::lround(fx.camera_offset_x));
  const int stageY=(H-stageHeight)/2+static_cast<int>(std::lround(fx.camera_offset_y));
  drawScene(stageX,stageY,stageWidth,stageHeight,arena);
  if(arenaDamageStage>0){
   for(int i=0;i<arenaDamageStage*3;i++){
    const int baseX=180+(i*137)%900;
    const int baseY=515+(i*23)%145;
    const int x=stageX+static_cast<int>(std::lround(static_cast<float>(baseX)*zoom));
    const int y=stageY+static_cast<int>(std::lround(static_cast<float>(baseY)*zoom));
    line(x,y,x+static_cast<int>(std::lround(static_cast<float>(18+(i%3)*8)*zoom)),
         y-static_cast<int>(std::lround(static_cast<float>(9+(i%2)*8)*zoom)),{38,35,38},2);
   }
   if(arenaDamageStage>=2){
    for(int i=0;i<arenaDamageStage;i++){
     const int x=stageX+static_cast<int>(std::lround(static_cast<float>(260+i*370)*zoom));
     const int y=stageY+static_cast<int>(std::lround(static_cast<float>(535+i*11)*zoom));
     circle(x,y,static_cast<int>(std::lround(static_cast<float>(12+i*4)*zoom)),{27,27,30},false);
    }
   }
  }
 }
 void drawScene(int x,int y,int ww,int hh,int id){
  const Arena&a=ARENAS[id];Color sky=a.sky,ground=a.ground,glow=a.glow;
  if(nightPreset){
   sky={sky.r*58/100,sky.g*58/100,sky.b*72/100};
   ground={ground.r*62/100,ground.g*62/100,ground.b*72/100};
   glow={std::min(255,glow.r*112/100),std::min(255,glow.g*105/100),std::min(255,glow.b*125/100)};
  }
  // Shared linear-light material evaluation keeps the native X11 host consistent
  // with the Windows host while leaving combat coordinates and HUD untouched.
  cinematic::LightingEnvironment lighting;
  lighting.ambient=nightPreset?Color{31,35,48}:Color{78,82,88};
  lighting.key_color=glow;
  lighting.key_intensity=nightPreset?0.82F:0.58F;
  lighting.fog_color=sky;
  lighting.fog_density=nightPreset?0.0018F:0.0009F;
  lighting.weather_wetness=nightPreset?0.38F:0.08F;
  const float sceneCenterX=static_cast<float>(x+ww/2);
  const float sceneCenterY=static_cast<float>(y+hh/2);
  const std::array<cinematic::PointLight2D,2> localLights{{
   {{static_cast<float>(x+ww*2/3),static_cast<float>(y+hh/3)},{255,190,112},nightPreset?3.0F:1.2F,220.0F},
   {{static_cast<float>(x+ww/4),static_cast<float>(y+hh/2)},{82,174,220},nightPreset?1.8F:0.7F,170.0F}
  }};
  cinematic::SurfaceInput skyInput;
  skyInput.world_position={sceneCenterX,sceneCenterY};
  skyInput.depth=0.35F;
  skyInput.elevation=0.72F;
  skyInput.seed=0x504F5400U^static_cast<std::uint32_t>(id);
  sky=cinematic::shade_surface(sky,cinematic::SurfacePreset::Concrete,skyInput,
      lighting,{},cinematic::QualityPreset::High).display_color;
  cinematic::SurfaceInput floorInput=skyInput;
  floorInput.world_position={static_cast<float>(x+ww/2),static_cast<float>(y+hh*7/8)};
  floorInput.normal={0.0F,-1.0F};
  floorInput.depth=8.0F;
  floorInput.elevation=-0.12F;
  const auto floorPreset=nightPreset?cinematic::SurfacePreset::WetAsphalt:
      cinematic::SurfacePreset::Asphalt;
  ground=cinematic::shade_surface(ground,floorPreset,floorInput,lighting,
      localLights,cinematic::QualityPreset::High).display_color;
  cinematic::SurfaceInput glowInput=skyInput;
  glowInput.world_position={static_cast<float>(x+ww*4/5),static_cast<float>(y+hh/4)};
  glow=cinematic::shade_surface(glow,cinematic::SurfacePreset::EmissiveLamp,
      glowInput,lighting,localLights,cinematic::QualityPreset::Cinematic).display_color;
  rect(x,y,ww,hh,sky);
  for(int i=0;i<8;i++){int bx=x+i*ww/7;int h=hh*(25+(i*19)%52)/100;rect(bx,y+hh-h,ww/9,h,{sky.r/2,sky.g/2,sky.b/2});for(int j=0;j<3;j++)rect(bx+8+j*18,y+hh-h+12,8,8,glow);}
  const int sunX=x+ww*4/5;
  const int sunY=y+hh/4;
  const Color bloomOuter{glow.r/7,glow.g/7,glow.b/7};
  const Color bloomInner{glow.r/3,glow.g/3,glow.b/3};
  circle(sunX,sunY,std::max(28,hh/7),bloomOuter);
  circle(sunX,sunY,std::max(20,hh/10),bloomInner);
  for(int ray=0;ray<7;ray++){
   const int offset=(ray-3)*std::max(5,ww/42);
   const Color beam{glow.r/9,glow.g/9,glow.b/9};
   line(sunX+offset/3,sunY+hh/9,sunX+offset*2,y+hh*3/4,beam,1);
  }
  circle(sunX,sunY,std::max(16,hh/12),glow,false);
  line(x,y+hh*3/4,x+ww,y+hh*3/4,{24,23,27},3);rect(x,y+hh*3/4,ww,hh/4,ground);
  for(int i=0;i<20;i++){int gx=x+i*ww/19;line(gx,y+hh*3/4,gx-20,y+hh,{ground.r/2,ground.g/2,ground.b/2},1);}
  if(id==1){for(int i=0;i<6;i++)circle(x+50+i*80,y+hh/2+(i%2)*15,4,{255,220,217});}
  if(id==6){for(int i=0;i<8;i++)line(x+i*ww/8,y+hh*3/4,x+i*ww/8+20,y+hh,{240,90,35},3);}
  if(id==7){for(int i=0;i<4;i++)circle(x+ww/5+i*ww/5,y+hh/2,22,{90,165,192},false);}
  if(id==8){for(int i=0;i<7;i++)line(x+i*ww/6,y+hh/3,x+ww/2,y+hh,{240,95,145},1);}
  // Spatially seeded rust, dust and abrasion keep arena wear stable across frames.
  for(int i=0;i<28;i++){
   const int markX=x+(i*173+id*41)%std::max(1,ww);
   const int markY=y+hh*3/4+8+(i*29+id*13)%std::max(1,hh/4-8);
   const auto wear=sample_surface_weathering({static_cast<float>(markX),static_cast<float>(markY)},
                                              0x504F5452U^static_cast<std::uint32_t>(id*131+i));
   if(wear.rust>0.38F)
    line(markX,markY,markX+7+static_cast<int>(wear.rust*13.0F),markY-2,
         {static_cast<unsigned char>(84.0F+wear.rust*72.0F),static_cast<unsigned char>(38.0F+wear.rust*28.0F),20},1);
   if(wear.scratches>0.34F)
    line(markX+2,markY+2,markX+11,markY-3,{112,105,91},1);
   if(wear.dust>0.56F)
    circle(markX+3,markY+4,1,{128,122,105});
  }
 }
 void drawFighterArt(int x,int y,int idx,bool faceRight,float scale){
  const auto idleCount=motionFrameCount(MotionClip::Idle);
  const auto idleFrame=static_cast<std::size_t>(std::fmod(std::max(0.0F,anim)*12.0F,
      static_cast<float>(std::max<std::size_t>(1U,idleCount))));
  const auto pose=sampleFighterMotion(static_cast<std::size_t>(idx),MotionClip::Idle,
                                      idleFrame,faceRight?1:-1);
  drawFighterArt(x,y,idx,faceRight,scale,pose);
 }
 void drawFighterArt(int x,int y,int idx,bool faceRight,float scale,
                     const FighterMotionPose& motionPose){
  const Fighter&f=FIGHTERS[idx];
  const int dir=faceRight?1:-1;
  auto S=[&](int value){return std::max(1,static_cast<int>(static_cast<float>(value)*scale));};
  const Color outline={8,10,14};
  cinematic::LightingEnvironment characterLighting;
  characterLighting.ambient={205,205,211};
  characterLighting.key_color={255,242,218};
  characterLighting.key_intensity=0.14F;
  characterLighting.exposure=0.96F;
  const auto shadeCharacter=[&](Color base,cinematic::SurfacePreset preset){
   cinematic::SurfaceInput sample;
   sample.world_position={static_cast<float>(x),static_cast<float>(y)};
   sample.normal={0.18F,-0.98F};
   sample.view_direction={0.0F,-1.0F};
   sample.depth=0.8F;
   sample.elevation=0.35F;
   sample.seed=0x46494748U^static_cast<std::uint32_t>(idx*131+x);
   return cinematic::shade_surface(base,preset,sample,characterLighting,{},
       cinematic::QualityPreset::Standard).display_color;
  };
  const Color rawSkin=(f.sketch==4||f.sketch==18)?Color{115,125,135}:
                      (f.sketch==6||f.sketch==20||f.sketch==21||f.sketch==28)?Color{54,49,57}:
                      f.sketch==19?Color{126,82,58}:Color{218,180,150};
  const Color skin=shadeCharacter(rawSkin,cinematic::SurfacePreset::Skin);
  const Color cloth=shadeCharacter(f.ink,cinematic::SurfacePreset::Fabric);
  const Color accent=shadeCharacter(f.accent,cinematic::SurfacePreset::PaintedMetal);
  circle(x,y-S(7),S(34),{0,0,0});
  // Frame-driven legs: each limb has its own knee and foot trajectory.
  const MotionPoint leftHip{-13.0F,-29.0F},rightHip{13.0F,-29.0F};
  bone(leftHip,motionPose.left_knee,cloth,22,16);
  bone(motionPose.left_knee,motionPose.left_foot,cloth,17,12);
  bone(rightHip,motionPose.right_knee,cloth,22,16);
  bone(motionPose.right_knee,motionPose.right_foot,cloth,17,12);
  const MotionPoint leftToe{motionPose.left_foot.x+10.0F*static_cast<float>(dir),motionPose.left_foot.y};
  const MotionPoint rightToe{motionPose.right_foot.x+10.0F*static_cast<float>(dir),motionPose.right_foot.y};
  bone(motionPose.left_foot,leftToe,outline,13,9);
  bone(motionPose.right_foot,rightToe,outline,13,9);
  line(pointX(leftToe)-S(3),pointY(leftToe)+S(4),pointX(leftToe)+S(8),pointY(leftToe)+S(4),accent,S(3));
  line(pointX(rightToe)-S(3),pointY(rightToe)+S(4),pointX(rightToe)+S(8),pointY(rightToe)+S(4),accent,S(3));
  // Torso and shoulders.
  poly({{static_cast<short>(x-S(31)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(30)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(37)),static_cast<short>(y-S(28))},{static_cast<short>(x-S(34)),static_cast<short>(y-S(28))}},cloth,true);
  poly({{static_cast<short>(x-S(31)),static_cast<short>(y-S(79))},{static_cast<short>(x-S(51)),static_cast<short>(y-S(59))},{static_cast<short>(x-S(38)),static_cast<short>(y-S(37))},{static_cast<short>(x-S(18)),static_cast<short>(y-S(50))}},outline,true);
  poly({{static_cast<short>(x+S(30)),static_cast<short>(y-S(79))},{static_cast<short>(x+S(50)),static_cast<short>(y-S(59))},{static_cast<short>(x+S(37)),static_cast<short>(y-S(37))},{static_cast<short>(x+S(17)),static_cast<short>(y-S(50))}},outline,true);
  rect(x-S(33),y-S(33),S(67),S(8),accent);
  // Frame-driven arm chains: left and right hand clips are independent.
  const MotionPoint leftShoulder{-28.0F,-66.0F},rightShoulder{28.0F,-66.0F};
  bone(leftShoulder,motionPose.left_elbow,cloth,20,14);
  bone(motionPose.left_elbow,motionPose.left_hand,skin,15,10);
  bone(rightShoulder,motionPose.right_elbow,cloth,20,14);
  bone(motionPose.right_elbow,motionPose.right_hand,skin,15,10);
  circle(pointX(motionPose.left_hand),pointY(motionPose.left_hand),S(10),outline);
  circle(pointX(motionPose.left_hand),pointY(motionPose.left_hand),S(7),accent);
  circle(pointX(motionPose.right_hand),pointY(motionPose.right_hand),S(10),outline);
  circle(pointX(motionPose.right_hand),pointY(motionPose.right_hand),S(7),accent);
  // Head, hair and graphic identity.
  circle(x,y-S(99),S(23),skin);
  rect(x-S(23),y-S(119),S(46),S(12),outline);
  rect(x-S(21),y-S(105),S(42),S(5),outline);
  line(x-S(10),y-S(96),x-S(3),y-S(96),outline,S(3));
  line(x+S(4),y-S(96),x+S(11),y-S(96),outline,S(3));
  switch(f.sketch){
   case 0: // VAYN — helmeted hairline and counter-boxer sash.
    poly({{(short)(x-S(26)),(short)(y-S(111))},{(short)(x-S(17)),(short)(y-S(130))},{(short)(x+S(18)),(short)(y-S(128))},{(short)(x+S(26)),(short)(y-S(111))}},outline,true);
    line(x-S(24),y-S(57),x+S(21),y-S(31),accent,S(8));break;
   case 1: // MORVA — violet cap crest and long side ribbon.
    poly({{(short)(x-S(29)),(short)(y-S(99))},{(short)(x-S(25)),(short)(y-S(133))},{(short)(x+S(25)),(short)(y-S(133))},{(short)(x+S(30)),(short)(y-S(99))}},accent,true);
    line(x+S(19)*dir,y-S(79),x+S(53)*dir,y-S(34),accent,S(5));break;
   case 2: // KAIRO — glasses and narrow scarf.
    circle(x-S(9),y-S(98),S(8),accent,false);circle(x+S(9),y-S(98),S(8),accent,false);line(x-S(1),y-S(98),x+S(1),y-S(98),accent,S(2));line(x,y-S(79),x+S(7)*dir,y-S(29),accent,S(5));break;
   case 3: // VYRA — blue bob and shoulder guard.
    circle(x,y-S(113),S(25),accent);rect(x-S(34),y-S(65),S(18),S(24),accent);rect(x+S(16),y-S(65),S(18),S(24),accent);break;
   case 4: // RUNE — square mechanical head, lit optics.
    rect(x-S(25),y-S(122),S(50),S(43),{105,116,126});rect(x-S(17),y-S(110),S(10),S(8),accent);rect(x+S(7),y-S(110),S(10),S(8),accent);rect(x-S(10),y-S(91),S(20),S(8),outline);break;
   case 5: // BRIX — afro silhouette and chain.
    circle(x,y-S(121),S(30),outline);line(x-S(20),y-S(35),x+S(20),y-S(35),accent,S(4));break;
   case 6: // SHADE — wrapped silhouette with violet edge.
    poly({{(short)(x-S(29)),(short)(y-S(99))},{(short)(x-S(20)),(short)(y-S(134))},{(short)(x+S(25)),(short)(y-S(130))},{(short)(x+S(30)),(short)(y-S(95))}},outline,true);
    line(x-S(12),y-S(96),x+S(12),y-S(96),accent,S(4));line(x+S(20)*dir,y-S(74),x+S(50)*dir,y-S(20),accent,S(6));break;
   case 7: // KREO — low hat and face wrap.
    rect(x-S(33),y-S(125),S(66),S(7),accent);rect(x-S(22),y-S(133),S(44),S(9),outline);rect(x-S(22),y-S(91),S(44),S(8),accent);break;
   case 8: // VEXA — long hair, counter stance.
    circle(x,y-S(117),S(26),{35,27,27});line(x-S(22),y-S(90),x-S(34),y-S(29),outline,S(8));line(x-S(24),y-S(57),x+S(22),y-S(33),accent,S(5));break;
   case 9: // LYRA — bun and side profile.
    circle(x+S(18),y-S(123),S(10),{82,53,34});line(x+S(20),y-S(95),x+S(36),y-S(35),accent,S(5));break;
   case 10: // MARZ — copper hair and glasses.
    circle(x,y-S(119),S(27),{207,96,49});circle(x-S(9),y-S(98),S(8),outline,false);circle(x+S(9),y-S(98),S(8),outline,false);line(x-S(1),y-S(98),x+S(1),y-S(98),outline,S(2));break;
   case 11: // NYX — long dark hair with a sharp side sweep.
    circle(x,y-S(117),S(25),{36,31,39});line(x+S(20)*dir,y-S(109),x+S(36)*dir,y-S(42),outline,S(8));break;
   case 12: // BORO — shaved head and white heavy jacket.
    circle(x,y-S(99),S(24),{215,177,150});rect(x-S(32),y-S(78),S(64),S(42),{225,231,235});rect(x-S(32),y-S(36),S(64),S(5),accent);break;
   case 13: // MAKO — small sunglasses and bright collar.
    circle(x-S(9),y-S(98),S(8),outline);circle(x+S(9),y-S(98),S(8),outline);line(x-S(2),y-S(98),x+S(2),y-S(98),accent,S(2));
    poly({{(short)(x-S(31)),(short)(y-S(79))},{(short)(x-S(17)),(short)(y-S(63))},{(short)(x), (short)(y-S(78))},{(short)(x+S(18)),(short)(y-S(60))},{(short)(x+S(31)),(short)(y-S(79))}},accent,true);break;
   case 14: // SAMBO — white headband and red gloves.
    rect(x-S(27),y-S(124),S(54),S(7),{238,235,221});line(x-S(26),y-S(120),x+S(24),y-S(120),accent,S(3));
    circle(x-S(52),y-S(24),S(11),{222,61,51});circle(x+S(49),y-S(24),S(11),{222,61,51});break;
   case 15: // UTKA — yellow cap and curly hair.
    circle(x,y-S(119),S(28),{98,61,39});rect(x-S(26),y-S(130),S(50),S(10),accent);circle(x-S(18),y-S(118),S(8),{113,70,45});break;
   case 16: // KLOZ — glasses, curls and tool satchel.
    circle(x-S(9),y-S(98),S(8),accent,false);circle(x+S(9),y-S(98),S(8),accent,false);
    line(x-S(1),y-S(98),x+S(1),y-S(98),accent,S(2));circle(x,y-S(124),S(25),{112,79,54});
    rect(x+S(25),y-S(47),S(13),S(22),{136,96,57});break;
   case 17: // ILLIDIA — blue bob and shoulder armor.
    circle(x,y-S(118),S(26),{46,108,178});rect(x-S(37),y-S(67),S(20),S(22),accent);rect(x+S(17),y-S(67),S(20),S(22),accent);break;
   case 18: // HELDUCK — squared mech helmet and lit visor.
    rect(x-S(26),y-S(126),S(52),S(43),{115,124,132});rect(x-S(18),y-S(110),S(12),S(8),accent);
    rect(x+S(6),y-S(110),S(12),S(8),accent);rect(x-S(11),y-S(91),S(22),S(8),outline);break;
   case 19: // BLOB — wide afro, chain and heavy shoulders.
    circle(x,y-S(123),S(31),{25,23,22});line(x-S(21),y-S(34),x+S(21),y-S(34),accent,S(5));
    circle(x-S(51),y-S(24),S(13),accent);circle(x+S(49),y-S(24),S(13),accent);break;
   case 20: // REAPER — hood and long violet scarf.
    poly({{(short)(x-S(30)),(short)(y-S(101))},{(short)(x-S(22)),(short)(y-S(137))},{(short)(x+S(23)),(short)(y-S(137))},{(short)(x+S(31)),(short)(y-S(101))}},accent,true);
    line(x+S(18)*dir,y-S(78),x+S(56)*dir,y-S(26),accent,S(7));break;
   case 21: // NUN — dark robe with narrow eye slit.
    poly({{(short)(x-S(33)),(short)(y-S(101))},{(short)(x-S(25)),(short)(y-S(137))},{(short)(x+S(25)),(short)(y-S(137))},{(short)(x+S(34)),(short)(y-S(101))}},outline,true);
    line(x-S(12),y-S(98),x+S(12),y-S(98),accent,S(4));break;
   case 22: // SAINTSI — long hair and gold headband.
    circle(x,y-S(119),S(27),{78,50,34});line(x-S(23),y-S(122),x+S(23),y-S(122),accent,S(4));
    line(x-S(22),y-S(97),x-S(34),y-S(36),outline,S(7));break;
   case 23: // FRAGILE — tied-back hair and wrap.
    circle(x+S(18),y-S(124),S(10),{110,70,49});line(x+S(22),y-S(99),x+S(37),y-S(50),accent,S(5));
    line(x-S(22),y-S(55),x+S(20),y-S(55),accent,S(4));break;
   case 24: // LUCI — copper hair, glasses and tech collar.
    circle(x,y-S(119),S(27),{193,83,52});circle(x-S(9),y-S(98),S(8),outline,false);
    circle(x+S(9),y-S(98),S(8),outline,false);line(x-S(1),y-S(98),x+S(1),y-S(98),outline,S(2));
    rect(x-S(26),y-S(79),S(52),S(7),accent);break;
   case 25: // KLIPOT — long violet hair and robe.
    circle(x,y-S(117),S(26),{63,40,84});line(x+S(21)*dir,y-S(112),x+S(40)*dir,y-S(30),accent,S(8));
    line(x-S(21)*dir,y-S(110),x-S(39)*dir,y-S(33),accent,S(6));break;
   case 26: // TOOLNG — broad head, reinforced jacket and work belt.
    circle(x,y-S(100),S(25),{190,151,119});rect(x-S(32),y-S(78),S(64),S(42),{222,224,219});
    rect(x-S(32),y-S(39),S(64),S(7),accent);rect(x-S(8),y-S(75),S(16),S(22),{91,94,88});break;
   case 27: // REAPERCRIPPLE — sunglasses and vivid raised collar.
    circle(x-S(9),y-S(98),S(8),outline);circle(x+S(9),y-S(98),S(8),outline);
    poly({{(short)(x-S(31)),(short)(y-S(79))},{(short)(x-S(17)),(short)(y-S(61))},{(short)x,(short)(y-S(78))},
          {(short)(x+S(18)),(short)(y-S(60))},{(short)(x+S(31)),(short)(y-S(79))}},accent,true);break;
   case 28: // OPLAGUE — green hood and mask.
    poly({{(short)(x-S(31)),(short)(y-S(101))},{(short)(x-S(25)),(short)(y-S(136))},{(short)(x+S(25)),(short)(y-S(136))},{(short)(x+S(31)),(short)(y-S(101))}},outline,true);
    rect(x-S(19),y-S(103),S(38),S(12),{103,133,88});line(x-S(12),y-S(97),x+S(12),y-S(97),accent,S(3));break;
  }
  rect(x-S(5),y-S(29),S(10),S(8),accent);
 }

 void drawProceduralFighter(int centerX,int baseline,int fighterIndex,bool faceRight,
                            const ProceduralPose& pose,float scale){
  const Fighter& fighter=FIGHTERS[static_cast<std::size_t>(fighterIndex)];
  const int direction=faceRight?1:-1;
  const auto S=[&](float value){return std::max(1,static_cast<int>(std::lround(value*scale)));};
  const auto point=[&](PosePoint value){
   return std::pair<int,int>{centerX+static_cast<int>(std::lround(value.x*scale*direction)),
                             baseline+static_cast<int>(std::lround(value.y*scale))};
  };
  const Color outline={7,9,13};
  cinematic::LightingEnvironment characterLighting;
  characterLighting.ambient={205,205,211};
  characterLighting.key_color={255,242,218};
  characterLighting.key_intensity=0.14F;
  characterLighting.exposure=0.96F;
  const auto shadeCharacter=[&](Color base,cinematic::SurfacePreset preset){
   cinematic::SurfaceInput sample;
   sample.world_position={static_cast<float>(centerX),static_cast<float>(baseline)};
   sample.normal={0.18F,-0.98F};
   sample.view_direction={0.0F,-1.0F};
   sample.depth=0.8F;
   sample.elevation=0.35F;
   sample.seed=0x46494748U^static_cast<std::uint32_t>(fighterIndex*131+centerX);
   return cinematic::shade_surface(base,preset,sample,characterLighting,{},
       cinematic::QualityPreset::Standard).display_color;
  };
  const Color rawSkin=fighter.sketch==4?Color{116,128,139}:
                      fighter.sketch==6?Color{31,27,42}:Color{218,180,150};
  const Color skin=shadeCharacter(rawSkin,cinematic::SurfacePreset::Skin);
  const Color cloth=shadeCharacter(fighter.ink,cinematic::SurfacePreset::Fabric);
  const Color accent=shadeCharacter(fighter.accent,cinematic::SurfacePreset::PaintedMetal);
  XSetForeground(d,gc,color({0,0,0}));
  XFillArc(d,w,gc,centerX-S(34),baseline-S(8),static_cast<unsigned int>(S(68)),
           static_cast<unsigned int>(S(13)),0,360*64);
  const auto bone=[&](PosePoint from,PosePoint to,Color fill,int width){
   const auto a=point(from),b=point(to);
   line(a.first,a.second,b.first,b.second,outline,width+S(5));
   line(a.first,a.second,b.first,b.second,fill,width);
  };
  const auto joint=[&](PosePoint at,Color fill,int radius){
   const auto p=point(at);
   circle(p.first,p.second,S(radius+2),outline);
   circle(p.first,p.second,S(radius),fill);
  };
  // Rear limbs are drawn first so the torso and forward limbs stay readable.
  bone(pose.hip,pose.rear_knee,cloth,S(13));
  bone(pose.rear_knee,pose.rear_foot,outline,S(11));
  joint(pose.rear_knee,cloth,7);
  bone(pose.shoulder,pose.rear_elbow,cloth,S(11));
  bone(pose.rear_elbow,pose.rear_hand,skin,S(9));
  joint(pose.rear_elbow,accent,6);
  joint(pose.rear_hand,accent,8);
  bone(pose.hip,pose.shoulder,cloth,S(29));
  const auto shoulder=point(pose.shoulder);
  const auto hip=point(pose.hip);
  line(shoulder.first,shoulder.second,hip.first,hip.second,accent,S(3));
  const auto beltA=point({-27.0F,-39.0F});
  const auto beltB=point({27.0F,-39.0F});
  line(beltA.first,beltA.second,beltB.first,beltB.second,accent,S(6));
  bone(pose.shoulder,pose.front_elbow,cloth,S(13));
  bone(pose.front_elbow,pose.front_hand,skin,S(10));
  joint(pose.front_elbow,accent,7);
  joint(pose.front_hand,accent,9);
  bone(pose.hip,pose.front_knee,cloth,S(14));
  bone(pose.front_knee,pose.front_foot,outline,S(12));
  joint(pose.front_knee,cloth,7);
  const auto head=point(pose.head);
  circle(head.first,head.second,S(19),outline);
  circle(head.first,head.second,S(16),skin);
  if(fighter.sketch==4){
   rect(head.first-S(18),head.second-S(16),S(36),S(34),{116,128,139});
   rect(head.first-S(12),head.second-S(5),S(7),S(5),accent);
   rect(head.first+S(5),head.second-S(5),S(7),S(5),accent);
  }else if(fighter.sketch==1||fighter.sketch==3||fighter.sketch==6||fighter.sketch==8||fighter.sketch==10||fighter.sketch==11){
   circle(head.first,head.second-S(10),S(18),fighter.sketch==10?Color{207,96,49}:outline);
   if(fighter.sketch==1)rect(head.first-S(18),head.second-S(17),S(36),S(8),accent);
   if(fighter.sketch==6)line(head.first-S(12),head.second,head.first+S(12),head.second,accent,S(4));
   if(fighter.sketch==8||fighter.sketch==11)line(head.first-S(13),head.second-S(3),head.first-S(21),head.second+S(31),outline,S(6));
  }else{
   line(head.first-S(15),head.second-S(10),head.first+S(15),head.second-S(10),outline,S(7));
   if(fighter.sketch==7)line(head.first-S(26),head.second-S(19),head.first+S(26),head.second-S(19),accent,S(5));
   if(fighter.sketch==5)circle(head.first,head.second-S(10),S(22),outline);
  }
  line(head.first-S(7),head.second+S(2),head.first-S(2),head.second+S(2),outline,S(2));
  line(head.first+S(3),head.second+S(2),head.first+S(8),head.second+S(2),outline,S(2));
 }
 void drawCombatFighter(int x,int baseline,int fighterIndex,bool faceRight,
                        const FighterCombatState& state,CombatAction action,
                        std::uint8_t comboLength,AnimationPlayer& animation,
                        const ProceduralPose& proceduralPose,float fallbackScale){
  (void)animation.play(clipForCombatMotion(
      state.motion,action,comboLength,state.special_attack,state.ultimate_attack));
  const MotionClip clip=motionClipForCombat(
      state.motion,state.attack_action,state.attack_side,comboLength,
      state.special_attack,state.ultimate_attack);
  const std::size_t count=std::max<std::size_t>(1U,motionFrameCount(clip));
  std::size_t frameIndex=0U;
  if(state.motion==CombatMotion::Attacking&&state.attack_total_ticks>0){
   const int elapsed=std::clamp(state.attack_elapsed_ticks,0,state.attack_total_ticks-1);
   frameIndex=std::min(count-1U,
      static_cast<std::size_t>(elapsed)*count/static_cast<std::size_t>(state.attack_total_ticks));
  }else if(state.motion==CombatMotion::JumpStarting){
   const int elapsed=std::max(0,state.jump_elapsed_ticks);
   frameIndex=std::min(count-1U,static_cast<std::size_t>(elapsed)*count/5U);
  }else if(state.motion==CombatMotion::Jumping){
   const int total=std::max(1,state.jump_total_ticks);
   const int flightStart=5;
   const int landingStart=std::max(flightStart,total-4);
   const int flightDuration=std::max(1,landingStart-flightStart);
   const int elapsed=std::max(0,state.jump_elapsed_ticks-flightStart);
   frameIndex=std::min(count-1U,static_cast<std::size_t>(elapsed)*count/
                       static_cast<std::size_t>(flightDuration));
  }else if(state.motion==CombatMotion::JumpLanding){
   const int total=std::max(1,state.jump_total_ticks);
   const int landingStart=std::max(0,total-4);
   const int elapsed=std::max(0,state.jump_elapsed_ticks-landingStart);
   frameIndex=std::min(count-1U,static_cast<std::size_t>(elapsed)*count/4U);
  }else if(state.motion==CombatMotion::Falling||state.motion==CombatMotion::Hitstun){
   const int recovery=std::max(0,state.stun_ticks);
   frameIndex=std::min(count-1U,count-1U-
      std::min(count-1U,static_cast<std::size_t>(recovery/3)));
  }else if(state.motion==CombatMotion::Recovering){
   const int total=std::max(1,state.recovery_total_ticks);
   const int elapsed=std::clamp(state.recovery_elapsed_ticks-1,0,total-1);
   frameIndex=std::min(count-1U,static_cast<std::size_t>(elapsed)*(count-1U)/
                       static_cast<std::size_t>(std::max(1,total-1)));
  }else if(state.motion==CombatMotion::Knockout){
   frameIndex=count-1U;
  }else{
   const float rate=motionProfileForFighter(static_cast<std::size_t>(fighterIndex)).cadence;
   const float frameClock=std::max(0.0F,anim)*12.0F*rate;
   frameIndex=static_cast<std::size_t>(frameClock)%count;
  }
  if(animation.productionReady()){
   const SpriteFrame* currentFrame=animation.currentFrame();
   if(currentFrame){
    const auto orient=[faceRight](const SpriteFrame& source,bool& flip){
     SpriteFrame frame=source;
     flip=false;
     if(!faceRight){
      if(frame.left_x>=0&&frame.left_y>=0){frame.x=frame.left_x;frame.y=frame.left_y;}
      else flip=true;
     }
     return frame;
    };
    bool currentFlip=false;
    const SpriteFrame current=orient(*currentFrame,currentFlip);
    const int spriteWidth=std::max(1,static_cast<int>(std::lround(current.width*fallbackScale)));
    const int spriteHeight=std::max(1,static_cast<int>(std::lround(current.height*fallbackScale)));
    bool drawn=false;
    const SpriteFrame* previousFrame=animation.previousFrame();
    if(animation.transitioning()&&previousFrame){
     bool previousFlip=false;
     const SpriteFrame previous=orient(*previousFrame,previousFlip);
     if(previousFlip==currentFlip){
      drawn=combatSpriteAtlas.drawBlended(
          w,gc,previous,current,x,baseline,spriteWidth,spriteHeight,
          animation.transitionProgress(),currentFlip);
     }
    }
    if(!drawn){
     drawn=combatSpriteAtlas.drawScaled(
         w,gc,current,x,baseline,spriteWidth,spriteHeight,currentFlip);
    }
    if(drawn)return;
   }
  }
  drawProceduralFighter(x,baseline,fighterIndex,faceRight,proceduralPose,fallbackScale);
 }

 void drawCombatInspector(){
  const CombatDebugSnapshot snapshot=proceduralCombat.debug_snapshot();
  const auto drawBox=[&](const CombatDebugRect& box,Color color){
   if(box.right<=box.left||box.top<=box.bottom)return;
   rect(box.left,505-box.top,box.right-box.left,box.top-box.bottom,color,false);
  };
  for(const auto& fighter:snapshot.fighters){
   drawBox(fighter.pushbox,{255,205,65});
   for(const auto& hurtbox:fighter.hurtboxes)
    drawBox(hurtbox,{65,215,245});
   if(fighter.hitbox_active)drawBox(fighter.hitbox,{255,82,75});
  }

  rect(24,164,600,118,{13,17,25});
  rect(24,164,600,118,{255,214,0},false);
  text(42,188,"COMBAT INSPECTOR  /  F3 TO HIDE",{255,214,0},13);
  text(42,211,"TICK "+std::to_string(snapshot.authoritative_tick)+
       "   CELL "+std::to_string(snapshot.cell_index+1)+"/8"+
       "   PROC "+std::to_string(snapshot.procedure_index+1)+"/"+
       std::to_string(snapshot.procedures_per_cell)+
       "   HITSTOP "+std::to_string(snapshot.hitstop_ticks),{230,235,242},11);
  const auto phaseName=[](CombatAttackPhase phase)->const char*{
   switch(phase){
    case CombatAttackPhase::Startup:return "STARTUP";
    case CombatAttackPhase::Active:return "ACTIVE";
    case CombatAttackPhase::Recovery:return "RECOVERY";
    case CombatAttackPhase::None:return "NEUTRAL";
   }
   return "UNKNOWN";
  };
  const auto& first=snapshot.fighters[0];
  const auto& second=snapshot.fighters[1];
  text(42,235,"P1 "+first.name+"  "+ProceduralCombat::action_name(first.selected_action)+
       " / "+phaseName(first.attack_phase)+" / "+motionName(first.motion)+
       "   HP "+std::to_string(first.health)+"/"+std::to_string(first.max_health),
       {246,246,246},11);
  text(42,256,"P2 "+second.name+"  "+ProceduralCombat::action_name(second.selected_action)+
       " / "+phaseName(second.attack_phase)+" / "+motionName(second.motion)+
       "   HP "+std::to_string(second.health)+"/"+std::to_string(second.max_health),
       {246,246,246},11);
  text(42,274,"HITBOX  /  HEAD-TORSO-LEGS HURTBOXES  /  PUSHBOX",{255,100,90},9);
 }
 void drawFight(){
  drawArenaBackground();
  const auto& effects=arcadePresentation.frame();
  const float zoom=std::clamp(effects.camera_zoom,0.97f,1.065f);
  const auto cameraX=[&](float x){return static_cast<int>(std::lround(640.0f+(x-640.0f)*zoom+effects.camera_offset_x));};
  const auto cameraY=[&](float y){return static_cast<int>(std::lround(505.0f+(y-505.0f)*zoom+effects.camera_offset_y));};
  const auto& one=proceduralCombat.player_one();
  const auto& two=proceduralCombat.player_two();
  const FxVec2 camera=proceduralEffects.camera_offset();
  const int cameraX=static_cast<int>(std::lround(camera.x));
  const int cameraY=static_cast<int>(std::lround(camera.y));
  const int renderCell=std::clamp(proceduralCombat.current_cell(),0,7);
  const auto renderCellIndex=static_cast<std::size_t>(renderCell);
  const std::uint8_t comboOne=one.motion==CombatMotion::Attacking?plannedComboLength(combatPlanOne,renderCell):std::uint8_t{0};
  const std::uint8_t comboTwo=two.motion==CombatMotion::Attacking?plannedComboLength(combatPlanTwo,renderCell):std::uint8_t{0};
  drawSecondaryTrail(capeOne,FIGHTERS[p1].accent);
  drawSecondaryTrail(capeTwo,FIGHTERS[p2].accent);
  drawCombatFighter(one.x+(int)(shake*((cell%2)?1:-1))+cameraX,
      505-one.jump_height+cameraY,p1,one.facing>0,one,
      combatPlanOne[renderCellIndex],comboOne,combatSpritePlayerOne,
      proceduralPosePlayerOne.pose(),2.15f);
  drawCombatFighter(two.x+(int)(shake*((cell%2)?-1:1))+cameraX,
      505-two.jump_height+cameraY,p2,two.facing>0,two,
      combatPlanTwo[renderCellIndex],comboTwo,combatSpritePlayerTwo,
      proceduralPosePlayerTwo.pose(),2.15f);
  if(hitFlash>0){rect(0,0,W,H,{255,246,224},false);hitFlash*=.78f;}
  for(const auto& particle:proceduralEffects.particles()){
   const float fade=std::clamp(particle.alpha,0.0F,1.0F);
   auto channel=[fade](unsigned char value){
    return static_cast<unsigned char>(std::clamp(static_cast<float>(value)*fade,0.0F,255.0F));
   };
   Color tint{};
   switch(particle.kind){
   case FxParticleKind::Dust:tint={channel(179),channel(164),channel(137)};break;
   case FxParticleKind::Impact:tint={channel(255),channel(225),channel(185)};break;
   case FxParticleKind::Debris:tint={channel(174),channel(92),channel(54)};break;
   case FxParticleKind::GuardSpark:tint={channel(160),channel(211),channel(255)};break;
   }
   circle(static_cast<int>(std::lround(particle.position.x))+cameraX,
          static_cast<int>(std::lround(particle.position.y))+cameraY,
          std::max(1,static_cast<int>(std::ceil(particle.radius))),tint);
  }
  particles.erase(std::remove_if(particles.begin(),particles.end(),[](auto&p){return p.life<=0;}),particles.end());
  if(debugOverlay)drawCombatInspector();
  rect(30,22,550,62,{20,22,28});rect(700,22,550,62,{20,22,28});
  drawPortrait(40,27,p1);drawPortrait(705,27,p2);
  text(116,48,FIGHTERS[p1].name,{255,255,246});text(780,48,FIGHTERS[p2].name,{255,255,246});
  bar(116,58,436,hp1,maxHp(p1),false);bar(780,58,436,hp2,maxHp(p2),true);
  const int p1GuardWidth=436*std::clamp(one.guard_pressure,0,one.guard_pressure_limit)/
      std::max(1,one.guard_pressure_limit);
  const int p2GuardWidth=436*std::clamp(two.guard_pressure,0,two.guard_pressure_limit)/
      std::max(1,two.guard_pressure_limit);
  rect(116,76,436,4,{42,42,42});rect(116,76,p1GuardWidth,4,{255,214,0});
  rect(780,76,436,4,{42,42,42});rect(780+436-p2GuardWidth,76,p2GuardWidth,4,{255,214,0});
  text(116,94,"GUARD PRESSURE",{255,214,0},9);
  text(1117,94,"GUARD PRESSURE",{255,214,0},9);
  text(585,55,"CELL",{245,246,248});text(615,80,std::to_string(cell+1)+" / 8",{255,230,0});
  text(560,111,"PROC "+std::to_string(std::max(1,proceduralCombat.current_procedure()+1))+" / 15",{255,255,255});
  const int duration=std::max(1,proceduralCombat.current_cell_duration_ticks());
  const int elapsed=proceduralCombat.current_cell_elapsed_ticks();
  rect(490,124,300,12,{45,45,45});rect(490,124,300*std::min(duration,elapsed)/duration,12,{255,230,0});
  text(525,157,"CELL WINDOW "+std::to_string(proceduralCombat.current_cell_duration_seconds())+" SEC",{255,255,255});
  text(50,590,std::string("P1 ")+motionName(one.motion)+"  /  P2 "+motionName(two.motion),{255,255,255});
  panel(30,625,1220,62);
  for(int i=0;i<8;i++){
   const int x=52+i*146;
   const Color slotColor=i==cell?Color{197,49,39}:i<cell?Color{172,195,149}:Color{224,213,192};
   rect(x,638,128,34,slotColor);rect(x,638,128,34,{33,31,29},false);
   const std::string leftCode(1,ProceduralCombat::action_code(combatPlanOne[static_cast<std::size_t>(i)]));
   const std::string rightCode(1,ProceduralCombat::action_code(combatPlanTwo[static_cast<std::size_t>(i)]));
   text(x+12,660,std::to_string(i+1)+"  "+leftCode+" / "+rightCode,
        i==cell?Color{255,255,245}:Color{34,33,31});
  }
  text(48,610,log.empty()?"PROCEDURAL ROUND":log.back(),{255,255,255});
  if(paused){rect(400,270,480,145,{243,233,212});rect(400,270,480,145,{27,27,28},false);center(325,"PAUSED",{28,28,28});center(365,"ENTER OR ESC TO RESUME",{90,80,68});}
 }
 void bar(int x,int y,int ww,int hp,int max,bool reverse){rect(x,y,ww,14,{60,54,49});int n=ww*std::max(0,hp)/max;if(reverse)rect(x+ww-n,y,n,14,{223,72,52});else rect(x,y,n,14,{223,72,52});}
 void drawResult(){drawPaper();center(100,"THE LAST PANEL",{33,32,32});center(150,p1Won?"PLAYER ONE WINS":"PLAYER TWO WINS",{181,47,39});center(205,FIGHTERS[p1Won?p1:p2].name,{30,30,30});panel(270,250,740,270);text(320,300,"FINAL SCORE",{32,32,32});text(320,355,FIGHTERS[p1].name+std::string("  ")+std::to_string(hp1),{35,35,35});text(320,400,FIGHTERS[p2].name+std::string("  ")+std::to_string(hp2),{35,35,35});text(320,465,"ARENA FINISHER: "+std::string(ARENAS[arena].finisher),{173,47,39});text(320,493,"WINS "+std::to_string(wins)+"    LOSSES "+std::to_string(losses),{75,68,59});text(320,520,mode==Mode::Arcade?"STORY STAGE "+std::to_string(storyStage+1)+" / 9":"LOCAL MATCH",{75,68,59});center(600,"[ENTER] CONTINUE / REMATCH     [ESC] MAIN MENU",{30,30,30});}
 void drawTraining(){
  drawPaper();label(52,54,"TRAINING DOJO / MOVE LAB");
  panel(50,100,1180,520);
  text(90,153,"ALL 29 NAMED FIGHTERS SHARE A THREE-BUTTON CORE.",{245,246,248});
  text(90,202,"P  ->  JAB / TWO-HIT RHYTHM",{255,230,0});
  text(90,245,"K  ->  LOW KICK / SWEEP & STRIKE",{177,145,255});
  text(90,288,"G  ->  GUARD / JUST-GUARD COUNTER",{245,246,248});
  text(90,354,"ROUTES",{255,230,0});
  text(90,392,"PKK    AERIAL DIVE          3 INPUTS / 230 BASE DAMAGE",{190,196,205});
  text(90,428,"PKPK   POLYSYLLABIC BARRAGE 4 INPUTS / 340 BASE DAMAGE",{190,196,205});
  text(90,488,"MORA: phase-shift evasions and close-range guard reflect.",{177,145,255});
  text(90,526,"IVAN: stronger two-input links and a low-health last stand; each fighter has a unique signature.",{255,230,0});
  text(90,558,"PLAN INPUT: P1 Z/X/C    LOCAL P2 N/M/COMMA",{255,230,0});
  text(90,590,"ENTER: TEST MATCH    ESC: BACK",{245,246,248});
 }
 void drawGallery(){
  drawPaper();label(34,43,"CHARACTER ARCHIVE / 29 NAMED FIGHTERS");
  text(34,72,"14 ORIGINAL FIGHTERS + 15 NEW ATLAS FIGHTERS / SLOT 30 RESERVED",{190,196,205});
  constexpr int columns=10;
  for(int i=0;i<(int)FIGHTERS.size();++i){
   const int col=i%columns,row=i/columns,x=14+col*125,y=105+row*188;
   const Fighter& f=FIGHTERS[static_cast<std::size_t>(i)];panel(x,y,117,178);
   bool artDrawn=false;
   if(static_cast<std::size_t>(i)>=kOriginalFighterCount&&combatSpriteAtlas.loaded())
    artDrawn=combatSpriteAtlas.drawScaled(w,gc,poseFrameForSlot(static_cast<std::size_t>(i)-kOriginalFighterCount),x+58,y+103,78,88,false);
   else if(static_cast<std::size_t>(i)<kOriginalFighterCount){drawPortrait(x+26,y+7,i);artDrawn=true;}
   if(!artDrawn)drawPortrait(x+26,y+7,i);
   text(x+5,y+119,f.name,{245,246,248},12);
   text(x+5,y+138,std::string(f.alias).substr(0,14),f.accent,10);
   text(x+5,y+155,std::string(f.archetype).substr(0,14),{190,196,205},9);
   text(x+5,y+173,std::string(f.signatureName).substr(0,14),f.accent,9);
  }
  center(690,"ESC: BACK TO MAIN MENU",{245,246,248});
 } void render(){switch(screen){case Screen::Title:drawTitle();break;case Screen::Select:drawSelect();break;case Screen::Plan:drawPlan();break;case Screen::Fight:drawFight();break;case Screen::Result:drawResult();break;case Screen::Training:drawTraining();break;case Screen::Gallery:drawGallery();break;}drawMusicStatus();XFlush(d);}
 void selectKey(KeySym k){
  auto step=[&](int&index,int delta){index=(index+delta+(int)FIGHTERS.size())%(int)FIGHTERS.size();};
  if(k==XK_Left||k==XK_a||k==XK_A)step(p1,-1);
  else if(k==XK_Right||k==XK_d||k==XK_D)step(p1,1);
  else if(k==XK_Up||k==XK_w||k==XK_W)step(p1,-10);
  else if(k==XK_Down||k==XK_s||k==XK_S)step(p1,10);
  else if(k==XK_j||k==XK_J)step(p2,-1);
  else if(k==XK_l||k==XK_L)step(p2,1);
  else if(k==XK_i||k==XK_I)step(p2,-10);
  else if(k==XK_k||k==XK_K)step(p2,10);
  else if(k==XK_bracketleft)arena=(arena+8)%9;
  else if(k==XK_bracketright)arena=(arena+1)%9;
  else if(k==XK_1)cpuDifficulty=0;
  else if(k==XK_2)cpuDifficulty=1;
  else if(k==XK_3)cpuDifficulty=2;
  else if(k==XK_Tab)nightPreset=!nightPreset;
  else if(k==XK_Return){if(mode!=Mode::Versus&&p2==p1)p2=(p1+1)%(int)FIGHTERS.size();player2Local=mode==Mode::Versus;initFight();}
 }
 void addInput(int who,PlannerButton button){
  auto& n=who==1?n1:n2;auto& sequence=who==1?seq1:seq2;
  if(n>=8)return;
  sequence[static_cast<std::size_t>(n++)]=combatActionCodeForPlannerButton(button);
  lastPlanner=who;
 }
 void planKey(KeySym k){
  if(k==XK_Escape){screen=Screen::Select;return;}
  if(k==XK_BackSpace){
   if(lastPlanner==2&&player2Local&&n2>0)--n2;
   else if(n1>0)--n1;
   else if(player2Local&&n2>0)--n2;
   return;
  }
  if(k==XK_Return){if(n1==8&&(!player2Local||n2==8))startResolution();return;}
  if(k==XK_z||k==XK_Z)addInput(1,PlannerButton::Hand);
  else if(k==XK_x||k==XK_X)addInput(1,PlannerButton::Foot);
  else if(k==XK_c||k==XK_C)addInput(1,PlannerButton::Guard);
  else if(player2Local&&(k==XK_n||k==XK_N))addInput(2,PlannerButton::Hand);
  else if(player2Local&&(k==XK_m||k==XK_M))addInput(2,PlannerButton::Foot);
  else if(player2Local&&(k==XK_comma||k==XK_less))addInput(2,PlannerButton::Guard);
 }
 void handle(KeySym k){switch(screen){case Screen::Title:if(k==XK_1||k==XK_Return){mode=Mode::Arcade;storyStage=0;arena=0;p2=(p1+1)%(int)FIGHTERS.size();screen=Screen::Select;}else if(k==XK_2){mode=Mode::Versus;storyStage=0;screen=Screen::Select;}else if(k==XK_3)screen=Screen::Training;else if(k==XK_4)screen=Screen::Gallery;else if(k==XK_Escape)running=false;break;case Screen::Select:selectKey(k);break;case Screen::Plan:planKey(k);break;case Screen::Fight:
  // The eight-cell plans are locked before the round. Combat is fully
  // procedural; there are no additional live P/K/G inputs during resolution.
  if(k==XK_F3)debugOverlay=!debugOverlay;
  else if(k==XK_Escape)paused=!paused;
  else if(paused&&k==XK_Return)paused=false;
  break;case Screen::Result:if(k==XK_Return){if(mode==Mode::Arcade&&p1Won){if(storyStage<8){storyStage++;arena=storyStage;p2=(p1+1+storyStage)%(int)FIGHTERS.size();initFight();}else{screen=Screen::Title;titleMessage="STORY CLEARED — ENTER TO PLAY AGAIN";}}else initFight();}else if(k==XK_Escape)screen=Screen::Title;break;case Screen::Training:if(k==XK_Return){mode=Mode::Training;player2Local=false;screen=Screen::Select;}else if(k==XK_Escape)screen=Screen::Title;break;case Screen::Gallery:if(k==XK_Escape)screen=Screen::Title;break;}}
 bool running=true;
 void tick(){
  const auto now=Clock::now();
  const double rawDt=std::chrono::duration<double>(now-last).count();
  last=now;
  // Never let a window stall turn into an unbounded simulation catch-up.
  const double frameDt=std::clamp(rawDt,0.0,0.25);
  anim+=static_cast<float>(frameDt);
  shake*=std::exp(-8.0F*static_cast<float>(frameDt));
  if(shake<0.1F)shake=0.0F;
  if(screen==Screen::Fight&&!paused){
   proceduralCombat.advance(frameDt);
   presentationTick=proceduralCombat.debug_snapshot().authoritative_tick;
   (void)arcadePresentation.advance_to(presentationTick);
   syncProceduralCombat();
   const std::uint64_t previousFxTick=proceduralEffects.simulation_tick();
   proceduralEffects.advance(frameDt);
   const std::uint64_t steppedTicks=proceduralEffects.simulation_tick()-previousFxTick;
   const auto& one=proceduralCombat.player_one();
   const auto& two=proceduralCombat.player_two();
   const auto windFor=[](const FighterCombatState& state){
    const float strength=state.motion==CombatMotion::Advancing?68.0F:
                         state.motion==CombatMotion::Retreating?42.0F:10.0F;
    return FxVec2{-static_cast<float>(state.facing)*strength,0.0F};
   };
   for(std::uint64_t fxTick=0U;fxTick<steppedTicks;++fxTick){
    capeOne.step({static_cast<float>(one.x-one.facing*30),475.0F-static_cast<float>(one.jump_height)},
                 windFor(one),{0.0F,118.0F});
    capeTwo.step({static_cast<float>(two.x-two.facing*30),475.0F-static_cast<float>(two.jump_height)},
                 windFor(two),{0.0F,118.0F});
    if((proceduralEffects.simulation_tick()-steppedTicks+fxTick+1U)%9U==0U){
     if(one.motion==CombatMotion::Advancing||one.motion==CombatMotion::Retreating)
      proceduralEffects.emit_burst({static_cast<float>(one.x),495.0F-static_cast<float>(one.jump_height)},
                                    2U,FxParticleKind::Dust,0.55F);
     if(two.motion==CombatMotion::Advancing||two.motion==CombatMotion::Retreating)
      proceduralEffects.emit_burst({static_cast<float>(two.x),495.0F-static_cast<float>(two.jump_height)},
                                    2U,FxParticleKind::Dust,0.55F);
    }
   }
   updateCombatSpritePlayers(frameDt);
   arcadeFx.advance(frameDt);
  }
  if(screen==Screen::Fight&&paused){panel(420,285,440,120);text(575,330,"PAUSED",{30,30,30});text(485,365,"ENTER: RESUME  /  ESC: RESUME",{80,70,60});}
 }
 public:
  int selfTest(){
   if(FIGHTERS.size()!=29||ARENAS.size()!=9||kRosterCapacity!=30)return 1;
   if(std::string(FIGHTERS[0].name)!="Ivan"||std::string(FIGHTERS[1].name)!="Mora")return 2;
   const std::array<const char*,15> addedNames={"SAMBO","UTKA","KLOZ","ILLIDIA","HELLDUCK","BLOB","REAPER","NUN","SAINTSI","FRAGILE","LUCI","KLIPOT","TOOLNG","REAPERCRIPPLE","OPLAGUE"};
   for(std::size_t i=0;i<addedNames.size();++i)
    if(std::string(FIGHTERS[kOriginalFighterCount+i].name)!=addedNames[i])return 28;
   if(combatAnimationCatalog.fighterCount()!=FIGHTERS.size())return 29;
#ifndef POTREBY_ENABLE_AUTHORED_ANIMATIONS
   for(std::size_t i=0;i<kOriginalFighterCount;++i)
    if(combatAnimationCatalog.hasClip(i,AnimationClip::ReadyPose))return 30;
#endif
   for(std::size_t i=kOriginalFighterCount;i<FIGHTERS.size();++i)
    if(!combatAnimationCatalog.hasClip(i,AnimationClip::ReadyPose))return 31;
   for(std::size_t i=0;i<FIGHTERS.size();++i){
    for(std::size_t j=i+1;j<FIGHTERS.size();++j){if(std::string(FIGHTERS[i].name)==FIGHTERS[j].name||std::string(FIGHTERS[i].signature)==FIGHTERS[j].signature)return 21;}
    if(std::char_traits<char>::length(FIGHTERS[i].signature)<3||std::char_traits<char>::length(FIGHTERS[i].signature)>5||std::char_traits<char>::length(FIGHTERS[i].desperation)!=5)return 22;
   }
   const char* expectedArenas[]={"FACTORY YARD","NIGHT BRIDGE","ARCADE HALL","HARBOR CRANE","UNDERGROUND RING","TOWER ROOFTOP","NEON DOCK","16-BIT ROOFTOP","METRO DEPOT"};
   for(std::size_t i=0;i<ARENAS.size();++i)if(std::string(ARENAS[i].name)!=expectedArenas[i])return 3;
   std::array<char,10>s={'P','K','P','K','G','K','P','P','K','G'};
   auto moves=resolve(s,0,FIGHTERS[0].hp);
   if(moves.size()!=8||moves[0].code!="PKP"||moves[1].code!="K"||moves[2].code!="GK")return 4;
   std::array<char,10>g{};g.fill('G');
   auto guards=resolve(g,0,FIGHTERS[0].hp);
   for(const auto&m:guards)if(m.kind!=0)return 5;
   std::array<char,10>overflow={'P','K','G','P','K','G','P','K','G','P'};
   if(resolve(overflow,0,FIGHTERS[0].hp).size()!=8)return 6;
   std::array<char,10>spam={'P','P','P','P','K','G','P','K','G','P'};
   auto overheated=resolve(spam,0,FIGHTERS[0].hp);
   if(overheated.size()!=8||overheated[1].spamPenalty==0||overheated[1].damage>=overheated[0].damage)return 7;
   std::array<char,10>fake={'F','P','K','P','G','K','P','K','G','P'};
   auto feint=resolve(fake,0,FIGHTERS[0].hp);
   if(feint[0].kind!=6||!feint[0].fakeOut)return 8;
   for(int who=0;who<(int)FIGHTERS.size();who++){
    std::array<char,10>signatureInput{};
    const int sigLen=static_cast<int>(std::char_traits<char>::length(FIGHTERS[who].signature));
    std::copy(FIGHTERS[who].signature,FIGHTERS[who].signature+sigLen,signatureInput.begin());
    std::fill(signatureInput.begin()+sigLen,signatureInput.end(),'G');
    auto signatureMove=resolve(signatureInput,who,maxHp(who));
    if(signatureMove.empty()||signatureMove[0].code!=FIGHTERS[who].signature||signatureMove[0].inputCount!=sigLen)return 9;
    std::array<char,10>comeback{};
    std::copy(FIGHTERS[who].desperation,FIGHTERS[who].desperation+5,comeback.begin());
    std::fill(comeback.begin()+5,comeback.end(),'G');
    auto comebackMove=resolve(comeback,who,maxHp(who)*34/100);
    if(comebackMove.empty()||comebackMove[0].kind!=5||comebackMove[0].inputCount!=5)return 10;
   }
   Move guard{"G","GUARD",0,10,0};
   Move barrage{"PKPK","BARRAGE",340,9,4,4};
   if(!isJustGuard(guard,barrage)||isJustGuard(guard,Move{"PKK","THREE BEAT",230,7,3,3}))return 11;
   Move vaynRhythm{"PP","BOXER RHYTHM",145,5,2,2};
   Game passiveTest(true);
   passiveTest.applyPassive(vaynRhythm,0,true,FIGHTERS[0].hp);
   if(vaynRhythm.priority!=6)return 17;
   std::array<char,10>morvaSequence={'K','P','G','K','G','G','G','G','G','G'};
   auto morvaMoves=passiveTest.resolve(morvaSequence,1,FIGHTERS[1].hp);
   if(morvaMoves.empty())return 18;
   passiveTest.applyPassive(morvaMoves[0],1,false,FIGHTERS[1].hp);
   if(!morvaMoves[0].evade)return 19;
   Game phaseTest(true);phaseTest.p1=0;phaseTest.p2=1;phaseTest.hp1=FIGHTERS[0].hp;phaseTest.hp2=FIGHTERS[1].hp;phaseTest.cell=1;
   phaseTest.moves1.assign(8,Move{"K","LOW PRESSURE",75,4,1,1,0,false,false,true});
   phaseTest.moves2.assign(8,Move{"—","WAIT",0,0,7,0});
   phaseTest.resolveCell();
   if(phaseTest.hp2!=FIGHTERS[1].hp)return 20;
   Game hitTest(true);hitTest.p1=0;hitTest.p2=1;hitTest.hp1=FIGHTERS[0].hp;hitTest.hp2=FIGHTERS[1].hp;
   hitTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});hitTest.moves2.assign(8,Move{"F","FAKE-OUT",0,1,6,1,false,false,true});
   hitTest.resolveCell();if(hitTest.hp2>=FIGHTERS[1].hp)return 12;
   Game blockTest(true);blockTest.p1=0;blockTest.p2=1;blockTest.hp1=FIGHTERS[0].hp;blockTest.hp2=FIGHTERS[1].hp;blockTest.p1X=600;blockTest.p2X=800;
   blockTest.moves1.assign(8,Move{"P","JAB",60,3,1,1});blockTest.moves2.assign(8,guard);
   blockTest.resolveCell();if(blockTest.hp1!=FIGHTERS[0].hp-18||blockTest.hp2!=FIGHTERS[1].hp)return 13;
   Game justTest(true);justTest.p1=0;justTest.p2=1;justTest.hp1=FIGHTERS[0].hp;justTest.hp2=FIGHTERS[1].hp;
   justTest.moves1.assign(8,guard);justTest.moves2.assign(8,barrage);justTest.resolveCell();
   if(justTest.hp2!=FIGHTERS[1].hp-145||justTest.slowMoUntil<=Clock::now())return 14;
   Game wallTest(true);wallTest.p1=0;wallTest.p2=1;wallTest.hp1=FIGHTERS[0].hp;wallTest.hp2=FIGHTERS[1].hp;
   wallTest.p1X=700;wallTest.p2X=wallTest.W-170;wallTest.cell=6;
   wallTest.moves1.assign(8,barrage);wallTest.moves2.assign(8,Move{"K","KICK",75,4,1,1,true});
   wallTest.resolveCell();
   if(wallTest.hp2>=FIGHTERS[1].hp||std::none_of(wallTest.log.begin(),wallTest.log.end(),[](const std::string&entry){return entry.find("WALL-SPLAT")!=std::string::npos;}))return 15;
   Game fakeTest(true);fakeTest.p1=0;fakeTest.p2=1;fakeTest.hp1=FIGHTERS[0].hp;fakeTest.hp2=FIGHTERS[1].hp;
   fakeTest.moves1.assign(8,guard);fakeTest.moves2.assign(8,guard);
   fakeTest.moves1[0]=Move{"F","FAKE-OUT",0,1,6,1,false,false,true};
   fakeTest.resolveCell();if(!fakeTest.burnNextP2)return 16;
   // Exercise the active eight-cell runtime as well as the preserved legacy rule regressions.
   ProceduralCombat::Plan planOne{},planTwo{};
   planOne.fill(CombatAction::Guard);
   planTwo.fill(CombatAction::Guard);
   ProceduralCombatConfig combatConfig{};
   combatConfig.player_one={FIGHTERS[0].name,FIGHTERS[0].hp,FIGHTERS[0].punch,FIGHTERS[0].kick,FIGHTERS[0].speed,FIGHTERS[0].guard};
   combatConfig.player_two={FIGHTERS[1].name,FIGHTERS[1].hp,FIGHTERS[1].punch,FIGHTERS[1].kick,FIGHTERS[1].speed,FIGHTERS[1].guard};
   combatConfig.arena_width=W;
   combatConfig.player_one_start_x=360;
   combatConfig.player_two_start_x=920;
   combatConfig.min_cell_seconds=5;
   combatConfig.max_cell_seconds=5;
   combatConfig.seed=0x50545242u;
   ProceduralCombat activeOne,activeTwo;
   activeOne.start(combatConfig,planOne,planTwo);
   activeTwo.start(combatConfig,planOne,planTwo);
   if(!activeOne.active()||activeOne.current_cell()!=0)return 23;
   activeOne.step_ticks(300);
   activeTwo.step_ticks(300);
   if(activeOne.procedures_started(0)!=kProceduresPerCell||
      activeOne.current_cell()!=1)return 24;
   if(activeOne.player_one().health!=activeTwo.player_one().health||
      activeOne.player_two().health!=activeTwo.player_two().health||
      activeOne.player_one().x!=activeTwo.player_one().x||
      activeOne.player_two().x!=activeTwo.player_two().x)return 25;
   activeOne.step_ticks(2100);
   if(!activeOne.finished()||activeOne.completed_cells()!=8)return 26;
   if(activeOne.procedures_started(7)!=kProceduresPerCell)return 27;
   return 0;
  }
  explicit Game(bool self=false){
#ifdef POTREBY_ENABLE_AUTHORED_ANIMATIONS
   register_potreby_authored_animation_content(combatAnimationCatalog);
#endif
   if(!self)loadProfile();if(!self){d=XOpenDisplay(nullptr);if(!d)throw std::runtime_error("Cannot open X display. Run from a graphical Linux desktop.");int sn=DefaultScreen(d);w=XCreateSimpleWindow(d,RootWindow(d,sn),30,30,SW,SH,2,BlackPixel(d,sn),WhitePixel(d,sn));
  // The current UI is authored on a fixed 16:9 canvas; prevent destructive non-16:9 resizing.
  XSizeHints windowHints{};
  windowHints.flags=PMinSize|PMaxSize;
  windowHints.min_width=SW;windowHints.min_height=SH;
  windowHints.max_width=SW;windowHints.max_height=SH;
  XSetWMNormalHints(d,w,&windowHints);
  XStoreName(d,w,"Potreby — 29 fighters / 30 slots");XSelectInput(d,w,ExposureMask|KeyPressMask|StructureNotifyMask);wmDelete=XInternAtom(d,"WM_DELETE_WINDOW",False);XSetWMProtocols(d,w,&wmDelete,1);gc=XCreateGC(d,w,0,nullptr);titleFont=XLoadQueryFont(d,"12x24");if(!titleFont)titleFont=XLoadQueryFont(d,"10x20");font=XLoadQueryFont(d,"9x15bold");if(!font)font=XLoadQueryFont(d,"fixed");if(!titleFont)titleFont=font;loadPortraitAtlas();loadCombatSpriteAtlas();XMapWindow(d,w);XFlush(d);}}
  ~Game(){musicPlayer.stop();if(d){combatSpriteAtlas.reset();if(portraitAtlas)XDestroyImage(portraitAtlas);if(titleFont&&titleFont!=font)XFreeFont(d,titleFont);if(font)XFreeFont(d,font);XFreeGC(d,gc);XDestroyWindow(d,w);XCloseDisplay(d);}}
  int run(){while(running){while(XPending(d)){XEvent e;XNextEvent(d,&e);if(e.type==ClientMessage&&(Atom)e.xclient.data.l[0]==wmDelete)running=false;else if(e.type==KeyPress){KeySym k=XLookupKeysym(&e.xkey,0);handle(k);}}tick();render();usleep(16000);}return 0;}
};
}
int main(int argc,char**argv){using namespace potreby;if(argc>1&&std::string(argv[1])=="--version"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n";return 0;}if(argc>1&&std::string(argv[1])=="--help"){std::cout<<"Potreby "<<POTREBY_VERSION<<"\n  --self-test  run deterministic gameplay tests\n  --version    print version\n  --help       print this help\n";return 0;}if(argc>1&&std::string(argv[1])=="--self-test"){
  Game dummy(true);auto check=dummy.selfTest();auto count=FIGHTERS.size();int totalHp=0;for(auto&f:FIGHTERS)totalHp+=f.hp;if(check){std::cerr<<"POTREBY SELF-TEST FAIL (case "<<check<<")\n";return 1;}
  std::cout<<"POTREBY SELF-TEST PASS\n"<<"fighters="<<count<<" arenas="<<ARENAS.size()<<" hp_checksum="<<totalHp<<"\n";
  std::cout<<"active_runtime: 8 cells x 15 procedures @ 60 Hz; deterministic replay smoke test PASS\n";
  std::cout<<"legacy_rule_regressions: fighter signatures, comeback routes, anti-spam, passives, Fake-Out, Just Guard and Wall-Splat PASS\\n";return 0;
 }
 try{Game game;return game.run();}catch(const std::exception&e){std::cerr<<"POTREBY: "<<e.what()<<"\n";return 2;}}
