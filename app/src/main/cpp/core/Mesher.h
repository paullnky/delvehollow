#pragma once
#include <atomic>
#include "Atlas.h"
#include "BlockWorld.h"
#include "Furniture.h"
#include <algorithm>
#include <vector>
#ifdef DVH_OKTA
#include "Okta.h"
#endif

struct Vertex { float x, y, z; float u, v; float shade; float torch; float sky = 1.f; float blue = 0.f; float lamp = 0.f; float lampC = 0.f; float ao = 0.f; };  // blue (ab 1.54): hellblaues Phantomlicht 0..1
// lamp/lampC (ab 1.74): Licht der Kunststofflampen 0..1 und Lichtfarbe der stärksten Lampe (0..27, siehe lampLightIndex)
// shade: Helligkeit (Flächenrichtung, Ecken-Verdunklung, Himmelslicht); torch: Fackel-/Lavalicht 0..1 (warm getönt);
// sky: nur das Himmelslicht (1 = unter freiem Himmel, klein = tief in einer Höhle). Davon hängt ab, ob Tag/Nacht wirkt.
// ao (ab 2.04): Ecken-Verdunklung der vier Kachelecken einer vollen Blockfläche, je 4 Bit (Dunkelheit in halben Stufen 0..6,
// Ecke = (u > 0,5) + 2 (v > 0,5) innerhalb der Kachel); der Fragment-Shader verläuft sie gleichmäßig über die Fläche.
// 0 = keine (dann steckt eine eventuelle Verdunklung schon in shade).
struct Mesh {
    std::vector<Vertex> vertices;   // undurchsichtig (inkl. Laub mit Alpha-Test)
    std::vector<uint32_t> indices;
    std::vector<Vertex> wvertices;  // Wasser (wird separat, halbtransparent gezeichnet)
    std::vector<uint32_t> windices;
    // Höhenabschnitte (je 16 Blöcke): Indizes von sec[s] bis sec[s+1] gehören zu Abschnitt s (fürs Wegschneiden außerhalb des Blickfelds)
    static constexpr int SECTIONS = 8;
    uint32_t sec[SECTIONS + 1] = {}, wsec[SECTIONS + 1] = {};
    // ab 1.64 Verdeckungsprüfung: welche Seiten jedes Abschnitts (16x16x16) durch nicht-feste Zellen verbunden sind.
    // Bit a*6+b (Flächen wie unten: 0 +X, 1 -X, 2 +Y, 3 -Y, 4 +Z, 5 -Z). Alle Bits = offen.
    uint64_t vis[SECTIONS] = {};
    // ab 1.65: nur diese Abschnitte wurden gebaut (Bit s); Ecken von Abschnitt s: vsec[s] .. vsec[s+1] (Wasser: wvsec)
    uint8_t mask = 0xFF;
    uint32_t vsec[SECTIONS + 1] = {}, wvsec[SECTIONS + 1] = {};
    std::vector<uint32_t> leafIn;  // ab 2.33 erste Ecke jeder Fläche zwischen zwei Laubblöcken (aufsteigend); fern fallen sie weg
    void clear() { vertices.clear(); indices.clear(); wvertices.clear(); windices.clear(); leafIn.clear(); }
};

// Flächen-Reihenfolge: 0:+X 1:-X 2:+Y(oben) 3:-Y(unten) 4:+Z 5:-Z
// Phantomtruhe (ab 1.54): Seiten wie bei der Truhe, die Vorderseite (0 N, 1 O, 2 S, 3 W) steht im Blockzustand
inline int phantomChestTile(int face, int dir) {
    if (face == 2) return TILE_PH_CHEST_TOP;
    if (face == 3) return TILE_PH_CHEST_BOTTOM;
    static const int FD[6] = {1, 3, 0, 0, 2, 0};
    static const int CH[4] = {TILE_PH_CHEST_FRONT, TILE_PH_CHEST_RIGHT, TILE_PH_CHEST_BACK, TILE_PH_CHEST_LEFT};
    return CH[(FD[face] - dir + 4) & 3];
}
inline int tileFor(uint8_t b, int face, int meta = 0) {
    if (isDoor(b)) {  // ab 1.39: Vorderseite (Griff) innen, Rückseite außen, Kanten, oben/unten
        const bool up = doorUpper(b);
        const int w = (meta >= 0 && meta < WOOD_TYPES) || doorMatNew(meta) ? meta : 0;  // ab 1.71 Holzart im Blockzustand (ab 1.90 bis Rostholz, ab 1.94 Glas und Kunststoff)
        if (face == 2) return doorTileWood(TILE_DOOR_TOP, w);
        if (face == 3) return doorTileWood(TILE_DOOR_BOTTOM, w);
        static const int FD[6] = {1, 3, 0, 0, 2, 0};  // Fläche -> Himmelsrichtung
        const int s = doorSide(b), d = FD[face];
        if (d == (s + 2) % 4) return doorTileWood(up ? TILE_DOOR_UPPER : TILE_DOOR_LOWER, w);
        if (d == s) return doorTileWood(up ? TILE_DOOR_BACK_U : TILE_DOOR_BACK_L, w);
        if (d == doorHingeDir(b)) return doorTileWood(up ? TILE_DOOR_HINGE_U : TILE_DOOR_HINGE_L, w);
        return doorTileWood(up ? TILE_DOOR_LATCH_U : TILE_DOOR_LATCH_L, w);
    }
    if (isShaped(b)) b = shapeMatM(b, meta);  // ab 1.67 mit zweitem Treppenmaterial
    if (b == PLASTIC_B || isPlasticFurn(b)) return TILE_PLASTIC0 + plasticColorOf(meta);  // ab 1.73 Farbe im Zustand
    if (b == PLAMP_B) return TILE_PLAMP0 + plasticColorOf(meta);  // ab 1.75 eine Lampe für beide Fackeln
    if (b == DGLASS_B) return TILE_DGLASS0 + plasticColorOf(meta) * 16 + 15;  // ab 1.76 Buntglas: die Glaskachel in der Farbe (ganzer Rahmen; verschmilzt im Mesher)
    if (isCaveBlock175(b)) {  // ab 1.75 Pilz- und Spinnenhöhle
        switch (b) {
            case VIOLET_GRASS_B: return face == 2 ? TILE_VGRASS_TOP : face == 3 ? TILE_DIRT : TILE_VGRASS_SIDE;
            case MUSH_STEM_B: return face == 2 || face == 3 ? TILE_MSTEM_TOP : TILE_MSTEM;
            case MUSH_CAP_B: return face == 3 ? TILE_MCAP_UNDER : TILE_MCAP;
            case MUSHROOM_B: return TILE_MUSHROOM;
            case COBWEB_B: return TILE_COBWEB;
            case EGG_SAC_B: return TILE_EGGSAC;
            case VIOLET_VINE_B: return TILE_VVINE;
            default: break;
        }
    }
    if (b == VEG_B) return TILE_VEG0 + vegCropOf(uint8_t(meta)) * 5 + 2 + vegStageOf(uint8_t(meta));  // ab 1.78 Gemüse
    if (b == CRUSHER_B) {  // ab 1.76 Zerkleinerer: wie der Polymerisator (in Betrieb leuchtet der rote Knopf)
        if (face == 2) return TILE_CRUSH_TOP;
        if (face == 3) return TILE_CRUSH_BOTTOM;
        static const int FD[6] = {1, 3, 0, 0, 2, 0};
        const int rel = (FD[face] - (meta & 3) + 4) & 3;
        static const int T[4] = {TILE_CRUSH_FRONT, TILE_CRUSH_RIGHT, TILE_CRUSH_BACK, TILE_CRUSH_LEFT};
        return rel == 0 && (meta & 4) ? int(TILE_CRUSH_LIT) : T[rel];
    }
    if (b == POLY_B) {  // ab 1.73 Polymerisator: Vorderseite (in Betrieb heller), Seiten, Rückseite, oben, unten
        if (face == 2) return TILE_POLY_TOP;
        if (face == 3) return TILE_POLY_BOTTOM;
        static const int FD[6] = {1, 3, 0, 0, 2, 0};
        const int rel = (FD[face] - (meta & 3) + 4) & 3;
        static const int T[4] = {TILE_POLY_FRONT, TILE_POLY_RIGHT, TILE_POLY_BACK, TILE_POLY_LEFT};
        return rel == 0 && (meta & 4) ? int(TILE_POLY_LIT) : T[rel];
    }
    if (b == OIL) return TILE_OIL;                                   // ab 1.69
    if (b == BASALT_B) return TILE_BASALT;  // ab 1.81 Schwefeltiefe (ab 1.82 ohne Schwefelkruste)
    if (b == BASALT_BRICK_B) return TILE_BASALT_BRICKS;
    if (b == SULFUR_MIST_B) return TILE_SULFUR_MIST;
    if (b == SUD) return TILE_SUD;
    if (b == SULFUR_CRYSTAL_B) return TILE_SULFUR_CRYSTAL;
    if (b == RHODO_B) return TILE_RHODO;                             // ab 2.33
    if (b == RHODO_BRICKS_B) return TILE_RHODO_BRICKS;
    if (b == SULFUR_BLOCK_B) return TILE_SULFUR_BLOCK;               // ab 1.82
    if (b == SULFUR_BRICK_B) return TILE_SULFUR_BRICKS;
    if (b == SULFUR_TORCH_B) return TILE_SULFUR_TORCH;
    if (b == STONE_BRICKS_B) return TILE_STONE_BRICKS;               // ab 1.70
    if (b == SNOW_BRICKS_B) return TILE_SNOW_BRICKS;                 // ab 1.72
    if (b == SNOW_BLOCK_B) return TILE_SNOW;                         // ab 1.84 Schneeblock
    if (isFreePane(b)) return TILE_PANE_EDGE;
    if (isFurnB(b)) return furn::planksTile(furnWood(b));
    if (b == SAWTABLE_B) return face == 2 ? TILE_SAW_TOP : TILE_SAW_SIDE;
    if (isOriented(b)) {  // ab 1.38: Werkbank und Recycler mit Vorderseite, ab 1.41 auch die Truhe
        const bool rc = isRecycler(b), ch = isChest(b);
        if (face == 2) return rc ? TILE_RC_TOP : (ch ? TILE_CHEST_TOP : TILE_CRAFT_TOP);
        if (face == 3) return rc ? TILE_RC_BOTTOM : (ch ? TILE_CHEST_BOTTOM : TILE_CRAFT_BOTTOM);
        static const int FD[6] = {1, 3, 0, 0, 2, 0};  // Fläche -> Himmelsrichtung
        const int rel = (FD[face] - frontDir(b, meta) + 4) & 3;  // 0 vorne, 1 rechts, 2 hinten, 3 links (vom Block aus gesehen)
        static const int WB[4] = {TILE_CRAFT_SIDE, TILE_CRAFT_RIGHT, TILE_CRAFT_BACK, TILE_CRAFT_LEFT};
        static const int RC[4] = {TILE_RC_FRONT, TILE_RC_RIGHT, TILE_RC_BACK, TILE_RC_LEFT};
        static const int CH[4] = {TILE_CHEST_SIDE, TILE_CHEST_RIGHT, TILE_CHEST_BACK, TILE_CHEST_LEFT};
        return rc ? RC[rel] : (ch ? CH[rel] : WB[rel]);
    }
    switch (b) {
        case GRASS: return face == 2 ? TILE_GRASS_TOP : face == 3 ? TILE_DIRT : TILE_GRASS_SIDE;
        case DIRT:  return TILE_DIRT;
        case SAND:  return TILE_SAND;
        case WOOD:  return (face == 2 || face == 3) ? TILE_WOOD_TOP : TILE_WOOD_SIDE;
        case LEAVES: return TILE_LEAVES;
        case RUBY_WOOD: return (face == 2 || face == 3) ? TILE_RUBY_LOG_TOP : TILE_RUBY_LOG_SIDE;
        case RUBY_LEAVES: return TILE_RUBY_LEAVES;
        case RUBY_PLANKS: return TILE_RUBY_PLANKS;
        case RUBY_ORE: return TILE_RUBY_ORE;
        case AZURITE_ORE: return TILE_AZURITE_ORE;  // ab 1.52
        case VOLTARITE_ORE: return TILE_ITEM0 + 130;  // ab 1.67 (Kachel hinter den Gegenstandsbildern)
        case RUBY_SAPLING: return TILE_RUBY_SAPLING;
        case COTTON_LOWER: return TILE_COTTON_LOWER;
        case COTTON_UPPER: return TILE_COTTON_UPPER;
        case COTTON_SPROUT: return TILE_COTTON_SPROUT;
        case WATER: return TILE_WATER;
        case COAL_ORE: return TILE_COAL;
        case IRON_ORE: return TILE_IRON;
        case GOLD_ORE: return TILE_GOLD;
        case DIAMOND_ORE: return TILE_DIAMOND;
        case FIRE_OPAL_ORE: return TILE_FIRE_OPAL_ORE;
        case SNOW:  return face == 2 ? TILE_SNOW : face == 3 ? TILE_DIRT : TILE_SNOW_SIDE;  // ab 1.72 Schnee-Erde (wie ein Grasblock)
        case PLANKS: return TILE_PLANKS;
        case COBBLE: return TILE_COBBLE;
        case FURNACE: return (face == 2 || face == 3) ? TILE_FURNACE_TOP : TILE_FURNACE_SIDE;
        case FURNACE_LIT: return (face == 2 || face == 3) ? TILE_FURNACE_TOP : TILE_FURNACE_LIT;
        case SANDSTONE: return (face == 2 || face == 3) ? TILE_SANDSTONE_TOP : TILE_SANDSTONE_SIDE;
        case PALM_LOG: return (face == 2 || face == 3) ? TILE_PALM_TOP : TILE_PALM_SIDE;  // ab 1.48 (statt Kaktus)
        case PALM_LEAVES: return TILE_PALM_LEAVES;
        case PALM_PLANKS: return TILE_PALM_PLANKS;    // ab 1.49
        case PALM_SAPLING: return TILE_PALM_SAPLING;
        case SPRUCE_LOG: return (face == 2 || face == 3) ? TILE_SPRUCE_TOP : TILE_SPRUCE_SIDE;
        case SPRUCE_LEAVES: return TILE_SPRUCE_LEAVES;
        case SPRUCE_PLANKS: return TILE_SPRUCE_PLANKS;
        case SPRUCE_SAPLING: return TILE_SPRUCE_SAPLING;
        case AZURE_LOG: return (face == 2 || face == 3) ? TILE_AZURE_LOG_TOP : TILE_AZURE_LOG_SIDE;  // ab 1.52 Azurwald
        case AZURE_LEAVES: return TILE_AZURE_LEAVES;
        case AZURE_PLANKS: return TILE_AZURE_PLANKS;
        case AZURE_SAPLING: return TILE_AZURE_SAPLING;
        case GOLD_LOG: return (face == 2 || face == 3) ? TILE_GOLD_LOG_TOP : TILE_GOLD_LOG_SIDE;  // ab 1.60 Goldholz
        case GOLD_LEAVES: return TILE_GOLD_LEAVES;
        case GOLD_PLANKS: return TILE_GOLD_PLANKS;
        case GOLD_SAPLING: return TILE_GOLD_SAPLING;
        case WILD_GRASS: return TILE_WG0;  // ab 1.62 (Form und Farbe setzt das Meshen)
        case YELLOW_GRASS: return face == 2 ? TILE_YELLOW_GRASS_TOP : face == 3 ? TILE_DIRT : TILE_YELLOW_GRASS_SIDE;
        case RUST_GRASS: return face == 2 ? TILE_RUST_GRASS_TOP : face == 3 ? TILE_DIRT : TILE_RUST_GRASS_SIDE;  // ab 1.90 gesäter Rostgrasblock
        case RUBY_GRASS: return face == 2 ? TILE_RUBY_GRASS_TOP : face == 3 ? TILE_DIRT : TILE_RUBY_GRASS_SIDE;  // gesäte Grasblöcke (ab 1.52)
        case AZURE_GRASS: return face == 2 ? TILE_AZURE_GRASS_TOP : face == 3 ? TILE_DIRT : TILE_AZURE_GRASS_SIDE;
        case SERPENTINITE: return TILE_SERPENTINITE;  // ab 1.50
        case GNEISS: return TILE_GNEISS;
        case SERP_BRICKS: return TILE_SERP_BRICKS;
        case GNEISS_BRICKS: return TILE_GNEISS_BRICKS;
        case FLUORITE: return TILE_FLUORITE;
        case FLUORITE_BRICKS: return TILE_FLUORITE_BRICKS;
        case RHYOLITE: return TILE_RHYOLITE;
        case RHYOLITE_BRICKS: return TILE_RHYOLITE_BRICKS;
        case LIMONITE: return TILE_LIMONITE;
        case LIMONITE_BRICKS: return TILE_LIMONITE_BRICKS;
        case MARBLE: return TILE_MARBLE;
        case MARBLE_BRICKS: return TILE_MARBLE_BRICKS;
        case BLUESCHIST: return TILE_BLUESCHIST;
        case BLUESCHIST_BRICKS: return TILE_BLUESCHIST_BRICKS;
        case GLASS: return TILE_GLASS;
        case JELLY_BLOCK: return TILE_JELLY;  // ab 1.63
        case FENCE: return TILE_FENCE_TOP;        // ab 1.59 (Partikel, Karte; das Bild baut der Mesher selbst)
        case FENCE_GATE: return TILE_GATE_TOPX;
        case GLASS_PANE: return TILE_PANE_EDGE;
        case ANVIL: return face == 2 ? TILE_ANVIL_TOP : TILE_ANVIL_SIDE;
        case RESPAWN_CORE: return TILE_RESPAWN;
        case GRAVE: return TILE_GRAVE;
        case TORCH: case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W: return TILE_TORCH;
        case PHANTOM_TORCH: return TILE_PHANTOM_TORCH;
        case PHANTOM_CHEST: return phantomChestTile(face, 2);
        case GRAVEL: return TILE_GRAVEL;
        case BEDROCK: return TILE_BEDROCK;
        case SAPLING: return TILE_SAPLING;
        case RUST_LOG: return (face == 2 || face == 3) ? TILE_RUST_LOG_TOP : TILE_RUST_LOG_SIDE;  // ab 1.89 Rosthain
        case RUST_LEAVES: return TILE_RUST_LEAVES;
        case RUST_PLANKS: return TILE_RUST_PLANKS;
        case RUST_SAPLING: return TILE_RUST_SAPLING;
        case GLASIT_ORE: return TILE_GLASIT;
        case FROSTIUM_ORE: return TILE_FROSTIUM;
        case LAVA: case LAVA_FLOW1: case LAVA_FLOW2: case LAVA_FLOW3: return TILE_LAVA;
        case LADDER: case LADDER_E: case LADDER_S: case LADDER_W: return TILE_LADDER;
        default:    return TILE_STONE;
    }
}

