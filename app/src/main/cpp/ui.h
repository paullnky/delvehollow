// Oberfläche: Menüs, Anzeige im Spiel, Handbuch, Karte, Bedienung mit Finger, Controller und Tastatur.
// Dieser Kopf gehört zur Klasse Game und wird in game.h innerhalb der Klasse eingebunden. Hier steht, was es gibt; der
// Code dazu steht in ui.cpp.

    Touch touches[8];
    std::vector<UiSlot> uiSlots;
    double lastTapT = 0;                     // Doppeltipp im Inventar (Einsammeln)
    int lastTapSlot = -1;
    Stack* handOrigin = nullptr;             // Platz, aus dem der Stapel in der Hand stammt (Rückweg beim Loslassen im Leeren)
    float arrowX = 0, arrowY = 0, arrowW = 0, flameX = 0, flameY = 0, flameS = 0;  // Pfeil/Flamme des Bildschirms
    int armedSlot = -1;                       // Welt, deren Löschen gerade bestätigt werden muss
    double armedT = 0;

    // ----- Controller (Xbox, PlayStation und andere Android-Gamepads) -----
    // Belegung: linker Stick laufen, rechter Stick umsehen, A/Kreuz springen, RT/R2 halten abbauen, LT/L2 setzen bzw.
    // Werkbank/Ofen/Truhe öffnen, LB/RB (L1/R1) und Steuerkreuz links/rechts Hotbar, Y/Dreieck Inventar, B/Kreis zurück,
    // Start/Options ins Menü. In Menüs und im Inventar steuert der linke Stick einen Zeiger, A tippt.
    enum PadBtn { PB_A, PB_B, PB_X, PB_Y, PB_LB, PB_RB, PB_LT, PB_RT, PB_START, PB_SELECT, PB_UP, PB_DOWN, PB_LEFT, PB_RIGHT, PB_COUNT };
    struct Pad {
        float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0, hx = 0, hy = 0;  // Achsen (Sticks -1..1, Trigger 0..1, Steuerkreuz)
        bool key[PB_COUNT] = {};                                              // Tasten laut Tasten-Ereignissen
        bool down[PB_COUNT] = {}, prev[PB_COUNT] = {};                         // zusammengeführt (Taste oder Achse), dieses/letztes Bild
        double lastInput = -1e9;                                               // zuletzt benutzt (für den Zeiger)
        float cx = -1, cy = -1;                                                // Zeiger in Menüs/Inventar
        bool aTouch = false;                                                   // A hält gerade einen "Finger" am Zeiger
        double nextPlace = 0;
        int sel = -1;                                                          // Inventar: gewähltes Feld (Index in uiSlots)
        double nextNav = 0;                                                    // Inventar: Wiederholung beim Halten einer Richtung
        int navDir = -1;
        int fsel = -1, fctx = -1;                                              // Menüs, Optionen, Rezeptbuch: gewählter Knopf (ab 1.38)
        Stack* origin = nullptr;                                               // Inventar: Platz, von dem der Stapel in der Hand stammt
        bool rtAttack = false;                                                 // RT hält gerade einen Angriff (kein Abbauen)
        bool fresh = false;                                                    // ab 2.18 neue Tastendrücke noch nicht im Spiel verarbeitet
    } pad;
    static constexpr int PAD_TOUCH_ID = 1000;
    bool padPressed(int b) const { return pad.down[b] && !pad.prev[b]; }
    bool padReleased(int b) const { return !pad.down[b] && pad.prev[b]; }

    // ab 2.18: der Controller gilt als benutzt, solange danach kein Finger den Bildschirm berührt hat (bis 2.17: nur 20 s lang;
    // danach verschwand die Auswahl oder sprang auf den ersten Knopf). Auf der Xbox gibt es keinen Touch: immer.
    double lastTouchT = -1e9;
    bool padRecent() const;
    bool padCursorMode() const;
    static float padDead(float v, float dz = 0.18f);
    void padKey(int code, bool isDown);
    void padAxes(float lx, float ly, float rx, float ry, float lt, float rt, float hx, float hy);
    // ----- ab 2.25 Tastatur (angeschlossene oder Bluetooth-Tastatur, Chromebook, Android-Emulator am Rechner) -----
    // Im Spiel: W A S D laufen, Pfeiltasten umsehen, Leertaste springen (im Ballon und mit Noclip steigen, Umschalt sinken),
    // Q halten abbauen bzw. Tiere im Visier angreifen, F setzen bzw. benutzen, E Inventar auf und zu, 1 bis 8 Platz in der
    // Schnellleiste (Komma und Punkt: einen Platz zurück bzw. weiter), R essen, verbinden oder gießen, X aufstehen bzw.
    // aussteigen, V Perspektive, T tanzen, M Karte, O Einstellungen. Die Maus bleibt der Finger: ziehen = umsehen, tippen =
    // setzen, halten = abbauen; Menüs und das Inventar bedient sie wie bisher. Ist die Bildschirmtastatur oder der
    // Ziffernblock für den Seed offen, schreiben die Tasten dort hinein. (Nicht auf der Xbox: dort gibt es nur den Controller.)
#if !defined(DVH_UWP)
    enum KeyAct { KA_FWD, KA_BACK, KA_LEFT, KA_RIGHT, KA_LOOK_L, KA_LOOK_R, KA_LOOK_U, KA_LOOK_D, KA_JUMP, KA_SINK, KA_BREAK, KA_PLACE, KA_COUNT };
    struct Keys {
        bool down[KA_COUNT] = {};  // gehaltene Tasten
        bool attack = false;       // Q hält gerade einen Angriff (kein Abbauen), wie RT am Controller
        double nextPlace = 0.0;    // F gehalten: nächstes Setzen
        double lookT0 = 0.0;       // seit wann eine Pfeiltaste gehalten ist (das Umsehen wird schneller)
    } keys;
    void keysRelease() { for (bool& b : keys.down) b = false; keys.attack = false; }
    static int keyActOf(int code);
    bool keyEvent(int code, bool isDown, bool repeat);  // Eine Taste wurde gedrückt (isDown) oder losgelassen; repeat = die gehaltene Taste wiederholt sich. true = verarbeitet.
    void keyPlay(float dt, bool& breakHeld);  // Gehaltene Tasten im Spiel (im update, nach Touch und Controller)
#else
    void keysRelease() {}
    void keyPlay(float, bool&) {}
#endif

    // Einmal pro Bild: Tasten und Achsen zusammenführen, Menüs/Inventar per Zeiger bedienen
    void padFrame(float dt);

    // Richtung von Steuerkreuz (sofort) oder linkem Stick (mit Wiederholung 0,28 s, dann 0,12 s): 0 rechts, 1 links, 2 unten, 3 oben ab 2.18 wiederholt auch ein gehaltenes ...
    int padNavDir();

    // Nächstes Ziel in Richtung dir (bevorzugt in derselben Zeile/Spalte); -1, wenn dort nichts liegt
    template <class GetRect>
    static int padStep(int cur, int n, int dir, GetRect rectOf) {
        float cx0, cy0, cw, chh;
        rectOf(cur, cx0, cy0, cw, chh);
        const float cx = cx0 + cw * 0.5f, cy = cy0 + chh * 0.5f, cs = std::min(cw, chh);
        float best = 1e18f;
        int bi = -1;
        for (int i = 0; i < n; ++i) {
            float x, y, w, h;
            if (i == cur || !rectOf(i, x, y, w, h)) continue;
            const float dx = x + w * 0.5f - cx, dy = y + h * 0.5f - cy;
            const float along = dir == 0 ? dx : dir == 1 ? -dx : dir == 2 ? dy : -dy;
            // ab 2.32 quer gemessen bis zum Rand des Ziels, nicht bis zu seiner Mitte: Überdeckt ein Ziel die eigene Spalte bzw. Zeile
            // (z. B. ein Regler über die ganze Breite), zählt quer 0. Bis 2.31 sprang man von einem Schalter am Rand nach oben auf
            // einen Reiter statt auf den Regler darüber, weil dessen Mitte weit seitlich lag.
            const float across = (dir < 2) ? std::max(0.f, std::max(y - cy, cy - (y + h))) : std::max(0.f, std::max(x - cx, cx - (x + w)));
            if (along < cs * 0.3f) continue;
            const float score = along + across * 2.5f;
            if (score < best) { best = score; bi = i; }
        }
        return bi;
    }

    // ----- Knöpfe in Menüs (ab 1.38): Rechteck und die Stelle, die "angetippt" wird -----
    // tag ab 2.18: Optionen = Nummer des Reglers (die ganze Zeile ist ein Ziel, links/rechts verstellt), Welten = Nummer der Welt
    struct PadT { float x, y, w, h, tx, ty; int tag = -1; };
    void padTargets(std::vector<PadT>& T);
    std::vector<PadT> padT;
    void padFocus();

    // ab 2.18 Hervorhebung des gewählten Knopfs (bis 2.17 ein dicker gelber Rahmen): der Knopf wird heller, dazu ein schmaler weißer Rand mit weichem, langsam pulsierendem ...
    void outlineRect(float x, float y, float w, float h, float t, float r, float g, float b, float a);

    // ab 2.32 deutlich kräftiger (in 2.18 bis 2.31 auf dem Fernseher kaum zu sehen): Der Knopf wird klar heller, ein breiter weißer Rand mit dunkler Kante außen hebt ihn von ...
    void drawFocusGlow(float x, float y, float w, float h);
    void drawPadFocus();

    // Spielsteuerung per Controller (im update, nach den Touch-Eingaben)
    void padPlay(float dt, bool& breakHeld);
    // ----- Inventar per Controller: linker Stick oder Steuerkreuz springt von Feld zu Feld -----
    // A: Stapel aufnehmen bzw. den Stapel in der Hand hier ablegen (zusammenführen/tauschen); nur A legt ab.
    // X: halben Stapel aufnehmen bzw. ein einzelnes Stück aus der Hand hier ablegen. Ergebnis-/Ausgabefeld: herstellen bzw. entnehmen.
    // Mülleimer: Stapel in der Hand löschen. Buch-Knopf: Rezeptbuch (dort wieder mit Zeiger).
    // ab 2.18: auf der Xbox gibt es keinen Touchscreen; Knöpfe, die nur zum Antippen da sind, fehlen dort
