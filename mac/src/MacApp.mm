// Mac (Cocoa): Einstieg des Programms. Hier läuft das unveränderte android_main() des Spiels: diese Datei spielt die Rolle
// von android_native_app_glue. Sie legt Fenster und Menüleiste an, meldet dem Spiel Fenster, Fokus und Pause als APP_CMD_* und
// übersetzt Maus, Tastatur und Controller in die Ereignisse, die das Spiel von Android kennt:
//   Maus frei     -> ein Finger auf dem Bildschirm (Menüs, Inventar, Knöpfe; im Spiel ziehen = umsehen, tippen = setzen)
//   Maus gefangen -> umsehen wie am Rechner üblich; linke Taste = Q (abbauen, angreifen), rechte Taste = F (setzen, benutzen)
//   Mausrad       -> Bild auf / Bild ab (Platz in der Schnellleiste)
//   Tastatur      -> AKEYCODE_* (Belegung im Spiel, siehe android_main.cpp "Tastatur"), Esc = Zurück
//   Controller    -> Tasten und Achsen wie ein Android-Controller (GameController.framework)
// Das Spiel läuft im Hauptfaden; die Ereignisse von macOS werden in ALooper_pollOnce abgeholt (einmal je Bild), so wie die
// Xbox-Fassung ihr Fenster dort bedient. Grafik: OpenGL ES 3.0 über ANGLE auf Metal.
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <GameController/GameController.h>
#import <Carbon/Carbon.h>  // nur die Tastennummern kVK_...

#include <EGL/egl.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <deque>
#include <string>

#include "MacPlatform.h"
#include "android_native_app_glue.h"

// ANGLE (eglext_angle.h): Plattform-Anzeige mit Metal
#ifndef EGL_PLATFORM_ANGLE_ANGLE
#define EGL_PLATFORM_ANGLE_ANGLE 0x3202
#define EGL_PLATFORM_ANGLE_TYPE_ANGLE 0x3203
#endif
#ifndef EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE
#define EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE 0x3489
#endif

extern "C" void* objc_autoreleasePoolPush(void);
extern "C" void objc_autoreleasePoolPop(void* pool);

double dvhMacRefreshHz();  // (unten)
#ifdef DVH_DEV
void dvhMacAudioStat(long long* frames, int* peak);  // MacAudio.cpp (Testhilfe)
#endif

@class DvhView;

