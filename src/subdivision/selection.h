#pragma once
#include "surface.h"
#include <cstdint>

namespace rrxx::subdivision {
struct DrawKey {
  uint64_t vs, ps;
  uint32_t primitive, base, width, stride;
  bool layout;
  Fingerprint mesh;
};

inline bool supportedIndices(uint32_t common) {
  // Require 16-bit words with no reader-side swap before RR's 8in16 swap.
  return (common & 0xe0000000u) == 0;
}

inline constexpr uint64_t matchVS = 0xF06CDB4D1AD68249ULL,
                          previewVS = 0x65E5452FFA5CCD74ULL,
                          shadowVS = 0x2750860202D15141ULL;

inline Layer classify(const DrawKey &d, const Surface &s) {
  if (d.primitive != 6 || d.base || d.width != 2 || d.stride != 44 ||
      !d.layout || !d.ps || d.mesh.vertexCount < 3 ||
      d.mesh.vertexCount > 512 || d.mesh.indexCount < 3 ||
      d.mesh.indexCount > 16000)
    return Layer::Unknown;
  if ((d.vs == shadowVS && d.ps == 0x0BCE377582B32740ULL) ||
      (d.vs == matchVS && d.ps == s.colorPS) ||
      (d.vs == previewVS && d.ps == s.previewPS))
    return s.role;
  return Layer::Unknown;
}

inline bool bindReplacement(const auto &vertices, const auto &indices,
                            auto bind) {
  if (!vertices.memory || !indices.memory)
    return false;
  bind(vertices, indices);
  return true;
}
} // namespace rrxx::subdivision
