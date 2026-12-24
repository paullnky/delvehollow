#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

enum Block : uint8_t { AIR = 0, GRASS, DIRT, STONE, SAND, WOOD, LEAVES, WATER,
             COAL_ORE, IRON_ORE, GOLD_ORE, DIAMOND_ORE, SNOW,
             PLANKS, COBBLE, CRAFTING_TABLE, FURNACE, SANDSTONE, CACTUS, GLASS, CHEST, TORCH, GRAVEL, BEDROCK, SAPLING,
             LAVA,                                  // Lava-Quelle (füllt Höhlen unter y = 10)
             LAVA_FLOW1, LAVA_FLOW2, LAVA_FLOW3,    // fließende Lava: 1 = direkt an der Quelle bzw. fallend, 3 = äußerster Rand
             RUST_SAPLING,                          // ab 1.89 Rostholz-Setzling (bis 1.88 Obsidianit-Erz, alte Spielstände: Feueropal-Erz)
             // Treppen (Richtung ab 1.53 im Blockzustand); die IDs der früheren gedrehten Treppen tragen ab 1.53 Stufen (halbe Blöcke)
             PLANK_STAIRS, PLANK_SLAB, RUBY_PLANK_SLAB, PALM_PLANK_SLAB,
             STONE_STAIRS, SPRUCE_PLANK_SLAB, AZURE_PLANK_SLAB, STONE_SLAB,
             COBBLE_STAIRS, COBBLE_SLAB, SANDSTONE_SLAB, SERPENTINITE_SLAB,
             LADDER, LADDER_E, LADDER_S, LADDER_W,  // Leiter, hängt an einer Wand: 0 Wand im Norden (-Z), 1 Osten, 2 Süden, 3 Westen
             RUST_LOG,                              // ab 1.89 Rostholzstamm (bis 1.88 verbrannte Erde der Ascheöde)
             RUST_PLANKS,                           // ab 1.89 Rostholzbretter (bis 1.88 verbrannter Busch)
             GLASIT_ORE,                            // Glasit-Erz: nur unter der Wüste
             FROSTIUM_ORE,                          // Frostium-Erz: nur unter dem Schneebiom (Tundra)
             TORCH_N, TORCH_E, TORCH_S, TORCH_W,    // Fackel an der Wand: 0 Wand im Norden (-Z), 1 Osten, 2 Süden, 3 Westen
             JELLY_BLOCK,                           // ab 1.63 Geleeblock (halbdurchsichtig, federnd); die ID war bis 1.24 der Eisenblock
             ANVIL,                                 // Amboss: kombiniert Rüstungsteile
             RESPAWN_CORE,                          // Respawnkern: Wiederbelebungspunkt (Sockel + Säule mit Kristall)
             GRAVE,                                 // Grabstein: entsteht beim Tod, enthält die Sachen des Spielers
             FURNACE_LIT,                           // brennender Ofen (Feuer in der Öffnung, leuchtet); im Inventar nur FURNACE
             RUBY_WOOD, RUBY_LEAVES, RUBY_PLANKS,   // Rubinwald (ab 1.33): Stamm mit fast schwarzer Rinde und rotem Holz, rotes Laub, rote Bretter
             RUBY_ORE,                              // Rubinerz: nur unter dem Rubinwald
             RUBY_SAPLING,                          // Rubin-Setzling (aus Rubinlaub), wächst zu einem Rubinbaum
             BLOCK_COUNT };
static_assert(BLOCK_COUNT <= 64, "Block-IDs müssen unter den Item-IDs bleiben");
// Unter 64 ist kein Platz mehr: weitere Blöcke liegen oberhalb der Türen (200..215), ab 216 (ab 1.35)
constexpr uint8_t RUBY_STAIRS = 216;  // Rubinholz-Treppe (217..219 waren bis 1.52 ihre gedrehten Zustände, ab 1.53 Stufen)
constexpr uint8_t GNEISS_SLAB = 217, FLUORITE_SLAB = 218, RHYOLITE_SLAB = 219;
constexpr uint8_t COTTON_LOWER = 220, COTTON_UPPER = 221;  // Baumwollpflanze (2 Blöcke hoch)
constexpr uint8_t COTTON_SPROUT = 222;                     // frisch gesäte Baumwolle (wächst in 5 Minuten zur Pflanze)
// ab 1.38: Werkbank und Recycler zeigen ihre Vorderseite zum Spieler (4 Richtungen: 0 Norden/-Z, 1 Osten, 2 Süden, 3 Westen).
// ab 1.60 steht die Richtung im Blockzustand (1 + Richtung; 0 = alte Lage: Werkbank nach Süden, Recycler nach Norden).
// Bis 1.59 hatte jede Richtung eine eigene ID (Werkbank 223..226, Recycler 227..230); alte Spielstände werden beim Laden
// umgerechnet (legacyOriented). Die frei gewordenen IDs tragen ab 1.60 das Goldholz und das gelbe Gras.
constexpr uint8_t RECYCLER = 227;       // das Item und der Block
constexpr uint8_t EXTRA_FIRST = 216, EXTRA_LAST = 230;
// ab 1.60: Goldholz (fliegende Inseln) und gelbes Gras
constexpr uint8_t GOLD_LOG = 223, GOLD_LEAVES = 224, GOLD_PLANKS = 225, GOLD_SAPLING = 226;
constexpr uint8_t GOLD_STAIRS = 228, GOLD_PLANK_SLAB = 229, YELLOW_GRASS = 230;
// ab 1.75 Höhlen-Update (nur in der Welt, auf IDs, die sonst nur Gegenstände sind; 118 bleibt der Polymerisator):
// Pilzhöhle: violettes Gras (auf Erde, breitet sich aus), hohes violettes Gras, Großpilz-Stiel und -Hut, kleiner Leuchtpilz,
// violette Ranken (hängen von der Decke); Spinnenhöhle: Spinnwebe und Eiersack; dazu Buntglas (Farbe in Bit 4-7 des Zustands).
// Hohes violettes Gras ist Wildgras (255) auf violettem Gras: es nimmt wie sonst die Farbe des Grases darunter an.
constexpr uint8_t VIOLET_GRASS_B = 117, MUSH_STEM_B = 120, MUSH_CAP_B = 121, MUSHROOM_B = 122,
                  COBWEB_B = 123, EGG_SAC_B = 124, DGLASS_B = 125, VIOLET_VINE_B = 126;