namespace {

// ---------------------------------------------------------------- Ereignisse für das Spiel
struct Ev {
    bool cmd = false;
    int32_t code = 0;        // cmd: APP_CMD_*; Taste: AKEYCODE_*
    int32_t type = 0;        // AINPUT_EVENT_TYPE_KEY / _MOTION
    int32_t source = 0;
    int32_t action = 0;
    int32_t meta = 0;        // Taste: AMETA_*
    int32_t repeat = 0;      // Taste: Wiederholung der gehaltenen Taste
    int32_t textCode = 0;    // Taste: AKEYCODE_* nach der Tastaturbelegung (zum Schreiben), 0 = keiner
    float x = 0.f, y = 0.f;  // Finger (Maus), in Pixeln der Zeichenfläche, Ursprung oben links
    float axis[24] = {};     // Controller-Achsen (AMOTION_EVENT_AXIS_*)
};
std::deque<Ev> g_queue;
Ev g_current;               // das gerade ausgelieferte Ereignis (AInputEvent zeigt darauf)
android_app g_app;
ANativeActivity g_activity;
std::string g_dataDir, g_assetDir;
NSWindow* g_window = nil;
DvhView* g_view = nil;
id g_delegate = nil;
id<NSObject> g_activityToken = nil;  // hält den Bildschirm an, solange das Spiel im Vordergrund läuft
bool g_exit = false;
bool g_focused = false;     // dem Spiel gemeldet (APP_CMD_GAINED_FOCUS)
bool g_touching = false;    // die linke Maustaste liegt als Finger auf dem Bildschirm
bool g_btnL = false, g_btnR = false;  // Maustasten, die gerade als Q bzw. F gedrückt gemeldet sind
bool g_escAsBack = false;   // das laufende Esc ging als "Zurück" ans Spiel
bool g_shiftL = false, g_shiftR = false;
double g_scrollAcc = 0.0;
void* g_pool = nullptr;     // Autorelease-Pool für alles zwischen zwei Aufrufen von ALooper_pollOnce (ein Bild)

// Maus fangen (umsehen ohne Zeiger): vom Spieler gewünscht (Tab schaltet um, Esc gibt frei), vom Spiel erlaubt (nur im
// Spiel ohne Inventar und Menü), wirksam nur im Vordergrund
bool g_wantCapture = true, g_playState = false, g_captured = false, g_skipDelta = false;
double g_lookDx = 0.0, g_lookDy = 0.0;
int g_mouseNote = 0;        // für den Hinweis im Spiel: 1 = gerade gefangen, 2 = gerade freigegeben
// Testhilfen (nur Entwickler-Builds, siehe unten): ohne sichtbares Fenster bzw. ohne dass das Fenster vorn sein muss
bool g_testMode = false, g_headless = false, g_fakeFocus = true;
std::string g_testPanelPath;  // (Tests) Antwort für den nächsten Dateidialog statt des Dialogs

void pushCmd(int32_t cmd) { Ev e; e.cmd = true; e.code = cmd; g_queue.push_back(e); }
void pushKey(int32_t code, bool down, int32_t source = AINPUT_SOURCE_KEYBOARD, int32_t meta = 0, bool repeat = false, int32_t textCode = 0) {
    Ev e;
    e.type = AINPUT_EVENT_TYPE_KEY; e.source = source; e.code = code;
    e.action = down ? AKEY_EVENT_ACTION_DOWN : AKEY_EVENT_ACTION_UP;
    e.meta = meta; e.repeat = repeat ? 1 : 0; e.textCode = textCode;
    g_queue.push_back(e);
}

CGFloat backingScale() { return g_window ? g_window.backingScaleFactor : 1.0; }

// ---------------------------------------------------------------- Tastatur
int32_t keyFromVk(unsigned short vk) {
    switch (vk) {
        case kVK_ANSI_A: return AKEYCODE_A; case kVK_ANSI_B: return AKEYCODE_B; case kVK_ANSI_C: return AKEYCODE_C;
        case kVK_ANSI_D: return AKEYCODE_D; case kVK_ANSI_E: return AKEYCODE_E; case kVK_ANSI_F: return AKEYCODE_F;
        case kVK_ANSI_G: return AKEYCODE_G; case kVK_ANSI_H: return AKEYCODE_H; case kVK_ANSI_I: return AKEYCODE_I;
        case kVK_ANSI_J: return AKEYCODE_J; case kVK_ANSI_K: return AKEYCODE_K; case kVK_ANSI_L: return AKEYCODE_L;
        case kVK_ANSI_M: return AKEYCODE_M; case kVK_ANSI_N: return AKEYCODE_N; case kVK_ANSI_O: return AKEYCODE_O;
        case kVK_ANSI_P: return AKEYCODE_P; case kVK_ANSI_Q: return AKEYCODE_Q; case kVK_ANSI_R: return AKEYCODE_R;
        case kVK_ANSI_S: return AKEYCODE_S; case kVK_ANSI_T: return AKEYCODE_T; case kVK_ANSI_U: return AKEYCODE_U;
        case kVK_ANSI_V: return AKEYCODE_V; case kVK_ANSI_W: return AKEYCODE_W; case kVK_ANSI_X: return AKEYCODE_X;
        case kVK_ANSI_Y: return AKEYCODE_Y; case kVK_ANSI_Z: return AKEYCODE_Z;
        case kVK_ANSI_0: return AKEYCODE_0; case kVK_ANSI_1: return AKEYCODE_1; case kVK_ANSI_2: return AKEYCODE_2;
        case kVK_ANSI_3: return AKEYCODE_3; case kVK_ANSI_4: return AKEYCODE_4; case kVK_ANSI_5: return AKEYCODE_5;
        case kVK_ANSI_6: return AKEYCODE_6; case kVK_ANSI_7: return AKEYCODE_7; case kVK_ANSI_8: return AKEYCODE_8;
        case kVK_ANSI_9: return AKEYCODE_9;
        case kVK_ANSI_Keypad0: return AKEYCODE_NUMPAD_0; case kVK_ANSI_Keypad1: return AKEYCODE_NUMPAD_1;
        case kVK_ANSI_Keypad2: return AKEYCODE_NUMPAD_2; case kVK_ANSI_Keypad3: return AKEYCODE_NUMPAD_3;
        case kVK_ANSI_Keypad4: return AKEYCODE_NUMPAD_4; case kVK_ANSI_Keypad5: return AKEYCODE_NUMPAD_5;
        case kVK_ANSI_Keypad6: return AKEYCODE_NUMPAD_6; case kVK_ANSI_Keypad7: return AKEYCODE_NUMPAD_7;
        case kVK_ANSI_Keypad8: return AKEYCODE_NUMPAD_8; case kVK_ANSI_Keypad9: return AKEYCODE_NUMPAD_9;
        case kVK_ANSI_KeypadDecimal: return AKEYCODE_NUMPAD_DOT; case kVK_ANSI_KeypadMinus: return AKEYCODE_NUMPAD_SUBTRACT;
        case kVK_ANSI_KeypadPlus: return AKEYCODE_NUMPAD_ADD; case kVK_ANSI_KeypadMultiply: return AKEYCODE_NUMPAD_MULTIPLY;
        case kVK_ANSI_KeypadDivide: return AKEYCODE_NUMPAD_DIVIDE; case kVK_ANSI_KeypadEnter: return AKEYCODE_NUMPAD_ENTER;
        case kVK_ANSI_KeypadEquals: return AKEYCODE_NUMPAD_EQUALS;
        case kVK_ANSI_Comma: return AKEYCODE_COMMA; case kVK_ANSI_Period: return AKEYCODE_PERIOD;
        case kVK_ANSI_Minus: return AKEYCODE_MINUS; case kVK_ANSI_Equal: return AKEYCODE_EQUALS;
        case kVK_ANSI_Slash: return AKEYCODE_SLASH; case kVK_ANSI_Backslash: return AKEYCODE_BACKSLASH;
        case kVK_ANSI_Semicolon: return AKEYCODE_SEMICOLON; case kVK_ANSI_Quote: return AKEYCODE_APOSTROPHE;
        case kVK_ANSI_LeftBracket: return AKEYCODE_LEFT_BRACKET; case kVK_ANSI_RightBracket: return AKEYCODE_RIGHT_BRACKET;
        case kVK_ANSI_Grave: return AKEYCODE_GRAVE;
        case kVK_Space: return AKEYCODE_SPACE; case kVK_Return: return AKEYCODE_ENTER; case kVK_Delete: return AKEYCODE_DEL;
        case kVK_ForwardDelete: return AKEYCODE_FORWARD_DEL;
        case kVK_LeftArrow: return AKEYCODE_DPAD_LEFT; case kVK_RightArrow: return AKEYCODE_DPAD_RIGHT;
        case kVK_UpArrow: return AKEYCODE_DPAD_UP; case kVK_DownArrow: return AKEYCODE_DPAD_DOWN;
        case kVK_PageUp: return AKEYCODE_PAGE_UP; case kVK_PageDown: return AKEYCODE_PAGE_DOWN;
        case kVK_Home: return AKEYCODE_MOVE_HOME; case kVK_End: return AKEYCODE_MOVE_END;
        default: return 0;
    }
}
// Zum Schreiben (Name einer Welt, Spielername): die Taste nach dem Zeichen, das sie mit der eingestellten Tastaturbelegung
// erzeugt. Auf einer deutschen Tastatur liegen z. B. Y und Z anders als auf der amerikanischen, nach der kVK_... zählt.
int32_t textCodeOf(NSEvent* e) {
    NSString* s = e.characters;
    if (s.length != 1) return 0;
    const unichar c = [s characterAtIndex:0];
    if (c >= 'a' && c <= 'z') return AKEYCODE_A + (c - 'a');
    if (c >= 'A' && c <= 'Z') return AKEYCODE_A + (c - 'A');
    if (c >= '0' && c <= '9') return AKEYCODE_0 + (c - '0');
    if (c == ' ') return AKEYCODE_SPACE;
    if (c == '-') return AKEYCODE_MINUS;
    if (c == '.') return AKEYCODE_PERIOD;
    if (c == ',') return AKEYCODE_COMMA;
    return 0;
}
int32_t metaOf(NSEventModifierFlags f) {
    int32_t m = 0;
    if (f & NSEventModifierFlagShift) m |= AMETA_SHIFT_ON;
    if (f & NSEventModifierFlagOption) m |= AMETA_ALT_ON;
    if (f & NSEventModifierFlagControl) m |= AMETA_CTRL_ON;
    if (f & NSEventModifierFlagCommand) m |= AMETA_META_ON;
    return m;
}

// ---------------------------------------------------------------- Maus
void pointerPos(NSEvent* e, float& x, float& y);  // (unten, braucht die Ansicht)

void releaseMouseButtons() {  // gehaltene Maustasten (als Q und F gemeldet) und den Finger loslassen
    if (g_btnL) { pushKey(AKEYCODE_Q, false); g_btnL = false; }
    if (g_btnR) { pushKey(AKEYCODE_F, false); g_btnR = false; }
    if (g_touching) {
        Ev e; e.type = AINPUT_EVENT_TYPE_MOTION; e.source = AINPUT_SOURCE_TOUCHSCREEN; e.action = AMOTION_EVENT_ACTION_CANCEL;
        g_queue.push_back(e);
        g_touching = false;
    }
}
void applyCapture() {
    const bool want = g_wantCapture && g_playState && g_focused && g_window && !g_exit;
    if (want == g_captured) return;
    releaseMouseButtons();
    g_captured = want;
    g_lookDx = g_lookDy = 0.0;
    if (g_testMode) return;  // Tests: der Zeiger des Rechners bleibt, wie er ist
    if (want) {
        // Zeiger in die Mitte des Fensters (Klicks landen dann sicher im Spiel), verstecken und von der Maus lösen
        const NSRect content = [g_window contentRectForFrameRect:g_window.frame];
        const CGFloat mainH = NSScreen.screens.count ? NSScreen.screens[0].frame.size.height : content.size.height;
        CGWarpMouseCursorPosition(CGPointMake(NSMidX(content), mainH - NSMidY(content)));
        CGAssociateMouseAndMouseCursorPosition(false);
        [NSCursor hide];
        g_skipDelta = true;  // die erste Bewegung nach dem Sprung des Zeigers zählt nicht
    } else {
        CGAssociateMouseAndMouseCursorPosition(true);
        [NSCursor unhide];
    }
}
// Ereignisse der gefangenen Maus (gehen nicht an das Fenster). true = verarbeitet.
bool handleCaptured(NSEvent* e) {
    if (!g_captured) return false;
    switch (e.type) {
        case NSEventTypeMouseMoved: case NSEventTypeLeftMouseDragged: case NSEventTypeRightMouseDragged: case NSEventTypeOtherMouseDragged:
            if (g_skipDelta) g_skipDelta = false;
            else { g_lookDx += e.deltaX; g_lookDy += e.deltaY; }
            return true;
        case NSEventTypeLeftMouseDown: if (!g_btnL) { pushKey(AKEYCODE_Q, true); g_btnL = true; } return true;
        case NSEventTypeLeftMouseUp: if (g_btnL) { pushKey(AKEYCODE_Q, false); g_btnL = false; } return true;
        case NSEventTypeRightMouseDown: if (!g_btnR) { pushKey(AKEYCODE_F, true); g_btnR = true; } return true;
        case NSEventTypeRightMouseUp: if (g_btnR) { pushKey(AKEYCODE_F, false); g_btnR = false; } return true;
        case NSEventTypeOtherMouseDown: case NSEventTypeOtherMouseUp: return true;
        default: return false;
    }
}
void scrollSteps(NSEvent* e) {  // Mausrad und Trackpad: Platz in der Schnellleiste zurück (hoch) bzw. weiter (runter)
    if (e.momentumPhase != NSEventPhaseNone) return;  // Nachlaufen des Trackpads nicht
    double d = e.scrollingDeltaY;
    if (d == 0.0) return;
    int steps = 0;
    if (e.hasPreciseScrollingDeltas) {
        if ((g_scrollAcc > 0.0) != (d > 0.0)) g_scrollAcc = 0.0;
        g_scrollAcc += d;
        while (g_scrollAcc >= 30.0) { g_scrollAcc -= 30.0; ++steps; }
        while (g_scrollAcc <= -30.0) { g_scrollAcc += 30.0; --steps; }
    } else steps = d > 0.0 ? 1 : -1;
    steps = std::max(-3, std::min(3, steps));
    for (; steps > 0; --steps) { pushKey(AKEYCODE_PAGE_UP, true); pushKey(AKEYCODE_PAGE_UP, false); }
    for (; steps < 0; ++steps) { pushKey(AKEYCODE_PAGE_DOWN, true); pushKey(AKEYCODE_PAGE_DOWN, false); }
}

// ---------------------------------------------------------------- Controller
struct PadState { uint32_t buttons = 0; float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; };
PadState g_pad;
enum { PB_A = 1 << 0, PB_B = 1 << 1, PB_X = 1 << 2, PB_Y = 1 << 3, PB_L1 = 1 << 4, PB_R1 = 1 << 5, PB_START = 1 << 6, PB_SELECT = 1 << 7,
       PB_UP = 1 << 8, PB_DOWN = 1 << 9, PB_LEFT = 1 << 10, PB_RIGHT = 1 << 11, PB_L3 = 1 << 12, PB_R3 = 1 << 13 };

void readPad(PadState& s) {
    s = PadState();
    GCExtendedGamepad* g = nil;
    for (GCController* c in GCController.controllers)
        if (c.extendedGamepad) { g = c.extendedGamepad; break; }  // der erste verbundene Controller steuert
    if (!g) return;
    if (g.buttonA.pressed) s.buttons |= PB_A;
    if (g.buttonB.pressed) s.buttons |= PB_B;
    if (g.buttonX.pressed) s.buttons |= PB_X;
    if (g.buttonY.pressed) s.buttons |= PB_Y;
    if (g.leftShoulder.pressed) s.buttons |= PB_L1;
    if (g.rightShoulder.pressed) s.buttons |= PB_R1;
    if (g.buttonMenu.pressed) s.buttons |= PB_START;
    if (g.buttonOptions && g.buttonOptions.pressed) s.buttons |= PB_SELECT;
    if (g.dpad.up.pressed) s.buttons |= PB_UP;
    if (g.dpad.down.pressed) s.buttons |= PB_DOWN;
    if (g.dpad.left.pressed) s.buttons |= PB_LEFT;
    if (g.dpad.right.pressed) s.buttons |= PB_RIGHT;
    if (g.leftThumbstickButton && g.leftThumbstickButton.pressed) s.buttons |= PB_L3;
    if (g.rightThumbstickButton && g.rightThumbstickButton.pressed) s.buttons |= PB_R3;
    s.lx = g.leftThumbstick.xAxis.value; s.ly = g.leftThumbstick.yAxis.value;
    s.rx = g.rightThumbstick.xAxis.value; s.ry = g.rightThumbstick.yAxis.value;
    s.lt = g.leftTrigger.value; s.rt = g.rightTrigger.value;
}
void pollPad() {
    static const struct { uint32_t bit; int32_t key; } MAP[] = {
        {PB_A, AKEYCODE_BUTTON_A}, {PB_B, AKEYCODE_BUTTON_B}, {PB_X, AKEYCODE_BUTTON_X}, {PB_Y, AKEYCODE_BUTTON_Y},
        {PB_L1, AKEYCODE_BUTTON_L1}, {PB_R1, AKEYCODE_BUTTON_R1}, {PB_START, AKEYCODE_BUTTON_START}, {PB_SELECT, AKEYCODE_BUTTON_SELECT},
        {PB_UP, AKEYCODE_DPAD_UP}, {PB_DOWN, AKEYCODE_DPAD_DOWN}, {PB_LEFT, AKEYCODE_DPAD_LEFT}, {PB_RIGHT, AKEYCODE_DPAD_RIGHT},
        {PB_L3, AKEYCODE_BUTTON_THUMBL}, {PB_R3, AKEYCODE_BUTTON_THUMBR},
    };
    PadState s;
    readPad(s);  // ohne Controller: alles losgelassen
    for (const auto& m : MAP) {
        const bool was = (g_pad.buttons & m.bit) != 0, now = (s.buttons & m.bit) != 0;
        if (was != now) pushKey(m.key, now, AINPUT_SOURCE_GAMEPAD);
    }
    const float eps = 0.002f;
    if (std::fabs(s.lx - g_pad.lx) > eps || std::fabs(s.ly - g_pad.ly) > eps || std::fabs(s.rx - g_pad.rx) > eps ||
        std::fabs(s.ry - g_pad.ry) > eps || std::fabs(s.lt - g_pad.lt) > eps || std::fabs(s.rt - g_pad.rt) > eps) {
        Ev e; e.type = AINPUT_EVENT_TYPE_MOTION; e.source = AINPUT_SOURCE_JOYSTICK; e.action = AMOTION_EVENT_ACTION_MOVE;
        e.axis[AMOTION_EVENT_AXIS_X] = s.lx;
        e.axis[AMOTION_EVENT_AXIS_Y] = -s.ly;   // Android: unten = positiv
        e.axis[AMOTION_EVENT_AXIS_Z] = s.rx;    // rechter Stick wie beim Xbox-Controller unter Android
        e.axis[AMOTION_EVENT_AXIS_RZ] = -s.ry;
        e.axis[AMOTION_EVENT_AXIS_LTRIGGER] = s.lt;
        e.axis[AMOTION_EVENT_AXIS_RTRIGGER] = s.rt;
        g_queue.push_back(e);
    }
    g_pad = s;
}

// ---------------------------------------------------------------- Fokus
// Das Spiel läuft (und hört man) nur, solange das Fenster vorn ist, wie die App auf dem Handy. Beim Verlassen wird gespeichert.
void updateFocus() {
    const bool active = !g_exit && g_window && (g_testMode ? g_fakeFocus : (NSApp.active && g_window.keyWindow && !g_window.miniaturized));
    if (active == g_focused) return;
    g_focused = active;
    if (active) {
        pushCmd(APP_CMD_RESUME);
        pushCmd(APP_CMD_GAINED_FOCUS);
        if (!g_activityToken)
            g_activityToken = [[NSProcessInfo processInfo] beginActivityWithOptions:(NSActivityUserInitiated | NSActivityIdleDisplaySleepDisabled)
                                                                             reason:@"Delvehollow"];
    } else {
        releaseMouseButtons();
        g_shiftL = g_shiftR = false;
        g_pad = PadState();  // beim Zurückkommen gilt alles als losgelassen
        pushCmd(APP_CMD_LOST_FOCUS);
        pushCmd(APP_CMD_PAUSE);  // speichern (das Spiel hält an, bis das Fenster wieder vorn ist)
        if (g_activityToken) { [[NSProcessInfo processInfo] endActivity:g_activityToken]; g_activityToken = nil; }
    }
    applyCapture();
}

// ---------------------------------------------------------------- Auslieferung an das Spiel
void processCmd(android_app* app, android_poll_source*) {
    if (app->onAppCmd) app->onAppCmd(app, g_current.code);
}
void processInput(android_app* app, android_poll_source*) {
    if (app->onInputEvent) app->onInputEvent(app, reinterpret_cast<AInputEvent*>(&g_current));
}
android_poll_source g_cmdSource{1, &g_app, processCmd};
android_poll_source g_inputSource{2, &g_app, processInput};

bool isGerman() {
    NSString* l = NSLocale.preferredLanguages.firstObject;
    return l && [l hasPrefix:@"de"];
}

}  // namespace

