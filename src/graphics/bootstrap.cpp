#include "bootstrap.h"
#include <windows.h>
#include <fstream>
#include <mutex>

namespace rrxx::graphics {
namespace fs = std::filesystem;
static std::mutex mutex;
static PresentInfoV1 info{};
static Request settings;

extern "C" void RRXXRecordPresent(unsigned w, unsigned h, unsigned fw, unsigned fh, bool fsr) {
    if (settings.mode == Mode::Off) return;
    std::lock_guard guard(mutex);
    info = {info.frame + 1, w,h,fw,fh,fsr};
}
extern "C" __declspec(dllexport) bool RRXXGetPresentInfo(PresentInfoV1* out) {
    if (!out) return false;
    std::lock_guard guard(mutex);
    *out = info;
    return info.frame != 0;
}
extern "C" __declspec(dllexport) bool RRXXGetGraphicsRequest(uint32_t version, uint32_t* mode, bool* nr) {
    if (version != 1 || !mode || !nr) return false;
    *mode = static_cast<uint32_t>(settings.mode);
    *nr = settings.nr;
    return true;
}

extern "C" __declspec(dllexport) const char RRXX_GRAPHICS_V1[] = "1";
#ifdef RRXX_GRAPHICS_TEST_MODES
extern "C" __declspec(dllexport) const char RRXX_GRAPHICS_TEST_ONLY[] = "test";
#endif

bool startClient(const fs::path& root, Request request, bool native) noexcept try {
    if (!native || request.mode == Mode::Off || !root.is_absolute()) return false;
    auto game = root.parent_path() / "game";
    for (auto name : {"ReShade.ini","ReShade64.dll","dxgi.dll","d3d12.dll"})
        if (fs::exists(game / name)) return false;
    constexpr auto key = L"RESHADE_BASE_PATH_OVERRIDE";
    if (GetEnvironmentVariableW(key,nullptr,0) || GetModuleHandleW(L"ReShade64.dll")) return false;
    // Hold until process exit so setup cannot change files during host startup.
    auto lock = CreateFileW((root/".lock").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if (lock == INVALID_HANDLE_VALUE) return false;
    if (!inspect(root).base) { CloseHandle(lock); return false; }
    auto src = root / "client";
    auto session = root / "sessions" / (std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64()));
    fs::create_directories(session);
    auto dir = session / "client";
    fs::copy(src,dir,fs::copy_options::recursive);
    std::ifstream in(dir/"ReShade.ini");
    std::string ini{std::istreambuf_iterator<char>(in),{}};
    in.close();
    auto path = dir.u8string();
    std::string base(path.begin(), path.end());
    for (size_t pos = 0; (pos = ini.find("@DLSS5@",pos)) != std::string::npos; pos += base.size())
        ini.replace(pos,7,base);
    if (!(std::ofstream(dir/"ReShade.ini",std::ios::binary) << ini)) return false;
    settings = request;
    const auto dll = dir / "ReShade64.dll";
    if (!SetEnvironmentVariableW(key,dir.c_str())) return false;
    auto loaded = LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetEnvironmentVariableW(key,nullptr);
    if (!loaded) { settings = {}; CloseHandle(lock); }
    return loaded != nullptr;
} catch (...) { return false; }
}
