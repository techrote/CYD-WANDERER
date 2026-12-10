#include "aviator.hpp"
#include "stripe_band.hpp"
#include "../vendor/visions/include/visions/compute.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// Owner-directed native VISI0NS lineage: column horizon occlusion, indexed
// imagery, packed height/material world and streamed RGB565 rows. Exact donor
// identities and the 010 inverse-camera-pitch reference are in NOTICE.md.
namespace tangents { namespace aviator {
namespace {
constexpr int Q = 65536;
constexpr int Q8 = 256;
constexpr int MaxPitch = 2549; // 14 degrees in a 65536-unit turn.
constexpr unsigned DefaultSeed = 0x41564941u;
constexpr uint8_t AllGates = (1u << Aviator::GateCount) - 1u;
constexpr int DepthMax = 96 * Q8;

uint32_t mix(uint32_t value) {
    value ^= value >> 16; value *= 0x7feb352du;
    value ^= value >> 15; value *= 0x846ca68bu;
    return value ^ (value >> 16);
}
int absInt(int value) { return value < 0 ? -value : value; }
int approach(int value, int target, int step) {
    return value < target ? std::min(value + step, target) : std::max(value - step, target);
}
int inputQ(float value) {
    if (!std::isfinite(value)) return 0;
    return int(clamp(value, -1.0f, 1.0f) * 256.0f);
}

// Bhaskara's bounded rational sine approximation. Turn arithmetic and all
// simulation state are integer; this needs no dynamic or runtime LUT setup.
int sine(uint16_t angle) {
    const bool negative = angle >= 32768u;
    const int phase = negative ? int(angle) - 32768 : int(angle);
    const int64_t product = int64_t(phase) * (32768 - phase);
    const int64_t denominator = 5ll * 32768 * 32768 - 4ll * product;
    const int result = int((16ll * product * 32768) / denominator);
    return negative ? -result : result;
}
int cosine(uint16_t angle) { return sine(uint16_t(angle + 16384u)); }
int interpolated(int a, int b, int alpha) {
    return a + int(int64_t(b - a) * alpha / Q);
}
int floorCell(int32_t coordinate) {
    return coordinate >= 0 ? coordinate / Q : -int((-int64_t(coordinate) + Q - 1) / Q);
}
int roundProjection(int numerator, int denominator) {
    return denominator > 0 ? numerator / denominator : 0;
}
uint64_t hashWord(uint64_t hash, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) {
        hash ^= (value >> (i * 8)) & 255u; hash *= 1099511628211ull;
    }
    return hash;
}
int centerline(int scene, int z) {
    if (scene == 0) return 64 + sine(uint16_t(z * 360 - 11000)) * 14 / 32768
                                  + sine(uint16_t(z * 790)) * 5 / 32768;
    if (scene == 1) return 64 + sine(uint16_t(z * 460 + 19000)) * 24 / 32768;
    return 64 + sine(uint16_t(z * 300 + 14000)) * 18 / 32768;
}
struct Color { unsigned r, g, b; };
constexpr Color MaterialColors[Aviator::SceneCount][8] = {
    {{30,107,143},{141,83,51},{107,62,69},{72,118,105},
     {255,192,100},{180,101,66},{104,111,132},{236,153,87}},
    {{20,84,124},{55,140,151},{65,110,140},{70,164,135},
     {146,236,251},{92,167,185},{123,163,185},{199,240,202}},
    {{28,59,78},{82,79,99},{68,77,100},{74,114,108},
     {160,215,176},{136,115,101},{166,128,77},{231,185,94}},
    {{86,34,33},{74,88,105},{126,82,72},{111,81,94},
     {255,181,74},{131,61,51},{184,111,75},{255,224,155}},
    {{18,92,133},{60,163,166},{46,110,133},{97,183,145},
     {212,245,202},{127,195,190},{210,174,112},{247,233,172}},
    {{43,61,87},{166,110,79},{105,83,112},{91,133,124},
     {148,216,231},{190,140,91},{113,148,169},{239,203,149}},
    {{24,43,61},{64,88,105},{51,65,88},{81,141,133},
     {131,237,204},{149,112,78},{192,159,93},{255,216,127}},
    {{32,72,104},{94,128,149},{62,91,129},{114,163,168},
     {225,242,238},{145,165,188},{162,195,201},{255,228,193}}
};
constexpr Color FogColors[Aviator::SceneCount] = {{68,60,96},{50,98,131},{80,94,121},{133,116,147},{65,136,156},{92,96,137},{62,88,108},{99,135,166}};
constexpr Color SkyTop[Aviator::SceneCount] = {{14,19,44},{13,31,62},{20,25,44},{18,16,37},{13,45,77},{22,24,63},{12,26,43},{18,40,75}};
constexpr Color SkyHorizon[Aviator::SceneCount] = {{139,95,111},{128,180,195},{157,148,132},{198,118,100},{151,213,207},{202,153,152},{164,161,137},{206,228,226}};
Color blend(Color a, Color b, unsigned t) {
    return {(a.r * (255-t) + b.r*t)/255, (a.g*(255-t)+b.g*t)/255,
            (a.b * (255-t) + b.b*t)/255};
}
uint16_t pack(Color c) { return rgb565(c.r,c.g,c.b); }
constexpr std::array<uint32_t,193> reciprocals() {
    std::array<uint32_t,193> result{};
    for (unsigned i=1;i<result.size();++i) result[i] = (1u<<24)/(i*128u);
    return result;
}
constexpr auto DepthReciprocal = reciprocals();

// Authoring data lives in read-only program storage. Only one 128-square
// height/material arena is generated. Sector changes are deliberate transfers;
// there is no invisible wrap, streaming cache, or second resident map.
struct SectorPlan {
    int16_t startX,startZ;
    Aviator::Gate objectives[Aviator::GateCount];
    int16_t landmarkX,landmarkZ;
};
using Challenge=Aviator::Challenge;
constexpr int16_t DiscoverySites[5][2][2]={
    {{42,67},{83,17}}, {{16,57},{76,15}}, {{24,61},{72,16}},
    {{64,73},{116,52}}, {{22,50},{90,107}}
};
constexpr SectorPlan Sectors[5] = {
    {25,14, {{37,44,8,5,Challenge::Contour,25,24,0},
             {91,43,24,6,Challenge::Survey,0,0,0},
             {84,94,9,5,Challenge::Contour,100,65,0},
             {48,106,20,5,Challenge::Viewpoint,0,0,16384},
             {23,85,3,4,Challenge::Landing,0,0,0}}, 64,72},
    {18,18, {{49,30,8,5,Challenge::Contour,25,18,0},
             {91,93,32,6,Challenge::Survey,0,0,0},
             {32,97,9,5,Challenge::Contour,65,108,0},
             {88,27,24,5,Challenge::Viewpoint,0,0,32768},
             {26,72,3,4,Challenge::Landing,0,0,0}}, 65,62},
    {18,20, {{47,34,8,5,Challenge::Contour,23,24,0},
             {100,100,65,6,Challenge::Survey,0,0,0},
             {30,98,8,5,Challenge::Contour,52,74,0},
             {106,32,39,5,Challenge::Viewpoint,0,0,32768},
             {86,16,3,4,Challenge::Landing,0,0,0}}, 68,66},
    {17,25, {{100,28,8,5,Challenge::Contour,31,25,0},
             {100,103,55,6,Challenge::Survey,0,0,0},
             {31,91,9,5,Challenge::Contour,93,92,0},
             {22,56,26,5,Challenge::Viewpoint,0,0,16384},
             {91,57,3,4,Challenge::Landing,0,0,0}}, 66,63},
    {20,112, {{44,72,8,5,Challenge::Contour,26,99,0},
             {65,65,20,6,Challenge::Survey,0,0,0},
             {105,39,9,5,Challenge::Contour,93,82,0},
             {38,24,65,5,Challenge::Viewpoint,0,0,16384},
             {67,70,3,4,Challenge::Landing,0,0,0}}, 65,69}
};
// Conservative integer distance to a line segment, used for authored terrain
// corridors only. It never substitutes a second collision representation.
int segmentDistanceSquared(int x,int z,int ax,int az,int bx,int bz) {
    const int dx=bx-ax,dz=bz-az,len=dx*dx+dz*dz;
    if(!len) return (x-ax)*(x-ax)+(z-az)*(z-az);
    const int t=clamp(((x-ax)*dx+(z-az)*dz)*256/len,0,256);
    const int ex=x*256-(ax*256+dx*t),ez=z*256-(az*256+dz*t);
    return (ex*ex+ez*ez)/(256*256);
}
} // namespace

const char* Aviator::sceneName(uint8_t scene) {
    static const char* names[SceneCount] = {"AMBER RIFT AIRWAYS", "CRYSTAL TIDELANDS", "FOUNDRY SKYLINE",
        "BASALT CROWN", "LANTERN ARCHIPELAGO", "AURORA ESCARPMENT",
        "CINDER TRANSIT WORKS", "SUMMIT OF QUIET"};
    return names[scene % SceneCount];
}

const char* Aviator::sceneBrief(uint8_t scene) {
    static const char* briefs[SceneCount]={
        "Five survey volumes along the amber fault.",
        "Survey island summits above the crystal sea.",
        "Survey five heights among solid foundry towers.",
        "Trace a lava-cut ravine, inspect the caldera and land at West Camp.",
        "Skim two sea channels, observe the island crown and land at Lantern Quay.",
        "Cross the high southeast mesa, trace the west cut and land on the northern terrace.",
        "Fly the eastbound supply cut, climb the south stacks and return to Service Camp.",
        "Climb from the south pass, cross the summit, trace the east ridge and land at the high refuge."
    };
    return briefs[scene%SceneCount];
}

void Aviator::reset(uint8_t scene, uint32_t seed) {
    scene_ = scene % SceneCount;
    seed_ = seed ? seed : DefaultSeed;
    ticks_ = contactUntil_ = 0; visited_ = 0; collisions_ = 0;
    selectedSpeed_ = 6 * Q; cruise_ = true;
    traceArmed_=landed_=false;holdTicks_=discovered_=0;traceDistance_=0;
    actionMessageUntil_=0;landingRefused_=false;headingRemainder_=0;
    work_ = {}; settings_ = {};
    buildWorld(); buildPalette();
    pose_ = {};
    pose_.x = centerline(scene_,8) * Q;
    pose_.z = 8 * Q;
    pose_.altitude = (groundFootprint(pose_.x, pose_.z) + 14) * Q;
    if(scene_>=OriginalSceneCount) {
        const auto& plan=Sectors[scene_-OriginalSceneCount];
        pose_.x=plan.startX*Q;pose_.z=plan.startZ*Q;
        pose_.altitude=(groundFootprint(pose_.x,pose_.z)+10)*Q;
        // A stable departure heading points along the first visible channel.
        const auto& entry=gates_[0];
        const double angle=std::atan2(double(entry.entryX-plan.startX),double(entry.entryZ-plan.startZ));
        pose_.heading=uint16_t(int(angle*65536/6.283185307179586));
    }
    previous_ = frame_ = pose_;
    prepare(1.0f, settings_);
}

void Aviator::storeMaterial(unsigned cell, unsigned material) {
    auto& packed = materials_[cell >> 1];
    const unsigned shift = (cell & 1u) * 4u;
    packed = uint8_t((packed & ~(15u << shift)) | ((material & 15u) << shift));
}

void Aviator::buildWorld() {
    materials_.fill(0);
    if(scene_>=OriginalSceneCount) {buildExpeditionWorld();return;}
    for (int z=0;z<MapSide;++z) for(int x=0;x<MapSide;++x) {
        const uint32_t n = mix(seed_ ^ uint32_t(x*733+z*3599));
        const uint32_t broad = mix(seed_ ^ uint32_t((x/8)*1543+(z/8)*3191));
        const int lane = absInt(x-centerline(scene_,z));
        int h=0,mat=0;
        if (scene_ == 0) {
            // A branching, winding fault with terraced, physically solid walls.
            // A diagonal side ravine is lower terrain, not a painted gap.
            const int branch = absInt(x - (36 + z/3));
            const int d = std::min(lane, z>43 && z<91 ? branch+2 : 1000);
            h = 7 + int((n>>8)&1u);
            mat = d < 3 ? 0 : 1;
            if (d > 7) { h += ((d-7)/3)*5; mat=5; }
            if (d > 20) { h = 32 + int(broad%15u); mat=2; }
            if (d > 34) { h = 28 + int(broad%23u); mat=2; }
            if (d>12 && (x/3+z/5)%23==0) { h += 12; mat=4; }
            h = std::min(65,h);
        } else if (scene_ == 1) {
            // Separate islands surrounded by a real low sea heightfield.
            h=3; mat=0;
            constexpr int islands[8][4] = {{29,21,17,22},{91,31,20,30},
                {35,52,19,35},{96,65,20,38},{29,84,17,30},{86,104,22,35},
                {63,42,8,15},{61,91,9,17}};
            for (const auto& island:islands) {
                const int dx=absInt(x-island[0]), dz=absInt(z-island[1]);
                const int d=std::max(dx,dz)+std::min(dx,dz)/2;
                if(d<island[2]) {
                    const int rise=(island[2]-d)*island[3]/island[2];
                    if(rise+5>h) {h=5+(rise/3)*3; mat=rise<7?1:3;}
                    if(d<island[2]/3) { h+=8; mat=4; }
                }
            }
            if (h>9 && ((n>>16)&63u)==0u) { h+=5; mat=4; }
        } else {
            // Industrial terraces are solid from ground up. Narrow chimneys
            // and sheds share height and collision; there are no fake bridges.
            const int slope=std::max(0,lane-10);
            h=8+(slope/5)*4+((z/24)&1)*3; mat=2;
            if(lane<7) {h=8+(z/28)*2;mat=1;}
            if(lane>13 && (x%13)>2 && (x%13)<10 && (z%17)>3 && (z%17)<13) {
                h=25+int((broad>>5)%5u)*5; mat=6;
            }
            if(lane>11 && x%19<2 && z%19<2) {h=63;mat=7;}
            if(lane>30) { h=36+int(broad%21u); mat=5; }
        }
        // A visible perimeter makes the bounded world legible. The flight
        // controller stops before it; no silent coordinate wrap is used.
        if(x<3||x>124||z<3||z>124) {h=68;mat=2;}
        const unsigned index=unsigned(z*MapSide+x);
        heights_[index]=uint8_t(clamp(h,0,96));
        storeMaterial(index,unsigned(mat));
    }
    constexpr int gateZ[GateCount]={25,45,67,88,110};
    constexpr int clearance[3][GateCount]={{13,19,25,16,21},{17,28,20,34,16},{18,26,19,32,23}};
    for(unsigned i=0;i<GateCount;++i) {
        const int z=gateZ[i];
        const int x=centerline(scene_,z);
        gates_[i]={int16_t(x),int16_t(z),int16_t(terrainHeight(x,z)+clearance[scene_][i]),6};
    }
}

void Aviator::buildExpeditionWorld() {
    const unsigned sector=scene_-OriginalSceneCount;
    const auto& plan=Sectors[sector];
    const int base=sector==1?3:sector==2?12:sector==4?18:8;
    for(int z=0;z<MapSide;++z) for(int x=0;x<MapSide;++x) {
        const uint32_t noise=mix(seed_^uint32_t(x*733+z*3599));
        const uint32_t broad=mix(seed_^uint32_t((x/7)*1543+(z/7)*3191));
        int h=base,mat=1;
        const int dx=x-plan.landmarkX,dz=z-plan.landmarkZ;
        const int oct=std::max(absInt(dx),absInt(dz))+std::min(absInt(dx),absInt(dz))/2;
        if(sector==0) {
            // Two stepped volcanic crowns enclose a real branching low ravine.
            const int crater=absInt(oct-19);
            h=base+std::max(0,37-crater*3);
            if(oct<11) {h=5+oct;mat=0;}
            else {h+=((x/9+z/11)&1)*4;mat=crater<6?5:2;}
            const int north=std::max(absInt(x-90),absInt(z-20));
            if(north<19) {h=std::max(h,15+(19-north)*3);mat=5;}
            if(h>42) mat=7;
        } else if(sector==1) {
            // Open sea is actual low terrain; eight separate raised islands.
            h=3;mat=0;
            constexpr int islands[][4]={{65,61,23,65},{21,58,14,27},
                {91,18,18,38},{109,96,13,31},{47,110,15,29},
                {45,49,11,22},{88,76,11,28},{21,91,12,14}};
            for(const auto& island:islands) {
                const int ix=absInt(x-island[0]),iz=absInt(z-island[1]);
                const int d=std::max(ix,iz)+std::min(ix,iz)/2;
                const int rise=d<island[2]?(island[2]-d)*island[3]/island[2]:0;
                if(rise+3>h) {h=3+(rise/3)*3;mat=rise<9?1:3;}
            }
            if(h>48) mat=4;
        } else if(sector==2) {
            // Long rectangular mesas, mineral scarps and two narrow floor cuts.
            const int ridge=absInt(x-(63+sine(uint16_t(z*455))*9/32768));
            h=base+(std::max(0,34-ridge)/5)*8;
            h+=((z/17)&1)*4;
            mat=h>39?5:2;
            if(oct<13) {h=70-(oct/4)*6;mat=4;}
            if(x<35&&z>55&&z<112) {h=26;mat=6;}
            if((x/8+z/9)%11==0&&ridge>20) {h+=12;mat=7;}
        } else if(sector==3) {
            // A legible grid of solid warehouses, stepped substations and
            // chimneys. Every roof is solid down to the terrain floor.
            h=base;mat=1;
            const int cellX=x%21,cellZ=z%25;
            if(cellX>3&&cellX<17&&cellZ>4&&cellZ<20) {
                h=24+int((broad>>6)%6u)*5;mat=6;
                if(cellX>7&&cellX<13&&cellZ>9&&cellZ<16) {h+=10;mat=7;}
            }
            if(x>40&&x<65&&z>113) {h=54+((x/4)&3)*8;mat=5;}
            if(x>52&&x<76&&z>55&&z<79) {h=49+((z/5)&1)*7;mat=3;}
        } else {
            // A high stepped massif, not a height-painted illustration.
            h=base+std::max(0,72-oct*2);
            h=(h/3)*3;
            const int spur=absInt(x-(66+(z-65)/2));
            if(spur<9&&z>24&&z<99) h=std::max(h,52-spur*2);
            mat=h>55?4:h>35?6:2;
            if(h<34) h+=int((noise>>11)&1u);
        }
        // Authored route cuts have real depth. Main transit lanes give both
        // approaches between the challenges and optional high ridge alternatives.
        int nearest=100000;
        int ax=plan.startX,az=plan.startZ;
        for(const auto& objective:plan.objectives) {
            if(objective.kind==Challenge::Contour) {
                if(sector!=4||ax==plan.startX)
                    nearest=std::min(nearest,segmentDistanceSquared(x,z,ax,az,objective.entryX,objective.entryZ));
                ax=objective.entryX;az=objective.entryZ;
                nearest=std::min(nearest,segmentDistanceSquared(x,z,ax,az,objective.x,objective.z));
            } else if(sector!=4) {
                nearest=std::min(nearest,segmentDistanceSquared(x,z,ax,az,objective.x,objective.z));
            }
            ax=objective.x;az=objective.z;
        }
        if(nearest<49) {h=base;mat=sector==1?0:sector==3?1:sector==4?3:1;}
        else if(nearest<144) {
            const int cap=base+(int(std::sqrt(double(nearest)))-6)*5;
            h=std::min(h,cap);
        }
        // Broad, visible landing island/platform, built into the authoritative
        // map. Its level footprint is large enough for the conservative craft.
        const auto& pad=plan.objectives[GateCount-1];
        const int pd=std::max(absInt(x-pad.x),absInt(z-pad.z));
        const int padHeight=sector==4?78:sector==2?30:sector==1?6:base;
        if(pd<=6) {h=padHeight;mat=pd==6?7:6;}
        if(pd<=3) {h=padHeight;mat=(x==pad.x||z==pad.z)?4:6;}
        if(x<3||x>124||z<3||z>124) {
            h=sector==4?96:76;mat=2;
            if(sector==0) {
                // Basalt's former flat height-76 perimeter projected as a
                // featureless curtain from its survey altitude. This authored
                // stepped outer rim restores real skyline relief. All cells
                // in the craft's conservative footprint domain stay untouched;
                // sector transfers and the 4..123 coordinate limit are explicit.
                const int profile=32+sine(uint16_t(x*271+z*419+3400))*7/32768+
                    sine(uint16_t(x*977-z*353))*4/32768;
                h=clamp(profile,24,42)&~1;
                mat=h>=36?5:2;
            }
        }
        const unsigned index=unsigned(z*MapSide+x);
        heights_[index]=uint8_t(clamp(h,0,96));storeMaterial(index,unsigned(mat));
    }
    // Optional archaeology is represented by visible, collision-authoritative
    // three-cell signal spires off the required routes. The checkerboard foot
    // and gold cap can be approached from above; no invisible trigger is the
    // only indication that something is there.
    for(unsigned beacon=0;beacon<DiscoveryCount;++beacon) {
        const int cx=DiscoverySites[sector][beacon][0],cz=DiscoverySites[sector][beacon][1];
        int floor=0;
        for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx)
            floor=std::max(floor,terrainHeight(cx+dx,cz+dz));
        floor=std::min(floor,88);
        for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx) {
            const unsigned index=unsigned((cz+dz)*MapSide+cx+dx);
            const bool core=dx==0&&dz==0;
            heights_[index]=uint8_t(floor+(core?8:2));
            storeMaterial(index,core?4:7);
        }
    }
    for(unsigned i=0;i<GateCount;++i) {
        gates_[i]=plan.objectives[i];
        gates_[i].altitude=int16_t(terrainHeight(gates_[i].x,gates_[i].z)+gates_[i].altitude);
        if(gates_[i].kind==Challenge::Contour) {
            const int dx=gates_[i].x-gates_[i].entryX,dz=gates_[i].z-gates_[i].entryZ;
            gates_[i].lengthQ8=uint16_t(std::sqrt(double(dx*dx+dz*dz))*256);
        }
        if(gates_[i].kind==Challenge::Viewpoint) {
            const double angle=std::atan2(double(plan.landmarkX-gates_[i].x),double(plan.landmarkZ-gates_[i].z));
            gates_[i].heading=uint16_t(int(angle*65536/6.283185307179586));
        }
    }
}

