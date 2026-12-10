#include "../common/engine.hpp"
#include "../sideworld/fixtures.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace tangents;
namespace {
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"PROGRESS FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(false)
using Bytes=std::array<uint8_t,CampaignProgress::Bytes>;
Bytes saved(const Engine& e){Bytes d{};CHECK(e.exportProgress(d.data(),d.size()));return d;}
void repair(Bytes& d){CampaignProgress::put(d.data()+60,CampaignProgress::crc(d.data(),60));}
void roundtrip(){
 auto a=std::make_unique<Engine>(),b=std::make_unique<Engine>();
 for(unsigned m=0;m<3;++m){CHECK(a->select(Mode(m),uint8_t(a->sceneCountFor(Mode(m))-1),0xffffff00u+m));a->quality(Quality(m));a->calm(m!=1);a->guidance(m!=2);}
 auto initial=saved(*a);CHECK(b->importProgress(initial.data(),initial.size()));
 CHECK(b->mode()==a->mode()&&b->status().scene==a->status().scene&&b->status().seed==a->status().seed);
 for(unsigned m=0;m<3;++m){a->selectMode(Mode(m));b->selectMode(Mode(m));CHECK(a->status().scene==b->status().scene&&a->status().seed==b->status().seed);
 CHECK(a->settings().quality==b->settings().quality&&a->settings().calm==b->settings().calm&&a->settings().guidance==b->settings().guidance);}
 b->select(Mode::Sideworld,0,sideworld::fixtures::Seed);for(int i=0;i<100;++i)b->step({1});
 const auto travelling=b->status();auto d=saved(*b);CHECK(b->importProgress(d.data(),d.size()));
 CHECK(b->status().ticks==0&&b->status().x!=travelling.x&&b->status().collected==0);
}
void corruption(){
 auto e=std::make_unique<Engine>();CHECK(e->select(Mode::Sideworld,0,71));const auto reference=saved(*e);
 for(unsigned bit=0;bit<CampaignProgress::Bytes*8;++bit){auto bad=reference;bad[bit/8]^=uint8_t(1u<<(bit%8));CHECK(!e->importProgress(bad.data(),bad.size()));CHECK(saved(*e)==reference);}
 for(unsigned n=0;n<CampaignProgress::Bytes;++n){CHECK(!e->importProgress(reference.data(),n));CHECK(saved(*e)==reference);}
 CHECK(!e->importProgress(nullptr,CampaignProgress::Bytes));CHECK(!e->exportProgress(nullptr,CampaignProgress::Bytes));
 for(unsigned field:{4u,5u,6u,7u,8u,11u,14u,44u}){auto bad=reference;bad[field]=255;repair(bad);CHECK(!e->importProgress(bad.data(),bad.size()));CHECK(saved(*e)==reference);}
 auto bad=reference;CampaignProgress::put(bad.data()+32,0x80000000u);repair(bad);CHECK(!e->importProgress(bad.data(),bad.size()));CHECK(saved(*e)==reference);
 CHECK(e->beginFrame(1));CHECK(!e->importProgress(reference.data(),reference.size()));e->endFrame();CHECK(saved(*e)==reference);
}
void completion(){
 auto e=std::make_unique<Engine>();const auto& route=sideworld::fixtures::Routes[0];CHECK(e->select(Mode::Sideworld,route.scene,sideworld::fixtures::Seed));
 for(unsigned t=0;t<route.ticks;++t)e->step(sideworld::fixtures::inputAt(route,t));
 CHECK(e->status().complete);CHECK(e->completedScenes(Mode::Sideworld)==1u);
 const auto revision=e->progressRevision();for(int t=0;t<120;++t)e->step({});CHECK(e->progressRevision()==revision);
 const auto d=saved(*e);auto b=std::make_unique<Engine>();CHECK(b->importProgress(d.data(),d.size()));
 CHECK(b->completedScenes(Mode::Sideworld)==1u);CHECK(b->status().ticks==0&&!b->status().complete);
 CHECK(b->continueExpedition());CHECK(b->status().scene==3&&b->expeditionTotal()==6);CHECK(b->completedScenes(Mode::Sideworld)==1u);
}
void visibleCompass(){
 auto e=std::make_unique<Engine>();auto flight=std::make_unique<aviator::Aviator>();
 CHECK(e->select(Mode::Aviator,3,0x12345678));flight->reset(3,0x12345678);
 flight->prepare(1,e->settings());CHECK(e->beginFrame(1));
 std::array<uint16_t,Width> raw{},hud{};
 for(int y=22;y<=26;++y){flight->renderRow(y,0,Width,raw.data());e->renderRow(y,0,Width,hud.data());CHECK(raw==hud);}
 e->endFrame();
}
void controls(){
 InputRouter r;
 for(Mode m:{Mode::Aviator,Mode::Sideworld,Mode::Isometric}){r.mode(m);r.expeditionActions(true);r.pointer(false,160,100);r.pointer(true,120,20);r.pointer(true,220,20);auto reserved=r.consume();CHECK(reserved.x==0&&reserved.y==0&&!reserved.pointerDown&&!reserved.pointerPressed&&reserved.pressed==0);r.pointer(false,220,20);CHECK(!r.consume().pointerPressed);}
 r.mode(Mode::Aviator);r.expeditionActions(true);r.pointer(false,160,100);r.pointer(true,120,32);r.pointer(true,220,32);CHECK(r.consume().x==0);r.pointer(false,220,32);r.pointer(true,285,185);CHECK(r.consume().pressed==0);r.pointer(false,285,185);CHECK(r.consume().pressed==Alternate);CHECK(r.consume().pressed==0);
 r.pointer(true,285,185);r.pointer(true,250,185);r.pointer(false,250,185);CHECK(r.consume().pressed==0);
 r.pointer(true,285,185);r.modal(true);r.pointer(false,285,185);CHECK(r.consume().pressed==0);r.modal(false);
 r.mode(Mode::Sideworld);r.pointer(true,160,160);r.pointer(true,160,100);auto i=r.consume();CHECK(i.y==1&&i.x==0&&(i.pressed&Action));
 r.pointer(true,160,160);CHECK(r.consume().pressed==0);r.pointer(true,160,100);CHECK(r.consume().pressed&Action);r.pointer(false,160,100);
}
}
int main(){roundtrip();corruption();completion();controls();visibleCompass();std::printf("PASS campaign progress: %u checks; serialized=%zu bytes; physical NVS NOT RUN\n",checks,CampaignProgress::Bytes);}
