#pragma once
// ab 2.06: Symbol des Schleiermonds (Accessoire) und Schneefuchs (Fell aus dem Rubinfuchs umgefärbt); ab 2.09 Silberschlüssel
#include <cstdint>
#include <vector>

namespace tex206 {
struct Pal { char k; uint8_t r, g, b; };
// je Zeile 16 Zeichen, '.' = durchsichtig
// ab 2.09 Silberschlüssel (16 x 16, je Zeile 16 Zeichen, '.' = durchsichtig)
inline const char* const SILVER_KEY[16] = {
    "...OOOO.........",
    "..OHHLLO........",
    ".OHHLLLMO.......",
    "OHHLOOMMDO......",
    "OHLO..ODDO......",
    "OLLO..ODDO......",
    "OLLMOODDDO......",
    ".OMMDDDDOO......",
    "..ODDDDOLMO.....",
    "...OOOOODLMO....",
    "........ODLMO...",
    "........OMDLMO..",
    ".......OMDODLMO.",
    "........OOOMDLMO",
    ".........OMDODO.",
    "..........OO.O.."};
inline const Pal SILVER_KEY_PAL[] = {{'O', 0x2F, 0x31, 0x38}, {'D', 0x6F, 0x74, 0x80}, {'M', 0xA9, 0xB0, 0xBC}, {'L', 0xDD, 0xE2, 0xEA}, {'H', 0xF7, 0xF9, 0xFC}};
// Schleiermond: violette Mondsichel an derselben Kette wie der Herzschlag-Anhänger
inline const char* const VEIL[16] = {
    ".cb..........bc.",
    ".chb........bhc.",
    "..cbb......bbc..",
    "...ccbb..bbcc...",
    ".....cchhcc.....",
    "......OOOOO.....",
    ".....OLLLLMO....",
    "....OLHHLMMO....",
    "...OLHHLMOO.....",
    "...OHHLMO.......",
    "..OLHLLMO.......",
    "..OLHLLMO.....O.",
    "..OLLLMMO....OLO",
    "..OMLLMMMOOOOMDO",
    "...OMMMDDDDDDDO.",
    "....OOOOOOOOOO.."};
inline const Pal VEIL_PAL[] = {{'c', 0x59, 0x33, 0x27}, {'b', 0xB8, 0x81, 0x41}, {'h', 0xF1, 0xC1, 0x6D},
                                {'O', 0x31, 0x01, 0x42}, {'D', 0x6E, 0x16, 0xB8}, {'M', 0x8F, 0x3F, 0xE6}, {'L', 0xB6, 0x69, 0xFB}, {'H', 0xE8, 0xCC, 0xFF}};
template <size_t N>
inline void paint(std::vector<uint8_t>& px, int t, const char* const* G, const Pal (&P)[N]) {
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            uint8_t* d = &px[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + size_t((t % ATLAS_N) * TILE_PX + x)) * 4];
            d[0] = d[1] = d[2] = d[3] = 0;
            for (const Pal& p : P)
                if (p.k == G[y][x]) { d[0] = p.r; d[1] = p.g; d[2] = p.b; d[3] = 255; }
        }
}
}  // namespace tex206