Aviator::Gate Aviator::discovery(unsigned index) const {
    if(scene_<OriginalSceneCount) return {};
    const int x=DiscoverySites[scene_-OriginalSceneCount][index%DiscoveryCount][0];
    const int z=DiscoverySites[scene_-OriginalSceneCount][index%DiscoveryCount][1];
    return {int16_t(x),int16_t(z),int16_t(terrainHeight(x,z)+13),6};
}

Aviator::Gate Aviator::displayGate(unsigned index) const {
    Gate g=gates_[index%GateCount];
    if(scene_>=OriginalSceneCount&&g.kind==Challenge::Contour&&!traceArmed_) {
        g.x=g.entryX;g.z=g.entryZ;g.altitude=int16_t(terrainHeight(g.x,g.z)+8);
    }
    return g;
}

Aviator::Guidance Aviator::guidance() const {
    const Gate g=displayGate(nextGate());
    Guidance result;
    result.x=float(g.x);result.z=float(g.z);result.altitude=float(g.altitude);
    result.heading=float(g.heading)*6.283185307179586f/65536;
    result.kind=g.kind;result.holdTicks=holdTicks_;
    result.requiredTicks=g.kind==Challenge::Viewpoint?90:g.kind==Challenge::Landing?45:g.kind==Challenge::Contour?120:0;
    result.entry=g.kind==Challenge::Contour&&!traceArmed_;
    result.ready=g.kind==Challenge::Landing&&holdTicks_>=45;
    return result;
}

