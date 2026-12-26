#pragma once
// ab 2.36 Versunkene Ruinen auf dem Grund des Ozeans (Geländestand 11): Reste einer Anlage aus Sandstein und Stein, ihren
// Treppen und Stufen. In der Mitte ein Tempel (Sockel mit Treppe, Säulen, Reste des Gebälks), darum verstreut Bögen, Mauern von
// Häusern, einzelne Säulen, Platten und Blöcke. Jede Ruine entsteht aus dem Seed und ist überall anders verfallen.
// Der Plan einer Ruine wird einmal als Liste von Blöcken gebaut (build); der Generator setzt daraus je Chunk seinen Teil.
#include "Chunk.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ruins {
constexpr int CELL = 128;    // je Feld dieser Größe höchstens eine Ruine
constexpr int REACH = 30;    // so weit reichen ihre Teile von der Mitte
constexpr int CHANCE = 42;   // Prozent der Felder, in denen eine stehen darf (nur, wo dort tiefer Ozean ist)
constexpr int MIN_DEPTH = 11;  // so tief muss das Wasser an jedem Teil sein
struct B { int x, y, z; uint8_t b, m; };
struct Site { int x = 0, z = 0; uint32_t h = 0; bool on = false; };
struct Plan { std::vector<B> blocks; bool real = false; int y = 0; };

inline uint32_t mix(uint32_t h) { h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15; return h; }
inline Site siteOf(uint32_t seed, int gx, int gz) {
    const uint32_t h = mix(uint32_t(gx) * 0x27d4eb2du ^ uint32_t(gz) * 0x165667b1u ^ seed * 0x9E3779B1u ^ 0x52554Eu);
    Site s;
    s.on = int(h % 100u) < CHANCE;
    s.x = gx * CELL + REACH + int((h >> 7) % uint32_t(CELL - 2 * REACH));
    s.z = gz * CELL + REACH + int((h >> 17) % uint32_t(CELL - 2 * REACH));
    s.h = mix(h + 77u);
    return s;
}

// floorAt(x, z) = Höhe des obersten festen Blocks unter Wasser, -1 = kein Wasser darüber
template <class FloorFn>
struct Builder {
    FloorFn floorAt;
    uint32_t rng;
    std::unordered_map<int64_t, B> set;
    static int64_t key(int x, int y, int z) { return (int64_t(x) + (1 << 24)) << 33 | int64_t(z + (1 << 24)) << 7 | y; }
    uint32_t next() { rng = rng * 1664525u + 1013904223u; return mix(rng); }
    int ri(int n) { return int(next() % uint32_t(n)); }
    bool pc(int p) { return ri(100) < p; }
    void put(int x, int y, int z, uint8_t b, uint8_t m = 0) { if (y > 4 && y < 62) set[key(x, y, z)] = B{x, y, z, b, m}; }
    bool has(int x, int y, int z) const { return set.count(key(x, y, z)) != 0; }
    // Sandstein oder Stein: in Flecken gemischt, unten mehr Stein
    uint8_t mat(int x, int y, int z, int stone) {
        const uint32_t h = mix(uint32_t(x >> 1) * 73856093u ^ uint32_t(y) * 19349663u ^ uint32_t(z >> 1) * 83492791u ^ rngSeed);
        return int(h % 100u) * 3 < stone * 2 ? uint8_t(STONE) : uint8_t(SANDSTONE);
    }
    uint32_t rngSeed = 0;
    void block(int x, int y, int z, int stone) { put(x, y, z, mat(x, y, z, stone)); }
    void stairs(int x, int y, int z, int dir, int stone, bool up = false) {  // dir: hohe Seite (0 N, 1 O, 2 S, 3 W); STAIR_ALT_BIT = Sandstein
        put(x, y, z, STONE_STAIRS, uint8_t(dir | (mat(x, y, z, stone) == STONE ? 0 : STAIR_ALT_BIT) | (up ? STAIR_UP : 0)));
    }
    void slab(int x, int y, int z, int stone, bool top = false) { put(x, y, z, mat(x, y, z, stone) == STONE ? uint8_t(STONE_SLAB) : uint8_t(SANDSTONE_SLAB), top ? 1 : 0); }
    void foot(int x, int y, int z, int stone) {  // vom Bauteil bis auf den Grund auffüllen
        const int f = floorAt(x, z);
        for (int q = y; q > f && q > y - 14; --q) if (!has(x, q, z)) block(x, q, z, stone);
    }
    static constexpr int STAIR_UP = STAIR_UP_BIT;

