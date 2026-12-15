#include "catalog.h"
#include "subdivision/cache.h"
#include "subdivision/live.h"
#include "subdivision/mesh.h"
#include "subdivision/selection.h"
#include "surfaces.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>

using namespace rrxx::subdivision;

static Vertex point(float x, float y) {
  Vertex v{};
  v.position = {x, y, 0, 1};
  v.weights = {1, 0, 0};
  v.bones = {0, 255, 255, 255};
  v.normal = 1023u << 21;
  return v;
}

static void strip_restart() {
  Vertex v[]{point(0, 0), point(1, 0), point(0, 1), point(1, 1),
             point(2, 0), point(3, 0), point(2, 1)};
  Mesh m;
  uint16_t s[]{0, 1, 2, 3, 65535, 4, 5, 6};
  assert(buildTopology(v, s, m));
  assert(m.indices.size() == 36 && m.edges.size() == 8);
  // Each child has positive signed area, even after the odd strip triangle.
  auto xy = [&](unsigned i, int axis) {
    if (i < 7)
      return v[i].position[axis];
    auto [a, b, straight, group] = m.edges.at(i - 7);
    return (v[a].position[axis] + v[b].position[axis]) * 0.5f;
  };
  for (size_t i = 0; i < 36; i += 3) {
    auto a = m.indices[i], b = m.indices[i + 1], c = m.indices[i + 2];
    assert((xy(b, 0) - xy(a, 0)) * (xy(c, 1) - xy(a, 1)) -
               (xy(c, 0) - xy(a, 0)) * (xy(b, 1) - xy(a, 1)) ==
           0.25f);
  }
  uint16_t repeat[]{0, 1, 1, 2, 3};
  assert(buildTopology(v, repeat, m) && m.indices.size() == 12);
  uint16_t flat[]{0, 1, 4};
  assert(!buildTopology(v, flat, m) && m.indices.empty());
  uint16_t bad[]{0, 1, 2, 7};
  assert(!buildTopology(v, bad, m) && m.indices.empty());
}

static void seam_and_border() {
  Vertex v[]{point(0, 0), point(1, 0), point(0, 1),
             point(1, 0), point(0, 0), point(0, -1)};
  v[3].uv[0] = v[4].uv[0] = 0x3c00;
  uint16_t s[]{0, 1, 2, 65535, 3, 4, 5};
  Mesh m;
  assert(buildTopology(v, s, m) && m.edges.size() == 6);
  for (auto e : m.edges)
    assert(e.straight == (e.b == 2 || e.b == 5));
  v[3].normal++;
  assert(buildTopology(v, s, m));
  for (auto e : m.edges)
    assert(e.straight);
  v[3].normal--;
  uint16_t ambiguous[]{0, 1, 2, 65535, 3, 4, 5, 65535, 0, 1, 2};
  assert(buildTopology(v, ambiguous, m));
  for (auto e : m.edges)
    assert(e.straight);
}

