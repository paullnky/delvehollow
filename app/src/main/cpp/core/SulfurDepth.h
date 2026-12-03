#pragma once
// ab 1.81 Schwefeltiefe: eine endlose Schluchtenwelt aus schwarzem Basalt.
// Die Dimension liegt in derselben Welt, weit im Osten (x von SD_X0 bis SD_X1): so gelten Speichern, Truhen, Öfen, Tiere und
// Karte ohne Sonderwege. Die Oberwelt endet bei x = OW_EDGE an einer Wand aus Grundgestein; dazwischen liegt nur Grundgestein.
// In die Schwefeltiefe kommt man nur durch das Schwefelloch (Basalthöhle in der Oberwelt) und landet immer am einzigen
// Schwefelloch der Dimension (SD_PORTAL_X, SD_PORTAL_Z).
//
// Aufbau ab 1.82 (alles fest aus Lage und Seed, damit Nachbar-Chunks zusammenpassen):
//  - Talboden knapp über dem Sudspiegel (SD_POOL_Y); gewundene Sudflüsse und weite Sudseen mit kleinen Basaltinseln
//  - Tafelberge in Terrassen (je 6 Blöcke) mit säulig zerfransten Klippen; nahe an Flüssen und Seen werden sie niedriger
//  - einzelne hohe Felssäulen; auf den Terrassen runde Sudbecken mit Salzrand
//  - weißes Salz an den Klippenoberkanten und an den Ufern, darunter laufen Schwefeladern die Klippen hinab
//  - Brücken mit Bögen und Pfeilern zwischen gleich hohen Terrassen, an manchen Hängen Basalttreppen
//  - darunter Basalt mit Salz- und Schwefeladern und Höhlen, Kristalle an Boden, Wänden und Decken; ganz unten Schwefelseen
//    (wie die Lavaseen der Oberwelt: Sud bis Höhe 6 in einer flachen Halle, Salzrand, Kristalle am Ufer)
#include "Chunk.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sulfur {

constexpr int OW_EDGE = 32768;                 // Oberwelt endet hier (Wand aus Grundgestein)
constexpr int SD_X0 = 36864, SD_X1 = 65536;    // Schwefeltiefe (x), z unbegrenzt
constexpr int SD_WALL = 48;                    // an den Rändern eine hohe Basaltwand
constexpr int SD_PORTAL_X = 49152, SD_PORTAL_Z = 8;  // Mitte des einzigen Schwefellochs der Dimension
constexpr int SD_POOL_Y = 40;                  // ab 1.82 Sudspiegel (Flüsse, Seen, Höhlen unten)
constexpr int SD_PLATEAU = 60;                 // ab 1.82 Boden des Raums mit dem Schwefelloch (eine Terrassenhöhe)
constexpr int SD_VALLEY = 42;                  // Talboden
constexpr int SD_STEP = 6;                     // Terrassenhöhe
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

// 3D-Wertrauschen (Adern, Höhlen)
inline float hf3(int32_t x, int32_t y, int32_t z, uint32_t s) { return hf(x * 73 + y * 9176, z - y * 3307, s); }
inline float vnoise3(float x, float y, float z, uint32_t s) {
    const int x0 = int(std::floor(x)), y0 = int(std::floor(y)), z0 = int(std::floor(z));
    const float fx = smooth(x - x0), fy = smooth(y - y0), fz = smooth(z - z0);
    float c[2];
    for (int k = 0; k < 2; ++k) {
        const float a = hf3(x0, y0 + k, z0, s), b = hf3(x0 + 1, y0 + k, z0, s), cc = hf3(x0, y0 + k, z0 + 1, s), d = hf3(x0 + 1, y0 + k, z0 + 1, s);
        c[k] = (a + (b - a) * fx) + ((cc + (d - cc) * fx) - (a + (b - a) * fx)) * fz;
    }
    return c[0] + (c[1] - c[0]) * fy;
}

struct Gen {
    uint32_t s;
    explicit Gen(int64_t seed) : s(uint32_t(uint64_t(seed) * 0x9E3779B97F4A7C15ULL >> 32) ^ 0x5D1F00Du) {}

