#pragma once
#include "cavern.hpp"
#include "../common/input.hpp"
#include "../common/overlay.hpp"
#include <cstdio>
namespace tangents::cavern {
// The same real acquisition dispatcher drives native witnesses and WASM. Its
// world gesture supplies independent yaw/drive; footer regions own pitch/action.
class Session {
 bool modeEligible_=true,modeHeld_=false,modeRequested_=false;const char* portraitMode_="FULL";
 Cavern game_{};InputRouter input_{};uint32_t phase_=0,dropped_=0;
 Cavern::Projection* banded_=nullptr;
 bool paused_=false,frame_=false,help_=false,restartArmed_=false,cleanView_=false,portrait_=false;
 void command(UiCommand c){
  if(c==UiCommand::None)return;
  if(c!=UiCommand::Restart)restartArmed_=false;
  if(help_){help_=false;input_.modal(true);return;}
  switch(c){case UiCommand::Menu:pause(!paused_);break;case UiCommand::Resume:pause(false);break;
   case UiCommand::Restart:if(restartArmed_)reset();else restartArmed_=true;break;
   case UiCommand::NextScene:{Input i;i.pressed=Alternate;game_.tick(i);break;}
   case UiCommand::Quality:{const float v=game_.cruiseSpeed();game_.cruiseSpeed(Cavern::CrystalRun?(v<6?6.f:v<8?8.f:v<12?12.f:3.f):v<1?1.5f:v<1.8f?2.1f:v<2.5f?3.f:.8f);break;}
   case UiCommand::Calm:{Input i;i.pressed=Recenter;game_.tick(i);break;}
   case UiCommand::Help:help_=true;break;default:break;}
 }
public:
 Session(){reset();}
 const Cavern& game()const{return game_;}bool paused()const{return paused_;}bool frameActive()const{return frame_;}uint32_t dropped()const{return dropped_;}
 bool geometryMode(unsigned value){return !frame_&&game_.geometryMode(value);}
 bool drawDistance(unsigned value){if(frame_)return false;game_.drawDistance(value);return game_.drawDistance()==value;}
 bool forestView(unsigned id){if(frame_||!game_.forestView(id))return false;phase_=0;input_.fence();return true;}
 float alpha()const{return float(phase_)/1000000.f;}
 bool reset(){if(frame_)return false;game_.reset();phase_=0;paused_=help_=restartArmed_=cleanView_=false;input_.mode(Mode::Aviator);input_.cleanWorld(false);input_.modal(false);return true;}
 bool cleanView()const{return cleanView_;}
 bool bootControl(){
  if(frame_)return false;
  if(paused_)return pause(false);
  cleanView_=!cleanView_;
  input_.cleanWorld(cleanView_&&!portrait_);
  return true;
 }
 bool pause(bool value){if(frame_)return false;paused_=value;help_=restartArmed_=false;phase_=0;input_.modal(value);if(value)game_.cancelInput();return true;}
 void focusLost(){if(frame_)return;pause(true);input_.cancel();for(unsigned k=0;k<unsigned(Key::Count);++k)input_.key(Key(k),false);input_.pointer(false,0,0);}
 void key(Key k,bool down){if(!frame_)input_.key(k,down);}
 void portrait(bool value){
  if(!frame_&&portrait_!=value){portrait_=value;modeHeld_=modeRequested_=false;input_.cleanWorld(cleanView_&&!portrait_);input_.fence();game_.cancelInput();}
 }
 void portraitMode(const char* label){if(!frame_)portraitMode_=label;}
 bool takeModeRequest(){const bool requested=modeRequested_;modeRequested_=false;return requested;}
 void pointer(bool down,int x,int y,bool valid=true){
  if(frame_)return;
  if(!valid){modeHeld_=false;modeEligible_=true;}
  if(portrait_&&valid&&x>=0&&x<320&&y>=0&&y<240){
   const int px=y,py=319-x,col=px/80;
   const bool onMode=!paused_&&col==2&&py>=int(Cavern::PortraitView+Cavern::PortraitPanel/2);
   if(modeHeld_){
    if(!down){modeHeld_=false;modeEligible_=true;modeRequested_=onMode;input_.fence();}
    return;
   }
   if(down&&onMode&&modeEligible_){modeHeld_=true;input_.fence();game_.cancelInput();return;}
   if(py<int(Cavern::PortraitView)){
    x=paused_?0:px*320/240;
    y=paused_?0:17+py*198/Cavern::PortraitView;
   }else{
    const int row=(py-Cavern::PortraitView)/(Cavern::PortraitPanel/2),index=row*3+col;
    if(paused_){x=45;y=42+index*32;}
    else if(index==0){x=285;y=8;}
    else if(index==5){x=y=0;}
    else{
     static constexpr int foot[]={0,120,200,40,280,120};
     x=foot[index];y=230;
    }
   }
  }
  modeEligible_=!down;
  input_.pointer(down,x,y,valid);if(!valid)game_.cancelInput();command(input_.command());
 }
 void step(const Input& i){if(!frame_&&!paused_)game_.tick(i);}
 void advance(uint32_t us){if(frame_||paused_)return;const uint64_t p=uint64_t(phase_)+uint64_t(us)*60u;const uint32_t due=uint32_t(p/1000000u),n=clamp(due,0u,Cavern::CrystalRun?12u:8u);phase_=uint32_t(p%1000000u);dropped_+=due-n;for(unsigned i=0;i<n;++i)game_.tick(input_.consume());}
 void speed(float value){if(!frame_){game_.cruiseSpeed(value);input_.fence();}}
 bool save(uint8_t* p,size_t n)const{return game_.exportProgress(p,n);}
 bool load(const uint8_t* p,size_t n){if(frame_)return false;if(!game_.importProgress(p,n))return false;phase_=0;input_.fence();return true;}
 bool beginFrame(float a,void (*service)(void*)=nullptr,void* context=nullptr,bool flatFaces=false,visions::ComputeExecutor* compute=nullptr,bool vertexLight=false,bool cornerCache=true,unsigned jobRows=4,uint8_t surface=Cavern::SurfaceNone){if(frame_)return false;frame_=true;game_.prepare(paused_?1:a,service,context,flatFaces,compute,vertexLight,cornerCache,jobRows,surface);return true;}
 // Projection storage must remain exclusive to this session until endFrame.
 bool beginBandedFrame(Cavern::Projection& f,float a,void (*service)(void*)=nullptr,void* context=nullptr,bool flatFaces=false,visions::ComputeExecutor* compute=nullptr,bool vertexLight=false,bool cornerCache=true,unsigned jobRows=4,uint8_t surface=Cavern::SurfaceNone,int field=-1,Cavern::Raster raster=Cavern::Raster::Full){
  if(frame_)return false;
  frame_=true;banded_=&f;game_.startProjection(f,paused_?1:a,service,context,flatFaces,compute,vertexLight,cornerCache,jobRows,surface,field,raster);return true;
 }
 bool projectDisplayRowsThrough(int end){
  if(!frame_||!banded_||end<0||end>Height)return false;
  const auto need=banded_->throughDisplay(unsigned(end));
  game_.projectThrough(*banded_,need);return banded_->readyRows()>=need&&game_.refineEdges(*banded_,unsigned(end));
 }
 bool projectionComplete()const{return frame_&&(!banded_||banded_->displayComplete());}
 void endFrame(){banded_=nullptr;frame_=false;}
#if CAVERN_WIRE_PALETTE
 // Wire-only transport entry. The normal renderRow contract remains RGB565.
 // Fast path has identical palette lookup/contours and writes each pixel once.
 // All overlays and dimming use the established native path, then swap exactly
 // once. Invalid or unprepared rows must not modify either kind of buffer.
 void renderWireRow(int y,int x,int n,uint16_t* out)const{
  if(!frame_||!out||y<0||y>=Height||x<0||x>=Width||n<=0||n>Width-x||(banded_&&!banded_->readyDisplayRow(unsigned(y))))return;
  if(cleanView_&&!paused_&&!portrait_){game_.renderRow(y,x,n,out,true);return;}
  renderRow(y,x,n,out);
  for(int i=0;i<n;++i)out[i]=uint16_t((out[i]<<8)|(out[i]>>8));
 }
#endif
 void renderRow(int y,int x,int n,uint16_t* out)const{
  if(!frame_||!out||y<0||y>=Height||x<0||x>=Width||n<=0||n>Width-x||(banded_&&!banded_->readyDisplayRow(unsigned(y))))return;
  game_.renderRow(y,x,n,out);
  if(portrait_){
   using namespace overlay;
   constexpr auto panel=rgb565(7,18,27),ink=rgb565(211,234,225),mint=rgb565(116,231,183);
   if(x>=int(Cavern::PortraitPanel)&&!paused_)return;
   const int px=y,col=px/80,h=px-col*80-5;
   const char* walk[]={"MENU","RANGE","STOP","DOWN","UP",portraitMode_};
   const char* modal[]={"RESUME","RETURN",restartArmed_?"SURE?":"RESET","CRUISE","LEVEL","HELP"};
   const auto columnMask=[&](const char* label){
    if(h<0||h%12>=10||h/12>=int(std::strlen(label)))return 0u;
    unsigned mask=0;
    for(int v=0;v<7;++v)if(glyph(label[h/12],v)&(16u>>((h%12)/2)))mask|=1u<<v;
    return mask;
   };
   const unsigned masks[]={columnMask(paused_?(help_?"TAP":modal[col]):walk[col]),
                           columnMask(paused_?(help_?"TAP":modal[3+col]):walk[3+col])};
   for(int i=0;i<n;++i){
    const int py=319-x-i;
    if(py<int(Cavern::PortraitView)){if(paused_)out[i]=dim(out[i]);continue;}
    const int row=(py-Cavern::PortraitView)/(Cavern::PortraitPanel/2);
    const int local=(py-Cavern::PortraitView)%(Cavern::PortraitPanel/2),v=local-32;
    out[i]=(px%80==0||local==0)?mint:panel;
    if(v>=0&&v<14&&(masks[row]&(1u<<(v/2))))out[i]=row==1&&col==2&&!paused_?mint:ink;
   }
   return;
  }
  if(cleanView_&&!paused_)return;
  using namespace overlay;
  constexpr auto panel=rgb565(7,18,27),ink=rgb565(211,234,225),mint=rgb565(116,231,183);
  const auto s=game_.status();
  if(y<16){fill(y,x,n,out,0,0,320,16,panel);text(y,x,n,out,6,4,Cavern::CrystalRun?"CRYSTAL RUN":Cavern::NightForest?"NIGHTWOOD":s.complete?"ATLAS RESTORED - CAMP REACHED":"THE ROOFED ATLAS",s.complete?mint:ink);text(y,x,n,out,279,4,"MENU",mint);}
  if(y>=203&&y<216){fill(y,x,n,out,0,203,320,13,panel);char line[52];if constexpr(Cavern::NightForest)std::snprintf(line,sizeof(line),Cavern::CrystalRun?"CAVERN  /  RANGE %u":"NIGHT TRAIL  /  RANGE %u",game_.lastDrawDistance());else std::snprintf(line,sizeof(line),"LEVEL %u  INSTRUMENTS %u/3  ARCHIVES %u/2",s.y<3?1:2,unsigned(s.collected),unsigned((game_.discoveries()&1)+((game_.discoveries()>>1)&1)));text(y,x,n,out,5,206,line,mint,51);}
  if(y>=216){fill(y,x,n,out,0,216,320,24,panel);const int suspended=game_.suspendedClimbDirection();const char* labels[]={"LOOK DOWN",suspended>0?"RESUME UP":suspended<0?"RESUME DOWN":Cavern::NightForest?"RANGE":"INSPECT","STOP","LOOK UP"};for(int i=0;i<4;++i){fill(y,x,n,out,i*80,216,1,24,mint);text(y,x,n,out,i*80+8,225,labels[i],ink);}}
  if(s.complete&&s.speed==0&&s.y<2&&(s.x-4.5f)*(s.x-4.5f)+(s.z-4.5f)*(s.z-4.5f)<4){
   fill(y,x,n,out,38,84,244,55,panel);text(y,x,n,out,54,94,"THREE INSTRUMENTS RESTORED",mint);text(y,x,n,out,54,112,"THE WESTERN WAY IS OPEN",ink);text(y,x,n,out,54,128,"MOVE TO CONTINUE EXPLORING",ink);
  }
  if(!paused_)return;
  for(int i=0;i<n;++i)out[i]=dim(out[i]);
  if(help_){fill(y,x,n,out,16,24,288,180,panel);const char* lines[]={Cavern::CrystalRun?"CRYSTAL RUN - EXPLORE THE CAVERNS":Cavern::NightForest?"NIGHTWOOD - ROAM THE NIGHT TRAIL":"THE ROOFED ATLAS - NATIVE RESEARCH","W/S FORWARD/REVERSE; A/D TURN","PLUS/MINUS: LOOK UP/DOWN","SPACE: INSTRUMENT OR LADDER","W+SPACE ASCEND; S+SPACE DESCEND","FRESH INSPECT RESUMES A PAUSED CLIMB","HOLD WORLD: DRAG TO STEER/DRIVE","FOOTER: LOOK / INSPECT / STOP","E: LAST INSTRUMENT; ESC: PAUSE"};for(int i=0;i<9;++i)text(y,x,n,out,22,35+i*20,lines[i],ink,47);return;}
  const char* rows[]={"RESUME","RETURN CHECKPOINT",restartArmed_?"TAP AGAIN TO RESTART":Cavern::CrystalRun?"RESTART CRYSTAL RUN":Cavern::NightForest?"RESTART NIGHTWOOD":"RESTART ATLAS","CRUISE SPEED","LEVEL VIEW","CONTROLS"};
  for(int i=0;i<6;++i){fill(y,x,n,out,30,32+i*32,260,28,panel);text(y,x,n,out,44,42+i*32,rows[i],ink);if(i==3){char v[16];std::snprintf(v,sizeof(v),"%.1f",double(game_.cruiseSpeed()));text(y,x,n,out,235,138,v,mint);}}
 }
};
}
