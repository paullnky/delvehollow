#pragma once
// Items, Werkzeuge, Abbau-Regeln, Rezepte, Schmelzen und Ofen. Reine Logik, ohne Grafik.
// Härte, Werkzeugstufen und Rezeptmuster.
#include "Registry.h"
#include "Atlas.h"
#include "Chunk.h"
#include "PlasticNames.h"
#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

// Item-IDs liegen oberhalb der Block-IDs
enum Item : uint8_t {
    ITEM_BASE = 64,
    STICK = 64, COAL, IRON_INGOT, GOLD_INGOT, DIAMOND,
    WOOD_PICK = 69, STONE_PICK, IRON_PICK, DIAMOND_PICK,
    WOOD_AXE = 73, STONE_AXE, IRON_AXE, DIAMOND_AXE,
    WOOD_SHOVEL = 77, STONE_SHOVEL, IRON_SHOVEL, DIAMOND_SHOVEL,
    FIRE_OPAL = 81,  // Feueropal (Edelstein aus dem Feueropal-Erz)
    FIRE_OPAL_PICK = 82, FIRE_OPAL_AXE, FIRE_OPAL_SHOVEL,  // Werkzeuge der 5. Stufe (über Diamant)
    IRON_HELMET = 85, IRON_CHESTPLATE, IRON_LEGGINGS, IRON_BOOTS,              // Rüstung: je Material Helm, Brustpanzer, Hose, Stiefel
    DIAMOND_HELMET = 89, DIAMOND_CHESTPLATE, DIAMOND_LEGGINGS, DIAMOND_BOOTS,
    FIRE_OPAL_HELMET = 93, FIRE_OPAL_CHESTPLATE, FIRE_OPAL_LEGGINGS, FIRE_OPAL_BOOTS,
    GLASIT_HELMET = 97, GLASIT_CHESTPLATE, GLASIT_LEGGINGS, GLASIT_BOOTS,
    GLASIT = 101,                                           // grünes Erz aus dem Glasit-Erz (wird ohne Schmelzen verarbeitet)
    GLASIT_PICK = 102, GLASIT_AXE, GLASIT_SHOVEL,           // so stark wie Feueropal
    FROSTIUM_HELMET = 105, FROSTIUM_CHESTPLATE, FROSTIUM_LEGGINGS, FROSTIUM_BOOTS,
    FROSTIUM = 109,                                         // Frostium aus dem Frostium-Erz (wird ohne Schmelzen verarbeitet)
    FROSTIUM_PICK = 110, FROSTIUM_AXE, FROSTIUM_SHOVEL,     // so stark wie Feueropal
    WOOD_SWORD = 113, STONE_SWORD, IRON_SWORD, GOLD_SWORD_REMOVED, DIAMOND_SWORD,   // Schwerter (noch ohne Gegner, für später); 116 war das Goldschwert (entfernt)
    FIRE_OPAL_SWORD, GLASIT_SWORD, FROSTIUM_SWORD,
    SHADOW_HELMET = 121, SHADOW_CHESTPLATE, SHADOW_LEGGINGS, SHADOW_BOOTS,  // Schattenrüstung (nur im Amboss: Feueropal + Glasit + Frostium)
    WOOD_DOOR = 125,                                         // Holztür (wird als zwei Türblöcke gesetzt)
    MEAT = 126, COOKED_MEAT,                                 // Fleisch (Wildschwein, Pinguin, Magmakrokodil), roh und gebraten
    OLD_PENGUIN_MEAT = 128, OLD_COOKED_PENGUIN = 129,        // nur in 1.29: wird beim Laden zu Fleisch
    POISON_BOTTLE = 130,                                     // Giftflasche vom Skorpion (mit einem Schwert kombinieren)
    RUBY = 131,                                              // Rubin aus dem Rubinerz (wird ohne Schmelzen verarbeitet)
    RUBY_PICK = 132, RUBY_AXE, RUBY_SHOVEL,                  // so stark wie Feueropal, Glasit und Frostium
    RUBY_SWORD = 135,
    RUBY_HELMET = 136, RUBY_CHESTPLATE, RUBY_LEGGINGS, RUBY_BOOTS,  // volle Rubinrüstung: immun gegen Angriffe von Tieren
    CHITIN = 140,                                            // Chitin (von Krabben und Skorpionen)
    CHITIN_BANDAGE = 141,                                    // Chitinverband: heilt alle fehlenden Herzen
    LEATHER = 142,                                           // Leder (Wildschwein, Rubinfuchs)
    YARN = 143,                                              // Garn (aus der Baumwollpflanze)
    COTTON_SEED = 144,                                       // Baumwollsamen: auf Gras/Erde säen, wächst in 5 Minuten
    BACKPACK = 145,                                          // Rucksack: verdoppelt das Inventar (eigener Platz neben der Rüstung)
    FISHING_ROD = 146,                                       // Angel (ab 1.36): auf Wasser auswerfen, nach 5-10 s beißt etwas an
    AMBER = 147,                                             // Bernstein (selten beim Angeln)
    FISH = 148, COOKED_FISH = 149,                           // Fisch, roh und gebraten (wie Fleisch)
    AMBER_NECKLACE = 150,                                    // Bernsteinkette: Schmuckplatz, 20 % schneller laufen (bis 1.60: 10 %)
    GOLD_CROSS = 151,                                        // goldenes Kreuz (ab 1.44): 5 % beim Angeln
    CROSS_NECKLACE = 152,                                    // Kreuzkette: im Schmuckplatz kann man auf Wasser laufen
    ITEM_END = 153
};
// ab 1.52: weitere Gegenstände. Der Item-Bereich 64..152 ist voll; diese liegen auf IDs, die in der Welt nur als Holztür
// (Scharnier A, 200..215) vorkommen. Gegenstände liegen nie in der Welt und Türzustände nie im Inventar, das verträgt sich.
constexpr uint8_t GRASS_SEED = 200, RUBY_GRASS_SEED = 201, AZURE_GRASS_SEED = 202;              // Grassamen: auf Erde säen
constexpr uint8_t AZURITE = 203;                                                                 // Azurit aus dem Azuriterz (Azurwald)
constexpr uint8_t AZURITE_PICK = 204, AZURITE_AXE = 205, AZURITE_SHOVEL = 206, AZURITE_SWORD = 207;
constexpr uint8_t AZURITE_HELMET = 208, AZURITE_CHESTPLATE = 209, AZURITE_LEGGINGS = 210, AZURITE_BOOTS = 211;  // volle Azuritrüstung: unter Wasser atmen
constexpr uint8_t SHADOW_PICK = 212, SHADOW_AXE = 213, SHADOW_SHOVEL = 214, SHADOW_SWORD = 215;  // Schattenwerkzeuge (Amboss)
constexpr uint8_t ITEM2_FIRST = 200, ITEM2_LAST = 215;
// ab 1.54 auf den Türzuständen mit Scharnier B (231..246): Ektoplasma (lässt der Geist fallen)
// ab 1.58: Asche (fällt aus verbrannter Erde, macht Erde und Gras zu verbrannter Erde)
constexpr uint8_t ECTOPLASM = 231, YELLOW_GRASS_SEED = 233;  // 233 ab 1.60; 232 war bis 1.88 die Asche, ab 1.90 der Rostgrasblock (Chunk.h)
// ab 1.61: Feder (Goldadler), Federkette, Steinschleuder, kleiner Stein (Munition), Stoff, Heißluftballon
constexpr uint8_t FEATHER = 234, FEATHER_NECKLACE = 235, SLINGSHOT = 236, PEBBLE = 237, CLOTH = 238, BALLOON = 239;
constexpr uint8_t JELLY_GOO = 241;  // ab 1.63: Quallengelee (lässt die Qualle fallen)
// ab 1.95 Accessoires: ein Gegenstandstyp (ID 232, bis 1.88 die Asche; in der Welt ein Türzustand), die Sorte im Zusatzwert.
// Neue Accessoires: Sorte vor ACC_END anhängen, Name, Symbol (Textures195.h) und Eintrag in accessoryDefs() ergänzen; sie sind
// dann automatisch tragbar, stehen im Handbuch und können in den Truhen der unterirdischen Räume liegen.
constexpr uint8_t ACCESSORY = 232;
// ACC_LIGHT_REMOVED: das Grubenlicht (bis 1.95), ab 1.96 entfernt; die Nummer bleibt frei, damit gespeicherte Sorten stimmen
enum AccKind : uint16_t { ACC_THORNS = 1, ACC_FIST, ACC_MANA, ACC_SHADOW, ACC_LIGHT_REMOVED, ACC_HEART, ACC_GILLS, ACC_FEATHERFALL,
                          ACC_ROOT, ACC_GUST_REMOVED /* Böenkristall, ab 1.99 entfernt */, ACC_RAGE, ACC_TIDE, ACC_SPARK, ACC_VENOM,
                          ACC_VEIL /* ab 2.06 Schleiermond */, ACC_END };
constexpr uint8_t WILD_GRASS_SEED = 240;  // ab 1.62: Wildgrassamen (auf jedem Grasblock säen)
// ab 1.75 Höhlenfunde auf der früheren ID der Kletterkrallen (1.66-1.74): die Sorte steht im dmg (wie beim Kunststoff).
// dmg 0 sind die alten Kletterkrallen; sie gibt es nicht mehr und sie verschwinden beim Laden (siehe getStack).
constexpr uint8_t XITEM = 242;
// ab 1.76: die Spinnenseide (dmg 1) gibt es nicht mehr; sie wird beim Laden zu Chitin (siehe getStack). dmg 6 ist der Zerkleinerer.
// ab 1.78 Gemüse: je Sorte (Brokkoli, Bohnen, Blumenkohl, Karotte, Tomate) ein Samen (7-11) und das Gemüse (12-16), dazu die Suppe (17)
enum XItemKind : uint16_t { XI_SILK = 1, XI_HEART, XI_SPIDER_NECKLACE, XI_VIOLET_SEEDS, XI_MUSHROOM, XI_CRUSHER,
                            XI_SEED0 = 7, XI_VEG0 = 12, XI_SOUP = 17, XI_CAN = 18 /* ab 1.80 Gießkanne */,
                            XI_BASALT = 19, XI_BASALT_BRICKS = 20, XI_SUD_BUCKET = 21, XI_CRYSTAL = 22, XI_SALT = 23 /* ab 1.81 Schwefeltiefe */,
                            XI_SULFUR_BLOCK = 24, XI_SULFUR_BRICKS = 25, XI_SULFUR_TORCH = 26 /* ab 1.82 */,
                            XI_SNOW_BLOCK = 27 /* ab 1.84 */, XI_IRON_BARS = 28 /* ab 1.87 Metallgitter */, XI_SULFUR_CORE = 29 /* ab 1.87 Beute des Basaltkönigs */,
                            XI_SULFUR_NECKLACE = 30 /* ab 1.89 Schwefelkette: immun gegen Schwefelsud */,
                            XI_RUST_GRASS_SEED = 31 /* ab 1.90 Rostgrassamen */, XI_WHALE_FAT = 32 /* ab 1.90 Walfett (Brennstoff wie Kohle) */,
                            XI_RUST_GRASS = 33 /* ab 1.90 Rostgrasblock (in der Welt RUST_GRASS) */,
                            XI_GSTAIRS0 = 34 /* ab 1.93 Glastreppe: 34 Glas, 35..48 Buntglas der Farben 0..13 */,
                            XI_GSLAB0 = 49 /* ab 1.93 Glasstufe: 49 Glas, 50..63 Buntglas */,
                            XI_LOCKPICK_REMOVED = 64 /* Dietrich, nur 2.06 bis 2.08: beim Laden entfernt */,
                            XI_SILVER_KEY = 65 /* ab 2.09 Silberschlüssel (öffnet eine verschlossene Truhe der unterirdischen Räume) */,
                            XI_RHODO = 66 /* ab 2.33 Rhodochrosit */, XI_RHODO_BRICKS = 67, XI_RHODO_STAIRS = 68, XI_RHODO_BRICK_STAIRS = 69,
                            XI_RHODO_SLAB = 70, XI_RHODO_BRICK_SLAB = 71,
                            XI_END = 72 /* ab 2.06 hat ingKey 7 Bit: höchstens 128 */ };
