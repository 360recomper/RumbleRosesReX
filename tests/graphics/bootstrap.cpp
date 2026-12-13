#include "bootstrap.h"
#include "qualified.h"
#include <cassert>
#include <cstdlib>
using namespace rrxx::graphics;
int main() {
    static_assert(!allowClient);
    beforeOverlay(2560,1440,[]() -> bool { std::abort(); });
    uint32_t mode = 99;
    bool nr = true;
    for (Request next : {Request{}, Request{Mode::Dlaa,false}, Request{Mode::Dlaa,true}, Request{}}) {
        updateRequest(next);
        if (!RRXXGetGraphicsRequest(1,&mode,&nr) || mode != uint32_t(next.mode) || nr != next.nr) return 1;
    }
    assert(!qualified({0x10de,0x2684,true},{Mode::Dlaa,Model::Fp16,"FP16"},2560,1440));
    assert(!startClient(L"missing", {}, true));
    assert(!startClient(L"missing", {Mode::Dlaa,false}, false));
    assert(!startClient(L"missing", {Mode::Dlaa,true}, true));
    PresentInfoV1 p{1,2560,1440,2560,1440,0};
    assert(eligible(p,2560,1440,0));
    assert(!eligible(p,1280,720,0));
    assert(!eligible(p,2560,1440,2));
    assert(!eligible(p,2560,1440,1));
    p.width = 1280;
    assert(!eligible(p,2560,1440,0));
    p.width = 2560; p.fsr = 1;
    assert(!eligible(p,2560,1440,0));
}
