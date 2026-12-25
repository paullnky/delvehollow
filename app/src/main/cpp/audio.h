// Ton: Ausgabe, Musik, Tierstimmen und Hall.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in audio.cpp.

    SoundSystem sfx;                         // Soundeffekte
    AAudioStream* astream = nullptr;
    bool soundOn = true;

    // ----- Audio (AAudio) -----
    // ab 1.94: nach langer Zeit im Hintergrund kann das System den (angehaltenen) Strom still getrennt haben, ohne dass der
    // Fehler-Callback kommt; dann blieb das Spiel stumm. Jetzt: im Hintergrund wird der Strom ganz geschlossen, beim Start wird
    // sein Zustand geprüft, ein fehlgeschlagener Start öffnet ihn neu, und ein Wächter im Spiel prüft, ob er weiterläuft.
    double audioWatchT = 0.0;
    int64_t audioWatchFrames = -1;
    int audioStuck = 0;
    void startAudio(bool retry = true);

    // Wächter (im Spiel jede Sekunde): getrennt oder seit zwei Sekunden kein Fortschritt -> neu öffnen
    void watchAudio(double t);
    void stopAudio() { if (astream) AAudioStream_requestStop(astream); }
    void closeAudio();

    // ----- Musik (ab 1.50): Stücke als Ogg-Vorbis in den App-Assets (music/*.ogg). Etwa alle 10 Minuten Spielzeit beginnt
    // ein zufälliges Stück (ab 2.35 zwanzig neue für die Oberwelt, unabhängig von Tag und Nacht), nie zweimal hintereinander dasselbe.
    // ab 1.85: die Schwefeltiefe hat zehn eigene, düstere Stücke; dort laufen nur diese, in der Oberwelt nie.
    // Dekodiert wird im Spiel-Thread, immer nur so viel, dass gut eine Sekunde im Puffer des Mixers liegt. -----
    enum SongZone { SZ_OVER = 0, SZ_SULFUR = 1, SZ_COUNT = 2 };
    struct Song { const char* file; int zone; };
    static constexpr int NUM_SONGS = 30;
    std::vector<int> songBag[SZ_COUNT];  // ab 2.35 noch nicht gespielte Stücke je Zone, gemischt
    static const Song& song(int i);
    int songZone = -1;            // ab 1.85: Zone des laufenden Stücks
    int musicInDepth = -1;        // ab 1.85: war der Spieler beim letzten Bild in der Schwefeltiefe (-1 = noch unbekannt)
    float musicZoneFade = 0.f;    // ab 1.85: > 0: Stück der anderen Welt blendet aus (Restsekunden)
    static constexpr float ZONE_FADE = 2.5f;

    // ab 1.85 Musik "immer": nach jedem Stück (und nach dem Ausblenden beim Weltenwechsel) nur 4 bis 8 Sekunden Pause
    double musicQuietSince = 0.0;  // seit wann keine Musik mehr läuft
    double musicPause = 6.0;       // Länge der Pause bis zum nächsten Stück
    void setMusicAlways(bool on);
    AAsset* musicAsset = nullptr;
    stb_vorbis* musicVb = nullptr;
    int lastSong = -1;
    double musicClock = 0.0, nextSongAt = 90.0;  // erstes Stück nach etwa 1,5 Minuten

    // ab 1.72: ein eigener Thread hält gut zwei Sekunden Musik im Puffer, auch wenn das Spiel kurz hängt (Speichern, Laden,
    // Menüs). Vorher füllte das Spiel selbst nur eine Sekunde vor, und nur im Spiel: bei längeren Bildern riss die Musik ab.
    std::mutex musicMu;
    std::thread musicThr;
    std::atomic<bool> musicRun{false};
    void musicFill();
    void startMusicThread();
    void stopMusicThread();
    void closeSongLocked();
    void closeSong() { std::lock_guard<std::mutex> lk(musicMu); closeSongLocked(); }
    bool songPlaying() { std::lock_guard<std::mutex> lk(musicMu); return musicVb != nullptr; }
    void stopMusic();
    bool startSong(int zone);
    void updateMusic(float dt);

    // ab 1.62: Tierstimmen (Assets beim ersten Gebrauch laden; ohne App, z. B. in Tests, still)
    bool voicesLoaded = false;
    bool swimLoaded = false;
    void setSwimLoop(float v);

    // ab 1.67: Zaubergeräusche der drei Stäbe (beim ersten Zaubern geladen)
    bool spellsLoaded = false;
    void loadSpellSounds();
    void loadVoices();
    static int mobVoice(int type);
    double lastCallT = -10.0;
    static constexpr float MOB_SOUND_R = 14.f;

    // ab 1.94 Orca: leise Rufe, nur ganz in der Nähe und nur, wenn man selbst im Wasser ist (schwimmend oder getaucht)
    static constexpr float ORCA_SOUND_R = 10.f, ORCA_CALL_VOL = 0.32f, ORCA_DEATH_VOL = 0.5f;
    void mobSound(const Mob& m, int kind);
    void updateCaveReverb(float dt);
