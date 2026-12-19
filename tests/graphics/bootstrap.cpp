#include "bootstrap.h"
#include "qualified.h"
#include <cassert>
#include <cstdlib>
#include <fstream>
using namespace rrxx::graphics;
int main() {
    namespace fs = std::filesystem;
    auto root = fs::absolute("bootstrap-test");
    fs::create_directories(root / "games");
    auto base = root / "rumble_roses_xx.exe";
    auto variant = root / "rumble_roses_xx_alt.exe";
    std::ofstream(base) << "base";
    std::ofstream(variant) << "variant";
    std::ofstream(root / "games/rumble_roses_xx.exe.sha256") << digest(base);
    auto pin = root / "games/rumble_roses_xx_alt.exe.sha256";
    std::ofstream(pin) << digest(variant);
    assert(matchesGame(root, base) && matchesGame(root, variant));
    std::ofstream(variant) << "base";
    assert(matchesGame(root, base) && !matchesGame(root, variant));
    fs::remove(pin);
    assert(!matchesGame(root, variant));
    Adapter gpu{0x10de,0x2684,true};
    if (!qualified(gpu,{Mode::Dlaa,Model::None,""},1920,1080)) return 10;
    assert(!qualified(gpu,{},2560,1440));
    assert(!qualified(gpu,{Mode::Dlaa,Model::None,""},0,1440));
    assert(!qualified({0x1002,0,true},{Mode::Dlaa,Model::None,""},1920,1080));
    beforeOverlay(2560,1440,[]() -> bool { std::abort(); });
    Request actual;
    if (RRXXGetGraphicsRequest(1,&actual) || RRXXGetGraphicsRequest(2,nullptr)) return 1;
    for (Request next : {Request{}, Request{Mode::Dlaa,false}, Request{Mode::Dlaa,true}, Request{}}) {
        next.tuning.tone = 17;
        updateRequest(next);
        if (!RRXXGetGraphicsRequest(2,&actual) || actual.mode != next.mode || actual.nr != next.nr ||
            actual.tuning.tone != 17) return 1;
    }
    if (!qualified({0x10de,0x2684,true},{Mode::Dlaa,Model::Fp16,"FP16"},2560,1440)) return 10;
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
