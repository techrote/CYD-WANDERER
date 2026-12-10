#include "../platform/esp32/progress_store.hpp"
#include <cstdio>
#include <cstdlib>
using namespace tangents;
using board::ProgressStore;
namespace { unsigned checks=0; void check(bool condition,const char* label) {
 ++checks;if(!condition){std::fprintf(stderr,"NVS mode isolation failed: %s (%u)\n",label,checks);std::abort();}
}}
int main(){
 nvs_review::reset();
 Engine active;ProgressStore original;check(original.begin(active,0),"bind initial flight");
 check(active.mode()==Mode::Aviator,"combined build begins in flight");
 check(active.select(Mode::Isometric,1,103),"switch to Mesa");
 active.quality(Quality::Fast);
 check(!original.service(active,10000),"old mode transport refuses write");
 check(original.error()==ProgressStore::Error::ModeMismatch&&nvs_review::writes==0,"explicit mode mismatch has no side effect");
 ProgressStore mesaStore;check(mesaStore.begin(active,0),"bind Mesa namespace key");
 active.quality(Quality::Reference);
 check(!mesaStore.service(active,100)&&mesaStore.pending(),"Mesa revision starts debounce");
 check(mesaStore.service(active,2100)&&nvs_review::lastKey=="a2","Mesa writes only its own key");
 check(nvs_review::slots[4].length==CampaignProgress::Bytes&&nvs_review::slots[0].length==0,"Mesa and flight slots independent");

 Engine flight;ProgressStore flightStore;check(flightStore.begin(flight,0),"bind flight");
 check(!flightStore.restored(),"Mesa record cannot restore into flight");
 flight.quality(Quality::Fast);
 check(!flightStore.service(flight,100),"flight debounce");
 check(flightStore.service(flight,2100)&&nvs_review::lastKey=="a0","flight writes its own key");
 check(nvs_review::slots[4].length==CampaignProgress::Bytes,"flight save preserves Mesa payload");

 check(flight.select(Mode::Sideworld,3,701),"switch flight engine to Sideworld");
 check(!flightStore.service(flight,10000)&&flightStore.error()==ProgressStore::Error::ModeMismatch,"flight binding rejects Sideworld");
 check(nvs_review::writes==2,"mismatch never touches storage");
 ProgressStore sideStore;check(sideStore.begin(flight,0)&&!sideStore.restored(),"independent Sideworld binding");
 flight.quality(Quality::Fast);
 check(!sideStore.service(flight,100),"Sideworld debounce");
 check(sideStore.service(flight,2100)&&nvs_review::lastKey=="a1","Sideworld writes its own key");

 Engine mesa;check(mesa.select(Mode::Isometric,1,103),"new Mesa engine");
 ProgressStore mesaRestore;check(mesaRestore.begin(mesa,0)&&mesaRestore.restored(),"restore Mesa");
 check(mesa.settings().quality==Quality::Reference,"Mesa retains its distinct setting");
 Engine flightAgain;ProgressStore flightRestore;check(flightRestore.begin(flightAgain,0)&&flightRestore.restored(),"restore flight");
 check(flightAgain.settings().quality==Quality::Fast,"flight retains its distinct setting");
 Engine side;check(side.select(Mode::Sideworld,3,701),"new Sideworld engine");
 ProgressStore sideRestore;check(sideRestore.begin(side,0)&&sideRestore.restored(),"restore Sideworld");
 check(side.settings().quality==Quality::Fast,"Sideworld retains its setting");

 // A byte-valid CRC record under the wrong key is still rejected by mode.
 nvs_review::slots[4]=nvs_review::slots[0];
 Engine wrong;check(wrong.select(Mode::Isometric,1,103),"Mesa for hostile record");
 const auto priorRevision=wrong.progressRevision();const auto priorQuality=wrong.settings().quality;
 ProgressStore reject;check(reject.begin(wrong,0),"storage available for hostile record");
 check(!reject.restored()&&reject.error()==ProgressStore::Error::InvalidRecord,"valid CRC cannot bypass mode identity");
 check(wrong.progressRevision()==priorRevision&&wrong.settings().quality==priorQuality,"wrong-mode restore is atomic");
 check(nvs_review::writes==3,"all reads and rejected writes leave flash untouched");
 std::printf("{\"result\":\"PASS\",\"checks\":%u,\"scope\":\"three real Engine modes with bounded Preferences double\",\"physical_power_loss\":\"NOT RUN\"}\n",checks);
}
