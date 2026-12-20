#include "../src/japanese_media.h"
#include <rex/filesystem/devices/host_path_device.h>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace rex::filesystem;

void Check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

void MakeFile(const fs::path& path, size_t length) {
  fs::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary).seekp(length - 1).put('!');
}

int main() try {
  auto root = fs::current_path();
  auto assets = root / "external" / "assets";
  auto cache = root / "japanese-media";
  auto mods = root / "custom";
  MakeFile(assets / "pac/sound_e.pac", 11);
  MakeFile(assets / "pac/sound.pac", 128059392);
  MakeFile(assets / "movies/movie100.wmv", 13);
  MakeFile(assets / "movies/movie101.wmv", 14);
  MakeFile(assets / "movies/Tutorial000.wmv", 15);
  MakeFile(cache / "pac/sound.pac", 128059392);
  MakeFile(cache / "movies/movie000.wmv", 109502038);
  MakeFile(cache / "movies/movie001.wmv", 89206338);
  MakeFile(mods / "movies/Tutorial000.wmv", 16);

  auto run = [&](bool japan, const char* choice, bool mod, size_t sound, bool movies) {
    std::ofstream(root / "japanese-voices.txt") << choice;
    VirtualFileSystem vfs;
    auto mount = std::make_unique<HostPathDevice>("\\Device\\Test", assets, true);
    if (mod) mount->set_overlay_path(mods);
    Check(mount->Initialize(), "mount");
    vfs.RegisterDevice(std::move(mount));
    vfs.RegisterSymbolicLink("game:", "\\Device\\Test");
    vfs.RegisterSymbolicLink("d:", "\\Device\\Test");
    rrxx::ConfigureJapaneseMedia(vfs, assets, root, japan);
    auto entry = [&](const char* path) {
      auto e = dynamic_cast<HostPathEntry*>(vfs.ResolvePath(path));
      Check(e != nullptr, path);
      return e;
    };
    auto e = entry("d:\\PAC\\SOUND_E.PAC");
    Check(e->size() == sound, "voice bank");
    if (sound == 128059392)
      Check(fs::equivalent(e->host_path(), (japan ? assets : cache) / "pac/sound.pac"), "source");
    Check(entry("game:\\movies\\movie100.wmv")->size() == (movies ? 109502038 : 13), "opening");
    const bool ownOpening = mod && fs::exists(mods / "movies/movie100.wmv");
    Check(entry("game:\\movies\\movie101.wmv")->size() == (movies || ownOpening ? 89206338 : 14), "credits");
    Check(entry("d:\\movies\\Tutorial000.wmv")->size() == (mod ? 16 : 15), "tutorial");
  };

  run(false, "", false, 11, false);
  run(false, "usa:on", true, 128059392, true);
  run(false, "usa:off", false, 11, false);
  run(true, "", false, 128059392, false);
  run(true, "japan:off", false, 11, false);
  MakeFile(mods / "pac/sound_e.pac", 17);
  run(false, "usa:on", true, 17, true);
  run(true, "japan:on", true, 17, false);
  run(false, "usa:on", false, 128059392, true);
  fs::remove(mods / "pac/sound_e.pac");
  MakeFile(mods / "movies/movie100.wmv", 13);
  run(false, "usa:on", true, 128059392, false);
  fs::remove(mods / "movies/movie100.wmv");
  MakeFile(mods / "pac/sound_e.pac", 17);
  _putenv_s("RRXX_SKIP_JAPANESE_MEDIA", "1");
  run(false, "usa:on", false, 11, false);
  _putenv_s("RRXX_SKIP_JAPANESE_MEDIA", "");
  fs::resize_file(cache / "movies/movie001.wmv", 1);
  run(false, "usa:on", false, 11, false);
  Check(fs::file_size(assets / "pac/sound_e.pac") == 11, "stock changed");
  Check(fs::file_size(mods / "pac/sound_e.pac") == 17, "mod changed");
  std::cout << "PASS media routing\n";
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
