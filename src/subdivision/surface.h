#pragma once
#include "live.h"
#include <string_view>
#include <unordered_map>

namespace rrxx::subdivision {
struct Fingerprint {
  uint64_t vertices, indices;
  uint32_t vertexCount, indexCount;
  bool operator==(const Fingerprint &) const = default;
};

struct Surface {
  Layer role = Layer::Unknown;
  uint64_t colorPS = 0, previewPS = 0;
  uint32_t bones = 0;
  bool operator==(const Surface &) const = default;
};

struct SurfaceFacts {
  std::string_view diffuse;
  uint32_t family, bones, weights;
};

// Props also use JBOY and weighted shaders. Wrestler rigs start with a
// right leg chain after the root and optional helper bones.
inline bool wrestlerRig(uint32_t count, auto bone) {
  for (uint32_t i = 1; i <= 5 && i + 3 < count; ++i)
    if (bone(i) == "r_momo" && bone(i + 2) == "r_sune" &&
        bone(i + 3) == "r_ashi")
      return true;
  return false;
}

// JBOY wrestler materials use a four-digit prefix and a part name or
// two-letter part code, optional side (center/left/right) and variant.
inline Layer materialRole(std::string_view name) {
  auto digits = [](std::string_view s) {
    return s.find_first_not_of("0123456789") == s.npos;
  };
  if (name.size() < 6 || !digits(name.substr(0, 4)))
    return Layer::Unknown;
  name.remove_prefix(4);
  if ((name.size() == 4 ||
       (name.size() == 5 &&
        (name[2] == 'c' || name[2] == 'l' || name[2] == 'r'))) &&
      digits(name.substr(name.size() - 2))) {
    auto code = name.substr(0, 2);
    if (code == "kr" || code == "mm" || code == "ud")
      return Layer::Body;
    for (auto cloth :
         {"fk", "zb", "br", "gb", "bt", "pt", "pr", "sd", "mz", "pn"})
      if (code == cloth)
        return Layer::Clothing;
    return Layer::Unknown;
  }
  if (name.ends_with("_c"))
    name.remove_suffix(2);
  for (auto body : {"body", "armr", "arml", "legl", "legr", "leg", "foot",
                    "hand", "skin", "_bd", "_arm", "_ft", "momo", "ude1",
                    "_lmbody", "_lmarm", "_lmfoot", "_lmbust"})
    if (name == body)
      return Layer::Body;
  for (auto cloth :
       {"bra",   "wear", "pan",   "pant",   "pants", "shirt", "skirt",
        "socks", "swim", "glove", "sleeve", "dress", "boot",  "bikini",
        "_bra",  "_pnt", "_pt",   "_bts",   "bras",  "swwe",  "swpa",
        "swtp",  "swbt", "swi",   "skir",   "shoe",  "shoes"})
    if (name == cloth)
      return Layer::Clothing;
  return Layer::Unknown;
}

inline Surface decodeSurface(const SurfaceFacts &f) {
  if (f.bones < 2 || f.bones > 20 || f.weights < 2 || f.weights > 4)
    return {};
  auto role = materialRole(f.diffuse);
  if (role == Layer::Unknown)
    return {};
  // yBumpMap variant selects a different pixel shader in previews.
  switch (f.family) {
  case 0:
    return {role, 0x4F4878DAA56E2143ULL, 0xBCB322011035E58AULL, f.bones};
  case 1:
    return {role, 0x9F807E4C5231C814ULL, 0xDAF3CBF2B850B50EULL, f.bones};
  case 2:
    return {role, 0x81C50A3A8AD032FEULL, 0x91790AAC2C4BAB78ULL, f.bones};
  case 4:
    return {role, 0xE3DF7D5FBFC6D452ULL, 0x32D92809A1B40EE7ULL, f.bones};
  case 5:
    return {role, 0xA8965864F34B57C7ULL, 0x6172E7113BC8FE36ULL, f.bones};
  case 6:
    return {role, 0xD523B0923EC157A5ULL, 0x3B1CD04D4FEC1B2AULL, f.bones};
  case 7:
    return {role, 0x8EDEA66CA0B60378ULL, 0x4583FEE93FCE620AULL, f.bones};
  default:
    return {};
  }
}

class SurfaceBindings {
  struct Binding {
    uint32_t vb, vertices;
    Surface surface;
    bool operator==(const Binding &) const = default;
  };
  std::unordered_map<uint32_t, Binding> bindings;

public:
  void forget(uint32_t ib) { bindings.erase(ib); }

  void retire(uint32_t count, auto indexBuffer) {
    if (count <= 4096)
      for (uint32_t i = 0; i < count; ++i)
        forget(indexBuffer(i));
  }

  void set(uint32_t ib, uint32_t vb, uint32_t vertices, Surface surface) {
    if (!ib)
      return;
    Binding next{vb, vertices, surface};
    if (!vb || vertices < 3 || vertices > 512 || surface.role == Layer::Unknown)
      next = {};
    auto it = bindings.find(ib);
    if (it == bindings.end()) {
      if (bindings.size() < 4096)
        bindings.emplace(ib, next);
    } else if (it->second != next) {
      // A conflicting owner stays ambiguous until this buffer is retired.
      it->second = {};
    }
  }

  Surface get(uint32_t ib, uint32_t vb, uint32_t vertices) const {
    auto it = bindings.find(ib);
    if (it == bindings.end() || it->second.vb != vb ||
        it->second.vertices != vertices)
      return {};
    return it->second.surface;
  }
};

void forgetSurface(uint32_t ib);
void releaseSurfaces(uint32_t table, uint32_t count);
void registerSurface(uint32_t object, uint32_t model, uint32_t section);
Surface resolveSurface(uint32_t ib, uint32_t vb, uint32_t vertices);
} // namespace rrxx::subdivision
