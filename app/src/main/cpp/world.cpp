// Welt: Chunks laden und nachladen, Blöcke abbauen und setzen, Pflanzen, Wetter, Schwefelbruch. Erzeugt wird das Gelände
// in core/WorldGen.h.
// Was es gibt, steht in world.h.
#include "game.h"

void Game::rebuildOffsets() {  // Chunk-Reihenfolge fürs Laden: nah -> fern, innerhalb eines Kreises mit Radius viewR
    offsets.clear();
    const int fr = fullR();
    for (int dx = -fr; dx <= fr; ++dx)
        for (int dz = -fr; dz <= fr; ++dz)
            if (dx * dx + dz * dz <= fr * fr + fr) offsets.push_back({dx, dz});
    std::sort(offsets.begin(), offsets.end(), [](auto& a, auto& b) {
        return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second;
    });
}

bool Game::remeshSettled(int64_t k, const Chunk& c) {
    const double t = now();
    auto it = remeshWait.find(k);
    if (it == remeshWait.end()) { remeshWait[k] = RemeshWait{c.uid, c.modSeq, t, t}; return false; }
    RemeshWait& w = it->second;
    if (w.uid != c.uid) { w = RemeshWait{c.uid, c.modSeq, t, t}; return false; }
    if (w.seq != c.modSeq) { w.seq = c.modSeq; w.last = t; }
    return t - w.last >= 0.1 || t - w.first >= 0.3;
}

void Game::updateLoadOrder() {
    const float dyaw = std::remainder(yaw - loadOrderYaw, 6.2831853f);  // (Schleifen hingen bei großen Werten)
    if (loadOrder.size() == offsets.size() && std::fabs(dyaw) < 0.26f) return;
    loadOrderYaw = yaw;
    const float fx = std::sin(yaw), fz = -std::cos(yaw);
    auto score = [&](const std::pair<int, int>& o) {
        const float d = std::sqrt(float(o.first * o.first + o.second * o.second));
        if (d <= 2.01f) return d * 0.5f;  // (immer vor allen anderen: deren Wert ist mindestens 2,24 x 0,55)
        const float c = (o.first * fx + o.second * fz) / d;
        return d * (c > 0.55f ? 0.55f : (c > -0.2f ? 0.80f : 1.15f));
    };
    loadOrder = offsets;
    std::stable_sort(loadOrder.begin(), loadOrder.end(), [&](const auto& a, const auto& b) { return score(a) < score(b); });
}

// ab 1.85: nach dem Laden die beiden Welten einrichten. Ältere Spielstände hatten nur eine Welt, in der die Schwefeltiefe weit
// im Osten lag: deren Chunks wandern in die Schwefeltiefe. Tiere, Gegenstände und Ballons kommen nach ihrer Lage in ihre Welt.
void Game::splitWorldsAfterLoad() {
    bool actSulfur;
    if (loadedWorldX) {
        actSulfur = loadedActiveSulfur;
        if (!actSulfur) otherWorld.takeSdVerFrom(world);  // Block 'V' wurde in world gelesen, gehört aber zur Schwefeltiefe
    } else {
        world.moveChunksTo(otherWorld, [](int cx) { return sulfur::inZoneChunk(cx) || sulfur::borderChunk(cx) || cx * 16 >= sulfur::SD_X1; });
        otherWorld.takeSdVerFrom(world);
        actSulfur = sulfur::inZoneX(int(std::floor(pos.x)));
        if (actSulfur) std::swap(world, otherWorld);
    }
    world.setWorldMode(actSulfur ? wgen::Gen::WM_SULFUR : wgen::Gen::WM_OVERWORLD);
    otherWorld.setWorldMode(actSulfur ? wgen::Gen::WM_OVERWORLD : wgen::Gen::WM_SULFUR);
    otherWorld.setTerrain(world.terrain());
    otherMobs.clear(); otherDrops.clear(); otherBalloons.clear();
    auto inAct = [&](float x) { return sulfur::inZoneX(int(std::floor(x))) == actSulfur; };
    for (size_t i = 0; i < mobs.size();) { if (!inAct(mobs[i].x)) { otherMobs.push_back(mobs[i]); mobs.erase(mobs.begin() + long(i)); } else ++i; }
    std::vector<Balloon> keep;
    int newRide = -1;
    for (size_t i = 0; i < balloons.size(); ++i) {
        if (inAct(balloons[i].x)) { if (int(i) == riding) newRide = int(keep.size()); keep.push_back(balloons[i]); }
        else otherBalloons.push_back(balloons[i]);
    }
    balloons = keep; riding = newRide;
}

// ab 1.85: in die andere Welt wechseln (Portal, Wiederbeleben). Danach zeigt der Ladebildschirm den Aufbau der Umgebung.
bool Game::switchWorld(bool toSulfur) {
    if (world.worldMode() == wgen::Gen::WM_AUTO || world.isSulfurWorld() == toSulfur) return false;  // (Prüfungen mit einer Welt)
    clearGpu();
    mapPending.clear(); snapCache.clear(); chunkAct.clear();
    ++genEpoch;  // laufende Aufträge der alten Welt verwerfen
    lodClear();  // ab 2.35 gleich auch, was für die ferne Landschaft schon erzeugt ist. Bis 2.34 geschah das erst am Ende des ersten
                 // stream(): dessen erste Aufträge konnten noch Chunks der vorigen Welt enthalten (gerade Kanten mitten im Gelände)
    workers.gen.clear(); workers.gen2.clear(); workers.mesh.clear(); workers.mesh2.clear(); workers.edit.clear(); pendingEdit.clear(); heldEdits.clear();
    pendingGen.clear(); pendingMesh.clear();
    std::swap(world, otherWorld);
    otherWorld.unloadFar(1 << 28, 1 << 28, 0);  // von der verlassenen Welt bleiben nur die veränderten Chunks
    for (size_t i = 0; i < mobs.size();) { if (mobs[i].type == MOB_QUEEN || mobs[i].type == MOB_WARDEN) { mobs[i] = mobs.back(); mobs.pop_back(); } else ++i; }
    std::swap(mobs, otherMobs); std::swap(drops, otherDrops); std::swap(balloons, otherBalloons);
    riding = -1;
    particles.clear(); mistOrbs.clear(); corpses.clear(); dmgNums.clear(); spells.clear(); bolts.clear(); glowProj.clear();
    butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear();
    leafQ = decltype(leafQ)(); leafQueued.clear();
    ashSkyInit = false;
    loadOrderYaw = 1e9f;
    return true;
}

void Game::beginTravelLoading(int kind) {
    preload.clear(); preloadIdx = 0;
    loadExisting = true; startBiome = -1;
    loadStage = 2;
    loadMeshDone = loadMeshTotal = 0;
    loadT0 = now();
    travelLoad = kind;
    mode = Mode::LOADING;
}

// Regen (in den Regen-Biomen) macht wachsende Beete unter freiem Himmel nass; alle 2 Sekunden geprüft
void Game::updateRainSoil(float dt) {
    rainWetT -= dt;
    if (rainWetT > 0.f) return;
    rainWetT = 2.f;
    if (wx.level[weather::RAIN] < 0.5f) return;
    for (const Sapling& sp : saplings) {
        if (!growth::chunkLoaded(world, sp.x, sp.z) || world.get(sp.x, sp.y, sp.z) != VEG_B) continue;
        if (weather::kindForBiome(int(world.biomeAt(sp.x, sp.z))) != weather::RAIN) continue;
        if (world.surfaceHeight(sp.x, sp.z) > sp.y) continue;  // überdacht
        if (soilOpen(sp.x, sp.y - 1, sp.z) && !soilWet(sp.x, sp.y - 1, sp.z)) { world.set(sp.x, sp.y - 1, sp.z, DIRT, DIRT_WET); needsSave = true; }
    }
}

uint32_t Game::randomSeed() const {  // zufällig, und anders als die Seeds der vorhandenen Welten
    std::random_device rd;
    std::mt19937_64 g((uint64_t(rd()) << 32) ^ uint64_t(rd()) ^ uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()));
    for (int tries = 0; tries < 200; ++tries) {
        uint32_t sd = uint32_t(g() >> 11);
        if (sd < 1000u) continue;
        bool clash = false;
        for (const SlotInfo& si : slotInfo)
            if (si.exists && si.seed == sd) clash = true;
        if (!clash) return sd;
    }
    return 123456789u;
}

void Game::requestStart(int slot) {
    pendingStartSlot = slot; pendingStartFrames = 2;
    curSlot = slot; travelLoad = 0;
    loadExisting = slotInfo[slot].exists;
    loadStage = -2; startBiome = -1; loadMeshDone = loadMeshTotal = 0;
    mode = Mode::LOADING;
}

uint32_t Game::loadingSeed() const {  // Seed für den Ladebildschirm, auch bevor die Welt angelegt ist
    if (loadStage != -2) return world.seed();
    if (pendingStartSlot >= 0 && slotInfo[pendingStartSlot].exists) return slotInfo[pendingStartSlot].seed;
    return pendingNew && pendingSeedSet ? pendingSeed : 0u;
}

void Game::startSlot(int slot) {
    refreshSlots();
    const WorldCfg wc = mpJoinBlob ? mpJoinCfg : readWorldCfg(slot);
    godCraft = wc.craft; godImmortal = wc.immortal; keepInv = wc.keep; peaceful = wc.peaceful;
    noclip = wc.noclip; xray = wc.xray; g_xray = xray;  // ab 1.70 (vor dem ersten Mesh)
    dayMode = wc.dayMode;  // ab 1.71
    weatherMode = wc.weather;  // ab 1.72
    wx.init(uint32_t(now() * 1000.0) ^ 0x5bd1e995u);
    wxH = weather::Heights();
    const bool existing = mpJoinBlob ? true : slotInfo[slot].exists;
    const bool fromCreate = pendingNew && !existing;  // ab 1.47: Seed und Start-Biom vom Erstellen-Bildschirm
    pendingNew = false;
    const uint32_t seed = mpJoinBlob ? mpJoinSeed : existing ? slotInfo[slot].seed : (fromCreate && pendingSeedSet ? pendingSeed : randomSeed());
    clearGpu();
    world.reset(seed);
    world.setWorldMode(wgen::Gen::WM_OVERWORLD);  // ab 1.85 zwei Welten: Oberwelt und Schwefeltiefe
    otherWorld.reset(seed);
    otherWorld.setWorldMode(wgen::Gen::WM_SULFUR);
    otherMobs.clear(); otherDrops.clear(); otherBalloons.clear(); travelLoad = 0; wardensDone.clear(); wardenHpLeft.clear(); rewardMsgUntil = -1.0;
    // ab 1.63: Berge nur in Welten, die mit 1.63 oder neuer angelegt wurden (in älteren Welten würden unveränderte Chunks
    // sonst anders neu entstehen und an bebauten Stellen Kanten bilden)
    world.setTerrain(existing ? std::max(0, wc.terrain) : wgen::Gen::TERRAIN_LATEST);
    otherWorld.setTerrain(world.terrain());
    if (!existing && wc.terrain != wgen::Gen::TERRAIN_LATEST) { WorldCfg c2 = wc; c2.terrain = wgen::Gen::TERRAIN_LATEST; writeWorldCfg(slot, c2); }
    mapPending.clear();
    snapCache.clear();
    chunkAct.clear();
    worldMap.clear();  // ab 1.56: Karte der neuen Welt (wird beim Laden aus dem Spielstand gefüllt)
    mapOpen = false;
    ++genEpoch;  // laufende Aufträge der alten Welt verwerfen
    lodClear();  // ab 2.35 gleich auch, was für die ferne Landschaft schon erzeugt ist. Bis 2.34 geschah das erst am Ende des ersten
                 // stream(): dessen erste Aufträge konnten noch Chunks der vorigen Welt enthalten (gerade Kanten mitten im Gelände)
    workers.gen.clear(); workers.gen2.clear(); workers.mesh.clear(); workers.mesh2.clear(); workers.edit.clear(); pendingEdit.clear(); heldEdits.clear();
    pendingGen.clear(); pendingMesh.clear();
    inv = Inventory();
    furnaces.clear();
    polymers.clear();  // ab 1.73
    crushers.clear();  // ab 1.76
    chests.clear();
    phantomChest = Chest();
    phantomOpen = false;
    recyclers.clear();
    ashSkyInit = false; butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear(); corpses.clear();
    particles.clear();
    drops.clear(); saplings.clear(); respawnCores.clear(); lastPortal = {0, -1, 0}; mistOrbs.clear(); portalFade = portalCd = 0.f; kbX = kbZ = 0.f; graves.clear(); lastDeath = {0, -1, 0}; waypoints.clear(); glowLife.clear(); glowProj.clear(); spells.clear(); bolts.clear(); dmgNums.clear(); mana = MANA_MAX; wandCd[0] = wandCd[1] = wandCd[2] = wandCd[3] = 0.f; wpEdit = -1; kbOpen = false; mobs.clear(); balloons.clear(); riding = -1; seated = false; balVert = 0.f; balBreak = -1; balProg = 0.f; pebbles.clear(); lastShotT = -10.0; eagleSpawnT = 0.f; jellySpawnT = 0.f; orcaSpawnT = 0.f; spawnedChunks.clear(); mobSpawnT = 0.f; leafQ = decltype(leafQ)(); leafQueued.clear(); leafScanned.clear();
    thumbNextT = 0.0; menuAfterThumb = false; thumbUnsaved = false;  // ab 1.70
    worldTime = 120.f; clockT = 0; bobPhase = bobAmp = landDip = 0.f;
    // ab 1.50: alle Zeitpunkte, die an clockT hängen, zurücksetzen (sonst blieb nach dem erneuten Öffnen einer Welt z.B. der
    // Schlag gegen Tiere gesperrt, bis die Uhr wieder die alte Zeit erreicht hatte); ab 1.68 auch der Leuchtstab-Wurf
    lastAttackT = -10.0; lastGlowT = -10.0; lastCallT = -10.0; fishCastT = -10.0; ashSkyNext = 0.0; bagHintUntil = 0.0; fishing = false; fishSlot = -1;
    auroraInit = false; hp = MAX_HP; dead = false; burnT = lavaDmgT = regenT = hurtFlash = 0.f; lastHurtT = -100.0; spawnKnown = false; air = AIR_MAX; drownT = 0.f;
    mobInvulnUntil = -100.0; favMode = false; heldFav = false;  // ab 1.95
    selected = 0; invOpen = false; inv.ext.clear(); screenMode = 0; mbValid = false; mbProg = 0.f; handOrigin = nullptr;
    releaseAll();
    curSlot = slot;
    fromPause = false;
    resetDance();  // ab 2.35
    {   // ab 2.34 Tag und Spielzeit fürs Weltmenü; in Welten von früher aus der Spielzeit geschätzt
        const WorldCfg wc = slot >= 0 ? readWorldCfg(slot) : WorldCfg();
        worldPlaySum = wc.playSec + worldPlayAcc;
        worldDay = wc.day > 0 ? wc.day : 1 + int(wc.playSec / double(daynight::DAY_LEN + daynight::NIGHT_LEN));
        dayLastT = 0.f;
    }
    worldInit = false;
    needsSave = false;
    vy = 0; yaw = 0; pitch = 0;
    armedSlot = -1;
    if (existing && (mpJoinBlob ? loadGameFrom(*mpJoinBlob) : loadGame())) {  // ab 1.48 auch hier mit Ladebalken: Umgebung erzeugen und zeichnen, dann spielen
        if (mpJoinBlob) mpAfterJoinLoad();  // ab 2.03: eigenes Inventar und eigener Ort statt dem des Gastgebers
        int pcx, pcz;
        playerChunk(pcx, pcz);
        preload.clear();
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) preload.push_back({pcx + dx, pcz + dz});
        preloadIdx = 0;
        loadExisting = true;
        startBiome = -1;
        loadStage = 1;
        loadMeshDone = loadMeshTotal = 0;
        loadT0 = now();
        mode = Mode::LOADING;
        return;
    }
    loadExisting = false;
    resetRecipeKnowledge(false);  // ab 1.93: neue Welt, Rezepte schalten sich mit den Zutaten frei
    if (existing) { world.reset(seed); world.setTerrain(std::max(0, wc.terrain)); world.setWorldMode(wgen::Gen::WM_OVERWORLD); otherWorld.reset(seed); otherWorld.setWorldMode(wgen::Gen::WM_SULFUR); }  // beschädigter Spielstand: gleiche Welt, neuer Anfang
    spawnSearch = World::SpawnSearch();
    biomeFind = World::BiomeFind();
    startBiome = fromCreate ? pendingBiome : -1;
    biomeFind.biome = startBiome >= 0 ? startBiome : World::BIOME_LAND;  // ab 1.90 ohne Vorgabe: Land suchen (nicht im Ozean starten)
    loadStage = -1;
    preload.clear();
    preloadIdx = 0;
    loadMeshDone = loadMeshTotal = 0;
    loadT0 = now();
    mode = Mode::LOADING;
}

