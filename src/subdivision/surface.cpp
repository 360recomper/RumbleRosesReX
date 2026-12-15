#include "surface.h"
#include "core/memory_helpers.h"
#include <mutex>
#include <string>

namespace rrxx::subdivision {
namespace {
std::mutex bindingLock;
SurfaceBindings bindings;

uint32_t address(uint32_t base, uint32_t offset) {
  if (base < 0x10000 || (base & 3) || offset > UINT32_MAX - base)
    return 0;
  return base + offset;
}

uint32_t word(uint32_t base, uint32_t offset = 0, uint32_t fallback = 0) {
  auto p = address(base, offset);
  return p ? bd::mem::try_load<uint32_t>(p, fallback) : fallback;
}

// Fixed 16-byte fields may straddle a page. Never follow an unterminated name.
std::string nameAt(uint32_t base, uint32_t offset = 0) {
  auto p = address(base, offset);
  if (!p || p > UINT32_MAX - 15)
    return {};
  std::string name;
  for (unsigned i = 0; i < 16; ++i) {
    auto ch = bd::mem::try_load<uint8_t>(p + i, 0xff);
    if (!ch)
      return name;
    if (ch < 32 || ch >= 127)
      return {};
    name += char(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch);
  }
  return {};
}

Surface readMaterial(uint32_t model, uint32_t part) {
  auto flags = word(part, 136);
  auto count = word(part, 144), args = word(part, 148);
  if ((flags != 4 && flags != 6) || !count || count > 32 ||
      nameAt(part, 120) != "ybumpmap")
    return {};

  auto bones = word(model, 32);
  if (!wrestlerRig(word(model, 24),
                   [bones](uint32_t i) { return nameAt(bones, 80 * i); }))
    return {};

  auto textures = word(model, 28);
  if (!textures || textures > 4096)
    return {};
  uint32_t diffuse = UINT32_MAX;
  for (uint32_t i = 0; i < count; ++i) {
    auto arg = word(args, 4 * i);
    auto name = nameAt(arg);
    if (name.empty())
      return {};
    if (name != "texdiffuse")
      continue;
    if (diffuse != UINT32_MAX)
      return {};
    diffuse = word(arg, 20, UINT32_MAX);
    if (diffuse >= textures)
      return {};
  }
  if (diffuse == UINT32_MAX)
    return {};
  return decodeSurface({nameAt(word(model, 36), diffuse * 16),
                        word(part, 140, UINT32_MAX), word(part, 8),
                        word(part, 92)});
}
} // namespace

void forgetSurface(uint32_t ib) {
  std::lock_guard lock(bindingLock);
  bindings.set(ib, 0, 0, {});
}

void releaseSurfaces(uint32_t table, uint32_t count) {
  std::lock_guard lock(bindingLock);
  bindings.retire(count, [table](uint32_t i) { return word(table, 4 * i); });
}

// Read only while the model loader owns the JBOY tables. The renderer
// needs the resulting role even if F5 was off at load time.
void registerSurface(uint32_t object, uint32_t model, uint32_t section) {
  auto count = word(model, 16);
  if (section >= count || count > 4096)
    return;
  auto ib = word(word(object, 232), 4 * section);
  if (!ib)
    return;
  auto vb = word(word(word(object, 224), 4 * section));
  auto part = address(word(model, 20), 180 * section);
  auto surface = readMaterial(model, part);
  std::lock_guard lock(bindingLock);
  bindings.set(ib, vb, word(part), surface);
}

Surface resolveSurface(uint32_t ib, uint32_t vb, uint32_t vertices) {
  std::lock_guard lock(bindingLock);
  return bindings.get(ib, vb, vertices);
}
} // namespace rrxx::subdivision
