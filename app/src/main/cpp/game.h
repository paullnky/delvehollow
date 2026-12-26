#pragma once
// Die Klasse Game: das ganze Spiel. Ihre Teile stehen nach Aufgabe getrennt in world.h, renderer.h, player.h,
// entities.h, inventory.h, ui.h, audio.h, save.h und multiplayer.h (innerhalb der Klasse eingebunden), der Code dazu in
// den .cpp-Dateien mit demselben Namen. Start und Spielschleife: main.cpp. Die Bausteine darunter (Blöcke,
// Weltgenerierung, Mesher, Tiere, Texturen, Netz ...) stehen in core/.
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <aaudio/AAudio.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/stat.h>  // ab 2.09 (Zeit der letzten Speicherung)
#include <unistd.h>
#include <dlfcn.h>
#include <sys/resource.h>  // ab 2.00 Priorität der LOD-Threads
#include <sys/syscall.h>
#include <functional>
#include <atomic>
#include <mutex>
#include <thread>
#include <queue>
#include <random>
#include <string>
#include <set>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <map>
#include <memory>
#if defined(DVH_UWP)
#include <filesystem>  // ab 2.17 Xbox: Weltdateien im Datenordner
#endif
#include "Net.h"  // ab 2.03 Mehrspieler
#include "DayNight.h"
#include "Version.h"
#include "Growth.h"
#include "ItemStore.h"
#include "SawTable.h"
#include "Mesher.h"
#include "ChunkWorker.h"
#include "Mobs.h"
#include "Balloon.h"
#include "Skins.h"  // ab 1.74 Skin-Editor
#include "PlayerModel.h"
#include "Dance.h"  // ab 2.23 Tänze
#include "WorldMap.h"
#include "Lod.h"  // ab 1.99 Detailstufen ferner Landschaft
#include "ShadowMap.h"  // ab 2.13 geworfene Schatten über eine Höhenkarte
#include "RayTrace.h"  // ab 2.19 Option RAYTRACING: Blockgitter der Umgebung für Strahlen
#include "Ripples.h"   // ab 2.21 Wellen auf dem Wasser
#include "Stats.h"
#include "AchievementList.h"  // ab 2.33
#include "Clouds.h"
#include "Handbook.h"
#include <unordered_set>
#include "Sound.h"
#include "Weather.h"  // ab 1.72
#include "Emissive.h"  // ab 1.79
#include "Lang.h"
#include "SaveWriter.h"
#define STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"  // nur die Deklarationen; übersetzt wird die Datei separat (CMakeLists.txt)

#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "delvehollow", __VA_ARGS__)
#ifdef DVH_DEV
#include <cstdarg>
#if !defined(DVH_UWP)
#include <android/window.h>  // (AWINDOW_FLAG_KEEP_SCREEN_ON: die Test-App hält den Bildschirm an)
#endif
#define DVH_UNIFORM_CACHE 1
#include "dev/DevGl.h"  // nur Entwickler-Builds: zählt GL-Aufrufe
#endif
#include "ShaderCache.h"  // ab 2.33 fertig übersetzte Shader aufheben (vor GlUniforms.h: braucht die echten GL-Aufrufe)
#include "GlUniforms.h"  // ab 2.19 Uniform-Speicher (ersetzt glUniform... und glUseProgram durch merkende Fassungen)
#define DVH_HAS_RT 1       // (für den Entwickler-Haken: es gibt die Option RAYTRACING)

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif
#if defined(DVH_UWP)
EGLDisplay dvhUwpEglDisplay();  // ab 2.17 Xbox: Direct3D 11 über ANGLE (xbox/src/UwpApp.cpp)
double dvhUwpRefreshHz();          // ab 2.18 Bildwiederholrate des Fernsehers (60, 120 ...)
ANativeWindow* dvhUwpPlainWindow();  // ab 2.18 das CoreWindow ohne Größenvorgabe (falls 4K nicht geht)
#endif
#if defined(DVH_MAC)
// ab 2.27 Mac (Ordner mac/, siehe mac/compat/README.md): Gegenstücke aus mac/src
EGLDisplay dvhMacEglDisplay();   // Metal über ANGLE (MacApp.mm)
double dvhMacRefreshHz();        // Bildwiederholrate des Bildschirms, auf dem das Fenster liegt
bool dvhMacWorldFile(bool exportIt, const char* path, const char* name);  // Welt sichern unter ... bzw. öffnen ... (Dialoge von macOS)
int dvhMacTextKey(int code);     // Taste beim Schreiben nach der Tastaturbelegung (z. B. Y und Z einer deutschen Tastatur)
void dvhMacPlayState(bool inPlay);            // einmal je Bild: wird gerade gespielt (dann darf die Maus gefangen sein)?
bool dvhMacMouseCaptured();                   // die Maus ist gefangen (umsehen ohne Zeiger)
bool dvhMacMouseLook(float* dx, float* dy);   // Bewegung der gefangenen Maus seit dem letzten Aufruf
int dvhMacTakeMouseNote();                    // 1 = gerade gefangen, 2 = gerade freigegeben (für den Hinweis), sonst 0
long dvhMacRssMb();              // belegter Arbeitsspeicher des Spiels (MacPlatform.cpp)
long dvhMacMemTotalMb();         // Arbeitsspeicher des Macs
#endif