bool Aviator::landingFootprint(int32_t x,int32_t z) const {
    if(scene_<OriginalSceneCount) return false;
    const auto& pad=gates_[GateCount-1];
    const int64_t dx=(int64_t(x)-pad.x*Q)/256,dz=(int64_t(z)-pad.z*Q)/256;
    return dx*dx+dz*dz<=int64_t(3*256)*int64_t(3*256);
}

void Aviator::updateChallenges(const Input& input) {
    if(scene_<OriginalSceneCount) return;
    for(unsigned i=0;i<DiscoveryCount;++i) {
        const auto d=discovery(i);
        const int64_t dx=(int64_t(pose_.x)-d.x*Q)/256,dz=(int64_t(pose_.z)-d.z*Q)/256;
        const int64_t dy=(int64_t(pose_.altitude)-d.altitude*Q)/256;
        if(dx*dx+dz*dz+dy*dy<=int64_t(d.radius*256)*int64_t(d.radius*256)) discovered_|=uint16_t(1u<<i);
    }
    if(visited_==AllGates) return;
    const unsigned current=nextGate();const Gate& g=gates_[current];
    const int64_t dx=(int64_t(pose_.x)-g.x*Q)/256,dz=(int64_t(pose_.z)-g.z*Q)/256;
    const int64_t dy=(int64_t(pose_.altitude)-g.altitude*Q)/256;
    bool achieved=false;
    const int clearance=pose_.altitude-groundFootprint(pose_.x,pose_.z)*Q;
    if(g.kind==Challenge::Survey) {
        achieved=dx*dx+dz*dz+dy*dy<=int64_t(g.radius*256)*int64_t(g.radius*256);
    } else if(g.kind==Challenge::Contour) {
        const int64_t ex=(int64_t(pose_.x)-g.entryX*Q)/256;
        const int64_t ez=(int64_t(pose_.z)-g.entryZ*Q)/256;
        const int sx=g.x-g.entryX,sz=g.z-g.entryZ,length2=sx*sx+sz*sz;
        const int64_t dot=ex*sx+ez*sz,cross=ex*sz-ez*sx;
        const bool clearanceValid=clearance>=5*Q&&clearance<=13*Q;
        if(!traceArmed_) {
            if(ex*ex+ez*ez<=int64_t(4*256)*int64_t(4*256)&&clearanceValid) {
                traceArmed_=true;holdTicks_=0;traceDistance_=0;
            }
        } else {
            const bool corridor=cross*cross<=int64_t(5*256)*int64_t(5*256)*length2&&
                dot>=-int64_t(4*g.lengthQ8)&&dot<=int64_t(length2)*256+4*g.lengthQ8;
            if(!clearanceValid||!corridor) {traceArmed_=false;holdTicks_=0;traceDistance_=0;}
            else {
                if(holdTicks_<65535) ++holdTicks_;
                // Horizontal traveled distance is bounded by speed/60. This is
                // real movement, never elapsed time masquerading as route length.
                // Evidence needs at most one segment's traveled distance.
                // Saturation keeps indefinite in-corridor circling bounded.
                traceDistance_=std::min(traceDistance_+uint32_t(pose_.speed/60),uint32_t(g.lengthQ8)*256u);
                const int segmentLength=int(g.lengthQ8)*256;
                achieved=dot>=int64_t(length2)*256*92/100&&holdTicks_>=120&&traceDistance_>=uint32_t(segmentLength*4/5);
            }
        }
    } else if(g.kind==Challenge::Viewpoint) {
        const int angle=absInt(int(int16_t(uint16_t(pose_.heading-g.heading))));
        const bool inside=dx*dx+dz*dz+dy*dy<=int64_t(g.radius*256)*int64_t(g.radius*256);
        const bool settled=pose_.speed<Q/2&&absInt(pose_.vertical)<Q/2&&angle<4551;
        if(inside&&settled) {if(holdTicks_<90) ++holdTicks_;}else holdTicks_=0;
        achieved=holdTicks_>=90;
    } else {
        const bool settled=landingFootprint(pose_.x,pose_.z)&&clearance<=Q*13/4&&
            pose_.speed<Q/2&&absInt(pose_.vertical)<=Q/2&&!cruise_;
        if(settled) {if(holdTicks_<45)++holdTicks_;}else holdTicks_=0;
        if(input.pressed&Alternate) {
            achieved=holdTicks_>=45;
            if(!achieved) {landingRefused_=true;actionMessageUntil_=ticks_+150;}
        }
        if(achieved) {landed_=true;pose_.speed=pose_.vertical=0;cruise_=false;}
    }
    if(achieved) {visited_|=uint8_t(1u<<current);traceArmed_=false;holdTicks_=0;traceDistance_=0;landingRefused_=false;}
}

