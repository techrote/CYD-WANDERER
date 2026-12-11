#pragma once
#include "session.hpp"
#include "visions/display/pipeline.h"
#include <algorithm>

namespace tangents::cavern {
// The existing presenter calls this before waiting on the preceding DMA.
// Prepare indexed rows on the caller and joined worker, then delegate RGB565
// conversion to the normal row renderer. Neither phase touches the previous
// transfer's borrowed RGB565 buffer.
class StripProjection final : public visions::display::RowExecutor {
 Session& session_;
 visions::display::RowExecutor& rows_;
public:
 uint64_t projectionUs=0;
 unsigned successfulStrips=0;
 bool valid=true;
 StripProjection(Session& session,visions::display::RowExecutor& rows) : session_(session),rows_(rows) {}
 visions::display::RenderTimes render(const visions::Scene& scene,const visions::RenderContext& context,
        visions::display::Rect rect,uint16_t* pixels,visions::display::Clock clock) override{
  const auto start=clock.now();
  if(!valid||rect.x||rect.width!=Width||rect.y<0||rect.y>Height||
     rect.height<=0||rect.height>Height-rect.y||
     !session_.projectDisplayRowsThrough(rect.y+rect.height)){
   valid=false;
   // Pipeline only supplies admitted, positive-size rectangles. If the
   // optional projection fence is rejected, never transmit uninitialized
   // peer-buffer bytes; the controller still marks the frame failed.
   if(pixels&&rect.width>0&&rect.width<=Width&&rect.height>0&&rect.height<=Height)
    std::fill_n(pixels,rect.width*rect.height,uint16_t(0));
   return {};
  }
  projectionUs+=clock.now()-start;
  ++successfulStrips;
  return rows_.render(scene,context,rect,pixels,clock);
 }
};
}
