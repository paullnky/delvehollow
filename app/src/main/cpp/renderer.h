// Grafik: Shader, Texturen, Zeichnen der Welt, der Tiere und der Hand, Himmel, Wasser, Schatten, Raytracing und die
// ferne Landschaft (LOD).
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in renderer.cpp.

    android_app* app = nullptr;
    EGLDisplay dpy = EGL_NO_DISPLAY;
    EGLSurface surf = EGL_NO_SURFACE;
    EGLContext ctx = EGL_NO_CONTEXT;
    int W = 1, H = 1;

    // ab 1.73 (Android 15/16 zeichnen jede App bis an den Rand): Ränder für Navigationsleiste und Kameraausschnitt. Das Spiel zeichnet
    // nur im sicheren Bereich (W x H), die Ränder bleiben schwarz.
    int insL = 0, insT = 0, insR = 0, insB = 0;
    double insetsNextT = 0.0;
    bool ready = false, focused = false, worldInit = false;

    GLuint progWorld = 0, progUi = 0, progLine = 0, progSky = 0;

    // ab 1.96: Welt-Programm ohne discard für ganz deckende Flächen; bekommt vor dem Zeichnen die Uniform-Werte von progWorld
    GLuint progSolid = 0;
    GLint uSolidPosOff = -1, uSolidFade = -1, uSolidPosScale = -1;
    using USync = glu::Sync;  // ab 2.19 (core/GlUniforms.h)
    std::vector<USync> uSync;

    // ab 2.19 Option RAYTRACING: Der Strahlen-Code steht im Welt-Shader hinter #ifdef DVH_RT. Nur wenn die Option an ist, werden
    // die Welt-Programme mit ihm gebaut (rtProg); ohne sie ist der Shader derselbe wie zuvor und kostet nichts zusätzlich.
    bool rtOn = false;    // Einstellung RAYTRACING
    bool rtProg = false;  // die Welt-Programme enthalten gerade den Strahlen-Code
    std::string worldFsSource() const;
    std::string worldVsSource() const;
    void initSolidProgram();

    // Uniforms, die progWorld und prog gemeinsam haben (ihre Werte werden vor dem Zeichnen von progWorld übernommen)
    void buildSync(GLuint prog, std::vector<USync>& out) const { glu::buildSync(progWorld, prog, out); }

    // ab 2.10 eigene, schlanke Programme für die ferne Landschaft (ohne und mit Überblendung): Palettenfarbe, Licht, Nebel und
    // ein leichtes Hell-Dunkel je Block (statt des großen Welt-Shaders mit Fließwasser, Ecken-Schatten und Leuchtmaske)
    struct LodProg { GLuint prog = 0; GLint posOff = -1, posScale = -1, fade = -1, dith = -1, dLo = -1, dHi = -1, maskOn = -1; std::vector<USync> sync; };
    LodProg lodProg[2];
    static std::string lodVertexShader();
    void initLodPrograms();
    void syncSolidUniforms() { syncFromWorld(uSync); }  // progSolid muss gerade benutzt werden

    // ab 2.19 aus dem Uniform-Speicher (core/GlUniforms.h) statt mit glGetUniform aus dem Welt-Programm gelesen; geschickt wird
    // nur, was im Ziel noch anders steht
    void syncFromWorld(const std::vector<USync>& list) { glu::syncFrom(progWorld, list); }  // das Zielprogramm muss gerade benutzt werden
    GLint uSkFwd = -1, uSkRight = -1, uSkUp = -1, uSkSun = -1, uSkHor = -1, uSkZen = -1, uSkGlow = -1, uSkGlowAmt = -1;

    // ab 2.04 Nebel in Himmelsfarbe (ab 2.05 im Vertex-Shader), ab 2.05 Farbkurve und Vignette einmal am Ende des Bildes
    GLint uWHor = -1, uWZen = -1, uWGlow = -1, uWSunDir = -1, uWGlowAmt = -1, uFogDir = -1, uBlitGain = -1, uBlitOff = -1, uBlitGamma = -1;
    struct Look { float hor[3], zen[3], glow[3], sunDir[3], glowAmt, gain[3], off[3], vig; };
    Look frameLook{};

    // Werte für dieses Bild: Himmelsfarben für den Nebel, Farbkurve (Farbe * (1 + gain) - off) und Stärke der Vignette
    void computeLook(const daynight::State& ds);
    void applyLookWorld();

    // ab 2.13 Option SCHATTEN (Vorgabe AUS): geworfene Schatten über eine Höhenkarte (core/ShadowMap.h, Welt-Shader sunLit)
    bool shadowsOn = false;
    shadowmap::HeightMap shMap;
    GLuint shTex = 0;
    bool shTexFull = true;  // ganze Karte neu hochladen (neuer Kontext, alles geleert)
    float shStrNow = 0.f;   // Stärke im letzten Bild (für Tests)
    static constexpr int SHADOW_UNIT = 7;
    GLint uShadow = -1, uShL = -1, uShPl = -1, uShMaxH = -1;

    // ----- ab 2.20 Schattenbild (siehe SHD_FS_MAIN): die geworfenen Schatten einmal je Bildpunkt und in halber Auflösung -----
    bool shdOn = true;       // (für Vergleiche abschaltbar: dann rechnet der Welt-Shader wie bis 2.19)
    bool shdProg = false;    // die Welt-Programme schreiben die Maske (DVH_SHD) und die beiden Programme unten gibt es
    bool shdFailed = false;  // auf diesem Gerät nicht möglich: Schatten wie bis 2.19
    bool shdNow = false;     // in diesem Bild
    GLuint progShd = 0, progShdApply = 0;
    GLuint shdMask = 0, shdDepthTex = 0, shdFboB = 0, shdFbo = 0, shdTex = 0;  // Maske, Tiefe als Textur, Bild ohne Tiefe, Schattenbild
    int shdW = 0, shdH = 0;
    std::vector<USync> shdSync;
    GLint uShdInvVP = -1, uShdSize = -1, uShdZ = -1, uShaZ = -1, uShaStr = -1, uShaAtmo = -1;

    // Werte der Strahlen und Schatten für dieses Bild. Mehrere Programme brauchen sie (Welt nur ohne Schattenbild, Schattenbild,
    // Wasser), aber nicht jedes hat jede dieser Uniforms: jedes bekommt sie direkt (shuApply) statt aus dem Welt-Programm.
    struct ShU { GLint rt = -1, rtOrg = -1, rtBox = -1, rtL = -1, rtLN = -1, shL = -1, shPl = -1, shMaxH = -1, farP = -1; };
    ShU shuWorld, shuShd, shuWater;
    float frRt = 0.f, frRtOrg[3] = {0.f, 0.f, 0.f}, frRtBox[3] = {0.f, 0.f, 0.f}, frShL[3] = {0.f, 1.f, 0.f}, frShPl[2] = {0.f, 0.f}, frShMaxH = 0.f;
    int frRtLN = 0;
    static ShU shuLookup(GLuint prog);

    // ab 2.20 mit RAYTRACING: eigenes Programm für das Wasser. Nur es enthält die Spiegelungen, und es hat kein discard
    // (durchsichtige Stellen blendet die Mischung ohnehin aus): verdecktes Wasser fällt so vor der Rechnung weg.
    GLuint progWater = 0;

    // ----- ab 2.21 Wellen auf dem Wasser (core/Ripples.h): Einstellung WELLEN unter GRAFIK, Vorgabe AN -----
    bool wavesOn = false;  // ab 2.32 Vorgabe AUS (2.21 bis 2.31: AN)
    ripple::Field rip;
    GLuint ripTex = 0;
    bool ripTexDirty = true;
    GLint uRip = -1;
    static constexpr int RIP_UNIT = 12;
    uint32_t ripMapVer = ~0u;
    double ripWetT = 0.0;
    float ripStepT = 0.f, ripRainAcc = 0.f;
    bool ripInWater = false;

    // einmal je Bild im Spiel: Fenster dem Spieler nachführen, Stöße einsammeln, weiterrechnen
    void ripUpdate(float dt);

    // Textur anlegen bzw. den neuen Stand hochladen (vor dem Wasser-Durchgang)
    void ripBind();
    bool rtReflOff = false;  // (für Messungen: Wasser ohne Spiegelungen zeichnen)
    GLint uWaterPosOff = -1, uWaterFade = -1;
    std::vector<USync> waterSync;
    void initWaterProgram();
    static constexpr int SHD_DEPTH_UNIT = 8, SHD_MASK_UNIT = 9, SHD_BUF_UNIT = 10;
    void shdFreeTargets();

    // Die beiden Programme bauen (nach progWorld, mit dessen Stand von rtProg). false = nicht möglich
    bool shdBuildPrograms();

    // Maske, Tiefe als Textur und das Schattenbild für ein Zwischenbild der Größe w x h; hängt Maske und Tiefe an fbo (dessen Farbtextur fboColor es schon gibt). false = auf ...
    bool shdCreateTargets(GLuint fboMain, GLuint color, int w, int h);
    void shdDrawBuffers(bool mask);

    // Nach der Welt (Maske und Tiefe stehen): Schatten berechnen und auf das Bild legen
    void shdCompose(const float* mvpWorld, float zNear, float zFar);
    // ab 2.33 ferne Schatten aus dem letzten Bild (SHD_REUSE)
    GLuint shdPrevTex = 0;            // Schattenbild des letzten Bildes
    bool shdHistOk = false, shdReuseOn = true;
    GLint uShdPrevVP = -1, uShdHist = -1;
    float shdPrevMvp[16] = {}, shdPrevOrg[2] = {}, shdPrevL[3] = {}, shdPrevRt = 0.f;
    double shdPrevT = 0.0;
    uint32_t shdFrame = 0;
    void shdHistSwap();
    void shdHistUniforms(const float* mvpWorld);

    // ab 2.15 höchste Spalte im Schattenbereich (130 Blöcke um den Spieler); neu berechnet, wenn sich die Karte geändert hat
    // oder der Spieler 8 Blöcke weiter ist
    float shMaxH = float(CY);
    uint32_t shMaxVer = ~0u;
    int shMaxX = INT32_MIN, shMaxZ = INT32_MIN;
    float shadowMaxHeight(float px, float pz);
    void shadowChunk(int cx, int cz);
    void shadowUnload(int cx, int cz);

    // Textur anlegen bzw. ganz hochladen und an ihre Einheit binden (nur wenn Schatten gerade gezeichnet werden)
    void shadowBind();

    // ----- ab 2.19 Option RAYTRACING (Vorgabe AUS; core/RayTrace.h, Welt-Shader DVH_RT) -----
    // Die Blöcke um den Spieler liegen als 3D-Textur auf der Grafikeinheit (ein Byte je Block, 256 x 256 Spalten, umlaufend),
    // dazu ein grobes Gitter aus 4 x 4 x 4 Blöcken und eine kleine Tabelle der Kacheln je Material. Gefüllt wird je Chunk, sobald
    // er ein Mesh hat: nach jedem neuen Mesh (also auch nach Bauen und Abbauen) noch im selben Bild, sonst ein paar Chunks je
    // Bild, die nächsten zuerst. rt::REACH Chunks um den Spieler nutzen die Strahlen, ein Ring mehr wird vorab gefüllt.
    bool rtNow = false;  // in diesem Bild wird mit Strahlen gezeichnet (Daten vollständig, Oberwelt, kein X-Ray)
    GLuint rtVoxTex = 0, rtCoarseTex = 0, rtLutTex = 0;
    uint32_t rtLutVer = 0;
    rt::Materials rtMats;
    rt::Slot rtSlots[rt::CN * rt::CN];
    static constexpr int RT_VOX_UNIT = 2, RT_COARSE_UNIT = 3, RT_LUT_UNIT = 4;
    static constexpr int RT_L2_UNIT = 11;  // ab 2.20 dritte Stufe (16 x 16 x 16 Blöcke je Zelle)
    GLuint rtL2Tex = 0;
    GLint uRt = -1, uRtOrg = -1, uRtBox = -1;
    int rtUploads = 0;       // (für Tests und Messungen)

    // die nächsten Lichtquellen um die Kamera (Fackeln, Lampen, Leuchtpilze, Schwefelkristalle, brennende Öfen) und das Licht in
    // der Hand: Der Shader schickt vom Pixel einen Strahl zur stärksten und dämpft ihr Licht, wo ein Block im Weg steht (rtLightVis)
    static constexpr int RT_LIGHTS = 16;
    GLint uRtL = -1, uRtLN = -1;
    float rtLights[RT_LIGHTS * 4] = {};
    int rtLightN = 0;
    void shuApply(const ShU& u);
    void rtGatherLights(const V3& cam);
    int rtLeft = 0;          // ab 2.33 so viele Chunks fehlten beim letzten Bild
    bool overlayRender = false;  // ab 2.35 Bild hinter dem Weltmenü und seinen Seiten
    GLuint ovlTex = 0; int ovlW = 0, ovlH = 0; bool ovlShot = false;  // dieses Bild, einmal aufgenommen
    bool warmRender = false;  // ab 2.33 Bild hinter dem Ladebildschirm
    bool rtBehind = true;    // beim letzten Bild fehlten noch Chunks: mehr je Bild nachholen
    void rtResetSlots() { for (rt::Slot& sl : rtSlots) sl = rt::Slot(); rtBehind = true; }

    // neuer Grafik-Kontext: die Texturen sind weg
    void rtLoseGL();
    void rtFreeTextures();

    // Texturen anlegen (leer) und an ihre Einheiten binden; dort bleiben sie (alles andere nutzt die Einheiten 0, 1, 5, 6, 7)
    void rtEnsureTextures();

    // einen Chunk übertragen (c) bzw. seine Stelle leeren (nullptr)
    void rtWrite(int cx, int cz, const Chunk* c);

    // der Chunk hat ein neues Mesh oder ist nicht mehr gezeichnet: seine Stelle beim nächsten rtUpdate prüfen (übertragen wird nur, wenn sich seine Blöcke geändert haben; ein ...
    void rtDirty(int cx, int cz);

    // einmal je Bild, ganz am Anfang des Zeichnens (vor dem ersten Zeichenaufruf: eine Textur mitten im Bild zu ändern zwingt die Grafikeinheit, das angefangene Bild zu ...
    bool rtUpdate(int pcx, int pcz);

    // ===================== ab 2.24 RAYTRACING: ULTRA =====================
    // Die dritte Stufe der Einstellung RAYTRACING (AUS, AN, ULTRA). Shader und Ablauf: siehe RTX_LIB weiter oben.
    bool rtUltra = false;     // Einstellung RAYTRACING: ULTRA
    bool rtxProg = false;     // die Programme sind in der Fassung ULTRA gebaut
    bool rtxFailed = false;   // auf diesem Gerät nicht möglich: es bleibt bei der Stufe AN
    bool rtxNow = false;      // in diesem Bild
    bool rtVoxExt = false;    // die Blockdaten auf der Grafikeinheit haben zwei Bytes je Block (Code, Form)
    static constexpr int RT_SHAPE_UNIT = 13, RTX_OBJ_UNIT = 14, RTX_CLOUD_UNIT = 15, RTX_REFL_UNIT = 16, RTX_GI_UNIT = 17,
                         RTX_GIRAW_UNIT = 18, RTX_GIAUX_UNIT = 19, RTX_HIST_UNIT = 20, RTX_HISTAUX_UNIT = 21, RTX_SCENE_UNIT = 22;
    rt::Shapes rtShapes;
    uint32_t rtShapeVer = 0;
    lod::TileColors rtxTileCol;  // mittlere Farbe je Kachel (für das Licht, das von Flächen zurückfällt)
    GLuint rtShapeTex = 0, rtxObjTex = 0, rtxCloudTex = 0;

    // Zwischenbilder: Spiegelungen (halbe Auflösung, zweites Ziel des Schattenbilds), zurückgeworfenes Licht (ein Viertel; zwei
    // im Wechsel: das eine ist das Ergebnis des letzten Bildes) samt Entfernung, geglättetes Ergebnis, Bild der Welt ohne Wasser
    GLuint rtxReflTex = 0, rtxGiTex[2] = {0, 0}, rtxAuxTex[2] = {0, 0}, rtxGiFbo[2] = {0, 0}, rtxBlurTex = 0, rtxBlurFbo = 0;
    GLuint rtxBlur2Tex = 0, rtxBlur2Fbo = 0;  // ab 2.26: zweiter Durchgang des Glättens (sein Ergebnis kommt aufs Bild)
    GLuint rtxSceneTex = 0, rtxSceneFbo = 0;
    int rtxQW = 0, rtxQH = 0, rtxCur = 0;
    bool rtxHistOk = false;
    GLuint progRtxGi = 0, progRtxBlur = 0, progRtxRefl = 0, progRtxShaft = 0;
    std::vector<USync> rtxGiSync;
    ShU shuGi;
    struct RtxU { GLint obS = -1, obI = -1, obN = -1, cloud = -1, cloudCol = -1; };
    RtxU rtxUShd, rtxUWater;
    GLint uRxHand = -1, uRxWet = -1, uRxCaust = -1, uRxRip = -1, uRxGiK = -1, uWaterGSize = -1, uWaterZNF = -1, uRtx = -1, uRxGloss = -1;
    bool rtxGlossMats = false;  // unter den Materialien der Umgebung ist ein glänzendes
    GLint uGiInvVP = -1, uGiPrevVP = -1, uGiSize = -1, uGiZ = -1, uGiFrame = -1, uGiSun = -1, uGiAmb = -1, uShaftCol = -1, uGiUw = -1, uGiFog = -1;
    GLint uBlurK = -1, uBlurDir = -1, uBlurRay[3] = {-1, -1, -1}, uShaRay[3] = {-1, -1, -1};  // ab 2.26 (RTX_BLUR_FS, RTX_APPLY_FS)
    float rtxPrevMvp[16] = {}, rtxPrevOrg[3] = {0.f, 0.f, 0.f};
    bool rtxPrevValid = false;
    uint32_t rtxFrame = 0;

    // (einzeln abschaltbar: für Tests und Messungen)
    bool rtxGiOn = true, rtxShaftOn = true, rtxReflOn = true, rtxCaustOn = true, rtxObjOn = true, rtxCloudOn = true, rtxRefrOn = true;
    float rtxShaftNow = 0.f;  // Stärke der Lichtstrahlen in diesem Bild
    float rtxGiK = 2.0f, rtxShadowK = 1.35f, rtxShaftK = 0.34f;  // Stärken (für Tests verstellbar)
    float rtxGiN = 20.f;  // ab 2.26: über so viele Bilder wird das zurückgeworfene Licht gemittelt (bis 2.25 entsprach es rund 10)

    // Mit ULTRA sind die Schatten kräftiger als sonst (das zurückgeworfene Licht hellt sie wieder auf)
    float rtxShadowStr() const { return std::min(0.85f, shStrNow * rtxShadowK); }
    float rtxSunCol[3] = {0.f, 0.f, 0.f}, rtxAmbCol[3] = {0.f, 0.f, 0.f}, rtxShaftCol[3] = {0.f, 0.f, 0.f};
    static RtxU rtxULookup(GLuint prog);
    void rtxUApply(const RtxU& u);
    void rtxFreePrograms();

    // die weiteren Programme der Stufe ULTRA (lib = Kopf und Schattenfunktionen des Welt-Shaders). false = nicht möglich
    bool rtxBuildPrograms(const std::string& lib);
    void rtxLoseTargets();
    void rtxFreeTargets();

    // Zwischenbilder für ein Bild der Größe w x h (shdW, shdH und shdFbo stehen schon). false = nicht möglich
    bool rtxCreateTargets(int w, int h);

    // ----- Tiere, Mitspieler und die eigene Figur als Quader (core/Mobs.h: RtBox) -----
    // Einmal je Bild, vor dem Zeichnen: die nächsten Figuren noch einmal bauen (nur ihre Quader werden gebraucht) und als kleine
    // Textur hochladen. Der Shader prüft je Strahl erst die Kugel um eine Figur, dann ihre Quader.
    static constexpr int RTX_GROUPS = 16, RTX_GROUP_BOXES = 14, RTX_BOX_ROWS = 256;
    float rtxObS[RTX_GROUPS * 4] = {}, rtxObI[RTX_GROUPS * 4] = {};
    int rtxObN = 0, rtxObBoxes = 0;
    std::vector<const Mob*> rtxObMobs;  // die Tiere, die in diesem Bild dabei sind (sie brauchen keinen runden Schatten)
    void rtxCollectObjects(const V3& cam, float orgX, float orgZ);

    // ----- Wolken: welche Zellen um den Spieler Wolke sind (wie clouds::build), für ihre Schatten und Spiegelbilder -----
    int rtxCloudCi = 1 << 30, rtxCloudCj = 0;
    uint32_t rtxCloudSeed = 0;
    float rtxCloudU[4] = {0.f, 0.f, 0.f, 0.f}, rtxCloudC[3] = {1.f, 1.f, 1.f};
    void rtxCloudUpdate(const daynight::State& ds, float orgX, float orgZ);

    // die Durchgänge | Nach der Welt (statt shdCompose): Schatten, Spiegelungen glänzender Flächen, zurückgeworfenes Licht berechnen und auf das Bild legen. full = in diesem ...
    void rtxCompose(const float* mvpWorld, float zNear, float zFar, bool full, bool underWater);

    // Vor dem Wasser: das Bild der Welt in halber Auflösung kopieren
    void rtxSceneCopy();

    // Am Ende der Welt (vor der Hand): die Lichtstrahlen dazuzählen
    void rtxShafts();
    bool contrastHigh = true;  // ab 2.06 Option KONTRAST: HOCH = Farbkurve und Vignette (kostet Leistung), NORMAL = wie bis 2.03; ab 2.11 Vorgabe HOCH
    bool gradeInBlit = false;  // Farbkurve schon beim Vergrößern des Zwischenbilds angewandt

    // Farbkurve über das fertige Weltbild: zwei Flächen über den ganzen Bildschirm, nur Mischen, ohne Textur (1. Farbe * (1 + gain), 2. minus off)
    void drawColorCurve();

    // Vignette: nur ein schmaler Ring am Bildrand (innen durchsichtig, außen dunkel), nicht jedes Pixel
    void drawVignette();
    GLint uHand = -1, uTexAlpha = -1, uTexTint = -1, uTint = -1, uGhost = -1, uGamma = -1, uFade = -1, uNv = -1;
    GLint uGhostN = -1;  // ab 2.19 Zahl der belegten Geisterlichter
    GLint uTime = -1, uCaveFog = -1, uWaterFog = -1, uUnder = -1, uWater = -1, uEmit = -1, uEmitAll = -1, uCamOpen = -1, uCut = -1;  // ab 1.79
    GLint uEmitA = -1;  // ab 2.28
    GLint uFlowCells = -1;  // ab 1.80
    GLint uWaterCell = -1;  // ab 2.16
    GLint uFlowCells2 = -1, uMistCell = -1;  // ab 1.81
    GLint uPosScale = -1, uPosOff = -1;  // ab 1.65
    GLint uMvp = -1, uCam = -1, uFog = -1, uSky = -1, uAmb = -1, uRes = -1, uColor = -1;
    GLint uTexW = -1, uTexU = -1, uUseTex = -1, uAlpha = -1, uLMvp = -1, uLColor = -1;
    GLint uDith = -1, uDLo = -1, uDHi = -1, uLodMaskOn = -1, uOrg = -1;  // ab 1.99 Überblendung
    static constexpr int LOD_NOISE_UNIT = 5, LOD_MASK_UNIT = 6;
    GLuint tex = 0;  // Textur-Atlas
    GLuint emitTex = 0;  // ab 1.79 Leuchtmaske zum Atlas (Einheit 1)
    GLuint progBlit = 0;
    GLint uBlitTex = -1;  // ab 1.79 Zwischenbild auf den Bildschirm
    std::unordered_map<int64_t, GpuChunk> gpu;
    std::vector<V3> stars;
    float frameMvp[16] = {0};  // ab 1.67: Welt -> Bildschirm (Schadenszahlen, Wegpunkte)

    // ab 1.82 Bezugspunkt der Welt beim Zeichnen (ganzzahlig, nahe der Kamera): alles wird relativ dazu gerechnet, damit es auch
    // weit vom Ursprung (Schwefeltiefe bei x um 49000) genau bleibt (sonst flimmern die Abbau-Risse und die Zielmarkierung)
    float rOrg[3] = {0.f, 0.f, 0.f};
    void posOffWorld() { glUniform3f(uPosOff, -rOrg[0], 0.f, -rOrg[2]); }

    // ----- Optionen (Hauptmenü): Sichtweite 4-16 Chunks, Lautstärke 0-100; gespeichert in options.cfg -----
    int viewR = 8;
    // Radius der geladenen Chunks (= Sichtweite); ab 1.99 mit LOD höchstens 8 Chunks, dahinter die Detailstufen
    // ab 2.32 auf der Xbox echte Chunks bis 12 (sonst 8): der Wechsel zum LOD liegt weiter weg
