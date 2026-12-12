#define main interlace_test_main
#include "cavern_interlace.cpp"
#undef main
#include <chrono>
using Raster=Cavern::Raster;
Image draw(Run& r,Raster m,unsigned quantum=4){
 r.panel.field=-1; Cavern::Projection f;Jobs jobs;FrameStats stats;
 r.session.portrait(Cavern::portraitRaster(m));
 assert(r.session.beginBandedFrame(f,1,nullptr,nullptr,false,&jobs,true,true,quantum,Cavern::SurfaceReworked,-1,m));
 StripProjection pull(r.session,r.rows);
 assert(r.pipe.present(r.scene,{visions::Palette{}, {}, -1},r.panel,pull,stats));
 assert(stats.transmitted_pixels==76800&&stats.submissions==30&&pull.valid&&r.session.projectionComplete());
 assert(jobs.tasks==(Cavern::nativeRaster(m)?240u:Cavern::portraitRaster(m)?120u:60u));
 r.session.endFrame();return r.panel.image;
}
void preview(const char* out,const Image& coarse,const Image& edge,const Image& portrait){
 FILE* f=std::fopen(out,"wb");assert(f);std::fprintf(f,"P6\n880 320\n255\n");
 for(unsigned y=0;y<320;++y)for(unsigned x=0;x<880;++x){
  const auto v=x>=640?portrait[(x-640)*320+319-y]:y>=240?0:x<320?coarse[y*320+x]:edge[y*320+x-320];
  const unsigned char b[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
  std::fwrite(b,1,3,f);
 }
 std::fclose(f);
}
int main(int argc,char** argv){
 Run r;assert(r.session.bootControl());
 assert(r.session.forestView(6));
 const auto full=draw(r,Raster::Native);
 const auto low=draw(r,Raster::Half);
 const auto lowSteps=r.session.game().frameSteps();
 const auto edge=draw(r,Raster::HalfEdges);
 const auto rays=r.session.game().edgeRays();
 const auto edgeSteps=r.session.game().frameSteps();
 assert(rays<=Cavern::EdgeBudget&&rays>500&&edgeSteps>lowSteps);
 unsigned changes=0,wrong=0;
 for(unsigned i=0;i<edge.size();++i)if(edge[i]!=low[i]){++changes;wrong+=edge[i]!=full[i];}
 assert(changes>100&&wrong==0&&changes<=rays);
 assert(edge==draw(r,Raster::HalfEdges,8));
 assert(low==draw(r,Raster::Half));
 std::printf("At crystal view H: %u capped edge rays; %u changed pixels, %u disagree with exact native; ray steps %u -> %u\n",rays,changes,wrong,lowSteps,edgeSteps);
 const auto other=draw(r,Raster::Portrait);
 assert(other==draw(r,Raster::Portrait,8));
 const auto portraitSteps=r.session.game().frameSteps();
 const auto skip=draw(r,Raster::PortraitHalf), sharp=draw(r,Raster::PortraitEdges), exact=draw(r,Raster::PortraitNative);
 assert(exact==draw(r,Raster::PortraitNative,8));
 unsigned resolved=0,vertical=0,horizontal=0;
 for(unsigned y=0;y<240;++y)for(unsigned x=160;x<320;++x){
  const unsigned i=y*320+x;
  if(sharp[i]!=skip[i]){assert(sharp[i]==exact[i]);++resolved;}
  if(y+1<240)horizontal+=exact[i]!=exact[i+320];
  if(x+1<320)vertical+=exact[i]!=exact[i+1];
  assert(other[i]==other[(y&~1u)*320+(x&~1u)]);
 }
 assert(resolved>100&&vertical>100&&horizontal>100);
 assert(r.session.forestView(0));const auto earlier=draw(r,Raster::Portrait);
 assert(r.session.forestView(6));const auto noise=draw(r,Raster::PortraitNoise0);
 for(unsigned y=0;y<240;++y)for(unsigned x=160;x<320;++x){
  const unsigned i=y*320+x;
  assert(noise[i]==(Cavern::retainNoise((x-160)/2,y/2,false)?earlier[i]:other[i]));
 }
 assert(other==draw(r,Raster::PortraitNoise1));
 auto touch=[&](bool down,int x,int y){r.session.pointer(down,319-y,x);};
 const auto start=r.session.game().pose();
 touch(true,120,110);touch(true,151,67);
 for(int n=0;n<12;++n)r.session.advance(16667);
 assert(r.session.game().pose().speed>0&&r.session.game().pose().heading!=start.heading);
 touch(false,151,67);
 touch(true,190,200);r.session.advance(16667);
 assert(r.session.game().pose().speed==0);touch(false,190,200);
 touch(true,45,200);touch(false,45,200);assert(r.session.paused());
 draw(r,Raster::Portrait);
 touch(true,45,200);touch(false,45,200);assert(!r.session.paused());
 touch(true,195,280);touch(false,195,280);assert(r.session.takeModeRequest());
 assert(!r.session.takeModeRequest());
 touch(true,115,80);touch(true,195,280);touch(false,195,280);assert(!r.session.takeModeRequest());
 std::printf("Portrait: 240x160 native, %u full ray steps, %u exact edge refinements; dither complement, steering, STOP, pause/resume and mode tap passed\n",portraitSteps,resolved);
 if(argc>1)preview(argv[1],low,edge,other);
}