// ---------------------------------------------------------------- Ansicht (Zeichenfläche und Eingabe)
@interface DvhView : NSView
@end

@implementation DvhView
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        CALayer* layer = [CALayer layer];  // ANGLE hängt seine Metal-Ebene als Unterebene hinein
        layer.backgroundColor = CGColorGetConstantColor(kCGColorBlack);
        layer.opaque = YES;
        self.layer = layer;
        self.wantsLayer = YES;
        self.layerContentsRedrawPolicy = NSViewLayerContentsRedrawNever;
    }
    return self;
}
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isOpaque { return YES; }
- (void)syncScale {  // Zeichenfläche in Bildschirmpixeln (Retina), auch nach dem Wechsel auf einen anderen Bildschirm
    const CGFloat s = self.window ? self.window.backingScaleFactor : 1.0;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    self.layer.contentsScale = s;
    for (CALayer* sub in self.layer.sublayers) {
        sub.contentsScale = s;
        sub.frame = self.layer.bounds;
    }
    [CATransaction commit];
}
- (void)viewDidChangeBackingProperties { [super viewDidChangeBackingProperties]; [self syncScale]; }
- (void)setFrameSize:(NSSize)size { [super setFrameSize:size]; [self syncScale]; }

// Maus frei: die linke Taste ist ein Finger, die rechte setzt bzw. benutzt (wie F)
- (void)touch:(int32_t)action event:(NSEvent*)e {
    Ev ev;
    ev.type = AINPUT_EVENT_TYPE_MOTION; ev.source = AINPUT_SOURCE_TOUCHSCREEN; ev.action = action;
    pointerPos(e, ev.x, ev.y);
    g_queue.push_back(ev);
}
- (void)mouseDown:(NSEvent*)e { if (!g_focused) return; if (g_touching) [self touch:AMOTION_EVENT_ACTION_UP event:e]; g_touching = true; [self touch:AMOTION_EVENT_ACTION_DOWN event:e]; }
- (void)mouseDragged:(NSEvent*)e { if (g_touching) [self touch:AMOTION_EVENT_ACTION_MOVE event:e]; }
- (void)mouseUp:(NSEvent*)e { if (g_touching) { g_touching = false; [self touch:AMOTION_EVENT_ACTION_UP event:e]; } }
- (void)rightMouseDown:(NSEvent*)e { if (g_focused && !g_btnR) { pushKey(AKEYCODE_F, true); g_btnR = true; } }
- (void)rightMouseUp:(NSEvent*)e { if (g_btnR) { pushKey(AKEYCODE_F, false); g_btnR = false; } }
- (void)scrollWheel:(NSEvent*)e { if (g_focused) scrollSteps(e); }

