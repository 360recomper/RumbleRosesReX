#pragma once

#include <array>
#include <cstdint>

namespace rrxx::freecam {
struct Pad {
  bool l3{}, r3{}, leftBumper{}, rightBumper{}, up{}, down{}, right{};
  float lx{}, ly{}, rx{}, ry{}, lt{}, rt{};
};

class Controls {
 public:
  void Poll(const Pad& pad, uint64_t nowMs);
  bool Active() const { return active_; }
  bool Frozen() const { return frozen_; }
  bool TakeReset();
  bool AllowTick();
  void Clear();

 private:
  bool active_{}, frozen_{}, reset_{}, step_{};
  bool chord_{}, l3_{}, r3_{}, right_{};
  uint64_t repeatAt_{};
};
}  // namespace rrxx::freecam