#if defined(DVH_UWP)
    static constexpr int kRealChunks = 12;
#else
    static constexpr int kRealChunks = lod::REAL_CHUNKS;
#endif
    int fullR() const { return lodActive() ? std::min(viewR, kRealChunks) : viewR; }
    bool lodOn = true;  // ab 1.99 Option LOD (Grafik); ab 2.11 Vorgabe AN
    bool lodActive() const { return lodOn; }  // ab 2.12 auch im Schwefelbruch (bis 2.11 dort aus: alles bis zur Sichtweite echt)
    int volumePct = 80;
    bool musicAlways = false;    // ab 1.85: Musik immer an (nach jedem Stück nur ein paar Sekunden Pause)
    int musicPct = 30;           // ab 1.50: Musiklautstärke (eigener Regler); ab 1.82 Vorgabe 30 (vorher 60)
    int brightPct = 50;          // ab 1.55: Helligkeit (50 = normal)

    // Helligkeit -> Exponent fürs Licht im Shader: 0 -> 1,6 (dunkler), 50 -> 1, 100 -> 0,45 (dunkle Stellen deutlich heller)
    float brightGamma() const { const float b = brightPct / 100.f; return b <= 0.5f ? 1.6f - 1.2f * b : 1.f - 1.1f * (b - 0.5f); }
    bool keepInv = false;        // Welt-Einstellung "Inventar behalten": beim Tod bleibt alles im Inventar (samt Rüstung)
    bool legacyKeepInv = false;
    int fpsLimit = 60;           // ab 1.47: Bildrate begrenzen (30..120); ab 2.07 Vorgabe 60 statt 120 (spart Akku und Wärme)
    bool autoJump = false;       // ab 1.47: automatisch über 1 Block hohe Kanten springen
    bool showFps = false;       // ab 1.64: Bilder pro Sekunde in der Ecke anzeigen (Option, standardmäßig aus)
    bool showPerf = false;      // ab 1.96: Leistungsanzeige (Bildzeiten, Rechenzeit, Chunks, Dreiecke, Speicher; Option, standardmäßig aus)
    int fovDeg = 70;            // ab 1.64: Sichtfeld (Option 60-120, Vorgabe 70)
    int lookPct = 50;           // ab 1.67: Blickempfindlichkeit (50 = wie bisher)
    float lookMul() const { return 0.25f + 1.5f * float(lookPct) / 100.f; }
    bool showClock = false;     // ab 1.67: Uhr oben anzeigen
    bool lowPerf = false;       // ab 1.67: Leistungsmodus (weniger Partikel, keine Wolken, einfachere Blätter); ab 2.07 = Stufe MITTEL oder HOCH
    int perfLevel = 0;          // ab 2.07 Leistungsmodus: 0 AUS, 1 MITTEL (wie der bisherige Leistungsmodus), 2 HOCH (dazu Laub ohne Löcher)
    bool texRotate = true;      // ab 1.67: richtungslose Kacheln zufällig drehen (Stein, Erde, Sand ...)
    bool invertLook = false;    // ab 1.68: Blick nach oben/unten umkehren
    int uiTransPct = 0;         // ab 1.69: Transparenz der Oberfläche (0 = deckend wie bisher, 100 = sehr durchsichtig)
    static constexpr float LAVA_VIEW = 2.2f;  // ab 1.94 Sichtweite in Lava (Blöcke)
    // ab 2.32 auf der Xbox Vorgabe 70 (auf dem Fernseher war 100 viel zu groß); dort unter eigenem Namen gespeichert ("hudx"),
    // damit die neue Vorgabe auch gilt, wenn schon eine Einstellung mit 100 gespeichert war