#if defined(DVH_UWP)
    static constexpr bool kTouchUi = false;
#else
    static constexpr bool kTouchUi = true;
#endif
    // ab 2.27 Mac: Im Spiel (kein Inventar, kein Menü, nicht tot) gehört die Maus dem Blick: Sie ist gefangen, der Zeiger ist
    // weg, Bewegen sieht sich um, die linke Taste baut ab bzw. greift an (wie Q), die rechte setzt bzw. benutzt (wie F), das
    // Mausrad wählt den Platz in der Schnellleiste. Esc gibt die Maus frei, Tab fängt sie wieder. Mit freier Maus ist sie der
    // Finger wie am Handy. Die Knöpfe, die nur zum Antippen da sind (Springen, Inventar), verschwinden, solange sie gefangen ist.
#if defined(DVH_MAC)
    static constexpr bool kMac = true;
    static constexpr float MAC_MOUSE_RAD = 0.0030f;  // Drehung je Punkt Mausweg (mal Blickempfindlichkeit)
    bool touchHud() const { return !dvhMacMouseCaptured(); }
    void macFrame();
#else
    static constexpr bool kMac = false;
    static constexpr bool touchHud() { return kTouchUi; }
#endif
    static constexpr int INV_EXTRA = 7;  // (ab 2.23: 6 = Tänze)

    // ab 2.18 Ziele neben den Plätzen im Inventar (Bildschirmmaße): 0 MENU, 1 KARTE, 2 Einstellungen, 3 Handbuch, 4 Perspektive, 5 Inventar-Knopf (schließt)
    bool invExtraRect(int k, float& x, float& y, float& w, float& h) const;
    bool padSlotNav() const { return mode == Mode::PLAY && invOpen && !mapOpen && screenMode != 4 && screenMode != 9 && padRecent(); }
    static bool padSelectable(const UiSlot& u) { return (u.kind >= 0 && u.kind <= 4) || (u.kind >= 6 && u.kind <= 16); }
    void padInventory();

    // Y im Inventar (ab 1.38) | Rüstung, Rucksack, Bernsteinkette: anziehen (Getragenes tauscht den Platz)
    Stack* equipSlotFor(const Stack& st);

    // ab 1.67: Doppeltipp auf Rüstung oder eine Kette (im Inventar, in der Hotbar oder im Rucksack) zieht sie an; was dort schon getragen wird, kommt auf den frei werdenden ...
    bool quickEquip(Stack* st);

    // Stapel auf Zielplätze verteilen: erst gleiche Stapel auffüllen, dann freie Plätze
    int transferTo(Stack& src, const std::vector<Stack*>& dst);
    std::vector<Stack*> invRange(int from, int to) { std::vector<Stack*> v; for (int i = from; i < to; ++i) v.push_back(&inv.slots[i]); return v; }

    // Zielplätze im geöffneten Behälter für diesen Stapel (leer = passt dort nicht hinein)
    std::vector<Stack*> containerTargets(const Stack& st);
    bool containerScreen() const { return screenMode == 2 || screenMode == 3 || screenMode == 6 || screenMode == 7 || screenMode == 8; }
    bool padQuickMove(int idx);
    void padSlotAction(int idx, bool alt);
    void drawPadSlotSelection();
    float hudK() const { return float(hudPct) / 100.f; }
    static constexpr int RENDER_MIN = 50;  // ab 1.79 Renderqualität: 50..100 % (siehe renderPct)

    // ab 2.18 Gamma (Grafik): Kurve über das fertige Weltbild, Farbe hoch 100/gammaPct (100 = unverändert, größer = hellere Mitteltöne).
    // Anders als die Helligkeit (Lichtstufen in der Welt) wirkt es auf jede Farbe, auch auf Himmel, Wasser und Gegenstand in der Hand.
    int gammaPct = 100;
    static constexpr int GAMMA_MIN = 50, GAMMA_MAX = 200;
    static void wpColor(int c, float& r, float& g, float& b);
    void addWaypointAtMapCenter();
    template <class ToScreen>
    void drawWaypointsOnMap(ToScreen& toScreen, float mx, float my, float mw, float mh, float ms) {
        // Fadenkreuz in der Mitte: dort setzt der Fähnchen-Knopf den neuen Wegpunkt
        const float cxm = mx + mw * 0.5f, cym = my + mh * 0.5f, t = std::max(1.f, std::floor(H * 0.003f));
        rect(cxm - ms * 0.9f, cym - t * 0.5f, ms * 0.6f, t, 1, 1, 1, 0.7f); rect(cxm + ms * 0.3f, cym - t * 0.5f, ms * 0.6f, t, 1, 1, 1, 0.7f);
        rect(cxm - t * 0.5f, cym - ms * 0.9f, t, ms * 0.6f, 1, 1, 1, 0.7f); rect(cxm - t * 0.5f, cym + ms * 0.3f, t, ms * 0.6f, 1, 1, 1, 0.7f);
        const float lp = std::max(1.f, std::floor(H * 0.0032f));
        for (const Waypoint& w : waypoints) {
            float sx, sy, r, g, b;
            const bool in = toScreen(w.x + 0.5f, w.z + 0.5f, sx, sy, ms);
            wpColor(w.color, r, g, b);
            const float a = w.on ? 1.f : 0.45f;
            triangle(sx, sy - ms * 1.1f, sx - ms * 0.8f, sy, sx + ms * 0.8f, sy, 0.05f, 0.05f, 0.07f, a);
            triangle(sx - ms * 0.8f, sy, sx + ms * 0.8f, sy, sx, sy + ms * 1.1f, 0.05f, 0.05f, 0.07f, a);
            triangle(sx, sy - ms * 0.8f, sx - ms * 0.55f, sy, sx + ms * 0.55f, sy, r, g, b, a);
            triangle(sx - ms * 0.55f, sy, sx + ms * 0.55f, sy, sx, sy + ms * 0.8f, r, g, b, a);
            if (in) drawTextShadowC(w.name.c_str(), sx, sy + ms * 1.3f, lp, r, g, b);
        }
    }
    bool wpMarkerTap(float x, float y);

    // Fenster: Name, Lage, Knöpfe IN DER WELT AN/AUS, NAME, FARBE, LOESCHEN, OK
    void wpPopupGeo(float& px, float& py, float& pw, float& ph, float bx[5], float& by, float& bw, float& bh) const;
    void drawWpPopup();
    void wpPopupTap(float x, float y);

    // ----- Bildschirmtastatur (A-Z, 0-9, Leerzeichen, Löschen, OK) -----
    struct Key { const char* label; char ch; float x, y, w, h; };  // ch: 0 = OK, 8 = Löschen
    std::vector<Key> keyboardKeys() const;
    void drawKeyboard();
    void keyboardTap(float x, float y);

    // ein Zeichen der Bildschirmtastatur (0 = OK, 8 = Löschen); ab 2.25 auch von einer echten Tastatur (keyEvent)
    void kbChar(char ch);

    // In der Welt: eingeschaltete Wegpunkte und das eigene Grab, durch Wände sichtbar, mit Entfernung
    void drawWaypointWorldOne(float wx, float wy, float wz, const char* name, float r, float g, float b);
    void drawWaypointsWorld();

    // ab 1.80 Knopf GIESSEN: wie ESSEN, darin die Kanne; beim Gießen füllt sich der Rand von unten
    void drawWaterButton();
    float loadProgress() const;
    const char* loadStageText() const;

    // MENU aus dem Spiel: erst das Vorschaubild im nächsten Bild aufnehmen, dann speichern und ins Hauptmenü
    void goMenuSoon();
    void goMenu();

    bool backHandled() const { return mode != Mode::MENU; }
    void onBack();
    void drawRewardMsg();

    // ----- Zeichnen -----
    // ===== ab 1.65: Oberfläche gebündelt. Alle Rechtecke, Linien, Kreise und Kacheln landen als Dreiecke in einem Puffer, der erst
    // gezeichnet wird, wenn sich die Textur ändert, ein anderes Programm drankommt oder das Bild fertig ist (statt eines
    // Zeichenaufrufs je Rechteck: Text bestand aus Hunderten davon). =====
    struct UiV { float x, y, u, v, r, g, b, a, m; };
    std::vector<UiV> uiB;
    GLuint uiVbo = 0;
    size_t uiVboCap = 0;
    int uiFlushes = 0;  // (für Tests)
    float uiFade = 1.f;  // ab 1.69: Deckkraft der Spiel-Oberfläche (Optionen > Grafik > Transparenz der Oberfläche)

    // ab 1.92: Bedienfelder (Inventar, Werkbank, Ofen, Truhen, Rezeptbuch, Sägetisch, Karte) werden mit der Größe der Anzeige
    // um die Bildmitte skaliert. Die Felder rechnen weiter in ihren gewohnten Maßen; erst beim Ablegen der Ecken wird skaliert,
    // Fingerpositionen werden umgekehrt zurückgerechnet (panelInX/Y). Ganzflächige Rechtecke (Abdunkeln) bleiben unverändert.
    bool uiXfOn = false;
    float uiXfK = 1.f;
    float uiXfBox[4] = {1e9f, 1e9f, -1e9f, -1e9f};  // Ausdehnung des Bedienfelds (ungeskaliert) im laufenden Bild
    float panelExt[4] = {0.f, 0.f, 0.f, 0.f};       // ... im letzten Bild (0 = noch unbekannt)
    float panelKCur = 1.f;                          // Faktor des zuletzt gezeichneten Bedienfelds (für die Finger)
    float panelK() const;
    float panelInX(float x) const { return W * 0.5f + (x - W * 0.5f) / panelKCur; }
    float panelInY(float y) const { return H * 0.5f + (y - H * 0.5f) / panelKCur; }
    void beginPanelXf();
    void endPanelXf();
    bool uiXfFull(float x0, float y0, float x1, float y1) const { return x0 <= 1.f && y0 <= 1.f && x1 >= W - 1.f && y1 >= H - 1.f; }
    void uiXfPt(float& x, float& y);
    void uiTri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a);

    // Viereck aus 4 Ecken in Streifen-Reihenfolge (0 1 / 2 3); tex: uv der Ecken (nullptr = einfarbig)
    void uiQuad(const float* v0, const float* uv, float r, float g, float b, float a);
    void uiFlush() { uiFlushBlend(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_FUNC_ADD); }

    // ab 2.05 mit wählbarem Mischen (Farbkurve); danach wieder das übliche
    void uiFlushBlend(GLenum sf, GLenum df, GLenum eq);
    void rect(float x, float y, float w, float h, float r, float g, float b, float a);

    // Kachel auf ein beliebiges Viereck (Ecken: oben links, oben rechts, unten links, unten rechts); mirror = waagerecht gespiegelt
    void texQuad(const float* px, const float* py, int tile, bool mirror, float tint, float alpha = 1.f);

    // ----- Stil von Inventar und Hotbar: dunkler Schiefer mit Pixel-Rahmen, Felder mit Nieten -----
    float uiPx() const { return std::max(1.f, std::floor(H * 0.0035f)); }
    void panelBox(float x, float y, float w, float h, float al = 1.f);
    void slotBox(float x, float y, float s, bool hl = false, bool warm = false, float al = 1.f);

    void texRect(float x, float y, float w, float h, int tile, float alpha = 1.f) { texRectSub(x, y, w, h, tile, 0.f, 0.f, 1.f, 1.f, alpha); }

    // Ausschnitt (su0..su1, sv0..sv1 innerhalb der Kachel, 0..1) einer Atlas-Kachel zeichnen
    void texRectSub(float x, float y, float w, float h, int tile, float su0, float sv0, float su1, float sv1, float alpha = 1.f);
    void line(float x0, float y0, float x1, float y1, float th, float r, float g, float b, float a);
    bool heldRole(Touch::Role role) const;
    void circle(float cx, float cy, float rad, float r, float g, float b, float a);

    // Rechts gibt es nur noch den Sprung-Knopf, tief in der Daumenecke. Der linke Rand bleibt für den Joystick frei.
    // ab 1.91 alle Maße der Spielanzeige mit hudK() (Regler GRÖSSE DER ANZEIGE)
    float jumpR() const { return H * 0.100f * hudK(); }
    float jumpX() const { return std::max(W - H * 0.18f * hudK(), W * 0.40f + H * 0.33f * hudK()); }
    float jumpY() const;

    // Hotbar: unten mittig
    float slotS() const { return std::min(H * 0.082f * hudK(), W * 0.84f / (SLOTS + 2.6f)); }  // ab 1.91 skaliert, passt aber immer auf den Bildschirm
    float slotGap() const { return slotS() * (0.010f / 0.082f); }
    float barX0() const { return W * 0.5f - (SLOTS * slotS() + (SLOTS - 1) * slotGap()) * 0.5f; }
    float barY0() const { return H - slotS() - H * 0.035f * std::min(1.f, hudK()); }
    int slotAt(float x, float y) const;

    // Rucksack-Button oben rechts
    float bagX() const { return W - H * 0.075f * hudK(); }
    float bagY() const { return H * 0.085f * hudK(); }
    float bagR() const { return H * 0.055f * hudK(); }
    float camBtnX() const { return bagX() - bagR() * 2.5f; }
    float hbBtnX() const { return camBtnX() - bagR() * 2.5f; }  // ab 1.72 Handbuch-Knopf links neben dem Perspektive-Knopf
    float optBtnX() const { return hbBtnX() - bagR() * 2.5f; }  // ab 1.73 Zahnrad (Einstellungen) links neben dem Handbuch-Knopf
    float danceBtnX() const { return optBtnX() - bagR() * 2.5f; }  // ab 2.23 Tänze, links neben dem Zahnrad

    // ab 1.61: Aussteigen-Knopf über der Höhensteuerung (nur im Ballon)
    float exitBtnX() const { return jumpX(); }
    float altPx() const { return std::max(1.f, std::floor(jumpR() * 2.6f / 23.f)); }  // Pixelgröße der Höhensteuerung
    float exitBtnY() const { return jumpY() - altPx() * 11.5f - altPx() * 2.f - altPx() * 8.f; }  // ab 1.61: Perspektive-Knopf links neben dem Inventar-Knopf

    // Bildschirme (Inventar / Werkbank / Ofen): alle Plätze in einer Liste, genutzt zum Zeichnen und Antippen
    void layoutChest(std::vector<UiSlot>& L, float* panel);
    void layoutScreen(std::vector<UiSlot>& L, float* panel);

    // Ziffern aus Balken (7 Segmente), damit keine Schrift nötig ist
    void digit(float x, float y, float h, int d, float a);
    void digitWhite(float x, float y, float h, int d);
    void number(float xRight, float y, float h, int n);

    // ab 1.85: Schimmer über einem Bild (nur auf seinen sichtbaren Pixeln): violetter Glanz, über den ein heller Streifen wandert
    void drawEnchantShimmer(float ix, float iy, float is, int tile);
    void drawStack(const Stack& st, float x, float y, float s);

    // 10 Herzen über der Hotbar (links), Rüstungsanzeige über der Hotbar (rechts, nur mit Rüstung)
    void pixelIcon(const char* const* rows, int nr, float x, float y, float px, float cut, float r, float g, float b, float er, float eg, float eb);

    // ab 1.61: Höhensteuerung des Heißluftballons nach der Vorlage (an der Stelle des Sprung-Knopfs): obere Hälfte gedrückt halten = steigen, untere = sinken
    void drawAltitudeControl();

    // ab 1.88: die Leiste des Basaltkönigs nur in seiner Halle; ab 1.94 wieder im Umkreis, aber nur 20 Blöcke (vorher verschwand
    // sie schon, sobald man ein Stück aus der Halle zurückwich)
    static constexpr float WARDEN_BAR_R = 20.f;
    bool wardenBarFor(const Mob& m) const {
        return std::hypot(m.x - pos.x, m.z - pos.z) < WARDEN_BAR_R && std::fabs(m.y - pos.y) < 14.f;
    }

    // ab 1.75: Lebensleiste der Spinnenkönigin oben in der Mitte, solange sie in der Nähe ist und kämpft (oder verletzt ist)
    const Mob* bossNear() const;

    // ab 1.82: Hinweis am Schwefelloch, wenn die Schattenrüstung fehlt
    float portalMsgT = 0.f;
    void drawPortalMsg();
    bool fullShadowArmor() const;
    void drawBossBar();
    void drawHearts(bool manaOnly = false);

    // Luftbalken (blau) über den Herzen: nur sichtbar, solange die Luft nicht voll ist; leert sich unter Wasser in 10 s
    void drawAirBar();

    // Todesbildschirm mit Knopf zum Wiederbeleben
    void deathBtnRect(float& x, float& y, float& w, float& h) const {
        w = H * 0.62f; h = H * 0.12f; x = (W - w) * 0.5f; y = H * 0.58f;
    }
    void drawDeathScreen();

    // Zweithand im Spiel: links neben der Hotbar (mit etwas Abstand)
    float offX() const { return barX0() - slotS() - slotGap() * 4.f; }
    bool offhandAt(float x, float y) const;
    void drawHotbar();
    void drawInventory();

    // ab 1.95 fünfzackiger Stern (Favoriten), mit dunklem Rand
    void drawStar(float cx, float cy, float r, float cr, float cg, float cb);

    // Zeile unter dem Namen: ab 1.95 bei Ketten und Accessoires die Wirkung aus accessoryDefs() in der eingestellten Sprache
    static const char* effectText(const Stack& s);

    // ab 1.56: Sonderwirkung einer Rüstung aus Edelstein (Zeile unter dem Namen)
    static const char* armorEffectText(uint8_t t);

    // Name eines Gegenstands mittig über dem Inventar bzw. dem Rezeptbuch (panelTop = Oberkante des Rahmens)
    void drawItemLabel(const char* nm, float panelTop, const char* sub = nullptr);

    // Lautsprecher-Knopf oben links: durchgestrichen = Ton aus
    float sndX() const { return H * 0.075f; }
    float sndY() const { return H * 0.085f; }
    void drawSoundButton();

    // Koordinatenanzeige oben links, rechts neben dem Ton-Knopf
    // ab 1.64: Bilder pro Sekunde oben rechts (gemittelt über eine halbe Sekunde)
    double fpsT0 = 0.0;
    int fpsFrames = 0;
    float fpsShown = 0.f;
    void drawFps();

    // ab 1.96 Leistungsanzeige (Schalter unter ALLGEMEIN): je halbe Sekunde gemittelt. Bildzeit (von Bild zu Bild, mit Maximum),
    // Rechenzeit des Hauptfadens für Spiellogik, Nachladen und das Absenden der Zeichnungen, gezeichnete Chunks und Aufrufe,
    // Dreiecke, geladene Chunks (davon mit Blockzuständen), Tiere und belegter Arbeitsspeicher.
    int statDraws = 0, statTris = 0, statChunksDrawn = 0;
    double perfLastFrameT = 0.0;
    struct Perf {
        double t0 = 0.0, sumDt = 0.0, maxDt = 0.0, sumUpd = 0.0, sumStr = 0.0, sumRen = 0.0, sumLod = 0.0; int n = 0;
        float fps = 0.f, avgMs = 0.f, maxMs = 0.f, updMs = 0.f, strMs = 0.f, renMs = 0.f, lodMs = 0.f; long rssMb = 0;
    } perf;
    double perfLodAcc = 0.0;  // ab 2.00: Zeit der LOD-Verwaltung in diesem Bild (steckt im Nachladen)

    // ab 2.09 Zeit auf dem Grafikchip je Bild (GL_EXT_disjoint_timer_query): eine Messung je Bild, ausgewertet ein paar Bilder
    // später (die Grafikeinheit hängt hinterher), je halbe Sekunde gemittelt. Ohne die Erweiterung: -1 (nicht messbar).
    static constexpr GLenum GL_TIME_ELAPSED_X = 0x88BF, GL_QUERY_RESULT_X = 0x8866, GL_QUERY_RESULT_AVAILABLE_X = 0x8867, GL_GPU_DISJOINT_X = 0x8FBB;
    typedef void (*PfnGetQueryObjectui64v)(GLuint, GLenum, uint64_t*);
    struct GpuTimer {
        int state = 0;  // 0 noch nicht geprüft, 1 geht, 2 nicht vorhanden
        PfnGetQueryObjectui64v get64 = nullptr;
        GLuint q[4] = {0, 0, 0, 0};
        bool busy[4] = {false, false, false, false};
        int next = 0, open = -1;
        double sumMs = 0.0, t0 = 0.0; int n = 0;
        float ms = -1.f;  // Mittel der letzten halben Sekunde, -1 = nicht messbar / noch nichts
    } gpuT;
    void gpuTimerBegin();
    void gpuTimerEnd();
    static long readRssMb();
    void perfAdd(double frameDt, double upd, double str, double ren);

    // Für alle verständlich (ab 1.96 überarbeitet): eine kleine Zeile oben links mit drei Ampelwerten, Bilder pro Sekunde,
    // Handy-Auslastung und Arbeitsspeicher. Antippen klappt sie mit Erklärung und Tipp auf. Steht unter den Koordinaten,
    // wenn diese an sind. Die Handy-Auslastung ist der Anteil der Zeit je Bild, den das Spiel braucht (Hauptfaden); schafft das
    // Handy die Ziel-Bildrate nicht, zählt die tatsächliche Bildzeit (dann auch die Grafik). 100 % = am Limit.
    bool perfOpen = false;
    float perfBox[4] = {0, 0, 0, 0};  // zuletzt gezeichneter Bereich (zum Antippen)
    static long memTotalMb();

    // Wärme (Android 11+): 0 normal, 1 leicht, 2 mittel, 3 stark gedrosselt ... ; -1 unbekannt
    static int thermalStatus();
    float targetFps() const { return fpsLimit < FPS_MAX ? float(fpsLimit) : 60.f; }
    int perfLoadPct() const;
    int perfRamPct() const { const long t = memTotalMb(); return t > 0 ? int(std::lround(100.0 * double(perf.rssMb) / double(t))) : 0; }

    // Ampel: 0 grün, 1 gelb, 2 rot
    int fpsLevel() const { const float f = perf.fps; return f >= std::min(45.f, targetFps() * 0.9f) ? 0 : (f >= 25.f ? 1 : 2); }
    static int pctLevel(int p, int y, int r) { return p >= r ? 2 : (p >= y ? 1 : 0); }
    float perfTop() const;
    void drawPerf();
    bool perfHit(float tx, float ty) const { return tx >= perfBox[0] && tx <= perfBox[0] + perfBox[2] && ty >= perfBox[1] - H * 0.01f && ty <= perfBox[1] + perfBox[3] + H * 0.01f; }

    // ab 1.67: Weltpunkt -> Bildschirm (false = hinter der Kamera)
    bool worldToScreen(float x, float y, float z, float& sx, float& sy) const;

    // ab 1.67: Schadenszahlen steigen über dem getroffenen Tier auf und verblassen in einer Sekunde
    void drawDmgNums();

    // ab 1.67: Uhr oben in der Mitte (Spielzeit: eine Stunde je Minute, Sonnenaufgang 06:00, Sonnenuntergang 22:00)
    void drawClock();

    // ab 1.87: In der Schwefeltiefe zählen die angezeigten Koordinaten vom Schwefelloch aus: sein mittlerer Block liegt bei 0, 0.
    // (Intern liegt die Schwefeltiefe weiter bei x 36864 bis 65536, damit sich ihre Koordinaten nie mit der Oberwelt überschneiden.)
    static int shownX(int x) { return sulfur::inZoneX(x) ? x - sulfur::SD_PORTAL_X : x; }
    static int shownZ(int x, int z) { return sulfur::inZoneX(x) ? z - sulfur::SD_PORTAL_Z : z; }
    void drawCoords();

    // ab 1.61: Knopf für die Außenperspektive: Feld wie der Inventar-Knopf mit einem kleinen Pixel-Auge (Ich-Sicht) bzw. einer Figur
    void drawCameraButton();

    // ab 1.72: Handbuch-Knopf (nur bei geöffnetem Inventar): Feld wie der Perspektive-Knopf mit einem kleinen, aufgeschlagenen Buch
    void drawHandbookButton();

    // ab 1.73: Zahnrad-Knopf (nur bei geöffnetem Inventar): öffnet die Einstellungen, der Pfeil führt zurück ins Inventar
    void drawOptionsButton();

    // ab 2.23 Tänze: Knopf mit einer Figur, die die Arme hochwirft (nur bei geöffnetem Inventar), und die Auswahl dahinter
    void drawDanceButton();
    void danceMenuRect(int i, float& x, float& y, float& w, float& h) const;
    void drawDanceMenu();
    void danceMenuTap(float x, float y);

    // Aussteigen aus dem Ballon: Feld wie der Inventar-Knopf, darin eine Figur, die aus einem Korb nach links unten steigt ab 1.62 im Stil der Höhensteuerung (gleicher Rahmen, ...
    void drawExitButton();

    // ab 2.18: auf der Xbox steht vor der Aufschrift die Taste des Controllers (X ESSEN); sonst die Aufschrift wie bisher
    const char* padLabel(const char* de, char key) const;

    // ab 1.76 Knopf ESSEN (über dem Sprung-Knopf, an der Stelle des Aussteigen-Knopfs): Rahmen wie dieser, darin das Essen, darunter die Aufschrift; beim Essen füllt sich der ...
    void drawEatButton();
    void drawBagButton();

    // Graue Knöpfe mit Symbolen |
    void grayButton(float cx, float cy, float r, bool pressed);
    void triangle(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
        uiTri(x0, y0, x1, y1, x2, y2, r, g, b, a);
    }
    void iconArrowUp(float cx, float cy, float r);
    void iconPickaxe(float cx, float cy, float r);

    // ----- Schrift (Pixelbuchstaben), Menü und Ladebildschirm -----
    float textW(const char* t, float px) const { t = lang::tr(t); int n = int(std::strlen(t)); return n > 0 ? float(n * 6 - 1) * px : 0.f; }
    float fitPx(const char* t, float maxW, float wantPx) const;
    void drawText(const char* t, float x, float y, float px, float r, float g, float b, float a, int row0 = 0, int row1 = 7);
    void drawTextC(const char* t, float cx, float y, float px, float r, float g, float b, float a);
    void drawTextShadow(const char* t, float x, float y, float px, float r, float g, float b);
    void drawTextShadowC(const char* t, float cx, float y, float px, float r, float g, float b);

    // Kasten mit hellem Rand oben/links und dunklem unten/rechts
    // ab 2.34 Stil der Oberfläche: flache Flächen mit eingekerbten Ecken in dunklem Violett, Orange für Gewähltes und den
    // Hauptknopf, Schrift creme bzw. Flieder, Bildzeichen aus Bildpunkten
    struct UC { static constexpr float CREAM[3] = {1.f, 0.957f, 0.910f}, LILAC[3] = {0.788f, 0.749f, 0.878f}, ORANGE[3] = {1.f, 0.620f, 0.427f},
                                       VIOLET[3] = {0.357f, 0.290f, 0.525f}, PINK[3] = {1.f, 0.702f, 0.627f}, INK[3] = {0.169f, 0.122f, 0.235f}; };
    enum UiSt { UB_PANEL, UB_SEL, UB_ACC, UB_OFF, UB_RED, UB_FIELD, UB_SLOT, UB_COUNT };  // Feld/Knopf, gewählt, zweite Farbe, blass, löschen, Eingabe, Platz
    enum UiIc { UI_GEAR, UI_BARS, UI_CUP, UI_BOOK, UI_MAN, UI_DOOR, UI_PLAY, UI_BACK, UI_COPY, UI_PLUS, UI_BIGMAN, UI_PREV, UI_NEXT, UI_MINUS, UI_CAMERA, UI_PICTURE, UI_ICONS };
    void uiBox(float x, float y, float w, float h, int st, float al = 1.f);
    void uiBoxC(float x, float y, float w, float h, float r, float g, float b, float a);
    void uiLabelC(const char* t, float cx, float y, float px, int st);
    void uiButton(float x, float y, float w, float h, const char* label, float px, int st);
    void uiIcon(int id, float cx, float cy, float px, const float* c, float a = 1.f);
    void uiHeading(const char* t, float maxW = 0.f);
    void uiPair(const char* t, float cx, float y, float px, bool hot, bool en);
    void uiBarRect(int i, int n, float bw, float by, float bh, float& x, float& y, float& w, float& h) const;
    void uiBar(const int* icons, const char* const* labels, int n, float bw, float by, float bh);

    // ab 2.34 Weltmenü (Mode::PAUSE)
    static constexpr int PAUSE_BTNS = 7;  // ab 2.36 mit SCREENSHOT
    static const char* pauseBtnLabel(int i);
    void pauseBtnRect(int i, float& x, float& y, float& w, float& h) const;
    void openPause();
    void drawPause();
    void pauseTap(float x, float y);
    bool fromPause = false;  // Optionen, Statistik, Erfolge oder Handbuch aus dem Weltmenü geöffnet: Zurück führt dorthin
    Mode menuBackMode() { const bool p = fromPause; fromPause = false; return p ? Mode::PAUSE : Mode::MENU; }
    static uint32_t hash2(int a, int b);

    // Hintergrund aus Stein- und Bruchsteinblöcken (wie eine Wand), abgedunkelt und mit Fugen
    void drawStoneBackground();
    void drawTitle(float y, float px);

    // ab 2.18 Weltenauswahl als Liste: zehn flache Knöpfe in zwei Spalten zu je fünf (links Welt 1 bis 5, rechts 6 bis 10),
    // ohne Vorschaubild. Vorne die Nummer, daneben Name und zuletzt gespielt / Spielzeit, rechts Kopieren und Zahnrad.
    // (bis 2.17 drei große Karten mit Vorschaubild)
    struct MenuGeo { float cw, ch, gap, gapY, x0, y0, titlePx, titleY, ds; };
    MenuGeo menuGeo() const;

    // ab 2.18 Auswahl der Einzelspielerwelt im Mehrspieler-Menü: dieselbe Liste, etwas tiefer (über ihr steht die Frage)
    MenuGeo mpPickGeo() const { MenuGeo m = menuGeo(); m.y0 = H * 0.235f; m.ch = H * 0.125f; m.gapY = H * 0.015f; return m; }
    void slotRect(const MenuGeo& m, int i, float& x, float& y, float& w, float& h) const;
    void gearRect(const MenuGeo& m, int i, float& x, float& y) const;
    void copyRect(const MenuGeo& m, int i, float& x, float& y) const;

    // Nummer der Welt vorne im Knopf
    void badgeRect(const MenuGeo& m, int i, float& x, float& y, float& s) const;
    int renameSlot = -1;

    // ab 2.09 "09.12.2026" bzw. Spielzeit "3 STD 20 MIN" / "45 MIN"
    static std::string dateText(long long t);
    static std::string playText(double sec);

    // ----- ab 1.68: Pfeil nach links oben links (zurück zur vorherigen Seite), im Stil der übrigen Knöpfe -----
    void backArrowRect(float& x, float& y, float& s) const { s = H * 0.0963f; x = std::min(H * 0.0889f, W * 0.041f); y = H * 0.0444f; }  // ab 2.34
    bool backArrowHit(float px, float py) const;
    void drawBackArrow();

    // ----- ab 1.68: Hauptmenü: Knöpfe untereinander -----
    static constexpr int MAIN_BTNS = 9;  // ab 2.36 mit GALERIE  // ab 2.33 mit ERFOLGE (über HANDBUCH)  // ab 1.74 mit SKINS, ab 2.03 mit MEHRSPIELER (WELTEN heißt jetzt EINZELSPIELER)
    static const char* mainBtnLabel(int i);
    void mainBtnRect(int i, float& x, float& y, float& w, float& h) const;
    void drawMenu();
    void menuTap(float x, float y);

    // ab 2.18 Schriftgrößen der Weltliste: für alle Knöpfe gleich (der längste Name bzw. die längste Zeile bestimmt sie)
    void worldRowPx(const MenuGeo& m, float& namePx, float& infoPx);

    // zweite Zeile: zuletzt gespielt und Spielzeit (Seed in den Einstellungen der Welt)
    std::string worldInfoLine(int i) const;

    // ein Knopf der Weltliste; icons = Kopieren und Zahnrad zeigen (nicht in der Auswahl im Mehrspieler-Menü)
    void drawWorldRow(const MenuGeo& m, int i, bool icons);

    // Weltenauswahl (bis 1.67 das Startmenü selbst) |
    void drawWorlds();

    // Knopf IMPORTIEREN oben rechts in der Weltenauswahl (wie der Pfeil oben links)
    void importBtnRect(float& x, float& y, float& w, float& h) const;
    void drawImportBtn();
    void worldsTap(float x, float y);

    // Statistik-Bildschirm (ab 1.60): alle Welten zusammen, zwei Spalten |
    void drawStats();
    void statsTap(float x, float y) {
        if (backArrowHit(x, y)) { sfx.playFx(FX_CLICK, 0.6f); mode = menuBackMode(); }
    }

    // ===== ab 1.74 Skins: Übersicht (Standard + 8 eigene) und Editor =====
    skins::Store skinStore;
    int skinSel = -1;              // gewählter Platz in der Übersicht (-1 = Standard)
    bool skinEditing = false;      // Editor offen
    int skinEditSlot = 0;
    std::vector<skins::Skin> skinWorkV = std::vector<skins::Skin>(1);
    skins::Skin& skinWork() { return skinWorkV[0]; }
    int skinView = skins::V_FRONT;
    enum SkinTool : int { ST_PEN = 0, ST_FILL, ST_PICK, ST_ERASE, ST_MIRROR, ST_UNDO, ST_TOOLS };
    int skinTool = ST_PEN;
    bool skinMirror = false;  // ab 1.75 aus: linke und rechte Seite lassen sich getrennt gestalten (Spiegeln nur auf Wunsch)
    uint8_t skinCol[3] = {40, 80, 200};
    std::vector<skins::Skin> skinUndo;
    bool skinDelArmed = false, skinStroke = false;
    int skinLastC = -1, skinLastR = -1;

    // Zoom (Plus/Minus links neben der Malfläche): 1..4-fach; beim Zoomen zeigt die Fläche einen Ausschnitt, den man mit der Hand
    // (Verschieben) mit dem Finger bewegt. skinPanX/Y: Bildmitte in Pixeln der Ansicht
    static constexpr int SKIN_ZOOM_MAX = 4;
    int skinZoom = 1;
    float skinPanX = 7.f, skinPanY = 16.f;
    bool skinPanMode = false;
    float skinPanSX = 0.f, skinPanSY = 0.f, skinPanTX = 0.f, skinPanTY = 0.f;
    double skinHintUntil = 0.0;
    std::string skinsPath() const { return dataDir() + "/skins.dat"; }
    void loadSkins() { skinStore.load(skinsPath()); }
    void saveSkins() { skinStore.save(skinsPath()); }
    void writeSkinTiles(std::vector<uint8_t>& atlas) const;
    void applySkinGpu();
    void openSkins() { mode = Mode::SKINS; skinEditing = false; skinDelArmed = false; skinSel = skinStore.active; }
    void skinBack();
    const skins::Skin& skinOf(int slot) const { return slot >= 0 && slot < skins::SLOTS && skinStore.used[slot] ? skinStore.slot[size_t(slot)] : skins::standard(); }
    void skinStartEdit(int slot, const skins::Skin& from);
    void skinSaveEdit();

    // ----- Geometrie -----
    struct SkinOvGeo { float pvX, pvY, pvP, gx, gy, cs, gap, btnY, btnW, btnH, bx = 0.f; };
    float skinBtnY(const SkinOvGeo& g, int k) const { return g.btnY + float(k) * (g.btnH + H * 0.018f); }
    SkinOvGeo skinOvGeo() const;
    void skinCardRect(const SkinOvGeo& g, int i, float& x, float& y) const { x = g.gx + float(i % 3) * (g.cs + g.gap); y = g.gy + float(i / 3) * (g.cs + g.gap); }
    struct SkinEdGeo { float zX, zY, zS, zGap, tabX, tabY, tabW, tabH, boxX, boxY, boxW, boxH, cP, cX, cY, prX, prY, prP, toolX, toolY, toolW, toolH, palX, palY, palS, curX, curY, curS, shW, shH, doneX, doneY, doneW, doneH; };
    SkinEdGeo skinEdGeo() const;
    static const char* skinViewName(int v) { static const char* N[skins::VIEWS] = {"VORNE", "HINTEN", "LINKS", "RECHTS", "OBEN"}; return N[v]; }
    static const char* skinToolName(int t) { static const char* N[ST_TOOLS] = {"STIFT", "FUELLEN", "PIPETTE", "RADIERER", "SPIEGELN", "RUECKGAENGIG"}; return N[t]; }

    // Zeichnen | clip (ab 1.74 Zoom): nur innerhalb dieses Rechtecks zeichnen (x0, y0, x1, y1)
    void drawSkinView(const skins::Skin& sk, int view, float x, float y, float p, bool grid, const float* clip = nullptr);
    void skinClampPan();
    void drawZoomButtons(const SkinEdGeo& g);
    void skinButton(float x, float y, float w, float h, const char* label, bool on, bool enabled = true, int color = 0, float px = 0.f);
    void drawSkins();
    void drawSkinEditor();

    // Bedienung |
    void skinPaintAt(int view, int c, int r, bool erase);
    void skinFill(int view, int c, int r);
    void skinPushUndo() { skinUndo.push_back(skinWork()); if (skinUndo.size() > 30) skinUndo.erase(skinUndo.begin()); }
    void skinTouch(float x, float y, bool down);
    template <class F> void skinPadTargets(const F& add) {  // Controller: die Knöpfe der Skin-Seiten
        if (!skinEditing) {
            const SkinOvGeo g = skinOvGeo();
            for (int i = 0; i < 9; ++i) { float cx, cy; skinCardRect(g, i, cx, cy); add(cx, cy, g.cs, g.cs); }
            for (int k = 0; k < 3; ++k) add(g.bx, skinBtnY(g, k), g.btnW, g.btnH);
            return;
        }
        const SkinEdGeo g = skinEdGeo();
        add(g.doneX, g.doneY, g.doneW, g.doneH);
        for (int k = 0; k < 3; ++k) add(g.zX, g.zY + k * (g.zS + g.zGap), g.zS, g.zS);
        for (int v = 0; v < skins::VIEWS; ++v) add(g.tabX + v * (g.tabW + H * 0.012f), g.tabY, g.tabW, g.tabH);
        for (int t = 0; t < ST_TOOLS; ++t) add(g.toolX + float(t % 2) * (g.toolW + H * 0.015f), g.toolY + float(t / 2) * (g.toolH + H * 0.012f), g.toolW, g.toolH);
        for (int i = 0; i < 32; ++i) add(g.palX + float(i % 8) * (g.palS + H * 0.012f), g.palY + float(i / 8) * (g.palS + H * 0.012f), g.palS, g.palS);
        int vw, vh;
        skins::viewSize(skinView, vw, vh);
        for (int r = 0; r < vh; ++r) for (int c = 0; c < vw; ++c) {
            const float px0 = g.cX + c * g.cP, py0 = g.cY + r * g.cP;
            if (px0 + g.cP * 0.5f < g.boxX || px0 + g.cP * 0.5f > g.boxX + g.boxW || py0 + g.cP * 0.5f < g.boxY || py0 + g.cP * 0.5f > g.boxY + g.boxH) continue;  // außerhalb des Ausschnitts
            if (skins::pick(skinView, c, r).p >= 0) add(px0, py0, g.cP, g.cP);
        }
    }

    // ----- ab 1.68: Handbuch (Hauptmenü): Grundlagen, Gegenstände, Blöcke, Tiere. Links die Liste (seitenweise), rechts der Text -----
    static constexpr int HB_CATS = 4, HB_ROWS = 8;
    static const char* hbCatName(int c) { static const char* N[HB_CATS] = {"GRUNDLAGEN", "GEGENSTAENDE", "BLOECKE", "TIERE"}; return N[c]; }
    struct HbItem { uint8_t item = 0; uint16_t dmg = 0; int tile = -1; std::string title, body; bool recipe = false; };
    int hbCat = 0, hbPage = 0, hbSel = 0, hbTextPage = 0;
    bool hbEn() const { return lang::current() == lang::EN; }

    // Werte eines Gegenstands als Text (Werkzeug, Schwert, Rüstung, Essen, Brennstoff, Ofen, Stapel)
    std::string hbFacts(uint8_t t) const;
    const Recipe* hbRecipe(uint8_t t, uint16_t dmg) const;

    // ab 1.95 Handbuchseite ACCESSOIRES: Plätze, Fundorte und je Accessoire eine Zeile mit Wirkung (aus accessoryDefs())
    static std::string accessoryPage(bool en);

    // ab 2.32: Unter BLOECKE standen bis 2.31 nur die Blöcke mit eigener Seite (41), es fehlten Gras, Erde, Stein, die Hölzer,
    // Gesteine, Ziegel, Treppen und Stufen. Jetzt folgt auf die eigenen Seiten jeder weitere Block (isBlockType), mit einem Text
    // nach seiner Art, den Angaben aus hbFacts und, falls es eins gibt, dem Rezept.
    static bool hbNameHas(const char* nm, const char* part) { return nm && std::strstr(nm, part) != nullptr; }
    std::string hbAutoBlockText(uint8_t t, bool en) const;
    void hbAutoBlocks(std::vector<HbItem>& L) const;
    std::vector<HbItem> hbList(int cat) const;

    // Text in Zeilen umbrechen (feste Zeichenbreite); \n beginnt eine neue Zeile, Absätze bekommen eine Leerzeile
    static std::vector<std::string> wrapText(const std::string& s, int maxChars);
    struct HbGeo { float tabX[HB_CATS], tabY, tabW, tabH, lx, ly, lw, rowH, px, py, pw, ph, navY, navS, prevX, nextX, tPrevX, tNextX; };
    HbGeo hbGeo() const;
    void openHandbook() { hbCat = 0; hbPage = 0; hbSel = 0; hbTextPage = 0; mode = Mode::HANDBOOK; }
    bool hbFromGame = false;  // ab 1.72: aus dem Inventar geöffnet -> Zurück führt ins Inventar
    void handbookBack() { sfx.playFx(FX_CLICK, 0.6f); if (hbFromGame) { hbFromGame = false; mode = fromPause ? Mode::PAUSE : Mode::PLAY; fromPause = false; } else mode = Mode::MENU; }
    void hbIcon(const HbItem& h, float x, float y, float s);

    // Ergebnis: Zeilen und Zeilen je Seite des rechten Textfelds (für das Blättern im Text)
    void hbTextLayout(const HbGeo& g, const HbItem& h, float& tx, float& ty, float& px, int& perPage, std::vector<std::string>& lines) const;
    void drawHandbook();
    void handbookTap(float x, float y);

    // ----- Optionen-Bildschirm. ab 1.68 in drei Rubriken (Reiter oben): ALLGEMEIN (mit Steuerung), GRAFIK, SOUND; ZURÜCK = Pfeil oben links -----
    // Regler (feste Nummern, auch fürs Speichern): 0 Sichtweite, 1 Gesamtlautstärke, 2 Musik, 3 FPS-Limit, 4 Helligkeit, 5 Sichtfeld,
    // 6 Blickempfindlichkeit, ab 1.68 7-12 Geräuscharten (Blöcke, Tiere, Kampf/Zauber, Umgebung, Einsammeln, Menüs).
    // Schalter: 0 Koordinaten, 1 Sprache, 2 Auto-Springen, 3 FPS-Anzeige, 4 Uhr, 5 Leistungsmodus, 6 Texturdrehung, 7 Blick umkehren
    static constexpr int OPT_SLIDERS = 18, OPT_TOGGLES = 24 /* ab 2.34 Schalter 23: Vibration; ab 2.21 Schalter 16: Wellen; ab 2.28 Schalter 17 bis 20: Glühen, Filmlook, Lichtfarben, Nebel; ab 2.29 Schalter 21 und 22: Wolken, Wind */, OPT_TABS = 3 /* 2.29 bis 2.31 vier mit EFFEKTE */;  // ab 2.19 Schalter 15: Raytracing  // ab 2.18 Regler 17: Gamma, Schalter 14: dynamische Auflösung  // ab 2.13 Schalter 13: Schatten  // ab 2.06 Schalter 12: Kontrast normal/hoch  // ab 2.03 Schalter 11: Name im Mehrspieler  // ab 1.96 Schalter 9: Leistungsanzeige; ab 1.99 Schalter 10: LOD  // ab 1.85 Schalter 8: Musik normal/immer  // ab 1.79 Regler 15: Renderqualität  // ab 1.69 Regler 13: Transparenz der Oberfläche, ab 1.73 14: Wetter
    int optTab = 0;
    // ----- ab 2.34 Vibration beim Abbauen, ab 2.35 auch bei Knöpfen (nur Mobilgeräte), Einstellung VIBRATION unter ALLGEMEIN, Vorgabe AN -----
    enum { HAPTIC_HIT = 0, HAPTIC_BREAK = 1, HAPTIC_BUTTON = 2 };  // leichter Schlag, Block abgebaut, ab 2.35 Knopf angetippt
    bool vibrateOn = true;
    int hapticState = 0;  // 0 noch nicht geholt, 1 bereit, -1 geht nicht