inline bool isGlassStairX(uint16_t d) { return d >= XI_GSTAIRS0 && d < XI_GSTAIRS0 + 15; }
inline bool isGlassSlabX(uint16_t d) { return d >= XI_GSLAB0 && d < XI_GSLAB0 + 15; }
inline bool isGlassShapeX(uint16_t d) { return isGlassStairX(d) || isGlassSlabX(d); }
// ab 2.33 Treppen und Stufen aus Rhodochrosit
inline bool isRhodoStairX(uint16_t d) { return d == XI_RHODO_STAIRS || d == XI_RHODO_BRICK_STAIRS; }
inline bool isRhodoSlabX(uint16_t d) { return d == XI_RHODO_SLAB || d == XI_RHODO_BRICK_SLAB; }
inline bool isRhodoShapeX(uint16_t d) { return isRhodoStairX(d) || isRhodoSlabX(d); }
inline uint8_t rhodoShapeMat(uint16_t d) { return d == XI_RHODO_STAIRS || d == XI_RHODO_SLAB ? RHODO_B : RHODO_BRICKS_B; }
inline uint16_t rhodoShapeX(uint8_t b, int meta) {  // Gegenstand zu einer Treppe oder Stufe in der Welt
    const bool raw = shapeMatM(b, meta) == RHODO_B;
    return isStairs(b) ? (raw ? XI_RHODO_STAIRS : XI_RHODO_BRICK_STAIRS) : (raw ? XI_RHODO_SLAB : XI_RHODO_BRICK_SLAB);
}
inline int glassShapeColor(uint16_t d) { return int(d) - (isGlassStairX(d) ? XI_GSTAIRS0 : XI_GSLAB0) - 1; }  // -1 Glas, 0..13 Buntglas
inline uint16_t glassShapeX(bool stairs, int color) { return uint16_t((stairs ? XI_GSTAIRS0 : XI_GSLAB0) + 1 + color); }  // color -1 = Glas
// ab 1.82 ist Salz ein eigener Block (der frühere weiße Marmor, ID 156): das Bleichsalz aus 1.81 (XI_SALT) wird beim Laden dazu
// ab 1.81: Sorten, die als Block gesetzt werden (AIR = keine)
inline bool xitemCube(uint16_t d);
inline uint8_t xitemBlock(uint16_t d) {
    if (isGlassStairX(d)) return GLASS_STAIRS_B;  // ab 1.93
    if (isGlassSlabX(d)) return GLASS_SLAB_B;
    switch (d) {
        case XI_CRUSHER: return uint8_t(119);
        case XI_BASALT: return BASALT_B; case XI_BASALT_BRICKS: return BASALT_BRICK_B; case XI_CRYSTAL: return SULFUR_CRYSTAL_B;
        case XI_SULFUR_BLOCK: return SULFUR_BLOCK_B; case XI_SULFUR_BRICKS: return SULFUR_BRICK_B; case XI_SULFUR_TORCH: return SULFUR_TORCH_B;  // ab 1.82
        case XI_SNOW_BLOCK: return SNOW_BLOCK_B;  // ab 1.84
        case XI_RUST_GRASS: return RUST_GRASS;    // ab 1.90
        case XI_RHODO: return RHODO_B; case XI_RHODO_BRICKS: return RHODO_BRICKS_B;  // ab 2.33
        case XI_RHODO_STAIRS: case XI_RHODO_BRICK_STAIRS: return BLUESCHIST_STAIRS;    // (das Material steht im Zustand)
        case XI_RHODO_SLAB: return BLUESCHIST_SLAB; case XI_RHODO_BRICK_SLAB: return BLUESCHIST_BRICK_SLAB;
        default: return uint8_t(AIR);
    }
}
inline bool xitemCube(uint16_t d) { return d == XI_CRUSHER || d == XI_BASALT || d == XI_BASALT_BRICKS || d == XI_SULFUR_BLOCK || d == XI_SULFUR_BRICKS || d == XI_SNOW_BLOCK || d == XI_RUST_GRASS || (d >= XI_RHODO && d <= XI_RHODO_BRICK_SLAB); }  // als Würfel in der Hand
inline uint16_t xitemOfBlock(uint8_t b) {  // ab 1.82: Gegenstand, den ein Block der Schwefeltiefe fallen lässt (0 = keiner)
    switch (b) {
        case BASALT_B: return XI_BASALT; case BASALT_BRICK_B: return XI_BASALT_BRICKS; case SULFUR_CRYSTAL_B: return XI_CRYSTAL;
        case SULFUR_BLOCK_B: return XI_SULFUR_BLOCK; case SULFUR_BRICK_B: return XI_SULFUR_BRICKS; case SULFUR_TORCH_B: return XI_SULFUR_TORCH;
        case SNOW_BLOCK_B: return XI_SNOW_BLOCK;  // ab 1.84
        case RHODO_B: return XI_RHODO; case RHODO_BRICKS_B: return XI_RHODO_BRICKS;  // ab 2.33
        default: return 0;
    }
}
constexpr int VEG_KINDS = 5;
inline bool validXDmg(uint16_t d) { return d >= XI_HEART && d < XI_END && d != XI_LOCKPICK_REMOVED; }  // ab 2.09 ohne den Dietrich
// ab 1.67: Voltarit (Edelstein aus dem Voltariterz), Feuer-, Frost- und Blitzkern, Voltaritrüstung. 247..250 sind gedrehte Truhen,
// die es nur in der Welt gibt (wie die Türzustände 231..246): als Gegenstand frei.
constexpr uint8_t VOLTARITE = 243, FIRE_CORE = 244, FROST_CORE = 245, BOLT_CORE = 246;
constexpr uint8_t VOLTARITE_HELMET = 247, VOLTARITE_CHESTPLATE = 248, VOLTARITE_LEGGINGS = 249, VOLTARITE_BOOTS = 250;
constexpr uint8_t ITEM3_FIRST = 231, ITEM3_LAST = 250;
// ab 1.67 ebenso auf Block-IDs, die nie ins Inventar kommen (Wandfackeln 50..53, Leiter nach Osten 43):
// Feuer-, Frost- und Blitzstab, Leuchtstab, Blitzkette
constexpr uint8_t FIRE_WAND = 50, FROST_WAND = 51, BOLT_WAND = 52, GLOWSTICK = 53, BOLT_NECKLACE = 43;
static_assert(FIRE_WAND == TORCH_N && GLOWSTICK == TORCH_W && BOLT_NECKLACE == LADDER_E, "IDs der neuen Gegenstände");
// ab 1.87 Schwefelstab auf der ID des Grundgesteins (23): Grundgestein ist unzerstörbar und kommt nie ins Inventar (auch nicht im Gottmodus)
constexpr uint8_t SULFUR_WAND = 23;
static_assert(SULFUR_WAND == BEDROCK, "ID des Schwefelstabs");
// ab 1.87 nutzen sich Zauberstäbe ab: ein Zauber = ein Einsatz
constexpr int WAND_USES = 250, SULFUR_WAND_USES = 400;
static_assert(GLOWSTICK_B == FISH && VOLTARITE_ORE == COOKED_FISH, "Blöcke auf Gegenstands-IDs");
// ab 1.67 (Nachtrag): Voltaritwerkzeuge auf den Block-IDs Leiter nach Süden/Westen (44/45), Grabstein (57) und brennender Ofen (58),
// die ebenfalls nie ins Inventar kommen
constexpr uint8_t VOLTARITE_PICK = 44, VOLTARITE_AXE = 45, VOLTARITE_SWORD = 57, VOLTARITE_SHOVEL = 58;
static_assert(VOLTARITE_PICK == LADDER_S && VOLTARITE_AXE == LADDER_W && VOLTARITE_SWORD == GRAVE && VOLTARITE_SHOVEL == FURNACE_LIT, "IDs der Voltaritwerkzeuge");
inline bool isVoltariteTool(uint8_t t) { return t == VOLTARITE_PICK || t == VOLTARITE_AXE || t == VOLTARITE_SHOVEL || t == VOLTARITE_SWORD; }
// ab 1.69 auf Block-IDs, die nie ins Inventar kommen (früherer Kaktus 18, Lava 25..28): Möbel (Art und Holz in Stack::dmg) und Eimer
constexpr uint8_t FURNITURE = 18, OIL_BUCKET = 25, EMPTY_BUCKET = 26, WATER_BUCKET = 27, LAVA_BUCKET = 28;
static_assert(FURNITURE == CACTUS && OIL_BUCKET == LAVA && LAVA_BUCKET == LAVA_FLOW3, "IDs der Möbel und Eimer");
inline bool isBucket(uint8_t t) { return t >= OIL_BUCKET && t <= LAVA_BUCKET; }
// ab 1.70 Steinziegel im Inventar auf der ID der Baumwollpflanze (220, nur in der Welt); gesetzt wird STONE_BRICKS_B
constexpr uint8_t STONE_BRICKS_ITEM = 220;
static_assert(STONE_BRICKS_ITEM == COTTON_LOWER, "ID der Steinziegel");
// ab 1.72 ebenso: Schneeziegel (221, obere Baumwollhälfte) und Schneeball (222, Baumwollspross); gesetzt wird SNOW_BRICKS_B
constexpr uint8_t SNOW_BRICKS_ITEM = 221, SNOWBALL = 222;
static_assert(SNOW_BRICKS_ITEM == COTTON_UPPER && SNOWBALL == COTTON_SPROUT, "IDs der Schneesachen");
inline bool isFullBucket(uint8_t t) { return isBucket(t) && t != EMPTY_BUCKET; }
// ab 1.73 Kunststoff: der Polymerisator im Inventar auf der ID von Wasser (7, nie im Inventar), alles aus Kunststoff auf der ID des
// Wildgrases (255, ebenso). Kunststoff-Stapel: dmg = Form * 16 + Farbe (Form 0 Granulat, 1 Block, 2 Stufe, 3 Treppe, ab 1.74 4 Lampe, 5 Scheibe, 6 Phantomlampe).
// Möbel aus Kunststoff sind Möbel-Stapel (FURNITURE) mit dmg = 0x100 + Art * 16 + Farbe.
constexpr uint8_t POLYMERIZER_ITEM = 7, PLASTIC = 255;
static_assert(POLYMERIZER_ITEM == WATER && PLASTIC == WILD_GRASS, "IDs des Kunststoffs");
enum PlasticForm : int { PF_GRANULATE = 0, PF_BLOCK, PF_SLAB, PF_STAIRS, PF_LAMP, PF_PANE, PF_PHLAMP, PF_GLASS, PF_FORMS };  // ab 1.74 Lampe, Scheibe, Phantomlampe;
// ab 1.75 gibt es nur noch eine Lampe (PF_PHLAMP wird beim Laden zur Lampe, siehe getStack), dazu Buntglas (PF_GLASS) und Buntglasscheiben (PF_PANE)
inline int plasticNameRow(int form) { return form == PF_LAMP ? 10 : (form == PF_PANE ? 11 : ((form == PF_GLASS || form == PF_PHLAMP) ? 12 : form)); }  // ab 1.75 Zeile 12 Buntglas
inline uint16_t plasticDmg(int form, int color) { return uint16_t(form * 16 + color); }
inline int plasticForm(uint16_t d) { return std::min(int(PF_FORMS) - 1, int(d >> 4)); }
inline int plasticColor(uint16_t d) { return std::min(PLASTIC_COLORS - 1, int(d & 15)); }
inline bool validPlasticDmg(uint16_t d) { return (d >> 4) < PF_FORMS && (d >> 4) != PF_PHLAMP && (d & 15) < PLASTIC_COLORS; }
// ab 1.74 Floß: im Inventar ein Ballon-Stapel mit dmg = 0x100 + Holzart (es gibt keine freie Gegenstands-ID mehr)
constexpr uint16_t RAFT_DMG = 0x100;
inline bool isRaftDmg(uint16_t d) { return (d & 0xFF00) == RAFT_DMG && (d & 0xFF) < WOOD_TYPES; }
inline uint16_t raftDmg(int wood) { return uint16_t(RAFT_DMG | (wood < 0 || wood >= WOOD_TYPES ? 0 : wood)); }
inline int raftWood(uint16_t d) { return isRaftDmg(d) ? int(d & 0xFF) : 0; }
inline bool isPlasticStack(uint8_t t) { return t == PLASTIC; }
// ab 1.74: Kunststoff, der als Würfel gesetzt, gehalten und gezeigt wird (Block, Stufe, Treppe, Lampe; nicht Granulat und Scheibe)
inline bool plasticIsBlock(uint16_t d) { const int f = plasticForm(d); return f == PF_BLOCK || f == PF_SLAB || f == PF_STAIRS || f == PF_LAMP || f == PF_GLASS; }
// Möbel-Stapel: dmg = Art * 8 + Holz (Art 6 = Sägetisch); ab 1.73 Kunststoff: 0x100 + Art * 16 + Farbe
constexpr uint16_t FURN_PLASTIC = 0x100;
inline uint16_t furnDmg(int kind, int wood) { return uint16_t(kind * 8 + (kind == FK_SAWTABLE ? 0 : wood)); }
inline uint16_t furnDmgPlastic(int kind, int color) { return uint16_t(FURN_PLASTIC | (kind << 4) | color); }
inline bool furnDmgIsPlastic(uint16_t d) { return (d & FURN_PLASTIC) != 0; }
inline int furnDmgKind(uint16_t d) { return furnDmgIsPlastic(d) ? std::min(FURN_KINDS - 1, int((d >> 4) & 15)) : std::min(int(FK_SAWTABLE), int(d >> 3)); }
inline int furnDmgWood(uint16_t d) { return furnDmgIsPlastic(d) ? 0 : std::min(WOOD_TYPES - 1, int(d & 7)); }
inline int furnDmgColor(uint16_t d) { return std::min(PLASTIC_COLORS - 1, int(d & 15)); }
inline bool validFurnDmg(uint16_t d) {
    if (furnDmgIsPlastic(d)) return d < 0x200 && ((d >> 4) & 15) < FURN_KINDS && (d & 15) < PLASTIC_COLORS;
    return (d >> 3) <= FK_SAWTABLE && (d & 7) < WOOD_TYPES && ((d >> 3) < FK_SAWTABLE || (d & 7) == 0);
}
// Block in der Welt für einen Möbel-Stapel (Kunststoff: die Farbe kommt in den Zustand, siehe furnMetaColor)
inline uint8_t furnBlockOf(uint16_t d) {
    if (furnDmgIsPlastic(d)) return uint8_t(PFURN_FIRST + furnDmgKind(d));
    return furnDmgKind(d) == FK_SAWTABLE ? SAWTABLE_B : furnBlock(furnDmgKind(d), furnDmgWood(d));
}
inline int furnMetaColor(uint16_t d) { return furnDmgIsPlastic(d) ? furnDmgColor(d) << 4 : 0; }
inline uint16_t furnDmgOfBlock(uint8_t b, int meta = 0) {
    if (isPlasticFurn(b)) return furnDmgPlastic(furnKind(b), plasticColorOf(meta));
    return b == SAWTABLE_B ? furnDmg(FK_SAWTABLE, 0) : furnDmg(furnKind(b), furnWood(b));
}
inline bool isExtraItem(uint8_t t) { return (t >= FIRE_WAND && t <= GLOWSTICK) || t == SULFUR_WAND || t == BOLT_NECKLACE || isVoltariteTool(t) || t == FURNITURE || isBucket(t) || t == STONE_BRICKS_ITEM || t == SNOW_BRICKS_ITEM || t == SNOWBALL || t == POLYMERIZER_ITEM || t == PLASTIC; }
inline bool isWand(uint8_t t) { return (t >= FIRE_WAND && t <= BOLT_WAND) || t == SULFUR_WAND; }  // ab 1.87 auch der Schwefelstab
constexpr int ITEM_ICONS_1 = ITEM_END - ITEM_BASE;  // Symbole 0..88 für 64..152, danach die neuen
static_assert(ITEM_ICONS_1 == 89, "Symbol der Grassamen (CaveTextures.h)");

struct Stack {
    uint8_t type = AIR;
    uint8_t count = 0;
    uint16_t dmg = 0;  // Abnutzung bei Werkzeugen
    bool empty() const { return count == 0 || type == AIR; }
};
inline bool isX(const Stack& s, int k) { return !s.empty() && s.type == XITEM && s.dmg == k; }  // ab 1.75 Höhlenfund dieser Sorte
// ab 1.78 Gemüse: Sorte 0-4 oder -1
inline int vegSeedKind(const Stack& s) { return !s.empty() && s.type == XITEM && s.dmg >= XI_SEED0 && s.dmg < XI_SEED0 + VEG_KINDS ? int(s.dmg - XI_SEED0) : -1; }
inline int vegKind(const Stack& s) { return !s.empty() && s.type == XITEM && s.dmg >= XI_VEG0 && s.dmg < XI_VEG0 + VEG_KINDS ? int(s.dmg - XI_VEG0) : -1; }

inline bool isItem(uint8_t t) {
    if (t == ACCESSORY) return true;  // ab 1.95 Accessoires (bis 1.88 die Asche)
    return (t >= ITEM_BASE && t < ITEM_END && t != GOLD_SWORD_REMOVED && t != OLD_PENGUIN_MEAT && t != OLD_COOKED_PENGUIN) || (t >= ITEM2_FIRST && t <= ITEM2_LAST) || (t >= ITEM3_FIRST && t <= ITEM3_LAST) || isExtraItem(t);
}
inline bool isBlockType(uint8_t t) {
    return t > AIR && (t < BLOCK_COUNT || t == RUBY_STAIRS || t == RECYCLER || t == PALM_LOG || t == PALM_LEAVES || (t >= EXTRA2_FIRST && t <= 199) || t == AZURE_GRASS || t == AZURITE_ORE || isSlabItem(t) || (isConnBlock(t) && !isFreePane(t)) || (t >= GOLD_LOG && t <= GOLD_SAPLING) || t == GOLD_STAIRS || t == YELLOW_GRASS) && !isLiquid(t) && (!isLadder(t) || t == LADDER) && !isWallTorch(t) && t != CACTUS && t != GRAVE && t != FURNACE_LIT && t != SULFUR_WAND;  // ab 1.87: 23 ist im Inventar der Schwefelstab
}
inline bool validType(uint8_t t) { return isBlockType(t) || isItem(t); }
inline int itemTile(uint8_t t, uint16_t dmg = 0) {
    if (t == ACCESSORY) return TILE_ACC0 + (dmg >= 1 && dmg < ACC_END ? dmg - 1 : 0);  // ab 1.95
    if (t == POLYMERIZER_ITEM) return TILE_POLY_FRONT;  // ab 1.73
    if (t == PLASTIC) {
        const int f = plasticForm(dmg), c = plasticColor(dmg);
        if (f == PF_GRANULATE) return TILE_GRANULATE0 + c;
        if (f == PF_LAMP) return TILE_PLAMP0 + c;          // ab 1.74
        if (f == PF_PANE) return TILE_PPANE_ICON0 + c;
        if (f == PF_GLASS) return TILE_DGLASS0 + c * 16 + 15;  // ab 1.75 Buntglas (ab 1.76 wie Glas, eingefärbt)
        return TILE_PLASTIC0 + c;
    }
    if (t == FURNITURE && furnDmgIsPlastic(dmg)) return TILE_PFURN_ICON0 + furnDmgKind(dmg) * PLASTIC_COLORS + furnDmgColor(dmg);
    if (t == FURNITURE) return furnDmgKind(dmg) == FK_SAWTABLE ? TILE_SAW_ICON : furnIconTile(furnDmgKind(dmg), furnDmgWood(dmg));  // ab 1.69 (ab 1.90 mit Rostholz)
    if (t == STONE_BRICKS_ITEM) return TILE_STONE_BRICKS;  // ab 1.70
    if (t == SNOW_BRICKS_ITEM) return TILE_SNOW_BRICKS;    // ab 1.72
    if (t == SNOWBALL) return TILE_SNOWBALL;
    if (t == WOOD_DOOR && ((dmg >= 1 && dmg < WOOD_TYPES) || doorMatNew(dmg))) return doorIconTile(dmg);  // ab 1.94 auch Glas und Kunststoff  // ab 1.71 Türen je Holzart (ab 1.90 auch Rostholz)
    if (t == BALLOON && isRaftDmg(dmg)) return raftIconTile(raftWood(dmg));  // ab 1.74 Floß je Holzart (ab 1.90 auch Rostholz)
    if (t == XITEM && dmg == XI_CRUSHER) return TILE_CRUSH_FRONT;  // ab 1.76 Zerkleinerer
    if (t == XITEM && dmg >= XI_SEED0 && dmg < XI_SEED0 + VEG_KINDS) return TILE_VEG0 + int(dmg - XI_SEED0) * 5 + 1;  // ab 1.78 Samen
    if (t == XITEM && dmg >= XI_VEG0 && dmg < XI_VEG0 + VEG_KINDS) return TILE_VEG0 + int(dmg - XI_VEG0) * 5;        // Gemüse
    if (t == XITEM && dmg == XI_SOUP) return TILE_SOUP;
    if (t == XITEM && dmg == XI_CAN) return TILE_CAN;  // ab 1.80
    if (t == XITEM && dmg == XI_BASALT) return TILE_BASALT;  // ab 1.81
    if (t == XITEM && dmg == XI_BASALT_BRICKS) return TILE_BASALT_BRICKS;
    if (t == XITEM && dmg == XI_SUD_BUCKET) return TILE_SUD_BUCKET;
    if (t == XITEM && dmg == XI_CRYSTAL) return TILE_SULFUR_CRYSTAL;
    if (t == XITEM && dmg == XI_SALT) return TILE_MARBLE;
    if (t == XITEM && dmg == XI_SULFUR_BLOCK) return TILE_SULFUR_BLOCK;  // ab 1.82
    if (t == XITEM && dmg == XI_SULFUR_BRICKS) return TILE_SULFUR_BRICKS;
    if (t == XITEM && dmg == XI_SULFUR_TORCH) return TILE_SULFUR_TORCH_ICON;
    if (t == XITEM && dmg == XI_SNOW_BLOCK) return TILE_SNOW;  // ab 1.84
    if (t == XITEM && dmg == XI_IRON_BARS) return TILE_BARS;  // ab 1.87 Metallgitter
    if (t == XITEM && dmg == XI_SULFUR_CORE) return TILE_SULFUR_CORE;  // ab 1.87 Schwefelkern
    if (t == XITEM && dmg == XI_SULFUR_NECKLACE) return TILE_SULFUR_NECKLACE;  // ab 1.89 Schwefelkette
    if (t == XITEM && dmg == XI_RUST_GRASS_SEED) return TILE_RUST_GRASS_SEED;  // ab 1.90
    if (t == XITEM && dmg == XI_WHALE_FAT) return TILE_WHALE_FAT;
    if (t == XITEM && dmg == XI_RUST_GRASS) return TILE_RUST_GRASS_SIDE;
    if (t == XITEM && dmg == XI_SILVER_KEY) return TILE_SILVER_KEY;  // ab 2.09
    if (t == XITEM && dmg >= XI_RHODO && dmg <= XI_RHODO_BRICK_SLAB) return dmg == XI_RHODO || (isRhodoShapeX(dmg) && rhodoShapeMat(dmg) == RHODO_B) ? TILE_RHODO : TILE_RHODO_BRICKS;  // ab 2.33
    if (t == XITEM && isGlassShapeX(dmg)) return TILE_GSHAPE_ICON0 + (isGlassSlabX(dmg) ? 15 : 0) + glassShapeColor(dmg) + 1;  // ab 1.93
    if (t == SULFUR_WAND) return TILE_SULFUR_WAND;
    if (t == XITEM) return TILE_XI0 + std::max(0, std::min(int(XI_MUSHROOM) - 1, int(dmg) - 1));  // ab 1.75 Höhlenfunde
    if (isBucket(t)) return TILE_ITEM0 + 144 + (t == EMPTY_BUCKET ? 0 : t == WATER_BUCKET ? 1 : t == LAVA_BUCKET ? 2 : 3);  // 144-147 Eimer
    if (isVoltariteTool(t)) return TILE_ITEM0 + (t == VOLTARITE_PICK ? 140 : t == VOLTARITE_AXE ? 141 : t == VOLTARITE_SHOVEL ? 142 : 143);  // 140-143 Voltaritwerkzeuge
    if (isExtraItem(t)) return TILE_ITEM0 + (t == BOLT_NECKLACE ? 129 : 125 + (t - FIRE_WAND));  // ab 1.67: 125-127 Stäbe, 128 Leuchtstab, 129 Blitzkette
    if (t >= ITEM3_FIRST) return TILE_ITEM0 + ITEM_ICONS_1 + (ITEM2_LAST - ITEM2_FIRST + 1) + (t - ITEM3_FIRST);  // 105 Ektoplasma
    return TILE_ITEM0 + (t >= ITEM2_FIRST ? ITEM_ICONS_1 + (t - ITEM2_FIRST) : (t - ITEM_BASE));
}

