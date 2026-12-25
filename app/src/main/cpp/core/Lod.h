#pragma once
// ab 1.99: Detailstufen für ferne Landschaft (LOD). Jenseits der echten Chunks zeigt das Spiel die Landschaft als grobe Säulen
// ("LOD-Voxel"): Stufe 1 fasst 2 x 2 Spalten zusammen, Stufe 2 4 x 4, Stufe 3 8 x 8, Stufe 4 16 x 16. Jede Stufe beginnt doppelt
// so weit weg wie die vorige, so bleibt jeder Wechsel klein.
//  * Grundlage ist je Chunk eine Zusammenfassung seiner 256 Spalten (Höhe der obersten sichtbaren Zelle, Farbe oben und an der
//    Seite). Sie entsteht aus dem echten Chunk: aus dem Generator (Bäume, Wasser, Ufer) oder, für veränderte Chunks, aus dem
//    gespeicherten Inhalt. Die Farbe ist das Mittel der sichtbaren Pixel der Kachel, die auch der echte Block zeigt.
//  * Ein LOD-Voxel bekommt die mittlere Höhe und die mittlere Farbe aller Spalten, die er ersetzt (kein Farbsprung am Rand).
//  * Eine Kachel (Tile) umfasst 32 x 32 Voxel. Gleiche Flächen werden zu großen Rechtecken zusammengefasst (Greedy Meshing),
//    an den Kachelrändern reichen die Wände bis ganz nach unten (ab 2.35), damit zwischen Stufen keine Spalten durchscheinen.
//  * Die Farbe kommt als Texel einer 256 x 256 großen Palette (RGB 5-6-5): gezeichnet wird mit dem normalen Welt-Shader, also
//    mit demselben Licht, Nebel und derselben Tageszeit wie die echten Chunks.
#include "WorldMap.h"
#include "BlockWorld.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <mutex>
#include <random>
#include <unordered_map>
#include <vector>

namespace lod {

constexpr int LEVELS = 4;          // Stufe k (1..4): ab 2.10 2^(k-1) Blöcke je Voxel (1, 2, 4, 8; bis 2.09 2, 4, 8, 16)
constexpr int TILE_VOX = 32;       // Voxel je Kachelseite
constexpr int REAL_CHUNKS = 8;     // so weit (in Chunks) bleiben echte Chunks; dahinter beginnt Stufe 1
constexpr float FADE_S = 0.4f;     // Dauer jeder Überblendung
constexpr int PAL = 256;           // Palette PAL x PAL
inline int voxSize(int level) { return 1 << (level - 1); }
inline int tileBlocks(int level) { return TILE_VOX << (level - 1); }
// ab 2.10: bis zu dieser Entfernung (Blöcke) wird eine Kachel der Stufe k in vier der Stufe k-1 geteilt. Mit echten Chunks bis
// 8 Chunks: volle Blöcke (einfarbig) bis 12 Chunks, 2 x 2 bis 20, 4 x 4 bis 32, 8 x 8 erst darüber (bei höchstens 32 Chunks
// Sichtweite also nie). Jeder Schritt verdoppelt nur, und jeder Wechsel wird überblendet.
inline float splitDist(int level) { static const float D[LEVELS + 1] = {0.f, 0.f, 12.f * 16.f, 20.f * 16.f, 34.f * 16.f}; return D[std::max(0, std::min(LEVELS, level))]; }
inline int tileChunks(int level) { return tileBlocks(level) / 16; }
inline int64_t ckey(int cx, int cz) { return (int64_t(cx) << 32) ^ int64_t(uint32_t(cz)); }
// Schlüssel einer Kachel: Stufe in den obersten Bits
inline uint64_t tkey(int level, int tx, int tz) {
    return (uint64_t(uint32_t(level)) << 56) ^ (uint64_t(uint32_t(tx) & 0xFFFFFFF) << 28) ^ uint64_t(uint32_t(tz) & 0xFFFFFFF);
}

inline uint16_t to565(float r, float g, float b) {
    auto q = [](float v, int m) { return int(std::lround(std::min(1.f, std::max(0.f, v)) * float(m))); };
    return uint16_t((q(r, 31) << 11) | (q(g, 63) << 5) | q(b, 31));
}
inline void from565(uint16_t c, float& r, float& g, float& b) { r = float(c >> 11) / 31.f; g = float((c >> 5) & 63) / 63.f; b = float(c & 31) / 31.f; }
// Palette: Texel (i % PAL, i / PAL) hat die Farbe i
inline void buildPalette(std::vector<uint8_t>& px) {
    px.assign(size_t(PAL) * PAL * 4, 255);
    for (int i = 0; i < PAL * PAL; ++i) {
        float r, g, b; from565(uint16_t(i), r, g, b);
        px[size_t(i) * 4 + 0] = uint8_t(std::lround(r * 255.f));
        px[size_t(i) * 4 + 1] = uint8_t(std::lround(g * 255.f));
        px[size_t(i) * 4 + 2] = uint8_t(std::lround(b * 255.f));
    }
}

// Mittlere Farbe jeder Atlaskachel (sichtbare Pixel). Kacheln mit Löchern (Laub) werden etwas dunkler, weil man durch die
// Löcher ins schattige Innere sieht.
struct TileColors {
    std::vector<float> rgb;  // je Kachel 3 Werte
    bool ready = false;
    void build(const std::vector<uint8_t>& atlas) {
        rgb.assign(size_t(ATLAS_N) * ATLAS_N * 3, 0.5f);
        for (int t = 0; t < ATLAS_N * ATLAS_N; ++t) {
            const int tx = (t % ATLAS_N) * TILE_PX, ty = (t / ATLAS_N) * TILE_PX;
            double s[3] = {0, 0, 0};
            int n = 0;
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* p = &atlas[(size_t(ty + y) * ATLAS_PX + size_t(tx + x)) * 4];
                    if (p[3] < 128) continue;
                    s[0] += p[0]; s[1] += p[1]; s[2] += p[2]; ++n;
                }
            const float cover = float(n) / float(TILE_PX * TILE_PX);
            const float dark = n ? 0.70f + 0.30f * cover : 1.f;
            for (int k = 0; k < 3; ++k) rgb[size_t(t) * 3 + size_t(k)] = n ? float(s[k] / n / 255.0) * dark : 0.5f;
        }
        ready = true;
    }
    const float* of(int tile) const {
        static const float grey[3] = {0.5f, 0.5f, 0.5f};
        if (rgb.empty()) return grey;  // ab 2.11 (noch) ohne Atlas: grau statt Absturz
        return &rgb[size_t(std::max(0, std::min(ATLAS_N * ATLAS_N - 1, tile))) * 3];
    }
};