- (void)keyDown:(NSEvent*)e {
    if (!g_focused || (e.modifierFlags & NSEventModifierFlagCommand)) return;
    const unsigned short vk = e.keyCode;
    if (vk == kVK_Escape) {  // Esc: gefangene Maus freigeben, sonst "Zurück" (Inventar zu, im Spiel ins Menü)
        if (e.isARepeat) return;
        if (g_captured) { g_wantCapture = false; applyCapture(); g_mouseNote = 2; g_escAsBack = false; }
        else { pushKey(AKEYCODE_BACK, true); g_escAsBack = true; }
        return;
    }
    if (vk == kVK_Tab) {  // Tab: Maus fangen bzw. freigeben
        if (e.isARepeat || !g_playState) return;
        g_wantCapture = !g_wantCapture;
        applyCapture();
        g_mouseNote = g_wantCapture ? 1 : 2;
        return;
    }
    const int32_t code = keyFromVk(vk);
    if (code) pushKey(code, true, AINPUT_SOURCE_KEYBOARD, metaOf(e.modifierFlags), e.isARepeat, textCodeOf(e));
}
- (void)keyUp:(NSEvent*)e {
    const unsigned short vk = e.keyCode;
    if (vk == kVK_Escape) { if (g_escAsBack) { pushKey(AKEYCODE_BACK, false); g_escAsBack = false; } return; }
    const int32_t code = keyFromVk(vk);
    if (code) pushKey(code, false, AINPUT_SOURCE_KEYBOARD, metaOf(e.modifierFlags));
}
- (void)flagsChanged:(NSEvent*)e {  // Umschalttasten (im Ballon und mit Noclip: sinken)
    const NSUInteger f = e.modifierFlags;
    const bool l = (f & 0x2) != 0, r = (f & 0x4) != 0;  // NX_DEVICELSHIFTKEYMASK, NX_DEVICERSHIFTKEYMASK
    if (l != g_shiftL) { g_shiftL = l; if (g_focused || !l) pushKey(AKEYCODE_SHIFT_LEFT, l, AINPUT_SOURCE_KEYBOARD, metaOf(f)); }
    if (r != g_shiftR) { g_shiftR = r; if (g_focused || !r) pushKey(AKEYCODE_SHIFT_RIGHT, r, AINPUT_SOURCE_KEYBOARD, metaOf(f)); }
}
@end

namespace {
void pointerPos(NSEvent* e, float& x, float& y) {
    const NSPoint p = [g_view convertPoint:e.locationInWindow fromView:nil];
    const NSSize sz = g_view.bounds.size;
    const CGFloat s = backingScale();
    x = float(std::max<CGFloat>(0.0, std::min<CGFloat>(p.x * s, sz.width * s - 1.0)));
    y = float(std::max<CGFloat>(0.0, std::min<CGFloat>((sz.height - p.y) * s, sz.height * s - 1.0)));
}
}  // namespace

