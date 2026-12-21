// ab 2.03: Mehrspieler im WLAN (wird innerhalb von struct Game eingebunden).
//
// Der Gastgeber hält die Welt: Er rechnet Tiere, Wasser, Öfen, Tageszeit und Wetter und speichert alles. Ein Mitspieler bekommt beim
// Beitreten den ganzen Spielstand (wie beim Laden einer Welt), erzeugt das unveränderte Gelände selbst aus dem Seed und bekommt
// danach nur noch Änderungen: Blöcke, die Lage aller Spieler, die Tiere in seiner Nähe, Tageszeit und Wetter. Was ein Mitspieler
// baut oder abbaut, schickt er an den Gastgeber, der es an alle weitergibt. Truhen, Öfen und Co. kann immer nur einer gleichzeitig
// öffnen; solange ein Mitspieler sie offen hat, rechnet er sie selbst und schickt ihren Inhalt zurück. Jeder hat sein eigenes
// Inventar; der Gastgeber speichert es zusammen mit dem Ort unter dem Namen des Spielers (worldN.mp).
// Der Schwefelbruch ist im Mehrspieler gesperrt (zwei Welten gleichzeitig kommen später).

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
bool mpLockedByPeer(int kind, const std::array<int, 3>& k) const {
    if (mpRole != MP_HOST || mpLocks.empty()) return false;
    auto it = mpLocks.find({kind, k[0], k[1], k[2]});
    return it != mpLocks.end() && it->second != 0;
}
bool mpClient() const { return mpRole == MP_CLIENT; }
bool mpHost() const { return mpRole == MP_HOST; }
void mpNote(const std::string& s, double secs = 4.0) { mpMsgText = s; mpMsgUntil = now() + secs; }
int mpPeerCount() const { int n = 0; for (const MpPeer& p : mpPeers) n += p.joined; return n; }
MpPeer* mpPeerById(int id) { for (MpPeer& p : mpPeers) if (p.id == id) return &p; return nullptr; }
std::string mpPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".mp"; }

// ---------- Spielerdaten (eigenes Inventar und Ort) ----------
void mpPlayerBlob(std::vector<uint8_t>& d) {
    Inventory snap = inv;
    snap.closeHeld();
    d.clear();
    d.insert(d.end(), {'M', 'P', 'P', '1'});
    putF32(d, pos.x); putF32(d, pos.y); putF32(d, pos.z); putF32(d, yaw); putF32(d, pitch); putF32(d, hp);
    d.push_back(uint8_t(selected));
    for (const Stack& s : snap.slots) putStack(d, s);
    for (const Stack& s : snap.armor) putStack(d, s);
    putStack(d, snap.offhand);
    putStack(d, snap.backpack);
    for (const Stack& s : snap.bag) putStack(d, s);
    for (const Stack& s : snap.acc) putStack(d, s);
    for (bool f : snap.fav) d.push_back(f ? 1 : 0);
    for (const Stack& s : phantomChest.slots) putStack(d, s);
    d.push_back(spawnKnown ? 1 : 0);
    putF32(d, spawnX); putF32(d, spawnY); putF32(d, spawnZ);
    d.push_back(dead ? 1 : 0);
}
bool mpApplyPlayerBlob(const std::vector<uint8_t>& d) {
    const uint8_t* p = d.data();
    const uint8_t* e = p + d.size();
    if (d.size() < 4 || std::memcmp(p, "MPP1", 4) != 0) return false;
    p += 4;
    float v[6];
    for (float& f : v) if (!getF32(p, e, f)) return false;
    if (e - p < 1) return false;
    const int sel = *p++;
    Inventory ni;
    for (Stack& s : ni.slots) if (!getStack(p, e, s)) return false;
    for (Stack& s : ni.armor) if (!getStack(p, e, s)) return false;
    if (!getStack(p, e, ni.offhand) || !getStack(p, e, ni.backpack)) return false;
    for (Stack& s : ni.bag) if (!getStack(p, e, s)) return false;
    for (Stack& s : ni.acc) if (!getStack(p, e, s)) return false;
    for (bool& f : ni.fav) { if (e - p < 1) return false; f = *p++ != 0; }
    Chest ph;
    for (Stack& s : ph.slots) if (!getStack(p, e, s)) return false;
    if (e - p < 1) return false;
    const bool sk = *p++ != 0;
    float sx, sy, sz;
    if (!getF32(p, e, sx) || !getF32(p, e, sy) || !getF32(p, e, sz) || e - p < 1) return false;
    const bool wasDead = *p++ != 0;
    inv = ni; phantomChest = ph;
    pos = {v[0], v[1], v[2]}; yaw = v[3]; pitch = v[4]; hp = wasDead ? MAX_HP : std::max(1.f, v[5]);
    selected = std::max(0, std::min(HOTBAR_N - 1, sel));
    spawnKnown = sk; spawnX = sx; spawnY = sy; spawnZ = sz;
    return true;
}

// ---------- Behälter (Truhe, Ofen, ...) als einzelner Eintrag ----------
static int mpContKindAt(uint8_t b) {
    if (isChest(b)) return MC_CHEST;
    if (b == FURNACE || b == FURNACE_LIT) return MC_FURNACE;
    if (b == POLY_B) return MC_POLY;
    if (b == CRUSHER_B) return MC_CRUSH;
    if (isRecycler(b)) return MC_RECYCLER;
    if (b == GRAVE) return MC_GRAVE;
    return 0;
}
void mpContBlob(int kind, const std::array<int, 3>& k, std::vector<uint8_t>& out) {
    out.clear();
    out.push_back(uint8_t(kind));
    auto one = [&](auto& map, auto ser) {
        typename std::remove_reference<decltype(map)>::type m1;
        auto it = map.find(k);
        if (it != map.end()) m1[k] = it->second;
        ser(out, m1);
    };
    if (kind == MC_CHEST) { one(chests, [](std::vector<uint8_t>& o, const ChestMap& m) { serializeChests(o, m); serializeChestsExtra(o, m); }); }
    else if (kind == MC_FURNACE) one(furnaces, [](std::vector<uint8_t>& o, const FurnaceMap& m) { serializeFurnaces(o, m); });
    else if (kind == MC_POLY) one(polymers, [](std::vector<uint8_t>& o, const FurnaceMap& m) { serializeFurnaces(o, m); });
    else if (kind == MC_CRUSH) one(crushers, [](std::vector<uint8_t>& o, const FurnaceMap& m) { serializeFurnaces(o, m); });
    else if (kind == MC_RECYCLER) one(recyclers, [](std::vector<uint8_t>& o, const RecyclerMap& m) { serializeRecyclers(o, m); });
    else if (kind == MC_GRAVE) one(graves, [](std::vector<uint8_t>& o, const GraveMap& m) { serializeGraves(o, m); });
}
bool mpContApply(int kind, const std::array<int, 3>& k, const std::vector<uint8_t>& blob) {
    if (blob.empty() || blob[0] != kind) return false;
    const uint8_t* p = blob.data() + 1;
    const uint8_t* e = blob.data() + blob.size();
    auto put = [&](auto& map, auto& m1) { auto it = m1.find(k); if (it != m1.end()) map[k] = it->second; else map.erase(k); };
    if (kind == MC_CHEST) { ChestMap m; if (!deserializeChests(p, e, m) || !deserializeChestsExtra(p, e, m)) return false; put(chests, m); }
    else if (kind == MC_FURNACE) { FurnaceMap m; if (!deserializeFurnaces(p, e, m)) return false; put(furnaces, m); }
    else if (kind == MC_POLY) { FurnaceMap m; if (!deserializeFurnaces(p, e, m)) return false; put(polymers, m); }
    else if (kind == MC_CRUSH) { FurnaceMap m; if (!deserializeFurnaces(p, e, m)) return false; put(crushers, m); }
    else if (kind == MC_RECYCLER) { RecyclerMap m; if (!deserializeRecyclers(p, e, m)) return false; put(recyclers, m); }
    else if (kind == MC_GRAVE) { GraveMap m; if (!deserializeGraves(p, e, m)) return false; put(graves, m); }
    else return false;
    return true;
}
// Inhalt eines Behälters als Gegenstände (beim Abbauen durch einen Mitspieler bekommt er sie)
std::vector<Stack> mpContContents(int kind, const std::array<int, 3>& k) {
    std::vector<Stack> c;
    if (kind == MC_CHEST) { auto it = chests.find(k); if (it != chests.end()) c.assign(it->second.slots, it->second.slots + CHEST_SLOTS); chests.erase(k); }
    else if (kind == MC_FURNACE || kind == MC_POLY || kind == MC_CRUSH) {
        FurnaceMap& fm = kind == MC_FURNACE ? furnaces : kind == MC_POLY ? polymers : crushers;
        auto it = fm.find(k); if (it != fm.end()) c = {it->second.in, it->second.fuel, it->second.out}; fm.erase(k);
    } else if (kind == MC_RECYCLER) {
        auto it = recyclers.find(k);
        if (it != recyclers.end()) { const Recycler& r = it->second; c.assign(r.in, r.in + Recycler::IN); c.insert(c.end(), r.out, r.out + Recycler::OUT); c.push_back(r.fuel); }
        recyclers.erase(k);
    } else if (kind == MC_GRAVE) { auto it = graves.find(k); if (it != graves.end()) c.assign(it->second.slots, it->second.slots + GRAVE_SLOTS); graves.erase(k); }
    c.erase(std::remove_if(c.begin(), c.end(), [](const Stack& s) { return s.empty(); }), c.end());
    return c;
}