    // Fluss: 0 in der Flussmitte, wächst zum Ufer hin (gewundene Rinnen aus "Fluss"-Rauschen)
    float river(int x, int z) const {
        const float wx = x + 40.f * (fbm(x / 90.f, z / 90.f, s + 11u, 2) - 0.5f), wz = z + 40.f * (fbm(x / 90.f + 40.f, z / 90.f, s + 12u, 2) - 0.5f);
        return std::fabs(fbm(wx / 170.f, wz / 170.f, s + 1u, 3) - 0.5f) * 2.f;
    }
    float lake(int x, int z) const { return fbm(x / 130.f - 50.f, z / 130.f, s + 4u, 3); }  // klein = See
    float ramp(int x, int z) const { return fbm(x / 60.f + 300.f, z / 60.f, s + 3u, 2); }    // > 0.68: Hang mit Treppen
    // Höhe der Tafelberge 0..1 (vor den Terrassen)
    float mesa(int x, int z) const {
        const float m = fbm(x / 115.f - 200.f, z / 115.f, s + 5u, 3);
        float e = std::min(1.f, std::max(0.f, (m - 0.38f) / 0.30f));
        const float r = river(x, z), l = lake(x, z);
        e *= smooth(std::min(1.f, std::max(0.f, (r - 0.035f) / 0.16f)));   // zum Fluss hin niedriger
        e *= smooth(std::min(1.f, std::max(0.f, (l - 0.30f) / 0.14f)));    // zum See hin niedriger
        return e;
    }
    // Felssäule in der Zelle (Raster 36): Mitte, Radius, Spitze
    bool needle(int gx, int gz, float& nx, float& nz, float& r, int& top) const {
        if (hf(gx, gz, s + 20u) > 0.30f) return false;
        nx = gx * 36.f + 6.f + 24.f * hf(gx, gz, s + 21u);
        nz = gz * 36.f + 6.f + 24.f * hf(gx, gz, s + 22u);
        r = 1.8f + 2.6f * hf(gx, gz, s + 23u);
        top = 70 + int(34.f * hf(gx, gz, s + 24u));
        return true;
    }
    static float portalDist(int x, int z) { const float dx = float(x - SD_PORTAL_X), dz = float(z - SD_PORTAL_Z); return std::sqrt(dx * dx + dz * dz); }
    // Höhe der Oberfläche (oberster fester Block) ohne Brücken, Becken und Höhlen
    int height(int x, int z) const {
        if (x < SD_X0 + SD_WALL || x >= SD_X1 - SD_WALL) return H - 2;
        const float r = river(x, z), l = lake(x, z);
        // Talboden, Flussbett und Seegrund
        float base = float(SD_VALLEY) + 2.f * fbm(x / 23.f, z / 23.f, s + 7u, 2);
        if (r < 0.05f) base = std::min(base, float(SD_POOL_Y) - 3.f + 3.f * smooth(r / 0.05f) + 0.5f);
        if (l < 0.34f) {
            const float t = std::min(1.f, (0.34f - l) / 0.06f);
            base = base + (float(SD_POOL_Y) - 3.5f - base) * t;
            if (fbm(x / 9.f, z / 9.f, s + 8u, 2) > 0.66f) base = float(SD_POOL_Y) + 1.f + 2.f * hf(x >> 1, z >> 1, s + 9u);  // Basaltinseln
        }
        int h = int(std::floor(base));
        // Tafelberge in Terrassen; die Kanten säulig zerfranst (Zellen von 2 x 2 Blöcken springen eine Stufe vor oder zurück)
        float e = mesa(x, z);
        const float pd = portalDist(x, z);
        if (pd < 44.f) {  // um das Schwefelloch eine ebene Terrasse auf SD_PLATEAU
            const float want = float(SD_PLATEAU - SD_VALLEY) / float(SD_STEP) / 6.f + 0.5f / 6.f;
            const float k = pd < 26.f ? 1.f : 1.f - (pd - 26.f) / 18.f;
            e = e + (want - e) * k;
        }
        if (pd >= 30.f && ramp(x, z) > 0.72f) {  // Hang: gleichmäßig statt in Stufen (dort Treppen)
            const float hc = float(SD_VALLEY) + e * 6.f * SD_STEP;
            h = std::max(h, int(hc));
        } else {
            const float jit = 0.22f * (hf(x >> 1, z >> 1, s + 10u) - 0.5f);
            const int level = int(std::floor(e * 6.f + (pd < 26.f ? 0.f : jit)));
            if (level > 0) h = std::max(h, SD_VALLEY + level * SD_STEP);
        }
        // Felssäulen
        const int gx = int(std::floor(x / 36.f)), gz = int(std::floor(z / 36.f));
        for (int i = gx - 1; i <= gx + 1; ++i)
            for (int j = gz - 1; j <= gz + 1; ++j) {
                float nx, nz, rr; int ntop;
                if (!needle(i, j, nx, nz, rr, ntop)) continue;
                if (portalDist(int(nx), int(nz)) < 30.f) continue;
                const float d = std::sqrt((x + 0.5f - nx) * (x + 0.5f - nx) + (z + 0.5f - nz) * (z + 0.5f - nz));
                const float rj = rr + 0.6f * (hf(x, z, s + 25u) - 0.5f);
                if (d >= rj) continue;
                const float q = std::min(1.f, 1.6f * (1.f - d / rj));
                h = std::max(h, SD_VALLEY + int(float(ntop - SD_VALLEY) * (0.55f + 0.45f * q)));
            }
        return std::min(h, H - 4);
    }
    // Runde Sudbecken mit Salzrand auf ebenen Terrassen (Raster 26)
    bool pool(int gx, int gz, int& px, int& pz, float& rad) const {
        if (hf(gx, gz, s + 70u) > 0.45f) return false;
        px = gx * 26 + 6 + int(hf(gx, gz, s + 71u) * 14.f);
        pz = gz * 26 + 6 + int(hf(gx, gz, s + 72u) * 14.f);
        rad = 2.6f + 3.2f * hf(gx, gz, s + 73u);
        if (portalDist(px, pz) < 34.f) return false;
        const int h0 = height(px, pz);
        if (h0 < SD_VALLEY + SD_STEP) return false;  // nur auf Terrassen
        for (int k = 0; k < 8; ++k) {
            const float a = k * 0.785398f;
            if (height(px + int(std::cos(a) * (rad + 1.5f)), pz + int(std::sin(a) * (rad + 1.5f))) != h0) return false;
        }
        return true;
    }
    // Brücken: Linien alle 48 Blöcke (in X- und in Z-Richtung), auf jeder Linie Abschnitte von 96 Blöcken. Eine Brücke gibt es,
    // wo beide Enden auf derselben Terrasse liegen und dazwischen tieferes Gelände ist.
    struct Bridge { bool alongZ; int line; int a, b; int deck; };
    bool bridgeOn(bool alongZ, int line, int seg, Bridge& br) const {
        if (hf(line, seg, s + (alongZ ? 31u : 32u)) > 0.85f) return false;
        auto hAt = [&](int t) { return alongZ ? height(line, t) : height(t, line); };
        const int a0 = seg * 80 + int(hf(line, seg, s + 33u) * 24.f);
        // Anfang: erster Punkt auf einer Terrasse ab 2 Stufen, hinter dem es abwärts geht; Ende: wieder eine Terrasse, gleich hoch
        // oder eine Stufe höher (dort führt die Brücke in einen Einschnitt)
        for (int a = a0; a < a0 + 40; ++a) {
            const int ha = hAt(a);
            if (ha < SD_VALLEY + 2 * SD_STEP || (ha - SD_VALLEY) % SD_STEP != 0 || hAt(a + 1) >= ha) continue;
            int lowest = ha;
            for (int b = a + 2; b <= a + 70; ++b) {
                const int hb = hAt(b);
                if (hb > ha + SD_STEP) break;                 // zu hohes Gelände im Weg
                if (hb > ha && b - a < 12) break;
                lowest = std::min(lowest, hb);
                if (hb >= ha && b - a >= 12) {
                    if (ha - lowest < 8) break;               // keine nennenswerte Senke
                    br = {alongZ, line, a, b, ha};
                    return true;
                }
            }
            return false;
        }
        return false;
    }
    static int lineOf(int v) { return int(std::floor((v + 16) / 32.f)) * 32; }
};

}  // namespace sulfur
