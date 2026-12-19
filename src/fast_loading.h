#pragma once

#include <cstdint>

namespace rrxx::loading {

inline constexpr bool fast_io_worker = true;
inline constexpr bool fast_locker_load = true;
inline constexpr bool fast_bpe = true;

constexpr uint32_t workerDelay(uint32_t ms, bool enabled, bool active) {
  return enabled && active && ms == 16 ? 1 : ms;
}

template <class Step>
unsigned drain(unsigned limit, Step step) {
  unsigned calls = 0;
  while (calls < limit) {
    ++calls;
    if (!step()) break;
  }
  return calls;
}

// States 8/9 wait on file work, 20 on render callbacks. Leave both to the next tick.
constexpr bool partReady(uint32_t before, uint32_t after) {
  return before != after && (after == 11 || after == 12 || after == 13 || after == 16);
}

// A scan can skip entries. Byte swap, adjustment and swap back stay in order.
constexpr bool textureReady(uint32_t index, uint32_t phase, uint32_t nextIndex, uint32_t nextPhase) {
  switch (phase) {
    case 0: return nextIndex >= index && nextPhase == 1;
    case 1:
    case 2: return nextIndex == index && nextPhase == phase + 1;
    case 3: return nextIndex > index && nextIndex == index + 1 && nextPhase == 0;
    default: return false;
  }
}

constexpr bool coordinatorReady(uint32_t before, uint32_t after) {
  return after == before + 1 && (before == 0 || before == 1 || before == 3 ||
                                 before == 4 || before == 9);
}

}  // namespace rrxx::loading