// ---------- Licht ----------
// Zwei Lichtfelder je Chunk-Region (Chunk + 14 Blöcke Rand, aus den 3x3 Nachbar-Chunks), Stufen 0..15:
//  * Himmelslicht (ab 1.32): fällt senkrecht mit voller Stärke 15 bis zum ersten festen Block; Laub schluckt 2, Wasser 1 Stufe.
//    Von dort breitet es sich aus, zur Seite 2 Stufen pro Block, nach unten 1. Dadurch werfen Bäume und Überhänge
//    weiche Schatten, und Höhleneingänge werden nach innen allmählich dunkel.
//  * Fackel- und Lavalicht: jede Fackel und jede freiliegende Lava-Zelle leuchtet mit Stärke 14, pro Block eine Stufe weniger.
// Feste Blöcke halten beides auf. Pro Ecke einer Fläche wird über die (bis zu) 4 angrenzenden Luftzellen gemittelt
// ("weiches Licht"), so entstehen fließende Übergänge statt harter Kanten je Block.
template <int R_>
struct LightFieldT {
    static constexpr int R = R_, RW = CX + 2 * R;
    std::vector<uint8_t> lvl;  // RW*RW*CY Lichtstärken
    uint8_t above = 0;         // Wert oberhalb der Welt (Himmelslicht: 15)
    int at(int x, int y, int z) const {  // x, z chunk-lokal (-R .. CX+R-1)
        if (y >= CY) return above;
        if (y < 0 || x < -R || x >= CX + R || z < -R || z >= CZ + R || lvl.empty()) return 0;
        return lvl[(size_t(x + R) * RW + (z + R)) * CY + y];
    }
};
using LightField = LightFieldT<14>;  // Fackel-/Lavalicht: reicht bis 14 Blöcke weit
using TorchLight = LightField;
using SkyField = LightFieldT<8>;     // Himmelslicht: seitlich 2 Stufen pro Block, reicht also höchstens 7 Blöcke weit (ab 1.36 kleiner)

// ab 1.67 Leistungsmodus: Laub zeigt keine Flächen zu benachbartem Laub (deutlich weniger Flächen in Baumkronen)
inline std::atomic<bool> g_simpleLeaves{false};
inline std::atomic<bool> g_opaqueLeaves{false};  // ab 2.07 Leistungsmodus HOCH: Laub ohne Löcher (deckend, ohne Alpha-Test)
inline std::atomic<bool> g_xray{false};  // ab 1.70 Welt-Einstellung X-Ray: nur Erze werden gezeichnet (alles andere gilt beim Bauen der Meshes als Luft)
inline bool isOreB(uint8_t b) {
    return b == COAL_ORE || b == IRON_ORE || b == GOLD_ORE || b == DIAMOND_ORE || b == FIRE_OPAL_ORE || b == GLASIT_ORE || b == FROSTIUM_ORE ||
           b == RUBY_ORE || b == AZURITE_ORE || b == VOLTARITE_ORE;
}
// ab 1.71: im X-Ray sichtbar: Erze und alles, was zu den unterirdischen Räumen gehört (Ziegel, Bretter, Möbel, Werkbank, Ofen,
// Truhen, Fackeln)
inline bool isBrickB(uint8_t b) {
    return b == STONE_BRICKS_B || b == SNOW_BRICKS_B || b == SERP_BRICKS || b == GNEISS_BRICKS || b == FLUORITE_BRICKS || b == RHYOLITE_BRICKS || b == LIMONITE_BRICKS ||
           b == MARBLE_BRICKS || b == BLUESCHIST_BRICKS || b == RHODO_BRICKS_B;
}
inline bool xrayVisible(uint8_t b) {
    return isOreB(b) || isBrickB(b) || isPlanks(b) || isFurniture(b) || isCraftTable(b) || b == FURNACE || b == FURNACE_LIT || isChest(b) ||
           b == PHANTOM_CHEST || isTorch(b);
}
// ab 1.67: zufällige Drehung/Spiegelung der richtungslosen Kacheln (Einstellung "Texturdrehung", Vorgabe an)
inline std::atomic<bool> g_texRotate{true};
// Block-Eigenschaften als Tabellen (ab 1.36, Leistung): beim Meshen werden sie hunderte Millionen Mal abgefragt
struct BlockTables {
    uint8_t opaque[256];  // fest und undurchsichtig (hält Licht auf, verdeckt Nachbarflächen)
    uint8_t see[256];     // Nachbar, zu dem ein fester Block seine Fläche zeigt (durchsichtig oder nicht voll)
    uint8_t thin[256];    // Nachbar, zu dem Laub/Glas Flächen zeigen (ohne Wasser)
    uint8_t occl[256];    // ab 2.04: wie stark der Block Ecken-Schatten wirft (2 voll, 1 halb: Laub, Stufen, Treppen, Möbel, Zäune ...)
    BlockTables() {
        for (int i = 0; i < 256; ++i) {
            const uint8_t b = uint8_t(i);
            opaque[i] = b != AIR && b != WATER && !isLava(b) && !isShaped(b) && b != ANVIL && b != RESPAWN_CORE && b != GRAVE && !isDoor(b) &&
                        !isLadder(b) && !isLeaves(b) && b != GLASS && b != DGLASS_B && b != JELLY_BLOCK && !isTorch(b) && !isCrossPlant(b) && !isConnBlock(b) &&
                        b != OIL && b != SUD && !isFurniture(b);  // ab 1.69 Erdöl, Möbel, ab 1.81 Schwefelsud
            see[i] = b == AIR || b == WATER || isLeaves(b) || b == GLASS || b == DGLASS_B || b == JELLY_BLOCK || isTorch(b) || isCrossPlant(b) || isShaped(b) || isLadder(b) ||
                     b == ANVIL || b == RESPAWN_CORE || b == GRAVE || isDoor(b) || isConnBlock(b) || b == OIL || b == SUD || isFurniture(b);
            thin[i] = b == AIR || isTorch(b) || isCrossPlant(b) || isShaped(b) || isLadder(b) || isConnBlock(b) || isFurniture(b);
            occl[i] = opaque[i] ? 2 : (isLeaves(b) || isShaped(b) || isFurniture(b) || b == ANVIL || b == RESPAWN_CORE || b == GRAVE || isFence(b) || isGate(b)) ? 1 : 0;
        }
    }
};
inline const BlockTables& blockTables() { static const BlockTables T; return T; }
inline bool blocksLight(uint8_t b) { return blockTables().opaque[b] != 0; }
#ifdef DVH_OKTA
// Stumpfhollow: feste, volle Blöcke und Laub werden als abgestumpfte Oktaeder gezeichnet (alles andere behält seine Form)
inline bool oktaShaped(uint8_t b) { return blockTables().opaque[b] != 0 || isLeaves(b); }
inline const bool g_oktaShapedSet = (g_oktaShaped = &oktaShaped, true);
#endif
// Wie viel Himmelslicht eine (durchlässige) Zelle zusätzlich schluckt
inline int skyAbsorb(uint8_t b) { return isLeaves(b) ? 2 : (b == WATER ? 1 : (isLava(b) ? 1 : (b == OIL ? 3 : (b == SUD ? 1 : 0)))); }

// Blöcke der Region (Chunk + R Rand) in ein flaches Feld kopieren. Fehlende Nachbarn zählen ab 1.54 als Stein: als Luft
// strömte von dort Himmelslicht seitlich in die Höhlen (Licht ohne Fackel und Lava). Kommt der Nachbar, wird neu gemesht.
template <class W>
inline void regionBlocks(const W& w, const Chunk& c, std::vector<uint8_t>& blk, const Chunk* nbc[3][3]) {
    constexpr int R = LightField::R, RW = LightField::RW;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz) nbc[dx + 1][dz + 1] = (dx == 0 && dz == 0) ? &c : w.find(c.cx + dx, c.cz + dz);
    blk.assign(size_t(RW) * RW * CY, STONE);
    for (int xi = 0; xi < RW; ++xi)
        for (int zi = 0; zi < RW; ++zi) {
            int lxw = xi - R, lzw = zi - R;
            int cdx = lxw < 0 ? -1 : (lxw >= CX ? 1 : 0), cdz = lzw < 0 ? -1 : (lzw >= CZ ? 1 : 0);
            const Chunk* cc = nbc[cdx + 1][cdz + 1];
            if (!cc) continue;
            int lx = lxw - cdx * CX, lz = lzw - cdz * CZ;
            uint8_t* dst = &blk[(size_t(xi) * RW + zi) * CY];
            const uint8_t* src = cc->raw() + size_t(lz) * CX + lx;  // Chunk-Layout: (y*CZ + z)*CX + x
            for (int y = 0; y < CY; ++y) dst[y] = src[size_t(y) * CX * CZ];
        }
}

// Himmelslicht der Region (siehe oben)
inline void computeSkyLight(const std::vector<uint8_t>& blk, SkyField& L, int wlo = 0, int whi = CY - 1) {
    // ab 1.65: [wlo, whi] = Höhenfenster, in dem sich das Licht ausbreiten muss (gebaute Abschnitte +-15). Licht wird je Schritt
    // schwächer und reicht höchstens 14 Blöcke weit; was außerhalb des Fensters liegt, kann die gebauten Abschnitte nicht erreichen.
    constexpr int RW = SkyField::RW, BW = LightField::RW, OFF = LightField::R - SkyField::R;  // blk ist die große Region
    auto B = [&](int xi, int zi, int y) { return blk[(size_t(xi + OFF) * BW + (zi + OFF)) * CY + y]; };
    L.above = 15;
    L.lvl.assign(size_t(RW) * RW * CY, 0);
    int maxTop = 0;  // darüber ist überall volles Licht, dort muss sich nichts ausbreiten
    for (int xi = 0; xi < RW; ++xi)
        for (int zi = 0; zi < RW; ++zi) {
            const size_t col = (size_t(xi) * RW + zi) * CY;
            const uint8_t* bc = &blk[(size_t(xi + OFF) * BW + (zi + OFF)) * CY];
            int lv = 15;
            int y = CY - 1;
            while (y >= 0 && bc[y] == AIR) L.lvl[col + y--] = 15;  // freier Himmel (der häufigste Fall)
            if (y >= 0) maxTop = std::max(maxTop, y);
            for (; y >= 0; --y) {
                const uint8_t b = bc[y];
                if (blocksLight(b)) break;
                lv = std::max(0, lv - skyAbsorb(b));
                L.lvl[col + y] = uint8_t(lv);
            }
        }
    const int ymax = std::min(std::min(CY - 1, maxTop + 1), whi);
    thread_local std::vector<int32_t> q;
    q.clear();
    // Startpunkte: helle Zellen, deren Nachbar (seitlich oder unten) heller werden kann
    for (int xi = 0; xi < RW; ++xi)
        for (int zi = 0; zi < RW; ++zi) {
            const size_t col = (size_t(xi) * RW + zi) * CY;
            for (int y = std::max(0, wlo); y <= ymax; ++y) {
                const int lv = L.lvl[col + y];
                if (lv <= 1) continue;
                auto dim = [&](int x2, int y2, int z2) {
                    if (x2 < 0 || x2 >= RW || z2 < 0 || z2 >= RW || y2 < 0) return false;
                    const size_t n = (size_t(x2) * RW + z2) * CY + y2;
                    return L.lvl[n] < lv - 1 && !blocksLight(B(x2, z2, y2));
                };
                if (dim(xi + 1, y, zi) || dim(xi - 1, y, zi) || dim(xi, y, zi + 1) || dim(xi, y, zi - 1) || dim(xi, y - 1, zi))
                    q.push_back(int32_t(col + y));
            }
        }
    for (size_t head = 0; head < q.size(); ++head) {
        const int idx = q[head], lv = L.lvl[idx];
        if (lv <= 1) continue;
        const int y = idx % CY, t2 = idx / CY, zi = t2 % RW, xi = t2 / RW;
        const int nx[6] = {xi + 1, xi - 1, xi, xi, xi, xi}, nz[6] = {zi, zi, zi + 1, zi - 1, zi, zi}, ny[6] = {y, y, y, y, y + 1, y - 1};
        for (int k = 0; k < 6; ++k) {
            if (nx[k] < 0 || nx[k] >= RW || nz[k] < 0 || nz[k] >= RW || ny[k] < std::max(0, wlo) || ny[k] > std::min(CY - 1, whi)) continue;
            const int n = (nx[k] * RW + nz[k]) * CY + ny[k];
            const uint8_t nb = B(nx[k], nz[k], ny[k]);
            if (blocksLight(nb)) continue;
            const int nl = lv - (k < 4 ? 2 : 1) - skyAbsorb(nb);  // zur Seite 2 Stufen pro Block, nach unten/oben 1: Schatten unter Bäumen bleiben sichtbar
            if (nl <= L.lvl[n]) continue;
            L.lvl[n] = uint8_t(nl);
            q.push_back(n);
        }
    }
}

// ab 2.34: Himmelslicht (0..15) in einer einzelnen Zelle, nach denselben Regeln wie computeSkyLight, für Tiere und Figuren.
// Gesucht wird von der Zelle aus nach außen, das kürzeste Stück zuerst; sobald nichts Weiteres heller sein kann, ist Schluss
// (im Freien nach der ersten Zelle, in einer Höhle nach höchstens 7 Blöcken zur Seite und 14 nach oben und unten).
template <class W>
inline int skyLevelAt(const W& w, int x, int y, int z) {
    constexpr int RS = 7, RY = 14, NS = RS * 2 + 1, NY = RY * 2 + 1;
    if (y >= CY) return 15;
    struct Col { const uint8_t* b; uint8_t lv[NY]; bool done; };
    thread_local Col cols[NS * NS];
    thread_local uint8_t cost[NS * NS * NY];
    thread_local std::vector<int> buck[16];
    for (Col& c : cols) c.done = false;
    std::fill(std::begin(cost), std::end(cost), uint8_t(255));
    for (auto& b : buck) b.clear();
    auto column = [&](int i, int k) -> Col& {
        Col& c = cols[i * NS + k];
        if (c.done) return c;
        c.done = true;
        std::fill(std::begin(c.lv), std::end(c.lv), uint8_t(0));
        const int wx = x + i - RS, wz = z + k - RS;
        const int cx = wx >= 0 ? wx / CX : -((CX - 1 - wx) / CX), cz = wz >= 0 ? wz / CZ : -((CZ - 1 - wz) / CZ);
        const Chunk* ch = w.find(cx, cz);
        c.b = ch ? ch->raw() + size_t(wz - cz * CZ) * CX + size_t(wx - cx * CX) : nullptr;
        if (!c.b) return c;
        int lv = 15;
        for (int yy = CY - 1; yy >= std::max(0, y - RY) && lv > 0; --yy) {
            const uint8_t b = c.b[size_t(yy) * CX * CZ];
            if (b != AIR) { if (blocksLight(b)) break; lv = std::max(0, lv - skyAbsorb(b)); }
            if (yy <= y + RY) c.lv[yy - y + RY] = uint8_t(lv);
        }
        return c;
    };
    int best = 0;
    const int start = (RS * NS + RS) * NY + RY;
    cost[start] = 0; buck[0].push_back(start);
    for (int g = 0; g < 15 && 15 - g > best; ++g)
        for (size_t q = 0; q < buck[g].size(); ++q) {
            const int id = buck[g][q];
            if (cost[id] != g) continue;
            const int j = id % NY, k = id / NY % NS, i = id / NY / NS;
            const Col& c = column(i, k);
            if (!c.b) continue;
            best = std::max(best, int(c.lv[j]) - g);
            const uint8_t here = c.b[size_t(y + j - RY) * CX * CZ];
            const int out = g + skyAbsorb(here);  // was das Licht beim Eintritt in diese Zelle verliert
            const int ni[6] = {i + 1, i - 1, i, i, i, i}, nk[6] = {k, k, k + 1, k - 1, k, k}, nj[6] = {j, j, j, j, j + 1, j - 1};
            for (int d = 0; d < 6; ++d) {
                const int yy = y + nj[d] - RY, n2 = out + (d < 4 ? 2 : 1);
                if (n2 > 14 || ni[d] < 0 || ni[d] >= NS || nk[d] < 0 || nk[d] >= NS || nj[d] < 0 || nj[d] >= NY || yy < 0 || yy >= CY) continue;
                const int n = (ni[d] * NS + nk[d]) * NY + nj[d];
                if (cost[n] <= n2) continue;
                const Col& nc = column(ni[d], nk[d]);
                if (!nc.b || blocksLight(nc.b[size_t(yy) * CX * CZ])) continue;
                cost[n] = uint8_t(n2); buck[n2].push_back(n);
            }
        }
    return best;
}

