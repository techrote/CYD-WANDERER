#pragma once
#include <array>
#include "visions/display/pipeline.h"
namespace tangents::cavern {
// One 160px raster row supplies two adjacent 320px LCD rows.
// -1 renders all rows; 0/1 selects one of the two raster fields.
constexpr bool fieldSelects(int field,unsigned row){return field<0||unsigned(field)==(row&1u);}
constexpr std::array<visions::display::Rect,60> fieldWindows(unsigned field){
 std::array<visions::display::Rect,60> rects{};
 for(unsigned i=0;i<rects.size();++i)rects[i]={0,int(i*4+field*2),320,2};
 return rects;
}
}