// ab 2.12 Schwefelsud leuchtet im LOD wie im Mesher (Lampenlicht 0,3 in Farbe 15)
constexpr uint8_t SUD_LAMP = 77, SUD_LAMP_C = 15;
// Zusammenfassung einer Spalte
struct ColSum {
    uint8_t h = 0;      // oberste sichtbare Zelle des Bodens + 1 (bei Wasser: Wasseroberfläche)
    uint8_t water = 0;  // 1 = Wasser oben, 2 = Schwefelsud oben (ab 2.12)
    uint16_t top = 0, side = 0;  // Farben (5-6-5); side: ab 2.10 nur das oberste Band der Wand (1 Block, etwa die Grasseite)
    // ab 2.10 Wand darunter in Bändern wie im echten Gelände: midD Blöcke mid (etwa Erde), darunter deep (etwa Stein)
    uint16_t mid = 0, deep = 0;
    uint8_t midD = 0;
    // ab 2.10 Baumkrone über der obersten Schicht (Boden oder Insel): Laub von cBot bis cTop (0 = keine); trunk = Stamm unter
    // der Krone bis hinunter auf die Schicht. Bis 2.09 zählte die Krone zum Boden und wurde zur Säule bis zum Boden.
    uint8_t cBot = 0, cTop = 0, trunk = 0, tBot = 0;  // tBot: Fuß des Stamms (Oberkante der Schicht darunter)
    uint16_t cCol = 0, tCol = 0;
    // schwebende Schicht darüber (Himmelsinseln, weite Überhänge): Unterkante iBot, Oberkante iTop (0 = keine). Ohne sie würde
    // eine Insel zu einer Säule vom Boden bis zu ihr. iSide (ab 2.10): oberstes Band der Wand; iDeep: darunter und Unterseite.
    uint8_t iBot = 0, iTop = 0;
    uint16_t iCol = 0, iSide = 0, iDeep = 0;
};
constexpr int FLOAT_GAP = 10;  // so viel Luft unter einem Abschnitt macht ihn (ohne Inselangabe) zum schwebenden
// unterste Inselzelle je Spalte eines Chunks (0 = keine Insel); near(x0, z0, x1, z1, out) liefert die Inseln in der Nähe
template <class NearFn> void islandLow(int cx, int cz, NearFn&& near, uint8_t out[256]) {
    std::fill(out, out + 256, uint8_t(0));
    std::vector<wgen::Gen::Island> isl;
    near(cx * 16.0, cz * 16.0, cx * 16.0 + 16, cz * 16.0 + 16, isl);
    for (const auto& is : isl)
        for (int z = 0; z < 16; ++z)
            for (int x = 0; x < 16; ++x) {
                int top, bottom, pond;
                if (!wgen::Gen::islandColumn(is, cx * 16 + x, cz * 16 + z, top, bottom, pond)) continue;
                uint8_t& o = out[z * 16 + x];
                const int b = std::max(1, std::min(CY - 1, bottom));
                if (!o || b < o) o = uint8_t(b);
            }
}
using ChunkSum = std::array<ColSum, 256>;  // Index z*16 + x

// Kachel wie im Mesher (mit den Gras-Farben der Wald-Biome)
inline int surfaceTile(uint8_t b, int face, uint8_t meta, uint8_t biome) {
    int t = tileFor(b, face, meta);
    if (b == GRASS && !(meta & GRASS_GREEN)) {
        if (biome == wgen::RUBY_FOREST) t = t == TILE_GRASS_TOP ? TILE_RUBY_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUBY_GRASS_SIDE : t);
        else if (biome == wgen::AZURE_FOREST) t = t == TILE_GRASS_TOP ? TILE_AZURE_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_AZURE_GRASS_SIDE : t);
        else if (biome == wgen::RUST_WOOD) t = t == TILE_GRASS_TOP ? TILE_RUST_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUST_GRASS_SIDE : t);
    }
    return t;
}

// ab 2.10: Laub (und Hüte der Großpilze) bilden Kronen, Stämme (und Pilzstiele) tragen sie
inline bool canopyBlock(uint8_t b) { return isLeaves(b) || b == MUSH_CAP_B; }
inline bool trunkBlock(uint8_t b) { return isLog(b) || b == MUSH_STEM_B; }

