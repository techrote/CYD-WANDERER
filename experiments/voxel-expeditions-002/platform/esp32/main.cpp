#include "board.hpp"
#include "resource_descriptor.hpp"
#include "progress_store.hpp"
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
tangents::board::ProgressStore progressStore;
void* allocateResource(size_t bytes,bool dma,void*){return heap_caps_malloc(bytes,MALLOC_CAP_INTERNAL|(dma?MALLOC_CAP_DMA:MALLOC_CAP_8BIT));}
void releaseResource(void* p,void*){heap_caps_free(p);}
bool ready=false,touchReady=false,overflow=false,parallelRows=true,parallelProjection=false;uint32_t frames=0,lastUs=0,lastTouchMs=0,maxTouchGap=0,inputDrops=0,projectionUs=0;
tangents::board::TouchSample queue[tangents::board::TouchQueueCapacity];uint8_t rd=0,wr=0;
struct Scene final:visions::Scene {
 const visions::SceneInfo& info()const override{static const visions::SceneInfo i={"tangents","Voxel Tangents","Experimental","","","",{"","",""},0,0};return i;}
 bool init(visions::Arena&,uint32_t,unsigned)override{return true;}
 void update(const visions::FrameContext&)override{}
 void renderSpan(int x,int y,int count,uint16_t* out,const visions::RenderContext&)const override{game->renderRow(y,x,count,out);}
 uint64_t stateHash()const override{return game?game->status().ticks:0;}
} scene;
void fail(const char* message){ready=false;progressStore.end();worker.end();if(game){game->~Engine();game=nullptr;}resources.reset();strips[0]=strips[1]=nullptr;Serial.printf("CYD-TANGENTS ERROR: %s\n",message);lcd.fillScreen(TFT_BLACK);lcd.setTextColor(TFT_ORANGE);lcd.setTextSize(1);lcd.setCursor(12,24);lcd.println("CYD EXPEDITION LAB");lcd.println(message);lcd.println("Details on serial at 115200.");ledcWrite(0,180);}
// Display-service hooks acquire and enqueue only. State changes happen after
// present() has joined row work and released both borrowed DMA strips.
void poll(void*){const uint32_t now=millis();if(now-lastTouchMs<8)return;if(lastTouchMs){const uint32_t gap=now-lastTouchMs;if(gap>maxTouchGap)maxTouchGap=gap;}lastTouchMs=now;if(!touchReady)return;const auto s=touch.sample();const uint8_t next=uint8_t((wr+1)%tangents::board::TouchQueueCapacity);if(next==rd){++inputDrops;overflow=true;return;}queue[wr]=s;wr=next;}
void dispatch(){if(overflow){game->pointer(false,0,0,false);rd=wr;overflow=false;return;}while(rd!=wr){const auto s=queue[rd];rd=uint8_t((rd+1)%tangents::board::TouchQueueCapacity);game->pointer(s.down,s.x,s.y,s.valid);}}
void status(){if(!game)return;const auto s=game->status();const auto m=game->metrics();Serial.printf("{\"type\":\"tangent-status\",\"mode\":%u,\"scene\":%u,\"seed\":%u,\"ticks\":%u,\"frames\":%u,\"complete\":%s,\"progress\":%u,\"total\":%u,\"projection_us\":%u,\"present_us\":%llu,\"raster_us\":%llu,\"dma_wait_us\":%llu,\"input_gap_ms_max\":%u,\"input_drops\":%u,\"dropped_ticks\":%u,\"heap_free\":%u,\"heap_min\":%u,\"largest_internal_block\":%u,\"engine_bytes\":%u,\"mode_bytes\":%u,\"dma_bytes\":10240,\"worker_ready\":%s,\"worker_stack_highwater\":%u,\"row_parallel\":%s,\"projection_parallel\":%s,\"touch_initialized\":%s}\n",unsigned(game->mode()),unsigned(s.scene),unsigned(s.seed),unsigned(s.ticks),unsigned(frames),s.complete?"true":"false",unsigned(s.collected),unsigned(s.total),unsigned(projectionUs),(unsigned long long)stats.present_us,(unsigned long long)stats.raster_us,(unsigned long long)stats.wait_us,unsigned(maxTouchGap),unsigned(inputDrops),unsigned(m.droppedTicks),unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),unsigned(sizeof(*game)),unsigned(game->arenaBytes()),worker.ready()?"true":"false",worker.stackHighWaterBytes(),parallelRows&&worker.ready()?"true":"false",parallelProjection&&game->mode()==tangents::Mode::Aviator&&worker.ready()&&game->settings().quality!=tangents::Quality::Reference?"true":"false",touchReady?"true":"false");
 Serial.printf("{\"type\":\"expedition-save\",\"mode\":%u,\"ready\":%s,\"restored\":%s,\"pending\":%s,\"verified_writes\":%u,\"error\":%u}\n",unsigned(game->mode()),progressStore.ready()?"true":"false",progressStore.restored()?"true":"false",progressStore.pending()?"true":"false",unsigned(progressStore.writes()),unsigned(progressStore.error()));}
}
void setup(){
 Serial.begin(115200);pinMode(0,INPUT_PULLUP);pinMode(21,OUTPUT);digitalWrite(21,LOW);ledcSetup(0,5000,8);ledcAttachPin(21,0);ledcWrite(0,0);for(const int p:{4,16,17}){pinMode(p,OUTPUT);digitalWrite(p,HIGH);}
 if(!lcd.init()){Serial.println("CYD-TANGENTS LCD initialization failed");return;}lcd.setRotation(5);lcd.setColorDepth(16);lcd.setSwapBytes(false);lcd.initDMA();lcd.fillScreen(TFT_BLACK);
 if(lcd.width()!=320||lcd.height()!=240){fail("Unsupported LCD dimensions");return;}
 if(!resources.acquire(sizeof(tangents::Engine),allocateResource,releaseResource,nullptr)){fail("Display/mode allocation failed");return;}
 strips[0]=static_cast<uint16_t*>(resources.strip(0));strips[1]=static_cast<uint16_t*>(resources.strip(1));game=new(resources.mode())tangents::Engine;
 visions::display::Config config;config.strip_rows=StripRows;if(!pipeline.configure(config,strips[0],strips[1],320*StripRows)){fail("Display pipeline rejected buffers");return;}
#if TANGENTS_PARALLEL_ROWS
 worker.begin(tangent_resource_descriptor.worker_stack_bytes,1,0); // One persistent worker; sequential fallback remains valid.
#endif
 touchReady=touch.begin();if(!touchReady){fail("Touch controller initialization failed");return;}
 if(!progressStore.begin(*game,millis()))Serial.println("Progress NVS unavailable; play remains available without durable save.");
 else if(progressStore.error()!=tangents::board::ProgressStore::Error::None)Serial.println("Progress record rejected; starting safely with defaults.");
 else if(progressStore.restored())Serial.println("Verified expedition progress restored; selected stage restarts at camp.");
 if(!progressStore.restored())game->continueExpedition();
 ready=true;lastUs=micros();ledcWrite(0,200);
 Serial.println("CYD-WANDERER VOXEL EXPEDITIONS 002 / EXPERIMENTAL DRAFT HOLD");Serial.printf("resource_schema=%u engine=%u mode=%u loop_stack=%u worker_stack=%u\n",unsigned(tangent_resource_descriptor.version),unsigned(tangent_resource_descriptor.engine_bytes),unsigned(tangent_resource_descriptor.mode_storage_bytes),unsigned(tangent_resource_descriptor.loop_stack_bytes),unsigned(tangent_resource_descriptor.worker_stack_bytes));Serial.println("? status | p pause | r restart | n next scene | q quality | c calm | h help | t row worker | v projection worker");status();
}
void loop(){
 if(!ready){delay(20);return;}poll(nullptr);dispatch();
 static bool raw=false,stable=false;static uint32_t changed=0;const bool boot=digitalRead(0)==LOW;const uint32_t ms=millis();if(boot!=raw){raw=boot;changed=ms;}if(stable!=raw&&ms-changed>=30){stable=raw;if(stable)game->menu();}
 while(Serial.available()){const char c=char(Serial.read());if(c=='?')status();else if(c=='p')game->menu();else if(c=='r')game->restart();else if(c=='n')game->nextScene();else if(c=='q')game->quality(tangents::Quality((unsigned(game->settings().quality)+1)%3));else if(c=='c')game->calm(!game->settings().calm);else if(c=='h')game->help();else if(c=='t')parallelRows=!parallelRows;else if(c=='v'&&game->mode()==tangents::Mode::Aviator){parallelProjection=!parallelProjection;game->computeExecutor(parallelProjection&&worker.ready()?static_cast<visions::ComputeExecutor*>(&worker):nullptr);}}
 const uint32_t now=micros();game->advance(now-lastUs);lastUs=now;
 const uint32_t start=micros();if(!game->beginFrame()){fail("Frame lifecycle rejected entry");return;}projectionUs=micros()-start;
 auto& rows=parallelRows&&worker.ready()?static_cast<visions::display::RowExecutor&>(worker):static_cast<visions::display::RowExecutor&>(serialRows);
 const bool ok=pipeline.present(scene,{palette,{},-1},sink,rows,stats,{visions::display::esp32Micros,nullptr},nullptr,{poll,nullptr});game->endFrame();
 if(!ok){fail("Display transfer stopped safely");return;}++frames;
 // This is after present(), worker joins, both DMA strips return, and endFrame.
 // A two-second quiet period and five-second failed-write retry bound wear and
 // avoid NVS work inside projection, row rendering, DMA or touch acquisition.
 const auto previousSaveError=progressStore.error();
 const bool saved=progressStore.service(*game,millis());
 if(saved)Serial.println("Expedition progress saved and read back.");
 else if(progressStore.error()!=previousSaveError)Serial.printf("Progress save failed (%u); previous valid record retained.\n",unsigned(progressStore.error()));
 delay(1);
}
