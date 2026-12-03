#pragma once
// ab 1.81 Schwefeltiefe: eine endlose Schluchtenwelt aus schwarzem Basalt.
// Die Dimension liegt in derselben Welt, weit im Osten (x von SD_X0 bis SD_X1): so gelten Speichern, Truhen, Öfen, Tiere und
// Karte ohne Sonderwege. Die Oberwelt endet bei x = OW_EDGE an einer Wand aus Grundgestein; dazwischen liegt nur Grundgestein.
// In die Schwefeltiefe kommt man nur durch das Schwefelloch (Basalthöhle in der Oberwelt) und landet immer am einzigen
// Schwefelloch der Dimension (SD_PORTAL_X, SD_PORTAL_Z).
//
// Aufbau (alles fest aus Lage und Seed, damit Nachbar-Chunks zusammenpassen):
//  - Plateaus (Oberkante 90..106, in Terrassen) und Schluchten (Boden 33..42) aus einem weichen Rauschfeld; an den Rändern
//    steile Klippen, an manchen Stellen flache Hänge, auf denen Basalttreppen hinabführen
//  - Becken aus Schwefelsud am Schluchtboden (bis y = SD_POOL_Y), am Ufer Schwefelkristalle
//  - Felsnadeln in den Schluchten (oben schmaler), manche ragen weit über die Plateaus
//  - alte Brücken aus Basaltziegeln mit Brüstung und Bögen zwischen den Plateaus
//  - kurze Durchgänge im Fels nahe am Schluchtboden
//  - Schwefelkruste (gelb) auf Plateaukanten und an den Oberkanten der Klippen
#include "Chunk.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sulfur {

constexpr int OW_EDGE = 32768;                 // Oberwelt endet hier (Wand aus Grundgestein)
constexpr int SD_X0 = 36864, SD_X1 = 65536;    // Schwefeltiefe (x), z unbegrenzt
constexpr int SD_WALL = 48;                    // an den Rändern eine hohe Basaltwand
constexpr int SD_PORTAL_X = 49152, SD_PORTAL_Z = 8;  // Mitte des einzigen Schwefellochs der Dimension
constexpr int SD_POOL_Y = 36;                  // Oberfläche der Sudbecken
constexpr int SD_PLATEAU = 92;                 // unterste Plateauhöhe (Brücken liegen hier)
constexpr int H = 128;

inline bool inZoneX(int x) { return x >= SD_X0 && x < SD_X1; }
inline bool inZoneChunk(int cx) { return cx * 16 >= SD_X0 && cx * 16 < SD_X1; }
inline bool borderChunk(int cx) { return cx * 16 + 16 > OW_EDGE && cx * 16 < SD_X0; }  // Grundgestein zwischen den Welten
inline bool inSulfur(float x) { return x >= float(SD_X0) - 64.f; }

// ---------- Rauschen (eigenes, schnell, aus dem Seed) ----------
inline uint32_t hash3(int32_t x, int32_t z, uint32_t s) {
    uint32_t h = uint32_t(x) * 0x8DA6B343u ^ uint32_t(z) * 0xD8163841u ^ s * 0xCB1AB31Fu;
    h ^= h >> 13; h *= 0x85EBCA6Bu; h ^= h >> 16; h *= 0xC2B2AE35u; h ^= h >> 15;
    return h;
}
inline float hf(int32_t x, int32_t z, uint32_t s) { return float(hash3(x, z, s) & 0xFFFFFFu) / 16777215.f; }
inline float smooth(float t) { return t * t * (3.f - 2.f * t); }
inline float vnoise(float x, float z, uint32_t s) {
    const int x0 = int(std::floor(x)), z0 = int(std::floor(z));
    const float fx = smooth(x - x0), fz = smooth(z - z0);
    const float a = hf(x0, z0, s), b = hf(x0 + 1, z0, s), c = hf(x0, z0 + 1, s), d = hf(x0 + 1, z0 + 1, s);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fz;
}
inline float fbm(float x, float z, uint32_t s, int oct) {
    float v = 0.f, amp = 0.5f, sum = 0.f;
    for (int i = 0; i < oct; ++i) { v += vnoise(x, z, s + uint32_t(i) * 7919u) * amp; sum += amp; x = x * 2.03f + 17.1f; z = z * 2.03f - 9.7f; amp *= 0.5f; }
    return v / sum;
}

struct Gen {
    uint32_t s;
    explicit Gen(int64_t seed) : s(uint32_t(uint64_t(seed) * 0x9E3779B97F4A7C15ULL >> 32) ^ 0x5D1F00Du) {}

