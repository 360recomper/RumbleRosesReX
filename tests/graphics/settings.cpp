#include "rrxx_graphics.h"
#include <cassert>
int main() {
    using namespace rrxx_settings;
    assert(next("off",1,true)=="dlaa");
    assert(next("dlaa",1,true)=="nr");
    assert(next("nr",1,true)=="off");
    assert(next("off",-1,true)=="nr");
    assert(next("dlaa",1,false)=="off");
    assert(next("unknown",1,true)=="off");
}
