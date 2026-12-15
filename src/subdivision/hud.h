#pragma once
#include "native.h"
#include "ufc_resources.h"
#include <cstdio>
#include <imgui.h>
#include <rex/cvar.h>
#include <rex/ui/imgui_dialog.h>

namespace rrxx::subdivision {
class Hud final : public rex::ui::ImGuiDialog {
public:
  explicit Hud(rex::ui::ImGuiDrawer *drawer) : ImGuiDialog(drawer) {}

private:
  FrameRate rate_;
  bool enabled_ = REXCVAR_QUERY(bool, rrxx_subdivision);
  double until_ = 0;

  void OnDraw(ImGuiIO &io) override {
    const auto stats = Stats(REXCVAR_QUERY(int32_t, rrxx_stats));
    const bool enabled = REXCVAR_QUERY(bool, rrxx_subdivision);
    const double now = ImGui::GetTime();
    if (enabled != enabled_) {
      enabled_ = enabled;
      until_ = now + 1.5;
    }
    if (stats == Stats::Off) {
      rate_ = {};
      if (now >= until_)
        return;
    }

    auto *draw = ImGui::GetForegroundDrawList();
    float bottom = io.DisplaySize.y - 16;
    auto line = [&](const char *text) {
      const auto size = ImGui::CalcTextSize(text);
      const ImVec2 pos{io.DisplaySize.x - 16 - size.x, bottom - size.y};
      for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
          if (x || y)
            draw->AddText({pos.x + x, pos.y + y}, IM_COL32_BLACK, text);
      draw->AddText(pos, IM_COL32_WHITE, text);
      bottom -= ImGui::GetTextLineHeightWithSpacing();
    };

    char text[80];
    if (stats == Stats::Full) {
      auto row = [&](const char *label, Counts counts) {
        if (counts.original)
          std::snprintf(text, sizeof text, "%s   %u original   %u drawn", label,
                        counts.original, counts.rendered);
        else
          std::snprintf(text, sizeof text, "%s   No matching mesh", label);
        line(text);
      };
      auto totals = lastTotals();
      row("Clothing", totals.clothing);
      row("Body", totals.body);
    }
    if (stats != Stats::Off) {
      const double fps = rate_.sample(bd::gpu::SvrFrameIndex(), now);
      std::snprintf(text, sizeof text, "%.1f FPS", fps);
      line(fps < 0 ? "-- FPS" : text);
    }
    if (now < until_)
      line(enabled_ ? "Subdivision ON" : "Subdivision OFF");
  }
};
} // namespace rrxx::subdivision
