#pragma once
#include "live.h"
namespace plume {
struct RenderPipeline;
}

namespace rrxx::subdivision {
Geometry trySubdivide(uint32_t device, uint32_t primitive, uint32_t base,
                      uint32_t start, uint32_t count);
int wireMode(Geometry geometry, uint32_t primitive, uint32_t count);
plume::RenderPipeline *wirePipeline(bool subdivided, bool overlay);
Totals lastTotals();
} // namespace rrxx::subdivision
