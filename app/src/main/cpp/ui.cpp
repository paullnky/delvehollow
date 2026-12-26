// Oberfläche: Menüs, Anzeige im Spiel, Handbuch, Karte, Bedienung mit Finger, Controller und Tastatur.
// Was es gibt, steht in ui.h.
#include "game.h"

// Symbol in Hotbar/Inventar: Blöcke zeigen meist ihre Seite (Gras und Stein die Oberseite), Items ihr eigenes Bild
int iconTile(uint8_t type, uint16_t dmg) {
    if (isItem(type)) return itemTile(type, dmg);  // ab 1.69 Möbel nach Art und Holz
    if (type == TORCH) return TILE_TORCH;
    if (type == PHANTOM_TORCH) return TILE_PHANTOM_TORCH;
    if (type == PHANTOM_CHEST) return TILE_PH_CHEST_FRONT;
    if (type == ANVIL) return TILE_ANVIL_ICON;
    if (type == RESPAWN_CORE) return TILE_RESPAWN_ICON;
    if (type == SAPLING) return TILE_SAPLING;
    if (type == RUBY_SAPLING) return TILE_RUBY_SAPLING;
    if (type == PALM_SAPLING) return TILE_PALM_SAPLING;
    if (type == SPRUCE_SAPLING) return TILE_SPRUCE_SAPLING;
    if (type == AZURE_SAPLING) return TILE_AZURE_SAPLING;
    if (type == GOLD_SAPLING) return TILE_GOLD_SAPLING;
    if (type == RUST_SAPLING) return TILE_RUST_SAPLING;  // ab 1.89
    if (type == FENCE) return TILE_FENCE_ICON;     // ab 1.59
    if (type == FENCE_GATE) return TILE_GATE_ICON;
    if (type == GLASS_PANE) return TILE_PANE_ICON;
    if (isOriented(type)) return tileFor(type, orientedFace(type, 0));  // Werkbank, Recycler: Vorderseite
    bool side = isLog(type) || type == FURNACE || type == SANDSTONE;
    return tileFor(type, side ? 0 : 2);
}

// ---------- Pixelschrift für das Menü: 5x7-Buchstaben (Großbuchstaben, Ziffern, ein paar Zeichen) ----------
struct GlyphDef { char c; const char* bits; };  // 35 Zeichen: 7 Zeilen zu je 5 Pixeln

static const GlyphDef FONT[] = {
    {'A', "01110100011000111111100011000110001"},
    {'B', "11110100011000111110100011000111110"},
    {'C', "01110100011000010000100001000101110"},
    {'D', "11110100011000110001100011000111110"},
    {'E', "11111100001000011110100001000011111"},
    {'F', "11111100001000011110100001000010000"},
    {'G', "01110100011000010111100011000101111"},
    {'H', "10001100011000111111100011000110001"},
    {'I', "01110001000010000100001000010001110"},
    {'J', "00111000100001000010000101001001100"},
    {'K', "10001100101010011000101001001010001"},
    {'L', "10000100001000010000100001000011111"},
    {'M', "10001110111010110101100011000110001"},
    {'N', "10001110011010110011100011000110001"},
    {'O', "01110100011000110001100011000101110"},
    {'P', "11110100011000111110100001000010000"},
    {'Q', "01110100011000110001101011001001101"},
    {'R', "11110100011000111110101001001010001"},
    {'S', "01111100001000001110000010000111110"},
    {'T', "11111001000010000100001000010000100"},
    {'U', "10001100011000110001100011000101110"},
    {'V', "10001100011000110001100010101000100"},
    {'W', "10001100011000110101101011101110001"},
    {'X', "10001100010101000100010101000110001"},
    {'Y', "10001100010101000100001000010000100"},
    {'Z', "11111000010001000100010001000011111"},
    {'0', "01110100011001110101110011000101110"},
    {'1', "00100011000010000100001000010001110"},
    {'2', "01110100010000100010001000100011111"},
    {'3', "11110000010000101110000010000111110"},
    {'4', "00010001100101010010111110001000010"},
    {'5', "11111100001111000001000011000101110"},
    {'6', "00110010001000011110100011000101110"},
    {'7', "11111000010001000100010000100001000"},
    {'8', "01110100011000101110100011000101110"},
    {'9', "01110100011000101111000010001001100"},
    {':', "00000001000000000000000000010000000"},
    {'-', "00000000000000011111000000000000000"},
    {'.', "00000000000000000000000000011000110"},
    {'?', "01110100010000100010001000000000100"},
    {'!', "00100001000010000100001000000000100"},
    {'+', "00000001000010011111001000010000000"},
    {'=', "00000000001111100000111110000000000"},  // ab 1.47
    {',', "00000000000000000000001100010001000"},
    {'/', "00001000010001000100010001000010000"},
    {'<', "00010001000100010000010000010000010"},
    {'%', "11001110100001000100010000101110011"},  // ab 1.96 (Leistungsanzeige)
};

const char* glyphBits(char c) {
    if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    for (const GlyphDef& g : FONT)
        if (g.c == c) return g.bits;
    return nullptr;  // Leerzeichen und Unbekanntes bleiben leer
}

bool Game::padRecent() const {
#if defined(DVH_UWP)
    return true;
#else
    return pad.lastInput > lastTouchT;
#endif
}

bool Game::padCursorMode() const { return mode == Mode::MENU || mode == Mode::GALLERY || mode == Mode::PAUSE || mode == Mode::OPTIONS || mode == Mode::STATS || mode == Mode::ACHIEVE || mode == Mode::SKINS || mode == Mode::CREATE || mode == Mode::WORLDS || mode == Mode::MULTI || mode == Mode::HANDBOOK || (mode == Mode::PLAY && invOpen); }

float Game::padDead(float v, float dz) {  // Totzone, danach wieder auf 0..1 gestreckt
    const float a = std::fabs(v);
    if (a < dz) return 0.f;
    return (v < 0 ? -1.f : 1.f) * (a - dz) / (1.f - dz);
}

void Game::padKey(int code, bool isDown) {
    int b = -1;
    switch (code) {
        case AKEYCODE_BUTTON_A: b = PB_A; break;
        case AKEYCODE_BUTTON_B: b = PB_B; break;
        case AKEYCODE_BUTTON_X: b = PB_X; break;
        case AKEYCODE_BUTTON_Y: b = PB_Y; break;
        case AKEYCODE_BUTTON_L1: b = PB_LB; break;
        case AKEYCODE_BUTTON_R1: b = PB_RB; break;
        case AKEYCODE_BUTTON_L2: b = PB_LT; break;
        case AKEYCODE_BUTTON_R2: b = PB_RT; break;
        case AKEYCODE_BUTTON_START: b = PB_START; break;
        case AKEYCODE_BUTTON_SELECT: b = PB_SELECT; break;
        case AKEYCODE_DPAD_UP: b = PB_UP; break;
        case AKEYCODE_DPAD_DOWN: b = PB_DOWN; break;
        case AKEYCODE_DPAD_LEFT: b = PB_LEFT; break;
        case AKEYCODE_DPAD_RIGHT: b = PB_RIGHT; break;
        default: break;
    }
    if (b < 0) return;
    pad.key[b] = isDown;
    pad.lastInput = now();
}

void Game::padAxes(float lx, float ly, float rx, float ry, float lt, float rt, float hx, float hy) {
    pad.lx = lx; pad.ly = ly; pad.rx = rx; pad.ry = ry; pad.lt = lt; pad.rt = rt; pad.hx = hx; pad.hy = hy;
    if (std::fabs(lx) > 0.3f || std::fabs(ly) > 0.3f || std::fabs(rx) > 0.3f || std::fabs(ry) > 0.3f || lt > 0.3f || rt > 0.3f ||
        hx != 0.f || hy != 0.f)
        pad.lastInput = now();
}

#if !defined(DVH_UWP)
int Game::keyActOf(int code) {
    switch (code) {
        case AKEYCODE_W: return KA_FWD;
        case AKEYCODE_S: return KA_BACK;
        case AKEYCODE_A: return KA_LEFT;
        case AKEYCODE_D: return KA_RIGHT;
        case AKEYCODE_DPAD_LEFT: return KA_LOOK_L;
        case AKEYCODE_DPAD_RIGHT: return KA_LOOK_R;
        case AKEYCODE_DPAD_UP: return KA_LOOK_U;
        case AKEYCODE_DPAD_DOWN: return KA_LOOK_D;
        case AKEYCODE_SPACE: return KA_JUMP;
        case AKEYCODE_SHIFT_LEFT: case AKEYCODE_SHIFT_RIGHT: return KA_SINK;
        case AKEYCODE_Q: return KA_BREAK;
        case AKEYCODE_F: return KA_PLACE;
        default: return -1;
    }
}
// Eine Taste wurde gedrückt (isDown) oder losgelassen; repeat = die gehaltene Taste wiederholt sich. true = verarbeitet.
bool Game::keyEvent(int code, bool isDown, bool repeat) {
    if (mode == Mode::LOADING) return false;
    if (kbOpen) {  // Bildschirmtastatur offen: die Tasten schreiben (dieselben Zeichen wie dort)
        int ch = -1;
#if defined(DVH_MAC)
        code = dvhMacTextKey(code);  // ab 2.27 Mac: Buchstaben nach der Tastaturbelegung (Y und Z einer deutschen Tastatur)
#endif
        if (code >= AKEYCODE_A && code <= AKEYCODE_Z) ch = 'A' + (code - AKEYCODE_A);
        else if (code >= AKEYCODE_0 && code <= AKEYCODE_9) ch = '0' + (code - AKEYCODE_0);
        else if (code >= AKEYCODE_NUMPAD_0 && code <= AKEYCODE_NUMPAD_9) ch = '0' + (code - AKEYCODE_NUMPAD_0);
        else if (code == AKEYCODE_SPACE) ch = ' ';
        else if (code == AKEYCODE_MINUS || code == AKEYCODE_NUMPAD_SUBTRACT) ch = '-';
        else if (code == AKEYCODE_PERIOD || code == AKEYCODE_NUMPAD_DOT) ch = '.';
        else if (code == AKEYCODE_DEL) ch = 8;
        else if (code == AKEYCODE_ENTER || code == AKEYCODE_NUMPAD_ENTER) ch = 0;
        if (ch < 0) return false;
        if (isDown && !(repeat && ch == 0)) kbChar(char(ch));
        return true;
    }
    if (mode == Mode::CREATE && seedPad) {  // Ziffernblock für den Seed
        int d = -1;
        if (code >= AKEYCODE_0 && code <= AKEYCODE_9) d = code - AKEYCODE_0;
        else if (code >= AKEYCODE_NUMPAD_0 && code <= AKEYCODE_NUMPAD_9) d = code - AKEYCODE_NUMPAD_0;
        if (d >= 0) { if (isDown) seedDigit(char('0' + d)); return true; }
        if (code == AKEYCODE_DEL) { if (isDown && !seedText.empty()) seedText.pop_back(); return true; }
        if (code == AKEYCODE_ENTER || code == AKEYCODE_NUMPAD_ENTER) { if (isDown && !repeat) closeSeedPad(); return true; }
        return false;
    }
    if (mode != Mode::PLAY) return false;  // Menüs: Maus bzw. Finger
    const int act = keyActOf(code);
    if (dead) {  // Todesbildschirm: Leertaste oder Eingabe belebt wieder
        if (code != AKEYCODE_SPACE && code != AKEYCODE_ENTER) return act >= 0;
        if (isDown && !repeat) { sfx.playFx(FX_CLICK, 0.6f); respawn(); }
        return true;
    }
    if (invOpen) {  // Inventar, Karte: E geht einen Schritt zurück (wie die Zurück-Taste), M öffnet und schließt die Karte
        if (code == AKEYCODE_E) { if (isDown && !repeat) onBack(); return true; }
        if (code == AKEYCODE_M) {
            if (isDown && !repeat) { sfx.playFx(FX_CLICK, 0.5f); if (mapOpen) mapOpen = false; else openMap(); }
            return true;
        }
        if (act >= 0) { keys.down[act] = false; return true; }
        return false;
    }
    if (act >= 0) {
        if (isDown && !repeat) {
            if (act == KA_BREAK) keys.attack = false;
            if (act == KA_PLACE) { doPlace(false); keys.nextPlace = now() + 0.35; }
            if (act == KA_JUMP && seated) standUp();
            if (act >= KA_LOOK_L && act <= KA_LOOK_D && !keys.down[KA_LOOK_L] && !keys.down[KA_LOOK_R] && !keys.down[KA_LOOK_U] && !keys.down[KA_LOOK_D])
                keys.lookT0 = now();
        }
        keys.down[act] = isDown;
        return true;
    }
    const bool slotKey = code >= AKEYCODE_1 && code <= AKEYCODE_9;
    const bool known = slotKey || code == AKEYCODE_E || code == AKEYCODE_M || code == AKEYCODE_O || code == AKEYCODE_V || code == AKEYCODE_T ||
                       code == AKEYCODE_R || code == AKEYCODE_X || code == AKEYCODE_COMMA || code == AKEYCODE_PERIOD ||
                       code == AKEYCODE_PAGE_UP || code == AKEYCODE_PAGE_DOWN;
    if (!known) return false;
    if (!isDown || repeat) return true;
    if (slotKey) { if (code - AKEYCODE_1 < SLOTS) selected = code - AKEYCODE_1; return true; }
    switch (code) {
        case AKEYCODE_E: sfx.playFx(FX_CLICK, 0.5f); openInventory(); break;
        case AKEYCODE_M: sfx.playFx(FX_CLICK, 0.5f); openInventory(); openMap(); break;
        case AKEYCODE_O: sfx.playFx(FX_CLICK, 0.5f); releaseAll(); optFromGame = true; openOptions(); pad.fsel = -1; break;  // (das Spiel hält solange an)
        case AKEYCODE_V: camMode = (camMode + 1) % 3; sfx.playFx(FX_CLICK, 0.5f); break;
        case AKEYCODE_T:  // tanzen (jedes Mal der nächste Tanz) bzw. aufhören
            if (danceId >= 0) stopDance();
            else { startDance(dancePadNext); dancePadNext = (dancePadNext + 1) % dance::COUNT; }
            break;
        case AKEYCODE_R: if (showEatBtn()) startEat(); else if (showWaterBtn()) startWatering(); break;
        case AKEYCODE_X: if (seated || riding >= 0) { sfx.playFx(FX_CLICK, 0.5f); if (seated) standUp(); else dismountBalloon(); } break;
        case AKEYCODE_COMMA: case AKEYCODE_PAGE_UP: selected = (selected + SLOTS - 1) % SLOTS; break;
        default: selected = (selected + 1) % SLOTS; break;  // Punkt, Bild ab
    }
    return true;
}
// Gehaltene Tasten im Spiel (im update, nach Touch und Controller)
void Game::keyPlay(float dt, bool& breakHeld) {
    if (invOpen || dead || kbOpen) return;
    const float mx = (keys.down[KA_RIGHT] ? 1.f : 0.f) - (keys.down[KA_LEFT] ? 1.f : 0.f);
    const float my = (keys.down[KA_BACK] ? 1.f : 0.f) - (keys.down[KA_FWD] ? 1.f : 0.f);
    if (mx != 0.f || my != 0.f) {
        const float len = std::sqrt(mx * mx + my * my);
        moveX = mx / len; moveY = my / len;
    }
    const float lx = (keys.down[KA_LOOK_R] ? 1.f : 0.f) - (keys.down[KA_LOOK_L] ? 1.f : 0.f);
    const float ly = (keys.down[KA_LOOK_D] ? 1.f : 0.f) - (keys.down[KA_LOOK_U] ? 1.f : 0.f);
    if (lx != 0.f || ly != 0.f) {  // kurz angetippt dreht langsam (genau zielen), gehalten schneller
        const float k = 0.7f + 1.7f * std::min(1.f, float(now() - keys.lookT0) / 0.5f);
        yaw += lx * k * dt * lookMul();
        pitch -= ly * k * 0.75f * dt * lookMul() * (invertLook ? -1.f : 1.f);
        pitch = std::max(-1.5f, std::min(1.5f, pitch));
    }
#if defined(DVH_MAC)
    {   // ab 2.27 Mac: die gefangene Maus sieht sich um (siehe macFrame)
        float mdx = 0.f, mdy = 0.f;
        if (dvhMacMouseLook(&mdx, &mdy) && (mdx != 0.f || mdy != 0.f)) {
            yaw += mdx * MAC_MOUSE_RAD * lookMul();
            pitch -= mdy * MAC_MOUSE_RAD * lookMul() * (invertLook ? -1.f : 1.f);
            pitch = std::max(-1.5f, std::min(1.5f, pitch));
        }
    }
#endif
    if (riding >= 0 || (noclip && !seated)) { if (keys.down[KA_JUMP]) balVert = 1.f; else if (keys.down[KA_SINK]) balVert = -1.f; }
    else if (!seated && keys.down[KA_JUMP]) jumpHeld = true;
    if (keys.down[KA_BREAK]) {  // wie RT am Controller: ein Tier im Visier angreifen, sonst abbauen
        if (tryAttack()) keys.attack = true;
        else if (!keys.attack) breakHeld = true;
    } else keys.attack = false;
    if (keys.down[KA_PLACE] && now() >= keys.nextPlace && !holdingRod()) { doPlace(false); keys.nextPlace = now() + 0.25; }
}
#else
#endif

// Einmal pro Bild: Tasten und Achsen zusammenführen, Menüs/Inventar per Zeiger bedienen
void Game::padFrame(float dt) {
    std::copy(pad.down, pad.down + PB_COUNT, pad.prev);
    pad.fresh = true;
    for (int i = 0; i < PB_COUNT; ++i) pad.down[i] = pad.key[i];
    pad.down[PB_LT] = pad.down[PB_LT] || pad.lt > 0.5f;
    pad.down[PB_RT] = pad.down[PB_RT] || pad.rt > 0.5f;
    pad.down[PB_LEFT] = pad.down[PB_LEFT] || pad.hx < -0.5f;
    pad.down[PB_RIGHT] = pad.down[PB_RIGHT] || pad.hx > 0.5f;
    pad.down[PB_UP] = pad.down[PB_UP] || pad.hy < -0.5f;
    pad.down[PB_DOWN] = pad.down[PB_DOWN] || pad.hy > 0.5f;
    if (mode == Mode::LOADING) return;
    if (mode == Mode::PLAY && dead) {  // Todesbildschirm: A belebt wieder
        if (padPressed(PB_A)) { sfx.playFx(FX_CLICK, 0.6f); respawn(); }
        return;
    }
    if (!padCursorMode()) {
        if (pad.aTouch) { touchUp(PAD_TOUCH_ID); pad.aTouch = false; }
        pad.sel = -1;
        return;
    }
    if (mode == Mode::PLAY && invOpen && mapOpen) { padInventory(); return; }  // ab 1.56 Karte
    if (mode == Mode::PLAY && invOpen && padPressed(PB_SELECT)) { openMap(); return; }  // Select: Karte
    if (padSlotNav()) {  // Inventar, Werkbank, Ofen, Truhe: Feld für Feld statt Zeiger
        if (pad.aTouch) { touchUp(PAD_TOUCH_ID); pad.aTouch = false; }
        padInventory();
        return;
    }
    // ab 1.38 kein Zeiger mehr: Menü, Optionen, Welt-Einstellungen und Rezeptbuch springen wie das Inventar von Knopf zu Knopf
    (void)dt;
    if (pad.aTouch) { touchUp(PAD_TOUCH_ID); pad.aTouch = false; }
    padFocus();
}

// Richtung von Steuerkreuz (sofort) oder linkem Stick (mit Wiederholung 0,28 s, dann 0,12 s): 0 rechts, 1 links, 2 unten, 3 oben
// ab 2.18 wiederholt auch ein gehaltenes Steuerkreuz (z. B. um einen Regler weit zu verschieben)
int Game::padNavDir() {
    int dir = -1;
    if (padPressed(PB_RIGHT)) dir = 0; else if (padPressed(PB_LEFT)) dir = 1;
    else if (padPressed(PB_DOWN)) dir = 2; else if (padPressed(PB_UP)) dir = 3;
    int hdir = -1;
    if (pad.down[PB_RIGHT]) hdir = 0; else if (pad.down[PB_LEFT]) hdir = 1;
    else if (pad.down[PB_DOWN]) hdir = 2; else if (pad.down[PB_UP]) hdir = 3;
    const float lx = padDead(pad.lx, 0.45f), ly = padDead(pad.ly, 0.45f);
    int sdir = -1;
    if (std::fabs(lx) > std::fabs(ly)) { if (lx > 0) sdir = 0; else if (lx < 0) sdir = 1; }
    else { if (ly > 0) sdir = 2; else if (ly < 0) sdir = 3; }
    const int held = hdir >= 0 ? hdir : sdir;
    if (dir >= 0) { pad.navDir = dir; pad.nextNav = now() + 0.28; return dir; }
    if (held >= 0) {
        if (held != pad.navDir) { dir = held; pad.nextNav = now() + 0.28; }
        else if (now() >= pad.nextNav) { dir = held; pad.nextNav = now() + 0.12; }
    }
    pad.navDir = held;
    return dir;
}

void Game::padTargets(std::vector<PadT>& T) {
    T.clear();
    auto add = [&](float x, float y, float w, float h) { T.push_back({x, y, w, h, x + w * 0.5f, y + h * 0.5f}); };
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    if (mode == Mode::MENU) {  // ab 1.68 Hauptmenü
        for (int i = 0; i < MAIN_BTNS; ++i) { float bx, by, bw, bh; mainBtnRect(i, bx, by, bw, bh); add(bx, by, bw, bh); }
    } else if (mode == Mode::PAUSE) {  // ab 2.34 Weltmenü
        for (int i = 0; i < PAUSE_BTNS; ++i) { float bx, by, bw, bh; pauseBtnRect(i, bx, by, bw, bh); add(bx, by, bw, bh); }
    } else if (mode == Mode::MULTI) {  // ab 2.03
        if (kbOpen) { for (const Key& k : keyboardKeys()) add(k.x, k.y, k.w, k.h); add(ax, ay, as, as); return; }  // (ab 2.21 auch der Pfeil zurück)
        add(ax, ay, as, as);
        const MpGeo g = mpGeo();
        if (mpMenuPick) { const MenuGeo m = mpPickGeo(); for (int i = 0; i < NUM_WORLDS; ++i) { float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh); add(sx, sy, sw, sh); } }
        else {
            add(g.x, g.b1Y, g.w, g.bh); add(g.x, g.b2Y, g.w, g.bh); add(g.x, g.b3Y, g.w, g.bh);
            for (int i = 0; i < int(mpFound.size()) && i < g.rows; ++i) add(g.x, g.listY + float(i) * (g.rowH + H * 0.012f), g.w, g.rowH);
        }
    } else if (mode == Mode::WORLDS) {
        if (kbOpen && kbFor == 5) { for (const Key& k : keyboardKeys()) add(k.x, k.y, k.w, k.h); return; }  // ab 2.09 umbenennen
        add(ax, ay, as, as);
        if (kWorldFiles) { float ix, iy, iw, ih; importBtnRect(ix, iy, iw, ih); add(ix, iy, iw, ih); }  // ab 2.06 (ab 2.18 nicht auf der Xbox)
        const MenuGeo m = menuGeo();
        for (int i = 0; i < NUM_WORLDS; ++i) {
            float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh);
            // Welt-Karte (angetippt wird nicht auf Kreuz/Zahnrad). ab 2.18 nur noch die Karte: X öffnet die Einstellungen
            // (Zahnrad, dort auch der Name), Y kopiert; bis 2.17 waren Zahnrad, Kopieren und Name eigene Ziele in der Karte
            // (nach oben landete man auf dem Namen statt auf den Knöpfen darüber)
            T.push_back({sx, sy, sw, sh, sx + sw * 0.35f, sy + sh * 0.5f, i});
        }
    } else if (mode == Mode::STATS) {
        add(ax, ay, as, as);
    } else if (mode == Mode::GALLERY) {  // ab 2.36
        add(ax, ay, as, as);
        const GalGeo g = galGeo();
        if (galView >= 0 || galPages() > 1) { add(g.prevX, g.navY, g.navS, g.navS); add(g.nextX, g.navY, g.navS, g.navS); }
        if (galView >= 0) { add(g.bx[0], g.by, g.bh, g.bh); add(g.bx[1], g.by, g.bh, g.bh); add(g.bx[2], g.by, H * 0.42f, g.bh); }
        else for (int k = 0; k < GAL_PAGE && galPage * GAL_PAGE + k < int(shots.size()); ++k) { float cx, cy; galCell(g, k, cx, cy); add(cx, cy, g.cw, g.ch); }
    } else if (mode == Mode::ACHIEVE) {  // ab 2.33
        add(ax, ay, as, as);
        const AchGeo g = achGeo();
        for (int c = 0; c < ach::CATS; ++c) add(g.tabX[c], g.tabY, g.tabW, g.tabH);
        if (achPages(achCat) > 1) { add(g.prevX, g.navY, g.navS, g.navS); add(g.nextX, g.navY, g.navS, g.navS); }
    } else if (mode == Mode::SKINS) {  // ab 1.74
        add(ax, ay, as, as);
        skinPadTargets([&](float x, float y, float w, float h) { add(x, y, w, h); });
    } else if (mode == Mode::HANDBOOK) {
        add(ax, ay, as, as);
        const HbGeo g = hbGeo();
        for (int c = 0; c < HB_CATS; ++c) add(g.tabX[c], g.tabY, g.tabW, g.tabH);
        const int n = int(hbList(hbCat).size());
        for (int k = 0; k < HB_ROWS && hbPage * HB_ROWS + k < n; ++k) add(g.lx, g.ly + float(k) * g.rowH, g.lw, g.rowH);
        add(g.prevX, g.navY, g.navS, g.navS);
        add(g.nextX, g.navY, g.navS, g.navS);
        const float ny = g.py + g.ph - g.navS - H * 0.015f;
        add(g.tPrevX, ny, g.navS, g.navS);
        add(g.tNextX, ny, g.navS, g.navS);
    } else if (mode == Mode::OPTIONS) {
        if (kbOpen && kbFor == 3) { for (const Key& k : keyboardKeys()) add(k.x, k.y, k.w, k.h); return; }  // ab 2.03
        add(ax, ay, as, as);
        const OptGeo g = optGeo();
        for (int t = 0; t < OPT_TABS; ++t) add(g.tabX[t], g.tabY, g.tabW, g.tabH);
        const float lpS = optLabelPx(g);
        for (int i = 0; i < OPT_SLIDERS; ++i) {  // ab 2.18 ein Ziel je Regler (Beschriftung bis [+]); links/rechts verstellt
            if (!g.sVis[i]) continue;
            float tx, tw, ty;
            optTrack(g, i, tx, tw, ty);
            const float top = optLabelY(g, i, lpS);
            T.push_back({g.x0, top, g.w, ty + g.btn - top, W * 0.5f, ty + g.btn * 0.5f, i});
        }
        for (int i = 0; i < OPT_TOGGLES; ++i) if (g.tVis[i]) add(g.togX[i], g.togYs[i], g.togW, g.togH);
        if (g.quitW > 0.f) add(g.quitX, g.quitY, g.quitW, g.quitH);  // ab 2.32 SPIEL VERLASSEN
    } else if (mode == Mode::CREATE) {
        if (delAsk) {  // ab 2.11 Rückfrage
            const DelAskGeo d = delAskGeo();
            add(d.noX, d.btnY, d.btnW, d.btnH); add(d.yesX, d.btnY, d.btnW, d.btnH);
        } else if (seedPad) {  // Ziffernblock
            const SeedPadGeo s = seedPadGeo();
            for (int k = 0; k < 12; ++k) { float x, y; seedKeyRect(s, k, x, y); add(x, y, s.keyW, s.keyH); }
            add(s.okX, s.okY, s.okW, s.okH);
        } else if (kbOpen) {  // ab 1.68 Tastatur für den Namen
            for (const Key& k : keyboardKeys()) add(k.x, k.y, k.w, k.h);
        } else {
            add(ax, ay, as, as);
            const CreateGeo g = createGeo();
            add(g.x, g.nameY, g.w, g.h);
            for (int c = 0; c < 2; ++c)
                for (int r = 0; r < CREATE_ROWS; ++r) add(g.colX[c], g.rowY[r], g.colW, g.h);  // ab 1.72 zwei Zellen in Zeile 5
            add(g.createX, g.btnY, g.btnW, H * 0.085f);
            if (createExisting) { if (g.exportX >= 0.f) add(g.exportX, g.btnY, g.btnW, H * 0.085f); add(g.deleteX, g.btnY, g.btnW, H * 0.085f); }  // ab 2.06 / 2.11
        }
    } else if (mode == Mode::PLAY && invOpen && screenMode == 4) {
        const BookGeo b = bookGeo();
        const std::vector<int> bl = bookList();
        const int cnt = std::min(BOOK_PER, int(bl.size()) - bookPage * BOOK_PER);
        for (int i = 0; i < cnt; ++i)
            if (bl[size_t(bookPage * BOOK_PER + i)] >= 0) add(b.x0 + (i % BOOK_COLS) * b.step, b.top + (i / BOOK_COLS) * b.step, b.s, b.s);
        add(b.backX, b.navY, b.ns, b.ns);
        add(b.prevX, b.navY, b.ns, b.ns);
        add(b.nextX, b.navY, b.ns, b.ns);
        add(b.filtX, b.navY, b.ns, b.ns);
        for (int t = 0; t < BOOK_CATS; ++t) add(b.tabX[t], b.tabY, b.tabW, b.tabH);  // ab 1.73 Rubriken
        if (bookSel >= 0) add(b.fillX, b.navY, b.fillW, b.ns);
    } else if (mode == Mode::PLAY && invOpen && screenMode == 9) {  // ab 1.69 Sägetisch
        const SawGeo b = sawGeo();
        for (int r = 0; r < FURN_KINDS; ++r)
            for (int w = 0; w < WOOD_TYPES; ++w) add(b.x0 + w * b.step, b.top + r * b.step, b.s, b.s);
        add(b.detX, b.btnY, b.detW, b.btnH);
        add(b.closeX, b.top, b.closeS, b.closeS);
    }
}

void Game::padFocus() {
    const int ctx = int(mode) * 16 + (invOpen ? screenMode : 15);
    if (ctx != pad.fctx) { pad.fctx = ctx; pad.fsel = -1; }
    if (mode == Mode::PLAY && invOpen && screenMode == 4) {  // Rezeptbuch: LB/RB blättern, Y schließt das Inventar
        if (padPressed(PB_LB)) { bookPage = std::max(0, bookPage - 1); sfx.playFx(FX_CLICK, 0.4f); }
        if (padPressed(PB_RB)) { bookPage = std::min(bookPages() - 1, bookPage + 1); sfx.playFx(FX_CLICK, 0.4f); }
        if (padPressed(PB_Y)) { closeInventory(); return; }
    }
    if (mode == Mode::PAUSE && padPressed(PB_START)) { sfx.playFx(FX_CLICK, 0.5f); mode = Mode::PLAY; return; }  // ab 2.34
    if (mode == Mode::OPTIONS && optFromGame && !kbOpen && padPressed(PB_START)) { leaveOptions(); return; }  // ab 2.18 Menü-Taste: zurück ins Spiel
    // ab 2.32 LB/RB wechseln die Reiter (Optionen, Handbuch); die Auswahl steht dann auf dem neuen Reiter
    if (mode == Mode::OPTIONS && !kbOpen && (padPressed(PB_LB) || padPressed(PB_RB))) {
        optTab = (optTab + (padPressed(PB_RB) ? 1 : OPT_TABS - 1)) % OPT_TABS;
        optDrag = -1; pad.fsel = 1 + optTab;  // Ziele: Pfeil, dann die Reiter
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (mode == Mode::ACHIEVE && (padPressed(PB_LB) || padPressed(PB_RB))) {  // ab 2.33 LB/RB: Rubrik
        achSetCat(achCat + (padPressed(PB_RB) ? 1 : -1));
        pad.fsel = 1 + achCat;
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (mode == Mode::GALLERY) galPad();  // ab 2.36
    if (mode == Mode::HANDBOOK && (padPressed(PB_LB) || padPressed(PB_RB))) {
        hbCat = (hbCat + (padPressed(PB_RB) ? 1 : HB_CATS - 1)) % HB_CATS;
        hbPage = 0; hbSel = 0; hbTextPage = 0; pad.fsel = -1;
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    padTargets(padT);
    const int n = int(padT.size());
    if (n == 0) { if (padPressed(PB_B)) onBack(); return; }
    if (pad.fsel < 0 || pad.fsel >= n) pad.fsel = 0;
    const int dir = padNavDir();
    const int tag = padT[pad.fsel].tag;
    if (mode == Mode::OPTIONS && tag >= 0 && (dir == 0 || dir == 1)) {  // ab 2.18 Regler: links/rechts verstellt (gehalten wiederholt)
        optStep(tag, dir == 0 ? 1 : -1);
        return;
    }
    if (mode == Mode::WORLDS && tag >= 0 && tag < NUM_WORLDS && slotInfo[tag].exists) {  // ab 2.18 X Einstellungen, Y kopieren
        const MenuGeo m = menuGeo();
        float bx = 0.f, by = 0.f;
        if (padPressed(PB_X)) gearRect(m, tag, bx, by);
        else if (padPressed(PB_Y)) copyRect(m, tag, bx, by);
        if (bx > 0.f || by > 0.f) { worldsTap(bx + m.ds * 0.5f, by + m.ds * 0.5f); return; }
    }
    if (dir >= 0) {
        const int bi = padStep(pad.fsel, n, dir, [&](int i, float& x, float& y, float& w, float& h) {
            x = padT[i].x; y = padT[i].y; w = padT[i].w; h = padT[i].h; return true; });
        if (bi >= 0) { pad.fsel = bi; sfx.playFx(FX_CLICK, 0.25f); }
    }
    if (padPressed(PB_A)) {
        const PadT t = padT[pad.fsel];
        if (mode == Mode::MENU) menuTap(t.tx, t.ty);
        else if (mode == Mode::PAUSE) pauseTap(t.tx, t.ty);  // ab 2.34
        else if (mode == Mode::WORLDS) worldsTap(t.tx, t.ty);
        else if (mode == Mode::MULTI) multiTap(t.tx, t.ty);
        else if (mode == Mode::HANDBOOK) handbookTap(t.tx, t.ty);
        else if (mode == Mode::OPTIONS) { if (t.tag < 0) optionsTap(t.tx, t.ty); }  // ab 2.18 A auf einem Regler: nichts
        else if (mode == Mode::STATS) statsTap(t.tx, t.ty);
        else if (mode == Mode::ACHIEVE) achTap(t.tx, t.ty);  // ab 2.33
        else if (mode == Mode::GALLERY) { galTap(t.tx, t.ty); galDrag = false; }  // ab 2.36
        else if (mode == Mode::SKINS) { skinTouch(t.tx, t.ty, true); skinStroke = false; }  // ab 1.74
        else if (mode == Mode::CREATE) createTap(t.tx, t.ty);
        else if (mode == Mode::PLAY && invOpen && screenMode == 4) bookTap(t.tx, t.ty);
        else if (mode == Mode::PLAY && invOpen && screenMode == 9) sawTap(t.tx, t.ty);  // ab 1.69
        optDrag = -1;
        return;
    }
    if (padPressed(PB_B)) onBack();  // zurück: Buch -> Inventar; Optionen/Welt-Einstellungen -> Menü
}

// ab 2.18 Hervorhebung des gewählten Knopfs (bis 2.17 ein dicker gelber Rahmen): der Knopf wird heller, dazu ein schmaler
// weißer Rand mit weichem, langsam pulsierendem Schein nach außen
void Game::outlineRect(float x, float y, float w, float h, float t, float r, float g, float b, float a) {
    rect(x, y, w, t, r, g, b, a);
    rect(x, y + h - t, w, t, r, g, b, a);
    rect(x, y + t, t, h - 2.f * t, r, g, b, a);
    rect(x + w - t, y + t, t, h - 2.f * t, r, g, b, a);
}

// ab 2.32 deutlich kräftiger (in 2.18 bis 2.31 auf dem Fernseher kaum zu sehen): Der Knopf wird klar heller, ein breiter weißer
// Rand mit dunkler Kante außen hebt ihn von hellen wie dunklen Knöpfen ab, und vier Eckwinkel pulsieren leicht nach außen.
void Game::drawFocusGlow(float x, float y, float w, float h) {
    const float p = 0.5f + 0.5f * std::sin(float(std::fmod(now(), 1000.0)) * 4.5f);
    rect(x, y, w, h, 1.f, 1.f, 1.f, 0.22f + 0.10f * p);
    const float b = std::max(3.f, std::floor(H * 0.0042f));
    for (int r = 3; r >= 1; --r) {  // weicher Schein
        const float o = b * (1.2f + 1.4f * float(r));
        outlineRect(x - o, y - o, w + 2.f * o, h + 2.f * o, b * 1.4f, 1.f, 0.97f, 0.90f, (0.26f - 0.06f * float(r)) * (0.7f + 0.3f * p));
    }
    outlineRect(x - 2.f * b, y - 2.f * b, w + 4.f * b, h + 4.f * b, b, 0.f, 0.f, 0.f, 0.55f);  // dunkle Kante außen
    outlineRect(x - b, y - b, w + 2.f * b, h + 2.f * b, b, 1.f, 1.f, 1.f, 1.f);               // weißer Rand
    // Eckwinkel
    const float o = b * (3.f + 1.5f * p), L = std::max(3.f * b, std::min(w, h) * 0.32f), t = b * 1.4f;
    const float x0 = x - o, y0 = y - o, x1 = x + w + o, y1 = y + h + o;
    auto corner = [&](float cx, float cy, float sx, float sy) {
        rect(sx > 0 ? cx : cx - L, sy > 0 ? cy : cy - t, L, t, 1.f, 1.f, 1.f, 1.f);
        rect(sx > 0 ? cx : cx - t, sy > 0 ? cy : cy - L, t, L, 1.f, 1.f, 1.f, 1.f);
    };
    corner(x0, y0, 1.f, 1.f); corner(x1, y0, -1.f, 1.f); corner(x0, y1, 1.f, -1.f); corner(x1, y1, -1.f, -1.f);
}

void Game::drawPadFocus() {
    if (!padRecent() || !padCursorMode() || padSlotNav()) return;
    if (pad.fsel < 0 || pad.fsel >= int(padT.size())) return;
    const PadT& t = padT[pad.fsel];
    drawFocusGlow(t.x, t.y, t.w, t.h);
    if (mode == Mode::OPTIONS && t.tag >= 0) {  // Regler: kleine Pfeile zeigen, dass links/rechts verstellt
        const float s = H * 0.022f, cy = t.y + t.h * 0.5f, th = std::max(2.f, H * 0.004f);
        const float lx = t.x - s * 1.6f, rx = t.x + t.w + s * 1.6f;
        line(lx + s * 0.5f, cy - s * 0.6f, lx - s * 0.3f, cy, th, 1.f, 1.f, 1.f, 0.9f);
        line(lx - s * 0.3f, cy, lx + s * 0.5f, cy + s * 0.6f, th, 1.f, 1.f, 1.f, 0.9f);
        line(rx - s * 0.5f, cy - s * 0.6f, rx + s * 0.3f, cy, th, 1.f, 1.f, 1.f, 0.9f);
        line(rx + s * 0.3f, cy, rx - s * 0.5f, cy + s * 0.6f, th, 1.f, 1.f, 1.f, 0.9f);
    }
    if (mode == Mode::WORLDS && !kbOpen && t.tag >= 0 && t.tag < NUM_WORLDS) {  // Tastenhinweis unter den Welten
        const float px = std::max(2.f, std::floor(H * 0.0050f));
        drawTextShadowC(slotInfo[t.tag].exists ? "A SPIELEN   X EINSTELLUNGEN   Y KOPIEREN" : "A NEUE WELT", W * 0.5f, H * 0.935f, px, 0.79f, 0.75f, 0.88f);
    }
}

// Spielsteuerung per Controller (im update, nach den Touch-Eingaben)
void Game::padPlay(float dt, bool& breakHeld) {
    // ab 2.18: update() rechnet bei niedriger Bildrate in mehreren Teilschritten; ein Tastendruck zählt nur im ersten (bis 2.17
    // sprang die Schnellleiste bei unter 60 FPS mit LB/RB oder dem Steuerkreuz zwei Plätze weiter)
    const bool fresh = pad.fresh;
    pad.fresh = false;
    auto pp = [&](int btn) { return fresh && padPressed(btn); };
    if (!padRecent() || invOpen || dead) return;
    const float lx = padDead(pad.lx), ly = padDead(pad.ly);
    bool fingerMoves = false;  // der Touch-Joystick hat Vorrang
    for (auto& tc : touches) if (tc.active && tc.role == Touch::MOVE) fingerMoves = true;
    if (!fingerMoves && (lx != 0.f || ly != 0.f)) {
        float len = std::sqrt(lx * lx + ly * ly);
        moveX = len > 1.f ? lx / len : lx;
        moveY = len > 1.f ? ly / len : ly;
    }
    const float rx = padDead(pad.rx, 0.12f), ry = padDead(pad.ry, 0.12f);
    yaw += (rx * std::fabs(rx) * 3.2f * dt + rx * 0.6f * dt) * lookMul();  // feinfühlig in der Mitte, schnell am Rand
    pitch -= (ry * std::fabs(ry) * 2.4f * dt + ry * 0.5f * dt) * lookMul() * (invertLook ? -1.f : 1.f);
    pitch = std::max(-1.5f, std::min(1.5f, pitch));
    if (riding >= 0 || (noclip && !seated)) { if (pad.down[PB_A]) balVert = 1.f; else if (pad.down[PB_X]) balVert = -1.f; }  // ab 1.61 Ballon: A steigen, X sinken (ab 1.70 auch Noclip)
    else if (seated) { if (pp(PB_A)) standUp(); }  // ab 1.69: A steht auf
    else if (pad.down[PB_A]) jumpHeld = true;
    // ab 2.18: B steht auf bzw. steigt aus (Ballon, Floß), X isst, verbindet oder gießt (wie die Knöpfe auf dem Bildschirm)
    if (pp(PB_B) && (seated || riding >= 0)) { sfx.playFx(FX_CLICK, 0.5f); if (seated) standUp(); else dismountBalloon(); }
    if (pp(PB_X)) { if (showEatBtn()) startEat(); else if (showWaterBtn()) startWatering(); }
    // ab 1.38: RT greift Tiere im Visier an (gehalten alle 0,5 s), sonst baut RT ab; LT setzt nur noch
    if (pp(PB_RT)) pad.rtAttack = false;
    if (pad.down[PB_RT]) {
        if (tryAttack()) pad.rtAttack = true;
        else if (!pad.rtAttack) breakHeld = true;
    } else pad.rtAttack = false;
    if (pp(PB_LT) || (pad.down[PB_LT] && now() >= pad.nextPlace && !holdingRod())) {  // setzen; gehalten wiederholt es sich (Angel nur einzeln)
        doPlace(false);
        pad.nextPlace = now() + (pp(PB_LT) ? 0.35 : 0.25);
    }
    if (pp(PB_LB) || pp(PB_LEFT)) selected = (selected + SLOTS - 1) % SLOTS;
    if (pp(PB_RB) || pp(PB_RIGHT)) selected = (selected + 1) % SLOTS;
    if (pp(PB_Y)) { sfx.playFx(FX_CLICK, 0.5f); openInventory(); pad.cx = W * 0.5f; pad.cy = H * 0.5f; }
    // ab 2.18: die Menü-Taste öffnet die Einstellungen (das Spiel hält solange an), nicht mehr das Hauptmenü; dorthin geht es
    // über MENU im Inventar. Steuerkreuz oben wechselt die Perspektive, die Ansicht-Taste öffnet gleich die Karte.
    if (pp(PB_START)) { sfx.playFx(FX_CLICK, 0.5f); openPause(); return; }  // ab 2.34 das Weltmenü (dort OPTIONEN)
    if (pp(PB_UP)) { camMode = (camMode + 1) % 3; sfx.playFx(FX_CLICK, 0.5f); }
    if (pp(PB_DOWN)) {  // ab 2.23 Steuerkreuz unten: tanzen (jedes Mal der nächste Tanz) bzw. aufhören
        if (danceId >= 0) stopDance();
        else { startDance(dancePadNext); dancePadNext = (dancePadNext + 1) % dance::COUNT; }
    }
    if (pp(PB_SELECT)) { sfx.playFx(FX_CLICK, 0.5f); openInventory(); openMap(); }
}

#if defined(DVH_MAC)
void Game::macFrame() {  // einmal je Bild
    dvhMacPlayState(mode == Mode::PLAY && !invOpen && !dead && !kbOpen);
    switch (dvhMacTakeMouseNote()) {
        case 1: mpNote(lang::tr("MAUS GEFANGEN - ESC GIBT SIE FREI"), 3.0); break;
        case 2: mpNote(lang::tr("MAUS FREI - TAB FAENGT SIE WIEDER"), 3.0); break;
        default: break;
    }
}
#else
#endif

// ab 2.18 Ziele neben den Plätzen im Inventar (Bildschirmmaße): 0 MENU, 1 KARTE, 2 Einstellungen, 3 Handbuch, 4 Perspektive,
// 5 Inventar-Knopf (schließt)
bool Game::invExtraRect(int k, float& x, float& y, float& w, float& h) const {
    if (k == 0) { menuBtnRect(x, y, w, h); return true; }
    if (k == 1) { mapBtnRect(x, y, w, h); return true; }
    if (k < 0 || k >= INV_EXTRA) return false;
    const float cx = k == 2 ? optBtnX() : k == 3 ? hbBtnX() : k == 4 ? camBtnX() : k == 6 ? danceBtnX() : bagX(), r = bagR() * 1.1f;
    x = cx - r; y = bagY() - r; w = h = 2.f * r;
    return true;
}

void Game::padInventory() {
    if (danceMenu) {  // ab 2.23 Auswahl der Tänze: Steuerkreuz oder Stick wählt, A tanzt, B schließt
        const int dir = padNavDir();
        if (dir == 0 || dir == 1) danceSel ^= 1;
        else if (dir == 2) danceSel = (danceSel + 2) % dance::COUNT;
        else if (dir == 3) danceSel = (danceSel + dance::COUNT - 2) % dance::COUNT;
        if (padPressed(PB_A)) startDance(danceSel);
        else if (padPressed(PB_B)) { danceMenu = false; sfx.playFx(FX_CLICK, 0.4f); }
        return;
    }
    if (mapOpen) {  // ab 1.56 Karte: Stick verschiebt, LB/RB zoomen, X zum Spieler, B zurück
        const float lx = padDead(pad.lx), ly = padDead(pad.ly), z = mapScreenZoom();
        mapCX += lx * H * 0.02f / z; mapCZ += ly * H * 0.02f / z;
        if (padPressed(PB_LB)) mapZoomBy(1.f / 1.5f);
        if (padPressed(PB_RB)) mapZoomBy(1.5f);
        if (padPressed(PB_X)) { mapCX = pos.x; mapCZ = pos.z; }
        if (padPressed(PB_Y) && mpActive()) { mapShowPlayers = !mapShowPlayers; saveOptions(); sfx.playFx(FX_CLICK, 0.5f); }  // ab 2.04
        if (padPressed(PB_B)) { mapOpen = false; sfx.playFx(FX_CLICK, 0.5f); }
        return;
    }
    layoutScreen(uiSlots, nullptr);
    const int n = int(uiSlots.size());
    if (n == 0) return;
    // ab 1.39: hinter den Plätzen gibt es ein weiteres Ziel, den MENU-Knopf oben links (Index n); ab 2.18 dazu KARTE und die
    // runden Knöpfe oben rechts (Einstellungen, Handbuch, Perspektive, Inventar schließen): Index n bis n + INV_EXTRA - 1
    const bool onExtra = pad.sel >= n && pad.sel < n + INV_EXTRA;
    if (!onExtra && (pad.sel < 0 || pad.sel >= n || !padSelectable(uiSlots[pad.sel]))) {  // Start: gewählter Hotbar-Platz
        pad.sel = 0;
        for (int i = 0; i < n; ++i)
            if (uiSlots[i].st == &inv.slots[std::max(0, std::min(SLOTS - 1, selected))]) { pad.sel = i; break; }
    }
    const int dir = padNavDir();
    if (dir >= 0) {
        const int bi = padStep(pad.sel, n + INV_EXTRA, dir, [&](int i, float& x, float& y, float& w, float& h) {
            if (i >= n) {  // Knöpfe außerhalb des Bedienfelds: in dessen (ungeskalierte) Maße umrechnen
                if (!invExtraRect(i - n, x, y, w, h)) return false;
                x = panelInX(x); y = panelInY(y); w /= panelKCur; h /= panelKCur;
                return true;
            }
            const UiSlot& u = uiSlots[i]; x = u.x; y = u.y; w = h = u.s; return padSelectable(u); });
        if (bi >= 0) { pad.sel = bi; sfx.playFx(FX_CLICK, 0.25f); }
    }
    if (pad.sel >= n) {
        const int k = pad.sel - n;
        if (padPressed(PB_A)) {
            if (k == 0) { sfx.playFx(FX_CLICK, 0.5f); pad.sel = -1; goMenu(); return; }  // MENU: speichert und geht ins Startmenü
            float x, y, w, h;
            if (invExtraRect(k, x, y, w, h)) { touchDown(PAD_TOUCH_ID, x + w * 0.5f, y + h * 0.5f); touchUp(PAD_TOUCH_ID); }
            return;
        }
        if (padPressed(PB_B)) onBack();
        return;
    }
    const UiSlot& u = uiSlots[pad.sel];
    invX = u.x + u.s * 0.75f;  // der Stapel in der Hand schwebt am gewählten Feld
    invY = u.y + u.s * 0.95f;
    if (padPressed(PB_A)) padSlotAction(pad.sel, false);
    else if (padPressed(PB_X)) padSlotAction(pad.sel, true);
    if (padPressed(PB_B)) onBack();                 // zurück (der Stapel in der Hand kommt dabei ins Inventar)
    else if (padPressed(PB_Y)) padQuickMove(pad.sel);  // Y: schnell verschieben/anziehen; auf leerem Platz passiert nichts (ab 1.40)
}

// ----- Y im Inventar (ab 1.38) -----
// Rüstung, Rucksack, Bernsteinkette: anziehen (Getragenes tauscht den Platz). Getragenes: ablegen ins Inventar.
// Sonst: Hotbar -> Inventar bzw. Inventar -> Hotbar. Gibt false zurück, wenn es nichts zu tun gab.
Stack* Game::equipSlotFor(const Stack& st) {
    ArmorInfo ai;
    if (armorInfo(st.type, ai)) return &inv.armor[ai.slot];
    if (st.type == BACKPACK) return &inv.backpack;
    if (isAccessory(st)) {  // ab 1.95 alle Ketten und Accessoires: freier Accessoire-Platz zuerst, sonst der erste
        for (auto& a : inv.acc) if (a.empty()) return &a;
        return &inv.acc[0];
    }
    return nullptr;
}

// ab 1.67: Doppeltipp auf Rüstung oder eine Kette (im Inventar, in der Hotbar oder im Rucksack) zieht sie an; was dort schon
// getragen wird, kommt auf den frei werdenden Platz (Tausch). Gibt false zurück, wenn der Stapel nichts zum Anziehen ist.
bool Game::quickEquip(Stack* st) {
    const bool fromInv = (st >= &inv.slots[0] && st < &inv.slots[INV_SLOTS]) || (st >= &inv.bag[0] && st < &inv.bag[0] + Inventory::BAG_SLOTS);
    ArmorInfo ai;
    if (!fromInv || st->empty() || !(armorInfo(st->type, ai) || isNecklace(st->type))) return false;
    Stack* eq = equipSlotFor(*st);
    if (!eq) return false;
    std::swap(*eq, *st);
    sfx.playFx(FX_CLICK, 0.6f);
    needsSave = true;
    return true;
}

// Stapel auf Zielplätze verteilen: erst gleiche Stapel auffüllen, dann freie Plätze. Was nicht passt, bleibt im Quellplatz
// (nichts geht verloren). Gibt die Zahl der verschobenen Stücke zurück. Werkzeuge/Rüstung werden nie zusammengelegt.
int Game::transferTo(Stack& src, const std::vector<Stack*>& dst) {
    if (src.empty()) return 0;
    const int before = src.count;
    const int mx = maxDurability(src.type) > 0 ? 1 : stackMax(src.type, src.dmg);
    for (Stack* d : dst) {
        if (src.empty()) break;
        if (d == &src || d->empty() || d->type != src.type || mx <= 1 || d->count >= mx) continue;
        const int k = std::min(int(src.count), mx - int(d->count));
        d->count = uint8_t(d->count + k);
        src.count = uint8_t(src.count - k);
    }
    for (Stack* d : dst) {
        if (src.empty() || src.count == 0) break;
        if (d == &src || !d->empty()) continue;
        const int k = std::min(int(src.count), mx);
        *d = Stack{src.type, uint8_t(k), src.dmg};
        src.count = uint8_t(src.count - k);
    }
    const int moved = before - int(src.count);
    if (src.count == 0) src = Stack();
    return moved;
}

// Zielplätze im geöffneten Behälter für diesen Stapel (leer = passt dort nicht hinein)
std::vector<Stack*> Game::containerTargets(const Stack& st) {
    std::vector<Stack*> v;
    if (screenMode == 3) for (auto& q : openChest().slots) v.push_back(&q);
    else if (screenMode == 6) for (auto& q : graves[graveKey].slots) v.push_back(&q);
    else if (screenMode == 7) for (auto& q : inv.bag) v.push_back(&q);
    else if (screenMode == 2 && polyOpen) {  // ab 1.73 Polymerisator: Erdöleimer hinein, Kohle (ab 2.03 auch Walfett) als Brennstoff
        Furnace& f = curFurnace();
        if (st.type == OIL_BUCKET) v.push_back(&f.in);
        else if (polyFuel(st)) v.push_back(&f.fuel);
    } else if (screenMode == 2 && crushOpen) {  // ab 1.76 Zerkleinerer: Stein, Bruchstein, Kies hinein, Brennstoff wie im Ofen
        Furnace& f = curFurnace();
        if (crushResult(st.type) != AIR) v.push_back(&f.in);
        else if (fuelTime(st.type, st.dmg) > 0.f) v.push_back(&f.fuel);
    } else if (screenMode == 2) {  // Ofen: Schmelzbares hinein, Brennbares in den Brennstoffplatz
        Furnace& f = furnaces[furnaceKey];
        if (smeltResult(st.type) != AIR) v.push_back(&f.in);
        else if (fuelTime(st.type, st.dmg) > 0.f) v.push_back(&f.fuel);
    } else if (screenMode == 8) {  // Recycler: Kohle als Brennstoff, Recycelbares in die Eingänge
        Recycler& r = recyclers[recyclerKey];
        RecycleOut ro;
        if (st.type == COAL) v.push_back(&r.fuel);
        else if (recycleInfo(st, ro)) for (auto& q : r.in) v.push_back(&q);
    }
    return v;
}

bool Game::padQuickMove(int idx) {
    if (!inv.held.empty() || idx < 0 || idx >= int(uiSlots.size())) return false;
    const UiSlot& u = uiSlots[idx];
    if (!u.st || u.st->empty() || (u.kind != 0 && u.kind != 7)) return false;
    Stack& st = *u.st;
    const bool inInv = u.st >= &inv.slots[0] && u.st < &inv.slots[INV_SLOTS];
    const bool worn = (u.st >= inv.armor && u.st < inv.armor + 4) || u.st == &inv.backpack || isAccSlot(u.st) || u.st == &inv.offhand;
    bool done = false;
    if (containerScreen() && inInv) {  // ab 1.39: aus Inventar oder Hotbar in den Behälter (Ofen/Recycler nur, was passt)
        done = transferTo(st, containerTargets(st)) > 0;
    } else if (containerScreen() && !worn) {  // aus dem Behälter ins Inventar, dann in die Hotbar
        std::vector<Stack*> d = invRange(HOTBAR_N, INV_SLOTS), h = invRange(0, HOTBAR_N);
        d.insert(d.end(), h.begin(), h.end());
        done = transferTo(st, d) > 0;
    } else if (worn) {  // ablegen: zuerst ins Inventar, dann in die Hotbar
        if (u.st == &inv.backpack && !inv.bagEmpty()) { bagFullHint(); return true; }
        std::vector<Stack*> d = invRange(HOTBAR_N, INV_SLOTS), h = invRange(0, HOTBAR_N);
        d.insert(d.end(), h.begin(), h.end());
        done = transferTo(st, d) > 0;
    } else if (Stack* eq = inInv ? equipSlotFor(st) : nullptr) {  // anziehen bzw. tauschen
        std::swap(*eq, st);
        done = true;
    } else if (inInv) {  // Hotbar -> Inventar bzw. Inventar -> Hotbar
        const int i = int(u.st - &inv.slots[0]);
        done = transferTo(st, i < HOTBAR_N ? invRange(HOTBAR_N, INV_SLOTS) : invRange(0, HOTBAR_N)) > 0;
    }
    if (done) { sfx.playFx(FX_CLICK, 0.5f); needsSave = true; }
    else sfx.playFx(FX_CLICK, 0.15f);  // passt nirgends hin: es passiert nichts
    return true;
}

void Game::padSlotAction(int idx, bool alt) {
    const UiSlot& u = uiSlots[idx];
    handOrigin = nullptr;
    switch (u.kind) {
        case 0: case 1: case 7: {
            Stack& st = *u.st;
            if (&st == &inv.backpack && inv.held.empty() && !inv.bagEmpty()) { bagFullHint(); return; }
            if (inv.held.empty()) {
                if (st.empty()) return;
                if (alt) { if (!inv.splitHalf(st)) { inv.held = st; st = Stack(); } }  // X: halber Stapel
                else if (favMode && invIndex(&st) >= 0) { toggleFav(&st); return; }      // ab 1.95 Favoritenmodus
                else { heldFav = takeFav(&st); inv.held = st; st = Stack(); }          // A: ganzer Stapel
                pad.origin = &st;
            } else if (u.kind == 7 && !fitsArmorSlot(inv.held, st)) {
                sfx.playFx(FX_CLICK, 0.2f);  // passt nicht in diesen Rüstungsplatz
                return;
            } else if (alt) {  // X: ein einzelnes Stück ablegen
                const int mx = stackMax(inv.held.type, inv.held.dmg);
                if (st.empty()) st = Stack{inv.held.type, 1, inv.held.dmg};
                else if (st.type == inv.held.type && st.dmg == inv.held.dmg && mx > 1 && st.count < mx) st.count = uint8_t(st.count + 1);
                else return;
                if (--inv.held.count == 0) inv.held = Stack();
            } else {
                // ab 1.38: liegt hier ein anderer Gegenstand und ist der Herkunftsplatz frei, tauschen die beiden die Plätze
                Stack* o = pad.origin;
                const bool merge = !st.empty() && st.type == inv.held.type && st.dmg == inv.held.dmg && stackMax(st.type, st.dmg) > 1;
                bool originOk = false;
                const bool poison = inv.held.type == POISON_BOTTLE && isSword(st.type);  // ab 1.71: Gift aufs Schwert (tapStack)
                if (o && o != &st && !st.empty() && !merge && !poison)  // Herkunft nur benutzen, wenn sie in diesem Bildschirm noch existiert
                    for (auto& q : uiSlots) if (q.st == o && o->empty() && (q.kind == 0 || q.kind == 1 || (q.kind == 7 && fitsArmorSlot(st, *o)))) originOk = true;
                if (originOk && !(o == &inv.backpack && !inv.bagEmpty())) { *o = st; st = inv.held; inv.held = Stack(); }
                else inv.tapStack(st);  // A: ablegen, zusammenführen oder (ohne freien Herkunftsplatz) in die Hand tauschen
            }
            if (inv.held.empty()) pad.origin = nullptr;
            break;
        }
        case 3: if (!inv.takeFrom(*u.st)) inv.takeToInventory(*u.st); break;  // Ofen-Ausgabe
        case 4: inv.trashHeld(); break;                                   // Mülleimer
        case 6: openBook(); break;  // Rezeptbuch
        case 8: graveTakeAll(); break;  // Grabstein: alles nehmen
        case 9: openBag(); break;
        case 12: bagBack(); break;
        case 10: allIn(); break;
        case 11: allOut(); break;
        case 13: sortChest(); break;
        case 14: sortBag(); break;
        case 15: sortInventory(); break;
        case 16: quickStack(); break;  // ab 1.80
        case 17: favMode = !favMode; break;  // ab 1.95 Favoriten
        default: return;
    }
    sfx.playFx(FX_CLICK, 0.5f);
    needsSave = true;
}

void Game::drawPadSlotSelection() {
    const int n = int(uiSlots.size());
    if (!padSlotNav() || pad.sel < 0 || pad.sel >= n + INV_EXTRA) return;
    float ux, uy, uw, uh;
    const bool xf = uiXfOn;
    if (pad.sel >= n) { if (!invExtraRect(pad.sel - n, ux, uy, uw, uh)) return; uiXfOn = false; }  // außerhalb des Bedienfelds (ungeskaliert)
    else { const UiSlot& u = uiSlots[pad.sel]; ux = u.x; uy = u.y; uw = uh = u.s; }
    drawFocusGlow(ux, uy, uw, uh);  // ab 2.18 statt des gelben Rahmens
    uiXfOn = xf;
}

void Game::wpColor(int c, float& r, float& g, float& b) {
    static const float C[8][3] = {{0.95f, 0.30f, 0.30f}, {0.30f, 0.85f, 0.35f}, {0.35f, 0.60f, 1.f}, {1.f, 0.85f, 0.25f},
                                  {0.85f, 0.40f, 1.f}, {0.30f, 0.95f, 0.95f}, {1.f, 0.55f, 0.15f}, {0.95f, 0.95f, 0.95f}};
    r = C[c & 7][0]; g = C[c & 7][1]; b = C[c & 7][2];
}

void Game::addWaypointAtMapCenter() {
    if (waypoints.size() >= 64) return;
    Waypoint w;
    w.x = (int)std::floor(mapCX); w.z = (int)std::floor(mapCZ);
    const int sh = world.surfaceHeight(w.x, w.z);
    w.y = sh >= 0 ? sh + 1 : (int)std::floor(pos.y);
    if (std::fabs(mapCX - pos.x) < 2.f && std::fabs(mapCZ - pos.z) < 2.f) w.y = (int)std::floor(pos.y);  // am Spieler: seine Höhe (Höhlen)
    w.color = uint8_t(waypoints.size() % 8);
    char b[24];
    std::snprintf(b, sizeof b, "PUNKT %d", int(waypoints.size()) + 1);
    w.name = b;
    waypoints.push_back(w);
    wpEdit = int(waypoints.size()) - 1;
    kbText = "";
    kbOpen = true;  // gleich benennen
    needsSave = true;
}

bool Game::wpMarkerTap(float x, float y) {
    float mx, my, mw, mh;
    mapRect(mx, my, mw, mh);
    const float z = mapScreenZoom(), ms = H * 0.016f;
    for (int i = int(waypoints.size()) - 1; i >= 0; --i) {
        const Waypoint& w = waypoints[size_t(i)];
        const float sx = mx + mw * 0.5f + (w.x + 0.5f - mapCX) * z, sy = my + mh * 0.5f + (w.z + 0.5f - mapCZ) * z;
        if (sx < mx || sx > mx + mw || sy < my || sy > my + mh) continue;
        if (dist(x, y, sx, sy) < ms * 2.f) { wpEdit = i; sfx.playFx(FX_CLICK, 0.5f); return true; }
    }
    return false;
}

// Fenster: Name, Lage, Knöpfe IN DER WELT AN/AUS, NAME, FARBE, LOESCHEN, OK
void Game::wpPopupGeo(float& px, float& py, float& pw, float& ph, float bx[5], float& by, float& bw, float& bh) const {
    float mx, my, mw, mh;
    mapRect(mx, my, mw, mh);
    pw = std::min(mw * 0.92f, H * 1.25f); ph = H * 0.30f;
    px = mx + (mw - pw) * 0.5f; py = my + mh * 0.5f - ph * 0.5f;
    const float g = H * 0.012f;
    bw = (pw - 6 * g) / 5.f; bh = H * 0.075f; by = py + ph - bh - g;
    for (int i = 0; i < 5; ++i) bx[i] = px + g + float(i) * (bw + g);
}

void Game::drawWpPopup() {
    const Waypoint& w = waypoints[size_t(wpEdit)];
    float px, py, pw, ph, bx[5], by, bw, bh;
    wpPopupGeo(px, py, pw, ph, bx, by, bw, bh);
    panelBox(px, py, pw, ph);
    float r, g, b;
    wpColor(w.color, r, g, b);
    const float np = fitPx(w.name.c_str(), pw * 0.8f, std::floor(H * 0.0080f));
    drawTextShadowC(w.name.c_str(), px + pw * 0.5f, py + H * 0.03f, np, r, g, b);
    char c[64];
    const int d = int(std::sqrt((w.x + 0.5f - pos.x) * (w.x + 0.5f - pos.x) + (w.z + 0.5f - pos.z) * (w.z + 0.5f - pos.z)));
    std::snprintf(c, sizeof c, "X %d  Y %d  Z %d  -  %d M", shownX(w.x), w.y, shownZ(w.x, w.z), d);
    const float cp = std::max(1.f, std::floor(H * 0.0045f));
    drawTextShadowC(c, px + pw * 0.5f, py + H * 0.03f + np * 7.f + H * 0.025f, cp, 0.79f, 0.75f, 0.88f);
    const char* L[5] = {w.on ? "IN DER WELT: AN" : "IN DER WELT: AUS", "NAME", "FARBE", "LOESCHEN", "OK"};
    const float bp = stablePx([&](std::vector<std::string>& o) { for (const char* q : {"NAME", "FARBE", "LOESCHEN", "OK"}) o.push_back(lang::tr(q)); },
                              bw * 0.85f, std::floor(H * 0.0062f));
    for (int i = 0; i < 5; ++i) {
        const bool on = i == 0 && w.on;
        const int st = i == 3 ? UB_RED : (on || i == 4) ? UB_SEL : UB_ACC;
        if (i == 2) uiBoxC(bx[i], by, bw, bh, r * 0.6f, g * 0.6f, b * 0.6f, 1.f);  // in der Farbe des Wegpunkts
        else uiBox(bx[i], by, bw, bh, st);
        if (i == 0) {  // zweizeilig: IN DER WELT / AN bzw. AUS
            const char* l1 = "IN DER WELT";
            const char* l2 = w.on ? "AN" : "AUS";
            const float p0 = std::min(bp, fitPx(l1, bw * 0.85f, bp));
            uiLabelC(l1, bx[i] + bw * 0.5f, by + bh * 0.5f - 8.f * p0, p0, st);
            uiLabelC(l2, bx[i] + bw * 0.5f, by + bh * 0.5f + p0, p0, st);
            continue;
        }
        uiLabelC(L[i], bx[i] + bw * 0.5f, by + (bh - 7 * bp) * 0.5f, bp, st);
    }
}

void Game::wpPopupTap(float x, float y) {
    if (wpEdit < 0 || wpEdit >= int(waypoints.size())) { wpEdit = -1; return; }
    float px, py, pw, ph, bx[5], by, bw, bh;
    wpPopupGeo(px, py, pw, ph, bx, by, bw, bh);
    Waypoint& w = waypoints[size_t(wpEdit)];
    for (int i = 0; i < 5; ++i) {
        if (x < bx[i] || x > bx[i] + bw || y < by || y > by + bh) continue;
        sfx.playFx(FX_CLICK, 0.5f);
        if (i == 0) w.on = !w.on;
        else if (i == 1) { kbText = w.name; kbOpen = true; }
        else if (i == 2) w.color = uint8_t((w.color + 1) & 7);
        else if (i == 3) { waypoints.erase(waypoints.begin() + wpEdit); wpEdit = -1; }
        else wpEdit = -1;
        needsSave = true;
        return;
    }
    if (x < px || x > px + pw || y < py || y > py + ph) wpEdit = -1;  // daneben: schließen
}

std::vector<Game::Key> Game::keyboardKeys() const {
    static const char* ROWS[4] = {"1234567890", "QWERTZUIOP", "ASDFGHJKL-", "YXCVBNM.!?"};
    std::vector<Key> K;
    const float kw = std::min(W * 0.075f, H * 0.11f), kh = H * 0.085f, g = H * 0.010f;
    const float totalW = 10 * kw + 9 * g, x0 = (W - totalW) * 0.5f, y0 = H - 5 * (kh + g) - H * 0.03f;
    static char glyph[40][2];
    int n = 0;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 10; ++c, ++n) {
            glyph[n][0] = ROWS[r][c]; glyph[n][1] = 0;
            K.push_back(Key{glyph[n], ROWS[r][c], x0 + c * (kw + g), y0 + r * (kh + g), kw, kh});
        }
    const float y4 = y0 + 4 * (kh + g);
    K.push_back(Key{"LEERZEICHEN", ' ', x0, y4, 5 * kw + 4 * g, kh});
    K.push_back(Key{"<-", 8, x0 + 5 * (kw + g), y4, 2 * kw + g, kh});
    K.push_back(Key{"OK", 0, x0 + 7 * (kw + g), y4, 3 * kw + 2 * g, kh});
    return K;
}

void Game::drawKeyboard() {
    const auto K = keyboardKeys();
    const float top = K.front().y - H * 0.11f, l = K.front().x - H * 0.02f, rgt = K[9].x + K[9].w + H * 0.02f;
    panelBox(l, top, rgt - l, H - top - H * 0.01f);
    std::string shown = kbText + ((int(now() * 2.0) & 1) ? "_" : " ");  // ab 1.68 Uhr der App (blinkt auch im Menü)
    const float tp = fitPx(shown.c_str(), rgt - l - H * 0.04f, std::floor(H * 0.0075f));
    drawTextShadowC(shown.c_str(), (l + rgt) * 0.5f, top + H * 0.03f, tp, 1.f, 0.96f, 0.91f);
    const float kp = std::max(1.f, std::floor(H * 0.0062f));
    for (const Key& k : K) {
        const int st = k.ch == 0 ? UB_SEL : UB_ACC;
        uiBox(k.x, k.y, k.w, k.h, st);
        const float* c = st == UB_SEL ? UC::INK : UC::CREAM;
        drawText(k.label, k.x + (k.w - textW(k.label, kp)) * 0.5f, k.y + (k.h - 7 * kp) * 0.5f, kp, c[0], c[1], c[2], 1.f);
    }
}

void Game::keyboardTap(float x, float y) {
    for (const Key& k : keyboardKeys()) {
        if (x < k.x || x > k.x + k.w || y < k.y || y > k.y + k.h) continue;
        sfx.playFx(FX_CLICK, 0.4f);
        kbChar(k.ch);
        return;
    }
}

// ein Zeichen der Bildschirmtastatur (0 = OK, 8 = Löschen); ab 2.25 auch von einer echten Tastatur (keyEvent)
void Game::kbChar(char ch) {
    if (ch == 8) { if (!kbText.empty()) kbText.pop_back(); }
    else if (ch == 0) {
        while (!kbText.empty() && kbText.back() == ' ') kbText.pop_back();
        if (kbFor == 1) newCfg.name = kbText;  // ab 1.68: Name einer Welt (leer = "WELT n")
        else if (kbFor == 2) setBookSearch(kbText);  // ab 1.95 Rezeptsuche
        else if (kbFor == 5) { if (renameSlot >= 0) renameWorld(renameSlot, kbText); renameSlot = -1; }  // ab 2.09 Welt umbenennen
        else if (kbFor == 3 || kbFor == 4) { const int fw = kbFor; kbOpen = false; kbFor = 0; mpKeyboardDone(fw, kbText); return; }  // ab 2.03 Name, Adresse
        else if (wpEdit >= 0 && wpEdit < int(waypoints.size()) && !kbText.empty()) waypoints[size_t(wpEdit)].name = kbText;
        kbOpen = false;
        if (kbFor == 0) needsSave = true;
        kbFor = 0;
    } else if (int(kbText.size()) < (kbFor == 1 || kbFor == 5 ? WORLD_NAME_MAX : kbFor == 3 ? PLAYER_NAME_MAX : kbFor == 4 ? 15 : WP_NAME_MAX) && !(ch == ' ' && kbText.empty()) &&
               !(kbFor == 4 && !(std::isdigit(uint8_t(ch)) || ch == '.'))) kbText.push_back(ch);  // ab 2.03 Adresse: nur Ziffern und Punkte
    if (kbFor == 2 && kbOpen) setBookSearch(kbText);  // ab 1.95: die Liste filtert schon beim Tippen
}

// In der Welt: eingeschaltete Wegpunkte und das eigene Grab, durch Wände sichtbar, mit Entfernung
void Game::drawWaypointWorldOne(float wx, float wy, float wz, const char* name, float r, float g, float b) {
    float sx, sy;
    if (!worldToScreen(wx, wy, wz, sx, sy)) return;
    if (sx < -W * 0.1f || sx > W * 1.1f || sy < -H * 0.1f || sy > H * 1.1f) return;
    const float d = std::sqrt((wx - pos.x) * (wx - pos.x) + (wy - pos.y - 1.f) * (wy - pos.y - 1.f) + (wz - pos.z) * (wz - pos.z));
    const float m = H * 0.014f, lp = std::max(1.f, std::floor(H * 0.0040f));
    triangle(sx, sy - m * 1.2f, sx - m * 0.85f, sy, sx + m * 0.85f, sy, 0.05f, 0.05f, 0.07f, 0.85f);
    triangle(sx - m * 0.85f, sy, sx + m * 0.85f, sy, sx, sy + m * 1.2f, 0.05f, 0.05f, 0.07f, 0.85f);
    triangle(sx, sy - m * 0.85f, sx - m * 0.6f, sy, sx + m * 0.6f, sy, r, g, b, 1.f);
    triangle(sx - m * 0.6f, sy, sx + m * 0.6f, sy, sx, sy + m * 0.85f, r, g, b, 1.f);
    char buf[48];
    std::snprintf(buf, sizeof buf, "%s  %d M", lang::tr(name), int(d + 0.5f));
    const float tw = textW(buf, lp);
    rect(sx - tw * 0.5f - lp * 2.f, sy - m * 1.2f - lp * 10.f, tw + lp * 4.f, lp * 9.f, 0.f, 0.f, 0.f, 0.40f);
    drawText(buf, sx - tw * 0.5f, sy - m * 1.2f - lp * 8.f, lp, r, g, b, 1.f);
}

void Game::drawWaypointsWorld() {
    if (dead) return;
    for (const Waypoint& w : waypoints) {
        if (!w.on) continue;
        float r, g, b;
        wpColor(w.color, r, g, b);
        drawWaypointWorldOne(w.x + 0.5f, w.y + 1.3f, w.z + 0.5f, w.name.c_str(), r, g, b);
    }
    if (lastDeath[1] >= 0 && graves.count(lastDeath))  // ab 1.67: das eigene Grab (nur wenn dort Sachen liegen)
        drawWaypointWorldOne(lastDeath[0] + 0.5f, lastDeath[1] + 1.4f, lastDeath[2] + 0.5f, "DEIN GRABSTEIN", 0.80f, 0.80f, 0.85f);
}

// ab 1.80 Knopf GIESSEN: wie ESSEN, darin die Kanne; beim Gießen füllt sich der Rand von unten
void Game::drawWaterButton() {
    const float px = altPx(), w = px * 16.f;
    const float x0 = std::floor(waterBtnX() - w * 0.5f), y0 = std::floor(waterBtnY() - w * 0.5f);
    const bool pouring = waterT >= 0.f;
    const float a = pouring ? 0.85f : 0.60f;
    rect(x0 + px, y0, w - 2 * px, px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + px, y0 + w - px, w - 2 * px, px, 0.145f, 0.114f, 0.216f, a);
    rect(x0, y0 + px, px, w - 2 * px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + w - px, y0 + px, px, w - 2 * px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + px, y0 + px, w - 2 * px, w - 2 * px, 0.357f, 0.290f, 0.525f, a);
    rect(x0 + 2 * px, y0 + 2 * px, w - 4 * px, w - 4 * px, pouring ? 0.16f : 0.18f, pouring ? 0.24f : 0.20f, pouring ? 0.32f : 0.23f, a);
    if (pouring) {
        const float p = std::min(1.f, waterT / WATER_TIME), hh = (w - 4 * px) * p;
        rect(x0 + 2 * px, y0 + w - 2 * px - hh, w - 4 * px, hh, 0.35f, 0.62f, 0.95f, 0.55f);
    }
    const float is = w - 5 * px;
    texRect(x0 + 2.5f * px, y0 + 2.5f * px, is, is, TILE_CAN, 1.f);
    const float tp = std::max(1.f, std::floor(px * 0.34f));
    drawTextShadowC(padLabel("GIESSEN", 'X'), waterBtnX(), y0 + w + px * 0.6f, tp, 0.85f, 0.93f, 1.f);
}

float Game::loadProgress() const {
    const float b0 = startBiome >= 0 ? 0.10f : 0.f;  // Anteil der Biom-Suche
    if (loadStage == -2) return 0.f;
    if (loadStage == -1) return b0 * std::min(1.f, float(biomeFind.ring) / 25.f);
    if (loadStage == 0) return b0 + (0.30f - b0) * std::min(1.f, float(spawnSearch.ring) / 6.f);
    const float p0 = loadExisting ? 0.f : 0.30f, p1 = loadExisting ? 0.20f : 0.55f;  // vorhandene Welt: keine Startpunkt-Suche
    if (loadStage == 1) return p0 + (p1 - p0) * (preload.empty() ? 1.f : float(preloadIdx) / float(preload.size()));
    const float p2 = 0.90f;  // ab 2.33 danach Strahlen, ferne Landschaft und die ersten Bilder
    if (loadStage == 2) return p1 + (p2 - p1) * (loadMeshTotal > 0 ? float(loadMeshDone) / float(loadMeshTotal) : 0.f);
    if (loadStage == 3) return p2 + 0.08f * (loadPrepTotal > 0 ? 1.f - float(loadPrepLeft) / float(loadPrepTotal) : 0.f);
    return 0.99f;
}

const char* Game::loadStageText() const {
    if (loadStage == -2) return loadExisting ? "SPIELSTAND WIRD GELADEN" : "GELAENDE WIRD ERZEUGT";  // ab 1.88
    if (loadStage <= 0) return "STARTPUNKT WIRD GESUCHT";
    if (loadStage == 1) return loadExisting ? "SPIELSTAND WIRD GELADEN" : "GELAENDE WIRD ERZEUGT";
    if (loadStage == 2) return "WELT WIRD AUFGEBAUT";
    return "LICHT UND FERNE WERDEN VORBEREITET";  // ab 2.33
}

// MENU aus dem Spiel: erst das Vorschaubild im nächsten Bild aufnehmen, dann speichern und ins Hauptmenü
void Game::goMenuSoon() {
    if (mode == Mode::PLAY && worldInit && !dead) { menuAfterThumb = true; return; }
    goMenu();
}

void Game::goMenu() {  // speichern und zurück ins Startmenü
    menuAfterThumb = false;
    stopMusic();
    fromPause = false;
    if (mode == Mode::PLAY) {
        if (invOpen) closeInventory();
        saveGame(true);
        saveThumb();  // ab 1.70
    }
    mpStop();  // ab 2.03 Mehrspieler beenden
    resetDance();  // ab 2.35
    if (curSlot < 0) worldInit = false;
    releaseAll();
    invOpen = false;
    mode = Mode::MENU;  // ab 1.69 wieder ins Hauptmenü (1.68: Weltenauswahl)
    armedSlot = -1;
    refreshSlots();
}

void Game::onBack() {  // Zurück-Taste/-Geste: Buch -> Inventar -> geschlossen -> Menü; im Menü beendet das System die App
    if (mode == Mode::LOADING) { if (travelLoad) return; const bool mpBack = mpHostOnStart || mpRole == MP_CLIENT; mpHostOnStart = false; if (mpRole == MP_CLIENT) mpStop(); pendingStartSlot = -1; curSlot = -1; worldInit = false; mode = Mode::WORLDS; refreshSlots(); if (mpBack) openMulti(); return; }  // ab 1.85: beim Weltwechsel kein Zurück
    if (mode == Mode::OPTIONS) { if (kbOpen && kbFor == 3) { kbOpen = false; kbFor = 0; return; } leaveOptions(); return; }
    if (mode == Mode::MULTI) { multiBack(); return; }  // ab 2.03
    if (mode == Mode::PAUSE) { sfx.playFx(FX_CLICK, 0.6f); mode = Mode::PLAY; return; }  // ab 2.34
    if (mode == Mode::STATS || mode == Mode::WORLDS || mode == Mode::ACHIEVE) { sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1; mode = menuBackMode(); return; }
    if (mode == Mode::GALLERY) { galBack(); return; }  // ab 2.36
    if (mode == Mode::SKINS) { skinBack(); return; }  // ab 1.74
    if (mode == Mode::HANDBOOK) { handbookBack(); return; }
    if (mode == Mode::CREATE) { if (delAsk) { delAsk = false; return; } if (seedPad) { closeSeedPad(); return; } if (kbOpen) { kbOpen = false; kbFor = 0; return; } mode = mpCreateBackMode(); createSlot = -1; return; }
    if (mode != Mode::PLAY) return;
    if (invOpen) {
        if (mapOpen) { mapOpen = false; return; }  // Karte -> Inventar
        if (screenMode == 4) bookBack();
        else if (screenMode == 7) bagBack();  // Rucksack -> Inventar
        else closeInventory();
    } else if (dead) {
        goMenuSoon();
    } else {
        openPause();  // ab 2.34 (vorher gleich ins Hauptmenü)
    }
}

void Game::drawRewardMsg() {
    if (clockT >= rewardMsgUntil) return;
    const float a = float(std::min(1.0, rewardMsgUntil - clockT));
    const char* msg = rewardPieces > 0 ? "DEINE RUESTUNG IST JETZT UNZERSTOERBAR" : "DER BASALTKOENIG IST BESIEGT";
    float tp = std::max(2.f, std::floor(H * 0.0048f));
    while (tp > 1.f && textW(msg, tp) > W * 0.92f) tp -= 1.f;
    drawTextShadowC(msg, W * 0.5f, H * 0.24f, tp, 0.85f * a + 0.15f, 0.65f * a + 0.2f, 1.f * a);
}

float Game::panelK() const {  // vergrößern nur so weit, wie das Feld noch ganz auf den Bildschirm passt
    const float k = hudK();
    if (k <= 1.f || panelExt[2] <= panelExt[0]) return std::min(k, 1.f);
    const float cx = W * 0.5f, cy = H * 0.5f, m = H * 0.01f;
    const float top = bagY() + bagR() + m;  // oben nicht unter die Knöpfe (MENU, KARTE, Einstellungen, Handbuch, Kamera, Inventar)
    const float ex = std::max(cx - panelExt[0], panelExt[2] - cx);
    float fit = ex > 1.f ? (cx - m) / ex : k;
    if (cy - panelExt[1] > 1.f) fit = std::min(fit, (cy - top) / (cy - panelExt[1]));
    if (panelExt[3] - cy > 1.f) fit = std::min(fit, (H - m - cy) / (panelExt[3] - cy));
    return std::max(1.f, std::min(k, fit));
}

void Game::beginPanelXf() {
    panelKCur = panelK();
    uiXfK = panelKCur; uiXfOn = true;
    uiXfBox[0] = uiXfBox[1] = 1e9f; uiXfBox[2] = uiXfBox[3] = -1e9f;
}

void Game::endPanelXf() {
    uiXfOn = false;
    if (uiXfBox[2] > uiXfBox[0]) for (int i = 0; i < 4; ++i) panelExt[i] = uiXfBox[i];
}

void Game::uiXfPt(float& x, float& y) {
    uiXfBox[0] = std::min(uiXfBox[0], x); uiXfBox[1] = std::min(uiXfBox[1], y);
    uiXfBox[2] = std::max(uiXfBox[2], x); uiXfBox[3] = std::max(uiXfBox[3], y);
    x = W * 0.5f + (x - W * 0.5f) * uiXfK; y = H * 0.5f + (y - H * 0.5f) * uiXfK;
}

void Game::uiTri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
    if (uiXfOn) { uiXfPt(x0, y0); uiXfPt(x1, y1); uiXfPt(x2, y2); }
    a *= uiFade;
    uiB.push_back(UiV{x0, y0, 0, 0, r, g, b, a, 0}); uiB.push_back(UiV{x1, y1, 0, 0, r, g, b, a, 0}); uiB.push_back(UiV{x2, y2, 0, 0, r, g, b, a, 0});
}

// Viereck aus 4 Ecken in Streifen-Reihenfolge (0 1 / 2 3); tex: uv der Ecken (nullptr = einfarbig)
void Game::uiQuad(const float* v0, const float* uv, float r, float g, float b, float a) {
    const float m = uv ? 1.f : 0.f;
    a *= uiFade;
    float v[8] = {v0[0], v0[1], v0[2], v0[3], v0[4], v0[5], v0[6], v0[7]};
    if (uiXfOn && !uiXfFull(std::min(v[0], v[6]), std::min(v[1], v[7]), std::max(v[0], v[6]), std::max(v[1], v[7])))
        for (int i = 0; i < 4; ++i) uiXfPt(v[2 * i], v[2 * i + 1]);
    auto P = [&](int i) { return UiV{v[2 * i], v[2 * i + 1], uv ? uv[2 * i] : 0.f, uv ? uv[2 * i + 1] : 0.f, r, g, b, a, m}; };
    uiB.push_back(P(0)); uiB.push_back(P(1)); uiB.push_back(P(2));
    uiB.push_back(P(1)); uiB.push_back(P(3)); uiB.push_back(P(2));
}

// ab 2.05 mit wählbarem Mischen (Farbkurve); danach wieder das übliche
void Game::uiFlushBlend(GLenum sf, GLenum df, GLenum eq) {
    if (uiB.empty()) return;
    ++uiFlushes;
    // ab 1.66: setzt seinen Zustand selbst (Programm, kein VAO, Mischen, keine Tiefe). In 1.65 wurde der Puffer teils mit
    // dem gerade aktiven Programm gezeichnet (Sonne über den Blättern, Sterne/Sonne erst nach der Welt).
    glBindVertexArray(0);
    glUseProgram(progUi);
    glUniform2f(uRes, (float)W, (float)H);
    glUniform1i(uTexU, 0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendEquation(eq);
    glBlendFunc(sf, df);
    glDepthMask(GL_TRUE);
    for (int i = 4; i < 10; ++i) glDisableVertexAttribArray(GLuint(i));
    if (!uiVbo) glGenBuffers(1, &uiVbo);
    glBindBuffer(GL_ARRAY_BUFFER, uiVbo);
    const size_t bytes = uiB.size() * sizeof(UiV);
    if (bytes > uiVboCap) { uiVboCap = std::max(bytes, size_t(64 * 1024)); glBufferData(GL_ARRAY_BUFFER, uiVboCap, nullptr, GL_STREAM_DRAW); }
    else glBufferData(GL_ARRAY_BUFFER, uiVboCap, nullptr, GL_STREAM_DRAW);  // alten Inhalt verwerfen (kein Warten auf die GPU)
    glBufferSubData(GL_ARRAY_BUFFER, 0, bytes, uiB.data());
    const GLsizei st = sizeof(UiV);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, st, (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, st, (void*)8);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, st, (void*)16);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, st, (void*)32);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(uiB.size()));
    if (eq != GL_FUNC_ADD || sf != GL_SRC_ALPHA || df != GL_ONE_MINUS_SRC_ALPHA) { glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    glDisableVertexAttribArray(1); glDisableVertexAttribArray(2); glDisableVertexAttribArray(3);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    uiB.clear();
}

void Game::rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    const float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
    uiQuad(v, nullptr, r, g, b, a);
}

// Kachel auf ein beliebiges Viereck (Ecken: oben links, oben rechts, unten links, unten rechts); mirror = waagerecht gespiegelt
void Game::texQuad(const float* px, const float* py, int tile, bool mirror, float tint, float alpha) {
    const float inv = 1.f / ATLAS_N, e = 0.02f;
    const float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
    float u0 = (tx + e) * inv, u1 = (tx + 1.f - e) * inv;
    const float t0 = (ty + e) * inv, t1 = (ty + 1.f - e) * inv;
    if (mirror) std::swap(u0, u1);
    const float v[8] = {px[0], py[0], px[1], py[1], px[2], py[2], px[3], py[3]};
    const float uv[8] = {u0, t0, u1, t0, u0, t1, u1, t1};
    uiQuad(v, uv, tint, tint, tint, alpha);
}

void Game::panelBox(float x, float y, float w, float h, float al) {  // al: Deckkraft (Hotbar halb durchsichtig)
    const float b = uiPx();  // ab 2.34 flache, dunkelviolette Fläche mit eingekerbten Ecken
    uiBox(x - b, y - b, w + 2 * b, h + 2 * b, UB_PANEL, al);
}

void Game::slotBox(float x, float y, float s, bool hl, bool warm, float al) {
    const float b = uiPx();  // ab 2.34 flach: gewählt mit orangem Rand, warm (ein Knopf) violett, sonst dunkel
    if (hl) uiBox(x - 3 * b, y - 3 * b, s + 6 * b, s + 6 * b, UB_SEL, al);
    uiBox(x, y, s, s, warm ? UB_ACC : UB_SLOT, hl ? 1.f : al);
}

// ab 2.34 Fläche im Stil der Oberfläche: eine Farbe, die vier Ecken um einen Bildpunktblock eingekerbt (UiSt in ui.h)
void Game::uiBox(float x, float y, float w, float h, int st, float al) {
    static const float C[UB_COUNT][4] = {{0.145f, 0.114f, 0.216f, 0.95f}, {1.f, 0.620f, 0.427f, 1.f}, {0.357f, 0.290f, 0.525f, 1.f}, {0.165f, 0.133f, 0.235f, 0.62f},
                                         {0.560f, 0.243f, 0.314f, 1.f}, {0.086f, 0.063f, 0.137f, 1.f}, {0.224f, 0.180f, 0.333f, 1.f}};
    const float* c = C[st];
    uiBoxC(x, y, w, h, c[0], c[1], c[2], c[3] * al);
}

void Game::uiBoxC(float x, float y, float w, float h, float r, float g, float b, float a) {
    x = std::floor(x + 0.5f); y = std::floor(y + 0.5f); w = std::floor(w + 0.5f); h = std::floor(h + 0.5f);
    const float n = std::floor(std::min(H * 0.0148f, std::min(w, h) * 0.092f) + 0.5f);
    if (n < 1.f) { rect(x, y, w, h, r, g, b, a); return; }
    rect(x + n, y, w - 2 * n, n, r, g, b, a);
    rect(x, y + n, w, h - 2 * n, r, g, b, a);
    rect(x + n, y + h - n, w - 2 * n, n, r, g, b, a);
}

// Schrift auf einer solchen Fläche: auf Orange dunkel, auf blassen Flächen und bei Nebensachen Flieder, sonst Creme
void Game::uiLabelC(const char* t, float cx, float y, float px, int st) {
    const float* c = st == UB_SEL ? UC::INK : st == UB_OFF ? UC::LILAC : UC::CREAM;
    drawTextC(t, cx, y, px, c[0], c[1], c[2], st == UB_OFF ? 0.75f : 1.f);
}
void Game::uiButton(float x, float y, float w, float h, const char* label, float px, int st) {
    uiBox(x, y, w, h, st);
    px = std::max(1.f, std::floor(px + 0.5f));
    uiLabelC(label, x + w * 0.5f, std::floor(y + (h - 7.f * px) * 0.5f + 0.5f), px, st);
}

// Bildzeichen aus Bildpunkten, mittig um (cx, cy); px = Größe eines Bildpunkts
void Game::uiIcon(int id, float cx, float cy, float px, const float* c, float a) {
    static const char* const G[UI_ICONS][14] = {
        {"....#....", ".#.###.#.", "..#####..", ".###.###.", "###...###", ".###.###.", "..#####..", ".#.###.#.", "....#...."},          // Zahnrad
        {"......##", "......##", "...##.##", "...##.##", "##.##.##", "##.##.##", "##.##.##"},                                              // Balken
        {"#########", "#.#####.#", "#.#####.#", ".#######.", "..#####..", "...###...", "....#....", "...###...", "..#####.."},          // Pokal
        {"###...###", "#..#.#..#", "#..#.#..#", "#..#.#..#", "#..#.#..#", "###.#.###", "...###..."},                                      // Buch
        {"..###..", "..###..", "..###..", "#######", "#.###.#", "#.###.#", "..#.#..", "..#.#..", "..#.#.."},                              // Figur
        {"#####....", "#...#....", "#...#..#.", "#...#..##", "#..######", "#...#..##", "#...#..#.", "#...#....", "#####...."},          // Tür
        {"##.......", "####.....", "######...", "########.", "#########", "########.", "######...", "####.....", "##......."},          // Weiter
        {".....#.....", "....##.....", "..###......", "..###......", ".##########", "###########", ".##########", "..###......", "..###......", "....##.....", ".....#....."},  // Pfeil links
        {"######...", "#....#...", "#..######", "#..#....#", "#..#....#", "####....#", "...#....#", "...######"},                          // Kopieren
        {"....#....", "....#....", "....#....", "....#....", "#########", "....#....", "....#....", "....#....", "....#...."},          // Plus
        {"...####...", "...####...", "...####...", "...####...", "..........", "##########", "##########", "#.######.#", "#.######.#", "#.######.#", "..##..##..", "..##..##..", "..##..##..", "..##..##.."},  // große Figur
        {".....##.", "....###.", "...###..", "..###...", ".###....", "..###...", "...###..", "....###.", ".....##."},                      // Blättern zurück
        {".##.....", ".###....", "..###...", "...###..", "....###.", "...###..", "..###...", ".###....", ".##....."},                      // Blättern vor
        {"#########"},                                                                                                                      // Minus
        {"...####....", "..######...", "###########", "####...####", "###.###.###", "###.###.###", "####...####", "###########"},           // Kamera
        {"###########", "#.........#", "#..#......#", "#.........#", "#.....#...#", "#..#.###..#", "#.#######.#", "#.........#", "###########"},  // Bild
    };
    int rows = 0;
    while (rows < 14 && G[id][rows]) ++rows;
    const int cols = int(std::strlen(G[id][0]));
    px = std::max(1.f, std::floor(px + 0.5f));
    const float x0 = std::floor(cx - float(cols) * px * 0.5f + 0.5f), y0 = std::floor(cy - float(rows) * px * 0.5f + 0.5f);
    for (int j = 0; j < rows; ++j)
        for (int i = 0; i < cols;) {
            if (G[id][j][i] != '#') { ++i; continue; }
            int k = i;
            while (k < cols && G[id][j][k] == '#') ++k;  // ein Strich je zusammenhängendem Stück
            rect(x0 + float(i) * px, y0 + float(j) * px, float(k - i) * px, px, c[0], c[1], c[2], a);
            i = k;
        }
}

// Überschrift einer Seite, auf Höhe des Pfeils oben links
void Game::uiHeading(const char* t, float maxW) {
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    const float px = fitPx(lang::tr(t), maxW > 0.f ? maxW : W - 2.f * (ax + as) - H * 0.08f, std::floor(H * 0.0066f));
    drawTextShadowC(t, W * 0.5f, std::floor(ay + (as - 7.f * px) * 0.5f), px, 1.f, 0.96f, 0.91f);
}

// Ausschnitt (su0..su1, sv0..sv1 innerhalb der Kachel, 0..1) einer Atlas-Kachel zeichnen
void Game::texRectSub(float x, float y, float w, float h, int tile, float su0, float sv0, float su1, float sv1, float alpha) {
    float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
    const float inv = 1.f / ATLAS_N, e = 0.02f, span = 1.f - 2.f * e;
    float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
    float u0 = (tx + e + su0 * span) * inv, u1 = (tx + e + su1 * span) * inv;
    float t0 = (ty + e + sv0 * span) * inv, t1 = (ty + e + sv1 * span) * inv;
    float uv[8] = {u0, t0, u1, t0, u0, t1, u1, t1};
    uiQuad(v, uv, 1.f, 1.f, 1.f, alpha);
}

void Game::line(float x0, float y0, float x1, float y1, float th, float r, float g, float b, float a) {
    float dx = x1 - x0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
    if (len <= 0) return;
    float nx = -dy / len * th * 0.5f, ny = dx / len * th * 0.5f;
    float v[8] = {x0 + nx, y0 + ny, x0 - nx, y0 - ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny};
    uiQuad(v, nullptr, r, g, b, a);
}

bool Game::heldRole(Touch::Role role) const {
    for (auto& t : touches)
        if (t.active && t.role == role) return true;
    return false;
}

void Game::circle(float cx, float cy, float rad, float r, float g, float b, float a) {
    const int N = 28;
    float v[(N + 2) * 2];
    v[0] = cx; v[1] = cy;
    for (int i = 0; i <= N; ++i) {
        float ang = i * 6.2831853f / N;
        v[2 + i * 2] = cx + std::cos(ang) * rad;
        v[3 + i * 2] = cy + std::sin(ang) * rad;
    }
    for (int i = 0; i < N; ++i) uiTri(v[0], v[1], v[2 + i * 2], v[3 + i * 2], v[4 + i * 2], v[5 + i * 2], r, g, b, a);
}

float Game::jumpY() const {  // tief in der Ecke; der Knopf darf aber nie in die Hotbar ragen (nur bei schmalen Bildschirmen)
    float y = H - H * 0.26f * hudK();
    const float hotbarTop = barY0() - slotGap();
    const float hotbarRight = barX0() + SLOTS * slotS() + (SLOTS - 1) * slotGap();
    if (jumpX() - jumpR() * 1.3f < hotbarRight + H * 0.01f) y = std::min(y, hotbarTop - jumpR() * 1.3f - H * 0.01f);
    return y;
}

int Game::slotAt(float x, float y) const {
    float s = slotS(), g = slotGap();
    if (y < barY0() - g || y > barY0() + s + g) return -1;
    for (int i = 0; i < SLOTS; ++i) {
        float x0 = barX0() + i * (s + g);
        if (x >= x0 - g * 0.5f && x <= x0 + s + g * 0.5f) return i;
    }
    return -1;
}

// Bildschirme (Inventar / Werkbank / Ofen): alle Plätze in einer Liste, genutzt zum Zeichnen und Antippen.
// Links das Inventar (4 Reihen Rucksack, darunter die Hotbar), rechts Crafting-Gitter + Ergebnis oder Ofen.
// Truhen-Bildschirm: oben die Truhe (3 Reihen), darunter Rucksack und Hotbar
void Game::layoutChest(std::vector<UiSlot>& L, float* panel) {
    const bool grave = screenMode == 6;  // Grabstein: 6 Reihen statt 3, Felder etwas kleiner; ab 2.32 je 16 Plätze breit
    const bool bagScr = screenMode == 7;  // Rucksack: 4 Reihen
    const bool recScr = screenMode == 8;  // Recycler: oben 8 Eingänge, darunter (nach einer Lücke mit Fortschritt) 16 Ausgänge
    const int GW = grave ? 16 : 8;  // ab 2.32 Plätze je Reihe oben (Grabstein 16, sonst 8)
    const int rows = grave ? GRAVE_SLOTS / GW : (bagScr ? Inventory::BAG_SLOTS / 8 : CHEST_SLOTS / 8);
    const float s = grave ? H * 0.050f : H * 0.066f, g = grave ? H * 0.006f : H * 0.008f, step = s + g, rowGap = H * 0.02f;  // ab 2.32 Grabstein 0,050 (vorher 0,056)
    const float invW = HOTBAR_N * s + (HOTBAR_N - 1) * g;
    const float totalW = invW + s + 3 * g;
    const float x0 = W * 0.5f - totalW * 0.5f + (step + g * 2.f) * 0.5f;  // links daneben die Zweithand
    // ab 2.32 Grabstein: 16 Plätze breit, mittig über dem Inventar (bis 2.31 acht breit wie dieses)
    const float gx0 = grave ? W * 0.5f - (float(GW) * step - g + step + g) * 0.5f : x0;
    const float recGap = recScr ? s * 0.55f : 0.f;                         // Platz für den Fortschrittsbalken
    const float blockH = rows * s + (rows - 1) * g + recGap;                // Truhe: 3 Reihen, Grabstein: 6
    const float backH = (INV_ROWS - 1) * s + (INV_ROWS - 2) * g;             // Rucksack: 4 Reihen
    const float panelH = blockH + rowGap + backH + rowGap + s;
    const float top = H * 0.5f - panelH * 0.5f - (grave ? -H * 0.02f : H * 0.035f);  // ab 2.32 Grabstein etwas tiefer: frei von den Knöpfen oben rechts
    if (recScr) {
        Recycler& r = recyclers[recyclerKey];
        for (int i = 0; i < Recycler::IN; ++i) L.push_back({x0 + i * step, top, s, &r.in[i], 0});
        for (int i = 0; i < Recycler::OUT; ++i) L.push_back({x0 + (i % 8) * step, top + step + recGap + (i / 8) * step, s, &r.out[i], 3});
        L.push_back({x0 + invW + 3 * g, top, s, &r.fuel, 0});  // Kohle
        recBarX = x0; recBarY = top + s + g + (recGap - g) * 0.3f; recBarW = invW; recBarH = (recGap - g) * 0.4f;
    } else {
        Stack* cs = grave ? graves[graveKey].slots : (bagScr ? inv.bag : openChest().slots);
        for (int i = 0; i < rows * GW; ++i) L.push_back({gx0 + (i % GW) * step, top + (i / GW) * step, s, &cs[i], 0});
    }
    if (grave) L.push_back({gx0 + GW * step + g, top, s, nullptr, 8});  // "Alles nehmen" (ab 2.32 rechts neben den 16 Reihen)
    if (bagScr) {  // oben rechts: zurück zum Inventar; darunter die Pfeile: alles (ohne Hotbar) hinein bzw. heraus
        L.push_back({x0 + invW + 3 * g, top, s, nullptr, 12});
        L.push_back({x0 + invW + 3 * g, top + step + g, s, nullptr, 10});
        L.push_back({x0 + invW + 3 * g, top + 2 * step + g, s, nullptr, 11});
        L.push_back({x0 + invW + 3 * g, top + 3 * step + g, s, nullptr, 14});  // ab 1.67: Rucksack sortieren
    } else if (screenMode == 3) {  // ab 1.55 auch bei Truhe und Phantomtruhe: oben rechts alles hinein bzw. heraus
        L.push_back({x0 + invW + 3 * g, top, s, nullptr, 10});
        L.push_back({x0 + invW + 3 * g, top + step, s, nullptr, 11});
        L.push_back({x0 + invW + 3 * g, top + 2 * step, s, nullptr, 13});  // ab 1.58: Truhe sortieren
    }
    const float yBack = top + blockH + rowGap, yHot = yBack + backH + rowGap;
    for (int i = 0; i < INV_SLOTS; ++i) {
        float y = i < HOTBAR_N ? yHot : yBack + ((i - HOTBAR_N) / HOTBAR_N) * step;
        L.push_back({x0 + (i % HOTBAR_N) * step, y, s, &inv.slots[i], 0});
    }
    if (screenMode == 3 || bagScr) L.push_back({x0 + invW + 3 * g, yBack, s, nullptr, 15});  // ab 1.67: auch hier das eigene Inventar sortieren
    if (screenMode == 3) L.push_back({x0 + invW + 3 * g, yBack + step, s, nullptr, 16});  // ab 1.80: Schnellstapeln in die Truhe
    if (screenMode == 3 || bagScr) L.push_back({x0 + invW + 3 * g, yBack + (bagScr ? step : 2 * step), s, nullptr, 17});  // ab 1.95: Favoriten
    L.push_back({x0 - step - g * 2.f, yHot, s, &inv.offhand, 7});  // Zweithand links der Hotbar
    L.push_back({x0 + invW + 3 * g, yHot, s, nullptr, 4});  // Mülleimer
    if (panel) {
        float p = H * 0.02f;
        const float ext = step + g * 2.f;
        panel[0] = x0 - ext - p; panel[1] = top - p; panel[2] = totalW + ext + 2 * p; panel[3] = panelH + 2 * p;
        if (grave) {  // ab 2.32 so breit, dass die 16 Plätze des Grabsteins und sein Knopf hineinpassen
            const float l = std::min(panel[0], gx0 - p), r = std::max(panel[0] + panel[2], gx0 + float(GW) * step + g + s + p);
            panel[0] = l; panel[2] = r - l;
        }
    }
}

void Game::layoutScreen(std::vector<UiSlot>& L, float* panel) {
    L.clear();
    if (screenMode == 3 || screenMode == 6 || screenMode == 7 || screenMode == 8) { layoutChest(L, panel); return; }
    const float s = H * 0.088f, g = H * 0.010f, step = s + g, rowGap = H * 0.03f;
    const float invW = HOTBAR_N * s + (HOTBAR_N - 1) * g;
    const float craftW = 3 * s + 2 * g, arrW = s * 0.9f;
    const float totalW = invW + s + craftW + arrW + s;
    const float x0 = W * 0.5f - totalW * 0.5f;
    const float panelH = INV_ROWS * s + (INV_ROWS - 1) * g + rowGap;
    const float top = H * 0.5f - panelH * 0.5f;
    for (int i = 0; i < INV_SLOTS; ++i) {
        int row = i < HOTBAR_N ? INV_ROWS - 1 : (i - HOTBAR_N) / HOTBAR_N;
        L.push_back({x0 + (i % HOTBAR_N) * step, top + row * step + (i < HOTBAR_N ? rowGap : 0.f), s, &inv.slots[i], 0});
    }
    const float x1 = x0 + invW + s;      // rechter Bereich
    const float xr = x1 + craftW + arrW; // Spalte des Ergebnisses
    arrowX = x1 + craftW + arrW * 0.08f;
    arrowY = top + step;
    arrowW = arrW * 0.84f;
    if (screenMode == 2) {
        Furnace& f = curFurnace();  // ab 1.73 auch der Polymerisator
        L.push_back({x1 + step, top, s, &f.in, 0});
        L.push_back({x1 + step, top + 2 * step, s, &f.fuel, 0});
        L.push_back({xr, top + step, s, &f.out, 3});
        flameX = x1 + step;
        flameY = top + step;
        flameS = s;
        arrowX = x1 + step + s + arrW * 0.1f;
    } else {
        // ab 1.71 kein Crafting-Gitter mehr: hergestellt wird über die Liste (Knopf mit dem Buch)
        if (screenMode == 0) {  // Rüstungsplätze: Helm, Brustpanzer, Hose, Stiefel (von oben nach unten)
            for (int r = 0; r < 4; ++r) L.push_back({x1, top + r * step, s, &inv.armor[r], 7});
            // ab 1.95 Accessoire-Plätze direkt neben der Rüstung: zwei Spalten zu je vier, von oben nach unten (0..3, dann 4..7);
            // sie ersetzen die früheren sechs Kettenplätze
            for (int k = 0; k < Inventory::ACC_SLOTS; ++k) L.push_back({x1 + float(1 + k / 4) * step, top + float(k % 4) * step, s, &inv.acc[k], 7});
            L.push_back({x1 + 5 * step, top + 3 * step, s, &inv.backpack, 7});          // Rucksack-Platz
            if (inv.hasBag()) L.push_back({x1 + 6 * step, top + 3 * step, s, nullptr, 9});  // Rucksack öffnen (ab 1.46 rechts daneben)
        }
    }
    // Zweithand: in der Ausrüstungsspalte unter den Rüstungsplätzen, auf Höhe der Hotbar (dort ist in jedem Bildschirm Platz)
    L.push_back({x1, top + (INV_ROWS - 1) * step + rowGap, s, &inv.offhand, 7});
    L.push_back({xr, top + (INV_ROWS - 1) * step + rowGap, s, nullptr, 4});  // Mülleimer
    if (screenMode == 0 || screenMode == 1) L.push_back({xr, top + step, s, nullptr, 6});  // Herstellen (Liste), ab 1.71 an der Stelle des früheren Ergebnis-Felds
    if (screenMode == 0 || screenMode == 1) L.push_back({x1 + step, top + (INV_ROWS - 1) * step + rowGap, s, nullptr, 15});  // ab 1.67: Inventar sortieren
    if (screenMode == 0 || screenMode == 1) L.push_back({x1 + 2 * step, top + (INV_ROWS - 1) * step + rowGap, s, nullptr, 17});  // ab 1.95: Favoriten
    // Mengen-Regler unter dem Bildschirm: [-] ======o====== [+] [1/2] [Zahl]
    if (panel) {
        float p = H * 0.02f;
        panel[0] = x0 - p; panel[1] = top - p; panel[2] = totalW + 2 * p; panel[3] = panelH + 2 * p;
        if (screenMode == 0) panel[2] = std::max(panel[2], x1 + 6 * step + s + p - panel[0]);  // ab 1.67 ein Kettenplatz mehr  // Rucksack-Knopf rechts neben dem Rucksack
    }
}

// Ziffern aus Balken (7 Segmente), damit keine Schrift nötig ist
void Game::digit(float x, float y, float h, int d, float a) {
    static const uint8_t seg[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    float w = h * 0.55f, t = h * 0.17f, hh = (h - t) * 0.5f;
    uint8_t m = seg[d];
    if (m & 1)  rect(x, y, w, t, 0, 0, 0, a);                       // oben
    if (m & 2)  rect(x + w - t, y, t, hh + t, 0, 0, 0, a);          // oben rechts
    if (m & 4)  rect(x + w - t, y + hh, t, hh + t, 0, 0, 0, a);     // unten rechts
    if (m & 8)  rect(x, y + h - t, w, t, 0, 0, 0, a);               // unten
    if (m & 16) rect(x, y + hh, t, hh + t, 0, 0, 0, a);             // unten links
    if (m & 32) rect(x, y, t, hh + t, 0, 0, 0, a);                  // oben links
    if (m & 64) rect(x, y + hh, w, t, 0, 0, 0, a);                  // Mitte
}

void Game::digitWhite(float x, float y, float h, int d) {
    static const uint8_t seg[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
    float w = h * 0.55f, t = h * 0.17f, hh = (h - t) * 0.5f;
    uint8_t m = seg[d];
    if (m & 1)  rect(x, y, w, t, 1, 1, 1, 1);
    if (m & 2)  rect(x + w - t, y, t, hh + t, 1, 1, 1, 1);
    if (m & 4)  rect(x + w - t, y + hh, t, hh + t, 1, 1, 1, 1);
    if (m & 8)  rect(x, y + h - t, w, t, 1, 1, 1, 1);
    if (m & 16) rect(x, y + hh, t, hh + t, 1, 1, 1, 1);
    if (m & 32) rect(x, y, t, hh + t, 1, 1, 1, 1);
    if (m & 64) rect(x, y + hh, w, t, 1, 1, 1, 1);
}

void Game::number(float xRight, float y, float h, int n) {
    char buf[8];
    int len = std::snprintf(buf, sizeof buf, "%d", n);
    float w = h * 0.55f, gap = h * 0.22f, total = len * w + (len - 1) * gap, x = xRight - total, sh = h * 0.10f;
    for (int i = 0; i < len; ++i) digit(x + i * (w + gap) + sh, y + sh, h, buf[i] - '0', 0.75f);  // Schatten
    for (int i = 0; i < len; ++i) digitWhite(x + i * (w + gap), y, h, buf[i] - '0');
}

// ab 1.85: Schimmer über einem Bild (nur auf seinen sichtbaren Pixeln): violetter Glanz, über den ein heller Streifen wandert
void Game::drawEnchantShimmer(float ix, float iy, float is, int tile) {
    if (atlasPx.empty()) return;
    const int ax = (tile % ATLAS_N) * TILE_PX, ay = (tile / ATLAS_N) * TILE_PX;
    const float p = is / float(TILE_PX), t = float(clockT);
    for (int y = 0; y < TILE_PX; ++y)
        for (int x = 0; x < TILE_PX; ++x) {
            if (atlasPx[(size_t(ay + y) * ATLAS_PX + size_t(ax + x)) * 4 + 3] < 128) continue;
            const float band = std::sin(t * 2.4f - float(x + y) * 0.32f);
            const float glint = band > 0.f ? band * band * band * band : 0.f;
            const float a = 0.16f + 0.10f * std::sin(t * 1.3f + float(x) * 0.5f) + 0.50f * glint;
            rect(ix + float(x) * p, iy + float(y) * p, p, p, 0.72f + 0.25f * glint, 0.46f + 0.4f * glint, 1.f, a);
        }
}

void Game::drawStack(const Stack& st, float x, float y, float s) {
    if (st.empty()) return;
    const float ix = x + s * 0.08f, iy = y + s * 0.08f, is = s * 0.84f;
    if (st.type == PLASTIC && plasticForm(st.dmg) == PF_STAIRS) {  // ab 1.73 Kunststofftreppe und -stufe in ihrer Farbe
        const int t = TILE_PLASTIC0 + plasticColor(st.dmg);
        texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, t, 0.f, 0.5f, 1.f, 1.f);
        texRectSub(ix, iy, is * 0.5f, is * 0.5f, t, 0.f, 0.f, 0.5f, 0.5f);
    } else if (st.type == PLASTIC && plasticForm(st.dmg) == PF_SLAB) {
        texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, TILE_PLASTIC0 + plasticColor(st.dmg), 0.f, 0.5f, 1.f, 1.f);
    } else if (st.type == XITEM && isRhodoShapeX(st.dmg)) {  // ab 2.33 Treppen und Stufen aus Rhodochrosit
        const int t = iconTile(st.type, st.dmg);
        texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, t, 0.f, 0.5f, 1.f, 1.f);
        if (isRhodoStairX(st.dmg)) texRectSub(ix, iy, is * 0.5f, is * 0.5f, t, 0.f, 0.f, 0.5f, 0.5f);
    } else if (isStairItem(st.type)) {  // Treppe als Stufen-Umriss: untere Hälfte ganz, obere Hälfte links
        const uint8_t am = st.dmg == 1 ? stairAltMat(st.type) : uint8_t(AIR);
        const int t = am != AIR ? tileFor(am, 0) : iconTile(st.type);  // ab 1.72 jedes zweite Material über seine Kachel  // ab 1.67 zweites Material
        texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, t, 0.f, 0.5f, 1.f, 1.f);
        texRectSub(ix, iy, is * 0.5f, is * 0.5f, t, 0.f, 0.f, 0.5f, 0.5f);
    } else if (isSlabItem(st.type)) {  // ab 1.53 Stufe: untere Hälfte
        texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, (st.dmg == 1 && slabAltMat(st.type) != AIR) ? tileFor(slabAltMat(st.type), 0) : iconTile(st.type), 0.f, 0.5f, 1.f, 1.f);  // ab 1.70 Steinziegelstufe
    } else {
        texRect(ix, iy, is, is, isVoltOreStack(st) ? TILE_ITEM0 + 130 : iconTile(st.type, st.dmg));  // ab 1.68 Voltariterz
        if (armorUnbreakable(st)) drawEnchantShimmer(ix, iy, is, iconTile(st.type, st.dmg));  // ab 1.85 unzerstörbare Rüstung schimmert
    }
    if (const int md = maxDurability(st.type)) {
        ArmorInfo ai;
        const bool armor = armorInfo(st.type, ai);
        const int wear = armor ? armorWear(st.dmg) : (isSword(st.type) ? swordWear(st.dmg) : st.dmg);
        if (isSword(st.type) && swordPoison(st.dmg) > 0) {  // vergiftetes Schwert: kleiner grüner Punkt oben rechts
            const float dd = s * 0.16f, gx = x + s * 0.80f - dd * 0.5f, gy = y + s * 0.08f;
            rect(gx - 1, gy - 1, dd + 2, dd + 2, 0.02f, 0.10f, 0.02f, 0.9f);
            rect(gx, gy, dd, dd, 0.30f, 0.95f, 0.25f, 1.f);
        }
        if (armor && armorExtra(st.dmg)) {  // per Amboss übertragene Wirkungen: farbige Punkte oben rechts
            static const float DC[3][3] = {{1.f, 0.52f, 0.10f}, {0.45f, 0.95f, 0.40f}, {0.85f, 0.95f, 1.f}};  // Feueropal (ab 1.89 orange), Glasit, Frostium
            const float d = s * 0.13f;
            float dx = x + s * 0.88f - d;
            for (int k = 2; k >= 0; --k) {
                if (!(armorExtra(st.dmg) & (1 << k))) continue;
                rect(dx - 1, y + s * 0.06f - 1, d + 2, d + 2, 0, 0, 0, 0.8f);
                rect(dx, y + s * 0.06f, d, d, DC[k][0], DC[k][1], DC[k][2], 1.f);
                dx -= d + s * 0.04f;
            }
        }
        if (wear > 0 && !armorUnbreakable(st)) {  // Haltbarkeitsbalken: grün -> rot (unzerstörbare Rüstung ab 1.85: keiner)
            float f = 1.f - float(wear) / float(md);
            rect(x + s * 0.12f, y + s * 0.86f, s * 0.76f, s * 0.07f, 0, 0, 0, 0.85f);
            rect(x + s * 0.12f, y + s * 0.86f, s * 0.76f * f, s * 0.07f, 1.f - f, f, 0.1f, 1.f);
        }
    } else if (st.count > 1) {
        number(x + s * 0.95f, y + s * 0.60f, s * 0.30f, st.count);
    }
    if (isWand(st.type) && wandCd[wandKind(st.type)] > 0.f) {  // ab 1.67: Abklingzeit des Stabs (Balken füllt sich wieder)
        const float f = 1.f - wandCd[wandKind(st.type)] / WAND_CD;
        const float by = st.dmg > 0 ? y + s * 0.76f : y + s * 0.86f;  // ab 1.87 über dem Haltbarkeitsbalken
        rect(x + s * 0.12f, by, s * 0.76f, s * 0.07f, 0, 0, 0, 0.85f);
        rect(x + s * 0.12f, by, s * 0.76f * f, s * 0.07f, 0.95f, 0.85f, 0.25f, 1.f);
    }
}

// 10 Herzen über der Hotbar (links), Rüstungsanzeige über der Hotbar (rechts, nur mit Rüstung)
void Game::pixelIcon(const char* const* rows, int nr, float x, float y, float px, float cut, float r, float g, float b, float er, float eg, float eb) {
    // cut: 0..1 Anteil von links, der in Farbe (r,g,b) gefüllt ist; der Rest in (er,eg,eb). Erst ein dunkler Schatten.
    for (int pass = 0; pass < 2; ++pass)
        for (int yy = 0; yy < nr; ++yy)
            for (int xx = 0; rows[yy][xx]; ++xx) {
                if (rows[yy][xx] != '#') continue;
                const float X = x + xx * px, Y = y + yy * px;
                if (pass == 0) { rect(X + px * 0.5f, Y + px * 0.5f, px, px, 0, 0, 0, 0.55f); continue; }
                const int wcols = int(std::strlen(rows[0]));
                const float fx = (xx + 0.5f) / wcols;
                if (fx < cut) rect(X, Y, px, px, r, g, b, 1.f); else rect(X, Y, px, px, er, eg, eb, 0.9f);
            }
}

// ab 1.61: Höhensteuerung des Heißluftballons nach der Vorlage (an der Stelle des Sprung-Knopfs): obere Hälfte gedrückt
// halten = steigen, untere = sinken. Die gedrückte Hälfte leuchtet auf.
void Game::drawAltitudeControl() {
    static const char* G[23] = {
        ".BBBBBBBBBBBBBB.", "BLLLLLLLLLLLLLLB", "BLDDDDDDDDDDDDLB", "BLDDDDDWWDDDDDLB", "BLDDDDWWWWDDDDLB", "BLDDDWWWWWWDDDLB",
        "BLDDWWWWWWWWDDLB", "BLDDDDDWWDDDDDLB", "BLDDDDDDDDDDDDLB", "BLDDDDDWWDDDDDLB", "BLDDDDDDDDDDDDLB", "BLDDDDDWWDDDDDLB",
        "BLDDDDDDDDDDDDLB", "BLDDDDDWWDDDDDLB", "BLDDDDDDDDDDDDLB", "BLDDDDDWWDDDDDLB", "BLDDWWWWWWWWDDLB", "BLDDDWWWWWWDDDLB",
        "BLDDDDWWWWDDDDLB", "BLDDDDDWWDDDDDLB", "BLDDDDDDDDDDDDLB", "BLLLLLLLLLLLLLLB", ".BBBBBBBBBBBBBB."};
    const float hgt = jumpR() * 2.6f, px = std::max(1.f, std::floor(hgt / 23.f)), w = px * 16.f, h = px * 23.f;
    const float x0 = std::floor(jumpX() - w * 0.5f), y0 = std::floor(jumpY() - h * 0.5f);
    const bool up = balVert > 0.f, dn = balVert < 0.f;
    const float a = (up || dn) ? 0.80f : 0.50f;  // ab 1.62 so durchsichtig wie der Sprung-Knopf
    for (int y = 0; y < 23; ++y)
        for (int x = 0; x < 16; ++x) {
            const char c = G[y][x];
            if (c == '.') continue;
            float r, g, b;
            const bool lit = (y < 9 && up) || (y > 13 && dn);
            if (c == 'B') { r = 0.145f; g = 0.114f; b = 0.216f; }
            else if (c == 'L') { r = 0.357f; g = 0.290f; b = 0.525f; }
            else if (c == 'D') { r = 0.145f; g = 0.114f; b = 0.216f; if (lit) { r += 0.10f; g += 0.10f; b += 0.12f; } }
            else { const float k = x >= 8 ? 0.80f : 0.92f; r = g = b = k; b += 0.02f; if (lit) { r = 1.f; g = 0.62f; b = 0.43f; } }
            rect(x0 + x * px, y0 + y * px, px, px, r, g, b, a);
        }
}

// ab 1.75: Lebensleiste der Spinnenkönigin oben in der Mitte, solange sie in der Nähe ist und kämpft (oder verletzt ist)
const Mob* Game::bossNear() const {
    const Mob* best = nullptr;
    float bd = 1e9f;
    for (const Mob& m : mobs) {
        if ((m.type != MOB_QUEEN && m.type != MOB_WARDEN) || m.hp <= 0.f) continue;
        const float d = std::hypot(m.x - pos.x, m.z - pos.z);
        const bool active = m.type == MOB_WARDEN ? wardenBarFor(m) : (m.chaseT > 0.f || m.hp < QUEEN_HP);  // ab 1.88 Basaltkönig: nur, wenn man in seiner Halle ist
        if (d < 40.f && std::fabs(m.y - pos.y) < 16.f && active && d < bd) { bd = d; best = &m; }
    }
    return best;
}

void Game::drawPortalMsg() {
    if (portalMsgT <= 0.f) return;
    const float a = std::min(1.f, portalMsgT);
    const char* msg = "EINTRITT NUR MIT VOLLSTAENDIGER SCHATTENRUESTUNG";  // ab 1.85 vollständiger Satz
    float tp = std::max(2.f, std::floor(H * 0.0042f));
    while (tp > 1.f && textW(msg, tp) > W * 0.92f) tp -= 1.f;  // passt immer ganz auf den Bildschirm
    drawTextShadowC(msg, W * 0.5f, H * 0.30f, tp, 0.75f * a + 0.25f, 1.f * a, 0.45f * a);
}

bool Game::fullShadowArmor() const {
    for (int i = 0; i < 4; ++i) if (inv.armor[i].empty() || inv.armor[i].type != uint8_t(SHADOW_HELMET + i)) return false;
    return true;
}

void Game::drawBossBar() {
    drawPortalMsg();
    drawRewardMsg();
    const Mob* q = bossNear();
    if (!q) return;
    const float w = W * 0.34f, h = H * 0.022f, x = W * 0.5f - w * 0.5f, y = H * 0.085f;
    const bool wd = q->type == MOB_WARDEN;  // ab 1.85 Basaltkönig: grüne Leiste
    const float k = std::max(0.f, std::min(1.f, q->hp / (wd ? WARDEN_HP : QUEEN_HP)));
    rect(x - 3 * uiPx(), y - 3 * uiPx(), w + 6 * uiPx(), h + 6 * uiPx(), 0.05f, 0.03f, 0.07f, 0.85f);
    if (wd) {
        rect(x, y, w, h, 0.10f, 0.20f, 0.06f, 0.9f);
        rect(x, y, w * k, h, 0.52f, 0.86f, 0.18f, 1.f);
        rect(x, y, w * k, h * 0.35f, 0.78f, 1.f, 0.52f, 0.6f);
    } else {
        rect(x, y, w, h, 0.22f, 0.10f, 0.26f, 0.9f);
        rect(x, y, w * k, h, 0.62f, 0.22f, 0.86f, 1.f);
        rect(x, y, w * k, h * 0.35f, 0.80f, 0.52f, 1.f, 0.6f);
    }
    const float tp = std::max(2.f, std::floor(H * 0.0045f));
    drawTextShadowC(wd ? "BASALTKOENIG" : "SPINNENKOENIGIN", W * 0.5f, y - 9.f * tp, tp, wd ? 0.80f : 0.92f, wd ? 1.f : 0.80f, wd ? 0.62f : 1.f);
}

void Game::drawHearts(bool manaOnly) {  // ab 1.67 manaOnly: unsterblich (nur der Manabalken)
    static const char* HEART[6] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."};
    static const char* ARMOR[6] = {"##...##", "#######", ".#####.", ".#####.", ".#####.", ".#####."};
    const float s = slotS(), px = std::max(1.f, std::floor(s * 0.42f / 7.f)), iw = px * 8.f;
    const float y0 = barY0() - px * 6.f - H * 0.018f;
    (void)HEART;
    // ab 1.60 roter Lebensbalken statt der 10 Herzen: 20 Stufen (0 bis 10 in Schritten von 0,5), Leben wie bisher
    const int halves = std::max(0, std::min(20, int(std::ceil(hp / HP_SCALE - 0.01f))));  // ab 1.69: 10 Lebenspunkte je Stufe
    const bool low = hp <= 4.f * HP_SCALE;
    const float w = iw * 10.f - px, h = px * 5.f, x = barX0(), jy = low ? std::sin(float(clockT) * 20.f) * px * 0.6f : 0.f;
    const float y = y0 + px * 0.5f + jy;
    const float fl = hurtFlash > 0.5f ? 1.f : 0.f;  // gerade getroffen: blitzt hell
    const float seg = w / 20.f;
    if (!manaOnly) {
    rect(x + px * 0.5f, y + px * 0.5f, w, h, 0.f, 0.f, 0.f, 0.55f);                          // Schatten
    rect(x - px, y - px, w + 2 * px, h + 2 * px, 0.08f, 0.02f, 0.03f, 0.95f);              // dunkler Rahmen
    rect(x, y, w, h, 0.22f, 0.06f, 0.07f, 0.95f);                                            // leerer Teil
    rect(x, y, seg * float(halves), h, 0.86f, 0.10f + 0.5f * fl, 0.12f + 0.5f * fl, 1.f);  // Leben (rot)
    rect(x, y, seg * float(halves), px, 1.f, 0.45f + 0.4f * fl, 0.45f + 0.4f * fl, 1.f);    // Glanzkante oben
    rect(x, y + h - px, seg * float(halves), px, 0.55f, 0.05f, 0.07f, 1.f);                 // Schattenkante unten
    for (int i = 1; i < 20; ++i)                                                             // Teilstriche: ganze Herzen deutlich, halbe fein
        rect(x + seg * float(i) - px * 0.5f, y + (i % 2 ? h * 0.55f : 0.f), px, i % 2 ? h * 0.45f : h, 0.f, 0.f, 0.f, i % 2 ? 0.30f : 0.55f);
    }
    // ab 1.67: Manabalken rechts (gleicher Stil, blau, 20 Stufen); die Rüstungsanzeige rückt darüber
    const float xr = barX0() + SLOTS * s + (SLOTS - 1) * slotGap();
    {
        const float mx = xr - w;
        const int mh = std::max(0, std::min(20, int(std::floor(mana / HP_SCALE + 0.001f))));  // ab 1.69: 10 Mana je Stufe
        rect(mx + px * 0.5f, y - jy + px * 0.5f, w, h, 0.f, 0.f, 0.f, 0.55f);
        rect(mx - px, y - px - jy, w + 2 * px, h + 2 * px, 0.02f, 0.04f, 0.10f, 0.95f);
        rect(mx, y - jy, w, h, 0.06f, 0.09f, 0.24f, 0.95f);
        rect(mx, y - jy, seg * float(mh), h, 0.18f, 0.42f, 0.95f, 1.f);
        rect(mx, y - jy, seg * float(mh), px, 0.55f, 0.75f, 1.f, 1.f);
        rect(mx, y - jy + h - px, seg * float(mh), px, 0.08f, 0.20f, 0.55f, 1.f);
        for (int i = 1; i < 20; ++i)
            rect(mx + seg * float(i) - px * 0.5f, y - jy + (i % 2 ? h * 0.55f : 0.f), px, i % 2 ? h * 0.45f : h, 0.f, 0.f, 0.f, i % 2 ? 0.30f : 0.55f);
    }
    const int pts = manaOnly ? 0 : inv.armorPoints();
    if (pts > 0) {
        const float ay = y0 - px * 8.f;  // ab 1.67 über dem Manabalken
        for (int i = 0; i < 10; ++i) {
            const int v = std::min(pts, 20) - i * 2;
            const float cut = v >= 2 ? 1.f : (v == 1 ? 0.5f : 0.f);
            pixelIcon(ARMOR, 6, xr - (10 - i) * iw + px, ay, px, cut, 0.82f, 0.84f, 0.88f, 0.20f, 0.20f, 0.23f);
        }
    }
}

// Luftbalken (blau) über den Herzen: nur sichtbar, solange die Luft nicht voll ist; leert sich unter Wasser in 10 s
void Game::drawAirBar() {
    if (air >= AIR_MAX - 0.001f) return;
    const float s = slotS(), px = std::max(1.f, std::floor(s * 0.42f / 7.f)), iw = px * 8.f;
    const float y0 = barY0() - px * 6.f - H * 0.018f;            // Herzreihe
    const float w = iw * 10.f - px, h = px * 3.f, x = barX0(), y = y0 - h - px * 3.f;
    const float f = air / AIR_MAX;
    rect(x + px * 0.5f, y + px * 0.5f, w, h, 0.f, 0.f, 0.f, 0.55f);   // Schatten
    rect(x, y, w, h, 0.05f, 0.10f, 0.22f, 0.85f);                       // leerer Teil (dunkelblau)
    const bool empty = air <= 0.f;
    const float bl = empty ? 0.5f + 0.5f * std::sin(float(clockT) * 12.f) : 1.f;  // leer: blinkt
    rect(x, y, w * f, h, 0.20f, 0.55f, 1.f * bl, 1.f);                  // Luft (blau)
    rect(x, y, w * f, px, 0.55f, 0.80f, 1.f, 1.f);                      // Glanzkante oben
    if (empty) rect(x, y, w, h, 0.25f, 0.45f, 0.95f, 0.25f * bl);
}

void Game::drawDeathScreen() {
    rect(0, 0, (float)W, (float)H, 0.20f, 0.05f, 0.14f, 0.72f);
    const char* t = "DU BIST GESTORBEN";
    drawTextShadowC(t, W * 0.5f, H * 0.30f, fitPx(t, W * 0.85f, std::floor(H * 0.016f)), 1.f, 0.96f, 0.91f);
    if (const char* c = deathCauseText(deathCause))  // ab 1.94 woran man gestorben ist
        drawTextShadowC(c, W * 0.5f, H * 0.425f, fitPx(c, W * 0.85f, std::floor(H * 0.0085f)), 1.f, 0.82f, 0.45f);
    const char* t2 = keepInv ? "DEINE SACHEN SIND NOCH IM INVENTAR" : "DEINE SACHEN LIEGEN IM GRABSTEIN";
    drawTextShadowC(t2, W * 0.5f, H * 0.50f, fitPx(t2, W * 0.85f, std::floor(H * 0.0065f)), 0.95f, 0.85f, 0.85f);
    float x, y, w, h;
    deathBtnRect(x, y, w, h);
    const char* b = "WIEDERBELEBEN";
    const float bp = fitPx(b, w * 0.85f, std::floor(H * 0.010f));
    uiButton(x, y, w, h, b, bp, UB_SEL);
}

bool Game::offhandAt(float x, float y) const {
    const float g = slotGap();
    return x >= offX() - g && x <= offX() + slotS() + g && y >= barY0() - g && y <= barY0() + slotS() + g;
}

void Game::drawHotbar() {
    const float s = slotS(), g = slotGap(), p = s * (0.012f / 0.082f), al = 0.5f;  // halb durchsichtig, damit sie nicht so dominant ist
    {   // Zweithand: eigenes kleines Feld; mit Fackeln leuchtet ein warmer Rand
        const float ox = offX(), oy = barY0();
        panelBox(ox - p, oy - p, s + 2 * p, s + 2 * p, al);
        slotBox(ox, oy, s, false, inv.handLight(), al);
        if (inv.offhand.empty()) texRect(ox + s * 0.18f, oy + s * 0.18f, s * 0.64f, s * 0.64f, TILE_TORCH, 0.3f);
        drawStack(inv.offhand, ox, oy, s);
    }
    panelBox(barX0() - p, barY0() - p, SLOTS * s + (SLOTS - 1) * g + 2 * p, s + 2 * p, al);
    for (int i = 0; i < SLOTS; ++i) {
        const float x0 = barX0() + i * (s + g), y0 = barY0();
        slotBox(x0, y0, s, i == selected, false, i == selected ? 0.85f : al);
        drawStack(inv.slots[i], x0, y0, s);
    }
}

void Game::drawInventory() {
    if (screenMode == 9) { drawSawTable(); return; }  // ab 1.69 Sägetisch
    if (screenMode == 4) {  // Rezeptbuch; ab 1.48 steht der Name des gewählten Rezepts darüber
        drawBook();
        const auto& R = bookRecipes();
        if (bookSel >= 0 && bookSel < int(R.size())) {  // ab 1.74 über dem Rahmen (mit den Rubriken), nicht mehr darin
            const Stack outS{R[bookSel].out, 1, R[bookSel].outDmg};
            drawItemLabel(lang::tr(stackName(outS)), bookGeo().tabY - H * 0.02f, effectText(outS));  // ab 2.03 mit Wirkung (wie im Inventar)
        }
        return;
    }
    rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.55f);
    float panel[4];
    layoutScreen(uiSlots, panel);
    panelBox(panel[0], panel[1], panel[2], panel[3]);
    int slotIdx = -1;
    for (auto& u : uiSlots) {
        ++slotIdx;
        float b = H * 0.006f;
        if (u.kind == 6) {  // Rezeptbuch-Knopf
            slotBox(u.x, u.y, u.s);
            rect(u.x + u.s * 0.16f, u.y + u.s * 0.14f, u.s * 0.68f, u.s * 0.72f, 0.74f, 0.58f, 0.34f, 1.f);   // Einband
            rect(u.x + u.s * 0.22f, u.y + u.s * 0.20f, u.s * 0.56f, u.s * 0.60f, 0.94f, 0.91f, 0.80f, 1.f);   // Seiten
            line(u.x + u.s * 0.50f, u.y + u.s * 0.20f, u.x + u.s * 0.50f, u.y + u.s * 0.80f, u.s * 0.04f, 0.45f, 0.32f, 0.2f, 1.f);
            for (int i = 0; i < 3; ++i) {  // angedeutete Textzeilen
                rect(u.x + u.s * 0.27f, u.y + u.s * (0.30f + 0.15f * i), u.s * 0.18f, u.s * 0.04f, 0.5f, 0.4f, 0.3f, 1.f);
                rect(u.x + u.s * 0.55f, u.y + u.s * (0.30f + 0.15f * i), u.s * 0.18f, u.s * 0.04f, 0.5f, 0.4f, 0.3f, 1.f);
            }
            if (int cnt = craftableCount()) {  // grüne Marke: so viele Rezepte sind mit dem aktuellen Inventar baubar
                char nb[16];
                std::snprintf(nb, sizeof nb, "%d", std::min(cnt, 99));
                const float r = u.s * 0.27f, bx2 = u.x + u.s - r * 0.55f, by2 = u.y + r * 0.55f;
                circle(bx2, by2, r * 1.08f, 0.05f, 0.25f, 0.08f, 1.f);
                circle(bx2, by2, r, 0.16f, 0.68f, 0.27f, 1.f);
                const float tpx = std::max(1.f, std::floor(r * 0.19f));
                drawTextC(nb, bx2, by2 - 3.5f * tpx, tpx, 1.f, 0.96f, 0.91f, 1.f);
            }
            continue;
        }
        if (u.kind == 9 || u.kind == 12) {  // Rucksack öffnen (Pfeil nach rechts) / zurück zum Inventar (derselbe Pfeil gespiegelt)
            slotBox(u.x, u.y, u.s, false, true);
            const float th = u.s * 0.10f, cy = u.y + u.s * 0.5f;
            const float sg = u.kind == 9 ? -1.f : 1.f;           // Spiegelung um die Knopfmitte
            auto X = [&](float f) { return u.x + u.s * (0.5f + sg * (f - 0.5f)); };
            const float s0 = std::min(X(0.25f), X(0.77f));
            rect(s0, cy - th * 0.5f, u.s * 0.52f, th, 1.f, 0.96f, 0.91f, 1.f);
            line(X(0.25f), cy, X(0.46f), cy - u.s * 0.21f, th, 1.f, 0.96f, 0.91f, 1.f);
            line(X(0.25f), cy, X(0.46f), cy + u.s * 0.21f, th, 1.f, 0.96f, 0.91f, 1.f);
            continue;
        }
        if (u.kind == 10 || u.kind == 11) {  // Rucksack: Pfeil hinauf (alles hinein) bzw. hinunter (alles heraus)
            slotBox(u.x, u.y, u.s, false, true);
            const float c = u.s * 0.5f, a = u.s * 0.22f, th = u.s * 0.09f;
            const bool up = u.kind == 10;
            rect(u.x + c - th * 0.5f, u.y + u.s * (up ? 0.35f : 0.2f), th, u.s * 0.45f, 1.f, 0.96f, 0.91f, 1.f);
            const float tipY = up ? u.y + u.s * 0.26f : u.y + u.s * 0.74f, baseY = up ? u.y + u.s * 0.50f : u.y + u.s * 0.50f;
            line(u.x + c - a, baseY, u.x + c, tipY, th, 1.f, 0.96f, 0.91f, 1.f);
            line(u.x + c + a, baseY, u.x + c, tipY, th, 1.f, 0.96f, 0.91f, 1.f);
            continue;
        }
        if (u.kind == 13 || u.kind == 14 || u.kind == 15) {  // ab 1.58 Truhe sortieren (ab 1.67 auch Rucksack und Inventar): drei Balken, von lang nach kurz
            slotBox(u.x, u.y, u.s, false, true);
            const float th = u.s * 0.09f;
            for (int k = 0; k < 3; ++k)
                rect(u.x + u.s * 0.22f, u.y + u.s * (0.28f + 0.20f * k), u.s * (0.56f - 0.15f * k), th, 1.f, 0.96f, 0.91f, 1.f);
            continue;
        }
        if (u.kind == 17) {  // ab 1.95 Favoritenmodus: Stern (gelb hinterlegt, solange der Modus an ist)
            slotBox(u.x, u.y, u.s, false, true);
            if (favMode) rect(u.x + u.s * 0.08f, u.y + u.s * 0.08f, u.s * 0.84f, u.s * 0.84f, 0.55f, 0.45f, 0.10f, 0.85f);
            drawStar(u.x + u.s * 0.5f, u.y + u.s * 0.52f, u.s * 0.32f, 1.f, 0.85f, 0.25f);
            continue;
        }
        if (u.kind == 16) {  // ab 1.80 Schnellstapeln: Pfeil nach oben auf einen Stapel aus zwei Feldern (Gleiches zu Gleichem)
            slotBox(u.x, u.y, u.s, false, true);
            const float th = u.s * 0.08f, ax = u.x + u.s * 0.33f, a = u.s * 0.15f;
            rect(ax - th * 0.5f, u.y + u.s * 0.34f, th, u.s * 0.42f, 1.f, 0.96f, 0.91f, 1.f);
            line(ax - a, u.y + u.s * 0.42f, ax, u.y + u.s * 0.24f, th, 1.f, 0.96f, 0.91f, 1.f);
            line(ax + a, u.y + u.s * 0.42f, ax, u.y + u.s * 0.24f, th, 1.f, 0.96f, 0.91f, 1.f);
            const float bx = u.x + u.s * 0.55f, bw = u.s * 0.22f;
            for (int k = 0; k < 2; ++k) {
                const float by = u.y + u.s * (0.26f + 0.26f * k);
                rect(bx, by, bw, bw, 1.f, 0.96f, 0.91f, 1.f);
                rect(bx + th, by + th, bw - 2 * th, bw - 2 * th, 0.45f, 0.62f, 0.85f, 1.f);
            }
            continue;
        }
        if (u.kind == 8) {  // Grabstein: alles nehmen (Pfeil nach unten ins Inventar)
            slotBox(u.x, u.y, u.s, false, true);
            const float c = u.s * 0.5f, a = u.s * 0.22f, th = u.s * 0.09f;
            rect(u.x + c - th * 0.5f, u.y + u.s * 0.2f, th, u.s * 0.45f, 1.f, 0.96f, 0.91f, 1.f);
            line(u.x + c - a, u.y + u.s * 0.48f, u.x + c, u.y + u.s * 0.72f, th, 1.f, 0.96f, 0.91f, 1.f);
            line(u.x + c + a, u.y + u.s * 0.48f, u.x + c, u.y + u.s * 0.72f, th, 1.f, 0.96f, 0.91f, 1.f);
            continue;
        }
        if (u.kind == 4) {  // Mülleimer: Stapel aus der Hand löschen
            float c = u.s * 0.5f, d = u.s * 0.2f, th = u.s * 0.08f;
            slotBox(u.x, u.y, u.s);
            line(u.x + c - d, u.y + c - d, u.x + c + d, u.y + c + d, th, 1, 1, 1, 0.9f);
            line(u.x + c - d, u.y + c + d, u.x + c + d, u.y + c - d, th, 1, 1, 1, 0.9f);
            continue;
        }
        bool hot = u.st >= &inv.slots[0] && u.st < &inv.slots[HOTBAR_N];
        (void)b;
        if (u.kind == 2 || u.kind == 3) uiBox(u.x - 4 * uiPx(), u.y - 4 * uiPx(), u.s + 8 * uiPx(), u.s + 8 * uiPx(), UB_ACC);  // Ausgabeplatz
        slotBox(u.x, u.y, u.s, hot && int(u.st - &inv.slots[0]) == selected);
        if (u.kind == 7 && u.st->empty() && !isAccSlot(u.st)) {  // leerer Rüstungs-/Zweithandplatz: blasses Symbol zeigt, was hineingehört (ab 1.96 Accessoire-Plätze bleiben leer)
            texRect(u.x + u.s * 0.14f, u.y + u.s * 0.14f, u.s * 0.72f, u.s * 0.72f,
                    u.st == &inv.offhand ? int(TILE_TORCH) : (u.st == &inv.backpack ? itemTile(BACKPACK) : itemTile(uint8_t(IRON_HELMET + int(u.st - inv.armor)))));
            rect(u.x, u.y, u.s, u.s, 0.224f, 0.180f, 0.333f, 0.60f);  // blass, wie in der Vorlage
        }
        drawStack(*u.st, u.x, u.y, u.s);
        if (const int fi = invIndex(u.st); fi >= 0 && inv.fav[fi] && !u.st->empty())  // ab 1.95 Favorit: kleiner Stern oben links
            drawStar(u.x + u.s * 0.17f, u.y + u.s * 0.17f, u.s * 0.13f, 1.f, 0.85f, 0.25f);
        if (favMode && invIndex(u.st) >= 0 && !u.st->empty()) rect(u.x, u.y, u.s, u.s, 1.f, 0.85f, 0.25f, 0.10f);  // Modus an: Plätze leicht gelb
        if (!inv.held.empty() && (u.kind <= 1 || (u.kind == 7 && fitsArmorSlot(inv.held, *u.st))) && invTouchActive() &&  // Platz unter dem Finger leuchtet als Ablageziel auf
            invX >= u.x && invX <= u.x + u.s && invY >= u.y && invY <= u.y + u.s)
            rect(u.x, u.y, u.s, u.s, 1.f, 0.9f, 0.2f, 0.35f);
    }
    if (screenMode == 0 && nightVisionT > 0.f)  // ab 1.75: so lange hält die Nachtsicht noch (rechts neben dem Platz der Spinnenkette, ab 1.89 der Schwefelkette)
        for (const auto& u : uiSlots)
            if (u.st == &inv.acc[6]) {  // ab 1.95 rechts neben dem dritten Platz der zweiten Accessoire-Spalte
                const float is = u.s * 0.62f, ix = u.x + u.s * 1.25f, iy = u.y + (u.s - is) * 0.5f;
                texRect(ix, iy, is, is, itemTile(XITEM, XI_MUSHROOM));
                char t[16];
                const int sec = int(std::ceil(nightVisionT));
                std::snprintf(t, sizeof t, "%d:%02d", sec / 60, sec % 60);
                const float tp = std::max(2.f, std::floor(u.s * 0.07f));
                drawText(t, ix + is + u.s * 0.10f, iy + (is - 7.f * tp) * 0.5f, tp, 0.86f, 0.70f, 1.f, 1.f);
                drawText("NACHTSICHT", ix, iy + is + u.s * 0.05f, std::max(2.f, std::floor(tp * 0.6f)), 0.75f, 0.68f, 0.85f, 1.f);
            }
    if (screenMode == 0 && soupT > 0.f) {  // ab 1.78: so lange wirkt die Gemüsesuppe noch (oben neben dem Helm, die Nachtsicht bleibt bei der Spinnenkette)
        float helmY = -1.f;
        for (const auto& u : uiSlots) if (u.st == &inv.armor[0]) helmY = u.y;
        for (const auto& u : uiSlots)
            if (u.st == &inv.acc[4]) {  // ab 1.95 rechts neben dem obersten Platz der zweiten Accessoire-Spalte
                const float is = u.s * 0.62f, ix = u.x + u.s * 1.25f, iy = (helmY >= 0.f ? helmY : u.y) + (u.s - is) * 0.5f;
                texRect(ix, iy, is, is, TILE_SOUP);
                char t[16];
                const int sec = int(std::ceil(soupT));
                std::snprintf(t, sizeof t, "%d:%02d", sec / 60, sec % 60);
                const float tp = std::max(2.f, std::floor(u.s * 0.07f));
                drawText(t, ix + is + u.s * 0.10f, iy + (is - 7.f * tp) * 0.5f, tp, 1.f, 0.82f, 0.45f, 1.f);
                drawText("STAERKER UND SCHNELLER", ix, iy + is + u.s * 0.05f, std::max(2.f, std::floor(tp * 0.6f)), 0.92f, 0.78f, 0.55f, 1.f);
            }
    }
    if (screenMode != 3 && screenMode != 6 && screenMode != 7 && screenMode != 8 && screenMode != 0 && screenMode != 1) {  // Pfeil zwischen Zutaten und Ergebnis (ab 1.71 nur Ofen und Amboss)
    float s = H * 0.088f, th = s * 0.14f, ay = arrowY + s * 0.5f - th * 0.5f;
    float prog = 0.f;
    if (screenMode == 2) {
        const Furnace& f = curFurnace();
        prog = std::min(1.f, f.cook / (polyOpen ? POLY_TIME : 10.f));
        float fh = f.burn > 0.f ? s * 0.8f * (f.burn / f.burnMax) : 0.f;
        slotBox(flameX, flameY, flameS);
        if (fh > 0.f) rect(flameX + flameS * 0.2f, flameY + flameS * 0.9f - fh, flameS * 0.6f, fh, 1.0f, 0.55f, 0.1f, 1.f);
        else rect(flameX + flameS * 0.2f, flameY + flameS * 0.7f, flameS * 0.6f, flameS * 0.2f, 0.4f, 0.4f, 0.42f, 1.f);
    }
    float shaft = arrowW * 0.7f;
    rect(arrowX, ay, shaft, th, 0.79f, 0.75f, 0.88f, 1.f);
    if (prog > 0.f) rect(arrowX, ay, shaft * prog, th, 1.f, 0.85f, 0.3f, 1.f);
    for (int i = 0; i < 4; ++i)  // Pfeilspitze
        rect(arrowX + shaft + i * arrowW * 0.075f, ay + th * 0.5f - (th * (2.2f - i * 0.5f)) * 0.5f, arrowW * 0.075f, th * (2.2f - i * 0.5f), 0.79f, 0.75f, 0.88f, 1.f);
    }
    if (screenMode == 2 && (polyOpen || crushOpen)) {  // ab 1.73 Polymerisator (ab 1.76 auch Zerkleinerer): Name und was er macht, über dem Eingang
        float ax = 0, ay = 0, s = H * 0.088f;
        for (auto& u : uiSlots) if (u.st == &curFurnace().in) { ax = u.x; ay = u.y; s = u.s; }
        const char* h1 = crushOpen ? "ZERKLEINERER" : "POLYMERISATOR";
        const char* h2 = crushOpen ? "STEIN ZU KIES, KIES ZU SAND" : "ERDOEL UND KOHLE ODER WALFETT: 16 GRANULAT";
        const float wdt = s * 4.2f, cx = ax + s * 0.5f;
        const float p1 = fitPx(h1, wdt, std::floor(H * 0.0058f)), p2 = fitPx(h2, wdt, std::floor(H * 0.0042f));
        drawTextShadowC(h1, cx, ay - s * 0.95f, p1, 0.79f, 0.75f, 0.88f);
        drawTextShadowC(h2, cx, ay - s * 0.95f + 7 * p1 + p1 * 3, p2, 0.79f, 0.75f, 0.88f);
    }
    if (clockT < bagHintUntil && screenMode == 0) {  // Rucksack mit Inhalt lässt sich nicht abnehmen
        const char* h = "RUCKSACK ERST LEEREN";
        const float hp2 = fitPx(h, W * 0.6f, std::floor(H * 0.007f));
        drawTextShadowC(h, W * 0.5f, H * 0.06f, hp2, 1.f, 0.85f, 0.4f);
    }
    if (screenMode == 8) {  // Recycler: Überschrift, Fortschritt, blasse Kohle im leeren Brennstoff-Platz
        const Recycler& r = recyclers[recyclerKey];
        for (auto& u : uiSlots)
            if (u.st == &r.fuel && r.fuel.empty()) {
                texRect(u.x + u.s * 0.14f, u.y + u.s * 0.14f, u.s * 0.72f, u.s * 0.72f, itemTile(COAL));
                rect(u.x, u.y, u.s, u.s, 0.224f, 0.180f, 0.333f, 0.60f);
            }
        rect(recBarX, recBarY, recBarW, recBarH, 0.20f, 0.20f, 0.24f, 1.f);
        if (r.busy()) {
            rect(recBarX, recBarY, recBarW * std::min(1.f, r.work / RECYCLE_TIME), recBarH, 0.25f, 0.80f, 0.78f, 1.f);
            for (auto& u : uiSlots)  // der Gegenstand, der gerade zerlegt wird, ist umrandet
                if (u.st == &r.in[r.job]) {
                    const float b = 2 * uiPx();
                    rect(u.x - b, u.y - b, u.s + 2 * b, b, 0.25f, 0.80f, 0.78f, 1.f);
                    rect(u.x - b, u.y + u.s, u.s + 2 * b, b, 0.25f, 0.80f, 0.78f, 1.f);
                    rect(u.x - b, u.y, b, u.s, 0.25f, 0.80f, 0.78f, 1.f);
                    rect(u.x + u.s, u.y, b, u.s, 0.25f, 0.80f, 0.78f, 1.f);
                }
        }
        const char* h = "RECYCLER";
        float ax = 0, ay = 0;
        for (auto& u : uiSlots) if (u.st == &r.in[0]) { ax = u.x; ay = u.y; }
        const float hp2 = std::floor(H * 0.006f);
        drawTextShadowC(h, ax + (uiSlots.empty() ? 0.f : uiSlots[0].s * 4.f), ay - hp2 * 10.f, hp2, 0.79f, 0.75f, 0.88f);
    }
    if (screenMode == 7) {  // Überschrift des Rucksacks
        const char* h = "RUCKSACK";
        float ax = 0, ay = 0;
        for (auto& u : uiSlots) if (u.st == &inv.bag[0]) { ax = u.x; ay = u.y; }
        const float hp2 = std::floor(H * 0.006f);
        drawTextShadowC(h, ax + (uiSlots.empty() ? 0.f : uiSlots[0].s * 4.f), ay - hp2 * 10.f, hp2, 0.79f, 0.75f, 0.88f);
    }
    drawPadSlotSelection();  // Controller: gelber Rahmen um das gewählte Feld
    if (!inv.held.empty()) {  // der Stapel in der Hand folgt dem Finger (wie ein Mauszeiger)
        float hs = uiSlots.empty() ? H * 0.088f : uiSlots[0].s;
        drawStack(inv.held, invX - hs * 0.5f, invY - hs * 0.85f, hs);
        // Name des Gegenstands mittig über dem Inventar
        std::string nmS = lang::tr(stackName(inv.held));
        {
            ArmorInfo ai;
            static const char* EX[3] = {" +FEUEROPAL", " +GLASIT", " +FROSTIUM"};
            if (armorInfo(inv.held.type, ai))
                for (int k = 0; k < 3; ++k) if (armorExtra(inv.held.dmg) & (1 << k)) nmS += lang::tr(EX[k]);
            if (isSword(inv.held.type) && swordPoison(inv.held.dmg) > 0) nmS += std::string(lang::tr(" +GIFT ")) + std::to_string(swordPoison(inv.held.dmg));
        }
        drawItemLabel(nmS.c_str(), panel[1], effectText(inv.held));
    }
}

// ab 1.95 fünfzackiger Stern (Favoriten), mit dunklem Rand
void Game::drawStar(float cx, float cy, float r, float cr, float cg, float cb) {
    for (int pass = 0; pass < 2; ++pass) {
        const float rr = pass == 0 ? r * 1.28f : r, ri = rr * 0.45f;
        const float R = pass == 0 ? 0.08f : cr, G = pass == 0 ? 0.07f : cg, B = pass == 0 ? 0.05f : cb;
        for (int k = 0; k < 5; ++k) {
            const float a0 = -1.5707963f + k * 1.2566371f, a1 = a0 + 0.6283185f, am = a0 - 0.6283185f;
            const float ox = cx + std::cos(a0) * rr, oy = cy + std::sin(a0) * rr;
            triangle(cx, cy, cx + std::cos(am) * ri, cy + std::sin(am) * ri, ox, oy, R, G, B, 1.f);
            triangle(cx, cy, ox, oy, cx + std::cos(a1) * ri, cy + std::sin(a1) * ri, R, G, B, 1.f);
        }
    }
}

// Zeile unter dem Namen: ab 1.95 bei Ketten und Accessoires die Wirkung aus accessoryDefs() in der eingestellten Sprache
const char* Game::effectText(const Stack& s) {
    if (const AccDef* a = accDef(s)) return lang::current() == lang::EN ? a->en : a->de;
    return armorEffectText(s.type);
}

// ab 1.56: Sonderwirkung einer Rüstung aus Edelstein (Zeile unter dem Namen)
const char* Game::armorEffectText(uint8_t t) {
    if (t == FIRE_WAND) return "70 SCHADEN, SETZT 3 SEKUNDEN IN BRAND";
    if (t == FROST_WAND) return "70 SCHADEN, VERLANGSAMT 3 SEKUNDEN";
    if (t == BOLT_WAND) return "70 SCHADEN, LAEHMT 3 SEKUNDEN";
    if (t == GLOWSTICK) return "WERFEN: LEUCHTET 5 MINUTEN";
    ArmorInfo ai;
    if (!armorInfo(t, ai)) return nullptr;
    switch (ai.tier) {
        case 2: return "VOLLES SET: IMMUN GEGEN LAVA UND FEUER";
        case 3: return "VOLLES SET: 30 PROZENT SCHNELLER";
        case 4: return "VOLLES SET: KEIN FALLSCHADEN";
        case 5: return "UNZERSTOERBAR - VOLLES SET HAT ALLE WIRKUNGEN";
        case ARMOR_RUBY: return "VOLLES SET: GEGNER UND TIERE KOENNEN DIR NICHT SCHADEN";
        case ARMOR_AZURITE: return "VOLLES SET: UNTER WASSER ATMEN";
        case ARMOR_VOLTARITE: return "VOLLES SET: GLEITEN - SPRUNG IN DER LUFT HALTEN";
        default: return nullptr;
    }
}

// Name eines Gegenstands mittig über dem Inventar bzw. dem Rezeptbuch (panelTop = Oberkante des Rahmens)
void Game::drawItemLabel(const char* nm, float panelTop, const char* sub) {
    const float np = fitPx(nm, W * 0.8f, std::max(2.f, std::floor(H * 0.0072f)));
    float tw = textW(nm, np), th = 7.f * np;
    const float pad = np * 3.f;
    const char* st = sub ? lang::tr(sub) : nullptr;  // ab 1.56 zweite, kleinere Zeile (Sonderwirkung)
    const float sp = st ? fitPx(st, W * 0.8f, std::max(2.f, std::floor(H * 0.0045f))) : 0.f;
    if (st) { tw = std::max(tw, textW(st, sp)); th += 7.f * sp + pad; }
    const float ny = std::max(H * 0.01f, panelTop - th - pad * 2.f - H * 0.012f);
    uiBox(W * 0.5f - tw * 0.5f - pad, ny - pad, tw + 2.f * pad, th + 2.f * pad, UB_PANEL);
    drawTextShadowC(nm, W * 0.5f, ny, np, 1.f, 0.96f, 0.91f);
    if (st) drawTextShadowC(st, W * 0.5f, ny + 7.f * np + pad, sp, 0.65f, 0.95f, 1.f);
}

void Game::drawSoundButton() {
    float cx = sndX(), cy = sndY(), r = bagR();
    grayButton(cx, cy, r, false);
    rect(cx - r * 0.52f, cy - r * 0.18f, r * 0.28f, r * 0.36f, 1, 1, 1, 0.9f);   // Lautsprecher
    rect(cx - r * 0.26f, cy - r * 0.34f, r * 0.18f, r * 0.68f, 1, 1, 1, 0.9f);
    if (soundOn) {
        rect(cx + r * 0.10f, cy - r * 0.16f, r * 0.08f, r * 0.32f, 1, 1, 1, 0.9f);  // Schallwellen
        rect(cx + r * 0.28f, cy - r * 0.30f, r * 0.08f, r * 0.60f, 1, 1, 1, 0.9f);
    } else {
        line(cx - r * 0.55f, cy + r * 0.55f, cx + r * 0.55f, cy - r * 0.55f, r * 0.14f, 1.f, 1.f, 1.f, 1.f);
    }
}

void Game::drawFps() {
    ++fpsFrames;
    const double t = now();
    if (fpsT0 <= 0.0) fpsT0 = t;
    if (t - fpsT0 >= 0.5) { fpsShown = float(fpsFrames / (t - fpsT0)); fpsFrames = 0; fpsT0 = t; }
    char buf[24];
    std::snprintf(buf, sizeof buf, "%d FPS", int(fpsShown + 0.5f));
    const float px = std::max(1.f, std::floor(H * 0.0060f));
    const float tw = textW(buf, px), x = (W - tw) * 0.5f, y = H * 0.025f + (showClock ? 11.f * px : 0.f);  // oben in der Mitte (ab 1.67 unter der Uhr)
    rect(x - px * 2, y - px * 2, tw + px * 4, 7 * px + px * 4, 0, 0, 0, 0.35f);
    const float ok = std::min(1.f, fpsShown / 50.f);
    drawText(buf, x, y, px, 1.f - 0.4f * ok, 0.6f + 0.4f * ok, 0.6f, 1.f);
}

void Game::gpuTimerBegin() {
#ifdef DVH_DEV
    if (!showPerf && !devB.on) { gpuT.open = -1; return; }  // (Entwickler-Build: auch während einer Messung)
#else
    if (!showPerf) { gpuT.open = -1; return; }
#endif
    if (gpuT.state == 0) {
        const char* ext = (const char*)glGetString(GL_EXTENSIONS);
        gpuT.get64 = (ext && std::strstr(ext, "GL_EXT_disjoint_timer_query")) ? (PfnGetQueryObjectui64v)eglGetProcAddress("glGetQueryObjectui64vEXT") : nullptr;
        gpuT.state = gpuT.get64 ? 1 : 2;
        if (gpuT.state == 1) glGenQueries(4, gpuT.q);
    }
    if (gpuT.state != 1) return;
    // fertige Messungen abholen
    GLint disjoint = 0;
    glGetIntegerv(GL_GPU_DISJOINT_X, &disjoint);  // (Takt gesprungen: Ergebnisse unbrauchbar)
    for (int i = 0; i < 4; ++i) {
        if (!gpuT.busy[i]) continue;
        GLuint avail = 0;
        glGetQueryObjectuiv(gpuT.q[i], GL_QUERY_RESULT_AVAILABLE_X, &avail);
        if (!avail) continue;
        uint64_t ns = 0;
        gpuT.get64(gpuT.q[i], GL_QUERY_RESULT_X, &ns);
        gpuT.busy[i] = false;
        if (!disjoint) { gpuT.sumMs += double(ns) * 1e-6; ++gpuT.n; }
    }
    const double t = now();
    if (gpuT.t0 <= 0.0) gpuT.t0 = t;
    if (t - gpuT.t0 >= 0.5) { if (gpuT.n > 0) gpuT.ms = float(gpuT.sumMs / gpuT.n); gpuT.sumMs = 0.0; gpuT.n = 0; gpuT.t0 = t; }
    // neue Messung, wenn ein Platz frei ist
    const int i = gpuT.next;
    if (gpuT.busy[i]) { gpuT.open = -1; return; }
    glBeginQuery(GL_TIME_ELAPSED_X, gpuT.q[i]);
    gpuT.open = i;
}

void Game::gpuTimerEnd() {
    if (gpuT.open < 0) return;
    glEndQuery(GL_TIME_ELAPSED_X);
    gpuT.busy[gpuT.open] = true;
    gpuT.next = (gpuT.open + 1) % 4;
    gpuT.open = -1;
}

long Game::readRssMb() {
#if defined(DVH_MAC)
    return dvhMacRssMb();  // ab 2.27 (kein /proc)
#endif
    long pages = 0, rss = 0;
    if (FILE* f = std::fopen("/proc/self/statm", "r")) { if (std::fscanf(f, "%ld %ld", &pages, &rss) != 2) rss = 0; std::fclose(f); }
    return rss * long(sysconf(_SC_PAGESIZE)) / (1024L * 1024L);
}

void Game::perfAdd(double frameDt, double upd, double str, double ren) {
    if (frameDt > 0.0 && frameDt < 2.0) { perf.sumDt += frameDt; perf.maxDt = std::max(perf.maxDt, frameDt); }
    perf.sumUpd += upd; perf.sumStr += str; perf.sumRen += ren; perf.sumLod += perfLodAcc; perfLodAcc = 0.0; ++perf.n;
    const double t = now();
    if (perf.t0 <= 0.0) perf.t0 = t;
    if (t - perf.t0 >= 0.5 && perf.n > 0) {
        const double k = 1000.0 / perf.n;
        perf.fps = float(perf.n / (t - perf.t0));
        perf.avgMs = float(perf.sumDt * k); perf.maxMs = float(perf.maxDt * 1000.0);
        perf.updMs = float(perf.sumUpd * k); perf.strMs = float(perf.sumStr * k); perf.renMs = float(perf.sumRen * k); perf.lodMs = float(perf.sumLod * k);
        if (showPerf) perf.rssMb = readRssMb();
        perf.t0 = t; perf.sumDt = perf.maxDt = perf.sumUpd = perf.sumStr = perf.sumRen = perf.sumLod = 0.0; perf.n = 0;
    }
}

long Game::memTotalMb() {
    static long mb = -1;
    if (mb >= 0) return mb;
    mb = 0;
#if defined(DVH_MAC)
    mb = dvhMacMemTotalMb();  // ab 2.27 (kein /proc)
    return mb;
#endif
    if (FILE* f = std::fopen("/proc/meminfo", "r")) {
        char line[128];
        while (std::fgets(line, sizeof line, f)) { long kb = 0; if (std::sscanf(line, "MemTotal: %ld kB", &kb) == 1) { mb = kb / 1024; break; } }
        std::fclose(f);
    }
    return mb;
}

// Wärme (Android 11+): 0 normal, 1 leicht, 2 mittel, 3 stark gedrosselt ... ; -1 unbekannt. Über dlsym, damit ältere Geräte starten.
int Game::thermalStatus() {
    using Acq = void* (*)(); using Get = int (*)(void*);
    static Get get = nullptr; static void* mgr = nullptr; static bool tried = false;
    if (!tried) {
        tried = true;
        if (void* lib = dlopen("libandroid.so", RTLD_NOW)) {
            Acq acq = reinterpret_cast<Acq>(dlsym(lib, "AThermal_acquireManager"));
            get = reinterpret_cast<Get>(dlsym(lib, "AThermal_getCurrentThermalStatus"));
            if (acq && get) mgr = acq(); else get = nullptr;
        }
    }
    return get && mgr ? get(mgr) : -1;
}

int Game::perfLoadPct() const {
    const float budget = 1000.f / targetFps();
    float l = (perf.updMs + perf.strMs + perf.renMs) / budget;
    if (perf.fps > 0.f && perf.fps < targetFps() * 0.9f) l = std::max(l, perf.avgMs / budget);
    return int(std::lround(std::min(1.f, std::max(0.f, l)) * 100.f));
}

float Game::perfTop() const {  // unter den Koordinaten, wenn sie angezeigt werden
    const float cpx = std::max(1.f, std::floor(H * 0.0060f));
    const float cy = bagY() - 3.5f * cpx;
    return showCoords ? cy + 11.f * cpx + std::max(2.f, std::floor(H * 0.008f)) : cy;
}

void Game::drawPerf() {
    static const float AMP[3][3] = {{0.45f, 0.86f, 0.35f}, {1.f, 0.76f, 0.20f}, {1.f, 0.36f, 0.30f}};
    const bool en = lang::current() == lang::EN;
    const float px = std::max(1.f, std::floor(H * 0.0050f));
    const float x = H * 0.03f, y = perfTop(), pad = 2.f * px;
    const int load = perfLoadPct(), ram = perfRamPct(), lf = fpsLevel(), ll = pctLevel(load, 70, 90), lr = pctLevel(ram, 25, 40);
    auto dot = [&](float dx, float dy, int lv) { rect(dx, dy + px, 5.f * px, 5.f * px, AMP[lv][0], AMP[lv][1], AMP[lv][2], 1.f); };
    if (!perfOpen) {  // eine Zeile: Punkt + Wert, dreimal
        char a[24], b[32], c[24];
        std::snprintf(a, sizeof a, "%d FPS", int(perf.fps + 0.5f));
        std::snprintf(b, sizeof b, kMac ? "MAC %d %%" : kTouchUi ? (en ? "PHONE %d %%" : "HANDY %d %%") : (en ? "CONSOLE %d %%" : "KONSOLE %d %%"), load);  // ab 2.18 Xbox, ab 2.27 Mac
        std::snprintf(c, sizeof c, "RAM %d %%", ram);
        const char* T[3] = {a, b, c}; const int L[3] = {lf, ll, lr};
        float w = 0.f; for (const char* t : T) w += 7.f * px + textW(t, px); w += 2.f * 9.f * px;
        perfBox[0] = x - pad; perfBox[1] = y - pad; perfBox[2] = w + 2.f * pad; perfBox[3] = 7.f * px + 2.f * pad;
        rect(perfBox[0], perfBox[1], perfBox[2], perfBox[3], 0, 0, 0, 0.35f);
        float cx = x;
        for (int i = 0; i < 3; ++i) {
            dot(cx, y, L[i]); cx += 7.f * px;
            drawText(T[i], cx, y, px, 1.f, 0.96f, 0.91f, 1.f); cx += textW(T[i], px) + 9.f * px;
        }
        return;
    }
    // aufgeklappt: drei Zeilen mit Erklärung, darunter ein Tipp (gelb), wenn es eng wird
    char l0[48], l1[48], l2[64], l3[48] = "";
    std::snprintf(l0, sizeof l0, en ? "FRAMES PER SECOND: %d" : "BILDER PRO SEKUNDE: %d", int(perf.fps + 0.5f));
    std::snprintf(l1, sizeof l1, kMac ? (en ? "MAC LOAD: %d %%" : "MAC-AUSLASTUNG: %d %%") : kTouchUi ? (en ? "PHONE LOAD: %d %%" : "HANDY-AUSLASTUNG: %d %%") : (en ? "CONSOLE LOAD: %d %%" : "AUSLASTUNG: %d %%"), load);
    const long tot = memTotalMb();
    const int gb10 = int(std::lround(double(tot) / 102.4));
    if (tot > 0) std::snprintf(l2, sizeof l2, en ? "MEMORY: %ld MB OF %d.%d GB" : "SPEICHER: %ld MB VON %d,%d GB", perf.rssMb, gb10 / 10, gb10 % 10);
    else std::snprintf(l2, sizeof l2, en ? "MEMORY: %ld MB" : "SPEICHER: %ld MB", perf.rssMb);
    const int th = thermalStatus();
    if (th >= 2 && kTouchUi) std::snprintf(l3, sizeof l3, "%s", en ? "PHONE IS GETTING WARM" : "HANDY WIRD WARM");
    else if ((ll == 2 || lf == 2) && viewR > VIEW_MIN) std::snprintf(l3, sizeof l3, "%s", en ? "TIP: LOWER THE VIEW DISTANCE" : "TIPP: SICHTWEITE SENKEN");
    else if (lr == 2) std::snprintf(l3, sizeof l3, "%s", en ? "TIP: LOWER THE VIEW DISTANCE" : "TIPP: SICHTWEITE SENKEN");
    // ab 2.00 Aufteilung der Rechenzeit je Bild (Mittel) und das längste Bild: zeigt, woher eine Spitze kommt
    char l4[96];
    auto ms = [&](float v) { char b[16]; std::snprintf(b, sizeof b, "%.1f", double(v)); if (!en) for (char* c = b; *c; ++c) if (*c == '.') *c = ','; return std::string(b); };
    const float loadMs = std::max(0.f, perf.strMs - perf.lodMs);
    std::snprintf(l4, sizeof l4, en ? "MS: GAME %s  LOADING %s  LOD %s  DRAWING %s  PEAK %d" : "MS: SPIEL %s  LADEN %s  LOD %s  ZEICHNEN %s  SPITZE %d",
                  ms(perf.updMs).c_str(), ms(loadMs).c_str(), ms(perf.lodMs).c_str(), ms(perf.renMs).c_str(), int(perf.maxMs + 0.5f));
    // ab 2.09 Grafikchip: Zeit je Bild, und wer bremst (braucht der Grafikchip länger als der Prozessor, ist er es)
    char l5[96];
    if (gpuT.ms >= 0.f) {
        const float cpuMs = perf.updMs + perf.strMs + perf.renMs;
        const char* who = gpuT.ms > cpuMs * 1.15f ? (en ? "  (GRAPHICS CHIP LIMITS)" : "  (GRAFIKCHIP BREMST)") : (cpuMs > gpuT.ms * 1.15f ? (en ? "  (PROCESSOR LIMITS)" : "  (PROZESSOR BREMST)") : "");
        std::snprintf(l5, sizeof l5, en ? "GRAPHICS CHIP: %s MS PER FRAME%s" : "GRAFIKCHIP: %s MS JE BILD%s", ms(gpuT.ms).c_str(), who);
    } else std::snprintf(l5, sizeof l5, "%s", gpuT.state == 2 ? (en ? "GRAPHICS CHIP: NOT MEASURABLE" : "GRAFIKCHIP: NICHT MESSBAR") : (en ? "GRAPHICS CHIP: ..." : "GRAFIKCHIP: ..."));
    const int L[3] = {lf, ll, lr};
    std::vector<const char*> lines = {l0, l1, l2};
    if (l3[0]) lines.push_back(l3);
    lines.push_back(l4);
    lines.push_back(l5);

    const int n = int(lines.size());
    const float lh = 10.f * px;
    float w = 0.f; for (const char* t : lines) w = std::max(w, 7.f * px + textW(t, px));
    perfBox[0] = x - pad; perfBox[1] = y - pad; perfBox[2] = w + 2.f * pad; perfBox[3] = lh * float(n) - 3.f * px + 2.f * pad;
    rect(perfBox[0], perfBox[1], perfBox[2], perfBox[3], 0, 0, 0, 0.45f);
    for (int i = 0; i < n; ++i) {
        const float yy = y + float(i) * lh;
        if (i < 3) { dot(x, yy, L[i]); drawText(lines[size_t(i)], x + 7.f * px, yy, px, 1.f, 0.96f, 0.91f, 1.f); }
        else if (lines[size_t(i)] == l3) drawText(l3, x + 7.f * px, yy, px, AMP[1][0], AMP[1][1], AMP[1][2], 1.f);
        else drawText(lines[size_t(i)], x + 7.f * px, yy, px, 0.72f, 0.74f, 0.78f, 1.f);
    }
}

// ab 1.67: Weltpunkt -> Bildschirm (false = hinter der Kamera)
bool Game::worldToScreen(float x, float y, float z, float& sx, float& sy) const {
    const float* m = frameMvp;
    const float cx = m[0] * x + m[4] * y + m[8] * z + m[12], cy = m[1] * x + m[5] * y + m[9] * z + m[13];
    const float cw = m[3] * x + m[7] * y + m[11] * z + m[15];
    if (cw <= 0.05f) return false;
    sx = (cx / cw * 0.5f + 0.5f) * W;
    sy = (1.f - (cy / cw * 0.5f + 0.5f)) * H;
    return true;
}

// ab 1.67: Schadenszahlen steigen über dem getroffenen Tier auf und verblassen in einer Sekunde
void Game::drawDmgNums() {
    const float px = std::max(2.f, std::floor(H * 0.0062f));
    for (const DmgNum& d : dmgNums) {
        float sx, sy;
        if (!worldToScreen(d.x, d.y + d.t * 0.8f, d.z, sx, sy)) continue;
        const float dx = d.x - pos.x, dz = d.z - pos.z;
        if (dx * dx + dz * dz > 40.f * 40.f) continue;
        char b[12];
        std::snprintf(b, sizeof b, "%d", d.v);
        const float a = 1.f - d.t, tw = textW(b, px);
        drawText(b, sx - tw * 0.5f + px * 0.6f, sy + px * 0.6f, px, 0.f, 0.f, 0.f, 0.7f * a);
        drawText(b, sx - tw * 0.5f, sy, px, 1.f, 0.88f - 0.3f * d.t, 0.30f, a);
    }
}

// ab 1.67: Uhr oben in der Mitte (Spielzeit: eine Stunde je Minute, Sonnenaufgang 06:00, Sonnenuntergang 22:00)
void Game::drawClock() {
    int h, m;
    daynight::clockOf(worldTime, h, m);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d:%02d", h, m);
    const float px = std::max(1.f, std::floor(H * 0.0060f));
    const float tw = textW(buf, px), x = (W - tw) * 0.5f, y = H * 0.025f;
    rect(x - px * 2, y - px * 2, tw + px * 4, 7 * px + px * 4, 0, 0, 0, 0.35f);
    const bool night = h >= 22 || h < 6;
    drawText(buf, x, y, px, night ? 0.70f : 1.f, night ? 0.78f : 0.95f, night ? 1.f : 0.75f, 1.f);
}

void Game::drawCoords() {
    char buf[64];
    std::snprintf(buf, sizeof buf, "X: %d  Y: %d  Z: %d",
                  shownX((int)std::floor(pos.x)), (int)std::floor(pos.y), shownZ((int)std::floor(pos.x), (int)std::floor(pos.z)));
    const float px = std::max(1.f, std::floor(H * 0.0060f));
    const float x = H * 0.03f, y = bagY() - 3.5f * px;
    rect(x - px * 2, y - px * 2, textW(buf, px) + px * 4, 7 * px + px * 4, 0, 0, 0, 0.35f);
    drawText(buf, x, y, px, 1.f, 0.96f, 0.91f, 1.f);
}

// ab 1.61: Knopf für die Außenperspektive: Feld wie der Inventar-Knopf mit einem kleinen Pixel-Auge (Ich-Sicht) bzw. einer Figur
void Game::drawCameraButton() {
    const float r = bagR() * 0.95f, x = camBtnX() - r, y = bagY() - r, sz = 2 * r;
    const bool thirdPerson = thirdPersonOn();
    panelBox(x, y, sz, sz, thirdPerson ? 0.95f : 0.65f);
    if (thirdPerson) rect(x - 2 * uiPx(), y - 2 * uiPx(), sz + 4 * uiPx(), 2 * uiPx(), 0.79f, 0.75f, 0.88f, 1.f);
    static const char* EYE[9] = {"...........", "...#####...", "..#.....#..", ".#..###..#.", "#..#####..#", ".#..###..#.", "..#.....#..", "...#####...", "..........."};
    static const char* FIG[9] = {"....###....", "....###....", "....###....", "..#######..", "..#.###.#..", "..#.###.#..", "....#.#....", "....#.#....", "....#.#...."};
    static const char* FACE[9] = {"..#######..", ".#.......#.", ".#.##.##.#.", ".#.##.##.#.", ".#.......#.", ".#..###..#.", ".#.......#.", "..#######..", "..........."};
    const char** G = camMode == 2 ? FACE : thirdPerson ? FIG : EYE;  // ab 1.62: Gesicht für die Sicht von vorn
    const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = camBtnX() - p * 5.5f, gy = bagY() - p * 4.5f;
    for (int j = 0; j < 9; ++j)
        for (int i = 0; i < 11; ++i)
            if (G[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.79f, 0.75f, 0.88f, thirdPerson ? 1.f : 0.85f);
}

// ab 1.72: Handbuch-Knopf (nur bei geöffnetem Inventar): Feld wie der Perspektive-Knopf mit einem kleinen, aufgeschlagenen Buch
void Game::drawHandbookButton() {
    const float r = bagR() * 0.95f, x = hbBtnX() - r, y = bagY() - r, sz = 2 * r;
    panelBox(x, y, sz, sz, 0.65f);
    static const char* BOOK[9] = {"...........", ".###...###.", "#...#.#...#", "#.#.#.#.#.#", "#...#.#...#", "#.#.#.#.#.#", "#...#.#...#", ".####.####.", "....###...."};
    const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = hbBtnX() - p * 5.5f, gy = bagY() - p * 4.5f;
    for (int j = 0; j < 9; ++j)
        for (int i = 0; i < 11; ++i)
            if (BOOK[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.79f, 0.75f, 0.88f, 0.85f);
}

// ab 1.73: Zahnrad-Knopf (nur bei geöffnetem Inventar): öffnet die Einstellungen, der Pfeil führt zurück ins Inventar
void Game::drawOptionsButton() {
    const float r = bagR() * 0.95f, x = optBtnX() - r, y = bagY() - r, sz = 2 * r;
    panelBox(x, y, sz, sz, 0.65f);
    static const char* GEAR[11] = {"....#.#....", "..#.###.#..", ".#########.", "..###.###..", "###.....###", ".##.....##.", "###.....###", "..###.###..", ".#########.", "..#.###.#..", "....#.#...."};
    const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = optBtnX() - p * 5.5f, gy = bagY() - p * 5.5f;
    for (int j = 0; j < 11; ++j)
        for (int i = 0; i < 11; ++i)
            if (GEAR[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.79f, 0.75f, 0.88f, 0.85f);
}

// ab 2.23 Tänze: Knopf mit einer Figur, die die Arme hochwirft (nur bei geöffnetem Inventar), und die Auswahl dahinter
void Game::drawDanceButton() {
    const float r = bagR() * 0.95f, x = danceBtnX() - r, y = bagY() - r, sz = 2 * r;
    panelBox(x, y, sz, sz, danceMenu ? 0.95f : 0.65f);
    static const char* FIG[11] = {"#...###...#", "#...###...#", ".#..###..#.", "..#######..", "....###....", "....###....", "....###....", "...##.##...",
                                  "..##...##..", ".##.....##.", "..........."};
    const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = danceBtnX() - p * 5.5f, gy = bagY() - p * 5.f;
    for (int j = 0; j < 11; ++j)
        for (int i = 0; i < 11; ++i)
            if (FIG[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.79f, 0.75f, 0.88f, danceMenu ? 1.f : 0.85f);
}

void Game::danceMenuRect(int i, float& x, float& y, float& w, float& h) const {  // acht Knöpfe in zwei Spalten, mittig
    w = std::min(W * 0.34f, H * 0.62f); h = H * 0.105f;
    const float gap = H * 0.022f, x0 = (W - (2.f * w + gap)) * 0.5f, y0 = H * 0.27f;
    x = x0 + float(i % 2) * (w + gap); y = y0 + float(i / 2) * (h + gap);
}

void Game::drawDanceMenu() {
    rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.62f);
    const float tp = std::max(2.f, std::floor(H * 0.0066f));
    drawTextShadowC(lang::tr("TAENZE"), W * 0.5f, H * 0.145f, tp, 1.f, 0.96f, 0.91f);
    for (int i = 0; i < dance::COUNT; ++i) {
        float x, y, w, h;
        danceMenuRect(i, x, y, w, h);
        const bool sel = padRecent() && i == danceSel;
        const char* nm = lang::tr(dance::name(i));
        const float p = fitPx(nm, w - H * 0.04f, std::floor(H * 0.0062f));
        uiButton(x, y, w, h, nm, p, sel ? UB_SEL : UB_PANEL);
    }
    const char* hint = lang::tr("BEWEGEN ODER TIPPEN BEENDET DEN TANZ");
    const float hp = fitPx(hint, W * 0.9f, std::max(1.f, std::floor(H * 0.0050f)));
    drawTextShadowC(hint, W * 0.5f, H * 0.80f, hp, 0.79f, 0.75f, 0.88f);
}

void Game::danceMenuTap(float x, float y) {  // ein Tanz: los; daneben: Auswahl schließen
    for (int i = 0; i < dance::COUNT; ++i) {
        float bx, by, bw, bh;
        danceMenuRect(i, bx, by, bw, bh);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) { startDance(i); return; }
    }
    danceMenu = false;
    sfx.playFx(FX_CLICK, 0.4f);
}

// Aussteigen aus dem Ballon: Feld wie der Inventar-Knopf, darin eine Figur, die aus einem Korb nach links unten steigt
// ab 1.62 im Stil der Höhensteuerung (gleicher Rahmen, gleich durchsichtig): Pfeil aus dem Korb heraus
void Game::drawExitButton() {
    static const char* G[16] = {
        ".BBBBBBBBBBBBBB.", "BLLLLLLLLLLLLLLB", "BLDDDDDDDDDDDDLB", "BLDDDDDDDWDDDDLB", "BLDDDDDDDWWDDDLB", "BLDDWWWWWWWWDDLB",
        "BLDDDDDDDWWDDDLB", "BLDDDDDDDWDDDDLB", "BLDDDDDDDDDDDDLB", "BLDWDDDDDDDDWDLB", "BLDWDDDDDDDDWDLB", "BLDWWWWWWWWWWDLB",
        "BLDWWWWWWWWWWDLB", "BLDDDDDDDDDDDDLB", "BLLLLLLLLLLLLLLB", ".BBBBBBBBBBBBBB."};
    const float px = altPx(), w = px * 16.f;
    const float x0 = std::floor(exitBtnX() - w * 0.5f), y0 = std::floor(exitBtnY() - w * 0.5f);
    bool pressed = false;
    for (auto& tc : touches) if (tc.active && dist(tc.x, tc.y, exitBtnX(), exitBtnY()) < w * 0.6f) pressed = true;
    const float a = pressed ? 0.80f : 0.50f;
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const char c = G[y][x];
            if (c == '.') continue;
            float r, g, b;
            if (c == 'B') { r = 0.145f; g = 0.114f; b = 0.216f; }
            else if (c == 'L') { r = 0.357f; g = 0.290f; b = 0.525f; }
            else if (c == 'D') { r = 0.145f; g = 0.114f; b = 0.216f; if (pressed) { r += 0.10f; g += 0.10f; b += 0.12f; } }
            else { const float k = x >= 8 ? 0.80f : 0.92f; r = g = b = k; b += 0.02f; if (pressed) { r = 1.f; g = 0.62f; b = 0.43f; } }
            rect(x0 + x * px, y0 + y * px, px, px, r, g, b, a);
        }
    if (!kTouchUi) drawTextShadowC("B", exitBtnX(), y0 + w + px * 0.6f, std::max(1.f, std::floor(px * 0.34f)), 1.f, 0.95f, 0.85f);  // ab 2.18 Xbox
}

// ab 2.18: auf der Xbox steht vor der Aufschrift die Taste des Controllers (X ESSEN); sonst die Aufschrift wie bisher
const char* Game::padLabel(const char* de, char key) const {
    if (kTouchUi) return de;
    static char buf[64];
    std::snprintf(buf, sizeof buf, "%c %s", key, lang::tr(de));
    return buf;
}

// ab 1.76 Knopf ESSEN (über dem Sprung-Knopf, an der Stelle des Aussteigen-Knopfs): Rahmen wie dieser, darin das Essen,
// darunter die Aufschrift; beim Essen füllt sich der Rand von unten. Satt (Fleisch, Fisch bei vollem Leben) blasser.
void Game::drawEatButton() {
    const float px = altPx(), w = px * 16.f;
    const float x0 = std::floor(eatBtnX() - w * 0.5f), y0 = std::floor(eatBtnY() - w * 0.5f);
    const Stack& s = inv.slots[selected];
    const bool bandage = isBandage(s);  // ab 1.87 Knopf VERBINDEN für den Chitinverband
    const bool useful = bandage ? hp < MAX_HP : eatUseful(s), eating = eatT >= 0.f;
    const float a = eating ? 0.85f : (useful ? 0.60f : 0.32f);
    rect(x0 + px, y0, w - 2 * px, px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + px, y0 + w - px, w - 2 * px, px, 0.145f, 0.114f, 0.216f, a);
    rect(x0, y0 + px, px, w - 2 * px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + w - px, y0 + px, px, w - 2 * px, 0.145f, 0.114f, 0.216f, a);
    rect(x0 + px, y0 + px, w - 2 * px, w - 2 * px, 0.357f, 0.290f, 0.525f, a);
    rect(x0 + 2 * px, y0 + 2 * px, w - 4 * px, w - 4 * px, 0.145f, 0.114f, 0.216f, a);
    if (eating) {  // Fortschritt: von unten gefüllt
        const float p = std::min(1.f, eatT / eatDur()), hh = (w - 4 * px) * p;
        rect(x0 + 2 * px, y0 + w - 2 * px - hh, w - 4 * px, hh, 0.95f, 0.78f, 0.35f, 0.55f);
    }
    const float bounce = eating ? (bandage ? std::sin(eatT * 10.5f) * px * 0.5f : std::sin(eatT * 16.f) * px * 0.6f) : 0.f;
    const float is = w - 5 * px;
    texRect(x0 + 2.5f * px, y0 + 2.5f * px + bounce, is, is, iconTile(s.type, s.dmg), useful || eating ? 1.f : 0.5f);
    const char* lbl = padLabel(bandage ? "VERBINDEN" : "ESSEN", 'X');
    const float tp = std::max(1.f, std::floor(px * 0.34f));
    drawTextShadowC(lbl, eatBtnX(), y0 + w + px * 0.6f, tp, 1.f, 0.95f, 0.85f);
}

void Game::drawBagButton() {  // Inventar-Knopf oben rechts: kleines Feld im Stil von Inventar/Hotbar mit 2x2-Raster
    const float r = bagR() * 0.95f, x = bagX() - r, y = bagY() - r, sz = 2 * r;
    panelBox(x, y, sz, sz, invOpen ? 0.95f : 0.65f);
    if (invOpen) rect(x - 2 * uiPx(), y - 2 * uiPx(), sz + 4 * uiPx(), 2 * uiPx(), 0.79f, 0.75f, 0.88f, 1.f);
    const float q = r * 0.42f, gp = r * 0.14f, tot = 2 * q + gp;
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 2; ++j) {
            const float qx = bagX() - tot * 0.5f + i * (q + gp), qy = bagY() - tot * 0.5f + j * (q + gp);
            slotBox(qx, qy, q, false, false, invOpen ? 1.f : 0.8f);
            rect(qx + q * 0.3f, qy + q * 0.3f, q * 0.4f, q * 0.4f, 0.79f, 0.75f, 0.88f, invOpen ? 1.f : 0.85f);
        }
}

// ----- Graue Knöpfe mit Symbolen -----
void Game::grayButton(float cx, float cy, float r, bool pressed) {  // ab 2.34 eckig wie die übrigen Knöpfe
    uiBox(cx - r, cy - r, 2.f * r, 2.f * r, pressed ? UB_ACC : UB_PANEL, pressed ? 0.95f : 0.65f);
}

void Game::iconArrowUp(float cx, float cy, float r) {
    // gefüllter Pfeilkopf und Schaft, voll deckend (keine Nähte)
    triangle(cx, cy - r * 0.62f, cx - r * 0.50f, cy - r * 0.02f, cx + r * 0.50f, cy - r * 0.02f, 1, 1, 1, 1);
    rect(cx - r * 0.12f, cy - r * 0.05f, r * 0.24f, r * 0.62f, 1, 1, 1, 1);
}

void Game::iconPickaxe(float cx, float cy, float r) {
    // Koordinaten in Einheiten von r um die Mitte: Stiel schräg von unten links nach oben rechts, quer dazu der gebogene Kopf
    const float hx = 0.20f, hy = -0.20f;                           // Mitte des Kopfs auf dem Stiel
    const float px = 0.707f, py = 0.707f, dx = 0.707f, dy = -0.707f, L = 0.58f, bulge = 0.26f;
    const float mx = hx + dx * bulge, my = hy + dy * bulge;        // höchster Punkt des Kopfs
    line(cx - r * 0.58f, cy + r * 0.58f, cx + r * mx, cy + r * my, r * 0.16f, 0.90f, 0.90f, 0.93f, 1.f);
    circle(cx - r * 0.58f, cy + r * 0.58f, r * 0.08f, 0.90f, 0.90f, 0.93f, 1.f);
    float ox = 0, oy = 0;
    for (int i = 0; i <= 6; ++i) {
        const float t = -1.f + float(i) / 3.f;
        const float ux = hx + px * t * L + dx * bulge * (1.f - t * t);
        const float uy = hy + py * t * L + dy * bulge * (1.f - t * t);
        if (i > 0) line(cx + r * ox, cy + r * oy, cx + r * ux, cy + r * uy, r * 0.22f, 1.f, 1.f, 1.f, 1.f);
        circle(cx + r * ux, cy + r * uy, r * 0.11f, 1.f, 1.f, 1.f, 1.f);  // rundes Gelenk
        ox = ux; oy = uy;
    }
}

float Game::fitPx(const char* t, float maxW, float wantPx) const {  // ganze Pixel, damit die Schrift scharf bleibt
    float px = std::min(wantPx, maxW / std::max(1.f, textW(t, 1.f)));
    return std::max(1.f, std::floor(px));
}

void Game::drawText(const char* t, float x, float y, float px, float r, float g, float b, float a, int row0, int row1) {
    px = std::max(1.f, std::floor(px + 0.5f));
    x = std::floor(x + 0.5f);
    y = std::floor(y + 0.5f);
    t = lang::tr(t);  // ab 1.47: ganze Texte werden in der gewählten Sprache gezeigt
    for (; *t; ++t, x += 6 * px) {
        const char* bits = glyphBits(*t);
        if (!bits) continue;
        for (int row = row0; row < row1; ++row) {
            int col = 0;
            while (col < 5) {
                if (bits[row * 5 + col] != '1') { ++col; continue; }
                int start = col;
                while (col < 5 && bits[row * 5 + col] == '1') ++col;
                rect(x + start * px, y + row * px, float(col - start) * px, px, r, g, b, a);
            }
        }
    }
}

void Game::drawTextC(const char* t, float cx, float y, float px, float r, float g, float b, float a) {
    px = std::max(1.f, std::floor(px + 0.5f));
    drawText(t, cx - textW(t, px) * 0.5f, y, px, r, g, b, a);
}

void Game::drawTextShadow(const char* t, float x, float y, float px, float r, float g, float b) {  // ab 2.18 linksbündig
    px = std::max(1.f, std::floor(px + 0.5f));
    drawText(t, x + px * 0.6f, y + px * 0.6f, px, 0.f, 0.f, 0.f, 0.7f);
    drawText(t, x, y, px, r, g, b, 1.f);
}

void Game::drawTextShadowC(const char* t, float cx, float y, float px, float r, float g, float b) {
    px = std::max(1.f, std::floor(px + 0.5f));
    drawTextC(t, cx + px * 0.6f, y + px * 0.6f, px, 0.f, 0.f, 0.f, 0.7f);
    drawTextC(t, cx, y, px, r, g, b, 1.f);
}


uint32_t Game::hash2(int a, int b) {
    uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

// Hintergrund aus Stein- und Bruchsteinblöcken (wie eine Wand), abgedunkelt und mit Fugen
void Game::drawStoneBackground() {
    const float ts = std::max(8.f, std::floor(H * 0.125f));
    const int cols = int(W / ts) + 1, rows = int(H / ts) + 1;
    const float e = std::max(1.f, std::floor(ts * 0.03f));
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            const uint32_t h = hash2(c, r);
            const float x = float(c) * ts, y = float(r) * ts;
            texRect(x, y, ts, ts, (h % 7 == 0) ? TILE_COBBLE : TILE_WALL_STONE);
            rect(x, y, ts, ts, 0, 0, 0, 0.42f + 0.16f * float((h >> 8) & 255) / 255.f);
            rect(x, y + ts - e, ts, e, 0, 0, 0, 0.32f);
            rect(x + ts - e, y, e, ts, 0, 0, 0, 0.32f);
            rect(x, y, ts, e, 1, 1, 1, 0.05f);
            rect(x, y, e, ts, 1, 1, 1, 0.05f);
        }
}

void Game::drawTitle(float y, float px) {
    px = std::max(2.f, std::floor(px));
#ifdef DVH_OKTA
    const char* t = "STUMPFHOLLOW";  // Stumpfhollow (Versuch): die Welt aus abgestumpften Oktaedern
#else
    const char* t = "DELVEHOLLOW";
#endif
    const float x = std::floor((W - textW(t, px)) * 0.5f), sh = std::max(2.f, std::floor(px * 0.72f));
    drawText(t, x + sh, y + sh, px, 0.06f, 0.05f, 0.07f, 0.85f);
    drawText(t, x, y, px, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
}

Game::MenuGeo Game::menuGeo() const {  // ab 2.34 Weltliste: zwei Spalten über die ganze Breite, Kopfzeile auf Höhe des Pfeils
    MenuGeo m;
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    m.gap = H * 0.030f; m.gapY = H * 0.0185f;
    m.cw = std::min((W - 2.f * ax - m.gap) * 0.5f, H * 1.05f);
    m.ch = H * 0.139f;
    m.x0 = (W - (2.f * m.cw + m.gap)) * 0.5f;
    m.y0 = H * 0.174f;
    m.titlePx = std::floor(std::min(H * 0.0131f, W * 0.94f / 70.f));
    m.titleY = std::floor(H * 0.107f);
    m.ds = m.ch * 0.65f;
    return m;
}

void Game::slotRect(const MenuGeo& m, int i, float& x, float& y, float& w, float& h) const {
    const int col = i / WORLD_ROWS, row = i % WORLD_ROWS;
    x = m.x0 + float(col) * (m.cw + m.gap); y = m.y0 + float(row) * (m.ch + m.gapY); w = m.cw; h = m.ch;
}

void Game::gearRect(const MenuGeo& m, int i, float& x, float& y) const {  // Zahnrad rechts im Knopf
    float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh);
    x = sx + sw - sh * 0.40f - m.ds * 0.5f; y = sy + (sh - m.ds) * 0.5f;
}

void Game::copyRect(const MenuGeo& m, int i, float& x, float& y) const {  // ab 2.09 Kopieren (ab 2.18 links neben dem Zahnrad)
    gearRect(m, i, x, y);
    x -= m.ch * 0.70f;
}

// Nummer der Welt vorne im Knopf
void Game::badgeRect(const MenuGeo& m, int i, float& x, float& y, float& s) const {
    float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh);
    s = sh; x = sx; y = sy;  // ab 2.34 ein Feld so hoch wie die Zeile
}

// ab 2.09 "09.12.2026" bzw. Spielzeit "3 STD 20 MIN" / "45 MIN"
std::string Game::dateText(long long t) {
    if (t <= 0) return "-";
    const time_t tt = time_t(t);
    struct tm lt{};
    localtime_r(&tt, &lt);
    char b[24];
    std::snprintf(b, sizeof b, "%02d.%02d.%04d", lt.tm_mday, lt.tm_mon + 1, lt.tm_year + 1900);
    return b;
}

std::string Game::playText(double sec) {
    if (sec < 60.0) return sec > 0.0 ? "< 1 MIN" : "-";
    const long m = long(sec / 60.0), h = m / 60;
    char b[32];
    if (h > 0) std::snprintf(b, sizeof b, lang::tr("%ld STD %ld MIN"), h, m % 60);
    else std::snprintf(b, sizeof b, lang::tr("%ld MIN"), m);
    return b;
}

bool Game::backArrowHit(float px, float py) const {
    float x, y, s;
    backArrowRect(x, y, s);
    const float pad = s * 0.15f;
    return px >= x - pad && px <= x + s + pad && py >= y - pad && py <= y + s + pad;
}

void Game::drawBackArrow() {
    float x, y, s;
    backArrowRect(x, y, s);
    uiBox(x, y, s, s, UB_PANEL);
    uiIcon(UI_BACK, x + s * 0.5f, y + s * 0.5f, s * 0.048f, UC::ORANGE);
}

const char* Game::mainBtnLabel(int i) {
    static const char* L[MAIN_BTNS] = {"EINZELSPIELER", "MEHRSPIELER", "OPTIONEN", "STATISTIKEN", "ERFOLGE", "HANDBUCH", "SKINS", "GALERIE", "VERLASSEN"};
    return L[i];
}

// ab 2.34 oben zwei große Kacheln (EINZELSPIELER, MEHRSPIELER), darunter eine Leiste mit den übrigen sechs
void Game::mainBtnRect(int i, float& x, float& y, float& w, float& h) const {
    if (i < 2) {
        const float gap = H * 0.037f;
        w = std::floor(std::min(H * 0.489f, (W * 0.92f - gap) * 0.5f)); h = std::floor(H * 0.341f);
        x = std::floor(W * 0.5f + (i == 0 ? -gap * 0.5f - w : gap * 0.5f)); y = std::floor(H * 0.304f);
        return;
    }
    uiBarRect(i - 2, MAIN_BTNS - 2, std::min(H * 1.556f, W * 0.94f), H * 0.726f, H * 0.174f, x, y, w, h);
}

// Feld i einer Leiste mit n Feldern
void Game::uiBarRect(int i, int n, float bw, float by, float bh, float& x, float& y, float& w, float& h) const {
    w = bw / float(n); h = bh; x = (W - bw) * 0.5f + float(i) * w; y = by;
}

// Leiste aus Bildzeichen mit Aufschrift (Hauptmenü und Weltmenü); das letzte Feld ist VERLASSEN
void Game::uiBar(const int* icons, const char* const* labels, int n, float bw, float by, float bh) {
    uiBox((W - bw) * 0.5f, by, bw, bh, UB_PANEL);
    const float want = std::floor(H * 0.0039f), ip = std::max(1.f, std::floor(H * 0.0066f));
    const float lp = stablePx([&](std::vector<std::string>& o) { for (int i = 0; i < n; ++i) o.push_back(lang::tr(labels[i])); }, bw / float(n) * 0.97f, want);
    for (int i = 0; i < n; ++i) {
        float x, y, w, h;
        uiBarRect(i, n, bw, by, bh, x, y, w, h);
        const bool last = i == n - 1;
        const float cy = y + h * 0.5f, all = 9.f * ip + H * 0.022f + 7.f * lp;
        uiIcon(icons[i], x + w * 0.5f, cy - all * 0.5f + 4.5f * ip, ip, last ? UC::PINK : UC::CREAM);
        const float* c = last ? UC::PINK : UC::LILAC;
        drawTextC(labels[i], x + w * 0.5f, std::floor(cy + all * 0.5f - 7.f * lp), lp, c[0], c[1], c[2], 1.f);
    }
}

void Game::drawMenu() {
    const MenuGeo m = menuGeo();
    drawTitle(m.titleY, m.titlePx);
    float x, y, w, h;
    mainBtnRect(0, x, y, w, h);
    const float p = std::min({std::floor(H * 0.0048f), fitPx(lang::tr(mainBtnLabel(0)), w * 0.9f, H * 0.0048f), fitPx(lang::tr(mainBtnLabel(1)), w * 0.9f, H * 0.0048f)});
    const float ip = std::max(1.f, std::floor(std::min(H * 0.0130f, w / 32.f)));
    for (int i = 0; i < 2; ++i) {
        mainBtnRect(i, x, y, w, h);
        const float* c = i == 0 ? UC::INK : UC::CREAM;
        uiBox(x, y, w, h, i == 0 ? UB_SEL : UB_PANEL);
        const float cx = x + w * 0.5f, cy = y + h * 0.397f;
        if (i == 0) uiIcon(UI_BIGMAN, cx, cy, ip, c);
        else { uiIcon(UI_BIGMAN, cx - 6.5f * ip, cy, ip, c); uiIcon(UI_BIGMAN, cx + 6.5f * ip, cy, ip, c); }
        drawTextC(mainBtnLabel(i), cx, std::floor(y + h * 0.82f - 3.5f * p), p, c[0], c[1], c[2], 1.f);
    }
    static const int IC[MAIN_BTNS - 2] = {UI_GEAR, UI_BARS, UI_CUP, UI_BOOK, UI_MAN, UI_PICTURE, UI_DOOR};
    const char* L[MAIN_BTNS - 2];
    for (int i = 2; i < MAIN_BTNS; ++i) L[i - 2] = mainBtnLabel(i);
    mainBtnRect(2, x, y, w, h);
    uiBar(IC, L, MAIN_BTNS - 2, w * float(MAIN_BTNS - 2), y, h);
#ifdef DVH_OKTA
    const char* ver = "TOTAL ABGESTUMPFT - VERSION " DELVEHOLLOW_VERSION;
#else
    const char* ver = "VERSION " DELVEHOLLOW_VERSION;
#endif
    const float vp = std::max(1.f, std::floor(H * 0.0039f));
    drawTextShadow(ver, W - textW(ver, vp) - H * 0.048f, H - 7 * vp - H * 0.025f, vp, 1.f, 0.96f, 0.91f);
    mpDrawNote();  // ab 2.03 (z. B. Verbindung zum Gastgeber verloren)
}

// ab 2.34 Weltmenü: Knopf MENU im Inventar, Menü-Taste am Controller, Zurück-Taste. Das Spiel hält solange an.
const char* Game::pauseBtnLabel(int i) {
    static const char* L[PAUSE_BTNS] = {"WEITERSPIELEN", "OPTIONEN", "STATISTIKEN", "ERFOLGE", "HANDBUCH", "SCREENSHOT", "VERLASSEN"};
    return L[i];
}

void Game::pauseBtnRect(int i, float& x, float& y, float& w, float& h) const {
    if (i == 0) { w = std::floor(std::min(H * 0.704f, W * 0.8f)); h = std::floor(H * 0.170f); x = std::floor((W - w) * 0.5f); y = std::floor(H * 0.352f); return; }
    uiBarRect(i - 1, PAUSE_BTNS - 1, std::min(H * 1.296f, W * 0.94f), H * 0.581f, H * 0.193f, x, y, w, h);
}

void Game::openPause() {
    if (invOpen) closeInventory();
    releaseAll();
    pad.fsel = -1;
    mode = Mode::PAUSE;
}

void Game::drawPause() {
    // Kopf: Name der Welt, Tag und Spielzeit
    const std::string nm = curSlot >= 0 ? worldName(curSlot) : std::string(lang::tr("MEHRSPIELER"));
    char b[96];
    std::snprintf(b, sizeof b, lang::tr("TAG %d"), worldDay);
    std::string info = b;
    if (curSlot >= 0) info += std::string(" - ") + playText(worldPlaySum);
    const float np = fitPx(nm.c_str(), W * 0.7f, std::floor(H * 0.0048f)), ip = fitPx(info.c_str(), W * 0.7f, std::floor(H * 0.0039f));
    const float hw = std::max(H * 0.667f, std::max(textW(nm.c_str(), np), textW(info.c_str(), ip)) + H * 0.08f), hh = H * 0.130f, hy = H * 0.163f;
    uiBox((W - hw) * 0.5f, hy, hw, hh, UB_PANEL);
    const float gap = H * 0.020f, top = std::floor(hy + (hh - 7.f * np - gap - 7.f * ip) * 0.5f);
    drawTextC(nm.c_str(), W * 0.5f, top, np, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
    drawTextC(info.c_str(), W * 0.5f, std::floor(top + 7.f * np + gap), ip, UC::LILAC[0], UC::LILAC[1], UC::LILAC[2], 1.f);
    float x, y, w, h;
    pauseBtnRect(0, x, y, w, h);
    uiBox(x, y, w, h, UB_SEL);
    const char* t = lang::tr(pauseBtnLabel(0));
    const float tp = fitPx(t, w * 0.68f, std::floor(H * 0.0057f)), pp = std::max(1.f, std::floor(H * 0.0066f)), tw = textW(t, tp), tot = 9.f * pp + H * 0.034f + tw;
    uiIcon(UI_PLAY, W * 0.5f - tot * 0.5f + 4.5f * pp, y + h * 0.5f, pp, UC::INK);
    drawText(t, std::floor(W * 0.5f + tot * 0.5f - tw), std::floor(y + (h - 7.f * tp) * 0.5f), tp, UC::INK[0], UC::INK[1], UC::INK[2], 1.f);
    static const int IC[PAUSE_BTNS - 1] = {UI_GEAR, UI_BARS, UI_CUP, UI_BOOK, UI_CAMERA, UI_DOOR};
    const char* L[PAUSE_BTNS - 1];
    for (int i = 1; i < PAUSE_BTNS; ++i) L[i - 1] = pauseBtnLabel(i);
    pauseBtnRect(1, x, y, w, h);
    uiBar(IC, L, PAUSE_BTNS - 1, w * float(PAUSE_BTNS - 1), y, h);
    mpDrawNote();
}

void Game::pauseTap(float x, float y) {
    for (int i = 0; i < PAUSE_BTNS; ++i) {
        float bx, by, bw, bh;
        pauseBtnRect(i, bx, by, bw, bh);
        if (x < bx || x > bx + bw || y < by || y > by + bh) continue;
        sfx.playFx(FX_CLICK, 0.6f);
        pad.fsel = -1;
        if (i == 0) { mode = Mode::PLAY; return; }
        if (i == PAUSE_BTNS - 1) { mode = Mode::PLAY; goMenuSoon(); return; }  // ein Bild fürs Vorschaubild, dann gespeichert ins Hauptmenü
        if (i == 5) { isoStart(); return; }  // ab 2.36 SCREENSHOT
        fromPause = true;
        if (i == 1) { optFromGame = true; openOptions(); }
        else if (i == 2) mode = Mode::STATS;
        else if (i == 3) openAch();
        else { hbFromGame = true; openHandbook(); }
        return;
    }
}

void Game::menuTap(float x, float y) {
    for (int i = 0; i < MAIN_BTNS; ++i) {
        float bx, by, bw, bh;
        mainBtnRect(i, bx, by, bw, bh);
        if (x < bx || x > bx + bw || y < by || y > by + bh) continue;
        sfx.playFx(FX_CLICK, 0.6f);
        armedSlot = -1;
        if (i == 0) { refreshSlots(); mode = Mode::WORLDS; }
        else if (i == 1) { refreshSlots(); openMulti(); }  // ab 2.03
        else if (i == 2) openOptions();
        else if (i == 3) mode = Mode::STATS;
        else if (i == 4) openAch();    // ab 2.33
        else if (i == 5) openHandbook();
        else if (i == 6) openSkins();  // ab 1.74
        else if (i == 7) openGallery();  // ab 2.36
        else quitApp();
        return;
    }
}

// ab 2.18 Schriftgrößen der Weltliste: für alle Knöpfe gleich (der längste Name bzw. die längste Zeile bestimmt sie)
void Game::worldRowPx(const MenuGeo& m, float& namePx, float& infoPx) {
    float bx, by, bs; badgeRect(m, 0, bx, by, bs);
    float sx, sy, sw, sh; slotRect(m, 0, sx, sy, sw, sh);
    float kx, ky; copyRect(m, 0, kx, ky);
    const float tw = kx - H * 0.02f - (bx + bs + H * 0.034f);
    namePx = std::max(1.f, std::floor(H * 0.0048f));
    infoPx = std::max(1.f, std::floor(H * 0.0039f));
    for (int i = 0; i < NUM_WORLDS; ++i) {
        if (!slotInfo[i].exists) continue;
        namePx = std::min(namePx, fitPx(worldName(i).c_str(), tw, namePx));
        const std::string info = worldInfoLine(i);
        infoPx = std::min(infoPx, fitPx(info.c_str(), tw, infoPx));
    }
    namePx = std::min(namePx, fitPx(lang::tr("NEUE WELT"), tw, namePx));
}

// zweite Zeile: zuletzt gespielt und Spielzeit (Seed in den Einstellungen der Welt)
std::string Game::worldInfoLine(int i) const {
    const SlotInfo& si = slotInfo[i];
    if (si.lastPlayed <= 0 && si.playSec <= 0.0) return lang::tr("NOCH NICHT GESPIELT");
    if (si.lastPlayed <= 0) return playText(si.playSec);
    return dateText(si.lastPlayed) + " - " + playText(si.playSec);
}

// ein Knopf der Weltliste; icons = Kopieren und Zahnrad zeigen (nicht in der Auswahl im Mehrspieler-Menü)
void Game::drawWorldRow(const MenuGeo& m, int i, bool icons) {
    float namePx, infoPx;
    worldRowPx(m, namePx, infoPx);
    const SlotInfo& si = slotInfo[i];
    float x, y, w, h; slotRect(m, i, x, y, w, h);
    float bx, by, bs; badgeRect(m, i, bx, by, bs);
    uiBox(x, y, w, h, si.exists ? UB_PANEL : UB_OFF);
    if (si.exists) {  // Nummer: die zuletzt gespielte Welt orange, die anderen violett; rechts schließt das Feld gerade ab
        int last = -1;
        for (int k = 0; k < NUM_WORLDS; ++k) if (slotInfo[k].exists && (last < 0 || slotInfo[k].lastPlayed > slotInfo[last].lastPlayed)) last = k;
        const int st = i == last ? UB_SEL : UB_ACC;
        uiBox(bx, by, bs, bs, st);
        const float n = std::ceil(H * 0.0148f);
        const float* c = i == last ? UC::ORANGE : UC::VIOLET;
        rect(std::floor(bx + bs + 0.5f) - n, std::floor(by + 0.5f), n, std::floor(bs + 0.5f), c[0], c[1], c[2], 1.f);
        char nb[8]; std::snprintf(nb, sizeof nb, "%d", i + 1);
        const float np = fitPx(nb, bs * 0.7f, std::floor(bs * 0.055f));
        uiLabelC(nb, bx + bs * 0.5f, std::floor(by + (bs - 7.f * np) * 0.5f), np, st);
    } else uiIcon(UI_PLUS, bx + bs * 0.5f, by + bs * 0.5f, bs * 0.034f, UC::LILAC);
    const float tx = bx + bs + H * 0.034f;
    if (si.exists) {
        const std::string nm = worldName(i);
        const float gapL = std::max(H * 0.012f, (h - 7.f * namePx - 7.f * infoPx) * 0.24f);
        const float top = y + (h - (7.f * namePx + gapL + 7.f * infoPx)) * 0.5f;
        drawText(nm.c_str(), tx, top, namePx, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
        drawText(worldInfoLine(i).c_str(), tx, top + 7.f * namePx + gapL, infoPx, 0.79f, 0.75f, 0.88f, 1.f);
    } else {
        const char* e = icons ? "NEUE WELT" : "LEER";  // in der Auswahl im Mehrspieler-Menü lässt sich dort nichts öffnen
        drawText(e, tx, y + (h - 7.f * namePx) * 0.5f, namePx, 0.79f, 0.75f, 0.88f, 1.f);
    }
    if (!icons || !si.exists) return;
    float gx, gy, kx, ky;  // Zahnrad: Einstellungen der Welt; daneben Kopieren
    gearRect(m, i, gx, gy);
    copyRect(m, i, kx, ky);
    uiIcon(UI_GEAR, gx + m.ds * 0.5f, gy + m.ds * 0.5f, H * 0.0047f, UC::LILAC);
    uiIcon(UI_COPY, kx + m.ds * 0.5f, ky + m.ds * 0.5f, H * 0.0047f, UC::LILAC);
}

// ----- Weltenauswahl (bis 1.67 das Startmenü selbst) -----
void Game::drawWorlds() {
    const MenuGeo m = menuGeo();
    drawBackArrow();
    float ix, iy, iw, ih; importBtnRect(ix, iy, iw, ih);
    uiHeading("EINZELSPIELER", W - 2.f * (W - ix) - H * 0.04f);
    pollWorldXfer();  // ab 2.06
    if (kWorldFiles) drawImportBtn();  // ab 2.18 nicht auf der Xbox
    if (armedSlot >= 0 && now() - armedT > 4.0) armedSlot = -1;
    for (int i = 0; i < NUM_WORLDS; ++i) drawWorldRow(m, i, true);
    if (kbOpen && kbFor == 5) { rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f); drawKeyboard(); }  // ab 2.09 umbenennen
    mpDrawNote();  // ab 2.06 (Import/Export)
}

// Knopf IMPORTIEREN oben rechts in der Weltenauswahl (wie der Pfeil oben links)
void Game::importBtnRect(float& x, float& y, float& w, float& h) const {
    float ax, ay, as; backArrowRect(ax, ay, as);
    h = as; w = std::min(H * 0.352f, W * 0.26f); x = W - ax - w; y = ay;
}

void Game::drawImportBtn() {
    float x, y, w, h; importBtnRect(x, y, w, h);
    const bool can = freeWorldSlot() >= 0 && !xferMode;
    uiButton(x, y, w, h, "IMPORTIEREN", fitPx(lang::tr("IMPORTIEREN"), w * 0.84f, std::floor(H * 0.0039f)), can ? UB_PANEL : UB_OFF);
}

void Game::worldsTap(float x, float y) {
    if (kbOpen && kbFor == 5) { keyboardTap(x, y); return; }  // ab 2.09 umbenennen
    if (backArrowHit(x, y)) { sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1; mode = Mode::MENU; return; }
    if (kWorldFiles) {   // ab 2.06 Welt importieren
        float ix, iy, iw, ih; importBtnRect(ix, iy, iw, ih);
        if (x >= ix && x <= ix + iw && y >= iy && y <= iy + ih) { sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1; importWorld(); return; }
    }
    const MenuGeo m = menuGeo();
    for (int i = 0; i < NUM_WORLDS; ++i) {
        float sx, sy, sw, sh; slotRect(m, i, sx, sy, sw, sh);
        if (x < sx || x > sx + sw || y < sy || y > sy + sh) continue;
        const float pad = H * 0.008f;
        float gx, gy;
        gearRect(m, i, gx, gy);
        if (slotInfo[i].exists && x >= gx - pad && x <= gx + m.ds + pad) {  // Zahnrad: Einstellungen (dort auch Name und Löschen)
            sfx.playFx(FX_CLICK, 0.6f);
            openCreate(i, true);
            return;
        }
        float kx, ky;
        copyRect(m, i, kx, ky);
        if (slotInfo[i].exists && x >= kx - pad && x <= kx + m.ds + pad) {  // ab 2.09 kopieren
            sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1;
            if (copyWorld(i)) sfx.playFx(FX_POP, 0.6f);
            return;
        }
        sfx.playFx(FX_CLICK, 0.6f);
        if (slotInfo[i].exists) requestStart(i);  // ab 1.88 Ladebildschirm sofort
        else openCreate(i, false);  // neue Welt: erst Einstellungen
        return;
    }
    armedSlot = -1;
}

// ----- Statistik-Bildschirm (ab 1.60): alle Welten zusammen, zwei Spalten -----
void Game::drawStats() {
    uiHeading("STATISTIKEN");
    static const char* MOBN[MOB_COUNT] = {"SKORPION", "PINGUIN", "WILDSCHWEIN", "MAGMAKROKODIL", "GRUFTSCHREITER", "RUBINFUCHS", "KRABBE", "AZURLUCHS", "GEIST", "GOLDADLER", "QUALLE", "MUMIE", "TROLL", "YETI", "SPINNE", "SPINNENKOENIGIN", "BASALTKOLOSS", "GLIMMAUGE", "BASALTKOENIG", "SALZKRABBE", "FUCHS", "ORCA", "SCHNEEFUCHS"};
    struct Row { std::string k, v; };
    std::vector<Row> L, R;
    char b[48];
    const long t = long(stats.playTime);
    std::snprintf(b, sizeof b, "%ld:%02ld H", t / 3600, (t / 60) % 60);
    L.push_back({lang::tr("SPIELZEIT"), b});
    L.push_back({lang::tr("ABGEBAUTE BLOECKE"), std::to_string(stats.mined)});
    L.push_back({lang::tr("GESETZTE BLOECKE"), std::to_string(stats.placed)});
    const int fav = stats.favoriteBlock();
    L.push_back({lang::tr("MEISTGENUTZTER BLOCK"), fav < 0 ? std::string("-") : std::string(lang::tr(itemName(uint8_t(fav))))});
    L.push_back({lang::tr("GELAUFEN"), std::to_string(long(stats.walked)) + " M"});
    L.push_back({lang::tr("GESCHWOMMEN"), std::to_string(long(stats.swum)) + " M"});
    L.push_back({lang::tr("MIT DEM BALLON GEFLOGEN"), std::to_string(long(stats.ballooned)) + " M"});  // ab 1.66
    L.push_back({lang::tr("MIT DEM FLOSS GEFAHREN"), std::to_string(long(stats.rafted)) + " M"});  // ab 1.74
    L.push_back({lang::tr("GEKLETTERT"), std::to_string(long(stats.climbed)) + " M"});                 // ab 1.66
    L.push_back({lang::tr("SPRUENGE"), std::to_string(stats.jumps)});
    L.push_back({lang::tr("HERGESTELLT"), std::to_string(stats.crafted)});
    L.push_back({lang::tr("GEANGELTE FISCHE"), std::to_string(stats.fish)});
    L.push_back({lang::tr("GEGESSENE MAHLZEITEN"), std::to_string(stats.meals)});
    // ab 1.66 rechts über den Tieren (links kamen Ballon und Klettern dazu)
    std::snprintf(b, sizeof b, "%ld", long(stats.dmgTaken + 0.5));  // ab 1.69 ganze Lebenspunkte
    R.push_back({lang::tr("SCHADEN ERHALTEN"), std::string(b) + " HP"});  // ab 1.61 HP statt Herzen
    std::snprintf(b, sizeof b, "%ld", long(stats.dmgDealt + 0.5));
    R.push_back({lang::tr("SCHADEN AUSGETEILT"), std::string(b) + " HP"});
    R.push_back({lang::tr("GESTORBEN"), std::to_string(stats.deaths)});
    const size_t headRow = R.size();
    R.push_back({lang::tr("BESIEGTE MOBS"), std::to_string(stats.totalKills())});
    for (int i = 0; i < MOB_COUNT; ++i) R.push_back({lang::tr(MOBN[i]), std::to_string(stats.kills[i])});
    // ab 2.34 drei Spalten (bis 2.33 zwei: die 27 Zeilen rechts lagen übereinander): links Allgemeines und Schaden, daneben die Mobs
    std::vector<Row> col[3];
    col[0] = L;
    for (size_t i = 0; i < headRow; ++i) col[0].push_back(R[i]);
    const size_t half = headRow + 1 + size_t(MOB_COUNT + 1) / 2;
    for (size_t i = headRow; i < R.size(); ++i) col[i < half ? 1 : 2].push_back(R[i]);
    size_t rows = 0;
    for (const auto& c : col) rows = std::max(rows, c.size());
    const float all = std::min(W * 0.92f, H * 2.1f), gap = H * 0.025f, pad = H * 0.028f, top = H * 0.185f, rowH = std::min(H * 0.050f, (H * 0.940f - top - 2.f * pad) / float(rows));
    const float cw[3] = {(all - 2.f * gap) * 0.40f, (all - 2.f * gap) * 0.30f, (all - 2.f * gap) * 0.30f};
    float px = std::min(std::floor(H * 0.0048f), std::floor(rowH / 9.f));
    for (int c = 0; c < 3; ++c) for (const Row& r : col[c]) px = std::min(px, fitPx((r.k + "  " + r.v).c_str(), cw[c] - 2.f * pad, px));
    px = std::max(1.f, px);
    float x0 = (W - all) * 0.5f;
    for (int c = 0; c < 3; ++c) {
        uiBox(x0, top, cw[c], float(rows) * rowH + 2.f * pad, UB_PANEL);
        for (size_t i = 0; i < col[c].size(); ++i) {
            const Row& r = col[c][i];
            const float y = top + pad + float(i) * rowH, ty = std::floor(y + (rowH - 7.f * px) * 0.5f);
            if (i % 2 == 0) rect(x0 + pad * 0.5f, y, cw[c] - pad, rowH, 0.224f, 0.180f, 0.333f, 0.55f);  // leichte Streifen
            const float* k = c == 1 && i == 0 ? UC::ORANGE : UC::LILAC;
            drawText(r.k.c_str(), x0 + pad, ty, px, k[0], k[1], k[2], 1.f);
            drawText(r.v.c_str(), x0 + cw[c] - pad - textW(r.v.c_str(), px), ty, px, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
        }
        x0 += cw[c] + gap;
    }
    drawBackArrow();  // ab 1.68 statt des Knopfs ZURÜCK unten
}

void Game::writeSkinTiles(std::vector<uint8_t>& atlas) const {  // die 36 Kacheln des Spielermodells im Atlas (RGBA)
    if (atlas.size() < size_t(ATLAS_PX) * ATLAS_PX * 4) return;
    const skins::Skin& sk = skinStore.activeSkin();
    for (int k = 0; k < skins::FACES; ++k) {
        const int t = TILE_PL0 + k;
        for (int y = 0; y < TILE_PX; ++y)
            for (int x = 0; x < TILE_PX; ++x) {
                const uint8_t* q = &sk[(size_t(k) * 256 + size_t((y * 16 / TILE_PX) * 16 + x * 16 / TILE_PX)) * 3];
                uint8_t* d = &atlas[(size_t((t / ATLAS_N) * TILE_PX + y) * ATLAS_PX + size_t((t % ATLAS_N) * TILE_PX + x)) * 4];
                d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255;
            }
    }
}

void Game::applySkinGpu() {  // gewählten Skin sofort in die Textur schreiben
    writeSkinTiles(atlasPx);
    if (!tex || atlasPx.empty()) return;
    glBindTexture(GL_TEXTURE_2D, tex);
    std::vector<uint8_t> tile(size_t(TILE_PX) * TILE_PX * 4);
    for (int k = 0; k < skins::FACES; ++k) {
        const int t = TILE_PL0 + k, tx = (t % ATLAS_N) * TILE_PX, ty = (t / ATLAS_N) * TILE_PX;
        for (int y = 0; y < TILE_PX; ++y)
            std::memcpy(&tile[size_t(y) * TILE_PX * 4], &atlasPx[(size_t(ty + y) * ATLAS_PX + size_t(tx)) * 4], size_t(TILE_PX) * 4);
        glTexSubImage2D(GL_TEXTURE_2D, 0, tx, ty, TILE_PX, TILE_PX, GL_RGBA, GL_UNSIGNED_BYTE, tile.data());
    }
    glGenerateMipmap(GL_TEXTURE_2D);
}

void Game::skinBack() {
    sfx.playFx(FX_CLICK, 0.6f);
    if (skinEditing) { skinSaveEdit(); return; }
    mode = Mode::MENU;
}

void Game::skinStartEdit(int slot, const skins::Skin& from) {
    skinEditing = true; skinEditSlot = slot;
    skinWork() = from;
    skinUndo.clear();
    skinView = skins::V_FRONT; skinTool = ST_PEN; skinStroke = false; skinMirror = false;  // ab 1.75 ohne Spiegeln
    skinZoom = 1; skinPanMode = false; skinPanX = 7.f; skinPanY = 16.f;
}

void Game::skinSaveEdit() {
    skins::Skin& w = skinWork();
    skins::derive(w);
    skinStore.slot[size_t(skinEditSlot)] = w;
    skinStore.used[skinEditSlot] = true;
    skinSel = skinEditSlot;
    skinEditing = false;
    saveSkins();
    if (skinStore.active == skinEditSlot) applySkinGpu();
}

Game::SkinOvGeo Game::skinOvGeo() const {
    SkinOvGeo g;
    g.pvP = std::floor(H * 0.0135f);
    g.pvY = H * 0.17f;
    g.cs = H * 0.165f; g.gap = H * 0.018f;
    const float gridW = 3 * g.cs + 2 * g.gap;
    g.gx = W * 0.5f + std::max(H * 0.04f, (W * 0.5f - gridW) * 0.5f - H * 0.02f);
    g.gy = H * 0.15f;
    const float pvW = 2 * 14 * g.pvP + 4 * g.pvP;
    g.pvX = std::max(H * 0.20f, (W * 0.5f - pvW) * 0.5f);
    // Knöpfe untereinander unter der Vorschau (breit genug für gut lesbare Schrift)
    g.btnW = H * 0.42f; g.btnH = H * 0.075f;
    g.btnY = g.pvY + 37.5f * g.pvP;
    g.bx = g.pvX + 16 * g.pvP - g.btnW * 0.5f;
    return g;
}

Game::SkinEdGeo Game::skinEdGeo() const {
    SkinEdGeo g;
    g.tabX = H * 0.18f; g.tabY = H * 0.04f; g.tabH = H * 0.07f; g.tabW = H * 0.15f;
    g.boxX = H * 0.18f; g.boxY = H * 0.15f; g.boxW = H * 0.62f; g.boxH = H * 0.80f;
    int vw, vh;
    skins::viewSize(skinView, vw, vh);
    g.cP = std::floor(std::min(g.boxW / float(vw), g.boxH / float(vh))) * float(std::max(1, std::min(SKIN_ZOOM_MAX, skinZoom)));
    auto place = [&](float box0, float boxL, int n, float pan) {  // passt das Bild hinein: mittig, sonst Ausschnitt um pan
        const float len = g.cP * float(n);
        if (len <= boxL) return box0 + (boxL - len) * 0.5f;
        return std::max(box0 + boxL - len, std::min(box0, box0 + boxL * 0.5f - pan * g.cP));
    };
    g.cX = place(g.boxX, g.boxW, vw, skinPanX);
    g.cY = place(g.boxY, g.boxH, vh, skinPanY);
    g.zS = H * 0.10f; g.zGap = H * 0.025f; g.zX = H * 0.035f; g.zY = H * 0.20f;  // Plus, Minus, Verschieben untereinander
    const float rx = g.boxX + g.boxW + H * 0.06f;
    g.prX = rx; g.prY = H * 0.15f; g.prP = std::floor(H * 0.0062f);
    g.toolX = rx; g.toolY = H * 0.385f; g.toolW = H * 0.45f; g.toolH = H * 0.066f;
    g.palX = rx; g.palY = H * 0.64f; g.palS = H * 0.066f;
    g.curX = rx + 8 * (g.palS + H * 0.012f) + H * 0.03f; g.curY = g.palY; g.curS = H * 0.14f;
    g.shW = H * 0.20f; g.shH = H * 0.07f;
    g.doneW = H * 0.30f; g.doneH = H * 0.08f; g.doneX = W - g.doneW - H * 0.04f; g.doneY = H * 0.035f;
    return g;
}

// ----- Zeichnen -----
// clip (ab 1.74 Zoom): nur innerhalb dieses Rechtecks zeichnen (x0, y0, x1, y1)
void Game::drawSkinView(const skins::Skin& sk, int view, float x, float y, float p, bool grid, const float* clip) {
    int vw, vh;
    skins::viewSize(view, vw, vh);
    auto crect = [&](float rx, float ry, float rw, float rh, float r, float g2, float b, float a) {
        if (clip) {
            const float x0 = std::max(rx, clip[0]), y0 = std::max(ry, clip[1]), x1 = std::min(rx + rw, clip[2]), y1 = std::min(ry + rh, clip[3]);
            if (x1 <= x0 || y1 <= y0) return;
            rx = x0; ry = y0; rw = x1 - x0; rh = y1 - y0;
        }
        rect(rx, ry, rw, rh, r, g2, b, a);
    };
    for (int r = 0; r < vh; ++r)
        for (int c = 0; c < vw; ++c) {
            const float px0 = x + c * p, py0 = y + r * p;
            if (clip && (px0 >= clip[2] || py0 >= clip[3] || px0 + p <= clip[0] || py0 + p <= clip[1])) continue;
            const skins::Hit h = skins::pick(view, c, r);
            if (h.p < 0) continue;
            const uint8_t* q = skins::px(sk, h.p, h.f, h.tu, h.tv);
            crect(px0, py0, p, p, q[0] / 255.f, q[1] / 255.f, q[2] / 255.f, 1.f);
            if (grid && p >= 8.f) {  // feines Raster (dunkler bei Teilegrenzen)
                crect(px0, py0, p, 1.f, 0.f, 0.f, 0.f, 0.18f);
                crect(px0, py0, 1.f, p, 0.f, 0.f, 0.f, 0.18f);
                const float t = std::max(2.f, std::floor(p / 12.f));
                const skins::Hit hr = skins::pick(view, c + 1, r), hd = skins::pick(view, c, r + 1);
                if (hr.p != h.p) crect(px0 + p - t, py0, t, p, 0.f, 0.f, 0.f, 0.55f);
                if (hd.p != h.p) crect(px0, py0 + p - t, p, t, 0.f, 0.f, 0.f, 0.55f);
            }
        }
}

void Game::skinClampPan() {  // Ausschnitt bleibt im Bild
    int vw, vh;
    skins::viewSize(skinView, vw, vh);
    const SkinEdGeo g = skinEdGeo();
    const float hx = g.boxW * 0.5f / g.cP, hy = g.boxH * 0.5f / g.cP;
    skinPanX = float(vw) * g.cP <= g.boxW ? vw * 0.5f : std::max(hx, std::min(float(vw) - hx, skinPanX));
    skinPanY = float(vh) * g.cP <= g.boxH ? vh * 0.5f : std::max(hy, std::min(float(vh) - hy, skinPanY));
}

void Game::drawZoomButtons(const SkinEdGeo& g) {
    const float s = g.zS;
    for (int k = 0; k < 3; ++k) {
        const float x = g.zX, y = g.zY + k * (s + g.zGap);
        const bool on = k == 2 && skinPanMode, en = k == 0 ? skinZoom < SKIN_ZOOM_MAX : (k == 1 ? skinZoom > 1 : skinZoom > 1);
        slotBox(x, y, s, on, en);
        if (on) uiBox(x, y, s, s, UB_SEL);
        const float cx = x + s * 0.5f, cy = y + s * 0.5f, a = s * 0.26f, t = s * 0.09f;
        const float c = en ? 0.95f : 0.45f;
        if (k < 2) {
            rect(cx - a, cy - t * 0.5f, 2 * a, t, c, c, c + 0.02f, 1.f);
            if (k == 0) rect(cx - t * 0.5f, cy - a, t, 2 * a, c, c, c + 0.02f, 1.f);
        } else {  // Verschieben: Kreuz mit vier Pfeilspitzen
            rect(cx - a, cy - t * 0.5f, 2 * a, t, c, c, c + 0.02f, 1.f);
            rect(cx - t * 0.5f, cy - a, t, 2 * a, c, c, c + 0.02f, 1.f);
            const float h = s * 0.10f;
            line(cx - a, cy, cx - a + h, cy - h, t * 0.8f, c, c, c, 1.f); line(cx - a, cy, cx - a + h, cy + h, t * 0.8f, c, c, c, 1.f);
            line(cx + a, cy, cx + a - h, cy - h, t * 0.8f, c, c, c, 1.f); line(cx + a, cy, cx + a - h, cy + h, t * 0.8f, c, c, c, 1.f);
            line(cx, cy - a, cx - h, cy - a + h, t * 0.8f, c, c, c, 1.f); line(cx, cy - a, cx + h, cy - a + h, t * 0.8f, c, c, c, 1.f);
            line(cx, cy + a, cx - h, cy + a - h, t * 0.8f, c, c, c, 1.f); line(cx, cy + a, cx + h, cy + a - h, t * 0.8f, c, c, c, 1.f);
        }
    }
    char z[8];
    std::snprintf(z, sizeof z, "%dX", skinZoom);
    const float zp = std::floor(H * 0.0060f);
    drawTextShadowC(z, g.zX + s * 0.5f, g.zY + 3 * (s + g.zGap), zp, 0.95f, 0.85f, 0.45f);
}

void Game::skinButton(float x, float y, float w, float h, const char* label, bool on, bool enabled, int color, float px) {
    const float tp = px > 0.f ? px : fitPx(label, w * 0.86f, std::floor(H * 0.0062f));  // px: gemeinsame Schriftgröße einer Knopfgruppe
    uiButton(x, y, w, h, label, tp, !enabled ? UB_OFF : color == 2 ? UB_RED : (color == 1 || on) ? UB_SEL : UB_PANEL);  // color: 1 Hauptknopf, 2 löschen
}

void Game::drawSkins() {
    drawBackArrow();
    if (skinEditing) { drawSkinEditor(); return; }
    const SkinOvGeo g = skinOvGeo();
    uiHeading("SKINS");
    // große Vorschau des gewählten Skins von vorn und hinten
    const skins::Skin& sel = skinOf(skinSel);
    drawSkinView(sel, skins::V_FRONT, g.pvX, g.pvY, g.pvP, false);
    drawSkinView(sel, skins::V_BACK, g.pvX + 18 * g.pvP, g.pvY, g.pvP, false);
    const float lp = std::floor(H * 0.0050f);
    drawTextShadowC("VORNE", g.pvX + 7 * g.pvP, g.pvY + 33 * g.pvP, lp, 0.79f, 0.75f, 0.88f);
    drawTextShadowC("HINTEN", g.pvX + 25 * g.pvP, g.pvY + 33 * g.pvP, lp, 0.79f, 0.75f, 0.88f);
    // Plätze: Standard und 8 eigene
    for (int i = 0; i < 9; ++i) {
        float x, y;
        skinCardRect(g, i, x, y);
        const int slot = i - 1;
        const bool used = slot < 0 || skinStore.used[slot];
        const bool chosen = slot == skinSel, active = slot == skinStore.active;
        if (chosen) uiBox(x - 4 * uiPx(), y - 4 * uiPx(), g.cs + 8 * uiPx(), g.cs + 8 * uiPx(), UB_SEL);
        panelBox(x, y, g.cs, g.cs, 0.95f);
        const float p = std::floor(g.cs * 0.72f / 32.f);
        if (used) drawSkinView(skinOf(slot), skins::V_FRONT, x + (g.cs - 14 * p) * 0.5f, y + g.cs * 0.06f, p, false);
        else {  // freier Platz: ein Plus
            const float a = g.cs * 0.20f, t = g.cs * 0.055f, cx = x + g.cs * 0.5f, cy = y + g.cs * 0.40f;
            (void)a; uiIcon(UI_PLUS, cx, cy, t, UC::LILAC);
        }
        char nm[24];
        if (slot < 0) std::snprintf(nm, sizeof nm, "%s", lang::tr("STANDARD"));
        else if (used) std::snprintf(nm, sizeof nm, lang::tr("SKIN %d"), slot + 1);
        else std::snprintf(nm, sizeof nm, "%s", lang::tr("FREI"));
        const float np = fitPx(nm, g.cs * 0.9f, std::floor(H * 0.0042f));
        drawTextShadowC(nm, x + g.cs * 0.5f, y + g.cs - 7 * np - g.cs * 0.05f, np, active ? 1.f : 0.79f, active ? 0.62f : 0.75f, active ? 0.43f : 0.88f);
        if (active) {  // im Spiel benutzt: grüner Haken oben rechts
            const float d = g.cs * 0.16f, cx = x + g.cs - d * 0.8f, cy = y + d * 0.8f, th = d * 0.22f;
            line(cx - d * 0.45f, cy, cx - d * 0.1f, cy + d * 0.35f, th, 1.f, 0.62f, 0.43f, 1.f);
            line(cx - d * 0.1f, cy + d * 0.35f, cx + d * 0.5f, cy - d * 0.35f, th, 1.f, 0.62f, 0.43f, 1.f);
        }
    }
    const bool selUsed = skinSel < 0 || skinStore.used[skinSel];
    const char* L[3] = {skinSel == skinStore.active ? "IM SPIEL" : "BENUTZEN", (skinSel >= 0 && selUsed) ? "BEARBEITEN" : "NEU", skinDelArmed ? "WIRKLICH?" : "LOESCHEN"};
    float bp = std::floor(H * 0.0062f);
    for (const char* l : {"BENUTZEN", "BEARBEITEN", "WIRKLICH?", "LOESCHEN", "IM SPIEL"}) bp = std::min(bp, fitPx(l, g.btnW * 0.86f, bp));
    skinButton(g.bx, skinBtnY(g, 0), g.btnW, g.btnH, L[0], false, selUsed && skinSel != skinStore.active, 1, bp);
    skinButton(g.bx, skinBtnY(g, 1), g.btnW, g.btnH, L[1], false, true, 0, bp);
    skinButton(g.bx, skinBtnY(g, 2), g.btnW, g.btnH, L[2], false, skinSel >= 0 && selUsed, 2, bp);
    if (clockT < skinHintUntil) {
        const char* h = "ALLE PLAETZE BELEGT";
        const float hp = fitPx(h, W * 0.4f, std::floor(H * 0.006f));
        drawTextShadowC(h, g.gx + (3 * g.cs + 2 * g.gap) * 0.5f, g.gy + 3 * g.cs + 2 * g.gap + H * 0.04f, hp, 1.f, 0.85f, 0.4f);
    }
}

void Game::drawSkinEditor() {
    const SkinEdGeo g = skinEdGeo();
    float vp = std::floor(H * 0.0062f), tp2 = vp;  // gleiche Schriftgröße je Knopfgruppe
    for (int v = 0; v < skins::VIEWS; ++v) vp = std::min(vp, fitPx(skinViewName(v), g.tabW * 0.86f, vp));
    for (int t = 0; t < ST_TOOLS; ++t) tp2 = std::min(tp2, fitPx(skinToolName(t), g.toolW * 0.86f, tp2));
    for (int v = 0; v < skins::VIEWS; ++v) skinButton(g.tabX + v * (g.tabW + H * 0.012f), g.tabY, g.tabW, g.tabH, skinViewName(v), v == skinView, true, 0, vp);
    skinButton(g.doneX, g.doneY, g.doneW, g.doneH, "FERTIG", false, true, 1);
    // Malfläche: Schachbrett als Hintergrund, darauf die Figur in der gewählten Ansicht
    panelBox(g.boxX - H * 0.01f, g.boxY - H * 0.01f, g.boxW + H * 0.02f, g.boxH + H * 0.02f, 0.9f);
    {
        const float clip[4] = {g.boxX, g.boxY, g.boxX + g.boxW, g.boxY + g.boxH};
        drawSkinView(skinWork(), skinView, g.cX, g.cY, g.cP, true, clip);
    }
    drawZoomButtons(g);
    // Vorschau: alle Seiten klein
    const float pp = g.prP;
    float x = g.prX;
    const int order[5] = {skins::V_FRONT, skins::V_RIGHT, skins::V_BACK, skins::V_LEFT, skins::V_TOP};
    for (int k = 0; k < 4; ++k) {
        int vw, vh;
        skins::viewSize(order[k], vw, vh);
        drawSkinView(skinWork(), order[k], x, g.prY, pp, false);
        x += (vw + 4) * pp;
    }
    drawSkinView(skinWork(), skins::V_TOP, x, g.prY, pp, false);
    // Werkzeuge
    for (int t = 0; t < ST_TOOLS; ++t) {
        const float tx = g.toolX + float(t % 2) * (g.toolW + H * 0.015f), ty = g.toolY + float(t / 2) * (g.toolH + H * 0.012f);
        const bool on = t == ST_MIRROR ? skinMirror : t == skinTool;
        skinButton(tx, ty, g.toolW, g.toolH, skinToolName(t), on, t != ST_UNDO || !skinUndo.empty(), 0, tp2);
    }
    // Farben
    for (int i = 0; i < 32; ++i) {
        const float px0 = g.palX + float(i % 8) * (g.palS + H * 0.012f), py0 = g.palY + float(i / 8) * (g.palS + H * 0.012f);
        const uint8_t* c = skins::paletteColor(i);
        const bool sel = c[0] == skinCol[0] && c[1] == skinCol[1] && c[2] == skinCol[2];
        rect(px0 - 2 * uiPx(), py0 - 2 * uiPx(), g.palS + 4 * uiPx(), g.palS + 4 * uiPx(), sel ? 1.f : 0.08f, sel ? 0.9f : 0.08f, sel ? 0.4f : 0.1f, 1.f);
        rect(px0, py0, g.palS, g.palS, c[0] / 255.f, c[1] / 255.f, c[2] / 255.f, 1.f);
    }
    rect(g.curX - 3 * uiPx(), g.curY - 3 * uiPx(), g.curS + 6 * uiPx(), g.curS + 6 * uiPx(), 0.9f, 0.9f, 0.92f, 1.f);
    rect(g.curX, g.curY, g.curS, g.curS, skinCol[0] / 255.f, skinCol[1] / 255.f, skinCol[2] / 255.f, 1.f);
    skinButton(g.curX, g.curY + g.curS + H * 0.02f, g.shW, g.shH, "HELLER", false);
    skinButton(g.curX, g.curY + g.curS + H * 0.02f + g.shH + H * 0.012f, g.shW, g.shH, "DUNKLER", false);
}

// ----- Bedienung -----
void Game::skinPaintAt(int view, int c, int r, bool erase) {
    auto one = [&](int v, int cc, int rr) {
        const skins::Hit h = skins::pick(v, cc, rr);
        if (h.p < 0) return;
        uint8_t* q = skins::px(skinWork(), h.p, h.f, h.tu, h.tv);
        static const uint8_t WHITE[3] = {255, 255, 255};  // ab 1.78 radiert der Radierer auf Weiß (auch den Standard-Skin)
        const uint8_t* src = erase ? WHITE : skinCol;
        q[0] = src[0]; q[1] = src[1]; q[2] = src[2];
    };
    one(view, c, r);
    if (skinMirror) { int v2, c2, r2; skins::mirrorOf(view, c, r, v2, c2, r2); one(v2, c2, r2); }
}

void Game::skinFill(int view, int c, int r) {
    const skins::Hit h0 = skins::pick(view, c, r);
    if (h0.p < 0) return;
    const uint8_t* s0 = skins::px(skinWork(), h0.p, h0.f, h0.tu, h0.tv);
    const uint8_t old[3] = {s0[0], s0[1], s0[2]};
    int vw, vh;
    skins::viewSize(view, vw, vh);
    std::vector<uint8_t> seen(size_t(vw * vh), 0);
    std::vector<std::pair<int, int>> st{{c, r}}, area;
    while (!st.empty()) {  // gleiche Farbe, gleiches Körperteil, zusammenhängend
        const auto [x, y] = st.back(); st.pop_back();
        if (x < 0 || y < 0 || x >= vw || y >= vh || seen[size_t(y * vw + x)]) continue;
        seen[size_t(y * vw + x)] = 1;
        const skins::Hit h = skins::pick(view, x, y);
        if (h.p != h0.p) continue;
        const uint8_t* q = skins::px(skinWork(), h.p, h.f, h.tu, h.tv);
        if (q[0] != old[0] || q[1] != old[1] || q[2] != old[2]) continue;
        area.push_back({x, y});
        st.push_back({x + 1, y}); st.push_back({x - 1, y}); st.push_back({x, y + 1}); st.push_back({x, y - 1});
    }
    for (const auto& a : area) skinPaintAt(view, a.first, a.second, false);
}

void Game::skinTouch(float x, float y, bool down) {
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (!skinEditing) {
        if (!down) return;
        if (backArrowHit(x, y)) { skinBack(); return; }
        const SkinOvGeo g = skinOvGeo();
        for (int i = 0; i < 9; ++i) {
            float cx, cy;
            skinCardRect(g, i, cx, cy);
            if (in(cx, cy, g.cs, g.cs)) {
                const int slot = i - 1;
                if (slot != skinSel) skinDelArmed = false;
                // freier Platz: gleich einen neuen Skin anfangen (aus dem Standard)
                if (slot >= 0 && !skinStore.used[slot] && skinSel == slot) { sfx.playFx(FX_CLICK, 0.6f); skinStartEdit(slot, skins::standard()); return; }
                skinSel = slot;
                sfx.playFx(FX_CLICK, 0.5f);
                return;
            }
        }
        const bool selUsed = skinSel < 0 || skinStore.used[skinSel];
        if (in(g.bx, skinBtnY(g, 0), g.btnW, g.btnH)) {  // benutzen
            if (selUsed && skinSel != skinStore.active) { skinStore.active = skinSel; saveSkins(); applySkinGpu(); sfx.playFx(FX_POP, 0.7f); }
            else sfx.playFx(FX_CLICK, 0.2f);
            skinDelArmed = false;
            return;
        }
        if (in(g.bx, skinBtnY(g, 1), g.btnW, g.btnH)) {  // bearbeiten bzw. neu
            skinDelArmed = false;
            sfx.playFx(FX_CLICK, 0.6f);
            if (skinSel >= 0) { skinStartEdit(skinSel, skinOf(skinSel)); return; }
            for (int k = 0; k < skins::SLOTS; ++k)  // vom Standard aus: in den ersten freien Platz
                if (!skinStore.used[k]) { skinStartEdit(k, skins::standard()); return; }
            skinHintUntil = clockT + 2.5;
            return;
        }
        if (in(g.bx, skinBtnY(g, 2), g.btnW, g.btnH) && skinSel >= 0 && selUsed) {  // löschen (zweimal tippen)
            if (!skinDelArmed) { skinDelArmed = true; sfx.playFx(FX_CLICK, 0.5f); return; }
            skinStore.used[skinSel] = false;
            skinStore.slot[size_t(skinSel)] = skins::standard();
            if (skinStore.active == skinSel) { skinStore.active = -1; applySkinGpu(); }
            skinDelArmed = false;
            saveSkins();
            sfx.playFx(FX_CLICK, 0.6f);
        }
        return;
    }
    const SkinEdGeo g = skinEdGeo();
    // Malen (auch beim Ziehen): zwischen dem letzten und dem neuen Pixel eine Linie, damit schnelle Striche keine Lücken haben
    int vw, vh;
    skins::viewSize(skinView, vw, vh);
    const int c = int(std::floor((x - g.cX) / g.cP)), r = int(std::floor((y - g.cY) / g.cP));
    const bool inBox = x >= g.boxX && x <= g.boxX + g.boxW && y >= g.boxY && y <= g.boxY + g.boxH;
    const bool onCanvas = inBox && c >= 0 && r >= 0 && c < vw && r < vh;
    if (skinPanMode && skinZoom > 1) {  // Verschieben: Ausschnitt mit dem Finger ziehen
        if (down && inBox) { skinPanSX = x; skinPanSY = y; skinPanTX = skinPanX; skinPanTY = skinPanY; skinStroke = true; return; }
        if (!down) {
            if (!skinStroke) return;
            skinPanX = skinPanTX - (x - skinPanSX) / g.cP;
            skinPanY = skinPanTY - (y - skinPanSY) / g.cP;
            skinClampPan();
            return;
        }
    }
    if (!down) {
        if (!skinStroke || !onCanvas || (skinTool != ST_PEN && skinTool != ST_ERASE)) return;
        const int n = std::max(std::abs(c - skinLastC), std::abs(r - skinLastR));
        for (int k = 1; k <= n; ++k) {
            const int cc = skinLastC + (c - skinLastC) * k / n, rr = skinLastR + (r - skinLastR) * k / n;
            skinPaintAt(skinView, cc, rr, skinTool == ST_ERASE);
        }
        skinLastC = c; skinLastR = r;
        return;
    }
    if (backArrowHit(x, y) || in(g.doneX, g.doneY, g.doneW, g.doneH)) { skinBack(); return; }
    for (int k = 0; k < 3; ++k)  // Zoom: Plus, Minus, Verschieben
        if (in(g.zX, g.zY + k * (g.zS + g.zGap), g.zS, g.zS)) {
            if (k == 0 && skinZoom < SKIN_ZOOM_MAX) ++skinZoom;
            else if (k == 1 && skinZoom > 1) { --skinZoom; if (skinZoom == 1) skinPanMode = false; }
            else if (k == 2 && skinZoom > 1) skinPanMode = !skinPanMode;
            else { sfx.playFx(FX_CLICK, 0.2f); return; }
            skinClampPan();
            sfx.playFx(FX_CLICK, 0.5f);
            return;
        }
    if (onCanvas) {
        if (skinTool == ST_PICK) {
            const skins::Hit h = skins::pick(skinView, c, r);
            if (h.p >= 0) { const uint8_t* q = skins::px(skinWork(), h.p, h.f, h.tu, h.tv); skinCol[0] = q[0]; skinCol[1] = q[1]; skinCol[2] = q[2]; skinTool = ST_PEN; sfx.playFx(FX_CLICK, 0.5f); }
            return;
        }
        if (skins::pick(skinView, c, r).p < 0) return;
        skinPushUndo();
        if (skinTool == ST_FILL) { skinFill(skinView, c, r); sfx.playFx(FX_POP, 0.4f); return; }
        skinPaintAt(skinView, c, r, skinTool == ST_ERASE);
        skinStroke = true; skinLastC = c; skinLastR = r;
        return;
    }
    for (int v = 0; v < skins::VIEWS; ++v)
        if (in(g.tabX + v * (g.tabW + H * 0.012f), g.tabY, g.tabW, g.tabH)) {
            skinView = v;
            int nw, nh; skins::viewSize(v, nw, nh);
            skinPanX = nw * 0.5f; skinPanY = nh * 0.5f; skinClampPan();  // andere Ansicht: Ausschnitt in der Mitte
            sfx.playFx(FX_CLICK, 0.5f);
            return;
        }
    for (int t = 0; t < ST_TOOLS; ++t) {
        const float tx = g.toolX + float(t % 2) * (g.toolW + H * 0.015f), ty = g.toolY + float(t / 2) * (g.toolH + H * 0.012f);
        if (!in(tx, ty, g.toolW, g.toolH)) continue;
        if (t == ST_MIRROR) skinMirror = !skinMirror;
        else if (t == ST_UNDO) { if (!skinUndo.empty()) { skinWork() = skinUndo.back(); skinUndo.pop_back(); } }
        else { skinTool = t; skinPanMode = false; }  // ein Malwerkzeug beendet das Verschieben
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    for (int i = 0; i < 32; ++i) {
        const float px0 = g.palX + float(i % 8) * (g.palS + H * 0.012f), py0 = g.palY + float(i / 8) * (g.palS + H * 0.012f);
        if (!in(px0, py0, g.palS, g.palS)) continue;
        const uint8_t* cc = skins::paletteColor(i);
        skinCol[0] = cc[0]; skinCol[1] = cc[1]; skinCol[2] = cc[2];
        if (skinTool == ST_PICK || skinTool == ST_ERASE) skinTool = ST_PEN;
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    const float sy0 = g.curY + g.curS + H * 0.02f;
    for (int k = 0; k < 2; ++k)
        if (in(g.curX, sy0 + k * (g.shH + H * 0.012f), g.shW, g.shH)) {  // heller / dunkler
            for (uint8_t& ch : skinCol) ch = uint8_t(k == 0 ? std::min(255, int(ch) + 1 + (255 - ch) / 7) : std::max(0, int(ch) - 1 - ch / 7));
            sfx.playFx(FX_CLICK, 0.5f);
            return;
        }
}

// Werte eines Gegenstands als Text (Werkzeug, Schwert, Rüstung, Essen, Brennstoff, Ofen, Stapel)
std::string Game::hbFacts(uint8_t t) const {
    const bool en = hbEn();
    std::string o;
    char b[160];
    ToolInfo ti; SwordInfo si; ArmorInfo ai;
    if (toolInfo(t, ti)) {
        static const char* CD[3] = {"SPITZHACKE", "AXT", "SCHAUFEL"}; static const char* CE[3] = {"PICKAXE", "AXE", "SHOVEL"};
        std::snprintf(b, sizeof b, en ? "%s. DURABILITY: %d USES." : "%s. HALTBARKEIT: %d EINSAETZE.", en ? CE[ti.cls] : CD[ti.cls], ti.maxDur);
        o += b;
    } else if (swordInfo(t, si)) {
        std::snprintf(b, sizeof b, en ? "SWORD. DAMAGE: %d. DURABILITY: %d HITS." : "SCHWERT. SCHADEN: %d. HALTBARKEIT: %d TREFFER.", int(si.damage * HP_SCALE), si.maxDur);
        o += b;
    } else if (isWand(t)) {  // ab 1.87 Zauberstäbe nutzen sich ab
        std::snprintf(b, sizeof b, en ? "WAND. DURABILITY: %d SPELLS." : "ZAUBERSTAB. HALTBARKEIT: %d ZAUBER.", maxDurability(t));
        o += b;
    } else if (armorInfo(t, ai)) {
        std::snprintf(b, sizeof b, en ? "ARMOR: %d POINTS. DURABILITY: %d." : "RUESTUNG: %d PUNKTE. HALTBARKEIT: %d.", ai.points, ai.maxDur);
        o += b;
        if (const char* fx = armorEffectText(t)) { o += "\n"; o += en ? lang::trTo(fx, lang::EN) : fx; }
    }
    if (const int h = foodHeal(t)) { std::snprintf(b, sizeof b, en ? "\nFOOD: HEALS %d HP." : "\nESSEN: HEILT %d HP.", int(float(h) * HP_SCALE)); o += b; }
    if (const float f = fuelTime(t); f > 0.f) { std::snprintf(b, sizeof b, en ? "\nFUEL: %d SECONDS." : "\nBRENNSTOFF: %d SEKUNDEN.", int(f)); o += b; }
    if (const uint8_t sm = smeltResult(t); sm != AIR) {
        std::snprintf(b, sizeof b, en ? "\nFURNACE MAKES: %s." : "\nIM OFEN WIRD DARAUS: %s.", en ? lang::trTo(itemName(sm), lang::EN) : itemName(sm));
        o += b;
    }
    if (anvilItem(t)) o += en ? "\nMADE AT THE ANVIL." : "\nWIRD AM AMBOSS HERGESTELLT.";  // ab 1.71
    if (stackMax(t) > 1) { std::snprintf(b, sizeof b, en ? "\nSTACKS UP TO %d." : "\nSTAPEL BIS %d.", stackMax(t)); o += b; }
    while (!o.empty() && o[0] == '\n') o.erase(0, 1);
    return o;
}

const Recipe* Game::hbRecipe(uint8_t t, uint16_t dmg) const {
    for (const Recipe& r : recipes()) if (r.out == t && r.outDmg == dmg) return &r;
    return nullptr;
}

// ab 1.95 Handbuchseite ACCESSOIRES: Plätze, Fundorte und je Accessoire eine Zeile mit Wirkung (aus accessoryDefs())
std::string Game::accessoryPage(bool en) {
    std::string s = en ?
        "Accessories are worn in the eight accessory slots next to the armour, two columns of four. Each one works while it is there, "
        "the same kind twice does not work twice. Double-tap one to put it on. The necklaces are crafted, the other accessories are only "
        "found in the chests of the underground rooms: every second chest holds one. Selected in the inventory, an accessory shows its "
        "effect below its name. After a melee hit by a creature you are invulnerable for half a second.\n" :
        "Accessoires traegt man in den acht Accessoire-Plaetzen neben der Ruestung, zwei Spalten zu je vier. Jedes wirkt, solange es dort "
        "liegt, dieselbe Sorte zweimal wirkt nicht doppelt. Doppeltippen zieht eines an. Die Ketten werden hergestellt, die anderen "
        "Accessoires findet man nur in den Truhen der unterirdischen Raeume: In jeder zweiten liegt eines. Waehlt man eines im Inventar "
        "aus, steht seine Wirkung unter dem Namen. Nach einem Nahkampftreffer durch ein Tier bist du eine halbe Sekunde unverwundbar.\n";
    for (const AccDef& a : accessoryDefs()) {
        const char* n = stackName(a.st);
        s += std::string("\n") + (en ? lang::trTo(n, lang::EN) : n) + ": " + (en ? a.en : a.de);
    }
    return s;
}

std::string Game::hbAutoBlockText(uint8_t t, bool en) const {
    const char* nm = stackName(Stack{t, 1, 0});
    const char* de = nullptr; const char* e2 = nullptr;
    if (t == GRASS || isGrassB(t)) { de = "Erde, auf der Gras waechst. Abgebaut gibt es Erde. Das Gras breitet sich auf benachbarte Erde aus, wenn Licht darauf faellt."; e2 = "Dirt with grass growing on it. Mined, it gives dirt. The grass spreads to neighbouring dirt that gets light."; }
    else if (t == DIRT) { de = "Der Boden unter dem Gras. Mit der Schaufel geht es am schnellsten. Liegt Erde im Licht neben Gras, waechst es darauf."; e2 = "The ground under the grass. Fastest with a shovel. Dirt in the light next to grass gets overgrown."; }
    else if (t == STONE) { de = "Das Gestein unter der Erde. Braucht eine Spitzhacke und gibt dann Bruchstein."; e2 = "The rock under the dirt. Needs a pickaxe and then gives cobblestone."; }
    else if (t == COBBLE) { de = "Was beim Abbauen von Stein uebrig bleibt. Guter Baublock und Zutat fuer Werkzeuge, Ofen und Treppen."; e2 = "What is left when you mine stone. A good building block and ingredient for tools, furnace and stairs."; }
    else if (t == SAND) { de = "Liegt an Straenden und in der Wueste. Mit der Schaufel am schnellsten."; e2 = "Found on beaches and in the desert. Fastest with a shovel."; }
    else if (t == GRAVEL) { de = "Lockeres Gestein an Ufern und in Hoehlen. Mit der Schaufel am schnellsten."; e2 = "Loose rock on shores and in caves. Fastest with a shovel."; }
    else if (t == GLASS) { de = "Durchsichtiger Block aus Sand, im Ofen gebrannt. Fuer Fenster. Daraus auch Glasscheiben, Glastreppen und Glasstufen."; e2 = "See-through block of sand fired in the furnace. For windows. Also makes glass panes, glass stairs and glass slabs."; }
    else if (t == SANDSTONE) { de = "Fester Stein aus Sand, unter der Wueste und am Strand. Mit der Spitzhacke abbauen."; e2 = "Solid rock of sand, under the desert and on beaches. Mine it with a pickaxe."; }
    else if (isLog(t)) { de = "Stamm eines Baums. Mit der Axt geht es schneller. An der Werkbank werden daraus Bretter."; e2 = "Trunk of a tree. Faster with an axe. At the crafting table it makes planks."; }
    else if (isLeaves(t)) { de = "Laub eines Baums. Faellt der Stamm, verwelkt es nach und nach. Laesst manchmal einen Setzling fallen."; e2 = "Leaves of a tree. When the trunk is gone, they wither bit by bit. Sometimes drop a sapling."; }
    else if (isPlanks(t)) { de = "Bretter aus Holz: Baublock und Zutat fuer Stoecke, Werkbank, Truhen, Tueren, Treppen, Stufen und Moebel."; e2 = "Wooden planks: a building block and ingredient for sticks, crafting table, chests, doors, stairs, slabs and furniture."; }
    else if (isSaplingB(t)) { de = "Auf Gras oder Erde gepflanzt waechst daraus mit der Zeit ein Baum dieser Art."; e2 = "Planted on grass or dirt it grows into a tree of this kind over time."; }
    else if (isGate(t)) { de = "Tor fuer Zaeune: verbindet sich mit ihnen und geht beim Antippen auf und zu."; e2 = "Gate for fences: connects to them and opens and closes when you tap it."; }
    else if (isStairs(t)) { de = "Treppe: Man geht sie ohne Springen hinauf. Haengt auch umgedreht an der Decke und bildet an Ecken Eckstuecke."; e2 = "Stairs: you walk up them without jumping. Can also hang upside down from the ceiling and form corner pieces."; }
    else if (isSlab(t)) { de = "Halber Block: fuer flache Daecher, Wege und Absaetze."; e2 = "Half block: for flat roofs, paths and ledges."; }
    else if (hbNameHas(nm, "ZIEGEL")) { de = "Gemauerte Ziegel aus dem Gestein: ein Baublock fuer Mauern und Haeuser. Daraus auch Treppen und Stufen."; e2 = "Bricks made from the rock: a building block for walls and houses. Also makes stairs and slabs."; }
    else if (isOreB(t)) { de = "Erz im Gestein. Braucht eine Spitzhacke, die stark genug ist."; e2 = "Ore in the rock. Needs a strong enough pickaxe."; }
    else { de = "Gestein beziehungsweise Baublock. Mit der Spitzhacke abbauen. Daraus entstehen Ziegel, Treppen und Stufen."; e2 = "Rock or building block. Mine it with a pickaxe. It makes bricks, stairs and slabs."; }
    std::string body = en ? e2 : de;
    const std::string f = hbFacts(t);
    if (!f.empty()) body += "\n" + f;
    return body;
}

void Game::hbAutoBlocks(std::vector<HbItem>& L) const {
    const bool en = hbEn();
    std::set<std::pair<int, int>> have;
    std::set<std::string> names;
    for (const HbItem& h : L) { if (h.item) have.insert({int(h.item), int(h.dmg)}); names.insert(h.title); }
    std::vector<uint8_t> T;
    for (int t = 1; t < 256; ++t) {
        const uint8_t b = uint8_t(t);
        if (!isBlockType(b) || isItem(b) || have.count({t, 0})) continue;
        const char* nm = stackName(Stack{b, 1, 0});
        if (!nm || !*nm) continue;
        const std::string title = en ? lang::trTo(nm, lang::EN) : nm;
        if (names.count(title)) continue;  // hat schon eine eigene Seite (über die Kachel)
        T.push_back(b);
    }
    std::stable_sort(T.begin(), T.end(), [](uint8_t a, uint8_t b) { return bookSortKey(a) < bookSortKey(b); });
    for (uint8_t t : T) {
        HbItem h;
        h.item = t;
        const char* nm = stackName(Stack{t, 1, 0});
        h.title = en ? lang::trTo(nm, lang::EN) : nm;
        h.body = hbAutoBlockText(t, en);
        h.recipe = hbRecipe(t, 0) != nullptr;
        L.push_back(h);
    }
}

std::vector<Game::HbItem> Game::hbList(int cat) const {
    const bool en = hbEn();
    std::vector<HbItem> L;
    auto title = [&](uint8_t item, uint16_t dmg, const char* de, const char* e2) -> std::string {
        if (de) return en ? e2 : de;
        const char* n = stackName(Stack{item, 1, dmg});
        return en ? lang::trTo(n, lang::EN) : n;
    };
    if (cat == 0 || cat == 2) {
        for (const hb::Entry& e : (cat == 0 ? hb::basics() : hb::blocks())) {
            // ab 2.18 Xbox: ohne die Seiten zur Touch-Steuerung und zum Export (gibt es dort nicht); die Controller-Seite steht vorn
            if (!kTouchUi && e.titleDe && (std::strcmp(e.titleDe, "STEUERUNG") == 0 || std::strcmp(e.titleDe, "WELTEN EXPORTIEREN UND IMPORTIEREN") == 0 ||
                                           std::strcmp(e.titleDe, "TASTATUR UND MAUS") == 0 || std::strcmp(e.titleDe, "DELVEHOLLOW AUF DEM MAC") == 0)) continue;  // (ab 2.25: auf der Xbox gibt es keine Tastatur)
            HbItem h;
            h.item = e.item; h.dmg = e.dmg; h.tile = e.tile;
            h.title = title(e.item, e.dmg, e.titleDe, e.titleEn);
            h.body = en ? e.en : e.de;
            if (e.item == ACCESSORY) h.body = accessoryPage(en);  // ab 1.95 aus der Liste aller Accessoires
            h.recipe = cat == 2 && hbRecipe(e.item, e.dmg) != nullptr;
            if (!kTouchUi && cat == 0 && e.titleDe && std::strcmp(e.titleDe, "CONTROLLER UND XBOX") == 0) { L.insert(L.begin(), h); continue; }
            if (kMac && cat == 0 && e.titleDe && std::strcmp(e.titleDe, "DELVEHOLLOW AUF DEM MAC") == 0) { L.insert(L.begin(), h); continue; }  // ab 2.27 Mac: diese Seite vorn
            L.push_back(h);
        }
        if (cat == 2) hbAutoBlocks(L);  // ab 2.32 alle übrigen Blöcke
    } else if (cat == 1) {
        std::vector<uint8_t> T;
        for (int t = 1; t < 256; ++t) if (isItem(uint8_t(t))) T.push_back(uint8_t(t));
        std::stable_sort(T.begin(), T.end(), [](uint8_t a, uint8_t b) { return bookSortKey(a) < bookSortKey(b); });
        for (uint8_t t : T) {
            if (t == ACCESSORY) continue;  // ab 1.95 alle zusammen auf der Seite ACCESSOIRES (Grundlagen)
            if (t == XITEM) {  // ab 1.75 Höhlenfunde: je Sorte ein Eintrag
                for (int k = XI_HEART; k < XI_END; ++k) {  // ab 1.76 ohne Spinnenseide
                    if (k == XI_SALT) continue;  // ab 1.82: wird beim Laden zu Salz
                    if (k == XI_LOCKPICK_REMOVED) continue;  // ab 2.09: den Dietrich gibt es nicht mehr
                    if (isGlassShapeX(uint16_t(k)) && glassShapeColor(uint16_t(k)) >= 0) continue;  // ab 1.93: je ein Eintrag für Glastreppe und Glasstufe
                    HbItem h;
                    h.item = t; h.dmg = uint16_t(k);
                    h.title = title(t, h.dmg, nullptr, nullptr);
                    const char *de = nullptr, *e2 = nullptr;
                    hb::xitemDesc(k, de, e2);
                    h.body = en ? e2 : de;
                    h.recipe = hbRecipe(t, h.dmg) != nullptr;
                    L.push_back(h);
                }
                continue;
            }
            if (t == FURNITURE) {  // ab 1.69: Sägetisch und je Möbelart ein Eintrag (Symbol in Eiche)
                for (int k : {int(FK_SAWTABLE), int(FK_CHAIR), int(FK_STOOL), int(FK_TABLE), int(FK_DRESSER), int(FK_BENCH), int(FK_COUCH)}) {
                    HbItem h;
                    h.item = t; h.dmg = furnDmg(k, 0);
                    h.title = title(t, h.dmg, nullptr, nullptr);
                    const char *de = nullptr, *e2 = nullptr;
                    hb::furnDesc(k, de, e2);
                    h.body = en ? e2 : de;
                    h.recipe = hbRecipe(t, h.dmg) != nullptr;
                    L.push_back(h);
                }
                {   // ab 1.73 Möbel aus Kunststoff (ein Eintrag für alle Arten und Farben)
                    HbItem h;
                    h.item = t; h.dmg = furnDmgPlastic(FK_CHAIR, 0);
                    h.title = en ? "PLASTIC FURNITURE" : "KUNSTSTOFFMOEBEL";
                    h.body = en ? "Chair, stool, table, dresser, bench and couch like the wooden furniture, in all 14 plastic colours. Made at the crafting table only from granulate in the colour of the furniture: stool 4, chair 6, table 8, bench 8, dresser 12, couch 8 plus 3 cloth."
                                : "Stuhl, Hocker, Tisch, Kommode, Bank und Couch wie die Holzmoebel, in allen 14 Kunststofffarben. Entstehen an der Werkbank nur aus Granulat in der Farbe des Moebels: Hocker 4, Stuhl 6, Tisch 8, Bank 8, Kommode 12, Couch 8 und 3 Stoff.";
                    h.recipe = hbRecipe(t, h.dmg) != nullptr;
                    L.push_back(h);
                }
                continue;
            }
            HbItem h;
            h.item = t;
            h.title = title(t, 0, nullptr, nullptr);
            const char *de = nullptr, *e2 = nullptr;
            hb::itemDesc(t, de, e2);
            h.body = de ? (en ? e2 : de) : "";
            const std::string f = hbFacts(t);
            if (!f.empty()) h.body += (h.body.empty() ? "" : "\n") + f;
            h.recipe = hbRecipe(t, 0) != nullptr;
            L.push_back(h);
            if (t == BALLOON) {  // ab 1.74 das Floß (ein Eintrag für alle Holzarten)
                HbItem r;
                r.item = t; r.dmg = raftDmg(0);
                r.title = title(t, r.dmg, nullptr, nullptr);
                r.body = en ? "Floats on water: tap open water to put it down, tap it to get on, steer like walking. Made at the crafting table from 4 logs, 4 planks, 2 sticks and 1 cloth, in all seven wood types."
                            : "Schwimmt auf dem Wasser: auf offenes Wasser tippen setzt es ab, Antippen zum Aufsteigen, gesteuert wird wie beim Gehen. Entsteht an der Werkbank aus 4 Holzstaemmen, 4 Brettern, 2 Stoecken und 1 Stoff, in allen sieben Holzarten.";
                r.recipe = hbRecipe(t, r.dmg) != nullptr;
                L.push_back(r);
            }
        }
    } else {
        for (int m = 0; m < MOB_COUNT; ++m) {
            const hb::MobText& mt = hb::mobText(m);
            HbItem h;
            h.tile = hb::mobIconTile(m);
            h.title = en ? mt.nameEn : mt.nameDe;
            char b[64];
            const float mhp = m == MOB_SPIDER ? SPIDER_HP : m == MOB_QUEEN ? QUEEN_HP : (m == MOB_TROLL || m == MOB_YETI) ? MOB_MAX_HP * 1.5f : m == MOB_WALKER ? WALKER_HP : m == MOB_EYE ? EYE_HP : m == MOB_WARDEN ? WARDEN_HP : m == MOB_ORCA ? ORCA_HP : MOB_MAX_HP;  // ab 1.73 (ab 1.90 Orca) (ab 1.74 Yeti wie Troll, ab 1.75 Spinnen, ab 1.81 Schwefeltiefe)
            std::snprintf(b, sizeof b, en ? "\nHEALTH: %d HP." : "\nLEBEN: %d HP.", int(mhp));
            h.body = std::string(en ? mt.en : mt.de) + b;
            L.push_back(h);
        }
    }
    return L;
}

// Text in Zeilen umbrechen (feste Zeichenbreite); \n beginnt eine neue Zeile, Absätze bekommen eine Leerzeile
std::vector<std::string> Game::wrapText(const std::string& s, int maxChars) {
    std::vector<std::string> out;
    size_t p = 0;
    while (p <= s.size()) {
        size_t nl = s.find('\n', p);
        if (nl == std::string::npos) nl = s.size();
        const std::string para = s.substr(p, nl - p);
        std::string line, word;
        auto flushWord = [&]() {
            if (word.empty()) return;
            if (!line.empty() && int(line.size() + 1 + word.size()) > maxChars) { out.push_back(line); line.clear(); }
            while (int(word.size()) > maxChars) { out.push_back(word.substr(0, size_t(maxChars))); word.erase(0, size_t(maxChars)); }
            line += (line.empty() ? "" : " ") + word;
            word.clear();
        };
        for (char c : para) { if (c == ' ') flushWord(); else word.push_back(c); }
        flushWord();
        out.push_back(line);
        if (nl < s.size()) out.push_back("");  // Absatz
        p = nl + 1;
    }
    while (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}

Game::HbGeo Game::hbGeo() const {
    HbGeo g;
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    g.tabY = ay; g.tabH = as;
    const float tgap = H * 0.02f, avail = W - 2.f * (ax + as + H * 0.04f);
    g.tabW = std::min(H * 0.40f, (avail - 3.f * tgap) / 4.f);
    const float tx0 = (W - (4.f * g.tabW + 3.f * tgap)) * 0.5f;
    for (int c = 0; c < HB_CATS; ++c) g.tabX[c] = tx0 + float(c) * (g.tabW + tgap);
    const float top = ay + as + H * 0.035f, bottom = H * 0.97f;
    g.navS = H * 0.075f;
    g.lx = ax; g.ly = top; g.lw = std::min(W * 0.36f, H * 0.80f);
    g.rowH = (bottom - top - g.navS - H * 0.02f) / float(HB_ROWS);
    g.navY = bottom - g.navS;
    g.prevX = g.lx; g.nextX = g.lx + g.lw - g.navS;
    g.px = g.lx + g.lw + H * 0.035f; g.py = top; g.pw = W - H * 0.035f - g.px; g.ph = bottom - top;
    g.tPrevX = g.px + g.pw - 2.f * g.navS - H * 0.03f; g.tNextX = g.px + g.pw - g.navS - H * 0.015f;
    return g;
}

void Game::hbIcon(const HbItem& h, float x, float y, float s) {
    if (h.item) drawStack(Stack{h.item, 1, h.dmg}, x, y, s);
    else if (h.tile == -2) {  // Wegpunkt-Raute
        const float cx = x + s * 0.5f, cy = y + s * 0.5f, m = s * 0.38f;
        triangle(cx, cy - m * 1.15f, cx - m * 0.8f, cy, cx + m * 0.8f, cy, 0.05f, 0.05f, 0.07f, 1.f);
        triangle(cx - m * 0.8f, cy, cx + m * 0.8f, cy, cx, cy + m * 1.15f, 0.05f, 0.05f, 0.07f, 1.f);
        const float mi = m * 0.72f;
        triangle(cx, cy - mi * 1.15f, cx - mi * 0.8f, cy, cx + mi * 0.8f, cy, 1.f, 0.82f, 0.18f, 1.f);
        triangle(cx - mi * 0.8f, cy, cx + mi * 0.8f, cy, cx, cy + mi * 1.15f, 0.93f, 0.68f, 0.10f, 1.f);
    } else if (h.tile == TILE_MM_HEAD_F || h.tile == TILE_TR0 + SKN_HEAD_F || h.tile == TILE_YT0 + SKN_HEAD_F) texRectSub(x + s * 0.1f, y + s * 0.1f, s * 0.8f, s * 0.8f, h.tile, 0.f, 0.f, 0.5f, 0.5f);  // ab 1.72 Mumie: Gesicht 8x8 oben links
    else if (h.tile >= 0) texRect(x + s * 0.1f, y + s * 0.1f, s * 0.8f, s * 0.8f, h.tile);
}

// Ergebnis: Zeilen und Zeilen je Seite des rechten Textfelds (für das Blättern im Text)
void Game::hbTextLayout(const HbGeo& g, const HbItem& h, float& tx, float& ty, float& px, int& perPage, std::vector<std::string>& lines) const {
    px = std::max(1.f, std::floor(H * 0.0050f));
    const float pad = H * 0.03f;
    tx = g.px + pad;
    ty = g.py + pad + H * 0.11f + H * 0.02f;               // unter Symbol und Titel
    if (h.recipe) ty += 3.f * H * 0.068f + H * 0.035f;     // unter dem Rezept
    const int maxChars = std::max(10, int((g.pw - 2.f * pad) / (6.f * px)));
    lines = wrapText(h.body, maxChars);
    const float lineH = 7.f * px + px * 3.5f;
    perPage = std::max(1, int((g.py + g.ph - g.navS - H * 0.03f - ty) / lineH));
}

void Game::drawHandbook() {
    const HbGeo g = hbGeo();
    drawBackArrow();
    const float tabPx = stablePx([&](std::vector<std::string>& o) { for (int c = 0; c < HB_CATS; ++c) o.push_back(lang::tr(hbCatName(c))); },
                                 g.tabW * 0.82f, std::floor(H * 0.0048f));
    for (int c = 0; c < HB_CATS; ++c) {
        uiButton(g.tabX[c], g.tabY, g.tabW, g.tabH, hbCatName(c), tabPx, c == hbCat ? UB_SEL : UB_PANEL);
    }
    const std::vector<HbItem> L = hbList(hbCat);
    const int pages = std::max(1, (int(L.size()) + HB_ROWS - 1) / HB_ROWS);
    hbPage = std::max(0, std::min(pages - 1, hbPage));
    hbSel = std::max(0, std::min(int(L.size()) - 1, hbSel));
    // Liste
    panelBox(g.lx - H * 0.01f, g.ly - H * 0.01f, g.lw + H * 0.02f, g.navY - g.ly + H * 0.005f);
    float rowPx = std::max(1.f, std::floor(H * 0.0048f));
    for (int k = 0; k < HB_ROWS && hbPage * HB_ROWS + k < int(L.size()); ++k)  // ab 2.34 auf der Seite alle gleich groß
        rowPx = std::min(rowPx, fitPx(L[size_t(hbPage * HB_ROWS + k)].title.c_str(), g.lw - g.rowH * 0.86f - H * 0.03f, rowPx));
    for (int k = 0; k < HB_ROWS; ++k) {
        const int i = hbPage * HB_ROWS + k;
        if (i >= int(L.size())) break;
        const float y = g.ly + float(k) * g.rowH;
        if (i == hbSel) uiBox(g.lx, y, g.lw, g.rowH - H * 0.006f, UB_SEL);
        else if (k % 2 == 0) uiBox(g.lx, y, g.lw, g.rowH - H * 0.006f, UB_SLOT, 0.55f);
        const float is = g.rowH * 0.86f;
        hbIcon(L[size_t(i)], g.lx + H * 0.006f, y + (g.rowH - H * 0.006f - is) * 0.5f, is);
        const float tx = g.lx + is + H * 0.02f;
        const float tp = fitPx(L[size_t(i)].title.c_str(), g.lx + g.lw - tx - H * 0.01f, rowPx);
        const float* tc = i == hbSel ? UC::INK : UC::CREAM;
        drawText(L[size_t(i)].title.c_str(), tx, y + (g.rowH - H * 0.006f - 7 * tp) * 0.5f, tp, tc[0], tc[1], tc[2], 1.f);
    }
    // Blättern in der Liste
    auto arrowBtn = [&](float x, float y, float s, bool left, bool enabled) { uiArrowBtn(x, y, s, left, enabled); };
    arrowBtn(g.prevX, g.navY, g.navS, true, hbPage > 0);
    arrowBtn(g.nextX, g.navY, g.navS, false, hbPage < pages - 1);
    char pb[32];
    std::snprintf(pb, sizeof pb, "%d / %d", hbPage + 1, pages);
    const float pp = std::max(1.f, std::floor(H * 0.0050f));
    drawTextShadowC(pb, g.lx + g.lw * 0.5f, g.navY + (g.navS - 7 * pp) * 0.5f, pp, 0.79f, 0.75f, 0.88f);
    // Text rechts
    panelBox(g.px, g.py, g.pw, g.ph);
    if (L.empty()) return;
    const HbItem& h = L[size_t(hbSel)];
    const float pad = H * 0.03f, bigS = H * 0.11f;
    hbIcon(h, g.px + pad, g.py + pad, bigS);
    const float titlePx = fitPx(h.title.c_str(), g.pw - bigS - 3.f * pad, std::floor(H * 0.0066f));
    drawTextShadowC(h.title.c_str(), g.px + pad + bigS + pad + (g.pw - bigS - 3.f * pad) * 0.5f, g.py + pad + (bigS - 7 * titlePx) * 0.5f, titlePx, 1.f, 0.96f, 0.91f);
    if (h.recipe) {  // Rezept als Gitter mit Pfeil und Ergebnis
        const Recipe* r = hbRecipe(h.item, h.dmg);
        const float cs = H * 0.068f, gx = g.px + pad, gy = g.py + pad + bigS + H * 0.02f;
        // ab 1.71 nur die Zutaten mit Menge (kein Muster mehr), bis zu drei je Reihe, mittig zum Pfeil
        Ingr ing[9];
        const int ni = recipeIngredients(*r, ing);
        const int rows = (ni + 2) / 3;
        for (int k = 0; k < ni && k < 9; ++k) {  // ab 1.71 bis zu neun (Schattenrüstung: sieben)
            const float x = gx + float(k % 3) * cs, y = gy + cs * 1.5f - float(rows) * cs * 0.5f + float(k / 3) * cs;
            slotBox(x + 1, y + 1, cs - 2);
            drawStack(Stack{ing[k].t, uint8_t(ing[k].n), ing[k].d}, x + 1, y + 1, cs - 2);
        }
        const float ax = gx + 3.f * cs + H * 0.02f, ay = gy + cs * 1.5f, aw = cs * 0.9f, th = cs * 0.12f;
        rect(ax, ay - th * 0.5f, aw, th, 0.79f, 0.75f, 0.88f, 1.f);
        line(ax + aw, ay, ax + aw - cs * 0.28f, ay - cs * 0.25f, th, 0.79f, 0.75f, 0.88f, 1.f);
        line(ax + aw, ay, ax + aw - cs * 0.28f, ay + cs * 0.25f, th, 0.79f, 0.75f, 0.88f, 1.f);
        const float ox = ax + aw + H * 0.02f, oy = gy + cs;
        slotBox(ox, oy, cs);
        drawStack(Stack{r->out, r->n, r->outDmg}, ox, oy, cs);
        if (r->n > 1) { char nb[8]; std::snprintf(nb, sizeof nb, "%d", int(r->n)); drawText(nb, ox + cs + H * 0.012f, oy + cs * 0.5f - 3.5f * pp, pp, 1.f, 0.96f, 0.91f, 1.f); }
    }
    float tx, ty, px;
    int per;
    std::vector<std::string> lines;
    hbTextLayout(g, h, tx, ty, px, per, lines);
    const int tpages = std::max(1, (int(lines.size()) + per - 1) / per);
    hbTextPage = std::max(0, std::min(tpages - 1, hbTextPage));
    const float lineH = 7.f * px + px * 3.5f;
    for (int k = 0; k < per; ++k) {
        const size_t i = size_t(hbTextPage * per + k);
        if (i >= lines.size()) break;
        drawText(lines[i].c_str(), tx, ty + float(k) * lineH, px, 0.79f, 0.75f, 0.88f, 1.f);
    }
    if (tpages > 1) {
        arrowBtn(g.tPrevX, g.py + g.ph - g.navS - H * 0.015f, g.navS, true, hbTextPage > 0);
        arrowBtn(g.tNextX, g.py + g.ph - g.navS - H * 0.015f, g.navS, false, hbTextPage < tpages - 1);
    }
}

void Game::handbookTap(float x, float y) {
    const HbGeo g = hbGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (backArrowHit(x, y)) { handbookBack(); return; }
    for (int c = 0; c < HB_CATS; ++c)
        if (in(g.tabX[c], g.tabY, g.tabW, g.tabH)) {
            if (c != hbCat) { hbCat = c; hbPage = 0; hbSel = 0; hbTextPage = 0; pad.fsel = -1; }
            sfx.playFx(FX_CLICK, 0.6f);
            return;
        }
    const int n = int(hbList(hbCat).size());
    const int pages = std::max(1, (n + HB_ROWS - 1) / HB_ROWS);
    if (in(g.prevX, g.navY, g.navS, g.navS)) { if (hbPage > 0) { --hbPage; sfx.playFx(FX_CLICK, 0.5f); } return; }
    if (in(g.nextX, g.navY, g.navS, g.navS)) { if (hbPage < pages - 1) { ++hbPage; sfx.playFx(FX_CLICK, 0.5f); } return; }
    for (int k = 0; k < HB_ROWS; ++k) {
        const int i = hbPage * HB_ROWS + k;
        if (i >= n) break;
        if (in(g.lx, g.ly + float(k) * g.rowH, g.lw, g.rowH)) { hbSel = i; hbTextPage = 0; sfx.playFx(FX_CLICK, 0.5f); return; }
    }
    const float ny = g.py + g.ph - g.navS - H * 0.015f;
    if (in(g.tPrevX, ny, g.navS, g.navS)) { if (hbTextPage > 0) { --hbTextPage; sfx.playFx(FX_CLICK, 0.5f); } return; }
    if (in(g.tNextX, ny, g.navS, g.navS)) { ++hbTextPage; sfx.playFx(FX_CLICK, 0.5f); return; }  // (wird beim Zeichnen begrenzt)
}

const std::vector<int>& Game::tabSliders(int t) {
    static const std::vector<int> S[OPT_TABS] = {{6, 16, 13}, {0, 15, 3, 4, 17, 5}, {1, 2, 7, 8, 9, 10, 14, 11, 12}};  // ab 2.18 Größe der Anzeige und Transparenz unter ALLGEMEIN, Gamma unter GRAFIK  // Regler 16 (ab 1.91): Größe der Anzeige, ab 1.92 unter GRAFIK
    return S[t];
}

const std::vector<int>& Game::tabToggles(int t) {
    // ab 2.19 RAYTRACING (15) unter GRAFIK neben SCHATTEN; dafür steht die FPS-ANZEIGE (3) jetzt unter ALLGEMEIN bei Uhr und
    // Koordinaten (GRAFIK bleibt bei zwei vollen Reihen)
#if defined(DVH_UWP) || defined(DVH_MAC)
#define TAB_GENERAL {1, 0, 4, 3, 2, 7, 11, 9}
#else
#define TAB_GENERAL {1, 0, 4, 3, 2, 7, 23, 11, 9}  // ab 2.34 VIBRATION (23) nur auf Mobilgeräten
#endif
    static const std::vector<int> T[OPT_TABS] = {TAB_GENERAL, {5, 6, 10, 12, 15, 21, 16}, {8}};  // ab 2.32 ohne SCHATTEN (13), AUTO-AUFLOESUNG (14) und den Reiter EFFEKTE; WOLKEN (21) unter GRAFIK  // ab 2.29 eigener Reiter EFFEKTE für GLUEHEN, FILMLOOK, LICHTFARBEN, NEBEL (in 2.28 als dritte Reihe unter GRAFIK), WOLKEN und WIND; GRAFIK hat wieder zwei volle Reihen  // ab 2.21 WELLEN unter GRAFIK, dafür die Leistungsanzeige unter ALLGEMEIN  // ab 2.11 Leistungsanzeige unter GRAFIK; ab 2.13 SCHATTEN
    return T[t];
}

Game::OptGeo Game::optGeo() const {
    OptGeo g;
    g.w = std::min(W * 0.84f, H * 1.45f);
    g.x0 = (W - g.w) * 0.5f;
    g.trackY = H * 0.031f; g.trackH = H * 0.024f; g.btn = H * 0.048f;
    for (bool& b : g.sVis) b = false;
    for (bool& b : g.tVis) b = false;
    for (float& v : g.rowY) v = 0.f;
    for (float& v : g.togX) v = 0.f;
    for (float& v : g.togYs) v = 0.f;
    const auto& S = tabSliders(optTab);
    const auto& T = tabToggles(optTab);
    const float gap = H * 0.022f;
    // Reihen zu je drei Schaltern unter den Reglern; ab 2.13 bei mehr als sechs zu je vier (eine kürzere letzte Reihe mittig)
    const size_t perRow = T.size() > 6 ? 4 : 3;
    g.togW = (g.w - float(perRow - 1) * gap) / float(perRow); g.togH = H * 0.090f;
    // ab 1.85: Platz für die Schalter freihalten (im Sound-Reiter stehen 9 Regler und ein Schalter); werden die Reihen dadurch
    // enger, werden die Regler im selben Verhältnis kleiner
    const size_t togRows = (T.size() + perRow - 1) / perRow;
    const float togArea = T.empty() ? 0.f : H * 0.035f + float(togRows) * g.togH + float(togRows - 1) * H * 0.025f;
    const float y0 = H * 0.175f, nS = float(std::max<size_t>(1, S.size()));
    // ab 2.32 aus dem Spiel geöffnet: unten mittig SPIEL VERLASSEN, der Inhalt endet dafür etwas höher
    const float yEnd = optFromGame ? H * 0.835f : H * 0.925f;
    if (optFromGame) { g.quitW = std::min(H * 0.52f, g.w * 0.5f); g.quitH = H * 0.075f; g.quitX = (W - g.quitW) * 0.5f; g.quitY = H * 0.895f; }
    const float stepFree = std::min(H * 0.098f, (yEnd - y0) / nS);  // ab 1.73: 9 Regler im Sound-Reiter
    const float step = std::min(stepFree, (yEnd - togArea - y0) / nS);
    g.k = std::max(0.6f, step / stepFree);
    g.trackY *= g.k; g.trackH *= g.k; g.btn *= g.k;
    for (size_t k = 0; k < S.size(); ++k) { g.rowY[S[k]] = y0 + float(k) * step; g.sVis[S[k]] = true; }
    const float ty0 = S.empty() ? y0 : y0 + float(S.size()) * step + H * 0.035f;
    for (size_t k = 0; k < T.size(); ++k) {  // eine nicht volle Reihe (auch ein einzelner Schalter) steht in der Mitte
        const size_t row = k / perRow, inRow = std::min(perRow, T.size() - row * perRow);
        const float rowX0 = g.x0 + float(perRow - inRow) * (g.togW + gap) * 0.5f;
        g.togX[T[k]] = rowX0 + float(k % perRow) * (g.togW + gap);
        g.togYs[T[k]] = ty0 + float(row) * (g.togH + H * 0.025f);
        g.tVis[T[k]] = true;
    }
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    g.tabY = ay; g.tabH = as;
    const float tgap = H * 0.02f, avail = W - 2.f * (ax + as + H * 0.04f);
    const float nT = float(OPT_TABS);  // ab 2.29 vier Reiter
    g.tabW = std::min(H * 0.46f, (avail - (nT - 1.f) * tgap) / nT);
    const float tx0 = (W - (nT * g.tabW + (nT - 1.f) * tgap)) * 0.5f;
    for (int t = 0; t < OPT_TABS; ++t) g.tabX[t] = tx0 + float(t) * (g.tabW + tgap);
    return g;
}

// ab 2.18 Schrift der Regler-Beschriftung und ihre Oberkante: immer ganz über dem Schieber (bis 2.17 ragte sie bei manchen
// Bildgrößen, z. B. 1920 x 1080, ein Stück in den Schieber hinein)
float Game::optLabelPx(const OptGeo& g) const {
    const float lp = stablePx([&](std::vector<std::string>& o) {  // größte Werte: längste Texte (in allen Rubriken gleich groß)
        for (int i = 0; i < OPT_SLIDERS; ++i) { const OptRange r = const_cast<Game*>(this)->optRange(i); o.push_back(fmt1(r.fmt, unsigned(r.hi))); }
    }, g.w, std::floor(H * 0.0048f));
    return g.k < 1.f ? std::max(1.f, std::floor(lp * g.k + 0.25f)) : lp;  // ab 1.85: engere Reihen, kleinere Schrift
}

float Game::optLabelY(const OptGeo& g, int i, float lpS) const {
    float tx, tw, ty;
    optTrack(g, i, tx, tw, ty);
    return ty - H * 0.006f * g.k - 7.f * lpS;
}

void Game::optStep(int i, int dir) {  // [-]/[+] bzw. links/rechts am Controller
    const OptRange r = optRange(i);
    const int old = *r.v;
    *r.v = std::max(r.lo, std::min(r.hi, *r.v + r.step * dir));
    if (*r.v == old) return;
    applyOptions();
    sfx.playFx(FX_CLICK, 0.6f);
}

Game::OptRange Game::optRange(int i) {
    switch (i) {
        case 0: return {&viewR, VIEW_MIN, VIEW_MAX, 1, 1, "SICHTWEITE: %d CHUNKS"};
        case 1: return {&volumePct, 0, 100, 5, 1, "GESAMTLAUTSTAERKE: %d"};
        case 2: return {&musicPct, 0, 100, 5, 1, "MUSIK: %d"};
        case 3: return {&fpsLimit, FPS_MIN, FPS_MAX, 10, 5, "FPS-LIMIT: %d"};
        case 4: return {&brightPct, 0, 100, 5, 1, "HELLIGKEIT: %d"};
        case 5: return {&fovDeg, FOV_MIN, FOV_MAX, 5, 1, "SICHTFELD: %d GRAD"};
        case 6: return {&lookPct, 0, 100, 5, 1, "BLICKEMPFINDLICHKEIT: %d"};
        case 13: return {&uiTransPct, 0, 100, 5, 1, "TRANSPARENZ DER OBERFLAECHE: %d"};
        case 14: return {&sndPct[SoundSystem::SC_WEATHER], 0, 100, 5, 1, "WETTER: %d"};  // ab 1.73
        case 15: return {&renderPct, RENDER_MIN, 100, 5, 5, "RENDERQUALITAET: %d"};  // ab 1.79
        case 16: return {&hudPct, HUD_MIN, HUD_MAX, 5, 5, "GROESSE DER ANZEIGE: %d"};  // ab 1.91
        case 17: return {&gammaPct, GAMMA_MIN, GAMMA_MAX, 5, 5, "GAMMA: %d"};  // ab 2.18
        default: {
            static const char* F[SND_CATS] = {"BLOECKE UND SCHRITTE: %d", "TIERE: %d", "KAMPF UND ZAUBER: %d", "WASSER UND UMGEBUNG: %d",
                                              "EINSAMMELN: %d", "MENUES UND KNOEPFE: %d", "WETTER: %d"};
            const int c = std::max(0, std::min(SND_CATS - 2, i - 7));
            return {&sndPct[c], 0, 100, 5, 1, F[c]};
        }
    }
}

float Game::optFrac(int i) {
    const OptRange r = optRange(i);
    return float(*r.v - r.lo) / float(r.hi - r.lo);
}

void Game::setOptionFromX(int i, float x) {
    const OptGeo g = optGeo();
    float tx, tw, ty;
    optTrack(g, i, tx, tw, ty);
    const float f = std::max(0.f, std::min(1.f, (x - tx) / tw));
    const OptRange r = optRange(i);
    *r.v = r.lo + r.drag * int(std::lround(f * float(r.hi - r.lo) / float(r.drag)));
    applyOptions();
}

// Schalter i: Name (obere Zeile) und Wert (untere Zeile)
void Game::optToggleText(int i, const char*& name, const char*& value) const {
    if (i == 0) { name = "KOORDINATEN"; value = showCoords ? "AN" : "AUS"; }
    else if (i == 1) { name = "SPRACHE"; value = lang::current() == lang::EN ? "ENGLISCH" : "DEUTSCH"; }
    else if (i == 2) { name = "AUTO-SPRINGEN"; value = autoJump ? "AN" : "AUS"; }
    else if (i == 3) { name = "FPS-ANZEIGE"; value = showFps ? "AN" : "AUS"; }
    else if (i == 4) { name = "UHR"; value = showClock ? "AN" : "AUS"; }
    else if (i == 5) { name = "LEISTUNGSMODUS"; value = perfLevel >= 2 ? "HOCH" : perfLevel == 1 ? "MITTEL" : "AUS"; }  // ab 2.07 drei Stufen
    else if (i == 6) { name = "TEXTURDREHUNG"; value = texRotate ? "AN" : "AUS"; }
    else if (i == 8) { name = "MUSIK"; value = musicAlways ? "IMMER" : "NORMAL"; }  // ab 1.85
    else if (i == 9) { name = "LEISTUNGSANZEIGE"; value = showPerf ? "AN" : "AUS"; }  // ab 1.96
    else if (i == 10) { name = "LOD"; value = lodOn ? "AN" : "AUS"; }  // ab 1.99
    else if (i == 11) { name = "SPIELERNAME"; value = playerName.empty() ? "-" : playerName.c_str(); }  // ab 2.03
    else if (i == 12) { name = "KONTRAST"; value = contrastHigh ? "HOCH" : "NORMAL"; }  // ab 2.06
    else if (i == 13) { name = "SCHATTEN"; value = shadowsOn ? "AN" : "AUS"; }  // ab 2.13
    else if (i == 14) { name = "AUTO-AUFLOESUNG"; value = dynResOn ? "AN" : "AUS"; }  // ab 2.18
    else if (i == 15) { name = "RAYTRACING"; value = rtLevel() == 2 ? "ULTRA" : (rtOn ? "AN" : "AUS"); }  // ab 2.19; ab 2.24 drei Stufen
    else if (i == 16) { name = "WELLEN"; value = wavesOn ? "AN" : "AUS"; }  // ab 2.21
    else if (i == 17) { name = "GLUEHEN"; value = fxGlowOn ? "AN" : "AUS"; }  // ab 2.28
    else if (i == 18) { name = "FILMLOOK"; value = fxFilmOn ? "AN" : "AUS"; }
    else if (i == 19) { name = "LICHTFARBEN"; value = fxLightOn ? "AN" : "AUS"; }
    else if (i == 20) { name = "NEBEL"; value = fxFogOn ? "AN" : "AUS"; }
    else if (i == 21) { name = "WOLKEN"; value = fxCloudsOn ? "REALISTISCH" : "NORMAL"; }  // ab 2.29
    else if (i == 22) { name = "WIND"; value = fxWindOn ? "AN" : "AUS"; }
    else if (i == 23) { name = "VIBRATION"; value = vibrateOn ? "AN" : "AUS"; }  // ab 2.34
    else { name = "BLICK UMKEHREN"; value = invertLook ? "AN" : "AUS"; }
}

bool Game::optToggleOn(int i) const {
    switch (i) {
        case 0: return showCoords; case 1: return true; case 2: return autoJump; case 3: return showFps;
        case 4: return showClock; case 5: return lowPerf; case 6: return texRotate; case 8: return musicAlways; case 9: return showPerf; case 10: return lodOn; case 11: return true; case 12: return contrastHigh; case 13: return shadowsOn; case 14: return dynResOn; case 15: return rtOn; case 16: return wavesOn; case 17: return fxGlowOn; case 18: return fxFilmOn; case 19: return fxLightOn; case 20: return fxFogOn; case 21: return fxCloudsOn; case 22: return fxWindOn; case 23: return vibrateOn; default: return invertLook;
    }
}

void Game::drawOptions() {
    const OptGeo g = optGeo();
    drawBackArrow();
    if (g.quitW > 0.f) {  // ab 2.32 SPIEL VERLASSEN: speichert und führt ins Hauptmenü
        const char* q = "SPIEL VERLASSEN";
        const float qp = fitPx(lang::tr(q), g.quitW * 0.86f, std::floor(H * 0.0048f));
        uiBox(g.quitX, g.quitY, g.quitW, g.quitH, UB_PANEL);
        drawTextC(q, g.quitX + g.quitW * 0.5f, g.quitY + (g.quitH - 7.f * qp) * 0.5f, qp, UC::PINK[0], UC::PINK[1], UC::PINK[2], 1.f);
    }
    const float tabPx = stablePx([&](std::vector<std::string>& o) { for (int t = 0; t < OPT_TABS; ++t) o.push_back(lang::tr(optTabName(t))); },
                                 g.tabW * 0.82f, std::floor(H * 0.0048f));
    for (int t = 0; t < OPT_TABS; ++t) {  // Reiter: gewählter orange, die anderen dunkel
        uiButton(g.tabX[t], g.tabY, g.tabW, g.tabH, optTabName(t), tabPx, t == optTab ? UB_SEL : UB_PANEL);
    }
    const float lpS = optLabelPx(g);
    for (int i = 0; i < OPT_SLIDERS; ++i) {
        if (!g.sVis[i]) continue;
        const OptRange r = optRange(i);
        char buf[64];
        std::snprintf(buf, sizeof buf, lang::tr(r.fmt), *r.v);
        drawTextShadowC(buf, W * 0.5f, optLabelY(g, i, lpS), lpS, 1.f, 0.96f, 0.91f);  // ab 2.18 immer mit Abstand über dem Regler
        float tx, tw, ty;
        optTrack(g, i, tx, tw, ty);
        const float f = optFrac(i), my = ty + g.btn * 0.5f;
        // ab 2.34 Schiene dunkel, bis zum Schieber orange; der Schieber creme, die Knöpfe [-] und [+] dunkel
        uiBox(tx, my - g.trackH * 0.5f, tw, g.trackH, UB_PANEL);
        const float e = std::max(2.f, std::floor(g.trackH * 0.25f));
        rect(tx + e, my - g.trackH * 0.5f + e, (tw - 2.f * e) * f, g.trackH - 2.f * e, UC::ORANGE[0], UC::ORANGE[1], UC::ORANGE[2], 1.f);
        const float kw = H * 0.030f * g.k;
        uiBoxC(tx + tw * f - kw * 0.5f, ty, kw, g.btn, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], 1.f);
        const float bxm = g.x0, bxp = g.x0 + g.w - g.btn, ip = g.btn * 0.055f;
        uiBox(bxm, ty, g.btn, g.btn, UB_PANEL);
        uiBox(bxp, ty, g.btn, g.btn, UB_PANEL);
        uiIcon(UI_MINUS, bxm + g.btn * 0.5f, my, ip, UC::ORANGE);
        uiIcon(UI_PLUS, bxp + g.btn * 0.5f, my, ip, UC::ORANGE);
    }
    const float togPx = stablePx([&](std::vector<std::string>& o) {  // alle Namen und alle möglichen Werte
        for (const char* s : {"KOORDINATEN", "SPRACHE", "AUTO-SPRINGEN", "FPS-ANZEIGE", "UHR", "LEISTUNGSMODUS", "TEXTURDREHUNG", "BLICK UMKEHREN", "LEISTUNGSANZEIGE", "LOD", "SPIELERNAME", "AUTO-AUFLOESUNG", "KONTRAST", "SCHATTEN", "RAYTRACING", "WELLEN", "ULTRA", "HOCH", "MITTEL",
                              "GLUEHEN", "FILMLOOK", "LICHTFARBEN", "NEBEL", "WOLKEN", "WIND", "REALISTISCH",
                              "AN", "AUS", "DEUTSCH", "ENGLISCH", "MUSIK", "NORMAL", "IMMER"}) o.push_back(lang::tr(s));
    }, g.togW * 0.88f, std::floor(H * 0.0048f));
    for (int i = 0; i < OPT_TOGGLES; ++i) {  // Schalter (ab 1.97 alle grau)
        if (!g.tVis[i]) continue;
        const bool on = optToggleOn(i);
        const float togY = g.togYs[i];
        uiBox(g.togX[i], togY, g.togW, g.togH, UB_PANEL);  // ab 2.34 der Zustand steht unten: an orange, aus creme
        const char *nm, *val;
        optToggleText(i, nm, val);
        const float tp = togPx, lineGap = tp * 3.f, top = togY + (g.togH - (14.f * tp + lineGap)) * 0.5f;
        drawTextC(nm, g.togX[i] + g.togW * 0.5f, top, tp, UC::LILAC[0], UC::LILAC[1], UC::LILAC[2], 1.f);
        const float* vc = on && i != 1 && i != 11 ? UC::ORANGE : UC::CREAM;
        drawTextC(val, g.togX[i] + g.togW * 0.5f, top + 7.f * tp + lineGap, tp, vc[0], vc[1], vc[2], 1.f);
    }
    if (kbOpen && kbFor == 3) {  // ab 2.03 Name im Mehrspieler
        rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f);
        drawTextShadowC(now() < nameBadUntil ? "DIESER NAME IST NICHT ERLAUBT" : "DEIN NAME IM MEHRSPIELER", W * 0.5f, H * 0.12f, std::max(2.f, std::floor(H * 0.0060f)), 1.f, 0.9f, 0.5f);
        drawKeyboard();
    }
}

void Game::optionsTap(float x, float y) {
    if (kbOpen && kbFor == 3) { keyboardTap(x, y); return; }  // ab 2.03 Name im Mehrspieler
    const OptGeo g = optGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (backArrowHit(x, y)) { leaveOptions(); return; }
    if (g.quitW > 0.f && in(g.quitX, g.quitY, g.quitW, g.quitH)) {  // ab 2.32 SPIEL VERLASSEN
        fromPause = false;
        leaveOptions();       // zurück ins Spiel (speichert die Einstellungen) ...
        if (invOpen) closeInventory();
        pad.fsel = -1;
        goMenuSoon();         // ... und von dort gespeichert ins Hauptmenü
        return;
    }
    for (int t = 0; t < OPT_TABS; ++t)
        if (in(g.tabX[t], g.tabY, g.tabW, g.tabH)) {
            if (t != optTab) { optTab = t; pad.fsel = -1; }
            sfx.playFx(FX_CLICK, 0.6f);
            return;
        }
    for (int i = 0; i < OPT_TOGGLES; ++i)
        if (g.tVis[i] && in(g.togX[i], g.togYs[i], g.togW, g.togH)) {
            if (i == 0) showCoords = !showCoords;
            else if (i == 1) lang::current() = lang::current() == lang::EN ? lang::DE : lang::EN;
            else if (i == 2) autoJump = !autoJump;
            else if (i == 3) showFps = !showFps;
            else if (i == 4) showClock = !showClock;
            else if (i == 5) { perfLevel = (perfLevel + 1) % 3; applyOptions(); world.markAllChunks(); }  // Blätter anders: alles neu bauen (ab 2.07 AUS -> MITTEL -> HOCH)
            else if (i == 6) { texRotate = !texRotate; applyOptions(); world.markAllChunks(); }  // ab 1.67: Kacheln anders: alles neu bauen
            else if (i == 8) setMusicAlways(!musicAlways);  // ab 1.85
            else if (i == 9) showPerf = !showPerf;  // ab 1.96
            else if (i == 10) lodOn = !lodOn;  // ab 1.99 (umgestellt wird im nächsten Bild, siehe lodUpdate)
            else if (i == 12) contrastHigh = !contrastHigh;  // ab 2.06
            else if (i == 13) shadowsOn = !shadowsOn;  // ab 2.13
            else if (i == 14) { dynResOn = !dynResOn; dynPct = renderPct; }  // ab 2.18
            else if (i == 15) setRtLevel(rtLevel() == 0 ? 1 : (rtLevel() == 1 && !rtxFailed ? 2 : 0));  // ab 2.19 (die Shader werden vor dem nächsten Bild neu gebaut); ab 2.24 AUS -> AN -> ULTRA
            else if (i == 16) wavesOn = !wavesOn;  // ab 2.21
            else if (i == 17) fxGlowOn = !fxGlowOn;  // ab 2.28 (Programme und Zwischenbilder entstehen im nächsten Bild)
            else if (i == 18) fxFilmOn = !fxFilmOn;
            else if (i == 19) fxLightOn = !fxLightOn;
            else if (i == 20) fxFogOn = !fxFogOn;
            else if (i == 21) fxCloudsOn = !fxCloudsOn;  // ab 2.29
            else if (i == 22) fxWindOn = !fxWindOn;
            else if (i == 23) vibrateOn = !vibrateOn;  // ab 2.34 (beim Einschalten gleich zu spüren, siehe touchDown)
            else if (i == 11) { kbFor = 3; kbText = playerName; kbOpen = true; pad.fsel = -1; sfx.playFx(FX_CLICK, 0.6f); return; }  // ab 2.03 Name
            else invertLook = !invertLook;  // ab 1.68
            saveOptions();
            sfx.playFx(FX_CLICK, 0.6f);
            return;
        }
    for (int i = 0; i < OPT_SLIDERS; ++i) {
        if (!g.sVis[i]) continue;
        float tx, tw, ty;
        optTrack(g, i, tx, tw, ty);
        if (in(g.x0, ty, g.btn, g.btn) || in(g.x0 + g.w - g.btn, ty, g.btn, g.btn)) {  // [-] / [+]
            optStep(i, x < W * 0.5f ? -1 : 1);
            return;
        }
        if (in(tx - H * 0.02f, ty - H * 0.02f, tw + H * 0.04f, g.btn + H * 0.04f)) {  // Regler antippen/ziehen
            optDrag = i;
            setOptionFromX(i, x);
            return;
        }
    }
}

void Game::leaveOptions() {
    saveOptions();
    sfx.playFx(FX_CLICK, 0.6f);
    optDrag = -1;
    if (optFromGame) { optFromGame = false; mode = fromPause ? Mode::PAUSE : Mode::PLAY; fromPause = false; return; }
    mode = Mode::MENU;
}

void Game::drawLoading() {
    const MenuGeo m = menuGeo();
    drawTitle(H * 0.12f, std::max(2.f, std::floor(m.titlePx * 0.8f)));
    char buf[64];
    if (travelLoad) std::snprintf(buf, sizeof buf, lang::tr("%s WIRD GELADEN"), lang::tr(travelLoad == 1 ? "SCHWEFELBRUCH" : "OBERWELT"));  // ab 1.85 Weltwechsel
    else std::snprintf(buf, sizeof buf, lang::tr(loadExisting ? "%s WIRD GELADEN" : "%s WIRD ERSTELLT"), worldName(curSlot).c_str());  // ab 1.68 mit Namen
    drawTextShadowC(buf, W * 0.5f, H * 0.43f, fitPx(buf, W * 0.9f, std::floor(H * 0.0066f)), 1.f, 0.96f, 0.91f);
    std::snprintf(buf, sizeof buf, lang::tr("SEED: %u"), loadingSeed());
    if (loadingSeed() != 0u || loadStage != -2) drawTextShadowC(buf, W * 0.5f, H * 0.52f, fitPx(buf, W * 0.9f, std::floor(H * 0.0048f)), 0.79f, 0.75f, 0.88f);
    const float bw = std::min(W * 0.8f, H * 1.0f), bh = std::floor(H * 0.050f), bx = std::floor((W - bw) * 0.5f), by = std::floor(H * 0.64f), e = std::max(2.f, std::floor(H * 0.0055f));
    const float pr = std::max(0.f, std::min(1.f, loadProgress()));
    uiBox(bx, by, bw, bh, UB_PANEL);
    rect(bx + 2 * e, by + 2 * e, (bw - 4 * e) * pr, bh - 4 * e, UC::ORANGE[0], UC::ORANGE[1], UC::ORANGE[2], 1.f);
    // ab 2.34 Prozent und Stufe zusammen unter dem Balken
    std::snprintf(buf, sizeof buf, lang::tr("%d PROZENT"), int(pr * 100.f + 0.5f));
    const std::string st = std::string(lang::tr(loadStageText())) + " - " + buf;
    drawTextShadowC(st.c_str(), W * 0.5f, by + bh + H * 0.035f, fitPx(st.c_str(), W * 0.9f, std::floor(H * 0.0048f)), 0.79f, 0.75f, 0.88f);
}

void Game::beginUi() {
    uiFlush();
    screenViewport();  // ab 1.73 sicherer Bereich; ab 1.79 im Zwischenbild dessen ganze Fläche (Sonne, Mond und Sterne)
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(3);
    glDisableVertexAttribArray(4);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glUseProgram(progUi);
    glUniform2f(uRes, (float)W, (float)H);
    glUniform1i(uTexU, 0);
    glUniform1f(uUseTex, 0.f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glEnableVertexAttribArray(0);
}

void Game::renderMenuContent() {
    if (mode == Mode::LOADING) drawLoading(); else if (mode == Mode::OPTIONS) drawOptions(); else if (mode == Mode::STATS) drawStats(); else if (mode == Mode::ACHIEVE) drawAch(); else if (mode == Mode::CREATE) drawCreate();
    else if (mode == Mode::WORLDS) drawWorlds(); else if (mode == Mode::MULTI) drawMulti(); else if (mode == Mode::HANDBOOK) drawHandbook(); else if (mode == Mode::SKINS) drawSkins(); else if (mode == Mode::PAUSE) drawPause(); else if (mode == Mode::GALLERY) drawGallery(); else drawMenu();
}

// ab 2.35 Hintergrund des Weltmenüs (und der Seiten, die daraus oder aus dem Inventar geöffnet werden): die Sicht des Spielers.
// Das Spiel steht, daher wird sie einmal gezeichnet und als Bild behalten (das schont Akku und Grafikchip). Im Mehrspieler läuft
// die Welt weiter: dort in jedem Bild neu.
void Game::overlayShot() {
    if (ovlShot && ovlTex && ovlW == W && ovlH == H && !mpActive()) return;
    overlayRender = true;
    render();
    overlayRender = false;
    uiFade = 1.f;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
    if (!ovlTex) glGenTextures(1, &ovlTex);
    glBindTexture(GL_TEXTURE_2D, ovlTex);
    if (ovlW != W || ovlH != H || !ovlShot) {
        glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, insL, insB, W, H, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, insL, insB, W, H);
    glBindTexture(GL_TEXTURE_2D, tex);
    ovlW = W; ovlH = H; ovlShot = true;
}

void Game::drawOverlayBackground() {
    const float w = float(W), h = float(H);
    const float v[8] = {0.f, 0.f, w, 0.f, 0.f, h, w, h}, uv[8] = {0.f, 1.f, 1.f, 1.f, 0.f, 0.f, 1.f, 0.f};
    uiFlush();
    glBindTexture(GL_TEXTURE_2D, ovlTex);
    uiQuad(v, uv, 1.f, 1.f, 1.f, 1.f);
    uiFlush();
    glBindTexture(GL_TEXTURE_2D, tex);
    rect(0.f, 0.f, w, h, 0.07f, 0.05f, 0.12f, mode == Mode::PAUSE ? 0.35f : 0.58f);  // abgedunkelt; auf den Seiten mit freier Schrift mehr
}

void Game::renderMenu() {
    if (mode == Mode::LOADING && loadStage == 4 && loadWarm > 0) {  // ab 2.33 die Welt schon zeichnen, zu sehen ist weiter der Ladebildschirm
        --loadWarm;
        warmRender = true;
        render();
        warmRender = false;
    }
    const bool overlay = gameOverlay() && worldInit;  // ab 2.35
    if (overlay) overlayShot();
    glViewport(insL, insB, W, H);  // ab 1.73 sicherer Bereich
    glClearColor(0.12f, 0.12f, 0.13f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    beginUi();
    if (overlay) drawOverlayBackground(); else drawStoneBackground();
    renderMenuContent();
    drawPadFocus();
    glDisableVertexAttribArray(0);
}

// ab 1.73: sichere Ränder (Systemleisten und Kameraausschnitt) über JNI abfragen; nur ab Android 15, vorher legt das System
// das Fenster selbst neben die Leisten
void Game::queryInsets() {
    if (!app || !app->activity || app->activity->sdkVersion < 35) { insL = insT = insR = insB = 0; return; }
    JNIEnv* env = nullptr;
    JavaVM* vm = app->activity->vm;
    if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return;
    auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
    jobject act = app->activity->clazz;
    jclass ac = env->GetObjectClass(act);
    jmethodID gw = ac ? env->GetMethodID(ac, "getWindow", "()Landroid/view/Window;") : nullptr;
    jobject win = (!bad() && gw) ? env->CallObjectMethod(act, gw) : nullptr;
    jclass wc = (!bad() && win) ? env->FindClass("android/view/Window") : nullptr;
    jmethodID gd = (!bad() && wc) ? env->GetMethodID(wc, "getDecorView", "()Landroid/view/View;") : nullptr;
    jobject decor = (!bad() && gd) ? env->CallObjectMethod(win, gd) : nullptr;
    jclass vc = (!bad() && decor) ? env->FindClass("android/view/View") : nullptr;
    jmethodID gri = (!bad() && vc) ? env->GetMethodID(vc, "getRootWindowInsets", "()Landroid/view/WindowInsets;") : nullptr;
    jobject ins = (!bad() && gri) ? env->CallObjectMethod(decor, gri) : nullptr;
    if (!bad() && ins) {
        jclass tc = env->FindClass("android/view/WindowInsets$Type");
        jmethodID sb = (!bad() && tc) ? env->GetStaticMethodID(tc, "systemBars", "()I") : nullptr;
        jmethodID dc = (!bad() && tc) ? env->GetStaticMethodID(tc, "displayCutout", "()I") : nullptr;
        const jint mask = (sb && dc && !bad()) ? (env->CallStaticIntMethod(tc, sb) | env->CallStaticIntMethod(tc, dc)) : 0;
        jclass ic = (!bad() && mask) ? env->FindClass("android/view/WindowInsets") : nullptr;
        jmethodID gi = (!bad() && ic) ? env->GetMethodID(ic, "getInsets", "(I)Landroid/graphics/Insets;") : nullptr;
        jobject r = (!bad() && gi) ? env->CallObjectMethod(ins, gi, mask) : nullptr;
        if (!bad() && r) {
            jclass rc = env->FindClass("android/graphics/Insets");
            if (!bad() && rc) {
                jfieldID fl = env->GetFieldID(rc, "left", "I"), ft = env->GetFieldID(rc, "top", "I"), fr = env->GetFieldID(rc, "right", "I"), fb = env->GetFieldID(rc, "bottom", "I");
                if (!bad() && fl && ft && fr && fb) {
                    insL = std::max(0, int(env->GetIntField(r, fl))); insT = std::max(0, int(env->GetIntField(r, ft)));
                    insR = std::max(0, int(env->GetIntField(r, fr))); insB = std::max(0, int(env->GetIntField(r, fb)));
                }
                env->DeleteLocalRef(rc);
            }
            env->DeleteLocalRef(r);
        }
        if (ic) env->DeleteLocalRef(ic);
        if (tc) env->DeleteLocalRef(tc);
        env->DeleteLocalRef(ins);
    }
    bad();
    if (vc) env->DeleteLocalRef(vc);
    if (decor) env->DeleteLocalRef(decor);
    if (wc) env->DeleteLocalRef(wc);
    if (win) env->DeleteLocalRef(win);
    if (ac) env->DeleteLocalRef(ac);
    vm->DetachCurrentThread();
}

// ab 2.34: kurze Vibration über den Systemdienst. Dienst und Effekte werden einmal geholt und behalten; ohne Motor, ohne Erlaubnis
// oder nach einem Fehler bleibt es still. Als Spiel angemeldet (USAGE_GAME), damit die Systemeinstellung für Medien gilt.
void Game::haptic(int kind) {
    if (!vibrateOn || hapticState < 0) return;
#if !defined(DVH_UWP) && !defined(DVH_MAC)
    if (!app || !app->activity) return;
    JNIEnv* env = nullptr;
    JavaVM* vm = app->activity->vm;
    if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return;
    auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
    if (hapticState == 0) {
        hapticState = -1;
        jclass ac = env->GetObjectClass(app->activity->clazz);
        jmethodID gs = ac ? env->GetMethodID(ac, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;") : nullptr;
        jstring nm = (!bad() && gs) ? env->NewStringUTF("vibrator") : nullptr;
        jobject vib = (!bad() && nm) ? env->CallObjectMethod(app->activity->clazz, gs, nm) : nullptr;
        jclass vc = (!bad() && vib) ? env->FindClass("android/os/Vibrator") : nullptr;
        jmethodID hv = (!bad() && vc) ? env->GetMethodID(vc, "hasVibrator", "()Z") : nullptr;
        const bool motor = !bad() && hv && env->CallBooleanMethod(vib, hv);
        jmethodID run = (!bad() && motor) ? env->GetMethodID(vc, "vibrate", "(Landroid/os/VibrationEffect;Landroid/media/AudioAttributes;)V") : nullptr;
        jclass bc = (!bad() && run) ? env->FindClass("android/media/AudioAttributes$Builder") : nullptr;
        jmethodID bi = (!bad() && bc) ? env->GetMethodID(bc, "<init>", "()V") : nullptr;
        jmethodID su = (!bad() && bi) ? env->GetMethodID(bc, "setUsage", "(I)Landroid/media/AudioAttributes$Builder;") : nullptr;
        jmethodID bb = (!bad() && su) ? env->GetMethodID(bc, "build", "()Landroid/media/AudioAttributes;") : nullptr;
        jobject bo = (!bad() && bb) ? env->NewObject(bc, bi) : nullptr;
        if (!bad() && bo) { env->CallObjectMethod(bo, su, jint(14)); bad(); }  // USAGE_GAME
        jobject attr = bo ? env->CallObjectMethod(bo, bb) : nullptr;
        jclass ec = (!bad() && attr) ? env->FindClass("android/os/VibrationEffect") : nullptr;
        jobject fx[2] = {nullptr, nullptr};
        if (!bad() && ec) {
            if (app->activity->sdkVersion >= 29) {  // auf den Motor abgestimmte Effekte: EFFECT_TICK, EFFECT_CLICK
                jmethodID cp = env->GetStaticMethodID(ec, "createPredefined", "(I)Landroid/os/VibrationEffect;");
                if (!bad() && cp) for (int i = 0; i < 2; ++i) { fx[i] = env->CallStaticObjectMethod(ec, cp, jint(i == 0 ? 2 : 0)); if (bad()) fx[i] = nullptr; }
            } else {
                jmethodID os = env->GetStaticMethodID(ec, "createOneShot", "(JI)Landroid/os/VibrationEffect;");
                if (!bad() && os) for (int i = 0; i < 2; ++i) { fx[i] = env->CallStaticObjectMethod(ec, os, jlong(i == 0 ? 10 : 25), jint(i == 0 ? 70 : 160)); if (bad()) fx[i] = nullptr; }
            }
        }
        if (fx[0] && fx[1]) {
            hapticVib = env->NewGlobalRef(vib);
            hapticAttr = env->NewGlobalRef(attr);
            for (int i = 0; i < 2; ++i) hapticFx[i] = env->NewGlobalRef(fx[i]);
            hapticRun = run;
            if (!bad() && hapticVib && hapticAttr && hapticFx[0] && hapticFx[1]) hapticState = 1;
        }
    }
    if (hapticState == 1) {
        env->CallVoidMethod(hapticVib, hapticRun, hapticFx[kind == HAPTIC_HIT ? 0 : 1], hapticAttr);
        if (bad()) hapticState = -1;
    }
    bad();
    vm->DetachCurrentThread();
#else
    (void)kind;
#endif
}

int Game::startBiomeId(int i) {
    static const int ID[NUM_START_BIOMES] = {-1, int(wgen::FOREST), int(wgen::SAVANNA), int(wgen::DESERT), int(wgen::RUBY_FOREST),
                                             int(wgen::AZURE_FOREST), int(wgen::RUST_WOOD), int(wgen::TUNDRA)};  // ab 1.89 Rosthain statt Ascheöde
    return ID[std::max(0, std::min(NUM_START_BIOMES - 1, i))];
}

const char* Game::startBiomeName(int id) {
    switch (id) {
        case int(wgen::FOREST): return "WALD";
        case int(wgen::SAVANNA): return "SONNENHEIDE";  // ab 1.72 (vorher Savanne)
        case int(wgen::DESERT): return "WUESTE";
        case int(wgen::RUBY_FOREST): return "RUBINWALD";
        case int(wgen::AZURE_FOREST): return "AZURWALD";
        case int(wgen::RUST_WOOD): return "ROSTHAIN";  // ab 1.89
        case int(wgen::TUNDRA): return "WINTERWALD";
        default: return "ZUFAELLIG";
    }
}

Game::CreateGeo Game::createGeo() const {  // ab 1.68 mit Namensfeld oben; ZURÜCK ist der Pfeil oben links
    CreateGeo g;
    g.w = std::min(W * 0.92f, H * 1.75f); g.x = (W - g.w) * 0.5f; g.h = H * 0.080f;  // ab 1.97 ohne Hinweise darunter: etwas höher, enger gesetzt
    const float gap = H * 0.04f;
    g.colW = (g.w - gap) * 0.5f; g.colX[0] = g.x; g.colX[1] = g.x + g.colW + gap;
    g.nameY = H * 0.195f;
    for (int r = 0; r < CREATE_ROWS; ++r) g.rowY[r] = H * (0.31f + 0.102f * float(r));  // ab 2.32 wieder fünf Zeilen (2.20 bis 2.31: sechs, 0,088)
    g.btnW = H * 0.50f; g.btnY = H * 0.865f;
    g.createX = (W - g.btnW) * 0.5f;
    g.exportX = g.deleteX = -1.f;
    if (createExisting && !kWorldFiles) {  // ab 2.18 Xbox: zwei Knöpfe, links LOESCHEN, rechts SPEICHERN
        const float gp = H * 0.06f;
        g.deleteX = W * 0.5f - gp * 0.5f - g.btnW;
        g.createX = W * 0.5f + gp * 0.5f;
    } else if (createExisting) {  // ab 2.11 drei Knöpfe: links EXPORTIEREN, Mitte LOESCHEN, rechts SPEICHERN
        const float gp = H * 0.04f;
        g.btnW = std::min(H * 0.50f, (g.w - 2.f * gp) / 3.f);
        g.deleteX = (W - g.btnW) * 0.5f;
        g.exportX = g.deleteX - gp - g.btnW;
        g.createX = g.deleteX + g.btnW + gp;
    }
    return g;
}

// Feld (Spalte c, Zeile r): Text auf dem Knopf, an/aus und ob es antippbar ist (ab 1.97 ohne Hinweis darunter)
void Game::createCell(int c, int r, char* buf, size_t n, bool& on, bool& enabled) const {
    using lang::tr;
    enabled = true;
    if (r == 4 && c == 1) {  // ab 1.72 Wetter
        static const char* M[3] = {"NORMAL", "IMMER AN", "IMMER AUS"};
        on = newCfg.weather != 0;
        std::snprintf(buf, n, "%s: %s", tr("WETTER"), tr(M[newCfg.weather]));
        return;
    }
    if (r == 4) {  // ab 1.71 Tag/Nacht (ab 1.72 links, rechts daneben das Wetter)
        static const char* M[3] = {"NORMAL", "IMMER TAG", "IMMER NACHT"};
        on = newCfg.dayMode != 0;
        std::snprintf(buf, n, "%s: %s", tr("TAG/NACHT"), tr(M[newCfg.dayMode]));
        return;
    }
    if (r == 3) {  // ab 1.70 Testmodi
        on = c == 0 ? newCfg.noclip : newCfg.xray;
        std::snprintf(buf, n, "%s: %s", tr(c == 0 ? "NOCLIP" : "X-RAY"), tr(on ? "AN" : "AUS"));
        return;
    }
    if (c == 0) {
        static const char* NAME[3] = {"ALLE ROHSTOFFE", "UNENDLICH LEBEN UND MANA", "INVENTAR BEHALTEN"};  // ab 1.87 mit Mana
        on = r == 0 ? newCfg.craft : (r == 1 ? newCfg.immortal : newCfg.keep);
        std::snprintf(buf, n, "%s: %s", tr(NAME[r]), tr(on ? "AN" : "AUS"));
        return;
    }
    on = false;
    if (r == 0) {
        on = newCfg.peaceful;
        std::snprintf(buf, n, "%s: %s", tr("SCHWIERIGKEIT"), tr(newCfg.peaceful ? "FRIEDLICH" : "NORMAL"));
    } else if (r == 1) {
        std::snprintf(buf, n, "%s: %s", tr("START-BIOM"), tr(startBiomeName(newCfg.biome)));
        enabled = !createExisting;
    } else {
        if (createExisting) std::snprintf(buf, n, "SEED: %u", createSeedShown);
        else if (seedText.empty()) std::snprintf(buf, n, "SEED: %s", tr("ZUFAELLIG"));
        else std::snprintf(buf, n, "SEED: %s", seedText.c_str());
        enabled = !createExisting;
    }
}

// "NAME: WERT" mittig, Name in Flieder, Wert creme oder orange (hot); off = nicht änderbar
void Game::uiPair(const char* t, float cx, float y, float px, bool hot, bool en) {
    const char* c = std::strstr(t, ": ");
    if (!c) { drawTextC(t, cx, y, px, UC::CREAM[0], UC::CREAM[1], UC::CREAM[2], en ? 1.f : 0.6f); return; }
    const std::string a(t, size_t(c - t) + 1), b(c + 2);
    const float x0 = std::floor(cx - textW(t, px) * 0.5f);
    const float* v = hot ? UC::ORANGE : UC::CREAM;
    drawText(a.c_str(), x0, y, px, UC::LILAC[0], UC::LILAC[1], UC::LILAC[2], en ? 1.f : 0.6f);
    drawText(b.c_str(), x0 + float(a.size() + 1) * 6.f * px, y, px, v[0], v[1], v[2], en ? 1.f : 0.6f);
}

void Game::drawCreate() {
    const CreateGeo g = createGeo();
    char buf[64];
    // alle Knöpfe in derselben, festen Schriftgröße: gemessen an allen Texten, die dort je stehen können
    const float cellPx = stablePx([&](std::vector<std::string>& o) {
        using lang::tr;
        auto two = [&](const char* a, const char* b) { o.push_back(std::string(tr(a)) + ": " + tr(b)); };
        for (const char* n : {"ALLE ROHSTOFFE", "UNENDLICH LEBEN UND MANA", "INVENTAR BEHALTEN", "NOCLIP", "X-RAY"}) { two(n, "AN"); two(n, "AUS"); }
        for (const char* n : {"NORMAL", "IMMER TAG", "IMMER NACHT"}) two("TAG/NACHT", n);
        for (const char* n : {"NORMAL", "IMMER AN", "IMMER AUS"}) two("WETTER", n);
        two("SCHWIERIGKEIT", "FRIEDLICH"); two("SCHWIERIGKEIT", "NORMAL");
        for (int i = 0; i < NUM_START_BIOMES; ++i) two("START-BIOM", startBiomeName(startBiomeId(i)));
        two("SEED", "ZUFAELLIG"); o.push_back("SEED: 4294967295");
    }, g.colW * 0.90f, std::floor(H * 0.0048f));
    if (createExisting) std::snprintf(buf, sizeof buf, lang::tr("WELT %d: EINSTELLUNGEN"), createSlot + 1);
    else std::snprintf(buf, sizeof buf, lang::tr("NEUE WELT %d"), createSlot + 1);
    uiHeading(buf);
    drawBackArrow();  // ab 1.68
    {   // ab 1.68: Name der Welt (Antippen öffnet die Tastatur; leer = "WELT n")
        uiBox(g.x, g.nameY, g.w, g.h, UB_FIELD);
        std::string nm = newCfg.name;
        const bool dflt = nm.empty();
        if (dflt) { char d[32]; std::snprintf(d, sizeof d, lang::tr("WELT %d"), createSlot + 1); nm = d; }
        const std::string label = std::string(lang::tr("NAME")) + ": " + nm;
        const float np = fitPx(label.c_str(), g.w * 0.9f, std::floor(H * 0.0048f));
        uiPair(label.c_str(), W * 0.5f, std::floor(g.nameY + (g.h - 7 * np) * 0.5f), np, false, !dflt);
    }
    for (int c = 0; c < 2; ++c)
        for (int r = 0; r < CREATE_ROWS; ++r) {
            bool on = false, en = true;
            createCell(c, r, buf, sizeof buf, on, en);  // ab 1.72: Zeile 5 = Tag/Nacht und Wetter nebeneinander
            const float x = g.colX[c], y = g.rowY[r], cw = g.colW;
            // ab 2.34 Name in Flieder, Wert creme (an bzw. nicht Vorgabe: orange); nicht änderbare blasser
            uiBox(x, y, cw, g.h, en ? UB_PANEL : UB_OFF);
            uiPair(buf, x + cw * 0.5f, std::floor(y + (g.h - 7 * cellPx) * 0.5f), cellPx, on, en);
        }
    const char* ok = createExisting ? "SPEICHERN" : "ERSTELLEN";
    const float bp = std::min({fitPx("SPEICHERN", g.btnW * 0.8f, std::floor(H * 0.0048f)), fitPx("ERSTELLEN", g.btnW * 0.8f, std::floor(H * 0.0048f)),
                               fitPx(lang::tr("EXPORTIEREN"), g.btnW * 0.8f, std::floor(H * 0.0048f)), fitPx(lang::tr("LOESCHEN"), g.btnW * 0.8f, std::floor(H * 0.0048f))});
    uiButton(g.createX, g.btnY, g.btnW, H * 0.085f, ok, bp, UB_SEL);
    if (createExisting) {  // ab 2.06 Welt exportieren (ab 2.11 links), ab 2.11 Löschen in der Mitte (rot)
        const bool can = !xferMode;
        if (g.exportX >= 0.f) uiButton(g.exportX, g.btnY, g.btnW, H * 0.085f, "EXPORTIEREN", bp, can ? UB_PANEL : UB_OFF);
        uiButton(g.deleteX, g.btnY, g.btnW, H * 0.085f, "LOESCHEN", bp, UB_RED);
    }
    pollWorldXfer();
    mpDrawNote();
    if (delAsk) drawDeleteAsk();  // ab 2.11
    if (seedPad) drawSeedPad();
    if (kbOpen) { rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f); drawKeyboard(); }  // ab 1.68 Name eingeben
}

void Game::createTap(float x, float y) {
    if (delAsk) { deleteAskTap(x, y); return; }  // ab 2.11 Rückfrage vor dem Löschen
    if (seedPad) { seedPadTap(x, y); return; }
    if (kbOpen) { keyboardTap(x, y); return; }  // ab 1.68: Name
    const CreateGeo g = createGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (backArrowHit(x, y)) { sfx.playFx(FX_CLICK, 0.6f); mode = mpCreateBackMode(); createSlot = -1; return; }
    if (in(g.x, g.nameY, g.w, g.h)) {  // Name: Tastatur öffnen
        sfx.playFx(FX_CLICK, 0.6f);
        kbFor = 1; kbText = newCfg.name; kbOpen = true; pad.fsel = -1;
        return;
    }
    for (int c = 0; c < 2; ++c)
        for (int r = 0; r < CREATE_ROWS; ++r) {
            if (!in(g.colX[c], g.rowY[r], g.colW, g.h)) continue;
            if (r == 4 && c == 1) newCfg.weather = (newCfg.weather + 1) % 3;  // ab 1.72: normal -> immer an -> immer aus
            else if (r == 4) newCfg.dayMode = (newCfg.dayMode + 1) % 3;  // ab 1.71: normal -> immer Tag -> immer Nacht
            else if (r == 3) { bool& v = c == 0 ? newCfg.noclip : newCfg.xray; v = !v; }  // ab 1.70
            else if (c == 0) { bool& v = r == 0 ? newCfg.craft : (r == 1 ? newCfg.immortal : newCfg.keep); v = !v; }
            else if (r == 0) newCfg.peaceful = !newCfg.peaceful;
            else if (createExisting) return;  // Start-Biom und Seed stehen nach dem Erstellen fest
            else if (r == 1) {  // nächstes Start-Biom
                int i = 0;
                while (i < NUM_START_BIOMES && startBiomeId(i) != newCfg.biome) ++i;
                newCfg.biome = startBiomeId((i + 1) % NUM_START_BIOMES);
            } else { seedPad = true; pad.fsel = -1; }
            sfx.playFx(FX_CLICK, 0.6f);
            return;
        }
    if (createExisting && createSlot >= 0 && g.exportX >= 0.f && in(g.exportX, g.btnY, g.btnW, H * 0.085f)) { sfx.playFx(FX_CLICK, 0.6f); exportWorld(createSlot); return; }  // ab 2.06
    if (createExisting && createSlot >= 0 && in(g.deleteX, g.btnY, g.btnW, H * 0.085f)) { sfx.playFx(FX_CLICK, 0.6f); delAsk = true; return; }  // ab 2.11
    if (in(g.createX, g.btnY, g.btnW, H * 0.085f) && createSlot >= 0) {
        sfx.playFx(FX_CLICK, 0.6f);
        const int sl = createSlot;
        createSlot = -1;
        if (createExisting) {  // nur gespeichert; gilt beim nächsten Spielen (Start-Biom bleibt, wie es war)
            newCfg.biome = readWorldCfg(sl).biome;
            newCfg.terrain = readWorldCfg(sl).terrain;  // ab 1.63: Gelände der bestehenden Welt bleibt
            writeWorldCfg(sl, newCfg);
            refreshSlots();
            mode = Mode::WORLDS;
            return;
        }
        newCfg.terrain = wgen::Gen::TERRAIN_LATEST;  // ab 1.63: neue Welten mit dem neuesten Gelände
        writeWorldCfg(sl, newCfg);
        pendingNew = true;
        pendingSeedSet = !seedText.empty();
        pendingSeed = pendingSeedSet ? uint32_t(std::stoull(seedText)) : 0u;
        pendingBiome = newCfg.biome;
        requestStart(sl);  // ab 1.88 Ladebildschirm sofort
    }
}

Game::DelAskGeo Game::delAskGeo() const {
    DelAskGeo d;
    d.w = std::min(W * 0.80f, H * 1.05f); d.h = H * 0.40f; d.x = (W - d.w) * 0.5f; d.y = (H - d.h) * 0.5f;
    d.btnH = H * 0.085f; d.btnW = (d.w - H * 0.12f) * 0.5f; d.btnY = d.y + d.h - d.btnH - H * 0.04f;
    d.noX = d.x + H * 0.04f; d.yesX = d.x + d.w - H * 0.04f - d.btnW;
    return d;
}

void Game::drawDeleteAsk() {
    rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f);
    const DelAskGeo d = delAskGeo();
    uiBox(d.x, d.y, d.w, d.h, UB_PANEL);
    uiBox(d.x, d.y, d.w, d.h, UB_PANEL);
    const float cx = d.x + d.w * 0.5f;
    const char* q = "WELT WIRKLICH LOESCHEN?";
    drawTextShadowC(q, cx, d.y + d.h * 0.12f, fitPx(q, d.w * 0.86f, std::floor(H * 0.0057f)), 1.f, 0.70f, 0.63f);
    const std::string nm = createSlot >= 0 ? worldName(createSlot) : std::string();
    drawTextC(nm.c_str(), cx, d.y + d.h * 0.34f, fitPx(nm.c_str(), d.w * 0.86f, std::floor(H * 0.0048f)), 0.79f, 0.75f, 0.88f, 1.f);
    const char* hint = "DAS KANN NICHT RUECKGAENGIG GEMACHT WERDEN";
    drawTextC(hint, cx, d.y + d.h * 0.50f, fitPx(hint, d.w * 0.86f, std::floor(H * 0.0045f)), 0.79f, 0.75f, 0.88f, 1.f);
    const float bp = std::min(fitPx("ABBRECHEN", d.btnW * 0.8f, std::floor(H * 0.0048f)), fitPx("LOESCHEN", d.btnW * 0.8f, std::floor(H * 0.0048f)));
    uiButton(d.noX, d.btnY, d.btnW, d.btnH, "ABBRECHEN", bp, UB_ACC);
    uiButton(d.yesX, d.btnY, d.btnW, d.btnH, "LOESCHEN", bp, UB_RED);
}

void Game::deleteAskTap(float x, float y) {
    const DelAskGeo d = delAskGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (in(d.yesX, d.btnY, d.btnW, d.btnH) && createSlot >= 0) {
        deleteWorld(createSlot);
        delAsk = false; createSlot = -1;
        sfx.playFx(FX_POP, 0.6f);
        mode = Mode::WORLDS;
        return;
    }
    if (in(d.noX, d.btnY, d.btnW, d.btnH) || !in(d.x, d.y, d.w, d.h)) { sfx.playFx(FX_CLICK, 0.5f); delAsk = false; }
}

void Game::openCreate(int slot, bool existing) {
    createSlot = slot; createExisting = existing; armedSlot = -1; seedPad = false; seedText.clear(); kbOpen = false; delAsk = false;
    if (existing) { newCfg = readWorldCfg(slot); createSeedShown = slotInfo[slot].seed; }
    else { newCfg = WorldCfg(); newCfg.keep = legacyKeepInv; createSeedShown = 0; }
    mode = Mode::CREATE;
}

Game::SeedPadGeo Game::seedPadGeo() const {
    SeedPadGeo s;
    s.gap = H * 0.018f; s.keyH = H * 0.095f; s.keyW = H * 0.25f;
    s.w = 3.f * s.keyW + 4.f * s.gap; s.x = (W - s.w) * 0.5f;
    s.fieldH = H * 0.09f;
    s.h = H * 0.065f + s.fieldH + s.gap * 7.f + 5.f * s.keyH;
    s.y = std::max(H * 0.02f, (H - s.h) * 0.5f);
    s.fieldY = s.y + H * 0.065f;
    s.keysY = s.fieldY + s.fieldH + s.gap;
    s.okW = s.keyW * 1.6f; s.okH = s.keyH; s.okX = (W - s.okW) * 0.5f; s.okY = s.keysY + 4.f * (s.keyH + s.gap);
    return s;
}

void Game::seedKeyRect(const SeedPadGeo& s, int k, float& x, float& y) const {  // k = 0..11 (Zeilen 1-2-3, 4-5-6, 7-8-9, LEEREN-0-<)
    x = s.x + s.gap + float(k % 3) * (s.keyW + s.gap);
    y = s.keysY + float(k / 3) * (s.keyH + s.gap);
}

const char* Game::seedKeyLabel(int k) {
    static const char* L[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "LEEREN", "0", "<"};
    return L[k];
}

void Game::drawSeedPad() {
    rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f);
    const SeedPadGeo s = seedPadGeo();
    uiBox(s.x, s.y, s.w, s.h, UB_PANEL);
    uiBox(s.x, s.y, s.w, s.h, UB_PANEL);
    const char* title = "SEED EINGEBEN";
    const float tp = fitPx(title, s.w * 0.8f, std::floor(H * 0.0060f));
    drawTextShadowC(title, W * 0.5f, s.y + (H * 0.065f - 7 * tp) * 0.5f, tp, 1.f, 0.96f, 0.91f);
    uiBox(s.x + s.gap, s.fieldY, s.w - 2.f * s.gap, s.fieldH, UB_FIELD);
    const bool empty = seedText.empty();
    const char* ft = empty ? "ZUFAELLIG" : seedText.c_str();
    const float fp = fitPx(ft, s.w * 0.8f, std::floor(H * 0.0060f));
    const float fc = empty ? 0.55f : 1.f;
    drawTextShadowC(ft, W * 0.5f, s.fieldY + (s.fieldH - 7 * fp) * 0.5f, fp, fc, fc, fc);
    for (int k = 0; k < 12; ++k) {
        float x, y;
        seedKeyRect(s, k, x, y);
        const char* l = seedKeyLabel(k);
        uiButton(x, y, s.keyW, s.keyH, l, fitPx(lang::tr(l), s.keyW * 0.8f, std::floor(H * 0.0060f)), k >= 9 && k != 10 ? UB_SLOT : UB_ACC);
    }
    uiButton(s.okX, s.okY, s.okW, s.okH, "OK", std::floor(H * 0.0060f), UB_SEL);
}

void Game::seedPadTap(float x, float y) {
    const SeedPadGeo s = seedPadGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (in(s.okX, s.okY, s.okW, s.okH)) { closeSeedPad(); return; }
    for (int k = 0; k < 12; ++k) {
        float kx, ky;
        seedKeyRect(s, k, kx, ky);
        if (!in(kx, ky, s.keyW, s.keyH)) continue;
        if (k == 9) seedText.clear();
        else if (k == 11) { if (!seedText.empty()) seedText.pop_back(); }
        else seedDigit(k == 10 ? '0' : char('1' + k));
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
}

void Game::seedDigit(char d) {  // (ab 2.25 auch von einer echten Tastatur)
    if (seedText.empty() && d == '0') return;  // keine führende Null
    const std::string next = seedText + d;
    if (next.size() <= 10 && std::stoull(next) <= 4294967295ull) seedText = next;
}

void Game::drawMenuButton() {
    float x, y, w, h;
    menuBtnRect(x, y, w, h);
    panelBox(x, y, w, h);
    const float px = fitPx("MENU", w * 0.8f, std::max(1.f, std::floor(H * 0.0075f * hudK())));  // ab 1.92 Schrift mit der Größe der Anzeige
    drawTextShadowC("MENU", x + w * 0.5f, y + (h - 7 * px) * 0.5f, px, 1.f, 0.96f, 0.91f);
}

void Game::flushMap(size_t budget) {
    for (auto it = mapPending.begin(); it != mapPending.end() && budget > 0; --budget) {
        const int cx = int(*it >> 32), cz = int(int32_t(uint32_t(*it & 0xFFFFFFFFu)));
        if (const Chunk* mc = world.find(cx, cz)) worldMap.record(*mc);
        it = mapPending.erase(it);
    }
}

void Game::mapBtnRect(float& x, float& y, float& w, float& h) const {
    menuBtnRect(x, y, w, h);
    y += h + H * 0.025f * hudK();  // unter dem MENU-Knopf
}

void Game::mapRect(float& x, float& y, float& w, float& h) const {  // etwa so groß wie das Inventar
    w = std::min(W * 0.70f, H * 1.40f); h = H * 0.66f;
    x = W * 0.5f - w * 0.5f; y = H * 0.5f - h * 0.5f + H * 0.03f;
}

// Knöpfe auf der Karte: 0 zurück (oben links), 1 plus, 2 minus, 3 zum Spieler (rechts unten)
void Game::mapButton(int i, float& cx, float& cy, float& r) const {
    float x, y, w, h;
    mapRect(x, y, w, h);
    r = H * 0.045f;
    if (i == 0) { cx = x + r * 1.3f; cy = y + r * 1.3f; return; }
    if (i == 4) { cx = x + r * 1.3f; cy = y + h - r * 1.3f; return; }  // ab 1.67: Wegpunkt setzen (unten links)
    if (i == 5) { cx = x + w - r * 1.3f; cy = y + r * 1.3f; return; }  // ab 2.04: Mitspieler ein/aus (oben rechts, nur im Mehrspieler)
    cx = x + w - r * 1.3f;
    cy = y + h - r * 1.3f - float(3 - i) * r * 2.4f;
}

void Game::openMap() {
    inv.closeHeld();
    mapOpen = true;
    mapCX = pos.x; mapCZ = pos.z;
    wpEdit = -1; kbOpen = false;  // ab 1.67
}

void Game::mpPlayerColor(int id, float& r, float& g, float& b) {
    static const float C[8][3] = {{1.f, 0.85f, 0.25f}, {0.35f, 0.80f, 1.f}, {1.f, 0.45f, 0.45f}, {0.55f, 1.f, 0.45f},
                                  {0.85f, 0.55f, 1.f}, {1.f, 0.65f, 0.25f}, {0.35f, 1.f, 0.85f}, {1.f, 0.55f, 0.85f}};
    const float* c = C[id & 7];
    r = c[0]; g = c[1]; b = c[2];
}

void Game::mapTouchDown(Touch& t, float x, float y) {
    if (kbOpen) { t.role = Touch::BAGBTN; keyboardTap(x, y); return; }   // ab 1.67: Bildschirmtastatur
    if (wpEdit >= 0) { t.role = Touch::BAGBTN; wpPopupTap(x, y); return; }  // ab 1.67: Wegpunkt bearbeiten
    if (wpMarkerTap(x, y)) { t.role = Touch::BAGBTN; return; }
    for (int i = 0; i < mapButtons(); ++i) {
        float cx, cy, r;
        mapButton(i, cx, cy, r);
        if (dist(x, y, cx, cy) > r * 1.15f) continue;
        t.role = Touch::BAGBTN;
        sfx.playFx(FX_CLICK, 0.5f);
        if (i == 5) { mapShowPlayers = !mapShowPlayers; saveOptions(); return; }  // ab 2.04
        if (i == 0) mapOpen = false;
        else if (i == 1) mapZoomBy(1.5f);
        else if (i == 2) mapZoomBy(1.f / 1.5f);
        else if (i == 4) addWaypointAtMapCenter();
        else { mapCX = pos.x; mapCZ = pos.z; }
        return;
    }
    float mx, my, mw, mh;
    mapRect(mx, my, mw, mh);
    t.role = (x >= mx && x <= mx + mw && y >= my && y <= my + mh) ? Touch::MAP : Touch::BAGBTN;
}

void Game::mapTouchMove(Touch& t, float x, float y) {
    Touch* other = nullptr;  // zweiter Finger auf der Karte: Zoomen
    for (auto& o : touches) if (&o != &t && o.active && o.role == Touch::MAP) { other = &o; break; }
    if (other) {
        const float d0 = dist(t.x, t.y, other->x, other->y), d1 = dist(x, y, other->x, other->y);
        if (d0 > H * 0.02f && d1 > H * 0.02f) mapZoomBy(d1 / d0);
    } else {
        const float z = mapScreenZoom();
        mapCX -= (x - t.x) / z;
        mapCZ -= (y - t.y) / z;
    }
    t.x = x; t.y = y;
    t.moved = true;
}

// Karten-Knopf: kleine Kartenkachel mit Beschriftung
void Game::drawMapButton() {
    float x, y, w, h;
    mapBtnRect(x, y, w, h);
    panelBox(x, y, w, h);
    const float px = fitPx("KARTE", w * 0.8f, std::max(1.f, std::floor(H * 0.0075f * hudK())));
    drawTextShadowC("KARTE", x + w * 0.5f, y + (h - 7 * px) * 0.5f, px, 1.f, 0.96f, 0.91f);
}

// Kartenbild neu berechnen, wenn sich Ausschnitt, Zoom oder erkundete Chunks geändert haben
void Game::updateMapTexture(int tw, int th, float texZoom) {
    uiFlush();  // ab 1.65: bindet gleich eine andere Textur
    if (mapTex && mapTexVer == worldMap.version && mapTexCX == mapCX && mapTexCZ == mapCZ && mapTexZoom == texZoom &&
        mapTexW == tw && mapTexH == th) return;
    mapBuf.assign(size_t(MAP_TS) * MAP_TS * 4, 0);
    wmap::render(worldMap, mapColors, tw, th, MAP_TS, mapCX, mapCZ, texZoom, mapBuf.data());
    if (!mapTex) {
        glGenTextures(1, &mapTex);
        glBindTexture(GL_TEXTURE_2D, mapTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, MAP_TS, MAP_TS, 0, GL_RGBA, GL_UNSIGNED_BYTE, mapBuf.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_2D, mapTex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, MAP_TS, MAP_TS, GL_RGBA, GL_UNSIGNED_BYTE, mapBuf.data());
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    mapTexVer = worldMap.version; mapTexCX = mapCX; mapTexCZ = mapCZ; mapTexZoom = texZoom; mapTexW = tw; mapTexH = th;
}

void Game::drawMap() {
    rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.55f);
    float x, y, w, h;
    mapRect(x, y, w, h);
    const float p = H * 0.012f;
    panelBox(x - p, y - p, w + 2 * p, h + 2 * p);
    // Textur mit höchstens MAP_TS Punkten je Richtung: ein Texel deckt k x k Bildschirmpunkte
    const int k = std::max(1, int(std::ceil(std::max(w, h) / float(MAP_TS))));
    const int tw = std::min(MAP_TS, int(std::ceil(w / k))), th = std::min(MAP_TS, int(std::ceil(h / k)));
    const float z = mapScreenZoom();
    updateMapTexture(tw, th, z / float(k));
    {
        const float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
        const float u1 = float(tw) / MAP_TS, v1 = float(th) / MAP_TS;
        const float uv[8] = {0.f, 0.f, u1, 0.f, 0.f, v1, u1, v1};
        uiFlush();  // (andere Textur)
        glBindTexture(GL_TEXTURE_2D, mapTex);
        uiQuad(v, uv, 1.f, 1.f, 1.f, 1.f);
        uiFlush();
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    // Weltposition -> Bildschirm (am Rand festgehalten, damit man die Richtung sieht)
    auto toScreen = [&](float wx, float wz, float& sx, float& sy, float margin) {
        sx = x + w * 0.5f + float(wx - mapCX) * z;
        sy = y + h * 0.5f + float(wz - mapCZ) * z;
        const bool inside = sx >= x + margin && sx <= x + w - margin && sy >= y + margin && sy <= y + h - margin;
        sx = std::max(x + margin, std::min(x + w - margin, sx));
        sy = std::max(y + margin, std::min(y + h - margin, sy));
        return inside;
    };
    const float ms = H * 0.016f;
    for (const auto& c : respawnCores) {  // Respawnkerne: hellblaue Rauten
        float sx, sy;
        if (!toScreen(c[0] + 0.5f, c[2] + 0.5f, sx, sy, ms)) continue;
        triangle(sx, sy - ms, sx - ms, sy, sx + ms, sy, 0.1f, 0.1f, 0.12f, 1.f);
        triangle(sx - ms, sy, sx + ms, sy, sx, sy + ms, 0.1f, 0.1f, 0.12f, 1.f);
        triangle(sx, sy - ms * 0.7f, sx - ms * 0.7f, sy, sx + ms * 0.7f, sy, 0.45f, 0.85f, 1.f, 1.f);
        triangle(sx - ms * 0.7f, sy, sx + ms * 0.7f, sy, sx, sy + ms * 0.7f, 0.45f, 0.85f, 1.f, 1.f);
    }
    if (lastDeath[1] >= 0 && graves.count(lastDeath)) {  // ab 1.62: letzter Tod: Grabstein-Symbol (nur solange das Grab noch steht)
        float sx, sy;
        const bool in = toScreen(lastDeath[0] + 0.5f, lastDeath[2] + 0.5f, sx, sy, ms * 1.4f);
        const float u = ms * 0.28f;
        static const char* G[8] = {"..####..", ".#....#.", "#..##..#", "#.####.#", "#..##..#", "#..##..#", "#......#", "########"};
        rect(sx - u * 4.6f, sy - u * 4.6f, u * 9.2f, u * 9.2f, 0.08f, 0.08f, 0.1f, 0.85f);
        for (int j = 0; j < 8; ++j)
            for (int i = 0; i < 8; ++i) {
                const char c = G[j][i];
                if (c == '#') rect(sx + (i - 4) * u, sy + (j - 4) * u, u, u, 0.78f, 0.78f, 0.80f, 1.f);
                else if (j > 0 && j < 7 && i > 0 && i < 7 && !(j == 1 && (i == 1 || i == 6))) rect(sx + (i - 4) * u, sy + (j - 4) * u, u, u, 0.42f, 0.42f, 0.46f, 1.f);
            }
        if (in) {
            const char* lb = lang::tr("DEIN GRABSTEIN");  // ab 1.67 (vorher "LETZTER TOD")
            const float lp = std::max(1.f, std::floor(H * 0.0032f));
            drawTextShadowC(lb, sx, sy + ms * 1.4f, lp, 1.f, 0.75f, 0.75f);
        }
    }
    {   // ab 1.82 Schwefelloch: in der Schwefeltiefe immer das eine (dort statt des Startpunkts), in der Oberwelt das zuletzt benutzte
        const bool inDim = inSulfurNow();
        const float qx = inDim ? sulfur::SD_PORTAL_X + 0.5f : lastPortal[0] + 0.5f, qz = inDim ? sulfur::SD_PORTAL_Z + 0.5f : lastPortal[2] + 0.5f;
        if (inDim || lastPortal[1] >= 0) {
            float sx, sy;
            const bool in = toScreen(qx, qz, sx, sy, ms * 1.2f);
            rect(sx - ms * 1.1f, sy - ms * 1.1f, ms * 2.2f, ms * 2.2f, 0.06f, 0.08f, 0.05f, 1.f);
            rect(sx - ms * 0.8f, sy - ms * 0.8f, ms * 1.6f, ms * 1.6f, 0.45f, 0.85f, 0.12f, 1.f);
            rect(sx - ms * 0.35f, sy - ms * 0.35f, ms * 0.7f, ms * 0.7f, 0.80f, 1.f, 0.40f, 1.f);
            if (in) drawTextShadowC(lang::tr("SCHWEFELLOCH"), sx, sy + ms * 1.4f, std::max(1.f, std::floor(H * 0.0032f)), 0.75f, 1.f, 0.45f);
        }
    }
    if (!inSulfurNow()) {   // Startpunkt: rotes Quadrat mit weißem Rand und Beschriftung (ab 1.82 nicht in der Schwefeltiefe)
        float sx, sy;
        const bool in = toScreen(spawnX, spawnZ, sx, sy, ms * 1.2f);
        rect(sx - ms * 1.1f, sy - ms * 1.1f, ms * 2.2f, ms * 2.2f, 1.f, 1.f, 1.f, 1.f);
        rect(sx - ms * 0.75f, sy - ms * 0.75f, ms * 1.5f, ms * 1.5f, 0.85f, 0.12f, 0.12f, 1.f);
        if (in) {
            const char* lb = lang::tr("SPAWN");
            const float lp = std::max(1.f, std::floor(H * 0.0032f));
            drawTextShadowC(lb, sx, sy + ms * 1.4f, lp, 1.f, 0.96f, 0.91f);
        }
    }
    {   // Spieler: weißer Pfeil in Blickrichtung mit dunklem Rand
        float sx, sy;
        toScreen(pos.x, pos.z, sx, sy, ms * 1.5f);
        const float fx = std::sin(yaw), fz = -std::cos(yaw);  // Blickrichtung auf der Karte (rechts = Osten, unten = Süden)
        const float rx = -fz, rz = fx;
        auto arrow = [&](float sc, float r, float g, float b) {
            const float L = ms * 1.6f * sc, B = ms * 1.0f * sc, T = ms * 0.6f * sc;
            const float ax = sx + fx * L, ay = sy + fz * L;           // Spitze
            const float lx = sx - fx * T + rx * B, ly = sy - fz * T + rz * B;
            const float qx = sx - fx * T - rx * B, qy = sy - fz * T - rz * B;
            triangle(ax, ay, lx, ly, sx, sy, r, g, b, 1.f);
            triangle(ax, ay, sx, sy, qx, qy, r, g, b, 1.f);
        };
        arrow(1.35f, 0.08f, 0.08f, 0.1f);
        arrow(1.0f, 1.f, 1.f, 1.f);
    }
    drawWaypointsOnMap(toScreen, x, y, w, h, ms);  // ab 1.67
    drawMapPlayers(toScreen, ms);  // ab 2.04 Mehrspieler
    // Knöpfe: zurück (Pfeil nach links), +, -, zum Spieler, ab 1.67 Wegpunkt setzen.
    // ab 1.67 im Stil der übrigen Bedienflächen (eckige Felder mit Nieten wie Rucksack-, Sortier- und Pfeilknöpfe) statt runder grauer Knöpfe
    for (int i = 0; i < mapButtons(); ++i) {
        float cx, cy, r;
        mapButton(i, cx, cy, r);
        const float s = r * 1.9f, bx = cx - s * 0.5f, by = cy - s * 0.5f, th = s * 0.09f;
        if (i == 5) {  // ab 2.04 Mitspieler ein/aus: drei farbige Punkte, ausgeschaltet grau und durchgestrichen
            slotBox(bx, by, s, mapShowPlayers, true);
            for (int k = 0; k < 3; ++k) {
                float pr, pg, pb;
                mpPlayerColor(k, pr, pg, pb);
                if (!mapShowPlayers) pr = pg = pb = 0.45f;
                const float ox = cx + (float(k) - 1.f) * s * 0.24f, oy = cy + (k == 1 ? -s * 0.10f : s * 0.08f);
                circle(ox, oy, s * 0.12f, 0.05f, 0.05f, 0.07f, 1.f);
                circle(ox, oy, s * 0.09f, pr, pg, pb, 1.f);
            }
            if (!mapShowPlayers) line(cx - s * 0.32f, cy + s * 0.32f, cx + s * 0.32f, cy - s * 0.32f, th, 0.9f, 0.25f, 0.25f, 1.f);
            continue;
        }
        const float wr = 1.f, wg = 0.96f, wb = 0.91f;
        slotBox(bx, by, s, false, true);
        if (i == 0) {  // Pfeil nach links (wie "zurück" im Rucksack)
            rect(cx - s * 0.25f, cy - th * 0.5f, s * 0.52f, th, wr, wg, wb, 1.f);
            line(cx - s * 0.25f, cy, cx - s * 0.04f, cy - s * 0.21f, th, wr, wg, wb, 1.f);
            line(cx - s * 0.25f, cy, cx - s * 0.04f, cy + s * 0.21f, th, wr, wg, wb, 1.f);
        } else if (i == 1 || i == 2) {  // Zoom: Plus / Minus
            const float t2 = s * 0.11f, a = s * 0.27f;
            rect(cx - a, cy - t2 * 0.5f, 2.f * a, t2, wr, wg, wb, 1.f);
            if (i == 1) rect(cx - t2 * 0.5f, cy - a, t2, 2.f * a, wr, wg, wb, 1.f);
        } else if (i == 3) {  // zum Spieler: Ring mit vier Strichen (Zielkreuz)
            circle(cx, cy, s * 0.20f, wr, wg, wb, 1.f);
            circle(cx, cy, s * 0.20f - th, 0.357f, 0.290f, 0.525f, 1.f);
            circle(cx, cy, s * 0.06f, wr, wg, wb, 1.f);
            rect(cx - th * 0.5f, cy - s * 0.32f, th, s * 0.13f, wr, wg, wb, 1.f);
            rect(cx - th * 0.5f, cy + s * 0.19f, th, s * 0.13f, wr, wg, wb, 1.f);
            rect(cx - s * 0.32f, cy - th * 0.5f, s * 0.13f, th, wr, wg, wb, 1.f);
            rect(cx + s * 0.19f, cy - th * 0.5f, s * 0.13f, th, wr, wg, wb, 1.f);
        } else {  // Wegpunkt hinzufügen: gelbe Raute (wie die Wegpunkte auf der Karte) und ein grünes Plus-Abzeichen
            const float mx = cx - s * 0.06f, my = cy + s * 0.05f, m = s * 0.30f;
            triangle(mx, my - m * 1.15f, mx - m * 0.80f, my, mx + m * 0.80f, my, 0.05f, 0.05f, 0.07f, 1.f);
            triangle(mx - m * 0.80f, my, mx + m * 0.80f, my, mx, my + m * 1.15f, 0.05f, 0.05f, 0.07f, 1.f);
            const float mi = m * 0.72f;
            triangle(mx, my - mi * 1.15f, mx - mi * 0.80f, my, mx + mi * 0.80f, my, 1.f, 0.82f, 0.18f, 1.f);
            triangle(mx - mi * 0.80f, my, mx + mi * 0.80f, my, mx, my + mi * 1.15f, 0.93f, 0.68f, 0.10f, 1.f);
            const float bxc = bx + s * 0.80f, byc = by + s * 0.20f, br = s * 0.22f;
            circle(bxc, byc, br + uiPx() * 1.5f, 0.05f, 0.05f, 0.07f, 1.f);
            circle(bxc, byc, br, 0.16f, 0.68f, 0.27f, 1.f);
            const float pa = br * 0.62f, pt = std::max(2.f, br * 0.30f);
            rect(bxc - pa, byc - pt * 0.5f, 2.f * pa, pt, 1.f, 1.f, 1.f, 1.f);
            rect(bxc - pt * 0.5f, byc - pa, pt, 2.f * pa, 1.f, 1.f, 1.f, 1.f);
        }
    }
    // Überschrift und Hinweis
    const float hp = std::floor(H * 0.0062f);
    drawTextShadowC(lang::tr("KARTE"), x + w * 0.5f, y - p - 7 * hp - H * 0.018f, hp, 1.f, 0.96f, 0.91f);
    const char* hint = lang::tr("ZIEHEN: VERSCHIEBEN  -  ZWEI FINGER ODER +/-: ZOOM");
    const float sp = fitPx(hint, w * 0.9f, std::max(1.f, std::floor(H * 0.0036f)));
    drawTextShadowC(hint, x + w * 0.5f, y + h + p + H * 0.012f, sp, 0.79f, 0.75f, 0.88f);
    if (wpEdit >= 0 && wpEdit < int(waypoints.size())) drawWpPopup();  // ab 1.67: über allem anderen
    if (kbOpen) drawKeyboard();
}

Game::BookGeo Game::bookGeo() const {
    BookGeo b;
    b.s = H * 0.082f; b.g = H * 0.010f; b.step = b.s + b.g;  // ab 1.73 etwas kleiner (Platz für die Rubriken)
    b.gridW = BOOK_COLS * b.s + (BOOK_COLS - 1) * b.g; b.arrW = b.s * 0.9f;
    const float detW = 3 * b.s + 2 * b.g + b.arrW + b.s;
    const float totalW = b.gridW + b.s + detW;
    b.x0 = W * 0.5f - totalW * 0.5f;
    b.ns = b.s * 0.8f;
    b.tabH = b.s * 0.62f;
    const float rowsH = BOOK_ROWS * b.s + (BOOK_ROWS - 1) * b.g;
    const float panelH = b.tabH + b.g * 2 + rowsH + b.g * 3 + b.ns;
    b.tabY = H * 0.5f - panelH * 0.5f;
    b.top = b.tabY + b.tabH + b.g * 2;
    b.tabW = (b.gridW - (BOOK_CATS - 1) * b.g) / BOOK_CATS;
    for (int t = 0; t < BOOK_CATS; ++t) b.tabX[t] = b.x0 + t * (b.tabW + b.g);
    b.detX = b.x0 + b.gridW + b.s;
    b.navY = b.top + rowsH + b.g * 3;
    b.backX = b.x0;
    b.prevX = b.x0 + b.gridW * 0.5f - b.ns * 1.5f - b.g;
    b.nextX = b.prevX + 2 * b.ns + 2 * b.g;
    b.filtX = b.x0 + b.gridW - b.ns;
    b.fillX = b.detX; b.fillW = detW;
    return b;
}

// ----- ab 1.71 Knöpfe im einheitlichen Stil -----
void Game::uiBackBtn(float x, float y, float s) {  // wie der Zurück-Pfeil der Menüs
    uiBox(x, y, s, s, UB_ACC);
    uiIcon(UI_BACK, x + s * 0.5f, y + s * 0.5f, s * 0.048f, UC::CREAM);
}

void Game::uiArrowBtn(float x, float y, float s, bool left, bool enabled) {  // Blättern (Rezeptbuch, Handbuch, Erfolge)
    uiBox(x, y, s, s, enabled ? UB_ACC : UB_SLOT, enabled ? 1.f : 0.6f);
    uiIcon(left ? UI_PREV : UI_NEXT, x + s * 0.5f, y + s * 0.5f, s * 0.052f, UC::CREAM, enabled ? 1.f : 0.35f);
}

// Herstellen: abgesetzter Knopf wie SPIELEN/SPEICHERN (grün, sonst grau), Haken und Schrift
void Game::uiCraftBtn(float x, float y, float w, float h, bool can) {
    const char* label = "HERSTELLEN";
    const float tp = std::max(2.f, std::floor(std::min(h * 0.075f, fitPx(label, w * 0.58f, h * 0.075f))));
    const float tw = textW(label, tp), ck = h * 0.42f, gap = h * 0.16f, total = ck + gap + tw;
    const float x0 = x + (w - total) * 0.5f, cy = y + h * 0.5f, th = std::max(2.f, h * 0.085f);
    uiBox(x, y, w, h, can ? UB_SEL : UB_SLOT);
    const float* c = can ? UC::INK : UC::LILAC;
    const float a = can ? 1.f : 0.55f;
    line(x0, cy, x0 + ck * 0.36f, cy + ck * 0.38f, th, c[0], c[1], c[2], a);
    line(x0 + ck * 0.36f, cy + ck * 0.38f, x0 + ck, cy - ck * 0.45f, th, c[0], c[1], c[2], a);
    drawTextC(label, x0 + ck + gap + tw * 0.5f, cy - 3.5f * tp, tp, c[0], c[1], c[2], a);
}

// ab 1.74 Stern fürs Lieblingsrezept (Pixelbild 9x9): gefüllt gelb = Liebling, sonst grauer Umriss
void Game::favRect(const BookGeo& b, float& x, float& y, float& sz) const {
    sz = b.s * 0.80f;
    x = b.detX + 3 * b.s + 2 * b.g + b.arrW + (b.s - sz) * 0.5f;
    y = b.top + (b.s - sz) * 0.5f - b.g * 0.3f;
}

void Game::drawStar(float x, float y, float sz, bool on, bool small) {
    static const char* ST[9] = {"....#....", "....#....", "...###...", "#########", ".#######.", "..#####..", "..##.##..", ".##...##.", "##.....##"};
    const float p = sz / 9.f;
    for (int j = 0; j < 9; ++j)
        for (int i = 0; i < 9; ++i) {
            if (ST[j][i] != '#') continue;
            bool edge = false;  // Umriss: Pixel mit leerem Nachbarn
            const int di[4] = {1, -1, 0, 0}, dj[4] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k) { const int ni = i + di[k], nj = j + dj[k]; if (ni < 0 || nj < 0 || ni > 8 || nj > 8 || ST[nj][ni] != '#') edge = true; }
            if (on) rect(x + i * p, y + j * p, p + 0.5f, p + 0.5f, edge ? 0.80f : 1.f, edge ? 0.55f : 0.86f, edge ? 0.05f : 0.20f, 1.f);
            else if (edge && !small) rect(x + i * p, y + j * p, p + 0.5f, p + 0.5f, 0.62f, 0.62f, 0.66f, 1.f);
        }
}

void Game::drawBook() {
    rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.55f);
    const BookGeo b = bookGeo();
    const float p = H * 0.02f, bd = H * 0.006f;
    const float panelW = (b.detX + 3 * b.s + 2 * b.g + b.arrW + b.s) - b.x0, panelH = (b.navY + b.ns) - b.tabY;
    panelBox(b.x0 - p, b.tabY - p, panelW + 2 * p, panelH + 2 * p);
    {   // ab 1.73 Rubriken: gewählte grün, die anderen grau
        float tpx = std::floor(b.tabH * 0.11f);
        for (int t = 0; t < BOOK_CATS; ++t) tpx = std::min(tpx, fitPx(bookCatName(t), b.tabW * 0.86f, tpx));
        tpx = std::max(1.f, tpx);
        for (int t = 0; t < BOOK_CATS; ++t) {
            uiButton(b.tabX[t], b.tabY, b.tabW, b.tabH, bookCatName(t), tpx, t == bookCat ? UB_SEL : UB_ACC);
        }
    }
    const auto& R = bookRecipes();
    const std::vector<int> list = bookList();
    bookPage = std::min(bookPage, bookPages() - 1);
    if (bookSel >= 0 && std::find(list.begin(), list.end(), bookSel) == list.end()) bookSel = -1;  // gewähltes Rezept nicht mehr in der Liste
    if (bookSel >= 0) bookQty = std::max(1, std::min(bookQty, bookMax(R[bookSel])));  // Inventar hat sich geändert
    else bookQty = 1;
    if (list.empty()) {  // nichts baubar: durchgestrichenes Gitter
        const float cx = b.x0 + b.gridW * 0.5f, cy2 = b.top + (3 * b.s + 2 * b.g) * 0.5f, hs = b.s * 1.3f;
        texRect(cx - hs, cy2 - hs, 2 * hs, 2 * hs, inv.anvilStation ? int(TILE_ANVIL_ICON) : int(TILE_CRAFT_TOP));  // ab 1.71 am Amboss sein Symbol
        rect(cx - hs, cy2 - hs, 2 * hs, 2 * hs, 0.f, 0.f, 0.f, 0.6f);
        line(cx - hs * 0.8f, cy2 - hs * 0.8f, cx + hs * 0.8f, cy2 + hs * 0.8f, b.s * 0.12f, 0.85f, 0.2f, 0.2f, 0.95f);
        line(cx - hs * 0.8f, cy2 + hs * 0.8f, cx + hs * 0.8f, cy2 - hs * 0.8f, b.s * 0.12f, 0.85f, 0.2f, 0.2f, 0.95f);
    }
    for (int i = 0; i < BOOK_PER; ++i) {  // Rezeptkarten (bei "alle" grau, wenn die Zutaten fehlen)
        int li = bookPage * BOOK_PER + i;
        if (li >= int(list.size())) break;
        int ri = list[li];
        if (ri < 0) continue;  // Lücke am Ende einer Gruppe
        float x = b.x0 + (i % BOOK_COLS) * b.step, y = b.top + (i / BOOK_COLS) * b.step;
        (void)bd;
        slotBox(x, y, b.s, ri == bookSel);
        drawStack(Stack{R[ri].out, uint8_t(R[ri].n * (ri == bookSel ? bookQty : 1)), R[ri].outDmg}, x, y, b.s);
        if (!bookCan(R[ri])) rect(x, y, b.s, b.s, 0.f, 0.f, 0.f, 0.55f);
        if (!godCraft && isFav(R[ri])) drawStar(x + b.s * 0.05f, y + b.s * 0.05f, b.s * 0.30f, true, true);  // ab 1.74 kleiner Stern
    }
    // ab 1.71 Knöpfe im Stil der übrigen Menüs (Rahmen wie Zurück-Pfeil und Handbuch-Pfeile), gleiche Größe wie vorher
    uiBackBtn(b.backX, b.navY, b.ns);
    const bool hasPrev = bookPage > 0, hasNext = bookPage < bookPages() - 1;
    uiArrowBtn(b.prevX, b.navY, b.ns, true, hasPrev);
    uiArrowBtn(b.nextX, b.navY, b.ns, false, hasNext);
    {   // Seitenzahl mittig zwischen den Pfeilen
        char pg[16];
        std::snprintf(pg, sizeof pg, "%d", bookPage + 1);
        const float ppx = std::max(2.f, std::floor(b.ns * 0.065f));
        drawTextShadowC(pg, (b.prevX + b.ns + b.nextX) * 0.5f, b.navY + (b.ns - 7 * ppx) * 0.5f, ppx, 0.79f, 0.75f, 0.88f);
    }
    {   // Filter: Haken = nur Herstellbares; Kästchen = alle (fehlende grau)
        const bool on = bookOnlyCraftable;
        slotBox(b.filtX, b.navY, b.ns, false, true);
        const float fx = b.filtX, cy = b.navY + b.ns * 0.5f, a = b.ns * 0.2f, th = b.ns * 0.09f;
        if (on) {
            line(fx + b.ns * 0.24f, cy, fx + b.ns * 0.42f, cy + a, th, 0.55f, 0.95f, 0.55f, 1.f);
            line(fx + b.ns * 0.42f, cy + a, fx + b.ns * 0.76f, cy - a * 1.2f, th, 0.55f, 0.95f, 0.55f, 1.f);
        } else {
            const float q = b.ns * 0.18f, g2 = b.ns * 0.06f, ox = fx + b.ns * 0.5f - (3 * q + 2 * g2) * 0.5f, oy = cy - (2 * q + g2) * 0.5f;
            for (int i = 0; i < 2; ++i)
                for (int j = 0; j < 3; ++j) rect(ox + j * (q + g2), oy + i * (q + g2), q, q, 1.f, 0.96f, 0.91f, (i + j) % 2 ? 0.45f : 0.95f);
        }
    }
    if (bookSel >= 0 && bookSel < int(R.size())) {  // Einzelheiten: ab 1.71 nur die Zutaten mit Menge nebeneinander -> Ergebnis
        const Recipe& rc = R[bookSel];
        // ab 1.74: alle Rohstoffe -> das echte Rezept als Info (Mengen für einmal Herstellen), sonst Ofen oder "kein Rezept"
        const Recipe* info = godCraft ? realRecipeFor(rc.out, rc.outDmg) : &rc;
        const uint8_t smeltSrc = godCraft && !info ? smeltSourceFor(rc.out) : uint8_t(AIR);
        Ingr ing[9];
        int ni = info ? recipeIngredients(*info, ing) : 0;
        if (smeltSrc != AIR) { ing[0] = Ingr{smeltSrc, 1, 0}; ing[1] = Ingr{FURNACE, 1, 0}; ni = 2; }
        // ab 1.71 bis zu neun Zutaten (Schattenrüstung am Amboss: sieben): ab sieben in drei kleineren Reihen
        const float sc = ni > 6 ? 0.72f : 1.f, is = b.s * sc, istep = b.step * sc, ix0 = b.detX + (3 * b.step - 3 * istep) * 0.5f;
        const float tp = std::max(2.f, std::floor(is * 0.06f)), rowH = istep + 8.f * tp;
        for (int i = 0; i < ni && i < 9; ++i) {
            const float x = ix0 + (i % 3) * istep, y = b.top + (i / 3) * rowH;
            slotBox(x, y, is);
            const int need = ing[i].n * (godCraft ? 1 : bookQty);
            drawStack(Stack{ing[i].t, uint8_t(std::min(255, need)), ing[i].d}, x, y, is);
            char t[24];
            if (godCraft) {  // nur die Menge, in Weiß; beim Ofen steht dort OFEN
                if (smeltSrc != AIR && i == 1) std::snprintf(t, sizeof t, "%s", lang::tr("OFEN"));
                else std::snprintf(t, sizeof t, "%d", need);
                drawTextC(t, x + is * 0.5f, y + is + b.g * 0.6f * sc, fitPx(t, istep * 0.94f, tp), 0.79f, 0.75f, 0.88f, 1.f);
                continue;
            }
            const int hv = ingredientHave(rc, ing[i].t, ing[i].d);
            const bool ok = hv >= need;
            std::snprintf(t, sizeof t, "%d/%d", std::min(hv, 9999), need);  // lange Zahlen werden kleiner statt in die Nachbarzahl zu laufen
            drawTextC(t, x + is * 0.5f, y + is + b.g * 0.6f * sc, fitPx(t, istep * 0.94f, tp), ok ? 0.55f : 1.f, ok ? 0.95f : 0.45f, ok ? 0.55f : 0.40f, 1.f);
        }
        if (godCraft && ni == 0) {  // weder Rezept noch Ofen: nur zu finden
            const char* t = "KEIN REZEPT";
            drawTextC(t, b.detX + 1.5f * b.step, b.top + b.step + b.s * 0.35f, fitPx(t, 3 * b.step * 0.9f, std::max(2.f, std::floor(b.s * 0.06f))), 0.79f, 0.75f, 0.88f, 1.f);
        }
        if (godCraft && info) {  // unter den Zutaten: so viele ergibt das echte Rezept, und wo es entsteht
            const float tp2 = std::max(2.f, std::floor(b.s * 0.045f)), rows = float((std::min(ni, 9) + 2) / 3);
            const float rowH2 = (ni > 6 ? b.step * 0.72f : b.step) + 8.f * std::max(2.f, std::floor(b.s * 0.06f)), y2 = b.top + rows * rowH2 + b.g * 3.f;
            char t[32];
            std::snprintf(t, sizeof t, lang::tr("ERGIBT %d"), int(info->n));
            const bool saw = sawRecipe(*info), station = saw || info->table || anvilItem(info->out);  // ab 1.75 Holzmöbel: Sägetisch
            const float is2 = b.s * 0.5f, tw = textW(t, tp2), tot = tw + (station ? is2 + b.g : 0.f), x2 = b.detX + 1.5f * b.step - tot * 0.5f;
            drawText(t, x2, y2 + (is2 - 7.f * tp2) * 0.5f, tp2, 0.79f, 0.75f, 0.88f, 1.f);
            if (saw) drawStack(Stack{FURNITURE, 1, furnDmg(FK_SAWTABLE, 0)}, x2 + tw + b.g, y2, is2);
            else if (station) texRect(x2 + tw + b.g, y2, is2, is2, anvilItem(info->out) ? int(TILE_ANVIL_ICON) : int(TILE_CRAFT_TOP));
        }
        {   // ab 1.71 Pfeil wie im Handbuch
            const float ax = b.detX + 3 * b.s + 2 * b.g + b.arrW * 0.12f, ay = b.top + b.step + b.s * 0.5f, aw = b.arrW * 0.72f, th = b.s * 0.10f;
            rect(ax, ay - th * 0.5f, aw, th, 0.79f, 0.75f, 0.88f, 1.f);
            line(ax + aw, ay, ax + aw - b.s * 0.24f, ay - b.s * 0.22f, th, 0.79f, 0.75f, 0.88f, 1.f);
            line(ax + aw, ay, ax + aw - b.s * 0.24f, ay + b.s * 0.22f, th, 0.79f, 0.75f, 0.88f, 1.f);
        }
        if (!godCraft) {  // ab 1.74 Stern über dem Ergebnis: Lieblingsrezept an/aus
            float fx, fy, fs;
            favRect(b, fx, fy, fs);
            drawStar(fx, fy, fs, isFav(rc));
        }
        float rx = b.detX + 3 * b.s + 2 * b.g + b.arrW, ry = b.top + b.step;
        uiBox(rx - 4 * uiPx(), ry - 4 * uiPx(), b.s + 8 * uiPx(), b.s + 8 * uiPx(), UB_ACC);
        slotBox(rx, ry, b.s);
        drawStack(Stack{rc.out, uint8_t(rc.n * bookQty), rc.outDmg}, rx, ry, b.s);
        const bool needsAnvil = !godCraft && anvilItem(rc.out) && !inv.anvilStation;  // ab 1.71: nur am Amboss
        const bool needsTable = !godCraft && !needsAnvil && rc.table && !inv.atTable;  // nur an der Werkbank
        bool can = bookCan(rc, bookQty);  // grüner Knopf: sofort herstellen
        uiCraftBtn(b.fillX, b.navY, b.fillW, b.ns, can);
        if (needsTable || needsAnvil)  // Symbol des Arbeitsplatzes, an dem es geht
            texRect(b.fillX + b.fillW - b.ns * 0.88f, b.navY + b.ns * 0.14f, b.ns * 0.72f, b.ns * 0.72f, needsAnvil ? int(TILE_ANVIL_ICON) : int(TILE_CRAFT_TOP));
    }
    drawBookSearch(b);  // ab 1.95
    if (kbOpen && kbFor == 2) drawKeyboard();
}

void Game::drawBookSearch(const BookGeo& b) {
    float x, y, w, h; bookSearchRect(b, x, y, w, h);
    const bool active = kbOpen && kbFor == 2;
    rect(x, y, w, h, 0.086f, 0.063f, 0.137f, 1.f);
    rect(x, y, w, uiPx(), 0.357f, 0.290f, 0.525f, 1.f); rect(x, y + h - uiPx(), w, uiPx(), 0.357f, 0.290f, 0.525f, 1.f);
    rect(x, y, uiPx(), h, 0.357f, 0.290f, 0.525f, 1.f); rect(x + w - uiPx(), y, uiPx(), h, 0.357f, 0.290f, 0.525f, 1.f);
    {   // Lupe
        const float cx = x + h * 0.45f, cy = y + h * 0.44f, r = h * 0.20f, t = std::max(1.f, h * 0.07f);
        for (int i = 0; i < 20; ++i) {
            const float a = float(i) / 20.f * 6.2831853f;
            rect(cx + std::cos(a) * r - t * 0.5f, cy + std::sin(a) * r - t * 0.5f, t, t, 0.85f, 0.85f, 0.9f, 1.f);
        }
        for (int i = 0; i < 6; ++i) rect(cx + r * 0.7f + i * t * 0.6f - t * 0.5f, cy + r * 0.7f + i * t * 0.6f - t * 0.5f, t, t, 0.85f, 0.85f, 0.9f, 1.f);
    }
    const float tp = std::max(1.f, std::floor(h * 0.12f));
    const std::string shown = active ? kbText + ((int(now() * 2.0) & 1) ? "_" : " ") : bookSearch;
    const bool hint = shown.empty() || (active && kbText.empty());
    const char* txt = hint ? lang::tr("SUCHEN") : shown.c_str();
    drawText(txt, x + h * 0.95f, y + (h - 7.f * tp) * 0.5f, tp, hint ? 0.55f : 1.f, hint ? 0.55f : 1.f, hint ? 0.6f : 1.f, 1.f);
    if (!bookSearch.empty() || (active && !kbText.empty())) {  // X: Suche leeren
        const float bx = x + w - h, t = std::max(1.f, h * 0.08f);
        for (int i = 0; i < 9; ++i) {
            const float f = 0.28f + 0.44f * float(i) / 8.f;
            rect(bx + h * f - t * 0.5f, y + h * f - t * 0.5f, t, t, 1.f, 0.55f, 0.5f, 1.f);
            rect(bx + h * (1.f - f) - t * 0.5f, y + h * f - t * 0.5f, t, t, 1.f, 0.55f, 0.5f, 1.f);
        }
    }
    if (!bookSearch.empty() && bookList().empty()) {  // nichts gefunden
        const char* nf = lang::tr("NICHTS GEFUNDEN");
        const float np = std::max(1.f, std::floor(b.s * 0.08f));
        drawTextShadowC(nf, b.x0 + b.gridW * 0.5f, b.top + b.step * 2.4f, np, 0.79f, 0.75f, 0.88f);
    }
}

Game::SawGeo Game::sawGeo() const {
    SawGeo b;
    b.s = H * 0.085f; b.g = H * 0.010f; b.step = b.s + b.g;
    b.gridW = WOOD_TYPES * b.s + (WOOD_TYPES - 1) * b.g;
    b.gridH = FURN_KINDS * b.s + (FURN_KINDS - 1) * b.g;
    b.detW = b.s * 3.6f;
    const float totalW = b.gridW + b.s * 0.8f + b.detW;
    b.x0 = W * 0.5f - totalW * 0.5f;
    b.top = H * 0.5f - b.gridH * 0.5f + H * 0.02f;
    b.detX = b.x0 + b.gridW + b.s * 0.8f;
    b.closeS = b.s * 0.62f;
    b.closeX = b.detX + b.detW - b.closeS;
    b.cs = b.s * 1.05f;
    b.costY = b.top + b.s * 1.25f;
    b.btnH = b.s * 0.85f;
    b.btnY = b.top + b.gridH - b.btnH;
    return b;
}

void Game::drawSawTable() {
    rect(0, 0, (float)W, (float)H, 0, 0, 0, 0.55f);
    const SawGeo b = sawGeo();
    const float p = H * 0.02f;
    panelBox(b.x0 - p, b.top - p, (b.detX + b.detW) - b.x0 + 2 * p, b.gridH + 2 * p);
    for (int r = 0; r < FURN_KINDS; ++r)
        for (int w = 0; w < WOOD_TYPES; ++w) {
            const int k = saw::ORDER[r];
            const float x = b.x0 + w * b.step, y = b.top + r * b.step;
            const bool sel = k == sawKind && w == sawWood;
            slotBox(x, y, b.s, sel);
            drawStack(Stack{FURNITURE, 1, furnDmg(k, w)}, x, y, b.s);
            if (!saw::can(inv, k, w, godCraft)) rect(x, y, b.s, b.s, 0.f, 0.f, 0.f, 0.45f);
        }
    line(b.detX - b.s * 0.4f, b.top, b.detX - b.s * 0.4f, b.top + b.gridH, uiPx() * 2.f, 0.40f, 0.38f, 0.55f, 1.f);
    // rechts: gewähltes Möbel groß, darunter die Kosten (mit Vorrat), unten der Knopf
    {
        const float tp = std::max(2.f, std::floor(b.s * 0.075f));
        drawText("KOSTEN", b.detX, b.top + b.s * 0.15f, tp, 0.85f, 0.85f, 0.92f, 1.f);
        // gewähltes Möbel groß zwischen den Kosten und dem Knopf
        const float y0 = b.costY + b.cs + b.g * 2.f + 8.f * std::max(2.f, std::floor(b.cs * 0.06f)), y1 = b.btnY - b.g * 2.f;
        const float bs = std::min(b.detW * 0.6f, y1 - y0);
        if (bs > 8.f) texRect(b.detX + b.detW * 0.5f - bs * 0.5f, y0 + (y1 - y0 - bs) * 0.5f, bs, bs, iconTile(FURNITURE, furnDmg(sawKind, sawWood)));
    }
    saw::Cost c[2];
    const int nc = saw::cost(sawKind, sawWood, c);
    for (int i = 0; i < nc; ++i) {
        const float x = b.detX + i * (b.cs + b.g * 2.f), y = b.costY;
        slotBox(x, y, b.cs);
        drawStack(Stack{c[i].type, uint8_t(c[i].n), 0}, x, y, b.cs);
        const int hv = saw::have(inv, c[i].type);
        const bool ok = godCraft || hv >= c[i].n;
        char t[24];
        std::snprintf(t, sizeof t, "%d/%d", std::min(hv, 999), c[i].n);
        const float tp = std::max(2.f, std::floor(b.cs * 0.06f));
        drawTextC(t, x + b.cs * 0.5f, y + b.cs + b.g, tp, ok ? 0.55f : 1.f, ok ? 0.95f : 0.45f, ok ? 0.55f : 0.40f, 1.f);
    }
    const bool can = saw::can(inv, sawKind, sawWood, godCraft);
    uiCraftBtn(b.detX, b.btnY, b.detW, b.btnH, can);  // ab 1.71 wie in der Herstellungsliste
    {   // Schließen (X)
        const float x = b.closeX, y = b.top, cs = b.closeS, d = cs * 0.22f, th = cs * 0.1f;
        slotBox(x, y, cs, false, true);
        line(x + cs * 0.5f - d, y + cs * 0.5f - d, x + cs * 0.5f + d, y + cs * 0.5f + d, th, 1, 1, 1, 1.f);
        line(x + cs * 0.5f - d, y + cs * 0.5f + d, x + cs * 0.5f + d, y + cs * 0.5f - d, th, 1, 1, 1, 1.f);
    }
    drawItemLabel(lang::tr(furnName(sawKind, sawWood)), b.top - p);
}

void Game::sawTap(float x, float y) {
    const SawGeo b = sawGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    if (in(b.closeX, b.top, b.closeS, b.closeS)) { sfx.playFx(FX_CLICK, 0.5f); closeInventory(); return; }
    if (in(b.detX, b.btnY, b.detW, b.btnH)) {
        if (saw::make(inv, sawKind, sawWood, godCraft)) { sfx.play(SM_WOOD, SK_PLACE, 0.9f); sfx.playFx(FX_POP, 0.5f); needsSave = true; }
        else sfx.playFx(FX_CLICK, 0.25f);  // Zutaten fehlen oder das Inventar ist voll
        return;
    }
    for (int r = 0; r < FURN_KINDS; ++r)
        for (int w = 0; w < WOOD_TYPES; ++w)
            if (in(b.x0 + w * b.step, b.top + r * b.step, b.s, b.s)) { sawKind = saw::ORDER[r]; sawWood = w; sfx.playFx(FX_CLICK, 0.4f); return; }
}

void Game::updateBookHold() {
    if (!bookFillPending || bookFillDone) return;
    if (!(invOpen && screenMode == 4) || bookSel < 0) { bookFillPending = false; return; }
    if (now() - bookFillT >= BOOK_HOLD_S) {
        const auto& R = bookRecipes();
        bookDoCraft(std::max(1, bookMax(R[bookSel])));
        bookFillDone = true;  // beim Loslassen nicht noch einmal
    }
}

void Game::bookTap(float x, float y, bool fromTouch) {
    if (kbOpen && kbFor == 2) { keyboardTap(x, y); return; }  // ab 1.95 Tastatur der Rezeptsuche
    const BookGeo b = bookGeo();
    auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
    {   // ab 1.95 Suchfeld: X leert, sonst Tastatur
        float sx, sy, sw, sh; bookSearchRect(b, sx, sy, sw, sh);
        if (in(sx, sy, sw, sh)) {
            sfx.playFx(FX_CLICK, 0.5f);
            if (!bookSearch.empty() && x >= sx + sw - sh) { setBookSearch(""); return; }
            kbText = bookSearch; kbFor = 2; kbOpen = true;
            return;
        }
    }
    const auto& R = bookRecipes();
    const std::vector<int> list = bookList();
    if (in(b.backX, b.navY, b.ns, b.ns)) { sfx.playFx(FX_CLICK, 0.5f); bookBack(); return; }
    for (int t = 0; t < BOOK_CATS; ++t)  // ab 1.73 Rubriken
        if (in(b.tabX[t], b.tabY, b.tabW, b.tabH)) {
            if (t != bookCat) { bookCat = t; bookPage = 0; bookSel = -1; }
            sfx.playFx(FX_CLICK, 0.5f);
            return;
        }
    if (in(b.filtX, b.navY, b.ns, b.ns)) {  // zwischen "nur Baubares" und "alle Rezepte" umschalten
        bookOnlyCraftable = !bookOnlyCraftable;
        bookPage = 0;
        bookSel = -1;
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (bookSel >= 0 && !godCraft) {  // ab 1.74 Stern: Lieblingsrezept an/aus
        float fx, fy, fs;
        favRect(b, fx, fy, fs);
        const float pad = fs * 0.2f;
        if (in(fx - pad, fy - pad, fs + 2 * pad, fs + 2 * pad)) { toggleFav(R[bookSel]); sfx.playFx(FX_CLICK, 0.6f); return; }
    }
    if (in(b.prevX, b.navY, b.ns, b.ns)) { bookPage = std::max(0, bookPage - 1); sfx.playFx(FX_CLICK, 0.4f); return; }
    if (in(b.nextX, b.navY, b.ns, b.ns)) { bookPage = std::min(bookPages() - 1, bookPage + 1); sfx.playFx(FX_CLICK, 0.4f); return; }
    if (bookSel >= 0 && in(b.fillX, b.navY, b.fillW, b.ns)) {
        // Grüner Haken: herstellen (so oft wie gewählt) und ins Inventar legen; das Buch bleibt offen. Ab 2.09 mit dem Finger
        // erst beim Loslassen, lange gedrückt: so viele wie möglich (Controller: sofort die gewählte Menge)
        if (fromTouch) { bookFillPending = true; bookFillDone = false; bookFillT = now(); }
        else bookDoCraft(bookQty);
        return;
    }
    for (int i = 0; i < BOOK_PER; ++i) {
        int li = bookPage * BOOK_PER + i;
        if (li >= int(list.size())) break;
        if (list[li] < 0) continue;
        if (in(b.x0 + (i % BOOK_COLS) * b.step, b.top + (i / BOOK_COLS) * b.step, b.s, b.s)) {
            // Erstes Antippen wählt das Rezept (1x), jedes weitere Antippen derselben Karte: einmal mehr herstellen
            // (so oft die Zutaten reichen; Werkzeuge und Rüstung stapeln nicht und gehen daher nur einzeln)
            if (list[li] == bookSel) {
                if (bookQty < bookMax(R[bookSel])) { ++bookQty; sfx.playFx(FX_CLICK, 0.5f); }
                else sfx.playFx(FX_CLICK, 0.2f);
            } else {
                bookSel = list[li];
                bookQty = godCraft ? bookMax(R[bookSel]) : 1;  // Gottmodus: gleich ein ganzer Stapel
                sfx.playFx(FX_CLICK, 0.4f);
            }
            return;
        }
    }
}

Touch* Game::findTouch(int id) {
    for (auto& t : touches)
        if (t.active && t.id == id) return &t;
    return nullptr;
}

// ab 2.35 Knöpfe vibrieren beim Antippen (Schalter VIBRATION): alles, was dabei einen Ton der Oberfläche spielt, dazu Springen,
// Essen, Gießen und die Schnellleiste. Nur mit dem Finger, nicht am Controller.
void Game::touchDown(int id, float x, float y) {
    const uint32_t c = sfx.fxCount;
    touchDownAt(id, x, y);
    if (id == PAD_TOUCH_ID) return;
    bool hit = sfx.fxCount != c;
    if (!hit && mode == Mode::PLAY)
        if (const Touch* t = findTouch(id)) hit = t->role == Touch::JUMP || t->role == Touch::BAR || t->role == Touch::BAGBTN;
    if (hit) haptic(HAPTIC_BUTTON);
}

void Game::touchDownAt(int id, float x, float y) {
    if (id != PAD_TOUCH_ID) lastTouchT = now();  // ab 2.18 (padRecent)
    if (mode == Mode::MENU) { menuTap(x, y); return; }
    if (mode == Mode::PAUSE) { pauseTap(x, y); return; }  // ab 2.34
    if (mode == Mode::WORLDS) { worldsTap(x, y); return; }
    if (mode == Mode::MULTI) { multiTap(x, y); return; }  // ab 2.03
    if (mode == Mode::HANDBOOK) { handbookTap(x, y); return; }
    if (mode == Mode::OPTIONS) { optionsTap(x, y); return; }
    if (mode == Mode::STATS) { statsTap(x, y); return; }
    if (mode == Mode::ACHIEVE) { achTap(x, y); return; }  // ab 2.33
    if (mode == Mode::GALLERY) { galTap(x, y); return; }  // ab 2.36
    if (mode == Mode::SKINS) { skinTouch(x, y, true); return; }  // ab 1.74
    if (mode == Mode::CREATE) { createTap(x, y); return; }
    if (mode == Mode::LOADING) return;
    if (dead) {  // Todesbildschirm: nur der Knopf zählt
        float bx, by, bw, bh;
        deathBtnRect(bx, by, bw, bh);
        if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) { sfx.playFx(FX_CLICK, 0.6f); respawn(); }
        return;
    }
    Touch* t = nullptr;
    for (auto& s : touches)
        if (!s.active) { t = &s; break; }
    if (!t) return;
    *t = Touch();
    t->active = true;
    t->id = id;
    t->x = t->sx = t->lx = x;
    t->y = t->sy = t->ly = y;
    t->t0 = now();
    if (danceMenu && mode == Mode::PLAY) {  // ab 2.23: Auswahl der Tänze liegt über allem
        t->role = Touch::BAGBTN;
        danceMenuTap(x, y);
        return;
    }
    if (invOpen && !mapOpen && !dead && mode == Mode::PLAY && dist(x, y, danceBtnX(), bagY()) < bagR() * 1.2f) {  // ab 2.23: Tänze
        t->role = Touch::BAGBTN;
        danceMenu = true;
        danceSel = std::max(0, danceId);
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (invOpen && !mapOpen && !dead && mode == Mode::PLAY && dist(x, y, optBtnX(), bagY()) < bagR() * 1.2f) {  // ab 1.73: Einstellungen aus dem Spiel
        sfx.playFx(FX_CLICK, 0.5f);
        *t = Touch();
        releaseAll();
        optFromGame = true;
        openOptions();
        return;
    }
    if (invOpen && !mapOpen && !dead && mode == Mode::PLAY && dist(x, y, hbBtnX(), bagY()) < bagR() * 1.2f) {  // ab 1.72: Handbuch aus dem Spiel
        t->role = Touch::BAGBTN;
        sfx.playFx(FX_CLICK, 0.5f);
        *t = Touch();  // der Finger gehört ab jetzt zum Handbuch
        releaseAll();
        hbFromGame = true;
        openHandbook();
        return;
    }
    if (invOpen && !mapOpen && mode == Mode::PLAY && dist(x, y, camBtnX(), bagY()) < bagR() * 1.2f) {  // ab 1.61: Ich-Sicht / Außenperspektive (nur im Inventar)
        t->role = Touch::BAGBTN;
        camMode = (camMode + 1) % 3;  // ab 1.62: Ich-Sicht -> von hinten -> von vorn -> Ich-Sicht
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (showPerf && !invOpen && !dead && mode == Mode::PLAY && perfBox[2] > 0.f && perfHit(x, y)) {  // ab 1.96 Leistungsanzeige auf-/zuklappen
        t->role = Touch::BAGBTN;
        perfOpen = !perfOpen;
        sfx.playFx(FX_CLICK, 0.5f);
        return;
    }
    if (dist(x, y, bagX(), bagY()) < bagR() * 1.25f) {  // Rucksack-Button öffnet/schließt das Inventar
        t->role = Touch::BAGBTN;
        sfx.playFx(FX_CLICK, 0.5f);
        if (invOpen) closeInventory(); else openInventory();
        return;
    }
    if (invOpen && !mapOpen) {  // Karten-Knopf unter MENU (ab 1.56)
        float mx, my, mw, mh;
        mapBtnRect(mx, my, mw, mh);
        if (x >= mx && x <= mx + mw && y >= my && y <= my + mh) {
            t->role = Touch::BAGBTN;
            sfx.playFx(FX_CLICK, 0.5f);
            openMap();
            return;
        }
    }
    if (invOpen) {  // "MENU"-Knopf: speichern und zurück ins Startmenü
        float mx, my, mw, mh;
        menuBtnRect(mx, my, mw, mh);
        if (x >= mx && x <= mx + mw && y >= my && y <= my + mh) {
            t->role = Touch::BAGBTN;
            sfx.playFx(FX_CLICK, 0.5f);
            *t = Touch();
            openPause();  // ab 2.34 das Weltmenü (vorher gleich ins Hauptmenü)
            return;
        }
    }
    if (invOpen) {  // ab 1.92: im Bedienfeld gelten seine eigenen (ungeskalierten) Maße
        x = panelInX(x); y = panelInY(y);
        t->x = t->sx = t->lx = x;
        t->y = t->sy = t->ly = y;
    }
    if (invOpen && mapOpen) {  // ab 1.56 Karte (ab 1.58 nach dem MENU-Knopf, damit der auch bei offener Karte geht): Knöpfe, sonst Finger zum Verschieben/Zoomen
        mapTouchDown(*t, x, y);
        return;
    }
    if (invOpen) {  // im Inventar: Plätze antippen (aufnehmen / ablegen / tauschen)
        t->role = Touch::INV;
        invX = x;
        invY = y;
        if (screenMode == 4) { bookTap(x, y, true); return; }
        if (screenMode == 9) { sawTap(x, y); return; }  // ab 1.69
        layoutScreen(uiSlots, nullptr);
        int hit = -1;
        for (size_t i = 0; i < uiSlots.size(); ++i) {
            const UiSlot& u = uiSlots[i];
            if (x >= u.x && x <= u.x + u.s && y >= u.y && y <= u.y + u.s) { hit = int(i); break; }
        }
        if (hit < 0) return;
        const UiSlot& u = uiSlots[hit];
        if (u.kind == 0 || u.kind == 1 || u.kind == 7) {  // Platz: Stapel greifen (ziehen) oder per Doppeltipp teilen
            Stack* st = u.st;
            if (st == &inv.backpack && inv.held.empty() && !inv.bagEmpty()) { bagFullHint(); return; }  // voller Rucksack bleibt
            t->pressSlot = hit;
            if (inv.held.empty()) {
                if (st->empty()) return;
                double nowT = now();
                if (hit == lastTapSlot && nowT - lastTapT < 0.30) {  // Doppeltipp: halbe Menge in die Hand, Rest bleibt liegen
                    lastTapT = 0;
                    // ab 1.67: Doppeltipp auf Rüstung oder eine Kette (im Inventar, in der Hotbar oder im Rucksack) zieht sie an;
                    // was dort schon getragen wird, kommt auf den frei werdenden Platz (Tausch)
                    if (u.kind != 7 && quickEquip(st)) { t->pressSlot = -1; return; }
                    if (inv.splitHalf(*st)) {
                        handOrigin = st;
                        t->lifted = true;
                        t->splitNow = true;
                        sfx.playFx(FX_CLICK, 0.5f);
                        needsSave = true;
                        return;
                    }
                }
                if (favMode && invIndex(st) >= 0) {  // ab 1.95 Favoritenmodus: Stern setzen bzw. entfernen
                    toggleFav(st); sfx.playFx(FX_CLICK, 0.5f); t->pressSlot = -1; return;
                }
                heldFav = takeFav(st);  // ab 1.95 der Stern geht mit
                inv.held = *st;  // Stapel greifen: er folgt dem Finger
                *st = Stack();
                handOrigin = st;
                t->lifted = true;
            } else {
                t->lifted = true;  // Hand ist schon belegt (z.B. nach dem Teilen): Loslassen legt sie ab
            }
            return;
        }
        switch (u.kind) {  // einmalige Felder reagieren sofort
            case 9: openBag(); break;    // Rucksack öffnen
            case 12: bagBack(); break;   // zurück zum Inventar
            case 10: allIn(); break;
            case 11: allOut(); break;
            case 13: sortChest(); break;  // ab 1.58 Truhe sortieren
            case 14: sortBag(); break;        // ab 1.67 Rucksack sortieren
            case 15: sortInventory(); break;  // ab 1.67 Inventar sortieren
            case 16: quickStack(); break;     // ab 1.80 Schnellstapeln
            case 17: favMode = !favMode; break;  // ab 1.95 Favoritenmodus
            case 6: openBook(); break;  // Rezeptbuch öffnen
            case 8: graveTakeAll(); break;  // Grabstein: alles nehmen
            case 3: if (!inv.takeFrom(*u.st)) inv.takeToInventory(*u.st); break;            // Ofen-Ausgabe ebenso
            case 4: inv.trashHeld(); break;                              // Mülleimer: Stapel in der Hand löschen
        }
        sfx.playFx(FX_CLICK, 0.5f);
        needsSave = true;
        return;
    }
    if (showEatBtn() && dist(x, y, eatBtnX(), eatBtnY()) < altPx() * 10.f) {  // ab 1.76 Knopf ESSEN
        t->role = Touch::BAGBTN;
        startEat();
        return;
    }
    if (showWaterBtn() && dist(x, y, waterBtnX(), waterBtnY()) < altPx() * 10.f) {  // ab 1.80 Knopf GIESSEN
        t->role = Touch::BAGBTN;
        startWatering();
        return;
    }
    if ((riding >= 0 || seated) && dist(x, y, exitBtnX(), exitBtnY()) < altPx() * 10.f) {  // ab 1.61: aus dem Ballon aussteigen, ab 1.69 aufstehen
        t->role = Touch::BAGBTN;
        sfx.playFx(FX_CLICK, 0.5f);
        if (seated) standUp(); else dismountBalloon();
        return;
    }
    if (dist(x, y, jumpX(), jumpY()) < jumpR() * 1.3f) t->role = Touch::JUMP;
    else if (int sl = slotAt(x, y); sl >= 0) { t->role = Touch::BAR; selected = sl; }
    else if (offhandAt(x, y)) {  // Zweithand antippen: mit dem gewählten Hotbar-Platz tauschen (nur Fackeln passen hinein)
        t->role = Touch::BAR;
        Stack& hs = inv.slots[selected];
        if (hs.empty() || Inventory::offhandOk(hs)) { std::swap(hs, inv.offhand); sfx.playFx(FX_CLICK, 0.5f); needsSave = true; }
        else sfx.playFx(FX_CLICK, 0.2f);
    }
    else if (x < W * 0.4f) t->role = Touch::MOVE;
    else t->role = Touch::LOOK;
}

void Game::touchMove(int id, float x, float y) {
    if (mode == Mode::OPTIONS) { if (optDrag >= 0) setOptionFromX(optDrag, x); return; }
    if (mode == Mode::GALLERY) { galMove(x, y); return; }  // ab 2.36
    if (mode == Mode::SKINS) { skinTouch(x, y, false); return; }  // ab 1.74 Malen mit dem Finger
    Touch* t = findTouch(id);
    if (!t) return;
    if (t->role == Touch::MAP || t->role == Touch::INV) { x = panelInX(x); y = panelInY(y); }  // ab 1.92 Bedienfeld skaliert
    if (t->role == Touch::MAP) { mapTouchMove(*t, x, y); return; }
    t->x = x;
    t->y = y;
    if (t->role == Touch::INV) {
        invX = x;
        invY = y;
        if (!t->moved && dist(x, y, t->sx, t->sy) > H * 0.02f) t->moved = true;  // wirklich gezogen (kein Wackeln beim Antippen)
    }
    // Umsehen: mit dem LOOK-Finger, und auch mit einem Finger, der auf dem Sprung-Button liegt.
    // Erst nach kurzer Wegstrecke, damit leichtes Wackeln beim Tippen/Halten die Kamera nicht dreht
    // (sonst würde aus einem Tippen kein Setzen und aus einem Halten kein Abbauen).
    bool fromButton = t->role == Touch::JUMP;
    if ((fromButton || t->role == Touch::LOOK) && !t->moved && dist(x, y, t->sx, t->sy) > H * 0.025f) {
        t->moved = true;
        t->lx = x;
        t->ly = y;
    }
    if ((t->role == Touch::LOOK && (t->moved || t->breaking)) || (fromButton && t->moved)) {
        yaw += (x - t->lx) * 0.004f * lookMul();  // ab 1.67 mit Blickempfindlichkeit
        pitch -= (y - t->ly) * 0.004f * lookMul() * (invertLook ? -1.f : 1.f);  // ab 1.68 umkehrbar
        pitch = std::max(-1.5f, std::min(1.5f, pitch));
        t->lx = x;
        t->ly = y;
    }
}

void Game::touchUp(int id) {
    if (mode == Mode::OPTIONS) { optDrag = -1; return; }
    if (mode == Mode::GALLERY) { galDrag = false; return; }  // ab 2.36
    if (mode == Mode::SKINS) { skinStroke = false; return; }
    Touch* t = findTouch(id);
    if (!t) return;
    if (t->role == Touch::INV && invOpen && screenMode != 4 && screenMode != 9 && t->pressSlot >= 0) finishSlotPress(*t);
    if (t->role == Touch::INV && bookFillPending) {  // ab 2.09 grüner Haken losgelassen: kurz = gewählte Menge
        if (!bookFillDone && invOpen && screenMode == 4) bookDoCraft(bookQty);
        bookFillPending = false; bookFillDone = false;
    }
    // Kurz angetippt (nicht gewischt, nicht abgebaut): Block setzen bzw. Werkbank/Ofen/Truhe öffnen
    if (t->role == Touch::LOOK && !t->moved && !t->breaking && !invOpen && (now() - t->t0 < HOLD_BREAK_S || t->frames < 3)) doPlace();
    t->active = false;
}

void Game::releaseAll() {
    for (auto& t : touches) t.active = false;
    keysRelease();  // ab 2.25
}
