#pragma once
// ab 1.94: Fische der Schwärme im Ozean (3 Arten, Seitenansicht, nach rechts schwimmend) sowie Glas-, farbige Glas- und
// Kunststofftüren. Glastüren entstehen aus den 10 Kacheln der Eichentür: Holzpixel werden durch Glas ersetzt (Flächen: die
// Glaskachel, Kanten: ihr Rahmen), Beschläge bleiben. Kunststofftüren haben einen eigenen Stil (siehe plasticDoorPx).
#include <cstdint>
#include <cmath>
#include <vector>

namespace tex194 {
inline uint8_t* pxAt(std::vector<uint8_t>& px, int tile, int x, int y) {
    return &px[(size_t((tile / ATLAS_N) * TILE_PX + y) * ATLAS_PX + size_t((tile % ATLAS_N) * TILE_PX + x)) * 4];
}
inline void putPx(std::vector<uint8_t>& px, int tile, int x, int y, int r, int g, int b, int a) {
    uint8_t* d = pxAt(px, tile, x, y);
    d[0] = uint8_t(std::max(0, std::min(255, r))); d[1] = uint8_t(std::max(0, std::min(255, g)));
    d[2] = uint8_t(std::max(0, std::min(255, b))); d[3] = uint8_t(std::max(0, std::min(255, a)));
}
inline bool woodPx(const uint8_t* q) { return q[3] != 0 && int(q[0]) - int(q[2]) >= 14; }  // braun: Holz; grau: Metall

inline void makeFish(std::vector<uint8_t>& px) {
    // Rücken, Flanke, Bauch, Streifen
    static const int C[3][4][3] = {
        {{52, 88, 128}, {138, 176, 206}, {214, 228, 236}, {96, 132, 170}},   // Silberling: blau-silbern
        {{176, 128, 18}, {236, 200, 48}, {250, 236, 150}, {40, 36, 40}},     // Gelbstreifen: gelb mit dunklen Bändern
        {{168, 52, 22}, {236, 112, 44}, {250, 196, 150}, {250, 240, 230}}};  // Glutfisch: orange mit hellen Bändern
    for (int f = 0; f < 3; ++f) {
        const int t = TILE_FISH0 + f;
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const float bx = (x + 0.5f - 8.5f) / 5.3f, by = (y + 0.5f - 8.f) / 2.7f;
                const bool body = bx * bx + by * by <= 1.f;
                const bool tail = x >= 1 && x <= 3 && std::fabs(y + 0.5f - 8.f) <= 0.6f + (3.5f - float(x)) * 0.9f;
                const bool fin = x >= 7 && x <= 9 && y == 5 - (x == 8 ? 1 : 0);
                if (!body && !tail && !fin) { putPx(px, t, x, y, 0, 0, 0, 0); continue; }
                const int* c = C[f][1];
                if (y <= 6) c = C[f][0];
                if (y >= 10) c = C[f][2];
                if (tail || fin) c = C[f][0];
                if (body && f > 0 && (x == 7 || x == 10)) c = C[f][3];
                if (body && f == 0 && y == 8 && x >= 5 && x <= 12) c = C[f][3];
                putPx(px, t, x, y, c[0], c[1], c[2], 255);
            }
        putPx(px, t, 12, 7, 16, 16, 20, 255);  // Auge
        putPx(px, t, 13, 8, C[f][0][0], C[f][0][1], C[f][0][2], 255);  // Maul
    }
}