int Aviator::terrainHeight(int x, int z) const {
    if(x<0||z<0||x>=MapSide||z>=MapSide) return 96;
    return heights_[unsigned(z*MapSide+x)];
}
uint8_t Aviator::terrainMaterial(int x, int z) const {
    if(x<0||z<0||x>=MapSide||z>=MapSide) return 2;
    const unsigned index=unsigned(z*MapSide+x);
    return uint8_t((materials_[index>>1]>>((index&1u)*4u))&15u);
}
int Aviator::groundFootprint(int32_t x,int32_t z) const {
    constexpr int radius=Q/3;
    int h=0;
    for(int dz=-1;dz<=1;++dz) for(int dx=-1;dx<=1;++dx)
        h=std::max(h,terrainHeight(floorCell(x+dx*radius),floorCell(z+dz*radius)));
    return h;
}

void Aviator::tick(const Input& input) {
    previous_=pose_; ++ticks_;
    const int yaw=inputQ(input.x), lift=inputQ(input.y), throttle=inputQ(input.throttle);
    if(landed_&&(input.pressed&(Action|Alternate)||lift>0)) {
        landed_=false;
        if(input.pressed&Alternate) pose_.vertical=Q;
    }
    if(input.pressed & Action) cruise_=!cruise_;
    if(scene_>=OriginalSceneCount&&(input.pressed&Alternate)&&!status().complete) {
        // The same one-contact action can establish hover before the pilot
        // moves that contact to the descent drag. It never moves the craft.
        cruise_=false;
    }
    selectedSpeed_=clamp(selectedSpeed_+throttle*(Q/256)/30,scene_<OriginalSceneCount?2*Q:Q,12*Q);
    const int targetSpeed=(cruise_&&!(input.held&Brake)&&!landed_)?selectedSpeed_:0;
    const int acceleration=scene_<OriginalSceneCount?Q/10:targetSpeed<pose_.speed?Q/5:Q/12;
    pose_.speed=approach(pose_.speed,targetSpeed,acceleration);
    // About 75 deg/s at full yaw; rate eases over 0.2s and release holds course.
    pose_.yawRate=approach(pose_.yawRate,yaw*13653/256,1138);
    if(scene_<OriginalSceneCount) pose_.heading=uint16_t(int(pose_.heading)+pose_.yawRate/60);
    else {
        // Carry the sub-turn remainder so very slow steering cannot fall into
        // yawRate/60's old integer dead band. Rendering still interpolates it.
        headingRemainder_+=pose_.yawRate;
        pose_.heading=uint16_t(int(pose_.heading)+headingRemainder_/60);
        headingRemainder_%=60;
    }
    pose_.vertical=approach(pose_.vertical,landed_?0:lift*10*Q/256,Q/3);
    pose_.pitch=approach(pose_.pitch,lift*MaxPitch/256,MaxPitch/12+1);
    if(input.pressed & Recenter) pose_.pitch=0;

    int32_t nx=pose_.x+int(int64_t(sine(pose_.heading))*pose_.speed/(32768ll*60));
    int32_t nz=pose_.z+int(int64_t(cosine(pose_.heading))*pose_.speed/(32768ll*60));
    int32_t altitude=clamp(pose_.altitude+pose_.vertical/60,4*Q,112*Q);
    bool contact=false;
    if(nx<4*Q||nz<4*Q||nx>123*Q||nz>123*Q) {
        nx=clamp(nx,4*Q,123*Q); nz=clamp(nz,4*Q,123*Q); contact=true;
    }
    // Maximum horizontal step is 0.2 cells. Sample both the intervening and
    // proposed footprints, so a discontinuous terrain wall cannot be skipped.
    const int ground=std::max(groundFootprint((pose_.x+nx)/2,(pose_.z+nz)/2),groundFootprint(nx,nz));
    if(altitude<(ground+3)*Q) {
        const bool softPad=landingFootprint(nx,nz)&&pose_.speed<Q*6/5&&pose_.vertical>=-2*Q;
        contact=!softPad;
        if(pose_.altitude<(ground+3)*Q) { nx=pose_.x; nz=pose_.z; }
        altitude=std::max(altitude,(groundFootprint(nx,nz)+3)*Q);
        pose_.vertical=std::max(0,pose_.vertical);
    }
    if(contact) {
        pose_.speed=0; cruise_=false;
        if(ticks_>=contactUntil_) { if(collisions_<65535) ++collisions_; contactUntil_=ticks_+90; }
    }
    pose_.x=nx; pose_.z=nz; pose_.altitude=altitude;
    if(scene_<OriginalSceneCount) for(unsigned i=0;i<GateCount;++i) {
        const int64_t dx=(int64_t(pose_.x)-int64_t(gates_[i].x)*Q)/256;
        const int64_t dz=(int64_t(pose_.z)-int64_t(gates_[i].z)*Q)/256;
        const int64_t dy=(int64_t(pose_.altitude)-int64_t(gates_[i].altitude)*Q)/256;
        const int64_t radius=int64_t(gates_[i].radius)*256;
        if(dx*dx+dz*dz+dy*dy<=radius*radius) visited_|=uint8_t(1u<<i);
    }
    updateChallenges(input);
}