// Anzeigename (Großbuchstaben, Umlaute als AE/OE/UE: die Pixelschrift kennt nur A-Z, 0-9 und : - . ? ! +)
inline const char* itemName(uint8_t t) {
    if (!isItem(t) && isLadder(t)) t = LADDER;
    if (!isItem(t) && isWallTorch(t)) t = TORCH;
    if (!isItem(t)) if (const reg::BlockDef* d = reg::def(t)) if (!d->name.empty()) return d->name.c_str();  // ab 1.55 aus blocks.json
    switch (t) {
        case GRASS: return "GRASBLOCK";          case DIRT: return "ERDE";              case STONE: return "STEIN";
        case SAND: return "SAND";                case WOOD: return "HOLZSTAMM";         case LEAVES: return "LAUB";
        case COAL_ORE: return "KOHLEERZ";        case IRON_ORE: return "EISENERZ";      case GOLD_ORE: return "GOLDERZ";
        case DIAMOND_ORE: return "DIAMANTERZ";   case SNOW: return "SCHNEE-ERDE";            case PLANKS: return "BRETTER";
        case RECYCLER: return "RECYCLER";
        case GOLD_LOG: return "GOLDHOLZSTAMM"; case GOLD_LEAVES: return "GOLDBLAETTER"; case GOLD_PLANKS: return "GOLDBRETTER";  // ab 1.60
        case GOLD_SAPLING: return "GOLD-SETZLING"; case GOLD_STAIRS: return "GOLDHOLZTREPPE"; case GOLD_PLANK_SLAB: return "GOLDHOLZSTUFE";
        case YELLOW_GRASS: return "GELBES GRAS";
        case FENCE: return "ZAUN";               case FENCE_GATE: return "ZAUNTOR";     case GLASS_PANE: return "GLASSCHEIBE";  // ab 1.59
        case COBBLE: return "BRUCHSTEIN";        case CRAFTING_TABLE: return "WERKBANK"; case FURNACE: return "OFEN";
        case SANDSTONE: return "SANDSTEIN";      case PALM_LOG: return "PALMENSTAMM";  case PALM_LEAVES: return "PALMBLAETTER";
        case PALM_PLANKS: return "PALMENBRETTER"; case PALM_STAIRS: return "PALMENHOLZTREPPE"; case PALM_SAPLING: return "PALMEN-SETZLING";
        case SPRUCE_LOG: return "NADELHOLZSTAMM"; case SPRUCE_LEAVES: return "NADELHOLZBLAETTER"; case SPRUCE_PLANKS: return "NADELHOLZBRETTER";
        case SPRUCE_STAIRS: return "NADELHOLZTREPPE"; case SPRUCE_SAPLING: return "NADELHOLZ-SETZLING";
        case AZURE_LOG: return "AZURHOLZSTAMM"; case AZURE_LEAVES: return "AZURBLAETTER"; case AZURE_PLANKS: return "AZURBRETTER";
        case AZURE_STAIRS: return "AZURHOLZTREPPE"; case AZURE_SAPLING: return "AZUR-SETZLING";
        case RUBY_GRASS: return "RUBINGRAS"; case AZURE_GRASS: return "AZURGRAS";
        case PLANK_SLAB: return "HOLZSTUFE";
        case RUBY_PLANK_SLAB: return "RUBINHOLZSTUFE";
        case PALM_PLANK_SLAB: return "PALMENHOLZSTUFE";
        case SPRUCE_PLANK_SLAB: return "NADELHOLZSTUFE";
        case AZURE_PLANK_SLAB: return "AZURHOLZSTUFE";
        case STONE_SLAB: return "STEINSTUFE";
        case COBBLE_SLAB: return "BRUCHSTEINSTUFE";
        case SANDSTONE_SLAB: return "SANDSTEINSTUFE";
        case SERPENTINITE_SLAB: return "SERPENTINITSTUFE";
        case GNEISS_SLAB: return "GNEISSTUFE";
        case FLUORITE_SLAB: return "FLUORITSTUFE";
        case RHYOLITE_SLAB: return "RHYOLITHSTUFE";
        case LIMONITE_SLAB: return "LIMONITSTUFE";
        case MARBLE_SLAB: return "SALZSTUFE";
        case BLUESCHIST_SLAB: return "BLAUSCHIEFERSTUFE";
        case SERP_BRICK_SLAB: return "SERPENTINITZIEGELSTUFE";
        case GNEISS_BRICK_SLAB: return "GNEISZIEGELSTUFE";
        case FLUORITE_BRICK_SLAB: return "FLUORITZIEGELSTUFE";
        case RHYOLITE_BRICK_SLAB: return "RHYOLITHZIEGELSTUFE";
        case LIMONITE_BRICK_SLAB: return "LIMONITZIEGELSTUFE";
        case MARBLE_BRICK_SLAB: return "SALZZIEGELSTUFE";
        case BLUESCHIST_BRICK_SLAB: return "BLAUSCHIEFERZIEGELSTUFE";
        case AZURITE_ORE: return "AZURITERZ"; case AZURITE: return "AZURIT";
        case AZURITE_PICK: return "AZURIT-SPITZHACKE"; case AZURITE_AXE: return "AZURIT-AXT"; case AZURITE_SHOVEL: return "AZURIT-SCHAUFEL";
        case AZURITE_SWORD: return "AZURIT-SCHWERT"; case AZURITE_HELMET: return "AZURITHELM"; case AZURITE_CHESTPLATE: return "AZURITBRUSTPANZER";
        case AZURITE_LEGGINGS: return "AZURITHOSE"; case AZURITE_BOOTS: return "AZURITSTIEFEL";
        case GRASS_SEED: return "GRASSAMEN"; case RUBY_GRASS_SEED: return "RUBINGRASSAMEN"; case AZURE_GRASS_SEED: return "AZURGRASSAMEN"; case YELLOW_GRASS_SEED: return "GELBE GRASSAMEN";
        case SHADOW_PICK: return "SCHATTEN-SPITZHACKE"; case SHADOW_AXE: return "SCHATTEN-AXT"; case SHADOW_SHOVEL: return "SCHATTEN-SCHAUFEL";
        case SHADOW_SWORD: return "SCHATTENSCHWERT";
        case SERPENTINITE: return "SERPENTINIT";  case GNEISS: return "GNEIS";
        case SERP_BRICKS: return "SERPENTINITZIEGEL"; case GNEISS_BRICKS: return "GNEISZIEGEL";
        case SERP_STAIRS: return "SERPENTINITZIEGELTREPPE"; case GNEISS_STAIRS: return "GNEISZIEGELTREPPE";
        case FLUORITE: return "FLUORIT"; case FLUORITE_BRICKS: return "FLUORITZIEGEL"; case FLUORITE_STAIRS: return "FLUORITZIEGELTREPPE";
        case RHYOLITE: return "RHYOLITH"; case RHYOLITE_BRICKS: return "RHYOLITHZIEGEL"; case RHYOLITE_STAIRS: return "RHYOLITHZIEGELTREPPE";
        case LIMONITE: return "LIMONIT"; case LIMONITE_BRICKS: return "LIMONITZIEGEL"; case LIMONITE_STAIRS: return "LIMONITZIEGELTREPPE";
        case MARBLE: return "SALZ"; case MARBLE_BRICKS: return "SALZZIEGEL"; case MARBLE_STAIRS: return "SALZZIEGELTREPPE";  /* ab 1.82 Salz statt weißem Marmor */
        case BLUESCHIST: return "BLAUSCHIEFER"; case BLUESCHIST_BRICKS: return "BLAUSCHIEFERZIEGEL"; case BLUESCHIST_STAIRS: return "BLAUSCHIEFERZIEGELTREPPE";          case GLASS: return "GLAS";
        case CHEST: return "TRUHE";              case TORCH: return "FACKEL";          case PHANTOM_TORCH: return "PHANTOMFACKEL"; case PHANTOM_CHEST: return "PHANTOMTRUHE"; case ECTOPLASM: return "EKTOPLASMA"; case FEATHER: return "FEDER"; case FEATHER_NECKLACE: return "FEDERKETTE"; case SLINGSHOT: return "STEINSCHLEUDER"; case PEBBLE: return "KLEINER STEIN"; case CLOTH: return "STOFF"; case WILD_GRASS_SEED: return "WILDGRASSAMEN"; case JELLY_GOO: return "QUALLENGELEE"; case XITEM: return "LEUCHTPILZ";
        case STONE_BRICKS_ITEM: return "STEINZIEGEL";  // ab 1.70 (vor der Baumwolle: gleiche ID)
        case SNOW_BRICKS_ITEM: return "SCHNEEZIEGEL";  // ab 1.72 (IDs der oberen Baumwollhälfte und des Sprosses)
        case SNOWBALL: return "SCHNEEBALL";
        case POLYMERIZER_ITEM: return "POLYMERISATOR";  // ab 1.73 (ID von Wasser, das nie im Inventar liegt)
        case FURNITURE: return "MOEBEL"; case EMPTY_BUCKET: return "EIMER"; case WATER_BUCKET: return "WASSEREIMER"; case LAVA_BUCKET: return "LAVAEIMER"; case OIL_BUCKET: return "ERDOELEIMER";  // ab 1.69
        case VOLTARITE: return "VOLTARIT"; case FIRE_CORE: return "FEUERKERN"; case FROST_CORE: return "FROSTKERN"; case BOLT_CORE: return "BLITZKERN";
        case VOLTARITE_HELMET: return "VOLTARITHELM"; case VOLTARITE_CHESTPLATE: return "VOLTARITBRUSTPANZER"; case VOLTARITE_LEGGINGS: return "VOLTARITHOSE"; case VOLTARITE_BOOTS: return "VOLTARITSTIEFEL";
        case VOLTARITE_PICK: return "VOLTARIT-SPITZHACKE"; case VOLTARITE_AXE: return "VOLTARIT-AXT"; case VOLTARITE_SHOVEL: return "VOLTARIT-SCHAUFEL";
        case FIRE_WAND: return "FEUERSTAB"; case FROST_WAND: return "FROSTSTAB"; case BOLT_WAND: return "BLITZSTAB"; case GLOWSTICK: return "LEUCHTSTAB"; case BOLT_NECKLACE: return "BLITZKETTE"; case JELLY_BLOCK: return "GELEEBLOCK"; case WILD_GRASS: return "WILDGRAS"; case BALLOON: return "HEISSLUFTBALLON"; case 232: return "";  /* bis 1.88 Asche */           case GRAVEL: return "KIES";
        case SULFUR_WAND: return "SCHWEFELSTAB";  /* ab 1.87 (ID des Grundgesteins, das nie im Inventar liegt) */     case SAPLING: return "SETZLING";
        case RUST_SAPLING: return "ROST-SETZLING";  // ab 1.89 (ID des früheren Obsidianit-Erzes; das Feueropal-Erz liegt nur in der Welt)
        case PLANK_STAIRS: return "HOLZTREPPE";  case STONE_STAIRS: return "STEINTREPPE"; case COBBLE_STAIRS: return "BRUCHSTEINTREPPE";
        case LADDER: return "LEITER";            case RUST_LOG: return "ROSTHOLZSTAMM";          case RUST_PLANKS: return "ROSTHOLZBRETTER";  // ab 1.89 (ab 1.90 Rostholzbretter)
        case GLASIT_ORE: return "GLASIT-ERZ";    case FROSTIUM_ORE: return "FROSTIUM-ERZ";
        case RUBY_WOOD: return "RUBINHOLZSTAMM";  case RUBY_LEAVES: return "RUBINLAUB";  case RUBY_PLANKS: return "RUBINBRETTER";
        case RUBY_ORE: return "RUBINERZ";        case RUBY_SAPLING: return "RUBIN-SETZLING";
        case CHITIN: return "CHITIN";            case CHITIN_BANDAGE: return "CHITINVERBAND";
        case LEATHER: return "LEDER";            case YARN: return "GARN";
        case COTTON_SEED: return "BAUMWOLLSAMEN"; case BACKPACK: return "RUCKSACK";
        case FISHING_ROD: return "ANGEL";        case AMBER: return "BERNSTEIN";
        case FISH: return "FISCH";               case COOKED_FISH: return "GEBRATENER FISCH";
        case AMBER_NECKLACE: return "BERNSTEINKETTE";
        case GOLD_CROSS: return "GOLDENES KREUZ";        case CROSS_NECKLACE: return "KREUZKETTE";
        case RUBY_STAIRS: return "RUBINHOLZTREPPE";
        // (220-222 tragen ab 1.70/1.72 Steinziegel, Schneeziegel und Schneeball; die Baumwolle heißt über blocks.json bzw. COTTON_LOWER)
        case RUBY: return "RUBIN";               case RUBY_SWORD: return "RUBIN-SCHWERT";
        case RUBY_PICK: return "RUBIN-SPITZHACKE"; case RUBY_AXE: return "RUBIN-AXT"; case RUBY_SHOVEL: return "RUBIN-SCHAUFEL";
        case RUBY_HELMET: return "RUBINHELM";    case RUBY_CHESTPLATE: return "RUBINBRUSTPANZER";
        case RUBY_LEGGINGS: return "RUBINHOSE";  case RUBY_BOOTS: return "RUBINSTIEFEL";
        case STICK: return "STOCK";              case COAL: return "KOHLE";             case IRON_INGOT: return "EISENBARREN";
        case GOLD_INGOT: return "GOLDBARREN";    case DIAMOND: return "DIAMANT";        case FIRE_OPAL: return "FEUEROPAL";
        case GLASIT: return "GLASIT";            case FROSTIUM: return "FROSTIUM-KRISTALL";
        case WOOD_SWORD: return "HOLZSCHWERT";          case STONE_SWORD: return "STEINSCHWERT";    case IRON_SWORD: return "EISENSCHWERT";
        case DIAMOND_SWORD: return "DIAMANTSCHWERT";
        case ANVIL: return "AMBOSS";                    case RESPAWN_CORE: return "RESPAWNKERN";
        case WOOD_DOOR: return "HOLZTUER";              case VOLTARITE_SWORD: return "VOLTARIT-SCHWERT";
        case MEAT: return "FLEISCH";                    case COOKED_MEAT: return "GEBRATENES FLEISCH";
        case POISON_BOTTLE: return "GIFTFLASCHE";
        case SHADOW_HELMET: return "SCHATTENHELM";      case SHADOW_CHESTPLATE: return "SCHATTENBRUSTPANZER";
        case SHADOW_LEGGINGS: return "SCHATTENHOSE";    case SHADOW_BOOTS: return "SCHATTENSTIEFEL";
        case FIRE_OPAL_SWORD: return "FEUEROPAL-SCHWERT"; case GLASIT_SWORD: return "GLASIT-SCHWERT"; case FROSTIUM_SWORD: return "FROSTIUM-SCHWERT";
        case WOOD_PICK: return "HOLZSPITZHACKE";        case WOOD_AXE: return "HOLZAXT";        case WOOD_SHOVEL: return "HOLZSCHAUFEL";
        case STONE_PICK: return "STEINSPITZHACKE";      case STONE_AXE: return "STEINAXT";      case STONE_SHOVEL: return "STEINSCHAUFEL";
        case IRON_PICK: return "EISENSPITZHACKE";       case IRON_AXE: return "EISENAXT";       case IRON_SHOVEL: return "EISENSCHAUFEL";
        case DIAMOND_PICK: return "DIAMANTSPITZHACKE";  case DIAMOND_AXE: return "DIAMANTAXT";  case DIAMOND_SHOVEL: return "DIAMANTSCHAUFEL";
        case FIRE_OPAL_PICK: return "FEUEROPAL-SPITZHACKE"; case FIRE_OPAL_AXE: return "FEUEROPAL-AXT"; case FIRE_OPAL_SHOVEL: return "FEUEROPAL-SCHAUFEL";
        case GLASIT_PICK: return "GLASIT-SPITZHACKE";   case GLASIT_AXE: return "GLASIT-AXT";   case GLASIT_SHOVEL: return "GLASIT-SCHAUFEL";
        case FROSTIUM_PICK: return "FROSTIUM-SPITZHACKE"; case FROSTIUM_AXE: return "FROSTIUM-AXT"; case FROSTIUM_SHOVEL: return "FROSTIUM-SCHAUFEL";
        case IRON_HELMET: return "EISENHELM";           case IRON_CHESTPLATE: return "EISENBRUSTPANZER";
        case IRON_LEGGINGS: return "EISENHOSE";         case IRON_BOOTS: return "EISENSTIEFEL";
        case DIAMOND_HELMET: return "DIAMANTHELM";      case DIAMOND_CHESTPLATE: return "DIAMANTBRUSTPANZER";
        case DIAMOND_LEGGINGS: return "DIAMANTHOSE";    case DIAMOND_BOOTS: return "DIAMANTSTIEFEL";
        case FIRE_OPAL_HELMET: return "FEUEROPAL-HELM";     case FIRE_OPAL_CHESTPLATE: return "FEUEROPAL-BRUSTPANZER";
        case FIRE_OPAL_LEGGINGS: return "FEUEROPAL-HOSE";   case FIRE_OPAL_BOOTS: return "FEUEROPAL-STIEFEL";
        case GLASIT_HELMET: return "GLASIT-HELM";       case GLASIT_CHESTPLATE: return "GLASIT-BRUSTPANZER";
        case GLASIT_LEGGINGS: return "GLASIT-HOSE";     case GLASIT_BOOTS: return "GLASIT-STIEFEL";
        case FROSTIUM_HELMET: return "FROSTIUM-HELM";   case FROSTIUM_CHESTPLATE: return "FROSTIUM-BRUSTPANZER";
        case FROSTIUM_LEGGINGS: return "FROSTIUM-HOSE"; case FROSTIUM_BOOTS: return "FROSTIUM-STIEFEL";
        default: return "?";
    }
}