void Game::updateLoading() {
    if (loadStage == -2) {  // ab 1.88: erst den Ladebildschirm zeigen, dann die Welt öffnen
        if (--pendingStartFrames > 0) return;
        const int sl = pendingStartSlot;
        pendingStartSlot = -1;
        if (sl >= 0) startSlot(sl); else mode = Mode::WORLDS;
        return;
    }
    const double t0 = now();
    if (loadStage == -1) {
        while (!biomeFind.done && now() - t0 < 0.02) world.findBiomeStep(biomeFind, 64);
        if (!biomeFind.done) return;
        if (biomeFind.found) {
            spawnSearch.biome = startBiome;
            spawnSearch.tx = biomeFind.x; spawnSearch.tz = biomeFind.z;
            spawnSearch.ocx = World::floorDiv(biomeFind.x, CX); spawnSearch.ocz = World::floorDiv(biomeFind.z, CZ);
        }
        loadStage = 0;
        return;
    }
    if (loadStage == 0) {
        while (!spawnSearch.done && now() - t0 < 0.02) world.findSpawnStep(spawnSearch, 1);
        if (!spawnSearch.done) return;
        if (!spawnSearch.found && spawnSearch.biome >= 0) {  // im gewählten Biom kein Land gefunden: ohne Biom-Vorgabe weitersuchen
            const World::SpawnSearch keep = spawnSearch;
            spawnSearch = World::SpawnSearch();
            spawnSearch.ocx = keep.ocx; spawnSearch.ocz = keep.ocz; spawnSearch.tx = keep.tx; spawnSearch.tz = keep.tz;
            return;
        }
        int sx = spawnSearch.sx, sy = spawnSearch.sy, sz = spawnSearch.sz;
        if (!spawnSearch.found) { sx = spawnSearch.tx + 8; sz = spawnSearch.tz + 8; sy = SEA_LEVEL + 2; }  // nur Ozean in Reichweite: über dem Wasser starten
        pos = {sx + 0.5f, float(sy), sz + 0.5f};
        spawnX = pos.x; spawnY = pos.y; spawnZ = pos.z; spawnKnown = true;
        fallPeak = pos.y;
        const int pcx = World::floorDiv(sx, CX), pcz = World::floorDiv(sz, CZ);
        for (int dx = -2; dx <= 2; ++dx)
            for (int dz = -2; dz <= 2; ++dz) preload.push_back({pcx + dx, pcz + dz});
        loadStage = 1;
    } else if (loadStage == 1) {
        while (preloadIdx < preload.size() && now() - t0 < 0.02) {
            world.chunk(preload[preloadIdx].first, preload[preloadIdx].second);
            ++preloadIdx;
        }
        if (preloadIdx < preload.size()) return;
        loadStage = 2;
    } else if (loadStage == 2) {
        // Stufe 2: das normale Nachladen arbeitet (Hintergrund-Threads), bis alle Chunks im Kreis um den Start ein Mesh haben
        stream();
        int pcx, pcz;
        playerChunk(pcx, pcz);
        // ab 2.33 ein größerer Kreis: mit RAYTRACING alle Chunks, durch die Strahlen gehen, sonst LOAD_RADIUS_FAR. Bis 2.32 begann das
        // Spiel nach LOAD_RADIUS; der Rest entstand in den ersten Sekunden nebenher, und die Bildrate brach ein.
        const int R0 = std::min(fullR(), LOAD_RADIUS), R = std::min(fullR(), rtProg && !inSulfurNow() ? rt::REACH + 2 : LOAD_RADIUS_FAR);
        if (loadMeshTotal == 0) loadCoreT = -1.0;
        int total = 0, done = 0;
        bool core = true;
        for (int dx = -R; dx <= R; ++dx)
            for (int dz = -R; dz <= R; ++dz) {
                if (dx * dx + dz * dz > R * R + R) continue;
                ++total;
                if (gpu.count(ckey(pcx + dx, pcz + dz))) ++done;
                else if (dx * dx + dz * dz <= R0 * R0 + R0) core = false;
            }
        loadMeshDone = done; loadMeshTotal = total;
        // Sicherheitsgrenzen: nach 25 s geht es trotzdem los; ist der innere Kreis fertig, wartet das Spiel höchstens LOAD_EXTRA_S länger
        if (core && loadCoreT < 0.0) loadCoreT = now();
        if (done < total && now() - loadT0 < 25.0 && (loadCoreT < 0.0 || now() - loadCoreT < LOAD_EXTRA_S)) return;
        if (loadCoreT < 0.0) loadCoreT = now();
        loadPrepTotal = loadPrepLeft = 0; loadWarm = 0;
        loadStage = 3;
    } else if (loadStage == 3) {
        // ab 2.33 Stufe 3: Blockdaten der Strahlen (RAYTRACING) und die ferne Landschaft fertigstellen
        stream();
        // (auf die ferne Landschaft nur LOAD_LOD_S: die nächsten Kacheln entstehen zuerst, der Rest liegt weit hinten im Dunst)
        int left = now() - loadCoreT < LOAD_LOD_S ? lodPending() : 0;
        if (rtProg && !inSulfurNow() && !xray) { int pcx, pcz; playerChunk(pcx, pcz); if (!rtUpdate(pcx, pcz)) left += rtLeft; }
        loadPrepLeft = left;
        loadPrepTotal = std::max(loadPrepTotal, left);
        if (left > 0 && now() - loadCoreT < LOAD_EXTRA_S && now() - loadT0 < 40.0) return;
        loadWarm = LOAD_WARM_FRAMES;
        loadStage = 4;
    } else {
        // ab 2.33 Stufe 4: einige Bilder der Welt hinter dem Ladebildschirm zeichnen (renderMenu). Dabei legen Treiber und Spiel alles
        // an, was sie beim ersten Bild brauchen; bis 2.32 geschah das beim Einstieg und hielt das Spiel sichtbar an.
        stream();
        if (loadWarm > 0) return;
        worldInit = true;
        mode = Mode::PLAY;
        lastT = now();
        if (travelLoad) { travelLoad = 0; needsSave = true; }  // ab 1.85 nach dem Weltwechsel
        if (loadExisting) {
            // ab 1.55 (neuer Weltgenerator auch für alte Welten): steht der Spieler in einem neu erzeugten Chunk im Gestein,
            // kommt er nach oben auf den nächsten freien Platz
            if (collides(pos.x, pos.y, pos.z)) {
                float y = std::floor(pos.y) + 1.f;
                while (y < float(CY - 2) && collides(pos.x, y, pos.z)) y += 1.f;
                pos.y = y; vy = 0.f; fallPeak = y;
            }
            return;  // geladene Welt: Position und Fallgeschwindigkeit bleiben, nichts zu speichern
        }
        vy = 0;
        needsSave = true;
        saveGame();  // Weltplatz sofort anlegen, damit er im Menü erscheint
    }
}

// Laub im Quader, das keinen Anschluss an einen Stamm mehr hat, verschwindet nach und nach (nach 2,4 bis 30 Sekunden)
void Game::scheduleOrphansIn(int x0, int y0, int z0, int x1, int y1, int z1) {
    std::vector<std::array<int, 3>> orphans;
    growth::findOrphanLeaves(world, x0, y0, z0, x1, y1, z1, orphans);
    for (const auto& o : orphans)
        if (leafQueued.insert(posKey(o[0], o[1], o[2])).second)
            leafQ.push({clockT + 1.2 * (2.0 + 23.0 * frand()), o[0], o[1], o[2]});  // ab 1.38 20 % langsamer
}

void Game::processLeafDecay() {
    int budget = 24;
    while (!leafQ.empty() && leafQ.top().due <= clockT && budget-- > 0) {
        const LeafTask t = leafQ.top();
        leafQ.pop();
        leafQueued.erase(posKey(t.x, t.y, t.z));
        if (!growth::chunkLoaded(world, t.x, t.z) || !isLeaves(world.get(t.x, t.y, t.z))) continue;
        if (growth::leafHasLog(world, t.x, t.y, t.z)) continue;  // inzwischen wieder angebunden
        const uint8_t lb = world.get(t.x, t.y, t.z);
        world.set(t.x, t.y, t.z, AIR);
        needsSave = true;
        const float dx = t.x + 0.5f - pos.x, dz = t.z + 0.5f - pos.z;
        if (dx * dx + dz * dz < 24.f * 24.f) spawnBreakParticles(t.x, t.y, t.z, lb, 3);  // ab 1.38 lautlos
        if (frand() < 0.05f) spawnDrop(saplingFor(lb), t.x + 0.5f, t.y + 0.5f, t.z + 0.5f);  // 5 % Setzling (bis 1.37: 25 %)
    }
}

bool Game::chunkAwake(const Chunk& c) {
    ChunkAct& a = chunkAct[ckey(c.cx, c.cz)];
    const double t = clockT;
    if (a.uid != c.uid) { a.uid = c.uid; a.seq = c.modSeq; a.t = c.edited ? t : -1e9; }  // neu geladen: bearbeitete Chunks sind erst einmal wach
    else if (a.seq != c.modSeq) { a.seq = c.modSeq; a.t = t; }
    ++awakeChecks;
    const bool awake = t - a.t < 300.0;
    if (!awake) ++awakeSkips;
    return awake;
}

void Game::updateGrass(float dt) {
    grassT += dt;
    if (grassT < 0.25f) return;
    grassT = 0.f;
    int pcx, pcz;
    playerChunk(pcx, pcz);
    const int R = 5;
    if (chunkAct.size() > 1500)  // ab 1.66: Einträge entladener Chunks vergessen
        for (auto it = chunkAct.begin(); it != chunkAct.end();) {
            const int cx = int(it->first >> 32), cz = int(int32_t(uint32_t(it->first & 0xFFFFFFFFu)));
            it = world.find(cx, cz) ? std::next(it) : chunkAct.erase(it);
        }
    auto lets = [](uint8_t b) {  // lässt Licht durch
        return b == AIR || isLeaves(b) || b == GLASS || b == DGLASS_B || isTorch(b) || isCrossPlant(b) || isLadder(b) || b == WATER || isConnBlock(b);
    };
    for (int dcx = -R; dcx <= R; ++dcx)
        for (int dcz = -R; dcz <= R; ++dcz) {
            const Chunk* c = world.find(pcx + dcx, pcz + dcz);
            if (!c || !chunkAwake(*c)) continue;  // ab 1.66: ruhende Chunks überspringen
            for (int k = 0; k < 6; ++k) {
                const int lx = int(frand() * CX) & (CX - 1), lz = int(frand() * CZ) & (CZ - 1);
                int y = CY - 1;
                while (y > 0 && lets(c->get(lx, y, lz))) --y;
                const uint8_t b = c->get(lx, y, lz);
                const int wx = c->cx * CX + lx, wz = c->cz * CZ + lz;
                if (b == WATER) continue;
                if (!isGrassB(b) && b != SNOW && y > 0 && !isShaped(b) &&
                    isGrassB(c->get(lx, y - 1, lz))) {  // zugedecktes Gras wird Erde (Schneedecke nicht)
                    world.set(wx, y - 1, wz, DIRT);
                    needsSave = true;
                    continue;
                }
                if (isGrassB(b) && c->get(lx, y + 1, lz) == WATER) {  // ab 1.59: unter Wasser wird Gras zu Erde
                    world.set(wx, y, wz, DIRT);
                    needsSave = true;
                    continue;
                }
                if (b != DIRT || c->get(lx, y + 1, lz) == WATER) continue;
                if (c->get(lx, y + 1, lz) == VEG_B || c->get(lx, y + 1, lz) == COTTON_LOWER) continue;  // ab 1.79: Beete (Gemüse, Baumwolle) bleiben Erde
                if (c->getMeta(lx, y, lz) & DIRT_WET) {  // ab 1.80 nackte nasse Erde trocknet nach einer Weile (bei Regen nicht)
                    if (this->wx.level[weather::RAIN] < 0.5f && frand() < 0.25f) { world.set(wx, y, wz, DIRT); needsSave = true; }
                    continue;
                }
                uint8_t near = AIR;  // ab 1.52: Erde wird zu der Grassorte, die daneben wächst
                for (int dy = -1; dy <= 3 && near == AIR; ++dy)
                    for (int dx = -1; dx <= 1 && near == AIR; ++dx)
                        for (int dz = -1; dz <= 1 && near == AIR; ++dz)
                            if (dx || dz) { const uint8_t g = world.get(wx + dx, y + dy, wz + dz); if (isGrassB(g)) near = g; }
                if (near != AIR && frand() < 0.20f) {
                    world.set(wx, y, wz, near);
                    needsSave = true;
                }
            }
        }
}

// Grassorte an einer Stelle (ab 1.52): eigene Grasblöcke direkt, natürliches Gras nach Biom (Rubin- und Azurwald färben es)
uint8_t Game::grassKind(uint8_t b, int x, int z, uint8_t meta) const {
    if (b != GRASS) return b;
    if (meta & GRASS_GREEN) return GRASS;  // ab 1.85 gesetztes grünes Gras
    const Chunk* ch = world.find(int(std::floor(float(x) / CX)), int(std::floor(float(z) / CZ)));
    if (!ch) return GRASS;
    const uint8_t bio = ch->biome[(z - ch->cz * CZ) * CX + (x - ch->cx * CX)];
    return bio == wgen::RUBY_FOREST ? RUBY_GRASS : bio == wgen::AZURE_FOREST ? AZURE_GRASS : bio == wgen::RUST_WOOD ? RUST_GRASS : uint8_t(GRASS);  // ab 1.90 Rosthain
}

