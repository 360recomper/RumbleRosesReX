#pragma once

#include <cstdint>
#include <iterator>
#include <cstring>
#include <memory>
#include <numeric>
#include <span>

namespace rrxx::loading {

// Scratch is private to this attempt. Only a fully decoded stream may reach guest memory.
inline bool decodeBpe(std::span<const uint8_t> payload, std::span<uint8_t> scratch) {
  size_t written = 0;
  while (written < scratch.size()) {
    uint8_t left[256], right[256]{};
    std::iota(std::begin(left), std::end(left), 0);
    unsigned index = 0;
    while (index < 256) {
      if (payload.empty()) return false;
      const unsigned control = payload.front();
      payload = payload.subspan(1);
      if (control > 127) {
        index += control - 127;
        if (index == 256) break;
      }
      const unsigned count = control > 127 ? 1 : control + 1;
      if (index + count > 256) return false;
      for (unsigned i = 0; i < count; ++i, ++index) {
        if (payload.empty()) return false;
        left[index] = payload.front();
        payload = payload.subspan(1);
        if (left[index] != index) {
          if (payload.empty()) return false;
          right[index] = payload.front();
          payload = payload.subspan(1);
        }
      }
    }

    if (payload.size() < 2) return false;
    const size_t count = payload[0] | (payload[1] << 8);
    payload = payload.subspan(2);
    if (!count || count > payload.size() || count > scratch.size() - written) return false;

    // Check both children before expansion. A right-recursive cycle need never fill the stack.
    enum Visit : uint8_t { unseen, active, done };
    Visit state[256]{};
    auto valid = [&](auto& self, uint8_t symbol) -> bool {
      if (left[symbol] == symbol || state[symbol] == done) return true;
      if (state[symbol] == active) return false;
      state[symbol] = active;
      if (!self(self, left[symbol]) || !self(self, right[symbol])) return false;
      state[symbol] = done;
      return true;
    };
    for (unsigned i = 0; i < 256; ++i) {
      if (!valid(valid, static_cast<uint8_t>(i))) return false;
    }

    uint8_t stack[256];
    for (uint8_t symbol : payload.first(count)) {
      unsigned depth = 0;
      for (;;) {
        while (left[symbol] != symbol) {
          if (depth == sizeof(stack)) return false;
          stack[depth++] = right[symbol];
          symbol = left[symbol];
        }
        if (written == scratch.size()) return false;
        scratch[written++] = symbol;
        if (!depth) break;
        symbol = stack[--depth];
      }
    }
    payload = payload.subspan(count);
  }
  return payload.empty();
}

inline uint32_t little32(const uint8_t* p) {
  return p[0] | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

enum class Result { fallback, invalid, success };

inline bool finishAsset(uint64_t& r3, Result result) {
  if (result == Result::fallback) return false;
  r3 = result == Result::success;
  return true;
}

// PACH stores directory size separately from the allocation that contains its entries.
inline std::span<const uint8_t> assetEntry(std::span<const uint8_t> data, uint32_t directory,
                                           uint32_t index, uint32_t offset) {
  if (data.size() < 8 || directory > data.size()) return {};
  if (std::memcmp(data.data(), "PACH", 4) != 0) {
    if (index || offset) return {};
    return data.first(directory);
  }
  const uint64_t count = little32(data.data() + 4);
  if (index >= count || 8 + count * 12 != directory) return {};
  const auto fields = data.data() + 12 + index * 12;
  const uint32_t size = little32(fields + 4);
  if (uint64_t(directory) + little32(fields) != offset ||
      offset > data.size() || size > data.size() - offset) return {};
  return data.subspan(offset, size);
}

inline Result decodeAsset(std::span<const uint8_t> src, std::span<uint8_t> dst) {
  if (src.size() < 16) return Result::invalid;
  if (std::memcmp(src.data(), "BPE ", 4) || little32(src.data() + 4) != 256) return Result::fallback;
  const auto compressed = little32(src.data() + 8);
  const auto size = little32(src.data() + 12);
  if (compressed > src.size() - 16 || size > dst.size()) return Result::invalid;
  constexpr size_t limit = 64u << 20;
  if (!size || compressed > limit || size > limit) return Result::invalid;
  std::unique_ptr<uint8_t[]> scratch(new (std::nothrow) uint8_t[size]);
  if (!scratch) return Result::invalid;
  if (!decodeBpe(src.subspan(16, compressed), {scratch.get(), size})) return Result::invalid;
  std::memcpy(dst.data(), scratch.get(), size);
  return Result::success;
}

}  // namespace rrxx::loading
