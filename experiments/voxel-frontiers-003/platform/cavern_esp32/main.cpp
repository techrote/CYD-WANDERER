#include "../../cavern/field_rows.hpp"
#include "../esp32/board.hpp"
#include "../esp32/resource_descriptor.hpp"
#include "progress_store.hpp"
#include "service_budget.hpp"
#include "native_input.hpp"
#include "../../common/resources.hpp"
#include "../../cavern/strip_projection.hpp"
#include "visions/display/esp32.h"
#include <esp_heap_caps.h>
#if defined(CAVERN_ATLAS_FULLSCREEN)
#include "cavern/atlas_triage.hpp"
#endif
#include <esp_timer.h>
#include <new>

#if defined(ARDUINO_ARCH_ESP32)
#include "cavern_build_identity.hpp"
static_assert(CONFIG_FREERTOS_HZ == 1000, "The qualified delay(1) comparison requires the pinned 1 kHz scheduler");
#endif
#ifndef CAVERN_SOURCE_SHA256
#define CAVERN_SOURCE_SHA256 "host-witness"
#endif

namespace {
using tangents::cavern::Session;
tangents::board::Display lcd(4000000); // VISI0NS-qualified single-row GRAM path
tangents::board::Touch touch;
Session* game = nullptr;
visions::display::Pipeline pipeline;
visions::display::LovyanStreamSink sink(lcd);
visions::display::LovyanSink fieldSink(lcd); // Independent windows, not a contiguous GRAM stream.
visions::display::SerialRows serialRows;
visions::display::Esp32Rows worker;
visions::display::FrameStats stats;
visions::Palette palette{};
tangents::StartupResources resources;
tangents::cavern_board::ProgressStore progressStore;
uint16_t* strips[2]{};
constexpr unsigned StripRows = 8;
using Raster=tangents::cavern::Cavern::Raster;
static_assert(StripRows==tangents::cavern::Cavern::NativeStripRows,"native projection ring must match LCD strip");
bool ready = false, touchReady = false, overflow = false, parallelRows = true;
uint32_t frames = 0, lastUs = 0, lastTouchMs = 0, maxTouchGap = 0, inputDrops = 0;
uint32_t projectionUs = 0, serviceUs = 0, serviceCalls = 0, bootstrapUs = 0, intervalUs = 0, lastPresentUs = 0;
uint32_t simulationUs = 0, inputDispatchUs = 0, persistenceUs = 0;
tangents::cavern_board::ServiceBudget serviceBudget;
// This optional image remains research. Serial 's' retains the qualified 003
// every-callback delay for a same-image, same-pose physical comparison.
bool legacyProjectionService = false;
// Mode attached to timing evidence is the last completed present, not the
// requested mode just toggled from serial before the next frame.
bool flatFacesRequested = false, lastFlatFaces = false;
#if CAVERN_STRATA_DEMO
constexpr bool strataDemo = true;
#else
constexpr bool strataDemo = false;
#endif
constexpr bool crystalRun=tangents::cavern::Cavern::CrystalRun;
#if CAVERN_LAB_NATIVE_DEFAULT
constexpr bool labNativeDefault=true;
#else
constexpr bool labNativeDefault=false;
#endif
constexpr bool nightwood=tangents::cavern::Cavern::NightForest;
constexpr bool nightwoodLong=tangents::cavern::Cavern::LongForest;
constexpr bool shapeLab=tangents::cavern::Cavern::ShapeLab;
bool vertexLightRequested = strataDemo||nightwood, lastVertexLight = false, lastCleanView = false;
bool projectionParallelRequested = strataDemo||nightwood, lastProjectionParallel = false;
uint32_t lastProjectionJobs = 0;
#if defined(CAVERN_SURFACE_MESH)
bool lastMeshActive = false;
#endif
bool bandedProjectionRequested=strataDemo||nightwood,lastBandedProjection=false;
unsigned lastProjectionStrips=0;
bool cornerCache = true;
bool interlaceRequested=false,lastPaused=false;
int nextField=0,lastField=-1;
uint32_t fieldCount=0,fieldFailures=0;
Raster rasterRequested=labNativeDefault?Raster::Native:Raster::Full,lastRaster=Raster::Full;
bool adaptiveNative=false,portraitLayout=tangents::cavern::Cavern::PortraitDemo;
uint32_t nativeAborts=0,coalescedAcquisitions=0;
tangents::cavern_board::InputEdges<tangents::board::TouchSample> inputEdges;
tangents::cavern_board::NativeDemand nativeDemand;
bool rasterDirty=false;
unsigned lastSamples=19200;
uint32_t conversionUs=0;
const char* rasterName(Raster value){
 switch(value){case Raster::Noise0:return "noise-even";case Raster::Noise1:return "noise-odd";case Raster::Half:return "half-height";case Raster::Native:return "native";case Raster::HalfEdges:return "edge-half";case Raster::Portrait:return "portrait-full";case Raster::PortraitHalf:return "portrait-half";case Raster::PortraitNative:return "portrait-native";case Raster::PortraitEdges:return "portrait-edges";case Raster::PortraitNoise0:return "portrait-noise-even";case Raster::PortraitNoise1:return "portrait-noise-odd";case Raster::AtlasFixedHalf:return "portrait-fixed-half";case Raster::AtlasFixedThird:return "portrait-fixed-third";case Raster::AtlasFixedQuarter:return "portrait-fixed-quarter";case Raster::AtlasLandscapeHalf:return "landscape-fixed-half";case Raster::AtlasLandscapeThird:return "landscape-fixed-third";case Raster::AtlasLandscapeQuarter:return "landscape-fixed-quarter";default:return "full";}
}
using Cavern=tangents::cavern::Cavern;
Raster orient(Raster m){
 if(!portraitLayout)return m;
 switch(m){
  case Raster::Native:return Raster::PortraitNative;
  case Raster::Half:return Raster::PortraitHalf;
  case Raster::HalfEdges:return Raster::PortraitEdges;
  case Raster::Noise0:return Raster::PortraitNoise0;
  case Raster::Noise1:return Raster::PortraitNoise1;
  default:return Raster::Portrait;
 }
}
void presentation(char key){
 inputEdges.recover();adaptiveNative=key=='P'||key=='Y';interlaceRequested=false;nextField=0;rasterDirty=true;
 rasterRequested=key=='D'?Raster::Noise0:key=='L'?Raster::Half:(key=='N'||adaptiveNative)?Raster::Native:key=='T'?Raster::HalfEdges:Raster::Full;
}
constexpr auto evenWindows=tangents::cavern::fieldWindows(0),oddWindows=tangents::cavern::fieldWindows(1);
#if defined(CAVERN_ATLAS_VIEW180)
constexpr auto atlasSingleEven=tangents::cavern::portraitFieldWindows<1>(0),atlasSingleOdd=tangents::cavern::portraitFieldWindows<1>(1);
constexpr auto atlasGroupedEven=tangents::cavern::portraitFieldWindows<4>(0),atlasGroupedOdd=tangents::cavern::portraitFieldWindows<4>(1);
unsigned lastAtlasMode=0;
#if defined(CAVERN_ATLAS_VIEWPORTS)
constexpr auto atlasPairEven=tangents::cavern::portraitFieldWindows<2>(0),atlasPairOdd=tangents::cavern::portraitFieldWindows<2>(1);
unsigned lastAtlasView=Cavern::PortraitView;
#endif
uint32_t atlasBenchUntil=0;
#if defined(CAVERN_ATLAS_FULLSCREEN)
tangents::cavern::AtlasMotion atlasMotion;
#if defined(CAVERN_ATLAS_COMPARE)
constexpr unsigned RouteFrames=70;
struct RouteWitness {uint32_t state,rays,steps,projectUs,presentUs,intervalUs;uint16_t collisions;};
struct {
 RouteWitness data[RouteFrames]{};
 bool active=false, originalPortrait=true;
 unsigned pass=0, frame=0, range=24, mode=1;
 float speed=0.f;
 uint32_t hz=80000000, startDrops=0, startAborts=0;
} route;
#endif
unsigned atlasBenchCase=0;
#endif
#endif
uint8_t surfaceMode = Cavern::PortraitDemo ? uint8_t(Cavern::SurfaceReworked|Cavern::SurfaceLamps|Cavern::SurfaceAccent) : labNativeDefault ? tangents::cavern::Cavern::SurfaceReworked : strataDemo ? (tangents::cavern::Cavern::SurfaceScanline | tangents::cavern::Cavern::SurfaceReworked) : nightwood?tangents::cavern::Cavern::SurfaceReworked:0, lastSurfaceMode = 0;
unsigned jobRows = 4;
uint32_t clockLeaseStart = 0;
uint32_t lcdHz = TANGENTS_LCD_HZ;
struct MeasuredProjection final: visions::ComputeExecutor {
  uint32_t maxUs{}, totalUs{};
#if CAVERN_LAB_NATIVE_DEFAULT
  uint64_t joinUs{};unsigned jobs{};
#endif
  void forRows(unsigned n,Function f,void* arg) override {
    const auto start=micros(); worker.forRows(n,f,arg);
    const auto elapsed=micros()-start;
    if(elapsed>maxUs)maxUs=elapsed;
    totalUs+=elapsed;
#if CAVERN_LAB_NATIVE_DEFAULT
    joinUs+=worker.lastComputeJoinUs();++jobs;
#endif
  }
} measuredProjection;

// Between frames only. Write through the real streamed DMA path, then read
// the same GRAM back at the fixed conservative read clock. Each scan uses a
// different deterministic pattern; an all-zero/no-SDO reply cannot pass.
void displayClock(uint32_t hz){
  lcd.waitDMA(); lcd.setWriteClock(hz); lcdHz=hz; rasterDirty=true;
  clockLeaseStart=millis();
}
uint32_t gramErrors(uint32_t seed,uint32_t& writeUs){
  writeUs=0;
  const auto writeStart=micros();
  auto expected=[=](unsigned x,unsigned y){
    uint32_t v=x*16777619u^y*2654435761u^seed;
    v=(v^(v>>15))*2246822519u; return uint16_t(v^(v>>13));
  };
  if(!sink.beginFrame())return 0xffffffffu;
  for(unsigned y=0;y<240;y+=StripRows){
    for(unsigned row=0;row<StripRows;++row)for(unsigned x=0;x<320;++x)
      strips[0][row*320+x]=expected(x,y+row);
    if(!sink.submit({0,int(y),320,int(StripRows)},strips[0])||!sink.wait()){
      sink.endFrame();return 0xffffffffu;
    }
  }
  sink.endFrame();
  writeUs=micros()-writeStart;
  uint32_t errors=0;
  // In pinned LovyanGFX, uint16_t readRect with swapBytes(false)
  // returns wire-order swap565. Request native rgb565 for comparisons,
  // restoring the draw convention before any further write.
  lcd.setSwapBytes(true);
  for(unsigned y=0;y<240;++y){
    lcd.readRect(0,int(y),320,1,strips[0]);
    for(unsigned x=0;x<320;++x)errors+=(strips[0][x]!=expected(x,y));
    if((y&15u)==15u)delay(1);
  }
  lcd.setSwapBytes(false);
  return errors;
}
#if defined(CAVERN_ATLAS_COMPARE)
void setAtlasOrientation(bool portrait){
 portraitLayout=portrait;game->portrait(portrait);
 inputEdges.recover();rasterDirty=true;atlasMotion={};
}
void startRoutePass(){
 // ABBA on one board: same settings, initial world, and camera after each reset.
 setAtlasOrientation(route.pass==0||route.pass==3);
 game->reset();game->drawDistance(24);game->speed(2.1f);game->atlasPresentation(1);
 route.frame=0;route.startDrops=inputDrops;route.startAborts=nativeAborts;
}
void startRoute(){
 if(route.active)return;
 route.originalPortrait=portraitLayout;route.range=game->game().drawDistance();
 route.mode=game->atlasPresentation();route.speed=game->game().cruiseSpeed();route.hz=lcdHz;
 route.pass=0;route.active=true;displayClock(80000000);startRoutePass();
 Serial.printf("ROUTE START %u\n",RouteFrames);
}
void endRoute(bool accepted){
 route.active=false;
 setAtlasOrientation(route.originalPortrait);
 game->drawDistance(route.range);game->speed(route.speed);
 game->atlasPresentation(route.mode);displayClock(route.hz);
 Serial.println(accepted?"ROUTE DONE":"ROUTE CANCELLED");
}
tangents::Input atlasRouteInput(unsigned n){
 tangents::Input i;
 if(n>=8&&n<22)i.y=1.f;
 else if(n>=22&&n<31)i.x=.72f;
 else if(n>=40&&n<52)i.y=-.82f;
 else if(n>=52&&n<60)i.x=-.72f;
 return i;
}
#endif
void qualifyClock(){
  displayClock(40000000);
  constexpr uint32_t seeds[]={0x9cb8792fu,0xdd71b4feu,0x483dace2u};
  uint32_t reference[3],fast[3]={0xffffffffu,0xffffffffu,0xffffffffu};
  uint32_t refUs[3]{},fastUs[3]{},returnUs=0;
  for(unsigned i=0;i<3;++i)reference[i]=gramErrors(seeds[i],refUs[i]);
  const bool referenceExact=reference[0]==0 && reference[1]==0 && reference[2]==0;
  const bool witnessUsable=reference[0]<=16 && reference[1]<=16 && reference[2]<=16;
  if(witnessUsable){
    displayClock(80000000);
    for(unsigned i=0;i<3;++i)fast[i]=gramErrors(seeds[i],fastUs[i]);
  }
  displayClock(40000000);
  const auto returned=gramErrors(seeds[0],returnUs);
  if(referenceExact&&returned==0&&fast[0]==0&&fast[1]==0&&fast[2]==0)displayClock(80000000);
  Serial.printf("{\"type\":\"cavern-spi-probe\",\"read_hz\":4000000,\"read_rows_per_call\":1,\"pixels_per_pattern\":76800,\"reference_errors\":[%u,%u,%u],\"fast_errors\":[%u,%u,%u],\"return_errors\":%u,\"reference_write_us\":[%u,%u,%u],\"fast_write_us\":[%u,%u,%u],\"return_write_us\":%u,\"active_hz\":%u}\n",
    unsigned(reference[0]),unsigned(reference[1]),unsigned(reference[2]),unsigned(fast[0]),unsigned(fast[1]),unsigned(fast[2]),unsigned(returned),
    unsigned(refUs[0]),unsigned(refUs[1]),unsigned(refUs[2]),unsigned(fastUs[0]),unsigned(fastUs[1]),unsigned(fastUs[2]),unsigned(returnUs),unsigned(lcdHz));
}
uint32_t yieldUs = 0, queueHighWater = 0;
uint32_t acquiredSamples = 0, projectionAcquisitions = 0;
constexpr unsigned TouchCap=tangents::cavern::Cavern::PortraitDemo?96u:tangents::board::TouchQueueCapacity;
static_assert(TouchCap<256);
tangents::board::TouchSample queue[TouchCap];
uint8_t rd = 0, wr = 0;

void* allocateResource(size_t bytes, bool dma, void*) {
  return heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | (dma ? MALLOC_CAP_DMA : MALLOC_CAP_8BIT));
}
void releaseResource(void* p, void*) { heap_caps_free(p); }
struct Scene final : visions::Scene {
  const visions::SceneInfo& info() const override {
    static const visions::SceneInfo i = {"roofed-atlas", "The Roofed Atlas", "Research", "", "", "", {"", "", ""}, 0, 0};
    return i;
  }
  bool init(visions::Arena&, uint32_t, unsigned) override { return true; }
  void update(const visions::FrameContext&) override {}
  void renderSpan(int x, int y, int count, uint16_t* out, const visions::RenderContext&) const override {
    game->renderRow(y, x, count, out);
  }
  uint64_t stateHash() const override { return game ? game->game().stateHash() : 0; }
} scene;

