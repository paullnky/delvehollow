// Xbox (UWP, CoreWindow): Einstieg der App. Hier läuft das unveränderte android_main() des Spiels: diese Datei spielt die Rolle
// von android_native_app_glue. Sie meldet dem Spiel Fenster, Fokus und Pause als APP_CMD_* und übersetzt den Controller
// (Windows.Gaming.Input) in die Tasten- und Achsen-Ereignisse, die das Spiel von Android-Controllern kennt.
// Geschrieben mit den WinRT-ABI-Schnittstellen (ohne C++/CX und ohne erzeugte C++/WinRT-Header).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.applicationmodel.h>
#include <windows.applicationmodel.core.h>
#include <windows.gaming.input.h>
#include <windows.storage.h>
#include <windows.ui.core.h>
#if defined(_MSC_VER)
#include <windows.ui.viewmanagement.h>
#include <windows.foundation.collections.h>
#include <windows.graphics.display.core.h>
#include <gamingdeviceinformation.h>
#endif

#include <EGL/egl.h>
#include <EGL/eglext.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <deque>
#include <string>

#include "UwpPlatform.h"
#include "android_native_app_glue.h"

using namespace ABI::Windows::ApplicationModel;
using namespace ABI::Windows::ApplicationModel::Core;
using namespace ABI::Windows::UI::Core;
namespace GI = ABI::Windows::Gaming::Input;

// ANGLE (eglext_angle.h): Plattform-Anzeige mit Direct3D 11
#ifndef EGL_PLATFORM_ANGLE_ANGLE
#define EGL_PLATFORM_ANGLE_ANGLE 0x3202
#define EGL_PLATFORM_ANGLE_TYPE_ANGLE 0x3203
#define EGL_PLATFORM_ANGLE_DEVICE_TYPE_ANGLE 0x3209
#define EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE 0x3208
#define EGL_PLATFORM_ANGLE_DEVICE_TYPE_D3D_WARP_ANGLE 0x320B
#define EGL_PLATFORM_ANGLE_ENABLE_AUTOMATIC_TRIM_ANGLE 0x320F
#endif

