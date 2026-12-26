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
#if defined(CAVERN_PORTRAIT_DEMO)
 // Coordinates are upright portrait. One contact owns one role through release.
 enum class DemoContact:uint8_t{None,Fence,Look,Latch,Pad,Viewport,Menu};
 DemoContact demoContact_=DemoContact::None;
 bool demoLookLatch_=true;
#if defined(CAVERN_ATLAS_COMPARE)
 bool demoRotate_=false,demoRun_=false;
#endif
 int demoX_=0,demoY_=0,demoMotion_=0;
 float demoTurn_=0,demoDrive_=0;
 int demoTop()const{
#if defined(CAVERN_ATLAS_FULLSCREEN)
  // Match the 240x160 control boundary, independent of the actual viewport.
  return 160;
#else
  return int(game_.portraitView());
#endif
 }
#if defined(CAVERN_ATLAS_VIEW180)
 static constexpr int DemoMenuRow=58;
 int demoFooter()const{return demoTop()+2*DemoMenuRow;}
 enum : unsigned {DemoModeCount=
#if defined(CAVERN_ATLAS_VIEWPORTS) && !defined(CAVERN_ATLAS_FULLSCREEN)
  9
#else
  5
#endif
 };
#if defined(CAVERN_ATLAS_VIEWPORTS)
 int demoMenuRow()const{return (320-demoTop()-28)/2;}
#else
 int demoMenuRow()const{return DemoMenuRow;}
#endif
 unsigned demoMode_=
#if defined(CAVERN_ATLAS_FULLSCREEN)
  1u
#else
  0u
#endif
 ;
 static const char* demoModeLabel(unsigned i){
#if defined(CAVERN_ATLAS_FULLSCREEN)
  constexpr const char* labels[]={"NATIVE","AUTO 3 SETTLE","FIXED HALF","FIXED THIRD","FIXED QUARTER"};
#else
  constexpr const char* labels[]={"NATIVE","ADAPTIVE","CORNERS","FIELD 1","FIELD 4","FIELD 2","FIXED HALF","FIXED THIRD","FIXED QUARTER"};
#endif
  return labels[i%DemoModeCount];
 }
 int footerY()const{return demoTop()+2*demoMenuRow();}
 int demoMenuItem(int x,int y)const{
#if defined(CAVERN_ATLAS_VIEWPORTS) && !defined(CAVERN_ATLAS_FULLSCREEN)
  if(y>=footerY())return x>=173?7:6;
#elif defined(CAVERN_ATLAS_COMPARE)
  if(y>=footerY())return x<130?6:x<186?8:9;
#else
  if(y>=footerY())return 6;
#endif
  return ((y-demoTop())/demoMenuRow())*3+x/80;
 }
#else
 static constexpr int DemoMenuRow=60;
 int demoMenuItem(int x,int y)const{return ((y-demoTop())/DemoMenuRow)*3+x/80;}
