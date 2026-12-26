// Delvehollow: NativeActivity + EGL + OpenGL ES 3.0
// Steuerung: linker Daumen = Joystick, rechter Daumen = Umsehen,
// rechte Bildschirmhälfte gedrückt halten = Abbauen, kurz antippen = Block aus der Hotbar setzen
// (bzw. Werkbank/Ofen/Truhe öffnen), Pfeil nach oben unten rechts = Springen, Hotbar unten Mitte antippen = Blocktyp wählen.
// Startmenü mit 3 Weltplätzen (je ein zufälliger Seed); Zurück-Taste bzw. MENU im Inventar führt ins Menü.
// Start und Spielschleife: hier beginnt das Programm (android_main). Den Aufbau des Codes beschreibt game.h.
#include "game.h"

Game::Game() {
    sfx.bank.build();  // Geräusche einmalig im Code erzeugen
    sfx.mixer.setLoopN(1, sfx.bank.rain);  // ab 1.72 Wetter: Regen und Sandsturm als Dauerschleifen
    sfx.mixer.setLoopN(2, sfx.bank.wind);
    rebuildOffsets();
    makeStars();
}

Game::~Game() { closeAudio(); }

void Game::update(float dt) {
    updateParticles(dt);
    clockT += dt;
    recipeScanT += dt;  // ab 1.93: neue Zutaten im Inventar schalten Rezepte frei (zweimal je Sekunde nachsehen)
    if (recipeScanT >= 0.5f) { recipeScanT = 0.f; scanRecipeUnlocks(); }
    // ab 1.71 Welt-Einstellung Tag/Nacht: immer Tag (Mittag) oder immer Nacht (Mitternacht); zurück auf NORMAL läuft die Zeit
    // von dort einfach weiter
    if (dayMode == 1) worldTime = daynight::DAY_LEN * 0.5f;
    else if (dayMode == 2) worldTime = daynight::DAY_LEN + daynight::NIGHT_LEN * 0.5f;
    else worldTime = daynight::wrapTime(worldTime + dt);
    updateAshSky(dt);
    updateAmbientParticles(dt);  // ab 1.79
    updateCorpses(dt);
    updateCritters(dt);
    updateWeather(dt);  // ab 1.72
    updateCaveReverb(dt);  // ab 1.75
    if (nightVisionT > 0.f) nightVisionT = std::max(0.f, nightVisionT - dt);  // ab 1.75 Nachtsicht läuft ab
    if (soupT > 0.f) soupT = std::max(0.f, soupT - dt);  // ab 1.78 Gemüsesuppe läuft ab
    updateEating(dt);  // ab 1.76
    updateWatering(dt);  // ab 1.80
    updateRainSoil(dt);
    checkPortal(dt);     // ab 1.81 Schwefelloch
    updateMistOrbs(dt);
    updateSudMist(dt);
    updateAurora(dt);  // ab 1.69 Polarlichter im Winterwald
    updateRefill();    // ab 2.06 Nachrücken
    updateBookHold();  // ab 2.09 langes Drücken im Rezeptbuch
    updateFishing();
    tickAcc += dt;
    int ticks = 0;
    while (tickAcc >= TICK && ticks < 4) { tickAcc -= TICK; ++ticks; worldTick(TICK); }
    if (ticks == 4) tickAcc = std::min(tickAcc, TICK);  // sehr langsames Bild: nicht hinterherlaufen
    hurtFlash = std::max(0.f, hurtFlash - dt * 2.5f);
    if (dead) {  // Todesbildschirm: die Welt läuft weiter, der Spieler nicht
        moveX = moveY = 0;
        jumpHeld = false;
        mbValid = false;
        return;
    }
    updatePebbles(dt);  // ab 1.61 Steinschleuder
    updateMagic(dt);    // ab 1.67 Mana, Zauberstäbe, Leuchtstäbe
    {   // ab 2.03 in festen Teilschritten (höchstens 1/60 s): bei 30 Bildern je Sekunde oder einem Ruckler fiel man sonst bis zu
        // 2,5 Blöcke in einem Schritt und konnte durch eine dünne Decke rutschen
        const int n = std::max(1, int(std::ceil(dt / PLAYER_SUBSTEP - 1e-4f)));
        for (int i = 0; i < n; ++i) playerUpdate(dt / float(n));
    }
}

