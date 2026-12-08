// Independent successor witnesses. Route pilots emit ordinary binary controls;
// all geometry, collision and rendered pixels come from the shipping C++ mode.
#include "sideworld.hpp"
#include "expedition_fixtures.hpp"
#include "../common/input.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace tangents;
using namespace tangents::sideworld;
static std::atomic<uint64_t> allocationCount{0};
void* operator new(std::size_t n) { allocationCount.fetch_add(1); if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

namespace {
unsigned checks = 0;
void require(bool test, const char* description) {
    ++checks;
    if (!test) { std::cerr << "FAIL: " << description << '\n'; std::exit(1); }
}
using Frame = std::array<uint16_t, Width * Height>;
void render(Sideworld& game, Frame& frame, Quality quality = Quality::Balanced, bool calm = true, float alpha = 1) {
    game.prepare(alpha, {quality,calm,true});
    for (int y = 0; y < Height; ++y) game.renderRow(y,0,Width,frame.data() + y * Width);
}
uint64_t hash(const Frame& frame) {
    uint64_t h = 1469598103934665603ull;
    for (auto p : frame) { h ^= p; h *= 1099511628211ull; } return h;
}
void writeFrame(const Frame& frame, const std::filesystem::path& path) {
    std::ofstream file(path,std::ios::binary); file << "P6\n320 240\n255\n";
    for (auto p : frame) {
        const char rgb[] = {char(((p >> 11) & 31) * 255 / 31),char(((p >> 5) & 63) * 255 / 63),char((p & 31) * 255 / 31)};
        file.write(rgb,3);
    }
}
void capture(Sideworld& game, const std::filesystem::path& path, bool calm = true) {
    Frame frame; render(game,frame,Quality::Balanced,calm); writeFrame(frame,path);
}
void geometryWitnesses(const std::filesystem::path& output) {
    World w;
    require(World::StorageBytes == 24576 && sizeof(World) == 24580, "one fixed packed arena and two bounded dimensions");
    w.generate(3,77); const auto before = w.hash(); const int width = w.width();
    for (const auto dims : {std::array<int,2>{513,96},{512,97},{-1,64},{192,0},{511,96},{0x7fffffff,0x7fffffff}})
        require(!w.configure(dims[0],dims[1]) && w.hash() == before && w.width() == width, "oversized/invalid capacity refused transactionally");
    require(w.configure(512,96), "maximum dimensions admitted without allocation");
    for (int material = 0; material < 16; ++material) {
        w.set(4,4,uint8_t(material));
        require(w.material(4,4) == material, "all four-bit materials round trip");
        require(w.solid(4,4) == (material != 0 && material != 9 && material != 10), "ladder and shallow water passability explicit");
    }
    require(w.climbable(4,4) == false, "solid material cannot become ladder");
    for (uint8_t scene = 3; scene < Sideworld::SceneCount; ++scene) {
        const auto& layout = expeditionLayout(scene);
        w.generate(scene,expedition_fixtures::Seed); World other; other.generate(scene,expedition_fixtures::Seed);
        require(w.hash() == other.hash(), "long authored layout regenerates deterministically");
        require(w.width() == layout.width && w.height() == 96, "actual active dimensions agree with stage");
        require(!overlapsSolid(w,layout.spawnX,layout.spawnY) && overlapsSolid(w,layout.spawnX,layout.spawnY+.02f), "authored spawn has real support and clear body");
        for (unsigned i=0;i<layout.relayCount;++i) {
            const auto r=layout.relays[i];
            require(!overlapsSolid(w,r.x,r.y+1) && overlapsSolid(w,r.x,r.y+1.04f), "required relay checkpoint is supported and unoccupied");
        }
        for (unsigned i=0;i<layout.mechanismCount;++i) {
            const auto m=layout.mechanisms[i];
            require(!overlapsSolid(w,m.x,m.y+1) && overlapsSolid(w,m.x,m.y+1.04f), "lever checkpoint is supported and clear");
            require(w.material(m.gateX,m.gateY)==8, "closed mechanism gate is real solid occupancy");
        }
        unsigned ladder=0,voids=0,water=0;
        std::ofstream pgm(output/("world-"+std::to_string(scene)+".pgm"),std::ios::binary);
        pgm << "P5\n" << w.width() << ' ' << w.height() << "\n255\n";
        for(int y=0;y<w.height();++y)for(int x=0;x<w.width();++x){
            const auto m=w.material(x,y);ladder+=m==9;water+=m==10;
            if(y>w.surface(x)&&!solidMaterial(m))++voids;
            const char byte=char(m*16);pgm.write(&byte,1);
        }
        require(ladder>50 && voids>1000, "stage contains tall climbable structures and real roofed/overhanging voids");
        if(scene==4)require(water==68,"aqueduct shallow-water cells are bounded and explicit");
    }
}
void compositionWitnesses() {
    World world;
    auto generate = [&world](uint8_t scene) { world.generate(scene,expedition_fixtures::Seed); };
    auto safeFloor = [&world](float x,float feet) {
        require(!overlapsSolid(world,x,feet)&&overlapsSolid(world,x,feet+.04f),
                "composed corridor retains a clear supported ordinary walking body");
        require(!overlapsSolid(world,x,feet-4.0f),
                "composed ordinary corridor keeps conservative four-cell jump clearance");
    };
    generate(3);
    require(world.solid(104,52)&&!world.solid(104,57),"Glass low mineral roof and real passage both exist");
    safeFloor(104.5f,62);
    require(world.solid(310,55)&&!world.solid(310,61),"later mineral canopy has occupied thickness above its void");
    safeFloor(310.5f,66);
    generate(4);
    require(world.solid(164,34)&&!world.solid(164,42),"high fungal gallery now has an actual visible ceiling");
    safeFloor(164.5f,48);
    require(world.solid(114,76)&&world.material(114,85)==ShallowWaterMaterial,
            "low fungal vault and shallow passable pool share the same occupancy");
    safeFloor(114.5f,86);
    require(world.solid(382,71)&&!world.solid(382,79),"second fungal chamber contains a real higher central arch");
    safeFloor(382.5f,86);
    generate(5);
    require(world.solid(119,60)&&world.solid(127,60)&&world.climbable(123,60),
            "Counterweight shaft has occupied retaining walls around the real ladder");
    require(!overlapsSolid(world,123.5f,60)&&!world.solid(119,85),
            "shaft interior and lower service clearance remain real voids");
    safeFloor(119.5f,88);
    require(!world.solid(104,21)&&world.solid(104,25),
            "upper machine bus inspection window is actual empty occupancy");
    safeFloor(104.5f,40);
    generate(6);
    require(world.solid(156,74)&&world.solid(165,69)&&!world.solid(156,80),
            "first causeway underside arch keeps a traversable lower passage");
    require(world.solid(331,74)&&!world.solid(333,80),"second causeway arch has a distinct empty lower route");
    safeFloor(156.5f,84);safeFloor(333.5f,84);
    require(!world.solid(142,65)&&!world.solid(313,55),
            "authored arches do not fill either principal fall corridor");
    generate(7);
    require(world.solid(164,31)&&world.solid(389,27),
            "both mezzanines have real visible roofs with distinct heights");
    safeFloor(164.5f,46);safeFloor(389.5f,38);
    const auto& layout=expeditionLayout(7);
    for(unsigned i=0;i<layout.mechanismCount;++i) {
        const auto& gate=layout.mechanisms[i];
        require(world.material(gate.gateX,gate.gateY)==8&&world.solid(gate.gateX,gate.gateY-1),
                "closed circuit gate meets an occupied lintel");
        require(world.solid(gate.gateX,gate.gateY+gate.gateHeight),
                "circuit gate stops precisely at actual floor support");
        world.rectangle(gate.gateX,gate.gateY,gate.gateX+gate.gateWidth,
                        gate.gateY+gate.gateHeight,0);
        require(world.solid(gate.gateX,gate.gateY-1)&&
                world.solid(gate.gateX,gate.gateY+gate.gateHeight),
                "opening only gate cells preserves the lintel and floor");
        safeFloor(float(gate.gateX)+.5f,80);
    }
    require(world.solid(490,61)&&!world.solid(490,66),
            "final mineral crown is real occupied geometry above the core route");
    safeFloor(490.5f,70);
}
void ladderAndPhysicsWitnesses() {
    World w; w.configure(512,96);w.rectangle(0,80,512,96,1);w.rectangle(18,40,44,42,6);w.rectangle(24,38,27,80,9);
    Body body;body.x=25.5f;body.y=80;body.grounded=true;
    Input climb;climb.pressed=Action;climb.x=1;
    require(!physicsTick(w,body,climb).invalid&&body.climbing,"ordinary Action latches ladder climb");
    const float start=body.y;
    for(int i=0;i<100;++i){physicsTick(w,body,{});require(!overlapsSolid(w,body.x,body.y),"ladder carry never enters solid cells");}
    require(body.y<start-9.8f&&body.climbing,"ladder advances from velocity at fixed rate without teleport");
    Input down;down.y=-1;physicsTick(w,body,down);
    for(int i=0;i<160;++i)physicsTick(w,body,{});
    require(body.y==80&&body.grounded&&!body.climbing,"down reverses ladder to supported lower landing");
    Input up;up.y=1;up.x=1;
    for(int i=0;i<500;++i)physicsTick(w,body,up);
    require(body.x>29&&body.grounded&&body.y==40,"keyboard up climbs and horizontal input leaves upper deck");
    w.rectangle(24,36,27,39,1);body={};body.x=25.5f;body.y=80;body.grounded=true;
    bool collision=false;
    for(int i=0;i<600;++i){const auto r=physicsTick(w,body,up);collision|=r.ceiling;require(!overlapsSolid(w,body.x,body.y),"roofed ladder cannot tunnel through occupied ceiling");}
    require(collision,"ladder witness encounters real ceiling");
    w.clear();w.rectangle(0,80,512,96,1);w.rectangle(200,0,201,80,1);
    body={};body.x=198;body.y=80;body.grounded=true;body.vx=1.0e30f;
    Input right;right.x=1;
    for(int i=0;i<60;++i){const auto r=physicsTick(w,body,right);require(r.substeps<=8&&!overlapsSolid(w,body.x,body.y),"extreme initial speed is bounded before conservative sweep");}
    require(body.x<200,"thin real wall contains bounded high-speed body");
    body.x=std::numeric_limits<float>::quiet_NaN();require(physicsTick(w,body,{}).invalid,"invalid pose rejected before float-to-int conversion");
    body.x=1.0e30f;require(physicsTick(w,body,{}).invalid,"overflow-scale pose rejected before indexing");
    body={};body.x=50;body.y=80;body.grounded=true;body.vx=std::numeric_limits<float>::infinity();
    require(physicsTick(w,body,{}).invalid&&std::isfinite(body.vx),"non-finite speed cancels safely");
}
void rowWitnesses(Sideworld& game) {
    const auto state=game.stateHash();Frame reference,balanced;
    render(game,reference,Quality::Reference,false,.37f);render(game,balanced,Quality::Balanced,false,.37f);
    require(reference==balanced,"fractional reference and culled balanced pixels are exact");
    require(state==game.stateHash(),"presentation and quality never change game authority");
    std::array<uint16_t,Width> a{},b{};
    for(int y=0;y<Height;y+=7){
        game.renderRow(y,0,Width,a.data());
        for(int x=0;x<Width;){const int n=std::min(Width-x,1+(x*17+y*11)%49);game.renderRow(y,x,n,b.data()+x);x+=n;}
        require(a==b,"new fractional rendering keeps arbitrary split spans exact");
    }
    std::array<uint16_t,Width+2> guarded;guarded.fill(0xa55a);game.renderRow(63,0,Width,guarded.data()+1);
    require(guarded.front()==0xa55a&&guarded.back()==0xa55a,"new render row guard words preserved");
    guarded.fill(0xa55a);game.renderRow(-1,0,320,guarded.data());game.renderRow(240,0,320,guarded.data());
    game.renderRow(0,-1,20,guarded.data());game.renderRow(0,319,2,guarded.data());game.renderRow(0,0,321,guarded.data());
    game.renderRow(0,std::numeric_limits<int>::max(),std::numeric_limits<int>::max(),guarded.data());
    require(std::all_of(guarded.begin(),guarded.end(),[](uint16_t p){return p==0xa55a;}),"invalid spans never write");
}
void coverageBoundaryWitnesses(const std::filesystem::path& output) {
    Sideworld game; InputRouter router;
    auto walkTo = [&game,&router](uint8_t scene,float target) {
        game.reset(scene,expedition_fixtures::Seed);router = {};router.mode(Mode::Sideworld);
        router.key(Key::Right,true);
        for (unsigned tick=0;tick<6000&&game.body().x<target;++tick)game.tick(router.consume());
        router.key(Key::Right,false);
    };
    walkTo(3,231);
    require(game.body().x>229&&game.body().x<230&&game.switchMask()==0,"unoperated new circuit gate physically blocks ordinary walking");
    rowWitnesses(game);capture(game,output/"coverage-closed-gate.ppm",false);
    walkTo(4,114);
    require(game.wading()&&game.body().y==86,"ordinary input reaches actual passable-water pixels");
    rowWitnesses(game);capture(game,output/"coverage-water.ppm",false);
    walkTo(4,147.2f);
    router.key(Key::Action,true);game.tick(router.consume());router.key(Key::Action,false);
    for (unsigned tick=0;tick<100;++tick)game.tick(router.consume());
    require(game.climbing()&&game.body().y<78&&game.body().y>60,"ordinary action reaches interior of real ladder");
    rowWitnesses(game);capture(game,output/"coverage-ladder-interior.ppm",false);
    walkTo(6,144);
    require(game.body().y>60&&game.body().y<84,"ordinary missed jump enters real causeway void");
    rowWitnesses(game);capture(game,output/"coverage-causeway-void.ppm",false);
}
void applyKeys(InputRouter& router,const Input& input){
    router.key(Key::Left,input.x<-.5f);router.key(Key::Right,input.x>.5f);
    router.key(Key::Up,input.y>.5f);router.key(Key::Down,input.y<-.5f);
    router.key(Key::Action,((input.held|input.pressed)&Action)!=0);
    router.key(Key::Alternate,((input.held|input.pressed)&Alternate)!=0);
    router.key(Key::Brake,(input.held&Brake)!=0);
}
struct TouchPilot {
    int direction=0,px=280;
    unsigned tick=0;
    std::ofstream* events=nullptr;
    void pointer(InputRouter& router,bool down,int x,int y) {
        router.pointer(down,x,y);
        if(events)*events<<tick<<",pointer,"<<down<<','<<x<<','<<y<<",1\n";
    }
    void apply(InputRouter& router,const Input& input){
        const int wanted=input.x>.5f?1:input.x<-.5f?-1:0;
        if(direction!=wanted){if(direction)pointer(router,false,px,228);direction=wanted;if(direction){px=direction>0?280:40;pointer(router,true,px,228);}}
        if(direction){pointer(router,true,px,228);if(input.pressed&Action)pointer(router,true,px,208);}
        else if(input.pressed&Action){pointer(router,true,120,228);pointer(router,false,120,228);}
        // The event stream has exactly one fixed-step boundary after all pointer
        // events for this tick. Consumers must not advance after each event.
        if(events)*events<<tick<<",advance,,,,\n";
    }
};
struct RouteResult{unsigned scene,ticks,discoveries,switches,recoveries;float highest,lowest;uint32_t state;uint64_t frame;};
RouteResult play(uint8_t scene,bool exploration,bool highRoad,const std::filesystem::path& output,bool record){
    const std::string name="scene-"+std::to_string(scene)+(highRoad?"-high-road":exploration?"-exploration":"");
    Sideworld direct,keyGame,touchGame;direct.reset(scene,expedition_fixtures::Seed);keyGame.reset(scene,expedition_fixtures::Seed);touchGame.reset(scene,expedition_fixtures::Seed);
    // All compared models use the same camera setting. A rejected local capture
    // harness changed only direct's calm setting and correctly failed parity.
    direct.prepare(1,{Quality::Balanced,false,true});
    keyGame.prepare(1,{Quality::Balanced,false,true});
    touchGame.prepare(1,{Quality::Balanced,false,true});
    InputRouter keys,touch;keys.mode(Mode::Sideworld);touch.mode(Mode::Sideworld);TouchPilot pointer;
    expedition_fixtures::Pilot pilot;pilot.reset(scene,exploration,highRoad);
    std::ofstream trace,pointerTrace;
    if(record){
        trace.open(output/(name+"-keys.csv"));trace<<"tick,x,y,held,pressed,player_x,player_y,collected,complete\n";
        pointerTrace.open(output/(name+"-pointer.csv"));pointerTrace<<"tick,kind,down,x,y,valid\n";
        pointer.events=&pointerTrace;
        capture(direct,output/(name+"-opening.ppm"),false);
    }
    float highest=direct.body().y,lowest=highest;unsigned shot=0,movie=0;bool climbed=false,shaftCaptured=false;unsigned backward=0;
    std::array<bool,3> landmarkCaptured{};
    for(unsigned tick=0;tick<15000&&!direct.status().complete;++tick){
        const unsigned oldStep=pilot.current;const Input input=pilot.next(direct.status());
        applyKeys(keys,input);pointer.tick=tick;pointer.apply(touch,input);
        direct.tick(input);keyGame.tick(keys.consume());touchGame.tick(touch.consume());
        require(direct.stateHash()==keyGame.stateHash(),"ordinary binary key router matches route authority exactly");
        if(direct.stateHash()!=touchGame.stateHash())std::cerr<<name<<" touch divergence t="<<tick<<" direct="<<direct.body().x<<','<<direct.body().y<<" touch="<<touchGame.body().x<<','<<touchGame.body().y<<'\n';
        require(direct.stateHash()==touchGame.stateHash(),"one held contact with rearmed swipes matches route authority exactly");
        require(!overlapsSolid(direct.world(),direct.body().x,direct.body().y),"entire ordinary-input journey respects occupancy");
        require(!overlapsSolid(direct.world(),direct.checkpointX(),direct.checkpointY())&&overlapsSolid(direct.world(),direct.checkpointX(),direct.checkpointY()+.04f),"every reached checkpoint remains physically safe");
        highest=std::min(highest,direct.body().y);lowest=std::max(lowest,direct.body().y);climbed|=direct.climbing();backward+=input.x<0;
        const Status status=direct.status();
        if(record){
            trace<<tick<<','<<input.x<<','<<input.y<<','<<input.held<<','<<input.pressed<<','<<std::setprecision(9)<<status.x<<','<<status.y<<','<<status.collected<<','<<status.complete<<'\n';
            if(pilot.current!=oldStep){rowWitnesses(direct);capture(direct,output/(name+"-step-"+std::to_string(shot++)+".ppm"),false);}
            if(scene==5&&!exploration&&!highRoad&&!shaftCaptured&&direct.climbing()&&direct.body().y<52) {
                capture(direct,output/"scene-5-shaft.ppm",false);shaftCaptured=true;
            }
            if(!exploration&&!highRoad) {
                const std::array<float,3> landmarkX = scene==3 ? std::array<float,3>{104,288,402} :
                    scene==4 ? std::array<float,3>{94,114,382} :
                    scene==5 ? std::array<float,3>{55,181,310} :
                    scene==6 ? std::array<float,3>{160,333,399} :
                               std::array<float,3>{70,278,483};
                for(unsigned landmark=0;landmark<landmarkX.size();++landmark)
                    if(!landmarkCaptured[landmark]&&direct.body().x>=landmarkX[landmark]) {
                        rowWitnesses(direct);
                        capture(direct,output/(name+"-landmark-"+std::to_string(landmark)+".ppm"),false);
                        landmarkCaptured[landmark]=true;
                    }
            }
            // Actual RGB565 rows captured every two fixed 60 Hz ticks: 30 fps.
            const bool segment=scene==3?(tick>=1450&&tick<=1900):scene==7?(tick>=1140&&tick<=1710):false;
            if(!exploration&&!highRoad&&segment&&tick%2==0){std::ostringstream f;f<<name<<"-motion-"<<std::setfill('0')<<std::setw(4)<<movie++<<".ppm";capture(direct,output/f.str(),false);}
        }
    }
    const auto status=direct.status();
    if(!status.complete)std::cerr<<name<<" incomplete x="<<status.x<<" y="<<status.y<<" step="<<unsigned(pilot.current)<<" nodes="<<unsigned(direct.relayMask())<<" switches="<<unsigned(direct.switchMask())<<'\n';
    require(status.complete&&status.collected==status.total&&direct.recoveries()==0,"all authored objectives and exit complete without recovery or state editing");
    require(highRoad||climbed,"mandatory route uses real vertical ladder traversal");
    require(highRoad||lowest-highest>25,"new course traverses substantial vertical geometry");
    if(exploration&&scene!=6){require(backward>50,"optional archive route uses real backtracking");require(direct.discoveries()==expeditionLayout(scene).archiveCount,"exploration route reaches every authored archive");}
    if(scene==6&&!highRoad)require(direct.discoveries()==3,"complete lower causeway route collects all three archives");
    rowWitnesses(direct);Frame final;render(direct,final,Quality::Balanced,false);
    if(record)writeFrame(final,output/(name+"-final.ppm"));
    const uint8_t switches=direct.switchMask(),archives=direct.discoveryMask();Input recover;recover.pressed=Alternate;direct.tick(recover);
    require(direct.recoveries()==1&&direct.switchMask()==switches&&direct.discoveryMask()==archives,"manual recovery preserves circuit and archive progress");
    require(!overlapsSolid(direct.world(),direct.body().x,direct.body().y)&&direct.body().grounded,"recovery lands at validated checkpoint");
    return {scene,status.ticks,keyGame.discoveries(),keyGame.switchMask(),keyGame.recoveries(),highest,lowest,keyGame.stateHash(),hash(final)};
}
void lifetimeAndConcurrency(){
    Sideworld a,b;a.reset(7,77);b.reset(7,77);const auto before=allocationCount.load();
    uint16_t row[Width];
    for(int tick=0;tick<18000;++tick){
        Input i;i.x=float((tick/311)%3-1);if(tick%97==0)i.pressed=Action;if(tick%1301==0)i.pressed=Alternate;
        a.tick(i);b.tick(i);if(tick%7==0){a.prepare(.3f,{});a.renderRow(tick%Height,0,Width,row);}if(tick%11==0)b.prepare(.8f,{});
        if(tick%3000==0){a.reset(uint8_t(3+tick/3000%5),uint32_t(tick));b.reset(uint8_t(3+tick/3000%5),uint32_t(tick));}
        require(a.stateHash()==b.stateHash(),"long traversal independent of presentation cadence");require(!overlapsSolid(a.world(),a.body().x,a.body().y),"adversarial traversal stays outside solids");
    }
    for(int scene=3;scene<8;++scene){a.reset(uint8_t(scene),91);a.prepare(.7f,{});for(int y=0;y<Height;++y)a.renderRow(y,0,Width,row);}
    require(allocationCount.load()==before,"zero allocations across reset tick prepare row in all new scenes");
    Frame reference,parallel;render(a,reference,Quality::Balanced,false,.63f);const auto state=a.stateHash();const auto work=a.counters();
    std::thread first([&]{for(int y=0;y<Height;y+=2)a.renderRow(y,0,Width,parallel.data()+y*Width);});
    std::thread second([&]{for(int y=1;y<Height;y+=2)a.renderRow(y,0,Width,parallel.data()+y*Width);});first.join();second.join();
    require(reference==parallel,"actual joined native threads reproduce sequential rows exactly");
    const auto after=a.counters();require(std::memcmp(&work,&after,sizeof(work))==0&&a.stateHash()==state,"concurrent readers preserve frozen phase and counters");
    a.reset(3,77);Input right;right.x=1;for(int t=0;t<1510;++t)a.tick(right);
    a.cancelInput();require(!a.climbing()&&a.body().vx==0&&a.body().jumpBuffer==0,"focus/menu cancellation clears persistent ladder drive and buffered jump");
}
void slowMotion(const std::filesystem::path& output){
    Sideworld game;game.reset(3,expedition_fixtures::Seed);Input right;right.x=1;
    for(int i=0;i<1500&&game.body().x<90;++i)game.tick(right);
    for(int i=0;i<180;++i)game.tick({});
    Frame previous,current;render(game,previous,Quality::Balanced,false);const auto stationary=hash(previous);
    for(int i=0;i<120;++i)game.tick({});
    render(game,current,Quality::Balanced,false);
    require(hash(current)==stationary,"new stationary view has no time-noise flicker");
    std::ofstream trace(output/"slow-camera.csv");trace<<"tick,player_x,camera_x,interpolated_x,delta_camera,changed_pixels,pixel_hash\n";
    Input slow;slow.x=1;slow.held=Brake;unsigned freeze=0,longestFreeze=0;
    for(int tick=0;tick<300;++tick){
        game.prepare(1,{Quality::Balanced,false,true});const float before=game.view().x;game.tick(slow);game.prepare(1,{Quality::Balanced,false,true});const float after=game.view().x;
        game.prepare(.5f,{Quality::Balanced,false,true});const float half=game.view().x;
        require(half>=before-.0001f&&half<=after+.0001f,"subpixel camera interpolates adjacent authority poses");require(after-before>=0&&after-before<.08f,"precision-walk acceleration and camera advance remain below one pixel");
        render(game,current,Quality::Balanced,false,.5f);unsigned changed=0;for(unsigned i=0;i<current.size();++i)changed+=current[i]!=previous[i];
        freeze=changed?0:freeze+1;longestFreeze=std::max(longestFreeze,freeze);previous=current;
        trace<<tick<<','<<std::setprecision(9)<<game.body().x<<','<<after<<','<<half<<','<<after-before<<','<<changed<<','<<hash(current)<<'\n';
        if(tick%2==0){std::ostringstream name;name<<"slow-motion-"<<std::setfill('0')<<std::setw(4)<<tick/2<<".ppm";writeFrame(current,output/name.str());}
        if(tick%50==0)rowWitnesses(game);
    }
    require(longestFreeze<3,"slow motion has no repeated multi-frame frozen image plateaus");
}
void benchmark(const std::filesystem::path& output){
    std::ofstream raw(output/"benchmark-raw.csv");raw<<"scene,sample,order,quality,prepare_us,raster_us,total_us,frame_hash,terrain_query_bound,mode_bytes\n";
    Frame frame;volatile uint64_t sink=0;
    for(uint8_t scene=3;scene<8;++scene){
        Sideworld game;game.reset(scene,expedition_fixtures::Seed);expedition_fixtures::Pilot pilot;pilot.reset(scene);
        for(int t=0;t<1550;++t)game.tick(pilot.next(game.status()));
        for(int warm=0;warm<8;++warm)render(game,frame,Quality(warm%2),false,.37f);
        for(int sample=0;sample<64;++sample){
            // ABBA preserves matched scene/quality and retains all raw tails.
            const int quality=(sample%4==0||sample%4==3)?0:1;
            const auto start=std::chrono::steady_clock::now();game.prepare(.37f,{Quality(quality),false,true});const auto prepared=std::chrono::steady_clock::now();
            for(int y=0;y<Height;++y)game.renderRow(y,0,Width,frame.data()+y*Width);
            const auto done=std::chrono::steady_clock::now();
            const auto h=hash(frame);sink^=h;const double prep=std::chrono::duration<double,std::micro>(prepared-start).count(),raster=std::chrono::duration<double,std::micro>(done-prepared).count();
            raw<<int(scene)<<','<<sample<<','<<sample%4<<','<<quality<<','<<prep<<','<<raster<<','<<prep+raster<<','<<h<<','<<game.counters().terrainSamples<<','<<sizeof(Sideworld)<<'\n';
        }
    }
    (void)sink;
}
} // namespace
int main(int argc,char** argv){
    const std::filesystem::path output=argc>1?argv[1]:"/tmp/sideworld-expeditions";std::filesystem::create_directories(output);
    const bool quick=argc>2&&std::string(argv[2])=="--quick";
    if(argc>2&&std::string(argv[2])=="--benchmark-only"){benchmark(output);return 0;}
    geometryWitnesses(output);compositionWitnesses();ladderAndPhysicsWitnesses();lifetimeAndConcurrency();
    coverageBoundaryWitnesses(output);
    std::ofstream summary(output/"qualification.json");summary<<"{\n\"status\":\"PASS\",\"world_arena_bytes\":"<<World::StorageBytes<<",\"world_object_bytes\":"<<sizeof(World)<<",\"mode_bytes\":"<<sizeof(Sideworld)<<",\"physical_acceptance\":\"NOT RUN\",\"routes\":[\n";
    bool first=true;
    for(uint8_t scene=3;scene<8;++scene)for(int variant=0;variant<(scene==6?3:2);++variant){
        const auto result=play(scene,variant==1,variant==2,output,!quick);
        if(!first)summary<<",\n";
        first=false;
        summary<<"{\"scene\":"<<result.scene<<",\"variant\":\""<<(variant==2?"high-road":variant==1?"exploration":"mandatory")<<"\",\"ticks\":"<<result.ticks<<",\"archives\":"<<result.discoveries<<",\"switch_mask\":"<<result.switches<<",\"recoveries\":"<<result.recoveries<<",\"highest_feet_y\":"<<result.highest<<",\"lowest_feet_y\":"<<result.lowest<<",\"state_hash\":"<<result.state<<",\"frame_hash\":"<<result.frame<<"}";
    }
    if(!quick){slowMotion(output);benchmark(output);}
    summary<<"\n],\"checks\":"<<checks<<",\"controller_routes\":\"direct + actual InputRouter keys + one-contact footer/swipe, exact authoritative parity\"}\n";
    std::cout<<"PASS "<<checks<<" checks; 11 route variants, keyboard and single-contact parity, "<<sizeof(Sideworld)<<" bytes mode; physical NOT RUN\n";
}
