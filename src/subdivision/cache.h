#pragma once
#include "mesh.h"
#include "surface.h"

namespace rrxx::subdivision {
template <class Data, class Pose, size_t Capacity> struct TopologyCache {
  struct Entry {
    Fingerprint key{};
    unsigned divisions = 0;
    uint64_t frame = 0;
    Mesh mesh;
    FrameUpload<Data, Pose> uploads;
    bool failed = false;
  };
  std::array<Entry, Capacity> entries{};

  Entry *prepare(const Fingerprint &key, const Frame &frame, Geometry &draw,
                 auto build) {
    auto *entry = acquire(key, frame.settings.divisions, frame.number);
    if (!entry && !frame.settings.triangles())
      return nullptr;
    // Full stats still need validated stock faces when expansion cannot fit.
    Mesh scratch;
    Mesh &mesh = entry ? entry->mesh : scratch;
    // The topology depends only on the content key and division level.
    if (!mesh.divisions && !(entry && entry->failed)) {
      bool built = build(mesh);
      if (entry)
        entry->failed = !built;
    }
    draw.original = uint32_t(mesh.faces.size());
    return mesh.divisions ? entry : nullptr;
  }

  Entry *acquire(const Fingerprint &key, unsigned divisions, uint64_t frame) {
    Entry *victim = nullptr;
    for (auto &e : entries) {
      if (!e.divisions) {
        victim = &e;
        break;
      }
      if (e.key == key && e.divisions == divisions) {
        e.frame = frame;
        return &e;
      }
      // Keep both successful and failed uploads until the last pass.
      if (e.frame != frame && (!victim || e.frame < victim->frame))
        victim = &e;
    }
    if (victim)
      *victim = Entry{key, divisions, frame, {}, {}};
    return victim;
  }
};
} // namespace rrxx::subdivision
