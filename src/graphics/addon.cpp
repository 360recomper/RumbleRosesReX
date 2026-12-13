#include <windows.h>
#include <d3d12.h>
#include <reshade.hpp>
#include "bootstrap.h"
#include <cstdio>

using namespace reshade::api;
using namespace rrxx::graphics;
static effect_runtime* active;
static uint64_t last;
static void onEffects(effect_runtime* rt, command_list* list, resource_view rtv, resource_view) {
    if (!rtv.handle || (active && rt != active) || rt->get_device()->get_api() != device_api::d3d12) return;
    static auto read = reinterpret_cast<bool(*)(PresentInfoV1*)>(
        GetProcAddress(GetModuleHandleW(nullptr),"RRXXGetPresentInfo"));
    PresentInfoV1 p{};
    auto dev = rt->get_device();
    auto back = dev->get_resource_from_view(rtv);
    auto desc = dev->get_resource_desc(back);
    if (!read || !read(&p) || !eligible(p,desc.texture.width,desc.texture.height,last)) return;
    if (!active) reshade::log::message(reshade::log::level::info,"RRXX native D3D12 frame eligible");
    active = rt;
    last = p.frame;
}
static void destroy(effect_runtime* rt) {
    if (active == rt) { active = nullptr; last = 0; }
}
#ifdef RRXX_GRAPHICS_TEST_MODES
extern "C" __declspec(dllexport) const char RRXX_GRAPHICS_TEST_ONLY[] = "test";
#endif
extern "C" __declspec(dllexport) const char* NAME = "RRXX graphics";
BOOL WINAPI DllMain(HMODULE self,DWORD reason,LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        if (!reshade::register_addon(self)) return FALSE;
        reshade::register_event<reshade::addon_event::reshade_finish_effects>(onEffects);
        reshade::register_event<reshade::addon_event::destroy_effect_runtime>(destroy);
    } else if (reason == DLL_PROCESS_DETACH) reshade::unregister_addon(self);
    return TRUE;
}