inline bool isCaveBlock175(uint8_t b) { return b == 117 || (b >= 120 && b <= 126); }
// ab 1.76 Zerkleinerer (auf der Gegenstands-ID 119): Richtung in Bit 0-1 des Zustands, Bit 2 = in Betrieb (wie der Polymerisator)
constexpr uint8_t CRUSHER_B = 119;
// ab 1.78 Gemüsepflanze (auf der Gegenstands-ID 127): Sorte in Bit 0-2 (Brokkoli, Bohnen, Blumenkohl, Karotte, Tomate),
// Wachstum in Bit 3-4 (0 Spross, 1 jung, 2 reif)
constexpr uint8_t VEG_B = 127;
// ab 1.81 Schwefeltiefe (auf den Gegenstands-IDs der Rubinwerkzeuge und des Rubinhelms 133..137, die nie in der Welt liegen):
// Basalt (Zustand 1 = mit Schwefelkruste), Basaltziegel, Schwefelnebel (das Schwefelloch, Tor in die Schwefeltiefe),
// Schwefelsud (giftige grüne Flüssigkeit, fließt wie Wasser, Zustand = Fließstufe) und Schwefelkristall (leuchtet gelbgrün)
constexpr uint8_t BASALT_B = 133, BASALT_BRICK_B = 134, SULFUR_MIST_B = 135, SUD = 136, SULFUR_CRYSTAL_B = 137, BLEACH_SALT_B = 138;  // 138: Bleichsalz aus 1.81 (wird beim Laden zu Salz, ID 156)
constexpr uint8_t BASALT_CRUST = 1;  // nur in 1.81: Basalt mit Schwefelkruste (wird beim Laden zu Basalt)
// ab 1.82 (auf den Gegenstands-IDs Rubinleggings 139, Chitin 140 und Chitinverband 141): Schwefelblock, Schwefelziegel, Schwefelfackel
// (Zustand der Fackel: 0 stehend, 1..4 an der Wand im Norden, Osten, Süden, Westen; leuchtet hellgrün)
constexpr uint8_t SULFUR_BLOCK_B = 139, SULFUR_BRICK_B = 140, SULFUR_TORCH_B = 141;
constexpr uint8_t SNOW_BLOCK_B = 142;  // ab 1.84 Schneeblock aus reinem Schnee (dazu die Schneestufe als zweites Material der Holzstufe)
// ab 2.33 Rhodochrosit und seine Ziegel (nur in der Welt, auf den IDs des Bleichsalzes aus 1.81 und des Kaktus bis 1.47; beide
// werden beim Laden alter Spielstände vorher umgewandelt). Im Inventar sind es XITEM-Sorten (XI_RHODO..). Treppen und Stufen
// liegen auf den IDs des Blauschiefers, mit RHODO_NIBBLE in Bit 4-7 des Zustands (wie die Farbe der Kunststofftreppe).
constexpr uint8_t RHODO_B = 138, RHODO_BRICKS_B = 18;
constexpr int RHODO_NIBBLE = 0x10;
static_assert(RHODO_BRICKS_B == CACTUS, "ID der Rhodochrositziegel");
inline bool isSulfurBlock181(uint8_t b) { return (b >= BASALT_B && b <= BLEACH_SALT_B) || (b >= SULFUR_BLOCK_B && b <= SULFUR_TORCH_B); }
// ab 1.82 Schwefelkristall: Zustand = Fläche, an der er wächst (0 Boden, 1 Decke, 2..5 Wand im Norden, Osten, Süden, Westen)
inline int crystalFace(int meta) { return std::min(5, meta & 7); }
constexpr uint8_t GRASS_GREEN = 2;  // ab 1.85 Blockzustand von Gras: gesetzt oder gesät, bleibt auch im Rubin- und Azurwald grün
constexpr uint8_t DIRT_WET = 1;  // ab 1.80 Blockzustand der Erde: gegossen oder beregnet (Beet, Gemüse wächst 30 % schneller)
inline int vegCropOf(uint8_t meta) { return std::min(4, meta & 7); }
inline int vegStageOf(uint8_t meta) { return std::min(2, (meta >> 3) & 3); }
inline uint8_t vegMeta(int crop, int stage) { return uint8_t((crop & 7) | ((stage & 3) << 3)); }
static_assert(CRAFTING_TABLE == 15, "Werkbank-ID");
inline bool isCraftTable(uint8_t b) { return b == 15 /* CRAFTING_TABLE */; }
inline bool isRecycler(uint8_t b) { return b == RECYCLER; }
inline bool legacyOriented(uint8_t b, uint8_t& base, uint8_t& meta) {  // nur für Spielstände bis 1.59
    if (b >= 223 && b <= 226) { base = 15; meta = uint8_t(1 + (b - 223)); return true; }
    if (b >= 228 && b <= 230) { base = RECYCLER; meta = uint8_t(1 + (b - 227)); return true; }
    return false;
}
// ab 1.41 auch die Truhe: alte Truhen (CHEST) zeigen nach Süden, gesetzt wird CHEST_DIR + Richtung (247..250)
constexpr uint8_t CHEST_DIR = 247;
inline bool isChest(uint8_t b) { return b == 20 /* CHEST */ || (b >= CHEST_DIR && b < CHEST_DIR + 4); }
inline bool isOriented(uint8_t b) { return isCraftTable(b) || isRecycler(b) || isChest(b); }
inline int frontDir(uint8_t b, int meta = 0) {
    if (b == 20) return 2;
    if (isChest(b)) return b - CHEST_DIR;
    if (isRecycler(b)) return meta ? (meta - 1) & 3 : 0;
    return meta ? (meta - 1) & 3 : 2;  // Werkbank
}
// Fläche (0:+X 1:-X 4:+Z 5:-Z) einer Seite relativ zur Vorderseite: rel 0 vorne, 1 rechts (vom Block aus), 2 hinten, 3 links
inline int orientedFace(uint8_t b, int rel, int meta = 0) { static const int DF[4] = {5, 0, 4, 1}; return DF[(frontDir(b, meta) + rel) & 3]; }
inline bool isCotton(uint8_t b) { return b == COTTON_LOWER || b == COTTON_UPPER; }
// ab 1.48: Palme (Oasen in der Wüste). Der Kaktus (CACTUS) ist entfernt; seine ID bleibt frei, er verschwindet beim Laden.
constexpr uint8_t PALM_LOG = 251, PALM_LEAVES = 252;
// ab 1.49: weitere Holzarten im freien Bereich 180..193 (zwischen den Items und den Türen):
// Palmenbretter, Palmenholztreppe (4 Richtungen), Palmen-Setzling; Nadelholz: Stamm, Blätter, Bretter, Treppe (4), Setzling
constexpr uint8_t PALM_PLANKS = 180, PALM_STAIRS = 181, PALM_SAPLING = 185;
constexpr uint8_t RHYOLITE_BRICK_SLAB = 182, LIMONITE_BRICK_SLAB = 183, MARBLE_BRICK_SLAB = 184;  // ab 1.53 (vorher gedrehte Palmentreppe)
constexpr uint8_t SPRUCE_LOG = 186, SPRUCE_LEAVES = 187, SPRUCE_PLANKS = 188, SPRUCE_STAIRS = 189, SPRUCE_SAPLING = 193;
constexpr uint8_t BLUESCHIST_BRICK_SLAB = 190;  // ab 1.53
// ab 1.54: Phantomfackel (Lage im Blockzustand: 0 stehend, 1..4 an der Wand N/O/S/W) und Phantomtruhe (Vorderseite im Zustand);
// ab 1.62: 255 = Wildgras (Form und Farbe kommen aus Lage und Untergrund)
constexpr uint8_t WILD_GRASS = 255;
constexpr uint8_t PHANTOM_TORCH = 191, PHANTOM_CHEST = 192;
// ab 1.50: Gesteine Serpentinit und Gneis, ihre Ziegel und Ziegeltreppen (je 4 Richtungen) auf 168..179
constexpr uint8_t SERPENTINITE = 168, GNEISS = 169, SERP_BRICKS = 170, GNEISS_BRICKS = 171;
constexpr uint8_t SERP_STAIRS = 172, GNEISS_STAIRS = 176;
constexpr uint8_t LIMONITE_SLAB = 173, MARBLE_SLAB = 174, BLUESCHIST_SLAB = 175;  // ab 1.53 (vorher gedrehte Serpentinittreppe)
constexpr uint8_t SERP_BRICK_SLAB = 177, GNEISS_BRICK_SLAB = 178, FLUORITE_BRICK_SLAB = 179;  // ab 1.53 (vorher gedrehte Gneistreppe)
// ab 1.51: fünf weitere Gesteine (Fluorit, Rhyolith, Limonit, weißer Marmor, Blauschiefer), ihre Ziegel und Treppen (Grundform)
constexpr uint8_t FLUORITE = 153, RHYOLITE = 154, LIMONITE = 155, MARBLE = 156, BLUESCHIST = 157;
constexpr uint8_t FLUORITE_BRICKS = 158, RHYOLITE_BRICKS = 159, LIMONITE_BRICKS = 160, MARBLE_BRICKS = 161, BLUESCHIST_BRICKS = 162;
constexpr uint8_t FLUORITE_STAIRS = 163, RHYOLITE_STAIRS = 164, LIMONITE_STAIRS = 165, MARBLE_STAIRS = 166, BLUESCHIST_STAIRS = 167;
constexpr uint8_t EXTRA2_FIRST = 153, EXTRA2_LAST = 193;
// ab 1.52: Azurwald (Holz, Blätter, Bretter, Treppe, Setzling) und gesätes Rubin-/Azurgras auf den letzten freien IDs
constexpr uint8_t AZURE_LOG = 194, AZURE_LEAVES = 195, AZURE_PLANKS = 196, AZURE_STAIRS = 197, AZURE_SAPLING = 198;
// ab 1.89 Rosthain: Laub und Feueropal-Erz liegen nur in der Welt (nie im Inventar) und nutzen IDs, die als Block frei waren
// (130 und 131 sind im Inventar Giftflasche und Rubin)
constexpr uint8_t RUST_LEAVES = 130, FIRE_OPAL_ORE = 131;
// ab 1.90 Rostgrasblock (gesät aus Rostgrassamen; das natürliche Gras im Rosthain bleibt GRASS und wird nach Biom gefärbt).
// Nur in der Welt (als Gegenstand trägt die ID 150 die Bernsteinkette); im Inventar ist er XITEM XI_RUST_GRASS
constexpr uint8_t RUST_GRASS = 150;
constexpr uint8_t RUBY_GRASS = 199, AZURE_GRASS = 253;
constexpr uint8_t AZURITE_ORE = 254;  // ab 1.52: Azuriterz, nur unter dem Azurwald  // eigene Grasblöcke (aus Grassamen); natürliches Gras ist GRASS, gefärbt je Biom
inline bool isGrassB(uint8_t b) { return b == GRASS || b == RUBY_GRASS || b == AZURE_GRASS || b == YELLOW_GRASS || b == 117 /* ab 1.75 VIOLET_GRASS_B */ || b == RUST_GRASS /* ab 1.90 */; }
// Holzarten zusammengefasst: normal und Rubin verhalten sich gleich (Abbau, Laubzerfall, Licht, Kollision)
inline bool isLeaves(uint8_t b) { return b == LEAVES || b == RUBY_LEAVES || b == PALM_LEAVES || b == SPRUCE_LEAVES || b == AZURE_LEAVES || b == GOLD_LEAVES || b == RUST_LEAVES; }
// ab 1.73: Zustand Bit 4 eines Stamms = vom Spieler gesetzt (Bit 0-1: Achse). Nur gewachsene Stämme fällt das Spiel als ganzen Baum.
constexpr int LOG_PLACED_BIT = 16;
inline bool isLog(uint8_t b) { return b == WOOD || b == RUBY_WOOD || b == PALM_LOG || b == SPRUCE_LOG || b == AZURE_LOG || b == GOLD_LOG || b == RUST_LOG; }
// Bretter aller Holzarten (für Rezepte gleichwertig, ab 1.49)
inline bool isPlanks(uint8_t b) { return b == PLANKS || b == RUBY_PLANKS || b == PALM_PLANKS || b == SPRUCE_PLANKS || b == AZURE_PLANKS || b == GOLD_PLANKS || b == RUST_PLANKS; }
inline bool isSaplingB(uint8_t b) { return b == SAPLING || b == RUBY_SAPLING || b == COTTON_SPROUT || b == PALM_SAPLING || b == SPRUCE_SAPLING || b == AZURE_SAPLING || b == GOLD_SAPLING || b == RUST_SAPLING; }  // wächst mit der Zeit
// Pflanzen aus zwei gekreuzten Flächen (durchlässig, nicht fest): Setzlinge, Baumwolle, verbrannter Busch
inline bool isCrossPlant(uint8_t b) { return isSaplingB(b) || isCotton(b) || b == 255 /* WILD_GRASS */ ||
                                            b == MUSHROOM_B || b == COBWEB_B || b == VIOLET_VINE_B || b == VEG_B || b == SULFUR_CRYSTAL_B; }  // ab 1.75 Höhlenpflanzen, ab 1.78 Gemüse, ab 1.81 Schwefelkristall

