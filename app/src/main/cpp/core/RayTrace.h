#pragma once
// ab 2.19 Option RAYTRACING (GRAFIK, Vorgabe AUS): Strahlen durch das Blockgitter der Umgebung.
//  * Schatten: Vom Pixel geht ein Strahl zur Sonne (nachts zum Mond) durch die echten Blöcke. Anders als die Höhenkarte der
//    Option SCHATTEN (ShadowMap.h, nur das oberste Stück je Spalte) kennt er jeden Block: Höhleneingänge, Überhänge, Fenster,
//    Laubdächer mit Lücken, Brücken und Räume unter anderen Räumen werfen und bekommen genaue Schatten.
//  * Spiegelungen: Stehendes Wasser spiegelt die Blöcke der Umgebung mit ihren Texturen, den Himmel und die Sonne.
// Dafür liegt die Umgebung des Spielers als 3D-Textur auf der Grafikeinheit: N x N Spalten mal die ganze Welthöhe, ein Byte je
// Block (umlaufend wie die Höhenkarte: Block x, z -> Texel x & 255, z & 255), dazu ein grobes Gitter aus 4 x 4 x 4 Blöcken,
// mit dem der Strahl leere Luft in großen Schritten überspringt. Diese Datei rechnet nur (ohne Grafik): Sie übersetzt einen
// Chunk in diese Bytes. Der Strahl selbst läuft im Welt-Shader (android_main.cpp, DVH_RT).
//
// Ein Byte je Block ("Code"): 0 = für Strahlen leer (Luft, Wasser, Pflanzen, Fackeln, Zäune, Scheiben ...), sonst die Nummer
// eines Materials. Aus der Nummer liest der Shader die Kacheln für oben, unten und die Seiten (kleine Tabelle als Textur).
// Der Bereich der Nummer sagt, wie der Block Licht abhält:
//   1 .. LEAF-1   sichtbar in Spiegelungen, wirft aber keinen Schatten (Glas, Buntglas, Lava)
//   LEAF .. SOLID-1  Laub: hält das halbe Licht ab
//   SOLID .. 255  fest: hält das Licht ab
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "Chunk.h"
#include "Mesher.h"     // tileFor, texHash (ab 2.24)
#include "Furniture.h"  // Quader der Möbel (ab 2.24)
#include "Lod.h"        // surfaceTile: dieselbe Kachel wie im Mesher
#include "ShadowMap.h"  // caster: was Licht abhält

