#include "cavern/session.hpp"
#include "cavern/fixtures.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
using namespace tangents;
int main(int argc,char**argv){
 const std::filesystem::path out=argc>1?argv[1]:"balcony";std::filesystem::create_directories(out);
 cavern::Session s;cavern::fixtures::Pilot pilot;pilot.reset(true,false,true);unsigned tick=0;
 std::ofstream trace(out/"ordinary-input.csv");trace<<"tick,turn,drive,pitch,held,pressed,x,y,z,heading,view_pitch\n";trace<<std::setprecision(9);
 const auto step=[&](const Input& in){
  const bool keys[]={in.x<0,in.x>0,in.y>0,in.y<0,bool(in.pressed&Action),bool(in.pressed&Alternate),bool(in.held&Brake),bool(in.pressed&Recenter),in.throttle>0,in.throttle<0};
  for(unsigned k=0;k<10;++k)s.key(Key(k),keys[k]);s.advance(tick%3==2?16666:16667);++tick;
  const auto p=s.game().status();trace<<tick<<','<<in.x<<','<<in.y<<','<<in.throttle<<','<<in.held<<','<<in.pressed<<','<<p.x<<','<<p.y<<','<<p.z<<','<<p.heading<<','<<p.pitch<<'\n';
 };
 const auto image=[&](const char* name){
  std::ofstream file(out/(std::string(name)+".ppm"),std::ios::binary);file<<"P6\n320 240\n255\n";std::array<uint16_t,320> row;
  if(!s.beginFrame(1))std::abort();uint32_t hash=2166136261u;
  for(int y=0;y<240;++y){s.renderRow(y,0,320,row.data());for(auto px:row){hash=(hash^uint8_t(px))*16777619u;hash=(hash^uint8_t(px>>8))*16777619u;const char rgb[]={char(((px>>11)*255+15)/31),char((((px>>5)&63)*255+31)/63),char(((px&31)*255+15)/31)};file.write(rgb,3);}}
  s.endFrame();const auto p=s.game().status();std::cout<<"{\"view\":\""<<name<<"\",\"tick\":"<<tick<<",\"x\":"<<p.x<<",\"y\":"<<p.y<<",\"z\":"<<p.z<<",\"heading\":"<<p.heading<<",\"pitch\":"<<p.pitch<<",\"rgb565_fnv1a\":"<<hash<<",\"authority\":\"ordinary Session keyboard controls\"}\n";
 };
 image("camp-opening");
 bool nave=false,pump=false,gallery=false;
 bool reached=false;
 for(unsigned n=0;n<10000;++n){const auto p=s.game().status();
  if(!nave&&p.y==1&&p.x>20&&p.x<23&&p.z>12.5f&&p.z<14.5f){image("lower-nave");nave=true;}
  if(!pump&&p.y==1&&p.x>26&&p.z>22&&p.z<24.5f){image("lower-pump");pump=true;}
  if(!gallery&&p.y==5&&s.game().restored()==7&&p.x>15&&p.x<17&&p.z>24&&p.z<27){image("high-return-gallery");gallery=true;}

  if(p.y==5&&s.game().restored()==7&&p.x>10&&p.x<11&&p.z>17.8f&&p.z<18.2f){reached=true;break;}
  step(pilot.next(p,s.game().climbing()));
 }
 if(!reached){std::cerr<<"Could not reach real balcony\n";return 2;}
 const auto observe=[&](float heading,bool down){
  for(unsigned n=0;n<150;++n){Input in;in.held=Brake;float delta=heading-s.game().pose().heading;while(delta>3.14159265f)delta-=6.2831853f;while(delta<-3.14159265f)delta+=6.2831853f;in.x=delta>.02f?1:delta<-.02f?-1:0;
   if(down)in.throttle=-1;else in.pressed=n==0?Recenter:0;step(in);
  }
 };

 observe(1.57079632679f,true);image("balcony-look-down");
 for(unsigned n=0;n<70;++n){Input in;in.y=1;step(in);}
 observe(1.57079632679f,true);image("balcony-rail-look-down");
 observe(3.14159265359f,false);image("along-western-gallery");
 cavern::fixtures::Pilot east;east.count=3;
 east.route[0]={cavern::fixtures::Kind::Walk,11.5f,14.5f};
 east.route[1]={cavern::fixtures::Kind::Walk,15.5f,14.5f};
 east.route[2]={cavern::fixtures::Kind::Walk,15.5f,18.2f};
 for(unsigned n=0;n<5000&&east.current<east.count;++n)step(east.next(s.game().status(),s.game().climbing()));
 if(east.current!=east.count){std::cerr<<"Could not reach eastern balcony by ordinary input\n";return 3;}
 observe(-1.57079632679f,true);image("balcony-open-edge-look-down");
}
