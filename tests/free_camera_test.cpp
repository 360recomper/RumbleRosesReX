#include "free_camera.h"

#include <cassert>
#include <cmath>

using namespace rrxx::freecam;

void TestStepping() {
  Controls c;
  const Pad step{.down = true};
  c.Poll({.back = true, .down = true}, 0);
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
  c.Poll({.back = true, .down = true}, 5100);
  c.Poll({}, 5200);
  assert(c.AllowTick() && c.AllowTick() && !c.Frozen());
  c.Poll({.back = true}, 5300);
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
  for (int i = 0; i < 60; ++i) camera.Move({.y = true, .ry = 1}, .05f, 1);
  assert(view.forward[1] > .999f && view.forward[1] < 1 && view.verticalFovDeg == 15);
  for (int i = 0; i < 90; ++i) camera.Move({.b = true, .ry = -1}, .05f, 1);
  assert(view.forward[1] < -.999f && view.forward[1] > -1 && view.verticalFovDeg == 100);
  Pose rolled{{1, 2, 3}, {0, 0, -1}, {1, 0, 0}, 45};
  camera.Reset(rolled);
  assert(view.eye == rolled.eye && view.up == rolled.up && view.forward == rolled.forward &&
         view.verticalFovDeg == 45);
}

void TestButtons() {
  Session s;
  s.Poll({.a = true, .right = true}, 0);
  assert(!s.Active() && !s.TakePhoto() && !s.WantsTargets());
  s.Poll({}, 1);
  s.Poll({.r3 = true}, 2);
  s.Poll({.r3 = true}, 3);
  assert(s.Active() && s.Hidden() && !s.Frozen());
  s.Poll({.l3 = true}, 4);
  s.Poll({.l3 = true}, 5);
  assert(!s.Hidden() && !s.Frozen());
  s.Poll({.back = true}, 6);
  s.Poll({.a = true}, 7);
  assert(s.Frozen() && s.TakePhoto() && !s.TakePhoto());
  s.Poll({.a = true}, 8);
  assert(!s.TakePhoto() && !s.AllowTick());
  s.Poll({.l3 = true, .r3 = true}, 9);
  assert(!s.Active() && !s.Hidden() && s.Frozen());
  s.Poll({}, 10);
  s.Poll({.r3 = true}, 11);
  for (Pad held : {Pad{.left = true}, Pad{.right = true}}) {
    s.SuspendInput();
    s.SetInputAvailable(true);
    s.Poll(held, 12);
    assert(!s.WantsTargets() && !s.AllowTick());
  }
  s.Poll({}, 14);
  s.Poll({.left = true, .right = true}, 15);
  assert(!s.WantsTargets() && !s.AllowTick());
  s.Poll({}, 16);
  s.Poll({.right = true}, 17);
  assert(s.WantsTargets() && !s.AllowTick());
}

void TestFreeCameraOnFreeze() {
  Session s;
  int time = 0;
  auto tap = [&](Pad pad) {
    s.Poll(pad, time++, true);
    s.Poll({}, time++, true);
  };
  s.Poll({.back = true}, time++, true);
  assert(!s.Active() && !s.Frozen());
  s.SuspendInput();
  s.SetInputAvailable(true);
  s.Poll({}, time++, true);
  assert(!s.Active() && !s.Frozen());

  tap({.back = true});
  assert(s.Active() && s.Frozen() && s.Hidden());
  Pose view = stock;
  assert(!s.AllowTick() && s.OverrideView(view, .05f, 1));
  s.Poll({.lx = 1}, time++, true);
  assert(!s.AllowTick() && s.OverrideView(view, .05f, 1));
  const auto moved = view.eye;
  assert(moved != stock.eye);
  s.SuspendInput();
  view = stock;
  assert(s.Active() && !s.AllowTick() && s.OverrideView(view, .05f, 1) && view.eye == moved);
  s.SetInputAvailable(true);
  s.Poll({}, time++, true);
  tap({.back = true});
  assert(!s.Active() && !s.Frozen() && !s.Hidden() && s.AllowTick());
  assert(s.BlockGameplay(true) && !s.BlockGameplay(false));
  s.Poll({.a = true, .lx = 1}, time++, true);
  assert(!s.BlockGameplay(true) && !s.TakePhoto());
  s.SuspendInput();
  view = stock;
  assert(s.AllowTick() && !s.Active() && s.OverrideView(view, .05f, 1, 2) && view.eye == moved);
  s.SetInputAvailable(true);
  s.Poll({}, time++, true);
  tap({.back = true});
  assert(s.Active() && s.Hidden() && s.Frozen());
  view = stock;
  assert(!s.AllowTick() && s.OverrideView(view, .05f, 1, 2) && view.eye == moved);
  tap({.r3 = true});
  assert(!s.Active() && s.Frozen());
  tap({.back = true});
  assert(!s.Active() && !s.Frozen());
  assert(!s.OverrideView(view, .05f, 1));

  tap({.back = true});
  assert(s.OverrideView(view, .05f, 1));
  tap({.back = true});
  assert(!s.Active() && s.OverrideView(view, .05f, 1));
  s.EndScene();
  assert(!s.OverrideView(view, .05f, 1));
}

