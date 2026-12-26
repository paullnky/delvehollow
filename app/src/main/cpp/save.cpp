// Speichern: Spielstände, Einstellungen, Weltplätze, Welten exportieren und importieren.
// Was es gibt, steht in save.h.
#include "game.h"
#include "core/NameFilter.h"

// Anzeigename einer Welt: eigener Name oder "WELT n"
std::string Game::worldName(int slot) const {
    if (slot < 0 && mpRole == MP_CLIENT && !mpWorldName.empty()) return mpWorldName;  // ab 2.03 Welt des Gastgebers
    if (slot >= 0 && slot < NUM_WORLDS && !slotInfo[slot].name.empty()) return slotInfo[slot].name;
    char b[32];
    std::snprintf(b, sizeof b, lang::tr("WELT %d"), slot + 1);
    return b;
}

Game::WorldCfg Game::readWorldCfg(int slot) const {
    WorldCfg c;
    c.keep = legacyKeepInv;
    if (FILE* f = fopen(cfgPath(slot).c_str(), "r")) {
        char line[64];
        int v;
        while (fgets(line, sizeof line, f)) {
            if (std::sscanf(line, "craft=%d", &v) == 1) c.craft = v != 0;
            if (std::sscanf(line, "immortal=%d", &v) == 1) c.immortal = v != 0;
            if (std::sscanf(line, "keepinv=%d", &v) == 1) c.keep = v != 0;
            if (std::sscanf(line, "peaceful=%d", &v) == 1) c.peaceful = v != 0;
            // "realwater=1" (2.20 bis 2.31, WASSER: REALISTISCH) wird ab 2.32 nicht mehr gelesen: Wasser fließt wieder normal
            if (std::sscanf(line, "noclip=%d", &v) == 1) c.noclip = v != 0;  // ab 1.70
            if (std::sscanf(line, "xray=%d", &v) == 1) c.xray = v != 0;
            if (std::sscanf(line, "daymode=%d", &v) == 1) c.dayMode = std::max(0, std::min(2, v));  // ab 1.71
            if (std::sscanf(line, "weather=%d", &v) == 1) c.weather = std::max(0, std::min(2, v));  // ab 1.72
            if (std::sscanf(line, "biome=%d", &v) == 1) c.biome = v;
            if (std::sscanf(line, "mountains=%d", &v) == 1 && v == 1) c.terrain = std::max(c.terrain, 1);  // 1.63
            if (std::sscanf(line, "terrain=%d", &v) == 1) c.terrain = v;
            { long long ll; double dd;  // ab 2.09
              if (std::sscanf(line, "lastplayed=%lld", &ll) == 1) c.lastPlayed = ll;
              if (std::sscanf(line, "playtime=%lf", &dd) == 1) c.playSec = std::max(0.0, dd); }
            if (std::sscanf(line, "day=%d", &v) == 1) c.day = std::max(0, v);  // ab 2.34
            if (std::strncmp(line, "name=", 5) == 0) {  // ab 1.68: eigener Name der Welt
                c.name = line + 5;
                while (!c.name.empty() && (c.name.back() == '\n' || c.name.back() == '\r')) c.name.pop_back();
                if (c.name.size() > size_t(WORLD_NAME_MAX)) c.name.resize(size_t(WORLD_NAME_MAX));
            }
        }
        fclose(f);
        return c;
    }
    // noch keine .cfg (Welten aus 1.21/1.22): die Flags stehen ganz am Ende des Spielstands ("FCX5" + 1 Byte)
    if (FILE* f = fopen(slotPath(slot).c_str(), "rb")) {
        uint8_t t[5];
        if (fseek(f, -5, SEEK_END) == 0 && fread(t, 1, 5, f) == 5 && std::memcmp(t, "FCX5", 4) == 0) {
            c.craft = (t[4] & 1) != 0;
            c.immortal = (t[4] & 2) != 0;
        }
        fclose(f);
    }
    return c;
}

void Game::writeWorldCfg(int slot, const WorldCfg& c) const {
    FILE* f = fopen(cfgPath(slot).c_str(), "w");
    if (!f) return;
    std::fprintf(f, "craft=%d\nimmortal=%d\nkeepinv=%d\npeaceful=%d\nbiome=%d\nmountains=%d\nterrain=%d\n", c.craft ? 1 : 0, c.immortal ? 1 : 0, c.keep ? 1 : 0,
                 c.peaceful ? 1 : 0, c.biome, c.terrain >= 1 ? 1 : 0, std::max(0, c.terrain));
    std::fprintf(f, "noclip=%d\nxray=%d\ndaymode=%d\nweather=%d\n", c.noclip ? 1 : 0, c.xray ? 1 : 0, c.dayMode, c.weather);  // ab 1.70, daymode ab 1.71, weather ab 1.72
    if (!c.name.empty()) std::fprintf(f, "name=%s\n", c.name.c_str());  // ab 1.68
    if (c.lastPlayed > 0) std::fprintf(f, "lastplayed=%lld\n", c.lastPlayed);  // ab 2.09
    if (c.playSec > 0.0) std::fprintf(f, "playtime=%.0f\n", c.playSec);
    if (c.day > 0) std::fprintf(f, "day=%d\n", c.day);  // ab 2.34
    fclose(f);
}

void Game::loadOptions() {
    FILE* f = fopen(optionsPath().c_str(), "r");
    if (f) {
        char line[64];
        int coordsSaved = -1, optVer = 0;
        while (fgets(line, sizeof line, f)) {
            int v;
            if (std::sscanf(line, "optver=%d", &v) == 1) optVer = v;
            if (std::sscanf(line, "view=%d", &v) == 1) viewR = std::max(VIEW_MIN, std::min(VIEW_MAX, v));
            if (std::sscanf(line, "volume=%d", &v) == 1) volumePct = std::max(0, std::min(100, v));
            if (std::sscanf(line, "keepinv=%d", &v) == 1) legacyKeepInv = v != 0;
            if (std::sscanf(line, "coords=%d", &v) == 1) coordsSaved = v;
            if (std::sscanf(line, "music=%d", &v) == 1) musicPct = std::max(0, std::min(100, v));
            if (std::sscanf(line, "musicalways=%d", &v) == 1) musicAlways = v != 0;  // ab 1.85
            if (std::sscanf(line, "bright=%d", &v) == 1) brightPct = std::max(0, std::min(100, v));
            if (std::sscanf(line, "fps=%d", &v) == 1) fpsLimit = std::max(FPS_MIN, std::min(FPS_MAX, v));
            if (std::sscanf(line, "autojump=%d", &v) == 1) autoJump = v != 0;
            if (std::sscanf(line, "showfps=%d", &v) == 1) showFps = v != 0;
            if (std::sscanf(line, "showperf=%d", &v) == 1) showPerf = v != 0;  // ab 1.96
            if (std::sscanf(line, "lod=%d", &v) == 1) lodOn = v != 0;  // ab 1.99
            if (std::sscanf(line, "contrast=%d", &v) == 1) contrastHigh = v != 0;  // ab 2.06
            // ab 2.32 ohne "shadows" (SCHATTEN ist entfernt, Schatten kommen von RAYTRACING), "dynres", "glow", "filmlook",
            // "lightcolors", "fog" und "wind" (nicht mehr in den Optionen); WELLEN und WOLKEN unter neuen Namen, damit die neuen
            // Vorgaben gelten
            if (std::sscanf(line, "raytracing=%d", &v) == 1) { rtOn = v != 0; rtUltra = v >= 2; }  // ab 2.19; ab 2.24: 2 = ULTRA
            if (std::sscanf(line, "waves2=%d", &v) == 1) wavesOn = v != 0;  // ab 2.32 (2.21 bis 2.31: waves)
            if (std::sscanf(line, "clouds3=%d", &v) == 1) fxCloudsOn = v != 0;  // ab 2.35 (2.32 bis 2.34: clouds2), damit die neue Vorgabe NORMAL gilt
            if (std::sscanf(line, "vibration=%d", &v) == 1) vibrateOn = v != 0;  // ab 2.34
            if (std::sscanf(line, "mapplayers=%d", &v) == 1) mapShowPlayers = v != 0;  // ab 2.04
            if (std::strncmp(line, "name=", 5) == 0) {  // ab 2.03 Name im Mehrspieler
                std::string nm(line + 5);
                while (!nm.empty() && (nm.back() == '\n' || nm.back() == '\r')) nm.pop_back();
                playerName = nm.substr(0, PLAYER_NAME_MAX);
                if (!namefilter::allowed(playerName)) playerName.clear();  // ab 2.36 nicht erlaubt: unter MEHRSPIELER wird neu gefragt
            }
            if (std::sscanf(line, "fov=%d", &v) == 1) fovDeg = std::max(FOV_MIN, std::min(FOV_MAX, v));
            if (std::sscanf(line, "look=%d", &v) == 1) lookPct = std::max(0, std::min(100, v));
            if (std::sscanf(line, "clock=%d", &v) == 1) showClock = v != 0;
            if (std::sscanf(line, "lowperf=%d", &v) == 1) { perfLevel = std::max(0, std::min(2, v)); lowPerf = perfLevel > 0; }  // ab 2.07 drei Stufen (alt: 0/1)
            if (std::sscanf(line, "texrot=%d", &v) == 1) texRotate = v != 0;
            if (std::sscanf(line, "invert=%d", &v) == 1) invertLook = v != 0;
            if (std::sscanf(line, "uitrans=%d", &v) == 1) uiTransPct = std::max(0, std::min(100, v));
            if (std::strncmp(line, HUD_KEY, std::strlen(HUD_KEY)) == 0 && line[std::strlen(HUD_KEY)] == '=' &&
                std::sscanf(line + std::strlen(HUD_KEY) + 1, "%d", &v) == 1) hudPct = std::max(HUD_MIN, std::min(HUD_MAX, v));  // ab 1.91 (ab 2.32 Xbox: hudx)
            if (std::sscanf(line, "render=%d", &v) == 1) renderPct = std::max(RENDER_MIN, std::min(100, v));  // ab 1.79
            if (std::sscanf(line, "gamma=%d", &v) == 1) gammaPct = std::max(GAMMA_MIN, std::min(GAMMA_MAX, v));  // ab 2.18
            int c;
            if (std::sscanf(line, "snd%d=%d", &c, &v) == 2 && c >= 0 && c < SND_CATS) sndPct[c] = std::max(0, std::min(100, v));
            if (std::sscanf(line, "lang=%d", &v) == 1) lang::current() = (v == lang::EN) ? lang::EN : lang::DE;
            unsigned fk;
            if (std::sscanf(line, "fav=%u", &fk) == 1 && bookFavs.size() < 512 && std::find(bookFavs.begin(), bookFavs.end(), uint32_t(fk)) == bookFavs.end()) bookFavs.push_back(uint32_t(fk));  // ab 1.74
        }
        fclose(f);
        // ab 1.61 sind die Koordinaten standardmäßig aus: eine ältere Einstellung (ohne optver) zählt nicht mehr
        if (optVer >= 161 && coordsSaved >= 0) showCoords = coordsSaved != 0;
        // ab 1.82 neue Vorgaben für Musik (30) und Wetter (20): wer die alten Vorgaben (60, 70) nie geändert hat, bekommt die neuen
        if (optVer < 207 && fpsLimit == FPS_MAX) fpsLimit = 60;  // ab 2.07: die alte Vorgabe 120 einmalig auf die neue Vorgabe 60
        if (optVer < 211) { lodOn = true; contrastHigh = true; }  // ab 2.11: neue Vorgaben LOD an und Kontrast hoch, einmalig auch für ältere Einstellungen
        if (optVer < 182) { if (musicPct == 60) musicPct = 30; if (sndPct[SoundSystem::SC_WEATHER] == 70) sndPct[SoundSystem::SC_WEATHER] = 20; }
    }
    applyOptions();
}

