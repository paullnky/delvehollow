#pragma once
// ab 1.85: Basaltfestungen in der Schwefeltiefe. Sehr selten (höchstens eine je 704 x 704 Blöcke, gut die Hälfte der Felder hat
// eine), jede anders: Größe des Labyrinths, Lage von Tor und Halle, Türme und ihre Höhen, Zinnen, Lichtschächte. Gebaut nur aus
// Basaltziegeln, Basaltziegelstufen und Basaltziegeltreppen. Innen ein Labyrinth aus 4 Blöcke breiten Gängen (nicht zu verwinkelt:
// einige Querverbindungen), am Ende eine große, hohe Halle mit Pfeilern, in der der Schluchtwächter wartet.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "Chunk.h"
#include "SulfurDepth.h"

namespace fortress {
constexpr int REG = 704;          // Rasterfeld: höchstens eine Festung
constexpr int CELL = 5;           // Labyrinthzelle: 4 Blöcke Gang und 1 Block Wand
constexpr int CH = 5;             // Ganghöhe (Luft über dem Boden)
constexpr int HH = 12;            // Höhe der Halle
constexpr int MARGIN = 22;        // Platz um den Grundriss (Türme, Torhaus, Treppe)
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
inline uint8_t stairMeta(int d, bool up) { return uint8_t((d & 3) | STAIR_ALT_BIT | (up ? STAIR_UP_BIT : 0)); }

inline std::shared_ptr<Layout> build(const sulfur::Gen& g, const Site& st) {
    auto L = std::make_shared<Layout>();
    L->site = st;
    uint32_t r = st.seed;
    auto rnd = [&]() { r = mix(r, 0x51u); return float(r & 0xFFFFFFu) / 16777216.f; };
    auto R = [&](int n) { return std::min(n - 1, int(rnd() * float(n))); };
    L->nx = 6 + R(3); L->nz = 6 + R(3);
    L->W = L->nx * CELL + 1; L->D = L->nz * CELL + 1;
    L->x0 = st.cx - L->W / 2; L->z0 = st.cz - L->D / 2;
    {   // Bodenhöhe: Gelände in der Mitte und an den Ecken (Mittelwert), mindestens knapp über dem Sud
        int hs[5] = {g.height(st.cx, st.cz), g.height(L->x0, L->z0), g.height(L->x0 + L->W, L->z0), g.height(L->x0, L->z0 + L->D), g.height(L->x0 + L->W, L->z0 + L->D)};
        std::sort(hs, hs + 5);
        L->fy = std::max(sulfur::SD_POOL_Y + 3, std::min(86, hs[2]));
    }
    const int fy = L->fy;
    L->gateSide = R(4);
    const int along = (L->gateSide & 1) ? L->nz : L->nx;  // Zellen entlang der Torseite
    L->gateCell = 1 + R(along - 2);
    // Halle am anderen Ende: 3 x 3 oder 3 x 2 Zellen
    L->hw = 3; L->hd = 3;
    if (rnd() < 0.35f) { if (L->gateSide & 1) L->hw = 2; else L->hd = 2; }
    switch (L->gateSide) {
        case 0: L->hz0 = L->nz - L->hd; L->hx0 = R(L->nx - L->hw + 1); break;           // Tor im Norden -> Halle im Süden
        case 2: L->hz0 = 0;              L->hx0 = R(L->nx - L->hw + 1); break;
        case 1: L->hx0 = 0;              L->hz0 = R(L->nz - L->hd + 1); break;           // Tor im Osten -> Halle im Westen
        default: L->hx0 = L->nx - L->hw; L->hz0 = R(L->nz - L->hd + 1); break;
    }
    auto inHall = [&](int i, int j) { return i >= L->hx0 && i < L->hx0 + L->hw && j >= L->hz0 && j < L->hz0 + L->hd; };
    // ----- Labyrinth: Tiefensuche vom Torfeld aus, danach einige zusätzliche Durchgänge -----
    const int nx = L->nx, nz = L->nz;
    std::vector<uint8_t> wallE(size_t(nx * nz), 1), wallS(size_t(nx * nz), 1), seen(size_t(nx * nz), 0);
    auto id = [&](int i, int j) { return size_t(j * nx + i); };
    int gi, gj;
    switch (L->gateSide) { case 0: gi = L->gateCell; gj = 0; break; case 2: gi = L->gateCell; gj = nz - 1; break; case 1: gi = nx - 1; gj = L->gateCell; break; default: gi = 0; gj = L->gateCell; break; }
    {
        std::vector<std::pair<int, int>> stack{{gi, gj}};
        seen[id(gi, gj)] = 1;
        while (!stack.empty()) {
            const int i = stack.back().first, j = stack.back().second;
            int opts[4], no = 0;
            static const int DI[4] = {0, 1, 0, -1}, DJ[4] = {-1, 0, 1, 0};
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
            if (i + 1 < nx && (inHall(i, j) && inHall(i + 1, j))) wallE[id(i, j)] = 0;  // Halle: ein Raum
            if (j + 1 < nz && (inHall(i, j) && inHall(i, j + 1))) wallS[id(i, j)] = 0;
            if (i + 1 < nx && !inHall(i, j) && !inHall(i + 1, j) && rnd() < 0.12f) wallE[id(i, j)] = 0;  // Querverbindungen
            if (j + 1 < nz && !inHall(i, j) && !inHall(i, j + 1) && rnd() < 0.12f) wallS[id(i, j)] = 0;
        }
    // ----- Puffer -----
    L->bx0 = L->x0 - MARGIN; L->bz0 = L->z0 - MARGIN; L->BW = L->W + 2 * MARGIN; L->BD = L->D + 2 * MARGIN;
    L->by0 = fy - 16; L->BH = std::min(sulfur::SD_POOL_Y + 200, 48);
    L->blk.assign(size_t(L->BW) * L->BD * L->BH, KEEP); L->meta.assign(L->blk.size(), 0); L->soft.assign(L->blk.size(), 0);
    L->found.assign(size_t(L->BW) * L->BD, -1); L->clearUp.assign(size_t(L->BW) * L->BD, 0);
    auto set = [&](int x, int y, int z, uint8_t b, uint8_t m = 0, bool soft = false) {
        if (!L->inBuf(x, y, z)) return;
        const size_t k = L->idx(x, y, z);
        L->blk[k] = b; L->meta[k] = m; L->soft[k] = soft ? 1 : 0;
    };
    auto get = [&](int x, int y, int z) -> uint8_t { return L->inBuf(x, y, z) ? L->blk[L->idx(x, y, z)] : KEEP; };
    auto foundAt = [&](int x, int z, int y) { if (x >= L->bx0 && x < L->bx0 + L->BW && z >= L->bz0 && z < L->bz0 + L->BD) { int16_t& f = L->found[L->col(x, z)]; if (f < 0 || y < f) f = int16_t(y); } };
    auto clearCol = [&](int x, int z) {  // Spalte des Bauwerks: über dem Boden zuerst alles Luft
        if (x < L->bx0 || x >= L->bx0 + L->BW || z < L->bz0 || z >= L->bz0 + L->BD) return;
        for (int y = fy + 1; y < L->by0 + L->BH; ++y) if (get(x, y, z) == KEEP) set(x, y, z, AIR);
        L->clearUp[L->col(x, z)] = 1;
    };
    const int X0 = L->x0, Z0 = L->z0, X1 = L->x0 + L->W - 1, Z1 = L->z0 + L->D - 1;
    for (int x = X0; x <= X1; ++x) for (int z = Z0; z <= Z1; ++z) { clearCol(x, z); set(x, fy, z, BRICK); foundAt(x, z, fy); }
    // Halle (Innenraum in Weltkoordinaten)
    L->hallX0 = X0 + L->hx0 * CELL + 1; L->hallX1 = X0 + (L->hx0 + L->hw) * CELL - 1;
    L->hallZ0 = Z0 + L->hz0 * CELL + 1; L->hallZ1 = Z0 + (L->hz0 + L->hd) * CELL - 1;
    L->hallX = (L->hallX0 + L->hallX1) / 2; L->hallZ = (L->hallZ0 + L->hallZ1) / 2;
    auto inHallXZ = [&](int x, int z) { return x >= L->hallX0 && x <= L->hallX1 && z >= L->hallZ0 && z <= L->hallZ1; };
    auto onHallRim = [&](int x, int z) { return x >= L->hallX0 - 1 && x <= L->hallX1 + 1 && z >= L->hallZ0 - 1 && z <= L->hallZ1 + 1 && !inHallXZ(x, z); };
    // ----- Wände der Gänge (Rasterlinien), Decke, Lichtschächte -----
    for (int x = X0; x <= X1; ++x)
        for (int z = Z0; z <= Z1; ++z) {
            const int lx = x - X0, lz = z - Z0;
            const bool vx = lx % CELL == 0, vz = lz % CELL == 0;
            bool wall = false;
            if (vx && vz) wall = !inHallXZ(x, z);  // Eckpfosten (in der Halle nicht)
            else if (vx) { const int k = lx / CELL, j = lz / CELL; wall = k == 0 || k == nx || wallE[id(k - 1, j)]; }
            else if (vz) { const int k = lz / CELL, i = lx / CELL; wall = k == 0 || k == nz || wallS[id(i, k - 1)]; }
            if (inHallXZ(x, z)) wall = false;
            for (int y = fy + 1; y <= fy + CH; ++y) set(x, y, z, wall ? BRICK : uint8_t(AIR));
            if (!inHallXZ(x, z)) set(x, fy + CH + 1, z, BRICK);  // Decke = Dach der Gänge
        }
    // Durchgänge zwischen Zellen: oben an beiden Seiten eine umgedrehte Treppe (Bogen)
    for (int j = 0; j < nz; ++j)
        for (int i = 0; i < nx; ++i) {
            if (inHall(i, j)) continue;
            if (i + 1 < nx && !wallE[id(i, j)] && !inHall(i + 1, j)) {
                const int x = X0 + (i + 1) * CELL, zA = Z0 + j * CELL + 1, zB = zA + CELL - 2;
                set(x, fy + CH, zA, SPRUCE_STAIRS, stairMeta(0, true)); set(x, fy + CH, zB, SPRUCE_STAIRS, stairMeta(2, true));
            }
            if (j + 1 < nz && !wallS[id(i, j)] && !inHall(i, j + 1)) {
                const int z = Z0 + (j + 1) * CELL, xA = X0 + i * CELL + 1, xB = xA + CELL - 2;
                set(xA, fy + CH, z, SPRUCE_STAIRS, stairMeta(3, true)); set(xB, fy + CH, z, SPRUCE_STAIRS, stairMeta(1, true));
            }
            // Lichtschacht in der Decke
            if (rnd() < 0.40f) set(X0 + i * CELL + 1 + R(CELL - 1), fy + CH + 1, Z0 + j * CELL + 1 + R(CELL - 1), AIR);
            // Sackgasse: eine Bank aus Treppen an der Rückwand
            const int walls = (j == 0 || wallS[id(i, j - 1)]) + (j == nz - 1 || wallS[id(i, j)]) + (i == 0 || wallE[id(i - 1, j)]) + (i == nx - 1 || wallE[id(i, j)]);
            if (walls == 3 && !(i == gi && j == gj) && rnd() < 0.7f) {
                const int bxx = X0 + i * CELL + 1, bzz = Z0 + j * CELL + 1;
                if (j == 0 || wallS[id(i, j - 1)]) { if (!(j > 0 && !wallS[id(i, j - 1)])) for (int k = 1; k <= 2; ++k) set(bxx + k, fy + 1, bzz, SPRUCE_STAIRS, stairMeta(0, false)); }
                else if (j == nz - 1 || wallS[id(i, j)]) for (int k = 1; k <= 2; ++k) set(bxx + k, fy + 1, bzz + 3, SPRUCE_STAIRS, stairMeta(2, false));
            }
        }
    // Zinnen am Rand des Gangdachs
    const int crenP = 2 + R(2);
    for (int x = X0; x <= X1; ++x)
        for (int z = Z0; z <= Z1; ++z) {
            if (x != X0 && x != X1 && z != Z0 && z != Z1) continue;
            const int k = (x - X0) + (z - Z0);
            if (k % crenP == 0) set(x, fy + CH + 2, z, BRICK); else set(x, fy + CH + 2, z, PALM_PLANK_SLAB, slabMeta(false));
        }
    // ----- Halle: hohe Wände, Decke, Fenster, Pfeiler mit Kapitellen, Sockel in der Mitte -----
    for (int x = L->hallX0 - 1; x <= L->hallX1 + 1; ++x)
        for (int z = L->hallZ0 - 1; z <= L->hallZ1 + 1; ++z) {
            const bool rim = onHallRim(x, z);
            for (int y = fy + 1; y <= fy + HH; ++y) {
                if (rim) { if (y > fy + CH || get(x, y, z) == BRICK) set(x, y, z, BRICK); }
                else set(x, y, z, AIR);
            }
            set(x, fy + HH + 1, z, BRICK);
            if (rim) set(x, fy + HH + 2, z, ((x + z) % crenP == 0) ? BRICK : uint8_t(PALM_PLANK_SLAB), ((x + z) % crenP == 0) ? 0 : slabMeta(false));
            // Fenster (schmale Schlitze über dem Gangdach)
            if (rim && ((x + z) % 4 == 0) && !(x == L->hallX0 - 1 && z == L->hallZ0 - 1)) for (int y = fy + CH + 3; y <= fy + CH + 5; ++y) set(x, y, z, AIR);
        }
    {   // Pfeiler
        const int ix = std::max(2, (L->hallX1 - L->hallX0) / 4), iz = std::max(2, (L->hallZ1 - L->hallZ0) / 4);
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2) {
                const int px = L->hallX + sx * ix, pz = L->hallZ + sz * iz;
                for (int y = fy + 1; y <= fy + HH; ++y) set(px, y, pz, BRICK);
                for (int d = 0; d < 4; ++d) {  // Fuß und Kapitell aus Treppen
                    static const int V[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
                    const int qx = px + V[d][0], qz = pz + V[d][1];
                    set(qx, fy + 1, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, false));
                    set(qx, fy + HH, qz, SPRUCE_STAIRS, stairMeta((d + 2) & 3, true));
                }
            }
        // Lichtöffnungen in der Decke der Halle (zwischen den Pfeilern und am Rand)
        for (int sx = -1; sx <= 1; ++sx)
            for (int sz = -1; sz <= 1; ++sz) {
                if (sx == 0 && sz == 0) continue;
                set(L->hallX + sx * (ix + 2) - (sx == 0 ? 1 : 0), fy + HH + 1, L->hallZ + sz * (iz + 2), AIR);
            }
        // Sockel in der Mitte: Ring aus Stufen
        for (int x = L->hallX - 2; x <= L->hallX + 2; ++x)
            for (int z = L->hallZ - 2; z <= L->hallZ + 2; ++z)
                if (std::max(std::abs(x - L->hallX), std::abs(z - L->hallZ)) == 2) set(x, fy + 1, z, PALM_PLANK_SLAB, slabMeta(false));
    }
    // ----- Türme an den Ecken und an den Seiten -----
    auto tower = [&](int cx, int cz, int half, int top) {
        for (int x = cx - half; x <= cx + half; ++x)
            for (int z = cz - half; z <= cz + half; ++z) {
                clearCol(x, z);
                const bool ring = std::abs(x - cx) == half || std::abs(z - cz) == half;
                for (int y = fy; y <= top; ++y) set(x, y, z, BRICK);
                foundAt(x, z, fy);
                if (ring) set(x, top + 1, z, ((x + z) & 1) ? BRICK : uint8_t(PALM_PLANK_SLAB), ((x + z) & 1) ? 0 : slabMeta(false));
                // Schießscharten außen (eine Nische, zwei Blöcke hoch)
                if (ring && (std::abs(x - cx) == half) != (std::abs(z - cz) == half) && (x - cx + z - cz) % 3 == 0 && std::abs(x - cx) + std::abs(z - cz) <= half + 1)
                    for (int y = top - 5; y <= top - 4; ++y) if (y > fy + CH + 1) set(x, y, z, AIR);
            }
        // Ring aus umgedrehten Treppen unter den Zinnen
        for (int x = cx - half - 1; x <= cx + half + 1; ++x)
            for (int z = cz - half - 1; z <= cz + half + 1; ++z) {
                const int ax = std::abs(x - cx), az = std::abs(z - cz);
                if (std::max(ax, az) != half + 1 || (ax == half + 1 && az == half + 1)) continue;
                const int d = ax == half + 1 ? (x > cx ? 3 : 1) : (z > cz ? 0 : 2);
                set(x, top, z, SPRUCE_STAIRS, stairMeta(d, true));
            }
    };
    const int cornerH = fy + 11 + R(5);
    // (außen an den Ecken, damit die Gänge frei bleiben)
    tower(X0 - 3, Z0 - 3, 3, cornerH + R(4)); tower(X1 + 3, Z0 - 3, 3, cornerH + R(4)); tower(X0 - 3, Z1 + 3, 3, cornerH + R(4)); tower(X1 + 3, Z1 + 3, 3, cornerH + R(4));
    {   // ein großer Turm an der Halle und 0 bis 2 weitere an den Seiten
        const int hcx = L->gateSide == 0 ? L->hallX : (L->gateSide == 2 ? L->hallX : (L->gateSide == 1 ? X0 - 4 : X1 + 4));
        const int hcz = L->gateSide == 0 ? Z1 + 4 : (L->gateSide == 2 ? Z0 - 4 : L->hallZ);
        tower(hcx, hcz, 3, fy + HH + 7 + R(5));
        const int extra = R(3);
        for (int k = 0; k < extra; ++k) {
            const int side = (L->gateSide + 1 + 2 * k) & 3;
            const int t = 8 + R(std::max(1, (side & 1 ? L->D : L->W) - 16));
            const int ex = side == 1 ? X1 + 2 : (side == 3 ? X0 - 2 : X0 + t), ez = side == 0 ? Z0 - 2 : (side == 2 ? Z1 + 2 : Z0 + t);
            tower(ex, ez, 2, fy + 9 + R(5));
        }
    }
    // ----- Tor mit Torhaus und Treppe hinab -----
    {
        int ox, oz, dx, dz;  // ox/oz: Mitte der Öffnung in der Außenwand; (dx, dz): nach außen
        if (L->gateSide == 0) { ox = X0 + gi * CELL + 1; oz = Z0; dx = 0; dz = -1; }
        else if (L->gateSide == 2) { ox = X0 + gi * CELL + 1; oz = Z1; dx = 0; dz = 1; }
        else if (L->gateSide == 1) { ox = X1; oz = Z0 + gj * CELL + 1; dx = 1; dz = 0; }
        else { ox = X0; oz = Z0 + gj * CELL + 1; dx = -1; dz = 0; }
        const int ax = dz != 0 ? 1 : 0, az = dx != 0 ? 1 : 0;  // entlang der Wand
        for (int k = 0; k < 4; ++k)
            for (int y = fy + 1; y <= fy + CH; ++y) set(ox + ax * k, y, oz + az * k, AIR);
        const int outD = dx != 0 ? (dx > 0 ? 3 : 1) : (dz > 0 ? 0 : 2);  // hohe Seite der Treppen zeigt zum Tor
        (void)outD;
        // Bogen: umgedrehte Treppen in den oberen Ecken der Öffnung
        set(ox, fy + CH, oz, SPRUCE_STAIRS, stairMeta(ax ? 3 : 0, true));
        set(ox + ax * 3, fy + CH, oz + az * 3, SPRUCE_STAIRS, stairMeta(ax ? 1 : 2, true));
        // Torhaus: zwei Türme neben der Öffnung, darüber die Wand bis zu den Zinnen
        const int th = fy + CH + 7 + R(4);
        tower(ox - ax * 3 + dx * 2, oz - az * 3 + dz * 2, 2, th);
        tower(ox + ax * 6 + dx * 2, oz + az * 6 + dz * 2, 2, th);
        for (int k = -1; k <= 4; ++k)
            for (int t = 1; t <= 4; ++t) {
                const int x = ox + ax * k + dx * t, z = oz + az * k + dz * t;
                clearCol(x, z);
                const bool open = k >= 0 && k <= 3;
                for (int y = fy; y <= th - 2; ++y) set(x, y, z, open && y > fy && y <= fy + CH ? uint8_t(AIR) : BRICK);
                foundAt(x, z, fy);
                set(x, th - 1, z, (k + t) % 2 ? BRICK : uint8_t(PALM_PLANK_SLAB), (k + t) % 2 ? 0 : slabMeta(false));
                if (open && t == 4) { set(x, fy + CH, z, SPRUCE_STAIRS, stairMeta(ax ? (k < 2 ? 3 : 1) : (k < 2 ? 0 : 2), true)); }
            }
        // Treppe: zuerst ein Absatz, dann abwärts, solange darunter Luft oder Sud ist (an Hängen endet sie im Gelände)
        const int hi = dx != 0 ? (dx > 0 ? 3 : 1) : (dz > 0 ? 0 : 2);  // Richtung zum Tor
        for (int t = 5; t <= 5 + 14; ++t) {
            const int y = t <= 6 ? fy : fy - (t - 6);
            for (int k = -1; k <= 4; ++k) {
                const int x = ox + ax * k + dx * t, z = oz + az * k + dz * t;
                const bool rail = k == -1 || k == 4;
                if (rail) { set(x, y, z, BRICK, 0, true); set(x, y + 1, z, PALM_PLANK_SLAB, slabMeta(false), true); }
                else {
                    if (t <= 6) set(x, y, z, BRICK, 0, true); else set(x, y, z, SPRUCE_STAIRS, stairMeta(hi, false), true);
                    for (int yy = y + 1; yy <= y + 4; ++yy) set(x, yy, z, AIR, 0, true);
                }
                foundAt(x, z, y);
            }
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
    if (cache.size() > 6) cache.clear();
    auto L = build(g, st);
    cache.emplace(k, L);
    return L;
}
inline Site siteAt(uint32_t s, int x, int z) { return siteOf(s, floorDiv(x, REG), floorDiv(z, REG)); }
// grobe Ausdehnung um die Mitte (ohne Layout): reicht, um Chunks ohne Festung schnell auszusortieren
constexpr int MAX_EXT = (8 * CELL + 1) / 2 + MARGIN + 2;

// Festung in einen Chunk der Schwefeltiefe eintragen. get(lx,y,lz), put(lx,y,lz,b,m) in Chunk-Koordinaten.
template <class Get, class Put>
inline void apply(const sulfur::Gen& g, int ox, int oz, int H, const Get& get, const Put& put) {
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
}
// Halle der Festung bei (x, z) (für den Schluchtwächter)
struct Hall { bool ok = false; int64_t key = 0; int x = 0, y = 0, z = 0, x0 = 0, x1 = 0, z0 = 0, z1 = 0; };
inline Hall hallNear(const sulfur::Gen& g, int x, int z) {
    Hall h;
    const Site st = siteAt(g.s, x, z);
    if (!st.ok || std::abs(x - st.cx) > MAX_EXT + 40 || std::abs(z - st.cz) > MAX_EXT + 40) return h;
    const auto L = layoutOf(g, st);
    h.ok = true; h.key = L->key(); h.x = L->hallX; h.y = L->fy + 1; h.z = L->hallZ;
    h.x0 = L->hallX0; h.x1 = L->hallX1; h.z0 = L->hallZ0; h.z1 = L->hallZ1;
    return h;
}
}  // namespace fortress