namespace {

// ---------------------------------------------------------------- kleine Helfer
struct HStr {  // HSTRING aus einem festen Text
    HSTRING h = nullptr;
    explicit HStr(const wchar_t* s) { WindowsCreateString(s, UINT32(wcslen(s)), &h); }
    ~HStr() { if (h) WindowsDeleteString(h); }
};
template <class T> void release(T*& p) { if (p) { p->Release(); p = nullptr; } }
template <class T> HRESULT factory(const wchar_t* cls, T** out) {
    HStr name(cls);
    return RoGetActivationFactory(name.h, __uuidof(T), reinterpret_cast<void**>(out));
}
std::string narrow(HSTRING h) {
    UINT32 n = 0;
    const wchar_t* w = WindowsGetStringRawBuffer(h, &n);
    if (!w || !n) return {};
    const int len = WideCharToMultiByte(CP_UTF8, 0, w, int(n), nullptr, 0, nullptr, nullptr);
    std::string s(size_t(len > 0 ? len : 0), '\0');
    if (len > 0) WideCharToMultiByte(CP_UTF8, 0, w, int(n), &s[0], len, nullptr, nullptr);
    return s;
}
std::string folderPath(ABI::Windows::Storage::IStorageFolder* f) {
    std::string out;
    ABI::Windows::Storage::IStorageItem* item = nullptr;
    if (f && SUCCEEDED(f->QueryInterface(__uuidof(ABI::Windows::Storage::IStorageItem), reinterpret_cast<void**>(&item)))) {
        HSTRING p = nullptr;
        if (SUCCEEDED(item->get_Path(&p))) { out = narrow(p); WindowsDeleteString(p); }
        item->Release();
    }
    return out;
}

// ---------------------------------------------------------------- Ereignisse für das Spiel
struct Ev {
    bool cmd = false;
    int32_t code = 0;        // cmd: APP_CMD_*; Taste: AKEYCODE_*
    int32_t type = 0;        // AINPUT_EVENT_TYPE_KEY / _MOTION
    int32_t source = 0;
    int32_t action = 0;
    float axis[24] = {};     // Achsen (AMOTION_EVENT_AXIS_*)
};
std::deque<Ev> g_queue;
Ev g_current;               // das gerade ausgelieferte Ereignis (AInputEvent zeigt darauf)
android_app g_app;
ANativeActivity g_activity;
std::string g_localState, g_install;
ICoreWindow* g_window = nullptr;
std::atomic<bool> g_exit{false};
std::atomic<ISuspendingDeferral*> g_deferral{nullptr};  // Aussetzen: erst freigeben, wenn das Spiel gespeichert hat
// ab 2.18 Anzeige: Bildwiederholrate des Fernsehers und die Größe der Zeichenfläche. Ohne Vorgabe macht ANGLE die Fläche so groß
// wie das Fenster, und das ist für UWP-Apps auf der Xbox immer 1920 x 1080. Die Konsole skaliert die Fläche auf den Fernseher.
double g_refreshHz = 60.0;
int g_rtW = 0, g_rtH = 0;           // 0: wie das Fenster
IInspectable* g_eglWindow = nullptr;  // Eigenschaften für ANGLE (Fenster + Größe) oder nullptr

#if defined(_MSC_VER)
void queryDisplay() {
    namespace DC = ABI::Windows::Graphics::Display::Core;
    DC::IHdmiDisplayInformationStatics* st = nullptr;
    if (FAILED(factory(L"Windows.Graphics.Display.Core.HdmiDisplayInformation", &st)) || !st) { uwp::log("Anzeige: keine HDMI-Angaben (PC?)"); return; }
    DC::IHdmiDisplayInformation* info = nullptr;
    if (SUCCEEDED(st->GetForCurrentView(&info)) && info) {
        DC::IHdmiDisplayMode* mode = nullptr;
        if (SUCCEEDED(info->GetCurrentDisplayMode(&mode)) && mode) {
            DOUBLE hz = 0.0;
            UINT32 w = 0, h = 0;
            mode->get_RefreshRate(&hz);
            mode->get_ResolutionWidthInRawPixels(&w);
            mode->get_ResolutionHeightInRawPixels(&h);
            if (hz >= 23.0 && hz <= 240.0) g_refreshHz = hz;
            uwp::log("Fernseher: %ux%u, %.2f Hz", unsigned(w), unsigned(h), double(hz));
            mode->Release();
        }
        info->Release();
    }
    st->Release();
}
// Größe der Zeichenfläche je Konsole, wie für UWP auf der Xbox empfohlen: Series X (und One X) 3840 x 2160, Series S 2560 x 1440,
// Xbox One und One S 1920 x 1080 (= Fenster). Auf einem 1080p-Fernseher verkleinert die Konsole das Bild (glattere Kanten).
void chooseRenderSize() {
    GAMING_DEVICE_MODEL_INFORMATION info = {};
    if (FAILED(GetGamingDeviceModelInformation(&info)) || info.vendorId != GAMING_DEVICE_VENDOR_ID_MICROSOFT) { uwp::log("Gerät: keine Xbox"); return; }
    const uint32_t id = static_cast<uint32_t>(info.deviceId);
    if (id == static_cast<uint32_t>(GAMING_DEVICE_DEVICE_ID_XBOX_ONE) || id == static_cast<uint32_t>(GAMING_DEVICE_DEVICE_ID_XBOX_ONE_S)) {
        uwp::log("Gerät: Xbox One / One S (0x%08x), 1920x1080", unsigned(id));
        return;
    }
    if (id == 0x1D27FABBu) { g_rtW = 2560; g_rtH = 1440; }  // Series S
    else { g_rtW = 3840; g_rtH = 2160; }                    // Series X, One X, Entwicklerkonsolen und neuere Geräte
    uwp::log("Gerät: Xbox 0x%08x, Zeichenfläche %dx%d", unsigned(id), g_rtW, g_rtH);
}
// Eigenschaften für eglCreateWindowSurface: das CoreWindow und die gewünschte Größe (ANGLE: EGLRenderSurfaceSizeProperty)
IInspectable* makeEglWindow() {
    using namespace ABI::Windows::Foundation;
    using namespace ABI::Windows::Foundation::Collections;
    if (g_rtW <= 0 || g_rtH <= 0 || !g_window) return nullptr;
    HStr cls(L"Windows.Foundation.Collections.PropertySet");
    IInspectable* set = nullptr;
    if (FAILED(RoActivateInstance(cls.h, &set)) || !set) return nullptr;
    typedef IMap<HSTRING, IInspectable*> PropMap;  // (eigener Name: das Komma im Typ würde sonst Makros wie SUCCEEDED trennen)
    PropMap* map = nullptr;
    IPropertyValueStatics* pv = nullptr;
    IInspectable* sizeVal = nullptr;
    bool ok = SUCCEEDED(set->QueryInterface(__uuidof(PropMap), reinterpret_cast<void**>(&map))) && map &&
              SUCCEEDED(factory(L"Windows.Foundation.PropertyValue", &pv)) && pv;
    if (ok) { Size sz; sz.Width = float(g_rtW); sz.Height = float(g_rtH); ok = SUCCEEDED(pv->CreateSize(sz, &sizeVal)) && sizeVal; }
    boolean replaced = 0;
    if (ok) { HStr k(L"EGLNativeWindowTypeProperty"); ok = SUCCEEDED(map->Insert(k.h, static_cast<IInspectable*>(g_window), &replaced)); }
    if (ok) { HStr k(L"EGLRenderSurfaceSizeProperty"); ok = SUCCEEDED(map->Insert(k.h, sizeVal, &replaced)); }
    release(sizeVal); release(pv); release(map);
    if (!ok) { uwp::log("Zeichenfläche: Vorgabe nicht möglich"); release(set); return nullptr; }
    return set;
}
#endif
std::atomic<bool> g_suspendPending{false}, g_resumePending{false};
bool g_focused = false, g_paused = false;

void pushCmd(int32_t cmd) { Ev e; e.cmd = true; e.code = cmd; g_queue.push_back(e); }

// ---------------------------------------------------------------- Controller
struct PadState { uint32_t buttons = 0; float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; bool valid = false; };
PadState g_pad;
GI::IGamepadStatics* g_padStatics = nullptr;

bool readPad(PadState& s) {
    s = PadState();
    if (!g_padStatics && FAILED(factory(L"Windows.Gaming.Input.Gamepad", &g_padStatics))) return false;
    ABI::Windows::Foundation::Collections::IVectorView<GI::Gamepad*>* list = nullptr;
    if (FAILED(g_padStatics->get_Gamepads(&list)) || !list) return false;
    unsigned n = 0;
    list->get_Size(&n);
    GI::IGamepad* pad = nullptr;
    if (n > 0) list->GetAt(0, &pad);  // der erste verbundene Controller steuert
    list->Release();
    if (!pad) return false;
    GI::GamepadReading r{};
    const HRESULT hr = pad->GetCurrentReading(&r);
    pad->Release();
    if (FAILED(hr)) return false;
    s.buttons = uint32_t(r.Buttons);
    s.lx = float(r.LeftThumbstickX); s.ly = float(r.LeftThumbstickY);
    s.rx = float(r.RightThumbstickX); s.ry = float(r.RightThumbstickY);
    s.lt = float(r.LeftTrigger); s.rt = float(r.RightTrigger);
    s.valid = true;
    return true;
}

void pollPad() {
    static const struct { uint32_t bit; int32_t key; } MAP[] = {
        {GI::GamepadButtons_A, AKEYCODE_BUTTON_A}, {GI::GamepadButtons_B, AKEYCODE_BUTTON_B},
        {GI::GamepadButtons_X, AKEYCODE_BUTTON_X}, {GI::GamepadButtons_Y, AKEYCODE_BUTTON_Y},
        {GI::GamepadButtons_LeftShoulder, AKEYCODE_BUTTON_L1}, {GI::GamepadButtons_RightShoulder, AKEYCODE_BUTTON_R1},
        {GI::GamepadButtons_Menu, AKEYCODE_BUTTON_START}, {GI::GamepadButtons_View, AKEYCODE_BUTTON_SELECT},
        {GI::GamepadButtons_DPadUp, AKEYCODE_DPAD_UP}, {GI::GamepadButtons_DPadDown, AKEYCODE_DPAD_DOWN},
        {GI::GamepadButtons_DPadLeft, AKEYCODE_DPAD_LEFT}, {GI::GamepadButtons_DPadRight, AKEYCODE_DPAD_RIGHT},
        {GI::GamepadButtons_LeftThumbstick, AKEYCODE_BUTTON_THUMBL}, {GI::GamepadButtons_RightThumbstick, AKEYCODE_BUTTON_THUMBR},
    };
    PadState s;
    readPad(s);  // ohne Controller: alles losgelassen
    for (const auto& m : MAP) {
        const bool was = (g_pad.buttons & m.bit) != 0, now = (s.buttons & m.bit) != 0;
        if (was == now) continue;
        Ev e; e.type = AINPUT_EVENT_TYPE_KEY; e.source = AINPUT_SOURCE_GAMEPAD; e.code = m.key;
        e.action = now ? AKEY_EVENT_ACTION_DOWN : AKEY_EVENT_ACTION_UP;
        g_queue.push_back(e);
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

// ---------------------------------------------------------------- Fensterzustand
void pollWindow() {
    if (!g_window) return;
    boolean visible = 1;
    g_window->get_Visible(&visible);
    bool active = visible != 0;
    ICoreWindow5* w5 = nullptr;
    if (SUCCEEDED(g_window->QueryInterface(__uuidof(ICoreWindow5), reinterpret_cast<void**>(&w5)))) {
        CoreWindowActivationMode m = CoreWindowActivationMode_ActivatedInForeground;
        if (SUCCEEDED(w5->get_ActivationMode(&m))) active = active && m == CoreWindowActivationMode_ActivatedInForeground;
        w5->Release();
    }
    if (g_suspendPending.exchange(false)) { active = false; if (!g_paused) { if (g_focused) pushCmd(APP_CMD_LOST_FOCUS); g_focused = false; pushCmd(APP_CMD_PAUSE); g_paused = true; } }
    if (g_resumePending.exchange(false)) { g_paused = false; pushCmd(APP_CMD_RESUME); }
    {   // ab 2.17.3: Zustand des Fensters ins Protokoll, wenn er sich ändert
        static int lastState = -1;
        ABI::Windows::Foundation::Rect b{};
        g_window->get_Bounds(&b);
        const int st = (visible ? 1 : 0) | (active ? 2 : 0) | (int(b.Width) << 2) ^ (int(b.Height) << 14);
        if (st != lastState) {
            lastState = st;
            uwp::log("Fenster: sichtbar %d, im Vordergrund %d, %.0fx%.0f DIP", int(visible != 0), int(active), double(b.Width), double(b.Height));
        }
    }
    if (active != g_focused && !g_paused) {
        g_focused = active;
        pushCmd(active ? APP_CMD_GAINED_FOCUS : APP_CMD_LOST_FOCUS);
        if (!active) g_pad = PadState();  // beim Zurückkommen gilt alles als losgelassen
    }
}

void pumpWindow() {
    if (!g_window) return;
    ICoreDispatcher* d = nullptr;
    if (SUCCEEDED(g_window->get_Dispatcher(&d)) && d) {
        d->ProcessEvents(CoreProcessEventsOption_ProcessAllIfPresent);
        d->Release();
    }
}

// ---------------------------------------------------------------- Auslieferung an das Spiel
void processCmd(android_app* app, android_poll_source*) {
    uwp::log("Befehl %d", int(g_current.code));
    if (app->onAppCmd) app->onAppCmd(app, g_current.code);
    if (g_current.code == APP_CMD_PAUSE) {  // gespeichert: Aussetzen erlauben
        if (ISuspendingDeferral* d = g_deferral.exchange(nullptr)) { d->Complete(); d->Release(); }
    }
}
void processInput(android_app* app, android_poll_source*) {
    if (app->onInputEvent) app->onInputEvent(app, reinterpret_cast<AInputEvent*>(&g_current));
}
android_poll_source g_cmdSource{1, &g_app, processCmd};
android_poll_source g_inputSource{2, &g_app, processInput};

// ---------------------------------------------------------------- WinRT-Objekte (von Hand, ohne WRL)
template <class I> struct ComBase : public I {
    std::atomic<ULONG> refs{1};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** out) override {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IInspectable) || riid == __uuidof(I)) { *out = static_cast<I*>(this); this->AddRef(); return S_OK; }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG r = --refs; if (!r) delete this; return r; }
    virtual ~ComBase() = default;
};
template <class I> struct InspBase : public ComBase<I> {
    HRESULT STDMETHODCALLTYPE GetIids(ULONG* n, IID** ids) override { *n = 0; *ids = nullptr; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetRuntimeClassName(HSTRING* name) override { *name = nullptr; return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetTrustLevel(TrustLevel* t) override { *t = BaseTrust; return S_OK; }
};

using SuspendHandler = ABI::Windows::Foundation::IEventHandler<SuspendingEventArgs*>;
using ResumeHandler = ABI::Windows::Foundation::IEventHandler<IInspectable*>;
struct OnSuspend : public ComBase<SuspendHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(IInspectable*, ISuspendingEventArgs* args) override {
        ISuspendingOperation* op = nullptr;
        if (args && SUCCEEDED(args->get_SuspendingOperation(&op)) && op) {
            ISuspendingDeferral* d = nullptr;
            op->GetDeferral(&d);
            if (ISuspendingDeferral* old = g_deferral.exchange(d)) { old->Complete(); old->Release(); }
            op->Release();
        }
        g_suspendPending = true;  // ALooper_pollOnce liefert LOST_FOCUS und PAUSE; nach PAUSE (Speichern) wird freigegeben
        return S_OK;
    }
};
struct OnResume : public ComBase<ResumeHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(IInspectable*, IInspectable*) override { g_resumePending = true; return S_OK; }
};

