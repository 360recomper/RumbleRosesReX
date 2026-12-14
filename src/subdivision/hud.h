#pragma once
#include "mesh.h"
#include "native.h"
#include <imgui.h>
#include <rex/cvar.h>
#include <rex/ui/imgui_dialog.h>

namespace rrxx::subdivision {
class Hud final : public rex::ui::ImGuiDialog {
public:
  explicit Hud(rex::ui::ImGuiDrawer *drawer) : ImGuiDialog(drawer) {}

private:
  struct Status {
    bool body, clothing;
    unsigned divisions;
    bool operator==(const Status &) const = default;
  };
  static Status status() {
    return {REXCVAR_QUERY(bool, rrxx_subdivision),
            REXCVAR_QUERY(bool, rrxx_clothing_subdivision),
            effectiveLevel(REXCVAR_QUERY(int32_t, rrxx_subdivision_level))};
  }
  Status shown_ = status();
  double until_ = 0;

  void OnDraw(ImGuiIO &io) override {
    auto current = status();
    if (current != shown_) {
      shown_ = current;
      until_ = ImGui::GetTime() + 1.5;
    }
    const bool stats = REXCVAR_QUERY(bool, rrxx_triangle_stats);
    if (!stats && ImGui::GetTime() >= until_)
      return;

    ImGui::SetNextWindowPos({io.DisplaySize.x / 2, io.DisplaySize.y - 16},
                            ImGuiCond_Always, {0.5f, 1});
    ImGui::SetNextWindowBgAlpha(0.85f);
    if (ImGui::Begin("##rrxx_triangles", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                         ImGuiWindowFlags_NoFocusOnAppearing |
                         ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_AlwaysAutoResize)) {
      ImGui::Text("F5  Body %s    F6  Clothing %s    Edges %ux",
                  shown_.body ? "ON" : "OFF", shown_.clothing ? "ON" : "OFF",
                  shown_.divisions);
      if (stats) {
        auto row = [](const char *label, Counts counts) {
          if (counts.original)
            ImGui::Text("%s   %u original   %u drawn", label, counts.original,
                        counts.rendered);
          else
            ImGui::Text("%s   No matching mesh", label);
        };
        auto totals = lastTotals();
        row("Body", totals.body);
        row("Clothing", totals.clothing);
      }
    }
    ImGui::End();
  }
};
} // namespace rrxx::subdivision