// blocks/meta wie im Chunk ((y*16+z)*16+x), biome je Spalte (z*16+x)
inline void summarize(const uint8_t* blocks, const uint8_t* meta, const uint8_t* biome, const TileColors& tc, ChunkSum& out,
                      const uint8_t* islLo = nullptr) {
    const float* wc = tc.of(TILE_WATER);
    for (int z = 0; z < 16; ++z)
        for (int x = 0; x < 16; ++x) {
            ColSum& s = out[size_t(z * 16 + x)];
            s = ColSum();
            const uint8_t bio = biome ? biome[z * 16 + x] : 0;
            int y = CY - 1;
            auto at = [&](int yy) { return blocks[(yy * 16 + z) * 16 + x]; };
            auto mt = [&](int yy) { return meta ? meta[(yy * 16 + z) * 16 + x] : uint8_t(0); };
            auto col = [&](int yy, int face) { const float* c = tc.of(surfaceTile(at(yy), face, mt(yy), bio)); return to565(c[0], c[1], c[2]); };
            // Wandfarben unter der Oberkante yt: das zweite Material (mid, wie viele Blöcke) und das dritte (deep); Luft beendet
            auto bands = [&](int yt, uint16_t& mid, uint16_t& deep, uint8_t& midD) {
                int yy = yt - 1;
                if (yy <= 0 || wmap::seeThrough(at(yy)) || at(yy) == WATER || at(yy) == SUD) { mid = deep = col(yt, 4); midD = 0; return; }
                const uint8_t b1 = at(yy);
                int d = 0;
                while (yy > 0 && at(yy) == b1 && d < 15) { ++d; --yy; }
                mid = col(yt - 1, 4); midD = uint8_t(d);
                deep = (yy > 0 && !wmap::seeThrough(at(yy)) && at(yy) != WATER && at(yy) != SUD) ? col(yy, 4) : mid;
            };
            while (y > 0 && wmap::seeThrough(at(y))) --y;
            // ab 2.10 Krone oben abschälen: Laub samt Lücken darin; darunter der Stamm (falls einer hier steht) bis auf die Schicht
            if (canopyBlock(at(y))) {
                const int ct = y + 1;
                int cb = y, g = y;
                const uint16_t cc = col(y, 2);
                // die Krone ist der oberste zusammenhängende Laubteil (Lücken bis 3 Blöcke); tiefer hängendes Laub, etwa die unteren
                // Etagen der Rubinbäume, zählt nicht dazu (sonst würde die Krone zur Laubsäule bis zum Boden)
                bool inCrown = true;
                int air = 0, maxAir = 0;  // längste Luftlücke zwischen Krone und Stamm
                while (g > 0 && (canopyBlock(at(g)) || wmap::seeThrough(at(g)))) {
                    if (canopyBlock(at(g))) { if (inCrown) cb = g; air = 0; }
                    else { ++air; maxAir = std::max(maxAir, air); if (inCrown && cb - g > 3) inCrown = false; }
                    --g;
                }
                if (g > 0 && trunkBlock(at(g))) {
                    // nur ein Stamm direkt unter der Krone gehört zu ihr (nicht etwa der Baum am Boden unter einer Inselkrone)
                    if (maxAir <= 8) { s.trunk = 1; s.tCol = col(g, 4); }
                    while (g > 0 && (trunkBlock(at(g)) || canopyBlock(at(g)) || wmap::seeThrough(at(g)))) --g;
                    s.tBot = uint8_t(std::min(CY - 1, g + 1));
                }
                s.cTop = uint8_t(std::min(CY, ct)); s.cBot = uint8_t(cb); s.cCol = cc;
                y = std::max(g, 0);
            }
            // schwebende Insel: wo sie liegt, sagt der Generator (islLo = unterste mögliche Inselzelle der Spalte, 0 = keine). Ihre
            // Spitzen hängen bis 4 Blöcke über den Boden; an der Luft darunter allein wäre sie nicht sicher zu erkennen, und ohne
            // diese Angabe würde sie zur Säule bis zum Boden.
            if (islLo && islLo[z * 16 + x] && y >= islLo[z * 16 + x]) {
                const int lo = islLo[z * 16 + x], topY = y;
                int bot = lo;
                while (bot < topY && wmap::seeThrough(at(bot))) ++bot;
                int g = lo - 1;
                while (g > 0 && wmap::seeThrough(at(g))) --g;
                const uint8_t b0 = at(topY);
                s.iTop = uint8_t(std::min(CY, topY + 1)); s.iBot = uint8_t(bot);
                s.iCol = b0 == WATER ? to565(wc[0], wc[1], wc[2]) : col(topY, 2);
                s.iSide = col(topY, 4); s.iDeep = col(bot, 4);
                y = std::max(g, 0);
            } else {
                // sonst: Abschnitt (kleine Lücken gehören dazu) mit mindestens FLOAT_GAP Luft darunter, hoch über dem Meer und
                // höchstens 30 dick: schwebt auch (Überhänge, Inselränder ohne Angabe des Generators)
                int topY = y, runBot = y;
                while (runBot > 1) {
                    while (runBot - 1 > 0 && !wmap::seeThrough(at(runBot - 1))) --runBot;
                    int g = runBot - 1;
                    while (g > 0 && wmap::seeThrough(at(g))) --g;
                    if (g <= 0) break;
                    if ((runBot - 1) - g >= FLOAT_GAP && runBot > SEA_LEVEL + 8 && topY - runBot <= 30) {
                        const uint8_t b0 = at(topY);
                        s.iTop = uint8_t(std::min(CY, topY + 1)); s.iBot = uint8_t(runBot);
                        s.iCol = b0 == WATER ? to565(wc[0], wc[1], wc[2]) : col(topY, 2);
                        s.iSide = col(topY, 4); s.iDeep = col(runBot, 4);
                        y = g;
                        break;
                    }
                    if ((runBot - 1) - g >= FLOAT_GAP) break;  // große Lücke, aber kein schwebender Abschnitt (Höhle): Boden bleibt oben
                    runBot = g;
                }
            }
            uint8_t b = at(y);
            if (b == WATER || b == SUD || isLava(b)) {  // (ab 2.12 auch der Sud des Schwefelbruchs)
                const int surf = y;
                int yy = y;
                while (yy > 0 && (at(yy) == WATER || at(yy) == SUD || isLava(at(yy)) || wmap::seeThrough(at(yy)))) --yy;
                const uint8_t g = at(yy);
                const int depth = surf - yy;
                const float* gc = tc.of(surfaceTile(g, 2, mt(yy), bio));
                const float* lc = b == WATER ? wc : tc.of(tileFor(b, 2));
                float c[3];
                if (b == WATER) {
                    // wie der Wasser-Shader: Tiefenklasse 1..7, tiefes Wasser dunkler (bis halb so hell) und dichter (80 bis 94 Prozent
                    // deckend); der Grund darunter bekommt mit der Tiefe weniger Himmelslicht
                    const float dn = std::min(1.f, std::max(0.f, float(depth - 1) / 6.f));
                    const float a = 0.80f * (0.82f + 0.36f * dn), wl = 1.f - 0.5f * dn;
                    const float gl = std::max(0.17f, 1.f - 0.11f * float(depth));
                    for (int k = 0; k < 3; ++k) c[k] = lc[k] * wl * a + gc[k] * gl * (1.f - a);
                } else {
                    for (int k = 0; k < 3; ++k) c[k] = lc[k];
                }
                s.h = uint8_t(surf + 1); s.water = b == SUD ? 2 : 1;
                s.top = to565(c[0], c[1], c[2]);
                // Seite: der Grund unter dem Wasser (eine Pfütze auf dem Berg färbt sonst die ganze Bergwand blau)
                s.side = yy > 0 ? col(yy, 4) : s.top;
                if (yy > 0) bands(yy, s.mid, s.deep, s.midD); else { s.mid = s.deep = s.side; }
                continue;
            }
            s.h = uint8_t(std::min(CY, y + 1));
            s.top = col(y, 2);
            s.side = col(y, 4);
            bands(y, s.mid, s.deep, s.midD);
        }
}

