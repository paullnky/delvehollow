#pragma once
// ab 2.33: Zwischenspeicher für fertig übersetzte Shader-Programme. Bis 2.32 übersetzte der Grafiktreiber bei jedem Start und bei
// jedem Umschalten von RAYTRACING alle Programme neu (auf der Xbox und auf manchen Handys mehrere Sekunden). Jetzt gibt der
// Treiber das fertige Programm einmal heraus (glGetProgramBinary), das Spiel legt es in einer Datei ab und reicht es beim nächsten
// Mal zurück (glProgramBinary).
//  * Schlüssel ist der vollständige Quelltext: ändert er sich, wird neu übersetzt.
//  * Die Datei gilt nur für diese Grafikeinheit, diesen Treiber und diese Fassung des Spiels (Kennung am Anfang der Datei).
//  * Nimmt der Treiber ein Programm nicht an, wird es ganz normal übersetzt: der Speicher kann nur helfen, nie schaden.
//  * Stürzt ein Treiber beim Laden ab, bleibt eine Merkdatei liegen; der nächste Start verwirft dann den Zwischenspeicher.
#include <GLES3/gl3.h>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>
#include "FileReplace.h"

namespace shadercache {

struct Bin { GLenum format = 0; std::vector<uint8_t> data; };
struct State {
    std::string path;     // leer = aus
    std::string id;       // Grafikeinheit, Treiber, Fassung
    std::unordered_map<uint64_t, Bin> bins;
    size_t bytes = 0;
    bool dirty = false, trying = false;
    double lastAdd = 0.0, tryT = 0.0;
    int hits = 0, misses = 0;
};
inline State g_st;
constexpr uint32_t MAGIC = 0x43485344u;        // "DSHC"
constexpr size_t MAX_BYTES = 48u << 20;        // mehr wird nicht aufgehoben

inline uint64_t hash(const char* s, uint64_t h) {
    for (; *s; ++s) { h ^= uint8_t(*s); h *= 1099511628211ull; }
    return h;
}
inline uint64_t keyOf(const char* vs, const char* fs) { return hash(fs, hash(vs, 14695981039346656037ull) ^ 0x9E3779B97F4A7C15ull); }
inline std::string tryPath() { return g_st.path + ".test"; }

// nach dem Anlegen des Grafik-Kontexts, vor dem ersten Programm. dir = Datenordner der App
inline void open(const char* dir, const char* gameVersion, double t) {
    State& S = g_st;
    const std::string path = dir && *dir ? std::string(dir) + "/shader.cache" : std::string();
    GLint formats = 0;
    glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &formats);
    if (formats <= 0) { S = State(); return; }  // (der Treiber kann es nicht)
    auto str = [](GLenum e) { const char* s = reinterpret_cast<const char*>(glGetString(e)); return std::string(s ? s : ""); };
    const std::string id = str(GL_VENDOR) + "|" + str(GL_RENDERER) + "|" + str(GL_VERSION) + "|" + gameVersion;
    if (S.path == path && S.id == id) return;  // neuer Kontext im selben Lauf: alles noch da
    S = State();
    S.path = path; S.id = id;
    if (path.empty()) return;
    if (FILE* f = std::fopen(tryPath().c_str(), "rb")) {  // der letzte Start kam mit dem Zwischenspeicher nicht bis ins Menü
        std::fclose(f);
        std::remove(path.c_str());
        std::remove(tryPath().c_str());
        return;
    }
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return;
    auto u32 = [&](uint32_t& v) { return std::fread(&v, 4, 1, f) == 1; };
    uint32_t magic = 0, n = 0;
    bool ok = u32(magic) && magic == MAGIC && u32(n) && n == id.size();
    if (ok) { std::string got(n, '\0'); ok = std::fread(&got[0], 1, n, f) == n && got == id; }
    uint32_t cnt = 0;
    ok = ok && u32(cnt) && cnt < 1024;
    for (uint32_t i = 0; ok && i < cnt; ++i) {
        uint64_t k = 0, sum = 0;
        uint32_t fmt = 0, len = 0;
        ok = std::fread(&k, 8, 1, f) == 1 && std::fread(&sum, 8, 1, f) == 1 && u32(fmt) && u32(len) && len > 0 && S.bytes + len <= MAX_BYTES;
        if (!ok) break;
        Bin b; b.format = fmt; b.data.resize(len);
        ok = std::fread(b.data.data(), 1, len, f) == len;
        uint64_t h = 14695981039346656037ull;
        for (uint8_t c : b.data) { h ^= c; h *= 1099511628211ull; }
        ok = ok && h == sum;  // beschädigte Datei: ab hier nichts mehr übernehmen
        if (ok) { S.bytes += len; S.bins[k] = std::move(b); }
    }
    std::fclose(f);
    if (!S.bins.empty()) {
        if (FILE* t2 = std::fopen(tryPath().c_str(), "wb")) { std::fclose(t2); S.trying = true; S.tryT = t; }
    }
}
// fertiges Programm in p laden; false = nicht vorhanden oder vom Treiber abgelehnt (dann normal übersetzen)
inline bool load(GLuint p, uint64_t key) {
    State& S = g_st;
    auto it = S.bins.find(key);
    if (it == S.bins.end()) return false;
    while (glGetError() != GL_NO_ERROR) {}
    glProgramBinary(p, it->second.format, it->second.data.data(), GLsizei(it->second.data.size()));
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (glGetError() == GL_NO_ERROR && ok) { ++S.hits; return true; }
    S.bytes -= it->second.data.size();
    S.bins.erase(it);
    S.dirty = true;
    return false;
}
// frisch verknüpftes Programm merken
inline void store(GLuint p, uint64_t key, double t) {
    State& S = g_st;
    if (S.path.empty()) return;
    ++S.misses;
    GLint len = 0;
    glGetProgramiv(p, GL_PROGRAM_BINARY_LENGTH, &len);
    if (len <= 0 || S.bytes + size_t(len) > MAX_BYTES) return;
    Bin b; b.data.resize(size_t(len));
    GLsizei got = 0;
    while (glGetError() != GL_NO_ERROR) {}
    glGetProgramBinary(p, len, &got, &b.format, b.data.data());
    if (glGetError() != GL_NO_ERROR || got <= 0) return;
    b.data.resize(size_t(got));
    S.bytes += size_t(got);
    S.bins[key] = std::move(b);
    S.dirty = true; S.lastAdd = t;
}
inline bool active() { return !g_st.path.empty(); }
inline bool save() {
    State& S = g_st;
    S.dirty = false;
    if (S.path.empty()) return false;
    const std::string tmp = S.path + ".tmp";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    auto u32 = [&](uint32_t v) { return std::fwrite(&v, 4, 1, f) == 1; };
    bool ok = u32(MAGIC) && u32(uint32_t(S.id.size())) && std::fwrite(S.id.data(), 1, S.id.size(), f) == S.id.size() && u32(uint32_t(S.bins.size()));
    for (const auto& kv : S.bins) {
        uint64_t h = 14695981039346656037ull;
        for (uint8_t c : kv.second.data) { h ^= c; h *= 1099511628211ull; }
        ok = ok && std::fwrite(&kv.first, 8, 1, f) == 1 && std::fwrite(&h, 8, 1, f) == 1 && u32(kv.second.format) && u32(uint32_t(kv.second.data.size())) &&
             std::fwrite(kv.second.data.data(), 1, kv.second.data.size(), f) == kv.second.data.size();
    }
    ok = std::fclose(f) == 0 && ok;
    if (!ok) { std::remove(tmp.c_str()); return false; }
    return replaceFile(tmp.c_str(), S.path.c_str());
}
// je Bild: neue Programme gesammelt sichern, sobald eine Weile keines mehr dazukam; die Merkdatei löschen, wenn alles läuft
inline void tick(double t) {
    State& S = g_st;
    if (S.trying && t - S.tryT > 3.0) { std::remove(tryPath().c_str()); S.trying = false; }
    if (S.dirty && t - S.lastAdd > 1.5) save();
}

}  // namespace shadercache
