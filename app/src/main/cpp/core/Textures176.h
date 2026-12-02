#pragma once
// ab 1.76: Kacheln des Zerkleinerers (nach der Vorlage: Vorderseite mit Zähnen, Auswurfschale und rotem Knopf, rechts Platte und
// Lüftung, hinten ein kleines Lüftungsgitter, links eine verschraubte Platte, oben der Trichter, unten dunkler Boden) und das
// Buntglas (genau die Glaskacheln, eingefärbt). Wird von makeAtlas als Letztes aufgerufen (nach makeAtlasCave175).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

inline void makeAtlas176(std::vector<uint8_t>& px) {
    auto P = [&](int tile, int x, int y) { return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4]; };
    auto put = [&](int tile, int x, int y, int r, int g, int b, int a = 255) {
        if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX) return;
        uint8_t* d = P(tile, x, y);
        d[0] = uint8_t(std::max(0, std::min(255, r))); d[1] = uint8_t(std::max(0, std::min(255, g)));
        d[2] = uint8_t(std::max(0, std::min(255, b))); d[3] = uint8_t(std::max(0, std::min(255, a)));
    };
    auto hsh = [](int x, int y, uint32_t s) { uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ s * 83492791u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; };

    // ----- Zerkleinerer: 16 x 16 Pixel je Seite, Zeichen -> Farbe -----
    // K dunkle Ecke, O äußere Rahmenlinie, F heller Rahmen, P Platte, Q helle Platte, d Fassung, D Vertiefung, L Schlitz (fast schwarz),
    // T Zahn hell, t Zahn dunkel, r Knopffassung, R roter Knopf, S Sand, G Kies, b Schraube, k Bodenplatte, h Bodenleiste
    struct Pal { char c; int r, g, b, n; };
    static const Pal PAL[] = {
        {'K', 62, 62, 64, 3}, {'O', 104, 104, 107, 4}, {'F', 168, 168, 170, 7}, {'P', 142, 142, 145, 4}, {'Q', 156, 156, 159, 4},
        {'d', 88, 88, 92, 3}, {'D', 52, 52, 55, 2}, {'L', 26, 26, 28, 1}, {'T', 158, 161, 170, 3}, {'t', 118, 121, 130, 3},
        {'r', 78, 78, 82, 2}, {'R', 172, 34, 30, 0}, {'S', 222, 200, 146, 6}, {'G', 132, 132, 134, 8}, {'b', 70, 70, 74, 2},
        {'k', 60, 60, 63, 3}, {'h', 84, 84, 88, 3}, {'m', 112, 112, 116, 3}, {'s', 46, 46, 49, 2}, {'g', 96, 96, 100, 3},
    };
    static const char* FRONT[16] = {
        "KKOOOOOOOOOOOOKK",
        "KKFFFFFFFFFFFFKK",
        "OFddddddddddddFO",
        "OFdTTTTTTTTTTdFO",
        "OFdLtTLtTLtTLdFO",
        "OFdLLtLLtLLtLdFO",
        "OFdTLLTLLTLLTdFO",
        "OFdTtLTtLTtLTdFO",
        "OFddddddddddddFO",
        "OFPPPPPPPPPPrrFO",
        "OFPPddddddPPrRFO",
        "OFPPdLLLLdPPrrFO",
        "OFPPdGSGSdPPPPFO",
        "OFPPddddddPPPPFO",
        "KKFFFFFFFFFFFFKK",
        "KKOOOOOOOOOOOOKK",
    };
    static const char* RIGHT[16] = {  // Platte mit vier Schrauben, darunter die Lüftung
        "KKOOOOOOOOOOOOKK",
        "KKFFFFFFFFFFFFKK",
        "OFPPPPPPPPPPPPFO",
        "OFPddddddddddPFO",
        "OFPdbQQQQQQbdPFO",
        "OFPdQQQQQQQQdPFO",
        "OFPdbQQQQQQbdPFO",
        "OFPddddddddddPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPddddddddPPFO",
        "OFPPdLLLLLLdPPFO",
        "OFPPdddddddPPPFO",
        "OFPPdLLLLLLdPPFO",
        "OFPPddddddddPPFO",
        "KKFFFFFFFFFFFFKK",
        "KKOOOOOOOOOOOOKK",
    };
    static const char* BACK[16] = {  // schlichte Platte mit einem kleinen Lüftungsgitter
        "KKOOOOOOOOOOOOKK",
        "KKFFFFFFFFFFFFKK",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPdddddPPPFO",
        "OFPPPPdLgLdPPPFO",
        "OFPPPPdLgLdPPPFO",
        "OFPPPPdddddPPPFO",
        "KKFFFFFFFFFFFFKK",
        "KKOOOOOOOOOOOOKK",
    };
    static const char* LEFT[16] = {  // verschraubte Platte mit Lagerbolzen in der Mitte
        "KKOOOOOOOOOOOOKK",
        "KKFFFFFFFFFFFFKK",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPmmmmmmmmPPFO",
        "OFPPmbmmmmbmPPFO",
        "OFPPmmssssmmPPFO",
        "OFPPmmsQQsmmPPFO",
        "OFPPmmsQQsmmPPFO",
        "OFPPmmssssmmPPFO",
        "OFPPmbmmmmbmPPFO",
        "OFPPmmmmmmmmPPFO",
        "OFPPPPPPPPPPPPFO",
        "OFPPPPPPPPPPPPFO",
        "KKFFFFFFFFFFFFKK",
        "KKOOOOOOOOOOOOKK",
    };
    static const char* TOP[16] = {  // Trichter: schräge Wände bis zum Schlund in der Mitte
        "KKOOOOOOOOOOOOKK",
        "KKFFFFFFFFFFFFKK",
        "OFddddddddddddFO",
        "OFdsssssssssDdFO",
        "OFdgsssssssDgdFO",
        "OFdggsssssDggdFO",
        "OFdgggLLLLgggdFO",
        "OFdgggLLLLgggdFO",
        "OFdgggLLLLgggdFO",
        "OFdgggLLLLgggdFO",
        "OFdggDDDDDDggdFO",
        "OFdgDDDDDDDDgdFO",
        "OFdDDDDDDDDDDdFO",
        "OFddddddddddddFO",
        "KKFFFFFFFFFFFFKK",
        "KKOOOOOOOOOOOOKK",
    };
    static const char* BOTTOM[16] = {  // dunkler Boden mit Füßen in den Ecken und Leisten
        "kkkkkkkkkkkkkkkk",
        "kmmmkhhhhhhkmmmk",
        "kmsmkkkkkkkkmsmk",
        "kmmmkkkkkkkkmmmk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "khkkkkkkkkkkkkhk",
        "kmmmkkkkkkkkmmmk",
        "kmsmkkkkkkkkmsmk",
        "kmmmkhhhhhhkmmmk",
        "kkkkkkkkkkkkkkkk",
    };
    auto paint = [&](int tile, const char* const* rows, uint32_t seed, bool lit) {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                const char ch = rows[y][x];
                const Pal* p = &PAL[0];
                for (const Pal& q : PAL) if (q.c == ch) { p = &q; break; }
                const int n = p->n ? int(hsh(x, y, seed) % uint32_t(2 * p->n + 1)) - p->n : 0;
                int r = p->r + n, g = p->g + n, b = p->b + n;
                if (ch == 'F' && (x == 1 || y == 1)) { r += 8; g += 8; b += 8; }          // Licht von oben links
                if (ch == 'F' && (x == 14 || y == 14)) { r -= 14; g -= 14; b -= 14; }    // Schatten unten rechts
                if (ch == 'R' && lit) { r = 255; g = 70; b = 56; }                       // in Betrieb leuchtet der Knopf
                if (ch == 'R' && !lit) { r = 150; g = 30; b = 26; }
                put(tile, x, y, r, g, b);
            }
        if (lit) {  // Schein um den Knopf (12..13, 9..11)
            for (int y = 8; y <= 12; ++y)
                for (int x = 11; x <= 14; ++x) {
                    if (rows[y][x] == 'R') continue;
                    uint8_t* d = P(tile, x, y);
                    put(tile, x, y, d[0] + 34, d[1] + 8, d[2] + 6);
                }
        }
    };
    paint(TILE_CRUSH_FRONT, FRONT, 761u, false);
    paint(TILE_CRUSH_LIT, FRONT, 761u, true);
    paint(TILE_CRUSH_RIGHT, RIGHT, 762u, false);
    paint(TILE_CRUSH_BACK, BACK, 763u, false);
    paint(TILE_CRUSH_LEFT, LEFT, 764u, false);
    paint(TILE_CRUSH_TOP, TOP, 765u, false);
    paint(TILE_CRUSH_BOTTOM, BOTTOM, 766u, false);

    // ----- ab 1.77 Spinnen nach der Vorlage: dunkles Violett mit hellerer Körnung, oben ein helles Kreuz, magentafarbene Augen,
    // Beine mit hellen Ringen, helle Kieferklauen. Die Königin etwas satter und mit größerem Kreuz. -----
    for (int qn = 0; qn < 2; ++qn) {
        const int tb = qn ? TILE_QUEEN_BODY : TILE_SPIDER_BODY, th = qn ? TILE_QUEEN_HEAD : TILE_SPIDER_HEAD;
        const int tl = qn ? TILE_QUEEN_LEG : TILE_SPIDER_LEG, tt = qn ? TILE_QUEEN_TOP : TILE_SPIDER_TOP;
        const int R0 = qn ? 80 : 74, G0 = qn ? 34 : 36, B0 = qn ? 88 : 84;  // Grundton (dunkles Violett wie in der Vorlage)
        auto base = [&](int t, int x, int y, uint32_t sd, float k) {
            const uint32_t hv = hsh(x, y, sd);
            const int n = int(hv % 17u) - 8, blk = ((hv >> 8) % 5u) == 0u ? 14 : 0;  // Körnung, ab und zu ein hellerer Fleck
            put(t, x, y, int((R0 + n + blk) * k), int((G0 + n / 2 + blk / 2) * k), int((B0 + n + blk) * k));
        };
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 16; ++x) {
                base(tb, x, y, 771u + qn, (y < 2 ? 1.08f : (y > 13 ? 0.82f : 1.f)));
                base(tt, x, y, 773u + qn, 1.06f);
                base(th, x, y, 775u + qn, 0.92f);
                // Beine: vier Ringe (hell, dunkel), damit sie wie in der Vorlage gegliedert wirken
                const bool ring = (y % 4) == 0;
                base(tl, x, y, 777u + qn, ring ? 1.30f : ((y % 4) == 3 ? 0.80f : 0.95f));
                if (qn == 0) {  // Kieferklauen: helles Lila, zur Spitze dunkler
                    const int n = int(hsh(x, y, 779u) % 11u) - 5;
                    const float k = 1.f - 0.25f * float(y) / 15.f;
                    put(TILE_SPIDER_FANG, x, y, int((156 + n) * k), int((104 + n) * k), int((170 + n) * k));
                }
            }
        // helles Kreuz auf dem Hinterleib (Königin: breiter)
        const int w = qn ? 3 : 2, c0 = 8 - w, c1 = 7 + w;
        for (int y = 2; y <= 13; ++y)
            for (int x = 2; x <= 13; ++x) {
                const bool bar = (x >= c0 && x <= c1 && y >= 3 && y <= 12) || (y >= c0 && y <= c1 && x >= 3 && x <= 12);
                if (!bar) continue;
                const int n = int(hsh(x, y, 781u + qn) % 9u) - 4;
                put(tt, x, y, 176 + n, 128 + n, 196 + n);
            }
        // Augen: zwei große in der Mitte, zwei kleine außen etwas tiefer, leuchtend magenta mit hellem Glanzpunkt
        auto eye = [&](int x0, int y0, int sz) {
            for (int dy = 0; dy < sz; ++dy) for (int dx = 0; dx < sz; ++dx) put(th, x0 + dx, y0 + dy, 236, 22, 196);
            put(th, x0, y0, 255, 150, 236);
        };
        eye(4, 5, 3); eye(9, 5, 3);
        eye(1, 9, 2); eye(13, 9, 2);
        // Mundpartie dunkler
        for (int x = 5; x <= 10; ++x) for (int y = 12; y <= 15; ++y) { uint8_t* d = P(th, x, y); put(th, x, y, d[0] * 3 / 4, d[1] * 3 / 4, d[2] * 3 / 4); }
    }

    // ----- Buntglas: genau die 16 Glaskacheln (Rahmen, Glanzpunkte), in der Farbe des Granulats; die durchsichtigen Pixel des
    // Glases werden halbdurchsichtig in der Farbe (Alpha >= 0,5, sonst schneidet der Shader sie weg) -----
    for (int c = 0; c < PLASTIC_COLORS; ++c) {
        const uint8_t* pc = plasticRGB(c);
        float col[3] = {pc[0] / 255.f, pc[1] / 255.f, pc[2] / 255.f};
        if (c == 1) { col[0] = 0.24f; col[1] = 0.24f; col[2] = 0.28f; }  // Schwarz: rauchgrau, sonst sähe man nichts
        auto tint = [&](const uint8_t* q, int& r, int& g, int& b) {
            const float l = (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / 255.f;  // Glas: 0,45 (Rahmen) .. 1 (Glanz)
            const float k = 0.30f + 0.85f * l, w = std::max(0.f, l - 0.85f) * 2.2f;  // Glanzpunkte etwas zum Weiß hin
            r = int(255.f * std::min(1.f, col[0] * k * (1.f - w) + w));
            g = int(255.f * std::min(1.f, col[1] * k * (1.f - w) + w));
            b = int(255.f * std::min(1.f, col[2] * k * (1.f - w) + w));
        };
        for (int v = 0; v < 16; ++v)
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = P(TILE_PANE0 + v, x, y);
                    const int dst = TILE_DGLASS0 + c * 16 + v;
                    const bool ring = x == 0 || x == 15 || y == 0 || y == 15 || ((x == 1 || x == 14) && (y == 1 || y == 14));
                    if (q[3] >= 128) { int r, g, b; tint(q, r, g, b); put(dst, x, y, r, g, b, 255); }
                    else if (ring) {  // Rahmen fehlt hier (Nachbar aus Buntglas): wie das Innere
                        put(dst, x, y, int(pc[0] * 0.92f), int(pc[1] * 0.92f), int(pc[2] * 0.92f), c == 1 ? 150 : 128);
                        if (c == 1) put(dst, x, y, 60, 60, 72, 150);
                    } else {
                        if (c == 1) put(dst, x, y, 60, 60, 72, 150);
                        else put(dst, x, y, int(pc[0] * 0.92f), int(pc[1] * 0.92f), int(pc[2] * 0.92f), 128);
                    }
                }
        // Symbol der Buntglasscheibe: das Glasscheiben-Symbol, eingefärbt
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* q = P(TILE_PANE_ICON, x, y);
                if (q[3] < 128) {
                    const bool inside = x >= 3 && x <= 12;
                    if (inside) put(TILE_PPANE_ICON0 + c, x, y, int(pc[0] * 0.92f), int(pc[1] * 0.92f), int(pc[2] * 0.92f), c == 1 ? 170 : 150);
                    else put(TILE_PPANE_ICON0 + c, x, y, 0, 0, 0, 0);
                    if (inside && c == 1) put(TILE_PPANE_ICON0 + c, x, y, 60, 60, 72, 170);
                    continue;
                }
                int r, g, b; tint(q, r, g, b);
                put(TILE_PPANE_ICON0 + c, x, y, r, g, b, 255);
            }
    }
}