// Gemeinsamer Speicher der Zusammenfassungen (Haupt-Thread und LOD-Threads), mit Sperre
// pinned: veränderte Chunks (aus dem echten Inhalt); sie gehen immer vor und werden nie weggeworfen
struct SumStore {
    std::mutex m;
    std::unordered_map<int64_t, std::shared_ptr<const ChunkSum>> map, pinned;
    uint32_t epoch = 0;
    std::shared_ptr<const ChunkSum> get(int cx, int cz) {
        std::lock_guard<std::mutex> l(m);
        auto ip = pinned.find(ckey(cx, cz));
        if (ip != pinned.end()) return ip->second;
        auto it = map.find(ckey(cx, cz));
        return it == map.end() ? nullptr : it->second;
    }
    void put(int cx, int cz, std::shared_ptr<const ChunkSum> s) { std::lock_guard<std::mutex> l(m); map[ckey(cx, cz)] = std::move(s); }
    // aus einem LOD-Thread: nur, wenn die Welt inzwischen nicht gewechselt hat
    void putIf(uint32_t ep, int cx, int cz, std::shared_ptr<const ChunkSum> s) { std::lock_guard<std::mutex> l(m); if (ep == epoch) map[ckey(cx, cz)] = std::move(s); }
    void pin(int cx, int cz, std::shared_ptr<const ChunkSum> s) { std::lock_guard<std::mutex> l(m); pinned[ckey(cx, cz)] = std::move(s); }
    void clear() { std::lock_guard<std::mutex> l(m); map.clear(); pinned.clear(); ++epoch; }
    size_t size() { std::lock_guard<std::mutex> l(m); return map.size(); }
    // weit entfernte wegwerfen (Radius in Chunks)
    void trim(int pcx, int pcz, int r) {
        std::lock_guard<std::mutex> l(m);
        for (auto it = map.begin(); it != map.end();) {
            const int cx = int(it->first >> 32), cz = int(int32_t(uint32_t(it->first & 0xffffffffu)));
            const int64_t dx = cx - pcx, dz = cz - pcz;
            it = (dx * dx + dz * dz > int64_t(r) * r) ? map.erase(it) : std::next(it);
        }
    }
};

// ab 2.00: Chunks, die ein LOD-Thread erzeugt hat, werden (wie im Spielstand lauflängenkodiert, meist wenige KB) aufgehoben.
// Braucht das Spiel den Chunk später echt, packt der Erzeuger-Thread ihn nur aus, statt ihn ein zweites Mal zu erzeugen
// (vorher wurde jeder Chunk beim Näherkommen zweimal erzeugt: einmal fürs LOD, einmal echt).
struct RawEntry { std::shared_ptr<const std::vector<uint8_t>> rec; std::shared_ptr<const std::array<uint8_t, 256>> biome; };
struct RawCache {
    std::mutex m;
    std::unordered_map<int64_t, RawEntry> map;
    uint32_t epoch = 0;
    static constexpr size_t CAP = 4000;
    void putIf(uint32_t ep, int cx, int cz, RawEntry e) { std::lock_guard<std::mutex> l(m); if (ep == epoch && map.size() < CAP) map[ckey(cx, cz)] = std::move(e); }
    bool take(int cx, int cz, RawEntry& out) {
        std::lock_guard<std::mutex> l(m);
        auto it = map.find(ckey(cx, cz));
        if (it == map.end()) return false;
        out = std::move(it->second); map.erase(it); return true;
    }
    void clear() { std::lock_guard<std::mutex> l(m); map.clear(); ++epoch; }
    size_t size() { std::lock_guard<std::mutex> l(m); return map.size(); }
    size_t bytes() { std::lock_guard<std::mutex> l(m); size_t b = 0; for (auto& kv : map) b += kv.second.rec ? kv.second.rec->size() : 0; return b; }
    void trim(int pcx, int pcz, int r) {
        std::lock_guard<std::mutex> l(m);
        for (auto it = map.begin(); it != map.end();) {
            const int cx = int(it->first >> 32), cz = int(int32_t(uint32_t(it->first & 0xffffffffu)));
            const int64_t dx = cx - pcx, dz = cz - pcz;
            it = (dx * dx + dz * dz > int64_t(r) * r) ? map.erase(it) : std::next(it);
        }
    }
};
// Datensatz wie World::encodeChunk (lesbar mit World::decodeRecord)
inline void encodeRaw(int cx, int cz, const uint8_t* d, const uint8_t* md, std::vector<uint8_t>& out) {
    World::encodeRaw(cx, cz, d, md, out);
    out.shrink_to_fit();
}

// Ecke eines LOD-Meshs: Lage relativ zur Kachel (Gleitkomma, eine Kachel ist bis 512 Blöcke breit), sonst wie PackedVertex
struct LodVertex { float x, y, z; uint16_t u, v; uint8_t shade, torch, sky, blue; uint8_t lamp, lampC, pad0, pad1; };
static_assert(sizeof(LodVertex) == 24, "LodVertex 24 Byte");

struct TileMesh {
    std::vector<LodVertex> v;
    std::vector<uint32_t> idx;
    float minY = 0.f, maxY = 0.f;
};

inline void paletteUV(uint16_t c, uint16_t& u, uint16_t& v) {
    const int px = c % PAL, py = c / PAL;
    u = uint16_t(std::lround((float(px) + 0.5f) / float(PAL) * 65535.f));
    v = uint16_t(std::lround((float(py) + 0.5f) / float(PAL) * 65535.f));
}