void Game::worldTick(float dt) {
    if (mpRole == MP_CLIENT) {  // ab 2.03 Mitspieler: Welt, Tiere, Wasser und Öfen rechnet der Gastgeber; hier nur die eigenen Gegenstände
        for (ItemDrop& d : drops) { d.pp = d.p; d.hasPrev = true; }
        updateDrops(dt);
        if (mpOpenKind && !mpAwaitOpen) {  // offener Behälter läuft hier weiter (sein Inhalt geht an den Gastgeber)
            const auto& k = mpOpenKey;
            if (mpOpenKind == MC_FURNACE) { auto it = furnaces.find(k); if (it != furnaces.end()) it->second.update(dt); }
            else if (mpOpenKind == MC_POLY) { auto it = polymers.find(k); if (it != polymers.end()) polymerUpdate(it->second, dt); }
            else if (mpOpenKind == MC_CRUSH) { auto it = crushers.find(k); if (it != crushers.end()) it->second.update(dt, crushResult); }
            else if (mpOpenKind == MC_RECYCLER) { auto it = recyclers.find(k); if (it != recyclers.end()) it->second.update(dt); }
        }
        return;
    }
    for (Mob& m : mobs) {  // ab 1.66: Tiere mit seltenerem Takt behalten ihren Ausgangspunkt, bis ihr nächster Schritt dran ist
        if (++m.stepI < m.stepN) continue;
        m.stepI = 0;
        m.px = m.x; m.py = m.y; m.pz = m.z; m.pyaw = m.yaw; m.pphase = m.phase; m.hasPrev = true;
    }
    for (ItemDrop& d : drops) { d.pp = d.p; d.hasPrev = true; }
    updateSaplings(dt);
    updateGrass(dt);
    processLeafDecay();
    updateDrops(dt);
    updateMobs(dt);
    if (world.tickLava(dt)) needsSave = true;  // Lava fließt nach / weicht zurück
    if (world.tickWater(dt)) needsSave = true;  // ab 1.68 Wasser ebenso
    for (auto& kv : recyclers) {  // Recycler arbeiten ebenso weiter (ab 1.38)
        if (mpLockedByPeer(MC_RECYCLER, kv.first)) continue;  // ab 2.03: rechnet gerade ein Mitspieler
        kv.second.update(dt);
        if (kv.second.busy()) needsSave = true;
    }
    for (auto& kv : polymers) {  // ab 1.73 Polymerisatoren ebenso; in Betrieb leuchtet die Anzeige (Zustand Bit 2)
        if (!mpLockedByPeer(MC_POLY, kv.first)) polymerUpdate(kv.second, dt);
        if (kv.second.burn > 0.f) needsSave = true;
        const auto& k = kv.first;
        if (!world.loaded(k[0], k[2]) || world.get(k[0], k[1], k[2]) != POLY_B) continue;
        const int m = world.getMeta(k[0], k[1], k[2]);
        const int want = (m & ~4) | (kv.second.burn > 0.f ? 4 : 0);
        if (want != m) world.set(k[0], k[1], k[2], POLY_B, uint8_t(want));
    }
    for (auto& kv : crushers) {  // ab 1.76 Zerkleinerer ebenso; in Betrieb leuchtet der rote Knopf (Zustand Bit 2)
        if (!mpLockedByPeer(MC_CRUSH, kv.first)) kv.second.update(dt, crushResult);
        const bool on = kv.second.burn > 0.f && !kv.second.idle;
        if (on) needsSave = true;
        const auto& k = kv.first;
        if (!world.loaded(k[0], k[2]) || world.get(k[0], k[1], k[2]) != CRUSHER_B) continue;
        const int m = world.getMeta(k[0], k[1], k[2]);
        const int want = (m & ~4) | (on ? 4 : 0);
        if (want != m) world.set(k[0], k[1], k[2], CRUSHER_B, uint8_t(want));
    }
    for (auto& kv : furnaces) {  // Öfen arbeiten weiter, auch wenn man weit weg ist
        if (!mpLockedByPeer(MC_FURNACE, kv.first)) kv.second.update(dt);
        if (kv.second.burn > 0.f && !kv.second.idle) needsSave = true;
        // brennt er, zeigt der Block Feuer und leuchtet (FURNACE_LIT), sonst wieder der normale Ofen
        const auto& k = kv.first;
        if (!world.loaded(k[0], k[2])) continue;
        const uint8_t cur = world.get(k[0], k[1], k[2]);
        const uint8_t want = (kv.second.burn > 0.f && !kv.second.idle) ? uint8_t(FURNACE_LIT) : uint8_t(FURNACE);  // ab 1.74: ruhendes Erdöl ohne Flamme
        if ((cur == FURNACE || cur == FURNACE_LIT) && cur != want) world.set(k[0], k[1], k[2], want);
    }
}