namespace rt {

constexpr int N = 256;              // Spalten je Achse der 3D-Textur
constexpr int CN = N / CX;          // Chunks je Achse (16)
constexpr int BRICK = 4;            // Kantenlänge einer Zelle des groben Gitters
constexpr int REACH = 6;            // so viele Chunks um den Chunk des Spielers nutzen die Strahlen; einer mehr wird vorab gefüllt
constexpr float CLIP = 94.f;        // Strahlen enden so viele Blöcke vom Spieler (liegt ganz in den REACH Chunks)
constexpr float FADE0 = 76.f, FADE1 = 90.f;  // Schatten und Spiegelungen blenden in diesem Abstand vom Spieler aus
constexpr int CODE_LEAF = 16, CODE_SOLID = 48;
constexpr int VOX_BYTES = CX * CZ * CY;                                  // Codes eines Chunks (Anordnung wie im Chunk)
constexpr int COARSE_BYTES = (CX / BRICK) * (CZ / BRICK) * (CY / BRICK);  // grobes Gitter eines Chunks
static_assert(N % CX == 0 && CX == CZ && CX % BRICK == 0 && CY % BRICK == 0, "Raytracing-Gitter in ganzen Chunks und Zellen");
static_assert(2 * (REACH + 1) + 1 <= CN, "der gefüllte Bereich passt in die umlaufende Textur");

// Kacheln eines Materials: oben, unten, Seite; leuchtet = erscheint in der Spiegelung in voller Helligkeit (Lava, Lampen)
// (ab 2.24 mit ULTRA: emissive = wie stark es leuchtet, gloss = wie stark es spiegelt, je 0..255)
struct Material { uint16_t top = 0, bottom = 0, side = 0; uint8_t emissive = 0; uint8_t gloss = 0; };

// ----- ab 2.24 Stufe ULTRA: die Strahlen sehen alles, was in der Welt steht -----
// Auch Blöcke, die kein ganzer Würfel sind, bekommen einen Code; dazu hat jeder Block ein zweites Byte, seine Form (siehe
// ShapeDef unten). Die Bereiche der Codes liegen anders als oben (mehr Platz für Pflanzen):
//   1 .. X_LEAF-1     sichtbar, wirft keinen Schatten (Glas, Scheiben, Lava, Fackeln, Leuchtpilze, Schwefelkristalle)
//   X_LEAF .. X_SOLID-1  hält das halbe Licht ab (Laub, Pflanzen, Spinnweben, Leitern, Gitter)
//   X_SOLID .. 255    fest
constexpr int X_LEAF = 16, X_SOLID = 80;
inline int classOfX(uint8_t b, int meta) {
    if (b == AIR) return -1;
    if (isLava(b)) return 0;
    if (isLiquid(b) || b == SULFUR_MIST_B) return -1;
    if (b == GLASS || b == DGLASS_B || isGlassShape(b)) return 0;
    if (isPane(b)) return isBarsPane(b, meta) ? 1 : 0;
    if (isTorch(b) || b == MUSHROOM_B || b == SULFUR_CRYSTAL_B) return 0;  // leuchten selbst
    if (isCrossPlant(b) || isLeaves(b) || isLadder(b)) return 1;
    return 2;
}
// wie stark ein Block selbst leuchtet und wie stark er spiegelt (0..255)
inline uint8_t emissiveX(uint8_t b) {
    if (isLava(b)) return 255;
    if (b == PLAMP_B) return 210;
    if (isTorch(b)) return 170;
    if (b == SULFUR_CRYSTAL_B) return 120;
    if (b == MUSHROOM_B) return 100;
    return 0;
}
inline uint8_t glossX(uint8_t b, int meta) {
    if (isShaped(b)) b = shapeMatM(b, meta);  // Treppen und Stufen glänzen wie ihr Material
    if (isPlasticFurn(b)) return 110;
    switch (b) {
        case PLASTIC_B: return 110;
        case PLAMP_B: return 80;
        case MARBLE: return 60;
        case MARBLE_BRICKS: return 45;
        default: return 0;
    }
}

// -1 nichts für Strahlen, 0 sichtbar ohne Schatten, 1 Laub, 2 fest
inline int classOf(uint8_t b) {
    if (b == AIR) return -1;
    if (isLava(b)) return 0;
    if (isLiquid(b)) return -1;
    if (b == GLASS || b == DGLASS_B) return 0;
    if (!shadowmap::caster(b)) return -1;
    return isLeaves(b) ? 1 : 2;
}
// Gras hat je Wald-Biom eine eigene Farbe: 0 normal, 1 Rubinwald, 2 Azurwald, 3 Rosthain
inline int biomeClass(uint8_t biome) {
    return biome == wgen::RUBY_FOREST ? 1 : biome == wgen::AZURE_FOREST ? 2 : biome == wgen::RUST_WOOD ? 3 : 0;
}
inline uint8_t biomeOfClass(int k) {
    static const uint8_t B[4] = {uint8_t(wgen::FOREST), uint8_t(wgen::RUBY_FOREST), uint8_t(wgen::AZURE_FOREST), uint8_t(wgen::RUST_WOOD)};
    return B[k & 3];
}

// Vergibt die Nummern. Gleiche Kacheln bekommen dieselbe Nummer; ist ein Bereich voll (sehr viele verschiedene bunte Blöcke),
// teilen sich weitere Materialien die letzte Nummer des Bereichs (die Spiegelung zeigt dann deren Kachel).
struct Materials {
    Material list[256];
    uint32_t version = 1;  // zählt neue Materialien: dann muss die Tabelle neu auf die Grafikeinheit
    uint8_t fast[4][256];  // [Biom-Art][Block] für Blöcke ohne Zustand
    bool fastKnown[4][256];
    bool ext = false;      // ab 2.24 Stufe ULTRA: alle Blöcke, Bereiche X_LEAF / X_SOLID
    Materials() { reset(); }
    void reset(bool extended = false) {
        ext = extended;
        for (Material& m : list) m = Material();
        std::memset(fast, 0, sizeof fast);
        std::memset(fastKnown, 0, sizeof fastKnown);
        slow.clear(); byTiles.clear(); byPlant.clear();
        next[0] = 1; next[1] = ext ? X_LEAF : CODE_LEAF; next[2] = ext ? X_SOLID : CODE_SOLID;
        end[0] = next[1]; end[1] = next[2]; end[2] = 256;
        ++version;
    }
    uint8_t code(uint8_t b, uint8_t meta, int k) {
        if (meta == 0 && fastKnown[k][b]) return fast[k][b];
        const uint32_t key = uint32_t(b) | (uint32_t(meta) << 8) | (uint32_t(k) << 16);
        auto it = slow.find(key);
        if (it != slow.end()) return it->second;
        uint8_t c = 0;
        const int cls = ext ? classOfX(b, meta) : classOf(b);
        if (cls >= 0) {
            Material m;
            const uint8_t bio = biomeOfClass(k);
            m.top = uint16_t(lod::surfaceTile(b, 2, meta, bio));
            m.bottom = uint16_t(lod::surfaceTile(b, 3, meta, bio));
            m.side = uint16_t(lod::surfaceTile(b, 0, meta, bio));
            if (ext) { m.emissive = emissiveX(b); m.gloss = glossX(b, meta); }
            else m.emissive = (isLava(b) || b == PLAMP_B) ? 1 : 0;
            c = assign(m, cls);
        }
        if (meta == 0) { fast[k][b] = c; fastKnown[k][b] = true; }
        else slow[key] = c;
        return c;
    }
    // ab 2.24 (ULTRA) Pflanze mit eigener Kachel (Wildgras: Form und Farbe hängen von Lage und Untergrund ab)
    uint8_t plantCode(int tile) {
        auto it = byPlant.find(tile);
        if (it != byPlant.end()) return it->second;
        Material m;
        m.top = m.bottom = m.side = uint16_t(tile);
        const uint8_t c = assign(m, 1);
        byPlant[tile] = c;
        return c;
    }
    // ab 2.24 Tabelle für ULTRA: 256 x 8 Texel RGBA. Zeilen 0 bis 2 wie lut(); Zeile 3: R = leuchtet (0..255), G = spiegelt
    // (0..255); Zeilen 4 bis 6: mittlere Farbe der Kachel oben, unten, Seite (für das Licht, das von Flächen zurückfällt).
    void lutX(std::vector<uint8_t>& px, const lod::TileColors* tc) const {
        px.assign(256 * 8 * 4, 0);
        for (int c = 1; c < 256; ++c) {
            const Material& m = list[c];
            const uint16_t t[3] = {m.top, m.bottom, m.side};
            for (int r = 0; r < 3; ++r) {
                uint8_t* p = &px[size_t(r * 256 + c) * 4];
                p[0] = uint8_t(t[r] % ATLAS_N); p[1] = uint8_t(t[r] / ATLAS_N); p[2] = m.emissive ? 255 : 0; p[3] = 255;
                uint8_t* q = &px[size_t((4 + r) * 256 + c) * 4];
                const float* col = tc ? tc->of(t[r]) : nullptr;
                for (int k = 0; k < 3; ++k) q[k] = uint8_t(std::max(0.f, std::min(255.f, (col ? col[k] : 0.5f) * 255.f + 0.5f)));
                q[3] = 255;
            }
            uint8_t* p = &px[size_t(3 * 256 + c) * 4];
            p[0] = m.emissive; p[1] = m.gloss; p[2] = 0; p[3] = 255;
        }
    }
    // Tabelle für den Shader: 256 x 4 Texel RGBA. Zeile 0 oben, 1 unten, 2 Seite: R, G = Kachel (Spalte, Zeile im Atlas),
    // B = 255 leuchtet. Zeile 3 ist frei.
    void lut(std::vector<uint8_t>& px) const {
        px.assign(256 * 4 * 4, 0);
        for (int c = 1; c < 256; ++c) {
            const Material& m = list[c];
            const uint16_t t[3] = {m.top, m.bottom, m.side};
            for (int r = 0; r < 3; ++r) {
                uint8_t* p = &px[size_t(r * 256 + c) * 4];
                p[0] = uint8_t(t[r] % ATLAS_N); p[1] = uint8_t(t[r] / ATLAS_N); p[2] = m.emissive ? 255 : 0; p[3] = 255;
            }
        }
    }
private:
    uint8_t assign(const Material& m, int cls) {
        const uint64_t tk = uint64_t(m.top) | (uint64_t(m.bottom) << 16) | (uint64_t(m.side) << 32) | (uint64_t(m.emissive) << 48) | (uint64_t(cls) << 56);
        const std::pair<uint64_t, uint32_t> key{tk, m.gloss};
        auto jt = byTiles.find(key);
        if (jt != byTiles.end()) return jt->second;
        uint8_t c;
        if (next[cls] < end[cls]) { c = uint8_t(next[cls]++); list[c] = m; ++version; }
        else c = uint8_t(end[cls] - 1);
        byTiles[key] = c;
        return c;
    }
    std::unordered_map<uint32_t, uint8_t> slow;      // Blöcke mit Zustand (Farbe, Lage)
    std::map<std::pair<uint64_t, uint32_t>, uint8_t> byTiles;
    std::unordered_map<int, uint8_t> byPlant;
    int next[3], end[3];
};

// Einen Chunk übersetzen: vox bekommt VOX_BYTES Codes in der Anordnung des Chunks ((y * CZ + z) * CX + x), coarse das grobe
// Gitter ((y/4 * 4 + z/4) * 4 + x/4): 0 = nichts in der Zelle, 64 = nur Sichtbares ohne Schatten, 255 = hält Licht ab.
// Beide Anordnungen passen ohne Umsortieren zu glTexSubImage3D mit Breite = x, Höhe = z, Tiefe = y.
inline void fillChunk(const Chunk& c, Materials& M, uint8_t* vox, uint8_t* coarse) {
    const uint8_t* raw = c.raw();
    const uint8_t* meta = c.hasMeta() ? c.rawMeta() : nullptr;
    uint8_t bc[CX * CZ];
    for (int i = 0; i < CX * CZ; ++i) bc[i] = uint8_t(biomeClass(c.biome[size_t(i)]));
    static const uint8_t zeros[CX] = {};
    std::memset(coarse, 0, size_t(COARSE_BYTES));
    constexpr int QX = CX / BRICK, QZ = CZ / BRICK;
    for (int y = 0; y < CY; ++y)
        for (int z = 0; z < CZ; ++z) {
            const size_t row = (size_t(y) * CZ + size_t(z)) * CX;
            if (std::memcmp(raw + row, zeros, CX) == 0) { std::memset(vox + row, 0, CX); continue; }  // Luft (das meiste über dem Boden)
            uint8_t* cq = &coarse[(size_t(y / BRICK) * QZ + size_t(z / BRICK)) * QX];
            for (int x = 0; x < CX; ++x) {
                const uint8_t b = raw[row + x];
                uint8_t code = 0;
                if (b != AIR) {
                    const uint8_t m = meta ? meta[row + x] : uint8_t(0);
                    const int k = bc[z * CX + x];
                    code = (m == 0 && M.fastKnown[k][b]) ? M.fast[k][b] : M.code(b, m, k);
                }
                vox[row + x] = code;
                if (code) { uint8_t& q = cq[x / BRICK]; q = std::max<uint8_t>(q, code >= CODE_LEAF ? uint8_t(255) : uint8_t(64)); }
            }
        }
}

// ----- ab 2.24 Stufe ULTRA: Formen -----
// Eine Form: bis zu 6 Quader (type 0) oder zwei gekreuzte Flächen von Ecke zu Ecke (type 1: a = Abstand vom Rand, b = Höhe).
// Alle Maße in 1/200 Block (0..200).
struct ShapeDef {
    uint8_t type = 0, n = 0, a = 0, b = 0;
    uint8_t box[6][6] = {};  // x0 y0 z0 x1 y1 z1
};
inline uint8_t q200(float v) { return uint8_t(std::max(0.f, std::min(200.f, v * 200.f + 0.5f))); }
inline void addBox(ShapeDef& s, const Box& bx) {
    if (s.n >= 6) return;
    uint8_t* d = s.box[s.n++];
    d[0] = q200(bx.x0); d[1] = q200(bx.y0); d[2] = q200(bx.z0); d[3] = q200(bx.x1); d[4] = q200(bx.y1); d[5] = q200(bx.z1);
}
// Form eines Blocks, der kein ganzer Würfel ist. get / getMeta: Blöcke und Zustände der Welt (für Nachbarn: Ecktreppen, Zäune,
// Scheiben). false = dieser Block ist für Strahlen nicht da.
template <class G, class MG>
inline bool shapeOf(uint8_t b, int meta, int wx, int y, int wz, const G& get, const MG& getMeta, ShapeDef& s) {
    s = ShapeDef();
    Box bx[12];
    int n = 0;
    if (isCrossPlant(b)) {
        const bool full = b == COTTON_LOWER || b == WILD_GRASS || b == VIOLET_VINE_B || b == COBWEB_B || b == VEG_B;
        s.type = 1; s.a = q200(b == COBWEB_B ? 0.02f : 0.10f); s.b = q200(full ? 1.f : 0.95f);
        return true;
    }
    if (isStairs(b)) n = stairShapeBoxes(meta, stairShapeAt(wx, y, wz, meta, get, getMeta), bx);
    else if (isSlab(b)) { bx[0] = slabBox(meta); n = 1; }
    else if (isDoor(b)) { bx[0] = doorBox(b); n = 1; }
    else if (b == ANVIL) { anvilBoxes(bx); n = 3; }
    else if (b == RESPAWN_CORE) { respawnBoxes(bx); n = 2; }
    else if (b == GRAVE) { graveBoxes(bx); n = 2; }
    else if (isFence(b)) n = fenceBoxes(connMask(b, wx, y, wz, get, getMeta), bx, false);
    else if (isGate(b)) n = gateBoxes(meta, bx, false);
    else if (isPane(b)) {
        PanePart pp[6];
        n = isFreePane(b) ? paneFreeParts(paneSegMask(b, meta), pp) : paneParts(connMask(b, wx, y, wz, get, getMeta), meta, pp);
        for (int i = 0; i < n; ++i) bx[i] = pp[i].b;
    } else if (isFurniture(b)) {
        const int kind = isFurnB(b) ? furnKind(b) : int(FK_SAWTABLE);
        furn::Part parts[12];
        const int pn = furn::model(kind, furnRight(meta), parts);
        if (kind == FK_CHAIR) {  // Sitz, vier Beine, Lehne als ein Stück
            for (int i = 0; i < 5; ++i) bx[n++] = furn::rot(parts[i].b, furnFacing(meta));
            bx[n++] = furn::rot(furn::bx(2, 9, 12, 14, 16, 14), furnFacing(meta));
        } else if (pn <= 6) {
            for (int i = 0; i < pn; ++i) bx[n++] = furn::rot(parts[i].b, furnFacing(meta));
        } else {  // Couch: die größten Teile
            for (int i = 0; i < 5; ++i) bx[n++] = furn::rot(parts[i].b, furnFacing(meta));
        }
        for (int i = 0; i < n; ++i) bx[i].y1 = std::min(bx[i].y1, 1.f);  // (das Sägeblatt ragt über den Block hinaus)
    } else {
        Box o;
        if (!smallShape(b, o, meta)) return false;  // Fackel, Leiter
        bx[0] = o; n = 1;
    }
    for (int i = 0; i < n && i < 6; ++i) addBox(s, bx[i]);
    return s.n > 0;
}
// Vergibt die Nummern der Formen (1..255; 0 = ganzer Würfel). Gleiche Formen teilen sich eine Nummer.
struct Shapes {
    ShapeDef list[256];
    uint32_t version = 1;
    int next = 1;
    std::unordered_map<std::string, uint8_t> byKey;
    void reset() { for (ShapeDef& d : list) d = ShapeDef(); byKey.clear(); next = 1; ++version; }
    // 0 = kein Platz mehr (sehr viele verschiedene Formen): der Block bleibt für Strahlen unsichtbar
    uint8_t id(const ShapeDef& s) {
        const std::string key(reinterpret_cast<const char*>(&s), sizeof s);
        auto it = byKey.find(key);
        if (it != byKey.end()) return it->second;
        uint8_t c = 0;
        if (next < 256) { c = uint8_t(next++); list[c] = s; ++version; }
        byKey[key] = c;
        return c;
    }
    // Tabelle für den Shader: 256 x 16 Texel RGBA, Spalte = Nummer. Zeile 0: R = Art, G = Zahl der Quader, B = Rand, A = Höhe
    // (Pflanze); Zeile 1 + 2k: kleinste Ecke des Quaders k (RGB = x, y, z in 1/200), Zeile 2 + 2k: größte Ecke.
    void table(std::vector<uint8_t>& px) const {
        px.assign(256 * 16 * 4, 0);
        for (int c = 1; c < 256; ++c) {
            const ShapeDef& d = list[c];
            uint8_t* p = &px[size_t(c) * 4];
            p[0] = d.type; p[1] = d.n; p[2] = d.a; p[3] = d.b;
            for (int k = 0; k < d.n; ++k)
                for (int e = 0; e < 2; ++e) {
                    uint8_t* q = &px[size_t((1 + 2 * k + e) * 256 + c) * 4];
                    q[0] = d.box[k][e * 3]; q[1] = d.box[k][e * 3 + 1]; q[2] = d.box[k][e * 3 + 2]; q[3] = 255;
                }
        }
    }
};
// Blöcke, die für ULTRA eine Form haben (alle, die kein ganzer Würfel und kein Laub sind)
inline const BlockBoolTab g_xCubeTab{[](uint8_t b) { return fullCube(b) || isLeaves(b); }};
// Einen Chunk für ULTRA übersetzen: vox2 bekommt je Block zwei Bytes (Code, Form) in der Anordnung des Chunks, coarse das
// grobe Gitter wie fillChunk. get / getMeta liefern Blöcke und Zustände der Welt (Weltkoordinaten), für Formen am Chunkrand.
template <class G, class MG>
inline void fillChunkX(const Chunk& c, Materials& M, Shapes& S, const G& get, const MG& getMeta, uint8_t* vox2, uint8_t* coarse) {
    const uint8_t* raw = c.raw();
    const uint8_t* meta = c.hasMeta() ? c.rawMeta() : nullptr;
    uint8_t bc[CX * CZ];
    for (int i = 0; i < CX * CZ; ++i) bc[i] = uint8_t(biomeClass(c.biome[size_t(i)]));
    static const uint8_t zeros[CX] = {};
    std::memset(coarse, 0, size_t(COARSE_BYTES));
    constexpr int QX = CX / BRICK, QZ = CZ / BRICK;
    const int wx0 = c.cx * CX, wz0 = c.cz * CZ;
    for (int y = 0; y < CY; ++y)
        for (int z = 0; z < CZ; ++z) {
            const size_t row = (size_t(y) * CZ + size_t(z)) * CX;
            if (std::memcmp(raw + row, zeros, CX) == 0) { std::memset(vox2 + row * 2, 0, CX * 2); continue; }
            uint8_t* cq = &coarse[(size_t(y / BRICK) * QZ + size_t(z / BRICK)) * QX];
            for (int x = 0; x < CX; ++x) {
                const uint8_t b = raw[row + x];
                uint8_t code = 0, shp = 0;
                if (b != AIR) {
                    const uint8_t m = meta ? meta[row + x] : uint8_t(0);
                    const int k = bc[z * CX + x];
                    if (g_xCubeTab.v[b]) code = (m == 0 && M.fastKnown[k][b]) ? M.fast[k][b] : M.code(b, m, k);
                    else if (!isLiquid(b) || isLava(b)) {
                        if (isLava(b)) code = M.code(b, 0, 0);
                        else {
                            ShapeDef sd;
                            if (shapeOf(b, m, wx0 + x, y, wz0 + z, get, getMeta, sd) && (shp = S.id(sd)) != 0) {
                                if (b == WILD_GRASS) {  // Form und Farbe wie im Mesher
                                    const uint8_t g = y > 0 ? raw[row - size_t(CZ) * CX + x] : uint8_t(AIR);
                                    const uint8_t gm = (y > 0 && meta) ? meta[row - size_t(CZ) * CX + x] : uint8_t(0);
                                    int col = 0;
                                    if (g == RUBY_GRASS) col = 1;
                                    else if (g == AZURE_GRASS) col = 2;
                                    else if (g == YELLOW_GRASS) col = 3;
                                    else if (g == VIOLET_GRASS_B) col = 4;
                                    else if (g == RUST_GRASS) col = 5;
                                    else if (g == GRASS && !(gm & GRASS_GREEN)) col = k == 1 ? 1 : (k == 2 ? 2 : (k == 3 ? 5 : 0));
                                    code = M.plantCode((col == 4 ? TILE_VWG0 : col == 5 ? TILE_RUST_WG0 : TILE_WG0 + col * 12) +
                                                       int(texHash(wx0 + x, y, wz0 + z, 7) % 12u));
                                } else code = M.code(b, m, k);
                                if (!code) shp = 0;
                            }
                        }
                    }
                }
                vox2[(row + x) * 2] = code; vox2[(row + x) * 2 + 1] = shp;
                if (code) { uint8_t& q = cq[x / BRICK]; q = std::max<uint8_t>(q, code >= X_LEAF ? uint8_t(255) : uint8_t(64)); }
            }
        }
}

// Welcher Chunk steht an welcher Stelle der umlaufenden Textur, und ist er schon übertragen?
struct Slot {
    int cx = INT32_MIN, cz = INT32_MIN;
    uint8_t state = 0;  // 0 unbekannt (alter Inhalt), 1 geleert für (cx, cz), 2 gefüllt für (cx, cz), 3 gefüllt, aber vielleicht veraltet
    uint32_t uid = 0, seq = 0;  // Stand des Chunks beim Füllen (Chunk::uid, Chunk::modSeq): unverändert = nichts zu übertragen
};
inline int slotIndex(int cx, int cz) { return (cz & (CN - 1)) * CN + (cx & (CN - 1)); }

}  // namespace rt