// Kachel (Stufe level, Kachelkoordinaten tx/tz) bauen. sum(cx, cz) liefert die Zusammenfassung eines Chunks.
// Lage der Ecken relativ zur Kachelecke (tx * tileBlocks, tz * tileBlocks).
template <class SumFn> void buildTile(int level, int tx, int tz, SumFn&& sum, TileMesh& out) {
    out.v.clear(); out.idx.clear();
    const int s = voxSize(level), N = TILE_VOX;
    const size_t NN = size_t(N) * N;
    const int X0 = tx * tileBlocks(level), Z0 = tz * tileBlocks(level);
    const int cx0 = X0 >> 4, cz0 = Z0 >> 4, nc = std::max(1, tileChunks(level));
    std::vector<const ChunkSum*> cs(size_t(nc) * nc, nullptr);
    std::vector<std::shared_ptr<const ChunkSum>> keep;
    keep.reserve(cs.size());
    for (int a = 0; a < nc; ++a)
        for (int b = 0; b < nc; ++b) { auto p = sum(cx0 + a, cz0 + b); cs[size_t(a * nc + b)] = p.get(); keep.push_back(std::move(p)); }
    // Voxel: mittlere Höhe, mittlere Farben
    std::vector<int> H(NN, 0), IT(NN, 0), IB(NN, 0), MD(NN, 0), KT(NN, 0), KB(NN, 0), TRo(NN, -1);
    std::vector<uint16_t> CT(NN, 0), CS(NN, 0), CM(NN, 0), CD(NN, 0), CI(NN, 0), CIS(NN, 0), CID(NN, 0), KC(NN, 0), TC(NN, 0);
    std::vector<uint8_t> WV(NN, 0);  // Wasser oben: Oberfläche wie im Mesher 0,1 unter der Blockkante
    std::vector<uint8_t> SV(NN, 0);  // ab 2.12 davon Schwefelsud: leuchtet schwach wie im Mesher
    struct Acc { double v[3] = {0, 0, 0}; void add(uint16_t c) { float r, g, b; from565(c, r, g, b); v[0] += r; v[1] += g; v[2] += b; }
                 uint16_t mean(int n) const { return to565(float(v[0] / n), float(v[1] / n), float(v[2] / n)); } };
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            double hs = 0, it = 0, ib = 0, md = 0, kt = 0, kb = 0;
            Acc t, sd, mi, dp, ic, is, id, kc;
            int n = 0, water = 0, sud = 0, isl = 0, can = 0, trunkAt = -1, trunkBot = 0;
            uint16_t trunkCol = 0;
            int islCount = 0, colCount = 0;
            for (int a = 0; a < s; ++a)
                for (int b = 0; b < s; ++b) {
                    const int bx = i * s + a, bz = j * s + b;
                    const ChunkSum* c = cs[size_t((bx >> 4) * nc + (bz >> 4))];
                    if (!c) continue;
                    ++colCount; islCount += (*c)[size_t((bz & 15) * 16 + (bx & 15))].iTop != 0;
                }
            const bool islVox = colCount && islCount * 2 >= colCount;
            for (int a = 0; a < s; ++a)
                for (int b = 0; b < s; ++b) {
                    const int bx = i * s + a, bz = j * s + b;  // Block in der Kachel
                    const ChunkSum* c = cs[size_t((bx >> 4) * nc + (bz >> 4))];
                    if (!c) continue;
                    const ColSum& q = (*c)[size_t((bz & 15) * 16 + (bx & 15))];
                    if (q.cTop) {  // ab 2.10 Krone
                        ++can; kt += q.cTop; kb += q.cBot; kc.add(q.cCol);
                        if (q.trunk && trunkAt < 0) { trunkAt = a * s + b; trunkCol = q.tCol; trunkBot = q.tBot; }
                    }
                    // schwebende Schicht in der Minderheit (Inselrand, Höhle unter dem Berg): ihre Oberkante zählt als Boden, damit keine
                    // Delle entsteht
                    if (q.iTop && !islVox && !q.water && int(q.iBot) - int(q.h) < 14) {  // (nicht über Wasser und nicht weit oben: Inselränder nicht)
                        hs += q.iTop; t.add(q.iCol); sd.add(q.iSide); mi.add(q.iDeep); dp.add(q.iDeep);
                        ++n;
                        continue;
                    }
                    hs += q.h; t.add(q.top); sd.add(q.side); mi.add(q.mid); dp.add(q.deep); md += q.midD;
                    water += q.water != 0; sud += q.water == 2; ++n;
                    if (q.iTop) { ++isl; it += q.iTop; ib += q.iBot; ic.add(q.iCol); is.add(q.iSide); id.add(q.iDeep); }
                }
            const size_t k = size_t(i * N + j);
            if (!n) { H[k] = -1; continue; }
            // Wasser: wenn die Hälfte der Spalten Wasser ist, liegt die Oberfläche glatt auf dem Wasserspiegel
            H[k] = int(std::lround(hs / n));
            WV[k] = water * 2 >= n;
            SV[k] = WV[k] && sud * 2 >= water;
            if (WV[k] && !SV[k] && H[k] < SEA_LEVEL + 1 && H[k] > SEA_LEVEL - 4) H[k] = SEA_LEVEL + 1;
            CT[k] = t.mean(n);
            CS[k] = WV[k] ? CT[k] : sd.mean(n);
            CM[k] = WV[k] ? CT[k] : mi.mean(n);
            CD[k] = WV[k] ? CT[k] : dp.mean(n);
            MD[k] = int(std::lround(md / n));
            if (islVox && isl > 0) {  // schwebende Schicht, wenn sie mindestens die Hälfte der Spalten bedeckt
                IT[k] = int(std::lround(it / isl)); IB[k] = std::min(IT[k] - 1, int(std::lround(ib / isl)));
                CI[k] = ic.mean(isl); CIS[k] = is.mean(isl); CID[k] = id.mean(isl);
            }
            // ab 2.10 Krone, wenn sie mindestens 40 Prozent der Spalten bedeckt (einzelne Bäume verschwinden erst in groben Stufen)
            if (can * 5 >= n * 2) {
                const int support = IT[k] ? IT[k] : H[k];
                const int ktop = int(std::lround(kt / can));
                const int kbot = std::max(support, int(std::lround(kb / can)));
                if (ktop > kbot) {
                    KT[k] = ktop; KB[k] = kbot; KC[k] = kc.mean(can);
                    // Stamm nur in den feinen Stufen, und nur, wenn er auf dem steht, was hier gezeichnet wird (sonst würde etwa der Baum
                    // einer Insel, die in diesem Voxel nicht vorkommt, zur Säule bis zum Meer)
                    if (s <= 2 && trunkAt >= 0 && kbot > support && std::abs(trunkBot - support) <= 2) { TRo[k] = trunkAt; TC[k] = trunkCol; }
                }
            }
        }
    float minY = 1e9f, maxY = -1e9f;
    // footMul (ab 2.04): Helligkeit der Ecken 0 und 3 (bei Wänden die untere Kante): Felsfüße und Stufen unten dunkler
    auto quad = [&](float ax, float ay, float az, float bx, float by, float bz, float cx, float cy, float cz, float dx, float dy, float dz,
                    uint16_t col, float shade, float footMul = 1.f, uint8_t lamp = 0) {
        uint16_t u, v; paletteUV(col, u, v);
        const uint32_t b0 = uint32_t(out.v.size());
        const uint8_t sh = uint8_t(std::lround(std::min(1.f, shade) * 255.f));
        const uint8_t shFoot = uint8_t(std::lround(std::min(1.f, shade * footMul) * 255.f));
        const float P[4][3] = {{ax, ay, az}, {bx, by, bz}, {cx, cy, cz}, {dx, dy, dz}};
        for (int q = 0; q < 4; ++q) {
            LodVertex lv{};
            lv.x = P[q][0]; lv.y = P[q][1]; lv.z = P[q][2];
            lv.u = u; lv.v = v; lv.shade = (q == 0 || q == 3) ? shFoot : sh; lv.torch = 0; lv.sky = 255; lv.blue = 0;
            lv.lamp = lamp; lv.lampC = lamp ? SUD_LAMP_C : 0;  // ab 2.12 Sud: schwaches Eigenleuchten in Lampenfarbe 15 wie im Mesher
            out.v.push_back(lv);
            minY = std::min(minY, P[q][1]); maxY = std::max(maxY, P[q][1]);
        }
        for (uint32_t q : {0u, 1u, 2u, 0u, 2u, 3u}) out.idx.push_back(b0 + q);
    };
    // senkrechte Wand von lo bis hi auf der Seite dir (0 +x, 1 -x, 2 +z, 3 -z) eines Rechtecks [x0,x1] x [z0,z1]
    auto wallQ = [&](int dir, float x0, float x1, float z0, float z1, float lo, float hi, uint16_t col, float shade, float fm = 1.f, uint8_t lamp = 0) {
        if (hi <= lo) return;
        if (dir == 0) quad(x1, lo, z0, x1, hi, z0, x1, hi, z1, x1, lo, z1, col, shade, fm, lamp);
        else if (dir == 1) quad(x0, lo, z1, x0, hi, z1, x0, hi, z0, x0, lo, z0, col, shade, fm, lamp);
        else if (dir == 2) quad(x1, lo, z1, x1, hi, z1, x0, hi, z1, x0, lo, z1, col, shade, fm, lamp);
        else quad(x0, lo, z0, x0, hi, z0, x1, hi, z0, x1, lo, z0, col, shade, fm, lamp);
    };
    // Flächenhelligkeit wie im Mesher (oben 1, x 0,8, z 0,9), dazu im Mittel etwas Ecken-Verdunklung an den Seiten
    const float SH_TOP = 1.0f, SH_X = 0.80f * 0.93f, SH_Z = 0.90f * 0.93f;
    // ab 2.04 grobe Ecken-Verdunklung: Felder, neben denen das Gelände höher ist (Talböden, Fuß von Hängen), sind etwas dunkler
    std::vector<uint8_t> AL(NN, 0);
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            const int h = H[size_t(i * N + j)];
            if (h < 0) continue;
            int cnt = 0;
            const int NB[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const auto& d : NB) {
                const int a = i + d[0], b = j + d[1];
                if (a >= 0 && b >= 0 && a < N && b < N && std::max(H[size_t(a * N + b)], KT[size_t(a * N + b)] ? KB[size_t(a * N + b)] + 2 : 0) > h) ++cnt;
            }
            if (KT[size_t(i * N + j)]) ++cnt;  // ab 2.10 unter der eigenen Krone schattig
            AL[size_t(i * N + j)] = uint8_t(std::min(3, cnt));
        }
    const float AL_MUL[4] = {1.f, 0.93f, 0.86f, 0.80f};
    const float FOOT = 0.72f;  // untere Kante einer Stufe zum Nachbarn
    // gleiche waagerechte Felder zu Rechtecken zusammenfassen: has(k), same(k, k2), put(i, j, w, d)
    auto greedy = [&](auto has, auto same, auto put) {
        std::vector<uint8_t> done(NN, 0);
        for (int j = 0; j < N; ++j)
            for (int i = 0; i < N; ++i) {
                const size_t k = size_t(i * N + j);
                if (done[k] || !has(k)) continue;
                auto ok = [&](int a, int b) { const size_t q = size_t(a * N + b); return !done[q] && has(q) && same(k, q); };
                int w = 1;
                while (i + w < N && ok(i + w, j)) ++w;
                int d = 1;
                for (bool go = true; go && j + d < N; ) {
                    for (int a = 0; a < w; ++a) if (!ok(i + a, j + d)) { go = false; break; }
                    if (go) ++d;
                }
                for (int a = 0; a < w; ++a) for (int b = 0; b < d; ++b) done[size_t((i + a) * N + j + b)] = 1;
                put(i, j, w, d);
            }
    };
    // --- Oberseiten: gleiche Höhe und Farbe zu Rechtecken zusammenfassen ---
    greedy([&](size_t k) { return H[k] >= 0; },
           [&](size_t k, size_t q) { return H[q] == H[k] && CT[q] == CT[k] && WV[q] == WV[k] && SV[q] == SV[k] && (WV[q] ? 0 : AL[q]) == (WV[k] ? 0 : AL[k]); },
           [&](int i, int j, int w, int d) {
               const size_t k = size_t(i * N + j);
               const uint8_t wv = WV[k], al = wv ? 0 : AL[k];
               const float x0 = float(i * s), x1 = float((i + w) * s), z0 = float(j * s), z1 = float((j + d) * s), y = float(H[k]) - (wv ? 0.1f : 0.f);
               quad(x0, y, z0, x0, y, z1, x1, y, z1, x1, y, z0, CT[k], SH_TOP * AL_MUL[al], 1.f, SV[k] ? SUD_LAMP : 0);  // gegen den Uhrzeigersinn von oben
           });
    // --- Seiten: Wand zum niedrigeren Nachbarn; am Kachelrand eine Schürze nach unten ---
    // ab 2.10 in Bändern wie im echten Gelände: oben 1 Block der Seite des obersten Blocks (Grasseite), dann das zweite Material
    // (Erde), darunter das dritte (Stein). Bis 2.09 trug die ganze Wand die Farbe des obersten Blocks.
    const int skirt = 2 * s + 3;
    auto hAt = [&](int i, int j) { return (i < 0 || j < 0 || i >= N || j >= N) ? -1 : H[size_t(i * N + j)]; };
    for (int dir = 0; dir < 4; ++dir) {
        const int di = dir == 0 ? 1 : dir == 1 ? -1 : 0, dj = dir == 2 ? 1 : dir == 3 ? -1 : 0;
        const bool alongZ = dir < 2;  // Wände entlang z zusammenfassen (Richtung x) bzw. entlang x
        for (int line = 0; line < N; ++line) {
            int runStart = -1, rTop = 0, rBot = 0, rW = 0, rS = 0, rFoot = 0, rMD = 0; uint16_t rCol = 0, rMid = 0, rDeep = 0;
            auto flush = [&](int endExcl) {
                if (runStart < 0) return;
                const float yt = float(rTop) - (rW ? 0.1f : 0.f), yb = float(rBot);
                const float fm = rFoot ? FOOT : 1.f;
                float x0, x1, z0, z1;
                if (alongZ) { x0 = float(line * s); x1 = float((line + 1) * s); z0 = float(runStart * s); z1 = float(endExcl * s); }
                else { z0 = float(line * s); z1 = float((line + 1) * s); x0 = float(runStart * s); x1 = float(endExcl * s); }
                const float sh = alongZ ? SH_X : SH_Z;
                if (rW) wallQ(dir, x0, x1, z0, z1, yb, yt, rCol, sh, fm, rS ? SUD_LAMP : 0);
                else {
                    // (ab Stufe 3 wäre das oberste Band nur noch ein Strich: dort beginnt die Wand gleich mit dem zweiten Material)
                    const float y1 = float(s >= 4 ? rTop : rTop - 1), y2 = y1 - float(rMD);
                    const float lo1 = std::max(yb, y1), lo2 = std::max(yb, y2);
                    wallQ(dir, x0, x1, z0, z1, lo1, yt, rCol, sh, lo1 <= yb ? fm : 1.f);
                    wallQ(dir, x0, x1, z0, z1, lo2, std::min(yt, y1), rMid, sh, lo2 <= yb ? fm : 1.f);
                    wallQ(dir, x0, x1, z0, z1, yb, std::min(yt, y2), rDeep, sh, fm);
                }
                runStart = -1;
            };
            for (int m = 0; m < N; ++m) {
                const int i = alongZ ? line : m, j = alongZ ? m : line;
                const int h = hAt(i, j);
                int top = -1, bot = -1, wv = 0, sv = 0, foot = 0, mdd = 0; uint16_t col = 0, cm = 0, cd = 0;
                if (h >= 0) {
                    const size_t k = size_t(i * N + j);
                    wv = WV[k]; sv = SV[k];
                    const int hn = hAt(i + di, j + dj);
                    if (hn < 0) {
                        // Kachelrand: Wie hoch das Gelände der Nachbarkachel ist, weiß diese Kachel nicht. ab 2.35 reicht die Wand bis ganz
                        // nach unten (die Säule ist dort ja massiv); steht der Nachbar gleich hoch, verdeckt er sie. Bis 2.34 hing hier nur eine
                        // kurze Schürze: Stand am Rand eine Klippe, fehlte alles darunter, und man sah durch den Berg in den Himmel.
                        top = h; bot = wv ? std::max(0, h - skirt) : 0;
                    }
                    else if (hn < h) { top = h; bot = hn; foot = 1; }               // Stufe zum Nachbarn (ab 2.04 unten dunkler)
                    col = CS[k]; cm = CM[k]; cd = CD[k]; mdd = MD[k];
                }
                if (top >= 0 && runStart >= 0 && top == rTop && bot == rBot && col == rCol && wv == rW && sv == rS && foot == rFoot && cm == rMid && cd == rDeep && mdd == rMD) continue;
                flush(m);
                if (top >= 0) { runStart = m; rTop = top; rBot = bot; rCol = col; rW = wv; rS = sv; rFoot = foot; rMid = cm; rDeep = cd; rMD = mdd; }
            }
            flush(N);
        }
    }
    const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    // --- schwebende Schichten: oben, unten und Seiten (ab 2.10 Seiten in Bändern: oben die Seite des obersten Blocks, darunter
    //     die Farbe der Unterseite) ---
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            const size_t k = size_t(i * N + j);
            if (!IT[k]) continue;
            const float x0 = float(i * s), x1 = float((i + 1) * s), z0 = float(j * s), z1 = float((j + 1) * s);
            const float yt = float(IT[k]), yb = float(IB[k]);
            quad(x0, yt, z0, x0, yt, z1, x1, yt, z1, x1, yt, z0, CI[k], SH_TOP);
            quad(x0, yb, z0, x1, yb, z0, x1, yb, z1, x0, yb, z1, CID[k], 0.60f);
            for (int d = 0; d < 4; ++d) {
                const int ni = i + D4[d][0], nj = j + D4[d][1];
                const bool in = ni >= 0 && nj >= 0 && ni < N && nj < N;
                const int nt = in ? IT[size_t(ni * N + nj)] : 0, nb = in ? IB[size_t(ni * N + nj)] : 0;
                const float sh = d < 2 ? SH_X : SH_Z;
                auto wall = [&](float lo, float hi) {
                    if (hi <= lo) return;
                    const float y1 = yt - 1.f;
                    wallQ(d, x0, x1, z0, z1, std::max(lo, y1), hi, CIS[k], sh);
                    wallQ(d, x0, x1, z0, z1, lo, std::min(hi, y1), CID[k], sh);
                };
                if (!nt) { wall(yb, yt); continue; }
                wall(std::max(yb, float(nt)), yt);   // über dem Nachbarn
                wall(yb, std::min(yt, float(nb)));   // unter dem Nachbarn
            }
        }
    // --- ab 2.10 Baumkronen: Oberseiten und Unterseiten zusammengefasst, Seiten nur, wo keine Nachbarkrone sie verdeckt ---
    const float SH_LEAF = 0.92f;
    greedy([&](size_t k) { return KT[k] > 0; }, [&](size_t k, size_t q) { return KT[q] == KT[k] && KC[q] == KC[k]; },
           [&](int i, int j, int w, int d) {
               const size_t k = size_t(i * N + j);
               const float x0 = float(i * s), x1 = float((i + w) * s), z0 = float(j * s), z1 = float((j + d) * s), y = float(KT[k]);
               quad(x0, y, z0, x0, y, z1, x1, y, z1, x1, y, z0, KC[k], SH_TOP * SH_LEAF);
           });
    greedy([&](size_t k) { return KT[k] > 0 && KB[k] > (IT[k] ? IT[k] : H[k]); }, [&](size_t k, size_t q) { return KB[q] == KB[k] && KC[q] == KC[k]; },
           [&](int i, int j, int w, int d) {
               const size_t k = size_t(i * N + j);
               const float x0 = float(i * s), x1 = float((i + w) * s), z0 = float(j * s), z1 = float((j + d) * s), y = float(KB[k]);
               quad(x0, y, z0, x1, y, z0, x1, y, z1, x0, y, z1, KC[k], 0.55f);
           });
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j) {
            const size_t k = size_t(i * N + j);
            if (!KT[k]) continue;
            const float x0 = float(i * s), x1 = float((i + 1) * s), z0 = float(j * s), z1 = float((j + 1) * s);
            const float kt = float(KT[k]), kb = float(KB[k]);
            for (int d = 0; d < 4; ++d) {
                const int ni = i + D4[d][0], nj = j + D4[d][1];
                const bool in = ni >= 0 && nj >= 0 && ni < N && nj < N;
                const size_t q = in ? size_t(ni * N + nj) : 0;
                const float ground = in ? float(std::max(H[q], IT[q])) : 0.f;  // dahinter liegendes Gelände verdeckt den unteren Teil
                const float sh = (d < 2 ? SH_X : SH_Z) * SH_LEAF;
                const float lo0 = std::max(kb, ground);
                if (!in || !KT[q]) { wallQ(d, x0, x1, z0, z1, lo0, kt, KC[k], sh); continue; }
                wallQ(d, x0, x1, z0, z1, std::max(lo0, float(KT[q])), kt, KC[k], sh);   // über der Nachbarkrone
                wallQ(d, x0, x1, z0, z1, lo0, std::min(kt, float(KB[q])), KC[k], sh);   // unter der Nachbarkrone
            }
            // Stamm (nur Stufe 1 und 2): 1 Block breit an der Stelle des echten Stamms, vom Boden bis unter die Krone
            if (TRo[k] >= 0) {
                const float bx = float(i * s + TRo[k] / s), bz = float(j * s + TRo[k] % s);
                const float lo = float(IT[k] ? IT[k] : H[k]);
                for (int d = 0; d < 4; ++d) wallQ(d, bx, bx + 1.f, bz, bz + 1.f, lo, kb, TC[k], (d < 2 ? SH_X : SH_Z) * 0.85f);
            }
        }
    out.minY = minY < 1e8f ? minY : 0.f; out.maxY = maxY > -1e8f ? maxY : 0.f;
}

