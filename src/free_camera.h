#pragma once

#include <array>
#include <cstdint>

namespace rrxx::freecam {
struct Pad {
  bool l3{}, r3{}, leftBumper{}, rightBumper{}, up{}, down{}, right{};
  float lx{}, ly{}, rx{}, ry{}, lt{}, rt{};
};

class Controls {
 public:
  void Poll(const Pad& pad, uint64_t nowMs);
  bool Active() const { return active_; }
  bool Frozen() const { return frozen_; }
  bool TakeReset();
  bool AllowTick();
  void CancelInput();
  void Clear();

 private:
  bool active_{}, frozen_{}, reset_{}, step_{};
  bool chord_{}, l3_{}, r3_{}, right_{};
  uint64_t repeatAt_{};
};

using Vec3 = std::array<float, 3>;
struct Pose {
  Vec3 eye, forward, up;
  float verticalFovDeg;
};

class Camera {
 public:
  void Reset(const Pose& stock) { pose_ = stock; }
  void Move(const Pad& pad, float elapsedSeconds, float sceneScale);
  const Pose& View() const { return pose_; }

 private:
  Pose pose_{};
};

// Row-vector world-to-view matrix followed by the vertical field of view.
using Matrix = std::array<float, 17>;
Pose Decode(const Matrix& m);
Matrix Encode(const Pose& pose);

class Session {
 public:
  void SuspendInput();
  void SetInputAvailable(bool available);
  void EndScene();
  void Poll(const Pad& pad, uint64_t nowMs);
  bool Active() const { return controls_.Active(); }
  bool Frozen() const { return controls_.Frozen(); }
  bool AllowTick();
  bool Releasing() const { return releasing_; }
  bool BlockGameplay(bool held);
  bool OverrideView(Pose& stock, float elapsedSeconds, float sceneScale, uint32_t mode = 0);

 private:
  Controls controls_;
  Camera camera_;
  Pad pad_{};
  uint32_t mode_{};
  bool inputAvailable_{true}, capture_{}, move_{}, releasing_{};
};
}  // namespace rrxx::freecam