void fail(const char* message) {
  ready = false; progressStore.end(); worker.end();
  if (game) { game->~Session(); game = nullptr; }
  resources.reset(); strips[0] = strips[1] = nullptr;
  Serial.printf("CYD-CAVERN ERROR: %s\n", message);
  lcd.fillScreen(TFT_BLACK); lcd.setTextColor(TFT_ORANGE); lcd.setTextSize(1);
  lcd.setCursor(12, 24); lcd.println("ROOFED ATLAS / RESEARCH"); lcd.println(message);
  lcd.println("Details on serial at 115200."); ledcWrite(0, 180);
}

// Both projection and display hooks acquire/queue only. Dispatch happens after
// all row work and both DMA strips have returned, outside Session's frame fence.
void poll(void*) {
  const uint32_t now = millis();
  if (now - lastTouchMs < 8) return;
  if (lastTouchMs) { const uint32_t gap = now - lastTouchMs; if (gap > maxTouchGap) maxTouchGap = gap; }
  lastTouchMs = now;
  if (!touchReady) return;
  const auto sample = touch.sample();
  ++acquiredSamples;
  if constexpr(tangents::cavern::Cavern::PortraitDemo){
   const bool changed=inputEdges.offer(sample);
#if defined(CAVERN_ATLAS_VIEW180)
#if defined(CAVERN_ATLAS_FULLSCREEN)
   if(changed&&sample.valid){
#if defined(CAVERN_ATLAS_COMPARE)
    // Recovering the edge filter on each orientation admits one neutral
    // baseline sample. It is not interaction, and cannot consume a route tick.
    if(!route.active||sample.down)nativeDemand.observeAtlasEdge(now);
#else
    nativeDemand.observeAtlasEdge(now);
#endif
   }
#else
   nativeDemand.observe(now,sample.valid,sample.down,changed);
#endif
#endif
   if(!changed){++coalescedAcquisitions;return;}
  }
  if constexpr(crystalRun){
   if(rasterRequested==Raster::Native){
    const bool changed=inputEdges.offer(sample);
    nativeDemand.observe(now,sample.valid,sample.down,changed&&sample.down);
    if(!changed){++coalescedAcquisitions;return;}
   }
  }
  const uint8_t next = uint8_t((wr + 1) % TouchCap);
  if (next == rd) { ++inputDrops; overflow = true; return; }
  queue[wr] = sample; wr = next;
  const uint32_t occupied = (wr + TouchCap - rd) % TouchCap;
  if (occupied > queueHighWater) queueHighWater = occupied;
}
void projectionService(void*) {
  const uint32_t start = micros(), beforeAcquisition = acquiredSamples;
  poll(nullptr);
  // Work remains bounded at four or eight internal rows. The elapsed budget includes computation
  // and acquisition, but excludes the preceding sleep. A slow chunk yields at
  // its first service point; this does not promise a hard 8 ms physical bound.
  if (serviceBudget.due(micros(), legacyProjectionService)) {
    const uint32_t beforeYield = micros();
    delay(1);
    const uint32_t afterYield = micros();
    yieldUs += afterYield - beforeYield;
    serviceBudget.yielded(afterYield);
    // A tick can be longer than the 8 ms acquisition period. Check again after
    // waking; queue-only ownership and overflow fencing remain unchanged.
    poll(nullptr);
  }
  projectionAcquisitions += acquiredSamples - beforeAcquisition;
  ++serviceCalls; serviceUs += micros() - start;
}
void dispatch() {
  if (overflow) {
    game->pause(true);
    // Overflow does not prove that a physical finger lifted. Keep the router's
    // invalid-acquisition fence until a real valid release sample arrives.
    game->pointer(false, 0, 0, false); rd = wr; overflow = false;inputEdges.recover(); return;
  }
  while (rd != wr) {
    const auto sample = queue[rd]; rd = uint8_t((rd + 1) % TouchCap);
    #if defined(CAVERN_ATLAS_COMPARE)
    if(route.active&&sample.valid&&sample.down)endRoute(false);
#endif
    game->pointer(sample.down, sample.x, sample.y, sample.valid);
  }
}
void status() {
  if (!game) return;
#if defined(CAVERN_ATLAS_FAST)
  Serial.printf("{\"type\":\"atlas-fast\",\"enabled\":%s,\"touch_queue_capacity\":%u}\n",game->game().atlasFast()?"true":"false",TouchCap-1);
#endif
  const auto& cave = game->game(); const auto s = cave.status();
  Serial.printf(
    "{\"type\":\"cavern-research-status\",\"ticks\":%u,\"frames\":%u,\"complete\":%s,"
    "\"x\":%.4f,\"y\":%.4f,\"z\":%.4f,\"speed\":%.4f,\"heading\":%.4f,\"pitch\":%.4f,"
    "\"simulation_us\":%u,\"input_dispatch_us\":%u,\"persistence_us\":%u,"
    "\"projection_us\":%u,\"projection_service_us\":%u,\"projection_service_calls\":%u,"
    "\"projection_yields\":%u,\"projection_yield_us\":%u,\"projection_run_us_max\":%u,\"projection_service_legacy\":%s,\"input_queue_highwater\":%u,"
    "\"input_acquired_samples\":%u,\"projection_acquired_samples\":%u,\"input_queue_occupancy\":%u,"
    "\"flat_shading_requested\":%s,\"flat_shading_last_present\":%s,"
    "\"raster_us\":%llu,\"display_transfer_wait_us\":%llu,\"present_us\":%llu,\"completed_interval_us\":%u,"
    "\"frame_ray_steps\":%u,\"max_ray_steps\":%u,\"hard_ray_steps_limit\":%u,"
    "\"input_gap_ms_max\":%u,\"input_drops\":%u,\"dropped_ticks\":%u,\"bootstrap_us\":%u,"
    "\"heap_free\":%u,\"heap_min\":%u,\"largest_internal_block\":%u,\"session_bytes\":%u,\"mode_bytes\":%u,"
    "\"worker_ready\":%s,\"worker_stack_highwater\":%u,\"row_parallel\":%s,"
    "\"projection_parallel_requested\":%s,\"projection_parallel_last_present\":%s,\"projection_jobs_last_present\":%u,"
    "\"vertex_light_requested\":%s,\"vertex_light_last_present\":%s,\"hudless_last_present\":%s}\n",
    unsigned(s.ticks), unsigned(frames), s.complete ? "true" : "false",
    double(s.x), double(s.y), double(s.z), double(s.speed), double(s.heading), double(s.pitch),
    unsigned(simulationUs), unsigned(inputDispatchUs), unsigned(persistenceUs),
    unsigned(projectionUs), unsigned(serviceUs), unsigned(serviceCalls),
    unsigned(serviceBudget.yields()), unsigned(yieldUs), unsigned(serviceBudget.maxRunUs()),
    legacyProjectionService ? "true" : "false", unsigned(queueHighWater),
    unsigned(acquiredSamples), unsigned(projectionAcquisitions),
    unsigned((wr + TouchCap - rd) % TouchCap),
    flatFacesRequested ? "true" : "false", lastFlatFaces ? "true" : "false",
    (unsigned long long)stats.raster_us, (unsigned long long)stats.wait_us,
    (unsigned long long)stats.present_us, unsigned(intervalUs),
    unsigned(cave.frameSteps()), unsigned(cave.maxRaySteps()),tangents::cavern::Cavern::MaxSteps*lastSamples, unsigned(maxTouchGap),
    unsigned(inputDrops), unsigned(game->dropped()), unsigned(bootstrapUs),
    unsigned(ESP.getFreeHeap()), unsigned(ESP.getMinFreeHeap()),
    unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
    unsigned(sizeof(Session)), unsigned(sizeof(tangents::cavern::Cavern)),
    worker.ready() ? "true" : "false", worker.stackHighWaterBytes(),
    parallelRows && worker.ready() ? "true" : "false",
    projectionParallelRequested ? "true" : "false",
    lastProjectionParallel ? "true" : "false",unsigned(lastProjectionJobs),
    vertexLightRequested ? "true" : "false",lastVertexLight ? "true" : "false",lastCleanView ? "true" : "false");
  Serial.printf("{\"type\":\"cavern-gouraud-profile\",\"corner_cache\":%s,\"job_rows\":%u,\"job_wall_us_max\":%u,\"job_wall_us_total\":%u,\"surface_requested\":%u,\"surface_last_present\":%u,\"scan_span_pixels\":%u,\"nightwood\":%s,\"shape_lab\":%s,\"geometry_requested\":%u,\"geometry_presented\":%u,\"shape_checks\":%u,\"draw_cells_requested\":%u,\"draw_cells_presented\":%u,\"lcd_hz\":%u}\n",
    cornerCache?"true":"false",jobRows,unsigned(measuredProjection.maxUs),unsigned(measuredProjection.totalUs),unsigned(surfaceMode),unsigned(lastSurfaceMode), game->game().scanReused(),nightwood?"true":"false",shapeLab?"true":"false",game->game().geometryMode(),game->game().lastGeometryMode(),game->game().shapeChecks(),game->game().drawDistance(),game->game().lastDrawDistance(),unsigned(lcdHz));
#if defined(CAVERN_EMPTY_BRICKS)
  Serial.printf("{\"type\":\"cavern-empty-prefix\",\"logical_events\":%u,\"scalar_events\":%u,\"prefix_events\":%u,\"material_queries_avoided\":%u,"
#if defined(CAVERN_LAB_SHARED_Y)
    "\"fp_additions_avoided\":null,\"y_recurrence\":\"row-shared\","
#else
    "\"fp_additions_avoided\":0,"
#endif
    "\"certificate_material_queries\":%u,\"certificate_cells\":%u}\n",
    game->game().frameSteps(),game->game().frameSteps()-game->game().emptySkipped(),game->game().emptySkipped(),game->game().emptySkipped(),game->game().emptyBoxChecks(),game->game().emptyBoxCells());
#endif
#if defined(CAVERN_LAB_COST)
  // Status is requested after the joined presentation; never emit from workers.
  const auto& cost=game->game().labCost();
  Serial.printf("{\"type\":\"roofed-lab002-cost\",\"unit\":\"core_cycles\",\"rays\":%u,\"dda_rays\":%u,\"material_reads\":%u,\"shaped_calls\":%u,\"logical_events\":%u,\"prefix_events\":%u,\"rows\":%u,\"jobs\":%u,\"phase_order\":\"direction,reciprocal,prefix,suffix_inclusive,shape_nested,shade,row_setup,frame_setup,job_wall,clock_pair_32\",\"ticks\":[",
    unsigned(cost.rays),unsigned(cost.ddaRays),unsigned(cost.materialReads),unsigned(cost.shapedCalls),unsigned(cost.logical),unsigned(cost.skipped),unsigned(cost.rows),unsigned(cost.jobs));
  for(unsigned i=0;i<tangents::cavern::raylab::Phases;++i)Serial.printf("%s%llu",i?",":"",(unsigned long long)cost.ticks[i]);
  Serial.println("]}");
#endif
#if defined(CAVERN_LAB_FIXED_DDA)
  Serial.printf("{\"type\":\"roofed-lab002-dda\",\"classification\":\"approximate-fixed-suffix\",\"fraction_bits\":%u}\n",unsigned(CAVERN_LAB_FIXED_DDA));
#elif defined(CAVERN_LAB_MIXED_DDA)
  Serial.println("{\"type\":\"roofed-lab002-dda\",\"classification\":\"exact-mixed-candidate\",\"fraction_bits\":16}");
#elif defined(CAVERN_LAB_BIT_DDA)
  Serial.println("{\"type\":\"roofed-lab002-dda\",\"classification\":\"exact-binary32-bit-order-candidate\"}");
#elif defined(CAVERN_LAB_EVENT_DDA)
  Serial.println("{\"type\":\"roofed-lab002-dda\",\"classification\":\"exact-binade-event-candidate\"}");
#endif
#if defined(CAVERN_LAB_LEAN_COST)
  const auto& lean=game->game().leanCost();
  Serial.printf("{\"type\":\"roofed-lab002-lean-cost\",\"unit\":\"core_cycles\",\"phase\":%u,\"sampled_rays\":%u,\"probes\":%u,\"phase_ticks\":%llu,\"clock_pair_32\":%llu,\"job_wall_ticks\":%llu,\"rows\":%u,\"jobs\":%u}\n",unsigned(CAVERN_LAB_LEAN_COST),unsigned(lean.samples),unsigned(lean.probes),(unsigned long long)lean.ticks,(unsigned long long)lean.clockPair,(unsigned long long)lean.jobWall,unsigned(lean.rows),unsigned(lean.jobs));
#endif
  Serial.printf("{\"type\":\"cavern-strip-profile\",\"projection_banded_requested\":%s,\"projection_banded_last_present\":%s,\"projection_strips\":%u,\"present_includes_projection\":%s,\"present_service_gap_us\":%llu}\n",
    bandedProjectionRequested?"true":"false",lastBandedProjection?"true":"false",lastProjectionStrips,
    lastBandedProjection?"true":"false",(unsigned long long)stats.max_service_gap_us);
  if constexpr(crystalRun||Cavern::PortraitDemo)Serial.printf("{\"type\":\"cavern-interlace\",\"requested\":%s,\"last_field\":%d,\"fields\":%u,\"pixels\":%u,\"windows\":%u,\"field_failures\":%u}\n",
#if defined(CAVERN_ATLAS_VIEW180)
     (lastField>=0)?"true":"false",lastField,
#else
     interlaceRequested?"true":"false",lastField,
#endif
     unsigned(fieldCount),unsigned(stats.transmitted_pixels),unsigned(stats.submissions),unsigned(fieldFailures));
  if constexpr(crystalRun||labNativeDefault)Serial.printf("{\"type\":\"cavern-raster\",\"requested\":\"%s\",\"presented\":\"%s\",\"samples\":%u,\"projection_us\":%u,\"conversion_us\":%u,\"submit_us\":%llu,\"dma_wait_us\":%llu,\"spi_ownership_us\":%llu,\"adaptive\":%s,\"native_aborts\":%u,\"coalesced_touch\":%u,\"edge_rays\":%u}\n",
    rasterName(orient(rasterRequested)),rasterName(lastRaster),lastSamples,unsigned(projectionUs),unsigned(conversionUs),
    (unsigned long long)stats.submit_us,(unsigned long long)stats.wait_us,(unsigned long long)stats.transfer_ownership_us,adaptiveNative?"true":"false",unsigned(nativeAborts),unsigned(coalescedAcquisitions),game->game().edgeRays());
#if defined(CAVERN_ATLAS_VIEWPORTS)
  Serial.printf("{\"type\":\"atlas-view\",\"height\":%u,\"mode\":%u,\"field_group\":%u}\n",lastAtlasView,lastAtlasMode,lastField<0?0u:tangents::cavern::fieldGroup(lastField));
#endif
  Serial.printf("{\"type\":\"cavern-research-save\",\"ready\":%s,\"restored\":%s,\"pending\":%s,\"verified_writes\":%u,\"error\":%u}\n",
    progressStore.ready() ? "true" : "false", progressStore.restored() ? "true" : "false",
    progressStore.pending() ? "true" : "false", unsigned(progressStore.writes()), unsigned(progressStore.error()));
#if defined(CAVERN_SURFACE_MESH)
  const auto& mesh = cave.meshStats();
  Serial.printf("{\"type\":\"roofed-lab-mesh\",\"active_last_present\":%s,\"scalar_fallbacks\":%u,\"face_capacity\":%u,\"faces\":%u,\"visible_faces\":%u,\"tested_faces\":%u,\"triangles\":%u,\"fragments\":%u,\"depth_wins\":%u,\"boundary_tests\":%u,\"shaded_samples\":%u,\"build_cells\":%u,\"builds\":%u,\"build_us\":%llu,\"clip_us\":%llu,\"raster_us\":%llu,\"shade_us\":%llu,\"build_overflow\":%u,\"service_callbacks\":%u,\"mesh_projection_worker_count\":0,\"tile_sort_us\":0}\n",
    lastMeshActive?"true":"false", unsigned(mesh.fallback), Cavern::MeshCapacity,
    unsigned(mesh.faces), unsigned(mesh.visibleFaces), unsigned(mesh.testedFaces),
    unsigned(mesh.triangles), unsigned(mesh.fragments), unsigned(mesh.depthWins),
    unsigned(mesh.boundaryTests), unsigned(mesh.shaded), unsigned(mesh.buildCells), unsigned(mesh.builds),
    (unsigned long long)mesh.buildUs, (unsigned long long)mesh.clipUs,
    (unsigned long long)mesh.rasterUs, (unsigned long long)mesh.shadeUs,
    unsigned(mesh.overflow), unsigned(mesh.services));
#endif
#if defined(ARDUINO_ARCH_ESP32) && CAVERN_LAB_NATIVE_DEFAULT
  Serial.printf("{\"type\":\"roofed-lab-stages\",\"row_main_us\":%llu,\"row_worker_us\":%llu,\"row_worker_join_us\":%llu,\"projection_worker_join_us\":%llu,\"projection_worker_jobs\":%u,\"lcd_submit_us\":%llu,\"lcd_wait_us\":%llu,\"compositor_us\":%llu,\"present_service_us\":%llu,\"scalar_traversal_shading\":\"fused; no invented split\",\"tile_sort_performed\":false}\n",
    (unsigned long long)stats.main_render_us, (unsigned long long)stats.worker_render_us,
    (unsigned long long)stats.worker_join_us, (unsigned long long)measuredProjection.joinUs, measuredProjection.jobs,
    (unsigned long long)stats.submit_us, (unsigned long long)stats.wait_us,
    (unsigned long long)stats.compose_us, (unsigned long long)stats.service_us);
  // These are observed runtime values, separate from the ELF allocation audit.
  // This pinned ESP-IDF port reports task high-water in bytes.
  constexpr uint32_t internalCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
  constexpr uint32_t dmaCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA;
  Serial.printf("{\"type\":\"roofed-lab-memory\",\"internal_free\":%u,\"internal_min_free\":%u,\"internal_largest\":%u,\"dma_free\":%u,\"dma_min_free\":%u,\"dma_largest\":%u,\"loop_stack_highwater_bytes\":%u,\"worker_stack_highwater_bytes\":%u,\"cpu_hz\":%u,\"display_hz\":%u}\n",
    unsigned(heap_caps_get_free_size(internalCaps)), unsigned(heap_caps_get_minimum_free_size(internalCaps)), unsigned(heap_caps_get_largest_free_block(internalCaps)),
    unsigned(heap_caps_get_free_size(dmaCaps)), unsigned(heap_caps_get_minimum_free_size(dmaCaps)), unsigned(heap_caps_get_largest_free_block(dmaCaps)),
    unsigned(uxTaskGetStackHighWaterMark(nullptr)), worker.stackHighWaterBytes(), unsigned(ESP.getCpuFreqMHz()*1000000u), unsigned(lcdHz));
#endif
}
}

