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

int main() {
  TestChord();
  TestStepping();
}