static void posed_edge() {
  Vertex v[]{point(0, 0), point(1, 0), point(0, 1),
             point(1, 0), point(0, 0), point(0, -1)};
  v[3].uv[0] = v[4].uv[0] = 0x3c00;
  v[0].uv[1] = 0x3c00;
  v[1].color[0] = 255;
  uint16_t s[]{0, 1, 2, 65535, 3, 4, 5};
  Mesh m;
  Bone identity{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}};
  Bone palette[]{identity, identity};
  std::vector<Vertex> result;
  assert(buildTopology(v, s, m) && pose(m, palette, result));
  assert(result[6].position[0] == .5f && result[6].position[1] == 0);
  assert(result[6].uv[0] == 0 && result[9].uv[0] == 0x3c00 &&
         result[6].uv[1] == 0x3800);
  assert(result[6].color[0] == 128 && result[6].normal == v[0].normal);
  v[0].normal = v[4].normal = 662u | (724u << 10);
  v[1].normal = v[3].normal = 362u | (724u << 10);
  assert(buildTopology(v, s, m) && pose(m, palette, result));
  assert(std::memcmp(v, result.data(), sizeof v) == 0);
  assert(result[6].position[0] == .5f &&
         std::abs(result[6].position[1] - .125f) < 1e-6);
  assert(result[9].position == result[6].position);
  assert(result[7].position[1] == .5f);
  palette[1][0][3] = 4;
  for (auto &p : m.vertices) {
    p.weights = {.25f, 0, 0};
    p.bones = {0, 1, 255, 255};
  }
  assert(pose(m, palette, result) && result[6].position[0] == 3.5f);
  auto shadow = result;
  std::swap(palette[0], palette[1]);
  for (auto &p : m.vertices)
    p.bones = {1, 0, 255, 255};
  assert(pose(m, palette, result));
  assert(std::abs(result[6].position[0] + 4 - shadow[6].position[0]) < 1e-5);
  m.vertices[0].bones[0] = 3;
  assert(!pose(m, palette, result));
  m.vertices[0].bones[0] = 1;
  m.vertices[0].normal = 512;
  m.vertices[1].normal = 511;
  assert(!pose(m, palette, result));
  m.vertices[0].normal = 511;
  palette[0][0][0] = NAN;
  assert(!pose(m, palette, result));
  palette[0] = {};
  assert(!pose(m, palette, result));
}

static void curved_grid() {
  Vertex v[]{point(0, 0), point(1, 0), point(0, 1),
             point(1, 0), point(0, 0), point(0, -1)};
  uint16_t s[]{0, 1, 2, 65535, 3, 4, 5, 5};
  Bone bones[]{{{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}}}};
  Mesh m;
  std::vector<Vertex> out;
  for (int level : {-1, 0, 1, 5}) {
    assert(effectiveLevel(level) == 2);
    assert(!buildTopology(v, s, m, level));
  }
  v[1].uv[0] = 0x3c00; // 1
  v[2].uv[0] = 0x4000; // 2
  v[2].color[3] = 255;
  for (unsigned n : {2u, 3u, 4u}) {
    assert(buildTopology({v, 3}, {s, 3}, m, n) && pose(m, bones, out));
    if (n > 2) {
      const auto &firstInterior = out.at(3 * n);
      assert(firstInterior.uv[0] == (n == 3 ? 0x3c00 : 0x3a00));
      assert(firstInterior.color[3] == (n == 3 ? 85 : 64));
    }
    assert(out.size() == (n + 1) * (n + 2) / 2 &&
           m.indices.size() == 3 * n * n);
    assert(std::memcmp(out.data(), v, 3 * sizeof(Vertex)) == 0);
    for (size_t i = 0; i < m.indices.size(); i += 3) {
      auto a = out.at(m.indices[i]).position,
           b = out.at(m.indices[i + 1]).position,
           c = out.at(m.indices[i + 2]).position;
      assert(std::abs((b[0] - a[0]) * (c[1] - a[1]) -
                      (b[1] - a[1]) * (c[0] - a[0]) - 1.f / (n * n)) < 1e-6);
    }
  }
  v[0].normal = v[4].normal = 662u | (724u << 10);
  v[1].normal = v[3].normal = 362u | (724u << 10);
  v[3].uv[0] = v[4].uv[0] = 0x3c00;
  assert(buildTopology(v, s, m, 4) && pose(m, bones, out));
  assert(std::abs(out[6].position[1] - .09375f) < 1e-6);
  assert(out[6].position == out[17].position && out[6].uv[0] != out[17].uv[0]);
  // A narrow face must constrain both copies of its curved UV seam.
  v[2] = point(.5f, .01f);
  for (unsigned n : {2u, 3u, 4u}) {
    assert(buildTopology(v, s, m, n) && pose(m, bones, out));
    for (unsigned i = 1; i < n; ++i)
      assert(out[5 + i].position == out[5 + 4 * (n - 1) + 1 - i].position);
    for (size_t i = 0; i < m.indices.size(); i += 3) {
      auto a = out.at(m.indices[i]).position,
           b = out.at(m.indices[i + 1]).position,
           c = out.at(m.indices[i + 2]).position;
      assert((b[0] - a[0]) * (c[1] - a[1]) > (b[1] - a[1]) * (c[0] - a[0]));
    }
  }
  v[2].uv[0] = 0x7e00; // NaN
  assert(!buildTopology(v, s, m, 4));
  assert(!m.divisions && m.faces.size() == 2 && !pose(m, bones, out));
  v[2].uv[0] = 0;
  std::vector<uint16_t> many;
  // A long strip with distinct sides exceeds the 16-bit vertex budget at 4x.
  std::vector<Vertex> points;
  for (int i = 0; i < 509; ++i)
    points.push_back(point(i, i * i));
  for (int stride = 1; stride <= 59; stride += 2) {
    for (int i = 0; i < 509; ++i)
      many.push_back((i * stride) % 509);
    many.push_back(65535);
  }
  assert(buildTopology(points, many, m, 2));
  auto original = m.faces.size();
  assert(!buildTopology(points, many, m, 4));
  Frame frame;
  frame.settings.stats = Stats::Full;
  frame.settings.divisions = 4;
  TopologyCache<int, int, 1> cache;
  Geometry overflow{0, 0, Layer::Body};
  int attempts = 0;
  auto expand = [&](Mesh &m) {
    ++attempts;
    return buildTopology(points, many, m, 4);
  };
  for (int pass = 0; pass < 2; ++pass) {
    assert(!cache.prepare({1, 2, 509, uint32_t(many.size())}, frame, overflow,
                          expand));
    assert(overflow.original == original);
  }
  assert(attempts == 1);
  frame.note(overflow);
  assert(frame.counts.body.original == original);
  assert(frame.counts.body.rendered == original);
  // The only cache entry is pinned. This smaller strip would normally fit.
  Geometry pinned{0, 0, Layer::Clothing};
  assert(!cache.prepare({2, 3, 3, 3}, frame, pinned, [&](Mesh &m) {
    return buildTopology({v, 3}, {s, 3}, m, 4);
  }));
  frame.note(pinned);
  assert(frame.counts.clothing.original == 1);
  assert(frame.counts.clothing.rendered == 1);
}