Stack Game::grassSeedFor(uint8_t b, int x, int z, uint8_t meta) const {
    const uint8_t k = grassKind(b, x, z, meta);
    if (k == RUST_GRASS) return Stack{XITEM, 1, XI_RUST_GRASS_SEED};  // ab 1.90 Rostgrassamen
    return Stack{k == RUBY_GRASS ? RUBY_GRASS_SEED : k == AZURE_GRASS ? AZURE_GRASS_SEED : k == YELLOW_GRASS ? YELLOW_GRASS_SEED : GRASS_SEED, 1, 0};
}

uint8_t Game::saplingFor(uint8_t leaves) {
    switch (leaves) {
        case AZURE_LEAVES: return AZURE_SAPLING;    // ab 1.52
        case GOLD_LEAVES: return GOLD_SAPLING;      // ab 1.60
        case RUST_LEAVES: return RUST_SAPLING;      // ab 1.89
        case RUBY_LEAVES: return RUBY_SAPLING;
        case PALM_LEAVES: return PALM_SAPLING;      // ab 1.49
        case SPRUCE_LEAVES: return SPRUCE_SAPLING;  // ab 1.49
        default: return SAPLING;
    }
}

uint8_t Game::leavesFor(uint8_t sapling) {
    switch (sapling) {
        case RUBY_SAPLING: return RUBY_LEAVES;
        case PALM_SAPLING: return PALM_LEAVES;
        case SPRUCE_SAPLING: return SPRUCE_LEAVES;
        case AZURE_SAPLING: return AZURE_LEAVES;
        case GOLD_SAPLING: return GOLD_LEAVES;
        case RUST_SAPLING: return RUST_LEAVES;  // ab 1.89
        default: return LEAVES;
    }
}

// Boden, auf dem ein Setzling wächst: Gras und Erde, die Palme auch auf Sand, das Nadelholz auch auf Schnee
bool Game::saplingSoil(uint8_t sapling, uint8_t below) {
    if (isGrassB(below) || below == DIRT) return true;
    if (sapling == PALM_SAPLING) return below == SAND;
    if (sapling == SPRUCE_SAPLING) return below == SNOW;
    return false;
}

bool Game::growSapling(Sapling& sp) {  // true = erledigt (Baum gewachsen oder Setzling gelöst)
    const uint8_t below = world.get(sp.x, sp.y - 1, sp.z);
    const uint8_t kind = world.get(sp.x, sp.y, sp.z);  // Setzling, Rubin-Setzling oder Baumwollspross
    if (kind == VEG_B) {  // ab 1.78 Gemüse: Spross -> junge Pflanze -> reif (je die Hälfte der Wachstumszeit)
        const uint8_t m = world.getMeta(sp.x, sp.y, sp.z);
        if (!isGrassB(below) && below != DIRT) {
            world.set(sp.x, sp.y, sp.z, AIR);
            spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + vegCropOf(m))}, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f);
            return true;
        }
        const int st = std::min(2, vegStageOf(m) + 1);
        world.set(sp.x, sp.y, sp.z, VEG_B, vegMeta(vegCropOf(m), st));
        if (soilWet(sp.x, sp.y - 1, sp.z)) world.set(sp.x, sp.y - 1, sp.z, DIRT);  // ab 1.80: das Wasser ist verbraucht
        needsSave = true;
        if (st >= 2) return true;  // reif: bleibt stehen, bis geerntet wird
        sp.remaining = vegStageTime();
        return false;
    }
    if (kind == COTTON_SPROUT) {  // Baumwolle: wird zur zwei Blöcke hohen Pflanze, wenn darüber Platz ist
        if (!isGrassB(below) && below != DIRT) { world.set(sp.x, sp.y, sp.z, AIR); spawnDrop(COTTON_SEED, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f); return true; }
        if (world.get(sp.x, sp.y + 1, sp.z) != AIR) { sp.remaining = 30.f + 30.f * frand(); return false; }  // später noch einmal
        world.set(sp.x, sp.y, sp.z, COTTON_LOWER);
        world.set(sp.x, sp.y + 1, sp.z, COTTON_UPPER);
        needsSave = true;
        return true;
    }
    world.set(sp.x, sp.y, sp.z, AIR);
    needsSave = true;
    if (!saplingSoil(kind, below)) {  // Boden ist weg: der Setzling löst sich
        spawnDrop(kind, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f);
        return true;
    }
    WorldBuf wb{world};
    wgen::RubyTreeBuf<WorldBuf> rb{wb};
    wgen::JRandom r(int64_t(rng) ^ int64_t(posKey(sp.x, sp.y, sp.z)));
    wgen::SpruceTreeBuf<WorldBuf> sb{wb};
    bool grown;
    wgen::AzureTreeBuf<WorldBuf> ab{wb};
    if (kind == RUBY_SAPLING) grown = wgen::treeCrownT(rb, r, sp.x, sp.y, sp.z);  // ab 1.52 mit den 13 Kronenformen
    else if (kind == AZURE_SAPLING) grown = wgen::treeCrownT(ab, r, sp.x, sp.y, sp.z);
    else if (kind == GOLD_SAPLING) { wgen::GoldTreeBuf<WorldBuf> gb{wb}; grown = wgen::treeCrownT(gb, r, sp.x, sp.y, sp.z); }  // ab 1.60
    else if (kind == RUST_SAPLING) { wgen::RustTreeBuf<WorldBuf> tb{wb}; grown = wgen::treeCrownT(tb, r, sp.x, sp.y, sp.z); }  // ab 1.89
    else if (kind == PALM_SAPLING) grown = wgen::palmTreeT(wb, sp.x, sp.y, sp.z, 4 + r.nextInt(3), true);  // ab 1.49
    else if (kind == SPRUCE_SAPLING) grown = wgen::treeSpruceT(sb, r, sp.x, sp.y, sp.z);                 // ab 1.49
    else grown = wgen::treeCrownT(wb, r, sp.x, sp.y, sp.z);
    if (grown) {
        const float dx = sp.x + 0.5f - pos.x, dz = sp.z + 0.5f - pos.z;
        if (dx * dx + dz * dz < 24.f * 24.f) { spawnBreakParticles(sp.x, sp.y + 1, sp.z, leavesFor(kind), 8); sfx.play(SM_LEAVES, SK_PLACE, 0.6f); }
        return true;
    }
    world.set(sp.x, sp.y, sp.z, kind);  // kein Platz für den Baum: später noch einmal versuchen
    sp.remaining = 30.f + 30.f * frand();
    return false;
}

void Game::updateSaplings(float dt) {
    for (size_t i = 0; i < saplings.size();) {
        Sapling& sp = saplings[i];
        if (!growth::chunkLoaded(world, sp.x, sp.z)) { ++i; continue; }  // wächst nur, solange die Gegend geladen ist
        const uint8_t sb = world.get(sp.x, sp.y, sp.z);
        if (!isSaplingB(sb) && !(sb == VEG_B && vegStageOf(world.getMeta(sp.x, sp.y, sp.z)) < 2)) { saplings[i] = saplings.back(); saplings.pop_back(); continue; }
        sp.remaining -= sb == VEG_B && soilWet(sp.x, sp.y - 1, sp.z) ? dt * WET_GROWTH : dt;  // ab 1.80 gegossen: 30 % schneller
        if (sp.remaining > 0.f) { ++i; continue; }
        if (growSapling(sp)) { saplings[i] = saplings.back(); saplings.pop_back(); } else ++i;
    }
}

void Game::breakBlock(int x, int y, int z) {
    EditRecord rec{world};
    lastEditT = now();
    uint8_t b = world.get(x, y, z);
    if (b == AIR || isLiquid(b) || unbreakable(b)) return;
    if (roomChestLocked(x, y, z)) return;  // ab 2.06 verschlossene Truhe: erst knacken
    ++stats.mined;
    Stack& held = inv.slots[selected];
    const int bmeta = world.getMeta(x, y, z);
    BreakResult br = breakResult(b, held, bmeta);
    // Truhen und Öfen: Der Inhalt fällt als Gegenstände heraus
    const std::array<int, 3> key{x, y, z};
    std::vector<Stack> contents;
    if (b == FURNACE || b == FURNACE_LIT) {
        auto it = furnaces.find(key);
        if (it != furnaces.end()) contents = {it->second.in, it->second.fuel, it->second.out};
    } else if (b == POLY_B) {  // ab 1.73
        auto it = polymers.find(key);
        if (it != polymers.end()) contents = {it->second.in, it->second.fuel, it->second.out};
        polymers.erase(key);
    } else if (b == CRUSHER_B) {  // ab 1.76
        auto it = crushers.find(key);
        if (it != crushers.end()) contents = {it->second.in, it->second.fuel, it->second.out};
        crushers.erase(key);
    } else if (isRecycler(b)) {
        auto it = recyclers.find(key);
        if (it != recyclers.end()) {
            const Recycler& r = it->second;
            contents.assign(r.in, r.in + Recycler::IN);
            contents.insert(contents.end(), r.out, r.out + Recycler::OUT);
            contents.push_back(r.fuel);
        }
        recyclers.erase(key);
    } else if (isChest(b)) {
        ensureRoomLoot(x, y, z);  // ab 1.70
        auto it = chests.find(key);
        if (it != chests.end()) contents.assign(it->second.slots, it->second.slots + CHEST_SLOTS);
    } else if (b == GRAVE) {
        auto it = graves.find(key);
        if (it != graves.end()) contents.assign(it->second.slots, it->second.slots + GRAVE_SLOTS);
        graves.erase(key);
        if (mpRole == MP_NONE || key == lastDeath) for (const Stack& s : contents) if (!s.empty()) { achUnlock(ach::OWN_GRAVE); break; }  // ab 2.33 abgebaut statt geöffnet
    }
    removeBlockWithDrops(x, y, z, b, br.harvest, true);
    if (mpRole == MP_CLIENT) contents.clear();  // ab 2.03: den Inhalt schickt der Gastgeber (er hat den aktuellen Stand)
    for (auto& st : contents) spawnDropStack(st, x + 0.5f, y + 0.5f, z + 0.5f);
    furnaces.erase(key);
    chests.erase(key);
    bool toolBroke = false;
    auto wearTool = [&]() {
        ToolInfo ti;
        if (!held.empty() && toolInfo(held.type, ti) && ++held.dmg >= ti.maxDur) { held = Stack(); toolBroke = true; }
    };
    wearTool();
    // Baum fällen: Ein abgebauter Stamm nimmt alle Stammblöcke direkt darüber mit (bis zur ersten Lücke).
    // Jeder Block lässt einen Stamm fallen und nutzt ein Werkzeug in der Hand ab.
    // ab 1.73 nur gewachsene Bäume (Welt, Setzling): vom Spieler gesetzte Stämme (Bauwerke) bleiben stehen
    if (isLog(b) && !(bmeta & LOG_PLACED_BIT)) {
        int n = 0;
        for (int yy = y + 1; yy < CY && n < 32 && isLog(world.get(x, yy, z)) && !(world.getMeta(x, yy, z) & LOG_PLACED_BIT) && !toolBroke; ++yy, ++n) {
            removeBlockWithDrops(x, yy, z, world.get(x, yy, z), true, false);
            wearTool();
        }
        if (n > 0) sfx.playRec(REC_BREAK, 0.8f);
    }
    if (b == MUSH_STEM_B || b == MUSH_CAP_B) fellMushroom(x, y, z);  // ab 1.75 Großpilz: fällt ganz wie ein Baum
}

// ab 1.75: ein Großpilz fällt als Ganzes, wenn man Stiel oder Hut abbaut: alle zusammenhängenden Stiel- und Hutblöcke in der
// Nähe (höchstens 160) verschwinden mit Splittern, es fallen 2-4 kleine Leuchtpilze heraus
void Game::fellMushroom(int x, int y, int z) {
    std::vector<std::array<int, 3>> st{{x, y, z}}, found;
    std::set<int64_t> seen;
    auto key = [](int a, int b2, int c2) { return (int64_t(a + (1 << 20)) << 40) ^ (int64_t(b2) << 24) ^ int64_t(c2 + (1 << 20)); };
    seen.insert(key(x, y, z));
    while (!st.empty() && found.size() < 160) {
        const auto p = st.back(); st.pop_back();
        static const int N[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (const auto& d : N) {
            const int ax = p[0] + d[0], ay = p[1] + d[1], az = p[2] + d[2];
            if (std::abs(ax - x) > 5 || std::abs(az - z) > 5 || ay < y - 12 || ay > y + 12 || ay <= 0 || ay >= CY) continue;
            const uint8_t nb = world.get(ax, ay, az);
            if (nb != MUSH_STEM_B && nb != MUSH_CAP_B) continue;
            if (!seen.insert(key(ax, ay, az)).second) continue;
            found.push_back({ax, ay, az});
            st.push_back({ax, ay, az});
        }
    }
    for (const auto& p : found) { const uint8_t nb = world.get(p[0], p[1], p[2]); world.set(p[0], p[1], p[2], AIR); if ((p[0] + p[1] + p[2]) % 3 == 0) spawnBreakParticles(p[0], p[1], p[2], nb, 4); }
    const int n = 2 + int(frand() * 3.f) % 3;
    for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_MUSHROOM}, x + 0.5f + (frand() - 0.5f), y + 0.6f, z + 0.5f + (frand() - 0.5f));
    if (!found.empty()) { sfx.playRec(REC_BREAK, 0.7f); needsSave = true; }
}

// Berührt der Spieler Wasser? Füße, Körpermitte oder Kopf
bool Game::touchesWater() const {
    const int ix = (int)std::floor(pos.x), iz = (int)std::floor(pos.z);
    for (float dy : {0.1f, 0.5f, 1.2f})
        if (world.get(ix, (int)std::floor(pos.y + dy), iz) == WATER) return true;
    return false;
}

