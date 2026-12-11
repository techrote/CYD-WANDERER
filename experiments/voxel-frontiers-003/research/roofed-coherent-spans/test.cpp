#include "coherent.hpp"
#include "../../cavern/fixtures.hpp"
#include "../../cavern/session.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace roofspan;
using tangents::cavern::Session;
constexpr unsigned W=Cavern::RenderWidth,H=Cavern::RenderHeight;
using Row=std::array<Vec,W>;
using Hits=std::array<Cavern::RayHit,W>;
struct Counts {uint64_t total=0, accepted=0, saved=0, rejected=0, invalid=0, texel=0; double error=0;};
static bool identity(const Cavern::RayHit& a,const Cavern::RayHit& b){
 return a.hit==b.hit&&a.axis==b.axis&&a.material==b.material&&a.steps==b.steps&&
        a.x==b.x&&a.y==b.y&&a.z==b.z;
}
static int quant(float v,int center){
 return center*8+((std::clamp(int((v-center)*256.f),0,256)+16)>>5);
}
static void evaluate(const Cavern& c,const Row& row,const Vec& p,const Hits& oracle,unsigned block,Counts& s){
 for(unsigned k=0;k<W;k+=block){
  const unsigned end=std::min(k+block,W)-1;
  assert(end>k);
  s.total+=end-k+1;
  const auto a=endpoint(c,p,row[k]),b=endpoint(c,p,row[end]);
  if(!same(a,b,row[k],row[end])){++s.rejected;continue;}
  s.accepted+=end-k+1;s.saved+=end-k-1;
  const auto uv=uvAxes(a.hit.axis);
  const int corner[]={a.hit.x,a.hit.y,a.hit.z};
  const Perspective span(p,row[k],row[end],a.hit,int(end-k));
  for(unsigned x=k;x<=end;++x){
   const auto& expected=oracle[x];
   if(!identity(a.hit,expected)){++s.invalid;continue;}
   const auto d=span.reciprocal(x-k);
   const auto calc=span.sample(x-k,d),ref=hitUv(p,row[x],expected);
   s.error=std::max({s.error,std::abs(d-expected.distance),double(std::abs(calc.u-ref.u)),double(std::abs(calc.v-ref.v))});
   if(a.hit.material!=6&&(quant(calc.u,corner[uv[0]])!=quant(ref.u,corner[uv[0]])||
                           quant(calc.v,corner[uv[1]])!=quant(ref.v,corner[uv[1]])))++s.texel;
  }
 }
}
static uint64_t produce(const Cavern& c,const Row& row,const Vec& p,bool reuse){
 uint64_t sum=0;
 const auto add=[&](const Cavern::RayHit& h,const UV& uv){
  // Consume the same outputs a downstream texture shader needs without
  // letting the optimizer remove the candidate's UV or reference work.
  sum+=unsigned(h.material)+unsigned(h.steps)+int(uv.u*16)+int(uv.v*16);
 };
 const auto reference=[&](unsigned i){
  const Vec& r=row[i];
  auto h=c.ray(p[0],p[1],p[2],r[0],r[1],r[2]);
  add(h,hitUv(p,r,h));
 };
 for(unsigned k=0;k<W;k+=8){
  const auto e=k+7;
  if(reuse){
   const auto a=endpoint(c,p,row[k]),b=endpoint(c,p,row[e]);
   if(same(a,b,row[k],row[e])){
    const Perspective span(p,row[k],row[e],a.hit,7);
    for(unsigned i=0;i<8;++i)add(a.hit,span.sample(i,span.reciprocal(i)));
    continue;
   }
  }
  for(unsigned i=k;i<=e;++i)reference(i);
 }
 return sum;
}
int main(){
 Session s;tangents::cavern::fixtures::Pilot pilot;pilot.reset(true,false,false);
 unsigned frames=0;bool complete=false;
 constexpr unsigned sizes[]={4,8,16,32};
 Counts result[4];
 using Clock=std::chrono::steady_clock;
 Clock::duration referenceTime{},candidateTime{};
 uint64_t check[2]{};
 for(unsigned tick=0;tick<11000;++tick){
  const auto& game=s.game();const auto status=game.status();const auto x=game.pose();
  if(tick%41==0||status.complete){
   ++frames;
   const Vec p{x.x,x.feet+1.35f,x.z};
   const float sh=std::sin(x.heading),ch=std::cos(x.heading),sp=std::sin(x.pitch),cp=std::cos(x.pitch);
   for(unsigned y=0;y<H;++y){
    const float v=(H*.5f-y-.5f)/110.f,fw=cp-v*sp,dy=sp+v*cp;
    Row row{};Hits oracle{};
    for(unsigned i=0;i<W;++i){
     const float u=(i+.5f-W*.5f)/110.f;
     auto& r=row[i]; r={sh*fw+ch*u,dy,ch*fw-sh*u};
     oracle[i]=game.ray(p[0],p[1],p[2],r[0],r[1],r[2]);
    }
    if(frames%4==1){
     for(unsigned order=0;order<2;++order){
      const bool reuse=((order+y)&1u)!=0;
      const auto start=Clock::now();
      check[reuse]+=produce(game,row,p,reuse);
      (reuse?candidateTime:referenceTime)+=Clock::now()-start;
     }
    }
    for(unsigned i=0;i<4;++i)evaluate(game,row,p,oracle,sizes[i],result[i]);
   }
  }
  if(status.complete){complete=true;break;}
  s.step(pilot.next(status,game.climbing()));
 }
 assert(complete&&frames>=100);
 std::printf("%u routed camera poses; actual game occupancy and public DDA reference\n",frames);
 std::printf("Host timing (ray + UV only): public DDA %.2f ms, gated block-8 %.2f ms; consumed %llu/%llu\n",
   std::chrono::duration<double,std::milli>(referenceTime).count(),
   std::chrono::duration<double,std::milli>(candidateTime).count(),
   (unsigned long long)check[0],(unsigned long long)check[1]);
 for(unsigned i=0;i<4;++i){
  const auto v=result[i];const double pct=100./v.total;
  std::printf("block=%2u pixels=%llu cert=%llu (%.3f%%) interior=%llu (%.3f%%) reject=%llu identity_mismatch=%llu texel_mismatch=%llu max_depth_or_uv=%.9f\n",
    sizes[i],(unsigned long long)v.total,(unsigned long long)v.accepted,v.accepted*pct,(unsigned long long)v.saved,v.saved*pct,
    (unsigned long long)v.rejected,(unsigned long long)v.invalid,(unsigned long long)v.texel,v.error);
  assert(v.accepted&&v.invalid==0&&v.error<0.0001);
 }
}