    // Säule: Fuß aus Treppen ringsum, Schaft, oben ein breites Kapitell; broken = auf halber Höhe abgebrochen
    void column(int x, int y, int z, int h, bool broken, int stone) {
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        foot(x, y, z, 70);
        for (int q = y + 1; q <= y + h; ++q) block(x, q, z, stone);
        for (int d = 0; d < 4; ++d) if (!has(x + DX[d], y + 1, z + DZ[d]) && pc(90)) stairs(x + DX[d], y + 1, z + DZ[d], (d + 2) & 3, 40);
        if (broken) { if (pc(60)) slab(x, y + h + 1, z, stone); return; }
        for (int d = 0; d < 4; ++d) if (pc(88)) stairs(x + DX[d], y + h, z + DZ[d], (d + 2) & 3, 25, true);
    }
    // Tempel: Sockel aus zwei Lagen mit einer Treppe über die ganze Breite, zwei Reihen Säulen, Balken von Säule zu Säule
    void temple(int cx, int cz, int y) {
        const bool turn = pc(50);
        const int n = 3 + ri(3), hw = 2 * n - 1 + 1, hd = 3 + ri(2), h = 6 + ri(3);  // halbe Breite, halbe Tiefe, Höhe der Säulen
        auto X = [&](int a, int b) { return turn ? cx + b : cx + a; };
        auto Z = [&](int a, int b) { return turn ? cz + a : cz + b; };
        const int front = turn ? 3 : 0;  // die Treppe steigt nach hinten an (hohe Seite zum Sockel)
        for (int a = -hw; a <= hw; ++a)
            for (int b = -hd; b <= hd; ++b) {
                const int x = X(a, b), z = Z(a, b);
                foot(x, y, z, 72);
                const bool edge = std::abs(a) == hw || std::abs(b) == hd;
                if (edge && pc(9)) { slab(x, y + 1, z, 55); continue; }
                block(x, y + 1, z, edge ? 62 : 38);
            }
        for (int a = -hw + 1; a <= hw - 1; ++a) {
            for (int s = 0; s < 2; ++s) {
                const int x = X(a, hd + 1 + s), z = Z(a, hd + 1 + s);
                foot(x, y - 1 - s, z, 75);
                if (!pc(8)) stairs(x, y + 1 - s, z, front, 66);
                if (s == 0) foot(x, y, z, 75);
            }
        }
        std::vector<bool> ok[2];
        for (int r = 0; r < 2; ++r)
            for (int i = 0; i < n; ++i) {
                const int a = -hw + 2 + i * ((2 * hw - 4) / std::max(1, n - 1)), b = r ? hd - 1 : -hd + 1;
                const bool broken = pc(r ? 38 : 52);
                ok[r].push_back(!broken);
                column(X(a, b), y + 1, Z(a, b), broken ? 1 + ri(h - 2) : h, broken, 22);
            }
        const int step = (2 * hw - 4) / std::max(1, n - 1);
        for (int r = 0; r < 2; ++r)
            for (int i = 0; i + 1 < n; ++i) {
                if (!ok[r][size_t(i)]) continue;
                const int b = r ? hd - 1 : -hd + 1, a0 = -hw + 2 + i * step, whole = ok[r][size_t(i) + 1] ? step : 1 + ri(2);  // ohne Nachbarn nur ein Stumpf
                if (ok[r][size_t(i) + 1] && pc(18)) continue;
                for (int k = 0; k <= whole; ++k) block(X(a0 + k, b), y + h + 2, Z(a0 + k, b), 24);
                if (pc(45)) for (int k = 0; k <= std::min(whole, 1 + ri(3)); ++k) slab(X(a0 + k, b), y + h + 3, Z(a0 + k, b), 20);
            }
        for (int i = 0; i < 5; ++i) { const int a = ri(2 * hw - 1) - hw + 1, b = ri(2 * hd - 1) - hd + 1; if (!has(X(a, b), y + 2, Z(a, b))) { if (pc(50)) slab(X(a, b), y + 2, Z(a, b), 40); else block(X(a, b), y + 2, Z(a, b), 35); } }
    }
    // Bogen: zwei Pfeiler, oben über umgedrehte Treppen zusammengeführt
    void arch(int cx, int cz, int y) {
        const bool turn = pc(50);
        const int hw = 2 + ri(2), h = 4 + ri(3);
        auto at = [&](int a) { return std::pair<int, int>{turn ? cx : cx + a, turn ? cz + a : cz}; };
        const int in[2] = {turn ? 0 : 3, turn ? 2 : 1};  // hohe Seite der umgedrehten Treppen: zum Pfeiler
        for (int s = -1; s <= 1; s += 2) {
            const auto p = at(s * (hw + 1));
            foot(p.first, y, p.second, 70);
            for (int q = 1; q <= h; ++q) block(p.first, y + q, p.second, q < h / 2 ? 78 : 45);
            for (int d = -1; d <= 1; d += 2) {  // Sockel
                const int x = p.first + (turn ? d : 0), z = p.second + (turn ? 0 : d);
                if (pc(70)) { foot(x, y, z, 75); if (pc(60)) block(x, y + 1, z, 75); else slab(x, y + 1, z, 60); }
            }
            const auto q = at(s * hw);
            stairs(q.first, y + h, q.second, s < 0 ? in[0] : in[1], 40, true);
        }
        const int gap = pc(35) ? ri(2 * hw + 1) - hw : 99;  // manchmal eingebrochen
        for (int a = -hw - 1; a <= hw + 1; ++a) {
            if (a == gap || (gap != 99 && a == gap + 1)) continue;
            const auto p = at(a);
            block(p.first, y + h + 1, p.second, 35);
            if (std::abs(a) <= hw - 1 && pc(70)) { if (pc(50)) block(p.first, y + h + 2, p.second, 25); else slab(p.first, y + h + 2, p.second, 25); }
        }
    }
    // Haus: vier niedrige, ausgebrochene Mauern mit Tür und Fenster
    void house(int cx, int cz, int y) {
        const int hx = 3 + ri(2), hz = 2 + ri(3), h = 2 + ri(3), door = ri(4);
        const uint32_t w = next();
        for (int a = -hx; a <= hx; ++a)
            for (int b = -hz; b <= hz; ++b) {
                const int x = cx + a, z = cz + b;
                const bool wx = std::abs(a) == hx, wz = std::abs(b) == hz;
                if (!wx && !wz) { if (pc(28)) { const int f = floorAt(x, z); if (f > 0) put(x, f, z, mat(x, f, z, 55)); } continue; }
                const bool dr = (door == 0 && b == -hz && a == 0) || (door == 1 && a == hx && b == 0) || (door == 2 && b == hz && a == 0) || (door == 3 && a == -hx && b == 0);
                if (dr) { foot(x, y, z, 80); continue; }
                foot(x, y, z, 78);
                // Mauerkrone in Wellen: an den Ecken höher
                const float t = std::sin(float(a) * 0.9f + float(w & 15u)) * 1.1f + std::cos(float(b) * 1.1f + float(w >> 4 & 15u)) * 1.1f;
                const int top = std::max(1, std::min(h + 1, int(std::lround(float(h) * 0.6f + t + ((wx && wz) ? 1.3f : 0.f)))));
                const bool win = !(wx && wz) && ((wx ? b : a) & 3) == 1 && top >= 3;
                for (int q = 1; q <= top; ++q) if (!(win && q == 2)) block(x, y + q, z, 66);
                if (pc(30)) slab(x, y + top + 1, z, 55);
            }
    }
    // Mauerzug mit Lücken
    void wall(int cx, int cz, int y) {
        const bool turn = pc(50);
        const int n = 4 + ri(6);
        int h = 1 + ri(2);
        for (int a = 0; a < n; ++a) {
            const int x = turn ? cx : cx + a - n / 2, z = turn ? cz + a - n / 2 : cz;
            if (pc(14)) continue;
            foot(x, y, z, 78);
            for (int q = 1; q <= h; ++q) block(x, y + q, z, 58);
            if (pc(35)) slab(x, y + h + 1, z, 50);
            h = std::max(1, std::min(3, h + ri(3) - 1));
        }
    }
    void loose(int x, int z) {  // einzelner Block oder eine Stufe, halb im Grund
        const int f = floorAt(x, z);
        if (f < 0 || has(x, f + 1, z)) return;
        const int k = ri(100);
        if (k < 45) block(x, f + 1, z, 15); else if (k < 70) slab(x, f + 1, z, 45); else stairs(x, f + 1, z, ri(4), 35);
        if (k < 8) block(x, f + 2, z, 10);
    }
    void paving(int cx, int cz) {  // Reste eines Pflasters, bündig mit dem Grund
        for (int i = 0; i < 9 + ri(10); ++i) {
            const int x = cx + ri(9) - 4, z = cz + ri(9) - 4, f = floorAt(x, z);
            if (f > 0 && !has(x, f, z) && !has(x, f + 1, z)) put(x, f, z, pc(45) ? uint8_t(STONE) : uint8_t(SANDSTONE));
        }
    }
};