// ---------- Verbindung beenden ----------
void mpStop(const char* why = nullptr) {
    if (mpRole == MP_NONE && !mpServer && !mpConnecting) { mpScan.close(); return; }
    net::Out o; o.str(why ? why : "");
    if (mpRole == MP_HOST) {
        for (MpPeer& p : mpPeers) if (p.conn) { p.conn->send(MM_BYE, o); p.conn->pump(); }
        mpSavePlayers();
    } else if (mpServer) {
        std::vector<uint8_t> rec; mpPlayerBlob(rec);
        mpServer->send(MM_INV, rec);
        mpServer->send(MM_BYE, o);
        mpServer->pump();
    }
    mpPeers.clear();
    mpServer.reset();
    mpListen.close(); mpBeacon.close(); mpScan.close();
    mpLocks.clear();
    mpRole = MP_NONE; mpConnecting = false; mpAwaitOpen = false; mpOpenKind = 0;
    world.netClear();
    mpJoinBuf.clear(); mpMyRecord.clear();
    playerTileBase() = TILE_PL0;
    mpMulticast(false);
    mpKeepAlive(false);  // ab 2.04 Hintergrunddienst beenden
    mpAway = false;
}

// ---------- Gastgeber ----------
bool mpHostStart() {
    if (curSlot < 0) return false;
    if (!mpListen.open(net::TCP_PORT)) { mpNote(lang::tr("MEHRSPIELER: DER ANSCHLUSS IST BELEGT")); return false; }
    mpBeacon.open();
    mpRole = MP_HOST; mpMyId = 0; mpPeers.clear(); mpLocks.clear(); mpNextNetId = 1;
    world.netLogOn = true; world.netLog.clear();
    mpLoadPlayers();
    mpMulticast(true);
    mpKeepAlive(true);  // ab 2.04: im Hintergrund weiterlaufen (Hinweis in der Benachrichtigungsleiste)
    const std::string ip = net::localIp();
    char b[96];
    std::snprintf(b, sizeof b, lang::tr("MEHRSPIELER OFFEN: %s"), ip.empty() ? "?" : ip.c_str());
    mpNote(b, 8.0);
    return true;
}
void mpLoadPlayers() {
    mpPlayerStore.clear();
    FILE* f = fopen(mpPath(curSlot).c_str(), "rb");
    if (!f) return;
    std::vector<uint8_t> buf; uint8_t tmp[4096]; size_t n;
    while ((n = fread(tmp, 1, sizeof tmp, f)) > 0) buf.insert(buf.end(), tmp, tmp + n);
    fclose(f);
    net::In in(buf);
    char tag[4];
    if (!in.bytes(tag, 4) || std::memcmp(tag, "MPS1", 4) != 0) return;
    const uint32_t cnt = in.u32();
    for (uint32_t i = 0; i < cnt && in.ok && i < 1000; ++i) { std::string nm = in.str(); std::vector<uint8_t> b = in.blob(); if (in.ok) mpPlayerStore[nm] = std::move(b); }
}
void mpSavePlayers() {
    if (mpRole != MP_HOST || curSlot < 0) return;
    for (MpPeer& p : mpPeers) if (p.joined && !p.invBlob.empty()) mpPlayerStore[p.name] = p.invBlob;
    if (mpPlayerStore.empty()) return;
    net::Out o;
    o.bytes("MPS1", 4); o.u32(uint32_t(mpPlayerStore.size()));
    for (auto& kv : mpPlayerStore) { o.str(kv.first); o.blob(kv.second); }
    const std::string path = mpPath(curSlot), tmp = path + ".tmp";
    if (FILE* f = fopen(tmp.c_str(), "wb")) {
        const bool ok = fwrite(o.b.data(), 1, o.b.size(), f) == o.b.size();
        fclose(f);
        if (ok) replaceFile(tmp.c_str(), path.c_str());  // ab 2.17 auch unter Windows
    }
}
void mpSendTo(MpPeer& p, uint8_t type, const net::Out& o) { if (p.conn && p.joined) p.conn->send(type, o); }
void mpBroadcast(uint8_t type, const net::Out& o, int except = -1) { for (MpPeer& p : mpPeers) if (p.id != except) mpSendTo(p, type, o); }
void mpWriteSkin(net::Out& o, const skins::Skin& s) { o.bytes(s.data(), s.size()); }
void mpHostAccept() {
    for (int guard = 0; guard < 4; ++guard) {
        const netsys::sock fd = mpListen.accept();
        if (fd == netsys::BAD) break;
        if (int(mpPeers.size()) >= MP_MAX_PEERS) { netsys::close(fd); continue; }
        MpPeer p;
        p.conn = std::make_unique<net::Conn>();
        p.conn->adopt(fd);
        p.lastRecv = now();
        int id = 1;
        for (;; ++id) { bool used = false; for (const MpPeer& q : mpPeers) used |= q.id == id; if (!used) break; }
        p.id = uint8_t(id);
        mpPeers.push_back(std::move(p));
    }
}
void mpHostHello(MpPeer& p, net::In& in) {
    auto deny = [&](const char* why) { net::Out o; o.str(why); p.conn->send(MM_DENY, o); p.conn->pump(); p.conn->close(); };
    const uint32_t proto = in.u32();
    const std::string ver = in.str();
    std::string name = in.str();
    if (!in.bytes(p.skin.data(), p.skin.size())) { deny("FEHLER"); return; }
    if (proto != net::PROTO || ver != DELVEHOLLOW_VERSION) { deny("ANDERE SPIELVERSION"); return; }
    if (inSulfurNow()) { deny("DER GASTGEBER IST IM SCHWEFELBRUCH"); return; }
    p.name = mpUniqueName(name, p.id);  // eindeutig machen
    for (int s = 0; s < MP_SKIN_SLOTS; ++s) { bool used = false; for (const MpPeer& q : mpPeers) used |= q.joined && q.skinSlot == s; if (!used) { p.skinSlot = s; break; } }
    p.skinDirty = true;
    // Willkommen: Nummer, Seed, Einstellungen der Welt, der ganze Spielstand, gespeicherte Daten dieses Spielers, die anderen Spieler
    const WorldCfg wc = readWorldCfg(curSlot);
    std::vector<uint8_t> save;
    buildSave(save);
    net::Out o;
    o.u8(p.id); o.str(p.name); o.u32(world.seed());
    o.u8(uint8_t((wc.craft ? 1 : 0) | (wc.immortal ? 2 : 0) | (wc.keep ? 4 : 0) | (wc.peaceful ? 8 : 0) | (wc.realWater ? 16 : 0)));  // 16 ab 2.20: Wasser mit Menge
    o.u8(uint8_t(wc.dayMode)); o.u8(uint8_t(wc.weather)); o.i32(world.terrain()); o.str(worldName(curSlot));
    o.blob(save);
    auto it = mpPlayerStore.find(p.name);
    o.blob(it != mpPlayerStore.end() ? it->second : std::vector<uint8_t>());
    o.f32(pos.x); o.f32(pos.y); o.f32(pos.z);  // Startpunkt für Neue: beim Gastgeber
    std::vector<const MpPeer*> others;
    for (const MpPeer& q : mpPeers) if (q.joined && &q != &p) others.push_back(&q);
    o.u8(uint8_t(others.size() + 1));
    o.u8(0); o.str(playerName.empty() ? std::string("GASTGEBER") : playerName); mpWriteSkin(o, skinStore.activeSkin());
    for (const MpPeer* q : others) { o.u8(q->id); o.str(q->name); mpWriteSkin(o, q->skin); }
    p.conn->send(MM_WELCOME, o);
    p.joined = true;
    if (it != mpPlayerStore.end()) p.invBlob = it->second;
    // den anderen Bescheid sagen
    net::Out j; j.u8(p.id); j.str(p.name); mpWriteSkin(j, p.skin);
    mpBroadcast(MM_PJOIN, j, p.id);
    char b[64]; std::snprintf(b, sizeof b, lang::tr("%s IST BEIGETRETEN"), p.name.c_str());
    mpNote(b);
}
void mpHostDrop(size_t i, bool timeout) {
    MpPeer& p = mpPeers[i];
    if (p.joined) {
        if (!p.invBlob.empty()) mpPlayerStore[p.name] = p.invBlob;
        net::Out o; o.u8(p.id);
        mpBroadcast(MM_PLEAVE, o, p.id);
        char b[64]; std::snprintf(b, sizeof b, lang::tr(timeout ? "%s HAT DIE VERBINDUNG VERLOREN" : "%s HAT DAS SPIEL VERLASSEN"), p.name.c_str());
        mpNote(b);
        needsSave = true;
    }
    for (auto it = mpLocks.begin(); it != mpLocks.end();) { if (it->second == p.id) it = mpLocks.erase(it); else ++it; }
    mpPeers.erase(mpPeers.begin() + long(i));
}
void mpHostHandle(MpPeer& p, uint8_t type, const std::vector<uint8_t>& data) {
    net::In in(data);
    if (!p.joined) { if (type == MM_HELLO) mpHostHello(p, in); return; }
    switch (type) {
        case MM_PSTATE: mpReadState(p, in); break;
        case MM_BLOCKS: {
            const uint32_t n = in.u32();
            net::Out fw; fw.u32(0);
            uint32_t fn = 0;
            for (uint32_t i = 0; i < n && in.ok; ++i) {
                const int x = in.i32(); const int y = in.u8(); const int z = in.i32(); const uint8_t b = in.u8(), m = in.u8();
                if (!in.ok) break;
                const uint8_t old = world.get(x, y, z);
                const int kind = mpContKindAt(old);
                if (kind && mpContKindAt(b) != kind) {  // ein Behälter wurde abgebaut: sein Inhalt geht an den, der ihn abgebaut hat
                    const std::array<int, 3> k{x, y, z};
                    std::vector<Stack> c = mpContContents(kind, k);
                    if (!c.empty()) mpSendLoot(p, float(x) + 0.5f, float(y) + 0.5f, float(z) + 0.5f, c);
                    mpLocks.erase({kind, x, y, z});
                }
                world.netApply(x, y, z, b, m);
                fw.i32(x); fw.u8(uint8_t(y)); fw.i32(z); fw.u8(b); fw.u8(m); ++fn;
            }
            for (int k = 0; k < 4; ++k) fw.b[size_t(k)] = uint8_t(fn >> (8 * k));
            if (fn) { mpBroadcast(MM_BLOCKS, fw, p.id); needsSave = true; }
            break;
        }
        case MM_HITMOB: {
            const uint32_t id = in.u32();
            Mob nm;
            if (!in.bytes(&nm, sizeof nm)) break;
            for (size_t i = 0; i < mobs.size(); ++i) {
                Mob& m = mobs[i];
                if (m.netId != id) continue;
                // was der Treffer verändert (Leben, Rückstoß, Wut, Gift, Brand, Frost, Lähmung); Bewegung rechnet der Gastgeber
                m.hp = std::min(m.hp, nm.hp); m.hurt = nm.hurt; m.panicT = nm.panicT; m.aggroT = nm.aggroT; m.burrowT = nm.burrowT;
                m.vy = nm.vy; m.x = nm.x; m.z = nm.z; m.targetYaw = nm.targetYaw;
                m.poisonT = nm.poisonT; m.poisonLeft = std::max(m.poisonLeft, nm.poisonLeft);
                m.dotT = std::max(m.dotT, nm.dotT); m.fireT = std::max(m.fireT, nm.fireT); m.slowT = std::max(m.slowT, nm.slowT); m.stunT = std::max(m.stunT, nm.stunT);
                m.hitBy = int8_t(p.id);
                if (m.hp <= 0.f && m.type != MOB_GHOST) killMob(i);
                break;
            }
            break;
        }
        case MM_OPEN: {
            const int kind = in.u8(); const int x = in.i32(), y = in.i32(), z = in.i32();
            if (!in.ok) break;
            const std::array<int, 4> lk{kind, x, y, z};
            net::Out o; o.u8(uint8_t(kind)); o.i32(x); o.i32(y); o.i32(z);
            auto it = mpLocks.find(lk);
            if (mpContKindAt(world.get(x, y, z)) != kind || (it != mpLocks.end() && it->second != p.id)) { p.conn->send(MM_OPENNO, o); break; }
            mpLocks[lk] = p.id;
            if (kind == MC_CHEST) ensureRoomLoot(x, y, z);  // Truhe eines unterirdischen Raums: Beute beim ersten Öffnen
            if (kind == MC_FURNACE) furnaces[{x, y, z}]; else if (kind == MC_POLY) polymers[{x, y, z}]; else if (kind == MC_CRUSH) crushers[{x, y, z}];
            else if (kind == MC_RECYCLER) recyclers[{x, y, z}]; else if (kind == MC_CHEST) chests[{x, y, z}];
            std::vector<uint8_t> blob; mpContBlob(kind, {x, y, z}, blob);
            o.blob(blob);
            p.conn->send(MM_OPENOK, o);
            break;
        }
        case MM_CONT: case MM_CLOSE: {
            const int kind = in.u8(); const int x = in.i32(), y = in.i32(), z = in.i32();
            const std::vector<uint8_t> blob = in.blob();
            if (!in.ok) break;
            const std::array<int, 4> lk{kind, x, y, z};
            auto it = mpLocks.find(lk);
            const bool mine = it != mpLocks.end() && it->second == p.id;
            if ((mine || (it == mpLocks.end() && kind == MC_GRAVE)) && !blob.empty()) { mpContApply(kind, {x, y, z}, blob); needsSave = true; }
            if (type == MM_CLOSE && mine) mpLocks.erase(it);
            break;
        }
        case MM_INV: p.invBlob = data; needsSave = true; break;
        case MM_BYE: p.conn->close(); break;
        case MM_HITPLAYER: mpHostHitPlayer(p, in); break;  // ab 2.04
        case MM_RENAME: mpHostRename(p, in); break;        // ab 2.04
        default: break;
    }
}
void mpReadState(MpPeer& p, net::In& in) {
    p.tx = in.f32(); p.ty = in.f32(); p.tz = in.f32(); p.tyaw = in.f32(); p.tpitch = in.f32();
    p.walk = in.f32(); p.walkAmt = in.f32(); p.swing = in.f32();
    p.held.type = in.u8(); p.held.dmg = in.u16(); p.held.count = p.held.type ? 1 : 0;
    for (int8_t& a : p.armorT) a = int8_t(in.u8());
    {   // ab 2.06 Bit 2: Schleiermond; ab 2.23 Bit 2-5: Tanz (0 = keiner)
        const uint8_t f = in.u8();
        p.dead = (f & 1) != 0; p.veil = (f & 2) != 0;
        const uint8_t dn = uint8_t((f >> 2) & 15);
        if (dn != p.dance) { p.dance = dn; p.danceT0 = now(); }
    }
    if (!in.ok) return;
    if (!p.hasPos) { p.x = p.tx; p.y = p.ty; p.z = p.tz; p.yaw = p.tyaw; p.pitch = p.tpitch; p.hasPos = true; }
}
void mpWriteState(net::Out& o, float x, float y, float z, float yw, float pt, float wk, float wa, float sw, const Stack& held, const Stack armor[4], bool dd, bool veil, int danceNo = 0) {
    o.f32(x); o.f32(y); o.f32(z); o.f32(yw); o.f32(pt); o.f32(wk); o.f32(wa); o.f32(sw);
    o.u8(held.empty() ? 0 : held.type); o.u16(held.empty() ? 0 : held.dmg);
    for (int k = 0; k < 4; ++k) { ArmorInfo ai; o.u8(uint8_t((!armor[k].empty() && armorInfo(armor[k].type, ai)) ? ai.tier : -1)); }
    o.u8(uint8_t((dd ? 1 : 0) | (veil ? 2 : 0) | ((danceNo & 15) << 2)));  // ab 2.23 Bit 2-5: Tanz
}
void mpSendLoot(MpPeer& p, float x, float y, float z, const std::vector<Stack>& items) {
    net::Out o; o.f32(x); o.f32(y); o.f32(z); o.u16(uint16_t(items.size()));
    for (const Stack& s : items) { o.u8(s.type); o.u8(s.count); o.u16(s.dmg); }
    mpSendTo(p, MM_LOOT, o);
}
// Tier wurde beim Gastgeber getötet: alle bekommen es mit (Leiche, Geräusch)
void mpOnMobKilled(const Mob& m) {
    if (mpRole != MP_HOST || !m.netId) return;
    net::Out o; o.u32(m.netId);
    mpBroadcast(MM_MOBKILL, o);
}
void mpHurtPeer(int id, float dmg, int cause, float fx, float fz, float kb = 1.f) {
    MpPeer* p = mpPeerById(id);
    if (!p) return;
    net::Out o; o.f32(dmg); o.i32(cause); o.f32(fx); o.f32(fz); o.f32(kb);  // kb ab 2.04 (Rückstoß-Faktor)
    mpSendTo(*p, MM_HURT, o);
}
// ---------- ab 2.04: Namen während des Spiels ändern ----------
// Wird der Name in den Optionen geändert, sehen ihn die anderen sofort; der Gastgeber trägt die gespeicherten Daten
// (Inventar) unter dem neuen Namen weiter.
std::string mpUniqueName(std::string name, int selfId) const {
    if (name.empty()) name = "SPIELER";
    name = name.substr(0, PLAYER_NAME_MAX);
    const std::string base = name;
    for (int n = 2; ; ++n) {
        bool clash = selfId != 0 && name == playerName;
        for (const MpPeer& q : mpPeers) clash |= q.id != selfId && q.joined && q.name == name;
        if (!clash) return name;
        name = base.substr(0, PLAYER_NAME_MAX - 2) + " " + std::to_string(n);
    }
}
void mpOnNameChanged(const std::string& oldName) {
    if (playerName == oldName) return;
    if (mpRole == MP_CLIENT && mpServer) { net::Out o; o.str(playerName); mpServer->send(MM_RENAME, o); }
    else if (mpRole == MP_HOST) {
        const std::string nm = mpUniqueName(playerName, 0);
        net::Out o; o.u8(0); o.str(nm);
        mpBroadcast(MM_RENAME, o);
    }
}
void mpHostRename(MpPeer& p, net::In& in) {
    const std::string want = in.str();
    if (!in.ok) return;
    const std::string nm = mpUniqueName(want, p.id);
    if (nm == p.name) return;
    auto it = mpPlayerStore.find(p.name);
    if (it != mpPlayerStore.end()) { mpPlayerStore[nm] = std::move(it->second); mpPlayerStore.erase(p.name); }
    char b[96]; std::snprintf(b, sizeof b, lang::tr("%s HEISST JETZT %s"), p.name.c_str(), nm.c_str()); mpNote(b);
    p.name = nm;
    needsSave = true;
    net::Out o; o.u8(p.id); o.str(nm);
    mpBroadcast(MM_RENAME, o);  // auch an ihn selbst (falls der Name angepasst wurde)
}
void mpClientRename(net::In& in) {
    const int id = in.u8(); const std::string nm = in.str();
    if (!in.ok || id == mpMyId) return;
    if (MpPeer* p = mpPeerById(id)) {
        if (p->name == nm) return;
        char b[96]; std::snprintf(b, sizeof b, lang::tr("%s HEISST JETZT %s"), p->name.c_str(), nm.c_str()); mpNote(b);
        p->name = nm;
    }
}