// Holztür: braucht 16 Zustände (unten/oben, offen/zu, 4 Richtungen) und liegt deshalb oberhalb der Items (200..215);
// im Inventar gibt es nur das Item WOOD_DOOR.
// Ab 1.39 zusätzlich 16 Zustände mit dem Scharnier auf der anderen Seite (231..246).
constexpr uint8_t DOOR_BASE = 200, DOOR_BASE_B = 231;
inline bool isDoor(uint8_t b) { return (b >= DOOR_BASE && b < DOOR_BASE + 16) || (b >= DOOR_BASE_B && b < DOOR_BASE_B + 16); }
inline bool doorHingeB(uint8_t b) { return b >= DOOR_BASE_B; }  // Scharnier "B": Tür öffnet zur anderen Seite
inline int doorBits(uint8_t b) { return b - (doorHingeB(b) ? DOOR_BASE_B : DOOR_BASE); }
inline bool doorUpper(uint8_t b) { return (doorBits(b) & 8) != 0; }
inline bool doorOpen(uint8_t b) { return (doorBits(b) & 4) != 0; }
inline int doorFacing(uint8_t b) { return doorBits(b) & 3; }  // Seite der geschlossenen Tür: 0 Norden (-Z), 1 Osten, 2 Süden, 3 Westen
inline uint8_t makeDoor(int facing, bool open, bool upper, bool hingeB = false) {
    return uint8_t((hingeB ? DOOR_BASE_B : DOOR_BASE) + (upper ? 8 : 0) + (open ? 4 : 0) + (facing & 3));
}
// Scharnier sitzt geschlossen am Ende der Platte in Richtung facing+1 (A) bzw. facing+3 (B); offen dreht die Platte dorthin
inline int doorHingeSide(uint8_t b) { return (doorFacing(b) + (doorHingeB(b) ? 3 : 1)) % 4; }
inline int doorSide(uint8_t b) { return doorOpen(b) ? doorHingeSide(b) : doorFacing(b); }  // offen: um die Angel gedreht
// Richtung, in die das Scharnier-Ende der Platte zeigt (geschlossen: zur Scharnierseite, offen: zurück zur alten Seite)
inline int doorHingeDir(uint8_t b) { return doorOpen(b) ? doorFacing(b) : doorHingeSide(b); }
// ab 1.59: Zaun, Zauntor und Glasscheibe auf IDs, die nie Blöcke waren (116 Goldschwert, 128/129 Pinguinfleisch aus 1.29;
// beide verschwinden bzw. werden seit Langem beim Laden umgewandelt). Im Inventar sind es dieselben IDs.
// Zauntor, Zustand: Bit 0-1 Richtung, in die es aufschwingt (0 Norden/-Z, 1 Osten, 2 Süden, 3 Westen), Bit 2 offen.
// Geschlossen liegt die Platte quer zu dieser Richtung (Richtung N/S: Platte entlang X).
// Glasscheibe, Zustand: Bit 0 Achse, wenn sie mit nichts verbunden ist (0 entlang X, 1 entlang Z).
constexpr uint8_t GLASS_PANE = 116, FENCE = 128, FENCE_GATE = 129;
inline bool isFence(uint8_t b) { return b == FENCE; }
inline bool isGate(uint8_t b) { return b == FENCE_GATE; }
// ab 1.69: weitere Welt-Blöcke auf IDs, die sonst nur Gegenstände tragen (64..105; Gegenstände liegen nie in der Welt):
// Möbel (6 Arten x 6 Holzarten), Sägetisch, freie Glasscheiben (4 IDs) und Erdöl. Der Blockzustand hat nur 4 Bit.
constexpr int FURN_KINDS = 6, WOOD_TYPES = 7;   // Stuhl, Tisch, Kommode, Hocker, Bank, Couch; Eiche, Rubin, Palme, Nadelholz, Azur, Gold, ab 1.90 Rost
constexpr int FURN_WOOD_STRIDE = 6;              // die Möbel-IDs 64..99 tragen die ersten sechs Holzarten (Art * 6 + Holz)
constexpr int WOOD_RUST = 6;                     // ab 1.90 Rostholz: Möbel auf eigenen IDs (RW_FURN), Tür und Floß wie die anderen
enum FurnKind : int { FK_CHAIR = 0, FK_TABLE, FK_DRESSER, FK_STOOL, FK_BENCH, FK_COUCH, FK_SAWTABLE };
constexpr uint8_t FURN_FIRST = 64, FURN_LAST = 99, SAWTABLE_B = 100;
constexpr uint8_t PANE_FREE_FIRST = 101, PANE_FREE_LAST = 104, OIL = 105;
// ab 1.70 Steinziegel (nur in der Welt; im Inventar Gegenstand 220, als Treppe/Stufe das zweite Material von Bruchsteintreppe/-stufe)
constexpr uint8_t STONE_BRICKS_B = 106;
// ab 1.72 Schneeziegel (nur in der Welt; im Inventar Gegenstand 221, als Treppe/Stufe das zweite Material von Brettertreppe/Steinstufe)
constexpr uint8_t SNOW_BRICKS_B = 107;
// ab 1.73 Kunststoff (nur in der Welt, auf Gegenstands-IDs): Möbel aus Kunststoff (108..113, je Art eine ID), Kunststoffblock (114),
// Polymerisator (118). Die Farbe (0..13) steht in Bit 4-7 des Zustands. Kunststofftreppe und -stufe sind das zweite Material
// der Goldholztreppe bzw. -stufe (Zustand mit Bit 2 bzw. 3, dazu die Farbe).
// Polymerisator, Zustand: Bit 0-1 Vorderseite (0 Norden/-Z, 1 Osten, 2 Süden, 3 Westen), Bit 2 in Betrieb
constexpr uint8_t PFURN_FIRST = 108, PFURN_LAST = 113, PLASTIC_B = 114, POLY_B = 118;
// ab 1.74 Kunststofflampe (nur in der Welt, auf der Gegenstands-ID 115): ganzer Block, leuchtet in ihrer Farbe (Bit 4-7 des Zustands);
// Bit 0: bis 1.74 Phantomlampe (ab 1.75 ohne Bedeutung)
// Kunststoffscheiben (ab 1.75 Buntglasscheiben) sind freie Scheiben (PANE_FREE_*) mit Material im oberen Halbbyte des Zustands: 0 Glas, 1..14 Kunststoff (Farbe + 1).
constexpr uint8_t PLAMP_B = 115;
inline bool isPlasticLamp(uint8_t b) { return b == PLAMP_B; }
inline bool lampPhantom(int meta) { return (meta & 1) != 0; }  // nur bis 1.74 gesetzt; ab 1.75 sieht und leuchtet jede Lampe gleich
constexpr int LAMP_LIGHTS = 28;  // Lichtfarben: 0..13 Kunststofflampe (ab 1.75 auch die alten Phantomlampen), 14 Leuchtpilz, Rest frei
inline int lampLightIndex(int meta) { return (meta >> 4) & 15; }
inline bool isPlasticFurn(uint8_t b) { return b >= PFURN_FIRST && b <= PFURN_LAST; }
inline int plasticColorOf(int meta) { return (meta >> 4) & 15; }
// ab 1.90 Rostholzmöbel: je Art eine eigene ID (nur in der Welt; als Gegenstände tragen diese IDs Rubinspitzhacke, Garn,
// Baumwollsamen, Rucksack, Angel und Bernstein)
inline const uint8_t* rwFurnIds() { static const uint8_t I[FURN_KINDS] = {132, 143, 144, 145, 146, 147}; return I; }
inline int rwFurnKind(uint8_t b) { if (b != 132 && (b < 143 || b > 147)) return -1; return b == 132 ? 0 : b - 142; }
inline bool isFurnB(uint8_t b) { return (b >= FURN_FIRST && b <= FURN_LAST) || isPlasticFurn(b) || rwFurnKind(b) >= 0; }
inline int furnKind(uint8_t b) { if (const int k = rwFurnKind(b); k >= 0) return k; return isPlasticFurn(b) ? b - PFURN_FIRST : (b - FURN_FIRST) / FURN_WOOD_STRIDE; }
inline int furnWood(uint8_t b) { if (rwFurnKind(b) >= 0) return WOOD_RUST; return isPlasticFurn(b) ? 0 : (b - FURN_FIRST) % FURN_WOOD_STRIDE; }
inline uint8_t furnBlock(int kind, int wood) { return wood == WOOD_RUST ? rwFurnIds()[kind] : uint8_t(FURN_FIRST + kind * FURN_WOOD_STRIDE + wood); }
// Zustand der Möbel: Bit 0-1 Richtung (Vorderseite: 0 Norden/-Z, 1 Osten, 2 Süden, 3 Westen), Bit 2: rechte Hälfte (Bank, Couch)
inline int furnFacing(int meta) { return meta & 3; }
inline bool furnRight(int meta) { return (meta & 4) != 0; }
inline bool isSeat(uint8_t b) { if (!isFurnB(b)) return false; const int k = furnKind(b); return k == FK_CHAIR || k == FK_STOOL || k == FK_BENCH || k == FK_COUCH; }
inline bool isWideFurn(uint8_t b) { if (!isFurnB(b)) return false; const int k = furnKind(b); return k == FK_BENCH || k == FK_COUCH || k == FK_DRESSER; }  // ab 1.70 auch die Kommode
inline bool furnTop(uint8_t b) { return isFurnB(b) && (furnKind(b) == FK_TABLE || furnKind(b) == FK_DRESSER); }  // Fackel darauf möglich
inline bool isFurniture(uint8_t b) { return isFurnB(b) || b == SAWTABLE_B; }
// freie Glasscheiben: ID = PANE_FREE_FIRST + (Mitte entlang X ? 1 : 0) + (Mitte entlang Z ? 2 : 0), Zustand = Ränder (N, O, S, W)
inline bool isFreePane(uint8_t b) { return b >= PANE_FREE_FIRST && b <= PANE_FREE_LAST; }
inline int paneMat(int meta) { return (meta >> 4) & 15; }  // ab 1.74: 0 Glas, sonst Kunststoff der Farbe paneMat - 1
constexpr int PANE_MAT_BARS = 15;  // ab 1.87 Metallgitter: freie Scheibe aus Eisenstäben (die Kunststofffarben enden bei 14)
inline bool isBarsPane(uint8_t b, int meta) { return isFreePane(b) && paneMat(meta) == PANE_MAT_BARS; }
inline bool isPane(uint8_t b) { return b == GLASS_PANE || isFreePane(b); }
inline bool isConnBlock(uint8_t b) { return b == FENCE || b == FENCE_GATE || isPane(b); }  // dünne, verbindende Blöcke
inline bool isOil(uint8_t b) { return b == OIL; }
inline bool gateOpen(int meta) { return (meta & 4) != 0; }
inline int gateFacing(int meta) { return meta & 3; }
inline bool gateAlongX(int meta) { return (meta & 1) == 0; }  // geschlossene Platte entlang X (verbindet nach Osten/Westen)
// ab 1.67: zwei Blöcke auf IDs, die sonst nur Gegenstände sind (148 Fisch, 149 gebratener Fisch liegen nie in der Welt):
// Voltariterz (nur auf den fliegenden Inseln) und ein geworfener, leuchtender Leuchtstab (liegt am Boden, verschwindet nach 5 Minuten)
constexpr uint8_t GLOWSTICK_B = 148, VOLTARITE_ORE = 149;
inline bool isStairs(uint8_t b);
inline bool isSlab(uint8_t b);
inline bool isGlassShape(uint8_t b);
inline bool validBlockId(uint8_t b) { return (b < BLOCK_COUNT || b == RUST_LEAVES || b == FIRE_OPAL_ORE /* ab 1.89 */ || b == RUST_GRASS /* ab 1.90 */ || rwFurnKind(b) >= 0 /* ab 1.90 Rostholzmöbel */ || isDoor(b) || (b >= EXTRA_FIRST && b <= EXTRA_LAST) || (b >= 247 && b <= 252) || (b >= EXTRA2_FIRST && b <= 199) || b == AZURE_GRASS || b == AZURITE_ORE || isConnBlock(b) || b == 255 /* ab 1.62 Wildgras */ || b == GLOWSTICK_B || b == VOLTARITE_ORE || (b >= FURN_FIRST && b <= SNOW_BRICKS_B) || (b >= PFURN_FIRST && b <= PLASTIC_B) || b == POLY_B || b == PLAMP_B || isCaveBlock175(b) || b == CRUSHER_B || b == VEG_B || isSulfurBlock181(b) || b == SNOW_BLOCK_B || isGlassShape(b) /* ab 1.93 */) ; }