#endif
 void demoFence(){if(demoContact_!=DemoContact::None)demoContact_=DemoContact::Fence;demoTurn_=demoDrive_=0;}
 void demoPoint(bool down,int x,int y,bool valid){
  if(!valid){demoContact_=DemoContact::Fence;demoTurn_=demoDrive_=0;game_.cancelInput();return;}
  x=clamp(x,0,239);y=clamp(y,0,319);
  if(!down){
   const auto from=demoContact_;
   const int travel=std::max(demoMotion_,std::max(std::abs(x-demoX_),std::abs(y-demoY_)));
   demoContact_=DemoContact::None;demoTurn_=demoDrive_=0;
   if(from==DemoContact::Look&&!demoLookLatch_)game_.portraitLook(0);
   if(from==DemoContact::Latch&&travel<=8){demoLookLatch_=!demoLookLatch_;if(!demoLookLatch_)game_.portraitLook(0);}
   if(from==DemoContact::Viewport&&travel<=9&&y<demoTop()){pause(!paused_);}
   if(from==DemoContact::Menu&&travel<=10&&y>=demoTop()){
    const int item=demoMenuItem(x,y);
    if(item!=demoMenuItem(demoX_,demoY_))return;
#if defined(CAVERN_ATLAS_VIEW180)
    if(item==6){demoMode_=(demoMode_+1)%DemoModeCount;return;}
#if defined(CAVERN_ATLAS_COMPARE)
    if(item==8){demoRotate_=true;return;}
    if(item==9){demoRun_=true;return;}
#endif
#if defined(CAVERN_ATLAS_VIEWPORTS) && !defined(CAVERN_ATLAS_FULLSCREEN)
    if(item==7){atlasView(game_.portraitView()==180?160:game_.portraitView()==160?120:180);return;}
#endif
#endif
    if(item==0)pause(false);
    else if(item==1){pause(false);Input state;state.pressed=Action;game_.tick(state);}
    else if(item==2){const auto d=game_.drawDistance();drawDistance(d==18?24:d==24?48:18);}
    else if(item==3){pause(false);Input state;state.pressed=Alternate;game_.tick(state);}
    else if(item==4){game_.portraitLook(0);pause(false);}
    else if(item==5){const auto v=game_.cruiseSpeed();game_.cruiseSpeed(v>=2.9f?1.5f:v>=2.0f?3.f:2.1f);}
   }
   return;
  }
  if(demoContact_==DemoContact::Fence)return;
  if(demoContact_==DemoContact::None){
   demoX_=x; demoY_=y; demoMotion_=0;
   demoContact_=y<demoTop()?DemoContact::Viewport:paused_?DemoContact::Menu:
    x>=68?DemoContact::Pad:y>=295?DemoContact::Latch:DemoContact::Look;
  }
  const int dx=x-demoX_,dy=demoY_-y;
  demoMotion_=std::max(demoMotion_,std::max(std::abs(dx),std::abs(dy)));
  if(demoContact_==DemoContact::Look)game_.portraitLook(clamp(float(252-y)/38.f,-1.f,1.f)*.57f);
  if(demoContact_==DemoContact::Pad){
   const auto scale=[](int n,float length){return n>5?clamp((n-5)/length,0.f,1.f):n< -5?clamp((n+5)/length,-1.f,0.f):0.f;};
   demoTurn_=scale(dx,40.f);demoDrive_=scale(dy,35.f);
  }
 }
 void demoRow(int y,int x,int n,uint16_t*out)const{
#if defined(CAVERN_ATLAS_FULLSCREEN)
  if(!paused_)return; // no scene writes at all from the UI outside the menu
#endif
  using namespace overlay;
#if !defined(CAVERN_ATLAS_COMPARE)
  const int px=y;
#endif
  constexpr auto panel=rgb565(10,20,28),dark=rgb565(5,11,18),ink=rgb565(215,234,230),
    mint=rgb565(108,218,191),rail=rgb565(47,84,93),amber=rgb565(247,175,94);
  const int knob=252-int(clamp(game_.pose().pitch/.57f,-1.f,1.f)*38.f);
  const int dx=158+int(demoTurn_*31.f),dy=260-int(demoDrive_*25.f);
  const auto letters=[](int u,int v,int bx,int by,const char* s){
   if(u<bx||v<by||v>=by+7)return false;
   const int k=(u-bx)/6, n=(u-bx)%6;
   return n<5&&k<int(std::strlen(s))&&(glyph(s[k],v-by)&(16u>>n));
  };
#if defined(CAVERN_ATLAS_COMPARE)
  // Touch uses floor(screen * logical / native). Map cell boundaries
  // back with ceil, but rasterize each glyph directly on the LCD grid.
  if(!portrait_){
   const auto left=[](int u){return (u*320+239)/240;};
   const auto edge=[](int v){return (v*240+319)/320;};
   const int top=edge(demoTop()),middle=edge(demoTop()+demoMenuRow()),foot=edge(footerY());
   if(y<top)return;
   const bool footer=y>=foot;
   const int row=y>=middle;
   const int y0=footer?foot:row?middle:top,y1=footer?240:row?foot:middle;
   const int edges[]={0,left(footer?130:80),left(footer?186:160),320};
   const char* labels[]={"RESUME","INSPECT","RANGE","RETURN","LEVEL","CRUISE"};
   const char* actions[]={demoModeLabel(demoMode_),"ROTATE","DEMO"};
   for(int col=0;col<3;++col){
    const int l=edges[col],r=edges[col+1];
    const char* text=footer?actions[col]:labels[row*3+col];
    const bool range=!footer&&row==0&&col==2;
    const int tx=(l+r-int(std::strlen(text))*12+2)/2;
    const int ty=(y0+y1-14)/2-(range?6:0);
    for(int u=std::max(x,l);u<std::min(x+n,r);++u){
     auto c=y==top||y==foot?mint:y==middle||u==l?rail:dark;
     if(u>=tx&&y>=ty&&letters((u-tx)/2,(y-ty)/2,0,0,text))c=ink;
     if(range&&letters(u,y,(l+r-11)/2,y1-12,
         game_.drawDistance()==18?"18":game_.drawDistance()==24?"24":"48"))c=mint;
     out[u-x]=c;
    }
   }
   return;
  }
#endif
  const int stop=std::min(n,int(Width)-demoTop()-x);
  for(int i=0;i<stop;++i){
#if defined(CAVERN_ATLAS_COMPARE)
   const int px=y;
#endif
   const int py=319-x-i;
   auto c=panel;
   if(py==demoTop())c=mint;
   else if(paused_){
#if defined(CAVERN_ATLAS_VIEW180)
    if(py>=footerY()){
     c=py==footerY()?mint:dark;
#if defined(CAVERN_ATLAS_VIEWPORTS) && !defined(CAVERN_ATLAS_FULLSCREEN)
     if(letters(px,py,7,footerY()+8,demoModeLabel(demoMode_)))c=ink;
     if(px==173)c=rail;
     if(letters(px,py,182,footerY()+8,game_.portraitView()==180?"H 180":game_.portraitView()==160?"H 160":"H 120"))c=mint;
#else
#if defined(CAVERN_ATLAS_COMPARE)
     if(px==130||px==186)c=rail;
     if(letters(px,py,8,footerY()+8,demoModeLabel(demoMode_))||
        letters(px,py,136,footerY()+8,"ROTATE")||letters(px,py,195,footerY()+8,"DEMO"))c=ink;
#else
     if(letters(px,py,10,footerY()+8,"RENDER MODE")||
        letters(px,py,101,footerY()+8,demoModeLabel(demoMode_)))c=ink;
#endif
#endif
     out[i]=c;continue;
    }
#endif
    const int top=demoTop();
#if defined(CAVERN_ATLAS_VIEW180)
    const int step=demoMenuRow();
#else
    const int step=DemoMenuRow;
#endif
    const int row=(py-top)/step,col=px/80;
    const char* labels[]={"RESUME","INSPECT","RANGE","RETURN","LEVEL","CRUISE"};
    c=(px%80==0||(py-top)%step==0)?rail:dark;
    if(letters(px,py,col*80+12,top+24+step*row,labels[3*row+col]))c=ink;
    if(row==0&&col==2&&letters(px,py,172,top+step-8,game_.drawDistance()==18?"18":game_.drawDistance()==24?"24":"48"))c=mint;
   }else if(!cleanView_){
    if(px==67||py==294&&px<67)c=rail;
    if(px<67){
     if((px==32||px==33)&&py>=215&&py<=290)c=rail;
     if(py>=215&&py<=290&&((py-214)%19<=1)&&px>=23&&px<=41)c=rail;
     if(std::abs(py-knob)<=3&&px>=19&&px<=46)c=mint;
     if(letters(px,py,21,205,"LOOK")||letters(px,py,20,305,demoLookLatch_?"LOCK":"FREE"))c=ink;
    }else{
     if(letters(px,py,115,205,"SWIPE TO STEER"))c=ink;
     if((px==158&&py>=228&&py<=291)||(py==260&&px>=104&&px<=212))c=rail;
     if((std::abs(px-dx)+std::abs(py-dy))<=6)c=demoContact_==DemoContact::Pad?amber:mint;
     if(letters(px,py,111,305,"TAP VIEW: MENU"))c=rail;
    }
   }else c=dark;
   out[i]=c;
  }
 }
