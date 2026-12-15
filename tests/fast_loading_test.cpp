#include "fast_loading.h"

#include <cassert>

using namespace rrxx::loading;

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

int main() {
  test_loader_stop();
  test_worker_delay();
}
