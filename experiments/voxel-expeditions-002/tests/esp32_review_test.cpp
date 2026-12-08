// Exercise real board.hpp plus real main.cpp setup/poll/dispatch/loop against
// host-only peripheral doubles. This never opens a device or serial port.
#include <cassert>
#include <cstdio>
#include <limits>
#define setup reviewed_setup
#define loop reviewed_loop
#include "../platform/esp32/main.cpp"
#undef setup
#undef loop

namespace {
unsigned checks=0;
void check(bool value,const char* expression,int line){++checks;if(!value){std::fprintf(stderr,"ESP32 REVIEW FAIL line %d: %s\n",line,expression);std::abort();}}
#define CHECK(x) check(bool(x),#x,__LINE__)
void raw(bool down,int x=2050,int y=2050,int pressure=1000){esp32_review::touched=down;esp32_review::rawX=x;esp32_review::rawY=y;esp32_review::rawZ=pressure;}
void sampleAfter(unsigned ms=8){esp32_review::clockUs+=uint64_t(ms)*1000;poll(nullptr);}
void stable(const tangents::Status& a,const tangents::Status& b){CHECK(a.ticks==b.ticks);CHECK(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.heading==b.heading);CHECK(a.collected==b.collected&&a.complete==b.complete);}
}

int main(){
 using tangents::board::Touch;
 Touch panel;
 CHECK(!panel.sample().valid);CHECK(panel.begin());
 CHECK(esp32_review::spiBus==VSPI&&esp32_review::spiSclk==25&&esp32_review::spiMiso==39&&esp32_review::spiMosi==32&&esp32_review::spiCS==33);
 CHECK(esp32_review::touchCS==33&&esp32_review::touchRotation==0);
 // Independent calibration landmarks, not a duplicate of scale().
 const int corners[][4]={{3900,200,0,0},{200,3900,319,239},{2050,2050,159,119},{0,4095,319,239},{4095,0,0,0}};
 for(const auto& point:corners){raw(true,point[0],point[1]);const auto s=panel.sample();CHECK(s.valid&&s.down&&s.x==point[2]&&s.y==point[3]);raw(false);const auto up=panel.sample();CHECK(up.valid&&!up.down&&up.x==s.x&&up.y==s.y);}
 raw(true,1200,2800);const auto retained=panel.sample();
 const int invalid[][3]={{-1,2000,1000},{4096,2000,1000},{2000,-1,1000},{2000,4096,1000},{2000,2000,-1}};
 for(const auto& p:invalid){raw(true,p[0],p[1],p[2]);const auto s=panel.sample();CHECK(!s.valid&&s.x==retained.x&&s.y==retained.y);}
 raw(false);const auto release=panel.sample();CHECK(release.valid&&!release.down&&release.x==retained.x&&release.y==retained.y);

 // Real startup requests two DMA strips and an internal mode arena. No PSRAM.
 esp32_review::clockUs=100000;raw(false);reviewed_setup();
 CHECK(ready&&game&&touchReady);CHECK(resources.bytes()==sizeof(tangents::Engine)+10240);
 // This retained 001 input/ownership witness deliberately selects its original course.
 CHECK(game->select(tangents::Mode::Aviator,0,0x41564941u));
 CHECK(esp32_review::allocations.size()==3);
 CHECK(esp32_review::allocations[0].bytes==5120&&esp32_review::allocations[1].bytes==5120);
 CHECK(esp32_review::allocations[0].caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
 CHECK(esp32_review::allocations[1].caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
 CHECK(esp32_review::allocations[2].caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
 CHECK(esp32_review::lcdClock==40000000&&esp32_review::lcdHost==SPI2_HOST);
 CHECK(esp32_review::lcdSclk==14&&esp32_review::lcdMosi==13&&esp32_review::lcdMiso==12&&esp32_review::lcdDC==2&&esp32_review::lcdCS==15);
 CHECK(esp32_review::displayRotation==5&&esp32_review::displayDepth==16);

 // Drive the actual service callback while the frame is immutable. Overflow
 // must enqueue/cancel later, never mutate authority or call a mutation gate.
 for(int i=0;i<30;++i)game->step({});
 const auto before=game->status();const auto rejected=game->metrics().rejectedMutations;
 CHECK(game->beginFrame(1));raw(true,2050,2050);
 for(int i=0;i<40;++i)sampleAfter();
 stable(before,game->status());CHECK(game->metrics().rejectedMutations==rejected);
 CHECK(overflow&&inputDrops>=9);CHECK((wr+32-rd)%32==31);game->endFrame();
 dispatch();CHECK(!overflow&&rd==wr);CHECK(game->status().speed==0);
 const auto stopped=game->status();
 // The still-held contact after overflow cannot become a new steering press.
 raw(true,1000,3200);sampleAfter();dispatch();
 game->advance(100000);CHECK(game->status().x==stopped.x&&game->status().z==stopped.z&&game->status().heading==stopped.heading);
 // A physical release followed by a fresh drag restores input through the
 // ordinary router, confirming the cancellation is recoverable.
 raw(false);sampleAfter();dispatch();raw(true,2050,2050);sampleAfter();dispatch();
 raw(true,2050,3200);sampleAfter();dispatch();game->advance(100000);
 CHECK(game->status().heading!=stopped.heading);

 // A malformed raw acquisition cancels persistent cruise after dispatch.
 game->restart();game->step({});CHECK(game->status().speed>0);
 raw(true,4096,2000);sampleAfter();dispatch();CHECK(game->status().speed==0);
 const auto invalidStop=game->status();raw(true,2000,3000);sampleAfter();dispatch();game->advance(100000);
 CHECK(game->status().x==invalidStop.x&&game->status().z==invalidStop.z);
 raw(false);sampleAfter();dispatch();

 // Actual pipeline + real loop service hook, with DMA transfer time doubled
 // between strips by the peripheral double. Queued samples dispatch next loop.
 game->restart();rd=wr=0;overflow=false;raw(false);esp32_review::clockPerSubmit=4000;
 const auto priorFrames=frames;reviewed_loop();CHECK(frames==priorFrames+1&&!game->frameActive());
 CHECK(!overflow&&inputDrops>=9);CHECK(maxTouchGap>=8);CHECK(game->metrics().rejectedMutations==rejected);
 dispatch();CHECK(rd==wr);

 // Real serial commands independently choose row dispatch and projection
 // dispatch. Freeze through the ordinary pause command to compare equal images.
 // Mock worker counters observe selection only; native threaded parity is a
 // separate witness and these counters do not claim FreeRTOS concurrency.
 esp32_review::clockPerSubmit=0;esp32_review::serialInput="p";reviewed_loop();CHECK(game->paused());
 const uint32_t referenceImage=esp32_review::displayHash;
 unsigned priorRows=esp32_review::rowJobs,priorProjection=esp32_review::projectionJobs;
 CHECK(priorRows>0&&priorProjection==0);
 esp32_review::serialInput="t";reviewed_loop();
 CHECK(esp32_review::rowJobs==priorRows&&esp32_review::projectionJobs==priorProjection);
 CHECK(esp32_review::displayHash==referenceImage);
 esp32_review::serialInput="v";reviewed_loop();
 CHECK(esp32_review::rowJobs==priorRows&&esp32_review::projectionJobs==priorProjection+1);
 CHECK(esp32_review::displayHash==referenceImage);
 priorProjection=esp32_review::projectionJobs;
 esp32_review::serialInput="t";reviewed_loop();
 CHECK(esp32_review::rowJobs==priorRows+30&&esp32_review::projectionJobs==priorProjection+1);
 CHECK(esp32_review::displayHash==referenceImage);
 priorRows=esp32_review::rowJobs;priorProjection=esp32_review::projectionJobs;
 esp32_review::serialInput="qq";reviewed_loop();
 CHECK(game->settings().quality==tangents::Quality::Reference);
 CHECK(esp32_review::rowJobs==priorRows+30&&esp32_review::projectionJobs==priorProjection);
 esp32_review::serialInput="qv";reviewed_loop();
 CHECK(esp32_review::displayHash==referenceImage);
 CHECK(game->metrics().rejectedMutations==rejected);

 // Failed startup allocations release all earlier resources and publish a
 // visible fault through the real fail() path. Double reset remains harmless.
 fail("review teardown");CHECK(!ready&&!game&&esp32_review::allocations.empty());
 for(unsigned failAt=1;failAt<=3;++failAt){
  esp32_review::allocationCalls=0;esp32_review::failAllocation=failAt;esp32_review::lcdMessages.clear();
  reviewed_setup();CHECK(!ready&&!game&&esp32_review::allocations.empty());
  CHECK(esp32_review::lcdMessages.find("allocation failed")!=std::string::npos);
 }
 esp32_review::failAllocation=0;esp32_review::allocationCalls=0;esp32_review::touchBeginResult=false;esp32_review::lcdMessages.clear();
 reviewed_setup();CHECK(!ready&&!game&&esp32_review::allocations.empty());
 CHECK(esp32_review::lcdMessages.find("Touch controller initialization failed")!=std::string::npos);
 // The real pinned XPT2046 begin() always returns true. This exercises the
 // defensive API failure path, not electrical controller-presence detection.
 esp32_review::touchBeginResult=true;esp32_review::workerBeginResult=false;
 reviewed_setup();CHECK(ready&&game&&!worker.ready());reviewed_loop();CHECK(!game->frameActive());
 fail("review teardown");CHECK(esp32_review::allocations.empty());
 std::printf("{\"result\":\"PASS\",\"checks\":%u,\"actual_board_adapter\":true,\"actual_setup_poll_dispatch_loop\":true,\"physical_hardware\":false}\n",checks);
}
