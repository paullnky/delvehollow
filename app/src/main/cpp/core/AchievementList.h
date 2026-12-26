#pragma once
// ab 2.33 Erfolge: die Liste aller Erfolge und ihr Speicher (erfolge.dat neben stats.dat, für alle Welten gemeinsam).
// Wann ein Erfolg eintritt, steht in achievements.cpp.
//
// Einen neuen Erfolg hinzufügen (gehört zu jedem Update mit neuen Inhalten: neue Tiere, Blöcke, Gegenstände, Orte, Biome):
//   1. in Id eine Kennung vor COUNT eintragen,
//   2. in defs() an derselben Stelle eine Zeile ergänzen (Schlüssel, Rubrik, Namen, Bedingungen, Ziel, Symbol),
//   3. in achievements.cpp den Auslöser setzen: achUnlock(...), achAdd(...) oder achMark(...).
// Mehr ist nicht nötig: Seite, Zähler, Einblendung und "Meister der Tiefe" richten sich nach der Liste. Gespeichert wird nach
// Schlüssel, nicht nach Nummer: Reihenfolge und Anzahl dürfen sich ändern. Einen Schlüssel nie umbenennen.
#include "FileReplace.h"
#include "Items.h"
#include "Mobs.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace ach {

enum Cat : uint8_t { C_START, C_MINING, C_EXPLORE, C_COMBAT, C_SULFUR, C_BUILD, C_HIDDEN, CATS };

enum Id : int {
    FIRST_BLOCK, CRAFT_TABLE, STONE_PICKAXE, FIRST_TORCH, FIRST_IRON, WARM_MEAL, FIRST_NIGHT, FIRST_BACKPACK,
    FIRST_DIAMOND, FIRST_ANVIL, ALL_GEMS, GEM_ARMOR, SHADOW_PIECE, SHADOW_ARMOR, MINE_10000, RECYCLED,
    ALL_BIOMES, ISLAND, BALLOON_1000, RAFT_1000, MUSHROOM_CAVE, SILVER_KEY, SEA_RUIN, OIL, MARATHON, CLIMB_500, ALL_WEATHER,
    GHOST, NIGHT_WATCH, CRYPT_25, QUEEN, CROC, ORCA, FIRST_WAND, THREE_WANDS, ALL_MOBS,
    RIFT, WALKER, EYE, TOXIC_CRUISE, FORTRESS, KING, CORE,
    FISH_50, ALL_VEGS, SOUP, PLACE_5000, SEAT, GRANULATE, ALL_COLORS, ALL_JEWELS, TOGETHER,
    ALL_DANCES, SOFT_LANDING, DRY_FEET, LAVA_BATH, OWN_GRAVE, LAVA_DEATH, SKY_LIMIT, MASTER,
    COUNT
};

struct Def {
    const char* key;               // Schlüssel in der Datei
    Cat cat;
    const char *de, *en;           // Name
    const char *condDe, *condEn;   // Bedingung
    double goal;                   // ab hier geschafft (1 = kein Fortschrittsbalken)
    Stack icon;
};

constexpr int BIOMES = 9;                      // Wald, Sonnenheide, Wüste, Rubinwald, Azurwald, Rosthain, Winterwald, Berge, Ozean
constexpr int GEMS = 7;
constexpr int JEWELS = 6 + (ACC_END - 1 - 2);  // sechs Ketten und alle Accessoires (zwei Nummern sind entfernt)
constexpr int VEGS = 5;

