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
    OBSIDIANITE = 81,  // Obsidianit (Edelstein aus dem Obsidianit-Erz)
    OBSIDIANITE_PICK = 82, OBSIDIANITE_AXE, OBSIDIANITE_SHOVEL,  // Werkzeuge der 5. Stufe (über Diamant)
    IRON_HELMET = 85, IRON_CHESTPLATE, IRON_LEGGINGS, IRON_BOOTS,              // Rüstung: je Material Helm, Brustpanzer, Hose, Stiefel
    DIAMOND_HELMET = 89, DIAMOND_CHESTPLATE, DIAMOND_LEGGINGS, DIAMOND_BOOTS,
    OBSIDIANITE_HELMET = 93, OBSIDIANITE_CHESTPLATE, OBSIDIANITE_LEGGINGS, OBSIDIANITE_BOOTS,
    GLASIT_HELMET = 97, GLASIT_CHESTPLATE, GLASIT_LEGGINGS, GLASIT_BOOTS,
    GLASIT = 101,                                           // grünes Erz aus dem Glasit-Erz (wird ohne Schmelzen verarbeitet)
    GLASIT_PICK = 102, GLASIT_AXE, GLASIT_SHOVEL,           // so stark wie Obsidianit
    FROSTIUM_HELMET = 105, FROSTIUM_CHESTPLATE, FROSTIUM_LEGGINGS, FROSTIUM_BOOTS,
    FROSTIUM = 109,                                         // Frostium aus dem Frostium-Erz (wird ohne Schmelzen verarbeitet)
    FROSTIUM_PICK = 110, FROSTIUM_AXE, FROSTIUM_SHOVEL,     // so stark wie Obsidianit
    WOOD_SWORD = 113, STONE_SWORD, IRON_SWORD, GOLD_SWORD_REMOVED, DIAMOND_SWORD,   // Schwerter (noch ohne Gegner, für später); 116 war das Goldschwert (entfernt)
    OBSIDIANITE_SWORD, GLASIT_SWORD, FROSTIUM_SWORD,
    SHADOW_HELMET = 121, SHADOW_CHESTPLATE, SHADOW_LEGGINGS, SHADOW_BOOTS,  // Schattenrüstung (nur im Amboss: Obsidianit + Glasit + Frostium)
    WOOD_DOOR = 125,                                         // Holztür (wird als zwei Türblöcke gesetzt)
    MEAT = 126, COOKED_MEAT,                                 // Fleisch (Wildschwein, Pinguin, Magmakrokodil), roh und gebraten
    OLD_PENGUIN_MEAT = 128, OLD_COOKED_PENGUIN = 129,        // nur in 1.29: wird beim Laden zu Fleisch
    POISON_BOTTLE = 130,                                     // Giftflasche vom Skorpion (mit einem Schwert kombinieren)
    RUBY = 131,                                              // Rubin aus dem Rubinerz (wird ohne Schmelzen verarbeitet)
    RUBY_PICK = 132, RUBY_AXE, RUBY_SHOVEL,                  // so stark wie Obsidianit, Glasit und Frostium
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
constexpr uint8_t ECTOPLASM = 231, ASH_ITEM = 232, YELLOW_GRASS_SEED = 233;  // 233 ab 1.60
// ab 1.61: Feder (Goldadler), Federkette, Steinschleuder, kleiner Stein (Munition), Stoff, Heißluftballon
constexpr uint8_t FEATHER = 234, FEATHER_NECKLACE = 235, SLINGSHOT = 236, PEBBLE = 237, CLOTH = 238, BALLOON = 239;
constexpr uint8_t JELLY_GOO = 241;  // ab 1.63: Quallengelee (lässt die Qualle fallen)
constexpr uint8_t WILD_GRASS_SEED = 240;  // ab 1.62: Wildgrassamen (auf jedem Grasblock säen)
constexpr uint8_t CLIMB_CLAWS = 242;  // ab 1.66: Kletterkrallen (in der Hand: Wände hochklettern wie an einer Leiter)
// ab 1.67: Voltarit (Edelstein aus dem Voltariterz), Feuer-, Frost- und Blitzkern, Voltaritrüstung. 247..250 sind gedrehte Truhen,
// die es nur in der Welt gibt (wie die Türzustände 231..246): als Gegenstand frei.
constexpr uint8_t VOLTARITE = 243, FIRE_CORE = 244, FROST_CORE = 245, BOLT_CORE = 246;
constexpr uint8_t VOLTARITE_HELMET = 247, VOLTARITE_CHESTPLATE = 248, VOLTARITE_LEGGINGS = 249, VOLTARITE_BOOTS = 250;
constexpr uint8_t ITEM3_FIRST = 231, ITEM3_LAST = 250;
// ab 1.67 ebenso auf Block-IDs, die nie ins Inventar kommen (Wandfackeln 50..53, Leiter nach Osten 43):
// Feuer-, Frost- und Blitzstab, Leuchtstab, Blitzkette
constexpr uint8_t FIRE_WAND = 50, FROST_WAND = 51, BOLT_WAND = 52, GLOWSTICK = 53, BOLT_NECKLACE = 43;
static_assert(FIRE_WAND == TORCH_N && GLOWSTICK == TORCH_W && BOLT_NECKLACE == LADDER_E, "IDs der neuen Gegenstände");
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
// Wildgrases (255, ebenso). Kunststoff-Stapel: dmg = Form * 16 + Farbe (Form 0 Granulat, 1 Block, 2 Stufe, 3 Treppe).
// Möbel aus Kunststoff sind Möbel-Stapel (FURNITURE) mit dmg = 0x100 + Art * 16 + Farbe.
constexpr uint8_t POLYMERIZER_ITEM = 7, PLASTIC = 255;
static_assert(POLYMERIZER_ITEM == WATER && PLASTIC == WILD_GRASS, "IDs des Kunststoffs");
enum PlasticForm : int { PF_GRANULATE = 0, PF_BLOCK, PF_SLAB, PF_STAIRS, PF_FORMS };
inline uint16_t plasticDmg(int form, int color) { return uint16_t(form * 16 + color); }
inline int plasticForm(uint16_t d) { return std::min(int(PF_FORMS) - 1, int(d >> 4)); }
inline int plasticColor(uint16_t d) { return std::min(PLASTIC_COLORS - 1, int(d & 15)); }
inline bool validPlasticDmg(uint16_t d) { return (d >> 4) < PF_FORMS && (d & 15) < PLASTIC_COLORS; }
inline bool isPlasticStack(uint8_t t) { return t == PLASTIC; }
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
inline bool isExtraItem(uint8_t t) { return (t >= FIRE_WAND && t <= GLOWSTICK) || t == BOLT_NECKLACE || isVoltariteTool(t) || t == FURNITURE || isBucket(t) || t == STONE_BRICKS_ITEM || t == SNOW_BRICKS_ITEM || t == SNOWBALL || t == POLYMERIZER_ITEM || t == PLASTIC; }
inline bool isWand(uint8_t t) { return t >= FIRE_WAND && t <= BOLT_WAND; }
constexpr int ITEM_ICONS_1 = ITEM_END - ITEM_BASE;  // Symbole 0..88 für 64..152, danach die neuen

struct Stack {
    uint8_t type = AIR;
    uint8_t count = 0;
    uint16_t dmg = 0;  // Abnutzung bei Werkzeugen
    bool empty() const { return count == 0 || type == AIR; }
};