// Blue Noise 64 x 64 (Void-and-Cluster): Rang 0..4095 je Pixel, gleichmäßig verteilt und ohne Klumpen. Als Schwelle für
// die Überblendung sieht das Muster viel weicher aus als ein Bayer-Raster.
inline std::vector<uint8_t> blueNoise64(uint32_t seed = 7) {
    constexpr int N = 64, NN = N * N;
    constexpr float SIG = 1.9f;
    std::vector<float> ker(NN, 0.f);
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) {
            const int dx = std::min(x, N - x), dy = std::min(y, N - y);
            ker[size_t(y * N + x)] = std::exp(-float(dx * dx + dy * dy) / (2.f * SIG * SIG));
        }
    std::vector<float> E(size_t(NN), 0.f);
    std::vector<uint8_t> on(size_t(NN), 0);
    auto add = [&](int p, float sgn) {
        const int px = p % N, py = p / N;
        for (int y = 0; y < N; ++y) {
            const int ky = ((y - py) % N + N) % N;
            for (int x = 0; x < N; ++x) E[size_t(y * N + x)] += sgn * ker[size_t(ky * N + ((x - px) % N + N) % N)];
        }
    };
    auto best = [&](bool wantOn, bool maxE) {
        int bi = -1; float bv = maxE ? -1e30f : 1e30f;
        for (int i = 0; i < NN; ++i) {
            if (bool(on[size_t(i)]) != wantOn) continue;
            if (maxE ? E[size_t(i)] > bv : E[size_t(i)] < bv) { bv = E[size_t(i)]; bi = i; }
        }
        return bi;
    };
    std::mt19937 rng(seed);
    const int start = NN / 10;
    for (int k = 0; k < start; ) { const int p = int(rng() % NN); if (!on[size_t(p)]) { on[size_t(p)] = 1; add(p, 1.f); ++k; } }
    for (int it = 0; it < 4 * NN; ++it) {  // Klumpen gegen Lücken tauschen, bis es stabil ist
        const int c = best(true, true);
        on[size_t(c)] = 0; add(c, -1.f);
        const int v = best(false, false);
        if (v == c) { on[size_t(c)] = 1; add(c, 1.f); break; }
        on[size_t(v)] = 1; add(v, 1.f);
    }
    std::vector<int> rank(size_t(NN), 0);
    std::vector<uint8_t> proto = on;
    std::vector<float> E0 = E;
    for (int r = start - 1; r >= 0; --r) { const int c = best(true, true); on[size_t(c)] = 0; add(c, -1.f); rank[size_t(c)] = r; }
    on = proto; E = E0;
    for (int r = start; r < NN; ++r) { const int v = best(false, false); on[size_t(v)] = 1; add(v, 1.f); rank[size_t(v)] = r; }
    std::vector<uint8_t> out(NN, 0);
    for (int i = 0; i < NN; ++i) out[size_t(i)] = uint8_t((rank[size_t(i)] * 256) / NN);
    return out;
}

}  // namespace lod
