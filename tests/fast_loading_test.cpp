#include "fast_loading.h"

#include <cassert>

using namespace rrxx::loading;

static void test_worker_delay() {
  assert(workerDelay(16, true, true) == 1);
  assert(workerDelay(16, true, false) == 16);
  assert(workerDelay(16, false, true) == 16);
  assert(workerDelay(8, true, true) == 8);
}

int main() {
  test_worker_delay();
}
