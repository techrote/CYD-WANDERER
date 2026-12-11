#include "reference/cavern.hpp"
#include "candidate/cavern.hpp"
#include "candidate/common/progress.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
using Old=reference_tangents::cavern_reference::Cavern;
using New=tangents::cavern_candidate::Cavern;
int main(int argc,char**argv){
 unsigned configurations=0,voxels=0,added=0,removed=0,lostOldSupport=0;
 unsigned sampled=0,oldValid=0,clearanceRegressions=0,ladderSamples=0,journals=0;
 std::ofstream changes(argc>1?argv[1]:"cell-changes.csv");
 changes<<"restored,archives,x,y,z,old_material,new_material,old_air_above\n";
 for(unsigned restored=0;restored<8;++restored)for(unsigned archives=0;archives<4;++archives){
  auto old=std::make_unique<Old>();auto current=std::make_unique<New>();old->reset();current->reset();
  uint8_t record[64],copy[64];if(!old->exportProgress(record,64))return 2;
  record[6]=uint8_t(restored);record[7]=uint8_t(archives);
  tangents::CampaignProgress::put(record+60,tangents::CampaignProgress::crc(record,60));
  if(!old->importProgress(record,64)||!current->importProgress(record,64)||!current->exportProgress(copy,64)||std::memcmp(record,copy,64))return 3;
  ++journals;++configurations;
  for(int y=0;y<Old::SizeY;++y)for(int z=0;z<Old::SizeZ;++z)for(int x=0;x<Old::SizeX;++x){
   const auto a=old->material(x,y,z),b=current->material(x,y,z);++voxels;
   if(a!=b)changes<<restored<<','<<archives<<','<<x<<','<<y<<','<<z<<','<<unsigned(a)<<','<<unsigned(b)<<','<<(old->material(x,y+1,z)==0)<<'\n';
   if(!a&&b)++added;
   if(a&&!b){++removed;if(old->material(x,y+1,z)==0)++lostOldSupport;}
  }
  for(int z=0;z<Old::SizeZ;++z)for(int x=0;x<Old::SizeX;++x)
   for(float oz:{.25f,.5f,.75f})for(float ox:{.25f,.5f,.75f})for(float feet:{1.f,5.f}){
    ++sampled;if(old->traversable(float(x)+ox,feet,float(z)+oz)){++oldValid;if(!current->traversable(float(x)+ox,feet,float(z)+oz))++clearanceRegressions;}
   }
  for(const auto& ladder: {std::pair<float,float>{8.5f,7.5f},{25.5f,11.5f},{25.5f,23.5f}})
   for(unsigned h=0;h<=32;++h){const float feet=1.f+float(h)*.125f;++ladderSamples;
    if(old->traversable(ladder.first,feet,ladder.second,false)&&!current->traversable(ladder.first,feet,ladder.second,false))++clearanceRegressions;
   }
 }
 const bool ok=!added&&!lostOldSupport&&!clearanceRegressions&&configurations==32;
 std::printf("{\"result\":\"%s\",\"configuration_pairs\":%u,\"voxel_classifications\":%u,\"air_to_solid\":%u,\"solid_to_air\":%u,\"removed_old_support_faces\":%u,\"sampled_supported_poses\":%u,\"valid_old_supported_poses\":%u,\"ladder_height_samples\":%u,\"old_pose_clearance_regressions\":%u,\"exact_64byte_record_roundtrips\":%u,\"physical\":\"NOT RUN\"}\n",ok?"PASS":"FAIL",configurations,voxels,added,removed,lostOldSupport,sampled,oldValid,ladderSamples,clearanceRegressions,journals);
 return ok?0:1;
}