void Game::quitApp() {
    saveGame(true);
    saveOptions();
    quitRequested = true;
    JNIEnv* env = nullptr;
    JavaVM* vm = app->activity->vm;
    bool done = false;
    if (vm && vm->AttachCurrentThread(&env, nullptr) == 0 && env) {
        jclass cls = env->GetObjectClass(app->activity->clazz);
        jmethodID m = cls ? env->GetMethodID(cls, "finishAndRemoveTask", "()V") : nullptr;
        if (env->ExceptionCheck()) { env->ExceptionClear(); m = nullptr; }
        if (m) {
            env->CallVoidMethod(app->activity->clazz, m);
            if (env->ExceptionCheck()) env->ExceptionClear(); else done = true;
        }
        if (cls) env->DeleteLocalRef(cls);
        vm->DetachCurrentThread();
    }
    if (!done) ANativeActivity_finish(app->activity);
}

void Game::frame() {
#if defined(DVH_MAC)
    macFrame();  // ab 2.27 Mac: Maus fangen bzw. freigeben
#endif
    if (g_audioLost.exchange(false) && astream) { closeAudio(); startAudio(); }  // ab 1.72: Ausgabe gewechselt
    double t = now();
    if (focused) watchAudio(t);  // ab 1.94
    float dt = float(t - lastT);
    const double frameT = t - lastT;  // ab 2.18 ungekürzt (dynamische Auflösung)
    lastT = t;
    if (dt > 0.05f) dt = 0.05f;
    EGLint w = 0, h = 0;
    eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    if (t >= insetsNextT) { insetsNextT = t + 2.0; queryInsets(); }  // ab 1.73 (Leisten können sich ändern)
    if (w > 0 && h > 0) {
        if (insL + insR >= w / 2 || insT + insB >= h / 2) insL = insT = insR = insB = 0;  // unplausibel: ganzer Bildschirm
        W = std::max(1, int(w) - insL - insR); H = std::max(1, int(h) - insT - insB);
    }
    if (insL || insT || insR || insB) {  // Ränder schwarz, gezeichnet wird nur im sicheren Bereich
        glDisable(GL_SCISSOR_TEST);
        glViewport(0, 0, w, h);
        glClearColor(0.f, 0.f, 0.f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_SCISSOR_TEST);
        glScissor(insL, insB, W, H);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }
    padFrame(dt);
#ifdef DVH_DEV
    devTick(dt);
#endif
    isoTick();  // ab 2.36 Weltbild in Arbeit
    applyRaytracing();  // ab 2.19: wurde RAYTRACING umgeschaltet, die Welt-Programme jetzt neu bauen
    if (mode == Mode::PLAY) {
        ripUpdate(float(dt));  // ab 2.21 Wellen auf dem Wasser
        if (needsSave && t - lastSaveT > 30.0) saveGame();  // Autosave alle 30 s nach Änderungen
        const double t1 = now();
        update(dt);
        achTick(dt);  // ab 2.33 Erfolge
        updateMusic(dt);
        mpFrame(dt);  // ab 2.03 Mehrspieler
        if (mpHostOnStart && worldInit && mode == Mode::PLAY) { mpHostOnStart = false; mpHostStart(); }
        const double t2 = now();
        stream();
        const double t3 = now();
        if (mpActive()) mpUploadSkins();
        gpuTimerBegin();  // ab 2.09 Zeit auf dem Grafikchip (nur mit Leistungsanzeige)
        dynResUpdate(frameT);  // ab 2.18
        render();
        const double renT = now() - t3;
        perfAdd(t - perfLastFrameT, t2 - t1, t3 - t2, renT);  // ab 1.96 Leistungsanzeige
        perfLastFrameT = t;
#ifdef DVH_DEV
        devFrame(frameT, t2 - t1, t3 - t2, renT);
#endif
        if (menuAfterThumb) goMenu();  // ab 1.70: Vorschaubild ist aufgenommen
    } else {
        setSwimLoop(0.f);  // im Menü kein Schwimmgeräusch
        sfx.mixer.setLoopTargetN(1, 0.f); sfx.mixer.setLoopTargetN(2, 0.f);  // ab 1.72 auch kein Wetter
        sfx.mixer.setReverb(0.f);  // ab 1.75 kein Hall im Menü
        if (mode == Mode::LOADING) updateLoading();
        mpFrame(dt);  // ab 2.03: Verbindung auch im Menü (Beitreten, Gastgeber im Handbuch)
        if (mpRole == MP_HOST && gameOverlay()) { mpHostBackgroundTick(dt); stream(); }  // die Welt läuft für die Mitspieler weiter
        renderMenu();
    }
    uiFlush();  // ab 1.65: Rest der Oberfläche
    gpuTimerEnd();  // ab 2.09
#if defined(DVH_UWP)
    {   // ab 2.17.3 Xbox: die ersten Bilder und danach alle 10 s ins Protokoll (Größe, Mitte des Bildes, Ergebnis der Ausgabe)
        static int uwpFrames = 0;
        static double uwpNextLog = 0.0;
        ++uwpFrames;
        const bool logNow = uwpFrames <= 3 || now() >= uwpNextLog;
        uint8_t px[4] = {0, 0, 0, 0};
        if (logNow) { glBindFramebuffer(GL_FRAMEBUFFER, 0); glReadPixels(int(w) / 2, int(h) / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px); }
        const GLenum glErr = logNow ? glGetError() : GL_NO_ERROR;
        const EGLBoolean ok = eglSwapBuffers(dpy, surf);
        if (logNow || !ok) {
            uwpNextLog = now() + 10.0;
            LOGE("Bild %d: %s, Fläche %dx%d (Spiel %dx%d), Modus %d, Mitte %d/%d/%d/%d, GL 0x%x, EGL 0x%x", uwpFrames, ok ? "ausgegeben" : "AUSGABE FEHLGESCHLAGEN",
                 int(w), int(h), W, H, int(mode), px[0], px[1], px[2], px[3], unsigned(glErr), unsigned(eglGetError()));
        }
    }
#else
#ifdef DVH_DEV
    devShot(int(w), int(h));  // (Entwickler-Builds: Befehl "shot DATEI")
#endif
    eglSwapBuffers(dpy, surf);
#endif
    shadercache::tick(now());  // ab 2.33 neue Shader sichern
    limitFps();
}

