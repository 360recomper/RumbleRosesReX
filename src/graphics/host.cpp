#include "host.h"
#include <fstream>
#include <sstream>

namespace rrxx::graphics {
namespace fs = std::filesystem;

void SessionCopies::copy(const fs::path& source, const fs::path& dest) {
    fs::copy_file(source,dest); // Never take ownership of an existing file.
    if (!_wcsicmp(dest.extension().c_str(),L".dll")) binaries.push_back(dest);
}

void SessionCopies::clear() noexcept {
    // Keep logs, config and anything the helper created. Only discard our private DLL copies.
    for (auto& file : binaries) DeleteFileW(file.c_str());
    binaries.clear();
}

void Host::stop() noexcept {
    if (pipe != INVALID_HANDLE_VALUE) {
        CloseHandle(pipe);
        pipe = INVALID_HANDLE_VALUE;
    }
    if (process && !cancelled()) WaitForSingleObject(process,2000);
    if (job) CloseHandle(job);
    // A new mode uses the same per-game pipe. Let the old server release it first.
    if (process && cancelled()) WaitForSingleObject(process,2000);
    if (event) CloseHandle(event);
    if (process) CloseHandle(process);
    if (modelLock!=INVALID_HANDLE_VALUE) CloseHandle(modelLock);
    modelLock = INVALID_HANDLE_VALUE;
    copies.clear();
    job = event = process = nullptr;
}

bool Host::transfer(void* data, DWORD bytes, bool write) {
    auto p = static_cast<BYTE*>(data);
    while (bytes && !cancelled() && alive() && GetTickCount64() < deadline) {
        OVERLAPPED io{};
        io.hEvent = event;
        ResetEvent(event);
        DWORD count{};
        BOOL ok = write ? WriteFile(pipe,p,bytes,&count,&io) : ReadFile(pipe,p,bytes,&count,&io);
        if (!ok) {
            if (GetLastError() != ERROR_IO_PENDING) return false;
            HANDLE handles[]{event,process,cancelledEvent};
            auto now = GetTickCount64();
            if (WaitForMultipleObjects(3,handles,FALSE,now < deadline ? DWORD(deadline-now) : 0) != WAIT_OBJECT_0) {
                CancelIoEx(pipe,&io);
                GetOverlappedResult(pipe,&io,&count,TRUE);
                return false;
            }
            if (!GetOverlappedResult(pipe,&io,&count,FALSE)) return false;
        }
        if (!count || count > bytes) return false;
        p += count;
        bytes -= count;
    }
    return bytes == 0;
}

fs::path reserveHost(const fs::path& base) {
    for (unsigned i=0; i<1024; ++i) {
        auto path = base;
        if (i) path += "-" + std::to_string(i);
        if (fs::create_directory(path)) return path/"host64";
    }
    return {};
}

bool Host::start(Choice choice, LUID adapter, DWORD pid, const std::string& signedDigest) {
    if (choice.mode == Mode::Off || !pid || session.empty() || process || cancelled()) return false;
    deadline = GetTickCount64()+60000;
    auto root = session.parent_path().parent_path();
    fs::create_directories(session);
    auto dir = directory = reserveHost(session/(choice.model == Model::None ? "aa" : "nr"));
    if (dir.empty()) return false;
    auto source = root/"host";
    if (!fs::create_directory(dir)) return false;
    for (const auto& file : fs::recursive_directory_iterator(source)) {
        if (cancelled() || (GetFileAttributesW(file.path().c_str()) & FILE_ATTRIBUTE_REPARSE_POINT))
            return false;
        auto target = dir/file.path().lexically_relative(source);
        if (file.is_directory()) fs::create_directory(target);
        else copies.copy(file.path(),target);
    }
    if (choice.model != Model::None) {
        auto src = root/"models";
        if (choice.model == Model::Fp16) src /= "fp16";
        src /= "nvngx_dlssnr.dll";
        auto dest = dir/"nvngx_dlssnr.dll";
        copies.copy(src,dest);
        modelLock = CreateFileW(dest.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if (modelLock==INVALID_HANDLE_VALUE ||
            !validModel(dest,choice.model,choice.model==Model::Fp16 ? fp16Hash : signedDigest)) return false;
        if (!WritePrivateProfileStringW(L"DlssNr",L"Enabled",L"true",(dir/"OptiScaler.ini").c_str())) return false;
    }
    if (cancelled()) return false;
    auto exe = dir/"dlss5-feed-host64.exe";
    auto cmd = L"\"" + exe.wstring() + L"\" " + std::to_wstring(pid) + L" --hide --luid " +
               std::to_wstring(adapter.HighPart) + L":" + std::to_wstring(adapter.LowPart);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    job = CreateJobObjectW(nullptr,nullptr);
    event = CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if (!event || !job || !SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof limits))
        return false;
    STARTUPINFOW si{sizeof(si)};
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW|CREATE_SUSPENDED,
                        nullptr,dir.c_str(),&si,&pi)) return false;
    process = pi.hProcess;
    bool started = AssignProcessToJobObject(job,process) && ResumeThread(pi.hThread) != DWORD(-1);
    CloseHandle(pi.hThread);
    if (!started) { TerminateProcess(process,1); return false; }

    char name[128];
    sprintf_s(name,FEED_PIPE_FMT,pid);
    while (!cancelled() && alive() && GetTickCount64() < deadline) {
        pipe = CreateFileA(name,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
                           FILE_FLAG_OVERLAPPED|SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION,nullptr);
        if (pipe != INVALID_HANDLE_VALUE) break;
        Sleep(10);
    }
    ULONG server{};
    if (pipe == INVALID_HANDLE_VALUE || !GetNamedPipeServerProcessId(pipe,&server) || server != pi.dwProcessId)
        return false;
    FeedHello hello{FEED_IPC_MAGIC, FEED_IPC_VERSION, pid, FEED_CLIENT_RRXX, 0};
    FeedHelloAck ack{};
    LUID remote{};
    return transfer(&hello,sizeof hello,true) && transfer(&ack,sizeof ack,false) &&
           ack.magic == FEED_IPC_MAGIC && ack.version == FEED_IPC_VERSION &&
           transfer(&remote,sizeof remote,false) && validPeer(ack.version,adapter,remote);
}

std::optional<FeedBuildAck> Host::build(const FeedBuild& b) {
    char tag = 'B';
    auto request = b;
    FeedBuildAck ack{};
    if (!b.width || !b.height || !transfer(&tag,1,true) || !transfer(&request,sizeof request,true) ||
        !transfer(&ack,sizeof ack,false) || !ack.ok || ack.ngx_result != 1 || ack.output_fmt != b.output_fmt ||
        ack.flags || !ack.fence_in || !ack.fence_out) return {};
    return ack;
}

bool Host::submit(const FeedFrameMsg& msg) {
    deadline = GetTickCount64()+1000;
    char tag = 'F';
    auto frame = msg;
    return msg.n && transfer(&tag,1,true) && transfer(&frame,sizeof frame,true);
}
}
