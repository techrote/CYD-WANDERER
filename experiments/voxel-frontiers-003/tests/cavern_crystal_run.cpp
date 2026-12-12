#include "../cavern/session.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <queue>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
constexpr float Pi=3.14159265358979323846f;
static void frame(Session& s, Image& img, bool split){
 Cavern::Projection p;
 constexpr auto surface=Cavern::SurfaceReworked;
 if(split)assert(s.beginBandedFrame(p,1,nullptr,nullptr,false,nullptr,true,true,4,surface));
 else assert(s.beginFrame(1,nullptr,nullptr,false,nullptr,true,true,4,surface));
 for(int y=0;y<Height;++y){
  if(split)assert(s.projectDisplayRowsThrough(y+1));
  s.renderRow(y,0,Width,img.data()+y*Width);
 }
 assert(s.projectionComplete());s.endFrame();
}
static void pixel(FILE* f,uint16_t v){
 const unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};
 std::fwrite(rgb,1,3,f);
}
int main(int argc,char** argv){
 static_assert(Cavern::CrystalRun&&Cavern::ShapeLab);
 Session s;const auto& g=s.game();assert(s.bootControl());
 assert(g.geometryMode()==3&&g.cruiseSpeed()==8);
 s.speed(15);assert(g.cruiseSpeed()==12);
 for(int x=2;x<141;++x)for(int z=12;z<=16;++z)assert(g.traversable(x+.5f,1,z+.5f));
 assert(!g.traversable(142.5f,1,14.5f));
 std::array<std::array<bool,28>,144> visited{};
 std::queue<std::array<int,2>> q;
 auto push=[&](int x,int z){
  if(x<0||x>=144||z<0||z>=28||visited[x][z]||!g.traversable(x+.5f,1,z+.5f))return;
  visited[x][z]=true;q.push({x,z});
 };
 unsigned count=0;push(4,14);
 while(!q.empty()){
  const auto [x,z]=q.front();q.pop();++count;
  push(x-1,z);push(x+1,z);push(x,z-1);push(x,z+1);
 }
 assert(visited[44][5]&&visited[64][14]&&visited[80][22]&&visited[135][14]);
 // Test the centreline of each loop independent of alternative connections.
 auto loop=[&](int low,int high,int side){
  std::array<std::array<bool,28>,144> seen{};
  auto seek=[&](int x,int z){
   const int bend=std::min(8,std::min(x-low,high-x));
   if(x<low||x>high||std::abs(z-(14+side*bend))>3||seen[x][z]||
      !g.traversable(x+.5f,1,z+.5f))return;
   seen[x][z]=true;q.push({x,z});
  };
  seek(low,14);
  while(!q.empty()){
   const auto [x,z]=q.front();q.pop();
   seek(x+1,z);seek(x-1,z);seek(x,z+1);seek(x,z-1);
  }
  assert(seen[high][14]&&seen[(high+low)/2][14+side*8]);
 };
 loop(21,109,-1);loop(46,123,1);
 std::printf("floor reachability: %u connected body-clear centres; two independent loops; 5-cell continuous spine\n",count);
 auto drive=[&](Input in){
  const auto a=g.pose();s.step(in);const auto b=g.pose();
  const float delta=std::hypot(b.x-a.x,b.z-a.z);
  assert(delta<=.201f&&g.traversable(b.x,b.feet,b.z));return delta;
 };
 Input forward{};forward.y=1;Input reverse{};reverse.y=-1;Input brake{};brake.held=Brake;
 float peak=0;
 for(int i=0;i<820;++i)peak=std::max(peak,drive(forward));
 assert(peak>.199f&&g.pose().x>140&&g.pose().x<142&&g.pose().speed==0);
 for(int i=0;i<60;++i)assert(drive(forward)==0);
 for(int i=0;i<120;++i)drive(reverse);
 assert(g.pose().x<123&&g.pose().speed==-12);
 drive(brake);assert(g.pose().speed==0);
 // Camera aimed directly into crystal ornament: steering and contact share
 // the same body mask, even with split projection selected.
 unsigned contacts=0;
 for(unsigned k:{1u,2u,3u,6u}){
  assert(s.forestView(k));
  for(int i=0;i<360;++i){
   Input arc=forward;arc.x=(i/90%2?-.7f:.7f);drive(arc);
   if(g.pose().speed==0)++contacts;
  }
 }
 assert(contacts>0);
 std::printf("motion: peak %.4f cells/tick at 60Hz; wall hold, reverse, STOP; %u blocked branch/chamber ticks\n",peak,contacts);
 std::array<Image,7> imgs{};Image other{};
 unsigned wedge=0,triangle=0;
 for(unsigned i=0;i<imgs.size();++i){
  assert(s.forestView(i));
  frame(s,imgs[i],false);frame(s,other,true);assert(imgs[i]==other);
  const auto p=g.pose();const float sh=std::sin(p.heading),ch=std::cos(p.heading),sp=std::sin(p.pitch),cp=std::cos(p.pitch);
  unsigned w=0,t=0;
  for(int y=0;y<Cavern::RenderHeight;++y)for(int x=0;x<Cavern::RenderWidth;++x){
   const float u=(x+.5f-Cavern::RenderWidth*.5f)/110.f,v=(Cavern::RenderHeight*.5f-y-.5f)/110.f,fw=cp-v*sp;
   const auto h=g.ray(p.x,p.feet+1.35f,p.z,sh*fw+ch*u,sp+v*cp,ch*fw-sh*u);
   if(h.diagonal){if(h.triangulated)++t;else ++w;}
  }
  std::printf("view %u: wedge=%u triangle=%u rays, %u geometry checks\n",i,w,t,g.shapeChecks());
  wedge+=w;triangle+=t;
 }
 assert(wedge>500&&triangle>500);
 if(argc>1){
  auto* fp=std::fopen(argv[1],"wb");assert(fp);
  std::fprintf(fp,"P6\n960 480\n255\n");
  for(unsigned r=0;r<2;++r)for(int y=0;y<Height;++y)for(unsigned i:r?std::array<unsigned,3>{3,4,6}:std::array<unsigned,3>{0,1,2})
   for(int x=0;x<Width;++x)pixel(fp,imgs[i][y*Width+x]);
  std::fclose(fp);
 }
 if(argc>2){
  auto* fp=std::fopen(argv[2],"wb");assert(fp);std::fprintf(fp,"P6\n576 112\n255\n");
  for(int z=0;z<112;++z)for(int x=0;x<576;++x){
   const int a=x/4,b=z/4;
   pixel(fp, a==4&&b==14?0xfe62:g.material(a,1,b)==3?0x4edf:visited[a][b]?0x22cc:0x0844);
  }
  std::fclose(fp);
 }
}
