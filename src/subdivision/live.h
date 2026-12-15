#pragma once
#include <cstdint>
#include <utility>
#include <vector>

namespace rrxx::subdivision {
enum class Layer { Unknown, Body, Clothing };
inline constexpr uint64_t weightedLayout = 0x6F9FCE591EB5663CULL;
inline bool wrestlerDraw(uint64_t vs, uint64_t declaration,
                         uint32_t vertexBytes, uint32_t count) {
  // Ropes lack weights. The twelve corner pads share the weighted layout.
  const bool pad = count == 426 && vertexBytes / 44 == 178;
  return (vs == 0xF06CDB4D1AD68249ULL || vs == 0x65E5452FFA5CCD74ULL) &&
         declaration == weightedLayout && !pad;
}

inline bool sceneTarget(uint32_t width, uint32_t height, auto pixels) {
  return width == uint32_t(pixels(1280)) && height == uint32_t(pixels(720));
}

inline bool acceptsToggle(bool native, bool repeat, bool focused) {
  return native && !repeat && focused;
}

enum class Stats { Off, FPS, Full };

// Overlay redraws can repeat a presented game frame.
struct FrameRate {
  uint64_t frame = 0;
  double start = -1, fps = -1;
  double sample(uint64_t presented, double now) {
    if (start < 0 || now - start >= 0.5) {
      if (start >= 0)
        fps = double(presented - frame) / (now - start);
      frame = presented;
      start = now;
    }
    return fps;
  }
};

struct Settings {
  bool enabled = false;
  bool body = true, clothing = true;
  unsigned divisions = 2;
  int mode = 0; // 0 solid, 1 wire, 2 overlay
  bool scene = false;
  Stats stats = Stats::Off;

  bool triangles() const { return stats == Stats::Full; }
  bool active() const { return enabled && (body || clothing); }
  bool selected(Layer layer) const {
    return enabled && ((layer == Layer::Body && body) ||
                       (layer == Layer::Clothing && clothing));
  }
  bool needsGeometry(Layer layer, bool shadow) const {
    return layer != Layer::Unknown &&
           (selected(layer) || (triangles() && !shadow));
  }
};

struct Geometry {
  uint32_t original = 0, indices = 0;
  Layer layer = Layer::Unknown;
};
struct Counts {
  uint32_t original = 0, rendered = 0;
};

struct Totals {
  Counts body, clothing;
};

// A failed allocation is also a result. Keep identical shadow and color
// submissions on the same geometry until the frame or upload arena changes.
template <class Data, class Pose> struct FrameUpload {
  uint64_t frame = UINT64_MAX, epoch = UINT64_MAX;
  std::vector<std::pair<Pose, Data>> entries;
  const Data &get(uint64_t id, uint64_t arena, const Pose &current,
                  auto allocate) {
    if (frame != id || epoch != arena) {
      frame = id;
      epoch = arena;
      entries.clear();
    }
    for (const auto &[pose, data] : entries)
      if (pose == current)
        return data;
    return entries.emplace_back(current, allocate()).second;
  }
};

struct Frame {
  uint64_t number = UINT64_MAX;
  Settings settings{};
  Totals counts{};

  // One snapshot for both the shadow and color draws, even during a toggle.
  void begin(uint64_t id, auto read) {
    if (number != id) {
      number = id;
      settings = read();
      counts = {};
    }
  }

  int wire(bool wrestler, bool sceneDraw) const {
    return sceneDraw && (wrestler || settings.scene) ? settings.mode : 0;
  }

  void note(Geometry g) {
    if (g.layer == Layer::Unknown)
      return;
    auto &layer = g.layer == Layer::Body ? counts.body : counts.clothing;
    layer.original += g.original;
    layer.rendered += g.indices ? g.indices / 3 : g.original;
  }
};

inline void submit(int mode, auto original, auto wire, auto bind, auto draw) {
  if (!wire || mode != 1)
    draw();
  if (wire && mode) {
    bind(wire);
    draw();
    bind(original);
  }
}
} // namespace rrxx::subdivision
