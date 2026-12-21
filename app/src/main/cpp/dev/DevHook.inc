// Entwickler-Haken: nur in Entwickler-Builds (-DDVH_DEV, siehe tools/ im Projektordner), im normalen Spiel nicht enthalten.
// Wird innerhalb von struct Game eingebunden. Liest Befehle aus <Datenordner der App>/dev.cmd (eine Zeile je Befehl, die Datei
// wird danach gelöscht) und schreibt Messwerte mit dem Kennwort DVHDEV ins Protokoll (adb logcat). Damit lassen sich zwei
// Fassungen des Spiels auf demselben Gerät mit demselben Flug durch dieselbe Welt vergleichen.
//
//   start PLATZ SEED [BIOM]   Welt im Platz (0..9) öffnen; gibt es sie noch nicht, entsteht sie mit diesem Seed
//   menu                      zurück ins Hauptmenü
//   tp X Y Z | look GIER NEIGUNG (Grad) | time SEKUNDE | noclip 0/1
//   block X Y Z ID [ZUSTAND] | blockg X Z ID HOEHE (über dem Boden) | give ID (in die Hand) | cam 0/1/2 (Perspektive)
//   mob ART X Y Z             ein Tier hinstellen (ab 2.24, für Tests der Schatten und Spiegelungen)
//   key CODE 0/1              Taste der Tastatur loslassen bzw. drücken (ab 2.25; CODE = AKEYCODE_..., z. B. 51 = W)
//   hold 0/1                  an der Stelle schweben bleiben (ohne Noclip: Verdeckungsprüfung und Richtungsgruppen bleiben an)
//   fly VX VZ SEKUNDEN        mit fester Geschwindigkeit fliegen (Blöcke je Sekunde; schaltet hold ein)
//   set NAME WERT             view, lod, shadows, render, fps, perf, showperf, showfps, contrast, dynres, fov, daymode, weather, rt,
//                             facecull, occl (Richtungsgruppen bzw. Verdeckungsprüfung aus/an), remesh (alle Chunks neu bauen)
//                             ab 2.24: rt 2 = ULTRA; rtxgi, rtxshaft, rtxrefl, rtxcaust, rtxobj, rtxcloud, rtxrefr 0/1 (Teile der
//                             Stufe ULTRA einzeln), rtxgik, rtxshadowk, rtxshaftk N (Stärken in Hundertsteln)
//                             ab 2.26: rtxgin N (über so viele Bilder wird das zurückgeworfene Licht gemittelt)
//   vsync 0/1                 Bildausgabe ohne/mit Warten auf den Bildschirm (0 = so schnell wie möglich)
//   bench SEKUNDEN NAME       Bildzeiten und Aufrufe so lange sammeln und als eine Zeile ausgeben
//   stat                      Lage, Zahl der Chunks, Bildrate
//   shot DATEI                das nächste fertige Bild als BMP in diese Datei schreiben (ab 2.27; ganzer Pfad)
//   genhash SEED N            Prüfsumme über (2N)^2 erzeugte Chunks beider Welten (gleiche Welt bei anderer Übersetzung?)
//   genbench SEED N           Zeit für das Erzeugen und Meshen von (2N)^2 Chunks
struct DevBench {
    bool on = false;
    double tEnd = 0.0;
    std::string label;
    std::vector<float> dt, cpu;
    double sumUpd = 0.0, sumStr = 0.0, sumRen = 0.0, sumGpu = 0.0;
    long draws = 0, tris = 0, chunks = 0;
    int gpuN = 0;
    DevGl gl0;
} devB;
double devNextPoll = 0.0, devFlyEnd = 0.0, devStartT = 0.0;
float devFlyVx = 0.f, devFlyVz = 0.f;
bool devHold = false;
V3 devHoldPos{0.f, 0.f, 0.f};
bool devLoadPending = false, devViewPending = false, devGlLogged = false;
std::string devShotPath;  // ab 2.27: Befehl shot

