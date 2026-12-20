#pragma once

#include <cstdint>

namespace rrxx::fence {

struct Sites {
  uint32_t swap, current, prior, retry;

  constexpr bool frameFence(uint64_t caller, uint32_t reason) const {
    return reason == 15 && (caller == current || caller == prior);
  }
};

inline constexpr Sites baseSites{0x82080A98, 0x8206F0F0, 0x8206F100, 0x8206ED48};
inline constexpr Sites tu2Sites{0x82080BD0, 0x8206F230, 0x8206F240, 0x8206EE88};

}  // namespace rrxx::fence
