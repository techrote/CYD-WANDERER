#include "../cavern/fixtures.hpp"
#include "../cavern/session.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace tangents;
using namespace tangents::cavern;
using Image=std::array<uint16_t,Width*Height>;
struct Split final:visions::ComputeExecutor{
 void forRows(unsigned n,Function f,void* p)override{f(p,n/2,n);f(p,0,n/2);}
};
void capture(Session& s,Image& out,unsigned mode,bool ui,visions::ComputeExecutor* c=nullptr,bool cache=true,unsigned rows=4){
 assert(s.beginFrame(.5f,nullptr,nullptr,mode==1,c,mode==2,cache,rows));
 for(int y=0;y<Height;++y){
  uint16_t* row=out.data()+y*Width;
  if(ui)s.renderRow(y,0,Width,row);
  else s.game().renderRow(y,0,Width,row);
 }
 s.endFrame();
}
void write(const char* path,const Image& a,const Image& b,const Image& c){
 if(!path)return;
 auto* out=std::fopen(path,"wb");assert(out);
 std::fprintf(out,"P6\n%d %d\n255\n",Width*3,Height);
 for(int y=0;y<Height;++y)for(const auto* image:{&a,&b,&c})
  for(int x=0;x<Width;++x){const auto v=(*image)[y*Width+x];unsigned char rgb[]={uint8_t((v>>11)*255/31),uint8_t(((v>>5)&63)*255/63),uint8_t((v&31)*255/31)};std::fwrite(rgb,1,3,out);}
 std::fclose(out);
}
int main(int argc,char** argv){
 Session s;Image grid{},flat{},lit{},second{};Split split;
 capture(s,grid,0,false);capture(s,flat,1,false);capture(s,lit,2,false);
 assert(grid!=flat&&flat!=lit&&grid!=lit);
 write(argc>1?argv[1]:nullptr,grid,flat,lit);
 capture(s,second,2,true);assert(second!=lit);
 const auto state=s.game().stateHash();
 assert(s.bootControl()&&s.cleanView()&&!s.paused());
 capture(s,second,2,true,&split);assert(second==lit); // all rows, no hidden backdrop
 assert(state==s.game().stateHash());
 s.pointer(true,283,7);s.pointer(true,318,7);s.advance(35000);s.pointer(false,318,7);
 assert(!s.paused()&&std::abs(s.game().pose().heading-1.5707963f)>.001f); // former menu button now world
 assert(s.bootControl()&&!s.cleanView());
 s.pointer(true,285,7);s.pointer(false,285,7);
 assert(s.paused());assert(s.bootControl()&&!s.paused()&&!s.cleanView());
 unsigned frames=0,changed=0,complete=0;
 for(unsigned route=0;route<3;++route){
  Session v;fixtures::Pilot pilot;pilot.reset(route==0,route==1,route==2);
  for(unsigned tick=0;tick<11000;++tick){
   const auto status=v.game().status();
   if(tick%93==0||status.complete){
    std::array<uint8_t,Cavern::SaveBytes> before{},after{};
    assert(v.save(before.data(),before.size()));
    const auto h=v.game().stateHash();
    capture(v,flat,1,false);const auto rays=v.game().frameSteps();const auto max=v.game().maxRaySteps();
    capture(v,lit,2,false);capture(v,second,2,false,&split);
    assert(lit==second);capture(v,second,2,false,nullptr,false);assert(lit==second);
    capture(v,second,2,false,&split,true,8);
    assert(lit==second&&v.game().frameSteps()==rays&&v.game().maxRaySteps()==max);
    assert(v.save(after.data(),after.size())&&before==after&&v.game().stateHash()==h);
    ++frames;changed+=lit!=flat;
   }
   if(status.complete){++complete;break;}
   v.step(pilot.next(status,v.game().climbing()));
  }
 }
 assert(complete==3&&changed>100);
 std::printf("%u exact vertex-lit original/cache/4-row/8-row frames; %u differ from flat; HUD mask zero diff when hidden; BOOT restore and former menu hit region passed.\n",frames,changed);
}