static void devLog(const char* fmt, ...) {
    char b[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    __android_log_print(ANDROID_LOG_INFO, "DVHDEV", "%s", b);
}
static float devPct(std::vector<float>& v, float p) {
    if (v.empty()) return 0.f;
    const size_t k = std::min(v.size() - 1, size_t(p * float(v.size())));
    std::nth_element(v.begin(), v.begin() + long(k), v.end());
    return v[k];
}
int devViewChunks(int& total) {
    int pcx, pcz, done = 0;
    playerChunk(pcx, pcz);
    const int R = fullR();
    total = 0;
    for (int dx = -R; dx <= R; ++dx)
        for (int dz = -R; dz <= R; ++dz) {
            if (dx * dx + dz * dz > R * R + R) continue;
            ++total;
            if (gpu.count(ckey(pcx + dx, pcz + dz))) ++done;
        }
    return done;
}
static uint64_t devFnv(uint64_t h, const uint8_t* p, size_t n) {
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}
void devGenHash(uint32_t seed, int n) {
    for (int wm : {int(wgen::Gen::WM_OVERWORLD), int(wgen::Gen::WM_SULFUR)}) {
        wgen::Gen gen{int64_t(seed)};
        gen.setTerrain(wgen::Gen::TERRAIN_LATEST);
        gen.setWorldMode(wm);
        uint64_t h = 1469598103934665603ull;
        const double t0 = now();
        for (int a = -n; a < n; ++a)
            for (int b = -n; b < n; ++b) {
                // weit gestreut: viele Biome; die Schwefeltiefe liegt bei x ab 36864 (Chunk 2304)
                const int cx = a * 3 + (b & 1) + (wm == int(wgen::Gen::WM_SULFUR) ? 2304 + 256 : 0), cz = b * 3;
                Chunk c(cx, cz);
                gen.generate(cx, cz, c.raw(), c.biome.data(), c.rawMeta(), sulfur::SD_VER_LATEST);
                const Chunk& cc = c;
                h = devFnv(h, cc.raw(), Chunk::SIZE);
                h = devFnv(h, cc.rawMeta(), Chunk::SIZE);
                h = devFnv(h, cc.biome.data(), cc.biome.size());
            }
        devLog("GENHASH seed=%u mode=%d chunks=%d hash=%016llx ms=%.0f", seed, wm, 4 * n * n, (unsigned long long)h, (now() - t0) * 1000.0);
    }
}
void devGenBench(uint32_t seed, int n) {
    wgen::Gen gen{int64_t(seed)};
    gen.setTerrain(wgen::Gen::TERRAIN_LATEST);
    gen.setWorldMode(wgen::Gen::WM_OVERWORLD);
    std::map<std::pair<int, int>, std::shared_ptr<const Chunk>> cs;
    const double t0 = now();
    for (int cx = -n - 1; cx <= n; ++cx)
        for (int cz = -n - 1; cz <= n; ++cz) {
            auto c = std::make_shared<Chunk>(cx, cz);
            gen.generate(cx, cz, c->raw(), c->biome.data(), c->rawMeta(), sulfur::SD_VER_LATEST);
            c->compactMeta();
            c->scanLights();
            cs[{cx, cz}] = c;
        }
    const double t1 = now();
    size_t verts = 0;
    int meshed = 0;
    for (int cx = -n; cx < n; ++cx)
        for (int cz = -n; cz < n; ++cz) {
            MeshSource src;
            src.cx = cx; src.cz = cz;
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz) {
                    auto it = cs.find({cx + dx, cz + dz});
                    if (it != cs.end()) src.c[dx + 1][dz + 1] = it->second;
                }
            Mesh m;
            PackedChunk pc;
            buildMesh(src, *src.c[1][1], m, 0xFF);
            packMesh(m, cx, cz, pc);
            verts += m.vertices.size() + m.wvertices.size();
            ++meshed;
        }
    const double t2 = now();
    devLog("GENBENCH seed=%u gen_chunks=%d gen_ms_per_chunk=%.3f mesh_chunks=%d mesh_ms_per_chunk=%.3f verts=%zu", seed, int(cs.size()),
           (t1 - t0) * 1000.0 / double(cs.size()), meshed, (t2 - t1) * 1000.0 / double(std::max(1, meshed)), verts);
}
void devSet(const std::string& name, int v) {
    if (name == "view") viewR = std::max(VIEW_MIN, std::min(VIEW_MAX, v));
    else if (name == "lod") lodOn = v != 0;
    else if (name == "shadows") shadowsOn = v != 0;
    else if (name == "render") { renderPct = std::max(RENDER_MIN, std::min(100, v)); dynPct = renderPct; }
    else if (name == "fps") fpsLimit = std::max(FPS_MIN, std::min(FPS_MAX, v));
    else if (name == "perf") { perfLevel = std::max(0, std::min(2, v)); applyOptions(); world.markAllChunks(); }
    else if (name == "showperf") showPerf = v != 0;
    else if (name == "showfps") showFps = v != 0;
    else if (name == "contrast") contrastHigh = v != 0;
    else if (name == "dynres") { dynResOn = v != 0; dynPct = renderPct; }
    else if (name == "fov") fovDeg = std::max(FOV_MIN, std::min(FOV_MAX, v));
    else if (name == "daymode") dayMode = std::max(0, std::min(2, v));
    else if (name == "weather") weatherMode = std::max(0, std::min(2, v));
    else if (name == "facecull") faceCullOn = v != 0;
    else if (name == "occl") occlusionOn = v != 0;
    else if (name == "remesh") world.markAllChunks();
    else if (name == "shdefer") shdOn = v != 0;  // ab 2.20 Schattenbild an/aus (Vergleich mit dem Weg bis 2.19)
    else if (name == "refl") rtReflOff = v == 0;  // Spiegelungen an/aus (Messung)
    else if (name == "far") farOn = v != 0;        // ab 2.31 Spiegelungen der fernen Landschaft an/aus (Vergleich)
    else if (name == "farbuf") farBufOn = v != 0;  // ... das Fernbild an/aus (aus: jeder Bildpunkt des Wassers sucht selbst)
    else if (name == "rtclip") rtClipDev = float(v);  // ... die Blockdaten der Strahlen enden früher (0 = wie immer): Vergleich nah/fern
    else if (name == "waves") wavesOn = v != 0;  // ab 2.21 Wellen an/aus
#ifdef DVH_OKTA
    else if (name == "okta") g_oktaR = v;  // Stumpfhollow: so viele Chunk-Ringe um den Spieler aus Oktaedern (0 = alles Würfel)
#endif
    else if (name == "realwater") { world.setFiniteWater(v != 0); g_finiteWater = v != 0; world.markAllChunks(); }  // ab 2.20 Wasser mit Menge
#ifdef DVH_HAS_RT
    else if (name == "rt") setRtLevel(v);  // ab 2.24: 2 = ULTRA
    else if (name == "rtxgi") rtxGiOn = v != 0;        // ab 2.24 Teile der Stufe ULTRA einzeln (Tests, Messungen)
    else if (name == "rtxshaft") rtxShaftOn = v != 0;
    else if (name == "rtxrefl") rtxReflOn = v != 0;
    else if (name == "rtxcaust") rtxCaustOn = v != 0;
    else if (name == "rtxobj") rtxObjOn = v != 0;
    else if (name == "rtxcloud") rtxCloudOn = v != 0;
    else if (name == "rtxrefr") rtxRefrOn = v != 0;
    else if (name == "rtxgik") rtxGiK = float(v) * 0.01f;        // Stärken in Hundertsteln
    else if (name == "rtxgin") rtxGiN = float(v);                // ab 2.26: über so viele Bilder wird gemittelt
    else if (name == "atmo") fxGlowOn = fxFilmOn = fxLightOn = fxFogOn = v != 0;  // ab 2.28: GLUEHEN, FILMLOOK, LICHTFARBEN, NEBEL zusammen
    else if (name == "fxall") fxGlowOn = fxFilmOn = fxLightOn = fxFogOn = fxCloudsOn = fxWindOn = v != 0;  // ab 2.29: alle sechs Schalter des Reiters EFFEKTE
    else if (name == "glow") fxGlowOn = v != 0;                  // ... und einzeln
    else if (name == "film") fxFilmOn = v != 0;
    else if (name == "lightcol") fxLightOn = v != 0;
    else if (name == "fog") fxFogOn = v != 0;
    else if (name == "clouds") fxCloudsOn = v != 0;              // ab 2.29 WOLKEN: REALISTISCH
    else if (name == "wind") fxWindOn = v != 0;                  // ab 2.29 WIND
    else if (name == "windk") windK = float(v) * 0.01f;          // ... Stärke des Windes
    else if (name == "cloudden") atmoCloudDen = float(v) * 0.01f;  // ... Dichte der Wolken
    else if (name == "atmothr") atmoThr = float(v) * 0.01f;      // ... ab dieser Lichtmenge glüht es
    else if (name == "atmothrw") atmoThrW = float(v) * 0.01f;
    else if (name == "atmobloom") atmoBloomK = float(v) * 0.01f; // ... Stärke des Glühens
    else if (name == "atmoknee") atmoKnee = float(v) * 0.01f;    // ... ab hier läuft Helles weich aus
    else if (name == "atmosat") atmoSat = float(v) * 0.01f;      // ... Farbsättigung
    else if (name == "atmosun") atmoSunK = float(v) * 0.01f;     // ... Schein um Sonne und Mond
    else if (name == "atmoemit") atmoEmitK = float(v) * 0.01f;   // ... so viel stärker glüht Helles im Dunkeln
    else if (name == "atmolight") atmoLightK = float(v) * 0.01f; // ... Farbe des direkten Lichts und der Schatten
    else if (name == "atmofogk") atmoFogK = float(v) * 0.01f;    // ... Dichte des Nebels
    else if (name == "atmomist") atmoMistDev = v < 0 ? -1.f : float(v) * 0.01f;  // ... so neblig (0..100; -1 = nach Tageszeit und Wetter)
    else if (name == "rtxshadowk") rtxShadowK = float(v) * 0.01f;
    else if (name == "rtxshaftk") rtxShaftK = float(v) * 0.01f;
#endif
    else { devLog("SET unbekannt: %s", name.c_str()); return; }
    applyOptions();
    devLog("SET %s=%d", name.c_str(), v);
}
void devCmd(const std::string& line) {
    char a[64] = "", s1[64] = "";
    float f1 = 0.f, f2 = 0.f, f3 = 0.f;
    int i1 = 0, i2 = 0, i3 = -1;
    unsigned u1 = 0;
    if (std::sscanf(line.c_str(), "%63s", a) != 1) return;
    const std::string c = a;
    if (c == "start" && std::sscanf(line.c_str(), "%*s %d %u %d", &i1, &u1, &i3) >= 2) {
        if (i1 < 0 || i1 >= NUM_WORLDS) return;
        refreshSlots();
        pendingNew = !slotInfo[i1].exists; pendingSeedSet = true; pendingSeed = u1; pendingBiome = i3;
        devStartT = now(); devLoadPending = true; devViewPending = true;
        requestStart(i1);
        devLog("START slot=%d seed=%u existing=%d", i1, u1, slotInfo[i1].exists ? 1 : 0);
    } else if (c == "menu") { if (mode == Mode::PLAY) goMenu(); }
    else if (c == "tp" && std::sscanf(line.c_str(), "%*s %f %f %f", &f1, &f2, &f3) == 3) { pos = {f1, f2, f3}; devHoldPos = pos; vy = 0.f; fallPeak = f2; devViewPending = true; devStartT = now(); }
    else if (c == "hold" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) { devHold = i1 != 0; devHoldPos = pos; }
    else if (c == "dance" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) { if (i1 < 0) stopDance(); else startDance(i1); }  // ab 2.23 Tanz starten (-1: aufhören)
    else if (c == "look" && std::sscanf(line.c_str(), "%*s %f %f", &f1, &f2) == 2) { yaw = f1 * 3.14159265f / 180.f; pitch = f2 * 3.14159265f / 180.f; }
    else if (c == "time" && std::sscanf(line.c_str(), "%*s %f", &f1) == 1) worldTime = f1;
    else if (c == "noclip" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) noclip = i1 != 0;
    else if (c == "block" && std::sscanf(line.c_str(), "%*s %f %f %f %d %d", &f1, &f2, &f3, &i1, &i2) >= 4) {  // Block setzen (ID, Zustand)
        world.set(int(std::floor(f1)), int(std::floor(f2)), int(std::floor(f3)), uint8_t(i1), uint8_t(i2));
        lastEditT = now();
    } else if (c == "blockg" && std::sscanf(line.c_str(), "%*s %f %f %d %d", &f1, &f2, &i1, &i2) == 4) {  // ... i2 Blöcke über dem Boden der Spalte
        const int gx = int(std::floor(f1)), gz = int(std::floor(f2));
        int gy = world.surfaceHeight(gx, gz);
        while (gy > 0 && (isLeaves(world.get(gx, gy, gz)) || isLog(world.get(gx, gy, gz)) || world.get(gx, gy, gz) == AIR || isCrossPlant(world.get(gx, gy, gz)))) --gy;  // unter Bäumen: der Boden
        if (gy >= 0) { world.set(gx, gy + i2, gz, uint8_t(i1), 0); lastEditT = now(); }
        devLog("BLOCKG x=%d z=%d ground=%d", gx, gz, gy);
    } else if (c == "give" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) { inv.slots[selected] = Stack{uint8_t(i1), uint8_t(i1 ? 1 : 0), 0}; }  // in die gewählte Hand
    else if (c == "cam" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) camMode = std::max(0, std::min(2, i1));
    else if (c == "key" && std::sscanf(line.c_str(), "%*s %d %d", &i1, &i2) == 2) {  // ab 2.25 Taste drücken (1) bzw. loslassen (0): key AKEYCODE 0/1
        const bool used = keyEvent(i1, i2 != 0, false);
        devLog("KEY code=%d down=%d used=%d sel=%d inv=%d cam=%d dance=%d", i1, i2, used ? 1 : 0, selected, invOpen ? 1 : 0, camMode, danceId);
    }
    else if (c == "mob" && std::sscanf(line.c_str(), "%*s %d %f %f %f", &i1, &f1, &f2, &f3) == 4) {  // ab 2.24 ein Tier hinstellen (Tests): mob ART X Y Z
        Mob m;
        m.type = uint8_t(i1); m.x = f1; m.y = f2; m.z = f3;
        m.yaw = 0.8f; m.targetYaw = m.yaw; m.idleT = 600.f; m.rng = 12345u;
        mobs.push_back(m);
    }
    else if (c == "chest" && std::sscanf(line.c_str(), "%*s %f %f %f %d", &f1, &f2, &f3, &i1) >= 3) {  // Truhe setzen: 0 = mit Inhalt, 1 = verschlossene Truhe eines Raums
        const int x = int(std::floor(f1)), y = int(std::floor(f2)), z = int(std::floor(f3));
        world.set(x, y, z, CHEST, i1 == 1 ? uint8_t(wgen::Gen::ROOM_CHEST_META) : uint8_t(0));
        if (i1 != 1) { auto& ch = chests[{x, y, z}]; for (int k = 0; k < 6; ++k) ch.slots[k] = Stack{uint8_t(k % 2 ? COBBLE : PLANKS), uint8_t(5 + k), 0}; }
        devLog("CHEST x=%d y=%d z=%d locked=%d", x, y, z, i1 == 1 ? 1 : 0);
    } else if (c == "break" && std::sscanf(line.c_str(), "%*s %f %f %f", &f1, &f2, &f3) == 3) {  // Block abbauen wie der Spieler
        const int x = int(std::floor(f1)), y = int(std::floor(f2)), z = int(std::floor(f3));
        const size_t d0 = drops.size();
        const int b0 = world.get(x, y, z);
        breakBlock(x, y, z);
        devLog("BREAK block_before=%d block_after=%d new_drops=%d locked_now=%d", b0, int(world.get(x, y, z)), int(drops.size()) - int(d0), roomChestLocked(x, y, z) ? 1 : 0);
    } else if (c == "unlock" && std::sscanf(line.c_str(), "%*s %f %f %f", &f1, &f2, &f3) == 3) {  // was der Schlüssel an der Truhe bewirkt
        const int x = int(std::floor(f1)), y = int(std::floor(f2)), z = int(std::floor(f3));
        ensureRoomLoot(x, y, z);
        int filled = 0;
        auto it = chests.find({x, y, z});
        if (it != chests.end()) for (const Stack& st : it->second.slots) filled += st.empty() ? 0 : 1;
        devLog("UNLOCK block=%d meta=%d locked_now=%d slots_filled=%d", int(world.get(x, y, z)), int(world.getMeta(x, y, z)), roomChestLocked(x, y, z) ? 1 : 0, filled);
    }
    else if (c == "splash" && std::sscanf(line.c_str(), "%*s %f %f %f", &f1, &f2, &f3) == 3) rip.splash(f1, f2, f3, 1.2f);  // Stoß ins Wasser (x, z, Stärke)
    else if (c == "fly" && std::sscanf(line.c_str(), "%*s %f %f %f", &f1, &f2, &f3) == 3) { devFlyVx = f1; devFlyVz = f2; devFlyEnd = now() + double(f3); if (!devHold) { devHold = true; devHoldPos = pos; } }
    else if (c == "set" && std::sscanf(line.c_str(), "%*s %63s %d", s1, &i1) == 2) devSet(s1, i1);
    else if (c == "vsync" && std::sscanf(line.c_str(), "%*s %d", &i1) == 1) { eglSwapInterval(dpy, i1 ? 1 : 0); if (!i1) fpsLimit = FPS_MAX; devLog("VSYNC %d", i1); }
    else if (c == "bench" && std::sscanf(line.c_str(), "%*s %f %63s", &f1, s1) == 2) {
        devB = DevBench();
        devB.on = true; devB.tEnd = now() + double(f1); devB.label = s1; devB.gl0 = g_devGl;
    } else if (c == "shot" && line.size() > 5) { devShotPath = line.substr(5);
    } else if (c == "stat") {
        int tot = 0;
        const int done = devViewChunks(tot);
        devLog("STAT mode=%d pos=%.1f/%.1f/%.1f yaw=%.0f pitch=%.0f time=%.0f view=%d fullR=%d chunks=%d/%d gpu=%zu mobs=%zu fps=%.1f size=%dx%d",
               int(mode), double(pos.x), double(pos.y), double(pos.z), double(yaw * 180.f / 3.14159265f), double(pitch * 180.f / 3.14159265f),
               double(worldTime), viewR, fullR(), done, tot, gpu.size(), mobs.size(), double(perf.fps), W, H);
        devLog("WATER finite=%d pending=%zu", world.finiteWater() ? 1 : 0, world.waterPending());
#ifdef DVH_HAS_RT
        devLog("RTSTAT on=%d prog=%d now=%d uploads=%d materials_ver=%u lights=%d shd=%d/%d water_prog=%d", rtOn ? 1 : 0, rtProg ? 1 : 0, rtNow ? 1 : 0, rtUploads,
               rtMats.version, rtLightN, shdProg ? 1 : 0, shdNow ? 1 : 0, progWater ? 1 : 0);
        devLog("RTXSTAT level=%d prog=%d failed=%d now=%d shapes=%d groups=%d boxes=%d hist=%d q=%dx%d shaft=%.3f", rtLevel(), rtxProg ? 1 : 0, rtxFailed ? 1 : 0,
               rtxNow ? 1 : 0, rtShapes.next - 1, rtxObN, rtxObBoxes, rtxHistOk ? 1 : 0, rtxQW, rtxQH, double(rtxShaftNow));
        {   // ab 2.31 Fernkarte der Spiegelungen: Stand, dazu wie viele Texturen das Programm für das Wasser wirklich nutzt
            int smp = 0;
            if (progWater) {
                GLint n = 0;
                glGetProgramiv(progWater, GL_ACTIVE_UNIFORMS, &n);
                for (GLint i = 0; i < n; ++i) {
                    char nm[64]; GLint sz = 0; GLenum ty = 0;
                    glGetActiveUniform(progWater, GLuint(i), sizeof nm, nullptr, &sz, &ty, nm);
                    if (ty == GL_SAMPLER_2D || ty == GL_SAMPLER_3D || ty == GL_SAMPLER_2D_ARRAY || ty == GL_SAMPLER_CUBE) smp += sz;
                }
            }
            GLint fu = 0;
            glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &fu);
            // Einträge im Fenster, die gefüllt sind, aber einem anderen Chunk gehören (darf es nicht geben), und fehlende
            int stale = 0, missing = 0;
            if (!farSlots.empty()) {
                int pcx, pcz; playerChunk(pcx, pcz);
                for (int dz = -FAR_R; dz <= FAR_R; ++dz)
                    for (int dx = -FAR_R; dx <= FAR_R; ++dx) {
                        const size_t si = farSlotIdx(pcx + dx, pcz + dz);
                        const bool own = farSlots[si].cx == pcx + dx && farSlots[si].cz == pcz + dz;
                        if (farTop[si * 4] && !own) ++stale;
                        if (!farTop[si * 4] && std::max(std::abs(dx), std::abs(dz)) > FAR_SKIP) ++missing;
                    }
            }
            devLog("FARSTAT on=%d tex=%d shader_off=%d range=%.0f maxh=%.1f filled=%d uploads=%d sum_ms=%.2f water_samplers=%d/%d buf=%d %dx%d plane=%.1f water=%d stale=%d missing=%d", farOn ? 1 : 0, farTex ? 1 : 0,
                   farShaderOff ? 1 : 0, double(frFarP[2]), double(frFarP[3]), farFilled, farUploads, farSumMs, smp, int(fu), farBufNow ? 1 : 0, farBufW, farBufH, double(farPlaneY), farPlaneWater ? 1 : 0, stale, missing);
        }
#endif
    } else if (c == "genhash" && std::sscanf(line.c_str(), "%*s %u %d", &u1, &i2) == 2) devGenHash(u1, std::max(1, std::min(64, i2)));
    else if (c == "genbench" && std::sscanf(line.c_str(), "%*s %u %d", &u1, &i2) == 2) devGenBench(u1, std::max(1, std::min(16, i2)));
    else devLog("unbekannter Befehl: %s", line.c_str());
}
// ab 2.27: einmal je Bild direkt vor der Ausgabe. Liegt ein Befehl "shot DATEI" vor, wird das fertige Bild (mit Oberfläche)
// als BMP geschrieben: 24 Bit, Zeilen von unten nach oben, so wie glReadPixels sie liefert.
void devShot(int w, int h) {
    if (devShotPath.empty() || w <= 0 || h <= 0) return;
    std::vector<uint8_t> px(size_t(w) * size_t(h) * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    const size_t rowLen = (size_t(w) * 3 + 3) & ~size_t(3);
    std::vector<uint8_t> out(54 + rowLen * size_t(h), 0);
    auto put32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; ++i) out[at + size_t(i)] = uint8_t(v >> (8 * i)); };
    out[0] = 'B'; out[1] = 'M';
    put32(2, uint32_t(out.size())); put32(10, 54); put32(14, 40); put32(18, uint32_t(w)); put32(22, uint32_t(h));
    out[26] = 1; out[28] = 24;
    put32(34, uint32_t(rowLen * size_t(h)));
    for (int y = 0; y < h; ++y) {
        const uint8_t* s = &px[size_t(y) * size_t(w) * 4];
        uint8_t* d = &out[54 + size_t(y) * rowLen];
        for (int x = 0; x < w; ++x) { d[x * 3] = s[x * 4 + 2]; d[x * 3 + 1] = s[x * 4 + 1]; d[x * 3 + 2] = s[x * 4]; }
    }
    bool ok = false;
    if (FILE* f = std::fopen(devShotPath.c_str(), "wb")) { ok = std::fwrite(out.data(), 1, out.size(), f) == out.size(); ok = std::fclose(f) == 0 && ok; }
    devLog("SHOT %s %dx%d %s", devShotPath.c_str(), w, h, ok ? "ok" : "FEHLGESCHLAGEN");
    devShotPath.clear();
}
// einmal je Bild, vor dem Spielablauf
void devTick(float dt) {
    const double t = now();
    if (!devGlLogged && ready) {
        devGlLogged = true;
        const char* rn = (const char*)glGetString(GL_RENDERER);
        const char* vs = (const char*)glGetString(GL_VERSION);
        devLog("GL renderer=%s version=%s", rn ? rn : "?", vs ? vs : "?");
        const char* ex = (const char*)glGetString(GL_EXTENSIONS);
        devLog("GL timer_query=%d", (ex && std::strstr(ex, "GL_EXT_disjoint_timer_query")) ? 1 : 0);
#if !defined(DVH_UWP)
        // Messungen laufen ohne Berührungen: Die Test-App hält den Bildschirm selbst an (keine Einstellung des Geräts)
        if (app && app->activity) ANativeActivity_setWindowFlags(app->activity, AWINDOW_FLAG_KEEP_SCREEN_ON, 0);
#endif
        devLog("SCREEN %dx%d", W, H);
    }
    if (devHold && mode == Mode::PLAY) {
        if (t < devFlyEnd) { devHoldPos.x += devFlyVx * dt; devHoldPos.z += devFlyVz * dt; }
        pos = devHoldPos; vy = 0.f; fallPeak = pos.y;
    }
    if (devLoadPending && mode == Mode::PLAY) { devLoadPending = false; devLog("LOADED s=%.2f", t - devStartT); }
    if (devViewPending && !devLoadPending && mode == Mode::PLAY) {
        int tot = 0;
        const int done = devViewChunks(tot);
        if (done >= tot) { devViewPending = false; devLog("VIEWFULL s=%.2f chunks=%d view=%d", t - devStartT, tot, viewR); }
    }
    if (t < devNextPoll) return;
    devNextPoll = t + 0.2;
    const std::string path = dataDir() + "/dev.cmd";
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) return;
    std::vector<std::string> lines;
    char line[256];
    while (std::fgets(line, sizeof line, f)) {
        std::string s = line;
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
        if (!s.empty()) lines.push_back(s);
    }
    std::fclose(f);
    std::remove(path.c_str());
    for (const std::string& s : lines) devCmd(s);
}
// einmal je Bild im Spiel, nach dem Zeichnen: Zeiten in Sekunden
void devFrame(double frameDt, double upd, double str, double ren) {
    {   // GL-Fehler dieses Bildes (höchstens 20 Meldungen)
        static int shown = 0;
        for (GLenum e = glGetError(); e != GL_NO_ERROR && shown < 20; e = glGetError()) { ++shown; devLog("GLERROR 0x%x", unsigned(e)); }
    }
    if (!devB.on) return;
    devB.dt.push_back(float(frameDt * 1000.0));
    devB.cpu.push_back(float((upd + str + ren) * 1000.0));
    devB.sumUpd += upd; devB.sumStr += str; devB.sumRen += ren;
    devB.draws += statDraws; devB.tris += statTris; devB.chunks += statChunksDrawn;
    if (gpuT.ms >= 0.f) { devB.sumGpu += double(gpuT.ms); ++devB.gpuN; }
    if (now() < devB.tEnd) return;
    devB.on = false;
    const double n = double(std::max<size_t>(1, devB.dt.size()));
    double sdt = 0.0, scpu = 0.0;
    for (float v : devB.dt) sdt += double(v);
    for (float v : devB.cpu) scpu += double(v);
    const DevGl& g = g_devGl;
    const DevGl& g0 = devB.gl0;
    devLog("BENCH %s frames=%zu fps=%.1f frame_ms avg=%.2f p50=%.2f p95=%.2f p99=%.2f max=%.2f | cpu_ms avg=%.2f p95=%.2f p99=%.2f (game=%.2f load=%.2f draw=%.2f) | "
           "per_frame draws=%.0f tris=%.0f chunks=%.0f gl_draws=%.0f uniforms=%.0f gets=%.0f buf=%.1f bufKB=%.1f tex=%.1f vao=%.0f prog=%.1f | gpu_ms=%.2f",
           devB.label.c_str(), devB.dt.size(), 1000.0 * n / std::max(1e-6, sdt), sdt / n, double(devPct(devB.dt, 0.50f)), double(devPct(devB.dt, 0.95f)),
           double(devPct(devB.dt, 0.99f)), double(devPct(devB.dt, 1.f)), scpu / n, double(devPct(devB.cpu, 0.95f)), double(devPct(devB.cpu, 0.99f)),
           devB.sumUpd * 1000.0 / n, devB.sumStr * 1000.0 / n, devB.sumRen * 1000.0 / n,
           double(devB.draws) / n, double(devB.tris) / n, double(devB.chunks) / n, double(g.draws - g0.draws) / n, double(g.uniforms - g0.uniforms) / n,
           double(g.gets - g0.gets) / n, double(g.bufCalls - g0.bufCalls) / n, double(g.bufBytes - g0.bufBytes) / 1024.0 / n, double(g.texCalls - g0.texCalls) / n,
           double(g.vaoBinds - g0.vaoBinds) / n, double(g.progBinds - g0.progBinds) / n, devB.gpuN ? devB.sumGpu / double(devB.gpuN) : -1.0);
}