inline bool isItem(uint8_t t) {
    return (t >= ITEM_BASE && t < ITEM_END && t != GOLD_SWORD_REMOVED && t != OLD_PENGUIN_MEAT && t != OLD_COOKED_PENGUIN) || (t >= ITEM2_FIRST && t <= ITEM2_LAST) || (t >= ITEM3_FIRST && t <= ITEM3_LAST) || isExtraItem(t);
}
inline bool isBlockType(uint8_t t) {
    return t > AIR && (t < BLOCK_COUNT || t == RUBY_STAIRS || t == RECYCLER || t == PALM_LOG || t == PALM_LEAVES || (t >= EXTRA2_FIRST && t <= 199) || t == AZURE_GRASS || t == AZURITE_ORE || isSlab(t) || (isConnBlock(t) && !isFreePane(t)) || (t >= GOLD_LOG && t <= GOLD_SAPLING) || t == GOLD_STAIRS || t == YELLOW_GRASS) && !isLiquid(t) && (!isLadder(t) || t == LADDER) && !isWallTorch(t) && t != CACTUS && t != GRAVE && t != FURNACE_LIT;
}
inline bool validType(uint8_t t) { return isBlockType(t) || isItem(t); }
inline int itemTile(uint8_t t, uint16_t dmg = 0) {
    if (t == POLYMERIZER_ITEM) return TILE_POLY_FRONT;  // ab 1.73
    if (t == PLASTIC) return plasticForm(dmg) == PF_GRANULATE ? TILE_GRANULATE0 + plasticColor(dmg) : TILE_PLASTIC0 + plasticColor(dmg);
    if (t == FURNITURE && furnDmgIsPlastic(dmg)) return TILE_PFURN_ICON0 + furnDmgKind(dmg) * PLASTIC_COLORS + furnDmgColor(dmg);
    if (t == FURNITURE) return furnDmgKind(dmg) == FK_SAWTABLE ? TILE_SAW_ICON : TILE_FURN_ICON0 + furnDmgKind(dmg) * 6 + furnDmgWood(dmg);  // ab 1.69
    if (t == STONE_BRICKS_ITEM) return TILE_STONE_BRICKS;  // ab 1.70
    if (t == SNOW_BRICKS_ITEM) return TILE_SNOW_BRICKS;    // ab 1.72
    if (t == SNOWBALL) return TILE_SNOWBALL;
    if (t == WOOD_DOOR && dmg >= 1 && dmg < WOOD_TYPES) return TILE_DOOR_ICON0 + dmg - 1;  // ab 1.71 Türen je Holzart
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
        case MARBLE_SLAB: return "MARMORSTUFE";
        case BLUESCHIST_SLAB: return "BLAUSCHIEFERSTUFE";
        case SERP_BRICK_SLAB: return "SERPENTINITZIEGELSTUFE";
        case GNEISS_BRICK_SLAB: return "GNEISZIEGELSTUFE";
        case FLUORITE_BRICK_SLAB: return "FLUORITZIEGELSTUFE";
        case RHYOLITE_BRICK_SLAB: return "RHYOLITHZIEGELSTUFE";
        case LIMONITE_BRICK_SLAB: return "LIMONITZIEGELSTUFE";
        case MARBLE_BRICK_SLAB: return "MARMORZIEGELSTUFE";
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
        case MARBLE: return "WEISSER MARMOR"; case MARBLE_BRICKS: return "MARMORZIEGEL"; case MARBLE_STAIRS: return "MARMORZIEGELTREPPE";
        case BLUESCHIST: return "BLAUSCHIEFER"; case BLUESCHIST_BRICKS: return "BLAUSCHIEFERZIEGEL"; case BLUESCHIST_STAIRS: return "BLAUSCHIEFERZIEGELTREPPE";          case GLASS: return "GLAS";
        case CHEST: return "TRUHE";              case TORCH: return "FACKEL";          case PHANTOM_TORCH: return "PHANTOMFACKEL"; case PHANTOM_CHEST: return "PHANTOMTRUHE"; case ECTOPLASM: return "EKTOPLASMA"; case FEATHER: return "FEDER"; case FEATHER_NECKLACE: return "FEDERKETTE"; case SLINGSHOT: return "STEINSCHLEUDER"; case PEBBLE: return "KLEINER STEIN"; case CLOTH: return "STOFF"; case WILD_GRASS_SEED: return "WILDGRASSAMEN"; case JELLY_GOO: return "QUALLENGELEE"; case CLIMB_CLAWS: return "KLETTERKRALLEN";
        case STONE_BRICKS_ITEM: return "STEINZIEGEL";  // ab 1.70 (vor der Baumwolle: gleiche ID)
        case SNOW_BRICKS_ITEM: return "SCHNEEZIEGEL";  // ab 1.72 (IDs der oberen Baumwollhälfte und des Sprosses)
        case SNOWBALL: return "SCHNEEBALL";
        case POLYMERIZER_ITEM: return "POLYMERISATOR";  // ab 1.73 (ID von Wasser, das nie im Inventar liegt)
        case FURNITURE: return "MOEBEL"; case EMPTY_BUCKET: return "EIMER"; case WATER_BUCKET: return "WASSEREIMER"; case LAVA_BUCKET: return "LAVAEIMER"; case OIL_BUCKET: return "ERDOELEIMER";  // ab 1.69
        case VOLTARITE: return "VOLTARIT"; case FIRE_CORE: return "FEUERKERN"; case FROST_CORE: return "FROSTKERN"; case BOLT_CORE: return "BLITZKERN";
        case VOLTARITE_HELMET: return "VOLTARITHELM"; case VOLTARITE_CHESTPLATE: return "VOLTARITBRUSTPANZER"; case VOLTARITE_LEGGINGS: return "VOLTARITHOSE"; case VOLTARITE_BOOTS: return "VOLTARITSTIEFEL";
        case VOLTARITE_PICK: return "VOLTARIT-SPITZHACKE"; case VOLTARITE_AXE: return "VOLTARIT-AXT"; case VOLTARITE_SHOVEL: return "VOLTARIT-SCHAUFEL";
        case FIRE_WAND: return "FEUERSTAB"; case FROST_WAND: return "FROSTSTAB"; case BOLT_WAND: return "BLITZSTAB"; case GLOWSTICK: return "LEUCHTSTAB"; case BOLT_NECKLACE: return "BLITZKETTE"; case JELLY_BLOCK: return "GELEEBLOCK"; case WILD_GRASS: return "WILDGRAS"; case BALLOON: return "HEISSLUFTBALLON"; case ASH_ITEM: return "ASCHE";           case GRAVEL: return "KIES";
        case BEDROCK: return "GRUNDGESTEIN";     case SAPLING: return "SETZLING";       case OBSIDIANITE_ORE: return "OBSIDIANIT-ERZ";
        case PLANK_STAIRS: return "HOLZTREPPE";  case STONE_STAIRS: return "STEINTREPPE"; case COBBLE_STAIRS: return "BRUCHSTEINTREPPE";
        case LADDER: return "LEITER";            case ASH: return "VERBRANNTE ERDE";              case BURNT_BUSH: return "GLUEHSTRAUCH";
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
        case GOLD_INGOT: return "GOLDBARREN";    case DIAMOND: return "DIAMANT";        case OBSIDIANITE: return "OBSIDIANIT";
        case GLASIT: return "GLASIT";            case FROSTIUM: return "FROSTIUM-KRISTALL";
        case WOOD_SWORD: return "HOLZSCHWERT";          case STONE_SWORD: return "STEINSCHWERT";    case IRON_SWORD: return "EISENSCHWERT";
        case DIAMOND_SWORD: return "DIAMANTSCHWERT";
        case ANVIL: return "AMBOSS";                    case RESPAWN_CORE: return "RESPAWNKERN";
        case WOOD_DOOR: return "HOLZTUER";              case VOLTARITE_SWORD: return "VOLTARIT-SCHWERT";
        case MEAT: return "FLEISCH";                    case COOKED_MEAT: return "GEBRATENES FLEISCH";
        case POISON_BOTTLE: return "GIFTFLASCHE";
        case SHADOW_HELMET: return "SCHATTENHELM";      case SHADOW_CHESTPLATE: return "SCHATTENBRUSTPANZER";
        case SHADOW_LEGGINGS: return "SCHATTENHOSE";    case SHADOW_BOOTS: return "SCHATTENSTIEFEL";
        case OBSIDIANITE_SWORD: return "OBSIDIANIT-SCHWERT"; case GLASIT_SWORD: return "GLASIT-SCHWERT"; case FROSTIUM_SWORD: return "FROSTIUM-SCHWERT";
        case WOOD_PICK: return "HOLZSPITZHACKE";        case WOOD_AXE: return "HOLZAXT";        case WOOD_SHOVEL: return "HOLZSCHAUFEL";
        case STONE_PICK: return "STEINSPITZHACKE";      case STONE_AXE: return "STEINAXT";      case STONE_SHOVEL: return "STEINSCHAUFEL";
        case IRON_PICK: return "EISENSPITZHACKE";       case IRON_AXE: return "EISENAXT";       case IRON_SHOVEL: return "EISENSCHAUFEL";
        case DIAMOND_PICK: return "DIAMANTSPITZHACKE";  case DIAMOND_AXE: return "DIAMANTAXT";  case DIAMOND_SHOVEL: return "DIAMANTSCHAUFEL";
        case OBSIDIANITE_PICK: return "OBSIDIANIT-SPITZHACKE"; case OBSIDIANITE_AXE: return "OBSIDIANIT-AXT"; case OBSIDIANITE_SHOVEL: return "OBSIDIANIT-SCHAUFEL";
        case GLASIT_PICK: return "GLASIT-SPITZHACKE";   case GLASIT_AXE: return "GLASIT-AXT";   case GLASIT_SHOVEL: return "GLASIT-SCHAUFEL";
        case FROSTIUM_PICK: return "FROSTIUM-SPITZHACKE"; case FROSTIUM_AXE: return "FROSTIUM-AXT"; case FROSTIUM_SHOVEL: return "FROSTIUM-SCHAUFEL";
        case IRON_HELMET: return "EISENHELM";           case IRON_CHESTPLATE: return "EISENBRUSTPANZER";
        case IRON_LEGGINGS: return "EISENHOSE";         case IRON_BOOTS: return "EISENSTIEFEL";
        case DIAMOND_HELMET: return "DIAMANTHELM";      case DIAMOND_CHESTPLATE: return "DIAMANTBRUSTPANZER";
        case DIAMOND_LEGGINGS: return "DIAMANTHOSE";    case DIAMOND_BOOTS: return "DIAMANTSTIEFEL";
        case OBSIDIANITE_HELMET: return "OBSIDIANIT-HELM";     case OBSIDIANITE_CHESTPLATE: return "OBSIDIANIT-BRUSTPANZER";
        case OBSIDIANITE_LEGGINGS: return "OBSIDIANIT-HOSE";   case OBSIDIANITE_BOOTS: return "OBSIDIANIT-STIEFEL";
        case GLASIT_HELMET: return "GLASIT-HELM";       case GLASIT_CHESTPLATE: return "GLASIT-BRUSTPANZER";
        case GLASIT_LEGGINGS: return "GLASIT-HOSE";     case GLASIT_BOOTS: return "GLASIT-STIEFEL";
        case FROSTIUM_HELMET: return "FROSTIUM-HELM";   case FROSTIUM_CHESTPLATE: return "FROSTIUM-BRUSTPANZER";
        case FROSTIUM_LEGGINGS: return "FROSTIUM-HOSE"; case FROSTIUM_BOOTS: return "FROSTIUM-STIEFEL";
        default: return "?";
    }
}