// ---------------------------------------------------------------- Programm und Fenster
@interface DvhDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end

@implementation DvhDelegate
// Beenden (Menü, Cmd-Q, Schließen des Fensters): das Spiel speichert erst und endet dann selbst (siehe ALooper_pollOnce)
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender { g_exit = true; applyCapture(); return NSTerminateCancel; }
- (BOOL)windowShouldClose:(NSWindow*)sender { g_exit = true; applyCapture(); return NO; }
- (BOOL)applicationSupportsSecureRestorableState:(NSApplication*)app { return YES; }
- (void)applicationDidBecomeActive:(NSNotification*)n { updateFocus(); }
- (void)applicationDidResignActive:(NSNotification*)n { updateFocus(); }
- (void)windowDidBecomeKey:(NSNotification*)n { updateFocus(); }
- (void)windowDidResignKey:(NSNotification*)n { updateFocus(); }
- (void)windowDidMiniaturize:(NSNotification*)n { updateFocus(); }
- (void)windowDidDeminiaturize:(NSNotification*)n { updateFocus(); }
- (void)windowDidChangeScreen:(NSNotification*)n { [g_view syncScale]; }
- (void)windowDidResize:(NSNotification*)n { [g_view syncScale]; }
- (void)toggleFullScreenDvh:(id)sender { [g_window toggleFullScreen:nil]; }
@end

