// Mac: Protokoll, Thread-Priorität, Speicherangaben und die Dateien des Spiels im Programmpaket (Ersatz für den AAssetManager)
#include <mach/mach.h>
#include <pthread.h>
#include <pthread/qos.h>
#include <sys/sysctl.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "MacPlatform.h"
#include "android/asset_manager.h"
#include "android/log.h"

namespace {
std::string g_data = ".", g_assets = "./assets/";
std::mutex g_logMu;
FILE* g_logFile = nullptr;
}  // namespace

namespace mac {
void setPaths(const std::string& dataDir, const std::string& assetDir) {
    g_data = dataDir.empty() ? std::string(".") : dataDir;
    g_assets = assetDir.empty() ? std::string("./assets/") : assetDir;
    if (g_assets.back() != '/') g_assets += '/';
    std::lock_guard<std::mutex> lk(g_logMu);
    if (g_logFile) std::fclose(g_logFile);
    g_logFile = std::fopen((g_data + "/delvehollow.log").c_str(), "w");  // jeder Start mit leerem Protokoll
}
const std::string& dataDir() { return g_data; }
const std::string& assetRoot() { return g_assets; }
static void logLine(const char* line) {
    std::lock_guard<std::mutex> lk(g_logMu);
    std::fprintf(stderr, "%s\n", line);
    if (g_logFile) { std::fprintf(g_logFile, "%s\n", line); std::fflush(g_logFile); }
}
void log(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    logLine(buf);
}
}  // namespace mac

// ----- Protokoll des Spiels -----
int __android_log_print(int, const char* tag, const char* fmt, ...) {
    char buf[2048], line[2200];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    std::snprintf(line, sizeof line, "[%s] %s", tag ? tag : "", buf);
    mac::logLine(line);
    return 0;
}

// ----- Priorität des aufrufenden Threads (compat/dvh_mac_prefix.h) -----
// Android: nice-Wert je Thread. macOS: Dienstgüteklasse. UTILITY läuft weiter auf den schnellen Kernen, tritt aber hinter dem
// Hauptfaden (Bildaufbau) zurück; BACKGROUND wäre auf Apple-Chips auf die Sparkerne beschränkt und zu langsam für die Welt.
int dvhMacSetPriority(int, int, int prio) {
    if (prio <= 0) return 0;
    return pthread_set_qos_class_self_np(prio >= 10 ? QOS_CLASS_UTILITY : QOS_CLASS_USER_INITIATED, 0);
}

// ----- Arbeitsspeicher (Leistungsanzeige des Spiels) -----
long dvhMacRssMb() {
    task_vm_info_data_t info;
    mach_msg_type_number_t n = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&info), &n) != KERN_SUCCESS) return 0;
    return long(info.phys_footprint / (1024ull * 1024ull));  // wie in der Aktivitätsanzeige
}
long dvhMacMemTotalMb() {
    uint64_t bytes = 0;
    size_t len = sizeof bytes;
    if (sysctlbyname("hw.memsize", &bytes, &len, nullptr, 0) != 0) return 0;
    return long(bytes / (1024ull * 1024ull));
}

// ----- Dateien des Spiels (statt im APK unter assets/ liegen sie im Programmpaket unter Contents/Resources/assets/) -----
struct AAsset {
    std::vector<unsigned char> data;
    size_t pos = 0;
};
AAsset* AAssetManager_open(AAssetManager*, const char* filename, int) {
    if (!filename || std::strstr(filename, "..")) return nullptr;
    const std::string path = mac::assetRoot() + filename;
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
