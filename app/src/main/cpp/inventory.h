// Inventar: Gegenstände, Truhen, Rucksack, Essen, Rezepte und Handwerk.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in inventory.cpp.

    Inventory inv;
    bool invOpen = false;
    float invX = 0, invY = 0;       // Fingerposition (für den Stapel in der Hand)
    int screenMode = 0;                     // 0 Inventar, 1 Werkbank (3x3), 2 Ofen
    std::array<int, 3> furnaceKey{};         // Block des geöffneten Ofens
    FurnaceMap furnaces;                     // Inhalt aller Öfen
    FurnaceMap polymers;                     // ab 1.73: Inhalt aller Polymerisatoren (Felder wie beim Ofen)
    std::array<int, 3> polyKey{};            // ab 1.73: Block des geöffneten Polymerisators
    bool polyOpen = false;                   // ab 1.73: Bildschirm 2 zeigt gerade einen Polymerisator
    FurnaceMap crushers;                     // ab 1.76: Inhalt aller Zerkleinerer (Felder wie beim Ofen)
    std::array<int, 3> crushKey{};
    bool crushOpen = false;                  // ab 1.76: Bildschirm 2 zeigt gerade einen Zerkleinerer
    Furnace& curFurnace() { return polyOpen ? polymers[polyKey] : (crushOpen ? crushers[crushKey] : furnaces[furnaceKey]); }
    ChestMap chests;                         // Inhalt aller Truhen
    float recBarX = 0, recBarY = 0, recBarW = 0, recBarH = 0;  // Fortschrittsbalken im Recycler-Bildschirm
    RecyclerMap recyclers;                   // ab 1.38: Inhalt aller Recycler
    std::array<int, 3> recyclerKey{};
    std::array<int, 3> chestKey{};           // Block der geöffneten Truhe

    // ab 1.54 Phantomtruhe: alle Phantomtruhen einer Welt teilen sich diesen einen Inhalt. Er bleibt erhalten, auch wenn keine
    // Phantomtruhe mehr steht, und ist mit der nächsten gesetzten wieder erreichbar.
    Chest phantomChest;
    bool phantomOpen = false;                // der Truhen-Bildschirm zeigt gerade die Phantomtruhe
    Chest& openChest() { return phantomOpen ? phantomChest : chests[chestKey]; }

    // Pfeile "alles hinein" / "alles heraus": Rucksack bzw. (ab 1.55) geöffnete Truhe; die Hotbar bleibt, wie sie ist
    // ab 1.58: Inhalt der offenen Truhe sortieren (Reihenfolge wie im Rezeptbuch, danach Blöcke, Rohstoffe, Essen) und
    // gleiche Stapel zusammenlegen
    void sortChest() { if (screenMode == 3) sortRange(openChest().slots, CHEST_SLOTS); }

    // ab 1.80 Schnellstapeln: alles aus Inventar (ohne Hotbar) und Rucksack, was es in der Truhe schon gibt (gleiche Sorte), kommt hinein: erst auf die passenden Stapel, dann ...
    int quickStack();

    // ab 1.67 ebenso das Inventar (ohne Schnellleiste) und den Rucksack
    void sortInventory() { sortRange(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, inv.fav + HOTBAR_N); }  // ab 1.95 Favoriten bleiben an ihrem Platz
    void sortBag() { sortRange(inv.bag, Inventory::BAG_SLOTS); }
    void sortRange(Stack* sl, int n, const bool* keep = nullptr);
    void allIn() { if (screenMode == 3) Inventory::moveAll(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, openChest().slots, CHEST_SLOTS, inv.fav + HOTBAR_N); else inv.allToBag(); }  // ab 1.95 ohne Favoriten

    // ab 1.95 Favoriten: Sternknopf schaltet den Favoritenmodus; dann setzt bzw. entfernt Antippen eines Inventarplatzes den Stern.
    // Der Stern wandert beim Ziehen mit dem Stapel mit (heldFav) und verschwindet, wenn der Platz leer wird.
    bool favMode = false, heldFav = false;
    int invIndex(const Stack* p) const { return p >= inv.slots && p < inv.slots + INV_SLOTS ? int(p - inv.slots) : -1; }
    bool takeFav(const Stack* p) { const int i = invIndex(p); if (i < 0) return false; const bool f = inv.fav[i]; inv.fav[i] = false; return f; }
    bool toggleFav(Stack* p);

    // Stapel aus der Hand auf einen Platz legen (wie inv.tapStack) und den Stern mitnehmen bzw. tauschen
    void placeHeld(Stack& target);
    void allOut() { if (screenMode == 3) Inventory::moveAll(openChest().slots, CHEST_SLOTS, inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N); else inv.allFromBag(); }
    int bookReturn = 0, bookPage = 0, bookSel = -1;  // Rezeptbuch: Rücksprung-Bildschirm, Seite, gewähltes Rezept
    int bookQty = 1;                                  // so oft soll das gewählte Rezept hergestellt werden (jedes weitere Antippen +1)
    bool bookOnlyCraftable = true;                    // Rezeptbuch zeigt zunächst nur, was mit dem aktuellen Inventar baubar ist

    // ab 1.74 Lieblingsrezepte (Stern): stehen in jeder Liste oben; gespeichert in options.cfg (Ergebnis << 16 | dmg)
    std::vector<uint32_t> bookFavs;
    static uint32_t favKey(const Recipe& r) { return (uint32_t(r.out) << 16) | r.outDmg; }
    bool isFav(const Recipe& r) const { return std::find(bookFavs.begin(), bookFavs.end(), favKey(r)) != bookFavs.end(); }
    void toggleFav(const Recipe& r);

    // ab 1.87 Chitinverband ebenso über einen Knopf (VERBINDEN) an derselben Stelle: Anlegen dauert BANDAGE_TIME (doppelt so lang),
    // die Hand wickelt den Verband in Kreisen um den Arm, erst dann heilt er. Antippen des Bildschirms legt ihn nicht mehr an.
    static constexpr float BANDAGE_TIME = 2.5f;
    static bool isBandage(const Stack& s) { return !s.empty() && s.type == CHITIN_BANDAGE; }
    float eatDur() const { return isBandage(eatStack) ? BANDAGE_TIME : EAT_TIME; }
    float eatT = -1.f;   // < 0: isst gerade nicht
    int eatSlot = -1, eatChews = 0;
    Stack eatStack;
    float eatCrumbT = 0.f;
    static bool edible(const Stack& s) { return !s.empty() && (isX(s, XI_MUSHROOM) || vegKind(s) >= 0 || isX(s, XI_SOUP) || (foodHeal(s.type) > 0 && s.type != CHITIN_BANDAGE)); }
    bool eatUseful(const Stack& s) const { return isX(s, XI_MUSHROOM) || isX(s, XI_SOUP) || hp < MAX_HP; }  // satt: Fleisch, Fisch, Gemüse bringen nichts, Leuchtpilz und Suppe immer
    bool showEatBtn() const { return !invOpen && !dead && riding < 0 && !seated && !noclip && (edible(inv.slots[selected]) || isBandage(inv.slots[selected])); }
    void startEat();
    void updateEating(float dt);
    void spawnEatCrumbs(int count);
    void finishEat();
    float eatBtnX() const { return exitBtnX(); }
    float eatBtnY() const { return exitBtnY(); }

    // ----- ab 1.80 Gießkanne: Knopf GIESSEN über dem Sprung-Knopf (an der Stelle von ESSEN). Die Figur kippt die Kanne
    // WATER_TIME Sekunden lang, Wasser rinnt aus dem Ausguss; auf halbem Weg wird ein Feld von 3 x 3 Blöcken um die anvisierte
    // Stelle nass: Erde mit freier Oberseite (auch unter Gemüse und Baumwolle). Nasse Erde ist dunkler; Gemüse darauf wächst
    // 30 % schneller. Sie trocknet, wenn die Pflanze die nächste Stufe erreicht, nackte Erde nach einer Weile von selbst.
    // Regen macht Beete unter freiem Himmel ebenso nass.
    static constexpr float WATER_TIME = 1.2f, WATER_AT = 0.62f, WET_GROWTH = 1.3f;
    float waterT = -1.f;  // < 0: gießt gerade nicht
    int waterSlot = -1;
    bool waterDone = false, waterHasTarget = false;
    int waterX = 0, waterY = 0, waterZ = 0;
    float rainWetT = 0.f;
    bool holdingCan() const { return isX(inv.slots[selected], XI_CAN); }
    bool showWaterBtn() const { return !invOpen && !dead && riding < 0 && !seated && !noclip && holdingCan(); }
    float waterBtnX() const { return exitBtnX(); }
    float waterBtnY() const { return exitBtnY(); }
    float canTilt() const;
    bool soilOpen(int x, int y, int z) const;
    bool soilWet(int x, int y, int z) const { return world.get(x, y, z) == DIRT && (world.getMeta(x, y, z) & DIRT_WET); }

    // Mitte des Gießfelds aus dem anvisierten Block: auf ein Beet zielt man meist auf die Pflanze, die Erde liegt darunter
    bool waterTarget(int& cx, int& cy, int& cz) const;

    // Gießt das Feld 3 x 3 um (cx, cy, cz): je Spalte die oberste freie Erde von cy + 1 bis cy - 1. Ergebnis: nass gemachte Blöcke
    int waterArea(int cx, int cy, int cz, std::vector<std::array<int, 3>>* hit = nullptr);
    void startWatering();
    V3 spoutPos() const;
    void spawnPour(int count);
    void updateWatering(float dt);

    // ----- Rezeptbuch (Bildschirm 4): alle Rezepte, Zutaten ansehen, per Knopfdruck ins Gitter legen -----
    static constexpr int BOOK_COLS = 9, BOOK_ROWS = 4, BOOK_PER = BOOK_COLS * BOOK_ROWS;  // ab 1.52 neun Spalten: je Werkzeugart Holz -> Azurit in einer Zeile

    // ab 1.73 Rubriken über der Liste: alles, Werkzeuge und Rüstung, Blöcke, Möbel, Sonstiges
    static constexpr int BOOK_CATS = 5;
    static const char* bookCatName(int c) { static const char* N[BOOK_CATS] = {"ALLES", "AUSRUESTUNG", "BLOECKE", "MOEBEL", "SONSTIGES"}; return N[c]; }  // ab 1.85 Ausrüstung statt Werkzeuge
    int bookCat = 0;
    static int recipeCat(const Recipe& rc);

    // ab 1.73: Kunststoff-Rezepte einer Farbe zeigt die Liste "alle" nur, wenn man Kunststoff dieser Farbe hat (weiß immer)
    bool ownsGranulate() const;
    bool ownsPlasticColor(int c) const;
    struct BookGeo { float s, g, step, x0, top, gridW, detX, navY, ns, backX, prevX, nextX, filtX, fillX, fillW, arrW, tabY, tabH, tabW, tabX[BOOK_CATS]; };

    // Rezeptbuch: im Gottmodus "alle Rohstoffe" ein Katalog aller Blöcke und Items (ohne Zutaten), sonst die echten Rezepte
    const std::vector<Recipe>& bookRecipes() const { return godCraft ? creativeRecipes() : recipes(); }

    // ab 1.93: Rezepte schalten sich frei. Ein Rezept steht im Rezeptbuch, sobald man eine seiner Zutaten einmal im Inventar hatte
    // (aufgehoben, hergestellt, aus Truhe oder Ofen genommen). Welten aus älteren Versionen zeigen weiter alle Rezepte.
    std::vector<uint8_t> knownIng = std::vector<uint8_t>(1024, 0);  // je ingKey: schon einmal gehabt
    bool recipesAll = true;   // alles frei (Welten vor 1.93)
    float recipeScanT = 0.f;
    bool recipeKnown(const Recipe& r) const;
    void resetRecipeKnowledge(bool all) { recipesAll = all; std::fill(knownIng.begin(), knownIng.end(), uint8_t(0)); }

    // neue Zutaten im Inventar eintragen; liefert die Zahl der dadurch neu sichtbaren Rezepte (je Ergebnis einmal) und zeigt den Hinweis
    int scanRecipeUnlocks();
    void serializeRecipeKnowledge(std::vector<uint8_t>& d) const;
    void deserializeRecipeKnowledge(const uint8_t*& p, const uint8_t* e);
    bool bookCan(const Recipe& rc, int sets = 1) const { return godCraft ? true : inv.canCraft(rc, sets); }
    int bookMax(const Recipe& rc) const { return godCraft ? std::max(1, stackMax(rc.out, rc.outDmg) / int(rc.n)) : inv.maxSets(rc); }
    bool bookCraft(const Recipe& rc, int sets);
    int craftableCount() const;

    // Rezepte, die das Buch zeigt: nur baubare (mit den Sachen im Inventar und dem Gitter dieses Bildschirms) oder alle
    // ab 1.48 neu geordnet, nach Art statt nach Material: jede Gruppe beginnt (bei "alle Rezepte") in einer neuen Zeile.
    // Grundlagen, Bauen, Gesteine, dann (ab 1.58 nach Material) Werkzeuge, Schwerter und Rüstung aus Holz, Stein, Eisen, Diamant,
    // Feueropal, Glasit, Frostium, Rubin, Azurit, Schatten; Besonderes; im Katalog danach Blöcke, Rohstoffe und Essen.
    // Ab 1.54 ohne Lücken zwischen den Gruppen (die Liste kann trotzdem -1 enthalten; die Zeichenroutinen überspringen sie).
    // ab 1.95 Suche im Rezeptbuch: zeigt nur Rezepte, deren Ergebnis den Suchtext im Namen trägt (deutsch oder englisch)
    std::string bookSearch;
    void setBookSearch(const std::string& s);
    static std::string upperAscii(std::string s) { for (char& c : s) c = char(std::toupper((unsigned char)c)); return s; }
    bool bookSearchHit(const Recipe& r) const;

    // ab 1.96: Ergebnis zwischengespeichert (wird mehrmals je Bild gebraucht: Seitenzahl, Zeichnen, Tippen). Neu berechnet, wenn
    // sich Suche, Rubrik, Filter, Station, Freischaltungen, Lieblingsrezepte oder der Inhalt von Inventar und Truhen ändern.
    struct BookCache { uint64_t key = 0; bool valid = false; std::vector<int> list; };
    mutable BookCache bookCache;
    uint64_t bookListKey() const;
    std::vector<int> bookList() const;
    std::vector<int> bookListCompute() const;

    // ab 1.75: Reihenfolge nach Typen
    static int toolMat(uint8_t t);
    static int bookSortKey(uint8_t t, uint16_t d = 0);
    static int recipeIngredients(const Recipe& rc, Ingr out[9]);

    // ab 1.74: im Modus "alle Rohstoffe" zeigt die Liste trotzdem das echte Rezept an (nur zur Info, hergestellt wird weiter gratis)
    static const Recipe* realRecipeFor(uint8_t out, uint16_t dmg);
    static bool sawRecipe(const Recipe& r) { return r.out == FURNITURE && !furnDmgIsPlastic(r.outDmg) && furnDmgKind(r.outDmg) < FURN_KINDS; }
    static uint8_t smeltSourceFor(uint8_t out);
    int ingredientHave(const Recipe& rc, uint8_t t, uint16_t d = 0) const;

    // ----- ab 1.69 Sägetisch: links alle Möbel (Zeilen: Stuhl, Hocker, Tisch, Kommode, Bank, Couch; Spalten: Holzarten),
    // rechts nur die Kosten und der Knopf zum Herstellen. Kein Crafting-Gitter.
    // ----- Verschlossene Truhen: die Truhen der unterirdischen Räume sind verschlossen (Zustand ROOM_CHEST_META, solange sie nie
    // geöffnet wurden; ab 2.06). Ab 2.09 öffnet sie ein Silberschlüssel aus dem Inventar oder Rucksack (Beute der Gruftschreiter,
    // 5 Prozent); er wird dabei verbraucht, die Truhe bleibt danach für immer offen. (2.06 bis 2.08: Dietrich und Schlossknacken.)
    // ab 2.06 Nachrücken: ist der Stapel in der Hand aufgebraucht (letzter Block gesetzt, letztes Essen gegessen, letzter Stein
    // geschossen) oder das Werkzeug zerbrochen, rückt dasselbe aus dem Inventar nach, sonst aus dem Rucksack. Werkzeuge, Waffen und
    // Rüstung zählen als gleich, wenn die Sorte stimmt (die Abnutzung darf anders sein). Die Hotbar selbst bleibt, wie sie ist.
    int refillSlot = -1;
    Stack refillLast;
    static bool refillSame(const Stack& a, const Stack& b);
    void updateRefill();
    static constexpr float CRYPT_KEY_P = 0.05f;  // ab 2.09 so oft lässt ein Gruftschreiter einen Silberschlüssel fallen
    static bool isSilverKey(const Stack& s) { return !s.empty() && s.type == XITEM && s.dmg == XI_SILVER_KEY; }
    int silverKeyCount() const;
    bool useSilverKey();
    bool roomChestLocked(int x, int y, int z) const { return isChest(world.get(x, y, z)) && world.getMeta(x, y, z) == wgen::Gen::ROOM_CHEST_META; }
    void openLock(int x, int y, int z);

    struct SawGeo { float s, g, step, x0, top, gridW, gridH, detX, detW, cs, costY, btnY, btnH, closeX, closeS; };
    void bookDoCraft(int sets);

    // Inventar per Finger: Stapel ziehen und Doppeltippen zum Teilen | Stapel antippen und ziehen: er folgt dem Finger; Loslassen auf einem Platz legt ihn ab (auch ...
    bool invTouchActive() const;

    // Darf dieser Stapel in diesen Rüstungsplatz? (slot zeigt in inv.armor)
    // Sonderplätze (kind 7): Rüstung und Zweithand nehmen nur Passendes an
    bool specialSlot(const Stack* p) const { return (p >= inv.armor && p < inv.armor + 4) || p == &inv.offhand; }
    bool fitsArmorSlot(const Stack& st, const Stack& slot) const;
    int slotUnder(float x, float y) const;
    bool overTrash(float x, float y) const;
    void finishSlotPress(Touch& tc);

    // Grabstein: alles zurück ins Inventar (Rüstung in freie Rüstungsplätze, Fackeln in die leere Zweithand); was nicht passt, bleibt
    void graveTakeAll();

    // ab 1.62: alle Truhen im Umkreis von 16 Blöcken um die Werkbank liefern Zutaten fürs Rezeptbuch
    static constexpr int TABLE_CHEST_R = 16;
    void gatherTableChests(int x, int y, int z);
    void openScreen(int mode);
    void openInventory() { openScreen(0); }
    double bagHintUntil = 0.0;  // Hinweis "Rucksack erst leeren" im Inventar
    void bagFullHint() { bagHintUntil = clockT + 2.5; sfx.playFx(FX_CLICK, 0.2f); }
    void bagBack() { inv.closeHeld(); handOrigin = nullptr; screenMode = 0; inv.atTable = false; inv.ext.clear(); }
    void openBag() { if (inv.hasBag()) { inv.closeHeld(); handOrigin = nullptr; screenMode = 7; } }

    // Rezeptbuch öffnen. Ein Stapel in der Hand (z.B. gerade aus der Hotbar gegriffen) kommt vorher zurück ins Inventar,
    // sonst würde das Buch ihn bei den Zutaten nicht mitzählen.
    // ab 1.71: von der Werkbank aus führt Zurück aus der Liste ganz hinaus (es gibt keinen Werkbank-Bildschirm mehr), vom Inventar
    // aus zurück ins Inventar
    void bookBack() { if (kbOpen && kbFor == 2) { kbOpen = false; kbFor = 0; } if (bookReturn == 1) closeInventory(); else screenMode = bookReturn; }
    void openBook();
    void closeInventory();
