#pragma once
// Stumpfhollow (Versuch, nur mit gradle -PdvhOkta=1 bzw. dvhOkta=1 in gradle.properties; eigene App neben dem Spiel):
// Blöcke werden nicht als Würfel gezeichnet, sondern als abgestumpfte Oktaeder. Diese Körper füllen den Raum lückenlos,
// wenn zwischen den Blöcken weitere sitzen: je einer um jede Würfelecke.
//   Zelle A = die Zelle eines Blocks, Mittelpunkt in der Würfelmitte.
//   Zelle B = Füllzelle um eine Würfelecke (ganzzahliger Punkt). Sie gilt als voll, wenn alle acht Würfel um die Ecke
//             solche Blöcke sind; sie ist kein eigener Block (nicht abbaubar, nicht setzbar), nur gezeichnet.
// Der Körper um seinen Mittelpunkt: alle Punkte mit |x|, |y|, |z| <= 1/2 und |x| + |y| + |z| <= 3/4. Er hat 14 Flächen:
// 6 Quadrate (zu den Achsen-Nachbarn derselben Sorte, Reihenfolge wie im Mesher: +X -X +Y -Y +Z -Z) und 8 Sechsecke (zu den
// acht Nachbarn der anderen Sorte). Jede A-Zelle liegt ganz in ihrem Würfel: Was gezeichnet wird, ist nie größer als das,
// womit das Spiel rechnet (Kollision, Licht, Wasser bleiben beim Würfel).
// Diese Datei enthält nur die Geometrie (Tabellen, Strahltest); gezeichnet wird in Mesher.h (buildMesh, okta).
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace okta {

// Ecke h einer Würfelzelle bzw. Richtung eines Sechsecks: Bit 0 = +x, Bit 1 = +y, Bit 2 = +z
inline int cornerBit(int h, int axis) { return (h >> axis) & 1; }

struct Tables {
    float sq[6][4][3];     // Quadrat f: 4 Ecken in Würfelkoordinaten (0..1), von außen gesehen gegen den Uhrzeigersinn
    float hx[8][6][3];     // Sechseck h: 6 Ecken, ebenso
    // Für die Verdunklung in den Fugen: An jeder Ecke des Körpers treffen sich vier Zellen (zwei A, zwei B). Für jede Ecke einer
    // Fläche die beiden Zellen, die weder die eigene noch die vor der Fläche sind:
    uint8_t sqB[6][4][2];  // Quadrat: zwei B-Zellen (Würfelecken h)
    uint8_t hxA[8][6];     // Sechseck: A-Nachbar über diese Würfelfläche (0..5) ...
    uint8_t hxB[8][6];     // ... und die B-Zelle an dieser Würfelecke
    float edge[36][2][3];  // die 36 Kanten des Körpers (für den Rahmen um den angewählten Block), Würfelkoordinaten

    Tables() {
        for (int f = 0; f < 6; ++f) {
            const int a = f / 2, s = (f % 2 == 0) ? 1 : -1;
            int b = (a + 1) % 3, c = (a + 2) % 3;   // e_b x e_c = e_a
            if (s < 0) std::swap(b, c);
            const int ax[4] = {b, c, b, c};
            const int sg[4] = {1, 1, -1, -1};
            for (int k = 0; k < 4; ++k) {
                float p[3] = {0.5f, 0.5f, 0.5f};
                p[a] += 0.5f * float(s);
                p[ax[k]] += 0.25f * float(sg[k]);
                for (int i = 0; i < 3; ++i) sq[f][k][i] = p[i];
                const int other = ax[k] == b ? c : b;   // Achse, auf der die Ecke in der Mitte liegt
                for (int q = 0; q < 2; ++q) {
                    int sign[3];
                    sign[a] = s; sign[ax[k]] = sg[k]; sign[other] = q ? 1 : -1;
                    sqB[f][k][q] = uint8_t((sign[0] > 0 ? 1 : 0) | (sign[1] > 0 ? 2 : 0) | (sign[2] > 0 ? 4 : 0));
                }
            }
        }
        for (int h = 0; h < 8; ++h) {
            const float sg[3] = {cornerBit(h, 0) ? 1.f : -1.f, cornerBit(h, 1) ? 1.f : -1.f, cornerBit(h, 2) ? 1.f : -1.f};
            // um (+,+,+) gegen den Uhrzeigersinn: (1/2,1/4,0) (1/4,1/2,0) (0,1/2,1/4) (0,1/4,1/2) (1/4,0,1/2) (1/2,0,1/4)
            static const float B[6][3] = {{0.5f, 0.25f, 0.f}, {0.25f, 0.5f, 0.f}, {0.f, 0.5f, 0.25f}, {0.f, 0.25f, 0.5f}, {0.25f, 0.f, 0.5f}, {0.5f, 0.f, 0.25f}};
            const bool flip = sg[0] * sg[1] * sg[2] < 0.f;   // eine Spiegelung dreht den Umlaufsinn um
            for (int k = 0; k < 6; ++k) {
                const int src = flip ? 5 - k : k;
                int iHalf = 0, iZero = 0;
                for (int i = 0; i < 3; ++i) {
                    hx[h][k][i] = 0.5f + sg[i] * B[src][i];
                    if (B[src][i] == 0.5f) iHalf = i;
                    if (B[src][i] == 0.f) iZero = i;
                }
                hxA[h][k] = uint8_t(2 * iHalf + (sg[iHalf] > 0.f ? 0 : 1));
                hxB[h][k] = uint8_t(h ^ (1 << iZero));   // dieselbe Ecke, auf der Null-Achse gespiegelt
            }
        }
        // Kanten: alle Flächenkanten, jede nur einmal (zwei Flächen teilen sich eine Kante)
        int n = 0;
        auto add = [&](const float* p, const float* q) {
            for (int e = 0; e < n; ++e) {
                bool same = true, swapped = true;
                for (int i = 0; i < 3; ++i) {
                    same = same && std::fabs(edge[e][0][i] - p[i]) < 1e-4f && std::fabs(edge[e][1][i] - q[i]) < 1e-4f;
                    swapped = swapped && std::fabs(edge[e][0][i] - q[i]) < 1e-4f && std::fabs(edge[e][1][i] - p[i]) < 1e-4f;
                }
                if (same || swapped) return;
            }
            if (n >= 36) return;
            for (int i = 0; i < 3; ++i) { edge[n][0][i] = p[i]; edge[n][1][i] = q[i]; }
            ++n;
        };
        for (int f = 0; f < 6; ++f) for (int k = 0; k < 4; ++k) add(sq[f][k], sq[f][(k + 1) % 4]);
        for (int h = 0; h < 8; ++h) for (int k = 0; k < 6; ++k) add(hx[h][k], hx[h][(k + 1) % 6]);
    }
};
inline const Tables& tables() { static const Tables T; return T; }

// Trifft der Strahl o + t * d im Abschnitt [t0, t1] (der Weg durch den Würfel mit der Ecke cx, cy, cz) den Körper dieser Zelle?
// Die Würfelgrenzen stecken schon in [t0, t1]; hier fehlen nur die acht schrägen Flächen. tHit = Eintritt.
inline bool rayHitsCell(float ox, float oy, float oz, float dx, float dy, float dz, int cx, int cy, int cz, float t0, float t1, float& tHit) {
    const float px = ox - (float(cx) + 0.5f), py = oy - (float(cy) + 0.5f), pz = oz - (float(cz) + 0.5f);
    float lo = t0, hi = t1;
    for (int h = 0; h < 8; ++h) {
        const float sx = (h & 1) ? 1.f : -1.f, sy = (h & 2) ? 1.f : -1.f, sz = (h & 4) ? 1.f : -1.f;
        const float a = sx * px + sy * py + sz * pz - 0.75f, b = sx * dx + sy * dy + sz * dz;   // a + b t <= 0
        if (std::fabs(b) < 1e-9f) { if (a > 0.f) return false; continue; }
        const float tt = -a / b;
        if (b > 0.f) hi = std::min(hi, tt); else lo = std::max(lo, tt);
        if (lo > hi) return false;
    }
    tHit = lo;
    return true;
}

}  // namespace okta
