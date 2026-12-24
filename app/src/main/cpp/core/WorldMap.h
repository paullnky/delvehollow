#pragma once
// Karte (ab 1.56): Für jeden erkundeten Chunk merkt sich das Spiel je Spalte den obersten sichtbaren Block und seine Höhe
// (bei Wasser die Wassertiefe). Daraus entsteht ein Bild von oben, Norden oben, nicht gedreht. Was der Spieler baut,
// erscheint mit, sobald der Chunk neu berechnet wird (Bretter, Ziegel, Glas usw. bekommen einen dunklen Rand).
#include "Atlas.h"
#include "Mesher.h"
#include <array>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace wmap {

struct Tile { uint8_t top[256]; uint8_t h[256]; };  // Index z*16 + x

inline int64_t key(int cx, int cz) { return (int64_t(cx) << 32) ^ int64_t(uint32_t(cz)); }

// nicht als Oberfläche zählen (man sieht durch sie hindurch auf den Boden)
inline bool seeThrough(uint8_t b) { return b == AIR || isTorch(b) || isCrossPlant(b) || isLadder(b); }

// vom Spieler gebaut (kommt in der Natur nicht vor): auf der Karte mit dunklem Rand
inline bool builtBlock(uint8_t b) {
    if (isPlanks(b) || isShaped(b) || isDoor(b) || isCraftTable(b) || isChest(b) || isRecycler(b) || isPane(b) || isFurniture(b)) return true;  // ab 1.69 Möbel, freie Scheiben
    switch (b) {
        case GLASS: case DGLASS_B: case COBBLE: case FURNACE: case FURNACE_LIT: case ANVIL: case RESPAWN_CORE: case PHANTOM_CHEST:
        case SERP_BRICKS: case GNEISS_BRICKS: case FLUORITE_BRICKS: case RHYOLITE_BRICKS: case LIMONITE_BRICKS:
        case MARBLE_BRICKS: case BLUESCHIST_BRICKS: case RHODO_BRICKS_B: case FENCE: case FENCE_GATE: case GLASS_PANE:
            return true;
        default: return false;
    }
}

// Farbe je Block: Mittel der sichtbaren Pixel seiner Oberseite im Atlas
struct Colors {
    float rgb[256][3];
    bool ready = false;
    void build(const std::vector<uint8_t>& atlas) {
        for (int b = 0; b < 256; ++b) {
            const int t = tileFor(uint8_t(b), 2);
            const int tx = (t % ATLAS_N) * TILE_PX, ty = (t / ATLAS_N) * TILE_PX;
            double s[3] = {0, 0, 0};
            int n = 0;
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* p = &atlas[(size_t(ty + y) * ATLAS_PX + tx + x) * 4];
                    if (p[3] < 128) continue;
                    s[0] += p[0]; s[1] += p[1]; s[2] += p[2]; ++n;
                }
            for (int k = 0; k < 3; ++k) rgb[b][k] = n ? float(s[k] / n / 255.0) : 0.5f;
        }
        ready = true;
    }
};

struct WorldMap {
    std::unordered_map<int64_t, Tile> tiles;
    uint32_t version = 0;  // steigt bei jeder Änderung (Bild neu zeichnen)

    void clear() { tiles.clear(); ++version; }
    const Tile* find(int cx, int cz) const { auto it = tiles.find(key(cx, cz)); return it == tiles.end() ? nullptr : &it->second; }

    // Chunk aufnehmen (nach jedem Neuberechnen seines Meshes)
    void record(const Chunk& c) {
        Tile t;
        for (int z = 0; z < CZ; ++z)
            for (int x = 0; x < CX; ++x) {
                int y = CY - 1;
                while (y > 0 && seeThrough(c.get(x, y, z))) --y;
                uint8_t b = c.get(x, y, z), h = uint8_t(y);
                if (isWaterLike(b) || isLava(b)) {  // Tiefe der Flüssigkeit statt Höhe (ab 1.69 auch Erdöl)
                    int d = 0;
                    while (y - d > 0 && c.get(x, y - d, z) == b) ++d;
                    h = uint8_t(std::min(d, 255));
                } else if (isRhodoShape(b, c.getMeta(x, y, z))) {
                    b = shapeMatM(b, c.getMeta(x, y, z));  // ab 2.33
                } else if (isShaped(b) && shapeAltMat(b) != AIR && (c.getMeta(x, y, z) & shapeAltBit(b))) {
                    b = shapeAltMat(b);  // ab 1.82 Treppen und Stufen aus zweitem Material in dessen Farbe (Basalttreppe wie Basalt)
                } else if (b == GRASS && !(c.getMeta(x, y, z) & GRASS_GREEN)) {  // Gras in der Farbe seines Bioms (wie im Spiel; ab 1.85 gesetztes bleibt grün)
                    const uint8_t bio = c.biome[z * CX + x];
                    if (bio == wgen::RUBY_FOREST) b = RUBY_GRASS;
                    else if (bio == wgen::AZURE_FOREST) b = AZURE_GRASS;
                    else if (bio == wgen::RUST_WOOD) b = RUST_LEAVES;  // ab 1.89 Rosthain: orange-braun (es gibt keinen eigenen Grasblock)
                }
                t.top[z * 16 + x] = b;
                t.h[z * 16 + x] = h;
            }
        Tile& dst = tiles[key(c.cx, c.cz)];
        if (std::memcmp(&dst, &t, sizeof(Tile)) != 0) { dst = t; ++version; }
    }

