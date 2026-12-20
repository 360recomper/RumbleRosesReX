#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace rrxx::freecam {
struct Pad {
  bool back{}, start{}, l3{}, r3{}, a{}, b{}, x{}, y{};
  bool leftBumper{}, rightBumper{}, up{}, down{}, left{}, right{};
  float lx{}, ly{}, rx{}, ry{}, lt{}, rt{};
};

class Controls {
 public:
  void Poll(const Pad& pad, uint64_t nowMs, bool cameraOnFreeze = false);
  bool Active() const { return active_; }
  bool Frozen() const { return frozen_; }
  bool Hidden() const { return active_ ? cameraHudHidden_ : gameplayHudHidden_; }
  bool TakeReset();
  bool TakeStart();
  bool TakeDetach();
  bool TakePhoto();
  int TakeCycle();
  bool AllowTick();
  void CancelInput();
  void Clear();

 private:
  bool active_{}, frozen_{}, reset_{}, detach_{}, step_{};
  bool gameplayHudHidden_{}, cameraHudHidden_{}, photo_{}, back_{}, start_{};
  int cycle_{};
  Pad previous_{};
  uint64_t repeatAt_{};
};

using Vec3 = std::array<float, 3>;
using Targets = std::array<std::optional<Vec3>, 8>;
struct Pose {
  Vec3 eye, forward, up;
  float verticalFovDeg;
};

class Camera {
 public:
  void Reset(const Pose& stock) { pose_ = stock; }
  void Move(const Pad& pad, float elapsedSeconds, float sceneScale, const Vec3* target = nullptr);
  void AimAt(const Vec3& target);
  const Pose& View() const { return pose_; }

 private:
  Pose pose_{};
  float distance_{}, framing_{}, height_{};
};

// Row-vector world-to-view matrix followed by the vertical field of view.
using Matrix = std::array<float, 17>;
Pose Decode(const Matrix& m);
Matrix Encode(const Pose& pose);
// Give a second view (one wrestler's own camera) the move that took the scene from stock to moved.
Matrix Follow(const Matrix& view, const Matrix& stock, const Matrix& moved);

class Session {
 public:
  void SuspendInput();
  void SetInputAvailable(bool available);
  void EndScene();
  void Poll(const Pad& pad, uint64_t nowMs, bool cameraOnFreeze = false);
  bool Active() const { return controls_.Active(); }
  bool OverridesView() const { return Active() || parked_; }
  bool Frozen() const { return controls_.Frozen(); }
  bool AllowTick();
  bool Hidden() const { return controls_.Hidden(); }
  bool TakePhoto() { return controls_.TakePhoto(); }
  bool TakeStart() { return controls_.TakeStart(); }
  bool WantsTargets() const { return target_ >= 0 || cycle_ != 0; }
  bool Releasing() const { return releasing_; }
  bool BlockGameplay(bool held);
  std::array<int16_t, 2> Movement(int16_t x, int16_t y) const;
  bool OverrideView(Pose& stock, float elapsedSeconds, float sceneScale, uint32_t mode = 0,
                    const Targets& targets = {});

 private:
  Controls controls_;
  Camera camera_;
  Vec3 stockForward_{};
  Pad pad_{};
  uint32_t mode_{};
  int target_{-1}, cycle_{};
  bool inputAvailable_{true}, capture_{}, move_{}, releasing_{}, parked_{};
};
}  // namespace rrxx::freecam
