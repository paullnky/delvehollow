// Spieler: Bewegung, Kamera, Kollision, Leben, Tod, Angeln, Sitzen und Tänze.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in player.cpp.

    V3 pos{8.5f, 60.f, 8.5f};
    float vy = 0, yaw = 0, pitch = 0;
    bool onGround = false;
    float moveX = 0, moveY = 0;
    bool jumpHeld = false;
    int selected = 0;  // gewählter Hotbar-Platz
    uint32_t rng = 2463534242u;
    int mbx = 0, mby = 0, mbz = 0;  // Block, der gerade abgebaut wird
    bool mbValid = false;
    float mbProg = 0, mbTime = 1, mbPartT = 0;  // Fortschritt (0..1) / Abbauzeit / Takt der Mining-Partikel
    float stepDist = 0, mbHitT = 0;          // Schrittweg / Takt der Abbau-Schläge
    bool wasInWater = false;
    float dryT = 10.f;  // ab 1.47: Sekunden seit dem letzten Wasserkontakt
    int camMode = 0;  // ab 1.61 Außenperspektive (Knopf neben dem Inventar-Knopf); ab 1.62: 0 Ich-Sicht, 1 von hinten, 2 von vorn

    // ab 2.23 Tänze (core/Dance.h): Knopf im Inventar oder Steuerkreuz unten; die Kamera fährt heraus und kreist um die Figur
    int danceId = -1;        // dieser Tanz läuft (-1 = keiner)
    int dancePadNext = 0;    // Steuerkreuz unten: der nächste Tanz der Reihe
    double danceT0 = 0.0;    // Beginn des Tanzes
    float danceCam = 0.f;    // wie weit die Kamera herausgefahren ist (0..1; fährt nach dem Tanz zurück)
    float danceOrbit = 0.f;  // Winkel der Kamera um die Figur (0 = hinter ihr)
    bool danceMenu = false;  // Auswahl der Tänze ist offen (über dem Inventar)
    int danceSel = 0;        // darin mit dem Controller gewählt
    bool thirdPersonOn() const { return camMode != 0 || danceCam > 0.f; }
    float bobPhase = 0, bobAmp = 0, landDip = 0;  // Kamerawippen beim Laufen, Dämpfung nach dem Landen

    // Leben: 20 Punkte = 10 Herzen. Schaden durch Fallen (ab 4 Blöcken) und Lava (plus Nachbrennen), Rüstung fängt einen Teil ab.
    static constexpr float MAX_HP = 20.f * HP_SCALE;  // ab 1.69 200 Lebenspunkte (gleich viele Treffer wie vorher bei 20)
    float hp = MAX_HP;

    // ab 1.67: Bewegung mit Blitzkette (Doppelsprung) und Voltaritrüstung (Gleiten)
    bool jumpPrev = false, airJumpUsed = false, gliding = false;
    static constexpr float GLIDE_SINK = 2.0f, GLIDE_SPEED = 6.0f;  // Sinken und Vorwärtsfahrt beim Gleiten (Blöcke/s)

    // ab 1.67: Mana (für die Zauberstäbe), 20 Punkte, 1 Punkt je Sekunde zurück
    static constexpr float MANA_MAX = 20.f * HP_SCALE, MANA_REGEN = 1.f * HP_SCALE, WAND_MANA = 5.f * HP_SCALE, WAND_CD = 1.f, WAND_RANGE = 16.f, WAND_DMG = 7.f;  // ab 1.69 Mana zehnfach (200, 10/s, 50 je Zauber); WAND_DMG in alten Einheiten (hitMob rechnet um)
    static constexpr float NIGHT_VISION_S = 240.f;  // ab 1.75: ein violetter Pilz gibt 4 Minuten Nachtsicht
    float mana = MANA_MAX;
    float wandCd[4] = {0.f, 0.f, 0.f, 0.f};  // Abklingzeit je Stab (Feuer, Frost, Blitz, ab 1.87 Schwefel)

    // ab 1.60: Statistiken über alle Welten
    GameStats stats;
    float statPX = 0, statPZ = 0;
    bool statPrevOk = false;
    std::string statsPath() const { return dataDir() + "/stats.dat"; }
    void saveStats() { stats.save(statsPath()); saveAch(); }  // ab 2.33 mit den Erfolgen
    void loadStats() { stats.load(statsPath()); loadAch(); }
    float fallPeak = 0.f;                     // höchster Punkt seit dem letzten Bodenkontakt

    // ab 1.63 Geleeblock: Rückprall mit 60 % der Aufprallgeschwindigkeit (Höhe je Hüpfer etwa ein Drittel); unter 4,5 Blöcken/s bleibt man stehen (etwa 3 Hüpfer)
    static constexpr float JELLY_BOUNCE = 0.6f, JELLY_MIN_BOUNCE = 4.5f;
    float jellyBounceV = 0.f;
    bool onJellyBlock() const;
    float lavaDmgT = 0.f, burnT = 0.f, burnTickT = 0.f, regenT = 0.f, hurtFlash = 0.f;

    // Luft unter Wasser (ab 1.31): 10 s, dann 1 Herz pro Sekunde (ab 1.52 hilft nur die volle Azurit- oder Schattenrüstung). Über Wasser füllt sie sich in 2 s wieder.
    static constexpr float AIR_MAX = 10.f;
    float air = AIR_MAX, drownT = 0.f;
    double lastHurtT = -100.0;
    bool dead = false;

    // Angeln (ab 1.36): Schwimmer im Wasser, nach 5-10 s beißt etwas an
    bool fishing = false;
    V3 bobber{0.f, 0.f, 0.f};
    double fishCatchAt = 0.0, fishCastT = 0.0;
    int fishSlot = -1;
    bool spawnKnown = false;                  // Startpunkt der Welt (zum Wiederbeleben)
    float spawnX = 8.5f, spawnY = 70.f, spawnZ = 8.5f;
    float frand();

    // Nachtsicht 0..1 (in den letzten 10 s blendet sie aus)
    float nightVision() const { return nightVisionT <= 0.f ? 0.f : std::min(1.f, nightVisionT / 10.f); }
    float nightVisionT = 0.f;

    // ab 1.78 Gemüsesuppe: so lange (Sekunden) 15 % mehr Schaden und Tempo
    static constexpr float SOUP_TIME = daynight::CYCLE, SOUP_BOOST = 1.15f, VEG_HEAL = 10.f, SOUP_HEAL = 100.f;
    float soupT = 0.f;
    float soupBoost() const { return soupT > 0.f ? SOUP_BOOST : 1.f; }
    std::set<int64_t> queensDone;

    V3 forward() const {
        return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    }

    // Nicht geladene Chunks gelten als fest, damit man nicht ins Leere fällt
    bool solid(int x, int y, int z) const;

    // ab 1.59 für Tiere: über Zaun und geschlossenem Zauntor ist die Zelle ebenfalls fest (sie springen nicht darüber)
    bool mobSolid(int x, int y, int z) const;

    // Kollision des Spielers (Quader) mit festen Blöcken; Treppen bestehen aus zwei Teilquadern. top (optional): höchste Oberkante aller berührten Quader (zum Aufsetzen und ...
    bool collides(float px, float py, float pz, float* top = nullptr) const;

    // Schmuck (ab 1.44 zwei Plätze): trägt der Spieler diese Kette?
    // ab 1.95: alle Ketten und Accessoires in den acht Accessoire-Plätzen; dieselbe Sorte zweimal wirkt nicht doppelt
    bool wearsJewel(uint8_t t) const { for (const Stack& a : inv.acc) if (!a.empty() && a.type == t) return true; return false; }
    bool wearsX(uint16_t xi) const { for (const Stack& a : inv.acc) if (isX(a, xi)) return true; return false; }
    bool wearsAcc(uint16_t k) const { for (const Stack& a : inv.acc) if (!a.empty() && a.type == ACCESSORY && a.dmg == k) return true; return false; }
    bool isAccSlot(const Stack* p) const { return p >= inv.acc && p < inv.acc + Inventory::ACC_SLOTS; }

    // Fällt der Spieler (von oben kommend) auf eine Wasseroberfläche? Dann steht er auf ihr (pos.y = Oberkante der Wasserzelle).
    bool landOnWater(float ny);

    // Seitwärts gegen eine niedrige Kante (Treppenstufe, höchstens 0,6 hoch): automatisch hochsteigen
    bool tryStepUp(float nx, float nz, bool allowed);

    // ab 1.55: fester Takt der Welt (20 Takte/s), getrennt von der Bildrate: Tiere, Gegenstände am Boden, Wachstum, Laub,
    // Lava, Öfen und Recycler rechnen immer mit 50 ms. Gezeichnet wird zwischen den letzten beiden Takten (weich, auch bei 120 Bildern/s).
    static constexpr float TICK = 0.05f;
    float tickAcc = 0.f;
    float tickAlpha() const { return std::min(1.f, tickAcc / TICK); }
    void playerUpdate(float dt);
    static constexpr float PHYS_STEP = 1.f / 240.f;

    // ab 1.70 Noclip (Welt-Einstellung): keine Schwerkraft und keine Kollision. Der Joystick bewegt waagerecht in Blickrichtung,
    // die Höhensteuerung (wie im Ballon) hebt und senkt. Kein Fallschaden, kein Ertrinken.
    static constexpr float NOCLIP_SPEED = 9.f;
    void moveNoclip(float dt);
    float physAcc = 0.f;
    float sudDmgT = 0.f;                     // ab 1.81 Schwefelsud: Zeit bis zum nächsten Giftschaden
    static constexpr float SUD_DMG = 1.f;    // ein halbes Herz je Sekunde (alte Einheiten)
    float kbX = 0.f, kbZ = 0.f;              // ab 1.81 Rückstoß (Basaltkoloss), Blöcke/s, klingt ab

    // ab 1.91: jeder Gegnertreffer stößt den Spieler zurück, weg von (fx, fz); kräftiger bei mehr Schaden, dazu ein kleiner Hüpfer
    void knockFrom(float fx, float fz, float strength, float lift);
    static float knockFor(float dmg) { return std::min(11.f, 5.5f + dmg * 0.6f); }  // Schaden in alten Einheiten
    void movePlayer(float dt);

    // Schwimmt man mit gehaltenem Springen am Ufer gegen eine Kante (Block bis einen über der Wasserfläche, mit zwei freien Zellen darüber), gibt es einen Satz hinaus aufs Land
    float waterLeapSpeed(float vx, float vz) const;
    bool playerInWater() const;  // ab 1.64 (vorher 28): nur in der Nähe hörbar
    static int causeMob(int type) { return CAUSE_MOB + type; }

    // Text der Todesursache (deutsch, die Übersetzung kommt aus Lang.h); nullptr ohne bekannte Ursache
    static const char* deathCauseText(int c);

    // ab 1.95: nach einem Treffer durch ein Tier kurz unverwundbar gegen weitere Tiertreffer (Herzschlag-Anhänger: doppelt so lange)
    static constexpr float HIT_INVULN = 0.5f;
    double mobInvulnUntil = -100.0;

    // ab 1.95 Dornenreif: wer im Nahkampf trifft, bekommt 25 % des Schadens (nach der Rüstung) zurück
    void thornsBack(Mob& m, float hpBefore);
    void hurt(float amount, bool ignoreArmor = false, int cause = CAUSE_NONE, bool projectile = false);

    // Tod: alles im Inventar (samt Rüstung) fällt an Ort und Stelle zu Boden; in Lava verbrennt es
    void die();

    // Wiederbeleben: an einem zufälligen Respawnkern (falls einer gesetzt ist), sonst am Startpunkt der Welt
    void respawn();
    void finishRespawn();

    // Taugt dieser Block als Wand für eine Leiter? (ganzer, fester Würfel)
    static bool fullWall(uint8_t b);

    // Spieler berührt eine Leiter (Füße oder Körper)?
    bool onLadder() const;

    // ab 1.66: eine feste Wand direkt neben dem Körper (Füße oder Körperhöhe) und man kann klettern? Bis 1.74 mit den Kletterkrallen in der Hand, ab 1.75 mit der Spinnenkette ...
    bool clawsOnWall() const;
    bool overlapsBody(int bx, int by, int bz) const;

    // Richtung einer neuen Treppe aus der Blickrichtung (0 N, 1 O, 2 S, 3 W)
    int stairFacing() const;

    // Zielzelle fürs Setzen: vor der getroffenen Blockfläche (darf Wasser/Lava enthalten)
    bool placeTarget(const RayHit& h, int& bx, int& by, int& bz) const;

    // ----- ab 1.69 Sitzen -----
    static constexpr float SIT_EYE = 0.80f;  // Augenhöhe über der Sitzfläche
    V3 seatPos(int x, int y, int z) const;
    void sitDown(int x, int y, int z);
    void standUp();

    // ab 1.61 Außenperspektive: bis 4 Blöcke hinter den Kopf, aber nie in einen Block hinein
    V3 thirdPersonCam(V3 eye, V3 fwd, bool front = false) const;

    // ab 2.23 Tänze |
    void startDance(int id);
    void stopDance();
    void resetDance() { stopDance(); danceCam = danceOrbit = 0.f; danceMenu = false; danceSel = 0; }  // ab 2.35 beim Verlassen und Betreten einer Welt: sofort, ohne Kamerafahrt

    // Haltung der eigenen Figur gerade jetzt (nullptr = tanzt nicht); die ersten 0,35 s gleitet sie in den Tanz hinein
    const PlayerPose* dancePoseNow(PlayerPose& buf) const;

    // Kamera beim Tanzen: Sie springt hinter den Kopf der Figur (nie durch ihn hindurch), fährt von dort heraus und nach oben und wandert langsam im Kreis um die Figur; nie in ...
    void danceCamera(V3 eye, V3& cam, V3& look) const;

    // ----- Angeln -----
    static bool isFishWater(uint8_t b) { return b == WATER; }
    void splash(float x, float y, float z, int n);

    // Auswerfen: vom Auge aus bis 16 Blöcke weit die erste Wasserzelle vor festem Boden suchen
    bool castRod();
    bool holdingRod() const { const Stack& s = inv.slots[selected]; return !s.empty() && s.type == FISHING_ROD; }
    void stopFishing() { fishing = false; fishSlot = -1; }
    void updateFishing();

    // Einholen: hat schon etwas angebissen (nach 5-10 s), kommt es heraus: 95 % Fisch, 5 % Bernstein
    void reelIn();
