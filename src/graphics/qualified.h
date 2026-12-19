#pragma once
#include "policy.h"
namespace rrxx::graphics {
inline bool qualified(Adapter adapter, Choice choice, uint32_t width, uint32_t height) {
    return choice.mode == Mode::Dlaa && adapter.vendor == 0x10de &&
           adapter.capable && width && height;
}
}
