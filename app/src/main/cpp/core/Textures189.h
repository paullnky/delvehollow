#pragma once
// ab 1.89 Rosthain: Rostholz, orange-braunes Laub und Gras, Wildgras, Fuchs in Fuchsfarben (aus den fertigen Kacheln umgefärbt);
// Kohle wieder schwarz (Symbol und Erzbrocken)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tex189 {
inline uint8_t* pxAt(std::vector<uint8_t>& px, int tile, int x, int y) {
    return &px[(size_t(tile / ATLAS_N * TILE_PX + y) * ATLAS_PX + size_t(tile % ATLAS_N * TILE_PX + x)) * 4];
}
inline float lumOf(const uint8_t* q) { return 0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]; }
inline uint8_t clamp8(float v) { return uint8_t(std::max(0.f, std::min(255.f, std::round(v)))); }
// Kachel src nach dst kopieren; Pixel, für die sel(q) gilt, bekommen die Grundfarbe base mit der Helligkeit des Vorbilds
// (relativ zur mittleren Helligkeit der ausgewählten Pixel). Durchsichtige Pixel bleiben durchsichtig.
template <class Sel>
inline void tint(std::vector<uint8_t>& px, int dst, int src, const float base[3], Sel sel, float contrast = 1.f) {
    float sum = 0.f; int n = 0;
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) { const uint8_t* q = pxAt(px, src, x, y); if (q[3] > 127 && sel(q)) { sum += lumOf(q); ++n; } }
    const float mean = n ? sum / float(n) : 128.f;
    std::vector<uint8_t> tmp(size_t(TILE_PX) * TILE_PX * 4);
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            const uint8_t* q = pxAt(px, src, x, y);
            uint8_t* o = &tmp[size_t(y * TILE_PX + x) * 4];
            o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; o[3] = q[3];
            if (q[3] <= 127 || !sel(q)) continue;
            const float k = 1.f + (lumOf(q) / std::max(1.f, mean) - 1.f) * contrast;
            for (int c = 0; c < 3; ++c) o[c] = clamp8(base[c] * k);
        }
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) { uint8_t* d = pxAt(px, dst, x, y); const uint8_t* o = &tmp[size_t(y * TILE_PX + x) * 4]; for (int c = 0; c < 4; ++c) d[c] = o[c]; }
}
inline bool anyPx(const uint8_t*) { return true; }
inline bool greenish(const uint8_t* q) { return q[1] > q[0] + 6 && q[1] > q[2] + 6; }
inline bool reddish(const uint8_t* q) { return q[0] > q[1] + 30 && q[0] > q[2] + 20 && lumOf(q) < 140.f; }  // helle Brust bleibt
}  // namespace tex189

