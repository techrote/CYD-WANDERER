#pragma once
#include "../../common/engine.hpp"
#include <Preferences.h>
#include <cstring>

namespace tangents::board {
// Only versioned stage completion/settings are persistent. No pose, streamed
// arena, pointer state, simulation ticks or raw object bytes are serialized.
// NVS owns its normal commit/allocation behavior; this transport runs between
// frames after DMA/worker joins, never from the acquisition service callback.
class ProgressStore {
 public:
  enum class Error : uint8_t { None, Open, InvalidRecord, Write, Readback, ModeMismatch };
  bool begin(Engine& engine,uint32_t now) {
    end();mode_=unsigned(engine.mode());
    key_[0][0]='a';key_[1][0]='b';
    key_[0][1]=key_[1][1]=char('0'+mode_);key_[0][2]=key_[1][2]='\0';
    ready_=preferences_.begin("cydexp002",false);
    if(!ready_){error_=Error::Open;return false;}
    uint8_t data[2][CampaignProgress::Bytes]{};
    CampaignProgress decoded[2];bool valid[2]={false,false};bool any=false;
    for(unsigned i=0;i<2;++i){
      const size_t length=preferences_.getBytesLength(key_[i]);any=any||length!=0;
      valid[i]=length==CampaignProgress::Bytes&&
        preferences_.getBytes(key_[i],data[i],CampaignProgress::Bytes)==CampaignProgress::Bytes&&
        CampaignProgress::decode(data[i],CampaignProgress::Bytes,decoded[i])&&decoded[i].mode==mode_;
    }
    const unsigned first=valid[1]&&(!valid[0]||newer(decoded[1].revision,decoded[0].revision))?1:0;
    bool restored=false;active_=1;
    for(unsigned attempt=0;attempt<2;++attempt){const unsigned i=first^attempt;
      if(valid[i]&&engine.importProgress(data[i],CampaignProgress::Bytes)){active_=i;restored=true;break;}
    }
    error_=any&&!restored?Error::InvalidRecord:Error::None;
    restored_=restored;observed_=saved_=engine.progressRevision();changed_=lastAttempt_=now;
    pending_=attempted_=false;return true;
  }
  void end(){if(ready_)preferences_.end();ready_=false;pending_=false;restored_=false;error_=Error::None;}
  // Returns true only after a complete byte-for-byte readback. Two alternating
  // keys preserve the previous valid record if a write/readback fails. A reset
  // during NVS commit is subject to the actual ESP-IDF NVS guarantees; that
  // physical power-loss behavior is not established by the host double.
  bool service(Engine& engine,uint32_t now) {
    if(!ready_||engine.frameActive())return false;
    if(unsigned(engine.mode())!=mode_){error_=Error::ModeMismatch;return false;}
    const uint32_t revision=engine.progressRevision();
    if(revision!=observed_){observed_=revision;changed_=now;pending_=revision!=saved_;}
    if(!pending_||uint32_t(now-changed_)<2000||(attempted_&&uint32_t(now-lastAttempt_)<5000))return false;
    lastAttempt_=now;attempted_=true;
    uint8_t data[CampaignProgress::Bytes]{},readback[CampaignProgress::Bytes]{};
    if(!engine.exportProgress(data,sizeof(data)))return false;
    const unsigned destination=active_^1u;
    if(preferences_.putBytes(key_[destination],data,sizeof(data))!=sizeof(data)){error_=Error::Write;return false;}
    CampaignProgress decoded;
    if(preferences_.getBytesLength(key_[destination])!=sizeof(data)||
       preferences_.getBytes(key_[destination],readback,sizeof(readback))!=sizeof(readback)||
       std::memcmp(data,readback,sizeof(data))!=0||!CampaignProgress::decode(readback,sizeof(readback),decoded)){
      error_=Error::Readback;return false;
    }
    active_=destination;saved_=observed_;pending_=false;error_=Error::None;++writes_;return true;
  }
  bool ready()const{return ready_;}bool restored()const{return restored_;}
  bool pending()const{return pending_;}Error error()const{return error_;}
  uint32_t writes()const{return writes_;}
 private:
  static bool newer(uint32_t a,uint32_t b){return a!=b&&uint32_t(a-b)<0x80000000u;}
  Preferences preferences_;char key_[2][3]{};unsigned mode_=0,active_=1;
  uint32_t observed_=0,saved_=0,changed_=0,lastAttempt_=0,writes_=0;
  bool ready_=false,restored_=false,pending_=false,attempted_=false;
  Error error_=Error::None;
};
}