#endif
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
#if defined(CAVERN_ATLAS_VIEW180)
 unsigned atlasPresentation()const{return demoMode_;}
#if defined(CAVERN_ATLAS_COMPARE)
 bool atlasTakeRotate(){const bool v=demoRotate_;demoRotate_=false;return v;}
 bool atlasTakeDemo(){const bool v=demoRun_;demoRun_=false;return v;}
#endif
#if defined(CAVERN_ATLAS_FULLSCREEN)
 bool atlasTurningInput()const{return !paused_&&demoContact_==DemoContact::Pad&&demoTurn_!=0.f;}
#endif
#if defined(CAVERN_ATLAS_VIEWPORTS)
 bool atlasView(unsigned height){
  if(frame_||height==game_.portraitView()||!game_.portraitView(height))return false;
  demoFence();game_.cancelInput();return true;
 }
#endif
 void atlasPresentation(unsigned mode){if(!frame_&&mode<DemoModeCount)demoMode_=mode;}
#endif
 bool geometryMode(unsigned value){return !frame_&&game_.geometryMode(value);}
 bool drawDistance(unsigned value){if(frame_)return false;game_.drawDistance(value);return game_.drawDistance()==value;}
 bool forestView(unsigned id){if(frame_||!game_.forestView(id))return false;phase_=0;input_.fence();return true;}
 float alpha()const{return float(phase_)/1000000.f;}
 bool reset(){if(frame_)return false;game_.reset();phase_=0;paused_=help_=restartArmed_=cleanView_=false;input_.mode(Mode::Aviator);input_.cleanWorld(false);input_.modal(false);return true;}
 bool cleanView()const{return cleanView_;}
 bool bootControl(){
  if(frame_)return false;
#if defined(CAVERN_ATLAS_FULLSCREEN)
  return pause(!paused_);
#else
  if(paused_)return pause(false);
  cleanView_=!cleanView_;
#if defined(CAVERN_PORTRAIT_DEMO)
  demoFence();
#endif
  input_.cleanWorld(cleanView_&&!portrait_);
  return true;
#endif
 }
 bool pause(bool value){if(frame_)return false;
#if defined(CAVERN_PORTRAIT_DEMO)
 demoFence();
#endif
 paused_=value;help_=restartArmed_=false;phase_=0;input_.modal(value);if(value)game_.cancelInput();return true;}
 void focusLost(){if(frame_)return;pause(true);input_.cancel();for(unsigned k=0;k<unsigned(Key::Count);++k)input_.key(Key(k),false);input_.pointer(false,0,0);}
 void key(Key k,bool down){if(!frame_)input_.key(k,down);}
 void portrait(bool value){
  if(!frame_&&portrait_!=value){portrait_=value;modeHeld_=modeRequested_=false;input_.cleanWorld(cleanView_&&!portrait_);input_.fence();game_.cancelInput();}
 }
 void portraitMode(const char* label){if(!frame_)portraitMode_=label;}
 bool takeModeRequest(){const bool requested=modeRequested_;modeRequested_=false;return requested;}
 void pointer(bool down,int x,int y,bool valid=true){
  if(frame_)return;
#if defined(CAVERN_ATLAS_COMPARE)
  if(portrait_)demoPoint(down,y,319-x,valid);
  else demoPoint(down,x*240/320,y*320/240,valid);
  return;
#elif defined(CAVERN_PORTRAIT_DEMO)
  if(portrait_){demoPoint(down,y,319-x,valid);return;}
#endif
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
 void advance(uint32_t us){if(frame_||paused_)return;const uint64_t p=uint64_t(phase_)+uint64_t(us)*60u;const uint32_t due=uint32_t(p/1000000u),n=clamp(due,0u,Cavern::PortraitDemo?24u:Cavern::CrystalRun?12u:8u);phase_=uint32_t(p%1000000u);dropped_+=due-n;
 for(unsigned i=0;i<n;++i){auto input=input_.consume();
#if defined(CAVERN_PORTRAIT_DEMO)
#if defined(CAVERN_ATLAS_COMPARE)
 if(demoContact_==DemoContact::Pad){input.x=demoTurn_;input.y=demoDrive_;}
#else
 if(portrait_&&demoContact_==DemoContact::Pad){input.x=demoTurn_;input.y=demoDrive_;}
#endif
#endif
 game_.tick(input);}
 }
#if defined(CAVERN_ATLAS_FAST)
 void atlasFast(bool value){if(!frame_)game_.atlasFast(value);}
#endif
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
 void renderRow(int y,int x,int n,uint16_t* out)const{
  if(!frame_||!out||y<0||y>=Height||x<0||x>=Width||n<=0||n>Width-x||(banded_&&!banded_->readyDisplayRow(unsigned(y))))return;
  game_.renderRow(y,x,n,out);
#if defined(CAVERN_ATLAS_COMPARE)
  demoRow(y,x,n,out);return;
#endif
  if(portrait_){
#if defined(CAVERN_PORTRAIT_DEMO)
   demoRow(y,x,n,out);return;
#endif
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
