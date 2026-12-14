#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <reshade.hpp>
#include "frame.h"
#include "bootstrap.h"
#include <atomic>
#include <fstream>
#include <thread>
#include <mutex>
#include <memory>
#include <chrono>
#include <iterator>

using namespace reshade::api;
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
namespace rrxx::graphics {
using U = resource_usage;
struct FrameView {
    command_queue* queue;
    command_list* list;
    resource color, depth, motion;
    uint64_t serial;
};
struct Session {
    Host host;
    ComPtr<ID3D12Device> dev;
    ComPtr<ID3D12Resource> textures[4];
    ComPtr<ID3D12Fence> in, out;
    uint32_t w,h;
    Request request;
    const bool requestedNr;
    const char* reason = ""; // Published with ready. Only string literals cross the session boundary.
    Timeline timeline;
    HANDLE wake = CreateEventW(nullptr,FALSE,FALSE,nullptr);
    HANDLE done = CreateEventW(nullptr,FALSE,FALSE,nullptr);
    std::atomic_bool ready{}, failed{}, stop{}, neural{}, warm{}, retired{};
    std::atomic_bool verified{};
    std::atomic_uint64_t delivered{}, submitted{}, misses{};
    FeedFrameMsg message{};
    bool rebuilding{};
    std::chrono::steady_clock::time_point sent;
    std::thread worker;
    bool transport{};
    uint64_t since{};
    unsigned strikes{};
    Choice choice{};
    Adapter adapter{};
    std::string modelHash;

    Session(fs::path session, ID3D12Device* d, Request req, uint32_t width, uint32_t height, bool wantedNr)
        : dev(d), w(width), h(height), request(req), requestedNr(wantedNr) {
        host.session = session;
        worker = std::thread([this] {
            try { work(); } catch (...) { failed = true; }
            if (!stop) failed = true;
            SetEvent(done);
            host.stop();
            if (stop) status("Closed");
            retired = true;
        });
    }
    ~Session() {
        stop = true;
        host.cancel();
        SetEvent(wake);
        worker.join();
        CloseHandle(wake);
        CloseHandle(done);
    }

    void status(const char* state) {
        auto path = host.session/"status.json";
        auto temp = host.session/"status.tmp";
        std::ofstream f(temp);
        f << "{\"schema\":1,\"pid\":" << GetCurrentProcessId()
          << ",\"state\":\"" << state << "\",\"width\":" << w << ",\"height\":" << h
          << ",\"device\":" << adapter.device << ",\"requestedNr\":" << requestedNr
          << ",\"reason\":\"" << reason << "\""
          << ",\"model\":" << int(choice.model) << ",\"sha256\":\"" << modelHash
          << "\",\"submitted\":" << submitted.load() << ",\"delivered\":" << delivered.load()
          << ",\"timeouts\":" << misses.load() << "}\n";
        f.close();
        if (f) MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING);
    }

