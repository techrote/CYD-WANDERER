// Exact public save/load contract. Crystal Run does not open NVS.
#include "cavern/session.hpp"
#include "common/progress.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
using namespace tangents;
using namespace tangents::cavern;
using Save=std::array<uint8_t,Cavern::SaveBytes>;
static void crc(Save& s){CampaignProgress::put(s.data()+60,CampaignProgress::crc(s.data(),60));}
int main(){
 unsigned checks=0;
 for(float speed:{.6f,1.5f,3.f,6.f,8.f,12.f}){
  Session source; source.speed(speed);
  Save bytes{}, roundtrip{};
  assert(source.save(bytes.data(),bytes.size()));
  assert(!std::memcmp(bytes.data(),Cavern::CrystalRun?"CRY1":"CAV3",4));
  assert(bytes[10]==unsigned(std::lround(source.game().cruiseSpeed()*10.f)));
  assert(CampaignProgress::get(bytes.data()+60)==CampaignProgress::crc(bytes.data(),60));
  Session dest;
  assert(dest.load(bytes.data(),bytes.size()));
  assert(std::abs(dest.game().cruiseSpeed()-source.game().cruiseSpeed())<.00001f);
  assert(dest.save(roundtrip.data(),roundtrip.size())&&roundtrip==bytes);
  if constexpr(Cavern::CrystalRun){
   const auto pose=dest.game().pose();
   assert(pose.x==4.5f&&pose.z==14.5f&&pose.speed==0);
  }
  const auto before=dest.game().stateHash();
  auto alien=bytes;std::memcpy(alien.data(),Cavern::CrystalRun?"CAV3":"CRY1",4);crc(alien);
  assert(!dest.load(alien.data(),alien.size())&&dest.game().stateHash()==before);
  auto damaged=bytes;damaged[10]^=1;
  assert(!dest.load(damaged.data(),damaged.size())&&dest.game().stateHash()==before);
  auto excessive=bytes;excessive[10]=uint8_t(Cavern::MaxCruise*10+1);crc(excessive);
  assert(!dest.load(excessive.data(),excessive.size())&&dest.game().stateHash()==before);
  assert(dest.beginFrame(1));assert(!dest.load(bytes.data(),bytes.size()));dest.endFrame();
  checks+=12;
 }
 std::printf("%s: %u save-contract checks; session-only, no NVS\n",Cavern::CrystalRun?"Crystal Run":"CAV3",checks);
}