inline const Def* defs() {
    static const Def D[] = {
        // Einstieg
        {"first_block", C_START, "Erster Schlag", "First Swing", "Den ersten Block abbauen.", "Break your first block.", 1, {WOOD_PICK, 1, 0}},
        {"craft_table", C_START, "Handwerker", "Craftsman", "Eine Werkbank herstellen.", "Craft a crafting table.", 1, {CRAFTING_TABLE, 1, 0}},
        {"stone_pick", C_START, "Fester Griff", "Solid Grip", "Eine Steinspitzhacke herstellen.", "Craft a stone pickaxe.", 1, {STONE_PICK, 1, 0}},
        {"torch", C_START, "Licht ins Dunkel", "Light in the Dark", "Eine Fackel herstellen.", "Craft a torch.", 1, {TORCH, 1, 0}},
        {"iron", C_START, "Glutmeister", "Ember Keeper", "Den ersten Eisenbarren schmelzen.", "Smelt your first iron ingot.", 1, {IRON_INGOT, 1, 0}},
        {"warm_meal", C_START, "Warme Mahlzeit", "Warm Meal", "Gebratenes Fleisch oder gebratenen Fisch essen.", "Eat cooked meat or cooked fish.", 1, {COOKED_MEAT, 1, 0}},
        {"first_night", C_START, "Erste Nacht", "First Night", "Von 22 Uhr bis 6 Uhr ueberleben.", "Survive from 10 pm to 6 am.", 1, {PHANTOM_TORCH, 1, 0}},
        {"backpack", C_START, "Platz fuer alles", "Room for Everything", "Einen Rucksack herstellen.", "Craft a backpack.", 1, {BACKPACK, 1, 0}},
        // Bergbau und Ausrüstung
        {"diamond", C_MINING, "Funkelnde Tiefe", "Glittering Deep", "Den ersten Diamanten finden.", "Find your first diamond.", 1, {DIAMOND, 1, 0}},
        {"anvil", C_MINING, "Schweres Geraet", "Heavy Duty", "Einen Amboss herstellen.", "Craft an anvil.", 1, {ANVIL, 1, 0}},
        {"all_gems", C_MINING, "Edelsteinjaeger", "Gem Hunter", "Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit und Voltarit besitzen.", "Own diamond, fire opal, glasit, frostium, ruby, azurite and voltarite.", GEMS, {RUBY, 1, 0}},
        {"gem_armor", C_MINING, "Aus einem Guss", "Matching Set", "Eine volle Edelsteinruestung tragen.", "Wear a full set of gem armour.", 1, {DIAMOND_CHESTPLATE, 1, 0}},
        {"shadow_piece", C_MINING, "Erster Schatten", "First Shadow", "Ein Schattenteil am Amboss herstellen.", "Make a shadow piece at the anvil.", 1, {SHADOW_PICK, 1, 0}},
        {"shadow_armor", C_MINING, "Herr der Schatten", "Lord of Shadows", "Die volle Schattenruestung tragen.", "Wear the full shadow armour.", 1, {SHADOW_CHESTPLATE, 1, 0}},
        {"mine_10000", C_MINING, "Wuehler", "Digger", "10.000 Bloecke abbauen.", "Break 10,000 blocks.", 10000, {IRON_SHOVEL, 1, 0}},
        {"recycled", C_MINING, "Aus Alt mach Neu", "Old to New", "Ein Teil im Recycler zerlegen.", "Take an item apart in the recycler.", 1, {RECYCLER, 1, 0}},
        // Erkundung
        {"all_biomes", C_EXPLORE, "Weltenbummler", "Globetrotter", "Alle neun Biome besuchen.", "Visit all nine biomes.", BIOMES, {AZURE_GRASS, 1, 0}},
        {"island", C_EXPLORE, "Inselhuepfer", "Island Hopper", "Eine fliegende Insel betreten.", "Set foot on a flying island.", 1, {YELLOW_GRASS, 1, 0}},
        {"balloon_1000", C_EXPLORE, "Heisse Luft", "Hot Air", "1.000 m mit dem Ballon fliegen.", "Fly 1,000 m with the balloon.", 1000, {BALLOON, 1, 0}},
        {"raft_1000", C_EXPLORE, "Leinen los", "Cast Off", "1.000 m mit dem Floss fahren.", "Travel 1,000 m by raft.", 1000, {BALLOON, 1, raftDmg(0)}},
        {"mushroom_cave", C_EXPLORE, "Violettes Leuchten", "Violet Glow", "Eine Pilzhoehle entdecken.", "Discover a mushroom cave.", 1, {XITEM, 1, XI_MUSHROOM}},
        {"silver_key", C_EXPLORE, "Schluesselmoment", "Key Moment", "Eine verschlossene Truhe mit einem Silberschluessel oeffnen.", "Open a locked chest with a silver key.", 1, {XITEM, 1, XI_SILVER_KEY}},
        {"sea_ruin", C_EXPLORE, "Versunkene Pracht", "Sunken Splendour", "Zu einer Ruine im Ozean tauchen.", "Dive to a ruin in the ocean.", 1, {SANDSTONE, 1, 0}},  // ab 2.36
        {"oil", C_EXPLORE, "Schwarzes Gold", "Black Gold", "Einen Eimer mit Erdoel fuellen.", "Fill a bucket with crude oil.", 1, {OIL_BUCKET, 1, 0}},
        {"marathon", C_EXPLORE, "Marathon", "Marathon", "42.195 m laufen.", "Walk 42,195 m.", 42195, {IRON_BOOTS, 1, 0}},
        {"climb_500", C_EXPLORE, "Hoch hinaus", "Going Up", "500 m klettern.", "Climb 500 m.", 500, {LADDER, 1, 0}},
        {"all_weather", C_EXPLORE, "Wetterfest", "Weatherproof", "Regen, Schneefall und Sandsturm erleben.", "Experience rain, snowfall and a sandstorm.", 3, {SNOWBALL, 1, 0}},
        // Kampf und Magie
        {"ghost", C_COMBAT, "Geisterstunde", "Ghost Hour", "Einen Geist besiegen.", "Defeat a ghost.", 1, {ECTOPLASM, 1, 0}},
        {"night_watch", C_COMBAT, "Nachtwache", "Night Watch", "Geist, Mumie, Troll und Yeti besiegen.", "Defeat a ghost, a mummy, a troll and a yeti.", 4, {IRON_SWORD, 1, 0}},
        {"crypt_25", C_COMBAT, "Gruftraeumer", "Crypt Cleaner", "25 Gruftschreiter besiegen.", "Defeat 25 crypt walkers.", 25, {DIAMOND_SWORD, 1, 0}},
        {"queen", C_COMBAT, "Thronsturz", "Dethroned", "Eine Spinnenkoenigin besiegen.", "Defeat a spider queen.", 1, {XITEM, 1, XI_HEART}},
        {"croc", C_COMBAT, "Heisse Zaehne", "Hot Teeth", "Ein Magmakrokodil besiegen.", "Defeat a magma crocodile.", 1, {LAVA_BUCKET, 1, 0}},
        {"orca", C_COMBAT, "Kampf im Tiefen", "Deep Water Duel", "Einen Orca besiegen.", "Defeat an orca.", 1, {XITEM, 1, XI_WHALE_FAT}},
        {"first_wand", C_COMBAT, "Zauberlehrling", "Apprentice Mage", "Den ersten Zauberstab herstellen.", "Craft your first magic wand.", 1, {FIRE_WAND, 1, 0}},
        {"three_wands", C_COMBAT, "Drei Elemente", "Three Elements", "Je einen Gegner mit Feuer-, Frost- und Blitzstab besiegen.", "Defeat one enemy each with the fire, frost and lightning wand.", 3, {BOLT_WAND, 1, 0}},
        {"all_mobs", C_COMBAT, "Artenkenner", "Species Expert", "Alle Tier- und Gegnerarten besiegen.", "Defeat every kind of animal and enemy.", MOB_COUNT, {LEATHER, 1, 0}},
        // Schwefelbruch
        {"rift", C_SULFUR, "Sprung ins Gruene", "Leap into Green", "Den Schwefelbruch betreten.", "Enter the sulfur rift.", 1, {XITEM, 1, XI_SULFUR_BLOCK}},
        {"walker", C_SULFUR, "Kolossal", "Colossal", "Einen Basaltkoloss besiegen.", "Defeat a basalt colossus.", 1, {XITEM, 1, XI_BASALT}},
        {"eye", C_SULFUR, "Scherbenhaufen", "Pile of Shards", "Ein Glimmauge besiegen.", "Defeat a glimmer eye.", 1, {XITEM, 1, XI_CRYSTAL}},
        {"toxic_cruise", C_SULFUR, "Giftige Kreuzfahrt", "Toxic Cruise", "200 m mit dem Floss ueber Schwefelsud fahren.", "Travel 200 m by raft across sulfur brew.", 200, {XITEM, 1, XI_SUD_BUCKET}},
        {"fortress", C_SULFUR, "Vor den Toren", "At the Gates", "Eine Basaltfestung betreten.", "Enter a basalt fortress.", 1, {XITEM, 1, XI_BASALT_BRICKS}},
        {"king", C_SULFUR, "Der Koenig ist gefallen", "The King Has Fallen", "Den Basaltkoenig besiegen.", "Defeat the basalt king.", 1, {XITEM, 1, XI_SULFUR_CORE}},
        {"core", C_SULFUR, "Kern der Sache", "Core of the Matter", "Schwefelstab oder Schwefelkette herstellen.", "Craft the sulfur wand or the sulfur necklace.", 1, {SULFUR_WAND, 1, 0}},
        // Bauen, Sammeln und Zusammenspielen
        {"fish_50", C_BUILD, "Petri Heil", "Good Catch", "50 Fische angeln.", "Catch 50 fish.", 50, {FISHING_ROD, 1, 0}},
        {"all_vegs", C_BUILD, "Beetmeister", "Garden Master", "Alle fuenf Gemuesesorten reif ernten.", "Harvest all five vegetables when ripe.", VEGS, {XITEM, 1, uint16_t(XI_VEG0 + 3)}},
        {"soup", C_BUILD, "Loeffel fuer Loeffel", "Spoon by Spoon", "Eine Gemuesesuppe essen.", "Eat a vegetable soup.", 1, {XITEM, 1, XI_SOUP}},
        {"place_5000", C_BUILD, "Baumeister", "Master Builder", "5.000 Bloecke setzen.", "Place 5,000 blocks.", 5000, {SERP_BRICKS, 1, 0}},
        {"seat", C_BUILD, "Probesitzen", "Have a Seat", "Sich auf ein Moebelstueck setzen.", "Sit down on a piece of furniture.", 1, {FURNITURE, 1, furnDmg(FK_CHAIR, 0)}},
        {"granulate", C_BUILD, "Chemiker", "Chemist", "Kunststoffgranulat herstellen.", "Make plastic granulate.", 1, {POLYMERIZER_ITEM, 1, 0}},
        {"all_colors", C_BUILD, "Farbenrausch", "Colour Rush", "Granulat in allen 14 Farben herstellen.", "Make granulate in all 14 colours.", PLASTIC_COLORS, {PLASTIC, 1, plasticDmg(PF_GRANULATE, 7)}},
        {"all_jewels", C_BUILD, "Gut behaengt", "Well Adorned", "Alle Ketten und Accessoires besitzen.", "Own every necklace and accessory.", JEWELS, {AMBER_NECKLACE, 1, 0}},
        {"together", C_BUILD, "Zusammen in die Tiefe", "Down Together", "Eine Mehrspielerwelt mit mindestens einem Mitspieler spielen.", "Play a multiplayer world with at least one other player.", 1, {CHEST, 1, 0}},
        // Versteckt
        {"all_dances", C_HIDDEN, "Tanzfieber", "Dance Fever", "Alle acht Taenze tanzen.", "Dance all eight dances.", 8, {GOLD_INGOT, 1, 0}},
        {"soft_landing", C_HIDDEN, "Weiche Landung", "Soft Landing", "Aus mindestens 20 Bloecken Hoehe auf einen Geleeblock fallen.", "Fall onto a jelly block from at least 20 blocks up.", 1, {JELLY_BLOCK, 1, 0}},
        {"dry_feet", C_HIDDEN, "Trockenen Fusses", "Dry Feet", "Mit der Kreuzkette 100 m ueber Wasser laufen.", "Walk 100 m across water with the cross necklace.", 100, {CROSS_NECKLACE, 1, 0}},
        {"lava_bath", C_HIDDEN, "Badetag", "Bath Day", "Mit voller Feueropalruestung 30 Sekunden in Lava bleiben.", "Stay in lava for 30 seconds in full fire opal armour.", 1, {FIRE_OPAL_CHESTPLATE, 1, 0}},
        {"own_grave", C_HIDDEN, "Das gehoert mir", "That Is Mine", "Den eigenen Grabstein leeren.", "Empty your own gravestone.", 1, {COBBLE, 1, 0}},
        {"lava_death", C_HIDDEN, "Zu heiss gebadet", "Too Hot to Handle", "In Lava sterben.", "Die in lava.", 1, {FIRE_OPAL, 1, 0}},
        {"sky_limit", C_HIDDEN, "Bis zur Decke", "Up to the Ceiling", "Die oberste Baugrenze erreichen.", "Reach the top building limit.", 1, {FEATHER, 1, 0}},
        {"master", C_HIDDEN, "Meister der Tiefe", "Master of the Deep", "Alle anderen Erfolge freischalten.", "Unlock every other achievement.", 1, {VOLTARITE, 1, 0}},
    };
    static_assert(sizeof(D) / sizeof(D[0]) == size_t(COUNT), "Jeder Erfolg braucht genau eine Zeile");
    return D;
}