// ab 2.07: Laubkacheln, aus denen die Kacheln ohne Löcher (TILE_SLEAF0..) entstehen
inline const int LEAF_TILES[7] = {TILE_LEAVES, TILE_RUBY_LEAVES, TILE_PALM_LEAVES, TILE_SPRUCE_LEAVES, TILE_AZURE_LEAVES, TILE_GOLD_LEAVES, TILE_RUST_LEAVES};
inline int solidLeafTile(int t) {
    for (int k = 0; k < 7; ++k) if (LEAF_TILES[k] == t) return TILE_SLEAF0 + k;
    return t;
}
inline void makeAtlas236(std::vector<uint8_t>& px) {  // ab 2.36 die Bodenbilder über 8 x 8 Blöcke (als Letztes)
    struct Img { const char* const* px; const uint8_t (*pal)[3]; int n; };
    static const Img V[4] = {{tex236::STONE, tex236::STONE_PAL, int(sizeof(tex236::STONE_PAL) / 3)}, {tex236::DIRT, tex236::DIRT_PAL, int(sizeof(tex236::DIRT_PAL) / 3)},
                             {tex236::SAND, tex236::SAND_PAL, int(sizeof(tex236::SAND_PAL) / 3)}, {tex236::GRASS, tex236::GRASS_PAL, int(sizeof(tex236::GRASS_PAL) / 3)}};
    auto lum = [](const uint8_t* q) { return 0.299f * q[0] + 0.587f * q[1] + 0.114f * q[2]; };
    for (int m = 0; m < GROUND_MATS; ++m) {
        const Img& I = V[m <= 3 ? m : m == GROUND_WET ? 1 : 3];
        uint8_t col[10][3];
        for (int c = 0; c < I.n; ++c) {
            const uint8_t* q = I.pal[c];
            if (m > 3) {  // farbiges Gras, nasse Erde: die Farbe, die dort der Bildpunkt gleicher Helligkeit des Grundbilds hat
                const int src = m == GROUND_WET ? TILE_DIRT : TILE_GRASS_TOP;
                int best = 0; float bd = 1e9f;
                for (int j = 0; j < 256; ++j) { const float e = std::fabs(lum(tex189::pxAt(px, src, j % 16, j / 16)) - lum(q)); if (e < bd) { bd = e; best = j; } }
                q = tex189::pxAt(px, GROUND_T[m], best % 16, best / 16);
            }
            for (int k = 0; k < 3; ++k) col[c][k] = q[k];
        }
        for (int y = 0; y < tex236::S; ++y)
            for (int x = 0; x < tex236::S; ++x) {
                const uint8_t* q = col[I.px[y][x] - '0'];
                uint8_t* d = tex189::pxAt(px, TILE_GROUND0 + m * 64 + (y / 16) * 8 + x / 16, x % 16, y % 16);
                d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
            }
    }
}
inline void makeAtlas206(std::vector<uint8_t>& px) {
    // ab 2.07 Laub ohne Löcher: die Löcher werden mit einem dunklen Ton derselben Blattfarbe gefüllt (wie Schatten zwischen den
    // Blättern), leicht gesprenkelt; die Blätter selbst bleiben, wie sie sind. So bleibt die Blattstruktur auf den Flächen sichtbar.
    for (int k = 0; k < 7; ++k) {
        const int src = LEAF_TILES[k], dst = TILE_SLEAF0 + k;
        float sum[3] = {0.f, 0.f, 0.f}; int n = 0;
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* o = tex189::pxAt(px, src, x, y);
                if (o[3] < 128) continue;
                for (int c = 0; c < 3; ++c) sum[c] += o[c];
                ++n;
            }
        for (int c = 0; c < 3; ++c) sum[c] /= float(std::max(1, n));
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* o = tex189::pxAt(px, src, x, y);
                uint8_t* q = tex189::pxAt(px, dst, x, y);
                if (o[3] >= 128) { q[0] = o[0]; q[1] = o[1]; q[2] = o[2]; q[3] = 255; continue; }
                // Nachbarn: Löcher am Blattrand etwas heller (weicher Übergang), tief im Loch dunkler
                int nb = 0;
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (!dx && !dy) continue;
                        const int xx = (x + dx + TILE_PX) % TILE_PX, yy = (y + dy + TILE_PX) % TILE_PX;
                        nb += tex189::pxAt(px, src, xx, yy)[3] >= 128;
                    }
                const uint32_t h = uint32_t(x * 73856093) ^ uint32_t(y * 19349663) ^ uint32_t(k * 83492791);
                const float f = 0.47f + 0.025f * float(nb) + 0.05f * (float(h % 7u) / 6.f - 0.5f);
                for (int c = 0; c < 3; ++c) q[c] = tex189::clamp8(sum[c] * f);
                q[3] = 255;
            }
    }
    for (int k = 0; k < 7; ++k)  // ab 2.33 dieselben Kacheln für das ferne Laub
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* o = tex189::pxAt(px, TILE_SLEAF0 + k, x, y);
                std::copy(o, o + 4, tex189::pxAt(px, LEAF_TILES[k] + LEAF_SOLID_OFF, x, y));
            }
    tex206::paint(px, TILE_SILVER_KEY, tex206::SILVER_KEY, tex206::SILVER_KEY_PAL);  // ab 2.09
    tex206::paint(px, TILE_ACC0 + 14 /* ACC_VEIL - 1 */, tex206::VEIL, tex206::VEIL_PAL);
    // Schneefuchs: das rote Fell wird weiß mit leicht blaugrauen Schatten, Rubinrosa (Ohren innen, Schwanzspitze) wird zartgrau,
    // die helle Brust wird reinweiß; Nase, Augen und dunkle Pfoten bleiben dunkel (Pfoten etwas grauer)
    for (int k = 0; k < 9; ++k)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* o = tex189::pxAt(px, TILE_FX_FACE + k, x, y);
                uint8_t* q = tex189::pxAt(px, TILE_SFX0 + k, x, y);
                for (int c = 0; c < 4; ++c) q[c] = o[c];
                if (o[3] <= 127) continue;
                const float l = tex189::lumOf(o);
                if (o[0] > o[1] + 30 && o[0] > o[2] + 20) {  // rotes Fell oder Rubinrosa
                    const float s = l >= 140.f ? 0.86f : std::min(1.f, 0.80f + 0.30f * (l / 120.f - 0.6f));
                    q[0] = tex189::clamp8(236.f * s); q[1] = tex189::clamp8(240.f * s); q[2] = tex189::clamp8(248.f * s);
                } else if (l >= 150.f) {  // helle Brust und Schnauze
                    q[0] = 248; q[1] = 250; q[2] = 252;
                } else if (l < 70.f && l > 25.f) {  // dunkle Pfoten: grau
                    q[0] = tex189::clamp8(l * 1.9f); q[1] = tex189::clamp8(l * 1.95f); q[2] = tex189::clamp8(l * 2.1f);
                }
            }
    makeAtlas236(px);
}
