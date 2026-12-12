// Design example and negative oracle only. This is not linked into firmware
// and does not emulate ESP32 registers, interrupts, DMA or elapsed device time.
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

static void need(bool value,const char* why){if(!value)throw std::runtime_error(why);}
enum class Completion { Released, RetainedFault };
struct BorrowedFrame {
 std::array<uint16_t,2560> bytes{},snapshot{};
 bool dmaOwns=true,sessionFenced=true,allocated=true,submitted=true;
 unsigned acquisitions=0,mutations=0,newSubmissions=0;
 void check()const{
  need(!dmaOwns||(allocated&&sessionFenced),"owned frame released or unfenced");
  need(bytes==snapshot,"live DMA buffer modified");
  need(!mutations&&!newSubmissions,"work continued after retained fault");
 }
};
static Completion boundedDrain(BorrowedFrame& frame,uint32_t start,uint32_t limit,bool complete){
 uint32_t now=start;
 for(;;){
  if(complete){frame.dmaOwns=false;return Completion::Released;}
  if(uint32_t(now-start)>=limit)return Completion::RetainedFault;
  ++frame.acquisitions; // Queue acquisition only; no simulation/menu/save dispatch.
  now+=10;
 }
}
static void driverCommandWithUnboundedInternalWait(){
 // Models the control-flow property of writeCommand followed by writeData:
 // after the wrapper's precheck, the callee starts a new peripheral action.
 // A wrapper cannot regain control while that callee waits forever.
 volatile bool peripheralBusy=true;
 while(peripheralBusy){}
}
int main(int argc,char** argv){try{
 if(argc==2&&std::string(argv[1])=="--inner-wait-counterexample"){
  BorrowedFrame frame;frame.dmaOwns=false;
  need(boundedDrain(frame,0,100,true)==Completion::Released,"precheck failed");
  driverCommandWithUnboundedInternalWait();
  return 3; // The supervising host test must time out; never a firmware abort.
 }
 unsigned retained=0,negative=0;
 for(uint32_t start:{0u,0xfffffff0u}){
  BorrowedFrame frame;
  need(boundedDrain(frame,start,100,false)==Completion::RetainedFault,"deadline failed");
  need(frame.acquisitions==10,"poll bound or wrap handling differs");
  // Latch: retain allocation, frame fence and contents; no endFrame/free/reuse.
  for(unsigned i=0;i<1000;++i){++frame.acquisitions;frame.check();}
  ++retained;
 }
 {
  BorrowedFrame frame;need(boundedDrain(frame,0,100,false)==Completion::RetainedFault,"deadline failed");
  // The existing bool Sink contract cannot represent retained ownership.
  // Interpreting timeout as false/released permits this unsafe caller cleanup.
  frame.sessionFenced=false;frame.allocated=false;
  bool caught=false;try{frame.check();}catch(const std::runtime_error&){caught=true;}
  need(caught,"released-timeout negative oracle missed");++negative;
 }
 {
  bool borrowedProjectionAlive=true,workerReferencesProjection=true;
  borrowedProjectionAlive=false; // Returning from a stack-borrowing job on timeout.
  need(workerReferencesProjection&&!borrowedProjectionAlive,"worker lifetime counterexample missed");++negative;
 }
 std::cout<<"{\"result\":\"PASS\",\"retained_storage_cases\":"<<retained<<",\"negative_lifetime_controls\":"<<negative<<",\"firmware_integrated\":false,\"device_model\":false}\n";
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
