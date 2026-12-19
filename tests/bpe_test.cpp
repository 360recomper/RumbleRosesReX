#include "bpe.h"

#include <array>
#include <cassert>
#include <vector>

using rrxx::loading::decodeBpe;

static void test_bpe_blocks() {
  const uint8_t literal[]{0xff, 0x80, 0xfe, 2, 0, 'A', 'B'};
  const uint8_t pair[]{0, 'A', 'B', 0xff, 0x81, 0xfd, 1, 0, 0};
  uint8_t out[2]{};
  assert(decodeBpe(literal, out) && out[0] == 'A' && out[1] == 'B');
  assert(decodeBpe(pair, out) && out[0] == 'A' && out[1] == 'B');
  std::vector<uint8_t> both(std::begin(pair), std::end(pair));
  both.insert(both.end(), std::begin(literal), std::end(literal));
  std::array<uint8_t, 4> result{};
  assert(decodeBpe(both, result));
  assert((result == std::array<uint8_t, 4>{'A', 'B', 'A', 'B'}));
  for (size_t i = 0; i < both.size(); ++i) {
    assert(!decodeBpe(std::span(both).first(i), result));
  }
  assert(!decodeBpe(pair, std::span(out).first(1)));
  assert(!decodeBpe(both, out));
}

static void test_bpe_rejection() {
  const uint8_t cycle[]{1, 1, 'A', 0, 'B', 0xff, 0x82, 0xfc, 1, 0, 0};
  const uint8_t skipOverflow[]{0xff, 0x80, 0xff};
  const uint8_t runOverflow[]{0xff, 0x80, 0x7f};
  const uint8_t empty[]{0xff, 0x80, 0xfe, 0, 0};
  const uint8_t extra[]{0xff, 0x80, 0xfe, 3, 0, 'A', 'B', 'C'};
  uint8_t guarded[]{17, 0, 0, 19};
  auto out = std::span(guarded).subspan(1, 2);
  assert(!decodeBpe(cycle, out));
  assert(!decodeBpe(skipOverflow, out));
  assert(!decodeBpe(runOverflow, out));
  assert(!decodeBpe(empty, out));
  assert(!decodeBpe(extra, out));
  assert(guarded[0] == 17 && guarded[3] == 19);
}

static void test_bpe_asset() {
  using namespace rrxx::loading;
  uint8_t src[]{'B','P','E',' ',0,1,0,0,7,0,0,0,2,0,0,0,0xff,0x80,0xfe,2,0,'A','B'};
  uint8_t dst[]{11, 0, 0, 19};
  auto buf = std::span(dst).subspan(1, 2);
  assert(decodeAsset(src, buf) == Result::success);
  assert(dst[1] == 'A' && dst[2] == 'B');
  src[5] = 2;
  assert(decodeAsset(src, buf) == Result::fallback);
  src[5] = 1;
  assert(decodeAsset(src, buf.first(1)) == Result::invalid);
  assert(decodeAsset(std::span(src).first(22), buf) == Result::invalid);
  src[12] = 0;
  assert(decodeAsset(src, buf) == Result::invalid);
  src[21] = 'X';
  src[12] = 1;
  assert(decodeAsset(src, buf) == Result::invalid);
  assert(dst[0] == 11 && dst[1] == 'A' && dst[2] == 'B' && dst[3] == 19);
}

static void test_archive_bounds() {
  using namespace rrxx::loading;
  uint8_t pac[44]{'P','A','C','H',1,0,0,0, 0,0,0,0, 1,0,0,0, 23,0,0,0};
  auto entry = assetEntry(pac, 20, 0, 21);
  assert(entry.size() == 23 && entry.data() == pac + 21);
  assert(assetEntry(std::span(pac).first(43), 20, 0, 21).empty());
  assert(assetEntry(pac, 20, 1, 21).empty());
  assert(assetEntry(pac, 20, 0, 20).empty());
  assert(assetEntry(pac, 8, 0, 9).empty());
  pac[16] = 0;
  assert(assetEntry(pac, 20, 0, 21).empty());
  pac[7] = 0xff;
  assert(assetEntry(pac, 20, 0, 21).empty());
  uint64_t r3 = 123;
  assert(!finishAsset(r3, Result::fallback) && r3 == 123);
  assert(finishAsset(r3, Result::invalid) && !r3);
  assert(finishAsset(r3, Result::success) && r3 == 1);
}

int main() {
  test_archive_bounds();
  test_bpe_asset();
  test_bpe_blocks();
  test_bpe_rejection();
}
