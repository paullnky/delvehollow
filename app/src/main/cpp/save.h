// Speichern: Spielstände, Einstellungen, Weltplätze, Welten exportieren und importieren.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in save.cpp.

    bool needsSave = false;  // Welt wurde verändert

    // Anzeigename einer Welt: eigener Name oder "WELT n"
    std::string worldName(int slot) const;
    std::string cfgPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".cfg"; }
    WorldCfg readWorldCfg(int slot) const;
    void writeWorldCfg(int slot, const WorldCfg& c) const;
    static constexpr int FPS_MIN = 30, FPS_MAX = 120;
    int optDrag = -1;  // Regler, der gerade gezogen wird: 0 Sichtweite, 1 Lautstärke, 2 FPS-Limit
    double lastUnloadT = 0;
    std::string optionsPath() const { return dataDir() + "/options.cfg"; }
    void loadOptions();
    void saveOptions();

    // Speichern / Laden |
    std::string dataDir() const;
    std::string slotPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".sav"; }

    SaveWriter saver;  // ab 1.66: schreibt Spielstände im Hintergrund
    double saveBuildMs = 0.0;  // (Anzeige/Tests: Zeit im Hauptthread fürs Zusammenstellen)

    // sync = warten, bis die Datei geschrieben ist (App geht in den Hintergrund, wird beendet, Hauptmenü)
    int worldDay = 1; float dayLastT = 0.f;  // ab 2.34 der wievielte Tag in dieser Welt (Weltmenü)
    double worldPlaySum = 0.0;  // Spielzeit dieser Welt
    double worldPlayAcc = 0.0;  // ab 2.09 Spielzeit seit dem letzten Speichern
    void saveGame(bool sync = false);

    // ab 2.03 ausgelagert: den ganzen Spielstand zusammenstellen (Speichern; im Mehrspieler bekommt ihn jeder Mitspieler beim Beitreten)
    void buildSave(std::vector<uint8_t>& buf);

    // ===== ab 1.67: Wegpunkte (Karte) =====
    struct Waypoint { int x, y, z; std::string name; bool on = true; uint8_t color = 0; };
    std::vector<Waypoint> waypoints;
    void serializeWaypoints(std::vector<uint8_t>& d) const;
    void deserializeWaypoints(const uint8_t* p, const uint8_t* e);

    // Bearbeiten: wpEdit = Index (Fenster auf der Karte), Bildschirmtastatur für den Namen
    int wpEdit = -1;
    bool kbOpen = false;
    std::string kbText;
    int kbFor = 0;  // ab 1.68: wofür die Tastatur schreibt: 0 Wegpunkt, 1 Name einer Welt, ab 1.95 2 Suche im Rezeptbuch, ab 2.03 3/4 Mehrspieler, ab 2.09 5 Welt umbenennen
    static constexpr int WP_NAME_MAX = 16;

    // ab 1.67: Zusatzblöcke K.. (Länge vorneweg, damit unbekannte übersprungen werden können)
    void saveExtraBlocks(std::vector<uint8_t>& buf);
    bool loadExtraBlock(char tag, const uint8_t*& q, const uint8_t* e);
    bool loadedSdVer = false;   // ab 1.85: Spielstand kennt den Stand der Schwefeltiefe je Chunk (Block 'V')
    bool loadedWorldX = false, loadedActiveSulfur = false;  // ab 1.86: Spielstand mit zwei Welten (Block 'X')
    bool loadedScaled = false;  // ab 1.69: Spielstand hat schon zehnfache Leben/Mana (Block 'S'); sonst wird umgerechnet
    bool loadGame();

    // ab 2.03 ausgelagert: Spielstand aus dem Speicher lesen (Datei oder, im Mehrspieler, vom Gastgeber)
    bool loadGameFrom(const std::vector<uint8_t>& buf);

    // Heißluftballons speichern (ab 1.61) |
    void serializeBalloons(std::vector<uint8_t>& buf) const;

    // ab 1.74 Flöße: Anzahl, je Floß Lage, Ausrichtung und Holzart, dann das Floß, auf dem man steht (+1, 0 = keins)
    void serializeRafts(std::vector<uint8_t>& d) const;
    std::vector<Balloon> loadedRafts;
    int loadedRaftRide = -1;

    // ----- ab 1.75: Zusatzblock Q (Spinnenkette, Nachtsicht in Sekunden, besiegte Spinnenköniginnen je Nest) -----
    Stack loadedAcc[Inventory::ACC_SLOTS];
    bool loadedFav[INV_SLOTS] = {};  // ab 1.95  // ab 1.95 Accessoire-Plätze 4..7 aus den Blöcken Q und T (0..3 bleiben ungenutzt)

    // ab 1.76 Essen über den Knopf ESSEN: die Figur isst EAT_TIME Sekunden lang (Kauen, Krümel), erst dann wirkt es.
    // Wer den Platz wechselt, das Inventar öffnet oder den Stapel verliert, bricht ab und behält das Stück.
    static constexpr float EAT_TIME = 1.25f;
    void serializeCave175(std::vector<uint8_t>& d) const;
    void deserializeCave175(const uint8_t* p, const uint8_t* e);
    bool deserializeRafts(const uint8_t*& p, const uint8_t* e);
    static bool deserializeBalloons(const uint8_t*& q, const uint8_t* e, std::vector<Balloon>& out, int& ride);

    // Weltplätze: bis zu 3 Welten, jede mit eigenem, zufällig erzeugtem Seed |
    void migrateOldSave();
    void refreshSlots();

    // ----- ab 1.70 Vorschaubild je Welt: quadratischer Ausschnitt aus der Bildmitte (ohne Bedienelemente), 96 x 96 Punkte -----
    static constexpr int THUMB = 96;
    std::vector<uint8_t> thumbPix[NUM_WORLDS];  // RGB, oberste Zeile zuerst; leer = noch kein Bild
    GLuint thumbTex[NUM_WORLDS] = {};
    bool thumbDirty[NUM_WORLDS] = {}, thumbUnsaved = false;
    double thumbNextT = 0.0;
    bool menuAfterThumb = false;  // MENU gedrückt: im nächsten Bild noch das Vorschaubild aufnehmen, dann ins Hauptmenü
    std::string thumbPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".thumb"; }
    void loadThumb(int slot);
    void saveThumb();

    // ab 2.09 Welt in den ersten freien Platz kopieren (Spielstand, Einstellungen, Vorschaubild); Name + " KOPIE"
    bool copyWorld(int from);
    void renameWorld(int slot, const std::string& name);

    // ab 2.06 Welt exportieren und importieren | Eine Welt ist ihr Spielstand (.sav), ihre Einstellungen (.cfg) und ihr Vorschaubild (.thumb)
    static bool readFileAll(const std::string& path, std::vector<uint8_t>& out);
    static bool writeFileAll(const std::string& path, const std::vector<uint8_t>& d);
    bool packWorld(int slot, std::vector<uint8_t>& out);
    bool unpackWorld(const std::vector<uint8_t>& in, int slot);
    int freeWorldSlot() const { for (int i = 0; i < NUM_WORLDS; ++i) if (!slotInfo[i].exists) return i; return -1; }
    int xferMode = 0;  // 1 Export läuft, 2 Import läuft (Android zeigt die Dateiauswahl)
    std::string xferPath() const { return dataDir() + (xferMode == 1 ? "/export.dvw" : "/import.dvw"); }

    // Dateiauswahl von Android öffnen (false: geht nicht, z
    bool worldXferStart(const char* modeName, const std::string& path, const std::string& name);
    void exportWorld(int slot);
    void importWorld();

    // jedes Bild im Menü: ist die Dateiauswahl fertig?
    void pollWorldXfer();
    // ab 2.18: Welten als Datei importieren und exportieren nur auf Android (Dateiauswahl des Systems). Auf der Xbox gibt es dafür
    // keinen Weg für Spieler, dort fehlen beide Knöpfe.
#if defined(DVH_UWP)
    static constexpr bool kWorldFiles = false;
#else
    static constexpr bool kWorldFiles = true;
#endif
    void deleteWorld(int i);