// Fackel- und Lavalicht der Region; false, wenn keine Lichtquelle in Reichweite ist
// ab 1.54: Phantomfackeln leuchten hellblau in einem eigenen Lichtfeld (blue, nur wenn übergeben; sonst zählen sie als Fackeln).
// blueLit meldet, ob es blaues Licht gibt. Rückgabe: ob es warmes Licht (Fackeln, Lava) gibt.
// ab 1.74: Kunststofflampen in einem eigenen Feld (lamp, lampCol: Farbe je Zelle = die der stärksten Lampe), nur wenn übergeben;
// sonst zählen sie als Fackeln. lampLit meldet, ob es Lampenlicht gibt.
inline bool computeTorchLight(const Chunk& c, const std::vector<uint8_t>& blk, const Chunk* const nbc[3][3], TorchLight& L,
                              TorchLight* blue = nullptr, bool* blueLit = nullptr, int wlo = 0, int whi = CY - 1,
                              TorchLight* lamp = nullptr, std::vector<uint8_t>* lampCol = nullptr, bool* lampLit = nullptr) {
    wlo = std::max(0, wlo); whi = std::min(CY - 1, whi);  // ab 1.65: Höhenfenster wie beim Himmelslicht
    if (blueLit) *blueLit = false;
    if (lampLit) *lampLit = false;
    constexpr int R = LightField::R, RW = LightField::RW;
    thread_local std::vector<std::array<int, 3>> ts;  // ab 1.65: Puffer je Thread wiederverwenden
    ts.clear();
    const int ox = c.cx * CX, oz = c.cz * CZ;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz) {
            const Chunk* n = nbc[dx + 1][dz + 1];
            if (!n) continue;
            for (auto& t : n->torches) {  // nur Fackeln, die diesen Chunk erreichen können
                int ex = t[0] < ox ? ox - t[0] : (t[0] > ox + CX - 1 ? t[0] - (ox + CX - 1) : 0);
                int ez = t[2] < oz ? oz - t[2] : (t[2] > oz + CZ - 1 ? t[2] - (oz + CZ - 1) : 0);
                if (ex <= 14 && ez <= 14 && t[1] >= wlo && t[1] <= whi) ts.push_back(t);
            }
        }
    int lavaTop = -1;  // höchste Lava in den 3x3 Chunks
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) if (nbc[i][j]) lavaTop = std::max(lavaTop, nbc[i][j]->lavaTop);
    if (ts.empty() && lavaTop < 0) return false;
    thread_local std::vector<int32_t> q;
    q.clear();
    // Lava-Zellen, die an Luft (oder etwas Durchsichtiges) grenzen, sind Lichtquellen
    thread_local std::vector<int32_t> lavaSrc;
    lavaSrc.clear();
    if (lavaTop >= 0) {
        const int ymax = std::min(whi, lavaTop);
        for (int xi = 0; xi < RW; ++xi)
            for (int zi = 0; zi < RW; ++zi) {
                const size_t col = (size_t(xi) * RW + zi) * CY;
                for (int y = wlo; y <= ymax; ++y) {
                    if (!isLava(blk[col + y])) continue;
                    auto open = [&](int x2, int y2, int z2) {
                        if (x2 < 0 || x2 >= RW || z2 < 0 || z2 >= RW || y2 < 0 || y2 >= CY) return false;
                        const uint8_t n = blk[(size_t(x2) * RW + z2) * CY + y2];
                        return !isLava(n) && !blocksLight(n);
                    };
                    if (open(xi + 1, y, zi) || open(xi - 1, y, zi) || open(xi, y + 1, zi) || open(xi, y - 1, zi) ||
                        open(xi, y, zi + 1) || open(xi, y, zi - 1))
                        lavaSrc.push_back(int32_t(col + y));
                }
            }
    }
    if (ts.empty() && lavaSrc.empty()) return false;
    auto spread = [&](TorchLight& F, std::vector<int32_t>& qq) {
        for (size_t head = 0; head < qq.size(); ++head) {
            int idx = qq[head], lv = F.lvl[idx];
            if (lv <= 1) continue;
            int y = idx % CY, t2 = idx / CY, zi = t2 % RW, xi = t2 / RW;
            const int nx[6] = {xi + 1, xi - 1, xi, xi, xi, xi}, nz[6] = {zi, zi, zi + 1, zi - 1, zi, zi}, ny[6] = {y, y, y, y, y + 1, y - 1};
            for (int k = 0; k < 6; ++k) {
                if (nx[k] < 0 || nx[k] >= RW || nz[k] < 0 || nz[k] >= RW || ny[k] < wlo || ny[k] > whi) continue;
                int n = (nx[k] * RW + nz[k]) * CY + ny[k];
                if (blocksLight(blk[n]) || F.lvl[n] >= lv - 1) continue;
                F.lvl[n] = uint8_t(lv - 1);
                qq.push_back(n);
            }
        }
    };
    L.above = 0;
    L.lvl.assign(size_t(RW) * RW * CY, 0);
    thread_local std::vector<int32_t> qb, ql;
    qb.clear(); ql.clear();
    for (int32_t idx : lavaSrc) { L.lvl[idx] = 14; q.push_back(idx); }
    for (auto& t : ts) {
        int xi = t[0] - ox + R, zi = t[2] - oz + R;
        if (xi < 0 || xi >= RW || zi < 0 || zi >= RW || t[1] < 0 || t[1] >= CY) continue;
        int idx = (xi * RW + zi) * CY + t[1];
        const uint8_t lb181 = blk[size_t(idx)];
        if (lamp && lampCol && (isPlasticLamp(lb181) || lb181 == MUSHROOM_B || lb181 == SULFUR_CRYSTAL_B || lb181 == SULFUR_MIST_B || lb181 == SULFUR_TORCH_B)) {  // ab 1.74 Kunststofflampe: Licht in ihrer Farbe; ab 1.75 Leuchtpilz; ab 1.81 Kristall, Schwefelloch
            if (ql.empty()) { lamp->above = 0; lamp->lvl.assign(size_t(RW) * RW * CY, 0); lampCol->assign(size_t(RW) * RW * CY, 0); }
            const int ccx = World::floorDiv(t[0], CX) - c.cx, ccz = World::floorDiv(t[2], CZ) - c.cz;
            const Chunk* lc = (ccx >= -1 && ccx <= 1 && ccz >= -1 && ccz <= 1) ? nbc[ccx + 1][ccz + 1] : nullptr;
            const bool mush = lb181 == MUSHROOM_B;  // schwächer (12 statt 14), weiches Violett (Farbe 14)
            const bool sulf = lb181 == SULFUR_CRYSTAL_B || lb181 == SULFUR_MIST_B;  // ab 1.81: 11, Gelb (16) bzw. Gelbgrün (15)
            const bool storch = lb181 == SULFUR_TORCH_B;  // ab 1.82 Schwefelfackel: so hell wie eine Fackel, hellgrün
            const int col = mush ? 14 : (storch ? 16 : (sulf ? (lb181 == SULFUR_MIST_B ? 15 : 16) : (lc ? lampLightIndex(lc->getMeta(t[0] - lc->cx * CX, t[1], t[2] - lc->cz * CZ)) : 0)));
            lamp->lvl[size_t(idx)] = uint8_t(mush ? 12 : (storch ? 14 : (sulf ? 11 : 14)));
            (*lampCol)[size_t(idx)] = uint8_t(col);
            ql.push_back(idx);
            continue;
        }
        if (blue && isBlueLight(blk[size_t(idx)])) {  // Phantomfackel (ab 1.67 auch Leuchtstab): eigenes, hellblaues Licht
            if (qb.empty()) { blue->above = 0; blue->lvl.assign(size_t(RW) * RW * CY, 0); }
            blue->lvl[size_t(idx)] = 14;
            qb.push_back(idx);
            continue;
        }
        L.lvl[idx] = 14;
        q.push_back(idx);
    }
    spread(L, q);
    if (!qb.empty()) { spread(*blue, qb); if (blueLit) *blueLit = true; }
    if (!ql.empty()) {  // wie spread, die Farbe wandert mit dem stärkeren Licht
        auto& F = *lamp; auto& C = *lampCol;
        for (size_t head = 0; head < ql.size(); ++head) {
            const int idx = ql[head], lv = F.lvl[idx];
            if (lv <= 1) continue;
            const int y = idx % CY, t2 = idx / CY, zi = t2 % RW, xi = t2 / RW;
            const int nx[6] = {xi + 1, xi - 1, xi, xi, xi, xi}, nz[6] = {zi, zi, zi + 1, zi - 1, zi, zi}, ny[6] = {y, y, y, y, y + 1, y - 1};
            for (int k = 0; k < 6; ++k) {
                if (nx[k] < 0 || nx[k] >= RW || nz[k] < 0 || nz[k] >= RW || ny[k] < wlo || ny[k] > whi) continue;
                const int n = (nx[k] * RW + nz[k]) * CY + ny[k];
                if (blocksLight(blk[n]) || F.lvl[n] >= lv - 1) continue;
                F.lvl[n] = uint8_t(lv - 1);
                C[n] = C[idx];
                ql.push_back(n);
            }
        }
        if (lampLit) *lampLit = true;
    }
    return !q.empty();
}

// Helligkeit des Himmelslichts (Stufe, auch gemittelt 0..15): sanfte Kurve, Höhlen bleiben bei gut einem Viertel
inline float skyBrightness(float lvl) {  // ab 1.55 Höhlen dunkler: 0,17 statt 0,26 ohne Himmelslicht (etwa so hell wie draußen nachts)
    const float t = std::min(1.f, std::max(0.f, lvl / 15.f));
    return 0.17f + 0.83f * t * std::sqrt(t);
}
// Helligkeit je Lichtstärke (weiche Kurve: nah an der Fackel hell, am Rand schnell dunkel)
inline float torchBrightness(float lvl) {  // auch für gemittelte Stufen: linear zwischen den Tabellenwerten
    static const float T[16] = {0.f, 0.02f, 0.04f, 0.07f, 0.11f, 0.16f, 0.22f, 0.29f, 0.37f, 0.47f, 0.58f, 0.70f, 0.82f, 0.92f, 1.f, 1.f};
    const float l = std::min(14.f, std::max(0.f, lvl));
    const int i = int(l);
    return T[i] + (T[i + 1] - T[i]) * (l - float(i));
}

// Kacheln ohne erkennbare Richtung: dürfen je Block zufällig gedreht/gespiegelt werden
// ab 2.34 Bodenart einer Kachel (Reihenfolge wie GROUND_T in Atlas.h) oder -1
inline int groundMat(int t) {
    for (int m = 0; m < GROUND_MATS; ++m) if (GROUND_T[m] == t) return m;
    return -1;
}
inline bool rotatableTile(int t) {
    switch (t) {
        case TILE_GRASS_TOP: case TILE_DIRT: case TILE_WET_DIRT: case TILE_STONE: case TILE_SAND: case TILE_GRAVEL: case TILE_SNOW:
        case TILE_COBBLE: case TILE_BEDROCK: case TILE_LEAVES: case TILE_WOOD_TOP: case TILE_SANDSTONE_TOP:
        case TILE_COAL: case TILE_IRON: case TILE_GOLD: case TILE_DIAMOND: case TILE_FIRE_OPAL_ORE: case TILE_GLASIT: case TILE_FROSTIUM:
        case TILE_RUBY_GRASS_TOP: case TILE_RUBY_LEAVES: case TILE_RUBY_LOG_TOP: case TILE_RUBY_ORE: case TILE_PALM_LEAVES: case TILE_SPRUCE_LEAVES: case TILE_SPRUCE_TOP: case TILE_SERPENTINITE: case TILE_GNEISS:
        case TILE_AZURE_GRASS_TOP: case TILE_AZURE_LEAVES: case TILE_AZURE_LOG_TOP: case TILE_AZURITE_ORE:
        case TILE_YELLOW_GRASS_TOP: case TILE_GOLD_LEAVES: case TILE_GOLD_LOG_TOP:
        case TILE_FLUORITE: case TILE_RHYOLITE: case TILE_LIMONITE: case TILE_MARBLE: case TILE_BLUESCHIST:
        case TILE_BASALT: case TILE_SULFUR_BLOCK:  // ab 1.82
        case TILE_RUST_GRASS_TOP: case TILE_RUST_LEAVES: case TILE_RUST_LOG_TOP:  // ab 1.89
            return true;
        default: return false;
    }
}
inline uint32_t texHash(int x, int y, int z, int f) {
    uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ uint32_t(z) * 83492791u ^ uint32_t(f) * 2654435761u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}
// ab 2.34 Rhodochrosit: Jeder Block zeigt den Ausschnitt des 4 x 4 Blöcke großen Bildes, der zu seiner Lage in der Welt gehört.
// So läuft die Maserung über die Blockgrenzen weiter, mit und ohne TEXTURDREHUNG (gedreht wird er deshalb nicht).
inline int rhodoTile(int t, int f, int wx, int y, int wz) {
    if (const int m = groundMat(t); m >= 0) {
        // ab 2.36 Stein, Erde, Sand, Gras: Ausschnitt des 8 x 8 Blöcke großen Bildes nach der Lage in der Welt (nicht gedreht). Jede
        // Ebene liest das Bild an einer anderen Stelle, damit sich Stufen und Terrassen nicht gleichen.
        const uint32_t h = texHash(f < 2 ? wx : f >= 4 ? wz : y, f, 0, 7);
        const int u = (f < 2 ? wz : wx) + int(h & 7u), v = ((f == 2 || f == 3) ? wz : -1 - y) + int(h >> 3 & 7u);
        return TILE_GROUND0 + m * 64 + (v & 7) * 8 + (u & 7);
    }
    if (t != TILE_RHODO) return t;
    const int u = f < 2 ? wz : wx, v = (f == 2 || f == 3) ? wz : 3 - (y & 3);  // wie cu und cv in emit
    return TILE_RHODO_W0 + (v & 3) * 4 + (u & 3);
}