#if !defined(DVH_UWP) && !defined(DVH_MAC)
    jobject hapticVib = nullptr, hapticAttr = nullptr, hapticFx[2] = {nullptr, nullptr};  // globale Verweise
    jmethodID hapticRun = nullptr;
#endif
    void haptic(int kind);

    static const char* optTabName(int t) { static const char* N[OPT_TABS] = {"ALLGEMEIN", "GRAFIK", "SOUND"}; return N[t]; }
    static const std::vector<int>& tabSliders(int t);
    static const std::vector<int>& tabToggles(int t);
    struct OptGeo {
        float x0, w, rowY[OPT_SLIDERS], trackY, trackH, btn, togX[OPT_TOGGLES], togYs[OPT_TOGGLES], togW, togH, k = 1.f;  // k ab 1.85: Größe der Regler
        bool sVis[OPT_SLIDERS], tVis[OPT_TOGGLES];
        float tabX[OPT_TABS], tabY, tabW, tabH;
        float quitX = 0.f, quitY = 0.f, quitW = 0.f, quitH = 0.f;  // ab 2.32 SPIEL VERLASSEN (nur aus dem Spiel geöffnet; quitW 0 = keiner)
    };
    OptGeo optGeo() const;

    // Regler i: Spur zwischen [-] und [+]; liefert Spur-Anfang und -Breite
    void optTrack(const OptGeo& g, int i, float& tx, float& tw, float& ty) const {
        tx = g.x0 + g.btn + H * 0.04f; tw = g.w - 2.f * (g.btn + H * 0.04f); ty = g.rowY[i] + g.trackY;
    }

    // ab 2.18 Schrift der Regler-Beschriftung und ihre Oberkante: immer ganz über dem Schieber (bis 2.17 ragte sie bei manchen Bildgrößen, z
    float optLabelPx(const OptGeo& g) const;
    float optLabelY(const OptGeo& g, int i, float lpS) const;
    void optStep(int i, int dir);

    // Wert, Grenzen und Schritt (Antippen von [-]/[+]) je Regler
    struct OptRange { int* v; int lo, hi, step, drag; const char* fmt; };
    OptRange optRange(int i);
    float optFrac(int i);
    void setOptionFromX(int i, float x);

    // Schalter i: Name (obere Zeile) und Wert (untere Zeile)
    void optToggleText(int i, const char*& name, const char*& value) const;
    bool optToggleOn(int i) const;

    // ab 1.48: feste Schriftgröße für eine Gruppe von Knöpfen. gen(out) liefert alle Texte, die dort je stehen können
    // (in der gerade eingestellten Sprache); geprüft wird in beiden Sprachen, damit sich die Größe nie ändert.
    template <class Gen>
    float stablePx(Gen gen, float maxW, float want) const {
        // ab 1.65: je Aufrufstelle (eigener Lambda-Typ = eigene Instanz) zwischengespeichert, solange sich Größen nicht ändern;
        // vorher wurden in jedem Bild alle Texte beider Sprachen neu zusammengesetzt
        static float cW = -1.f, cH = -1.f, cMax = -1.f, cWant = -1.f, cVal = 0.f;
        if (cW == float(W) && cH == float(H) && cMax == maxW && cWant == want) return cVal;
        const int keep = lang::current();
        float px = want;
        std::vector<std::string> out;
        for (int L = 0; L < lang::COUNT; ++L) {
            lang::current() = L;
            out.clear();
            gen(out);
            for (const std::string& s : out) px = std::min(px, fitPx(s.c_str(), maxW, px));
        }
        lang::current() = keep;
        cW = float(W); cH = float(H); cMax = maxW; cWant = want; cVal = px;
        return px;
    }
    static std::string fmt1(const char* f, unsigned v) { char b[64]; std::snprintf(b, sizeof b, lang::tr(f), v); return b; }
    void drawOptions();
    void optionsTap(float x, float y);
    void openOptions() { optTab = 0; optDrag = -1; mode = Mode::OPTIONS; }
    bool optFromGame = false;  // ab 1.73: aus dem Inventar geöffnet -> Zurück führt ins Inventar
    void leaveOptions();

    // ab 1.73: Handbuch oder Einstellungen über dem laufenden Spiel (aus dem Inventar geöffnet)
    bool gameOverlay() const { return (mode == Mode::HANDBOOK && hbFromGame) || (mode == Mode::OPTIONS && optFromGame) || mode == Mode::PAUSE || (fromPause && (mode == Mode::STATS || mode == Mode::ACHIEVE)); }
    void drawLoading();
    void beginUi();
    void renderMenuContent();
    void renderMenu();
    void overlayShot();
    void drawOverlayBackground();

    // ab 1.73: sichere Ränder (Systemleisten und Kameraausschnitt) über JNI abfragen; nur ab Android 15, vorher legt das System das Fenster selbst neben die Leisten
    void queryInsets();

    // ab 1.47: "Spiel verlassen" schließt die App ganz (nicht nur in den Hintergrund): speichern,
    // Aufgabe aus der Liste der letzten Apps entfernen (finishAndRemoveTask), dann den Prozess beenden.
    bool quitRequested = false;

    // ----- Neue Welt erstellen bzw. Einstellungen einer Welt (Zahnrad) -----
    // ab 1.47 zwei Spalten: links alle Rohstoffe / unsterblich / Inventar behalten, rechts Schwierigkeit / Start-Biom / Seed.
    // Start-Biom und Seed gibt es nur beim Erstellen; der Seed wird über einen Ziffernblock eingegeben (leer = zufällig).
    static constexpr int CREATE_ROWS = 5 /* 2.20 bis 2.31 sechste Zeile WASSER (ab 2.32 entfernt) */, NUM_START_BIOMES = 8;  // ab 1.70 vierte Zeile: Noclip, X-Ray; ab 1.71 fünfte: Tag/Nacht (eine breite Zelle)  // Start-Biom: zufällig + 7 Biome
    static int startBiomeId(int i);
    static const char* startBiomeName(int id);
    std::string seedText;      // eingegebener Seed (nur Ziffern), leer = zufällig
    bool seedPad = false;      // Ziffernblock für den Seed ist offen
    uint32_t createSeedShown = 0;  // Seed der vorhandenen Welt (Zahnrad), nur zur Anzeige
    struct CreateGeo { float x, w, colW, colX[2], h, rowY[CREATE_ROWS], btnY, btnW, createX, exportX, deleteX, nameY; };
    CreateGeo createGeo() const;

    // Feld (Spalte c, Zeile r): Text auf dem Knopf, an/aus und ob es antippbar ist (ab 1.97 ohne Hinweis darunter)
    void createCell(int c, int r, char* buf, size_t n, bool& on, bool& enabled) const;
    void drawCreate();
    void createTap(float x, float y);

    // ab 2.11 Welt löschen aus ihren Einstellungen, mit kleiner Rückfrage (vorher das Kreuz auf der Karte, zweimal tippen)
    bool delAsk = false;
    struct DelAskGeo { float x, y, w, h, btnY, btnW, btnH, noX, yesX; };
    DelAskGeo delAskGeo() const;
    void drawDeleteAsk();
    void deleteAskTap(float x, float y);
    void openCreate(int slot, bool existing);

    // Ziffernblock für den Seed: 1-9, LEEREN, 0, Löschen (<); OK schließt. Höchstens 10 Ziffern bis 4294967295.
    struct SeedPadGeo { float x, y, w, h, fieldY, fieldH, keyW, keyH, gap, keysY, okX, okY, okW, okH; };
    SeedPadGeo seedPadGeo() const;
    void seedKeyRect(const SeedPadGeo& s, int k, float& x, float& y) const;
    static const char* seedKeyLabel(int k);
    void drawSeedPad();
    void seedPadTap(float x, float y);
    void seedDigit(char d);
    void closeSeedPad() { seedPad = false; pad.fsel = -1; sfx.playFx(FX_CLICK, 0.6f); }

    // "MENU"-Knopf im Inventar-Bildschirm (oben links neben dem Lautsprecher)
    void menuBtnRect(float& x, float& y, float& w, float& h) const {
        w = H * 0.22f * hudK(); h = bagR() * 2.f; x = H * 0.03f * hudK(); y = bagY() - bagR();  // ab 1.92 auch die Breite mit der Größe der Anzeige
    }
    void drawMenuButton();

    // ---------- Karte (ab 1.56) ----------
    // Erkundete Chunks (alle, die einmal im Sichtkreis berechnet wurden) von oben, Norden oben, nicht gedreht. Verschieben mit
    // einem Finger, Zoomen mit zwei Fingern oder +/-. Spieler (Pfeil in Blickrichtung) und Startpunkt sind markiert.
    wmap::WorldMap worldMap;
    wmap::Colors mapColors;
    bool mapOpen = false;

    // ab 1.66: Karte nur bei Bedarf aktualisieren. Neu gebaute Chunks werden gesammelt; eingetragen werden sie bei offener
    // Karte alle sofort, sonst nur zwei je Bild (und alle vor dem Speichern), statt bei jedem Hochladen 256 Spalten abzusuchen.
    std::unordered_set<int64_t> mapPending;
    void flushMap(size_t budget);
    double mapCX = 0, mapCZ = 0;  // Weltposition in der Mitte der Karte
    float mapZoom = 4.f;          // Bildschirmpunkte je Block (bezogen auf 720 Punkte Bildhöhe)
    GLuint mapTex = 0;
    uint32_t mapTexVer = ~0u;
    double mapTexCX = 1e18, mapTexCZ = 1e18;
    float mapTexZoom = -1.f;
    int mapTexW = 0, mapTexH = 0;
    std::vector<uint8_t> mapBuf;
    static constexpr int MAP_TS = 512;  // Kartentextur 512 x 512 (genutzt wird ein Ausschnitt)
    static constexpr float MAP_ZMIN = 0.5f, MAP_ZMAX = 24.f;
    void mapBtnRect(float& x, float& y, float& w, float& h) const;
    void mapRect(float& x, float& y, float& w, float& h) const;
    float mapScreenZoom() const { return mapZoom * float(H) / 720.f; }  // Bildschirmpunkte je Block

    // Knöpfe auf der Karte: 0 zurück (oben links), 1 plus, 2 minus, 3 zum Spieler (rechts unten)
    void mapButton(int i, float& cx, float& cy, float& r) const;
    void openMap();

    // ab 2.04: im Mehrspieler alle Spieler auf der Karte (Punkt in eigener Farbe mit Namen); abschaltbar, gespeichert in options.cfg
    bool mapShowPlayers = true;
    int mapButtons() const { return mpActive() ? 6 : 5; }
    static void mpPlayerColor(int id, float& r, float& g, float& b);
    template <class ToScreen>
    void drawMapPlayers(ToScreen& toScreen, float ms) {
        if (!mpActive() || !mapShowPlayers) return;
        const float lp = std::max(1.f, std::floor(H * 0.0032f));
        for (const MpPeer& q : mpPeers) {
            if (!q.joined || !q.hasPos) continue;
            float sx, sy;
            const bool in = toScreen(q.x, q.z, sx, sy, ms * 1.2f);
            float r, g, b;
            mpPlayerColor(q.id, r, g, b);
            circle(sx, sy, ms * 0.95f, 0.06f, 0.06f, 0.08f, 1.f);
            circle(sx, sy, ms * 0.70f, q.dead ? 0.5f : r, q.dead ? 0.5f : g, q.dead ? 0.5f : b, 1.f);
            if (in) drawTextShadowC(q.name.c_str(), sx, sy + ms * 1.3f, lp, r, g, b);
        }
    }
    void mapZoomBy(float f) { mapZoom = std::max(MAP_ZMIN, std::min(MAP_ZMAX, mapZoom * f)); }
    void mapTouchDown(Touch& t, float x, float y);
    void mapTouchMove(Touch& t, float x, float y);

    // Karten-Knopf: kleine Kartenkachel mit Beschriftung
    void drawMapButton();

    // Kartenbild neu berechnen, wenn sich Ausschnitt, Zoom oder erkundete Chunks geändert haben
    void updateMapTexture(int tw, int th, float texZoom);
    void drawMap();
    BookGeo bookGeo() const;
    int bookPages() const { return std::max(1, (int(bookList().size()) + BOOK_PER - 1) / BOOK_PER); }

    // ab 1.71 Knöpfe im einheitlichen Stil |
    void uiBackBtn(float x, float y, float s);
    void uiArrowBtn(float x, float y, float s, bool left, bool enabled);

    // Herstellen: abgesetzter Knopf wie SPIELEN/SPEICHERN (grün, sonst grau), Haken und Schrift
    void uiCraftBtn(float x, float y, float w, float h, bool can);

    // ab 1.74 Stern fürs Lieblingsrezept (Pixelbild 9x9): gefüllt gelb = Liebling, sonst grauer Umriss
    void favRect(const BookGeo& b, float& x, float& y, float& sz) const;
    void drawStar(float x, float y, float sz, bool on, bool small = false);
    void drawBook();

    // ab 1.95 Suchfeld rechts neben den Rubriken (über der Detailspalte): Lupe, Suchtext oder Hinweis, X zum Leeren
    void bookSearchRect(const BookGeo& b, float& x, float& y, float& w, float& h) const { x = b.fillX; y = b.tabY; w = b.fillW; h = b.tabH; }
    void drawBookSearch(const BookGeo& b);
    SawGeo sawGeo() const;
    void drawSawTable();
    void sawTap(float x, float y);

    // ab 2.09: langes Drücken auf den grünen Haken stellt so viele her, wie die Zutaten reichen (kurz: die gewählte Menge)
    static constexpr double BOOK_HOLD_S = 0.5;
    bool bookFillPending = false, bookFillDone = false;
    double bookFillT = 0.0;
    void updateBookHold();
    void bookTap(float x, float y, bool fromTouch = false);

    // ----- Touch -----
    static float dist(float ax, float ay, float bx, float by) {
        return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
    }
    Touch* findTouch(int id);
    void touchDown(int id, float x, float y);
    void touchDownAt(int id, float x, float y);
    void touchMove(int id, float x, float y);
    void touchUp(int id);
    void releaseAll();
