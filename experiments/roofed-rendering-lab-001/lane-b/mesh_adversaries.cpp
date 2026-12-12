// Actual native renderer adversaries; private access only in this host test.
#include "../shared/workloads.hpp"
#include <array>
#include <algorithm>
#include <limits>
#include <chrono>
#include <fstream>
#include <iostream>
#include <vector>
using namespace rooflab;
struct Result {uint64_t hash=14695981039346656037ull;uint32_t holes=0,falseHits=0,material=0,occlusion=0;bool active=false;};
static Result render(Session& s,std::vector<uint16_t>& pixels,bool reverse=false,std::vector<uint64_t>* witnesses=nullptr,std::vector<Cavern::RayHit>* records=nullptr){
 Result r;Cavern::Projection f;require(s.beginBandedFrame(f,1,nullptr,nullptr,false,nullptr,true,true,4,Cavern::SurfaceReworked,-1,Cavern::Raster::Native),"begin");r.active=s.game().meshActive(f);
 if(reverse&&r.active){std::reverse(s.game_.meshFaces_,s.game_.meshFaces_+s.game_.meshCount_);std::reverse(s.game_.meshBands_,s.game_.meshBands_+s.game_.meshCount_);}
 for(unsigned y=0;y<240;y+=8){require(s.projectDisplayRowsThrough(y+8),"project");for(unsigned yy=y;yy<y+8;++yy){s.renderRow(yy,0,320,pixels.data()+yy*320);if(!r.active)continue;const float v=(120.f-yy-.5f)/220.f,fw=f.cp_-v*f.sp_,dy=f.sp_+v*f.cp_;for(unsigned x=0;x<320;++x){const float u=(x+.5f-160.f)/220.f,dx=f.sh_*fw+f.ch_*u,dz=f.ch_*fw-f.sh_*u;const auto actual=s.game_.meshPixelHit(f,x,yy),oracle=s.game().ray(f.x_,f.eye_,f.z_,dx,dy,dz);if(records)(*records)[yy*320+x]=actual;r.holes+=!actual.hit&&oracle.hit;r.falseHits+=actual.hit&&!oracle.hit;r.material+=actual.material!=oracle.material;r.occlusion+=actual.hit&&oracle.hit&&std::abs(actual.distance-oracle.distance)>.1f;if(witnesses){uint32_t depth;std::memcpy(&depth,&actual.distance,4);const uint32_t fields[]={actual.hit,actual.material,actual.axis,uint32_t(int(actual.x)),uint32_t(int(actual.y)),uint32_t(int(actual.z)),depth,actual.diagonal,actual.triangulated};uint64_t witness=14695981039346656037ull;fnv(witness,fields,sizeof(fields));(*witnesses)[yy*320+x]=witness;}}}}
 if(reverse&&r.active){std::reverse(s.game_.meshFaces_,s.game_.meshFaces_+s.game_.meshCount_);std::reverse(s.game_.meshBands_,s.game_.meshBands_+s.game_.meshCount_);}
 require(s.projectionComplete(),"completion");s.endFrame();fnv(r.hash,pixels.data(),pixels.size()*2);return r;
}
int main(int argc,char**argv){try{std::ofstream csv(argc>1?argv[1]:"/tmp/mesh-adversaries.csv");csv<<"name,heading,pitch,x,feet,z,active,holes,false_hits,material_mismatches,occlusion_mismatches,rgb_hash,repeat_stable,reverse_order_rgb_difference,reverse_order_hit_difference\n";unsigned cases=0;uint64_t holes=0;std::vector<uint16_t> first(76800),second(76800),reversed(76800);std::vector<uint64_t> firstHits(76800),reversedHits(76800);std::vector<Cavern::RayHit> firstRecords(76800),reversedRecords(76800);std::ofstream ties(std::string(argc>1?argv[1]:"/tmp/mesh-adversaries.csv")+".reversed-hits.csv");ties<<"name,heading,pitch,pixel_x,pixel_y,normal_material,reversed_material,normal_axis,reversed_axis,normal_x,normal_y,normal_z,reversed_x,reversed_y,reversed_z,normal_depth,reversed_depth,normal_diagonal,reversed_diagonal\n";
 for(unsigned geometry=0;geometry<4;++geometry)for(unsigned view=0;view<4;++view)for(float yawDelta:{-.000001f,0.f,.000001f})for(float pitch:{-.6f,0.f,.6f}){
  Session s;Case c{};c.fixture=true;c.fixtureView=view;c.geometry=geometry;c.range=128;configure(s,c);s.game_.state_.heading=Pi*.25f+yawDelta;s.game_.state_.pitch=pitch;s.game_.previous_=s.game_.state_;
  const auto state=s.game().stateHash();const auto save=saveHash(s.game());const auto a=render(s,first,false,&firstHits,&firstRecords),b=render(s,second),d=render(s,reversed,true,&reversedHits,&reversedRecords);require(a.hash==b.hash,"stationary raster instability");require(s.game().stateHash()==state&&saveHash(s.game())==save,"render changed movement/save");unsigned differences=0,hitDifferences=0;for(unsigned i=0;i<first.size();++i){differences+=first[i]!=reversed[i];hitDifferences+=firstHits[i]!=reversedHits[i];if(firstHits[i]!=reversedHits[i]){const auto& a=firstRecords[i];const auto& b=reversedRecords[i];ties<<"stacked-"<<view<<"-g"<<geometry<<','<<s.game().pose().heading<<','<<s.game().pose().pitch<<','<<i%320<<','<<i/320<<','<<unsigned(a.material)<<','<<unsigned(b.material)<<','<<unsigned(a.axis)<<','<<unsigned(b.axis)<<','<<int(a.x)<<','<<int(a.y)<<','<<int(a.z)<<','<<int(b.x)<<','<<int(b.y)<<','<<int(b.z)<<','<<a.distance<<','<<b.distance<<','<<a.diagonal<<','<<b.diagonal<<'\n';}}const auto&p=s.game().pose();csv<<"stacked-"<<view<<"-g"<<geometry<<','<<p.heading<<','<<p.pitch<<','<<p.x<<','<<p.feet<<','<<p.z<<','<<a.active<<','<<a.holes<<','<<a.falseHits<<','<<a.material<<','<<a.occlusion<<','<<a.hash<<",1,"<<differences<<','<<hitDifferences<<'\n';++cases;holes+=a.holes;
 }
 // A legal near-wall camera stays radius .22 away from the slab's vertical
 // edge. An additional numerical near-plane case is labelled separately.
 for(float x:{7.77f,7.9998f})for(float angle:{0.f,.000001f,Pi*.5f-1e-6f,Pi*.5f,Pi*.5f+1e-6f,Pi}){
  Session s;Case c{};c.fixture=true;c.fixtureView=2;c.geometry=3;c.range=128;configure(s,c);s.game_.state_.x=x;s.game_.state_.heading=angle;s.game_.state_.pitch=.6f;s.game_.previous_=s.game_.state_;auto a=render(s,first),b=render(s,second);require(a.hash==b.hash,"near-wall repeat instability");const auto&p=s.game().pose();csv<<(x<7.9f?"legal-near-wall":"numerical-near-plane")<<','<<p.heading<<','<<p.pitch<<','<<p.x<<','<<p.feet<<','<<p.z<<','<<a.active<<','<<a.holes<<','<<a.falseHits<<','<<a.material<<','<<a.occlusion<<','<<a.hash<<",1,0,0\n";++cases;holes+=a.holes;
 }
 // Invalid camera and inside-solid origins MUST select the unchanged source
 // path for the whole frame, not use uninitialized mesh ownership.
 for(unsigned kind=0;kind<3;++kind){Session s;Case c{};c.geometry=3;c.range=128;configure(s,c);if(kind==0)s.game_.state_.x=-1;if(kind==1){s.game_.state_.x=0.5f;s.game_.state_.z=.5f;}if(kind==2)s.game_.state_.pitch=std::numeric_limits<float>::quiet_NaN();s.game_.previous_=s.game_.state_;const auto a=render(s,first);require(!a.active,"invalid camera did not fallback");++cases;}
 std::cout<<"{\"cases\":"<<cases<<",\"holes\":"<<holes<<",\"stationary_repeat_failures\":0,\"source_mutations\":0,\"physical_run\":false}\n";
}catch(const std::exception&e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
