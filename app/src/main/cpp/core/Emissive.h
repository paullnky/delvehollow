#pragma once
// ab 1.79: Leuchtmaske zum Atlas (ein Byte je Pixel, gleiche Lage wie der Atlas). Leuchtende Pixel bleiben im Dunkeln sichtbar
// (der Welt-Shader nimmt für sie mindestens diese Helligkeit), senden aber kein Licht aus: Lava, die Adern der Erze, der kleine
// Leuchtpilz und die Punkte auf dem Hut der Großpilze, die Augen der Gegner.
#include <vector>
#include <algorithm>
#include <cstdint>
#include "Atlas.h"
#include "Mesher.h"
#include "Mobs.h"

namespace emissive {

struct TileStats { int med[3] = {0, 0, 0}; int opaque = 0; };

inline const uint8_t* px(const std::vector<uint8_t>& a, int t, int x, int y) {
    return &a[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x) * 4];
}
inline uint8_t& em(std::vector<uint8_t>& e, int t, int x, int y) {
    return e[size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + (t % ATLAS_N) * TILE_PX + x];
}
inline TileStats stats(const std::vector<uint8_t>& a, int t) {
    TileStats s;
    std::vector<int> ch[3];
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const uint8_t* p = px(a, t, x, y);
        if (p[3] < 128) continue;
        ++s.opaque;
        for (int k = 0; k < 3; ++k) ch[k].push_back(p[k]);
    }
    for (int k = 0; k < 3; ++k) if (!ch[k].empty()) { std::nth_element(ch[k].begin(), ch[k].begin() + ch[k].size() / 2, ch[k].end()); s.med[k] = ch[k][ch[k].size() / 2]; }
    return s;
}
inline int dist(const uint8_t* p, const int* q) { return std::abs(p[0] - q[0]) + std::abs(p[1] - q[1]) + std::abs(p[2] - q[2]); }
inline int dist(const uint8_t* p, const uint8_t* q) { return std::abs(p[0] - q[0]) + std::abs(p[1] - q[1]) + std::abs(p[2] - q[2]); }
inline float sat(const uint8_t* p) { const int mx = std::max({p[0], p[1], p[2]}), mn = std::min({p[0], p[1], p[2]}); return mx > 0 ? float(mx - mn) / float(mx) : 0.f; }
inline int val(const uint8_t* p) { return std::max({p[0], p[1], p[2]}); }

// ganze Kachel leuchtet
inline void whole(const std::vector<uint8_t>& a, std::vector<uint8_t>& e, int t, uint8_t v) {
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) if (px(a, t, x, y)[3] >= 128) em(e, t, x, y) = std::max(em(e, t, x, y), v);
}
// Pixel, die deutlich von der Grundfarbe der Kachel abweichen (Erzadern auf Gestein, Punkte auf dem Pilzhut)
inline void spots(const std::vector<uint8_t>& a, std::vector<uint8_t>& e, int t, uint8_t v, int minDist, int minVal) {
    const TileStats s = stats(a, t);
    if (s.opaque < 8) return;
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const uint8_t* p = px(a, t, x, y);
        if (p[3] < 128 || dist(p, s.med) < minDist || val(p) < minVal) continue;
        em(e, t, x, y) = std::max(em(e, t, x, y), v);
    }
}
// Augen: kräftige, helle Farben, die in der Kachel selten sind (höchstens etwa jedes zehnte Pixel), dazu helle Glanzpunkte daneben
inline void eyes(const std::vector<uint8_t>& a, std::vector<uint8_t>& e, int t, uint8_t v) {
    const TileStats s = stats(a, t);
    if (s.opaque < 8) return;
    bool mark[TILE_PX][TILE_PX] = {};
    int n = 0;
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const uint8_t* p = px(a, t, x, y);
        if (p[3] < 128 || sat(p) < 0.42f || val(p) < 120 || dist(p, s.med) < 110) continue;
        int similar = 0;
        for (int y2 = 0; y2 < TILE_PX; ++y2) for (int x2 = 0; x2 < TILE_PX; ++x2) { const uint8_t* q = px(a, t, x2, y2); if (q[3] >= 128 && dist(p, q) < 60) ++similar; }
        if (similar * 10 > s.opaque) continue;  // häufige Farbe: Fell, Panzer, Zeichnung
        mark[y][x] = true; ++n;
    }
    if (!n) return;
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        const uint8_t* p = px(a, t, x, y);
        bool on = mark[y][x];
        if (!on && p[3] >= 128 && val(p) > 200 && sat(p) < 0.35f)  // Glanzpunkt im Auge
            for (int dy = -1; dy <= 1 && !on; ++dy) for (int dx = -1; dx <= 1 && !on; ++dx) {
                const int xx = x + dx, yy = y + dy;
                if (xx >= 0 && yy >= 0 && xx < TILE_PX && yy < TILE_PX && mark[yy][xx]) on = true;
            }
        if (on) em(e, t, x, y) = std::max(em(e, t, x, y), v);
    }
}

// ab 1.80 (ab 1.82 nicht mehr benutzt): nur zusammenhängende Adern, kein Pixel am Kachelrand
inline void cleanOre(std::vector<uint8_t>& e, int t) {
    bool on[TILE_PX][TILE_PX];
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) on[y][x] = em(e, t, x, y) > 0;
    for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
        if (!on[y][x]) continue;
        bool keep = x > 0 && y > 0 && x < TILE_PX - 1 && y < TILE_PX - 1;
        if (keep) {
            int n = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) if ((dx || dy) && on[y + dy][x + dx]) ++n;
            keep = n > 0;
        }
        if (!keep) em(e, t, x, y) = 0;
    }
}