void Game::saveOptions() {
    ovlShot = false;  // ab 2.35 geänderte Einstellungen: Bild hinter dem Weltmenü neu aufnehmen
    FILE* f = fopen(optionsPath().c_str(), "w");
    if (!f) return;
    std::fprintf(f, "optver=211\nshowfps=%d\nfov=%d\n", showFps ? 1 : 0, fovDeg);  // ab 2.11 (2.07 bis 2.10: 207, vorher 182)
    std::fprintf(f, "showperf=%d\n", showPerf ? 1 : 0);  // ab 1.96
    std::fprintf(f, "lod=%d\n", lodOn ? 1 : 0);  // ab 1.99
    std::fprintf(f, "contrast=%d\n", contrastHigh ? 1 : 0);  // ab 2.06
    std::fprintf(f, "raytracing=%d\n", rtOn ? (rtUltra ? 2 : 1) : 0);  // ab 2.19; ab 2.24: 2 = ULTRA
    std::fprintf(f, "waves2=%d\nclouds3=%d\n", wavesOn ? 1 : 0, fxCloudsOn ? 1 : 0);  // ab 2.32
    if (!playerName.empty()) std::fprintf(f, "name=%s\n", playerName.c_str());  // ab 2.03
    std::fprintf(f, "vibration=%d\n", vibrateOn ? 1 : 0);  // ab 2.34
    std::fprintf(f, "mapplayers=%d\n", mapShowPlayers ? 1 : 0);  // ab 2.04
    std::fprintf(f, "look=%d\nclock=%d\nlowperf=%d\ntexrot=%d\ninvert=%d\n", lookPct, showClock ? 1 : 0, perfLevel, texRotate ? 1 : 0, invertLook ? 1 : 0);
    for (int c = 0; c < SND_CATS; ++c) std::fprintf(f, "snd%d=%d\n", c, sndPct[c]);
    std::fprintf(f, "uitrans=%d\n", uiTransPct);
    std::fprintf(f, "%s=%d\n", HUD_KEY, hudPct);  // ab 1.91 (ab 2.32 Xbox: hudx)
    std::fprintf(f, "render=%d\n", renderPct);
    std::fprintf(f, "gamma=%d\n", gammaPct);  // ab 2.18
    std::fprintf(f, "musicalways=%d\n", musicAlways ? 1 : 0);  // ab 1.85
    for (uint32_t fk : bookFavs) std::fprintf(f, "fav=%u\n", unsigned(fk));  // ab 1.74 Lieblingsrezepte
    std::fprintf(f, "view=%d\nvolume=%d\nkeepinv=%d\ncoords=%d\nfps=%d\nautojump=%d\nlang=%d\nmusic=%d\nbright=%d\n", viewR, volumePct, legacyKeepInv ? 1 : 0,
                 showCoords ? 1 : 0, fpsLimit, autoJump ? 1 : 0, lang::current(), musicPct, brightPct);
    fclose(f);
}

// ----- Speichern / Laden -----
std::string Game::dataDir() const {
    const char* dir = (app && app->activity) ? app->activity->internalDataPath : nullptr;
    return std::string(dir ? dir : ".");
}

void Game::saveGame(bool sync) {
    if ((mode != Mode::PLAY && !gameOverlay()) || !worldInit || curSlot < 0) { if (sync) saver.wait(); return; }  // ab 1.73 auch aus Handbuch/Einstellungen im Spiel
    const double t0 = now();
    saveStats();
    std::vector<uint8_t> buf;
    buildSave(buf);
    saveBuildMs = (now() - t0) * 1000.0;
    if (saver.takeFailure()) LOGE("Speichern fehlgeschlagen (Hintergrund)");
    saver.submit(slotPath(curSlot), std::move(buf));  // ab 1.66: Schreiben im Hintergrund
    {   // ab 2.09: zuletzt gespielt und Spielzeit der Welt
        WorldCfg c = readWorldCfg(curSlot);
        c.playSec += worldPlayAcc; worldPlayAcc = 0.0;
        c.day = worldDay;
        c.lastPlayed = (long long)std::time(nullptr);
        writeWorldCfg(curSlot, c);
    }
    needsSave = false;
    lastSaveT = now();
    if (sync) {
        saver.wait();
        if (saver.takeFailure()) { LOGE("Speichern fehlgeschlagen"); needsSave = true; }
    }
    mpSavePlayers();  // ab 2.03 Mehrspieler: Inventar und Ort der Mitspieler
}