#if defined(DVH_UWP)
void Game::limitFps() {
    const int lim = effectiveFps();
    const double hz = std::max(24.0, dvhUwpRefreshHz());
    int iv = 1;
    if (lim < FPS_MAX) iv = std::max(1, std::min(4, int(std::floor(hz / double(std::max(FPS_MIN, lim)) + 0.05))));
    if (iv != swapIv) { swapIv = iv; eglSwapInterval(dpy, iv); }
    nextFrameT = 0.0;
}
#else
void Game::limitFps() {
    const int lim = effectiveFps();
    if (lim >= FPS_MAX) { nextFrameT = 0.0; return; }
    const double period = 1.0 / double(std::max(FPS_MIN, lim));
    double t = now();
    if (nextFrameT <= 0.0 || t - nextFrameT > period * 2.0) nextFrameT = t;  // Neustart oder weit zurück: nicht nachholen
    nextFrameT += period;
    const double wait = nextFrameT - t;
    if (wait > 0.0005) usleep(useconds_t(wait * 1e6));
}
#endif

// ---------- Android-Callbacks ----------
static void onCmd(android_app* app, int32_t cmd) {
    Game* g = (Game*)app->userData;
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) g->initGL(app->window);
            for (auto& p : g->mpPeers) p.skinDirty = true;  // ab 2.04: neue Grafik -> Skins der Mitspieler wieder in den Atlas
            break;
        case APP_CMD_TERM_WINDOW:
            g->termGL();
            break;
        case APP_CMD_PAUSE:  // App geht in den Hintergrund (kann danach beendet werden)
            g->saveGame(true);
            g->saveThumb();  // ab 1.70 letztes Vorschaubild
            g->closeAudio();  // ab 1.94 ganz schließen (beim Zurückkehren frisch geöffnet), sonst blieb es nach langer Pause stumm
            break;
        case APP_CMD_GAINED_FOCUS:
            g->startAudio();
            g->focused = true;
            g->lastT = now();
            break;
        case APP_CMD_LOST_FOCUS:
            g->stopAudio();
            g->focused = false;
            g->releaseAll();
            break;
        default:
            break;
    }
}

