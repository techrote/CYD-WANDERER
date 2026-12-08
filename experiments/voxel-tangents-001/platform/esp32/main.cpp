#include "board.hpp"
#include "../../common/engine.hpp"
#include "../../common/resources.hpp"
#include "visions/display/esp32.h"
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <new>
namespace {
tangents::board::Display lcd;tangents::board::Touch touch;tangents::Engine* game=nullptr;
visions::display::Pipeline pipeline;visions::display::LovyanStreamSink sink(lcd);
visions::display::SerialRows serialRows;visions::display::Esp32Rows worker;
visions::display::FrameStats stats;visions::Palette palette{};
uint16_t* strips[2]={nullptr,nullptr};constexpr unsigned StripRows=8;
tangents::StartupResources resources;
void* allocateResource(size_t bytes,bool dma,void*){return heap_caps_malloc(bytes,MALLOC_CAP_INTERNAL|(dma?MALLOC_CAP_DMA:MALLOC_CAP_8BIT));}
void releaseResource(void* p,void*){heap_caps_free(p);}
bool ready=false,touchReady=false,overflow=false;uint32_t frames=0,lastUs=0,lastTouchMs=0,maxTouchGap=0,inputDrops=0,projectionUs=0;
tangents::board::TouchSample queue[32];uint8_t rd=0,wr=0;
struct Scene final:visions::Scene {
 const visions::SceneInfo& info()const override{static const visions::SceneInfo i={"tangents","Voxel Tangents","Experimental","","","",{"","",""},0,0};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int count,uint16_t* out,const visions::RenderContext&)const override{game->renderRow(y,x,count,out);}
 uint64_t stateHash()const override{return game?game->status().ticks:0;}
} scene;
void fail(const char* message){ready=false;worker.end();if(game){game->~Engine();game=nullptr;}resources.reset();strips[0]=strips[1]=nullptr;Serial.printf("CYD-TANGENTS ERROR: %s\n",message);lcd.fillScreen(TFT_BLACK);lcd.setTextColor(TFT_ORANGE);lcd.setTextSize(1);lcd.setCursor(12,24);lcd.println("CYD EXPEDITION LAB");lcd.println(message);lcd.println("Details on serial at 115200.");ledcWrite(0,180);}
// Display-service hooks acquire and enqueue only. State changes happen after
// present() has joined row work and released both borrowed DMA strips.
void poll(void*){const uint32_t now=millis();if(now-lastTouchMs<8)return;if(lastTouchMs){const uint32_t gap=now-lastTouchMs;if(gap>maxTouchGap)maxTouchGap=gap;}lastTouchMs=now;if(!touchReady)return;const auto s=touch.sample();const uint8_t next=uint8_t((wr+1)%32);if(next==rd){++inputDrops;overflow=true;return;}queue[wr]=s;wr=next;}
void dispatch(){if(overflow){game->pointer(false,0,0,false);rd=wr;overflow=false;return;}while(rd!=wr){const auto s=queue[rd];rd=uint8_t((rd+1)%32);game->pointer(s.down,s.x,s.y,s.valid);}}
void status(){if(!game)return;const auto s=game->status();const auto m=game->metrics();Serial.printf("{\"type\":\"tangent-status\",\"mode\":%u,\"scene\":%u,\"seed\":%u,\"ticks\":%u,\"frames\":%u,\"complete\":%s,\"progress\":%u,\"total\":%u,\"projection_us\":%u,\"present_us\":%llu,\"raster_us\":%llu,\"dma_wait_us\":%llu,\"input_gap_ms_max\":%u,\"input_drops\":%u,\"dropped_ticks\":%u,\"heap_free\":%u,\"heap_min\":%u,\"largest_internal_block\":%u,\"engine_bytes\":%u,\"mode_bytes\":%u,\"dma_bytes\":10240,\"worker_ready\":%s,\"worker_stack_highwater\":%u,\"touch_ready\":%s}\n",unsigned(game->mode()),unsigned(s.scene),unsigned(s.seed),unsigned(s.ticks),unsigned(frames),s.complete?"true":"false",unsigned(s.collected),unsigned(s.total),unsigned(projectionUs),(unsigned long long)stats.present_us,(unsigned long long)stats.raster_us,(unsigned long long)stats.wait_us,unsigned(maxTouchGap),unsigned(inputDrops),unsigned(m.droppedTicks),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(sizeof(*game)),unsigned(game->arenaBytes()),worker.ready()?"true":"false",worker.stackHighWaterBytes(),touchReady?"true":"false");}
}
void setup(){
 Serial.begin(115200);pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);ledcSetup(0,5000,8);ledcAttachPin(21,0);ledcWrite(0,0);for(const int p:{4,16,17}){pinMode(p,OUTPUT);digitalWrite(p,HIGH);}
 if(!lcd.init()){Serial.println("CYD-TANGENTS LCD initialization failed");return;}lcd.setRotation(5);lcd.setColorDepth(16);lcd.setSwapBytes(false);lcd.initDMA();lcd.fillScreen(TFT_BLACK);
 if(lcd.width()!=320||lcd.height()!=240){fail("Unsupported LCD dimensions");return;}
 if(!resources.acquire(sizeof(tangents::Engine),allocateResource,releaseResource,nullptr)){fail("Display/mode allocation failed");return;}
 strips[0]=static_cast<uint16_t*>(resources.strip(0));strips[1]=static_cast<uint16_t*>(resources.strip(1));game=new(resources.mode())tangents::Engine;
 visions::display::Config config;config.strip_rows=StripRows;if(!pipeline.configure(config,strips[0],strips[1],320*StripRows)){fail("Display pipeline rejected buffers");return;}
#if TANGENTS_PARALLEL_ROWS
 worker.begin(4096,1,0); // One persistent worker; sequential fallback remains valid.
#endif
 touchReady=touch.begin();ready=true;lastUs=micros();ledcWrite(0,200);
 Serial.println("CYD-WANDERER VOXEL TANGENTS 001 / EXPERIMENTAL DRAFT HOLD");Serial.println("? status | p pause | r restart | n next scene | q quality | c calm | h help");status();
}
void loop(){
 if(!ready){delay(20);return;}poll(nullptr);dispatch();
 static bool raw=false,stable=false;static uint32_t changed=0;const bool boot=digitalRead(0)==LOW;const uint32_t ms=millis();if(boot!=raw){raw=boot;changed=ms;}if(stable!=raw&&ms-changed>=30){stable=raw;if(stable)game->menu();}
 while(Serial.available()){const char c=char(Serial.read());if(c=='?')status();else if(c=='p')game->menu();else if(c=='r')game->restart();else if(c=='n')game->nextScene();else if(c=='q')game->quality(tangents::Quality((unsigned(game->settings().quality)+1)%3));else if(c=='c')game->calm(!game->settings().calm);else if(c=='h')game->help();}
 const uint32_t now=micros();game->advance(now-lastUs);lastUs=now;
 const uint32_t start=micros();if(!game->beginFrame()){fail("Frame lifecycle rejected entry");return;}projectionUs=micros()-start;
 auto& rows=worker.ready()?static_cast<visions::display::RowExecutor&>(worker):static_cast<visions::display::RowExecutor&>(serialRows);
 const bool ok=pipeline.present(scene,{palette,{},-1},sink,rows,stats,{visions::display::esp32Micros,nullptr},nullptr,{poll,nullptr});game->endFrame();
 if(!ok){fail("Display transfer stopped safely");return;}++frames;delay(1);
}
