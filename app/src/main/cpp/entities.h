// Tiere und bewegliche Dinge: Tiere und ihre KI, Kampf, Teilchen, Gegenstände am Boden, Ballons, Flöße, Zauber und
// Geschosse.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in entities.cpp.

    std::vector<Particle> particles;
    std::vector<Vertex> pv;         // Scratch: Partikel-Quads

    // Tiere (Mobs.h): alle gespeichert; nur in der Nähe des Spielers bewegt und gezeichnet
    std::vector<Mob> mobs;

    // ab 1.61: Heißluftballons (gespeichert), der Ballon, in dem der Spieler sitzt (-1 = keiner), Höhensteuerung (+1 hoch, -1 runter)
    std::vector<Balloon> balloons;
    std::vector<Mob> otherMobs;          // ab 1.85 Tiere der anderen Welt
    std::vector<Balloon> otherBalloons;  // ab 1.85 Ballons und Flöße der anderen Welt
    bool ridingRaft() const { return riding >= 0 && riding < int(balloons.size()) && balloons[size_t(riding)].isRaft(); }  // ab 1.74
    int riding = -1;
    bool seated = false;
    int seatX = 0, seatY = 0, seatZ = 0;  // ab 1.69: sitzt auf einem Stuhl, Hocker, einer Bank oder Couch
    int sawKind = FK_CHAIR, sawWood = 0;                       // ab 1.69: im Sägetisch gewähltes Möbel
    float balVert = 0.f;
    int balBreak = -1;     // Ballon, der gerade abgebaut wird
    float balProg = 0.f;

    // ab 1.61: geschossene kleine Steine der Steinschleuder
    struct Pebble { float x, y, z, vx, vy, vz, life; };
    std::vector<Pebble> pebbles;
    double lastShotT = -10.0;
    float eagleSpawnT = 0.f;
    std::unordered_set<int64_t> spawnedChunks;  // Chunks, die ihre Tiere schon bekommen haben (beim ersten Laden)
    float mobSpawnT = 0.f;
    uint32_t mobRng = 0x9E3779B9u;
    float mrnd() { mobRng ^= mobRng << 13; mobRng ^= mobRng >> 17; mobRng ^= mobRng << 5; return float(mobRng & 0xFFFFFF) / 16777216.f; }
    struct ItemDrop { V3 p, v; uint8_t type; float age, phase; uint8_t count = 1; uint16_t dmg = 0; V3 pp{0, 0, 0}; bool hasPrev = false; };  // Gegenstand am Boden (pp: Lage vor dem letzten Takt)
    std::vector<ItemDrop> drops;
    std::vector<ItemDrop> otherDrops;  // ab 1.85 Gegenstände am Boden der anderen Welt
    bool calmMobs() const { return peaceful || godImmortal; }

    // Tier zum Zeichnen: Lage, Blickrichtung und Laufphase zwischen dem vorletzten und letzten Welttakt
    Mob interpMob(const Mob& m) const;

    // ab 1.62: kleine rote Blutpartikel, wenn ein Tier getroffen wird (nicht bei Geist und Qualle)
    void spawnBlood(float x, float y, float z, int count = 10);
    void spawnBreakParticles(int bx, int by, int bz, uint8_t block, int count = 16);
    void updateParticles(float dt);
    void spawnDropStack(const Stack& st, float x, float y, float z);
    void spawnDrop(uint8_t type, float x, float y, float z);

    static constexpr float MAGNET_R = 4.5f;  // ab 1.67
    bool canTake(uint8_t type, uint16_t dmg) const;

    // ab 2.03 in festen Teilschritten (höchstens 1/60 s): fallende Gegenstände rutschen bei einem Ruckler nicht mehr durch den Boden
    static constexpr float DROP_SUBSTEP = 1.f / 60.f;
    void updateDrops(float dt);
    void updateDropsStep(float dt);

    // Gras wächst langsam auf Erde nach (zufällige Wachstumsschritte): Alle 0,25 s werden in jedem Chunk um den Spieler
    // (5 Chunks Umkreis) 6 zufällige Spalten angesehen. Ist dort der oberste feste Block Erde, die Licht von oben bekommt
    // (nur Luft, Laub, Glas, Fackeln usw. darüber), und liegt Gras in der Nähe (1 Block seitlich, 1 tiefer bis 3 höher),
    // wird sie mit 20 % Wahrscheinlichkeit zu Gras. Jede Spalte kommt so etwa alle 10 s dran: ein Erdfleck neben Gras
    // ist im Schnitt nach etwa einer Minute grün, eine größere Fläche wächst von den Rändern her langsam zu.
    // Umgekehrt wird Gras unter einem darauf gesetzten festen Block wieder zu Erde.
    // ab 1.66: Leerlauf für ruhende Chunks. Gras wächst nur dort weiter, wo sich in den letzten 5 Minuten etwas geändert hat
    // (abgebaut, gesetzt, gewachsen, Gras selbst ...); unberührte Chunks aus der Weltgenerierung bleiben ganz in Ruhe.
    // Lava, Laubzerfall und Setzlinge laufen ohnehin nur über ihre Warteschlangen bzw. Listen.
    struct ChunkAct { uint32_t uid = 0, seq = 0; double t = -1e9; };
    std::unordered_map<int64_t, ChunkAct> chunkAct;
    int awakeChecks = 0, awakeSkips = 0;  // (für Tests)

    // Kurz antippen: Werkbank/Ofen/Truhe anvisiert -> Bildschirm öffnen, sonst den Block aus der Hotbar setzen | Tiere | Biom eines Chunks aus der Oberfläche (4x4 ...
    int chunkMobType(int cx, int cz, uint8_t& ground) const;

    // Gruppe von 2-4 Tieren in diesem Chunk (nur passender Boden, 2 freie Blöcke darüber)
    void spawnPack(int cx, int cz);

    // Gruftschreiter (ab 1.44, vorher Grottenratten): nur in Höhlen. Alle 5 s, wenn in der Nähe weniger als 4 sind, wird an einer zufälligen Stelle 12-40
    // Blöcke vom Spieler entfernt ein Gruftschreiter gesetzt: freie Zelle (2 hoch) auf einem Steinblock, mindestens 6 Blöcke unter der
    // Oberfläche und (ab 1.34) in völliger Dunkelheit, in allen Biomen.
    float ratSpawnT = 0.f;
    double lastAttackT = -10.0;  // letzter Schlag des Spielers gegen ein Tier
    struct RatLight { bool valid = false; int cx = 0, cz = 0; bool lit = false; SkyField sky; LightField torch; } ratLight;
    bool lightCache(int x, int z);
    bool absoluteDark(int x, int y, int z);
    static constexpr int MOB_CHUNKS = 4;                      // Tiere leben nur bis 4 Chunks um den Spieler (ab 1.35)
    static constexpr float MOB_RANGE = MOB_CHUNKS * 16.f;
    void spawnRats(float dt);

    // Geist (ab 1.53): nur nachts, an der Oberfläche an Stellen ohne jedes Fackel-/Lavalicht; 16-40 Blöcke vom Spieler entfernt.
    // Bei Tagesanbruch versinken alle im Boden. Ab 1.54 häufiger (alle 20 s ein Versuch mit 50 %, höchstens 2 in der Nähe,
    // 24 Stellen je Versuch); im Wald wird unter den Baumkronen gesucht (vorher scheiterte dort fast jeder Versuch am Laub).
    // ab 1.73 noch häufiger: alle 12 s ein Versuch mit 70 %, höchstens 4 in der Nähe
    // ab 1.94: Geist, Mumie, Troll und Yeti erscheinen alle gleich oft, jeweils in ihren Gegenden: alle 15 s ein Versuch mit 60 %,
    // höchstens 3 in der Nähe (vorher Geist 12 s, 70 %, 4; Troll 18 s, 55 %, 3; Yeti 30 s, 40 %, 2)
    static constexpr float NIGHT_SPAWN_EVERY = 15.f, NIGHT_SPAWN_P = 0.60f;
    static constexpr int NIGHT_SPAWN_MAX = 3;
    float ghostSpawnT = 0.f;
    void spawnGhosts(float dt);

    // ab 1.72 Mumie: nur nachts in der Wüste, auf Sand an der Oberfläche, 16-40 Blöcke vom Spieler; alle 15 s ein Versuch (60 %),
    // höchstens 3 in der Nähe. Bei Tagesanbruch versinken sie im Sand.
    float mummySpawnT = 0.f;

    // ab 1.89 Magmakrokodil: lebt nur noch an den Lavaseen tief unten (Oberfläche auf Höhe 6). Alle 6 s ein Versuch, höchstens 4 in
    // der Nähe, 12-40 Blöcke vom Spieler entfernt, am Ufer oder in der Lava. Es merkt sich seinen See (tx, tz) und bleibt dort.
    float crocSpawnT = 0.f;
    void spawnCrocs(float dt);
    void spawnMummies(float dt);

    // ab 1.73 Troll (nachts an der Oberfläche in Wald, Rubinwald und Azurwald) und Yeti (ab und zu nachts im Winterwald):
    // 16-40 Blöcke vom Spieler, auf dem Boden unter den Bäumen; bei Tagesanbruch versinken sie wie die Mumie im Boden
    float trollSpawnT = 0.f, yetiSpawnT = 0.f;
    bool spawnNightWalker(uint8_t type, bool (*biomeOk)(int), int maxNear);

    // ab 1.94: Gruftschreiter, Mumie, Troll, Yeti und Geist treffen gleich hart, 50 HP ohne Rüstung (vorher 60 bzw. Troll und Yeti 70)
    static constexpr float NIGHT_HUNTER_DMG = 5.f;
    static bool nightHunter(int t) { return t == MOB_CRYPT || t == MOB_MUMMY || t == MOB_TROLL || t == MOB_YETI || t == MOB_GHOST; }
    static bool trollBiome(int b) { return wgen::isForestBiome(b) || b == int(wgen::SAVANNA); }  // ab 1.94 alle Wälder (auch Rosthain) und die Sonnenheide
    static bool yetiBiome(int b) { return b == int(wgen::TUNDRA) || b == int(wgen::TAIGA); }
    void spawnTrollsYetis(float dt);
    bool noTorchLight(int x, int y, int z);
    void updateMobs(float dt);

    // ab 1.79: besiegte Tiere kippen zur Seite und verblassen (etwa 1,1 s), statt einfach zu verschwinden
    struct Corpse { std::vector<Vertex> v; float x = 0, y = 0, z = 0, ax = 1, az = 0, r = 0.4f, t = 0.f; };
    std::vector<Corpse> corpses;
    static constexpr float CORPSE_TIME = 1.1f;
    void addCorpse(const Mob& m);
    void updateCorpses(float dt);

    // Ecken eines kippenden Tiers: Drehung um die Kante auf der Seite, zu der es fällt (Achse = Blickrichtung)
    static void corpsePose(const Corpse& c, std::vector<Vertex>& out, float& alpha);

    // ab 1.79: weiche runde Schatten unter Tieren, Gegnern, dem Spieler (Außensicht) und Gegenständen am Boden
    std::vector<Vertex> shadowV;
    int shadowCount = 0;  // (für Tests: im letzten Bild gezeichnet)
    void killMob(size_t i);
    static constexpr float LOOT_SOUND_R = 20.f;  // ab 2.01

    // Treffer auf ein Tier (Schlag oder ab 1.61 Stein der Steinschleuder): Schaden, Rückstoß, Flucht bzw. Gegenwehr
    // ab 1.95 Zornstein: bis zu 30 % mehr Nahkampfschaden, je weniger Leben (linear: volles Leben +0 %, fast tot +30 %)
    // ab 2.06: Schattenmantel und Schleiermond halbieren je die Entfernung, aus der Gegner einen bemerken (beide zusammen: ein Viertel)
    float stealthMul() const { return (wearsAcc(ACC_SHADOW) ? ACC_SHADOW_MUL : 1.f) * (wearsAcc(ACC_VEIL) ? ACC_SHADOW_MUL : 1.f); }
    float rageMul() const { return wearsAcc(ACC_RAGE) ? 1.f + ACC_RAGE_MAX * std::max(0.f, std::min(1.f, 1.f - hp / MAX_HP)) : 1.f; }
    static constexpr float ACC_RAGE_MAX = 0.30f, ACC_THORNS_PART = 0.25f, ACC_FIST_KB = 2.6f, ACC_FIST_CD = 0.45f, ACC_SPARK_P = 1.0f,
                           ACC_VENOM_S = 4.f, ACC_MANA_MUL = 1.5f, ACC_SHADOW_MUL = 0.5f, ACC_GILLS_MUL = 4.f, ACC_FALL_MUL = 0.5f, ACC_TIDE_MUL = 2.f;
    void hitMob(size_t best, float dmg, V3 d, bool swordHit, bool melee = false);

    // Antippen trifft ein Tier, wenn es näher ist als der anvisierte Block (Reichweite 4)
    bool tryAttack();

    // ===== ab 1.61: Goldadler =====
    // Lebt auf den fliegenden Inseln: sitzt eine Weile auf einer Insel (Gras oder Baumkrone), fliegt dann langsam mit Flügelschlag
    // und Gleitphasen zu einer anderen Insel in der Nähe. Greift nur an, wenn man ihn angreift (2 HP), lässt 0-1 Feder fallen.
    static constexpr float EAGLE_CRUISE = float(wgen::ISLAND_TOP + 9);  // Reiseflughöhe über den Inseln

    // Landeplatz auf einer Insel: oberster fester Block (auch Laub) an einer zufälligen Stelle nahe der Mitte
    bool eagleSpot(const wgen::Gen::Island& is, float& x, float& y, float& z);
    void eaglePickTarget(Mob& m);
    void updateEagle(Mob& m, float dt, const bool ratProof);

    // ===== ab 1.62: Qualle =====
    bool jellyWater(int x, int y, int z) const { return world.get(x, y, z) == WATER; }
    bool jellyFits(float x, float y, float z) const;
    void updateJelly(Mob& m, float dt);

    // Ein See oder Fluss (kein offenes Meer): in mindestens 5 von 8 Richtungen liegt binnen 64 Blöcken Ufer (1.62: 6 von 8 binnen 32, das schloss die meisten größeren Seen aus)
    bool lakeOrRiver(int x, int y, int z) const;
    float jellySpawnT = 0.f;

    // ===== ab 1.90: Orca =====
    // Lebt im Ozean (eigenes Biom, tiefes Wasser). Schwimmt in allen Tiefen umher und taucht ab und zu auf. Er ist friedlich, bis
    // man ihn trifft: dann verfolgt er den Spieler eine halbe Minute lang im Wasser und beißt (3 Herzen). An Land kann er nicht.
    static constexpr float ORCA_HP = 50.f * HP_SCALE;  // 25 Herzen
    static constexpr float ORCA_BITE = 6.f;            // alte Einheiten: 60 HP, 3 Herzen
    float orcaSpawnT = 0.f;
    bool orcaWater(int x, int y, int z) const { return world.get(x, y, z) == WATER; }
    bool orcaFits(float x, float y, float z, float yaw) const;

    // ab 1.94 ruft der Orca ab und zu leise; ab 1.95 öfter (alle 10 bis 24 s, vorher 25 bis 55 s)
    void updateOrcaCall(Mob& m, float dt);
    void updateOrca(Mob& m, float dt);

    // Erscheinen: höchstens 2 in der Nähe, nur im Ozean, 20 bis 56 Blöcke vom Spieler.
    // ab 1.92 genügt Wasser ab ORCA_MIN_DEPTH Blöcken Tiefe (vorher 8: in flachen Ozeanen erschien kaum einer), mehr Versuche,
    // und solange keiner in der Nähe ist, wird alle 3 statt alle 8 Sekunden gesucht
    static constexpr int ORCA_MIN_DEPTH = 5;
    void spawnOrcas(float dt);

    // ===== ab 1.75 Spinnenhöhle und Pilzhöhle =====
    static constexpr float SPIDER_HP = 3.f * 2.f * HP_SCALE;   // 3 Herzen: schnell besiegt
    static constexpr float QUEEN_HP = 40.f * 2.f * HP_SCALE;   // 40 Herzen: ein Boss
    static int64_t nestKey(int x, int z) { return (int64_t(x) << 32) ^ int64_t(uint32_t(z)); }
    void spawnSpiderAt(float x, float y, float z, bool queen);
    float caveFeatT = 0.f, spiderSpawnT = 0.f;
    int bossIdx = -1;  // Spinnenkönigin, deren Lebensleiste oben steht (-1 = keine)

    // ----- ab 1.79 Funken über Lavaseen, Sporen in der Pilzhöhle -----
    float sporeAcc = 0.f, sporeHallT = 0.f;
    cavefeat::Feature sporeHall;
    bool inSporeHall = false;
    int ambientSparks = 0, ambientSpores = 0;  // (für Tests: bisher erzeugt)
    void updateAmbientParticles(float dt);

    // ----- ab 1.79 Tiere der Umgebung (nur Deko, ohne KI und Kollision, aus flachen Flächen) -----
    // Schmetterlinge am Tag über Gras in Wald, Sonnenheide, Rubin- und Azurwald; Glühwürmchen nachts in den Wäldern;
    // ab und zu ein Vogelschwarm knapp unter den Wolken
    struct Butterfly { V3 p, anchor, target; float yaw = 0, ph = 0, retarget = 0; int col = 0; };
    struct Firefly { V3 p, v; float ph = 0, w = 1, life = 0; bool spore = false; uint8_t kind = 0; };  // spore: Spore der Pilzhöhle (leuchtet ruhig); kind 2 (ab 1.81): Nebelschwade über dem Sud
    struct Bird { V3 p; float ph = 0; };
    struct Flock { std::vector<Bird> birds; V3 dir; float speed = 9.f, travelled = 0.f, length = 260.f; };
    std::vector<Butterfly> butterflies;

    // ab 1.84 Libellen (schwirren über dem Wasser, stehen kurz in der Luft); die Grillen sind ab 1.89 entfernt
    struct Dragonfly { V3 p, anchor, target; float yaw = 0, ph = 0, wait = 0; };
    std::vector<Dragonfly> dragonflies;

    // ab 1.94 Fischschwärme im Ozean: kleine flache Fische (zum Betrachter gedrehte Flächen), die gemeinsam umherziehen; nur Deko
    struct Fish { V3 off; float ph = 0; };
    struct FishSchool { V3 c, anchor, target, dir{1.f, 0.f, 0.f}; float speed = 1.5f, retarget = 0.f; int kind = 0; std::vector<Fish> fish; };
    std::vector<FishSchool> fishSchools;
    bool fishWater(const V3& p) const { return world.get((int)std::floor(p.x), (int)std::floor(p.y), (int)std::floor(p.z)) == WATER; }
    void updateFish(float dt, bool spawnTick);
    void buildFish(const V3& sR, const V3& uU);

    // ab 1.95 Flieger aus Flächen (wie Schmetterlinge): Fledermäuse im Schwefelbruch (flattern unruhig umher, grellgrüne Augen) und Möwen über dem
    // Ozean (kreisen gleitend, schlagen ab und zu mit den Flügeln). Nur Deko, wie Fische und Libellen.
    struct Flyer { V3 p, c, target, v; float ph = 0.f, retarget = 0.f, r = 8.f, ang = 0.f, angV = 0.4f, flapT = 0.f, alt = 0.f; int kind = 0; };
    std::vector<Flyer> flyers;
    static constexpr int FLY_BAT = 0, FLY_GULL = 1;
    bool flyFree(const V3& p) const;

    // Wasseroberfläche (oberster Wasserblock) über dem Grund an x/z, -1 wenn dort kein Wasser ist
    int seaTop(int x, int z) const;
    void updateFlyers(float dt, bool spawnTick);

    // wie Schmetterling und Libelle: zwei angelenkte Flügel, ein flacher Körperstreifen und eine senkrechte Körperfläche, alles nach der Flugrichtung gedreht (6 kleine Flächen ...
    void buildFlyers(const V3& sR, const V3& uU);
    std::vector<Firefly> fireflies;
    std::vector<Flock> flocks;
    float critterT = 0.f, flockT = 40.f;
    static bool butterflyBiome(int b) { return b == int(wgen::FOREST) || b == int(wgen::SAVANNA) || b == int(wgen::RUBY_FOREST) || b == int(wgen::AZURE_FOREST); }
    static bool fireflyBiome(int b) { return b == int(wgen::FOREST) || b == int(wgen::RUBY_FOREST) || b == int(wgen::AZURE_FOREST); }
    void updateCritters(float dt);

    // Flügel: zwei Flächen am Gelenk (Länge hl entlang der Blickrichtung), jede um flap gegen die Waagrechte gekippt
    static void wingPair(std::vector<Vertex>& V, const V3& p, float yaw, float flap, float hl, float len, int tile, float lt, float tl);
    std::vector<Vertex> critterV;
    std::vector<Vertex> puffV;  // ab 1.81 Nebelschwaden (halbdurchsichtig)
    int critterQuads = 0;  // (für Tests: im letzten Bild)
    void buildCritters(const V3& sR, const V3& uU);
    void updateFeatureCaves(float dt);
    void spawnJellies(float dt);

    // ----- Basaltkoloss: läuft langsam; bemerkt er den Spieler, geht er auf ihn zu. Nah genug bleibt er stehen und holt mit dem
    // rechten Arm aus (0,6 s), dann ein langer Schritt und (ab 1.82) ein Schlag gerade nach vorn (60 HP, starker Rückstoß), danach
    // erholt er sich kurz.
    template <class S, class L, class Wt, class A>
    void updateWalker(Mob& m, float dt, const S& solidF, const L& liquidF, const Wt& waterF, const A& lavaF) {
        const float dx = pos.x - m.x, dz = pos.z - m.z, dy = pos.y - m.y, hd = std::sqrt(dx * dx + dz * dz);
        const bool sees = !dead && !calmMobs() && hd < 20.f * (m.chaseT <= 0.f ? stealthMul() : 1.f) && std::fabs(dy) < 8.f;  // ab 1.95 Schattenmantel
        m.modeT += dt;
        m.attackCD = std::max(0.f, m.attackCD - dt);
        if (m.mode == 0) {
            if (sees) {
                m.chaseT = 0.3f; m.idleT = 0.f;
                m.targetYaw = std::atan2(dx, -dz);
                if (hd < 4.4f && std::fabs(dy) < 2.6f && m.attackCD <= 0.f) { m.mode = 1; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
            }
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            return;
        }
        m.chaseT = 0.f; m.panicT = 0.f; m.idleT = 2.f;  // steht (mobUpdate: nur drehen und fallen)
        if (m.mode == 1) {
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.6f) { m.mode = 2; m.modeT = 0.f; m.ty = 0.f; mobSound(m, 0); }
        } else if (m.mode == 2) {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            const MobInfo& mi = mobInfo(m.type);
            const float st = 7.5f * dt, fx = std::sin(m.yaw) * st, fz = -std::cos(m.yaw) * st;  // langer Schritt nach vorn
            if (m.modeT < 0.3f) {
                if (!mobBlocked(solidF, m.x + fx, m.y + 0.01f, m.z, mi.radius, mobColH(m.type))) m.x += fx;
                if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + fz, mi.radius, mobColH(m.type))) m.z += fz;
                m.phase += st * mi.stride;
            }
            if (m.ty < 0.5f && m.modeT >= 0.18f) {  // Treffer: vor ihm, bis 3,4 Blöcke
                m.ty = 1.f;
                const float ex = pos.x - m.x, ez = pos.z - m.z, ed = std::sqrt(ex * ex + ez * ez);
                const float fwx = std::sin(m.yaw), fwz = -std::cos(m.yaw);
                if (!dead && ed < 3.4f && (ed < 0.8f || (ex * fwx + ez * fwz) / ed > 0.1f) && std::fabs(pos.y - m.y) < 2.8f) {
                    { const float hp0 = hp; hurt(WALKER_DMG, false, causeMob(MOB_WALKER)); thornsBack(m, hp0); }
                    // ab 1.82 Rückstoß nach vorn (vom Basaltkoloss weg) und etwas nach oben
                    const float kx = ed > 0.01f ? ex / ed : fwx, kz = ed > 0.01f ? ez / ed : fwz;
                    kbX = kx * 11.f; kbZ = kz * 11.f;
                    vy = std::max(vy, 6.5f); onGround = false;
                    sfx.play(SM_STONE, SK_HIT, 0.9f);
                }
            }
            if (m.modeT >= 0.34f) { m.mode = 3; m.modeT = 0.f; }
        } else {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.9f) { m.mode = 0; m.modeT = 0.f; m.attackCD = 0.6f; }
        }
    }

    // Glimmauge: schwebt einige Blöcke über dem Boden und hält Abstand
    bool lineOfSight(const V3& a, const V3& b) const;
    void updateEye(Mob& m, float dt);
    void updateMistOrbs(float dt);
    void spawnSulfurMobs(float dt);

    // ab 1.85 Salzkrabbe: nur am Ufer auf Salz, nahe am Sud; verhält sich wie die Krabbe und bleibt in der Nähe ihres Fundorts
    void spawnSaltCrab();

    // ----- ab 1.85 Basaltkönig: wartet in der Halle jeder Basaltfestung, bis man sie betritt. Nahkampf wie der Basaltkoloss
    // (Ausholen, Schritt, Schlag), auf Abstand lädt er drei Nebelkugeln und schießt sie fächerförmig. Besiegt bleibt die Halle leer.
    std::set<int64_t> wardensDone;
    std::map<int64_t, float> wardenHpLeft;  // ab 1.94: Leben angeschlagener Basaltkönige je Halle (bleibt beim Verlassen und Neuladen erhalten)
    void noteWardenHp();
    float wardenCheckT = 0.f;

    // ab 1.94: Festungen aus älteren Ständen bekommen die fehlende zweite Treppenreihe vor der Halle nachträglich
    // (nur dort, wo noch Luft ist und der Durchgang daneben unverändert die obere Treppe über einem Ziegel hat)
    std::set<int64_t> fortressStairsDone;
    void patchFortressStairs();
    double rewardMsgUntil = -1.0;
    int rewardPieces = 0;
    void updateWardenSpawn(float dt);
    template <class S, class L, class Wt, class A>
    void updateWarden(Mob& m, float dt, const S& solidF, const L& liquidF, const Wt& waterF, const A& lavaF) {
        const float dx = pos.x - m.x, dz = pos.z - m.z, dy = pos.y - m.y, hd = std::sqrt(dx * dx + dz * dz);
        const bool sees = !dead && !peaceful && hd < 32.f && std::fabs(dy) < 12.f;  // ab 1.87 kämpft er auch bei unendlichem Leben
        m.modeT += dt;
        m.attackCD = std::max(0.f, m.attackCD - dt);
        m.glideT = std::max(0.f, m.glideT - dt);  // Abklingzeit der Nebelkugeln
        const V3 head{m.x, m.y + 4.95f, m.z}, chest{pos.x, pos.y + 1.1f, pos.z};  // ab 1.88 kleiner (Kopf auf 4,95 statt 6,6)
        if (m.mode == 0) {
            if (sees) {
                m.chaseT = 0.3f; m.idleT = 0.f;
                m.targetYaw = std::atan2(dx, -dz);
                if (hd < 5.2f && std::fabs(dy) < 4.5f && m.attackCD <= 0.f) { m.mode = 1; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
                else if (hd > 7.5f && m.glideT <= 0.f && lineOfSight(head, chest)) { m.mode = 4; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
            }
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            return;
        }
        m.chaseT = 0.f; m.panicT = 0.f; m.idleT = 2.f;
        if (m.mode == 1) {
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.7f) { m.mode = 2; m.modeT = 0.f; m.ty = 0.f; mobSound(m, 0); }
        } else if (m.mode == 2) {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            const MobInfo& mi = mobInfo(m.type);
            const float st = 9.f * dt, fx = std::sin(m.yaw) * st, fz = -std::cos(m.yaw) * st;
            if (m.modeT < 0.3f) {
                if (!mobBlocked(solidF, m.x + fx, m.y + 0.01f, m.z, mi.radius, mobColH(m.type))) m.x += fx;
                if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + fz, mi.radius, mobColH(m.type))) m.z += fz;
                m.phase += st * mi.stride;
            }
            if (m.ty < 0.5f && m.modeT >= 0.2f) {
                m.ty = 1.f;
                const float ex = pos.x - m.x, ez = pos.z - m.z, ed = std::sqrt(ex * ex + ez * ez);
                const float fwx = std::sin(m.yaw), fwz = -std::cos(m.yaw);
                if (!dead && ed < 5.2f && (ed < 1.5f || (ex * fwx + ez * fwz) / ed > 0.1f) && std::fabs(pos.y - m.y) < 5.f) {
                    { const float hp0 = hp; hurt(WARDEN_DMG, false, causeMob(MOB_WARDEN)); thornsBack(m, hp0); }
                    const float kx = ed > 0.01f ? ex / ed : fwx, kz = ed > 0.01f ? ez / ed : fwz;
                    kbX = kx * 14.f; kbZ = kz * 14.f;
                    vy = std::max(vy, 7.5f); onGround = false;
                    sfx.play(SM_STONE, SK_HIT, 1.f);
                }
            }
            if (m.modeT >= 0.38f) { m.mode = 3; m.modeT = 0.f; }
        } else if (m.mode == 4) {  // Nebelkugeln laden: die Scherben ziehen sich eng um den Kopf, die Arme heben sich
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.8f) {
                const V3 d = chest - head;
                const float l = std::sqrt(dot(d, d)) + 1e-4f;
                const float baseYaw = std::atan2(d.x, d.z), hl = std::sqrt(d.x * d.x + d.z * d.z) + 1e-4f;
                for (int k = -1; k <= 1; ++k) {  // drei Kugeln im Fächer
                    const float yy = baseYaw + 0.16f * float(k);
                    const V3 dir{std::sin(yy) * hl / l, d.y / l, std::cos(yy) * hl / l};
                    mistOrbs.push_back(MistOrb{head + dir * 1.2f, dir * 11.f, 4.f, WARDEN_ORB_DMG, 1.4f});
                }
                sfx.play(SM_WATER, SK_STEP, 0.9f);
                m.glideT = 3.2f + 1.5f * m.rnd();
                m.mode = 3; m.modeT = 0.4f;
            }
        } else {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.9f) { m.mode = 0; m.modeT = 0.f; m.attackCD = 0.8f; }
        }
    }

    // Sieg: die gerade getragene Rüstung wird unzerstörbar (und ist wieder wie neu); dazu viele Schwefelkristalle
    void wardenDefeated(const Mob& m, float y);

    // Nebel über dem Schwefelsud (auch über ausgegossenem in der Oberwelt): grüne Schwaden steigen auf, über weiten Becken dichter
    void updateSudMist(float dt);
    void spawnEagles(float dt);

    // ab 1.61: Steinschleuder |
    bool takePebble();

    // ===== ab 1.67: Zauberstäbe =====
    // Jeder Stab kostet 5 Mana und braucht danach 1 s Pause (bis 1.67: 3 s) (Balken unter dem Platz in der Schnellleiste). Feuer- und Frostkugel
    // fliegen geradeaus bis 16 Blöcke weit; der Blitz trifft sofort (bis 16 Blöcke) und ist als Zickzack-Linie zu sehen.
    // Treffer: 7 Schaden, danach 3 s lang 1 Schaden je Sekunde; Feuer brennt sichtbar, Frost verlangsamt, Blitz lähmt (3 s).
    struct Spell { int kind; float x, y, z, vx, vy, vz, dist; };
    std::vector<Spell> spells;
    struct BoltFx { V3 a, b; float t; uint32_t seed; };
    std::vector<BoltFx> bolts;
    struct DmgNum { float x, y, z, t; int v; };
    std::vector<DmgNum> dmgNums;  // ab 1.67: Schadenszahlen über Tieren
    static int wandKind(uint8_t t) { return t == SULFUR_WAND ? 3 : t - FIRE_WAND; }  // 0 Feuer, 1 Frost, 2 Blitz, ab 1.87 3 Schwefel
    static int kindTile(int k) { return k == 3 ? TILE_EYE0 + 1 : TILE_ITEM0 + (k == 0 ? 118 : k == 1 ? 119 : 120); }  // Kerne als Farbe (Schwefel: die Nebelkugel des Glimmauges)

    // ab 1.87 Schwefelstab: schießt die Nebelkugel des Glimmauges, doppelt so stark wie die anderen Stäbe (140 Schaden), dazu Gift:
    // 60 Schaden über 3 Sekunden (20 je Sekunde, wie das Gift am Schwert)
    static constexpr float SULFUR_WAND_POISON = 6.f * HP_SCALE;

    // ab 1.87: jeder Zauber nutzt den Stab um einen Einsatz ab; verbraucht zerbricht er
    void wearWand(uint8_t t);
    void spawnTileParticles(float x, float y, float z, int tile, int count, float spread, float up, float life, float grav, float size = 0.05f);
    void spawnSparkBurst(float x, float y, float z, int n) { spawnTileParticles(x, y + 0.1f, z, kindTile(2), n, 0.5f, 1.6f, 0.45f, 2.f); }
    void castWand(uint8_t t);

    // Strahl gegen ein Tier, etwas großzügiger als beim Schlagen (Zauber sollen auch knapp vorbei treffen)
    float mobRayHitWide(const Mob& m, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) const;
    void wandHit(size_t i, int k, V3 d);
    void addDmgNum(float x, float y, float z, float dmg);

    // Mana, Abklingzeiten, Geschosse, Blitzbilder, Schadenszahlen, Leuchtstäbe (jedes Bild)
    void updateMagic(float dt);

    // Wirkungen der Stäbe auf ein Tier (im Welttakt): Nachschaden, Partikel; true = Tier ist dadurch gestorben
    bool tickMobEffects(size_t i, float dt);

    // ===== ab 1.67: Leuchtstäbe =====
    // Werfen (wie einen kleinen Stein, ein paar Meter weit); wo er landet, liegt er als Block GLOWSTICK_B, leuchtet hellblau wie eine
    // Phantomfackel und verschwindet nach 5 Minuten. Antippen bzw. Abbauen hebt ihn wieder auf.
    struct GlowProj { float x, y, z, vx, vy, vz, life; };
    std::vector<GlowProj> glowProj;
    struct GlowLife { int x, y, z; float left; };
    std::vector<GlowLife> glowLife;
    double lastGlowT = -10.0;
    static constexpr float GLOW_LIFE = 300.f;
    void throwGlowstick();
    bool placeGlowstick(float fx, float fy, float fz);
    void updateGlowsticks(float dt);
    void serializeGlowsticks(std::vector<uint8_t>& d) const;
    void deserializeGlowsticks(const uint8_t* p, const uint8_t* e);

    // ab 1.67: leuchtende Würfel für Zauber, Blitze und fliegende Leuchtstäbe (warm = Fackellicht, kalt = hellblaues Licht)
    void addGlowCube(std::vector<Vertex>& V, float x, float y, float z, float h, int tile, float warm, float cold);
    void addMagicMeshes(std::vector<Vertex>& V);
    void shootSlingshot();
    void updatePebbles(float dt);

    // ===== ab 1.61: Heißluftballon =====
    // ab 1.65: Wasser (und Lava) ist für den Ballon wie fester Boden: er setzt auf der Wasseroberfläche auf und taucht nicht ein
    bool balloonSolid(int x, int y, int z) const { return solid(x, y, z) || isLiquid(world.get(x, y, z)); }
    void moveBalloon(float dt);

    // Ballon im Blick (ganzer Ballon, im Korb sitzend nur der eigene Korb); Entfernung oder -1
    int balloonAtRay(const V3& e, const V3& d, float maxD, float& t) const;
    float blockRayDist(const V3& e, const RayHit& h) const;
    void mountBalloon(int i);
    void dismountBalloon();
    bool placeBalloon(const RayHit& h);
    void breakBalloon(int i);

    // ===== ab 1.74 Floß =====
    // Schaukeln: leichtes Auf und Ab, beim Fahren etwas mehr
    float raftBob(const Balloon& b) const { return 0.025f * std::sin(float(clockT) * 1.7f + b.x * 0.7f + b.z * 0.4f) * (1.f + std::min(1.f, b.speed / RAFT_SPEED)); }
    float raftRoll(const Balloon& b) const { return 0.035f * std::sin(float(clockT) * 1.3f + b.z * 0.5f); }
    V3 raftDeckPos(const Balloon& b) const;
    static bool raftLiquid(uint8_t b) { return b == WATER || b == SUD; }  // ab 1.82 schwimmt das Floß auch auf Schwefelsud

    // Wasseroberfläche (Quelle 0,9 hoch) in der Spalte bei (x, z) nahe der Höhe y; -1 = kein Wasser
    float waterTopAt(float x, float y, float z) const;

    // Passt das Floß (lokale Ecken und Mitte) mit Ausrichtung yaw bei (x, z) auf das Wasser der Ebene wy (Zelle mit der Oberfläche)?
    bool raftWaterOk(float x, float z, float yaw, int wy) const;
    void moveRaft(float dt);
    void dismountRaft(const Balloon& b);

    // Floß setzen: auf die erste Wasseroberfläche im Blick (bis 6 Blöcke), quer zum Blick ausgerichtet wie der Spieler
    bool placeRaft(const V3& e, const V3& d);