// ab 1.94 Kunststofftür im eigenen Stil (nicht aus der Holztür abgeleitet): glatte Fläche ohne Maserung, dunklerer Rahmen,
// je Hälfte ein eingelassenes Feld (oben und links Schattenkante, unten und rechts Lichtkante), feine Glanzlinie,
// Hebelgriff aus Metall mit Rosette an der Griffseite. Kanten der Tür: glatt mit dunklem Rand, Beschläge der Holztür bleiben.
inline void plasticDoorPx(const float pc[3], int kind, int x, int y, uint8_t* d) {
    float f = 1.f, add = 0.f;
    const bool face = kind < 4, upper = kind == 1 || kind == 3;
    if (face) {
        const int py0 = upper ? 3 : 2, py1 = upper ? 13 : 12;  // Feld: x 3..12
        const bool frameX = x == 0 || x == 15, frameY = (upper && y == 0) || (!upper && y == 15);
        if (frameX || frameY) { f = 0.68f; }
        else if (x >= 3 && x <= 12 && y >= py0 && y <= py1) {
            f = 0.93f;
            if (x == 3 || y == py0) f = 0.74f;                         // Schattenkante oben/links
            else if (x == 12 || y == py1) { f = 1.08f; add = 22.f; }  // Lichtkante unten/rechts
        } else if (x == 1 && !frameY) { f = 1.05f; add = 26.f; }      // Glanzlinie
        // Hebelgriff mit Rosette an der Griffseite, auf Höhe der Türmitte, vorn und hinten (die Rückseite liegt im Atlas
        // schon gespiegelt, daher dieselbe Stelle)
        if (!upper) {
            const int rx = 13, lx0 = 10, lx1 = 12;
            if (x == rx && y <= 2) { d[0] = 150; d[1] = 154; d[2] = 160; d[3] = 255; if (y == 1) { d[0] = 196; d[1] = 200; d[2] = 206; } return; }
            if (y == 1 && x >= lx0 && x <= lx1) { d[0] = 214; d[1] = 218; d[2] = 224; d[3] = 255; return; }
            if (y == 2 && x >= lx0 && x <= lx1) { d[0] = 104; d[1] = 108; d[2] = 116; d[3] = 255; return; }
        }
    } else {
        f = (x == 0 || x == 15) ? 0.70f : 0.96f;  // Kanten: glatt, dunkler Rand
    }
    for (int c = 0; c < 3; ++c) d[c] = uint8_t(std::max(0.f, std::min(255.f, pc[c] * f + add)));
    d[3] = 255;
}