// ---------- ab 2.04: andere Spieler schlagen ----------
static constexpr float MP_PLAYER_R = 0.35f, MP_PLAYER_H = 1.8f, MP_HIT_REACH = 4.f;
static constexpr float MP_PVP_MAX_DMG = 40.f;  // in alten Einheiten (stärkstes Schwert mit allem Zubehör liegt darunter)
// Strahl gegen den Körper eines anderen Spielers (Quader); Abstand oder -1
static float mpPeerRayHit(const MpPeer& p, const V3& e, const V3& d, float maxD) {
    const float lo[3] = {p.x - MP_PLAYER_R, p.y, p.z - MP_PLAYER_R}, hi[3] = {p.x + MP_PLAYER_R, p.y + MP_PLAYER_H, p.z + MP_PLAYER_R};
    const float o[3] = {e.x, e.y, e.z}, dd[3] = {d.x, d.y, d.z};
    float t0 = 0.f, t1 = maxD;
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(dd[a]) < 1e-6f) { if (o[a] < lo[a] || o[a] > hi[a]) return -1.f; continue; }
        float ta = (lo[a] - o[a]) / dd[a], tb = (hi[a] - o[a]) / dd[a];
        if (ta > tb) std::swap(ta, tb);
        t0 = std::max(t0, ta); t1 = std::min(t1, tb);
        if (t0 > t1) return -1.f;
    }
    return t0;
}
// nächster getroffener Mitspieler vor maxD (Nummer) oder -1; maxD wird auf den Abstand gekürzt
int mpPickPeer(const V3& e, const V3& d, float& maxD) const {
    int best = -1;
    for (const MpPeer& p : mpPeers) {
        if (!p.joined || !p.hasPos || p.dead) continue;
        const float t = mpPeerRayHit(p, e, d, std::min(maxD, MP_HIT_REACH));
        if (t >= 0.f && t < maxD) { maxD = t; best = p.id; }
    }
    return best;
}
// Schlag auf einen anderen Spieler: der Gastgeber schickt ihm den Treffer, ein Mitspieler meldet ihn dem Gastgeber
void mpHitPlayer(int id, float dmg, bool strong) {
    MpPeer* p = mpPeerById(id);
    if (!p) return;
    p->hurtT = 0.35f;
    spawnBlood(p->x, p->y + 1.1f, p->z, 8);
    sfx.playRec(REC_MOBHIT, 0.7f);
    const float kb = strong ? 1.5f : 1.f;
    if (mpRole == MP_HOST) mpHurtPeer(id, dmg, CAUSE_PVP, pos.x, pos.z, kb);
    else if (mpServer) { net::Out o; o.u8(uint8_t(id)); o.f32(dmg); o.f32(kb); mpServer->send(MM_HITPLAYER, o); }
}
// ein Spieler wurde von einem anderen geschlagen (beim Gastgeber angekommen): Treffer zustellen
void mpHostHitPlayer(MpPeer& from, net::In& in) {
    const int id = in.u8(); float dmg = in.f32(); float kb = in.f32();
    if (!in.ok || from.dead || !(dmg > 0.f)) return;
    dmg = std::min(dmg, MP_PVP_MAX_DMG); kb = std::max(0.5f, std::min(kb, 2.f));
    auto nearOk = [&](float x, float y, float z) { const float dx = x - from.x, dy = y - from.y, dz = z - from.z; return dx * dx + dy * dy + dz * dz < 7.f * 7.f; };
    if (id == 0) {  // der Gastgeber selbst
        if (dead || mpAway || !nearOk(pos.x, pos.y, pos.z)) return;
        mpTakePvp(dmg, from.x, from.z, kb);
        return;
    }
    MpPeer* t = mpPeerById(id);
    if (!t || t == &from || t->dead || !nearOk(t->x, t->y, t->z)) return;
    t->hurtT = 0.35f;
    mpHurtPeer(id, dmg, CAUSE_PVP, from.x, from.z, kb);
}
// selbst getroffen (von Tier oder Spieler über das Netz): Schaden und Rückstoß
int mpPvpTaken = 0;  // (für Tests: Schläge anderer Spieler bekommen)
void mpTakePvp(float dmg, float fx, float fz, float kb) {
    ++mpPvpTaken;
    const float hp0 = hp;
    hurt(dmg, false, CAUSE_PVP);
    if (hp < hp0) knockFrom(fx, fz, knockFor(dmg) * kb, 4.5f);
}
// nächster lebender Spieler (Gastgeber oder Mitspieler) zu einem Punkt; who = -1 Gastgeber, sonst Nummer des Mitspielers
float mpNearestPlayer(float x, float z, float& px, float& py, float& pz, int& who, bool& isDead) const {
    float bd = mpAway ? 1e12f : (pos.x - x) * (pos.x - x) + (pos.z - z) * (pos.z - z);  // ab 2.04 Gastgeber im Hintergrund: kein Ziel
    px = pos.x; py = pos.y; pz = pos.z; who = -1; isDead = dead || mpAway;
    if (mpRole != MP_HOST) return std::sqrt(bd);
    for (const MpPeer& p : mpPeers) {
        if (!p.joined || !p.hasPos) continue;
        const float d = (p.x - x) * (p.x - x) + (p.z - z) * (p.z - z);
        if ((isDead && !p.dead) || ((d < bd) && !(p.dead && !isDead))) { bd = d; px = p.x; py = p.y; pz = p.z; who = p.id; isDead = p.dead; }
    }
    return std::sqrt(bd);
}
bool mpChunkNearPeer(int cx, int cz, int r) const {
    for (const MpPeer& p : mpPeers) {
        if (!p.joined || !p.hasPos) continue;
        const int dx = cx - World::floorDiv(int(std::floor(p.x)), CX), dz = cz - World::floorDiv(int(std::floor(p.z)), CZ);
        if (dx * dx + dz * dz <= r * r + r) return true;
    }
    return false;
}
bool mpNearAnyPeer(float x, float z, float r) const {
    if (mpRole != MP_HOST) return false;
    for (const MpPeer& p : mpPeers) if (p.joined && p.hasPos && std::fabs(p.x - x) < r && std::fabs(p.z - z) < r) return true;
    return false;
}
void mpHostSendWorldState(double t) {
    // Blockänderungen des Gastgebers (Abbauen, Wasser, Öfen, ...) an alle
    if (!world.netLog.empty()) {
        net::Out o; o.u32(uint32_t(world.netLog.size()));
        for (const World::NetChange& c : world.netLog) { o.i32(c.x); o.u8(c.y); o.i32(c.z); o.u8(c.b); o.u8(c.m); }
        world.netLog.clear();
        mpBroadcast(MM_BLOCKS, o);
    }
    if (t - mpStateT >= 0.05) {  // Lage aller Spieler, 20 mal je Sekunde
        mpStateT = t;
        for (MpPeer& to : mpPeers) {
            if (!to.joined) continue;
            net::Out o;
            uint8_t n = 0; o.u8(0);
            o.u8(0); mpWriteState(o, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, inv.slots[selected], inv.armor, dead, wearsAcc(ACC_VEIL), danceId + 1); ++n;
            for (const MpPeer& q : mpPeers) {
                if (!q.joined || q.id == to.id || !q.hasPos) continue;
                o.u8(q.id);
                Stack ar[4];
                net::Out tmp;
                o.f32(q.tx); o.f32(q.ty); o.f32(q.tz); o.f32(q.tyaw); o.f32(q.tpitch); o.f32(q.walk); o.f32(q.walkAmt); o.f32(q.swing);
                o.u8(q.held.type); o.u16(q.held.dmg);
                for (int8_t a : q.armorT) o.u8(uint8_t(a));
                o.u8(uint8_t((q.dead ? 1 : 0) | (q.veil ? 2 : 0) | ((q.dance & 15) << 2)));
                ++n;
                (void)ar; (void)tmp;
            }
            o.b[0] = n;
            to.conn->send(MM_PLAYERS, o);
        }
    }
    if (t - mpMobT >= 0.05) {  // Tiere in der Nähe jedes Mitspielers
        mpMobT = t;
        for (Mob& m : mobs) if (!m.netId) m.netId = mpNextNetId++;
        for (MpPeer& to : mpPeers) {
            if (!to.joined || !to.hasPos) continue;
            net::Out o; o.u16(0);
            uint16_t n = 0;
            for (const Mob& m : mobs) {
                if (std::fabs(m.x - to.x) > MP_MOB_R || std::fabs(m.z - to.z) > MP_MOB_R) continue;
                o.bytes(&m, sizeof m); ++n;
            }
            o.b[0] = uint8_t(n); o.b[1] = uint8_t(n >> 8);
            to.conn->send(MM_MOBS, o);
        }
    }
    if (t - mpTimeT >= 1.0) {  // Tageszeit und Wetter
        mpTimeT = t;
        net::Out o; o.f32(worldTime); o.u8(uint8_t(dayMode)); o.u8(uint8_t(weatherMode)); o.bytes(&wx, sizeof wx);
        mpBroadcast(MM_TIME, o);
    }
    if (t - mpBeaconT >= 1.0) {
        mpBeaconT = t;
        if (!inSulfurNow()) mpBeacon.announce(DELVEHOLLOW_VERSION, playerName, worldName(curSlot), mpPeerCount() + 1);
    }
}
void mpHostPoll() {
    const double t = now();
    mpHostAccept();
    for (size_t i = 0; i < mpPeers.size();) {
        MpPeer& p = mpPeers[i];
        p.conn->pump();
        uint8_t type; std::vector<uint8_t> data;
        int guard = 0;
        while (!p.conn->dead && guard++ < 512 && p.conn->next(type, data)) { p.lastRecv = t; mpHostHandle(mpPeers[i], type, data); }
        mpBytesIn += p.conn->bytesIn; p.conn->bytesIn = 0;
        if (p.conn->dead || t - p.lastRecv > 15.0) { mpHostDrop(i, !p.conn->dead); continue; }
        ++i;
    }
    mpHostSendWorldState(t);
    for (MpPeer& p : mpPeers) { p.conn->pump(); mpBytesOut += p.conn->bytesOut; p.conn->bytesOut = 0; }
}

