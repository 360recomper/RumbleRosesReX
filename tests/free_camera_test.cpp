#include "free_camera.h"

#include <cassert>
#include <cmath>

using namespace rrxx::freecam;

void TestChord() {
  for (bool reverse : {false, true}) {
    Controls c;
    Pad first{.l3 = !reverse, .r3 = reverse};
    Pad last{.l3 = reverse, .r3 = !reverse};
    c.Poll(first, 0);
    c.Poll({.l3 = true, .r3 = true}, 60);
    c.Poll({.l3 = true, .r3 = true}, 100);
    c.Poll(last, 120);
    c.Poll({}, 150);
    assert(c.Active() && !c.Frozen() && !c.TakeReset());
    c.Poll({.r3 = true}, 160);
    c.Poll({}, 180);
    assert(c.TakeReset() && !c.TakeReset());
    c.Poll({.l3 = true}, 200);
    c.Poll({}, 230);
    assert(c.Frozen() && !c.AllowTick());
    c.Poll({.l3 = true, .r3 = true}, 270);
    c.Poll({}, 290);
    assert(!c.Active() && c.Frozen());
    c.Clear();
    c.Poll({.l3 = true, .r3 = true}, 300);
    c.Poll(first, 400);
    c.Poll({}, 500);
    assert(!c.Active() && !c.Frozen() && c.AllowTick());
  }
}

void TestStepping() {
  Controls c;
  const Pad step{.right = true};
  c.Poll({.l3 = true, .right = true}, 0);
  c.Poll(step, 100);
  assert(c.Frozen() && !c.AllowTick());
  c.Poll({}, 200);
  c.Poll(step, 300);
  c.Poll(step, 300);
  assert(c.AllowTick() && !c.AllowTick());
  c.Poll(step, 649);
  assert(!c.AllowTick());
  for (auto t : {650, 750, 5000}) {
    c.Poll(step, t);
    assert(c.AllowTick() && !c.AllowTick());
    c.Poll(step, t + 1);
    assert(!c.AllowTick());
  }
  c.Poll({}, 5050);
  c.Poll(step, 5060);
  c.Poll({}, 5070);
  assert(c.AllowTick() && !c.AllowTick());
  c.Poll({.l3 = true, .right = true}, 5100);
  c.Poll({}, 5200);
  assert(c.AllowTick() && c.AllowTick() && !c.Frozen());
  c.Poll({.l3 = true}, 5300);
  c.Poll({}, 5400);
  assert(!c.AllowTick());
}

bool Near(float a, float b) { return std::abs(a - b) < 0.001f; }

constexpr Pose stock{{}, {0, 0, -1}, {0, 1, 0}, 60};

void TestCamera() {
  Camera camera;
  const auto& view = camera.View();
  for (int hz : {30, 60, 120}) {
    camera.Reset(stock);
    for (int i = 0; i < hz; ++i) camera.Move({.ly = 1}, 1.f / hz, 1);
    assert(Near(view.eye[2], -1));
  }
  camera.Reset(stock);
  camera.Move({.lx = .1f, .ry = .1f, .lt = .9f, .rt = .9f}, .05f, 1);
  assert(view.eye == stock.eye && view.forward == stock.forward);
  camera.Move({.leftBumper = true, .rightBumper = true, .lx = 1, .rt = 1}, 5, 1);
  assert(Near(view.eye[0], .035355f) && Near(view.eye[1], .035355f));
  camera.Reset(stock);
  camera.Move({.rightBumper = true, .rt = 1}, .05f, 2);
  camera.Move({.leftBumper = true, .lt = 1}, .05f, 2);
  assert(Near(view.eye[1], .375f));
  for (int i = 0; i < 20; ++i) camera.Move({.rx = 1}, .05f, 1);
  assert(Near(view.forward[0], 1));
  for (int i = 0; i < 60; ++i) camera.Move({.up = true, .ry = 1}, .05f, 1);
  assert(view.forward[1] > .999f && view.forward[1] < 1 && view.verticalFovDeg == 15);
  for (int i = 0; i < 90; ++i) camera.Move({.down = true, .ry = -1}, .05f, 1);
  assert(view.forward[1] < -.999f && view.forward[1] > -1 && view.verticalFovDeg == 100);
  Pose rolled{{1, 2, 3}, {0, 0, -1}, {1, 0, 0}, 45};
  camera.Reset(rolled);
  assert(view.eye == rolled.eye && view.up == rolled.up && view.forward == rolled.forward &&
         view.verticalFovDeg == 45);
}

int main() {
  TestCamera();
  TestChord();
  TestStepping();
}