constexpr int VIEW_MIN = 4, VIEW_MAX = 32;  // einstellbare Sichtweite in Chunks (Optionen im Hauptmenü; ab 1.64 bis 32)
constexpr int FOV_MIN = 60, FOV_MAX = 120;  // ab 1.64: Sichtfeld (senkrecht, Grad)
constexpr float EYE_H = 1.62f, BODY_H = 1.8f, BODY_R = 0.3f;
constexpr double HOLD_BREAK_S = 0.28;  // so lange muss der rechte Finger stillliegen, bis das Abbauen beginnt (kürzer = Tippen = Setzen)
constexpr int SLOTS = HOTBAR_N;      // Hotbar-Plätze (= erste Reihe des Inventars)

// Platz eines Bildschirms (Inventar, Werkbank, Ofen) zum Zeichnen und Antippen
// kind: 0 normaler Platz, 1 Crafting-Gitter, 2 Crafting-Ergebnis, 3 Ofen-Ausgabe, 4 Mülleimer, 6 Rezeptbuch-Knopf, 7 Rüstungsplatz
struct UiSlot { float x, y, s; Stack* st; int kind; };

// ---------- Mathe ----------
struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline V3 normalize(V3 a) {
    float l = std::sqrt(dot(a, a));
    return l > 0 ? V3{a.x / l, a.y / l, a.z / l} : a;
}

inline double now() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// ab 1.55: Himmel mit Farbverlauf (Horizont -> oben) und Morgen-/Abendrot um die Sonne, als Fläche über den ganzen Bildschirm
// ab 2.19: Die Himmelsfarbe wird je Ecke eines Gitters berechnet (SKY_GRID_X x SKY_GRID_Y Felder über den Bildschirm) und über
// die Felder verlaufen; der Pixel-Shader gibt sie nur noch aus. Bis 2.18 lief die ganze Formel (Normalisieren, zwei Potenzen,
// drei weiche Stufen) für jedes Pixel des Bildschirms, auch für die Pixel, die danach vom Gelände überdeckt werden. Der Verlauf
// ist so weich, dass ein Feld von gut zwei Grad dasselbe Bild ergibt. Dieselbe Formel wie skyDir im Welt-Shader.
constexpr int SKY_GRID_X = 48, SKY_GRID_Y = 27;

