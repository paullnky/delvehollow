#pragma once
// ab 1.75 Höhlen-Update: Kacheln der Spinnenhöhle und der Pilzhöhle, die Symbole der Höhlenfunde und die Spinnen.
// Wird von makeAtlas als Letztes aufgerufen (nutzt die fertigen Gras- und Wildgraskacheln). Kachelnummern siehe Atlas.h (TILE_C175).
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

inline void makeAtlasCave175(std::vector<uint8_t>& px) {
    auto P = [&](int tile, int x, int y) { return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (tile % ATLAS_N) * TILE_PX + x) * 4]; };
    auto put = [&](int tile, int x, int y, int r, int g, int b, int a = 255) {
        if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX) return;
        uint8_t* d = P(tile, x, y);
        d[0] = uint8_t(std::max(0, std::min(255, r))); d[1] = uint8_t(std::max(0, std::min(255, g)));
        d[2] = uint8_t(std::max(0, std::min(255, b))); d[3] = uint8_t(std::max(0, std::min(255, a)));
    };
    auto clear = [&](int tile) { for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) put(tile, x, y, 0, 0, 0, 0); };
    auto hsh = [](int x, int y, uint32_t s) { uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ s * 83492791u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; };
    auto nz = [&](int x, int y, uint32_t s, int amp) { return int(hsh(x, y, s) % uint32_t(2 * amp + 1)) - amp; };
    // Grün -> Violett: dieselbe Struktur wie das Gras (hell und dunkel an denselben Stellen, Unterschiede etwas verstärkt, damit sie
    // im kräftigen Lila genauso deutlich bleiben wie beim grünen, roten und blauen Gras)
    float lm = 0.f;
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) { const uint8_t* q = P(TILE_GRASS_TOP, x, y); lm += (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / 255.f; }
    lm /= float(TILE_PX * TILE_PX);
    auto violet = [lm](const uint8_t* q, int& r, int& g, int& b) {
        float l = (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / 255.f;
        l = lm + (l - lm) * 1.6f;  // ab 1.75: weiches, gedecktes Violett (nicht zu kräftig)
        r = int(255.f * std::max(0.f, std::min(1.f, 0.16f + 0.86f * l)));
        g = int(255.f * std::max(0.f, std::min(1.f, 0.10f + 0.60f * l)));
        b = int(255.f * std::max(0.f, std::min(1.f, 0.24f + 0.98f * l)));
    };
    auto copyTile = [&](int dst, int src) { for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) std::copy(P(src, x, y), P(src, x, y) + 4, P(dst, x, y)); };

    // ----- violettes Gras: dieselben Kacheln wie das Gras, nur violett -----
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            int r, g, b;
            violet(P(TILE_GRASS_TOP, x, y), r, g, b);
            put(TILE_VGRASS_TOP, x, y, r, g, b);
            const uint8_t* q = P(TILE_GRASS_SIDE, x, y);
            if (q[1] > q[0] * 0.92f && q[1] > q[2]) { violet(q, r, g, b); put(TILE_VGRASS_SIDE, x, y, r, g, b, q[3]); }
            else put(TILE_VGRASS_SIDE, x, y, q[0], q[1], q[2], q[3]);
        }
    // hohes violettes Gras: die 12 Formen des grünen Wildgrases
    for (int v = 0; v < 12; ++v)
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* q = P(TILE_WG0 + v, x, y);
                int r, g, b;
                violet(q, r, g, b);
                put(TILE_VWG0 + v, x, y, r, g, b, q[3]);
            }

    // ----- Spinnwebe: Speichen von der Mitte, drei Ringe, leicht unregelmäßig -----
    clear(TILE_COBWEB);
    {
        const float cx = 7.5f, cy = 7.5f;
        for (int k = 0; k < 8; ++k) {
            const float a = 0.3927f * 2.f * k + 0.12f * ((k * 37) % 5 - 2);
            for (float t = 1.f; t < 10.5f; t += 0.35f) {
                const int x = int(std::lround(cx + std::cos(a) * t)), y = int(std::lround(cy + std::sin(a) * t));
                put(TILE_COBWEB, x, y, 236, 234, 242, 255);
            }
        }
        for (float rr : {3.4f, 6.6f})
            for (int k = 0; k < 8; ++k) {  // zwischen benachbarten Speichen gerade Fäden (wie ein echtes Netz)
                const float a0 = 0.785398f * k, a1 = 0.785398f * (k + 1);
                const float sag = 0.82f + 0.06f * ((k * 13) % 3);
                for (float t = 0.f; t <= 1.f; t += 0.08f) {
                    const float am = a0 + (a1 - a0) * t, r2 = rr * (sag + (1.f - sag) * std::fabs(2.f * t - 1.f));
                    put(TILE_COBWEB, int(std::lround(cx + std::cos(am) * r2)), int(std::lround(cy + std::sin(am) * r2)), 222, 220, 232, 255);
                }
            }
    }
    // ----- Eiersack: drei weiß-lila Eier in einem Gespinst -----
    clear(TILE_EGGSAC);
    {
        const float E[3][3] = {{5.2f, 10.5f, 3.3f}, {10.6f, 10.8f, 3.1f}, {8.0f, 6.4f, 3.4f}};
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x)
                for (const auto& e : E) {
                    const float dx = (x + 0.5f - e[0]) / e[2], dy = (y + 0.5f - e[1]) / (e[2] * 1.12f), d = dx * dx + dy * dy;
                    if (d > 1.f) continue;
                    const float sh = 1.f - 0.35f * std::max(0.f, dx + dy * 0.8f);  // Licht von links oben
                    const int n = nz(x, y, 9, 6);
                    put(TILE_EGGSAC, x, y, int(226 * sh) + n, int(214 * sh) + n, int(236 * sh) + n);
                    if (d < 0.12f && dx < 0.f && dy < 0.f) put(TILE_EGGSAC, x, y, 250, 248, 255);
                }
        for (int k = 0; k < 18; ++k) {  // ein paar Fäden darüber
            const int x = int(hsh(k, 1, 5) % 16u), y = 3 + int(hsh(k, 2, 5) % 13u);
            if (P(TILE_EGGSAC, x, y)[3] == 0) put(TILE_EGGSAC, x, y, 230, 228, 238, 255);
        }
    }
    // ----- violette Ranken: Stränge von der Decke mit kleinen Blättern -----
    clear(TILE_VVINE);
    for (int s = 0; s < 4; ++s) {
        const int x0 = 2 + s * 4 - (s & 1), len = 9 + int(hsh(s, 3, 7) % 7u);
        for (int y = 0; y < len; ++y) {
            const int x = x0 + ((y / 3 + s) % 2);
            const int n = nz(x, y, 11, 10);
            put(TILE_VVINE, x, y, 156 + n, 104 + n / 2, 196 + n);
            if (y % 3 == 1) { put(TILE_VVINE, x - 1, y, 186 + n, 140 + n, 222 + n); put(TILE_VVINE, x + 1, y + 1, 134 + n, 88, 176 + n); }
        }
        put(TILE_VVINE, x0 + ((len / 3 + s) % 2), len, 214, 186, 250);  // helle Spitze
    }
    // ----- Großpilz wie in der Vorlage: glatter, heller Stiel (blasses Lila, zu den Rändern etwas dunkler), violetter Hut mit
    // fleckiger Oberfläche und einzelnen hellen Pixeln, die Unterseite leuchtet gleichmäßig hell (wolkig, ohne Lamellen) -----
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            const int n = nz(x, y, 21, 4);
            const float edge = std::fabs(x - 7.5f) / 7.5f;
            const int sh = int(-26.f * edge * edge);
            put(TILE_MSTEM, x, y, 222 + sh + n, 210 + sh + n, 236 + sh + n);
            const float d = std::max(std::fabs(x - 7.5f), std::fabs(y - 7.5f));
            const int ring = d > 6.5f ? -30 : (d < 3.f ? 8 : 0);
            put(TILE_MSTEM_TOP, x, y, 226 + ring + n, 214 + ring + n, 238 + ring + n);
            // Hut: wolkige Flecken in 2-3 Tönen (grob in 2x2), dazu helle Einzelpixel
            const uint32_t c2 = hsh(x / 2, y / 2, 23) % 6u;
            int cr = 150, cg = 96, cb = 190;
            if (c2 == 0u) { cr = 132; cg = 80; cb = 172; }
            else if (c2 == 1u) { cr = 164; cg = 110; cb = 202; }
            if ((hsh(x, y, 25) % 13u) == 0u) { cr = 214; cg = 178; cb = 238; }
            const int cn = nz(x, y, 27, 5);
            put(TILE_MCAP, x, y, cr + cn, cg + cn, cb + cn);
            // Unterseite: hell leuchtend, weiche Wolken
            const float cl = 0.5f + 0.25f * std::sin(x * 0.9f + y * 0.4f) + 0.25f * std::sin(y * 1.1f - x * 0.5f);
            const int u = int(cl * 26.f) + nz(x, y, 29, 4);
            put(TILE_MCAP_UNDER, x, y, 208 + u, 172 + u, 246 + u / 2, 255);
        }
    // ----- kleiner Leuchtpilz: Stiel, gewölbter Hut mit hellen Punkten -----
    clear(TILE_MUSHROOM);
    for (int y = 9; y < 16; ++y)
        for (int x = 7; x <= 8; ++x) put(TILE_MUSHROOM, x, y, x == 7 ? 228 : 196, x == 7 ? 214 : 182, x == 7 ? 240 : 214);
    for (int y = 3; y <= 9; ++y)
        for (int x = 2; x <= 13; ++x) {
            const float dx = (x + 0.5f - 8.f) / 6.f, dy = (y + 0.5f - 9.5f) / 6.f;
            if (dx * dx + dy * dy > 1.f || y > 9) continue;
            const bool lower = y == 9;
            const int n = nz(x, y, 31, 8);
            if (lower) put(TILE_MUSHROOM, x, y, 228, 196, 252);  // leuchtender Rand unten
            else put(TILE_MUSHROOM, x, y, 164 + n - (y - 3) * 2, 110 + n / 2, 204 + n);
        }
    for (const auto& q : {std::array<int, 2>{5, 6}, std::array<int, 2>{9, 5}, std::array<int, 2>{11, 7}, std::array<int, 2>{7, 4}}) put(TILE_MUSHROOM, q[0], q[1], 236, 200, 255);

    // ----- Symbole der Höhlenfunde -----
    const int SILK = TILE_XI0, HEART = TILE_XI0 + 1, NECK = TILE_XI0 + 2, SEEDS = TILE_XI0 + 3, MUSH = TILE_XI0 + 4;
    clear(SILK); clear(HEART); clear(SEEDS);
    for (int y = 0; y < TILE_PX; ++y)  // Spinnenseide: ein weißes Knäuel mit Fadenwicklungen und losem Ende
        for (int x = 0; x < TILE_PX; ++x) {
            const float dx = x + 0.5f - 8.f, dy = y + 0.5f - 8.5f, d = std::sqrt(dx * dx + dy * dy);
            if (d > 5.6f) continue;
            const bool wrap = int(std::floor((dx * 0.8f + dy * 0.6f) + 20.f)) % 2 == 0;
            const float sh = 1.f - 0.05f * std::max(0.f, dx + dy);
            const int v = int((wrap ? 236 : 208) * sh);
            put(SILK, x, y, v, v - 4, v + 6);
        }
    for (int k = 0; k < 6; ++k) put(SILK, 12 + k / 2, 12 + k / 3, 232, 230, 240);
    for (int y = 0; y < TILE_PX; ++y)  // Spinnenherz: violett, dunkle Adern, Glanz
        for (int x = 0; x < TILE_PX; ++x) {
            const float X = (x + 0.5f - 8.f) / 6.2f, Y = -(y + 0.5f - 8.f) / 6.2f + 0.22f, q = X * X + Y * Y - 1.f;
            if (q * q * q - X * X * Y * Y * Y > 0.f) continue;
            const int n = nz(x, y, 41, 8);
            const bool vein = (hsh(x, y, 43) % 11u) == 0u;
            const float sh = 1.f - 0.3f * std::max(0.f, X - Y);
            put(HEART, x, y, int((vein ? 92 : 150) * sh) + n, int((vein ? 24 : 52) * sh), int((vein ? 130 : 214) * sh) + n);
        }
    put(HEART, 5, 5, 230, 190, 255); put(HEART, 6, 5, 214, 160, 255); put(HEART, 5, 6, 214, 160, 255);
    {   // Spinnenkette: dieselbe Schnur wie die anderen Ketten (die der Kreuzkette), statt des Kreuzes das violette Spinnenherz
        const int CROSSN = TILE_ITEM0 + 88;
        int bx0 = 99, by0 = 99, bx1 = -1, by1 = -1;
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* c = P(CROSSN, x, y);
                const bool cross = c[3] > 0 && c[1] > 140;
                if (cross) { bx0 = std::min(bx0, x); by0 = std::min(by0, y); bx1 = std::max(bx1, x); by1 = std::max(by1, y); }
                put(NECK, x, y, c[0], c[1], c[2], cross ? 0 : c[3]);
            }
        if (bx1 < 0) { bx0 = 5; by0 = 9; bx1 = 10; by1 = 15; }
        for (int y = by0; y < TILE_PX; ++y) for (int x = std::max(0, bx0 - 1); x <= std::min(TILE_PX - 1, bx1 + 1); ++x) put(NECK, x, y, 0, 0, 0, 0);  // Reste des Kreuzes
        // Herz mittig unter der Schnur: Mitte aus dem linken und rechten Rand der Schnur (wie beim Kreuz der Kreuzkette)
        int sx0 = 99, sx1 = -1;
        for (int y = 0; y < by0; ++y) for (int x = 0; x < TILE_PX; ++x) if (P(NECK, x, y)[3] > 0) { sx0 = std::min(sx0, x); sx1 = std::max(sx1, x); }
        const float mid = sx1 >= 0 ? (sx0 + sx1) * 0.5f : (bx0 + bx1) * 0.5f;
        const bool even = std::fabs(mid - std::floor(mid) - 0.5f) < 0.01f;  // Mitte zwischen zwei Pixeln: 8 breites Herz
        static const char* H7[6] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
        static const char* H8[6] = {".##..##.", "########", "########", ".######.", "..####..", "...##..."};
        const char* const* HRT = even ? H8 : H7;
        const int hwid = even ? 8 : 7;
        const int hx = int(std::lround(mid - (hwid - 1) * 0.5f)), hy = by0;
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < hwid; ++i)
                if (HRT[j][i] == '#') {
                    const bool edge = j == 0 || j == 5 || i == 0 || i == hwid - 1 || HRT[j][i - 1] != '#' || HRT[j][i + 1] != '#' || HRT[j - 1][i] != '#';
                    put(NECK, (hx + i) * TILE_PX / 16, (hy + j) * TILE_PX / 16, edge ? 104 : 156, edge ? 30 : 56, edge ? 150 : 220);
                }
        put(NECK, (hx + 1) * TILE_PX / 16, (hy + 1) * TILE_PX / 16, 232, 190, 255);  // Glanz
    }
    for (int y = 0; y < TILE_PX; ++y)  // violette Grassamen: die Grassamen, violett
        for (int x = 0; x < TILE_PX; ++x) {
            const uint8_t* q = P(TILE_ITEM0 + 89 /* Symbol der Grassamen (ITEM_ICONS_1 + 0, siehe itemTile) */, x, y);
            if (q[3] < 128) continue;
            int r, g, b;
            violet(q, r, g, b);
            put(SEEDS, x, y, r, g, b);
        }
    copyTile(MUSH, TILE_MUSHROOM);

    // ----- Spinnen: kleine Spinne dunkel grauviolett mit roten Augen, die Königin violett mit hellen Zeichnungen -----
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            const int n = nz(x, y, 51, 7);
            const int spot = (hsh(x / 2, y / 2, 53) % 7u) == 0u ? -10 : 0;
            put(TILE_SPIDER_BODY, x, y, 62 + n + spot, 54 + n + spot, 70 + n + spot);
            put(TILE_SPIDER_HEAD, x, y, 52 + n, 46 + n, 60 + n);
            put(TILE_SPIDER_LEG, x, y, 44 + n, 38 + n, 50 + n);
            // Königin: Hinterleib mit heller Rautenzeichnung
            const float dx = std::fabs(x - 7.5f), dy = std::fabs(y - 7.5f);
            const bool mark = std::fabs(dx + dy * 0.7f - 4.f) < 0.8f || (dx < 0.8f && y > 2 && y < 13);
            put(TILE_QUEEN_BODY, x, y, (mark ? 176 : 96) + n, (mark ? 112 : 52) + n, (mark ? 210 : 128) + n);
            put(TILE_QUEEN_HEAD, x, y, 74 + n, 40 + n, 92 + n);
            put(TILE_QUEEN_LEG, x, y, 58 + n, 34 + n, 72 + n);
        }
    // Augen (Vorderseite des Kopfs): kleine Spinne vier, die Königin sechs, rot leuchtend
    for (const auto& e : {std::array<int, 2>{4, 6}, std::array<int, 2>{10, 6}, std::array<int, 2>{6, 9}, std::array<int, 2>{8, 9}})
        for (int k = 0; k < 4; ++k) put(TILE_SPIDER_HEAD, e[0] + (k & 1), e[1] + (k >> 1), k == 0 ? 255 : 226, k == 0 ? 120 : 30, k == 0 ? 110 : 34);
    for (const auto& e : {std::array<int, 2>{3, 5}, std::array<int, 2>{11, 5}, std::array<int, 2>{5, 8}, std::array<int, 2>{9, 8}, std::array<int, 2>{6, 11}, std::array<int, 2>{8, 11}})
        for (int k = 0; k < 4; ++k) put(TILE_QUEEN_HEAD, e[0] + (k & 1), e[1] + (k >> 1), k == 0 ? 255 : 230, k == 0 ? 130 : 34, k == 0 ? 120 : 40);
}
