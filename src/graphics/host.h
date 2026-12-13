#pragma once
#include "qualified.h"
#include <windows.h>
#include <feed_ipc.h>
#include <optional>
#include <atomic>

namespace rrxx::graphics {
static_assert(FEED_IPC_VERSION == 0x5252000Bu);
inline bool validPeer(uint32_t version, LUID game, LUID host) {
    return version == FEED_IPC_VERSION && game.LowPart == host.LowPart && game.HighPart == host.HighPart;
}
inline bool completed(uint64_t n, uint64_t returned, bool alive) {
    return alive && n && returned != UINT64_MAX && returned == n;
}
class Host {
    HANDLE pipe = INVALID_HANDLE_VALUE, process{}, job{}, event{};
    ULONGLONG deadline{};
    bool transfer(void*, DWORD, bool);
public:
    std::filesystem::path session;
    std::atomic_bool cancel{};
    Host() = default;
    Host(const Host&) = delete;
    Host& operator=(const Host&) = delete;
    ~Host() { stop(); }
    bool alive() const { return process && WaitForSingleObject(process,0) == WAIT_TIMEOUT; }
    bool start(Choice, LUID, DWORD);
    std::optional<FeedBuildAck> build(const FeedBuild&);
    bool submit(const FeedFrameMsg&);
    void stop() noexcept;
};
}
