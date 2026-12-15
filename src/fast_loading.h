#pragma once

#include <cstdint>

namespace rrxx::loading {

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

constexpr bool coordinatorReady(uint32_t before, uint32_t after) {
  return after == before + 1 && (before == 0 || before == 1 || before == 3 ||
                                 before == 4 || before == 9);
}

}  // namespace rrxx::loading
