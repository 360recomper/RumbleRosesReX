#include "free_camera.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace rrxx::freecam {
void Controls::CancelInput() {
  reset_ = detach_ = step_ = photo_ = back_ = false;
  repeatAt_ = cycle_ = 0;
  // Require release before rearming after an overlay or focus change.
  previous_ = {.back = true, .l3 = true, .r3 = true, .a = true, .b = true, .x = true, .y = true,
               .up = true, .down = true, .left = true, .right = true};
}

void Controls::Clear() {
  active_ = frozen_ = gameplayHudHidden_ = false;
  CancelInput();
}

void Controls::Poll(const Pad& pad, uint64_t nowMs) {
  if (pad.r3 && !previous_.r3) {
    active_ = !active_;
    if (active_) cameraHudHidden_ = true;
  } else if (pad.l3 && !previous_.l3) {
    bool& hidden = active_ ? cameraHudHidden_ : gameplayHudHidden_;
    hidden = !hidden;
  }

  // Wait for release so Back + Start still belongs to quick settings.
  if (pad.back && !previous_.back) back_ = true;
  if (!pad.back && back_) {
    frozen_ = !frozen_;
    step_ = back_ = false;
    repeatAt_ = 0;
  }
  if (active_) {
    if (pad.x && !previous_.x) reset_ = true;
    if (pad.a && !previous_.a) photo_ = true;
    if (pad.up && !previous_.up) detach_ = true;
    if (pad.left != pad.right) {
      if (pad.left && !previous_.left) cycle_ = -1;
      if (pad.right && !previous_.right) cycle_ = 1;
    }
  } else {
    reset_ = detach_ = photo_ = false;
    cycle_ = 0;
  }

  if (!pad.down || !frozen_) {
    repeatAt_ = 0;
  } else if (!previous_.down || (repeatAt_ && nowMs >= repeatAt_)) {
    step_ = true;
    repeatAt_ = nowMs + (previous_.down ? 100 : 350);
  }
  previous_ = pad;
}

bool Controls::TakeDetach() { return std::exchange(detach_, false); }
bool Controls::TakePhoto() { return std::exchange(photo_, false); }
int Controls::TakeCycle() { return std::exchange(cycle_, 0); }

bool Controls::AllowTick() {
  return !frozen_ || std::exchange(step_, false);
}

bool Controls::TakeReset() {
  return std::exchange(reset_, false);
}

namespace {
Vec3 Cross(const Vec3& a, const Vec3& b) {
  return {a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]};
}

float Length(const Vec3& v) { return std::hypot(v[0], v[1], v[2]); }

Vec3 Unit(Vec3 v) {
  const float length = Length(v);
  if (length > 0) for (float& x : v) x /= length;
  return v;
}

void Rotate(float& a, float& b, float angle) {
  const float c = std::cos(angle), s = std::sin(angle), old = a;
  a = old * c - b * s;
  b = old * s + b * c;
}

float Stick(float x, float y) {
  const float length = std::hypot(x, y);
  return length <= .15f ? 0.f : (std::min(1.f, length) - .15f) / (.85f * length);
}
}  // namespace

void Camera::Move(const Pad& pad, float elapsedSeconds, float sceneScale, const Vec3* target) {
  const float dt = std::clamp(elapsedSeconds, 0.f, .05f);
  auto& [eye, forward, up, fov] = pose_;
  constexpr float degree = std::numbers::pi_v<float> / 180;
  const float turn = 90 * degree * dt * Stick(pad.rx, pad.ry);
  if (turn) {
    Rotate(forward[0], forward[2], pad.rx * turn);
    Rotate(up[0], up[2], pad.rx * turn);
    const float pitch = std::asin(std::clamp(forward[1], -1.f, 1.f));
    const float delta = std::clamp(pitch + pad.ry * turn, -89 * degree, 89 * degree) - pitch;
    Vec3 horizontal = Unit({forward[0], 0, forward[2]});
    if (Length(horizontal) == 0) horizontal = {0, 0, -1};
    for (auto* v : {&forward, &up}) {
      const float along = (*v)[0] * horizontal[0] + (*v)[2] * horizontal[2];
      float moved = along;
      Rotate(moved, (*v)[1], delta);
      (*v)[0] += (moved - along) * horizontal[0];
      (*v)[2] += (moved - along) * horizontal[2];
    }
    forward = Unit(forward);
    up = Unit(Cross(Cross(forward, up), forward));
  }

  const float move = Stick(pad.lx, pad.ly);
  const Vec3 right = Cross(forward, up);
  auto trigger = [](float x) { return std::max(0.f, x - .05f) / .95f; };
  const float rise = trigger(pad.rt) - trigger(pad.lt);
  const float speed = pad.leftBumper == pad.rightBumper ? 1.f : pad.leftBumper ? .25f : 4.f;
  const float step = dt * sceneScale * speed;
  if (target) {
    distance_ = std::clamp(distance_ - pad.ly * move * step, .05f * sceneScale, 100 * sceneScale);
    framing_ += pad.lx * move * step;
    height_ += rise * step;
    for (int i = 0; i < 3; ++i) eye[i] = (*target)[i] + framing_*right[i] - distance_*forward[i];
    eye[1] += height_;
  } else {
    Vec3 velocity{};
    for (int i = 0; i < 3; ++i) velocity[i] = move * (pad.lx * right[i] + pad.ly * forward[i]);
    velocity[1] += rise;
    const float distance = step / std::max(1.f, Length(velocity));
    for (int i = 0; i < 3; ++i) eye[i] += velocity[i] * distance;
  }
  if (pad.y != pad.b) fov = std::clamp(fov + (pad.y ? -30 : 30) * dt, 15.f, 100.f);
}

