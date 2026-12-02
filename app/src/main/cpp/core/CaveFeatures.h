#pragma once
// ab 1.75: besondere Höhlen (Spinnenhöhle, Pilzhöhle). Die Welt ist in Gebiete von 10 x 10 Chunks (160 x 160 Blöcke) geteilt; in
// etwa jedem achten liegt eine Spinnenhöhle, in etwa jedem achten eine Pilzhöhle (nie beide). Alles folgt fest aus Seed und
// Gebiet: eine große Halle (Ellipse mit gewölbter Decke, Stufen im Boden, ein paar Steinsäulen), dazu drei Gänge, die bis zu
// 80 Blöcke weit nach außen führen und so an die übrigen Höhlen anschließen (nicht bis zur Oberfläche; die Hallen liegen tief).
// Spinnenhöhle: erhöhtes Nest (die Königin wohnt dort), Spinnweben, Eiersäcke. Pilzhöhle: violettes Gras mit hohem Gras,
// Leuchtpilze, Großpilze, Ranken an der Decke und immer ein Gewässer (ein kurzer Bach mit kleinem See).
// Jeder Chunk wertet alle Höhlen in der Nähe selbst aus (gleiches Ergebnis an den Chunk-Grenzen).
#include <cmath>
#include <cstdint>

namespace cavefeat {

enum Kind : int { NONE = 0, SPIDER = 1, MUSHROOM = 2 };
constexpr int REGION = 160;  // Blöcke
constexpr int MAX_TUN = 3, TUN_PTS = 8, MAX_MUSH = 8;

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
    float wx[3], wz[3];            // Pilzhöhle: Bachlauf (drei Punkte), der letzte ist der See
    int nm = 0, mx[MAX_MUSH], mz[MAX_MUSH], mh[MAX_MUSH], mr[MAX_MUSH];  // Großpilze: Lage, Stielhöhe, Hutradius
    int pillars = 0, px[4], pz[4];
};