// ---------- Mitspieler ----------
void mpJoin(const std::string& ip) {
    mpStop();
    mpServer = std::make_unique<net::Conn>();
    if (!net::validIp(ip) || !mpServer->connectTo(ip, net::TCP_PORT)) { mpServer.reset(); mpNote(lang::tr("KEINE VERBINDUNG")); return; }
    mpConnecting = true; mpConnectT = now(); mpHelloSent = false;
    mpRole = MP_NONE;
    mpNote(lang::tr("VERBINDE ..."), 10.0);
}
void mpClientPoll() {
    if (!mpServer) return;
    const double t = now();
    if (mpServer->connecting) {
        if (!mpServer->finishConnect() && (mpServer->dead || t - mpConnectT > 8.0)) { mpServer.reset(); mpConnecting = false; mpNote(lang::tr("KEINE VERBINDUNG")); return; }
    }
    if (!mpServer->connecting && !mpServer->dead && !mpHelloSent) {  // verbunden: Hallo (auch wenn der Aufbau sofort fertig war)
        mpHelloSent = true;
        net::Out o; o.u32(net::PROTO); o.str(DELVEHOLLOW_VERSION); o.str(playerName); mpWriteSkin(o, skinStore.activeSkin());
        mpServer->send(MM_HELLO, o);
    }
    mpServer->pump();
    uint8_t type; std::vector<uint8_t> data;
    int guard = 0;
    while (mpServer && !mpServer->dead && guard++ < 512 && mpServer->next(type, data)) mpClientHandle(type, data);
    if (!mpServer) return;
    if (mpServer->dead) { mpLost(lang::tr("DIE VERBINDUNG ZUM GASTGEBER IST ABGEBROCHEN")); return; }
    if (mpHelloSent && mode != Mode::PLAY && t - mpStateT >= 1.0) {  // beim Laden oder im Menü: Lebenszeichen, damit der Gastgeber nicht trennt
        mpStateT = t;
        mpServer->send(MM_PING, net::Out());
    }
    if (mpRole == MP_CLIENT && mode == Mode::PLAY) {
        if (!world.netLog.empty()) {  // eigene Änderungen an den Gastgeber
            net::Out o; o.u32(uint32_t(world.netLog.size()));
            for (const World::NetChange& c : world.netLog) { o.i32(c.x); o.u8(c.y); o.i32(c.z); o.u8(c.b); o.u8(c.m); }
            world.netLog.clear();
            mpServer->send(MM_BLOCKS, o);
        }
        if (t - mpStateT >= 0.05) {
            mpStateT = t;
            net::Out o; mpWriteState(o, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, inv.slots[selected], inv.armor, dead, wearsAcc(ACC_VEIL), danceId + 1);
            mpServer->send(MM_PSTATE, o);
        }
        if (t - mpInvT >= 10.0) { mpInvT = t; std::vector<uint8_t> rec; mpPlayerBlob(rec); mpServer->send(MM_INV, rec); }
        if (mpOpenKind && !mpAwaitOpen && t - mpContT >= 0.25) {  // offener Behälter: Inhalt bei Änderung schicken
            mpContT = t;
            mpSendCont(MM_CONT, false);
        }
    }
    mpServer->pump();
}
void mpSendCont(uint8_t type, bool force) {
    if (!mpServer || !mpOpenKind) return;
    std::vector<uint8_t> blob; mpContBlob(mpOpenKind, mpOpenKey, blob);
    if (!force && blob == mpOpenLast) return;
    mpOpenLast = blob;
    net::Out o; o.u8(uint8_t(mpOpenKind)); o.i32(mpOpenKey[0]); o.i32(mpOpenKey[1]); o.i32(mpOpenKey[2]); o.blob(blob);
    mpServer->send(type, o);
}
void mpLost(const std::string& why) {
    const bool inWorld = mode == Mode::PLAY || mode == Mode::LOADING || gameOverlay();
    mpServer.reset();
    mpRole = MP_NONE; mpConnecting = false;
    world.netClear();
    mpPeers.clear();
    playerTileBase() = TILE_PL0;
    if (inWorld) {
        releaseAll(); invOpen = false; curSlot = -1; worldInit = false; stopMusic();
        mode = Mode::MENU;
    }
    mpNote(why, 6.0);
}
void mpReadSkinInto(net::In& in, MpPeer& p) { in.bytes(p.skin.data(), p.skin.size()); p.skinDirty = true; }
void mpClientHandle(uint8_t type, const std::vector<uint8_t>& data) {
    net::In in(data);
    switch (type) {
        case MM_DENY: { const std::string why = in.str(); mpServer.reset(); mpConnecting = false; mpNote(lang::tr(why.c_str()), 6.0); break; }
        case MM_WELCOME: {
            mpMsgUntil = 0.0;  // "VERBINDE ..." ausblenden
            mpMyId = in.u8(); const std::string myName = in.str(); const uint32_t seed = in.u32();
            const uint8_t fl = in.u8();
            WorldCfg wc; wc.craft = fl & 1; wc.immortal = (fl & 2) != 0; wc.keep = (fl & 4) != 0; wc.peaceful = (fl & 8) != 0;
            wc.realWater = (fl & 16) != 0;  // ab 2.20 (das Wasser rechnet der Gastgeber; hier zählt es für die Höhe der Wasserflächen)
            wc.dayMode = in.u8(); wc.weather = in.u8(); wc.terrain = in.i32(); mpWorldName = in.str();
            mpJoinBuf = in.blob(); mpMyRecord = in.blob();
            const float sx = in.f32(), sy = in.f32(), sz = in.f32();
            const int n = in.u8();
            std::vector<MpPeer> peers;
            for (int i = 0; i < n && in.ok; ++i) { MpPeer p; p.id = in.u8(); p.name = in.str(); mpReadSkinInto(in, p); p.skinSlot = i; p.joined = true; peers.push_back(std::move(p)); }
            if (!in.ok) { mpLost(lang::tr("FEHLER BEIM BEITRETEN")); break; }
            mpPeers = std::move(peers);
            mpRole = MP_CLIENT; mpConnecting = false;
            mpJoinCfg = wc; mpJoinSeed = seed; mpJoinBlob = &mpJoinBuf;
            mpJoinSpawn = {sx, sy, sz};
            (void)myName;
            startSlot(-1);
            mpJoinBlob = nullptr;
            mpJoinBuf.clear(); mpJoinBuf.shrink_to_fit();
            world.netLogOn = true; world.netNoLoad = true; world.netLog.clear();
            mpMulticast(false);
            break;
        }
        case MM_PJOIN: {
            MpPeer p; p.id = in.u8(); p.name = in.str(); mpReadSkinInto(in, p); p.joined = true;
            for (int s = 0; s < MP_SKIN_SLOTS; ++s) { bool used = false; for (const MpPeer& q : mpPeers) used |= q.skinSlot == s; if (!used) { p.skinSlot = s; break; } }
            char b[64]; std::snprintf(b, sizeof b, lang::tr("%s IST BEIGETRETEN"), p.name.c_str()); mpNote(b);
            mpPeers.push_back(std::move(p));
            break;
        }
        case MM_PLEAVE: {
            const int id = in.u8();
            for (size_t i = 0; i < mpPeers.size(); ++i) if (mpPeers[i].id == id) {
                char b[64]; std::snprintf(b, sizeof b, lang::tr("%s HAT DAS SPIEL VERLASSEN"), mpPeers[i].name.c_str()); mpNote(b);
                mpPeers.erase(mpPeers.begin() + long(i)); break;
            }
            break;
        }
        case MM_PLAYERS: {
            const int n = in.u8();
            for (int i = 0; i < n && in.ok; ++i) {
                const int id = in.u8();
                MpPeer* p = mpPeerById(id);
                MpPeer dummy;
                mpReadState(p ? *p : dummy, in);
            }
            break;
        }
        case MM_BLOCKS: {
            const uint32_t n = in.u32();
            for (uint32_t i = 0; i < n && in.ok; ++i) {
                const int x = in.i32(); const int y = in.u8(); const int z = in.i32(); const uint8_t b = in.u8(), m = in.u8();
                if (in.ok) world.netApply(x, y, z, b, m);
            }
            break;
        }
        case MM_MOBS: {
            const int n = in.u16();
            std::vector<Mob> nm;
            nm.reserve(size_t(n));
            for (int i = 0; i < n; ++i) { Mob m; if (!in.bytes(&m, sizeof m)) break; nm.push_back(m); }
            // weich zeichnen: Ausgangspunkt ist die zuletzt bekannte Lage desselben Tiers
            std::unordered_map<uint32_t, const Mob*> old;
            for (const Mob& m : mobs) old[m.netId] = &m;
            for (Mob& m : nm) {
                auto it = old.find(m.netId);
                const Mob* o = it != old.end() ? it->second : nullptr;
                if (o) { const Mob r = interpMob(*o); m.px = r.x; m.py = r.y; m.pz = r.z; m.pyaw = r.yaw; m.pphase = r.phase; m.litX = o->litX; m.litY = o->litY; m.litZ = o->litZ; m.litL = o->litL; m.litT = o->litT; m.litB = o->litB; m.litAge = o->litAge; }
                else { m.px = m.x; m.py = m.y; m.pz = m.z; m.pyaw = m.yaw; m.pphase = m.phase; m.litX = -999999; }
                m.hasPrev = true; m.stepN = 1; m.stepI = 0;
            }
            mobs = std::move(nm);
            tickAcc = 0.f;  // Zwischenlage ab jetzt (der Takt des Gastgebers ist auch 1/20 s)
            break;
        }
        case MM_MOBKILL: {
            const uint32_t id = in.u32();
            for (size_t i = 0; i < mobs.size(); ++i) if (mobs[i].netId == id) {
                const Mob m = mobs[i];
                addCorpse(interpMob(m)); mobSound(m, 1);
                mobs.erase(mobs.begin() + long(i));
                break;
            }
            break;
        }
        case MM_LOOT: {
            const float x = in.f32(), y = in.f32(), z = in.f32();
            const int n = in.u16();
            for (int i = 0; i < n && in.ok; ++i) { Stack s; s.type = in.u8(); s.count = in.u8(); s.dmg = in.u16(); if (in.ok && !s.empty()) spawnDropStack(s, x, y, z); }
            break;
        }
        case MM_TIME: {
            const float wt = in.f32(); const int dm = in.u8(), wm = in.u8();
            weather::State ws;
            if (in.bytes(&ws, sizeof ws)) { worldTime = wt; dayMode = dm; weatherMode = wm; wx = ws; }
            break;
        }
        case MM_HURT: {
            const float dmg = in.f32(); const int cause = in.i32(); const float fx = in.f32(), fz = in.f32();
            if (!in.ok || dead) break;
            const float kb = std::max(0.5f, std::min(2.f, in.f32()));
            if (cause == CAUSE_PVP) { mpTakePvp(dmg, fx, fz, kb); break; }  // ab 2.04 von einem anderen Spieler geschlagen
            { const float hp0 = hp; hurt(dmg, false, cause); if (hp < hp0) knockFrom(fx, fz, knockFor(dmg), 4.f); }
            break;
        }
        case MM_OPENOK: {
            const int kind = in.u8(); const int x = in.i32(), y = in.i32(), z = in.i32();
            const std::vector<uint8_t> blob = in.blob();
            if (!in.ok || !mpAwaitOpen || kind != mpOpenKind || mpOpenKey != std::array<int, 3>{x, y, z}) break;
            mpAwaitOpen = false;
            mpContApply(kind, {x, y, z}, blob);
            mpOpenLast = blob;
            mpOpenScreen(kind, {x, y, z});
            break;
        }
        case MM_OPENNO: { mpAwaitOpen = false; mpOpenKind = 0; mpNote(lang::tr("WIRD GERADE VON JEMAND ANDEREM BENUTZT")); break; }
        case MM_RENAME: mpClientRename(in); break;   // ab 2.04
        case MM_HITPLAYER: break;
        case MM_BYE: { const std::string why = in.str(); mpLost(why.empty() ? lang::tr("DER GASTGEBER HAT DAS SPIEL BEENDET") : lang::tr(why.c_str())); break; }
        default: break;
    }
}
V3 mpJoinSpawn{0, 0, 0};
// nach dem Laden des Spielstands des Gastgebers: eigenes Inventar, eigener Ort; Dinge, die nur der Gastgeber hat, weg
void mpAfterJoinLoad() {
    inv = Inventory(); phantomChest = Chest(); hp = MAX_HP; dead = false; refillSlot = -1;
    if (!mpMyRecord.empty() && mpApplyPlayerBlob(mpMyRecord)) {}
    else { pos = mpJoinSpawn; pos.x += 1.f; spawnKnown = false; }
    mobs.clear(); drops.clear(); balloons.clear(); riding = -1; seated = false; waypoints.clear(); saplings.clear();
    mpPeersResetPos();
}
void mpPeersResetPos() { for (MpPeer& p : mpPeers) p.hasPos = false; }
// Behälter öffnen: Mitspieler fragen erst den Gastgeber; beim Gastgeber gesperrt, solange ein Mitspieler ihn offen hat
bool mpBeforeOpen(int kind, const std::array<int, 3>& k) {
    if (mpRole == MP_CLIENT) {
        if (mpAwaitOpen) return true;
        mpOpenKind = kind; mpOpenKey = k; mpAwaitOpen = true;
        net::Out o; o.u8(uint8_t(kind)); o.i32(k[0]); o.i32(k[1]); o.i32(k[2]);
        mpServer->send(MM_OPEN, o);
        return true;
    }
    if (mpRole == MP_HOST) {
        auto it = mpLocks.find({kind, k[0], k[1], k[2]});
        if (it != mpLocks.end() && it->second != 0) { mpNote(lang::tr("WIRD GERADE VON JEMAND ANDEREM BENUTZT")); return true; }
        mpLocks[{kind, k[0], k[1], k[2]}] = 0;
        mpOpenKind = kind; mpOpenKey = k;
    }
    return false;
}
void mpOpenScreen(int kind, const std::array<int, 3>& k) {
    if (kind == MC_CHEST) { chestKey = k; phantomOpen = false; openScreen(3); }
    else if (kind == MC_FURNACE) { furnaceKey = k; openScreen(2); }
    else if (kind == MC_CRUSH) { crushKey = k; openScreen(2); crushOpen = true; }
    else if (kind == MC_POLY) { polyKey = k; openScreen(2); polyOpen = true; }
    else if (kind == MC_RECYCLER) { recyclerKey = k; openScreen(8); }
    else if (kind == MC_GRAVE) { graveKey = k; openScreen(6); }
}
// Behälter geschlossen (closeInventory): Mitspieler schicken den Inhalt und geben ihn frei
void mpOnClose() {
    if (!mpOpenKind) return;
    if (mpRole == MP_CLIENT && mpServer && !mpAwaitOpen) mpSendCont(MM_CLOSE, true);
    if (mpRole == MP_HOST) mpLocks.erase({mpOpenKind, mpOpenKey[0], mpOpenKey[1], mpOpenKey[2]});
    if (!mpAwaitOpen) { mpOpenKind = 0; mpOpenLast.clear(); }
}
// Mitspieler: ein neuer Grabstein (Tod) gehört dem Gastgeber
void mpSendGrave(const std::array<int, 3>& k) {
    if (mpRole != MP_CLIENT || !mpServer) return;
    std::vector<uint8_t> blob; mpContBlob(MC_GRAVE, k, blob);
    net::Out o; o.u8(MC_GRAVE); o.i32(k[0]); o.i32(k[1]); o.i32(k[2]); o.blob(blob);
    mpServer->send(MM_CONT, o);
}
// Mitspieler hat ein Tier getroffen: der neue Zustand geht an den Gastgeber
void mpSendHit(const Mob& m) {
    if (mpRole != MP_CLIENT || !mpServer || !m.netId) return;
    net::Out o; o.u32(m.netId); o.bytes(&m, sizeof m);
    mpServer->send(MM_HITMOB, o);
}

