#include "../esp32/board.hpp"
#include "../esp32/resource_descriptor.hpp"
#include "progress_store.hpp"
#include "service_budget.hpp"
#include "../../common/resources.hpp"
#include "../../cavern/strip_projection.hpp"
#include "visions/display/esp32.h"
#include <esp_heap_caps.h>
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
visions::display::SerialRows serialRows;
visions::display::Esp32Rows worker;
visions::display::FrameStats stats;
visions::Palette palette{};
tangents::StartupResources resources;
tangents::cavern_board::ProgressStore progressStore;
uint16_t* strips[2]{};
constexpr unsigned StripRows = 8;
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
bool vertexLightRequested = false, lastVertexLight = false, lastCleanView = false;
bool projectionParallelRequested = false, lastProjectionParallel = false;
uint32_t lastProjectionJobs = 0;
bool bandedProjectionRequested=false,lastBandedProjection=false;
unsigned lastProjectionStrips=0;
bool cornerCache = true;
uint8_t surfaceMode = 0, lastSurfaceMode = 0;
unsigned jobRows = 4;
uint32_t clockLeaseStart = 0;
uint32_t lcdHz = TANGENTS_LCD_HZ;
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
struct MeasuredProjection final: visions::ComputeExecutor {
  uint32_t maxUs{},totalUs{},laneUs[2]{},waitUs[2]{},dispatchUs[2]{},jobs{};
  bool capture=false;
  void forRows(unsigned n,Function f,void* arg) override {
    const auto start=micros();
    if(capture&&n>1){
      struct Span{uint32_t begin=0,end=0;};
      struct Timed{Function fn;void* ctx;Span lane[2];} value{f,arg,{}};
      worker.forRows(n,[](void* p,unsigned begin,unsigned end){
        auto& t=*static_cast<Timed*>(p);auto& x=t.lane[begin?1:0];
        x.begin=micros();t.fn(t.ctx,begin,end);x.end=micros();
      },&value);
      const uint32_t finished=micros(),latest=std::max(value.lane[0].end-start,value.lane[1].end-start);
      for(unsigned i=0;i<2;++i){
        laneUs[i]+=value.lane[i].end-value.lane[i].begin;
        waitUs[i]+=latest-(value.lane[i].end-start);
        dispatchUs[i]+=value.lane[i].begin-start;
      }
      waitedAfterCaller+=finished-value.lane[0].end;++jobs;
    }else worker.forRows(n,f,arg);
    const auto elapsed=micros()-start;
    if(elapsed>maxUs)maxUs=elapsed;
    totalUs+=elapsed;
  }
  uint32_t waitedAfterCaller=0;
  void clear(){maxUs=totalUs=jobs=waitedAfterCaller=0;for(unsigned i=0;i<2;++i)laneUs[i]=waitUs[i]=dispatchUs[i]=0;}
} measuredProjection;

uint32_t probeClock(){
#if defined(__XTENSA__)
  uint32_t cycles; __asm__ __volatile__("rsr.ccount %0":"=a"(cycles)::"memory"); return cycles;
#else
  return micros(); // Host adapter compilation only, not ESP32 cycles.
#endif
}
struct Diagnostic {
  unsigned warm=0,left=0,n=0,samples=0,jobs=0,rays=0;
  bool active=false,measure=false,motion=false,changedMode=false;
  tangents::cavern::Cavern::Pose pose{};
  unsigned flags=0, dropped=0, inputStart=0;
  uint64_t begin=0,end=0,ray=0,shade=0,read=0,project=0,frame=0,dma=0,join=0;
  uint64_t lane[2]{},wait[2]{},dispatch[2]{};
  void arm(bool enabled){*this={};active=true;measure=enabled;warm=4;left=32;}
  void report()const{
    if(active||!n)return;
    Serial.printf("{\"type\":\"cavern-diagnostic\",\"profiled\":%u,\"frames\":%u,\"samples\":%u,\"rays_steps\":%u,\"ray_cycles\":%llu,\"shade_cycles\":%llu,\"read_cycles\":%llu,\"project_us\":%llu,\"frame_us\":%llu,\"dma_us\":%llu,\"jobs\":%u,\"lane_us\":[%llu,%llu],\"lane_wait_us\":[%llu,%llu],\"dispatch_us\":[%llu,%llu],\"post_caller_join_us\":%llu,\"wall_us\":%llu,\"mode\":%u,\"motion\":%u,\"mode_changed\":%u,\"input_drops\":%u}\n",
      measure?1u:0u,n,samples,rays,(unsigned long long)ray,(unsigned long long)shade,(unsigned long long)read,
      (unsigned long long)project,(unsigned long long)frame,(unsigned long long)dma,jobs,
      (unsigned long long)lane[0],(unsigned long long)lane[1],(unsigned long long)wait[0],(unsigned long long)wait[1],
      (unsigned long long)dispatch[0],(unsigned long long)dispatch[1],(unsigned long long)join,
      (unsigned long long)(end-begin),flags,motion?1u:0u,changedMode?1u:0u,dropped);
  }
} diagnostic;
#else
struct MeasuredProjection final: visions::ComputeExecutor {
  uint32_t maxUs{},totalUs{};
  void forRows(unsigned n,Function f,void* arg) override {
    const auto start=micros(); worker.forRows(n,f,arg);
    const auto elapsed=micros()-start;
    if(elapsed>maxUs)maxUs=elapsed;
    totalUs+=elapsed;
  }
} measuredProjection;
#endif