#if defined(_MSC_VER)
// ab 2.17.4: Die B-Taste löst auf der Xbox außer dem Tasten-Ereignis auch "Zurück" des Systems aus. Bleibt das unbeantwortet,
// schickt die Xbox die App in den Hintergrund (zurück zum Xbox-Startbildschirm). Das Spiel behandelt B selbst (Inventar zu,
// Menü zurück), deshalb wird "Zurück" hier immer als erledigt gemeldet.
using BackHandler = ABI::Windows::Foundation::IEventHandler<BackRequestedEventArgs*>;
struct OnBack : public ComBase<BackHandler> {
    HRESULT STDMETHODCALLTYPE Invoke(IInspectable*, IBackRequestedEventArgs* args) override {
        if (args) args->put_Handled(TRUE);
        return S_OK;
    }
};
void catchBackButton() {
    ISystemNavigationManagerStatics* st = nullptr;
    if (FAILED(factory(L"Windows.UI.Core.SystemNavigationManager", &st)) || !st) { uwp::log("Zurück: SystemNavigationManager fehlt"); return; }
    ISystemNavigationManager* nav = nullptr;
    if (SUCCEEDED(st->GetForCurrentView(&nav)) && nav) {
        EventRegistrationToken t{};
        OnBack* h = new OnBack();
        const HRESULT hr = nav->add_BackRequested(h, &t);
        h->Release();
        nav->Release();
        uwp::log("Zurück-Taste wird vom Spiel behandelt (0x%08lx)", (unsigned long)hr);
    }
    st->Release();
}
#endif

