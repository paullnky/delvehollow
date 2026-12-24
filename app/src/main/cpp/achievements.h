// Erfolge: Auslöser, Einblendung und die Seite ERFOLGE.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in achievements.cpp. Die Liste der Erfolge steht in core/AchievementList.h (dort auch, wie man einen neuen ergänzt).

    ach::Store achv;
    bool achDirty = false;
    std::string achPath() const { return dataDir() + "/erfolge.dat"; }
    void loadAch() { achv.load(achPath()); }
    void saveAch() { if (achDirty) { achDirty = false; achv.save(achPath()); } }
    // zählt diese Welt? (nicht mit ALLE ROHSTOFFE, UNENDLICH LEBEN UND MANA, NOCLIP oder X-RAY)
    bool achOk() const { return mode == Mode::PLAY && worldInit && !godCraft && !godImmortal && !noclip && !xray; }

    void achUnlock(int id);                       // geschafft
    void achAdd(int id, double n);                // Zähler um n erhöhen
    void achMark(int id, int bit);                // eines von mehreren Dingen geschafft (Bit 0..31)
    void achTick(float dt);                       // je Bild im Spiel: Zähler, Ort, Ausrüstung, Uhrzeit, Wetter ...
    void achCrafted(const Recipe& rc);            // etwas hergestellt (Werkbank, Inventar, Amboss)
    void achKill(int type, int hitBy);            // ein Tier oder Gegner ist besiegt; hitBy >= 0 = von diesem Mitspieler
    void achOwned(const Stack& s);                // liegt im Inventar

    GameStats achLast;                            // Stand der Statistik beim letzten Bild (daraus die Zähler)
    uint32_t achEpoch = ~0u;                      // Welt, zu der er gehört
    float achT = 0.f, achLavaT = 0.f, achPrevTime = -1.f, achX = 0.f, achZ = 0.f;
    bool achNight = false, achOnWater = false;    // Nacht läuft seit 22 Uhr; steht mit der Kreuzkette auf dem Wasser
    int achWand = -1;                             // dieser Zauberstab trifft gerade (0 Feuer, 1 Frost, 2 Blitz)
    double achFireT = -100.0;                     // letzter Treffer mit dem Feuerstab (sein Nachschaden zählt mit)

    // ----- Einblendung beim Freischalten -----
    std::vector<int> achQueue;
    double achShowUntil = 0.0;
    void drawAchToast();

    // ----- Seite ERFOLGE -----
    static constexpr int ACH_ROWS = 5, ACH_PER_PAGE = 2 * ACH_ROWS;
    int achCat = 0, achPage = 0;
    struct AchGeo { float tabX[ach::CATS], tabY, tabW, tabH, x[2], y, w, rowH, navS, navY, prevX, nextX; };
    AchGeo achGeo() const;
    static const char* achCatName(int c);
    std::vector<int> achList(int cat) const;      // Nummern der Erfolge einer Rubrik
    int achPages(int cat) const { return std::max(1, (int(achList(cat).size()) + ACH_PER_PAGE - 1) / ACH_PER_PAGE); }
    void openAch() { achCat = 0; achPage = 0; mode = Mode::ACHIEVE; }
    void drawAch();
    void achTap(float x, float y);
    void achSetCat(int c) { achCat = (c + int(ach::CATS)) % int(ach::CATS); achPage = 0; }
