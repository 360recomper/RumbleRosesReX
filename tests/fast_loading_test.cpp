#include "fast_loading.h"

#include <cassert>

using namespace rrxx::loading;

static_assert(fast_io_worker && fast_locker_load && fast_bpe);

static void test_worker_delay() {
  assert(workerDelay(16, true, true) == 1);
  assert(workerDelay(16, true, false) == 16);
  assert(workerDelay(16, false, true) == 16);
  assert(workerDelay(8, true, true) == 8);
}

static void test_loader_stop() {
  assert(drain(64, [] { return false; }) == 1);
  assert(drain(4, [] { return true; }) == 4);
  int n = 0;
  assert(drain(24, [&] { return ++n < 3; }) == 3);
  assert(!partReady(8, 8));
  assert(!partReady(17, 20));
  assert(partReady(11, 12));
  assert(!coordinatorReady(11, 12));
  assert(!coordinatorReady(3, 3));
  assert(coordinatorReady(0, 1));
  assert(coordinatorReady(3, 4));
}

static void test_texture_progress() {
  // Phase 0 may skip unrelated entries before finding a texture.
  assert(textureReady(0, 0, 24, 1));
  assert(textureReady(24, 0, 24, 1));
  assert(textureReady(24, 1, 24, 2));
  assert(textureReady(24, 2, 24, 3));
  assert(textureReady(24, 3, 25, 0));
  assert(!textureReady(24, 0, 23, 1));
  assert(!textureReady(24, 1, 24, 1));
  assert(!textureReady(24, 1, 25, 2));
  assert(!textureReady(24, 2, 24, 0));
  assert(!textureReady(24, 3, 24, 4));
  assert(!textureReady(24, 4, 24, 5));
  assert(!textureReady(UINT32_MAX, 3, 0, 0));
}

int main() {
  test_texture_progress();
  test_loader_stop();
  test_worker_delay();
}