namespace {

void buildMenu() {
    const bool de = isGerman();
    NSMenu* bar = [[NSMenu alloc] init];
    NSMenuItem* appItem = [[NSMenuItem alloc] init];
    [bar addItem:appItem];
    NSMenu* app = [[NSMenu alloc] init];
    [app addItemWithTitle:(de ? @"Über Delvehollow" : @"About Delvehollow") action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:(de ? @"Delvehollow ausblenden" : @"Hide Delvehollow") action:@selector(hide:) keyEquivalent:@"h"];
    NSMenuItem* others = [app addItemWithTitle:(de ? @"Andere ausblenden" : @"Hide Others") action:@selector(hideOtherApplications:) keyEquivalent:@"h"];
    others.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
    [app addItemWithTitle:(de ? @"Alle einblenden" : @"Show All") action:@selector(unhideAllApplications:) keyEquivalent:@""];
    [app addItem:[NSMenuItem separatorItem]];
    [app addItemWithTitle:(de ? @"Delvehollow beenden" : @"Quit Delvehollow") action:@selector(terminate:) keyEquivalent:@"q"];
    appItem.submenu = app;

    NSMenuItem* winItem = [[NSMenuItem alloc] init];
    [bar addItem:winItem];
    NSMenu* win = [[NSMenu alloc] initWithTitle:(de ? @"Fenster" : @"Window")];
    NSMenuItem* fs = [win addItemWithTitle:(de ? @"Vollbild ein/aus" : @"Toggle Full Screen") action:@selector(toggleFullScreenDvh:) keyEquivalent:@"f"];
    fs.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
    fs.target = g_delegate;
    [win addItemWithTitle:(de ? @"Im Dock ablegen" : @"Minimize") action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [win addItemWithTitle:(de ? @"Schließen" : @"Close") action:@selector(performClose:) keyEquivalent:@"w"];
    winItem.submenu = win;
    NSApp.mainMenu = bar;
    NSApp.windowsMenu = win;
}

void createWindow(int wantW, int wantH, bool hasPos, double posX, double posY) {
    NSScreen* screen = NSScreen.mainScreen;
    const NSRect vis = screen ? screen.visibleFrame : NSMakeRect(0, 0, 1440, 900);
    CGFloat w = wantW > 0 ? wantW : std::min<CGFloat>(1600.0, std::floor(vis.size.width * 0.86));
    CGFloat h = wantH > 0 ? wantH : std::floor(w * 9.0 / 16.0);
    if (wantH <= 0 && h > vis.size.height * 0.86) { h = std::floor(vis.size.height * 0.86); w = std::floor(h * 16.0 / 9.0); }
    const NSRect rect = NSMakeRect(0, 0, w, h);
    NSWindow.allowsAutomaticWindowTabbing = NO;
    g_window = [[NSWindow alloc] initWithContentRect:rect
                                           styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable)
                                             backing:NSBackingStoreBuffered
                                               defer:NO];
    g_window.title = @"Delvehollow";
    g_window.releasedWhenClosed = NO;
    g_window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    g_window.contentMinSize = NSMakeSize(640, 360);
    g_window.acceptsMouseMovedEvents = YES;
    g_window.backgroundColor = NSColor.blackColor;
    g_window.delegate = g_delegate;
    if (hasPos) [g_window setFrameOrigin:NSMakePoint(posX, posY)];
    else [g_window center];
    if (wantW <= 0 && !hasPos) [g_window setFrameAutosaveName:@"DelvehollowMain"];  // Größe und Lage vom letzten Mal
    g_view = [[DvhView alloc] initWithFrame:rect];
    g_window.contentView = g_view;
    [g_window makeFirstResponder:g_view];
    [g_view syncScale];
    if (g_headless) return;  // (Tests) das Fenster bleibt unsichtbar
    if (g_testMode) [g_window orderFront:nil];
    else [g_window makeKeyAndOrderFront:nil];
}

#ifdef DVH_DEV
// ---------------------------------------------------------------- Testhilfen (nur Entwickler-Builds)
// Aufruf mit --headless (kein sichtbares Fenster) oder --focus (sichtbares Fenster, muss nicht vorn sein): Das Spiel läuft, als
// wäre das Fenster vorn, und der Zeiger des Rechners bleibt unberührt. Die Datei <Datenordner>/mac.cmd liefert Eingaben, die
// durch dieselben Stellen der Ansicht laufen wie die echten Ereignisse von macOS (eine Zeile je Befehl):
//   down X Y | move X Y | up X Y   linke Maustaste (Pixel der Zeichenfläche, Ursprung oben links)
//   rdown | rup                    rechte Maustaste
//   rel DX DY                      Mausbewegung (für die gefangene Maus)
//   scroll N                       Mausrad, N Rasten (positiv = hoch)
//   key VK [ZEICHEN] [repeat]      Taste drücken (VK = Tastennummer von macOS, dezimal); keyup VK = loslassen
//   shift 0|1                      linke Umschalttaste
//   sleep MS                       so lange warten, bevor es weitergeht
//   focus 0|1                      Fenster nicht vorn / vorn (wie Wechsel zu einem anderen Programm)
//   size W H | pos X Y             Größe der Zeichenfläche in Punkten, Lage des Fensters (linke untere Ecke)
//   fullscreen | quit | info       Vollbild umschalten, beenden (wie Cmd-Q), Zustand ins Protokoll (MACSTAT)
//   panel PFAD                     der nächste Dateidialog (Welt exportieren/importieren) antwortet mit dieser Datei
std::deque<std::string> g_testLines;
double g_testDue = 0.0, g_testNextPoll = 0.0;

NSPoint testPoint(double X, double Y) {
    const CGFloat s = backingScale();
    return NSMakePoint(X / s, g_view.bounds.size.height - Y / s);
}
NSEvent* testMouseEvent(NSEventType t, double X, double Y) {
    return [NSEvent mouseEventWithType:t location:testPoint(X, Y) modifierFlags:0 timestamp:CACurrentMediaTime()
                          windowNumber:g_window.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1.f];
}
NSEvent* testKeyEvent(NSEventType t, int vk, NSString* chars, bool rep, NSEventModifierFlags flags = 0) {
    return [NSEvent keyEventWithType:t location:NSZeroPoint modifierFlags:flags timestamp:CACurrentMediaTime()
                        windowNumber:g_window.windowNumber context:nil characters:chars charactersIgnoringModifiers:chars
                           isARepeat:rep keyCode:(unsigned short)vk];
}
void testRun(const std::string& line) {
    char c[32] = "", s1[32] = "", s2[32] = "";
    double a = 0.0, b = 0.0;
    if (std::sscanf(line.c_str(), "%31s", c) != 1) return;
    const std::string cmd = c;
    if ((cmd == "down" || cmd == "move" || cmd == "up") && std::sscanf(line.c_str(), "%*s %lf %lf", &a, &b) == 2) {
        const NSEventType t = cmd == "down" ? NSEventTypeLeftMouseDown : cmd == "up" ? NSEventTypeLeftMouseUp : NSEventTypeLeftMouseDragged;
        NSEvent* e = testMouseEvent(t, a, b);
        if (handleCaptured(e)) return;
        if (cmd == "down") [g_view mouseDown:e]; else if (cmd == "up") [g_view mouseUp:e]; else [g_view mouseDragged:e];
    } else if (cmd == "rdown" || cmd == "rup") {
        NSEvent* e = testMouseEvent(cmd == "rdown" ? NSEventTypeRightMouseDown : NSEventTypeRightMouseUp, 10, 10);
        if (handleCaptured(e)) return;
        if (cmd == "rdown") [g_view rightMouseDown:e]; else [g_view rightMouseUp:e];
    } else if (cmd == "rel" && std::sscanf(line.c_str(), "%*s %lf %lf", &a, &b) == 2) {
        CGEventRef ce = CGEventCreateMouseEvent(nullptr, kCGEventMouseMoved, CGPointMake(0, 0), kCGMouseButtonLeft);
        CGEventSetIntegerValueField(ce, kCGMouseEventDeltaX, int64_t(a));
        CGEventSetIntegerValueField(ce, kCGMouseEventDeltaY, int64_t(b));
        NSEvent* e = [NSEvent eventWithCGEvent:ce];
        CFRelease(ce);
        if (e) handleCaptured(e);
    } else if (cmd == "scroll" && std::sscanf(line.c_str(), "%*s %lf", &a) == 1) {
        CGEventRef ce = CGEventCreateScrollWheelEvent(nullptr, kCGScrollEventUnitLine, 1, int32_t(a));
        NSEvent* e = [NSEvent eventWithCGEvent:ce];
        CFRelease(ce);
        if (e) [g_view scrollWheel:e];
    } else if (cmd == "key" && std::sscanf(line.c_str(), "%*s %lf %31s %31s", &a, s1, s2) >= 1) {
        const bool rep = std::strcmp(s1, "repeat") == 0 || std::strcmp(s2, "repeat") == 0;
        NSString* chars = (s1[0] && std::strcmp(s1, "repeat") != 0 && std::strcmp(s1, "-") != 0) ? [NSString stringWithUTF8String:s1] : @"";
        [g_view keyDown:testKeyEvent(NSEventTypeKeyDown, int(a), chars, rep)];
    } else if (cmd == "keyup" && std::sscanf(line.c_str(), "%*s %lf", &a) == 1) {
        [g_view keyUp:testKeyEvent(NSEventTypeKeyUp, int(a), @"", false)];
    } else if (cmd == "shift" && std::sscanf(line.c_str(), "%*s %lf", &a) == 1) {
        [g_view flagsChanged:testKeyEvent(NSEventTypeFlagsChanged, kVK_Shift, @"", false, a != 0.0 ? (NSEventModifierFlagShift | 0x2) : 0)];
    } else if (cmd == "sleep" && std::sscanf(line.c_str(), "%*s %lf", &a) == 1) {
        g_testDue = CACurrentMediaTime() + a / 1000.0;
    } else if (cmd == "focus" && std::sscanf(line.c_str(), "%*s %lf", &a) == 1) {
        g_fakeFocus = a != 0.0;
        updateFocus();
    } else if (cmd == "size" && std::sscanf(line.c_str(), "%*s %lf %lf", &a, &b) == 2) {
        [g_window setContentSize:NSMakeSize(a, b)];
        [g_view syncScale];
    } else if (cmd == "pos" && std::sscanf(line.c_str(), "%*s %lf %lf", &a, &b) == 2) {
        [g_window setFrameOrigin:NSMakePoint(a, b)];
    } else if (cmd == "panel" && line.size() > 6) {
        g_testPanelPath = line.substr(6);
    } else if (cmd == "fullscreen") {
        [g_window toggleFullScreen:nil];
    } else if (cmd == "quit") {
        [NSApp terminate:nil];
    } else if (cmd == "info") {
        mac::log("MACSTAT focused=%d captured=%d want=%d play=%d touching=%d size=%dx%d scale=%.1f hz=%.0f queue=%zu", g_focused ? 1 : 0, g_captured ? 1 : 0,
                 g_wantCapture ? 1 : 0, g_playState ? 1 : 0, g_touching ? 1 : 0, int(ANativeWindow_getWidth(nullptr)), int(ANativeWindow_getHeight(nullptr)),
                 double(backingScale()), dvhMacRefreshHz(), g_queue.size());
        long long af = 0; int ap = 0;
        dvhMacAudioStat(&af, &ap);
        mac::log("MACAUDIO frames=%lld peak=%d", af, ap);
        // Fenster: sichtbar, vorn, nicht verdeckt; Programm aktiv; Metal-Ebene von ANGLE mit der Größe ihrer Zeichenfläche
        NSString* sub = @"keine";
        for (CALayer* l in g_view.layer.sublayers) {
            if ([l isKindOfClass:[CAMetalLayer class]]) {
                const CGSize d = ((CAMetalLayer*)l).drawableSize;
                sub = [NSString stringWithFormat:@"%@ %.0fx%.0f scale=%.1f", NSStringFromClass([l class]), d.width, d.height, l.contentsScale];
            } else sub = NSStringFromClass([l class]);
        }
        mac::log("MACWIN nr=%ld visible=%d key=%d appActive=%d occlVisible=%d fullscreen=%d frame=%.0f,%.0f %.0fx%.0f screenScale=%.1f layer=[%s]",
                 long(g_window.windowNumber), g_window.visible ? 1 : 0, g_window.keyWindow ? 1 : 0, NSApp.active ? 1 : 0,
                 (g_window.occlusionState & NSWindowOcclusionStateVisible) ? 1 : 0, (g_window.styleMask & NSWindowStyleMaskFullScreen) ? 1 : 0,
                 g_window.frame.origin.x, g_window.frame.origin.y, g_window.frame.size.width, g_window.frame.size.height,
                 double(g_window.screen ? g_window.screen.backingScaleFactor : 0.0), sub.UTF8String);
    } else mac::log("mac.cmd: unbekannt: %s", line.c_str());
}
void testPoll() {
    const double t = CACurrentMediaTime();
    if (g_testLines.empty() && t >= g_testNextPoll) {
        g_testNextPoll = t + 0.05;
        const std::string path = g_dataDir + "/mac.cmd";
        if (FILE* f = std::fopen(path.c_str(), "r")) {
            char line[256];
            while (std::fgets(line, sizeof line, f)) {
                std::string s = line;
                while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
                if (!s.empty()) g_testLines.push_back(s);
            }
            std::fclose(f);
            std::remove(path.c_str());
        }
    }
    while (!g_testLines.empty() && CACurrentMediaTime() >= g_testDue) {
        const std::string s = g_testLines.front();
        g_testLines.pop_front();
        testRun(s);
    }
}
#else
inline void testPoll() {}
#endif

// Ereignisse von macOS abholen und verteilen; wartet bis zu "wait" Sekunden auf das erste
void pumpEvents(double wait) {
    NSDate* until = wait > 0.0 ? [NSDate dateWithTimeIntervalSinceNow:wait] : nil;
    for (;;) {
        NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:until inMode:NSDefaultRunLoopMode dequeue:YES];
        if (!e) break;
        until = nil;  // danach nur noch, was schon da ist
        if (!handleCaptured(e)) [NSApp sendEvent:e];
    }
}

}  // namespace