enum ToolClass { TC_NONE = -1, TC_PICK = 0, TC_AXE = 1, TC_SHOVEL = 2 };
struct ToolInfo { int cls, tier, maxDur; float speed; };  // tier: 0 Holz, 1 Stein, 2 Eisen, 3 Diamant, 4 Obsidianit
inline bool toolInfo(uint8_t t, ToolInfo& out) {
    static const int dur[5] = {59, 131, 250, 1561, 3122};          // Obsidianit hält doppelt so lange wie Diamant
    static const float spd[5] = {2.f, 4.f, 6.f, 8.f, 8.f};         // baut ab 1.37 genauso schnell ab wie Diamant
    if (t >= OBSIDIANITE_PICK && t <= OBSIDIANITE_SHOVEL) { out = {t - OBSIDIANITE_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= GLASIT_PICK && t <= GLASIT_SHOVEL) { out = {t - GLASIT_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= FROSTIUM_PICK && t <= FROSTIUM_SHOVEL) { out = {t - FROSTIUM_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= RUBY_PICK && t <= RUBY_SHOVEL) { out = {t - RUBY_PICK, 4, dur[4], spd[4]}; return true; }
    if (t >= AZURITE_PICK && t <= AZURITE_SHOVEL) { out = {t - AZURITE_PICK, 4, dur[4], spd[4]}; return true; }  // ab 1.52 wie Rubin
    if (t >= SHADOW_PICK && t <= SHADOW_SHOVEL) { out = {t - SHADOW_PICK, 4, dur[4], spd[4]}; return true; }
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
// slot: 0 Helm, 1 Brustpanzer, 2 Hose, 3 Stiefel. Rüstungspunkte: Eisen 15, Diamant 20, Obsidianit 24.
// ab 1.67: Name eines Stapels (Treppen mit zweitem Material heißen anders)
// ab 1.68: Voltariterz als Stapel. Die Block-ID des Erzes (149) ist im Inventar gebratener Fisch, deshalb ist es dort
// Azuriterz mit Zustand 1 (wie das zweite Treppenmaterial). Gesetzt wird daraus wieder VOLTARITE_ORE.
inline bool isVoltOreStack(const Stack& s) { return s.type == AZURITE_ORE && s.dmg == 1; }
inline const char* furnName(int kind, int wood) {
    static const char* N[FURN_KINDS][WOOD_TYPES] = {
        {"HOLZSTUHL", "RUBINHOLZSTUHL", "PALMENHOLZSTUHL", "NADELHOLZSTUHL", "AZURHOLZSTUHL", "GOLDHOLZSTUHL"},
        {"HOLZTISCH", "RUBINHOLZTISCH", "PALMENHOLZTISCH", "NADELHOLZTISCH", "AZURHOLZTISCH", "GOLDHOLZTISCH"},
        {"HOLZKOMMODE", "RUBINHOLZKOMMODE", "PALMENHOLZKOMMODE", "NADELHOLZKOMMODE", "AZURHOLZKOMMODE", "GOLDHOLZKOMMODE"},
        {"HOLZHOCKER", "RUBINHOLZHOCKER", "PALMENHOLZHOCKER", "NADELHOLZHOCKER", "AZURHOLZHOCKER", "GOLDHOLZHOCKER"},
        {"HOLZBANK", "RUBINHOLZBANK", "PALMENHOLZBANK", "NADELHOLZBANK", "AZURHOLZBANK", "GOLDHOLZBANK"},
        {"HOLZCOUCH", "RUBINHOLZCOUCH", "PALMENHOLZCOUCH", "NADELHOLZCOUCH", "AZURHOLZCOUCH", "GOLDHOLZCOUCH"}};
    if (kind >= FK_SAWTABLE || kind < 0) return "SAEGETISCH";
    return N[kind][wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
// ab 1.71 Holztüren in allen Holzarten: im Inventar dmg = Holzart, in der Welt steht sie im Blockzustand beider Hälften
inline const char* doorName(int wood) {
    static const char* N[WOOD_TYPES] = {"HOLZTUER", "RUBINHOLZTUER", "PALMENHOLZTUER", "NADELHOLZTUER", "AZURHOLZTUER", "GOLDHOLZTUER"};
    return N[wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
inline int doorWoodOf(int meta) { return meta >= 0 && meta < WOOD_TYPES ? meta : 0; }
static_assert(WOOD_DOOR - ITEM_BASE == 61, "Türsymbol (TILE_DOOR_ICON_OAK)");
inline const char* stackName(const Stack& s) {
    if (isVoltOreStack(s)) return "VOLTARITERZ";
    if (s.type == PLASTIC) return plasticnames::NAME[plasticForm(s.dmg)][plasticColor(s.dmg)];  // ab 1.73
    if (s.type == FURNITURE && furnDmgIsPlastic(s.dmg)) return plasticnames::NAME[PF_FORMS + std::min(5, furnDmgKind(s.dmg))][furnDmgColor(s.dmg)];
    if (s.type == FURNITURE) return furnName(furnDmgKind(s.dmg), furnDmgWood(s.dmg));  // ab 1.69
    if (s.type == WOOD_DOOR) return doorName(s.dmg);  // ab 1.71
    if (isStairs(s.type) && s.dmg == 1) {
        switch (s.type) {
            case SERP_STAIRS: return "SERPENTINITTREPPE"; case GNEISS_STAIRS: return "GNEISTREPPE"; case FLUORITE_STAIRS: return "FLUORITTREPPE";
            case RHYOLITE_STAIRS: return "RHYOLITHTREPPE"; case LIMONITE_STAIRS: return "LIMONITTREPPE"; case MARBLE_STAIRS: return "MARMORTREPPE";
            case BLUESCHIST_STAIRS: return "BLAUSCHIEFERTREPPE"; case STONE_STAIRS: return "SANDSTEINTREPPE";
            case COBBLE_STAIRS: return "STEINZIEGELTREPPE";  // ab 1.70
            case PLANK_STAIRS: return "SCHNEEZIEGELTREPPE";  // ab 1.72
            default: break;
        }
    }
    if (s.type == COBBLE_SLAB && s.dmg == 1) return "STEINZIEGELSTUFE";  // ab 1.70
    if (s.type == STONE_SLAB && s.dmg == 1) return "SCHNEEZIEGELSTUFE";  // ab 1.72
    return itemName(s.type);
}
// Material, das ein Stapel als Block zeigt (Symbol, Hand): Formblöcke nach ihrem Material
inline uint8_t stackShapeMat(const Stack& s) {
    if (s.type == PLASTIC && plasticForm(s.dmg) != PF_GRANULATE) return PLASTIC_B;  // ab 1.73
    if (isShaped(s.type) && s.dmg == 1 && shapeAltMat(s.type) != AIR) return shapeAltMat(s.type);  // ab 1.70 auch Stufen
    if (s.type == STONE_BRICKS_ITEM) return STONE_BRICKS_B;
    if (s.type == SNOW_BRICKS_ITEM) return SNOW_BRICKS_B;  // ab 1.72
    return isShaped(s.type) ? shapeMat(s.type) : s.type;
}
struct ArmorInfo { int slot, tier, points, maxDur; };  // tier: 0 Eisen, 1 Diamant, 2 Obsidianit, 3 Glasit, 4 Frostium, 5 Schatten, 6 Rubin, 7 Azurit, 8 Voltarit (ab 1.67)
constexpr int ARMOR_RUBY = 6, ARMOR_AZURITE = 7, ARMOR_VOLTARITE = 8;
inline bool armorInfo(uint8_t t, ArmorInfo& out) {
    static const int pts[9][4] = {{2, 6, 5, 2}, {3, 8, 6, 3}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}, {4, 9, 7, 4}};
    static const int dur[9][4] = {{165, 240, 225, 195}, {363, 528, 495, 429}, {545, 792, 743, 644}, {545, 792, 743, 644}, {545, 792, 743, 644},
                                  {818, 1188, 1115, 966}, {545, 792, 743, 644}, {545, 792, 743, 644}, {545, 792, 743, 644}};  // Voltarit wie die anderen Sondererze  // Schatten: anderthalbmal so haltbar (ab 1.52 unzerstörbar); Azurit wie Rubin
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
// Amboss: ein Rüstungsteil kann die Eigenschaften anderer Materialien tragen (Obsidianit, Glasit, Frostium, Rubin).
// Sie stehen in den oberen 4 Bits von Stack::dmg (Bit 12 Obsidianit, 13 Glasit, 14 Frostium, 15 Rubin), die Abnutzung in den unteren 12 Bits.
constexpr uint16_t ARMOR_DMG_MASK = 0x0FFF;
inline int armorExtra(uint16_t dmg) { return dmg >> 12; }
inline int armorWear(uint16_t dmg) { return dmg & ARMOR_DMG_MASK; }
// nur Materialien mit Sonderwirkung; Azurit (ab 1.52) hat Bit 16, das nur der Amboss braucht (in Stack::dmg ist dafür kein Platz)
inline int tierBit(int tier) { return tier >= 2 && tier <= 4 ? 1 << (tier - 2) : (tier == ARMOR_RUBY ? 8 : (tier == ARMOR_AZURITE ? 16 : (tier == ARMOR_VOLTARITE ? 64 : 0))); }  // 64 ab 1.67 (nur Amboss)
// Anteil des Schadens, den die Rüstung abfängt: 3,5 % je Punkt, höchstens 85 %
// (volle Eisenrüstung 52,5 %, Diamant 70 %, Obsidianit 84 %)
inline float armorReduction(int points) { return std::min(0.85f, points * 0.035f); }
// Volle Rüstung eines Materials (alle 4 Teile)? material = tier aus ArmorInfo
inline bool fullArmorSet(const Stack armor[4], int material) {
    for (int i = 0; i < 4; ++i) {
        ArmorInfo ai;
        if (armor[i].empty() || !armorInfo(armor[i].type, ai)) return false;
        if (ai.tier == material) continue;
        if (ai.tier == 5 && ((material >= 2 && material <= 4) || material == ARMOR_RUBY || material == ARMOR_AZURITE || material == ARMOR_VOLTARITE)) continue;  // ab 1.67 auch Voltarit  // Schattenrüstung zählt als Obsidianit, Glasit, Frostium, Rubin und (ab 1.52) Azurit
        if (!(armorExtra(armor[i].dmg) & tierBit(material))) return false;  // (Teile aus 1.24 mit übertragener Wirkung)
    }
    return true;
}
// Haltbarkeit (Werkzeuge und Rüstung); 0 = nicht abnutzbar
// Schwerter: Schaden je Treffer (in Lebenspunkten, 2 = ein Herz) und Haltbarkeit;
// Obsidianit, Glasit und Frostium eine Stufe über Diamant. Es gibt noch keine Gegner, die Werte sind für später.
inline bool isSword(uint8_t t) { return (t >= WOOD_SWORD && t <= FROSTIUM_SWORD && t != GOLD_SWORD_REMOVED) || t == RUBY_SWORD || t == AZURITE_SWORD || t == SHADOW_SWORD || t == VOLTARITE_SWORD; }
struct SwordInfo { int maxDur; float damage; };
inline bool swordInfo(uint8_t t, SwordInfo& out) {
    if (!isSword(t)) return false;
    if (t == RUBY_SWORD || t == AZURITE_SWORD || t == SHADOW_SWORD || t == VOLTARITE_SWORD) { out = {3122, 10.f}; return true; }  // wie Obsidianit, Glasit, Frostium (Schatten: unzerstörbar)
    // ab 1.37: Obsidianit, Glasit, Frostium und Rubin machen genauso viel Schaden wie Diamant (halten aber doppelt so lange)
    // ab 1.54 neu: Holz 1 Herz, Stein 2, Eisen 3, alle anderen 5 Herzen (2 Lebenspunkte = 1 Herz)
    static const SwordInfo S[8] = {{59, 2.f}, {131, 4.f}, {250, 6.f}, {32, 4.f}, {1561, 10.f}, {3122, 10.f}, {3122, 10.f}, {3122, 10.f}};
    out = S[t - WOOD_SWORD];
    return true;
}
// ab 1.71: Werkzeuge, Schwerter und Rüstung ab Diamant (Diamant, Sondererze, Schatten) entstehen nur noch am Amboss;
// an der Werkbank gibt es davon nur noch Holz, Stein und Eisen
inline bool anvilItem(uint8_t t) {
    ToolInfo ti; ArmorInfo ai;
    if (toolInfo(t, ti)) return ti.tier >= 3;
    if (isSword(t)) return t != WOOD_SWORD && t != STONE_SWORD && t != IRON_SWORD;
    if (armorInfo(t, ai)) return ai.tier != 0;  // 0 = Eisen
    return false;
}
// Amboss (ab 1.33 vier Felder, ab 1.52 fünf): je ein Obsidianit-, Glasit-, Frostium-, Rubin- und Azurit-Teil derselben Art
// (z.B. fünf Helme, Reihenfolge egal) ergeben ein Schattenteil, das alle Wirkungen hat. Sonst leer.
// ab 1.56 sechs Felder: dazu ein Diamantteil (Bit 32)
// ab 1.67 sieben Felder: dazu ein Voltaritteil (Bit 64); Werkzeuge brauchen weiter sechs (das siebte Feld bleibt leer)
constexpr int ANVIL_IN = 7, ANVIL_ALL = 127, ANVIL_TOOLS = 63;
inline int anvilBit(int tier) { return tier == 1 ? 32 : tierBit(tier); }  // tier 1 = Diamant
inline Stack forgeShadow(const Stack* const in[ANVIL_IN]) {
    int seen = 0, slot = -1;
    for (int i = 0; i < ANVIL_IN; ++i) {
        const Stack* s = in[i];
        ArmorInfo ai;
        if (s->empty() || !armorInfo(s->type, ai) || !anvilBit(ai.tier)) return Stack();
        if (slot >= 0 && ai.slot != slot) return Stack();
        slot = ai.slot;
        if (seen & anvilBit(ai.tier)) return Stack();
        seen |= anvilBit(ai.tier);
    }
    if (seen != ANVIL_ALL) return Stack();  // jedes der sechs Materialien genau einmal
    return Stack{uint8_t(SHADOW_HELMET + slot), 1, 0};
}
// ab 1.52 ebenso für Werkzeuge und Schwerter: je eine Obsidianit-, Glasit-, Frostium-, Rubin- und Azurit-Spitzhacke (bzw. Axt,
// Schaufel, Schwert) ergeben die Schatten-Version. Bits wie tierBit; kind 0-2 Werkzeug, 3 Schwert.
inline bool specialToolBit(uint8_t t, int& bit, int& kind) {
    const uint8_t first[5] = {OBSIDIANITE_PICK, GLASIT_PICK, FROSTIUM_PICK, RUBY_PICK, AZURITE_PICK};
    for (int m = 0; m < 5; ++m)
        if (t >= first[m] && t < first[m] + 3) { bit = 1 << m; kind = t - first[m]; return true; }
    const uint8_t swords[5] = {OBSIDIANITE_SWORD, GLASIT_SWORD, FROSTIUM_SWORD, RUBY_SWORD, AZURITE_SWORD};
    for (int m = 0; m < 5; ++m)
        if (t == swords[m]) { bit = 1 << m; kind = 3; return true; }
    if (t == DIAMOND_SWORD) { bit = 32; kind = 3; return true; }  // ab 1.56 auch Diamant
    ToolInfo ti;
    if (t >= WOOD_PICK && t <= DIAMOND_SHOVEL && toolInfo(t, ti) && ti.tier == 3) { bit = 32; kind = ti.cls; return true; }
    return false;
}
inline Stack forgeShadowTool(const Stack* const in[ANVIL_IN]) {
    int seen = 0, kind = -1;
    for (int i = 0; i < ANVIL_IN; ++i) {
        int bit, k;
        if (in[i]->empty()) continue;  // ab 1.67: ein Feld bleibt frei (Werkzeuge haben sechs Materialien)
        if (!specialToolBit(in[i]->type, bit, k)) return Stack();
        if (kind >= 0 && k != kind) return Stack();
        kind = k;
        if (seen & bit) return Stack();
        seen |= bit;
    }
    if (seen != ANVIL_TOOLS) return Stack();  // ab 1.67: sechs Materialien (Voltarit hat keine Werkzeuge)
    return Stack{uint8_t(kind == 3 ? SHADOW_SWORD : SHADOW_PICK + kind), 1, 0};
}
// unzerstörbar (ab 1.52): Schattenrüstung und Schattenwerkzeuge nutzen sich nie ab
inline bool isIndestructible(uint8_t t) { return (t >= SHADOW_HELMET && t <= SHADOW_BOOTS) || (t >= SHADOW_PICK && t <= SHADOW_SWORD); }
constexpr int FISHING_ROD_USES = 64;  // so oft kann man mit einer Angel etwas fangen
inline int maxDurability(uint8_t t) {
    if (t == FISHING_ROD) return FISHING_ROD_USES;
    ToolInfo ti; ArmorInfo ai; SwordInfo si;
    if (toolInfo(t, ti)) return ti.maxDur;
    if (swordInfo(t, si)) return si.maxDur;
    if (armorInfo(t, ai)) return ai.maxDur;
    return 0;
}
inline bool isNecklace(uint8_t t) { return t == AMBER_NECKLACE || t == CROSS_NECKLACE || t == FEATHER_NECKLACE || t == BOLT_NECKLACE; }
constexpr int STACK_MAX = 128;  // ab 1.61 (vorher 64)
inline int stackMax(uint8_t t) { return t == EMPTY_BUCKET ? 16 : (maxDurability(t) > 0 || t == BACKPACK || isNecklace(t) || t == SLINGSHOT || t == BALLOON || t == CLIMB_CLAWS || isWand(t) || isFullBucket(t)) ? 1 : STACK_MAX; }  // ab 1.69 Eimer: leer 16, voll einzeln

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
    if (b == SNOW_BRICKS_B) return {0.9f, TC_PICK, false, 0};  // ab 1.72 Schneeziegel: weich, jedes Werkzeug
    if (b == PLASTIC_B) return {1.2f, TC_PICK, false, 0};      // ab 1.73 Kunststoff: geht mit allem, mit der Spitzhacke am schnellsten
    if (b == POLY_B) return {3.5f, TC_PICK, true, 0};          // ab 1.73 Polymerisator wie der Ofen
    if (b == SAWTABLE_B) return {2.5f, TC_AXE, false, 0};  // Sägetisch wie die Werkbank
    if (isFreePane(b)) return {0.3f, TC_NONE, false, 0};  // freie Glasscheiben
    if (const reg::BlockDef* d = reg::def(b)) return {d->hardness, d->tool, d->needsTool, d->minTier};  // ab 1.55 aus blocks.json
    switch (b) {
        case DIRT: case SAND:   return {0.5f, TC_SHOVEL, false, 0};
        case GRASS: case RUBY_GRASS: case AZURE_GRASS: case YELLOW_GRASS: return {0.6f, TC_SHOVEL, false, 0};
        case SNOW:              return {0.6f, TC_SHOVEL, false, 0};  // ab 1.72 Schnee-Erde wie ein Grasblock
        case WOOD: case PLANKS: case RUBY_WOOD: case RUBY_PLANKS: case PALM_LOG: case PALM_PLANKS: case SPRUCE_LOG: case SPRUCE_PLANKS:
        case AZURE_LOG: case AZURE_PLANKS: case GOLD_LOG: case GOLD_PLANKS: return {2.0f, TC_AXE, false, 0};
        case CRAFTING_TABLE: case CHEST: case PHANTOM_CHEST: return {2.5f, TC_AXE, false, 0};
        case ANVIL: return {5.0f, TC_PICK, true, 1};  // mindestens Steinspitzhacke
        case RESPAWN_CORE: return {5.0f, TC_PICK, true, 1};
        case GRAVE: return {1.5f, TC_PICK, false, 0};
        case TORCH: case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W: case PHANTOM_TORCH: return {0.0f, TC_NONE, false, 0};  // bricht sofort
        case GRAVEL:            return {0.6f, TC_SHOVEL, false, 0};
        case BEDROCK:           return {-1.0f, TC_NONE, false, 0};   // unzerstörbar
        case SAPLING: case RUBY_SAPLING: case PALM_SAPLING: case SPRUCE_SAPLING: case AZURE_SAPLING: case GOLD_SAPLING: case COTTON_SPROUT: case COTTON_LOWER: case COTTON_UPPER: return {0.0f, TC_NONE, false, 0};    // bricht sofort
        case LADDER: case LADDER_E: case LADDER_S: case LADDER_W: return {0.4f, TC_AXE, false, 0};
        case LEAVES: case RUBY_LEAVES: case PALM_LEAVES: case SPRUCE_LEAVES: case AZURE_LEAVES: case GOLD_LEAVES: return {0.2f, TC_NONE, false, 0};
        case GLASS:             return {0.3f, TC_NONE, false, 0};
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
        case OBSIDIANITE_ORE:   return {8.0f, TC_PICK, true, 2};  // ab 1.73 wie Diamanterz schon mit der Eisenspitzhacke (vorher Diamant)
        case GLASIT_ORE:        return {8.0f, TC_PICK, true, 2};  // wie Obsidianit
        case FROSTIUM_ORE:      return {8.0f, TC_PICK, true, 2};  // wie Obsidianit
        case RUBY_ORE:          return {8.0f, TC_PICK, true, 2};  // wie Obsidianit
        case AZURITE_ORE:       return {8.0f, TC_PICK, true, 2};  // ab 1.52 wie Rubinerz
        case VOLTARITE_ORE:     return {8.0f, TC_PICK, true, 2};  // ab 1.67 wie die anderen Sondererze (ab 1.73 Eisenspitzhacke)
        case GLOWSTICK_B:       return {0.0f, TC_NONE, false, 0};  // ab 1.67: geworfener Leuchtstab, bricht sofort
        case ASH:               return {0.5f, TC_SHOVEL, false, 0};
        case BURNT_BUSH:        return {0.0f, TC_NONE, false, 0};  // bricht sofort
        case WILD_GRASS:        return {0.0f, TC_NONE, false, 0};  // ab 1.62
        default:                return {1.0f, TC_NONE, false, 0};
    }
}

struct BreakResult { float time; bool harvest; };
// Abbauzeit: Härte x 1,5 (x 5, wenn man den Block nicht einsammeln darf) / Werkzeuggeschwindigkeit
inline BreakResult breakResult(uint8_t b, const Stack& held, int meta = 0) {
    BlockProps p = blockProps(isShaped(b) ? shapeMatM(b, meta) : b);  // ab 1.72 mit zweitem Material (Schneeziegeltreppe)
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
    if (b == PLASTIC_B) return PLASTIC;                 // ab 1.73: Form und Farbe setzt das Spiel als dmg dazu
    if (b == POLY_B) return POLYMERIZER_ITEM;
    if (isFurnB(b) || b == SAWTABLE_B) return FURNITURE;  // ab 1.69: Art und Holz setzt das Spiel als dmg dazu
    if (isFreePane(b)) return GLASS_PANE;  // so viele Scheiben, wie im Block stehen (zählt das Spiel)
    if (isRecycler(b)) return RECYCLER;  // Tür: das Spiel lässt einmal WOOD_DOOR fallen; Grabstein: nur sein Inhalt
    if (const reg::BlockDef* d = reg::def(b)) return d->drop < 0 ? b : uint8_t(d->drop);  // ab 1.55 aus blocks.json
    switch (b) {
        case AIR: case WATER: case LEAVES: case RUBY_LEAVES: case PALM_LEAVES: case SPRUCE_LEAVES: case AZURE_LEAVES: case GOLD_LEAVES: case GLASS: case CACTUS: return AIR;
        case RUBY_GRASS: case AZURE_GRASS: case YELLOW_GRASS: return DIRT;
        case ASH: return DIRT;  // ab 1.58 verbrannte Erde: Erde (dazu 20 % Asche)
        case COTTON_LOWER: case COTTON_UPPER: return AIR;  // Baumwolle: Garn und Samen verteilt das Spiel selbst
        case COTTON_SPROUT: return COTTON_SEED;
        case GRASS: return DIRT;
        case STONE: return COBBLE;
        case COAL_ORE: return COAL;
        case DIAMOND_ORE: return DIAMOND;
        case OBSIDIANITE_ORE: return OBSIDIANITE;
        case GLASIT_ORE: return GLASIT;
        case FROSTIUM_ORE: return FROSTIUM;
        case RUBY_ORE: return RUBY;
        case AZURITE_ORE: return AZURITE;
        case VOLTARITE_ORE: return VOLTARITE;  // ab 1.67
        case GLOWSTICK_B: return GLOWSTICK;     // ab 1.67: aufheben
        case BURNT_BUSH: return AIR;  // verbrannte Büsche lassen nichts fallen
        case WILD_GRASS: return AIR;  // ab 1.62: Samen verteilt das Spiel selbst (50 %)
        case LADDER_E: case LADDER_S: case LADDER_W: return LADDER;
        case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W: return TORCH;
        default: return b;
    }
}

// ---------- Rezepte ----------
struct Recipe {
    int w = 0, h = 0;
    uint8_t cell[9] = {0};
    bool shapeless = false;
    std::vector<uint8_t> list;
    uint8_t out = AIR, n = 1;
    uint16_t outDmg = 0;  // ab 1.67: zweites Material einer Treppe (Stack::dmg)
    // ab 1.73: Zutaten mit dmg (nur Kunststoff: Form und Farbe zählen), je Zelle bzw. je Listeneintrag
    uint16_t cellDmg[9] = {0};
    std::vector<uint16_t> listDmg;
    int8_t pcolor = -1;   // Kunststoff-Rezept: Farbe (das Buch zeigt fremde Farben nur, wenn man davon etwas hat)
};
// ab 1.73: Zutat als Schlüssel (Kunststoff nach Form und Farbe getrennt, alles andere nach dem Typ)
constexpr int ING_KEYS = 256 + 256;
inline int ingKey(uint8_t t, uint16_t dmg) { return t == PLASTIC ? 256 + (dmg & 255) : t; }
inline uint8_t ingType(int k) { return k >= 256 ? uint8_t(PLASTIC) : uint8_t(k); }
inline uint16_t ingDmg(int k) { return k >= 256 ? uint16_t(k - 256) : uint16_t(0); }
inline bool recipeUsesDmg(const Recipe& r) {
    if (r.shapeless) { for (uint8_t t : r.list) if (t == PLASTIC) return true; return false; }
    for (int i = 0; i < r.w * r.h; ++i) if (r.cell[i] == PLASTIC) return true;
    return false;
}

inline const std::vector<Recipe>& recipes() {
    static const std::vector<Recipe> R = [] {
        std::vector<Recipe> v;
        uint16_t nextOutDmg = 0;  // ab 1.67: für die Treppen aus dem zweiten Material
        auto shaped = [&](const char* rows, std::initializer_list<std::pair<char, uint8_t>> key, uint8_t out, uint8_t n) {
            Recipe r;
            r.out = out; r.n = n; r.outDmg = nextOutDmg;
            int w = 0, h = 0, x = 0;
            for (const char* p = rows;; ++p) {
                if (*p == '/' || *p == 0) { w = std::max(w, x); x = 0; ++h; if (*p == 0) break; }
                else ++x;
            }
            r.w = w; r.h = h;
            int row = 0, col = 0;
            for (const char* p = rows;; ++p) {
                if (*p == '/' || *p == 0) { ++row; col = 0; if (*p == 0) break; continue; }
                uint8_t t = AIR;
                if (*p != ' ') for (auto& kv : key) if (kv.first == *p) t = kv.second;
                r.cell[row * w + col] = t;
                ++col;
            }
            v.push_back(r);
        };
        // ab 1.73: Muster mit Kunststoff-Zutaten (dmg je Zeichen) und formlose Rezepte mit dmg
        struct KD { char c; uint8_t t; uint16_t d; };
        auto shapedD = [&](const char* rows, std::initializer_list<KD> key, uint8_t out, uint8_t n, uint16_t outDmg, int pcol) {
            std::vector<std::pair<char, uint8_t>> k2;
            for (const KD& k : key) k2.push_back({k.c, k.t});
            Recipe r;
            r.out = out; r.n = n; r.outDmg = outDmg; r.pcolor = int8_t(pcol);
            int w = 0, h = 0, x = 0;
            for (const char* p = rows;; ++p) {
                if (*p == '/' || *p == 0) { w = std::max(w, x); x = 0; ++h; if (*p == 0) break; }
                else ++x;
            }
            r.w = w; r.h = h;
            int row = 0, col = 0;
            for (const char* p = rows;; ++p) {
                if (*p == '/' || *p == 0) { ++row; col = 0; if (*p == 0) break; continue; }
                uint8_t t = AIR; uint16_t d = 0;
                if (*p != ' ') for (const KD& k : key) if (k.c == *p) { t = k.t; d = k.d; }
                r.cell[row * w + col] = t; r.cellDmg[row * w + col] = d;
                ++col;
            }
            v.push_back(r);
        };
        auto shapelessD = [&](std::initializer_list<std::pair<uint8_t, uint16_t>> items, uint8_t out, uint8_t n, uint16_t outDmg, int pcol) {
            Recipe r; r.shapeless = true; r.out = out; r.n = n; r.outDmg = outDmg; r.pcolor = int8_t(pcol);
            for (auto& it : items) { r.list.push_back(it.first); r.listDmg.push_back(it.second); }
            v.push_back(r);
        };
        { Recipe r; r.shapeless = true; r.list = {WOOD}; r.out = PLANKS; r.n = 4; v.push_back(r); }  // Holz -> 4 Bretter
        { Recipe r; r.shapeless = true; r.list = {RUBY_WOOD}; r.out = RUBY_PLANKS; r.n = 4; v.push_back(r); }  // Rubinholz -> 4 Rubinbretter
        { Recipe r; r.shapeless = true; r.list = {PALM_LOG}; r.out = PALM_PLANKS; r.n = 4; v.push_back(r); }      // ab 1.49: Palmenstamm -> 4 Palmenbretter
        { Recipe r; r.shapeless = true; r.list = {SPRUCE_LOG}; r.out = SPRUCE_PLANKS; r.n = 4; v.push_back(r); }
        { Recipe r; r.shapeless = true; r.list = {AZURE_LOG}; r.out = AZURE_PLANKS; r.n = 4; v.push_back(r); }
        { Recipe r; r.shapeless = true; r.list = {GOLD_LOG}; r.out = GOLD_PLANKS; r.n = 4; v.push_back(r); }  // ab 1.60 Goldholz  // ab 1.52  // ab 1.49: Nadelholzstamm -> 4 Nadelholzbretter
        shaped("P/P", {{'P', PLANKS}}, STICK, 4);
        shaped("PP/PP", {{'P', PLANKS}}, CRAFTING_TABLE, 1);
        shaped("GGG/GGG/GGG", {{'G', JELLY_GOO}}, JELLY_BLOCK, 1);  // ab 1.63: Geleeblock aus 9 Quallengelee
        shaped("III/IDI/III", {{'I', IRON_INGOT}, {'D', DIAMOND}}, RECYCLER, 1);  // Recycler (ab 1.38): 8 Eisenbarren im Kreis, Diamant in der Mitte
        shaped("SS/SS", {{'S', SAND}}, SANDSTONE, 1);
        shaped("CCC/C C/CCC", {{'C', COBBLE}}, FURNACE, 1);
        shaped("PPP/P P/PPP", {{'P', PLANKS}}, CHEST, 1);        // Truhe: 8 Bretter als Ring
        shaped("C/S", {{'C', COAL}, {'S', STICK}}, TORCH, 4);     // Fackeln: Kohle über Stock
        shaped("E/S", {{'E', ECTOPLASM}, {'S', STICK}}, PHANTOM_TORCH, 4);  // ab 1.54 Phantomfackeln: Ektoplasma über Stock
        shaped("EEE/ECE/EEE", {{'E', ECTOPLASM}, {'C', CHEST}}, PHANTOM_CHEST, 1);  // ab 1.54 Phantomtruhe: Truhe, ringsum Ektoplasma
        const uint8_t mats[4] = {PLANKS, COBBLE, IRON_INGOT, DIAMOND};
        for (int t = 0; t < 4; ++t) {
            shaped("MMM/ S / S ", {{'M', mats[t]}, {'S', STICK}}, uint8_t(WOOD_PICK + t), 1);
            shaped("MM/MS/ S", {{'M', mats[t]}, {'S', STICK}}, uint8_t(WOOD_AXE + t), 1);   // auch gespiegelt gültig
            shaped("M/S/S", {{'M', mats[t]}, {'S', STICK}}, uint8_t(WOOD_SHOVEL + t), 1);
        }
        // Schwerter: zwei Material übereinander, darunter ein Stock
        const uint8_t smats[8] = {PLANKS, COBBLE, IRON_INGOT, AIR, DIAMOND, OBSIDIANITE, GLASIT, FROSTIUM};  // kein Goldschwert
        for (int t = 0; t < 8; ++t)
            if (smats[t] != AIR) shaped("M/M/S", {{'M', smats[t]}, {'S', STICK}}, uint8_t(WOOD_SWORD + t), 1);
        // Amboss aus 9 Eisenbarren
        shaped("III/III/III", {{'I', IRON_INGOT}}, ANVIL, 1);
        // Respawnkern: 8 Eisenbarren im Kreis, ein Diamant in der Mitte
        shaped("III/IDI/III", {{'I', IRON_INGOT}, {'D', DIAMOND}}, RESPAWN_CORE, 1);
        // Holztür: ab 1.73 3 Bretter übereinander (vorher 3 Holzstämme); ab 1.71 in jeder Holzart (dmg = Holzart wie bei den Möbeln,
        // normale Bretter zuletzt, sonst nähme das Gitter jede Holzart für die Eichentür)
        {
            const uint8_t logs[6] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS};
            for (int w = 5; w >= 0; --w) { nextOutDmg = uint16_t(w); shaped("W/W/W", {{'W', logs[w]}}, WOOD_DOOR, 1); }
            nextOutDmg = 0;
        }
        // Rüstung: Helm, Brustpanzer, Hose, Stiefel
        const uint8_t amats[5] = {IRON_INGOT, DIAMOND, OBSIDIANITE, GLASIT, FROSTIUM};
        for (int t = 0; t < 5; ++t) {
            const uint8_t base = t < 4 ? uint8_t(IRON_HELMET + 4 * t) : uint8_t(FROSTIUM_HELMET);
            shaped("MMM/M M", {{'M', amats[t]}}, base, 1);
            shaped("M M/MMM/MMM", {{'M', amats[t]}}, uint8_t(base + 1), 1);
            shaped("MMM/M M/M M", {{'M', amats[t]}}, uint8_t(base + 2), 1);
            shaped("M M/M M", {{'M', amats[t]}}, uint8_t(base + 3), 1);
        }
        // Treppen: 6 Blöcke als Stufe ergeben 4 Treppen (auch gespiegelt)
        shaped("M  /MM /MMM", {{'M', RUBY_PLANKS}}, RUBY_STAIRS, 4);  // vor der Holztreppe: Rubinbretter ergeben Rubinholztreppen
        shaped("M  /MM /MMM", {{'M', PALM_PLANKS}}, PALM_STAIRS, 4);    // ab 1.49 ebenso Palmen- und Nadelholztreppen
        shaped("M  /MM /MMM", {{'M', SPRUCE_PLANKS}}, SPRUCE_STAIRS, 4);
        shaped("M  /MM /MMM", {{'M', AZURE_PLANKS}}, AZURE_STAIRS, 4);  // ab 1.52
        shaped("M  /MM /MMM", {{'M', GOLD_PLANKS}}, GOLD_STAIRS, 4);    // ab 1.60
        // ab 1.50: 4 Serpentinit/Gneis im 2x2-Quadrat -> 2 Ziegel; aus den Ziegeln Treppen
        shaped("MM/MM", {{'M', SERPENTINITE}}, SERP_BRICKS, 2);
        shaped("MM/MM", {{'M', GNEISS}}, GNEISS_BRICKS, 2);
        shaped("M  /MM /MMM", {{'M', SERP_BRICKS}}, SERP_STAIRS, 4);
        shaped("M  /MM /MMM", {{'M', GNEISS_BRICKS}}, GNEISS_STAIRS, 4);
        {   // ab 1.51 ebenso: Fluorit, Rhyolith, Limonit, weißer Marmor, Blauschiefer
            const uint8_t rk[5] = {FLUORITE, RHYOLITE, LIMONITE, MARBLE, BLUESCHIST};
            const uint8_t br[5] = {FLUORITE_BRICKS, RHYOLITE_BRICKS, LIMONITE_BRICKS, MARBLE_BRICKS, BLUESCHIST_BRICKS};
            const uint8_t st[5] = {FLUORITE_STAIRS, RHYOLITE_STAIRS, LIMONITE_STAIRS, MARBLE_STAIRS, BLUESCHIST_STAIRS};
            for (int i = 0; i < 5; ++i) {
                shaped("MM/MM", {{'M', rk[i]}}, br[i], 2);
                shaped("M  /MM /MMM", {{'M', br[i]}}, st[i], 4);
            }
            // ab 1.67: Treppen auch aus dem rohen Gestein und aus Sandstein (zweites Material der Ziegel- bzw. Steintreppe)
            nextOutDmg = 1;
            for (int i = 0; i < 5; ++i) shaped("M  /MM /MMM", {{'M', rk[i]}}, st[i], 4);
            shaped("M  /MM /MMM", {{'M', SERPENTINITE}}, SERP_STAIRS, 4);
            shaped("M  /MM /MMM", {{'M', GNEISS}}, GNEISS_STAIRS, 4);
            shaped("M  /MM /MMM", {{'M', SANDSTONE}}, STONE_STAIRS, 4);
            nextOutDmg = 0;
        }
        {   // ab 1.53 Stufen: 3 Blöcke nebeneinander ergeben 6 Stufen (normale Bretter zuletzt, sonst nähmen sie jede Holzart)
            int n; const ShapeFam* F = slabFams(n);
            for (int f = 0; f < n; ++f) if (F[f].mat != PLANKS) shaped("MMM", {{'M', F[f].mat}}, F[f].id, 6);
            shaped("MMM", {{'M', PLANKS}}, PLANK_SLAB, 6);
        }
        shaped("M  /MM /MMM", {{'M', PLANKS}}, PLANK_STAIRS, 4);
        shaped("M  /MM /MMM", {{'M', STONE}}, STONE_STAIRS, 4);
        shaped("M  /MM /MMM", {{'M', COBBLE}}, COBBLE_STAIRS, 4);
        // ab 1.70 Steinziegel: 4 Stein im 2x2-Quadrat -> 4 Steinziegel; daraus Treppen und Stufen (zweites Material der Bruchsteintreppe/-stufe)
        shaped("MM/MM", {{'M', STONE}}, STONE_BRICKS_ITEM, 4);
        nextOutDmg = 1;
        shaped("M  /MM /MMM", {{'M', STONE_BRICKS_ITEM}}, COBBLE_STAIRS, 4);
        shaped("MMM", {{'M', STONE_BRICKS_ITEM}}, COBBLE_SLAB, 6);
        nextOutDmg = 0;
        // ab 1.72 Schneeziegel: 4 Schneebälle im Quadrat -> 2 Schneeziegel (wie bei den Gesteinen); daraus Treppen und Stufen
        shaped("MM/MM", {{'M', SNOWBALL}}, SNOW_BRICKS_ITEM, 2);
        nextOutDmg = 1;
        shaped("M  /MM /MMM", {{'M', SNOW_BRICKS_ITEM}}, PLANK_STAIRS, 4);
        shaped("MMM", {{'M', SNOW_BRICKS_ITEM}}, STONE_SLAB, 6);
        nextOutDmg = 0;
        // Leiter: 6 Stöcke, 2 breit und 3 hoch
        shaped("SS/SS/SS", {{'S', STICK}}, LADDER, 1);
        // ab 1.59: Zaun aus 9 Stöcken (3 Stück), Zauntor aus Stöcken und Brettern, Glasscheiben: Eisen in den Ecken, sonst Glas
        shaped("SSS/SSS/SSS", {{'S', STICK}}, FENCE, 3);
        shaped("SPS/SPS", {{'S', STICK}, {'P', PLANKS}}, FENCE_GATE, 1);
        shaped("GG/GG", {{'G', GLASS}}, GLASS_PANE, 8);  // ab 1.60: 4 Glas im Quadrat (vorher Eisen in den Ecken)
        // Obsidianit-Werkzeuge: gleiche Muster wie bei den anderen Stufen
        shaped("MMM/ S / S ", {{'M', OBSIDIANITE}, {'S', STICK}}, OBSIDIANITE_PICK, 1);
        shaped("MM/MS/ S", {{'M', OBSIDIANITE}, {'S', STICK}}, OBSIDIANITE_AXE, 1);
        shaped("M/S/S", {{'M', OBSIDIANITE}, {'S', STICK}}, OBSIDIANITE_SHOVEL, 1);
        // Glasit-Werkzeuge (Glasit kommt direkt aus dem Erz, ohne Schmelzen)
        shaped("MMM/ S / S ", {{'M', GLASIT}, {'S', STICK}}, GLASIT_PICK, 1);
        shaped("MM/MS/ S", {{'M', GLASIT}, {'S', STICK}}, GLASIT_AXE, 1);
        shaped("M/S/S", {{'M', GLASIT}, {'S', STICK}}, GLASIT_SHOVEL, 1);
        // Frostium-Werkzeuge (Frostium kommt direkt aus dem Erz, ohne Schmelzen)
        shaped("MMM/ S / S ", {{'M', FROSTIUM}, {'S', STICK}}, FROSTIUM_PICK, 1);
        shaped("MM/MS/ S", {{'M', FROSTIUM}, {'S', STICK}}, FROSTIUM_AXE, 1);
        shaped("M/S/S", {{'M', FROSTIUM}, {'S', STICK}}, FROSTIUM_SHOVEL, 1);
        // Rubin: Werkzeuge, Schwert und Rüstung mit denselben Mustern (Rubin kommt direkt aus dem Erz)
        shaped("MMM/ S / S ", {{'M', RUBY}, {'S', STICK}}, RUBY_PICK, 1);
        shaped("MM/MS/ S", {{'M', RUBY}, {'S', STICK}}, RUBY_AXE, 1);
        shaped("M/S/S", {{'M', RUBY}, {'S', STICK}}, RUBY_SHOVEL, 1);
        shaped("M/M/S", {{'M', RUBY}, {'S', STICK}}, RUBY_SWORD, 1);
        shaped("MMM/M M", {{'M', RUBY}}, RUBY_HELMET, 1);
        shaped("M M/MMM/MMM", {{'M', RUBY}}, RUBY_CHESTPLATE, 1);
        shaped("MMM/M M/M M", {{'M', RUBY}}, RUBY_LEGGINGS, 1);
        shaped("M M/M M", {{'M', RUBY}}, RUBY_BOOTS, 1);
        shaped("MMM/ S / S ", {{'M', AZURITE}, {'S', STICK}}, AZURITE_PICK, 1);  // ab 1.52 Azurit wie Rubin
        shaped("MM/MS/ S", {{'M', AZURITE}, {'S', STICK}}, AZURITE_AXE, 1);
        shaped("M/S/S", {{'M', AZURITE}, {'S', STICK}}, AZURITE_SHOVEL, 1);
        shaped("M/M/S", {{'M', AZURITE}, {'S', STICK}}, AZURITE_SWORD, 1);
        shaped("MMM/M M", {{'M', AZURITE}}, AZURITE_HELMET, 1);
        shaped("M M/MMM/MMM", {{'M', AZURITE}}, AZURITE_CHESTPLATE, 1);
        shaped("MMM/M M/M M", {{'M', AZURITE}}, AZURITE_LEGGINGS, 1);
        shaped("M M/M M", {{'M', AZURITE}}, AZURITE_BOOTS, 1);
        shaped("CC/CC", {{'C', CHITIN}}, CHITIN_BANDAGE, 1);  // 4 Chitin -> Chitinverband
        shaped("LLL/LGL/LLL", {{'L', LEATHER}, {'G', YARN}}, BACKPACK, 1);  // Rucksack: Leder im Kreis, Garn in der Mitte
        shaped("  S/ SG/S I", {{'S', STICK}, {'G', YARN}, {'I', IRON_INGOT}}, FISHING_ROD, 1);  // Angel: drei Stöcke schräg, Garn rechts in der Mitte, Eisenbarren unten rechts
        shaped("G/A", {{'G', YARN}, {'A', AMBER}}, AMBER_NECKLACE, 1);     // Bernsteinkette: Garn über Bernstein
        shaped("G/C", {{'G', YARN}, {'C', GOLD_CROSS}}, CROSS_NECKLACE, 1);  // Kreuzkette: Garn über goldenem Kreuz (ab 1.44)
        // ab 1.67: Voltaritrüstung, Kerne (je 9 Stück), Zauberstäbe (Kern über zwei Stöcken), Blitzkette, Leuchtstäbe
        shaped("MMM/ S / S ", {{'M', VOLTARITE}, {'S', STICK}}, VOLTARITE_PICK, 1);  // Voltaritwerkzeuge wie Azurit
        shaped("MM/MS/ S", {{'M', VOLTARITE}, {'S', STICK}}, VOLTARITE_AXE, 1);
        shaped("M/S/S", {{'M', VOLTARITE}, {'S', STICK}}, VOLTARITE_SHOVEL, 1);
        shaped("M/M/S", {{'M', VOLTARITE}, {'S', STICK}}, VOLTARITE_SWORD, 1);
        shaped("MMM/M M", {{'M', VOLTARITE}}, VOLTARITE_HELMET, 1);
        shaped("M M/MMM/MMM", {{'M', VOLTARITE}}, VOLTARITE_CHESTPLATE, 1);
        shaped("MMM/M M/M M", {{'M', VOLTARITE}}, VOLTARITE_LEGGINGS, 1);
        shaped("M M/M M", {{'M', VOLTARITE}}, VOLTARITE_BOOTS, 1);
        shaped("MMM/MMM/MMM", {{'M', VOLTARITE}}, BOLT_CORE, 1);
        shaped("MMM/MMM/MMM", {{'M', OBSIDIANITE}}, FIRE_CORE, 1);
        shaped("MMM/MMM/MMM", {{'M', FROSTIUM}}, FROST_CORE, 1);
        shaped("C/S/S", {{'C', FIRE_CORE}, {'S', STICK}}, FIRE_WAND, 1);
        shaped("C/S/S", {{'C', FROST_CORE}, {'S', STICK}}, FROST_WAND, 1);
        shaped("C/S/S", {{'C', BOLT_CORE}, {'S', STICK}}, BOLT_WAND, 1);
        shaped("G/C", {{'G', YARN}, {'C', BOLT_CORE}}, BOLT_NECKLACE, 1);  // Garn über dem Blitzkern (wie die anderen Ketten)
        for (uint8_t e : {ECTOPLASM, JELLY_GOO})  // drei in einer Reihe (waagerecht, senkrecht oder schräg) -> 16 Leuchtstäbe
            for (const char* pat : {"EEE", "E/E/E", "E  / E /  E", "  E/ E /E  "}) shaped(pat, {{'E', e}}, GLOWSTICK, 16);
        // ab 1.61: Federkette (Garn und 3 Federn, beliebig angeordnet), Stoff, kleine Steine, Steinschleuder, Heißluftballon
        { Recipe r; r.shapeless = true; r.list = {YARN, FEATHER, FEATHER, FEATHER}; r.out = FEATHER_NECKLACE; r.n = 1; v.push_back(r); }
        { Recipe r; r.shapeless = true; r.list = {COBBLE}; r.out = PEBBLE; r.n = 9; v.push_back(r); }      // 1 Bruchstein -> 9 kleine Steine
        shaped("GG/GG", {{'G', YARN}}, CLOTH, 1);                                                          // 4 Garn -> Stoff
        shaped("GLG/S S/ S ", {{'G', YARN}, {'L', LEATHER}, {'S', STICK}}, SLINGSHOT, 1);              // oben Garn, Leder, Garn; Gabel aus 3 Stöcken
        shaped("CCC/CTC/PPP", {{'C', CLOTH}, {'T', TORCH}, {'P', PLANKS}}, BALLOON, 1);                   // unten 3 Bretter (jede Holzsorte), Fackel in der Mitte, Rest Stoff
        shaped("III/LLL", {{'I', IRON_INGOT}, {'L', LEATHER}}, CLIMB_CLAWS, 1);                           // ab 1.66: oben 3 Eisenbarren, darunter 3 Leder
        shaped("I I/III", {{'I', IRON_INGOT}}, EMPTY_BUCKET, 1);                                         // ab 1.69: Eimer aus 5 Eisenbarren (U-Form)
        nextOutDmg = furnDmg(FK_SAWTABLE, 0);
        shaped("III/PPP/PPP", {{'I', IRON_INGOT}, {'P', PLANKS}}, FURNITURE, 1);                          // Sägetisch: oben 3 Eisenbarren, darunter Bretter (jede Holzart, gemischt)
        nextOutDmg = 0;
        // ab 1.73 Kunststoff: Polymerisator (Amboss = 9 Eisenbarren, darauf ein Diamant); Granulat färben (4 weiße + Farbstoff) und
        // mischen (2 + 2); aus 4 Granulat 2 Kunststoffblöcke, daraus Stufen, Treppen und Möbel (wie die Holzmöbel)
        shaped("D/A", {{'D', DIAMOND}, {'A', ANVIL}}, POLYMERIZER_ITEM, 1);
        {
            const uint16_t W = plasticDmg(PF_GRANULATE, 0);
            struct Dye { uint8_t t; int c; };
            const Dye dyes[6] = {{COAL, 1}, {RUBY_GRASS_SEED, 2}, {YELLOW_GRASS_SEED, 3}, {GRASS_SEED, 4}, {AZURE_GRASS_SEED, 5}, {ECTOPLASM, 6}};
            for (const Dye& d : dyes)
                shapelessD({{d.t, 0}, {PLASTIC, W}, {PLASTIC, W}, {PLASTIC, W}, {PLASTIC, W}}, PLASTIC, 4, plasticDmg(PF_GRANULATE, d.c), d.c);
            struct Mix { int a, b, c; };
            const Mix mix[7] = {{2, 0, 7}, {5, 0, 8}, {4, 0, 9}, {6, 0, 10}, {2, 3, 11}, {2, 5, 12}, {12, 7, 13}};  // Pink, Hellblau, Hellgrün, Mint, Orange, Violett, Magenta
            for (const Mix& m : mix) {
                const uint16_t A = plasticDmg(PF_GRANULATE, m.a), B = plasticDmg(PF_GRANULATE, m.b);
                shapelessD({{PLASTIC, A}, {PLASTIC, A}, {PLASTIC, B}, {PLASTIC, B}}, PLASTIC, 4, plasticDmg(PF_GRANULATE, m.c), m.c);
            }
            for (int c = 0; c < PLASTIC_COLORS; ++c) {
                const uint16_t G = plasticDmg(PF_GRANULATE, c), P = plasticDmg(PF_BLOCK, c);
                shapedD("GG/GG", {{'G', PLASTIC, G}}, PLASTIC, 2, P, c);
                shapedD("MMM", {{'M', PLASTIC, P}}, PLASTIC, 6, plasticDmg(PF_SLAB, c), c);
                shapedD("M  /MM /MMM", {{'M', PLASTIC, P}}, PLASTIC, 4, plasticDmg(PF_STAIRS, c), c);
                // Möbel: gleiche Mengen wie im Sägetisch (Kunststoffblöcke statt Bretter)
                shapedD("P /PP/SS", {{'P', PLASTIC, P}, {'S', STICK, 0}}, FURNITURE, 1, furnDmgPlastic(FK_CHAIR, c), c);        // 3 + 2 Stöcke
                shapedD("PP/SS", {{'P', PLASTIC, P}, {'S', STICK, 0}}, FURNITURE, 1, furnDmgPlastic(FK_STOOL, c), c);           // 2 + 2 Stöcke
                shapedD("PPP/S S/S S", {{'P', PLASTIC, P}, {'S', STICK, 0}}, FURNITURE, 1, furnDmgPlastic(FK_TABLE, c), c);     // 3 + 4 Stöcke
                shapedD("PPP/PPP", {{'P', PLASTIC, P}}, FURNITURE, 1, furnDmgPlastic(FK_DRESSER, c), c);                         // 6
                shapedD(" P /PPP/S S", {{'P', PLASTIC, P}, {'S', STICK, 0}}, FURNITURE, 1, furnDmgPlastic(FK_BENCH, c), c);     // 4 + 2 Stöcke
                shapedD("CCC/PPP/ P ", {{'P', PLASTIC, P}, {'C', CLOTH, 0}}, FURNITURE, 1, furnDmgPlastic(FK_COUCH, c), c);     // 4 + 3 Stoff
            }
        }
        // ab 1.71 Schattenteile als gewöhnliche Rezepte am Amboss: je ein Teil derselben Art aus Diamant, Obsidianit, Glasit,
        // Frostium, Rubin, Azurit (Rüstung dazu Voltarit), wie vorher in den Amboss-Feldern
        {
            const uint8_t helm[7] = {DIAMOND_HELMET, OBSIDIANITE_HELMET, GLASIT_HELMET, FROSTIUM_HELMET, RUBY_HELMET, AZURITE_HELMET, VOLTARITE_HELMET};
            for (int sl = 0; sl < 4; ++sl) {
                Recipe r; r.shapeless = true; r.out = uint8_t(SHADOW_HELMET + sl); r.n = 1;
                for (uint8_t h : helm) r.list.push_back(uint8_t(h + sl));
                v.push_back(r);
            }
            const uint8_t pick[6] = {DIAMOND_PICK, OBSIDIANITE_PICK, GLASIT_PICK, FROSTIUM_PICK, RUBY_PICK, AZURITE_PICK};
            for (int k = 0; k < 3; ++k) {
                Recipe r; r.shapeless = true; r.out = uint8_t(SHADOW_PICK + k); r.n = 1;
                for (int m = 0; m < 6; ++m) r.list.push_back(m == 0 ? uint8_t(WOOD_PICK + 4 * k + 3) : uint8_t(pick[m] + k));  // Diamant: WOOD_PICK + 4*Art + 3
                v.push_back(r);
            }
            Recipe r; r.shapeless = true; r.out = SHADOW_SWORD; r.n = 1;
            r.list = {DIAMOND_SWORD, OBSIDIANITE_SWORD, GLASIT_SWORD, FROSTIUM_SWORD, RUBY_SWORD, AZURITE_SWORD};
            v.push_back(r);
        }
        return v;
    }();
    return R;
}

// Passt das Rezept in ein size x size großes Crafting-Gitter? (2x2 im Inventar, 3x3 an der Werkbank)
inline bool recipeFits(const Recipe& rc, int size) {
    if (rc.shapeless) return int(rc.list.size()) <= size * size;
    return rc.w <= size && rc.h <= size;
}

// Welche Zutat in welche Zelle des 3x3-Gitters gehört (AIR = leer); formlose Rezepte füllen die Zellen des size x size-Bereichs der Reihe nach
// dmgOut (ab 1.73, optional): dmg der Zutat je Zelle (Kunststoff)
inline void recipeCells(const Recipe& rc, uint8_t out[9], int size = 3, uint16_t* dmgOut = nullptr) {
    for (int i = 0; i < 9; ++i) { out[i] = AIR; if (dmgOut) dmgOut[i] = 0; }
    if (rc.shapeless) {
        size_t n = 0;
        for (int r = 0; r < size && n < rc.list.size(); ++r)
            for (int c = 0; c < size && n < rc.list.size(); ++c) {
                if (dmgOut && n < rc.listDmg.size()) dmgOut[r * 3 + c] = rc.listDmg[n];
                out[r * 3 + c] = rc.list[n++];
            }
    } else {
        for (int r = 0; r < rc.h; ++r)
            for (int c = 0; c < rc.w; ++c) { out[r * 3 + c] = rc.cell[r * rc.w + c]; if (dmgOut) dmgOut[r * 3 + c] = rc.cellDmg[r * rc.w + c]; }
    }
}

// grid: 3x3 zeilenweise; size = 2 (Inventar) oder 3 (Werkbank). Das Muster darf irgendwo im Gitter liegen.
inline Stack matchRecipe(const Stack* grid, int size) {
    int minR = 9, maxR = -1, minC = 9, maxC = -1;
    std::vector<int> all;
    for (int r = 0; r < size; ++r)
        for (int c = 0; c < size; ++c) {
            const Stack& s = grid[r * 3 + c];
            if (s.empty()) continue;
            minR = std::min(minR, r); maxR = std::max(maxR, r);
            minC = std::min(minC, c); maxC = std::max(maxC, c);
            all.push_back(ingKey(s.type, s.dmg));  // ab 1.73 Kunststoff nach Form und Farbe
        }
    if (all.empty()) return Stack();
    int gw = maxC - minC + 1, gh = maxR - minR + 1;
    std::vector<int> sortedAll = all;
    std::sort(sortedAll.begin(), sortedAll.end());
    for (const Recipe& rc : recipes()) {
        bool ok = false;
        if (rc.shapeless) {
            std::vector<int> l;
            for (size_t i = 0; i < rc.list.size(); ++i) l.push_back(ingKey(rc.list[i], i < rc.listDmg.size() ? rc.listDmg[i] : 0));
            std::sort(l.begin(), l.end());
            ok = (l == sortedAll);
        } else if (rc.w == gw && rc.h == gh) {
            for (int mirror = 0; mirror < 2 && !ok; ++mirror) {
                bool m = true;
                for (int r = 0; r < gh && m; ++r)
                    for (int c = 0; c < gw && m; ++c) {
                        const int ci = r * rc.w + (mirror ? rc.w - 1 - c : c);
                        uint8_t want = rc.cell[ci];
                        const Stack& s = grid[(minR + r) * 3 + (minC + c)];
                        uint8_t have = s.empty() ? uint8_t(AIR) : s.type;
                        if (want == PLASTIC && have == PLASTIC && s.dmg != rc.cellDmg[ci]) { m = false; continue; }  // ab 1.73
                        // Rubinbretter und Rubinholz gehen überall, wo Bretter bzw. Holzstämme verlangt sind
                        // ab 1.49: alle Holzarten (normal, Rubin, Palme, Nadelholz) gehen für alles aus Holz
                        if (isPlanks(have) && want == PLANKS) have = PLANKS;
                        if (isLog(have) && want == WOOD) have = WOOD;
                        if (want != have) m = false;
                    }
                ok = m;
            }
        }
        if (ok) return Stack{rc.out, rc.n, rc.outDmg};
    }
    return Stack();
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
inline float fuelTime(uint8_t t) {  // Sekunden Brenndauer
    switch (t) {
        case COAL: return 80.f;
        case WOOD: case PLANKS: case RUBY_WOOD: case RUBY_PLANKS: case PALM_LOG: case PALM_PLANKS: case SPRUCE_LOG: case SPRUCE_PLANKS: case AZURE_LOG: case AZURE_PLANKS: case GOLD_LOG: case GOLD_PLANKS: return 15.f;
        case STICK: return 5.f;
        case OIL_BUCKET: return 1280.f;  // ab 1.69: 128 Stück (je 10 s), danach bleibt der leere Eimer liegen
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

struct Furnace {
    Stack in, fuel, out;
    float burn = 0.f, burnMax = 1.f, cook = 0.f;  // Rest der Brenndauer / Gesamt / Fortschritt (10 s je Stück)

    void update(float dt) {
        uint8_t res = in.empty() ? uint8_t(AIR) : smeltResult(in.type);
        bool can = res != AIR && (out.empty() || (out.type == res && out.count < stackMax(res)));
        if (burn <= 0.f && can && !fuel.empty() && fuelTime(fuel.type) > 0.f) {
            burn = burnMax = fuelTime(fuel.type);
            if (fuel.type == OIL_BUCKET) fuel = Stack{EMPTY_BUCKET, 1, 0};  // ab 1.69: der Eimer bleibt leer im Brennstoffplatz
            else if (--fuel.count == 0) fuel = Stack();
        }
        if (burn > 0.f) {
            burn = std::max(0.f, burn - dt);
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
inline void polymerUpdate(Furnace& f, float dt) {
    const Stack white{PLASTIC, uint8_t(POLY_OUT), plasticDmg(PF_GRANULATE, 0)};
    const bool can = !f.in.empty() && f.in.type == OIL_BUCKET &&
                     (f.out.empty() || (f.out.type == PLASTIC && f.out.dmg == white.dmg && int(f.out.count) + POLY_OUT <= stackMax(PLASTIC)));
    if (f.burn <= 0.f && can && !f.fuel.empty() && f.fuel.type == COAL) {  // je Eimer eine Kohle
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
        if ((st.type == FURNITURE || st.type == WOOD_DOOR) && st.dmg != r.outDmg) continue;  // ab 1.69: nur der Sägetisch (Möbel kommen aus dem Sägetisch); ab 1.71 Türen je Holzart
        if (isIndestructible(r.out)) continue;  // ab 1.71: Schattenteile zerlegt der Recycler weiterhin nicht
        if (st.type == PLASTIC && st.dmg != r.outDmg) continue;  // ab 1.73 Kunststoff je Form und Farbe
        if (recipeUsesDmg(r)) continue;                       // ab 1.73: Kunststoff zerlegt der Recycler nicht (Granulat lässt sich nicht trennen)
        out = RecycleOut();
        out.need = r.n;
        int cnt[256] = {0};
        if (r.shapeless) { for (uint8_t t : r.list) ++cnt[t]; }
        else for (int i = 0; i < r.w * r.h; ++i) if (r.cell[i] != AIR) ++cnt[r.cell[i]];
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
            if (!validType(uint8_t(t)) || t == BEDROCK) continue;
            Recipe r;
            r.shapeless = true;  // leere Zutatenliste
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
                for (int f = 0; f < PF_FORMS; ++f) for (int c = 0; c < PLASTIC_COLORS; ++c) { r.outDmg = plasticDmg(f, c); v.push_back(r); }
                continue;
            }
            if (t == WOOD_DOOR) {  // ab 1.71: Türen in allen Holzarten
                for (int w = 0; w < WOOD_TYPES; ++w) { r.outDmg = uint16_t(w); v.push_back(r); }
                continue;
            }
            v.push_back(r);
            if (isShaped(uint8_t(t)) && shapeAltMat(uint8_t(t)) != AIR && shapeAltMat(uint8_t(t)) != PLASTIC_B) { r.outDmg = 1; v.push_back(r); }  // (Kunststoff: eigener Stapel)  // ab 1.67 zweites Material (ab 1.70 auch Stufen)
            if (t == AZURITE_ORE) { r.outDmg = 1; v.push_back(r); }  // ab 1.68: Voltariterz (siehe isVoltOreStack)
        }
        return v;
    }();
    return R;
}