// Entfernt einen Block: Splitter, Klang, Gegenstände zum Einsammeln, und was daran hing (Fackel, Setzling, Busch, Leitern)
void Game::removeBlockWithDrops(int x, int y, int z, uint8_t b, bool harvest, bool loud) {
    const int brokenMeta = world.getMeta(x, y, z);  // ab 1.67 (zweites Treppenmaterial)
    world.set(x, y, z, AIR);
    needsSave = true;
    spawnBreakParticles(x, y, z, b, loud ? 16 : 8);
    if (loud) sfx.playRec(soundMatM(b, brokenMeta) == SM_STONE ? REC_BREAK_STONE : REC_BREAK, 0.75f);  // ab 1.47: Aufnahme für alle Blöcke (ab 1.76 Gestein weicher)
    const float cx = x + 0.5f, cy = y + 0.5f, cz = z + 0.5f;
    if (isSaplingB(b)) removeSaplingAt(x, y, z);
    if (b == VEG_B) {  // ab 1.78 Gemüse: reif 1 Gemüse und 1-2 Samen, sonst der Samen zurück
        removeSaplingAt(x, y, z);
        const int crop = vegCropOf(brokenMeta);
        if (vegStageOf(brokenMeta) >= 2) {
            achMark(ach::ALL_VEGS, crop);  // ab 2.33
            if (soilWet(x, y - 1, z)) world.set(x, y - 1, z, DIRT);  // ab 1.82: nach der Ernte ist das Beet wieder trocken
            spawnDropStack(Stack{XITEM, 1, uint16_t(XI_VEG0 + crop)}, cx, cy, cz);
            const int ns = 1 + int(frand() * 2.f) % 2;
            for (int k = 0; k < ns; ++k) spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + crop)}, cx, cy, cz);
        } else {
            spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + crop)}, cx, cy, cz);
        }
    }
    if (isCotton(b)) {  // Baumwolle: beide Hälften verschwinden; 1-2 Garn und 0-1 Samen
        const int oy = b == COTTON_UPPER ? y - 1 : y + 1;
        if (isCotton(world.get(x, oy, z))) world.set(x, oy, z, AIR);
        const int ny = 1 + int(frand() * 2.f) % 2;
        for (int k = 0; k < ny; ++k) spawnDrop(YARN, cx, cy, cz);
        if (frand() < 0.5f) spawnDrop(COTTON_SEED, cx, cy, cz);
    }
    if (b == SNOW && harvest) spawnDrop(SNOWBALL, cx, cy, cz);  // ab 1.72 Schnee-Erde: Erde (Drop) und ein Schneeball
    if (isDoor(b)) {  // Tür: die andere Hälfte verschwindet mit, es fällt eine Tür heraus
        const int oy = doorUpper(b) ? y - 1 : y + 1;
        if (isDoor(world.get(x, oy, z))) world.set(x, oy, z, AIR);
        if (harvest) spawnDropStack(Stack{WOOD_DOOR, 1, uint16_t(doorWoodOf(brokenMeta))}, cx, cy, cz);  // ab 1.71 mit Holzart
    }
    if (b == RESPAWN_CORE)
        respawnCores.erase(std::remove(respawnCores.begin(), respawnCores.end(), std::array<int, 3>{x, y, z}), respawnCores.end());
    const uint8_t drop = dropFor(b, harvest);  // ohne passendes Werkzeug gibt mancher Block nichts
    const bool plasticShape = isShaped(b) && shapeMatM(b, brokenMeta) == PLASTIC_B;  // ab 1.73 Kunststofftreppe/-stufe
    const bool rhodoShape = isRhodoShape(b, brokenMeta);  // ab 2.33 Rhodochrosit
    const bool glassShape = isGlassShape(b);  // ab 1.93 Glastreppe/-stufe: fällt als sie selbst heraus (wie die Glasscheibe)
    if (drop != AIR && glassShape) spawnDropStack(Stack{XITEM, 1, glassShapeX(b == GLASS_STAIRS_B, (brokenMeta & shapeAltBit(b)) ? plasticColorOf(brokenMeta) : -1)}, cx, cy, cz);
    else if (drop != AIR && plasticShape) spawnDropStack(Stack{PLASTIC, 1, plasticDmg(isStairs(b) ? PF_STAIRS : PF_SLAB, plasticColorOf(brokenMeta))}, cx, cy, cz);
    else if (drop != AIR && rhodoShape) spawnDropStack(Stack{XITEM, 1, rhodoShapeX(b, brokenMeta)}, cx, cy, cz);
    else if (drop != AIR) spawnDrop(drop, cx, cy, cz);
    if (drop != AIR && !plasticShape && !glassShape && !rhodoShape && isShaped(b) && (brokenMeta & shapeAltBit(b)) && shapeAltMat(b) != AIR) drops.back().dmg = 1;  // ab 1.67 (ab 1.70 auch Stufen)
    if (drop == XITEM && b == CRUSHER_B) drops.back().dmg = XI_CRUSHER;  // ab 1.76
    if (drop == XITEM && xitemOfBlock(b)) drops.back().dmg = xitemOfBlock(b);  // ab 1.81 Basalt, Ziegel, Kristall (ab 1.82 Schwefelblock, -ziegel, -fackel)
    if (drop == FURNITURE) drops.back().dmg = furnDmgOfBlock(b, brokenMeta);  // ab 1.69: Möbel behält Art und Holz (ab 1.73 Kunststoff: Farbe)
    if (drop == PLASTIC && b == PLASTIC_B) drops.back().dmg = plasticDmg(PF_BLOCK, plasticColorOf(brokenMeta));  // ab 1.73
    if (drop == PLASTIC && b == PLAMP_B) drops.back().dmg = plasticDmg(PF_LAMP, plasticColorOf(brokenMeta));  // ab 1.74
    if (isFreePane(b) && drop != AIR) {  // jede Scheibe einzeln; ab 1.74 Kunststoffscheiben in ihrer Farbe
        const int pm = paneMat(brokenMeta);
        const bool bars = pm == PANE_MAT_BARS;  // ab 1.87 Metallgitter
        if (bars) { drops.back().type = XITEM; drops.back().dmg = XI_IRON_BARS; }
        else if (pm > 0) { drops.back().type = PLASTIC; drops.back().dmg = plasticDmg(PF_PANE, pm - 1); }
        for (int k = 1; k < paneCount(b, brokenMeta); ++k) {
            if (bars) spawnDropStack(Stack{XITEM, 1, XI_IRON_BARS}, cx, cy, cz);
            else if (pm > 0) spawnDropStack(Stack{PLASTIC, 1, plasticDmg(PF_PANE, pm - 1)}, cx, cy, cz);
            else spawnDrop(GLASS_PANE, cx, cy, cz);
        }
    }
    if (isWideFurn(b)) {  // Bank und Couch: die andere Hälfte verschwindet mit (es fällt nur ein Möbelstück heraus)
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const int rd = (furnFacing(brokenMeta) + 1) & 3, sg = furnRight(brokenMeta) ? -1 : 1;
        const int ox = x + DX[rd] * sg, oz = z + DZ[rd] * sg;
        if (world.get(ox, y, oz) == b && furnRight(world.getMeta(ox, y, oz)) != furnRight(brokenMeta)) {
            world.set(ox, y, oz, AIR);
            spawnBreakParticles(ox, y, oz, b, 8);
            const uint8_t ab = world.get(ox, y + 1, oz);
            if (ab == TORCH || ab == PHANTOM_TORCH) { world.set(ox, y + 1, oz, AIR); spawnDrop(ab, ox + 0.5f, y + 1.3f, oz + 0.5f); }
        }
    }
    if (b == VIOLET_GRASS_B) { if (harvest && frand() < 0.5f) spawnDropStack(Stack{XITEM, 1, XI_VIOLET_SEEDS}, cx, cy, cz); }  // ab 1.75: 50 % violette Grassamen
    else if (isGrassB(b) && frand() < 0.20f) spawnDropStack(grassSeedFor(b, x, z, uint8_t(brokenMeta))  /* ab 1.85; ab 1.90 als Stapel */, cx, cy, cz);  // ab 1.52: 20 % Grassamen derselben Sorte
    if (b == MUSHROOM_B) spawnDropStack(Stack{XITEM, 1, XI_MUSHROOM}, cx, y + 0.3f, cz);  // ab 1.75 Leuchtpilz
    if (b == WILD_GRASS && harvest && frand() < 0.5f) spawnDrop(WILD_GRASS_SEED, cx, y + 0.3f, cz);  // ab 1.62: 50 % Wildgrassamen
    if (isLeaves(b) && frand() < 0.05f) spawnDrop(saplingFor(b), cx, cy, cz);  // ab 1.49 auch Palmen-Setzlinge  // Palmblätter (ab 1.48): kein Setzling  // Laub: 5 % Setzling (bis 1.37: 25 %; Rubinlaub: Rubin-Setzling)
    if (isLog(b)) {  // Laub um den Stamm verliert evtl. den Anschluss und verschwindet langsam
        const int R = growth::LEAF_REACH;
        scheduleOrphansIn(x - R, y - R, z - R, x + R, y + R, z + R);
    }
    const uint8_t above = world.get(x, y + 1, z);
    if (above == COTTON_LOWER || above == VEG_B) {  // eine Baumwoll- oder (ab 1.78) Gemüsepflanze auf dem Block bricht mit ab
        removeBlockWithDrops(x, y + 1, z, above, true, false);
    } else if (isSaplingB(above)) {  // ein Setzling auf dem Block fällt ab
        world.set(x, y + 1, z, AIR);
        removeSaplingAt(x, y + 1, z);
        spawnDrop(dropFor(above, true), cx, y + 1.3f, cz);  // Baumwollspross: Samen zurück
    } else if (above == TORCH || ((above == PHANTOM_TORCH || above == SULFUR_TORCH_B) && world.getMeta(x, y + 1, z) == 0)) {  // eine Fackel auf dem Block fällt ab
        world.set(x, y + 1, z, AIR);
        if (above == SULFUR_TORCH_B) spawnDropStack(Stack{XITEM, 1, XI_SULFUR_TORCH}, cx, y + 1.3f, cz);  // ab 1.82
        else spawnDrop(above, cx, y + 1.3f, cz);
    } else if (above == SULFUR_CRYSTAL_B && crystalFace(world.getMeta(x, y + 1, z)) == 0) {  // ab 1.82 ein Kristall darauf bricht ab
        removeBlockWithDrops(x, y + 1, z, above, true, false);
    } else if (above == GLOWSTICK_B) {  // ab 1.67: ein liegender Leuchtstab fällt mit herunter
        world.set(x, y + 1, z, AIR);
        spawnDrop(GLOWSTICK, cx, y + 1.3f, cz);
    } else if (isDoor(above) && !doorUpper(above)) {  // eine Tür auf dem Block fällt ab
        const int dw = doorWoodOf(world.getMeta(x, y + 1, z));  // ab 1.71 Holzart
        world.set(x, y + 1, z, AIR);
        if (isDoor(world.get(x, y + 2, z))) world.set(x, y + 2, z, AIR);
        spawnDropStack(Stack{WOOD_DOOR, 1, uint16_t(dw)}, cx, y + 1.3f, cz);
    } else if (above == WILD_GRASS || above == MUSHROOM_B || above == EGG_SAC_B) {
        removeBlockWithDrops(x, y + 1, z, above, true, false);  // ab 1.62: Wildgras darauf bricht mit ab (ab 1.75 auch Pilz und Eiersack)
    }
    for (int yy = y - 1, n = 0; yy > 0 && n < 16 && world.get(x, yy, z) == VIOLET_VINE_B; --yy, ++n) world.set(x, yy, z, AIR);  // ab 1.75: Ranken darunter fallen mit
    for (int k = 0; k < 4; ++k) {  // Fackeln, die an diesem Block hingen, fallen ab
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        const int tx = x + D4[k][0], tz = z + D4[k][1];
        const uint8_t tb = world.get(tx, y, tz);
        const int wdir = torchWallDir(tb, world.getMeta(tx, y, tz));
        if (wdir < 0) continue;
        int wdx, wdz;
        wallDirOffset(wdir, wdx, wdz);
        if (tx + wdx != x || tz + wdz != z) continue;
        world.set(tx, y, tz, AIR);
        if (tb == SULFUR_TORCH_B) spawnDropStack(Stack{XITEM, 1, XI_SULFUR_TORCH}, tx + 0.5f, y + 0.5f, tz + 0.5f);  // ab 1.82
        else spawnDrop(tb == PHANTOM_TORCH ? uint8_t(PHANTOM_TORCH) : uint8_t(TORCH), tx + 0.5f, y + 0.5f, tz + 0.5f);
    }
    {   // ab 1.82: Schwefelkristalle, die an diesem Block hingen (an der Decke darunter oder an der Wand daneben), brechen ab
        if (world.get(x, y - 1, z) == SULFUR_CRYSTAL_B && crystalFace(world.getMeta(x, y - 1, z)) == 1) removeBlockWithDrops(x, y - 1, z, SULFUR_CRYSTAL_B, true, false);
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int k = 0; k < 4; ++k) {
            const int tx = x + D4[k][0], tz = z + D4[k][1];
            if (world.get(tx, y, tz) != SULFUR_CRYSTAL_B) continue;
            const int f = crystalFace(world.getMeta(tx, y, tz));
            if (f < 2) continue;
            int wdx, wdz; wallDirOffset(f - 2, wdx, wdz);
            if (tx + wdx == x && tz + wdz == z) removeBlockWithDrops(tx, y, tz, SULFUR_CRYSTAL_B, true, false);
        }
    }
    for (int k = 0; k < 4; ++k) {  // Leitern, die an diesem Block hingen, fallen ab
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        const int lx = x + D4[k][0], lz = z + D4[k][1];
        const uint8_t lb = world.get(lx, y, lz);
        if (!isLadder(lb)) continue;
        int wdx, wdz;
        ladderWall(lb, wdx, wdz);
        if (lx + wdx != x || lz + wdz != z) continue;
        world.set(lx, y, lz, AIR);
        spawnDrop(LADDER, lx + 0.5f, y + 0.5f, lz + 0.5f);
    }
}

// Mitte der 3 x 3 Öffnung und Bodenhöhe des Schwefellochs, in dessen Nebel die Zelle liegt
bool Game::portalAt(int x, int y, int z, int& cx, int& fy, int& cz) const {
    if (world.get(x, y, z) != SULFUR_MIST_B) return false;
    int ty = y;
    while (ty + 1 < CY && world.get(x, ty + 1, z) == SULFUR_MIST_B) ++ty;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz) {
            bool all = true;
            for (int a = -1; a <= 1 && all; ++a)
                for (int b = -1; b <= 1 && all; ++b) all = world.get(x + dx + a, ty, z + dz + b) == SULFUR_MIST_B;
            if (all) { cx = x + dx; cz = z + dz; fy = ty; return true; }
        }
    cx = x; cz = z; fy = ty;
    return true;
}

// Springt man ins Schwefelloch und versinkt bis zur Brust im Nebel, geht es in die andere Welt
void Game::checkPortal(float dt) {
    if (mpRole != MP_NONE) { (void)dt; return; }  // ab 2.03: im Mehrspieler ist der Schwefelbruch gesperrt
    portalFade = std::max(0.f, portalFade - dt * 1.2f);
    portalMsgT = std::max(0.f, portalMsgT - dt);
    portalCd = std::max(0.f, portalCd - dt);
    if (dead || noclip || portalCd > 0.f || riding >= 0) return;
    const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
    if (world.get(px, (int)std::floor(pos.y + 1.0f), pz) != SULFUR_MIST_B || world.get(px, (int)std::floor(pos.y + 0.1f), pz) != SULFUR_MIST_B) return;
    int cx, fy, cz;
    if (!portalAt(px, (int)std::floor(pos.y + 0.1f), pz, cx, fy, cz)) return;
    if (!inSulfurNow() && !fullShadowArmor()) {  // ab 1.82: hinein nur mit vollständiger Schattenrüstung (zurück immer, auch ohne Rüstung)
        if (portalMsgT <= 0.f) sfx.playFx(FX_CLICK, 0.6f);
        portalMsgT = 3.f;
        pos.y = float(fy + 1); vy = std::max(vy, 7.f); onGround = false;  // der Nebel stößt einen wieder hinaus
        return;
    }
    travelPortal(cx, fy, cz);
}

