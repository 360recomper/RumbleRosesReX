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
  };
  std::array<Entry, Capacity> entries{};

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