static int32_t onInput(android_app* app, AInputEvent* ev) {
    Game* g = (Game*)app->userData;
    const int32_t src = AInputEvent_getSource(ev);
    const bool fromPad = (src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD || (src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK ||
                         (src & AINPUT_SOURCE_DPAD) == AINPUT_SOURCE_DPAD;
    if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_KEY) {
        const int32_t code = AKeyEvent_getKeyCode(ev);
        const bool padButton = (code >= AKEYCODE_BUTTON_A && code <= AKEYCODE_BUTTON_MODE) ||
                               (fromPad && code >= AKEYCODE_DPAD_UP && code <= AKEYCODE_DPAD_RIGHT);
        if (padButton) {  // Controller-Taste (Xbox, PlayStation ...)
            const int32_t act = AKeyEvent_getAction(ev);
            if (act == AKEY_EVENT_ACTION_DOWN || act == AKEY_EVENT_ACTION_UP) g->padKey(code, act == AKEY_EVENT_ACTION_DOWN);
            return 1;
        }
#if !defined(DVH_UWP)
        if (!fromPad && code != AKEYCODE_BACK) {  // ab 2.25 Tastatur (nicht zusammen mit Strg, Alt oder der Befehlstaste)
            const int32_t act = AKeyEvent_getAction(ev);
            const bool mods = (AKeyEvent_getMetaState(ev) & (AMETA_CTRL_ON | AMETA_ALT_ON | AMETA_META_ON)) != 0;
            if (act == AKEY_EVENT_ACTION_UP || (act == AKEY_EVENT_ACTION_DOWN && !mods))
                return g->keyEvent(code, act == AKEY_EVENT_ACTION_DOWN, AKeyEvent_getRepeatCount(ev) > 0) ? 1 : 0;
            return 0;
        }
#endif
        // Zurück: im Spiel ins Menü, im Menü beendet das System die App
        if (code != AKEYCODE_BACK) return 0;
        if (!g->backHandled()) return 0;
        if (AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_UP) g->onBack();
        return 1;
    }
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION) return 0;
    if ((src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) {  // Sticks, Trigger und Steuerkreuz eines Controllers
        auto ax = [&](int32_t axis) { return AMotionEvent_getAxisValue(ev, axis, 0); };
        float rx = ax(AMOTION_EVENT_AXIS_Z), ry = ax(AMOTION_EVENT_AXIS_RZ);  // rechter Stick (Xbox, DualShock/DualSense)
        if (rx == 0.f && ry == 0.f) { rx = ax(AMOTION_EVENT_AXIS_RX); ry = ax(AMOTION_EVENT_AXIS_RY); }  // andere Geräte
        const float lt = std::max(ax(AMOTION_EVENT_AXIS_LTRIGGER), ax(AMOTION_EVENT_AXIS_BRAKE));
        const float rt = std::max(ax(AMOTION_EVENT_AXIS_RTRIGGER), ax(AMOTION_EVENT_AXIS_GAS));
        g->padAxes(ax(AMOTION_EVENT_AXIS_X), ax(AMOTION_EVENT_AXIS_Y), rx, ry, lt, rt, ax(AMOTION_EVENT_AXIS_HAT_X), ax(AMOTION_EVENT_AXIS_HAT_Y));
        return 1;
    }
    int32_t a = AMotionEvent_getAction(ev);
    int act = a & AMOTION_EVENT_ACTION_MASK;
    int idx = (a & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    switch (act) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
            g->touchDown(AMotionEvent_getPointerId(ev, idx), AMotionEvent_getX(ev, idx) - float(g->insL), AMotionEvent_getY(ev, idx) - float(g->insT));  // ab 1.73 sicherer Bereich
            break;
        case AMOTION_EVENT_ACTION_MOVE: {
            size_t n = AMotionEvent_getPointerCount(ev);
            for (size_t i = 0; i < n; ++i)
                g->touchMove(AMotionEvent_getPointerId(ev, i), AMotionEvent_getX(ev, i) - float(g->insL), AMotionEvent_getY(ev, i) - float(g->insT));
            break;
        }
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP:
            g->touchUp(AMotionEvent_getPointerId(ev, idx));
            break;
        case AMOTION_EVENT_ACTION_CANCEL:
            g->releaseAll();
            break;
        default:
            break;
    }
    return 1;
}

void android_main(android_app* app) {
    Game g;
    g.app = app;
    app->userData = &g;
    g.loadOptions();  // Sichtweite und Lautstärke aus options.cfg
    g.loadStats();    // ab 1.60
    g.loadSkins();    // ab 1.74
    // ab 1.55: Blockdaten (Name, Härte, Werkzeug, Drops) aus assets/blocks.json; ohne Datei gelten die eingebauten Werte
    if (AAsset* a = AAssetManager_open(app->activity->assetManager, "blocks.json", AASSET_MODE_BUFFER)) {
        std::string err;
        const int n = reg::loadJson(static_cast<const char*>(AAsset_getBuffer(a)), size_t(AAsset_getLength(a)), &err);
        if (n == 0) LOGE("blocks.json nicht geladen: %s", err.c_str());
        AAsset_close(a);
    }
    app->onAppCmd = onCmd;
    app->onInputEvent = onInput;

    while (true) {
        int events = 0;
        android_poll_source* src = nullptr;
        // ab 2.04: Ist das Handy Gastgeber, läuft die Welt im Hintergrund für die Mitspieler weiter (alle 50 ms, ohne Grafik)
        while (ALooper_pollOnce(g.running() ? 0 : g.mpHostAwayActive() ? 50 : -1, nullptr, &events, (void**)&src) >= 0) {
            if (src) src->process(app, src);
            if (app->destroyRequested) {
                g.saveGame(true);
                g.saveThumb();
                g.closeAudio();
                g.termGL();
                if (g.quitRequested) _exit(0);  // ab 1.47: "Spiel verlassen" beendet auch den Prozess
                return;
            }
        }
        if (g.running()) { if (g.mpAway) g.mpAwayEnd(); g.frame(); }
        else if (g.mpHostAwayActive()) g.mpAwayFrame();
    }
}
