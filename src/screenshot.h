#pragma once

#include <cstdint>

namespace rrxx::freecam {
bool CaptureFromPresenter();
void SaveScreenshot(uint32_t texture);
}  // namespace rrxx::freecam
