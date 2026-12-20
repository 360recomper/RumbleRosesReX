#pragma once

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

// Keep a mod's changes to sound_e.pac while the voices come from the Japanese bank.
// Only entries the mod changed against the disc copy replace the Japanese ones.
namespace rrxx::voices {

struct Pac {
  struct Entry {
    std::string key;         // group/name
    uint32_t offset, units;  // file offset, size in 256-byte units
    size_t record;           // directory position
  };
  std::vector<uint8_t> data;
  std::vector<Entry> entries;
  std::vector<size_t> groups;
  size_t directoryEnd = 0, footer = 0;
};

inline uint32_t Le32(const uint8_t* p) {
  return p[0] | p[1] << 8 | p[2] << 16 | uint32_t(p[3]) << 24;
}
inline void PutLe32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> 8 * i);
}

constexpr size_t kPacDirectory = 0x800, kPacData = 0x4000, kPacBlock = 0x800, kPacRecord = 12;

inline std::optional<Pac> ReadPac(const std::filesystem::path& path) {
  std::error_code ec;
  const auto size = std::filesystem::file_size(path, ec);
  if (ec || size < kPacData + kPacBlock || size > 0x20000000) return {};
  Pac pac;
  pac.data.resize(size);
  std::ifstream in(path, std::ios::binary);
  if (!in.read(reinterpret_cast<char*>(pac.data.data()), std::streamsize(size)) ||
      std::memcmp(pac.data.data(), "EPAC", 4)) return {};
  const uint64_t payload = Le32(pac.data.data() + 8);
  if (payload % kPacBlock || kPacData + payload > size) return {};
  pac.footer = kPacData + payload;
  std::string group;
  uint32_t block = 0;
  size_t pos = kPacDirectory;
  for (; pos + kPacRecord <= kPacData; pos += kPacRecord) {
    const uint8_t* raw = pac.data.data() + pos;
    if (!Le32(raw)) break;
    const std::string name(reinterpret_cast<const char*>(raw), 4);
    const uint32_t offset = Le32(raw + 4), units = Le32(raw + 8);
    // Group records hold a tag here instead of the running block, which follows in the third word.
    if (offset != block) {
      group = name;
      pac.groups.push_back(pos);
      continue;
    }
    const uint64_t start = kPacData + uint64_t(offset) * kPacBlock;
    if (start + uint64_t(units) * 256 > pac.footer) return {};
    pac.entries.push_back({group + "/" + name, uint32_t(start), units, pos});
    block += (units + 7) / 8;
  }
  if (pac.entries.empty() || pos + kPacRecord > kPacData) return {};
  pac.directoryEnd = pos;
  return pac;
}

inline const Pac::Entry* Find(const Pac& pac, const std::string& key) {
  for (const auto& entry : pac.entries)
    if (entry.key == key) return &entry;
  return nullptr;
}

// Returns false without touching the output when the three banks do not line up.
inline bool Merge(const std::filesystem::path& stockPath, const std::filesystem::path& modPath,
                  const std::filesystem::path& japanesePath, const std::filesystem::path& output) {
  const auto stock = ReadPac(stockPath), mod = ReadPac(modPath), japanese = ReadPac(japanesePath);
  if (!stock || !mod || !japanese) return false;
  std::vector<const Pac::Entry*> replace(japanese->entries.size());
  for (const auto& entry : mod->entries) {
    const auto* original = Find(*stock, entry.key);
    if (original && original->units == entry.units &&
        !std::memcmp(stock->data.data() + original->offset, mod->data.data() + entry.offset,
                     size_t(entry.units) * 256)) continue;
    const auto* target = Find(*japanese, entry.key);
    if (!target) return false;
    replace[size_t(target - japanese->entries.data())] = &entry;
  }

  std::vector<uint8_t> out(japanese->data.begin(), japanese->data.begin() + kPacData);
  size_t group = 0;
  uint32_t block = 0;
  auto writeGroups = [&](size_t before) {
    for (; group < japanese->groups.size() && japanese->groups[group] < before; ++group) {
      PutLe32(out.data() + japanese->groups[group] + 8, block);
    }
  };
  for (size_t i = 0; i < japanese->entries.size(); ++i) {
    const auto& entry = japanese->entries[i];
    const auto& source = replace[i] ? *replace[i] : entry;
    const auto& data = replace[i] ? mod->data : japanese->data;
    writeGroups(entry.record);
    PutLe32(out.data() + entry.record + 4, block);
    PutLe32(out.data() + entry.record + 8, source.units);
    const uint32_t blocks = (source.units + 7) / 8;
    out.insert(out.end(), data.begin() + source.offset, data.begin() + source.offset + size_t(source.units) * 256);
    block += blocks;
    out.resize(kPacData + size_t(block) * kPacBlock);
  }
  writeGroups(japanese->directoryEnd);
  PutLe32(out.data() + 8, uint32_t(out.size() - kPacData));
  out.insert(out.end(), japanese->data.begin() + japanese->footer, japanese->data.end());

  std::error_code ec;
  auto temp = output;
  temp += ".tmp";
  {
    std::ofstream file(temp, std::ios::binary | std::ios::trunc);
    file.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
    file.close();
    if (!file) {
      std::filesystem::remove(temp, ec);
      return false;
    }
  }
  std::filesystem::rename(temp, output, ec);
  if (ec) std::filesystem::remove(temp, ec);
  return !ec && std::filesystem::exists(output);
}

}  // namespace rrxx::voices