void Aviator::cancelInput() {
    // Focus/pause cancellation also revokes persistent auto-cruise. This is a
    // control-state operation, not a simulation tick or position correction.
    cruise_=false;
    pose_.speed=pose_.vertical=pose_.yawRate=pose_.pitch=0;
    headingRemainder_=0;
    previous_=frame_=pose_;
}

void Aviator::buildPalette() {
    palette_.fill(0);
    for(unsigned mat=0;mat<8;++mat) for(unsigned light=0;light<4;++light) for(unsigned fog=0;fog<6;++fog) {
        const unsigned strength=85+light*30;
        Color c=MaterialColors[scene_][mat];
        c={std::min(255u,c.r*strength/128),std::min(255u,c.g*strength/128),std::min(255u,c.b*strength/128)};
        c=blend(c,FogColors[scene_],fog*37);
        palette_[1+mat*24+light*6+fog]=pack(c);
    }
    for(unsigned i=0;i<32;++i) palette_[193+i]=pack(blend(SkyTop[scene_],SkyHorizon[scene_],std::min(255u,i*255/23)));
    palette_[225]=rgb565(255,224,166); palette_[226]=rgb565(230,246,243);
    palette_[227]=rgb565(120,242,216); palette_[228]=rgb565(70,118,122);
    palette_[229]=rgb565(251,191,87); palette_[230]=rgb565(34,49,66);
    palette_[231]=rgb565(251,119,80); palette_[232]=rgb565(105,158,190);
}

int Aviator::divideReference(int numerator,int depth_q8) {
    return depth_q8>0?numerator/depth_q8:0;
}
int Aviator::divideReciprocal(int numerator,int depth_q8) {
    if(depth_q8<=0) return 0;
    const unsigned index=unsigned(depth_q8)/128;
    if((depth_q8&127)!=0||index>=DepthReciprocal.size()) return numerator/depth_q8;
    const uint32_t magnitude=uint32_t(numerator<0?-int64_t(numerator):numerator);
    uint32_t q=uint32_t((uint64_t(magnitude)*DepthReciprocal[index])>>24);
    // Projection numerators remain below 2^24, hence at most one correction.
    while(uint64_t(q+1)*unsigned(depth_q8)<=magnitude) ++q;
    return numerator<0?-int(q):int(q);
}