void Game::travelPortal(int hx, int fy, int hz) {
    const bool toDim = !inSulfurNow();
    int tx, ty, tz;
    if (toDim) { lastPortal = {hx, fy, hz}; tx = sulfur::SD_PORTAL_X; ty = sulfur::SD_PLATEAU; tz = sulfur::SD_PORTAL_Z; }
    else if (lastPortal[1] >= 0) { tx = lastPortal[0]; ty = lastPortal[1]; tz = lastPortal[2]; }
    else { tx = (int)std::floor(spawnX); ty = (int)std::floor(spawnY) - 1; tz = (int)std::floor(spawnZ); }
    const bool switched = switchWorld(toDim);  // ab 1.85 eigene Welt mit Ladebildschirm
    const int ccx = World::floorDiv(tx, CX), ccz = World::floorDiv(tz, CZ);
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz) world.chunk(ccx + dx, ccz + dz);
    // neben der Öffnung auf den Boden des Raums (3 Blöcke von der Mitte); ist dort kein Schwefelloch mehr, auf den Startpunkt
    // ab 1.84: das Becken liegt eine Stufe tiefer: oberste Nebelzelle in der Nähe suchen (ältere Räume: auf Bodenhöhe)
    for (int yy = ty + 1; yy >= ty - 3; --yy) if (yy > 0 && world.get(tx, yy, tz) == SULFUR_MIST_B) { ty = yy; break; }
    if (world.get(tx, ty, tz) == SULFUR_MIST_B && world.get(tx + 3, ty + 1, tz) != AIR) ty += 1;  // Raumboden über dem Rand
    V3 np{tx + 0.5f, float(ty + 1), tz + 3.5f};
    if (world.get(tx, ty, tz) != SULFUR_MIST_B && world.get(tx, ty - 1, tz) != SULFUR_MIST_B) {
        if (!toDim) { np = {spawnX, spawnY, spawnZ}; lastPortal = {0, -1, 0}; }
    } else {
        static const int CAND[4][2] = {{0, 3}, {0, -3}, {3, 0}, {-3, 0}};
        for (const auto& c : CAND) {
            const float qx = tx + c[0] + 0.5f, qz = tz + c[1] + 0.5f;
            if (!collides(qx, float(ty + 1), qz) && collides(qx, float(ty), qz)) { np = {qx, float(ty + 1), qz}; break; }
        }
    }
    pos = np;
    while (pos.y < CY && collides(pos.x, pos.y, pos.z)) pos.y += 1.f;
    vy = 0.f; fallPeak = pos.y; kbX = kbZ = 0.f;
    yaw = std::atan2(tx + 0.5f - pos.x, -(tz + 0.5f - pos.z)) + 3.14159265f;  // mit dem Rücken zur Öffnung
    seated = false;
    portalFade = 1.f; portalCd = 2.5f;
    mistOrbs.clear();
    sfx.play(SM_WATER, SK_LAND, 0.9f);
    needsSave = true;
    loadOrderYaw = 1e9f;
    if (switched) beginTravelLoading(toDim ? 1 : 2);
}

void Game::fillRoomLoot(Chest& ch) {
    std::vector<Stack> items;
    auto ri = [&](int a, int b) { return a + int(frand() * float(b - a + 1)) % (b - a + 1); };
    auto add = [&](uint8_t t, int n, uint16_t d = 0) { if (n > 0) items.push_back(Stack{t, uint8_t(n), d}); };
    add(DIAMOND, ri(1, 3));
    add(IRON_INGOT, ri(5, 10));
    add(CLOTH, ri(0, 5));
    add(GOLD_INGOT, ri(3, 5));
    add(COAL, ri(5, 15));
    add(CHITIN_BANDAGE, ri(1, 3));
    // ab 1.95: in jeder zweiten Truhe ein Accessoire, jede Sorte gleich wahrscheinlich (auch später hinzugefügte); die Ketten
    // gibt es nicht mehr hier (vorher 10 %), sie werden hergestellt
    if (frand() < ROOM_ACC_P) {
        uint16_t k;
        do k = uint16_t(ri(ACC_THORNS, ACC_END - 1)); while (!accKindValid(k));  // ab 1.96 ohne das entfernte Grubenlicht
        add(ACCESSORY, 1, k);
    }
    if (frand() < 0.10f) { static const uint8_t K[3] = {FIRE_CORE, FROST_CORE, BOLT_CORE}; add(K[ri(0, 2)], 1); }
    {   // ab 1.78 Gemüsesamen: eine oder zwei Sorten, zusammen 8 bis 16 Samen
        const int total = ri(8, 16), a = ri(0, VEG_KINDS - 1);
        if (frand() < 0.5f) { add(XITEM, total, uint16_t(XI_SEED0 + a)); }
        else {
            const int b = (a + ri(1, VEG_KINDS - 1)) % VEG_KINDS, na = ri(4, total - 4);
            add(XITEM, na, uint16_t(XI_SEED0 + a)); add(XITEM, total - na, uint16_t(XI_SEED0 + b));
        }
    }
    // Stapel zufällig aufteilen (z. B. 1 und 2 Diamanten an verschiedenen Stellen) und auf freie Plätze verteilen
    std::vector<Stack> piles;
    for (const Stack& st : items) {
        int left = st.count;
        while (left > 0) {
            const int take = (stackMax(st.type, st.dmg) == 1 || left == 1 || frand() < 0.4f) ? left : ri(1, left - 1);
            piles.push_back(Stack{st.type, uint8_t(take), st.dmg});
            left -= take;
        }
    }
    for (const Stack& p : piles) {
        for (int tries = 0; tries < 64; ++tries) {
            const int i = ri(0, CHEST_SLOTS - 1);
            if (ch.slots[i].empty()) { ch.slots[i] = p; break; }
        }
    }
}

void Game::ensureRoomLoot(int x, int y, int z) {
    const uint8_t b = world.get(x, y, z);
    if (!isChest(b) || world.getMeta(x, y, z) != wgen::Gen::ROOM_CHEST_META) return;
    const std::array<int, 3> key{x, y, z};
    if (chests.find(key) == chests.end()) fillRoomLoot(chests[key]);
    world.set(x, y, z, b, 0);  // Markierung weg (der Chunk gilt damit als verändert und wird gespeichert)
    needsSave = true;
}

// ----- ab 1.69: Möbel, freie Glasscheiben und Eimer setzen -----
bool Game::freeCellFor(int x, int y, int z) const {
    if (y < 0 || y >= CY) return false;
    const uint8_t b = world.get(x, y, z);
    return (b == AIR || isLiquid(b) || b == WILD_GRASS) && !overlapsBody(x, y, z);
}

void Game::placeFurniture(int bx, int by, int bz) {
    Stack& st = inv.slots[selected];
    if (st.empty() || st.type != FURNITURE || !freeCellFor(bx, by, bz)) return;
    const int f = (stairFacing() + 2) % 4;  // Vorderseite zum Spieler
    const uint8_t blk = furnBlockOf(st.dmg);
    static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
    if (isWideFurn(blk)) {  // zwei Blöcke breit: die zweite Hälfte rechts (vom Sitzenden aus), sonst links
        const int rd = (f + 1) & 3;
        int lx = bx, lz = bz;
        if (!freeCellFor(bx + DX[rd], by, bz + DZ[rd])) {
            if (!freeCellFor(bx - DX[rd], by, bz - DZ[rd])) return;
            lx = bx - DX[rd]; lz = bz - DZ[rd];
        }
        const int pc = furnMetaColor(st.dmg);  // ab 1.73 Kunststoffmöbel: Farbe im Zustand
        world.set(lx, by, lz, blk, uint8_t(f | pc));
        world.set(lx + DX[rd], by, lz + DZ[rd], blk, uint8_t(f | 4 | pc));
    } else {
        world.set(bx, by, bz, blk, uint8_t(f | furnMetaColor(st.dmg)));
    }
    ++stats.placed; ++stats.placedBy[FURNITURE];
    sfx.play(SM_WOOD, SK_PLACE, 0.9f);
    inv.consume(selected);
    swingPh = 0.f;
    needsSave = true;
}

// Freie Glasscheibe: quer zur Blickrichtung, am nahen Rand, in der Mitte oder am fernen Rand des Blocks. Die Lage kommt aus
// dem Punkt, an dem der Blick den Block verlässt (auf den Boden zielen: genau dort; auf eine Wand: an die Wand).
// In einem Block mit freien Scheiben kommt die neue dazu (Ecken, T-Form, Kreuz, bis zu vier Ränder).
int Game::paneSegAt(const V3& e, const V3& d, int cx, int cy, int cz) const {
    const int look = stairFacing();
    const bool alongX = look == 0 || look == 2;
    float tEx = 1e9f;
    const float o[3] = {e.x, e.y, e.z}, dv[3] = {d.x, d.y, d.z};
    const int c[3] = {cx, cy, cz};
    for (int a = 0; a < 3; ++a)
        if (std::fabs(dv[a]) > 1e-6f) tEx = std::min(tEx, ((dv[a] > 0.f ? float(c[a] + 1) : float(c[a])) - o[a]) / dv[a]);
    if (tEx > 1e8f) tEx = 0.f;
    const float fr = alongX ? (e.z + d.z * tEx - float(cz)) : (e.x + d.x * tEx - float(cx));
    const int k = alongX ? (fr < 0.34f ? 0 : fr > 0.66f ? 2 : 4) : (fr < 0.34f ? 3 : fr > 0.66f ? 1 : 5);
    return 1 << k;
}

bool Game::addPaneAt(const V3& e, const V3& d, int cx, int cy, int cz, int mat) {  // mat ab 1.74: 0 Glas, sonst Kunststofffarbe + 1
    if (cy < 0 || cy >= CY) return false;
    const uint8_t cur = world.get(cx, cy, cz);
    int mask = 0;
    if (isFreePane(cur)) {
        if (paneMat(world.getMeta(cx, cy, cz)) != mat) return false;  // Glas und Kunststoff (oder zwei Farben) teilen sich keinen Block
        mask = paneSegMask(cur, world.getMeta(cx, cy, cz));
    }
    else if (!(cur == AIR || isLiquid(cur) || cur == WILD_GRASS)) return false;
    const int seg = paneSegAt(e, d, cx, cy, cz);
    if (mask & seg) return false;
    int k = 0;
    while (!((seg >> k) & 1)) ++k;
    const Box pb = paneSeg(k).b;  // die neue Scheibe darf den Spieler nicht schneiden
    if (cx + pb.x0 < pos.x + BODY_R && cx + pb.x1 > pos.x - BODY_R && cy + pb.y0 < pos.y + BODY_H && cy + pb.y1 > pos.y &&
        cz + pb.z0 < pos.z + BODY_R && cz + pb.z1 > pos.z - BODY_R) return false;
    mask |= seg;
    world.set(cx, cy, cz, paneBlockFor(mask), uint8_t((mask & 15) | (mat << 4)));
    return true;
}

void Game::placePane(const RayHit& h, const V3& e, const V3& d, int bx, int by, int bz) {
    const Stack& st = inv.slots[selected];
    const int mat = st.type == PLASTIC ? plasticColor(st.dmg) + 1 : (isX(st, XI_IRON_BARS) ? PANE_MAT_BARS : 0);  // ab 1.87 Metallgitter
    bool ok = false;
    if (h.hit && isFreePane(world.get(h.x, h.y, h.z))) ok = addPaneAt(e, d, h.x, h.y, h.z, mat);
    if (!ok) ok = addPaneAt(e, d, bx, by, bz, mat);
    if (!ok) return;
    ++stats.placed; ++stats.placedBy[GLASS_PANE];
    sfx.play(mat == PANE_MAT_BARS ? SM_STONE : soundMat(GLASS_PANE), SK_PLACE, 0.9f);
    inv.consume(selected);
    swingPh = 0.f;
    needsSave = true;
}

// Eimer: leer nimmt er die erste Quelle (Wasser, Erdöl, Lava) im Blick auf; voll gießt er eine Quelle aus
bool Game::useBucket(const RayHit& h) {
    Stack& st = inv.slots[selected];
    const bool sudBucket = isX(st, XI_SUD_BUCKET);  // ab 1.81 Schwefelsud im Eimer
    if (st.empty() || (!isBucket(st.type) && !sudBucket)) return false;
    if (st.type == EMPTY_BUCKET) {
        for (int i = 0; i < h.nliq; ++i) {
            const int x = h.liq[i][0], y = h.liq[i][1], z = h.liq[i][2];
            const uint8_t b = world.get(x, y, z);
            if (!((isFlowLiquid(b) && world.getMeta(x, y, z) == 0) || b == LAVA)) continue;  // nur Quellen (ab 1.81 auch Schwefelsud)
            world.set(x, y, z, AIR);
            const uint8_t full = b == WATER ? WATER_BUCKET : (b == OIL ? OIL_BUCKET : LAVA_BUCKET);
            if (b == OIL) achUnlock(ach::OIL);  // ab 2.33
            const Stack fullS = b == SUD ? Stack{XITEM, 1, XI_SUD_BUCKET} : Stack{full, 1, 0};
            if (st.count <= 1) st = fullS;
            else { --st.count; if (!inv.addStack(fullS)) spawnDropStack(fullS, pos.x, pos.y + 1.f, pos.z); }
            splash(x + 0.5f, y + 0.8f, z + 0.5f, 4);
            sfx.play(SM_SAND, SK_PLACE, 0.6f);
            swingPh = 0.f;
            needsSave = true;
            return true;
        }
        return false;
    }
    int bx, by, bz;
    if (!placeTarget(h, bx, by, bz) || by < 0 || by >= CY) return false;
    const uint8_t here = world.get(bx, by, bz);
    const bool src = (isFlowLiquid(here) && world.getMeta(bx, by, bz) == 0) || here == LAVA;
    if (!(here == AIR || here == WILD_GRASS || (isLiquid(here) && !src))) return false;
    const uint8_t f = sudBucket ? uint8_t(SUD) : (st.type == WATER_BUCKET ? uint8_t(WATER) : (st.type == OIL_BUCKET ? OIL : uint8_t(LAVA)));
    world.set(bx, by, bz, f, 0);
    st = Stack{EMPTY_BUCKET, 1, 0};
    splash(bx + 0.5f, by + 0.5f, bz + 0.5f, 4);
    sfx.play(SM_SAND, SK_PLACE, 0.6f);
    swingPh = 0.f;
    needsSave = true;
    return true;
}

