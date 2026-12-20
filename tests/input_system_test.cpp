#include <rex/input/input_system.h>
#include <cassert>
using namespace rex;
using namespace rex::input;

struct Pad : InputDriver {
  Pad() : InputDriver(nullptr, 0) {}
  bool connected = true;
  DeviceId id{987};
  X_STATUS Setup() override { return 0; }
  void EnumerateDevices(std::vector<DeviceInfo>& out) override {
    if (connected) out.push_back({.id = id});
  }
  X_RESULT GetDeviceState(DeviceId, X_INPUT_STATE* state) override {
    state->gamepad.buttons = X_INPUT_GAMEPAD_LEFT_THUMB;
    return 0;
  }
  X_RESULT GetDeviceCapabilities(DeviceId, uint32_t, X_INPUT_CAPABILITIES*) override { return 0; }
  X_RESULT SetDeviceVibration(DeviceId, X_INPUT_VIBRATION*) override { return 0; }
  X_RESULT GetDeviceKeystroke(DeviceId, uint32_t, X_INPUT_KEYSTROKE*) override { return 0; }
};

int main() {
  auto input = CreateDefaultInputSystem(true);
  auto p = std::make_unique<Pad>();
  auto& pad = *p;
  X_INPUT_STATE state{};
  auto check = [&](PadStatus status) {
    auto result = input->GetState(0, &state);
    assert(!result);
    assert(LastPadStatus() == status);
    assert(state.gamepad.buttons == (status == PadStatus::Available ? X_INPUT_GAMEPAD_LEFT_THUMB : 0));
  };
  check(PadStatus::Unavailable);  // The NOP fallback reports success even with no controller.
  input->AddDriver(std::move(p));
  check(PadStatus::Available);
  input->SetPadHook([](const X_INPUT_GAMEPAD&){ return true; });
  check(PadStatus::Captured);
  pad.connected = false;
  check(PadStatus::Unavailable);
  pad.connected = true;
  check(PadStatus::Captured);
  input->SetPadHook({});
  check(PadStatus::Available);
  pad.connected = false;
  check(PadStatus::Unavailable);
  pad.id = DeviceId{988};
  pad.connected = true;
  check(PadStatus::Available);
}