// Baut das Mesh eines Chunks.
// - Feste Blöcke: Fläche nur, wenn der Nachbar Luft, Wasser oder (durchsichtiges) Laub ist.
// - Laub und Wasser: Fläche nur zu Luft/Wasser; Wasseroberfläche liegt 0,1 unter der Blockkante.
// - Weiche Ecken-Verdunklung (Ambient Occlusion) an festen Blöcken, Himmelslicht für Höhlen/Überhänge.
// Alle Nachbarabfragen laufen über eine lokale Kopie (Chunk + 1 Block Rand), daher schnell.
// ab 2.29 Einstellung WIND: Kacheln des Laubs (ihre Flächen wiegen sich im Wind, siehe WORLD_VS)
inline bool tileIsLeaf(int t) {
    static const std::vector<uint8_t> T = [] {
        std::vector<uint8_t> v(size_t(ATLAS_N) * ATLAS_N, 0);
        for (int b = 0; b < 256; ++b)
            if (isLeaves(uint8_t(b)))
                for (int f = 0; f < 6; ++f) { const int tt = tileFor(uint8_t(b), f); if (tt >= 0 && tt < int(v.size())) v[size_t(tt)] = 1; }
        return v;
    }();
    return t >= 0 && t < int(T.size()) && T[size_t(t)] != 0;
}
// ab 1.79: Kacheln, auf denen leuchtende Pixel liegen können (Erze, Leuchtpilz, Hut der Großpilze)
inline bool tileMayGlow(int t) {
    static const std::vector<uint8_t> T = [] {
        std::vector<uint8_t> v(size_t(ATLAS_N) * ATLAS_N, 0);
        auto mark = [&](uint8_t b) { for (int f = 0; f < 6; ++f) { const int tt = tileFor(b, f); if (tt >= 0 && tt < int(v.size())) v[size_t(tt)] = 1; } };
        // Lava nicht: sie ist durch ihr eigenes Licht ohnehin hell (spart in Lavahöhlen die meisten Lesezugriffe)
        for (int b = 0; b < 256; ++b) if (isOreB(uint8_t(b))) mark(uint8_t(b));  // ab 1.82 wieder mit Kohle
        mark(MUSHROOM_B); mark(MUSH_CAP_B);
        mark(SULFUR_MIST_B); mark(SULFUR_CRYSTAL_B);  // ab 1.81
        return v;
    }();
    return t >= 0 && t < int(T.size()) && T[size_t(t)] != 0;
}
template <class W>
inline void buildMesh(const W& w, const Chunk& c, Mesh& m, uint8_t secMask = 0xFF, bool okta = false) {  // ab 1.65: secMask = nur diese Abschnitte bauen
    (void)okta;  // (nur Stumpfhollow, DVH_OKTA: als abgestumpfte Oktaeder bauen)
    if (!secMask) secMask = 0xFF;
    int sLo = 0, sHi = Mesh::SECTIONS - 1;
    while (!(secMask >> sLo & 1)) ++sLo;
    while (!(secMask >> sHi & 1)) --sHi;
    const int wlo = sLo * 16 - 15, whi = sHi * 16 + 15 + 15;  // Lichtfenster
    constexpr int PW = CX + 2;  // 18
    thread_local std::vector<uint8_t> pad;
    pad.assign(size_t(PW) * PW * CY, AIR);
    {
        const Chunk* nbc[3][3];
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz)
                nbc[dx + 1][dz + 1] = (dx == 0 && dz == 0) ? &c : w.find(c.cx + dx, c.cz + dz);
        for (int xi = 0; xi < PW; ++xi)
            for (int zi = 0; zi < PW; ++zi) {
                int lxw = xi - 1, lzw = zi - 1;
                int cdx = lxw < 0 ? -1 : (lxw >= CX ? 1 : 0), cdz = lzw < 0 ? -1 : (lzw >= CZ ? 1 : 0);
                const Chunk* cc = nbc[cdx + 1][cdz + 1];
                if (!cc) {
                    // ab 2.10: Nachbar-Chunk (noch) nicht da, etwa am Rand der echten Chunks vor der fernen Landschaft: Wasser setzt
                    // sich dort fort. Sonst bekäme das Meer am Rand eine dunkle Wasserwand bis zum Grund (als Strich auf dem Wasser
                    // sichtbar).
                    const int ex = std::max(0, std::min(CX - 1, lxw)), ez = std::max(0, std::min(CZ - 1, lzw));
                    uint8_t* dst = &pad[(size_t(xi) * PW + zi) * CY];
                    const uint8_t* src = c.raw() + size_t(ez) * CX + ex;
                    for (int y = 0; y < CY; ++y) if (src[size_t(y) * CX * CZ] == WATER) dst[y] = WATER;
                    continue;
                }
                int lx = lxw - cdx * CX, lz = lzw - cdz * CZ;
                uint8_t* dst = &pad[(size_t(xi) * PW + zi) * CY];
                const uint8_t* src = cc->raw() + size_t(lz) * CX + lx;
                for (int y = 0; y < CY; ++y) dst[y] = src[size_t(y) * CX * CZ];
            }
        if (g_xray.load(std::memory_order_relaxed))  // ab 1.70 X-Ray: alles außer Erzen (ab 1.71 und den Räumen) wird durchsichtig, auch fürs Licht
            for (auto& v : pad) if (v != AIR && !xrayVisible(v)) v = AIR;
    }
    auto P = [&](int x, int y, int z) -> uint8_t {  // x,z in -1..16
        if (y < 0 || y >= CY) return AIR;
        return pad[(size_t(x + 1) * PW + (z + 1)) * CY + y];
    };
    const BlockTables& BT = blockTables();
    auto opaque = [&BT](uint8_t b) { return BT.opaque[b] != 0; };
    {   // ab 1.64: Sichtgraph je Abschnitt (Flutfüllung durch alle nicht-festen Zellen; erreichte Seiten sind miteinander verbunden)
        thread_local std::vector<uint8_t> seen;
        thread_local std::vector<uint16_t> stk;
        seen.assign(4096, 0);
        for (int s = 0; s < Mesh::SECTIONS; ++s) {
            if (!(secMask >> s & 1)) { m.vis[s] = 0; continue; }  // nicht gebaut (das Spiel behält den alten Sichtgraph)
            uint64_t mask = 0;
            int solidN = 0;
            for (int i = 0; i < 4096; ++i) {
                const int x = i & 15, z = (i >> 4) & 15, y = (i >> 8) + s * 16;
                seen[i] = opaque(P(x, y, z)) ? 1 : 0;
                solidN += seen[i];
            }
            if (solidN == 0) mask = ~0ULL;
            else if (solidN < 4096) {
                for (int i0 = 0; i0 < 4096; ++i0) {
                    if (seen[i0]) continue;
                    seen[i0] = 1;
                    stk.clear();
                    stk.push_back(uint16_t(i0));
                    int faces = 0;
                    while (!stk.empty()) {
                        const int i = stk.back();
                        stk.pop_back();
                        const int x = i & 15, z = (i >> 4) & 15, y = i >> 8;
                        faces |= (x == 15 ? 1 : 0) | (x == 0 ? 2 : 0) | (y == 15 ? 4 : 0) | (y == 0 ? 8 : 0) | (z == 15 ? 16 : 0) | (z == 0 ? 32 : 0);
                        auto go = [&](int j) { if (!seen[j]) { seen[j] = 1; stk.push_back(uint16_t(j)); } };
                        if (x < 15) go(i + 1);
                        if (x > 0) go(i - 1);
                        if (z < 15) go(i + 16);
                        if (z > 0) go(i - 16);
                        if (y < 15) go(i + 256);
                        if (y > 0) go(i - 256);
                    }
                    for (int a = 0; a < 6; ++a)
                        if (faces & (1 << a))
                            for (int b = 0; b < 6; ++b)
                                if (faces & (1 << b)) mask |= 1ULL << (a * 6 + b);
                }
            }
            m.vis[s] = mask;
        }
    }
    // Höhe der Lava-Oberfläche in der Zelle (Quelle 0,9; fließend niedriger; mit Lava darüber voll)
    auto lavaH = [&](int x, int y, int z) -> float {
        const uint8_t b = P(x, y, z);
        if (isLava(P(x, y + 1, z))) return 1.f;
        const int lv = lavaLevel(b);
        return lv == 0 ? 0.9f : 0.9f - 0.2f * lv;
    };
    // ab 1.68: Wasser fließt; die Stufe steht im Blockzustand (0 Quelle, 1..3 fließend), auch im Nachbar-Chunk nachsehen
    auto waterMeta = [&](int lx, int ly, int lz) -> int {
        const int dcx = lx < 0 ? -1 : (lx >= CX ? 1 : 0), dcz = lz < 0 ? -1 : (lz >= CZ ? 1 : 0);
        const Chunk* nc = (dcx == 0 && dcz == 0) ? &c : w.find(c.cx + dcx, c.cz + dcz);
        return nc ? int(nc->getMeta(lx - dcx * CX, ly, lz - dcz * CZ)) : 0;
    };
    auto waterH = [&](int x, int y, int z) -> float {  // Höhe der Wasseroberfläche (Quelle 0,9 wie bisher, fließend niedriger)
        if (P(x, y + 1, z) == P(x, y, z)) return 1.f;  // dieselbe Flüssigkeit darüber (ab 1.69 auch Erdöl)
        const int lv = std::min(3, waterMeta(x, y, z));
        return 0.9f - 0.2f * float(lv);
    };
    // Licht der Region: Himmelslicht immer, Fackel-/Lavalicht nur wenn eine Quelle in Reichweite ist
    // Puffer je Thread wiederverwenden (ab 1.36): spart bei jedem Meshen das Anlegen von gut 600 KB Speicher
    thread_local std::vector<uint8_t> rblk;
    thread_local SkyField sky;
    thread_local TorchLight tlight, blight, plight;  // warmes Licht (Fackeln, Lava), ab 1.54 hellblaues (Phantomfackeln), ab 1.74 Lampen
    thread_local std::vector<uint8_t> pcol;
    const Chunk* rn[3][3];
    regionBlocks(w, c, rblk, rn);
    computeSkyLight(rblk, sky, wlo, whi);
    bool blueLit = false, lampLit = false;
    const bool lit = computeTorchLight(c, rblk, rn, tlight, &blight, &blueLit, wlo, whi, &plight, &pcol, &lampLit);
    auto skyAt = [&](int x, int y, int z) { return skyBrightness(float(sky.at(x, y, z))); };
    auto torchAt = [&](int x, int y, int z) { return lit ? torchBrightness(float(tlight.at(x, y, z))) : 0.f; };

    static const int D[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    // Flächenrichtung und Ecken-Verdunklung (ab 1.32 weicher: Unterseiten und Ecken nicht mehr so hart dunkel)
    static const float shade[6] = {0.80f, 0.80f, 1.0f, 0.60f, 0.90f, 0.90f};
    // (AOM bis 2.03: Helligkeit je Stufe 0,58 / 0,73 / 0,87 / 1; ab 2.04 im Shader: 1 - 0,07 je halbe Stufe Dunkelheit)
    // Ecken pro Fläche, gegen den Uhrzeigersinn von außen gesehen
    static const float F[6][4][3] = {
        {{1,0,0},{1,1,0},{1,1,1},{1,0,1}},  // +X
        {{0,0,1},{0,1,1},{0,1,0},{0,0,0}},  // -X
        {{0,1,1},{1,1,1},{1,1,0},{0,1,0}},  // +Y
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}},  // -Y
        {{1,0,1},{1,1,1},{0,1,1},{0,0,1}},  // +Z
        {{0,0,0},{0,1,0},{1,1,0},{1,0,0}}   // -Z
    };
    const float inv = 1.f / ATLAS_N, eps = 0.02f;  // eps: kein Übersprechen zwischen Kacheln

    auto metaAny = [&](int lx, int ly, int lz) {  // ab 1.75: Zustand eines Nachbarn (auch im Nachbar-Chunk)
        if (ly < 0 || ly >= CY) return 0;
        const int dcx = lx < 0 ? -1 : (lx >= CX ? 1 : 0), dcz = lz < 0 ? -1 : (lz >= CZ ? 1 : 0);
        const Chunk* nc = (dcx == 0 && dcz == 0) ? &c : w.find(c.cx + dcx, c.cz + dcz);
        return nc ? int(nc->getMeta(lx - dcx * CX, ly, lz - dcz * CZ)) : 0;
    };
    // Fläche ausgeben; je Ecke: sl = Himmelslicht-Helligkeit, tl = Fackellicht, ao = Ecken-Verdunklung (0..3)
    // ab 1.80 fließendes Wasser: eigene Kachel (die der Shader in Fließrichtung verschiebt); auf der Oberfläche zeigt das Bild
    // nach unten in Fließrichtung (1 +X, 2 -X, 3 +Z, 4 -Z)
    int tileOverride = -1, flowDir = 0;
    // ab 2.21 Wasseroberfläche ohne Stufen: Höhe der Oberfläche an einer Ecke der Zelle (ex, ez = 0 oder 1) = Mittel über die bis
    // zu vier Zellen, die sich die Ecke teilen. Dieselbe Flüssigkeit zählt mit ihrer Höhe (steht sie dort auch darüber, ist die
    // Ecke ganz oben), freie Zellen zählen 0 (zum Rand hin läuft die Fläche flach aus), feste Blöcke zählen nicht mit (an
    // Wänden bleibt das Wasser eben). Nachbarzellen bekommen an der gemeinsamen Kante dieselben Werte: die Fläche ist dicht.
    auto waterCorner = [&](uint8_t b, int x, int y, int z, int ex, int ez) -> float {
        float sum = 0.f;
        int n = 0;
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i) {
                const int qx = x + ex - 1 + i, qz = z + ez - 1 + j;
                const uint8_t q = P(qx, y, qz);
                if (q == b) {
                    if (P(qx, y + 1, qz) == b) return 1.f;
                    sum += waterH(qx, y, qz); ++n;
                } else if (q == AIR || q == WILD_GRASS) ++n;
            }
        return n ? sum / float(n) : waterH(x, y, z);
    };
    bool wCornersOn = false;  // die nächste Fläche bekommt je Ecke die Höhe aus wCornerH statt einer einheitlichen (drop)
    float wCornerH[2][2] = {{1.f, 1.f}, {1.f, 1.f}};
    auto emit = [&](std::vector<Vertex>& V, std::vector<uint32_t>& I, int f, uint8_t b,
                    int wx, int y, int wz, float drop, const float* sl, const int* ao, const float* tl) {
        // ao: Dunkelheit je Ecke in halben Stufen (0 = frei .. 6 = ganz in der Ecke); ab 2.04 verläuft sie der Shader bilinear
        uint32_t aoPack = 0;
        uint32_t base = (uint32_t)V.size();
        int t = tileFor(b, f, (isOriented(b) || b == PLASTIC_B || b == POLY_B || b == CRUSHER_B || b == PLAMP_B || b == DGLASS_B || b == BASALT_B) ? c.getMeta(wx - c.cx * CX, y, wz - c.cz * CZ) : 0);  // ab 1.60 Richtung im Zustand, ab 1.73 Farbe
        bool logTurn = false;  // ab 1.56 liegende Stämme: Achse im Blockzustand (0 senkrecht, 1 entlang X, 2 entlang Z)
        if (isLog(b)) {
            const int ax = (c.getMeta(wx - c.cx * CX, y, wz - c.cz * CZ) & 3) % 3;  // (Bit 4: vom Spieler gesetzt)
            const int faceAx = f < 2 ? 1 : (f < 4 ? 0 : 2);  // Achse der Flächennormale im selben Schema
            t = tileFor(b, faceAx == ax ? 2 : 0);            // Stirnseite: Jahresringe, sonst Rinde
            logTurn = (ax == 1 && f >= 2) || (ax == 2 && f < 2);  // Rinde quer liegend: Kachel um 90 Grad drehen
        }
        if (b == PHANTOM_CHEST) t = phantomChestTile(f, c.getMeta(wx - c.cx * CX, y, wz - c.cz * CZ));  // Vorderseite aus dem Zustand
        if (b == GLASS) {  // ab 1.60: Glasblöcke verschmelzen wie Scheiben, der Rahmen läuft nur am Außenrand
            const int lx = wx - c.cx * CX, lz = wz - c.cz * CZ;
            auto glassAt = [&](int ax, int ay, int az) { return P(ax, ay, az) == GLASS; };
            int L, R, T, B;  // Nachbar in Bildrichtung links/rechts/oben/unten
            if (f < 2)       { L = glassAt(lx, y, lz - 1); R = glassAt(lx, y, lz + 1); T = glassAt(lx, y + 1, lz); B = glassAt(lx, y - 1, lz); }
            else if (f >= 4) { L = glassAt(lx - 1, y, lz); R = glassAt(lx + 1, y, lz); T = glassAt(lx, y + 1, lz); B = glassAt(lx, y - 1, lz); }
            else             { L = glassAt(lx - 1, y, lz); R = glassAt(lx + 1, y, lz); T = glassAt(lx, y, lz - 1); B = glassAt(lx, y, lz + 1); }
            t = TILE_PANE0 + (L ? 0 : 1) + (R ? 0 : 2) + (T ? 0 : 4) + (B ? 0 : 8);
        }
        if (b == DGLASS_B) {  // ab 1.76 Buntglas wie Glas: Blöcke derselben Farbe verschmelzen, der Rahmen läuft nur am Außenrand
            const int lx = wx - c.cx * CX, lz = wz - c.cz * CZ;
            const int col = plasticColorOf(c.getMeta(lx, y, lz));
            auto dgAt = [&](int ax, int ay, int az) { return P(ax, ay, az) == DGLASS_B && plasticColorOf(metaAny(ax, ay, az)) == col; };
            int L, R, T, B;
            if (f < 2)       { L = dgAt(lx, y, lz - 1); R = dgAt(lx, y, lz + 1); T = dgAt(lx, y + 1, lz); B = dgAt(lx, y - 1, lz); }
            else if (f >= 4) { L = dgAt(lx - 1, y, lz); R = dgAt(lx + 1, y, lz); T = dgAt(lx, y + 1, lz); B = dgAt(lx, y - 1, lz); }
            else             { L = dgAt(lx - 1, y, lz); R = dgAt(lx + 1, y, lz); T = dgAt(lx, y, lz - 1); B = dgAt(lx, y, lz + 1); }
            t = TILE_DGLASS0 + col * 16 + (L ? 0 : 1) + (R ? 0 : 2) + (T ? 0 : 4) + (B ? 0 : 8);
        }
        if (b == GRASS && !(c.getMeta(wx - c.cx * CX, y, wz - c.cz * CZ) & GRASS_GREEN)) {  // natürliches Gras im Rubin- bzw. Azurwald (ab 1.52) in dessen Farbe (ab 1.85 nicht gesetztes)
            const uint8_t bio = c.biome[(wz - c.cz * CZ) * CX + (wx - c.cx * CX)];
            if (bio == wgen::RUBY_FOREST) t = t == TILE_GRASS_TOP ? TILE_RUBY_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUBY_GRASS_SIDE : t);
            else if (bio == wgen::AZURE_FOREST) t = t == TILE_GRASS_TOP ? TILE_AZURE_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_AZURE_GRASS_SIDE : t);
            else if (bio == wgen::RUST_WOOD) t = t == TILE_GRASS_TOP ? TILE_RUST_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUST_GRASS_SIDE : t);  // ab 1.89
        }
        if (b == DIRT && (c.getMeta(wx - c.cx * CX, y, wz - c.cz * CZ) & DIRT_WET)) t = TILE_WET_DIRT;  // ab 1.80 gegossen oder beregnet
        if (isLeaves(b) && g_opaqueLeaves.load(std::memory_order_relaxed)) t = solidLeafTile(t);  // ab 2.07
        t = rhodoTile(t, f, wx, y, wz);  // ab 2.34
        if (tileOverride >= 0) t = tileOverride;
        float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
        // Zufällige Drehung/Spiegelung je Block und Fläche (fest aus der Weltposition), damit große Flächen nicht wie ein Raster
        // aussehen. Nur bei Kacheln ohne Richtung (Stein, Erde, Sand, Erze ...), nicht bei Grasseiten, Holz, Brettern, Öfen usw.
        const int rot = (rotatableTile(t) && g_texRotate.load(std::memory_order_relaxed)) ? int(texHash(wx, y, wz, f) & 7u) : 0;
        float br[4];
        for (int k = 0; k < 4; ++k) {
            float cu, cv;  // 0..1 innerhalb der Kachel (v=0 = Bildoberkante)
            if (f < 2)       { cu = F[f][k][2]; cv = 1.f - F[f][k][1]; }
            else if (f >= 4) { cu = F[f][k][0]; cv = 1.f - F[f][k][1]; }
            else             { cu = F[f][k][0]; cv = F[f][k][2]; }
            if (logTurn) { const float tu = cu; cu = 1.f - cv; cv = tu; }
            for (int r = 0; r < (rot & 3); ++r) { const float tu = cu; cu = 1.f - cv; cv = tu; }  // um 90 Grad drehen
            if (rot & 4) cu = 1.f - cu;                                                         // spiegeln
            if ((f == 0 || f == 5) && isOriented(b)) cu = 1.f - cu;  // +X/-Z sind sonst von außen gespiegelt (Bilder mit Richtung)
            if (f == 2 && flowDir) {  // ab 1.80: Bild-unten zeigt in Fließrichtung
                const float fx = F[f][k][0], fz = F[f][k][2];
                if (flowDir == 1) { cu = 1.f - fz; cv = fx; } else if (flowDir == 2) { cu = fz; cv = 1.f - fx; }
                else if (flowDir == 3) { cu = fx; cv = fz; } else { cu = 1.f - fx; cv = 1.f - fz; }
            }
            float u = (tx + eps + cu * (1.f - 2 * eps)) * inv;
            float v = (ty + eps + cv * (1.f - 2 * eps)) * inv;
            float yy = F[f][k][1] > 0.5f ? (wCornersOn ? wCornerH[F[f][k][0] > 0.5f ? 1 : 0][F[f][k][2] > 0.5f ? 1 : 0] : 1.f - drop) : 0.f;
            br[k] = shade[f] * sl[k];  // ab 2.04 ohne Ecken-Verdunklung (die kommt gepackt in ao)
            Vertex vx{wx + F[f][k][0], y + yy, wz + F[f][k][2], u, v, br[k], tl[k]};
            vx.sky = sl[k];  // ohne Flächenrichtung und Ecken-Verdunklung: sonst wirken dunkle Ecken nachts wie Höhle und leuchten auf
            V.push_back(vx);
            const int slot = (cu > 0.5f ? 1 : 0) + (cv > 0.5f ? 2 : 0);
            aoPack |= uint32_t(std::max(0, std::min(15, ao[k]))) << (4 * slot);
        }
        for (int k = 0; k < 4; ++k) V[base + uint32_t(k)].ao = float(aoPack);
        if (br[0] + br[2] < br[1] + br[3])  // Diagonale so wählen, dass der Verlauf gleichmäßig bleibt
            I.insert(I.end(), {base + 1, base + 2, base + 3, base + 1, base + 3, base});
        else
            I.insert(I.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    auto emitFlat = [&](std::vector<Vertex>& V, std::vector<uint32_t>& I, int f, uint8_t b, int wx, int y, int wz, float drop, float dark, float tv) {
        static const int FLAT[4] = {0, 0, 0, 0};  // ab 2.04: Dunkelheit 0
        const float sl[4] = {dark, dark, dark, dark}, tl[4] = {tv, tv, tv, tv};
        emit(V, I, f, b, wx, y, wz, drop, sl, FLAT, tl);
    };
    // ab 2.04: Ecken-Schatten für Quader (Stufen, Treppen, Möbel, Zäune, Amboss ...). Liegt eine Ecke auf einer Zellgrenze, verdunkeln
    // die Nachbarzellen dahinter (vor der Fläche gesehen) wie bei vollen Blöcken; so bekommen z. B. Möbel und Zaunpfosten unten
    // einen weichen Kontaktschatten zum Boden und Stufen eine dunklere Kante an der Wand. Ergebnis: Faktor für shade (1 = frei).
    auto boxAO = [&](int f, int x, int y, int z, float lx, float ly, float lz, bool boundary) -> float {
        int base[3] = {x, y, z};
        if (boundary) { base[0] += D[f][0]; base[1] += D[f][1]; base[2] += D[f][2]; }
        const float l[3] = {lx, ly, lz};
        const int na = f / 2;
        int dark = 0, n = 0, step[3] = {0, 0, 0};
        auto occAt = [&](int qx, int qy, int qz) { return (qx < -1 || qx > CX || qz < -1 || qz > CZ) ? 0 : int(BT.occl[P(qx, qy, qz)]); };
        for (int a = 0; a < 3; ++a) {
            if (a == na) continue;
            const int sg = l[a] <= 0.02f ? -1 : (l[a] >= 0.98f ? 1 : 0);
            if (!sg) continue;
            int q[3] = {base[0], base[1], base[2]};
            q[a] += sg;
            dark += occAt(q[0], q[1], q[2]);
            step[a] = sg; ++n;
        }
        if (n == 2) dark += occAt(base[0] + step[0], base[1] + step[1], base[2] + step[2]);
        return 1.f - 0.07f * float(std::min(6, dark));
    };
    // ab 1.66: Wasser (und Gelee) wird mit Rückseiten-Culling gezeichnet. Damit Flächen auch von hinten (z. B. die Oberfläche
    // von unten) sichtbar bleiben, bekommt jede die Rückseite: dieselben 4 Ecken, nur die Dreiecke andersherum (6 Indizes mehr,
    // keine Ecken mehr). Gerastert wird je Blickrichtung nur noch die eine passende Seite.
    auto addBack = [](std::vector<uint32_t>& I) {
        const size_t n = I.size();
        for (size_t t = 0; t < 2; ++t) {
            const uint32_t a = I[n - 6 + 3 * t], b2 = I[n - 5 + 3 * t], c2 = I[n - 4 + 3 * t];
            I.push_back(a); I.push_back(c2); I.push_back(b2);
        }
    };

    m.clear();
    const int ox = c.cx * CX, oz = c.cz * CZ;
    static_assert(CY == Mesh::SECTIONS * 16, "Abschnitte passen nicht zur Welthöhe");
    m.mask = secMask;
    std::vector<uint8_t> wind;  // ab 2.29: Wind je Ecke (0 = bewegt sich nicht, 1 = Spitze einer Pflanze, 2 = Laub, 3 = Spitze einer zwei Blöcke hohen Pflanze), in Bit 6-7 der Lichtfarbe
    std::vector<uint8_t> wdep;  // ab 1.79: Wassertiefe je Wasser-Ecke (0 = kein Wasser, 1..7 = 0..6 Blöcke Wasser darunter), in Bit 5-7 der Lichtfarbe
#ifdef DVH_OKTA
    // ---------- Stumpfhollow: abgestumpfte Oktaeder statt Würfel (Geometrie und Begriffe: Okta.h) ----------
    const okta::Tables& OT = okta::tables();
    auto oktaB = [&BT](uint8_t b) { return BT.opaque[b] != 0 || isLeaves(b); };  // diese Blöcke werden als Oktaeder gezeichnet (Laub deckend)
    // Füllzelle um die Würfelecke (px, py, pz) (chunk-lokal, px und pz in 0..16): voll, wenn alle acht Würfel darum solche Blöcke sind
    auto bFullCalc = [&](int px, int py, int pz) {
        if (py <= 0 || py >= CY) return false;
        for (int dy = -1; dy <= 0; ++dy)
            for (int dx = -1; dx <= 0; ++dx)
                for (int dz = -1; dz <= 0; ++dz)
                    if (!oktaB(P(px + dx, py + dy, pz + dz))) return false;
        return true;
    };
    constexpr int BW1 = CX + 1;
    thread_local std::vector<uint8_t> bfLo, bfHi;  // volle Füllzellen der Eckenebenen bfY und bfY + 1 (je Ebene einmal bestimmt)
    int bfY = INT32_MIN;
    auto bfLayer = [&](std::vector<uint8_t>& L, int py) {
        L.resize(size_t(BW1) * BW1);
        for (int pz = 0; pz <= CZ; ++pz)
            for (int px = 0; px <= CX; ++px) L[size_t(pz) * BW1 + px] = bFullCalc(px, py, pz) ? 1 : 0;
    };
    auto bf = [&](int px, int py, int pz) -> bool { return (py == bfY ? bfLo : bfHi)[size_t(pz) * BW1 + px] != 0; };  // py = bfY oder bfY + 1
    // Licht in der offenen Füllzelle um eine Ecke: das hellste der angrenzenden nicht festen Würfel
    auto cornerLight = [&](int px, int py, int pz, float& sl, float& tl) {
        int sv = 0, tv = 0;
        for (int dy = -1; dy <= 0; ++dy)
            for (int dx = -1; dx <= 0; ++dx)
                for (int dz = -1; dz <= 0; ++dz) {
                    const int qx = px + dx, qy = py + dy, qz = pz + dz;
                    if (qy < 0 || BT.opaque[P(qx, qy, qz)]) continue;
                    sv = std::max(sv, sky.at(qx, qy, qz));
                    if (lit) tv = std::max(tv, tlight.at(qx, qy, qz));
                }
        sl = skyBrightness(float(sv));
        tl = lit ? torchBrightness(float(tv)) : 0.f;
    };
    auto biomeAny = [&](int lx, int lz) -> uint8_t {
        const int dcx = lx < 0 ? -1 : (lx >= CX ? 1 : 0), dcz = lz < 0 ? -1 : (lz >= CZ ? 1 : 0);
        const Chunk* nc = (dcx == 0 && dcz == 0) ? &c : w.find(c.cx + dcx, c.cz + dcz);
        return nc ? nc->biome[(lz - dcz * CZ) * CX + (lx - dcx * CX)] : uint8_t(0);
    };
    // Kachel für die Würfelfläche f des Blocks in der Zelle (lx, y, lz), wie in emit (ohne Glas: das bleibt ein Würfel)
    auto oktaTile = [&](uint8_t b, int f, int lx, int y, int lz, bool& logTurn) -> int {
        logTurn = false;
        const int meta = metaAny(lx, y, lz);
        int t = tileFor(b, f, (isOriented(b) || b == PLASTIC_B || b == POLY_B || b == CRUSHER_B || b == PLAMP_B || b == BASALT_B) ? meta : 0);
        if (isLog(b)) {
            const int ax = (meta & 3) % 3;
            const int faceAx = f < 2 ? 1 : (f < 4 ? 0 : 2);
            t = tileFor(b, faceAx == ax ? 2 : 0);
            logTurn = (ax == 1 && f >= 2) || (ax == 2 && f < 2);
        }
        if (b == PHANTOM_CHEST) t = phantomChestTile(f, meta);
        if (b == GRASS && !(meta & GRASS_GREEN)) {
            const uint8_t bio = biomeAny(lx, lz);
            if (bio == wgen::RUBY_FOREST) t = t == TILE_GRASS_TOP ? TILE_RUBY_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUBY_GRASS_SIDE : t);
            else if (bio == wgen::AZURE_FOREST) t = t == TILE_GRASS_TOP ? TILE_AZURE_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_AZURE_GRASS_SIDE : t);
            else if (bio == wgen::RUST_WOOD) t = t == TILE_GRASS_TOP ? TILE_RUST_GRASS_TOP : (t == TILE_GRASS_SIDE ? TILE_RUST_GRASS_SIDE : t);
        }
        if (b == DIRT && (meta & DIRT_WET)) t = TILE_WET_DIRT;
        if (isLeaves(b)) t = solidLeafTile(t);
        return rhodoTile(t, f, ox + lx, y, oz + lz);  // ab 2.34
    };
    // Lage in der Kachel für einen Punkt (Würfelkoordinaten 0..1) auf der Würfelfläche f, wie in emit
    auto oktaUV = [](int f, const float* q, float& cu, float& cv) {
        if (f < 2)       { cu = q[2]; cv = 1.f - q[1]; }
        else if (f >= 4) { cu = q[0]; cv = 1.f - q[1]; }
        else             { cu = q[0]; cv = q[2]; }
    };
    // Ein Viereck: Ecken (Welt), Lage in der Kachel, Helligkeit je Ecke (Flächenrichtung, Fugen und Himmelslicht), Himmels- und Fackellicht
    auto oq = [&](int t, bool logTurn, int rot, const float p[4][3], const float uv[4][2], const float br[4], float sl, float tl) {
        const float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
        const uint32_t base = uint32_t(m.vertices.size());
        for (int k = 0; k < 4; ++k) {
            float cu = uv[k][0], cv = uv[k][1];
            if (logTurn) { const float tu = cu; cu = 1.f - cv; cv = tu; }
            for (int r = 0; r < (rot & 3); ++r) { const float tu = cu; cu = 1.f - cv; cv = tu; }
            if (rot & 4) cu = 1.f - cu;
            Vertex vx{p[k][0], p[k][1], p[k][2], (tx + eps + cu * (1.f - 2 * eps)) * inv, (ty + eps + cv * (1.f - 2 * eps)) * inv, br[k], tl};
            vx.sky = sl;
            m.vertices.push_back(vx);
        }
        if (br[0] + br[2] < br[1] + br[3]) m.indices.insert(m.indices.end(), {base + 1, base + 2, base + 3, base + 1, base + 3, base});
        else m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    // Helligkeit der Sechsecke nach Richtung (Bit 0 +x, Bit 1 +y, Bit 2 +z): oben heller als unten, dazu ein leichtes Gefälle
    // quer, damit man die vier Schrägen eines Blocks unterscheidet. Verdunklung in den Fugen: je weitere Zelle an der Ecke.
    static const float OSH[8] = {0.68f, 0.74f, 0.83f, 0.91f, 0.72f, 0.78f, 0.89f, 0.97f};
    static const float OAO[3] = {1.f, 0.85f, 0.70f};
    const bool texRot = g_texRotate.load(std::memory_order_relaxed);
    // Blockzelle (x, y, z): Quadrate zu den Achsen-Nachbarn, Sechsecke zu den acht Ecken (wo dort keine volle Füllzelle sitzt)
    auto emitOktaCell = [&](uint8_t b, int x, int y, int z) {
        const int wx = ox + x, wz = oz + z;
        bool cf[8];
        for (int h = 0; h < 8; ++h) cf[h] = bf(x + (h & 1), y + ((h >> 1) & 1), z + ((h >> 2) & 1));
        float p[4][3], uv[4][2], br[4];
        for (int f = 0; f < 6; ++f) {
            const int ax = x + D[f][0], ay = y + D[f][1], az = z + D[f][2];
            const uint8_t nb = P(ax, ay, az);
            if (oktaB(nb)) continue;  // Nachbar ist auch ein Oktaeder: die Quadrate liegen aufeinander
            if (!(BT.see[nb] != 0 || (isLava(nb) && !isLava(P(ax, ay + 1, az))))) continue;
            bool logTurn;
            const int t = oktaTile(b, f, x, y, z, logTurn);
            const int rot = (texRot && rotatableTile(t)) ? int(texHash(wx, y, wz, f) & 7u) : 0;
            const float sl = skyAt(ax, ay, az), tl = torchAt(ax, ay, az);
            for (int k = 0; k < 4; ++k) {
                const float* q = OT.sq[f][k];
                p[k][0] = float(wx) + q[0]; p[k][1] = float(y) + q[1]; p[k][2] = float(wz) + q[2];
                oktaUV(f, q, uv[k][0], uv[k][1]);
                if ((f == 0 || f == 5) && isOriented(b)) uv[k][0] = 1.f - uv[k][0];
                br[k] = shade[f] * sl;
            }
            oq(t, logTurn, rot, p, uv, br, sl, tl);
            if (b == MUSH_CAP_B && f == 3)
                for (size_t k = m.vertices.size() - 4; k < m.vertices.size(); ++k) { m.vertices[k].lamp = 0.80f; m.vertices[k].lampC = 14.f; }
        }
        const bool bark = isLog(b);
        for (int h = 0; h < 8; ++h) {
            if (cf[h]) continue;  // dort sitzt eine volle Füllzelle
            const int tf = (h & 2) ? 2 : 3;  // Schrägen nach oben zeigen die Oberseite, nach unten die Unterseite (von oben gesehen: die ganze Kachel)
            bool logTurn = false;
            const int t = bark ? tileFor(b, 0) : oktaTile(b, tf, x, y, z, logTurn);  // Stämme: ringsum Rinde
            const int rot = (!bark && texRot && rotatableTile(t)) ? int(texHash(wx, y, wz, tf) & 7u) : 0;
            float sl, tl;
            cornerLight(x + (h & 1), y + ((h >> 1) & 1), z + ((h >> 2) & 1), sl, tl);
            float P6[6][3], U6[6][2], B6[6];
            for (int k = 0; k < 6; ++k) {
                const float* q = OT.hx[h][k];
                P6[k][0] = float(wx) + q[0]; P6[k][1] = float(y) + q[1]; P6[k][2] = float(wz) + q[2];
                if (bark) { U6[k][0] = q[2]; U6[k][1] = 1.f - q[1]; }
                else oktaUV(tf, q, U6[k][0], U6[k][1]);
                const int fa = OT.hxA[h][k];
                const int n = (oktaB(P(x + D[fa][0], y + D[fa][1], z + D[fa][2])) ? 1 : 0) + (cf[OT.hxB[h][k]] ? 1 : 0);
                B6[k] = OSH[h] * OAO[n] * sl;
            }
            static const int HQ[2][4] = {{0, 1, 2, 3}, {0, 3, 4, 5}};  // ein Sechseck = zwei Vierecke (alle Flächen bleiben Vierecke)
            for (const auto& hq : HQ) {
                for (int k = 0; k < 4; ++k) {
                    for (int i = 0; i < 3; ++i) p[k][i] = P6[hq[k]][i];
                    uv[k][0] = U6[hq[k]][0]; uv[k][1] = U6[hq[k]][1];
                    br[k] = B6[hq[k]];
                }
                oq(t, false, rot, p, uv, br, sl, tl);
            }
        }
    };
    // Quadrat der vollen Füllzelle um die Ecke (px, py, pz) zur leeren Füllzelle in Richtung f (Boden der Mulden zwischen den Blöcken)
    auto emitBSquare = [&](int px, int py, int pz, int f) {
        const int qx = px - (f == 0 ? 0 : 1), qy = py - (f == 3 ? 1 : 0), qz = pz - (f == 4 ? 0 : 1);  // ein Würfel an der Fläche gibt das Material
        bool logTurn;
        const int t = oktaTile(P(qx, qy, qz), f, qx, qy, qz, logTurn);
        float sl, tl;
        cornerLight(px + D[f][0], py + D[f][1], pz + D[f][2], sl, tl);
        float p[4][3], uv[4][2], br[4];
        for (int k = 0; k < 4; ++k) {
            const float* q = OT.sq[f][k];
            p[k][0] = float(ox + px) + q[0] - 0.5f; p[k][1] = float(py) + q[1] - 0.5f; p[k][2] = float(oz + pz) + q[2] - 0.5f;
            oktaUV(f, q, uv[k][0], uv[k][1]);
            br[k] = shade[f] * OAO[2] * sl;
        }
        oq(t, logTurn, 0, p, uv, br, sl, tl);
    };
    // Blende in einer dünnen Wand: Wo vier feste Blöcke um eine Würfelkante liegen und an beiden Enden der Kante keine volle
    // Füllzelle sitzt, bliebe zwischen den vier Oktaedern ein Loch zum Durchsehen. Ein kleines Quadrat in der Mitte der Kante
    // schließt es (von beiden Seiten sichtbar, jede Seite mit dem Licht ihrer Seite). a = Achse der Kante ab (px, py, pz).
    auto emitMembrane = [&](int a, int px, int py, int pz) {
        const int qx = px - (a == 0 ? 0 : 1), qy = py - (a == 1 ? 0 : 1), qz = pz - (a == 2 ? 0 : 1);
        for (int side = 0; side < 2; ++side) {
            const int f = 2 * a + side;  // side 0 zeigt in +a
            bool logTurn;
            const int t = oktaTile(P(qx, qy, qz), f, qx, qy, qz, logTurn);
            float sl, tl;
            cornerLight(px + (side == 0 ? D[f][0] : 0), py + (side == 0 ? D[f][1] : 0), pz + (side == 0 ? D[f][2] : 0), sl, tl);
            float p[4][3], uv[4][2], br[4];
            for (int k = 0; k < 4; ++k) {
                const float* q = OT.sq[f][k];
                // Quadrat der Würfelfläche f, in die Mitte der Kante verschoben
                const float c3[3] = {q[0] - 0.5f - 0.5f * float(D[f][0]), q[1] - 0.5f - 0.5f * float(D[f][1]), q[2] - 0.5f - 0.5f * float(D[f][2])};
                p[k][0] = float(ox + px) + (a == 0 ? 0.5f : 0.f) + c3[0];
                p[k][1] = float(py) + (a == 1 ? 0.5f : 0.f) + c3[1];
                p[k][2] = float(oz + pz) + (a == 2 ? 0.5f : 0.f) + c3[2];
                oktaUV(f, q, uv[k][0], uv[k][1]);
                br[k] = shade[f] * 0.6f * sl;
            }
            oq(t, logTurn, 0, p, uv, br, sl, tl);
        }
    };
#endif
    for (int y = 0; y < CY; ++y) {
        if (y % 16 == 0) {
            m.sec[y / 16] = uint32_t(m.indices.size()); m.wsec[y / 16] = uint32_t(m.windices.size());
            m.vsec[y / 16] = uint32_t(m.vertices.size()); m.wvsec[y / 16] = uint32_t(m.wvertices.size());
            if (!(secMask >> (y / 16) & 1)) { y += 15; continue; }  // ab 1.65: Abschnitt wird nicht gebaut
        }
#ifdef DVH_OKTA
        if (okta) {  // Füllzellen dieser Ebene: Quadrate zu leeren Nachbar-Füllzellen und Blenden in dünnen Wänden
            if (bfY == y - 1) std::swap(bfLo, bfHi); else bfLayer(bfLo, y);
            bfLayer(bfHi, y + 1);
            bfY = y;
            auto op = [&](int qx, int qy, int qz) { return qy >= 0 && BT.opaque[P(qx, qy, qz)] != 0; };
            // (Flächen genau auf der Chunk-Grenze geben beide Chunks aus: der Nachbar ist vielleicht aus Würfeln gebaut)
            for (int pz = 0; pz <= CZ; ++pz)
                for (int px = 0; px <= CX; ++px) {
                    const bool lo = bf(px, y, pz), hi = bf(px, y + 1, pz);
                    if (lo) {
                        if (!hi) emitBSquare(px, y, pz, 2);
                        if (px < CX && !bf(px + 1, y, pz)) emitBSquare(px, y, pz, 0);
                        if (px > 0 && !bf(px - 1, y, pz)) emitBSquare(px, y, pz, 1);
                        if (pz < CZ && !bf(px, y, pz + 1)) emitBSquare(px, y, pz, 4);
                        if (pz > 0 && !bf(px, y, pz - 1)) emitBSquare(px, y, pz, 5);
                        continue;
                    }
                    if (hi) emitBSquare(px, y + 1, pz, 3);
                    else if (op(px - 1, y, pz - 1) && op(px, y, pz - 1) && op(px - 1, y, pz) && op(px, y, pz)) emitMembrane(1, px, y, pz);
                    if (px < CX && !bf(px + 1, y, pz) && op(px, y - 1, pz - 1) && op(px, y, pz - 1) && op(px, y - 1, pz) && op(px, y, pz)) emitMembrane(0, px, y, pz);
                    if (pz < CZ && !bf(px, y, pz + 1) && op(px - 1, y - 1, pz) && op(px, y - 1, pz) && op(px - 1, y, pz) && op(px, y, pz)) emitMembrane(2, px, y, pz);
                }
        }
#endif
        for (int z = 0; z < CZ; ++z)
            for (int x = 0; x < CX; ++x) {
                uint8_t b = P(x, y, z);
                if (b == AIR) continue;
                int wx = ox + x, wz = oz + z;
                if (b == GLOWSTICK_B) {  // ab 1.67: geworfener Leuchtstab liegt flach am Boden (Bild des Gegenstands, gedreht nach Zustand), leuchtet
                    const int gt = TILE_ITEM0 + 128;
                    const float tx = float(gt % ATLAS_N), ty = float(gt / ATLAS_N), e = 0.02f;
                    const float u0 = (tx + e) * inv, u1 = (tx + 1.f - e) * inv, v0 = (ty + e) * inv, v1 = (ty + 1.f - e) * inv;
                    const int rot = c.getMeta(x, y, z) & 3;
                    const float lo = 0.2f, hi = 0.8f;  // ab 1.67 kleiner: 60 % der Blockbreite, mittig
                    const float cxs[4] = {lo, hi, hi, lo}, czs[4] = {lo, lo, hi, hi};
                    const float us[4] = {u0, u1, u1, u0}, vs[4] = {v0, v0, v1, v1};
                    const uint32_t base = uint32_t(m.vertices.size());
                    for (int k = 0; k < 4; ++k) {
                        const int r = (k + rot) & 3;
                        m.vertices.push_back({float(wx) + cxs[k], float(y) + 0.02f, float(wz) + czs[k], us[r], vs[r], 1.f, 0.f, 1.f, 1.f});
                    }
                    // oben sichtbar (Rückseite gegen den Uhrzeigersinn von oben gesehen)
                    m.indices.insert(m.indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
                    continue;
                }
                if (isTorch(b)) {  // Fackel: dünner Stab (2x2 Pixel, 10 Pixel hoch), strahlt mit voller Helligkeit
                    // Stehend mittig auf dem Boden; an der Wand um 22,5 Grad von der Wand weg geneigt, der Fuß 0,22 über dem Boden an der Wand
                    const int ttile = b == PHANTOM_TORCH ? TILE_PHANTOM_TORCH : (b == SULFUR_TORCH_B ? TILE_SULFUR_TORCH : TILE_TORCH);  // ab 1.82 Schwefelfackel
                    const size_t tv0 = m.vertices.size();
                    const int wallDir = torchWallDir(b, c.getMeta(x, y, z));
                    const float tx = float(ttile % ATLAS_N), ty = float(ttile / ATLAS_N);
                    auto U = [&](float px) { return (tx + px / 16.f) * inv; };
                    auto Vv = [&](float py) { return (ty + py / 16.f) * inv; };
                    const float uL = U(7.f), uR = U(9.f), vTop = Vv(6.f), vBot = Vv(16.f);
                    float bx0 = wx + 0.5f, by0 = float(y), bz0 = wz + 0.5f, ax = 0.f, az = 0.f, ca = 1.f, sa = 0.f;
                    if (wallDir >= 0) {
                        int wdx, wdz;
                        wallDirOffset(wallDir, wdx, wdz);
                        ax = float(-wdx); az = float(-wdz);  // weg von der Wand
                        bx0 += wdx * 0.43f; bz0 += wdz * 0.43f; by0 += 0.22f;
                        ca = 0.9238795f; sa = 0.3826834f;    // cos/sin 22,5 Grad
                    }
                    struct P3 { float x, y, z; };
                    // lokaler Punkt (lx, ly, lz) des stehenden Stabs -> Welt; Neigung = Drehung in der Ebene (weg von der Wand, oben)
                    auto pt = [&](float lx, float ly, float lz) {
                        const float s0 = lx * ax + lz * az;
                        const float px = lx - s0 * ax, pz = lz - s0 * az;
                        const float s1 = s0 * ca + ly * sa, y1 = ly * ca - s0 * sa;
                        return P3{bx0 + px + s1 * ax, by0 + y1, bz0 + pz + s1 * az};
                    };
                    auto quad = [&](P3 a, P3 b2, P3 c2, P3 d, float u0, float v0, float u1, float v1) {
                        uint32_t base = (uint32_t)m.vertices.size();
                        const float tw = b == PHANTOM_TORCH ? 0.f : 1.f, bw = b == PHANTOM_TORCH ? 1.f : 0.f;  // Phantomfackel leuchtet blau statt warm
                        m.vertices.push_back({a.x, a.y, a.z, u0, v1, 1.f, tw, 1.f, bw});
                        m.vertices.push_back({b2.x, b2.y, b2.z, u0, v0, 1.f, tw, 1.f, bw});
                        m.vertices.push_back({c2.x, c2.y, c2.z, u1, v0, 1.f, tw, 1.f, bw});
                        m.vertices.push_back({d.x, d.y, d.z, u1, v1, 1.f, tw, 1.f, bw});
                        m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                    };
                    const float r = 1.f / 16.f, h = 10.f / 16.f;
                    quad(pt(r, 0, -r), pt(r, h, -r), pt(r, h, r), pt(r, 0, r), uL, vTop, uR, vBot);      // +X
                    quad(pt(-r, 0, r), pt(-r, h, r), pt(-r, h, -r), pt(-r, 0, -r), uL, vTop, uR, vBot);  // -X
                    quad(pt(r, 0, r), pt(r, h, r), pt(-r, h, r), pt(-r, 0, r), uL, vTop, uR, vBot);      // +Z
                    quad(pt(-r, 0, -r), pt(-r, h, -r), pt(r, h, -r), pt(r, 0, -r), uL, vTop, uR, vBot);  // -Z
                    // Oberseite = Flamme (Reihenfolge wie bisher: Ecken 0..3 mit v1, v1, v0, v0)
                    {
                        const float fv0 = Vv(6.f), fv1 = Vv(8.f);
                        const P3 c0 = pt(-r, h, r), c1 = pt(r, h, r), c2 = pt(r, h, -r), c3 = pt(-r, h, -r);
                        uint32_t base = (uint32_t)m.vertices.size();
                        m.vertices.push_back({c0.x, c0.y, c0.z, uL, fv1, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c1.x, c1.y, c1.z, uR, fv1, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c2.x, c2.y, c2.z, uR, fv0, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c3.x, c3.y, c3.z, uL, fv0, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                    }
                    if (wallDir >= 0) {  // Unterseite: an der Wand schwebt der Stab und ist von unten zu sehen
                        const float bv0 = Vv(14.f), bv1 = Vv(16.f);
                        const P3 c0 = pt(-r, 0, -r), c1 = pt(r, 0, -r), c2 = pt(r, 0, r), c3 = pt(-r, 0, r);
                        uint32_t base = (uint32_t)m.vertices.size();
                        m.vertices.push_back({c0.x, c0.y, c0.z, uL, bv1, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c1.x, c1.y, c1.z, uR, bv1, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c2.x, c2.y, c2.z, uR, bv0, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.vertices.push_back({c3.x, c3.y, c3.z, uL, bv0, 1.f, b == PHANTOM_TORCH ? 0.f : 1.f, 1.f, b == PHANTOM_TORCH ? 1.f : 0.f});
                        m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                    }
                    if (b == SULFUR_TORCH_B)  // ab 1.82: leuchtet hellgrün statt warm
                        for (size_t k = tv0; k < m.vertices.size(); ++k) { m.vertices[k].torch = 0.f; m.vertices[k].lamp = 1.f; m.vertices[k].lampC = 16.f; }
                    continue;
                }
                if (isCrossPlant(b)) {  // Setzling / verbrannter Busch: zwei gekreuzte Flächen, von beiden Seiten sichtbar
                    int ptile = tileFor(b, 0);
                    if (b == WILD_GRASS) {  // ab 1.62: eine von 12 Formen (fest aus der Lage) in der Farbe des Grases darunter
                        const uint8_t g = y > 0 ? P(x, y - 1, z) : uint8_t(AIR);
                        int col = 0;
                        if (g == RUBY_GRASS) col = 1;
                        else if (g == AZURE_GRASS) col = 2;
                        else if (g == YELLOW_GRASS) col = 3;
                        else if (g == VIOLET_GRASS_B) col = 4;  // ab 1.75 hohes violettes Gras
                        else if (g == RUST_GRASS) col = 5;      // ab 1.90 auf gesätem Rostgras
                        else if (g == GRASS && !(c.getMeta(x, y - 1, z) & GRASS_GREEN)) {  // ab 1.85 gesetztes grünes Gras bleibt grün
                            const uint8_t bio = c.biome[z * CX + x];
                            col = bio == wgen::RUBY_FOREST ? 1 : (bio == wgen::AZURE_FOREST ? 2 : (bio == wgen::RUST_WOOD ? 5 : 0));
                        }
                        ptile = (col == 4 ? TILE_VWG0 : col == 5 ? TILE_RUST_WG0 /* ab 1.89 Rosthain */ : TILE_WG0 + col * 12) + int(texHash(wx, y, wz, 7) % 12u);
                    }
                    if (b == VEG_B) ptile = tileFor(b, 0, c.getMeta(x, y, z));  // ab 1.78 Sorte und Wachstum
                    const float tx = float(ptile % ATLAS_N), ty = float(ptile / ATLAS_N);
                    const float u0 = (tx + 0.02f) * inv, u1 = (tx + 0.98f) * inv, v0 = (ty + 0.02f) * inv, v1 = (ty + 0.98f) * inv;
                    const float shadeS = skyAt(x, y, z);
                    const float tvS = torchAt(x, y, z);
                    const bool full = b == COTTON_LOWER || b == WILD_GRASS || b == VIOLET_VINE_B || b == COBWEB_B || b == VEG_B;  // ab 1.75 Ranken und Spinnweben ganz hoch
                    const float y0 = float(y), y1 = y0 + (full ? 1.0f : 0.95f), p0 = b == COBWEB_B ? 0.02f : 0.10f, p1 = b == COBWEB_B ? 0.98f : 0.90f;  // Baumwolle: unten bündig mit der oberen Hälfte
                    // ab 2.04: Pflanzen auf festem Boden sind am Fuß dunkler, so wirken sie verwurzelt statt aufgeklebt (nicht Spinnweben,
                    // hängende Ranken und Kristalle)
                    const bool rooted = b != COBWEB_B && b != VIOLET_VINE_B && b != SULFUR_CRYSTAL_B && y > 0 && opaque(P(x, y - 1, z));
                    const float plantFoot = rooted ? 0.62f : 1.f;
                    // ab 2.29 Wind: Gras, Setzlinge, Baumwolle und Gemüse wiegen sich an der Spitze, der Fuß steht fest. Die obere
                    // Hälfte der Baumwolle bewegt sich unten wie die Spitze der unteren und oben weiter. Pilze, Spinnweben,
                    // Ranken und Kristalle bewegen sich nicht.
                    const bool sways = b != COBWEB_B && b != VIOLET_VINE_B && b != SULFUR_CRYSTAL_B && b != MUSHROOM_B;
                    const uint8_t windTop = !sways ? 0 : (b == COTTON_UPPER ? 3 : 1), windBot = (sways && b == COTTON_UPPER) ? 1 : 0;
                    auto plane = [&](float ax, float az, float bx, float bz) {
                        for (int side = 0; side < 2; ++side) {  // Vorder- und Rückseite (gegenläufige Reihenfolge)
                            const float sx = side ? bx : ax, sz = side ? bz : az, ex = side ? ax : bx, ez = side ? az : bz;
                            uint32_t base = (uint32_t)m.vertices.size();
                            m.vertices.push_back({sx, y0, sz, u0, v1, shadeS * plantFoot, tvS, shadeS});  // ab 2.04 unten dunkler (steht im Boden)
                            m.vertices.push_back({sx, y1, sz, u0, v0, shadeS, tvS, shadeS});
                            m.vertices.push_back({ex, y1, ez, u1, v0, shadeS, tvS, shadeS});
                            m.vertices.push_back({ex, y0, ez, u1, v1, shadeS * plantFoot, tvS, shadeS});
                            m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                            if (windTop | windBot) {
                                wind.resize(m.vertices.size(), 0);
                                wind[base] = wind[base + 3] = windBot; wind[base + 1] = wind[base + 2] = windTop;
                            }
                        }
                    };
                    const size_t v0i = m.vertices.size();
                    plane(wx + p0, wz + p0, wx + p1, wz + p1);
                    plane(wx + p1, wz + p0, wx + p0, wz + p1);
                    if (b == MUSHROOM_B) for (size_t k = v0i; k < m.vertices.size(); ++k) { m.vertices[k].lamp = 0.85f; m.vertices[k].lampC = 14.f; }  // ab 1.75 leuchtet von selbst
                    if (b == SULFUR_CRYSTAL_B) {  // ab 1.81 ebenso; ab 1.82 auch an der Decke (hängend) und an Wänden (waagerecht aus der Wand)
                        const int face = crystalFace(c.getMeta(x, y, z));
                        for (size_t k = v0i; k < m.vertices.size(); ++k) {
                            Vertex& v = m.vertices[k];
                            v.lamp = 0.9f; v.lampC = 16.f;
                            if (face == 1) v.y = 2.f * y0 + 1.f - v.y;
                            else if (face >= 2) {
                                int wdx, wdz; wallDirOffset(face - 2, wdx, wdz);
                                const float lx = v.x - (wx + 0.5f), ly = v.y - y0, lz = v.z - (wz + 0.5f);
                                const float bx = wx + 0.5f + 0.5f * wdx, by = y0 + 0.5f, bz = wz + 0.5f + 0.5f * wdz;
                                // nach oben wird "weg von der Wand"; x der Pflanze waagerecht entlang der Wand, z senkrecht
                                v.x = bx - wdx * ly + wdz * lx;
                                v.z = bz - wdz * ly - wdx * lx;
                                v.y = by + lz;
                            }
                        }
                    }
                    continue;
                }
                if (isLadder(b)) {  // Leiter: dünne Platte dicht vor der Wand, von beiden Seiten sichtbar
                    int wdx, wdz;
                    ladderWall(b, wdx, wdz);
                    const float off = 1.f / 16.f;
                    // Platte parallel zur Wand: bei Wand in X-Richtung liegt sie bei x = 1-off bzw. off, sonst bei z
                    const float tx = float(TILE_LADDER % ATLAS_N), ty = float(TILE_LADDER / ATLAS_N);
                    const float u0 = (tx + eps) * inv, u1 = (tx + 1.f - eps) * inv, v0 = (ty + eps) * inv, v1 = (ty + 1.f - eps) * inv;
                    const float darkL = skyAt(x, y, z);
                    const float shL = darkL * (wdx != 0 ? 0.8f : 0.9f);
                    const float tvL = torchAt(x, y, z);
                    float ax, az, bx2, bz2;
                    if (wdx != 0) { const float px = wdx > 0 ? wx + 1.f - off : wx + off; ax = bx2 = px; az = float(wz); bz2 = float(wz) + 1.f; }
                    else          { const float pz = wdz > 0 ? wz + 1.f - off : wz + off; az = bz2 = pz; ax = float(wx); bx2 = float(wx) + 1.f; }
                    for (int side = 0; side < 2; ++side) {
                        const float sx = side ? bx2 : ax, sz = side ? bz2 : az, ex = side ? ax : bx2, ez = side ? az : bz2;
                        const float su0 = side ? u1 : u0, su1 = side ? u0 : u1;
                        const uint32_t base = (uint32_t)m.vertices.size();
                        m.vertices.push_back({sx, float(y), sz, su0, v1, shL, tvL, darkL});
                        m.vertices.push_back({sx, float(y) + 1.f, sz, su0, v0, shL, tvL, darkL});
                        m.vertices.push_back({ex, float(y) + 1.f, ez, su1, v0, shL, tvL, darkL});
                        m.vertices.push_back({ex, float(y), ez, su1, v1, shL, tvL, darkL});
                        m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                    }
                    continue;
                }
                if (isFurniture(b)) {  // ab 1.69 Möbel und Sägetisch: Quader, Holz im Muster der Bretter (Bildkoordinaten aus der Lage)
                    const int meta = c.getMeta(x, y, z);
                    const float dark = skyAt(x, y, z), tv = torchAt(x, y, z);
                    const int kind = isFurnB(b) ? furnKind(b) : int(FK_SAWTABLE), wood = isFurnB(b) ? furnWood(b) : 0, fac = furnFacing(meta);
                    furn::Part parts[12];
                    const int np = furn::model(kind, furnRight(meta), parts);
                    static const int FRONT[4] = {5, 0, 4, 1};  // Fläche, die nach vorn zeigt (Norden -Z, Osten +X, Süden +Z, Westen -X)
                    for (int pi = 0; pi < np; ++pi) {
                        const furn::Part& part = parts[pi];
                        const Box q = furn::rot(part.b, fac);
                        const float lo[3] = {q.x0, q.y0, q.z0}, hi[3] = {q.x1, q.y1, q.z1};
                        const bool plast = isPlasticFurn(b);  // ab 1.73 Kunststoffmöbel: Farbe im Zustand
                        const int pcol = plasticColorOf(meta);
                        for (int f = 0; f < 6; ++f) {
                            int t = plast ? TILE_PLASTIC0 + pcol : furn::planksTile(wood);
                            bool stretch = false;
                            if (part.mat == 1) { t = TILE_CUSHION; }
                            else if (part.mat == 2) { if (f == FRONT[fac]) { t = plast ? TILE_PDRAWER0 + pcol : drawerTile(wood); stretch = true; } }
                            else if (part.mat == 3) t = TILE_METAL;
                            else if (part.mat == 4) { if (f == 2 || f == 3) t = TILE_METAL; else { t = TILE_SAW_BLADE; stretch = true; } }
                            else if (part.mat == 5) { t = f == 2 ? TILE_SAW_TOP : (f == 3 ? TILE_SAW_SIDE : TILE_SAW_SIDE); stretch = f != 3; }
                            else if (part.mat == 6) { t = f == 2 ? TILE_SAW_TOP : TILE_SAW_SIDE; stretch = f == 2; }
                            const int axis = f / 2;
                            const bool boundary = (f % 2) == 0 ? hi[axis] >= 1.f : lo[axis] <= 0.f;
                            if (boundary && opaque(P(x + D[f][0], y + D[f][1], z + D[f][2]))) continue;
                            // Sägeblatt: nur die beiden großen Flächen (rundes Blatt mit Alpha-Test). Die schmalen Kanten des Quaders
                            // würden einen eckigen Rahmen um das runde Blatt zeichnen, darum fallen sie weg.
                            if (part.mat == 4 && (f == 2 || f == 3 || ((f < 2) != (fac == 0 || fac == 2)))) continue;
                            const float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
                            const uint32_t base = (uint32_t)m.vertices.size();
                            for (int k = 0; k < 4; ++k) {
                                const float lx = F[f][k][0] > 0.5f ? q.x1 : q.x0, ly = F[f][k][1] > 0.5f ? q.y1 : q.y0, lz = F[f][k][2] > 0.5f ? q.z1 : q.z0;
                                float cu, cv;
                                if (stretch) {  // ganze Kachel über die Fläche
                                    float ux = (f < 2) ? (F[f][k][2] > 0.5f ? 1.f : 0.f) : (F[f][k][0] > 0.5f ? 1.f : 0.f);
                                    float uy = (f == 2 || f == 3) ? (F[f][k][2] > 0.5f ? 1.f : 0.f) : (F[f][k][1] > 0.5f ? 0.f : 1.f);
                                    if (f == 2 || f == 3) {  // ab 1.70: Ober-/Unterseite dreht mit dem Möbel (Schlitz des Sägetischs unter dem Blatt)
                                        const float X = ux, Z = uy;
                                        if (fac == 1) { ux = Z; uy = 1.f - X; }
                                        else if (fac == 2) { ux = 1.f - X; uy = 1.f - Z; }
                                        else if (fac == 3) { ux = 1.f - Z; uy = X; }
                                    }
                                    cu = ux; cv = uy;
                                } else if (f < 2) { cu = lz; cv = 1.f - ly; }
                                else if (f >= 4) { cu = lx; cv = 1.f - ly; }
                                else { cu = lx; cv = lz; }
                                cu = cu - std::floor(cu * 0.9999f); cv = cv - std::floor(cv * 0.9999f);  // (über den Block hinaus: wiederholen)
                                const float u = (tx + eps + cu * (1.f - 2 * eps)) * inv, v = (ty + eps + cv * (1.f - 2 * eps)) * inv;
                                Vertex vx{wx + lx, y + ly, wz + lz, u, v, shade[f] * dark * boxAO(f, x, y, z, lx, ly, lz, boundary), tv};  // ab 2.04 mit Ecken-Schatten
                                vx.sky = dark;
                                m.vertices.push_back(vx);
                            }
                            m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                        }
                    }
                    continue;
                }
                if (isConnBlock(b)) {  // ab 1.59 Zaun, Zauntor, Glasscheibe: Quader mit Bildkoordinaten aus der Lage (wie Treppen)
                    auto getL = [&](int lx, int ly, int lz) { return P(lx, ly, lz); };
                    auto metaL = [&](int lx, int ly, int lz) {  // Zustand eines Nachbarn (auch im Nachbar-Chunk)
                        const int dcx = lx < 0 ? -1 : (lx >= CX ? 1 : 0), dcz = lz < 0 ? -1 : (lz >= CZ ? 1 : 0);
                        const Chunk* nc = (dcx == 0 && dcz == 0) ? &c : w.find(c.cx + dcx, c.cz + dcz);
                        return nc ? int(nc->getMeta(lx - dcx * CX, ly, lz - dcz * CZ)) : 0;
                    };
                    const int meta = c.getMeta(x, y, z);
                    const float dark = skyAt(x, y, z), tv = torchAt(x, y, z);
                    auto box = [&](const Box& q, const int* tiles, unsigned skip, float vOff = 0.f, bool trans = false) {  // vOff ab 1.70: Bild senkrecht verschieben (Zauntor)
                        // trans (ab 1.74): halbdurchsichtig im Wasser-Durchgang (Kunststoffscheiben), mit Rückseite
                        std::vector<Vertex>& OV = trans ? m.wvertices : m.vertices;
                        std::vector<uint32_t>& OI = trans ? m.windices : m.indices;
                        const float lo[3] = {q.x0, q.y0, q.z0}, hi[3] = {q.x1, q.y1, q.z1};
                        for (int f = 0; f < 6; ++f) {
                            if (skip & (1u << f)) continue;
                            const int t = tiles[f];
                            const float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
                            const int axis = f / 2;
                            const bool boundary = (f % 2) == 0 ? hi[axis] >= 1.f : lo[axis] <= 0.f;
                            if (boundary && opaque(P(x + D[f][0], y + D[f][1], z + D[f][2]))) continue;
                            const uint32_t base = (uint32_t)OV.size();
                            for (int k = 0; k < 4; ++k) {
                                const float lx = F[f][k][0] > 0.5f ? q.x1 : q.x0, ly = F[f][k][1] > 0.5f ? q.y1 : q.y0, lz = F[f][k][2] > 0.5f ? q.z1 : q.z0;
                                float cu, cv;
                                if (f < 2)       { cu = lz; cv = 1.f - ly - vOff; }
                                else if (f >= 4) { cu = lx; cv = 1.f - ly - vOff; }
                                else             { cu = lx; cv = lz; }
                                const float u = (tx + eps + cu * (1.f - 2 * eps)) * inv, v = (ty + eps + cv * (1.f - 2 * eps)) * inv;
                                Vertex vx{wx + lx, y + ly, wz + lz, u, v, shade[f] * dark * boxAO(f, x, y, z, lx, ly, lz, boundary), tv};  // ab 2.04 mit Ecken-Schatten
                                vx.sky = dark;
                                OV.push_back(vx);
                            }
                            OI.insert(OI.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                            if (trans) addBack(OI);
                        }
                    };
                    if (isFence(b)) {
                        Box bx[5];
                        const int n = fenceBoxes(connMask(b, x, y, z, getL, metaL), bx, false);
                        const int T[6] = {TILE_FENCE, TILE_FENCE, TILE_FENCE_TOP, TILE_FENCE_TOP, TILE_FENCE, TILE_FENCE};
                        for (int i = 0; i < n; ++i) {
                            const bool armZ = i > 0 && bx[i].x1 - bx[i].x0 < 0.2f;  // Arm nach Norden/Süden: Enden sind ±Z
                            box(bx[i], T, i == 0 ? 0u : (armZ ? (1u << 4) | (1u << 5) : 3u));
                        }
                    } else if (isGate(b)) {
                        Box bx[2];
                        const int n = gateBoxes(meta, bx, false);
                        const bool thinZ = (bx[0].z1 - bx[0].z0) < 0.2f;  // dünn in Z: große Flächen sind ±Z
                        const int TX[6] = {TILE_GATE_END, TILE_GATE_END, TILE_GATE_TOPX, TILE_GATE_TOPX, TILE_GATE, TILE_GATE};
                        const int TZ[6] = {TILE_GATE, TILE_GATE, TILE_GATE_TOPZ, TILE_GATE_TOPZ, TILE_GATE_END, TILE_GATE_END};
                        // ab 1.70: 2 Pixel tiefer, damit die Oberkante mit dem Flechtwerk des Zauns (14/16) abschließt
                        for (int i = 0; i < n; ++i) { Box q = bx[i]; q.y0 -= 2.f / 16.f; q.y1 -= 2.f / 16.f; box(q, thinZ ? TX : TZ, 0u, 2.f / 16.f); }
                    } else if (isFreePane(b)) {  // ab 1.69 freie Scheiben: jede Platte verschmilzt mit derselben Platte im Nachbarblock
                        auto segAt = [&](int ax, int ay, int az, int k) { const uint8_t nb = P(ax, ay, az); const int nm = metaL(ax, ay, az); return isFreePane(nb) && paneMat(nm) == paneMat(meta) && (paneSegMask(nb, nm) & (1 << k)); };  // ab 1.74 nur gleiches Material
                        const int seg = paneSegMask(b, meta);
                        const int pm = paneMat(meta);  // ab 1.74: Kunststoffscheibe (halbdurchsichtig, ohne Rahmen)
                        const int PT = TILE_DGLASS0 + std::max(0, std::min(PLASTIC_COLORS - 1, pm - 1)) * 16;  // ab 1.76 wie Glasscheiben, eingefärbt
                        const bool bars = pm == PANE_MAT_BARS;  // ab 1.87 Metallgitter: undurchsichtige Stäbe mit Lücken, ein Bild auf allen Seiten
                        const bool tr = pm != 0 && !bars;
                        // ab 1.88 Metallgitter als echte Stäbe (2 senkrecht, 2 waagerecht, je 2 Pixel breit und so dick wie die Scheibe),
                        // mit geschlossenen Seiten: von der Seite sieht man nicht mehr in die Stäbe hinein
                        for (int k = 0; bars && k < 6; ++k) {
                            if (!(seg & (1 << k))) continue;
                            const PanePart q = paneSeg(k);
                            const bool upP = segAt(x, y + 1, z, k), dnP = segAt(x, y - 1, z, k);
                            const bool ax = q.alongX;
                            const bool lo = ax ? segAt(x - 1, y, z, k) : segAt(x, y, z - 1, k), hi = ax ? segAt(x + 1, y, z, k) : segAt(x, y, z + 1, k);
                            const float t0 = ax ? q.b.z0 : q.b.x0, t1 = ax ? q.b.z1 : q.b.x1;
                            const int B = TILE_BARS, S = TILE_BARS_SIDE;
                            const int TX[6] = {S, S, S, S, B, B}, TZ[6] = {B, B, S, S, S, S};
                            const unsigned aHi = ax ? 1u << 0 : 1u << 4, aLo = ax ? 1u << 1 : 1u << 5;  // Flächen am Ende entlang der Scheibe
                            auto bar = [&](float a0, float a1, float y0, float y1, unsigned skip) {
                                const Box bb = ax ? Box{a0, y0, t0, a1, y1, t1} : Box{t0, y0, a0, t1, y1, a1};
                                box(bb, ax ? TX : TZ, skip);
                            };
                            const float P3 = 3.f / 16.f, P5 = 5.f / 16.f, P11 = 11.f / 16.f, P13 = 13.f / 16.f;
                            const unsigned vSkip = (upP ? (1u << 2) : 0u) | (dnP ? (1u << 3) : 0u);
                            bar(P3, P5, 0.f, 1.f, vSkip);    // senkrechte Stäbe (Spalten 3-4 und 11-12 des Bilds)
                            bar(P11, P13, 0.f, 1.f, vSkip);
                            for (int r = 0; r < 2; ++r) {     // waagerechte Stäbe (Zeilen 3-4 und 11-12), zwischen den senkrechten geteilt
                                const float y0 = r ? P11 : P3, y1 = r ? P13 : P5;
                                bar(0.f, P3, y0, y1, aHi | (lo ? aLo : 0u));
                                bar(P5, P11, y0, y1, aHi | aLo);
                                bar(P13, 1.f, y0, y1, aLo | (hi ? aHi : 0u));
                            }
                        }
                        for (int k = 0; !bars && k < 6; ++k) {
                            if (!(seg & (1 << k))) continue;
                            const PanePart q = paneSeg(k);
                            const bool upP = segAt(x, y + 1, z, k), dnP = segAt(x, y - 1, z, k);
                            int fl = (upP ? 0 : 4) | (dnP ? 0 : 8);
                            unsigned skip = (upP ? (1u << 2) : 0u) | (dnP ? (1u << 3) : 0u);
                            if (q.alongX) {
                                const bool lo = segAt(x - 1, y, z, k), hi = segAt(x + 1, y, z, k);
                                if (!lo) fl |= 1;
                                if (!hi) fl |= 2;
                                if (lo) skip |= 1u << 1;
                                if (hi) skip |= 1u << 0;
                                const int E = bars ? int(TILE_BARS) : (pm ? PT + 15 : int(TILE_PANE_EDGE)), G = bars ? int(TILE_BARS) : (pm ? PT + fl : TILE_PANE0 + fl);
                                const int T[6] = {E, E, E, E, G, G};
                                box(q.b, T, skip, 0.f, tr);
                            } else {
                                const bool lo = segAt(x, y, z - 1, k), hi = segAt(x, y, z + 1, k);
                                if (!lo) fl |= 1;
                                if (!hi) fl |= 2;
                                if (lo) skip |= 1u << 5;
                                if (hi) skip |= 1u << 4;
                                const int E = bars ? int(TILE_BARS) : (pm ? PT + 15 : int(TILE_PANE_EDGE)), G = bars ? int(TILE_BARS) : (pm ? PT + fl : TILE_PANE0 + fl);
                                const int T[6] = {G, G, E, E, E, E};
                                box(q.b, T, skip, 0.f, tr);
                            }
                        }
                    } else {  // Glasscheibe: Rahmen nur am Außenrand des Fensters, benachbarte Scheiben verschmelzen
                        PanePart pp[6];
                        const int n = paneParts(connMask(b, x, y, z, getL, metaL), meta, pp);
                        const bool upP = isPane(P(x, y + 1, z)), dnP = isPane(P(x, y - 1, z));
                        for (int i = 0; i < n; ++i) {
                            const PanePart& q = pp[i];
                            int fl = (upP ? 0 : 4) | (dnP ? 0 : 8);
                            unsigned skip = (upP ? (1u << 2) : 0u) | (dnP ? (1u << 3) : 0u);
                            if (q.alongX) {
                                if (q.lo == CONN_W && !isPane(P(x - 1, y, z))) fl |= 1;
                                if (q.hi == CONN_E && !isPane(P(x + 1, y, z))) fl |= 2;
                                if (q.lo == 0 || isPane(P(x - 1, y, z))) skip |= 1u << 1;
                                if (q.hi == 0 || isPane(P(x + 1, y, z))) skip |= 1u << 0;
                                const int T[6] = {TILE_PANE_EDGE, TILE_PANE_EDGE, TILE_PANE_EDGE, TILE_PANE_EDGE, TILE_PANE0 + fl, TILE_PANE0 + fl};
                                box(q.b, T, skip);
                            } else {
                                if (q.lo == CONN_N && !isPane(P(x, y, z - 1))) fl |= 1;
                                if (q.hi == CONN_S && !isPane(P(x, y, z + 1))) fl |= 2;
                                if (q.lo == 0 || isPane(P(x, y, z - 1))) skip |= 1u << 5;
                                if (q.hi == 0 || isPane(P(x, y, z + 1))) skip |= 1u << 4;
                                const int T[6] = {TILE_PANE0 + fl, TILE_PANE0 + fl, TILE_PANE_EDGE, TILE_PANE_EDGE, TILE_PANE_EDGE, TILE_PANE_EDGE};
                                box(q.b, T, skip);
                            }
                        }
                    }
                    continue;
                }
                if (isShaped(b) || b == ANVIL || b == RESPAWN_CORE || b == GRAVE || isDoor(b)) {  // Treppe 2 Quader, Stufe 1, Amboss 3, Respawnkern/Grab 2, Tür 1
                    Box bxs[3];
                    int nbox = 2;
                    const int meta = c.getMeta(x, y, z);  // ab 1.53: Richtung der Treppe bzw. Seite der Stufe
                    if (b == ANVIL) { anvilBoxes(bxs); nbox = 3; }
                    else if (b == RESPAWN_CORE) respawnBoxes(bxs);
                    else if (b == GRAVE) graveBoxes(bxs);
                    else if (isDoor(b)) { bxs[0] = doorBox(b); nbox = 1; }
                    else if (isSlab(b)) { bxs[0] = slabBox(meta); nbox = 1; }
                    else {  // ab 1.73 Ecken (aus den Nachbartreppen) und umgedreht
                        auto metaN = [&](int lx, int ly, int lz) {  // Zustand eines Nachbarn (auch im Nachbar-Chunk)
                            const int dcx = lx < 0 ? -1 : (lx >= CX ? 1 : 0), dcz = lz < 0 ? -1 : (lz >= CZ ? 1 : 0);
                            const Chunk* nc = (dcx == 0 && dcz == 0) ? &c : w.find(c.cx + dcx, c.cz + dcz);
                            return nc ? int(nc->getMeta(lx - dcx * CX, ly, lz - dcz * CZ)) : 0;
                        };
                        nbox = stairShapeBoxes(meta, stairShapeAt(x, y, z, meta, [&](int lx, int ly, int lz) { return P(lx, ly, lz); }, metaN), bxs);
                    }
                    const bool upsd = isStairs(b) && stairUpside(meta);
                    // ab 1.93 Buntglastreppe/-stufe: halbdurchsichtig im Wasser-Durchgang wie Buntglas (mit Rückseiten); Glas wie Glas
                    const bool tglass = (isGlassShape(b) && (meta & shapeAltBit(b)) != 0) || (isDoor(b) && doorMatDyedGlass(meta));  // ab 1.94 auch Buntglastüren
                    auto& SV = tglass ? m.wvertices : m.vertices;
                    auto& SI = tglass ? m.windices : m.indices;
                    for (int k = 0; k < nbox; ++k) {
                        const Box& q = bxs[k];
                        const float lo[3] = {q.x0, q.y0, q.z0}, hi[3] = {q.x1, q.y1, q.z1};
                        for (int f = 0; f < 6; ++f) {
                            if (k >= 1 && f == (upsd ? 2 : 3)) continue;  // Unter- (umgedreht: Ober-)seite der Stufenteile liegt an der Platte
                            const int t = rhodoTile(tileFor(b, f, (isShaped(b) || isDoor(b)) ? meta : 0), f, wx, y, wz);  // ab 1.71 Türen: Holzart  // ab 1.70 auch Stufen mit zweitem Material
                            const float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
                            const int axis = f / 2;
                            const bool posSide = (f % 2) == 0;
                            const bool boundary = posSide ? hi[axis] >= 1.f : lo[axis] <= 0.f;
                            const int ax = x + D[f][0], ay = y + D[f][1], az = z + D[f][2];
                            if (boundary && opaque(P(ax, ay, az))) continue;
                            const int cx = boundary ? ax : x, cy = boundary ? ay : y, cz = boundary ? az : z;
                            const float dark = skyAt(cx, cy, cz);
                            const float tv = torchAt(x, y, z);
                            const uint32_t base = (uint32_t)SV.size();
                            for (int c = 0; c < 4; ++c) {
                                const float lx = F[f][c][0] > 0.5f ? q.x1 : q.x0, ly = F[f][c][1] > 0.5f ? q.y1 : q.y0, lz = F[f][c][2] > 0.5f ? q.z1 : q.z0;
                                float cu, cv;
                                if (f < 2)       { cu = lz; cv = 1.f - ly; }
                                else if (f >= 4) { cu = lx; cv = 1.f - ly; }
                                else             { cu = lx; cv = lz; }
                                // Tür (ab 1.39): Griff immer auf der Schlossseite (Bild-u = 1 zeigt nach +Z bzw. +X)
                                if (isDoor(b) && f != 2 && f != 3) {
                                    const int uEnd = f < 2 ? 2 : 1;
                                    const int s = doorSide(b);
                                    if ((f < 2) == (s == 1 || s == 3) && uEnd == doorHingeDir(b)) cu = 1.f - cu;  // nur die großen Flächen
                                }
                                const float u = (tx + eps + cu * (1.f - 2 * eps)) * inv, v = (ty + eps + cv * (1.f - 2 * eps)) * inv;
                                Vertex vx{wx + lx, y + ly, wz + lz, u, v, shade[f] * dark * boxAO(f, x, y, z, lx, ly, lz, boundary), tv};  // ab 2.04 mit Ecken-Schatten
                                vx.sky = dark;
                                SV.push_back(vx);
                            }
                            SI.insert(SI.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                            if (tglass) addBack(SI);
                        }
                    }
                    continue;
                }
                if (isLava(b)) {  // Lava: leuchtet selbst (volles Licht, warm getönt), Oberfläche je nach Stufe abgesenkt
                    const float h = lavaH(x, y, z);
                    for (int f = 0; f < 6; ++f) {
                        const int ax = x + D[f][0], ay = y + D[f][1], az = z + D[f][2];
                        const uint8_t nb = P(ax, ay, az);
                        bool vis;
                        if (f == 2)      vis = !isLava(nb);                       // Oberfläche (liegt unter der Blockkante)
                        else if (f == 3) vis = !isLava(nb) && !opaque(nb);
                        else             vis = isLava(nb) ? lavaH(ax, ay, az) < h - 0.01f : !opaque(nb);  // Seiten: auch zu niedrigerer Lava hin
                        if (!vis) continue;
                        const float dark = skyAt(ax, ay, az);  // Himmelslicht wie bei den anderen Blöcken; das Glühen kommt übers Fackellicht
                        emitFlat(m.vertices, m.indices, f, b, wx, y, wz, 1.f - h, dark, 1.f);
                    }
                    continue;
                }
#ifdef DVH_OKTA
                if (okta && oktaB(b)) { emitOktaCell(b, x, y, z); continue; }
#endif
                for (int f = 0; f < 6; ++f) {
                    uint8_t nb = P(x + D[f][0], y + D[f][1], z + D[f][2]);
                    // Laub und Glas sind durchsichtig: feste Blöcke zeigen ihre Fläche auch zu ihnen hin
                    bool see = BT.see[nb] != 0;
                    // Lava füllt ihre Zelle nicht ganz: angrenzende Flächen bleiben oberhalb der Lava sichtbar
                    if (isLava(nb) && !isLava(P(x + D[f][0], y + D[f][1] + 1, z + D[f][2]))) see = true;
                    bool vis;
                    // (bis 2.20 auch eine Stufe zu niedrigerem Wasser derselben Art; ab 2.21 läuft die Oberfläche schräg durch)
                    if (isWaterLike(b))   vis = (nb == AIR || isShaped(nb) || isLadder(nb) || (isWaterLike(nb) && nb != b) || isFurniture(nb) || isFreePane(nb));  // ab 1.69 Erdöl
                    else if (b == JELLY_BLOCK) vis = nb != JELLY_BLOCK && !opaque(nb);  // ab 1.63: Geleeblöcke verschmelzen
                    else if (b == DGLASS_B) vis = !opaque(nb) && !(nb == DGLASS_B && plasticColorOf(metaAny(x + D[f][0], y + D[f][1], z + D[f][2])) == plasticColorOf(c.getMeta(x, y, z)));  // ab 1.75 Buntglas gleicher Farbe verschmilzt
                    // Laub zeigt auch Flächen zum Nachbarlaub: Kronen wirken voll, auch von hinten und durch Lücken
                    else if (isLeaves(b)) vis = BT.thin[nb] || (isLeaves(nb) && !g_simpleLeaves.load(std::memory_order_relaxed)) || nb == WATER || nb == GLASS;  // ab 1.67 Leistungsmodus: keine Flächen zwischen Laub
                    else if (b == GLASS)  vis = BT.thin[nb] || nb == WATER || isLeaves(nb);
                    else                  vis = see;
#ifdef DVH_OKTA
                    // Stumpfhollow, Chunk aus Würfeln: Der Nachbar-Chunk ist vielleicht aus Oktaedern gebaut. An der Chunk-Grenze
                    // bleibt die Fläche zu einem festen Nachbarn stehen, wo an einer ihrer Ecken keine volle Füllzelle sitzt (dort
                    // sähe man sonst durch die Mulde des Nachbarn in diesen Chunk hinein).
                    if (!vis && !okta && BT.opaque[b] && oktaB(nb) && ((f == 0 && x == CX - 1) || (f == 1 && x == 0) || (f == 4 && z == CZ - 1) || (f == 5 && z == 0)))
                        for (int k = 0; k < 4 && !vis; ++k) vis = !bFullCalc(x + int(F[f][k][0]), y + int(F[f][k][1]), z + int(F[f][k][2]));
#endif
                    // ab 2.36 Treppen und Stufen unter Wasser: keine Wasserwände um ihre Zelle herum (sie sahen aus wie in einem Glaskasten)
                    if (vis && isWaterLike(b) && isShaped(nb)) {
                        const int ax = x + D[f][0], ay = y + D[f][1], az = z + D[f][2];
                        int wet = P(ax, ay + 1, az) == b ? 1 : 0;
                        for (int k : {0, 1, 4, 5}) { const int qx = ax + D[k][0], qz = az + D[k][2]; if (qx >= -1 && qx <= CX && qz >= -1 && qz <= CZ) wet += P(qx, ay, qz) == b ? 1 : 0; }
                        if (f != 2 ? (P(ax, ay + 1, az) == b || (wet >= 2 && !BT.thin[P(ax, ay + 1, az)])) : wet >= 2) vis = false;
                    }
                    if (!vis) continue;
                    if (isLeaves(b) && isLeaves(nb)) m.leafIn.push_back(uint32_t(m.vertices.size()));  // ab 2.33
                    if (b == JELLY_BLOCK || b == DGLASS_B) {  // ab 1.63: halbdurchsichtig, im Wasser-Durchgang gezeichnet (Alpha aus der Textur); ab 1.75 Buntglas
                        const float dark = skyAt(x + D[f][0], y + D[f][1], z + D[f][2]);
                        const float tv = torchAt(x + D[f][0], y + D[f][1], z + D[f][2]);
                        emitFlat(m.wvertices, m.windices, f, b, wx, y, wz, 0.f, dark, tv);
                        addBack(m.windices);
                        continue;
                    }
                    if (isWaterLike(b)) {
                        const float dark = skyAt(x + D[f][0], y + D[f][1], z + D[f][2]);
                        const float tv = torchAt(x + D[f][0], y + D[f][1], z + D[f][2]);  // Fackellicht vor der Fläche
                        const float drop = 1.f - waterH(x, y, z);  // ab 1.68 je nach Fließstufe
                        // 0 = kein Wasser (Erdöl), sonst 1 + Blöcke Wasser darunter (höchstens 6); ab 1.81 Schwefelsud: durchsichtig
                        // wie Wasser, nur etwas dichter (eine Stufe tiefer gerechnet)
                        auto colDep = [&](int xx, int zz) -> int {
                            if (b == WATER) { int n = 1; while (n < 7 && y - n >= 0 && P(xx, y - n, zz) == WATER) ++n; return n; }
                            if (b == SUD) { int n = 1; while (n < 5 && y - n >= 0 && P(xx, y - n, zz) == SUD) ++n; return std::min(7, n + 1); }
                            return 0;
                        };
                        const int dep = colDep(x, z);
                        wdep.resize(m.wvertices.size(), 0);
                        if ((b == WATER || b == SUD) && f != 3 && waterMeta(x, y, z) > 0) {  // ab 1.80 fließendes Wasser sichtbar bewegt (ab 1.81 auch Sud)
                            if (f != 2) tileOverride = b == SUD ? TILE_SUD_FALL : TILE_WATER_FALL;  // Seiten: fällt nach unten
                            else if (P(x, y + 1, z) != b) {          // Oberfläche: zum niedrigsten Nachbarn hin
                                const float hh = waterH(x, y, z);
                                static const int ND[4][3] = {{1, 0, 1}, {-1, 0, 2}, {0, 1, 3}, {0, -1, 4}};
                                float best = hh - 0.01f;
                                for (const auto& nd : ND) {
                                    const uint8_t q = P(x + nd[0], y, z + nd[1]);
                                    const float nh = q == b ? waterH(x + nd[0], y, z + nd[1]) : (q == AIR ? 0.f : 99.f);
                                    if (nh < best) { best = nh; flowDir = nd[2]; }
                                }
                                if (flowDir) tileOverride = b == SUD ? TILE_SUD_FLOW : TILE_WATER_FLOW;
                            }
                        }
                        const size_t sv0 = m.wvertices.size();
                        if (f != 3) {  // ab 2.21 Oberfläche ohne Stufen: je Ecke die gemittelte Höhe (auch für die Oberkante der Seiten)
                            wCornersOn = true;
                            for (int ex = 0; ex < 2; ++ex)
                                for (int ez = 0; ez < 2; ++ez) wCornerH[ex][ez] = waterCorner(b, x, y, z, ex, ez);
                        }
                        if (f == 2) {
                            // ab 2.21 dünnes Wasser läuft am Rand durchsichtig aus: je Ecke, wie stark (in den Werten der
                            // Ecken-Schatten: im Wasser-Durchgang liest der Shader sie als Durchsichtigkeit). So folgt der Rand
                            // einer Pfütze nicht mehr den Blockkanten, und ihre Ecken sind rund.
                            int fade[4];
                            for (int k = 0; k < 4; ++k) {
                                const float hc = wCornerH[F[f][k][0] > 0.5f ? 1 : 0][F[f][k][2] > 0.5f ? 1 : 0];
                                const float al = std::min(1.f, std::max(0.f, (hc - 0.045f) / 0.04f));
                                fade[k] = al >= 1.f ? 0 : std::min(15, int(std::lround((1.f - al) / 0.07f)));
                            }
                            const float sl4[4] = {dark, dark, dark, dark}, tl4[4] = {tv, tv, tv, tv};
                            emit(m.wvertices, m.windices, f, b, wx, y, wz, drop, sl4, fade, tl4);
                        } else emitFlat(m.wvertices, m.windices, f, b, wx, y, wz, drop, dark, tv);
                        wCornersOn = false;
                        tileOverride = -1; flowDir = 0;
                        if (b == SUD) for (size_t k = sv0; k < m.wvertices.size(); ++k) { m.wvertices[k].lamp = std::max(m.wvertices[k].lamp, 0.3f); m.wvertices[k].lampC = 15.f; }  // ab 1.81 Sud leuchtet schwach von selbst
                        wdep.resize(m.wvertices.size(), uint8_t(dep));
                        if (dep > 0 && f == 2 && P(x, y + 1, z) != b) {
                            // ab 1.81 Oberfläche: Tiefe je Ecke aus den (bis zu) vier angrenzenden Wassersäulen gemittelt, damit die Farbe
                            // zwischen seichtem und tiefem Wasser fließend übergeht statt an der Blockkante zu springen
                            for (size_t k = sv0; k < m.wvertices.size(); ++k) {
                                const int ox = m.wvertices[k].x - float(wx) > 0.5f ? 0 : -1, oz = m.wvertices[k].z - float(wz) > 0.5f ? 0 : -1;
                                int sum = 0, n = 0;
                                for (int a = 0; a <= 1; ++a)
                                    for (int c2 = 0; c2 <= 1; ++c2) {
                                        const int xx = x + ox + a, zz = z + oz + c2;
                                        if (P(xx, y, zz) != b || P(xx, y + 1, zz) == b) continue;
                                        sum += colDep(xx, zz); ++n;
                                    }
                                if (n > 0) wdep[k] = uint8_t(std::max(1, std::min(7, (sum + n / 2) / n)));
                            }
                        }
                        addBack(m.windices);
                        continue;
                    }
                    int ao[4];
                    float sl[4], tl[4];
                    const bool trunk = isLog(b) && f != 2 && f != 3 && !(c.getMeta(x, y, z) & 16);  // (Bit 4 = vom Spieler gesetzt)
                    const int na = f / 2, ta = (na + 1) % 3, tb = (na + 2) % 3;
                    for (int k = 0; k < 4; ++k) {
                        int base[3] = {x + D[f][0], y + D[f][1], z + D[f][2]};
                        int sa = F[f][k][ta] > 0.5f ? 1 : -1, sb = F[f][k][tb] > 0.5f ? 1 : -1;
                        int p1[3] = {base[0], base[1], base[2]}, p2[3] = {base[0], base[1], base[2]},
                            p3[3] = {base[0], base[1], base[2]};
                        p1[ta] += sa; p2[tb] += sb; p3[ta] += sa; p3[tb] += sb;
                        const uint8_t b1 = P(p1[0], p1[1], p1[2]), b2 = P(p2[0], p2[1], p2[2]), b3 = P(p3[0], p3[1], p3[2]);
                        bool s1 = opaque(b1), s2 = opaque(b2), cr = opaque(b3);
                        // ab 2.04: Dunkelheit in halben Stufen; Laub, Stufen, Treppen, Möbel und Zäune zählen halb
                        const int o1 = BT.occl[b1], o2 = BT.occl[b2], o3 = BT.occl[b3];
                        ao[k] = (s1 && s2) ? 6 : std::min(6, o1 + o2 + o3);
                        // weiches Licht: Mittel über die Zelle vor der Fläche und die freien Nachbarzellen dieser Ecke
                        float ss = float(sky.at(base[0], base[1], base[2])), ts = lit ? float(tlight.at(base[0], base[1], base[2])) : 0.f;
                        int n = 1;
                        if (!s1) { ss += sky.at(p1[0], p1[1], p1[2]); if (lit) ts += tlight.at(p1[0], p1[1], p1[2]); ++n; }
                        if (!s2) { ss += sky.at(p2[0], p2[1], p2[2]); if (lit) ts += tlight.at(p2[0], p2[1], p2[2]); ++n; }
                        if (!cr && !(s1 && s2)) { ss += sky.at(p3[0], p3[1], p3[2]); if (lit) ts += tlight.at(p3[0], p3[1], p3[2]); ++n; }
                        sl[k] = skyBrightness(ss / float(n));
                        // ab 2.36 gewachsene Stämme bekommen unter ihrer Krone mehr Himmelslicht ab (sonst wirkte jede Rinde dort fast
                        // schwarz); in Höhlen, ohne Himmelslicht, bleibt es dunkel
                        if (trunk) sl[k] = std::max(sl[k], 0.17f + 0.49f * std::min(1.f, ss / float(n) / 3.f));
                        tl[k] = lit ? torchBrightness(ts / float(n)) : 0.f;
                    }
                    emit(m.vertices, m.indices, f, b, wx, y, wz, 0.f, sl, ao, tl);
                    if (b == MUSH_CAP_B && f == 3)  // ab 1.75: die Unterseite des Pilzhuts leuchtet violett
                        for (size_t k = m.vertices.size() - 4; k < m.vertices.size(); ++k) { m.vertices[k].lamp = 0.80f; m.vertices[k].lampC = 14.f; }
                }
            }
    }
    m.sec[Mesh::SECTIONS] = uint32_t(m.indices.size());
    m.wsec[Mesh::SECTIONS] = uint32_t(m.windices.size());
    m.vsec[Mesh::SECTIONS] = uint32_t(m.vertices.size());
    m.wvsec[Mesh::SECTIONS] = uint32_t(m.wvertices.size());
    // ab 1.54: hellblaues Phantomlicht und ab 1.74 farbiges Lampenlicht je Ecke nachtragen (nur wenn eine solche Quelle in
    // Reichweite ist). Jede Fläche besteht aus 4 Ecken; Licht aus den Zellen vor der Fläche, weich gemittelt wie beim Fackellicht.
    if (blueLit || lampLit) {
        const int ox2 = c.cx * CX, oz2 = c.cz * CZ;
        auto lightQuads = [&](std::vector<Vertex>& V) {
            for (size_t i = 0; i + 3 < V.size(); i += 4) {
                const Vertex& a = V[i]; const Vertex& b2 = V[i + 1]; const Vertex& c2 = V[i + 2];
                const float e1[3] = {b2.x - a.x, b2.y - a.y, b2.z - a.z}, e2[3] = {c2.x - a.x, c2.y - a.y, c2.z - a.z};
                float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
                const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                if (nl < 1e-9f) continue;
                for (float& v : n) v /= nl;
                const float cxm = (a.x + c2.x) * 0.5f, cym = (a.y + c2.y) * 0.5f, czm = (a.z + c2.z) * 0.5f;  // Flächenmitte
                for (int k = 0; k < 4; ++k) {
                    Vertex& v = V[i + size_t(k)];
                    // Punkt etwas vor der Fläche, leicht zur Mitte gezogen (sonst läge er genau auf einer Zellgrenze)
                    const float px = v.x + (cxm - v.x) * 0.02f + n[0] * 0.5f, py = v.y + (cym - v.y) * 0.02f + n[1] * 0.5f,
                                pz = v.z + (czm - v.z) * 0.02f + n[2] * 0.5f;
                    float s = 0.f, sp = 0.f; int cnt = 0, best = 0, bestCol = 0;
                    for (int dx = 0; dx < 2; ++dx)
                        for (int dz = 0; dz < 2; ++dz)
                            for (int dy = 0; dy < 2; ++dy) {
                                const int gx = int(std::floor(px + (dx - 0.5f) * 0.98f)) - ox2, gy = int(std::floor(py + (dy - 0.5f) * 0.98f)),
                                          gz = int(std::floor(pz + (dz - 0.5f) * 0.98f)) - oz2;
                                if (blueLit) s += float(blight.at(gx, gy, gz));
                                if (lampLit) {
                                    const int lv = plight.at(gx, gy, gz);
                                    sp += float(lv);
                                    if (lv > best && gy >= 0 && gy < CY && gx >= -LightField::R && gx < CX + LightField::R && gz >= -LightField::R && gz < CZ + LightField::R) {
                                        best = lv;
                                        bestCol = pcol[(size_t(gx + LightField::R) * LightField::RW + (gz + LightField::R)) * CY + gy];
                                    }
                                }
                                ++cnt;
                            }
                    if (blueLit) v.blue = std::max(v.blue, torchBrightness(s / float(cnt) * 1.15f));
                    if (lampLit && best > 0) { const float lv2 = torchBrightness(sp / float(cnt) * 1.15f); if (lv2 > v.lamp) { v.lamp = lv2; v.lampC = float(bestCol); } }  // ab 1.75 Selbstleuchten bleibt
                }
            }
        };
        lightQuads(m.vertices);
        lightQuads(m.wvertices);
    }
    wdep.resize(m.wvertices.size(), 0);
    for (size_t k = 0; k < m.wvertices.size(); ++k) if (wdep[k]) m.wvertices[k].lampC += 32.f * float(wdep[k]);  // ab 1.79 Wassertiefe
    // ab 1.79: Flächen, deren Kachel leuchtende Pixel haben kann, bekommen Bit 5 der Lichtfarbe (nur sie lesen die Leuchtmaske)
    // ab 2.29: Ecken, die sich im Wind bewegen dürfen, bekommen Bit 6 und 7 (Pflanzen: oben gemerkt; Laub: nach der Kachel)
    wind.resize(m.vertices.size(), 0);
    for (size_t k = 0; k + 3 < m.vertices.size(); k += 4) {
        const float cu = (m.vertices[k].u + m.vertices[k + 2].u) * 0.5f, cv = (m.vertices[k].v + m.vertices[k + 2].v) * 0.5f;
        const int t = int(cu * ATLAS_N) + int(cv * ATLAS_N) * ATLAS_N;
        if (tileMayGlow(t)) for (size_t q = k; q < k + 4; ++q) m.vertices[q].lampC += 32.f;
        if (tileIsLeaf(t)) for (size_t q = k; q < k + 4; ++q) wind[q] = 2;
    }
    for (size_t k = 0; k < m.vertices.size(); ++k) if (wind[k]) m.vertices[k].lampC += 64.f * float(wind[k]);
}
