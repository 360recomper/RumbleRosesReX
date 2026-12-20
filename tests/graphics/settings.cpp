#include "rrxx_graphics.h"
#include <cassert>
int main() {
    using namespace rrxx_settings;
    if (showBackend(true) || !showBackend(false)) return 1;
    if (std::string_view(vsyncFlag(true)) != "bd_vsync" || std::string_view(vsyncFlag(false)) != "vsync") return 1;
    if (!clearsTemporal("fsr") || clearsTemporal("auto") || clearsTemporal("bilinear")) return 1;
    assert(next("off",1,true)=="dlaa");
    assert(next("dlaa",1,true)=="nr");
    assert(next("nr",1,true)=="off");
    assert(next("off",-1,true)=="nr");
    assert(next("off",1,false)=="dlaa");
    assert(next("dlaa",1,false)=="off");
    assert(next("unknown",1,true)=="off");
}
