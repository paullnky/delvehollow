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
#include <unordered_map>
#include <vector>
#include "Chunk.h"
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
struct Material { uint16_t top = 0, bottom = 0, side = 0; uint8_t emissive = 0; };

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
    Materials() { reset(); }
    void reset() {
        for (Material& m : list) m = Material();
        std::memset(fast, 0, sizeof fast);
        std::memset(fastKnown, 0, sizeof fastKnown);
        slow.clear(); byTiles.clear();
        next[0] = 1; next[1] = CODE_LEAF; next[2] = CODE_SOLID;
        ++version;
    }
    uint8_t code(uint8_t b, uint8_t meta, int k) {
        if (meta == 0 && fastKnown[k][b]) return fast[k][b];
        const uint32_t key = uint32_t(b) | (uint32_t(meta) << 8) | (uint32_t(k) << 16);
        auto it = slow.find(key);
        if (it != slow.end()) return it->second;
        uint8_t c = 0;
        const int cls = classOf(b);
        if (cls >= 0) {
            Material m;
            const uint8_t bio = biomeOfClass(k);
            m.top = uint16_t(lod::surfaceTile(b, 2, meta, bio));
            m.bottom = uint16_t(lod::surfaceTile(b, 3, meta, bio));
            m.side = uint16_t(lod::surfaceTile(b, 0, meta, bio));
            m.emissive = (isLava(b) || b == PLAMP_B) ? 1 : 0;
            const uint64_t tk = uint64_t(m.top) | (uint64_t(m.bottom) << 16) | (uint64_t(m.side) << 32) | (uint64_t(m.emissive) << 48) | (uint64_t(cls) << 56);
            auto jt = byTiles.find(tk);
            if (jt != byTiles.end()) c = jt->second;
            else {
                static const int END[3] = {CODE_LEAF, CODE_SOLID, 256};
                if (next[cls] < END[cls]) { c = uint8_t(next[cls]++); list[c] = m; ++version; }
                else c = uint8_t(END[cls] - 1);
                byTiles[tk] = c;
            }
        }
        if (meta == 0) { fast[k][b] = c; fastKnown[k][b] = true; }
        else slow[key] = c;
        return c;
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
    std::unordered_map<uint32_t, uint8_t> slow;      // Blöcke mit Zustand (Farbe, Lage)
    std::unordered_map<uint64_t, uint8_t> byTiles;
    int next[3];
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

// Welcher Chunk steht an welcher Stelle der umlaufenden Textur, und ist er schon übertragen?
struct Slot {
    int cx = INT32_MIN, cz = INT32_MIN;
    uint8_t state = 0;  // 0 unbekannt (alter Inhalt), 1 geleert für (cx, cz), 2 gefüllt für (cx, cz), 3 gefüllt, aber vielleicht veraltet
    uint32_t uid = 0, seq = 0;  // Stand des Chunks beim Füllen (Chunk::uid, Chunk::modSeq): unverändert = nichts zu übertragen
};
inline int slotIndex(int cx, int cz) { return (cz & (CN - 1)) * CN + (cx & (CN - 1)); }

}  // namespace rt