// ---------------------------------------------------------------- Android-Gegenstücke (siehe mac/compat)
int ALooper_pollOnce(int timeoutMillis, int*, int* outEvents, void** outData) {
    if (outEvents) *outEvents = 0;
    if (outData) *outData = nullptr;
    if (g_pool) objc_autoreleasePoolPop(g_pool);  // was seit dem letzten Aufruf (ein Bild) angefallen ist
    g_pool = objc_autoreleasePoolPush();
    double waited = 0.0;
    for (;;) {
        if (g_exit) { g_app.destroyRequested = 1; return 0; }
        if (g_queue.empty()) {
            pumpEvents(0.0);
            testPoll();
            const double t = CACurrentMediaTime();
            {   // Fenster vorn? Zusätzlich zu den Meldungen von macOS regelmäßig nachsehen (falls eine ausbleibt)
                static double lastFocus = 0.0;
                if (t - lastFocus >= 0.25) { lastFocus = t; updateFocus(); }
            }
            if (g_focused) {  // Controller höchstens alle 4 ms lesen
                static double lastPad = 0.0;
                if (t - lastPad >= 0.004) { lastPad = t; pollPad(); }
            }
        }
        if (!g_queue.empty()) {
            g_current = g_queue.front();
            g_queue.pop_front();
            if (outData) *outData = g_current.cmd ? &g_cmdSource : &g_inputSource;
            return g_current.cmd ? 1 : 2;
        }
        if (timeoutMillis == 0) return -3;  // ALOOPER_POLL_TIMEOUT
        if (timeoutMillis > 0 && waited * 1000.0 >= double(timeoutMillis)) return -3;
        // nichts zu tun (Fenster nicht vorn): auf das nächste Ereignis warten, in kurzen Abschnitten
        const double slice = timeoutMillis > 0 ? std::min(0.1, double(timeoutMillis) / 1000.0 - waited) : 0.1;
        const double t0 = CACurrentMediaTime();
        pumpEvents(std::max(0.001, slice));
        waited += CACurrentMediaTime() - t0;
        if (!g_queue.empty() || g_exit) continue;
        objc_autoreleasePoolPop(g_pool);
        g_pool = objc_autoreleasePoolPush();
    }
}

void ANativeActivity_finish(ANativeActivity*) { g_exit = true; applyCapture(); }

int32_t ANativeWindow_getWidth(ANativeWindow*) { return g_view ? int32_t(std::lround(g_view.bounds.size.width * backingScale())) : 0; }
int32_t ANativeWindow_getHeight(ANativeWindow*) { return g_view ? int32_t(std::lround(g_view.bounds.size.height * backingScale())) : 0; }

// Eingabe-Ereignis (AInputEvent zeigt auf ein Ev)
static const Ev* ev(const AInputEvent* e) { return reinterpret_cast<const Ev*>(e); }
int32_t AInputEvent_getType(const AInputEvent* e) { return ev(e)->type; }
int32_t AInputEvent_getSource(const AInputEvent* e) { return ev(e)->source; }
int32_t AKeyEvent_getAction(const AInputEvent* e) { return ev(e)->action; }
int32_t AKeyEvent_getKeyCode(const AInputEvent* e) { return ev(e)->code; }
int32_t AKeyEvent_getMetaState(const AInputEvent* e) { return ev(e)->meta; }
int32_t AKeyEvent_getRepeatCount(const AInputEvent* e) { return ev(e)->repeat; }
int32_t AMotionEvent_getAction(const AInputEvent* e) { return ev(e)->action; }
size_t AMotionEvent_getPointerCount(const AInputEvent*) { return 1; }
int32_t AMotionEvent_getPointerId(const AInputEvent*, size_t) { return 0; }
float AMotionEvent_getX(const AInputEvent* e, size_t) { return ev(e)->x; }
float AMotionEvent_getY(const AInputEvent* e, size_t) { return ev(e)->y; }
float AMotionEvent_getAxisValue(const AInputEvent* e, int32_t axis, size_t) { return (axis >= 0 && axis < 24) ? ev(e)->axis[axis] : 0.f; }

// ---------------------------------------------------------------- Gegenstücke für die Stellen im Spiel mit DVH_MAC
// EGL-Anzeige (initGL): Metal über ANGLE; klappt das nicht, die Standard-Anzeige von ANGLE (OpenGL des Systems)
EGLDisplay dvhMacEglDisplay() {
    typedef EGLDisplay (*PfnGetPlatformDisplay)(EGLenum, void*, const EGLint*);
    PfnGetPlatformDisplay getPlatformDisplay = reinterpret_cast<PfnGetPlatformDisplay>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    if (getPlatformDisplay) {
        const EGLint metal[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_METAL_ANGLE, EGL_NONE};
        EGLDisplay d = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, reinterpret_cast<void*>(EGL_DEFAULT_DISPLAY), metal);
        if (d != EGL_NO_DISPLAY && eglInitialize(d, nullptr, nullptr)) {
            const char* v = eglQueryString(d, EGL_VERSION);
            mac::log("ANGLE: Metal (EGL %s)", v ? v : "?");
            return d;
        }
        mac::log("ANGLE: Metal nicht verfügbar (EGL-Fehler 0x%x), versuche die Standard-Anzeige", unsigned(eglGetError()));
    } else mac::log("ANGLE: eglGetPlatformDisplayEXT fehlt");
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d != EGL_NO_DISPLAY && eglInitialize(d, nullptr, nullptr)) { mac::log("ANGLE: Standard-Anzeige"); return d; }
    mac::log("ANGLE: keine Anzeige (EGL-Fehler 0x%x)", unsigned(eglGetError()));
    return EGL_NO_DISPLAY;
}

// Bildwiederholrate des Bildschirms, auf dem das Fenster liegt (60, 120 ...)
double dvhMacRefreshHz() {
    NSScreen* s = g_window.screen ? g_window.screen : NSScreen.mainScreen;
    if (s) {
        if (@available(macOS 12.0, *)) { const NSInteger hz = s.maximumFramesPerSecond; if (hz >= 24 && hz <= 480) return double(hz); }
    }
    return 60.0;
}