void Aviator::prepare(float alpha,const RenderSettings& settings) {
    prepareParallel(alpha,settings,nullptr);
}

void Aviator::prepareParallel(float alpha,const RenderSettings& settings,
                              visions::ComputeExecutor* executor) {
    settings_=settings; work_={};
    const int a=std::isfinite(alpha)?int(clamp(alpha,0.0f,1.0f)*Q):Q;
    frame_=pose_;
    frame_.x=interpolated(previous_.x,pose_.x,a);
    frame_.z=interpolated(previous_.z,pose_.z,a);
    frame_.altitude=interpolated(previous_.altitude,pose_.altitude,a);
    const int dh=int(int16_t(uint16_t(pose_.heading-previous_.heading)));
    frame_.heading=uint16_t(int(previous_.heading)+int(int64_t(dh)*a/Q));
    frame_.pitch=interpolated(previous_.pitch,pose_.pitch,a);
    buildPitchRows(); buildSky(); projectGates(); projectTerrain(executor); drawGates();
    // Cache once per frame; no trigonometry or wide division in row delivery.
    const Gate goal=displayGate(nextGate());
    const int dx=goal.x*Q-frame_.x,dz=goal.z*Q-frame_.z;
    const int s=sine(frame_.heading),c=cosine(frame_.heading);
    const int64_t side=int64_t(dx)*c-int64_t(dz)*s;
    const int64_t forward=int64_t(dx)*s+int64_t(dz)*c;
    const int direction=side<0?-1:1;
    const int offset=forward>0
        ? int(clamp<int64_t>(side/(forward/100+1),-120,120))
        : direction*128;
    guidanceX_=int16_t(Width/2+offset);
    if(scene_>=OriginalSceneCount&&goal.kind==Challenge::Viewpoint) {
        // Keep directing the pilot to the actual inspection volume until the
        // rendered craft is inside it. Switching to landmark heading at eight
        // horizontal cells could strand a human outside the five-cell sphere.
        const int64_t gx=dx/256,gz=dz/256;
        const int64_t gy=(int64_t(goal.altitude)*Q-frame_.altitude)/256;
        const int64_t radius=int64_t(goal.radius)*256;
        if(gx*gx+gz*gz+gy*gy<=radius*radius) {
            const int delta=int(int16_t(uint16_t(goal.heading-frame_.heading)));
            guidanceX_=int16_t(Width/2+clamp(delta/100,-128,128));
        }
    }
}

void Aviator::buildSky() {
    for(int y=0;y<Height;++y) {
        const uint8_t code=uint8_t(193+clamp(20+(y-frameHorizon_)*20/frameFocal_,0,31));
        std::memset(image_.data()+y*Width,code,Width);
    }
    // A world-fixed sun moves with heading, never with frame number.
    const int delta=int(int16_t(uint16_t(10500u-frame_.heading)));
    if(absInt(delta)<14000) {
        const int x=Width/2+delta*frameFocal_/10430;
        const int y=frameHorizon_-frameFocal_*3/5;
        const int radius=std::max(3,int(frameFocal_)/11);
        for(int yy=std::max(0,y-radius);yy<std::min(Height,y+radius+1);++yy)
            for(int xx=std::max(0,x-radius);xx<std::min(Width,x+radius+1);++xx)
                if((xx-x)*(xx-x)+(yy-y)*(yy-y)<=radius*radius) image_[yy*Width+xx]=225;
    }
    // Distant cloud bands are scenery, not collision or volumetric terrain.
    for(int x=0;x<Width;++x) {
        const uint16_t angle=uint16_t(frame_.heading+(x-Width/2)*10430/frameFocal_);
        const int y=frameHorizon_-frameFocal_*3/4+sine(uint16_t(angle*2u))*frameFocal_/524288;
        if((angle/4096u)%3!=0) {
            for(int dy=0;dy<3;++dy) if(y+dy>=0&&y+dy<Height) image_[(y+dy)*Width+x]=205;
        }
    }
}

void Aviator::projectGates() {
    const int s=sine(frame_.heading),c=cosine(frame_.heading);
    activeGateCount_=0;
    for(unsigned i=0;i<GateCount;++i) {
        auto& p=projected_[i]; p={}; gateCeiling_[i].fill(0);
        // Surveyed light volumes dissolve. A near completed billboard otherwise
        // becomes an enormous screen-covering band that hides the next relay.
        if(visited_&(1u<<i)) continue;
        if(scene_>=OriginalSceneCount&&i!=nextGate()) continue;
        const Gate marker=displayGate(i);
        const int64_t dx=int64_t(marker.x)*Q-frame_.x;
        const int64_t dz=int64_t(marker.z)*Q-frame_.z;
        const int depth=int((dx*s+dz*c)/(32768ll*256)); // Q8 forward depth.
        if(depth<128||depth>DepthMax) continue;
        const int lateral=int((dx*c-dz*s)/(32768ll*256));
        p.depth=depth;
        p.x=int16_t(clamp(Width/2+roundProjection(lateral*frameFocal_,depth),-2048,2048));
        p.y=int16_t(clamp(frameHorizon_+roundProjection((frame_.altitude/256-marker.altitude*256)*frameFocal_,depth),-2048,2048));
        p.radius=int16_t(clamp(marker.radius*256*frameFocal_/depth,2,1024));
        // New navigational glyphs indicate their exact world-space centers;
        // unlike the original survey volumes their footprint is deliberately
        // capped to keep the terrain legible on close approach.
        if(scene_>=OriginalSceneCount)p.radius=std::min<int16_t>(p.radius,42);
        p.visible=p.x+p.radius>=0&&p.x-p.radius<Width&&p.y+p.radius>=0&&p.y-p.radius<Height;
        if(p.visible) activeGates_[activeGateCount_++]=uint8_t(i);
    }
    for(unsigned i=0;i<activeGateCount_;++i) for(unsigned j=i+1;j<activeGateCount_;++j)
        if(projected_[activeGates_[i]].depth>projected_[activeGates_[j]].depth)
            std::swap(activeGates_[i],activeGates_[j]);
}

uint8_t Aviator::materialCode(unsigned mat,int height,int x,int z,int depth,bool lip) const {
    const int slope=height-terrainHeight(std::min(127,x+1),z);
    const unsigned light=unsigned(clamp(1+(slope>1?1:0)+(lip?1:0)-(slope<-1?1:0),0,3));
    const unsigned fog=unsigned(clamp((depth/Q8-10)/16,0,5));
    return uint8_t(1+(mat&7u)*24+light*6+fog);
}

void Aviator::projectTerrain(visions::ComputeExecutor* executor) {
    if(executor) {
        // The executor contract is synchronous: borrowed this remains valid,
        // every column is visited exactly once, and all writes join on return.
        executor->forRows(Width,[](void* context,unsigned begin,unsigned end) {
            static_cast<Aviator*>(context)->projectColumns(begin,end);
        },this);
    } else {
        projectColumns(0,Width);
    }
    // No worker writes shared counters. Aggregate column-local records only
    // after the joined call, before any overlay or row presentation observes it.
    for(const auto& work:columnWork_) {
        work_.terrainSamples+=work.samples;
        work_.spans+=work.spans;
        work_.pixels+=work.pixels;
    }
}

