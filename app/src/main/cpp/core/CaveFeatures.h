#pragma once
// ab 1.75: besondere Höhlen (Spinnenhöhle, Pilzhöhle). Die Welt ist in Gebiete von 10 x 10 Chunks (160 x 160 Blöcke) geteilt;
// ab 1.76 liegt in etwa jedem vierten eine Pilzhöhle, in etwa jedem sechsten eine Spinnenhöhle (nie beide). Alles folgt fest aus
// Seed und Gebiet. Spinnenhöhle: eine große Halle (Ellipse mit gewölbter Decke, Stufen im Boden, ein paar Steinsäulen) mit
// erhöhtem Nest (die Königin wohnt dort), Spinnweben, Eiersäcken. Pilzhöhle (ab 1.76): ein großer Raum aus zwei oder drei
// ineinander übergehenden Kuppeln, jedes Mal anders geformt und verschieden groß, mit violettem Gras, Leuchtpilzen, Großpilzen,
// Ranken und immer einem Teich oder See (mit Quallen); kein Bach mehr. Von jeder Halle führen vier lange Gänge nach außen und
// steigen bis in die Höhe der übrigen Höhlen, so dass beide Höhlen immer an andere Höhlen anschließen (nie bis zur Oberfläche).
// Jeder Chunk wertet alle Höhlen in der Nähe selbst aus (gleiches Ergebnis an den Chunk-Grenzen).
// Dazu ab 1.76 die Lavaseen (namespace lavafeat): tief unten, Oberfläche immer auf Höhe 6, drei bis vier Blöcke tief.
#include <cmath>
#include <cstdint>