void TestParkedMovement() {
  Session s;
  using Stick = std::array<int16_t, 2>;
  const Stick up{0, 16000}, right{16000, 0};
  assert(s.Movement(0, 16000) == up);
  s.Poll({.back = true}, 0, true);
  s.Poll({}, 1, true);
  Pose view = stock;
  assert(s.OverrideView(view, .05f, 1));
  for (int i = 0; i < 20; ++i) {
    s.Poll({.rx = 1}, 2 + i, true);
    view = stock;
    assert(!s.AllowTick() && s.OverrideView(view, .05f, 1));
  }
  s.Poll({.back = true}, 22, true);
  s.Poll({}, 23, true);
  assert(!s.BlockGameplay(false));
  assert(s.Movement(0, 16000) == right);
  assert((s.Movement(16000, 0) == Stick{0, -16000}));
  assert((s.Movement(-32768, 0) == Stick{0, 32767}));

  // A stock camera cut changes the required input while the parked view stays put.
  Pose diagonal{{}, {.707107f, 0, -.707107f}, {0, 1, 0}, 60};
  assert(s.OverrideView(diagonal, .05f, 1, 1));
  assert((s.Movement(32767, 32767) == Stick{32767, 0}));
  Pose cut{{}, {-.8f, -.6f, 0}, {-.6f, .8f, 0}, 60};
  assert(s.OverrideView(cut, .05f, 1, 2));
  assert((s.Movement(0, 16000) == Stick{0, -16000}));
  s.Poll({.r3 = true}, 24);
  s.Poll({}, 25);
  s.Poll({.r3 = true}, 26);
  assert(!s.OverridesView() && s.Movement(0, 16000) == up);
}

void TestCameraHud() {
  for (bool hidden : {false, true}) {
    Session s;
    int time = 0;
    auto tap = [&](Pad pad) {
      s.Poll(pad, time++);
      s.Poll({}, time++);
    };
    if (hidden) tap({.l3 = true});
    assert(s.Hidden() == hidden);
    tap({.r3 = true});
    assert(s.Hidden());
    tap({.r3 = true});
    assert(s.Hidden() == hidden);
    tap({.r3 = true});
    tap({.l3 = true});
    tap({.back = true});
    tap({.x = true});
    s.SuspendInput();
    s.SetInputAvailable(true);
    s.Poll({}, time++);
    assert(s.Active() && !s.Hidden() && s.Frozen());
    tap({.r3 = true});
    assert(s.Hidden() == hidden && s.Frozen());
    tap({.r3 = true});
    assert(s.Hidden() && s.Frozen());
    s.EndScene();
    assert(!s.Hidden());
  }
}

void TestOrbit() {
  Session s;
  Targets t;
  t[0] = Vec3{0, 0, -10};
  t[3] = Vec3{3, 0, -10};
  int time = 0;
  auto run = [&](Pad p) {
    s.Poll(p, time++);
    s.AllowTick();
    Pose view = stock;
    assert(s.OverrideView(view, .05f, 1, 0, t));
    return view;
  };
  run({.r3 = true});
  auto first = run({.right = true});
  auto turned = run({.right = true, .rx = 1});
  assert(turned.eye != first.eye && turned.forward != first.forward);
  (*t[0])[1] += 2;
  auto moved = run({});
  assert(Near(moved.eye[1], turned.eye[1] + 2));
  auto next = run({.right = true});
  assert(Near(next.eye[0], moved.eye[0] + 3) && next.forward == moved.forward);
  assert(run({.left = true}).eye == moved.eye);
  assert(run({.x = true}).eye == stock.eye && !s.WantsTargets());
  auto prev = run({.left = true});
  assert(prev.forward[0] > 0 && s.WantsTargets());
  const auto up = run({.rt = 1});
  assert(Near(up.eye[1], prev.eye[1] + .05f) && up.forward == prev.forward);
  auto closer = run({.ly = 1});
  for (int i = 0; i < 3; ++i) assert(Near(closer.eye[i], up.eye[i] + .05f * up.forward[i]));
  auto side = run({.lx = 1});
  assert(side.eye != closer.eye && side.forward == closer.forward);
  s.Poll({.back = true}, time++);
  run({});
  assert(s.Frozen());
  auto zoom = run({.y = true});
  assert(Near(zoom.verticalFovDeg, 58.5f) && zoom.eye == side.eye);
  assert(Encode(run({.b = true, .y = true})) == Encode(zoom));
  auto detached = run({.up = true});
  assert(Encode(detached) == Encode(zoom) && !s.WantsTargets() && s.Frozen());
  (*t[3])[0] += 5;
  assert(Encode(run({})) == Encode(zoom));
  auto wide = run({.b = true});
  assert(wide.eye == zoom.eye && Near(wide.verticalFovDeg, 60) && !s.WantsTargets());
  assert(Encode(run({.x = true})) == Encode(stock) && !s.WantsTargets() && s.Frozen());
  run({.right = true});
  t = {};
  run({});
  assert(!s.WantsTargets());
}

