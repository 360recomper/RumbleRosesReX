#include "mesh.h"
#include <DirectXPackedVector.h>
#include <algorithm>
#include <cmath>
#include <map>

namespace rrxx::subdivision {
static Vec3 cross(Vec3 a, Vec3 b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2],
          a[0] * b[1] - a[1] * b[0]};
}

static Vec3 difference(const auto &a, const auto &b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

bool buildTopology(std::span<const Vertex> v, std::span<const uint16_t> strip,
                   Mesh &out, unsigned n) {
  out = {};
  if (!validLevel(n) || v.size() < 3 || v.size() > 512 || strip.size() < 3 ||
      strip.size() > 16000)
    return false;
  for (const auto &vertex : v) {
    if (vertex.position[3] != 1 ||
        !std::ranges::all_of(vertex.position,
                             [](float x) { return std::isfinite(x); }))
      return false;
    for (auto bone : vertex.bones) {
      if (bone == 255)
        break;
      out.requiredBones = std::max(out.requiredBones, unsigned(bone) + 1);
    }
  }
  for (auto i : strip)
    if (i != 0xffff && i >= v.size())
      return false;

  // UV duplicates need separate vertices but the same curvature decision.
  struct Side {
    size_t edge;
    unsigned count;
    uint32_t na, nb;
    bool reversed;
  };
  using Position = decltype(Vertex::position);
  std::map<std::pair<Position, Position>, Side> sides;
  std::map<std::pair<uint16_t, uint16_t>, size_t> ids;
  auto edge = [&](uint16_t a, uint16_t b) {
    auto [it, fresh] = ids.try_emplace(std::minmax(a, b), out.edges.size());
    size_t id = it->second;
    if (fresh)
      out.edges.push_back({std::min(a, b), std::max(a, b), true, 0});
    bool reversed = v[b].position < v[a].position;
    if (reversed)
      std::swap(a, b);
    auto &side =
        sides
            .try_emplace(std::pair{v[a].position, v[b].position},
                         Side{id, 0, v[a].normal, v[b].normal, reversed})
            .first->second;
    if (++side.count == 2 && reversed != side.reversed &&
        side.na == v[a].normal && side.nb == v[b].normal)
      out.edges[side.edge].straight = out.edges[id].straight = false;
    return uint32_t(id);
  };
  size_t run = 0;
  for (size_t i = 0; i < strip.size(); ++i) {
    if (strip[i] == 0xffff) {
      run = 0;
      continue;
    }
    if (++run < 3)
      continue;
    auto a = strip[i - 2], b = strip[i - 1], c = strip[i];
    if (!(run & 1))
      std::swap(a, b);
    if (cross(difference(v[b].position, v[a].position),
              difference(v[c].position, v[a].position)) == Vec3{})
      continue;
    out.faces.push_back({a, b, c, edge(a, b), edge(b, c), edge(c, a)});
  }
  const uint64_t firstInterior = v.size() + uint64_t(n - 1) * out.edges.size();
  const uint64_t vertexCount =
      firstInterior + uint64_t(n - 1) * (n - 2) * out.faces.size() / 2;
  const uint64_t indexCount = 3ull * n * n * out.faces.size();
  if (!indexCount || vertexCount > 0xffff ||
      indexCount > UINT32_MAX / sizeof(uint16_t))
    return false;
  out.attributes.reserve(vertexCount - v.size());
  auto attributes = [&](uint16_t a, uint16_t b, uint16_t c, unsigned i,
                        unsigned j) {
    const unsigned h = n - i - j;
    auto interpolate = [&](float x, float y, float z) {
      return (h * x + i * y + j * z) / n;
    };
    Mesh::Attributes attr;
    const auto &va = v[a];
    const auto &vb = v[b];
    const auto &vc = v[c];
    for (int k = 0; k < 4; ++k)
      attr.color[k] =
          (h * va.color[k] + i * vb.color[k] + j * vc.color[k] + n / 2) / n;
    for (int k = 0; k < 2; ++k) {
      using namespace DirectX::PackedVector;
      float uv = interpolate(XMConvertHalfToFloat(va.uv[k]),
                             XMConvertHalfToFloat(vb.uv[k]),
                             XMConvertHalfToFloat(vc.uv[k]));
      if (!std::isfinite(uv))
        return false;
      attr.uv[k] = XMConvertFloatToHalf(uv);
    }
    out.attributes.push_back(attr);
    return true;
  };
  for (auto &e : out.edges) {
    const auto &a = v[e.a].position;
    const auto &b = v[e.b].position;
    const auto &side = sides.at(std::minmax(a, b));
    e.group = uint32_t(side.edge);
    if (side.count != 2)
      e.straight = true;
    for (unsigned i = 1; i < n; ++i)
      if (!attributes(e.a, e.b, e.a, i, 0))
        return false;
  }
  out.indices.reserve(indexCount);
  auto sample = [&](uint32_t edgeId, uint16_t from, unsigned step) {
    return uint16_t(v.size() + edgeId * (n - 1) +
                    (from == out.edges[edgeId].a ? step : n - step) - 1);
  };
  for (auto [a, b, c, ab, bc, ca] : out.faces) {
    uint16_t grid[5][5];
    grid[0][0] = a;
    grid[n][0] = b;
    grid[0][n] = c;
    for (unsigned i = 1; i < n; ++i) {
      grid[i][0] = sample(ab, a, i);
      grid[0][i] = sample(ca, a, i);
      grid[n - i][i] = sample(bc, b, i);
      for (unsigned j = 1; i + j < n; ++j) {
        grid[i][j] = uint16_t(v.size() + out.attributes.size());
        if (!attributes(a, b, c, i, j))
          return false;
      }
    }
    // Wire PS identifies internal edges by the trailing inverted cells.
    for (unsigned j = 0; j < n; ++j)
      for (unsigned i = 0; i + j < n; ++i)
        out.indices.insert(out.indices.end(),
                           {grid[i][j], grid[i + 1][j], grid[i][j + 1]});
    for (unsigned j = 0; j + 1 < n; ++j)
      for (unsigned i = 0; i + j + 1 < n; ++i)
        out.indices.insert(
            out.indices.end(),
            {grid[i + 1][j], grid[i + 1][j + 1], grid[i][j + 1]});
  }
  out.vertices.assign(v.begin(), v.end());
  out.divisions = n;
  return true;
}

static float dot(const auto &a, const auto &b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static bool normalize(Vec3 &v) {
  float n = std::sqrt(dot(v, v));
  if (!std::isfinite(n) || n < 1e-6f)
    return false;
  for (auto &x : v)
    x /= n;
  return true;
}

static Vec3 unpack(uint32_t bits) {
  auto sn = [](int x, int scale) {
    return float(((x + scale) % (scale * 2)) - scale) / scale;
  };
  return {sn(bits & 1023, 512), sn((bits >> 10) & 2047, 1024),
          sn(bits >> 21, 1024)};
}

static uint32_t pack(Vec3 n) {
  auto sn = [](float x, int scale) {
    return uint32_t(std::clamp(int(std::round(x * scale)), -scale, scale - 1)) &
           (2 * scale - 1);
  };
  return sn(n[0], 512) | sn(n[1], 1024) << 10 | sn(n[2], 1024) << 21;
}

struct Posed {
  Vec3 position{}, normal{};
};

static bool skin(const Vertex &v, std::span<const Bone> bones, Posed &p) {
  auto normal = unpack(v.normal);
  double pos[3]{};
  double remaining = 1;
  for (int i = 0; i < 4; ++i) {
    if (v.bones[i] >= bones.size())
      return false;
    const auto &bone = bones[v.bones[i]];
    bool last = i == 3 || v.bones[i + 1] == 255;
    double weight = last ? remaining : v.weights[i];
    if (!(weight >= -0.00001 && weight <= 1.00001))
      return false;
    for (int j = 0; j < 3; ++j) {
      pos[j] += weight * (double(dot(bone[j], v.position)) + bone[j][3]);
      p.normal[j] += float(weight) * dot(bone[j], normal);
    }
    if (last)
      break;
    remaining -= weight;
  }
  for (int j = 0; j < 3; ++j)
    p.position[j] = float(pos[j]);
  return normalize(p.normal);
}

template <unsigned n>
static bool poseLevel(const Mesh &mesh, std::span<const Bone> bones,
                      std::vector<Vertex> &out) {
  if (bones.empty() || mesh.edges.empty())
    return false;
  // Encode posed samples relative to bone zero for the original shaders.
  const Bone &bone = bones.front();
  Vec3 cols[3];
  for (int i = 0; i < 3; ++i)
    cols[i] = {bone[0][i], bone[1][i], bone[2][i]};
  Vec3 inv[]{cross(cols[1], cols[2]), cross(cols[2], cols[0]),
             cross(cols[0], cols[1])};
  float det = dot(cols[0], inv[0]);
  if (!std::isfinite(det) || std::abs(det) < 1e-6f)
    return false;
  for (auto &row : inv)
    for (auto &x : row)
      x /= det;

  std::vector<Posed> corners(mesh.vertices.size());
  for (size_t i = 0; i < corners.size(); ++i)
    if (!skin(mesh.vertices[i], bones, corners[i]))
      return false;

  out.reserve(corners.size() + mesh.attributes.size());
  thread_local std::vector<Vec3> positions;
  positions.resize(corners.size());
  for (size_t i = 0; i < corners.size(); ++i)
    positions[i] = corners[i].position;
  size_t cursor = corners.size();
  auto emit = [&](uint16_t a, uint16_t b, uint16_t c, unsigned i, unsigned j,
                  Vec3 offset) {
    const unsigned h = n - i - j;
    auto interpolate = [&](float x, float y, float z) {
      return (h * x + i * y + j * z) / n;
    };
    Vec3 local, sum, target;
    for (int axis = 0; axis < 3; ++axis) {
      target[axis] =
          interpolate(corners[a].position[axis], corners[b].position[axis],
                      corners[c].position[axis]) +
          offset[axis];
      local[axis] = target[axis] - bone[axis][3];
      sum[axis] = h * corners[a].normal[axis] + i * corners[b].normal[axis] +
                  j * corners[c].normal[axis];
    }
    Vertex v{};
    v.position[3] = 1;
    v.weights[0] = 1;
    v.bones = {0, 255, 255, 255};
    Vec3 normal{};
    for (int j = 0; j < 3; ++j) {
      v.position[j] = dot(inv[j], local);
      normal[j] = dot(inv[j], sum);
    }
    if (!normalize(normal))
      return false;
    v.normal = pack(normal);
    Vec3 decoded;
    for (int j = 0; j < 3; ++j) {
      decoded[j] = dot(bone[j], v.position) + bone[j][3];
      if (!(std::abs(decoded[j] - target[j]) < 1e-5f))
        return false;
    }
    if (cursor < positions.size())
      positions[cursor] = decoded;
    else
      positions.push_back(decoded);
    if (cursor < out.size()) {
      out[cursor++].position = v.position;
      return true;
    }
    const auto &attr = mesh.attributes[cursor++ - corners.size()];
    v.color = attr.color;
    v.uv = attr.uv;
    out.push_back(v);
    return true;
  };

  // Evaluate the cubic PN patch as a displacement from the linear triangle.
  // Each delta is three times the control's offset from the linear third.
  struct Deltas {
    Vec3 from, to;
  };
  auto controls = [&](uint16_t a, uint16_t b, bool pinned) {
    Deltas d{};
    if (!pinned) {
      auto edge = difference(corners[b].position, corners[a].position);
      const auto &u = corners[a].normal, &v = corners[b].normal;
      float x = -dot(edge, u), y = dot(edge, v);
      for (int k = 0; k < 3; ++k) {
        d.from[k] = x * u[k];
        d.to[k] = y * v[k];
      }
    }
    return d;
  };
  auto curve = [](const Deltas &d, float u, float v, int k) {
    return (u * v) * (u * d.from[k] + v * d.to[k]);
  };
  // Flatten folds on both sides of a shared edge, including UV copies.
  std::vector<uint8_t> pinned(mesh.edges.size());
  out = mesh.vertices;
  // Pinning can propagate to neighbors. Captured locker poses need six passes.
  for (uint8_t pass = 0; pass < 8; ++pass) {
    auto straight = [&](const Edge &edge) {
      auto when = pinned[edge.group];
      return edge.straight || (when && when <= pass);
    };
    auto changed = [&](uint32_t id) {
      return pinned[mesh.edges[id].group] == pass;
    };
    cursor = corners.size();
    for (const auto &edge : mesh.edges) {
      if (pinned[edge.group] != pass) {
        cursor += n - 1;
        continue;
      }
      auto a = edge.a, b = edge.b;
      auto d = controls(a, b, straight(edge));
      for (unsigned i = 1; i < n; ++i) {
        Vec3 offset;
        for (int k = 0; k < 3; ++k)
          offset[k] = curve(d, float(n - i) / n, float(i) / n, k);
        if (!emit(a, b, a, i, 0, offset))
          return false;
      }
    }
    if (n > 2)
      for (auto [a, b, c, ab, bc, ca] : mesh.faces) {
        if (!changed(ab) && !changed(bc) && !changed(ca)) {
          cursor += (n - 1) * (n - 2) / 2;
          continue;
        }
        auto x = controls(a, b, straight(mesh.edges[ab]));
        auto y = controls(b, c, straight(mesh.edges[bc]));
        auto z = controls(c, a, straight(mesh.edges[ca]));
        Vec3 center;
        // 6 * (E + (E - V)/2 - V) for the cubic interior control.
        for (int k = 0; k < 3; ++k)
          center[k] = .5f * (x.from[k] + x.to[k] + y.from[k] + y.to[k] +
                             z.from[k] + z.to[k]);
        for (unsigned i = 1; i < n; ++i)
          for (unsigned j = 1; i + j < n; ++j) {
            float u = float(n - i - j) / n, v = float(i) / n, w = float(j) / n;
            Vec3 offset;
            for (int k = 0; k < 3; ++k)
              offset[k] = curve(x, u, v, k) + curve(y, v, w, k) +
                          curve(z, w, u, k) + u * v * w * center[k];
            if (!emit(a, b, c, i, j, offset))
              return false;
          }
      }
    auto area = [&](uint16_t a, uint16_t b, uint16_t c) {
      return cross(difference(positions[b], positions[a]),
                   difference(positions[c], positions[a]));
    };
    bool retry = false;
    const uint16_t *next = mesh.indices.data();
    for (auto [a, b, c, ab, bc, ca] : mesh.faces) {
      const auto *indices = next;
      next += 3 * n * n;
      if (pass && !changed(ab) && !changed(bc) && !changed(ca))
        continue;
      // Fully linear faces may already be degenerate in the source pose.
      if (straight(mesh.edges[ab]) && straight(mesh.edges[bc]) &&
          straight(mesh.edges[ca]))
        continue;
      auto source = area(a, b, c);
      for (unsigned i = 0; i < 3 * n * n; i += 3) {
        if (dot(source, area(indices[i], indices[i + 1], indices[i + 2])) > 0)
          continue;
        for (auto id : {ab, bc, ca})
          if (!straight(mesh.edges[id]))
            pinned[mesh.edges[id].group] = pass + 1;
        retry = true;
        break;
      }
    }
    if (!retry)
      return true;
  }
  // Bound pose cost and keep the stock draw if flattening did not converge.
  return false;
}

bool pose(const Mesh &mesh, std::span<const Bone> bones,
          std::vector<Vertex> &out) {
  switch (mesh.divisions) {
  case 2:
    return poseLevel<2>(mesh, bones, out);
  case 3:
    return poseLevel<3>(mesh, bones, out);
  case 4:
    return poseLevel<4>(mesh, bones, out);
  default:
    return false;
  }
}
} // namespace rrxx::subdivision
