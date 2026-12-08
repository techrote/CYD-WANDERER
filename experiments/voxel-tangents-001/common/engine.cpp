#include "engine.hpp"
#include "overlay.hpp"
#include <cstdio>
#include <type_traits>
#include <cmath>
namespace tangents {
Engine::Engine(){construct();input_.mode(mode_);const uint32_t seed=seeds_[unsigned(DefaultMode)];visit([&](auto& m){m.reset(0,seed);});}
Engine::~Engine(){destroy();}
void Engine::construct(){switch(mode_){
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
case Mode::Aviator:new(&storage_.aviator)aviator::Aviator;break;
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 1
case Mode::Sideworld:new(&storage_.sideworld)sideworld::Sideworld;break;
#endif
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 2
case Mode::Isometric:new(&storage_.isometric)isometric::Isometric;break;
#endif
default:break;}}
void Engine::destroy(){visit([](auto& m){using M=std::remove_reference_t<decltype(m)>;m.~M();});}
const char* Engine::modeName(Mode m){switch(m){case Mode::Aviator:return "VOXEL AVIATOR";case Mode::Sideworld:return "VOXEL SIDEWORLD";case Mode::Isometric:return "RELAY MESA";}return "UNKNOWN";}
bool Engine::select(Mode m,uint8_t scene,uint32_t seed){
 if(!supported(m)||!mutableNow())return false;
 if(m!=mode_){destroy();mode_=m;construct();}
 scene=uint8_t(scene%sceneCount());scenes_[unsigned(mode_)]=scene;seeds_[unsigned(mode_)]=seed;
 visit([&](auto& v){v.reset(scene,seed);});paused_=help_=false;phase_=0;input_.mode(mode_);input_.modal(false);++metrics_.transitions;return true;
}
bool Engine::selectMode(Mode m){if(!supported(m))return false;return select(m,scenes_[unsigned(m)],seeds_[unsigned(m)]);}
bool Engine::restart(){return select(mode_,scenes_[unsigned(mode_)],seeds_[unsigned(mode_)]);}
bool Engine::nextScene(){return select(mode_,uint8_t((scenes_[unsigned(mode_)]+1)%sceneCount()),seeds_[unsigned(mode_)]);}
bool Engine::pause(bool v){if(!mutableNow())return false;paused_=v;help_=false;phase_=0;input_.modal(v);if(v)visit([](auto& m){m.cancelInput();});return true;}
void Engine::menu(){if(!mutableNow())return;if(help_){help_=false;input_.modal(true);return;}pause(!paused_);}
void Engine::help(){if(!mutableNow())return;pause(true);help_=true;}
void Engine::focusLost(){if(!mutableNow())return;pause(true);input_.cancel();for(unsigned k=0;k<unsigned(Key::Count);++k)input_.key(Key(k),false);input_.pointer(false,0,0);}
void Engine::key(Key k,bool down){if(mutableNow())input_.key(k,down);}
void Engine::pointer(bool down,int x,int y,bool valid){if(!mutableNow())return;const bool accepted=valid&&x>=0&&x<Width&&y>=0&&y<Height;input_.pointer(down,x,y,accepted);if(!accepted)visit([](auto& m){m.cancelInput();});const auto c=input_.command();if(c!=UiCommand::None)command(c);}
void Engine::command(UiCommand c){
 if(help_){if(c!=UiCommand::None){help_=false;input_.modal(true);}return;}
 switch(c){case UiCommand::Menu:menu();break;case UiCommand::Resume:pause(false);break;
 case UiCommand::Restart:restart();break;case UiCommand::NextScene:nextScene();break;
 case UiCommand::Quality:quality(Quality((unsigned(settings().quality)+1)%3));break;
 case UiCommand::Calm:calm(!settings().calm);break;case UiCommand::Help:help();break;default:break;}
}
void Engine::quality(Quality q){if(!mutableNow())return;settings_[unsigned(mode_)].quality=Quality(unsigned(q)%3);input_.fence();}
void Engine::calm(bool v){if(!mutableNow())return;settings_[unsigned(mode_)].calm=v;input_.fence();}
void Engine::guidance(bool v){if(mutableNow())settings_[unsigned(mode_)].guidance=v;}
void Engine::advance(uint32_t elapsed){
 if(!mutableNow())return;
 if(paused_){phase_=0;return;}
 const uint64_t elapsedPhase=uint64_t(phase_)+uint64_t(elapsed)*60u;
 const uint32_t due=uint32_t(elapsedPhase/1000000u),steps=clamp(due,0u,8u);
 phase_=uint32_t(elapsedPhase%1000000u);metrics_.droppedTicks+=due-steps;
 for(uint32_t tick=0;tick<steps;++tick){const Input i=input_.consume();visit([&](auto& m){m.tick(i);});++metrics_.ticks;}
}
void Engine::step(const Input& i){if(!mutableNow()||paused_)return;visit([&](auto& m){m.tick(i);});++metrics_.ticks;phase_=0;}
Status Engine::status()const{return visit([](const auto& m){return m.status();});}
WorkCounters Engine::counters()const{return visit([](const auto& m){return m.counters();});}
size_t Engine::arenaBytes()const{return visit([](const auto& m){return sizeof(m);});}
uint8_t Engine::sceneCount()const{return visit([](const auto& m){return m.SceneCount;});}
const char* Engine::sceneName(uint8_t s)const{return visit([&](const auto& m){return m.sceneName(s);});}
bool Engine::beginFrame(float a){
 if(frameActive_)return false;
 if(!std::isfinite(a))a=1.f;
 if(a<0)a=alpha();
 a=clamp(a,0.f,1.f);frameActive_=true;
 visit([&](auto& m){
#if TANGENT_ONLY < 0 || TANGENT_ONLY == 0
   if constexpr(std::is_same_v<std::decay_t<decltype(m)>,aviator::Aviator>){
     if(compute_&&settings().quality!=Quality::Reference)m.prepareParallel(paused_?1.f:a,settings(),compute_);
     else m.prepare(paused_?1.f:a,settings());
   }else
#endif
   m.prepare(paused_?1.f:a,settings());
 });frameStatus_=status();
 std::snprintf(title_,sizeof(title_),"%s",sceneName(frameStatus_.scene));
 std::snprintf(progress_,sizeof(progress_),"%u/%u",unsigned(frameStatus_.collected),unsigned(frameStatus_.total));
 if(mode_==Mode::Aviator)std::snprintf(detail_,sizeof(detail_),"HDG %03u ALT %.1f SPD %.1f CLR %.1f",unsigned(frameStatus_.heading*57.295779513f+.5f)%360,double(frameStatus_.y),double(frameStatus_.speed),double(frameStatus_.clearance));
 else std::snprintf(detail_,sizeof(detail_),"%s",frameStatus_.objective);
 ++metrics_.frames;return true;
}
void Engine::renderRow(int y,int x,int n,uint16_t* out)const{
 if(!frameActive_||!out||y<0||y>=Height||x<0||x>=Width||n<=0||n>Width-x)return;
 visit([&](const auto& m){m.renderRow(y,x,n,out);});drawOverlay(y,x,n,out);
}
void Engine::drawOverlay(int y,int x,int n,uint16_t* out)const{
 using namespace overlay;
 constexpr auto ink=rgb565(220,241,238),muted=rgb565(125,170,179),accent=rgb565(124,238,192),panel=rgb565(7,17,28);
 if(y<16){fill(y,x,n,out,0,0,320,16,panel);text(y,x,n,out,5,4,title_,ink,34);text(y,x,n,out,229,4,progress_,accent,7);text(y,x,n,out,279,4,"MENU",muted);}
 if(mode_==Mode::Aviator&&y>=203&&y<216){fill(y,x,n,out,0,203,320,13,panel);text(y,x,n,out,7,206,detail_,muted,50);}
 if(y>=216){fill(y,x,n,out,0,216,320,24,panel);const char* labels[4];
 if(mode_==Mode::Aviator){labels[0]="SLOWER";labels[1]="CRUISE";labels[2]="HOVER";labels[3]="FASTER";}
 else if(mode_==Mode::Sideworld){labels[0]="LEFT";labels[1]="JUMP";labels[2]="RECOVER";labels[3]="RIGHT";}
 else{labels[0]="STOP";labels[1]="SURVEY";labels[2]="CAMP";labels[3]="CENTER";}
 for(int b=0;b<4;++b){fill(y,x,n,out,b*80,216,1,24,rgb565(33,54,65));text(y,x,n,out,b*80+9,225,labels[b],ink);}}
 if(frameStatus_.complete&&!paused_){fill(y,x,n,out,38,82,244,52,panel);text(y,x,n,out,62,94,"EXPEDITION COMPLETE",accent);text(y,x,n,out,50,113,"MENU: REPLAY OR NEXT SCENE",ink);}
 if(!paused_)return;
 for(int i=0;i<n;++i)out[i]=dim(out[i]);
 if(help_){fill(y,x,n,out,12,24,296,184,panel);text(y,x,n,out,24,34,modeName(mode_),accent);const char* rows[8];
 if(mode_==Mode::Aviator){rows[0]="DRAG WORLD: TURN AND CLIMB";rows[1]="W/S CLIMB   A/D TURN";rows[2]="PLUS/MINUS CHANGE SPEED";rows[3]="SPACE CRUISE   SHIFT HOVER";rows[4]="C CENTER CAMERA";rows[5]="FLY THROUGH THE SIGNAL GATES";rows[6]="HEIGHTFIELD: NO OVERHANGS";rows[7]="BOOT OR ESC: BACK";}
 else if(mode_==Mode::Sideworld){rows[0]="HOLD LEFT/RIGHT: WALK";rows[1]="SWIPE UP WHILE WALKING: JUMP";rows[2]="A/D WALK   SPACE JUMP";rows[3]="E: RECOVER AT CHECKPOINT";rows[4]="COLLISION USES VISIBLE CELLS";rows[5]="RESTORE RELAYS AND FIND EXIT";rows[6]="CAVES AND PLATFORMS ARE SOLID";rows[7]="BOOT OR ESC: BACK";}
 else{rows[0]="TAP VISIBLE GROUND: DRIVE";rows[1]="WASD: SCREEN-RELATIVE DRIVE";rows[2]="SPACE: SURVEY NEARBY RELAY";rows[3]="SHIFT: STOP   E: RETURN CAMP";rows[4]="RAMPS CONNECT THE TERRACES";rows[5]="SURVEY RELAYS THEN RETURN";rows[6]="CLIFFS BLOCK DIRECT ROUTES";rows[7]="BOOT OR ESC: BACK";}
 for(int i=0;i<8;++i)text(y,x,n,out,24,55+i*17,rows[i],ink,45);
 return;}
 const char* rows[6]={"RESUME","NEXT SCENE","RESTART SCENE","QUALITY","CALM MOTION","CONTROLS"};
 const char* qualities[]={"REFERENCE","BALANCED","FAST"};
 for(int r=0;r<6;++r){fill(y,x,n,out,30,32+r*32,260,28,panel);text(y,x,n,out,44,42+r*32,rows[r],ink);
 if(r==3)text(y,x,n,out,164,42+r*32,qualities[unsigned(settings().quality)],accent);
 if(r==4)text(y,x,n,out,224,42+r*32,settings().calm?"ON":"OFF",accent);}
}
}
