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
//  - Brücken mit Bögen und Pfeilern zwischen gleich hohen Hängen (ab 1.85 zufällig 6 bis 20 Blöcke über dem Grund)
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
constexpr int SD_PLATEAU = 58;                 // ab 1.82 Boden des Raums mit dem Schwefelloch (eine Terrassenhöhe; ab 1.83 58)
constexpr int SD_VALLEY = 40;                  // Ufer und Grund der Terrassen (ab 1.83 eben mit dem Sud)
constexpr int SD_STEP = 6;                     // Terrassenhöhe
constexpr int H = 128;
// ab 1.85 Stand des Generators je Chunk: schon erzeugte Chunks behalten ihren Stand (die Welt merkt ihn sich), neue bekommen den
// neuesten. 184 = Gelände aus 1.84, 185 = höhere Brücken und frei stehendes Schwefelloch
constexpr int SD_VER_OLDEST = 184, SD_VER_LATEST = 185;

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
    float lake(int x, int z) const { return fbm(x / 150.f - 50.f, z / 150.f, s + 4u, 3); }  // klein = See
    static constexpr float LAKE_T = 0.47f;  // darunter Sudsee (etwa ein Drittel der Fläche)
    float ramp(int x, int z) const { return fbm(x / 60.f + 300.f, z / 60.f, s + 3u, 2); }    // > 0.72: Hang mit Treppen
    // Höhe der Tafelberge 0..1 (vor den Terrassen); zu Flüssen und Seen hin niedriger
    float mesa(int x, int z) const {
        const float m = fbm(x / 110.f - 200.f, z / 110.f, s + 5u, 3);
        float e = std::min(1.f, std::max(0.f, (m - 0.30f) / 0.36f));
        const float r = river(x, z), l = lake(x, z);
        // ab 1.83 (2): zu Flüssen und Seen hin bis auf Uferhöhe hinab (sanft, ohne Mindesthöhe)
        e = 0.12f + 0.88f * e;
        e *= smooth(std::min(1.f, std::max(0.f, (r - 0.05f) / 0.16f)));
        e *= smooth(std::min(1.f, std::max(0.f, (l - LAKE_T) / 0.10f)));
        return e;
    }
    // Felsnadel-Gruppe in der Zelle (Raster 44): eine große Nadel, dazu bis zu drei kleinere ringsum
    struct Spire { float x, z, r; int top; };
    int spires(int gx, int gz, Spire out[4]) const {
        if (hf(gx, gz, s + 20u) > 0.42f) return 0;
        Spire m;
        m.x = gx * 44.f + 8.f + 28.f * hf(gx, gz, s + 21u);
        m.z = gz * 44.f + 8.f + 28.f * hf(gx, gz, s + 22u);
        if (portalDist(int(m.x), int(m.z)) < 34.f) return 0;
        m.r = 3.f + 3.5f * hf(gx, gz, s + 23u);
        m.top = 78 + int(36.f * hf(gx, gz, s + 24u));
        out[0] = m;
        const int n = 1 + int(hf(gx, gz, s + 26u) * 3.99f);
        for (int k = 1; k < n; ++k) {
            const float a = hf(gx, gz, s + 30u + uint32_t(k)) * 6.2831853f, d = m.r * (1.3f + 0.9f * hf(gx, gz, s + 34u + uint32_t(k)));
            out[k] = {m.x + std::cos(a) * d, m.z + std::sin(a) * d, m.r * (0.35f + 0.25f * hf(gx, gz, s + 38u + uint32_t(k))),
                      SD_POOL_Y + int(float(m.top - SD_POOL_Y) * (0.45f + 0.3f * hf(gx, gz, s + 42u + uint32_t(k))))};
        }
        return n;
    }
    static float portalDist(int x, int z) { const float dx = float(x - SD_PORTAL_X), dz = float(z - SD_PORTAL_Z); return std::sqrt(dx * dx + dz * dz); }
    // Höhe der Oberfläche (oberster fester Block) ohne Brücken, Becken und Höhlen
    int height(int x, int z) const {
        if (x < SD_X0 + SD_WALL || x >= SD_X1 - SD_WALL) return H - 2;
        const float r = river(x, z), pd = portalDist(x, z);
        float l = lake(x, z);
        if (pd < 40.f) l = std::max(l, LAKE_T + 0.2f * (1.f - pd / 40.f));  // kein See am Schwefelloch
        int h;
        if (l < LAKE_T) {  // Sudsee: Grund 34..37, darin kleine Basaltinseln
            h = 34 + int(3.f * fbm(x / 13.f, z / 13.f, s + 7u, 2));
            const float isl = fbm(x / 10.f, z / 10.f, s + 8u, 2);
            if (isl > 0.67f && l > LAKE_T - 0.16f) h = SD_POOL_Y + int((isl - 0.67f) * 14.f);  // Rand eben mit dem Sud
        } else if (r < 0.04f) {  // Fluss
            h = SD_POOL_Y - 3 + int(3.f * smooth(r / 0.04f));
        } else {
            // ab 1.84: Ufer eben mit dem Sud (y = SD_POOL_Y), dahinter steigt das Land fließend an: weiche Hügel und Berge ohne Stufen,
            // mit einem gratigen Anteil für steilere Rücken (die Felsnadeln bleiben steil)
            const float e = mesa(x, z);
            const float ridge = 1.f - std::fabs(fbm(x / 64.f + 31.f, z / 64.f, s + 16u, 2) - 0.5f) * 2.f;  // 1 auf dem Grat
            float hc = float(SD_POOL_Y) + e * 40.f + e * e * ridge * 14.f + 2.f * (fbm(x / 17.f, z / 17.f, s + 7u, 2) - 0.5f) * e;
            if (pd < 34.f) {  // um das Schwefelloch eine ebene Fläche auf SD_PLATEAU
                const float k = pd < 18.f ? 1.f : smooth(1.f - (pd - 18.f) / 16.f);
                hc = hc + (float(SD_PLATEAU) + 0.4f - hc) * k;
            }
            h = int(std::floor(hc));
        }
        // Felsnadeln: unten breit, nach oben in Absätzen schmaler
        const int gx = int(std::floor(x / 44.f)), gz = int(std::floor(z / 44.f));
        for (int i = gx - 1; i <= gx + 1; ++i)
            for (int j = gz - 1; j <= gz + 1; ++j) {
                Spire sp[4];
                const int n = spires(i, j, sp);
                for (int k = 0; k < n; ++k) {
                    const float d = std::sqrt((x + 0.5f - sp[k].x) * (x + 0.5f - sp[k].x) + (z + 0.5f - sp[k].z) * (z + 0.5f - sp[k].z));
                    const float rj = sp[k].r + 0.7f * (hf(x, z, s + 25u) - 0.5f);
                    if (d >= rj) continue;
                    const float q = d / rj;  // 0 Mitte .. 1 Rand
                    const float tier = std::floor(q * 4.f) / 4.f;  // vier Absätze
                    h = std::max(h, SD_POOL_Y + int(float(sp[k].top - SD_POOL_Y) * std::pow(1.f - tier, 0.9f) * (0.92f + 0.08f * (1.f - q))));
                }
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
        const int a0 = seg * 80 + int(hf(line, seg, s + 33u) * 24.f);
        // Höhen entlang der Linie einmal vorab (a0 - 3 .. a0 + 55 + 90 + 3)
        constexpr int LO = 3, N = 56 + 90 + 7;
        int hs[N];
        for (int i = 0; i < N; ++i) hs[i] = alongZ ? height(line, a0 - LO + i) : height(a0 - LO + i, line);
        auto hAt = [&](int t) { return hs[t - a0 + LO]; };
        // ab 1.84: Anfang an einer Hangkante (dahinter geht es abwärts), Ende wieder auf Gelände derselben Höhe (höchstens 1 Block
        // darüber oder darunter), und an beiden Enden noch 3 Blöcke ebener Boden: so endet keine Brücke im Nichts oder vor einer Wand.
        // ab 1.85: alle möglichen Brücken des Abschnitts werden geprüft; welche gebaut wird, entscheidet eine zufällige Wunschhöhe
        // (6 bis 20 Blöcke Luft unter der Brücke). Wo die Berge es hergeben, entstehen so auch sehr hohe Brücken.
        const float want = 6.f + 14.f * hf(line, seg, s + 34u);
        bool found = false;
        float best = 1e9f;
        for (int a = a0; a < a0 + 56; ++a) {
            const int ha = hAt(a);
            auto flat = [&](int t0, int dir) { for (int k = 1; k <= 3; ++k) if (std::abs(hAt(t0 + dir * k) - ha) > 1) return false; return true; };
            if (ha < SD_POOL_Y + 12 || hAt(a + 1) >= ha || !flat(a, -1)) continue;
            int lowest = ha;
            for (int b = a + 2; b <= a + 90; ++b) {
                const int hb = hAt(b);
                if (hb > ha + 1) break;                       // Gelände im Weg
                lowest = std::min(lowest, hb);
                if (hb >= ha - 1 && b - a >= 12) {
                    const int gap = ha - lowest;              // Luft unter der Brücke (etwa)
                    if (gap >= 6 && gap <= 21 && flat(b, 1)) {
                        const float d = std::fabs(float(gap) - want) + 0.02f * float(b - a);  // bei gleicher Höhe die kürzere
                        if (d < best) { best = d; br = {alongZ, line, a, b, ha}; found = true; }
                    }
                    break;
                }
            }
        }
        return found;
    }
    // bis 1.84 (für Chunks, die schon mit 1.84 erzeugt wurden): die erste passende Brücke des Abschnitts
    bool bridgeOn184(bool alongZ, int line, int seg, Bridge& br) const {
        if (hf(line, seg, s + (alongZ ? 31u : 32u)) > 0.85f) return false;
        auto hAt = [&](int t) { return alongZ ? height(line, t) : height(t, line); };
        const int a0 = seg * 80 + int(hf(line, seg, s + 33u) * 24.f);
        // ab 1.84: Anfang an einer Hangkante (dahinter geht es abwärts), Ende wieder auf Gelände derselben Höhe (höchstens 1 Block
        // darüber oder darunter), und an beiden Enden noch 3 Blöcke ebener Boden: so endet keine Brücke im Nichts oder vor einer Wand
        for (int a = a0; a < a0 + 56; ++a) {
            const int ha = hAt(a);
            auto flat = [&](int t0, int dir) { for (int k = 1; k <= 3; ++k) if (std::abs(hAt(t0 + dir * k) - ha) > 1) return false; return true; };
            if (ha < SD_POOL_Y + 12 || hAt(a + 1) >= ha || !flat(a, -1)) continue;
            int lowest = ha;
            for (int b = a + 2; b <= a + 90; ++b) {
                const int hb = hAt(b);
                if (hb > ha + 1) break;                       // Gelände im Weg
                lowest = std::min(lowest, hb);
                if (hb >= ha - 1 && b - a >= 12) {
                    if (ha - lowest < 6 || !flat(b, 1)) break;  // keine Senke bzw. dahinter kein ebener Boden (weder Abgrund noch Wand)
                    br = {alongZ, line, a, b, ha};
                    return true;
                }
            }
            return false;
        }
        return false;
    }
    bool bridgeOn(bool alongZ, int line, int seg, Bridge& br, int ver) const { return ver < 185 ? bridgeOn184(alongZ, line, seg, br) : bridgeOn(alongZ, line, seg, br); }
    static int lineOf(int v) { return int(std::floor((v + 16) / 32.f)) * 32; }
};

}  // namespace sulfur