inline bool isLava(uint8_t b) { return b >= LAVA && b <= LAVA_FLOW3; }
inline int lavaLevel(uint8_t b) { return b - LAVA; }  // 0 = Quelle, 1..3 = fließend
// Flüssigkeiten: man läuft hindurch, sie sind nicht anwählbar
inline bool isLiquid(uint8_t b) { return b == WATER || isLava(b) || b == OIL || b == SUD; }  // ab 1.69 auch Erdöl, ab 1.81 Schwefelsud
inline bool isWaterLike(uint8_t b) { return b == WATER || b == OIL || b == SUD; }  // ab 1.69: schwimmen, halbdurchsichtig gezeichnet
inline bool isFlowLiquid(uint8_t b) { return b == WATER || b == OIL || b == SUD; }  // ab 1.81: fließt mit Fließstufe im Zustand
#ifdef DVH_OKTA
// Stumpfhollow (Versuch, siehe Okta.h): Chunks näher als so viele Chunks am Spieler werden aus abgestumpften Oktaedern gebaut
// (1 = nur der eigene Chunk, 0 = keiner: alles Würfel), fernere aus Würfeln wie im Spiel. Von weitem ist der Unterschied nicht
// zu sehen, und Oktaeder brauchen rund zehnmal so viele Dreiecke.
inline std::atomic<int> g_oktaR{4};
inline bool (*g_oktaShaped)(uint8_t) = nullptr;  // welche Blöcke als Oktaeder gezeichnet werden (gesetzt in Mesher.h)
#endif