// ---------- Typen ----------
// ab 2.07: je Chunk EIN Puffer für alle 8 Höhenabschnitte (vorher je Abschnitt eigene Puffer, ab 1.65). Die Indizes liegen
// so, dass nebeneinanderliegende sichtbare Abschnitte mit einem einzigen Zeichenaufruf gehen: erst die ganz deckenden
// Dreiecke aller Abschnitte (0..7), dahinter die mit Alpha-Test (0..7). Ändert sich nur ein Abschnitt (Block gesetzt), wird nur
// er neu gebaut: die Ecken der anderen kopiert die Grafikeinheit aus dem alten Puffer (glCopyBufferSubData), und die Indizes
// kommen aus einer kleinen Kopie im Speicher (je Abschnitt, gezählt ab seiner ersten Ecke).
constexpr uint8_t LEAF_FAR = 1u << FACE_GROUPS;  // ab 2.33 siehe Game::faceClass
struct GpuBuf {
    GLuint vao = 0, vbo = 0, ibo = 0;
    bool i16 = true;                              // 16-Bit-Indizes (alle Ecken des Chunks < 65536)
    uint32_t vBase[Mesh::SECTIONS + 1] = {};      // Ecken je Abschnitt: [vBase[s], vBase[s+1])
    uint32_t sOff[Mesh::SECTIONS + 1] = {};       // ganz deckende Dreiecke je Abschnitt (Indexbereich)
    uint32_t cOff[Mesh::SECTIONS + 1] = {};       // Dreiecke mit Alpha-Test je Abschnitt (Indexbereich, hinter allen deckenden)
    uint32_t nV[Mesh::SECTIONS] = {}, nSolid[Mesh::SECTIONS] = {};
    // Indizes je Abschnitt (deckende zuerst), gezählt ab der ersten Ecke des Abschnitts; 16 Bit (fast immer), sonst loc32
    std::vector<uint16_t> loc[Mesh::SECTIONS];
    std::vector<uint32_t> loc32[Mesh::SECTIONS];
    // ab 2.13 Richtungsgruppen je Abschnitt (wie PackedPart::grp) und welche Gruppen gerade im Indexpuffer stehen (Bit g)
    uint32_t grp[Mesh::SECTIONS][2 * (FACE_GROUPS + 1)] = {};
    uint32_t lgrp[Mesh::SECTIONS][2 * FACE_GROUPS] = {};  // ab 2.33 Laub in jeder Gruppe (wie PackedPart::lgrp)
    uint8_t cls = (1u << FACE_GROUPS) - 1;  // ab 2.33 dazu LEAF_FAR: das Laub steht bei den deckenden Dreiecken
    uint32_t fullN = 0;  // Indizes aller Gruppen (0 = nichts da, auch wenn gerade alles weggelassen ist)
    size_t locN(int s) const { return loc32[s].empty() ? loc[s].size() : loc32[s].size(); }
    uint32_t locAt(int s, size_t i) const { return loc32[s].empty() ? uint32_t(loc[s][i]) : loc32[s][i]; }
    GLsizei count() const { return GLsizei(cOff[Mesh::SECTIONS] - sOff[0]); }
    size_t cpuBytes() const { size_t b = 0; for (int s = 0; s < Mesh::SECTIONS; ++s) b += loc[s].capacity() * 2 + loc32[s].capacity() * 4; return b; }
};
struct GpuChunk {
    GpuBuf s, w;                                  // undurchsichtig / Wasser (und Geleeblöcke); ab 2.07 je ein Puffer für alle Abschnitte
    uint64_t secSeq[Mesh::SECTIONS] = {};         // Nummer des Meshes je Abschnitt (ältere Ergebnisse werden verworfen)
    uint64_t vis[Mesh::SECTIONS] = {};  // ab 1.64: Sichtgraph je Abschnitt (Verdeckungsprüfung)
    bool hasVis = false;
    GLsizei count = 0, wcount = 0;      // Summe der Indizes (0 = nichts zu zeichnen)
    uint64_t seq = 0;             // höchste hochgeladene Nummer
    double born = -1;             // ab 1.55: Zeit des ersten Hochladens (sanftes Einblenden)
    float realA = 0.f;            // ab 1.99 mit LOD: wie weit der echte Chunk das LOD ersetzt (0..1, Überblendung)
    bool skyFade = false;         // ab 2.00 mit LOD: ohne LOD dahinter wie früher aus der Himmelsfarbe einblenden
#ifdef DVH_OKTA
    uint8_t okta = 0;             // Stumpfhollow: dieses Mesh ist aus abgestumpften Oktaedern gebaut (1) oder aus Würfeln (0)
#endif
};

