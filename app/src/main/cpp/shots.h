// ===================== ab 2.36: Weltbilder (Knopf SCREENSHOT im Weltmenü) und die GALERIE im Hauptmenü =====================
// Teil von struct Game (siehe game.h). Der Code dazu steht in shots.cpp.
// Ein Weltbild zeigt einen quadratischen Ausschnitt der Welt schräg von oben (isometrisch: 45 Grad gedreht, 30 Grad geneigt, ohne
// Fluchtpunkt), in der Mitte steht der Spieler. Der Ausschnitt ist ringsum glatt geschnitten, man sieht Erdschichten und Höhlen.
// Spieler und Wolken sind nicht darauf, das Licht ist immer das des Tages.
// Ablauf: Beim Antippen werden die geladenen Chunks kopiert. Ein eigener Thread erzeugt, was fehlt, und baut die Flächen; der
// Haupt-Thread zeichnet sie nach und nach in ein eigenes großes Bild (isoTick, wenige Millisekunden je Bild), liest es zurück,
// und derselbe Thread schreibt die PNG-Datei. Das Spiel läuft solange weiter.
    static constexpr int ISO_L = 208;  // Seitenlänge des Ausschnitts in Blöcken
    struct IsoJob {
        std::thread th;
        std::atomic<bool> stop{false}, meshed{false}, saved{false}, failed{false};
        std::mutex mu;
        std::deque<Mesh> out;                 // fertige Chunks für den Haupt-Thread
        std::atomic<int> done{0};
        int total = 0;
        // Eingabe für den Thread
        std::unordered_map<int64_t, std::shared_ptr<Chunk>> have;
        std::vector<std::pair<int64_t, std::vector<uint8_t>>> parked;
        std::vector<World::NetChange> net;
        std::unordered_map<int64_t, int> sdVer;
        uint32_t seed = 0; int terrain = 0, worldMode = 0, x0 = 0, z0 = 0;
        // Zeichnen
        GLuint fbo = 0, col = 0, dep = 0;
        int a = 8, w = 0, h = 0, readY = 0, phase = 0;  // a = halbe Breite eines Blocks im Bild; phase 0 Chunks, 1 Wasser, 2 lesen, 3 schreiben
        float m[16] = {};
        std::vector<Vertex> mobs;
        struct W { std::vector<Vertex> v; std::vector<uint32_t> i; float d; };
        std::vector<W> water;
        std::vector<uint8_t> px;
        // Ausgabe
        std::string name, world, path;
        int ow = 0, oh = 0;
        ~IsoJob() { stop = true; if (th.joinable()) th.join(); }
    };
    std::unique_ptr<IsoJob> iso;
    GLuint isoProg = 0, isoVao = 0, isoVbo = 0, isoIbo = 0;
    GLint uIsoM = -1, uIsoTex = -1, uIsoA = -1, uIsoO = -1;
    double isoNoteT = 0.0;
    void isoStart();                       // Knopf SCREENSHOT
    void isoTick();                        // jedes Bild, vor allem anderen Zeichnen
    void isoCancel();                      // Grafikkontext verloren oder Spielende
    static void isoWork(IsoJob& J);        // im eigenen Thread: Chunks erzeugen und meshen
    static void isoWrite(IsoJob& J);       // im eigenen Thread: zuschneiden, PNG und Vorschaubild schreiben
    bool isoTarget(IsoJob& J);
    void isoDraw(IsoJob& J, const std::vector<Vertex>& v, const std::vector<uint32_t>* i);
    void shotToDevice(const std::string& path, const std::string& file);  // in die Bilder des Geräts kopieren

    // ----- Galerie -----
    struct Shot { std::string name, world; long long when = 0; int w = 0, h = 0; };
    std::vector<Shot> shots;               // neueste zuerst
    bool shotsLoaded = false;
    static constexpr int GAL_COLS = 3, GAL_ROWS = 2, GAL_PAGE = GAL_COLS * GAL_ROWS, GAL_TH = 480;  // GAL_TH: Breite der Vorschaubilder
    int galPage = 0, galView = -1;         // galView: groß gezeigtes Bild (-1 = Übersicht)
    int galZoom = 0;                       // 0 ganz, 1..3 vergrößert
    float galX = 0.5f, galY = 0.5f, galDX = 0.f, galDY = 0.f; bool galDrag = false;
    double galDelT = -1e9;                 // LOESCHEN einmal angetippt
    struct GalTex { GLuint id = 0; int w = 0, h = 0; std::string name; };
    GalTex galTh[GAL_PAGE], galBig;
    struct GalLoad { std::thread th; std::atomic<bool> done{false}; std::string name; std::vector<uint8_t> rgb; int w = 0, h = 0; bool ok = false; ~GalLoad() { if (th.joinable()) th.join(); } };
    std::unique_ptr<GalLoad> galLoad;      // das große Bild wird im Hintergrund ausgepackt
    std::string shotFile(const std::string& name, const char* ext) const { return dataDir() + "/shot_" + name + ext; }
    std::string shotsPath() const { return dataDir() + "/shots.txt"; }
    void loadShots();
    void saveShots() const;
    void openGallery();
    void galClose();                       // Texturen freigeben
    void galLoseGL() { for (GalTex& t : galTh) t = GalTex(); galBig = GalTex(); isoProg = isoVao = isoVbo = isoIbo = 0; }
    int galPages() const { return std::max(1, (int(shots.size()) + GAL_PAGE - 1) / GAL_PAGE); }
    struct GalGeo { float x0, y0, cw, ch, gx, gy, navS, navY, prevX, nextX, bx[4], by, bw, bh; };
    GalGeo galGeo() const;
    void galCell(const GalGeo& g, int k, float& x, float& y) const { x = g.x0 + float(k % GAL_COLS) * (g.cw + g.gx); y = g.y0 + float(k / GAL_COLS) * (g.ch + g.gy); }
    void galSetView(int i);
    void galFit(int w, int h, float& x, float& y, float& dw, float& dh);
    void galUpload(GalTex& t, const std::string& name, const uint8_t* rgb, int w, int h);
    void drawGallery();
    void galTap(float x, float y);
    void galMove(float x, float y);
    void galBack();
    void galPad();                         // rechter Stick verschiebt, LB/RB blättert
