#pragma once
// ab 1.90: Rostgrassamen (die Rubingrassamen umgefärbt), Walfett und Orca (nach den Vorlagen, OrcaTextures.h),
// Rostholz für Möbel, Tür und Floß (die Eichen-Kacheln in den Farben der Rostholzbretter, wie bei den anderen Holzarten)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "OrcaTextures.h"

namespace tex190 {
using tex189::pxAt;
using tex189::lumOf;
using tex189::clamp8;
inline void avgRgb(std::vector<uint8_t>& px, int tile, float out[3]) {
    double a[3] = {0, 0, 0}; int n = 0;
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) { const uint8_t* q = pxAt(px, tile, x, y); if (q[3] < 128) continue; for (int c = 0; c < 3; ++c) a[c] += q[c]; ++n; }
    for (int c = 0; c < 3; ++c) out[c] = float(a[c] / std::max(1, n));
}
// Eichenholz-Pixel (braun) in die Farbe der Rostholzbretter: Helligkeit relativ zum Eichenbrett, Farbton der Rostbretter.
// Graue Beschläge, Griffe, Polster, Segel und Durchsichtiges bleiben.
inline void oakToRust(std::vector<uint8_t>& px, int src, int dst) {
    float oak[3], rust[3];
    avgRgb(px, TILE_PLANKS, oak);
    avgRgb(px, TILE_RUST_PLANKS, rust);
    const float lo = 0.30f * oak[0] + 0.59f * oak[1] + 0.11f * oak[2];
    std::vector<uint8_t> tmp(size_t(TILE_PX) * TILE_PX * 4);
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            const uint8_t* q = pxAt(px, src, x, y);
            uint8_t* o = &tmp[size_t(y * TILE_PX + x) * 4];
            o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; o[3] = q[3];
            const bool wood = int(q[0]) - int(q[2]) >= 14 && q[0] < 236;  // braun: Holz; grau/weiß: Metall, Polster, Segel
            if (!wood || q[3] == 0) continue;
            const float l = lumOf(q) / std::max(1.f, lo);
            o[0] = clamp8(rust[0] * l); o[1] = clamp8(rust[1] * l); o[2] = clamp8(rust[2] * l);
        }
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) { uint8_t* d = pxAt(px, dst, x, y); const uint8_t* o = &tmp[size_t(y * TILE_PX + x) * 4]; for (int c = 0; c < 4; ++c) d[c] = o[c]; }
}
}  // namespace tex190

inline void makeAtlas190(std::vector<uint8_t>& px) {
    using namespace tex190;
    // Orca und Walfett aus den Vorlagen
    for (int k = 0; k < 22; ++k)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* q = &orcatex::TEX[k][size_t(y * 16 + x) * 4];
                uint8_t* d = pxAt(px, TILE_ORCA0 + k, x, y);
                for (int c = 0; c < 4; ++c) d[c] = q[c];
            }
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            const uint8_t* q = &orcatex::TEX[orcatex::FAT][size_t(y * 16 + x) * 4];
            uint8_t* d = pxAt(px, TILE_WHALE_FAT, x, y);
            for (int c = 0; c < 4; ++c) d[c] = q[c];
        }
    // ab 1.98: durchsichtige Einzelpixel mitten im Walfett (wirkten als schwarzer Punkt) mit dem Mittel der Nachbarn füllen
    for (int y = 1; y < TILE_PX - 1; ++y)
        for (int x = 1; x < TILE_PX - 1; ++x) {
            uint8_t* d = pxAt(px, TILE_WHALE_FAT, x, y);
            if (d[3] != 0) continue;
            int n = 0, s[3] = {0, 0, 0};
            const int NB[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const auto& o : NB) { const uint8_t* q = pxAt(px, TILE_WHALE_FAT, x + o[0], y + o[1]); if (q[3]) { ++n; for (int c = 0; c < 3; ++c) s[c] += q[c]; } }
            if (n < 4) continue;  // nur Löcher, die ringsum zugedeckt sind (der Rand bleibt)
            for (int c = 0; c < 3; ++c) d[c] = uint8_t(s[c] / n);
            d[3] = 255;
        }
    // ab 1.91 durchsichtige Kachel
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) { uint8_t* d = pxAt(px, TILE_CLEAR, x, y); d[0] = d[1] = d[2] = d[3] = 0; }
    // Rostgrassamen: die Rubingrassamen (Symbol 89 + 1) in Orange-Braun
    {
        const int src = TILE_ITEM0 + 90;
        const float base[3] = {196.f, 104.f, 44.f};
        tex189::tint(px, TILE_RUST_GRASS_SEED, src, base, [](const uint8_t* q) { return q[0] > q[2] + 20; }, 0.9f);
    }
    // Rostholz: Schubladen-Front, Möbelsymbole, Türseiten und -symbol, Floßsymbol aus den Eichen-Kacheln
    oakToRust(px, TILE_DRAWER0, TILE_RW_DRAWER);
    for (int k = 0; k < 6; ++k) oakToRust(px, TILE_FURN_ICON0 + k * 6, TILE_RW_FURN_ICON0 + k);
    const int* K = doorKinds();
    for (int i = 0; i < 10; ++i) oakToRust(px, K[i], TILE_RW_DOOR0 + i);
    oakToRust(px, TILE_DOOR_ICON_OAK, TILE_RW_DOOR_ICON);
    oakToRust(px, TILE_RAFT_ICON0, TILE_RW_RAFT_ICON);
}
