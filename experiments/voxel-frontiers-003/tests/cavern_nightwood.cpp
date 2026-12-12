#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace tangents;
using namespace tangents::cavern;
using Picture=std::array<uint16_t,Width*Height>;
static void render(Session& s,Picture& im,bool banded,unsigned surface){
 Cavern::Projection f;
 if(banded)assert(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,surface));
 else assert(s.beginFrame(1,nullptr,nullptr,false,nullptr,true,true,4,surface));
 assert(!s.drawDistance(12)&&!s.forestView(0));
 for(int y=0;y<Height;++y){
  if(banded)assert(s.projectDisplayRowsThrough(y+1));
  s.game().renderRow(y,0,Width,im.data()+y*Width);
 }
 assert(s.projectionComplete());s.endFrame();
}
static void dump(const char* file,const Picture& a,const Picture& b){
 auto* f=std::fopen(file,"wb");assert(f);std::fprintf(f,"P6\n640 240\n255\n");
 for(int y=0;y<240;++y)for(const auto* im:{&a,&b})for(int x=0;x<320;++x){
  const auto v=(*im)[y*320+x];const unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
  std::fwrite(rgb,1,3,f);
 }
 std::fclose(f);
}
int main(int argc,char** argv){
 static_assert(Cavern::NightForest);
 Session s; assert(s.bootControl()&&s.cleanView());
 const auto& world=s.game();
 assert(!s.drawDistance(25)&&world.drawDistance()==48&&!s.forestView(6));
 unsigned trunks=0;for(int z=0;z<Cavern::SizeZ;++z)for(int x=0;x<Cavern::SizeX;++x)trunks+=world.material(x,1,z)==3||world.material(x,1,z)==4;
 assert(trunks>=35);
 // Main trail and interior bypass are genuinely traversable, not painted.
 for(int x=3;x<31;++x)assert(world.traversable(x+.5f,1,16.5f));
 for(int z=3;z<30;++z)assert(world.traversable(14.5f,1,z+.5f));
 for(int z=4;z<=16;++z)assert(world.traversable(4.5f,1,z+.5f));
 assert(s.forestView(0));Input in{};in.y=1;
 for(int i=0;i<300;++i)s.step(in);
 assert(world.pose().x>11&&world.pose().x<16&&std::abs(world.pose().z-16.5f)<.01f);
 assert(s.forestView(0));
 assert(!world.ray(24.5f,2.35f,16.5f,0,1,0).hit);
 Picture a{},b{},full{},near48{},near12{},farSide{};
 unsigned pop=0;
 std::array<unsigned,3> far{};
 for(unsigned v=0;v<(Cavern::LongForest?6u:4u);++v){
  assert(s.forestView(v));const auto old=world.stateHash();
  std::array<uint8_t,Cavern::SaveBytes> save{},after{};assert(s.save(save.data(),save.size()));
  unsigned previous=0;
  for(unsigned r:{12u,18u,24u,32u,48u,64u,96u}){
   if(r>48&&!Cavern::LongForest)continue;
   assert(s.drawDistance(r));
   const auto start=std::chrono::steady_clock::now();
   for(int k=0;k<5;++k)render(s,a,true,Cavern::SurfaceReworked);
   const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/5;
   assert(world.lastDrawDistance()==r&&world.frameSteps()>=previous);
   previous=world.frameSteps();
   if(v==0&&r>=48)far[r==48?0:r==64?1:2]=previous;
   render(s,full,false,Cavern::SurfaceReworked);assert(full==a);
   render(s,b,true,Cavern::SurfaceReworked|Cavern::SurfaceScanline);assert(b==a&&world.frameSteps()==previous);
   assert(s.save(after.data(),after.size())&&after==save&&world.stateHash()==old);
   std::printf("view=%u cap=%u steps=%u peak=%u host_ms=%.3f\n",v,r,previous,world.maxRaySteps(),ms);
   if(v==0&&r==(Cavern::LongForest?96:12))near12=a;
   if(v==0&&r==48)near48=a;
   if(v==1&&r==48&&argc>2)dump(argv[2],near48,a);
   if(v==4&&r==48)farSide=a;
   if(v==5&&r==48&&argc>3)dump(argv[3],farSide,a);
  }
 }
 for(unsigned i=0;i<a.size();++i)pop+=near48[i]!=near12[i];
 assert(pop>100);
 if constexpr(Cavern::LongForest){
  assert(far[2]>far[1]&&far[1]>far[0]);
  assert(world.material(84,0,10)==6);
  assert(s.forestView(0));const auto oldRange=world.drawDistance();
  Input action{};action.pressed=Action;
  s.step(action);assert(world.drawDistance()!=oldRange);
  for(int i=0;i<20;++i)s.step(Input{});assert(world.drawDistance()==48);
  for(int x=3;x<110;++x)assert(world.traversable(x+.5f,1,16.5f));
 }
 if(argc>1)dump(argv[1],near48,near12);
 if constexpr(Cavern::LongForest)if(argc>4){
  auto* f=std::fopen(argv[4],"wb");assert(f);constexpr int scale=6;
  std::fprintf(f,"P6\n%d %d\n255\n",Cavern::SizeX*scale,Cavern::SizeZ*scale);
  constexpr unsigned char palette[][3]={{22,35,49},{71,79,91},{118,101,77},{83,54,42},{142,142,128},{227,156,83},{59,116,148},{46,75,64}};
  for(int z=0;z<Cavern::SizeZ*scale;++z)for(int x=0;x<Cavern::SizeX*scale;++x){
   auto m=world.material(x/scale,1,z/scale);if(!m)m=world.material(x/scale,0,z/scale);
   if(world.material(x/scale,2,z/scale)==5)m=5;
   std::fwrite(palette[m&7],1,3,f);
  }
  std::fclose(f);
 }
 std::printf("%u trunks; %u changed display pixels at the long trail 48 vs alternate range\n",trunks,pop);
}