void Game::doPlace(bool attack) {
    if (danceId >= 0) { stopDance(); return; }  // ab 2.23: ein Tippen beendet den Tanz
    EditRecord rec{world};
    lastEditT = now();
    if (!inv.slots[selected].empty() && inv.slots[selected].type == SLINGSHOT) { shootSlingshot(); return; }  // ab 1.61
    if (!inv.slots[selected].empty() && isWand(inv.slots[selected].type)) { castWand(inv.slots[selected].type); return; }  // ab 1.67
    if (!inv.slots[selected].empty() && inv.slots[selected].type == GLOWSTICK) { throwGlowstick(); return; }        // ab 1.67
    {   // ab 1.61 Heißluftballon antippen: einsteigen; im Korb den Boden oder die Wand antippen: aussteigen
        const V3 e0{pos.x, pos.y + EYE_H, pos.z}, d0 = forward();
        float bt = 0.f;
        const int bi = balloonAtRay(e0, d0, 5.f, bt);
        if (bi >= 0 && bt <= blockRayDist(e0, world.raycast(e0.x, e0.y, e0.z, d0.x, d0.y, d0.z, 6.f))) {
            if (bi == riding) dismountBalloon();
            else if (riding < 0) mountBalloon(bi);
            return;
        }
    }
    if (attack && tryAttack()) return;  // ein Tier im Visier: schlagen (Touch; am Controller greift RT an)
    {   // Angel in der Hand: auswerfen bzw. einholen
        const Stack& sel = inv.slots[selected];
        if (!sel.empty() && sel.type == FISHING_ROD) {
            if (fishing) { if (clockT - fishCastT > 0.4) reelIn(); return; }
            if (castRod()) {
                fishing = true;
                fishSlot = selected;
                fishCastT = clockT;
                fishCatchAt = clockT + 5.0 + 5.0 * frand();
                splash(bobber.x, bobber.y + 0.1f, bobber.z, 5);
                sfx.playFx(FX_CLICK, 0.4f);
                swingPh = 0.f;
                return;
            }
            // kein Wasser im Blick: normal weiter (z. B. Werkbank öffnen)
        }
    }
    // ab 1.87 legt Antippen den Chitinverband nicht mehr an (Knopf VERBINDEN, siehe startEat)
    V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
    RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
    if (!inv.slots[selected].empty() && (isBucket(inv.slots[selected].type) || isX(inv.slots[selected], XI_SUD_BUCKET))) {  // ab 1.69 Eimer: Quelle aufnehmen bzw. ausgießen (ab 1.81 auch Schwefelsud)
        const uint8_t t0 = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
        const bool ui = isCraftTable(t0) || isRecycler(t0) || t0 == FURNACE || t0 == FURNACE_LIT || t0 == POLY_B || t0 == CRUSHER_B || isChest(t0) || t0 == PHANTOM_CHEST || t0 == ANVIL || t0 == GRAVE || t0 == SAWTABLE_B;
        if (!ui && useBucket(h)) return;
    }
    if (isRaftStack(inv.slots[selected])) {  // ab 1.74 Floß: aufs Wasser im Blick (auch wenn der Grund zu tief ist); Werkbank & Co. öffnen sich weiter
        const uint8_t t0 = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
        const bool ui = isCraftTable(t0) || isRecycler(t0) || t0 == FURNACE || t0 == FURNACE_LIT || t0 == POLY_B || t0 == CRUSHER_B || isChest(t0) || t0 == PHANTOM_CHEST || t0 == ANVIL || t0 == GRAVE || t0 == SAWTABLE_B || isDoor(t0) || isSeat(t0);
        if (!ui && placeRaft(e, d)) return;
    }
    int bx, by, bz;
    if (!placeTarget(h, bx, by, bz)) return;
    uint8_t target = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
    if (isCraftTable(target)) { openScreen(1); gatherTableChests(h.x, h.y, h.z); openBook(); return; }  // ab 1.71 gleich die Liste (kein Gitter mehr)
    if (isChest(target) && roomChestLocked(h.x, h.y, h.z)) { openLock(h.x, h.y, h.z); return; }  // ab 2.06 verschlossen (ab 2.09 Silberschlüssel)
    if (const int mk = mpContKindAt(target); mk && mk != MC_GRAVE && mpBeforeOpen(mk, {h.x, h.y, h.z})) return;  // ab 2.03 Mehrspieler: erst fragen
    if (target == GRAVE && mpBeforeOpen(MC_GRAVE, {h.x, h.y, h.z})) return;
    if (isRecycler(target)) {
        recyclerKey = {h.x, h.y, h.z};
        recyclers[recyclerKey];  // legt ihn an, falls es ihn noch nicht gibt
        openScreen(8);
        return;
    }
    if (target == FURNACE || target == FURNACE_LIT) {
        furnaceKey = {h.x, h.y, h.z};
        furnaces[furnaceKey];  // legt den Ofen an, falls er noch nicht existiert
        openScreen(2);
        return;
    }
    if (target == CRUSHER_B) {  // ab 1.76 Zerkleinerer: Bildschirm wie der Ofen
        crushKey = {h.x, h.y, h.z};
        crushers[crushKey];
        openScreen(2);
        crushOpen = true;
        return;
    }
    if (target == POLY_B) {  // ab 1.73 Polymerisator: Bildschirm wie der Ofen
        polyKey = {h.x, h.y, h.z};
        polymers[polyKey];
        openScreen(2);
        polyOpen = true;
        return;
    }
    if (target == ANVIL) { openScreen(1); inv.anvilStation = true; gatherTableChests(h.x, h.y, h.z); openBook(); return; }  // ab 1.71 wie eine zweite Werkbank: gleich die Liste der Amboss-Rezepte
    if (target == GRAVE) {
        graveKey = {h.x, h.y, h.z};
        graves[graveKey];
        openScreen(6);
        return;
    }
    if (isDoor(target)) {  // Tür auf/zu (beide Hälften)
        const int ly = doorUpper(target) ? h.y - 1 : h.y;
        for (int yy = ly; yy <= ly + 1; ++yy) {
            const uint8_t d = world.get(h.x, yy, h.z);
            if (isDoor(d)) world.set(h.x, yy, h.z, makeDoor(doorFacing(d), !doorOpen(d), doorUpper(d), doorHingeB(d)), world.getMeta(h.x, yy, h.z));  // Holzart bleibt
        }
        sfx.playRec(doorOpen(target) ? REC_DOOR_CLOSE : REC_DOOR_OPEN, 0.75f);  // ab 1.95 eigenes Türgeräusch (vorher der Holz-Setzklang)
        needsSave = true;
        return;
    }
    if (isGate(target)) {  // ab 1.59 Zauntor auf/zu; es schwingt vom Spieler weg auf
        const int m = world.getMeta(h.x, h.y, h.z);
        int f = gateFacing(m);
        if (!gateOpen(m)) {
            const int look = stairFacing();
            if (gateAlongX(m)) f = (look == 0 || look == 2) ? look : (pos.z < h.z + 0.5f ? 2 : 0);
            else f = (look == 1 || look == 3) ? look : (pos.x < h.x + 0.5f ? 1 : 3);
        }
        world.set(h.x, h.y, h.z, FENCE_GATE, uint8_t(f | (gateOpen(m) ? 0 : 4)));
        sfx.play(SM_WOOD, SK_PLACE, 0.7f);
        needsSave = true;
        return;
    }
    if (isChest(target)) {
        ensureRoomLoot(h.x, h.y, h.z);  // ab 1.70 Truhe aus einem unterirdischen Raum: Beute beim ersten Öffnen
        chestKey = {h.x, h.y, h.z};
        chests[chestKey];  // legt die Truhe an, falls sie noch nicht existiert
        phantomOpen = false;
        openScreen(3);
        return;
    }
    if (target == PHANTOM_CHEST) {  // ab 1.54: gemeinsamer Inhalt aller Phantomtruhen
        phantomOpen = true;
        openScreen(3);
        return;
    }
    if (target == SAWTABLE_B) { openScreen(9); return; }  // ab 1.69 Sägetisch
    if (isSeat(target)) {  // ab 1.69: hinsetzen (Bank und Couch: jede Hälfte ist ein Platz)
        if (seated && seatX == h.x && seatY == h.y && seatZ == h.z) return;
        if (seated) seated = false;
        sitDown(h.x, h.y, h.z);
        return;
    }
    if (!inv.slots[selected].empty() && inv.slots[selected].type == SNOWBALL) {  // ab 1.72: Schneeball auf Erde -> Schnee-Erde
        if (h.hit && world.get(h.x, h.y, h.z) == DIRT) {
            world.set(h.x, h.y, h.z, SNOW);
            inv.consume(selected);
            sfx.play(SM_SNOW, SK_PLACE, 0.9f);
            swingPh = 0.f;
            needsSave = true;
        }
        return;
    }
    if (!inv.slots[selected].empty() && inv.slots[selected].type == FURNITURE) { placeFurniture(bx, by, bz); return; }  // ab 1.69
    if (!inv.slots[selected].empty() && (inv.slots[selected].type == GLASS_PANE ||
                                          (inv.slots[selected].type == PLASTIC && plasticForm(inv.slots[selected].dmg) == PF_PANE) ||
                                          isX(inv.slots[selected], XI_IRON_BARS))) {  // ab 1.69 freie Scheiben, ab 1.74 aus Kunststoff, ab 1.87 Metallgitter
        placePane(h, e, d, bx, by, bz);
        return;
    }
    if (inv.slots[selected].type == WOOD_DOOR && !inv.slots[selected].empty()) {  // Tür: zwei freie Zellen übereinander, fester Boden
        if (by < 1 || by + 1 >= CY) return;
        const uint8_t here = world.get(bx, by, bz), up = world.get(bx, by + 1, bz);
        if ((here != AIR && here != WATER) || (up != AIR && up != WATER) || !fullWall(world.get(bx, by - 1, bz))) return;
        if (overlapsBody(bx, by, bz) || overlapsBody(bx, by + 1, bz)) return;
        const int f = stairFacing();  // Tür sitzt an der Seite der Zelle, in die man schaut
        // ab 1.39: Scharnier zum Block daneben. Steht daneben eine Tür (Doppeltür), kommt das Scharnier auf die andere Seite.
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const int sa = (f + 1) % 4, sb = (f + 3) % 4;  // mögliche Scharnierseiten
        auto wallAt = [&](int d) { return fullWall(world.get(bx + DX[d], by, bz + DZ[d])) || fullWall(world.get(bx + DX[d], by + 1, bz + DZ[d])); };
        auto doorAt = [&](int d) { return isDoor(world.get(bx + DX[d], by, bz + DZ[d])); };
        bool hingeB = false;
        if (doorAt(sa) && !doorAt(sb)) hingeB = true;          // Nachbartür auf Seite A: Scharnier nach B
        else if (doorAt(sb) && !doorAt(sa)) hingeB = false;
        else if (wallAt(sb) && !wallAt(sa)) hingeB = true;     // nur auf Seite B ein Block: Scharnier dorthin
        const uint8_t dw = uint8_t(doorWoodOf(inv.slots[selected].dmg));  // ab 1.71: Holzart im Zustand beider Hälften
        world.set(bx, by, bz, makeDoor(f, false, false, hingeB), dw);
        world.set(bx, by + 1, bz, makeDoor(f, false, true, hingeB), dw);
        ++stats.placed; ++stats.placedBy[WOOD_DOOR];
        sfx.play(SM_WOOD, SK_PLACE, 0.9f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
        return;
    }
    if ((inv.slots[selected].type == GRASS_SEED || inv.slots[selected].type == RUBY_GRASS_SEED || inv.slots[selected].type == AZURE_GRASS_SEED ||
         inv.slots[selected].type == YELLOW_GRASS_SEED || isX(inv.slots[selected], XI_VIOLET_SEEDS) || isX(inv.slots[selected], XI_RUST_GRASS_SEED))  // ab 1.75 violette Grassamen, ab 1.90 Rostgrassamen
        && !inv.slots[selected].empty()) {  // ab 1.52 Grassamen: der angetippte Erdblock wird sofort zum Grasblock dieser Sorte
        if (!h.hit || target != DIRT || h.y + 1 >= CY) return;
        const uint8_t above = world.get(h.x, h.y + 1, h.z);
        if (above != AIR && !isCrossPlant(above) && !isTorch(above) && !isSaplingB(above) && !isCotton(above)) return;  // bedeckte Erde nicht
        const uint8_t st = inv.slots[selected].type;
        world.set(h.x, h.y, h.z, st == XITEM ? (inv.slots[selected].dmg == XI_RUST_GRASS_SEED ? RUST_GRASS : VIOLET_GRASS_B) : st == RUBY_GRASS_SEED ? RUBY_GRASS : st == AZURE_GRASS_SEED ? AZURE_GRASS : st == YELLOW_GRASS_SEED ? YELLOW_GRASS : uint8_t(GRASS),
                  uint8_t(st == GRASS_SEED ? GRASS_GREEN : 0));  // ab 1.85 gesätes grünes Gras bleibt grün
        spawnBreakParticles(h.x, h.y + 1, h.z, GRASS, 6);
        sfx.play(SM_GRASS, SK_PLACE, 0.8f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
        return;
    }
    if (inv.slots[selected].type == WILD_GRASS_SEED && !inv.slots[selected].empty()) {  // ab 1.62 Wildgras säen: auf jede Grassorte
        if (!h.hit) return;
        int gx = h.x, gy = h.y, gz = h.z;
        if (world.get(gx, gy, gz) == WILD_GRASS) return;
        if (!isGrassB(world.get(gx, gy, gz)) || gy + 1 >= CY || world.get(gx, gy + 1, gz) != AIR) return;
        world.set(gx, gy + 1, gz, WILD_GRASS);
        spawnBreakParticles(gx, gy + 1, gz, GRASS, 4);
        sfx.play(SM_GRASS, SK_PLACE, 0.7f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
        return;
    }
    if (vegSeedKind(inv.slots[selected]) >= 0) {  // ab 1.78 Gemüse säen: auf jede Erde und jedes Gras (Gras wird zu Erde)
        if (by < 1 || by >= CY) return;
        const uint8_t below = world.get(bx, by - 1, bz);
        if ((!isGrassB(below) && below != DIRT) || world.get(bx, by, bz) != AIR) return;
        if (isGrassB(below)) world.set(bx, by - 1, bz, DIRT);
        world.set(bx, by, bz, VEG_B, vegMeta(vegSeedKind(inv.slots[selected]), 0));
        saplings.push_back({bx, by, bz, vegStageTime()});
        sfx.play(SM_DIRT, SK_PLACE, 0.7f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
        return;
    }
    if (inv.slots[selected].type == COTTON_SEED && !inv.slots[selected].empty()) {  // Baumwolle säen: Spross auf Gras oder Erde
        if (by < 1 || by >= CY) return;
        const uint8_t below = world.get(bx, by - 1, bz);
        if ((!isGrassB(below) && below != DIRT) || world.get(bx, by, bz) != AIR) return;
        world.set(bx, by, bz, COTTON_SPROUT);
        saplings.push_back({bx, by, bz, 300.f});  // wächst nach 5 Minuten
        sfx.play(SM_DIRT, SK_PLACE, 0.7f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
        return;
    }
    if (inv.slots[selected].type == BALLOON && !inv.slots[selected].empty()) { placeBalloon(h); return; }  // ab 1.61
    // Hält die Hand keinen Block (leer, Werkzeug, Item), wird eine Fackel aus der Zweithand gesetzt
    // ab 1.70 Steinziegel, ab 1.72 Schneeziegel, ab 1.73 Polymerisator und Kunststoff (außer Granulat)
    auto blockStack = [](const Stack& q) { return isBlockType(q.type) || q.type == STONE_BRICKS_ITEM || q.type == SNOW_BRICKS_ITEM || q.type == POLYMERIZER_ITEM ||
                                                  (q.type == PLASTIC && plasticIsBlock(q.dmg)) || (q.type == XITEM && xitemBlock(q.dmg) != AIR); };  // ab 1.76 Zerkleinerer, ab 1.81 Basalt
    const bool fromOff = (inv.slots[selected].empty() || !blockStack(inv.slots[selected])) && inv.handLight();
    Stack& st = fromOff ? inv.offhand : inv.slots[selected];
    if (st.empty() || !blockStack(st)) return;  // leer oder kein Block (z.B. Werkzeug)
    if (by >= 0 && by < CY && world.get(bx, by, bz) == WILD_GRASS) world.set(bx, by, bz, AIR);  // ab 1.62: Wildgras weicht dem Block
    if (by < 0 || by >= CY) return;
    const bool overlap = overlapsBody(bx, by, bz);
    uint8_t place = isVoltOreStack(st) ? uint8_t(VOLTARITE_ORE) : (st.type == STONE_BRICKS_ITEM ? STONE_BRICKS_B : (st.type == SNOW_BRICKS_ITEM ? SNOW_BRICKS_B : st.type)), meta = 0;  // ab 1.68 Voltariterz, ab 1.70 Steinziegel
    // ab 1.73 Kunststoff: Block, Stufe (zweites Material der Goldholzstufe) und Treppe (der Goldholztreppe), Farbe in Bit 4-7
    bool plAlt = false;
    int colorBits = 0;
    if (st.type == PLASTIC) {
        const int f = plasticForm(st.dmg);
        colorBits = plasticColor(st.dmg) << 4;
        place = f == PF_BLOCK ? PLASTIC_B : (f == PF_LAMP ? PLAMP_B : (f == PF_GLASS ? DGLASS_B : (f == PF_SLAB ? uint8_t(GOLD_PLANK_SLAB) : uint8_t(GOLD_STAIRS))));
        plAlt = f == PF_SLAB || f == PF_STAIRS;
        if (f == PF_BLOCK || f == PF_LAMP || f == PF_GLASS) meta = uint8_t(colorBits);  // ab 1.74 auch die Lampen, ab 1.75 Buntglas
    }
    if (st.type == POLYMERIZER_ITEM) { place = POLY_B; meta = uint8_t((stairFacing() + 2) % 4); }  // Vorderseite zum Spieler
    if (isX(st, XI_CRUSHER)) { place = CRUSHER_B; meta = uint8_t((stairFacing() + 2) % 4); }       // ab 1.76 ebenso
    else if (st.type == XITEM && xitemBlock(st.dmg) != AIR) place = xitemBlock(st.dmg);           // ab 1.81 Basalt, Basaltziegel, Schwefelkristall
    if (st.type == XITEM && isGlassShapeX(st.dmg) && glassShapeColor(st.dmg) >= 0) {             // ab 1.93 Buntglastreppe/-stufe: zweites Material mit Farbe
        plAlt = true; colorBits = glassShapeColor(st.dmg) << 4;
    }
    if (st.type == XITEM && isRhodoShapeX(st.dmg)) {  // ab 2.33 Rhodochrosit: eigenes Material im oberen Halbbyte
        plAlt = st.dmg == XI_RHODO_STAIRS; colorBits = RHODO_NIBBLE;
    }
    if (isStairs(place)) {
        meta = uint8_t(stairFacing() | (((st.dmg == 1 && st.type != PLASTIC) || plAlt) && stairAltMat(place) != AIR ? STAIR_ALT_BIT : 0) | colorBits);
        // ab 1.73 umgedreht: an die Unterseite eines Blocks oder in die obere Hälfte einer Seitenfläche gesetzt
        if (h.hit && (h.ny < 0 || (h.ny == 0 && h.fy > 0.5f))) meta = uint8_t(meta | STAIR_UP_BIT);
    }  // hohe Seite zeigt in Blickrichtung (ab 1.53 im Blockzustand); ab 1.67 Bit 2: zweites Material
    if (isLog(place)) meta = uint8_t((h.hit ? (h.nx != 0 ? 1 : (h.nz != 0 ? 2 : 0)) : 0) | LOG_PLACED_BIT);  // ab 1.56: Stamm liegt quer zur angetippten Seite; ab 1.73 als gesetzt markiert
    if (isSlab(place)) {  // ab 1.53 Stufe: liegt an der angetippten Seite; zwei passende Hälften ergeben einen ganzen Block
        int side = 0;
        if (h.hit) side = h.ny > 0 ? 0 : h.ny < 0 ? 1 : h.nx > 0 ? 5 : h.nx < 0 ? 3 : h.nz > 0 ? 2 : 4;
        static const int OPEN[6][3] = {{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}};  // offene Seite je Lage
        static const int OPP[6] = {1, 0, 4, 5, 2, 3};
        int mx = 0, my = 0, mz = 0;
        bool merge = false;
        const int altBit = (((st.dmg == 1 && st.type != PLASTIC) || plAlt) && slabAltMat(place) != AIR) ? SLAB_ALT_BIT : 0;  // ab 1.70 zweites Material (Steinziegelstufe)
        if (h.hit && world.get(h.x, h.y, h.z) == place && (world.getMeta(h.x, h.y, h.z) & (SLAB_ALT_BIT | 0xF0)) == (altBit | colorBits)) {  // angetippte Stufe gleicher Art (ab 1.73 und Farbe), auf ihrer offenen Seite
            const int o = (world.getMeta(h.x, h.y, h.z) & 7) % 6;
            if (OPEN[o][0] == h.nx && OPEN[o][1] == h.ny && OPEN[o][2] == h.nz) { merge = true; mx = h.x; my = h.y; mz = h.z; }
        }
        if (!merge && world.get(bx, by, bz) == place && world.getMeta(bx, by, bz) == (OPP[side] | altBit | colorBits)) { merge = true; mx = bx; my = by; mz = bz; }
        if (merge) {
            if (overlapsBody(mx, my, mz)) return;
            world.set(mx, my, mz, shapeMatM(place, altBit | colorBits), uint8_t((shapeMatM(place, altBit | colorBits) == PLASTIC_B || shapeMatM(place, altBit | colorBits) == DGLASS_B) ? colorBits : 0));  // ab 1.73 Kunststoff behält die Farbe (ab 1.93 auch Buntglas)
            ++stats.placed; ++stats.placedBy[place];
            swingPh = 0.f;
            sfx.play(soundMat(shapeMatM(place, altBit | colorBits)), SK_PLACE, 0.9f);
            if (fromOff) { if (--inv.offhand.count == 0) inv.offhand = Stack(); } else inv.consume(selected);
            needsSave = true;
            return;
        }
        meta = uint8_t(side | altBit | colorBits);
    }
    if (place == CRAFTING_TABLE || place == RECYCLER) meta = uint8_t(1 + (stairFacing() + 2) % 4);  // Vorderseite zum Spieler (ab 1.60 im Zustand)
    else if (place == CHEST) place = uint8_t(CHEST_DIR + (stairFacing() + 2) % 4);  // ab 1.41: Schloss zum Spieler
    else if (place == PHANTOM_CHEST) meta = uint8_t((stairFacing() + 2) % 4);   // ab 1.54: Vorderseite zum Spieler (Zustand)
    else if (place == FENCE_GATE) meta = uint8_t(stairFacing());                // ab 1.59: Platte quer zur Blickrichtung
    else if (place == GLASS_PANE) meta = uint8_t((stairFacing() & 1) ? 1 : 0);  // Scheibe quer zur Blickrichtung
    if (st.type == LADDER) {  // Leiter: nur an die Seite eines ganzen Blocks; die Zelle muss frei sein (oder Wasser)
        if (!h.hit || h.ny != 0 || (h.nx == 0 && h.nz == 0)) return;
        if (!fullWall(world.get(h.x, h.y, h.z))) return;
        const uint8_t here = world.get(bx, by, bz);
        if (here != AIR && here != WATER) return;
        const int wdx = -h.nx, wdz = -h.nz;  // Richtung zur Wand
        place = uint8_t(LADDER + (wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3))));
    } else if (isSaplingB(st.type)) {  // Setzling: freier Platz, Gras oder Erde darunter (Palme auch Sand, Nadelholz auch Schnee)
        const uint8_t below = world.get(bx, by - 1, bz);
        if (!saplingSoil(st.type, below) || world.get(bx, by, bz) != AIR) return;
    } else if (place == SULFUR_CRYSTAL_B) {  // ab 1.82 Schwefelkristall: auf dem Boden, an der Decke oder an einer Wand
        if (world.get(bx, by, bz) != AIR || !h.hit || !fullWall(world.get(h.x, h.y, h.z))) return;
        if (h.ny > 0) meta = 0;
        else if (h.ny < 0) meta = 1;
        else { const int wdx = -h.nx, wdz = -h.nz; meta = uint8_t(2 + (wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3)))); }
    } else if (st.type == TORCH || st.type == PHANTOM_TORCH || place == SULFUR_TORCH_B) {
        if (world.get(bx, by, bz) != AIR) return;
        if (h.hit && h.ny == 0 && (h.nx != 0 || h.nz != 0) && fullWall(world.get(h.x, h.y, h.z))) {
            // Seite eines ganzen Blocks angetippt: Fackel schräg an die Wand
            const int wdx = -h.nx, wdz = -h.nz;  // Richtung zur Wand
            const int wd = wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3));
            if (st.type == TORCH) place = uint8_t(TORCH_N + wd);
            else meta = uint8_t(1 + wd);  // Phantomfackel (ab 1.54), Schwefelfackel (ab 1.82): Wand im Blockzustand
        } else {  // sonst stehend: fester Boden darunter
            uint8_t below = world.get(bx, by - 1, bz);
            bool ground = below != AIR && !isLiquid(below) && !isTorch(below) && !isLeaves(below) && (!isFurniture(below) || furnTop(below));  // ab 1.69: auf Tisch und Kommode
            if (!ground) return;
        }
    } else if (overlap) {
        return;
    }
    {   // ab 1.53: nur in freie Zellen (oder Wasser/Lava). Der Strahl kann durch die leere Hälfte einer Stufe gehen;
        // dann darf die Stufe dahinter nicht überschrieben werden
        const uint8_t here = world.get(bx, by, bz);
        if (here != AIR && !isLiquid(here)) return;
    }
    if (place == GRASS) meta = GRASS_GREEN;  // ab 1.85: gesetzter Grasblock bleibt grün, auch im Rubin- und Azurwald
    world.set(bx, by, bz, place, meta);  // ersetzt auch Wasser oder Lava in dieser Zelle
    ++stats.placed; ++stats.placedBy[st.type];
    if (place == RESPAWN_CORE) respawnCores.push_back({bx, by, bz});
    swingPh = 0.f;  // Hand macht eine Bewegung
    sfx.play(soundMatM(place, meta), SK_PLACE, 0.9f);  // ab 1.73 mit zweitem Material
    if (st.type == FURNACE) furnaces[std::array<int, 3>{bx, by, bz}] = Furnace();
    if (place == POLY_B) polymers[std::array<int, 3>{bx, by, bz}] = Furnace();  // ab 1.73
    if (place == CRUSHER_B) crushers[std::array<int, 3>{bx, by, bz}] = Furnace();  // ab 1.76
    if (st.type == CHEST) chests[std::array<int, 3>{bx, by, bz}] = Chest();
    if (st.type == RECYCLER) recyclers[std::array<int, 3>{bx, by, bz}] = Recycler();
    if (isSaplingB(st.type)) plantSapling(bx, by, bz);
    if (fromOff) { if (--inv.offhand.count == 0) inv.offhand = Stack(); }  // keine unendlichen Ressourcen
    else inv.consume(selected);
    needsSave = true;
}