static void toggle_input() {
  assert(acceptsToggle(true, false, true));
  assert(!acceptsToggle(true, true, true));
  assert(!acceptsToggle(false, false, true));
  assert(!acceptsToggle(true, false, false));
}

static void live_comparison() {
  constexpr auto mainVS = 0xF06CDB4D1AD68249ULL;
  assert(wrestlerDraw(previewVS, weightedLayout, 512 * 44, 1140));
  assert(wrestlerDraw(mainVS, weightedLayout, 178 * 44, 377));
  assert(!wrestlerDraw(mainVS, weightedLayout, 178 * 44, 426)); // corner pad
  assert(!wrestlerDraw(mainVS, 0, 261 * 32, 417));              // rope
  assert(!wrestlerDraw(0x2750860202D15141ULL, weightedLayout, 178 * 44, 377));
  for (int scale : {1, 3}) {
    auto pixels = [=](int size) { return size * scale; };
    assert(sceneTarget(1280 * scale, 720 * scale, pixels));
    assert(!sceneTarget(1120 * scale, 1120 * scale, pixels));
  }
  FrameRate rate;
  assert(rate.sample(100, 10.0) < 0);
  assert(rate.sample(110, 10.25) < 0);
  assert(rate.sample(130, 10.5) == 60);
  assert(rate.sample(130, 10.6) == 60);
  assert(rate.sample(130, 11.0) == 0);
  assert(rate.sample(145, 11.5) == 30);
  Settings prefs{};
  assert(!prefs.active() && prefs.body && prefs.clothing);
  assert(!prefs.triangles());
  prefs.stats = Stats::FPS;
  assert(!prefs.triangles());
  prefs.enabled = true;
  prefs.clothing = false;
  assert(prefs.needsGeometry(Layer::Body, true));
  assert(!prefs.needsGeometry(Layer::Clothing, false));
  prefs.enabled = false;
  prefs.stats = Stats::Full;
  assert(prefs.triangles() && !prefs.active());
  assert(prefs.needsGeometry(Layer::Clothing, false));
  assert(!prefs.needsGeometry(Layer::Clothing, true));
  assert(!prefs.needsGeometry(Layer::Unknown, false));
  for (bool body : {false, true})
    for (bool clothing : {false, true}) {
      prefs.body = body;
      prefs.clothing = clothing;
      for (bool enabled : {true, false, true}) {
        prefs.enabled = enabled;
        assert(prefs.active() == (enabled && (body || clothing)));
        assert(prefs.selected(Layer::Body) == (enabled && body));
        assert(prefs.selected(Layer::Clothing) == (enabled && clothing));
        assert(!prefs.selected(Layer::Unknown));
      }
    }
  Frame frame;
  int reads = 0;
  auto settings = [&] {
    ++reads;
    return Settings{.enabled = reads == 1,
                    .clothing = reads == 2,
                    .divisions = reads == 1 ? 2u : 4u,
                    .mode = 2,
                    .stats = Stats::Full};
  };
  frame.begin(10, settings);
  assert(frame.settings.enabled && frame.wire(true, true) == 2);
  assert(!frame.wire(false, true) && !frame.wire(true, false));
  frame.begin(10, settings);
  assert(frame.settings.enabled && reads == 1);
  assert(!frame.settings.clothing && frame.settings.divisions == 2);
  frame.note({12, 144, Layer::Body});
  frame.note({4, 192, Layer::Clothing});
  frame.note({19, 0, Layer::Unknown});
  assert(frame.counts.clothing.original == 4 &&
         frame.counts.clothing.rendered == 64);
  frame.note({3, 0, Layer::Body});
  assert(frame.counts.body.original == 15 && frame.counts.body.rendered == 51);
  frame.begin(11, settings);
  assert(!frame.settings.enabled && reads == 2 &&
         frame.counts.body.rendered == 0);
  assert(frame.settings.clothing && frame.settings.divisions == 4 &&
         frame.counts.clothing.original == 0);
  frame.settings.scene = true;
  frame.settings.mode = 1;
  assert(frame.wire(false, true) == 1 && !frame.wire(false, false));

  int active = 7, calls = 0;
  auto bind = [&](int p) { active = p; };
  auto draw = [&] { calls = calls * 10 + active; };
  submit(2, 7, 9, bind, draw);
  assert(calls == 79 && active == 7);
  calls = 0;
  submit(1, 7, 9, bind, draw);
  assert(calls == 9 && active == 7);
  calls = 0;
  submit(1, 7, 0, bind, draw);
  assert(calls == 7 && active == 7);
}
static void layer_selection() {
  // Material runs in fixture order, independent of the old layer labels.
  static_assert(std::size(approved) + std::size(additional) == 119);
  struct Run {
    std::string_view name;
    uint32_t family, count;
  };
  const Run materials[] = {
      {"0000krc00", 6, 5}, {"0000udc00", 6, 2}, {"0000mmc00", 6, 1},
      {"0000udc00", 6, 2}, {"0000mmc00", 6, 1}, {"1000mmc00", 6, 2},
      {"1000udc00", 6, 3}, {"1000krc00", 6, 4}, {"1000udc00", 6, 3},
      {"0000fkc00", 6, 3}, {"0000brr00", 6, 1}, {"0000brl00", 6, 1},
      {"0000brr00", 6, 1}, {"0000brl00", 6, 1}, {"0000zbc00", 6, 4},
      {"0000btc00", 6, 6}, {"0000gbr01", 6, 1}, {"0000gbl01", 6, 1},
      {"0000gbc00", 6, 2}, {"0000gbc02", 6, 2}, {"0000gbr01", 6, 1},
      {"0000gbl01", 6, 1}, {"1000btc00", 0, 1}, {"1000zbc02", 0, 2},
      {"1000prc00", 0, 2}, {"1000gbc00", 0, 3}, {"1000fk00", 0, 7},
      {"1000btc00", 0, 1}, {"1000zbl00", 0, 2}, {"1000zbr00", 0, 2},
      {"1000zbl00", 0, 2}, {"1000zbr00", 0, 2}, {"1000zbl00", 0, 1},
      {"1000zbr00", 0, 1}, {"1000pt00", 0, 1}, {"0000krc00", 6, 4},
      {"0000udc00", 6, 2}, {"0000mmc00", 6, 1}, {"0000udc00", 6, 2},
      {"0000mmc00", 6, 1}, {"0000fkc01", 0, 6}, {"0000fkc00", 2, 5},
      {"0000fkc01", 2, 10}, {"0000fkl02", 2, 3}, {"0000fkr02", 2, 3},
      {"0000fkc01", 2, 2}, {"0000fkl02", 2, 1}, {"0000fkr02", 2, 1},
      {"0000fkc00", 2, 3},
  };
  unsigned index = 0;
  for (auto run : materials) {
    auto s = decodeSurface({run.name, run.family, 6, 3});
    for (unsigned i = 0; i < run.count; ++i, ++index) {
      assert(index < 119);
      auto p = index < std::size(approved)
                   ? Piece{approved[index], Layer::Body, skinPS, previewPS}
                   : additional[index - std::size(approved)];
      DrawKey d{shadowVS, 0x0BCE377582B32740ULL, 6, 0, 2, 44, true, p.mesh};
      assert(classify(d, s) == p.layer);
      d.ps = p.color;
      assert(classify(d, s) == Layer::Unknown);
      d.vs = matchVS;
      assert(classify(d, s) == p.layer);
      d.vs = previewVS;
      d.ps = p.preview;
      assert(classify(d, s) == p.layer);
    }
  }
  assert(index == 119);
}