// ---------- Treppen und Stufen ----------
// Ab 1.53 hat jeder Block zusätzlich 4 Bit Zustand (Chunk::getMeta). Treppen und Stufen brauchen dadurch nur noch eine
// ID je Material; die Lage steht im Zustand.
// Treppe = untere Hälfte (ganze Fläche) + obere Hälfte auf der "hohen" Seite.
// Richtung (Zustand): 0 = hohe Seite nach Norden (-Z), 1 = Osten (+X), 2 = Süden (+Z), 3 = Westen (-X).
// Stufe (halber Block) liegt an einer der sechs Seiten (Zustand): 0 unten, 1 oben, 2 Norden (-Z), 3 Osten (+X), 4 Süden (+Z), 5 Westen (-X).
// ab 1.93 Glastreppe und Glasstufe: nur in der Welt, auf den Gegenstands-IDs 151 und 152 (goldenes Kreuz und Kreuzkette, die nie
// in der Welt liegen). Ohne zweites Material Glas, mit zweitem Material Buntglas (Farbe in Bit 4-7 wie bei der Kunststofftreppe).
// Im Inventar sind es XITEM-Sorten (XI_GSTAIRS0.., XI_GSLAB0..). Gegenstands-Abfragen nutzen isStairItem/isSlabItem/isShapedItem,
// damit Kreuz und Kreuzkette keine Treppe bzw. Stufe werden.
constexpr uint8_t GLASS_STAIRS_B = 151, GLASS_SLAB_B = 152;
inline bool isGlassShape(uint8_t b) { return b == GLASS_STAIRS_B || b == GLASS_SLAB_B; }
struct ShapeFam { uint8_t id; uint8_t mat; };
inline const ShapeFam* stairFams(int& n) {
    static const ShapeFam F[] = {
        {PLANK_STAIRS, PLANKS}, {STONE_STAIRS, STONE}, {COBBLE_STAIRS, COBBLE}, {RUBY_STAIRS, RUBY_PLANKS},
        {PALM_STAIRS, PALM_PLANKS}, {SPRUCE_STAIRS, SPRUCE_PLANKS}, {SERP_STAIRS, SERP_BRICKS}, {GNEISS_STAIRS, GNEISS_BRICKS},
        {FLUORITE_STAIRS, FLUORITE_BRICKS}, {RHYOLITE_STAIRS, RHYOLITE_BRICKS}, {LIMONITE_STAIRS, LIMONITE_BRICKS},
        {MARBLE_STAIRS, MARBLE_BRICKS}, {BLUESCHIST_STAIRS, BLUESCHIST_BRICKS}, {AZURE_STAIRS, AZURE_PLANKS}, {GOLD_STAIRS, GOLD_PLANKS},
        {GLASS_STAIRS_B, GLASS},  // ab 1.93
    };
    n = int(sizeof(F) / sizeof(F[0]));
    return F;
}
inline const ShapeFam* slabFams(int& n) {  // ab 1.53: Stufen aus Brettern, Steinen und Ziegeln
    static const ShapeFam F[] = {
        {PLANK_SLAB, PLANKS}, {RUBY_PLANK_SLAB, RUBY_PLANKS}, {PALM_PLANK_SLAB, PALM_PLANKS}, {SPRUCE_PLANK_SLAB, SPRUCE_PLANKS},
        {AZURE_PLANK_SLAB, AZURE_PLANKS}, {GOLD_PLANK_SLAB, GOLD_PLANKS},
        {STONE_SLAB, STONE}, {COBBLE_SLAB, COBBLE}, {SANDSTONE_SLAB, SANDSTONE}, {SERPENTINITE_SLAB, SERPENTINITE}, {GNEISS_SLAB, GNEISS},
        {FLUORITE_SLAB, FLUORITE}, {RHYOLITE_SLAB, RHYOLITE}, {LIMONITE_SLAB, LIMONITE}, {MARBLE_SLAB, MARBLE}, {BLUESCHIST_SLAB, BLUESCHIST},
        {SERP_BRICK_SLAB, SERP_BRICKS}, {GNEISS_BRICK_SLAB, GNEISS_BRICKS}, {FLUORITE_BRICK_SLAB, FLUORITE_BRICKS},
        {RHYOLITE_BRICK_SLAB, RHYOLITE_BRICKS}, {LIMONITE_BRICK_SLAB, LIMONITE_BRICKS}, {MARBLE_BRICK_SLAB, MARBLE_BRICKS},
        {BLUESCHIST_BRICK_SLAB, BLUESCHIST_BRICKS},
        {GLASS_SLAB_B, GLASS},  // ab 1.93 (steht hinten: slabOf(GLASS) liefert sie nur, wenn keine andere passt)
    };
    n = int(sizeof(F) / sizeof(F[0]));
    return F;
}
struct ShapeTab { int8_t stair[256]; int8_t slab[256]; uint8_t mat[256]; };
inline const ShapeTab& shapeTab() {
    static const ShapeTab T = [] {
        ShapeTab s;
        for (int i = 0; i < 256; ++i) { s.stair[i] = s.slab[i] = -1; s.mat[i] = uint8_t(i); }
        int n;
        const ShapeFam* F = stairFams(n);
        for (int f = 0; f < n; ++f) { s.stair[F[f].id] = int8_t(f); s.mat[F[f].id] = F[f].mat; }
        F = slabFams(n);
        for (int f = 0; f < n; ++f) { s.slab[F[f].id] = int8_t(f); s.mat[F[f].id] = F[f].mat; }
        return s;
    }();
    return T;
}
inline bool isStairs(uint8_t b) { return shapeTab().stair[b] >= 0; }
inline bool isSlab(uint8_t b) { return shapeTab().slab[b] >= 0; }
inline bool isShaped(uint8_t b) { return isStairs(b) || isSlab(b); }        // Treppe oder Stufe: nicht voll, verhält sich wie ihr Material
inline uint8_t stairMat(uint8_t b) { return shapeTab().mat[b]; }             // Material (Textur, Härte, Klang)
inline uint8_t shapeMat(uint8_t b) { return shapeTab().mat[b]; }
inline bool isStairItem(uint8_t t) { return isStairs(t) && t != GLASS_STAIRS_B; }  // (ab 1.53 gibt es nur noch die Grundform; ab 1.93 ohne die Glastreppe der Welt)
inline bool isSlabItem(uint8_t t) { return isSlab(t) && t != GLASS_SLAB_B; }       // ab 1.93: Gegenstand ist eine Stufe (152 ist die Kreuzkette)
inline bool isShapedItem(uint8_t t) { return isStairItem(t) || isSlabItem(t); }
// ab 1.67: zweites Material derselben Treppen-ID (Bit 2 im Blockzustand bzw. Stack::dmg == 1 im Inventar): die Ziegeltreppen
// tragen so auch die Treppen aus dem rohen Gestein, die Steintreppe die Sandsteintreppe. (Es gibt keine freien IDs mehr.)
inline uint8_t stairAltMat(uint8_t b) {
    switch (b) {
        case SERP_STAIRS: return SERPENTINITE;  case GNEISS_STAIRS: return GNEISS;
        case FLUORITE_STAIRS: return FLUORITE;  case RHYOLITE_STAIRS: return RHYOLITE; case LIMONITE_STAIRS: return LIMONITE;
        case MARBLE_STAIRS: return MARBLE;      case BLUESCHIST_STAIRS: return BLUESCHIST;
        case STONE_STAIRS: return SANDSTONE;
        case COBBLE_STAIRS: return STONE_BRICKS_B;  // ab 1.70 Steinziegeltreppe
        case PLANK_STAIRS: return SNOW_BRICKS_B;    // ab 1.72 Schneeziegeltreppe
        case GOLD_STAIRS: return PLASTIC_B;         // ab 1.73 Kunststofftreppe (Farbe im Zustand)
        case PALM_STAIRS: return BASALT_B;          // ab 1.81 Basalttreppe
        case AZURE_STAIRS: return SULFUR_BRICK_B;   // ab 1.82 Schwefelziegeltreppe (die Salztreppe ist die zweite Form der Salzziegeltreppe)
        case SPRUCE_STAIRS: return BASALT_BRICK_B;  // ab 1.81 Basaltziegeltreppe
        case RUBY_STAIRS: return RUST_PLANKS;       // ab 1.89 Rostholztreppe
        case GLASS_STAIRS_B: return DGLASS_B;       // ab 1.93 Buntglastreppe (Farbe in Bit 4-7)
        default: return AIR;
    }
}
constexpr int STAIR_ALT_BIT = 4;
// ab 1.70 auch Stufen mit zweitem Material (Bit 3 im Zustand, die Seite steht in Bit 0-2): Bruchsteinstufe -> Steinziegelstufe
constexpr int SLAB_ALT_BIT = 8;
inline uint8_t slabAltMat(uint8_t b) { if (b == GLASS_SLAB_B) return DGLASS_B;  // ab 1.93 Buntglasstufe
    return b == COBBLE_SLAB ? STONE_BRICKS_B : (b == STONE_SLAB ? SNOW_BRICKS_B : (b == GOLD_PLANK_SLAB ? PLASTIC_B : (b == RUBY_PLANK_SLAB ? BASALT_B : (b == PALM_PLANK_SLAB ? BASALT_BRICK_B : (b == AZURE_PLANK_SLAB ? SULFUR_BRICK_B : (b == PLANK_SLAB ? SNOW_BLOCK_B : (b == SPRUCE_PLANK_SLAB ? RUST_PLANKS /* ab 1.89 Rostholzstufe */ : uint8_t(AIR)))))))); }  // ab 1.84 Schneestufe  // ab 1.81 Basalt- und Basaltziegelstufe, ab 1.82 Schwefelziegelstufe  // ab 1.72 Schneeziegelstufe, ab 1.73 Kunststoffstufe