// fertig erzeugte Chunks aus den Erzeuger-Threads einhängen (ohne Grafik: geht auch, wenn die App im Hintergrund ist)
void Game::takeGenerated() {
    // ab 2.08: höchstens 2 Chunks je Bild einhängen (jeder kostet einen Durchgang durch alle Blöcke, siehe wakeFluids);
    // beim Sprinten kommen etwa 6 neue Chunks je Sekunde, das reicht bei 30 Bildern noch zehnfach
    GenResult gr;
    int budget = mode == Mode::PLAY ? TAKE_PER_FRAME : 1 << 30;  // beim Laden einer Welt ohne Grenze
    while (budget-- > 0 && workers.popGen(gr)) {
        if (gr.epoch != genEpoch || !gr.chunk) continue;
        const int gcx = gr.chunk->cx, gcz = gr.chunk->cz;
        pendingGen.erase(ckey(gcx, gcz));
        if (gr.fromCache) ++lodRawHits;
        if (world.insertGenerated(std::move(gr.chunk)) && lodWasActive && gr.sum) {  // ab 2.00 Zusammenfassung aus dem Erzeuger-Thread
            const Chunk* c = world.find(gcx, gcz);
            if (c && !c->edited) lodStore->put(gcx, gcz, gr.sum);
        }
    }
}