void TestOwnership() {
  Session s;
  const Pad toggle{.r3 = true};
  s.Poll(toggle, 0);
  assert(s.Active());
  s.SetInputAvailable(false);
  s.Poll({}, 1);
  s.SetInputAvailable(true);
  s.Poll(toggle, 2);
  assert(!s.Active());
  s.Poll({}, 3);
  s.Poll(toggle, 4);
  s.Poll({}, 5);
  s.Poll({.back = true}, 6);
  s.Poll({.ly = 1}, 7);
  assert(s.Active() && !s.AllowTick());
  Pose view = stock;
  assert(s.OverrideView(view, .05f, 1) && view.eye == stock.eye);
  assert(!s.AllowTick());
  assert(s.OverrideView(view, .05f, 1) && Near(view.eye[2], -.05f));
  view = stock;
  assert(s.OverrideView(view, .05f, 1) && Near(view.eye[2], -.05f));
  s.Poll({.down = true}, 8);
  assert(s.AllowTick());
  s.Poll(toggle, 9);
  assert(!s.Active() && !s.AllowTick());
  s.EndScene();
  s.Poll(toggle, 10);
  assert(!s.Active() && s.AllowTick());
}

void TestRelease() {
  Session s;
  s.Poll({.r3 = true}, 0);
  assert(s.BlockGameplay(true));
  s.SetInputAvailable(false);
  assert(s.BlockGameplay(false));
  s.SetInputAvailable(true);
  s.Poll({.lx = .8f}, 10);
  assert(s.BlockGameplay(true));
  s.Poll({}, 20);
  assert(!s.BlockGameplay(false));
  s.Poll({.back = true}, 30);
  s.Poll({}, 40);
  assert(s.BlockGameplay(false));
  s.Poll({.back = true}, 50);
  s.Poll({.rt = 1}, 60);
  assert(!s.Frozen() && s.BlockGameplay(true));
  assert(!s.BlockGameplay(false));
}

void TestSceneLoss() {
  Session s;
  s.Poll({.r3 = true}, 1);
  s.Poll({}, 2);
  Pose bad = stock;
  bad.up = bad.forward;
  assert(!s.OverrideView(bad, .03f, 17) && !s.Active());
  s.Poll({}, 3);
  s.Poll({.back = true}, 4);
  s.Poll({}, 5);
  assert(!s.AllowTick());
  s.EndScene();
  assert(s.AllowTick());
}

void TestViewMatrix() {
  // Match view with origin offset. Guest Y points down, Z points forward.
  Matrix m{1,0,0,0, 0,1,0,0, 0,0,1,0, -10,20,30,1, 45};
  Pose pose = Decode(m);
  assert((pose.eye == Vec3{10,20,30}));
  assert(pose.forward == stock.forward && pose.up == stock.up && Encode(pose) == m);
  Matrix match{.707107f,.0862f,-.7018f,0, 0,.9925f,.1219f,0, .707107f,-.0862f,.7018f,0,
               29.3306f,24.2847f,51.9021f,1, 38.74f};
  auto roundTrip = Encode(Decode(match));
  for (int i=0;i<17;i++) assert(std::abs(roundTrip[i]-match[i]) < .02f);
  Camera camera;
  const Pose original = Decode(match);
  camera.Reset(original);
  for (int i = 0; i < 180; ++i) {
    camera.Move({.rx = .9f, .ry = .25f}, 1.f / 60, 17);
    Pose rendered = Decode(Encode(camera.View()));
    for (int j = 0; j < 3; ++j) assert(Near(rendered.eye[j], original.eye[j]));
  }
  const auto before = camera.View();
  camera.Move({.ly = 1}, 1.f / 60, 17);
  for (int i = 0; i < 3; ++i) {
    assert(Near(camera.View().eye[i] - before.eye[i], before.forward[i] * 17 / 60));
  }
}

