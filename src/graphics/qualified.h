#pragma once
#include "policy.h"
namespace rrxx::graphics {
inline bool qualified(Adapter adapter, Choice choice, uint32_t width, uint32_t height) {
#ifdef RRXX_GRAPHICS_TEST_MODES
    return choice.mode == Mode::Dlaa && adapter.capable && width && height;
#else
    // Empty until two cold gameplay runs and the visual review pass.
    return false;
#endif
}
}
