#pragma once
#include "policy.h"
namespace rrxx::graphics {
#ifdef RRXX_GRAPHICS_TEST_MODES
inline constexpr bool allowClient = true;
#else
inline constexpr bool allowClient = false; // No release tuples yet.
#endif
inline bool qualified(Adapter adapter, Choice choice, uint32_t width, uint32_t height) {
#ifdef RRXX_GRAPHICS_TEST_MODES
    return choice.mode == Mode::Dlaa && adapter.capable && width && height;
#else
    // Empty until two cold gameplay runs and the visual review pass.
    return false;
#endif
}
}