namespace cavefeat {

enum Kind : int { NONE = 0, SPIDER = 1, MUSHROOM = 2 };
constexpr int REGION = 160;  // Blöcke
constexpr int MAX_TUN = 4, TUN_PTS = 12, MAX_MUSH = 10, MAX_LOBES = 3;

struct Feature {
    int kind = NONE;
    int rx = 0, rz = 0;          // Gebiet
    int x = 0, z = 0, floorY = 0;  // Mitte der Halle, Boden (erste freie Zelle)
    int ax = 0, az = 0, hy = 0;    // Halbachsen und größte Höhe der Halle
    uint32_t seed = 0;
    int nt = 0;
    float tx[MAX_TUN][TUN_PTS], ty[MAX_TUN][TUN_PTS], tz[MAX_TUN][TUN_PTS];
    float tr[MAX_TUN];
    int nx = 0, nz = 0;            // Spinnenhöhle: Mitte des Nests (die Königin steht bei floorY + 2)
    int nl = 1;                    // Kuppeln der Halle (die erste ist x/z/ax/az)
    float lx[MAX_LOBES], lz[MAX_LOBES], lax[MAX_LOBES], laz[MAX_LOBES];
    float pondX = 0.f, pondZ = 0.f, pondR = 0.f, pond2X = 0.f, pond2Z = 0.f, pond2R = 0.f;  // Pilzhöhle: Teich oder See (zwei Kreise)
    int pondD = 2;                 // Tiefe des Wassers
    int nm = 0, mx[MAX_MUSH], mz[MAX_MUSH], mh[MAX_MUSH], mr[MAX_MUSH];  // Großpilze: Lage, Stielhöhe, Hutradius
    int pillars = 0, px[4], pz[4];
};

inline uint32_t mix32(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h; }
// ab 1.76 nacheinander gemischt (vorher ergaben (x, z) und (-x, -z) denselben Wert: gespiegelte Gebiete hatten gleiche Höhlen)
inline uint32_t hash(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    uint32_t h = mix32(a + 0x9E3779B9u);
    h = mix32(h ^ (b + 0x85ebca6bu));
    h = mix32(h ^ (c + 0xc2b2ae35u));
    return mix32(h ^ (d + 0x27d4eb2fu));
}
inline float h01(uint32_t h) { return float(h & 0xFFFFFFu) / 16777216.f; }
inline int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// Abstand Punkt - Strecke im Quadrat (3D)
inline float segDist2(float px, float py, float pz, float ax, float ay, float az, float bx, float by, float bz) {
    const float vx = bx - ax, vy = by - ay, vz = bz - az, L = vx * vx + vy * vy + vz * vz;
    float t = L > 1e-6f ? ((px - ax) * vx + (py - ay) * vy + (pz - az) * vz) / L : 0.f;
    t = std::max(0.f, std::min(1.f, t));
    const float dx = ax + vx * t - px, dy = ay + vy * t - py, dz = az + vz * t - pz;
    return dx * dx + dy * dy + dz * dz;
}

inline bool feature(int64_t seed, int rx, int rz, Feature& f) {
    f = Feature();
    const uint32_t s0 = uint32_t(seed) ^ uint32_t(uint64_t(seed) >> 32) * 0x85ebca6bu;
    const uint32_t h = hash(s0, uint32_t(rx), uint32_t(rz), 0x51a7u);
    const uint32_t roll = h % 100u;
    if (roll < 24u) f.kind = MUSHROOM;        // ab 1.76 etwa jedes vierte Gebiet (vorher jedes achte)
    else if (roll < 42u) f.kind = SPIDER;     // ab 1.76 etwa jedes sechste (vorher jedes achte)
    else return false;
    f.rx = rx; f.rz = rz; f.seed = h;
    uint32_t k = 1;
    auto R = [&]() { return h01(hash(h, k++, uint32_t(rx), uint32_t(rz))); };
    f.x = rx * REGION + 50 + int(R() * 60.f);
    f.z = rz * REGION + 50 + int(R() * 60.f);
    if (f.kind == MUSHROOM) {
        // ab 1.76 etwas höher (Boden 17-26), aber nie an der Oberfläche (WorldGen begrenzt je Spalte); Größe und Form verschieden:
        // eine Hauptkuppel und ein bis zwei angesetzte, kleinere Kuppeln
        f.floorY = 17 + int(R() * 10.f);
        f.ax = 11 + int(R() * 9.f); f.az = 10 + int(R() * 8.f); f.hy = 11 + int(R() * 6.f);
        f.nl = 1 + int(R() * 2.99f);
    } else {
        f.floorY = 14 + int(R() * 6.f);  // tief unten (Boden 14-19)
        f.ax = 13 + int(R() * 3.f); f.az = 12 + int(R() * 3.f); f.hy = 11;
        f.nl = 1;
    }
    f.lx[0] = float(f.x); f.lz[0] = float(f.z); f.lax[0] = float(f.ax); f.laz[0] = float(f.az);
    for (int i = 1; i < f.nl; ++i) {
        const float a = R() * 6.2831853f, sc = 0.50f + 0.30f * R();
        f.lax[i] = float(f.ax) * sc * (0.85f + 0.3f * R()); f.laz[i] = float(f.az) * sc * (0.85f + 0.3f * R());
        const float d = 0.75f + 0.25f * R();  // Mitte am Rand der Hauptkuppel: die Kuppeln gehen ineinander über
        f.lx[i] = float(f.x) + std::cos(a) * float(f.ax) * d; f.lz[i] = float(f.z) + std::sin(a) * float(f.az) * d;
    }
    // Gänge nach außen: vier, lang (bis etwa 130 Blöcke), steigen bis in die Höhe der übrigen Höhlen (30-50)
    f.nt = MAX_TUN;
    const float a0 = R() * 6.2831853f;
    for (int t = 0; t < MAX_TUN; ++t) {
        float a = a0 + 1.5708f * float(t) + (R() - 0.5f) * 0.6f;
        float x = float(f.x) + std::cos(a) * float(f.ax) * 0.7f, z = float(f.z) + std::sin(a) * float(f.az) * 0.7f, y = float(f.floorY) + 1.5f;
        const float goal = 30.f + R() * 18.f;
        f.tr[t] = 1.9f + R() * 0.5f;
        for (int p = 0; p < TUN_PTS; ++p) {
            f.tx[t][p] = x; f.ty[t][p] = y; f.tz[t][p] = z;
            a += (R() - 0.5f) * 0.6f;
            x += std::cos(a) * 11.f; z += std::sin(a) * 11.f;
            y = std::max(12.f, std::min(50.f, y + (goal - y) * 0.22f + (R() - 0.5f) * 3.f));
        }
    }
    // Säulen
    f.pillars = 2 + int(R() * 3.f);
    for (int i = 0; i < f.pillars; ++i) {
        const float a = R() * 6.2831853f, d = 0.35f + 0.3f * R();
        f.px[i] = f.x + int(std::cos(a) * f.ax * d); f.pz[i] = f.z + int(std::sin(a) * f.az * d);
    }
    if (f.kind == SPIDER) {  // Nest auf der dem ersten Gang abgewandten Seite
        const float a = a0 + 3.14159f + (R() - 0.5f) * 0.6f;
        f.nx = f.x + int(std::cos(a) * f.ax * 0.42f); f.nz = f.z + int(std::sin(a) * f.az * 0.42f);
        f.pillars = std::min(f.pillars, 2);
    } else {  // ab 1.76 Teich (Radius 3-4,5) oder See (5,5-8), aus zwei Kreisen, irgendwo im Raum
        const bool lake = R() < 0.55f;
        f.pondR = lake ? 5.5f + R() * 2.5f : 3.f + R() * 1.5f;
        const int lobe = f.nl > 1 && R() < 0.4f ? 1 + int(R() * float(f.nl - 1) * 0.999f) : 0;
        const float a = R() * 6.2831853f, d = R() * 0.35f;
        f.pondX = f.lx[lobe] + std::cos(a) * f.lax[lobe] * d; f.pondZ = f.lz[lobe] + std::sin(a) * f.laz[lobe] * d;
        const float b = R() * 6.2831853f;
        f.pond2R = f.pondR * (0.55f + 0.3f * R());
        f.pond2X = f.pondX + std::cos(b) * f.pondR * 0.8f; f.pond2Z = f.pondZ + std::sin(b) * f.pondR * 0.8f;
        f.pondD = lake ? 3 : 2;
        // Säulen nicht ins Wasser
        for (int i = 0; i < f.pillars; ++i)
            if (std::hypot(f.px[i] - f.pondX, f.pz[i] - f.pondZ) < f.pondR + 2.f || std::hypot(f.px[i] - f.pond2X, f.pz[i] - f.pond2Z) < f.pond2R + 2.f) { f.px[i] = f.x + 100000; f.pz[i] = f.z; }
        f.nm = 5 + int(R() * 3.f) + (f.nl - 1) * 2;
        for (int i = 0; i < f.nm && i < MAX_MUSH; ++i) {
            const int L = i % f.nl;
            const float aa = R() * 6.2831853f, dd = 0.25f + 0.45f * R();
            f.mx[i] = int(f.lx[L] + std::cos(aa) * f.lax[L] * dd); f.mz[i] = int(f.lz[L] + std::sin(aa) * f.laz[L] * dd);
            f.mh[i] = 5 + int(R() * 3.f); f.mr[i] = R() < 0.6f ? 3 : 4;  // große Pilze wie in der Vorlage: Hut 7 bis 9 breit
        }
        f.nm = std::min(f.nm, MAX_MUSH);
    }
    return true;
}

// Ellipsen-Maß der Halle (< 1 innen), leicht unregelmäßig
inline float ellipse(const Feature& f, int x, int z) {  // ab 1.76 über alle Kuppeln (die kleinste zählt)
    const float wob = 0.10f * std::sin(float(x) * 0.31f + float(f.seed & 255)) + 0.08f * std::sin(float(z) * 0.27f + float((f.seed >> 8) & 255));
    float best = 1e9f;
    for (int i = 0; i < f.nl; ++i) {
        const float dx = (float(x) - f.lx[i]) / f.lax[i], dz = (float(z) - f.lz[i]) / f.laz[i];
        best = std::min(best, dx * dx + dz * dz);
    }
    return best - wob;
}
// ab 1.76 Teich oder See der Pilzhöhle (Maß < 1 innen): zwei Kreise, leicht gewellter Rand
inline float pondMetric(const Feature& f, float x, float z) {
    if (f.kind != MUSHROOM || f.pondR <= 0.f) return 9.f;
    const float w = 0.08f * std::sin(x * 0.9f + z * 0.4f + float(f.seed & 63));
    const float a = std::hypot(x - f.pondX, z - f.pondZ) / f.pondR, b = std::hypot(x - f.pond2X, z - f.pond2Z) / f.pond2R;
    return std::min(a, b) - w;
}
inline bool inWater(const Feature& f, int x, int z) { return pondMetric(f, x + 0.5f, z + 0.5f) < 1.f; }
// Tiefe des Wassers an dieser Stelle (am Rand flacher)
inline int waterDepth(const Feature& f, int x, int z) {
    const float m = pondMetric(f, x + 0.5f, z + 0.5f);
    return m < 0.6f ? f.pondD : (m < 0.85f ? std::min(2, f.pondD) : 1);
}
// Boden (erste freie Zelle) in der Halle: Stufen aus einem groben Muster, am Rand höher; das Nest und der Bach haben eigene Höhen
inline int floorAt(const Feature& f, int x, int z) {
    if (f.kind == SPIDER) {
        const int dx = std::abs(x - f.nx), dz = std::abs(z - f.nz);
        if (dx <= 3 && dz <= 3) return f.floorY + 2;  // Nest
        if (dx <= 4 && dz <= 4) return f.floorY + 1;  // Stufe ringsum
    }
    if (inWater(f, x, z)) return f.floorY;
    const uint32_t c = hash(f.seed, uint32_t(floorDiv(x, 5)), uint32_t(floorDiv(z, 5)), 0x7u);
    const float e = ellipse(f, x, z);
    int step = (c % 7u) < 2u ? 1 : 0;
    if (e > 0.55f) step += 1;
    if (e > 0.80f) step += 1;
    return f.floorY + step;
}
// Decke (erste feste Zelle darüber): gewölbt, zur Mitte am höchsten
inline int ceilAt(const Feature& f, int x, int z) {
    const float wob = 0.10f * std::sin(float(x) * 0.31f + float(f.seed & 255)) + 0.08f * std::sin(float(z) * 0.27f + float((f.seed >> 8) & 255));
    float h = 0.f;
    for (int i = 0; i < f.nl; ++i) {  // ab 1.76 jede Kuppel mit eigener Wölbung (kleinere Kuppeln niedriger)
        const float dx = (float(x) - f.lx[i]) / f.lax[i], dz = (float(z) - f.lz[i]) / f.laz[i];
        const float e = std::max(0.f, dx * dx + dz * dz - wob);
        const float sc = std::max(0.6f, std::min(1.f, f.lax[i] / float(f.ax)));
        h = std::max(h, float(f.hy - 4) * sc * std::sqrt(std::max(0.f, 1.f - e)));
    }
    const float rough = 1.2f * std::sin(float(x) * 0.7f + float(z) * 0.4f) + 0.8f * std::sin(float(z) * 0.9f - float(x) * 0.3f);
    return f.floorY + 4 + int(h + rough);
}
inline bool pillarAt(const Feature& f, int x, int z) {
    for (int i = 0; i < f.pillars; ++i) if ((x - f.px[i]) * (x - f.px[i]) + (z - f.pz[i]) * (z - f.pz[i]) <= 2) return true;
    return false;
}
// Liegt die Zelle in der Halle (frei)?
inline bool inHall(const Feature& f, int x, int y, int z) {
    if (ellipse(f, x, z) >= 1.f || pillarAt(f, x, z)) return false;
    return y >= floorAt(f, x, z) && y < ceilAt(f, x, z);
}
// Liegt die Zelle in einem der Gänge?
inline bool inTunnel(const Feature& f, int x, int y, int z, int* which = nullptr) {
    const float px = x + 0.5f, py = y + 0.5f, pz = z + 0.5f;
    for (int t = 0; t < f.nt; ++t) {
        const float r = f.tr[t], r2 = r * r;
        for (int p = 0; p + 1 < TUN_PTS; ++p) {
            const float lo = std::min(f.ty[t][p], f.ty[t][p + 1]) - r - 1.f, hi = std::max(f.ty[t][p], f.ty[t][p + 1]) + r + 1.f;
            if (py < lo || py > hi) continue;
            if (segDist2(px, py * 1.15f, pz, f.tx[t][p], f.ty[t][p] * 1.15f, f.tz[t][p], f.tx[t][p + 1], f.ty[t][p + 1] * 1.15f, f.tz[t][p + 1]) < r2) {
                if (which) *which = t;
                return true;
            }
        }
    }
    return false;
}
// Grobe Ausdehnung (für den Chunk-Test)
inline void bounds(const Feature& f, int& x0, int& z0, int& x1, int& z1) {
    x0 = f.x - f.ax - 2; x1 = f.x + f.ax + 2; z0 = f.z - f.az - 2; z1 = f.z + f.az + 2;
    for (int i = 1; i < f.nl; ++i) {  // ab 1.76 Kuppeln
        x0 = std::min(x0, int(std::floor(f.lx[i] - f.lax[i] * 1.2f - 2))); x1 = std::max(x1, int(std::ceil(f.lx[i] + f.lax[i] * 1.2f + 2)));
        z0 = std::min(z0, int(std::floor(f.lz[i] - f.laz[i] * 1.2f - 2))); z1 = std::max(z1, int(std::ceil(f.lz[i] + f.laz[i] * 1.2f + 2)));
    }
    for (int t = 0; t < f.nt; ++t)
        for (int p = 0; p < TUN_PTS; ++p) {
            x0 = std::min(x0, int(std::floor(f.tx[t][p] - f.tr[t] - 2))); x1 = std::max(x1, int(std::ceil(f.tx[t][p] + f.tr[t] + 2)));
            z0 = std::min(z0, int(std::floor(f.tz[t][p] - f.tr[t] - 2))); z1 = std::max(z1, int(std::ceil(f.tz[t][p] + f.tr[t] + 2)));
        }
}
// Höhlen, die den Bereich [x0, x1] x [z0, z1] berühren könnten (höchstens 9)
template <class Fn>
inline void forNear(int64_t seed, int x0, int z0, int x1, int z1, Fn fn) {
    const int r0x = floorDiv(x0 - 160, REGION), r1x = floorDiv(x1 + 160, REGION), r0z = floorDiv(z0 - 160, REGION), r1z = floorDiv(z1 + 160, REGION);  // ab 1.76 längere Gänge
    for (int rx = r0x; rx <= r1x; ++rx)
        for (int rz = r0z; rz <= r1z; ++rz) {
            Feature f;
            if (!feature(seed, rx, rz, f)) continue;
            int bx0, bz0, bx1, bz1;
            bounds(f, bx0, bz0, bx1, bz1);
            if (bx1 < x0 || bx0 > x1 || bz1 < z0 || bz0 > z1) continue;
            fn(f);
        }
}

}  // namespace cavefeat

