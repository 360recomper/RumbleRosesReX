#pragma once

#include <cstdint>

namespace rrxx::loading {

constexpr uint32_t workerDelay(uint32_t ms, bool enabled, bool active) {
  return enabled && active && ms == 16 ? 1 : ms;
}

}  // namespace rrxx::loading
