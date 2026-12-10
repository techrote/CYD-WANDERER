#pragma once
#include "sideworld.hpp"

namespace tangents::sideworld::frontier {
// One connected, two-level machine landscape occupies the SAME 24,576-byte
// arena as 002. Both water directions and the return bridge change occupancy.
constexpr uint8_t Scene = 8;
constexpr uint8_t RestoredSwitches = 2;
// Presentation bounds around the entrance lantern, deliberately broader than
// the unchanged initial ending trigger. This never changes completion state.
constexpr bool atCamp(float x,float feet){return x>=2&&x<=16&&feet>=76&&feet<=82.5f;}
// The cistern bed descends four cells and the broken central apron rises three.
// One-cell risers retain ordinary walking in either direction; the high route
// genuinely bypasses wet low ground instead of only changing a backdrop.
inline int floorAt(int x) {
    if(x>=104&&x<168)return 80+std::min(4,std::min((x-104)/6+1,(167-x)/6+1));
    if(x>=304&&x<328)return 80-std::min(3,std::min((x-304)/4+1,(327-x)/4+1));
    return 80;
}
inline void apply(World& w, uint8_t switches) {
    const bool east = (switches & 1u) != 0;
    const bool bridge = (switches & 2u) != 0;
    w.rectangle(200, 70, 203, 80, east ? 0 : 8);
    w.rectangle(200, 32, 203, 44, east ? 0 : 8); // linked high shutter prevents an unearned bypass
    w.rectangle(362, 70, 365, 80, east ? 8 : 0);
    w.rectangle(240, 44, 270, 46, bridge ? 6 : 0);
    for(int x=96;x<172;++x) w.set(x,floorAt(x)-1,east ? 0 : ShallowWaterMaterial);
    for(int x=368;x<430;++x)if(x<382||x>=385)
        w.set(x,79,east ? ShallowWaterMaterial : 0);
    // Visible pipe flow and lamps agree with the collision authority.
    w.rectangle(136, 82, 200, 83, east ? 5 : 7);
    w.rectangle(365, 82, 454, 83, bridge ? 5 : 7);
}
inline void generate(World& w, uint32_t seed) {
    w.configure(512, 96);
    for(int x=0;x<512;++x)for(int y=floorAt(x);y<96;++y)
        w.set(x,y,y==floorAt(x)?2:y<floorAt(x)+3?3:((unsigned(x*17+y*31)^seed)%97==0?5:1));
    // Suspended aqueduct and mill galleries leave a continuous occupied-world
    // service route below them. The initial middle gap requires a lower route.
    w.rectangle(80,44,240,46,6); w.rectangle(270,44,430,46,6);
    for(int x: {88,216,330,382}) w.rectangle(x,42,x+3,80,LadderMaterial);
    for(int x: {28,64,174,280,312,454,488}) {
        w.rectangle(x,14,x+4,61,4); w.rectangle(x-3,56,x+7,63,6);
        w.rectangle(x-1,20,x+5,23,5);
    }
    // Distinct cistern vault, exposed central shaft, and eastern wheelhouse.
    w.rectangle(94,12,172,18,4);w.rectangle(102,18,110,29,4);
    w.rectangle(142,18,151,31,4);w.rectangle(192,16,208,70,4);
    w.rectangle(200,32,203,46,0); // upper route passes the sluice tower
    w.rectangle(200,36,203,44,0);
    w.rectangle(280,13,304,18,4);w.rectangle(288,18,295,30,7);
    w.rectangle(350,15,375,70,4);w.rectangle(350,34,375,44,0);
    w.rectangle(350,46,375,70,4); // lintel above the lower sluice
    w.rectangle(362,70,365,80,0);
    w.rectangle(440,16,474,22,6);w.rectangle(450,22,463,31,4);
    // Restore the upper deck through both towers, and their useful ladders.
    w.rectangle(192,44,208,46,6);w.rectangle(350,44,375,46,6);
    w.rectangle(192,32,208,44,0);
    w.rectangle(44,66,74,69,4);w.rectangle(248,19,263,25,5);
    // Native-view compositions: the high bridge's occupied truss and abutments
    // remain above the route-clearance band; the low wheel housing remains above
    // a walking body's swept top. These are real geometry, not collision masks.
    w.rectangle(235,25,275,28,6);w.rectangle(235,28,239,34,4);w.rectangle(271,28,275,34,4);
    for(int x=239;x<271;++x){const int bay=(x-239)%16;const int y=28+std::min(bay,15-bay)*5/7;w.set(x,y,7);w.set(x,y+1,7);}
    w.rectangle(446,60,475,62,6);w.rectangle(446,62,449,65,4);w.rectangle(467,62,471,73,4);
    // A continuous ten-cell clearance band prevents decorative supports from
    // severing the upper route; all columns remain substantial below the deck.
    w.rectangle(78,34,432,44,0);
    for(int x: {88,216,330,382}) w.rectangle(x,42,x+3,80,LadderMaterial);
    apply(w,0);
}
inline Relay checkpoint(unsigned id) {
    constexpr Relay anchors[]={{8,80},{136.5f,44},{270.5f,80},
        {390.5f,44},{454.5f,80},{476.5f,80}};
    return anchors[id<6?id:0];
}
} // namespace tangents::sideworld::frontier