// ab 2.03 ausgelagert: den ganzen Spielstand zusammenstellen (Speichern; im Mehrspieler bekommt ihn jeder Mitspieler beim Beitreten)
void Game::buildSave(std::vector<uint8_t>& buf) {
    buf = {'V', 'X', 'L', '6'};
    putU32(buf, world.seed());
    {   // ab 1.69: wer sitzt, steht beim Laden oben auf dem Möbel
        const V3 sp = seated ? V3{seatX + 0.5f, float(seatY) + 1.01f, seatZ + 0.5f} : pos;
        putF32(buf, sp.x); putF32(buf, sp.y); putF32(buf, sp.z);
    }
    putF32(buf, yaw); putF32(buf, pitch);
    buf.push_back((uint8_t)selected);
    Inventory snap = inv;
    snap.closeHeld();    // Stapel in der Hand zurück ins Inventar
    const size_t balAct = balloons.size();  // ab 1.85: Ballons und Flöße der anderen Welt hinten anhängen (riding zeigt nur auf vordere)
    balloons.insert(balloons.end(), otherBalloons.begin(), otherBalloons.end());
    snap.serialize(buf);
    serializeFurnaces(buf, furnaces);
    serializeChests(buf, chests);
    world.serialize(buf);
    buf.insert(buf.end(), {'F', 'C', 'X', '1'});  // Zusatzblock: Tageszeit und Setzlinge (ältere Spielstände haben ihn nicht)
    putF32(buf, worldTime);
    putU32(buf, uint32_t(saplings.size()));
    for (const Sapling& sp : saplings) { putU32(buf, uint32_t(sp.x)); putU32(buf, uint32_t(sp.y)); putU32(buf, uint32_t(sp.z)); putF32(buf, sp.remaining); }
    buf.insert(buf.end(), {'F', 'C', 'X', '2'});  // Zusatzblock ab 1.4: Leben, Brennen, Startpunkt, Rüstung
    putF32(buf, hp);
    putF32(buf, burnT);
    buf.push_back(uint8_t((spawnKnown ? 1 : 0) | (dead ? 2 : 0)));
    putF32(buf, spawnX); putF32(buf, spawnY); putF32(buf, spawnZ);
    for (const Stack& a : inv.armor) putStack(buf, a);
    buf.insert(buf.end(), {'F', 'C', 'X', '3'});  // Zusatzblock ab 1.18: die fünfte Inventarreihe (Plätze 32-39)
    snap.serializeExtra(buf);
    buf.insert(buf.end(), {'F', 'C', 'X', '4'});  // Zusatzblock ab 1.19: Zweithand
    putStack(buf, snap.offhand);
    buf.insert(buf.end(), {'F', 'C', 'X', '5'});  // Zusatzblock ab 1.21: Gottmodus
    buf.push_back(uint8_t((godCraft ? 1 : 0) | (godImmortal ? 2 : 0) | (keepInv ? 4 : 0)));
    buf.insert(buf.end(), {'F', 'C', 'X', '6'});  // Zusatzblock ab 1.26: Respawnkerne
    putU32(buf, uint32_t(respawnCores.size()));
    for (auto& rc : respawnCores) for (int k = 0; k < 3; ++k) putU32(buf, uint32_t(rc[k]));
    buf.insert(buf.end(), {'F', 'C', 'X', '7'});  // Zusatzblock ab 1.27: Grabsteine
    serializeGraves(buf, graves);
    buf.insert(buf.end(), {'F', 'C', 'X', '8'});  // Zusatzblock ab 1.29: Tiere und schon bevölkerte Chunks
    putU32(buf, uint32_t(std::count_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.type != MOB_QUEEN && m.type != MOB_WARDEN; }) +
                         std::count_if(otherMobs.begin(), otherMobs.end(), [](const Mob& m) { return m.type != MOB_QUEEN && m.type != MOB_WARDEN; })));
    for (int pass = 0; pass < 2; ++pass)  // ab 1.85 beide Welten (beim Laden nach Koordinaten wieder getrennt)
    for (const Mob& m : pass == 0 ? mobs : otherMobs) {
        if (m.type == MOB_QUEEN || m.type == MOB_WARDEN) continue;  // ab 1.75: die Königin erscheint beim nächsten Besuch wieder an ihrem Nest (ab 1.85 auch der Basaltkönig in seiner Halle)
        putU32(buf, m.type);
        putF32(buf, m.x); putF32(buf, m.y); putF32(buf, m.z); putF32(buf, m.yaw); putF32(buf, m.hp);
    }
    putU32(buf, uint32_t(spawnedChunks.size()));
    for (int64_t k : spawnedChunks) { putU32(buf, uint32_t(uint64_t(k) >> 32)); putU32(buf, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); }
    buf.insert(buf.end(), {'F', 'C', 'X', '9'});  // Zusatzblock ab 1.35: Rucksack und sein Inhalt
    putStack(buf, snap.backpack);
    for (const Stack& st : snap.bag) putStack(buf, st);
    // ab 1.95 Accessoire-Plätze 0..3 in den Blöcken der früheren vier Kettenplätze (4..5 im Block Q, 6..7 im Block T)
    buf.insert(buf.end(), {'F', 'C', 'X', 'A'});  // Zusatzblock ab 1.36: Schmuckplatz
    putStack(buf, snap.acc[0]);
    buf.insert(buf.end(), {'F', 'C', 'X', 'C'});  // Zusatzblock ab 1.44: zweiter Kettenplatz
    putStack(buf, snap.acc[1]);
    buf.insert(buf.end(), {'F', 'C', 'X', 'G'});  // Zusatzblock ab 1.61: dritter Kettenplatz
    putStack(buf, snap.acc[2]);
    buf.insert(buf.end(), {'F', 'C', 'X', 'J'});  // Zusatzblock ab 1.67: vierter Kettenplatz
    putStack(buf, snap.acc[3]);
    buf.insert(buf.end(), {'F', 'C', 'X', 'B'});  // Zusatzblock ab 1.38: Recycler
    serializeRecyclers(buf, recyclers);
    buf.insert(buf.end(), {'F', 'C', 'X', 'D'});  // Zusatzblock ab 1.52: die vierte Truhenreihe (Plätze 25-32)
    serializeChestsExtra(buf, chests);
    buf.insert(buf.end(), {'F', 'C', 'X', 'E'});  // Zusatzblock ab 1.54: Inhalt der Phantomtruhen (gemeinsam)
    for (const Stack& st : phantomChest.slots) putStack(buf, st);
    buf.insert(buf.end(), {'F', 'C', 'X', 'F'});  // Zusatzblock ab 1.56: Karte (erkundete Chunks)
    flushMap(SIZE_MAX);  // ab 1.66: gesammelte Chunks zuerst eintragen
    worldMap.serialize(buf);
    buf.insert(buf.end(), {'F', 'C', 'X', 'H'});  // Zusatzblock ab 1.61: Heißluftballons und der, in dem man sitzt
    serializeBalloons(buf);
    buf.insert(buf.end(), {'F', 'C', 'X', 'I'});  // Zusatzblock ab 1.62: Ort des letzten Todes (Grab)
    for (int i = 0; i < 3; ++i) putU32(buf, uint32_t(lastDeath[i]));
    saveExtraBlocks(buf);  // ab 1.67
    balloons.resize(balAct);
}

void Game::serializeWaypoints(std::vector<uint8_t>& d) const {
    putU32(d, uint32_t(waypoints.size()));
    for (const Waypoint& w : waypoints) {
        putU32(d, uint32_t(w.x)); putU32(d, uint32_t(w.y)); putU32(d, uint32_t(w.z));
        d.push_back(uint8_t((w.on ? 1 : 0) | (w.color << 1)));
        const size_t n = std::min<size_t>(w.name.size(), 24);
        d.push_back(uint8_t(n));
        d.insert(d.end(), w.name.begin(), w.name.begin() + long(n));
    }
}

void Game::deserializeWaypoints(const uint8_t* p, const uint8_t* e) {
    waypoints.clear();
    uint32_t n;
    if (!getU32(p, e, n) || n > 1000) return;
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t x, y, z;
        if (!getU32(p, e, x) || !getU32(p, e, y) || !getU32(p, e, z) || e - p < 2) return;
        Waypoint w;
        w.x = int(x); w.y = int(y); w.z = int(z);
        w.on = (p[0] & 1) != 0; w.color = uint8_t((p[0] >> 1) & 7);
        const int len = p[1];
        p += 2;
        if (e - p < len) return;
        w.name.assign(reinterpret_cast<const char*>(p), size_t(len));
        p += len;
        waypoints.push_back(w);
    }
}