void Game::stream() {
    int pcx, pcz;
    playerChunk(pcx, pcz);
    const double tStart = now();
    if (now() - lastUnloadT > 3.0) {  // alle 3 s: unveränderte Chunks weit außerhalb der Sichtweite freigeben
        lastUnloadT = now();
        if (mpRole == MP_HOST && !mpPeers.empty()) world.unloadFar(pcx, pcz, fullR() + 3, [&](int cx, int cz) { return mpChunkNearPeer(cx, cz, MOB_CHUNKS + 2); });  // ab 2.03
        else world.unloadFar(pcx, pcz, fullR() + 3);
    }
    takeGenerated();  // 1. fertig erzeugte Chunks übernehmen (schnell: nur einhängen)
    {   // 2. fertige Meshes hochladen: Änderungen durch den Spieler immer sofort, sonst höchstens etwa 4 ms pro Bild
        MeshResult mr;
        auto take = [&](MeshResult& r, bool editJob) {
            if (r.epoch != genEpoch) return;
            const int64_t k = ckey(r.cx, r.cz);
            if (editJob) pendingEdit.erase(k); else pendingMesh.erase(k);
            if (!world.find(r.cx, r.cz) || !inMeshRange(r.cx - pcx, r.cz - pcz)) return;
            auto it = gpu.find(k);
            if (it == gpu.end() && r.mesh.mask != 0xFF) return;  // Teil-Mesh ohne vorhandenes Mesh: nichts zu ersetzen
            GpuChunk& g = gpu[k];
            upload(g, r.packed, r.mesh.vis, r.cx, r.cz, r.seq);  // je Abschnitt nur, wenn neuer (ab 2.08 schon gepackt)
#ifdef DVH_OKTA
            if (r.mesh.mask == 0xFF) g.okta = r.okta;  // (Teil-Meshes werden in der Bauart des vorhandenen gebaut)
#endif
            mapPending.insert(k);  // ab 1.56: erkundet -> auf die Karte (ab 1.66 gesammelt, siehe flushMap)
            if (g.born < 0) g.born = now();
        };
        while (workers.edit.pop(mr)) {
            if (mr.epoch != genEpoch) continue;
            pendingEdit.erase(ckey(mr.cx, mr.cz));
            if (heldEdits.empty()) heldEditsT = now();
            heldEdits.push_back(std::move(mr));
        }
        if (!heldEdits.empty() && (pendingEdit.empty() || now() - heldEditsT > 0.12)) {  // alle zusammen hochladen (ab 1.80 nur noch 1-2 Chunks: kürzer warten)
            for (auto& r : heldEdits) take(r, true);
            heldEdits.clear();
        }
        const double upMax = mode == Mode::LOADING ? 0.012 : 0.004;  // ab 2.33 beim Laden mehr je Bild
        while (now() - tStart < upMax && (workers.mesh.pop(mr) || workers.mesh2.pop(mr))) take(mr, false);
    }
    flushMap(mapOpen ? SIZE_MAX : 2);  // ab 1.66: Karte bei Bedarf
    // 3. Aufträge vergeben, nächste Chunks zuerst (wenige gleichzeitig, damit beim Laufen die Nähe Vorrang behält)
    size_t genFlight = workers.genInFlight(), meshFlight = workers.meshInFlight();
    const size_t MESH_MAX = 6;  // ab 1.65: zwei Mesh-Threads, ab 1.66 zwei Erzeuger-Threads (GEN_MAX ab 2.04 als Konstante der Klasse)
    int scanBudget = 1;
    const int vr2 = fullR() * fullR() + fullR();
    auto inView = [&](int cx, int cz) { const int dx = cx - pcx, dz = cz - pcz; return dx * dx + dz * dz <= vr2; };
    updateLoadOrder();  // ab 1.66: in Blickrichtung zuerst
    if (!world.editLog.empty()) {  // ab 1.80: Chunks der letzten Spieler-Änderungen (mit Nachbar, wenn am Rand)
        if (now() - editChunksT > 0.5) editChunks.clear();
        editChunksT = now();
        for (const auto& e : world.editLog) {
            const int ecx = World::floorDiv(e[0], CX), ecz = World::floorDiv(e[1], CZ), elx = e[0] - ecx * CX, elz = e[1] - ecz * CZ;
            editChunks.insert(ckey(ecx, ecz));
            if (elx == 0) editChunks.insert(ckey(ecx - 1, ecz));
            if (elx == CX - 1) editChunks.insert(ckey(ecx + 1, ecz));
            if (elz == 0) editChunks.insert(ckey(ecx, ecz - 1));
            if (elz == CZ - 1) editChunks.insert(ckey(ecx, ecz + 1));
        }
        world.editLog.clear();
        // diese zuerst vergeben (der Vorrang-Thread arbeitet der Reihe nach)
        std::stable_partition(loadOrder.begin(), loadOrder.end(), [&](const std::pair<int, int>& o) { return editChunks.count(ckey(pcx + o.first, pcz + o.second)) != 0; });
        loadOrderYaw = 1e9f;  // Reihenfolge beim nächsten Mal wieder nach Blickrichtung
    }
    mpStreamPeers(genFlight);  // ab 2.03 Umgebung der Mitspieler
    int remeshBudget = 3;  // ab 1.66: höchstens 3 Neubauten schon vorhandener Chunks je Bild (Spieler-Änderungen ausgenommen)
    for (auto& o : loadOrder) {
        const int cx = pcx + o.first, cz = pcz + o.second;
        const int64_t k = ckey(cx, cz);
        Chunk* cp = world.findMut(cx, cz);
        if (!cp) {
            if (!pendingGen.count(k) && genFlight < GEN_MAX) {
                const int sv = world.sdVerFor(cx, cz);  // ab 1.85: Stand der Schwefeltiefe für diesen Chunk
                GenJob gj{cx, cz, world.seed(), genEpoch, world.terrain(), sv, world.worldMode()};
                if (lodWasActive && lodGenEpochSeen == genEpoch) {  // (ab 2.35 nie aus der vorigen Welt: lodUpdate leert den Speicher erst nach dieser Schleife)  // ab 2.00: vom LOD schon erzeugte Chunks nur auspacken; Zusammenfassung im Erzeuger-Thread
                    lodRaw->take(cx, cz, gj.cached);
                    if (lodColors && lodColors->ready) gj.lodColors = lodColors;
                }
                workers.pushGen(std::move(gj));
                world.noteSdVer(cx, cz, sv);
                pendingGen.insert(k);
                ++genFlight;
            }
            continue;
        }
        Chunk& c = *cp;
        if (mpRole != MP_CLIENT && !spawnedChunks.count(k) && std::abs(o.first) <= MOB_CHUNKS && std::abs(o.second) <= MOB_CHUNKS) {
            // erster Besuch (ab 1.35 erst, wenn der Chunk höchstens 4 Chunks entfernt ist): mit 10 % Wahrscheinlichkeit eine Gruppe Tiere
            spawnedChunks.insert(k);
            if (mrnd() < 0.10f) spawnPack(cx, cz);
        }
        if (c.edited && scanBudget > 0 && !leafScanned.count(k)) {  // z.B. nach dem Laden: Laub ohne Stamm aufspüren
            bool all = true;
            for (int ddx = -1; ddx <= 1 && all; ++ddx)
                for (int ddz = -1; ddz <= 1; ++ddz)
                    if (!world.find(cx + ddx, cz + ddz)) { all = false; break; }
            if (all) {
                leafScanned.insert(k);
                --scanBudget;
                scheduleOrphansIn(cx * CX, 0, cz * CZ, cx * CX + CX - 1, CY - 1, cz * CZ + CZ - 1);
            }
        }
        auto it = gpu.find(k);
        const bool hasMesh = it != gpu.end();
#ifdef DVH_OKTA
        // Stumpfhollow: nahe Chunks aus Oktaedern, ferne aus Würfeln. Wechselt ein Chunk die Seite (mit einem Chunk Spielraum,
        // damit er an der Grenze nicht ständig neu gebaut wird), wird er ganz neu gebaut.
        const bool oktaCur = hasMesh && it->second.okta != 0;
        const int oktaD = std::max(std::abs(cx - pcx), std::abs(cz - pcz)), oktaR = g_oktaR.load(std::memory_order_relaxed);
        const bool oktaNew = oktaD < (oktaCur ? oktaR + 1 : oktaR) && oktaR > 0;
        if (hasMesh && oktaNew != oktaCur && !pendingMesh.count(k) && !pendingEdit.count(k)) { c.dirty = true; c.dirtyMask = 0; }
#endif
        if (hasMesh && !c.dirty) continue;
        const bool near = std::abs(cx - pcx) <= 1 && std::abs(cz - pcz) <= 1;
        // Änderungen direkt beim Spieler (Abbauen, Setzen): ab 1.65 nicht mehr im Haupt-Thread, sondern im eigenen Vorrang-Thread,
        // und nur die betroffenen Höhenabschnitte (Ergebnis nach 1-2 Bildern). Wachstum, Laubzerfall usw. laufen wie bisher im
        // normalen Mesh-Thread.
        // ab 1.80: über den Vorrang-Thread nur noch der Chunk mit dem geänderten Block und, liegt der Block am Rand, der Nachbar
        // auf dieser Seite (sonst ein Loch zum Durchsehen). Die übrigen Nachbarn (nur Licht) laufen über den normalen Weg und
        // werden über mehrere Bilder verteilt hochgeladen.
        if (hasMesh && near && now() - lastEditT < 0.5 && editChunks.count(k)) {
            if (pendingEdit.count(k)) continue;  // läuft gerade; danach gleich noch einmal (dirty bleibt)
            const uint8_t mask = c.dirtyMask ? c.dirtyMask : uint8_t(0xFF);
            MeshJob j{cx, cz, genEpoch, ++meshSeq, MeshSource::snapshot(world, cx, cz, &snapCache), mask};
#ifdef DVH_OKTA
            j.okta = oktaCur ? 1 : 0;  // in der Bauart des vorhandenen Meshes (ein Wechsel kommt danach über den normalen Weg)
#endif
            workers.edit.push(std::move(j));
            pendingEdit.insert(k);
            c.dirty = false; c.dirtyMask = 0;
            continue;
        }
        if (pendingMesh.count(k)) continue;  // läuft schon; ist er inzwischen wieder geändert, kommt er danach erneut dran
        if (!hasMesh) {  // erstes Mesh erst, wenn alle 8 Nachbarn im Sichtkreis da sind (ab 1.54 auch die schrägen: Licht)
            bool wait = false;
            for (int ddx = -1; ddx <= 1 && !wait; ++ddx)
                for (int ddz = -1; ddz <= 1; ++ddz)
                    if ((ddx || ddz) && !world.find(cx + ddx, cz + ddz) && inView(cx + ddx, cz + ddz)) { wait = true; break; }
            if (wait) continue;
        }
        if (meshFlight >= MESH_MAX) continue;
        if (hasMesh && !remeshSettled(k, c)) continue;  // ab 1.66: Änderungen bündeln
        if (hasMesh && remeshBudget <= 0) continue;
        if (hasMesh) { --remeshBudget; remeshWait.erase(k); }
#ifdef DVH_OKTA
        const uint8_t mask = hasMesh && c.dirtyMask && oktaNew == oktaCur ? c.dirtyMask : uint8_t(0xFF);
        {
            MeshJob oj{cx, cz, genEpoch, ++meshSeq, MeshSource::snapshot(world, cx, cz, &snapCache), mask};
            oj.okta = oktaNew ? 1 : 0;
            workers.pushMesh(std::move(oj));
        }
#else
        const uint8_t mask = hasMesh && c.dirtyMask ? c.dirtyMask : uint8_t(0xFF);  // ab 1.65: nur geänderte Abschnitte
        workers.pushMesh(MeshJob{cx, cz, genEpoch, ++meshSeq, MeshSource::snapshot(world, cx, cz, &snapCache), mask});
#endif
        pendingMesh.insert(k);
        ++meshFlight;
        c.dirty = false; c.dirtyMask = 0;
    }
    if (remeshWait.size() > 512) remeshWait.clear();  // (Reste entladener Chunks)
    for (auto it = gpu.begin(); it != gpu.end();) {  // weit entfernte Meshes freigeben
        int cx = (int)(it->first >> 32), cz = (int)(uint32_t)(it->first & 0xffffffffu);
        if (!inMeshRange(cx - pcx, cz - pcz) && (!lodWasActive || it->second.realA <= 0.f)) {  // ab 1.97 kreisförmig; ab 1.99 erst nach dem Überblenden
            freeChunk(it->second);
            shadowUnload(cx, cz);  // ab 2.13
            rtDirty(cx, cz);       // ab 2.19
            it = gpu.erase(it);
        } else {
            ++it;
        }
    }
    const double tl0 = now();
    lodUpdate();  // ab 1.99 Detailstufen
    perfLodAcc += now() - tl0;  // ab 2.00 Messanzeige
}

// ab 1.72 Wetter: Zeitplan, Höhen der Spalten (kein Regen unter Dächern), Geräusche (Regen, Sandsturm; Schnee und Asche still)
int Game::weatherHere() const {
    if (noclip || pos.y < 0.f || inSulfurNow()) return -1;  // ab 1.81 in der Schwefeltiefe kein Wetter
    return weather::kindForBiome(int(world.biomeAt(int(std::floor(pos.x)), int(std::floor(pos.z)))));
}

float Game::caveEnclosure() const {
    const int hx = (int)std::floor(pos.x), hy = (int)std::floor(pos.y + EYE_H), hz = (int)std::floor(pos.z);
    if (hy <= 1 || hy >= CY - 2) return 0.f;
    static const int OFF[5][2] = {{0, 0}, {3, 0}, {-3, 0}, {0, 3}, {0, -3}};
    int covered = 0;
    for (const auto& o : OFF) {
        const int x = hx + o[0], z = hz + o[1];
        if (!world.loaded(x, z)) continue;
        for (int y = hy + 1; y <= std::min(CY - 1, hy + 28); ++y) {
            const uint8_t b = world.get(x, y, z);
            if (blocksLight(b) || isLiquid(b)) { ++covered; break; }
        }
    }
    if (covered < 4) return 0.f;
    // ab 1.77 nur in Höhlen, nicht unter einem Überhang oder Dach an der Oberfläche: ist ringsum (bis 16 Blöcke) irgendwo
    // auf Kopfhöhe freier Himmel, gibt es keinen Hall; liegt die Oberfläche ringsum überall hoch über dem Kopf, voller Hall
    static const int DIR[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    int deep = 0, n = 0;
    for (const auto& d : DIR)
        for (int r : {4, 8, 12, 16}) {
            const int x = hx + d[0] * r, z = hz + d[1] * r;
            if (!world.loaded(x, z)) continue;
            const int sh = world.surfaceHeight(x, z);
            ++n;
            if (sh <= hy + 1) return 0.f;   // dort reicht der Himmel bis auf Kopfhöhe herab: kein Hall
            if (sh >= hy + 6) ++deep;
        }
    if (n == 0) return 0.f;
    const int surf = world.surfaceHeight(hx, hz);
    const float depth = std::max(0.f, std::min(1.f, float(surf - hy - 2) / 8.f));
    const float closed = float(deep) / float(n);
    return depth * closed * (covered == 5 ? 1.f : 0.6f);
}

void Game::updateWeather(float dt) {
    wx.update(dt, weatherMode, weatherHere(), daynight::daylightAt(worldTime));  // ab 1.73: Sandsturm nur am Tag
    float any = 0.f;
    for (int k = 0; k < weather::KINDS; ++k) any = std::max(any, wx.local[k]);
    const int px = int(std::floor(pos.x)), pz = int(std::floor(pos.z));
    if (any > 0.f || wx.level[0] + wx.level[1] + wx.level[2] + wx.level[3] > 0.f)
        wxH.update(px, pz, [&](int x, int z) {  // ab 2.18 Wasseroberfläche zählt als Oberkante: Tropfen enden dort
            if (!world.loaded(x, z)) return 1 << 14;
            int h = world.surfaceHeight(x, z);
            while (h + 1 < CY && isLiquid(world.get(x, h + 1, z))) ++h;
            return h;
        }, 200);
    wxExposure = any > 0.f ? wxH.exposure(pos.x, pos.y + EYE_H, pos.z) : 0.f;
    {   // ab 2.18 mit dem Kopf unter Wasser (Lava, Erdöl, Sud) kein Regen- und Sturmgeräusch
        const uint8_t eb = world.get((int)std::floor(pos.x), (int)std::floor(pos.y + EYE_H), (int)std::floor(pos.z));
        if (eb == WATER || eb == OIL || eb == SUD || isLava(eb)) wxExposure = 0.f;
    }
    const float amb = sfx.cat[SoundSystem::SC_WEATHER];  // ab 1.73 eigener Regler (vorher Umgebung) und leiser
    sfx.mixer.setLoopTargetN(1, wx.local[weather::RAIN] * wxExposure * 0.36f * amb);
    sfx.mixer.setLoopTargetN(2, wx.local[weather::SAND] * wxExposure * 0.45f * amb);
}

void Game::updateAshSky(float dt) {
    if (inSulfurNow()) { ashSky = ashSkyTarget = 0.f; return; }  // ab 1.82: in der Schwefeltiefe kein grauer Aschehimmel
    if (clockT >= ashSkyNext || !ashSkyInit) {
        ashSkyNext = clockT + 0.3;
        const int x = (int)std::floor(pos.x), z = (int)std::floor(pos.z);
        ashSkyTarget = (2.f * world.ashSkyAt(x, z) + world.ashSkyAt(x + 24, z) + world.ashSkyAt(x - 24, z) +
                        world.ashSkyAt(x, z + 24) + world.ashSkyAt(x, z - 24)) / 6.f;
        if (!ashSkyInit) { ashSky = ashSkyTarget; ashSkyInit = true; }
    }
    ashSky += (ashSkyTarget - ashSky) * std::min(1.f, dt * 0.6f);
}
