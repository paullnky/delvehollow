// Mehrspieler: Mehrspieler im WLAN: Gastgeber, Mitspieler und ihre Nachrichten.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in multiplayer.cpp.
//
// Der Gastgeber hält die Welt: Er rechnet Tiere, Wasser, Öfen, Tageszeit und Wetter und speichert alles. Ein Mitspieler bekommt beim
// Beitreten den ganzen Spielstand (wie beim Laden einer Welt), erzeugt das unveränderte Gelände selbst aus dem Seed und bekommt
// danach nur noch Änderungen: Blöcke, die Lage aller Spieler, die Tiere in seiner Nähe, Tageszeit und Wetter. Was ein Mitspieler
// baut oder abbaut, schickt er an den Gastgeber, der es an alle weitergibt. Truhen, Öfen und Co. kann immer nur einer gleichzeitig
// öffnen; solange ein Mitspieler sie offen hat, rechnet er sie selbst und schickt ihren Inhalt zurück. Jeder hat sein eigenes
// Inventar; der Gastgeber speichert es zusammen mit dem Ort unter dem Namen des Spielers (worldN.mp).
// Der Schwefelbruch ist im Mehrspieler gesperrt (zwei Welten gleichzeitig kommen später).

    void mpMulticast(bool on);

    // ab 2.04: Vordergrunddienst (HostService.java), solange das Handy Gastgeber ist: hält die App im Hintergrund wach,
    // damit die Welt für die Mitspieler weiterläuft. Ohne Java-Teil oder wenn Android es verbietet, passiert einfach nichts.
    bool mpKeepOn = false;
    void mpKeepAlive(bool on);

    // ab 2.03: Umgebung der Mitspieler laden (für Tiere, Wasser und Öfen dort; gezeichnet wird sie hier nicht)
    void mpStreamPeers(size_t& genFlight);
    enum MpRole : uint8_t { MP_NONE = 0, MP_HOST = 1, MP_CLIENT = 2 };
    enum MpMsg : uint8_t {
        MM_HELLO = 1, MM_WELCOME, MM_DENY, MM_PSTATE, MM_PJOIN, MM_PLEAVE, MM_BLOCKS, MM_MOBS, MM_HITMOB, MM_MOBKILL, MM_LOOT, MM_TIME,
        MM_HURT, MM_OPEN, MM_OPENOK, MM_OPENNO, MM_CONT, MM_CLOSE, MM_INV, MM_BYE, MM_PLAYERS, MM_PING,
        MM_HITPLAYER /* ab 2.04 */, MM_RENAME /* ab 2.04 */
    };
    enum MpCont : uint8_t { MC_CHEST = 1, MC_FURNACE, MC_POLY, MC_CRUSH, MC_RECYCLER, MC_GRAVE };
    static constexpr int MP_MAX_PEERS = MP_SKIN_SLOTS;  // höchstens 7 Mitspieler (dazu der Gastgeber)
    static constexpr int PLAYER_NAME_MAX = 16;
    static constexpr float MP_MOB_R = 96.f;            // so weit um einen Mitspieler bekommt er die Tiere

    uint8_t mpRole = MP_NONE;
    double nameBadUntil = 0.0;  // ab 2.36 so lange steht über der Tastatur, dass der Name nicht erlaubt ist
    std::string playerName;   // in options.cfg (name=); ohne Namen kein Mehrspieler
    struct MpPeer {
        uint8_t id = 0;
        std::string name;
        skins::Skin skin{};
        int skinSlot = -1;
        bool skinDirty = true;
        bool joined = false;
        // gezeichnet wird (x, y, z), das läuft weich zum zuletzt gemeldeten Ort (tx, ty, tz)
        float x = 0, y = 0, z = 0, yaw = 0, pitch = 0, walk = 0, walkAmt = 0, swing = 1.f;
        float tx = 0, ty = 0, tz = 0, tyaw = 0, tpitch = 0;
        bool hasPos = false, dead = false;
        Stack held;
        int8_t armorT[4] = {-1, -1, -1, -1};
        bool veil = false;  // ab 2.06 trägt den Schleiermond (halb durchsichtig)
        uint8_t dance = 0;  // ab 2.23 tanzt (Nummer des Tanzes + 1; 0 = nicht)
        double danceT0 = 0.0;  // seit wann (eigene Uhr)
        std::unique_ptr<net::Conn> conn;   // nur beim Gastgeber
        double lastRecv = 0.0;
        std::vector<uint8_t> invBlob;      // beim Gastgeber: zuletzt gemeldetes Inventar (wird gespeichert)
        float hurtT = 0.f;                 // ab 2.04: kurz rot nach einem Schlag
    };
    std::vector<MpPeer> mpPeers;
    uint8_t mpMyId = 0;
    net::Listener mpListen;
    net::Beacon mpBeacon;
    net::Scanner mpScan;
    std::vector<net::Found> mpFound;
    std::unique_ptr<net::Conn> mpServer;   // Mitspieler: Verbindung zum Gastgeber
    bool mpConnecting = false;
    bool mpHelloSent = false;            // Mitspieler: Hallo an den Gastgeber geschickt
    double mpConnectT = 0.0;
    double mpBeaconT = 0.0, mpStateT = 0.0, mpMobT = 0.0, mpTimeT = 0.0, mpInvT = 0.0, mpContT = 0.0;
    uint32_t mpNextNetId = 1;
    std::map<std::array<int, 4>, int> mpLocks;  // Gastgeber: geöffneter Behälter (Art, x, y, z) -> Spieler (0 = Gastgeber)
    int mpOpenKind = 0;                     // Mitspieler: gerade geöffneter (oder angefragter) Behälter
    std::array<int, 3> mpOpenKey{};
    bool mpAwaitOpen = false;
    std::vector<uint8_t> mpOpenLast;        // zuletzt geschickter Inhalt (nur bei Änderung neu schicken)
    std::string mpMsgText;                  // Hinweis oben im Bild (Beitritt, Fehler)
    double mpMsgUntil = 0.0;
    std::string mpWorldName;                // Mitspieler: Name der Welt des Gastgebers
    std::vector<uint8_t> mpJoinBuf;         // Mitspieler: Spielstand des Gastgebers (für startSlot)
    std::vector<uint8_t> mpMyRecord;        // Mitspieler: eigenes Inventar und eigener Ort vom Gastgeber (leer = neu)
    int mpLootTo = -1;                      // Gastgeber: Beute des gerade getöteten Tiers geht an diesen Mitspieler
    std::vector<Stack> mpLootBuf;
    bool mpHostOnStart = false;             // nach dem Laden der Welt als Gastgeber öffnen
    bool mpMenuPick = false;                // Mehrspieler-Menü: Einzelspielerwelt auswählen
    std::map<std::string, std::vector<uint8_t>> mpPlayerStore;  // Gastgeber: gespeicherte Mitspieler (Name -> Inventar und Ort)
    uint64_t mpBytesIn = 0, mpBytesOut = 0;

    bool mpActive() const { return mpRole != MP_NONE; }
    bool mpLockedByPeer(int kind, const std::array<int, 3>& k) const;
    bool mpClient() const { return mpRole == MP_CLIENT; }
    bool mpHost() const { return mpRole == MP_HOST; }
    void mpNote(const std::string& s, double secs = 4.0) { mpMsgText = s; mpMsgUntil = now() + secs; }
    int mpPeerCount() const { int n = 0; for (const MpPeer& p : mpPeers) n += p.joined; return n; }
    MpPeer* mpPeerById(int id) { for (MpPeer& p : mpPeers) if (p.id == id) return &p; return nullptr; }
    std::string mpPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".mp"; }

    // Spielerdaten (eigenes Inventar und Ort) |
    void mpPlayerBlob(std::vector<uint8_t>& d);
    bool mpApplyPlayerBlob(const std::vector<uint8_t>& d);

    // Behälter (Truhe, Ofen, ...) als einzelner Eintrag |
    static int mpContKindAt(uint8_t b);
    void mpContBlob(int kind, const std::array<int, 3>& k, std::vector<uint8_t>& out);
    bool mpContApply(int kind, const std::array<int, 3>& k, const std::vector<uint8_t>& blob);

    // Inhalt eines Behälters als Gegenstände (beim Abbauen durch einen Mitspieler bekommt er sie)
    std::vector<Stack> mpContContents(int kind, const std::array<int, 3>& k);

    // Verbindung beenden |
    void mpStop(const char* why = nullptr);

    // Gastgeber |
    bool mpHostStart();
    void mpLoadPlayers();
    void mpSavePlayers();
    void mpSendTo(MpPeer& p, uint8_t type, const net::Out& o) { if (p.conn && p.joined) p.conn->send(type, o); }
    void mpBroadcast(uint8_t type, const net::Out& o, int except = -1) { for (MpPeer& p : mpPeers) if (p.id != except) mpSendTo(p, type, o); }
    void mpWriteSkin(net::Out& o, const skins::Skin& s) { o.bytes(s.data(), s.size()); }
    void mpHostAccept();
    void mpHostHello(MpPeer& p, net::In& in);
    void mpHostDrop(size_t i, bool timeout);
    void mpHostHandle(MpPeer& p, uint8_t type, const std::vector<uint8_t>& data);
    void mpReadState(MpPeer& p, net::In& in);
    void mpWriteState(net::Out& o, float x, float y, float z, float yw, float pt, float wk, float wa, float sw, const Stack& held, const Stack armor[4], bool dd, bool veil, int danceNo = 0);
    void mpSendLoot(MpPeer& p, float x, float y, float z, const std::vector<Stack>& items);

    // Tier wurde beim Gastgeber getötet: alle bekommen es mit (Leiche, Geräusch)
    void mpOnMobKilled(const Mob& m);
    void mpHurtPeer(int id, float dmg, int cause, float fx, float fz, float kb = 1.f);

    // ab 2.04: Namen während des Spiels ändern | Wird der Name in den Optionen geändert, sehen ihn die anderen sofort; der Gastgeber trägt die gespeicherten Daten (Inventar) ...
    std::string mpUniqueName(std::string name, int selfId) const;
    void mpOnNameChanged(const std::string& oldName);
    void mpHostRename(MpPeer& p, net::In& in);
    void mpClientRename(net::In& in);

    // ---------- ab 2.04: andere Spieler schlagen ----------
    static constexpr float MP_PLAYER_R = 0.35f, MP_PLAYER_H = 1.8f, MP_HIT_REACH = 4.f;
    static constexpr float MP_PVP_MAX_DMG = 40.f;  // in alten Einheiten (stärkstes Schwert mit allem Zubehör liegt darunter)

    // Strahl gegen den Körper eines anderen Spielers (Quader); Abstand oder -1
    static float mpPeerRayHit(const MpPeer& p, const V3& e, const V3& d, float maxD);

    // nächster getroffener Mitspieler vor maxD (Nummer) oder -1; maxD wird auf den Abstand gekürzt
    int mpPickPeer(const V3& e, const V3& d, float& maxD) const;

    // Schlag auf einen anderen Spieler: der Gastgeber schickt ihm den Treffer, ein Mitspieler meldet ihn dem Gastgeber
    void mpHitPlayer(int id, float dmg, bool strong);

    // ein Spieler wurde von einem anderen geschlagen (beim Gastgeber angekommen): Treffer zustellen
    void mpHostHitPlayer(MpPeer& from, net::In& in);

    // selbst getroffen (von Tier oder Spieler über das Netz): Schaden und Rückstoß
    int mpPvpTaken = 0;  // (für Tests: Schläge anderer Spieler bekommen)
    void mpTakePvp(float dmg, float fx, float fz, float kb);

    // nächster lebender Spieler (Gastgeber oder Mitspieler) zu einem Punkt; who = -1 Gastgeber, sonst Nummer des Mitspielers
    float mpNearestPlayer(float x, float z, float& px, float& py, float& pz, int& who, bool& isDead) const;
    bool mpChunkNearPeer(int cx, int cz, int r) const;
    bool mpNearAnyPeer(float x, float z, float r) const;
    void mpHostSendWorldState(double t);
    void mpHostPoll();

    // Mitspieler |
    void mpJoin(const std::string& ip);
    void mpClientPoll();
    void mpSendCont(uint8_t type, bool force);
    void mpLost(const std::string& why);
    void mpReadSkinInto(net::In& in, MpPeer& p) { in.bytes(p.skin.data(), p.skin.size()); p.skinDirty = true; }
    void mpClientHandle(uint8_t type, const std::vector<uint8_t>& data);
    V3 mpJoinSpawn{0, 0, 0};

    // nach dem Laden des Spielstands des Gastgebers: eigenes Inventar, eigener Ort; Dinge, die nur der Gastgeber hat, weg
    void mpAfterJoinLoad();
    void mpPeersResetPos() { for (MpPeer& p : mpPeers) p.hasPos = false; }

    // Behälter öffnen: Mitspieler fragen erst den Gastgeber; beim Gastgeber gesperrt, solange ein Mitspieler ihn offen hat
    bool mpBeforeOpen(int kind, const std::array<int, 3>& k);
    void mpOpenScreen(int kind, const std::array<int, 3>& k);

    // Behälter geschlossen (closeInventory): Mitspieler schicken den Inhalt und geben ihn frei
    void mpOnClose();

    // Mitspieler: ein neuer Grabstein (Tod) gehört dem Gastgeber
    void mpSendGrave(const std::array<int, 3>& k);

    // Mitspieler hat ein Tier getroffen: der neue Zustand geht an den Gastgeber
    void mpSendHit(const Mob& m);

    // jedes Bild |
    void mpFrame(float dt);

    // Gastgeber in einem Menü (Handbuch, Einstellungen): die Welt läuft für die anderen weiter
    // ---------- ab 2.04: Gastgeber im Hintergrund ----------
    // Geht der Gastgeber kurz ins Handymenü, bleibt die App am Leben, hat aber keine Grafik mehr. Dann läuft hier alle 50 ms
    // die Welt für die Mitspieler weiter: Netz, Tageszeit, Wasser, Öfen, Tiere und das Erzeugen von Chunks um die Mitspieler.
    // Der Gastgeber selbst steht still und wird nicht angegriffen. Damit Android die App dabei nicht einfriert oder beendet,
    // hält ein kleiner Vordergrunddienst mit Hinweis in der Benachrichtigungsleiste sie wach.
    bool mpAway = false;
    double mpAwaySince = 0.0;
    bool mpHostAwayActive() const { return mpRole == MP_HOST && worldInit && !running(); }
    void mpAwayFrame();
    void mpAwayEnd();
    void mpHostBackgroundTick(float dt);

    // Mitspieler zeichnen |
    void mpUploadSkins();
    void mpPeerMeshes(std::vector<Vertex>& V, float maxD, std::vector<Vertex>* veilV = nullptr);
    void mpDrawNames();
    void mpDrawNote();

    // ---------- Menü MEHRSPIELER ----------
    struct MpGeo { float x, w, nameY, b1Y, b2Y, b3Y, bh, listY, rowH; int rows; };
    MpGeo mpGeo() const;

    // Zurück aus „Neue Welt“: kam man aus dem Mehrspieler, geht es dorthin zurück (und die Welt wird nicht als Gastgeber geöffnet)
    Mode mpCreateBackMode() { if (!mpHostOnStart) return Mode::WORLDS; mpHostOnStart = false; return Mode::MULTI; }
    void openMulti();
    void drawMulti();
    void multiTap(float x, float y);
    void multiBack();

    // Tastatur fertig (Name oder Adresse)
    void mpKeyboardDone(int forWhat, const std::string& text);
