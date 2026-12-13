#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace rrxx::sliders {

struct Range {
  int32_t low, high;
  constexpr bool operator==(const Range&) const = default;
};

inline constexpr Range Unbounded{INT32_MIN, INT32_MAX};

// The widget subtracts its endpoints in signed 32-bit arithmetic.
constexpr Range Expand(Range bar, int32_t value) {
  if (bar.low < value && value < bar.high) return bar;
  const auto low = int32_t(std::max<int64_t>(INT32_MIN, int64_t(value) - 50));
  const auto high = int32_t(std::min<int64_t>(INT32_MAX, int64_t(value) + 50));
  bar = {std::min(bar.low, low), std::max(bar.high, high)};
  if (int64_t(bar.high) - bar.low > INT32_MAX) return {low, high};
  return bar;
}

constexpr std::optional<Range> Limits(bool unlock, bool extended) {
  if (extended) return Unbounded;
  if (unlock) return Range{0, 100};
  return std::nullopt;
}

constexpr std::optional<Range> HeightLimits(bool unlock, bool extended) {
  if (extended) return Range{155, 190};
  if (unlock) return Range{165, 180};
  return std::nullopt;
}

// Stock input checks only the boundary in the direction of travel.
constexpr int32_t Step(int32_t current, int32_t next, Range limits) {
  if (limits == Unbounded) {
    if ((current == INT32_MIN && next == INT32_MAX) ||
        (current == INT32_MAX && next == INT32_MIN)) return current;
    return next;
  }
  const auto [low, high] = limits;
  if (low <= high && (current < low || current > high)) {
    return std::clamp(next, low, high);
  }
  return next;
}

constexpr bool Extrapolate(bool enabled, int32_t percent) {
  return enabled && (percent < 0 || percent > 100);
}

inline bool ExtrapolateRemap(uint32_t channel, double factor) {
  return channel >= 1 && channel <= 5 && std::isfinite(factor) && (factor < 0 || factor > 1);
}

constexpr uint8_t Channel(double value) {
  return static_cast<uint8_t>(std::clamp(value, 0.0, 255.0));
}

struct StatInputs {
  int32_t kg, mean;
};

constexpr StatInputs ForStats(int32_t kg, int32_t mean) {
  // Only the downstream stat arguments must fit unsigned bytes.
  return {std::clamp(kg, 37, 255), std::clamp(mean, 0, 255)};
}

}  // namespace rrxx::sliders
