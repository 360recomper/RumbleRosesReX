#pragma once
#include "policy.h"
namespace rrxx::graphics {
struct PresentInfoV1 {
    uint64_t frame;
    uint32_t width, height, fitWidth, fitHeight, fsr;
};
inline bool eligible(PresentInfoV1 p, uint32_t w, uint32_t h, uint64_t last) {
    return p.frame > last && !p.fsr && w && h && p.width == w && p.height == h &&
           p.fitWidth == w && p.fitHeight == h;
}
bool startClient(const std::filesystem::path& root, Request request, bool native) noexcept;
void updateRequest(Request request);
void beforeOverlay(uint32_t width, uint32_t height, bool (*submitScene)());
extern "C" __declspec(dllexport) bool RRXXGetGraphicsRequest(uint32_t, uint32_t*, bool*);
}
