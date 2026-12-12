#include "free_camera.h"

#include <utility>

namespace rrxx::freecam {
void Controls::Clear() {
  *this = {};
  chord_ = right_ = true;  // Require release before rearming.
}

void Controls::Poll(const Pad& pad, uint64_t nowMs) {
  if (!chord_) {
    if (pad.l3 && pad.r3) {
      active_ = !active_;
      reset_ = false;
      chord_ = true;
    } else {
      if (l3_ && !pad.l3) {
        frozen_ = !frozen_;
        step_ = false;
        repeatAt_ = 0;
      }
      if (active_ && r3_ && !pad.r3) reset_ = true;
    }
  }
  if (!pad.l3 && !pad.r3) chord_ = false;
  l3_ = pad.l3;
  r3_ = pad.r3;

  if (!pad.right || !frozen_) {
    repeatAt_ = 0;
  } else if (!right_ || (repeatAt_ && nowMs >= repeatAt_)) {
    step_ = true;
    repeatAt_ = nowMs + (right_ ? 100 : 350);
  }
  right_ = pad.right;
}

bool Controls::AllowTick() {
  return !frozen_ || std::exchange(step_, false);
}

bool Controls::TakeReset() {
  return std::exchange(reset_, false);
}
}  // namespace rrxx::freecam
