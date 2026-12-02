#pragma once
// Wolken an der obersten Baugrenze, die langsam über den Himmel ziehen.
// ab 1.67 wieder einfach: eine einzige Schicht aus flachen, eckigen Kästen (4 Blöcke hoch). Die Stufenwolken von 1.33 bis 1.66
// (bis zu drei Stufen übereinander) sind weg. Die Form kommt aus einem glatten Wert-Rauschen über einem Raster aus Zellen;
// benachbarte Wolkenzellen verschmelzen (innere Seitenflächen entfallen).
// Die Ecken liegen relativ zu einer Ursprungszelle (kleine Zahlen), die Lage in der Welt kommt als Verschiebung dazu.
#include "Atlas.h"
#include "Mesher.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace clouds {

constexpr float CELL = 8.f;          // Kantenlänge einer Wolkenzelle (Blöcke)
constexpr float THICK = 4.f;         // Dicke der Wolkenschicht
constexpr float BASE_Y = float(CY_OLD);  // Unterkante: bis 1.78 die oberste Baugrenze, ab 1.79 bleibt sie hier (gebaut wird bis 192)
constexpr float WIND = 0.9f;         // Blöcke pro Sekunde (nach +X)
constexpr int MARGIN = 4;            // so viele Zellen Vorrat: neu gebaut wird erst, wenn man so weit gezogen ist

inline float hash01(int x, int z, uint32_t seed) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f;
}
// glattes Wert-Rauschen (Raster s Zellen), 0..1
inline float smoothNoise(int i, int j, int s, uint32_t seed) {
    const int i0 = (i >= 0 ? i / s : (i - s + 1) / s), j0 = (j >= 0 ? j / s : (j - s + 1) / s);
    const float fx = float(i - i0 * s) / float(s), fz = float(j - j0 * s) / float(s);
    const float ux = fx * fx * (3.f - 2.f * fx), uz = fz * fz * (3.f - 2.f * fz);
    const float a = hash01(i0, j0, seed), b = hash01(i0 + 1, j0, seed), c = hash01(i0, j0 + 1, seed), d = hash01(i0 + 1, j0 + 1, seed);
    return (a * (1 - ux) + b * ux) * (1 - uz) + (c * (1 - ux) + d * ux) * uz;
}
// Ist die Zelle (i, j) Wolke?
inline bool cloudAt(int i, int j, uint32_t seed) {
    const float d = 0.62f * smoothNoise(i, j, 5, seed) + 0.28f * smoothNoise(i, j, 2, seed ^ 0x9E37u) + 0.10f * hash01(i, j, seed ^ 0x51u);
    return d > 0.60f;
}

// Baut die Wolken im Umkreis von R Zellen um die Zelle (ci, cj). Ecken relativ zur Ecke der Zelle (ci, cj) (x, z) bzw. zur
// Unterkante (y = BASE_Y); die Weltlage ist (ci * CELL + Wind, BASE_Y, cj * CELL).
inline void build(int ci, int cj, int R, uint32_t seed, std::vector<Vertex>& V) {
    V.clear();
    const float inv = 1.f / ATLAS_N;
    const float u = (float(TILE_CLOUD % ATLAS_N) + 0.5f) * inv, v = (float(TILE_CLOUD / ATLAS_N) + 0.5f) * inv;
    auto quad = [&](const float (&q)[4][3], float sh) {
        Vertex c[4];
        for (int k = 0; k < 4; ++k) { c[k] = Vertex{q[k][0], q[k][1], q[k][2], u, v, sh, 0.f}; c[k].sky = 1.f; }
        V.insert(V.end(), {c[0], c[1], c[2], c[0], c[2], c[3]});
    };
    const int N = 2 * R + 1;
    std::vector<uint8_t> st(size_t(N + 2) * (N + 2));
    auto at = [&](int a, int b) -> bool { return st[size_t(a + 1) * (N + 2) + (b + 1)] != 0; };
    for (int a = -1; a <= N; ++a)
        for (int b = -1; b <= N; ++b) st[size_t(a + 1) * (N + 2) + (b + 1)] = cloudAt(ci - R + a, cj - R + b, seed) ? 1 : 0;
    const float y0 = 0.f, y1 = THICK;
    for (int a = 0; a < N; ++a)
        for (int b = 0; b < N; ++b) {
            if (!at(a, b)) continue;
            const int da = a - R, db = b - R;
            if (da * da + db * db > R * R) continue;  // runder Ausschnitt
            const float x0 = float(da) * CELL, x1 = x0 + CELL, z0 = float(db) * CELL, z1 = z0 + CELL;
            quad({{x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}}, 1.0f);   // Oberseite
            quad({{x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}}, 0.72f);  // Unterseite
            if (!at(a + 1, b)) quad({{x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1}}, 0.86f);
            if (!at(a - 1, b)) quad({{x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, {x0, y0, z0}}, 0.86f);
            if (!at(a, b + 1)) quad({{x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, {x0, y0, z1}}, 0.80f);
            if (!at(a, b - 1)) quad({{x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, {x1, y0, z0}}, 0.80f);
        }
}

}  // namespace clouds