// Between frames only. Write through the real streamed DMA path, then read
// the same GRAM back at the fixed conservative read clock. Each scan uses a
// different deterministic pattern; an all-zero/no-SDO reply cannot pass.
void displayClock(uint32_t hz){
  lcd.waitDMA(); lcd.setWriteClock(hz); lcdHz=hz;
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
tangents::board::TouchSample queue[tangents::board::TouchQueueCapacity];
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
  const uint8_t next = uint8_t((wr + 1) % tangents::board::TouchQueueCapacity);
  if (next == rd) { ++inputDrops; overflow = true; return; }
  queue[wr] = sample; wr = next;
  const uint32_t occupied = (wr + tangents::board::TouchQueueCapacity - rd) % tangents::board::TouchQueueCapacity;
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
    game->pointer(false, 0, 0, false); rd = wr; overflow = false; return;
  }
  while (rd != wr) {
    const auto sample = queue[rd]; rd = uint8_t((rd + 1) % tangents::board::TouchQueueCapacity);
    game->pointer(sample.down, sample.x, sample.y, sample.valid);
  }
}
void status() {
  if (!game) return;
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
    "\"frame_ray_steps\":%u,\"max_ray_steps\":%u,\"hard_ray_steps_limit\":1843200,"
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
    unsigned((wr + tangents::board::TouchQueueCapacity - rd) % tangents::board::TouchQueueCapacity),
    flatFacesRequested ? "true" : "false", lastFlatFaces ? "true" : "false",
    (unsigned long long)stats.raster_us, (unsigned long long)stats.wait_us,
    (unsigned long long)stats.present_us, unsigned(intervalUs),
    unsigned(cave.frameSteps()), unsigned(cave.maxRaySteps()), unsigned(maxTouchGap),
    unsigned(inputDrops), unsigned(game->dropped()), unsigned(bootstrapUs),
    unsigned(ESP.getFreeHeap()), unsigned(ESP.getMinFreeHeap()),
    unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
    unsigned(sizeof(Session)), unsigned(sizeof(tangents::cavern::Cavern)),
    worker.ready() ? "true" : "false", worker.stackHighWaterBytes(),
    parallelRows && worker.ready() ? "true" : "false",
    projectionParallelRequested ? "true" : "false",
    lastProjectionParallel ? "true" : "false",unsigned(lastProjectionJobs),
    vertexLightRequested ? "true" : "false",lastVertexLight ? "true" : "false",lastCleanView ? "true" : "false");
  Serial.printf("{\"type\":\"cavern-gouraud-profile\",\"corner_cache\":%s,\"job_rows\":%u,\"job_wall_us_max\":%u,\"job_wall_us_total\":%u,\"surface_requested\":%u,\"surface_last_present\":%u,\"lcd_hz\":%u}\n",
    cornerCache?"true":"false",jobRows,unsigned(measuredProjection.maxUs),unsigned(measuredProjection.totalUs),unsigned(surfaceMode),unsigned(lastSurfaceMode),unsigned(lcdHz));
  Serial.printf("{\"type\":\"cavern-strip-profile\",\"projection_banded_requested\":%s,\"projection_banded_last_present\":%s,\"projection_strips\":%u,\"present_includes_projection\":%s,\"present_service_gap_us\":%llu}\n",
    bandedProjectionRequested?"true":"false",lastBandedProjection?"true":"false",lastProjectionStrips,
    lastBandedProjection?"true":"false",(unsigned long long)stats.max_service_gap_us);
  Serial.printf("{\"type\":\"cavern-research-save\",\"ready\":%s,\"restored\":%s,\"pending\":%s,\"verified_writes\":%u,\"error\":%u}\n",
    progressStore.ready() ? "true" : "false", progressStore.restored() ? "true" : "false",
    progressStore.pending() ? "true" : "false", unsigned(progressStore.writes()), unsigned(progressStore.error()));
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
  if (!pipeline.configure(config, strips[0], strips[1], 320 * StripRows)) {
    fail("Display pipeline rejected buffers"); return;
  }