// ab 1.78 Gemüse (Bilder aus VegData.h, nach den Vorlagen)
#include "VegData.h"
inline void makeAtlas178(std::vector<uint8_t>& px) {
    static_assert(sizeof(VEG_TILES) / sizeof(VEG_TILES[0]) == TILE_C178_END - TILE_VEG0, "Gemüsekacheln");
    for (int t = 0; t < TILE_C178_END - TILE_VEG0; ++t) {
        const int tile = TILE_VEG0 + t;
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* d = &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4];
                const uint8_t* q = &VEG_TILES[t][(y * 16 + x) * 4];
                d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3];
            }
    }
}

// ab 1.79: weicher runder Schatten unter Tieren, Spieler und Gegenständen (schwarz, Deckkraft zum Rand hin weich auslaufend)
inline void makeAtlas179Creatures(std::vector<uint8_t>& px);
inline void makeAtlas179(std::vector<uint8_t>& px) {
    makeAtlas179Creatures(px);
    const int tile = TILE_SHADOW;
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            uint8_t* d = &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4];
            const float dx = (x + 0.5f - 8.f) / 7.5f, dy = (y + 0.5f - 8.f) / 7.5f, r = std::sqrt(dx * dx + dy * dy);
            const float k = std::max(0.f, std::min(1.f, (1.f - r) / 0.5f)), a = k * k * (3.f - 2.f * k);  // innen voll, außen weich
            d[0] = d[1] = d[2] = 0; d[3] = uint8_t(std::lround(a * 235.f));
        }
}