#if defined(DVH_UWP)
    int hudPct = 70;
    static constexpr const char* HUD_KEY = "hudx";
#else
    int hudPct = 100;           // ab 1.91: Größe der Spielanzeige (Hotbar, Leben, Knöpfe, Joystick) in Prozent
    static constexpr const char* HUD_KEY = "hud";
#endif
    static constexpr int HUD_MIN = 60, HUD_MAX = 140;
    float gammaInv() const { return 100.f / float(std::max(GAMMA_MIN, std::min(GAMMA_MAX, gammaPct))); }

    // ab 2.18 dynamische Auflösung (Grafik): die Welt wird nur so fein gezeichnet, dass die Bildrate gehalten wird (zwischen 50 %
    // und der Renderqualität); die Bedienelemente bleiben immer in voller Auflösung. Vorgabe auf der Xbox AN, sonst AUS.
    // ab 2.32 nicht mehr in den Optionen und immer aus (auch auf der Xbox): die Welt wird stets in der Renderqualität gezeichnet
    bool dynResOn = false;
    int dynPct = 100;                        // gerade benutzte Auflösung der Welt in Prozent (höchstens renderPct)
    int dynFrames = 0, dynMiss = 0, dynCalm = 0, dynDrop = 0;
    float dynDropMiss = 0.f;
    double dynWin = 0.0, dynLastUp = -1e9, dynHold = 0.0, dynNoDrop = 0.0;
    int worldPct() const { return dynResOn ? std::min(renderPct, dynPct) : renderPct; }
    static constexpr int SND_CATS = SoundSystem::CATS;  // ab 1.68: Lautstärke je Geräuschart (siehe Sound.h)
    int sndPct[SND_CATS] = {100, 100, 100, 100, 100, 100, 20};  // ab 1.73 Wetter (ab 1.82 Vorgabe 20 %, vorher 70 %)
    bool showCoords = false;     // ab 1.61 standardmäßig aus; Option: Koordinaten oben links anzeigen  // früherer globaler Schalter (bis 1.22): Vorgabe für Welten, die noch keine eigene Einstellung haben

    // Einstellungen je Welt (beim Erstellen gewählt, später übers Zahnrad im Startmenü änderbar):
    //  godCraft    = alle Rohstoffe: das Rezeptbuch wird zum Katalog aller Blöcke und Items, alles gratis
    //  godImmortal = unsterblich: kein Schaden (Fallen, Lava, Brennen)
    bool godCraft = false, godImmortal = false;
    bool peaceful = false;  // ab 1.47: Schwierigkeit friedlich (Welt-Einstellung)

    // ab 1.77: Handlicht auch von einer Fackel, die in der Hotbar ausgewählt ist (wie in der Zweithand); 1 Fackel, 2 Phantomfackel
    float handLightKind() const;  // ab 1.76: auch wer unsterblich ist, wird nicht angegriffen
    bool noclip = false, xray = false;  // ab 1.70: durch Blöcke fliegen (Höhensteuerung wie im Ballon) / nur Erze sehen
    int dayMode = 0;  // ab 1.71: 0 Tag-Nacht-Wechsel, 1 immer Tag, 2 immer Nacht
    int weatherMode = 0;  // ab 1.72: 0 normal (ab und zu), 1 immer an, 2 immer aus
    weather::State wx;          // ab 1.72 Wetter
    weather::Heights wxH;
    float wxExposure = 0.f;     // offener Himmel über dem Spieler (für die Geräusche)
    std::vector<Vertex> wxV;
    int createSlot = -1;                       // Welt, die gerade auf dem Erstellen-/Einstellungs-Bildschirm eingerichtet wird
    bool createExisting = false;               // true = Einstellungen einer vorhandenen Welt (Zahnrad), false = neue Welt

    // ab 1.47: peaceful = Schwierigkeit "friedlich" (Tiere greifen nicht an); biome = beim Erstellen gewähltes Start-Biom (-1 = zufällig)
    struct WorldCfg { bool craft = false, immortal = false, keep = false, peaceful = false, noclip = false, xray = false; int dayMode = 0; int weather = 0; int biome = -1;  // noclip/xray ab 1.70, dayMode ab 1.71, weather ab 1.72
                       int terrain = -1; std::string name;
                       long long lastPlayed = 0; double playSec = 0.0; int day = 0; };  // day ab 2.34 (0 = noch nicht gezählt)  // name ab 1.68; lastPlayed (Unix-Zeit) und playSec ab 2.09  // terrain (ab 1.63 als mountains=1): Geländestand der Welt, -1/0 = wie bis 1.62
    WorldCfg newCfg;

    // Einstellungen je Welt in worldN.cfg (neben worldN.sav), damit das Startmenü sie ohne Laden der Welt ändern kann
    static constexpr int WORLD_NAME_MAX = 16;
    float fogEnd() const { return viewR * 16.f - 6.f; }  // Nebel verdeckt das Ende der geladenen Chunks

    // ----- ab 1.81 Schwefeltiefe: Himmel und Nebel -----
    // Grüner, dunstiger Himmel ohne Sonne, Mond, Sterne und Wolken; immer gleich hell (kein Tag und keine Nacht). Der Nebel ist
    // grün und dichter als in der Oberwelt, unten in den Schluchten am dichtesten (über den Sudbecken).
    bool sulfurView = false;
    static void sulfurSky(daynight::State& ds);
    static float sulfurFogMul(float camY);
    void applyOptions();
    void makeStars();

    // EGL | ab 2.19: das Welt-Programm samt seinen Abkömmlingen (ohne discard, ferne Landschaft) bauen, alle Orte holen und die festen Werte setzen
    void initWorldPrograms();

    // Einstellung RAYTRACING umschalten; die Programme werden vor dem nächsten Bild neu gebaut (siehe frame)
    void setRaytracing(bool on) { rtOn = on; }
    void setRtLevel(int level) { rtOn = level > 0; rtUltra = level > 1; }  // ab 2.24: 0 AUS, 1 AN, 2 ULTRA
    int rtLevel() const { return !rtOn ? 0 : (rtUltra && !rtxFailed ? 2 : 1); }
    void applyRaytracing();
    bool initGL(ANativeWindow* win);
    void termGL();
    void clearGpu();

    // ab 1.88: der Ladebildschirm erscheint sofort nach dem Antippen. Die eigentliche Arbeit (Welt zurücksetzen, Spielstand
    // lesen) beginnt erst, wenn er mindestens ein Bild lang zu sehen war (Stufe -2); vorher wirkte es, als passiere nichts.
    int pendingStartSlot = -1, pendingStartFrames = 0;

    // Ausschnitt aus dem gerade gezeichneten Bild (nach der Welt, vor Hand und Bedienelementen) lesen und verkleinern
    // ----- ab 1.79 Renderqualität: die Welt in ein kleineres Zwischenbild zeichnen, dann bildschirmfüllend vergrößern -----
    // (als Textur auf einer Fläche, nicht per Blit; die Oberfläche wird danach in voller Auflösung darüber gezeichnet)
    int renderPct = 100;  // 50..100 % der Auflösung je Achse
    GLuint fbo = 0, fboColor = 0, fboDepth = 0;
    int fboW = 0, fboH = 0;
    bool fboOn = false, fboFailed = false;
    bool fboGbuf = false;  // ab 2.20 das Zwischenbild hat Maske und Tiefe als Textur (Schattenbild)
    bool fboRtx = false;   // ab 2.24 ... und die Zwischenbilder der Stufe ULTRA

    // Zeichenbereich: im Zwischenbild dessen ganze Fläche, sonst der sichere Bereich des Bildschirms
    void screenViewport();
    void freeFbo();
    int fboDepthBits = 0;  // ab 2.01 (Tests)
    bool ensureFbo(int w, int h, bool gbuf = false);

    // vor dem Zeichnen der Welt: ins Zwischenbild umlenken (bei 100 % nichts) | ab 2.18 dynamische Auflösung | Bildwiederholrate der Anzeige (Xbox: vom Fernseher; Mac: vom ...
    float displayHz() const;
    float dynTargetFps() const { const float hz = displayHz(); return fpsLimit < FPS_MAX ? std::min(float(fpsLimit), hz) : hz; }

    // Einmal je Bild im Spiel mit der echten Zeit seit dem letzten Bild
    void dynResUpdate(double frameT);

    // ----- ab 2.28 Einstellungen GLUEHEN, FILMLOOK, LICHTFARBEN, NEBEL und (2.29) WIND, siehe den Kommentar vor ATMO_PRE_FS.
    // Ab 2.32 nicht mehr in den Optionen (der Reiter EFFEKTE ist entfernt): sie bleiben aus. Nur noch WOLKEN steht unter GRAFIK. -----
    bool fxGlowOn = false;    // GLUEHEN (options.cfg: glow)
    bool fxFilmOn = false;    // FILMLOOK (filmlook)
    bool fxLightOn = false;   // LICHTFARBEN (lightcolors)
    bool fxFogOn = false;     // NEBEL (fog)
    bool fxCloudsOn = false;  // ab 2.29 WOLKEN: REALISTISCH statt der flachen Kästen; ab 2.35 Vorgabe NORMAL (options.cfg: clouds3)
    bool fxWindOn = false;    // ab 2.29 WIND (wind): Pflanzen und Laub bewegen sich
    GLint uWind = -1;
    float windK = 1.f;        // (Entwickler-Haken: set windk, in Hundertsteln)
    bool atmoFailed = false;  // Programme oder Zwischenbilder gehen auf diesem Gerät nicht: GLUEHEN, FILMLOOK und NEBEL wie AUS

    // in diesem Bild: atmoNow = GLUEHEN, FILMLOOK oder NEBEL wirkt (die Welt geht dafür in ein Zwischenbild mit lesbarer Tiefe)
    bool atmoNow = false, atmoGlowNow = false, atmoFilmNow = false, atmoLightNow = false;
    static constexpr int ATMO_LV = 4;  // Stufen des Glühens: 1/4, 1/8, 1/16 und 1/32 der Auflösung
    GLuint progAtmoPre = 0, progAtmoDown = 0, progAtmoUp = 0, progAtmoFinal = 0;
    GLuint atmoTex[ATMO_LV] = {}, atmoFbo[ATMO_LV] = {}, atmoUpTex[ATMO_LV] = {}, atmoUpFbo[ATMO_LV] = {};
    int atmoW[ATMO_LV] = {}, atmoH[ATMO_LV] = {}, atmoSrcW = 0, atmoSrcH = 0;
    GLint uApTexel = -1, uApThr = -1, uApRay[3] = {-1, -1, -1}, uApSun = -1, uApSunCol = -1;
    GLint uAdTexel = -1, uAuTexel = -1, uAuK = -1, uAfGain = -1, uAfOff = -1, uAfGamma = -1, uAfFilm = -1;

    // Stellwerte (Entwickler-Haken: set atmothr, atmobloom, atmoknee, atmosat, atmosun; in Hundertsteln)
    float atmoThr = 0.60f, atmoThrW = 0.32f, atmoBloomK = 0.50f, atmoKnee = 0.60f, atmoSat = 1.f, atmoSunK = 1.f;

    // Werte dieses Bildes: Blickrichtung je Bildpunkt (links unten, je Bildpunkt nach rechts, nach oben), Sonne bzw. Mond
    float atmoRay[3][3] = {}, atmoSun[4] = {}, atmoSunCol[4] = {}, atmoDark = 0.f;
    float atmoLight[4] = {1.f, 1.f, 1.f, 0.f};  // Farbe des direkten Lichts, kühlere Schatten (für die Schatten-Programme)
    float atmoGold = 0.f;                       // Stärke der Dämmerung in diesem Bild (wie glowAmt in core/DayNight.h)
    float atmoEmitK = 14.f, atmoLightK = 1.f;    // (Entwickler-Haken: set atmoemit, atmolight)

    // Farbe des direkten Lichts an das Programm, das die Schatten auflegt (es muss gerade benutzt werden). over = das Programm kann auch aufhellen (ULTRA: Bild mal zwei mal ...
    void atmoLightUniform(bool over);

    // Himmelsfarben für dieses Bild (statt der Werte aus core/DayNight.h, vor dem Wetter): oben ein tieferes Blau, um die Sonne auch am Tag ein heller Hof, und in der ...
    void atmoSky(daynight::State& s);

    // Nebel und Dunst (ATMO_FOG_FS)
    GLuint progAtmoFog = 0, progAtmoSun = 0;

    // ab 2.29 WOLKEN: REALISTISCH (ATMO_CLOUD_FS)
    static constexpr int ATMO_NOISE_UNIT = 23, ATMO_CLOUD_UNIT = 24, ATMO_CELL_UNIT = 25;
    GLuint atmoCellTex = 0;  // die Wolkenzellen geglättet (rtxCloudUpdate)
    static constexpr float ATMO_CLOUD_THICK = 14.f, ATMO_CLOUD_RANGE = 520.f;
    GLuint progAtmoCloud = 0, atmoCloudTex = 0, atmoCloudFbo = 0, atmoNoiseTex = 0;
    GLuint progAtmoCloudBlur = 0, atmoCloudRawTex = 0, atmoCloudRawFbo = 0;  // ab 2.30: das Wolkenbild vor dem Mitteln (ATMO_CLOUDBLUR_FS)
    int atmoCloudW = 0, atmoCloudH = 0, atmoCloudSrcW = 0, atmoCloudSrcH = 0;
    GLint uAcRay[3] = {-1, -1, -1}, uAcSize = -1, uAcCam = -1, uAcCloud = -1, uAcCloudB = -1, uAcSunDir = -1, uAcSunCol = -1, uAcTop = -1, uAcBot = -1, uAcOcc = -1;
    static constexpr float ATMO_CLOUD_OCC = 0.92f;  // ab 2.33 bis zu diesem Teil der Sichtweite verdeckt Gelände die Wolken ganz (wie in ATMO_FOG_FS)
    bool cloudOccOn = true;
    GLint uFgCloudK = -1, uAsCloudK = -1, uFgWFogEnd = -1;
    bool atmoCloudNow = false;    // in diesem Bild
    bool atmoCloudDrawn = false;  // ... und das Wolkenbild ist gerechnet
    float atmoCloudSun[3] = {}, atmoCloudTop[3] = {}, atmoCloudBot[3] = {}, atmoCloudDen = 0.34f;  // (Entwickler-Haken: set cloudden)
    GLint uAsRay[3] = {-1, -1, -1}, uAsSun = -1, uFgBeam = -1;
    float atmoSunPx[3] = {};  // Mitte der Scheibe im Zwischenbild (Bildpunkte) und ihr Halbmesser; Halbmesser 0 = nicht im Bild
    GLint uFgRay[3] = {-1, -1, -1}, uFgZ = -1, uFgFog = -1, uFgFogB = -1, uFgSunCol = -1, uFgSunDir = -1;
    GLint uFgHor = -1, uFgZen = -1, uFgGlow = -1, uFgSkySun = -1, uFgGlowAmt = -1, uFgGi = -1, uFgGiAux = -1;
    bool atmoFogNow = false;  // NEBEL wirkt in diesem Bild
    float atmoFogK = 1.f, atmoMistDev = -1.f;  // (Entwickler-Haken: set atmofogk, atmomist; in Hundertsteln, atmomist -1 = nach Tageszeit und Wetter)
    float atmoMist = 0.f;     // so neblig ist es gerade (0..1)
    float atmoFogA = 0.f, atmoFogInvH = 0.1f, atmoFogBase = 0.f, atmoFogSun[3] = {}, atmoFogDir[3] = {0.f, 1.f, 0.f};
    static constexpr float ATMO_FOG_RANGE = 64.f;  // so weit rechnet RTX_GI_MAIN die Schatten im Nebel

    // Mit ULTRA: Schatten im Nebel (die Lichtstrahlen der Stufe ULTRA gehen dann darin auf)
    bool atmoFogRaysWanted() const { return atmoFogNow && rtxShaftOn && shStrNow > 0.f; }
    bool atmoWanted() const { return (fxGlowOn || fxFilmOn || fxFogOn || fxCloudsOn) && !atmoFailed && !lowPerf; }
    void atmoLoseGL();
    void atmoFreeTargets();
    bool atmoBuildPrograms();

    // Zwischenbilder des Glühens für ein Weltbild der Größe w x h: Stufe 0 ein Viertel so groß, jede weitere halb so groß
    bool atmoEnsureTargets(int w, int h);

    // Vor dem Zeichnen: Wirkt GLUEHEN, FILMLOOK oder NEBEL in diesem Bild? Baut beim ersten Mal die Programme.
    bool atmoPrepare();

    // Nach beginWorldTarget (das kann atmoNow noch zurücknehmen): welche der vier Einstellungen in diesem Bild wirken, und die Stärke der Dämmerung
    void atmoResolve();

    // Werte dieses Bildes (nach beginWorldTarget, mit der Kamera dieses Bildes)
    void atmoFrame(const daynight::State& ds, const V3& look, const V3& up, float camY);

    // ab 2.29 WOLKEN: REALISTISCH
    bool atmoEnsureCloudTarget(int w, int h);

    // Die Wolken dieses Bildes rechnen (ATMO_CLOUD_FS, ein Viertel der Auflösung): nach der Welt, vor atmoSunMark und atmoFog. cam = Kamera in Zeichenkoordinaten; die ...
    void atmoCloudPass(const V3& cam);

    // Die sichtbare Scheibe von Sonne bzw. Mond in der Deckkraft des Bildes markieren (ATMO_SUN_FS): nach der Welt, vor der Hand
    void atmoSunMark();

    // Nebel und Dunst auf das Bild der Welt legen (nach dem Wasser, vor der Hand): Bild * Durchlass + gestreutes Licht. rays = RTX_GI_MAIN hat in diesem Bild die Schatten im ...
    void atmoFog(float zNear, float zFar, bool rays, float camY);

    // Das Glühen des fertigen Weltbilds berechnen (Ergebnis: atmoUpTex[0], ein Viertel der Auflösung)
    void atmoBloom();

    // ab 2.18 auch bei 100 %, wenn Gamma nicht 100 ist (die Kurve rechnet der Vergrößerungs-Shader) oder die dynamische
    // Auflösung gerade weniger zeichnet
    bool worldTargetNeeded() const { return worldPct() < 100 || gammaPct != 100 || shdNow || atmoNow; }  // ab 2.20 auch fürs Schattenbild; ab 2.28 für GLUEHEN, FILMLOOK, NEBEL
    void beginWorldTarget();

    // nach der Welt (vor der Oberfläche): Zwischenbild als Fläche in den sicheren Bereich des Bildschirms zeichnen
    void endWorldTarget();
    void captureThumb();

    // Vorschaubild als Kachel zeichnen (Textur bei Bedarf anlegen); false = keins vorhanden
    bool drawThumb(int slot, float x, float y, float s);

    // ab 2.03: WLAN-Rundrufe empfangen (Android filtert sie sonst auf vielen Geräten heraus): WifiManager.MulticastLock
    jobject mpLock = nullptr;

    // Abbauen / Setzen | Ungefähres Licht an einer Stelle für Tiere und Splitter (ab 1.55 aus drawMobs herausgelöst): Himmelslicht nach Tiefe unter der Oberfläche, Fackel- und ...
    void approxLight(float x, float y, float z, float& light, float& torchL, float& blueL) const;

    // ab 1.66: Licht je Tier zwischengespeichert (approxLight geht alle Fackeln von 9 Chunks durch) ab 2.24 RAYTRACING: ULTRA: Tiere und Figuren werden nicht Bildpunkt für ...
    float rtxSunAt(float x, float y, float z) const;

    // Faktor für das Licht einer Figur an dieser Stelle (1 = unverändert; ohne ULTRA immer 1)
    static constexpr float FIGURE_MIN = 0.50f;  // ab 2.34 so hell bleiben Tiere und Figuren im Schatten mindestens (Anteil am Tageslicht)
    float rtxFigureLight(float light, float x, float y, float z) const;
    void mobLight(const Mob& m0, const Mob& m, float& light, float& torchL, float& blueL);

    // Boden unter (x, y, z) bis 6 Blöcke tiefer: Höhe der Oberkante, oder -1e9 ohne Boden
    float shadowGround(float x, float y, float z) const;
    void addShadow(float x, float y, float z, float radius, float strength);
    void drawShadows(const Frustum& fr);

    // ===== Tiere: ab 1.66 wieder auf dem Prozessor gebaut (wie bis 1.64), aber gebündelt =====
    // 1.65 hatte die Tiere als Instanzen auf der Grafikkarte; auf manchen Handys zerfiel das zu riesigen, sich drehenden
    // Flächen mit Tier-Texturen. Jetzt werden alle Tiere einer Färbung (normal, getroffen, vergiftet) in einen Puffer gebaut
    // und in höchstens drei Zeichenaufrufen gezeichnet - mit genau dem Ecken-Format, das auch Ballons und Hand benutzen.
    std::vector<Vertex> mobVerts[3];  // normal, getroffen (rot), vergiftet (grün)
    std::vector<Vertex> mobTmp;
    int mobDrawCalls = 0;  // (für Tests)
    void collectMobVerts(const Frustum* fr, float maxD);
    void drawMobVerts(const Frustum& fr, float maxD);
    void drawMobs(const Frustum& fr);
    static constexpr float VEIL_ALPHA = 0.35f;  // ab 2.06 Schleiermond: so viel sieht man noch vom Spieler

    // Chunk-Streaming | Ab 1.36 werden Chunk-Meshes kompakt hochgeladen (Leistung): Ecke 20 statt 32 Byte (Position als float, Texturkoordinaten als 16 Bit, Helligkeiten als 8 ...
    static void setChunkAttribs();

    // Abschnitte (mask) eines Chunk-Puffers ersetzen: newPv/newLoc/newSolid gelten für die Abschnitte in mask
    static void rebuildBuf(GpuBuf& g, uint8_t mask, std::vector<PackedVertex>* newPv, std::vector<uint32_t>* newLoc, const uint32_t* newSolid,
                           const uint32_t (*newGrp)[2 * (FACE_GROUPS + 1)], const uint32_t (*newLgrp)[2 * FACE_GROUPS], uint8_t cls);

    // ab 2.13 Indexpuffer neu schreiben, nur mit den Richtungsgruppen in cls (Bit g = Gruppe g)
    static void writeIbo(GpuBuf& g, uint8_t cls);
    static void freeBuf(GpuBuf& g);
    static void freeChunk(GpuChunk& g) { freeBuf(g.s); freeBuf(g.w); }

    // Mesh hochladen: nur die gebauten Abschnitte (mask), und nur wenn sie neuer sind als das, was schon da ist.
    // ab 2.08 kommen die Ecken schon gepackt aus dem Mesh-Thread (packMesh, core/ChunkPack.h): hier nur noch die Puffer.
    // ab 2.13 welche Richtungsgruppen eines Chunks zur Kamera zeigen können: +x-Flächen nur, wenn die Kamera nicht ganz links
    // vom Chunk steht, usw. FACE_MARGIN Blöcke Vorlauf, damit der Indexpuffer neu geschrieben ist, bevor eine Fläche sichtbar wird.
    static constexpr float FACE_MARGIN = 3.f;
    bool faceCullOn = true;  // (für Vergleiche)
    V3 faceCam{0.f, 0.f, 0.f};  // Kamera des letzten Bilds
    uint8_t faceClass(int cx, int cz, uint8_t cur = 0) const;
    // ab 2.33 Laub in der Ferne: ab so vielen Blöcken Abstand (zum nächsten Rand des Chunks) ist es ganz deckend
