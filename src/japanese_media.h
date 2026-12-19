#pragma once

#include <rex/filesystem/devices/host_path_entry.h>
#include <rex/filesystem/vfs.h>
#include <rex/logging.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace rrxx {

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
    if (!file.entry || !file.entry->is_read_only() ||
        !fs::equivalent(file.entry->host_path(), assets / file.guest, ec) ||
        fs::file_size(root / file.source, ec) != file.size) {
      REXLOG_WARN("Japanese voices unavailable: missing file or mod conflict at {}", file.guest);
      return;
    }
  }
  for (size_t i = 0; i < count; ++i) {
    files[i].entry->SetFileOverride(root / files[i].source);
    REXLOG_INFO("Japanese media: {} -> {}", files[i].guest, files[i].source);
  }
}

}  // namespace rrxx