inline void makeAtlas189(std::vector<uint8_t>& px) {
    using namespace tex189;
    // Rostholz: rotbraune Rinde, Jahresringe und Bretter in warmem Orange; Laub und Gras orange-braun
    static const float BARK[3] = {116, 62, 36}, RINGS[3] = {182, 104, 58}, PLANK[3] = {184, 102, 50};
    static const float LEAF[3] = {190, 92, 34}, GRASS_C[3] = {170, 94, 40}, SAP[3] = {204, 104, 38};
    tint(px, TILE_RUST_LOG_SIDE, TILE_WOOD_SIDE, BARK, anyPx);
    tint(px, TILE_RUST_LOG_TOP, TILE_WOOD_TOP, RINGS, anyPx);
    tint(px, TILE_RUST_PLANKS, TILE_PLANKS, PLANK, anyPx);
    tint(px, TILE_RUST_LEAVES, TILE_LEAVES, LEAF, anyPx, 1.15f);
    tint(px, TILE_RUST_SAPLING, TILE_SAPLING, SAP, greenish);
    tint(px, TILE_RUST_GRASS_TOP, TILE_GRASS_TOP, GRASS_C, anyPx);
    tint(px, TILE_RUST_GRASS_SIDE, TILE_GRASS_SIDE, GRASS_C, greenish);
    for (int k = 0; k < 12; ++k) tint(px, TILE_RUST_WG0 + k, TILE_WG0 + k, GRASS_C, greenish, 1.1f);
    // Fuchs in Fuchsfarben: das rote Fell des Rubinfuchses wird rotorange, Brust, Schwanzspitze und Pfoten bleiben
    static const float FOX[3] = {212, 108, 40};
    for (int k = 0; k < 9; ++k) tint(px, TILE_RFX0 + k, TILE_FX_FACE + k, FOX, reddish, 0.6f);
    // helles Rubinrosa (Schwanzspitze, Ohren innen, Rubinschimmer) wird cremeweiß wie beim Fuchs; zu helle Ränder bleiben im Orange
    for (int k = 0; k < 9; ++k)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* q = pxAt(px, TILE_RFX0 + k, x, y);
                const uint8_t* o = pxAt(px, TILE_FX_FACE + k, x, y);
                if (q[3] <= 127) continue;
                if (o[0] > o[1] + 30 && o[0] > o[2] + 20 && lumOf(o) >= 140.f) {  // rosa im Vorbild
                    const float l = std::min(1.1f, lumOf(o) / 170.f);
                    q[0] = clamp8(238 * l); q[1] = clamp8(228 * l); q[2] = clamp8(212 * l);
                } else if (q[1] > 150 && q[0] > 230 && q[2] < 120) {  // zu hell geratenes Orange (gelb): zurück ins Fell
                    q[0] = 222; q[1] = 118; q[2] = 44;
                }
            }
    // Schwefelkette: die Kette der Kreuzkette, statt des goldenen Kreuzes hängt der Schwefelkern (verkleinert) in der Mitte
    {
        const int src = TILE_ITEM0 + 88;
        int x0 = 99, y0 = 99, x1 = -1, y1 = -1;
        auto isCross = [&](const uint8_t* c) { return c[3] > 0 && (c[1] > 140 || c[0] > 160); };  // Gold (auch die dunklen Ränder)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* c = pxAt(px, src, x, y);
                uint8_t* d = pxAt(px, TILE_SULFUR_NECKLACE, x, y);
                const bool cr = y >= TILE_PX / 2 && isCross(c);  // das Kreuz hängt in der unteren Hälfte
                d[0] = c[0]; d[1] = c[1]; d[2] = c[2]; d[3] = cr ? 0 : c[3];
                if (cr) { x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); }
            }
        (void)x0; (void)x1; (void)y0; (void)y1;
        // Kern: Umriss der gefüllten Pixel des Schwefelkerns auf 7 Pixel Höhe verkleinern (nächster Nachbar, Seitenverhältnis bleibt)
        int kx0 = 99, ky0 = 99, kx1 = -1, ky1 = -1;
        for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) if (pxAt(px, TILE_SULFUR_CORE, x, y)[3] > 127) { kx0 = std::min(kx0, x); ky0 = std::min(ky0, y); kx1 = std::max(kx1, x); ky1 = std::max(ky1, y); }
        if (kx1 >= 0) {
            const int kh = ky1 - ky0 + 1, kw = kx1 - kx0 + 1;
            const int th = 7, tw = std::max(4, std::min(8, (int(std::lround(float(kw) * th / kh)) + 1) & ~1));  // gerade Breite: genau mittig
            // waagerecht genau unter der Mitte der Kette (Verschluss bei 6..9, Mitte 7,5), oben am Verschluss eingehängt
            const int ox = 8 - (tw + 1) / 2, oy = TILE_PX - th - 1 + 1;  // Zeilen 9..15
            for (int y = 0; y < th; ++y)
                for (int x = 0; x < tw; ++x) {
                    const int sx = kx0 + (x * kw + kw / 2) / tw, sy = ky0 + (y * kh + kh / 2) / th;
                    const uint8_t* q = pxAt(px, TILE_SULFUR_CORE, sx, sy);
                    if (q[3] <= 127) continue;
                    uint8_t* d = pxAt(px, TILE_SULFUR_NECKLACE, ox + x, oy + y);
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
                }
        }
    }
    // Kohle wieder schwarz: das Symbol fast schwarz mit leichtem Glanz, im Erz die Brocken (alles, was vom Stein abweicht)
    {
        const int ct = TILE_ITEM0 + 1;  // Kohle-Symbol
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* q = pxAt(px, ct, x, y);
                if (q[3] <= 127) continue;
                const float l = lumOf(q);
                const float v = 10.f + l * 0.36f;
                q[0] = clamp8(v); q[1] = clamp8(v); q[2] = clamp8(v * 1.06f);
            }
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* q = pxAt(px, TILE_COAL, x, y);
                const uint8_t* s = pxAt(px, TILE_STONE, x, y);
                if (std::abs(int(q[0]) - int(s[0])) + std::abs(int(q[1]) - int(s[1])) + std::abs(int(q[2]) - int(s[2])) < 12) continue;
                const float v = 8.f + lumOf(q) * 0.30f;
                q[0] = clamp8(v); q[1] = clamp8(v); q[2] = clamp8(v * 1.06f);
            }
    }
}