#if TANGENTS_PARALLEL_ROWS
  worker.begin(tangent_resource_descriptor.worker_stack_bytes, 1, 0);
#endif
  touchReady = touch.begin();
  if (!touchReady) { fail("Touch controller initialization failed"); return; }
  if (!progressStore.begin(*game, millis())) Serial.println("Cave NVS unavailable; play remains available without durable save.");
  else if (progressStore.error() != tangents::cavern_board::ProgressStore::Error::None)
    Serial.println("Cave record rejected; previous production campaign namespace is untouched.");
  rd = wr = 0; overflow = false; flatFacesRequested = lastFlatFaces = false; ready = true; lastUs = micros(); bootstrapUs = lastUs - start; ledcWrite(0, 200);
  Serial.println("THE ROOFED ATLAS / OPTIONAL CYD RESEARCH / DRAFT HOLD");
  Serial.printf("{\"type\":\"cavern-source\",\"sha256\":\"%s\",\"cpu_hz\":240000000,\"lcd_spi_hz\":40000000,\"psram\":false}\n", CAVERN_SOURCE_SHA256);
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
  Serial.println("? status | p pause/resume | t row worker | s legacy/budgeted service | g grid/flat | l vertex lighting | u BOOT HUD toggle | v dual-core projection | k corner cache | j 4/8-row jobs | x first-hit masks | o baked light | w warm/cool alcove | D control / d probe (32 frames) / e dump | 8 qualify 80 MHz (90s lease) | 4 default 40 MHz | b banded projection; restart uses the two-tap touch menu");
#else
  Serial.println("? status | p pause/resume | t row worker | s legacy/budgeted service | g grid/flat | l vertex lighting | u BOOT HUD toggle | v dual-core projection | k corner cache | j 4/8-row jobs | x first-hit masks | o baked light | w warm/cool alcove | 8 qualify 80 MHz (90s lease) | 4 default 40 MHz | b banded projection; restart uses the two-tap touch menu");
#endif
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
  if(lcdHz!=40000000 && uint32_t(millis()-clockLeaseStart)>=90000)displayClock(40000000);
  while (Serial.available()) {
    const char c = char(Serial.read());
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
    if(c=='e'){diagnostic.report();continue;}
    if(diagnostic.active)continue; // Never print or change serial mode inside a capture.
    if(c=='d'||c=='D'){diagnostic.arm(c=='d');continue;}
#endif
    if (c == '?') status(); else if (c == 'p') game->pause(!game->paused()); else if (c == 't') parallelRows = !parallelRows;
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
    else if (c == '8') qualifyClock();
    else if (c == '4') displayClock(40000000);
    else if (c == 'v') projectionParallelRequested = !projectionParallelRequested;
  }
  inputDispatchUs = micros() - inputStart;
  const uint32_t now = micros(); game->advance(now - lastUs); lastUs = now;
  simulationUs = micros() - now;
  serviceUs = serviceCalls = yieldUs = projectionAcquisitions = 0;
  const uint32_t projectionStart = micros();
  serviceBudget.begin(projectionStart);
  const bool projectionParallel = projectionParallelRequested && worker.ready();
  const bool banded=bandedProjectionRequested;
  // The same worker handles projection and conversion sequentially, with
  // both joins before the caller can submit, poll input, or mutate state.
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
  const bool capturing=diagnostic.active&&!diagnostic.warm;
  measuredProjection.clear();
  measuredProjection.capture=capturing&&diagnostic.measure;
  game->profileProjection(measuredProjection.capture?probeClock:nullptr,diagnostic.n);
  const auto capturedPose=game->game().pose();
  const unsigned modeFlags=unsigned(surfaceMode)|(unsigned(vertexLightRequested)<<3)|(unsigned(banded)<<4)|
    (unsigned(projectionParallel)<<5)|(unsigned(cornerCache)<<6)|(unsigned(jobRows==8)<<7)|
    (unsigned(game->cleanView())<<8)|(unsigned(lcdHz==80000000)<<9)|(unsigned(game->paused())<<10)|
    (unsigned(flatFacesRequested)<<11)|(unsigned(parallelRows)<<12)|(unsigned(legacyProjectionService)<<13);
  if(capturing&&!diagnostic.n){diagnostic.begin=now;diagnostic.flags=modeFlags;diagnostic.pose=capturedPose;diagnostic.inputStart=inputDrops;}
