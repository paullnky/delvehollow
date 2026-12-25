// Ton: Ausgabe, Musik, Tierstimmen und Hall.
// Was es gibt, steht in audio.h.
#include "game.h"

// Audio-Callback: wird vom System im Audio-Thread aufgerufen und lässt den Mixer die Geräusche mischen
aaudio_data_callback_result_t audioCallback(AAudioStream*, void* userData, void* audioData, int32_t numFrames) {
    static_cast<Mixer*>(userData)->mix(static_cast<int16_t*>(audioData), numFrames);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

// ab 1.72: Ausgabe weg (z. B. Kopfhörer gezogen): das Spiel öffnet den Strom im nächsten Bild neu
std::atomic<bool> g_audioLost{false};

void audioErrorCallback(AAudioStream*, void*, aaudio_result_t) { g_audioLost.store(true); }

void Game::startAudio(bool retry) {
    if (astream) {
        const aaudio_stream_state_t st = AAudioStream_getState(astream);
        if (st == AAUDIO_STREAM_STATE_DISCONNECTED || st == AAUDIO_STREAM_STATE_CLOSING || st == AAUDIO_STREAM_STATE_CLOSED) {
            AAudioStream_close(astream); astream = nullptr;
        }
    }
    audioWatchFrames = -1; audioStuck = 0;
    if (!astream) {
        AAudioStreamBuilder* b = nullptr;
        if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
        AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
        AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
        AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
        AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
        AAudioStreamBuilder_setChannelCount(b, 2);  // ab 1.72 Stereo (Musik nicht mehr zu Mono gemischt)
        AAudioStreamBuilder_setSampleRate(b, SND_RATE);
        AAudioStreamBuilder_setDataCallback(b, audioCallback, &sfx.mixer);
        AAudioStreamBuilder_setErrorCallback(b, audioErrorCallback, nullptr);
        aaudio_result_t r = AAudioStreamBuilder_openStream(b, &astream);
        AAudioStreamBuilder_delete(b);
        if (r != AAUDIO_OK) { astream = nullptr; LOGE("Audio konnte nicht geöffnet werden"); return; }
        sfx.mixer.setOutputRate(AAudioStream_getSampleRate(astream));  // das System darf eine andere Rate wählen
        sfx.mixer.setChannels(AAudioStream_getChannelCount(astream));
        // ab 1.72 gegen Aussetzer (Knacken): vier statt einem Paket Vorlauf im Ausgabepuffer (etwa 10-20 ms)
        const int32_t burst = AAudioStream_getFramesPerBurst(astream), cap = AAudioStream_getBufferCapacityInFrames(astream);
        if (burst > 0) AAudioStream_setBufferSizeInFrames(astream, cap > 0 ? std::min(cap, burst * 4) : burst * 4);
    }
    startMusicThread();
    if (AAudioStream_requestStart(astream) != AAUDIO_OK && retry) {
        LOGE("Audio: Start fehlgeschlagen, Strom wird neu geöffnet");
        AAudioStream_close(astream); astream = nullptr;
        startAudio(false);
    }
}

// Wächter (im Spiel jede Sekunde): getrennt oder seit zwei Sekunden kein Fortschritt -> neu öffnen
void Game::watchAudio(double t) {
    if (!astream || t - audioWatchT < 1.0) return;
    audioWatchT = t;
    const aaudio_stream_state_t st = AAudioStream_getState(astream);
    if (st == AAUDIO_STREAM_STATE_DISCONNECTED) { closeAudio(); startAudio(); return; }
    if (st != AAUDIO_STREAM_STATE_STARTED && st != AAUDIO_STREAM_STATE_STARTING) {
        if (++audioStuck >= 2) { closeAudio(); startAudio(); }
        return;
    }
    const int64_t fr = AAudioStream_getFramesRead(astream);
    audioStuck = (audioWatchFrames >= 0 && fr == audioWatchFrames) ? audioStuck + 1 : 0;
    audioWatchFrames = fr;
    if (audioStuck >= 2) { LOGE("Audio: Strom steht still, wird neu geöffnet"); closeAudio(); startAudio(); }
}

void Game::closeAudio() {
    stopMusicThread();
    if (!astream) return;
    AAudioStream_requestStop(astream);
    AAudioStream_close(astream);
    astream = nullptr;
}

const Game::Song& Game::song(int i) {
    static const Song S[NUM_SONGS] = {{"azurwald", SZ_OVER}, {"ballonfahrt", SZ_OVER}, {"erste_huette", SZ_OVER}, {"flossfahrt", SZ_OVER},
                                      {"gartenzeit", SZ_OVER}, {"morgentau", SZ_OVER}, {"rosthain", SZ_OVER}, {"sonnenheide", SZ_OVER},
                                      {"wiesenpfad", SZ_OVER}, {"wolkeninseln", SZ_OVER}, {"abendrot", SZ_OVER}, {"alte_karte", SZ_OVER},
                                      {"ferne_lichter", SZ_OVER}, {"gluehwuermchen", SZ_OVER}, {"heimweg", SZ_OVER}, {"lagerfeuer", SZ_OVER},
                                      {"polarlicht", SZ_OVER}, {"sternenkarte", SZ_OVER}, {"stille_ufer", SZ_OVER}, {"winterwald", SZ_OVER},  // ab 2.35 zwanzig neue Stücke der Oberwelt
                                      {"sudnebel", SZ_SULFUR}, {"basaltgrund", SZ_SULFUR}, {"schwefelglut", SZ_SULFUR},
                                      {"tiefes_echo", SZ_SULFUR}, {"dunstmeer", SZ_SULFUR}, {"sudstrom", SZ_SULFUR},
                                      {"schluchtwind", SZ_SULFUR}, {"nebelgrotte", SZ_SULFUR}, {"kraterschlaf", SZ_SULFUR},
                                      {"aschenhall", SZ_SULFUR}};  // ab 1.85 Schwefeltiefe
    return S[i];
}

void Game::setMusicAlways(bool on) {
    musicAlways = on;
    if (!on) nextSongAt = std::max(nextSongAt, musicClock + 540.0 + 120.0 * frand());  // wieder etwa alle 10 Minuten
}

void Game::musicFill() {  // unter musicMu
    static thread_local std::vector<int16_t> tmp;
    for (int guard = 0; musicVb && guard < 16 && sfx.mixer.musicBuffered() < uint32_t(SND_RATE * 2) && sfx.mixer.musicSpace() > 4096u; ++guard) {
        const int FR = 2048;
        tmp.resize(size_t(FR) * 2);
        const int got = stb_vorbis_get_samples_short_interleaved(musicVb, 2, tmp.data(), FR * 2);  // immer Stereo (Mono wird verdoppelt)
        if (got <= 0) { closeSongLocked(); return; }  // Stück zu Ende
        sfx.mixer.musicPush(tmp.data(), uint32_t(got));
    }
}

void Game::startMusicThread() {
    if (musicRun.load()) return;
    musicRun.store(true);
    musicThr = std::thread([this] {
        while (musicRun.load()) {
            { std::lock_guard<std::mutex> lk(musicMu); musicFill(); }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    });
}

void Game::stopMusicThread() {
    if (!musicRun.load()) return;
    musicRun.store(false);
    if (musicThr.joinable()) musicThr.join();
}

void Game::closeSongLocked() {
    if (musicVb) { stb_vorbis_close(musicVb); musicVb = nullptr; }
    if (musicAsset) { AAsset_close(musicAsset); musicAsset = nullptr; }
}

void Game::stopMusic() {  // Welt verlassen: Musik blendet schnell aus; das nächste Stück kommt wieder nach 1-2 Minuten Spielzeit
    closeSong();
    sfx.mixer.musicStop();
    sfx.mixer.setMusicFade(1.f);
    musicZoneFade = 0.f; musicInDepth = -1;
    musicQuietSince = musicClock; musicPause = 4.0 + 4.0 * frand();  // ab 1.85
    nextSongAt = musicClock + 60.0 + 60.0 * frand();
}

bool Game::startSong(int zone) {
    // ab 2.35 gemischter Stapel je Zone: Jedes Stück kommt einmal an die Reihe, bevor neu gemischt wird; nie zweimal dasselbe
    // hintereinander, auch nicht beim Übergang zum neuen Stapel
    std::vector<int>& bag = songBag[zone];
    if (bag.empty()) {
        for (int i = 0; i < NUM_SONGS; ++i) if (song(i).zone == zone) bag.push_back(i);
        for (size_t i = bag.size(); i > 1; --i) std::swap(bag[i - 1], bag[std::min(i - 1, size_t(frand() * float(i)))]);
        if (bag.size() > 1 && bag.back() == lastSong) std::swap(bag.front(), bag.back());
    }
    if (bag.empty()) return false;
    const int s = bag.back();
    bag.pop_back();
    if (!app || !app->activity || !app->activity->assetManager) return false;
    const std::string path = std::string("music/") + song(s).file + ".ogg";
    AAsset* a = AAssetManager_open(app->activity->assetManager, path.c_str(), AASSET_MODE_BUFFER);
    if (!a) return false;
    const void* buf = AAsset_getBuffer(a);
    const long len = AAsset_getLength(a);
    int err = 0;
    stb_vorbis* vb = buf ? stb_vorbis_open_memory((const unsigned char*)buf, int(len), &err, nullptr) : nullptr;
    if (!vb) { AAsset_close(a); LOGE("Musik %s nicht lesbar (%d)", path.c_str(), err); return false; }
    std::lock_guard<std::mutex> lk(musicMu);
    closeSongLocked();
    musicAsset = a; musicVb = vb;
    lastSong = s;
    songZone = zone;
    musicFill();  // gleich etwas vorlegen
    return true;
}

void Game::updateMusic(float dt) {
    musicClock += dt;
    sfx.mixer.setMusicVolume(musicPct / 100.f);
    const bool depth = inSulfurNow();
    // ab 1.85: Wechsel zwischen Oberwelt und Schwefeltiefe
    if (musicInDepth >= 0 && (musicInDepth == 1) != depth) {
        // ein Stück der anderen Welt blendet in gut zwei Sekunden aus
        if ((songPlaying() || sfx.mixer.musicBuffered() > 0) && (songZone == SZ_SULFUR) != depth && musicZoneFade <= 0.f) musicZoneFade = ZONE_FADE;
        // in der neuen Welt kommt das erste Stück nach einer halben bis ganzen Minute statt erst nach Minuten
        if (nextSongAt - musicClock > 60.0) nextSongAt = musicClock + 30.0 + 30.0 * frand();
    }
    musicInDepth = depth ? 1 : 0;
    if (musicZoneFade > 0.f) {
        musicZoneFade -= dt;
        sfx.mixer.setMusicFade(std::max(0.f, musicZoneFade / ZONE_FADE));
        if (musicZoneFade > 0.f) return;
        closeSong();
        sfx.mixer.musicStop();
        musicZoneFade = 0.f;
        return;  // die Lautstärke kommt zurück, sobald der Mixer den Rest verworfen hat (siehe unten)
    }
    if (sfx.mixer.musicStopping()) return;
    sfx.mixer.setMusicFade(1.f);
    const bool active = songPlaying() || sfx.mixer.musicBuffered() > 0;
    if (active) musicQuietSince = musicClock;
    else if (musicAlways) nextSongAt = std::min(nextSongAt, musicQuietSince + musicPause);  // ab 1.85: gleich nach kurzer Pause
    if (active || musicClock < nextSongAt) return;
    const int zone = depth ? SZ_SULFUR : SZ_OVER;  // ab 2.35 am Tag und in der Nacht alle Stücke der Oberwelt
    nextSongAt = musicClock + 540.0 + 120.0 * frand();  // nächstes Stück 9-11 Minuten nach diesem Beginn
    musicPause = 4.0 + 4.0 * frand();
    if (!startSong(zone)) musicQuietSince = musicClock;  // Stück nicht lesbar: nicht in jedem Bild neu versuchen
}

void Game::setSwimLoop(float v) {
    if (!swimLoaded && v > 0.f) {  // ab 1.75: ruhige, erzeugte Schleife statt der Aufnahme
        swimLoaded = true;
        sfx.mixer.setLoop(sfx.bank.swimLoop);
    }
    sfx.mixer.setLoopTarget(v * sfx.cat[SoundSystem::SC_AMBIENT]);  // ab 1.68 Regler "Wasser und Umgebung"
}

void Game::loadSpellSounds() {
    spellsLoaded = true;
    if (!app || !app->activity || !app->activity->assetManager) return;
    static const char* N[3] = {"sounds/spell_fire.raw", "sounds/spell_frost.raw", "sounds/spell_bolt.raw"};
    for (int k = 0; k < 3; ++k) {
        AAsset* a = AAssetManager_open(app->activity->assetManager, N[k], AASSET_MODE_BUFFER);
        if (!a) continue;
        const off_t len = AAsset_getLength(a);
        std::vector<int16_t>& out = sfx.bank.spell[k];
        out.resize(size_t(len) / 2);
        if (AAsset_read(a, out.data(), size_t(len / 2) * 2) != int(len / 2) * 2) out.clear();
        AAsset_close(a);
    }
}

void Game::loadVoices() {
    voicesLoaded = true;
    if (!app || !app->activity || !app->activity->assetManager) return;
    for (int v = 0; v < AV_COUNT; ++v)
        for (int k = 0; k < 4; ++k) {
            const std::string path = std::string("sounds/") + animalVoiceName(v) + (k < 3 ? "_call" + std::to_string(k + 1) : std::string("_death")) + ".raw";
            AAsset* a = AAssetManager_open(app->activity->assetManager, path.c_str(), AASSET_MODE_BUFFER);
            if (!a) continue;
            const off_t len = AAsset_getLength(a);
            std::vector<int16_t>& out = sfx.bank.animal[v][k];
            out.resize(size_t(len) / 2);
            if (AAsset_read(a, out.data(), size_t(len / 2) * 2) != int(len / 2) * 2) out.clear();
            AAsset_close(a);
        }
}

int Game::mobVoice(int type) {
    switch (type) {
        case MOB_EAGLE: return AV_EAGLE;
        case MOB_FOX: case MOB_RFOX: case MOB_SFOX: case MOB_LYNX: return AV_FOX;  // der Luchs bekommt später eigene Stimmen
        case MOB_BOAR: return AV_BOAR;
        case MOB_CRYPT: case MOB_MUMMY: case MOB_YETI: return AV_CRYPT;  // ab 1.72 die Mumie mit der Stimme des Gruftschreiters, ab 1.73 der Yeti tiefer
        case MOB_TROLL: return AV_BOAR;  // ab 1.73: tiefes Grunzen
        case MOB_ORCA: return AV_ORCA;  // ab 1.94 eigene Rufe (leise und selten, siehe updateOrca)
        case MOB_WALKER: case MOB_WARDEN: return AV_BOAR;  // ab 1.81: noch tiefer (ab 1.85 auch der Basaltkönig)
        default: return -1;
    }
}

void Game::mobSound(const Mob& m, int kind) {  // kind 0 Ruf, 1 Tod; leiser mit der Entfernung; Höhenunterschied zählt doppelt (Gruftschreiter tief unten)
    if (mobClimbs(m.type)) {  // ab 1.75 Spinnen: erzeugte Geräusche, die Königin tiefer
        const float dy2 = (m.y - pos.y) * 2.f;
        const float d2 = std::sqrt((m.x - pos.x) * (m.x - pos.x) + dy2 * dy2 + (m.z - pos.z) * (m.z - pos.z));
        const float vol2 = std::max(0.f, 1.f - d2 / MOB_SOUND_R) * (kind ? 0.8f : 0.55f) * sfx.cat[SoundSystem::SC_ANIMALS];
        if (vol2 > 0.02f) sfx.mixer.play(sfx.bank.spider[kind ? 3 : int(frand() * 2.99f)], vol2, (m.type == MOB_QUEEN ? 0.62f : 1.05f) * (0.95f + 0.1f * frand()));
        return;
    }
    const int v = mobVoice(m.type);
    if (v < 0) return;
    if (!voicesLoaded) loadVoices();
    const bool orca = m.type == MOB_ORCA;  // ab 1.94: deutlich leiser, nur nah und unter Wasser zu hören
    if (orca && (!playerInWater() || dead)) return;
    const float dy = (m.y - pos.y) * (orca ? 1.f : 2.f);
    const float d = std::sqrt((m.x - pos.x) * (m.x - pos.x) + dy * dy + (m.z - pos.z) * (m.z - pos.z));
    const float vol = std::max(0.f, 1.f - d / (orca ? ORCA_SOUND_R : MOB_SOUND_R)) * (orca ? (kind ? ORCA_DEATH_VOL : ORCA_CALL_VOL) : (kind ? 0.9f : 0.7f));
    if (vol <= 0.02f) return;
    if (kind == 0) { if (clockT - lastCallT < 1.2) return; lastCallT = clockT; }  // nie mehrere Rufe übereinander
    sfx.playAnimal(AnimalVoice(v), kind, vol, m.type == MOB_WARDEN ? 0.32f : m.type == MOB_WALKER ? 0.45f : (m.type == MOB_TROLL ? 0.62f : (m.type == MOB_YETI ? 0.74f : 1.f)));
}

void Game::updateCaveReverb(float dt) {
    caveCheckT -= dt;
    if (caveCheckT <= 0.f) {
        caveCheckT = 0.3f;
        const float enc = dead ? 0.f : caveEnclosure();
        caveReverb = noclip ? 0.f : enc;
        caveFogTarget = enc;  // ab 1.79: in der Höhle geht der Nebel ins Dunkle
    }
    caveFogAmt += (caveFogTarget - caveFogAmt) * std::min(1.f, dt * 1.5f);
    sfx.mixer.setReverb(caveReverb);
}