inline bool hostileForEyes(int type) {
    return type == MOB_SCORPION || type == MOB_CROC || type == MOB_CRYPT || type == MOB_GHOST || type == MOB_MUMMY || type == MOB_TROLL ||
           type == MOB_YETI || type == MOB_SPIDER || type == MOB_QUEEN || type == MOB_WALKER || type == MOB_EYE || type == MOB_WARDEN;
}
// Kacheln, auf denen die Augen eines Gegners liegen (alle Flächen aller Teile seines Modells)
inline void mobTiles(int type, std::vector<int>& out) {
    Mob m; m.type = uint8_t(type);
    std::vector<MobPart> P; float roll = 0.f, glow = 0.f;
    mobParts(m, 0.f, P, roll, glow);
    for (const MobPart& p : P) for (int f = 0; f < 6; ++f) if (p.tile[f] > 0 && std::find(out.begin(), out.end(), p.tile[f]) == out.end()) out.push_back(p.tile[f]);
}

inline void build(const std::vector<uint8_t>& atlas, std::vector<uint8_t>& e) {
    e.assign(size_t(ATLAS_PX) * ATLAS_PX, 0);
    std::vector<int> done;
    auto once = [&](int t) { if (t < 0 || t >= ATLAS_N * ATLAS_N || std::find(done.begin(), done.end(), t) != done.end()) return false; done.push_back(t); return true; };
    for (int b = LAVA; b <= LAVA_FLOW3; ++b) for (int f = 0; f < 6; ++f) { const int t = tileFor(uint8_t(b), f); if (once(t)) whole(atlas, e, t, 255); }
    // ab 1.80: Erzadern gegen die Steinkachel an derselben Stelle vergleichen (vorher gegen die Grundfarbe der Kachel: dabei
    // leuchtete auch ein heller Steinpixel oben im Kohle-, Gold- und Azuriterz); dunkle Adern (Kohle) leuchten nicht
    const int stoneT = tileFor(STONE, 2);
    for (int b = 0; b < 256; ++b) {
        if (!isOreB(uint8_t(b))) continue;
        for (int f = 0; f < 6; ++f) {
            const int t = tileFor(uint8_t(b), f);
            if (!once(t)) continue;
            int differ = 0;
            for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) differ += dist(px(atlas, t, x, y), px(atlas, stoneT, x, y)) > 30;
            if (differ > 160) spots(atlas, e, t, 150, 70, 80);  // anderes Grundgestein: wie bisher, aber ohne dunkle Pixel
            else
                for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = px(atlas, t, x, y);
                    if (q[3] < 128 || dist(q, px(atlas, stoneT, x, y)) < 60) continue;  // ab 1.82 auch dunkle Adern (Kohle)
                    em(e, t, x, y) = std::max(em(e, t, x, y), uint8_t(150));
                }
            // ab 1.82 leuchten alle Adernpixel wieder, auch einzelne (der helle Punkt am Rand kam vom Vergleich mit der Grundfarbe)
        }
    }
    { const int t = tileFor(MUSHROOM_B, 0); if (once(t)) spots(atlas, e, t, 235, 40, 90); }
    if (once(TILE_FIREFLY)) whole(atlas, e, TILE_FIREFLY, 255);  // ab 1.79 Glühwürmchen
    if (once(TILE_SPORE)) whole(atlas, e, TILE_SPORE, 255);      // ab 1.79 Sporen
    for (int f = 0; f < 6; ++f) { const int t = tileFor(MUSH_CAP_B, f); if (once(t)) spots(atlas, e, t, 130, 90, 120); }
    // ab 1.81 Schwefeltiefe: Schwefelloch und Kristall ganz, Schluchtgänger und Dunstauge nur ihr Grün
    if (once(TILE_SULFUR_MIST)) whole(atlas, e, TILE_SULFUR_MIST, 170);
    if (once(TILE_SULFUR_CRYSTAL)) whole(atlas, e, TILE_SULFUR_CRYSTAL, 255);
    if (once(TILE_MIST_ORB)) whole(atlas, e, TILE_MIST_ORB, 255);
    if (once(TILE_MIST_PUFF)) whole(atlas, e, TILE_MIST_PUFF, 200);
    for (int t = TILE_WALKER0; t < TILE_C181_END; ++t) {
        if (!once(t)) continue;
        for (int y = 0; y < TILE_PX; ++y) for (int x = 0; x < TILE_PX; ++x) {
            const uint8_t* q = px(atlas, t, x, y);
            if (q[1] > 190 && q[1] > q[0] + 20 && q[1] > q[2] + 80) em(e, t, x, y) = 255;
        }
    }
    for (int type = 0; type < MOB_COUNT; ++type) {
        if (!hostileForEyes(type)) continue;
        std::vector<int> tiles; mobTiles(type, tiles);
        for (int t : tiles) if (!(t >= TILE_ITEM0 && t < TILE_ITEM0 + 256) && once(t)) eyes(atlas, e, t, 255);  // Waffen in der Hand nicht
    }
}

}  // namespace emissive
