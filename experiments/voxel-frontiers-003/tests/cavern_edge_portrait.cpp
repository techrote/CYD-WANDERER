#define main interlace_test_main
#include "cavern_interlace.cpp"
#undef main
#include <chrono>
using Raster=Cavern::Raster;
Image draw(Run& r,Raster m,unsigned quantum=4){
 r.panel.field=-1; Cavern::Projection f;Jobs jobs;FrameStats stats;
 r.session.portrait(m==Raster::Portrait);
 assert(r.session.beginBandedFrame(f,1,nullptr,nullptr,false,&jobs,true,true,quantum,Cavern::SurfaceReworked,-1,m));
 StripProjection pull(r.session,r.rows);
 assert(r.pipe.present(r.scene,{visions::Palette{}, {}, -1},r.panel,pull,stats));
 assert(stats.transmitted_pixels==76800&&stats.submissions==30&&pull.valid&&r.session.projectionComplete());
 assert(jobs.tasks==(m==Raster::Native?240u:m==Raster::Portrait?120u:60u));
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
 assert(portraitSteps>0);
 // RGB block geometry: within the 240-wide portrait viewport one source
 // sample covers 2 portrait columns by 4 rows, with a separate 80px panel.
 for(unsigned y=0;y<240;y+=2)for(unsigned x=80;x<320;x+=4){
  const auto v=other[y*320+x];
  for(unsigned yy=0;yy<2;++yy)for(unsigned xx=0;xx<4;++xx)
   assert(other[(y+yy)*320+x+xx]==v);
 }
 auto touch=[&](bool down,int x,int y){r.session.pointer(down,319-y,x);};
 const auto start=r.session.game().pose();
 touch(true,120,150);touch(true,151,97);
 for(int n=0;n<12;++n)r.session.advance(16667);
 assert(r.session.game().pose().speed>0&&r.session.game().pose().heading!=start.heading);
 touch(false,151,97);
 touch(true,190,265);r.session.advance(16667);
 assert(r.session.game().pose().speed==0);touch(false,190,265);
 touch(true,45,260);touch(false,45,260);assert(r.session.paused());
 draw(r,Raster::Portrait);
 touch(true,45,260);touch(false,45,260);assert(!r.session.paused());
 std::printf("Portrait: 240x240 square + 240x80 controls, %u ray steps; mirrored-axis check, steering, STOP, pause/resume passed\n",portraitSteps);
 if(argc>1)preview(argv[1],low,edge,other);
}