// Welt als Datei sichern (Export) bzw. öffnen (Import) mit den Dialogen von macOS. Das Ergebnis steht danach wie unter Android
// in <path>.status: ok, cancel oder error.
bool dvhMacWorldFile(bool exportIt, const char* path, const char* name) {
    @autoreleasepool {
        NSString* p = [NSString stringWithUTF8String:(path ? path : "")];
        NSString* result = @"cancel";
        NSFileManager* fm = NSFileManager.defaultManager;
        NSError* err = nil;
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"  // (allowedFileTypes: geht auf allen unterstützten Systemen)
        if (!g_testPanelPath.empty()) {  // (Tests, nur Entwickler-Builds: ohne Dialog)
            NSString* other = [NSString stringWithUTF8String:g_testPanelPath.c_str()];
            g_testPanelPath.clear();
            if (exportIt) { [fm removeItemAtPath:other error:nil]; result = [fm copyItemAtPath:p toPath:other error:&err] ? @"ok" : @"error"; }
            else { [fm removeItemAtPath:p error:nil]; result = [fm copyItemAtPath:other toPath:p error:&err] ? @"ok" : @"error"; }
        } else if (exportIt) {
            NSSavePanel* sp = [NSSavePanel savePanel];
            sp.nameFieldStringValue = [NSString stringWithUTF8String:(name && *name ? name : "welt.dvw")];
            sp.allowedFileTypes = @[@"dvw"];
            sp.canCreateDirectories = YES;
            if ([sp runModal] == NSModalResponseOK && sp.URL) {
                [fm removeItemAtURL:sp.URL error:nil];
                result = [fm copyItemAtPath:p toPath:sp.URL.path error:&err] ? @"ok" : @"error";
            }
        } else {
            NSOpenPanel* op = [NSOpenPanel openPanel];
            op.allowedFileTypes = @[@"dvw"];
            op.allowsMultipleSelection = NO;
            op.canChooseDirectories = NO;
            if ([op runModal] == NSModalResponseOK && op.URL) {
                [fm removeItemAtPath:p error:nil];
                result = [fm copyItemAtPath:op.URL.path toPath:p error:&err] ? @"ok" : @"error";
            }
        }
#pragma clang diagnostic pop
        if (err) mac::log("Weltdatei: %s", err.localizedDescription.UTF8String);
        if (!g_testMode) {  // nach dem Dialog wieder das Spiel (Tests: das Fenster bleibt, wie es ist)
            [g_window makeKeyAndOrderFront:nil];
            [g_window makeFirstResponder:g_view];
        }
        return [result writeToFile:[p stringByAppendingString:@".status"] atomically:YES encoding:NSUTF8StringEncoding error:nil];
    }
}

// Beim Schreiben (Bildschirmtastatur offen): die Taste des laufenden Ereignisses nach der Tastaturbelegung
int dvhMacTextKey(int code) { return (g_current.type == AINPUT_EVENT_TYPE_KEY && g_current.textCode) ? g_current.textCode : code; }

// Maus fangen: das Spiel meldet einmal je Bild, ob gerade gespielt wird (kein Inventar, kein Menü, nicht tot)
void dvhMacPlayState(bool inPlay) {
    if (inPlay == g_playState) return;
    g_playState = inPlay;
    const bool was = g_captured;
    applyCapture();
    if (g_captured && !was && g_mouseNote == 0) g_mouseNote = 1;
}
bool dvhMacMouseCaptured() { return g_captured; }
// Bewegung der gefangenen Maus seit dem letzten Aufruf (in Punkten); false, wenn die Maus frei ist
bool dvhMacMouseLook(float* dx, float* dy) {
    *dx = float(g_lookDx); *dy = float(g_lookDy);
    g_lookDx = g_lookDy = 0.0;
    return g_captured;
}
// 1 = die Maus wurde gerade gefangen, 2 = gerade freigegeben (für einen kurzen Hinweis im Spiel), sonst 0
int dvhMacTakeMouseNote() { const int n = g_mouseNote; g_mouseNote = 0; return n; }

// ---------------------------------------------------------------- Einstieg
int main(int argc, char** argv) {
    @autoreleasepool {
        std::string dataArg, assetArg;
        int winW = 0, winH = 0;
        bool hasPos = false;
        double posX = 0.0, posY = 0.0;
        for (int i = 1; i < argc; ++i) {
            const std::string a = argv[i];
            if (a == "--data" && i + 1 < argc) dataArg = argv[++i];           // anderer Datenordner (Tests)
            else if (a == "--assets" && i + 1 < argc) assetArg = argv[++i];  // Spieldateien außerhalb des Programmpakets
            else if (a == "--size" && i + 1 < argc) { if (std::sscanf(argv[++i], "%dx%d", &winW, &winH) != 2) winW = winH = 0; }
            else if (a == "--free-mouse") g_wantCapture = false;
            else if (a == "--pos" && i + 1 < argc) hasPos = std::sscanf(argv[++i], "%lf,%lf", &posX, &posY) == 2;  // linke untere Ecke
#ifdef DVH_DEV
            else if (a == "--headless") { g_testMode = true; g_headless = true; }  // Testhilfen, siehe oben
            else if (a == "--focus") g_testMode = true;
#endif
        }
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:(g_headless ? NSApplicationActivationPolicyAccessory : NSApplicationActivationPolicyRegular)];
        g_delegate = [[DvhDelegate alloc] init];
        NSApp.delegate = g_delegate;
        buildMenu();

        // Ordner: Spielstände, Einstellungen und Protokoll in ~/Library/Application Support/Delvehollow; die Spieldateien liegen
        // im Programmpaket unter Contents/Resources/assets
        NSFileManager* fm = NSFileManager.defaultManager;
        if (dataArg.empty()) {
            NSArray<NSString*>* dirs = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES);
            NSString* base = dirs.count ? dirs[0] : [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Application Support"];
#ifdef DVH_DEV
            dataArg = [base stringByAppendingPathComponent:@"Delvehollow-Dev"].UTF8String;  // Entwickler-Build: eigene Spielstände
#else
            dataArg = [base stringByAppendingPathComponent:@"Delvehollow"].UTF8String;
#endif
        }
        [fm createDirectoryAtPath:[NSString stringWithUTF8String:dataArg.c_str()] withIntermediateDirectories:YES attributes:nil error:nil];
        if (assetArg.empty()) assetArg = [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"assets"].UTF8String;
        g_dataDir = dataArg; g_assetDir = assetArg;
        mac::setPaths(g_dataDir, g_assetDir);
        NSString* ver = [NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        mac::log("Delvehollow (Mac) %s startet. Daten: %s  Spieldateien: %s", ver ? ver.UTF8String : "?", g_dataDir.c_str(), g_assetDir.c_str());

        createWindow(winW, winH, hasPos, posX, posY);
        [NSApp finishLaunching];
        if (!g_testMode) {  // (Tests: kein anderes Programm verdrängen)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"  // (geht mit jedem SDK; ab macOS 14 gibt es dafür -activate)
            [NSApp activateIgnoringOtherApps:YES];
#pragma clang diagnostic pop
        }

        g_activity.internalDataPath = g_dataDir.c_str();
        g_activity.externalDataPath = g_dataDir.c_str();
        g_activity.assetManager = reinterpret_cast<AAssetManager*>(&g_activity);  // nur nicht nullptr; Dateien kommen aus dem Paket
        g_app.activity = &g_activity;
        g_app.window = reinterpret_cast<ANativeWindow*>((__bridge void*)g_view.layer);  // ANGLE erwartet eine CALayer
        pushCmd(APP_CMD_START);
        pushCmd(APP_CMD_INIT_WINDOW);
        updateFocus();
        android_main(&g_app);  // das Spiel; kehrt zurück, wenn es beendet wird (gespeichert ist dann schon)
        mac::log("Spiel beendet");
        [g_window orderOut:nil];
    }
    return 0;
}
