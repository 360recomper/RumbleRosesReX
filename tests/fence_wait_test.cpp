#include "../src/fence_wait.h"

using namespace rrxx::fence;

static_assert(baseSites.swap == 0x82080A98 && baseSites.retry == 0x8206ED48);
static_assert(tu2Sites.swap == 0x82080BD0 && tu2Sites.retry == 0x8206EE88);
static_assert(baseSites.frameFence(0x8206F0F0, 15));
static_assert(baseSites.frameFence(0x8206F100, 15));
static_assert(tu2Sites.frameFence(0x8206F230, 15));
static_assert(tu2Sites.frameFence(0x8206F240, 15));
static_assert(!baseSites.frameFence(tu2Sites.current, 15));
static_assert(!tu2Sites.frameFence(baseSites.prior, 15));
static_assert(!baseSites.frameFence(baseSites.current, 14));
static_assert(!tu2Sites.frameFence(tu2Sites.prior, 14));

int main() {}
