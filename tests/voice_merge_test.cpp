// voice_merge_test [stock.pac mod.pac]: the optional pair must round-trip exactly.
#include "voice_merge.h"

#include <cstdio>
#include <cstdlib>
#include <utility>

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

struct Item { const char* name; size_t units; uint8_t fill; };

Bytes MakePac(const std::vector<Item>& items, uint8_t footer) {
  using namespace rrxx::voices;
  Bytes d(kPacData);
  std::memcpy(d.data(), "EPAC", 4);
  size_t pos = kPacDirectory;
  auto record = [&](const char* name, uint32_t a, uint32_t b) {
    std::memcpy(d.data() + pos, name, 4);
    PutLe32(d.data() + pos + 4, a);
    PutLe32(d.data() + pos + 8, b);
    pos += kPacRecord;
  };
  record("XACT", 0x01510072, 0);
  uint32_t block = 0;
  for (const auto& item : items) {
    record(item.name, block, uint32_t(item.units));
    d.insert(d.end(), item.units * 256, item.fill);
    block += uint32_t((item.units + 7) / 8);
    d.resize(kPacData + size_t(block) * kPacBlock);
  }
  PutLe32(d.data() + 8, uint32_t(d.size() - kPacData));
  d.insert(d.end(), kPacBlock, footer);
  return d;
}

void Write(const fs::path& p, const Bytes& d) {
  std::ofstream(p, std::ios::binary).write(reinterpret_cast<const char*>(d.data()), std::streamsize(d.size()));
}
Bytes Read(const fs::path& p) {
  std::ifstream in(p, std::ios::binary);
  return Bytes(std::istreambuf_iterator<char>(in), {});
}

int main(int argc, char** argv) {
  using rrxx::voices::Merge;
  const auto dir = fs::temp_directory_path() / ("rrxx-voices-" + std::to_string(std::rand()) + "-" + std::to_string(uintptr_t(&argc)));
  fs::create_directories(dir);
  const auto stock = dir / "stock", mod = dir / "mod", japan = dir / "japan", out = dir / "out";

  // The mod grows the song list across a block. The Japanese voices have their own sizes.
  Write(stock, MakePac({{"ME00", 7, 1}, {"VO00", 20, 2}, {"VO01", 9, 3}}, 4));
  Write(mod, MakePac({{"ME00", 18, 9}, {"VO00", 20, 2}, {"VO01", 9, 3}}, 4));
  Write(japan, MakePac({{"ME00", 7, 1}, {"VO00", 33, 5}, {"VO01", 4, 6}}, 7));
  CHECK(Merge(stock, mod, japan, out));
  CHECK(Read(out) == MakePac({{"ME00", 18, 9}, {"VO00", 33, 5}, {"VO01", 4, 6}}, 7));

  // Same size, new contents. A mod's own voice still wins for that wrestler.
  Write(mod, MakePac({{"ME00", 7, 1}, {"VO00", 20, 8}, {"VO01", 9, 3}}, 4));
  CHECK(Merge(stock, mod, japan, out));
  CHECK(Read(out) == MakePac({{"ME00", 7, 1}, {"VO00", 20, 8}, {"VO01", 4, 6}}, 7));
  CHECK(Merge(stock, stock, japan, out) && Read(out) == Read(japan));

  // Unknown or damaged banks leave the previous output alone.
  const auto before = Read(out);
  Write(mod, MakePac({{"ME00", 7, 1}, {"NEW0", 2, 8}}, 4));
  CHECK(!Merge(stock, mod, japan, out));
  auto cut = MakePac({{"ME00", 7, 1}, {"VO00", 20, 2}}, 4);
  cut.resize(cut.size() - 0x2000);
  Write(mod, cut);
  CHECK(!Merge(stock, mod, japan, out));
  Write(mod, Bytes(17, '!'));
  CHECK(!Merge(stock, mod, japan, out) && !Merge(stock, dir / "missing", japan, out));
  CHECK(Read(out) == before && !fs::exists(dir / "out.tmp"));

  if (argc == 3) {
    CHECK(Merge(argv[1], argv[2], argv[1], out));
    CHECK(Read(out) == Read(argv[2]));
    std::puts("Real banks match");
  }
  fs::remove_all(dir);
  std::puts("PASS voice merge");
}
