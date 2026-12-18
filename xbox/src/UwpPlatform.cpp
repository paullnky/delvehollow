// Xbox: Zeit, Schlafen, Thread-Priorität, Protokoll und die Dateien des Spiels im Paket (Ersatz für den AAssetManager)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "UwpPlatform.h"
#include "dvh_uwp_prefix.h"
#include "unistd.h"
#include "sys/resource.h"
#include "sys/syscall.h"
#include "android/asset_manager.h"
#include "android/log.h"

namespace {
std::string g_local = ".", g_assets = "Assets/game/";
std::mutex g_logMu;
}  // namespace

namespace uwp {
void setPaths(const std::string& localState, const std::string& install) {
    g_local = localState.empty() ? std::string(".") : localState;
    g_assets = (install.empty() ? std::string(".") : install) + "\\Assets\\game\\";
    std::lock_guard<std::mutex> lk(g_logMu);
    if (FILE* f = std::fopen((g_local + "\\delvehollow.log").c_str(), "w")) std::fclose(f);  // jeder Start mit leerem Protokoll
}
const std::string& localStatePath() { return g_local; }
const std::string& assetRoot() { return g_assets; }
void log(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    OutputDebugStringA(buf);
    OutputDebugStringA("\n");
    std::lock_guard<std::mutex> lk(g_logMu);
    if (FILE* f = std::fopen((g_local + "\\delvehollow.log").c_str(), "a")) {
        std::fprintf(f, "%s\n", buf);
        std::fclose(f);
    }
}
}  // namespace uwp

// ----- POSIX-Ersatz (dvh_uwp_prefix.h, unistd.h, sys/resource.h, sys/syscall.h) -----
int clock_gettime(int, struct timespec* ts) {
    static LARGE_INTEGER freq = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f; }();
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    ts->tv_sec = time_t(c.QuadPart / freq.QuadPart);
    ts->tv_nsec = long((c.QuadPart % freq.QuadPart) * 1000000000LL / freq.QuadPart);
    return 0;
}
int usleep(unsigned int us) {
    // ab 2.18 mit einem hochauflösenden Zeitgeber (je Thread): Sleep wartet mit dem groben Takt von Windows oft bis zu 15 ms
    // statt der gewünschten wenigen Millisekunden
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
    thread_local HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (timer && us >= 500) {
        LARGE_INTEGER due;
        due.QuadPart = -static_cast<LONGLONG>(us) * 10;  // in 100 ns, negativ = relativ
        if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE) && WaitForSingleObject(timer, INFINITE) == WAIT_OBJECT_0) return 0;
    }
    // sonst wie bis 2.17: Sleep hat Millisekunden-Auflösung; kurze Reste werden mit Abgeben der Zeitscheibe überbrückt
    LARGE_INTEGER freq, a, b;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&a);
    const double end = double(us) * 1e-6;
    if (us >= 2000) Sleep(DWORD(us / 1000 - 1));
    for (;;) {
        QueryPerformanceCounter(&b);
        if (double(b.QuadPart - a.QuadPart) / double(freq.QuadPart) >= end) break;
        std::this_thread::yield();
    }
    return 0;
}
long sysconf(int) { return 4096; }
long syscall(long, ...) { return 0; }  // SYS_gettid: setpriority wirkt ohnehin auf den aufrufenden Thread
int setpriority(int, int, int prio) {
    SetThreadPriority(GetCurrentThread(), prio >= 10 ? THREAD_PRIORITY_LOWEST : prio > 0 ? THREAD_PRIORITY_BELOW_NORMAL : THREAD_PRIORITY_NORMAL);
    return 0;
}

// ----- Protokoll -----
int __android_log_print(int, const char* tag, const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    uwp::log("[%s] %s", tag ? tag : "", buf);
    return 0;
}

// ----- Dateien des Spiels (statt im APK unter assets/ liegen sie im Paket unter Assets/game/) -----
struct AAsset {
    std::vector<unsigned char> data;
    size_t pos = 0;
};
AAsset* AAssetManager_open(AAssetManager*, const char* filename, int) {
    if (!filename) return nullptr;
    std::string path = uwp::assetRoot() + filename;
    for (char& c : path) if (c == '/') c = '\\';
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return nullptr;
    AAsset* a = new AAsset();
    std::fseek(f, 0, SEEK_END);
    const long n = std::ftell(f);
    std::fseek(f, 0, SEEK_SET);
    if (n > 0) {
        a->data.resize(size_t(n));
        if (std::fread(a->data.data(), 1, size_t(n), f) != size_t(n)) a->data.clear();
    }
    std::fclose(f);
    return a;
}
void AAsset_close(AAsset* a) { delete a; }
const void* AAsset_getBuffer(AAsset* a) { return a && !a->data.empty() ? a->data.data() : nullptr; }
dvh_off_t AAsset_getLength(AAsset* a) { return a ? dvh_off_t(a->data.size()) : 0; }
int AAsset_read(AAsset* a, void* buf, size_t count) {
    if (!a) return -1;
    const size_t n = std::min(count, a->data.size() - a->pos);
    if (n) std::memcpy(buf, a->data.data() + a->pos, n);
    a->pos += n;
    return int(n);
}