void setup() {
  const uint32_t start = micros();
  Serial.begin(115200); pinMode(0, INPUT_PULLUP); pinMode(21, OUTPUT); digitalWrite(21, LOW);
  ledcSetup(0, 5000, 8); ledcAttachPin(21, 0); ledcWrite(0, 0);
  for (const int p : {4, 16, 17}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  if (!lcd.init()) { Serial.println("CYD-CAVERN LCD initialization failed"); return; }
  lcd.setRotation(5); lcd.setColorDepth(16); lcd.setSwapBytes(false); lcd.initDMA(); lcd.fillScreen(TFT_BLACK);
  if (lcd.width() != 320 || lcd.height() != 240) { fail("Unsupported LCD dimensions"); return; }
  if (!resources.acquire(sizeof(Session), allocateResource, releaseResource, nullptr)) {
    fail("Display/mode allocation failed"); return;
  }
  strips[0] = static_cast<uint16_t*>(resources.strip(0)); strips[1] = static_cast<uint16_t*>(resources.strip(1));
  game = new(resources.mode()) Session;
  visions::display::Config config; config.strip_rows = StripRows;
  if constexpr(crystalRun)config.mode=visions::display::Mode::Damage;
#if defined(CAVERN_ATLAS_VIEW180)
  config.mode=visions::display::Mode::Damage;
#endif
  if (!pipeline.configure(config, strips[0], strips[1], 320 * StripRows)) {
    fail("Display pipeline rejected buffers"); return;
  }
#if TANGENTS_PARALLEL_ROWS
  worker.begin(tangent_resource_descriptor.worker_stack_bytes, 1, 0);
#endif
  touchReady = touch.begin();
  if (!touchReady) { fail("Touch controller initialization failed"); return; }
  if (!nightwood&&!Cavern::PortraitDemo){
  if (!progressStore.begin(*game, millis())) Serial.println("Cave NVS unavailable; play remains available without durable save.");
  else if (progressStore.error() != tangents::cavern_board::ProgressStore::Error::None)
    Serial.println("Cave record rejected; previous production campaign namespace is untouched.");
  }
  if constexpr(Cavern::PortraitDemo){
  game->portrait(true);game->drawDistance(24);
  displayClock(80000000);
 }else if constexpr(labNativeDefault)if(!game->cleanView())game->bootControl();
  rd = wr = 0; overflow = false; flatFacesRequested = lastFlatFaces = false; ready = true; lastUs = micros(); bootstrapUs = lastUs - start; ledcWrite(0, 200);
#if defined(CAVERN_ATLAS_VIEW180)
#if defined(CAVERN_ATLAS_FULLSCREEN)
#if defined(CAVERN_ATLAS_COMPARE)
  Serial.println("ROOFED ATLAS / FULLSCREEN AUTO 3 SETTLE / ORIENTATION 006");
  Serial.println("G rotate | Q matched ABBA demo/benchmark | ! cancel");
#else
  Serial.println("ROOFED ATLAS / FULLSCREEN PORTRAIT 3-TIER ADAPTIVE / SETTLE 003");
#endif
  Serial.println("A native B auto3 C half D third E quarter | u menu | t/T diagnostic motion witnesses");
#elif defined(CAVERN_ATLAS_VIEWPORTS)
  Serial.println("ROOFED ATLAS / PORTRAIT VIEWPORT LAB / FIELD 2");
  Serial.println("X/Y/Z 180/160/120 | A native B adaptive C corners D field1 E field4 F field2 G half H third I quarter");
#else
  Serial.println("ROOFED ATLAS / PORTRAIT 240x180 / NATIVE ADAPTIVE CORNERS FIELDS");
#endif
#else
  if constexpr(Cavern::PortraitDemo)Serial.println("ROOFED ATLAS / NATIVE PORTRAIT 240x200 / SWIPE+LOOK / EXACT FAST ATLAS");
#endif
 if constexpr(labNativeDefault&&!Cavern::PortraitDemo)Serial.println("ROOFED LAB 001 / NATIVE LANDSCAPE 320x240 / HUDLESS / 40MHz CONTROL / DRAFT HOLD");
#if defined(CAVERN_SCALAR_DDA)
  Serial.println(labNativeDefault?"ROOFED LAB / SCALAR DDA / DRAFT HOLD":"CRYSTAL RUN 023 / SCALAR DDA EXPERIMENT / DRAFT HOLD");
#endif
  if constexpr(!labNativeDefault)Serial.println(crystalRun ? "CRYSTAL RUN 023 / PORTRAIT 240x160 / DRAFT HOLD" : nightwood ? "NIGHTWOOD / RANGE RESEARCH / DRAFT HOLD" : strataDemo ? "THE ROOFED ATLAS / SCANLINES + WEATHERED STRATA / DRAFT HOLD" : "THE ROOFED ATLAS / SCANLINE DIAGNOSTIC / DRAFT HOLD");
  Serial.printf("{\"type\":\"cavern-source\",\"sha256\":\"%s\",\"cpu_hz\":240000000,\"lcd_spi_hz\":%u,\"psram\":false}\n", CAVERN_SOURCE_SHA256,unsigned(lcdHz));
  Serial.println("? status | p pause/resume | t row worker | s legacy/budgeted service | g grid/flat | l vertex lighting | u BOOT HUD toggle | v dual-core projection | k corner cache | j 4/8-row jobs | x first-hit masks | o baked light | w warm/cool alcove | y original strata | q reworked strata | z coherent scanlines | 8 qualify 80 MHz (90s lease) | 4 default 40 MHz | b banded projection; restart uses the two-tap touch menu");
  Serial.println("R / RANGE: cycle draw distance; 0/1/2/3/5 select 48/32/24/18/12; A/B/C/E select Nightwood views");
  if(crystalRun)Serial.println("Crystal views A/B/C/E/F/G/H; J hybrid; S cruise 12 / W cruise 8; I alternate fields/full; D subtle noise / L half / N native / P or Y adaptive to full / T edge half / U rotate layout / O full");
  else if(nightwoodLong)Serial.println("6 selects 64; 9 selects 96; F selects far clearing midpoint, G the moonpool");
  if(shapeLab)Serial.println("7 selects 128; H the cut-trunk grove; K cubes / V wedges / M two-triangle cut faces");
  status();
}
void loop() {
  if (!ready) { delay(20); return; }
  const uint32_t inputStart = micros();
  poll(nullptr); dispatch();
  static bool raw = false, stable = false; static uint32_t changed = 0;
  const bool boot = digitalRead(0) == LOW; const uint32_t ms = millis();
  if (boot != raw) { raw = boot; changed = ms; }
  if (stable != raw && ms - changed >= 30) { stable = raw; if (stable) game->bootControl(); }
  if(!Cavern::PortraitDemo&&lcdHz!=40000000 && uint32_t(millis()-clockLeaseStart)>=90000)displayClock(40000000);
  while (Serial.available()) {
    const char c = char(Serial.read());
#if defined(CAVERN_ATLAS_COMPARE)
    if(route.active){if(c=='!')endRoute(false);continue;}
    if(c=='G'){setAtlasOrientation(!portraitLayout);continue;}
    if(c=='Q'){startRoute();continue;}
#endif
    if(crystalRun&&c!='?'&&c!='\r'&&c!='\n')rasterDirty=true;
    const auto range=[&](unsigned i){game->drawDistance(tangents::cavern::Cavern::rangePreset(i));};
#if defined(CAVERN_ATLAS_VIEW180)
#if defined(CAVERN_ATLAS_FULLSCREEN)
    if(c=='t'||c=='T'){atlasBenchCase=c=='t'?1u:2u;atlasBenchUntil=millis()+4200u;}
    else if(c>='A'&&c<='E'){atlasBenchUntil=0;game->atlasPresentation(unsigned(c-'A'));rasterDirty=true;}
    else if(c=='#')Serial.printf("ATLAS %lu %u %u %u %u %u %u\n",(unsigned long)frames,
       unsigned(lastSamples),unsigned(intervalUs),unsigned(game->paused()),unsigned(nativeAborts),
       unsigned(inputDrops),unsigned(game->atlasPresentation()));
    else
#else
    if(c=='~'){atlasBenchUntil=millis()+7000u;}
#if defined(CAVERN_ATLAS_VIEWPORTS)
    else if(c=='X'||c=='Y'||c=='Z'){atlasBenchUntil=0;rasterDirty|=game->atlasView(c=='X'?180u:c=='Y'?160u:120u);}
    else if(c>='A'&&c<='I'){atlasBenchUntil=0;game->atlasPresentation(unsigned(c-'A'));rasterDirty=true;}
#else
    else if(c>='A'&&c<='E'){atlasBenchUntil=0;game->atlasPresentation(unsigned(c-'A'));rasterDirty=true;}
#endif
    else
#endif
#endif
    if(c=='R'){
      constexpr unsigned n=tangents::cavern::Cavern::RangeCount;
      unsigned i=0;for(;i<n&&game->game().drawDistance()!=tangents::cavern::Cavern::rangePreset(i);++i){}
      range((i+1)%n);
    }else if(c=='0'||c=='1'||c=='2'||c=='3'||c=='5')range(c=='5'?4:unsigned(c-'0'));
    else if(shapeLab&&c=='7')range(7);
    else if(crystalRun&&c=='I'&&!portraitLayout){const bool enable=!interlaceRequested;presentation('O');interlaceRequested=enable;}
    else if(crystalRun&&c=='U'){portraitLayout=!portraitLayout;game->portrait(portraitLayout);inputEdges.recover();interlaceRequested=false;nextField=0;}
    else if(!Cavern::PortraitDemo&&(crystalRun||labNativeDefault)&&(c=='D'||c=='L'||c=='N'||c=='P'||c=='T'||c=='Y'||c=='O'))presentation(c);
    else if(crystalRun&&c=='J')game->geometryMode(3);
    else if(crystalRun&&(c=='S'||c=='W')){game->speed(c=='S'?12.f:8.f);Serial.printf("cruise=%.1f\n",double(game->game().cruiseSpeed()));}
    else if(shapeLab&&c=='H')game->forestView(6);
    else if(shapeLab&&(c=='K'||c=='V'||c=='M'))game->geometryMode(c=='K'?0:c=='V'?1:2);
    else if(nightwoodLong&&(c=='6'||c=='9'))range(c=='6'?5:6);
    else if(nightwoodLong&&(c=='F'||c=='G'))game->forestView(c=='F'?4:5);
    else if(nightwood&&(c=='A'||c=='B'||c=='C'||c=='E'))game->forestView(c=='E'?3:unsigned(c-'A'));
#if defined(CAVERN_ATLAS_FAST)
    else if(c=='f'){game->atlasFast(!game->game().atlasFast());Serial.printf("atlas-fast=%s\n",game->game().atlasFast()?"on":"off");}
#endif
    else if (c == '?' ) status(); else if (c == 'p') game->pause(!game->paused());
    else if (c == 's') legacyProjectionService = !legacyProjectionService;
    else if (c == 'g') { flatFacesRequested = !flatFacesRequested; vertexLightRequested = false; }
    else if (c == 'l') { vertexLightRequested = !vertexLightRequested; if(vertexLightRequested)flatFacesRequested=false; }
    else if (c == 'u') game->bootControl();
    else if (c == 'k') cornerCache = !cornerCache;
    else if (c == 'b') bandedProjectionRequested = !bandedProjectionRequested;
    else if (c == 'j') jobRows = jobRows==4?8:4;
    else if (c == 'x') surfaceMode ^= tangents::cavern::Cavern::SurfaceMasks;
    else if (c == 'o') surfaceMode ^= tangents::cavern::Cavern::SurfaceLamps;
    else if (c == 'w') surfaceMode ^= tangents::cavern::Cavern::SurfaceAccent;
    else if (c == 'q') surfaceMode ^= tangents::cavern::Cavern::SurfaceReworked;
    else if (c == 'z') surfaceMode ^= tangents::cavern::Cavern::SurfaceScanline;
    else if (c == 'y') surfaceMode ^= tangents::cavern::Cavern::SurfaceStrata;
    else if (c == '8') {if constexpr(Cavern::PortraitDemo)displayClock(80000000);else qualifyClock();}
    else if (c == '4') displayClock(40000000);
    else if (c == 'v') projectionParallelRequested = !projectionParallelRequested;
  }
  inputDispatchUs = micros() - inputStart;
  if constexpr(crystalRun)if(portraitLayout&&game->takeModeRequest()){
    const char next=rasterRequested==Raster::Full?'P':adaptiveNative?'N':rasterRequested==Raster::Native?'L':
      rasterRequested==Raster::Half?'T':rasterRequested==Raster::HalfEdges?'D':'O';
    presentation(next);
  }
  if(portraitLayout)game->portraitMode(adaptiveNative?"AUTO":rasterRequested==Raster::Native?"NATIVE":
    rasterRequested==Raster::Half?"HALF":rasterRequested==Raster::HalfEdges?"EDGE":rasterRequested==Raster::Noise0?"NOISE":"FULL");
  const uint32_t now = micros();
#if defined(CAVERN_ATLAS_COMPARE)
  if(route.active&&game->paused())endRoute(false);
  if(game->atlasTakeRotate()&&!route.active)setAtlasOrientation(!portraitLayout);
  if(game->atlasTakeDemo()&&!route.active)startRoute();
  const bool fromRoute=route.active;
  const auto command=atlasRouteInput(route.frame);
  if(fromRoute){for(unsigned i=0;i<6;++i)game->step(command);}
  else game->advance(now-lastUs);
  const float frameAlpha=fromRoute?1.f:game->alpha();
#else
  game->advance(now-lastUs);
  const float frameAlpha=game->alpha();
#endif
  lastUs = now;
  simulationUs = micros() - now;
  serviceUs = serviceCalls = yieldUs = projectionAcquisitions = 0;
  const uint32_t projectionStart = micros();
  serviceBudget.begin(projectionStart);
  const bool projectionParallel = projectionParallelRequested && worker.ready();
  const bool hudChanged=lastPaused!=game->paused()||lastCleanView!=(game->cleanView()&&!game->paused());
  bool fullRefresh=rasterDirty||game->paused()||hudChanged;
#if defined(CAVERN_ATLAS_VIEW180)
  const unsigned atlasMode=game->atlasPresentation();
  fullRefresh|=atlasMode!=lastAtlasMode;
#if defined(CAVERN_ATLAS_VIEWPORTS)
  const auto atlasView=game->game().portraitView();
  fullRefresh|=atlasView!=lastAtlasView;
#endif
#endif
  if(fullRefresh)nextField=0;
  int field=crystalRun&&interlaceRequested&&!fullRefresh?nextField:-1;
  Raster mode=rasterRequested;
  if(mode==Raster::Noise0)mode=fullRefresh?Raster::Full:nextField?Raster::Noise1:Raster::Noise0;
  if(adaptiveNative&&mode==Raster::Native&&
     (nativeDemand.wantsFast(millis(),inputEdges.held())||game->game().pose().speed!=0))mode=Raster::Full;
  Raster raster=orient(mode);
#if defined(CAVERN_ATLAS_VIEW180)
  const bool benchDemand=atlasBenchUntil!=0&&int32_t(atlasBenchUntil-millis())>0;
#if defined(CAVERN_ATLAS_FULLSCREEN)
  const auto current=game->game().pose();
  auto motion=current;
  if(benchDemand&&atlasBenchCase==1)motion.speed=1.f;
#if defined(CAVERN_ATLAS_COMPARE)
  const uint32_t frameMs=fromRoute?route.frame*100u:millis();
  const bool hasTurn=fromRoute?command.x!=0.f:game->atlasTurningInput()||(benchDemand&&atlasBenchCase==2);
  const bool touchLease=!fromRoute&&nativeDemand.wantsFast(frameMs,false);
#else
  const uint32_t frameMs=millis();
  const bool hasTurn=game->atlasTurningInput()||(benchDemand&&atlasBenchCase==2);
  const bool touchLease=nativeDemand.wantsFast(frameMs,false);
#endif
  const auto tier=atlasMotion.detect(motion,hasTurn,game->game().climbing(),frameMs,touchLease);
  raster=game->paused()?Raster::PortraitNative:atlasMode==1?tier:
         atlasMode==2?Raster::AtlasFixedHalf:atlasMode==3?Raster::AtlasFixedThird:
         atlasMode==4?Raster::AtlasFixedQuarter:Raster::PortraitNative;
#if defined(CAVERN_ATLAS_COMPARE)
  raster=Cavern::atlasOrientation(raster,portraitLayout);
#endif
#else
  const bool active=benchDemand||nativeDemand.wantsFast(millis(),inputEdges.held())||game->game().pose().speed!=0;
  raster=(!fullRefresh&&active&&atlasMode==1)?Raster::Portrait:
         (!fullRefresh&&active&&atlasMode==2)?Raster::PortraitEdges:Raster::PortraitNative;
  if(!fullRefresh&&atlasMode>=3&&atlasMode<=5)field=(atlasMode==5?4:atlasMode==4?2:0)+nextField;
#if defined(CAVERN_ATLAS_VIEWPORTS)
  if(atlasMode>=6)raster=atlasMode==6?Raster::AtlasFixedHalf:atlasMode==7?Raster::AtlasFixedThird:Raster::AtlasFixedQuarter;
#endif
#endif
#endif
  nativeDemand.cancelled=false;
#if defined(CAVERN_ATLAS_FULLSCREEN)
  // A held but motionless finger must not block native forever. New touch
  // coordinates, presses and releases still yield at the next DMA strip.
  nativeDemand.armed=atlasMode==1&&!game->paused()&&Cavern::nativeRaster(raster);
#else
  nativeDemand.armed=adaptiveNative&&Cavern::nativeRaster(raster);
#endif
  const auto& windows=field==0?evenWindows:oddWindows;
  const auto* rects=field>=0?windows.data():nullptr;
  size_t rectCount=field>=0?windows.size():0;
#if defined(CAVERN_ATLAS_VIEW180)
  if(field==0||field==1){rects=field?atlasSingleOdd.data():atlasSingleEven.data();rectCount=atlasSingleEven.size();}
  if(field==2||field==3){rects=field&1?atlasGroupedOdd.data():atlasGroupedEven.data();rectCount=atlasGroupedEven.size();}
#if defined(CAVERN_ATLAS_VIEWPORTS)
  if(field>=4){rects=field&1?atlasPairOdd.data():atlasPairEven.data();rectCount=atlasPairEven.size();}
#endif
#endif
  const bool banded=bandedProjectionRequested||field>=0||raster!=Raster::Full;
  // The same worker handles projection and conversion sequentially, with
  // both joins before the caller can submit, poll input, or mutate state.
  measuredProjection.maxUs=measuredProjection.totalUs=0;
#if CAVERN_LAB_NATIVE_DEFAULT
  measuredProjection.joinUs=0;measuredProjection.jobs=0;
#endif
  auto* compute = projectionParallel ? &measuredProjection : nullptr;
  tangents::cavern::Cavern::Projection projection;
  const bool began = banded ?
    game->beginBandedFrame(projection,frameAlpha,projectionService,nullptr,flatFacesRequested,compute,vertexLightRequested,cornerCache,jobRows,surfaceMode,field,raster) :
    game->beginFrame(frameAlpha,projectionService,nullptr,flatFacesRequested,compute,vertexLightRequested,cornerCache,jobRows,surfaceMode);
  if(!began){fail("Frame lifecycle rejected entry");return;}
  projectionUs = micros() - projectionStart;
  auto& rows = parallelRows && worker.ready() ?
    static_cast<visions::display::RowExecutor&>(worker) : static_cast<visions::display::RowExecutor&>(serialRows);
  tangents::cavern::StripProjection pull(*game,rows);
  auto& executor=banded?static_cast<visions::display::RowExecutor&>(pull):rows;
  auto& output=field>=0?static_cast<visions::display::Sink&>(fieldSink):static_cast<visions::display::Sink&>(sink);
  tangents::cavern_board::InterruptibleSink interruptible(output,nativeDemand.cancelled);
  auto& frameSink=nativeDemand.armed?static_cast<visions::display::Sink&>(interruptible):output;
  const bool presented = pipeline.present(scene, {palette, {}, -1}, frameSink, executor, stats,
    {visions::display::esp32Micros, nullptr}, nullptr, {poll, nullptr},
    rects,rectCount);
  // Even fields end at LCD row 238; certify the final skipped raster
  // row without touching GRAM. No new rays run for that skipped row.
  if(presented&&field>=0)game->projectDisplayRowsThrough(240);
  const bool expectedAbort=nativeDemand.armed&&nativeDemand.cancelled&&!presented;
  nativeDemand.armed=false;
  const bool ok=presented&&(!banded||(pull.valid&&game->projectionComplete()));
  projectionUs+=uint32_t(pull.projectionUs);
  conversionUs=stats.raster_us>=pull.projectionUs?uint32_t(stats.raster_us-pull.projectionUs):0;
  game->endFrame();
  lastBandedProjection=banded;lastProjectionStrips=pull.successfulStrips;
  if (!ok) {
    if(expectedAbort){
      // DMA has drained and Session is no longer fenced. Dispatch queued
      // touches immediately on the next loop, with no stale projection work.
      ++nativeAborts;return;
    }
#if defined(CAVERN_ATLAS_VIEW180)
    if(field>=0||!Cavern::nativeRaster(raster)){game->atlasPresentation(0);rasterDirty=true;nextField=0;++fieldFailures;return;}
#endif
    if(!Cavern::PortraitDemo&&(field>=0||raster!=Raster::Full)){
      // Pipeline has released DMA; next loop restores all rows from a new
      // coherent frame. Do not let an optional field stop the application.
      interlaceRequested=false;rasterRequested=Raster::Full;rasterDirty=true;nextField=0;++fieldFailures;
      Serial.println("Crystal Run field rejected; restoring full frames.");
      return;
    }
    fail("Display transfer stopped safely");return;
  }
#if defined(CAVERN_ATLAS_FULLSCREEN)
  if(atlasMode==1&&!game->paused())atlasMotion.lease.completed(
      Cavern::atlasLandscape(raster)&&Cavern::atlasDivisor(raster)==2?Raster::AtlasFixedHalf:raster);
#endif
  lastField=field;lastPaused=game->paused();lastRaster=raster;rasterDirty=false;
  const bool portrait=Cavern::portraitRaster(raster);
  lastSamples=Cavern::nativeRaster(raster)?(portrait?Cavern::PortraitView*240u:76800u):Cavern::halfRaster(raster)?(portrait?4800u:9600u):
    Cavern::noiseRaster(raster)?(portrait?7200u:14400u):field>=0?9600u:portrait?9600u:19200u;
#if defined(CAVERN_ATLAS_VIEW180)
  lastAtlasMode=atlasMode;
#if defined(CAVERN_ATLAS_VIEWPORTS)
  lastAtlasView=atlasView;
  if(Cavern::atlasFixed(raster)||Cavern::atlasLandscape(raster)){
    const unsigned divisor=Cavern::atlasDivisor(raster);
    lastSamples=Cavern::scaledAxis(Cavern::atlasLandscape(raster)?320u:atlasView,divisor)*Cavern::scaledAxis(240u,divisor);
  }
#endif
  if(raster==Raster::PortraitNative)lastSamples=game->game().portraitView()*240u;
  if(raster==Raster::Portrait||raster==Raster::PortraitEdges)lastSamples=game->game().portraitView()/2*120u;
  if(field>=0)lastSamples/=2;
#endif
  lastSamples+=game->game().edgeRays();
  if(field>=0){nextField=1-(field&1);++fieldCount;}
  else if(Cavern::noiseRaster(raster))nextField^=1;
  else nextField=0;
  lastFlatFaces = flatFacesRequested;
  lastVertexLight = vertexLightRequested; lastSurfaceMode = vertexLightRequested ? surfaceMode : 0; lastCleanView = game->cleanView() && !game->paused();
  lastProjectionParallel = projectionParallel;
  lastProjectionJobs = projectionParallel ? ((banded?projection.height():tangents::cavern::Cavern::RenderHeight)+jobRows-1)/jobRows : 0;
#if CAVERN_LAB_NATIVE_DEFAULT
  lastProjectionJobs=measuredProjection.jobs;
  lastProjectionParallel=lastProjectionJobs!=0;
#endif
#if defined(CAVERN_SURFACE_MESH)
  lastMeshActive = game->game().meshActive(projection);
  if(lastMeshActive){lastProjectionParallel=false;lastProjectionJobs=0;}
#endif
  ++frames;
  const uint32_t completed = micros(); intervalUs = lastPresentUs ? completed - lastPresentUs : 0; lastPresentUs = completed;
#if defined(CAVERN_ATLAS_COMPARE)
  if(fromRoute){
   if(stats.transmitted_pixels!=76800||stats.submissions!=30){endRoute(false);return;}
   const auto st=game->game().status();
   route.data[route.frame]={game->game().stateHash(),lastSamples,game->game().frameSteps(),projectionUs,
       uint32_t(stats.present_us),route.frame?intervalUs:0u,uint16_t(st.collisions)};
   if(++route.frame==RouteFrames){
    Serial.printf("ROUTE PASS %u %c %u %u %u\n",route.pass,portraitLayout?'P':'L',unsigned(lcdHz),
        unsigned(inputDrops-route.startDrops),unsigned(nativeAborts-route.startAborts));
    for(unsigned i=0;i<RouteFrames;++i){const auto& v=route.data[i];
     Serial.printf("R %u %u %08lx %lu %lu %lu %lu %lu %u\n",route.pass,i,(unsigned long)v.state,
        (unsigned long)v.rays,(unsigned long)v.steps,(unsigned long)v.projectUs,(unsigned long)v.presentUs,
        (unsigned long)v.intervalUs,unsigned(v.collisions));
    }
    if(++route.pass==4)endRoute(true);else startRoutePass();
    lastUs=micros();lastPresentUs=0;
   }
  }
#endif
  // Durable writes occur only after the actual joined frame, never in either
  // service callback. Readback is required before abandoning the older slot.
  const uint32_t persistenceStart = micros();
  const auto previous = progressStore.error();
  if (progressStore.service(*game, millis())) Serial.println("Cave checkpoint saved and read back.");
  else if (progressStore.error() != previous) Serial.printf("Cave save error %u; older valid slot retained.\n", unsigned(progressStore.error()));
  persistenceUs = micros() - persistenceStart;
  delay(1);
}
