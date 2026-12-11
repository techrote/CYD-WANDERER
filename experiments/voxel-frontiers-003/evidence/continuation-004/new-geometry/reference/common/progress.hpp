#pragma once
#include <cstddef>
#include <cstdint>
namespace reference_tangents {
// Stable little-endian transport. Resumed stages begin at safe entrances.
struct CampaignProgress {
 static constexpr size_t Bytes=64;
 uint8_t mode=0,scenes[3]{},settings[3]{13,13,13};
 uint32_t seeds[3]{},completed[3]{},revision=0;
 uint8_t frontier[16]{};
 static bool validFrontier(const uint8_t* p,size_t n){
  if(!p||n!=16)return false;
  if(p[0]==0){for(unsigned i=0;i<16;++i)if(p[i])return false;return true;}
  if(p[0]!='F'||p[1]!='R'||p[2]!=1||(p[3]!=1&&p[3]!=2)||p[4]>3||p[5]>7||p[6]>15||p[7]>1||p[8]>=6)return false;
  // Completion is a historical milestone. A player may subsequently reverse
  // the hydraulic mechanisms during free exploration; instruments stay found.
  // The outer journal also requires its recorded Tideworks campaign milestone.
  if(p[7]&&p[5]!=7)return false;
  if((p[8]==2&&!(p[5]&1))||(p[8]==3&&!(p[5]&2))||(p[8]==5&&!(p[5]&4)))return false;
  // Recipe2 cannot save east of a closed pair of west shutters. Recipe1 is
  // accepted for explicit safe-checkpoint migration in Sideworld::importFrontier.
  if(p[3]==2&&!(p[4]&1)&&p[8]>=2)return false;
  for(unsigned i=9;i<16;++i)if(p[i])return false;
  return true;
 }
 static uint32_t crc(const uint8_t* p,size_t n){
  uint32_t c=0xffffffffu;
  for(size_t i=0;i<n;++i){c^=p[i];for(unsigned b=0;b<8;++b)c=(c>>1)^(0xedb88320u&(0u-(c&1u)));}
  return ~c;
 }
 static void put(uint8_t* p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=uint8_t(v>>(i*8));}
 static uint32_t get(const uint8_t* p){uint32_t v=0;for(unsigned i=0;i<4;++i)v|=uint32_t(p[i])<<(i*8);return v;}
 bool encode(uint8_t* p,size_t n)const{
  if(!p||n!=Bytes)return false;
  for(size_t i=0;i<Bytes;++i)p[i]=0;
  p[0]='V';p[1]='E';p[2]='X';p[3]='2';p[4]=frontier[0]?2:1;p[5]=Bytes;p[6]=mode;
  for(unsigned i=0;i<3;++i){p[8+i]=scenes[i];p[11+i]=settings[i];put(p+16+i*4,seeds[i]);put(p+28+i*4,completed[i]);}
  put(p+40,revision);for(unsigned i=0;i<16;++i)p[44+i]=frontier[i];put(p+60,crc(p,60));return true;
 }
 static bool decode(const uint8_t* p,size_t n,CampaignProgress& out){
  if(!p||n!=Bytes||p[0]!='V'||p[1]!='E'||p[2]!='X'||p[3]!='2'||(p[4]!=1&&p[4]!=2)||p[5]!=Bytes||p[6]>=3||get(p+60)!=crc(p,60))return false;
  if(p[7]||p[14]||p[15])return false;
  if(p[4]==1){for(unsigned i=44;i<60;++i)if(p[i])return false;}
  else if(!validFrontier(p+44,16)||!p[44])return false;
  CampaignProgress c;c.mode=p[6];c.revision=get(p+40);
  for(unsigned i=0;i<3;++i){
   if(p[8+i]>=32||(p[11+i]&0xf0u)||(p[11+i]&3u)>2)return false;
   c.scenes[i]=p[8+i];c.settings[i]=p[11+i];c.seeds[i]=get(p+16+i*4);c.completed[i]=get(p+28+i*4);
  }
  for(unsigned i=0;i<16;++i)c.frontier[i]=p[44+i];
  if(c.frontier[7]&&!(c.completed[1]&(1u<<8)))return false;
  out=c;return true;
 }
};
}
