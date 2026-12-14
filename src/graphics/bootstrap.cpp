#include "bootstrap.h"
#include <windows.h>
#include <fstream>
#include <mutex>

namespace rrxx::graphics {
namespace fs = std::filesystem;
static std::mutex mutex;
static PresentInfoV1 info{};
static Request settings;
static bool loadedClient{};

void beforeOverlay(uint32_t width, uint32_t height, bool (*submitScene)()) {
    if (!loadedClient) return;
    uint64_t frame;
    {
        std::lock_guard guard(mutex);
        static uint64_t lastOverlay{};
        if (settings.mode == Mode::Off || !eligible(info,width,height,lastOverlay)) return;
        lastOverlay = frame = info.frame;
    }
    auto addon = GetModuleHandleW(L"rrxx_graphics.addon64");
    auto render = addon ? reinterpret_cast<void(*)(uint64_t,bool)>(
        GetProcAddress(addon,"RRXXBeforeOverlay")) : nullptr;
    if (render) render(frame,submitScene());
}

void updateRequest(Request request) {
    std::lock_guard guard(mutex);
    settings = request;
}

#ifdef RRXX_GRAPHICS_TEST_MODES
// One renderer thread. A mapped file survives the game's hard exit without per-frame I/O.
struct Capture {
    int64_t count, hz, pid;
    struct { int64_t tick, output; } frames[16384];
};
static Capture* capture;
static Capture* openCapture() {
    wchar_t enabled[2]{};
    if (GetEnvironmentVariableW(L"RRXX_TIMING",enabled,2)!=1 || enabled[0]!=L'1') return nullptr;
    HANDLE file = CreateFileW(L"rrxx-intervals.bin",GENERIC_READ|GENERIC_WRITE,0,nullptr,
                              CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return nullptr;
    HANDLE map = CreateFileMappingW(file,nullptr,PAGE_READWRITE,0,sizeof(Capture),nullptr);
    CloseHandle(file);
    if (!map) return nullptr;
    auto data = static_cast<Capture*>(MapViewOfFile(map,FILE_MAP_WRITE,0,0,0));
    CloseHandle(map);
    if (data) {
        LARGE_INTEGER hz;
        QueryPerformanceFrequency(&hz);
        data->hz = hz.QuadPart;
        data->pid = GetCurrentProcessId();
    }
    return data;
}
extern "C" __declspec(dllexport) void RRXXRecordOutput(uint64_t frame, bool nr) {
    if (capture && frame && frame <= std::size(capture->frames))
        capture->frames[frame-1].output = nr ? 2 : 1;
}
#endif

extern "C" void RRXXRecordPresent(unsigned w, unsigned h, unsigned fw, unsigned fh, bool fsr) {
#ifdef RRXX_GRAPHICS_TEST_MODES
    static const auto data = capture = openCapture();
    if (data && data->count < std::size(data->frames)) {
        LARGE_INTEGER tick;
        QueryPerformanceCounter(&tick);
        data->frames[data->count++].tick = tick.QuadPart;
    }
#endif
    if (!loadedClient) return;
    std::lock_guard guard(mutex);
    info = {info.frame + 1, w,h,fw,fh,fsr};
}
extern "C" __declspec(dllexport) bool RRXXGetPresentInfo(PresentInfoV1* out) {
    if (!out) return false;
    std::lock_guard guard(mutex);
    *out = info;
    return info.frame != 0;
}
extern "C" __declspec(dllexport) bool RRXXGetGraphicsRequest(uint32_t version, Request* out) {
    if (version != 2 || !out) return false;
    std::lock_guard guard(mutex);
    *out = settings;
    return true;
}

extern "C" __declspec(dllexport) const char RRXX_GRAPHICS_V1[] = "1";
#ifdef RRXX_GRAPHICS_TEST_MODES
extern "C" __declspec(dllexport) const char RRXX_GRAPHICS_TEST_ONLY[] = "test";
#endif

bool matchesGame(const fs::path& root, const fs::path& executable) {
    auto pin = root / "games" / (executable.filename().wstring() + L".sha256");
    std::ifstream file(pin, std::ios::binary);
    std::string expected(64, '\0');
    return file.read(expected.data(), expected.size()) && file.peek() == EOF &&
           expected == digest(executable);
}

bool startClient(const fs::path& executable, Request request, bool native) noexcept try {
    if (!native || !executable.is_absolute()) return false;
    auto game = executable.parent_path();
    auto root = game.parent_path() / "rrxx-graphics";
    for (auto name : {"ReShade.ini","ReShade64.dll","dxgi.dll","d3d12.dll"})
        if (fs::exists(game / name)) return false;
    constexpr auto key = L"RESHADE_BASE_PATH_OVERRIDE";
    if (GetEnvironmentVariableW(key,nullptr,0) || GetModuleHandleW(L"ReShade64.dll")) return false;
    // Hold until process exit so setup cannot change files during host startup.
    auto lock = CreateFileW((root/".lock").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if (lock == INVALID_HANDLE_VALUE) return false;
    if (!matchesGame(root, executable) || !inspect(root).base) {
        CloseHandle(lock);
        return false;
    }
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
    updateRequest(request);
    const auto dll = dir / "ReShade64.dll";
    if (!SetEnvironmentVariableW(key,dir.c_str())) return false;
    auto loaded = LoadLibraryExW(dll.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetEnvironmentVariableW(key,nullptr);
    if (!loaded) { updateRequest({}); CloseHandle(lock); }
    loadedClient = loaded != nullptr;
    return loadedClient;
} catch (...) { return false; }
}