// ---------- ab 1.76 Lavaseen ----------
// Tief unten: die Lava steht immer bis Höhe 6 und ist drei bis vier Blöcke tief (am Rand flacher), darüber eine flache Höhle mit
// einem Ufer aus Stein. Die Welt ist in Felder von 48 x 48 Blöcken geteilt; in gut der Hälfte liegt ein See, aus ein bis drei
// Rundungen, mal klein wie ein Tümpel, mal groß. Neben einer Pilzhöhle liegt nie ein Lavasee.
namespace lavafeat {
constexpr int CELL = 48, TOP = 6, MAX_LOBES = 3;
struct Lake {
    int x = 0, z = 0, depth = 3, air = 4, nl = 1;
    float lx[MAX_LOBES], lz[MAX_LOBES], lr[MAX_LOBES];
    uint32_t seed = 0;
};
inline bool lakeAt(int64_t seed, int cx, int cz, Lake& L) {
    using cavefeat::hash; using cavefeat::h01;
    const uint32_t s0 = uint32_t(seed) ^ uint32_t(uint64_t(seed) >> 32) * 0x27d4eb2fu;
    const uint32_t h = hash(s0, uint32_t(cx), uint32_t(cz), 0x1a7au);
    if (h % 100u >= 58u) return false;
    L = Lake();
    L.seed = h;
    uint32_t k = 1;
    auto R = [&]() { return h01(hash(h, k++, uint32_t(cx), uint32_t(cz))); };
    L.x = cx * CELL + 12 + int(R() * 24.f); L.z = cz * CELL + 12 + int(R() * 24.f);
    const float size = R();
    const float r0 = size < 0.35f ? 3.f + R() * 2.f : (size < 0.8f ? 5.f + R() * 3.f : 8.f + R() * 3.5f);  // Tümpel, mittel, groß
    L.depth = R() < 0.5f ? 3 : 4;
    L.air = 3 + int(R() * 3.f);
    L.nl = 1 + int(R() * 2.99f);
    L.lx[0] = float(L.x); L.lz[0] = float(L.z); L.lr[0] = r0;
    for (int i = 1; i < L.nl; ++i) {
        const float a = R() * 6.2831853f, d = r0 * (0.6f + 0.5f * R());
        L.lx[i] = float(L.x) + std::cos(a) * d; L.lz[i] = float(L.z) + std::sin(a) * d; L.lr[i] = r0 * (0.45f + 0.35f * R());
    }
    return true;
}
// Maß (< 1 in der Lava), leicht gewellt
inline float metric(const Lake& L, float x, float z) {
    float best = 1e9f;
    for (int i = 0; i < L.nl; ++i) best = std::min(best, std::hypot(x - L.lx[i], z - L.lz[i]) / L.lr[i]);
    return best - 0.07f * std::sin(x * 0.8f + float(L.seed & 63)) - 0.06f * std::sin(z * 0.7f + float((L.seed >> 6) & 63));
}
inline float extent(const Lake& L) {
    float e = 0.f;
    for (int i = 0; i < L.nl; ++i) e = std::max(e, std::hypot(L.lx[i] - L.x, L.lz[i] - L.z) + L.lr[i]);
    return e * 1.45f + 2.f;
}
template <class Fn>
inline void forNear(int64_t seed, int x0, int z0, int x1, int z1, Fn fn) {
    using cavefeat::floorDiv;
    for (int cx = floorDiv(x0 - 40, CELL); cx <= floorDiv(x1 + 40, CELL); ++cx)
        for (int cz = floorDiv(z0 - 40, CELL); cz <= floorDiv(z1 + 40, CELL); ++cz) {
            Lake L;
            if (!lakeAt(seed, cx, cz, L)) continue;
            const float e = extent(L);
            if (L.x + e < x0 || L.x - e > x1 || L.z + e < z0 || L.z - e > z1) continue;
            fn(L);
        }
}
}  // namespace lavafeat

