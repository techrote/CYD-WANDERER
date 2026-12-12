#pragma once
#include <array>
#include "visions/display/pipeline.h"
namespace tangents::cavern {
// One 160px raster row supplies two adjacent 320px LCD rows.
// -1 renders all rows; 0/1 selects one of the two raster fields.
constexpr bool fieldSelects(int field,unsigned row){return field<0||unsigned(field&1)==((row/(field>=2?4u:1u))&1u);}
constexpr std::array<visions::display::Rect,60> fieldWindows(unsigned field){
 std::array<visions::display::Rect,60> rects{};
 for(unsigned i=0;i<rects.size();++i)rects[i]={0,int(i*4+field*2),320,2};
 return rects;
}
template<unsigned Group>
constexpr std::array<visions::display::Rect,240/(2*Group)> portraitFieldWindows(unsigned field){
 static_assert(Group==1||Group==4,"native field partition");
 std::array<visions::display::Rect,240/(2*Group)> a{};
 for(unsigned i=0;i<a.size();++i)a[i]={0,int(i*2*Group+field*Group),320,int(Group)};
 return a;
}

}
