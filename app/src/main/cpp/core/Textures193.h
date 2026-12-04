#pragma once
// ab 1.93: Symbole der Glastreppen und Glasstufen (Glas und die 14 Buntglasfarben): die Glaskachel bzw. Buntglaskachel in der
// Form der Treppe (untere Hälfte ganz, obere Hälfte links) bzw. der Stufe (untere Hälfte), mit dem Glasrahmen auch an den
// Schnittkanten. 2 x 15 Kacheln ab TILE_GSHAPE_ICON0 (erst die Treppen, dann die Stufen; je Glas, dann die Farben 0..13).
#include <cstdint>
#include <vector>

namespace tex193 {
inline uint8_t* pxAt(std::vector<uint8_t>& px, int tile, int x, int y) {
    return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + size_t((tile % ATLAS_N) * TILE_PX + x)) * 4];
}
inline bool inShape(bool stairs, int x, int y) {
    if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX) return false;
    if (y >= TILE_PX / 2) return true;
    return stairs && x < TILE_PX / 2;
}
}  // namespace tex193

inline void makeAtlas193(std::vector<uint8_t>& px) {
    using namespace tex193;
    for (int kind = 0; kind < 2; ++kind) {
        const bool stairs = kind == 0;
        for (int c = -1; c < 14; ++c) {
            const int src = c < 0 ? int(TILE_GLASS) : TILE_DGLASS0 + c * 16 + 15;
            const int dst = TILE_GSHAPE_ICON0 + kind * 15 + c + 1;
            uint8_t frame[4];
            { const uint8_t* q = pxAt(px, src, 0, TILE_PX * 3 / 4); for (int k = 0; k < 4; ++k) frame[k] = q[k]; }
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    uint8_t* d = pxAt(px, dst, x, y);
                    if (!inShape(stairs, x, y)) { d[0] = d[1] = d[2] = d[3] = 0; continue; }
                    const bool edge = !inShape(stairs, x - 1, y) || !inShape(stairs, x + 1, y) || !inShape(stairs, x, y - 1) || !inShape(stairs, x, y + 1);
                    // Inneres aus der Kachel; an der Schnittkante (oben in der Mitte der Kachel) der Rahmen
                    const uint8_t* q = pxAt(px, src, x, y);
                    const uint8_t* s = edge ? frame : q;
                    for (int k = 0; k < 4; ++k) d[k] = s[k];
                }
        }
    }
}