void Aviator::projectColumns(unsigned begin,unsigned end) {
    const int s=sine(frame_.heading),c=cosine(frame_.heading);
    const int cameraX=frame_.x/256,cameraZ=frame_.z/256,eye=frame_.altitude/256;
    const bool fast=settings_.quality==Quality::Fast;
    const bool reference=settings_.quality==Quality::Reference;
    for(unsigned column=begin;column<end;++column) {
        const int x=int(column);
        ColumnWork columnWork{};
        // Source rays are wider than the displayed lens. This is overscan
        // for the exact pitch homography, never a resolution reduction.
        const int screen=(x-Width/2)*32768/frameFocal_;
        const int rayX=s+int(int64_t(c)*screen/32768);
        const int rayZ=c-int(int64_t(s)*screen/32768);
        int ceiling=Height;
        int priorHeight=-1;
        unsigned waiting=0;
        for(int depth=fast?256:128;depth<=DepthMax;){
            // Active depths are sorted once per frame. Each column records
            // each gate once instead of testing all five at every depth step.
            while(waiting<activeGateCount_&&projected_[activeGates_[waiting]].depth<=depth) {
                gateCeiling_[activeGates_[waiting++]][x]=uint8_t(ceiling);
            }
            if(ceiling==0) break;
            // At the minimum admitted source focal length (128), |ray| is
            // <= 32768+40960. With depth <=24576 the product is <=1811939328,
            // below INT32_MAX. Keep the wide reference; the admitted variant
            // avoids wide multiply/shift sequences on classic Xtensa.
            const int wx=cameraX+(reference?int(int64_t(rayX)*depth/32768):(rayX*depth)/32768);
            const int wz=cameraZ+(reference?int(int64_t(rayZ)*depth/32768):(rayZ*depth)/32768);
            const int ix=wx>=0?wx/256:-((-wx+255)/256);
            const int iz=wz>=0?wz/256:-((-wz+255)/256);
            ++columnWork.samples;
            if(ix<0||iz<0||ix>=MapSide||iz>=MapSide) break;
            const int h=terrainHeight(ix,iz);
            const bool realLip=scene_<OriginalSceneCount||priorHeight<0||h>priorHeight;
            priorHeight=h;
            const int numerator=(eye-h*256)*frameFocal_;
            // The target has direct signed divide. Corrected reciprocal remains
            // an explicit measured research comparator, not a presumed win.
            const int top=clamp(frameHorizon_+divideReference(numerator,depth),0,Height);
            if(top<ceiling) {
                const unsigned material=terrainMaterial(ix,iz);
                const uint8_t body=materialCode(material,h,ix,iz,depth,false);
                const uint8_t lip=materialCode(material,h,ix,iz,depth,realLip);
                const uint8_t stripe=materialCode(material,h-2,ix,iz,depth,false);
                if(material==5&&!reference) {
                    // Exactly floor((y-top)*depth/divisor) modulo five, without
                    // a division and remainder for every industrial-wall pixel.
                    // The admitted source lens is >=128 and depth <=24576, so
                    // depth<divisor and at most one band boundary is crossed
                    // per row. All intermediates are positive and bounded.
                    detail::StripeBand band(depth,frameFocal_*256);
                    for(int y=top;y<ceiling;++y) {
                        image_[y*Width+x]=band.stripe()?stripe:(y==top?lip:body);
                        band.next();
                    }
                } else {
                    // Keep the independently readable division reference for
                    // exact-image comparisons and ordinary unstriped surfaces.
                    for(int y=top;y<ceiling;++y) {
                        uint8_t code=y==top?lip:body;
                        if(material==5 && ((y-top)*depth/(frameFocal_*256))%5==0) code=stripe;
                        image_[y*Width+x]=code;
                    }
                }
                ++columnWork.spans; columnWork.pixels+=uint16_t(ceiling-top); ceiling=top;
            }
            const int base=depth<8*Q8?128:depth<48*Q8?256:512;
            depth+=base*(fast?2:1);
        }
        while(waiting<activeGateCount_)
            gateCeiling_[activeGates_[waiting++]][x]=uint8_t(ceiling);
        columnWork_[column]=columnWork;
    }
}

void Aviator::drawGates() {
    // Far gates first. Per-column terrain ceilings were captured at each gate's
    // actual forward depth, so foreground terrain clips every ring consistently.
    for(unsigned reverse=activeGateCount_;reverse>0;--reverse) {
        const unsigned o=activeGates_[reverse-1];
        const auto& p=projected_[o]; if(!p.visible) continue;
        const int outer=p.radius,inner=std::max(0,outer-std::max(1,outer/9));
        const int outer2=outer*outer,inner2=inner*inner;
        for(int x=std::max(0,int(p.x)-outer);x<std::min(Width,int(p.x)+outer+1);++x) {
            const int last=std::min(int(gateCeiling_[o][x]),std::min(Height,int(p.y)+outer+1));
            for(int y=std::max(0,int(p.y)-outer);y<last;++y) {
                const int d=(x-p.x)*(x-p.x)+(y-p.y)*(y-p.y);
                bool mark=d<=outer2&&d>=inner2;
                if(scene_>=OriginalSceneCount) {
                    const auto kind=gates_[o].kind;
                    const int xx=absInt(x-p.x),yy=absInt(y-p.y),thickness=std::max(1,outer/10);
                    if(kind==Challenge::Contour) mark=xx<=outer&&yy<=outer&&
                        ((xx>=outer-thickness&&yy<outer*3/4)||(yy>=outer-thickness&&xx<outer/2));
                    if(kind==Challenge::Viewpoint) mark=xx+yy<=outer&&xx+yy>=outer-thickness;
                    if(kind==Challenge::Landing) mark=(xx<=outer&&yy<=thickness)||
                        (yy<=outer/2&&xx<=thickness)||(xx>=outer-thickness&&xx<=outer&&yy<=outer/2);
                }
                if(mark) image_[y*Width+x]=o==nextGate()?227:229;
            }
            // Four-point tips make small distant gates readable.
            if(outer<7&&p.y>=0&&p.y<last&&absInt(x-p.x)<=1)
                image_[p.y*Width+x]=226;
        }
    }
}