template <class FloorFn>
inline Plan build(const Site& s, FloorFn floorAt) {
    Plan p;
    constexpr int SURF = 63;
    auto ground = [&](int x, int z, int r, int need) {  // Höhe für ein Bauteil mit Halbmesser r; -1 = hier nicht (zu flach oder zu schräg)
        int lo = 99, hi = -1;
        for (int a = -1; a <= 1; ++a)
            for (int b = -1; b <= 1; ++b) { const int f = floorAt(x + a * r, z + b * r); if (f < 0) return -1; lo = std::min(lo, f); hi = std::max(hi, f); }
        const int g = (lo + hi + 1) / 2;
        return SURF - hi < need || hi - lo > 6 || g < 12 ? -1 : g;
    };
    Builder<FloorFn> b{floorAt, s.h, {}};
    b.rngSeed = s.h;
    const int y = ground(s.x, s.z, 7, MIN_DEPTH + 2);
    if (y < 0) return p;
    p.y = y;
    b.temple(s.x, s.z, y);
    const int n = 5 + b.ri(4);
    const float a0 = float(b.ri(628)) * 0.01f;
    std::vector<std::pair<int, int>> used;
    for (int i = 0; i < n; ++i) {
        const float a = a0 + 6.2832f * (float(i) + float(b.ri(50)) * 0.01f) / float(n), d = 15.f + float(b.ri(9));
        const int x = s.x + int(std::lround(std::cos(a) * d)), z = s.z + int(std::lround(std::sin(a) * d));
        bool free = true;
        for (auto& u : used) free = free && std::max(std::abs(u.first - x), std::abs(u.second - z)) > 7;
        const int g = free ? ground(x, z, 4, MIN_DEPTH) : -1;
        if (g < 0) continue;
        used.push_back({x, z});
        const int k = i < 2 ? i : b.ri(5);  // ein Bogen und ein Haus sind immer dabei
        if (k == 0) b.arch(x, z, g); else if (k == 1) b.house(x, z, g); else if (k == 2) b.wall(x, z, g);
        else if (k == 3) { for (int c = 0; c < 2 + b.ri(2); ++c) { const int px = x + (c - 1) * 4, h = 2 + b.ri(6), f = floorAt(px, z); if (f > 0 && SURF - f >= MIN_DEPTH) b.column(px, f, z, h, h < 5, 30); } }
        else { b.wall(x, z - 3, g); b.wall(x + 1, z + 3, g); }
    }
    for (int i = 0; i < 5; ++i) b.paving(s.x + b.ri(41) - 20, s.z + b.ri(41) - 20);
    for (int i = 0; i < 14; ++i) b.loose(s.x + b.ri(49) - 24, s.z + b.ri(49) - 24);
    for (auto& kv : b.set) if (std::abs(kv.second.x - s.x) <= REACH && std::abs(kv.second.z - s.z) <= REACH) p.blocks.push_back(kv.second);
    p.real = true;
    return p;
}
}  // namespace ruins
