#pragma once

#include <rex/filesystem/devices/host_path_entry.h>
#include <rex/filesystem/vfs.h>
#include <rex/logging.h>

#include "voice_merge.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace rrxx {

// The game folder holds one merged bank. Rebuild it when any of its three sources changes.
inline std::filesystem::path MergedVoices(const std::filesystem::path& stock, const std::filesystem::path& mod,
                                          const std::filesystem::path& japanese, const std::filesystem::path& game) {
  namespace fs = std::filesystem;
  const auto bank = game / "japanese-voices-mod.pac", stampFile = game / "japanese-voices-mod.txt";
  std::error_code ec;
  std::ostringstream stamp;
  stamp << "v1";
  for (const auto& path : {stock, mod, japanese}) {
    stamp << ' ' << fs::file_size(path, ec);
    stamp << ' ' << fs::last_write_time(path, ec).time_since_epoch().count();
  }
  std::string previous;
  if (std::ifstream in(stampFile); in) std::getline(in, previous);
  if (previous == stamp.str() && fs::exists(bank, ec)) return bank;
  fs::remove(stampFile, ec);
  if (!voices::Merge(stock, mod, japanese, bank)) return {};
  std::ofstream(stampFile) << stamp.str();
  return bank;
}

// The game looks up individual children of the PAC and movie directories.
// Bind their backing files after the mods overlay, before the first guest open.
inline void ConfigureJapaneseMedia(rex::filesystem::VirtualFileSystem& vfs,
                                   const std::filesystem::path& assets,
                                   const std::filesystem::path& game, bool japan) {
  namespace fs = std::filesystem;
  using rex::filesystem::HostPathEntry;
  size_t skip = 0;
  if (getenv_s(&skip, nullptr, 0, "RRXX_SKIP_JAPANESE_MEDIA") == 0 && skip) return;
  std::ifstream in(game / "japanese-voices.txt");
  std::string choice;
  std::getline(in, choice);
  if (japan ? choice == "japan:off" : choice != "usa:on") return;

  struct Mapping {
    const char* guest;
    const char* source;
    uintmax_t size;
    HostPathEntry* entry = nullptr;
    bool modded = false;
  };
  Mapping files[] = {
      {"pac\\sound_e.pac", "pac/sound.pac", 128059392},
      {"movies\\movie100.wmv", "movies/movie000.wmv", 109502038},
      {"movies\\movie101.wmv", "movies/movie001.wmv", 89206338},
  };
  const auto root = japan ? assets : game / "japanese-media";
  const size_t count = japan ? 1 : std::size(files);
  for (size_t i = 0; i < count; ++i) {
    auto& file = files[i];
    file.entry = dynamic_cast<HostPathEntry*>(vfs.ResolvePath(std::string("game:\\") + file.guest));
    std::error_code ec;
    if (!file.entry || !file.entry->is_read_only() || fs::file_size(root / file.source, ec) != file.size) {
      REXLOG_WARN("Japanese voices unavailable: missing file at {}", file.guest);
      return;
    }
    file.modded = !fs::equivalent(file.entry->host_path(), assets / file.guest, ec);
  }
  for (size_t i = 0; i < count; ++i) {
    auto& file = files[i];
    auto source = root / file.source;
    if (file.modded && i) {
      REXLOG_INFO("Japanese media: {} stays with the mod", file.guest);
      continue;
    }
    if (file.modded) {
      // Song lists and voices share this bank. Keep the mod's entries and take the rest from the disc.
      source = MergedVoices(assets / file.guest, file.entry->host_path(), source, game);
      if (source.empty()) {
        REXLOG_WARN("Japanese voices unavailable: cannot combine them with the mod's {}", file.guest);
        continue;
      }
    }
    file.entry->SetFileOverride(source);
    REXLOG_INFO("Japanese media: {} -> {}{}", file.guest, file.source, file.modded ? " with mod changes" : "");
  }
}

}  // namespace rrxx