// Sichtkegel (Frustum) aus der Kameramatrix: 6 Ebenen; ein Quader ist sichtbar, wenn er vor allen Ebenen liegt
struct Frustum {
    float p[6][4];
    explicit Frustum(const float* m) {  // m spaltenweise (OpenGL); Ebenen nach Gribb/Hartmann
        for (int i = 0; i < 3; ++i)
            for (int sgn = 0; sgn < 2; ++sgn) {
                float* q = p[i * 2 + sgn];
                const float s = sgn ? -1.f : 1.f;
                for (int c = 0; c < 4; ++c) q[c] = m[c * 4 + 3] + s * m[c * 4 + i];
            }
    }
    bool box(float x0, float y0, float z0, float x1, float y1, float z1) const {
        for (auto& q : p)
            if (q[0] * (q[0] > 0 ? x1 : x0) + q[1] * (q[1] > 0 ? y1 : y0) + q[2] * (q[2] > 0 ? z1 : z0) + q[3] < 0.f) return false;
        return true;
    }
};

struct Touch {
    enum Role { MOVE, LOOK, JUMP, BAR, INV, BAGBTN, MAP } role = LOOK;  // MAP ab 1.56: Finger auf der Karte
    bool active = false;
    int id = -1;
    float x = 0, y = 0, sx = 0, sy = 0, lx = 0, ly = 0;
    double t0 = 0;  // Zeitpunkt des Aufsetzens
    bool moved = false, fired = false;
    bool breaking = false;              // Umsehen-Finger liegt lange genug still: er baut jetzt ab
    int pressSlot = -1;                 // Inventar: Platz, auf dem der Finger aufsetzte
    bool lifted = false;                // dieser Finger trägt den Stapel in der Hand
    bool splitNow = false;              // dieser Finger hat gerade per Doppeltipp geteilt
    int frames = 0;                     // ab 1.61: Bilder, die dieser Finger schon erlebt hat (siehe Abbauen)
};

// Bruchstück beim Abbauen (kleines Quad mit Ausschnitt der Blocktextur)
struct Particle {
    V3 p, v;
    float life, size, u0, v0;
    float lt = 1.f, tl = 0.f;  // ab 1.55: Licht am Entstehungsort (Himmel, Fackel): in dunklen Höhlen leuchten Splitter nicht
    float grav = 16.f;         // ab 1.67: Funken und Flammen fallen kaum
};

inline int64_t ckey(int cx, int cz) { return (int64_t(cx) << 32) | uint32_t(cz); }

// in renderer.cpp
void perspective(float* m, float fovy, float aspect, float n, float f);  // Spaltenweise (OpenGL-Konvention)
void lookAt(float* m, V3 eye, V3 center, V3 up = V3{0, 1, 0});
bool invert4(const float* m, float* out);  // ab 2.20 Kehrmatrix (für das Schattenbild: vom Bildpunkt zurück zur Lage in der Welt); false = nicht umkehrbar
void mul(float* r, const float* a, const float* b);
GLuint compile(GLenum type, const char* src);
GLuint buildProgram(const char* vs, const char* fs);

// in ui.cpp
int iconTile(uint8_t type, uint16_t dmg = 0);  // Symbol in Hotbar/Inventar: Blöcke zeigen meist ihre Seite (Gras und Stein die Oberseite), Items ihr eigenes Bild
const char* glyphBits(char c);

// in audio.cpp
aaudio_data_callback_result_t audioCallback(AAudioStream*, void* userData, void* audioData, int32_t numFrames);  // Audio-Callback: wird vom System im Audio-Thread aufgerufen und lässt den Mixer die Geräusche mischen
extern std::atomic<bool> g_audioLost;
void audioErrorCallback(AAudioStream*, void*, aaudio_result_t);

