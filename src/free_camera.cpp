#include "free_camera.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace rrxx::freecam {
void Controls::Clear() {
  *this = {};
  chord_ = right_ = true;  // Require release before rearming.
}

void Controls::Poll(const Pad& pad, uint64_t nowMs) {
  if (!chord_) {
    if (pad.l3 && pad.r3) {
      active_ = !active_;
      reset_ = false;
      chord_ = true;
    } else {
      if (l3_ && !pad.l3) {
        frozen_ = !frozen_;
        step_ = false;
        repeatAt_ = 0;
      }
      if (active_ && r3_ && !pad.r3) reset_ = true;
    }
  }
  if (!pad.l3 && !pad.r3) chord_ = false;
  l3_ = pad.l3;
  r3_ = pad.r3;

  if (!pad.right || !frozen_) {
    repeatAt_ = 0;
  } else if (!right_ || (repeatAt_ && nowMs >= repeatAt_)) {
    step_ = true;
    repeatAt_ = nowMs + (right_ ? 100 : 350);
  }
  right_ = pad.right;
}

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

void Camera::Move(const Pad& pad, float elapsedSeconds, float sceneScale) {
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
  Vec3 velocity{};
  for (int i = 0; i < 3; ++i) velocity[i] = move * (pad.lx * right[i] + pad.ly * forward[i]);
  auto trigger = [](float x) { return std::max(0.f, x - .05f) / .95f; };
  velocity[1] += trigger(pad.rt) - trigger(pad.lt);
  const float speed = pad.leftBumper == pad.rightBumper ? 1.f : pad.leftBumper ? .25f : 4.f;
  const float distance = dt * sceneScale * speed / std::max(1.f, Length(velocity));
  for (int i = 0; i < 3; ++i) eye[i] += velocity[i] * distance;
  if (pad.up != pad.down) fov = std::clamp(fov + (pad.up ? -30 : 30) * dt, 15.f, 100.f);
}
}  // namespace rrxx::freecam
