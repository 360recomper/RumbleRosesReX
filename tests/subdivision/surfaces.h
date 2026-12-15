#pragma once
#include "subdivision/selection.h"
#include <cassert>

namespace rrxx::subdivision {
static void surface_selection() {
  constexpr uint64_t skin = 0xD523B0923EC157A5ULL;
  constexpr uint64_t jacket = 0x9F807E4C5231C814ULL;
  DrawKey d{matchVS, skin, 6, 0, 2, 44, true, {1, 2, 221, 410}};
  struct Sample {
    SurfaceFacts facts;
    uint64_t ps;
    Layer expected;
  };
  const Sample samples[] = {
      {{"1000mmc00", 6, 5, 3}, skin, Layer::Body},
      {{"0000brl00", 6, 9, 4}, skin, Layer::Clothing},
      {{"1000fkc01", 1, 13, 4}, jacket, Layer::Clothing},
      {{"1000zbr02", 1, 3, 2}, jacket, Layer::Clothing},
      {{"0200arml", 6, 8, 3}, skin, Layer::Body},
      {{"2100_lmbody", 5, 8, 3}, 0xA8965864F34B57C7ULL, Layer::Body},
      {{"1500bras", 7, 9, 4}, 0x8EDEA66CA0B60378ULL, Layer::Clothing},
      {{"1510swwe", 7, 3, 3}, 0x8EDEA66CA0B60378ULL, Layer::Clothing},
      {{"1310swtp", 6, 5, 3}, skin, Layer::Clothing},
      {{"0610mz08", 6, 14, 4}, skin, Layer::Clothing},
      {{"0600pn06", 6, 6, 4}, skin, Layer::Clothing},
      {{"1000blc01", 1, 9, 4}, jacket, Layer::Unknown},
      {{"0000body", 6, 21, 4}, skin, Layer::Unknown},
      {{"0000body", 6, 9, 5}, skin, Layer::Unknown},
      {{"9988krc00", 6, 6, 3}, skin, Layer::Body},
      {{"rin_tb00", 6, 4, 3}, skin, Layer::Unknown},
      {{"rope", 6, 2, 2}, skin, Layer::Unknown},
      {{"0000kmc00", 6, 4, 3}, skin, Layer::Unknown},
      {{"1000kac00", 6, 4, 3}, skin, Layer::Unknown},
      {{"1000eyes", 6, 4, 3}, skin, Layer::Unknown},
      {{"1000fk00", 1, 1, 1}, jacket, Layer::Unknown},
      {{"1000krc00", 3, 3, 2}, skin, Layer::Unknown},
      {{"1000krc00x", 6, 3, 2}, skin, Layer::Unknown},
  };
  for (auto &s : samples) {
    auto surface = decodeSurface(s.facts);
    d.ps = s.ps;
    assert(classify(d, surface) == s.expected);
    d.mesh.vertices++;
    assert(classify(d, surface) == s.expected);
    assert(classify(d, {}) == Layer::Unknown);
    auto shadow = d;
    shadow.vs = shadowVS;
    shadow.ps = 0x0BCE377582B32740ULL;
    assert(classify(shadow, surface) == s.expected);
  }
  auto coat = decodeSurface(samples[2].facts);
  d.ps = skin;
  assert(classify(d, coat) == Layer::Unknown);
  d.vs = previewVS;
  d.ps = 0xDAF3CBF2B850B50EULL;
  assert(classify(d, coat) == Layer::Clothing);
  SurfaceBindings bindings;
  bindings.set(7, 8, 221, coat);
  assert(bindings.get(7, 8, 221).role == Layer::Clothing);
  assert(bindings.get(7, 9, 221).role == Layer::Unknown);
  assert(bindings.get(7, 8, 222).role == Layer::Unknown);
  bindings.set(7, 0, 0, {});
  assert(bindings.get(7, 8, 221).role == Layer::Unknown);
}
} // namespace rrxx::subdivision