// ---------- Spiel ----------
struct Game {
    // ----- von mehreren Teilen benutzt -----
    // ab 1.71 Zutaten eines Rezepts zusammengezählt (statt Muster) und wie viel davon da ist. Verlangt das Rezept Bretter oder
    // Holzstämme, zählt jede Holzart mit (wie beim Herstellen), außer für Bretter, Treppen und Stufen selbst.
    struct Ingr { uint8_t t; int n; uint16_t d = 0; };  // d ab 1.73 (Kunststoff: Form und Farbe)

    // ----- Start und Spielschleife (main.cpp) -----
    double lastT = 0, lastSaveT = 0;

    // Startmenü, Weltplätze (bis zu 3, jede mit eigenem zufälligem Seed)
    // ab 1.68: MENU ist das Hauptmenü (Welten, Optionen, Statistiken, Handbuch, Spiel verlassen); WORLDS die Weltenauswahl
    enum class Mode { MENU, LOADING, PLAY, OPTIONS, CREATE, STATS, WORLDS, HANDBOOK, SKINS, MULTI, ACHIEVE, PAUSE, GALLERY };  // GALLERY ab 2.36  // PAUSE ab 2.34 (Weltmenü)  // ACHIEVE ab 2.33  // MULTI ab 2.03  // SKINS ab 1.74  // STATS ab 1.60  // CREATE: neue Welt bzw. Einstellungen einer Welt
    Mode mode = Mode::MENU;
    static constexpr int NUM_WORLDS = 10;     // ab 2.18 zehn Welten in zwei Spalten (1.69 bis 2.17: drei, 1.68: fünf)
    static constexpr int WORLD_ROWS = 5;      // ab 2.18 je Spalte
    int curSlot = -1;                         // aktuell gespielte Welt (0..NUM_WORLDS-1)
    struct SlotInfo { bool exists = false; uint32_t seed = 0; std::string name; long long lastPlayed = 0; double playSec = 0.0; };  // name ab 1.68 (leer = "WELT n"); ab 2.09 zuletzt gespielt, Spielzeit
    SlotInfo slotInfo[NUM_WORLDS];
    Game();
    ~Game();

    bool running() const { return ready && focused; }
    void update(float dt);
    static constexpr float PLAYER_SUBSTEP = 1.f / 60.f;
    void worldTick(float dt);
    void quitApp();
    void frame();

    // ab 1.47: FPS-Limit (30..120). Nach dem Bild so lange warten, bis die Bildzeit erreicht ist;
    // bei 120 bestimmt wie bisher nur das Display (VSync) die Rate.
    double nextFrameT = 0.0;

    // ab 2.07: in Menüs und bei offenem Inventar (Truhe, Ofen, Werkbank, Rucksack ...) reichen 30 Bilder je Sekunde; die Welt
    // dahinter bewegt sich dort kaum.
    static constexpr int MENU_FPS = 30;
    bool menuFps() const { return (mode != Mode::PLAY && mode != Mode::LOADING) || invOpen || mapOpen; }  // ab 2.08 nicht beim Laden einer Welt (sonst lädt sie langsamer)
    int effectiveFps() const { return menuFps() ? std::min(fpsLimit, MENU_FPS) : fpsLimit; }
#if defined(DVH_UWP)
    // ab 2.18 Xbox: die Grenze über den Takt des Fernsehers (Ausgabe jedes 1., 2., ... Bild) statt mit Warten. Das Warten mit dem
    // groben Zeitgeber von Windows plus das Warten auf den Bildwechsel ließ das Spiel oft ein Bild verpassen (40-45 statt 60 FPS).
    int swapIv = -1;
    void limitFps();
#else
    void limitFps();
#endif

    // ----- die Teile des Spiels -----
#include "renderer.h"
#include "world.h"
#include "player.h"
#include "entities.h"
#include "inventory.h"
#include "audio.h"
#include "save.h"
#include "ui.h"
#include "multiplayer.h"
#include "achievements.h"
#include "shots.h"

#ifdef DVH_DEV
#include "dev/DevHook.inc"  // nur Entwickler-Builds: Befehle und Messungen (siehe dort)
#endif
};