void TestFocusChange() {
  const Pad toggle{.r3 = true};
  for (bool active : {false, true}) {
    for (bool frozen : {false, true}) {
      Session s;
      if (active) s.Poll(toggle, 0);
      s.Poll({}, 1);
      if (frozen) s.Poll({.back = true}, 2);
      s.Poll({.lx = 1}, 3);
      Pose view = stock;
      for (int i = 0; i < 2; ++i) {
        assert(s.AllowTick() == !frozen);
        assert(s.OverrideView(view, .05f, 1) == active);
      }
      const auto eye = view.eye;
      if (active) assert(eye != stock.eye);
      s.Poll({.back = true, .down = true, .lx = 1}, 4);
      s.SuspendInput();
      s.Poll({}, 5);
      s.Poll(toggle, 6);
      assert(s.Active() == active && s.Frozen() == frozen);
      assert(s.AllowTick() == !frozen);
      view = stock;
      assert(s.OverrideView(view, .05f, 1) == active && view.eye == eye);
      s.SetInputAvailable(true);
      s.Poll({.back = true, .down = true}, 1000);
      s.Poll({}, 1001);
      assert(s.Active() == active && s.Frozen() == frozen);
      assert(s.AllowTick() == !frozen);
      view = stock;
      assert(s.OverrideView(view, .05f, 1) == active && view.eye == eye);
      s.Poll({.back = true}, 1002);
      s.Poll({}, 1003);
      assert(s.Frozen() != frozen);
      s.Poll(toggle, 1004);
      assert(s.Active() != active);
    }
  }
}

void TestQuickSettings() {
  for (Pad first : {Pad{}, Pad{.back = true}, Pad{.start = true}}) {
    Session s;
    s.Poll(first, 0, true);
    assert(!s.TakeStart());
    s.SuspendInput();  // F4 or the SDK captured Back + Start.
    assert(s.AllowTick() && !s.Active());
    s.SetInputAvailable(true);
    s.Poll(first, 1, true);
    s.Poll({}, 2, true);
    assert(!s.TakeStart() && s.AllowTick() && !s.Active());
    s.Poll({.start = true}, 3);
    assert(!s.TakeStart());
    s.Poll({}, 4);
    assert(s.TakeStart() && !s.TakeStart());
  }
}

void TestInputLoss() {
  Session s;
  s.Poll({.back = true}, 0);
  s.SetInputAvailable(false);  // Disconnect during a pending Back press.
  s.Poll({}, 1);
  s.SetInputAvailable(true);
  s.Poll({.back = true}, 2);
  s.Poll({}, 3);
  assert(!s.Frozen());
  s.Poll({.back = true}, 4);
  s.Poll({}, 5);
  assert(s.Frozen());
  s.SetInputAvailable(false);  // NOP driver still returns a successful read.
  assert(s.AllowTick() && s.BlockGameplay(false));
  s.SetInputAvailable(true);
  assert(s.BlockGameplay(true));
  assert(!s.BlockGameplay(false));
}

void TestCameraCut() {
  Session s;
  s.Poll({.r3 = true}, 0);
  s.Poll({}, 1);
  s.Poll({.back = true}, 2);
  s.Poll({}, 3);
  Pose view = stock;
  assert(s.OverrideView(view, .01f, 1, 1));
  view.eye[0] += 5;
  assert(s.OverrideView(view, .01f, 1, 1) && view.eye == stock.eye);
  view.eye[0] += 5;
  assert(s.OverrideView(view, .01f, 1, 2) && view.eye[0] == stock.eye[0] + 5);
  assert(s.Active() && !s.AllowTick());
}

void TestFollow() {
  // A wrestler's own camera has to keep its place in the scene when the scene camera moves.
  auto pose = [](Vec3 eye, float yaw, float fov) {
    return Encode({eye, {std::sin(yaw), 0, -std::cos(yaw)}, {0, 1, 0}, fov});
  };
  auto close = [](const Matrix& a, const Matrix& b) {
    for (size_t i = 0; i < a.size(); ++i) if (std::abs(a[i] - b[i]) > .01f) return false;
    return true;
  };
  const auto stock = pose({0, 12, 20}, 0, 45), moved = pose({-35, 14, 8}, 1.2f, 45);
  const auto own = pose({3, 10, 25}, .3f, 45);
  assert(close(Follow(own, stock, stock), own));
  assert(close(Follow(stock, stock, moved), moved));
  const auto followed = Follow(own, stock, moved);
  assert(!close(followed, own) && close(Follow(followed, moved, stock), own));
  auto zoomed = stock;
  zoomed[16] = 20;
  assert(std::abs(Follow(stock, stock, zoomed)[16] - 20) < .01f);
}

int main() {
  TestFreeCameraOnFreeze();
  TestParkedMovement();
  TestFollow();
  TestFocusChange();
  TestQuickSettings();
  TestCameraCut();
  TestInputLoss();
  TestRelease();
  TestOwnership();
  TestSceneLoss();
  TestViewMatrix();
  TestCamera();
  TestCameraHud();
  TestButtons();
  TestOrbit();
  TestStepping();
}
