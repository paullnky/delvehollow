#pragma once
// ab 2.13 geworfene Schatten über eine Höhenkarte (Grafik-Einstellung SCHATTEN, Vorgabe aus).
// Je Spalte drei Werte (RGBA, 4 Byte): oberes Ende (y + 1) und unteres Ende des obersten zusammenhängenden Stücks, das Licht
// abhält (fester Block, Laub, Treppe, Stufe; nicht Wasser, Glas, Pflanzen, Fackeln), und die Höhe der obersten Flüssigkeit.
// Mit dem unteren Ende fällt Licht unter schwebenden Inseln und Überhängen hindurch, statt dass alles darunter im Schatten liegt.
// Die Karte ist 512 x 512 Spalten groß und läuft um (Spalte x, z -> Texel x & 511, z & 511); der Welt-Shader geht für jedes
// nahe Pixel ein Stück in Richtung Sonne bzw. Mond und prüft, ob der Strahl unterwegs in einem solchen Stück steckt.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "Chunk.h"

namespace shadowmap {

constexpr int N = 512;                 // Spalten je Achse
constexpr int CN = N / CX;             // Chunks je Achse (32)
constexpr float RANGE = 120.f;         // bis hierhin (Blöcke vom Spieler) gibt es Schatten; ab FADE blenden sie aus
constexpr float FADE = 96.f;
static_assert(N % CX == 0 && CX == CZ, "Karte in ganzen Chunks");

// hält dieser Block Sonnenlicht ab?
inline bool casterCalc(uint8_t b) {
    if (b == AIR || isLiquid(b) || b == GLASS || isPane(b) || b == DGLASS_B) return false;
    return fullCube(b) || isLeaves(b) || isShaped(b);
}
// ab 2.19 als Tabelle (wie fullCube): fillChunk fragt das für jeden Block von oben bis zum Boden, bei jedem neuen Mesh
inline const BlockBoolTab g_casterTab{[](uint8_t b) { return casterCalc(b); }};
inline bool caster(uint8_t b) { return g_casterTab.v[b]; }

struct HeightMap {
    static constexpr int BPP = 4;  // oben, unten, Flüssigkeit, Laub (ab 2.14: 255 = oberster Block ist Laub)
    std::vector<uint8_t> h = std::vector<uint8_t>(size_t(N) * N * BPP, 0);  // [(z * N + x) * 4 + k], oben 0 = nichts
    std::vector<int64_t> owner = std::vector<int64_t>(size_t(CN) * CN, INT64_MIN);  // welcher Chunk gerade an dieser Stelle steht
    uint32_t version = 0;  // zählt jede Änderung (für Tests)
    static int slot(int cx, int cz) { return (cz & (CN - 1)) * CN + (cx & (CN - 1)); }
    static int64_t key(int cx, int cz) { return (int64_t(cx) << 32) ^ int64_t(uint32_t(cz)); }
    // Werte eines Chunks eintragen; out16 (16 x 16 x 4, Zeile = z) bekommt dieselben Werte fürs Hochladen
    void fillChunk(const Chunk& c, int cx, int cz, uint8_t* out16 = nullptr) {
        const uint8_t* raw = c.raw();
        const int x0 = (cx * CX) & (N - 1), z0 = (cz * CZ) & (N - 1);
        for (int z = 0; z < CZ; ++z)
            for (int x = 0; x < CX; ++x) {
                int top = 0, bot = 0, liq = 0, y = CY - 1;
                auto at = [&](int yy) { return raw[(size_t(yy) * CZ + z) * CX + x]; };
                for (; y >= 0; --y) {
                    const uint8_t b = at(y);
                    if (!liq && isLiquid(b)) liq = y + 1;
                    if (caster(b)) { top = y + 1; break; }
                }
                for (bot = y; bot > 0 && caster(at(bot - 1)); --bot) {}
                if (!top) bot = 0;
                uint8_t* d = &h[(size_t(z0 + z) * N + x0 + x) * BPP];
                const uint8_t tb = top ? at(top - 1) : AIR;
                d[0] = uint8_t(top); d[1] = uint8_t(std::max(0, bot)); d[2] = uint8_t(liq); d[3] = isLeaves(tb) ? 255 : 0;  // ab 2.14 Laub
                if (out16) std::memcpy(out16 + (z * CX + x) * BPP, d, BPP);
            }
        owner[size_t(slot(cx, cz))] = key(cx, cz);
        ++version;
    }
    // Chunk wurde entladen: seine Stelle leeren (nur wenn dort nicht schon ein anderer steht)
    bool clearChunk(int cx, int cz) {
        int64_t& o = owner[size_t(slot(cx, cz))];
        if (o != key(cx, cz)) return false;
        o = INT64_MIN;
        const int x0 = (cx * CX) & (N - 1), z0 = (cz * CZ) & (N - 1);
        for (int z = 0; z < CZ; ++z) std::memset(&h[(size_t(z0 + z) * N + x0) * BPP], 0, CX * BPP);
        ++version;
        return true;
    }
    void clearAll() { std::fill(h.begin(), h.end(), 0); std::fill(owner.begin(), owner.end(), INT64_MIN); ++version; }
    // k: 0 oben, 1 unten, 2 Flüssigkeit, 3 Laub
    uint8_t at(int x, int z, int k = 0) const { return h[(size_t(z & (N - 1)) * N + (x & (N - 1))) * BPP + k]; }
};

// Richtung zum Licht und Stärke: am Tag die Sonne, nachts der Mond (schwächer); am Horizont blenden die Schatten aus.
// Die Richtung ist leicht nach Süden geneigt, damit auch mittags kurze Schatten neben Bäumen und Wänden liegen.
inline float lightFor(const float sun[3], float out[3]) {
    const bool day = sun[1] > 0.f;
    float d[3] = {day ? sun[0] : -sun[0], day ? sun[1] : -sun[1], 0.28f};
    const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (int i = 0; i < 3; ++i) out[i] = d[i] / l;
    const float e = day ? sun[1] : -sun[1];
    const float s = std::min(1.f, std::max(0.f, (e - 0.03f) / 0.14f));
    return (day ? 0.40f : 0.22f) * s * s * (3.f - 2.f * s);  // ab 2.16 etwas schwächer
}

}  // namespace shadowmap