static void admission_and_fallback() {
  assert(supportedIndices(0x1fffffffu));
  for (uint32_t mode = 1; mode < 8; ++mode)
    assert(!supportedIndices(mode << 29));
  DrawKey draw{0x2750860202D15141ULL,
               0x0BCE377582B32740ULL,
               6,
               0,
               2,
               44,
               true,
               {0x7aed0f163c6a7fc5ULL, 0x2415503ec4e79ce0ULL, 512, 1140}};
  auto eligible = [](bool enabled, const DrawKey &key) {
    return enabled && classify(key, decodeSurface({"0000krc00", 6, 6, 3})) == Layer::Body;
  };
  assert(eligible(true, draw) && !eligible(false, draw));
  draw.vs = 0xF06CDB4D1AD68249ULL;
  assert(!eligible(true, draw));
  draw.ps = 0xD523B0923EC157A5ULL;
  assert(eligible(true, draw));
  auto reject = [&](auto change) {
    auto copy = draw;
    change(copy);
    assert(!eligible(true, copy));
  };
  reject([](auto &d) { d.layout = false; });
  reject([](auto &d) { d.stride = 32; });
  reject([](auto &d) { d.base = 1; });
  reject([](auto &d) { d.width = 4; });
  reject([](auto &d) { d.primitive = 4; });
  reject([](auto &d) { d.mesh.vertexCount = 513; });
  reject([](auto &d) { d.mesh.vertexCount = 2; });
  reject([](auto &d) { d.mesh.indexCount = 16001; });
  reject([](auto &d) { d.mesh.indexCount = 2; });
  draw.mesh.vertices ^= 1;
  draw.mesh.indices ^= 1;
  assert(eligible(true, draw));
  struct Upload {
    int memory;
  };
  int bound = 0;
  auto bind = [&](Upload v, Upload i) { bound = v.memory + i.memory; };
  assert(!bindReplacement(Upload{1}, Upload{0}, bind) && bound == 0);
  assert(!bindReplacement(Upload{0}, Upload{1}, bind) && bound == 0);
  assert(bindReplacement(Upload{1}, Upload{2}, bind) && bound == 3);
  for (int fail : {0, 1, 2}) {
    int uploads = 0;
    struct Pair {
      Upload v, i;
    };
    FrameUpload<Pair, int> pair{};
    auto allocate = [&]() {
      ++uploads;
      return Pair{{1}, {uploads == fail ? 0 : 2}};
    };
    for (int pass = 0; pass < 2; ++pass) {
      auto &data = pair.get(5, 1, 22, allocate);
      assert(bindReplacement(data.v, data.i, bind) == (fail != 1));
    }
    assert(uploads == 1);
    pair.get(5, 1, 23, allocate);
    auto &again = pair.get(5, 1, 22, allocate);
    assert(uploads == 2 &&
           bindReplacement(again.v, again.i, bind) == (fail != 1));
    pair.get(5, 2, 23, allocate);
    pair.get(6, 2, 23, allocate);
    assert(uploads == 4);
  }
  draw.ps = 0;
  assert(!eligible(true, draw));
}