// ---------- jedes Bild ----------
void mpFrame(float dt) {
    if (mpRole == MP_HOST) mpHostPoll();
    else if (mpServer) mpClientPoll();
    if (mode == Mode::MENU && mpScan.fd != netsys::BAD) { mpScan.close(); if (mpRole != MP_HOST) mpMulticast(false); }  // Suche beendet: WLAN-Sperre frei
    // Mitspieler weich bewegen
    const float a = std::min(1.f, dt * 12.f);
    for (MpPeer& p : mpPeers) {
        p.hurtT = std::max(0.f, p.hurtT - dt);
        if (!p.hasPos) continue;
        p.x += (p.tx - p.x) * a; p.y += (p.ty - p.y) * a; p.z += (p.tz - p.z) * a;
        float dy = p.tyaw - p.yaw;
        while (dy > 3.14159265f) dy -= 6.2831853f;
        while (dy < -3.14159265f) dy += 6.2831853f;
        p.yaw += dy * a; p.pitch += (p.tpitch - p.pitch) * a;
        if ((p.tx - p.x) * (p.tx - p.x) + (p.tz - p.z) * (p.tz - p.z) > 400.f) { p.x = p.tx; p.y = p.ty; p.z = p.tz; }
    }
}
// Gastgeber in einem Menü (Handbuch, Einstellungen): die Welt läuft für die anderen weiter
// ---------- ab 2.04: Gastgeber im Hintergrund ----------
// Geht der Gastgeber kurz ins Handymenü, bleibt die App am Leben, hat aber keine Grafik mehr. Dann läuft hier alle 50 ms
// die Welt für die Mitspieler weiter: Netz, Tageszeit, Wasser, Öfen, Tiere und das Erzeugen von Chunks um die Mitspieler.
// Der Gastgeber selbst steht still und wird nicht angegriffen. Damit Android die App dabei nicht einfriert oder beendet,
// hält ein kleiner Vordergrunddienst mit Hinweis in der Benachrichtigungsleiste sie wach.
bool mpAway = false;
double mpAwaySince = 0.0;
bool mpHostAwayActive() const { return mpRole == MP_HOST && worldInit && !running(); }
void mpAwayFrame() {
    const double t = now();
    if (!mpAway) { mpAway = true; mpAwaySince = t; lastT = t; }
    const float dt = float(std::min(0.25, std::max(0.0, t - lastT)));
    lastT = t;
    mpFrame(dt);
    if (mpRole != MP_HOST) { mpAwayEnd(); return; }
    mpHostBackgroundTick(dt);
    updateMobs(dt);
    takeGenerated();
    size_t genFlight = workers.genInFlight();
    mpStreamPeers(genFlight);
    if (needsSave && t - lastSaveT > 30.0) saveGame();
}
void mpAwayEnd() {
    mpAway = false;
    lastT = now();
}
void mpHostBackgroundTick(float dt) {
    if (mpRole != MP_HOST || !worldInit) return;
    clockT += dt;
    if (dayMode == 0) worldTime = daynight::wrapTime(worldTime + dt);
    tickAcc += dt;
    int ticks = 0;
    while (tickAcc >= TICK && ticks < 4) { tickAcc -= TICK; ++ticks; worldTick(TICK); }
    if (ticks == 4) tickAcc = std::min(tickAcc, TICK);
}