void Camera::AimAt(const Vec3& target) {
  Vec3 delta;
  for (int i = 0; i < 3; ++i) delta[i] = target[i] - pose_.eye[i];
  distance_ = Length(delta);
  framing_ = height_ = 0;
  if (distance_ < .01f) return;
  pose_.forward = Unit(delta);
  Vec3 right = Unit(Cross(pose_.forward, {0, 1, 0}));
  if (Length(right) == 0) right = {1, 0, 0};
  pose_.up = Unit(Cross(right, pose_.forward));
}

// Convert the game's Y-down, Z-forward basis and invert the view translation.
Pose Decode(const Matrix& m) {
  auto offset = [&](int i) { return m[i]*m[12] + m[i+1]*m[13] + m[i+2]*m[14]; };
  return {{-offset(0), offset(4), offset(8)}, {m[2], -m[6], -m[10]}, {-m[1], m[5], m[9]}, m[16]};
}

Matrix Encode(const Pose& pose) {
  const auto& [eye, f, u, fov] = pose;
  const auto r = Cross(f, u);
  auto dot = [&](const Vec3& v) { return eye[0]*v[0] + eye[1]*v[1] + eye[2]*v[2]; };
  return {r[0], -u[0], f[0], 0, -r[1], u[1], -f[1], 0, -r[2], u[2], -f[2], 0,
          -dot(r), dot(u), -dot(f), 1, fov};
}

Matrix Follow(const Matrix& view, const Matrix& stock, const Matrix& moved) {
  // Row vectors: view * inverse(stock) * moved. The views are rigid, so the inverse is a transpose.
  Matrix local{}, result{};
  for (int row = 0; row < 4; ++row) {
    Vec3 v{view[row*4], view[row*4 + 1], view[row*4 + 2]};
    if (row == 3) for (int i = 0; i < 3; ++i) v[i] -= stock[12 + i];
    for (int i = 0; i < 3; ++i) local[row*4 + i] = v[0]*stock[i*4] + v[1]*stock[i*4 + 1] + v[2]*stock[i*4 + 2];
  }
  for (int row = 0; row < 4; ++row) {
    for (int i = 0; i < 3; ++i)
      result[row*4 + i] = local[row*4]*moved[i] + local[row*4 + 1]*moved[4 + i] + local[row*4 + 2]*moved[8 + i] +
                          (row == 3 ? moved[12 + i] : 0.f);
  }
  result[15] = 1;
  constexpr float half = std::numbers::pi_v<float> / 360;
  result[16] = std::atan(std::tan(view[16] * half) * std::tan(moved[16] * half) / std::tan(stock[16] * half)) / half;
  return result;
}

void Session::SuspendInput() {
  inputAvailable_ = false;
  controls_.CancelInput();
  cycle_ = 0;
  pad_ = {};
  move_ = false;
}

void Session::SetInputAvailable(bool available) {
  if (!available) EndScene();
  inputAvailable_ = available;
}

void Session::EndScene() {
  if (Active() || Frozen()) releasing_ = true;
  controls_.Clear();
  target_ = -1;
  cycle_ = 0;
  pad_ = {};
  capture_ = move_ = false;
}

void Session::Poll(const Pad& pad, uint64_t nowMs) {
  if (!inputAvailable_) return;
  const bool wasActive = Active();
  const bool owned = wasActive || Frozen();
  pad_ = pad;
  controls_.Poll(pad, nowMs);
  if (owned && !Active() && !Frozen()) releasing_ = true;
  if (const int cycle = controls_.TakeCycle()) cycle_ = cycle;
  const bool reset = controls_.TakeReset() || wasActive != Active();
  if (reset) capture_ = Active();
  if (controls_.TakeDetach() || reset) {
    target_ = -1;
    cycle_ = 0;
  }
}

bool Session::BlockGameplay(bool held) {
  if (Active() || Frozen()) return true;
  // Blocked and disconnected pads can both report zero. Wait for a real neutral sample.
  if (inputAvailable_ && !held) releasing_ = false;
  return releasing_;
}

bool Session::AllowTick() {
  move_ = true;
  return controls_.AllowTick();
}

bool Session::OverrideView(Pose& stock, float elapsedSeconds, float sceneScale, uint32_t mode,
                           const Targets& targets) {
  if (!(std::isfinite(Length(stock.eye)) && std::abs(Length(stock.forward) - 1) < .01f &&
        std::abs(Length(stock.up) - 1) < .01f && Length(Cross(stock.forward, stock.up)) > .999f &&
        stock.verticalFovDeg > 0 && stock.verticalFovDeg < 180)) {
    EndScene();
    return false;
  }
  if (!Active()) return false;
  if (target_ >= 0 && !targets[target_]) target_ = -1;
  if (capture_ || (mode != mode_ && target_ < 0)) {
    camera_.Reset(stock);
    capture_ = move_ = false;
  }
  mode_ = mode;
  if (cycle_) {
    const int count = int(targets.size());
    int next = target_ < 0 ? (cycle_ > 0 ? count - 1 : 0) : target_;
    for (int i = 0; i < count; ++i) {
      next = (next + count + cycle_) % count;
      if (!targets[next]) continue;
      if (target_ < 0) camera_.AimAt(*targets[next]);
      target_ = next;
      break;
    }
    cycle_ = 0;
  }
  if (move_ || target_ >= 0)
    camera_.Move(pad_, move_ ? elapsedSeconds : 0, sceneScale, target_ >= 0 ? &*targets[target_] : nullptr);
  move_ = false;
  stock = camera_.View();
  return true;
}
}  // namespace rrxx::freecam
