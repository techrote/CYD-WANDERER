#define main control_interlace_main
#include "cavern_interlace.cpp"
#undef main
#include <chrono>
using Raster=Cavern::Raster;
static uint32_t drawRaster(Run& r,Raster mode,unsigned quantum){
 r.panel.field=-1;
 Cavern::Projection f;Jobs jobs;FrameStats stats;
 assert(r.session.beginBandedFrame(f,1,nullptr,nullptr,false,&jobs,true,true,quantum,Cavern::SurfaceReworked,-1,mode));
 StripProjection pull(r.session,r.rows);
 assert(r.pipe.present(r.scene,{visions::Palette{}, {}, -1},r.panel,pull,stats));
 assert(stats.transmitted_pixels==76800&&stats.submissions==30&&!r.panel.active&&pull.valid&&r.session.projectionComplete());
 assert(jobs.tasks==(mode==Raster::Native?240u:mode==Raster::Half?60u:120u));
 if(mode==Raster::Native){
  std::array<uint16_t,Width> poison{};poison.fill(0x33ab);
  r.session.renderRow(0,0,Width,poison.data());
  assert(std::all_of(poison.begin(),poison.end(),[](auto v){return v==0x33ab;}));
 }
 r.session.endFrame();
 return r.session.game().frameSteps();
}
int main(){
 Run r;assert(r.session.bootControl());
 for(auto q:{4u,8u}){
  assert(r.session.forestView(0));drawRaster(r,Raster::Full,q);const Image a=r.panel.image;
  assert(r.session.forestView(6));const auto refSteps=drawRaster(r,Raster::Full,q);const Image b=r.panel.image;
  assert(a!=b);
  assert(r.session.forestView(0));drawRaster(r,Raster::Full,q);
  assert(r.session.forestView(6));const auto first=drawRaster(r,Raster::Noise0,q);
  for(unsigned y=0;y<120;++y)for(unsigned i=0;i<80;++i){
   const unsigned x=Cavern::noiseColumn(i,y,false);
   assert((x^1)==Cavern::noiseColumn(i,y,true));
   for(unsigned sub=0;sub<4;++sub){
    const unsigned off=(y*2+(sub>>1))*Width+(x*2+(sub&1));
    assert(r.panel.image[off]==b[off]);
    assert(r.panel.image[off^2u]==a[off^2u]);
   }
  }
  assert(first+drawRaster(r,Raster::Noise1,q)==refSteps&&r.panel.image==b);
  const auto half=drawRaster(r,Raster::Half,q);
  for(unsigned y=0;y<Height;y+=4)for(unsigned z=1;z<4;++z)
   assert(std::equal(r.panel.image.begin()+y*Width,r.panel.image.begin()+(y+1)*Width,r.panel.image.begin()+(y+z)*Width));
  unsigned xDetail=0,yDetail=0;
  const auto native=drawRaster(r,Raster::Native,q);
  for(unsigned y=0;y<Height;y+=2)for(unsigned x=0;x<Width;x+=2){
   const auto yx=y*Width+x;
   xDetail+=r.panel.image[yx]!=r.panel.image[yx+1];
   yDetail+=r.panel.image[yx]!=r.panel.image[yx+Width];
  }
  assert(xDetail>100&&yDetail>100);
  // Each 8-row present uses both producer modes without rereading expired rows.
  const Image hi=r.panel.image;
  drawRaster(r,Raster::Native,q==4?8:4);assert(r.panel.image==hi);
  drawRaster(r,Raster::Full,q);assert(r.panel.image==b);
  std::printf("q%u: full=%u rays-steps; noise0=%u; half-height=%u; native=%u; subpixel changes x=%u y=%u\n",q,refSteps,first,half,native,xDetail,yDetail);
 }
 for(const auto mode:{Raster::Full,Raster::Noise0,Raster::Half,Raster::Native}){
  using Clock=std::chrono::steady_clock;
  const auto start=Clock::now();
  for(unsigned n=0;n<10;++n)drawRaster(r,mode,4);
  std::printf("host-only raster=%u mean-ms=%.3f\n",unsigned(mode),std::chrono::duration<double,std::milli>(Clock::now()-start).count()/10);
 }
}