struct View : public InspBase<IFrameworkView> {
    HRESULT STDMETHODCALLTYPE Initialize(ICoreApplicationView*) override {
        ICoreApplication* core = nullptr;
        if (SUCCEEDED(factory(L"Windows.ApplicationModel.Core.CoreApplication", &core))) {
            EventRegistrationToken t1{}, t2{};
            OnSuspend* s = new OnSuspend();
            OnResume* r = new OnResume();
            core->add_Suspending(s, &t1);
            core->add_Resuming(r, &t2);
            s->Release(); r->Release();
            core->Release();
        }
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetWindow(ICoreWindow* window) override {
        release(g_window);
        g_window = window;
        if (g_window) g_window->AddRef();
#if defined(_MSC_VER)
        // ganzer Fernseher statt des "sicheren" Bereichs mit Rand (die Xbox lässt Apps sonst etwa 5 % Abstand zum Rand)
        ABI::Windows::UI::ViewManagement::IApplicationViewStatics2* avs = nullptr;
        if (SUCCEEDED(factory(L"Windows.UI.ViewManagement.ApplicationView", &avs))) {
            ABI::Windows::UI::ViewManagement::IApplicationView* av = nullptr;
            if (SUCCEEDED(avs->GetForCurrentView(&av)) && av) {
                ABI::Windows::UI::ViewManagement::IApplicationView2* av2 = nullptr;
                boolean ok = 0;
                if (SUCCEEDED(av->QueryInterface(__uuidof(ABI::Windows::UI::ViewManagement::IApplicationView2), reinterpret_cast<void**>(&av2)))) {
                    av2->SetDesiredBoundsMode(ABI::Windows::UI::ViewManagement::ApplicationViewBoundsMode_UseCoreWindow, &ok);
                    av2->Release();
                }
                av->Release();
            }
            avs->Release();
        }
#endif
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Load(HSTRING) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE Run() override {
        if (g_window) { const HRESULT hr = g_window->Activate(); uwp::log("Fenster aktiviert (0x%08lx)", (unsigned long)hr); }
#if defined(_MSC_VER)
        catchBackButton();  // ab 2.17.4: B schließt das Spiel nicht mehr
#endif
        // Ordner: LocalState (Spielstände, Protokoll) und das installierte Paket (Spieldateien)
        ABI::Windows::Storage::IApplicationDataStatics* ads = nullptr;
        if (SUCCEEDED(factory(L"Windows.Storage.ApplicationData", &ads))) {
            ABI::Windows::Storage::IApplicationData* ad = nullptr;
            if (SUCCEEDED(ads->get_Current(&ad)) && ad) {
                ABI::Windows::Storage::IStorageFolder* f = nullptr;
                if (SUCCEEDED(ad->get_LocalFolder(&f)) && f) { g_localState = folderPath(f); f->Release(); }
                ad->Release();
            }
            ads->Release();
        }
        IPackageStatics* ps = nullptr;
        if (SUCCEEDED(factory(L"Windows.ApplicationModel.Package", &ps))) {
            IPackage* pkg = nullptr;
            if (SUCCEEDED(ps->get_Current(&pkg)) && pkg) {
                ABI::Windows::Storage::IStorageFolder* f = nullptr;
                if (SUCCEEDED(pkg->get_InstalledLocation(&f)) && f) { g_install = folderPath(f); f->Release(); }
                pkg->Release();
            }
            ps->Release();
        }
        uwp::setPaths(g_localState, g_install);
        uwp::log("Delvehollow (Xbox) startet. Daten: %s  Paket: %s", g_localState.c_str(), g_install.c_str());

        g_activity.internalDataPath = g_localState.c_str();
        g_activity.externalDataPath = g_localState.c_str();
        g_activity.assetManager = reinterpret_cast<AAssetManager*>(&g_activity);  // nur nicht nullptr; Dateien kommen aus dem Paket
        g_app.activity = &g_activity;
#if defined(_MSC_VER)
        queryDisplay();      // ab 2.18
        chooseRenderSize();
        release(g_eglWindow);
        g_eglWindow = makeEglWindow();
#endif
        // EGL (ANGLE) erwartet das CoreWindow oder (ab 2.18) Eigenschaften mit dem CoreWindow und der Größe der Fläche
        g_app.window = g_eglWindow ? reinterpret_cast<ANativeWindow*>(g_eglWindow)
                                   : reinterpret_cast<ANativeWindow*>(static_cast<IInspectable*>(g_window));
        pushCmd(APP_CMD_START);
        pushCmd(APP_CMD_RESUME);
        pushCmd(APP_CMD_INIT_WINDOW);
        android_main(&g_app);  // das Spiel; kehrt zurück, wenn es beendet wird
        uwp::log("Spiel beendet");
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Uninitialize() override { release(g_window); return S_OK; }
};

struct ViewSource : public InspBase<IFrameworkViewSource> {
    HRESULT STDMETHODCALLTYPE CreateView(IFrameworkView** view) override { *view = new View(); return S_OK; }
};

}  // namespace

// ---------------------------------------------------------------- Android-Gegenstücke (siehe xbox/compat)
int ALooper_pollOnce(int timeoutMillis, int*, int* outEvents, void** outData) {
    if (outEvents) *outEvents = 0;
    if (outData) *outData = nullptr;
    for (;;) {
        if (g_exit.load()) { g_app.destroyRequested = 1; return 0; }
        if (g_queue.empty()) {
            pumpWindow();
            pollWindow();
            // Controller höchstens alle 4 ms lesen: sonst könnte ein rauschender Stick die Schleife des Spiels aufhalten
            static ULONGLONG lastPad = 0;
            const ULONGLONG t = GetTickCount64();
            if (g_focused && t - lastPad >= 4) { lastPad = t; pollPad(); }
        }
        if (!g_queue.empty()) {
            g_current = g_queue.front();
            g_queue.pop_front();
            if (outData) *outData = g_current.cmd ? &g_cmdSource : &g_inputSource;
            return g_current.cmd ? 1 : 2;
        }
        if (timeoutMillis == 0) return -3;  // ALOOPER_POLL_TIMEOUT
        Sleep(timeoutMillis > 0 ? DWORD(std::min(timeoutMillis, 16)) : 16);
        if (timeoutMillis > 0) return -3;
    }
}

void ANativeActivity_finish(ANativeActivity*) { g_exit.store(true); }

int32_t ANativeWindow_getWidth(ANativeWindow*) {
    ABI::Windows::Foundation::Rect r{};
    if (g_window) g_window->get_Bounds(&r);
    return int32_t(r.Width);
}
int32_t ANativeWindow_getHeight(ANativeWindow*) {
    ABI::Windows::Foundation::Rect r{};
    if (g_window) g_window->get_Bounds(&r);
    return int32_t(r.Height);
}

// Eingabe-Ereignis (AInputEvent zeigt auf ein Ev)
static const Ev* ev(const AInputEvent* e) { return reinterpret_cast<const Ev*>(e); }
int32_t AInputEvent_getType(const AInputEvent* e) { return ev(e)->type; }
int32_t AInputEvent_getSource(const AInputEvent* e) { return ev(e)->source; }
int32_t AKeyEvent_getAction(const AInputEvent* e) { return ev(e)->action; }
int32_t AKeyEvent_getKeyCode(const AInputEvent* e) { return ev(e)->code; }
int32_t AMotionEvent_getAction(const AInputEvent* e) { return ev(e)->action; }
size_t AMotionEvent_getPointerCount(const AInputEvent*) { return 1; }
int32_t AMotionEvent_getPointerId(const AInputEvent*, size_t) { return 0; }
float AMotionEvent_getX(const AInputEvent*, size_t) { return 0.f; }
float AMotionEvent_getY(const AInputEvent*, size_t) { return 0.f; }
float AMotionEvent_getAxisValue(const AInputEvent* e, int32_t axis, size_t) { return (axis >= 0 && axis < 24) ? ev(e)->axis[axis] : 0.f; }

// ab 2.18 (renderer.cpp, main.cpp): Takt des Fernsehers und das Fenster ohne Größenvorgabe (falls die Fläche damit nicht geht)
double dvhUwpRefreshHz() { return g_refreshHz; }
ANativeWindow* dvhUwpPlainWindow() { return reinterpret_cast<ANativeWindow*>(static_cast<IInspectable*>(g_window)); }

// EGL-Anzeige für das Spiel (initGL): Direct3D 11 über ANGLE, mit automatischem Freigeben von Grafikspeicher beim Aussetzen.
// Klappt die Hardware nicht, folgt WARP (Software), damit das Spiel wenigstens startet und das Protokoll den Grund zeigt.
EGLDisplay dvhUwpEglDisplay() {
    typedef EGLDisplay(EGLAPIENTRY * PfnGetPlatformDisplay)(EGLenum, void*, const EGLint*);
    PfnGetPlatformDisplay getPlatformDisplay = reinterpret_cast<PfnGetPlatformDisplay>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    if (!getPlatformDisplay) { uwp::log("ANGLE: eglGetPlatformDisplayEXT fehlt"); return eglGetDisplay(EGL_DEFAULT_DISPLAY); }
    const EGLint hw[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE,
                         EGL_PLATFORM_ANGLE_ENABLE_AUTOMATIC_TRIM_ANGLE, EGL_TRUE, EGL_NONE};
    EGLDisplay d = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, hw);
    if (d != EGL_NO_DISPLAY && eglInitialize(d, nullptr, nullptr)) { uwp::log("ANGLE: Direct3D 11"); return d; }
    uwp::log("ANGLE: Direct3D 11 nicht verfügbar (EGL-Fehler 0x%x), versuche WARP", eglGetError());
    const EGLint warp[] = {EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_D3D11_ANGLE,
                           EGL_PLATFORM_ANGLE_DEVICE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_DEVICE_TYPE_D3D_WARP_ANGLE,
                           EGL_PLATFORM_ANGLE_ENABLE_AUTOMATIC_TRIM_ANGLE, EGL_TRUE, EGL_NONE};
    d = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, EGL_DEFAULT_DISPLAY, warp);
    if (d != EGL_NO_DISPLAY && eglInitialize(d, nullptr, nullptr)) { uwp::log("ANGLE: WARP (Software)"); return d; }
    uwp::log("ANGLE: keine Anzeige (EGL-Fehler 0x%x)", eglGetError());
    return EGL_NO_DISPLAY;
}

// ---------------------------------------------------------------- Einstieg
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    if (FAILED(RoInitialize(RO_INIT_MULTITHREADED))) return 1;
    ICoreApplication* core = nullptr;
    if (FAILED(factory(L"Windows.ApplicationModel.Core.CoreApplication", &core))) return 1;
    ViewSource* src = new ViewSource();
    core->Run(src);
    src->Release();
    core->Release();
    RoUninitialize();
    return 0;
}
