#pragma once
// ab 1.85: Basaltfestungen in der Schwefeltiefe. Sehr selten (höchstens eine je 704 x 704 Blöcke, gut die Hälfte der Felder hat
// eine), jede anders: Größe des Labyrinths, Lage von Tor und Halle, Türme und ihre Höhen, Zinnen, Lichtschächte. Gebaut nur aus
// Basaltziegeln, Basaltziegelstufen und Basaltziegeltreppen. Innen ein Labyrinth aus 4 Blöcke breiten Gängen (nicht zu verwinkelt:
// einige Querverbindungen), am Ende eine große, hohe Halle mit Pfeilern, in der der Basaltkönig wartet.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "Chunk.h"
#include "SulfurDepth.h"

namespace fortress {
constexpr int REG = 704;          // Rasterfeld: höchstens eine Festung
constexpr int CELL = 4;           // Labyrinthzelle: 3 Blöcke Gang und 1 Block Wand (ab 1.87, vorher 4 + 1)
constexpr int CH = 4;             // Ganghöhe (Luft über dem Boden, ab 1.87 4 statt 5)
constexpr int HH = 10;            // Höhe der Halle über ihrem Boden
constexpr int MARGIN = 30;        // Platz um den Grundriss (Türme, Torhaus, Weg)
constexpr uint8_t KEEP = 255;     // im Puffer: Gelände bleibt

inline uint32_t mix(uint32_t a, uint32_t b) { a ^= b + 0x9E3779B9u + (a << 6) + (a >> 2); a ^= a >> 15; a *= 0x2C1B3C6Du; a ^= a >> 12; a *= 0x297A2D39u; a ^= a >> 15; return a; }
inline int floorDiv(int a, int b) { int q = a / b; if ((a % b != 0) && ((a < 0) != (b < 0))) --q; return q; }

struct Site { bool ok = false; int rx = 0, rz = 0, cx = 0, cz = 0; uint32_t seed = 0; };
inline Site siteOf(uint32_t s, int rx, int rz) {
    Site st; st.rx = rx; st.rz = rz;
    const uint32_t h = mix(mix(s ^ 0xF0F7E55u, uint32_t(rx)), uint32_t(rz) * 0x85EBCA6Bu);
    if ((h & 1023u) > 570u) return st;  // gut die Hälfte der Felder
    st.cx = rx * REG + 120 + int((h >> 10) % uint32_t(REG - 240));
    st.cz = rz * REG + 120 + int(mix(h, 77u) % uint32_t(REG - 240));
    if (st.cx < sulfur::SD_X0 + sulfur::SD_WALL + 100 || st.cx > sulfur::SD_X1 - sulfur::SD_WALL - 100) return st;
    const float dpx = float(st.cx - sulfur::SD_PORTAL_X), dpz = float(st.cz - sulfur::SD_PORTAL_Z);
    if (dpx * dpx + dpz * dpz < 300.f * 300.f) return st;  // nicht gleich beim Schwefelloch: man soll danach suchen
    st.seed = mix(h, 0xB055u);
    st.ok = true;
    return st;
}

struct Layout {
    Site site;
    int x0 = 0, z0 = 0, fy = 0, nx = 0, nz = 0, W = 0, D = 0;
    int gateSide = 0, gateCell = 0;
    int hx0 = 0, hz0 = 0, hw = 0, hd = 0;      // Halle in Zellen
    int hallY = 0;
    std::vector<std::array<int, 4>> lowStairs;  // ab 1.94 zweite Treppenreihe vor Durchgängen über zwei Ebenen (x, y, z, Richtung)                              // ab 1.87 Standhöhe auf dem Podest der Halle
    std::vector<std::array<int, 6>> towerInfo;  // ab 1.87 Türme: Mitte x, z, halbe Breite, Boden, Dach, Ringfeld der Tür (für Prüfungen)
    int hallX = 0, hallZ = 0, hallX0 = 0, hallX1 = 0, hallZ0 = 0, hallZ1 = 0;  // Weltkoordinaten (Innenraum)
    // Puffer (Weltkoordinaten bx0.., by0.., bz0..)
    int bx0 = 0, by0 = 0, bz0 = 0, BW = 0, BH = 0, BD = 0;
    std::vector<uint8_t> blk, meta, soft;      // soft: nur in Luft, Sud, Nebel oder Kristall setzen
    std::vector<int16_t> found;                // je Spalte: darunter bis zum Grund mit Ziegeln auffüllen (-1 = nein)
    std::vector<uint8_t> clearUp;              // je Spalte: über dem Puffer alles entfernen
    int64_t key() const { return (int64_t(site.rx) << 32) ^ int64_t(uint32_t(site.rz)); }
    size_t idx(int x, int y, int z) const { return (size_t(y - by0) * size_t(BD) + size_t(z - bz0)) * size_t(BW) + size_t(x - bx0); }
    bool inBuf(int x, int y, int z) const { return x >= bx0 && x < bx0 + BW && z >= bz0 && z < bz0 + BD && y >= by0 && y < by0 + BH; }
    size_t col(int x, int z) const { return size_t(z - bz0) * size_t(BW) + size_t(x - bx0); }
};

// Basaltziegel, Basaltziegelstufe (unten bzw. oben) und Basaltziegeltreppe (hohe Seite d: 0 -z, 1 +x, 2 +z, 3 -x; up = umgedreht)
constexpr uint8_t BRICK = BASALT_BRICK_B;
inline uint8_t slabMeta(bool top) { return uint8_t(SLAB_ALT_BIT | (top ? 1 : 0)); }
// ab 1.87 Metallgitter in der Mitte des Blocks, entlang der Mauer (alongX: Mauer verläuft entlang X)
inline uint8_t barsBlock(bool alongX) { return paneBlockFor(alongX ? PANE_MX : PANE_MZ); }
constexpr uint8_t BARS_META = uint8_t(PANE_MAT_BARS << 4);
inline uint8_t stairMeta(int d, bool up) { return uint8_t((d & 3) | STAIR_ALT_BIT | (up ? STAIR_UP_BIT : 0)); }
// Schwefelkristall: 0 Boden, 1 Decke, 2 + d an der Wand in Richtung d
inline uint8_t crystalMeta(int face) { return uint8_t(face); }

// ab 1.87 überarbeitet: schmalere, niedrigere Gänge (3 breit, 4 hoch) auf zwei Ebenen mit Stufen dazwischen, die Halle noch eine
// Ebene höher mit einem Podest, Fenster in Augenhöhe mit Metallgittern, Strebepfeiler und ein Gesims aus
// Treppen an den Außenmauern, Stufen auf den Dachkanten, hohle Türme mit Wendeltreppe bis aufs Dach, Schwefelkristalle als Licht,
// das Tor auf der Seite mit dem tiefsten Gelände und ein immer freier Weg davor.
inline std::shared_ptr<Layout> build(const sulfur::Gen& g, const Site& st) {
    auto L = std::make_shared<Layout>();
    L->site = st;
    uint32_t r = st.seed;
    auto rnd = [&]() { r = mix(r, 0x51u); return float(r & 0xFFFFFFu) / 16777216.f; };
    auto R = [&](int n) { return std::min(n - 1, int(rnd() * float(n))); };
    L->nx = 10 + R(2); L->nz = 10 + R(2);  // ab 1.89 10 oder 11 Zellen je Seite (vorher 8 bis 10), Platz für die größere Halle
    L->W = L->nx * CELL + 1; L->D = L->nz * CELL + 1;
    L->x0 = st.cx - L->W / 2; L->z0 = st.cz - L->D / 2;
    {
        int hs[5] = {g.height(st.cx, st.cz), g.height(L->x0, L->z0), g.height(L->x0 + L->W, L->z0), g.height(L->x0, L->z0 + L->D), g.height(L->x0 + L->W, L->z0 + L->D)};
        std::sort(hs, hs + 5);
        L->fy = std::max(sulfur::SD_POOL_Y + 3, std::min(80, hs[2]));
    }
    const int fy = L->fy, nx = L->nx, nz = L->nz;
    const int X0 = L->x0, Z0 = L->z0, X1 = L->x0 + L->W - 1, Z1 = L->z0 + L->D - 1;
    {   // Tor auf der Seite mit dem tiefsten Gelände davor (dort liegt der Eingang frei)
        float bestH = 1e9f;
        for (int sd = 0; sd < 4; ++sd) {
            float hsum = 0.f;
            for (int k = -1; k <= 1; ++k) {
                const int mx = sd == 1 ? X1 + 16 : (sd == 3 ? X0 - 16 : st.cx + k * 10);
                const int mz = sd == 0 ? Z0 - 16 : (sd == 2 ? Z1 + 16 : st.cz + k * 10);
                hsum += float(g.height(mx, mz));
            }
            hsum += rnd() * 1.5f;
            if (hsum < bestH) { bestH = hsum; L->gateSide = sd; }
        }
    }
    const int along = (L->gateSide & 1) ? nz : nx;
    L->gateCell = 1 + R(along - 2);
    // Halle am anderen Ende: ab 1.88 doppelt so viel Fläche wie bis 1.87; ab 1.89 immer quadratisch, 6 x 6 Zellen
    // (innen 23 x 23 Blöcke statt 23 x 11 bzw. 23 x 15)
    const int hallDeep = 6, hallW = 6;
    if (L->gateSide & 1) { L->hw = hallDeep; L->hd = hallW; } else { L->hw = hallW; L->hd = hallDeep; }
    switch (L->gateSide) {
        case 0: L->hz0 = nz - L->hd; L->hx0 = 1 + R(nx - L->hw - 1); break;
        case 2: L->hz0 = 0;          L->hx0 = 1 + R(nx - L->hw - 1); break;
        case 1: L->hx0 = 0;          L->hz0 = 1 + R(nz - L->hd - 1); break;
        default: L->hx0 = nx - L->hw; L->hz0 = 1 + R(nz - L->hd - 1); break;
    }
    auto inHall = [&](int i, int j) { return i >= L->hx0 && i < L->hx0 + L->hw && j >= L->hz0 && j < L->hz0 + L->hd; };
    // Tiefe vom Tor aus und Ebene der Zelle (vordere Hälfte unten, hintere Hälfte eine Stufe höher)
    const int ndep = (L->gateSide & 1) ? nx : nz;
    auto depth = [&](int i, int j) { switch (L->gateSide) { case 0: return j; case 2: return nz - 1 - j; case 1: return nx - 1 - i; default: return i; } };
    auto lvl = [&](int i, int j) { return depth(i, j) * 2 >= ndep ? 1 : 0; };
    const int hallFloor = fy + 2, hallRoof = hallFloor + HH + 1;
    L->hallY = hallFloor + 2;  // auf dem Podest
    // ----- Labyrinth -----
    std::vector<uint8_t> wallE(size_t(nx * nz), 1), wallS(size_t(nx * nz), 1), seen(size_t(nx * nz), 0);
    auto id = [&](int i, int j) { return size_t(j * nx + i); };
    int gi, gj;
    switch (L->gateSide) { case 0: gi = L->gateCell; gj = 0; break; case 2: gi = L->gateCell; gj = nz - 1; break; case 1: gi = nx - 1; gj = L->gateCell; break; default: gi = 0; gj = L->gateCell; break; }
    {
        std::vector<std::pair<int, int>> stack{{gi, gj}};
        seen[id(gi, gj)] = 1;
        static const int DI[4] = {0, 1, 0, -1}, DJ[4] = {-1, 0, 1, 0};
        while (!stack.empty()) {
            const int i = stack.back().first, j = stack.back().second;
            int opts[4], no = 0;
            for (int d = 0; d < 4; ++d) { const int a = i + DI[d], b = j + DJ[d]; if (a >= 0 && a < nx && b >= 0 && b < nz && !seen[id(a, b)]) opts[no++] = d; }
            if (no == 0) { stack.pop_back(); continue; }
            const int d = opts[R(no)], a = i + DI[d], b = j + DJ[d];
            if (d == 0) wallS[id(i, j - 1)] = 0; else if (d == 2) wallS[id(i, j)] = 0; else if (d == 1) wallE[id(i, j)] = 0; else wallE[id(i - 1, j)] = 0;
            seen[id(a, b)] = 1;
            stack.push_back({a, b});
        }
    }
    for (int j = 0; j < nz; ++j)
        for (int i = 0; i < nx; ++i) {
            if (i + 1 < nx && inHall(i, j) && inHall(i + 1, j)) wallE[id(i, j)] = 0;
            if (j + 1 < nz && inHall(i, j) && inHall(i, j + 1)) wallS[id(i, j)] = 0;
            if (i + 1 < nx && !inHall(i, j) && !inHall(i + 1, j) && rnd() < 0.14f) wallE[id(i, j)] = 0;
            if (j + 1 < nz && !inHall(i, j) && !inHall(i, j + 1) && rnd() < 0.14f) wallS[id(i, j)] = 0;
        }
    // ----- Puffer -----
    L->bx0 = X0 - MARGIN; L->bz0 = Z0 - MARGIN; L->BW = L->W + 2 * MARGIN; L->BD = L->D + 2 * MARGIN;
    L->by0 = fy - 32; L->BH = 32 + hallRoof - fy + 16;
    L->blk.assign(size_t(L->BW) * L->BD * L->BH, KEEP); L->meta.assign(L->blk.size(), 0); L->soft.assign(L->blk.size(), 0);
    L->found.assign(size_t(L->BW) * L->BD, -1); L->clearUp.assign(size_t(L->BW) * L->BD, 0);
    auto set = [&](int x, int y, int z, uint8_t b, uint8_t m = 0, bool soft = false) {
        if (!L->inBuf(x, y, z)) return;
        const size_t k = L->idx(x, y, z);
        L->blk[k] = b; L->meta[k] = m; L->soft[k] = soft ? 1 : 0;
    };
    auto get = [&](int x, int y, int z) -> uint8_t { return L->inBuf(x, y, z) ? L->blk[L->idx(x, y, z)] : KEEP; };
    auto foundAt = [&](int x, int z, int y) { if (x >= L->bx0 && x < L->bx0 + L->BW && z >= L->bz0 && z < L->bz0 + L->BD) { int16_t& f = L->found[L->col(x, z)]; if (f < 0 || y < f) f = int16_t(y); } };
    auto clearCol = [&](int x, int z, int from) {  // über from alles Luft (auch über dem Puffer)
        if (x < L->bx0 || x >= L->bx0 + L->BW || z < L->bz0 || z >= L->bz0 + L->BD) return;
        for (int y = from; y < L->by0 + L->BH; ++y) if (get(x, y, z) == KEEP) set(x, y, z, AIR);
        L->clearUp[L->col(x, z)] = 1;
    };
    // Halle in Weltkoordinaten
    L->hallX0 = X0 + L->hx0 * CELL + 1; L->hallX1 = X0 + (L->hx0 + L->hw) * CELL - 1;
    L->hallZ0 = Z0 + L->hz0 * CELL + 1; L->hallZ1 = Z0 + (L->hz0 + L->hd) * CELL - 1;
    L->hallX = (L->hallX0 + L->hallX1) / 2; L->hallZ = (L->hallZ0 + L->hallZ1) / 2;
    auto inHallXZ = [&](int x, int z) { return x >= L->hallX0 && x <= L->hallX1 && z >= L->hallZ0 && z <= L->hallZ1; };
    auto onHallRim = [&](int x, int z) { return x >= L->hallX0 - 1 && x <= L->hallX1 + 1 && z >= L->hallZ0 - 1 && z <= L->hallZ1 + 1 && !inHallXZ(x, z); };
    // Ebene einer Spalte (Rasterlinien: höchste angrenzende Zelle) und Dachhöhe
    auto colLvl = [&](int x, int z) {
        const int lx = x - X0, lz = z - Z0;
        int iA = lx / CELL, iB = iA, jA = lz / CELL, jB = jA;
        if (lx % CELL == 0) { iA = lx / CELL - 1; iB = lx / CELL; }
        if (lz % CELL == 0) { jA = lz / CELL - 1; jB = lz / CELL; }
        int m = 0;
        for (int i = iA; i <= iB; ++i) for (int j = jA; j <= jB; ++j) if (i >= 0 && i < nx && j >= 0 && j < nz) m = std::max(m, lvl(i, j));
        return m;
    };
    auto roofAt = [&](int x, int z) { return (inHallXZ(x, z) || onHallRim(x, z)) ? hallRoof : fy + colLvl(x, z) + CH + 1; };
    // ----- Grundriss: Böden, Wände, Durchgänge (mit Stufe bei Ebenenwechsel), Decken -----
    // ab 1.94: zwei Ebenen Unterschied (Gang unten, Halle oben) bekommen eine zweite Treppenreihe vor dem Durchgang;
    // vorher stand dort nur ein voller Block unter der oberen Treppe und man kam ohne Bauen nicht hinauf
    struct LowStair { int x, y, z, d; };
    std::vector<LowStair> lowStairs;
    for (int x = X0; x <= X1; ++x)
        for (int z = Z0; z <= Z1; ++z) {
            clearCol(x, z, fy + 1);
            foundAt(x, z, fy);
            const int lx = x - X0, lz = z - Z0, roof = roofAt(x, z);
            if (inHallXZ(x, z)) {
                for (int y = fy; y <= hallFloor; ++y) set(x, y, z, BRICK);
                for (int y = hallFloor + 1; y < hallRoof; ++y) set(x, y, z, AIR);
                set(x, hallRoof, z, BRICK);
                continue;
            }
            const bool vx = lx % CELL == 0, vz = lz % CELL == 0;
            if (!vx && !vz) {  // Zelleninneres
                const int lv = lvl(lx / CELL, lz / CELL);
                for (int y = fy; y <= fy + lv; ++y) set(x, y, z, BRICK);
                for (int y = fy + lv + 1; y < roof; ++y) set(x, y, z, AIR);
                set(x, roof, z, BRICK);
                continue;
            }
            // Rasterlinie: Wand oder Durchgang
            bool open = false; int la = 0, lb = 0, dirHigh = 0;
            if (vx && !vz) {
                const int k = lx / CELL, j = lz / CELL;
                if (k > 0 && k < nx && !wallE[id(k - 1, j)]) { open = true; la = lvl(k - 1, j); lb = lvl(k, j); dirHigh = lb > la ? 1 : 3; if (inHall(k - 1, j) || inHall(k, j)) { la = inHall(k - 1, j) ? 2 : la; lb = inHall(k, j) ? 2 : lb; dirHigh = lb > la ? 1 : 3; } }
            } else if (vz && !vx) {
                const int k = lz / CELL, i = lx / CELL;
                if (k > 0 && k < nz && !wallS[id(i, k - 1)]) { open = true; la = lvl(i, k - 1); lb = lvl(i, k); dirHigh = lb > la ? 2 : 0; if (inHall(i, k - 1) || inHall(i, k)) { la = inHall(i, k - 1) ? 2 : la; lb = inHall(i, k) ? 2 : lb; dirHigh = lb > la ? 2 : 0; } }
            }
            if (onHallRim(x, z) && !open) { for (int y = fy; y <= roof; ++y) set(x, y, z, BRICK); continue; }
            if (!open) { for (int y = fy; y <= roof; ++y) set(x, y, z, BRICK); continue; }
            const int lo = std::min(la, lb), hi = std::max(la, lb);
            for (int y = fy; y <= fy + lo; ++y) set(x, y, z, BRICK);
            int airFrom = fy + lo + 1;
            if (hi > lo) { set(x, fy + hi, z, SPRUCE_STAIRS, stairMeta(dirHigh, false)); for (int y = fy + lo + 1; y < fy + hi; ++y) set(x, y, z, BRICK); airFrom = fy + hi + 1; }
            if (hi - lo >= 2) {  // tiefe Seite: der Nachbarblock gegen die Richtung nach oben
                static const int SX[4] = {0, 1, 0, -1}, SZ[4] = {-1, 0, 1, 0};
                lowStairs.push_back({x - SX[dirHigh], fy + lo + 1, z - SZ[dirHigh], dirHigh});
            }
            const int airTo = fy + lo + CH;  // Durchgang so hoch wie die niedrigere Seite
            for (int y = airFrom; y <= std::max(airTo, airFrom + 2); ++y) set(x, y, z, AIR);
            for (int y = std::max(airTo, airFrom + 2) + 1; y <= roof; ++y) set(x, y, z, BRICK);
        }
    for (const LowStair& s : lowStairs) { L->lowStairs.push_back({s.x, s.y, s.z, s.d}); set(s.x, s.y, s.z, SPRUCE_STAIRS, stairMeta(s.d, false)); for (int y = s.y + 1; y <= s.y + 2; ++y) if (get(s.x, y, s.z) != AIR) set(s.x, y, s.z, AIR); }
    // Bögen in Durchgängen gleicher Höhe, Kristalle an der Decke, Bänke und Bodenkristalle in Sackgassen
    for (int j = 0; j < nz; ++j)
        for (int i = 0; i < nx; ++i) {
            if (inHall(i, j)) continue;
            const int lv = lvl(i, j), top = fy + lv + CH;
            if (i + 1 < nx && !wallE[id(i, j)] && !inHall(i + 1, j) && lvl(i + 1, j) == lv) {
                const int x = X0 + (i + 1) * CELL, zA = Z0 + j * CELL + 1, zB = zA + CELL - 2;
                set(x, top, zA, SPRUCE_STAIRS, stairMeta(0, true)); set(x, top, zB, SPRUCE_STAIRS, stairMeta(2, true));
            }
            if (j + 1 < nz && !wallS[id(i, j)] && !inHall(i, j + 1) && lvl(i, j + 1) == lv) {
                const int z = Z0 + (j + 1) * CELL, xA = X0 + i * CELL + 1, xB = xA + CELL - 2;
                set(xA, top, z, SPRUCE_STAIRS, stairMeta(3, true)); set(xB, top, z, SPRUCE_STAIRS, stairMeta(1, true));
            }
            const int cxm = X0 + i * CELL + 2, czm = Z0 + j * CELL + 2;
            if ((i + j) % 2 == 0 || rnd() < 0.3f) set(cxm, top, czm, SULFUR_CRYSTAL_B, crystalMeta(1));  // Licht
            const int walls = (j == 0 || wallS[id(i, j - 1)]) + (j == nz - 1 || wallS[id(i, j)]) + (i == 0 || wallE[id(i - 1, j)]) + (i == nx - 1 || wallE[id(i, j)]);
            if (walls == 3 && !(i == gi && j == gj)) {
                // Bank aus Treppen an einer geschlossenen Wand, daneben ein Kristall
                const int fl = fy + lv + 1;
                if (j == 0 || wallS[id(i, j - 1)]) { set(cxm - 1, fl, czm - 1, SPRUCE_STAIRS, stairMeta(0, false)); set(cxm, fl, czm - 1, SPRUCE_STAIRS, stairMeta(0, false)); set(cxm + 1, fl, czm - 1, SULFUR_CRYSTAL_B, crystalMeta(0)); }
                else if (j == nz - 1 || wallS[id(i, j)]) { set(cxm - 1, fl, czm + 1, SPRUCE_STAIRS, stairMeta(2, false)); set(cxm, fl, czm + 1, SPRUCE_STAIRS, stairMeta(2, false)); set(cxm + 1, fl, czm + 1, SULFUR_CRYSTAL_B, crystalMeta(0)); }
                else set(cxm, fl, czm, SULFUR_CRYSTAL_B, crystalMeta(0));
            }
        }
    // ----- Halle: Podest in der Mitte, Pfeiler mit Fuß und Kapitell aus Treppen, Kristalle, Oberlichter, Fenster -----
    {
        for (int x = L->hallX - 1; x <= L->hallX + 1; ++x) for (int z = L->hallZ - 1; z <= L->hallZ + 1; ++z) set(x, hallFloor + 1, z, BRICK);
        for (int x = L->hallX - 2; x <= L->hallX + 2; ++x)
            for (int z = L->hallZ - 2; z <= L->hallZ + 2; ++z) {
                const int ax = x - L->hallX, az = z - L->hallZ;
                if (std::max(std::abs(ax), std::abs(az)) != 2) continue;
                if (std::abs(ax) == 2 && std::abs(az) == 2) { set(x, hallFloor + 1, z, PALM_PLANK_SLAB, slabMeta(false)); continue; }
                const int d = std::abs(ax) == 2 ? (ax > 0 ? 3 : 1) : (az > 0 ? 0 : 2);  // hohe Seite zur Mitte
                set(x, hallFloor + 1, z, SPRUCE_STAIRS, stairMeta(d, false));
            }
        // Pfeiler: auf der kurzen Seite nah an der Wand, auf der langen Seite (ab 1.88, 23 Blöcke) etwa auf einem Viertel
        auto pil = [](int span) { return span >= 20 ? span / 4 + 1 : std::max(3, span / 2 - 1); };
        const int ix = pil(L->hallX1 - L->hallX0), iz = pil(L->hallZ1 - L->hallZ0);
        static const int V[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2) {
                const int px = L->hallX + sx * ix, pz = L->hallZ + sz * iz;
                for (int y = hallFloor + 1; y < hallRoof; ++y) set(px, y, pz, BRICK);
                for (int d = 0; d < 4; ++d) {
                    const int qx = px + V[d][0], qz = pz + V[d][1];
                    if (!inHallXZ(qx, qz)) continue;
                    set(qx, hallFloor + 1, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, false));
                    set(qx, hallRoof - 1, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, true));
                }
                // Kristall an der zur Mitte gewandten Seite
                const int cdx = -sx, cdz = -sz;
                set(px + cdx, hallFloor + 5, pz, SULFUR_CRYSTAL_B, uint8_t(2 + (cdx > 0 ? 3 : 1)));
                set(px, hallFloor + 5, pz + cdz, SULFUR_CRYSTAL_B, uint8_t(2 + (cdz > 0 ? 0 : 2)));
            }
        for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) set(L->hallX + sx * 2, hallRoof - 1, L->hallZ + sz * 2, SULFUR_CRYSTAL_B, crystalMeta(1));
        for (int sx = -1; sx <= 1; sx += 2) set(L->hallX + sx * (ix + 1), hallRoof, L->hallZ, AIR);  // zwei Oberlichter
    }
    // ----- Außen: Fenster in Augenhöhe, Strebepfeiler, Gesims, Zinnen, Stufen an Dachkanten -----
    auto outward = [&](int x, int z, int& dx, int& dz) { dx = x == X0 ? -1 : (x == X1 ? 1 : 0); dz = z == Z0 ? -1 : (z == Z1 ? 1 : 0); };
    const int crenP = 2 + R(2);
    std::vector<uint8_t> reserved(size_t(L->BW) * L->BD, 0);  // Spalten, an denen später Türme oder das Torhaus stehen
    auto reserve = [&](int x0, int z0, int x1, int z1) { for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) if (x >= L->bx0 && x < L->bx0 + L->BW && z >= L->bz0 && z < L->bz0 + L->BD) reserved[L->col(x, z)] = 1; };
    auto isRes = [&](int x, int z) { return x >= L->bx0 && x < L->bx0 + L->BW && z >= L->bz0 && z < L->bz0 + L->BD && reserved[L->col(x, z)]; };
    // Türme: Lage vorab festlegen (Seitentürme an Zellen nahe den Ecken, ein hoher an der Halle, zwei am Tor)
    struct Tower { int cx, cz, half, floor, top, doorX, doorZ, doorD; };
    std::vector<Tower> towers;
    auto addSideTower = [&](int side, int cell, int half, int top) {
        const int c = (side & 1) ? Z0 + cell * CELL + 2 : X0 + cell * CELL + 2;
        Tower t;
        t.half = half;
        // doorD: von der Tür in den Turm hinein
        if (side == 0) { t.cx = c; t.cz = Z0 - half; t.doorX = c; t.doorZ = Z0; t.doorD = 0; }
        else if (side == 2) { t.cx = c; t.cz = Z1 + half; t.doorX = c; t.doorZ = Z1; t.doorD = 2; }
        else if (side == 1) { t.cx = X1 + half; t.cz = c; t.doorX = X1; t.doorZ = c; t.doorD = 1; }
        else { t.cx = X0 - half; t.cz = c; t.doorX = X0; t.doorZ = c; t.doorD = 3; }
        const int i = (side & 1) ? (side == 1 ? nx - 1 : 0) : cell, j = (side & 1) ? cell : (side == 0 ? 0 : nz - 1);
        t.floor = inHall(i, j) ? hallFloor : fy + lvl(i, j);
        t.top = top;
        towers.push_back(t);
        reserve(t.cx - t.half - 1, t.cz - t.half - 1, t.cx + t.half + 1, t.cz + t.half + 1);
    };
    {
        const int sA = (L->gateSide + 1) & 3, sB = (L->gateSide + 3) & 3, sH = (L->gateSide + 2) & 3;
        auto nAlong = [&](int sd) { return (sd & 1) ? nz : nx; };
        const int baseH = fy + CH + 8 + R(4);
        addSideTower(sA, 0, 3, baseH + R(4));
        addSideTower(sA, nAlong(sA) - 1, 3, baseH + R(4));
        if (rnd() < 0.6f) addSideTower(sB, 1 + R(nAlong(sB) - 2), 2, fy + CH + 6 + R(4));
        else { addSideTower(sB, 0, 3, baseH + R(4)); addSideTower(sB, nAlong(sB) - 1, 3, baseH + R(4)); }
        // hoher Turm an der Halle (Tür aus der Halle)
        const int hc = (sH & 1) ? (L->hz0 + L->hd / 2) : (L->hx0 + L->hw / 2);
        addSideTower(sH, hc, 3, hallRoof + 7 + R(4));
    }
    // Gatehouse-Geometrie
    int ox, oz, gdx, gdz;
    if (L->gateSide == 0) { ox = X0 + gi * CELL + 1; oz = Z0; gdx = 0; gdz = -1; }
    else if (L->gateSide == 2) { ox = X0 + gi * CELL + 1; oz = Z1; gdx = 0; gdz = 1; }
    else if (L->gateSide == 1) { ox = X1; oz = Z0 + gj * CELL + 1; gdx = 1; gdz = 0; }
    else { ox = X0; oz = Z0 + gj * CELL + 1; gdx = -1; gdz = 0; }
    const int gax = gdz != 0 ? 1 : 0, gaz = gdx != 0 ? 1 : 0;  // entlang der Wand
    reserve(std::min(ox - gax * 4, ox + gax * 6 + gdx * 5) - 1, std::min(oz - gaz * 4, oz + gaz * 6 + gdz * 5) - 1, std::max(ox - gax * 4, ox + gax * 6 + gdx * 5) + 1, std::max(oz - gaz * 4, oz + gaz * 6 + gdz * 5) + 1);
    for (int x = X0; x <= X1; ++x)
        for (int z = Z0; z <= Z1; ++z) {
            if (x != X0 && x != X1 && z != Z0 && z != Z1) continue;
            const int roof = roofAt(x, z);
            int dx, dz; outward(x, z, dx, dz);
            // Zinnen
            set(x, roof + 1, z, ((x + z) % crenP == 0) ? BRICK : uint8_t(PALM_PLANK_SLAB), ((x + z) % crenP == 0) ? 0 : slabMeta(false));
            const bool corner = (x == X0 || x == X1) && (z == Z0 || z == Z1);
            if (corner) continue;
            const int ex = x + dx, ez = z + dz;
            if (isRes(ex, ez)) continue;
            const int lx = x - X0, lz = z - Z0;
            const bool grid = (dx != 0) ? (lz % CELL == 0) : (lx % CELL == 0);
            clearCol(ex, ez, fy + 1);
            if (grid) {  // Strebepfeiler mit schräger Kappe
                for (int y = fy; y <= roof - 2; ++y) set(ex, y, ez, BRICK);
                const int dIn = dx != 0 ? (dx > 0 ? 3 : 1) : (dz > 0 ? 0 : 2);
                set(ex, roof - 1, ez, SPRUCE_STAIRS, stairMeta(dIn, false));
                foundAt(ex, ez, fy);
            } else {
                // Gesims: umgedrehte Treppe unter dem Dachrand
                const int dIn = dx != 0 ? (dx > 0 ? 3 : 1) : (dz > 0 ? 0 : 2);
                set(ex, roof, ez, SPRUCE_STAIRS, stairMeta(dIn, true));
                // Fenster in Augenhöhe in der Mitte jeder Zelle: zwei Blöcke hoch, mit Metallgittern verschlossen (ab 1.87)
                const uint8_t bars = barsBlock(dx == 0);
                const bool mid = (dx != 0) ? (lz % CELL == 2) : (lx % CELL == 2);
                if (mid && !onHallRim(x, z)) {
                    const int i = std::min(nx - 1, lx / CELL), j = std::min(nz - 1, lz / CELL);
                    const int a = fy + lvl(i, j) + 2;
                    set(x, a, z, bars, BARS_META); set(x, a + 1, z, bars, BARS_META);
                }
                if (onHallRim(x, z) && ((dx != 0 ? lz : lx) % 3 == 1)) {
                    for (int a : {hallFloor + 3, hallFloor + 7}) { set(x, a, z, bars, BARS_META); set(x, a + 1, z, bars, BARS_META); }
                }
            }
        }
    // Hallenwände außen über dem Gangdach: Zinnen, Gesims; Dachkanten zwischen den Ebenen bekommen Stufen
    for (int x = L->hallX0 - 1; x <= L->hallX1 + 1; ++x)
        for (int z = L->hallZ0 - 1; z <= L->hallZ1 + 1; ++z) {
            if (!onHallRim(x, z)) continue;
            set(x, hallRoof + 1, z, ((x + z) % crenP == 0) ? BRICK : uint8_t(PALM_PLANK_SLAB), ((x + z) % crenP == 0) ? 0 : slabMeta(false));
            static const int V4[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
            for (int d = 0; d < 4; ++d) {
                const int qx = x + V4[d][0], qz = z + V4[d][1];
                if (qx < X0 || qx > X1 || qz < Z0 || qz > Z1 || inHallXZ(qx, qz) || onHallRim(qx, qz)) continue;
                set(qx, hallRoof, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, true));  // Gesims über dem Gangdach
                set(qx, roofAt(qx, qz) + 1, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, false));  // Stufe am Fuß der Hallenwand
            }
        }
    for (int x = X0 + 1; x < X1; ++x)
        for (int z = Z0 + 1; z < Z1; ++z) {
            if (inHallXZ(x, z) || onHallRim(x, z)) continue;
            const int rA = roofAt(x, z);
            static const int V4[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
            for (int d = 0; d < 4; ++d) {
                const int qx = x + V4[d][0], qz = z + V4[d][1];
                if (inHallXZ(qx, qz) || onHallRim(qx, qz)) continue;
                if (roofAt(qx, qz) == rA + 1 && get(x, rA + 1, z) == AIR) { set(x, rA + 1, z, SPRUCE_STAIRS, stairMeta(d, false)); break; }
            }
        }
    // ----- hohle Türme mit Wendeltreppe aus Basaltziegeltreppen bis aufs Dach -----
    auto buildTower = [&](const Tower& t) {
        const int h = t.half;
        // Ring der Innenfläche (Abstand h - 1 von der Mitte), im Uhrzeigersinn, beginnend an der Tür
        std::vector<std::pair<int, int>> ring;
        const int a = h - 1;
        for (int k = -a; k < a; ++k) ring.push_back({k, -a});
        for (int k = -a; k < a; ++k) ring.push_back({a, k});
        for (int k = a; k > -a; --k) ring.push_back({k, a});
        for (int k = a; k > -a; --k) ring.push_back({-a, k});
        const int n = int(ring.size());
        static const int V[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        const int rdx = t.doorX + V[t.doorD][0] - t.cx, rdz = t.doorZ + V[t.doorD][1] - t.cz;  // Ringfeld hinter der Tür
        int start = 0;
        for (int k = 0; k < n; ++k) if (ring[size_t(k)].first == rdx && ring[size_t(k)].second == rdz) start = k;
        L->towerInfo.push_back({t.cx, t.cz, h, t.floor, t.top, start});
        for (int x = t.cx - h; x <= t.cx + h; ++x)
            for (int z = t.cz - h; z <= t.cz + h; ++z) {
                clearCol(x, z, fy + 1);
                foundAt(x, z, fy);
                const int ax = std::abs(x - t.cx), az = std::abs(z - t.cz);
                const bool wall = ax == h || az == h, core = ax < a && az < a;
                for (int y = fy; y <= t.floor; ++y) set(x, y, z, BRICK);
                for (int y = t.floor + 1; y < t.top; ++y) set(x, y, z, (wall || core) ? BRICK : uint8_t(AIR));
                set(x, t.top, z, BRICK);
                if (wall) set(x, t.top + 1, z, ((x + z) & 1) ? BRICK : uint8_t(PALM_PLANK_SLAB), ((x + z) & 1) ? 0 : slabMeta(false));
                // Schießscharten: zwei Blöcke hoch, mit Metallgittern verschlossen (ab 1.87)
                if (wall && (ax == 0 || az == 0) && !(x == t.doorX && z == t.doorZ))
                    for (int y = t.floor + 4; y < t.top - 1; y += 5) { set(x, y, z, barsBlock(ax == 0), BARS_META); set(x, y + 1, z, barsBlock(ax == 0), BARS_META); }
            }
        // Gesims unter den Zinnen
        for (int x = t.cx - h - 1; x <= t.cx + h + 1; ++x)
            for (int z = t.cz - h - 1; z <= t.cz + h + 1; ++z) {
                const int ax = std::abs(x - t.cx), az = std::abs(z - t.cz);
                if (std::max(ax, az) != h + 1 || (ax == h + 1 && az == h + 1)) continue;
                // ab 1.89 ringsum (vorher fehlte die Seite über der Festung); nur wo dort noch nichts gebaut ist
                if (const uint8_t cur = get(x, t.top, z); cur != KEEP && cur != AIR) continue;
                bool inOther = false;  // nie in einen Nachbarturm hinein (dort ist die Luft die Öffnung über seiner Treppe)
                for (const Tower& o : towers) if (&o != &t && std::abs(x - o.cx) <= o.half && std::abs(z - o.cz) <= o.half) inOther = true;
                if (inOther) continue;
                const int d = ax == h + 1 ? (x > t.cx ? 3 : 1) : (z > t.cz ? 0 : 2);
                set(x, t.top, z, SPRUCE_STAIRS, stairMeta(d, true));
            }
        // Tür (zwei Blöcke hoch)
        set(t.doorX, t.floor + 1, t.doorZ, AIR); set(t.doorX, t.floor + 2, t.doorZ, AIR);
        // Wendeltreppe: jede Stufe einen Block höher, hohe Seite in Laufrichtung; oben Öffnungen im Dach über den letzten Stufen
        const int K = t.top - t.floor;
        for (int k = 1; k <= K; ++k) {
            const auto& c = ring[size_t((start + k) % n)];
            const auto& nx2 = ring[size_t((start + k + 1) % n)];
            const int ddx = nx2.first - c.first, ddz = nx2.second - c.second;
            const int d = ddz < 0 ? 0 : (ddx > 0 ? 1 : (ddz > 0 ? 2 : 3));
            const int y = t.floor + k;
            set(t.cx + c.first, y, t.cz + c.second, SPRUCE_STAIRS, stairMeta(d, false));
            if (k >= K - 3) for (int yy = y + 1; yy <= t.top + 1; ++yy) set(t.cx + c.first, yy, t.cz + c.second, AIR);
            if (k % 5 == 2 && k < K - 3 && y + 3 < t.top) {  // Kristall an der Mittelsäule über der Stufe (ab 1.89 nur unter dem Dach, nicht über den Dachöffnungen)
                const int sx = c.first == a ? -1 : (c.first == -a ? 1 : 0), sz = c.second == a ? -1 : (c.second == -a ? 1 : 0);
                const int dToCore = sx > 0 ? 1 : (sx < 0 ? 3 : (sz > 0 ? 2 : 0));
                if (sx == 0 || sz == 0) set(t.cx + c.first, y + 3, t.cz + c.second, SULFUR_CRYSTAL_B, uint8_t(2 + dToCore));
            }
        }
    };
    for (const Tower& t : towers) buildTower(t);
    // ----- Tor mit Torhaus (zwei hohle Türme) und einem Weg, der dem Gelände folgt und immer frei bleibt -----
    {
        for (int k = 0; k < 3; ++k) for (int y = fy + 1; y <= fy + CH; ++y) set(ox + gax * k, y, oz + gaz * k, AIR);
        set(ox, fy + CH, oz, SPRUCE_STAIRS, stairMeta(gax ? 3 : 0, true));
        set(ox + gax * 2, fy + CH, oz + gaz * 2, SPRUCE_STAIRS, stairMeta(gax ? 1 : 2, true));
        const int th = fy + CH + 8 + R(4);
        // Durchgang durch das Torhaus (4 tief)
        for (int k = -1; k <= 3; ++k)
            for (int t = 1; t <= 4; ++t) {
                const int x = ox + gax * k + gdx * t, z = oz + gaz * k + gdz * t;
                clearCol(x, z, fy + 1);
                const bool open = k >= 0 && k <= 2;
                for (int y = fy; y <= th - 2; ++y) set(x, y, z, open && y > fy && y <= fy + CH ? uint8_t(AIR) : BRICK);
                foundAt(x, z, fy);
                set(x, th - 1, z, (k + t) % 2 ? BRICK : uint8_t(PALM_PLANK_SLAB), (k + t) % 2 ? 0 : slabMeta(false));
                if (open && t == 4 && k != 1) set(x, fy + CH, z, SPRUCE_STAIRS, stairMeta(gax ? (k == 0 ? 3 : 1) : (k == 0 ? 0 : 2), true));
            }
        // zwei Kristalle neben der Öffnung außen (wie Laternen)
        {
            const int x = ox + gdx * 5, z = oz + gdz * 5;
            const int dBack = gdx != 0 ? (gdx > 0 ? 3 : 1) : (gdz > 0 ? 0 : 2);
            set(x - gax, fy + 3, z - gaz, SULFUR_CRYSTAL_B, uint8_t(2 + dBack));
            set(x + gax * 3, fy + 3, z + gaz * 3, SULFUR_CRYSTAL_B, uint8_t(2 + dBack));
            (void)x; (void)z;
        }
        // Tortürme (hohl, Tür vom Durchgang aus)
        {
            Tower a; a.half = 2; a.floor = fy; a.top = th + 1;
            a.cx = ox - gax * 3 + gdx * 2; a.cz = oz - gaz * 3 + gdz * 2;
            a.doorX = ox - gax * 1 + gdx * 2; a.doorZ = oz - gaz * 1 + gdz * 2; a.doorD = gax ? 3 : 0;
            buildTower(a);
            Tower b = a;
            b.cx = ox + gax * 5 + gdx * 2; b.cz = oz + gaz * 5 + gdz * 2;
            b.doorX = ox + gax * 3 + gdx * 2; b.doorZ = oz + gaz * 3 + gdz * 2; b.doorD = gax ? 1 : 2;
            buildTower(b);
            for (int t = 1; t <= 4; ++t) for (int k : {-1, 3}) { (void)k; }
            // Türen in die Tortürme liegen in der Durchgangswand: dort frei machen
            set(a.doorX, fy + 1, a.doorZ, AIR); set(a.doorX, fy + 2, a.doorZ, AIR);
            set(b.doorX, fy + 1, b.doorZ, AIR); set(b.doorX, fy + 2, b.doorZ, AIR);
        }
        // Weg: Absatz, dann Treppen hinab bis zum Gelände; liegt das Gelände höher, ein ebener Hohlweg hindurch
        const int hi = gdx != 0 ? (gdx > 0 ? 3 : 1) : (gdz > 0 ? 0 : 2);
        int y = fy;
        for (int t = 5; t <= MARGIN - 2; ++t) {
            const int cx2 = ox + gax + gdx * t, cz2 = oz + gaz + gdz * t;
            const int hg = g.height(cx2, cz2);
            bool stair = false;
            if (t > 6) {
                if (hg >= y - 1 && hg <= y + 1 && t > 7) break;  // Gelände erreicht
                if (hg < y) { --y; stair = true; }
            }
            for (int k = -1; k <= 3; ++k) {
                const int x = ox + gax * k + gdx * t, z = oz + gaz * k + gdz * t;
                const bool rail = k == -1 || k == 3;
                clearCol(x, z, y + 1);
                // ab 1.89 bleibt Gebautes hoch über dem Weg stehen (das Gesims der Tortürme ragt über den ersten Absatz)
                for (int yy = y + 1; yy < L->by0 + L->BH; ++yy) if (yy <= y + 4 || get(x, yy, z) == KEEP) set(x, yy, z, AIR);
                if (rail) { set(x, y, z, BRICK); set(x, y + 1, z, (t == 5) ? uint8_t(SULFUR_CRYSTAL_B) : uint8_t(PALM_PLANK_SLAB), (t == 5) ? crystalMeta(0) : slabMeta(false)); }
                else set(x, y, z, stair ? uint8_t(SPRUCE_STAIRS) : BRICK, stair ? stairMeta(hi, false) : 0);
                foundAt(x, z, y);
            }
            if (y <= sulfur::SD_POOL_Y - 2) break;
        }
    }
    return L;
}

// Layout zwischenspeichern (je Thread; die Chunks einer Festung fragen alle dasselbe)
inline std::shared_ptr<Layout> layoutOf(const sulfur::Gen& g, const Site& st) {
    static thread_local std::unordered_map<int64_t, std::shared_ptr<Layout>> cache;
    const int64_t k = (int64_t(st.rx) << 32) ^ int64_t(uint32_t(st.rz)) ^ (int64_t(g.s) << 20);
    auto it = cache.find(k);
    if (it != cache.end()) return it->second;
    if (cache.size() > 3) cache.clear();
    auto L = build(g, st);
    cache.emplace(k, L);
    return L;
}
inline Site siteAt(uint32_t s, int x, int z) { return siteOf(s, floorDiv(x, REG), floorDiv(z, REG)); }
// grobe Ausdehnung um die Mitte (ohne Layout): reicht, um Chunks ohne Festung schnell auszusortieren
constexpr int MAX_EXT = (11 * CELL + 1) / 2 + MARGIN + 2;  // ab 1.89 bis 11 Zellen

// Festung in einen Chunk der Schwefeltiefe eintragen. get(lx,y,lz), put(lx,y,lz,b,m) in Chunk-Koordinaten.
template <class Get, class Put, class GetMeta>
inline void apply(const sulfur::Gen& g, int ox, int oz, int H, const Get& get, const Put& put, const GetMeta& getMeta) {
    const Site st = siteAt(g.s, ox + 8, oz + 8);
    if (!st.ok) return;
    if (ox + 15 < st.cx - MAX_EXT || ox > st.cx + MAX_EXT || oz + 15 < st.cz - MAX_EXT || oz > st.cz + MAX_EXT) return;
    const auto L = layoutOf(g, st);
    for (int lx = 0; lx < 16; ++lx)
        for (int lz = 0; lz < 16; ++lz) {
            const int x = ox + lx, z = oz + lz;
            if (x < L->bx0 || x >= L->bx0 + L->BW || z < L->bz0 || z >= L->bz0 + L->BD) continue;
            const size_t c = L->col(x, z);
            if (L->clearUp[c]) for (int y = L->by0 + L->BH; y < H; ++y) put(lx, y, lz, AIR, 0);
            for (int y = L->by0; y < L->by0 + L->BH && y < H; ++y) {
                if (y < 1) continue;
                const size_t k = L->idx(x, y, z);
                const uint8_t b = L->blk[k];
                if (b == KEEP) continue;
                if (L->soft[k]) {
                    const uint8_t cur = get(lx, y, lz);
                    if (cur != AIR && cur != SUD && cur != SULFUR_MIST_B && cur != SULFUR_CRYSTAL_B && !isCrossPlant(cur)) continue;
                }
                put(lx, y, lz, b, L->meta[k]);
            }
            if (L->found[c] >= 0) {  // Fundament: bis zum festen Grund mit Ziegeln auffüllen
                for (int y = L->found[c] - 1; y >= 1; --y) {
                    const uint8_t cur = get(lx, y, lz);
                    if (cur != AIR && cur != SUD && cur != SULFUR_MIST_B && cur != SULFUR_CRYSTAL_B && !isCrossPlant(cur)) break;
                    put(lx, y, lz, BRICK, 0);
                }
            }
        }
    // ab 1.89: Schwefelkristalle des Geländes, deren Halt (Boden, Decke oder Wand) die Festung entfernt hat, verschwinden auch
    // (sonst schwebten sie in der Luft). Entschieden wird nur nach dem Plan, damit es nicht von der Reihenfolge der Chunks abhängt.
    auto cleared = [&](int x, int y, int z) {
        if (x < L->bx0 || x >= L->bx0 + L->BW || z < L->bz0 || z >= L->bz0 + L->BD) return false;
        if (y >= L->by0 + L->BH) return L->clearUp[L->col(x, z)] != 0;
        if (y < L->by0) return false;
        const uint8_t b = L->blk[L->idx(x, y, z)];
        return b != KEEP && !L->soft[L->idx(x, y, z)] && (b == AIR || isCrossPlant(b) || b == SULFUR_CRYSTAL_B || isPane(b));
    };
    for (int lx = 0; lx < 16; ++lx)
        for (int lz = 0; lz < 16; ++lz) {
            const int x = ox + lx, z = oz + lz;
            if (x < L->bx0 - 1 || x > L->bx0 + L->BW || z < L->bz0 - 1 || z > L->bz0 + L->BD) continue;
            const bool inside = x >= L->bx0 && x < L->bx0 + L->BW && z >= L->bz0 && z < L->bz0 + L->BD;
            for (int y = std::max(1, L->by0 - 1); y < H - 1; ++y) {
                if (get(lx, y, lz) != SULFUR_CRYSTAL_B) continue;
                if (inside && y >= L->by0 && y < L->by0 + L->BH && L->blk[L->idx(x, y, z)] != KEEP) continue;  // von der Festung gesetzt
                const int f = crystalFace(getMeta(lx, y, lz));
                int sx = x, sy = y, sz = z;
                if (f == 0) --sy; else if (f == 1) ++sy; else { int dx, dz; wallDirOffset(f - 2, dx, dz); sx += dx; sz += dz; }
                if (cleared(sx, sy, sz)) put(lx, y, lz, AIR, 0);
            }
        }
}
// Halle der Festung bei (x, z) (für den Basaltkönig)
struct Hall { bool ok = false; int64_t key = 0; int x = 0, y = 0, z = 0, x0 = 0, x1 = 0, z0 = 0, z1 = 0; std::shared_ptr<const Layout> lay; };
inline Hall hallNear(const sulfur::Gen& g, int x, int z) {
    Hall h;
    const Site st = siteAt(g.s, x, z);
    if (!st.ok || std::abs(x - st.cx) > MAX_EXT + 40 || std::abs(z - st.cz) > MAX_EXT + 40) return h;
    const auto L = layoutOf(g, st);
    h.ok = true; h.key = L->key(); h.x = L->hallX; h.y = L->hallY; h.z = L->hallZ;
    h.x0 = L->hallX0; h.x1 = L->hallX1; h.z0 = L->hallZ0; h.z1 = L->hallZ1;
    h.lay = L;
    return h;
}
}  // namespace fortress