// ab 1.67: Zusatzblöcke K.. (Länge vorneweg, damit unbekannte übersprungen werden können)
void Game::saveExtraBlocks(std::vector<uint8_t>& buf) {
    auto block = [&](char tag, const std::vector<uint8_t>& d) {
        buf.insert(buf.end(), {'F', 'C', 'X', uint8_t(tag)});
        putU32(buf, uint32_t(d.size()));
        buf.insert(buf.end(), d.begin(), d.end());
    };
    std::vector<uint8_t> d;
    d.clear(); putF32(d, mana); block('K', d);
    d.clear(); serializeGlowsticks(d); block('L', d);
    d.clear(); serializeWaypoints(d); block('M', d);
    d.clear(); d.push_back(uint8_t(HP_SCALE)); block('S', d);  // ab 1.69: Leben/Mana in zehnfachen Einheiten
    d.clear(); wx.save([&](float v) { putF32(d, v); }, [&](uint32_t v) { putU32(d, v); }); block('W', d);  // ab 1.73: Wetter
    d.clear(); serializeFurnaces(d, polymers); block('P', d);  // ab 1.73: Polymerisatoren
    d.clear(); serializeRafts(d); block('R', d);  // ab 1.74: Flöße
    d.clear(); serializeCave175(d); block('Q', d);
    d.clear(); for (int k = 0; k < 3; ++k) putU32(d, uint32_t(lastPortal[k])); block('Y', d);  // ab 1.81: Schwefelloch, durch das man in die Schwefeltiefe kam
    d.clear(); (world.isSulfurWorld() ? world : otherWorld).serializeSdVer(d); block('V', d);  // ab 1.85: Stand des Generators je Chunk der Schwefeltiefe (ab 1.86 aus deren Welt)
    d.clear(); serializeFurnaces(d, crushers); block('Z', d);  // ab 1.76: Zerkleinerer  // ab 1.75: Spinnenkette, Nachtsicht, besiegte Spinnenköniginnen
    d.clear(); d.push_back(uint8_t(world.isSulfurWorld() ? 1 : 0)); otherWorld.serialize(d); block('X', d);  // ab 1.86: die andere Welt
    d.clear(); serializeRecipeKnowledge(d); block('N', d);  // ab 1.93: freigeschaltete Rezepte
    d.clear(); putU32(d, uint32_t(wardensDone.size())); for (int64_t k : wardensDone) { putU32(d, uint32_t(uint64_t(k) >> 32)); putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); } block('U', d);  // ab 1.86 besiegte Basaltkönig
    noteWardenHp();
    d.clear(); putU32(d, uint32_t(wardenHpLeft.size()));
    for (const auto& [k, v] : wardenHpLeft) { putU32(d, uint32_t(uint64_t(k) >> 32)); putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); putF32(d, v); }
    block('O', d);  // ab 1.94 Leben angeschlagener Basaltkönige
    d.clear(); putStack(d, inv.acc[6]); putStack(d, inv.acc[7]);
    block('T', d);  // ab 1.95 Accessoire-Plätze 6 und 7
    d.clear(); { uint64_t m = 0; for (int i = 0; i < INV_SLOTS && i < 64; ++i) if (inv.fav[i] && !inv.slots[i].empty()) m |= uint64_t(1) << i; putU32(d, uint32_t(m)); putU32(d, uint32_t(m >> 32)); }
    block('a', d);  // ab 1.95 Favoriten (Kleinbuchstaben: alle Großbuchstaben sind vergeben; ältere Stände hören hier auf zu lesen, es ist der letzte Block)
}

bool Game::loadExtraBlock(char tag, const uint8_t*& q, const uint8_t* e) {
    uint32_t n;
    if (!getU32(q, e, n) || uint32_t(e - q) < n) return false;
    const uint8_t* p = q;
    const uint8_t* pe = q + n;
    q += n;
    if (tag == 'K') { float m; if (getF32(p, pe, m) && std::isfinite(m)) mana = std::max(0.f, std::min(MANA_MAX, m)); }
    else if (tag == 'N') deserializeRecipeKnowledge(p, pe);  // ab 1.93
    else if (tag == 'L') deserializeGlowsticks(p, pe);
    else if (tag == 'M') deserializeWaypoints(p, pe);
    else if (tag == 'S') loadedScaled = p < pe && *p >= 5;  // ab 1.69
    else if (tag == 'P') { FurnaceMap pm; if (deserializeFurnaces(p, pe, pm)) polymers = pm; }  // ab 1.73
    else if (tag == 'R') deserializeRafts(p, pe);  // ab 1.74
    else if (tag == 'Q') deserializeCave175(p, pe);  // ab 1.75
    else if (tag == 'Z') { FurnaceMap cm; if (deserializeFurnaces(p, pe, cm)) crushers = cm; }  // ab 1.76
    else if (tag == 'V') { if (world.deserializeSdVer(p, pe)) loadedSdVer = true; }  // ab 1.85 (gehört zur Schwefeltiefe, siehe splitWorldsAfterLoad)
    else if (tag == 'U') {  // ab 1.86
        uint32_t n2, a, b;
        if (getU32(p, pe, n2) && n2 < 100000) for (uint32_t i = 0; i < n2 && getU32(p, pe, a) && getU32(p, pe, b); ++i) wardensDone.insert(int64_t((uint64_t(a) << 32) | b));
    }
    else if (tag == 'a') {  // ab 1.95 Favoriten
        uint32_t lo, hi;
        if (getU32(p, pe, lo) && getU32(p, pe, hi)) { const uint64_t m = uint64_t(lo) | uint64_t(hi) << 32; for (int i = 0; i < INV_SLOTS && i < 64; ++i) loadedFav[i] = (m >> i) & 1; }
    }
    else if (tag == 'T') {  // ab 1.95 Accessoire-Plätze 6 und 7
        for (int k = 6; k < 8; ++k) { Stack s; if (getStack(p, pe, s) && (s.empty() || isAccessory(s))) loadedAcc[k] = s; }
    }
    else if (tag == 'O') {  // ab 1.94
        uint32_t n2, a, b; float v;
        if (getU32(p, pe, n2) && n2 < 100000)
            for (uint32_t i = 0; i < n2 && getU32(p, pe, a) && getU32(p, pe, b) && getF32(p, pe, v); ++i)
                if (std::isfinite(v) && v > 0.f) wardenHpLeft[int64_t((uint64_t(a) << 32) | b)] = v;
    }
    else if (tag == 'X' && p < pe) {  // ab 1.86: die andere Welt (Oberwelt bzw. Schwefeltiefe) und welche gerade betreten ist
        const bool act = *p++ != 0;
        if (otherWorld.deserialize(p, pe)) { loadedWorldX = true; loadedActiveSulfur = act; }
    }
    else if (tag == 'Y') { uint32_t a, b, c; if (getU32(p, pe, a) && getU32(p, pe, b) && getU32(p, pe, c)) lastPortal = {int(a), int(b), int(c)}; }  // ab 1.81
    else if (tag == 'W') wx.load([&](float& v) { return getF32(p, pe, v); }, [&](uint32_t& v) { return getU32(p, pe, v); });  // ab 1.73: Wetter
    return true;  // unbekannte Blöcke werden übersprungen
}

