#include "customization_sliders.h"

#include <cassert>
#include <cmath>

using namespace rrxx::sliders;

static void TestSignedStats() {
  assert(ForStats(32, -25).kg == 37);
  assert(ForStats(32, -25).mean == 0);
  assert(ForStats(37, -1).mean == 0);
  assert(ForStats(59, 75).kg == 59);
  assert(ForStats(59, 75).mean / 5 == 15);
  assert(ForStats(83, 125).mean / 5 == 25);
  assert(ForStats(-40, -300).kg == 37);
  assert(ForStats(-40, -300).mean == 0);
  assert(ForStats(500, 1000).kg == 255);
  assert(ForStats(500, 1000).mean == 255);
}

static void TestLimits() {
  assert(!Limits(false, false));
  assert((Limits(true, false) == Range{0, 100}));
  assert((Limits(false, true) == Range{INT32_MIN, INT32_MAX}));
  assert(Limits(true, true) == Limits(false, true));
}

static void TestDowngrade() {
  assert(Step(500, 499, {0, 100}) == 100);
  assert(Step(-500, -499, {0, 100}) == 0);
  assert(Step(125, 124, {0, 100}) == 100);
  assert(Step(-25, -24, {0, 100}) == 0);
  assert(Step(50, 49, {50, 100}) == 49);  // Native boundary feedback.
  assert(Step(-25, -24, {50, 100}) == 50);
  assert(Step(500, 499, {0, 100}) == 100);
  assert(Step(-500, -499, {0, 100}) == 0);
  assert(Step(125, 124, {100, 0}) == 124);
}

static void TestUnboundedSteps() {
  Range bar{0, 100};
  for (int v : {50, 0, -1, -125, -500, 125, 500, 2000, INT32_MAX, INT32_MIN}) {
    bar = Expand(bar, v);
    assert(bar.low <= v && v <= bar.high);
    assert(v == INT32_MIN || bar.low < v);
    assert(v == INT32_MAX || bar.high > v);
    assert(int64_t(bar.high) - bar.low <= INT32_MAX);
  }
  assert(Step(INT32_MAX, INT32_MIN, Unbounded) == INT32_MAX);
  assert(Step(INT32_MIN, INT32_MAX, Unbounded) == INT32_MIN);
}

static void TestHeightLimits() {
  assert(!HeightLimits(false, false));
  assert((HeightLimits(true, false) == Range{165, 180}));
  assert((HeightLimits(false, true) == Range{155, 190}));
  assert(HeightLimits(true, true) == HeightLimits(false, true));
}

static void TestVisualLimits() {
  for (int p : {INT32_MIN, -500, -25, -1, 101, 125, 500, INT32_MAX}) {
    assert(Extrapolate(true, p));
    assert(!Extrapolate(false, p));
  }
  for (int p : {0, 50, 100})
    assert(!Extrapolate(true, p));
}

static void TestRosterRemap() {
  for (int channel = 1; channel <= 5; ++channel) {
    assert(ExtrapolateRemap(channel, 1.375));
    assert(ExtrapolateRemap(channel, -0.25));
    for (double factor : {0.0, 0.5, 1.0}) assert(!ExtrapolateRemap(channel, factor));
    assert(!ExtrapolateRemap(channel, INFINITY));
    assert(!ExtrapolateRemap(channel, NAN));
  }
  assert(!ExtrapolateRemap(0, 1.75));  // Height
  assert(!ExtrapolateRemap(6, 1.75));
}

static void TestTextureChannels() {
  assert(Channel(-1) == 0);
  assert(Channel(0) == 0);
  assert(Channel(127.75) == 127);
  assert(Channel(255) == 255);
  assert(Channel(256) == 255);
  for (int i = 0; i < 256; ++i) assert(Channel(i) == i);
}

int main() {
  TestRosterRemap();
  TestUnboundedSteps();
  TestTextureChannels();
  TestDowngrade();
  TestSignedStats();
  TestVisualLimits();
  TestHeightLimits();
  TestLimits();
}
