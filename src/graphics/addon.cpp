#include <windows.h>
#include <d3d12.h>
#include <reshade.hpp>
#include "bootstrap.h"
#include <cstdio>

using namespace reshade::api;
using namespace rrxx::graphics;
namespace rrxx::graphics {
void onEffects(effect_runtime*, command_list*, resource_view, resource_view);
void destroy(effect_runtime*);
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
