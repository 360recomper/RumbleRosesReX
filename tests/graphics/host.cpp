#include "host.h"
#include <cassert>
#include <dxgi.h>
#pragma comment(lib, "dxgi")
using namespace rrxx::graphics;
int wmain(int argc, wchar_t** argv) {
    assert(!completed(7,UINT64_MAX,true));
    assert(!completed(7,6,true));
    assert(!completed(7,7,false));
    assert(completed(7,7,true));
    assert(!qualified({0x10de,0x2684,true},{Mode::Dlaa,Model::Fp16,""},2560,1440));
    assert(!validPeer(11,{1,0},{1,0}));
    assert(!validPeer(FEED_IPC_VERSION,{1,0},{2,0}));
    assert(validPeer(FEED_IPC_VERSION,{2,1},{2,1}));
    Host h;
    Host pending;
    if (pending.cancelled()) return 4;
    pending.cancel();
    if (!pending.cancelled()) return 5;
    auto scratch=std::filesystem::temp_directory_path()/("rrxx-host-"+std::to_string(GetCurrentProcessId()));
    auto first = reserveHost(scratch);
    auto second = reserveHost(scratch);
    if (first==second || !std::filesystem::is_directory(first.parent_path()) ||
        !std::filesystem::is_directory(second.parent_path())) return 6;
    std::filesystem::remove(first.parent_path());
    std::filesystem::remove(second.parent_path());
    std::filesystem::remove(scratch);
    assert(!h.start({}, {}, 0));
    assert(!h.submit({}));
    h.stop();
    h.stop();
    if (argc == 2) {
        IDXGIFactory* f{};
        IDXGIAdapter* a{};
        DXGI_ADAPTER_DESC d{};
        assert(SUCCEEDED(CreateDXGIFactory(IID_PPV_ARGS(&f))));
        assert(SUCCEEDED(f->EnumAdapters(0,&a)) && SUCCEEDED(a->GetDesc(&d)));
        a->Release();
        f->Release();
        h.session = argv[1];
        if (!h.start({Mode::Dlaa,Model::None,""},d.AdapterLuid,GetCurrentProcessId())) return 2;
        FeedBuild b{};
        b.transport=1;
        b.color_fmt=b.output_fmt=DXGI_FORMAT_B8G8R8A8_UNORM;
        b.flags_override=-1;
        b.width=640; b.height=360;
        b.client_flags=FEED_BUILD_HOST_CREATES;
        auto ack=h.build(b);
        if (!ack) return 3;
        CloseHandle(HANDLE(ack->fence_in));
        CloseHandle(HANDLE(ack->fence_out));
        for (auto v: ack->tex) CloseHandle(HANDLE(v));
        // Exercise kill-on-close without destructors, as in the game's hard exit.
        ExitProcess(0);
    }
}