#if defined(DVH_UWP)
    static constexpr float LEAF_FAR_D = 80.f;
#else
    static constexpr float LEAF_FAR_D = 56.f;
#endif
    bool leafFarOn = true;     // (Messungen schalten es aus)
    GLint uLeafSolid = -1;
    int faceRewrites = 0;  // (für Tests und die Leistungsanzeige)

    // vor dem Zeichnen: fehlt einem Chunk eine nötige Gruppe, sofort neu schreiben; überflüssige Gruppen nach und nach entfernen
    void updateFaceClasses(const std::vector<std::pair<const GpuChunk*, std::array<int, 3>>>& list, int budget);
    void upload(GpuChunk& g, PackedChunk& pc, const uint64_t* vis, int cx, int cz, uint64_t seq = 0);

    // aus einem fertigen Mesh (Tests, Sonderfälle): erst packen, dann hochladen
    void upload(GpuChunk& g, const Mesh& m, int cx, int cz, uint64_t seq = 0);

    // ab 1.97: Meshes bleiben im Kreis mit Radius Sichtweite + 1 (wie das Laden kreisförmig; vorher ein Quadrat)
    bool inMeshRange(int dx, int dz) const { const int r = fullR() + 1; return dx * dx + dz * dz <= r * r + r; }
    void playerChunk(int& pcx, int& pcz) const;

    // ===================== ab 1.99: LOD (Detailstufen ferner Landschaft, siehe core/Lod.h) =====================
    // Kacheln bilden einen Baum: eine Kachel der Stufe k zerfällt in 4 der Stufe k-1, sobald der Spieler näher als D_k kommt
    // (D_1 = Radius der echten Chunks, jede Stufe doppelt so weit; mit Hysterese 0,9/1,1, damit nichts hin und her springt).
    // Gezeigt wird eine neue Kachel erst, wenn alles, was sie ersetzt, fertig ist; dann blenden alte und neue Kacheln in 0,4 s
    // mit Blue Noise ineinander über (die Bereiche ergänzen sich, es gibt nie Löcher). Echte Chunks und LOD ebenso: jeder
    // echte Chunk hat einen Anteil realA, der in die Chunk-Maske geht; das LOD zeigt dort nur den Rest.
    struct LodJob { int lvl = 1, tx = 0, tz = 0; uint32_t epoch = 0, seed = 0; int terrain = 0, worldMode = 0;
                    std::shared_ptr<lod::SumStore> store; std::shared_ptr<const lod::TileColors> colors;
                    std::shared_ptr<lod::RawCache> raw; int pcx = 0, pcz = 0, keepR = 0; };  // ab 2.00: erzeugte Chunks bis keepR aufheben
    struct LodResult { int lvl = 1, tx = 0, tz = 0; uint32_t epoch = 0; lod::TileMesh mesh; int generated = 0; };
    struct LodGenState { std::unique_ptr<wgen::Gen> gen; uint32_t seed = 0; int terrain = -1; };
    static bool lodWork(LodGenState& g, LodJob& j, LodResult& r);
    LodGenState lodGs_[2];
    std::unique_ptr<BgWorker<LodJob, LodResult>> lodW[2];
    std::shared_ptr<lod::SumStore> lodStore = std::make_shared<lod::SumStore>();
    std::shared_ptr<lod::RawCache> lodRaw = std::make_shared<lod::RawCache>();  // ab 2.00
    int lodRawHits = 0;  // (Tests: ausgepackt statt erzeugt)
    std::shared_ptr<lod::TileColors> lodColors;
    uint32_t lodEpoch = 1;
    struct LodNode {
        int lvl = 1, tx = 0, tz = 0;
        GLuint vao = 0, vbo = 0, ibo = 0; GLsizei n = 0; float minY = 0.f, maxY = 0.f;
        bool ready = false, requested = false, stale = false, split = false;
        int mode = 0;  // 0 nicht gezeigt, 1 blendet ein, 2 voll, 3 blendet aus
        float f = 0.f;
        double seen = 0.0;
    };
    std::unordered_map<uint64_t, LodNode> lodNodes;
    std::vector<uint64_t> lodDesired;
    std::unordered_set<uint64_t> lodDesiredSet;
    std::unordered_set<uint64_t> lodRealTiles;  // ab 2.01 Kacheln (alle Stufen), in denen ein echter Chunk gezeichnet wird
    GLuint lodPalTex = 0, lodNoiseTex = 0, lodMaskTex = 0, lodMaskTex2 = 0;
    std::vector<uint8_t> lodMaskPx, lodMaskPrev;
    int lodMaskUploads = 0;  // (Tests)
    bool lodWasActive = false;
    uint32_t lodGenEpochSeen = 0;
    double lodLastT = 0.0, lodPinT = 0.0, lodTrimT = 0.0;
    std::unordered_map<int64_t, uint32_t> lodPinSeq;  // veränderter Chunk -> modSeq der letzten Zusammenfassung

    // ab 2.01 ausgelagerte veränderte Chunks in Reichweite des LOD: werden nach und nach zusammengefasst (höchstens etwa 1 ms je
    // Bild; vorher alle auf einmal beim Einschalten, das konnte bei einer weit erkundeten Welt sekundenlang dauern)
    std::vector<int64_t> lodPinQueue;
    std::unordered_set<int64_t> lodPinQueued;
    double lodParkScanT = -1e9;
    int lodParkPinned = 0;  // (Tests)
    int lodTris = 0, lodDraws = 0, lodGenerated = 0;  // (Anzeige, Tests)
    int lodPopTurn = 0, lodSolidDraws = 0;
    static int floorDivI(int a, int b) { return World::floorDiv(a, b); }
    static void lodRect(int lvl, int tx, int tz, float& x0, float& z0, float& x1, float& z1);
    float lodDist(int lvl, int tx, int tz) const;
    void lodEnsure();

    // Grafik-Kontext verloren: Namen vergessen (nicht löschen, sie gehören dem alten Kontext); alles wird neu gebaut
    void lodLoseGL();
    void lodFreeNode(LodNode& n);

    // alles verwerfen (Welt gewechselt, LOD aus): neue Epoche, Ergebnisse alter Aufträge werden verworfen
    void lodClear();
    void lodIslands(int cx, int cz, uint8_t il[256]) const {
        lod::islandLow(cx, cz, [&](double a, double b, double c, double d, std::vector<wgen::Gen::Island>& o) { world.islandsNear(a, b, c, d, o); }, il);
    }
    std::shared_ptr<lod::ChunkSum> lodSummarize(const Chunk& c) const;

    // Kacheln, die den Chunk enthalten, neu bauen lassen (die alte bleibt sichtbar, bis die neue da ist)
    void lodInvalidate(int cx, int cz);

    // veränderte Chunks: Zusammenfassung aus dem echten Inhalt (auch ausgelagerte), damit das LOD die Bauten zeigt
    void lodPinEdited(bool all, int pcx, int pcz);
    void lodPinStep();
    bool lodShownAt(int cx, int cz) const;
    bool lodCovered(int cx, int cz) const;
    void lodUpload(LodNode& n, const lod::TileMesh& m);

    // gewünschte Kacheln (Blätter des Baums) bestimmen
    void lodCollect(int lvl, int tx, int tz, float R, float D1, double t);
    static bool lodInside(const LodNode& a, const LodNode& b);

    // ===================== ab 2.31: Fernkarte (ferne Landschaft in den Spiegelungen, Shader: FAR_LIB) =====================
    // Eine Textur mit 512 x 512 Spalten (umlaufend, also 32 x 32 Chunks) in vier Lagen; gefüllt wird je Chunk aus dessen
    // Zusammenfassung: für unveränderte Chunks die des LOD (lodStore), für veränderte geladene (und alle geladenen, solange
    // das LOD keine hat, etwa mit LOD: AUS) aus dem echten Inhalt. Die Stufen 2, 4 und 6 der Textur tragen Schranken je
    // 4 x 4 Spalten, je Chunk und je 4 x 4 Chunks (wie hoch der Boden aufragt, von wo bis wo etwas darüber schwebt). Jedes Bild prüft ein paar Chunks des Fensters (FAR_R Chunks
    // um den Spieler, die nächsten zuerst) und lädt höchstens FAR_PER_FRAME geänderte hoch. Die innersten Chunks braucht
    // kein Strahl (dort gelten die Blockdaten): sie werden erst gefüllt, wenn der Spieler sich entfernt.
    static constexpr int FAR_N = 512, FAR_CN = FAR_N / CX, FAR_R = 15, FAR_LAYERS = 4, FAR_UNIT = 26;
    static constexpr int FAR_SKIP = 3;        // so viele Chunk-Ringe um den Spieler liegen ganz in den Blockdaten
    static constexpr int FAR_CHECKS = 72, FAR_PER_FRAME = 3;
    GLuint farTex = 0;
    bool farShaderOff = false;                // das Wasser-Programm ließ sich mit FAR_LIB nicht bauen
    bool farOn = true;                        // (Tests: Spiegelungen der fernen Landschaft an/aus)
    float rtClipDev = 0.f;                    // (Tests: die Strahlen enden schon so viele Blöcke vom Spieler; 0 = rt::CLIP)
    struct FarSlot { int cx = INT32_MIN, cz = INT32_MIN; std::shared_ptr<const lod::ChunkSum> sum; uint32_t seq = 0; bool real = false; };
    std::vector<FarSlot> farSlots;
    std::vector<uint8_t> farTop;              // Stufe 4 der Lage 0: Schranken je Chunk (r = 0: keine Daten), RGBA
    std::vector<std::pair<int8_t, int8_t>> farOrder;  // Chunks des Fensters, die nächsten zuerst
    size_t farCursor = 0;
    bool farTopDirty = false;
    int farPcx = INT32_MIN, farPcz = INT32_MIN;
    uint32_t farEpoch = 0;
    float farMaxH = 0.f, frFarP[4] = {0.f, 0.f, 0.f, 0.f};
    int farUploads = 0, farFilled = 0;        // (Tests)
    double farSumMs = 0.0;                    // (Tests: Zeit für Zusammenfassungen aus echten Chunks)
    void farLoseGL() { farTex = 0; farReset(); farBufLoseGL(); }
    void farReset();
    static size_t farSlotIdx(int cx, int cz) { return size_t((cz & (FAR_CN - 1)) * FAR_CN + (cx & (FAR_CN - 1))); }
    bool farEnsure();

    // einen Chunk eintragen
    void farWrite(int cx, int cz, const lod::ChunkSum& sum);

    // einmal je Bild, solange mit Strahlen gezeichnet wird: Fenster nachführen, ein paar Chunks prüfen; setzt frFarP
    void farUpdate();

    // ----- ab 2.31 Fernbild (Shader: FARBUF_MAIN): die Spiegelung der fernen Landschaft für die Wasserfläche -----
    static constexpr int FARBUF_UNIT = 27;
    GLuint progFarBuf = 0, farBufTex = 0, farBufFbo = 0;
    int farBufW = 0, farBufH = 0;
    bool farBufFailed = false, farBufNow = false;
    bool farBufOn = true;                     // (Tests: aus = jeder Bildpunkt des Wassers sucht selbst)
    GLint uFbRay[3] = {-1, -1, -1}, uFbSize = -1, uFbCam = -1, uFbPlane = -1, uFbBox = -1, uFbFarP = -1;
    GLint uWaterFarX = -1, uWaterFarY = -1, uWaterFarL = -1, uWaterFarPlane = -1;
    float frFarX[3] = {0.f, 0.f, 0.f}, frFarY[3] = {0.f, 0.f, 0.f}, frFarL[3] = {0.f, 0.f, 1.f};

    // Höhe der Wasserfläche, für die das Fernbild gerechnet wird: die häufigste offene Wasseroberfläche um die Kamera
    // (Stichproben bis 84 Blöcke weit, zweimal je Sekunde); Wasser auf anderer Höhe sucht je Bildpunkt selbst (farWater)
    float farPlaneY = float(SEA_LEVEL) + 0.9f;
    bool farPlaneWater = false;               // bei der letzten Stichprobe lag offenes Wasser in der Nähe
    double farPlaneT = -1e9;
    float farPlaneX = 1e9f, farPlaneZ = 1e9f;
    void farPlaneUpdate(float wx, float wz);
    void farBufLoseGL() { progFarBuf = farBufTex = farBufFbo = 0; farBufW = farBufH = 0; farBufFailed = false; }
    bool farBufEnsure();

    // einmal je Bild vor dem Wasser (camR = Kamera in Zeichenkoordinaten); danach ist der Zustand wie nach dem Schattenbild
    void farBufPass(const V3& camR, const V3& look, const V3& up);
    bool lodPinPending = false;  // ab 2.11: veränderte Chunks zusammenfassen, sobald die Kachelfarben bereitstehen
    int lodPending() const;  // ab 2.33 fehlende Kacheln
    void lodUpdate();

    // Kacheln zeichnen (nach den undurchsichtigen echten Chunks, mit dem normalen Welt-Programm)
    void lodDraw(const Frustum& fr);

    // ----- Gegenstand in der rechten Hand, räumlich (eigene Projektion, vor der Welt) -----
    // Werkzeuge und Items: das Pixelbild wird 1/16 dick "ausgestanzt" (Vorder-, Rückseite und Kanten je Pixel).
    // Blöcke: kleiner Würfel. Der Schlag kippt den Gegenstand um seinen Griff nach vorn (vom Spieler weg) und nach unten.
    std::vector<uint8_t> atlasPx;
    std::unordered_map<int, std::vector<Vertex>> handMeshes;
    const std::vector<Vertex>& handMesh(uint8_t t, uint16_t variant = 0);
    static void mTrans(float* m, float x, float y, float z) { for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.f : 0.f; m[12] = x; m[13] = y; m[14] = z; }
    static void mScale(float* m, float s) { for (int i = 0; i < 16; ++i) m[i] = 0.f; m[0] = m[5] = m[10] = s; m[15] = 1.f; }
    static void mRot(float* m, int axis, float a);
    void draw3DHand(const float* skyCol);

    // ----- (alt) Gegenstand in der Hand als flaches Bild; ersetzt durch draw3DHand -----
    float swingPh = 1.f;  // 0..1 = Schlag läuft, 1 = Ruhe
    void drawHeldItem();
    void drawBuf(GLuint vbo, GLuint ibo, GLsizei count);

    // Nur die Höhenabschnitte eines Chunks zeichnen, die im Blickfeld liegen; benachbarte sichtbare Abschnitte in einem Aufruf.
    // Liefert die Zahl gezeichneter Indizes (für die Statistik).
    // Wolken (ab 1.67 eine Schicht): Mesh relativ zu einer Ursprungszelle im Wolken-Raum (ohne Wind); neu gebaut erst, wenn der
    // Spieler (relativ zum Wind) MARGIN Zellen weitergezogen ist. Lage und Wind kommen als Verschiebung (u_posOff) dazu, so
    // bleiben die Zahlen im Shader klein und genau.
    GLuint cloudVbo = 0;
    GLsizei cloudCount = 0;
    int cloudCi = 1 << 30, cloudCj = 0, cloudR = 0;
    uint32_t cloudSeed = 0;
    std::vector<Vertex> cloudV;
    void drawClouds(const float* mvp, const V3& cam);

    // ab 1.54: die (höchstens 4) nächsten Geister leuchten schwach hellblau in ihre Umgebung (wie eine schwache Phantomfackel)
    void setGhostLights(bool on);

    // ===== ab 1.64: Verdeckungsprüfung =====
    // Breitensuche über die Abschnitte (16x16x16) ab dem Abschnitt der Kamera: weiter geht es nur durch Seiten, die im Abschnitt
    // durch Luft (bzw. nicht-feste Blöcke) miteinander verbunden sind, nie zurück in Richtung Kamera und nur im Blickfeld.
    // Was so nicht erreichbar ist (Höhlen hinter Felsen, Täler hinter Bergen), wird nicht gezeichnet.
    bool occlusionOn = true;

    // ab 1.71: nicht bei Noclip (die Kamera steckt oft im Gestein: von dort war fast nichts erreichbar, Höhlen fehlten und das Bild
    // flackerte beim Wechsel der Abschnitte) und nicht bei X-Ray (alles ist durchsichtig)
    bool occlusionActive() const { return occlusionOn && !noclip && !xray; }
    int visR = 0, visCX = 0, visCZ = 0;
    std::vector<uint8_t> visMask;  // je Chunk im Umkreis: Bit s = Abschnitt s sichtbar
    uint8_t sectionMask(int cx, int cz) const;

    // ab 2.13 für Tiere, Mitspieler, Gegenstände, Schatten usw.: true, wenn jeder Abschnitt, den der Kasten x-r..x+r, y0..y1,
    // z-r..z+r berührt, laut Sichtbarkeitsprüfung hinter Gelände liegt. Dann muss das Ding gar nicht erst gebaut werden.
    int hiddenSkips = 0;  // (für Tests)
    bool hiddenByTerrain(float x, float y0, float y1, float z, float r);
    int visDrawnSections = 0;  // (für Tests)
    void computeVisibleSections(const Frustum& fr, V3 cam, int pcx, int pcz);

    // ab 1.65: ein Chunk, Abschnitt für Abschnitt (je ein VAO-Bind und ein Zeichenaufruf); water = Wasser-Puffer
    // ab 1.96 part: 0 = ganz deckende Dreiecke (Programm ohne discard), 1 = Dreiecke mit durchsichtigen Stellen, 2 = Wasser
    GLint dcPosOff = -1, dcFade = -1;  // Uniform-Orte im gerade benutzten Programm

    // ab 2.07: nebeneinanderliegende sichtbare Abschnitte (leere dazwischen zählen mit) in einem Zeichenaufruf
    int drawChunk(const Frustum& fr, int cx, int cz, const GpuChunk& g, uint8_t secMask, int part);

    // ab 2.07 Strompuffer: Ecken, die jedes Bild neu entstehen (Tiere, Spieler, Hand, Teilchen, Wetter, Geschosse), kommen in
    // einen Puffer auf der Grafikeinheit, hintereinander. Zu Beginn jedes Bilds und wenn er voll ist, bekommt er neuen Speicher
    // (der Treiber gibt den alten frei, sobald die Grafikeinheit damit fertig ist): kein Warten, kein Kopieren je Zeichenaufruf.
    GLuint streamVbo = 0;
    size_t streamCap = 0, streamOff = 0;
    bool streamFresh = true;
    bool streamMapOk = true;  // ab 2.19: glMapBufferRange geht (sonst glBufferSubData wie bis 2.18)
    int streamUploads = 0;  // (für Tests und die Leistungsanzeige)
    void streamVerts(const Vertex* v, size_t n, bool blue);

    // ab 2.11: neuer Grafik-Kontext (App war im Hintergrund): auch der Strompuffer (ab 2.07) und die Zeitabfragen der Leistungsanzeige (ab 2.09) gehören zum alten Kontext
    void loseStreamGL();
    void beginChunks() { glUniform1f(uPosScale, 1.f / PV_SCALE); dcPosOff = uPosOff; dcFade = uFade; }
    void endChunks();

    // Himmel: Sterne, Sonne und Mond als Flächen (hinter allem, was danach gezeichnet wird)
    // Himmelsfläche (ab 1.55): Verlauf vom Horizont nach oben, Morgen- und Abendrot; im Aschebiom grau wie bisher
    GLuint skyVbo = 0, skyIbo = 0;  // ab 2.19 Gitter für den Himmelsverlauf
    void drawSkyGradient(const daynight::State& ds, V3 fwd, V3 up);
    void drawSky(const daynight::State& ds, const float* proj, V3 fwd, V3 up, float camY);

    // ----- Polarlichter (ab 1.69 im Winterwald, ab 1.71 in allen Biomen außer der Ascheöde) -----
    // Wehende Vorhänge am Nordhimmel. Ab 1.71 sieht jede Nacht anders aus: zu Beginn der Nacht wird eine Spielart gewürfelt
    // (Farben aus 6 Paletten, grün, violett, blau, blaugrün, grün-violett, grün-rosa, dazu Zahl, Lage, Höhe und Tempo der Bänder
    // und wo im Vorhang die Farben ineinander übergehen).
    // ab 2.06 Sternschnuppen: in klaren Nächten alle 6 bis 24 Sekunden eine, irgendwo am Himmel; sie zieht schräg nach unten,
    // mit einem Schweif, der hinter dem hellen Kopf verblasst, und ist nach knapp einer Sekunde wieder weg
    struct Meteor { float az, el, daz, del, t0, dur; };
    std::vector<Meteor> meteors;
    double meteorNext = 8.0;
    template <class Proj> void drawMeteors(Proj&& project, float starA) {
        if (starA < 0.5f) { meteorNext = std::max(meteorNext, clockT + 3.0); }
        else if (clockT >= meteorNext && meteors.size() < 3) {
            Meteor m;
            m.az = frand() * 6.2832f; m.el = 0.45f + 0.65f * frand();
            m.daz = (0.40f + 0.35f * frand()) * (frand() < 0.5f ? -1.f : 1.f); m.del = -(0.15f + 0.25f * frand());
            m.t0 = float(clockT); m.dur = 0.55f + 0.5f * frand();
            meteors.push_back(m);
            meteorNext = clockT + 6.0 + 18.0 * frand();
        }
        auto dir = [](float az, float el, float o[3]) { o[0] = std::cos(el) * std::cos(az); o[1] = std::sin(el); o[2] = std::cos(el) * std::sin(az); };
        const float th = std::max(2.f, std::floor(H * 0.0034f));
        for (size_t i = 0; i < meteors.size();) {
            const Meteor& m = meteors[i];
            const float k = (float(clockT) - m.t0) / m.dur;
            if (k >= 1.f || k < 0.f) { meteors.erase(meteors.begin() + long(i)); continue; }
            const float fade = std::sin(k * 3.14159265f) * starA;
            const int SEG = 7;
            for (int sgi = 0; sgi < SEG; ++sgi) {  // Schweif in Stücken: hinten blass und dünn, vorn hell
                const float a0 = std::max(0.f, k - 0.40f * float(SEG - sgi) / SEG), a1 = std::max(0.f, k - 0.40f * float(SEG - sgi - 1) / SEG);
                float d0[3], d1[3], x0, y0, x1, y1;
                dir(m.az + m.daz * a0, m.el + m.del * a0, d0); dir(m.az + m.daz * a1, m.el + m.del * a1, d1);
                if (d0[1] < 0.03f || !project(d0, x0, y0) || !project(d1, x1, y1)) continue;
                const float w = float(sgi + 1) / SEG;
                line(x0, y0, x1, y1, th * (0.5f + 0.7f * w), 1.f, 0.97f, 0.88f, fade * w * w);
            }
            float dh[3], hx, hy;
            dir(m.az + m.daz * k, m.el + m.del * k, dh);
            if (dh[1] > 0.03f && project(dh, hx, hy)) rect(std::floor(hx - th), std::floor(hy - th), th * 2.f, th * 2.f, 1.f, 1.f, 0.95f, fade);
            ++i;
        }
    }
    float aurora = 0.f;
    bool auroraInit = false;
    void updateAurora(float dt);
    struct AurBand { float az0, span, elev, height, speed, ph, freq; };
    struct AurVariant { int n = 3; AurBand b[6]; float lo[3], mid[3], hi[3]; float split = 0.5f, amp = 1.f, hueJ = 0.f; };
    AurVariant aurVar;
    bool aurValid = false;
    float aurPrevNight = 0.f;
    int aurPalette = 0;  // (für Tests und Bilder)
    void pickAuroraVariant(int palette = -1);
    template <class Proj> void drawAurora(Proj&& project, float amt, float night) {
        if (!aurValid || (night > 0.5f && aurPrevNight <= 0.5f)) pickAuroraVariant();  // neue Nacht: neue Spielart
        aurPrevNight = night;
        const AurVariant& v = aurVar;
        amt *= v.amp;
        const float t = float(clockT);
        const int N = 48;
        auto dir = [](float az, float el, float out[3]) { out[0] = std::cos(el) * std::cos(az); out[1] = std::sin(el); out[2] = std::cos(el) * std::sin(az); };
        auto mixc = [](const float* a, const float* b, float k, float* o) { for (int c = 0; c < 3; ++c) o[c] = a[c] + (b[c] - a[c]) * k; };
        for (int bi = 0; bi < v.n; ++bi) {
            const AurBand& b = v.b[bi];
            float px0 = 0, py0 = 0, px1 = 0, py1 = 0, pxm = 0, pym = 0, fx0 = 0, fy0 = 0, ab = 0, gk = 0;
            bool okPrev = false;
            for (int i = 0; i <= N; ++i) {
                const float f = float(i) / float(N);
                const float az = b.az0 + b.span * f + 0.05f * std::sin(t * b.speed + f * 9.f + b.ph);
                const float el = b.elev + 0.035f * std::sin(t * 0.31f + f * 13.f + b.ph) + 0.02f * std::sin(t * 0.7f + f * 31.f);
                const float hh = b.height * (0.75f + 0.25f * std::sin(t * 0.43f + f * 7.f + b.ph * 1.7f));
                float d0[3], d1[3], dl[3], dm[3];
                dir(az, el, d0); dir(az, el + hh, d1); dir(az, el - 0.045f, dl); dir(az, el + hh * v.split, dm);
                float sx0, sy0, sx1, sy1, sxl, syl, sxm, sym;
                const bool ok = project(d0, sx0, sy0) && project(d1, sx1, sy1) && project(dl, sxl, syl) && project(dm, sxm, sym);
                const float edge = std::min(1.f, std::min(f, 1.f - f) * 6.f);  // weiche Enden
                const float pulse = 0.65f + 0.35f * std::sin(t * 0.9f + f * 17.f + b.ph) * std::sin(t * 0.37f + f * 5.f);
                const float a = amt * edge * pulse;
                const float g = 0.5f + 0.5f * std::sin(f * b.freq + t * 0.5f + b.ph);  // Farbwelle entlang des Bandes
                if (ok && okPrev) {
                    auto V = [&](float x, float y, const float* c, float aa) { uiB.push_back(UiV{x, y, 0.f, 0.f, c[0], c[1], c[2], aa, 0.f}); };
                    float lo0[3], lo1[3], md0[3], md1[3];
                    mixc(v.lo, v.mid, 0.25f * gk + v.hueJ, lo0); mixc(v.lo, v.mid, 0.25f * g + v.hueJ, lo1);
                    mixc(v.mid, v.lo, 0.3f * gk, md0); mixc(v.mid, v.lo, 0.3f * g, md1);
                    // Saum unter der Unterkante
                    V(fx0, fy0, lo0, 0.f); V(sxl, syl, lo1, 0.f); V(px0, py0, lo0, ab * 0.70f);
                    V(sxl, syl, lo1, 0.f); V(sx0, sy0, lo1, a * 0.70f); V(px0, py0, lo0, ab * 0.70f);
                    // unten -> Übergang
                    V(px0, py0, lo0, ab * 0.70f); V(sx0, sy0, lo1, a * 0.70f); V(pxm, pym, md0, ab * 0.45f);
                    V(sx0, sy0, lo1, a * 0.70f); V(sxm, sym, md1, a * 0.45f); V(pxm, pym, md0, ab * 0.45f);
                    // Übergang -> Spitze (verblasst)
                    V(pxm, pym, md0, ab * 0.45f); V(sxm, sym, md1, a * 0.45f); V(px1, py1, v.hi, 0.f);
                    V(sxm, sym, md1, a * 0.45f); V(sx1, sy1, v.hi, 0.f); V(px1, py1, v.hi, 0.f);
                }
                px0 = sx0; py0 = sy0; px1 = sx1; py1 = sy1; pxm = sxm; pym = sym; fx0 = sxl; fy0 = syl; ab = a; gk = g;
                okPrev = ok;
            }
        }
    }
    static int wxTile(int k) { static const int T[weather::KINDS] = {TILE_WX_RAIN, TILE_WX_SNOW, TILE_WX_ASH, TILE_WX_SAND}; return T[k]; }

    // Teilchen aller sichtbaren Wetterarten (je Art ein Bereich in wxV); start/cnt für das Zeichnen
    void buildWeatherVerts(const V3& cam, const V3& look, const V3& up, int start[weather::KINDS], int cnt[weather::KINDS]);
    void drawWeather(const V3& cam, const V3& look, const V3& up);
    void render();