// ---------- Mitspieler zeichnen ----------
void mpUploadSkins() {
    for (MpPeer& p : mpPeers) {
        if (!p.skinDirty || p.skinSlot < 0 || atlasPx.size() < size_t(ATLAS_PX) * ATLAS_PX * 4) continue;
        p.skinDirty = false;
        for (int k = 0; k < skins::FACES; ++k) {
            const int t = TILE_MP_SKIN0 + p.skinSlot * 36 + k, tx = (t % ATLAS_N) * TILE_PX, ty = (t / ATLAS_N) * TILE_PX;
            for (int y = 0; y < TILE_PX; ++y)
                for (int x = 0; x < TILE_PX; ++x) {
                    const uint8_t* q = &p.skin[(size_t(k) * 256 + size_t((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX)) * 3];
                    uint8_t* d = &atlasPx[(size_t(ty + y) * ATLAS_PX + size_t(tx + x)) * 4];
                    d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
                }
            if (tex) {
                glBindTexture(GL_TEXTURE_2D, tex);
                std::vector<uint8_t> tile(size_t(TILE_PX) * TILE_PX * 4);
                for (int y = 0; y < TILE_PX; ++y) std::memcpy(&tile[size_t(y) * TILE_PX * 4], &atlasPx[(size_t(ty + y) * ATLAS_PX + size_t(tx)) * 4], size_t(TILE_PX) * 4);
                glTexSubImage2D(GL_TEXTURE_2D, 0, tx, ty, TILE_PX, TILE_PX, GL_RGBA, GL_UNSIGNED_BYTE, tile.data());
            }
        }
        if (tex) glGenerateMipmap(GL_TEXTURE_2D);
    }
}
void mpPeerMeshes(std::vector<Vertex>& V, float maxD, std::vector<Vertex>* veilV = nullptr) {
    for (const MpPeer& p : mpPeers) {
        if (!p.joined || !p.hasPos || p.dead || p.skinSlot < 0) continue;
        const float dx = p.x - pos.x, dz = p.z - pos.z;
        if (dx * dx + dz * dz > maxD * maxD) continue;
        if (hiddenByTerrain(p.x, p.y - 0.2f, p.y + 2.2f, p.z, 1.f)) continue;  // ab 2.13 hinter Gelände (Namensschild bleibt)
        float light, torchL, blueL;
        approxLight(p.x, p.y + 1.f, p.z, light, torchL, blueL);
        light *= rtxFigureShade(p.x, p.y + 1.f, p.z);  // ab 2.24 RAYTRACING: ULTRA: im Schatten dunkler
        const size_t v0 = V.size();
        ++g_rtBoxGroup;  // ab 2.24 (RAYTRACING: ULTRA, core/Mobs.h): jeder Mitspieler ist eine eigene Figur
        playerTileBase() = TILE_MP_SKIN0 + p.skinSlot * 36;
        PlayerPose dposeBuf;  // ab 2.23: der Mitspieler tanzt
        const PlayerPose* dpose = nullptr;
        if (p.dance > 0) {
            const float dt = float(now() - p.danceT0);
            dposeBuf = dance::pose(p.dance - 1, dt);
            playerPoseScale(dposeBuf, dance::ease(dt / 0.35f));
            dpose = &dposeBuf;
        }
        const bool holding = !p.held.empty() && !dpose;
        playerMesh(p.x, p.y, p.z, p.yaw, p.pitch, p.walk, p.walkAmt, p.swing, light, V, torchL, holding, dpose);
        playerTileBase() = TILE_PL0;
        int at[4];
        for (int k = 0; k < 4; ++k) at[k] = p.armorT[k] >= 0 ? TILE_ITEM0 + 131 + p.armorT[k] : -1;
        playerArmorMesh(at, p.x, p.y, p.z, p.yaw, p.pitch, p.walk, p.walkAmt, p.swing, light, V, torchL, holding, dpose);
        if (holding) {
            const uint8_t t = p.held.type;
            ToolInfo ti; SwordInfo si;
            const bool tool = toolInfo(t, ti) || swordInfo(t, si) || t == FISHING_ROD || isWand(t) || t == GLOWSTICK;
            const bool block = isBlockType(t) && !(t == TORCH || t == PHANTOM_TORCH || isCrossPlant(t) || isLadder(t) || t == ANVIL || t == RESPAWN_CORE || isConnBlock(t));
            playerHeldItem(handMesh(t, p.held.dmg), t == SLINGSHOT ? 3 : (tool ? 0 : (block ? 1 : 2)), p.x, p.y, p.z, p.yaw, p.walk, p.walkAmt, p.swing, light, torchL, V);
        }
        for (size_t k = v0; k < V.size(); ++k) V[k].sky = light;
        if (p.veil && veilV) { veilV->insert(veilV->end(), V.begin() + long(v0), V.end()); V.resize(v0); }  // ab 2.06
    }
}
void mpDrawNames() {
    for (const MpPeer& p : mpPeers) {
        if (!p.joined || !p.hasPos || p.dead) continue;
        float sx, sy;
        if (!worldToScreen(p.x, p.y + 2.15f, p.z, sx, sy)) continue;
        const float d = std::sqrt((p.x - pos.x) * (p.x - pos.x) + (p.z - pos.z) * (p.z - pos.z));
        if (d > 64.f) continue;
        const float lp = std::max(1.f, std::floor(H * 0.0042f));
        const float tw = textW(p.name.c_str(), lp);
        rect(sx - tw * 0.5f - lp * 2.f, sy - lp * 9.f, tw + lp * 4.f, lp * 9.f, 0.f, 0.f, 0.f, 0.45f);
        const float r = p.hurtT > 0.f ? 0.35f : 1.f;  // ab 2.04: kurz rot nach einem Schlag
        drawText(p.name.c_str(), sx - tw * 0.5f, sy - lp * 8.f, lp, 1.f, r, r, 1.f);
    }
}
void mpDrawNote() {
    if (now() >= mpMsgUntil || mpMsgText.empty()) return;
    const float a = float(std::min(1.0, mpMsgUntil - now()));
    float tp = std::max(2.f, std::floor(H * 0.0048f));
    while (tp > 1.f && textW(mpMsgText.c_str(), tp) > W * 0.92f) tp -= 1.f;
    const float tw = textW(mpMsgText.c_str(), tp);
    // im Spiel oben, in den Menüs unten (oben steht dort der Titel)
    const float y = mode == Mode::PLAY ? H * 0.11f : mode == Mode::MULTI ? H * 0.905f : H * 0.925f;
    rect(W * 0.5f - tw * 0.5f - tp * 3.f, y - tp * 2.f, tw + tp * 6.f, tp * 11.f, 0.f, 0.f, 0.f, 0.70f * a);
    drawText(mpMsgText.c_str(), W * 0.5f - tw * 0.5f, y, tp, 1.f, 1.f, 0.85f, a);
}

// ---------- Menü MEHRSPIELER ----------
struct MpGeo { float x, w, nameY, b1Y, b2Y, b3Y, bh, listY, rowH; int rows; };
MpGeo mpGeo() const {
    MpGeo g;
    g.w = std::min(W * 0.62f, H * 1.1f); g.x = (W - g.w) * 0.5f; g.bh = H * 0.080f;
    g.nameY = H * 0.252f;
    g.b1Y = H * 0.315f; g.b2Y = g.b1Y + g.bh + H * 0.02f; g.b3Y = g.b2Y + g.bh + H * 0.02f;
    g.listY = g.b3Y + g.bh + H * 0.075f; g.rowH = H * 0.075f;
    g.rows = std::max(1, int((H * 0.97f - g.listY) / (g.rowH + H * 0.012f)));
    return g;
}
// Zurück aus „Neue Welt“: kam man aus dem Mehrspieler, geht es dorthin zurück (und die Welt wird nicht als Gastgeber geöffnet)
Mode mpCreateBackMode() { if (!mpHostOnStart) return Mode::WORLDS; mpHostOnStart = false; return Mode::MULTI; }
void openMulti() {
    mode = Mode::MULTI; mpMenuPick = false;
    if (playerName.empty()) { kbFor = 3; kbText.clear(); kbOpen = true; pad.fsel = -1; }  // zuerst einen Namen festlegen
    if (mpScan.fd == netsys::BAD) mpScan.open();
    mpMulticast(true);
}
void drawMulti() {
    const MenuGeo m = menuGeo();
    drawTitle(H * 0.035f, std::max(2.f, std::floor(m.titlePx * 0.55f)));
    drawBackArrow();
    const float hp0 = std::floor(H * 0.0085f);
    mpScan.poll(mpFound, now());
    if (kbOpen && (kbFor == 3 || kbFor == 4)) {  // Tastatur: nur die Frage und die Tasten
        const char* q = kbFor == 3 ? "DEIN NAME IM MEHRSPIELER" : "ADRESSE DES GASTGEBERS";
        drawTextShadowC(q, W * 0.5f, H * 0.17f, fitPx(q, W * 0.8f, std::max(2.f, std::floor(H * 0.0070f))), 1.f, 0.85f, 0.45f);
        drawKeyboard();
        mpDrawNote();
        return;
    }
    drawTextShadowC("MEHRSPIELER", W * 0.5f, H * 0.17f, fitPx("MEHRSPIELER", W * 0.5f, hp0), 1.f, 0.85f, 0.45f);
    const MpGeo g = mpGeo();
    const float lp = std::max(2.f, std::floor(H * 0.0060f));
    auto button = [&](float y, const char* label) {
        bevel(g.x, y, g.w, g.bh, 0.42f, 0.42f, 0.45f, 1.f);
        const float p = fitPx(lang::tr(label), g.w * 0.9f, lp);
        drawTextShadowC(label, W * 0.5f, y + (g.bh - 7.f * p) * 0.5f, p, 1.f, 1.f, 1.f);
    };
    if (!mpMenuPick) {  // ab 2.18 nicht bei der Auswahl der Welt (dort steht die Frage)
        char nb[64]; std::snprintf(nb, sizeof nb, lang::tr("NAME: %s"), playerName.c_str());
        drawTextShadowC(nb, W * 0.5f, g.nameY, std::max(1.f, std::floor(H * 0.0045f)), 0.8f, 0.85f, 0.9f);
    }
    if (mpMenuPick) {  // Einzelspielerwelt wählen (ab 2.18 dieselbe Liste wie unter EINZELSPIELER, ohne Kopieren und Zahnrad)
        const MenuGeo m = mpPickGeo();
        drawTextShadowC("WELCHE WELT OEFFNEN?", W * 0.5f, m.y0 - H * 0.045f, std::max(1.f, std::floor(H * 0.0045f)), 0.9f, 0.9f, 0.9f);
        for (int i = 0; i < NUM_WORLDS; ++i) drawWorldRow(m, i, false);
        (void)lp;
    } else {
        button(g.b1Y, "NEUE WELT ERSTELLEN");
        button(g.b2Y, "EINZELSPIELERWELT OEFFNEN");
        button(g.b3Y, "ADRESSE EINGEBEN");
        const float sp = std::max(1.f, std::floor(H * 0.0045f));
        drawTextShadowC("SPIELE IM WLAN", W * 0.5f, g.listY - H * 0.045f, sp, 0.9f, 0.85f, 0.6f);
        if (mpFound.empty()) drawTextShadowC("SUCHE ...", W * 0.5f, g.listY + H * 0.01f, sp, 0.7f, 0.7f, 0.7f);
        for (int i = 0; i < int(mpFound.size()) && i < g.rows; ++i) {
            const net::Found& f = mpFound[size_t(i)];
            const float y = g.listY + float(i) * (g.rowH + H * 0.012f);
            const bool same = f.version == DELVEHOLLOW_VERSION;
            bevel(g.x, y, g.w, g.rowH, same ? 0.30f : 0.40f, same ? 0.42f : 0.28f, same ? 0.32f : 0.28f, 1.f);
            char b[128];  // die Pixelschrift hat keine Klammern
            if (same) std::snprintf(b, sizeof b, "%s - %s - %d/%d", f.host.c_str(), f.world.c_str(), f.players, MP_MAX_PEERS + 1);
            else std::snprintf(b, sizeof b, "%s - %s - %s %s", f.host.c_str(), f.world.c_str(), lang::tr("VERSION"), f.version.c_str());
            const float p = fitPx(b, g.w * 0.9f, sp);
            drawText(b, W * 0.5f - textW(b, p) * 0.5f, y + (g.rowH - 7.f * p) * 0.5f, p, 1.f, 1.f, 1.f, 1.f);
        }
        const std::string ip = net::localIp();
        char ib[64]; std::snprintf(ib, sizeof ib, lang::tr("DEINE ADRESSE: %s"), ip.empty() ? "-" : ip.c_str());
        drawTextShadowC(ib, W * 0.5f, H * 0.955f, std::max(1.f, std::floor(H * 0.0035f)), 0.6f, 0.6f, 0.65f);
    }
    mpDrawNote();
}
void multiTap(float x, float y) {
    // ab 2.21 der Pfeil oben links geht auch bei offener Tastatur zurück (vorher bekam die Tastatur jede Berührung: Wer beim
    // ersten Mal noch keinen Namen festlegen wollte, kam mit dem Pfeil nicht mehr heraus). Ohne Namen führt er ins Hauptmenü.
    if (backArrowHit(x, y)) { multiBack(); return; }
    if (kbOpen && (kbFor == 3 || kbFor == 4)) { keyboardTap(x, y); return; }
    const MpGeo g = mpGeo();
    auto in = [&](float ry, float rh) { return x >= g.x && x <= g.x + g.w && y >= ry && y <= ry + rh; };
    if (mpMenuPick) {
        const MenuGeo m = mpPickGeo();
        for (int i = 0; i < NUM_WORLDS; ++i) {
            float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh);
            if (x >= sx && x <= sx + sw && y >= sy && y <= sy + sh && slotInfo[i].exists) { sfx.playFx(FX_CLICK, 0.6f); mpMenuPick = false; mpHostOnStart = true; requestStart(i); return; }
        }
        return;
    }
    if (in(g.b1Y, g.bh)) {
        sfx.playFx(FX_CLICK, 0.6f);
        int free = -1;
        for (int i = 0; i < NUM_WORLDS; ++i) if (!slotInfo[i].exists) { free = i; break; }
        if (free < 0) { mpNote(lang::tr("KEIN FREIER WELTPLATZ: ERST EINE WELT LOESCHEN")); return; }
        mpHostOnStart = true;
        openCreate(free, false);
        return;
    }
    if (in(g.b2Y, g.bh)) { sfx.playFx(FX_CLICK, 0.6f); refreshSlots(); mpMenuPick = true; return; }
    if (in(g.b3Y, g.bh)) { sfx.playFx(FX_CLICK, 0.6f); kbFor = 4; kbText.clear(); kbOpen = true; pad.fsel = -1; return; }
    for (int i = 0; i < int(mpFound.size()) && i < g.rows; ++i) {
        const float ry = g.listY + float(i) * (g.rowH + H * 0.012f);
        if (!in(ry, g.rowH)) continue;
        sfx.playFx(FX_CLICK, 0.6f);
        if (mpFound[size_t(i)].version != DELVEHOLLOW_VERSION) { mpNote(lang::tr("ANDERE SPIELVERSION")); return; }
        mpJoin(mpFound[size_t(i)].ip);
        return;
    }
}
void multiBack() {
    sfx.playFx(FX_CLICK, 0.6f);
    if (kbOpen) { kbOpen = false; const bool nameMissing = kbFor == 3 && playerName.empty(); kbFor = 0; if (nameMissing) { mode = Mode::MENU; mpScan.close(); mpMulticast(false); } return; }
    if (mpMenuPick) { mpMenuPick = false; return; }
    if (mpServer) { mpServer.reset(); mpConnecting = false; }
    mpScan.close(); mpMulticast(false);
    mode = Mode::MENU;
}
// Tastatur fertig (Name oder Adresse)
void mpKeyboardDone(int forWhat, const std::string& text) {
    if (forWhat == 3) {
        if (!text.empty()) { const std::string old = playerName; playerName = text; saveOptions(); mpOnNameChanged(old); }  // ab 2.04 auch im laufenden Spiel
        else if (playerName.empty() && mode == Mode::MULTI) { mode = Mode::MENU; mpScan.close(); mpMulticast(false); }
    } else if (forWhat == 4 && !text.empty()) {
        if (!net::validIp(text)) { mpNote(lang::tr("UNGUELTIGE ADRESSE")); return; }
        mpJoin(text);
    }
}