#else
  measuredProjection.maxUs=measuredProjection.totalUs=0;
#endif
  auto* compute = projectionParallel ? &measuredProjection : nullptr;
  tangents::cavern::Cavern::Projection projection;
  const bool began = banded ?
    game->beginBandedFrame(projection,game->alpha(),projectionService,nullptr,flatFacesRequested,compute,vertexLightRequested,cornerCache,jobRows,surfaceMode) :
    game->beginFrame(game->alpha(),projectionService,nullptr,flatFacesRequested,compute,vertexLightRequested,cornerCache,jobRows,surfaceMode);
  if(!began){fail("Frame lifecycle rejected entry");return;}
  projectionUs = micros() - projectionStart;
  auto& rows = parallelRows && worker.ready() ?
    static_cast<visions::display::RowExecutor&>(worker) : static_cast<visions::display::RowExecutor&>(serialRows);
  tangents::cavern::StripProjection pull(*game,rows);
  auto& executor=banded?static_cast<visions::display::RowExecutor&>(pull):rows;
  const bool presented = pipeline.present(scene, {palette, {}, -1}, sink, executor, stats,
    {visions::display::esp32Micros, nullptr}, nullptr, {poll, nullptr});
  const bool ok=presented&&(!banded||(pull.valid&&game->projectionComplete()));
  projectionUs+=uint32_t(pull.projectionUs);
  game->endFrame();
  lastBandedProjection=banded;lastProjectionStrips=pull.successfulStrips;
  if (!ok) { fail("Display transfer stopped safely"); return; }
  lastFlatFaces = flatFacesRequested;
  lastVertexLight = vertexLightRequested; lastSurfaceMode = vertexLightRequested ? surfaceMode : 0; lastCleanView = game->cleanView() && !game->paused();
  lastProjectionParallel = projectionParallel;
  lastProjectionJobs = projectionParallel ? (tangents::cavern::Cavern::RenderHeight+jobRows-1)/jobRows : 0;
  ++frames;
  const uint32_t completed = micros(); intervalUs = lastPresentUs ? completed - lastPresentUs : 0; lastPresentUs = completed;
#if defined(CAVERN_PROJECTION_DIAGNOSTIC)
  if(capturing){
    auto& d=diagnostic;const auto& q=d.pose;
    d.motion|=capturedPose.x!=q.x||capturedPose.z!=q.z||capturedPose.feet!=q.feet||capturedPose.pitch!=q.pitch||capturedPose.heading!=q.heading||capturedPose.speed!=q.speed||capturedPose.speed!=0;
    d.changedMode|=modeFlags!=d.flags;
    const auto& probes=game->game().probeTotals();
    d.samples+=probes.count;d.rays+=game->game().frameSteps();d.ray+=probes.rayCycles;d.shade+=probes.shadeCycles;d.read+=probes.readCycles;
    d.project+=projectionUs;d.frame+=intervalUs;d.dma+=stats.wait_us;
    d.jobs+=measuredProjection.jobs;d.join+=measuredProjection.waitedAfterCaller;
    for(unsigned i=0;i<2;++i){d.lane[i]+=measuredProjection.laneUs[i];d.wait[i]+=measuredProjection.waitUs[i];d.dispatch[i]+=measuredProjection.dispatchUs[i];}
    ++d.n;d.end=d.begin+uint32_t(completed-uint32_t(d.begin));d.dropped=inputDrops-d.inputStart;
    if(!--d.left)d.active=false;
  }else if(diagnostic.active&&diagnostic.warm)--diagnostic.warm;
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