    bool open(FeedBuildAck& ack) {
        auto shared = [&](uint64_t val, auto& obj) {
            if (!val) return false;
            HANDLE handle = reinterpret_cast<HANDLE>(val);
            HRESULT hr = dev->OpenSharedHandle(handle,IID_PPV_ARGS(obj.ReleaseAndGetAddressOf()));
            CloseHandle(handle);
            return SUCCEEDED(hr);
        };
        bool ok = shared(ack.fence_in,in);
        ok &= shared(ack.fence_out,out);
        const DXGI_FORMAT formats[] = { DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM,
                                        DXGI_FORMAT_R32_FLOAT, DXGI_FORMAT_R16G16_FLOAT };
        for (unsigned i=0; i<4; ++i) {
            if (!shared(ack.tex[i],textures[i])) { ok = false; continue; }
            auto desc = textures[i]->GetDesc();
            ok &= desc.Width == w && desc.Height == h && desc.SampleDesc.Count == 1 &&
                  desc.Format == formats[i] && desc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        }
        return ok;
    }
    void work() {
        auto deadline = GetTickCount64()+60000;
        Warmup startup;
        auto root = host.session.parent_path().parent_path();
        auto luid = dev->GetAdapterLuid();
        ComPtr<IDXGIFactory4> factory;
        ComPtr<IDXGIAdapter1> gpu;
        DXGI_ADAPTER_DESC1 desc{};
        if (!wake || !done || FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
            FAILED(factory->EnumAdapterByLuid(luid,IID_PPV_ARGS(&gpu))) || FAILED(gpu->GetDesc1(&desc))) return;
        adapter = {desc.VendorId, desc.DeviceId, true};
        auto inventory = inspect(root);
        choice = resolve(request,adapter,inventory);
        if (choice.mode == Mode::Off || !qualified(adapter,choice,w,h)) { status("Unavailable"); return; }
        neural = choice.model != Model::None;
        if (requestedNr && !neural)
            reason = request.nr ? choice.reason : "DLAA only. DLSS 5 helper failed.";
#ifdef RRXX_GRAPHICS_TEST_MODES
        transport = fs::exists(root/"transport.flag");
#endif
        status("Starting");
        if (stop || !host.start(choice,luid,GetCurrentProcessId(),inventory.signedDigest)) { status("HostFailed"); return; }
        auto dir = host.directory;
        if (neural) modelHash = digest(dir/"nvngx_dlssnr.dll");
        FeedBuild b{};
        b.width = w; b.height = h;
        b.transport = transport;
        b.output_fmt = b.color_fmt = DXGI_FORMAT_B8G8R8A8_UNORM;
        b.flags_override = -1;
        b.client_flags = FEED_BUILD_HOST_CREATES;
        b.mv_scale_x = b.mv_scale_y = 1;
        auto ack = host.build(b);
        if (!ack || !open(*ack)) { status("BuildFailed"); return; }
        status("Pending");
        ready = true;
        verified = transport;
        size_t profileStart = 0;
        uint64_t profileFrame = 0, priorDelivered = 0;
        while (!stop && !failed && host.alive()) {
            if (!warm && GetTickCount64() >= deadline) { status("WarmupTimeout"); return; }
            if (WaitForSingleObject(wake,100) != WAIT_OBJECT_0) continue;
            if (stop) break;
            const auto frame = message;
            if (rebuilding) {
                warm = false;
                verified = transport;
                if (!transport) {
                    profileStart = fs::file_size(dir/"OptiScaler.log");
                    profileFrame = frame.n;
                    priorDelivered = delivered;
                    status("Pending");
                }
                startup = {};
                deadline = GetTickCount64()+60000;
            }
            if (!host.submit(frame)) break;
            submitted = frame.n;
            if (!warm) {
                HANDLE event = CreateEventW(nullptr,FALSE,FALSE,nullptr);
                if (!event) break;
                bool ok = SUCCEEDED(out->SetEventOnCompletion(frame.n,event));
                while (ok && !stop && !failed && GetTickCount64() < deadline &&
                       WaitForSingleObject(event,50) == WAIT_TIMEOUT) ok = host.alive();
                CloseHandle(event);
                if (!ok || !completed(frame.n,out->GetCompletedValue(),host.alive())) break;
                warm = startup.sample(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now()-sent).count(),verified);
                SetEvent(done);
            }
            // Only one packet can be outstanding. The render thread checks the GPU fence separately.
            if (frame.n == 2 || frame.n%300 == 0 || (!verified && frame.n%60 == 0)) {
                if (!verified) {
                    std::ifstream f(dir/"OptiScaler.log",std::ios::binary);
                    std::string log{std::istreambuf_iterator<char>(f),{}};
                    verified = proven(log,choice.model,profileStart);
                    if (!verified && frame.n-profileFrame >= 1200) { status("Unverified"); return; }
                }
                status(!verified || delivered == priorDelivered ? "Pending" : transport ? "Transport" : neural ? "DLSS5" : "DLAA");
            }
        }
        if (!stop) status("HostLost");
    }

    void process(const FrameView& f, const RRXXTuning& tuning) {
        if (!ready || failed) return;
        auto& t = timeline;
        auto finish = [&] {
            return t.finish(f.serial,t.sequence,out->GetCompletedValue(),!failed);
        };
        if (t.pending) {
            if (WaitForSingleObject(done,0) != WAIT_OBJECT_0) {
                if (GetTickCount64()-since > (!warm ? 60000u : 1000u)) failed = true;
                return;
            }
            finish(); // previous frame, always discard
        }
        if (!t.begin(f.serial)) return;
        auto tex = [&](int i) { return resource{reinterpret_cast<uint64_t>(textures[i].Get())}; };
        auto copy = [&](resource source, U before, int i) {
            f.list->barrier(source,before,U::copy_source);
            f.list->copy_resource(source,tex(i));
            f.list->barrier(source,U::copy_source,before);
        };
        since = GetTickCount64();
        auto start = std::chrono::steady_clock::now();
        copy(f.color,U::render_target,FEED_COLOR);
        copy(f.depth,U::shader_resource,FEED_DEPTH);
        copy(f.motion,U::shader_resource,FEED_MV);
        f.queue->flush_immediate_command_list();
        auto queue = reinterpret_cast<ID3D12CommandQueue*>(f.queue->get_native());
        // Rebuilding an NGX profile can take several frames. Discard the transition output.
        rebuilding = message.n && rebuildProfile(message.tuning,tuning,neural);
        if (rebuilding) strikes = 0;
        bool warming = rebuilding || !warm;
        if (FAILED(queue->Signal(in.Get(),t.sequence)) ||
            (!warming && FAILED(out->SetEventOnCompletion(t.sequence,done)))) { failed = true; return; }
        sent = start;
        message = {};
        message.tuning = tuning;
        message.n = t.sequence;
        message.reset = t.reset || rebuilding;
        SetEvent(wake);
        if (warming) return;
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-start).count();
        if (WaitForSingleObject(done,elapsed < 12 ? DWORD(12-elapsed) : 0) != WAIT_OBJECT_0) {
            ++misses;
            if (++strikes >= 3) failed = true;
            return;
        }
        if (!finish()) { failed = true; return; }
        strikes = 0;
        if (!outputReady(transport,verified)) return;
        f.list->barrier(f.color,U::render_target,U::copy_dest);
        f.list->copy_resource(tex(FEED_OUTPUT),f.color);
        f.list->barrier(f.color,U::copy_dest,U::render_target);
        ++delivered;