inline uint32_t hash(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    uint32_t h = a * 0x8da6b343u ^ b * 0xd8163841u ^ c * 0xcb1ab31fu ^ d * 0x9E3779B1u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h;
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
    if (roll < 12u) f.kind = SPIDER;          // etwa jedes achte Gebiet
    else if (roll < 24u) f.kind = MUSHROOM;
    else return false;
    f.rx = rx; f.rz = rz; f.seed = h;
    uint32_t k = 1;
    auto R = [&]() { return h01(hash(h, k++, uint32_t(rx), uint32_t(rz))); };
    f.x = rx * REGION + 44 + int(R() * 72.f);
    f.z = rz * REGION + 44 + int(R() * 72.f);
    // ab 1.75 tief unten (Boden 14-19, Decke höchstens etwa 34): man stößt nicht gleich beim Betreten einer Höhle darauf
    f.floorY = 14 + int(R() * 6.f);
    if (f.kind == MUSHROOM) { f.ax = 17 + int(R() * 4.f); f.az = 15 + int(R() * 4.f); f.hy = 14; }  // ordentlich groß, etwa 34-42 x 30-38
    else { f.ax = 13 + int(R() * 3.f); f.az = 12 + int(R() * 3.f); f.hy = 11; }
    // Gänge nach außen
    f.nt = MAX_TUN;
    const float a0 = R() * 6.2831853f;
    for (int t = 0; t < MAX_TUN; ++t) {
        float a = a0 + 2.094f * float(t) + (R() - 0.5f) * 0.8f;
        float x = float(f.x) + std::cos(a) * float(f.ax) * 0.7f, z = float(f.z) + std::sin(a) * float(f.az) * 0.7f, y = float(f.floorY) + 1.5f;
        f.tr[t] = 1.9f + R() * 0.5f;
        for (int p = 0; p < TUN_PTS; ++p) {
            f.tx[t][p] = x; f.ty[t][p] = y; f.tz[t][p] = z;
            a += (R() - 0.5f) * 0.7f;
            x += std::cos(a) * 11.f; z += std::sin(a) * 11.f;
            // die Gänge steigen langsam an (bis etwa 45, wo die übrigen Höhlen liegen), führen aber nicht bis zur Oberfläche
            y = std::max(12.f, std::min(45.f, y + (R() - 0.25f) * 5.f));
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
    } else {  // Bach quer durch die Halle, endet in einem kleinen See
        const float a = R() * 6.2831853f;
        f.wx[0] = f.x + std::cos(a) * f.ax * 0.95f; f.wz[0] = f.z + std::sin(a) * f.az * 0.95f;
        f.wx[1] = f.x + (R() - 0.5f) * 6.f; f.wz[1] = f.z + (R() - 0.5f) * 6.f;
        f.wx[2] = f.x - std::cos(a + (R() - 0.5f) * 0.9f) * f.ax * 0.5f; f.wz[2] = f.z - std::sin(a + (R() - 0.5f) * 0.9f) * f.az * 0.5f;
        f.nm = 5 + int(R() * 3.f);
        for (int i = 0; i < f.nm; ++i) {
            const float aa = R() * 6.2831853f, d = 0.25f + 0.45f * R();
            f.mx[i] = f.x + int(std::cos(aa) * f.ax * d); f.mz[i] = f.z + int(std::sin(aa) * f.az * d);
            f.mh[i] = 5 + int(R() * 3.f); f.mr[i] = R() < 0.6f ? 3 : 4;  // große Pilze wie in der Vorlage: Hut 7 bis 9 breit
        }
    }
    return true;
}

// Ellipsen-Maß der Halle (< 1 innen), leicht unregelmäßig
inline float ellipse(const Feature& f, int x, int z) {
    const float dx = float(x - f.x) / float(f.ax), dz = float(z - f.z) / float(f.az);
    const float wob = 0.10f * std::sin(float(x) * 0.31f + float(f.seed & 255)) + 0.08f * std::sin(float(z) * 0.27f + float((f.seed >> 8) & 255));
    return dx * dx + dz * dz - wob;
}
inline float waterDist(const Feature& f, float x, float z) {  // Abstand zum Bach (2D)
    float best = 1e9f;
    for (int i = 0; i < 2; ++i) {
        const float d2 = segDist2(x, 0.f, z, f.wx[i], 0.f, f.wz[i], f.wx[i + 1], 0.f, f.wz[i + 1]);
        best = std::min(best, std::sqrt(d2));
    }
    return best;
}
inline bool inWater(const Feature& f, int x, int z) {
    if (f.kind != MUSHROOM) return false;
    const float d = waterDist(f, x + 0.5f, z + 0.5f);
    const float lake = std::hypot(x + 0.5f - f.wx[2], z + 0.5f - f.wz[2]);
    return d < 1.6f || lake < 3.4f;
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
    const float e = std::max(0.f, ellipse(f, x, z));
    const float dome = std::sqrt(std::max(0.f, 1.f - e));
    const float rough = 1.2f * std::sin(float(x) * 0.7f + float(z) * 0.4f) + 0.8f * std::sin(float(z) * 0.9f - float(x) * 0.3f);
    return f.floorY + 4 + int(float(f.hy - 4) * dome + rough);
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
    for (int t = 0; t < f.nt; ++t)
        for (int p = 0; p < TUN_PTS; ++p) {
            x0 = std::min(x0, int(std::floor(f.tx[t][p] - f.tr[t] - 2))); x1 = std::max(x1, int(std::ceil(f.tx[t][p] + f.tr[t] + 2)));
            z0 = std::min(z0, int(std::floor(f.tz[t][p] - f.tr[t] - 2))); z1 = std::max(z1, int(std::ceil(f.tz[t][p] + f.tr[t] + 2)));
        }
}
// Höhlen, die den Bereich [x0, x1] x [z0, z1] berühren könnten (höchstens 9)
template <class Fn>
inline void forNear(int64_t seed, int x0, int z0, int x1, int z1, Fn fn) {
    const int r0x = floorDiv(x0 - 110, REGION), r1x = floorDiv(x1 + 110, REGION), r0z = floorDiv(z0 - 110, REGION), r1z = floorDiv(z1 + 110, REGION);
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