inline uint8_t shapeAltMat(uint8_t b) { return isStairs(b) ? stairAltMat(b) : (isSlab(b) ? slabAltMat(b) : uint8_t(AIR)); }
inline int shapeAltBit(uint8_t b) { return isStairs(b) ? STAIR_ALT_BIT : SLAB_ALT_BIT; }
// ab 2.33 Treppe oder Stufe aus Rhodochrosit bzw. seinen Ziegeln
inline bool isRhodoShape(uint8_t b, int meta) {
    return (meta & 0xF0) == RHODO_NIBBLE && (b == BLUESCHIST_STAIRS || b == BLUESCHIST_SLAB || b == BLUESCHIST_BRICK_SLAB);
}
inline uint8_t shapeMatM(uint8_t b, int meta) {  // Material eines Formblocks samt zweitem Treppenmaterial
    if (isRhodoShape(b, meta)) return b == BLUESCHIST_SLAB || (b == BLUESCHIST_STAIRS && (meta & STAIR_ALT_BIT)) ? RHODO_B : RHODO_BRICKS_B;
    if (isStairs(b) && (meta & STAIR_ALT_BIT)) { const uint8_t a = stairAltMat(b); if (a != AIR) return a; }
    if (isSlab(b) && (meta & SLAB_ALT_BIT)) { const uint8_t a = slabAltMat(b); if (a != AIR) return a; }
    return shapeMat(b);
}
inline uint8_t slabOf(uint8_t mat) {  // Stufe aus diesem Material (AIR = keine)
    int n; const ShapeFam* F = slabFams(n);
    for (int f = 0; f < n; ++f) if (F[f].mat == mat) return F[f].id;
    return AIR;
}
// Bis 1.52 lag die Richtung einer Treppe in eigenen IDs. Beim Laden alter Spielstände werden sie in Grundform + Zustand
// umgerechnet (true = war eine gedrehte Treppe). Die IDs < 64 und 173..219 tragen danach Stufen, darum nur für alte Spielstände.
inline bool legacyStair(uint8_t b, uint8_t& base, uint8_t& dir) {
    struct L { uint8_t first, base; };
    static const L T[] = {{31, PLANK_STAIRS}, {35, STONE_STAIRS}, {39, COBBLE_STAIRS}, {217, RUBY_STAIRS}, {182, PALM_STAIRS},
                          {190, SPRUCE_STAIRS}, {173, SERP_STAIRS}, {177, GNEISS_STAIRS}, {64, FLUORITE_STAIRS}, {67, RHYOLITE_STAIRS},
                          {70, LIMONITE_STAIRS}, {73, MARBLE_STAIRS}, {76, BLUESCHIST_STAIRS}, {79, AZURE_STAIRS}};
    for (const L& l : T)
        if (b >= l.first && b < l.first + 3) { base = l.base; dir = uint8_t(b - l.first + 1); return true; }
    return false;
}
inline bool isLadder(uint8_t b) { return b >= LADDER && b <= LADDER_W; }
inline int ladderDir(uint8_t b) { return b - LADDER; }
// Versatz von der Leiterzelle zur Wand, an der sie hängt
inline void ladderWall(uint8_t b, int& dx, int& dz) {
    static const int W[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    dx = W[ladderDir(b)][0]; dz = W[ladderDir(b)][1];
}
// Fackeln: stehend (TORCH) oder schräg an einer Wand (TORCH_N..TORCH_W); im Inventar gibt es nur TORCH
inline bool isWallTorch(uint8_t b) { return b >= TORCH_N && b <= TORCH_W; }
inline bool isTorch(uint8_t b) { return b == TORCH || isWallTorch(b) || b == PHANTOM_TORCH || b == GLOWSTICK_B || b == SULFUR_TORCH_B; }  // ab 1.67 auch der liegende Leuchtstab, ab 1.82 die Schwefelfackel
inline bool isBlueLight(uint8_t b) { return b == PHANTOM_TORCH || b == GLOWSTICK_B; }  // hellblaues Licht
// Wand der Fackel: -1 = stehend, sonst 0 Norden (-Z), 1 Osten, 2 Süden, 3 Westen. Normale Fackel über die ID, Phantomfackel über den Zustand
inline int torchWallDir(uint8_t b, int meta) {
    if (isWallTorch(b)) return b - TORCH_N;
    if ((b == PHANTOM_TORCH || b == SULFUR_TORCH_B) && meta >= 1 && meta <= 4) return meta - 1;  // ab 1.82 auch die Schwefelfackel
    return -1;
}
inline void wallDirOffset(int dir, int& dx, int& dz) { static const int W[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; dx = W[dir & 3][0]; dz = W[dir & 3][1]; }
inline bool isLightBlock(uint8_t b) { return isTorch(b) || b == FURNACE_LIT || b == PLAMP_B || b == MUSHROOM_B || b == SULFUR_CRYSTAL_B || b == SULFUR_MIST_B; }  // ab 1.81 Schwefelkristall und Schwefelloch  // ab 1.74 auch die Kunststofflampe, ab 1.75 der Leuchtpilz
inline int wallTorchDir(uint8_t b) { return b - TORCH_N; }
inline void wallTorchWall(uint8_t b, int& dx, int& dz) {  // Versatz von der Fackelzelle zur Wand
    static const int W[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    dx = W[wallTorchDir(b)][0]; dz = W[wallTorchDir(b)][1];
}
struct Box { float x0, y0, z0, x1, y1, z1; };

// Blöcke, die kleiner als ein ganzer Würfel sind: ihre Form (lokal 0..1) für Auswahlrahmen, Risse und das Anvisieren.
// false = ganzer Block.
inline Box doorBox(uint8_t b) {  // dünne Platte (3/16) an der Seite doorSide
    const float t = 3.f / 16.f;
    switch (doorSide(b)) {
        case 0:  return {0.f, 0.f, 0.f, 1.f, 1.f, t};
        case 1:  return {1.f - t, 0.f, 0.f, 1.f, 1.f, 1.f};
        case 2:  return {0.f, 0.f, 1.f - t, 1.f, 1.f, 1.f};
        default: return {0.f, 0.f, 0.f, t, 1.f, 1.f};
    }
}
inline Box slabBox(int meta) {  // Stufe: halber Block an der Seite meta (0 unten, 1 oben, 2 N, 3 O, 4 S, 5 W)
    switch (meta & 7) {  // ab 1.70: Bit 3 = zweites Material
        case 1:  return {0.f, 0.5f, 0.f, 1.f, 1.f, 1.f};
        case 2:  return {0.f, 0.f, 0.f, 1.f, 1.f, 0.5f};
        case 3:  return {0.5f, 0.f, 0.f, 1.f, 1.f, 1.f};
        case 4:  return {0.f, 0.f, 0.5f, 1.f, 1.f, 1.f};
        case 5:  return {0.f, 0.f, 0.f, 0.5f, 1.f, 1.f};
        default: return {0.f, 0.f, 0.f, 1.f, 0.5f, 1.f};
    }
}
inline bool smallShape(uint8_t b, Box& o, int meta = 0) {
    if (isSlab(b)) { o = slabBox(meta); return true; }  // ab 1.53: Stufen nur in ihrer Hälfte anvisierbar
    if (isDoor(b)) { o = doorBox(b); return true; }
    if (isTorch(b) && torchWallDir(b, meta) < 0) { o = {0.375f, 0.f, 0.375f, 0.625f, 0.625f, 0.625f}; return true; }  // Stab mit Flamme
    if (isTorch(b)) {  // schräger Stab an der Wand
        switch (torchWallDir(b, meta)) {
            case 0:  o = {0.35f, 0.2f, 0.f, 0.65f, 0.85f, 0.4f}; break;
            case 1:  o = {0.6f, 0.2f, 0.35f, 1.f, 0.85f, 0.65f}; break;
            case 2:  o = {0.35f, 0.2f, 0.6f, 0.65f, 0.85f, 1.f}; break;
            default: o = {0.f, 0.2f, 0.35f, 0.4f, 0.85f, 0.65f}; break;
        }
        return true;
    }
    if (b == SAPLING || b == RUST_SAPLING) { o = {0.1f, 0.f, 0.1f, 0.9f, 0.8f, 0.9f}; return true; }  // Pflanze (ab 1.89 auch der Rostholz-Setzling)
    if (b == 255) { o = {0.18f, 0.f, 0.18f, 0.82f, 0.62f, 0.82f}; return true; }  // ab 1.62 Wildgras: nur so groß wie das Gras
    if (isLadder(b)) {  // dünne Platte an der Wand (3/16 dick)
        const float t = 3.f / 16.f;
        switch (ladderDir(b)) {
            case 0:  o = {0.f, 0.f, 0.f, 1.f, 1.f, t}; break;          // Wand im Norden (-Z)
            case 1:  o = {1.f - t, 0.f, 0.f, 1.f, 1.f, 1.f}; break;    // Osten (+X)
            case 2:  o = {0.f, 0.f, 1.f - t, 1.f, 1.f, 1.f}; break;    // Süden (+Z)
            default: o = {0.f, 0.f, 0.f, t, 1.f, 1.f}; break;          // Westen (-X)
        }
        return true;
    }
    return false;
}
// Amboss: Fuß, Hals und Arbeitsfläche (lokal 0..1)
inline void anvilBoxes(Box out[3]) {
    out[0] = {0.125f, 0.f, 0.125f, 0.875f, 0.25f, 0.875f};
    out[1] = {0.3125f, 0.25f, 0.25f, 0.6875f, 0.625f, 0.75f};
    out[2] = {0.1875f, 0.625f, 0.f, 0.8125f, 1.f, 1.f};
}
// Grabstein: flacher Sockel, darauf die Steinplatte
inline void graveBoxes(Box out[2]) {
    out[0] = {0.08f, 0.f, 0.22f, 0.92f, 0.14f, 0.78f};
    out[1] = {0.18f, 0.14f, 0.38f, 0.82f, 0.92f, 0.62f};
}
// Respawnkern: flacher Sockel über die ganze Fläche, darauf eine Säule
inline void respawnBoxes(Box out[2]) {
    out[0] = {0.f, 0.f, 0.f, 1.f, 0.25f, 1.f};
    out[1] = {0.25f, 0.25f, 0.25f, 0.75f, 1.f, 0.75f};
}
inline void stairBoxes(int dir, Box out[2]);
inline int stairShapeBoxes(int meta, int shape, Box out[3]);
// Quader eines Blocks für die Kollision; 0 = ganzer Würfel. meta: Blockzustand (Richtung der Treppe, Seite der Stufe)
inline int shapeBoxes(uint8_t b, Box out[3], int meta = 0) {
    if (isStairs(b)) return stairShapeBoxes(meta, 0, out);  // (ohne Nachbarn: gerade; mit Welt siehe World::stairBoxesAt)
    if (isSlab(b)) { out[0] = slabBox(meta); return 1; }
    if (isDoor(b)) { out[0] = doorBox(b); return 1; }
    if (b == ANVIL) { anvilBoxes(out); return 3; }
    if (b == RESPAWN_CORE) { respawnBoxes(out); return 2; }
    if (b == GRAVE) { graveBoxes(out); return 2; }
    return 0;
}
inline void stairBoxes(int dir, Box out[2]) {  // lokale Koordinaten 0..1 (gerade, nicht umgedreht)
    out[0] = {0.f, 0.f, 0.f, 1.f, 0.5f, 1.f};
    switch (dir & 3) {
        case 0:  out[1] = {0.f, 0.5f, 0.f, 1.f, 1.f, 0.5f}; break;
        case 1:  out[1] = {0.5f, 0.5f, 0.f, 1.f, 1.f, 1.f}; break;
        case 2:  out[1] = {0.f, 0.5f, 0.5f, 1.f, 1.f, 1.f}; break;
        default: out[1] = {0.f, 0.5f, 0.f, 0.5f, 1.f, 1.f}; break;
    }
}
// ---------- ab 1.73: umgedrehte Treppen und Ecken ----------
// Zustand einer Treppe: Bit 0-1 Richtung der hohen Seite, Bit 2 zweites Material, Bit 3 umgedreht (Stufe oben, die volle Platte
// unter der Decke), Bit 4-7 Farbe (Kunststofftreppe). Die Form (gerade oder Ecke) ergibt sich aus den Nachbartreppen wie bei Dächern:
// steht hinter der Treppe (auf der hohen Seite) eine quer stehende Treppe, wird sie zur Außenecke, steht sie davor, zur Innenecke.
constexpr int STAIR_UP_BIT = 8;
inline bool stairUpside(int meta) { return (meta & STAIR_UP_BIT) != 0; }
enum StairShape : int { STAIR_STRAIGHT = 0, STAIR_OUTER_L, STAIR_OUTER_R, STAIR_INNER_L, STAIR_INNER_R };
inline void stairDirVec(int d, int& dx, int& dz) { static const int V[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; dx = V[d & 3][0]; dz = V[d & 3][1]; }
// get(x,y,z) -> Block, meta(x,y,z) -> Zustand (Weltkoordinaten)
template <class G, class M>
inline int stairShapeAt(int x, int y, int z, int meta, const G& get, const M& getMeta) {
    const int d = meta & 3;
    const bool up = stairUpside(meta);
    auto stairAt = [&](int ax, int az, int& nm) {
        const uint8_t nb = get(ax, y, az);
        if (!isStairs(nb)) return false;
        nm = getMeta(ax, y, az);
        return stairUpside(nm) == up;
    };
    auto canTake = [&](int face) {  // Nachbar in Richtung face ist keine gleich ausgerichtete Treppe derselben Lage
        int fx, fz, nm = 0; stairDirVec(face, fx, fz);
        return !stairAt(x + fx, z + fz, nm) || (nm & 3) != d;
    };
    int bx, bz, nm = 0; stairDirVec(d, bx, bz);
    const int ccw = (d + 3) & 3, cw = (d + 1) & 3;
    if (stairAt(x + bx, z + bz, nm)) {  // dahinter (hohe Seite)
        const int d1 = nm & 3;
        if ((d1 & 1) != (d & 1) && canTake((d1 + 2) & 3)) return d1 == ccw ? STAIR_OUTER_L : STAIR_OUTER_R;
    }
    if (stairAt(x - bx, z - bz, nm)) {  // davor
        const int d2 = nm & 3;
        if ((d2 & 1) != (d & 1) && canTake(d2)) return d2 == ccw ? STAIR_INNER_L : STAIR_INNER_R;
    }
    (void)cw;
    return STAIR_STRAIGHT;
}
// Quader einer Treppe (lokal 0..1) für Form und Lage; out[0] ist die volle Platte. Liefert die Anzahl (2 oder 3).
inline int stairShapeBoxes(int meta, int shape, Box out[3]) {
    const int d = meta & 3, ccw = (d + 3) & 3, cw = (d + 1) & 3, back = (d + 2) & 3;
    auto half = [](int dir) {  // obere Hälfte an der Seite dir
        switch (dir & 3) {
            case 0:  return Box{0.f, 0.5f, 0.f, 1.f, 1.f, 0.5f};
            case 1:  return Box{0.5f, 0.5f, 0.f, 1.f, 1.f, 1.f};
            case 2:  return Box{0.f, 0.5f, 0.5f, 1.f, 1.f, 1.f};
            default: return Box{0.f, 0.5f, 0.f, 0.5f, 1.f, 1.f};
        }
    };
    auto quarter = [](int a, int b) {  // Viertel an der Ecke zwischen den Richtungen a und b
        float x0 = 0.f, x1 = 1.f, z0 = 0.f, z1 = 1.f;
        for (int k : {a, b}) {
            switch (k & 3) { case 0: z1 = 0.5f; break; case 1: x0 = 0.5f; break; case 2: z0 = 0.5f; break; default: x1 = 0.5f; break; }
        }
        return Box{x0, 0.5f, z0, x1, 1.f, z1};
    };
    out[0] = {0.f, 0.f, 0.f, 1.f, 0.5f, 1.f};
    int n = 2;
    switch (shape) {
        case STAIR_OUTER_L: out[1] = quarter(d, ccw); break;
        case STAIR_OUTER_R: out[1] = quarter(d, cw); break;
        case STAIR_INNER_L: out[1] = half(d); out[2] = quarter(back, ccw); n = 3; break;
        case STAIR_INNER_R: out[1] = half(d); out[2] = quarter(back, cw); n = 3; break;
        default: out[1] = half(d); break;
    }
    if (stairUpside(meta))
        for (int i = 0; i < n; ++i) { const float y0 = out[i].y0, y1 = out[i].y1; out[i].y0 = 1.f - y1; out[i].y1 = 1.f - y0; }
    return n;
}

// ---------- Zaun, Zauntor, Glasscheibe (ab 1.59) ----------
// ganzer, fester Würfel: daran schließen Zäune und Scheiben an
inline bool fullCubeCalc(uint8_t b) {
    return b != AIR && !isLiquid(b) && !isShaped(b) && !isDoor(b) && !isLadder(b) && !isTorch(b) &&
           b != SAPLING && b != RUST_SAPLING && b != 255 && b != COTTON_LOWER && b != COTTON_UPPER && b != COTTON_SPROUT && b != RUBY_SAPLING &&
           b != PALM_SAPLING && b != SPRUCE_SAPLING && b != AZURE_SAPLING && b != GOLD_SAPLING && !isLeaves(b) && b != ANVIL && b != RESPAWN_CORE &&
           b != GRAVE && !isConnBlock(b) && b != PALM_LEAVES && b != SULFUR_MIST_B && b != SULFUR_CRYSTAL_B;
}
// ab 2.19: fullCube liest eine Tabelle (einmal beim Start aus fullCubeCalc gefüllt, also dieselben Antworten). Die Frage wird je
// Block sehr oft gestellt (Schatten-Höhenkarte bei jedem neuen Mesh, Zäune und Scheiben, Raytracing-Daten); die rund 30
// Vergleiche je Aufruf fielen beim Nachladen im Haupt-Thread auf.
struct BlockBoolTab {
    bool v[256];
    template <class F> explicit BlockBoolTab(F f) { for (int b = 0; b < 256; ++b) v[b] = f(uint8_t(b)); }
};
inline const BlockBoolTab g_fullCubeTab{[](uint8_t b) { return fullCubeCalc(b); }};
inline bool fullCube(uint8_t b) { return g_fullCubeTab.v[b]; }
enum : int { CONN_N = 1, CONN_E = 2, CONN_S = 4, CONN_W = 8 };
// Verbindungen eines Zauns bzw. einer Scheibe zu den vier Nachbarn. get(x,y,z) -> Block, meta(x,y,z) -> Zustand (Weltkoordinaten)
template <class G, class M>
inline int connMask(uint8_t b, int x, int y, int z, const G& get, const M& meta) {
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
    int m = 0;
    for (int d = 0; d < 4; ++d) {
        const uint8_t n = get(x + DX[d], y, z + DZ[d]);
        bool c = false;
        if (b == FENCE) {
            if (n == FENCE || fullCube(n) || n == GLASS || n == DGLASS_B) c = true;
            else if (n == FENCE_GATE) c = gateAlongX(meta(x + DX[d], y, z + DZ[d])) == (DX[d] != 0);  // Tor quer zur Zaunlinie
        } else if (b == GLASS_PANE) {
            c = n == GLASS_PANE || n == GLASS || n == DGLASS_B || fullCube(n);
        }
        if (c) m |= 1 << d;
    }
    return m;
}
// Teile einer Glasscheibe (lokal 0..1): straight = durchgehende Platte, sonst Arme; axisX je Teil
struct PanePart { Box b; bool alongX; int lo, hi; };  // lo/hi: Richtung des Endes (CONN_*) oder 0 (Ende innen an der Ecke)
// ab 1.69: freie Scheiben. Ein Block besteht aus einzelnen Scheiben an den vier Rändern (Bits 0-3: Norden/-Z, Osten/+X,
// Süden/+Z, Westen/-X) und in der Mitte (Bit 4: entlang X, Bit 5: entlang Z), beliebig kombiniert (Ecken, T-Form, Kreuz).
// Die alte GLASS_PANE verbindet sich weiter mit den Nachbarn.
constexpr int PANE_N = 1, PANE_E = 2, PANE_S = 4, PANE_W = 8, PANE_MX = 16, PANE_MZ = 32;
inline int paneSegMask(uint8_t b, int meta) { return isFreePane(b) ? ((meta & 15) | ((b - PANE_FREE_FIRST) << 4)) : 0; }
inline uint8_t paneBlockFor(int mask) { return uint8_t(PANE_FREE_FIRST + ((mask >> 4) & 3)); }
inline int paneCount(uint8_t b, int meta) { if (!isFreePane(b)) return 1; int n = 0; const int m = paneSegMask(b, meta); for (int k = 0; k < 6; ++k) if (m & (1 << k)) ++n; return std::max(1, n); }
// Teil k (Bit 1 << k) einer freien Scheibe
inline PanePart paneSeg(int k) {
    const float t = 2.f / 16.f, a = 7.f / 16.f, c = 9.f / 16.f;
    switch (k) {
        case 0: return {{0.f, 0.f, 0.f, 1.f, 1.f, t}, true, CONN_W, CONN_E};
        case 1: return {{1.f - t, 0.f, 0.f, 1.f, 1.f, 1.f}, false, CONN_N, CONN_S};
        case 2: return {{0.f, 0.f, 1.f - t, 1.f, 1.f, 1.f}, true, CONN_W, CONN_E};
        case 3: return {{0.f, 0.f, 0.f, t, 1.f, 1.f}, false, CONN_N, CONN_S};
        case 4: return {{0.f, 0.f, a, 1.f, 1.f, c}, true, CONN_W, CONN_E};
        default: return {{a, 0.f, 0.f, c, 1.f, 1.f}, false, CONN_N, CONN_S};
    }
}
inline int paneFreeParts(int seg, PanePart out[6]) {
    int n = 0;
    for (int k = 0; k < 6; ++k) if (seg & (1 << k)) out[n++] = paneSeg(k);
    if (n == 0) out[n++] = paneSeg(4);
    return n;
}
inline int paneParts(int mask, int meta, PanePart out[6]) {
    const float a = 7.f / 16.f, c = 9.f / 16.f;
    const bool hx = (mask & (CONN_E | CONN_W)) != 0, hz = (mask & (CONN_N | CONN_S)) != 0;
    if (!hx && !hz) {
        if (meta & 1) out[0] = {{a, 0.f, 0.f, c, 1.f, 1.f}, false, CONN_N, CONN_S};
        else out[0] = {{0.f, 0.f, a, 1.f, 1.f, c}, true, CONN_W, CONN_E};
        return 1;
    }
    if (hx && !hz) { out[0] = {{0.f, 0.f, a, 1.f, 1.f, c}, true, CONN_W, CONN_E}; return 1; }
    if (hz && !hx) { out[0] = {{a, 0.f, 0.f, c, 1.f, 1.f}, false, CONN_N, CONN_S}; return 1; }
    int n = 0;
    const bool w = mask & CONN_W, e = mask & CONN_E;  // X-Teil enthält die Mitte
    out[n++] = {{w ? 0.f : a, 0.f, a, e ? 1.f : c, 1.f, c}, true, w ? CONN_W : 0, e ? CONN_E : 0};
    if (mask & CONN_N) out[n++] = {{a, 0.f, 0.f, c, 1.f, a}, false, CONN_N, 0};
    if (mask & CONN_S) out[n++] = {{a, 0.f, c, c, 1.f, 1.f}, false, 0, CONN_S};
    return n;
}
// Zaun: Pfosten und Arme (lokal). full: Arme so dick wie der Pfosten (für Kollision), sonst 2 Pixel (Bild)
inline int fenceBoxes(int mask, Box out[5], bool forCollision) {
    const float p0 = 6.f / 16.f, p1 = 10.f / 16.f, a0 = forCollision ? p0 : 7.f / 16.f, a1 = forCollision ? p1 : 9.f / 16.f;
    const float y0 = 0.f, y1 = forCollision ? 1.f : 14.f / 16.f;  // Flechtwerk reicht bis 2 Pixel unter die Pfostenspitze
    int n = 0;
    out[n++] = {p0, 0.f, p0, p1, 1.f, p1};
    if (mask & CONN_N) out[n++] = {a0, y0, 0.f, a1, y1, p0};
    if (mask & CONN_S) out[n++] = {a0, y0, p1, a1, y1, 1.f};
    if (mask & CONN_W) out[n++] = {0.f, y0, a0, p0, y1, a1};
    if (mask & CONN_E) out[n++] = {p1, y0, a0, 1.f, y1, a1};
    return n;
}
// Zauntor: geschlossen eine Platte, offen zwei aufgeschwungene Hälften an den Enden
inline int gateBoxes(int meta, Box out[2], bool forCollision) {
    const float a = 7.f / 16.f, c = 9.f / 16.f, y0 = forCollision ? 0.f : 3.f / 16.f;
    const int f = gateFacing(meta);
    if (!gateOpen(meta)) {
        out[0] = gateAlongX(meta) ? Box{0.f, y0, a, 1.f, 1.f, c} : Box{a, y0, 0.f, c, 1.f, 1.f};
        return 1;
    }
    const float t = 2.f / 16.f;
    if (gateAlongX(meta)) {  // Hälften liegen dann entlang Z, zur Seite f hin
        const float z0 = f == 2 ? a : 1.f / 16.f, z1 = f == 2 ? 15.f / 16.f : c;
        out[0] = {0.f, y0, z0, t, 1.f, z1}; out[1] = {1.f - t, y0, z0, 1.f, 1.f, z1};
    } else {
        const float x0 = f == 1 ? a : 1.f / 16.f, x1 = f == 1 ? 15.f / 16.f : c;
        out[0] = {x0, y0, 0.f, x1, 1.f, t}; out[1] = {x0, y0, 1.f - t, x1, 1.f, 1.f};
    }
    return 2;
}
inline Box unionBoxes(const Box* b, int n) {
    Box u = b[0];
    for (int i = 1; i < n; ++i) {
        u.x0 = std::min(u.x0, b[i].x0); u.y0 = std::min(u.y0, b[i].y0); u.z0 = std::min(u.z0, b[i].z0);
        u.x1 = std::max(u.x1, b[i].x1); u.y1 = std::max(u.y1, b[i].y1); u.z1 = std::max(u.z1, b[i].z1);
    }
    return u;
}

constexpr int CX = 16, CY = 128, CZ = 16;

// ab 1.96: Blockzustände nur dann im Speicher, wenn ein Block im Chunk einen hat (die meisten Chunks haben keinen: spart je
// Chunk 32 KB, auch in den Kopien fürs Meshen). Kopieren kopiert den Inhalt mit.
struct LazyMeta {
    static constexpr size_t N = size_t(CX) * CY * CZ;
    std::unique_ptr<std::array<uint8_t, N>> p;
    LazyMeta() = default;
    LazyMeta(const LazyMeta& o) : p(o.p ? std::make_unique<std::array<uint8_t, N>>(*o.p) : nullptr) {}
    LazyMeta& operator=(const LazyMeta& o) { if (this != &o) p = o.p ? std::make_unique<std::array<uint8_t, N>>(*o.p) : nullptr; return *this; }
    LazyMeta(LazyMeta&&) = default;
    LazyMeta& operator=(LazyMeta&&) = default;
    static const uint8_t* zeros() { static const std::array<uint8_t, N> z{}; return z.data(); }
    uint8_t get(size_t i) const { return p ? (*p)[i] : uint8_t(0); }
    void set(size_t i, uint8_t v) { if (!p) { if (!v) return; alloc(); } (*p)[i] = v; }
    uint8_t* data() { if (!p) alloc(); return p->data(); }
    const uint8_t* cdata() const { return p ? p->data() : zeros(); }
    bool allocated() const { return bool(p); }
    void compact() {  // alles 0: Speicher wieder freigeben
        if (!p) return;
        for (uint8_t v : *p) if (v) return;
        p.reset();
    }
private:
    void alloc() { p = std::make_unique<std::array<uint8_t, N>>(); p->fill(0); }
};

class Chunk {
public:
    int cx, cz;          // Chunk-Koordinaten
    bool dirty = true;   // Mesh muss neu gebaut werden
    uint8_t dirtyMask = 0xFF;  // ab 1.65: welche Höhenabschnitte (je 16 Blöcke) neu gebaut werden müssen
    static uint8_t sectionsNear(int y) {  // Abschnitte, die eine Änderung bei y berühren kann (Licht reicht 15 Blöcke)
        const int lo = std::max(0, (y - 15) >> 4), hi = std::min(CY / 16 - 1, (y + 15) >> 4);
        return uint8_t(((2u << hi) - 1u) & ~((1u << lo) - 1u));
    }
    void markAll() { dirty = true; dirtyMask = 0xFF; }
    std::vector<std::array<int, 3>> torches;  // Fackeln in diesem Chunk (Weltkoordinaten), fürs Licht
    bool edited = false; // vom Spieler verändert -> wird gespeichert
    int lavaTop = -1;     // höchste Lava-Zelle (-1 = keine Lava); Lava leuchtet, das Licht muss dann berechnet werden
    std::array<uint8_t, CX * CZ> biome{};  // je Spalte [z*CX+x]: Biom aus der Weltgenerierung (wgen::Biome; Rubinwald-Gras, Tiere)
    static constexpr int SIZE = CX * CY * CZ;
    // ab 1.66: uid (einmalig je Chunk-Objekt) + modSeq (zählt jede Änderung): Speichern kodiert nur geänderte Chunks neu,
    // das Meshen teilt sich unveränderte Schnappschüsse (siehe SnapCache)
    static uint32_t nextUid() { static std::atomic<uint32_t> n{1}; return n.fetch_add(1, std::memory_order_relaxed); }
    uint32_t uid = nextUid();
    uint32_t modSeq = 1;
    uint8_t* raw() { ++modSeq; return blocks_.data(); }  // (schreibender Zugriff: gilt als Änderung)
    const uint8_t* raw() const { return blocks_.data(); }
    Chunk(int cx_, int cz_) : cx(cx_), cz(cz_) { blocks_.fill(AIR); }

    // ab 1.53 Zustand je Block (Welterzeugung schreibt ihn nur für wenige Blöcke, sonst 0); bis 1.72 4 Bit (zwei Blöcke je Byte),
    // ab 1.73 ein ganzes Byte je Block (Farbe der Kunststoffblöcke in Bit 4-7, umgedrehte Treppen)
    uint8_t getMeta(int x, int y, int z) const {
        if (x < 0 || x >= CX || y < 0 || y >= CY || z < 0 || z >= CZ) return 0;
        return meta_.get(size_t(idx(x, y, z)));
    }
    void setMeta(int x, int y, int z, uint8_t v) {
        if (x < 0 || x >= CX || y < 0 || y >= CY || z < 0 || z >= CZ) return;
        meta_.set(size_t(idx(x, y, z)), v);
        ++modSeq;
        dirty = true;
        dirtyMask |= sectionsNear(y);
    }
    uint8_t* rawMeta() { ++modSeq; return meta_.data(); }   // (legt den Speicher an; danach compactMeta aufrufen)
    const uint8_t* rawMeta() const { return meta_.cdata(); }
    void compactMeta() { meta_.compact(); }                 // ab 1.96
    bool hasMeta() const { return meta_.allocated(); }
    static constexpr int META_BYTES = SIZE;
    static constexpr int META_BYTES_OLD = SIZE / 2;  // bis 1.72 (4 Bit je Block)

    uint8_t get(int x, int y, int z) const {
        if (x < 0 || x >= CX || y < 0 || y >= CY || z < 0 || z >= CZ) return AIR;
        return blocks_[idx(x, y, z)];
    }
    void set(int x, int y, int z, uint8_t b) {
        if (x < 0 || x >= CX || y < 0 || y >= CY || z < 0 || z >= CZ) return;
        blocks_[idx(x, y, z)] = b;
        ++modSeq;
        if (isLava(b) && y > lavaTop) lavaTop = y;
        dirty = true;
        dirtyMask |= sectionsNear(y);
    }
    void scanLava() {
        lavaTop = -1;
        for (int i = 0; i < SIZE; ++i)
            if (isLava(blocks_[i])) lavaTop = std::max(lavaTop, i / (CX * CZ));
    }
    // ab 1.71: nach der Welterzeugung auch die Fackeln (Räume) als Lichtquellen eintragen; vorher leuchteten sie nicht
    void scanLights() {
        scanLava();
        torches.clear();
        for (int i = 0; i < SIZE; ++i)
            if (isLightBlock(blocks_[i])) { const int y = i / (CX * CZ), r = i % (CX * CZ); torches.push_back({cx * CX + r % CX, y, cz * CZ + r / CX}); }
    }
private:
    static int idx(int x, int y, int z) { return (y * CZ + z) * CX + x; }
    std::array<uint8_t, CX * CY * CZ> blocks_;
    LazyMeta meta_;  // ab 1.96 (vorher immer 32 KB)
};