// ab 1.79 Tiere der Umgebung (nur flache Flächen): ein Flügel je Kachel, das Gelenk liegt am linken Rand (u = 0), vorn ist oben
inline void makeAtlas179Creatures(std::vector<uint8_t>& px) {
    auto put = [&](int tile, int x, int y, float r, float g, float b, float a = 1.f) {
        if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX) return;
        uint8_t* d = &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4];
        d[0] = uint8_t(std::lround(std::min(1.f, r) * 255.f)); d[1] = uint8_t(std::lround(std::min(1.f, g) * 255.f));
        d[2] = uint8_t(std::lround(std::min(1.f, b) * 255.f)); d[3] = uint8_t(std::lround(a * 255.f));
    };
    for (int t = TILE_SHADOW + 1; t < TILE_C179_END; ++t)
        for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) put(t, x, y, 0, 0, 0, 0);
    // Schmetterling: großer Vorderflügel (oben), kleiner Hinterflügel, dunkler Rand, helle Flecken
    static const float COL[3][3] = {{0.98f, 0.55f, 0.12f}, {0.28f, 0.55f, 0.98f}, {1.0f, 0.92f, 0.35f}};
    for (int k = 0; k < 3; ++k) {
        const int t = TILE_BUTTERFLY0 + k;
        for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
            const float fx = (x + 0.5f) / 16.f, fy = (y + 0.5f) / 16.f;
            const float e1 = std::pow((fx - 0.0f) / 0.98f, 2.f) + std::pow((fy - 0.36f) / 0.34f, 2.f);   // Vorderflügel
            const float e2 = std::pow((fx - 0.0f) / 0.66f, 2.f) + std::pow((fy - 0.74f) / 0.23f, 2.f);   // Hinterflügel
            const float e = std::min(e1, e2);
            if (e > 1.f) continue;
            float r = COL[k][0], g = COL[k][1], b = COL[k][2];
            if (e > 0.72f || (x <= 1 && (y < 3 || y > 12))) { r = 0.10f; g = 0.08f; b = 0.07f; }        // Rand
            else if ((x == 9 || x == 10) && (y == 3 || y == 4)) { r = g = b = 0.97f; }                  // heller Fleck
            else if (((x + y * 3) % 7) == 0 && e > 0.4f) { r *= 0.6f; g *= 0.6f; b *= 0.6f; }           // Adern
            put(t, x, y, r, g, b);
        }
    }
    // Glühwürmchen: kleiner gelbgrüner Punkt (leuchtet über die Leuchtmaske)
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const float dx = x + 0.5f - 8.f, dy = y + 0.5f - 8.f, d = std::sqrt(dx * dx + dy * dy);
        if (d < 6.5f) put(TILE_FIREFLY, x, y, 0.85f + 0.15f * (d < 3.f), 1.0f, 0.35f + 0.4f * (d < 3.f));
    }
    // Spore der Pilzhöhle: kleiner violetter Punkt (leuchtet über die Leuchtmaske)
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const float dx = x + 0.5f - 8.f, dy = y + 0.5f - 8.f, d = std::sqrt(dx * dx + dy * dy);
        if (d < 6.5f) put(TILE_SPORE, x, y, 0.80f + 0.15f * (d < 3.f), 0.50f + 0.35f * (d < 3.f), 1.0f);
    }
    // Vogel: dunkler, spitz zulaufender Flügel (Gelenk links, Spitze rechts)
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const float fx = (x + 0.5f) / 16.f, fy = (y + 0.5f) / 16.f;
        const float half = 0.36f * (1.f - fx) + 0.05f;  // halbe Breite: am Körper breit, außen spitz
        if (std::fabs(fy - 0.5f + 0.12f * fx) < half) put(TILE_BIRD, x, y, 0.13f, 0.12f, 0.14f);
    }
}