#ifdef RRXX_GRAPHICS_TEST_MODES
        static auto record = reinterpret_cast<void(*)(uint64_t,bool)>(
            GetProcAddress(GetModuleHandleW(nullptr),"RRXXRecordOutput"));
        if (record && !transport) record(f.serial,neural);
#endif
    }
};

static effect_runtime* active{};
static Session* current{};
static uint64_t last{};
static LiveMode live;
static std::atomic<const char*> state{"Stock"};
extern "C" __declspec(dllexport) const char* RRXXTemporalStatus() {
    return state.load();
}
// render_effects synchronously calls onEffects on this thread.
static std::recursive_mutex mutex;
extern "C" __declspec(dllexport) void RRXXBeforeOverlay(uint64_t frame, bool submitted) {
    std::lock_guard lock(mutex);
    if (frame <= last) return;
    state = "Stock (frame skipped)";
    if (submitted && active) {
        auto dev = active->get_device();
        auto back = active->get_current_back_buffer();
        resource_view view{};
        if (dev->create_resource_view(back,U::render_target,
                {format::b8g8r8a8_unorm,0,1,0,1},&view)) {
            auto queue = active->get_command_queue();
            active->render_effects(queue->get_immediate_command_list(),view,{});
            queue->flush_immediate_command_list();
            dev->destroy_resource_view(view);
        }
    }
    // Never feed the late, UI-bearing image, even if the scene split or effects failed.
    last = frame;
}
static fs::path sessionPath() {
    HMODULE self{};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&active),&self);
    wchar_t path[32768]{};
    GetModuleFileNameW(self,path,32768);
    return fs::path(path).parent_path().parent_path();
}
void onEffects(effect_runtime* rt, command_list* list, resource_view rtv, resource_view) {
    std::unique_lock lock(mutex,std::try_to_lock);
    if (!lock || !rtv.handle || (active && rt != active)) return;
    auto dev = rt->get_device();
    if (dev->get_api() != device_api::d3d12) return;
    static auto read = reinterpret_cast<bool(*)(PresentInfoV1*)>(
        GetProcAddress(GetModuleHandleW(nullptr),"RRXXGetPresentInfo"));
    static auto settings = reinterpret_cast<bool(*)(uint32_t,Request*)>(
        GetProcAddress(GetModuleHandleW(nullptr),"RRXXGetGraphicsRequest"));
    PresentInfoV1 p{};
    auto back = dev->get_resource_from_view(rtv);
    auto desc = dev->get_resource_desc(back);
    Request req{};
    if (!read || !settings || !read(&p) || !settings(2,&req) || !req.tuning.valid() ||
        desc.texture.format != format::b8g8r8a8_unorm) return;
    // A dialog can already be open when a resized runtime first presents.
    const bool fits = eligible(p,desc.texture.width,desc.texture.height,0);
    if (!active) {
        if (!fits) {
            state = req.mode != Mode::Off ? "Match render size to output for DLAA." : "Stock";
            return;
        }
        reshade::log::message(reshade::log::level::info,"RRXX native D3D12 frame eligible");
        active = rt;
    }
    if (p.frame <= last) return;
    const bool changed = live.select(req);
    last = p.frame;
    // Retire before checking guides. Off and a switch to FSR must also stop the helper.
    if (current && (changed || current->stop || current->failed || !fits ||
                    current->w != p.width || current->h != p.height)) {
        if (!current->stop.exchange(true)) {
            if (!changed && current->failed) live.fail(current->neural);
            current->host.cancel();
            SetEvent(current->wake);
        }
        state = "Stock (switching)";
        if (!current->retired) return;
        rt->get_command_queue()->wait_idle();
        delete current;
        current = nullptr;
    }
    const auto requested = live.effective();
    if (requested.mode == Mode::Off) {
        state = live.disabled ? "Stock (helper unavailable)" : "Stock";
        return;
    }
    if (!fits) { state = "Match render size to output for DLAA."; return; }
    auto guide = [&](const char* name, format fmt) -> resource {
        auto var = rt->find_texture_variable("DLSS5_Feed.fx",name);
        resource_view view{},srgb{};
        if (var.handle) rt->get_texture_binding(var,&view,&srgb);
        if (!view.handle) return {};
        auto r = dev->get_resource_from_view(view);
        auto d = dev->get_resource_desc(r);
        if (d.texture.width != p.width || d.texture.height != p.height || d.texture.format != fmt) return {};
        return r;
    };
    auto depth = guide("DLSS5_Depth",format::r32_float);
    auto motion = guide("DLSS5_MV",format::r16g16_float);
    if (!depth.handle || !motion.handle) { state = "Stock (waiting for shaders)"; return; }
    try {
        if (!current) {
            auto device = reinterpret_cast<ID3D12Device*>(dev->get_native());
            current = new Session(sessionPath(),device,requested,p.width,p.height,req.nr);
        }
        auto prior = current->delivered.load();
        current->process({rt->get_command_queue(),list,back,depth,motion,p.frame},requested.tuning);
        if (current->delivered != prior) {
            state = current->transport ? "Transport test" : current->neural ? "DLAA + DLSS 5 active" :
                    req.nr ? current->reason : "DLAA active";
        } else if (!current->ready) {
            state = "Stock | Starting helper. Changes queued.";
        } else if (!current->verified) {
            state = "Stock | Verifying output. Keep Temporal selected and wait for LIVE.";
        } else if (!current->warm || !prior) {
            state = "Stock | Warming up. Wait for LIVE to compare.";
        } else {
            state = "Stock (frame skipped)";
        }
    } catch (...) {
        if (current) current->failed = true;
        live.disabled = true;
        state = "Stock (helper unavailable)";
    }
}

void destroy(effect_runtime* rt) {
    std::lock_guard lock(mutex);
    if (active != rt) return;
    if (current) rt->get_command_queue()->wait_idle();
    delete current;
    current = nullptr;
    active = nullptr;
    state = "Stock";
    live = {};
    last = 0;
}
}
