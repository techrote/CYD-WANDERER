// Independent ray oracle and binary32 error-bound adversaries. Host only.
#include "../shared/workloads.hpp"
#include <array>
#include <cfenv>
#include <iomanip>
#include <iostream>
#include <limits>
using namespace rooflab;
static uint32_t rng=0xc001cafeu;
static uint32_t random32(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float random01(){return float(random32()>>8)*(1.f/16777216.f);}
static uint32_t bits(float f){uint32_t u;std::memcpy(&u,&f,4);return u;}
static bool equal(const Cavern::RayHit& a,const Cavern::RayHit& b){
 return a.hit==b.hit&&a.material==b.material&&a.axis==b.axis&&a.steps==b.steps&&a.x==b.x&&a.y==b.y&&a.z==b.z&&bits(a.distance)==bits(b.distance)&&a.diagonal==b.diagonal&&a.triangulated==b.triangulated;
}
int main(){try{
 require(std::numeric_limits<float>::is_iec559&&sizeof(float)==4,"binary32 required");
 require(std::fegetround()==FE_TONEAREST,"round-to-nearest required");
 uint64_t total=0,skipped=0,geometryDigest=14695981039346656037ull,hitDigest=geometryDigest;
#if defined(CAVERN_LAB_FIXED_DDA)
 uint64_t differences=0,presenceErrors=0,identityErrors=0,depthErrors=0,stepErrors=0,sameHit=0;
 double maxSameDepth=0,maxBothDepth=0;
 uint64_t depthBins[7]{};
#endif
 unsigned emptyBoxes=0,negativeCaught=0,scalarFallback=0;uint64_t certifiedCells=0;
 const auto population=cases(true);
 for(unsigned sample=0;sample<1024;++sample){
  Session s;auto test=population[sample%population.size()];configure(s,test);
  auto& c=s.game_;
  if(sample>=population.size()){
   // Private adversarial origins are not a movement benchmark. They deliberately
   // include one-ULP positions around grid planes and short-range limits.
   for(unsigned attempt=0;attempt<512;++attempt){
    float x=.01f+random01()*(Cavern::SizeX-.02f),y=.01f+random01()*(Cavern::SizeY-.02f),z=.01f+random01()*(Cavern::SizeZ-.02f);
    if(sample%4==0){x=float(unsigned(x))+.5f;y=float(unsigned(y))+.5f;z=float(unsigned(z))+.5f;}
    if(sample%4==1){x=std::nextafter(float(unsigned(x)),std::numeric_limits<float>::infinity());z=std::nextafter(float(unsigned(z)+1),-std::numeric_limits<float>::infinity());}
    if(c.material(int(x),int(y),int(z)))continue;
    c.state_.x=x;c.state_.feet=y-1.35f;c.state_.z=z;c.previous_=c.state_;break;
   }
  }
  Cavern::Projection f;c.startProjection(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native);
  require(f.valid_,"adversarial origin invalid");
#if defined(CAVERN_EMPTY_BRICKS)
  if(f.origin_.emptyCertified){
   ++emptyBoxes;
   for(int z=f.origin_.emptyLow[2];z<=f.origin_.emptyHigh[2];++z)
   for(int y=f.origin_.emptyLow[1];y<=f.origin_.emptyHigh[1];++y)
   for(int x=f.origin_.emptyLow[0];x<=f.origin_.emptyHigh[0];++x){require(!c.material(x,y,z),"empty certificate includes material");++certifiedCells;}
  }
#endif
  const auto originalScene=sceneHash(c);fnv(geometryDigest,&originalScene,sizeof(originalScene));
  for(unsigned r=0;r<2048;++r){
   float dx=random01()*2-1,dy=random01()*2-1,dz=random01()*2-1;
   if(r<216){const float d[]={-1.f,std::nextafter(-1.f,0.f),0.f,1e-8f,std::nextafter(1.f,0.f),1.f};dx=d[r%6];dy=d[(r/6)%6];dz=d[(r/36)%6];}
   if(std::abs(dx)+std::abs(dy)+std::abs(dz)<1e-7f){dx=1e-6f;++scalarFallback;}
   Cavern::RayY row{};row.dy=dy;row.step=dy>=0?1:-1;
   if(std::abs(dy)<1e-7f)row.delta=row.next=1e30f;
   else{row.delta=std::abs(1.f/dy);row.next=(dy>0?f.origin_.high[1]:f.origin_.low[1])*row.delta;}
#if defined(CAVERN_LAB_SHARED_Y)
   Cavern::prepareLabY(row,&f.origin_);
#endif
   const float limits[]={0.f,std::nextafter(1.f,0.f),1.f,std::nextafter(1.f,2.f),12.f,32.f,64.f,128.f};
   const float limit=limits[r%8];unsigned checks=0;
   const auto got=c.rayPrepared(f.origin_,row,dx,dz,limit,c.geometryMode(),checks);
   const auto expected=c.rayLimited(f.x_,f.eye_,f.z_,dx,dy,dz,limit);
#if defined(CAVERN_LAB_FIXED_DDA)
   differences+=!equal(got,expected);
   presenceErrors+=got.hit!=expected.hit;
   stepErrors+=got.steps!=expected.steps;
   if(got.hit&&expected.hit){
    const bool same=got.material==expected.material&&got.axis==expected.axis&&got.x==expected.x&&got.y==expected.y&&got.z==expected.z&&got.diagonal==expected.diagonal&&got.triangulated==expected.triangulated;
    identityErrors+=!same;depthErrors+=bits(got.distance)!=bits(expected.distance);
    const double err=std::abs(double(got.distance)-double(expected.distance));maxBothDepth=std::max(maxBothDepth,err);
    if(same){
     ++sameHit;maxSameDepth=std::max(maxSameDepth,err);
     unsigned bin=err==0?0:err<=1e-6?1:err<=1e-5?2:err<=1e-4?3:err<=1e-3?4:err<=1e-2?5:6;
     ++depthBins[bin];
    }
   }
#else
   if(!equal(got,expected)){
    std::cerr<<"mismatch origin="<<sample<<" ray="<<r<<" xyz="<<std::setprecision(9)<<f.x_<<','<<f.eye_<<','<<f.z_<<" direction="<<dx<<','<<dy<<','<<dz<<" limit="<<limit<<" got="<<got.hit<<','<<unsigned(got.axis)<<','<<unsigned(got.steps)<<','<<got.x<<','<<got.y<<','<<got.z<<','<<bits(got.distance)<<" expected="<<expected.hit<<','<<unsigned(expected.axis)<<','<<unsigned(expected.steps)<<','<<expected.x<<','<<expected.y<<','<<expected.z<<','<<bits(expected.distance)<<'\n';return 1;
   }
#endif
   require(got.emptySkipped<=got.steps,"skip exceeds logical steps");skipped+=got.emptySkipped;++total;
   uint32_t values[]={got.hit,got.material,got.axis,got.steps,uint32_t(got.x),uint32_t(got.y),uint32_t(got.z),bits(got.distance),got.diagonal,got.triangulated};
   fnv(hitDigest,values,sizeof(values));
#if defined(CAVERN_EMPTY_BRICKS)
   if(!negativeCaught&&r%127==126&&!f.origin_.material){
    auto broken=f.origin_;for(unsigned a=0;a<3;++a)broken.emptyLow[a]=0;
    broken.emptyHigh[0]=Cavern::SizeX-1;broken.emptyHigh[1]=Cavern::SizeY-1;broken.emptyHigh[2]=Cavern::SizeZ-1;broken.emptyCertified=true;
    const auto wrong=c.rayPrepared(broken,row,dx,dz,limit,c.geometryMode(),checks);
    if(!equal(wrong,expected))++negativeCaught;
   }
#endif
  }
  require(sceneHash(c)==originalScene,"ray oracle mutated geometry");
 }
 unsigned boundChecks=0;
 for(unsigned n=0;n<1000000;++n){
  const unsigned count=1+random32()%144;
  const float delta=std::ldexp(.5f+random01(),int(random32()%110)-25),next=random01()*delta;
  const float estimate=next+float(count-1)*delta;
  const float stop=estimate-estimate*(1.f/4096.f);
  float exact=next;for(unsigned k=1;k<count;++k)exact+=delta;
  require(stop<=exact,"binary32 conservative exit bound violated");++boundChecks;
 }
 float naive=.05f;for(unsigned k=0;k<100;++k)naive+=.1f;
 const float multiplied=.05f+100.f*.1f;
 require(bits(naive)!=bits(multiplied),"naive-add negative control did not differ");
#if defined(CAVERN_EMPTY_BRICKS)
 require(negativeCaught>0,"overbroad-empty negative control was not caught");
#endif
 std::cout<<"{\"rays\":"<<total<<",\"empty_boxes\":"<<emptyBoxes<<",\"certified_cells_checked\":"<<certifiedCells<<",\"scalar_steps_skipped\":"<<skipped<<",\"near_zero_directions_adjusted\":"<<scalarFallback<<",\"roundoff_bounds_checked\":"<<boundChecks<<",\"overbroad_empty_negative_rejected\":"<<negativeCaught<<",\"naive_add_bits\":"<<bits(naive)<<",\"multiply_bits\":"<<bits(multiplied)<<",\"scene_digest\":"<<geometryDigest<<",\"hit_digest\":"<<hitDigest<<",\"host_only\":true"
#if defined(CAVERN_LAB_FIXED_DDA)
 <<",\"approximate_only\":true,\"fraction_bits\":"<<CAVERN_LAB_FIXED_DDA<<",\"ray_record_differences\":"<<differences<<",\"hit_presence_errors\":"<<presenceErrors<<",\"both_hit_identity_errors\":"<<identityErrors<<",\"both_hit_depth_bit_errors\":"<<depthErrors<<",\"step_errors\":"<<stepErrors<<",\"same_hit_count\":"<<sameHit<<",\"max_same_hit_depth_error\":"<<std::setprecision(9)<<maxSameDepth<<",\"max_both_hit_depth_error\":"<<maxBothDepth<<",\"same_hit_depth_bins_0_1e6_1e5_1e4_1e3_1e2_gt\":["<<depthBins[0]<<','<<depthBins[1]<<','<<depthBins[2]<<','<<depthBins[3]<<','<<depthBins[4]<<','<<depthBins[5]<<','<<depthBins[6]<<']'
#endif
 <<"}\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
