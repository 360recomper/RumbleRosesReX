#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace rrxx::subdivision {
using Vec3 = std::array<float, 3>;
struct Vertex {
  std::array<float, 4> position;
  Vec3 weights;
  std::array<uint8_t, 4> bones;
  uint32_t normal;
  std::array<uint8_t, 4> color;
  std::array<uint16_t, 2> uv;
};
static_assert(sizeof(Vertex) == 44 && offsetof(Vertex, weights) == 16 &&
              offsetof(Vertex, bones) == 28 && offsetof(Vertex, normal) == 32 &&
              offsetof(Vertex, color) == 36 && offsetof(Vertex, uv) == 40);

struct Edge {
  uint16_t a, b;
  bool straight;
  uint32_t group;
};

inline constexpr bool validLevel(unsigned n) {
  return n >= 2 && n <= 4;
}
inline constexpr unsigned effectiveLevel(int n) {
  return validLevel(n) ? unsigned(n) : 2;
}

struct Face {
  uint16_t a, b, c;
  uint32_t ab, bc, ca;
};
struct Mesh {
  struct Attributes {
    decltype(Vertex::color) color;
    decltype(Vertex::uv) uv;
  };
  unsigned divisions = 0;
  unsigned requiredBones = 1; // Generated vertices always use bone zero.
  std::vector<Face> faces;
  std::vector<Vertex> vertices;
  std::vector<Edge> edges;
  std::vector<Attributes> attributes; // Generated vertices in pose order.
  std::vector<uint16_t> indices;
};

bool buildTopology(std::span<const Vertex> vertices,
                   std::span<const uint16_t> strip, Mesh &out,
                   unsigned divisions = 2);
using Bone = std::array<std::array<float, 4>, 3>;
using Palette = std::array<Bone, 60>;

// Unused shader constants can differ between the shadow and color passes.
inline bool readPalette(const Mesh &mesh, unsigned declared, Palette &palette,
                        auto read) {
  if (mesh.requiredBones > declared || declared > palette.size())
    return false;
  palette = {};
  for (unsigned i = 0; i < mesh.requiredBones; ++i)
    for (unsigned j = 0; j < 3; ++j)
      for (unsigned c = 0; c < 4; ++c)
        palette[i][j][c] = read(i, j, c);
  return true;
}

bool pose(const Mesh &, std::span<const Bone>, std::vector<Vertex> &);
} // namespace rrxx::subdivision
