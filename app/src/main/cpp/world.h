// Welt: Chunks laden und nachladen, Blöcke abbauen und setzen, Pflanzen, Wetter, Schwefelbruch. Erzeugt wird das Gelände
// in core/WorldGen.h.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in world.cpp.

    World world{1337};

    // ab 1.85: die Schwefeltiefe ist eine eigene Welt. otherWorld ist die gerade nicht betretene Welt (ihre veränderten Chunks
    // bleiben im Speicher und werden mitgespeichert); ihre Tiere, Gegenstände am Boden und Ballons/Flöße warten in den Ablagen.
    // Die Koordinaten beider Welten überschneiden sich nicht (Schwefeltiefe bei x 36864 bis 65536, dort ist die Oberwelt zu Ende).
    World otherWorld{1337};

    // Hintergrund-Threads fürs Erzeugen und Meshen (siehe ChunkWorker.h)
    ChunkWorkers workers;
    uint32_t genEpoch = 1;                          // neue Welt = neue Epoche
    uint64_t meshSeq = 0;
    std::unordered_set<int64_t> pendingGen, pendingMesh, pendingEdit;  // Chunks, für die gerade ein Auftrag läuft

    // ab 1.73: fertige Meshes nach einer Änderung durch den Spieler werden zurückgehalten, bis alle Aufträge dieser Änderung fertig sind
    // (Block an einer Chunk-Grenze: beide Chunks erscheinen im selben Bild, sonst sah man kurz durch die Lücke ins Leere)
    std::vector<MeshResult> heldEdits;
    std::unordered_set<int64_t> editChunks;  // ab 1.80: Chunks der letzten Spieler-Änderungen (siehe stream)
    double editChunksT = -10.0;
    double heldEditsT = 0.0;
    std::vector<std::array<int, 3>> respawnCores;   // gesetzte Respawnkerne (im Spielstand gespeichert)
    GraveMap graves;                                // Grabsteine mit Inhalt (im Spielstand gespeichert)
    std::array<int, 3> lastDeath{0, -1, 0};          // ab 1.62: Grab des letzten Todes (y < 0: keins); auf der Karte markiert
    std::array<int, 3> graveKey{};                  // geöffneter Grabstein
    std::vector<std::pair<int, int>> offsets;  // Chunk-Offsets, nah -> fern
    Mesh scratch;
    World::SpawnSearch spawnSearch;           // Suche nach dem Startpunkt einer neuen Welt (über mehrere Frames)
    int loadStage = 0;                        // 0 Startpunkt suchen, 1 Umgebung erzeugen
    std::vector<std::pair<int, int>> preload;
    size_t preloadIdx = 0;

    // Tag und Nacht, Laubzerfall, Setzlinge, Gegenstände am Boden, Kamera
    float worldTime = 120.f;                  // Sekunde im 25-Minuten-Zyklus (0 = Sonnenaufgang)
    double clockT = 0;                        // Spielzeit in Sekunden (läuft nur im Spiel)
    struct LeafTask { double due; int x, y, z; bool operator>(const LeafTask& o) const { return due > o.due; } };
    std::priority_queue<LeafTask, std::vector<LeafTask>, std::greater<LeafTask>> leafQ;  // Laub, das bald verschwindet
    std::unordered_set<uint64_t> leafQueued;
    std::unordered_set<int64_t> leafScanned;  // geänderte Chunks, die schon auf verwaistes Laub geprüft wurden
    double lastLeafSnd = 0;
    float grassT = 0.f;                       // Takt fürs Graswachstum
    struct Sapling { int x, y, z; float remaining; };  // gepflanzter Setzling, Restzeit bis zum Baum in Sekunden
    std::vector<Sapling> saplings;
    void rebuildOffsets();

    // ab 1.66: Reihenfolge fürs Laden und Meshen: wie offsets nach Entfernung, aber was vor einem liegt, kommt früher dran
    // (Chunks im Blickfeld zählen nur 55 % ihrer Entfernung, seitliche 80 %, dahinter 115 %; die nächsten 2 Chunks immer zuerst).
    // Neu sortiert, wenn sich die Blickrichtung um mehr als 15 Grad dreht.
    SnapCache snapCache;  // ab 1.66: gemeinsame Chunk-Schnappschüsse fürs Meshen

    // ab 1.66: Blockänderungen bündeln. Ändert sich ein Chunk fortlaufend (Laubzerfall, Wachstum, Lava, Gras), wird er erst neu
    // gebaut, wenn 0,1 s lang nichts mehr dazukam, spätestens aber nach 0,3 s - statt nach jeder einzelnen Änderung.
    struct RemeshWait { uint32_t uid = 0, seq = 0; double first = 0.0, last = 0.0; };
    std::unordered_map<int64_t, RemeshWait> remeshWait;
    bool remeshSettled(int64_t k, const Chunk& c);
    std::vector<std::pair<int, int>> loadOrder;
    float loadOrderYaw = 1e9f;
    void updateLoadOrder();

    // ab 1.85: nach dem Laden die beiden Welten einrichten
    void splitWorldsAfterLoad();

    // ab 1.85: in die andere Welt wechseln (Portal, Wiederbeleben)
    bool switchWorld(bool toSulfur);
    int travelLoad = 0;  // ab 1.85: Ladebildschirm beim Weltwechsel (1 in die Schwefeltiefe, 2 in die Oberwelt)
    void beginTravelLoading(int kind);

    // Regen (in den Regen-Biomen) macht wachsende Beete unter freiem Himmel nass; alle 2 Sekunden geprüft
    void updateRainSoil(float dt);
    uint32_t randomSeed() const;
    void requestStart(int slot);
    uint32_t loadingSeed() const;

    // Weltplatz öffnen: vorhandene Welt laden, sonst eine neue mit zufälligem Seed beginnen
    // Weltplatz öffnen; die Einstellungen (alle Rohstoffe, unsterblich, Inventar behalten) kommen aus worldN.cfg
    // ab 2.03 Mehrspieler: ein Mitspieler öffnet die Welt des Gastgebers (Einstellungen, Seed und Spielstand kommen über das Netz;
    // slot = -1, gespeichert wird nichts)
    const std::vector<uint8_t>* mpJoinBlob = nullptr;
    WorldCfg mpJoinCfg;
    uint32_t mpJoinSeed = 0;
    void startSlot(int slot);

    // Neue Welt (ab 1.47 in vier Stufen, der Ladebalken zeigt den Fortschritt):
    //  -1 Start-Biom suchen (nur Rauschen), 0 Startpunkt suchen, 1 Umgebung erzeugen, 2 Sichtkreis erzeugen und meshen.
    // Je Frame nur ein paar Millisekunden Arbeit, damit der Ladebildschirm flüssig bleibt.
    bool pendingNew = false, pendingSeedSet = false;
    uint32_t pendingSeed = 0;
    int pendingBiome = -1, startBiome = -1;
    World::BiomeFind biomeFind;
    int loadMeshDone = 0, loadMeshTotal = 0;
    bool loadExisting = false;  // ab 1.48: vorhandene Welt wird geladen (nicht erstellt)
    double loadT0 = 0.0;
    static constexpr int LOAD_RADIUS_FAR = 6;       // ab 2.33 so viele sind es ohne RAYTRACING, wenn es schnell genug geht
    static constexpr double LOAD_EXTRA_S = 10.0;    // ab 2.33 höchstens so lange wartet der Ladebildschirm auf alles außer dem inneren Kreis
    static constexpr double LOAD_LOD_S = 6.0;       // ab 2.33 davon höchstens so lange auf die ferne Landschaft
    static constexpr int LOAD_WARM_FRAMES = 4;      // ab 2.33 Bilder der Welt hinter dem Ladebildschirm
    double loadCoreT = -1.0;                        // seit wann der innere Kreis (LOAD_RADIUS) fertig ist
    int loadPrepLeft = 0, loadPrepTotal = 0, loadWarm = 0;
    static constexpr int LOAD_RADIUS = 4;  // so viele Chunks um den Startpunkt sind fertig, bevor das Spiel beginnt
    void updateLoading();

    // ----- Laubzerfall, Setzlinge, Gegenstände am Boden -----
    static uint64_t posKey(int x, int y, int z) { return (uint64_t(x + 1048576) << 36) | (uint64_t(z + 1048576) << 8) | uint64_t(y); }

    // Laub im Quader, das keinen Anschluss an einen Stamm mehr hat, verschwindet nach und nach (nach 2,4 bis 30 Sekunden)
    void scheduleOrphansIn(int x0, int y0, int z0, int x1, int y1, int z1);
    void processLeafDecay();
    bool chunkAwake(const Chunk& c);
    void updateGrass(float dt);

    void plantSapling(int x, int y, int z) { saplings.push_back({x, y, z, 300.f * (0.85f + 0.30f * frand())}); }  // etwa 5 Minuten
    void removeSaplingAt(int x, int y, int z) {
        saplings.erase(std::remove_if(saplings.begin(), saplings.end(), [&](const Sapling& sp) { return sp.x == x && sp.y == y && sp.z == z; }), saplings.end());
    }

    struct WorldBuf {  // Anbindung der Weltkoordinaten an die Baumform aus WorldGen.h
        World& w;
        uint8_t get(int x, int y, int z) const { return w.get(x, y, z); }
        void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b); }
    };

    // Grassorte an einer Stelle (ab 1.52): eigene Grasblöcke direkt, natürliches Gras nach Biom (Rubin- und Azurwald färben es)
    uint8_t grassKind(uint8_t b, int x, int z, uint8_t meta = 0) const;
    Stack grassSeedFor(uint8_t b, int x, int z, uint8_t meta = 0) const;
    static uint8_t saplingFor(uint8_t leaves);
    static uint8_t leavesFor(uint8_t sapling);

    // Boden, auf dem ein Setzling wächst: Gras und Erde, die Palme auch auf Sand, das Nadelholz auch auf Schnee
    static bool saplingSoil(uint8_t sapling, uint8_t below);
    bool growSapling(Sapling& sp);

    // ab 1.78 Gemüse wächst in 20 bis 30 Stunden Spielzeit (eine Stunde = CYCLE / 24, eine Minute echte Zeit), in zwei Schritten
    float vegStageTime() { return daynight::CYCLE / 24.f * (20.f + 10.f * frand()) * 0.5f; }
    void updateSaplings(float dt);

    // Der Block wird erst nach seiner Abbauzeit zerstört (siehe update): Splitter, Einsammeln, Werkzeug nutzt sich ab
    double lastEditT = -10.0;  // ab 1.55: letzte Änderung durch den Spieler (nur dann wird ein Chunk sofort im Haupt-Thread neu gebaut)

    // ab 1.80: solange ein Spieler-Eingriff läuft, schreibt die Welt die geänderten Spalten mit (siehe stream)
    struct EditRecord { World& w; explicit EditRecord(World& ww) : w(ww) { w.recordEdits = true; } ~EditRecord() { w.recordEdits = false; } };
    void breakBlock(int x, int y, int z);

    // ab 1.75: ein Großpilz fällt als Ganzes, wenn man Stiel oder Hut abbaut: alle zusammenhängenden Stiel- und Hutblöcke in der Nähe (höchstens 160) verschwinden mit ...
    void fellMushroom(int x, int y, int z);

    // Berührt der Spieler Wasser? Füße, Körpermitte oder Kopf
    bool touchesWater() const;

    // Entfernt einen Block: Splitter, Klang, Gegenstände zum Einsammeln, und was daran hing (Fackel, Setzling, Busch, Leitern)
    void removeBlockWithDrops(int x, int y, int z, uint8_t b, bool harvest, bool loud);

    // Schaden nehmen: Rüstung fängt einen Teil ab (3,5 % je Rüstungspunkt) und nutzt sich dabei ab
    // ab 1.94 Todesursache für den Todesbildschirm: CAUSE_* oder CAUSE_MOB + Tierart
    enum : int { CAUSE_NONE = 0, CAUSE_FALL, CAUSE_LAVA, CAUSE_FIRE, CAUSE_SUD, CAUSE_DROWN, CAUSE_OIL, CAUSE_PVP /* ab 2.04 */, CAUSE_MOB = 100 };
    int deathCause = CAUSE_NONE;

    // Goldadler erscheinen bei Inseln in der Nähe (höchstens so viele wie Inseln, insgesamt 3), sitzend auf ihrer Insel
    // ===== ab 1.81 Schwefeltiefe: Schwefelloch, Basaltkoloss, Glimmauge, Nebelkugeln, Nebel über dem Sud =====
    std::array<int, 3> lastPortal{{0, -1, 0}};  // Schwefelloch der Oberwelt, durch das man zuletzt hinein ist (y < 0: keins bekannt)
    float portalFade = 0.f, portalCd = 0.f;     // grüner Übergang; Sperre nach einem Wechsel
    float sulfurSpawnT = 0.f, sudMistT = 0.f;

    // ab 1.82 (Zutritt nur mit Schattenrüstung): viel zäher und stärker; Treffer gegen sie zählen nur halb
    static constexpr float WALKER_HP = 400.f, EYE_HP = 400.f;  // ab 1.88 je 400 HP (vorher 1600 und 640)
    static constexpr float WALKER_DMG = 30.f, ORB_DMG = 16.f;  // alte Einheiten: 300 bzw. 160 HP vor der Rüstung (Schattenrüstung: 45 bzw. 24)
    static constexpr float SULFUR_HIT_MUL = 0.5f;

    // ab 1.85 Basaltkönig. Ab 1.94 deutlich leichter: 4000 HP (vorher 6000), Schlag 120 HP und Nebelkugel 70 HP vor der Rüstung
    // (vorher 400 und 240; mit voller Schattenrüstung jetzt 18 bzw. gut 10 statt 60 bzw. 36, also etwa elf Schläge bis zum Tod)
    static constexpr float WARDEN_HP = 4000.f, WARDEN_DMG = 12.f, WARDEN_ORB_DMG = 7.f;
    struct MistOrb { V3 p, v; float life; float dmg = 16.f; float size = 1.f; };  // dmg/size ab 1.85 (Basaltkönig)
    std::vector<MistOrb> mistOrbs;
    bool inSulfurNow() const { return world.worldMode() == wgen::Gen::WM_AUTO ? sulfur::inZoneX(int(std::floor(pos.x))) : world.isSulfurWorld(); }  // ab 1.85 eigene Welt

    // Mitte der 3 x 3 Öffnung und Bodenhöhe des Schwefellochs, in dessen Nebel die Zelle liegt
    bool portalAt(int x, int y, int z, int& cx, int& fy, int& cz) const;

    // Springt man ins Schwefelloch und versinkt bis zur Brust im Nebel, geht es in die andere Welt
    void checkPortal(float dt);
    void travelPortal(int hx, int fy, int hz);

    // ----- ab 1.70: Beute der Truhen in unterirdischen Räumen -----
    // Die Welterzeugung markiert solche Truhen mit Zustand 1. Beim ersten Öffnen (oder Abbauen) wird der Inhalt gewürfelt und
    // die Markierung gelöscht; danach ist es eine gewöhnliche Truhe.
    static constexpr float ROOM_ACC_P = 0.5f;
    void fillRoomLoot(Chest& ch);
    void ensureRoomLoot(int x, int y, int z);

    // ab 1.69: Möbel, freie Glasscheiben und Eimer setzen |
    bool freeCellFor(int x, int y, int z) const;
    void placeFurniture(int bx, int by, int bz);

    // Freie Glasscheibe: quer zur Blickrichtung, am nahen Rand, in der Mitte oder am fernen Rand des Blocks
    int paneSegAt(const V3& e, const V3& d, int cx, int cy, int cz) const;
    bool addPaneAt(const V3& e, const V3& d, int cx, int cy, int cz, int mat = 0);
    void placePane(const RayHit& h, const V3& e, const V3& d, int bx, int by, int bz);

    // Eimer: leer nimmt er die erste Quelle (Wasser, Erdöl, Lava) im Blick auf; voll gießt er eine Quelle aus
    bool useBucket(const RayHit& h);
    void doPlace(bool attack = true);

    // Chunks nachladen: Erzeugen und Meshen laufen in Hintergrund-Threads; hier werden nur Aufträge vergeben,
    // fertige Chunks übernommen und fertige Meshes hochgeladen (mit Zeitbudget, damit kein Bild zu lange dauert).
    static constexpr size_t GEN_MAX = 6;  // höchstens so viele Chunks gleichzeitig in den Erzeuger-Threads

    // fertig erzeugte Chunks aus den Erzeuger-Threads einhängen (ohne Grafik: geht auch, wenn die App im Hintergrund ist)
    void takeGenerated();

    static constexpr int TAKE_PER_FRAME = 2;  // ab 2.08
    void stream();

    // ab 1.72 Wetter: Zeitplan, Höhen der Spalten (kein Regen unter Dächern), Geräusche (Regen, Sandsturm; Schnee und Asche still)
    int weatherHere() const;

    // ab 1.75: Hall in Höhlen. Alle 0,3 s: über dem Kopf und an vier Stellen ringsum nach oben schauen. Ist überall eine Decke und
    // liegt man unter der Oberfläche, hallen alle Geräusche (Schritte, Abbauen, Monster); je tiefer und geschlossener, desto mehr.
    float caveCheckT = 0.f, caveReverb = 0.f;
    float caveEnclosure() const;
    float caveFogAmt = 0.f, caveFogTarget = 0.f;  // ab 1.79
    void updateWeather(float dt);

    // Grauer Himmel im Aschebiom (ab 1.43): Ziel aus 5 Stichproben um den Spieler (alle 0,3 s), weich über die Zeit angeglichen
    float ashSky = 0.f, ashSkyTarget = 0.f;
    double ashSkyNext = 0.0;
    bool ashSkyInit = false;
    void updateAshSky(float dt);
    float wxFogMul = 1.f, wxLight = 1.f, wxCloud = 1.f, wxHide = 0.f;  // ab 1.72, je Bild aus dem Wetter
    static constexpr float WX_ALPHA[weather::KINDS] = {0.42f, 0.95f, 0.92f, 0.34f};  // Deckkraft der Teilchen
