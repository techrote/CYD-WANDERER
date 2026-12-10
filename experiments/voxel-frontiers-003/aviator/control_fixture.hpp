#pragma once
#include "fixture.hpp"
#include "../common/engine.hpp"
#include <cmath>
#include <ostream>

// Evaluator-only ordinary-controller drivers. They never write a pose, map,
// objective or checkpoint. The shadow receives only the exact normal input that
// the real Engine router consumed, so it can supply public navigation cues.
namespace tangents { namespace aviator {
inline void deliverKeys(Engine& engine,const Input& input) {
    engine.key(Key::Left,input.x<0);engine.key(Key::Right,input.x>0);
    engine.key(Key::Up,input.y>0);engine.key(Key::Down,input.y<0);
    engine.key(Key::Faster,input.throttle>0);engine.key(Key::Slower,input.throttle<0);
    engine.key(Key::Action,(input.pressed&Action)!=0);
    engine.key(Key::Alternate,(input.pressed&Alternate)!=0);
    engine.key(Key::Brake,(input.held&Brake)!=0);
}
inline bool sameFlight(const Status& a,const Status& b) {
    return a.ticks==b.ticks&&a.x==b.x&&a.y==b.y&&a.z==b.z&&
        a.heading==b.heading&&a.pitch==b.pitch&&a.speed==b.speed&&
        a.collected==b.collected&&a.complete==b.complete&&a.collisions==b.collisions;
}
class PointerPilot {
    bool down_=false;
    int x_=160,y_=100;
    unsigned order_=0;
    void event(Engine& engine,bool down,int x,int y,uint32_t tick,std::ostream* trace) {
        engine.pointer(down,x,y,true);down_=down;x_=x;y_=y;
        if(trace)*trace<<tick<<','<<order_++<<','<<unsigned(down)<<','<<x<<','<<y<<",0\n";
    }
    void release(Engine& engine,uint32_t tick,std::ostream* trace) {
        if(down_)event(engine,false,x_,y_,tick,trace);
    }
public:
    // CSV schema: tick,order,down,x,y,advance_us. down=-1 is the single
    // fixed-clock advance after that tick's pointer events; no synthetic input
    // bridge is used by the actual Engine or the browser replay.
    Input step(Engine& engine,Aviator& cue,std::ostream* trace=nullptr) {
        const auto wanted=sectorInput(cue);
        const auto tick=cue.status().ticks;order_=0;
        Input delivered;
        if(wanted.pressed&(Action|Alternate)) {
            release(engine,tick,trace);
            const bool alternate=(wanted.pressed&Alternate)!=0;
            const int x=alternate?290:120,y=alternate?188:228;
            event(engine,true,x,y,tick,trace);
            event(engine,false,x,y,tick,trace);
            delivered.pressed=alternate?Alternate:Action;
        } else {
            if(!down_)event(engine,true,160,100,tick,trace);
            const int dx=clamp(int(std::lround(wanted.x*64)), -64,64);
            const int dy=clamp(int(std::lround(wanted.y*56)), -56,56);
            event(engine,true,160+dx,100-dy,tick,trace);
            delivered.x=float(dx)/64;delivered.y=float(dy)/56;
            delivered.pointerDown=true;
        }
        // The ship remains in hover after the ordinary cruise tap. Thus the
        // same one contact is free to steer or descend; no second touch/Shift
        // emulation is necessary.
        engine.advance(16667);cue.tick(delivered);
        if(trace)*trace<<tick<<','<<order_++<<",-1,0,0,16667\n";
        return delivered;
    }
    void finish(Engine& engine,uint32_t tick,std::ostream* trace=nullptr) {
        order_=0;release(engine,tick,trace);
    }
};
}} // namespace tangents::aviator