bool Game::loadGame() {
    saver.wait();  // ab 1.66: ein noch laufender Hintergrund-Speichervorgang muss fertig sein
    FILE* f = fopen(slotPath(curSlot).c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> buf;
    uint8_t chunkBuf[4096];
    size_t n;
    while ((n = fread(chunkBuf, 1, sizeof chunkBuf, f)) > 0) buf.insert(buf.end(), chunkBuf, chunkBuf + n);
    fclose(f);
    return loadGameFrom(buf);
}

// ab 2.03 ausgelagert: Spielstand aus dem Speicher lesen (Datei oder, im Mehrspieler, vom Gastgeber)
bool Game::loadGameFrom(const std::vector<uint8_t>& buf) {
    refillSlot = -1;  // ab 2.06 (neues Inventar: nichts nachrücken)
    loadedScaled = false;
    loadedSdVer = false;  // ab 1.85
    loadedWorldX = loadedActiveSulfur = false;
    wardensDone.clear(); wardenHpLeft.clear(); rewardMsgUntil = -1.0;
    resetRecipeKnowledge(true);  // ab 1.93: Spielstände ohne Block N (ältere Versionen) zeigen alle Rezepte
    loadedRafts.clear(); loadedRaftRide = -1;  // ab 1.74
    for (auto& a : loadedAcc) a = Stack();  // ab 1.95 (vorher Spinnen- und Schwefelkette)
    for (bool& f : loadedFav) f = false;
    nightVisionT = 0.f; queensDone.clear();  // ab 1.75
    soupT = 0.f;  // ab 1.78

    const uint8_t* p = buf.data();
    const uint8_t* e = p + buf.size();
    if (buf.size() < 4) return false;
    // VXL6: aktuelles Gelände. Ältere Spielstände (VXL2-5) gehören zu einem anderen Gelände und werden verworfen.
    if (std::memcmp(p, "VXL6", 4) != 0) return false;
    const bool v5 = true, v4 = true, v3 = false;
    p += 4;
    uint32_t seed;
    float x, y, z, yw, pt;
    if (!getU32(p, e, seed) || seed != world.seed() || !getF32(p, e, x) || !getF32(p, e, y) ||
        !getF32(p, e, z) || !getF32(p, e, yw) || !getF32(p, e, pt) || p >= e)
        return false;
    uint8_t sel = *p++;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(yw) ||
        !std::isfinite(pt) || std::fabs(x) > 1e6f || std::fabs(z) > 1e6f || y < 0.f || y > CY + 20.f)
        return false;
    Inventory loaded;
    FurnaceMap loadedF;
    ChestMap loadedC;
    Chest loadedPh;  // ab 1.54 Phantomtruhe
    std::vector<Balloon> loadedBalloons;  // ab 1.61
    int loadedRide = -1;
    RecyclerMap loadedR;
    if ((v4 || v3) && !Inventory::deserialize(p, e, loaded, v3)) return false;  // v3: altes Format ohne Abnutzung
    if (v4 && !deserializeFurnaces(p, e, loadedF)) return false;
    if (v5 && !deserializeChests(p, e, loadedC)) return false;
    if (!world.deserialize(p, e)) return false;
    float loadedTime = 120.f;
    std::vector<Sapling> loadedSap;
    if (e - p >= 12 && std::memcmp(p, "FCX1", 4) == 0) {  // optionaler Zusatzblock
        p += 4;
        float tm = 0;
        uint32_t n = 0;
        if (getF32(p, e, tm) && getU32(p, e, n) && n < 100000) {
            if (std::isfinite(tm)) loadedTime = daynight::wrapTime(tm);
            for (uint32_t k = 0; k < n; ++k) {
                uint32_t ux, uy, uz;
                float rem;
                if (!getU32(p, e, ux) || !getU32(p, e, uy) || !getU32(p, e, uz) || !getF32(p, e, rem)) break;
                if (uy < uint32_t(CY) && std::isfinite(rem)) loadedSap.push_back({int(ux), int(uy), int(uz), std::min(600.f, std::max(1.f, rem))});
            }
        }
    }

    // optionaler Zusatzblock ab 1.4 (fehlt er, gilt: volles Leben, keine Rüstung, Startpunkt unbekannt)
    float lhp = MAX_HP, lburn = 0.f, lsx = 8.5f, lsy = 70.f, lsz = 8.5f;
    uint8_t lflags = 0;
    Stack larmor[4];
    uint8_t lgod = 0;
    std::vector<std::array<int, 3>> lcores;  // Respawnkerne (ab 1.26)
    GraveMap lgraves;                         // Grabsteine (ab 1.27)
    std::vector<Mob> lmobs;                   // Tiere (ab 1.29)
    std::unordered_set<int64_t> lspawned;  // Gottmodus (Bit 0 alle Rohstoffe, Bit 1 unsterblich); ältere Spielstände: aus
    if (e - p >= 4 && std::memcmp(p, "FCX2", 4) == 0) {
        const uint8_t* q = p + 4;
        bool ok = getF32(q, e, lhp) && getF32(q, e, lburn) && q < e;
        if (ok) { lflags = *q++; ok = getF32(q, e, lsx) && getF32(q, e, lsy) && getF32(q, e, lsz); }
        for (int i = 0; ok && i < 4; ++i) ok = getStack(q, e, larmor[i]);
        ArmorInfo ai;
        for (int i = 0; ok && i < 4; ++i)
            if (!larmor[i].empty() && !(armorInfo(larmor[i].type, ai) && ai.slot == i)) ok = false;
        if (!ok || !std::isfinite(lhp) || !std::isfinite(lburn) || !std::isfinite(lsx) || !std::isfinite(lsy) || !std::isfinite(lsz)) {
            lhp = MAX_HP; lburn = 0.f; lflags = 0;
            for (auto& a : larmor) a = Stack();
        } else if (e - q >= 4 && std::memcmp(q, "FCX3", 4) == 0) {  // ab 1.18: fünfte Inventarreihe
            q += 4;
            Inventory t = loaded;
            if (t.deserializeExtra(q, e)) {
                loaded = t;
                Stack oh;  // ab 1.19: Zweithand (nur Fackeln)
                if (e - q >= 4 && std::memcmp(q, "FCX4", 4) == 0) {
                    q += 4;
                    if (getStack(q, e, oh) && (oh.empty() || Inventory::offhandOk(oh))) loaded.offhand = oh;
                    if (e - q >= 5 && std::memcmp(q, "FCX5", 4) == 0) {  // ab 1.21: Gottmodus dieser Welt
                        lgod = q[4];
                        q += 5;
                        uint32_t n = 0;
                        if (e - q >= 8 && std::memcmp(q, "FCX6", 4) == 0 && (q += 4, getU32(q, e, n)) && n < 100000) {  // ab 1.26
                            for (uint32_t k = 0; k < n; ++k) {
                                uint32_t a, b2, c2;
                                if (!getU32(q, e, a) || !getU32(q, e, b2) || !getU32(q, e, c2)) break;
                                if (int(b2) >= 0 && int(b2) < CY) lcores.push_back({int(a), int(b2), int(c2)});
                            }
                            if (e - q >= 4 && std::memcmp(q, "FCX7", 4) == 0) {  // ab 1.27: Grabsteine
                                q += 4;
                                GraveMap gm;
                                if (deserializeGraves(q, e, gm)) lgraves = gm;
                                uint32_t nm = 0;
                                if (e - q >= 8 && std::memcmp(q, "FCX8", 4) == 0 && (q += 4, getU32(q, e, nm)) && nm <= 10000) {  // ab 1.29
                                    bool okm = true;
                                    for (uint32_t k = 0; okm && k < nm; ++k) {
                                        uint32_t ty; Mob m;
                                        okm = getU32(q, e, ty) && getF32(q, e, m.x) && getF32(q, e, m.y) && getF32(q, e, m.z) && getF32(q, e, m.yaw) && getF32(q, e, m.hp);
                                        if (okm && ty < MOB_COUNT && std::isfinite(m.x) && std::isfinite(m.y) && std::isfinite(m.z) && m.hp > 0.f) {
                                            m.type = uint8_t(ty); m.targetYaw = m.yaw; m.rng = 0x1234567u + k * 7919u;
                                            lmobs.push_back(m);
                                        }
                                    }
                                    uint32_t nc = 0;
                                    if (okm && getU32(q, e, nc) && nc < 2000000) {
                                        bool okc = true;
                                        for (uint32_t k = 0; k < nc; ++k) {
                                            uint32_t hi, lo;
                                            if (!getU32(q, e, hi) || !getU32(q, e, lo)) { okc = false; break; }
                                            lspawned.insert(int64_t((uint64_t(hi) << 32) | lo));
                                        }
                                        if (okc && e - q >= 4 && std::memcmp(q, "FCX9", 4) == 0) {  // ab 1.35: Rucksack
                                            q += 4;
                                            Stack bp, bg[Inventory::BAG_SLOTS];
                                            bool okb = getStack(q, e, bp) && (bp.empty() || bp.type == BACKPACK);
                                            for (auto& st : bg) okb = okb && getStack(q, e, st);
                                            if (okb) { loaded.backpack = bp; for (int k = 0; k < Inventory::BAG_SLOTS; ++k) loaded.bag[k] = bg[k]; }
                                            // weitere Zusatzblöcke in beliebiger Reihenfolge (ab 1.52; vorher wurde der Recycler-Block
                                            // hinter dem zweiten Kettenplatz gespeichert, aber davor erwartet und darum nie geladen)
                                            while (okb && e - q >= 4 && std::memcmp(q, "FCX", 3) == 0) {
                                                const char tag = char(q[3]);
                                                if (tag == 'A' || tag == 'C') {  // ab 1.36 Schmuckplatz, ab 1.44 zweiter Kettenplatz
                                                    q += 4;
                                                    Stack jw;
                                                    if (!getStack(q, e, jw)) break;
                                                    if (jw.empty() || isAccessory(jw)) (tag == 'A' ? loaded.acc[0] : loaded.acc[1]) = jw;
                                                } else if (tag == 'G') {  // ab 1.61: dritter Kettenplatz
                                                    q += 4;
                                                    Stack jw;
                                                    if (!getStack(q, e, jw)) break;
                                                    if (jw.empty() || isAccessory(jw)) loaded.acc[2] = jw;
                                                } else if (tag == 'H') {  // ab 1.61: Heißluftballons
                                                    q += 4;
                                                    if (!deserializeBalloons(q, e, loadedBalloons, loadedRide)) break;
                                                } else if (tag == 'I') {  // ab 1.62: letzter Tod
                                                    q += 4;
                                                    uint32_t u[3];
                                                    if (!getU32(q, e, u[0]) || !getU32(q, e, u[1]) || !getU32(q, e, u[2])) break;
                                                    lastDeath = {int(u[0]), int(u[1]), int(u[2])};
                                                } else if (tag == 'B') {  // ab 1.38: Recycler
                                                    q += 4;
                                                    RecyclerMap lr;
                                                    if (!deserializeRecyclers(q, e, lr)) break;
                                                    loadedR = lr;
                                                } else if (tag == 'D') {  // ab 1.52: Truhenplätze 25-32
                                                    q += 4;
                                                    if (!deserializeChestsExtra(q, e, loadedC)) break;
                                                } else if (tag == 'E') {  // ab 1.54: Phantomtruhe
                                                    q += 4;
                                                    Chest ph;
                                                    bool okp = true;
                                                    for (auto& st : ph.slots) okp = okp && getStack(q, e, st);
                                                    if (!okp) break;
                                                    loadedPh = ph;
                                                } else if (tag == 'F') {  // ab 1.56: Karte
                                                    q += 4;
                                                    if (!worldMap.deserialize(q, e)) break;
                                                } else if (tag == 'J') {  // ab 1.67: vierter Kettenplatz
                                                    q += 4;
                                                    Stack jw;
                                                    if (!getStack(q, e, jw)) break;
                                                    if (jw.empty() || isAccessory(jw)) loaded.acc[3] = jw;
                                                } else if ((tag >= 'K' && tag <= 'Z') || (tag >= 'a' && tag <= 'z')) {  // ab 1.67: weitere Zusatzblöcke (Mana, Leuchtstäbe, Wegpunkte); ab 1.95 auch Kleinbuchstaben
                                                    q += 4;
                                                    if (!loadExtraBlock(tag, q, e)) break;
                                                } else break;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }  // fehlerhaft: Reihe bleibt leer
        }
    }
    for (int i = 0; i < 4; ++i) loaded.armor[i] = larmor[i];
    if (!loadedScaled) {  // ab 1.69: Spielstand aus 1.68 oder älter -> Leben, Tierleben und Mana zehnfach
        lhp *= HP_SCALE;
        for (Mob& m : lmobs) m.hp *= HP_SCALE;
        mana = std::min(MANA_MAX, mana * HP_SCALE);
    }
    hp = std::min(MAX_HP, std::max(0.f, lhp));
    burnT = std::min(8.f, std::max(0.f, lburn));
    spawnKnown = (lflags & 1) != 0;
    dead = (lflags & 2) != 0 || hp <= 0.05f * HP_SCALE;
    if (dead) hp = 0.f;
    spawnX = lsx; spawnY = lsy; spawnZ = lsz;

    inv = loaded;
    for (int k = 4; k < Inventory::ACC_SLOTS; ++k) { inv.acc[k] = loadedAcc[k]; loadedAcc[k] = Stack(); }
    for (int i = 0; i < INV_SLOTS; ++i) { inv.fav[i] = loadedFav[i] && !inv.slots[i].empty(); loadedFav[i] = false; }  // ab 1.95  // ab 1.95 (4, 5 vorher Spinnen- und Schwefelkette)
    (void)lgod;
    respawnCores = lcores;
    graves = lgraves;
    mobs = lmobs;
    if (!loadedSdVer) {  // ab 1.85: Spielstand bis 1.84: was schon erkundet war, bleibt so, wie es mit 1.84 erzeugt wurde
        auto old = [&](int64_t k) { world.forceSdVer(int(k >> 32), int(int32_t(uint32_t(uint64_t(k) & 0xFFFFFFFFu))), sulfur::SD_VER_OLDEST); };
        world.markSavedSdOld();
        for (const auto& kv : worldMap.tiles) old(kv.first);  // erkundete Chunks (Karte)
        for (int64_t k : lspawned) old(k);                     // schon bevölkerte Chunks
        // nur das Schwefelloch selbst bekommt die neue, frei stehende Form, wenn dort nichts verändert wurde
        for (int cx = World::floorDiv(sulfur::SD_PORTAL_X - 9, CX); cx <= World::floorDiv(sulfur::SD_PORTAL_X + 9, CX); ++cx)
            for (int cz = World::floorDiv(sulfur::SD_PORTAL_Z - 9, CZ); cz <= World::floorDiv(sulfur::SD_PORTAL_Z + 9, CZ); ++cz) {
                const Chunk* c = world.find(cx, cz);
                if ((!c || !c->edited) && !world.isParked(cx, cz)) world.forceSdVer(cx, cz, sulfur::SD_VER_LATEST);
            }
    }
    spawnedChunks = lspawned;  // die Einstellungen der Welt stehen in worldN.cfg (startSlot); das Flag-Byte bleibt für ältere Versionen
    worldTime = loadedTime;
    saplings = loadedSap;
    furnaces = loadedF;
    chests = loadedC;
    phantomChest = loadedPh;
    balloons = loadedBalloons;
    riding = (loadedRide >= 0 && loadedRide < int(balloons.size())) ? loadedRide : -1;
    if (loadedRaftRide >= 0 && loadedRaftRide < int(loadedRafts.size())) riding = int(balloons.size()) + loadedRaftRide;  // ab 1.74
    balloons.insert(balloons.end(), loadedRafts.begin(), loadedRafts.end());
    loadedRafts.clear(); loadedRaftRide = -1;
    recyclers = loadedR;
    ashSkyInit = false; butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear(); corpses.clear();
    pos = {x, y, z};
    yaw = yw;
    pitch = std::max(-1.5f, std::min(1.5f, pt));
    selected = sel < SLOTS ? sel : 0;
    vy = 0;
    fallPeak = pos.y;
    if (riding >= 0) { const Balloon& b = balloons[size_t(riding)]; pos = b.isRaft() ? raftDeckPos(b) : V3{b.x, b.y + BAL_FLOOR, b.z}; fallPeak = pos.y; }  // ab 1.61: wieder im Korb (ab 1.74 auf dem Floß)
    splitWorldsAfterLoad();
    return true;
}

// ----- Heißluftballons speichern (ab 1.61) -----
void Game::serializeBalloons(std::vector<uint8_t>& buf) const {  // ab 1.74 nur die Ballons (Flöße im Zusatzblock 'R')
    uint32_t n = 0; int ride = -1;
    for (size_t i = 0; i < balloons.size(); ++i) if (!balloons[i].isRaft()) { if (int(i) == riding) ride = int(n); ++n; }
    putU32(buf, n);
    for (const Balloon& b : balloons) if (!b.isRaft()) { putF32(buf, b.x); putF32(buf, b.y); putF32(buf, b.z); }
    putU32(buf, uint32_t(ride + 1));
}

// ab 1.74 Flöße: Anzahl, je Floß Lage, Ausrichtung und Holzart, dann das Floß, auf dem man steht (+1, 0 = keins)
void Game::serializeRafts(std::vector<uint8_t>& d) const {
    uint32_t n = 0; int ride = -1;
    for (size_t i = 0; i < balloons.size(); ++i) if (balloons[i].isRaft()) { if (int(i) == riding) ride = int(n); ++n; }
    putU32(d, n);
    for (const Balloon& b : balloons)
        if (b.isRaft()) { putF32(d, b.x); putF32(d, b.y); putF32(d, b.z); putF32(d, b.yaw); d.push_back(b.wood); }
    putU32(d, uint32_t(ride + 1));
}

void Game::serializeCave175(std::vector<uint8_t>& d) const {
    putStack(d, inv.acc[4]);  // bis 1.94 der Platz der Spinnenkette
    putF32(d, nightVisionT);
    putU32(d, uint32_t(queensDone.size()));
    for (int64_t k : queensDone) { putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); putU32(d, uint32_t(uint64_t(k) >> 32)); }
    putF32(d, soupT);  // ab 1.78
    putStack(d, inv.acc[5]);  // ab 1.89 Schwefelkette, ab 1.95 Accessoire-Platz 5 (ältere Stände enden vorher)
}

void Game::deserializeCave175(const uint8_t* p, const uint8_t* e) {
    Stack s;
    if (!getStack(p, e, s)) return;
    if (s.empty() || isAccessory(s)) loadedAcc[4] = s;
    float nv;
    if (getF32(p, e, nv) && std::isfinite(nv)) nightVisionT = std::max(0.f, std::min(NIGHT_VISION_S, nv));
    uint32_t n;
    if (!getU32(p, e, n) || n > 100000u) return;
    for (uint32_t i = 0; i < n; ++i) { uint32_t lo, hi; if (!getU32(p, e, lo) || !getU32(p, e, hi)) return; queensDone.insert(int64_t(uint64_t(lo) | (uint64_t(hi) << 32))); }
    float st;
    if (getF32(p, e, st) && std::isfinite(st)) soupT = std::max(0.f, std::min(SOUP_TIME, st));  // ab 1.78
    else return;
    Stack sj;
    if (getStack(p, e, sj) && (sj.empty() || isAccessory(sj))) loadedAcc[5] = sj;  // ab 1.89
}

bool Game::deserializeRafts(const uint8_t*& p, const uint8_t* e) {
    uint32_t n = 0, r = 0;
    if (!getU32(p, e, n) || n > 10000) return false;
    std::vector<Balloon> v;
    for (uint32_t k = 0; k < n; ++k) {
        Balloon b; b.kind = 1;
        if (!getF32(p, e, b.x) || !getF32(p, e, b.y) || !getF32(p, e, b.z) || !getF32(p, e, b.yaw) || p >= e) return false;
        b.wood = uint8_t(std::min(WOOD_TYPES - 1, int(*p++)));  // ab 1.90 bis Rostholz
        if (std::isfinite(b.x) && std::isfinite(b.y) && std::isfinite(b.z) && std::isfinite(b.yaw)) v.push_back(b);
    }
    if (!getU32(p, e, r)) return false;
    loadedRafts = v;
    loadedRaftRide = int(r) - 1;
    return true;
}

bool Game::deserializeBalloons(const uint8_t*& q, const uint8_t* e, std::vector<Balloon>& out, int& ride) {
    uint32_t n = 0, r = 0;
    if (!getU32(q, e, n) || n > 10000) return false;
    std::vector<Balloon> v;
    for (uint32_t k = 0; k < n; ++k) {
        Balloon b;
        if (!getF32(q, e, b.x) || !getF32(q, e, b.y) || !getF32(q, e, b.z)) return false;
        if (std::isfinite(b.x) && std::isfinite(b.y) && std::isfinite(b.z)) v.push_back(b);
    }
    if (!getU32(q, e, r)) return false;
    out = v;
    ride = int(r) - 1;
    return true;
}

// ----- Weltplätze: bis zu 3 Welten, jede mit eigenem, zufällig erzeugtem Seed -----
void Game::migrateOldSave() {  // Spielstand der früheren Ein-Welt-Version wird zu Welt 1
    std::string old = dataDir() + "/world.sav";
    FILE* f = fopen(slotPath(0).c_str(), "rb");
    if (f) { fclose(f); return; }
    rename(old.c_str(), slotPath(0).c_str());
}

void Game::refreshSlots() {  // liest nur den Kopf jeder Datei (Kennung + Seed)
    saver.wait();
    for (int i = 0; i < NUM_WORLDS; ++i) {
        slotInfo[i] = SlotInfo();
        { const WorldCfg wc = readWorldCfg(i); slotInfo[i].name = wc.name; slotInfo[i].lastPlayed = wc.lastPlayed; slotInfo[i].playSec = wc.playSec; }  // ab 1.68 (ab 2.09 mit Zeiten)
        loadThumb(i);  // ab 1.70
        FILE* f = fopen(slotPath(i).c_str(), "rb");
        if (!f) continue;
        uint8_t h[8];
        size_t n = fread(h, 1, sizeof h, f);
        fclose(f);
        if (n < sizeof h || std::memcmp(h, "VXL6", 4) != 0) continue;
        const uint8_t* q = h + 4;
        uint32_t seed = 0;
        if (!getU32(q, h + sizeof h, seed)) continue;
        slotInfo[i].exists = true;
        slotInfo[i].seed = seed;
        if (slotInfo[i].lastPlayed <= 0) {  // ab 2.09 ältere Welten: Zeit der letzten Speicherung
            struct stat st{};
            if (stat(slotPath(i).c_str(), &st) == 0) slotInfo[i].lastPlayed = (long long)st.st_mtime;
        }
    }
}

void Game::loadThumb(int slot) {
    thumbPix[slot].clear(); thumbDirty[slot] = true;
    FILE* f = fopen(thumbPath(slot).c_str(), "rb");
    if (!f) return;
    uint8_t h[4] = {0, 0, 0, 0};
    std::vector<uint8_t> px(size_t(THUMB) * THUMB * 3);
    if (fread(h, 1, 4, f) == 4 && std::memcmp(h, "TH96", 4) == 0 && fread(px.data(), 1, px.size(), f) == px.size()) thumbPix[slot].swap(px);
    fclose(f);
}

void Game::saveThumb() {
    if (!thumbUnsaved || curSlot < 0 || curSlot >= NUM_WORLDS || thumbPix[curSlot].empty()) return;
    if (FILE* f = fopen(thumbPath(curSlot).c_str(), "wb")) {
        fwrite("TH96", 1, 4, f);
        fwrite(thumbPix[curSlot].data(), 1, thumbPix[curSlot].size(), f);
        fclose(f);
        thumbUnsaved = false;
    }
}

// ab 2.09 Welt in den ersten freien Platz kopieren (Spielstand, Einstellungen, Vorschaubild); Name + " KOPIE"
bool Game::copyWorld(int from) {
    const int to = freeWorldSlot();
    if (to < 0) { mpNote(lang::tr("KEIN FREIER WELTPLATZ - ERST EINE WELT LOESCHEN")); return false; }
    saver.wait();
    std::vector<uint8_t> d;
    if (!readFileAll(slotPath(from), d) || !writeFileAll(slotPath(to), d)) { std::remove(slotPath(to).c_str()); mpNote(lang::tr("KOPIEREN FEHLGESCHLAGEN")); return false; }
    if (readFileAll(thumbPath(from), d)) writeFileAll(thumbPath(to), d); else std::remove(thumbPath(to).c_str());
    WorldCfg c = readWorldCfg(from);
    std::string nm = worldName(from);
    const std::string suf = lang::tr(" KOPIE");
    if (nm.size() + suf.size() > size_t(WORLD_NAME_MAX)) nm.resize(size_t(WORLD_NAME_MAX) - std::min(suf.size(), size_t(WORLD_NAME_MAX)));
    while (!nm.empty() && nm.back() == ' ') nm.pop_back();
    c.name = nm + suf;
    writeWorldCfg(to, c);
    thumbPix[to].clear();
    refreshSlots();
    char b[96];
    std::snprintf(b, sizeof b, lang::tr("WELT KOPIERT IN PLATZ %d"), to + 1);
    mpNote(b);
    return true;
}

void Game::renameWorld(int slot, const std::string& name) {  // ab 2.09 (leer = "WELT n")
    WorldCfg c = readWorldCfg(slot);
    c.name = name;
    if (c.name.size() > size_t(WORLD_NAME_MAX)) c.name.resize(size_t(WORLD_NAME_MAX));
    writeWorldCfg(slot, c);
    refreshSlots();
}

// ----- ab 2.06 Welt exportieren und importieren -----
// Eine Welt ist ihr Spielstand (.sav), ihre Einstellungen (.cfg) und ihr Vorschaubild (.thumb). Für den Export kommen die drei
// Dateien hintereinander in eine Datei: "DVHW", Formatnummer 1, Spielversion, dann je Teil Länge (4 Bytes) und Inhalt. Die
// Dateiauswahl macht Android (WorldFileActivity.java); hier wird nur gepackt, entpackt und auf das Ergebnis gewartet.
bool Game::readFileAll(const std::string& path, std::vector<uint8_t>& out) {
    out.clear();
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    uint8_t buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) out.insert(out.end(), buf, buf + n);
    fclose(f);
    return true;
}

bool Game::writeFileAll(const std::string& path, const std::vector<uint8_t>& d) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = d.empty() || fwrite(d.data(), 1, d.size(), f) == d.size();
    return fclose(f) == 0 && ok;
}

bool Game::packWorld(int slot, std::vector<uint8_t>& out) {
    saver.wait();
    std::vector<uint8_t> part[3];
    if (!readFileAll(slotPath(slot), part[0]) || part[0].size() < 8 || std::memcmp(part[0].data(), "VXL6", 4) != 0) return false;
    readFileAll(cfgPath(slot), part[1]);
    readFileAll(thumbPath(slot), part[2]);
    out.assign({'D', 'V', 'H', 'W'});
    putU32(out, 1u);
    const std::string ver = DELVEHOLLOW_VERSION;
    putU32(out, uint32_t(ver.size())); out.insert(out.end(), ver.begin(), ver.end());
    for (const auto& p : part) { putU32(out, uint32_t(p.size())); out.insert(out.end(), p.begin(), p.end()); }
    return true;
}

bool Game::unpackWorld(const std::vector<uint8_t>& in, int slot) {
    if (in.size() < 12 || std::memcmp(in.data(), "DVHW", 4) != 0) return false;
    const uint8_t* q = in.data() + 4;
    const uint8_t* e = in.data() + in.size();
    uint32_t fmt = 0, vlen = 0;
    if (!getU32(q, e, fmt) || fmt != 1u || !getU32(q, e, vlen) || vlen > 32u || uint32_t(e - q) < vlen) return false;
    q += vlen;
    std::vector<uint8_t> part[3];
    for (auto& p : part) {
        uint32_t n = 0;
        if (!getU32(q, e, n) || uint32_t(e - q) < n) return false;
        p.assign(q, q + n); q += n;
    }
    if (part[0].size() < 8 || std::memcmp(part[0].data(), "VXL6", 4) != 0) return false;
    saver.wait();
    if (!writeFileAll(slotPath(slot), part[0])) return false;
    if (part[1].empty()) std::remove(cfgPath(slot).c_str()); else writeFileAll(cfgPath(slot), part[1]);
    if (part[2].empty()) std::remove(thumbPath(slot).c_str()); else writeFileAll(thumbPath(slot), part[2]);
    return true;
}

// Dateiauswahl von Android öffnen (false: geht nicht, z. B. ohne Java-Teil)
bool Game::worldXferStart(const char* modeName, const std::string& path, const std::string& name) {
#if defined(DVH_UWP)
    // ab 2.17 Xbox: keine Dateiauswahl. Export legt <Name>.dvw in den Datenordner der App, Import nimmt die neueste .dvw-Datei
    // von dort. Hin und her kopiert wird über das Device Portal (Dateiexplorer, LocalAppData/.../LocalState).
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path dir = fs::u8path(dataDir());
    if (std::strcmp(modeName, "export") == 0) {
        fs::copy_file(fs::u8path(path), dir / fs::u8path(name), fs::copy_options::overwrite_existing, ec);
        return !ec && writeFileAll(path + ".status", std::vector<uint8_t>{'o', 'k'});
    }
    fs::path best;
    fs::file_time_type bestT{};
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        if (!e.is_regular_file() || e.path().extension() != ".dvw") continue;
        const std::string fn = e.path().filename().u8string();
        if (fn == "export.dvw" || fn == "import.dvw") continue;
        const auto t = e.last_write_time();
        if (best.empty() || t > bestT) { best = e.path(); bestT = t; }
    }
    if (best.empty()) return writeFileAll(path + ".status", std::vector<uint8_t>{'n', 'o', 'f', 'i', 'l', 'e'});
    fs::copy_file(best, fs::u8path(path), fs::copy_options::overwrite_existing, ec);
    return !ec && writeFileAll(path + ".status", std::vector<uint8_t>{'o', 'k'});
#endif
#if defined(DVH_MAC)
    // ab 2.27 Mac: die Dialoge von macOS (Sichern unter ... / Öffnen ...); das Ergebnis steht danach in <path>.status
    return dvhMacWorldFile(std::strcmp(modeName, "export") == 0, path.c_str(), name.c_str());
#endif
    if (!app || !app->activity) return false;
    JNIEnv* env = nullptr;
    JavaVM* vm = app->activity->vm;
    if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return false;
    auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
    jobject act = app->activity->clazz;
    jclass ac = env->GetObjectClass(act);
    jmethodID gcl = ac ? env->GetMethodID(ac, "getClassLoader", "()Ljava/lang/ClassLoader;") : nullptr;
    jobject cl = (!bad() && gcl) ? env->CallObjectMethod(act, gcl) : nullptr;
    jclass clc = (!bad() && cl) ? env->FindClass("java/lang/ClassLoader") : nullptr;
    jmethodID lc = (!bad() && clc) ? env->GetMethodID(clc, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : nullptr;
    jstring cn = (!bad() && lc) ? env->NewStringUTF("com.example.delvehollow.WorldFileActivity") : nullptr;
    jobject cls = (!bad() && cn) ? env->CallObjectMethod(cl, lc, cn) : nullptr;
    jclass ic = (!bad() && cls) ? env->FindClass("android/content/Intent") : nullptr;
    jmethodID ictor = (!bad() && ic) ? env->GetMethodID(ic, "<init>", "(Landroid/content/Context;Ljava/lang/Class;)V") : nullptr;
    jobject intent = (!bad() && ictor) ? env->NewObject(ic, ictor, act, cls) : nullptr;
    jmethodID put = (!bad() && intent) ? env->GetMethodID(ic, "putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;") : nullptr;
    if (bad() || !put) return false;
    const char* kv[3][2] = {{"mode", modeName}, {"path", path.c_str()}, {"name", name.c_str()}};
    for (auto& e : kv) { env->CallObjectMethod(intent, put, env->NewStringUTF(e[0]), env->NewStringUTF(e[1])); if (bad()) return false; }
    jmethodID st = env->GetMethodID(ac, "startActivity", "(Landroid/content/Intent;)V");
    if (bad() || !st) return false;
    env->CallVoidMethod(act, st, intent);
    return !bad();
}

void Game::exportWorld(int slot) {
    if (xferMode) return;
    std::vector<uint8_t> blob;
    if (!packWorld(slot, blob)) { mpNote(lang::tr("EXPORT FEHLGESCHLAGEN")); return; }
    xferMode = 1;
    const std::string path = xferPath();
    std::remove((path + ".status").c_str());
    if (!writeFileAll(path, blob)) { xferMode = 0; mpNote(lang::tr("EXPORT FEHLGESCHLAGEN")); return; }
    std::string nm;
    for (char c : worldName(slot)) nm += (std::isalnum(uint8_t(c)) || c == '-') ? c : '_';
    if (nm.empty()) nm = "welt";
    if (!worldXferStart("export", path, nm + ".dvw")) { xferMode = 0; std::remove(path.c_str()); mpNote(lang::tr("EXPORT FEHLGESCHLAGEN")); }
}

void Game::importWorld() {
    if (xferMode) return;
    if (freeWorldSlot() < 0) { mpNote(lang::tr("KEIN FREIER WELTPLATZ - ERST EINE WELT LOESCHEN")); sfx.playFx(FX_CLICK, 0.3f); return; }
    xferMode = 2;
    const std::string path = xferPath();
    std::remove(path.c_str()); std::remove((path + ".status").c_str());
    if (!worldXferStart("import", path, "")) { xferMode = 0; mpNote(lang::tr("IMPORT FEHLGESCHLAGEN")); }
}

// jedes Bild im Menü: ist die Dateiauswahl fertig?
void Game::pollWorldXfer() {
    if (!xferMode) return;
    const std::string path = xferPath();
    std::vector<uint8_t> st;
    if (!readFileAll(path + ".status", st)) return;
    const std::string res(st.begin(), st.end());
    std::remove((path + ".status").c_str());
    const int m = xferMode;
    xferMode = 0;
    if (m == 1) {
        std::remove(path.c_str());
        if (res == "ok") mpNote(lang::tr("WELT EXPORTIERT"));
        else if (res != "cancel") mpNote(lang::tr("EXPORT FEHLGESCHLAGEN"));
        return;
    }
    if (res == "nofile") { mpNote(lang::tr("KEINE WELTDATEI IM APP-ORDNER")); return; }  // ab 2.17 Xbox
    std::vector<uint8_t> blob;
    const bool got = res == "ok" && readFileAll(path, blob);
    std::remove(path.c_str());
    if (res == "cancel") return;
    refreshSlots();
    const int slot = freeWorldSlot();
    if (!got || slot < 0) { mpNote(lang::tr(slot < 0 ? "KEIN FREIER WELTPLATZ - ERST EINE WELT LOESCHEN" : "IMPORT FEHLGESCHLAGEN")); return; }
    if (!unpackWorld(blob, slot)) { mpNote(lang::tr("DIE DATEI IST KEINE DELVEHOLLOW-WELT")); return; }
    thumbPix[slot].clear();
    refreshSlots();
    char b[96];
    std::snprintf(b, sizeof b, lang::tr("WELT IMPORTIERT IN PLATZ %d"), slot + 1);
    mpNote(b);
    sfx.playFx(FX_POP, 0.6f);
}

void Game::deleteWorld(int i) {
    saver.wait();
    std::remove(slotPath(i).c_str());
    std::remove(cfgPath(i).c_str());
    std::remove(thumbPath(i).c_str());  // ab 1.70
    thumbPix[i].clear();
    armedSlot = -1;
    if (curSlot == i) { curSlot = -1; worldInit = false; }
    refreshSlots();
}