static void palette_identity() {
  Vertex v[]{point(0, 0), point(1, 0), point(0, 1)};
  v[0].bones = {0, 2, 255, 255};
  uint16_t strip[]{0, 1, 2};
  Mesh mesh;
  assert(buildTopology(v, strip, mesh));
  Palette input{}, shadow, color;
  auto read = [&](unsigned i, unsigned j, unsigned c) {
    assert(i < 3);
    return input[i][j][c];
  };
  assert(!readPalette(mesh, 2, shadow, read));
  assert(readPalette(mesh, 3, shadow, read));
  input[3][0][0] = 9;
  input[59][0][0] = 42;
  assert(readPalette(mesh, 6, color, read) && color == shadow);
  input[2][0][0] = 1;
  assert(readPalette(mesh, 3, color, read) && color != shadow);
  input[2][0][0] = 0;
  input[0][0][0] = 1;
  assert(readPalette(mesh, 3, color, read) && color != shadow);
  v[0].bones[1] = 60;
  assert(buildTopology(v, strip, mesh));
  assert(!readPalette(mesh, 61, color, read));
}

static void topology_identity() {
  Fingerprint a{1, 2, 3, 4};
  for (auto b : {Fingerprint{2, 2, 3, 4}, Fingerprint{1, 3, 3, 4},
                 Fingerprint{1, 2, 4, 4}, Fingerprint{1, 2, 3, 5}}) {
    TopologyCache<int, int, 2> cache;
    auto *x = cache.acquire(a, 2, 7);
    assert(x && cache.acquire(a, 2, 7) == x);
    x->mesh.divisions = 2;
    assert(x->uploads.get(7, 1, 10, [] { return 1; }) == 1);
    auto *y = cache.acquire(b, 2, 7);
    assert(y && y != x);
    assert(!cache.acquire(a, 4, 7));
    assert(cache.acquire(a, 2, 7) == x);
    assert(cache.acquire(b, 2, 8) == y);
    auto *z = cache.acquire(a, 4, 8);
    assert(z == x && !z->mesh.divisions && z->uploads.entries.empty());
  }
}

static void fighter_totals() {
  for (unsigned n : {2u, 3u, 4u}) {
    for (unsigned body : {5134u, 4916u}) {
      Frame frame;
      frame.note({body, 3 * body * n * n, Layer::Body});
      frame.note({100, 300, Layer::Unknown});
      frame.note({50, 0, Layer::Clothing});
      assert(frame.counts.body.original == body);
      assert(frame.counts.body.rendered == body * n * n);
      assert(frame.counts.clothing.original == 50);
      assert(frame.counts.clothing.rendered == 50);
    }
  }
}

int main() {
  palette_identity();
  fighter_totals();
  topology_identity();
  surface_selection();
  admission_and_fallback();
  layer_selection();
  live_comparison();
  toggle_input();
  strip_restart();
  seam_and_border();
  posed_edge();
  curved_grid();
}