    // Plateau (1) oder Schlucht (0), weich; um das Schwefelloch immer Plateau. Die Schluchten bilden ein Netz gewundener Rinnen
    // (zwei Maßstäbe, "Fluss"-Rauschen: tief, wo das Rauschen nahe 0,5 liegt), dazu ein paar weite Kessel mit Becken.
    float plateauField(int x, int z) const {
        const float wx = x + 30.f * (fbm(x / 80.f, z / 80.f, s + 11u, 2) - 0.5f), wz = z + 30.f * (fbm(x / 80.f + 40.f, z / 80.f, s + 12u, 2) - 0.5f);
        const float r1 = std::fabs(fbm(wx / 150.f, wz / 150.f, s + 1u, 3) - 0.5f) * 2.f;
        const float r2 = std::fabs(fbm(wx / 85.f + 70.f, wz / 85.f, s + 2u, 2) - 0.5f) * 2.f;
        const float basin = fbm(wx / 70.f - 50.f, wz / 70.f, s + 4u, 2);
        float p = std::min(r1 / 0.15f, r2 / 0.10f) * 0.5f;      // 0 in der Rinnenmitte, 0,5 am Rand
        p = std::min(p, std::max(0.f, (0.76f - basin) * 4.f));  // Kessel
        p = std::min(1.f, p);
        const float dx = float(x - SD_PORTAL_X), dz = float(z - SD_PORTAL_Z), d = std::sqrt(dx * dx + dz * dz);
        if (d < 40.f) p = std::max(p, 0.62f + 0.3f * (1.f - d / 40.f));
        return p;
    }
    float rampField(int x, int z) const { return fbm(x / 55.f + 300.f, z / 55.f, s + 3u, 2); }  // > 0.62: flacher Hang
    int plateauTop(int x, int z) const {
        const float t = fbm(x / 120.f - 200.f, z / 120.f, s + 5u, 2);
        const int step = t > 0.58f ? 2 : (t > 0.47f ? 1 : 0);  // wenige, große Terrassen
        const float dx = float(x - SD_PORTAL_X), dz = float(z - SD_PORTAL_Z);
        if (dx * dx + dz * dz < 20.f * 20.f) return SD_PLATEAU;           // eben ums Schwefelloch
        return SD_PLATEAU + 7 * step;
    }
    int floorY(int x, int z) const { return 33 + int(fbm(x / 38.f, z / 38.f, s + 7u, 3) * 11.f); }
    // Felsnadel in der Zelle (Raster 30): Mitte, Grundradius, Spitze
    bool needle(int gx, int gz, float& nx, float& nz, float& r, int& top) const {
        if (hf(gx, gz, s + 20u) > 0.42f) return false;
        nx = gx * 30.f + 5.f + 20.f * hf(gx, gz, s + 21u);
        nz = gz * 30.f + 5.f + 20.f * hf(gx, gz, s + 22u);
        r = 2.2f + 3.f * hf(gx, gz, s + 23u);
        top = 66 + int(54.f * hf(gx, gz, s + 24u));
        return true;
    }
    // Höhe der Oberfläche (oberster fester Block) ohne Brücken und Durchgänge
    int height(int x, int z) const {
        if (x < SD_X0 + SD_WALL || x >= SD_X1 - SD_WALL) return H - 2;
        const float p = plateauField(x, z), ramp = rampField(x, z);
        const int fl = floorY(x, z), top = plateauTop(x, z);
        // Klippe: Übergang über ein schmales Band; an Hängen breit (begehbar, mit Treppen)
        const float lo = ramp > 0.66f ? 0.38f : 0.48f, hi = ramp > 0.66f ? 0.58f : 0.52f;
        const float t = std::min(1.f, std::max(0.f, (p - lo) / (hi - lo)));
        const float k = ramp > 0.66f ? t : smooth(smooth(t));
        int h = fl + int(std::lround(float(top - fl) * k));
        // Felsnadeln (nur außerhalb der Plateaus sichtbar)
        const int gx = int(std::floor(x / 30.f)), gz = int(std::floor(z / 30.f));
        for (int i = gx - 1; i <= gx + 1; ++i)
            for (int j = gz - 1; j <= gz + 1; ++j) {
                float nx, nz, r; int ntop;
                if (!needle(i, j, nx, nz, r, ntop)) continue;
                const float d = std::sqrt((x + 0.5f - nx) * (x + 0.5f - nx) + (z + 0.5f - nz) * (z + 0.5f - nz));
                if (d >= r) continue;
                const int base = floorY(int(nx), int(nz));
                const float q = std::min(1.f, 2.f * (1.f - d / r));
                h = std::max(h, base + int(float(ntop - base) * q));
            }
        return h;
    }
    // Brücken: Linien alle 40 Blöcke (in X- und in Z-Richtung), auf jeder Linie Abschnitte von 80 Blöcken. Eine Brücke gibt es,
    // wo beide Enden auf Plateauhöhe liegen und dazwischen eine Schlucht ist.
    struct Bridge { bool alongZ; int line; int a, b; int deck; };
    bool bridgeOn(bool alongZ, int line, int seg, Bridge& br) const {
        if (hf(line, seg, s + (alongZ ? 31u : 32u)) > 0.85f) return false;
        const int a = seg * 80 + 4 + int(hf(line, seg, s + 33u) * 20.f), len = 26 + int(hf(line, seg, s + 34u) * 46.f);
        const int b = a + len;
        auto hAt = [&](int t) { return alongZ ? height(line, t) : height(t, line); };
        if (hAt(a) < SD_PLATEAU || hAt(b) < SD_PLATEAU) return false;
        int lowest = 999;
        for (int t = a; t <= b; t += 4) lowest = std::min(lowest, hAt(t));
        if (lowest > SD_PLATEAU - 12) return false;
        br = {alongZ, line, a, b, SD_PLATEAU};
        return true;
    }
    static int lineOf(int v) { return int(std::floor((v + 20) / 40.f)) * 40; }
};

}  // namespace sulfur
