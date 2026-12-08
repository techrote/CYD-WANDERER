#include "../platform/esp32/progress_store.hpp"
#include <cstdio>
#include <cstdlib>
using namespace tangents;
using board::ProgressStore;
namespace {unsigned checks=0;void check(bool c){++checks;if(!c){std::fprintf(stderr,"NVS check %u failed\n",checks);std::abort();}}}
int main(){
 nvs_review::reset();Engine engine;ProgressStore store;check(store.begin(engine,0));check(nvs_review::lastNamespace=="cydexp002");check(!store.restored());
 engine.quality(Quality::Fast);check(!store.service(engine,100));check(!store.service(engine,2099));check(nvs_review::writes==0);
 check(engine.beginFrame(1));check(!store.service(engine,2200)&&nvs_review::writes==0);engine.endFrame();check(store.service(engine,2200));check(nvs_review::writes==1&&nvs_review::lastKey=="a2");
 check(!store.service(engine,10000)&&nvs_review::writes==1); // no per-tick writes
 Engine restored;ProgressStore restoreStore;check(restoreStore.begin(restored,0));check(restoreStore.restored()&&restored.settings().quality==Quality::Fast);
 engine.quality(Quality::Reference);check(!store.service(engine,10001));nvs_review::corruptWrite=true;check(!store.service(engine,12001));check(store.error()==ProgressStore::Error::Readback);check(nvs_review::lastKey=="b2");
 Engine fallback;ProgressStore fallbackStore;check(fallbackStore.begin(fallback,0));check(fallbackStore.restored()&&fallback.settings().quality==Quality::Fast);
 check(!store.service(engine,13000)&&nvs_review::writes==2);nvs_review::corruptWrite=false;check(store.service(engine,17001));check(store.error()==ProgressStore::Error::None&&store.writes()==2);
 Engine latest;ProgressStore latestStore;check(latestStore.begin(latest,0));check(latestStore.restored()&&latest.settings().quality==Quality::Reference);
 engine.calm(false);check(!store.service(engine,18000));nvs_review::shortWrite=true;check(!store.service(engine,23000));check(store.error()==ProgressStore::Error::Write);
 Engine afterShort;ProgressStore shortStore;check(shortStore.begin(afterShort,0));check(shortStore.restored()&&afterShort.settings().quality==Quality::Reference&&afterShort.settings().calm);
 nvs_review::reset();nvs_review::slots[4].length=5;Engine bad;ProgressStore badStore;check(badStore.begin(bad,0));check(!badStore.restored()&&badStore.error()==ProgressStore::Error::InvalidRecord);check(!badStore.service(bad,999999)&&nvs_review::writes==0);
 nvs_review::openResult=false;ProgressStore unavailable;check(!unavailable.begin(bad,0));check(!unavailable.service(bad,999999)&&unavailable.error()==ProgressStore::Error::Open);
 // Millisecond wrap preserves the full two-second debounce interval.
 nvs_review::reset();Engine wrapped;ProgressStore wrapStore;check(wrapStore.begin(wrapped,0xfffffff0u));wrapped.calm(false);check(!wrapStore.service(wrapped,0xfffffff0u));check(!wrapStore.service(wrapped,1000));check(wrapStore.service(wrapped,2000));
 std::printf("{\"result\":\"PASS\",\"checks\":%u,\"scope\":\"actual bounded NVS transport with Preferences double\",\"physical_power_loss\":\"NOT RUN\"}\n",checks);
}