enum ToolClass { TC_NONE = -1, TC_PICK = 0, TC_AXE = 1, TC_SHOVEL = 2 };
constexpr int SHADOW_TOOL_DUR = 3903;  // ab 1.85: Schattenwerkzeuge und -schwert ein Viertel haltbarer als Edelsteine (3122)
struct ToolInfo { int cls, tier, maxDur; float speed; };  // tier: 0 Holz, 1 Stein, 2 Eisen, 3 Diamant, 4 Feueropal
inline bool toolInfo(uint8_t t, ToolInfo& out) {
    static const int dur[5] = {59, 131, 250, 1561, 3122};          // Feueropal hält doppelt so lange wie Diamant
    static const float spd[5] = {2.f, 4.f, 6.f, 8.f, 8.f};         // baut ab 1.37 genauso schnell ab wie Diamant
    if (t >= FIRE_OPAL_PICK && t <= FIRE_OPAL_SHOVEL) { out = {t - FIRE_OPAL_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= GLASIT_PICK && t <= GLASIT_SHOVEL) { out = {t - GLASIT_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= FROSTIUM_PICK && t <= FROSTIUM_SHOVEL) { out = {t - FROSTIUM_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= RUBY_PICK && t <= RUBY_SHOVEL) { out = {t - RUBY_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= AZURITE_PICK && t <= AZURITE_SHOVEL) { out = {t - AZURITE_PICK, 4, dur[4], spd[4]}; return true; }  // ab 1.52 wie Rubin
    if (t >= SHADOW_PICK && t <= SHADOW_SHOVEL) { out = {t - SHADOW_PICK, 4, SHADOW_TOOL_DUR, spd[4]}; return true; }  // ab 1.85 abnutzbar, ein Viertel haltbarer
    if (t == VOLTARITE_PICK || t == VOLTARITE_AXE || t == VOLTARITE_SHOVEL) {  // ab 1.67 wie Azurit
        out = {t == VOLTARITE_PICK ? 0 : t == VOLTARITE_AXE ? 1 : 2, 4, dur[4], spd[4]};
        return true;
    }  // ab 1.52: wie die Sonderwerkzeuge, aber unzerstörbar
    if (t < WOOD_PICK || t > DIAMOND_SHOVEL) return false;
    int idx = t - WOOD_PICK, tier = idx % 4;
    out = {idx / 4, tier, dur[tier], spd[tier]};
    return true;
}

// ---------- Rüstung ----------
// slot: 0 Helm, 1 Brustpanzer, 2 Hose, 3 Stiefel. Rüstungspunkte: Eisen 15, Diamant 20, Feueropal 24.
// ab 1.67: Name eines Stapels (Treppen mit zweitem Material heißen anders)
// ab 1.68: Voltariterz als Stapel. Die Block-ID des Erzes (149) ist im Inventar gebratener Fisch, deshalb ist es dort
// Azuriterz mit Zustand 1 (wie das zweite Treppenmaterial). Gesetzt wird daraus wieder VOLTARITE_ORE.
inline bool isVoltOreStack(const Stack& s) { return s.type == AZURITE_ORE && s.dmg == 1; }
inline const char* furnName(int kind, int wood) {
    static const char* N[FURN_KINDS][WOOD_TYPES] = {
        {"HOLZSTUHL", "RUBINHOLZSTUHL", "PALMENHOLZSTUHL", "NADELHOLZSTUHL", "AZURHOLZSTUHL", "GOLDHOLZSTUHL", "ROSTHOLZSTUHL"},
        {"HOLZTISCH", "RUBINHOLZTISCH", "PALMENHOLZTISCH", "NADELHOLZTISCH", "AZURHOLZTISCH", "GOLDHOLZTISCH", "ROSTHOLZTISCH"},
        {"HOLZKOMMODE", "RUBINHOLZKOMMODE", "PALMENHOLZKOMMODE", "NADELHOLZKOMMODE", "AZURHOLZKOMMODE", "GOLDHOLZKOMMODE", "ROSTHOLZKOMMODE"},
        {"HOLZHOCKER", "RUBINHOLZHOCKER", "PALMENHOLZHOCKER", "NADELHOLZHOCKER", "AZURHOLZHOCKER", "GOLDHOLZHOCKER", "ROSTHOLZHOCKER"},
        {"HOLZBANK", "RUBINHOLZBANK", "PALMENHOLZBANK", "NADELHOLZBANK", "AZURHOLZBANK", "GOLDHOLZBANK", "ROSTHOLZBANK"},
        {"HOLZCOUCH", "RUBINHOLZCOUCH", "PALMENHOLZCOUCH", "NADELHOLZCOUCH", "AZURHOLZCOUCH", "GOLDHOLZCOUCH", "ROSTHOLZCOUCH"}};
    if (kind >= FK_SAWTABLE || kind < 0) return "SAEGETISCH";
    return N[kind][wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
// ab 1.71 Holztüren in allen Holzarten: im Inventar dmg = Holzart, in der Welt steht sie im Blockzustand beider Hälften
// ab 1.94 dazu Glas (16), Buntglas (17..30) und Kunststoff (31..44), siehe DOOR_MAT_* in Atlas.h
inline const char* doorName(int wood) {
    static const char* N[WOOD_TYPES] = {"HOLZTUER", "RUBINHOLZTUER", "PALMENHOLZTUER", "NADELHOLZTUER", "AZURHOLZTUER", "GOLDHOLZTUER", "ROSTHOLZTUER"};
    static const char* const G[15] = {"GLASTUER", "WEISSE GLASTUER", "SCHWARZE GLASTUER", "ROTE GLASTUER", "GELBE GLASTUER", "GRUENE GLASTUER", "BLAUE GLASTUER", "TUERKISE GLASTUER", "PINKE GLASTUER", "HELLBLAUE GLASTUER", "HELLGRUENE GLASTUER", "MINTFARBENE GLASTUER", "ORANGE GLASTUER", "VIOLETTE GLASTUER", "MAGENTAFARBENE GLASTUER"};
    static const char* const P[14] = {"KUNSTSTOFFTUER WEISS", "KUNSTSTOFFTUER SCHWARZ", "KUNSTSTOFFTUER ROT", "KUNSTSTOFFTUER GELB", "KUNSTSTOFFTUER GRUEN", "KUNSTSTOFFTUER BLAU", "KUNSTSTOFFTUER TUERKIS", "KUNSTSTOFFTUER PINK", "KUNSTSTOFFTUER HELLBLAU", "KUNSTSTOFFTUER HELLGRUEN", "KUNSTSTOFFTUER MINT", "KUNSTSTOFFTUER ORANGE", "KUNSTSTOFFTUER VIOLETT", "KUNSTSTOFFTUER MAGENTA"};
    if (doorMatGlass(wood)) return G[wood - DOOR_MAT_GLASS];
    if (doorMatPlastic(wood)) return P[wood - DOOR_MAT_PLASTIC0];
    return N[wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
inline int doorWoodOf(int meta) { return (meta >= 0 && meta < WOOD_TYPES) || doorMatNew(meta) ? meta : 0; }
inline bool isRaftStack(const Stack& s) { return !s.empty() && s.type == BALLOON && isRaftDmg(s.dmg); }
inline const char* raftName(int wood) {
    static const char* N[WOOD_TYPES] = {"FLOSS", "RUBINHOLZFLOSS", "PALMENHOLZFLOSS", "NADELHOLZFLOSS", "AZURHOLZFLOSS", "GOLDHOLZFLOSS", "ROSTHOLZFLOSS"};
    return N[wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
static_assert(WOOD_DOOR - ITEM_BASE == 61, "Türsymbol (TILE_DOOR_ICON_OAK)");
inline const char* accName(uint16_t k) {  // ab 1.95
    static const char* N[ACC_END] = {"ACCESSOIRE", "DORNENREIF", "KRAFTFAUST", "MANAQUARZ-RING", "SCHATTENMANTEL", "ACCESSOIRE",
                                     "HERZSCHLAG-ANHAENGER", "KIEMENMUSCHEL", "STURZFEDER", "WURZELSCHILD", "ACCESSOIRE", "ZORNSTEIN",
                                     "GEZEITENPERLE", "FUNKENFEUERSTEIN", "GIFTZAHN-AMULETT", "SCHLEIERMOND"};
    return N[k < ACC_END ? k : 0];
}
inline const char* stackName(const Stack& s) {
    if (s.type == ACCESSORY) return accName(s.dmg);  // ab 1.95
    if (isVoltOreStack(s)) return "VOLTARITERZ";
    if (s.type == PLASTIC) return plasticnames::NAME[plasticNameRow(plasticForm(s.dmg))][plasticColor(s.dmg)];  // ab 1.73
    if (s.type == XITEM) {  // ab 1.75
        static const char* N[XI_END] = {"LEUCHTPILZ", "LEUCHTPILZ", "SPINNENHERZ", "SPINNENKETTE", "VIOLETTE GRASSAMEN", "LEUCHTPILZ", "ZERKLEINERER",  // ab 1.76
                                        "BROKKOLISAMEN", "BOHNENSAMEN", "BLUMENKOHLSAMEN", "KAROTTENSAMEN", "TOMATENSAMEN",            // ab 1.78
                                        "BROKKOLI", "BOHNEN", "BLUMENKOHL", "KAROTTE", "TOMATE", "GEMUESESUPPE", "GIESSKANNE",
                                        "BASALT", "BASALTZIEGEL", "SCHWEFELSUDEIMER", "SCHWEFELKRISTALL", "SALZ",  // ab 1.81
                                        "SCHWEFELBLOCK", "SCHWEFELZIEGEL", "SCHWEFELFACKEL",  // ab 1.82
                                        "SCHNEEBLOCK",  // ab 1.84
                                        "METALLGITTER", "SCHWEFELKERN",  // ab 1.87
                                        "SCHWEFELKETTE",  // ab 1.89
                                        "ROSTGRASSAMEN", "WALFETT", "ROSTGRASBLOCK"};  // ab 1.90
        if (isGlassShapeX(s.dmg)) {  // ab 1.93
            static const char* const GS[2][15] = {
                {"GLASTREPPE", "WEISSE GLASTREPPE", "SCHWARZE GLASTREPPE", "ROTE GLASTREPPE", "GELBE GLASTREPPE", "GRUENE GLASTREPPE", "BLAUE GLASTREPPE", "TUERKISE GLASTREPPE", "PINKE GLASTREPPE", "HELLBLAUE GLASTREPPE", "HELLGRUENE GLASTREPPE", "MINTFARBENE GLASTREPPE", "ORANGE GLASTREPPE", "VIOLETTE GLASTREPPE", "MAGENTAFARBENE GLASTREPPE"},
                {"GLASSTUFE", "WEISSE GLASSTUFE", "SCHWARZE GLASSTUFE", "ROTE GLASSTUFE", "GELBE GLASSTUFE", "GRUENE GLASSTUFE", "BLAUE GLASSTUFE", "TUERKISE GLASSTUFE", "PINKE GLASSTUFE", "HELLBLAUE GLASSTUFE", "HELLGRUENE GLASSTUFE", "MINTFARBENE GLASSTUFE", "ORANGE GLASSTUFE", "VIOLETTE GLASSTUFE", "MAGENTAFARBENE GLASSTUFE"}};
            return GS[isGlassSlabX(s.dmg) ? 1 : 0][glassShapeColor(s.dmg) + 1];
        }
        if (s.dmg == XI_SILVER_KEY) return "SILBERSCHLUESSEL";  // ab 2.09
        if (s.dmg >= XI_RHODO && s.dmg <= XI_RHODO_BRICK_SLAB) {  // ab 2.33
            static const char* const RN[6] = {"RHODOCHROSIT", "RHODOCHROSITZIEGEL", "RHODOCHROSITTREPPE", "RHODOCHROSITZIEGELTREPPE", "RHODOCHROSITSTUFE", "RHODOCHROSITZIEGELSTUFE"};
            return RN[s.dmg - XI_RHODO];
        }
        return N[s.dmg < XI_RUST_GRASS + 1 ? s.dmg : 0];
    }
    if (s.type == FURNITURE && furnDmgIsPlastic(s.dmg)) return plasticnames::NAME[4 + std::min(5, furnDmgKind(s.dmg))][furnDmgColor(s.dmg)];
    if (s.type == FURNITURE) return furnName(furnDmgKind(s.dmg), furnDmgWood(s.dmg));  // ab 1.69
    if (s.type == WOOD_DOOR) return doorName(s.dmg);  // ab 1.71
    if (s.type == BALLOON && isRaftDmg(s.dmg)) return raftName(raftWood(s.dmg));  // ab 1.74
    if (isStairItem(s.type) && s.dmg == 1) {
        switch (s.type) {
            case SERP_STAIRS: return "SERPENTINITTREPPE"; case GNEISS_STAIRS: return "GNEISTREPPE"; case FLUORITE_STAIRS: return "FLUORITTREPPE";
            case RHYOLITE_STAIRS: return "RHYOLITHTREPPE"; case LIMONITE_STAIRS: return "LIMONITTREPPE"; case MARBLE_STAIRS: return "SALZTREPPE";
            case BLUESCHIST_STAIRS: return "BLAUSCHIEFERTREPPE"; case STONE_STAIRS: return "SANDSTEINTREPPE";
            case COBBLE_STAIRS: return "STEINZIEGELTREPPE";  // ab 1.70
            case PLANK_STAIRS: return "SCHNEEZIEGELTREPPE";  // ab 1.72
            case PALM_STAIRS: return "BASALTTREPPE";         // ab 1.81
            case RUBY_STAIRS: return "ROSTHOLZTREPPE";       // ab 1.89
            case SPRUCE_STAIRS: return "BASALTZIEGELTREPPE";
            case AZURE_STAIRS: return "SCHWEFELZIEGELTREPPE";  // ab 1.82
            default: break;
        }
    }
    if (s.type == COBBLE_SLAB && s.dmg == 1) return "STEINZIEGELSTUFE";  // ab 1.70
    if (s.type == STONE_SLAB && s.dmg == 1) return "SCHNEEZIEGELSTUFE";  // ab 1.72
    if (s.type == RUBY_PLANK_SLAB && s.dmg == 1) return "BASALTSTUFE";        // ab 1.81
    if (s.type == PALM_PLANK_SLAB && s.dmg == 1) return "BASALTZIEGELSTUFE";
    if (s.type == AZURE_PLANK_SLAB && s.dmg == 1) return "SCHWEFELZIEGELSTUFE";  // ab 1.82
    if (s.type == PLANK_SLAB && s.dmg == 1) return "SCHNEESTUFE";  // ab 1.84
    if (s.type == SPRUCE_PLANK_SLAB && s.dmg == 1) return "ROSTHOLZSTUFE";  // ab 1.89
    return itemName(s.type);
}
// Material, das ein Stapel als Block zeigt (Symbol, Hand): Formblöcke nach ihrem Material
inline uint8_t stackShapeMat(const Stack& s) {
    if (s.type == PLASTIC && plasticForm(s.dmg) == PF_LAMP) return PLAMP_B;  // ab 1.74
    if (s.type == PLASTIC && plasticForm(s.dmg) != PF_GRANULATE) return PLASTIC_B;  // ab 1.73
    if (s.type == XITEM && isGlassShapeX(s.dmg)) return glassShapeColor(s.dmg) < 0 ? uint8_t(GLASS) : uint8_t(DGLASS_B);  // ab 1.93
    if (s.type == XITEM && isRhodoShapeX(s.dmg)) return rhodoShapeMat(s.dmg);  // ab 2.33
    if (isShapedItem(s.type) && s.dmg == 1 && shapeAltMat(s.type) != AIR) return shapeAltMat(s.type);  // ab 1.70 auch Stufen
    if (s.type == STONE_BRICKS_ITEM) return STONE_BRICKS_B;
    if (s.type == SNOW_BRICKS_ITEM) return SNOW_BRICKS_B;  // ab 1.72
    return isShapedItem(s.type) ? shapeMat(s.type) : s.type;
}
struct ArmorInfo { int slot, tier, points, maxDur; };  // tier: 0 Eisen, 1 Diamant, 2 Feueropal, 3 Glasit, 4 Frostium, 5 Schatten, 6 Rubin, 7 Azurit, 8 Voltarit (ab 1.67)
constexpr int ARMOR_RUBY = 6, ARMOR_AZURITE = 7, ARMOR_VOLTARITE = 8;
inline bool armorInfo(uint8_t t, ArmorInfo& out) {
    static const int pts[9][4] = {{2, 6, 5, 2}, {3, 8, 6, 3}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}};
    static const int dur[9][4] = {{165, 240, 225, 195}, {363, 528, 495, 429}, {545, 792, 743, 644}, {545, 792, 743, 644}, {545, 792, 743, 644},
                                  {681, 990, 929, 805}, {545, 792, 743, 644}, {545, 792, 743, 644}, {545, 792, 743, 644}};  // Voltarit wie die anderen Edelsteine  // Schatten: ab 1.85 wieder abnutzbar, ein Viertel haltbarer als die Edelsteine; Azurit wie Rubin
    int tier, slot;
    if (t >= IRON_HELMET && t <= GLASIT_BOOTS) { tier = (t - IRON_HELMET) / 4; slot = (t - IRON_HELMET) % 4; }
    else if (t >= FROSTIUM_HELMET && t <= FROSTIUM_BOOTS) { tier = 4; slot = t - FROSTIUM_HELMET; }
    else if (t >= SHADOW_HELMET && t <= SHADOW_BOOTS) { tier = 5; slot = t - SHADOW_HELMET; }
    else if (t >= RUBY_HELMET && t <= RUBY_BOOTS) { tier = ARMOR_RUBY; slot = t - RUBY_HELMET; }
    else if (t >= AZURITE_HELMET && t <= AZURITE_BOOTS) { tier = ARMOR_AZURITE; slot = t - AZURITE_HELMET; }
    else if (t >= VOLTARITE_HELMET && t <= VOLTARITE_BOOTS) { tier = ARMOR_VOLTARITE; slot = t - VOLTARITE_HELMET; }
    else return false;
    out = {slot, tier, pts[tier][slot], dur[tier][slot]};
    return true;
}
// Amboss: ein Rüstungsteil kann die Eigenschaften anderer Materialien tragen (Feueropal, Glasit, Frostium, Rubin).
// Sie stehen in den oberen 4 Bits von Stack::dmg (Bit 12 Feueropal, 13 Glasit, 14 Frostium, 15 Rubin), die Abnutzung in den unteren 12 Bits.
constexpr uint16_t ARMOR_DMG_MASK = 0x07FF;       // ab 1.85 Abnutzung in 11 Bits (höchstens 1188 nötig)
constexpr uint16_t ARMOR_UNBREAKABLE = 0x0800;    // ab 1.85 Bit 11: Belohnung des Basaltkönigs, das Teil nutzt sich nie mehr ab
inline int armorExtra(uint16_t dmg) { return dmg >> 12; }
inline int armorWear(uint16_t dmg) { return dmg & ARMOR_DMG_MASK; }
inline bool armorUnbreakable(const Stack& s) { ArmorInfo ai; return !s.empty() && armorInfo(s.type, ai) && (s.dmg & ARMOR_UNBREAKABLE) != 0; }
// nur Materialien mit Sonderwirkung; Azurit (ab 1.52) hat Bit 16, das nur der Amboss braucht (in Stack::dmg ist dafür kein Platz)
inline int tierBit(int tier) { return tier >= 2 && tier <= 4 ? 1 << (tier - 2) : (tier == ARMOR_RUBY ? 8 : (tier == ARMOR_AZURITE ? 16 : (tier == ARMOR_VOLTARITE ? 64 : 0))); }  // 64 ab 1.67 (nur Amboss)
// Anteil des Schadens, den die Rüstung abfängt: 3,5 % je Punkt, höchstens 85 %
// (volle Eisenrüstung 52,5 %, Diamant 70 %, Feueropal 84 %)
inline float armorReduction(int points) { return std::min(0.85f, points * 0.035f); }
// Volle Rüstung eines Materials (alle 4 Teile)? material = tier aus ArmorInfo
inline bool fullArmorSet(const Stack armor[4], int material) {
    for (int i = 0; i < 4; ++i) {
        ArmorInfo ai;
        if (armor[i].empty() || !armorInfo(armor[i].type, ai)) return false;
        if (ai.tier == material) continue;
        if (ai.tier == 5 && ((material >= 2 && material <= 4) || material == ARMOR_RUBY || material == ARMOR_AZURITE || material == ARMOR_VOLTARITE)) continue;  // ab 1.67 auch Voltarit  // Schattenrüstung zählt als Feueropal, Glasit, Frostium, Rubin und (ab 1.52) Azurit
        if (!(armorExtra(armor[i].dmg) & tierBit(material))) return false;  // (Teile aus 1.24 mit übertragener Wirkung)
    }
    return true;
}
// Haltbarkeit (Werkzeuge und Rüstung); 0 = nicht abnutzbar
// Schwerter: Schaden je Treffer (in Lebenspunkten, 2 = ein Herz) und Haltbarkeit;
// Feueropal, Glasit und Frostium eine Stufe über Diamant. Es gibt noch keine Gegner, die Werte sind für später.
inline bool isSword(uint8_t t) { return (t >= WOOD_SWORD && t <= FROSTIUM_SWORD && t != GOLD_SWORD_REMOVED) || t == RUBY_SWORD || t == AZURITE_SWORD || t == SHADOW_SWORD || t == VOLTARITE_SWORD; }
struct SwordInfo { int maxDur; float damage; };
inline bool swordInfo(uint8_t t, SwordInfo& out) {
    if (!isSword(t)) return false;
    if (t == SHADOW_SWORD) { out = {SHADOW_TOOL_DUR, 10.f}; return true; }  // ab 1.85 abnutzbar, ein Viertel haltbarer
    if (t == RUBY_SWORD || t == AZURITE_SWORD || t == VOLTARITE_SWORD) { out = {3122, 10.f}; return true; }  // wie Feueropal, Glasit, Frostium
    // ab 1.37: Feueropal, Glasit, Frostium und Rubin machen genauso viel Schaden wie Diamant (halten aber doppelt so lange)
    // ab 1.54 neu: Holz 1 Herz, Stein 2, Eisen 3, alle anderen 5 Herzen (2 Lebenspunkte = 1 Herz)
    static const SwordInfo S[8] = {{59, 2.f}, {131, 4.f}, {250, 6.f}, {32, 4.f}, {1561, 10.f}, {3122, 10.f}, {3122, 10.f}, {3122, 10.f}};
    out = S[t - WOOD_SWORD];
    return true;
}
// ab 1.71: Werkzeuge, Schwerter und Rüstung ab Diamant (Diamant, Edelsteine, Schatten) entstehen nur noch am Amboss;
// an der Werkbank gibt es davon nur noch Holz, Stein und Eisen
inline bool anvilItem(uint8_t t) {
    ToolInfo ti; ArmorInfo ai;
    if (toolInfo(t, ti)) return ti.tier >= 3;
    if (isSword(t)) return t != WOOD_SWORD && t != STONE_SWORD && t != IRON_SWORD;
    if (armorInfo(t, ai)) return ai.tier != 0;  // 0 = Eisen
    return false;
}
// Schattenteile (Rüstung, Werkzeuge, Schwert): zerlegt der Recycler nicht. Bis 1.84 waren sie unzerstörbar, ab 1.85 nutzen sie
// sich ab (ein Viertel langsamer als die Edelsteine)
inline bool isShadowGear(uint8_t t) { return (t >= SHADOW_HELMET && t <= SHADOW_BOOTS) || (t >= SHADOW_PICK && t <= SHADOW_SWORD); }
constexpr int FISHING_ROD_USES = 64;  // so oft kann man mit einer Angel etwas fangen
inline int maxDurability(uint8_t t) {
    if (t == FISHING_ROD) return FISHING_ROD_USES;
    if (t == SULFUR_WAND) return SULFUR_WAND_USES;  // ab 1.87 Zauberstäbe nutzen sich ab
    if (isWand(t)) return WAND_USES;
    ToolInfo ti; ArmorInfo ai; SwordInfo si;
    if (toolInfo(t, ti)) return ti.maxDur;
    if (swordInfo(t, si)) return si.maxDur;
    if (armorInfo(t, ai)) return ai.maxDur;
    return 0;
}
inline bool isNecklace(uint8_t t) { return t == AMBER_NECKLACE || t == CROSS_NECKLACE || t == FEATHER_NECKLACE || t == BOLT_NECKLACE; }
// ab 1.95: alles, was in die Accessoire-Plätze passt, mit Wirkung (deutsch und englisch). Diese Liste ist die einzige Quelle:
// Platzprüfung, Wirkungszeile unter dem Namen und die Handbuchseite ACCESSOIRES lesen alle hier.
struct AccDef { Stack st; const char* de; const char* en; };
inline const std::vector<AccDef>& accessoryDefs() {
    static const std::vector<AccDef> D = {
        {Stack{AMBER_NECKLACE, 1, 0}, "Du laeufst 20 Prozent schneller.", "You walk 20 percent faster."},
        {Stack{CROSS_NECKLACE, 1, 0}, "Du kannst auf Wasser laufen.", "You can walk on water."},
        {Stack{FEATHER_NECKLACE, 1, 0}, "Du nimmst keinen Fallschaden.", "You take no fall damage."},
        {Stack{BOLT_NECKLACE, 1, 0}, "Doppelsprung: In der Luft noch einmal springen.", "Double jump: jump once more in the air."},
        {Stack{XITEM, 1, XI_SPIDER_NECKLACE}, "Du kletterst jede Wand hoch wie an einer Leiter.", "You climb any wall like a ladder."},
        {Stack{XITEM, 1, XI_SULFUR_NECKLACE}, "Der Schwefelsud schadet dir nicht.", "Sulfur brew does not harm you."},
        {Stack{ACCESSORY, 1, ACC_THORNS}, "Wer dich im Nahkampf trifft, bekommt 25 Prozent des Schadens zurueck.", "Whoever hits you in melee takes 25 percent of the damage back."},
        {Stack{ACCESSORY, 1, ACC_FIST}, "Deine Schlaege stossen Gegner weiter weg, und du schlaegst 10 Prozent schneller zu.", "Your hits knock enemies further back, and you strike 10 percent faster."},
        {Stack{ACCESSORY, 1, ACC_MANA}, "Dein Mana laedt sich 50 Prozent schneller auf.", "Your mana recharges 50 percent faster."},
        {Stack{ACCESSORY, 1, ACC_SHADOW}, "Gegner bemerken dich erst, wenn du viel naeher bist.", "Enemies only notice you when you are much closer."},
        {Stack{ACCESSORY, 1, ACC_HEART}, "Nach einem Treffer bist du doppelt so lange unverwundbar.", "After a hit you stay invulnerable twice as long."},
        {Stack{ACCESSORY, 1, ACC_GILLS}, "Du kannst viermal so lange unter Wasser atmen.", "You can breathe underwater four times as long."},
        {Stack{ACCESSORY, 1, ACC_FEATHERFALL}, "Du nimmst nur halb so viel Fallschaden.", "You take only half as much fall damage."},
        {Stack{ACCESSORY, 1, ACC_ROOT}, "Wurzeln halten dich am Boden: Kein Treffer stoesst dich zurueck.", "Roots hold you to the ground: no hit knocks you back."},
        {Stack{ACCESSORY, 1, ACC_RAGE}, "Je weniger Leben du hast, desto mehr Schaden machst du, bis zu 30 Prozent mehr.", "The less health you have, the more damage you deal, up to 30 percent more."},
        {Stack{ACCESSORY, 1, ACC_TIDE}, "Du schwimmst doppelt so schnell.", "You swim twice as fast."},
        {Stack{ACCESSORY, 1, ACC_SPARK}, "Jeder Nahkampftreffer setzt Gegner in Brand.", "Every melee hit sets enemies on fire."},
        {Stack{ACCESSORY, 1, ACC_VENOM}, "Nahkampftreffer vergiften Gegner 4 Sekunden lang.", "Melee hits poison enemies for 4 seconds."},
        {Stack{ACCESSORY, 1, ACC_VEIL}, "Du wirst halb durchsichtig, und Gegner bemerken dich erst aus halber Entfernung.", "You turn half transparent, and enemies only notice you from half the distance."},
    };
    return D;
}
inline const AccDef* accDef(const Stack& s) {
    if (s.empty()) return nullptr;
    for (const AccDef& d : accessoryDefs())
        if (d.st.type == s.type && (s.type != XITEM && s.type != ACCESSORY ? true : d.st.dmg == s.dmg)) return &d;
    return nullptr;
}
inline bool isAccessory(const Stack& s) { return accDef(s) != nullptr; }
static_assert(ACC_VEIL == 15, "Symbol des Schleiermonds liegt auf TILE_ACC0 + 14 (Textures206.h)");
inline bool accKindValid(uint16_t k) { return k >= ACC_THORNS && k < ACC_END && k != ACC_LIGHT_REMOVED && k != ACC_GUST_REMOVED; }  // ab 1.96, ab 1.99 ohne Böenkristall
constexpr int STACK_MAX = 128;  // ab 1.61 (vorher 64)
inline int stackMax(uint8_t t, uint16_t d = 0) {  // ab 1.75 mit dmg: die Spinnenkette einzeln
    if (t == XITEM) return d == XI_SPIDER_NECKLACE || d == XI_SULFUR_NECKLACE || d == XI_CAN || d == XI_SUD_BUCKET ? 1 : STACK_MAX;  // ab 1.80 auch die Gießkanne einzeln  // (der Zerkleinerer stapelt wie Öfen)
    return t == EMPTY_BUCKET ? 16 : (maxDurability(t) > 0 || t == BACKPACK || isNecklace(t) || t == ACCESSORY || t == SLINGSHOT || t == BALLOON || isWand(t) || isFullBucket(t)) ? 1 : STACK_MAX;
}  // ab 1.69 Eimer: leer 16, voll einzeln

// Eigenschaften eines Blocks: Härte, bestes Werkzeug, ob zum Einsammeln ein Werkzeug nötig ist (+ Mindeststufe)
struct BlockProps { float hardness; int bestTool; bool needsTool; int minTier; };
inline BlockProps blockProps(uint8_t b) {
    if (isDoor(b)) return {1.5f, TC_AXE, false, 0};
    if (isShaped(b)) b = shapeMat(b);  // Treppen und Stufen verhalten sich wie ihr Material
    if (isCraftTable(b)) b = CRAFTING_TABLE;   // gedrehte Werkbank (ab 1.38)
    if (isChest(b)) b = CHEST;                 // gedrehte Truhe (ab 1.41)
    if (isRecycler(b)) return {3.5f, TC_PICK, true, 0};  // Recycler: wie der Ofen
    if (isFurnB(b)) return {2.0f, TC_AXE, false, 0};  // ab 1.69 Möbel wie Bretter
    if (b == STONE_BRICKS_B) return {2.0f, TC_PICK, true, 0};  // ab 1.70 Steinziegel wie die anderen Ziegel
    if (b == RHODO_B) return {1.5f, TC_PICK, true, 0};         // ab 2.33 wie die anderen Gesteine
    if (b == RHODO_BRICKS_B) return {2.0f, TC_PICK, true, 0};
    if (b == SNOW_BRICKS_B) return {0.9f, TC_PICK, false, 0};  // ab 1.72 Schneeziegel: weich, jedes Werkzeug
    if (b == PLASTIC_B || b == PLAMP_B) return {1.2f, TC_PICK, false, 0};      // ab 1.73 Kunststoff: geht mit allem, mit der Spitzhacke am schnellsten
    // ab 1.75 Höhlenblöcke: violettes Gras wie Gras, Großpilze weich (am besten mit der Axt), Spinnweben gehen mit allem schnell kaputt
    if (b == VIOLET_GRASS_B) return {0.6f, TC_SHOVEL, false, 0};
    if (b == MUSH_STEM_B) return {1.0f, TC_AXE, false, 0};
    if (b == MUSH_CAP_B) return {0.5f, TC_AXE, false, 0};
    if (b == MUSHROOM_B || b == VIOLET_VINE_B) return {0.0f, TC_NONE, false, 0};
    if (b == COBWEB_B) return {0.2f, TC_NONE, false, 0};
    if (b == EGG_SAC_B) return {0.3f, TC_NONE, false, 0};
    if (b == VEG_B) return {0.0f, TC_NONE, false, 0};  // ab 1.78 Gemüse: bricht sofort (die Ernte verteilt das Spiel)
    if (b == POLY_B || b == CRUSHER_B) return {3.5f, TC_PICK, true, 0};
    if (b == BASALT_B || b == BASALT_BRICK_B) return {2.2f, TC_PICK, true, 0};  // ab 1.81 Basalt: etwas härter als Stein
    if (b == SULFUR_CRYSTAL_B) return {0.4f, TC_NONE, false, 0};
    if (b == SULFUR_BLOCK_B || b == SULFUR_BRICK_B) return {1.2f, TC_PICK, true, 0};  // ab 1.82 Schwefel: weicher als Stein
    if (b == SULFUR_TORCH_B) return {0.0f, TC_NONE, false, 0};
    if (b == SNOW_BLOCK_B) return {0.5f, TC_SHOVEL, false, 0};  // ab 1.84 Schneeblock: weich, jedes Werkzeug
    if (b == SULFUR_MIST_B) return {-1.0f, TC_NONE, false, 0};  // das Schwefelloch ist unzerstörbar  // ab 1.73 Polymerisator wie der Ofen, ab 1.76 auch der Zerkleinerer
    if (b == SAWTABLE_B) return {2.5f, TC_AXE, false, 0};  // Sägetisch wie die Werkbank
    if (isFreePane(b)) return {0.3f, TC_NONE, false, 0};  // freie Glasscheiben
    if (const reg::BlockDef* d = reg::def(b)) return {d->hardness, d->tool, d->needsTool, d->minTier};  // ab 1.55 aus blocks.json
    switch (b) {
        case DIRT: case SAND:   return {0.5f, TC_SHOVEL, false, 0};
        case GRASS: case RUBY_GRASS: case AZURE_GRASS: case YELLOW_GRASS: case RUST_GRASS: return {0.6f, TC_SHOVEL, false, 0};
        case SNOW:              return {0.6f, TC_SHOVEL, false, 0};  // ab 1.72 Schnee-Erde wie ein Grasblock
        case WOOD: case PLANKS: case RUBY_WOOD: case RUBY_PLANKS: case PALM_LOG: case PALM_PLANKS: case SPRUCE_LOG: case SPRUCE_PLANKS:
        case AZURE_LOG: case AZURE_PLANKS: case GOLD_LOG: case GOLD_PLANKS: case RUST_LOG: case RUST_PLANKS: return {2.0f, TC_AXE, false, 0};
        case CRAFTING_TABLE: case CHEST: case PHANTOM_CHEST: return {2.5f, TC_AXE, false, 0};
        case ANVIL: return {5.0f, TC_PICK, true, 1};  // mindestens Steinspitzhacke
        case RESPAWN_CORE: return {5.0f, TC_PICK, true, 1};
        case GRAVE: return {1.5f, TC_PICK, false, 0};
        case TORCH: case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W: case PHANTOM_TORCH: return {0.0f, TC_NONE, false, 0};  // bricht sofort
        case GRAVEL:            return {0.6f, TC_SHOVEL, false, 0};
        case BEDROCK:           return {-1.0f, TC_NONE, false, 0};   // unzerstörbar
        case SAPLING: case RUBY_SAPLING: case PALM_SAPLING: case SPRUCE_SAPLING: case AZURE_SAPLING: case GOLD_SAPLING: case RUST_SAPLING: case COTTON_SPROUT: case COTTON_LOWER: case COTTON_UPPER: return {0.0f, TC_NONE, false, 0};    // bricht sofort
        case LADDER: case LADDER_E: case LADDER_S: case LADDER_W: return {0.4f, TC_AXE, false, 0};
        case LEAVES: case RUBY_LEAVES: case PALM_LEAVES: case SPRUCE_LEAVES: case AZURE_LEAVES: case GOLD_LEAVES: case RUST_LEAVES: return {0.2f, TC_NONE, false, 0};
        case GLASS: case DGLASS_B: return {0.3f, TC_NONE, false, 0};  // ab 1.75 auch Buntglas
        case JELLY_BLOCK:       return {0.4f, TC_NONE, false, 0};  // ab 1.63
        case GLASS_PANE:        return {0.3f, TC_NONE, false, 0};  // ab 1.59 (fällt als Scheibe heraus)
        case FENCE: case FENCE_GATE: return {2.0f, TC_AXE, false, 0};
        case STONE: case SERPENTINITE: case GNEISS: case FLUORITE: case RHYOLITE: case LIMONITE: case MARBLE: case BLUESCHIST:
            return {1.5f, TC_PICK, true, 0};  // ab 1.50/1.51 auch die Gesteine
        case SERP_BRICKS: case GNEISS_BRICKS: case FLUORITE_BRICKS: case RHYOLITE_BRICKS: case LIMONITE_BRICKS: case MARBLE_BRICKS: case BLUESCHIST_BRICKS:
            return {2.0f, TC_PICK, true, 0};
        case COBBLE:            return {2.0f, TC_PICK, true, 0};
        case SANDSTONE:         return {0.8f, TC_PICK, true, 0};
        case FURNACE: case FURNACE_LIT: return {3.5f, TC_PICK, true, 0};
        case COAL_ORE:          return {3.0f, TC_PICK, true, 0};
        case IRON_ORE:          return {3.0f, TC_PICK, true, 1};
        case GOLD_ORE: case DIAMOND_ORE: return {3.0f, TC_PICK, true, 2};
        case FIRE_OPAL_ORE:   return {8.0f, TC_PICK, true, 2};  // ab 1.73 wie Diamanterz schon mit der Eisenspitzhacke (vorher Diamant)
        case GLASIT_ORE:        return {8.0f, TC_PICK, true, 2};  // wie Feueropal
        case FROSTIUM_ORE:      return {8.0f, TC_PICK, true, 2};  // wie Feueropal
        case RUBY_ORE:          return {8.0f, TC_PICK, true, 2};  // wie Feueropal
        case AZURITE_ORE:       return {8.0f, TC_PICK, true, 2};  // ab 1.52 wie Rubinerz
        case VOLTARITE_ORE:     return {8.0f, TC_PICK, true, 2};  // ab 1.67 wie die anderen Edelsteine (ab 1.73 Eisenspitzhacke)
        case GLOWSTICK_B:       return {0.0f, TC_NONE, false, 0};  // ab 1.67: geworfener Leuchtstab, bricht sofort
        case WILD_GRASS:        return {0.0f, TC_NONE, false, 0};  // ab 1.62
        default:                return {1.0f, TC_NONE, false, 0};
    }
}

struct BreakResult { float time; bool harvest; };
// Abbauzeit: Härte x 1,5 (x 5, wenn man den Block nicht einsammeln darf) / Werkzeuggeschwindigkeit
inline BreakResult breakResult(uint8_t b, const Stack& held, int meta = 0) {
    BlockProps p = blockProps(isShaped(b) ? shapeMatM(b, meta) : b);  // ab 1.72 mit zweitem Material (Schneeziegeltreppe)
    if (isBarsPane(b, meta)) p = {1.5f, TC_PICK, false, 0};  // ab 1.87 Metallgitter: mit der Spitzhacke am schnellsten, fällt immer heraus
    ToolInfo ti;
    bool hasTool = !held.empty() && toolInfo(held.type, ti);
    bool effective = hasTool && ti.cls == p.bestTool;
    bool harvest = !p.needsTool || (hasTool && ti.cls == p.bestTool && ti.tier >= p.minTier);
    float speed = effective ? ti.speed : 1.f;
    if (p.hardness < 0.f) return {1e9f, false};  // unzerstörbar (Grundgestein)
    float t = p.hardness * (harvest ? 1.5f : 5.f) / speed;
    // ab 1.38: Schaufeln bauen Sand, Kies, Erde und Gras höchstens so schnell ab wie eine Diamantspitzhacke Stein
    if (effective && ti.cls == TC_SHOVEL && (b == SAND || b == GRAVEL || b == DIRT || b == GRASS)) t = std::max(t, 1.5f * 1.5f / 8.f);
    return {t, harvest};
}

inline bool unbreakable(uint8_t b) { return b == BEDROCK || isLiquid(b); }

// Was ein abgebauter Block ergibt (AIR = nichts)
inline uint8_t dropFor(uint8_t b, bool harvest) {
    if (!harvest || isLiquid(b)) return AIR;
    if (isDoor(b) || b == GRAVE) return AIR;
    if (isShaped(b)) return b;  // Treppe/Stufe fällt als sie selbst heraus (die Lage steht im Blockzustand)
    if (b == FURNACE_LIT) return FURNACE;
    if (isCraftTable(b)) return CRAFTING_TABLE;  // ab 1.38 gedreht gesetzt
    if (isChest(b)) return CHEST;
    if (b == STONE_BRICKS_B) return STONE_BRICKS_ITEM;  // ab 1.70
    if (b == SNOW_BRICKS_B) return SNOW_BRICKS_ITEM;    // ab 1.72
    if (b == SNOW) return DIRT;                         // ab 1.72: Erde (den Schneeball legt das Spiel dazu)
    if (b == PLASTIC_B || b == PLAMP_B) return PLASTIC;                 // ab 1.73: Form und Farbe setzt das Spiel als dmg dazu
    if (isCaveBlock175(b)) return b == VIOLET_GRASS_B ? DIRT : AIR;    // ab 1.75: Seide, Pilze und Samen legt das Spiel dazu
    if (b == POLY_B) return POLYMERIZER_ITEM;
    if (b == CRUSHER_B) return XITEM;  // ab 1.76: die Sorte (XI_CRUSHER) setzt das Spiel als dmg dazu
    if (xitemOfBlock(b)) return XITEM;  // ab 1.81 ebenso (Basalt, Ziegel, Kristall; ab 1.82 Schwefelblock, -ziegel, -fackel)
    if (b == SULFUR_MIST_B) return AIR;
    if (b == VEG_B) return AIR;        // ab 1.78: Gemüse und Samen verteilt das Spiel
    if (isFurnB(b) || b == SAWTABLE_B) return FURNITURE;  // ab 1.69: Art und Holz setzt das Spiel als dmg dazu
    if (isFreePane(b)) return GLASS_PANE;  // so viele Scheiben, wie im Block stehen (zählt das Spiel)
    if (isRecycler(b)) return RECYCLER;  // Tür: das Spiel lässt einmal WOOD_DOOR fallen; Grabstein: nur sein Inhalt
    if (const reg::BlockDef* d = reg::def(b)) return d->drop < 0 ? b : uint8_t(d->drop);  // ab 1.55 aus blocks.json
    switch (b) {
        case AIR: case WATER: case LEAVES: case RUBY_LEAVES: case PALM_LEAVES: case SPRUCE_LEAVES: case AZURE_LEAVES: case GOLD_LEAVES: case RUST_LEAVES: case GLASS: case DGLASS_B: return AIR;
        case RUBY_GRASS: case AZURE_GRASS: case YELLOW_GRASS: case RUST_GRASS: return DIRT;
        case COTTON_LOWER: case COTTON_UPPER: return AIR;  // Baumwolle: Garn und Samen verteilt das Spiel selbst
        case COTTON_SPROUT: return COTTON_SEED;
        case GRASS: return DIRT;
        case STONE: return COBBLE;
        case COAL_ORE: return COAL;
        case DIAMOND_ORE: return DIAMOND;
        case FIRE_OPAL_ORE: return FIRE_OPAL;
        case GLASIT_ORE: return GLASIT;
        case FROSTIUM_ORE: return FROSTIUM;
        case RUBY_ORE: return RUBY;
        case AZURITE_ORE: return AZURITE;
        case VOLTARITE_ORE: return VOLTARITE;  // ab 1.67
        case GLOWSTICK_B: return GLOWSTICK;     // ab 1.67: aufheben
        case WILD_GRASS: return AIR;  // ab 1.62: Samen verteilt das Spiel selbst (50 %)
        case LADDER_E: case LADDER_S: case LADDER_W: return LADDER;
        case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W: return TORCH;
        default: return b;
    }
}

// ---------- Rezepte ----------
// ab 1.74 ohne Crafting-Gitter: ein Rezept ist nur noch eine Liste von Zutaten mit Anzahl. Hergestellt wird über die
// Herstellungsliste (Werkbank, Inventar, Amboss); table = nur an der Werkbank bzw. am Amboss, nicht im Inventar.
struct Ing { uint8_t t = AIR; uint8_t n = 1; uint16_t d = 0; };  // d: nur bei Kunststoff (Form und Farbe), sonst 0
struct Recipe {
    std::vector<Ing> ing;
    uint8_t out = AIR, n = 1;
    uint16_t outDmg = 0;  // Holzart, zweites Material, Kunststoff-Form und -Farbe, Möbelart
    int8_t pcolor = -1;   // Kunststoff-Rezept: Farbe (das Buch zeigt fremde Farben nur, wenn man davon etwas hat)
    bool table = false;   // braucht die Werkbank (im Inventar nicht herstellbar)
    int units() const { int u = 0; for (const Ing& i : ing) u += i.n; return u; }
};
// Zutat als Schlüssel (Kunststoff nach Form und Farbe getrennt, alles andere nach dem Typ)
// ab 1.75 auch die Höhlenfunde (XITEM) nach ihrer Sorte
constexpr int ING_KEYS = 256 + 256 + 128;  // ab 2.33 Platz für alle 128 Sorten (vorher 64: die Sorten ab 64 waren nie Zutat)
static_assert(XI_END <= 128, "ingKey kennt höchstens 128 Sorten");
inline bool dmgKeyed(uint8_t t) { return t == PLASTIC || t == XITEM; }
inline int ingKey(uint8_t t, uint16_t dmg) { return t == PLASTIC ? 256 + (dmg & 255) : (t == XITEM ? 512 + (dmg & 127) : t); }
inline uint8_t ingType(int k) { return k >= 512 ? uint8_t(XITEM) : (k >= 256 ? uint8_t(PLASTIC) : uint8_t(k)); }
inline uint16_t ingDmg(int k) { return k >= 512 ? uint16_t(k - 512) : (k >= 256 ? uint16_t(k - 256) : uint16_t(0)); }
inline bool recipeUsesDmg(const Recipe& r) { for (const Ing& i : r.ing) if (dmgKeyed(i.t)) return true; return false; }

// ab 1.74 Mengen der Kunststoffmöbel (nur Granulat der Möbelfarbe, die Couch dazu Stoff)
constexpr int PFURN_GRANULATE[FURN_KINDS] = {6, 8, 12, 4, 8, 8};  // Stuhl, Tisch, Kommode, Hocker, Bank, Couch
constexpr int PFURN_COUCH_CLOTH = 3;
// ab 1.74 Kunststofflampe: 4 Granulat und 1 Fackel -> 1 Lampe (warmes Licht in ihrer Farbe); Phantomlampe ebenso mit einer
// Phantomfackel (kühles, kräftiges Licht in ihrer Farbe); Kunststoffscheiben: 6 Granulat -> 8 Scheiben
constexpr int PLAMP_GRANULATE = 4, PLAMP_OUT = 1;  // ab 1.75 Buntglasscheiben aus Buntglas (4 -> 8) wie aus Glas

inline const std::vector<Recipe>& recipes() {
    static const std::vector<Recipe> R = [] {
        std::vector<Recipe> v;
        // out, Anzahl, Zutaten, nur an der Werkbank, dmg des Ergebnisses, Kunststofffarbe
        auto add = [&](uint8_t out, uint8_t n, std::initializer_list<Ing> ing, bool table = false, uint16_t outDmg = 0, int pcol = -1) {
            Recipe r; r.out = out; r.n = n; r.ing = ing; r.table = table; r.outDmg = outDmg; r.pcolor = int8_t(pcol);
            v.push_back(r);
        };
        const bool T = true;  // Werkbank nötig
        // Stämme -> 4 Bretter (je Holzart)
        add(PLANKS, 4, {{WOOD, 1}}); add(RUBY_PLANKS, 4, {{RUBY_WOOD, 1}}); add(PALM_PLANKS, 4, {{PALM_LOG, 1}});
        add(SPRUCE_PLANKS, 4, {{SPRUCE_LOG, 1}}); add(AZURE_PLANKS, 4, {{AZURE_LOG, 1}}); add(GOLD_PLANKS, 4, {{GOLD_LOG, 1}});
        add(RUST_PLANKS, 4, {{RUST_LOG, 1}});  // ab 1.89 Rostholz
        add(STICK, 4, {{PLANKS, 2}});
        add(CRAFTING_TABLE, 1, {{PLANKS, 4}});
        add(JELLY_BLOCK, 1, {{JELLY_GOO, 9}}, T);                      // Geleeblock aus 9 Quallengelee
        add(RECYCLER, 1, {{IRON_INGOT, 8}, {DIAMOND, 1}}, T);
        add(SANDSTONE, 1, {{SAND, 4}});
        add(FURNACE, 1, {{COBBLE, 8}}, T);
        add(CHEST, 1, {{PLANKS, 8}}, T);
        add(TORCH, 4, {{COAL, 1}, {STICK, 1}});
        add(PHANTOM_TORCH, 4, {{ECTOPLASM, 1}, {STICK, 1}});
        add(PHANTOM_CHEST, 1, {{ECTOPLASM, 8}, {CHEST, 1}}, T);
        // Werkzeuge: Spitzhacke 3 + 2 Stöcke, Axt 3 + 2, Schaufel 1 + 2, Schwert 2 + 1
        auto tools = [&](uint8_t m, uint8_t pick, uint8_t axe, uint8_t shovel) {
            add(pick, 1, {{m, 3}, {STICK, 2}}, T); add(axe, 1, {{m, 3}, {STICK, 2}}, T); add(shovel, 1, {{m, 1}, {STICK, 2}}, T);
        };
        const uint8_t mats[4] = {PLANKS, COBBLE, IRON_INGOT, DIAMOND};
        for (int t = 0; t < 4; ++t) tools(mats[t], uint8_t(WOOD_PICK + t), uint8_t(WOOD_AXE + t), uint8_t(WOOD_SHOVEL + t));
        const uint8_t smats[8] = {PLANKS, COBBLE, IRON_INGOT, AIR, DIAMOND, FIRE_OPAL, GLASIT, FROSTIUM};  // kein Goldschwert
        for (int t = 0; t < 8; ++t)
            if (smats[t] != AIR) add(uint8_t(WOOD_SWORD + t), 1, {{smats[t], 2}, {STICK, 1}}, T);
        add(ANVIL, 1, {{IRON_INGOT, 9}}, T);
        add(RESPAWN_CORE, 1, {{IRON_INGOT, 8}, {DIAMOND, 1}}, T);
        {   // Holztür aus 3 Brettern in jeder Holzart (dmg = Holzart wie bei den Möbeln)
            const uint8_t planks[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};  // ab 1.90 auch Rostholz
            for (int w = WOOD_TYPES - 1; w >= 0; --w) add(WOOD_DOOR, 1, {{planks[w], 3}}, T, uint16_t(w));
            add(WOOD_DOOR, 1, {{GLASS, 3}}, T, uint16_t(DOOR_MAT_GLASS));  // ab 1.94 Glastür (Buntglas- und Kunststofftüren beim Kunststoff)
        }
        // Rüstung: Helm 5, Brustpanzer 8, Hose 7, Stiefel 4
        auto armor = [&](uint8_t m, uint8_t helmet) {
            add(helmet, 1, {{m, 5}}, T); add(uint8_t(helmet + 1), 1, {{m, 8}}, T);
            add(uint8_t(helmet + 2), 1, {{m, 7}}, T); add(uint8_t(helmet + 3), 1, {{m, 4}}, T);
        };
        const uint8_t amats[5] = {IRON_INGOT, DIAMOND, FIRE_OPAL, GLASIT, FROSTIUM};
        for (int t = 0; t < 5; ++t) armor(amats[t], t < 4 ? uint8_t(IRON_HELMET + 4 * t) : uint8_t(FROSTIUM_HELMET));
        // Treppen: 6 Blöcke -> 4 Treppen; Ziegel: 4 Gestein -> 4 Ziegel (ab 1.88, vorher 2); Stufen: 3 Blöcke -> 6 Stufen
        auto stairs = [&](uint8_t m, uint8_t out, uint16_t od = 0) { add(out, 4, {{m, 6}}, T, od); };
        stairs(RUBY_PLANKS, RUBY_STAIRS); stairs(PALM_PLANKS, PALM_STAIRS); stairs(SPRUCE_PLANKS, SPRUCE_STAIRS);
        stairs(AZURE_PLANKS, AZURE_STAIRS); stairs(GOLD_PLANKS, GOLD_STAIRS);
        stairs(RUST_PLANKS, RUBY_STAIRS, 1);              // ab 1.89 Rostholztreppe (zweites Material der Rubinholztreppe)
        add(SPRUCE_PLANK_SLAB, 6, {{RUST_PLANKS, 3}}, T, 1);  // ab 1.89 Rostholzstufe (zweites Material der Nadelholzstufe)
        add(SERP_BRICKS, 4, {{SERPENTINITE, 4}}); add(GNEISS_BRICKS, 4, {{GNEISS, 4}});  // ab 1.88 je 4
        stairs(SERP_BRICKS, SERP_STAIRS); stairs(GNEISS_BRICKS, GNEISS_STAIRS);
        {
            const uint8_t rk[5] = {FLUORITE, RHYOLITE, LIMONITE, MARBLE, BLUESCHIST};
            const uint8_t br[5] = {FLUORITE_BRICKS, RHYOLITE_BRICKS, LIMONITE_BRICKS, MARBLE_BRICKS, BLUESCHIST_BRICKS};
            const uint8_t st[5] = {FLUORITE_STAIRS, RHYOLITE_STAIRS, LIMONITE_STAIRS, MARBLE_STAIRS, BLUESCHIST_STAIRS};
            for (int i = 0; i < 5; ++i) { add(br[i], 4, {{rk[i], 4}}); stairs(br[i], st[i]); }  // ab 1.88 4 Ziegel statt 2
            // Treppen auch aus dem rohen Gestein und aus Sandstein (zweites Material der Ziegel- bzw. Steintreppe)
            for (int i = 0; i < 5; ++i) stairs(rk[i], st[i], 1);
            {   // ab 2.33 Rhodochrosit: dieselben Rezepte wie bei den anderen Gesteinen
                const Ing R3{XITEM, 3, XI_RHODO}, R4{XITEM, 4, XI_RHODO}, R6{XITEM, 6, XI_RHODO}, Q3{XITEM, 3, XI_RHODO_BRICKS}, Q6{XITEM, 6, XI_RHODO_BRICKS};
                add(XITEM, 4, {R4}, false, XI_RHODO_BRICKS);
                add(XITEM, 4, {Q6}, T, XI_RHODO_BRICK_STAIRS); add(XITEM, 4, {R6}, T, XI_RHODO_STAIRS);
                add(XITEM, 6, {R3}, T, XI_RHODO_SLAB); add(XITEM, 6, {Q3}, T, XI_RHODO_BRICK_SLAB);
            }
            stairs(SERPENTINITE, SERP_STAIRS, 1); stairs(GNEISS, GNEISS_STAIRS, 1); stairs(SANDSTONE, STONE_STAIRS, 1);
        }
        {
            int n; const ShapeFam* F = slabFams(n);
            for (int f = 0; f < n; ++f) if (F[f].mat != PLANKS && !isGlassShape(F[f].id)) add(F[f].id, 6, {{F[f].mat, 3}}, T);  // (Glasstufe: XITEM, siehe unten)
            add(PLANK_SLAB, 6, {{PLANKS, 3}}, T);
        }
        stairs(PLANKS, PLANK_STAIRS); stairs(STONE, STONE_STAIRS); stairs(COBBLE, COBBLE_STAIRS);
        add(STONE_BRICKS_ITEM, 4, {{STONE, 4}});                       // Steinziegel; Treppen und Stufen daraus (zweites Material)
        stairs(STONE_BRICKS_ITEM, COBBLE_STAIRS, 1);
        add(COBBLE_SLAB, 6, {{STONE_BRICKS_ITEM, 3}}, T, 1);
        add(XITEM, 1, {{SNOWBALL, 4}}, false, XI_SNOW_BLOCK);          // ab 1.84 Schneeblock (ab 1.85 aus 4 statt 2 Schneebällen); Schneestufe daraus
        add(PLANK_SLAB, 6, {{XITEM, 3, XI_SNOW_BLOCK}}, T, 1);
        add(SNOW_BRICKS_ITEM, 4, {{SNOWBALL, 4}});                     // Schneeziegel: ab 1.88 4 Schneebälle -> 4 (vorher 2); Treppen und Stufen daraus
        stairs(SNOW_BRICKS_ITEM, PLANK_STAIRS, 1);
        add(STONE_SLAB, 6, {{SNOW_BRICKS_ITEM, 3}}, T, 1);
        add(LADDER, 1, {{STICK, 6}}, T);
        add(FENCE, 3, {{STICK, 9}}, T);
        add(FENCE_GATE, 1, {{STICK, 4}, {PLANKS, 2}}, T);
        add(GLASS_PANE, 8, {{GLASS, 4}});
        add(XITEM, 4, {{GLASS, 6}}, T, glassShapeX(true, -1));   // ab 1.93 Glastreppe und Glasstufe (Buntglas siehe beim Kunststoff)
        add(XITEM, 6, {{GLASS, 3}}, T, glassShapeX(false, -1));
        add(XITEM, 8, {{IRON_INGOT, 4}}, false, XI_IRON_BARS);          // ab 1.87 Metallgitter (wie die Glasscheibe gesetzt)
        tools(FIRE_OPAL, FIRE_OPAL_PICK, FIRE_OPAL_AXE, FIRE_OPAL_SHOVEL);
        tools(GLASIT, GLASIT_PICK, GLASIT_AXE, GLASIT_SHOVEL);
        tools(FROSTIUM, FROSTIUM_PICK, FROSTIUM_AXE, FROSTIUM_SHOVEL);
        tools(RUBY, RUBY_PICK, RUBY_AXE, RUBY_SHOVEL); add(RUBY_SWORD, 1, {{RUBY, 2}, {STICK, 1}}, T); armor(RUBY, RUBY_HELMET);
        tools(AZURITE, AZURITE_PICK, AZURITE_AXE, AZURITE_SHOVEL); add(AZURITE_SWORD, 1, {{AZURITE, 2}, {STICK, 1}}, T); armor(AZURITE, AZURITE_HELMET);
        add(CHITIN_BANDAGE, 1, {{CHITIN, 4}});
        add(BACKPACK, 1, {{LEATHER, 8}, {YARN, 1}}, T);
        add(FISHING_ROD, 1, {{STICK, 3}, {YARN, 1}, {IRON_INGOT, 1}}, T);
        add(AMBER_NECKLACE, 1, {{YARN, 1}, {AMBER, 1}});
        add(CROSS_NECKLACE, 1, {{YARN, 1}, {GOLD_CROSS, 1}});
        tools(VOLTARITE, VOLTARITE_PICK, VOLTARITE_AXE, VOLTARITE_SHOVEL); add(VOLTARITE_SWORD, 1, {{VOLTARITE, 2}, {STICK, 1}}, T); armor(VOLTARITE, VOLTARITE_HELMET);
        add(BOLT_CORE, 1, {{VOLTARITE, 9}}, T); add(FIRE_CORE, 1, {{FIRE_OPAL, 9}}, T); add(FROST_CORE, 1, {{FROSTIUM, 9}}, T);
        add(FIRE_WAND, 1, {{FIRE_CORE, 1}, {STICK, 2}}, T); add(FROST_WAND, 1, {{FROST_CORE, 1}, {STICK, 2}}, T); add(BOLT_WAND, 1, {{BOLT_CORE, 1}, {STICK, 2}}, T);
        add(SULFUR_WAND, 1, {{XITEM, 1, XI_SULFUR_CORE}, {STICK, 2}}, T);
        add(XITEM, 1, {{XITEM, 1, XI_SULFUR_CORE}, {YARN, 1}}, false, XI_SULFUR_NECKLACE);  // ab 1.89 Schwefelkette (wie die anderen Ketten ohne Werkbank)  // ab 1.87 Schwefelstab aus dem Schwefelkern des Basaltkönigs
        add(BOLT_NECKLACE, 1, {{YARN, 1}, {BOLT_CORE, 1}});
        add(GLOWSTICK, 16, {{ECTOPLASM, 3}}, T); add(GLOWSTICK, 16, {{JELLY_GOO, 3}}, T);
        add(FEATHER_NECKLACE, 1, {{YARN, 1}, {FEATHER, 3}});
        add(PEBBLE, 9, {{COBBLE, 1}});
        add(CLOTH, 1, {{YARN, 4}});
        add(SLINGSHOT, 1, {{YARN, 2}, {LEATHER, 1}, {STICK, 3}}, T);
        add(BALLOON, 1, {{CLOTH, 5}, {TORCH, 1}, {PLANKS, 3}}, T);
        {   // ab 1.74 Floß: 4 Stämme, 4 Bretter (derselben Holzart wie das Floß), 2 Stöcke und 1 Stoff fürs Segel
            const uint8_t logs[WOOD_TYPES] = {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG};  // ab 1.90 auch Rostholz
            const uint8_t planks[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};
            for (int w = 0; w < WOOD_TYPES; ++w) add(BALLOON, 1, {{logs[w], 4}, {planks[w], 4}, {STICK, 2}, {CLOTH, 1}}, T, raftDmg(w));
        }
        // ab 1.75: die Spinnenkette aus dem Spinnenherz und Garn (ab 1.76 ohne Spinnenseide)
        // ab 1.78 Gemüsesuppe aus allen fünf Gemüsesorten
        add(XITEM, 1, {{XITEM, 1, XI_VEG0}, {XITEM, 1, XI_VEG0 + 1}, {XITEM, 1, XI_VEG0 + 2}, {XITEM, 1, XI_VEG0 + 3}, {XITEM, 1, XI_VEG0 + 4}}, false, XI_SOUP);
        add(XITEM, 1, {{XITEM, 1, XI_HEART}, {YARN, 1}}, false, XI_SPIDER_NECKLACE);
        add(EMPTY_BUCKET, 1, {{IRON_INGOT, 5}}, T);
        add(FURNITURE, 1, {{IRON_INGOT, 3}, {PLANKS, 6}}, T, furnDmg(FK_SAWTABLE, 0));  // Sägetisch (Bretter jeder Holzart, gemischt)
        // Kunststoff: Polymerisator aus 8 Eisenbarren (ab 1.74); Granulat färben (4 weiße + Farbstoff) und mischen (2 + 2);
        // aus 4 Granulat 1 Kunststoffblock (ab 1.74, vorher 2), daraus Stufen und Treppen; Möbel, Lampen und Scheiben aus Granulat
        add(POLYMERIZER_ITEM, 1, {{IRON_INGOT, 8}}, T);
        add(XITEM, 1, {{IRON_INGOT, 6}, {COBBLE, 8}}, T, XI_CRUSHER);  // ab 1.76 Zerkleinerer
        add(XITEM, 1, {{EMPTY_BUCKET, 1}, {IRON_INGOT, 2}}, T, XI_CAN);  // ab 1.80 Gießkanne
        {   // ab 1.81 Basalt: Ziegel, Treppen und Stufen (zweites Material der Palmen- und Nadelholztreppe bzw. Rubin- und Palmenholzstufe)
            const Ing B6{XITEM, 6, XI_BASALT}, B3{XITEM, 3, XI_BASALT}, Z4{XITEM, 4, XI_BASALT}, K6{XITEM, 6, XI_BASALT_BRICKS}, K3{XITEM, 3, XI_BASALT_BRICKS};
            add(XITEM, 4, {Z4}, false, XI_BASALT_BRICKS);
            add(PALM_STAIRS, 4, {B6}, T, 1);
            add(RUBY_PLANK_SLAB, 6, {B3}, T, 1);
            add(SPRUCE_STAIRS, 4, {K6}, T, 1);
            add(PALM_PLANK_SLAB, 6, {K3}, T, 1);
        }
        {   // ab 1.82 Schwefel: 4 Kristalle -> 1 Schwefelblock, 4 Blöcke -> 4 Ziegel; Treppe und Stufe aus den Ziegeln (zweites Material der
            // Azurholztreppe bzw. -stufe); Schwefelfackel aus Stock und Kristall (leuchtet grün)
            add(XITEM, 1, {{XITEM, 4, XI_CRYSTAL}}, false, XI_SULFUR_BLOCK);
            add(XITEM, 4, {{XITEM, 4, XI_SULFUR_BLOCK}}, false, XI_SULFUR_BRICKS);
            add(AZURE_STAIRS, 4, {{XITEM, 6, XI_SULFUR_BRICKS}}, T, 1);
            add(AZURE_PLANK_SLAB, 6, {{XITEM, 3, XI_SULFUR_BRICKS}}, T, 1);
            add(XITEM, 4, {{STICK, 1}, {XITEM, 1, XI_CRYSTAL}}, false, XI_SULFUR_TORCH);
        }
        {
            const uint16_t W = plasticDmg(PF_GRANULATE, 0);
            struct Dye { uint8_t t; int c; };
            const Dye dyes[6] = {{COAL, 1}, {RUBY_GRASS_SEED, 2}, {YELLOW_GRASS_SEED, 3}, {GRASS_SEED, 4}, {AZURE_GRASS_SEED, 5}, {ECTOPLASM, 6}};
            for (const Dye& d : dyes) add(PLASTIC, 4, {{d.t, 1}, {PLASTIC, 4, W}}, T, plasticDmg(PF_GRANULATE, d.c), d.c);
            add(PLASTIC, 4, {{XITEM, 1, XI_RUST_GRASS_SEED}, {PLASTIC, 4, W}}, T, plasticDmg(PF_GRANULATE, 11), 11);  // ab 1.90 Orange aus Rostgrassamen (vorher Rot und Gelb)
            struct Mix { int a, b, c; };
            const Mix mix[6] = {{2, 0, 7}, {5, 0, 8}, {4, 0, 9}, {6, 0, 10}, {2, 5, 12}, {12, 7, 13}};  // Pink, Hellblau, Hellgrün, Mint, Violett, Magenta
            for (const Mix& m : mix)  // ab 1.75 je 1 und 1 ergeben 2 (vorher 2 und 2 = 4)
                add(PLASTIC, 2, {{PLASTIC, 1, plasticDmg(PF_GRANULATE, m.a)}, {PLASTIC, 1, plasticDmg(PF_GRANULATE, m.b)}}, false, plasticDmg(PF_GRANULATE, m.c), m.c);
            for (int c = 0; c < PLASTIC_COLORS; ++c) {
                const uint16_t G = plasticDmg(PF_GRANULATE, c), P = plasticDmg(PF_BLOCK, c);
                add(PLASTIC, 1, {{PLASTIC, 4, G}}, false, P, c);
                add(PLASTIC, 6, {{PLASTIC, 3, P}}, T, plasticDmg(PF_SLAB, c), c);
                add(PLASTIC, 4, {{PLASTIC, 6, P}}, T, plasticDmg(PF_STAIRS, c), c);
                add(PLASTIC, uint8_t(PLAMP_OUT), {{PLASTIC, uint8_t(PLAMP_GRANULATE), G}, {TORCH, 1}}, T, plasticDmg(PF_LAMP, c), c);
                add(PLASTIC, uint8_t(PLAMP_OUT), {{PLASTIC, uint8_t(PLAMP_GRANULATE), G}, {XITEM, 1, XI_SULFUR_TORCH}}, T, plasticDmg(PF_LAMP, c), c);  // ab 1.85 auch mit Schwefelfackel
                // ab 1.75 Buntglas: 1 Glas und 1 Granulat ergeben 1 Buntglas; daraus wie aus Glas 4 -> 8 Buntglasscheiben
                add(PLASTIC, 1, {{GLASS, 1}, {PLASTIC, 1, G}}, false, plasticDmg(PF_GLASS, c), c);
                add(PLASTIC, 8, {{PLASTIC, 4, plasticDmg(PF_GLASS, c)}}, false, plasticDmg(PF_PANE, c), c);
                add(XITEM, 4, {{PLASTIC, 6, plasticDmg(PF_GLASS, c)}}, T, glassShapeX(true, c), c);   // ab 1.93 Buntglastreppe
                add(XITEM, 6, {{PLASTIC, 3, plasticDmg(PF_GLASS, c)}}, T, glassShapeX(false, c), c);  // ab 1.93 Buntglasstufe
                add(WOOD_DOOR, 1, {{PLASTIC, 3, plasticDmg(PF_GLASS, c)}}, T, uint16_t(DOOR_MAT_DGLASS0 + c), c);   // ab 1.94 Buntglastür
                add(WOOD_DOOR, 1, {{PLASTIC, 3, P}}, T, uint16_t(DOOR_MAT_PLASTIC0 + c), c);                        // ab 1.94 Kunststofftür
                for (int k = 0; k < FURN_KINDS; ++k) {
                    if (k == FK_COUCH) add(FURNITURE, 1, {{PLASTIC, uint8_t(PFURN_GRANULATE[k]), G}, {CLOTH, uint8_t(PFURN_COUCH_CLOTH)}}, T, furnDmgPlastic(k, c), c);
                    else add(FURNITURE, 1, {{PLASTIC, uint8_t(PFURN_GRANULATE[k]), G}}, T, furnDmgPlastic(k, c), c);
                }
            }
        }
        {   // Schattenteile am Amboss: je ein Teil derselben Art aus Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit (Rüstung dazu Voltarit)
            const uint8_t helm[7] = {DIAMOND_HELMET, FIRE_OPAL_HELMET, GLASIT_HELMET, FROSTIUM_HELMET, RUBY_HELMET, AZURITE_HELMET, VOLTARITE_HELMET};
            for (int sl = 0; sl < 4; ++sl) {
                Recipe r; r.out = uint8_t(SHADOW_HELMET + sl); r.n = 1; r.table = true;
                for (uint8_t h : helm) r.ing.push_back(Ing{uint8_t(h + sl), 1, 0});
                v.push_back(r);
            }
            const uint8_t pick[6] = {DIAMOND_PICK, FIRE_OPAL_PICK, GLASIT_PICK, FROSTIUM_PICK, RUBY_PICK, AZURITE_PICK};
            for (int k = 0; k < 3; ++k) {
                Recipe r; r.out = uint8_t(SHADOW_PICK + k); r.n = 1; r.table = true;
                for (int m = 0; m < 6; ++m) r.ing.push_back(Ing{m == 0 ? uint8_t(WOOD_PICK + 4 * k + 3) : uint8_t(pick[m] + k), 1, 0});  // Diamant: WOOD_PICK + 4*Art + 3
                v.push_back(r);
            }
            add(SHADOW_SWORD, 1, {{DIAMOND_SWORD, 1}, {FIRE_OPAL_SWORD, 1}, {GLASIT_SWORD, 1}, {FROSTIUM_SWORD, 1}, {RUBY_SWORD, 1}, {AZURITE_SWORD, 1}}, T);
        }
        return v;
    }();
    return R;
}

// ---------- Essen ----------
// Lebenspunkte, die ein Stück wiederherstellt (2 = ein Herz): roh 1 Herz, gebraten 4 Herzen
inline int foodHeal(uint8_t t) {
    switch (t) {
        case MEAT: return 2;
        case COOKED_MEAT: return 8;
        case CHITIN_BANDAGE: return 40;  // Chitinverband: immer alle fehlenden Herzen
        case FISH: return 2;             // Fisch wie Fleisch: roh 1 Herz, gebraten 4
        case COOKED_FISH: return 8;
        default: return 0;
    }
}

// ---------- Gift am Schwert ----------
// Ladungen (0..5) in den Bits 12-14 von Stack::dmg, die Abnutzung in den unteren 12 Bits (wie die Amboss-Bits der Rüstung)
constexpr int POISON_CHARGES = 5;
inline int swordPoison(uint16_t dmg) { return (dmg >> 12) & 7; }
inline int swordWear(uint16_t dmg) { return dmg & 0x0FFF; }
inline uint16_t withPoison(uint16_t dmg, int charges) { return uint16_t((dmg & 0x0FFF) | (std::max(0, std::min(7, charges)) << 12)); }

// ---------- Ofen ----------
inline float fuelTime(uint8_t t);
inline float fuelTime(uint8_t t, uint16_t d) {  // ab 1.90 mit Sorte: Walfett brennt wie Kohle
    if (t == XITEM) return d == XI_WHALE_FAT ? 80.f : 0.f;
    return fuelTime(t);
}
inline float fuelTime(uint8_t t) {  // Sekunden Brenndauer
    switch (t) {
        case COAL: return 80.f;
        case WOOD: case PLANKS: case RUBY_WOOD: case RUBY_PLANKS: case PALM_LOG: case PALM_PLANKS: case SPRUCE_LOG: case SPRUCE_PLANKS: case AZURE_LOG: case AZURE_PLANKS: case GOLD_LOG: case GOLD_PLANKS: case RUST_LOG: case RUST_PLANKS: return 15.f;
        case STICK: return 5.f;
        case OIL_BUCKET: return 1280.5f;  // ab 1.69: 128 Stück (je 10 s, ab 1.74 mit kleiner Reserve gegen Rundung), danach bleibt der leere Eimer liegen
        default: return 0.f;
    }
}
inline uint8_t smeltResult(uint8_t t) {
    switch (t) {
        case IRON_ORE: return IRON_INGOT;
        case GOLD_ORE: return GOLD_INGOT;
        case SAND: return GLASS;
        case COBBLE: return STONE;
        case MEAT: return COOKED_MEAT;
        case FISH: return COOKED_FISH;
        default: return AIR;
    }
}

// ab 1.76 Zerkleinerer: Stein und Bruchstein werden zu Kies, Kies zu Sand (je 10 s, Brennstoff wie im Ofen: 16 Kohle je 128 Stück)
inline uint8_t crushResult(uint8_t t) {
    switch (t) {
        case STONE: case COBBLE: return GRAVEL;
        case GRAVEL: return SAND;
        default: return AIR;
    }
}

struct Furnace {
    Stack in, fuel, out;
    float burn = 0.f, burnMax = 1.f, cook = 0.f;  // Rest der Brenndauer / Gesamt / Fortschritt (10 s je Stück)
    bool idle = false;  // ab 1.74: Erdöl brennt, aber es gibt nichts zu schmelzen (die Flamme ruht, das Erdöl bleibt)
    bool oilFuel() const { return burnMax >= fuelTime(OIL_BUCKET) - 0.5f; }

    void update(float dt, uint8_t (*resultOf)(uint8_t) = smeltResult) {  // ab 1.76 auch der Zerkleinerer (crushResult)
        uint8_t res = in.empty() ? uint8_t(AIR) : resultOf(in.type);
        bool can = res != AIR && (out.empty() || (out.type == res && out.count < stackMax(res)));
        if (burn <= 0.f && can && !fuel.empty() && fuelTime(fuel.type, fuel.dmg) > 0.f) {
            burn = burnMax = fuelTime(fuel.type, fuel.dmg);
            if (fuel.type == OIL_BUCKET) fuel = Stack{EMPTY_BUCKET, 1, 0};  // ab 1.69: der Eimer bleibt leer im Brennstoffplatz
            else if (--fuel.count == 0) fuel = Stack();
        }
        // ab 1.74: Erdöl verbraucht sich nur, während etwas geschmolzen oder gebraten wird: ein Eimer reicht so immer für 128 Stück
        idle = burn > 0.f && !can && oilFuel();
        if (burn > 0.f) {
            if (!idle) burn = std::max(0.f, burn - dt);
            if (can) {
                cook += dt;
                if (cook >= 10.f) {
                    cook -= 10.f;
                    if (--in.count == 0) in = Stack();
                    if (out.empty()) out = Stack{res, 1, 0}; else out.count++;
                }
            } else {
                cook = std::max(0.f, cook - dt * 2.f);
            }
        } else {
            cook = std::max(0.f, cook - dt * 2.f);
        }
    }
};

// ---------- Polymerisator (ab 1.73) ----------
// Ein Erdöleimer (Eingang) und eine Kohle (Brennstoff) ergeben in 20 Sekunden 16 weißes Granulat; der leere Eimer bleibt im Eingang.
// Nutzt dieselben Felder wie der Ofen (in, fuel, out, burn, burnMax, cook).
constexpr float POLY_TIME = 20.f;
constexpr int POLY_OUT = 16;
// ab 2.03 Brennstoff des Polymerisators: Kohle oder Walfett (je Eimer eins)
inline bool polyFuel(const Stack& s) { return !s.empty() && (s.type == COAL || (s.type == XITEM && s.dmg == XI_WHALE_FAT)); }
inline void polymerUpdate(Furnace& f, float dt) {
    const Stack white{PLASTIC, uint8_t(POLY_OUT), plasticDmg(PF_GRANULATE, 0)};
    const bool can = !f.in.empty() && f.in.type == OIL_BUCKET &&
                     (f.out.empty() || (f.out.type == PLASTIC && f.out.dmg == white.dmg && int(f.out.count) + POLY_OUT <= stackMax(PLASTIC)));
    if (f.burn <= 0.f && can && polyFuel(f.fuel)) {  // je Eimer eine Kohle (ab 2.03 oder ein Walfett)
        f.burn = f.burnMax = POLY_TIME;
        if (--f.fuel.count == 0) f.fuel = Stack();
        f.cook = 0.f;
    }
    if (f.burn > 0.f) {
        f.burn = std::max(0.f, f.burn - dt);
        if (can) {
            f.cook += dt;
            if (f.cook >= POLY_TIME - 1e-3f) {
                f.cook = 0.f;
                f.burn = 0.f;
                f.in = Stack{EMPTY_BUCKET, 1, 0};  // der Eimer verschwindet nicht
                if (f.out.empty()) f.out = white; else f.out.count = uint8_t(f.out.count + POLY_OUT);
            }
        } else f.cook = std::max(0.f, f.cook - dt * 2.f);
    } else f.cook = std::max(0.f, f.cook - dt * 2.f);
}

// ---------- Recycler (ab 1.38) ----------
// Zerlegt hergestellte Gegenstände wieder in ihre Zutaten (umgekehrtes Rezept). Ergibt ein Rezept n Stück, braucht es n Stück.
// Abgenutzte Werkzeuge, Schwerter, Rüstung und Angeln geben nur den Anteil zurück, der noch übrig ist (ab 1.56 gerundet).
struct RecycleOut { uint8_t need = 0; std::vector<Stack> parts; };
inline int stackWear(const Stack& st) {
    ArmorInfo ai;
    if (armorInfo(st.type, ai)) return armorWear(st.dmg);
    if (isSword(st.type)) return swordWear(st.dmg);
    return st.dmg;
}
inline bool recycleInfo(const Stack& st, RecycleOut& out) {
    if (st.empty()) return false;
    for (const Recipe& r : recipes()) {
        if (r.out != st.type) continue;
        if ((st.type == FURNITURE || st.type == WOOD_DOOR || st.type == BALLOON) && st.dmg != r.outDmg) continue;  // ab 1.74 auch Ballon/Floß  // ab 1.69: nur der Sägetisch (Möbel kommen aus dem Sägetisch); ab 1.71 Türen je Holzart
        if (isShadowGear(r.out)) continue;  // ab 1.71: Schattenteile zerlegt der Recycler weiterhin nicht
        if (st.type == PLASTIC && st.dmg != r.outDmg) continue;  // ab 1.73 Kunststoff je Form und Farbe
        if (recipeUsesDmg(r)) continue;                       // ab 1.73: Kunststoff zerlegt der Recycler nicht (Granulat lässt sich nicht trennen)
        out = RecycleOut();
        out.need = r.n;
        int cnt[256] = {0};
        for (const Ing& i : r.ing) cnt[i.t] += i.n;
        const int md = maxDurability(st.type);
        const float keep = md > 0 ? std::max(0.f, 1.f - float(stackWear(st)) / float(md)) : 1.f;
        for (int t = 1; t < 256; ++t) {
            if (!cnt[t]) continue;
            // ab 1.56 gerundet statt abgerundet: fast neue Teile geben alles zurück, halb verbrauchte etwa die Hälfte, kaputte fast nichts
            const int n = md > 0 ? int(std::floor(cnt[t] * keep + 0.5f)) : cnt[t];
            for (int left = n; left > 0;) { const int k = std::min(left, stackMax(uint8_t(t))); out.parts.push_back(Stack{uint8_t(t), uint8_t(k), 0}); left -= k; }
        }
        return true;
    }
    return false;
}
constexpr float RECYCLE_TIME = 10.f;  // so lange wie der Ofen für ein Stück braucht
struct Recycler {
    static constexpr int IN = 8, OUT = 16;
    Stack in[IN], out[OUT], fuel;
    float work = 0.f;   // Fortschritt des aktuellen Gegenstands
    int job = -1;       // Eingangsplatz, der gerade zerlegt wird
    bool paid = false;  // Kohle für den aktuellen Gegenstand schon verbraucht
    // Passen die Teile in die Ausgabe? (nur prüfen bzw. wirklich ablegen)
    bool place(const std::vector<Stack>& parts, bool commit) {
        Stack tmp[OUT];
        for (int i = 0; i < OUT; ++i) tmp[i] = out[i];
        for (const Stack& p : parts) {
            int left = p.count;
            for (int i = 0; i < OUT && left > 0; ++i)
                if (!tmp[i].empty() && tmp[i].type == p.type && maxDurability(p.type) == 0) {
                    const int k = std::min(left, stackMax(p.type) - int(tmp[i].count));
                    if (k > 0) { tmp[i].count = uint8_t(tmp[i].count + k); left -= k; }
                }
            for (int i = 0; i < OUT && left > 0; ++i)
                if (tmp[i].empty()) { const int k = std::min(left, stackMax(p.type)); tmp[i] = Stack{p.type, uint8_t(k), 0}; left -= k; }
            if (left > 0) return false;
        }
        if (commit) for (int i = 0; i < OUT; ++i) out[i] = tmp[i];
        return true;
    }
    bool ready(int i, RecycleOut& ro) {
        return i >= 0 && i < IN && recycleInfo(in[i], ro) && in[i].count >= ro.need && place(ro.parts, false);
    }
    bool busy() const { return job >= 0; }
    void update(float dt) {
        RecycleOut ro;
        if (job >= 0 && !ready(job, ro)) { job = -1; work = 0.f; }  // Gegenstand herausgenommen oder Ausgabe voll: abbrechen (Kohle bleibt bezahlt)
        if (job < 0) {
            for (int i = 0; i < IN && job < 0; ++i) if (ready(i, ro)) job = i;
            if (job < 0) return;
            work = 0.f;
        }
        if (!paid) {  // je Gegenstand eine Kohle
            if (fuel.empty() || fuel.type != COAL) { job = -1; return; }
            if (--fuel.count == 0) fuel = Stack();
            paid = true;
        }
        work += dt;
        if (work >= RECYCLE_TIME) {
            place(ro.parts, true);
            in[job].count = uint8_t(in[job].count - ro.need);
            if (in[job].count == 0) in[job] = Stack();
            job = -1; work = 0.f; paid = false;
        }
    }
};

// Gottmodus "alle Rohstoffe": jeder Block und jedes Item als "Rezept" ohne Zutaten (Blöcke zuerst, dann Items)
inline const std::vector<Recipe>& creativeRecipes() {
    static const std::vector<Recipe> R = [] {
        std::vector<Recipe> v;
        for (int t = 1; t < 256; ++t) {
            if (!validType(uint8_t(t))) continue;  // Grundgestein: isBlockType schließt 23 aus (ab 1.87 der Schwefelstab)
            Recipe r;
            r.out = uint8_t(t);
            r.n = 1;
            if (t == FURNITURE) {  // ab 1.69: alle Möbel in allen Holzarten und der Sägetisch
                for (int k = 0; k < FURN_KINDS; ++k)
                    for (int w = 0; w < WOOD_TYPES; ++w) { r.outDmg = furnDmg(k, w); v.push_back(r); }
                r.outDmg = furnDmg(FK_SAWTABLE, 0); v.push_back(r);
                for (int k = 0; k < FURN_KINDS; ++k)  // ab 1.73 Kunststoffmöbel
                    for (int c = 0; c < PLASTIC_COLORS; ++c) { r.outDmg = furnDmgPlastic(k, c); v.push_back(r); }
                continue;
            }
            if (t == PLASTIC) {  // ab 1.73: Kunststoff in allen Formen und Farben
                for (int f = 0; f < PF_FORMS; ++f) for (int c = 0; c < PLASTIC_COLORS; ++c) { if (f == PF_PHLAMP) continue; r.outDmg = plasticDmg(f, c); v.push_back(r); }
                continue;
            }
            if (t == WOOD_DOOR) {  // ab 1.71: Türen in allen Holzarten
                for (int w = 0; w < WOOD_TYPES; ++w) { r.outDmg = uint16_t(w); v.push_back(r); }
                for (int w = DOOR_MAT_GLASS; w < DOOR_MAT_END; ++w) { r.outDmg = uint16_t(w); v.push_back(r); }  // ab 1.94
                continue;
            }
            if (t == ACCESSORY) {  // ab 1.98: alle Accessoires (vorher nur ein wirkungsloser Platzhalter mit Sorte 0)
                for (int k = ACC_THORNS; k < ACC_END; ++k) if (accKindValid(uint16_t(k))) { r.outDmg = uint16_t(k); v.push_back(r); }
                continue;
            }
            if (t == BALLOON) {  // ab 1.74: dazu die Flöße in allen Holzarten
                v.push_back(r);
                for (int w = 0; w < WOOD_TYPES; ++w) { r.outDmg = raftDmg(w); v.push_back(r); }
                continue;
            }
            v.push_back(r);
            if (isShapedItem(uint8_t(t)) && shapeAltMat(uint8_t(t)) != AIR && shapeAltMat(uint8_t(t)) != PLASTIC_B) { r.outDmg = 1; v.push_back(r); }  // (Kunststoff: eigener Stapel)  // ab 1.67 zweites Material (ab 1.70 auch Stufen)
            if (t == AZURITE_ORE) { r.outDmg = 1; v.push_back(r); }  // ab 1.68: Voltariterz (siehe isVoltOreStack)
        }
        v.erase(std::remove_if(v.begin(), v.end(), [](const Recipe& r) { return r.out == XITEM && r.outDmg == 0; }), v.end());  // ab 1.75 Höhlenfunde: alle Sorten
        for (int k = XI_HEART; k < XI_END; ++k) {
            if (k == XI_SALT) continue;  // ab 1.98: das Bleichsalz aus 1.81 wird beim Laden zum Salzblock (der steht bei den Blöcken)
            if (k == XI_LOCKPICK_REMOVED) continue;  // ab 2.09: den Dietrich gibt es nicht mehr
            Recipe r; r.out = XITEM; r.n = 1; r.outDmg = uint16_t(k); v.push_back(r);
        }
        return v;
    }();
    return R;
}