inline int bitsOf(uint32_t m) { int n = 0; for (; m; m &= m - 1) ++n; return n; }

// Stand aller Erfolge. val = Zähler bzw. Zahl der gesammelten Dinge, mask = welche davon
struct Store {
    struct E { bool done = false; int64_t when = 0; double val = 0.0; uint32_t mask = 0; };
    E e[COUNT];
    std::vector<std::pair<std::string, E>> unknown;  // Einträge einer neueren Fassung: bleiben beim Speichern erhalten
    int count() const { int n = 0; for (const E& x : e) n += x.done ? 1 : 0; return n; }
    // so viele braucht man (ein Ziel kann mit neuen Tierarten oder Accessoires wachsen; Geschafftes bleibt geschafft)
    bool reached(int i) const { return e[i].val >= defs()[i].goal - 1e-6; }

    void serialize(std::vector<uint8_t>& o) const {
        auto u32 = [&](uint32_t v) { for (int k = 0; k < 4; ++k) o.push_back(uint8_t(v >> (8 * k))); };
        auto u64 = [&](uint64_t v) { for (int k = 0; k < 8; ++k) o.push_back(uint8_t(v >> (8 * k))); };
        o.insert(o.end(), {'D', 'V', 'E', '1'});
        u32(uint32_t(COUNT) + uint32_t(unknown.size()));
        auto one = [&](const std::string& key, const E& x) {
            o.push_back(uint8_t(key.size()));
            o.insert(o.end(), key.begin(), key.end());
            o.push_back(x.done ? 1 : 0);
            uint64_t v; std::memcpy(&v, &x.val, 8);
            u64(uint64_t(x.when)); u64(v); u32(x.mask);
        };
        for (int i = 0; i < COUNT; ++i) one(defs()[i].key, e[i]);
        for (const auto& u : unknown) one(u.first, u.second);
    }
    bool deserialize(const std::vector<uint8_t>& d) {
        size_t p = 4;
        auto need = [&](size_t n) { return p + n <= d.size(); };
        auto u32 = [&] { uint32_t v = 0; for (int k = 0; k < 4; ++k) v |= uint32_t(d[p + size_t(k)]) << (8 * k); p += 4; return v; };
        auto u64 = [&] { uint64_t v = 0; for (int k = 0; k < 8; ++k) v |= uint64_t(d[p + size_t(k)]) << (8 * k); p += 8; return v; };
        if (d.size() < 8 || std::memcmp(d.data(), "DVE1", 4) != 0) return false;
        Store s;
        const uint32_t n = u32();
        if (n > 4096) return false;
        for (uint32_t i = 0; i < n; ++i) {
            if (!need(1)) return false;
            const size_t len = d[p++];
            if (!need(len + 21)) return false;
            const std::string key(d.begin() + long(p), d.begin() + long(p + len));
            p += len;
            E x;
            x.done = d[p++] != 0;
            x.when = int64_t(u64());
            const uint64_t v = u64(); std::memcpy(&x.val, &v, 8);
            if (!(x.val >= 0.0 && x.val < 1e12)) x.val = 0.0;
            x.mask = u32();
            int at = -1;
            for (int k = 0; k < COUNT && at < 0; ++k) if (key == defs()[k].key) at = k;
            if (at >= 0) s.e[at] = x; else s.unknown.push_back({key, x});
        }
        *this = s;
        return true;
    }
    bool save(const std::string& path) const {
        std::vector<uint8_t> b;
        serialize(b);
        const std::string tmp = path + ".tmp";
        FILE* f = std::fopen(tmp.c_str(), "wb");
        if (!f) return false;
        bool ok = std::fwrite(b.data(), 1, b.size(), f) == b.size();
        ok = std::fclose(f) == 0 && ok;
        return ok && replaceFile(tmp.c_str(), path.c_str());
    }
    bool load(const std::string& path) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return false;
        std::vector<uint8_t> b;
        uint8_t buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) b.insert(b.end(), buf, buf + n);
        std::fclose(f);
        return deserialize(b);
    }
};

}  // namespace ach