void Aviator::buildPitchRows() {
    // Exact perspective camera rotation from wider source imagery. It follows
    // the 010 lineage principle, computing bounded pitch once per frame.
    // Nearest-neighbour pixel sampling preserves the indexed voxel style.
    const int p=clamp(frame_.pitch,-MaxPitch,MaxPitch);
    const int s=sine(uint16_t(p)),c=cosine(uint16_t(p));
    const int64_t forwardTop=int64_t(c)*OutputFocal-int64_t(OutputHorizon)*s;
    const int64_t forwardBottom=int64_t(c)*OutputFocal+int64_t(Height-1-OutputHorizon)*s;
    const int64_t verticalTop=-int64_t(OutputHorizon)*c-int64_t(OutputFocal)*s;
    const int64_t verticalBottom=int64_t(Height-1-OutputHorizon)*c-int64_t(OutputFocal)*s;
    const int topQ=int(verticalTop*Q/forwardTop),bottomQ=int(verticalBottom*Q/forwardBottom);
    // Full native detail at level. Pitch needs only enough wider-source coverage
    // to keep every inverse-mapped row and edge inside the existing image.
    const int horizontalLimit=int(std::min(forwardTop,forwardBottom)/32768);
    const int verticalLimit=(Height-1)*Q/(bottomQ-topQ);
    frameFocal_=int16_t(std::min(OutputFocal,std::min(horizontalLimit,verticalLimit)));
    frameHorizon_=int16_t((Height-1-int(int64_t(frameFocal_)*(topQ+bottomQ)/Q))/2);
    for(int y=0;y<Height;++y) {
        const int64_t forward=int64_t(c)*OutputFocal+int64_t(y-OutputHorizon)*s;
        const int64_t vertical=int64_t(y-OutputHorizon)*c-int64_t(OutputFocal)*s;
        auto& row=pitchRows_[y];
        row.sourceY=int16_t(frameHorizon_+int(vertical*frameFocal_/forward));
        row.step=int(int64_t(frameFocal_)*32768*Q/forward);
        row.start=Width/2*Q-Width/2*row.step;
    }
}

void Aviator::drawReticle(int y,int x,int count,uint16_t* out) const {
    if(y<16||y>=216) return;
    const int center=Width/2;
    for(int i=0;i<count;++i) {
        const int px=x+i;
        if((absInt(y-OutputHorizon)==5&&absInt(px-center)<=2)||
           (absInt(px-center)==7&&absInt(y-OutputHorizon)<=2)) out[i]=palette_[226];
        // The arrow is a HUD compass indication, not a world-space object.
        if(settings_.guidance&&y>=22&&y<=26&&absInt(px-guidanceX_)<=26-y)
            out[i]=palette_[227];
    }
}

void Aviator::renderRow(int y,int x,int count,uint16_t* out) const {
    if(!out||y<0||y>=Height||x<0||count<=0||count>Width||x>Width-count) return;
    const auto& row=pitchRows_[unsigned(y)];
    int sample=row.start+x*row.step;
    const uint8_t* source=image_.data()+unsigned(row.sourceY)*Width;
    for(int i=0;i<count;++i,sample+=row.step) {
        const int sx=clamp(sample/Q,0,Width-1);
        out[i]=palette_[source[sx]];
    }
    drawReticle(y,x,count,out);
}

unsigned Aviator::nextGate() const {
    for(unsigned i=0;i<GateCount;++i) if(!(visited_&(1u<<i))) return i;
    return GateCount-1;
}
Status Aviator::status() const {
    Status s;
    s.title=sceneName(scene_); s.objective=visited_==AllGates?"ALL RELAYS SURVEYED - FREE FLIGHT":"FLY THROUGH THE FIVE SURVEY RINGS";
    if(scene_>=OriginalSceneCount) {
        if(visited_==AllGates) s.objective=landed_?"SECTOR SECURED - NEXT SECTOR OR FREE FLIGHT":"SECTOR SECURED - FREE FLIGHT";
        else {
            switch(gates_[nextGate()].kind) {
                case Challenge::Survey:s.objective="SURVEY: CROSS THE HIGH SIGNAL";break;
                case Challenge::Contour:s.objective=traceArmed_?"TRACE THE CHANNEL AT 5-13 CLEARANCE":"ENTER THE LOW CONTOUR BRACKETS";break;
                case Challenge::Viewpoint:s.objective="INSPECT: HOVER AND FACE THE COMPASS";break;
                case Challenge::Landing:s.objective=holdTicks_>=45?"STABLE ON PAD - TAP LAND OR E":"LAND: HOVER, DESCEND, TAP LAND OR E";break;
            }
            if(landingRefused_&&ticks_<actionMessageUntil_)s.objective="LAND REQUIRES PAD, HOVER AND LOW CLEARANCE";
        }
    }
    if(recentContact()) {
        const bool boundary=pose_.x==4*Q||pose_.z==4*Q||pose_.x==123*Q||pose_.z==123*Q;
        s.objective=boundary?"SECTOR LIMIT: TURN OR SELECT NEXT":"TERRAIN CONTACT: HOVER THEN CLIMB";
    }
    s.ticks=ticks_; s.seed=seed_; s.scene=scene_; s.total=GateCount; s.collisions=collisions_;
    for(unsigned i=0;i<GateCount;++i) s.collected+=uint16_t((visited_>>i)&1u);
    s.complete=visited_==AllGates;
    s.x=float(pose_.x)/Q; s.z=float(pose_.z)/Q; s.y=float(pose_.altitude)/Q;
    s.heading=float(pose_.heading)*6.283185307179586f/65536;
    s.pitch=float(pose_.pitch)*6.283185307179586f/65536;
    s.speed=float(pose_.speed)/Q;
    s.clearance=s.y-groundFootprint(pose_.x,pose_.z); s.grounded=s.clearance<=3.01f;
    return s;
}
bool Aviator::invariant() const {
    return pose_.x>=4*Q&&pose_.x<=123*Q&&pose_.z>=4*Q&&pose_.z<=123*Q&&
        pose_.altitude>=groundFootprint(pose_.x,pose_.z)*Q+3*Q&&pose_.altitude<=112*Q&&
        pose_.speed>=0&&pose_.speed<=12*Q&&absInt(pose_.vertical)<=10*Q&&absInt(pose_.pitch)<=MaxPitch;
}
bool Aviator::projectionBoundsValid() const {
    if(frameFocal_<128||frameFocal_>OutputFocal) return false;
    for(const auto& row:pitchRows_)
        if(row.sourceY<0||row.sourceY>=Height||row.start<0||row.step<=0||
           int64_t(row.start)+(Width-1)*int64_t(row.step)>=int64_t(Width)*Q) return false;
    return true;
}
uint64_t Aviator::worldHash() const {
    uint64_t h=1469598103934665603ull;
    for(uint8_t b:heights_) {h^=b;h*=1099511628211ull;}
    for(uint8_t b:materials_) {h^=b;h*=1099511628211ull;}
    return h;
}
uint64_t Aviator::stateHash() const {
    uint64_t h=worldHash();
    const int32_t words[]={pose_.x,pose_.z,pose_.altitude,pose_.speed,pose_.vertical,
        pose_.yawRate,pose_.pitch,int32_t(pose_.heading),int32_t(ticks_),int32_t(seed_),
        int32_t(scene_),int32_t(visited_),int32_t(collisions_),selectedSpeed_,int32_t(cruise_),int32_t(contactUntil_)};
    for(int32_t value:words) h=hashWord(h,uint32_t(value));
    if(scene_>=OriginalSceneCount) {
        const int32_t extra[]={int32_t(traceArmed_),int32_t(landed_),int32_t(holdTicks_),
            int32_t(discovered_),int32_t(traceDistance_),int32_t(actionMessageUntil_),
            int32_t(landingRefused_),headingRemainder_};
        for(int32_t value:extra)h=hashWord(h,uint32_t(value));
    }
    return h;
}

}} // namespace tangents::aviator