    // Spalte an einer Weltposition (false = unerkundet)
    bool column(int wx, int wz, uint8_t& b, uint8_t& h) const {
        const int cx = wx >> 4, cz = wz >> 4;
        const Tile* t = find(cx, cz);
        if (!t) return false;
        const int i = (wz & 15) * 16 + (wx & 15);
        b = t->top[i]; h = t->h[i];
        return true;
    }

    // ---------- Speichern: je Chunk Koordinaten und die 512 Bytes lauflängen-kodiert (Wert, Anzahl) ----------
    void serialize(std::vector<uint8_t>& out) const {
        auto put32 = [&](uint32_t v) { for (int k = 0; k < 4; ++k) out.push_back(uint8_t(v >> (8 * k))); };
        put32(uint32_t(tiles.size()));
        for (const auto& kv : tiles) {
            put32(uint32_t(uint64_t(kv.first) >> 32));
            put32(uint32_t(uint64_t(kv.first) & 0xFFFFFFFFu));
            const uint8_t* d = reinterpret_cast<const uint8_t*>(&kv.second);
            std::vector<uint8_t> rle;
            for (int i = 0; i < 512;) {
                int n = 1;
                while (i + n < 512 && n < 255 && d[i + n] == d[i]) ++n;
                rle.push_back(d[i]); rle.push_back(uint8_t(n));
                i += n;
            }
            put32(uint32_t(rle.size()));
            out.insert(out.end(), rle.begin(), rle.end());
        }
    }
    bool deserialize(const uint8_t*& p, const uint8_t* e) {
        auto get32 = [&](uint32_t& v) { if (e - p < 4) return false; v = uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; p += 4; return true; };
        uint32_t n;
        if (!get32(n) || n > 4000000u) return false;
        std::unordered_map<int64_t, Tile> m;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t hi, lo, len;
            if (!get32(hi) || !get32(lo) || !get32(len) || len > 1024 || uint32_t(e - p) < len || (len & 1)) return false;
            Tile t;
            uint8_t* d = reinterpret_cast<uint8_t*>(&t);
            int o = 0;
            for (uint32_t k = 0; k < len; k += 2) {
                const uint8_t v = p[k];
                const int c = p[k + 1];
                if (o + c > 512) return false;
                std::memset(d + o, v, size_t(c));
                o += c;
            }
            if (o != 512) return false;
            p += len;
            m[int64_t((uint64_t(hi) << 32) | lo)] = t;
        }
        tiles.swap(m);
        ++version;
        return true;
    }
};

// Bild der Karte (RGBA, w x h Bildpunkte, Zeilenlänge stride Bildpunkte): Mitte (cx, cz) in Weltkoordinaten, ppb = Bildpunkte je Block
inline void render(const WorldMap& m, const Colors& col, int w, int h, int stride, double cx, double cz, double ppb, uint8_t* rgba) {
    const double inv = 1.0 / ppb;
    const double x0 = cx - w * 0.5 * inv, z0 = cz - h * 0.5 * inv;
    int lastCx = INT32_MIN, lastCz = INT32_MIN;
    const Tile* lt = nullptr;
    auto col1 = [&](int wx, int wz, uint8_t& b, uint8_t& hh) -> bool {
        const int ccx = wx >> 4, ccz = wz >> 4;
        if (ccx != lastCx || ccz != lastCz) { lastCx = ccx; lastCz = ccz; lt = m.find(ccx, ccz); }
        if (!lt) return false;
        const int i = (wz & 15) * 16 + (wx & 15);
        b = lt->top[i]; hh = lt->h[i];
        return true;
    };
    for (int py = 0; py < h; ++py) {
        const int wz = int(std::floor(z0 + (py + 0.5) * inv));
        for (int px = 0; px < w; ++px) {
            const int wx = int(std::floor(x0 + (px + 0.5) * inv));
            uint8_t* o = &rgba[(size_t(py) * stride + px) * 4];
            uint8_t b, hh;
            if (!col1(wx, wz, b, hh)) {  // unerkundet: dunkel mit feinem Raster je Chunk
                const bool grid = ((wx & 15) == 0 || (wz & 15) == 0) && ppb >= 2.0;
                const uint8_t g = grid ? 34 : 28;
                o[0] = g; o[1] = g; o[2] = uint8_t(g + 4); o[3] = 255;
                continue;
            }
            float r = col.rgb[b][0], g = col.rgb[b][1], bl = col.rgb[b][2];
            if (isWaterLike(b) || isLava(b)) {
                const float k = 1.f - 0.045f * float(std::min<int>(hh, 12));  // tieferes Wasser dunkler
                r *= k; g *= k; bl *= k;
            } else {
                uint8_t nb, nh;  // Schummerung: höher als der nördliche Nachbar = heller, tiefer = dunkler
                if (col1(wx, wz - 1, nb, nh) && !isWaterLike(nb) && !isLava(nb)) {
                    const float k = hh > nh ? 1.12f : (hh < nh ? 0.82f : 1.f);
                    r *= k; g *= k; bl *= k;
                }
                if (builtBlock(b)) {  // Gebautes mit dunklem Rand gegen die Umgebung
                    uint8_t ab, ah;
                    bool edge = false;
                    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                    if (ppb >= 1.5)
                        for (auto& d : D)
                            if (col1(wx + d[0], wz + d[1], ab, ah) && !builtBlock(ab)) { edge = true; break; }
                    const float k = edge ? 0.55f : 1.08f;
                    r *= k; g *= k; bl *= k;
                }
            }
            o[0] = uint8_t(std::min(255.f, r * 255.f));
            o[1] = uint8_t(std::min(255.f, g * 255.f));
            o[2] = uint8_t(std::min(255.f, bl * 255.f));
            o[3] = 255;
        }
    }
}

}  // namespace wmap
