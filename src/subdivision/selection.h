#pragma once
#include "catalog.h"
#include <algorithm>
#include <cstdint>
#include <iterator>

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

inline auto lookup(const Fingerprint &key) {
  return std::ranges::find_if(approved, [&](auto &f) { return f == key; });
}

struct Match {
  Layer layer = Layer::Unknown;
  uint32_t slot = UINT32_MAX;
};

inline constexpr uint64_t matchVS = 0xF06CDB4D1AD68249ULL,
                          previewVS = 0x65E5452FFA5CCD74ULL,
                          shadowVS = 0x2750860202D15141ULL;
inline constexpr uint32_t slots = std::size(approved) + std::size(additional);

inline Layer classify(const DrawKey &d, const Surface &s) {
  if (d.primitive != 6 || d.base || d.width != 2 || d.stride != 44 ||
      !d.layout || !d.ps || d.mesh.vertexCount < 3 || d.mesh.vertexCount > 512 ||
      d.mesh.indexCount < 3 || d.mesh.indexCount > 16000)
    return Layer::Unknown;
  if ((d.vs == shadowVS && d.ps == 0x0BCE377582B32740ULL) ||
      (d.vs == matchVS && d.ps == s.colorPS) ||
      (d.vs == previewVS && d.ps == s.previewPS))
    return s.role;
  return Layer::Unknown;
}

inline Match classify(const DrawKey &d) {
  if (d.primitive != 6 || d.base || d.width != 2 || d.stride != 44 ||
      !d.layout || !d.ps)
    return {};
  auto pass = [&](uint64_t color, uint64_t preview) {
    return (d.vs == shadowVS && d.ps == 0x0BCE377582B32740ULL) ||
           (d.vs == matchVS && d.ps == color) ||
           (d.vs == previewVS && d.ps == preview);
  };
  auto body = lookup(d.mesh);
  if (body != std::end(approved)) {
    auto index = uint32_t(body - approved);
    return pass(skinPS, previewPS) ? Match{Layer::Body, index} : Match{};
  }
  for (uint32_t i = 0; i < std::size(additional); ++i) {
    const auto &piece = additional[i];
    if (piece.mesh == d.mesh && pass(piece.color, piece.preview))
      return {piece.layer, uint32_t(std::size(approved)) + i};
  }
  return {};
}

inline bool bindReplacement(const auto &vertices, const auto &indices,
                            auto bind) {
  if (!vertices.memory || !indices.memory)
    return false;
  bind(vertices, indices);
  return true;
}
} // namespace rrxx::subdivision