inline void makeDoors(std::vector<uint8_t>& px) {
    const int* K = doorKinds();
    for (int m = DOOR_MAT_GLASS; m < DOOR_MAT_END; ++m) {
        const int base = TILE_DOOR_M0 + (m - DOOR_MAT_GLASS) * 10, icon = TILE_DOOR_MICON0 + (m - DOOR_MAT_GLASS);
        const bool glass = doorMatGlass(m);
        const int gsrc = m == DOOR_MAT_GLASS ? int(TILE_GLASS) : TILE_DGLASS0 + (m - DOOR_MAT_DGLASS0) * 16 + 15;
        uint8_t frame[4] = {0, 0, 0, 255};
        float pc[3] = {0, 0, 0};
        if (glass) {
            const uint8_t* q = pxAt(px, gsrc, 0, TILE_PX * 3 / 4);
            for (int k = 0; k < 4; ++k) frame[k] = q[k];
            frame[3] = 255;
        } else {
            const int pt = TILE_PLASTIC0 + (m - DOOR_MAT_PLASTIC0);
            double a[3] = {0, 0, 0};
            for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) { const uint8_t* q = pxAt(px, pt, x, y); for (int c = 0; c < 3; ++c) a[c] += q[c]; }
            for (int c = 0; c < 3; ++c) pc[c] = float(a[c] / double(TILE_PX * TILE_PX));
        }
        for (int i = 0; i < 10; ++i) {
            const int src = K[i], dst = base + i;
            const bool face = i < 4;          // Vorder- und Rückseite (unten, oben)
            const bool upper = i % 2 == 1 && i < 8;
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = pxAt(px, src, x, y);
                    uint8_t* d = pxAt(px, dst, x, y);
                    if (!glass && face) { plasticDoorPx(pc, i, x, y, d); continue; }  // eigener Stil, ganz neu gezeichnet
                    if (!woodPx(q)) { for (int k = 0; k < 4; ++k) d[k] = q[k]; continue; }
                    if (!glass) { plasticDoorPx(pc, i, x, y, d); continue; }
                    if (!face) { for (int k = 0; k < 4; ++k) d[k] = frame[k]; continue; }
                    // Fläche: Glaskachel; die Kante zwischen oberer und unterer Hälfte ohne Rahmen
                    int sy = y;
                    if (!upper && y == 0) sy = TILE_PX / 2;
                    if (upper && y == TILE_PX - 1) sy = TILE_PX / 2;
                    const uint8_t* g = pxAt(px, gsrc, x, sy);
                    for (int k = 0; k < 4; ++k) d[k] = g[k];
                }
        }
        if (!glass) {  // Symbol der Kunststofftür: dieselbe Gestaltung, verkleinert (8 x 16)
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    uint8_t* d = pxAt(px, icon, x, y);
                    if (x < 4 || x > 11) { d[0] = d[1] = d[2] = d[3] = 0; continue; }
                    const int ix = x - 4;
                    float f = 1.f, add = 0.f;
                    if (ix == 0 || ix == 7 || y == 0 || y == 15) f = 0.62f;
                    else if (ix >= 2 && ix <= 5 && ((y >= 2 && y <= 6) || (y >= 9 && y <= 13))) {
                        f = 0.93f;
                        if (ix == 2 || y == 2 || y == 9) f = 0.74f; else if (ix == 5 || y == 6 || y == 13) { f = 1.08f; add = 22.f; }
                    } else if (ix == 1) { f = 1.05f; add = 26.f; }
                    for (int c = 0; c < 3; ++c) d[c] = uint8_t(std::max(0.f, std::min(255.f, pc[c] * f + add)));
                    d[3] = 255;
                    if (ix == 6 && (y == 7 || y == 8)) { d[0] = 205; d[1] = 209; d[2] = 215; }  // Griff
                }
            continue;
        }
        // Symbol der Glastür (ab 1.95): die gesetzte Tür verkleinert (obere und untere Hälfte, je 2 x 2 Pixel zu einem), 8 x 16 in
        // der Mitte; durchsichtige Glasstellen bekommen einen leichten Glasschimmer, damit man die Scheibe im Inventar sieht
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                uint8_t* d = pxAt(px, icon, x, y);
                if (x < 4 || x > 11) { d[0] = d[1] = d[2] = d[3] = 0; continue; }
                const int fx = (x - 4) * 2, fy = y * 2;
                float rs = 0, gs = 0, bs = 0, as = 0, ro = 0, go = 0, bo = 0; int nOpaque = 0;
                for (int dy = 0; dy < 2; ++dy)
                    for (int dx = 0; dx < 2; ++dx) {
                        const int yy = fy + dy, tile = yy < TILE_PX ? base + 1 : base;  // oben die obere Hälfte
                        const uint8_t* q = pxAt(px, tile, fx + dx, yy % TILE_PX);
                        rs += q[0] * q[3]; gs += q[1] * q[3]; bs += q[2] * q[3]; as += q[3];
                        if (q[3] > 200) { ro += q[0]; go += q[1]; bo += q[2]; ++nOpaque; }
                    }
                if (nOpaque >= 2) { d[0] = uint8_t(ro / nOpaque); d[1] = uint8_t(go / nOpaque); d[2] = uint8_t(bo / nOpaque); d[3] = 255; continue; }
                const float a = as / 4.f;
                if (as > 1.f) { d[0] = uint8_t(rs / as); d[1] = uint8_t(gs / as); d[2] = uint8_t(bs / as); }
                else { d[0] = 205; d[1] = 228; d[2] = 238; }
                if (m == DOOR_MAT_GLASS && as <= 1.f) { d[0] = 205; d[1] = 228; d[2] = 238; }
                d[3] = uint8_t(std::max(a, m == DOOR_MAT_GLASS ? 95.f : 165.f));
            }
    }
}
}  // namespace tex194

inline void makeAtlas194(std::vector<uint8_t>& px) {
    tex194::makeFish(px);
    tex194::makeDoors(px);
}
