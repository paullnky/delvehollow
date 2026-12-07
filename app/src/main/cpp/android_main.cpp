// Delvehollow: NativeActivity + EGL + OpenGL ES 3.0
// Steuerung: linker Daumen = Joystick, rechter Daumen = Umsehen,
// rechte Bildschirmhälfte gedrückt halten = Abbauen, kurz antippen = Block aus der Hotbar setzen
// (bzw. Werkbank/Ofen/Truhe öffnen), Pfeil nach oben unten rechts = Springen, Hotbar unten Mitte antippen = Blocktyp wählen.
// Startmenü mit 3 Weltplätzen (je ein zufälliger Seed); Zurück-Taste bzw. MENU im Inventar führt ins Menü.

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
#include "Net.h"  // ab 2.03 Mehrspieler
#include "DayNight.h"
#include "Version.h"
#include "Growth.h"
#include "Inventory.h"
#include "SawTable.h"
#include "Mesher.h"
#include "ChunkWorker.h"
#include "Mobs.h"
#include "Balloon.h"
#include "Skins.h"  // ab 1.74 Skin-Editor
#include "Player.h"
#include "WorldMap.h"
#include "Lod.h"  // ab 1.99 Detailstufen ferner Landschaft
#include "Stats.h"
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

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif

namespace {

constexpr int VIEW_MIN = 4, VIEW_MAX = 32;  // einstellbare Sichtweite in Chunks (Optionen im Hauptmenü; ab 1.64 bis 32)
constexpr int FOV_MIN = 60, FOV_MAX = 120;  // ab 1.64: Sichtfeld (senkrecht, Grad)
constexpr float EYE_H = 1.62f, BODY_H = 1.8f, BODY_R = 0.3f;
constexpr double HOLD_BREAK_S = 0.28;  // so lange muss der rechte Finger stillliegen, bis das Abbauen beginnt (kürzer = Tippen = Setzen)
constexpr int SLOTS = HOTBAR_N;      // Hotbar-Plätze (= erste Reihe des Inventars)

// Audio-Callback: wird vom System im Audio-Thread aufgerufen und lässt den Mixer die Geräusche mischen
aaudio_data_callback_result_t audioCallback(AAudioStream*, void* userData, void* audioData, int32_t numFrames) {
    static_cast<Mixer*>(userData)->mix(static_cast<int16_t*>(audioData), numFrames);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
// ab 1.72: Ausgabe weg (z. B. Kopfhörer gezogen): das Spiel öffnet den Strom im nächsten Bild neu
std::atomic<bool> g_audioLost{false};
void audioErrorCallback(AAudioStream*, void*, aaudio_result_t) { g_audioLost.store(true); }

// Symbol in Hotbar/Inventar: Blöcke zeigen meist ihre Seite (Gras und Stein die Oberseite), Items ihr eigenes Bild
int iconTile(uint8_t type, uint16_t dmg = 0) {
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

// Platz eines Bildschirms (Inventar, Werkbank, Ofen) zum Zeichnen und Antippen
// kind: 0 normaler Platz, 1 Crafting-Gitter, 2 Crafting-Ergebnis, 3 Ofen-Ausgabe, 4 Mülleimer, 6 Rezeptbuch-Knopf, 7 Rüstungsplatz
struct UiSlot { float x, y, s; Stack* st; int kind; };

// ---------- Mathe ----------
struct V3 { float x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 cross(V3 a, V3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
V3 normalize(V3 a) {
    float l = std::sqrt(dot(a, a));
    return l > 0 ? V3{a.x / l, a.y / l, a.z / l} : a;
}

// Spaltenweise (OpenGL-Konvention)
void perspective(float* m, float fovy, float aspect, float n, float f) {
    float t = 1.f / std::tan(fovy * 0.5f);
    for (int i = 0; i < 16; ++i) m[i] = 0;
    m[0] = t / aspect; m[5] = t;
    m[10] = (f + n) / (n - f); m[11] = -1;
    m[14] = 2 * f * n / (n - f);
}
void lookAt(float* m, V3 eye, V3 center, V3 up = V3{0, 1, 0}) {
    V3 f = normalize(center - eye);
    V3 s = normalize(cross(f, up));
    V3 u = cross(s, f);
    m[0] = s.x; m[4] = s.y; m[8]  = s.z; m[12] = -dot(s, eye);
    m[1] = u.x; m[5] = u.y; m[9]  = u.z; m[13] = -dot(u, eye);
    m[2] = -f.x; m[6] = -f.y; m[10] = -f.z; m[14] = dot(f, eye);
    m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
}
void mul(float* r, const float* a, const float* b) {
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = s;
        }
}

double now() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// ---------- Shader ----------
const char* WORLD_VS = R"(#version 300 es
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in float a_shade;
layout(location = 3) in float a_torch;
layout(location = 4) in float a_sky;
layout(location = 5) in float a_blue;  // ab 1.54 hellblaues Phantomlicht (ohne Attribut: 0)
layout(location = 6) in vec2 a_lamp;   // ab 1.74 Kunststofflampen: x = Stärke 0..255, y = Lichtfarbe 0..27 (ohne Attribut: 0); ab 1.79 Bit 5-7: Wassertiefe bzw. "kann leuchten"
layout(location = 7) in float a_ao;    // ab 2.04 Ecken-Verdunklung der vier Kachelecken, je 4 Bit (ohne Attribut: 0 = keine)
uniform vec3 u_lampCol[28];
uniform mat4 u_mvp;
uniform float u_posScale;  // ab 1.65: Chunk-Ecken kommen kompakt (16 Bit je Achse, 1/256 Block, relativ zum Chunk); sonst 1
uniform vec3 u_posOff;     // ab 1.65: Verschiebung dazu (Chunk-Ursprung); sonst 0
uniform vec4 u_ghost[8];  // ab 1.54: leuchtende Geister in der Nähe (xyz, w = Stärke 0..1); ab 1.64 acht, auch Quallen
uniform vec3 u_cam;
uniform float u_fogEnd;
uniform vec4 u_hand;  // Licht in der Zweithand: xyz = Lichtquelle (beim Spieler), w = 1 Fackel / 2 Phantomfackel (ab 1.55) / 0 aus
uniform vec3 u_amb;     // Tag/Nacht-Anteil des Himmelslichts
uniform float u_gamma;  // ab 1.55 Helligkeitsregler: Licht hoch u_gamma (1 = normal, kleiner = heller)
uniform float u_nv;     // ab 1.75 Nachtsicht (violetter Pilz): 0 = aus, 1 = alles mindestens hell
uniform float u_water;   // ab 1.79 1 = Wasser-Durchgang
uniform float u_emitAll; // ab 1.79 1 = Leuchtmaske immer lesen (Tiere, Teilchen)
uniform float u_camOpen; // ab 1.79 1 = Kamera draußen
uniform vec3 u_org;      // ab 1.99 Ursprung der Zeichenkoordinaten in der Welt (für die Chunk-Maske der Überblendung)
out vec2 v_uv;
out vec3 v_light;  // ab 1.66: fertiges Licht je Ecke (die Rechnung samt pow lief bis 1.65 für jedes Pixel)
out float v_fog;
// ab 1.79 in einem Wert: x = wie offen (1 Himmel, 0 tief in der Höhle; für die Nebelfarbe), y = 2 Leuchtmaske lesen, sonst
// Faktor für die Deckkraft (tiefes Wasser dichter, 1 = unverändert), zw = Lage für die Lichtflecken unter Wasser
out vec4 v_ext;
flat out float v_ao;  // ab 2.04 (gleich für alle vier Ecken einer Fläche)
out vec4 v_wp;        // ab 2.04 xyz = Lage (Zeichenkoordinaten, für Flächenrichtung und Nebel), w = Anteil des Himmelslichts am Licht
void main() {
    vec3 p = a_pos * u_posScale + u_posOff;
    v_ao = a_ao;
    gl_Position = u_mvp * vec4(p, 1.0);
    v_uv = a_uv;
    float flag = floor(a_lamp.y / 32.0 + 0.01);
    // Wasser: tiefes Wasser dunkler (Faktor fürs Licht) und dichter (Faktor für die Deckkraft); sonst beides 1
    float d = (u_water > 0.5 && flag > 0.5) ? clamp((flag - 1.0) / 6.0, 0.0, 1.0) : 0.0;
    float wet = (u_water > 0.5 && flag > 0.5) ? 1.0 : 0.0;
    float glow = (u_water < 0.5 && (u_emitAll > 0.5 || flag > 0.5)) ? 2.0 : 1.0;
    // zw ab 1.99 Weltlage (Chunk-Maske). ab 2.01 ein Hauch von der Kamera weg: eine Wand, die genau auf einer Chunkgrenze steht,
    // gehört so eindeutig zur Säule dahinter (vorher entschied die Rundung je Pixel, und die Wand flimmerte beim Bewegen)
    v_ext = vec4(max(smoothstep(0.18, 0.62, a_sky), u_camOpen), wet > 0.5 ? mix(0.82, 1.18, d) : glow, p.xz + u_org.xz + sign(p.xz - u_cam.xz) * 0.03);
    // Handfackel: nimmt wie eine gesetzte Fackel je Block Abstand eine Stufe ab (Stufe 13 an der Quelle), ohne Schatten
    float hl = clamp((13.0 - distance(p, u_hand.xyz)) / 14.0, 0.0, 1.0);
    float handL = u_hand.w > 0.5 ? pow(hl, 1.8) : 0.0;
    float torch = max(a_torch, u_hand.w < 1.5 ? handL : 0.0);
    float gb = (u_hand.w > 1.5 && u_hand.w < 2.5) ? handL : 0.0;  // Phantomfackel: hellblau
    float gh = u_hand.w > 2.5 ? handL : 0.0;  // ab 1.82 Schwefelfackel: hellgrün
    for (int i = 0; i < 8; ++i) gb += u_ghost[i].w * pow(clamp((6.0 - distance(p, u_ghost[i].xyz)) / 6.0, 0.0, 1.0), 1.6);
    float blue = max(a_blue, min(gb, 1.0));
    // ab 1.56: Licht = Grundlicht (wie ganz ohne Himmel, 0,17) + Himmelsanteil darüber; nur der Himmelsanteil folgt Tag und
    // Nacht (u_amb). So ist eine Höhle nie heller als draußen bei Nacht, auch nicht nahe am Eingang. ratio = Flächen- und
    // Ecken-Verdunklung (a_shade enthält sie, a_sky nicht).
    const float BASE = 0.17;
    float ratio = a_shade / max(a_sky, 0.05);
    vec3 l = ratio * (vec3(BASE) + max(a_sky - BASE, 0.0) * u_amb);
    // Himmels- und Fackellicht weich überlagern ("Screen"): kein harter Rand, wo das Fackellicht schwächer als das Tageslicht wird
    vec3 tw = min(vec3(1.0), torch * vec3(1.0, 0.70, 0.42) + blue * vec3(0.45, 0.78, 1.0) +  // Fackellicht warm, Phantomlicht hellblau,
                  (a_lamp.x / 255.0) * u_lampCol[int(clamp(mod(a_lamp.y, 32.0), 0.0, 27.0) + 0.5)] +       // Lampenlicht in seiner Farbe,
                  gh * vec3(0.70, 1.0, 0.32));                                                                // Schwefelfackel in der Hand
    v_light = pow(clamp(l + tw * (1.0 - l), 0.0, 1.0), vec3(u_gamma));
    float skyL = max(a_sky - BASE, 0.0) * dot(u_amb, vec3(0.3333));
    v_wp = vec4(p, skyL / (skyL + dot(tw, vec3(0.3333)) + 0.04));
    v_light = max(v_light, vec3(0.80, 0.78, 0.84) * u_nv * min(1.0, a_shade / max(a_sky, 0.05)));  // Nachtsicht: hell, die Flächen behalten ihre Schattierung
    v_light *= mix(1.0, 0.50, d);  // ab 1.79 tiefes Wasser dunkler
    v_fog = clamp(distance(p, u_cam) / u_fogEnd, 0.0, 1.0);
})";

static_assert(ATLAS_N == 64, "WORLD_FS rechnet mit 64 Kacheln je Atlaszeile (u_flowCells)");
// ab 1.66 schlank: nur noch Textur x Licht (aus dem Vertex-Shader), Färbung und Nebel
const char* WORLD_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
in mediump vec3 v_light;
in mediump float v_fog;
in vec4 v_ext;
uniform sampler2D u_tex;
uniform sampler2D u_emit;  // ab 1.79 Leuchtmaske (Rotkanal), nur auf Flächen mit Flag bzw. bei Tieren und Teilchen gelesen
uniform vec3 u_sky;
uniform float u_alpha;
uniform vec3 u_tint;  // Färbung (Tiere: rot nach einem Treffer, grün bei Gift); sonst 1
uniform float u_fade;   // ab 1.55: neue Chunks blenden aus der Himmelsfarbe ein (0 = unsichtbar, 1 = voll da)
uniform float u_cut;     // ab 1.79 Alpha-Schwelle (sonst 0,5; weiche Schatten fast 0)
uniform float u_under;   // ab 1.79 1 = Kamera unter Wasser
uniform float u_time;
uniform vec3 u_caveFog;  // ab 1.79 Nebelfarbe unter der Erde
uniform vec3 u_waterFog; // ab 1.79 Nebelfarbe unter Wasser
uniform vec4 u_flowCells; // ab 1.80 Atlas-Zellen des fallenden (xy) und fließenden (zw) Wassers
uniform float u_water;    // (auch im Vertex-Shader) 1 = Wasser-Durchgang
uniform vec4 u_flowCells2; // ab 1.81 dasselbe für den Schwefelsud
uniform vec2 u_mistCell;   // ab 1.81 Schwefelnebel: wirbelt langsam (nur im festen Durchgang)
// ab 1.99 Überblendung (LOD und echte Chunks): ein Pixel bleibt, wenn sein Blue-Noise-Wert in [u_dLo, u_dHi) liegt. Zwei
// Flächen mit sich ergänzenden Bereichen ergeben zusammen immer genau ein volles Bild; der Wechsel dauert 0,4 s.
// u_lodMaskOn: Chunks, die echt gezeichnet werden, aus dem LOD ausschneiden (Maske je Chunk, 128 x 128 umlaufend)
uniform float u_dith;
uniform float u_dLo;
uniform float u_dHi;
uniform float u_lodMaskOn;
uniform sampler2D u_noise;
uniform sampler2D u_lodMask;
// ab 2.04 Licht und Farbe: Sonne (bzw. Mond) beleuchtet die ihr zugewandten Flächen warm und lässt die abgewandten kühl;
// der Nebel nimmt die Farbe des Himmels in Blickrichtung an (dieselbe Formel wie SKY_FS); am Ende eine leichte Farbabstimmung.
// Alle Werte 0 (z. B. in Vorschaubildern) = wie bis 2.03.
flat in float v_ao;
in vec4 v_wp;
uniform vec3 u_cam;
uniform float u_gamma;
uniform vec3 u_sunL;       // Richtung zur Lichtquelle (Sonne oder Mond)
uniform float u_sunStr;    // Stärke der Richtungswirkung (0 = aus)
uniform vec3 u_sunCol;     // Faktor auf der zugewandten Seite
uniform vec3 u_shadeCol;   // Faktor auf der abgewandten Seite
uniform vec3 u_hor, u_zen, u_glow, u_sunDir;
uniform float u_glowAmt;
uniform vec4 u_grade;      // x Sättigung (+/-), y Kontrast (S-Kurve), z Vignette, w 1 = Nebel in Himmelsfarbe der Blickrichtung
uniform vec3 u_gradeTint;  // Tönung als Abweichung von 1 (0 = keine)
uniform vec4 u_vig;        // Mitte des Bildes (Pixel) und 1 / halbe Größe
out vec4 o_color;
vec3 skyDir(vec3 d) {
    float e = d.y;
    vec3 c = mix(u_hor, u_zen, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_sunDir), 0.0);
    float s2 = s * s, s4 = s2 * s2;
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));
    float g = u_glowAmt * (0.95 * s4 * s4 + 0.45 * s2) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));
    return mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
}
vec3 grade(vec3 c) {
    c *= vec3(1.0) + u_gradeTint;
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 1.0 + u_grade.x);
    vec3 cc = clamp(c, 0.0, 1.0);
    c = mix(cc, cc * cc * (3.0 - 2.0 * cc), u_grade.y);
    vec2 q = (gl_FragCoord.xy - u_vig.xy) * u_vig.zw;
    return c * (1.0 - u_grade.z * smoothstep(0.55, 1.45, length(q)));
}
void main() {
    vec3 nrm = cross(dFdx(v_wp.xyz), dFdy(v_wp.xyz));  // Flächenrichtung (ganz am Anfang berechnet, solange alle Pixel noch dabei sind)
    vec4 t;
    vec2 cell = floor(v_uv * 64.0);
    float sp = 0.0;
    bool mist = false;
    if (u_water > 0.5) {
        if (all(equal(cell, u_flowCells.xy)) || all(equal(cell, u_flowCells2.xy))) sp = 1.7;
        else if (all(equal(cell, u_flowCells.zw)) || all(equal(cell, u_flowCells2.zw))) sp = 0.6;
    } else if (all(equal(cell, u_mistCell))) { sp = 0.25; mist = true; }
    if (sp > 0.0) {  // ab 1.80 fließendes Wasser: Bild innerhalb der Kachel in Fließrichtung (Bild-unten) verschieben
        vec2 l = v_uv * 64.0 - cell;
        if (mist) l.x = fract(l.x + 0.12 * sin(u_time * 0.9 + l.y * 6.2831853));  // ab 1.81 Nebel wirbelt
        l.y = fract(l.y - u_time * sp);
        t = textureGrad(u_tex, (cell + clamp(l, 0.004, 0.996)) / 64.0, dFdx(v_uv), dFdy(v_uv));
    } else t = texture(u_tex, v_uv);
    /*CUT*/if (t.a < u_cut) discard;  // durchsichtige Stellen (Laub)
    if (u_dith > 0.5) {
        float n = texture(u_noise, gl_FragCoord.xy / 64.0).r * (255.0 / 256.0) + 0.5 / 256.0;
        float lo = u_dLo;
        if (u_lodMaskOn > 0.5) lo = max(lo, texture(u_lodMask, (mod(floor(v_ext.zw / 16.0), 128.0) + 0.5) / 128.0).r);
        if (n < lo || n >= u_dHi) discard;
    }/*CUT_END*/
    vec3 lit = v_light;
    if (v_ao > 0.5) {  // ab 2.04 Ecken-Verdunklung gleichmäßig (bilinear, weich) über die ganze Fläche
        vec2 l = clamp(v_uv * 64.0 - cell, 0.0, 1.0);
        l = l * l * (3.0 - 2.0 * l);
        float pk = v_ao;
        float d0 = mod(pk, 16.0); pk = floor(pk / 16.0);
        float d1 = mod(pk, 16.0); pk = floor(pk / 16.0);
        float d2 = mod(pk, 16.0); float d3 = floor(pk / 16.0);
        vec4 f = vec4(1.0) - vec4(d0, d1, d2, d3) * 0.07;
        float aoF = pow(mix(mix(f.x, f.y, l.x), mix(f.z, f.w, l.x), l.y), u_gamma);
        lit *= mix(0.65 + 0.35 * aoF, aoF, v_wp.w);  // Fackellicht nur leicht
    }
    float nl = length(nrm);
    if (u_sunStr > 0.0 && nl > 1e-9) {  // ab 2.04 Licht aus Richtung der Sonne
        vec3 n = nrm / nl;
        if (dot(n, u_cam - v_wp.xyz) < 0.0) n = -n;
        float ndl = dot(n, u_sunL);
        float w = u_sunStr * v_wp.w;
        lit *= ndl >= 0.0 ? mix(vec3(1.0), u_sunCol, ndl * w) : mix(vec3(1.0), u_shadeCol, -ndl * w);
    }
    if (v_ext.y > 1.5) lit = max(lit, vec3(texture(u_emit, v_uv).r));  // leuchtet, ohne Licht auszusenden
    vec3 c = t.rgb * lit * u_tint;
    float ta = t.a > 0.99 ? 1.0 : t.a;  // ab 1.63: halbdurchsichtige Kacheln (Geleeblock) im Wasser-Durchgang
    float a = u_alpha * ta * min(v_ext.y, 1.18);  // ab 1.79 tiefes Wasser dichter
    vec3 skyC = u_grade.w > 0.5 ? skyDir(normalize(v_wp.xyz - u_cam)) : u_sky;  // ab 2.04 Himmelsfarbe in Blickrichtung
    vec3 fogC = mix(u_caveFog, skyC, v_ext.x);
    float fg = v_fog * v_fog;
    if (u_under > 0.5) {  // naher blauer Nebel (ab 1.96 ohne Lichtflecken bzw. Lichtnetze: entfernt)
        fogC = u_waterFog; fg = v_fog;
    }
    o_color = vec4(grade(mix(c, fogC, max(fg, 1.0 - u_fade))), a);
})";

// ab 1.79 Renderqualität: das kleinere Zwischenbild der Welt bildschirmfüllend und weich vergrößert zeichnen
const char* BLIT_VS = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
out vec2 v_uv;
void main() {
    v_uv = a_pos * 0.5 + 0.5;
    gl_Position = vec4(a_pos, 0.0, 1.0);
})";
const char* BLIT_FS = R"(#version 300 es
precision mediump float;
in vec2 v_uv;
uniform sampler2D u_tex;
out vec4 o_color;
void main() { o_color = vec4(texture(u_tex, v_uv).rgb, 1.0); }
)";

// ab 1.65: Farbe, Deckkraft und "mit Kachel" je Ecke, damit die ganze Oberfläche in wenigen Zeichenaufrufen aus einem Puffer kommt
const char* UI_VS = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_col;
layout(location = 3) in float a_mode;
uniform vec2 u_res;
out vec2 v_uv;
out vec4 v_col;
out float v_mode;
void main() {
    v_uv = a_uv;
    v_col = a_col;
    v_mode = a_mode;
    vec2 p = a_pos / u_res * 2.0 - 1.0;
    gl_Position = vec4(p.x, -p.y, 0.0, 1.0);
})";

const char* UI_FS = R"(#version 300 es
precision mediump float;
in vec2 v_uv;
in vec4 v_col;    // Farbe; bei Kacheln: rgb = Tönung, a = Deckkraft
in float v_mode;  // 0 Farbe, 1 Kachel
uniform sampler2D u_tex;
out vec4 o_color;
void main() {
    if (v_mode < 0.5) { o_color = v_col; return; }
    vec4 t = texture(u_tex, v_uv);
    if (t.a < 0.5) discard;  // Item-Symbole haben durchsichtige Stellen
    o_color = vec4(t.rgb * v_col.rgb, v_col.a);
})";

// ab 1.55: Himmel mit Farbverlauf (Horizont -> oben) und Morgen-/Abendrot um die Sonne, als Fläche über den ganzen Bildschirm
const char* SKY_VS = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
out vec2 v_ndc;
void main() { v_ndc = a_pos; gl_Position = vec4(a_pos, 0.0, 1.0); })";

const char* SKY_FS = R"(#version 300 es
precision mediump float;
in vec2 v_ndc;
uniform vec3 u_fwd, u_right, u_up;  // Blickrichtung; rechts/oben schon mit tan(halber Blickwinkel) skaliert
uniform vec3 u_sunDir;
uniform vec3 u_horizon, u_zenith, u_glow;
uniform float u_glowAmt;
uniform vec4 u_grade;      // ab 2.04 wie im WORLD_FS
uniform vec3 u_gradeTint;
uniform vec4 u_vig;
out vec4 o_color;
vec3 grade(vec3 c) {
    c *= vec3(1.0) + u_gradeTint;
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 1.0 + u_grade.x);
    vec3 cc = clamp(c, 0.0, 1.0);
    c = mix(cc, cc * cc * (3.0 - 2.0 * cc), u_grade.y);
    vec2 q = (gl_FragCoord.xy - u_vig.xy) * u_vig.zw;
    return c * (1.0 - u_grade.z * smoothstep(0.55, 1.45, length(q)));
}
void main() {
    vec3 d = normalize(u_fwd + v_ndc.x * u_right + v_ndc.y * u_up);
    float e = d.y;
    vec3 c = mix(u_horizon, u_zenith, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_sunDir), 0.0);
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));          // Färbung vor allem tief am Himmel
    float g = u_glowAmt * (0.95 * pow(s, 8.0) + 0.45 * pow(s, 2.0)) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));  // ganzer Horizont leicht gefärbt
    c = mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
    o_color = vec4(grade(c), 1.0);
})";

const char* LINE_VS = R"(#version 300 es
layout(location = 0) in vec3 a_pos;
uniform mat4 u_mvp;
void main() { gl_Position = u_mvp * vec4(a_pos, 1.0); })";

const char* LINE_FS = R"(#version 300 es
precision mediump float;
uniform vec4 u_color;
out vec4 o_color;
void main() { o_color = u_color; })";

GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, 512, nullptr, log);
        LOGE("Shader-Fehler: %s", log);
    }
    return s;
}
GLuint buildProgram(const char* vs, const char* fs) {
    GLuint p = glCreateProgram();
    GLuint a = compile(GL_VERTEX_SHADER, vs), b = compile(GL_FRAGMENT_SHADER, fs);
    glAttachShader(p, a);
    glAttachShader(p, b);
    glLinkProgram(p);
    GLint ok = 0;  // ab 1.79 auch Verknüpfungsfehler melden
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetProgramInfoLog(p, 512, nullptr, log);
        LOGE("Programm-Fehler: %s", log);
    }
    glDeleteShader(a);
    glDeleteShader(b);
    return p;
}

// ---------- Typen ----------
// ab 1.65: je Höhenabschnitt (16 Blöcke) eigene Puffer mit eigenem Vertex Array Object. So lässt sich nach einer Änderung nur
// der betroffene Abschnitt ersetzen, und beim Zeichnen genügt je Abschnitt ein Bind und ein Zeichenaufruf.
struct GpuSec {
    GLuint vao = 0, vbo = 0, ibo = 0;
    GLsizei n = 0;      // Anzahl Indizes
    GLsizei nSolid = 0; // ab 1.96: die ersten nSolid Indizes zeigen nur ganz deckende Kacheln (ohne Alpha-Test zeichenbar)
    bool i16 = true;    // 16-Bit-Indizes (fast immer: ein Abschnitt hat weniger als 65536 Ecken)
};
// ab 1.96: je Atlaskachel 1, wenn sie durchsichtige Stellen hat (Laub, Glas, Pflanzen); aus den Atlaspixeln bestimmt.
// Vorbelegt mit 1 (sicher: alles mit Alpha-Test), bis der Atlas da ist.
static uint8_t g_tileCut[ATLAS_N * ATLAS_N];
static bool g_tileCutInit = [] { std::fill(std::begin(g_tileCut), std::end(g_tileCut), uint8_t(1)); return true; }();
inline void computeTileCut(const std::vector<uint8_t>& atlas) {
    for (int ty = 0; ty < ATLAS_N; ++ty)
        for (int tx = 0; tx < ATLAS_N; ++tx) {
            uint8_t cut = 0;
            for (int y = 0; y < TILE_PX && !cut; ++y)
                for (int x = 0; x < TILE_PX; ++x)
                    if (atlas[(size_t(ty * TILE_PX + y) * ATLAS_PX + size_t(tx * TILE_PX + x)) * 4 + 3] < 128) { cut = 1; break; }
            g_tileCut[ty * ATLAS_N + tx] = cut;
        }
}
struct GpuChunk {
    GpuSec s[Mesh::SECTIONS], w[Mesh::SECTIONS];  // undurchsichtig / Wasser (und Geleeblöcke)
    uint64_t secSeq[Mesh::SECTIONS] = {};         // Nummer des Meshes je Abschnitt (ältere Ergebnisse werden verworfen)
    uint64_t vis[Mesh::SECTIONS] = {};  // ab 1.64: Sichtgraph je Abschnitt (Verdeckungsprüfung)
    bool hasVis = false;
    GLsizei count = 0, wcount = 0;      // Summe der Indizes (0 = nichts zu zeichnen)
    uint64_t seq = 0;             // höchste hochgeladene Nummer
    double born = -1;             // ab 1.55: Zeit des ersten Hochladens (sanftes Einblenden)
    float realA = 0.f;            // ab 1.99 mit LOD: wie weit der echte Chunk das LOD ersetzt (0..1, Überblendung)
    bool skyFade = false;         // ab 2.00 mit LOD: ohne LOD dahinter wie früher aus der Himmelsfarbe einblenden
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

// ---------- Pixelschrift für das Menü: 5x7-Buchstaben (Großbuchstaben, Ziffern, ein paar Zeichen) ----------
struct GlyphDef { char c; const char* bits; };  // 35 Zeichen: 7 Zeilen zu je 5 Pixeln
const GlyphDef FONT[] = {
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

int64_t ckey(int cx, int cz) { return (int64_t(cx) << 32) | uint32_t(cz); }

// ---------- Spiel ----------
struct Game {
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
    struct USync { GLint a, b; GLenum type; };
    std::vector<USync> uSync;
    void initSolidProgram() {
        uSync.clear();
        std::string fs = WORLD_FS;
        const size_t at = fs.find("/*CUT*/"), end = fs.find("/*CUT_END*/");  // ab 1.99 Alpha-Test samt Überblendung
        if (at == std::string::npos || end == std::string::npos || end < at) { progSolid = 0; return; }
        fs.erase(at, end + 11 - at);
        progSolid = buildProgram(WORLD_VS, fs.c_str());
        GLint ok = 0;
        glGetProgramiv(progSolid, GL_LINK_STATUS, &ok);
        if (!ok) { glDeleteProgram(progSolid); progSolid = 0; return; }
        uSolidPosOff = glGetUniformLocation(progSolid, "u_posOff");
        uSolidFade = glGetUniformLocation(progSolid, "u_fade");
        uSolidPosScale = glGetUniformLocation(progSolid, "u_posScale");
        GLint cnt = 0;
        glGetProgramiv(progWorld, GL_ACTIVE_UNIFORMS, &cnt);
        for (GLint i = 0; i < cnt; ++i) {
            char name[96]; GLsizei len = 0; GLint size = 0; GLenum type = 0;
            glGetActiveUniform(progWorld, GLuint(i), sizeof name, &len, &size, &type, name);
            std::string base(name, size_t(len));
            if (base.size() > 3 && base.compare(base.size() - 3, 3, "[0]") == 0) base.resize(base.size() - 3);
            for (GLint k = 0; k < size; ++k) {
                const std::string nm = size > 1 ? base + "[" + std::to_string(k) + "]" : base;
                const GLint a = glGetUniformLocation(progWorld, nm.c_str()), b = glGetUniformLocation(progSolid, nm.c_str());
                if (a >= 0 && b >= 0) uSync.push_back(USync{a, b, type});
            }
        }
    }
    void syncSolidUniforms() {  // progSolid muss gerade benutzt werden
        GLfloat f[16]; GLint iv[4];
        for (const USync& u : uSync) {
            switch (u.type) {
                case GL_FLOAT: glGetUniformfv(progWorld, u.a, f); glUniform1fv(u.b, 1, f); break;
                case GL_FLOAT_VEC2: glGetUniformfv(progWorld, u.a, f); glUniform2fv(u.b, 1, f); break;
                case GL_FLOAT_VEC3: glGetUniformfv(progWorld, u.a, f); glUniform3fv(u.b, 1, f); break;
                case GL_FLOAT_VEC4: glGetUniformfv(progWorld, u.a, f); glUniform4fv(u.b, 1, f); break;
                case GL_FLOAT_MAT4: glGetUniformfv(progWorld, u.a, f); glUniformMatrix4fv(u.b, 1, GL_FALSE, f); break;
                case GL_INT: case GL_BOOL: case GL_SAMPLER_2D: glGetUniformiv(progWorld, u.a, iv); glUniform1i(u.b, iv[0]); break;
                default: break;
            }
        }
    }
    GLint uSkFwd = -1, uSkRight = -1, uSkUp = -1, uSkSun = -1, uSkHor = -1, uSkZen = -1, uSkGlow = -1, uSkGlowAmt = -1;
    // ab 2.04 Licht und Farbe (siehe WORLD_FS)
    GLint uSkGrade = -1, uSkGradeTint = -1, uSkVig = -1;
    GLint uSunL = -1, uSunStr = -1, uSunCol = -1, uShadeCol = -1, uWHor = -1, uWZen = -1, uWGlow = -1, uWSunDir = -1, uWGlowAmt = -1,
          uGrade = -1, uGradeTint = -1, uVig = -1;
    struct Look { float sunL[3], sunStr, sunCol[3], shadeCol[3], hor[3], zen[3], glow[3], sunDir[3], glowAmt, grade[4], tint[3], vig[4]; };
    Look frameLook{};
    // Werte für dieses Bild: Sonnen- bzw. Mondlicht, Himmelsfarben für den Nebel, Farbabstimmung, Vignette
    void computeLook(const daynight::State& ds) {
        Look L{};
        auto grey = [&](const float* c, float* o) {
            for (int i = 0; i < 3; ++i) o[i] = c[i];
            if (ashSky <= 0.001f) return;
            const float g = (0.30f * c[0] + 0.59f * c[1] + 0.11f * c[2]) * 0.82f;
            const float gc[3] = {g, g * 0.99f, g * 1.01f};
            for (int i = 0; i < 3; ++i) o[i] += (gc[i] - o[i]) * ashSky;
        };
        grey(ds.sky, L.hor); grey(ds.zenith, L.zen);
        for (int i = 0; i < 3; ++i) L.glow[i] = ds.glow[i];
        L.glowAmt = ds.glowAmt * (1.f - ashSky);
        daynight::sunDir(worldTime, L.sunDir);
        // Licht: die Sonne, nachts schwach der Mond (gegenüber); für die Schattierung leicht nach Süden geneigt, sonst
        // bekämen die Nord- und Südseiten nie etwas ab (die Bahn führt genau über den Spieler)
        const float e = L.sunDir[1];
        const float dayW = daynight::smooth01((e + 0.04f) / 0.14f), nightW = daynight::smooth01((-e - 0.04f) / 0.18f);
        const float warm = 1.f - daynight::smooth01((e - 0.06f) / 0.45f);
        float ld[3] = {L.sunDir[0], L.sunDir[1], L.sunDir[2] + 0.35f};
        if (nightW > dayW) { ld[0] = -ld[0]; ld[1] = -ld[1]; }
        const float ll = std::sqrt(ld[0] * ld[0] + ld[1] * ld[1] + ld[2] * ld[2]);
        for (int i = 0; i < 3; ++i) L.sunL[i] = ld[i] / ll;
        float str = dayW * (0.55f + 0.35f * warm) + nightW * 0.30f;
        str *= (1.f - 0.75f * wxHide) * (1.f - 0.6f * ashSky);
        if (sulfurView || lowPerf) str = 0.f;  // in der Schwefeltiefe keine Sonne; Sparmodus: aus
        L.sunStr = str;
        const float sunA[3] = {1.10f, 1.05f, 0.95f}, sunB[3] = {1.20f, 1.00f, 0.78f}, shA[3] = {0.87f, 0.91f, 1.00f}, shB[3] = {0.80f, 0.85f, 1.02f};
        for (int i = 0; i < 3; ++i) {
            if (nightW > dayW) { L.sunCol[i] = i == 2 ? 1.06f : 1.0f; L.shadeCol[i] = i == 2 ? 0.98f : 0.92f; }
            else { L.sunCol[i] = sunA[i] + (sunB[i] - sunA[i]) * warm; L.shadeCol[i] = shA[i] + (shB[i] - shA[i]) * warm; }
        }
        // Farbabstimmung: etwas mehr Kontrast und Sättigung; morgens und abends golden, nachts kühl, in Höhlen grauer
        const float cave = std::min(1.f, caveFogAmt * 1.4f);
        const float gold = ds.glowAmt * (1.f - wxHide) * (1.f - cave);
        const float cool = ds.night * (1.f - cave);
        L.tint[0] = 0.05f * gold - 0.04f * cool; L.tint[1] = 0.00f * gold - 0.015f * cool; L.tint[2] = -0.09f * gold + 0.05f * cool;
        L.grade[0] = 0.10f - 0.22f * cave;  // Sättigung
        L.grade[1] = 0.20f;                 // Kontrast
        L.grade[2] = lowPerf ? 0.f : 0.20f + 0.10f * cave;  // Vignette
        L.grade[3] = 1.f;                   // Nebel in Himmelsfarbe der Blickrichtung
        if (fboOn) { L.vig[0] = fboW * 0.5f; L.vig[1] = fboH * 0.5f; L.vig[2] = 2.f / float(std::max(1, fboW)); L.vig[3] = 2.f / float(std::max(1, fboH)); }
        else { L.vig[0] = insL + W * 0.5f; L.vig[1] = insB + H * 0.5f; L.vig[2] = 2.f / float(std::max(1, W)); L.vig[3] = 2.f / float(std::max(1, H)); }
        frameLook = L;
    }
    void applyLookWorld() {  // progWorld muss gerade benutzt werden
        const Look& L = frameLook;
        glUniform3fv(uSunL, 1, L.sunL); glUniform1f(uSunStr, L.sunStr); glUniform3fv(uSunCol, 1, L.sunCol); glUniform3fv(uShadeCol, 1, L.shadeCol);
        glUniform3fv(uWHor, 1, L.hor); glUniform3fv(uWZen, 1, L.zen); glUniform3fv(uWGlow, 1, L.glow); glUniform3fv(uWSunDir, 1, L.sunDir);
        glUniform1f(uWGlowAmt, L.glowAmt);
        glUniform4fv(uGrade, 1, L.grade); glUniform3fv(uGradeTint, 1, L.tint); glUniform4fv(uVig, 1, L.vig);
    }
    GLint uHand = -1, uTexAlpha = -1, uTexTint = -1, uTint = -1, uGhost = -1, uGamma = -1, uFade = -1, uNv = -1;
    GLint uTime = -1, uCaveFog = -1, uWaterFog = -1, uUnder = -1, uWater = -1, uEmit = -1, uEmitAll = -1, uCamOpen = -1, uCut = -1;  // ab 1.79
    GLint uFlowCells = -1;  // ab 1.80
    GLint uFlowCells2 = -1, uMistCell = -1;  // ab 1.81
    GLint uPosScale = -1, uPosOff = -1;  // ab 1.65
    GLint uMvp = -1, uCam = -1, uFog = -1, uSky = -1, uAmb = -1, uRes = -1, uColor = -1;
    GLint uTexW = -1, uTexU = -1, uUseTex = -1, uAlpha = -1, uLMvp = -1, uLColor = -1;
    GLint uDith = -1, uDLo = -1, uDHi = -1, uLodMaskOn = -1, uOrg = -1;  // ab 1.99 Überblendung
    static constexpr int LOD_NOISE_UNIT = 5, LOD_MASK_UNIT = 6;
    GLuint tex = 0;  // Textur-Atlas
    GLuint emitTex = 0;  // ab 1.79 Leuchtmaske zum Atlas (Einheit 1)
    GLuint progBlit = 0; GLint uBlitTex = -1;  // ab 1.79 Zwischenbild auf den Bildschirm

    World world{1337};
    // ab 1.85: die Schwefeltiefe ist eine eigene Welt. otherWorld ist die gerade nicht betretene Welt (ihre veränderten Chunks
    // bleiben im Speicher und werden mitgespeichert); ihre Tiere, Gegenstände am Boden und Ballons/Flöße warten in den Ablagen.
    // Die Koordinaten beider Welten überschneiden sich nicht (Schwefeltiefe bei x 36864 bis 65536, dort ist die Oberwelt zu Ende).
    World otherWorld{1337};
    std::unordered_map<int64_t, GpuChunk> gpu;
    // Hintergrund-Threads fürs Erzeugen und Meshen (siehe ChunkWorker.h)
    ChunkWorkers workers;
    uint32_t genEpoch = 1;                          // neue Welt = neue Epoche
    uint64_t meshSeq = 0;
    std::unordered_set<int64_t> pendingGen, pendingMesh, pendingEdit;  // Chunks, für die gerade ein Auftrag läuft
    // ab 1.73: fertige Meshes nach einer Änderung durch den Spieler werden zurückgehalten, bis alle Aufträge dieser Änderung fertig sind
    // (Block an einer Chunk-Grenze: beide Chunks erscheinen im selben Bild, sonst sah man kurz durch die Lücke ins Leere)
    std::vector<MeshResult> heldEdits;
    std::unordered_set<int64_t> editChunks;  // ab 1.80: Chunks der letzten Spieler-Änderungen (siehe stream)
    double editChunksT = -10.0;
    double heldEditsT = 0.0;
    std::vector<std::array<int, 3>> respawnCores;   // gesetzte Respawnkerne (im Spielstand gespeichert)
    GraveMap graves;                                // Grabsteine mit Inhalt (im Spielstand gespeichert)
    std::array<int, 3> lastDeath{0, -1, 0};          // ab 1.62: Grab des letzten Todes (y < 0: keins); auf der Karte markiert
    std::array<int, 3> graveKey{};                  // geöffneter Grabstein
    std::vector<std::pair<int, int>> offsets;  // Chunk-Offsets, nah -> fern
    Mesh scratch;

    V3 pos{8.5f, 60.f, 8.5f};
    float vy = 0, yaw = 0, pitch = 0;
    bool onGround = false;
    float moveX = 0, moveY = 0;
    bool jumpHeld = false;
    Touch touches[8];
    int selected = 0;  // gewählter Hotbar-Platz
    double lastT = 0, lastSaveT = 0;
    bool needsSave = false;  // Welt wurde verändert

    Inventory inv;
    bool invOpen = false;
    float invX = 0, invY = 0;       // Fingerposition (für den Stapel in der Hand)
    std::vector<Particle> particles;
    std::vector<Vertex> pv;         // Scratch: Partikel-Quads
    uint32_t rng = 2463534242u;
    int mbx = 0, mby = 0, mbz = 0;  // Block, der gerade abgebaut wird
    bool mbValid = false;
    float mbProg = 0, mbTime = 1, mbPartT = 0;  // Fortschritt (0..1) / Abbauzeit / Takt der Mining-Partikel
    int screenMode = 0;                     // 0 Inventar, 1 Werkbank (3x3), 2 Ofen
    std::array<int, 3> furnaceKey{};         // Block des geöffneten Ofens
    FurnaceMap furnaces;                     // Inhalt aller Öfen
    FurnaceMap polymers;                     // ab 1.73: Inhalt aller Polymerisatoren (Felder wie beim Ofen)
    std::array<int, 3> polyKey{};            // ab 1.73: Block des geöffneten Polymerisators
    bool polyOpen = false;                   // ab 1.73: Bildschirm 2 zeigt gerade einen Polymerisator
    FurnaceMap crushers;                     // ab 1.76: Inhalt aller Zerkleinerer (Felder wie beim Ofen)
    std::array<int, 3> crushKey{};
    bool crushOpen = false;                  // ab 1.76: Bildschirm 2 zeigt gerade einen Zerkleinerer
    Furnace& curFurnace() { return polyOpen ? polymers[polyKey] : (crushOpen ? crushers[crushKey] : furnaces[furnaceKey]); }
    ChestMap chests;                         // Inhalt aller Truhen
    float recBarX = 0, recBarY = 0, recBarW = 0, recBarH = 0;  // Fortschrittsbalken im Recycler-Bildschirm
    RecyclerMap recyclers;                   // ab 1.38: Inhalt aller Recycler
    std::array<int, 3> recyclerKey{};
    std::array<int, 3> chestKey{};           // Block der geöffneten Truhe
    // ab 1.54 Phantomtruhe: alle Phantomtruhen einer Welt teilen sich diesen einen Inhalt. Er bleibt erhalten, auch wenn keine
    // Phantomtruhe mehr steht, und ist mit der nächsten gesetzten wieder erreichbar.
    Chest phantomChest;
    bool phantomOpen = false;                // der Truhen-Bildschirm zeigt gerade die Phantomtruhe
    Chest& openChest() { return phantomOpen ? phantomChest : chests[chestKey]; }
    // Pfeile "alles hinein" / "alles heraus": Rucksack bzw. (ab 1.55) geöffnete Truhe; die Hotbar bleibt, wie sie ist
    // ab 1.58: Inhalt der offenen Truhe sortieren (Reihenfolge wie im Rezeptbuch, danach Blöcke, Rohstoffe, Essen) und
    // gleiche Stapel zusammenlegen
    void sortChest() { if (screenMode == 3) sortRange(openChest().slots, CHEST_SLOTS); }
    // ab 1.80 Schnellstapeln: alles aus Inventar (ohne Hotbar) und Rucksack, was es in der Truhe schon gibt (gleiche Sorte),
    // kommt hinein: erst auf die passenden Stapel, dann auf freie Plätze. Ergebnis: Anzahl verschobener Stücke
    int quickStack() {
        if (screenMode != 3) return 0;
        Stack* cs = openChest().slots;
        std::vector<std::pair<uint8_t, uint16_t>> kinds;
        for (int j = 0; j < CHEST_SLOTS; ++j) if (!cs[j].empty()) kinds.push_back({cs[j].type, cs[j].dmg});
        int moved = 0;
        auto from = [&](Stack* sl, int n) {
            for (int i = 0; i < n; ++i) {
                Stack& st = sl[i];
                if (st.empty() || std::find(kinds.begin(), kinds.end(), std::make_pair(st.type, st.dmg)) == kinds.end()) continue;
                if (sl >= inv.slots && sl < inv.slots + INV_SLOTS && inv.fav[(sl - inv.slots) + i]) continue;  // ab 1.95 Favoriten bleiben
                const int before = st.count;
                Inventory::moveAll(&st, 1, cs, CHEST_SLOTS);
                moved += before - (st.empty() ? 0 : int(st.count));
            }
        };
        from(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N);
        if (inv.hasBag()) from(inv.bag, Inventory::BAG_SLOTS);
        if (moved) needsSave = true;
        return moved;
    }
    // ab 1.67 ebenso das Inventar (ohne Schnellleiste) und den Rucksack
    void sortInventory() { sortRange(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, inv.fav + HOTBAR_N); }  // ab 1.95 Favoriten bleiben an ihrem Platz
    void sortBag() { sortRange(inv.bag, Inventory::BAG_SLOTS); }
    void sortRange(Stack* sl, int n, const bool* keep = nullptr) {
        std::vector<Stack> items;
        for (int i = 0; i < n; ++i) if (!sl[i].empty() && !(keep && keep[i])) items.push_back(sl[i]);
        std::vector<Stack> merged;
        for (const Stack& st : items) {
            int left = st.count;
            if (stackMax(st.type, st.dmg) > 1)
                for (Stack& m : merged) {
                    if (left == 0) break;
                    if (m.type != st.type || m.dmg != st.dmg || m.count >= stackMax(m.type, m.dmg)) continue;
                    const int k = std::min(left, stackMax(m.type, m.dmg) - int(m.count));
                    m.count = uint8_t(m.count + k); left -= k;
                }
            if (left > 0) { Stack r = st; r.count = uint8_t(left); merged.push_back(r); }
        }
        std::stable_sort(merged.begin(), merged.end(), [](const Stack& a, const Stack& b) {
            const bool va = a.type == PLASTIC || a.type == FURNITURE || a.type == WOOD_DOOR || a.type == BALLOON;  // ab 1.75 Sorten nach dmg
            const bool vb = b.type == PLASTIC || b.type == FURNITURE || b.type == WOOD_DOOR || b.type == BALLOON;
            const int ka = bookSortKey(a.type, va ? a.dmg : 0), kb = bookSortKey(b.type, vb ? b.dmg : 0);
            if (ka != kb) return ka < kb;
            if (a.type != b.type) return a.type < b.type;
            return a.count > b.count;
        });
        size_t k = 0;
        for (int i = 0; i < n; ++i) { if (keep && keep[i] && !sl[i].empty()) continue; sl[i] = k < merged.size() ? merged[k++] : Stack(); }
        needsSave = true;
    }
    void allIn() { if (screenMode == 3) Inventory::moveAll(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, openChest().slots, CHEST_SLOTS, inv.fav + HOTBAR_N); else inv.allToBag(); }  // ab 1.95 ohne Favoriten
    // ab 1.95 Favoriten: Sternknopf schaltet den Favoritenmodus; dann setzt bzw. entfernt Antippen eines Inventarplatzes den Stern.
    // Der Stern wandert beim Ziehen mit dem Stapel mit (heldFav) und verschwindet, wenn der Platz leer wird.
    bool favMode = false, heldFav = false;
    int invIndex(const Stack* p) const { return p >= inv.slots && p < inv.slots + INV_SLOTS ? int(p - inv.slots) : -1; }
    bool takeFav(const Stack* p) { const int i = invIndex(p); if (i < 0) return false; const bool f = inv.fav[i]; inv.fav[i] = false; return f; }
    bool toggleFav(Stack* p) {
        const int i = invIndex(p);
        if (i < 0 || p->empty()) return false;
        inv.fav[i] = !inv.fav[i];
        needsSave = true;
        return true;
    }
    // Stapel aus der Hand auf einen Platz legen (wie inv.tapStack) und den Stern mitnehmen bzw. tauschen
    void placeHeld(Stack& target) {
        const int ti = invIndex(&target);
        const bool tf = ti >= 0 && inv.fav[ti];
        const Stack before = target, held0 = inv.held;
        inv.tapStack(target);
        const bool swapped = !before.empty() && !inv.held.empty() && inv.held.type == before.type && inv.held.dmg == before.dmg && inv.held.count == before.count &&
                             target.type == held0.type && target.dmg == held0.dmg;
        if (ti >= 0) {
            if (swapped) { inv.fav[ti] = heldFav; heldFav = tf; }
            else inv.fav[ti] = !target.empty() && (tf || heldFav);
        } else if (swapped) heldFav = false;
        if (inv.held.empty()) heldFav = false;
    }
    void allOut() { if (screenMode == 3) Inventory::moveAll(openChest().slots, CHEST_SLOTS, inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N); else inv.allFromBag(); }
    int bookReturn = 0, bookPage = 0, bookSel = -1;  // Rezeptbuch: Rücksprung-Bildschirm, Seite, gewähltes Rezept
    int bookQty = 1;                                  // so oft soll das gewählte Rezept hergestellt werden (jedes weitere Antippen +1)
    bool bookOnlyCraftable = true;                    // Rezeptbuch zeigt zunächst nur, was mit dem aktuellen Inventar baubar ist
    // ab 1.74 Lieblingsrezepte (Stern): stehen in jeder Liste oben; gespeichert in options.cfg (Ergebnis << 16 | dmg)
    std::vector<uint32_t> bookFavs;
    static uint32_t favKey(const Recipe& r) { return (uint32_t(r.out) << 16) | r.outDmg; }
    bool isFav(const Recipe& r) const { return std::find(bookFavs.begin(), bookFavs.end(), favKey(r)) != bookFavs.end(); }
    void toggleFav(const Recipe& r) {
        auto it = std::find(bookFavs.begin(), bookFavs.end(), favKey(r));
        if (it != bookFavs.end()) bookFavs.erase(it); else bookFavs.push_back(favKey(r));
        saveOptions();
    }
    std::vector<UiSlot> uiSlots;
    double lastTapT = 0;                     // Doppeltipp im Inventar (Einsammeln)
    int lastTapSlot = -1;
    Stack* handOrigin = nullptr;             // Platz, aus dem der Stapel in der Hand stammt (Rückweg beim Loslassen im Leeren)

    SoundSystem sfx;                         // Soundeffekte
    AAudioStream* astream = nullptr;
    bool soundOn = true;
    float stepDist = 0, mbHitT = 0;          // Schrittweg / Takt der Abbau-Schläge
    bool wasInWater = false;
    float dryT = 10.f;  // ab 1.47: Sekunden seit dem letzten Wasserkontakt
    float arrowX = 0, arrowY = 0, arrowW = 0, flameX = 0, flameY = 0, flameS = 0;  // Pfeil/Flamme des Bildschirms

    // Startmenü, Weltplätze (bis zu 3, jede mit eigenem zufälligem Seed)
    // ab 1.68: MENU ist das Hauptmenü (Welten, Optionen, Statistiken, Handbuch, Spiel verlassen); WORLDS die Weltenauswahl
    enum class Mode { MENU, LOADING, PLAY, OPTIONS, CREATE, STATS, WORLDS, HANDBOOK, SKINS, MULTI };  // MULTI ab 2.03  // SKINS ab 1.74  // STATS ab 1.60  // CREATE: neue Welt bzw. Einstellungen einer Welt
    Mode mode = Mode::MENU;
    static constexpr int NUM_WORLDS = 3;      // ab 1.69 wieder drei Welten (1.68: fünf)
    int curSlot = -1;                         // aktuell gespielte Welt (0..NUM_WORLDS-1)
    struct SlotInfo { bool exists = false; uint32_t seed = 0; std::string name; };  // name ab 1.68 (leer = "WELT n")
    SlotInfo slotInfo[NUM_WORLDS];
    int armedSlot = -1;                       // Welt, deren Löschen gerade bestätigt werden muss
    double armedT = 0;
    World::SpawnSearch spawnSearch;           // Suche nach dem Startpunkt einer neuen Welt (über mehrere Frames)
    int loadStage = 0;                        // 0 Startpunkt suchen, 1 Umgebung erzeugen
    std::vector<std::pair<int, int>> preload;
    size_t preloadIdx = 0;

    // Tag und Nacht, Laubzerfall, Setzlinge, Gegenstände am Boden, Kamera
    float worldTime = 120.f;                  // Sekunde im 25-Minuten-Zyklus (0 = Sonnenaufgang)
    double clockT = 0;                        // Spielzeit in Sekunden (läuft nur im Spiel)
    struct LeafTask { double due; int x, y, z; bool operator>(const LeafTask& o) const { return due > o.due; } };
    std::priority_queue<LeafTask, std::vector<LeafTask>, std::greater<LeafTask>> leafQ;  // Laub, das bald verschwindet
    std::unordered_set<uint64_t> leafQueued;
    // Tiere (Mobs.h): alle gespeichert; nur in der Nähe des Spielers bewegt und gezeichnet
    std::vector<Mob> mobs;
    // ab 1.61: Heißluftballons (gespeichert), der Ballon, in dem der Spieler sitzt (-1 = keiner), Höhensteuerung (+1 hoch, -1 runter)
    std::vector<Balloon> balloons;
    std::vector<Mob> otherMobs;          // ab 1.85 Tiere der anderen Welt
    std::vector<Balloon> otherBalloons;  // ab 1.85 Ballons und Flöße der anderen Welt
    bool ridingRaft() const { return riding >= 0 && riding < int(balloons.size()) && balloons[size_t(riding)].isRaft(); }  // ab 1.74
    int camMode = 0;  // ab 1.61 Außenperspektive (Knopf neben dem Inventar-Knopf); ab 1.62: 0 Ich-Sicht, 1 von hinten, 2 von vorn
    bool thirdPersonOn() const { return camMode != 0; }
    int riding = -1;
    bool seated = false; int seatX = 0, seatY = 0, seatZ = 0;  // ab 1.69: sitzt auf einem Stuhl, Hocker, einer Bank oder Couch
    int sawKind = FK_CHAIR, sawWood = 0;                       // ab 1.69: im Sägetisch gewähltes Möbel
    float balVert = 0.f;
    int balBreak = -1;     // Ballon, der gerade abgebaut wird
    float balProg = 0.f;
    // ab 1.61: geschossene kleine Steine der Steinschleuder
    struct Pebble { float x, y, z, vx, vy, vz, life; };
    std::vector<Pebble> pebbles;
    double lastShotT = -10.0;
    float eagleSpawnT = 0.f;
    std::unordered_set<int64_t> spawnedChunks;  // Chunks, die ihre Tiere schon bekommen haben (beim ersten Laden)
    float mobSpawnT = 0.f;
    uint32_t mobRng = 0x9E3779B9u;
    float mrnd() { mobRng ^= mobRng << 13; mobRng ^= mobRng >> 17; mobRng ^= mobRng << 5; return float(mobRng & 0xFFFFFF) / 16777216.f; }
    std::unordered_set<int64_t> leafScanned;  // geänderte Chunks, die schon auf verwaistes Laub geprüft wurden
    double lastLeafSnd = 0;
    float grassT = 0.f;                       // Takt fürs Graswachstum
    struct Sapling { int x, y, z; float remaining; };  // gepflanzter Setzling, Restzeit bis zum Baum in Sekunden
    std::vector<Sapling> saplings;
    struct ItemDrop { V3 p, v; uint8_t type; float age, phase; uint8_t count = 1; uint16_t dmg = 0; V3 pp{0, 0, 0}; bool hasPrev = false; };  // Gegenstand am Boden (pp: Lage vor dem letzten Takt)
    std::vector<ItemDrop> drops;
    std::vector<ItemDrop> otherDrops;  // ab 1.85 Gegenstände am Boden der anderen Welt
    std::vector<V3> stars;
    float bobPhase = 0, bobAmp = 0, landDip = 0;  // Kamerawippen beim Laufen, Dämpfung nach dem Landen
    // Leben: 20 Punkte = 10 Herzen. Schaden durch Fallen (ab 4 Blöcken) und Lava (plus Nachbrennen), Rüstung fängt einen Teil ab.
    static constexpr float MAX_HP = 20.f * HP_SCALE;  // ab 1.69 200 Lebenspunkte (gleich viele Treffer wie vorher bei 20)
    float hp = MAX_HP;
    float frameMvp[16] = {0};  // ab 1.67: Welt -> Bildschirm (Schadenszahlen, Wegpunkte)
    // ab 1.82 Bezugspunkt der Welt beim Zeichnen (ganzzahlig, nahe der Kamera): alles wird relativ dazu gerechnet, damit es auch
    // weit vom Ursprung (Schwefeltiefe bei x um 49000) genau bleibt (sonst flimmern die Abbau-Risse und die Zielmarkierung)
    float rOrg[3] = {0.f, 0.f, 0.f};
    void posOffWorld() { glUniform3f(uPosOff, -rOrg[0], 0.f, -rOrg[2]); }
    // ab 1.67: Bewegung mit Blitzkette (Doppelsprung) und Voltaritrüstung (Gleiten)
    bool jumpPrev = false, airJumpUsed = false, gliding = false;
    static constexpr float GLIDE_SINK = 2.0f, GLIDE_SPEED = 6.0f;  // Sinken und Vorwärtsfahrt beim Gleiten (Blöcke/s)
    // ab 1.67: Mana (für die Zauberstäbe), 20 Punkte, 1 Punkt je Sekunde zurück
    static constexpr float MANA_MAX = 20.f * HP_SCALE, MANA_REGEN = 1.f * HP_SCALE, WAND_MANA = 5.f * HP_SCALE, WAND_CD = 1.f, WAND_RANGE = 16.f, WAND_DMG = 7.f;  // ab 1.69 Mana zehnfach (200, 10/s, 50 je Zauber); WAND_DMG in alten Einheiten (hitMob rechnet um)
    static constexpr float NIGHT_VISION_S = 240.f;  // ab 1.75: ein violetter Pilz gibt 4 Minuten Nachtsicht
    float mana = MANA_MAX;
    float wandCd[4] = {0.f, 0.f, 0.f, 0.f};  // Abklingzeit je Stab (Feuer, Frost, Blitz, ab 1.87 Schwefel)
    // ab 1.60: Statistiken über alle Welten
    GameStats stats;
    float statPX = 0, statPZ = 0;
    bool statPrevOk = false;
    std::string statsPath() const { return dataDir() + "/stats.dat"; }
    void saveStats() { stats.save(statsPath()); }
    void loadStats() { stats.load(statsPath()); }
    float fallPeak = 0.f;                     // höchster Punkt seit dem letzten Bodenkontakt
    // ab 1.63 Geleeblock: Rückprall mit 60 % der Aufprallgeschwindigkeit (Höhe je Hüpfer etwa ein Drittel); unter 4,5 Blöcken/s bleibt man stehen (etwa 3 Hüpfer)
    static constexpr float JELLY_BOUNCE = 0.6f, JELLY_MIN_BOUNCE = 4.5f;
    float jellyBounceV = 0.f;
    bool onJellyBlock() const {  // steht der Spieler (irgendwo unter seinen Füßen) auf einem Geleeblock?
        const int y = (int)std::floor(pos.y - 0.05f);
        for (int k = 0; k < 5; ++k) {
            static const float O[5][2] = {{0, 0}, {-0.29f, -0.29f}, {0.29f, -0.29f}, {-0.29f, 0.29f}, {0.29f, 0.29f}};
            if (world.get((int)std::floor(pos.x + O[k][0]), y, (int)std::floor(pos.z + O[k][1])) == JELLY_BLOCK) return true;
        }
        return false;
    }
    float lavaDmgT = 0.f, burnT = 0.f, burnTickT = 0.f, regenT = 0.f, hurtFlash = 0.f;
    // Luft unter Wasser (ab 1.31): 10 s, dann 1 Herz pro Sekunde (ab 1.52 hilft nur die volle Azurit- oder Schattenrüstung). Über Wasser füllt sie sich in 2 s wieder.
    static constexpr float AIR_MAX = 10.f;
    float air = AIR_MAX, drownT = 0.f;
    double lastHurtT = -100.0;
    bool dead = false;
    // Angeln (ab 1.36): Schwimmer im Wasser, nach 5-10 s beißt etwas an
    bool fishing = false;
    V3 bobber{0.f, 0.f, 0.f};
    double fishCatchAt = 0.0, fishCastT = 0.0;
    int fishSlot = -1;
    bool spawnKnown = false;                  // Startpunkt der Welt (zum Wiederbeleben)
    float spawnX = 8.5f, spawnY = 70.f, spawnZ = 8.5f;
    float frand() {
        rng = rng * 1664525u + 1013904223u;
        return float(rng >> 8) / float(1u << 24);
    }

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
    } pad;
    static constexpr int PAD_TOUCH_ID = 1000;
    bool padPressed(int b) const { return pad.down[b] && !pad.prev[b]; }
    bool padReleased(int b) const { return !pad.down[b] && pad.prev[b]; }
    bool padRecent() const { return now() - pad.lastInput < 20.0; }
    bool padCursorMode() const { return mode == Mode::MENU || mode == Mode::OPTIONS || mode == Mode::STATS || mode == Mode::SKINS || mode == Mode::CREATE || mode == Mode::WORLDS || mode == Mode::MULTI || mode == Mode::HANDBOOK || (mode == Mode::PLAY && invOpen); }
    static float padDead(float v, float dz = 0.18f) {  // Totzone, danach wieder auf 0..1 gestreckt
        const float a = std::fabs(v);
        if (a < dz) return 0.f;
        return (v < 0 ? -1.f : 1.f) * (a - dz) / (1.f - dz);
    }
    void padKey(int code, bool isDown) {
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
    void padAxes(float lx, float ly, float rx, float ry, float lt, float rt, float hx, float hy) {
        pad.lx = lx; pad.ly = ly; pad.rx = rx; pad.ry = ry; pad.lt = lt; pad.rt = rt; pad.hx = hx; pad.hy = hy;
        if (std::fabs(lx) > 0.3f || std::fabs(ly) > 0.3f || std::fabs(rx) > 0.3f || std::fabs(ry) > 0.3f || lt > 0.3f || rt > 0.3f ||
            hx != 0.f || hy != 0.f)
            pad.lastInput = now();
    }
    // Einmal pro Bild: Tasten und Achsen zusammenführen, Menüs/Inventar per Zeiger bedienen
    void padFrame(float dt) {
        std::copy(pad.down, pad.down + PB_COUNT, pad.prev);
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
    int padNavDir() {
        int dir = -1;
        if (padPressed(PB_RIGHT)) dir = 0; else if (padPressed(PB_LEFT)) dir = 1;
        else if (padPressed(PB_DOWN)) dir = 2; else if (padPressed(PB_UP)) dir = 3;
        const float lx = padDead(pad.lx, 0.45f), ly = padDead(pad.ly, 0.45f);
        int sdir = -1;
        if (std::fabs(lx) > std::fabs(ly)) { if (lx > 0) sdir = 0; else if (lx < 0) sdir = 1; }
        else { if (ly > 0) sdir = 2; else if (ly < 0) sdir = 3; }
        if (dir < 0 && sdir >= 0) {
            if (sdir != pad.navDir) { dir = sdir; pad.nextNav = now() + 0.28; }
            else if (now() >= pad.nextNav) { dir = sdir; pad.nextNav = now() + 0.12; }
        }
        pad.navDir = sdir;
        return dir;
    }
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
            const float across = (dir < 2) ? std::fabs(dy) : std::fabs(dx);
            if (along < cs * 0.3f) continue;
            const float score = along + across * 2.5f;
            if (score < best) { best = score; bi = i; }
        }
        return bi;
    }
    // ----- Knöpfe in Menüs (ab 1.38): Rechteck und die Stelle, die "angetippt" wird -----
    struct PadT { float x, y, w, h, tx, ty; };
    void padTargets(std::vector<PadT>& T) {
        T.clear();
        auto add = [&](float x, float y, float w, float h) { T.push_back({x, y, w, h, x + w * 0.5f, y + h * 0.5f}); };
        float ax, ay, as;
        backArrowRect(ax, ay, as);
        if (mode == Mode::MENU) {  // ab 1.68 Hauptmenü
            for (int i = 0; i < MAIN_BTNS; ++i) { float bx, by, bw, bh; mainBtnRect(i, bx, by, bw, bh); add(bx, by, bw, bh); }
        } else if (mode == Mode::MULTI) {  // ab 2.03
            if (kbOpen) { for (const Key& k : keyboardKeys()) add(k.x, k.y, k.w, k.h); return; }
            add(ax, ay, as, as);
            const MpGeo g = mpGeo();
            if (mpMenuPick) { for (int i = 0; i < NUM_WORLDS; ++i) add(g.x, g.b1Y + H * 0.03f + float(i) * (g.bh + H * 0.02f), g.w, g.bh); }
            else {
                add(g.x, g.b1Y, g.w, g.bh); add(g.x, g.b2Y, g.w, g.bh); add(g.x, g.b3Y, g.w, g.bh);
                for (int i = 0; i < int(mpFound.size()) && i < g.rows; ++i) add(g.x, g.listY + float(i) * (g.rowH + H * 0.012f), g.w, g.rowH);
            }
        } else if (mode == Mode::WORLDS) {
            add(ax, ay, as, as);
            const MenuGeo m = menuGeo();
            for (int i = 0; i < NUM_WORLDS; ++i) {
                const float x0 = cardX(m, i);
                T.push_back({x0, m.y0, m.cw, m.ch, x0 + m.cw * 0.4f, m.y0 + m.ch * 0.65f});  // Welt-Karte (nicht auf Kreuz/Zahnrad)
                if (slotInfo[i].exists) {
                    float dx, dy, gx, gy;
                    deleteRect(m, i, dx, dy);
                    gearRect(m, i, gx, gy);
                    add(dx, dy, m.ds, m.ds);
                    add(gx, gy, m.ds, m.ds);
                }
            }
        } else if (mode == Mode::STATS) {
            add(ax, ay, as, as);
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
            for (int i = 0; i < OPT_SLIDERS; ++i) {
                if (!g.sVis[i]) continue;
                float tx, tw, ty;
                optTrack(g, i, tx, tw, ty);
                add(g.x0, ty, g.btn, g.btn);                    // [-]
                add(g.x0 + g.w - g.btn, ty, g.btn, g.btn);      // [+]
            }
            for (int i = 0; i < OPT_TOGGLES; ++i) if (g.tVis[i]) add(g.togX[i], g.togYs[i], g.togW, g.togH);
        } else if (mode == Mode::CREATE) {
            if (seedPad) {  // Ziffernblock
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
    std::vector<PadT> padT;
    void padFocus() {
        const int ctx = int(mode) * 16 + (invOpen ? screenMode : 15);
        if (ctx != pad.fctx) { pad.fctx = ctx; pad.fsel = -1; }
        if (mode == Mode::PLAY && invOpen && screenMode == 4) {  // Rezeptbuch: LB/RB blättern, Y schließt das Inventar
            if (padPressed(PB_LB)) { bookPage = std::max(0, bookPage - 1); sfx.playFx(FX_CLICK, 0.4f); }
            if (padPressed(PB_RB)) { bookPage = std::min(bookPages() - 1, bookPage + 1); sfx.playFx(FX_CLICK, 0.4f); }
            if (padPressed(PB_Y)) { closeInventory(); return; }
        }
        padTargets(padT);
        const int n = int(padT.size());
        if (n == 0) { if (padPressed(PB_B)) onBack(); return; }
        if (pad.fsel < 0 || pad.fsel >= n) pad.fsel = 0;
        const int dir = padNavDir();
        if (dir >= 0) {
            const int bi = padStep(pad.fsel, n, dir, [&](int i, float& x, float& y, float& w, float& h) {
                x = padT[i].x; y = padT[i].y; w = padT[i].w; h = padT[i].h; return true; });
            if (bi >= 0) { pad.fsel = bi; sfx.playFx(FX_CLICK, 0.25f); }
        }
        if (padPressed(PB_A)) {
            const PadT t = padT[pad.fsel];
            if (mode == Mode::MENU) menuTap(t.tx, t.ty);
            else if (mode == Mode::WORLDS) worldsTap(t.tx, t.ty);
            else if (mode == Mode::MULTI) multiTap(t.tx, t.ty);
            else if (mode == Mode::HANDBOOK) handbookTap(t.tx, t.ty);
            else if (mode == Mode::OPTIONS) optionsTap(t.tx, t.ty);
            else if (mode == Mode::STATS) statsTap(t.tx, t.ty);
            else if (mode == Mode::SKINS) { skinTouch(t.tx, t.ty, true); skinStroke = false; }  // ab 1.74
            else if (mode == Mode::CREATE) createTap(t.tx, t.ty);
            else if (mode == Mode::PLAY && invOpen && screenMode == 4) bookTap(t.tx, t.ty);
            else if (mode == Mode::PLAY && invOpen && screenMode == 9) sawTap(t.tx, t.ty);  // ab 1.69
            optDrag = -1;
            return;
        }
        if (padPressed(PB_B)) onBack();  // zurück: Buch -> Inventar; Optionen/Welt-Einstellungen -> Menü
    }
    void drawPadFocus() {  // gelber Rahmen um den gewählten Knopf
        if (!padRecent() || !padCursorMode() || padSlotNav()) return;
        if (pad.fsel < 0 || pad.fsel >= int(padT.size())) return;
        const PadT& t = padT[pad.fsel];
        const float b = std::max(3.f, H * 0.007f), o = b * 0.6f;
        const float x = t.x - o - b, y = t.y - o - b, w = t.w + 2 * (o + b), h = t.h + 2 * (o + b);
        rect(x, y, w, b, 1.f, 0.88f, 0.2f, 1.f);
        rect(x, y + h - b, w, b, 1.f, 0.88f, 0.2f, 1.f);
        rect(x, y, b, h, 1.f, 0.88f, 0.2f, 1.f);
        rect(x + w - b, y, b, h, 1.f, 0.88f, 0.2f, 1.f);
    }
    // Spielsteuerung per Controller (im update, nach den Touch-Eingaben)
    void padPlay(float dt, bool& breakHeld) {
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
        else if (seated) { if (padPressed(PB_A)) standUp(); }  // ab 1.69: A steht auf
        else if (pad.down[PB_A]) jumpHeld = true;
        // ab 1.38: RT greift Tiere im Visier an (gehalten alle 0,5 s), sonst baut RT ab; LT setzt nur noch
        if (padPressed(PB_RT)) pad.rtAttack = false;
        if (pad.down[PB_RT]) {
            if (tryAttack()) pad.rtAttack = true;
            else if (!pad.rtAttack) breakHeld = true;
        } else pad.rtAttack = false;
        if (padPressed(PB_LT) || (pad.down[PB_LT] && now() >= pad.nextPlace && !holdingRod())) {  // setzen; gehalten wiederholt es sich (Angel nur einzeln)
            doPlace(false);
            pad.nextPlace = now() + (padPressed(PB_LT) ? 0.35 : 0.25);
        }
        if (padPressed(PB_LB) || padPressed(PB_LEFT)) selected = (selected + SLOTS - 1) % SLOTS;
        if (padPressed(PB_RB) || padPressed(PB_RIGHT)) selected = (selected + 1) % SLOTS;
        if (padPressed(PB_Y)) { sfx.playFx(FX_CLICK, 0.5f); openInventory(); pad.cx = W * 0.5f; pad.cy = H * 0.5f; }
        if (padPressed(PB_START)) goMenuSoon();
    }
    // ----- Inventar per Controller: linker Stick oder Steuerkreuz springt von Feld zu Feld -----
    // A: Stapel aufnehmen bzw. den Stapel in der Hand hier ablegen (zusammenführen/tauschen); nur A legt ab.
    // X: halben Stapel aufnehmen bzw. ein einzelnes Stück aus der Hand hier ablegen. Ergebnis-/Ausgabefeld: herstellen bzw. entnehmen.
    // Mülleimer: Stapel in der Hand löschen. Buch-Knopf: Rezeptbuch (dort wieder mit Zeiger).
    bool padSlotNav() const { return mode == Mode::PLAY && invOpen && !mapOpen && screenMode != 4 && screenMode != 9 && padRecent(); }
    static bool padSelectable(const UiSlot& u) { return (u.kind >= 0 && u.kind <= 4) || (u.kind >= 6 && u.kind <= 16); }
    void padInventory() {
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
        // ab 1.39: hinter den Plätzen gibt es ein weiteres Ziel, den MENU-Knopf oben links (Index n)
        const bool onMenu = pad.sel == n;
        if (!onMenu && (pad.sel < 0 || pad.sel >= n || !padSelectable(uiSlots[pad.sel]))) {  // Start: gewählter Hotbar-Platz
            pad.sel = 0;
            for (int i = 0; i < n; ++i)
                if (uiSlots[i].st == &inv.slots[std::max(0, std::min(SLOTS - 1, selected))]) { pad.sel = i; break; }
        }
        const int dir = padNavDir();
        if (dir >= 0) {
            const int bi = padStep(pad.sel, n + 1, dir, [&](int i, float& x, float& y, float& w, float& h) {
                if (i == n) { menuBtnRect(x, y, w, h); return true; }
                const UiSlot& u = uiSlots[i]; x = u.x; y = u.y; w = h = u.s; return padSelectable(u); });
            if (bi >= 0) { pad.sel = bi; sfx.playFx(FX_CLICK, 0.25f); }
        }
        if (pad.sel == n) {  // MENU-Knopf: A speichert und geht ins Startmenü
            if (padPressed(PB_A)) { sfx.playFx(FX_CLICK, 0.5f); pad.sel = -1; goMenu(); return; }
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
    Stack* equipSlotFor(const Stack& st) {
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
    bool quickEquip(Stack* st) {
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
    int transferTo(Stack& src, const std::vector<Stack*>& dst) {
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
    std::vector<Stack*> invRange(int from, int to) { std::vector<Stack*> v; for (int i = from; i < to; ++i) v.push_back(&inv.slots[i]); return v; }
    // Zielplätze im geöffneten Behälter für diesen Stapel (leer = passt dort nicht hinein)
    std::vector<Stack*> containerTargets(const Stack& st) {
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
    bool containerScreen() const { return screenMode == 2 || screenMode == 3 || screenMode == 6 || screenMode == 7 || screenMode == 8; }
    bool padQuickMove(int idx) {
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
    void padSlotAction(int idx, bool alt) {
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
    void drawPadSlotSelection() {
        if (!padSlotNav() || pad.sel < 0 || pad.sel > int(uiSlots.size())) return;
        float ux, uy, uw, uh;
        const bool xf = uiXfOn;
        if (pad.sel == int(uiSlots.size())) { menuBtnRect(ux, uy, uw, uh); uiXfOn = false; }  // MENU-Knopf (nicht im Bedienfeld, ab 1.92 ungeskaliert)
        else { const UiSlot& u = uiSlots[pad.sel]; ux = u.x; uy = u.y; uw = uh = u.s; }
        const float b = std::max(3.f, H * 0.007f), o = b * 0.6f;
        const float x = ux - o - b, y = uy - o - b, w = uw + 2 * (o + b), h = uh + 2 * (o + b);
        rect(x, y, w, b, 1.f, 0.88f, 0.2f, 1.f);
        rect(x, y + h - b, w, b, 1.f, 0.88f, 0.2f, 1.f);
        rect(x, y, b, h, 1.f, 0.88f, 0.2f, 1.f);
        rect(x + w - b, y, b, h, 1.f, 0.88f, 0.2f, 1.f);
        uiXfOn = xf;
    }




    Game() {
        sfx.bank.build();  // Geräusche einmalig im Code erzeugen
        sfx.mixer.setLoopN(1, sfx.bank.rain);  // ab 1.72 Wetter: Regen und Sandsturm als Dauerschleifen
        sfx.mixer.setLoopN(2, sfx.bank.wind);
        rebuildOffsets();
        makeStars();
    }

    // ----- Optionen (Hauptmenü): Sichtweite 4-16 Chunks, Lautstärke 0-100; gespeichert in options.cfg -----
    int viewR = 8;
    // Radius der geladenen Chunks (= Sichtweite); ab 1.99 mit LOD höchstens 8 Chunks, dahinter die Detailstufen
    int fullR() const { return lodActive() ? std::min(viewR, lod::REAL_CHUNKS) : viewR; }
    bool lodOn = false;  // ab 1.99 Option LOD (Grafik)
    bool lodActive() const { return lodOn && !inSulfurNow(); }
    int volumePct = 80;
    bool musicAlways = false;    // ab 1.85: Musik immer an (nach jedem Stück nur ein paar Sekunden Pause)
    int musicPct = 30;           // ab 1.50: Musiklautstärke (eigener Regler); ab 1.82 Vorgabe 30 (vorher 60)
    int brightPct = 50;          // ab 1.55: Helligkeit (50 = normal)
    // Helligkeit -> Exponent fürs Licht im Shader: 0 -> 1,6 (dunkler), 50 -> 1, 100 -> 0,45 (dunkle Stellen deutlich heller)
    float brightGamma() const { const float b = brightPct / 100.f; return b <= 0.5f ? 1.6f - 1.2f * b : 1.f - 1.1f * (b - 0.5f); }
    bool keepInv = false;        // Welt-Einstellung "Inventar behalten": beim Tod bleibt alles im Inventar (samt Rüstung)
    bool legacyKeepInv = false;
    int fpsLimit = 120;          // ab 1.47: Bildrate begrenzen (30..120)
    bool autoJump = false;       // ab 1.47: automatisch über 1 Block hohe Kanten springen
    bool showFps = false;       // ab 1.64: Bilder pro Sekunde in der Ecke anzeigen (Option, standardmäßig aus)
    bool showPerf = false;      // ab 1.96: Leistungsanzeige (Bildzeiten, Rechenzeit, Chunks, Dreiecke, Speicher; Option, standardmäßig aus)
    int fovDeg = 70;            // ab 1.64: Sichtfeld (Option 60-120, Vorgabe 70)
    int lookPct = 50;           // ab 1.67: Blickempfindlichkeit (50 = wie bisher)
    float lookMul() const { return 0.25f + 1.5f * float(lookPct) / 100.f; }
    bool showClock = false;     // ab 1.67: Uhr oben anzeigen
    bool lowPerf = false;       // ab 1.67: Leistungsmodus (weniger Partikel, keine Wolken, einfachere Blätter)
    bool texRotate = true;      // ab 1.67: richtungslose Kacheln zufällig drehen (Stein, Erde, Sand ...)
    bool invertLook = false;    // ab 1.68: Blick nach oben/unten umkehren
    int uiTransPct = 0;         // ab 1.69: Transparenz der Oberfläche (0 = deckend wie bisher, 100 = sehr durchsichtig)
    static constexpr float LAVA_VIEW = 2.2f;  // ab 1.94 Sichtweite in Lava (Blöcke)
    int hudPct = 100;           // ab 1.91: Größe der Spielanzeige (Hotbar, Leben, Knöpfe, Joystick) in Prozent
    static constexpr int HUD_MIN = 60, HUD_MAX = 140;
    float hudK() const { return float(hudPct) / 100.f; }
    static constexpr int RENDER_MIN = 50;  // ab 1.79 Renderqualität: 50..100 % (siehe renderPct)
    static constexpr int SND_CATS = SoundSystem::CATS;  // ab 1.68: Lautstärke je Geräuschart (siehe Sound.h)
    int sndPct[SND_CATS] = {100, 100, 100, 100, 100, 100, 20};  // ab 1.73 Wetter (ab 1.82 Vorgabe 20 %, vorher 70 %)
    bool showCoords = false;     // ab 1.61 standardmäßig aus; Option: Koordinaten oben links anzeigen  // früherer globaler Schalter (bis 1.22): Vorgabe für Welten, die noch keine eigene Einstellung haben
    // Einstellungen je Welt (beim Erstellen gewählt, später übers Zahnrad im Startmenü änderbar):
    //  godCraft    = alle Rohstoffe: das Rezeptbuch wird zum Katalog aller Blöcke und Items, alles gratis
    //  godImmortal = unsterblich: kein Schaden (Fallen, Lava, Brennen)
    bool godCraft = false, godImmortal = false;
    bool peaceful = false;  // ab 1.47: Schwierigkeit friedlich (Welt-Einstellung)
    bool calmMobs() const { return peaceful || godImmortal; }
    // ab 1.77: Handlicht auch von einer Fackel, die in der Hotbar ausgewählt ist (wie in der Zweithand); 1 Fackel, 2 Phantomfackel
    float handLightKind() const {
        const Stack& h = inv.slots[selected];
        if (!h.empty() && h.type == PHANTOM_TORCH) return 2.f;
        if (!h.empty() && h.type == XITEM && h.dmg == XI_SULFUR_TORCH) return 3.f;  // ab 1.82 Schwefelfackel: hellgrün
        if (!h.empty() && h.type == TORCH) return std::max(1.f, inv.handLightKind());
        return inv.handLightKind();
    }  // ab 1.76: auch wer unsterblich ist, wird nicht angegriffen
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
                       int terrain = -1; std::string name; };  // name ab 1.68  // terrain (ab 1.63 als mountains=1): Geländestand der Welt, -1/0 = wie bis 1.62
    WorldCfg newCfg;
    // Einstellungen je Welt in worldN.cfg (neben worldN.sav), damit das Startmenü sie ohne Laden der Welt ändern kann
    static constexpr int WORLD_NAME_MAX = 16;
    // Anzeigename einer Welt: eigener Name oder "WELT n"
    std::string worldName(int slot) const {
        if (slot < 0 && mpRole == MP_CLIENT && !mpWorldName.empty()) return mpWorldName;  // ab 2.03 Welt des Gastgebers
        if (slot >= 0 && slot < NUM_WORLDS && !slotInfo[slot].name.empty()) return slotInfo[slot].name;
        char b[32];
        std::snprintf(b, sizeof b, lang::tr("WELT %d"), slot + 1);
        return b;
    }
    std::string cfgPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".cfg"; }
    WorldCfg readWorldCfg(int slot) const {
        WorldCfg c;
        c.keep = legacyKeepInv;
        if (FILE* f = fopen(cfgPath(slot).c_str(), "r")) {
            char line[64];
            int v;
            while (fgets(line, sizeof line, f)) {
                if (std::sscanf(line, "craft=%d", &v) == 1) c.craft = v != 0;
                if (std::sscanf(line, "immortal=%d", &v) == 1) c.immortal = v != 0;
                if (std::sscanf(line, "keepinv=%d", &v) == 1) c.keep = v != 0;
                if (std::sscanf(line, "peaceful=%d", &v) == 1) c.peaceful = v != 0;
                if (std::sscanf(line, "noclip=%d", &v) == 1) c.noclip = v != 0;  // ab 1.70
                if (std::sscanf(line, "xray=%d", &v) == 1) c.xray = v != 0;
                if (std::sscanf(line, "daymode=%d", &v) == 1) c.dayMode = std::max(0, std::min(2, v));  // ab 1.71
                if (std::sscanf(line, "weather=%d", &v) == 1) c.weather = std::max(0, std::min(2, v));  // ab 1.72
                if (std::sscanf(line, "biome=%d", &v) == 1) c.biome = v;
                if (std::sscanf(line, "mountains=%d", &v) == 1 && v == 1) c.terrain = std::max(c.terrain, 1);  // 1.63
                if (std::sscanf(line, "terrain=%d", &v) == 1) c.terrain = v;
                if (std::strncmp(line, "name=", 5) == 0) {  // ab 1.68: eigener Name der Welt
                    c.name = line + 5;
                    while (!c.name.empty() && (c.name.back() == '\n' || c.name.back() == '\r')) c.name.pop_back();
                    if (c.name.size() > size_t(WORLD_NAME_MAX)) c.name.resize(size_t(WORLD_NAME_MAX));
                }
            }
            fclose(f);
            return c;
        }
        // noch keine .cfg (Welten aus 1.21/1.22): die Flags stehen ganz am Ende des Spielstands ("FCX5" + 1 Byte)
        if (FILE* f = fopen(slotPath(slot).c_str(), "rb")) {
            uint8_t t[5];
            if (fseek(f, -5, SEEK_END) == 0 && fread(t, 1, 5, f) == 5 && std::memcmp(t, "FCX5", 4) == 0) {
                c.craft = (t[4] & 1) != 0;
                c.immortal = (t[4] & 2) != 0;
            }
            fclose(f);
        }
        return c;
    }
    void writeWorldCfg(int slot, const WorldCfg& c) const {
        FILE* f = fopen(cfgPath(slot).c_str(), "w");
        if (!f) return;
        std::fprintf(f, "craft=%d\nimmortal=%d\nkeepinv=%d\npeaceful=%d\nbiome=%d\nmountains=%d\nterrain=%d\n", c.craft ? 1 : 0, c.immortal ? 1 : 0, c.keep ? 1 : 0,
                     c.peaceful ? 1 : 0, c.biome, c.terrain >= 1 ? 1 : 0, std::max(0, c.terrain));
        std::fprintf(f, "noclip=%d\nxray=%d\ndaymode=%d\nweather=%d\n", c.noclip ? 1 : 0, c.xray ? 1 : 0, c.dayMode, c.weather);  // ab 1.70, daymode ab 1.71, weather ab 1.72
        if (!c.name.empty()) std::fprintf(f, "name=%s\n", c.name.c_str());  // ab 1.68
        fclose(f);
    }
    static constexpr int FPS_MIN = 30, FPS_MAX = 120;
    int optDrag = -1;  // Regler, der gerade gezogen wird: 0 Sichtweite, 1 Lautstärke, 2 FPS-Limit
    double lastUnloadT = 0;
    void rebuildOffsets() {  // Chunk-Reihenfolge fürs Laden: nah -> fern, innerhalb eines Kreises mit Radius viewR
        offsets.clear();
        const int fr = fullR();
        for (int dx = -fr; dx <= fr; ++dx)
            for (int dz = -fr; dz <= fr; ++dz)
                if (dx * dx + dz * dz <= fr * fr + fr) offsets.push_back({dx, dz});
        std::sort(offsets.begin(), offsets.end(), [](auto& a, auto& b) {
            return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second;
        });
    }
    // ab 1.66: Reihenfolge fürs Laden und Meshen: wie offsets nach Entfernung, aber was vor einem liegt, kommt früher dran
    // (Chunks im Blickfeld zählen nur 55 % ihrer Entfernung, seitliche 80 %, dahinter 115 %; die nächsten 2 Chunks immer zuerst).
    // Neu sortiert, wenn sich die Blickrichtung um mehr als 15 Grad dreht.
    SnapCache snapCache;  // ab 1.66: gemeinsame Chunk-Schnappschüsse fürs Meshen
    // ab 1.66: Blockänderungen bündeln. Ändert sich ein Chunk fortlaufend (Laubzerfall, Wachstum, Lava, Gras), wird er erst neu
    // gebaut, wenn 0,1 s lang nichts mehr dazukam, spätestens aber nach 0,3 s - statt nach jeder einzelnen Änderung.
    struct RemeshWait { uint32_t uid = 0, seq = 0; double first = 0.0, last = 0.0; };
    std::unordered_map<int64_t, RemeshWait> remeshWait;
    bool remeshSettled(int64_t k, const Chunk& c) {
        const double t = now();
        auto it = remeshWait.find(k);
        if (it == remeshWait.end()) { remeshWait[k] = RemeshWait{c.uid, c.modSeq, t, t}; return false; }
        RemeshWait& w = it->second;
        if (w.uid != c.uid) { w = RemeshWait{c.uid, c.modSeq, t, t}; return false; }
        if (w.seq != c.modSeq) { w.seq = c.modSeq; w.last = t; }
        return t - w.last >= 0.1 || t - w.first >= 0.3;
    }
    std::vector<std::pair<int, int>> loadOrder;
    float loadOrderYaw = 1e9f;
    void updateLoadOrder() {
        const float dyaw = std::remainder(yaw - loadOrderYaw, 6.2831853f);  // (Schleifen hingen bei großen Werten)
        if (loadOrder.size() == offsets.size() && std::fabs(dyaw) < 0.26f) return;
        loadOrderYaw = yaw;
        const float fx = std::sin(yaw), fz = -std::cos(yaw);
        auto score = [&](const std::pair<int, int>& o) {
            const float d = std::sqrt(float(o.first * o.first + o.second * o.second));
            if (d <= 2.01f) return d * 0.5f;  // (immer vor allen anderen: deren Wert ist mindestens 2,24 x 0,55)
            const float c = (o.first * fx + o.second * fz) / d;
            return d * (c > 0.55f ? 0.55f : (c > -0.2f ? 0.80f : 1.15f));
        };
        loadOrder = offsets;
        std::stable_sort(loadOrder.begin(), loadOrder.end(), [&](const auto& a, const auto& b) { return score(a) < score(b); });
    }
    float fogEnd() const { return viewR * 16.f - 6.f; }  // Nebel verdeckt das Ende der geladenen Chunks
    // ----- ab 1.81 Schwefeltiefe: Himmel und Nebel -----
    // Grüner, dunstiger Himmel ohne Sonne, Mond, Sterne und Wolken; immer gleich hell (kein Tag und keine Nacht). Der Nebel ist
    // grün und dichter als in der Oberwelt, unten in den Schluchten am dichtesten (über den Sudbecken).
    bool sulfurView = false;
    static void sulfurSky(daynight::State& ds) {
        const float sky[3] = {0.56f, 0.82f, 0.13f}, zen[3] = {0.36f, 0.62f, 0.06f}, amb[3] = {0.84f, 0.88f, 0.74f};  // ab 1.82 giftgrün (Licht fast neutral: Salz bleibt cremeweiß)
        for (int i = 0; i < 3; ++i) { ds.sky[i] = sky[i]; ds.zenith[i] = zen[i]; ds.amb[i] = amb[i]; ds.glow[i] = sky[i]; }
        ds.dl = 0.85f; ds.night = 0.15f; ds.glowAmt = 0.f;
    }
    static float sulfurFogMul(float camY) {
        const float k = std::min(1.f, std::max(0.f, (camY - 42.f) / 40.f));  // ab 1.82: Talboden um 40, Tafelberge bis etwa 85
        return 0.68f + 0.30f * k;
    }
    std::string optionsPath() const { return dataDir() + "/options.cfg"; }
    void loadOptions() {
        FILE* f = fopen(optionsPath().c_str(), "r");
        if (f) {
            char line[64];
            int coordsSaved = -1, optVer = 0;
            while (fgets(line, sizeof line, f)) {
                int v;
                if (std::sscanf(line, "optver=%d", &v) == 1) optVer = v;
                if (std::sscanf(line, "view=%d", &v) == 1) viewR = std::max(VIEW_MIN, std::min(VIEW_MAX, v));
                if (std::sscanf(line, "volume=%d", &v) == 1) volumePct = std::max(0, std::min(100, v));
                if (std::sscanf(line, "keepinv=%d", &v) == 1) legacyKeepInv = v != 0;
                if (std::sscanf(line, "coords=%d", &v) == 1) coordsSaved = v;
                if (std::sscanf(line, "music=%d", &v) == 1) musicPct = std::max(0, std::min(100, v));
                if (std::sscanf(line, "musicalways=%d", &v) == 1) musicAlways = v != 0;  // ab 1.85
                if (std::sscanf(line, "bright=%d", &v) == 1) brightPct = std::max(0, std::min(100, v));
                if (std::sscanf(line, "fps=%d", &v) == 1) fpsLimit = std::max(FPS_MIN, std::min(FPS_MAX, v));
                if (std::sscanf(line, "autojump=%d", &v) == 1) autoJump = v != 0;
                if (std::sscanf(line, "showfps=%d", &v) == 1) showFps = v != 0;
                if (std::sscanf(line, "showperf=%d", &v) == 1) showPerf = v != 0;  // ab 1.96
                if (std::sscanf(line, "lod=%d", &v) == 1) lodOn = v != 0;  // ab 1.99
                if (std::sscanf(line, "mapplayers=%d", &v) == 1) mapShowPlayers = v != 0;  // ab 2.04
                if (std::strncmp(line, "name=", 5) == 0) {  // ab 2.03 Name im Mehrspieler
                    std::string nm(line + 5);
                    while (!nm.empty() && (nm.back() == '\n' || nm.back() == '\r')) nm.pop_back();
                    playerName = nm.substr(0, PLAYER_NAME_MAX);
                }
                if (std::sscanf(line, "fov=%d", &v) == 1) fovDeg = std::max(FOV_MIN, std::min(FOV_MAX, v));
                if (std::sscanf(line, "look=%d", &v) == 1) lookPct = std::max(0, std::min(100, v));
                if (std::sscanf(line, "clock=%d", &v) == 1) showClock = v != 0;
                if (std::sscanf(line, "lowperf=%d", &v) == 1) lowPerf = v != 0;
                if (std::sscanf(line, "texrot=%d", &v) == 1) texRotate = v != 0;
                if (std::sscanf(line, "invert=%d", &v) == 1) invertLook = v != 0;
                if (std::sscanf(line, "uitrans=%d", &v) == 1) uiTransPct = std::max(0, std::min(100, v));
                if (std::sscanf(line, "hud=%d", &v) == 1) hudPct = std::max(HUD_MIN, std::min(HUD_MAX, v));  // ab 1.91
                if (std::sscanf(line, "render=%d", &v) == 1) renderPct = std::max(RENDER_MIN, std::min(100, v));  // ab 1.79
                int c;
                if (std::sscanf(line, "snd%d=%d", &c, &v) == 2 && c >= 0 && c < SND_CATS) sndPct[c] = std::max(0, std::min(100, v));
                if (std::sscanf(line, "lang=%d", &v) == 1) lang::current() = (v == lang::EN) ? lang::EN : lang::DE;
                unsigned fk;
                if (std::sscanf(line, "fav=%u", &fk) == 1 && bookFavs.size() < 512 && std::find(bookFavs.begin(), bookFavs.end(), uint32_t(fk)) == bookFavs.end()) bookFavs.push_back(uint32_t(fk));  // ab 1.74
            }
            fclose(f);
            // ab 1.61 sind die Koordinaten standardmäßig aus: eine ältere Einstellung (ohne optver) zählt nicht mehr
            if (optVer >= 161 && coordsSaved >= 0) showCoords = coordsSaved != 0;
            // ab 1.82 neue Vorgaben für Musik (30) und Wetter (20): wer die alten Vorgaben (60, 70) nie geändert hat, bekommt die neuen
            if (optVer < 182) { if (musicPct == 60) musicPct = 30; if (sndPct[SoundSystem::SC_WEATHER] == 70) sndPct[SoundSystem::SC_WEATHER] = 20; }
        }
        applyOptions();
    }
    void saveOptions() {
        FILE* f = fopen(optionsPath().c_str(), "w");
        if (!f) return;
        std::fprintf(f, "optver=182\nshowfps=%d\nfov=%d\n", showFps ? 1 : 0, fovDeg);
        std::fprintf(f, "showperf=%d\n", showPerf ? 1 : 0);  // ab 1.96
        std::fprintf(f, "lod=%d\n", lodOn ? 1 : 0);  // ab 1.99
        if (!playerName.empty()) std::fprintf(f, "name=%s\n", playerName.c_str());  // ab 2.03
        std::fprintf(f, "mapplayers=%d\n", mapShowPlayers ? 1 : 0);  // ab 2.04
        std::fprintf(f, "look=%d\nclock=%d\nlowperf=%d\ntexrot=%d\ninvert=%d\n", lookPct, showClock ? 1 : 0, lowPerf ? 1 : 0, texRotate ? 1 : 0, invertLook ? 1 : 0);
        for (int c = 0; c < SND_CATS; ++c) std::fprintf(f, "snd%d=%d\n", c, sndPct[c]);
        std::fprintf(f, "uitrans=%d\n", uiTransPct);
        std::fprintf(f, "hud=%d\n", hudPct);  // ab 1.91
        std::fprintf(f, "render=%d\n", renderPct);
        std::fprintf(f, "musicalways=%d\n", musicAlways ? 1 : 0);  // ab 1.85
        for (uint32_t fk : bookFavs) std::fprintf(f, "fav=%u\n", unsigned(fk));  // ab 1.74 Lieblingsrezepte
        std::fprintf(f, "view=%d\nvolume=%d\nkeepinv=%d\ncoords=%d\nfps=%d\nautojump=%d\nlang=%d\nmusic=%d\nbright=%d\n", viewR, volumePct, legacyKeepInv ? 1 : 0,
                     showCoords ? 1 : 0, fpsLimit, autoJump ? 1 : 0, lang::current(), musicPct, brightPct);
        fclose(f);
    }
    void applyOptions() {
        rebuildOffsets();
        g_simpleLeaves = lowPerf;  // ab 1.67
        g_texRotate = texRotate;
        sfx.mixer.setVolume(volumePct / 100.f);
        sfx.mixer.setMusicVolume(musicPct / 100.f);
        for (int c = 0; c < SND_CATS; ++c) sfx.cat[c] = sndPct[c] / 100.f;  // ab 1.68
    }

    ~Game() { closeAudio(); }

    void makeStars() {
        uint32_t sr = 987654321u;
        auto rf = [&]() { sr = sr * 1664525u + 1013904223u; return float(sr >> 8) / float(1u << 24); };
        for (int i = 0; i < 170; ++i) {
            const float z = rf() * 2.f - 1.f, a = rf() * 6.2831853f, r = std::sqrt(std::max(0.f, 1.f - z * z));
            stars.push_back({r * std::cos(a), r * std::sin(a), z});
        }
    }

    bool running() const { return ready && focused; }

    // ----- Audio (AAudio) -----
    // ab 1.94: nach langer Zeit im Hintergrund kann das System den (angehaltenen) Strom still getrennt haben, ohne dass der
    // Fehler-Callback kommt; dann blieb das Spiel stumm. Jetzt: im Hintergrund wird der Strom ganz geschlossen, beim Start wird
    // sein Zustand geprüft, ein fehlgeschlagener Start öffnet ihn neu, und ein Wächter im Spiel prüft, ob er weiterläuft.
    double audioWatchT = 0.0; int64_t audioWatchFrames = -1; int audioStuck = 0;
    void startAudio(bool retry = true) {
        if (astream) {
            const aaudio_stream_state_t st = AAudioStream_getState(astream);
            if (st == AAUDIO_STREAM_STATE_DISCONNECTED || st == AAUDIO_STREAM_STATE_CLOSING || st == AAUDIO_STREAM_STATE_CLOSED) {
                AAudioStream_close(astream); astream = nullptr;
            }
        }
        audioWatchFrames = -1; audioStuck = 0;
        if (!astream) {
            AAudioStreamBuilder* b = nullptr;
            if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return;
            AAudioStreamBuilder_setDirection(b, AAUDIO_DIRECTION_OUTPUT);
            AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
            AAudioStreamBuilder_setSharingMode(b, AAUDIO_SHARING_MODE_SHARED);
            AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16);
            AAudioStreamBuilder_setChannelCount(b, 2);  // ab 1.72 Stereo (Musik nicht mehr zu Mono gemischt)
            AAudioStreamBuilder_setSampleRate(b, SND_RATE);
            AAudioStreamBuilder_setDataCallback(b, audioCallback, &sfx.mixer);
            AAudioStreamBuilder_setErrorCallback(b, audioErrorCallback, nullptr);
            aaudio_result_t r = AAudioStreamBuilder_openStream(b, &astream);
            AAudioStreamBuilder_delete(b);
            if (r != AAUDIO_OK) { astream = nullptr; LOGE("Audio konnte nicht geöffnet werden"); return; }
            sfx.mixer.setOutputRate(AAudioStream_getSampleRate(astream));  // das System darf eine andere Rate wählen
            sfx.mixer.setChannels(AAudioStream_getChannelCount(astream));
            // ab 1.72 gegen Aussetzer (Knacken): vier statt einem Paket Vorlauf im Ausgabepuffer (etwa 10-20 ms)
            const int32_t burst = AAudioStream_getFramesPerBurst(astream), cap = AAudioStream_getBufferCapacityInFrames(astream);
            if (burst > 0) AAudioStream_setBufferSizeInFrames(astream, cap > 0 ? std::min(cap, burst * 4) : burst * 4);
        }
        startMusicThread();
        if (AAudioStream_requestStart(astream) != AAUDIO_OK && retry) {
            LOGE("Audio: Start fehlgeschlagen, Strom wird neu geöffnet");
            AAudioStream_close(astream); astream = nullptr;
            startAudio(false);
        }
    }
    // Wächter (im Spiel jede Sekunde): getrennt oder seit zwei Sekunden kein Fortschritt -> neu öffnen
    void watchAudio(double t) {
        if (!astream || t - audioWatchT < 1.0) return;
        audioWatchT = t;
        const aaudio_stream_state_t st = AAudioStream_getState(astream);
        if (st == AAUDIO_STREAM_STATE_DISCONNECTED) { closeAudio(); startAudio(); return; }
        if (st != AAUDIO_STREAM_STATE_STARTED && st != AAUDIO_STREAM_STATE_STARTING) {
            if (++audioStuck >= 2) { closeAudio(); startAudio(); }
            return;
        }
        const int64_t fr = AAudioStream_getFramesRead(astream);
        audioStuck = (audioWatchFrames >= 0 && fr == audioWatchFrames) ? audioStuck + 1 : 0;
        audioWatchFrames = fr;
        if (audioStuck >= 2) { LOGE("Audio: Strom steht still, wird neu geöffnet"); closeAudio(); startAudio(); }
    }
    void stopAudio() { if (astream) AAudioStream_requestStop(astream); }
    void closeAudio() {
        stopMusicThread();
        if (!astream) return;
        AAudioStream_requestStop(astream);
        AAudioStream_close(astream);
        astream = nullptr;
    }

    // ----- EGL -----
    bool initGL(ANativeWindow* win) {
        dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglInitialize(dpy, nullptr, nullptr);
        EGLConfig cfg = nullptr;
        EGLint n = 0;
        const int depths[2] = {24, 16};
        for (int depth : depths) {
            const EGLint attr[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                                   EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                                   EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                                   EGL_DEPTH_SIZE, depth, EGL_NONE};
            if (eglChooseConfig(dpy, attr, &cfg, 1, &n) && n >= 1) break;
            n = 0;
        }
        if (n < 1) { LOGE("Keine passende EGL-Config"); return false; }

        EGLint fmt = 0;
        eglGetConfigAttrib(dpy, cfg, EGL_NATIVE_VISUAL_ID, &fmt);
        ANativeWindow_setBuffersGeometry(win, 0, 0, fmt);
        surf = eglCreateWindowSurface(dpy, cfg, win, nullptr);
        const EGLint ctxAttr[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctxAttr);
        if (eglMakeCurrent(dpy, surf, surf, ctx) == EGL_FALSE) {
            LOGE("eglMakeCurrent fehlgeschlagen");
            return false;
        }

        progWorld = buildProgram(WORLD_VS, WORLD_FS);
        initSolidProgram();  // ab 1.96
        uMvp = glGetUniformLocation(progWorld, "u_mvp");
        uPosScale = glGetUniformLocation(progWorld, "u_posScale");
        uPosOff = glGetUniformLocation(progWorld, "u_posOff");
        glUseProgram(progWorld);
        glUniform1f(uPosScale, 1.f);  // Vorgabe: Ecken in Weltkoordinaten (Tiere, Hand, Teilchen)
        glUniform3f(uPosOff, 0.f, 0.f, 0.f);
        uCam = glGetUniformLocation(progWorld, "u_cam");
        uHand = glGetUniformLocation(progWorld, "u_hand");
        uGhost = glGetUniformLocation(progWorld, "u_ghost");
        uGamma = glGetUniformLocation(progWorld, "u_gamma");
        uNv = glGetUniformLocation(progWorld, "u_nv");  // ab 1.75
        uTime = glGetUniformLocation(progWorld, "u_time");  // ab 1.79
        uFlowCells = glGetUniformLocation(progWorld, "u_flowCells");  // ab 1.80
        uFlowCells2 = glGetUniformLocation(progWorld, "u_flowCells2"); uMistCell = glGetUniformLocation(progWorld, "u_mistCell");  // ab 1.81
        uCaveFog = glGetUniformLocation(progWorld, "u_caveFog");
        uWaterFog = glGetUniformLocation(progWorld, "u_waterFog");
        uUnder = glGetUniformLocation(progWorld, "u_under");
        uWater = glGetUniformLocation(progWorld, "u_water");
        uEmit = glGetUniformLocation(progWorld, "u_emit");
        uEmitAll = glGetUniformLocation(progWorld, "u_emitAll");
        uCamOpen = glGetUniformLocation(progWorld, "u_camOpen");
        uCut = glGetUniformLocation(progWorld, "u_cut");
        uDith = glGetUniformLocation(progWorld, "u_dith"); uDLo = glGetUniformLocation(progWorld, "u_dLo"); uDHi = glGetUniformLocation(progWorld, "u_dHi");
        uLodMaskOn = glGetUniformLocation(progWorld, "u_lodMaskOn"); uOrg = glGetUniformLocation(progWorld, "u_org");
        glUniform1i(glGetUniformLocation(progWorld, "u_noise"), LOD_NOISE_UNIT); glUniform1i(glGetUniformLocation(progWorld, "u_lodMask"), LOD_MASK_UNIT);
        glUniform1f(uDith, 0.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, 1.f); glUniform1f(uLodMaskOn, 0.f);
        glUniform1i(uEmit, 1);
        glUniform1f(uCut, 0.5f); glUniform1f(uEmitAll, 1.f); glUniform1f(uCamOpen, 1.f);
        glUniform1f(uUnder, 0.f); glUniform1f(uWater, 0.f); glUniform1f(uTime, 0.f);
        glUniform4f(uFlowCells, float(TILE_WATER_FALL % ATLAS_N), float(TILE_WATER_FALL / ATLAS_N), float(TILE_WATER_FLOW % ATLAS_N), float(TILE_WATER_FLOW / ATLAS_N));  // ab 1.80
        glUniform4f(uFlowCells2, float(TILE_SUD_FALL % ATLAS_N), float(TILE_SUD_FALL / ATLAS_N), float(TILE_SUD_FLOW % ATLAS_N), float(TILE_SUD_FLOW / ATLAS_N));  // ab 1.81
        glUniform2f(uMistCell, float(TILE_SULFUR_MIST % ATLAS_N), float(TILE_SULFUR_MIST / ATLAS_N));
        glUniform3f(uCaveFog, 0.032f, 0.027f, 0.024f); glUniform3f(uWaterFog, 0.045f, 0.18f, 0.27f);
        {   // ab 1.74 Lichtfarben der Kunststofflampen (fest)
            float lc[LAMP_LIGHTS * 3];
            for (int c = 0; c < LAMP_LIGHTS; ++c) lampLightRGB(c, lc + 3 * c);
            glUniform3fv(glGetUniformLocation(progWorld, "u_lampCol"), LAMP_LIGHTS, lc);
        }
        uFade = glGetUniformLocation(progWorld, "u_fade");
        uTint = glGetUniformLocation(progWorld, "u_tint");
        uFog = glGetUniformLocation(progWorld, "u_fogEnd");
        uSky = glGetUniformLocation(progWorld, "u_sky");
        uAmb = glGetUniformLocation(progWorld, "u_amb");
        progUi = buildProgram(UI_VS, UI_FS);
        progBlit = buildProgram(BLIT_VS, BLIT_FS);  // ab 1.79
        uBlitTex = glGetUniformLocation(progBlit, "u_tex");
        uRes = glGetUniformLocation(progUi, "u_res");
        uColor = glGetUniformLocation(progUi, "u_color");
        uTexW = glGetUniformLocation(progWorld, "u_tex");
        uAlpha = glGetUniformLocation(progWorld, "u_alpha");
        uTexU = glGetUniformLocation(progUi, "u_tex");
        uUseTex = glGetUniformLocation(progUi, "u_useTex");
        uTexAlpha = glGetUniformLocation(progUi, "u_texAlpha");
        uTexTint = glGetUniformLocation(progUi, "u_texTint");
        progLine = buildProgram(LINE_VS, LINE_FS);
        uLMvp = glGetUniformLocation(progLine, "u_mvp");
        uLColor = glGetUniformLocation(progLine, "u_color");
        progSky = buildProgram(SKY_VS, SKY_FS);
        uSkFwd = glGetUniformLocation(progSky, "u_fwd");
        uSkRight = glGetUniformLocation(progSky, "u_right");
        uSkUp = glGetUniformLocation(progSky, "u_up");
        uSkSun = glGetUniformLocation(progSky, "u_sunDir");
        uSkHor = glGetUniformLocation(progSky, "u_horizon");
        uSkZen = glGetUniformLocation(progSky, "u_zenith");
        uSkGlow = glGetUniformLocation(progSky, "u_glow");
        uSkGlowAmt = glGetUniformLocation(progSky, "u_glowAmt");
        uSkGrade = glGetUniformLocation(progSky, "u_grade"); uSkGradeTint = glGetUniformLocation(progSky, "u_gradeTint"); uSkVig = glGetUniformLocation(progSky, "u_vig");  // ab 2.04
        uSunL = glGetUniformLocation(progWorld, "u_sunL"); uSunStr = glGetUniformLocation(progWorld, "u_sunStr");
        uSunCol = glGetUniformLocation(progWorld, "u_sunCol"); uShadeCol = glGetUniformLocation(progWorld, "u_shadeCol");
        uWHor = glGetUniformLocation(progWorld, "u_hor"); uWZen = glGetUniformLocation(progWorld, "u_zen"); uWGlow = glGetUniformLocation(progWorld, "u_glow");
        uWSunDir = glGetUniformLocation(progWorld, "u_sunDir"); uWGlowAmt = glGetUniformLocation(progWorld, "u_glowAmt");
        uGrade = glGetUniformLocation(progWorld, "u_grade"); uGradeTint = glGetUniformLocation(progWorld, "u_gradeTint"); uVig = glGetUniformLocation(progWorld, "u_vig");

        // Atlas zur Laufzeit erzeugen und hochladen (nach Kontextverlust neu nötig)
        std::vector<uint8_t> atlas;
        makeAtlas(atlas);
        writeSkinTiles(atlas);  // ab 1.74 gewählter Skin statt des Standard-Spielers
        atlasPx = atlas;  // Kopie für die räumlichen Gegenstände in der Hand
        computeTileCut(atlas);  // ab 1.96 welche Kacheln den Alpha-Test brauchen
        mapColors.build(atlas);  // ab 1.56: Farben der Karte aus den Kacheln
        mapTex = 0; mapTexVer = ~0u;  // neuer Kontext: Kartentextur neu anlegen
        for (auto& t : thumbTex) t = 0;  // ab 1.70 Vorschaubilder ebenso
        handMeshes.clear();
        glGenTextures(1, &tex);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ATLAS_PX, ATLAS_PX, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);  // scharf nah, ruhig fern
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, ATLAS_MAX_MIP);
        glGenerateMipmap(GL_TEXTURE_2D);
        {   // ab 1.79 Leuchtmaske auf Einheit 1 (bleibt dort gebunden; alles andere nutzt Einheit 0)
            std::vector<uint8_t> em;
            emissive::build(atlas, em);
            glGenTextures(1, &emitTex);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, emitTex);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, ATLAS_PX, ATLAS_PX, 0, GL_RED, GL_UNSIGNED_BYTE, em.data());
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, ATLAS_MAX_MIP);
            glGenerateMipmap(GL_TEXTURE_2D);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, tex);
        }

        gpu.clear();  // neuer Kontext: alte Buffer sind weg
        lodLoseGL();  // ab 1.99 ebenso die LOD-Kacheln und -Texturen
        fbo = fboColor = fboDepth = 0; fboW = fboH = 0; fboOn = false; fboFailed = false;  // ab 1.79 Zwischenbild neu anlegen
        cloudVbo = 0; cloudCount = 0; cloudCi = 1 << 30;  // Wolken neu aufbauen
        // ab 1.67: auch der UI-Puffer gehört zum alten Kontext. Bis dahin blieb sein Name stehen und fiel nach dem Zurückkehren
        // in die App mit einem neu angelegten Puffer (Wolken, Wasser, Chunks) zusammen: die Oberfläche schrieb dann jedes Bild
        // ihre Ecken hinein -> riesige flackernde Flächen/Dreiecke am Himmel.
        uiVbo = 0; uiVboCap = 0;
        if (mode == Mode::MENU || mode == Mode::WORLDS) { migrateOldSave(); refreshSlots(); }
        lastT = now();
        ready = true;
        return true;
    }

    void termGL() {
        ready = false;
        gpu.clear();
        lodLoseGL();
        cloudVbo = 0; cloudCount = 0; cloudCi = 1 << 30;
        uiVbo = 0; uiVboCap = 0; mapTex = 0; mapTexVer = ~0u;
        for (auto& t : thumbTex) t = 0;
        if (dpy != EGL_NO_DISPLAY) {
            eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
            if (ctx != EGL_NO_CONTEXT) eglDestroyContext(dpy, ctx);
            if (surf != EGL_NO_SURFACE) eglDestroySurface(dpy, surf);
            eglTerminate(dpy);
        }
        dpy = EGL_NO_DISPLAY; ctx = EGL_NO_CONTEXT; surf = EGL_NO_SURFACE;
        progWorld = progUi = progLine = progSky = 0;
        tex = 0;
    }

    // ----- Speichern / Laden -----
    std::string dataDir() const {
        const char* dir = (app && app->activity) ? app->activity->internalDataPath : nullptr;
        return std::string(dir ? dir : ".");
    }
    std::string slotPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".sav"; }

    SaveWriter saver;  // ab 1.66: schreibt Spielstände im Hintergrund
    double saveBuildMs = 0.0;  // (Anzeige/Tests: Zeit im Hauptthread fürs Zusammenstellen)
    // sync = warten, bis die Datei geschrieben ist (App geht in den Hintergrund, wird beendet, Hauptmenü)
    void saveGame(bool sync = false) {
        if ((mode != Mode::PLAY && !gameOverlay()) || !worldInit || curSlot < 0) { if (sync) saver.wait(); return; }  // ab 1.73 auch aus Handbuch/Einstellungen im Spiel
        const double t0 = now();
        saveStats();
        std::vector<uint8_t> buf;
        buildSave(buf);
        saveBuildMs = (now() - t0) * 1000.0;
        if (saver.takeFailure()) LOGE("Speichern fehlgeschlagen (Hintergrund)");
        saver.submit(slotPath(curSlot), std::move(buf));  // ab 1.66: Schreiben im Hintergrund
        needsSave = false;
        lastSaveT = now();
        if (sync) {
            saver.wait();
            if (saver.takeFailure()) { LOGE("Speichern fehlgeschlagen"); needsSave = true; }
        }
        mpSavePlayers();  // ab 2.03 Mehrspieler: Inventar und Ort der Mitspieler
    }
    // ab 2.03 ausgelagert: den ganzen Spielstand zusammenstellen (Speichern; im Mehrspieler bekommt ihn jeder Mitspieler beim Beitreten)
    void buildSave(std::vector<uint8_t>& buf) {
        buf = {'V', 'X', 'L', '6'};
        putU32(buf, world.seed());
        {   // ab 1.69: wer sitzt, steht beim Laden oben auf dem Möbel
            const V3 sp = seated ? V3{seatX + 0.5f, float(seatY) + 1.01f, seatZ + 0.5f} : pos;
            putF32(buf, sp.x); putF32(buf, sp.y); putF32(buf, sp.z);
        }
        putF32(buf, yaw); putF32(buf, pitch);
        buf.push_back((uint8_t)selected);
        Inventory snap = inv;
        snap.closeHeld();    // Stapel in der Hand zurück ins Inventar
        const size_t balAct = balloons.size();  // ab 1.85: Ballons und Flöße der anderen Welt hinten anhängen (riding zeigt nur auf vordere)
        balloons.insert(balloons.end(), otherBalloons.begin(), otherBalloons.end());
        snap.serialize(buf);
        serializeFurnaces(buf, furnaces);
        serializeChests(buf, chests);
        world.serialize(buf);
        buf.insert(buf.end(), {'F', 'C', 'X', '1'});  // Zusatzblock: Tageszeit und Setzlinge (ältere Spielstände haben ihn nicht)
        putF32(buf, worldTime);
        putU32(buf, uint32_t(saplings.size()));
        for (const Sapling& sp : saplings) { putU32(buf, uint32_t(sp.x)); putU32(buf, uint32_t(sp.y)); putU32(buf, uint32_t(sp.z)); putF32(buf, sp.remaining); }
        buf.insert(buf.end(), {'F', 'C', 'X', '2'});  // Zusatzblock ab 1.4: Leben, Brennen, Startpunkt, Rüstung
        putF32(buf, hp);
        putF32(buf, burnT);
        buf.push_back(uint8_t((spawnKnown ? 1 : 0) | (dead ? 2 : 0)));
        putF32(buf, spawnX); putF32(buf, spawnY); putF32(buf, spawnZ);
        for (const Stack& a : inv.armor) putStack(buf, a);
        buf.insert(buf.end(), {'F', 'C', 'X', '3'});  // Zusatzblock ab 1.18: die fünfte Inventarreihe (Plätze 32-39)
        snap.serializeExtra(buf);
        buf.insert(buf.end(), {'F', 'C', 'X', '4'});  // Zusatzblock ab 1.19: Zweithand
        putStack(buf, snap.offhand);
        buf.insert(buf.end(), {'F', 'C', 'X', '5'});  // Zusatzblock ab 1.21: Gottmodus
        buf.push_back(uint8_t((godCraft ? 1 : 0) | (godImmortal ? 2 : 0) | (keepInv ? 4 : 0)));
        buf.insert(buf.end(), {'F', 'C', 'X', '6'});  // Zusatzblock ab 1.26: Respawnkerne
        putU32(buf, uint32_t(respawnCores.size()));
        for (auto& rc : respawnCores) for (int k = 0; k < 3; ++k) putU32(buf, uint32_t(rc[k]));
        buf.insert(buf.end(), {'F', 'C', 'X', '7'});  // Zusatzblock ab 1.27: Grabsteine
        serializeGraves(buf, graves);
        buf.insert(buf.end(), {'F', 'C', 'X', '8'});  // Zusatzblock ab 1.29: Tiere und schon bevölkerte Chunks
        putU32(buf, uint32_t(std::count_if(mobs.begin(), mobs.end(), [](const Mob& m) { return m.type != MOB_QUEEN && m.type != MOB_WARDEN; }) +
                             std::count_if(otherMobs.begin(), otherMobs.end(), [](const Mob& m) { return m.type != MOB_QUEEN && m.type != MOB_WARDEN; })));
        for (int pass = 0; pass < 2; ++pass)  // ab 1.85 beide Welten (beim Laden nach Koordinaten wieder getrennt)
        for (const Mob& m : pass == 0 ? mobs : otherMobs) {
            if (m.type == MOB_QUEEN || m.type == MOB_WARDEN) continue;  // ab 1.75: die Königin erscheint beim nächsten Besuch wieder an ihrem Nest (ab 1.85 auch der Basaltkönig in seiner Halle)
            putU32(buf, m.type);
            putF32(buf, m.x); putF32(buf, m.y); putF32(buf, m.z); putF32(buf, m.yaw); putF32(buf, m.hp);
        }
        putU32(buf, uint32_t(spawnedChunks.size()));
        for (int64_t k : spawnedChunks) { putU32(buf, uint32_t(uint64_t(k) >> 32)); putU32(buf, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); }
        buf.insert(buf.end(), {'F', 'C', 'X', '9'});  // Zusatzblock ab 1.35: Rucksack und sein Inhalt
        putStack(buf, snap.backpack);
        for (const Stack& st : snap.bag) putStack(buf, st);
        // ab 1.95 Accessoire-Plätze 0..3 in den Blöcken der früheren vier Kettenplätze (4..5 im Block Q, 6..7 im Block T)
        buf.insert(buf.end(), {'F', 'C', 'X', 'A'});  // Zusatzblock ab 1.36: Schmuckplatz
        putStack(buf, snap.acc[0]);
        buf.insert(buf.end(), {'F', 'C', 'X', 'C'});  // Zusatzblock ab 1.44: zweiter Kettenplatz
        putStack(buf, snap.acc[1]);
        buf.insert(buf.end(), {'F', 'C', 'X', 'G'});  // Zusatzblock ab 1.61: dritter Kettenplatz
        putStack(buf, snap.acc[2]);
        buf.insert(buf.end(), {'F', 'C', 'X', 'J'});  // Zusatzblock ab 1.67: vierter Kettenplatz
        putStack(buf, snap.acc[3]);
        buf.insert(buf.end(), {'F', 'C', 'X', 'B'});  // Zusatzblock ab 1.38: Recycler
        serializeRecyclers(buf, recyclers);
        buf.insert(buf.end(), {'F', 'C', 'X', 'D'});  // Zusatzblock ab 1.52: die vierte Truhenreihe (Plätze 25-32)
        serializeChestsExtra(buf, chests);
        buf.insert(buf.end(), {'F', 'C', 'X', 'E'});  // Zusatzblock ab 1.54: Inhalt der Phantomtruhen (gemeinsam)
        for (const Stack& st : phantomChest.slots) putStack(buf, st);
        buf.insert(buf.end(), {'F', 'C', 'X', 'F'});  // Zusatzblock ab 1.56: Karte (erkundete Chunks)
        flushMap(SIZE_MAX);  // ab 1.66: gesammelte Chunks zuerst eintragen
        worldMap.serialize(buf);
        buf.insert(buf.end(), {'F', 'C', 'X', 'H'});  // Zusatzblock ab 1.61: Heißluftballons und der, in dem man sitzt
        serializeBalloons(buf);
        buf.insert(buf.end(), {'F', 'C', 'X', 'I'});  // Zusatzblock ab 1.62: Ort des letzten Todes (Grab)
        for (int i = 0; i < 3; ++i) putU32(buf, uint32_t(lastDeath[i]));
        saveExtraBlocks(buf);  // ab 1.67
        balloons.resize(balAct);
    }

    // ===== ab 1.67: Wegpunkte (Karte) =====
    struct Waypoint { int x, y, z; std::string name; bool on = true; uint8_t color = 0; };
    std::vector<Waypoint> waypoints;
    void serializeWaypoints(std::vector<uint8_t>& d) const {
        putU32(d, uint32_t(waypoints.size()));
        for (const Waypoint& w : waypoints) {
            putU32(d, uint32_t(w.x)); putU32(d, uint32_t(w.y)); putU32(d, uint32_t(w.z));
            d.push_back(uint8_t((w.on ? 1 : 0) | (w.color << 1)));
            const size_t n = std::min<size_t>(w.name.size(), 24);
            d.push_back(uint8_t(n));
            d.insert(d.end(), w.name.begin(), w.name.begin() + long(n));
        }
    }
    void deserializeWaypoints(const uint8_t* p, const uint8_t* e) {
        waypoints.clear();
        uint32_t n;
        if (!getU32(p, e, n) || n > 1000) return;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t x, y, z;
            if (!getU32(p, e, x) || !getU32(p, e, y) || !getU32(p, e, z) || e - p < 2) return;
            Waypoint w;
            w.x = int(x); w.y = int(y); w.z = int(z);
            w.on = (p[0] & 1) != 0; w.color = uint8_t((p[0] >> 1) & 7);
            const int len = p[1];
            p += 2;
            if (e - p < len) return;
            w.name.assign(reinterpret_cast<const char*>(p), size_t(len));
            p += len;
            waypoints.push_back(w);
        }
    }
    // Bearbeiten: wpEdit = Index (Fenster auf der Karte), Bildschirmtastatur für den Namen
    int wpEdit = -1;
    bool kbOpen = false;
    std::string kbText;
    int kbFor = 0;  // ab 1.68: wofür die Tastatur schreibt: 0 Wegpunkt, 1 Name einer Welt, ab 1.95 2 Suche im Rezeptbuch
    static constexpr int WP_NAME_MAX = 16;
    static void wpColor(int c, float& r, float& g, float& b) {
        static const float C[8][3] = {{0.95f, 0.30f, 0.30f}, {0.30f, 0.85f, 0.35f}, {0.35f, 0.60f, 1.f}, {1.f, 0.85f, 0.25f},
                                      {0.85f, 0.40f, 1.f}, {0.30f, 0.95f, 0.95f}, {1.f, 0.55f, 0.15f}, {0.95f, 0.95f, 0.95f}};
        r = C[c & 7][0]; g = C[c & 7][1]; b = C[c & 7][2];
    }
    void addWaypointAtMapCenter() {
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
    bool wpMarkerTap(float x, float y) {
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
    void wpPopupGeo(float& px, float& py, float& pw, float& ph, float bx[5], float& by, float& bw, float& bh) const {
        float mx, my, mw, mh;
        mapRect(mx, my, mw, mh);
        pw = std::min(mw * 0.92f, H * 1.25f); ph = H * 0.30f;
        px = mx + (mw - pw) * 0.5f; py = my + mh * 0.5f - ph * 0.5f;
        const float g = H * 0.012f;
        bw = (pw - 6 * g) / 5.f; bh = H * 0.075f; by = py + ph - bh - g;
        for (int i = 0; i < 5; ++i) bx[i] = px + g + float(i) * (bw + g);
    }
    void drawWpPopup() {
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
        drawTextShadowC(c, px + pw * 0.5f, py + H * 0.03f + np * 7.f + H * 0.025f, cp, 0.85f, 0.85f, 0.88f);
        const char* L[5] = {w.on ? "IN DER WELT: AN" : "IN DER WELT: AUS", "NAME", "FARBE", "LOESCHEN", "OK"};
        const float bp = stablePx([&](std::vector<std::string>& o) { for (const char* q : {"NAME", "FARBE", "LOESCHEN", "OK"}) o.push_back(lang::tr(q)); },
                                  bw * 0.85f, std::floor(H * 0.0062f));
        for (int i = 0; i < 5; ++i) {
            const bool on = i == 0 && w.on;
            if (i == 3) bevel(bx[i], by, bw, bh, 0.55f, 0.22f, 0.22f, 1.f);
            else if (on) bevel(bx[i], by, bw, bh, 0.20f, 0.55f, 0.25f, 1.f);
            else if (i == 2) bevel(bx[i], by, bw, bh, r * 0.6f, g * 0.6f, b * 0.6f, 1.f);
            else bevel(bx[i], by, bw, bh, 0.42f, 0.42f, 0.45f, 1.f);
            if (i == 0) {  // zweizeilig: IN DER WELT / AN bzw. AUS
                const char* l1 = "IN DER WELT";
                const char* l2 = w.on ? "AN" : "AUS";
                const float p0 = std::min(bp, fitPx(l1, bw * 0.85f, bp));
                drawTextShadowC(l1, bx[i] + bw * 0.5f, by + bh * 0.5f - 8.f * p0, p0, 1.f, 1.f, 1.f);
                drawTextShadowC(l2, bx[i] + bw * 0.5f, by + bh * 0.5f + p0, p0, 1.f, 1.f, 1.f);
                continue;
            }
            drawTextShadowC(L[i], bx[i] + bw * 0.5f, by + (bh - 7 * bp) * 0.5f, bp, 1.f, 1.f, 1.f);
        }
    }
    void wpPopupTap(float x, float y) {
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
    // ----- Bildschirmtastatur (A-Z, 0-9, Leerzeichen, Löschen, OK) -----
    struct Key { const char* label; char ch; float x, y, w, h; };  // ch: 0 = OK, 8 = Löschen
    std::vector<Key> keyboardKeys() const {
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
    void drawKeyboard() {
        const auto K = keyboardKeys();
        const float top = K.front().y - H * 0.11f, l = K.front().x - H * 0.02f, rgt = K[9].x + K[9].w + H * 0.02f;
        panelBox(l, top, rgt - l, H - top - H * 0.01f);
        std::string shown = kbText + ((int(now() * 2.0) & 1) ? "_" : " ");  // ab 1.68 Uhr der App (blinkt auch im Menü)
        const float tp = fitPx(shown.c_str(), rgt - l - H * 0.04f, std::floor(H * 0.0075f));
        drawTextShadowC(shown.c_str(), (l + rgt) * 0.5f, top + H * 0.03f, tp, 1.f, 1.f, 1.f);
        const float kp = std::max(1.f, std::floor(H * 0.0062f));
        for (const Key& k : K) {
            bevel(k.x, k.y, k.w, k.h, k.ch == 0 ? 0.20f : 0.42f, k.ch == 0 ? 0.55f : 0.42f, k.ch == 0 ? 0.25f : 0.45f, 1.f);
            drawText(k.label, k.x + (k.w - textW(k.label, kp)) * 0.5f, k.y + (k.h - 7 * kp) * 0.5f, kp, 1.f, 1.f, 1.f, 1.f);
        }
    }
    void keyboardTap(float x, float y) {
        for (const Key& k : keyboardKeys()) {
            if (x < k.x || x > k.x + k.w || y < k.y || y > k.y + k.h) continue;
            sfx.playFx(FX_CLICK, 0.4f);
            if (k.ch == 8) { if (!kbText.empty()) kbText.pop_back(); }
            else if (k.ch == 0) {
                while (!kbText.empty() && kbText.back() == ' ') kbText.pop_back();
                if (kbFor == 1) newCfg.name = kbText;  // ab 1.68: Name einer Welt (leer = "WELT n")
                else if (kbFor == 2) setBookSearch(kbText);  // ab 1.95 Rezeptsuche
                else if (kbFor == 3 || kbFor == 4) { const int fw = kbFor; kbOpen = false; kbFor = 0; mpKeyboardDone(fw, kbText); return; }  // ab 2.03 Name, Adresse
                else if (wpEdit >= 0 && wpEdit < int(waypoints.size()) && !kbText.empty()) waypoints[size_t(wpEdit)].name = kbText;
                kbOpen = false;
                if (kbFor == 0) needsSave = true;
                kbFor = 0;
            } else if (int(kbText.size()) < (kbFor == 1 ? WORLD_NAME_MAX : kbFor == 3 ? PLAYER_NAME_MAX : kbFor == 4 ? 15 : WP_NAME_MAX) && !(k.ch == ' ' && kbText.empty()) &&
                       !(kbFor == 4 && !(std::isdigit(uint8_t(k.ch)) || k.ch == '.'))) kbText.push_back(k.ch);  // ab 2.03 Adresse: nur Ziffern und Punkte
            if (kbFor == 2 && kbOpen) setBookSearch(kbText);  // ab 1.95: die Liste filtert schon beim Tippen
            return;
        }
    }
    // In der Welt: eingeschaltete Wegpunkte und das eigene Grab, durch Wände sichtbar, mit Entfernung
    void drawWaypointWorldOne(float wx, float wy, float wz, const char* name, float r, float g, float b) {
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
    void drawWaypointsWorld() {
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
    // ab 1.67: Zusatzblöcke K.. (Länge vorneweg, damit unbekannte übersprungen werden können)
    void saveExtraBlocks(std::vector<uint8_t>& buf) {
        auto block = [&](char tag, const std::vector<uint8_t>& d) {
            buf.insert(buf.end(), {'F', 'C', 'X', uint8_t(tag)});
            putU32(buf, uint32_t(d.size()));
            buf.insert(buf.end(), d.begin(), d.end());
        };
        std::vector<uint8_t> d;
        d.clear(); putF32(d, mana); block('K', d);
        d.clear(); serializeGlowsticks(d); block('L', d);
        d.clear(); serializeWaypoints(d); block('M', d);
        d.clear(); d.push_back(uint8_t(HP_SCALE)); block('S', d);  // ab 1.69: Leben/Mana in zehnfachen Einheiten
        d.clear(); wx.save([&](float v) { putF32(d, v); }, [&](uint32_t v) { putU32(d, v); }); block('W', d);  // ab 1.73: Wetter
        d.clear(); serializeFurnaces(d, polymers); block('P', d);  // ab 1.73: Polymerisatoren
        d.clear(); serializeRafts(d); block('R', d);  // ab 1.74: Flöße
        d.clear(); serializeCave175(d); block('Q', d);
        d.clear(); for (int k = 0; k < 3; ++k) putU32(d, uint32_t(lastPortal[k])); block('Y', d);  // ab 1.81: Schwefelloch, durch das man in die Schwefeltiefe kam
        d.clear(); (world.isSulfurWorld() ? world : otherWorld).serializeSdVer(d); block('V', d);  // ab 1.85: Stand des Generators je Chunk der Schwefeltiefe (ab 1.86 aus deren Welt)
        d.clear(); serializeFurnaces(d, crushers); block('Z', d);  // ab 1.76: Zerkleinerer  // ab 1.75: Spinnenkette, Nachtsicht, besiegte Spinnenköniginnen
        d.clear(); d.push_back(uint8_t(world.isSulfurWorld() ? 1 : 0)); otherWorld.serialize(d); block('X', d);  // ab 1.86: die andere Welt
        d.clear(); serializeRecipeKnowledge(d); block('N', d);  // ab 1.93: freigeschaltete Rezepte
        d.clear(); putU32(d, uint32_t(wardensDone.size())); for (int64_t k : wardensDone) { putU32(d, uint32_t(uint64_t(k) >> 32)); putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); } block('U', d);  // ab 1.86 besiegte Basaltkönig
        noteWardenHp();
        d.clear(); putU32(d, uint32_t(wardenHpLeft.size()));
        for (const auto& [k, v] : wardenHpLeft) { putU32(d, uint32_t(uint64_t(k) >> 32)); putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); putF32(d, v); }
        block('O', d);  // ab 1.94 Leben angeschlagener Basaltkönige
        d.clear(); putStack(d, inv.acc[6]); putStack(d, inv.acc[7]);
        block('T', d);  // ab 1.95 Accessoire-Plätze 6 und 7
        d.clear(); { uint64_t m = 0; for (int i = 0; i < INV_SLOTS && i < 64; ++i) if (inv.fav[i] && !inv.slots[i].empty()) m |= uint64_t(1) << i; putU32(d, uint32_t(m)); putU32(d, uint32_t(m >> 32)); }
        block('a', d);  // ab 1.95 Favoriten (Kleinbuchstaben: alle Großbuchstaben sind vergeben; ältere Stände hören hier auf zu lesen, es ist der letzte Block)
    }
    bool loadExtraBlock(char tag, const uint8_t*& q, const uint8_t* e) {
        uint32_t n;
        if (!getU32(q, e, n) || uint32_t(e - q) < n) return false;
        const uint8_t* p = q;
        const uint8_t* pe = q + n;
        q += n;
        if (tag == 'K') { float m; if (getF32(p, pe, m) && std::isfinite(m)) mana = std::max(0.f, std::min(MANA_MAX, m)); }
        else if (tag == 'N') deserializeRecipeKnowledge(p, pe);  // ab 1.93
        else if (tag == 'L') deserializeGlowsticks(p, pe);
        else if (tag == 'M') deserializeWaypoints(p, pe);
        else if (tag == 'S') loadedScaled = p < pe && *p >= 5;  // ab 1.69
        else if (tag == 'P') { FurnaceMap pm; if (deserializeFurnaces(p, pe, pm)) polymers = pm; }  // ab 1.73
        else if (tag == 'R') deserializeRafts(p, pe);  // ab 1.74
        else if (tag == 'Q') deserializeCave175(p, pe);  // ab 1.75
        else if (tag == 'Z') { FurnaceMap cm; if (deserializeFurnaces(p, pe, cm)) crushers = cm; }  // ab 1.76
        else if (tag == 'V') { if (world.deserializeSdVer(p, pe)) loadedSdVer = true; }  // ab 1.85 (gehört zur Schwefeltiefe, siehe splitWorldsAfterLoad)
        else if (tag == 'U') {  // ab 1.86
            uint32_t n2, a, b;
            if (getU32(p, pe, n2) && n2 < 100000) for (uint32_t i = 0; i < n2 && getU32(p, pe, a) && getU32(p, pe, b); ++i) wardensDone.insert(int64_t((uint64_t(a) << 32) | b));
        }
        else if (tag == 'a') {  // ab 1.95 Favoriten
            uint32_t lo, hi;
            if (getU32(p, pe, lo) && getU32(p, pe, hi)) { const uint64_t m = uint64_t(lo) | uint64_t(hi) << 32; for (int i = 0; i < INV_SLOTS && i < 64; ++i) loadedFav[i] = (m >> i) & 1; }
        }
        else if (tag == 'T') {  // ab 1.95 Accessoire-Plätze 6 und 7
            for (int k = 6; k < 8; ++k) { Stack s; if (getStack(p, pe, s) && (s.empty() || isAccessory(s))) loadedAcc[k] = s; }
        }
        else if (tag == 'O') {  // ab 1.94
            uint32_t n2, a, b; float v;
            if (getU32(p, pe, n2) && n2 < 100000)
                for (uint32_t i = 0; i < n2 && getU32(p, pe, a) && getU32(p, pe, b) && getF32(p, pe, v); ++i)
                    if (std::isfinite(v) && v > 0.f) wardenHpLeft[int64_t((uint64_t(a) << 32) | b)] = v;
        }
        else if (tag == 'X' && p < pe) {  // ab 1.86: die andere Welt (Oberwelt bzw. Schwefeltiefe) und welche gerade betreten ist
            const bool act = *p++ != 0;
            if (otherWorld.deserialize(p, pe)) { loadedWorldX = true; loadedActiveSulfur = act; }
        }
        else if (tag == 'Y') { uint32_t a, b, c; if (getU32(p, pe, a) && getU32(p, pe, b) && getU32(p, pe, c)) lastPortal = {int(a), int(b), int(c)}; }  // ab 1.81
        else if (tag == 'W') wx.load([&](float& v) { return getF32(p, pe, v); }, [&](uint32_t& v) { return getU32(p, pe, v); });  // ab 1.73: Wetter
        return true;  // unbekannte Blöcke werden übersprungen
    }
    bool loadedSdVer = false;   // ab 1.85: Spielstand kennt den Stand der Schwefeltiefe je Chunk (Block 'V')
    bool loadedWorldX = false, loadedActiveSulfur = false;  // ab 1.86: Spielstand mit zwei Welten (Block 'X')
    bool loadedScaled = false;  // ab 1.69: Spielstand hat schon zehnfache Leben/Mana (Block 'S'); sonst wird umgerechnet
    bool loadGame() {
        saver.wait();  // ab 1.66: ein noch laufender Hintergrund-Speichervorgang muss fertig sein
        FILE* f = fopen(slotPath(curSlot).c_str(), "rb");
        if (!f) return false;
        std::vector<uint8_t> buf;
        uint8_t chunkBuf[4096];
        size_t n;
        while ((n = fread(chunkBuf, 1, sizeof chunkBuf, f)) > 0) buf.insert(buf.end(), chunkBuf, chunkBuf + n);
        fclose(f);
        return loadGameFrom(buf);
    }
    // ab 2.03 ausgelagert: Spielstand aus dem Speicher lesen (Datei oder, im Mehrspieler, vom Gastgeber)
    bool loadGameFrom(const std::vector<uint8_t>& buf) {
        loadedScaled = false;
        loadedSdVer = false;  // ab 1.85
        loadedWorldX = loadedActiveSulfur = false;
        wardensDone.clear(); wardenHpLeft.clear(); rewardMsgUntil = -1.0;
        resetRecipeKnowledge(true);  // ab 1.93: Spielstände ohne Block N (ältere Versionen) zeigen alle Rezepte
        loadedRafts.clear(); loadedRaftRide = -1;  // ab 1.74
        for (auto& a : loadedAcc) a = Stack();  // ab 1.95 (vorher Spinnen- und Schwefelkette)
        for (bool& f : loadedFav) f = false;
        nightVisionT = 0.f; queensDone.clear();  // ab 1.75
        soupT = 0.f;  // ab 1.78

        const uint8_t* p = buf.data();
        const uint8_t* e = p + buf.size();
        if (buf.size() < 4) return false;
        // VXL6: aktuelles Gelände. Ältere Spielstände (VXL2-5) gehören zu einem anderen Gelände und werden verworfen.
        if (std::memcmp(p, "VXL6", 4) != 0) return false;
        const bool v5 = true, v4 = true, v3 = false;
        p += 4;
        uint32_t seed;
        float x, y, z, yw, pt;
        if (!getU32(p, e, seed) || seed != world.seed() || !getF32(p, e, x) || !getF32(p, e, y) ||
            !getF32(p, e, z) || !getF32(p, e, yw) || !getF32(p, e, pt) || p >= e)
            return false;
        uint8_t sel = *p++;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(yw) ||
            !std::isfinite(pt) || std::fabs(x) > 1e6f || std::fabs(z) > 1e6f || y < 0.f || y > CY + 20.f)
            return false;
        Inventory loaded;
        FurnaceMap loadedF;
        ChestMap loadedC;
        Chest loadedPh;  // ab 1.54 Phantomtruhe
        std::vector<Balloon> loadedBalloons;  // ab 1.61
        int loadedRide = -1;
        RecyclerMap loadedR;
        if ((v4 || v3) && !Inventory::deserialize(p, e, loaded, v3)) return false;  // v3: altes Format ohne Abnutzung
        if (v4 && !deserializeFurnaces(p, e, loadedF)) return false;
        if (v5 && !deserializeChests(p, e, loadedC)) return false;
        if (!world.deserialize(p, e)) return false;
        float loadedTime = 120.f;
        std::vector<Sapling> loadedSap;
        if (e - p >= 12 && std::memcmp(p, "FCX1", 4) == 0) {  // optionaler Zusatzblock
            p += 4;
            float tm = 0;
            uint32_t n = 0;
            if (getF32(p, e, tm) && getU32(p, e, n) && n < 100000) {
                if (std::isfinite(tm)) loadedTime = daynight::wrapTime(tm);
                for (uint32_t k = 0; k < n; ++k) {
                    uint32_t ux, uy, uz;
                    float rem;
                    if (!getU32(p, e, ux) || !getU32(p, e, uy) || !getU32(p, e, uz) || !getF32(p, e, rem)) break;
                    if (uy < uint32_t(CY) && std::isfinite(rem)) loadedSap.push_back({int(ux), int(uy), int(uz), std::min(600.f, std::max(1.f, rem))});
                }
            }
        }

        // optionaler Zusatzblock ab 1.4 (fehlt er, gilt: volles Leben, keine Rüstung, Startpunkt unbekannt)
        float lhp = MAX_HP, lburn = 0.f, lsx = 8.5f, lsy = 70.f, lsz = 8.5f;
        uint8_t lflags = 0;
        Stack larmor[4];
        uint8_t lgod = 0;
        std::vector<std::array<int, 3>> lcores;  // Respawnkerne (ab 1.26)
        GraveMap lgraves;                         // Grabsteine (ab 1.27)
        std::vector<Mob> lmobs;                   // Tiere (ab 1.29)
        std::unordered_set<int64_t> lspawned;  // Gottmodus (Bit 0 alle Rohstoffe, Bit 1 unsterblich); ältere Spielstände: aus
        if (e - p >= 4 && std::memcmp(p, "FCX2", 4) == 0) {
            const uint8_t* q = p + 4;
            bool ok = getF32(q, e, lhp) && getF32(q, e, lburn) && q < e;
            if (ok) { lflags = *q++; ok = getF32(q, e, lsx) && getF32(q, e, lsy) && getF32(q, e, lsz); }
            for (int i = 0; ok && i < 4; ++i) ok = getStack(q, e, larmor[i]);
            ArmorInfo ai;
            for (int i = 0; ok && i < 4; ++i)
                if (!larmor[i].empty() && !(armorInfo(larmor[i].type, ai) && ai.slot == i)) ok = false;
            if (!ok || !std::isfinite(lhp) || !std::isfinite(lburn) || !std::isfinite(lsx) || !std::isfinite(lsy) || !std::isfinite(lsz)) {
                lhp = MAX_HP; lburn = 0.f; lflags = 0;
                for (auto& a : larmor) a = Stack();
            } else if (e - q >= 4 && std::memcmp(q, "FCX3", 4) == 0) {  // ab 1.18: fünfte Inventarreihe
                q += 4;
                Inventory t = loaded;
                if (t.deserializeExtra(q, e)) {
                    loaded = t;
                    Stack oh;  // ab 1.19: Zweithand (nur Fackeln)
                    if (e - q >= 4 && std::memcmp(q, "FCX4", 4) == 0) {
                        q += 4;
                        if (getStack(q, e, oh) && (oh.empty() || Inventory::offhandOk(oh))) loaded.offhand = oh;
                        if (e - q >= 5 && std::memcmp(q, "FCX5", 4) == 0) {  // ab 1.21: Gottmodus dieser Welt
                            lgod = q[4];
                            q += 5;
                            uint32_t n = 0;
                            if (e - q >= 8 && std::memcmp(q, "FCX6", 4) == 0 && (q += 4, getU32(q, e, n)) && n < 100000) {  // ab 1.26
                                for (uint32_t k = 0; k < n; ++k) {
                                    uint32_t a, b2, c2;
                                    if (!getU32(q, e, a) || !getU32(q, e, b2) || !getU32(q, e, c2)) break;
                                    if (int(b2) >= 0 && int(b2) < CY) lcores.push_back({int(a), int(b2), int(c2)});
                                }
                                if (e - q >= 4 && std::memcmp(q, "FCX7", 4) == 0) {  // ab 1.27: Grabsteine
                                    q += 4;
                                    GraveMap gm;
                                    if (deserializeGraves(q, e, gm)) lgraves = gm;
                                    uint32_t nm = 0;
                                    if (e - q >= 8 && std::memcmp(q, "FCX8", 4) == 0 && (q += 4, getU32(q, e, nm)) && nm <= 10000) {  // ab 1.29
                                        bool okm = true;
                                        for (uint32_t k = 0; okm && k < nm; ++k) {
                                            uint32_t ty; Mob m;
                                            okm = getU32(q, e, ty) && getF32(q, e, m.x) && getF32(q, e, m.y) && getF32(q, e, m.z) && getF32(q, e, m.yaw) && getF32(q, e, m.hp);
                                            if (okm && ty < MOB_COUNT && std::isfinite(m.x) && std::isfinite(m.y) && std::isfinite(m.z) && m.hp > 0.f) {
                                                m.type = uint8_t(ty); m.targetYaw = m.yaw; m.rng = 0x1234567u + k * 7919u;
                                                lmobs.push_back(m);
                                            }
                                        }
                                        uint32_t nc = 0;
                                        if (okm && getU32(q, e, nc) && nc < 2000000) {
                                            bool okc = true;
                                            for (uint32_t k = 0; k < nc; ++k) {
                                                uint32_t hi, lo;
                                                if (!getU32(q, e, hi) || !getU32(q, e, lo)) { okc = false; break; }
                                                lspawned.insert(int64_t((uint64_t(hi) << 32) | lo));
                                            }
                                            if (okc && e - q >= 4 && std::memcmp(q, "FCX9", 4) == 0) {  // ab 1.35: Rucksack
                                                q += 4;
                                                Stack bp, bg[Inventory::BAG_SLOTS];
                                                bool okb = getStack(q, e, bp) && (bp.empty() || bp.type == BACKPACK);
                                                for (auto& st : bg) okb = okb && getStack(q, e, st);
                                                if (okb) { loaded.backpack = bp; for (int k = 0; k < Inventory::BAG_SLOTS; ++k) loaded.bag[k] = bg[k]; }
                                                // weitere Zusatzblöcke in beliebiger Reihenfolge (ab 1.52; vorher wurde der Recycler-Block
                                                // hinter dem zweiten Kettenplatz gespeichert, aber davor erwartet und darum nie geladen)
                                                while (okb && e - q >= 4 && std::memcmp(q, "FCX", 3) == 0) {
                                                    const char tag = char(q[3]);
                                                    if (tag == 'A' || tag == 'C') {  // ab 1.36 Schmuckplatz, ab 1.44 zweiter Kettenplatz
                                                        q += 4;
                                                        Stack jw;
                                                        if (!getStack(q, e, jw)) break;
                                                        if (jw.empty() || isAccessory(jw)) (tag == 'A' ? loaded.acc[0] : loaded.acc[1]) = jw;
                                                    } else if (tag == 'G') {  // ab 1.61: dritter Kettenplatz
                                                        q += 4;
                                                        Stack jw;
                                                        if (!getStack(q, e, jw)) break;
                                                        if (jw.empty() || isAccessory(jw)) loaded.acc[2] = jw;
                                                    } else if (tag == 'H') {  // ab 1.61: Heißluftballons
                                                        q += 4;
                                                        if (!deserializeBalloons(q, e, loadedBalloons, loadedRide)) break;
                                                    } else if (tag == 'I') {  // ab 1.62: letzter Tod
                                                        q += 4;
                                                        uint32_t u[3];
                                                        if (!getU32(q, e, u[0]) || !getU32(q, e, u[1]) || !getU32(q, e, u[2])) break;
                                                        lastDeath = {int(u[0]), int(u[1]), int(u[2])};
                                                    } else if (tag == 'B') {  // ab 1.38: Recycler
                                                        q += 4;
                                                        RecyclerMap lr;
                                                        if (!deserializeRecyclers(q, e, lr)) break;
                                                        loadedR = lr;
                                                    } else if (tag == 'D') {  // ab 1.52: Truhenplätze 25-32
                                                        q += 4;
                                                        if (!deserializeChestsExtra(q, e, loadedC)) break;
                                                    } else if (tag == 'E') {  // ab 1.54: Phantomtruhe
                                                        q += 4;
                                                        Chest ph;
                                                        bool okp = true;
                                                        for (auto& st : ph.slots) okp = okp && getStack(q, e, st);
                                                        if (!okp) break;
                                                        loadedPh = ph;
                                                    } else if (tag == 'F') {  // ab 1.56: Karte
                                                        q += 4;
                                                        if (!worldMap.deserialize(q, e)) break;
                                                    } else if (tag == 'J') {  // ab 1.67: vierter Kettenplatz
                                                        q += 4;
                                                        Stack jw;
                                                        if (!getStack(q, e, jw)) break;
                                                        if (jw.empty() || isAccessory(jw)) loaded.acc[3] = jw;
                                                    } else if ((tag >= 'K' && tag <= 'Z') || (tag >= 'a' && tag <= 'z')) {  // ab 1.67: weitere Zusatzblöcke (Mana, Leuchtstäbe, Wegpunkte); ab 1.95 auch Kleinbuchstaben
                                                        q += 4;
                                                        if (!loadExtraBlock(tag, q, e)) break;
                                                    } else break;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }  // fehlerhaft: Reihe bleibt leer
            }
        }
        for (int i = 0; i < 4; ++i) loaded.armor[i] = larmor[i];
        if (!loadedScaled) {  // ab 1.69: Spielstand aus 1.68 oder älter -> Leben, Tierleben und Mana zehnfach
            lhp *= HP_SCALE;
            for (Mob& m : lmobs) m.hp *= HP_SCALE;
            mana = std::min(MANA_MAX, mana * HP_SCALE);
        }
        hp = std::min(MAX_HP, std::max(0.f, lhp));
        burnT = std::min(8.f, std::max(0.f, lburn));
        spawnKnown = (lflags & 1) != 0;
        dead = (lflags & 2) != 0 || hp <= 0.05f * HP_SCALE;
        if (dead) hp = 0.f;
        spawnX = lsx; spawnY = lsy; spawnZ = lsz;

        inv = loaded;
        for (int k = 4; k < Inventory::ACC_SLOTS; ++k) { inv.acc[k] = loadedAcc[k]; loadedAcc[k] = Stack(); }
        for (int i = 0; i < INV_SLOTS; ++i) { inv.fav[i] = loadedFav[i] && !inv.slots[i].empty(); loadedFav[i] = false; }  // ab 1.95  // ab 1.95 (4, 5 vorher Spinnen- und Schwefelkette)
        (void)lgod;
        respawnCores = lcores;
        graves = lgraves;
        mobs = lmobs;
        if (!loadedSdVer) {  // ab 1.85: Spielstand bis 1.84: was schon erkundet war, bleibt so, wie es mit 1.84 erzeugt wurde
            auto old = [&](int64_t k) { world.forceSdVer(int(k >> 32), int(int32_t(uint32_t(uint64_t(k) & 0xFFFFFFFFu))), sulfur::SD_VER_OLDEST); };
            world.markSavedSdOld();
            for (const auto& kv : worldMap.tiles) old(kv.first);  // erkundete Chunks (Karte)
            for (int64_t k : lspawned) old(k);                     // schon bevölkerte Chunks
            // nur das Schwefelloch selbst bekommt die neue, frei stehende Form, wenn dort nichts verändert wurde
            for (int cx = World::floorDiv(sulfur::SD_PORTAL_X - 9, CX); cx <= World::floorDiv(sulfur::SD_PORTAL_X + 9, CX); ++cx)
                for (int cz = World::floorDiv(sulfur::SD_PORTAL_Z - 9, CZ); cz <= World::floorDiv(sulfur::SD_PORTAL_Z + 9, CZ); ++cz) {
                    const Chunk* c = world.find(cx, cz);
                    if ((!c || !c->edited) && !world.isParked(cx, cz)) world.forceSdVer(cx, cz, sulfur::SD_VER_LATEST);
                }
        }
        spawnedChunks = lspawned;  // die Einstellungen der Welt stehen in worldN.cfg (startSlot); das Flag-Byte bleibt für ältere Versionen
        worldTime = loadedTime;
        saplings = loadedSap;
        furnaces = loadedF;
        chests = loadedC;
        phantomChest = loadedPh;
        balloons = loadedBalloons;
        riding = (loadedRide >= 0 && loadedRide < int(balloons.size())) ? loadedRide : -1;
        if (loadedRaftRide >= 0 && loadedRaftRide < int(loadedRafts.size())) riding = int(balloons.size()) + loadedRaftRide;  // ab 1.74
        balloons.insert(balloons.end(), loadedRafts.begin(), loadedRafts.end());
        loadedRafts.clear(); loadedRaftRide = -1;
        recyclers = loadedR;
        ashSkyInit = false; butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear(); corpses.clear();
        pos = {x, y, z};
        yaw = yw;
        pitch = std::max(-1.5f, std::min(1.5f, pt));
        selected = sel < SLOTS ? sel : 0;
        vy = 0;
        fallPeak = pos.y;
        if (riding >= 0) { const Balloon& b = balloons[size_t(riding)]; pos = b.isRaft() ? raftDeckPos(b) : V3{b.x, b.y + BAL_FLOOR, b.z}; fallPeak = pos.y; }  // ab 1.61: wieder im Korb (ab 1.74 auf dem Floß)
        splitWorldsAfterLoad();
        return true;
    }
    // ab 1.85: nach dem Laden die beiden Welten einrichten. Ältere Spielstände hatten nur eine Welt, in der die Schwefeltiefe weit
    // im Osten lag: deren Chunks wandern in die Schwefeltiefe. Tiere, Gegenstände und Ballons kommen nach ihrer Lage in ihre Welt.
    void splitWorldsAfterLoad() {
        bool actSulfur;
        if (loadedWorldX) {
            actSulfur = loadedActiveSulfur;
            if (!actSulfur) otherWorld.takeSdVerFrom(world);  // Block 'V' wurde in world gelesen, gehört aber zur Schwefeltiefe
        } else {
            world.moveChunksTo(otherWorld, [](int cx) { return sulfur::inZoneChunk(cx) || sulfur::borderChunk(cx) || cx * 16 >= sulfur::SD_X1; });
            otherWorld.takeSdVerFrom(world);
            actSulfur = sulfur::inZoneX(int(std::floor(pos.x)));
            if (actSulfur) std::swap(world, otherWorld);
        }
        world.setWorldMode(actSulfur ? wgen::Gen::WM_SULFUR : wgen::Gen::WM_OVERWORLD);
        otherWorld.setWorldMode(actSulfur ? wgen::Gen::WM_OVERWORLD : wgen::Gen::WM_SULFUR);
        otherWorld.setTerrain(world.terrain());
        otherMobs.clear(); otherDrops.clear(); otherBalloons.clear();
        auto inAct = [&](float x) { return sulfur::inZoneX(int(std::floor(x))) == actSulfur; };
        for (size_t i = 0; i < mobs.size();) { if (!inAct(mobs[i].x)) { otherMobs.push_back(mobs[i]); mobs.erase(mobs.begin() + long(i)); } else ++i; }
        std::vector<Balloon> keep;
        int newRide = -1;
        for (size_t i = 0; i < balloons.size(); ++i) {
            if (inAct(balloons[i].x)) { if (int(i) == riding) newRide = int(keep.size()); keep.push_back(balloons[i]); }
            else otherBalloons.push_back(balloons[i]);
        }
        balloons = keep; riding = newRide;
    }
    // ab 1.85: in die andere Welt wechseln (Portal, Wiederbeleben). Danach zeigt der Ladebildschirm den Aufbau der Umgebung.
    bool switchWorld(bool toSulfur) {
        if (world.worldMode() == wgen::Gen::WM_AUTO || world.isSulfurWorld() == toSulfur) return false;  // (Prüfungen mit einer Welt)
        clearGpu();
        mapPending.clear(); snapCache.clear(); chunkAct.clear();
        ++genEpoch;  // laufende Aufträge der alten Welt verwerfen
        workers.gen.clear(); workers.gen2.clear(); workers.mesh.clear(); workers.mesh2.clear(); workers.edit.clear(); pendingEdit.clear(); heldEdits.clear();
        pendingGen.clear(); pendingMesh.clear();
        std::swap(world, otherWorld);
        otherWorld.unloadFar(1 << 28, 1 << 28, 0);  // von der verlassenen Welt bleiben nur die veränderten Chunks
        for (size_t i = 0; i < mobs.size();) { if (mobs[i].type == MOB_QUEEN || mobs[i].type == MOB_WARDEN) { mobs[i] = mobs.back(); mobs.pop_back(); } else ++i; }
        std::swap(mobs, otherMobs); std::swap(drops, otherDrops); std::swap(balloons, otherBalloons);
        riding = -1;
        particles.clear(); mistOrbs.clear(); corpses.clear(); dmgNums.clear(); spells.clear(); bolts.clear(); glowProj.clear();
        butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear();
        leafQ = decltype(leafQ)(); leafQueued.clear();
        ashSkyInit = false;
        loadOrderYaw = 1e9f;
        return true;
    }
    int travelLoad = 0;  // ab 1.85: Ladebildschirm beim Weltwechsel (1 in die Schwefeltiefe, 2 in die Oberwelt)
    void beginTravelLoading(int kind) {
        preload.clear(); preloadIdx = 0;
        loadExisting = true; startBiome = -1;
        loadStage = 2;
        loadMeshDone = loadMeshTotal = 0;
        loadT0 = now();
        travelLoad = kind;
        mode = Mode::LOADING;
    }
    // ----- Heißluftballons speichern (ab 1.61) -----
    void serializeBalloons(std::vector<uint8_t>& buf) const {  // ab 1.74 nur die Ballons (Flöße im Zusatzblock 'R')
        uint32_t n = 0; int ride = -1;
        for (size_t i = 0; i < balloons.size(); ++i) if (!balloons[i].isRaft()) { if (int(i) == riding) ride = int(n); ++n; }
        putU32(buf, n);
        for (const Balloon& b : balloons) if (!b.isRaft()) { putF32(buf, b.x); putF32(buf, b.y); putF32(buf, b.z); }
        putU32(buf, uint32_t(ride + 1));
    }
    // ab 1.74 Flöße: Anzahl, je Floß Lage, Ausrichtung und Holzart, dann das Floß, auf dem man steht (+1, 0 = keins)
    void serializeRafts(std::vector<uint8_t>& d) const {
        uint32_t n = 0; int ride = -1;
        for (size_t i = 0; i < balloons.size(); ++i) if (balloons[i].isRaft()) { if (int(i) == riding) ride = int(n); ++n; }
        putU32(d, n);
        for (const Balloon& b : balloons)
            if (b.isRaft()) { putF32(d, b.x); putF32(d, b.y); putF32(d, b.z); putF32(d, b.yaw); d.push_back(b.wood); }
        putU32(d, uint32_t(ride + 1));
    }
    std::vector<Balloon> loadedRafts;
    int loadedRaftRide = -1;
    // ----- ab 1.75: Zusatzblock Q (Spinnenkette, Nachtsicht in Sekunden, besiegte Spinnenköniginnen je Nest) -----
    Stack loadedAcc[Inventory::ACC_SLOTS];
    bool loadedFav[INV_SLOTS] = {};  // ab 1.95  // ab 1.95 Accessoire-Plätze 4..7 aus den Blöcken Q und T (0..3 bleiben ungenutzt)
    // ab 1.76 Essen über den Knopf ESSEN: die Figur isst EAT_TIME Sekunden lang (Kauen, Krümel), erst dann wirkt es.
    // Wer den Platz wechselt, das Inventar öffnet oder den Stapel verliert, bricht ab und behält das Stück.
    static constexpr float EAT_TIME = 1.25f;
    // ab 1.87 Chitinverband ebenso über einen Knopf (VERBINDEN) an derselben Stelle: Anlegen dauert BANDAGE_TIME (doppelt so lang),
    // die Hand wickelt den Verband in Kreisen um den Arm, erst dann heilt er. Antippen des Bildschirms legt ihn nicht mehr an.
    static constexpr float BANDAGE_TIME = 2.5f;
    static bool isBandage(const Stack& s) { return !s.empty() && s.type == CHITIN_BANDAGE; }
    float eatDur() const { return isBandage(eatStack) ? BANDAGE_TIME : EAT_TIME; }
    float eatT = -1.f;   // < 0: isst gerade nicht
    int eatSlot = -1, eatChews = 0;
    Stack eatStack;
    float eatCrumbT = 0.f;
    static bool edible(const Stack& s) { return !s.empty() && (isX(s, XI_MUSHROOM) || vegKind(s) >= 0 || isX(s, XI_SOUP) || (foodHeal(s.type) > 0 && s.type != CHITIN_BANDAGE)); }
    bool eatUseful(const Stack& s) const { return isX(s, XI_MUSHROOM) || isX(s, XI_SOUP) || hp < MAX_HP; }  // satt: Fleisch, Fisch, Gemüse bringen nichts, Leuchtpilz und Suppe immer
    bool showEatBtn() const { return !invOpen && !dead && riding < 0 && !seated && !noclip && (edible(inv.slots[selected]) || isBandage(inv.slots[selected])); }
    void startEat() {
        const Stack& s = inv.slots[selected];
        if (eatT >= 0.f || !(edible(s) || isBandage(s))) return;
        if (!eatUseful(s)) { sfx.playFx(FX_CLICK, 0.25f); return; }
        eatT = 0.f; eatSlot = selected; eatStack = s; eatChews = 0; eatCrumbT = 0.f;
    }
    void updateEating(float dt) {
        if (eatT < 0.f) return;
        const Stack& s = inv.slots[selected];
        if (selected != eatSlot || s.empty() || s.type != eatStack.type || s.dmg != eatStack.dmg || invOpen || dead || riding >= 0 || seated) { eatT = -1.f; return; }
        eatT += dt;
        if (isBandage(eatStack)) {  // ab 1.87 Verband: bei jeder Windung ein leises Rascheln, keine Krümel
            static const float WRAP[4] = {0.25f, 0.85f, 1.45f, 2.05f};
            while (eatChews < 4 && eatT >= WRAP[eatChews]) { sfx.play(SM_LEAVES, SK_STEP, 0.30f); ++eatChews; }
        } else {
            static const float CHEW[3] = {0.10f, 0.50f, 0.90f};
            while (eatChews < 3 && eatT >= CHEW[eatChews]) { sfx.playRec(REC_EAT, 0.50f + 0.08f * frand()); ++eatChews; }
            eatCrumbT -= dt;
            if (eatCrumbT <= 0.f && eatT > 0.08f) { spawnEatCrumbs(3); eatCrumbT = 0.14f; }
        }
        if (eatT >= eatDur()) { eatT = -1.f; finishEat(); }
    }
    void spawnEatCrumbs(int count) {  // Krümel aus dem Bild des Essens, vor dem Mund
        if (lowPerf) count = 1;
        const float invN = 1.f / ATLAS_N;
        const V3 f = forward();
        const V3 m{pos.x + f.x * 0.32f, pos.y + EYE_H - 0.22f, pos.z + f.z * 0.32f};
        float lt, tl, bl;
        approxLight(m.x, m.y, m.z, lt, tl, bl);
        const int tile = iconTile(eatStack.type, eatStack.dmg);
        for (int i = 0; i < count; ++i) {
            Particle q;
            q.p = {m.x + (frand() - 0.5f) * 0.12f, m.y + (frand() - 0.5f) * 0.06f, m.z + (frand() - 0.5f) * 0.12f};
            q.v = {f.x * 0.8f + (frand() - 0.5f) * 1.2f, 0.6f + frand() * 1.0f, f.z * 0.8f + (frand() - 0.5f) * 1.2f};
            q.life = 0.35f + 0.25f * frand();
            q.size = 0.025f + 0.02f * frand();
            const int rx = 1 + int(frand() * 1.99f), ry = 1 + int(frand() * 1.99f);  // aus der Mitte des Bilds (dort ist es nicht durchsichtig)
            q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
            q.lt = lt; q.tl = std::max(tl, bl);
            particles.push_back(q);
        }
        if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
    }
    void finishEat() {
        const Stack& s = inv.slots[selected];
        if (isBandage(s)) {  // ab 1.87 Chitinverband: alle fehlenden Lebenspunkte, zählt nicht als Mahlzeit
            hp = std::min(MAX_HP, hp + float(foodHeal(CHITIN_BANDAGE)) * HP_SCALE);
            inv.consume(selected);
            sfx.playFx(FX_POP, 0.6f);
            needsSave = true;
            return;
        }
        if (isX(s, XI_MUSHROOM)) {  // ab 1.75 Leuchtpilz: 4 Minuten Nachtsicht und 10 HP
            nightVisionT = NIGHT_VISION_S;
            hp = std::min(MAX_HP, hp + 1.f * HP_SCALE);
        } else if (vegKind(s) >= 0) {  // ab 1.78 Gemüse: 10 HP
            hp = std::min(MAX_HP, hp + VEG_HEAL);
        } else if (isX(s, XI_SOUP)) {  // ab 1.78 Gemüsesuppe: 100 HP, einen Tag lang 15 % stärker und schneller
            hp = std::min(MAX_HP, hp + SOUP_HEAL);
            soupT = SOUP_TIME;
        } else {
            hp = std::min(MAX_HP, hp + float(foodHeal(s.type)) * HP_SCALE);  // ab 1.69 zehnfach
        }
        ++stats.meals;
        inv.consume(selected);
        sfx.playFx(FX_POP, 0.45f);
        needsSave = true;
    }
    float eatBtnX() const { return exitBtnX(); }
    float eatBtnY() const { return exitBtnY(); }
    // ----- ab 1.80 Gießkanne: Knopf GIESSEN über dem Sprung-Knopf (an der Stelle von ESSEN). Die Figur kippt die Kanne
    // WATER_TIME Sekunden lang, Wasser rinnt aus dem Ausguss; auf halbem Weg wird ein Feld von 3 x 3 Blöcken um die anvisierte
    // Stelle nass: Erde mit freier Oberseite (auch unter Gemüse und Baumwolle). Nasse Erde ist dunkler; Gemüse darauf wächst
    // 30 % schneller. Sie trocknet, wenn die Pflanze die nächste Stufe erreicht, nackte Erde nach einer Weile von selbst.
    // Regen macht Beete unter freiem Himmel ebenso nass.
    static constexpr float WATER_TIME = 1.2f, WATER_AT = 0.62f, WET_GROWTH = 1.3f;
    float waterT = -1.f;  // < 0: gießt gerade nicht
    int waterSlot = -1;
    bool waterDone = false, waterHasTarget = false;
    int waterX = 0, waterY = 0, waterZ = 0;
    float rainWetT = 0.f;
    bool holdingCan() const { return isX(inv.slots[selected], XI_CAN); }
    bool showWaterBtn() const { return !invOpen && !dead && riding < 0 && !seated && !noclip && holdingCan(); }
    float waterBtnX() const { return exitBtnX(); }
    float waterBtnY() const { return exitBtnY(); }
    float canTilt() const {  // 0 = aufrecht, 1 = ganz gekippt (Ausguss nach unten)
        if (waterT < 0.f) return 0.f;
        const float a = std::min(1.f, waterT / 0.22f), b = std::min(1.f, std::max(0.f, (WATER_TIME - waterT) / 0.25f));
        const float k = std::min(a, b);
        return k * k * (3.f - 2.f * k);
    }
    bool soilOpen(int x, int y, int z) const {  // Erde mit freier Oberseite (Luft oder eine Beetpflanze darüber)
        if (world.get(x, y, z) != DIRT) return false;
        const uint8_t a = world.get(x, y + 1, z);
        return a == AIR || a == VEG_B || a == COTTON_SPROUT || a == COTTON_LOWER || a == WILD_GRASS;
    }
    bool soilWet(int x, int y, int z) const { return world.get(x, y, z) == DIRT && (world.getMeta(x, y, z) & DIRT_WET); }
    // Mitte des Gießfelds aus dem anvisierten Block: auf ein Beet zielt man meist auf die Pflanze, die Erde liegt darunter
    bool waterTarget(int& cx, int& cy, int& cz) const {
        const V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
        const RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
        if (!h.hit) return false;
        cx = h.x; cz = h.z;
        cy = h.y;
        for (int k = 0; k < 2; ++k) {  // durch die Pflanze hindurch auf die Erde darunter
            const uint8_t b = world.get(h.x, cy, h.z);
            if (b == VEG_B || b == COTTON_SPROUT || b == COTTON_LOWER || b == COTTON_UPPER || b == WILD_GRASS || isCrossPlant(b)) --cy; else break;
        }
        return true;
    }
    // Gießt das Feld 3 x 3 um (cx, cy, cz): je Spalte die oberste freie Erde von cy + 1 bis cy - 1. Ergebnis: nass gemachte Blöcke
    int waterArea(int cx, int cy, int cz, std::vector<std::array<int, 3>>* hit = nullptr) {
        int n = 0;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz)
                for (int y = cy + 1; y >= cy - 1; --y) {
                    const int x = cx + dx, z = cz + dz;
                    if (!soilOpen(x, y, z)) continue;
                    if (!(world.getMeta(x, y, z) & DIRT_WET)) world.set(x, y, z, DIRT, DIRT_WET);
                    if (hit) hit->push_back({x, y, z});
                    ++n;
                    break;
                }
        if (n) needsSave = true;
        return n;
    }
    void startWatering() {
        if (waterT >= 0.f || !holdingCan()) return;
        waterT = 0.f; waterSlot = selected; waterDone = false;
        waterHasTarget = waterTarget(waterX, waterY, waterZ);
        sfx.play(SM_WATER, SK_STEP, 0.45f);
    }
    V3 spoutPos() const {  // Ausguss der Kanne in der Welt (Ich-Sicht: links unten vor der Kamera; sonst an der rechten Hand)
        const V3 f = forward();
        const float rl = std::sqrt(f.x * f.x + f.z * f.z) + 1e-5f;
        const V3 r{-f.z / rl, 0.f, f.x / rl};
        const V3 u{r.y * f.z - r.z * f.y, r.z * f.x - r.x * f.z, r.x * f.y - r.y * f.x};
        if (thirdPersonOn()) { const float s = std::sin(yaw), c = std::cos(yaw); return {pos.x + s * 0.55f + c * 0.2f, pos.y + 1.05f, pos.z - c * 0.55f + s * 0.2f}; }
        // Ich-Sicht: die Spitze des Ausgusses so, wie die Kanne gerade in der Hand gezeichnet wird (Kamerakoordinaten -> Welt)
        static std::vector<Vertex> tip(1), out;
        tip[0] = Vertex{0.06f, 0.76f, 0.f, 0.f, 0.f, 1.f, 0.f, 1.f};
        out.clear();
        firstPersonCan(tip, canTilt(), 1.f, 0.f, float(W) / float(std::max(1, H)), 1.f, out);
        const Vertex& c = out.back();
        const V3 e{pos.x, pos.y + EYE_H, pos.z};
        const V3 cr{std::cos(yaw), 0.f, std::sin(yaw)};
        const V3 cu{cr.y * f.z - cr.z * f.y, cr.z * f.x - cr.x * f.z, cr.x * f.y - cr.y * f.x};
        (void)r; (void)u;
        return {e.x + cr.x * c.x + cu.x * c.y - f.x * c.z, e.y + cr.y * c.x + cu.y * c.y - f.y * c.z, e.z + cr.z * c.x + cu.z * c.y - f.z * c.z};
    }
    void spawnPour(int count) {  // Tropfen aus dem Ausguss, die auf dem Gießfeld (oder 2 Blöcke voraus) ankommen
        if (lowPerf) count = std::max(1, count / 2);
        const V3 s = spoutPos(), f = forward();
        V3 tgt = waterHasTarget ? V3{waterX + 0.5f, waterY + 1.02f, waterZ + 0.5f} : V3{pos.x + f.x * 2.f, pos.y + 0.1f, pos.z + f.z * 2.f};
        float lt, tl, bl;
        approxLight(s.x, s.y, s.z, lt, tl, bl);
        const float invN = 1.f / ATLAS_N;
        const int tile = TILE_WATER_FALL;
        for (int i = 0; i < count; ++i) {
            Particle q;
            q.p = {s.x + (frand() - 0.5f) * 0.05f, s.y, s.z + (frand() - 0.5f) * 0.05f};
            const V3 t{tgt.x + (frand() - 0.5f) * 2.6f, tgt.y, tgt.z + (frand() - 0.5f) * 2.6f};
            const float T = 0.32f + 0.12f * frand();
            q.grav = 16.f;
            q.v = {(t.x - q.p.x) / T, (t.y - q.p.y) / T + 0.5f * q.grav * T, (t.z - q.p.z) / T};
            q.life = T;
            q.size = 0.010f + 0.008f * frand();
            q.u0 = ((tile % ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
            q.lt = lt; q.tl = std::max(tl, bl);
            particles.push_back(q);
        }
        if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
    }
    void updateWatering(float dt) {
        if (waterT < 0.f) return;
        if (selected != waterSlot || !holdingCan() || invOpen || dead || riding >= 0 || seated) { waterT = -1.f; return; }
        waterT += dt;
        if (waterT > 0.2f && waterT < WATER_TIME - 0.15f) spawnPour(3);
        if (!waterDone && waterT >= WATER_AT) {
            waterDone = true;
            if (waterHasTarget) {
                std::vector<std::array<int, 3>> hit;
                waterArea(waterX, waterY, waterZ, &hit);
                for (const auto& b : hit) splash(b[0] + 0.5f, b[1] + 1.02f, b[2] + 0.5f, 2);
                if (!hit.empty()) sfx.play(SM_WATER, SK_LAND, 0.35f);
            }
        }
        if (waterT >= WATER_TIME) waterT = -1.f;
    }
    // Regen (in den Regen-Biomen) macht wachsende Beete unter freiem Himmel nass; alle 2 Sekunden geprüft
    void updateRainSoil(float dt) {
        rainWetT -= dt;
        if (rainWetT > 0.f) return;
        rainWetT = 2.f;
        if (wx.level[weather::RAIN] < 0.5f) return;
        for (const Sapling& sp : saplings) {
            if (!growth::chunkLoaded(world, sp.x, sp.z) || world.get(sp.x, sp.y, sp.z) != VEG_B) continue;
            if (weather::kindForBiome(int(world.biomeAt(sp.x, sp.z))) != weather::RAIN) continue;
            if (world.surfaceHeight(sp.x, sp.z) > sp.y) continue;  // überdacht
            if (soilOpen(sp.x, sp.y - 1, sp.z) && !soilWet(sp.x, sp.y - 1, sp.z)) { world.set(sp.x, sp.y - 1, sp.z, DIRT, DIRT_WET); needsSave = true; }
        }
    }
    // ab 1.80 Knopf GIESSEN: wie ESSEN, darin die Kanne; beim Gießen füllt sich der Rand von unten
    void drawWaterButton() {
        const float px = altPx(), w = px * 16.f;
        const float x0 = std::floor(waterBtnX() - w * 0.5f), y0 = std::floor(waterBtnY() - w * 0.5f);
        const bool pouring = waterT >= 0.f;
        const float a = pouring ? 0.85f : 0.60f;
        rect(x0 + px, y0, w - 2 * px, px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + px, y0 + w - px, w - 2 * px, px, 0.23f, 0.24f, 0.27f, a);
        rect(x0, y0 + px, px, w - 2 * px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + w - px, y0 + px, px, w - 2 * px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + px, y0 + px, w - 2 * px, w - 2 * px, 0.66f, 0.68f, 0.71f, a);
        rect(x0 + 2 * px, y0 + 2 * px, w - 4 * px, w - 4 * px, pouring ? 0.16f : 0.18f, pouring ? 0.24f : 0.20f, pouring ? 0.32f : 0.23f, a);
        if (pouring) {
            const float p = std::min(1.f, waterT / WATER_TIME), hh = (w - 4 * px) * p;
            rect(x0 + 2 * px, y0 + w - 2 * px - hh, w - 4 * px, hh, 0.35f, 0.62f, 0.95f, 0.55f);
        }
        const float is = w - 5 * px;
        texRect(x0 + 2.5f * px, y0 + 2.5f * px, is, is, TILE_CAN, 1.f);
        const float tp = std::max(1.f, std::floor(px * 0.34f));
        drawTextShadowC("GIESSEN", waterBtnX(), y0 + w + px * 0.6f, tp, 0.85f, 0.93f, 1.f);
    }
    // Nachtsicht 0..1 (in den letzten 10 s blendet sie aus)
    float nightVision() const { return nightVisionT <= 0.f ? 0.f : std::min(1.f, nightVisionT / 10.f); }
    float nightVisionT = 0.f;
    // ab 1.78 Gemüsesuppe: so lange (Sekunden) 15 % mehr Schaden und Tempo
    static constexpr float SOUP_TIME = daynight::CYCLE, SOUP_BOOST = 1.15f, VEG_HEAL = 10.f, SOUP_HEAL = 100.f;
    float soupT = 0.f;
    float soupBoost() const { return soupT > 0.f ? SOUP_BOOST : 1.f; }
    std::set<int64_t> queensDone;
    void serializeCave175(std::vector<uint8_t>& d) const {
        putStack(d, inv.acc[4]);  // bis 1.94 der Platz der Spinnenkette
        putF32(d, nightVisionT);
        putU32(d, uint32_t(queensDone.size()));
        for (int64_t k : queensDone) { putU32(d, uint32_t(uint64_t(k) & 0xFFFFFFFFu)); putU32(d, uint32_t(uint64_t(k) >> 32)); }
        putF32(d, soupT);  // ab 1.78
        putStack(d, inv.acc[5]);  // ab 1.89 Schwefelkette, ab 1.95 Accessoire-Platz 5 (ältere Stände enden vorher)
    }
    void deserializeCave175(const uint8_t* p, const uint8_t* e) {
        Stack s;
        if (!getStack(p, e, s)) return;
        if (s.empty() || isAccessory(s)) loadedAcc[4] = s;
        float nv;
        if (getF32(p, e, nv) && std::isfinite(nv)) nightVisionT = std::max(0.f, std::min(NIGHT_VISION_S, nv));
        uint32_t n;
        if (!getU32(p, e, n) || n > 100000u) return;
        for (uint32_t i = 0; i < n; ++i) { uint32_t lo, hi; if (!getU32(p, e, lo) || !getU32(p, e, hi)) return; queensDone.insert(int64_t(uint64_t(lo) | (uint64_t(hi) << 32))); }
        float st;
        if (getF32(p, e, st) && std::isfinite(st)) soupT = std::max(0.f, std::min(SOUP_TIME, st));  // ab 1.78
        else return;
        Stack sj;
        if (getStack(p, e, sj) && (sj.empty() || isAccessory(sj))) loadedAcc[5] = sj;  // ab 1.89
    }
    bool deserializeRafts(const uint8_t*& p, const uint8_t* e) {
        uint32_t n = 0, r = 0;
        if (!getU32(p, e, n) || n > 10000) return false;
        std::vector<Balloon> v;
        for (uint32_t k = 0; k < n; ++k) {
            Balloon b; b.kind = 1;
            if (!getF32(p, e, b.x) || !getF32(p, e, b.y) || !getF32(p, e, b.z) || !getF32(p, e, b.yaw) || p >= e) return false;
            b.wood = uint8_t(std::min(WOOD_TYPES - 1, int(*p++)));  // ab 1.90 bis Rostholz
            if (std::isfinite(b.x) && std::isfinite(b.y) && std::isfinite(b.z) && std::isfinite(b.yaw)) v.push_back(b);
        }
        if (!getU32(p, e, r)) return false;
        loadedRafts = v;
        loadedRaftRide = int(r) - 1;
        return true;
    }
    static bool deserializeBalloons(const uint8_t*& q, const uint8_t* e, std::vector<Balloon>& out, int& ride) {
        uint32_t n = 0, r = 0;
        if (!getU32(q, e, n) || n > 10000) return false;
        std::vector<Balloon> v;
        for (uint32_t k = 0; k < n; ++k) {
            Balloon b;
            if (!getF32(q, e, b.x) || !getF32(q, e, b.y) || !getF32(q, e, b.z)) return false;
            if (std::isfinite(b.x) && std::isfinite(b.y) && std::isfinite(b.z)) v.push_back(b);
        }
        if (!getU32(q, e, r)) return false;
        out = v;
        ride = int(r) - 1;
        return true;
    }

    // ----- Weltplätze: bis zu 3 Welten, jede mit eigenem, zufällig erzeugtem Seed -----
    void migrateOldSave() {  // Spielstand der früheren Ein-Welt-Version wird zu Welt 1
        std::string old = dataDir() + "/world.sav";
        FILE* f = fopen(slotPath(0).c_str(), "rb");
        if (f) { fclose(f); return; }
        rename(old.c_str(), slotPath(0).c_str());
    }

    void refreshSlots() {  // liest nur den Kopf jeder Datei (Kennung + Seed)
        saver.wait();
        for (int i = 0; i < NUM_WORLDS; ++i) {
            slotInfo[i] = SlotInfo();
            slotInfo[i].name = readWorldCfg(i).name;  // ab 1.68
            loadThumb(i);  // ab 1.70
            FILE* f = fopen(slotPath(i).c_str(), "rb");
            if (!f) continue;
            uint8_t h[8];
            size_t n = fread(h, 1, sizeof h, f);
            fclose(f);
            if (n < sizeof h || std::memcmp(h, "VXL6", 4) != 0) continue;
            const uint8_t* q = h + 4;
            uint32_t seed = 0;
            if (!getU32(q, h + sizeof h, seed)) continue;
            slotInfo[i].exists = true;
            slotInfo[i].seed = seed;
        }
    }

    uint32_t randomSeed() const {  // zufällig, und anders als die Seeds der vorhandenen Welten
        std::random_device rd;
        std::mt19937_64 g((uint64_t(rd()) << 32) ^ uint64_t(rd()) ^ uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()));
        for (int tries = 0; tries < 200; ++tries) {
            uint32_t sd = uint32_t(g() >> 11);
            if (sd < 1000u) continue;
            bool clash = false;
            for (const SlotInfo& si : slotInfo)
                if (si.exists && si.seed == sd) clash = true;
            if (!clash) return sd;
        }
        return 123456789u;
    }

    void clearGpu() {
        for (auto& kv : gpu) freeChunk(kv.second);
        gpu.clear();
        pendingEdit.clear(); heldEdits.clear();
    }

    // ab 1.88: der Ladebildschirm erscheint sofort nach dem Antippen. Die eigentliche Arbeit (Welt zurücksetzen, Spielstand
    // lesen) beginnt erst, wenn er mindestens ein Bild lang zu sehen war (Stufe -2); vorher wirkte es, als passiere nichts.
    int pendingStartSlot = -1, pendingStartFrames = 0;
    void requestStart(int slot) {
        pendingStartSlot = slot; pendingStartFrames = 2;
        curSlot = slot; travelLoad = 0;
        loadExisting = slotInfo[slot].exists;
        loadStage = -2; startBiome = -1; loadMeshDone = loadMeshTotal = 0;
        mode = Mode::LOADING;
    }
    uint32_t loadingSeed() const {  // Seed für den Ladebildschirm, auch bevor die Welt angelegt ist
        if (loadStage != -2) return world.seed();
        if (pendingStartSlot >= 0 && slotInfo[pendingStartSlot].exists) return slotInfo[pendingStartSlot].seed;
        return pendingNew && pendingSeedSet ? pendingSeed : 0u;
    }
    // Weltplatz öffnen: vorhandene Welt laden, sonst eine neue mit zufälligem Seed beginnen
    // Weltplatz öffnen; die Einstellungen (alle Rohstoffe, unsterblich, Inventar behalten) kommen aus worldN.cfg
    // ab 2.03 Mehrspieler: ein Mitspieler öffnet die Welt des Gastgebers (Einstellungen, Seed und Spielstand kommen über das Netz;
    // slot = -1, gespeichert wird nichts)
    const std::vector<uint8_t>* mpJoinBlob = nullptr;
    WorldCfg mpJoinCfg;
    uint32_t mpJoinSeed = 0;
    void startSlot(int slot) {
        refreshSlots();
        const WorldCfg wc = mpJoinBlob ? mpJoinCfg : readWorldCfg(slot);
        godCraft = wc.craft; godImmortal = wc.immortal; keepInv = wc.keep; peaceful = wc.peaceful;
        noclip = wc.noclip; xray = wc.xray; g_xray = xray;  // ab 1.70 (vor dem ersten Mesh)
        dayMode = wc.dayMode;  // ab 1.71
        weatherMode = wc.weather;  // ab 1.72
        wx.init(uint32_t(now() * 1000.0) ^ 0x5bd1e995u);
        wxH = weather::Heights();
        const bool existing = mpJoinBlob ? true : slotInfo[slot].exists;
        const bool fromCreate = pendingNew && !existing;  // ab 1.47: Seed und Start-Biom vom Erstellen-Bildschirm
        pendingNew = false;
        const uint32_t seed = mpJoinBlob ? mpJoinSeed : existing ? slotInfo[slot].seed : (fromCreate && pendingSeedSet ? pendingSeed : randomSeed());
        clearGpu();
        world.reset(seed);
        world.setWorldMode(wgen::Gen::WM_OVERWORLD);  // ab 1.85 zwei Welten: Oberwelt und Schwefeltiefe
        otherWorld.reset(seed);
        otherWorld.setWorldMode(wgen::Gen::WM_SULFUR);
        otherMobs.clear(); otherDrops.clear(); otherBalloons.clear(); travelLoad = 0; wardensDone.clear(); wardenHpLeft.clear(); rewardMsgUntil = -1.0;
        // ab 1.63: Berge nur in Welten, die mit 1.63 oder neuer angelegt wurden (in älteren Welten würden unveränderte Chunks
        // sonst anders neu entstehen und an bebauten Stellen Kanten bilden)
        world.setTerrain(existing ? std::max(0, wc.terrain) : wgen::Gen::TERRAIN_LATEST);
        otherWorld.setTerrain(world.terrain());
        if (!existing && wc.terrain != wgen::Gen::TERRAIN_LATEST) { WorldCfg c2 = wc; c2.terrain = wgen::Gen::TERRAIN_LATEST; writeWorldCfg(slot, c2); }
        mapPending.clear();
        snapCache.clear();
        chunkAct.clear();
        worldMap.clear();  // ab 1.56: Karte der neuen Welt (wird beim Laden aus dem Spielstand gefüllt)
        mapOpen = false;
        ++genEpoch;  // laufende Aufträge der alten Welt verwerfen
        workers.gen.clear(); workers.gen2.clear(); workers.mesh.clear(); workers.mesh2.clear(); workers.edit.clear(); pendingEdit.clear(); heldEdits.clear();
        pendingGen.clear(); pendingMesh.clear();
        inv = Inventory();
        furnaces.clear();
        polymers.clear();  // ab 1.73
        crushers.clear();  // ab 1.76
        chests.clear();
        phantomChest = Chest();
        phantomOpen = false;
        recyclers.clear();
        ashSkyInit = false; butterflies.clear(); dragonflies.clear(); fishSchools.clear(); flyers.clear(); fireflies.clear(); flocks.clear(); corpses.clear();
        particles.clear();
        drops.clear(); saplings.clear(); respawnCores.clear(); lastPortal = {0, -1, 0}; mistOrbs.clear(); portalFade = portalCd = 0.f; kbX = kbZ = 0.f; graves.clear(); lastDeath = {0, -1, 0}; waypoints.clear(); glowLife.clear(); glowProj.clear(); spells.clear(); bolts.clear(); dmgNums.clear(); mana = MANA_MAX; wandCd[0] = wandCd[1] = wandCd[2] = wandCd[3] = 0.f; wpEdit = -1; kbOpen = false; mobs.clear(); balloons.clear(); riding = -1; seated = false; balVert = 0.f; balBreak = -1; balProg = 0.f; pebbles.clear(); lastShotT = -10.0; eagleSpawnT = 0.f; jellySpawnT = 0.f; orcaSpawnT = 0.f; spawnedChunks.clear(); mobSpawnT = 0.f; leafQ = decltype(leafQ)(); leafQueued.clear(); leafScanned.clear();
        thumbNextT = 0.0; menuAfterThumb = false; thumbUnsaved = false;  // ab 1.70
        worldTime = 120.f; clockT = 0; bobPhase = bobAmp = landDip = 0.f;
        // ab 1.50: alle Zeitpunkte, die an clockT hängen, zurücksetzen (sonst blieb nach dem erneuten Öffnen einer Welt z.B. der
        // Schlag gegen Tiere gesperrt, bis die Uhr wieder die alte Zeit erreicht hatte); ab 1.68 auch der Leuchtstab-Wurf
        lastAttackT = -10.0; lastGlowT = -10.0; lastCallT = -10.0; fishCastT = -10.0; ashSkyNext = 0.0; bagHintUntil = 0.0; fishing = false; fishSlot = -1;
        auroraInit = false; hp = MAX_HP; dead = false; burnT = lavaDmgT = regenT = hurtFlash = 0.f; lastHurtT = -100.0; spawnKnown = false; air = AIR_MAX; drownT = 0.f;
        mobInvulnUntil = -100.0; favMode = false; heldFav = false;  // ab 1.95
        selected = 0; invOpen = false; inv.ext.clear(); screenMode = 0; mbValid = false; mbProg = 0.f; handOrigin = nullptr;
        releaseAll();
        curSlot = slot;
        worldInit = false;
        needsSave = false;
        vy = 0; yaw = 0; pitch = 0;
        armedSlot = -1;
        if (existing && (mpJoinBlob ? loadGameFrom(*mpJoinBlob) : loadGame())) {  // ab 1.48 auch hier mit Ladebalken: Umgebung erzeugen und zeichnen, dann spielen
            if (mpJoinBlob) mpAfterJoinLoad();  // ab 2.03: eigenes Inventar und eigener Ort statt dem des Gastgebers
            int pcx, pcz;
            playerChunk(pcx, pcz);
            preload.clear();
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz) preload.push_back({pcx + dx, pcz + dz});
            preloadIdx = 0;
            loadExisting = true;
            startBiome = -1;
            loadStage = 1;
            loadMeshDone = loadMeshTotal = 0;
            loadT0 = now();
            mode = Mode::LOADING;
            return;
        }
        loadExisting = false;
        resetRecipeKnowledge(false);  // ab 1.93: neue Welt, Rezepte schalten sich mit den Zutaten frei
        if (existing) { world.reset(seed); world.setTerrain(std::max(0, wc.terrain)); world.setWorldMode(wgen::Gen::WM_OVERWORLD); otherWorld.reset(seed); otherWorld.setWorldMode(wgen::Gen::WM_SULFUR); }  // beschädigter Spielstand: gleiche Welt, neuer Anfang
        spawnSearch = World::SpawnSearch();
        biomeFind = World::BiomeFind();
        startBiome = fromCreate ? pendingBiome : -1;
        biomeFind.biome = startBiome >= 0 ? startBiome : World::BIOME_LAND;  // ab 1.90 ohne Vorgabe: Land suchen (nicht im Ozean starten)
        loadStage = -1;
        preload.clear();
        preloadIdx = 0;
        loadMeshDone = loadMeshTotal = 0;
        loadT0 = now();
        mode = Mode::LOADING;
    }

    // Neue Welt (ab 1.47 in vier Stufen, der Ladebalken zeigt den Fortschritt):
    //  -1 Start-Biom suchen (nur Rauschen), 0 Startpunkt suchen, 1 Umgebung erzeugen, 2 Sichtkreis erzeugen und meshen.
    // Je Frame nur ein paar Millisekunden Arbeit, damit der Ladebildschirm flüssig bleibt.
    bool pendingNew = false, pendingSeedSet = false;
    uint32_t pendingSeed = 0;
    int pendingBiome = -1, startBiome = -1;
    World::BiomeFind biomeFind;
    int loadMeshDone = 0, loadMeshTotal = 0;
    bool loadExisting = false;  // ab 1.48: vorhandene Welt wird geladen (nicht erstellt)
    double loadT0 = 0.0;
    static constexpr int LOAD_RADIUS = 4;  // so viele Chunks um den Startpunkt sind fertig, bevor das Spiel beginnt
    void updateLoading() {
        if (loadStage == -2) {  // ab 1.88: erst den Ladebildschirm zeigen, dann die Welt öffnen
            if (--pendingStartFrames > 0) return;
            const int sl = pendingStartSlot;
            pendingStartSlot = -1;
            if (sl >= 0) startSlot(sl); else mode = Mode::WORLDS;
            return;
        }
        const double t0 = now();
        if (loadStage == -1) {
            while (!biomeFind.done && now() - t0 < 0.02) world.findBiomeStep(biomeFind, 64);
            if (!biomeFind.done) return;
            if (biomeFind.found) {
                spawnSearch.biome = startBiome;
                spawnSearch.tx = biomeFind.x; spawnSearch.tz = biomeFind.z;
                spawnSearch.ocx = World::floorDiv(biomeFind.x, CX); spawnSearch.ocz = World::floorDiv(biomeFind.z, CZ);
            }
            loadStage = 0;
            return;
        }
        if (loadStage == 0) {
            while (!spawnSearch.done && now() - t0 < 0.02) world.findSpawnStep(spawnSearch, 1);
            if (!spawnSearch.done) return;
            if (!spawnSearch.found && spawnSearch.biome >= 0) {  // im gewählten Biom kein Land gefunden: ohne Biom-Vorgabe weitersuchen
                const World::SpawnSearch keep = spawnSearch;
                spawnSearch = World::SpawnSearch();
                spawnSearch.ocx = keep.ocx; spawnSearch.ocz = keep.ocz; spawnSearch.tx = keep.tx; spawnSearch.tz = keep.tz;
                return;
            }
            int sx = spawnSearch.sx, sy = spawnSearch.sy, sz = spawnSearch.sz;
            if (!spawnSearch.found) { sx = spawnSearch.tx + 8; sz = spawnSearch.tz + 8; sy = SEA_LEVEL + 2; }  // nur Ozean in Reichweite: über dem Wasser starten
            pos = {sx + 0.5f, float(sy), sz + 0.5f};
            spawnX = pos.x; spawnY = pos.y; spawnZ = pos.z; spawnKnown = true;
            fallPeak = pos.y;
            const int pcx = World::floorDiv(sx, CX), pcz = World::floorDiv(sz, CZ);
            for (int dx = -2; dx <= 2; ++dx)
                for (int dz = -2; dz <= 2; ++dz) preload.push_back({pcx + dx, pcz + dz});
            loadStage = 1;
        } else if (loadStage == 1) {
            while (preloadIdx < preload.size() && now() - t0 < 0.02) {
                world.chunk(preload[preloadIdx].first, preload[preloadIdx].second);
                ++preloadIdx;
            }
            if (preloadIdx < preload.size()) return;
            loadStage = 2;
        } else {
            // Stufe 2: das normale Nachladen arbeitet (Hintergrund-Threads), bis alle Chunks im Kreis um den Start ein Mesh haben
            stream();
            int pcx, pcz;
            playerChunk(pcx, pcz);
            const int R = std::min(fullR(), LOAD_RADIUS);
            int total = 0, done = 0;
            for (int dx = -R; dx <= R; ++dx)
                for (int dz = -R; dz <= R; ++dz) {
                    if (dx * dx + dz * dz > R * R + R) continue;
                    ++total;
                    if (gpu.count(ckey(pcx + dx, pcz + dz))) ++done;
                }
            loadMeshDone = done; loadMeshTotal = total;
            if (done < total && now() - loadT0 < 25.0) return;  // Sicherheitsgrenze: nach 25 s trotzdem starten
            worldInit = true;
            mode = Mode::PLAY;
            lastT = now();
            if (travelLoad) { travelLoad = 0; needsSave = true; }  // ab 1.85 nach dem Weltwechsel
            if (loadExisting) {
                // ab 1.55 (neuer Weltgenerator auch für alte Welten): steht der Spieler in einem neu erzeugten Chunk im Gestein,
                // kommt er nach oben auf den nächsten freien Platz
                if (collides(pos.x, pos.y, pos.z)) {
                    float y = std::floor(pos.y) + 1.f;
                    while (y < float(CY - 2) && collides(pos.x, y, pos.z)) y += 1.f;
                    pos.y = y; vy = 0.f; fallPeak = y;
                }
                return;  // geladene Welt: Position und Fallgeschwindigkeit bleiben, nichts zu speichern
            }
            vy = 0;
            needsSave = true;
            saveGame();  // Weltplatz sofort anlegen, damit er im Menü erscheint
        }
    }

    float loadProgress() const {
        const float b0 = startBiome >= 0 ? 0.10f : 0.f;  // Anteil der Biom-Suche
        if (loadStage == -2) return 0.f;
        if (loadStage == -1) return b0 * std::min(1.f, float(biomeFind.ring) / 25.f);
        if (loadStage == 0) return b0 + (0.30f - b0) * std::min(1.f, float(spawnSearch.ring) / 6.f);
        const float p0 = loadExisting ? 0.f : 0.30f, p1 = loadExisting ? 0.20f : 0.55f;  // vorhandene Welt: keine Startpunkt-Suche
        if (loadStage == 1) return p0 + (p1 - p0) * (preload.empty() ? 1.f : float(preloadIdx) / float(preload.size()));
        return p1 + (1.f - p1) * (loadMeshTotal > 0 ? float(loadMeshDone) / float(loadMeshTotal) : 0.f);
    }
    const char* loadStageText() const {
        if (loadStage == -2) return loadExisting ? "SPIELSTAND WIRD GELADEN" : "GELAENDE WIRD ERZEUGT";  // ab 1.88
        if (loadStage <= 0) return "STARTPUNKT WIRD GESUCHT";
        if (loadStage == 1) return loadExisting ? "SPIELSTAND WIRD GELADEN" : "GELAENDE WIRD ERZEUGT";
        return "WELT WIRD AUFGEBAUT";
    }

    // ----- Musik (ab 1.50): Stücke als Ogg-Vorbis in den App-Assets (music/*.ogg). Etwa alle 10 Minuten Spielzeit beginnt
    // ein zufälliges Stück; nachts nur die fünf Nachtstücke, tagsüber die fünf Tagstücke, nie zweimal hintereinander dasselbe.
    // ab 1.85: die Schwefeltiefe hat zehn eigene, düstere Stücke; dort laufen nur diese, in der Oberwelt nie.
    // Dekodiert wird im Spiel-Thread, immer nur so viel, dass gut eine Sekunde im Puffer des Mixers liegt. -----
    enum SongZone { SZ_DAY = 0, SZ_NIGHT = 1, SZ_SULFUR = 2 };
    struct Song { const char* file; int zone; };
    static constexpr int NUM_SONGS = 20;
    static const Song& song(int i) {
        static const Song S[NUM_SONGS] = {{"laternenweg", SZ_NIGHT}, {"grubenlampe", SZ_NIGHT}, {"daemmerlicht", SZ_NIGHT}, {"mondsee", SZ_NIGHT},
                                          {"schlummerblock", SZ_NIGHT}, {"kiesel", SZ_DAY}, {"fernes_dorf", SZ_DAY}, {"regenfenster", SZ_DAY},
                                          {"uferwind", SZ_DAY}, {"werkbank", SZ_DAY},
                                          {"sudnebel", SZ_SULFUR}, {"basaltgrund", SZ_SULFUR}, {"schwefelglut", SZ_SULFUR},
                                          {"tiefes_echo", SZ_SULFUR}, {"dunstmeer", SZ_SULFUR}, {"sudstrom", SZ_SULFUR},
                                          {"schluchtwind", SZ_SULFUR}, {"nebelgrotte", SZ_SULFUR}, {"kraterschlaf", SZ_SULFUR},
                                          {"aschenhall", SZ_SULFUR}};  // ab 1.85 Schwefeltiefe
        return S[i];
    }
    int songZone = -1;            // ab 1.85: Zone des laufenden Stücks
    int musicInDepth = -1;        // ab 1.85: war der Spieler beim letzten Bild in der Schwefeltiefe (-1 = noch unbekannt)
    float musicZoneFade = 0.f;    // ab 1.85: > 0: Stück der anderen Welt blendet aus (Restsekunden)
    static constexpr float ZONE_FADE = 2.5f;
    // ab 1.85 Musik "immer": nach jedem Stück (und nach dem Ausblenden beim Weltenwechsel) nur 4 bis 8 Sekunden Pause
    double musicQuietSince = 0.0;  // seit wann keine Musik mehr läuft
    double musicPause = 6.0;       // Länge der Pause bis zum nächsten Stück
    void setMusicAlways(bool on) {
        musicAlways = on;
        if (!on) nextSongAt = std::max(nextSongAt, musicClock + 540.0 + 120.0 * frand());  // wieder etwa alle 10 Minuten
    }
    AAsset* musicAsset = nullptr;
    stb_vorbis* musicVb = nullptr;
    int lastSong = -1;
    double musicClock = 0.0, nextSongAt = 90.0;  // erstes Stück nach etwa 1,5 Minuten
    // ab 1.72: ein eigener Thread hält gut zwei Sekunden Musik im Puffer, auch wenn das Spiel kurz hängt (Speichern, Laden,
    // Menüs). Vorher füllte das Spiel selbst nur eine Sekunde vor, und nur im Spiel: bei längeren Bildern riss die Musik ab.
    std::mutex musicMu;
    std::thread musicThr;
    std::atomic<bool> musicRun{false};
    void musicFill() {  // unter musicMu
        static thread_local std::vector<int16_t> tmp;
        for (int guard = 0; musicVb && guard < 16 && sfx.mixer.musicBuffered() < uint32_t(SND_RATE * 2) && sfx.mixer.musicSpace() > 4096u; ++guard) {
            const int FR = 2048;
            tmp.resize(size_t(FR) * 2);
            const int got = stb_vorbis_get_samples_short_interleaved(musicVb, 2, tmp.data(), FR * 2);  // immer Stereo (Mono wird verdoppelt)
            if (got <= 0) { closeSongLocked(); return; }  // Stück zu Ende
            sfx.mixer.musicPush(tmp.data(), uint32_t(got));
        }
    }
    void startMusicThread() {
        if (musicRun.load()) return;
        musicRun.store(true);
        musicThr = std::thread([this] {
            while (musicRun.load()) {
                { std::lock_guard<std::mutex> lk(musicMu); musicFill(); }
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        });
    }
    void stopMusicThread() {
        if (!musicRun.load()) return;
        musicRun.store(false);
        if (musicThr.joinable()) musicThr.join();
    }
    void closeSongLocked() {
        if (musicVb) { stb_vorbis_close(musicVb); musicVb = nullptr; }
        if (musicAsset) { AAsset_close(musicAsset); musicAsset = nullptr; }
    }
    void closeSong() { std::lock_guard<std::mutex> lk(musicMu); closeSongLocked(); }
    bool songPlaying() { std::lock_guard<std::mutex> lk(musicMu); return musicVb != nullptr; }
    void stopMusic() {  // Welt verlassen: Musik blendet schnell aus; das nächste Stück kommt wieder nach 1-2 Minuten Spielzeit
        closeSong();
        sfx.mixer.musicStop();
        sfx.mixer.setMusicFade(1.f);
        musicZoneFade = 0.f; musicInDepth = -1;
        musicQuietSince = musicClock; musicPause = 4.0 + 4.0 * frand();  // ab 1.85
        nextSongAt = musicClock + 60.0 + 60.0 * frand();
    }
    bool startSong(int zone) {
        int pick[NUM_SONGS], n = 0;
        for (int i = 0; i < NUM_SONGS; ++i) if (song(i).zone == zone && i != lastSong) pick[n++] = i;
        if (n == 0) return false;
        const int s = pick[int(frand() * float(n)) % n];
        if (!app || !app->activity || !app->activity->assetManager) return false;
        const std::string path = std::string("music/") + song(s).file + ".ogg";
        AAsset* a = AAssetManager_open(app->activity->assetManager, path.c_str(), AASSET_MODE_BUFFER);
        if (!a) return false;
        const void* buf = AAsset_getBuffer(a);
        const long len = AAsset_getLength(a);
        int err = 0;
        stb_vorbis* vb = buf ? stb_vorbis_open_memory((const unsigned char*)buf, int(len), &err, nullptr) : nullptr;
        if (!vb) { AAsset_close(a); LOGE("Musik %s nicht lesbar (%d)", path.c_str(), err); return false; }
        std::lock_guard<std::mutex> lk(musicMu);
        closeSongLocked();
        musicAsset = a; musicVb = vb;
        lastSong = s;
        songZone = zone;
        musicFill();  // gleich etwas vorlegen
        return true;
    }
    void updateMusic(float dt) {
        musicClock += dt;
        sfx.mixer.setMusicVolume(musicPct / 100.f);
        const bool depth = inSulfurNow();
        // ab 1.85: Wechsel zwischen Oberwelt und Schwefeltiefe
        if (musicInDepth >= 0 && (musicInDepth == 1) != depth) {
            // ein Stück der anderen Welt blendet in gut zwei Sekunden aus
            if ((songPlaying() || sfx.mixer.musicBuffered() > 0) && (songZone == SZ_SULFUR) != depth && musicZoneFade <= 0.f) musicZoneFade = ZONE_FADE;
            // in der neuen Welt kommt das erste Stück nach einer halben bis ganzen Minute statt erst nach Minuten
            if (nextSongAt - musicClock > 60.0) nextSongAt = musicClock + 30.0 + 30.0 * frand();
        }
        musicInDepth = depth ? 1 : 0;
        if (musicZoneFade > 0.f) {
            musicZoneFade -= dt;
            sfx.mixer.setMusicFade(std::max(0.f, musicZoneFade / ZONE_FADE));
            if (musicZoneFade > 0.f) return;
            closeSong();
            sfx.mixer.musicStop();
            musicZoneFade = 0.f;
            return;  // die Lautstärke kommt zurück, sobald der Mixer den Rest verworfen hat (siehe unten)
        }
        if (sfx.mixer.musicStopping()) return;
        sfx.mixer.setMusicFade(1.f);
        const bool active = songPlaying() || sfx.mixer.musicBuffered() > 0;
        if (active) musicQuietSince = musicClock;
        else if (musicAlways) nextSongAt = std::min(nextSongAt, musicQuietSince + musicPause);  // ab 1.85: gleich nach kurzer Pause
        if (active || musicClock < nextSongAt) return;
        const int zone = depth ? SZ_SULFUR : (daynight::state(worldTime).night > 0.5f ? SZ_NIGHT : SZ_DAY);
        nextSongAt = musicClock + 540.0 + 120.0 * frand();  // nächstes Stück 9-11 Minuten nach diesem Beginn
        musicPause = 4.0 + 4.0 * frand();
        if (!startSong(zone)) musicQuietSince = musicClock;  // Stück nicht lesbar: nicht in jedem Bild neu versuchen
    }

    // ----- ab 1.70 Vorschaubild je Welt: quadratischer Ausschnitt aus der Bildmitte (ohne Bedienelemente), 96 x 96 Punkte -----
    static constexpr int THUMB = 96;
    std::vector<uint8_t> thumbPix[NUM_WORLDS];  // RGB, oberste Zeile zuerst; leer = noch kein Bild
    GLuint thumbTex[NUM_WORLDS] = {};
    bool thumbDirty[NUM_WORLDS] = {}, thumbUnsaved = false;
    double thumbNextT = 0.0;
    bool menuAfterThumb = false;  // MENU gedrückt: im nächsten Bild noch das Vorschaubild aufnehmen, dann ins Hauptmenü
    std::string thumbPath(int slot) const { return dataDir() + "/world" + std::to_string(slot + 1) + ".thumb"; }
    void loadThumb(int slot) {
        thumbPix[slot].clear(); thumbDirty[slot] = true;
        FILE* f = fopen(thumbPath(slot).c_str(), "rb");
        if (!f) return;
        uint8_t h[4] = {0, 0, 0, 0};
        std::vector<uint8_t> px(size_t(THUMB) * THUMB * 3);
        if (fread(h, 1, 4, f) == 4 && std::memcmp(h, "TH96", 4) == 0 && fread(px.data(), 1, px.size(), f) == px.size()) thumbPix[slot].swap(px);
        fclose(f);
    }
    void saveThumb() {
        if (!thumbUnsaved || curSlot < 0 || curSlot >= NUM_WORLDS || thumbPix[curSlot].empty()) return;
        if (FILE* f = fopen(thumbPath(curSlot).c_str(), "wb")) {
            fwrite("TH96", 1, 4, f);
            fwrite(thumbPix[curSlot].data(), 1, thumbPix[curSlot].size(), f);
            fclose(f);
            thumbUnsaved = false;
        }
    }
    // Ausschnitt aus dem gerade gezeichneten Bild (nach der Welt, vor Hand und Bedienelementen) lesen und verkleinern
    // ----- ab 1.79 Renderqualität: die Welt in ein kleineres Zwischenbild zeichnen, dann bildschirmfüllend vergrößern -----
    // (als Textur auf einer Fläche, nicht per Blit; die Oberfläche wird danach in voller Auflösung darüber gezeichnet)
    int renderPct = 100;  // 50..100 % der Auflösung je Achse
    GLuint fbo = 0, fboColor = 0, fboDepth = 0;
    int fboW = 0, fboH = 0;
    bool fboOn = false, fboFailed = false;
    // Zeichenbereich: im Zwischenbild dessen ganze Fläche, sonst der sichere Bereich des Bildschirms
    void screenViewport() {
        if (fboOn) glViewport(0, 0, fboW, fboH);
        else glViewport(insL, insB, W, H);
    }
    void freeFbo() {
        if (fbo) glDeleteFramebuffers(1, &fbo);
        if (fboColor) glDeleteTextures(1, &fboColor);
        if (fboDepth) glDeleteRenderbuffers(1, &fboDepth);
        fbo = fboColor = fboDepth = 0; fboW = fboH = 0;
    }
    int fboDepthBits = 0;  // ab 2.01 (Tests)
    bool ensureFbo(int w, int h) {
        if (fboFailed) return false;
        if (fbo && fboW == w && fboH == h) return true;
        freeFbo();
        glGenTextures(1, &fboColor);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboColor);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // ab 2.01 Tiefe mit 24 Bit (vorher 16): mit 16 Bit lagen in 200 Blöcken Entfernung Flächen, die bis zu 6 Blöcke
        // auseinander sind, auf demselben Tiefenwert und flimmerten beim Bewegen gegeneinander (vor allem in der fernen Landschaft)
        glGenFramebuffers(1, &fbo);
        bool ok = false;
        for (GLenum df : {GLenum(GL_DEPTH_COMPONENT24), GLenum(GL_DEPTH_COMPONENT16)}) {
            if (fboDepth) { glDeleteRenderbuffers(1, &fboDepth); fboDepth = 0; }
            glGenRenderbuffers(1, &fboDepth);
            glBindRenderbuffer(GL_RENDERBUFFER, fboDepth);
            glRenderbufferStorage(GL_RENDERBUFFER, df, w, h);
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboColor, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, fboDepth);
            ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
            if (ok) { fboDepthBits = df == GLenum(GL_DEPTH_COMPONENT24) ? 24 : 16; break; }
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, tex);
        if (!ok) { LOGE("Zwischenbild nicht moeglich: volle Aufloesung"); freeFbo(); fboFailed = true; return false; }
        fboW = w; fboH = h;
        return true;
    }
    // vor dem Zeichnen der Welt: ins Zwischenbild umlenken (bei 100 % nichts)
    void beginWorldTarget() {
        fboOn = false;
        if (renderPct >= 100 || W <= 0 || H <= 0) return;
        const int rw = std::max(16, W * renderPct / 100), rh = std::max(16, H * renderPct / 100);
        if (!ensureFbo(rw, rh)) return;
        fboOn = true;
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glDisable(GL_SCISSOR_TEST);
        glViewport(0, 0, rw, rh);
    }
    // nach der Welt (vor der Oberfläche): Zwischenbild als Fläche in den sicheren Bereich des Bildschirms zeichnen
    void endWorldTarget() {
        if (!fboOn) return;
        fboOn = false;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(insL, insB, W, H);
        if (insL || insT || insR || insB) { glEnable(GL_SCISSOR_TEST); glScissor(insL, insB, W, H); }
        glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
        glEnableVertexAttribArray(0);
        static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
        glUseProgram(progBlit);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboColor);
        glUniform1i(uBlitTex, 0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUseProgram(progWorld);
    }
    void captureThumb() {
        if (curSlot < 0 || curSlot >= NUM_WORLDS || W <= 0 || H <= 0) return;
        const int side = std::min(W, H), x0 = (W - side) / 2, y0 = (H - side) / 2;
        static std::vector<uint8_t> raw;
        // ab 1.79: bei geringerer Renderqualität liegt das Bild noch im kleineren Zwischenbild
        const float sc = fboOn ? float(fboW) / float(W) : 1.f;
        const int rs = std::max(1, int(float(side) * sc)), rx = fboOn ? int(float(x0) * sc) : x0 + insL, ry = fboOn ? int(float(y0) * sc) : y0 + insB;
        raw.assign(size_t(rs) * rs * 4, 0);
        glPixelStorei(GL_PACK_ALIGNMENT, 4);
        glReadPixels(rx, ry, rs, rs, GL_RGBA, GL_UNSIGNED_BYTE, raw.data());  // ab 1.73 sicherer Bereich
        std::vector<uint8_t> out(size_t(THUMB) * THUMB * 3);
        const float k = float(rs) / THUMB;
        const int stp = std::max(1, int(k / 4.f));  // höchstens etwa 4 x 4 Stichproben je Bildpunkt
        for (int ty = 0; ty < THUMB; ++ty)
            for (int tx = 0; tx < THUMB; ++tx) {
                const int sx0 = int(tx * k), sx1 = std::max(sx0 + 1, int((tx + 1) * k));
                const int sy0 = int((THUMB - 1 - ty) * k), sy1 = std::max(sy0 + 1, int((THUMB - ty) * k));  // GL: Zeile 0 unten
                int sum[3] = {0, 0, 0}, n = 0;
                for (int sy = sy0; sy < sy1 && sy < rs; sy += stp)
                    for (int sx = sx0; sx < sx1 && sx < rs; sx += stp) {
                        const uint8_t* p = &raw[(size_t(sy) * rs + sx) * 4];
                        sum[0] += p[0]; sum[1] += p[1]; sum[2] += p[2]; ++n;
                    }
                uint8_t* o = &out[(size_t(ty) * THUMB + tx) * 3];
                for (int c = 0; c < 3; ++c) o[c] = uint8_t(n ? sum[c] / n : 0);
            }
        thumbPix[curSlot].swap(out);
        thumbDirty[curSlot] = true;
        thumbUnsaved = true;
    }
    // Vorschaubild als Kachel zeichnen (Textur bei Bedarf anlegen); false = keins vorhanden
    bool drawThumb(int slot, float x, float y, float s) {
        if (slot < 0 || slot >= NUM_WORLDS || thumbPix[slot].empty()) return false;
        uiFlush();
        if (!thumbTex[slot]) {
            glGenTextures(1, &thumbTex[slot]);
            glBindTexture(GL_TEXTURE_2D, thumbTex[slot]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            thumbDirty[slot] = true;
        }
        glBindTexture(GL_TEXTURE_2D, thumbTex[slot]);
        if (thumbDirty[slot]) {
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, THUMB, THUMB, 0, GL_RGB, GL_UNSIGNED_BYTE, thumbPix[slot].data());
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            thumbDirty[slot] = false;
        }
        const float v[8] = {x, y, x + s, y, x, y + s, x + s, y + s};
        const float uv[8] = {0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 1.f, 1.f};
        const float keep = uiFade; uiFade = 1.f;
        uiQuad(v, uv, 1.f, 1.f, 1.f, 1.f);
        uiFade = keep;
        uiFlush();
        glBindTexture(GL_TEXTURE_2D, tex);
        return true;
    }
#include "MpGame.h"  // ab 2.03 Mehrspieler im WLAN
    // ab 2.03: WLAN-Rundrufe empfangen (Android filtert sie sonst auf vielen Geräten heraus): WifiManager.MulticastLock
    jobject mpLock = nullptr;
    void mpMulticast(bool on) {
        if (!app || !app->activity) return;
        JNIEnv* env = nullptr;
        JavaVM* vm = app->activity->vm;
        if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return;
        auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
        if (on && !mpLock) {
            jobject act = app->activity->clazz;
            jclass ac = env->GetObjectClass(act);
            jmethodID gs = ac ? env->GetMethodID(ac, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;") : nullptr;
            jstring wifiName = (!bad() && gs) ? env->NewStringUTF("wifi") : nullptr;
            jobject wm = (!bad() && wifiName) ? env->CallObjectMethod(act, gs, wifiName) : nullptr;
            jclass wc = (!bad() && wm) ? env->FindClass("android/net/wifi/WifiManager") : nullptr;
            jmethodID cm = (!bad() && wc) ? env->GetMethodID(wc, "createMulticastLock", "(Ljava/lang/String;)Landroid/net/wifi/WifiManager$MulticastLock;") : nullptr;
            jstring tag = (!bad() && cm) ? env->NewStringUTF("delvehollow") : nullptr;
            jobject lk = (!bad() && tag) ? env->CallObjectMethod(wm, cm, tag) : nullptr;
            jclass lc = (!bad() && lk) ? env->FindClass("android/net/wifi/WifiManager$MulticastLock") : nullptr;
            jmethodID acq = (!bad() && lc) ? env->GetMethodID(lc, "acquire", "()V") : nullptr;
            if (!bad() && acq) {
                env->CallVoidMethod(lk, acq);
                if (!bad()) mpLock = env->NewGlobalRef(lk);
            }
        } else if (!on && mpLock) {
            jclass lc = env->FindClass("android/net/wifi/WifiManager$MulticastLock");
            jmethodID rel = (!bad() && lc) ? env->GetMethodID(lc, "release", "()V") : nullptr;
            if (!bad() && rel) { env->CallVoidMethod(mpLock, rel); bad(); }
            env->DeleteGlobalRef(mpLock);
            mpLock = nullptr;
        }
    }
    // ab 2.04: Vordergrunddienst (HostService.java), solange das Handy Gastgeber ist: hält die App im Hintergrund wach,
    // damit die Welt für die Mitspieler weiterläuft. Ohne Java-Teil oder wenn Android es verbietet, passiert einfach nichts.
    bool mpKeepOn = false;
    void mpKeepAlive(bool on) {
        if (on == mpKeepOn || !app || !app->activity) return;
        mpKeepOn = on;
        JNIEnv* env = nullptr;
        JavaVM* vm = app->activity->vm;
        if (!vm || vm->AttachCurrentThread(&env, nullptr) != 0 || !env) return;
        auto bad = [&]() { if (env->ExceptionCheck()) { env->ExceptionClear(); return true; } return false; };
        jobject act = app->activity->clazz;
        jclass ac = env->GetObjectClass(act);
        // eigene Klassen nur über den Klassenlader der App (FindClass sieht aus diesem Thread nur Systemklassen)
        jmethodID gcl = ac ? env->GetMethodID(ac, "getClassLoader", "()Ljava/lang/ClassLoader;") : nullptr;
        jobject cl = (!bad() && gcl) ? env->CallObjectMethod(act, gcl) : nullptr;
        jclass clc = (!bad() && cl) ? env->FindClass("java/lang/ClassLoader") : nullptr;
        jmethodID lc = (!bad() && clc) ? env->GetMethodID(clc, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : nullptr;
        jstring cn = (!bad() && lc) ? env->NewStringUTF("com.example.delvehollow.HostService") : nullptr;
        jobject svc = (!bad() && cn) ? env->CallObjectMethod(cl, lc, cn) : nullptr;
        jclass ic = (!bad() && svc) ? env->FindClass("android/content/Intent") : nullptr;
        jmethodID ictor = (!bad() && ic) ? env->GetMethodID(ic, "<init>", "(Landroid/content/Context;Ljava/lang/Class;)V") : nullptr;
        jobject intent = (!bad() && ictor) ? env->NewObject(ic, ictor, act, svc) : nullptr;
        if (bad() || !intent) return;
        if (on) {
            jmethodID put = env->GetMethodID(ic, "putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;");
            if (bad() || !put) return;
            char tx[160];
            std::snprintf(tx, sizeof tx, lang::tr("DEINE WELT LAEUFT FUER DEINE MITSPIELER WEITER: %s"), net::localIp().c_str());
            const char* kv[3][2] = {{"title", lang::tr("DELVEHOLLOW: MEHRSPIELER OFFEN")}, {"text", tx}, {"channel", lang::tr("MEHRSPIELER")}};
            for (auto& e : kv) {
                jstring k = env->NewStringUTF(e[0]), v = env->NewStringUTF(e[1]);
                env->CallObjectMethod(intent, put, k, v);
                bad();
            }
            jmethodID st = env->GetMethodID(ac, "startForegroundService", "(Landroid/content/Intent;)Landroid/content/ComponentName;");
            if (!bad() && st) { env->CallObjectMethod(act, st, intent); bad(); }
        } else {
            jmethodID sp = env->GetMethodID(ac, "stopService", "(Landroid/content/Intent;)Z");
            if (!bad() && sp) { env->CallBooleanMethod(act, sp, intent); bad(); }
        }
    }
    // MENU aus dem Spiel: erst das Vorschaubild im nächsten Bild aufnehmen, dann speichern und ins Hauptmenü
    void goMenuSoon() {
        if (mode == Mode::PLAY && worldInit && !dead) { menuAfterThumb = true; return; }
        goMenu();
    }

    void goMenu() {  // speichern und zurück ins Startmenü
        menuAfterThumb = false;
        stopMusic();
        if (mode == Mode::PLAY) {
            if (invOpen) closeInventory();
            saveGame(true);
            saveThumb();  // ab 1.70
        }
        mpStop();  // ab 2.03 Mehrspieler beenden
        if (curSlot < 0) worldInit = false;
        releaseAll();
        invOpen = false;
        mode = Mode::MENU;  // ab 1.69 wieder ins Hauptmenü (1.68: Weltenauswahl)
        armedSlot = -1;
        refreshSlots();
    }

    bool backHandled() const { return mode != Mode::MENU; }
    void onBack() {  // Zurück-Taste/-Geste: Buch -> Inventar -> geschlossen -> Menü; im Menü beendet das System die App
        if (mode == Mode::LOADING) { if (travelLoad) return; const bool mpBack = mpHostOnStart || mpRole == MP_CLIENT; mpHostOnStart = false; if (mpRole == MP_CLIENT) mpStop(); pendingStartSlot = -1; curSlot = -1; worldInit = false; mode = Mode::WORLDS; refreshSlots(); if (mpBack) openMulti(); return; }  // ab 1.85: beim Weltwechsel kein Zurück
        if (mode == Mode::OPTIONS) { if (kbOpen && kbFor == 3) { kbOpen = false; kbFor = 0; return; } leaveOptions(); return; }
        if (mode == Mode::MULTI) { multiBack(); return; }  // ab 2.03
        if (mode == Mode::STATS || mode == Mode::WORLDS) { sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1; mode = Mode::MENU; return; }
        if (mode == Mode::SKINS) { skinBack(); return; }  // ab 1.74
        if (mode == Mode::HANDBOOK) { handbookBack(); return; }
        if (mode == Mode::CREATE) { if (seedPad) { closeSeedPad(); return; } if (kbOpen) { kbOpen = false; kbFor = 0; return; } mode = mpCreateBackMode(); createSlot = -1; return; }
        if (mode != Mode::PLAY) return;
        if (invOpen) {
            if (mapOpen) { mapOpen = false; return; }  // Karte -> Inventar
            if (screenMode == 4) bookBack();
            else if (screenMode == 7) bagBack();  // Rucksack -> Inventar
            else closeInventory();
        } else {
            goMenuSoon();
        }
    }

    V3 forward() const {
        return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    }

    // Nicht geladene Chunks gelten als fest, damit man nicht ins Leere fällt
    bool solid(int x, int y, int z) const {
        if (y < 0) return true;
        if (y >= CY) return false;
        const Chunk* c = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
        if (!c) return true;
        uint8_t b = c->get(x - c->cx * CX, y, z - c->cz * CZ);
        if (isDoor(b)) return true;  // Tür: nur ihre dünne Platte ist fest (siehe collides)
        if (isGate(b)) return !gateOpen(c->getMeta(x - c->cx * CX, y, z - c->cz * CZ));  // ab 1.59: offenes Zauntor kann man durchlaufen
        return b != AIR && !isLiquid(b) && !isTorch(b) && !isCrossPlant(b) && !isLadder(b) && b != SULFUR_MIST_B;  // Wasser, Lava, Fackeln, Pflanzen, Leitern kann man durchlaufen (ab 1.81 auch den Schwefelnebel)
    }

    // ab 1.59 für Tiere: über Zaun und geschlossenem Zauntor ist die Zelle ebenfalls fest (sie springen nicht darüber)
    bool mobSolid(int x, int y, int z) const {
        if (solid(x, y, z)) return true;
        const uint8_t b = world.get(x, y - 1, z);
        return isFence(b) || (isGate(b) && !gateOpen(world.getMeta(x, y - 1, z))) || isPane(b);
    }
    // Kollision des Spielers (Quader) mit festen Blöcken; Treppen bestehen aus zwei Teilquadern.
    // top (optional): höchste Oberkante aller berührten Quader (zum Aufsetzen und Hochsteigen).
    bool collides(float px, float py, float pz, float* top = nullptr) const {
        const float e = 0.001f;
        const float ax0 = px - BODY_R, ax1 = px + BODY_R, ay0 = py, ay1 = py + BODY_H, az0 = pz - BODY_R, az1 = pz + BODY_R;
        int x0 = (int)std::floor(ax0), x1 = (int)std::floor(ax1 - e);
        int y0 = (int)std::floor(ay0), y1 = (int)std::floor(ay1 - e);
        int z0 = (int)std::floor(az0), z1 = (int)std::floor(az1 - e);
        bool hit = false;
        float best = -1e9f;
        for (int y = y0; y <= y1; ++y)
            for (int z = z0; z <= z1; ++z)
                for (int x = x0; x <= x1; ++x) {
                    if (!solid(x, y, z)) continue;
                    const uint8_t b = world.get(x, y, z);
                    Box bx[6];
                    int nb = world.connCollision(x, y, z, b, bx);  // ab 1.59 Zaun, Tor, Scheibe (mit Verbindungen)
                    if (nb < 0) nb = isStairs(b) ? world.stairBoxesAt(x, y, z, bx) : shapeBoxes(b, bx, world.getMeta(x, y, z));  // ab 1.73 Treppen mit Ecken und umgedreht
                    if (nb > 0 && world.loaded(x, z)) {  // Treppe, Tür, Amboss, Respawnkern, Grabstein: nur ihre Quader
                        for (int qi = 0; qi < nb; ++qi) {
                            const Box& q = bx[qi];
                            if (x + q.x0 < ax1 - e && x + q.x1 > ax0 + e && y + q.y0 < ay1 - e && y + q.y1 > ay0 + e &&
                                z + q.z0 < az1 - e && z + q.z1 > az0 + e) {
                                hit = true;
                                best = std::max(best, y + q.y1);
                            }
                        }
                    } else {
                        hit = true;
                        best = std::max(best, float(y + 1));
                    }
                }
        if (top) *top = best;
        return hit;
    }

    // Schmuck (ab 1.44 zwei Plätze): trägt der Spieler diese Kette?
    // ab 1.95: alle Ketten und Accessoires in den acht Accessoire-Plätzen; dieselbe Sorte zweimal wirkt nicht doppelt
    bool wearsJewel(uint8_t t) const { for (const Stack& a : inv.acc) if (!a.empty() && a.type == t) return true; return false; }
    bool wearsX(uint16_t xi) const { for (const Stack& a : inv.acc) if (isX(a, xi)) return true; return false; }
    bool wearsAcc(uint16_t k) const { for (const Stack& a : inv.acc) if (!a.empty() && a.type == ACCESSORY && a.dmg == k) return true; return false; }
    bool isAccSlot(const Stack* p) const { return p >= inv.acc && p < inv.acc + Inventory::ACC_SLOTS; }
    // Fällt der Spieler (von oben kommend) auf eine Wasseroberfläche? Dann steht er auf ihr (pos.y = Oberkante der Wasserzelle).
    bool landOnWater(float ny) {
        const int fy = (int)std::floor(ny);
        if (pos.y < float(fy + 1) - 0.001f) return false;  // war schon darunter (im Wasser): normal schwimmen
        const float e = 0.001f;
        for (int k = 0; k < 4; ++k) {
            const int x = (int)std::floor(pos.x + ((k & 1) ? BODY_R - e : -BODY_R + e));
            const int z = (int)std::floor(pos.z + ((k & 2) ? BODY_R - e : -BODY_R + e));
            if (world.get(x, fy, z) == WATER && world.get(x, fy + 1, z) != WATER) { pos.y = float(fy + 1); return true; }
        }
        return false;
    }
    // Seitwärts gegen eine niedrige Kante (Treppenstufe, höchstens 0,6 hoch): automatisch hochsteigen
    bool tryStepUp(float nx, float nz, bool allowed) {
        if (!allowed) return false;
        float top;
        if (!collides(nx, pos.y, nz, &top)) return false;
        const float rise = top - pos.y;
        if (rise <= 0.f || rise > 0.6f || collides(nx, top + 0.001f, nz)) return false;
        pos.x = nx; pos.z = nz; pos.y = top + 0.001f;
        return true;
    }

    // ab 1.55: fester Takt der Welt (20 Takte/s), getrennt von der Bildrate: Tiere, Gegenstände am Boden, Wachstum, Laub,
    // Lava, Öfen und Recycler rechnen immer mit 50 ms. Gezeichnet wird zwischen den letzten beiden Takten (weich, auch bei 120 Bildern/s).
    static constexpr float TICK = 0.05f;
    float tickAcc = 0.f;
    float tickAlpha() const { return std::min(1.f, tickAcc / TICK); }
    void update(float dt) {
        updateParticles(dt);
        clockT += dt;
        recipeScanT += dt;  // ab 1.93: neue Zutaten im Inventar schalten Rezepte frei (zweimal je Sekunde nachsehen)
        if (recipeScanT >= 0.5f) { recipeScanT = 0.f; scanRecipeUnlocks(); }
        // ab 1.71 Welt-Einstellung Tag/Nacht: immer Tag (Mittag) oder immer Nacht (Mitternacht); zurück auf NORMAL läuft die Zeit
        // von dort einfach weiter
        if (dayMode == 1) worldTime = daynight::DAY_LEN * 0.5f;
        else if (dayMode == 2) worldTime = daynight::DAY_LEN + daynight::NIGHT_LEN * 0.5f;
        else worldTime = daynight::wrapTime(worldTime + dt);
        updateAshSky(dt);
        updateAmbientParticles(dt);  // ab 1.79
        updateCorpses(dt);
        updateCritters(dt);
        updateWeather(dt);  // ab 1.72
        updateCaveReverb(dt);  // ab 1.75
        if (nightVisionT > 0.f) nightVisionT = std::max(0.f, nightVisionT - dt);  // ab 1.75 Nachtsicht läuft ab
        if (soupT > 0.f) soupT = std::max(0.f, soupT - dt);  // ab 1.78 Gemüsesuppe läuft ab
        updateEating(dt);  // ab 1.76
        updateWatering(dt);  // ab 1.80
        updateRainSoil(dt);
        checkPortal(dt);     // ab 1.81 Schwefelloch
        updateMistOrbs(dt);
        updateSudMist(dt);
        updateAurora(dt);  // ab 1.69 Polarlichter im Winterwald
        updateFishing();
        tickAcc += dt;
        int ticks = 0;
        while (tickAcc >= TICK && ticks < 4) { tickAcc -= TICK; ++ticks; worldTick(TICK); }
        if (ticks == 4) tickAcc = std::min(tickAcc, TICK);  // sehr langsames Bild: nicht hinterherlaufen
        hurtFlash = std::max(0.f, hurtFlash - dt * 2.5f);
        if (dead) {  // Todesbildschirm: die Welt läuft weiter, der Spieler nicht
            moveX = moveY = 0;
            jumpHeld = false;
            mbValid = false;
            return;
        }
        updatePebbles(dt);  // ab 1.61 Steinschleuder
        updateMagic(dt);    // ab 1.67 Mana, Zauberstäbe, Leuchtstäbe
        {   // ab 2.03 in festen Teilschritten (höchstens 1/60 s): bei 30 Bildern je Sekunde oder einem Ruckler fiel man sonst bis zu
            // 2,5 Blöcke in einem Schritt und konnte durch eine dünne Decke rutschen
            const int n = std::max(1, int(std::ceil(dt / PLAYER_SUBSTEP - 1e-4f)));
            for (int i = 0; i < n; ++i) playerUpdate(dt / float(n));
        }
    }
    static constexpr float PLAYER_SUBSTEP = 1.f / 60.f;
    // Tier zum Zeichnen: Lage, Blickrichtung und Laufphase zwischen dem vorletzten und letzten Welttakt
    Mob interpMob(const Mob& m) const {
        if (!m.hasPrev) return m;
        const float a = m.stepN > 1 ? std::min(1.f, (float(m.stepI) + tickAlpha()) / float(m.stepN)) : tickAlpha();  // ab 1.66: über mehrere Takte
        const float dx = m.x - m.px, dy = m.y - m.py, dz = m.z - m.pz;
        if (dx * dx + dy * dy + dz * dz > 16.f) return m;  // versetzt (z. B. neu erschienen): nicht durch die Welt gleiten
        Mob r = m;
        r.x = m.px + dx * a; r.y = m.py + dy * a; r.z = m.pz + dz * a;
        float dyaw = m.yaw - m.pyaw;
        while (dyaw > 3.14159265f) dyaw -= 6.2831853f;
        while (dyaw < -3.14159265f) dyaw += 6.2831853f;
        r.yaw = m.pyaw + dyaw * a;
        if (std::fabs(m.phase - m.pphase) < 2.f) r.phase = m.pphase + (m.phase - m.pphase) * a;
        return r;
    }
    void worldTick(float dt) {
        if (mpRole == MP_CLIENT) {  // ab 2.03 Mitspieler: Welt, Tiere, Wasser und Öfen rechnet der Gastgeber; hier nur die eigenen Gegenstände
            for (ItemDrop& d : drops) { d.pp = d.p; d.hasPrev = true; }
            updateDrops(dt);
            if (mpOpenKind && !mpAwaitOpen) {  // offener Behälter läuft hier weiter (sein Inhalt geht an den Gastgeber)
                const auto& k = mpOpenKey;
                if (mpOpenKind == MC_FURNACE) { auto it = furnaces.find(k); if (it != furnaces.end()) it->second.update(dt); }
                else if (mpOpenKind == MC_POLY) { auto it = polymers.find(k); if (it != polymers.end()) polymerUpdate(it->second, dt); }
                else if (mpOpenKind == MC_CRUSH) { auto it = crushers.find(k); if (it != crushers.end()) it->second.update(dt, crushResult); }
                else if (mpOpenKind == MC_RECYCLER) { auto it = recyclers.find(k); if (it != recyclers.end()) it->second.update(dt); }
            }
            return;
        }
        for (Mob& m : mobs) {  // ab 1.66: Tiere mit seltenerem Takt behalten ihren Ausgangspunkt, bis ihr nächster Schritt dran ist
            if (++m.stepI < m.stepN) continue;
            m.stepI = 0;
            m.px = m.x; m.py = m.y; m.pz = m.z; m.pyaw = m.yaw; m.pphase = m.phase; m.hasPrev = true;
        }
        for (ItemDrop& d : drops) { d.pp = d.p; d.hasPrev = true; }
        updateSaplings(dt);
        updateGrass(dt);
        processLeafDecay();
        updateDrops(dt);
        updateMobs(dt);
        if (world.tickLava(dt)) needsSave = true;  // Lava fließt nach / weicht zurück
        if (world.tickWater(dt)) needsSave = true;  // ab 1.68 Wasser ebenso
        for (auto& kv : recyclers) {  // Recycler arbeiten ebenso weiter (ab 1.38)
            if (mpLockedByPeer(MC_RECYCLER, kv.first)) continue;  // ab 2.03: rechnet gerade ein Mitspieler
            kv.second.update(dt);
            if (kv.second.busy()) needsSave = true;
        }
        for (auto& kv : polymers) {  // ab 1.73 Polymerisatoren ebenso; in Betrieb leuchtet die Anzeige (Zustand Bit 2)
            if (!mpLockedByPeer(MC_POLY, kv.first)) polymerUpdate(kv.second, dt);
            if (kv.second.burn > 0.f) needsSave = true;
            const auto& k = kv.first;
            if (!world.loaded(k[0], k[2]) || world.get(k[0], k[1], k[2]) != POLY_B) continue;
            const int m = world.getMeta(k[0], k[1], k[2]);
            const int want = (m & ~4) | (kv.second.burn > 0.f ? 4 : 0);
            if (want != m) world.set(k[0], k[1], k[2], POLY_B, uint8_t(want));
        }
        for (auto& kv : crushers) {  // ab 1.76 Zerkleinerer ebenso; in Betrieb leuchtet der rote Knopf (Zustand Bit 2)
            if (!mpLockedByPeer(MC_CRUSH, kv.first)) kv.second.update(dt, crushResult);
            const bool on = kv.second.burn > 0.f && !kv.second.idle;
            if (on) needsSave = true;
            const auto& k = kv.first;
            if (!world.loaded(k[0], k[2]) || world.get(k[0], k[1], k[2]) != CRUSHER_B) continue;
            const int m = world.getMeta(k[0], k[1], k[2]);
            const int want = (m & ~4) | (on ? 4 : 0);
            if (want != m) world.set(k[0], k[1], k[2], CRUSHER_B, uint8_t(want));
        }
        for (auto& kv : furnaces) {  // Öfen arbeiten weiter, auch wenn man weit weg ist
            if (!mpLockedByPeer(MC_FURNACE, kv.first)) kv.second.update(dt);
            if (kv.second.burn > 0.f && !kv.second.idle) needsSave = true;
            // brennt er, zeigt der Block Feuer und leuchtet (FURNACE_LIT), sonst wieder der normale Ofen
            const auto& k = kv.first;
            if (!world.loaded(k[0], k[2])) continue;
            const uint8_t cur = world.get(k[0], k[1], k[2]);
            const uint8_t want = (kv.second.burn > 0.f && !kv.second.idle) ? uint8_t(FURNACE_LIT) : uint8_t(FURNACE);  // ab 1.74: ruhendes Erdöl ohne Flamme
            if ((cur == FURNACE || cur == FURNACE_LIT) && cur != want) world.set(k[0], k[1], k[2], want);
        }
    }
    void playerUpdate(float dt) {
        double t = now();
        moveX = moveY = 0;
        jumpHeld = false;
        bool breakHeld = false;
        balVert = 0.f;
        const float joyR = H * 0.15f * hudK();
        for (auto& tc : touches) {
            if (!tc.active) continue;
            ++tc.frames;
            if (tc.role == Touch::MOVE) {
                float dx = (tc.x - tc.sx) / joyR, dy = (tc.y - tc.sy) / joyR;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > 1.f) { dx /= len; dy /= len; len = 1.f; }
                if (len > 0.1f) { moveX = dx; moveY = dy; }
            } else if (tc.role == Touch::JUMP) {
                if (riding >= 0 || noclip) balVert = tc.y < jumpY() ? 1.f : -1.f;  // ab 1.61 im Ballon (ab 1.70 auch Noclip): Höhensteuerung (oben = steigen, unten = sinken)
                else jumpHeld = true;
            } else if (tc.role == Touch::LOOK) {
                // Gedrückt halten (ohne vorher zu wischen) = Abbauen. Danach darf der Finger weiter zielen.
                // ab 1.61 zusätzlich mindestens 3 Bilder: Nach dem Setzen baut das Spiel den Chunk sofort neu; ein dabei langes Bild ließ
                // ein kurzes Tippen wie Halten aussehen (es wurde abgebaut statt gesetzt und als abgebauter Block gezählt)
                if (!tc.breaking && !tc.moved && t - tc.t0 >= HOLD_BREAK_S && tc.frames >= 3) tc.breaking = true;
                if (tc.breaking) breakHeld = true;
            }
        }
        padPlay(dt, breakHeld);  // Controller (falls benutzt)
        if (breakHeld && !invOpen && swingPh >= 1.f) swingPh = 0.f;  // beim Abbauen schlägt die Hand immer wieder
        if (swingPh < 1.f) swingPh = std::min(1.f, swingPh + dt / 0.30f);  // ein Schlag dauert 0,3 s

        // Abbauen: Der anvisierte Block bekommt Risse und zerbricht nach seiner Abbauzeit.
        // Wechselt das Ziel oder wird der Button losgelassen, beginnt der Fortschritt von vorn.
        if (breakHeld && !invOpen) {
            V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
            RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
            float balT = 0.f;
            const int bi = riding < 0 ? balloonAtRay(e, d, 5.f, balT) : -1;  // ab 1.61: Heißluftballon abbauen (1 s), er kommt ins Inventar
            if (bi >= 0 && balT <= blockRayDist(e, h)) {
                mbValid = false;
                mbProg = 0.f;
                if (bi != balBreak) { balBreak = bi; balProg = 0.f; mbHitT = 0.f; }
                balProg += dt / 1.0f;
                mbHitT -= dt;
                if (mbHitT <= 0.f) {
                    const Balloon& b = balloons[size_t(bi)];
                    sfx.play(SM_WOOD, SK_HIT, 0.5f);
                    spawnBreakParticles((int)std::floor(b.x), (int)std::floor(b.y), (int)std::floor(b.z), PLANKS, 2);
                    mbHitT = 0.27f;
                }
                if (balProg >= 1.f) { breakBalloon(bi); balBreak = -1; balProg = 0.f; }
            } else if (!h.hit || unbreakable(world.get(h.x, h.y, h.z))) {  // Grundgestein lässt sich nicht abbauen
                mbValid = false;
                mbProg = 0.f;
            } else if (!mbValid || h.x != mbx || h.y != mby || h.z != mbz) {
                mbValid = true;
                mbx = h.x; mby = h.y; mbz = h.z;
                mbProg = 0.f;
                mbPartT = 0.f;
                mbHitT = 0.f;
            } else {
                // Abbauzeit je nach Block und Werkzeug in der Hand (ein Werkzeugwechsel wirkt sofort)
                mbTime = std::max(0.02f, breakResult(world.get(mbx, mby, mbz), inv.slots[selected], world.getMeta(mbx, mby, mbz)).time);
                mbProg += dt / mbTime;
                mbHitT -= dt;
                if (mbHitT <= 0.f) {  // Schlaggeräusch während des Abbauens
                    // ab 1.46: Aufnahmen von Spitzhacke und Schaufel je nach Block (auch mit der Faust), sonst das erzeugte Geräusch
                    const uint8_t hb = world.get(mbx, mby, mbz);
                    const int bt = blockProps(hb).bestTool;
                    if (bt == TC_PICK) sfx.playRec(REC_PICK, 0.50f);  // ab 1.76 weichere Aufnahme
                    else if (bt == TC_SHOVEL) sfx.playRec(REC_SHOVEL, 0.55f);
                    else sfx.play(soundMatM(hb, world.getMeta(mbx, mby, mbz)), SK_HIT, 0.5f);
                    mbHitT = 0.27f;
                }
                mbPartT -= dt;
                if (mbPartT <= 0.f) {  // beim Abbauen bröseln kleine Splitter
                    spawnBreakParticles(mbx, mby, mbz, world.get(mbx, mby, mbz), 2);
                    mbPartT = 0.2f;
                }
                if (mbProg >= 1.f) {
                    breakBlock(mbx, mby, mbz);
                    mbValid = false;
                    mbProg = 0.f;
                }
            }
        } else {
            mbValid = false;
            mbProg = 0.f;
            balBreak = -1;
            balProg = 0.f;
        }

        // ab 1.55 stabile Physik: die Bewegung des Spielers läuft in festen Schritten von 1/240 s, unabhängig von der Bildrate
        // (vorher ein Schritt je Bild bis 50 ms: Sprunghöhe und Fall hingen etwas von der Bildrate ab). Der Rest bleibt für das
        // nächste Bild; 1/240 s ist so kurz, dass man das Ruckeln nicht sieht (auch ohne Zwischenwerte beim Zeichnen).
        physAcc += dt;
        int steps = 0;
        if (seated) {  // ab 1.69: sitzen (das Möbel verschwindet: aufstehen)
            physAcc = 0.f;
            if (!isSeat(world.get(seatX, seatY, seatZ))) standUp();
            else { pos = seatPos(seatX, seatY, seatZ); vy = 0.f; fallPeak = pos.y; }
        } else if (riding >= 0) { physAcc = 0.f; moveBalloon(dt); }  // ab 1.61: im Ballon steuert der Joystick den Ballon
        else if (noclip) { physAcc = 0.f; moveNoclip(dt); }  // ab 1.70: frei fliegen, durch alle Blöcke
        else while (physAcc >= PHYS_STEP && steps < 16) { physAcc -= PHYS_STEP; movePlayer(PHYS_STEP); ++steps; }
        if (steps == 16) physAcc = 0.f;
        {   // ab 1.60 Statistik: Spielzeit, gelaufene und geschwommene Strecke (Sprünge über 3 Blöcke = Teleport, zählt nicht)
            stats.playTime += dt;
            const float ddx = pos.x - statPX, ddz = pos.z - statPZ, dd = std::sqrt(ddx * ddx + ddz * ddz);
            if (statPrevOk && dd < 3.f && riding < 0) {  // im Ballon zählt nichts als gelaufen
                if (world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.5f), (int)std::floor(pos.z)) == WATER) stats.swum += dd;
                else stats.walked += dd;
            }
            statPX = pos.x; statPZ = pos.z; statPrevOk = true;
        }
    }
    static constexpr float PHYS_STEP = 1.f / 240.f;
    // ab 1.70 Noclip (Welt-Einstellung): keine Schwerkraft und keine Kollision. Der Joystick bewegt waagerecht in Blickrichtung,
    // die Höhensteuerung (wie im Ballon) hebt und senkt. Kein Fallschaden, kein Ertrinken.
    static constexpr float NOCLIP_SPEED = 9.f;
    void moveNoclip(float dt) {
        const float fwd = -moveY, str = moveX;
        const float fx = std::sin(yaw), fz = -std::cos(yaw), rx = std::cos(yaw), rz = std::sin(yaw);
        pos.x += (fx * fwd + rx * str) * NOCLIP_SPEED * dt;
        pos.z += (fz * fwd + rz * str) * NOCLIP_SPEED * dt;
        pos.y = std::max(1.f, std::min(float(CY) + 40.f, pos.y + balVert * NOCLIP_SPEED * 0.8f * dt));
        vy = 0.f; fallPeak = pos.y; onGround = false;
        air = AIR_MAX; drownT = 1.f; burnT = 0.f; lavaDmgT = 0.f;
    }
    float physAcc = 0.f;
    float sudDmgT = 0.f;                     // ab 1.81 Schwefelsud: Zeit bis zum nächsten Giftschaden
    static constexpr float SUD_DMG = 1.f;    // ein halbes Herz je Sekunde (alte Einheiten)
    float kbX = 0.f, kbZ = 0.f;              // ab 1.81 Rückstoß (Basaltkoloss), Blöcke/s, klingt ab
    // ab 1.91: jeder Gegnertreffer stößt den Spieler zurück, weg von (fx, fz); kräftiger bei mehr Schaden, dazu ein kleiner Hüpfer
    void knockFrom(float fx, float fz, float strength, float lift) {
        if (dead || godImmortal || wearsAcc(ACC_ROOT)) return;  // ab 1.95 Wurzelschild: kein Rückstoß
        float ex = pos.x - fx, ez = pos.z - fz;
        float ed = std::sqrt(ex * ex + ez * ez);
        if (ed < 0.01f) { ex = std::sin(yaw + 3.14159265f); ez = -std::cos(yaw + 3.14159265f); ed = 1.f; }  // genau darauf: nach hinten
        kbX = ex / ed * strength; kbZ = ez / ed * strength;
        if (onGround) { vy = std::max(vy, lift); onGround = false; }
    }
    static float knockFor(float dmg) { return std::min(11.f, 5.5f + dmg * 0.6f); }  // Schaden in alten Einheiten
    void movePlayer(float dt) {
        const uint8_t bodyB = world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.5f), (int)std::floor(pos.z));
        const bool inLava = isLava(bodyB) || isLava(world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.05f), (int)std::floor(pos.z)));
        bool inWater = isWaterLike(bodyB);  // ab 1.69 schwimmt man auch in Erdöl (langsamer)
        const bool inOil = bodyB == OIL;
        // volle Glasit-Rüstung: 30 % schneller (ab 1.31); Bernsteinkette im Schmuckplatz: weitere 20 % (ab 1.61, vorher 10 %; beides zusammen 56 %)
        const bool amber = wearsJewel(AMBER_NECKLACE);
        const float landSpeed = 4.5f * (fullArmorSet(inv.armor, 3) ? 1.3f : 1.f) * (amber ? 1.2f : 1.f)  /* ab 1.61: 20 % (vorher 10 %) */ * soupBoost() /* ab 1.78 */;
        const bool webbed = bodyB == COBWEB_B || world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 1.4f), (int)std::floor(pos.z)) == COBWEB_B;  // ab 1.75 Spinnwebe bremst
        const bool tide = inWater && !inOil && wearsAcc(ACC_TIDE);  // ab 1.95 Gezeitenperle: doppelt so schnell schwimmen
        const float speed = (inLava ? 1.3f : (inOil ? 1.8f : (inWater ? 2.7f * (tide ? ACC_TIDE_MUL : 1.f) : landSpeed))) * (webbed ? 0.3f : 1.f);  // Lava ist zäh, Erdöl etwas
        float fwd = -moveY, str = moveX;
        float vx = (std::sin(yaw) * fwd + std::cos(yaw) * str) * speed;
        float vz = (-std::cos(yaw) * fwd + std::sin(yaw) * str) * speed;
        if (kbX != 0.f || kbZ != 0.f) {  // ab 1.81 Rückstoß: schiebt mit, klingt in etwa 0,4 s ab
            vx += kbX; vz += kbZ;
            const float k = std::exp(-dt * (onGround ? 7.f : 2.5f));
            kbX *= k; kbZ *= k;
            if (std::fabs(kbX) + std::fabs(kbZ) < 0.05f) kbX = kbZ = 0.f;
        }
        const float px0 = pos.x, py0 = pos.y, pz0 = pos.z;  // für die Schrittgeräusche
        const float vyIn = vy;
        const bool startGround = onGround;  // ab 1.67: Doppelsprung erst nach dem Absprung

        if (inLava) {
            vy -= 6.f * dt;                 // Lava bremst stark, man sinkt langsam
            if (vy < -1.5f) vy = -1.5f;
            if (jumpHeld) vy = std::max(2.2f, waterLeapSpeed(vx, vz));  // langsam nach oben, am Rand hinaus
        } else if (inWater) {
            vy -= 8.f * dt;                 // Wasser bremst den Fall
            if (vy < -3.f) vy = -3.f;
            if (jumpHeld) {
                vy = tide ? 5.f : 3.5f;     // nach oben schwimmen (ab 1.95 mit der Gezeitenperle schneller)
                vy = std::max(vy, waterLeapSpeed(vx, vz));  // am Ufer: Satz hinaus auf die Kante
            }
        } else {
            vy -= 28.f * dt;
            if (vy < -50.f) vy = -50.f;
            if (jumpHeld && onGround) { vy = 9.f; onGround = false; ++stats.jumps; }
        }
        // Leiter: Springen halten oder den Joystick nach vorn drücken = hochklettern, sonst langsam hinunterrutschen
        // ab 1.66: mit Kletterkrallen in der Hand (ab 1.75: mit der Spinnenkette) genauso an jeder festen Wand
        const bool ladder = !inLava && (onLadder() || clawsOnWall());
        if (ladder) {
            if (jumpHeld || moveY < -0.3f) vy = 2.4f;
            else vy = std::max(vy, -1.5f);
        }
        // ab 1.67: Blitzkette = Doppelsprung (in der Luft die Sprungtaste neu drücken), volle Voltaritrüstung = Gleiten
        // (Sprungtaste in der Luft halten: langsam nach vorn und unten segeln, kein Fallschaden)
        const bool jumpEdge = jumpHeld && !jumpPrev;
        jumpPrev = jumpHeld;
        if (startGround || onGround || inWater || inLava || ladder) airJumpUsed = false;
        if (!startGround && !onGround && !inWater && !inLava && !ladder && jumpEdge && !airJumpUsed && wearsJewel(BOLT_NECKLACE) && riding < 0) {  // (der Böenkristall ab 1.99 entfernt)
            airJumpUsed = true;
            vy = 9.f;
            ++stats.jumps;
            spawnSparkBurst(pos.x, pos.y, pos.z, 10);
            sfx.playFx(FX_POP, 0.35f);
        }
        gliding = false;
        if (!onGround && !inWater && !inLava && !ladder && jumpHeld && !jumpEdge && vy < 0.f && riding < 0 && fullArmorSet(inv.armor, ARMOR_VOLTARITE)) {
            gliding = true;
            vy = std::max(vy, -GLIDE_SINK);
            const float gx = std::sin(yaw), gz = -std::cos(yaw);
            const float cur = vx * gx + vz * gz;  // Anteil in Blickrichtung
            if (cur < GLIDE_SPEED) { vx += gx * (GLIDE_SPEED - cur); vz += gz * (GLIDE_SPEED - cur); }
            fallPeak = pos.y;
        }

        const bool canStep = onGround && !inWater && !inLava;
        float nx = pos.x + vx * dt;
        bool wantHop = false;  // ab 1.47: Auto-Springen vor einer 1 Block hohen Kante
        auto hopCheck = [&](float hx, float hz) {
            if (!autoJump || !canStep || ladder || std::hypot(moveX, moveY) < 0.3f) return;
            if (collides(hx, pos.y + 1.05f, hz) || collides(pos.x, pos.y + 1.05f, pos.z)) return;  // zu hoch oder kein Platz über dem Kopf
            wantHop = true;
        };
        if (!collides(nx, pos.y, pos.z)) pos.x = nx; else if (!tryStepUp(nx, pos.z, canStep)) hopCheck(nx, pos.z);
        float nz = pos.z + vz * dt;
        if (!collides(pos.x, pos.y, nz)) pos.z = nz; else if (!tryStepUp(pos.x, nz, canStep)) hopCheck(pos.x, nz);
        if (wantHop && vy <= 0.f) { vy = 9.f; onGround = false; ++stats.jumps; }

        const float yPreV = pos.y;  // ab 1.66: für die Kletter-Statistik
        const bool wasGround = onGround;
        const float vyLand = vy;
        onGround = false;
        float ny = pos.y + vy * dt;
        float landTop;
        if (collides(pos.x, ny, pos.z, &landTop)) {
            if (vy < 0) {
                pos.y = landTop;  // auf die Oberkante (ganzer Block oder Treppenstufe)
                onGround = true;
                if (!wasGround && vyLand < -6.f) landDip = std::min(0.12f, (-vyLand - 5.f) * 0.010f);  // Kamera federt kurz ab
                if (!wasGround) {  // Fallschaden: 1 Punkt (halbes Herz) je Block über 3 Blöcken Fallhöhe
                    const float fall = fallPeak - pos.y;
                    if (onJellyBlock()) {  // ab 1.63 Geleeblock: kein Fallschaden, federt wie Gummi zurück (jeder Hüpfer niedriger)
                        const float up = -vyLand * JELLY_BOUNCE;
                        if (up > JELLY_MIN_BOUNCE) { jellyBounceV = up; sfx.play(SM_SNOW, SK_STEP, std::min(0.8f, 0.25f + up / 30.f)); }
                    } else if (fall > 3.5f && !fullArmorSet(inv.armor, 4) && !wearsJewel(FEATHER_NECKLACE)) hurt(std::ceil(fall - 3.5f) * (wearsAcc(ACC_FEATHERFALL) ? ACC_FALL_MUL : 1.f), false, CAUSE_FALL);  /* ab 1.95 Sturzfeder: halb so viel */  // volle Frostium-Rüstung oder Federkette (ab 1.61): kein Fallschaden
                    fallPeak = pos.y;
                }
                if (!wasGround && vyLand < -8.f) {  // harter Aufprall
                    const int ux = (int)std::floor(pos.x), uy = (int)std::floor(pos.y) - 1, uz = (int)std::floor(pos.z);
                    uint8_t under = world.get(ux, uy, uz);
                    if (under != AIR && under != JELLY_BLOCK && !touchesWater() && dryT >= 0.5f) sfx.play(soundMatM(under, world.getMeta(ux, uy, uz)), SK_LAND, std::min(1.f, (-vyLand - 6.f) / 16.f + 0.25f));
                }
            }
            vy = 0;
            if (jellyBounceV > 0.f) { vy = jellyBounceV; onGround = false; jellyBounceV = 0.f; }  // ab 1.63: zurückfedern
        } else if (vy <= 0.f && !inWater && wearsJewel(CROSS_NECKLACE) && landOnWater(ny)) {
            // Kreuzkette (ab 1.44): auf der Wasseroberfläche stehen und laufen wie auf festem Boden
            onGround = true;
            vy = 0;
            fallPeak = pos.y;
        } else {
            pos.y = ny;
        }

        // Geräusche: Plätschern im Wasser, sonst Schritte je nach Untergrund (alle ca. 1,9 Blöcke)
        // ab 1.47: Sobald Füße, Körper oder Kopf Wasser berühren (auch beim Auf-und-ab an der Oberfläche
        // mit gehaltener Sprungtaste), gibt es nur Schwimmgeräusche, keine Schritte und keinen Aufprall.
        float moved = std::hypot(pos.x - px0, pos.z - pz0);
        const bool wet = touchesWater();
        dryT = wet ? 0.f : dryT + dt;  // Zeit seit dem letzten Wasserkontakt (Wippen an der Oberfläche zählt als nass)
        if (wet || dryT < 0.5f) {
            if (!wasInWater && wet) sfx.play(SM_WATER, SK_LAND, std::min(1.f, 0.4f + std::max(0.f, -vyIn) / 14.f));
            stepDist = 0.f;  // ab 1.63: statt einzelner Plätscher läuft beim Schwimmen die Schwimm-Schleife (siehe unten)
        } else if (onGround) {
            stepDist += moved;
            if (stepDist >= 1.9f) {
                stepDist = 0.f;
                const int ux = (int)std::floor(pos.x), uy = (int)std::floor(pos.y - 0.2f), uz = (int)std::floor(pos.z);
                uint8_t under = world.get(ux, uy, uz);
                if (under != AIR && under != WATER) sfx.play(soundMatM(under, world.getMeta(ux, uy, uz)), SK_STEP, 0.4f);  // ab 1.73 mit zweitem Material
            }
        }
        wasInWater = wet || dryT < 0.5f;
        {   // ab 1.63: Schwimmgeräusch als Schleife, solange man sich im Wasser bewegt (auch auf und ab)
            const float spd = dt > 1e-4f ? std::hypot(moved, std::fabs(pos.y - py0)) / dt : 0.f;
            const float tgt = (wet && !dead && spd > 0.6f) ? std::min(0.55f, 0.2f + spd * 0.09f) : 0.f;
            setSwimLoop(tgt);
        }
        {   // Kamera wippt beim Laufen leicht (ein Schritt = ein Wippen), im Wasser und in der Luft nicht
            const float spd = dt > 1e-4f ? moved / dt : 0.f;
            const float target = (onGround && !inWater && spd > 0.4f) ? std::min(1.f, spd / 4.5f) : 0.f;
            bobAmp += (target - bobAmp) * std::min(1.f, dt * 8.f);
            if (target > 0.f) {
                bobPhase += moved * (3.14159265f / 1.9f);
                if (bobPhase > 6.2831853f) bobPhase -= 6.2831853f;
            }
            landDip -= landDip * std::min(1.f, dt * 8.f);
        }
        if (pos.y < -20.f) { pos.y = 70.f; vy = 0; fallPeak = pos.y; }  // Notfall: aus der Welt gefallen

        // Fallhöhe merken: Wasser und Lava fangen den Fall ab
        if (ladder && !inWater && pos.y > yPreV) stats.climbed += pos.y - yPreV;  // ab 1.66: geklettert (Leiter oder Krallen)
        if (onGround || inWater || inLava || ladder) fallPeak = pos.y; else fallPeak = std::max(fallPeak, pos.y);  // Leiter fängt den Fall ab
        // Lava: sofort und dann alle 0,5 s 4 Punkte (2 Herzen); danach brennt man noch 8 s (1 Punkt je Sekunde), Wasser löscht
        const bool lavaProof = fullArmorSet(inv.armor, 2);  // volle Feueropal-Rüstung: immun gegen Lava und Feuer (nur Feueropal)
        if (lavaProof) burnT = 0.f;
        if (inLava && !lavaProof) {
            lavaDmgT -= dt;
            if (lavaDmgT <= 0.f) { hurt(4.f, false, CAUSE_LAVA); lavaDmgT = 0.5f; }
            burnT = 8.f;
            burnTickT = 1.f;
        } else if (!inLava) {
            lavaDmgT = 0.f;
            if (inWater) burnT = 0.f;
            if (burnT > 0.f) {
                burnT -= dt;
                burnTickT -= dt;
                if (burnTickT <= 0.f) { hurt(1.f, false, CAUSE_FIRE); burnTickT = 1.f; }
            }
        }
        // ab 1.81 Schwefelsud ist giftig: solange man darin steht oder schwimmt, jede Sekunde ein halbes Herz (durch jede Rüstung);
        // ab 1.89 macht die Schwefelkette in ihrem Platz immun dagegen
        const uint8_t headB = world.get((int)std::floor(pos.x), (int)std::floor(pos.y + EYE_H), (int)std::floor(pos.z));
        if (!wearsX(XI_SULFUR_NECKLACE) && (bodyB == SUD || headB == SUD || world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.05f), (int)std::floor(pos.z)) == SUD) && !dead) {
            sudDmgT -= dt;
            if (sudDmgT <= 0.f) { hurt(SUD_DMG, true, CAUSE_SUD); sudDmgT = 1.f; }
        } else sudDmgT = 0.f;
        // Luft: Kopf unter Wasser zehrt 10 s lang, danach Ertrinken
        const bool gills = fullArmorSet(inv.armor, ARMOR_AZURITE);  // ab 1.52: volle Azurit- (oder Schatten-)Rüstung atmet unter Wasser
        if (((headB == WATER && !gills) || headB == OIL || headB == SUD) && !dead) {  // ab 1.69: in Erdöl hilft auch die Azuritrüstung nicht (ab 1.81 ebenso im Sud)
            air = std::max(0.f, air - dt / (headB == WATER && wearsAcc(ACC_GILLS) ? ACC_GILLS_MUL : 1.f));  // ab 1.95 Kiemenmuschel: viermal so lange
            if (air <= 0.f) {
                drownT -= dt;
                if (drownT <= 0.f) { hurt(2.f, true, headB == OIL ? CAUSE_OIL : CAUSE_DROWN); drownT = 1.f; }
            }
        } else {
            air = std::min(AIR_MAX, air + dt * AIR_MAX / 2.f);
            drownT = 0.f;
        }
        // Keine Erholung von allein (ab 1.29): Leben kommt nur durch Essen zurück
    }

    // Schwimmt man mit gehaltenem Springen am Ufer gegen eine Kante (Block bis einen über der Wasserfläche, mit zwei freien Zellen darüber),
    // gibt es einen Satz hinaus aufs Land. Liefert die nötige Startgeschwindigkeit nach oben oder 0, wenn keine Kante da ist.
    float waterLeapSpeed(float vx, float vz) const {
        const float sp = std::hypot(vx, vz);
        if (sp < 0.3f) return 0.f;  // gegen die Kante bewegen, sonst bleibt es beim normalen Hochschwimmen
        const int hx = (int)std::floor(pos.x), hz = (int)std::floor(pos.z);
        if (isLiquid(world.get(hx, (int)std::floor(pos.y + 1.2f), hz))) return 0.f;  // Oberkörper noch unter Wasser: erst auftauchen
        const float dirs[3][2] = {{vx / sp, vz / sp}, {vx > 0.f ? 1.f : -1.f, 0.f}, {0.f, vz > 0.f ? 1.f : -1.f}};
        const int yF = (int)std::floor(pos.y);
        float best = 0.f;
        for (int d = 0; d < 3; ++d) {
            if (d == 1 && std::fabs(vx) < 0.35f * sp) continue;
            if (d == 2 && std::fabs(vz) < 0.35f * sp) continue;
            const float reach = BODY_R + 0.12f;
            const int fx = (int)std::floor(pos.x + dirs[d][0] * reach), fz = (int)std::floor(pos.z + dirs[d][1] * reach);
            if (fx == hx && fz == hz) continue;
            for (int k = 0; k <= 1; ++k) {  // Kante in Höhe der Füße (bündig mit dem Wasser) oder einen Block darüber
                const int yL = yF + k;
                if (solid(fx, yL, fz) && !solid(fx, yL + 1, fz) && !solid(fx, yL + 2, fz)) {
                    const float rise = float(yL + 1) - pos.y;  // so weit muss man hoch, um oben zu stehen
                    best = std::max(best, std::sqrt(2.f * 28.f * (rise + 0.30f)));
                    break;
                }
            }
        }
        return best;
    }

    // ----- Abbauen / Setzen -----
    // Ungefähres Licht an einer Stelle für Tiere und Splitter (ab 1.55 aus drawMobs herausgelöst): Himmelslicht nach Tiefe unter
    // der Oberfläche, Fackel- und Phantomlicht nach Abstand zu den Fackeln der Nachbar-Chunks
    void approxLight(float x, float y, float z, float& light, float& torchL, float& blueL) const {
        const int sh = world.surfaceHeight((int)std::floor(x), (int)std::floor(z));
        const float depth = sh < 0 ? 0.f : float(sh) - (y + 0.5f);
        // ab 1.45: in Höhlen fällt das Himmelslicht nach wenigen Blöcken auf 0; unter Bäumen und Dächern bleibt es hell.
        // ab 1.46 nie dunkler als Blöcke ohne Himmelslicht: die Textur bleibt erkennbar; ab 1.55 dunklere Höhlen (0,30 statt 0,45)
        light = 1.f;
        if (depth > 0.f) light = depth < 4.f ? std::max(0.30f, 0.88f - 0.03f * depth) : std::max(skyBrightness(0.f), 0.76f - 0.11f * (depth - 4.f));
        torchL = 0.f; blueL = 0.f;
        const int mcx = World::floorDiv((int)std::floor(x), CX), mcz = World::floorDiv((int)std::floor(z), CZ);
        for (int ddx = -1; ddx <= 1; ++ddx)
            for (int ddz = -1; ddz <= 1; ++ddz)
                if (const Chunk* tc = world.find(mcx + ddx, mcz + ddz))
                    for (const auto& t : tc->torches) {
                        const float tx = t[0] + 0.5f - x, ty = t[1] + 0.5f - (y + 0.8f), tz = t[2] + 0.5f - z;
                        const float l = 1.f - (std::fabs(tx) + std::fabs(ty) + std::fabs(tz)) / 14.f;  // wie das Fackellicht: 1 Stufe je Block
                        if (isBlueLight(world.get(t[0], t[1], t[2]))) blueL = std::max(blueL, l);  // ab 1.54 hellblau (ab 1.67 auch Leuchtstäbe)
                        else torchL = std::max(torchL, l);
                    }
    }

    // ab 1.66: Licht je Tier zwischengespeichert (approxLight geht alle Fackeln von 9 Chunks durch)
    void mobLight(const Mob& m0, const Mob& m, float& light, float& torchL, float& blueL) {
        const int bx = (int)std::floor(m.x), by = (int)std::floor(m.y), bz = (int)std::floor(m.z);
        const float t = float(clockT);
        if (bx != m0.litX || by != m0.litY || bz != m0.litZ || t - m0.litAge > 0.5f || t < m0.litAge) {
            approxLight(m.x, m.y, m.z, m0.litL, m0.litT, m0.litB);
            m0.litX = bx; m0.litY = by; m0.litZ = bz; m0.litAge = t;
        }
        light = m0.litL; torchL = m0.litT; blueL = m0.litB;
    }

    // ab 1.62: kleine rote Blutpartikel, wenn ein Tier getroffen wird (nicht bei Geist und Qualle)
    void spawnBlood(float x, float y, float z, int count = 10) {
        if (lowPerf) count = std::max(1, count / 3);  // ab 1.67 Leistungsmodus: weniger Partikel
        const float invN = 1.f / ATLAS_N;
        float lt, tl, bl;
        approxLight(x, y, z, lt, tl, bl);
        tl = std::max(tl, bl);
        for (int i = 0; i < count; ++i) {
            Particle q;
            q.p = {x + (frand() - 0.5f) * 0.5f, y + (frand() - 0.5f) * 0.5f, z + (frand() - 0.5f) * 0.5f};
            q.v = {(frand() - 0.5f) * 2.6f, 1.0f + frand() * 2.4f, (frand() - 0.5f) * 2.6f};
            q.life = 0.35f + 0.35f * frand();
            q.size = 0.025f + 0.025f * frand();
            const int rx = int(frand() * 3.99f), ry = int(frand() * 3.99f);
            q.u0 = ((TILE_BLOOD % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
            q.v0 = ((TILE_BLOOD / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
            q.lt = lt; q.tl = tl;
            particles.push_back(q);
        }
        if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
    }
    // ab 1.62: Tierstimmen (Assets beim ersten Gebrauch laden; ohne App, z. B. in Tests, still)
    bool voicesLoaded = false;
    bool swimLoaded = false;
    void setSwimLoop(float v) {
        if (!swimLoaded && v > 0.f) {  // ab 1.75: ruhige, erzeugte Schleife statt der Aufnahme
            swimLoaded = true;
            sfx.mixer.setLoop(sfx.bank.swimLoop);
        }
        sfx.mixer.setLoopTarget(v * sfx.cat[SoundSystem::SC_AMBIENT]);  // ab 1.68 Regler "Wasser und Umgebung"
    }
    // ab 1.67: Zaubergeräusche der drei Stäbe (beim ersten Zaubern geladen)
    bool spellsLoaded = false;
    void loadSpellSounds() {
        spellsLoaded = true;
        if (!app || !app->activity || !app->activity->assetManager) return;
        static const char* N[3] = {"sounds/spell_fire.raw", "sounds/spell_frost.raw", "sounds/spell_bolt.raw"};
        for (int k = 0; k < 3; ++k) {
            AAsset* a = AAssetManager_open(app->activity->assetManager, N[k], AASSET_MODE_BUFFER);
            if (!a) continue;
            const off_t len = AAsset_getLength(a);
            std::vector<int16_t>& out = sfx.bank.spell[k];
            out.resize(size_t(len) / 2);
            if (AAsset_read(a, out.data(), size_t(len / 2) * 2) != int(len / 2) * 2) out.clear();
            AAsset_close(a);
        }
    }
    void loadVoices() {
        voicesLoaded = true;
        if (!app || !app->activity || !app->activity->assetManager) return;
        for (int v = 0; v < AV_COUNT; ++v)
            for (int k = 0; k < 4; ++k) {
                const std::string path = std::string("sounds/") + animalVoiceName(v) + (k < 3 ? "_call" + std::to_string(k + 1) : std::string("_death")) + ".raw";
                AAsset* a = AAssetManager_open(app->activity->assetManager, path.c_str(), AASSET_MODE_BUFFER);
                if (!a) continue;
                const off_t len = AAsset_getLength(a);
                std::vector<int16_t>& out = sfx.bank.animal[v][k];
                out.resize(size_t(len) / 2);
                if (AAsset_read(a, out.data(), size_t(len / 2) * 2) != int(len / 2) * 2) out.clear();
                AAsset_close(a);
            }
    }
    static int mobVoice(int type) {
        switch (type) {
            case MOB_EAGLE: return AV_EAGLE;
            case MOB_FOX: case MOB_RFOX: case MOB_LYNX: return AV_FOX;  // der Luchs bekommt später eigene Stimmen
            case MOB_BOAR: return AV_BOAR;
            case MOB_CRYPT: case MOB_MUMMY: case MOB_YETI: return AV_CRYPT;  // ab 1.72 die Mumie mit der Stimme des Gruftschreiters, ab 1.73 der Yeti tiefer
            case MOB_TROLL: return AV_BOAR;  // ab 1.73: tiefes Grunzen
            case MOB_ORCA: return AV_ORCA;  // ab 1.94 eigene Rufe (leise und selten, siehe updateOrca)
            case MOB_WALKER: case MOB_WARDEN: return AV_BOAR;  // ab 1.81: noch tiefer (ab 1.85 auch der Basaltkönig)
            default: return -1;
        }
    }
    double lastCallT = -10.0;
    static constexpr float MOB_SOUND_R = 14.f;
    // ab 1.94 Orca: leise Rufe, nur ganz in der Nähe und nur, wenn man selbst im Wasser ist (schwimmend oder getaucht)
    static constexpr float ORCA_SOUND_R = 10.f, ORCA_CALL_VOL = 0.32f, ORCA_DEATH_VOL = 0.5f;
    bool playerInWater() const {
        const int x = (int)std::floor(pos.x), z = (int)std::floor(pos.z);
        return world.get(x, (int)std::floor(pos.y + 0.4f), z) == WATER || world.get(x, (int)std::floor(pos.y + EYE_H), z) == WATER;
    }  // ab 1.64 (vorher 28): nur in der Nähe hörbar
    void mobSound(const Mob& m, int kind) {  // kind 0 Ruf, 1 Tod; leiser mit der Entfernung; Höhenunterschied zählt doppelt (Gruftschreiter tief unten)
        if (mobClimbs(m.type)) {  // ab 1.75 Spinnen: erzeugte Geräusche, die Königin tiefer
            const float dy2 = (m.y - pos.y) * 2.f;
            const float d2 = std::sqrt((m.x - pos.x) * (m.x - pos.x) + dy2 * dy2 + (m.z - pos.z) * (m.z - pos.z));
            const float vol2 = std::max(0.f, 1.f - d2 / MOB_SOUND_R) * (kind ? 0.8f : 0.55f) * sfx.cat[SoundSystem::SC_ANIMALS];
            if (vol2 > 0.02f) sfx.mixer.play(sfx.bank.spider[kind ? 3 : int(frand() * 2.99f)], vol2, (m.type == MOB_QUEEN ? 0.62f : 1.05f) * (0.95f + 0.1f * frand()));
            return;
        }
        const int v = mobVoice(m.type);
        if (v < 0) return;
        if (!voicesLoaded) loadVoices();
        const bool orca = m.type == MOB_ORCA;  // ab 1.94: deutlich leiser, nur nah und unter Wasser zu hören
        if (orca && (!playerInWater() || dead)) return;
        const float dy = (m.y - pos.y) * (orca ? 1.f : 2.f);
        const float d = std::sqrt((m.x - pos.x) * (m.x - pos.x) + dy * dy + (m.z - pos.z) * (m.z - pos.z));
        const float vol = std::max(0.f, 1.f - d / (orca ? ORCA_SOUND_R : MOB_SOUND_R)) * (orca ? (kind ? ORCA_DEATH_VOL : ORCA_CALL_VOL) : (kind ? 0.9f : 0.7f));
        if (vol <= 0.02f) return;
        if (kind == 0) { if (clockT - lastCallT < 1.2) return; lastCallT = clockT; }  // nie mehrere Rufe übereinander
        sfx.playAnimal(AnimalVoice(v), kind, vol, m.type == MOB_WARDEN ? 0.32f : m.type == MOB_WALKER ? 0.45f : (m.type == MOB_TROLL ? 0.62f : (m.type == MOB_YETI ? 0.74f : 1.f)));
    }
    void spawnBreakParticles(int bx, int by, int bz, uint8_t block, int count = 16) {
        if (lowPerf) count = std::max(1, count / 3);  // ab 1.67 Leistungsmodus: weniger Partikel
        const float invN = 1.f / ATLAS_N;  // (nicht mit dem Inventar 'inv' verwechseln)
        float lt, tl, bl;
        approxLight(bx + 0.5f, by - 0.3f, bz + 0.5f, lt, tl, bl);
        tl = std::max(tl, bl);
        for (int i = 0; i < count; ++i) {
            Particle q;
            q.p = {bx + 0.15f + 0.7f * frand(), by + 0.15f + 0.7f * frand(), bz + 0.15f + 0.7f * frand()};
            q.v = {(frand() - 0.5f) * 3.2f, 1.2f + frand() * 2.8f, (frand() - 0.5f) * 3.2f};
            q.life = 0.45f + 0.35f * frand();
            q.size = 0.05f + 0.05f * frand();  // halbe Kantenlänge
            int tile = tileFor(block, int(frand() * 5.99f));
            int rx = int(frand() * 3.99f), ry = int(frand() * 3.99f);  // zufälliger 4x4-Pixel-Ausschnitt
            q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
            q.lt = lt; q.tl = tl;
            particles.push_back(q);
        }
        if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
    }

    void updateParticles(float dt) {
        for (size_t i = 0; i < particles.size();) {
            Particle& q = particles[i];
            q.life -= dt;
            if (q.life <= 0.f) { particles[i] = particles.back(); particles.pop_back(); continue; }
            q.v.y -= q.grav * dt;
            q.p = q.p + q.v * dt;
            ++i;
        }
    }

    // ----- Laubzerfall, Setzlinge, Gegenstände am Boden -----
    static uint64_t posKey(int x, int y, int z) { return (uint64_t(x + 1048576) << 36) | (uint64_t(z + 1048576) << 8) | uint64_t(y); }

    // Laub im Quader, das keinen Anschluss an einen Stamm mehr hat, verschwindet nach und nach (nach 2,4 bis 30 Sekunden)
    void scheduleOrphansIn(int x0, int y0, int z0, int x1, int y1, int z1) {
        std::vector<std::array<int, 3>> orphans;
        growth::findOrphanLeaves(world, x0, y0, z0, x1, y1, z1, orphans);
        for (const auto& o : orphans)
            if (leafQueued.insert(posKey(o[0], o[1], o[2])).second)
                leafQ.push({clockT + 1.2 * (2.0 + 23.0 * frand()), o[0], o[1], o[2]});  // ab 1.38 20 % langsamer
    }

    void processLeafDecay() {
        int budget = 24;
        while (!leafQ.empty() && leafQ.top().due <= clockT && budget-- > 0) {
            const LeafTask t = leafQ.top();
            leafQ.pop();
            leafQueued.erase(posKey(t.x, t.y, t.z));
            if (!growth::chunkLoaded(world, t.x, t.z) || !isLeaves(world.get(t.x, t.y, t.z))) continue;
            if (growth::leafHasLog(world, t.x, t.y, t.z)) continue;  // inzwischen wieder angebunden
            const uint8_t lb = world.get(t.x, t.y, t.z);
            world.set(t.x, t.y, t.z, AIR);
            needsSave = true;
            const float dx = t.x + 0.5f - pos.x, dz = t.z + 0.5f - pos.z;
            if (dx * dx + dz * dz < 24.f * 24.f) spawnBreakParticles(t.x, t.y, t.z, lb, 3);  // ab 1.38 lautlos
            if (frand() < 0.05f) spawnDrop(saplingFor(lb), t.x + 0.5f, t.y + 0.5f, t.z + 0.5f);  // 5 % Setzling (bis 1.37: 25 %)
        }
    }

    void spawnDropStack(const Stack& st, float x, float y, float z) {
        if (st.empty()) return;
        if (mpLootTo >= 0) { mpLootBuf.push_back(st); return; }  // ab 2.03 Beute für einen Mitspieler
        spawnDrop(st.type, x, y, z);
        drops.back().count = st.count;
        drops.back().dmg = st.dmg;
    }
    void spawnDrop(uint8_t type, float x, float y, float z) {
        if (mpLootTo >= 0) { mpLootBuf.push_back(Stack{type, 1, 0}); return; }  // ab 2.03 Beute für einen Mitspieler
        ItemDrop d;
        d.p = {x, y, z};
        d.v = {(frand() - 0.5f) * 2.2f, 2.0f + frand() * 1.5f, (frand() - 0.5f) * 2.2f};
        d.type = type;
        d.age = 0.f;
        d.phase = frand() * 6.2831853f;
        drops.push_back(d);
        if (drops.size() > 256) drops.erase(drops.begin());  // Obergrenze: die ältesten verschwinden zuerst
    }

    static constexpr float MAGNET_R = 4.5f;  // ab 1.67
    bool canTake(uint8_t type, uint16_t dmg) const {  // passt der Gegenstand noch ins Inventar (Hauptplätze oder Rucksack)?
        const bool single = maxDurability(type) > 0 || stackMax(type, dmg) == 1;
        auto ok = [&](const Stack& s) { return s.empty() || (!single && s.type == type && s.dmg == dmg && s.count < stackMax(type, dmg)); };
        for (const Stack& s : inv.slots) if (ok(s)) return true;
        if (inv.hasBag()) for (const Stack& s : inv.bag) if (ok(s)) return true;
        return false;
    }
    // ab 2.03 in festen Teilschritten (höchstens 1/60 s): fallende Gegenstände rutschen bei einem Ruckler nicht mehr durch den Boden
    static constexpr float DROP_SUBSTEP = 1.f / 60.f;
    void updateDrops(float dt) {
        if (dt <= 0.f) return;
        const int n = std::max(1, int(std::ceil(dt / DROP_SUBSTEP - 1e-4f)));
        for (int i = 0; i < n; ++i) updateDropsStep(dt / float(n));
    }
    void updateDropsStep(float dt) {
        const float hr = 0.15f;
        for (size_t i = 0; i < drops.size();) {
            ItemDrop& d = drops[i];
            d.age += dt;
            bool remove = d.age > 300.f || d.p.y < -10.f ||
                          isLava(world.get((int)std::floor(d.p.x), (int)std::floor(d.p.y), (int)std::floor(d.p.z)));  // Lava verbrennt Gegenstände
            d.v.y = std::max(-30.f, d.v.y - 20.f * dt);
            const float nx = d.p.x + d.v.x * dt;
            if (solid((int)std::floor(nx), (int)std::floor(d.p.y), (int)std::floor(d.p.z))) d.v.x = 0.f; else d.p.x = nx;
            const float nz = d.p.z + d.v.z * dt;
            if (solid((int)std::floor(d.p.x), (int)std::floor(d.p.y), (int)std::floor(nz))) d.v.z = 0.f; else d.p.z = nz;
            const float ny = d.p.y + d.v.y * dt;
            if (d.v.y < 0.f && solid((int)std::floor(d.p.x), (int)std::floor(ny - hr), (int)std::floor(d.p.z))) {
                // liegt auf dem Boden: ab 2.03 auf dem obersten festen Block zwischen Start und Ziel (vorher eine Zelle über dem Ziel)
                int ly = (int)std::floor(ny - hr);
                while (float(ly + 1) + hr < d.p.y && solid((int)std::floor(d.p.x), ly + 1, (int)std::floor(d.p.z))) ++ly;
                d.p.y = std::min(d.p.y, float(ly) + 1.f + hr);
                d.v.y = 0.f;
                const float f = std::max(0.f, 1.f - 10.f * dt);
                d.v.x *= f;
                d.v.z *= f;
            } else {
                d.p.y = ny;
            }
            if (!remove && !dead && d.age > 0.6f) {  // ab 1.67 Magnet: Gegenstände in der Nähe fliegen zum Spieler (wenn Platz ist)
                const float mx = pos.x - d.p.x, my = pos.y + 0.9f - d.p.y, mz = pos.z - d.p.z, md = std::sqrt(mx * mx + my * my + mz * mz);
                if (md < MAGNET_R && md > 0.3f && canTake(d.type, d.dmg)) {
                    const float sp = 3.f + 9.f * (1.f - md / MAGNET_R), step = std::min(md, sp * dt);
                    const float tx = d.p.x + mx / md * step, ty = d.p.y + my / md * step, tz = d.p.z + mz / md * step;
                    if (!solid((int)std::floor(tx), (int)std::floor(ty), (int)std::floor(tz))) { d.p = {tx, ty, tz}; d.v = {0.f, 0.f, 0.f}; }
                }
            }
            if (!remove && d.age > 0.6f) {  // in Reichweite: einsammeln
                const float dx = pos.x - d.p.x, dy = pos.y + 0.9f - d.p.y, dz = pos.z - d.p.z;
                if (!dead && dx * dx + dy * dy + dz * dz < 1.6f * 1.6f) {
                    bool took;
                    if (maxDurability(d.type) > 0) {
                        took = inv.addStack(Stack{d.type, 1, d.dmg});  // Werkzeug/Rüstung samt Abnutzung
                        if (took) remove = true;
                    } else {
                        const int rest = inv.add(d.type, d.count, d.dmg);  // was nicht passt, bleibt liegen (dmg ab 1.67: Treppenmaterial)
                        took = rest < d.count;
                        if (rest == 0) remove = true; else d.count = uint8_t(rest);
                    }
                    if (took) { sfx.playFx(FX_POP, 0.6f); needsSave = true; }
                }
            }
            if (remove) { drops[i] = drops.back(); drops.pop_back(); } else ++i;
        }
    }

    // Gras wächst langsam auf Erde nach (zufällige Wachstumsschritte): Alle 0,25 s werden in jedem Chunk um den Spieler
    // (5 Chunks Umkreis) 6 zufällige Spalten angesehen. Ist dort der oberste feste Block Erde, die Licht von oben bekommt
    // (nur Luft, Laub, Glas, Fackeln usw. darüber), und liegt Gras in der Nähe (1 Block seitlich, 1 tiefer bis 3 höher),
    // wird sie mit 20 % Wahrscheinlichkeit zu Gras. Jede Spalte kommt so etwa alle 10 s dran: ein Erdfleck neben Gras
    // ist im Schnitt nach etwa einer Minute grün, eine größere Fläche wächst von den Rändern her langsam zu.
    // Umgekehrt wird Gras unter einem darauf gesetzten festen Block wieder zu Erde.
    // ab 1.66: Leerlauf für ruhende Chunks. Gras wächst nur dort weiter, wo sich in den letzten 5 Minuten etwas geändert hat
    // (abgebaut, gesetzt, gewachsen, Gras selbst ...); unberührte Chunks aus der Weltgenerierung bleiben ganz in Ruhe.
    // Lava, Laubzerfall und Setzlinge laufen ohnehin nur über ihre Warteschlangen bzw. Listen.
    struct ChunkAct { uint32_t uid = 0, seq = 0; double t = -1e9; };
    std::unordered_map<int64_t, ChunkAct> chunkAct;
    int awakeChecks = 0, awakeSkips = 0;  // (für Tests)
    bool chunkAwake(const Chunk& c) {
        ChunkAct& a = chunkAct[ckey(c.cx, c.cz)];
        const double t = clockT;
        if (a.uid != c.uid) { a.uid = c.uid; a.seq = c.modSeq; a.t = c.edited ? t : -1e9; }  // neu geladen: bearbeitete Chunks sind erst einmal wach
        else if (a.seq != c.modSeq) { a.seq = c.modSeq; a.t = t; }
        ++awakeChecks;
        const bool awake = t - a.t < 300.0;
        if (!awake) ++awakeSkips;
        return awake;
    }
    void updateGrass(float dt) {
        grassT += dt;
        if (grassT < 0.25f) return;
        grassT = 0.f;
        int pcx, pcz;
        playerChunk(pcx, pcz);
        const int R = 5;
        if (chunkAct.size() > 1500)  // ab 1.66: Einträge entladener Chunks vergessen
            for (auto it = chunkAct.begin(); it != chunkAct.end();) {
                const int cx = int(it->first >> 32), cz = int(int32_t(uint32_t(it->first & 0xFFFFFFFFu)));
                it = world.find(cx, cz) ? std::next(it) : chunkAct.erase(it);
            }
        auto lets = [](uint8_t b) {  // lässt Licht durch
            return b == AIR || isLeaves(b) || b == GLASS || b == DGLASS_B || isTorch(b) || isCrossPlant(b) || isLadder(b) || b == WATER || isConnBlock(b);
        };
        for (int dcx = -R; dcx <= R; ++dcx)
            for (int dcz = -R; dcz <= R; ++dcz) {
                const Chunk* c = world.find(pcx + dcx, pcz + dcz);
                if (!c || !chunkAwake(*c)) continue;  // ab 1.66: ruhende Chunks überspringen
                for (int k = 0; k < 6; ++k) {
                    const int lx = int(frand() * CX) & (CX - 1), lz = int(frand() * CZ) & (CZ - 1);
                    int y = CY - 1;
                    while (y > 0 && lets(c->get(lx, y, lz))) --y;
                    const uint8_t b = c->get(lx, y, lz);
                    const int wx = c->cx * CX + lx, wz = c->cz * CZ + lz;
                    if (b == WATER) continue;
                    if (!isGrassB(b) && b != SNOW && y > 0 && !isShaped(b) &&
                        isGrassB(c->get(lx, y - 1, lz))) {  // zugedecktes Gras wird Erde (Schneedecke nicht)
                        world.set(wx, y - 1, wz, DIRT);
                        needsSave = true;
                        continue;
                    }
                    if (isGrassB(b) && c->get(lx, y + 1, lz) == WATER) {  // ab 1.59: unter Wasser wird Gras zu Erde
                        world.set(wx, y, wz, DIRT);
                        needsSave = true;
                        continue;
                    }
                    if (b != DIRT || c->get(lx, y + 1, lz) == WATER) continue;
                    if (c->get(lx, y + 1, lz) == VEG_B || c->get(lx, y + 1, lz) == COTTON_LOWER) continue;  // ab 1.79: Beete (Gemüse, Baumwolle) bleiben Erde
                    if (c->getMeta(lx, y, lz) & DIRT_WET) {  // ab 1.80 nackte nasse Erde trocknet nach einer Weile (bei Regen nicht)
                        if (this->wx.level[weather::RAIN] < 0.5f && frand() < 0.25f) { world.set(wx, y, wz, DIRT); needsSave = true; }
                        continue;
                    }
                    uint8_t near = AIR;  // ab 1.52: Erde wird zu der Grassorte, die daneben wächst
                    for (int dy = -1; dy <= 3 && near == AIR; ++dy)
                        for (int dx = -1; dx <= 1 && near == AIR; ++dx)
                            for (int dz = -1; dz <= 1 && near == AIR; ++dz)
                                if (dx || dz) { const uint8_t g = world.get(wx + dx, y + dy, wz + dz); if (isGrassB(g)) near = g; }
                    if (near != AIR && frand() < 0.20f) {
                        world.set(wx, y, wz, near);
                        needsSave = true;
                    }
                }
            }
    }

    void plantSapling(int x, int y, int z) { saplings.push_back({x, y, z, 300.f * (0.85f + 0.30f * frand())}); }  // etwa 5 Minuten
    void removeSaplingAt(int x, int y, int z) {
        saplings.erase(std::remove_if(saplings.begin(), saplings.end(), [&](const Sapling& sp) { return sp.x == x && sp.y == y && sp.z == z; }), saplings.end());
    }

    struct WorldBuf {  // Anbindung der Weltkoordinaten an die Baumform aus WorldGen.h
        World& w;
        uint8_t get(int x, int y, int z) const { return w.get(x, y, z); }
        void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b); }
    };

    // Grassorte an einer Stelle (ab 1.52): eigene Grasblöcke direkt, natürliches Gras nach Biom (Rubin- und Azurwald färben es)
    uint8_t grassKind(uint8_t b, int x, int z, uint8_t meta = 0) const {
        if (b != GRASS) return b;
        if (meta & GRASS_GREEN) return GRASS;  // ab 1.85 gesetztes grünes Gras
        const Chunk* ch = world.find(int(std::floor(float(x) / CX)), int(std::floor(float(z) / CZ)));
        if (!ch) return GRASS;
        const uint8_t bio = ch->biome[(z - ch->cz * CZ) * CX + (x - ch->cx * CX)];
        return bio == wgen::RUBY_FOREST ? RUBY_GRASS : bio == wgen::AZURE_FOREST ? AZURE_GRASS : bio == wgen::RUST_WOOD ? RUST_GRASS : uint8_t(GRASS);  // ab 1.90 Rosthain
    }
    Stack grassSeedFor(uint8_t b, int x, int z, uint8_t meta = 0) const {
        const uint8_t k = grassKind(b, x, z, meta);
        if (k == RUST_GRASS) return Stack{XITEM, 1, XI_RUST_GRASS_SEED};  // ab 1.90 Rostgrassamen
        return Stack{k == RUBY_GRASS ? RUBY_GRASS_SEED : k == AZURE_GRASS ? AZURE_GRASS_SEED : k == YELLOW_GRASS ? YELLOW_GRASS_SEED : GRASS_SEED, 1, 0};
    }
    static uint8_t saplingFor(uint8_t leaves) {
        switch (leaves) {
            case AZURE_LEAVES: return AZURE_SAPLING;    // ab 1.52
            case GOLD_LEAVES: return GOLD_SAPLING;      // ab 1.60
            case RUST_LEAVES: return RUST_SAPLING;      // ab 1.89
            case RUBY_LEAVES: return RUBY_SAPLING;
            case PALM_LEAVES: return PALM_SAPLING;      // ab 1.49
            case SPRUCE_LEAVES: return SPRUCE_SAPLING;  // ab 1.49
            default: return SAPLING;
        }
    }
    static uint8_t leavesFor(uint8_t sapling) {
        switch (sapling) {
            case RUBY_SAPLING: return RUBY_LEAVES;
            case PALM_SAPLING: return PALM_LEAVES;
            case SPRUCE_SAPLING: return SPRUCE_LEAVES;
            case AZURE_SAPLING: return AZURE_LEAVES;
            case GOLD_SAPLING: return GOLD_LEAVES;
            case RUST_SAPLING: return RUST_LEAVES;  // ab 1.89
            default: return LEAVES;
        }
    }
    // Boden, auf dem ein Setzling wächst: Gras und Erde, die Palme auch auf Sand, das Nadelholz auch auf Schnee
    static bool saplingSoil(uint8_t sapling, uint8_t below) {
        if (isGrassB(below) || below == DIRT) return true;
        if (sapling == PALM_SAPLING) return below == SAND;
        if (sapling == SPRUCE_SAPLING) return below == SNOW;
        return false;
    }
    bool growSapling(Sapling& sp) {  // true = erledigt (Baum gewachsen oder Setzling gelöst)
        const uint8_t below = world.get(sp.x, sp.y - 1, sp.z);
        const uint8_t kind = world.get(sp.x, sp.y, sp.z);  // Setzling, Rubin-Setzling oder Baumwollspross
        if (kind == VEG_B) {  // ab 1.78 Gemüse: Spross -> junge Pflanze -> reif (je die Hälfte der Wachstumszeit)
            const uint8_t m = world.getMeta(sp.x, sp.y, sp.z);
            if (!isGrassB(below) && below != DIRT) {
                world.set(sp.x, sp.y, sp.z, AIR);
                spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + vegCropOf(m))}, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f);
                return true;
            }
            const int st = std::min(2, vegStageOf(m) + 1);
            world.set(sp.x, sp.y, sp.z, VEG_B, vegMeta(vegCropOf(m), st));
            if (soilWet(sp.x, sp.y - 1, sp.z)) world.set(sp.x, sp.y - 1, sp.z, DIRT);  // ab 1.80: das Wasser ist verbraucht
            needsSave = true;
            if (st >= 2) return true;  // reif: bleibt stehen, bis geerntet wird
            sp.remaining = vegStageTime();
            return false;
        }
        if (kind == COTTON_SPROUT) {  // Baumwolle: wird zur zwei Blöcke hohen Pflanze, wenn darüber Platz ist
            if (!isGrassB(below) && below != DIRT) { world.set(sp.x, sp.y, sp.z, AIR); spawnDrop(COTTON_SEED, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f); return true; }
            if (world.get(sp.x, sp.y + 1, sp.z) != AIR) { sp.remaining = 30.f + 30.f * frand(); return false; }  // später noch einmal
            world.set(sp.x, sp.y, sp.z, COTTON_LOWER);
            world.set(sp.x, sp.y + 1, sp.z, COTTON_UPPER);
            needsSave = true;
            return true;
        }
        world.set(sp.x, sp.y, sp.z, AIR);
        needsSave = true;
        if (!saplingSoil(kind, below)) {  // Boden ist weg: der Setzling löst sich
            spawnDrop(kind, sp.x + 0.5f, sp.y + 0.3f, sp.z + 0.5f);
            return true;
        }
        WorldBuf wb{world};
        wgen::RubyTreeBuf<WorldBuf> rb{wb};
        wgen::JRandom r(int64_t(rng) ^ int64_t(posKey(sp.x, sp.y, sp.z)));
        wgen::SpruceTreeBuf<WorldBuf> sb{wb};
        bool grown;
        wgen::AzureTreeBuf<WorldBuf> ab{wb};
        if (kind == RUBY_SAPLING) grown = wgen::treeCrownT(rb, r, sp.x, sp.y, sp.z);  // ab 1.52 mit den 13 Kronenformen
        else if (kind == AZURE_SAPLING) grown = wgen::treeCrownT(ab, r, sp.x, sp.y, sp.z);
        else if (kind == GOLD_SAPLING) { wgen::GoldTreeBuf<WorldBuf> gb{wb}; grown = wgen::treeCrownT(gb, r, sp.x, sp.y, sp.z); }  // ab 1.60
        else if (kind == RUST_SAPLING) { wgen::RustTreeBuf<WorldBuf> tb{wb}; grown = wgen::treeCrownT(tb, r, sp.x, sp.y, sp.z); }  // ab 1.89
        else if (kind == PALM_SAPLING) grown = wgen::palmTreeT(wb, sp.x, sp.y, sp.z, 4 + r.nextInt(3), true);  // ab 1.49
        else if (kind == SPRUCE_SAPLING) grown = wgen::treeSpruceT(sb, r, sp.x, sp.y, sp.z);                 // ab 1.49
        else grown = wgen::treeCrownT(wb, r, sp.x, sp.y, sp.z);
        if (grown) {
            const float dx = sp.x + 0.5f - pos.x, dz = sp.z + 0.5f - pos.z;
            if (dx * dx + dz * dz < 24.f * 24.f) { spawnBreakParticles(sp.x, sp.y + 1, sp.z, leavesFor(kind), 8); sfx.play(SM_LEAVES, SK_PLACE, 0.6f); }
            return true;
        }
        world.set(sp.x, sp.y, sp.z, kind);  // kein Platz für den Baum: später noch einmal versuchen
        sp.remaining = 30.f + 30.f * frand();
        return false;
    }

    // ab 1.78 Gemüse wächst in 20 bis 30 Stunden Spielzeit (eine Stunde = CYCLE / 24, eine Minute echte Zeit), in zwei Schritten
    float vegStageTime() { return daynight::CYCLE / 24.f * (20.f + 10.f * frand()) * 0.5f; }
    void updateSaplings(float dt) {
        for (size_t i = 0; i < saplings.size();) {
            Sapling& sp = saplings[i];
            if (!growth::chunkLoaded(world, sp.x, sp.z)) { ++i; continue; }  // wächst nur, solange die Gegend geladen ist
            const uint8_t sb = world.get(sp.x, sp.y, sp.z);
            if (!isSaplingB(sb) && !(sb == VEG_B && vegStageOf(world.getMeta(sp.x, sp.y, sp.z)) < 2)) { saplings[i] = saplings.back(); saplings.pop_back(); continue; }
            sp.remaining -= sb == VEG_B && soilWet(sp.x, sp.y - 1, sp.z) ? dt * WET_GROWTH : dt;  // ab 1.80 gegossen: 30 % schneller
            if (sp.remaining > 0.f) { ++i; continue; }
            if (growSapling(sp)) { saplings[i] = saplings.back(); saplings.pop_back(); } else ++i;
        }
    }

    // Der Block wird erst nach seiner Abbauzeit zerstört (siehe update): Splitter, Einsammeln, Werkzeug nutzt sich ab
    double lastEditT = -10.0;  // ab 1.55: letzte Änderung durch den Spieler (nur dann wird ein Chunk sofort im Haupt-Thread neu gebaut)
    // ab 1.80: solange ein Spieler-Eingriff läuft, schreibt die Welt die geänderten Spalten mit (siehe stream)
    struct EditRecord { World& w; explicit EditRecord(World& ww) : w(ww) { w.recordEdits = true; } ~EditRecord() { w.recordEdits = false; } };
    void breakBlock(int x, int y, int z) {
        EditRecord rec{world};
        lastEditT = now();
        uint8_t b = world.get(x, y, z);
        if (b == AIR || isLiquid(b) || unbreakable(b)) return;
        ++stats.mined;
        Stack& held = inv.slots[selected];
        const int bmeta = world.getMeta(x, y, z);
        BreakResult br = breakResult(b, held, bmeta);
        // Truhen und Öfen: Der Inhalt fällt als Gegenstände heraus
        const std::array<int, 3> key{x, y, z};
        std::vector<Stack> contents;
        if (b == FURNACE || b == FURNACE_LIT) {
            auto it = furnaces.find(key);
            if (it != furnaces.end()) contents = {it->second.in, it->second.fuel, it->second.out};
        } else if (b == POLY_B) {  // ab 1.73
            auto it = polymers.find(key);
            if (it != polymers.end()) contents = {it->second.in, it->second.fuel, it->second.out};
            polymers.erase(key);
        } else if (b == CRUSHER_B) {  // ab 1.76
            auto it = crushers.find(key);
            if (it != crushers.end()) contents = {it->second.in, it->second.fuel, it->second.out};
            crushers.erase(key);
        } else if (isRecycler(b)) {
            auto it = recyclers.find(key);
            if (it != recyclers.end()) {
                const Recycler& r = it->second;
                contents.assign(r.in, r.in + Recycler::IN);
                contents.insert(contents.end(), r.out, r.out + Recycler::OUT);
                contents.push_back(r.fuel);
            }
            recyclers.erase(key);
        } else if (isChest(b)) {
            ensureRoomLoot(x, y, z);  // ab 1.70
            auto it = chests.find(key);
            if (it != chests.end()) contents.assign(it->second.slots, it->second.slots + CHEST_SLOTS);
        } else if (b == GRAVE) {
            auto it = graves.find(key);
            if (it != graves.end()) contents.assign(it->second.slots, it->second.slots + GRAVE_SLOTS);
            graves.erase(key);
        }
        removeBlockWithDrops(x, y, z, b, br.harvest, true);
        if (mpRole == MP_CLIENT) contents.clear();  // ab 2.03: den Inhalt schickt der Gastgeber (er hat den aktuellen Stand)
        for (auto& st : contents) spawnDropStack(st, x + 0.5f, y + 0.5f, z + 0.5f);
        furnaces.erase(key);
        chests.erase(key);
        bool toolBroke = false;
        auto wearTool = [&]() {
            ToolInfo ti;
            if (!held.empty() && toolInfo(held.type, ti) && ++held.dmg >= ti.maxDur) { held = Stack(); toolBroke = true; }
        };
        wearTool();
        // Baum fällen: Ein abgebauter Stamm nimmt alle Stammblöcke direkt darüber mit (bis zur ersten Lücke).
        // Jeder Block lässt einen Stamm fallen und nutzt ein Werkzeug in der Hand ab.
        // ab 1.73 nur gewachsene Bäume (Welt, Setzling): vom Spieler gesetzte Stämme (Bauwerke) bleiben stehen
        if (isLog(b) && !(bmeta & LOG_PLACED_BIT)) {
            int n = 0;
            for (int yy = y + 1; yy < CY && n < 32 && isLog(world.get(x, yy, z)) && !(world.getMeta(x, yy, z) & LOG_PLACED_BIT) && !toolBroke; ++yy, ++n) {
                removeBlockWithDrops(x, yy, z, world.get(x, yy, z), true, false);
                wearTool();
            }
            if (n > 0) sfx.playRec(REC_BREAK, 0.8f);
        }
        if (b == MUSH_STEM_B || b == MUSH_CAP_B) fellMushroom(x, y, z);  // ab 1.75 Großpilz: fällt ganz wie ein Baum
    }
    // ab 1.75: ein Großpilz fällt als Ganzes, wenn man Stiel oder Hut abbaut: alle zusammenhängenden Stiel- und Hutblöcke in der
    // Nähe (höchstens 160) verschwinden mit Splittern, es fallen 2-4 kleine Leuchtpilze heraus
    void fellMushroom(int x, int y, int z) {
        std::vector<std::array<int, 3>> st{{x, y, z}}, found;
        std::set<int64_t> seen;
        auto key = [](int a, int b2, int c2) { return (int64_t(a + (1 << 20)) << 40) ^ (int64_t(b2) << 24) ^ int64_t(c2 + (1 << 20)); };
        seen.insert(key(x, y, z));
        while (!st.empty() && found.size() < 160) {
            const auto p = st.back(); st.pop_back();
            static const int N[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
            for (const auto& d : N) {
                const int ax = p[0] + d[0], ay = p[1] + d[1], az = p[2] + d[2];
                if (std::abs(ax - x) > 5 || std::abs(az - z) > 5 || ay < y - 12 || ay > y + 12 || ay <= 0 || ay >= CY) continue;
                const uint8_t nb = world.get(ax, ay, az);
                if (nb != MUSH_STEM_B && nb != MUSH_CAP_B) continue;
                if (!seen.insert(key(ax, ay, az)).second) continue;
                found.push_back({ax, ay, az});
                st.push_back({ax, ay, az});
            }
        }
        for (const auto& p : found) { const uint8_t nb = world.get(p[0], p[1], p[2]); world.set(p[0], p[1], p[2], AIR); if ((p[0] + p[1] + p[2]) % 3 == 0) spawnBreakParticles(p[0], p[1], p[2], nb, 4); }
        const int n = 2 + int(frand() * 3.f) % 3;
        for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_MUSHROOM}, x + 0.5f + (frand() - 0.5f), y + 0.6f, z + 0.5f + (frand() - 0.5f));
        if (!found.empty()) { sfx.playRec(REC_BREAK, 0.7f); needsSave = true; }
    }

    // Berührt der Spieler Wasser? Füße, Körpermitte oder Kopf
    bool touchesWater() const {
        const int ix = (int)std::floor(pos.x), iz = (int)std::floor(pos.z);
        for (float dy : {0.1f, 0.5f, 1.2f})
            if (world.get(ix, (int)std::floor(pos.y + dy), iz) == WATER) return true;
        return false;
    }

    // Entfernt einen Block: Splitter, Klang, Gegenstände zum Einsammeln, und was daran hing (Fackel, Setzling, Busch, Leitern)
    void removeBlockWithDrops(int x, int y, int z, uint8_t b, bool harvest, bool loud) {
        const int brokenMeta = world.getMeta(x, y, z);  // ab 1.67 (zweites Treppenmaterial)
        world.set(x, y, z, AIR);
        needsSave = true;
        spawnBreakParticles(x, y, z, b, loud ? 16 : 8);
        if (loud) sfx.playRec(soundMatM(b, brokenMeta) == SM_STONE ? REC_BREAK_STONE : REC_BREAK, 0.75f);  // ab 1.47: Aufnahme für alle Blöcke (ab 1.76 Gestein weicher)
        const float cx = x + 0.5f, cy = y + 0.5f, cz = z + 0.5f;
        if (isSaplingB(b)) removeSaplingAt(x, y, z);
        if (b == VEG_B) {  // ab 1.78 Gemüse: reif 1 Gemüse und 1-2 Samen, sonst der Samen zurück
            removeSaplingAt(x, y, z);
            const int crop = vegCropOf(brokenMeta);
            if (vegStageOf(brokenMeta) >= 2) {
                if (soilWet(x, y - 1, z)) world.set(x, y - 1, z, DIRT);  // ab 1.82: nach der Ernte ist das Beet wieder trocken
                spawnDropStack(Stack{XITEM, 1, uint16_t(XI_VEG0 + crop)}, cx, cy, cz);
                const int ns = 1 + int(frand() * 2.f) % 2;
                for (int k = 0; k < ns; ++k) spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + crop)}, cx, cy, cz);
            } else {
                spawnDropStack(Stack{XITEM, 1, uint16_t(XI_SEED0 + crop)}, cx, cy, cz);
            }
        }
        if (isCotton(b)) {  // Baumwolle: beide Hälften verschwinden; 1-2 Garn und 0-1 Samen
            const int oy = b == COTTON_UPPER ? y - 1 : y + 1;
            if (isCotton(world.get(x, oy, z))) world.set(x, oy, z, AIR);
            const int ny = 1 + int(frand() * 2.f) % 2;
            for (int k = 0; k < ny; ++k) spawnDrop(YARN, cx, cy, cz);
            if (frand() < 0.5f) spawnDrop(COTTON_SEED, cx, cy, cz);
        }
        if (b == SNOW && harvest) spawnDrop(SNOWBALL, cx, cy, cz);  // ab 1.72 Schnee-Erde: Erde (Drop) und ein Schneeball
        if (isDoor(b)) {  // Tür: die andere Hälfte verschwindet mit, es fällt eine Tür heraus
            const int oy = doorUpper(b) ? y - 1 : y + 1;
            if (isDoor(world.get(x, oy, z))) world.set(x, oy, z, AIR);
            if (harvest) spawnDropStack(Stack{WOOD_DOOR, 1, uint16_t(doorWoodOf(brokenMeta))}, cx, cy, cz);  // ab 1.71 mit Holzart
        }
        if (b == RESPAWN_CORE)
            respawnCores.erase(std::remove(respawnCores.begin(), respawnCores.end(), std::array<int, 3>{x, y, z}), respawnCores.end());
        const uint8_t drop = dropFor(b, harvest);  // ohne passendes Werkzeug gibt mancher Block nichts
        const bool plasticShape = isShaped(b) && shapeMatM(b, brokenMeta) == PLASTIC_B;  // ab 1.73 Kunststofftreppe/-stufe
        const bool glassShape = isGlassShape(b);  // ab 1.93 Glastreppe/-stufe: fällt als sie selbst heraus (wie die Glasscheibe)
        if (drop != AIR && glassShape) spawnDropStack(Stack{XITEM, 1, glassShapeX(b == GLASS_STAIRS_B, (brokenMeta & shapeAltBit(b)) ? plasticColorOf(brokenMeta) : -1)}, cx, cy, cz);
        else if (drop != AIR && plasticShape) spawnDropStack(Stack{PLASTIC, 1, plasticDmg(isStairs(b) ? PF_STAIRS : PF_SLAB, plasticColorOf(brokenMeta))}, cx, cy, cz);
        else if (drop != AIR) spawnDrop(drop, cx, cy, cz);
        if (drop != AIR && !plasticShape && !glassShape && isShaped(b) && (brokenMeta & shapeAltBit(b)) && shapeAltMat(b) != AIR) drops.back().dmg = 1;  // ab 1.67 (ab 1.70 auch Stufen)
        if (drop == XITEM && b == CRUSHER_B) drops.back().dmg = XI_CRUSHER;  // ab 1.76
        if (drop == XITEM && xitemOfBlock(b)) drops.back().dmg = xitemOfBlock(b);  // ab 1.81 Basalt, Ziegel, Kristall (ab 1.82 Schwefelblock, -ziegel, -fackel)
        if (drop == FURNITURE) drops.back().dmg = furnDmgOfBlock(b, brokenMeta);  // ab 1.69: Möbel behält Art und Holz (ab 1.73 Kunststoff: Farbe)
        if (drop == PLASTIC && b == PLASTIC_B) drops.back().dmg = plasticDmg(PF_BLOCK, plasticColorOf(brokenMeta));  // ab 1.73
        if (drop == PLASTIC && b == PLAMP_B) drops.back().dmg = plasticDmg(PF_LAMP, plasticColorOf(brokenMeta));  // ab 1.74
        if (isFreePane(b) && drop != AIR) {  // jede Scheibe einzeln; ab 1.74 Kunststoffscheiben in ihrer Farbe
            const int pm = paneMat(brokenMeta);
            const bool bars = pm == PANE_MAT_BARS;  // ab 1.87 Metallgitter
            if (bars) { drops.back().type = XITEM; drops.back().dmg = XI_IRON_BARS; }
            else if (pm > 0) { drops.back().type = PLASTIC; drops.back().dmg = plasticDmg(PF_PANE, pm - 1); }
            for (int k = 1; k < paneCount(b, brokenMeta); ++k) {
                if (bars) spawnDropStack(Stack{XITEM, 1, XI_IRON_BARS}, cx, cy, cz);
                else if (pm > 0) spawnDropStack(Stack{PLASTIC, 1, plasticDmg(PF_PANE, pm - 1)}, cx, cy, cz);
                else spawnDrop(GLASS_PANE, cx, cy, cz);
            }
        }
        if (isWideFurn(b)) {  // Bank und Couch: die andere Hälfte verschwindet mit (es fällt nur ein Möbelstück heraus)
            static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
            const int rd = (furnFacing(brokenMeta) + 1) & 3, sg = furnRight(brokenMeta) ? -1 : 1;
            const int ox = x + DX[rd] * sg, oz = z + DZ[rd] * sg;
            if (world.get(ox, y, oz) == b && furnRight(world.getMeta(ox, y, oz)) != furnRight(brokenMeta)) {
                world.set(ox, y, oz, AIR);
                spawnBreakParticles(ox, y, oz, b, 8);
                const uint8_t ab = world.get(ox, y + 1, oz);
                if (ab == TORCH || ab == PHANTOM_TORCH) { world.set(ox, y + 1, oz, AIR); spawnDrop(ab, ox + 0.5f, y + 1.3f, oz + 0.5f); }
            }
        }
        if (b == VIOLET_GRASS_B) { if (harvest && frand() < 0.5f) spawnDropStack(Stack{XITEM, 1, XI_VIOLET_SEEDS}, cx, cy, cz); }  // ab 1.75: 50 % violette Grassamen
        else if (isGrassB(b) && frand() < 0.20f) spawnDropStack(grassSeedFor(b, x, z, uint8_t(brokenMeta))  /* ab 1.85; ab 1.90 als Stapel */, cx, cy, cz);  // ab 1.52: 20 % Grassamen derselben Sorte
        if (b == MUSHROOM_B) spawnDropStack(Stack{XITEM, 1, XI_MUSHROOM}, cx, y + 0.3f, cz);  // ab 1.75 Leuchtpilz
        if (b == WILD_GRASS && harvest && frand() < 0.5f) spawnDrop(WILD_GRASS_SEED, cx, y + 0.3f, cz);  // ab 1.62: 50 % Wildgrassamen
        if (isLeaves(b) && frand() < 0.05f) spawnDrop(saplingFor(b), cx, cy, cz);  // ab 1.49 auch Palmen-Setzlinge  // Palmblätter (ab 1.48): kein Setzling  // Laub: 5 % Setzling (bis 1.37: 25 %; Rubinlaub: Rubin-Setzling)
        if (isLog(b)) {  // Laub um den Stamm verliert evtl. den Anschluss und verschwindet langsam
            const int R = growth::LEAF_REACH;
            scheduleOrphansIn(x - R, y - R, z - R, x + R, y + R, z + R);
        }
        const uint8_t above = world.get(x, y + 1, z);
        if (above == COTTON_LOWER || above == VEG_B) {  // eine Baumwoll- oder (ab 1.78) Gemüsepflanze auf dem Block bricht mit ab
            removeBlockWithDrops(x, y + 1, z, above, true, false);
        } else if (isSaplingB(above)) {  // ein Setzling auf dem Block fällt ab
            world.set(x, y + 1, z, AIR);
            removeSaplingAt(x, y + 1, z);
            spawnDrop(dropFor(above, true), cx, y + 1.3f, cz);  // Baumwollspross: Samen zurück
        } else if (above == TORCH || ((above == PHANTOM_TORCH || above == SULFUR_TORCH_B) && world.getMeta(x, y + 1, z) == 0)) {  // eine Fackel auf dem Block fällt ab
            world.set(x, y + 1, z, AIR);
            if (above == SULFUR_TORCH_B) spawnDropStack(Stack{XITEM, 1, XI_SULFUR_TORCH}, cx, y + 1.3f, cz);  // ab 1.82
            else spawnDrop(above, cx, y + 1.3f, cz);
        } else if (above == SULFUR_CRYSTAL_B && crystalFace(world.getMeta(x, y + 1, z)) == 0) {  // ab 1.82 ein Kristall darauf bricht ab
            removeBlockWithDrops(x, y + 1, z, above, true, false);
        } else if (above == GLOWSTICK_B) {  // ab 1.67: ein liegender Leuchtstab fällt mit herunter
            world.set(x, y + 1, z, AIR);
            spawnDrop(GLOWSTICK, cx, y + 1.3f, cz);
        } else if (isDoor(above) && !doorUpper(above)) {  // eine Tür auf dem Block fällt ab
            const int dw = doorWoodOf(world.getMeta(x, y + 1, z));  // ab 1.71 Holzart
            world.set(x, y + 1, z, AIR);
            if (isDoor(world.get(x, y + 2, z))) world.set(x, y + 2, z, AIR);
            spawnDropStack(Stack{WOOD_DOOR, 1, uint16_t(dw)}, cx, y + 1.3f, cz);
        } else if (above == WILD_GRASS || above == MUSHROOM_B || above == EGG_SAC_B) {
            removeBlockWithDrops(x, y + 1, z, above, true, false);  // ab 1.62: Wildgras darauf bricht mit ab (ab 1.75 auch Pilz und Eiersack)
        }
        for (int yy = y - 1, n = 0; yy > 0 && n < 16 && world.get(x, yy, z) == VIOLET_VINE_B; --yy, ++n) world.set(x, yy, z, AIR);  // ab 1.75: Ranken darunter fallen mit
        for (int k = 0; k < 4; ++k) {  // Fackeln, die an diesem Block hingen, fallen ab
            static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            const int tx = x + D4[k][0], tz = z + D4[k][1];
            const uint8_t tb = world.get(tx, y, tz);
            const int wdir = torchWallDir(tb, world.getMeta(tx, y, tz));
            if (wdir < 0) continue;
            int wdx, wdz;
            wallDirOffset(wdir, wdx, wdz);
            if (tx + wdx != x || tz + wdz != z) continue;
            world.set(tx, y, tz, AIR);
            if (tb == SULFUR_TORCH_B) spawnDropStack(Stack{XITEM, 1, XI_SULFUR_TORCH}, tx + 0.5f, y + 0.5f, tz + 0.5f);  // ab 1.82
            else spawnDrop(tb == PHANTOM_TORCH ? uint8_t(PHANTOM_TORCH) : uint8_t(TORCH), tx + 0.5f, y + 0.5f, tz + 0.5f);
        }
        {   // ab 1.82: Schwefelkristalle, die an diesem Block hingen (an der Decke darunter oder an der Wand daneben), brechen ab
            if (world.get(x, y - 1, z) == SULFUR_CRYSTAL_B && crystalFace(world.getMeta(x, y - 1, z)) == 1) removeBlockWithDrops(x, y - 1, z, SULFUR_CRYSTAL_B, true, false);
            static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (int k = 0; k < 4; ++k) {
                const int tx = x + D4[k][0], tz = z + D4[k][1];
                if (world.get(tx, y, tz) != SULFUR_CRYSTAL_B) continue;
                const int f = crystalFace(world.getMeta(tx, y, tz));
                if (f < 2) continue;
                int wdx, wdz; wallDirOffset(f - 2, wdx, wdz);
                if (tx + wdx == x && tz + wdz == z) removeBlockWithDrops(tx, y, tz, SULFUR_CRYSTAL_B, true, false);
            }
        }
        for (int k = 0; k < 4; ++k) {  // Leitern, die an diesem Block hingen, fallen ab
            static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            const int lx = x + D4[k][0], lz = z + D4[k][1];
            const uint8_t lb = world.get(lx, y, lz);
            if (!isLadder(lb)) continue;
            int wdx, wdz;
            ladderWall(lb, wdx, wdz);
            if (lx + wdx != x || lz + wdz != z) continue;
            world.set(lx, y, lz, AIR);
            spawnDrop(LADDER, lx + 0.5f, y + 0.5f, lz + 0.5f);
        }
    }

    // Schaden nehmen: Rüstung fängt einen Teil ab (3,5 % je Rüstungspunkt) und nutzt sich dabei ab
    // ab 1.94 Todesursache für den Todesbildschirm: CAUSE_* oder CAUSE_MOB + Tierart
    enum : int { CAUSE_NONE = 0, CAUSE_FALL, CAUSE_LAVA, CAUSE_FIRE, CAUSE_SUD, CAUSE_DROWN, CAUSE_OIL, CAUSE_PVP /* ab 2.04 */, CAUSE_MOB = 100 };
    int deathCause = CAUSE_NONE;
    static int causeMob(int type) { return CAUSE_MOB + type; }
    // Text der Todesursache (deutsch, die Übersetzung kommt aus Lang.h); nullptr ohne bekannte Ursache
    static const char* deathCauseText(int c) {
        static const char* MOBT[MOB_COUNT] = {
            "VOM SKORPION TOEDLICH GESTOCHEN", "VOM PINGUIN GETOETET", "VOM WILDSCHWEIN UEBERRANNT", "VOM MAGMAKROKODIL GEFRESSEN",
            "VOM GRUFTSCHREITER ERSCHLAGEN", "VOM RUBINFUCHS GEBISSEN", "VON DER KRABBE GEZWICKT", "VOM AZURLUCHS ZERKRATZT",
            "VOM GEIST HEIMGESUCHT", "VOM GOLDADLER ERLEGT", "VON DER QUALLE GENESSELT", "VON DER MUMIE ERWUERGT",
            "VOM TROLL ERSCHLAGEN", "VOM YETI ZERMALMT", "VON DER SPINNE GEBISSEN", "VON DER SPINNENKOENIGIN ERLEGT",
            "VOM BASALTKOLOSS ZERSCHMETTERT", "VOM GLIMMAUGE ERLEGT", "VOM BASALTKOENIG BESIEGT", "VON DER SALZKRABBE GEZWICKT",
            "VOM FUCHS GEBISSEN", "VOM ORCA GEPACKT"};
        switch (c) {
            case CAUSE_FALL: return "ZU TIEF GEFALLEN";
            case CAUSE_LAVA: return "IN DER LAVA VERBRANNT";
            case CAUSE_FIRE: return "VERBRANNT";
            case CAUSE_SUD: return "IM SCHWEFELSUD VERGIFTET";
            case CAUSE_DROWN: return "ERTRUNKEN";
            case CAUSE_OIL: return "IM ERDOEL ERSTICKT";
            case CAUSE_PVP: return "VON EINEM MITSPIELER ERSCHLAGEN";
            default: break;
        }
        if (c >= CAUSE_MOB && c < CAUSE_MOB + MOB_COUNT) return MOBT[c - CAUSE_MOB];
        return nullptr;
    }
    // ab 1.95: nach einem Treffer durch ein Tier kurz unverwundbar gegen weitere Tiertreffer (Herzschlag-Anhänger: doppelt so lange)
    static constexpr float HIT_INVULN = 0.5f;
    double mobInvulnUntil = -100.0;
    // ab 1.95 Dornenreif: wer im Nahkampf trifft, bekommt 25 % des Schadens (nach der Rüstung) zurück
    void thornsBack(Mob& m, float hpBefore) {
        if (!wearsAcc(ACC_THORNS)) return;
        const float back = std::max(0.f, hpBefore - std::max(0.f, hp)) * ACC_THORNS_PART;
        if (back <= 0.f) return;
        const MobInfo& mi = mobInfo(m.type);
        stats.dmgDealt += std::min(back, std::max(0.f, m.hp));
        m.hp -= back; m.hurt = std::max(m.hurt, 0.2f);
        addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, back);
    }
    void hurt(float amount, bool ignoreArmor = false, int cause = CAUSE_NONE, bool projectile = false) {  // ignoreArmor: Ertrinken geht durch jede Rüstung; amount in alten Einheiten (ab 1.69 x10)
        if (dead || amount <= 0.f || godImmortal || mpAway) return;  // Welt-Einstellung "unsterblich"; ab 2.04 Gastgeber im Hintergrund: nicht angreifbar
        if (cause >= CAUSE_MOB && !projectile) {  // nur Nahkampf (Nebelkugeln einer Salve treffen weiter alle)
            if (mobInvulnUntil - clockT > 2.0) mobInvulnUntil = -100.0;  // Uhr zurückgesetzt (neue Welt): Sperre aufheben
            if (clockT < mobInvulnUntil) return;
            mobInvulnUntil = clockT + HIT_INVULN * (wearsAcc(ACC_HEART) ? 2.f : 1.f);
        }
        const int pts = ignoreArmor ? 0 : inv.armorPoints();
        const float d = amount * HP_SCALE * (1.f - armorReduction(pts));
        stats.dmgTaken += std::min(d, std::max(0.f, hp));
        hp -= d;
        if (pts > 0 && inv.wearArmor(amount)) sfx.play(SM_STONE, SK_BREAK, 0.9f);  // ein Rüstungsteil ist zerbrochen
        lastHurtT = clockT;
        hurtFlash = 1.f;
        landDip = std::max(landDip, 0.06f);
        sfx.play(SM_DIRT, SK_LAND, 1.f);
        needsSave = true;
        if (hp <= 0.05f * HP_SCALE) { deathCause = cause; die(); }  // ab 1.69 mit skaliert (gleich viele Treffer wie vorher)
    }

    // Tod: alles im Inventar (samt Rüstung) fällt an Ort und Stelle zu Boden; in Lava verbrennt es.
    // Mit der Welt-Einstellung "Inventar behalten" bleibt alles im Inventar und ist nach dem Wiederbeleben noch da.
    void die() {
        if (invOpen) closeInventory();
        hp = 0.f;
        dead = true;
        ++stats.deaths;
        riding = -1;  // ab 1.61: aus dem Ballon
        seated = false;
        burnT = 0.f;
        mbValid = false;
        releaseAll();
        if (keepInv) {  // die Hand wurde beim Schließen schon ins Inventar zurückgelegt
            inv.closeHeld();
            needsSave = true;
            return;
        }
        // Alles kommt in einen Grabstein am Todesort (erste freie oder flüssige Zelle ab den Füßen aufwärts).
        // Ohne Platz (oder bei mehr als 48 Stapeln für den Rest) fällt es wie früher zu Boden.
        std::vector<Stack> all;
        auto take = [&](Stack& st) { if (!st.empty()) { all.push_back(st); st = Stack(); } };
        for (auto& st : inv.slots) take(st);
        for (auto& st : inv.armor) take(st);
        take(inv.offhand);
        take(inv.backpack);
        for (auto& st : inv.bag) take(st);
        for (auto& a : inv.acc) take(a);  // ab 1.95 alle Accessoire-Plätze
        for (bool& f : inv.fav) f = false;  // ab 1.95 auch Favoriten landen im Grabstein (der Stern ist danach weg)
        heldFav = false;
        take(inv.held);
        const int gx = (int)std::floor(pos.x), gz = (int)std::floor(pos.z);
        int gy = -1;
        for (int y = std::max(1, (int)std::floor(pos.y)); y < std::min(CY, (int)std::floor(pos.y) + 10); ++y) {
            const uint8_t b = world.get(gx, y, gz);
            if (b == AIR || isLiquid(b)) { gy = y; break; }
        }
        size_t used = 0;
        lastDeath = {0, -1, 0};  // ab 1.67: Grabstein-Wegpunkt nur, wenn diesmal etwas zurückbleibt
        // mit Rucksack passen nicht immer alle Stapel in einen Grabstein: dann weitere direkt darüber
        for (int gyy = gy; gy >= 0 && used < all.size() && gyy < CY && gyy < gy + 3; ++gyy) {
            const uint8_t b = world.get(gx, gyy, gz);
            if (b != AIR && !isLiquid(b)) break;
            world.set(gx, gyy, gz, GRAVE);
            if (gyy == gy) lastDeath = {gx, gyy, gz};  // ab 1.62: für die Karte (nur der letzte Tod)
            Grave& g = graves[std::array<int, 3>{gx, gyy, gz}];
            g = Grave();
            for (int k = 0; used < all.size() && k < GRAVE_SLOTS; ++used, ++k) g.slots[k] = all[used];
            mpSendGrave({gx, gyy, gz});  // ab 2.03
        }
        for (size_t i = used; i < all.size(); ++i) spawnDropStack(all[i], pos.x, pos.y + 1.f, pos.z);
        needsSave = true;
    }

    // Wiederbeleben: an einem zufälligen Respawnkern (falls einer gesetzt ist), sonst am Startpunkt der Welt
    void respawn() {
        riding = -1;
        seated = false;
        bool switched = false;  // ab 1.85: Kern oder Startpunkt in der anderen Welt -> dorthin wechseln, mit Ladebildschirm
        struct AfterRespawn { Game& g; bool& sw; ~AfterRespawn() { if (sw && g.mode == Mode::PLAY) g.beginTravelLoading(g.inSulfurNow() ? 1 : 2); } } after{*this, switched};
        while (!respawnCores.empty()) {
            const size_t i = size_t(frand() * float(respawnCores.size())) % respawnCores.size();
            const std::array<int, 3> p = respawnCores[i];
            switched |= switchWorld(sulfur::inZoneX(p[0]));
            const int ccx = World::floorDiv(p[0], CX), ccz = World::floorDiv(p[2], CZ);
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz) world.chunk(ccx + dx, ccz + dz);
            if (world.get(p[0], p[1], p[2]) != RESPAWN_CORE) { respawnCores.erase(respawnCores.begin() + long(i)); continue; }  // gibt es nicht mehr
            pos = {p[0] + 0.5f, float(p[1] + 1), p[2] + 0.5f};  // oben auf dem Kern
            while (pos.y < CY && collides(pos.x, pos.y, pos.z)) pos.y += 1.f;
            finishRespawn();
            return;
        }
        switched |= switchWorld(false);  // der Startpunkt liegt in der Oberwelt
        if (!spawnKnown) {  // ältere Spielstände kennen ihren Startpunkt nicht: einmal suchen
            int sx = 8, sy = SEA_LEVEL + 2, sz = 8;
            world.findSpawn(sx, sy, sz);
            spawnX = sx + 0.5f; spawnY = float(sy); spawnZ = sz + 0.5f;
            spawnKnown = true;
        }
        pos = {spawnX, spawnY, spawnZ};
        const int pcx = World::floorDiv((int)std::floor(pos.x), CX), pcz = World::floorDiv((int)std::floor(pos.z), CZ);
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) world.chunk(pcx + dx, pcz + dz);
        while (pos.y < CY && collides(pos.x, pos.y, pos.z)) pos.y += 1.f;  // falls dort inzwischen gebaut wurde
        finishRespawn();
    }
    void finishRespawn() {
        hp = MAX_HP;
        air = AIR_MAX;
        drownT = 0.f;
        vy = 0.f;
        fallPeak = pos.y;
        burnT = lavaDmgT = regenT = 0.f;
        hurtFlash = 0.f;
        dead = false;
        onGround = false;
        releaseAll();
        needsSave = true;
    }

    // Taugt dieser Block als Wand für eine Leiter? (ganzer, fester Würfel)
    static bool fullWall(uint8_t b) {
        return b != AIR && !isLiquid(b) && !isTorch(b) && !isCrossPlant(b) && !isLadder(b) && !isShaped(b) && b != ANVIL && b != RESPAWN_CORE && b != GRAVE && b != SULFUR_MIST_B && !isDoor(b) && !isLeaves(b) && b != CACTUS && !isConnBlock(b);
    }
    // Spieler berührt eine Leiter (Füße oder Körper)?
    bool onLadder() const {
        const int x0 = (int)std::floor(pos.x - BODY_R + 0.05f), x1 = (int)std::floor(pos.x + BODY_R - 0.05f);
        const int z0 = (int)std::floor(pos.z - BODY_R + 0.05f), z1 = (int)std::floor(pos.z + BODY_R - 0.05f);
        const int y0 = (int)std::floor(pos.y), y1 = (int)std::floor(pos.y + 1.f);
        for (int y = y0; y <= y1; ++y)
            for (int z = z0; z <= z1; ++z)
                for (int x = x0; x <= x1; ++x)
                    if (isLadder(world.get(x, y, z))) return true;
        return false;
    }

    // ab 1.66: eine feste Wand direkt neben dem Körper (Füße oder Körperhöhe) und man kann klettern? Bis 1.74 mit den Kletterkrallen
    // in der Hand, ab 1.75 mit der Spinnenkette im eigenen Platz (die Hände bleiben frei)
    bool clawsOnWall() const {
        if (!wearsX(XI_SPIDER_NECKLACE) || riding >= 0) return false;
        const float r = BODY_R + 0.12f;
        const int x0 = (int)std::floor(pos.x - r), x1 = (int)std::floor(pos.x + r);
        const int z0 = (int)std::floor(pos.z - r), z1 = (int)std::floor(pos.z + r);
        const int y0 = (int)std::floor(pos.y + 0.05f), y1 = (int)std::floor(pos.y + 1.2f);
        const int bx0 = (int)std::floor(pos.x - BODY_R + 0.01f), bx1 = (int)std::floor(pos.x + BODY_R - 0.01f);
        const int bz0 = (int)std::floor(pos.z - BODY_R + 0.01f), bz1 = (int)std::floor(pos.z + BODY_R - 0.01f);
        for (int y = y0; y <= y1; ++y)
            for (int z = z0; z <= z1; ++z)
                for (int x = x0; x <= x1; ++x) {
                    const bool beside = (x < bx0 || x > bx1) != (z < bz0 || z > bz1);  // genau seitlich (nicht über Eck)
                    if (beside && y >= 0 && y < CY && fullWall(world.get(x, y, z))) return true;
                }
        return false;
    }
    bool overlapsBody(int bx, int by, int bz) const {
        return bx < pos.x + BODY_R && bx + 1 > pos.x - BODY_R && by < pos.y + BODY_H && by + 1 > pos.y &&
               bz < pos.z + BODY_R && bz + 1 > pos.z - BODY_R;
    }
    // Richtung einer neuen Treppe aus der Blickrichtung (0 N, 1 O, 2 S, 3 W)
    int stairFacing() const {
        const float fx = std::sin(yaw), fz = -std::cos(yaw);
        if (std::fabs(fx) > std::fabs(fz)) return fx > 0.f ? 1 : 3;
        return fz < 0.f ? 0 : 2;
    }
    // Zielzelle fürs Setzen: vor der getroffenen Blockfläche (darf Wasser/Lava enthalten).
    // Trifft der Strahl keinen festen Block (z.B. tiefes Wasser, Lavasee), wird in die erste Flüssigkeitszelle gesetzt,
    // die nicht im Spieler liegt. Hat der Strahl einen festen Block getroffen, bleibt es beim normalen Ziel.
    bool placeTarget(const RayHit& h, int& bx, int& by, int& bz) const {
        if (h.hit && world.get(h.x, h.y, h.z) == WILD_GRASS) { bx = h.x; by = h.y; bz = h.z; return true; }  // ab 1.62: Wildgras wird ersetzt
        if (h.hit) {
            if (h.nx == 0 && h.ny == 0 && h.nz == 0) return false;
            bx = h.x + h.nx; by = h.y + h.ny; bz = h.z + h.nz;
            return true;
        }
        // ab 1.60: Wasser und Lava sind gar nicht mehr anwählbar (auch nicht die Oberfläche); Blöcke kommen nur an den Grund
        // oder an andere Blöcke
        return false;
    }

    // Kurz antippen: Werkbank/Ofen/Truhe anvisiert -> Bildschirm öffnen, sonst den Block aus der Hotbar setzen
    // ----- Tiere -----
    // Biom eines Chunks aus der Oberfläche (4x4 Stichproben): Wüste = fast nur Sand, Schnee = viel Schnee, Asche, sonst Gras
    int chunkMobType(int cx, int cz, uint8_t& ground) const {
        int sand = 0, snow = 0, grass = 0, water = 0, canopy = 0, desert = 0, ruby = 0, azure = 0, rust = 0;
        const Chunk* ch = world.find(cx, cz);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) {
                const int wx = cx * CX + 2 + 4 * i, wz = cz * CZ + 2 + 4 * j;
                int y = CY - 1;
                while (y > 0 && world.get(wx, y, wz) == AIR) --y;
                bool tree = false;
                while (y > 0) {
                    const uint8_t b = world.get(wx, y, wz);
                    if (b == CACTUS || isCrossPlant(b) || b == TORCH) { --y; continue; }  // Kakteen u. Ä. übergehen
                    if (isLeaves(b) || isLog(b) || b == AIR) { tree = tree || b != AIR; --y; continue; }
                    break;
                }
                const uint8_t b = world.get(wx, y, wz);
                if (tree) ++canopy;
                if (b == SAND) ++sand; else if (b == SNOW) ++snow; else if (isGrassB(b)) ++grass; else if (isLiquid(b)) ++water;
                if (ch) {
                    const uint8_t bio = ch->biome[(2 + 4 * j) * CX + (2 + 4 * i)];
                    if (bio == wgen::DESERT) ++desert;
                    if (bio == wgen::RUBY_FOREST) ++ruby;
                    if (bio == wgen::AZURE_FOREST) ++azure;
                    if (bio == wgen::RUST_WOOD) ++rust;  // ab 1.89
                }
            }
        if (sand >= 9 && water <= 1 && desert >= 8) { ground = SAND; return MOB_SCORPION; }  // Wüste
        if (sand >= 3 && water >= 2 && desert == 0) { ground = SAND; return MOB_CRAB; }       // Strand (nicht in der Wüste): Krabben
        if (snow >= 8) { ground = SNOW; return MOB_PENGUIN; }
        (void)canopy;
        if (grass >= 6 && ruby >= 8) { ground = GRASS; return MOB_FOX; }  // Rubinwald: Rubinfuchs
        if (grass >= 6 && azure >= 8) { ground = GRASS; return MOB_LYNX; }  // Azurwald (ab 1.52): Azurluchs
        if (grass >= 6 && rust >= 8) { ground = GRASS; return MOB_RFOX; }  // ab 1.89 Rosthain: Fuchs
        if (grass >= 6) { ground = GRASS; return MOB_BOAR; }               // normale Biome (Gras): Wildschwein
        return -1;
    }
    // Gruppe von 2-4 Tieren in diesem Chunk (nur passender Boden, 2 freie Blöcke darüber)
    void spawnPack(int cx, int cz) {
        if (mobs.size() >= 300 || inSulfurNow() || sulfur::inSulfur(float(cx * 16))) return;  // ab 1.81 keine Tiere der Oberwelt in der Schwefeltiefe
        uint8_t ground = AIR;
        const int type = chunkMobType(cx, cz, ground);
        if (type < 0) return;
        if (type == MOB_BOAR) {  // ab 1.40: in der Savanne halb so viele Wildschweine
            const Chunk* ch = world.find(cx, cz);
            if (ch && ch->biome[8 * CX + 8] == wgen::SAVANNA && mrnd() < 0.5f) return;
        }
        const int n = 2 + int(mrnd() * 3.f);
        for (int i = 0, tries = 0; i < n && tries < 24; ++tries) {
            const int wx = cx * CX + int(mrnd() * CX), wz = cz * CZ + int(mrnd() * CZ);
            int y = CY - 2;
            while (y > 0 && (world.get(wx, y, wz) == AIR || world.get(wx, y, wz) == WILD_GRASS)) --y;
            if (world.get(wx, y, wz) != ground) continue;
            if ((world.get(wx, y + 1, wz) != AIR && world.get(wx, y + 1, wz) != WILD_GRASS) || world.get(wx, y + 2, wz) != AIR) continue;
            if (const Chunk* ch = world.find(cx, cz)) {  // Krabben nie in der Wüste, Füchse nur im Rubinwald
                const uint8_t bio = ch->biome[(wz - cz * CZ) * CX + (wx - cx * CX)];
                if (type == MOB_CRAB && bio == wgen::DESERT) continue;
                if (type == MOB_FOX && bio != wgen::RUBY_FOREST) continue;
                if (type == MOB_LYNX && bio != wgen::AZURE_FOREST) continue;
                if (type == MOB_RFOX && bio != wgen::RUST_WOOD) continue;  // ab 1.89
            }
            Mob m;
            m.type = uint8_t(type);
            m.x = wx + 0.5f; m.y = float(y + 1); m.z = wz + 0.5f;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 4.f * mrnd();
            m.rng = mobRng | 1u;
            mobs.push_back(m);
            ++i;
        }
    }
    // Gruftschreiter (ab 1.44, vorher Grottenratten): nur in Höhlen. Alle 5 s, wenn in der Nähe weniger als 4 sind, wird an einer zufälligen Stelle 12-40
    // Blöcke vom Spieler entfernt ein Gruftschreiter gesetzt: freie Zelle (2 hoch) auf einem Steinblock, mindestens 6 Blöcke unter der
    // Oberfläche und (ab 1.34) in völliger Dunkelheit, in allen Biomen.
    float ratSpawnT = 0.f;
    double lastAttackT = -10.0;  // letzter Schlag des Spielers gegen ein Tier
    struct RatLight { bool valid = false; int cx = 0, cz = 0; bool lit = false; SkyField sky; LightField torch; } ratLight;
    bool lightCache(int x, int z) {  // Himmels- und Fackellicht des Chunks berechnen (zwischengespeichert)
        const int cx = World::floorDiv(x, CX), cz = World::floorDiv(z, CZ);
        if (!ratLight.valid || ratLight.cx != cx || ratLight.cz != cz) {
            const Chunk* c = world.find(cx, cz);
            if (!c) { ratLight.valid = false; return false; }
            std::vector<uint8_t> blk;
            const Chunk* nb[3][3];
            regionBlocks(world, *c, blk, nb);
            computeSkyLight(blk, ratLight.sky);
            ratLight.lit = computeTorchLight(*c, blk, nb, ratLight.torch);
            ratLight.valid = true; ratLight.cx = cx; ratLight.cz = cz;
        }
        return true;
    }
    bool absoluteDark(int x, int y, int z) {
        if (!lightCache(x, z)) return false;
        const int lx = x - ratLight.cx * CX, lz = z - ratLight.cz * CZ;
        return ratLight.sky.at(lx, y, lz) == 0 && (!ratLight.lit || ratLight.torch.at(lx, y, lz) == 0);
    }
    static constexpr int MOB_CHUNKS = 4;                      // Tiere leben nur bis 4 Chunks um den Spieler (ab 1.35)
    static constexpr float MOB_RANGE = MOB_CHUNKS * 16.f;
    void spawnRats(float dt) {
        ratSpawnT += dt;
        if (ratSpawnT < 2.5f) return;  // ab 1.38 doppelt so oft versuchen (bis 1.37: alle 5 s)
        ratSpawnT = 0.f;
        if (dead || mobs.size() >= 300) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_CRYPT && std::fabs(m.x - pos.x) < 48.f && std::fabs(m.z - pos.z) < 48.f) ++near;
        if (near >= 10) return;  // ab 1.38 bis zu 10 Ratten in der Nähe (bis 1.37: 4)
        int lightChecks = 0;
        ratLight.valid = false;
        for (int tries = 0; tries < 40; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 12.f + 28.f * mrnd();
            const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(wx, wz)) continue;
            const int top = world.surfaceHeight(wx, wz);
            if (top < 12) continue;
            // Höhlenboden in dieser Spalte suchen (freie Zelle über festem Boden), nicht zu weit über/unter dem Spieler
            int cand[16], nc = 0;
            const int y0 = std::max(4, (int)pos.y - 24), y1 = std::min(top - 6, (int)pos.y + 24);
            for (int yy = y0; yy <= y1 && nc < 16; ++yy)  // ab 1.34 nur auf Stein
                if (world.get(wx, yy, wz) == AIR && world.get(wx, yy + 1, wz) == AIR && world.get(wx, yy - 1, wz) == STONE) cand[nc++] = yy;
            if (nc == 0) continue;
            const int y = cand[int(mrnd() * float(nc)) % nc];
            // absolute Dunkelheit: kein Himmelslicht und kein Fackel-/Lavalicht (wie es das Meshen berechnet). Das kostet etwas,
            // daher höchstens sechs solche Prüfungen pro Versuch (bis 1.37: drei).
            if (++lightChecks > 6) return;
            if (!absoluteDark(wx, y, wz) || !absoluteDark(wx, y + 1, wz)) continue;
            Mob m;
            m.type = MOB_CRYPT;
            m.hp = MOB_MAX_HP;  // Gruftschreiter: so viel Leben wie der Spieler
            m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 2.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
            return;
        }
    }
    // Geist (ab 1.53): nur nachts, an der Oberfläche an Stellen ohne jedes Fackel-/Lavalicht; 16-40 Blöcke vom Spieler entfernt.
    // Bei Tagesanbruch versinken alle im Boden. Ab 1.54 häufiger (alle 20 s ein Versuch mit 50 %, höchstens 2 in der Nähe,
    // 24 Stellen je Versuch); im Wald wird unter den Baumkronen gesucht (vorher scheiterte dort fast jeder Versuch am Laub).
    // ab 1.73 noch häufiger: alle 12 s ein Versuch mit 70 %, höchstens 4 in der Nähe
    // ab 1.94: Geist, Mumie, Troll und Yeti erscheinen alle gleich oft, jeweils in ihren Gegenden: alle 15 s ein Versuch mit 60 %,
    // höchstens 3 in der Nähe (vorher Geist 12 s, 70 %, 4; Troll 18 s, 55 %, 3; Yeti 30 s, 40 %, 2)
    static constexpr float NIGHT_SPAWN_EVERY = 15.f, NIGHT_SPAWN_P = 0.60f;
    static constexpr int NIGHT_SPAWN_MAX = 3;
    float ghostSpawnT = 0.f;
    void spawnGhosts(float dt) {
        ghostSpawnT += dt;
        if (ghostSpawnT < NIGHT_SPAWN_EVERY) return;
        ghostSpawnT = 0.f;
        if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f || mrnd() > NIGHT_SPAWN_P) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_GHOST && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
        if (near >= NIGHT_SPAWN_MAX) return;
        ratLight.valid = false;
        for (int tries = 0; tries < 24; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
            const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(wx, wz)) continue;
            int gy = world.surfaceHeight(wx, wz);  // Boden: unter Laub, Stämmen und Pflanzen weitersuchen
            while (gy > 1) { const uint8_t g = world.get(wx, gy, wz); if (g == AIR || isLeaves(g) || isLog(g) || isCrossPlant(g) || isTorch(g)) --gy; else break; }
            const int y = gy + 1;  // erste freie Zelle über dem Boden
            if (y < 2 || y + 2 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
            const uint8_t below = world.get(wx, y - 1, wz);
            if (isLiquid(below) || world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR) continue;
            if (!noTorchLight(wx, y, wz) || !noTorchLight(wx, y + 1, wz)) continue;
            Mob m;
            m.type = MOB_GHOST;
            m.hp = MOB_MAX_HP;  // ab 1.54: 10 Herzen (vorher 8)
            m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 2.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
            return;
        }
    }
    // ab 1.72 Mumie: nur nachts in der Wüste, auf Sand an der Oberfläche, 16-40 Blöcke vom Spieler; alle 15 s ein Versuch (60 %),
    // höchstens 3 in der Nähe. Bei Tagesanbruch versinken sie im Sand.
    float mummySpawnT = 0.f;
    // ab 1.89 Magmakrokodil: lebt nur noch an den Lavaseen tief unten (Oberfläche auf Höhe 6). Alle 6 s ein Versuch, höchstens 4 in
    // der Nähe, 12-40 Blöcke vom Spieler entfernt, am Ufer oder in der Lava. Es merkt sich seinen See (tx, tz) und bleibt dort.
    float crocSpawnT = 0.f;
    void spawnCrocs(float dt) {
        crocSpawnT += dt;
        if (crocSpawnT < 6.f) return;
        crocSpawnT = 0.f;
        if (dead || mobs.size() >= 300 || pos.y > float(lavafeat::TOP) + 40.f) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_CROC && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
        if (near >= 4) return;
        std::vector<lavafeat::Lake> lakes;
        lavafeat::forNear(int64_t(world.seed()), (int)pos.x - 40, (int)pos.z - 40, (int)pos.x + 40, (int)pos.z + 40, [&](const lavafeat::Lake& L) { if (world.lavaLakeReal(L)) lakes.push_back(L); });  // ab 1.94 nur Seen, die es wirklich gibt
        if (lakes.empty()) return;
        for (int tries = 0; tries < 12; ++tries) {
            const lavafeat::Lake& L = lakes[size_t(mrnd() * float(lakes.size())) % lakes.size()];
            const int lb = int(mrnd() * float(L.nl)) % L.nl;
            const float a = mrnd() * 6.2831853f, r = L.lr[lb] * (0.4f + 0.9f * mrnd());
            const int wx = (int)std::floor(L.lx[lb] + std::cos(a) * r), wz = (int)std::floor(L.lz[lb] + std::sin(a) * r);
            const float d = std::hypot(wx + 0.5f - pos.x, wz + 0.5f - pos.z);
            if (d < 12.f || d > 40.f || !world.loaded(wx, wz)) continue;
            int y = -1;
            for (int yy = lavafeat::TOP + 2; yy <= lavafeat::TOP + 6; ++yy)  // Boden der Halle über der Lava bzw. am Ufer
                if (world.get(wx, yy, wz) == AIR && world.get(wx, yy + 1, wz) == AIR && (mobSolid(wx, yy - 1, wz) || isLava(world.get(wx, yy - 1, wz)))) { y = yy; break; }
            if (y < 0) continue;
            Mob m;
            m.type = MOB_CROC;
            m.hp = MOB_MAX_HP;
            m.x = wx + 0.5f; m.y = isLava(world.get(wx, y - 1, wz)) ? float(y - 1) : float(y); m.z = wz + 0.5f;
            m.tx = L.lx[0]; m.tz = L.lz[0];
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 2.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
            return;
        }
    }
    void spawnMummies(float dt) {
        mummySpawnT += dt;
        if (mummySpawnT < NIGHT_SPAWN_EVERY) return;
        mummySpawnT = 0.f;
        if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f || mrnd() > NIGHT_SPAWN_P) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_MUMMY && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
        if (near >= NIGHT_SPAWN_MAX) return;
        for (int tries = 0; tries < 24; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
            const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(wx, wz) || world.biomeAt(wx, wz) != wgen::DESERT) continue;
            const int gy = world.surfaceHeight(wx, wz);
            const int y = gy + 1;
            if (y < 2 || y + 2 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
            const uint8_t below = world.get(wx, gy, wz);
            if (below != SAND && below != SANDSTONE) continue;
            if (world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR) continue;
            Mob m;
            m.type = MOB_MUMMY;
            m.hp = MOB_MAX_HP;
            m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 2.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
            return;
        }
    }
    // ab 1.73 Troll (nachts an der Oberfläche in Wald, Rubinwald und Azurwald) und Yeti (ab und zu nachts im Winterwald):
    // 16-40 Blöcke vom Spieler, auf dem Boden unter den Bäumen; bei Tagesanbruch versinken sie wie die Mumie im Boden
    float trollSpawnT = 0.f, yetiSpawnT = 0.f;
    bool spawnNightWalker(uint8_t type, bool (*biomeOk)(int), int maxNear) {
        int near = 0;
        for (const Mob& m : mobs) if (m.type == type && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
        if (near >= maxNear) return false;
        for (int tries = 0; tries < 24; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
            const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(wx, wz) || !biomeOk(int(world.biomeAt(wx, wz)))) continue;
            int gy = world.surfaceHeight(wx, wz);  // unter Laub, Stämmen und Pflanzen weitersuchen
            while (gy > 1) { const uint8_t gb = world.get(wx, gy, wz); if (gb == AIR || isLeaves(gb) || isLog(gb) || isCrossPlant(gb) || isTorch(gb)) --gy; else break; }
            const int y = gy + 1;
            if (y < 2 || y + 3 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
            const uint8_t below = world.get(wx, gy, wz);
            if (isLiquid(below) || isLeaves(below) || world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR ||
                (mobColH(type) > 2.f && world.get(wx, y + 2, wz) != AIR)) continue;  // der Troll braucht drei Blöcke Platz
            Mob m;
            m.type = type;
            m.hp = MOB_MAX_HP * 1.5f;  // Troll und (ab 1.74) Yeti: 15 Herzen
            m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 1.f + 2.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
            return true;
        }
        return false;
    }
    // ab 1.94: Gruftschreiter, Mumie, Troll, Yeti und Geist treffen gleich hart, 50 HP ohne Rüstung (vorher 60 bzw. Troll und Yeti 70)
    static constexpr float NIGHT_HUNTER_DMG = 5.f;
    static bool nightHunter(int t) { return t == MOB_CRYPT || t == MOB_MUMMY || t == MOB_TROLL || t == MOB_YETI || t == MOB_GHOST; }
    static bool trollBiome(int b) { return wgen::isForestBiome(b) || b == int(wgen::SAVANNA); }  // ab 1.94 alle Wälder (auch Rosthain) und die Sonnenheide
    static bool yetiBiome(int b) { return b == int(wgen::TUNDRA) || b == int(wgen::TAIGA); }
    void spawnTrollsYetis(float dt) {
        if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f) { trollSpawnT = yetiSpawnT = 0.f; return; }
        trollSpawnT += dt; yetiSpawnT += dt;
        if (trollSpawnT >= NIGHT_SPAWN_EVERY) { trollSpawnT = 0.f; if (mrnd() < NIGHT_SPAWN_P) spawnNightWalker(MOB_TROLL, trollBiome, NIGHT_SPAWN_MAX); }
        if (yetiSpawnT >= NIGHT_SPAWN_EVERY) { yetiSpawnT = 0.f; if (mrnd() < NIGHT_SPAWN_P) spawnNightWalker(MOB_YETI, yetiBiome, NIGHT_SPAWN_MAX); }
    }
    bool noTorchLight(int x, int y, int z) {  // wie absoluteDark, aber ohne Himmelslicht (nachts ist der Himmel dunkel)
        if (!lightCache(x, z)) return false;
        const int lx = x - ratLight.cx * CX, lz = z - ratLight.cz * CZ;
        return !ratLight.lit || ratLight.torch.at(lx, y, lz) == 0;
    }
    void updateMobs(float dt) {
        // gelegentlich neue Tiere: alle 20 s, wenn in der Nähe weniger als 10 sind, eine Gruppe 3-8 Chunks entfernt
        mobSpawnT += dt;
        if (mobSpawnT >= 20.f) {
            mobSpawnT = 0.f;
            // ab 2.03 Mehrspieler: abwechselnd um den Gastgeber und um einen Mitspieler
            float cx0 = pos.x, cz0 = pos.z;
            if (mpRole == MP_HOST && !mpPeers.empty()) {
                const int pick = int(mrnd() * float(mpPeers.size() + 1)) % int(mpPeers.size() + 1);
                if (pick > 0 && mpPeers[size_t(pick - 1)].joined && mpPeers[size_t(pick - 1)].hasPos) { cx0 = mpPeers[size_t(pick - 1)].x; cz0 = mpPeers[size_t(pick - 1)].z; }
            }
            int near = 0;
            for (const Mob& m : mobs) if (m.type != MOB_CRYPT && m.type != MOB_CROC && m.type != MOB_GHOST && m.type != MOB_EAGLE && m.type != MOB_MUMMY && m.type != MOB_TROLL && m.type != MOB_YETI && std::fabs(m.x - cx0) < 128.f && std::fabs(m.z - cz0) < 128.f) ++near;
            if (near < 10 && !offsets.empty()) {
                const int pcx = World::floorDiv(int(std::floor(cx0)), CX), pcz = World::floorDiv(int(std::floor(cz0)), CZ);
                const auto& o = offsets[size_t(mrnd() * float(offsets.size())) % offsets.size()];
                const int d2 = o.first * o.first + o.second * o.second;
                const int cheb = std::max(std::abs(o.first), std::abs(o.second));
                (void)d2;
                if (cheb >= 2 && cheb <= MOB_CHUNKS && world.find(pcx + o.first, pcz + o.second)) spawnPack(pcx + o.first, pcz + o.second);
            }
        }
        if (inSulfurNow()) { spawnSulfurMobs(dt); updateWardenSpawn(dt); }  // ab 1.81: in der Schwefeltiefe nur ihre eigenen Wesen (ab 1.85 dazu Salzkrabben und der Basaltkönig)
        else {
            spawnRats(dt);
            spawnGhosts(dt);
            spawnMummies(dt);  // ab 1.72
            spawnCrocs(dt);    // ab 1.89 Magmakrokodile an den Lavaseen in der Tiefe
            spawnTrollsYetis(dt);  // ab 1.73
            spawnEagles(dt);
            spawnJellies(dt);
            spawnOrcas(dt);    // ab 1.90 Orcas im Ozean
            updateFeatureCaves(dt);  // ab 1.75 Spinnen, Königin, Quallen der Pilzhöhle
        }
        const bool ghostDay = daynight::daylightAt(worldTime) > 0.f;
        auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
        auto liquidF = [&](int x, int y, int z) { return isLiquid(world.get(x, y, z)); };
        auto waterF = [&](int x, int y, int z) { return isWaterLike(world.get(x, y, z)); };  // ab 1.73 schwimmen
        auto lavaF = [&](int x, int y, int z) { return isLava(world.get(x, y, z)); };
        const float nightK = 1.f - daynight::daylightAt(worldTime);  // ab 1.73: Wesen der Nacht
        const bool ratProof = fullArmorSet(inv.armor, ARMOR_RUBY);  // volle Rubin- (oder Schatten-)Rüstung: Tiere können nichts anhaben
        for (size_t i = 0; i < mobs.size();) {
            if (tickMobEffects(i, dt)) continue;  // ab 1.67: Nachschaden der Zauberstäbe (Tier kann dabei sterben)
            Mob& m = mobs[i];
            const float effMul = m.slowT > 0.f ? 0.35f : 1.f;  // ab 1.67: Frost verlangsamt
            const bool stunned = m.stunT > 0.f;                // ab 1.67: Blitz lähmt (keine Bewegung, kein Angriff)
            if ((m.type == MOB_CRYPT || m.type == MOB_CROC || m.type == MOB_GHOST || m.type == MOB_MUMMY || m.type == MOB_TROLL || m.type == MOB_YETI || mobClimbs(m.type)) && (std::fabs(m.x - pos.x) > 80.f || std::fabs(m.z - pos.z) > 80.f) && !mpNearAnyPeer(m.x, m.z, 80.f)) {  // weit weg: verschwindet (ab 2.03 von allen Spielern)
                mobs[i] = mobs.back(); mobs.pop_back(); continue;
            }
            if (skinHumanoid(m.type) && (m.vanish >= 0.f || (ghostDay && m.hp > 0.f))) {  // ab 1.72: bei Tagesanbruch versinkt die Mumie im Sand (ab 1.73 Troll und Yeti ebenso)
                if (m.vanish < 0.f) { m.vanish = 0.f; m.chaseT = 0.f; m.speed = 0.f; }
                m.vanish += dt * 0.7f;
                m.hurt = std::max(0.f, m.hurt - dt);
                if (m.vanish > 2.1f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                ++i;
                continue;
            }
            if (m.type == MOB_GHOST) {  // Geist: besiegt oder Tagesanbruch -> versinkt langsam im Boden und ist weg, sobald nichts mehr zu sehen ist
                if (m.vanish < 0.f && (m.hp <= 0.f || ghostDay)) {
                    if (m.hp <= 0.f && mrnd() < 0.5f) spawnDrop(ECTOPLASM, m.x, m.y + 0.8f, m.z);  // ab 1.54: besiegt -> 50 % Ektoplasma
                    if (m.hp <= 0.f) ++stats.kills[MOB_GHOST];
                    m.vanish = 0.f; m.hp = std::max(m.hp, 0.01f); m.chaseT = 0.f; m.speed = 0.f;
                }
                if (m.vanish >= 0.f) {
                    m.vanish += dt * 0.7f;           // etwa 2,6 s, bis auch der Kopf im Boden ist
                    m.hurt = std::max(0.f, m.hurt - dt);
                    if (m.vanish > 1.85f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                    ++i;
                    continue;
                }
            }
            if (m.type == MOB_ORCA) {  // ab 1.90 Orca: schwimmt im Ozean, greift nur an, wenn man ihn angreift
                if (std::fabs(m.x - pos.x) > 128.f || std::fabs(m.z - pos.z) > 128.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z)))
                    { if (!stunned) updateOrca(m, dt * effMul); }
                if (m.y < -20.f) m.hp = 0.f;
                if (m.hp <= 0.f) { killMob(i); continue; }
                ++i;
                continue;
            }
            if (m.type == MOB_JELLY) {  // ab 1.62 Qualle: treibt langsam im Wasser, wehrt sich nicht
                if (std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z)))
                    { if (!stunned) updateJelly(m, dt * effMul); }
                if (m.y < -20.f) m.hp = 0.f;
                if (m.hp <= 0.f) { killMob(i); continue; }
                ++i;
                continue;
            }
            if (m.type == MOB_SALTCRAB && (!inSulfurNow() || std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f)) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }  // ab 1.85
            if (sulfurMob(m.type)) {  // ab 1.81 Basaltkoloss und Glimmauge: eigenes Verhalten, nur in der Schwefeltiefe
                if (!inSulfurNow() || std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
                    if (stunned) { m.speed = 0.f; m.mode = 0; }
                    else if (m.type == MOB_WALKER) updateWalker(m, dt * effMul, solidF, liquidF, waterF, lavaF);
                    else if (m.type == MOB_WARDEN) updateWarden(m, dt * effMul, solidF, liquidF, waterF, lavaF);
                    else updateEye(m, dt * effMul);
                }
                if (m.y < -20.f) m.hp = 0.f;
                if (m.hp <= 0.f) { killMob(i); continue; }
                ++i;
                continue;
            }
            if (m.type == MOB_EAGLE) {  // ab 1.61 Goldadler: eigener Flug, größerer Bereich (er fliegt von Insel zu Insel)
                if (std::fabs(m.x - pos.x) > 220.f || std::fabs(m.z - pos.z) > 220.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                if (std::fabs(m.x - pos.x) < 160.f && std::fabs(m.z - pos.z) < 160.f && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
                    if (!stunned) updateEagle(m, dt * effMul, ratProof);
                    m.callT -= dt;
                    if (m.callT <= 0.f) { m.callT = 6.f + 10.f * mrnd(); mobSound(m, 0); }
                }
                if (m.y < -20.f) m.hp = 0.f;
                if (m.hp <= 0.f) { killMob(i); continue; }
                ++i;
                continue;
            }
            // ab 1.66: Tiere sparsamer aktualisieren: ruhige Tiere ab 24 Blöcken nur jeden 2., ab 40 Blöcken jeden 4. Takt
            // (ab 1.96 ab 64 Blöcken jeden 8. Takt)
            // (dann mit entsprechend größerem Zeitschritt; gezeichnet wird weich über die Takte dazwischen)
            if (m.stepI != 0) {
                if (m.hp <= 0.f) { killMob(i); continue; }
                if (m.hurt <= 0.f && m.aggroT <= 0.f) { ++i; continue; }
                m.stepI = 0; m.stepN = 1;  // getroffen: sofort wieder jeden Takt
            }
            // ab 2.03 Mehrspieler: Ziel ist der nächste lebende Spieler (Gastgeber oder Mitspieler)
            float tpx = pos.x, tpy = pos.y, tpz = pos.z; int tWho = -1; bool tDead = dead;
            if (mpRole == MP_HOST) mpNearestPlayer(m.x, m.z, tpx, tpy, tpz, tWho, tDead);
            {
                const float fdx = m.x - tpx, fdz = m.z - tpz, fd2 = fdx * fdx + fdz * fdz;
                const bool calm = m.aggroT <= 0.f && m.chaseT <= 0.f && m.hurt <= 0.f && m.panicT <= 0.f && m.poisonLeft <= 0.f && m.onGround && !mobHunts(m.type) &&
                                  m.dotT <= 0.f && m.slowT <= 0.f && m.stunT <= 0.f;
                m.stepN = !calm ? 1 : (fd2 > 64.f * 64.f ? 8 : (fd2 > 40.f * 40.f ? 4 : (fd2 > 24.f * 24.f ? 2 : 1)));
            }
            const float dtS = dt * float(m.stepN);
            const bool nearP = std::fabs(m.x - tpx) < MOB_RANGE && std::fabs(m.z - tpz) < MOB_RANGE;  // nur bis 4 Chunks (ab 2.03 um jeden Spieler)
            if (nearP && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
                // Gruftschreiter: jagt den Spieler in der Nähe. Tiere, die sich wehren (Fuchs, Krabbe, Krokodil, Wildschwein, Skorpion),
                // tun das nur nach einem Treffer (aggroT). Beide beißen höchstens einmal pro Sekunde für 2 Herzen.
                m.aggroT = std::max(0.f, m.aggroT - dtS);
                if (!calmMobs() && !stunned && (mobHunts(m.type) || m.type == MOB_GHOST || m.aggroT > 0.f)) {  // friedlich (ab 1.47): niemand greift an
                    m.attackCD = std::max(0.f, m.attackCD - dtS);
                    const float dx = tpx - m.x, dz = tpz - m.z, dy = tpy - m.y, hd = std::sqrt(dx * dx + dz * dz);
                    m.rage = nightHunter(m.type) ? nightK : 0.f;  // ab 1.73: nachts schneller und aufmerksamer
                    float range = mobClimbs(m.type) ? 20.f : (mobHunts(m.type) || m.type == MOB_GHOST) ? 14.f + 8.f * m.rage : 24.f;  // ab 1.75 Spinnen: 20 Blöcke
                    if (m.aggroT <= 0.f && m.chaseT <= 0.f && wearsAcc(ACC_SHADOW)) range *= ACC_SHADOW_MUL;  // ab 1.95 Schattenmantel: erst viel näher bemerkt
                    if (tDead || hd > 32.f) m.aggroT = 0.f;  // Spieler weg: der Ärger ist vorbei
                    if (!tDead && hd < range && std::fabs(dy) < (mobClimbs(m.type) ? 14.f : 5.f)) {  // Spinnen klettern hinterher
                        m.burrowT = 0.f;  // eine eingegrabene Krabbe kommt heraus
                        m.chaseT = 0.25f;
                        m.targetYaw = std::atan2(dx, -dz);
                        if (hd < mobInfo(m.type).radius * mobInfo(m.type).scale + BODY_R + 0.35f && dy > -1.2f && dy < 1.0f) {
                            m.speed = std::min(m.speed, 0.3f);  // nicht in den Spieler hineinlaufen
                            if (m.attackCD <= 0.f) {
                                m.attackCD = m.type == MOB_QUEEN ? 1.3f : 1.f;
                                // Gruftschreiter: wie ein Eisenschwert (3 Herzen), sonst 2 Herzen; ab 1.72 Mumie so stark wie der Gruftschreiter,
                                // ab 1.73 auch Yeti und Geist (der Geist nachts), Troll 3,5 Herzen
                                const float dmg = m.type == MOB_SPIDER ? 2.f : m.type == MOB_QUEEN ? 8.f :  /* ab 1.75 Spinne 1 Herz, Königin 4 Herzen */
                                                  nightHunter(m.type) ? NIGHT_HUNTER_DMG :  /* ab 1.94 alle gleich: 50 HP ohne Rüstung */ ((mobHunts(m.type) || m.type == MOB_GHOST) ? 6.f : 4.f);
                                if (tWho >= 0) mpHurtPeer(tWho, dmg, causeMob(m.type), m.x, m.z);  // ab 2.03 trifft einen Mitspieler (Rüstung rechnet er selbst)
                                else if (!ratProof) { const float hp0 = hp; hurt(dmg, false, causeMob(m.type)); thornsBack(m, hp0); if (hp < hp0) knockFrom(m.x, m.z, knockFor(dmg), 4.f); }  // ab 1.91 mit Rückstoß, ab 1.95 Dornenreif
                                else sfx.play(SM_STONE, SK_HIT, 0.4f);
                            }
                        }
                    }
                }
                {   // Spieler läuft gegen das Tier: es wird langsam weggeschoben, der Spieler kommt nur so schnell nach
                    const MobInfo& mi = mobInfo(m.type);
                    const float pdx = m.x - pos.x, pdz = m.z - pos.z, pd = std::sqrt(pdx * pdx + pdz * pdz);
                    const float rr = mi.radius * mi.scale + BODY_R;
                    if (!dead && pd < rr && pd > 1e-4f && m.y < pos.y + BODY_H && pos.y < m.y + mi.height * mi.scale) {
                        const float ux = pdx / pd, uz = pdz / pd;
                        const float push = std::min(rr - pd, 1.5f * dt);  // höchstens 1,5 Blöcke pro Sekunde
                        if (!mobBlocked(solidF, m.x + ux * push, m.y + 0.01f, m.z, mi.radius, mi.height)) m.x += ux * push;
                        if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + uz * push, mi.radius, mi.height)) m.z += uz * push;
                        const float qx = m.x - pos.x, qz = m.z - pos.z, qd = std::sqrt(qx * qx + qz * qz);
                        if (qd < rr && qd > 1e-4f) {  // noch zu nah: Spieler zurücksetzen (er wird gebremst)
                            const float back = (rr - qd) * 0.9f, bx = -qx / qd * back, bz = -qz / qd * back;
                            if (!collides(pos.x + bx, pos.y, pos.z)) pos.x += bx;
                            if (!collides(pos.x, pos.y, pos.z + bz)) pos.z += bz;
                        }
                    }
                }
                // ab 1.77 ruft die Königin keine kleinen Spinnen mehr herbei (es gibt nur die paar um sie herum)
                if (stunned) { m.speed = 0.f; m.chaseT = 0.f; }  // gelähmt: steht still
                else mobUpdate(m, dtS * effMul, solidF, liquidF, waterF, lavaF);
                m.callT -= dtS;  // ab 1.62: ab und zu ein Ruf (alle 5-14 s)
                if (m.callT <= 0.f) { m.callT = 5.f + 9.f * mrnd(); mobSound(m, 0); }
                // Gift (Schwert, ab 1.87 Schwefelstab): siehe tickMobEffects, wirkt dort auf alle Tiere
                if (m.y < -20.f) m.hp = 0.f;
            }
            if (m.hp <= 0.f) { killMob(i); continue; }
            ++i;
        }
    }
    // ab 1.79: besiegte Tiere kippen zur Seite und verblassen (etwa 1,1 s), statt einfach zu verschwinden
    struct Corpse { std::vector<Vertex> v; float x = 0, y = 0, z = 0, ax = 1, az = 0, r = 0.4f, t = 0.f; };
    std::vector<Corpse> corpses;
    static constexpr float CORPSE_TIME = 1.1f;
    void addCorpse(const Mob& m) {
        if (m.type == MOB_GHOST) return;  // der Geist versinkt im Boden
        Corpse c;
        float light, torchL, blueL;
        approxLight(m.x, m.y + 0.5f, m.z, light, torchL, blueL);
        mobMesh(m, float(clockT), light, c.v, torchL);
        if (c.v.empty()) return;
        for (Vertex& v : c.v) { v.sky = light; if (blueL > 0.f) v.blue = blueL; }
        c.x = m.x; c.y = m.y; c.z = m.z; c.ax = std::sin(m.yaw); c.az = -std::cos(m.yaw);  // Achse = Blickrichtung: kippt zur Seite
        c.r = mobInfo(m.type).radius * mobInfo(m.type).scale;
        corpses.push_back(std::move(c));
        if (corpses.size() > 24) corpses.erase(corpses.begin());
    }
    void updateCorpses(float dt) {
        for (size_t i = 0; i < corpses.size();) {
            corpses[i].t += dt;
            if (corpses[i].t >= CORPSE_TIME) { corpses[i] = std::move(corpses.back()); corpses.pop_back(); } else ++i;
        }
    }
    // Ecken eines kippenden Tiers: Drehung um die Kante auf der Seite, zu der es fällt (Achse = Blickrichtung)
    static void corpsePose(const Corpse& c, std::vector<Vertex>& out, float& alpha) {
        const float k = std::min(1.f, c.t / 0.45f), ang = 1.5707963f * k * k;
        alpha = 1.f - std::max(0.f, std::min(1.f, (c.t - 0.55f) / (CORPSE_TIME - 0.55f)));
        const float ca = std::cos(ang), sa = std::sin(ang);
        const float dx = -c.az, dz = c.ax;  // Fallrichtung
        const float px = c.x + dx * c.r, pz = c.z + dz * c.r, py = c.y;
        out = c.v;
        for (Vertex& v : out) {
            const float vx = v.x - px, vy = v.y - py, vz = v.z - pz;
            // Rodrigues: k = (ax, 0, az)
            const float kx = c.ax, kz = c.az;
            const float cxv = 0.f * vz - kz * vy, cyv = kz * vx - kx * vz, czv = kx * vy - 0.f * vx;  // k x v
            const float kd = kx * vx + kz * vz;
            v.x = px + vx * ca + cxv * sa + kx * kd * (1.f - ca);
            v.y = py + vy * ca + cyv * sa;
            v.z = pz + vz * ca + czv * sa + kz * kd * (1.f - ca);
        }
    }
    // ab 1.79: weiche runde Schatten unter Tieren, Gegnern, dem Spieler (Außensicht) und Gegenständen am Boden
    std::vector<Vertex> shadowV;
    int shadowCount = 0;  // (für Tests: im letzten Bild gezeichnet)
    // Boden unter (x, y, z) bis 6 Blöcke tiefer: Höhe der Oberkante, oder -1e9 ohne Boden
    float shadowGround(float x, float y, float z) const {
        const int bx = (int)std::floor(x), bz = (int)std::floor(z);
        for (int yy = (int)std::floor(y + 0.2f); yy >= (int)std::floor(y) - 6 && yy >= 0; --yy) {
            const uint8_t b = world.get(bx, yy, bz);
            if (isLiquid(b)) return -1e9f;  // auf dem Wasser kein Schatten
            if (!mobSolid(bx, yy, bz)) continue;
            float top = float(yy + 1);
            if (top > y && top - y < 0.6f) top = y;  // Stufe, Platte: an den Füßen
            return top;
        }
        return -1e9f;
    }
    void addShadow(float x, float y, float z, float radius, float strength) {
        const float gy = shadowGround(x, y, z);
        if (gy < -1e8f) return;
        const float h = y - gy;
        if (h < -0.05f || h > 6.f) return;
        const float dx = x - pos.x, dz = z - pos.z, d = std::sqrt(dx * dx + dz * dz);
        const float a = strength * (1.f - h / 6.f) * std::max(0.f, 1.f - d / 36.f);
        if (a < 0.03f) return;
        const float rr = radius * (1.f + h * 0.12f);
        float lt, tl, bl;
        approxLight(x, gy + 0.2f, z, lt, tl, bl);
        const float invN = 1.f / ATLAS_N, e = 0.02f;
        const float u0 = ((TILE_SHADOW % ATLAS_N) + e) * invN, u1 = ((TILE_SHADOW % ATLAS_N) + 1 - e) * invN;
        const float v0 = ((TILE_SHADOW / ATLAS_N) + e) * invN, v1 = ((TILE_SHADOW / ATLAS_N) + 1 - e) * invN;
        const float yy = gy + 0.02f;
        // ab 1.89: der Schatten liegt nur dort, wo auf seiner Höhe auch Boden ist. Je Blockspalte unter dem Schatten ein Stück; über
        // einer Kante, einem Abgrund oder einer tieferen Stufe fällt das Stück weg (vorher ragte das ganze Viereck in die Luft).
        const int gb = (int)std::floor(gy - 0.01f);
        const bool whole = std::fabs(gy - std::round(gy)) < 0.01f;
        const float X0 = x - rr, X1 = x + rr, Z0 = z - rr, Z1 = z + rr;
        int pieces = 0;
        for (int bx = (int)std::floor(X0); bx <= (int)std::floor(X1); ++bx)
            for (int bz = (int)std::floor(Z0); bz <= (int)std::floor(Z1); ++bz) {
                if (!mobSolid(bx, gb, bz)) continue;                                // darunter kein Boden auf dieser Höhe
                if (whole && mobSolid(bx, gb + 1, bz)) continue;                    // höherer Block: der Schatten läge darin
                if (isLiquid(world.get(bx, gb + 1, bz))) continue;
                const float ax = std::max(X0, float(bx)), bx1 = std::min(X1, float(bx + 1));
                const float az = std::max(Z0, float(bz)), bz1 = std::min(Z1, float(bz + 1));
                if (bx1 - ax < 0.01f || bz1 - az < 0.01f) continue;
                auto U = [&](float px) { return u0 + (u1 - u0) * (px - X0) / (X1 - X0); };
                auto Vv = [&](float pz) { return v0 + (v1 - v0) * (pz - Z0) / (Z1 - Z0); };
                // Deckkraft je Schatten über die Helligkeit (shade) nicht möglich: Schatten sind schwarz; a steckt in shade -> u_alpha je Gruppe
                Vertex q0{ax, yy, az, U(ax), Vv(az), a, 0.f, lt}, q1{bx1, yy, az, U(bx1), Vv(az), a, 0.f, lt},
                       q2{bx1, yy, bz1, U(bx1), Vv(bz1), a, 0.f, lt}, q3{ax, yy, bz1, U(ax), Vv(bz1), a, 0.f, lt};
                shadowV.insert(shadowV.end(), {q0, q2, q1, q0, q3, q2});
                ++pieces;
            }
        if (pieces > 0) ++shadowCount;
    }
    void drawShadows(const Frustum& fr) {
        shadowV.clear();
        shadowCount = 0;
        if (lowPerf) return;
        for (const Mob& m0 : mobs) {
            const Mob m = interpMob(m0);
            const float dx = m.x - pos.x, dz = m.z - pos.z;
            if (dx * dx + dz * dz > 36.f * 36.f || m.type == MOB_EAGLE || m.type == MOB_JELLY || m.type == MOB_ORCA || m.vanish >= 0.f) continue;
            if (!fr.box(m.x - 2.f, m.y - 6.f, m.z - 2.f, m.x + 2.f, m.y + 1.f, m.z + 2.f)) continue;
            const MobInfo& mi = mobInfo(m.type);
            addShadow(m.x, m.y, m.z, std::max(0.3f, mi.radius * mi.scale * 1.75f), m.type == MOB_GHOST ? 0.25f : 0.62f);
        }
        if (thirdPersonOn() && !dead) addShadow(pos.x, pos.y, pos.z, 0.5f, 0.62f);
        for (const ItemDrop& dr : drops) {
            const float ta = tickAlpha();
            const V3 dp = dr.hasPrev ? dr.pp + (dr.p - dr.pp) * ta : dr.p;
            addShadow(dp.x, dp.y, dp.z, 0.2f, 0.5f);
        }
        if (shadowV.empty()) return;
        // Deckkraft je Ecke: Licht (shade) bleibt 0 = schwarz; die Stärke steckt in shade und wird hier zur Deckkraft gemacht
        static std::vector<Vertex> V;
        V = shadowV;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.f, -2.f);
        glDisable(GL_CULL_FACE);
        glUniform1f(uCut, 0.02f);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
        glDisableVertexAttribArray(5);
        glDisableVertexAttribArray(6);
        // ein Zeichenaufruf je Stärkestufe (8 Stufen): u_alpha = Stufe
        for (int lvl = 1; lvl <= 8; ++lvl) {
            const float lo = (lvl - 1) / 8.f * 0.6f, hi = lvl / 8.f * 0.6f;
            V.clear();
            for (size_t k = 0; k + 5 < shadowV.size(); k += 6) { const float a = shadowV[k].shade; if (a > lo && (a <= hi || lvl == 8)) V.insert(V.end(), shadowV.begin() + long(k), shadowV.begin() + long(k) + 6); }
            if (V.empty()) continue;
            for (Vertex& v : V) v.shade = 0.f;
            glUniform1f(uAlpha, hi);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].sky);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
        }
        glUniform1f(uAlpha, 1.f);
        glUniform1f(uCut, 0.5f);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
    }
    void killMob(size_t i) {
        const Mob m = mobs[i];
        if (m.y < -15.f) { mobs.erase(mobs.begin() + long(i)); return; }  // ab 2.01 unter die Welt gefallen: still weg (ohne Beute und Geräusch)
        addCorpse(interpMob(m));  // ab 1.79
        mobSound(m, 1);  // ab 1.62: Todesgeräusch
        if (m.type < GameStats::MOBS) ++stats.kills[m.type];
        mobs.erase(mobs.begin() + long(i));
        if (mpRole == MP_CLIENT) return;  // ab 2.03: die Beute kommt vom Gastgeber
        mpOnMobKilled(m);
        mpLootTo = (mpRole == MP_HOST && m.hitBy >= 0 && mpPeerById(m.hitBy)) ? m.hitBy : -1;  // getötet von einem Mitspieler: Beute an ihn
        mpLootBuf.clear();
        const float y = m.y + 0.4f;
        if (m.type == MOB_SCORPION || m.type == MOB_CRAB || m.type == MOB_SALTCRAB) {  // 1-3 Chitin (ab 1.85 auch die Salzkrabbe) (Skorpion dazu weiterhin die Giftflasche)
            const int n = 1 + int(mrnd() * 3.f) % 3;
            for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y, m.z);
            if (m.type == MOB_SCORPION) spawnDrop(POISON_BOTTLE, m.x, y, m.z);
        }
        else if (m.type == MOB_CRYPT) { if (mrnd() < 0.25f) spawnDrop(IRON_SWORD, m.x, y + 0.5f, m.z); }
        else if (m.type == MOB_MUMMY) { const int n = int(mrnd() * 4.f) % 4; for (int k = 0; k < n; ++k) spawnDrop(CLOTH, m.x, y + 0.4f, m.z); }  // ab 1.72: 0-3 Stoff
        else if (m.type == MOB_TROLL) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(LEATHER, m.x, y + 0.4f, m.z); }  // ab 1.73: 1-3 Leder
        else if (m.type == MOB_YETI) {  // ab 1.73: 1-3 Schneebälle und 1-2 Leder
            const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(SNOWBALL, m.x, y + 0.4f, m.z);
            const int l = 1 + int(mrnd() * 2.f) % 2; for (int k = 0; k < l; ++k) spawnDrop(LEATHER, m.x, y + 0.4f, m.z);
        }
        else if (m.type == MOB_JELLY) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(JELLY_GOO, m.x, y, m.z); }  // ab 1.63: 1-3 Quallengelee
        else if (m.type == MOB_ORCA) {  // ab 1.90: 8 bis 16 Walfett
            const int n = 8 + int(mrnd() * 9.f) % 9;
            spawnDropStack(Stack{XITEM, uint8_t(n), XI_WHALE_FAT}, m.x, y + 0.3f, m.z);
        }
        else if (m.type == MOB_SPIDER) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y, m.z); }  // ab 1.76: 1-3 Chitin (vorher Seide)
        else if (m.type == MOB_QUEEN) {  // ab 1.76: 3-5 Chitin und das Spinnenherz; das Nest bleibt danach leer
            const int n = 3 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y + 0.5f, m.z);
            spawnDropStack(Stack{XITEM, 1, XI_HEART}, m.x, y + 0.8f, m.z);
            queensDone.insert(nestKey(int(m.tx), int(m.tz)));
        }
        else if (m.type == MOB_WALKER) {  // ab 1.81: 1-3 Basalt, zur Hälfte ein Schwefelkristall
            const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_BASALT}, m.x, y + 0.8f, m.z);
            if (mrnd() < 0.5f) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x, y + 1.f, m.z);
        }
        else if (m.type == MOB_EYE) { const int n = 1 + int(mrnd() * 2.f) % 2; for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x, y + 0.4f, m.z); }  // ab 1.81: 1-2 Schwefelkristalle
        else if (m.type == MOB_WARDEN) wardenDefeated(m, y);  // ab 1.85
        else if (m.type == MOB_EAGLE) { if (mrnd() < 0.5f) spawnDrop(FEATHER, m.x, y + 0.3f, m.z); }  // ab 1.61: 0 oder 1 Feder  // Gruftschreiter: ab 1.50 nur zu 25 % sein Eisenschwert
        else { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(MEAT, m.x, y, m.z); }  // 1-3 Fleisch
        if (m.type == MOB_BOAR || m.type == MOB_FOX || m.type == MOB_RFOX || m.type == MOB_LYNX) {  // Wildschwein, Fuchs und Luchs: zusätzlich 1-3 Leder
            const int n = 1 + int(mrnd() * 3.f) % 3;
            for (int k = 0; k < n; ++k) spawnDrop(LEATHER, m.x, y, m.z);
        }
        if (mpLootTo >= 0) {  // ab 2.03
            if (MpPeer* lp = mpPeerById(mpLootTo)) mpSendLoot(*lp, m.x, m.y + 0.4f, m.z, mpLootBuf);
            mpLootTo = -1; mpLootBuf.clear();
            return;
        }
        {   // ab 2.01 leiser mit der Entfernung (vorher überall gleich laut, auch bei Tieren weit weg)
            const float ddx = m.x - pos.x, ddy = m.y - pos.y, ddz = m.z - pos.z;
            const float vol = 0.5f * std::max(0.f, 1.f - std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz) / LOOT_SOUND_R);
            if (vol > 0.02f) sfx.play(SM_DIRT, SK_BREAK, vol);
        }
        needsSave = true;
    }
    static constexpr float LOOT_SOUND_R = 20.f;  // ab 2.01
    // Treffer auf ein Tier (Schlag oder ab 1.61 Stein der Steinschleuder): Schaden, Rückstoß, Flucht bzw. Gegenwehr
    // ab 1.95 Zornstein: bis zu 30 % mehr Nahkampfschaden, je weniger Leben (linear: volles Leben +0 %, fast tot +30 %)
    float rageMul() const { return wearsAcc(ACC_RAGE) ? 1.f + ACC_RAGE_MAX * std::max(0.f, std::min(1.f, 1.f - hp / MAX_HP)) : 1.f; }
    static constexpr float ACC_RAGE_MAX = 0.30f, ACC_THORNS_PART = 0.25f, ACC_FIST_KB = 2.6f, ACC_FIST_CD = 0.45f, ACC_SPARK_P = 1.0f,
                           ACC_VENOM_S = 4.f, ACC_MANA_MUL = 1.5f, ACC_SHADOW_MUL = 0.5f, ACC_GILLS_MUL = 4.f, ACC_FALL_MUL = 0.5f, ACC_TIDE_MUL = 2.f;
    void hitMob(size_t best, float dmg, V3 d, bool swordHit, bool melee = false) {  // dmg in alten Einheiten (Schwerttabelle usw.), ab 1.69 x10; melee ab 1.95 (Accessoires)
        dmg *= HP_SCALE * soupBoost();  // ab 1.78 Gemüsesuppe: 15 % mehr Schaden
        if (melee) {  // ab 1.95 Accessoires im Nahkampf
            dmg *= rageMul();
            Mob& t = mobs[best];
            if (wearsAcc(ACC_VENOM)) t.poisonLeft = std::max(t.poisonLeft, ACC_VENOM_S * 2.f * HP_SCALE);  // Gift: 20 HP je Sekunde
            if (wearsAcc(ACC_SPARK) && frand() < ACC_SPARK_P) { t.fireT = 3.f; t.dotT = 3.f; t.dotTick = 0.f; }  // wie der Feuerstab; ab 1.99 immer (vorher 10 Prozent)
        }
        if (sulfurMob(mobs[best].type) && mobs[best].type != MOB_WARDEN) dmg *= SULFUR_HIT_MUL;  // ab 1.82: Basaltkoloss und Glimmauge nehmen nur halben Schaden
        Mob& m = mobs[best];
        {   const MobInfo& ni = mobInfo(m.type); addDmgNum(m.x, m.y + ni.height * ni.scale + 0.2f, m.z, dmg); }  // ab 1.67 Schadenszahl
        stats.dmgDealt += std::min(dmg, std::max(0.f, m.hp));
        m.hp -= dmg;
        m.hurt = 0.35f;
        if (m.type != MOB_GHOST && m.type != MOB_JELLY) {  // ab 1.62 Blutpartikel
            const MobInfo& bi = mobInfo(m.type);
            spawnBlood(m.x, m.y + bi.height * bi.scale * 0.6f, m.z, 10);
        }
        m.panicT = (mobHunts(m.type) || m.type == MOB_GHOST || mobDefends(m.type) || sulfurMob(m.type)) ? 0.f : 5.f;  // ab 1.81 Wesen der Schwefeltiefe fliehen nicht  // Gruftschreiter greift weiter an, andere wehren sich, der Pinguin flieht
        if (calmMobs()) m.panicT = 5.f;  // friedlich (ab 1.48, ab 1.76 auch unsterblich): angreifen geht, aber getroffene Mobs fliehen nur und schlagen nie zurück
        if (mobDefends(m.type)) { m.aggroT = 30.f; m.burrowT = 0.f; }
        m.vy = 4.f;  // kleiner Rückstoß
        // ab 1.53: ein Schwert stößt doppelt so weit zurück (1,2 statt 0,6 Blöcke); in kleinen Schritten, damit nichts durch Wände rutscht
        const float kb = (swordHit ? 1.2f : 0.6f) * (melee && wearsAcc(ACC_FIST) ? ACC_FIST_KB : 1.f);  // ab 1.95 Kraftfaust
        auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
        const MobInfo& mi = mobInfo(m.type);
        const int ksteps = int(std::lround(kb / 0.2f));
        const float kx = d.x * kb / float(ksteps), kz = d.z * kb / float(ksteps);
        for (int k = 0; k < ksteps; ++k) {
            if (mobBlocked(solidF, m.x + kx, m.y + 0.05f, m.z + kz, mi.radius, mi.height)) break;
            m.x += kx; m.z += kz;
        }
        if (calmMobs() || (!mobHunts(m.type) && !mobDefends(m.type))) m.targetYaw = std::atan2(d.x, -d.z);  // vom Spieler weg
        sfx.playRec(REC_MOBHIT, 0.7f);  // ab 1.46: Trefferaufnahme für alle Tiere
        mpSendHit(m);  // ab 2.03 Mitspieler: der Gastgeber übernimmt den Treffer
        if (m.hp <= 0.f && m.type != MOB_GHOST) killMob(size_t(best));  // der Geist versinkt stattdessen (updateMobs)
        needsSave = true;
    }
    // Antippen trifft ein Tier, wenn es näher ist als der anvisierte Block (Reichweite 4)
    bool tryAttack() {
        const V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
        const RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
        float blockD = 1e9f;
        if (h.hit) { const float bx = h.x + 0.5f - e.x, by = h.y + 0.5f - e.y, bz = h.z + 0.5f - e.z; blockD = std::sqrt(bx * bx + by * by + bz * bz) - 0.5f; }
        int best = -1;
        float bt = 4.f;
        for (size_t i = 0; i < mobs.size(); ++i) {
            const float t = mobRayHit(mobs[i], e.x, e.y, e.z, d.x, d.y, d.z, 4.f);
            if (t >= 0.f && t < bt && t < blockD) { bt = t; best = int(i); }
        }
        // ab 2.04 Mehrspieler: andere Spieler lassen sich ebenfalls schlagen (wenn sie näher sind als Tier und Block)
        float pt = std::min(bt, blockD);
        const int peer = mpActive() ? mpPickPeer(e, d, pt) : -1;
        if (best < 0 && peer < 0) return false;
        if (clockT - lastAttackT < (wearsAcc(ACC_FIST) ? ACC_FIST_CD : 0.5f)) return true;  // höchstens ein Schlag alle 0,5 s (ab 1.95 mit Kraftfaust 0,45 s)
        lastAttackT = clockT;
        Mob* mp = peer < 0 ? &mobs[size_t(best)] : nullptr;
        Stack& held = inv.slots[selected];
        const bool swordHit = !held.empty() && isSword(held.type);  // vor der Abnutzung merken (das Schwert kann dabei zerbrechen)
        float dmg = 1.f;  // Faust: halbes Herz
        SwordInfo si; ToolInfo ti;
        if (!held.empty() && swordInfo(held.type, si)) {
            dmg = si.damage;
            const int pc = swordPoison(held.dmg);
            if (pc > 0 && mp) { mp->poisonLeft = 10.f * HP_SCALE; mp->poisonT = 0.f; held.dmg = withPoison(held.dmg, pc - 1); }  // bis zu 5 Herzen Gift
            const int w = swordWear(held.dmg) + 1;
            if (w >= si.maxDur) { held = Stack(); sfx.play(SM_STONE, SK_BREAK, 0.6f); }
            else held.dmg = uint16_t((held.dmg & 0xF000) | w);
        } else if (!held.empty() && toolInfo(held.type, ti)) {
            dmg = 2.f + float(std::min(ti.tier, 3)) * 0.5f;  // ab 1.37: Feueropal, Glasit, Frostium, Rubin wie Diamant
            if (held.dmg + 2 >= ti.maxDur) held = Stack(); else held.dmg = uint16_t(held.dmg + 2);
        }
        if (peer >= 0) {
            // Schaden wie bei einem Tier (Gemüsesuppe, Zornstein), Rüstung rechnet der Getroffene selbst; Rückstoß vom Schlagenden weg
            const float pd = dmg * soupBoost() * rageMul();
            mpHitPlayer(peer, pd, swordHit || wearsAcc(ACC_FIST));
            swingPh = 0.f;
            needsSave = true;
            return true;
        }
        hitMob(size_t(best), dmg, d, swordHit, true);
        swingPh = 0.f;
        needsSave = true;
        return true;
    }
    // ===== ab 1.61: Goldadler =====
    // Lebt auf den fliegenden Inseln: sitzt eine Weile auf einer Insel (Gras oder Baumkrone), fliegt dann langsam mit Flügelschlag
    // und Gleitphasen zu einer anderen Insel in der Nähe. Greift nur an, wenn man ihn angreift (2 HP), lässt 0-1 Feder fallen.
    static constexpr float EAGLE_CRUISE = float(wgen::ISLAND_TOP + 9);  // Reiseflughöhe über den Inseln
    // Landeplatz auf einer Insel: oberster fester Block (auch Laub) an einer zufälligen Stelle nahe der Mitte
    bool eagleSpot(const wgen::Gen::Island& is, float& x, float& y, float& z) {
        for (int tries = 0; tries < 6; ++tries) {
            const float a = mrnd() * 6.2831853f, r = float(is.R) * 0.55f * mrnd();
            const int wx = (int)std::floor(float(is.x) + std::cos(a) * r), wz = (int)std::floor(float(is.z) + std::sin(a) * r);
            if (!world.loaded(wx, wz)) continue;
            for (int yy = CY - 2; yy > wgen::ISLAND_LOW - 6; --yy) {
                const uint8_t b = world.get(wx, yy, wz);
                if (b == AIR || isCrossPlant(b)) continue;
                auto freeC = [&](int fy) { const uint8_t c = world.get(wx, fy, wz); return c == AIR || isCrossPlant(c); };  // Wildgras (ab 1.62) stört nicht
                if (isLiquid(b) || !freeC(yy + 1) || !freeC(yy + 2)) break;
                x = wx + 0.5f; y = float(yy + 1); z = wz + 0.5f;
                return true;
            }
        }
        return false;
    }
    void eaglePickTarget(Mob& m) {  // nächstes Ziel: eine andere Insel in der Nähe (sonst dieselbe, an anderer Stelle)
        std::vector<wgen::Gen::Island> isl;
        world.islandsNear(m.x - 150.0, m.z - 150.0, m.x + 150.0, m.z + 150.0, isl);
        std::vector<const wgen::Gen::Island*> other;
        const wgen::Gen::Island* here = nullptr;
        for (const auto& is : isl) {
            const float d = std::hypot(float(is.x) - m.x, float(is.z) - m.z);
            if (d < float(is.R) + 4.f) here = &is;
            else if (std::hypot(float(is.x) - pos.x, float(is.z) - pos.z) < 140.f) other.push_back(&is);  // ab 1.63: nur Inseln, die nah genug am Spieler liegen (weiter weg würde der Adler nicht mehr bewegt)
        }
        for (int k = 0; k < 4; ++k) {
            const wgen::Gen::Island* t = !other.empty() && (here == nullptr || mrnd() < 0.8f) ? other[size_t(mrnd() * float(other.size())) % other.size()] : here;
            if (!t) break;
            if (eagleSpot(*t, m.tx, m.ty, m.tz)) { m.mode = 1; m.modeT = 0.f; return; }
        }
        // kein Landeplatz geladen: eine Runde in der Nähe drehen
        const float a = mrnd() * 6.2831853f;
        m.tx = m.x + std::cos(a) * 30.f; m.tz = m.z + std::sin(a) * 30.f; m.ty = -1.f;
        m.mode = 1; m.modeT = 0.f;
    }
    void updateEagle(Mob& m, float dt, const bool ratProof) {
        const float PI = 3.14159265f;
        auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
        const MobInfo& mi = mobInfo(m.type);
        m.hurt = std::max(0.f, m.hurt - dt);
        m.aggroT = std::max(0.f, m.aggroT - dt);
        m.attackCD = std::max(0.f, m.attackCD - dt);
        m.panicT = std::max(0.f, m.panicT - dt);
        if (m.flapPh == 0.f) m.flapPh = float(m.rng % 628) * 0.01f + 0.01f;
        if (m.aggroT > 0.f && !calmMobs() && !dead) m.mode = 2;
        else if (m.mode == 2) eaglePickTarget(m);
        float goalX = m.tx, goalY = m.ty, goalZ = m.tz, speed = mi.speed;
        if (m.mode == 0) {  // sitzt: Flügel angelegt, schaut sich ab und zu um
            m.fold = 1.f; m.flapAmp = 0.f; m.pitch += (-0.12f - m.pitch) * std::min(1.f, dt * 4.f);
            m.speed = 0.f;
            if (!mobBlocked(solidF, m.x, m.y - 0.1f, m.z, 0.2f, 0.1f)) { eaglePickTarget(m); return; }  // kein Halt (z. B. Block weg)
            m.modeT -= dt;
            if (m.rnd() < dt * 0.25f) m.yaw += (m.rnd() - 0.5f) * 1.6f;
            if (m.panicT > 0.f || m.modeT <= 0.f) eaglePickTarget(m);
            return;
        }
        if (m.mode == 2) {  // Angriff: zum Kopf des Spielers fliegen, im Vorbeiflug hacken
            goalX = pos.x; goalY = pos.y + 1.0f; goalZ = pos.z; speed = 5.5f;
        }
        const float dx = goalX - m.x, dz = goalZ - m.z, hd = std::sqrt(dx * dx + dz * dz);
        // Höhe: in der Reiseflughöhe fliegen, erst kurz vor dem Ziel hinunter (beim Angriff direkt auf den Spieler zu)
        float wantY;
        if (m.mode == 2) wantY = goalY;
        else if (goalY < 0.f) wantY = EAGLE_CRUISE;
        else wantY = hd < 7.f ? goalY : std::max(goalY + 2.f, std::min(EAGLE_CRUISE, m.y + 4.f));
        const float wantYaw = std::atan2(dx, -dz);
        float dyaw = wantYaw - m.yaw;
        while (dyaw > PI) dyaw -= 2 * PI;
        while (dyaw < -PI) dyaw += 2 * PI;
        m.yaw += std::max(-1.6f * dt, std::min(1.6f * dt, dyaw));  // weite, ruhige Kurven
        const float slow = m.mode == 2 ? 1.f : std::min(1.f, 0.35f + hd / 8.f);
        m.speed += (speed * slow * (std::fabs(dyaw) > 1.2f ? 0.6f : 1.f) - m.speed) * std::min(1.f, dt * 2.f);
        float vy = std::max(-2.5f, std::min(2.5f, (wantY - m.y) * 1.2f));
        float nx = m.x + std::sin(m.yaw) * m.speed * dt, nz = m.z - std::cos(m.yaw) * m.speed * dt, ny = m.y + vy * dt;
        if (mobBlocked(solidF, nx, ny, nz, 0.35f, 0.9f)) {  // Hindernis: steigen statt hindurch
            ny = m.y + 3.f * dt; nx = m.x + (nx - m.x) * 0.3f; nz = m.z + (nz - m.z) * 0.3f;
            if (mobBlocked(solidF, nx, ny, nz, 0.35f, 0.9f)) { nx = m.x; nz = m.z; if (mobBlocked(solidF, m.x, ny, m.z, 0.35f, 0.9f)) ny = m.y; }
        }
        if (nx == m.x && nz == m.z && ny == m.y) {  // ab 1.62: festgeklemmt (z. B. unter einer Baumkrone): seitlich, abwärts oder zurück ausweichen
            const float st = std::max(0.05f, 2.f * dt);
            bool moved = false;
            for (int dyi = 0; dyi < 3 && !moved; ++dyi) {
                const float ey = dyi == 0 ? 0.f : (dyi == 1 ? -st : st);
                for (int k = 0; k < 8 && !moved; ++k) {
                    const float a = m.yaw + float((k + 1) / 2) * (k % 2 ? 0.785f : -0.785f) + (k == 7 ? 3.14159265f : 0.f);
                    const float ex = m.x + std::sin(a) * st, ez = m.z - std::cos(a) * st;
                    if (!mobBlocked(solidF, ex, m.y + ey, ez, 0.35f, 0.9f)) { nx = ex; ny = m.y + ey; nz = ez; m.yaw = a; moved = true; }
                }
            }
        }
        m.x = nx; m.y = std::min(float(CY) - 2.f, ny); m.z = nz;
        // Aussehen: Flügel ausgebreitet, Körper waagerecht; abwechselnd schlagen (steigen, beschleunigen) und gleiten
        m.fold = 0.f;
        m.glideT -= dt;
        if (m.glideT <= -3.f) m.glideT = 2.f + 2.f * m.rnd();
        const bool flapping = m.glideT <= 0.f || vy > 0.6f || m.mode == 2 || m.speed < 2.f;
        m.flapAmp += ((flapping ? 0.55f : 0.f) - m.flapAmp) * std::min(1.f, dt * 3.f);
        m.pitch += ((-1.35f + std::max(-0.25f, std::min(0.25f, vy * 0.10f))) - m.pitch) * std::min(1.f, dt * 3.f);
        m.phase += dt;
        if (m.mode == 2) {
            const float pdx = pos.x - m.x, pdz = pos.z - m.z, pdy = pos.y + 1.0f - m.y;
            if (pdx * pdx + pdz * pdz < 1.6f * 1.6f && std::fabs(pdy) < 1.6f && m.attackCD <= 0.f) {
                m.attackCD = 1.5f;
                if (!ratProof) { const float hp0 = hp; hurt(4.f, false, causeMob(m.type)); thornsBack(m, hp0); if (hp < hp0) knockFrom(m.x, m.z, knockFor(4.f), 3.5f); }  // 2 HP, ab 1.91 mit Rückstoß
                else sfx.play(SM_STONE, SK_HIT, 0.4f);
            }
            return;
        }
        // Landen: nah genug am Landeplatz
        // ab 1.62: auch, wenn er knapp darüber kreist (Äste daneben verhindern sonst das letzte Stück Sinkflug)
        if (m.ty >= 0.f && ((hd < 0.6f && std::fabs(m.y - m.ty) < 0.6f) || (hd < 1.0f && m.y > m.ty - 0.6f && m.y - m.ty < 2.6f && m.modeT > 4.f))) {
            m.x = m.tx; m.y = m.ty; m.z = m.tz;
            m.mode = 0; m.modeT = 8.f + 14.f * m.rnd(); m.speed = 0.f;
        } else if (m.ty < 0.f && hd < 3.f) eaglePickTarget(m);
        m.modeT += dt;
        if (m.modeT > 90.f) eaglePickTarget(m);  // nach anderthalb Minuten ohne Landung ein neues Ziel
    }
    // ===== ab 1.62: Qualle =====
    bool jellyWater(int x, int y, int z) const { return world.get(x, y, z) == WATER; }
    bool jellyFits(float x, float y, float z) const {  // Schirm und Tentakel ganz im Wasser
        const int ix = (int)std::floor(x), iz = (int)std::floor(z);
        return jellyWater(ix, (int)std::floor(y + 0.05f), iz) && jellyWater(ix, (int)std::floor(y + 0.9f), iz);
    }
    void updateJelly(Mob& m, float dt) {
        m.hurt = std::max(0.f, m.hurt - dt);
        m.pulse += dt * 0.42f;  // ein Schwimmstoß etwa alle 2,4 s
        if (m.pulse >= 1.f) m.pulse -= 1.f;
        const float k = std::sin(m.pulse * 6.2831853f), push = std::max(0.f, k);
        if (!jellyFits(m.x, m.y, m.z)) {  // auf dem Trockenen (Wasser weg): fällt hinunter und vertrocknet langsam
            const float ny = m.y - 3.f * dt;
            if (!mobSolid((int)std::floor(m.x), (int)std::floor(ny), (int)std::floor(m.z))) m.y = ny;
            m.hp -= dt * 0.5f * HP_SCALE;
            m.speed = 0.f;
            return;
        }
        m.idleT -= dt;
        if (m.idleT <= 0.f || m.ty <= 0.f) {  // ab 1.70: neue Richtung und eine neue Zieltiefe irgendwo in der Wassersäule
            m.idleT = 4.f + 6.f * m.rnd(); m.targetYaw = m.rnd() * 6.2831853f; m.tx = (m.rnd() - 0.5f);
            const int ix = (int)std::floor(m.x), iz = (int)std::floor(m.z), iy = (int)std::floor(m.y + 0.5f);
            int lo = iy, hi = iy;
            while (lo > 1 && iy - lo < 40 && jellyWater(ix, lo - 1, iz)) --lo;
            while (hi < CY - 2 && hi - iy < 40 && jellyWater(ix, hi + 1, iz)) ++hi;
            const float bot = float(lo) + 0.1f, top = float(hi) - 0.95f;  // Schirm bleibt unter der Oberfläche
            m.ty = top > bot ? bot + (top - bot) * m.rnd() : bot;
        }
        float dy = m.yaw - m.targetYaw;  // langsam in die neue Richtung drehen
        while (dy > 3.14159265f) dy -= 6.2831853f;
        while (dy < -3.14159265f) dy += 6.2831853f;
        m.yaw -= dy * std::min(1.f, dt * 0.6f);
        const float sp = 0.12f + 0.45f * push;  // Stoß: etwas schneller, dazwischen gleitet sie nur
        m.speed = sp;
        const float vx = std::sin(m.yaw) * sp, vz = -std::cos(m.yaw) * sp;
        // ab 1.70 schwimmt sie in allen Tiefen umher: sie steuert eine Zieltiefe an (beim Stoß nach oben, dazwischen leicht sinkend)
        const float steer = std::max(-0.35f, std::min(0.35f, (m.ty - m.y) * 0.6f));
        const float vy = steer + 0.22f * (push - 0.32f) + m.vy * 0.25f;
        m.vy *= std::max(0.f, 1.f - dt * 3.f);
        const float nx = m.x + vx * dt, nz = m.z + vz * dt, ny = m.y + vy * dt;
        if (jellyFits(nx, m.y, m.z)) m.x = nx; else { m.targetYaw = m.yaw + 3.14159265f; m.idleT = 3.f; }
        if (jellyFits(m.x, m.y, nz)) m.z = nz; else { m.targetYaw = m.yaw + 3.14159265f; m.idleT = 3.f; }
        if (jellyFits(m.x, ny, m.z)) m.y = ny; else m.ty = -1.f;  // oben oder unten angestoßen: neue Zieltiefe
        m.phase += dt;
    }
    // Ein See oder Fluss (kein offenes Meer): in mindestens 5 von 8 Richtungen liegt binnen 64 Blöcken Ufer (1.62: 6 von 8 binnen 32,
    // das schloss die meisten größeren Seen aus)
    bool lakeOrRiver(int x, int y, int z) const {
        static const int D[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
        int shore = 0;
        for (const auto& d : D) {
            for (int s = 1; s <= 64; ++s) {
                const int qx = x + d[0] * s, qz = z + d[1] * s;
                if (!world.loaded(qx, qz)) break;  // unbekannt zählt nicht als Ufer
                if (!jellyWater(qx, y, qz)) { ++shore; break; }
            }
        }
        return shore >= 5;
    }
    float jellySpawnT = 0.f;
    // ===== ab 1.90: Orca =====
    // Lebt im Ozean (eigenes Biom, tiefes Wasser). Schwimmt in allen Tiefen umher und taucht ab und zu auf. Er ist friedlich, bis
    // man ihn trifft: dann verfolgt er den Spieler eine halbe Minute lang im Wasser und beißt (3 Herzen). An Land kann er nicht.
    static constexpr float ORCA_HP = 50.f * HP_SCALE;  // 25 Herzen
    static constexpr float ORCA_BITE = 6.f;            // alte Einheiten: 60 HP, 3 Herzen
    float orcaSpawnT = 0.f;
    bool orcaWater(int x, int y, int z) const { return world.get(x, y, z) == WATER; }
    bool orcaFits(float x, float y, float z, float yaw) const {  // Rumpf und Kopf ganz im Wasser
        const float fx = x + std::sin(yaw) * 1.6f, fz = z - std::cos(yaw) * 1.6f;   // Kopf vorn (Modell: -z, vorwärts = (sin, -cos) wie bei allen Tieren)
        const float bx = x - std::sin(yaw) * 1.4f, bz = z + std::cos(yaw) * 1.4f;   // Schwanz
        for (float yy : {y + 0.1f, y + 0.8f})
            if (!orcaWater((int)std::floor(x), (int)std::floor(yy), (int)std::floor(z)) ||
                !orcaWater((int)std::floor(fx), (int)std::floor(yy), (int)std::floor(fz)) ||
                !orcaWater((int)std::floor(bx), (int)std::floor(yy), (int)std::floor(bz))) return false;
        return true;
    }
    // ab 1.94 ruft der Orca ab und zu leise; ab 1.95 öfter (alle 10 bis 24 s, vorher 25 bis 55 s)
    void updateOrcaCall(Mob& m, float dt) {
        m.callT -= dt;
        if (m.callT <= 0.f) { m.callT = 10.f + 14.f * mrnd(); mobSound(m, 0); }
    }
    void updateOrca(Mob& m, float dt) {
        updateOrcaCall(m, dt);
        m.hurt = std::max(0.f, m.hurt - dt);
        m.attackCD = std::max(0.f, m.attackCD - dt);
        m.aggroT = std::max(0.f, m.aggroT - dt);
        m.phase += dt;
        if (!orcaFits(m.x, m.y, m.z, m.yaw) && !orcaWater((int)std::floor(m.x), (int)std::floor(m.y + 0.4f), (int)std::floor(m.z))) {
            // auf dem Trockenen: fällt und verliert langsam Leben
            const float ny = m.y - 4.f * dt;
            if (!mobSolid((int)std::floor(m.x), (int)std::floor(ny), (int)std::floor(m.z))) m.y = ny;
            m.hp -= dt * 2.f * HP_SCALE;
            m.speed = 0.f;
            return;
        }
        const int ix = (int)std::floor(m.x), iz = (int)std::floor(m.z), iy = (int)std::floor(m.y + 0.4f);
        int lo = iy, hi = iy;
        while (lo > 1 && iy - lo < 60 && orcaWater(ix, lo - 1, iz)) --lo;
        while (hi < CY - 2 && hi - iy < 60 && orcaWater(ix, hi + 1, iz)) ++hi;
        const float bot = float(lo) + 0.3f, top = float(hi) - 0.55f;  // ganz oben schaut der Rücken mit der Flosse heraus
        const bool angry = m.aggroT > 0.f && !dead && !calmMobs();
        const float pdx = pos.x - m.x, pdz = pos.z - m.z, pdy = pos.y + 0.6f - (m.y + 0.45f);
        const float pd = std::sqrt(pdx * pdx + pdz * pdz);
        float sp;
        if (angry && pd < 32.f) {  // verfolgen: auf den Spieler zu, in seiner Höhe (soweit Wasser da ist)
            m.targetYaw = std::atan2(pdx, -pdz);
            m.ty = std::max(bot, std::min(top, pos.y + 0.2f));
            sp = 4.6f;
            // Biss: Kopf nah am Spieler
            const float hx = m.x + std::sin(m.yaw) * 1.7f, hz = m.z - std::cos(m.yaw) * 1.7f;
            const float bdx = pos.x - hx, bdz = pos.z - hz;
            if (bdx * bdx + bdz * bdz < 1.5f * 1.5f && std::fabs(pdy) < 1.6f && m.attackCD <= 0.f) {
                m.attackCD = 1.4f;
                { const float hp0 = hp; hurt(ORCA_BITE, false, causeMob(MOB_ORCA)); thornsBack(m, hp0); }
                knockFrom(m.x, m.z, 9.f, 2.f);  // stößt den Spieler weg
            }
        } else {
            m.idleT -= dt;
            if (m.idleT <= 0.f || m.ty <= 0.f) {  // neue Richtung und Tiefe; manchmal zum Atmen an die Oberfläche
                m.idleT = 5.f + 8.f * m.rnd();
                m.targetYaw = m.yaw + (m.rnd() - 0.5f) * 2.6f;
                m.ty = m.rnd() < 0.3f ? top : bot + (top - bot) * m.rnd();
            }
            sp = 2.4f;
        }
        float dy = m.yaw - m.targetYaw;
        while (dy > 3.14159265f) dy -= 6.2831853f;
        while (dy < -3.14159265f) dy += 6.2831853f;
        m.yaw -= dy * std::min(1.f, dt * (angry ? 2.5f : 0.8f));
        m.speed += (sp - m.speed) * std::min(1.f, dt * 1.5f);
        // vorwärts: Kopf zeigt nach -z des Modells, also in Richtung (sin, -cos) wie beim Biss
        const float vx = std::sin(m.yaw) * m.speed, vz = -std::cos(m.yaw) * m.speed;
        const float vy = std::max(-1.6f, std::min(1.6f, (m.ty - m.y) * 0.9f));
        m.pitch += (std::max(-0.45f, std::min(0.45f, vy * 0.28f)) - m.pitch) * std::min(1.f, dt * 3.f);
        const float nx = m.x + vx * dt, nz = m.z + vz * dt, ny = m.y + vy * dt;
        bool blocked = false;
        if (orcaFits(nx, m.y, m.z, m.yaw)) m.x = nx; else blocked = true;
        if (orcaFits(m.x, m.y, nz, m.yaw)) m.z = nz; else blocked = true;
        if (orcaFits(m.x, ny, m.z, m.yaw)) m.y = ny; else m.ty = -1.f;
        if (blocked && !angry) { m.targetYaw = m.yaw + 3.14159265f * (0.6f + 0.6f * m.rnd()); m.idleT = 4.f; }
    }
    // Erscheinen: höchstens 2 in der Nähe, nur im Ozean, 20 bis 56 Blöcke vom Spieler.
    // ab 1.92 genügt Wasser ab ORCA_MIN_DEPTH Blöcken Tiefe (vorher 8: in flachen Ozeanen erschien kaum einer), mehr Versuche,
    // und solange keiner in der Nähe ist, wird alle 3 statt alle 8 Sekunden gesucht
    static constexpr int ORCA_MIN_DEPTH = 5;
    void spawnOrcas(float dt) {
        orcaSpawnT += dt;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_ORCA && std::fabs(m.x - pos.x) < 96.f && std::fabs(m.z - pos.z) < 96.f) ++near;
        if (orcaSpawnT < (near == 0 ? 3.f : 8.f)) return;
        orcaSpawnT = 0.f;
        if (dead || mobs.size() >= 300) return;
        if (near >= 2) return;
        for (int tries = 0; tries < 28; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 20.f + 36.f * mrnd();
            const int x = (int)std::floor(pos.x + std::cos(a) * r), z = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(x, z)) continue;
            const Chunk* ch = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
            if (!ch || ch->biome[(z - ch->cz * CZ) * CX + (x - ch->cx * CX)] != wgen::OCEAN) continue;
            int topW = -1;
            for (int y = CY - 2; y > 2; --y) { const uint8_t b = world.get(x, y, z); if (b == WATER) { topW = y; break; } if (b != AIR) break; }
            if (topW < 0) continue;
            int floorY = topW;
            while (floorY > 1 && orcaWater(x, floorY - 1, z)) --floorY;
            if (topW - floorY < ORCA_MIN_DEPTH) continue;
            Mob m;
            m.type = MOB_ORCA;
            m.hp = ORCA_HP;
            m.x = x + 0.5f; m.z = z + 0.5f;
            m.y = float(floorY) + 1.2f + float(std::max(0, topW - floorY - 3)) * mrnd();
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.idleT = 2.f + 4.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            if (!orcaFits(m.x, m.y, m.z, m.yaw)) continue;
            mobs.push_back(m);
            return;
        }
    }
    // ===== ab 1.75 Spinnenhöhle und Pilzhöhle =====
    static constexpr float SPIDER_HP = 3.f * 2.f * HP_SCALE;   // 3 Herzen: schnell besiegt
    static constexpr float QUEEN_HP = 40.f * 2.f * HP_SCALE;   // 40 Herzen: ein Boss
    static int64_t nestKey(int x, int z) { return (int64_t(x) << 32) ^ int64_t(uint32_t(z)); }
    void spawnSpiderAt(float x, float y, float z, bool queen) {
        if (mobs.size() >= 300) return;
        Mob m;
        m.type = queen ? MOB_QUEEN : MOB_SPIDER;
        m.hp = queen ? QUEEN_HP : SPIDER_HP;
        m.x = x; m.y = y; m.z = z;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 0.5f + mrnd();
        m.callT = 2.f + 4.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
    }
    float caveFeatT = 0.f, spiderSpawnT = 0.f;
    int bossIdx = -1;  // Spinnenkönigin, deren Lebensleiste oben steht (-1 = keine)
    // ----- ab 1.79 Funken über Lavaseen, Sporen in der Pilzhöhle -----
    float sporeAcc = 0.f, sporeHallT = 0.f;
    cavefeat::Feature sporeHall;
    bool inSporeHall = false;
    int ambientSparks = 0, ambientSpores = 0;  // (für Tests: bisher erzeugt)
    void updateAmbientParticles(float dt) {
        if (dead) return;
        const int px = (int)std::floor(pos.x), py = (int)std::floor(pos.y), pz = (int)std::floor(pos.z);
        const float invN = 1.f / ATLAS_N;
        {   // Funken: je Bild ein paar zufällige Spalten in der Nähe prüfen (Stichprobe statt großer Suche); je mehr Lava ringsum,
            // desto mehr Funken (höchstens etwa 30 je Sekunde)
            const int probes = lowPerf ? 2 : 4;
            const int tile = tileFor(LAVA, 2);
            for (int k = 0; k < probes; ++k) {
                const float a = frand() * 6.2831853f, d = 18.f * std::sqrt(frand());
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                const Chunk* c = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
                if (!c || c->lavaTop < 0) continue;
                const int lx = x - c->cx * CX, lz = z - c->cz * CZ;
                const int y1 = std::min(c->lavaTop, py + 10), y0 = std::max(1, py - 20);
                int hit = -1;
                for (int y = y1; y >= y0; --y) if (isLava(c->get(lx, y, lz))) { if (c->get(lx, y + 1, lz) == AIR) hit = y; break; }
                if (hit < 0 || frand() > dt * 30.f / float(probes) * 1.6f) continue;
                Particle q;
                q.p = {x + frand(), hit + 0.95f, z + frand()};
                q.v = {(frand() - 0.5f) * 0.5f, 0.6f + 1.2f * frand(), (frand() - 0.5f) * 0.5f};
                q.life = 1.2f + 1.8f * frand();
                q.size = 0.035f + 0.035f * frand();
                q.u0 = ((tile % ATLAS_N) + (1 + int(frand() * 1.99f)) * 0.25f + 0.005f) * invN;
                q.v0 = ((tile / ATLAS_N) + (1 + int(frand() * 1.99f)) * 0.25f + 0.005f) * invN;
                q.lt = 0.05f; q.tl = 0.f; q.grav = -0.25f;  // leuchtet über die Leuchtmaske (Lava), nicht über das Licht
                particles.push_back(q);
                ++ambientSparks;
            }
        }
        (void)px; (void)pz;
        sporeHallT -= dt;
        if (sporeHallT <= 0.f) {  // liegt der Spieler in einer Pilzhöhle?
            sporeHallT = 1.f;
            inSporeHall = false;
            world.caveFeaturesNear(px - 40, pz - 40, px + 40, pz + 40, [&](const cavefeat::Feature& f) {
                if (f.kind == cavefeat::MUSHROOM && cavefeat::ellipse(f, px, pz) < 1.3f && pos.y > f.floorY - 4 && pos.y < f.floorY + f.hy + 4) { sporeHall = f; inSporeHall = true; }
            });
        }
        if (inSporeHall) {  // Sporen: schweben langsam, leuchten violett
            sporeAcc += dt * (lowPerf ? 6.f : 20.f);
            const int tile = TILE_SPORE;
            while (sporeAcc >= 1.f) {
                sporeAcc -= 1.f;
                const float a = frand() * 6.2831853f, d = 1.5f + 11.f * frand();
                const float x = pos.x + std::cos(a) * d, z = pos.z + std::sin(a) * d, y = pos.y + (frand() - 0.3f) * 7.f;
                if (world.get((int)std::floor(x), (int)std::floor(y), (int)std::floor(z)) != AIR) continue;
                if (fireflies.size() > 90) break;
                Firefly q;
                q.p = {x, y, z};
                q.v = {(frand() - 0.5f) * 0.35f, 0.05f + 0.15f * frand(), (frand() - 0.5f) * 0.35f};
                q.life = 3.5f + 3.5f * frand();
                q.ph = frand() * 6.28f; q.w = 0.8f + 0.6f * frand(); q.spore = true;
                fireflies.push_back(q);
                ++ambientSpores;
            }
        }
        if (particles.size() > 700) particles.erase(particles.begin(), particles.end() - 700);
    }
    // ----- ab 1.79 Tiere der Umgebung (nur Deko, ohne KI und Kollision, aus flachen Flächen) -----
    // Schmetterlinge am Tag über Gras in Wald, Sonnenheide, Rubin- und Azurwald; Glühwürmchen nachts in den Wäldern;
    // ab und zu ein Vogelschwarm knapp unter den Wolken
    struct Butterfly { V3 p, anchor, target; float yaw = 0, ph = 0, retarget = 0; int col = 0; };
    struct Firefly { V3 p, v; float ph = 0, w = 1, life = 0; bool spore = false; uint8_t kind = 0; };  // spore: Spore der Pilzhöhle (leuchtet ruhig); kind 2 (ab 1.81): Nebelschwade über dem Sud
    struct Bird { V3 p; float ph = 0; };
    struct Flock { std::vector<Bird> birds; V3 dir; float speed = 9.f, travelled = 0.f, length = 260.f; };
    std::vector<Butterfly> butterflies;
    // ab 1.84 Libellen (schwirren über dem Wasser, stehen kurz in der Luft); die Grillen sind ab 1.89 entfernt
    struct Dragonfly { V3 p, anchor, target; float yaw = 0, ph = 0, wait = 0; };
    std::vector<Dragonfly> dragonflies;
    // ab 1.94 Fischschwärme im Ozean: kleine flache Fische (zum Betrachter gedrehte Flächen), die gemeinsam umherziehen; nur Deko
    struct Fish { V3 off; float ph = 0; };
    struct FishSchool { V3 c, anchor, target, dir{1.f, 0.f, 0.f}; float speed = 1.5f, retarget = 0.f; int kind = 0; std::vector<Fish> fish; };
    std::vector<FishSchool> fishSchools;
    bool fishWater(const V3& p) const { return world.get((int)std::floor(p.x), (int)std::floor(p.y), (int)std::floor(p.z)) == WATER; }
    void updateFish(float dt, bool spawnTick) {
        auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
        if (spawnTick) {
            fishSchools.erase(std::remove_if(fishSchools.begin(), fishSchools.end(), [&](const FishSchool& s) { return far(s.c, 44.f) || !fishWater(s.c); }), fishSchools.end());
            const size_t maxS = lowPerf ? 3 : 7;
            // ab 1.98 in allen Gewässern (vorher nur im Ozean): Seen und Flüsse ab drei Blöcken Tiefe, wenn das Wasser auch ein Stück
            // daneben noch da ist (keine Pfützen); im Ozean wie bisher ab fünf Blöcken
            for (int tries = 0; tries < 3 && !dead && fishSchools.size() < maxS && !inSulfurNow(); ++tries) {
                const float a = frand() * 6.2831853f, d = 8.f + 26.f * frand();
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                if (world.loaded(x, z)) {
                    const int ground = world.surfaceHeight(x, z);  // Grund unter dem Wasser
                    int top = ground + 1;
                    while (top < CY - 2 && world.get(x, top + 1, z) == WATER) ++top;
                    const bool ocean = world.biomeAt(x, z) == wgen::OCEAN;
                    const int depth = top - ground;
                    bool wide = true;
                    for (int k = 0; k < 4 && wide; ++k) wide = world.get(x + (k == 0 ? 3 : k == 1 ? -3 : 0), top, z + (k == 2 ? 3 : k == 3 ? -3 : 0)) == WATER;
                    if (world.get(x, top, z) == WATER && depth >= (ocean ? 5 : 3) && wide) {
                        FishSchool s;
                        s.kind = int(frand() * 2.99f);
                        s.anchor = {x + 0.5f, float(ground) + 1.5f + frand() * float(depth - 2), z + 0.5f};
                        s.c = s.anchor; s.target = s.anchor;
                        s.speed = 1.2f + 1.2f * frand();
                        const int n = 6 + int(frand() * 9.f);
                        for (int i = 0; i < n; ++i) {
                            Fish f;
                            f.off = {(frand() - 0.5f) * 2.4f, (frand() - 0.5f) * 0.9f, (frand() - 0.5f) * 2.4f};
                            f.ph = frand() * 6.28f;
                            s.fish.push_back(f);
                        }
                        fishSchools.push_back(std::move(s));
                    }
                }
            }
        }
        for (auto& s : fishSchools) {  // der Schwarm zieht zu immer neuen Zielen um seinen Platz, alle drehen gemeinsam
            s.retarget -= dt;
            V3 dd = s.target - s.c;
            float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
            if (s.retarget <= 0.f || len < 0.5f) {
                s.retarget = 3.f + 4.f * frand();
                for (int k = 0; k < 6; ++k) {
                    const V3 t = s.anchor + V3{(frand() - 0.5f) * 18.f, (frand() - 0.5f) * 3.f, (frand() - 0.5f) * 18.f};
                    if (fishWater(t)) { s.target = t; break; }
                }
                continue;
            }
            const V3 want = dd * (1.f / len);
            s.dir = s.dir + (want - s.dir) * std::min(1.f, dt * 1.8f);
            const float dl = std::sqrt(s.dir.x * s.dir.x + s.dir.y * s.dir.y + s.dir.z * s.dir.z);
            if (dl > 1e-3f) s.dir = s.dir * (1.f / dl);
            const V3 np = s.c + s.dir * (s.speed * dt);
            if (fishWater(np)) s.c = np; else { s.target = s.anchor; s.retarget = 0.5f; }
        }
    }
    void buildFish(const V3& sR, const V3& uU) {
        const float t = float(clockT), invN = 1.f / ATLAS_N, e = 0.03f;
        for (const auto& s : fishSchools) {
            const int tile = TILE_FISH0 + s.kind;
            const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
            const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
            // Blickrichtung: schwimmt der Schwarm auf dem Bild nach links, wird das Bild gespiegelt
            const bool left = dot(s.dir, sR) < 0.f;
            const float ua = left ? u1 : u0, ub = left ? u0 : u1;
            float lt, tl, bl; approxLight(s.c.x, s.c.y, s.c.z, lt, tl, bl);  // ab 1.96 einmal je Schwarm (vorher je Fisch)
            for (const auto& f : s.fish) {
                const V3 p = s.c + f.off + V3{0.f, std::sin(t * 1.7f + f.ph) * 0.12f, 0.f} + s.dir * (std::sin(t * 2.3f + f.ph) * 0.15f);
                if (!fishWater(p)) continue;
                const float sz = 0.2f, wig = 1.f + 0.08f * std::sin(t * 12.f + f.ph);  // Schwanzschlag: leichtes Strecken
                const V3 a = sR * (sz * wig), b = uU * sz;
                const V3 c0 = p - a - b, c1 = p + a - b, c2 = p + a + b, c3 = p - a + b;
                Vertex q0{c0.x, c0.y, c0.z, ua, v1, lt, tl, lt}, q1{c1.x, c1.y, c1.z, ub, v1, lt, tl, lt},
                       q2{c2.x, c2.y, c2.z, ub, v0, lt, tl, lt}, q3{c3.x, c3.y, c3.z, ua, v0, lt, tl, lt};
                critterV.insert(critterV.end(), {q0, q1, q2, q0, q2, q3});
            }
        }
    }
    // ab 1.95 Flieger aus Flächen (wie Schmetterlinge): Fledermäuse im Schwefelbruch (flattern unruhig umher, grellgrüne Augen) und Möwen über dem
    // Ozean (kreisen gleitend, schlagen ab und zu mit den Flügeln). Nur Deko, wie Fische und Libellen.
    struct Flyer { V3 p, c, target, v; float ph = 0.f, retarget = 0.f, r = 8.f, ang = 0.f, angV = 0.4f, flapT = 0.f, alt = 0.f; int kind = 0; };
    std::vector<Flyer> flyers;
    static constexpr int FLY_BAT = 0, FLY_GULL = 1;
    bool flyFree(const V3& p) const {
        const uint8_t b = world.get((int)std::floor(p.x), (int)std::floor(p.y), (int)std::floor(p.z));
        return b == AIR || isCrossPlant(b);
    }
    // Wasseroberfläche (oberster Wasserblock) über dem Grund an x/z, -1 wenn dort kein Wasser ist
    int seaTop(int x, int z) const {
        const int g = world.surfaceHeight(x, z);
        int y = g + 1;
        if (world.get(x, y, z) != WATER) return -1;
        while (y < CY - 2 && world.get(x, y + 1, z) == WATER) ++y;
        return y;
    }
    void updateFlyers(float dt, bool spawnTick) {
        const bool sulfurHere = inSulfurNow();
        const float day = daynight::daylightAt(worldTime);
        const bool oceanHere = !sulfurHere && world.biomeAt((int)std::floor(pos.x), (int)std::floor(pos.z)) == wgen::OCEAN;
        auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
        if (spawnTick) {
            flyers.erase(std::remove_if(flyers.begin(), flyers.end(), [&](const Flyer& f) {
                if (f.kind == FLY_BAT) return !sulfurHere || far(f.p, 36.f);
                return sulfurHere || far(f.p, 70.f) || day < 0.2f;
            }), flyers.end());
            int bats = 0, gulls = 0;
            for (const Flyer& f : flyers) (f.kind == FLY_BAT ? bats : gulls)++;
            if (!dead && sulfurHere && bats < (lowPerf ? 3 : 7)) {  // Fledermaus: irgendwo in der Luft in der Nähe
                const float a = frand() * 6.2831853f, d = 6.f + 18.f * frand();
                const V3 p{pos.x + std::cos(a) * d, pos.y + 1.f + (frand() - 0.3f) * 10.f, pos.z + std::sin(a) * d};
                if (world.loaded((int)std::floor(p.x), (int)std::floor(p.z)) && flyFree(p) && flyFree(p + V3{0.f, 1.f, 0.f}) && flyFree(p + V3{0.f, -1.f, 0.f})) {
                    Flyer f; f.kind = FLY_BAT; f.p = p; f.c = p; f.target = p; f.ph = frand() * 6.28f;
                    flyers.push_back(f);
                }
            }
            if (!dead && oceanHere && day >= 0.2f && gulls < (lowPerf ? 2 : 5)) {  // Möwe: kreist über offenem Wasser
                const float a = frand() * 6.2831853f, d = 12.f + 34.f * frand();
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                const int top = world.loaded(x, z) && world.biomeAt(x, z) == wgen::OCEAN ? seaTop(x, z) : -1;
                if (top > 0) {
                    Flyer f; f.kind = FLY_GULL;
                    f.alt = float(top) + 7.f + 9.f * frand();
                    f.c = {x + 0.5f, f.alt, z + 0.5f}; f.r = 6.f + 9.f * frand(); f.ang = frand() * 6.28f;
                    f.angV = (frand() < 0.5f ? -1.f : 1.f) * (5.5f / f.r);  // etwa 5,5 Blöcke je Sekunde
                    f.p = f.c + V3{std::cos(f.ang) * f.r, 0.f, std::sin(f.ang) * f.r};
                    f.retarget = 8.f + 10.f * frand(); f.flapT = 2.f * frand(); f.ph = frand() * 6.28f;
                    if (flyFree(f.p)) flyers.push_back(f);
                }
            }
        }
        for (Flyer& f : flyers) {
            f.ph += dt;
            if (f.kind == FLY_BAT) {  // unruhig: kurze Strecken zu neuen Zielen nahe dem Spieler, mit Zittern
                f.retarget -= dt;
                V3 dd = f.target - f.p;
                const float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
                if (f.retarget <= 0.f || len < 0.4f) {
                    f.retarget = 0.6f + 0.9f * frand();
                    for (int k = 0; k < 5; ++k) {
                        const V3 t = V3{pos.x, pos.y + 2.5f, pos.z} + V3{(frand() - 0.5f) * 22.f, (frand() - 0.4f) * 7.f, (frand() - 0.5f) * 22.f};
                        if (flyFree(t)) { f.target = t; break; }
                    }
                    continue;
                }
                const V3 want = dd * (4.2f / len) + V3{(frand() - 0.5f) * 3.f, (frand() - 0.5f) * 3.f, (frand() - 0.5f) * 3.f};
                f.v = f.v + (want - f.v) * std::min(1.f, dt * 5.f);
                const V3 np = f.p + f.v * dt;
                if (flyFree(np)) f.p = np; else { f.v = f.v * -0.5f; f.retarget = 0.f; }
            } else {  // Möwe: gleitet im Kreis, der Kreis wandert ab und zu weiter
                f.retarget -= dt;
                if (f.retarget <= 0.f) {
                    f.retarget = 8.f + 10.f * frand();
                    const float a = frand() * 6.28f;
                    const V3 nc = f.c + V3{std::cos(a) * 10.f, 0.f, std::sin(a) * 10.f};
                    const int top = seaTop((int)std::floor(nc.x), (int)std::floor(nc.z));
                    if (top > 0) f.c = {nc.x, f.alt, nc.z};
                }
                f.ang += f.angV * dt;
                const V3 want{f.c.x + std::cos(f.ang) * f.r, f.alt + std::sin(f.ph * 0.7f) * 0.8f, f.c.z + std::sin(f.ang) * f.r};
                const V3 np = f.p + (want - f.p) * std::min(1.f, dt * 1.5f);
                f.v = (np - f.p) * (1.f / std::max(dt, 1e-3f));
                if (flyFree(np)) f.p = np; else f.alt += 2.f * dt;
                f.flapT -= dt;
                if (f.flapT < -1.2f) f.flapT = 3.f + 4.f * frand();  // ab und zu gut eine Sekunde Flügelschlag
            }
        }
    }
    // wie Schmetterling und Libelle: zwei angelenkte Flügel, ein flacher Körperstreifen und eine senkrechte Körperfläche, alles
    // nach der Flugrichtung gedreht (6 kleine Flächen je Tier). Fledermaus: schneller, flattriger Schlag. Möwe: gleitet mit leicht
    // angehobenen Flügeln und schlägt ab und zu kräftig.
    void buildFlyers(const V3& sR, const V3& uU) {
        (void)sR; (void)uU;
        const float t = float(clockT);
        for (const Flyer& f : flyers) {
            const bool bat = f.kind == FLY_BAT;
            float lt, tl, bl; approxLight(f.p.x, f.p.y, f.p.z, lt, tl, bl);
            const float sp = std::sqrt(f.v.x * f.v.x + f.v.z * f.v.z);
            const float yaw = sp > 0.05f ? std::atan2(f.v.x, -f.v.z) : f.ph;
            float flap;
            if (bat) flap = 0.10f + 0.85f * std::sin(t * 15.f + f.ph);
            else flap = f.flapT < 0.f ? 0.12f + 0.55f * std::sin(t * 7.5f + f.ph) : 0.16f + 0.04f * std::sin(t * 1.3f + f.ph);
            const int wing = bat ? TILE_BAT0 : TILE_GULL0, body = wing + 1;
            const float wl = bat ? 0.26f : 0.58f, wc = bat ? 0.10f : 0.13f;   // Spannweite je Flügel, halbe Flügeltiefe
            const float bl2 = bat ? 0.11f : 0.24f, bw = bat ? 0.06f : 0.08f;  // halbe Körperlänge, halbe Körperbreite
            const float bob = bat ? 0.f : -0.03f * std::sin(flap);           // Körper hebt sich beim Abschlag leicht
            const V3 p = f.p + V3{0.f, bob, 0.f};
            wingPair(critterV, p, yaw, 0.f, bl2, bw, body, lt, tl);             // Körper von oben
            wingPair(critterV, p, yaw, 1.5707963f, bl2, bw * 1.1f, body, lt, tl);  // Körper von der Seite
            wingPair(critterV, p, yaw, flap, wc, wl, wing, lt, tl);             // Flügel
        }
    }
    std::vector<Firefly> fireflies;
    std::vector<Flock> flocks;
    float critterT = 0.f, flockT = 40.f;
    static bool butterflyBiome(int b) { return b == int(wgen::FOREST) || b == int(wgen::SAVANNA) || b == int(wgen::RUBY_FOREST) || b == int(wgen::AZURE_FOREST); }
    static bool fireflyBiome(int b) { return b == int(wgen::FOREST) || b == int(wgen::RUBY_FOREST) || b == int(wgen::AZURE_FOREST); }
    void updateCritters(float dt) {
        const float day = daynight::daylightAt(worldTime);
        const bool outside = caveFogAmt < 0.3f && !dead;
        const bool wet = wx.strongest() > 0.3f;
        critterT -= dt;
        const bool critterTick = critterT <= 0.f;
        updateFish(dt, critterTick);  // ab 1.94
        updateFlyers(dt, critterTick);  // ab 1.95
        if (critterT <= 0.f) {  // zweimal je Sekunde: neue erscheinen, ferne verschwinden
            critterT = 0.5f;
            auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
            butterflies.erase(std::remove_if(butterflies.begin(), butterflies.end(), [&](const Butterfly& b) { return far(b.p, 30.f) || day < 0.25f || wet; }), butterflies.end());
            fireflies.erase(std::remove_if(fireflies.begin(), fireflies.end(), [&](const Firefly& f) { return far(f.p, 24.f) || f.life <= 0.f || (!f.spore && day > 0.25f); }), fireflies.end());
            const int bio = int(world.biomeAt((int)std::floor(pos.x), (int)std::floor(pos.z)));
            const size_t maxB = lowPerf ? 3 : 7, maxF = lowPerf ? 8 : 26;
            if (outside && !wet && day > 0.4f && butterflyBiome(bio) && butterflies.size() < maxB) {
                const float a = frand() * 6.2831853f, d = 6.f + 12.f * frand();
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                const int sh = world.surfaceHeight(x, z);
                if (sh > 0 && isGrassB(world.get(x, sh, z)) && butterflyBiome(int(world.biomeAt(x, z)))) {
                    Butterfly b;
                    b.anchor = {x + 0.5f, float(sh) + 1.6f, z + 0.5f};
                    b.p = b.anchor + V3{0.f, 0.4f, 0.f}; b.target = b.anchor;
                    b.ph = frand() * 6.28f; b.col = int(frand() * 2.99f);
                    butterflies.push_back(b);
                }
            }
            // ab 1.84 Libellen über Wasser (am Tag); ab 1.89 keine Grillen mehr
            dragonflies.erase(std::remove_if(dragonflies.begin(), dragonflies.end(), [&](const Dragonfly& d) { return far(d.p, 32.f) || day < 0.3f || wet; }), dragonflies.end());
            const size_t maxD = lowPerf ? 2 : 4;
            if (outside && !wet && day > 0.4f && butterflyBiome(bio) && dragonflies.size() < maxD) {
                const float a = frand() * 6.2831853f, d = 4.f + 14.f * frand();
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                const int sh = world.surfaceHeight(x, z);
                int wy = sh + 1;  // Wasseroberfläche (surfaceHeight liefert den Grund darunter)
                while (wy < CY - 2 && world.get(x, wy + 1, z) == WATER) ++wy;
                if (sh > 0 && world.get(x, wy, z) == WATER && world.get(x, wy + 1, z) == AIR && world.get(x, wy + 2, z) == AIR) {
                    Dragonfly df; df.anchor = {x + 0.5f, float(wy) + 1.4f + frand(), z + 0.5f}; df.p = df.anchor; df.target = df.anchor;
                    df.ph = frand() * 6.28f; df.yaw = frand() * 6.2831853f;
                    dragonflies.push_back(df);
                }
            }
            if (outside && day < 0.15f && fireflyBiome(bio))
                for (int k = 0; k < 3 && size_t(std::count_if(fireflies.begin(), fireflies.end(), [](const Firefly& f) { return !f.spore; })) < maxF; ++k) {
                    const float a = frand() * 6.2831853f, d = 2.f + 14.f * frand();
                    const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                    const int sh = world.surfaceHeight(x, z);
                    if (sh <= 0 || !fireflyBiome(int(world.biomeAt(x, z)))) continue;
                    const uint8_t top = world.get(x, sh, z);
                    if (!isGrassB(top) && !isLeaves(top)) continue;
                    int gy = sh;  // unter Baumkronen: bis zum Boden hinab
                    if (isLeaves(top)) { gy = sh - 1; while (gy > 1 && (world.get(x, gy, z) == AIR || isLeaves(world.get(x, gy, z)) || isLog(world.get(x, gy, z)))) --gy; if (!isGrassB(world.get(x, gy, z))) continue; }
                    Firefly f;
                    f.p = {x + frand(), float(gy) + 1.3f + 2.2f * frand(), z + frand()};
                    if (world.get(x, (int)std::floor(f.p.y), z) != AIR) continue;
                    f.v = {(frand() - 0.5f) * 0.5f, (frand() - 0.5f) * 0.2f, (frand() - 0.5f) * 0.5f};
                    f.ph = frand() * 6.28f; f.w = 1.6f + 1.4f * frand(); f.life = 12.f + 18.f * frand();
                    fireflies.push_back(f);
                }
        }
        // Vogelschwarm: am Tag alle 45 bis 150 s, quer über den Himmel knapp unter den Wolken
        flockT -= dt;
        if (flockT <= 0.f) {
            flockT = (lowPerf ? 90.f : 45.f) + 105.f * frand();
            if (day > 0.35f && !wet && flocks.size() < 2 && outside) {
                Flock fl;
                const float a = frand() * 6.2831853f;
                fl.dir = {std::cos(a), 0.f, std::sin(a)};
                const V3 side{-fl.dir.z, 0.f, fl.dir.x};
                const float off = (frand() < 0.5f ? -1.f : 1.f) * (10.f + 45.f * frand());
                const float y = clouds::BASE_Y - 6.f - 6.f * frand();
                const V3 c = V3{pos.x, y, pos.z} - fl.dir * 110.f + side * off;
                fl.speed = 8.f + 3.f * frand(); fl.length = 220.f;
                const int n = 5 + int(frand() * 8.f);
                for (int i = 0; i < n; ++i) {  // lockeres V
                    const int row = (i + 1) / 2, sgn = (i % 2) ? -1 : 1;
                    Bird b;
                    b.p = c - fl.dir * (1.6f * row + frand() * 0.8f) + side * (sgn * 1.5f * row + (frand() - 0.5f)) + V3{0.f, (frand() - 0.5f) * 1.2f, 0.f};
                    b.ph = frand() * 6.28f;
                    fl.birds.push_back(b);
                }
                flocks.push_back(std::move(fl));
            }
        }
        for (auto& fl : flocks) {
            fl.travelled += fl.speed * dt;
            for (auto& b : fl.birds) { b.p = b.p + fl.dir * (fl.speed * dt); b.p.y += std::sin(float(clockT) * 0.7f + b.ph) * 0.15f * dt; }
        }
        flocks.erase(std::remove_if(flocks.begin(), flocks.end(), [](const Flock& f) { return f.travelled > f.length; }), flocks.end());
        for (auto& b : butterflies) {  // flattern ziellos um ihren Platz
            b.retarget -= dt;
            if (b.retarget <= 0.f) {
                b.retarget = 0.8f + 2.f * frand();
                b.target = b.anchor + V3{(frand() - 0.5f) * 5.f, (frand() - 0.3f) * 1.4f, (frand() - 0.5f) * 5.f};
            }
            const V3 d = b.target - b.p;
            const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            if (len > 0.05f) {
                const V3 step = d * (std::min(len, 1.6f * dt) / len);
                const V3 np = b.p + step + V3{0.f, std::sin(float(clockT) * 6.f + b.ph) * 0.6f * dt, 0.f};
                if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) b.p = np; else b.retarget = 0.f;
                const float ty = std::atan2(d.x, -d.z);
                b.yaw += std::remainder(ty - b.yaw, 6.2831853f) * std::min(1.f, dt * 4.f);
            }
        }
        for (auto& d : dragonflies) {  // schnelle gerade Flüge, dazwischen stehen sie in der Luft
            if (d.wait > 0.f) { d.wait -= dt; d.p.y += std::sin(float(clockT) * 3.f + d.ph) * 0.05f * dt; continue; }
            const V3 dd = d.target - d.p;
            const float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
            if (len < 0.1f) {
                d.wait = 0.4f + 1.4f * frand();
                d.target = d.anchor + V3{(frand() - 0.5f) * 8.f, (frand() - 0.5f) * 0.8f, (frand() - 0.5f) * 8.f};
                continue;
            }
            const V3 np = d.p + dd * (std::min(len, 6.5f * dt) / len);
            if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) d.p = np; else { d.target = d.anchor; d.wait = 0.2f; }
            d.yaw = std::atan2(dd.x, -dd.z);
        }
        for (auto& f : fireflies) {  // treiben langsam
            f.life -= dt;
            if (frand() < dt * 0.6f) f.v = {(frand() - 0.5f) * 0.5f, (frand() - 0.5f) * 0.25f, (frand() - 0.5f) * 0.5f};
            const V3 np = f.p + f.v * dt;
            if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) f.p = np; else f.v = f.v * -1.f;
        }
    }
    // Flügel: zwei Flächen am Gelenk (Länge hl entlang der Blickrichtung), jede um flap gegen die Waagrechte gekippt
    static void wingPair(std::vector<Vertex>& V, const V3& p, float yaw, float flap, float hl, float len, int tile, float lt, float tl) {
        const V3 f{std::sin(yaw), 0.f, -std::cos(yaw)}, rgt{std::cos(yaw), 0.f, std::sin(yaw)}, up{0.f, 1.f, 0.f};
        const float invN = 1.f / ATLAS_N, e = 0.02f;
        const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
        const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
        const V3 hf = p + f * hl, hb = p - f * hl;
        for (int s = -1; s <= 1; s += 2) {
            const V3 d = rgt * (float(s) * std::cos(flap) * len) + up * (std::sin(flap) * len);
            const V3 tf = hf + d, tb = hb + d;
            Vertex a{hf.x, hf.y, hf.z, u0, v0, lt, tl, lt}, b{tf.x, tf.y, tf.z, u1, v0, lt, tl, lt}, c{tb.x, tb.y, tb.z, u1, v1, lt, tl, lt}, dd{hb.x, hb.y, hb.z, u0, v1, lt, tl, lt};
            V.insert(V.end(), {a, b, c, a, c, dd});
        }
    }
    std::vector<Vertex> critterV;
    std::vector<Vertex> puffV;  // ab 1.81 Nebelschwaden (halbdurchsichtig)
    int critterQuads = 0;  // (für Tests: im letzten Bild)
    void buildCritters(const V3& sR, const V3& uU) {
        critterV.clear();
        const float t = float(clockT);
        for (const auto& b : butterflies) {
            float lt, tl, bl; approxLight(b.p.x, b.p.y, b.p.z, lt, tl, bl);
            const float flap = 0.15f + 1.15f * std::fabs(std::sin(t * 11.f + b.ph));  // schnelles Flattern
            wingPair(critterV, b.p, b.yaw, flap, 0.08f, 0.2f, TILE_BUTTERFLY0 + b.col, lt, tl);
        }
        for (const auto& d : dragonflies) {  // ab 1.84: schmaler Körper, zwei Flügelpaare, die schnell schwirren
            float lt, tl, bl; approxLight(d.p.x, d.p.y, d.p.z, lt, tl, bl);
            const V3 f{std::sin(d.yaw), 0.f, -std::cos(d.yaw)};
            wingPair(critterV, d.p, d.yaw, 0.f, 0.19f, 0.022f, TILE_DFLY_BODY, lt, tl);
            const float flap = 0.08f + 0.35f * std::fabs(std::sin(t * 45.f + d.ph));
            wingPair(critterV, d.p + f * 0.07f + V3{0.f, 0.01f, 0.f}, d.yaw, flap, 0.035f, 0.17f, TILE_DFLY_WING, lt, tl);
            wingPair(critterV, d.p - f * 0.02f + V3{0.f, 0.01f, 0.f}, d.yaw, 0.43f - flap, 0.035f, 0.15f, TILE_DFLY_WING, lt, tl);
        }
        puffV.clear();
        for (const auto& f : fireflies) {
            if (f.kind == 2) {  // ab 1.81 Nebelschwade: wächst auf, löst sich am Ende auf (eigener, halbdurchsichtiger Durchgang)
                const float k = std::min(1.f, std::min(f.life / 1.5f, (7.f - f.life) / 2.f));
                const float sz = 0.6f + 1.25f * std::max(0.f, k) + 0.12f * std::sin(t * f.w + f.ph);
                if (sz < 0.05f) continue;
                const int tile = TILE_MIST_PUFF;
                const float invN = 1.f / ATLAS_N, e = 0.02f;
                const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
                const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
                const V3 a = sR * sz, b = uU * sz;
                const V3 c0 = f.p - a - b, c1 = f.p + a - b, c2 = f.p + a + b, c3 = f.p - a + b;
                Vertex q0{c0.x, c0.y, c0.z, u0, v1, 1.f, 0.f, 1.f}, q1{c1.x, c1.y, c1.z, u1, v1, 1.f, 0.f, 1.f},
                       q2{c2.x, c2.y, c2.z, u1, v0, 1.f, 0.f, 1.f}, q3{c3.x, c3.y, c3.z, u0, v0, 1.f, 0.f, 1.f};
                puffV.insert(puffV.end(), {q0, q1, q2, q0, q2, q3});
                continue;
            }
            const float glow = f.spore ? 0.55f + 0.35f * std::sin(t * f.w + f.ph) : std::pow(std::max(0.f, std::sin(t * f.w + f.ph)), 2.f);
            const float sz = f.spore ? 0.016f + 0.012f * glow : 0.018f + 0.03f * glow;
            if (glow < 0.05f) continue;  // aus
            const int tile = f.spore ? TILE_SPORE : TILE_FIREFLY;
            const float invN = 1.f / ATLAS_N, e = 0.1f;
            const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
            const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
            const V3 a = sR * sz, b = uU * sz;
            const V3 c0 = f.p - a - b, c1 = f.p + a - b, c2 = f.p + a + b, c3 = f.p - a + b;
            Vertex q0{c0.x, c0.y, c0.z, u0, v1, 0.05f, 0.f, 0.05f}, q1{c1.x, c1.y, c1.z, u1, v1, 0.05f, 0.f, 0.05f},
                   q2{c2.x, c2.y, c2.z, u1, v0, 0.05f, 0.f, 0.05f}, q3{c3.x, c3.y, c3.z, u0, v0, 0.05f, 0.f, 0.05f};
            critterV.insert(critterV.end(), {q0, q1, q2, q0, q2, q3});
        }
        for (const auto& fl : flocks) {
            const float yaw = std::atan2(fl.dir.x, -fl.dir.z);
            for (const auto& b : fl.birds) wingPair(critterV, b.p, yaw, 0.55f * std::sin(t * 7.5f + b.ph), 0.22f, 0.95f, TILE_BIRD, 1.f, 0.f);
        }
        buildFish(sR, uU);  // ab 1.94
        buildFlyers(sR, uU);  // ab 1.95
        critterQuads = int(critterV.size() / 6);
    }
    void updateFeatureCaves(float dt) {
        caveFeatT += dt;
        if (caveFeatT < 1.f || dead) return;
        caveFeatT = 0.f;
        spiderSpawnT += 1.f;
        const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
        world.caveFeaturesNear(px - 40, pz - 40, px + 40, pz + 40, [&](const cavefeat::Feature& f) {
            const bool nearHall = cavefeat::ellipse(f, px, pz) < 2.2f && pos.y > f.floorY - 8 && pos.y < f.floorY + f.hy + 6;
            if (!nearHall) return;
            if (f.kind == cavefeat::SPIDER) {
                // Königin: eine je Nest, bis sie besiegt ist
                const int64_t key = nestKey(f.nx, f.nz);
                const float dn = std::hypot(pos.x - (f.nx + 0.5f), pos.z - (f.nz + 0.5f));
                bool alive = false;
                for (const Mob& m : mobs) if (m.type == MOB_QUEEN && int(m.tx) == f.nx && int(m.tz) == f.nz) alive = true;
                if (!alive && dn < 30.f && !queensDone.count(key) && world.loaded(f.nx, f.nz) && !peaceful) {
                    spawnSpiderAt(f.nx + 0.5f, float(f.floorY + 2), f.nz + 0.5f, true);
                    mobs.back().tx = float(f.nx); mobs.back().tz = float(f.nz); mobs.back().ty = float(f.floorY + 2);
                    // ab 1.77: mit ihr erscheinen ein paar kleine Spinnen (3-5) rings um das Nest, sonst keine
                    const int n = 3 + int(mrnd() * 3.f) % 3;
                    for (int k = 0, tries = 0; k < n && tries < 40; ++tries) {
                        const float a = mrnd() * 6.2831853f, d = 3.5f + mrnd() * 3.f;
                        const int x = (int)std::floor(f.nx + 0.5f + std::cos(a) * d), z = (int)std::floor(f.nz + 0.5f + std::sin(a) * d);
                        if (!world.loaded(x, z)) continue;
                        int y = -1;
                        for (int yy = f.floorY + 4; yy >= f.floorY - 2; --yy) if (mobSolid(x, yy - 1, z) && !mobSolid(x, yy, z) && !mobSolid(x, yy + 1, z)) { y = yy; break; }
                        if (y < 0) continue;
                        spawnSpiderAt(x + 0.5f, float(y), z + 0.5f, false);
                        ++k;
                    }
                }
            } else if (f.kind == cavefeat::MUSHROOM) {  // Quallen im See der Pilzhöhle
                int near = 0;  // ab 1.76 im Teich bzw. See (ein großer See hat mehr Quallen)
                const float reach = f.pondR + 6.f;
                for (const Mob& m : mobs) if (m.type == MOB_JELLY && std::fabs(m.x - f.pondX) < reach && std::fabs(m.z - f.pondZ) < reach) ++near;
                if (near >= (f.pondR > 5.f ? 5 : 3) || mrnd() > 0.3f) return;
                const float a = mrnd() * 6.2831853f, d = std::sqrt(mrnd()) * f.pondR * 0.6f;
                const int x = (int)std::floor(f.pondX + std::cos(a) * d), z = (int)std::floor(f.pondZ + std::sin(a) * d);
                const int top = f.floorY - 1;
                if (!world.loaded(x, z) || !jellyWater(x, top, z) || !jellyWater(x, top - 1, z)) return;
                Mob m;
                m.type = MOB_JELLY;
                m.x = x + 0.2f + 0.6f * mrnd(); m.z = z + 0.2f + 0.6f * mrnd();
                m.y = float(top - 1) + 0.03f;
                if (!jellyFits(m.x, m.y, m.z)) return;
                m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
                m.pulse = mrnd();
                m.idleT = 2.f + 4.f * mrnd();
                m.rng = uint32_t(mrnd() * 4e9f) | 1u;
                mobs.push_back(m);
            }
        });
    }
    void spawnJellies(float dt) {
        jellySpawnT += dt;
        if (jellySpawnT < 5.f) return;
        jellySpawnT = 0.f;
        if (dead || mobs.size() >= 300) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_JELLY && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
        if (near >= 8) return;
        for (int tries = 0; tries < 24; ++tries) {
            const float a = mrnd() * 6.2831853f, r = 10.f + 38.f * mrnd();
            const int x = (int)std::floor(pos.x + std::cos(a) * r), z = (int)std::floor(pos.z + std::sin(a) * r);
            if (!world.loaded(x, z)) continue;
            int top = -1;  // oberste Wasserzelle der Säule
            const bool under = (tries & 1) != 0;  // ab 1.69 jeder zweite Versuch: unterirdische Seen in der Nähe des Spielers
            if (!under) {
                for (int y = std::min(CY - 1, int(pos.y) + 24); y > 30; --y) {
                    const uint8_t b = world.get(x, y, z);
                    if (b == WATER) { top = y; break; }
                    if (b != AIR) break;
                }
            } else {
                for (int y = std::min(CY - 2, int(pos.y) + 10); y > std::max(2, int(pos.y) - 20); --y)
                    if (world.get(x, y, z) == WATER && world.get(x, y + 1, z) == AIR) { top = y; break; }
                if (top >= 0 && top > world.surfaceHeight(x, z) - 8) top = -1;  // nur unter der Erde
            }
            if (top < 0 || !jellyWater(x, top - 1, z)) continue;  // mindestens 2 Blöcke tief
            if (!under && !lakeOrRiver(x, top, z)) continue;
            const int n = 1 + int(mrnd() * 3.f) % 3;  // 1-3 zusammen
            for (int q = 0; q < n; ++q) {
                Mob m;
                m.type = MOB_JELLY;
                m.x = x + 0.2f + 0.6f * mrnd(); m.z = z + 0.2f + 0.6f * mrnd();
                m.y = float(top - 1) + 0.03f + (jellyWater(x, top - 2, z) ? -0.8f * mrnd() : 0.f);
                if (!jellyFits(m.x, m.y, m.z)) continue;
                m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
                m.pulse = mrnd();
                m.idleT = 2.f + 4.f * mrnd();
                m.rng = uint32_t(mrnd() * 4e9f) | 1u;
                mobs.push_back(m);
            }
            return;
        }
    }
    // Goldadler erscheinen bei Inseln in der Nähe (höchstens so viele wie Inseln, insgesamt 3), sitzend auf ihrer Insel
    // ===== ab 1.81 Schwefeltiefe: Schwefelloch, Basaltkoloss, Glimmauge, Nebelkugeln, Nebel über dem Sud =====
    std::array<int, 3> lastPortal{{0, -1, 0}};  // Schwefelloch der Oberwelt, durch das man zuletzt hinein ist (y < 0: keins bekannt)
    float portalFade = 0.f, portalCd = 0.f;     // grüner Übergang; Sperre nach einem Wechsel
    float sulfurSpawnT = 0.f, sudMistT = 0.f;
    // ab 1.82 (Zutritt nur mit Schattenrüstung): viel zäher und stärker; Treffer gegen sie zählen nur halb
    static constexpr float WALKER_HP = 400.f, EYE_HP = 400.f;  // ab 1.88 je 400 HP (vorher 1600 und 640)
    static constexpr float WALKER_DMG = 30.f, ORB_DMG = 16.f;  // alte Einheiten: 300 bzw. 160 HP vor der Rüstung (Schattenrüstung: 45 bzw. 24)
    static constexpr float SULFUR_HIT_MUL = 0.5f;
    // ab 1.85 Basaltkönig. Ab 1.94 deutlich leichter: 4000 HP (vorher 6000), Schlag 120 HP und Nebelkugel 70 HP vor der Rüstung
    // (vorher 400 und 240; mit voller Schattenrüstung jetzt 18 bzw. gut 10 statt 60 bzw. 36, also etwa elf Schläge bis zum Tod)
    static constexpr float WARDEN_HP = 4000.f, WARDEN_DMG = 12.f, WARDEN_ORB_DMG = 7.f;
    struct MistOrb { V3 p, v; float life; float dmg = 16.f; float size = 1.f; };  // dmg/size ab 1.85 (Basaltkönig)
    std::vector<MistOrb> mistOrbs;
    bool inSulfurNow() const { return world.worldMode() == wgen::Gen::WM_AUTO ? sulfur::inZoneX(int(std::floor(pos.x))) : world.isSulfurWorld(); }  // ab 1.85 eigene Welt
    // Mitte der 3 x 3 Öffnung und Bodenhöhe des Schwefellochs, in dessen Nebel die Zelle liegt
    bool portalAt(int x, int y, int z, int& cx, int& fy, int& cz) const {
        if (world.get(x, y, z) != SULFUR_MIST_B) return false;
        int ty = y;
        while (ty + 1 < CY && world.get(x, ty + 1, z) == SULFUR_MIST_B) ++ty;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                bool all = true;
                for (int a = -1; a <= 1 && all; ++a)
                    for (int b = -1; b <= 1 && all; ++b) all = world.get(x + dx + a, ty, z + dz + b) == SULFUR_MIST_B;
                if (all) { cx = x + dx; cz = z + dz; fy = ty; return true; }
            }
        cx = x; cz = z; fy = ty;
        return true;
    }
    // Springt man ins Schwefelloch und versinkt bis zur Brust im Nebel, geht es in die andere Welt
    void checkPortal(float dt) {
        if (mpRole != MP_NONE) { (void)dt; return; }  // ab 2.03: im Mehrspieler ist der Schwefelbruch gesperrt
        portalFade = std::max(0.f, portalFade - dt * 1.2f);
        portalMsgT = std::max(0.f, portalMsgT - dt);
        portalCd = std::max(0.f, portalCd - dt);
        if (dead || noclip || portalCd > 0.f || riding >= 0) return;
        const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
        if (world.get(px, (int)std::floor(pos.y + 1.0f), pz) != SULFUR_MIST_B || world.get(px, (int)std::floor(pos.y + 0.1f), pz) != SULFUR_MIST_B) return;
        int cx, fy, cz;
        if (!portalAt(px, (int)std::floor(pos.y + 0.1f), pz, cx, fy, cz)) return;
        if (!inSulfurNow() && !fullShadowArmor()) {  // ab 1.82: hinein nur mit vollständiger Schattenrüstung (zurück immer, auch ohne Rüstung)
            if (portalMsgT <= 0.f) sfx.playFx(FX_CLICK, 0.6f);
            portalMsgT = 3.f;
            pos.y = float(fy + 1); vy = std::max(vy, 7.f); onGround = false;  // der Nebel stößt einen wieder hinaus
            return;
        }
        travelPortal(cx, fy, cz);
    }
    void travelPortal(int hx, int fy, int hz) {
        const bool toDim = !inSulfurNow();
        int tx, ty, tz;
        if (toDim) { lastPortal = {hx, fy, hz}; tx = sulfur::SD_PORTAL_X; ty = sulfur::SD_PLATEAU; tz = sulfur::SD_PORTAL_Z; }
        else if (lastPortal[1] >= 0) { tx = lastPortal[0]; ty = lastPortal[1]; tz = lastPortal[2]; }
        else { tx = (int)std::floor(spawnX); ty = (int)std::floor(spawnY) - 1; tz = (int)std::floor(spawnZ); }
        const bool switched = switchWorld(toDim);  // ab 1.85 eigene Welt mit Ladebildschirm
        const int ccx = World::floorDiv(tx, CX), ccz = World::floorDiv(tz, CZ);
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) world.chunk(ccx + dx, ccz + dz);
        // neben der Öffnung auf den Boden des Raums (3 Blöcke von der Mitte); ist dort kein Schwefelloch mehr, auf den Startpunkt
        // ab 1.84: das Becken liegt eine Stufe tiefer: oberste Nebelzelle in der Nähe suchen (ältere Räume: auf Bodenhöhe)
        for (int yy = ty + 1; yy >= ty - 3; --yy) if (yy > 0 && world.get(tx, yy, tz) == SULFUR_MIST_B) { ty = yy; break; }
        if (world.get(tx, ty, tz) == SULFUR_MIST_B && world.get(tx + 3, ty + 1, tz) != AIR) ty += 1;  // Raumboden über dem Rand
        V3 np{tx + 0.5f, float(ty + 1), tz + 3.5f};
        if (world.get(tx, ty, tz) != SULFUR_MIST_B && world.get(tx, ty - 1, tz) != SULFUR_MIST_B) {
            if (!toDim) { np = {spawnX, spawnY, spawnZ}; lastPortal = {0, -1, 0}; }
        } else {
            static const int CAND[4][2] = {{0, 3}, {0, -3}, {3, 0}, {-3, 0}};
            for (const auto& c : CAND) {
                const float qx = tx + c[0] + 0.5f, qz = tz + c[1] + 0.5f;
                if (!collides(qx, float(ty + 1), qz) && collides(qx, float(ty), qz)) { np = {qx, float(ty + 1), qz}; break; }
            }
        }
        pos = np;
        while (pos.y < CY && collides(pos.x, pos.y, pos.z)) pos.y += 1.f;
        vy = 0.f; fallPeak = pos.y; kbX = kbZ = 0.f;
        yaw = std::atan2(tx + 0.5f - pos.x, -(tz + 0.5f - pos.z)) + 3.14159265f;  // mit dem Rücken zur Öffnung
        seated = false;
        portalFade = 1.f; portalCd = 2.5f;
        mistOrbs.clear();
        sfx.play(SM_WATER, SK_LAND, 0.9f);
        needsSave = true;
        loadOrderYaw = 1e9f;
        if (switched) beginTravelLoading(toDim ? 1 : 2);
    }
    // ----- Basaltkoloss: läuft langsam; bemerkt er den Spieler, geht er auf ihn zu. Nah genug bleibt er stehen und holt mit dem
    // rechten Arm aus (0,6 s), dann ein langer Schritt und (ab 1.82) ein Schlag gerade nach vorn (60 HP, starker Rückstoß), danach
    // erholt er sich kurz.
    template <class S, class L, class Wt, class A>
    void updateWalker(Mob& m, float dt, const S& solidF, const L& liquidF, const Wt& waterF, const A& lavaF) {
        const float dx = pos.x - m.x, dz = pos.z - m.z, dy = pos.y - m.y, hd = std::sqrt(dx * dx + dz * dz);
        const bool sees = !dead && !calmMobs() && hd < 20.f * (m.chaseT <= 0.f && wearsAcc(ACC_SHADOW) ? ACC_SHADOW_MUL : 1.f) && std::fabs(dy) < 8.f;  // ab 1.95 Schattenmantel
        m.modeT += dt;
        m.attackCD = std::max(0.f, m.attackCD - dt);
        if (m.mode == 0) {
            if (sees) {
                m.chaseT = 0.3f; m.idleT = 0.f;
                m.targetYaw = std::atan2(dx, -dz);
                if (hd < 4.4f && std::fabs(dy) < 2.6f && m.attackCD <= 0.f) { m.mode = 1; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
            }
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            return;
        }
        m.chaseT = 0.f; m.panicT = 0.f; m.idleT = 2.f;  // steht (mobUpdate: nur drehen und fallen)
        if (m.mode == 1) {
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.6f) { m.mode = 2; m.modeT = 0.f; m.ty = 0.f; mobSound(m, 0); }
        } else if (m.mode == 2) {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            const MobInfo& mi = mobInfo(m.type);
            const float st = 7.5f * dt, fx = std::sin(m.yaw) * st, fz = -std::cos(m.yaw) * st;  // langer Schritt nach vorn
            if (m.modeT < 0.3f) {
                if (!mobBlocked(solidF, m.x + fx, m.y + 0.01f, m.z, mi.radius, mobColH(m.type))) m.x += fx;
                if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + fz, mi.radius, mobColH(m.type))) m.z += fz;
                m.phase += st * mi.stride;
            }
            if (m.ty < 0.5f && m.modeT >= 0.18f) {  // Treffer: vor ihm, bis 3,4 Blöcke
                m.ty = 1.f;
                const float ex = pos.x - m.x, ez = pos.z - m.z, ed = std::sqrt(ex * ex + ez * ez);
                const float fwx = std::sin(m.yaw), fwz = -std::cos(m.yaw);
                if (!dead && ed < 3.4f && (ed < 0.8f || (ex * fwx + ez * fwz) / ed > 0.1f) && std::fabs(pos.y - m.y) < 2.8f) {
                    { const float hp0 = hp; hurt(WALKER_DMG, false, causeMob(MOB_WALKER)); thornsBack(m, hp0); }
                    // ab 1.82 Rückstoß nach vorn (vom Basaltkoloss weg) und etwas nach oben
                    const float kx = ed > 0.01f ? ex / ed : fwx, kz = ed > 0.01f ? ez / ed : fwz;
                    kbX = kx * 11.f; kbZ = kz * 11.f;
                    vy = std::max(vy, 6.5f); onGround = false;
                    sfx.play(SM_STONE, SK_HIT, 0.9f);
                }
            }
            if (m.modeT >= 0.34f) { m.mode = 3; m.modeT = 0.f; }
        } else {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.9f) { m.mode = 0; m.modeT = 0.f; m.attackCD = 0.6f; }
        }
    }
    // ----- Glimmauge: schwebt einige Blöcke über dem Boden und hält Abstand. Sieht es den Spieler, ziehen sich die Scherben eng um
    // den Kern zusammen (0,7 s), dann fliegt eine Nebelkugel auf ihn zu (30 HP).
    bool lineOfSight(const V3& a, const V3& b) const {
        const V3 d = b - a;
        const float len = std::sqrt(dot(d, d));
        if (len < 0.01f) return true;
        const RayHit h = world.raycast(a.x, a.y, a.z, d.x / len, d.y / len, d.z / len, len);
        if (!h.hit) return true;
        const float hx = h.x + 0.5f - a.x, hy = h.y + 0.5f - a.y, hz = h.z + 0.5f - a.z;
        return std::sqrt(hx * hx + hy * hy + hz * hz) > len - 0.8f;
    }
    void updateEye(Mob& m, float dt) {
        m.hurt = std::max(0.f, m.hurt - dt);
        m.modeT += dt;
        m.attackCD = std::max(0.f, m.attackCD - dt);
        m.phase += dt * 0.4f;
        const float dx = pos.x - m.x, dz = pos.z - m.z, hd = std::sqrt(dx * dx + dz * dz);
        const V3 core{m.x, m.y + 0.62f, m.z}, chest{pos.x, pos.y + 1.1f, pos.z};
        const bool sees = !dead && !calmMobs() && hd < 26.f * (wearsAcc(ACC_SHADOW) ? ACC_SHADOW_MUL : 1.f) && std::fabs(pos.y - m.y) < 18.f && lineOfSight(core, chest);  // ab 1.95 Schattenmantel
        // Ziel: über dem Boden schweben, beim Spieler auf etwa 9 Blöcke Abstand kreisen, sonst langsam treiben
        int gy = (int)std::floor(m.y);
        while (gy > 1 && !mobSolid((int)std::floor(m.x), gy - 1, (int)std::floor(m.z)) && !isLiquid(world.get((int)std::floor(m.x), gy - 1, (int)std::floor(m.z))) && (int)std::floor(m.y) - gy < 24) --gy;
        float tx = m.x + std::sin(m.targetYaw) * 3.f, tz = m.z - std::cos(m.targetYaw) * 3.f;
        if (sees || hd < 26.f) {
            const float a = std::atan2(-dx, -dz) + 0.6f * std::sin(m.phase);
            tx = pos.x + std::sin(a) * 9.f; tz = pos.z + std::cos(a) * 9.f;
            m.yaw = std::atan2(dx, -dz);
        } else if (m.rnd() < dt * 0.3f) m.targetYaw = m.rnd() * 6.2831853f;
        const float ty = float(gy) + 5.f + 1.2f * std::sin(float(clockT) * 0.9f + m.tx);
        const MobInfo& mi = mobInfo(m.type);
        auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z) || isLiquid(world.get(x, y, z)); };
        auto step = [&](float vx, float vy2, float vz) {
            const float nx = m.x + vx * dt, ny = m.y + vy2 * dt, nz = m.z + vz * dt;
            if (!mobBlocked(solidF, nx, m.y, m.z, mi.radius, mi.height)) m.x = nx;
            if (!mobBlocked(solidF, m.x, m.y, nz, mi.radius, mi.height)) m.z = nz;
            if (!mobBlocked(solidF, m.x, ny, m.z, mi.radius, mi.height)) m.y = ny;
        };
        float vx = tx - m.x, vz = tz - m.z;
        const float vl = std::sqrt(vx * vx + vz * vz);
        const float sp = std::min(mi.speed, vl * 0.8f);
        if (vl > 0.01f) { vx = vx / vl * sp; vz = vz / vl * sp; }
        step(vx, std::max(-1.5f, std::min(1.5f, (ty - m.y) * 0.8f)), vz);
        if (m.mode == 0 && sees && m.attackCD <= 0.f && hd < 24.f) { m.mode = 1; m.modeT = 0.f; }
        if (m.mode == 1 && m.modeT >= 0.7f) {
            m.mode = 0; m.modeT = 0.f; m.attackCD = 2.6f + 1.5f * m.rnd();
            if (sees) {
                const V3 d = chest - core;
                const float l = std::sqrt(dot(d, d)) + 1e-4f;
                mistOrbs.push_back(MistOrb{core + d * (0.5f / l), d * (9.f / l), 4.f});
                sfx.play(SM_WATER, SK_STEP, 0.6f);
            }
        }
    }
    void updateMistOrbs(float dt) {
        for (size_t i = 0; i < mistOrbs.size();) {
            MistOrb& o = mistOrbs[i];
            bool gone = false;
            o.life -= dt;
            const int sub = 3;
            for (int s = 0; s < sub && !gone; ++s) {
                const float h = dt / sub;
                o.p = o.p + o.v * h;
                // Spieler: Abstand zur Körperachse
                const float cy = std::max(pos.y + 0.2f, std::min(pos.y + 1.6f, o.p.y));
                const float ddx = o.p.x - pos.x, ddy = o.p.y - cy, ddz = o.p.z - pos.z;
                if (!dead && ddx * ddx + ddy * ddy + ddz * ddz < 0.55f * 0.55f * o.size * o.size) {
                    hurt(o.dmg, false, causeMob(o.size > 1.2f ? MOB_WARDEN : MOB_EYE), true);  // große Kugeln schießt nur der Basaltkönig
                    knockFrom(o.p.x - o.v.x, o.p.z - o.v.z, knockFor(o.dmg) * 0.8f, 3.f);  // ab 1.91 Rückstoß in Flugrichtung
                    spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 12, 0.4f, 1.2f, 0.6f, -0.5f, 0.07f);
                    gone = true;
                } else if (mobSolid((int)std::floor(o.p.x), (int)std::floor(o.p.y), (int)std::floor(o.p.z))) {
                    spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 10, 0.4f, 1.0f, 0.6f, -0.5f, 0.07f);
                    gone = true;
                }
            }
            if (!gone && frand() < 0.6f) spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 1, 0.12f, 0.2f, 0.4f, -0.4f, 0.05f);  // Schweif
            if (gone || o.life <= 0.f) { mistOrbs[i] = mistOrbs.back(); mistOrbs.pop_back(); } else ++i;
        }
    }
    void spawnSulfurMobs(float dt) {
        sulfurSpawnT += dt;
        if (sulfurSpawnT < 1.f) return;  // ab 1.83 öfter (vorher alle 2 s)
        sulfurSpawnT = 0.f;
        if (dead || mobs.size() >= 300 || peaceful) return;
        int walkers = 0, eyes = 0;
        for (const Mob& m : mobs) {
            if (std::fabs(m.x - pos.x) > 80.f || std::fabs(m.z - pos.z) > 80.f) continue;
            if (m.type == MOB_WALKER) ++walkers; else if (m.type == MOB_EYE) ++eyes;
        }
        spawnSaltCrab();  // ab 1.85
        const bool wantWalker = walkers < 5 && mrnd() < 0.7f, wantEye = eyes < 4 && mrnd() < 0.5f;  // ab 1.83 mehr (vorher bis 3 bzw. 2)
        if (!wantWalker && !wantEye) return;
        const bool walker = wantWalker && (!wantEye || mrnd() < 0.6f);
        for (int tries = 0; tries < 8; ++tries) {
            const float a = mrnd() * 6.2831853f, d = 22.f + 24.f * mrnd();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            if (!world.loaded(x, z) || !sulfur::inZoneX(x)) continue;
            const int h = world.surfaceHeight(x, z);
            if (h <= sulfur::SD_POOL_Y || h >= CY - 8 || isLiquid(world.get(x, h, z))) continue;
            Mob m;
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            if (walker) {
                bool free = true;
                for (int k = 1; k <= 4 && free; ++k) free = !mobSolid(x, h + k, z);
                if (!free) continue;
                m.type = MOB_WALKER; m.hp = WALKER_HP;
                m.x = x + 0.5f; m.y = float(h + 1); m.z = z + 0.5f;
            } else {
                const int y = h + 6;
                bool free = true;
                for (int k = 0; k <= 2 && free; ++k) free = !mobSolid(x, y + k, z);
                if (!free) continue;
                m.type = MOB_EYE; m.hp = EYE_HP;
                m.x = x + 0.5f; m.y = float(y); m.z = z + 0.5f; m.tx = mrnd() * 6.f;
                m.attackCD = 2.f;
            }
            mobs.push_back(m);
            return;
        }
    }
    // ----- ab 1.85 Salzkrabbe: nur am Ufer auf Salz, nahe am Sud; verhält sich wie die Krabbe und bleibt in der Nähe ihres Fundorts
    void spawnSaltCrab() {
        int n = 0;
        for (const Mob& m : mobs) if (m.type == MOB_SALTCRAB && std::fabs(m.x - pos.x) < 80.f && std::fabs(m.z - pos.z) < 80.f) ++n;
        if (n >= 4 || mrnd() > 0.5f) return;
        for (int tries = 0; tries < 12; ++tries) {
            const float a = mrnd() * 6.2831853f, d = 10.f + 26.f * mrnd();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            if (!world.loaded(x, z)) continue;
            const int h = world.surfaceHeight(x, z);
            if (h <= 2 || world.get(x, h, z) != MARBLE || mobSolid(x, h + 1, z) || isLiquid(world.get(x, h + 1, z))) continue;
            bool sud = false;
            for (int dx = -3; dx <= 3 && !sud; ++dx) for (int dz = -3; dz <= 3 && !sud; ++dz) for (int dy = -1; dy <= 1 && !sud; ++dy) sud = world.get(x + dx, h + dy, z + dz) == SUD;
            if (!sud) continue;
            Mob m;
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            m.type = MOB_SALTCRAB; m.hp = MOB_MAX_HP;
            m.x = x + 0.5f; m.y = float(h + 1); m.z = z + 0.5f; m.tx = m.x; m.tz = m.z;  // Fundort
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            mobs.push_back(m);
            return;
        }
    }
    // ----- ab 1.85 Basaltkönig: wartet in der Halle jeder Basaltfestung, bis man sie betritt. Nahkampf wie der Basaltkoloss
    // (Ausholen, Schritt, Schlag), auf Abstand lädt er drei Nebelkugeln und schießt sie fächerförmig. Besiegt bleibt die Halle leer.
    std::set<int64_t> wardensDone;
    std::map<int64_t, float> wardenHpLeft;  // ab 1.94: Leben angeschlagener Basaltkönige je Halle (bleibt beim Verlassen und Neuladen erhalten)
    void noteWardenHp() {
        for (const auto* lst : {&mobs, &otherMobs})
            for (const Mob& m : *lst) {
                if (m.type != MOB_WARDEN || m.hp <= 0.f || m.hp >= WARDEN_HP) continue;
                const fortress::Hall h = world.fortressHall((int)std::floor(m.x), (int)std::floor(m.z));
                if (h.ok && !wardensDone.count(h.key)) wardenHpLeft[h.key] = m.hp;
            }
    }
    float wardenCheckT = 0.f;
    // ab 1.94: Festungen aus älteren Ständen bekommen die fehlende zweite Treppenreihe vor der Halle nachträglich
    // (nur dort, wo noch Luft ist und der Durchgang daneben unverändert die obere Treppe über einem Ziegel hat)
    std::set<int64_t> fortressStairsDone;
    void patchFortressStairs() {
        const fortress::Hall h = world.fortressHall((int)std::floor(pos.x), (int)std::floor(pos.z));
        if (!h.ok || !h.lay || fortressStairsDone.count(h.key)) return;
        static const int SX[4] = {0, 1, 0, -1}, SZ[4] = {-1, 0, 1, 0};
        bool all = true;
        for (const auto& s : h.lay->lowStairs) {
            const int x = s[0], y = s[1], z = s[2], d = s[3], px = x + SX[d], pz = z + SZ[d];
            if (!world.loaded(x, z) || !world.loaded(px, pz)) { all = false; continue; }
            if (world.get(x, y, z) != AIR || world.get(px, y, pz) != BASALT_BRICK_B || world.get(px, y + 1, pz) != SPRUCE_STAIRS) continue;
            world.set(x, y, z, SPRUCE_STAIRS, fortress::stairMeta(d, false));
            needsSave = true;
        }
        if (all) fortressStairsDone.insert(h.key);
    }
    double rewardMsgUntil = -1.0; int rewardPieces = 0;
    void updateWardenSpawn(float dt) {
        wardenCheckT += dt;
        if (wardenCheckT < 0.5f) return;
        wardenCheckT = 0.f;
        noteWardenHp();
        patchFortressStairs();
        if (dead || peaceful) return;  // ab 1.87 auch beim Fliegen (Noclip) und bei unendlichem Leben
        const fortress::Hall h = world.fortressHall((int)std::floor(pos.x), (int)std::floor(pos.z));
        if (!h.ok || wardensDone.count(h.key)) return;
        const bool inside = pos.x >= h.x0 - 1 && pos.x <= h.x1 + 2 && pos.z >= h.z0 - 1 && pos.z <= h.z1 + 2 && pos.y >= h.y - 4 && pos.y <= h.y + 12;
        if (!inside) return;
        for (const Mob& m : mobs) if (m.type == MOB_WARDEN) return;
        Mob m;
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        m.type = MOB_WARDEN; m.hp = WARDEN_HP;
        if (auto it = wardenHpLeft.find(h.key); it != wardenHpLeft.end()) m.hp = std::max(1.f, std::min(WARDEN_HP, it->second));  // ab 1.94 angeschlagen bleibt angeschlagen
        m.x = h.x + 0.5f; m.y = float(h.y); m.z = h.z + 0.5f;
        m.px = m.x; m.py = m.y; m.pz = m.z;
        m.yaw = std::atan2(pos.x - m.x, -(pos.z - m.z)); m.targetYaw = m.yaw; m.pyaw = m.yaw;
        m.attackCD = 1.5f; m.glideT = 2.f;
        mobs.push_back(m);
        mobSound(mobs.back(), 0);
    }
    template <class S, class L, class Wt, class A>
    void updateWarden(Mob& m, float dt, const S& solidF, const L& liquidF, const Wt& waterF, const A& lavaF) {
        const float dx = pos.x - m.x, dz = pos.z - m.z, dy = pos.y - m.y, hd = std::sqrt(dx * dx + dz * dz);
        const bool sees = !dead && !peaceful && hd < 32.f && std::fabs(dy) < 12.f;  // ab 1.87 kämpft er auch bei unendlichem Leben
        m.modeT += dt;
        m.attackCD = std::max(0.f, m.attackCD - dt);
        m.glideT = std::max(0.f, m.glideT - dt);  // Abklingzeit der Nebelkugeln
        const V3 head{m.x, m.y + 4.95f, m.z}, chest{pos.x, pos.y + 1.1f, pos.z};  // ab 1.88 kleiner (Kopf auf 4,95 statt 6,6)
        if (m.mode == 0) {
            if (sees) {
                m.chaseT = 0.3f; m.idleT = 0.f;
                m.targetYaw = std::atan2(dx, -dz);
                if (hd < 5.2f && std::fabs(dy) < 4.5f && m.attackCD <= 0.f) { m.mode = 1; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
                else if (hd > 7.5f && m.glideT <= 0.f && lineOfSight(head, chest)) { m.mode = 4; m.modeT = 0.f; m.chaseT = 0.f; m.idleT = 2.f; }
            }
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            return;
        }
        m.chaseT = 0.f; m.panicT = 0.f; m.idleT = 2.f;
        if (m.mode == 1) {
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.7f) { m.mode = 2; m.modeT = 0.f; m.ty = 0.f; mobSound(m, 0); }
        } else if (m.mode == 2) {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            const MobInfo& mi = mobInfo(m.type);
            const float st = 9.f * dt, fx = std::sin(m.yaw) * st, fz = -std::cos(m.yaw) * st;
            if (m.modeT < 0.3f) {
                if (!mobBlocked(solidF, m.x + fx, m.y + 0.01f, m.z, mi.radius, mobColH(m.type))) m.x += fx;
                if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + fz, mi.radius, mobColH(m.type))) m.z += fz;
                m.phase += st * mi.stride;
            }
            if (m.ty < 0.5f && m.modeT >= 0.2f) {
                m.ty = 1.f;
                const float ex = pos.x - m.x, ez = pos.z - m.z, ed = std::sqrt(ex * ex + ez * ez);
                const float fwx = std::sin(m.yaw), fwz = -std::cos(m.yaw);
                if (!dead && ed < 5.2f && (ed < 1.5f || (ex * fwx + ez * fwz) / ed > 0.1f) && std::fabs(pos.y - m.y) < 5.f) {
                    { const float hp0 = hp; hurt(WARDEN_DMG, false, causeMob(MOB_WARDEN)); thornsBack(m, hp0); }
                    const float kx = ed > 0.01f ? ex / ed : fwx, kz = ed > 0.01f ? ez / ed : fwz;
                    kbX = kx * 14.f; kbZ = kz * 14.f;
                    vy = std::max(vy, 7.5f); onGround = false;
                    sfx.play(SM_STONE, SK_HIT, 1.f);
                }
            }
            if (m.modeT >= 0.38f) { m.mode = 3; m.modeT = 0.f; }
        } else if (m.mode == 4) {  // Nebelkugeln laden: die Scherben ziehen sich eng um den Kopf, die Arme heben sich
            m.targetYaw = std::atan2(dx, -dz);
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.8f) {
                const V3 d = chest - head;
                const float l = std::sqrt(dot(d, d)) + 1e-4f;
                const float baseYaw = std::atan2(d.x, d.z), hl = std::sqrt(d.x * d.x + d.z * d.z) + 1e-4f;
                for (int k = -1; k <= 1; ++k) {  // drei Kugeln im Fächer
                    const float yy = baseYaw + 0.16f * float(k);
                    const V3 dir{std::sin(yy) * hl / l, d.y / l, std::cos(yy) * hl / l};
                    mistOrbs.push_back(MistOrb{head + dir * 1.2f, dir * 11.f, 4.f, WARDEN_ORB_DMG, 1.4f});
                }
                sfx.play(SM_WATER, SK_STEP, 0.9f);
                m.glideT = 3.2f + 1.5f * m.rnd();
                m.mode = 3; m.modeT = 0.4f;
            }
        } else {
            mobUpdate(m, dt, solidF, liquidF, waterF, lavaF);
            if (m.modeT >= 0.9f) { m.mode = 0; m.modeT = 0.f; m.attackCD = 0.8f; }
        }
    }
    // Sieg: die gerade getragene Rüstung wird unzerstörbar (und ist wieder wie neu); dazu viele Schwefelkristalle
    void wardenDefeated(const Mob& m, float y) {
        rewardPieces = 0;
        for (Stack& a : inv.armor) {
            ArmorInfo ai;
            if (a.empty() || !armorInfo(a.type, ai)) continue;
            a.dmg = uint16_t((a.dmg & ~ARMOR_DMG_MASK) | ARMOR_UNBREAKABLE);
            ++rewardPieces;
        }
        rewardMsgUntil = clockT + 7.0;
        const int n = 8 + int(mrnd() * 5.f) % 5;
        for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x + (mrnd() - 0.5f) * 2.f, y + 1.f, m.z + (mrnd() - 0.5f) * 2.f);
        for (int k = 0; k < 4; ++k) spawnDropStack(Stack{XITEM, 1, XI_BASALT}, m.x, y + 1.f, m.z);
        spawnDropStack(Stack{XITEM, 1, XI_SULFUR_CORE}, m.x, y + 1.f, m.z);  // ab 1.87 immer genau ein Schwefelkern
        const fortress::Hall h = world.fortressHall((int)std::floor(m.x), (int)std::floor(m.z));
        if (h.ok) { wardensDone.insert(h.key); wardenHpLeft.erase(h.key); }
        sfx.playFx(FX_CLICK, 0.9f);
    }
    void drawRewardMsg() {
        if (clockT >= rewardMsgUntil) return;
        const float a = float(std::min(1.0, rewardMsgUntil - clockT));
        const char* msg = rewardPieces > 0 ? "DEINE RUESTUNG IST JETZT UNZERSTOERBAR" : "DER BASALTKOENIG IST BESIEGT";
        float tp = std::max(2.f, std::floor(H * 0.0048f));
        while (tp > 1.f && textW(msg, tp) > W * 0.92f) tp -= 1.f;
        drawTextShadowC(msg, W * 0.5f, H * 0.24f, tp, 0.85f * a + 0.15f, 0.65f * a + 0.2f, 1.f * a);
    }
    // Nebel über dem Schwefelsud (auch über ausgegossenem in der Oberwelt): grüne Schwaden steigen auf, über weiten Becken dichter
    void updateSudMist(float dt) {
        sudMistT += dt * (lowPerf ? 24.f : 70.f);  // viele Versuche: die meisten treffen keinen Sud
        const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
        int tries = 0;
        int puffs = 0;
        for (const auto& f : fireflies) puffs += f.kind == 2;
        while (sudMistT >= 1.f && tries < 80) {
            sudMistT -= 1.f; ++tries;
            const float a = frand() * 6.2831853f, d = 1.f + 19.f * frand();  // nah dichter als fern
            const int x = px + int(std::cos(a) * d), z = pz + int(std::sin(a) * d);
            if (!world.loaded(x, z)) continue;
            int y = std::min(CY - 2, (int)std::floor(pos.y) + 10);
            const int lo = std::max(1, (int)std::floor(pos.y) - 30);
            while (y > lo && world.get(x, y, z) == AIR) --y;
            if (world.get(x, y, z) != SUD || world.get(x, y + 1, z) != AIR) continue;
            if (puffs >= (lowPerf ? 90 : 220) || fireflies.size() > 320) break;
            ++puffs;
            Firefly q;
            q.p = {x + frand(), y + 0.9f + frand() * 0.5f, z + frand()};
            q.v = {(frand() - 0.5f) * 0.25f, 0.25f + 0.25f * frand(), (frand() - 0.5f) * 0.25f};
            q.life = 5.f + 2.f * frand();
            q.ph = frand() * 6.28f; q.w = 0.9f + 0.8f * frand(); q.kind = 2; q.spore = true;
            fireflies.push_back(q);
        }
        sudMistT = std::min(sudMistT, 3.f);
    }

    void spawnEagles(float dt) {
        eagleSpawnT += dt;
        if (eagleSpawnT < 10.f) return;
        eagleSpawnT = 0.f;
        if (dead || mobs.size() >= 300) return;
        std::vector<wgen::Gen::Island> isl;
        world.islandsNear(pos.x - 110.0, pos.z - 110.0, pos.x + 110.0, pos.z + 110.0, isl);
        if (isl.empty()) return;
        int near = 0;
        for (const Mob& m : mobs) if (m.type == MOB_EAGLE && std::fabs(m.x - pos.x) < 140.f && std::fabs(m.z - pos.z) < 140.f) ++near;
        if (near >= std::min(3, int(isl.size()))) return;
        const auto& is = isl[size_t(mrnd() * float(isl.size())) % isl.size()];
        if (std::hypot(float(is.x) - pos.x, float(is.z) - pos.z) < 20.f) return;  // nicht direkt neben dem Spieler auftauchen
        Mob m;
        m.type = MOB_EAGLE;
        m.hp = MOB_MAX_HP;  // ab 1.67: so viel Leben wie die anderen Tiere (vorher 16)
        if (!eagleSpot(is, m.x, m.y, m.z)) return;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.mode = 0; m.modeT = 4.f + 10.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
    }

    // ===== ab 1.61: Steinschleuder =====
    bool takePebble() {  // einen kleinen Stein aus Hotbar, Inventar oder Rucksack nehmen
        auto take = [](Stack& st) { if (st.empty() || st.type != PEBBLE) return false; if (--st.count == 0) st = Stack(); return true; };
        for (auto& st : inv.slots) if (take(st)) return true;
        for (auto& st : inv.bag) if (take(st)) return true;
        return false;
    }
    // ===== ab 1.67: Zauberstäbe =====
    // Jeder Stab kostet 5 Mana und braucht danach 1 s Pause (bis 1.67: 3 s) (Balken unter dem Platz in der Schnellleiste). Feuer- und Frostkugel
    // fliegen geradeaus bis 16 Blöcke weit; der Blitz trifft sofort (bis 16 Blöcke) und ist als Zickzack-Linie zu sehen.
    // Treffer: 7 Schaden, danach 3 s lang 1 Schaden je Sekunde; Feuer brennt sichtbar, Frost verlangsamt, Blitz lähmt (3 s).
    struct Spell { int kind; float x, y, z, vx, vy, vz, dist; };
    std::vector<Spell> spells;
    struct BoltFx { V3 a, b; float t; uint32_t seed; };
    std::vector<BoltFx> bolts;
    struct DmgNum { float x, y, z, t; int v; };
    std::vector<DmgNum> dmgNums;  // ab 1.67: Schadenszahlen über Tieren
    static int wandKind(uint8_t t) { return t == SULFUR_WAND ? 3 : t - FIRE_WAND; }  // 0 Feuer, 1 Frost, 2 Blitz, ab 1.87 3 Schwefel
    static int kindTile(int k) { return k == 3 ? TILE_EYE0 + 1 : TILE_ITEM0 + (k == 0 ? 118 : k == 1 ? 119 : 120); }  // Kerne als Farbe (Schwefel: die Nebelkugel des Glimmauges)
    // ab 1.87 Schwefelstab: schießt die Nebelkugel des Glimmauges, doppelt so stark wie die anderen Stäbe (140 Schaden), dazu Gift:
    // 60 Schaden über 3 Sekunden (20 je Sekunde, wie das Gift am Schwert)
    static constexpr float SULFUR_WAND_POISON = 6.f * HP_SCALE;
    // ab 1.87: jeder Zauber nutzt den Stab um einen Einsatz ab; verbraucht zerbricht er
    void wearWand(uint8_t t) {
        Stack& w = inv.slots[selected];
        if (w.empty() || w.type != t) return;
        if (++w.dmg >= maxDurability(t)) { w = Stack(); sfx.play(SM_WOOD, SK_BREAK, 0.8f); sfx.playFx(FX_POP, 0.6f); }
        needsSave = true;
    }
    void spawnTileParticles(float x, float y, float z, int tile, int count, float spread, float up, float life, float grav, float size = 0.05f) {
        if (lowPerf) count = std::max(1, count / 3);
        const float invN = 1.f / ATLAS_N;
        for (int i = 0; i < count; ++i) {
            Particle q;
            q.p = {x + (frand() - 0.5f) * spread, y + (frand() - 0.5f) * spread, z + (frand() - 0.5f) * spread};
            q.v = {(frand() - 0.5f) * 2.f * up, up * (0.3f + frand()), (frand() - 0.5f) * 2.f * up};
            q.life = life * (0.6f + 0.6f * frand());
            q.size = size * (0.7f + 0.6f * frand());
            const int rx = 1 + int(frand() * 1.99f), ry = 1 + int(frand() * 1.99f);  // aus der Mitte der Kachel (dort ist Farbe)
            q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
            q.lt = 1.f; q.tl = 1.f; q.grav = grav;
            particles.push_back(q);
        }
        if (particles.size() > 600) particles.erase(particles.begin(), particles.end() - 600);
    }
    void spawnSparkBurst(float x, float y, float z, int n) { spawnTileParticles(x, y + 0.1f, z, kindTile(2), n, 0.5f, 1.6f, 0.45f, 2.f); }
    void castWand(uint8_t t) {
        const int k = wandKind(t);
        if (wandCd[k] > 0.f) return;
        if (!godImmortal) {  // ab 1.87: unendliches Leben und Mana
            if (mana < WAND_MANA) { sfx.playFx(FX_CLICK, 0.25f); return; }
            mana -= WAND_MANA;
        }
        wandCd[k] = WAND_CD;
        swingPh = 0.f;
        if (!spellsLoaded) loadSpellSounds();
        if (k == 3) sfx.play(SM_WATER, SK_STEP, 0.8f);  // ab 1.87 Schwefelstab: das Geräusch der Nebelkugel
        else sfx.playSpell(k, 0.85f);  // ab 1.67: das Zaubergeräusch je Stab
        wearWand(t);
        const V3 d = forward();
        const float ox = pos.x + d.x * 0.5f, oy = pos.y + EYE_H - 0.15f + d.y * 0.5f, oz = pos.z + d.z * 0.5f;
        if (k == 2) {  // Blitz: sofort
            const RayHit rh = world.raycast(ox, oy, oz, d.x, d.y, d.z, WAND_RANGE);
            float blockT = WAND_RANGE;
            if (rh.hit) { const float bx = rh.x + 0.5f - ox, by = rh.y + 0.5f - oy, bz = rh.z + 0.5f - oz; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
            int best = -1;
            float bt = blockT;
            for (size_t i = 0; i < mobs.size(); ++i) {
                const float tt = mobRayHitWide(mobs[i], ox, oy, oz, d.x, d.y, d.z, bt);
                if (tt >= 0.f && tt < bt) { bt = tt; best = int(i); }
            }
            const V3 hit{ox + d.x * bt, oy + d.y * bt, oz + d.z * bt};
            bolts.push_back(BoltFx{V3{ox, oy, oz}, hit, 0.30f, uint32_t(frand() * 1e6f) + 1u});
            spawnTileParticles(hit.x, hit.y, hit.z, kindTile(2), 14, 0.4f, 2.f, 0.4f, 3.f);
            if (best >= 0) { wandHit(size_t(best), 2, d); sfx.playRec(REC_MOBHIT, 0.5f); }
            return;
        }
        const float sp = 22.f;
        spells.push_back(Spell{k, ox, oy, oz, d.x * sp, d.y * sp, d.z * sp, 0.f});
    }
    // Strahl gegen ein Tier, etwas großzügiger als beim Schlagen (Zauber sollen auch knapp vorbei treffen)
    float mobRayHitWide(const Mob& m, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) const {
        float t = mobRayHit(m, ox, oy, oz, dx, dy, dz, maxD);
        if (t >= 0.f) return t;
        const MobInfo& mi = mobInfo(m.type);
        const float cy = m.y + mi.height * mi.scale * 0.5f;
        const float px = m.x - ox, py = cy - oy, pz = m.z - oz;
        const float along = px * dx + py * dy + pz * dz;
        if (along < 0.f || along > maxD) return -1.f;
        const float qx = px - dx * along, qy = py - dy * along, qz = pz - dz * along;
        const float r = mi.radius * mi.scale + 0.45f;
        return qx * qx + qy * qy + qz * qz <= r * r ? along : -1.f;
    }
    void wandHit(size_t i, int k, V3 d) {
        Mob& m = mobs[i];
        if (k == 3) {  // ab 1.87 Schwefelstab: doppelter Treffer, danach Gift statt des normalen Nachschadens
            m.poisonLeft = std::max(m.poisonLeft, SULFUR_WAND_POISON); m.poisonT = 0.f;
            const MobInfo& mi = mobInfo(m.type);
            spawnTileParticles(m.x, m.y + mi.height * mi.scale * 0.6f, m.z, kindTile(3), 18, 0.6f, 1.6f, 0.6f, -0.5f, 0.07f);
            hitMob(i, 2.f * WAND_DMG, V3{d.x, 0.f, d.z}, false);
            return;
        }
        m.dotT = 3.f; m.dotTick = 0.f;
        if (k == 0) m.fireT = 3.f;
        if (k == 1) m.slowT = 3.f;
        if (k == 2) { m.stunT = 3.f; m.speed = 0.f; m.chaseT = 0.f; }
        const MobInfo& mi = mobInfo(m.type);
        spawnTileParticles(m.x, m.y + mi.height * mi.scale * 0.6f, m.z, kindTile(k), 16, 0.6f, 2.f, 0.5f, k == 1 ? 4.f : 1.f);
        hitMob(i, WAND_DMG, V3{d.x, 0.f, d.z}, false);
    }
    void addDmgNum(float x, float y, float z, float dmg) {
        if (dmg <= 0.f) return;
        dmgNums.push_back(DmgNum{x + (frand() - 0.5f) * 0.3f, y, z + (frand() - 0.5f) * 0.3f, 0.f, int(std::lround(dmg))});
        if (dmgNums.size() > 40) dmgNums.erase(dmgNums.begin());
    }
    // Mana, Abklingzeiten, Geschosse, Blitzbilder, Schadenszahlen, Leuchtstäbe (jedes Bild)
    void updateMagic(float dt) {
        mana = godImmortal ? MANA_MAX : std::min(MANA_MAX, mana + MANA_REGEN * (wearsAcc(ACC_MANA) ? ACC_MANA_MUL : 1.f) * dt);  // ab 1.95 Manaquarz-Ring  // ab 1.87 unendliches Mana
        for (float& c : wandCd) c = std::max(0.f, c - dt);
        for (size_t i = 0; i < spells.size();) {
            Spell& sp = spells[i];
            bool gone = false;
            const int sub = 4;
            for (int s = 0; s < sub && !gone; ++s) {
                const float h = dt / sub;
                const float len = std::sqrt(sp.vx * sp.vx + sp.vy * sp.vy + sp.vz * sp.vz) * h;
                if (len < 1e-5f) continue;
                const float dx = sp.vx * h / len, dy = sp.vy * h / len, dz = sp.vz * h / len;
                const RayHit rh = world.raycast(sp.x, sp.y, sp.z, dx, dy, dz, len);
                float blockT = 1e9f;
                if (rh.hit) { const float bx = rh.x + 0.5f - sp.x, by = rh.y + 0.5f - sp.y, bz = rh.z + 0.5f - sp.z; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
                int best = -1;
                float bt = len;
                for (size_t k = 0; k < mobs.size(); ++k) {
                    const float t = mobRayHitWide(mobs[k], sp.x, sp.y, sp.z, dx, dy, dz, len);
                    if (t >= 0.f && t < bt && t <= blockT) { bt = t; best = int(k); }
                }
                if (best >= 0) { wandHit(size_t(best), sp.kind, V3{dx, dy, dz}); gone = true; break; }
                if (rh.hit) {
                    spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 10, 0.3f, 1.5f, 0.4f, sp.kind == 1 ? 6.f : 1.f);
                    gone = true;
                    break;
                }
                sp.x += sp.vx * h; sp.y += sp.vy * h; sp.z += sp.vz * h;
                sp.dist += len;
                if (sp.dist >= WAND_RANGE) { spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 6, 0.3f, 1.f, 0.3f, 1.f); gone = true; }
            }
            if (!gone && sp.kind == 3) { if (frand() < 0.6f) spawnTileParticles(sp.x, sp.y, sp.z, TILE_EYE0 + 1, 1, 0.12f, 0.2f, 0.4f, -0.4f, 0.05f); }  // ab 1.87 Schweif wie die Nebelkugel
            else if (!gone && frand() < 0.8f) spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 1, 0.15f, 0.3f, 0.35f, sp.kind == 1 ? 3.f : -1.f, 0.04f);  // Schweif
            if (gone) { spells[i] = spells.back(); spells.pop_back(); } else ++i;
        }
        for (size_t i = 0; i < bolts.size();) { bolts[i].t -= dt; if (bolts[i].t <= 0.f) { bolts[i] = bolts.back(); bolts.pop_back(); } else ++i; }
        for (size_t i = 0; i < dmgNums.size();) { dmgNums[i].t += dt; if (dmgNums[i].t >= 1.0f) dmgNums.erase(dmgNums.begin() + long(i)); else ++i; }
        updateGlowsticks(dt);
    }
    // Wirkungen der Stäbe auf ein Tier (im Welttakt): Nachschaden, Partikel; true = Tier ist dadurch gestorben
    bool tickMobEffects(size_t i, float dt) {
        Mob& m = mobs[i];
        if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }  // ab 1.95 z. B. durch den Dornenreif gestorben
        m.slowT = std::max(0.f, m.slowT - dt);
        m.stunT = std::max(0.f, m.stunT - dt);
        const MobInfo& mi = mobInfo(m.type);
        const float hy = m.y + mi.height * mi.scale * 0.6f;
        if (m.fireT > 0.f) { m.fireT -= dt; if (frand() < 0.5f) spawnTileParticles(m.x, hy, m.z, kindTile(0), 1, mi.radius * 2.f, 0.6f, 0.5f, -1.5f, 0.06f); }
        if (m.slowT > 0.f && frand() < 0.25f) spawnTileParticles(m.x, hy, m.z, kindTile(1), 1, mi.radius * 2.f, 0.3f, 0.6f, 2.f, 0.045f);
        if (m.stunT > 0.f && frand() < 0.35f) spawnTileParticles(m.x, m.y + mi.height * mi.scale + 0.15f, m.z, kindTile(2), 1, 0.5f, 0.4f, 0.3f, 0.f, 0.04f);
        if (m.poisonLeft > 0.f) {  // Gift: 1 Herz (20) je Sekunde; ab 1.87 für alle Tiere (auch in der Schwefeltiefe), mit Schadenszahl
            m.poisonT += dt;
            if (frand() < 0.3f) spawnTileParticles(m.x, hy, m.z, TILE_EYE0 + 1, 1, mi.radius * 2.f, 0.4f, 0.5f, -0.6f, 0.045f);
            if (m.poisonT >= 1.f) {
                m.poisonT -= 1.f;
                const float dmg = std::min(2.f * HP_SCALE, m.poisonLeft);
                stats.dmgDealt += std::min(dmg, std::max(0.f, m.hp));
                m.hp -= dmg;
                m.poisonLeft -= dmg;
                m.hurt = std::max(m.hurt, 0.2f);
                addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, dmg);
                if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }
            }
        }
        if (m.dotT > 0.f) {
            m.dotT -= dt;
            m.dotTick += dt;
            if (m.dotTick >= 1.f) {
                m.dotTick -= 1.f;
                stats.dmgDealt += std::min(HP_SCALE, std::max(0.f, m.hp));
                m.hp -= HP_SCALE;  // ab 1.69: 10 je Sekunde (vorher 1)
                m.hurt = std::max(m.hurt, 0.2f);
                addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, HP_SCALE);
                if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }
            }
        }
        return false;
    }
    // ===== ab 1.67: Leuchtstäbe =====
    // Werfen (wie einen kleinen Stein, ein paar Meter weit); wo er landet, liegt er als Block GLOWSTICK_B, leuchtet hellblau wie eine
    // Phantomfackel und verschwindet nach 5 Minuten. Antippen bzw. Abbauen hebt ihn wieder auf.
    struct GlowProj { float x, y, z, vx, vy, vz, life; };
    std::vector<GlowProj> glowProj;
    struct GlowLife { int x, y, z; float left; };
    std::vector<GlowLife> glowLife;
    double lastGlowT = -10.0;
    static constexpr float GLOW_LIFE = 300.f;
    void throwGlowstick() {
        if (clockT - lastGlowT < 0.35) return;
        Stack& st = inv.slots[selected];
        if (st.empty() || st.type != GLOWSTICK) return;
        lastGlowT = clockT;
        if (--st.count == 0) st = Stack();  // ab 1.68 immer verbraucht (vorher im Modus "alle Rohstoffe" nicht)
        const V3 d = forward();
        GlowProj g;
        g.x = pos.x + d.x * 0.4f; g.y = pos.y + EYE_H - 0.15f + d.y * 0.4f; g.z = pos.z + d.z * 0.4f;
        const float sp = 11.f;
        g.vx = d.x * sp; g.vy = d.y * sp + 2.5f; g.vz = d.z * sp; g.life = 6.f;
        glowProj.push_back(g);
        swingPh = 0.f;
        sfx.playFx(FX_CLICK, 0.5f);
        needsSave = true;
    }
    bool placeGlowstick(float fx, float fy, float fz) {  // an der Stelle ablegen (fällt bis zum Boden)
        const int x = (int)std::floor(fx), z = (int)std::floor(fz);
        int y = (int)std::floor(fy);
        if (y < 1 || y >= CY) return false;
        for (int k = 0; k < 40 && y > 1 && world.get(x, y, z) == AIR && !solid(x, y - 1, z); ++k) --y;
        const uint8_t here = world.get(x, y, z);
        if (here != AIR && here != WILD_GRASS) return false;
        if (!solid(x, y - 1, z) || isTorch(world.get(x, y - 1, z))) return false;
        world.set(x, y, z, GLOWSTICK_B, uint8_t(int(frand() * 3.99f)));  // Zustand: Lage (gedreht)
        glowLife.push_back(GlowLife{x, y, z, GLOW_LIFE});
        lastEditT = now();
        needsSave = true;
        return true;
    }
    void updateGlowsticks(float dt) {
        for (size_t i = 0; i < glowProj.size();) {
            GlowProj& g = glowProj[i];
            g.life -= dt;
            bool done = g.life <= 0.f;
            const int sub = 4;
            for (int s = 0; s < sub && !done; ++s) {
                const float h = dt / sub;
                g.vy -= 18.f * h;
                const float nx = g.x + g.vx * h, ny = g.y + g.vy * h, nz = g.z + g.vz * h;
                if (solid((int)std::floor(nx), (int)std::floor(ny), (int)std::floor(nz)) || isLiquid(world.get((int)std::floor(nx), (int)std::floor(ny), (int)std::floor(nz)))) {
                    if (!placeGlowstick(g.x, g.y, g.z)) spawnDrop(GLOWSTICK, g.x, g.y, g.z);  // kein Platz: liegt als Gegenstand da
                    done = true;
                    break;
                }
                g.x = nx; g.y = ny; g.z = nz;
            }
            if (!done && frand() < 0.5f) spawnTileParticles(g.x, g.y, g.z, TILE_ITEM0 + 128, 1, 0.1f, 0.2f, 0.3f, 0.f, 0.03f);
            if (done) { glowProj[i] = glowProj.back(); glowProj.pop_back(); } else ++i;
        }
        for (size_t i = 0; i < glowLife.size();) {
            GlowLife& g = glowLife[i];
            g.left -= dt;
            if (world.get(g.x, g.y, g.z) != GLOWSTICK_B && world.loaded(g.x, g.z)) { glowLife[i] = glowLife.back(); glowLife.pop_back(); continue; }  // aufgehoben
            if (g.left <= 0.f && world.loaded(g.x, g.z)) {
                world.set(g.x, g.y, g.z, AIR);
                spawnTileParticles(g.x + 0.5f, g.y + 0.1f, g.z + 0.5f, TILE_ITEM0 + 128, 6, 0.4f, 0.6f, 0.4f, 1.f, 0.035f);
                needsSave = true;
                glowLife[i] = glowLife.back(); glowLife.pop_back();
                continue;
            }
            ++i;
        }
    }
    void serializeGlowsticks(std::vector<uint8_t>& d) const {
        putU32(d, uint32_t(glowLife.size()));
        for (const GlowLife& g : glowLife) { putU32(d, uint32_t(g.x)); putU32(d, uint32_t(g.y)); putU32(d, uint32_t(g.z)); putF32(d, g.left); }
    }
    void deserializeGlowsticks(const uint8_t* p, const uint8_t* e) {
        glowLife.clear();
        uint32_t n;
        if (!getU32(p, e, n) || n > 100000) return;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t x, y, z; float l;
            if (!getU32(p, e, x) || !getU32(p, e, y) || !getU32(p, e, z) || !getF32(p, e, l)) return;
            glowLife.push_back(GlowLife{int(x), int(y), int(z), std::isfinite(l) ? std::max(0.f, std::min(GLOW_LIFE, l)) : GLOW_LIFE});
        }
    }
    // ab 1.67: leuchtende Würfel für Zauber, Blitze und fliegende Leuchtstäbe (warm = Fackellicht, kalt = hellblaues Licht)
    void addGlowCube(std::vector<Vertex>& V, float x, float y, float z, float h, int tile, float warm, float cold) {
        Mob dm;
        dm.x = x; dm.y = y; dm.z = z; dm.yaw = 0.f;
        MobPart pp{{-h, -h, -h, h, h, h}, {tile, tile, tile, tile, tile, tile}, 0.f, 0.f, 0.f, -1, 0.f};
        pp.texel = 16.f; pp.anchor = 2;
        const size_t v0 = V.size();
        mobAddPart(V, pp, dm, 1.f, 0.f, 1.f, warm);
        for (size_t k = v0; k < V.size(); ++k) { V[k].sky = 1.f; V[k].torch = warm; V[k].blue = cold; }
    }
    void addMagicMeshes(std::vector<Vertex>& V) {
        for (const Spell& sp : spells) {
            if (sp.kind == 3) { addGlowCube(V, sp.x, sp.y, sp.z, 0.17f + 0.02f * std::sin(float(clockT) * 20.f), TILE_EYE0 + 1, 0.6f, 0.f); continue; }  // ab 1.87 wie die Nebelkugel
            const float pulse = 0.16f + 0.03f * std::sin(float(clockT) * 30.f);
            addGlowCube(V, sp.x, sp.y, sp.z, pulse, kindTile(sp.kind), sp.kind == 0 ? 1.f : 0.f, sp.kind == 1 ? 1.f : 0.f);
        }
        for (const GlowProj& g : glowProj) addGlowCube(V, g.x, g.y, g.z, 0.07f, TILE_ITEM0 + 128, 0.f, 1.f);
        for (const MistOrb& o : mistOrbs) addGlowCube(V, o.p.x, o.p.y, o.p.z, (0.17f + 0.02f * std::sin(float(clockT) * 20.f)) * o.size, TILE_EYE0 + 1, 0.6f, 0.f);  // ab 1.85 größer beim Basaltkönig  // ab 1.81 Nebelkugeln
        for (const BoltFx& b : bolts) {  // Zickzack aus kleinen Würfeln, flackert (jedes Bild neu verschoben)
            const V3 d = b.b - b.a;
            const float len = std::sqrt(dot(d, d));
            if (len < 0.1f) continue;
            const V3 f = d * (1.f / len);
            V3 s1 = normalize(cross(f, V3{0, 1, 0}));
            if (dot(s1, s1) < 0.5f) s1 = V3{1, 0, 0};
            const V3 s2 = cross(f, s1);
            uint32_t r = b.seed ^ uint32_t(clockT * 25.0) * 2654435761u;
            auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return float(r & 0xFFFF) / 65535.f - 0.5f; };
            const int N = std::max(3, int(len / 1.2f));
            V3 prev = b.a;
            for (int i = 1; i <= N; ++i) {
                const float t = float(i) / float(N);
                V3 p = b.a + d * t;
                if (i < N) p = p + s1 * (rnd() * 0.7f) + s2 * (rnd() * 0.7f);
                const V3 seg = p - prev;
                const float sl = std::sqrt(dot(seg, seg));
                const int n = std::max(1, int(sl / 0.12f));
                for (int k = 0; k < n; ++k) { const V3 q = prev + seg * (float(k) / float(n)); addGlowCube(V, q.x, q.y, q.z, 0.045f, kindTile(2), 1.f, 1.f); }
                prev = p;
            }
        }
    }
    void shootSlingshot() {
        if (clockT - lastShotT < 1.0) return;  // eine Sekunde Pause zwischen zwei Schüssen
        if (!takePebble()) { sfx.playFx(FX_CLICK, 0.25f); return; }
        lastShotT = clockT;
        const V3 d = forward();
        Pebble pb;
        pb.x = pos.x + d.x * 0.4f; pb.y = pos.y + EYE_H - 0.1f + d.y * 0.4f; pb.z = pos.z + d.z * 0.4f;
        const float sp = 26.f;  // Blöcke/s
        pb.vx = d.x * sp; pb.vy = d.y * sp; pb.vz = d.z * sp; pb.life = 3.f;
        pebbles.push_back(pb);
        sfx.playFx(FX_CLICK, 0.7f);
        swingPh = 0.f;
        needsSave = true;
    }
    void updatePebbles(float dt) {
        for (size_t i = 0; i < pebbles.size();) {
            Pebble& p = pebbles[i];
            bool gone = false;
            p.life -= dt;
            const int sub = 4;
            for (int s = 0; s < sub && !gone; ++s) {
                const float h = dt / sub;
                p.vy -= 7.f * h;  // fällt leicht, je weiter er fliegt
                const float len = std::sqrt(p.vx * p.vx + p.vy * p.vy + p.vz * p.vz) * h;
                if (len < 1e-5f) continue;
                const float dx = p.vx * h / len, dy = p.vy * h / len, dz = p.vz * h / len;
                // Tier getroffen? (näher als ein Block auf dem Weg)
                const RayHit rh = world.raycast(p.x, p.y, p.z, dx, dy, dz, len);
                float blockT = rh.hit ? 0.f : 1e9f;
                if (rh.hit) { const float bx = rh.x + 0.5f - p.x, by = rh.y + 0.5f - p.y, bz = rh.z + 0.5f - p.z; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
                int best = -1;
                float bt = len;
                for (size_t k = 0; k < mobs.size(); ++k) {
                    const float t = mobRayHit(mobs[k], p.x, p.y, p.z, dx, dy, dz, len);
                    if (t >= 0.f && t < bt && t <= blockT) { bt = t; best = int(k); }
                }
                if (best >= 0) {
                    hitMob(size_t(best), 4.f, V3{dx, 0.f, dz}, false);  // 2 HP
                    gone = true;
                } else if (rh.hit) {
                    spawnBreakParticles(rh.x, rh.y, rh.z, COBBLE, 2);
                    sfx.play(SM_STONE, SK_HIT, 0.35f);
                    gone = true;
                } else { p.x += p.vx * h; p.y += p.vy * h; p.z += p.vz * h; }
            }
            if (gone || p.life <= 0.f || p.y < -10.f) { pebbles[i] = pebbles.back(); pebbles.pop_back(); continue; }
            ++i;
        }
    }

    // ===== ab 1.61: Heißluftballon =====
    // ab 1.65: Wasser (und Lava) ist für den Ballon wie fester Boden: er setzt auf der Wasseroberfläche auf und taucht nicht ein
    bool balloonSolid(int x, int y, int z) const { return solid(x, y, z) || isLiquid(world.get(x, y, z)); }
    void moveBalloon(float dt) {
        if (balloons[size_t(riding)].isRaft()) { moveRaft(dt); return; }  // ab 1.74
        Balloon& b = balloons[size_t(riding)];
        auto solidF = [&](int x, int y, int z) { return balloonSolid(x, y, z); };
        auto liquidF = [&](int x, int y, int z) { return isLiquid(world.get(x, y, z)); };
        for (int k = 0; k < 12 && balloonBlocked(liquidF, b.x, b.y, b.z) && b.y + BAL_TOP < float(CY) - 0.1f; ++k)
            b.y = std::floor(b.y) + 1.f;  // steckt (z. B. aus älteren Spielständen) im Wasser: auf die Oberfläche heben
        const float fwd = -moveY, str = moveX;
        const float vx = (std::sin(yaw) * fwd + std::cos(yaw) * str) * BAL_HSPEED;
        const float vz = (-std::cos(yaw) * fwd + std::sin(yaw) * str) * BAL_HSPEED;
        const float vyB = balVert * BAL_VSPEED;
        const int steps = std::max(1, int(std::ceil(dt / 0.02f)));
        const float h = dt / float(steps);
        const float bx0 = b.x, bz0 = b.z;
        for (int k = 0; k < steps; ++k) {
            if (vx != 0.f && !balloonBlocked(solidF, b.x + vx * h, b.y, b.z)) b.x += vx * h;
            if (vz != 0.f && !balloonBlocked(solidF, b.x, b.y, b.z + vz * h)) b.z += vz * h;
            const float ny = std::min(float(CY) - BAL_TOP - 0.05f, std::max(0.5f, b.y + vyB * h));
            if (vyB != 0.f && !balloonBlocked(solidF, b.x, ny, b.z)) b.y = ny;
        }
        stats.ballooned += std::hypot(b.x - bx0, b.z - bz0);  // ab 1.66: Statistik (waagerecht geflogene Strecke)
        pos = {b.x, b.y + BAL_FLOOR, b.z};
        vy = 0.f; onGround = true; fallPeak = pos.y;
        bobAmp += (0.f - bobAmp) * std::min(1.f, dt * 8.f);
        if (vx != 0.f || vz != 0.f || vyB != 0.f) needsSave = true;
    }
    // Ballon im Blick (ganzer Ballon, im Korb sitzend nur der eigene Korb); Entfernung oder -1
    int balloonAtRay(const V3& e, const V3& d, float maxD, float& t) const {
        int best = -1;
        t = maxD;
        for (size_t i = 0; i < balloons.size(); ++i) {
            const float h = balloons[i].isRaft() ? raftRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD, int(i) != riding)  // ab 1.74 Floß (darauf: nur das Deck)
                          : int(i) == riding ? basketRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD)
                                             : balloonRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD);
            if (h >= 0.f && h < t) { t = h; best = int(i); }
        }
        return best;
    }
    float blockRayDist(const V3& e, const RayHit& h) const {
        if (!h.hit) return 1e9f;
        const float bx = h.x + 0.5f - e.x, by = h.y + 0.5f - e.y, bz = h.z + 0.5f - e.z;
        return std::sqrt(bx * bx + by * by + bz * bz) - 0.5f;
    }
    // ----- ab 1.69 Sitzen -----
    static constexpr float SIT_EYE = 0.80f;  // Augenhöhe über der Sitzfläche
    V3 seatPos(int x, int y, int z) const {
        const uint8_t b = world.get(x, y, z);
        const int k = isFurnB(b) ? furnKind(b) : int(FK_CHAIR);
        const float lz = k == FK_BENCH ? 7.f / 16.f : (k == FK_COUCH ? 7.75f / 16.f : 0.5f);  // Mitte der Sitzfläche (lokal)
        const Box q = furn::rot(Box{0.5f, 0.f, lz, 0.5f, 0.f, lz}, furnFacing(world.getMeta(x, y, z)));
        return {x + q.x0, y + furn::seatHeight(k) + SIT_EYE - EYE_H, z + q.z0};
    }
    void sitDown(int x, int y, int z) {
        if (riding >= 0) return;
        seated = true; seatX = x; seatY = y; seatZ = z;
        pos = seatPos(x, y, z);
        yaw = float(furnFacing(world.getMeta(x, y, z))) * 1.5707963f;  // Blick nach vorn, aus dem Möbel heraus
        vy = 0.f; fallPeak = pos.y;
        mbValid = false;
        sfx.play(SM_WOOD, SK_PLACE, 0.6f);
    }
    void standUp() {
        if (!seated) return;
        seated = false;
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const uint8_t b = world.get(seatX, seatY, seatZ);
        const int f = isFurnB(b) ? furnFacing(world.getMeta(seatX, seatY, seatZ)) : 0;
        // erst vor das Möbel, dann zu den Seiten, nach hinten, zuletzt obendrauf
        for (int k : {0, 1, 3, 2}) {
            const int d = (f + k) & 3;
            const float x = seatX + 0.5f + DX[d], z = seatZ + 0.5f + DZ[d];
            for (float dy : {0.f, 1.f}) {
                const float y = float(seatY) + dy;
                if (!collides(x, y, z)) { pos = {x, y, z}; vy = 0.f; fallPeak = pos.y; sfx.play(SM_WOOD, SK_PLACE, 0.5f); return; }
            }
        }
        pos = {seatX + 0.5f, float(seatY) + 1.01f, seatZ + 0.5f};
        vy = 0.f; fallPeak = pos.y;
    }
    void mountBalloon(int i) {
        if (seated) standUp();
        riding = i;
        const Balloon& b = balloons[size_t(i)];
        pos = b.isRaft() ? raftDeckPos(b) : V3{b.x, b.y + BAL_FLOOR, b.z};
        vy = 0.f; fallPeak = pos.y;
        sfx.play(SM_WOOD, SK_PLACE, 0.7f);
        if (b.isRaft()) sfx.play(SM_WATER, SK_LAND, 0.35f);
        needsSave = true;
    }
    void dismountBalloon() {
        if (riding < 0) return;
        const Balloon& b = balloons[size_t(riding)];
        riding = -1;
        if (b.isRaft()) { dismountRaft(b); return; }  // ab 1.74
        // neben den Korb stellen (die Seite, in die man schaut, zuerst); kein Platz: oben auf den Rand
        const V3 f = forward();
        const float a0 = std::atan2(f.z, f.x);
        for (int k = 0; k < 8; ++k) {
            const float a = a0 + float(k) * 0.785398f, r = BAL_BASKET + BODY_R + 0.15f;
            const float x = b.x + std::cos(a) * r, z = b.z + std::sin(a) * r;
            for (float dy : {0.f, 1.f, -1.f}) {
                const float y = b.y + dy;
                if (!collides(x, y, z)) { pos = {x, y, z}; vy = 0.f; fallPeak = pos.y; sfx.play(SM_WOOD, SK_PLACE, 0.6f); needsSave = true; return; }
            }
        }
        pos = {b.x, b.y + BAL_RIM + 0.01f, b.z};
        vy = 0.f; fallPeak = pos.y;
        needsSave = true;
    }
    bool placeBalloon(const RayHit& h) {  // Ballon in die angetippte Zelle setzen, wenn ringsum genug Platz ist
        if (!h.hit) return false;
        const int bx = h.x + h.nx, by = h.y + h.ny, bz = h.z + h.nz;
        Balloon b;
        b.x = bx + 0.5f; b.y = float(by); b.z = bz + 0.5f;
        auto solidF = [&](int x, int y, int z) { return balloonSolid(x, y, z) || isLiquid(world.get(x, y, z)); };
        if (b.y + BAL_TOP > float(CY) || balloonBlocked(solidF, b.x, b.y, b.z)) { sfx.playFx(FX_CLICK, 0.25f); return true; }  // zu eng
        for (const Balloon& o : balloons)
            if (std::fabs(o.x - b.x) < 2.f * BAL_ENV_R && std::fabs(o.z - b.z) < 2.f * BAL_ENV_R && std::fabs(o.y - b.y) < BAL_TOP) { sfx.playFx(FX_CLICK, 0.25f); return true; }
        balloons.push_back(b);
        inv.consume(selected);
        ++stats.placed; ++stats.placedBy[BALLOON];
        sfx.play(SM_WOOD, SK_PLACE, 0.9f);
        swingPh = 0.f;
        needsSave = true;
        return true;
    }
    void breakBalloon(int i) {  // abgebaut: zurück ins Inventar (voll: fällt als Gegenstand heraus)
        const Balloon b = balloons[size_t(i)];
        balloons.erase(balloons.begin() + i);
        if (riding == i) riding = -1; else if (riding > i) --riding;
        const Stack item{BALLOON, 1, b.isRaft() ? raftDmg(b.wood) : uint16_t(0)};  // ab 1.74 Floß mit Holzart
        if (!inv.addStack(item)) spawnDropStack(item, b.x, b.y + 0.5f, b.z);
        ++stats.mined;
        sfx.play(SM_WOOD, SK_BREAK, 0.9f);
        needsSave = true;
    }
    // ===== ab 1.74 Floß =====
    // Schaukeln: leichtes Auf und Ab, beim Fahren etwas mehr
    float raftBob(const Balloon& b) const { return 0.025f * std::sin(float(clockT) * 1.7f + b.x * 0.7f + b.z * 0.4f) * (1.f + std::min(1.f, b.speed / RAFT_SPEED)); }
    float raftRoll(const Balloon& b) const { return 0.035f * std::sin(float(clockT) * 1.3f + b.z * 0.5f); }
    V3 raftDeckPos(const Balloon& b) const {  // Platz des Spielers: ab 1.75 vorn am Bug, vor dem Mast (das Segel verdeckte sonst die Sicht nach vorn)
        float wx, wz;
        raftPoint(b, 0.f, -0.52f, wx, wz);
        return {wx, b.y + RAFT_DECK + raftBob(b), wz};
    }
    static bool raftLiquid(uint8_t b) { return b == WATER || b == SUD; }  // ab 1.82 schwimmt das Floß auch auf Schwefelsud
    // Wasseroberfläche (Quelle 0,9 hoch) in der Spalte bei (x, z) nahe der Höhe y; -1 = kein Wasser
    float waterTopAt(float x, float y, float z) const {
        const int ix = (int)std::floor(x), iz = (int)std::floor(z), iy = (int)std::floor(y);
        for (int yy = iy + 1; yy >= iy - 2; --yy) {
            if (yy < 0 || yy + 1 >= CY) continue;
            if (raftLiquid(world.get(ix, yy, iz)) && !raftLiquid(world.get(ix, yy + 1, iz))) return float(yy) + 0.9f;
        }
        return -1.f;
    }
    // Passt das Floß (lokale Ecken und Mitte) mit Ausrichtung yaw bei (x, z) auf das Wasser der Ebene wy (Zelle mit der Oberfläche)?
    bool raftWaterOk(float x, float z, float yaw, int wy) const {
        Balloon t; t.x = x; t.z = z; t.yaw = yaw;
        static const float P[9][2] = {{0, 0}, {-0.62f, -0.88f}, {0.62f, -0.88f}, {-0.62f, 0.88f}, {0.62f, 0.88f}, {0, -0.92f}, {0, 0.92f}, {-0.68f, 0}, {0.68f, 0}};
        for (const auto& p : P) {
            float wx, wz;
            raftPoint(t, p[0], p[1], wx, wz);
            const int ix = (int)std::floor(wx), iz = (int)std::floor(wz);
            if (!raftLiquid(world.get(ix, wy, iz))) return false;                  // Land oder Ufer
            if (solid(ix, wy + 1, iz) || solid(ix, wy + 2, iz)) return false;   // Brücke, Steg, Felsen über dem Wasser
        }
        return true;
    }
    void moveRaft(float dt) {
        Balloon& b = balloons[size_t(riding)];
        const float fwd = -moveY, str = moveX;
        const float tvx = (std::sin(yaw) * fwd + std::cos(yaw) * str) * RAFT_SPEED;
        const float tvz = (-std::cos(yaw) * fwd + std::sin(yaw) * str) * RAFT_SPEED;
        // träge: beschleunigt und gleitet aus wie ein Floß
        const float k = std::min(1.f, dt * ((tvx != 0.f || tvz != 0.f) ? 1.8f : 0.9f));
        float vx = b.vx + (tvx - b.vx) * k, vz = b.vz + (tvz - b.vz) * k;
        const int wy = (int)std::floor(b.y + RAFT_SINK - 0.05f);
        const float x0 = b.x, z0 = b.z;
        const int steps = std::max(1, int(std::ceil(dt / 0.02f)));
        const float h = dt / float(steps);
        for (int s2 = 0; s2 < steps; ++s2) {
            if (vx != 0.f) { if (raftWaterOk(b.x + vx * h, b.z, b.yaw, wy)) b.x += vx * h; else vx = 0.f; }
            if (vz != 0.f) { if (raftWaterOk(b.x, b.z + vz * h, b.yaw, wy)) b.z += vz * h; else vz = 0.f; }
        }
        b.vx = vx; b.vz = vz;
        b.speed = std::hypot(vx, vz);
        if (b.speed > 0.4f) {  // Bug dreht sich langsam in die Fahrtrichtung (wenn es dabei passt)
            const float want = std::atan2(vx, -vz);
            float dyaw = want - b.yaw;
            while (dyaw > 3.14159265f) dyaw -= 6.2831853f;
            while (dyaw < -3.14159265f) dyaw += 6.2831853f;
            const float turn = std::max(-dt * 1.6f, std::min(dt * 1.6f, dyaw));
            if (std::fabs(turn) > 1e-4f && raftWaterOk(b.x, b.z, b.yaw + turn, wy)) b.yaw += turn;
        }
        const float top = waterTopAt(b.x, b.y + RAFT_SINK, b.z);
        if (top > 0.f) b.y += (top - RAFT_SINK - b.y) * std::min(1.f, dt * 5.f);
        const float moved = std::hypot(b.x - x0, b.z - z0);
        stats.rafted += moved;
        // Geräusche: Plätschern am Bug, je schneller desto öfter; ab und zu knarrt das Holz
        b.splashT -= dt;
        if (b.speed > 0.35f && b.splashT <= 0.f) {
            const float f = std::min(1.f, b.speed / RAFT_SPEED);
            sfx.mixer.play(sfx.bank.raftLap[int(frand() * 3.99f)], (0.22f + 0.22f * f) * sfx.cat[SoundSystem::SC_AMBIENT], 0.94f + 0.12f * frand());  // ab 1.75 weiches Plätschern
            if (frand() < 0.18f) sfx.play(SM_WOOD, SK_STEP, 0.18f);
            b.splashT = 0.62f - 0.30f * f;
            if (frand() < 0.5f) { float sx, sz; raftPoint(b, (frand() - 0.5f) * 1.2f, -RAFT_HL - 0.05f, sx, sz); splash(sx, b.y + RAFT_SINK, sz, 2); }
        }
        pos = raftDeckPos(b);
        vy = 0.f; onGround = true; fallPeak = pos.y;
        bobAmp += (0.f - bobAmp) * std::min(1.f, dt * 8.f);
        if (moved > 0.f) needsSave = true;
    }
    void dismountRaft(const Balloon& b) {
        // erst ans Ufer (fester Boden unter den Füßen, die Seite in Blickrichtung zuerst), sonst neben das Floß ins Wasser
        const V3 f = forward();
        const float a0 = std::atan2(f.z, f.x);
        for (int pass = 0; pass < 2; ++pass)
            for (int k = 0; k < 16; ++k) {
                const float a = a0 + float(k) * 0.3926991f;
                for (float r : {RAFT_HL + BODY_R + 0.25f, RAFT_HL + BODY_R + 1.1f}) {
                    const float x = b.x + std::cos(a) * r, z = b.z + std::sin(a) * r;
                    for (float dy : {0.f, 1.f, -1.f}) {
                        const float y = std::floor(b.y + RAFT_DECK + 0.5f) + dy;
                        if (collides(x, y, z)) continue;
                        const bool ground = solid((int)std::floor(x), (int)std::floor(y) - 1, (int)std::floor(z));
                        if (pass == 0 && !ground) continue;
                        pos = {x, y, z}; vy = 0.f; fallPeak = pos.y;
                        sfx.play(pass == 0 ? SM_WOOD : SM_WATER, pass == 0 ? SK_PLACE : SK_LAND, 0.6f);
                        needsSave = true;
                        return;
                    }
                }
            }
        pos = raftDeckPos(b); pos.y += 0.05f;  // nirgends Platz: auf dem Deck bleiben (ausgestiegen)
        vy = 0.f; fallPeak = pos.y;
        needsSave = true;
    }
    // Floß setzen: auf die erste Wasseroberfläche im Blick (bis 6 Blöcke), quer zum Blick ausgerichtet wie der Spieler
    bool placeRaft(const V3& e, const V3& d) {
        int wx = 0, wy = -1, wz = 0;
        for (float t = 0.f; t < 6.f; t += 0.05f) {
            const int x = (int)std::floor(e.x + d.x * t), y = (int)std::floor(e.y + d.y * t), z = (int)std::floor(e.z + d.z * t);
            if (y < 0 || y + 1 >= CY) break;
            const uint8_t bl = world.get(x, y, z);
            if (raftLiquid(bl)) { int top = y; while (top + 1 < CY && raftLiquid(world.get(x, top + 1, z))) ++top; wx = x; wy = top; wz = z; break; }
            if (solid(x, y, z)) break;
        }
        if (wy < 0) { sfx.playFx(FX_CLICK, 0.25f); return false; }
        Balloon b;
        b.kind = 1; b.wood = uint8_t(raftWood(inv.slots[selected].dmg));
        b.x = wx + 0.5f; b.z = wz + 0.5f; b.y = float(wy) + 0.9f - RAFT_SINK;
        b.yaw = std::round(yaw / 1.5707963f) * 1.5707963f;  // gerade zum Blick (in Vierteldrehungen)
        bool ok = raftWaterOk(b.x, b.z, b.yaw, wy);
        if (!ok) { b.yaw += 1.5707963f; ok = raftWaterOk(b.x, b.z, b.yaw, wy); }  // quer passt es vielleicht
        for (const Balloon& o : balloons) if (o.isRaft() && std::hypot(o.x - b.x, o.z - b.z) < 2.0f && std::fabs(o.y - b.y) < 1.f) ok = false;
        if (!ok) { sfx.playFx(FX_CLICK, 0.25f); return true; }  // zu eng oder kein offenes Wasser
        balloons.push_back(b);
        inv.consume(selected);
        ++stats.placed; ++stats.placedBy[BALLOON];
        sfx.play(SM_WATER, SK_LAND, 0.7f);
        sfx.play(SM_WOOD, SK_PLACE, 0.6f);
        splash(b.x, b.y + RAFT_SINK, b.z, 8);
        swingPh = 0.f;
        needsSave = true;
        return true;
    }
    // ab 1.61 Außenperspektive: bis 4 Blöcke hinter den Kopf, aber nie in einen Block hinein
    V3 thirdPersonCam(V3 eye, V3 fwd, bool front = false) const {  // front (ab 1.62): vor dem Gesicht, Blick zurück auf den Spieler
        float d = 0.f;
        const V3 dir = front ? fwd : fwd * -1.f;
        while (d < 4.f) {
            const float nd = d + 0.1f;
            bool hit = false;
            const V3 p = eye + dir * nd;
            static const float O[7][3] = {{0, 0, 0}, {0.2f, 0, 0}, {-0.2f, 0, 0}, {0, 0.2f, 0}, {0, -0.2f, 0}, {0, 0, 0.2f}, {0, 0, -0.2f}};
            for (int k = 0; k < 7 && !hit; ++k)  // kleiner Abstand ringsum, damit die Kamera nicht in der Wand steckt
                if (solid((int)std::floor(p.x + O[k][0]), (int)std::floor(p.y + O[k][1]), (int)std::floor(p.z + O[k][2]))) hit = true;
            if (hit) break;
            d = nd;
        }
        return eye + dir * d;
    }
    // ===== Tiere: ab 1.66 wieder auf dem Prozessor gebaut (wie bis 1.64), aber gebündelt =====
    // 1.65 hatte die Tiere als Instanzen auf der Grafikkarte; auf manchen Handys zerfiel das zu riesigen, sich drehenden
    // Flächen mit Tier-Texturen. Jetzt werden alle Tiere einer Färbung (normal, getroffen, vergiftet) in einen Puffer gebaut
    // und in höchstens drei Zeichenaufrufen gezeichnet - mit genau dem Ecken-Format, das auch Ballons und Hand benutzen.
    std::vector<Vertex> mobVerts[3];  // normal, getroffen (rot), vergiftet (grün)
    std::vector<Vertex> mobTmp;
    int mobDrawCalls = 0;  // (für Tests)
    void collectMobVerts(const Frustum* fr, float maxD) {
        for (auto& v : mobVerts) v.clear();
        for (const Mob& m0 : mobs) {
            const Mob m = interpMob(m0);  // ab 1.55: zwischen den Welttakten weich gezeichnet
            const float dx = m.x - pos.x, dz = m.z - pos.z;
            if (dx * dx + dz * dz > maxD * maxD) continue;
            if (m.type != MOB_EAGLE && (std::fabs(dx) >= MOB_RANGE || std::fabs(dz) >= MOB_RANGE)) continue;  // ab 1.36: außerhalb von 4 Chunks gar nicht da (Adler ab 1.61 weiter)
            if (fr && !fr->box(m.x - 2.5f, m.y - 1.5f, m.z - 2.5f, m.x + 2.5f, m.y + 3.5f, m.z + 2.5f)) continue;  // ab 1.65: außerhalb des Blickfelds
            float light, torchL, blueL;
            mobLight(m0, m, light, torchL, blueL);
            mobTmp.clear();
            mobMesh(m, float(clockT), light, mobTmp, torchL);
            if (mobTmp.empty()) continue;
            if (m.type == MOB_GHOST) blueL = std::max(blueL, 0.55f);  // der Geist schimmert selbst hellblau (auch nachts gut zu sehen)
            for (Vertex& v : mobTmp) { v.sky = light; if (blueL > 0.f) v.blue = blueL; }  // ab 1.56: Himmelsanteil wie bei Blöcken
            const int cat = m.hurt > 0.f ? 1 : (m.poisonLeft > 0.f ? 2 : 0);
            mobVerts[cat].insert(mobVerts[cat].end(), mobTmp.begin(), mobTmp.end());
        }
    }
    void drawMobVerts(const Frustum& fr, float maxD) {
        collectMobVerts(&fr, maxD);
        mobDrawCalls = 0;
        static const float TINT[3][3] = {{1.f, 1.f, 1.f}, {1.f, 0.45f, 0.45f}, {0.7f, 1.f, 0.6f}};
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        for (int c = 0; c < 3; ++c) {
            const auto& V = mobVerts[c];
            if (V.empty()) continue;
            glUniform3f(uTint, TINT[c][0], TINT[c][1], TINT[c][2]);
            for (int i = 0; i < 6; ++i) glEnableVertexAttribArray(GLuint(i));
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].sky);
            glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].blue);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
            glDisableVertexAttribArray(5);
            ++mobDrawCalls;
        }
        glUniform3f(uTint, 1.f, 1.f, 1.f);
    }
    void drawMobs(const Frustum& fr) {
        static std::vector<Vertex> V;
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glDisable(GL_CULL_FACE);
        const float maxD = fullR() * 16.f;
        drawMobVerts(fr, maxD);  // ab 1.66: alle Tiere in höchstens drei Zeichenaufrufen (auf dem Prozessor gebaut)
        if (!corpses.empty()) {  // ab 1.79 kippende, verblassende Tiere
            static std::vector<Vertex> CV;
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            for (int i = 0; i < 6; ++i) glEnableVertexAttribArray(GLuint(i));
            for (const Corpse& c : corpses) {
                float alpha;
                corpsePose(c, CV, alpha);
                if (CV.empty() || alpha <= 0.01f) continue;
                glUniform1f(uAlpha, alpha);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].x);
                glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].u);
                glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].shade);
                glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].torch);
                glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].sky);
                glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &CV[0].blue);
                glDrawArrays(GL_TRIANGLES, 0, (GLsizei)CV.size());
            }
            glDisableVertexAttribArray(5);
            glUniform1f(uAlpha, 1.f);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }
        // ab 1.61: Heißluftballons und fliegende Steine der Steinschleuder, in der Außenperspektive der Spieler selbst
        V.clear();
        if (thirdPersonOn() && !dead) {
            float light, torchL, blueL;
            approxLight(pos.x, pos.y + 1.f, pos.z, light, torchL, blueL);
            const size_t v0 = V.size();
            const float tl = std::max(torchL, handLightKind() > 0.f ? 0.5f : 0.f);
            const Stack& held = inv.slots[selected];
            playerMesh(pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty());
            {   // ab 1.67: Rüstung sichtbar
                int at[4];
                for (int k = 0; k < 4; ++k) { ArmorInfo ai; at[k] = (!inv.armor[k].empty() && armorInfo(inv.armor[k].type, ai)) ? TILE_ITEM0 + 131 + ai.tier : -1; }
                // ab 1.85: unzerstörbare Teile einzeln, damit ihre Ecken schimmern (violettes Licht, ein wandernder Glanzstreifen)
                int plain[4], shine[4];
                bool anyShine = false;
                const int frame = int(clockT * 6.0) & 3;
                for (int k = 0; k < 4; ++k) { const bool u = at[k] >= 0 && armorUnbreakable(inv.armor[k]); plain[k] = u ? -1 : at[k]; shine[k] = u ? TILE_ENCH0 + (at[k] - TILE_ITEM0 - 131) * 4 + frame : -1; anyShine |= u; }
                playerArmorMesh(plain, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty());
                if (anyShine) {
                    const size_t s0 = V.size();
                    playerArmorMesh(shine, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty());
                    const float t = float(clockT);
                    for (size_t k = s0; k < V.size(); ++k) {
                        Vertex& v = V[k];
                        const float band = std::sin(t * 2.4f - (v.x + v.z) * 3.f - v.y * 4.f);
                        const float glint = band > 0.f ? band * band * band * band : 0.f;
                        v.lamp = std::max(v.lamp, 0.30f + 0.12f * std::sin(t * 1.3f) + 0.55f * glint);
                        v.lampC = 14.f;  // weiches Violett
                    }
                }
            }
            if (!held.empty()) {  // Gegenstand in der rechten Hand, wie in der Ich-Sicht als Werkzeug, Block oder Bild
                const uint8_t t = held.type;
                ToolInfo ti; SwordInfo si;
                const bool tool = toolInfo(t, ti) || swordInfo(t, si) || t == FISHING_ROD || isWand(t) || t == GLOWSTICK;  // ab 1.67 auch Zauberstäbe/Leuchtstab
                const bool block = ((t == PLASTIC && plasticIsBlock(held.dmg)) || t == POLYMERIZER_ITEM || (t == XITEM && xitemCube(held.dmg))) ||
                                   ((isBlockType(t) || t == STONE_BRICKS_ITEM || t == SNOW_BRICKS_ITEM) && !(t == TORCH || t == PHANTOM_TORCH || isCrossPlant(t) || isLadder(t) || t == ANVIL || t == RESPAWN_CORE || isConnBlock(t)));
                if (isX(held, XI_CAN)) {  // ab 1.80 Gießkanne: beim Gießen um den Henkel gekippt
                    static std::vector<Vertex> CT;
                    CT = handMesh(t, held.dmg);
                    const float r = 0.85f * canTilt(), cr = std::cos(r), sr = std::sin(r);
                    for (Vertex& v : CT) { const float x = v.x - 0.92f, y = v.y - 0.47f; v.x = 0.92f + x * cr - y * sr; v.y = 0.47f + x * sr + y * cr; }
                    playerHeldItem(CT, 5, pos.x, pos.y, pos.z, yaw, bobPhase, bobAmp, swingPh, light, tl, V);  // aufrecht, Ausguss nach vorn
                } else
                playerHeldItem(handMesh(t, held.dmg), t == SLINGSHOT ? 3 : (tool ? 0 : (block ? 1 : 2)), pos.x, pos.y, pos.z, yaw, bobPhase, bobAmp, swingPh, light, tl, V);
            }
            for (size_t k = v0; k < V.size(); ++k) V[k].sky = light;
        }
        if (mpActive()) mpPeerMeshes(V, maxD);  // ab 2.03 Mitspieler
        for (size_t i = 0; i < balloons.size(); ++i) {
            const Balloon& b = balloons[i];
            const float dx = b.x - pos.x, dz = b.z - pos.z;
            if (dx * dx + dz * dz > maxD * maxD) continue;
            float light, torchL, blueL;
            approxLight(b.x, b.y + 2.5f, b.z, light, torchL, blueL);
            const size_t v0 = V.size();
            if (b.isRaft()) {  // ab 1.74 Floß in den Texturen seiner Holzart
                static const uint8_t LOGS[WOOD_TYPES] = {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG};  // ab 1.90 auch Rostholz
                static const uint8_t PLK[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};
                const int w = std::min(WOOD_TYPES - 1, int(b.wood));
                raftMesh(b, raftBob(b), raftRoll(b), tileFor(LOGS[w], 0), tileFor(LOGS[w], 2), tileFor(PLK[w], 0), TILE_RAFT_SAIL, light, V);
            } else balloonMesh(b, float(clockT), light, V);
            for (size_t k = v0; k < V.size(); ++k) { V[k].sky = light; V[k].torch = std::max(V[k].torch, torchL); }
            if (int(i) == balBreak && balProg > 0.f) for (size_t k = v0; k < V.size(); ++k) V[k].shade *= 1.f - 0.35f * balProg;  // wird abgebaut: dunkler
        }
        for (const Pebble& p : pebbles) {
            Mob dm;
            dm.x = p.x; dm.y = p.y; dm.z = p.z; dm.yaw = 0.f;
            MobPart pp{{-0.07f, -0.07f, -0.07f, 0.07f, 0.07f, 0.07f}, {TILE_COBBLE, TILE_COBBLE, TILE_COBBLE, TILE_COBBLE, TILE_COBBLE, TILE_COBBLE}, 0.f, 0.f, 0.f, -1, 0.f};
            pp.texel = 16.f; pp.anchor = 2;
            float light, torchL, blueL;
            approxLight(p.x, p.y, p.z, light, torchL, blueL);
            const size_t v0 = V.size();
            mobAddPart(V, pp, dm, 1.f, 0.f, light, torchL);
            for (size_t k = v0; k < V.size(); ++k) V[k].sky = light;
        }
        addMagicMeshes(V);  // ab 1.67: Zaubergeschosse, Blitze, fliegende Leuchtstäbe
        if (!V.empty()) {
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].sky);
            glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].blue);
            glEnableVertexAttribArray(5);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
            glDisableVertexAttribArray(5);
        }
        glEnable(GL_CULL_FACE);
    }

    // ----- Angeln -----
    static bool isFishWater(uint8_t b) { return b == WATER; }
    void splash(float x, float y, float z, int n) {
        if (lowPerf) n = std::max(1, n / 3);  // ab 1.67 Leistungsmodus
        const float invN = 1.f / ATLAS_N;
        const int tile = tileFor(WATER, 2);
        for (int i = 0; i < n; ++i) {
            Particle q;
            q.p = {x + (frand() - 0.5f) * 0.3f, y, z + (frand() - 0.5f) * 0.3f};
            q.v = {(frand() - 0.5f) * 2.f, 2.f + frand() * 2.f, (frand() - 0.5f) * 2.f};
            q.life = 0.35f + 0.3f * frand();
            q.size = 0.04f + 0.03f * frand();
            q.u0 = ((tile % ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
            particles.push_back(q);
        }
        if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
    }
    // Auswerfen: vom Auge aus bis 16 Blöcke weit die erste Wasserzelle vor festem Boden suchen
    bool castRod() {
        const V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
        for (float t = 0.5f; t < 16.f; t += 0.1f) {
            const int x = (int)std::floor(e.x + d.x * t), y = (int)std::floor(e.y + d.y * t), z = (int)std::floor(e.z + d.z * t);
            const uint8_t b = world.get(x, y, z);
            if (isFishWater(b)) {
                int sy = y;  // bis zur Oberfläche hinauf
                while (sy < y + 16 && isFishWater(world.get(x, sy + 1, z))) ++sy;
                bobber = {x + 0.5f, sy + 0.9f, z + 0.5f};
                return true;
            }
            if (solid(x, y, z)) return false;
        }
        return false;
    }
    bool holdingRod() const { const Stack& s = inv.slots[selected]; return !s.empty() && s.type == FISHING_ROD; }
    void stopFishing() { fishing = false; fishSlot = -1; }
    void updateFishing() {
        if (!fishing) return;
        const Stack& sel = inv.slots[selected];
        const float dx = bobber.x - pos.x, dz = bobber.z - pos.z;
        if (dead || selected != fishSlot || sel.empty() || sel.type != FISHING_ROD || dx * dx + dz * dz > 24.f * 24.f ||
            !isFishWater(world.get((int)std::floor(bobber.x), (int)std::floor(bobber.y), (int)std::floor(bobber.z))))
            stopFishing();
    }
    // Einholen: hat schon etwas angebissen (nach 5-10 s), kommt es heraus: 95 % Fisch, 5 % Bernstein
    void reelIn() {
        Stack& sel = inv.slots[selected];
        if (clockT >= fishCatchAt) {
            const float roll = frand();  // ab 1.44: 90 % Fisch, 5 % Bernstein, 5 % goldenes Kreuz
            const uint8_t got = roll < 0.05f ? uint8_t(AMBER) : (roll < 0.10f ? uint8_t(GOLD_CROSS) : uint8_t(FISH));
            if (inv.add(got, 1) > 0) spawnDrop(got, pos.x, pos.y + 1.f, pos.z);
            if (got == FISH) ++stats.fish;
            sfx.playFx(FX_POP, 0.7f);
            splash(bobber.x, bobber.y + 0.1f, bobber.z, 12);
            if (++sel.dmg >= maxDurability(FISHING_ROD)) sel = Stack();  // Angel nach 64 Fängen verbraucht
        } else {
            splash(bobber.x, bobber.y + 0.1f, bobber.z, 4);
        }
        stopFishing();
        swingPh = 0.f;
        needsSave = true;
    }

    // ----- ab 1.70: Beute der Truhen in unterirdischen Räumen -----
    // Die Welterzeugung markiert solche Truhen mit Zustand 1. Beim ersten Öffnen (oder Abbauen) wird der Inhalt gewürfelt und
    // die Markierung gelöscht; danach ist es eine gewöhnliche Truhe.
    static constexpr float ROOM_ACC_P = 0.5f;
    void fillRoomLoot(Chest& ch) {
        std::vector<Stack> items;
        auto ri = [&](int a, int b) { return a + int(frand() * float(b - a + 1)) % (b - a + 1); };
        auto add = [&](uint8_t t, int n, uint16_t d = 0) { if (n > 0) items.push_back(Stack{t, uint8_t(n), d}); };
        add(DIAMOND, ri(1, 3));
        add(IRON_INGOT, ri(5, 10));
        add(CLOTH, ri(0, 5));
        add(GOLD_INGOT, ri(3, 5));
        add(COAL, ri(5, 15));
        add(CHITIN_BANDAGE, ri(1, 3));
        // ab 1.95: in jeder zweiten Truhe ein Accessoire, jede Sorte gleich wahrscheinlich (auch später hinzugefügte); die Ketten
        // gibt es nicht mehr hier (vorher 10 %), sie werden hergestellt
        if (frand() < ROOM_ACC_P) {
            uint16_t k;
            do k = uint16_t(ri(ACC_THORNS, ACC_END - 1)); while (!accKindValid(k));  // ab 1.96 ohne das entfernte Grubenlicht
            add(ACCESSORY, 1, k);
        }
        if (frand() < 0.10f) { static const uint8_t K[3] = {FIRE_CORE, FROST_CORE, BOLT_CORE}; add(K[ri(0, 2)], 1); }
        {   // ab 1.78 Gemüsesamen: eine oder zwei Sorten, zusammen 8 bis 16 Samen
            const int total = ri(8, 16), a = ri(0, VEG_KINDS - 1);
            if (frand() < 0.5f) { add(XITEM, total, uint16_t(XI_SEED0 + a)); }
            else {
                const int b = (a + ri(1, VEG_KINDS - 1)) % VEG_KINDS, na = ri(4, total - 4);
                add(XITEM, na, uint16_t(XI_SEED0 + a)); add(XITEM, total - na, uint16_t(XI_SEED0 + b));
            }
        }
        // Stapel zufällig aufteilen (z. B. 1 und 2 Diamanten an verschiedenen Stellen) und auf freie Plätze verteilen
        std::vector<Stack> piles;
        for (const Stack& st : items) {
            int left = st.count;
            while (left > 0) {
                const int take = (stackMax(st.type, st.dmg) == 1 || left == 1 || frand() < 0.4f) ? left : ri(1, left - 1);
                piles.push_back(Stack{st.type, uint8_t(take), st.dmg});
                left -= take;
            }
        }
        for (const Stack& p : piles) {
            for (int tries = 0; tries < 64; ++tries) {
                const int i = ri(0, CHEST_SLOTS - 1);
                if (ch.slots[i].empty()) { ch.slots[i] = p; break; }
            }
        }
    }
    void ensureRoomLoot(int x, int y, int z) {
        const uint8_t b = world.get(x, y, z);
        if (!isChest(b) || world.getMeta(x, y, z) != wgen::Gen::ROOM_CHEST_META) return;
        const std::array<int, 3> key{x, y, z};
        if (chests.find(key) == chests.end()) fillRoomLoot(chests[key]);
        world.set(x, y, z, b, 0);  // Markierung weg (der Chunk gilt damit als verändert und wird gespeichert)
        needsSave = true;
    }

    // ----- ab 1.69: Möbel, freie Glasscheiben und Eimer setzen -----
    bool freeCellFor(int x, int y, int z) const {
        if (y < 0 || y >= CY) return false;
        const uint8_t b = world.get(x, y, z);
        return (b == AIR || isLiquid(b) || b == WILD_GRASS) && !overlapsBody(x, y, z);
    }
    void placeFurniture(int bx, int by, int bz) {
        Stack& st = inv.slots[selected];
        if (st.empty() || st.type != FURNITURE || !freeCellFor(bx, by, bz)) return;
        const int f = (stairFacing() + 2) % 4;  // Vorderseite zum Spieler
        const uint8_t blk = furnBlockOf(st.dmg);
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        if (isWideFurn(blk)) {  // zwei Blöcke breit: die zweite Hälfte rechts (vom Sitzenden aus), sonst links
            const int rd = (f + 1) & 3;
            int lx = bx, lz = bz;
            if (!freeCellFor(bx + DX[rd], by, bz + DZ[rd])) {
                if (!freeCellFor(bx - DX[rd], by, bz - DZ[rd])) return;
                lx = bx - DX[rd]; lz = bz - DZ[rd];
            }
            const int pc = furnMetaColor(st.dmg);  // ab 1.73 Kunststoffmöbel: Farbe im Zustand
            world.set(lx, by, lz, blk, uint8_t(f | pc));
            world.set(lx + DX[rd], by, lz + DZ[rd], blk, uint8_t(f | 4 | pc));
        } else {
            world.set(bx, by, bz, blk, uint8_t(f | furnMetaColor(st.dmg)));
        }
        ++stats.placed; ++stats.placedBy[FURNITURE];
        sfx.play(SM_WOOD, SK_PLACE, 0.9f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
    }
    // Freie Glasscheibe: quer zur Blickrichtung, am nahen Rand, in der Mitte oder am fernen Rand des Blocks. Die Lage kommt aus
    // dem Punkt, an dem der Blick den Block verlässt (auf den Boden zielen: genau dort; auf eine Wand: an die Wand).
    // In einem Block mit freien Scheiben kommt die neue dazu (Ecken, T-Form, Kreuz, bis zu vier Ränder).
    int paneSegAt(const V3& e, const V3& d, int cx, int cy, int cz) const {
        const int look = stairFacing();
        const bool alongX = look == 0 || look == 2;
        float tEx = 1e9f;
        const float o[3] = {e.x, e.y, e.z}, dv[3] = {d.x, d.y, d.z};
        const int c[3] = {cx, cy, cz};
        for (int a = 0; a < 3; ++a)
            if (std::fabs(dv[a]) > 1e-6f) tEx = std::min(tEx, ((dv[a] > 0.f ? float(c[a] + 1) : float(c[a])) - o[a]) / dv[a]);
        if (tEx > 1e8f) tEx = 0.f;
        const float fr = alongX ? (e.z + d.z * tEx - float(cz)) : (e.x + d.x * tEx - float(cx));
        const int k = alongX ? (fr < 0.34f ? 0 : fr > 0.66f ? 2 : 4) : (fr < 0.34f ? 3 : fr > 0.66f ? 1 : 5);
        return 1 << k;
    }
    bool addPaneAt(const V3& e, const V3& d, int cx, int cy, int cz, int mat = 0) {  // mat ab 1.74: 0 Glas, sonst Kunststofffarbe + 1
        if (cy < 0 || cy >= CY) return false;
        const uint8_t cur = world.get(cx, cy, cz);
        int mask = 0;
        if (isFreePane(cur)) {
            if (paneMat(world.getMeta(cx, cy, cz)) != mat) return false;  // Glas und Kunststoff (oder zwei Farben) teilen sich keinen Block
            mask = paneSegMask(cur, world.getMeta(cx, cy, cz));
        }
        else if (!(cur == AIR || isLiquid(cur) || cur == WILD_GRASS)) return false;
        const int seg = paneSegAt(e, d, cx, cy, cz);
        if (mask & seg) return false;
        int k = 0;
        while (!((seg >> k) & 1)) ++k;
        const Box pb = paneSeg(k).b;  // die neue Scheibe darf den Spieler nicht schneiden
        if (cx + pb.x0 < pos.x + BODY_R && cx + pb.x1 > pos.x - BODY_R && cy + pb.y0 < pos.y + BODY_H && cy + pb.y1 > pos.y &&
            cz + pb.z0 < pos.z + BODY_R && cz + pb.z1 > pos.z - BODY_R) return false;
        mask |= seg;
        world.set(cx, cy, cz, paneBlockFor(mask), uint8_t((mask & 15) | (mat << 4)));
        return true;
    }
    void placePane(const RayHit& h, const V3& e, const V3& d, int bx, int by, int bz) {
        const Stack& st = inv.slots[selected];
        const int mat = st.type == PLASTIC ? plasticColor(st.dmg) + 1 : (isX(st, XI_IRON_BARS) ? PANE_MAT_BARS : 0);  // ab 1.87 Metallgitter
        bool ok = false;
        if (h.hit && isFreePane(world.get(h.x, h.y, h.z))) ok = addPaneAt(e, d, h.x, h.y, h.z, mat);
        if (!ok) ok = addPaneAt(e, d, bx, by, bz, mat);
        if (!ok) return;
        ++stats.placed; ++stats.placedBy[GLASS_PANE];
        sfx.play(mat == PANE_MAT_BARS ? SM_STONE : soundMat(GLASS_PANE), SK_PLACE, 0.9f);
        inv.consume(selected);
        swingPh = 0.f;
        needsSave = true;
    }
    // Eimer: leer nimmt er die erste Quelle (Wasser, Erdöl, Lava) im Blick auf; voll gießt er eine Quelle aus
    bool useBucket(const RayHit& h) {
        Stack& st = inv.slots[selected];
        const bool sudBucket = isX(st, XI_SUD_BUCKET);  // ab 1.81 Schwefelsud im Eimer
        if (st.empty() || (!isBucket(st.type) && !sudBucket)) return false;
        if (st.type == EMPTY_BUCKET) {
            for (int i = 0; i < h.nliq; ++i) {
                const int x = h.liq[i][0], y = h.liq[i][1], z = h.liq[i][2];
                const uint8_t b = world.get(x, y, z);
                if (!((isFlowLiquid(b) && world.getMeta(x, y, z) == 0) || b == LAVA)) continue;  // nur Quellen (ab 1.81 auch Schwefelsud)
                world.set(x, y, z, AIR);
                const uint8_t full = b == WATER ? WATER_BUCKET : (b == OIL ? OIL_BUCKET : LAVA_BUCKET);
                const Stack fullS = b == SUD ? Stack{XITEM, 1, XI_SUD_BUCKET} : Stack{full, 1, 0};
                if (st.count <= 1) st = fullS;
                else { --st.count; if (!inv.addStack(fullS)) spawnDropStack(fullS, pos.x, pos.y + 1.f, pos.z); }
                splash(x + 0.5f, y + 0.8f, z + 0.5f, 4);
                sfx.play(SM_SAND, SK_PLACE, 0.6f);
                swingPh = 0.f;
                needsSave = true;
                return true;
            }
            return false;
        }
        int bx, by, bz;
        if (!placeTarget(h, bx, by, bz) || by < 0 || by >= CY) return false;
        const uint8_t here = world.get(bx, by, bz);
        const bool src = (isFlowLiquid(here) && world.getMeta(bx, by, bz) == 0) || here == LAVA;
        if (!(here == AIR || here == WILD_GRASS || (isLiquid(here) && !src))) return false;
        const uint8_t f = sudBucket ? uint8_t(SUD) : (st.type == WATER_BUCKET ? uint8_t(WATER) : (st.type == OIL_BUCKET ? OIL : uint8_t(LAVA)));
        world.set(bx, by, bz, f, 0);
        st = Stack{EMPTY_BUCKET, 1, 0};
        splash(bx + 0.5f, by + 0.5f, bz + 0.5f, 4);
        sfx.play(SM_SAND, SK_PLACE, 0.6f);
        swingPh = 0.f;
        needsSave = true;
        return true;
    }

    void doPlace(bool attack = true) {
        EditRecord rec{world};
        lastEditT = now();
        if (!inv.slots[selected].empty() && inv.slots[selected].type == SLINGSHOT) { shootSlingshot(); return; }  // ab 1.61
        if (!inv.slots[selected].empty() && isWand(inv.slots[selected].type)) { castWand(inv.slots[selected].type); return; }  // ab 1.67
        if (!inv.slots[selected].empty() && inv.slots[selected].type == GLOWSTICK) { throwGlowstick(); return; }        // ab 1.67
        {   // ab 1.61 Heißluftballon antippen: einsteigen; im Korb den Boden oder die Wand antippen: aussteigen
            const V3 e0{pos.x, pos.y + EYE_H, pos.z}, d0 = forward();
            float bt = 0.f;
            const int bi = balloonAtRay(e0, d0, 5.f, bt);
            if (bi >= 0 && bt <= blockRayDist(e0, world.raycast(e0.x, e0.y, e0.z, d0.x, d0.y, d0.z, 6.f))) {
                if (bi == riding) dismountBalloon();
                else if (riding < 0) mountBalloon(bi);
                return;
            }
        }
        if (attack && tryAttack()) return;  // ein Tier im Visier: schlagen (Touch; am Controller greift RT an)
        {   // Angel in der Hand: auswerfen bzw. einholen
            const Stack& sel = inv.slots[selected];
            if (!sel.empty() && sel.type == FISHING_ROD) {
                if (fishing) { if (clockT - fishCastT > 0.4) reelIn(); return; }
                if (castRod()) {
                    fishing = true;
                    fishSlot = selected;
                    fishCastT = clockT;
                    fishCatchAt = clockT + 5.0 + 5.0 * frand();
                    splash(bobber.x, bobber.y + 0.1f, bobber.z, 5);
                    sfx.playFx(FX_CLICK, 0.4f);
                    swingPh = 0.f;
                    return;
                }
                // kein Wasser im Blick: normal weiter (z. B. Werkbank öffnen)
            }
        }
        // ab 1.87 legt Antippen den Chitinverband nicht mehr an (Knopf VERBINDEN, siehe startEat)
        V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
        RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
        if (!inv.slots[selected].empty() && (isBucket(inv.slots[selected].type) || isX(inv.slots[selected], XI_SUD_BUCKET))) {  // ab 1.69 Eimer: Quelle aufnehmen bzw. ausgießen (ab 1.81 auch Schwefelsud)
            const uint8_t t0 = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
            const bool ui = isCraftTable(t0) || isRecycler(t0) || t0 == FURNACE || t0 == FURNACE_LIT || t0 == POLY_B || t0 == CRUSHER_B || isChest(t0) || t0 == PHANTOM_CHEST || t0 == ANVIL || t0 == GRAVE || t0 == SAWTABLE_B;
            if (!ui && useBucket(h)) return;
        }
        if (isRaftStack(inv.slots[selected])) {  // ab 1.74 Floß: aufs Wasser im Blick (auch wenn der Grund zu tief ist); Werkbank & Co. öffnen sich weiter
            const uint8_t t0 = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
            const bool ui = isCraftTable(t0) || isRecycler(t0) || t0 == FURNACE || t0 == FURNACE_LIT || t0 == POLY_B || t0 == CRUSHER_B || isChest(t0) || t0 == PHANTOM_CHEST || t0 == ANVIL || t0 == GRAVE || t0 == SAWTABLE_B || isDoor(t0) || isSeat(t0);
            if (!ui && placeRaft(e, d)) return;
        }
        int bx, by, bz;
        if (!placeTarget(h, bx, by, bz)) return;
        uint8_t target = h.hit ? world.get(h.x, h.y, h.z) : uint8_t(AIR);
        if (isCraftTable(target)) { openScreen(1); gatherTableChests(h.x, h.y, h.z); openBook(); return; }  // ab 1.71 gleich die Liste (kein Gitter mehr)
        if (const int mk = mpContKindAt(target); mk && mk != MC_GRAVE && mpBeforeOpen(mk, {h.x, h.y, h.z})) return;  // ab 2.03 Mehrspieler: erst fragen
        if (target == GRAVE && mpBeforeOpen(MC_GRAVE, {h.x, h.y, h.z})) return;
        if (isRecycler(target)) {
            recyclerKey = {h.x, h.y, h.z};
            recyclers[recyclerKey];  // legt ihn an, falls es ihn noch nicht gibt
            openScreen(8);
            return;
        }
        if (target == FURNACE || target == FURNACE_LIT) {
            furnaceKey = {h.x, h.y, h.z};
            furnaces[furnaceKey];  // legt den Ofen an, falls er noch nicht existiert
            openScreen(2);
            return;
        }
        if (target == CRUSHER_B) {  // ab 1.76 Zerkleinerer: Bildschirm wie der Ofen
            crushKey = {h.x, h.y, h.z};
            crushers[crushKey];
            openScreen(2);
            crushOpen = true;
            return;
        }
        if (target == POLY_B) {  // ab 1.73 Polymerisator: Bildschirm wie der Ofen
            polyKey = {h.x, h.y, h.z};
            polymers[polyKey];
            openScreen(2);
            polyOpen = true;
            return;
        }
        if (target == ANVIL) { openScreen(1); inv.anvilStation = true; gatherTableChests(h.x, h.y, h.z); openBook(); return; }  // ab 1.71 wie eine zweite Werkbank: gleich die Liste der Amboss-Rezepte
        if (target == GRAVE) {
            graveKey = {h.x, h.y, h.z};
            graves[graveKey];
            openScreen(6);
            return;
        }
        if (isDoor(target)) {  // Tür auf/zu (beide Hälften)
            const int ly = doorUpper(target) ? h.y - 1 : h.y;
            for (int yy = ly; yy <= ly + 1; ++yy) {
                const uint8_t d = world.get(h.x, yy, h.z);
                if (isDoor(d)) world.set(h.x, yy, h.z, makeDoor(doorFacing(d), !doorOpen(d), doorUpper(d), doorHingeB(d)), world.getMeta(h.x, yy, h.z));  // Holzart bleibt
            }
            sfx.playRec(doorOpen(target) ? REC_DOOR_CLOSE : REC_DOOR_OPEN, 0.75f);  // ab 1.95 eigenes Türgeräusch (vorher der Holz-Setzklang)
            needsSave = true;
            return;
        }
        if (isGate(target)) {  // ab 1.59 Zauntor auf/zu; es schwingt vom Spieler weg auf
            const int m = world.getMeta(h.x, h.y, h.z);
            int f = gateFacing(m);
            if (!gateOpen(m)) {
                const int look = stairFacing();
                if (gateAlongX(m)) f = (look == 0 || look == 2) ? look : (pos.z < h.z + 0.5f ? 2 : 0);
                else f = (look == 1 || look == 3) ? look : (pos.x < h.x + 0.5f ? 1 : 3);
            }
            world.set(h.x, h.y, h.z, FENCE_GATE, uint8_t(f | (gateOpen(m) ? 0 : 4)));
            sfx.play(SM_WOOD, SK_PLACE, 0.7f);
            needsSave = true;
            return;
        }
        if (isChest(target)) {
            ensureRoomLoot(h.x, h.y, h.z);  // ab 1.70 Truhe aus einem unterirdischen Raum: Beute beim ersten Öffnen
            chestKey = {h.x, h.y, h.z};
            chests[chestKey];  // legt die Truhe an, falls sie noch nicht existiert
            phantomOpen = false;
            openScreen(3);
            return;
        }
        if (target == PHANTOM_CHEST) {  // ab 1.54: gemeinsamer Inhalt aller Phantomtruhen
            phantomOpen = true;
            openScreen(3);
            return;
        }
        if (target == SAWTABLE_B) { openScreen(9); return; }  // ab 1.69 Sägetisch
        if (isSeat(target)) {  // ab 1.69: hinsetzen (Bank und Couch: jede Hälfte ist ein Platz)
            if (seated && seatX == h.x && seatY == h.y && seatZ == h.z) return;
            if (seated) seated = false;
            sitDown(h.x, h.y, h.z);
            return;
        }
        if (!inv.slots[selected].empty() && inv.slots[selected].type == SNOWBALL) {  // ab 1.72: Schneeball auf Erde -> Schnee-Erde
            if (h.hit && world.get(h.x, h.y, h.z) == DIRT) {
                world.set(h.x, h.y, h.z, SNOW);
                inv.consume(selected);
                sfx.play(SM_SNOW, SK_PLACE, 0.9f);
                swingPh = 0.f;
                needsSave = true;
            }
            return;
        }
        if (!inv.slots[selected].empty() && inv.slots[selected].type == FURNITURE) { placeFurniture(bx, by, bz); return; }  // ab 1.69
        if (!inv.slots[selected].empty() && (inv.slots[selected].type == GLASS_PANE ||
                                              (inv.slots[selected].type == PLASTIC && plasticForm(inv.slots[selected].dmg) == PF_PANE) ||
                                              isX(inv.slots[selected], XI_IRON_BARS))) {  // ab 1.69 freie Scheiben, ab 1.74 aus Kunststoff, ab 1.87 Metallgitter
            placePane(h, e, d, bx, by, bz);
            return;
        }
        if (inv.slots[selected].type == WOOD_DOOR && !inv.slots[selected].empty()) {  // Tür: zwei freie Zellen übereinander, fester Boden
            if (by < 1 || by + 1 >= CY) return;
            const uint8_t here = world.get(bx, by, bz), up = world.get(bx, by + 1, bz);
            if ((here != AIR && here != WATER) || (up != AIR && up != WATER) || !fullWall(world.get(bx, by - 1, bz))) return;
            if (overlapsBody(bx, by, bz) || overlapsBody(bx, by + 1, bz)) return;
            const int f = stairFacing();  // Tür sitzt an der Seite der Zelle, in die man schaut
            // ab 1.39: Scharnier zum Block daneben. Steht daneben eine Tür (Doppeltür), kommt das Scharnier auf die andere Seite.
            static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
            const int sa = (f + 1) % 4, sb = (f + 3) % 4;  // mögliche Scharnierseiten
            auto wallAt = [&](int d) { return fullWall(world.get(bx + DX[d], by, bz + DZ[d])) || fullWall(world.get(bx + DX[d], by + 1, bz + DZ[d])); };
            auto doorAt = [&](int d) { return isDoor(world.get(bx + DX[d], by, bz + DZ[d])); };
            bool hingeB = false;
            if (doorAt(sa) && !doorAt(sb)) hingeB = true;          // Nachbartür auf Seite A: Scharnier nach B
            else if (doorAt(sb) && !doorAt(sa)) hingeB = false;
            else if (wallAt(sb) && !wallAt(sa)) hingeB = true;     // nur auf Seite B ein Block: Scharnier dorthin
            const uint8_t dw = uint8_t(doorWoodOf(inv.slots[selected].dmg));  // ab 1.71: Holzart im Zustand beider Hälften
            world.set(bx, by, bz, makeDoor(f, false, false, hingeB), dw);
            world.set(bx, by + 1, bz, makeDoor(f, false, true, hingeB), dw);
            ++stats.placed; ++stats.placedBy[WOOD_DOOR];
            sfx.play(SM_WOOD, SK_PLACE, 0.9f);
            inv.consume(selected);
            swingPh = 0.f;
            needsSave = true;
            return;
        }
        if ((inv.slots[selected].type == GRASS_SEED || inv.slots[selected].type == RUBY_GRASS_SEED || inv.slots[selected].type == AZURE_GRASS_SEED ||
             inv.slots[selected].type == YELLOW_GRASS_SEED || isX(inv.slots[selected], XI_VIOLET_SEEDS) || isX(inv.slots[selected], XI_RUST_GRASS_SEED))  // ab 1.75 violette Grassamen, ab 1.90 Rostgrassamen
            && !inv.slots[selected].empty()) {  // ab 1.52 Grassamen: der angetippte Erdblock wird sofort zum Grasblock dieser Sorte
            if (!h.hit || target != DIRT || h.y + 1 >= CY) return;
            const uint8_t above = world.get(h.x, h.y + 1, h.z);
            if (above != AIR && !isCrossPlant(above) && !isTorch(above) && !isSaplingB(above) && !isCotton(above)) return;  // bedeckte Erde nicht
            const uint8_t st = inv.slots[selected].type;
            world.set(h.x, h.y, h.z, st == XITEM ? (inv.slots[selected].dmg == XI_RUST_GRASS_SEED ? RUST_GRASS : VIOLET_GRASS_B) : st == RUBY_GRASS_SEED ? RUBY_GRASS : st == AZURE_GRASS_SEED ? AZURE_GRASS : st == YELLOW_GRASS_SEED ? YELLOW_GRASS : uint8_t(GRASS),
                      uint8_t(st == GRASS_SEED ? GRASS_GREEN : 0));  // ab 1.85 gesätes grünes Gras bleibt grün
            spawnBreakParticles(h.x, h.y + 1, h.z, GRASS, 6);
            sfx.play(SM_GRASS, SK_PLACE, 0.8f);
            inv.consume(selected);
            swingPh = 0.f;
            needsSave = true;
            return;
        }
        if (inv.slots[selected].type == WILD_GRASS_SEED && !inv.slots[selected].empty()) {  // ab 1.62 Wildgras säen: auf jede Grassorte
            if (!h.hit) return;
            int gx = h.x, gy = h.y, gz = h.z;
            if (world.get(gx, gy, gz) == WILD_GRASS) return;
            if (!isGrassB(world.get(gx, gy, gz)) || gy + 1 >= CY || world.get(gx, gy + 1, gz) != AIR) return;
            world.set(gx, gy + 1, gz, WILD_GRASS);
            spawnBreakParticles(gx, gy + 1, gz, GRASS, 4);
            sfx.play(SM_GRASS, SK_PLACE, 0.7f);
            inv.consume(selected);
            swingPh = 0.f;
            needsSave = true;
            return;
        }
        if (vegSeedKind(inv.slots[selected]) >= 0) {  // ab 1.78 Gemüse säen: auf jede Erde und jedes Gras (Gras wird zu Erde)
            if (by < 1 || by >= CY) return;
            const uint8_t below = world.get(bx, by - 1, bz);
            if ((!isGrassB(below) && below != DIRT) || world.get(bx, by, bz) != AIR) return;
            if (isGrassB(below)) world.set(bx, by - 1, bz, DIRT);
            world.set(bx, by, bz, VEG_B, vegMeta(vegSeedKind(inv.slots[selected]), 0));
            saplings.push_back({bx, by, bz, vegStageTime()});
            sfx.play(SM_DIRT, SK_PLACE, 0.7f);
            inv.consume(selected);
            swingPh = 0.f;
            needsSave = true;
            return;
        }
        if (inv.slots[selected].type == COTTON_SEED && !inv.slots[selected].empty()) {  // Baumwolle säen: Spross auf Gras oder Erde
            if (by < 1 || by >= CY) return;
            const uint8_t below = world.get(bx, by - 1, bz);
            if ((!isGrassB(below) && below != DIRT) || world.get(bx, by, bz) != AIR) return;
            world.set(bx, by, bz, COTTON_SPROUT);
            saplings.push_back({bx, by, bz, 300.f});  // wächst nach 5 Minuten
            sfx.play(SM_DIRT, SK_PLACE, 0.7f);
            inv.consume(selected);
            swingPh = 0.f;
            needsSave = true;
            return;
        }
        if (inv.slots[selected].type == BALLOON && !inv.slots[selected].empty()) { placeBalloon(h); return; }  // ab 1.61
        // Hält die Hand keinen Block (leer, Werkzeug, Item), wird eine Fackel aus der Zweithand gesetzt
        // ab 1.70 Steinziegel, ab 1.72 Schneeziegel, ab 1.73 Polymerisator und Kunststoff (außer Granulat)
        auto blockStack = [](const Stack& q) { return isBlockType(q.type) || q.type == STONE_BRICKS_ITEM || q.type == SNOW_BRICKS_ITEM || q.type == POLYMERIZER_ITEM ||
                                                      (q.type == PLASTIC && plasticIsBlock(q.dmg)) || (q.type == XITEM && xitemBlock(q.dmg) != AIR); };  // ab 1.76 Zerkleinerer, ab 1.81 Basalt
        const bool fromOff = (inv.slots[selected].empty() || !blockStack(inv.slots[selected])) && inv.handLight();
        Stack& st = fromOff ? inv.offhand : inv.slots[selected];
        if (st.empty() || !blockStack(st)) return;  // leer oder kein Block (z.B. Werkzeug)
        if (by >= 0 && by < CY && world.get(bx, by, bz) == WILD_GRASS) world.set(bx, by, bz, AIR);  // ab 1.62: Wildgras weicht dem Block
        if (by < 0 || by >= CY) return;
        const bool overlap = overlapsBody(bx, by, bz);
        uint8_t place = isVoltOreStack(st) ? uint8_t(VOLTARITE_ORE) : (st.type == STONE_BRICKS_ITEM ? STONE_BRICKS_B : (st.type == SNOW_BRICKS_ITEM ? SNOW_BRICKS_B : st.type)), meta = 0;  // ab 1.68 Voltariterz, ab 1.70 Steinziegel
        // ab 1.73 Kunststoff: Block, Stufe (zweites Material der Goldholzstufe) und Treppe (der Goldholztreppe), Farbe in Bit 4-7
        bool plAlt = false;
        int colorBits = 0;
        if (st.type == PLASTIC) {
            const int f = plasticForm(st.dmg);
            colorBits = plasticColor(st.dmg) << 4;
            place = f == PF_BLOCK ? PLASTIC_B : (f == PF_LAMP ? PLAMP_B : (f == PF_GLASS ? DGLASS_B : (f == PF_SLAB ? uint8_t(GOLD_PLANK_SLAB) : uint8_t(GOLD_STAIRS))));
            plAlt = f == PF_SLAB || f == PF_STAIRS;
            if (f == PF_BLOCK || f == PF_LAMP || f == PF_GLASS) meta = uint8_t(colorBits);  // ab 1.74 auch die Lampen, ab 1.75 Buntglas
        }
        if (st.type == POLYMERIZER_ITEM) { place = POLY_B; meta = uint8_t((stairFacing() + 2) % 4); }  // Vorderseite zum Spieler
        if (isX(st, XI_CRUSHER)) { place = CRUSHER_B; meta = uint8_t((stairFacing() + 2) % 4); }       // ab 1.76 ebenso
        else if (st.type == XITEM && xitemBlock(st.dmg) != AIR) place = xitemBlock(st.dmg);           // ab 1.81 Basalt, Basaltziegel, Schwefelkristall
        if (st.type == XITEM && isGlassShapeX(st.dmg) && glassShapeColor(st.dmg) >= 0) {             // ab 1.93 Buntglastreppe/-stufe: zweites Material mit Farbe
            plAlt = true; colorBits = glassShapeColor(st.dmg) << 4;
        }
        if (isStairs(place)) {
            meta = uint8_t(stairFacing() | (((st.dmg == 1 && st.type != PLASTIC) || plAlt) && stairAltMat(place) != AIR ? STAIR_ALT_BIT : 0) | colorBits);
            // ab 1.73 umgedreht: an die Unterseite eines Blocks oder in die obere Hälfte einer Seitenfläche gesetzt
            if (h.hit && (h.ny < 0 || (h.ny == 0 && h.fy > 0.5f))) meta = uint8_t(meta | STAIR_UP_BIT);
        }  // hohe Seite zeigt in Blickrichtung (ab 1.53 im Blockzustand); ab 1.67 Bit 2: zweites Material
        if (isLog(place)) meta = uint8_t((h.hit ? (h.nx != 0 ? 1 : (h.nz != 0 ? 2 : 0)) : 0) | LOG_PLACED_BIT);  // ab 1.56: Stamm liegt quer zur angetippten Seite; ab 1.73 als gesetzt markiert
        if (isSlab(place)) {  // ab 1.53 Stufe: liegt an der angetippten Seite; zwei passende Hälften ergeben einen ganzen Block
            int side = 0;
            if (h.hit) side = h.ny > 0 ? 0 : h.ny < 0 ? 1 : h.nx > 0 ? 5 : h.nx < 0 ? 3 : h.nz > 0 ? 2 : 4;
            static const int OPEN[6][3] = {{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}, {1, 0, 0}};  // offene Seite je Lage
            static const int OPP[6] = {1, 0, 4, 5, 2, 3};
            int mx = 0, my = 0, mz = 0;
            bool merge = false;
            const int altBit = (((st.dmg == 1 && st.type != PLASTIC) || plAlt) && slabAltMat(place) != AIR) ? SLAB_ALT_BIT : 0;  // ab 1.70 zweites Material (Steinziegelstufe)
            if (h.hit && world.get(h.x, h.y, h.z) == place && (world.getMeta(h.x, h.y, h.z) & (SLAB_ALT_BIT | 0xF0)) == (altBit | colorBits)) {  // angetippte Stufe gleicher Art (ab 1.73 und Farbe), auf ihrer offenen Seite
                const int o = (world.getMeta(h.x, h.y, h.z) & 7) % 6;
                if (OPEN[o][0] == h.nx && OPEN[o][1] == h.ny && OPEN[o][2] == h.nz) { merge = true; mx = h.x; my = h.y; mz = h.z; }
            }
            if (!merge && world.get(bx, by, bz) == place && world.getMeta(bx, by, bz) == (OPP[side] | altBit | colorBits)) { merge = true; mx = bx; my = by; mz = bz; }
            if (merge) {
                if (overlapsBody(mx, my, mz)) return;
                world.set(mx, my, mz, shapeMatM(place, altBit), uint8_t((shapeMatM(place, altBit) == PLASTIC_B || shapeMatM(place, altBit) == DGLASS_B) ? colorBits : 0));  // ab 1.73 Kunststoff behält die Farbe (ab 1.93 auch Buntglas)
                ++stats.placed; ++stats.placedBy[place];
                swingPh = 0.f;
                sfx.play(soundMat(shapeMatM(place, altBit)), SK_PLACE, 0.9f);
                if (fromOff) { if (--inv.offhand.count == 0) inv.offhand = Stack(); } else inv.consume(selected);
                needsSave = true;
                return;
            }
            meta = uint8_t(side | altBit | colorBits);
        }
        if (place == CRAFTING_TABLE || place == RECYCLER) meta = uint8_t(1 + (stairFacing() + 2) % 4);  // Vorderseite zum Spieler (ab 1.60 im Zustand)
        else if (place == CHEST) place = uint8_t(CHEST_DIR + (stairFacing() + 2) % 4);  // ab 1.41: Schloss zum Spieler
        else if (place == PHANTOM_CHEST) meta = uint8_t((stairFacing() + 2) % 4);   // ab 1.54: Vorderseite zum Spieler (Zustand)
        else if (place == FENCE_GATE) meta = uint8_t(stairFacing());                // ab 1.59: Platte quer zur Blickrichtung
        else if (place == GLASS_PANE) meta = uint8_t((stairFacing() & 1) ? 1 : 0);  // Scheibe quer zur Blickrichtung
        if (st.type == LADDER) {  // Leiter: nur an die Seite eines ganzen Blocks; die Zelle muss frei sein (oder Wasser)
            if (!h.hit || h.ny != 0 || (h.nx == 0 && h.nz == 0)) return;
            if (!fullWall(world.get(h.x, h.y, h.z))) return;
            const uint8_t here = world.get(bx, by, bz);
            if (here != AIR && here != WATER) return;
            const int wdx = -h.nx, wdz = -h.nz;  // Richtung zur Wand
            place = uint8_t(LADDER + (wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3))));
        } else if (isSaplingB(st.type)) {  // Setzling: freier Platz, Gras oder Erde darunter (Palme auch Sand, Nadelholz auch Schnee)
            const uint8_t below = world.get(bx, by - 1, bz);
            if (!saplingSoil(st.type, below) || world.get(bx, by, bz) != AIR) return;
        } else if (place == SULFUR_CRYSTAL_B) {  // ab 1.82 Schwefelkristall: auf dem Boden, an der Decke oder an einer Wand
            if (world.get(bx, by, bz) != AIR || !h.hit || !fullWall(world.get(h.x, h.y, h.z))) return;
            if (h.ny > 0) meta = 0;
            else if (h.ny < 0) meta = 1;
            else { const int wdx = -h.nx, wdz = -h.nz; meta = uint8_t(2 + (wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3)))); }
        } else if (st.type == TORCH || st.type == PHANTOM_TORCH || place == SULFUR_TORCH_B) {
            if (world.get(bx, by, bz) != AIR) return;
            if (h.hit && h.ny == 0 && (h.nx != 0 || h.nz != 0) && fullWall(world.get(h.x, h.y, h.z))) {
                // Seite eines ganzen Blocks angetippt: Fackel schräg an die Wand
                const int wdx = -h.nx, wdz = -h.nz;  // Richtung zur Wand
                const int wd = wdz < 0 ? 0 : (wdx > 0 ? 1 : (wdz > 0 ? 2 : 3));
                if (st.type == TORCH) place = uint8_t(TORCH_N + wd);
                else meta = uint8_t(1 + wd);  // Phantomfackel (ab 1.54), Schwefelfackel (ab 1.82): Wand im Blockzustand
            } else {  // sonst stehend: fester Boden darunter
                uint8_t below = world.get(bx, by - 1, bz);
                bool ground = below != AIR && !isLiquid(below) && !isTorch(below) && !isLeaves(below) && (!isFurniture(below) || furnTop(below));  // ab 1.69: auf Tisch und Kommode
                if (!ground) return;
            }
        } else if (overlap) {
            return;
        }
        {   // ab 1.53: nur in freie Zellen (oder Wasser/Lava). Der Strahl kann durch die leere Hälfte einer Stufe gehen;
            // dann darf die Stufe dahinter nicht überschrieben werden
            const uint8_t here = world.get(bx, by, bz);
            if (here != AIR && !isLiquid(here)) return;
        }
        if (place == GRASS) meta = GRASS_GREEN;  // ab 1.85: gesetzter Grasblock bleibt grün, auch im Rubin- und Azurwald
        world.set(bx, by, bz, place, meta);  // ersetzt auch Wasser oder Lava in dieser Zelle
        ++stats.placed; ++stats.placedBy[st.type];
        if (place == RESPAWN_CORE) respawnCores.push_back({bx, by, bz});
        swingPh = 0.f;  // Hand macht eine Bewegung
        sfx.play(soundMatM(place, meta), SK_PLACE, 0.9f);  // ab 1.73 mit zweitem Material
        if (st.type == FURNACE) furnaces[std::array<int, 3>{bx, by, bz}] = Furnace();
        if (place == POLY_B) polymers[std::array<int, 3>{bx, by, bz}] = Furnace();  // ab 1.73
        if (place == CRUSHER_B) crushers[std::array<int, 3>{bx, by, bz}] = Furnace();  // ab 1.76
        if (st.type == CHEST) chests[std::array<int, 3>{bx, by, bz}] = Chest();
        if (st.type == RECYCLER) recyclers[std::array<int, 3>{bx, by, bz}] = Recycler();
        if (isSaplingB(st.type)) plantSapling(bx, by, bz);
        if (fromOff) { if (--inv.offhand.count == 0) inv.offhand = Stack(); }  // keine unendlichen Ressourcen
        else inv.consume(selected);
        needsSave = true;
    }

    // ----- Chunk-Streaming -----
    // Ab 1.36 werden Chunk-Meshes kompakt hochgeladen (Leistung): Ecke 20 statt 32 Byte (Position als float, Texturkoordinaten
    // als 16 Bit, Helligkeiten als 8 Bit) und Indizes nach Möglichkeit als 16 Bit. Das halbiert fast den Speicher und die
    // Datenmenge, die die Grafikkarte pro Bild lesen muss.
    // ab 1.65 kompakte Ecken (16 statt 20 Byte): Lage relativ zum Chunk in 1/256 Block (mit 32 Blöcken Rand, damit nichts negativ wird)
    // Felder auf 4 Byte ausgerichtet (Texturkoordinaten ab Byte 8): viele Handy-Grafikchips lesen nicht ausgerichtete Attribute falsch
    struct PackedVertex { uint16_t x, y, z; uint8_t lamp, lampC; uint16_t u, v; uint8_t shade, torch, sky, blue; uint16_t ao, pad; };  // lamp/lampC ab 1.74 (vorher frei); ao ab 2.04
    static_assert(sizeof(PackedVertex) == 20, "PackedVertex muss 20 Byte groß sein");
    static_assert(offsetof(PackedVertex, u) == 8 && offsetof(PackedVertex, shade) == 12, "Attribute ausgerichtet");
    static constexpr float PV_OFF = 32.f, PV_SCALE = 256.f;
    static void setChunkAttribs() {
        const GLsizei st = sizeof(PackedVertex);
        glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3); glEnableVertexAttribArray(4); glEnableVertexAttribArray(5);
        glVertexAttribPointer(0, 3, GL_UNSIGNED_SHORT, GL_FALSE, st, (void*)0);
        glVertexAttribPointer(1, 2, GL_UNSIGNED_SHORT, GL_TRUE, st, (void*)8);
        glVertexAttribPointer(2, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)12);
        glVertexAttribPointer(3, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)13);
        glVertexAttribPointer(4, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)14);
        glVertexAttribPointer(5, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)15);
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 2, GL_UNSIGNED_BYTE, GL_FALSE, st, (void*)6);  // ab 1.74 Lampenlicht
        glEnableVertexAttribArray(7);
        glVertexAttribPointer(7, 1, GL_UNSIGNED_SHORT, GL_FALSE, st, (void*)16);  // ab 2.04 Ecken-Verdunklung (nur im VAO der Chunks)
    }
    // Einen Abschnitt hochladen: Ecken v[v0..v1), Indizes idx[i0..i1) (die Indizes zählen ab v0)
    static void uploadSec(GpuSec& g, const std::vector<Vertex>& v, const std::vector<uint32_t>& idx,
                          uint32_t v0, uint32_t v1, uint32_t i0, uint32_t i1, float ox, float oz, bool split = false) {
        if (i1 <= i0 || v1 <= v0) { g.n = 0; g.nSolid = 0; return; }
        // ab 1.96: Dreiecke ganz deckender Kacheln nach vorn, die mit durchsichtigen Stellen dahinter. Die vorderen zeichnet ein
        // Programm ohne discard: so kann die Grafikeinheit verdeckte Pixel schon vor dem Fragment-Shader verwerfen.
        static std::vector<uint32_t> sorted, cutTri;
        GLsizei nSolid = 0;
        if (split) {
            sorted.clear(); cutTri.clear();
            for (uint32_t i = i0; i + 2 < i1; i += 3) {
                const Vertex &a = v[idx[i]], &b = v[idx[i + 1]], &c = v[idx[i + 2]];
                const int tx = std::min(ATLAS_N - 1, std::max(0, int((a.u + b.u + c.u) * (ATLAS_N / 3.f))));
                const int ty = std::min(ATLAS_N - 1, std::max(0, int((a.v + b.v + c.v) * (ATLAS_N / 3.f))));
                auto& dst = g_tileCut[ty * ATLAS_N + tx] ? cutTri : sorted;
                dst.push_back(idx[i]); dst.push_back(idx[i + 1]); dst.push_back(idx[i + 2]);
            }
            nSolid = GLsizei(sorted.size());
            sorted.insert(sorted.end(), cutTri.begin(), cutTri.end());
        }
        const std::vector<uint32_t>& ix = split ? sorted : idx;
        if (split) { i0 = 0; i1 = uint32_t(sorted.size()); }
        static std::vector<PackedVertex> pv;
        static std::vector<uint16_t> i16v;
        pv.resize(v1 - v0);
        auto q16 = [](float f) { return uint16_t(std::lround(std::min(1.f, std::max(0.f, f)) * 65535.f)); };
        auto q8 = [](float f) { return uint8_t(std::lround(std::min(1.f, std::max(0.f, f)) * 255.f)); };
        auto qp = [](float f) { return uint16_t(std::lround(std::min(255.99f, std::max(0.f, f + PV_OFF)) * PV_SCALE)); };
        for (uint32_t i = v0; i < v1; ++i) {
            const Vertex& a = v[i];
            pv[i - v0] = PackedVertex{qp(a.x - ox), qp(a.y), qp(a.z - oz), q8(a.lamp), uint8_t(std::lround(std::min(255.f, std::max(0.f, a.lampC))))  /* ab 1.79 Bit 5-7: Wassertiefe bzw. Leuchten */,
                                      q16(a.u), q16(a.v), q8(a.shade), q8(a.torch), q8(a.sky), q8(a.blue), uint16_t(std::lround(std::min(65535.f, std::max(0.f, a.ao)))), 0};
        }
        const bool fresh = !g.vao;
        if (fresh) { glGenVertexArrays(1, &g.vao); glGenBuffers(1, &g.vbo); glGenBuffers(1, &g.ibo); }
        glBindVertexArray(g.vao);
        glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
        glBufferData(GL_ARRAY_BUFFER, pv.size() * sizeof(PackedVertex), pv.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ibo);
        g.i16 = (v1 - v0) < 65536;
        if (g.i16) {
            i16v.resize(i1 - i0);
            for (uint32_t i = i0; i < i1; ++i) i16v[i - i0] = uint16_t(ix[i] - v0);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, i16v.size() * sizeof(uint16_t), i16v.data(), GL_STATIC_DRAW);
        } else {
            static std::vector<uint32_t> i32v;
            i32v.resize(i1 - i0);
            for (uint32_t i = i0; i < i1; ++i) i32v[i - i0] = ix[i] - v0;
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, i32v.size() * sizeof(uint32_t), i32v.data(), GL_STATIC_DRAW);
        }
        if (fresh) setChunkAttribs();  // im VAO gespeichert
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);          // (gehört nicht zum VAO: sonst lesen spätere Zeichnungen ohne Puffer daraus)
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);  // (VAO 0)
        g.n = GLsizei(i1 - i0);
        g.nSolid = nSolid;
    }
    static void freeSec(GpuSec& g) {
        if (g.vao) { glDeleteVertexArrays(1, &g.vao); glDeleteBuffers(1, &g.vbo); glDeleteBuffers(1, &g.ibo); }
        g = GpuSec();
    }
    static void freeChunk(GpuChunk& g) { for (int i = 0; i < Mesh::SECTIONS; ++i) { freeSec(g.s[i]); freeSec(g.w[i]); } }
    // Mesh hochladen: nur die gebauten Abschnitte (m.mask), und nur wenn sie neuer sind als das, was schon da ist
    void upload(GpuChunk& g, const Mesh& m, int cx, int cz, uint64_t seq = 0) {
        if (!seq) seq = ++meshSeq;
        const float ox = float(cx * CX), oz = float(cz * CZ);
        for (int s = 0; s < Mesh::SECTIONS; ++s) {
            if (!(m.mask >> s & 1) || seq < g.secSeq[s]) continue;
            uploadSec(g.s[s], m.vertices, m.indices, m.vsec[s], m.vsec[s + 1], m.sec[s], m.sec[s + 1], ox, oz, true);
            uploadSec(g.w[s], m.wvertices, m.windices, m.wvsec[s], m.wvsec[s + 1], m.wsec[s], m.wsec[s + 1], ox, oz);
            g.secSeq[s] = seq;
            g.vis[s] = m.vis[s];
        }
        g.hasVis = true;
        g.count = g.wcount = 0;
        for (int s = 0; s < Mesh::SECTIONS; ++s) { g.count += g.s[s].n; g.wcount += g.w[s].n; }
        g.seq = std::max(g.seq, seq);
    }

    // ab 1.97: Meshes bleiben im Kreis mit Radius Sichtweite + 1 (wie das Laden kreisförmig; vorher ein Quadrat)
    bool inMeshRange(int dx, int dz) const { const int r = fullR() + 1; return dx * dx + dz * dz <= r * r + r; }
    void playerChunk(int& pcx, int& pcz) const {
        pcx = World::floorDiv((int)std::floor(pos.x), CX);
        pcz = World::floorDiv((int)std::floor(pos.z), CZ);
    }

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
    static bool lodWork(LodGenState& g, LodJob& j, LodResult& r) {
        // ab 2.00: niedrigere Priorität als Spiel, Erzeugen und Meshen der echten Chunks (das LOD füllt nur auf)
        static thread_local bool niced = false;
        if (!niced) { niced = true; setpriority(PRIO_PROCESS, pid_t(syscall(SYS_gettid)), 10); }
        if (!g.gen || g.seed != j.seed || g.terrain != j.terrain) {
            g.gen = std::make_unique<wgen::Gen>(int64_t(j.seed)); g.seed = j.seed; g.terrain = j.terrain;
            g.gen->setTerrain(j.terrain);
        }
        g.gen->setWorldMode(j.worldMode);
        std::vector<uint8_t> b(static_cast<size_t>(Chunk::SIZE)), m(static_cast<size_t>(Chunk::SIZE));
        uint8_t bio[256];
        int made = 0;
        auto sumFn = [&](int cx, int cz) -> std::shared_ptr<const lod::ChunkSum> {
            if (auto p = j.store->get(cx, cz)) return p;
            g.gen->generate(cx, cz, b.data(), bio, m.data());
            if (j.raw) {  // ab 2.00 aufheben, wenn der Chunk in Reichweite liegt (er wird bald echt gebraucht)
                const int64_t dx = cx - j.pcx, dz = cz - j.pcz;
                if (dx * dx + dz * dz <= int64_t(j.keepR) * j.keepR) {
                    auto rec = std::make_shared<std::vector<uint8_t>>();
                    lod::encodeRaw(cx, cz, b.data(), m.data(), *rec);
                    auto bi = std::make_shared<std::array<uint8_t, 256>>();
                    std::copy(bio, bio + 256, bi->begin());
                    j.raw->putIf(j.epoch, cx, cz, lod::RawEntry{rec, bi});
                }
            }
            auto s = std::make_shared<lod::ChunkSum>();
            uint8_t il[256];
            lod::islandLow(cx, cz, [&](double a, double b2, double c, double d, std::vector<wgen::Gen::Island>& o) { g.gen->islandsNear(a, b2, c, d, o); }, il);
            lod::summarize(b.data(), m.data(), bio, *j.colors, *s, il);
            j.store->putIf(j.epoch, cx, cz, s);
            ++made;
            return s;
        };
        lod::buildTile(j.lvl, j.tx, j.tz, sumFn, r.mesh);
        r.lvl = j.lvl; r.tx = j.tx; r.tz = j.tz; r.epoch = j.epoch; r.generated = made;
        return true;
    }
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
    static void lodRect(int lvl, int tx, int tz, float& x0, float& z0, float& x1, float& z1) {
        const float T = float(lod::tileBlocks(lvl));
        x0 = tx * T; z0 = tz * T; x1 = x0 + T; z1 = z0 + T;
    }
    float lodDist(int lvl, int tx, int tz) const {
        float x0, z0, x1, z1; lodRect(lvl, tx, tz, x0, z0, x1, z1);
        const float dx = std::max({x0 - pos.x, 0.f, pos.x - x1}), dz = std::max({z0 - pos.z, 0.f, pos.z - z1});
        return std::sqrt(dx * dx + dz * dz);
    }
    void lodEnsure() {
        if (!lodColors) { lodColors = std::make_shared<lod::TileColors>(); if (!atlasPx.empty()) lodColors->build(atlasPx); }
        for (int i = 0; i < 2; ++i)
            if (!lodW[i]) lodW[i] = std::make_unique<BgWorker<LodJob, LodResult>>([this, i](LodJob& j, LodResult& r) { return lodWork(lodGs_[i], j, r); });
        if (!lodPalTex) {
            std::vector<uint8_t> px; lod::buildPalette(px);
            glGenTextures(1, &lodPalTex);
            glBindTexture(GL_TEXTURE_2D, lodPalTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, lod::PAL, lod::PAL, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, tex);
        }
        if (!lodNoiseTex) {
            static const std::vector<uint8_t> bn = lod::blueNoise64();
            glActiveTexture(GL_TEXTURE0 + LOD_NOISE_UNIT);
            glGenTextures(1, &lodNoiseTex);
            glBindTexture(GL_TEXTURE_2D, lodNoiseTex);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 64, 64, 0, GL_RED, GL_UNSIGNED_BYTE, bn.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glActiveTexture(GL_TEXTURE0 + LOD_MASK_UNIT);
            lodMaskPx.assign(128 * 128, 0); lodMaskPrev.assign(128 * 128, 0);
            for (GLuint* t : {&lodMaskTex2, &lodMaskTex}) {  // ab 2.00 zwei Masken abwechselnd (nie in die gerade benutzte schreiben)
                glGenTextures(1, t);
                glBindTexture(GL_TEXTURE_2D, *t);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 128, 0, GL_RED, GL_UNSIGNED_BYTE, lodMaskPx.data());
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            }
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glActiveTexture(GL_TEXTURE0);
        }
    }
    // Grafik-Kontext verloren: Namen vergessen (nicht löschen, sie gehören dem alten Kontext); alles wird neu gebaut
    void lodLoseGL() {
        for (auto& kv : lodNodes) { kv.second.vao = kv.second.vbo = kv.second.ibo = 0; kv.second.n = 0; }
        lodNodes.clear();
        lodPalTex = lodNoiseTex = lodMaskTex = lodMaskTex2 = 0;
        lodWasActive = false;  // beim nächsten Bild sauber neu beginnen
    }
    void lodFreeNode(LodNode& n) {
        if (n.vao) glDeleteVertexArrays(1, &n.vao);
        if (n.vbo) glDeleteBuffers(1, &n.vbo);
        if (n.ibo) glDeleteBuffers(1, &n.ibo);
        n.vao = n.vbo = n.ibo = 0; n.n = 0; n.ready = false;
    }
    // alles verwerfen (Welt gewechselt, LOD aus): neue Epoche, Ergebnisse alter Aufträge werden verworfen
    void lodClear() {
        for (auto& kv : lodNodes) lodFreeNode(kv.second);
        lodNodes.clear(); lodDesired.clear(); lodDesiredSet.clear(); lodPinSeq.clear(); lodPinQueue.clear(); lodPinQueued.clear(); lodParkScanT = -1e9;
        ++lodEpoch;
        lodStore->clear();
        lodStore->epoch = lodEpoch;
        lodRaw->clear();
        lodRaw->epoch = lodEpoch;
        for (auto& kv : gpu) kv.second.realA = 1.f;
    }
    void lodIslands(int cx, int cz, uint8_t il[256]) const {
        lod::islandLow(cx, cz, [&](double a, double b, double c, double d, std::vector<wgen::Gen::Island>& o) { world.islandsNear(a, b, c, d, o); }, il);
    }
    std::shared_ptr<lod::ChunkSum> lodSummarize(const Chunk& c) const {
        auto s = std::make_shared<lod::ChunkSum>();
        uint8_t il[256]; lodIslands(c.cx, c.cz, il);
        lod::summarize(c.raw(), c.rawMeta(), c.biome.data(), *lodColors, *s, il);
        return s;
    }
    // Kacheln, die den Chunk enthalten, neu bauen lassen (die alte bleibt sichtbar, bis die neue da ist)
    void lodInvalidate(int cx, int cz) {
        for (int l = 1; l <= lod::LEVELS; ++l) {
            const int tc = lod::tileChunks(l);
            auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
            if (it != lodNodes.end() && (it->second.ready || it->second.requested)) { it->second.stale = true; it->second.requested = false; }
        }
    }
    // veränderte Chunks: Zusammenfassung aus dem echten Inhalt (auch ausgelagerte), damit das LOD die Bauten zeigt
    void lodPinEdited(bool all, int pcx, int pcz) {
        const int r = fullR();
        world.forEachChunk([&](const Chunk& c) {
            if (!c.edited) return;
            const int dx = c.cx - pcx, dz = c.cz - pcz;
            if (!all && dx * dx + dz * dz <= r * r + r) return;  // im Bereich der echten Chunks egal (dort maskiert)
            const int64_t k = lod::ckey(c.cx, c.cz);
            auto it = lodPinSeq.find(k);
            if (it != lodPinSeq.end() && it->second == c.modSeq) return;
            lodStore->pin(c.cx, c.cz, lodSummarize(c));
            lodPinSeq[k] = c.modSeq;
            if (!all) lodInvalidate(c.cx, c.cz);
        });
        const double t = now();
        if (all || t - lodParkScanT > 2.0) {  // ausgelagerte in Reichweite vormerken (die Arbeit macht lodPinStep)
            lodParkScanT = t;
            const int R2 = (viewR + 2) * (viewR + 2);
            world.forEachParked([&](int cx, int cz, const std::vector<uint8_t>&) {
                const int64_t k = lod::ckey(cx, cz);
                const int dx = cx - pcx, dz = cz - pcz;
                if (dx * dx + dz * dz > R2 || lodPinSeq.count(k) || lodPinQueued.count(k)) return;
                lodPinQueue.push_back(k); lodPinQueued.insert(k);
            });
        }
    }
    void lodPinStep() {
        if (lodPinQueue.empty() || !lodColors || !lodColors->ready) return;
        const double t0 = now();
        static std::vector<uint8_t> bl, me;
        bl.resize(static_cast<size_t>(Chunk::SIZE)); me.resize(static_cast<size_t>(Chunk::META_BYTES));
        size_t i = 0;
        for (; i < lodPinQueue.size() && (i == 0 || now() - t0 < 0.001); ++i) {
            const int64_t k = lodPinQueue[i];
            lodPinQueued.erase(k);
            const int cx = int(k >> 32), cz = int(int32_t(uint32_t(k & 0xffffffffu)));
            if (lodPinSeq.count(k)) continue;
            const std::vector<uint8_t>* rec = nullptr;
            world.parkedRecord(cx, cz, rec);
            if (!rec || !World::decodeRecord(*rec, bl.data(), me.data())) continue;
            uint8_t bio[256];
            for (int z = 0; z < 16; ++z) for (int x = 0; x < 16; ++x) bio[z * 16 + x] = uint8_t(world.biomeAt(cx * 16 + x, cz * 16 + z));
            auto s = std::make_shared<lod::ChunkSum>();
            uint8_t il[256]; lodIslands(cx, cz, il);
            lod::summarize(bl.data(), me.data(), bio, *lodColors, *s, il);
            lodStore->pin(cx, cz, s);
            lodPinSeq[k] = 0;
            ++lodParkPinned;
            lodInvalidate(cx, cz);
        }
        lodPinQueue.erase(lodPinQueue.begin(), lodPinQueue.begin() + long(i));
    }
    bool lodShownAt(int cx, int cz) const {  // irgendeine gezeigte Kachel (auch beim Überblenden) über diesem Chunk?
        for (int l = 1; l <= lod::LEVELS; ++l) {
            const int tc = lod::tileChunks(l);
            auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
            if (it != lodNodes.end() && it->second.mode != 0) return true;
        }
        return false;
    }
    bool lodCovered(int cx, int cz) const {  // zeigt das LOD diesen Chunk vollständig (fertig, nicht veraltet)?
        for (int l = 1; l <= lod::LEVELS; ++l) {
            const int tc = lod::tileChunks(l);
            auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
            if (it != lodNodes.end() && it->second.mode == 2 && !it->second.stale) return true;
        }
        return false;
    }
    void lodUpload(LodNode& n, const lod::TileMesh& m) {
        if (!n.vao) { glGenVertexArrays(1, &n.vao); glGenBuffers(1, &n.vbo); glGenBuffers(1, &n.ibo); }
        glBindVertexArray(n.vao);
        glBindBuffer(GL_ARRAY_BUFFER, n.vbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(m.v.size() * sizeof(lod::LodVertex)), m.v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, n.ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(m.idx.size() * sizeof(uint32_t)), m.idx.data(), GL_STATIC_DRAW);
        const GLsizei st = sizeof(lod::LodVertex);
        for (int a = 0; a <= 6; ++a) glEnableVertexAttribArray(GLuint(a));
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, st, (void*)0);
        glVertexAttribPointer(1, 2, GL_UNSIGNED_SHORT, GL_TRUE, st, (void*)12);
        glVertexAttribPointer(2, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)16);
        glVertexAttribPointer(3, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)17);
        glVertexAttribPointer(4, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)18);
        glVertexAttribPointer(5, 1, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)19);
        glVertexAttribPointer(6, 2, GL_UNSIGNED_BYTE, GL_FALSE, st, (void*)20);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        n.n = GLsizei(m.idx.size()); n.minY = m.minY; n.maxY = m.maxY;
        n.ready = true; n.stale = false; n.requested = false;
    }
    // gewünschte Kacheln (Blätter des Baums) bestimmen
    void lodCollect(int lvl, int tx, int tz, float R, float D1, double t) {
        const float d = lodDist(lvl, tx, tz);
        if (d > R) return;
        LodNode& n = lodNodes[lod::tkey(lvl, tx, tz)];
        n.lvl = lvl; n.tx = tx; n.tz = tz; n.seen = t;
        if (lvl > 1) {
            const float Dk = D1 * float(1 << (lvl - 1));
            n.split = n.split ? d < Dk * 1.1f : d < Dk * 0.9f;
            if (n.split) {
                for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) lodCollect(lvl - 1, tx * 2 + a, tz * 2 + b, R, D1, t);
                return;
            }
        }
        lodDesired.push_back(lod::tkey(lvl, tx, tz));
    }
    static bool lodInside(const LodNode& a, const LodNode& b) {  // liegt a (feiner) in b?
        if (a.lvl >= b.lvl) return false;
        const int sh = b.lvl - a.lvl;
        return (a.tx >> sh) == b.tx && (a.tz >> sh) == b.tz;
    }
    void lodUpdate() {
        const double t = now();
        const float dt = lodLastT > 0.0 ? float(std::min(0.1, t - lodLastT)) : 0.f;
        lodLastT = t;
        const bool act = lodActive();
        if (act != lodWasActive || (act && lodGenEpochSeen != genEpoch)) {  // an/aus, neue Welt oder Weltwechsel: neu beginnen
            lodWasActive = act;
            lodGenEpochSeen = genEpoch;
            lodClear();
            rebuildOffsets();
            if (act) { lodEnsure(); int pcx, pcz; playerChunk(pcx, pcz); lodPinEdited(true, pcx, pcz); }
        }
        if (!act) return;
        lodEnsure();
        if (!lodColors->ready) { if (atlasPx.empty()) return; lodColors->build(atlasPx); }
        int pcx, pcz; playerChunk(pcx, pcz);
        if (t - lodPinT > 0.5) { lodPinT = t; lodPinEdited(false, pcx, pcz); }
        lodPinStep();  // ab 2.01
        // 1. fertige Kacheln übernehmen: ab 2.00 höchstens eine je Bild (eine Kachel sind bis einige hundert KB für die Grafikeinheit;
        // vorher kamen beim Nachladen mehrere in einem Bild an)
        int lodUploads = 0;
        for (int wi = 0; wi < 2 && lodUploads < 1; ++wi) {
            auto& w = lodW[size_t((wi + lodPopTurn) & 1)];
            LodResult r;
            while (lodUploads < 1 && w->pop(r)) {
                if (r.epoch != lodEpoch) continue;
                lodGenerated += r.generated;
                auto it = lodNodes.find(lod::tkey(r.lvl, r.tx, r.tz));
                if (it == lodNodes.end()) continue;
                if (it->second.stale && it->second.requested) continue;  // inzwischen schon wieder veraltet
                lodUpload(it->second, r.mesh);
                ++lodUploads;
            }
        }
        ++lodPopTurn;
        // 2. gewünschte Kacheln
        lodDesired.clear();
        const float R = viewR * 16.f + 8.f, D1 = fullR() * 16.f;
        const int T4 = lod::tileBlocks(lod::LEVELS);
        for (int tx = floorDivI(int(pos.x - R), T4); tx <= floorDivI(int(pos.x + R), T4); ++tx)
            for (int tz = floorDivI(int(pos.z - R), T4); tz <= floorDivI(int(pos.z + R), T4); ++tz) lodCollect(lod::LEVELS, tx, tz, R, D1, t);
        lodDesiredSet.clear(); lodDesiredSet.insert(lodDesired.begin(), lodDesired.end());
        // 3. Aufträge: die nächsten zuerst, höchstens 3 je Thread unterwegs
        {
            std::vector<std::pair<float, LodNode*>> want;
            for (uint64_t k : lodDesired) { LodNode& n = lodNodes[k]; if ((!n.ready || n.stale) && !n.requested) want.push_back({lodDist(n.lvl, n.tx, n.tz) * (n.stale ? 0.5f : 1.f), &n}); }
            std::sort(want.begin(), want.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            // ab 2.00: warten echte Chunks aufs Erzeugen oder Meshen, bekommt das LOD höchstens einen Auftrag zugleich
            const bool realBusy = pendingGen.size() + pendingMesh.size() > 2;
            const size_t perThread = realBusy ? 1 : 2;
            size_t total = 0; for (auto& wk : lodW) total += wk->inFlight();
            for (auto& w : want) {
                if (realBusy && total >= 1) break;
                BgWorker<LodJob, LodResult>* best = nullptr;
                for (auto& wk : lodW) if (wk->inFlight() < perThread && (!best || wk->inFlight() < best->inFlight())) best = wk.get();
                if (!best) break;
                LodJob j; j.lvl = w.second->lvl; j.tx = w.second->tx; j.tz = w.second->tz; j.epoch = lodEpoch;
                j.seed = world.seed(); j.terrain = world.terrain(); j.worldMode = world.worldMode(); j.store = lodStore; j.colors = lodColors;
                j.raw = lodRaw; j.pcx = pcx; j.pcz = pcz; j.keepR = viewR + 1;
                best->push(std::move(j));
                w.second->requested = true;
                ++total;
            }
        }
        // 4. Zeigen und Überblenden
        std::vector<LodNode*> shown;
        for (auto& kv : lodNodes) if (kv.second.mode != 0) shown.push_back(&kv.second);
        for (uint64_t k : lodDesired) {
            LodNode& L = lodNodes[k];
            if (!L.ready) continue;
            if (L.mode == 3) { L.mode = 2; L.f = 1.f; continue; }  // wieder gebraucht (selten): bleibt
            if (L.mode != 0) continue;
            LodNode* anc = nullptr; std::vector<LodNode*> desc;
            for (LodNode* S : shown) { if (S == &L) continue; if (lodInside(L, *S)) anc = S; else if (lodInside(*S, L)) desc.push_back(S); }
            if (anc) {  // feinere Kacheln ersetzen eine gröbere: erst, wenn alle gewünschten darin fertig sind
                if (anc->mode == 3) continue;
                bool all = true;
                std::vector<LodNode*> group;
                for (uint64_t k2 : lodDesired) { LodNode& Q = lodNodes[k2]; if (lodInside(Q, *anc)) { if (!Q.ready) { all = false; break; } group.push_back(&Q); } }
                if (!all) continue;
                anc->mode = 3; anc->f = 0.f;
                for (LodNode* Q : group) if (Q->mode == 0) { Q->mode = 1; Q->f = 0.f; shown.push_back(Q); }
            } else {
                L.mode = 1; L.f = 0.f; shown.push_back(&L);
                for (LodNode* S : desc) if (S->mode != 3) { S->mode = 3; S->f = 0.f; }
            }
        }
        for (LodNode* S : shown) {  // aus der Sichtweite gefallen: allein ausblenden (im Nebel)
            if (S->mode != 2 || lodDesiredSet.count(lod::tkey(S->lvl, S->tx, S->tz))) continue;
            bool covered = false;
            for (uint64_t k2 : lodDesired) { const LodNode& Q = lodNodes[k2]; if (lodInside(Q, *S) || lodInside(*S, Q)) { covered = true; break; } }
            if (!covered) { S->mode = 3; S->f = 0.f; }
        }
        for (auto& kv : lodNodes) {
            LodNode& n = kv.second;
            if (n.mode == 1 || n.mode == 3) {
                n.f += dt / lod::FADE_S;
                if (n.f >= 1.f) { n.f = 1.f; n.mode = n.mode == 1 ? 2 : 0; }
            }
        }
        // 5. echte Chunks: Anteil realA (ein: sobald das Mesh da ist; aus: erst, wenn das LOD dort fertig ist)
        const int r = fullR();
        std::fill(lodMaskPx.begin(), lodMaskPx.end(), uint8_t(0));
        lodRealTiles.clear();
        for (auto& kv : gpu) {
            const int cx = int(kv.first >> 32), cz = int(int32_t(uint32_t(kv.first & 0xffffffffu)));
            const int dx = cx - pcx, dz = cz - pcz;
            GpuChunk& g = kv.second;
            if (dx * dx + dz * dz <= r * r + r) {
                // ab 2.00: liegt dort (noch) kein LOD, blendet der Chunk wie früher billig aus der Himmelsfarbe ein (ohne Dithering)
                if (g.realA <= 0.f && !lodShownAt(cx, cz)) { g.realA = 1.f; g.skyFade = true; }
                else g.realA = std::min(1.f, g.realA + dt / lod::FADE_S);
            }
            else if (g.realA > 0.f && (lodCovered(cx, cz) || dx * dx + dz * dz > viewR * viewR)) g.realA = std::max(0.f, g.realA - dt / lod::FADE_S);
            if (g.realA > 0.f) {
                lodMaskPx[size_t(((cz % 128) + 128) % 128 * 128 + ((cx % 128) + 128) % 128)] = uint8_t(std::lround(g.realA * 255.f));
                for (int l = 1; l <= lod::LEVELS; ++l) { const int tc = lod::tileChunks(l); lodRealTiles.insert(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc))); }
            }
        }
        // ab 2.00 nur bei Änderung hochladen, und in die gerade nicht benutzte der beiden Masken (manche Grafikchips warten sonst,
        // bis das vorige Bild fertig ist)
        if (lodMaskPx != lodMaskPrev) {
            std::swap(lodMaskTex, lodMaskTex2);
            glActiveTexture(GL_TEXTURE0 + LOD_MASK_UNIT);
            glBindTexture(GL_TEXTURE_2D, lodMaskTex);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 128, 128, GL_RED, GL_UNSIGNED_BYTE, lodMaskPx.data());
            glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            glActiveTexture(GL_TEXTURE0);
            lodMaskPrev = lodMaskPx;
            ++lodMaskUploads;
        }
        // 6. Aufräumen: Kacheln, die 5 s lang nicht gebraucht wurden
        for (auto it = lodNodes.begin(); it != lodNodes.end();) {
            LodNode& n = it->second;
            if (n.mode == 0 && !lodDesiredSet.count(it->first) && t - n.seen > 5.0 && !n.requested) { lodFreeNode(n); it = lodNodes.erase(it); }
            else ++it;
        }
        if (t - lodTrimT > 10.0) { lodTrimT = t; lodStore->trim(pcx, pcz, viewR + 6); lodRaw->trim(pcx, pcz, viewR + 3); }
    }
    // Kacheln zeichnen (nach den undurchsichtigen echten Chunks, mit dem normalen Welt-Programm)
    void lodDraw(const Frustum& fr) {
        lodTris = 0; lodDraws = 0; lodSolidDraws = 0;
        if (!lodWasActive || lodNodes.empty()) return;
        // ab 2.00 zwei Gruppen: ruhige Kacheln (voll gezeigt, nicht neben überblendenden echten Chunks) mit dem schnellen Programm
        // ohne discard; überblendende und an echte Chunks grenzende mit Blue Noise und Maske
        static std::vector<const LodNode*> calm, dith;
        calm.clear(); dith.clear();
        for (auto& kv : lodNodes) {
            const LodNode& n = kv.second;
            if (n.mode == 0 || !n.vao || n.n == 0) continue;
            float x0, z0, x1, z1; lodRect(n.lvl, n.tx, n.tz, x0, z0, x1, z1);
            if (!fr.box(x0, n.minY - 1.f, z0, x1, n.maxY + 1.f, z1)) continue;
            // ab 2.01 auf allen Stufen: liegt ein echter Chunk in der Kachel, wird sie mit Maske gezeichnet (vorher nur Stufe 1;
            // eine gröbere Kachel, die beim schnellen Bewegen noch über echten Chunks stand, flimmerte dann gegen deren Gelände)
            const bool nearReal = lodRealTiles.count(lod::tkey(n.lvl, n.tx, n.tz)) != 0;
            if (n.lvl == 1 && nearReal) {  // ganz von echten Chunks bedeckt: nichts zu sehen
                bool all = true;
                const int c0x = n.tx * 4, c0z = n.tz * 4;
                for (int a = 0; a < 4 && all; ++a) for (int b = 0; b < 4 && all; ++b) {
                    auto g = gpu.find(ckey(c0x + a, c0z + b));
                    all = g != gpu.end() && g->second.realA >= 1.f;
                }
                if (all) continue;
            }
            ((n.mode == 2 && !nearReal && progSolid) ? calm : dith).push_back(&n);
        }
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, lodPalTex);
        auto drawSet = [&](const std::vector<const LodNode*>& set, GLint locOff, bool dither) {
            for (const LodNode* np : set) {
                const LodNode& n = *np;
                float x0, z0, x1, z1; lodRect(n.lvl, n.tx, n.tz, x0, z0, x1, z1);
                glUniform3f(locOff, x0 - rOrg[0], 0.f, z0 - rOrg[2]);
                if (dither) { glUniform1f(uDLo, n.mode == 3 ? n.f : 0.f); glUniform1f(uDHi, n.mode == 1 ? n.f : 1.f); }
                glBindVertexArray(n.vao);
                glDrawElements(GL_TRIANGLES, n.n, GL_UNSIGNED_INT, (void*)0);
                lodTris += n.n / 3; ++lodDraws; ++statDraws;
            }
        };
        if (!calm.empty()) {
            glUseProgram(progSolid);  // (seine Uniform-Werte stammen vom festen Durchgang dieses Bildes)
            glUniform1f(uSolidPosScale, 1.f); glUniform1f(uSolidFade, 1.f);
            drawSet(calm, uSolidPosOff, false);
            lodSolidDraws = int(calm.size());
            glUseProgram(progWorld);
        }
        if (!dith.empty()) {
            glUniform1f(uPosScale, 1.f);
            glUniform1f(uFade, 1.f);
            glUniform1f(uDith, 1.f);
            glUniform1f(uLodMaskOn, 1.f);
            drawSet(dith, uPosOff, true);
            glUniform1f(uDith, 0.f); glUniform1f(uLodMaskOn, 0.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, 1.f);
        }
        glBindVertexArray(0);
        glBindTexture(GL_TEXTURE_2D, tex);
        statTris += lodTris;
    }

    // Chunks nachladen: Erzeugen und Meshen laufen in Hintergrund-Threads; hier werden nur Aufträge vergeben,
    // fertige Chunks übernommen und fertige Meshes hochgeladen (mit Zeitbudget, damit kein Bild zu lange dauert).
    static constexpr size_t GEN_MAX = 6;  // höchstens so viele Chunks gleichzeitig in den Erzeuger-Threads
    // fertig erzeugte Chunks aus den Erzeuger-Threads einhängen (ohne Grafik: geht auch, wenn die App im Hintergrund ist)
    void takeGenerated() {
        GenResult gr;
        while (workers.popGen(gr)) {
            if (gr.epoch != genEpoch || !gr.chunk) continue;
            const int gcx = gr.chunk->cx, gcz = gr.chunk->cz;
            pendingGen.erase(ckey(gcx, gcz));
            if (gr.fromCache) ++lodRawHits;
            if (world.insertGenerated(std::move(gr.chunk)) && lodWasActive && gr.sum) {  // ab 2.00 Zusammenfassung aus dem Erzeuger-Thread
                const Chunk* c = world.find(gcx, gcz);
                if (c && !c->edited) lodStore->put(gcx, gcz, gr.sum);
            }
        }
    }
    // ab 2.03: Umgebung der Mitspieler laden (für Tiere, Wasser und Öfen dort; gezeichnet wird sie hier nicht)
    void mpStreamPeers(size_t& genFlight) {
        if (mpRole == MP_HOST) {
            for (const MpPeer& p : mpPeers) {
                if (!p.joined || !p.hasPos) continue;
                const int qcx = World::floorDiv(int(std::floor(p.x)), CX), qcz = World::floorDiv(int(std::floor(p.z)), CZ);
                const int R = MOB_CHUNKS;
                for (int dx = -R; dx <= R; ++dx)
                    for (int dz = -R; dz <= R; ++dz) {
                        if (dx * dx + dz * dz > R * R + R) continue;
                        const int cx = qcx + dx, cz = qcz + dz;
                        const int64_t k = ckey(cx, cz);
                        if (!world.find(cx, cz)) {
                            if (!pendingGen.count(k) && genFlight < GEN_MAX) {
                                const int sv = world.sdVerFor(cx, cz);
                                workers.pushGen(GenJob{cx, cz, world.seed(), genEpoch, world.terrain(), sv, world.worldMode()});
                                world.noteSdVer(cx, cz, sv);
                                pendingGen.insert(k);
                                ++genFlight;
                            }
                        } else if (!spawnedChunks.count(k) && std::abs(dx) <= MOB_CHUNKS && std::abs(dz) <= MOB_CHUNKS) {
                            spawnedChunks.insert(k);
                            if (mrnd() < 0.10f) spawnPack(cx, cz);
                        }
                    }
            }
        }
    }

    void stream() {
        int pcx, pcz;
        playerChunk(pcx, pcz);
        const double tStart = now();
        if (now() - lastUnloadT > 3.0) {  // alle 3 s: unveränderte Chunks weit außerhalb der Sichtweite freigeben
            lastUnloadT = now();
            if (mpRole == MP_HOST && !mpPeers.empty()) world.unloadFar(pcx, pcz, fullR() + 3, [&](int cx, int cz) { return mpChunkNearPeer(cx, cz, MOB_CHUNKS + 2); });  // ab 2.03
            else world.unloadFar(pcx, pcz, fullR() + 3);
        }
        takeGenerated();  // 1. fertig erzeugte Chunks übernehmen (schnell: nur einhängen)
        {   // 2. fertige Meshes hochladen: Änderungen durch den Spieler immer sofort, sonst höchstens etwa 4 ms pro Bild
            MeshResult mr;
            auto take = [&](MeshResult& r, bool editJob) {
                if (r.epoch != genEpoch) return;
                const int64_t k = ckey(r.cx, r.cz);
                if (editJob) pendingEdit.erase(k); else pendingMesh.erase(k);
                if (!world.find(r.cx, r.cz) || !inMeshRange(r.cx - pcx, r.cz - pcz)) return;
                auto it = gpu.find(k);
                if (it == gpu.end() && r.mesh.mask != 0xFF) return;  // Teil-Mesh ohne vorhandenes Mesh: nichts zu ersetzen
                GpuChunk& g = gpu[k];
                upload(g, r.mesh, r.cx, r.cz, r.seq);  // je Abschnitt nur, wenn neuer
                mapPending.insert(k);  // ab 1.56: erkundet -> auf die Karte (ab 1.66 gesammelt, siehe flushMap)
                if (g.born < 0) g.born = now();
            };
            while (workers.edit.pop(mr)) {
                if (mr.epoch != genEpoch) continue;
                pendingEdit.erase(ckey(mr.cx, mr.cz));
                if (heldEdits.empty()) heldEditsT = now();
                heldEdits.push_back(std::move(mr));
            }
            if (!heldEdits.empty() && (pendingEdit.empty() || now() - heldEditsT > 0.12)) {  // alle zusammen hochladen (ab 1.80 nur noch 1-2 Chunks: kürzer warten)
                for (auto& r : heldEdits) take(r, true);
                heldEdits.clear();
            }
            while (now() - tStart < 0.004 && (workers.mesh.pop(mr) || workers.mesh2.pop(mr))) take(mr, false);
        }
        flushMap(mapOpen ? SIZE_MAX : 2);  // ab 1.66: Karte bei Bedarf
        // 3. Aufträge vergeben, nächste Chunks zuerst (wenige gleichzeitig, damit beim Laufen die Nähe Vorrang behält)
        size_t genFlight = workers.genInFlight(), meshFlight = workers.meshInFlight();
        const size_t MESH_MAX = 6;  // ab 1.65: zwei Mesh-Threads, ab 1.66 zwei Erzeuger-Threads (GEN_MAX ab 2.04 als Konstante der Klasse)
        int scanBudget = 1;
        const int vr2 = fullR() * fullR() + fullR();
        auto inView = [&](int cx, int cz) { const int dx = cx - pcx, dz = cz - pcz; return dx * dx + dz * dz <= vr2; };
        updateLoadOrder();  // ab 1.66: in Blickrichtung zuerst
        if (!world.editLog.empty()) {  // ab 1.80: Chunks der letzten Spieler-Änderungen (mit Nachbar, wenn am Rand)
            if (now() - editChunksT > 0.5) editChunks.clear();
            editChunksT = now();
            for (const auto& e : world.editLog) {
                const int ecx = World::floorDiv(e[0], CX), ecz = World::floorDiv(e[1], CZ), elx = e[0] - ecx * CX, elz = e[1] - ecz * CZ;
                editChunks.insert(ckey(ecx, ecz));
                if (elx == 0) editChunks.insert(ckey(ecx - 1, ecz));
                if (elx == CX - 1) editChunks.insert(ckey(ecx + 1, ecz));
                if (elz == 0) editChunks.insert(ckey(ecx, ecz - 1));
                if (elz == CZ - 1) editChunks.insert(ckey(ecx, ecz + 1));
            }
            world.editLog.clear();
            // diese zuerst vergeben (der Vorrang-Thread arbeitet der Reihe nach)
            std::stable_partition(loadOrder.begin(), loadOrder.end(), [&](const std::pair<int, int>& o) { return editChunks.count(ckey(pcx + o.first, pcz + o.second)) != 0; });
            loadOrderYaw = 1e9f;  // Reihenfolge beim nächsten Mal wieder nach Blickrichtung
        }
        mpStreamPeers(genFlight);  // ab 2.03 Umgebung der Mitspieler
        int remeshBudget = 3;  // ab 1.66: höchstens 3 Neubauten schon vorhandener Chunks je Bild (Spieler-Änderungen ausgenommen)
        for (auto& o : loadOrder) {
            const int cx = pcx + o.first, cz = pcz + o.second;
            const int64_t k = ckey(cx, cz);
            Chunk* cp = world.findMut(cx, cz);
            if (!cp) {
                if (!pendingGen.count(k) && genFlight < GEN_MAX) {
                    const int sv = world.sdVerFor(cx, cz);  // ab 1.85: Stand der Schwefeltiefe für diesen Chunk
                    GenJob gj{cx, cz, world.seed(), genEpoch, world.terrain(), sv, world.worldMode()};
                    if (lodWasActive) {  // ab 2.00: vom LOD schon erzeugte Chunks nur auspacken; Zusammenfassung im Erzeuger-Thread
                        lodRaw->take(cx, cz, gj.cached);
                        if (lodColors && lodColors->ready) gj.lodColors = lodColors;
                    }
                    workers.pushGen(std::move(gj));
                    world.noteSdVer(cx, cz, sv);
                    pendingGen.insert(k);
                    ++genFlight;
                }
                continue;
            }
            Chunk& c = *cp;
            if (mpRole != MP_CLIENT && !spawnedChunks.count(k) && std::abs(o.first) <= MOB_CHUNKS && std::abs(o.second) <= MOB_CHUNKS) {
                // erster Besuch (ab 1.35 erst, wenn der Chunk höchstens 4 Chunks entfernt ist): mit 10 % Wahrscheinlichkeit eine Gruppe Tiere
                spawnedChunks.insert(k);
                if (mrnd() < 0.10f) spawnPack(cx, cz);
            }
            if (c.edited && scanBudget > 0 && !leafScanned.count(k)) {  // z.B. nach dem Laden: Laub ohne Stamm aufspüren
                bool all = true;
                for (int ddx = -1; ddx <= 1 && all; ++ddx)
                    for (int ddz = -1; ddz <= 1; ++ddz)
                        if (!world.find(cx + ddx, cz + ddz)) { all = false; break; }
                if (all) {
                    leafScanned.insert(k);
                    --scanBudget;
                    scheduleOrphansIn(cx * CX, 0, cz * CZ, cx * CX + CX - 1, CY - 1, cz * CZ + CZ - 1);
                }
            }
            auto it = gpu.find(k);
            const bool hasMesh = it != gpu.end();
            if (hasMesh && !c.dirty) continue;
            const bool near = std::abs(cx - pcx) <= 1 && std::abs(cz - pcz) <= 1;
            // Änderungen direkt beim Spieler (Abbauen, Setzen): ab 1.65 nicht mehr im Haupt-Thread, sondern im eigenen Vorrang-Thread,
            // und nur die betroffenen Höhenabschnitte (Ergebnis nach 1-2 Bildern). Wachstum, Laubzerfall usw. laufen wie bisher im
            // normalen Mesh-Thread.
            // ab 1.80: über den Vorrang-Thread nur noch der Chunk mit dem geänderten Block und, liegt der Block am Rand, der Nachbar
            // auf dieser Seite (sonst ein Loch zum Durchsehen). Die übrigen Nachbarn (nur Licht) laufen über den normalen Weg und
            // werden über mehrere Bilder verteilt hochgeladen.
            if (hasMesh && near && now() - lastEditT < 0.5 && editChunks.count(k)) {
                if (pendingEdit.count(k)) continue;  // läuft gerade; danach gleich noch einmal (dirty bleibt)
                const uint8_t mask = c.dirtyMask ? c.dirtyMask : uint8_t(0xFF);
                MeshJob j{cx, cz, genEpoch, ++meshSeq, MeshSource::snapshot(world, cx, cz, &snapCache), mask};
                workers.edit.push(std::move(j));
                pendingEdit.insert(k);
                c.dirty = false; c.dirtyMask = 0;
                continue;
            }
            if (pendingMesh.count(k)) continue;  // läuft schon; ist er inzwischen wieder geändert, kommt er danach erneut dran
            if (!hasMesh) {  // erstes Mesh erst, wenn alle 8 Nachbarn im Sichtkreis da sind (ab 1.54 auch die schrägen: Licht)
                bool wait = false;
                for (int ddx = -1; ddx <= 1 && !wait; ++ddx)
                    for (int ddz = -1; ddz <= 1; ++ddz)
                        if ((ddx || ddz) && !world.find(cx + ddx, cz + ddz) && inView(cx + ddx, cz + ddz)) { wait = true; break; }
                if (wait) continue;
            }
            if (meshFlight >= MESH_MAX) continue;
            if (hasMesh && !remeshSettled(k, c)) continue;  // ab 1.66: Änderungen bündeln
            if (hasMesh && remeshBudget <= 0) continue;
            if (hasMesh) { --remeshBudget; remeshWait.erase(k); }
            const uint8_t mask = hasMesh && c.dirtyMask ? c.dirtyMask : uint8_t(0xFF);  // ab 1.65: nur geänderte Abschnitte
            workers.pushMesh(MeshJob{cx, cz, genEpoch, ++meshSeq, MeshSource::snapshot(world, cx, cz, &snapCache), mask});
            pendingMesh.insert(k);
            ++meshFlight;
            c.dirty = false; c.dirtyMask = 0;
        }
        if (remeshWait.size() > 512) remeshWait.clear();  // (Reste entladener Chunks)
        for (auto it = gpu.begin(); it != gpu.end();) {  // weit entfernte Meshes freigeben
            int cx = (int)(it->first >> 32), cz = (int)(uint32_t)(it->first & 0xffffffffu);
            if (!inMeshRange(cx - pcx, cz - pcz) && (!lodWasActive || it->second.realA <= 0.f)) {  // ab 1.97 kreisförmig; ab 1.99 erst nach dem Überblenden
                freeChunk(it->second);
                it = gpu.erase(it);
            } else {
                ++it;
            }
        }
        const double tl0 = now();
        lodUpdate();  // ab 1.99 Detailstufen
        perfLodAcc += now() - tl0;  // ab 2.00 Messanzeige
    }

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
    float panelK() const {  // vergrößern nur so weit, wie das Feld noch ganz auf den Bildschirm passt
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
    float panelInX(float x) const { return W * 0.5f + (x - W * 0.5f) / panelKCur; }
    float panelInY(float y) const { return H * 0.5f + (y - H * 0.5f) / panelKCur; }
    void beginPanelXf() {
        panelKCur = panelK();
        uiXfK = panelKCur; uiXfOn = true;
        uiXfBox[0] = uiXfBox[1] = 1e9f; uiXfBox[2] = uiXfBox[3] = -1e9f;
    }
    void endPanelXf() {
        uiXfOn = false;
        if (uiXfBox[2] > uiXfBox[0]) for (int i = 0; i < 4; ++i) panelExt[i] = uiXfBox[i];
    }
    bool uiXfFull(float x0, float y0, float x1, float y1) const { return x0 <= 1.f && y0 <= 1.f && x1 >= W - 1.f && y1 >= H - 1.f; }
    void uiXfPt(float& x, float& y) {
        uiXfBox[0] = std::min(uiXfBox[0], x); uiXfBox[1] = std::min(uiXfBox[1], y);
        uiXfBox[2] = std::max(uiXfBox[2], x); uiXfBox[3] = std::max(uiXfBox[3], y);
        x = W * 0.5f + (x - W * 0.5f) * uiXfK; y = H * 0.5f + (y - H * 0.5f) * uiXfK;
    }
    void uiTri(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
        if (uiXfOn) { uiXfPt(x0, y0); uiXfPt(x1, y1); uiXfPt(x2, y2); }
        a *= uiFade;
        uiB.push_back(UiV{x0, y0, 0, 0, r, g, b, a, 0}); uiB.push_back(UiV{x1, y1, 0, 0, r, g, b, a, 0}); uiB.push_back(UiV{x2, y2, 0, 0, r, g, b, a, 0});
    }
    // Viereck aus 4 Ecken in Streifen-Reihenfolge (0 1 / 2 3); tex: uv der Ecken (nullptr = einfarbig)
    void uiQuad(const float* v0, const float* uv, float r, float g, float b, float a) {
        const float m = uv ? 1.f : 0.f;
        a *= uiFade;
        float v[8] = {v0[0], v0[1], v0[2], v0[3], v0[4], v0[5], v0[6], v0[7]};
        if (uiXfOn && !uiXfFull(std::min(v[0], v[6]), std::min(v[1], v[7]), std::max(v[0], v[6]), std::max(v[1], v[7])))
            for (int i = 0; i < 4; ++i) uiXfPt(v[2 * i], v[2 * i + 1]);
        auto P = [&](int i) { return UiV{v[2 * i], v[2 * i + 1], uv ? uv[2 * i] : 0.f, uv ? uv[2 * i + 1] : 0.f, r, g, b, a, m}; };
        uiB.push_back(P(0)); uiB.push_back(P(1)); uiB.push_back(P(2));
        uiB.push_back(P(1)); uiB.push_back(P(3)); uiB.push_back(P(2));
    }
    void uiFlush() {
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
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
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
        glDisableVertexAttribArray(1); glDisableVertexAttribArray(2); glDisableVertexAttribArray(3);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        uiB.clear();
    }
    void rect(float x, float y, float w, float h, float r, float g, float b, float a) {
        const float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
        uiQuad(v, nullptr, r, g, b, a);
    }

    // Kachel auf ein beliebiges Viereck (Ecken: oben links, oben rechts, unten links, unten rechts); mirror = waagerecht gespiegelt
    void texQuad(const float* px, const float* py, int tile, bool mirror, float tint, float alpha = 1.f) {
        const float inv = 1.f / ATLAS_N, e = 0.02f;
        const float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
        float u0 = (tx + e) * inv, u1 = (tx + 1.f - e) * inv;
        const float t0 = (ty + e) * inv, t1 = (ty + 1.f - e) * inv;
        if (mirror) std::swap(u0, u1);
        const float v[8] = {px[0], py[0], px[1], py[1], px[2], py[2], px[3], py[3]};
        const float uv[8] = {u0, t0, u1, t0, u0, t1, u1, t1};
        uiQuad(v, uv, tint, tint, tint, alpha);
    }

    // ----- Gegenstand in der rechten Hand, räumlich (eigene Projektion, vor der Welt) -----
    // Werkzeuge und Items: das Pixelbild wird 1/16 dick "ausgestanzt" (Vorder-, Rückseite und Kanten je Pixel).
    // Blöcke: kleiner Würfel. Der Schlag kippt den Gegenstand um seinen Griff nach vorn (vom Spieler weg) und nach unten.
    std::vector<uint8_t> atlasPx;
    std::unordered_map<int, std::vector<Vertex>> handMeshes;
    const std::vector<Vertex>& handMesh(uint8_t t, uint16_t variant = 0) {  // variant ab 1.67: zweites Treppenmaterial
        const bool alt = variant == 1 && isShapedItem(t) && shapeAltMat(t) != AIR;  // ab 1.70 auch Stufen
        const bool volt = variant == 1 && t == AZURITE_ORE;  // ab 1.68 Voltariterz
        const bool byDmg = t == FURNITURE || t == WOOD_DOOR || t == PLASTIC || t == XITEM || (t == BALLOON && isRaftDmg(variant));  // ab 1.76 auch Höhlenfunde und Flöße
        const int key = int(t) | ((alt || volt) ? 0x100 : 0) | (byDmg ? int(variant + 1) << 9 : 0);  // ab 1.69 Möbel je Art/Holz, ab 1.71 Türen je Holz, ab 1.73 Kunststoff
        auto it = handMeshes.find(key);
        if (it != handMeshes.end()) return it->second;
        std::vector<Vertex>& V = handMeshes[key];
        const float inv = 1.f / ATLAS_N, e = 0.02f;
        auto quad = [&](const float* a, const float* b, const float* c, const float* d, float u0, float v0, float u1, float v1, float sh) {
            // a: oben links, b: oben rechts, c: unten rechts, d: unten links (als zwei Dreiecke)
            const Vertex A{a[0], a[1], a[2], u0, v0, sh, 0.f, 1.f}, B{b[0], b[1], b[2], u1, v0, sh, 0.f, 1.f};
            const Vertex C{c[0], c[1], c[2], u1, v1, sh, 0.f, 1.f}, D{d[0], d[1], d[2], u0, v1, sh, 0.f, 1.f};
            V.insert(V.end(), {A, B, C, A, C, D});
        };
        const bool plasticBlock = (t == PLASTIC && plasticIsBlock(variant)) || t == POLYMERIZER_ITEM || (t == XITEM && xitemCube(variant));  // ab 1.73 (ab 1.74 ohne Scheiben), ab 1.76 Zerkleinerer
        const bool block = plasticBlock || (isBlockType(t) && !(t == TORCH || t == PHANTOM_TORCH || isCrossPlant(t) || isLadder(t) || t == ANVIL || t == RESPAWN_CORE || isConnBlock(t)));
        if (block) {  // Würfel 0..1
            uint8_t m = volt ? uint8_t(VOLTARITE_ORE) : (alt ? shapeAltMat(t) : (t == STONE_BRICKS_ITEM ? STONE_BRICKS_B : (t == SNOW_BRICKS_ITEM ? SNOW_BRICKS_B : (isShapedItem(t) ? shapeMat(t) : t))));
            int mmeta = 0;
            if (t == PLASTIC) {
                const int pf = plasticForm(variant);
                m = pf == PF_LAMP ? PLAMP_B : (pf == PF_GLASS ? DGLASS_B : PLASTIC_B);
                mmeta = plasticColor(variant) << 4;
            }
            if (t == POLYMERIZER_ITEM) { m = POLY_B; mmeta = 2; }  // Vorderseite nach Süden (zum Betrachter)
            if (t == XITEM) { m = xitemBlock(variant); mmeta = m == CRUSHER_B ? 2 : 0; }  // ab 1.81 auch Basalt und Basaltziegel
            const bool slabLike = isSlabItem(t) || (t == PLASTIC && plasticForm(variant) == PF_SLAB);
            static const float F[6][4][3] = {
                {{1,1,1},{1,1,0},{1,0,0},{1,0,1}}, {{0,1,0},{0,1,1},{0,0,1},{0,0,0}}, {{0,1,0},{1,1,0},{1,1,1},{0,1,1}},
                {{0,0,1},{1,0,1},{1,0,0},{0,0,0}}, {{0,1,1},{1,1,1},{1,0,1},{0,0,1}}, {{1,1,0},{0,1,0},{0,0,0},{1,0,0}}};
            static const float SH[6] = {0.80f, 0.80f, 1.0f, 0.5f, 0.9f, 0.9f};
            for (int f = 0; f < 6; ++f) {
                const int tile = tileFor(m, f, mmeta);
                const float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
                const bool side = slabLike && f != 2 && f != 3;  // Stufe: Seiten zeigen nur die untere Hälfte der Kachel
                quad(F[f][0], F[f][1], F[f][2], F[f][3], (tx + e) * inv, (ty + (side ? 0.5f : e)) * inv, (tx + 1 - e) * inv, (ty + 1 - e) * inv, SH[f]);
            }
            if (slabLike) for (Vertex& v : V) v.y *= 0.5f;  // ab 1.53: halber Würfel
            return V;
        }
        // Pixelbild ausstanzen, ab 1.39 nicht mehr gespiegelt (so wie im Inventar); x 0..1, y 0..1 (oben), Dicke 1/16
        const int tile = iconTile(t, byDmg ? variant : 0);
        const int ax = (tile % ATLAS_N) * TILE_PX, ay = (tile / ATLAS_N) * TILE_PX;
        auto opaqueAt = [&](int x, int y) {
            if (x < 0 || y < 0 || x >= TILE_PX || y >= TILE_PX || atlasPx.empty()) return false;
            return atlasPx[(size_t(ay + y) * ATLAS_PX + ax + x) * 4 + 3] >= 128;
        };
        const float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N), d = 0.5f / 16.f, px = 1.f / TILE_PX;
        {   // Vorderseite wie im Inventar, Rückseite (von hinten gesehen) entsprechend gespiegelt
            const float a[3] = {0, 1, d}, b[3] = {1, 1, d}, c[3] = {1, 0, d}, dd[3] = {0, 0, d};
            quad(a, b, c, dd, (tx + e) * inv, (ty + e) * inv, (tx + 1 - e) * inv, (ty + 1 - e) * inv, 1.f);
            const float a2[3] = {1, 1, -d}, b2[3] = {0, 1, -d}, c2[3] = {0, 0, -d}, d2[3] = {1, 0, -d};
            quad(a2, b2, c2, d2, (tx + 1 - e) * inv, (ty + e) * inv, (tx + e) * inv, (ty + 1 - e) * inv, 0.75f);
        }
        for (int y = 0; y < TILE_PX; ++y)  // Kanten: je Pixel, wo der Nachbar durchsichtig ist (Farbe dieses Pixels)
            for (int x = 0; x < TILE_PX; ++x) {
                if (!opaqueAt(x, y)) continue;
                const float u = (tx + (float(x) + 0.5f) / TILE_PX) * inv, v = (ty + (float(y) + 0.5f) / TILE_PX) * inv;
                const float x0 = x * px, x1 = x0 + px, y1 = 1.f - y * px, y0 = y1 - px;
                if (!opaqueAt(x - 1, y)) { const float a[3] = {x0, y1, -d}, b[3] = {x0, y1, d}, c[3] = {x0, y0, d}, e2[3] = {x0, y0, -d}; quad(a, b, c, e2, u, v, u, v, 0.62f); }
                if (!opaqueAt(x + 1, y)) { const float a[3] = {x1, y1, d}, b[3] = {x1, y1, -d}, c[3] = {x1, y0, -d}, e2[3] = {x1, y0, d}; quad(a, b, c, e2, u, v, u, v, 0.62f); }
                if (!opaqueAt(x, y - 1)) { const float a[3] = {x0, y1, -d}, b[3] = {x1, y1, -d}, c[3] = {x1, y1, d}, e2[3] = {x0, y1, d}; quad(a, b, c, e2, u, v, u, v, 0.9f); }
                if (!opaqueAt(x, y + 1)) { const float a[3] = {x0, y0, d}, b[3] = {x1, y0, d}, c[3] = {x1, y0, -d}, e2[3] = {x0, y0, -d}; quad(a, b, c, e2, u, v, u, v, 0.5f); }
            }
        return V;
    }
    static void mTrans(float* m, float x, float y, float z) { for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.f : 0.f; m[12] = x; m[13] = y; m[14] = z; }
    static void mScale(float* m, float s) { for (int i = 0; i < 16; ++i) m[i] = 0.f; m[0] = m[5] = m[10] = s; m[15] = 1.f; }
    static void mRot(float* m, int axis, float a) {  // 0 = um X, 1 = um Y, 2 = um Z
        for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.f : 0.f;
        const float c = std::cos(a), s = std::sin(a);
        if (axis == 0) { m[5] = c; m[6] = s; m[9] = -s; m[10] = c; }
        else if (axis == 1) { m[0] = c; m[2] = -s; m[8] = s; m[10] = c; }
        else { m[0] = c; m[1] = s; m[4] = -s; m[5] = c; }
    }
#ifndef TOOL_SIZE
#define TOOL_SIZE 0.66f
#define TOOL_PX 0.16f   // Abstand des Griffs vom rechten Bildrand
#define TOOL_PY 0.02f   // Abstand des Griffs vom unteren Bildrand
#define TOOL_CHOP 50.f
#define TOOL_SIDE 35.f  // ab 1.53: Schlag zugleich nach links
#endif
#ifndef HAND_YAW
#define HAND_YAW 2.75f
#define HAND_TILT -0.10f
#define HAND_PITCH 0.15f
#endif
    void draw3DHand(const float* skyCol) {
        (void)skyCol;
        const Stack& st = inv.slots[selected];
        const bool has = !st.empty();  // ab 1.61: auch mit leerer Hand ist der Arm zu sehen
        const uint8_t t = has ? st.type : uint8_t(AIR);
        static const std::vector<Vertex> NONE;
        const std::vector<Vertex>& V = has ? handMesh(t, st.dmg) : NONE;
        ToolInfo ti; SwordInfo si;
        // ab 1.50 wieder in der Hand: Werkzeuge, Schwerter und die Angel, mit eigener Schlag-/Abbau-Bewegung (nach der Vorlage)
        const bool can = has && isX(st, XI_CAN);  // ab 1.80 Gießkanne: wie ein Werkzeug in der Faust, aufrecht, Ausguss links
        const bool tool = has && (can || toolInfo(t, ti) || swordInfo(t, si) || t == FISHING_ROD || t == SLINGSHOT || isWand(t) || t == GLOWSTICK);  // ab 1.67 auch Zauberstäbe und Leuchtstab  // ab 1.61 auch die Steinschleuder
        const bool block = has && (((t == PLASTIC && plasticIsBlock(st.dmg)) || t == POLYMERIZER_ITEM || (t == XITEM && xitemCube(st.dmg))) ||
                                   (isBlockType(t) && !(t == TORCH || t == PHANTOM_TORCH || isCrossPlant(t) || isLadder(t) || t == ANVIL || t == RESPAWN_CORE || isConnBlock(t))));
        const float k = std::sin(3.14159265f * std::min(1.f, swingPh));  // 0 -> 1 -> 0 während eines Schlags
        const float bob = std::sin(bobPhase) * bobAmp * 0.03f;
        if (tool || !has) {  // ab 1.61: Werkzeuge (und die leere Hand) wie in der Außenperspektive mit dem Arm der Figur gehalten und nach vorn geschlagen
            float light, torchL, blueL;
            approxLight(pos.x, pos.y + 1.5f, pos.z, light, torchL, blueL);
            static std::vector<Vertex> A;
            A.clear();
            if (can) firstPersonCan(V, canTilt(), std::min(1.f, swingPh), bob, float(W) / float(H), std::max(light, 0.25f), A);
            else firstPersonTool(V, t == SLINGSHOT ? 3 : 0, std::min(1.f, swingPh), bob, float(W) / float(H), std::max(light, 0.25f), A, t != FISHING_ROD);
            for (Vertex& v : A) v.torch = std::max(torchL, handLightKind() > 0.f ? 0.6f : 0.f);
            float proj[16];
            perspective(proj, 70.f * 3.14159265f / 180.f, float(W) / float(H), 0.05f, 10.f);
            glClear(GL_DEPTH_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glDisable(GL_BLEND);
            glUseProgram(progWorld);
            glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
            glUniform1f(uFade, 1.f);
            glUniformMatrix4fv(uMvp, 1, GL_FALSE, proj);
            glUniform3f(uPosOff, 0.f, 0.f, 0.f);
            glUniform3f(uCam, 0.f, 0.f, 0.f);
            glUniform3f(uTint, 1.f, 1.f, 1.f);
            glUniform4f(uHand, 0.f, 0.f, 0.f, 0.f);
            setGhostLights(false);
            glUniform1f(uAlpha, 1.f);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
            for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].sky);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)A.size());
            return;
        }
        // Aufbau (Kamera schaut nach -Z, x rechts, y oben): M = Lage * Schlag * Haltung * Größe * (Griff in den Ursprung)
        float pv[3], piv[3], size, yaw, tilt, pitch0;
        if (tool) {  // ab 1.50 wie in der Vorlage: Griff unten rechts in der Hand, Kopf nach links oben (Bild von hinten gesehen)
            // ganz unten rechts in die Ecke, unabhängig vom Seitenverhältnis: sichtbare halbe Breite/Höhe in 1 Einheit Abstand
            const float halfH = std::tan(35.f * 3.14159265f / 180.f), halfW = halfH * float(W) / float(H);
            pv[0] = halfW - TOOL_PX; pv[1] = -halfH + TOOL_PY; pv[2] = -1.0f; piv[0] = 0.12f; piv[1] = 0.12f; piv[2] = 0.f; size = TOOL_SIZE;  // ab 1.50: 30 % kleiner, ganz in der Ecke
            yaw = HAND_YAW; tilt = HAND_TILT; pitch0 = HAND_PITCH;
        }
        else if (block) {  // ab 1.59 so weit rechts wie die Werkzeuge (vorher fest bei x = 0,56, auf breiten Bildschirmen zu weit links)
            const float halfH = std::tan(35.f * 3.14159265f / 180.f), halfW = halfH * float(W) / float(H);
            pv[0] = halfW - TOOL_PX - 0.42f; pv[1] = -0.42f; pv[2] = -1.0f; piv[0] = 0.5f; piv[1] = 0.5f; piv[2] = 0.5f; size = 0.36f; yaw = 0.75f; tilt = 0.f; pitch0 = 0.35f;
        }
        else { pv[0] = 0.60f; pv[1] = -0.52f; pv[2] = -1.0f; piv[0] = 0.5f; piv[1] = 0.3f; piv[2] = 0.f; size = 0.48f; yaw = -0.5f; tilt = 0.12f; pitch0 = 0.1f; }
        if (eatT >= 0.f && !tool && !block && isBandage(eatStack)) {  // ab 1.87 Verband: Hand geht nach unten zur Mitte und wickelt in Kreisen
            const float e = std::min(1.f, eatT / 0.30f), ee = e * e * (3.f - 2.f * e);
            const float back = std::max(0.f, (eatT - (BANDAGE_TIME - 0.20f)) / 0.20f);
            const float w = ee * (1.f - back);
            const float ph = std::max(0.f, eatT - 0.25f) * (2.f * 3.14159265f / 0.60f);  // eine Windung je 0,6 s
            pv[0] += (0.02f - pv[0]) * w + std::cos(ph) * 0.09f * w;
            pv[1] += (-0.38f - pv[1]) * w + std::sin(ph) * 0.05f * w;
            pv[2] += (-0.80f - pv[2]) * w + std::sin(ph) * 0.06f * w;
            yaw = yaw * (1.f - w) + 0.6f * std::cos(ph) * w; tilt += 0.35f * w * std::sin(ph);
        } else if (eatT >= 0.f && !tool && !block) {  // ab 1.76 Essen: das Stück wandert zum Mund und wippt beim Kauen
            const float e = std::min(1.f, eatT / 0.22f), ee = e * e * (3.f - 2.f * e);
            const float back = std::max(0.f, (eatT - (EAT_TIME - 0.12f)) / 0.12f);  // am Ende kurz zurück
            const float w = ee * (1.f - back);
            const float chew = std::sin(eatT * 16.f) * 0.035f * w;
            pv[0] += (0.10f - pv[0]) * w; pv[1] += (-0.33f - pv[1]) * w + chew; pv[2] += (-0.78f - pv[2]) * w;
            yaw *= 1.f - w; tilt += 0.25f * w * std::sin(eatT * 8.f);
        }
        // Schlag: Fortschritt p 0..1;
        //   verschieben (-0,4 sin(sqrt(p) pi), 0,2 sin(sqrt(p) 2pi), -0,2 sin(p pi)),
        //   drehen Y(45 - 20 sin(p^2 pi)), Z(-20 sin(sqrt(p) pi)), X(-80 sin(sqrt(p) pi)), Y(-45)
        (void)k;
        const float PI = 3.14159265f, D = PI / 180.f;
        const bool sw = swingPh < 1.f;
        const float p = std::min(1.f, swingPh), sq = std::sqrt(p);
        float f = sw ? std::sin(p * p * PI) : 0.f, f1 = sw ? std::sin(sq * PI) : 0.f;
        float ox = sw ? -0.4f * std::sin(sq * PI) : 0.f, oy = sw ? 0.2f * std::sin(sq * 2.f * PI) : 0.f, oz = sw ? -0.2f * std::sin(p * PI) : 0.f;
        float aY = 20.f, aZ = 20.f, aX = 80.f, toolChop = 0.f, toolSide = 0.f;
        if (tool) {
            // Werkzeug-Schlag (ab 1.50), ruhiger als bei Blöcken: ein glatter Bogen ohne Nachwippen. Das Werkzeug kippt um den
            // Griff nach vorn, vom Spieler weg (Drehung um die Querachse der Kamera), und kehrt zurück; beim Abbauen ohne Pause.
            const float e = sw ? std::sin(sq * PI) : 0.f;          // schnell hin, langsamer zurück
            f = 0.f; f1 = 0.f;
            ox = -0.10f * e; oy = -0.03f * e; oz = -0.10f * e;     // ab 1.53 nach links vorn
            aY = 0.f; aZ = 0.f; aX = 0.f;
            toolChop = -TOOL_CHOP * D * e;
            toolSide = TOOL_SIDE * D * e;  // ab 1.53: der Kopf schlägt zugleich nach links (Drehung in der Bildebene)
        }
        float T[16], R1[16], R2[16], R3[16], R4[16], RY[16], RZ[16], RX0[16], S[16], P[16], a[16], b[16], M[16];
        mTrans(T, pv[0] + ox, pv[1] + oy + bob, pv[2] + oz);
        mRot(R1, 1, (45.f - aY * f) * D);
        mRot(R2, 2, -aZ * f1 * D);
        mRot(R3, 0, -aX * f1 * D);
        mRot(R4, 1, -45.f * D);
        mRot(RX0, 0, pitch0);
        mRot(RY, 1, yaw);
        mRot(RZ, 2, tilt);
        mScale(S, size);
        mTrans(P, -piv[0], -piv[1], -piv[2]);
        float RC[16], RS[16], TS[16];
        mRot(RC, 0, toolChop);  // Werkzeug: Kippen nach vorn um die Querachse (am Griff)
        mRot(RS, 2, toolSide);  // ab 1.53: und zur Seite nach links
        mul(TS, T, RS);
        mul(b, TS, RC);
        mul(a, b, R1); mul(b, a, R2); mul(a, b, R3); mul(b, a, R4);
        mul(a, b, RX0); mul(b, a, RY); mul(a, b, RZ); mul(b, a, S);
        if (tool) {  // ab 1.53 gespiegelt an der Stielachse (Diagonale des Bildes): Klinge/Kopf zeigen nach links statt nach rechts
            float F[16];
            for (int i = 0; i < 16; ++i) F[i] = 0.f;
            F[1] = 1.f; F[4] = 1.f; F[10] = 1.f; F[15] = 1.f;  // (x, y, z) -> (y, x, z)
            mul(a, b, F); std::copy(a, a + 16, b);
        }
        mul(M, b, P);
        float proj[16], mvp[16];
        perspective(proj, 70.f * 3.14159265f / 180.f, float(W) / float(H), 0.05f, 10.f);
        mul(mvp, proj, M);
        glClear(GL_DEPTH_BUFFER_BIT);  // nie von der Welt verdeckt
        {   // ab 1.61: rechter Arm (schwarzer Mantelärmel mit Hand) nach dem Spielermodell; die Hand hält den Gegenstand
            const float halfH = std::tan(35.f * 3.14159265f / 180.f), halfW = halfH * float(W) / float(H);
            float hand[3];
            if (!has) { hand[0] = halfW * 0.52f + ox * 0.8f; hand[1] = -halfH * 0.45f + oy + bob; hand[2] = -0.9f + oz; }
            else if (tool) { hand[0] = pv[0] + ox - 0.09f; hand[1] = pv[1] + oy + bob + 0.15f; hand[2] = pv[2] + oz + 0.04f; }  // am Stiel
            else if (block) { hand[0] = pv[0] + ox + 0.06f; hand[1] = pv[1] + oy + bob - 0.14f; hand[2] = pv[2] + oz + 0.10f; }
            else { hand[0] = pv[0] + ox + 0.02f; hand[1] = pv[1] + oy + bob - 0.14f; hand[2] = pv[2] + oz + 0.06f; }
            const float shoulder[3] = {hand[0] + 0.22f, hand[1] - 0.48f, hand[2] + 0.72f};  // nach rechts unten hinten aus dem Bild
            float light, torchL, blueL;
            approxLight(pos.x, pos.y + 1.5f, pos.z, light, torchL, blueL);
            static std::vector<Vertex> A;
            A.clear();
            firstPersonArm(A, hand, shoulder, 0.12f, std::max(light, 0.25f));
            for (Vertex& v : A) v.torch = std::max(torchL, handLightKind() > 0.f ? 0.6f : 0.f);
            glEnable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glDisable(GL_BLEND);
            glUseProgram(progWorld);
            glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
            glUniform1f(uFade, 1.f);
            glUniformMatrix4fv(uMvp, 1, GL_FALSE, proj);
            glUniform3f(uPosOff, 0.f, 0.f, 0.f);
            glUniform3f(uCam, 0.f, 0.f, 0.f);
            glUniform3f(uTint, 1.f, 1.f, 1.f);
            glUniform4f(uHand, 0.f, 0.f, 0.f, 0.f);
            setGhostLights(false);
            glUniform1f(uAlpha, 1.f);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
            for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &A[0].sky);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)A.size());
        }
        if (V.empty()) return;
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glUseProgram(progWorld);
        glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
        glUniform1f(uFade, 1.f);
        glUniformMatrix4fv(uMvp, 1, GL_FALSE, mvp);
        glUniform3f(uPosOff, 0.f, 0.f, 0.f);
        glUniform3f(uCam, 0.5f, 0.5f, 0.f);                         // kein Nebel auf dem Gegenstand
        glUniform3f(uTint, 1.f, 1.f, 1.f);
        glUniform4f(uHand, 0.5f, 0.5f, 0.3f, handLightKind());  // Handfackel beleuchtet ihn mit
        setGhostLights(false);  // (Gegenstand in eigenen Koordinaten: kein Geisterlicht)
        glUniform1f(uAlpha, 1.f);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].x);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].u);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].shade);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].torch);
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &V[0].sky);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
    }

    // ----- (alt) Gegenstand in der Hand als flaches Bild; ersetzt durch draw3DHand -----
    float swingPh = 1.f;  // 0..1 = Schlag läuft, 1 = Ruhe
    void drawHeldItem() {
        const Stack& st = inv.slots[selected];
        if (st.empty()) return;
        const float k = std::sin(3.14159265f * std::min(1.f, swingPh));   // 0 -> 1 -> 0 während eines Schlags
        const float bob = std::sin(bobPhase) * bobAmp * H * 0.035f;
        const uint8_t t = st.type;
        ToolInfo ti; SwordInfo si;
        const bool tool = toolInfo(t, ti) || swordInfo(t, si) || isWand(t) || t == GLOWSTICK;
        const bool flat = isItem(t) || t == TORCH || t == PHANTOM_TORCH || isCrossPlant(t) || isLadder(t) || t == ANVIL || t == RESPAWN_CORE || isConnBlock(t);
        auto rot = [](float* px, float* py, float cx, float cy, float a) {  // Ecken um (cx, cy) drehen (Bildschirm: y nach unten)
            const float c = std::cos(a), s = std::sin(a);
            for (int i = 0; i < 4; ++i) {
                const float dx = px[i] - cx, dy = py[i] - cy;
                px[i] = cx + dx * c - dy * s;
                py[i] = cy + dx * s + dy * c;
            }
        };
        if (tool) {  // Werkzeug/Schwert: Griff unten rechts, Kopf nach links oben; Schlag = nach vorn unten kippen
            const float S = H * 0.46f;
            const float pxv = W - H * 0.30f - k * H * 0.10f, pyv = H - H * 0.04f - k * H * 0.06f + bob;  // Griff (Drehpunkt)
            const float x0 = pxv - S * 13.f / 16.f, y0 = pyv - S * 13.f / 16.f;
            float px[4] = {x0, x0 + S, x0, x0 + S}, py[4] = {y0, y0, y0 + S, y0 + S};
            rot(px, py, pxv, pyv, 0.25f - k * 0.75f);
            texQuad(px, py, iconTile(t), true, 1.f);
        } else if (flat) {  // andere Items: aufrecht, leicht geneigt, beim Setzen kurz nach unten
            const float S = H * 0.30f, cx = W - H * 0.45f - k * H * 0.04f, cy = H - H * 0.17f + k * H * 0.05f + bob;
            float px[4] = {cx - S / 2, cx + S / 2, cx - S / 2, cx + S / 2}, py[4] = {cy - S / 2, cy - S / 2, cy + S / 2, cy + S / 2};
            rot(px, py, cx, cy, 0.25f - k * 0.5f);
            texQuad(px, py, iconTile(t, st.dmg), false, 1.f);
        } else {  // Block: kleiner Würfel schräg von oben (oben hell, Seiten dunkler)
            const float r = H * 0.12f, cx = W - H * 0.45f - k * H * 0.05f, cy = H - H * 0.20f + k * H * 0.06f + bob;
            const float hx = r * 0.866f, hy = r * 0.5f;
            const float Tx = cx, Ty = cy - r, Rx = cx + hx, Ry = cy - hy, Cx = cx, Cy = cy, Lx = cx - hx, Ly = cy - hy;
            const int side = tileFor(isShapedItem(t) ? shapeMat(t) : t, 0), top = tileFor(isShapedItem(t) ? shapeMat(t) : t, 2);
            const int sideL = isOriented(t) ? tileFor(t, orientedFace(t, 0)) : side, sideR = isOriented(t) ? tileFor(t, orientedFace(t, 3)) : side;
            { float px[4] = {Lx, Cx, Lx, Cx}, py[4] = {Ly, Cy, Ly + r, Cy + r}; texQuad(px, py, sideL, false, 0.78f); }
            { float px[4] = {Cx, Rx, Cx, Rx}, py[4] = {Cy, Ry, Cy + r, Ry + r}; texQuad(px, py, sideR, false, 0.60f); }
            { float px[4] = {Lx, Tx, Cx, Rx}, py[4] = {Ly, Ty, Cy, Ry}; texQuad(px, py, top, false, 1.f); }
        }
    }

    // ----- Stil von Inventar und Hotbar: dunkler Schiefer mit Pixel-Rahmen, Felder mit Nieten -----
    float uiPx() const { return std::max(1.f, std::floor(H * 0.0035f)); }
    void panelBox(float x, float y, float w, float h, float al = 1.f) {  // al: Deckkraft (Hotbar halb durchsichtig)
        const float b = uiPx();
        rect(x - b, y - b, w + 2 * b, h + 2 * b, 0.05f, 0.05f, 0.07f, 0.98f * al);  // äußerer dunkler Rand
        rect(x, y, w, h, 0.17f, 0.17f, 0.21f, 0.98f * al);                           // Fläche
        rect(x, y, w, b * 2, 0.27f, 0.27f, 0.33f, 1.f * al);                         // Lichtkante oben
        rect(x, y, b * 2, h, 0.25f, 0.25f, 0.31f, 1.f * al);                         // links
        rect(x, y + h - b * 2, w, b * 2, 0.10f, 0.10f, 0.13f, 1.f * al);             // Schatten unten
        rect(x + w - b * 2, y, b * 2, h, 0.11f, 0.11f, 0.14f, 1.f * al);             // rechts
        const float cs = b * 5;                                                 // Eckbeschläge
        const float cxs[2] = {x, x + w - cs}, cys[2] = {y, y + h - cs};
        for (float cx : cxs) for (float cy : cys) {
            rect(cx, cy, cs, cs, 0.30f, 0.29f, 0.40f, 1.f * al);
            rect(cx + b, cy + b, cs - 2 * b, cs - 2 * b, 0.22f, 0.21f, 0.30f, 1.f * al);
        }
    }
    void slotBox(float x, float y, float s, bool hl = false, bool warm = false, float al = 1.f) {
        const float b = uiPx();
        if (hl) rect(x - 3 * b, y - 3 * b, s + 6 * b, s + 6 * b, 0.74f, 0.79f, 0.93f, 1.f * al);       // gewählt: heller Rahmen
        else if (warm) rect(x - 3 * b, y - 3 * b, s + 6 * b, s + 6 * b, 1.f, 0.72f, 0.25f, 0.9f * al);
        rect(x - b, y - b, s + 2 * b, s + 2 * b, 0.06f, 0.06f, 0.08f, 1.f * al);                       // dunkle Kante
        rect(x, y, s, s, 0.11f, 0.11f, 0.14f, 0.97f * al);                                               // Feld
        rect(x, y, s, b, 0.24f, 0.24f, 0.29f, 1.f * al);                                                 // innen oben hell
        rect(x, y, b, s, 0.22f, 0.22f, 0.27f, 1.f * al);
        rect(x, y + s - b, s, b, 0.08f, 0.08f, 0.10f, 1.f * al);
        rect(x + s - b, y, b, s, 0.08f, 0.08f, 0.10f, 1.f * al);
        const float d = std::max(1.f, b), o = s * 0.08f;                                            // Nieten in den Ecken
        rect(x + o, y + o, d, d, 0.38f, 0.38f, 0.45f, 1.f * al);
        rect(x + s - o - d, y + o, d, d, 0.38f, 0.38f, 0.45f, 1.f * al);
        rect(x + o, y + s - o - d, d, d, 0.38f, 0.38f, 0.45f, 1.f * al);
        rect(x + s - o - d, y + s - o - d, d, d, 0.38f, 0.38f, 0.45f, 1.f * al);
    }

    void texRect(float x, float y, float w, float h, int tile, float alpha = 1.f) { texRectSub(x, y, w, h, tile, 0.f, 0.f, 1.f, 1.f, alpha); }
    // Ausschnitt (su0..su1, sv0..sv1 innerhalb der Kachel, 0..1) einer Atlas-Kachel zeichnen
    void texRectSub(float x, float y, float w, float h, int tile, float su0, float sv0, float su1, float sv1, float alpha = 1.f) {
        float v[8] = {x, y, x + w, y, x, y + h, x + w, y + h};
        const float inv = 1.f / ATLAS_N, e = 0.02f, span = 1.f - 2.f * e;
        float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
        float u0 = (tx + e + su0 * span) * inv, u1 = (tx + e + su1 * span) * inv;
        float t0 = (ty + e + sv0 * span) * inv, t1 = (ty + e + sv1 * span) * inv;
        float uv[8] = {u0, t0, u1, t0, u0, t1, u1, t1};
        uiQuad(v, uv, 1.f, 1.f, 1.f, alpha);
    }

    void line(float x0, float y0, float x1, float y1, float th, float r, float g, float b, float a) {
        float dx = x1 - x0, dy = y1 - y0, len = std::sqrt(dx * dx + dy * dy);
        if (len <= 0) return;
        float nx = -dy / len * th * 0.5f, ny = dx / len * th * 0.5f;
        float v[8] = {x0 + nx, y0 + ny, x0 - nx, y0 - ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny};
        uiQuad(v, nullptr, r, g, b, a);
    }

    bool heldRole(Touch::Role role) const {
        for (auto& t : touches)
            if (t.active && t.role == role) return true;
        return false;
    }

    void circle(float cx, float cy, float rad, float r, float g, float b, float a) {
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

    // Rechts gibt es nur noch den Sprung-Knopf, tief in der Daumenecke. Der linke Rand bleibt für den Joystick frei.
    // ab 1.91 alle Maße der Spielanzeige mit hudK() (Regler GRÖSSE DER ANZEIGE)
    float jumpR() const { return H * 0.100f * hudK(); }
    float jumpX() const { return std::max(W - H * 0.18f * hudK(), W * 0.40f + H * 0.33f * hudK()); }
    float jumpY() const {  // tief in der Ecke; der Knopf darf aber nie in die Hotbar ragen (nur bei schmalen Bildschirmen)
        float y = H - H * 0.26f * hudK();
        const float hotbarTop = barY0() - slotGap();
        const float hotbarRight = barX0() + SLOTS * slotS() + (SLOTS - 1) * slotGap();
        if (jumpX() - jumpR() * 1.3f < hotbarRight + H * 0.01f) y = std::min(y, hotbarTop - jumpR() * 1.3f - H * 0.01f);
        return y;
    }
    // Hotbar: unten mittig
    float slotS() const { return std::min(H * 0.082f * hudK(), W * 0.84f / (SLOTS + 2.6f)); }  // ab 1.91 skaliert, passt aber immer auf den Bildschirm
    float slotGap() const { return slotS() * (0.010f / 0.082f); }
    float barX0() const { return W * 0.5f - (SLOTS * slotS() + (SLOTS - 1) * slotGap()) * 0.5f; }
    float barY0() const { return H - slotS() - H * 0.035f * std::min(1.f, hudK()); }
    int slotAt(float x, float y) const {
        float s = slotS(), g = slotGap();
        if (y < barY0() - g || y > barY0() + s + g) return -1;
        for (int i = 0; i < SLOTS; ++i) {
            float x0 = barX0() + i * (s + g);
            if (x >= x0 - g * 0.5f && x <= x0 + s + g * 0.5f) return i;
        }
        return -1;
    }

    // Rucksack-Button oben rechts
    float bagX() const { return W - H * 0.075f * hudK(); }
    float bagY() const { return H * 0.085f * hudK(); }
    float bagR() const { return H * 0.055f * hudK(); }
    float camBtnX() const { return bagX() - bagR() * 2.5f; }
    float hbBtnX() const { return camBtnX() - bagR() * 2.5f; }  // ab 1.72 Handbuch-Knopf links neben dem Perspektive-Knopf
    float optBtnX() const { return hbBtnX() - bagR() * 2.5f; }  // ab 1.73 Zahnrad (Einstellungen) links neben dem Handbuch-Knopf
    // ab 1.61: Aussteigen-Knopf über der Höhensteuerung (nur im Ballon)
    float exitBtnX() const { return jumpX(); }
    float altPx() const { return std::max(1.f, std::floor(jumpR() * 2.6f / 23.f)); }  // Pixelgröße der Höhensteuerung
    float exitBtnY() const { return jumpY() - altPx() * 11.5f - altPx() * 2.f - altPx() * 8.f; }  // ab 1.61: Perspektive-Knopf links neben dem Inventar-Knopf

    // Bildschirme (Inventar / Werkbank / Ofen): alle Plätze in einer Liste, genutzt zum Zeichnen und Antippen.
    // Links das Inventar (4 Reihen Rucksack, darunter die Hotbar), rechts Crafting-Gitter + Ergebnis oder Ofen.
    // Truhen-Bildschirm: oben die Truhe (3 Reihen), darunter Rucksack und Hotbar
    void layoutChest(std::vector<UiSlot>& L, float* panel) {
        const bool grave = screenMode == 6;  // Grabstein: 6 Reihen statt 3, Felder etwas kleiner
        const bool bagScr = screenMode == 7;  // Rucksack: 4 Reihen
        const bool recScr = screenMode == 8;  // Recycler: oben 8 Eingänge, darunter (nach einer Lücke mit Fortschritt) 16 Ausgänge
        const int rows = grave ? GRAVE_SLOTS / 8 : (bagScr ? Inventory::BAG_SLOTS / 8 : CHEST_SLOTS / 8);
        const float s = grave ? H * 0.056f : H * 0.066f, g = grave ? H * 0.006f : H * 0.008f, step = s + g, rowGap = H * 0.02f;
        const float invW = HOTBAR_N * s + (HOTBAR_N - 1) * g;
        const float totalW = invW + s + 3 * g;
        const float x0 = W * 0.5f - totalW * 0.5f + (step + g * 2.f) * 0.5f;  // links daneben die Zweithand
        const float recGap = recScr ? s * 0.55f : 0.f;                         // Platz für den Fortschrittsbalken
        const float blockH = rows * s + (rows - 1) * g + recGap;                // Truhe: 3 Reihen, Grabstein: 6
        const float backH = (INV_ROWS - 1) * s + (INV_ROWS - 2) * g;             // Rucksack: 4 Reihen
        const float panelH = blockH + rowGap + backH + rowGap + s;
        const float top = H * 0.5f - panelH * 0.5f - H * 0.035f;
        if (recScr) {
            Recycler& r = recyclers[recyclerKey];
            for (int i = 0; i < Recycler::IN; ++i) L.push_back({x0 + i * step, top, s, &r.in[i], 0});
            for (int i = 0; i < Recycler::OUT; ++i) L.push_back({x0 + (i % 8) * step, top + step + recGap + (i / 8) * step, s, &r.out[i], 3});
            L.push_back({x0 + invW + 3 * g, top, s, &r.fuel, 0});  // Kohle
            recBarX = x0; recBarY = top + s + g + (recGap - g) * 0.3f; recBarW = invW; recBarH = (recGap - g) * 0.4f;
        } else {
            Stack* cs = grave ? graves[graveKey].slots : (bagScr ? inv.bag : openChest().slots);
            for (int i = 0; i < rows * 8; ++i) L.push_back({x0 + (i % 8) * step, top + (i / 8) * step, s, &cs[i], 0});
        }
        if (grave) L.push_back({x0 + invW + 3 * g, top, s, nullptr, 8});  // "Alles nehmen"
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
        }
    }

    void layoutScreen(std::vector<UiSlot>& L, float* panel) {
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
    void digit(float x, float y, float h, int d, float a) {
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
    void digitWhite(float x, float y, float h, int d) {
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
    void number(float xRight, float y, float h, int n) {
        char buf[8];
        int len = std::snprintf(buf, sizeof buf, "%d", n);
        float w = h * 0.55f, gap = h * 0.22f, total = len * w + (len - 1) * gap, x = xRight - total, sh = h * 0.10f;
        for (int i = 0; i < len; ++i) digit(x + i * (w + gap) + sh, y + sh, h, buf[i] - '0', 0.75f);  // Schatten
        for (int i = 0; i < len; ++i) digitWhite(x + i * (w + gap), y, h, buf[i] - '0');
    }

    // ab 1.85: Schimmer über einem Bild (nur auf seinen sichtbaren Pixeln): violetter Glanz, über den ein heller Streifen wandert
    void drawEnchantShimmer(float ix, float iy, float is, int tile) {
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
    void drawStack(const Stack& st, float x, float y, float s) {
        if (st.empty()) return;
        const float ix = x + s * 0.08f, iy = y + s * 0.08f, is = s * 0.84f;
        if (st.type == PLASTIC && plasticForm(st.dmg) == PF_STAIRS) {  // ab 1.73 Kunststofftreppe und -stufe in ihrer Farbe
            const int t = TILE_PLASTIC0 + plasticColor(st.dmg);
            texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, t, 0.f, 0.5f, 1.f, 1.f);
            texRectSub(ix, iy, is * 0.5f, is * 0.5f, t, 0.f, 0.f, 0.5f, 0.5f);
        } else if (st.type == PLASTIC && plasticForm(st.dmg) == PF_SLAB) {
            texRectSub(ix, iy + is * 0.5f, is, is * 0.5f, TILE_PLASTIC0 + plasticColor(st.dmg), 0.f, 0.5f, 1.f, 1.f);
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
    void pixelIcon(const char* const* rows, int nr, float x, float y, float px, float cut, float r, float g, float b, float er, float eg, float eb) {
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
    void drawAltitudeControl() {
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
                if (c == 'B') { r = 0.23f; g = 0.24f; b = 0.27f; }
                else if (c == 'L') { r = 0.66f; g = 0.68f; b = 0.71f; }
                else if (c == 'D') { r = 0.18f; g = 0.20f; b = 0.23f; if (lit) { r += 0.10f; g += 0.10f; b += 0.12f; } }
                else { const float k = x >= 8 ? 0.80f : 0.92f; r = g = b = k; b += 0.02f; if (lit) { r = 1.f; g = 0.93f; b = 0.55f; } }
                rect(x0 + x * px, y0 + y * px, px, px, r, g, b, a);
            }
    }
    // ab 1.88: die Leiste des Basaltkönigs nur in seiner Halle; ab 1.94 wieder im Umkreis, aber nur 20 Blöcke (vorher verschwand
    // sie schon, sobald man ein Stück aus der Halle zurückwich)
    static constexpr float WARDEN_BAR_R = 20.f;
    bool wardenBarFor(const Mob& m) const {
        return std::hypot(m.x - pos.x, m.z - pos.z) < WARDEN_BAR_R && std::fabs(m.y - pos.y) < 14.f;
    }
    // ab 1.75: Lebensleiste der Spinnenkönigin oben in der Mitte, solange sie in der Nähe ist und kämpft (oder verletzt ist)
    const Mob* bossNear() const {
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
    // ab 1.82: Hinweis am Schwefelloch, wenn die Schattenrüstung fehlt
    float portalMsgT = 0.f;
    void drawPortalMsg() {
        if (portalMsgT <= 0.f) return;
        const float a = std::min(1.f, portalMsgT);
        const char* msg = "EINTRITT NUR MIT VOLLSTAENDIGER SCHATTENRUESTUNG";  // ab 1.85 vollständiger Satz
        float tp = std::max(2.f, std::floor(H * 0.0042f));
        while (tp > 1.f && textW(msg, tp) > W * 0.92f) tp -= 1.f;  // passt immer ganz auf den Bildschirm
        drawTextShadowC(msg, W * 0.5f, H * 0.30f, tp, 0.75f * a + 0.25f, 1.f * a, 0.45f * a);
    }
    bool fullShadowArmor() const {
        for (int i = 0; i < 4; ++i) if (inv.armor[i].empty() || inv.armor[i].type != uint8_t(SHADOW_HELMET + i)) return false;
        return true;
    }
    void drawBossBar() {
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
    void drawHearts(bool manaOnly = false) {  // ab 1.67 manaOnly: unsterblich (nur der Manabalken)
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
    void drawAirBar() {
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

    // Todesbildschirm mit Knopf zum Wiederbeleben
    void deathBtnRect(float& x, float& y, float& w, float& h) const {
        w = H * 0.62f; h = H * 0.12f; x = (W - w) * 0.5f; y = H * 0.58f;
    }
    void drawDeathScreen() {
        rect(0, 0, (float)W, (float)H, 0.45f, 0.f, 0.f, 0.55f);
        const char* t = "DU BIST GESTORBEN";
        drawTextShadowC(t, W * 0.5f, H * 0.30f, fitPx(t, W * 0.85f, std::floor(H * 0.016f)), 1.f, 1.f, 1.f);
        if (const char* c = deathCauseText(deathCause))  // ab 1.94 woran man gestorben ist
            drawTextShadowC(c, W * 0.5f, H * 0.425f, fitPx(c, W * 0.85f, std::floor(H * 0.0085f)), 1.f, 0.82f, 0.45f);
        const char* t2 = keepInv ? "DEINE SACHEN SIND NOCH IM INVENTAR" : "DEINE SACHEN LIEGEN IM GRABSTEIN";
        drawTextShadowC(t2, W * 0.5f, H * 0.50f, fitPx(t2, W * 0.85f, std::floor(H * 0.0065f)), 0.95f, 0.85f, 0.85f);
        float x, y, w, h;
        deathBtnRect(x, y, w, h);
        bevel(x, y, w, h, 0.42f, 0.42f, 0.45f, 1.f);
        const char* b = "WIEDERBELEBEN";
        const float bp = fitPx(b, w * 0.85f, std::floor(H * 0.010f));
        drawTextShadowC(b, W * 0.5f, y + (h - 7.f * bp) * 0.5f, bp, 1.f, 1.f, 1.f);
    }

    // Zweithand im Spiel: links neben der Hotbar (mit etwas Abstand)
    float offX() const { return barX0() - slotS() - slotGap() * 4.f; }
    bool offhandAt(float x, float y) const {
        const float g = slotGap();
        return x >= offX() - g && x <= offX() + slotS() + g && y >= barY0() - g && y <= barY0() + slotS() + g;
    }
    void drawHotbar() {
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

    void drawInventory() {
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
                    drawTextC(nb, bx2, by2 - 3.5f * tpx, tpx, 1.f, 1.f, 1.f, 1.f);
                }
                continue;
            }
            if (u.kind == 9 || u.kind == 12) {  // Rucksack öffnen (Pfeil nach rechts) / zurück zum Inventar (derselbe Pfeil gespiegelt)
                slotBox(u.x, u.y, u.s, false, true);
                const float th = u.s * 0.10f, cy = u.y + u.s * 0.5f;
                const float sg = u.kind == 9 ? -1.f : 1.f;           // Spiegelung um die Knopfmitte
                auto X = [&](float f) { return u.x + u.s * (0.5f + sg * (f - 0.5f)); };
                const float s0 = std::min(X(0.25f), X(0.77f));
                rect(s0, cy - th * 0.5f, u.s * 0.52f, th, 0.95f, 0.95f, 0.97f, 1.f);
                line(X(0.25f), cy, X(0.46f), cy - u.s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
                line(X(0.25f), cy, X(0.46f), cy + u.s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
                continue;
            }
            if (u.kind == 10 || u.kind == 11) {  // Rucksack: Pfeil hinauf (alles hinein) bzw. hinunter (alles heraus)
                slotBox(u.x, u.y, u.s, false, true);
                const float c = u.s * 0.5f, a = u.s * 0.22f, th = u.s * 0.09f;
                const bool up = u.kind == 10;
                rect(u.x + c - th * 0.5f, u.y + u.s * (up ? 0.35f : 0.2f), th, u.s * 0.45f, 0.95f, 0.95f, 0.97f, 1.f);
                const float tipY = up ? u.y + u.s * 0.26f : u.y + u.s * 0.74f, baseY = up ? u.y + u.s * 0.50f : u.y + u.s * 0.50f;
                line(u.x + c - a, baseY, u.x + c, tipY, th, 0.95f, 0.95f, 0.97f, 1.f);
                line(u.x + c + a, baseY, u.x + c, tipY, th, 0.95f, 0.95f, 0.97f, 1.f);
                continue;
            }
            if (u.kind == 13 || u.kind == 14 || u.kind == 15) {  // ab 1.58 Truhe sortieren (ab 1.67 auch Rucksack und Inventar): drei Balken, von lang nach kurz
                slotBox(u.x, u.y, u.s, false, true);
                const float th = u.s * 0.09f;
                for (int k = 0; k < 3; ++k)
                    rect(u.x + u.s * 0.22f, u.y + u.s * (0.28f + 0.20f * k), u.s * (0.56f - 0.15f * k), th, 0.95f, 0.95f, 0.97f, 1.f);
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
                rect(ax - th * 0.5f, u.y + u.s * 0.34f, th, u.s * 0.42f, 0.95f, 0.95f, 0.97f, 1.f);
                line(ax - a, u.y + u.s * 0.42f, ax, u.y + u.s * 0.24f, th, 0.95f, 0.95f, 0.97f, 1.f);
                line(ax + a, u.y + u.s * 0.42f, ax, u.y + u.s * 0.24f, th, 0.95f, 0.95f, 0.97f, 1.f);
                const float bx = u.x + u.s * 0.55f, bw = u.s * 0.22f;
                for (int k = 0; k < 2; ++k) {
                    const float by = u.y + u.s * (0.26f + 0.26f * k);
                    rect(bx, by, bw, bw, 0.95f, 0.95f, 0.97f, 1.f);
                    rect(bx + th, by + th, bw - 2 * th, bw - 2 * th, 0.45f, 0.62f, 0.85f, 1.f);
                }
                continue;
            }
            if (u.kind == 8) {  // Grabstein: alles nehmen (Pfeil nach unten ins Inventar)
                slotBox(u.x, u.y, u.s, false, true);
                const float c = u.s * 0.5f, a = u.s * 0.22f, th = u.s * 0.09f;
                rect(u.x + c - th * 0.5f, u.y + u.s * 0.2f, th, u.s * 0.45f, 0.95f, 0.95f, 0.97f, 1.f);
                line(u.x + c - a, u.y + u.s * 0.48f, u.x + c, u.y + u.s * 0.72f, th, 0.95f, 0.95f, 0.97f, 1.f);
                line(u.x + c + a, u.y + u.s * 0.48f, u.x + c, u.y + u.s * 0.72f, th, 0.95f, 0.95f, 0.97f, 1.f);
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
            if (u.kind == 2 || u.kind == 3) rect(u.x - 4 * uiPx(), u.y - 4 * uiPx(), u.s + 8 * uiPx(), u.s + 8 * uiPx(), 0.40f, 0.38f, 0.55f, 1.f);  // Ausgabeplatz
            slotBox(u.x, u.y, u.s, hot && int(u.st - &inv.slots[0]) == selected);
            if (u.kind == 7 && u.st->empty() && !isAccSlot(u.st)) {  // leerer Rüstungs-/Zweithandplatz: blasses Symbol zeigt, was hineingehört (ab 1.96 Accessoire-Plätze bleiben leer)
                texRect(u.x + u.s * 0.14f, u.y + u.s * 0.14f, u.s * 0.72f, u.s * 0.72f,
                        u.st == &inv.offhand ? int(TILE_TORCH) : (u.st == &inv.backpack ? itemTile(BACKPACK) : itemTile(uint8_t(IRON_HELMET + int(u.st - inv.armor)))));
                rect(u.x, u.y, u.s, u.s, 0.11f, 0.11f, 0.14f, 0.55f);  // blass, wie in der Vorlage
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
        rect(arrowX, ay, shaft, th, 0.60f, 0.59f, 0.70f, 1.f);
        if (prog > 0.f) rect(arrowX, ay, shaft * prog, th, 1.f, 0.85f, 0.3f, 1.f);
        for (int i = 0; i < 4; ++i)  // Pfeilspitze
            rect(arrowX + shaft + i * arrowW * 0.075f, ay + th * 0.5f - (th * (2.2f - i * 0.5f)) * 0.5f, arrowW * 0.075f, th * (2.2f - i * 0.5f), 0.60f, 0.59f, 0.70f, 1.f);
        }
        if (screenMode == 2 && (polyOpen || crushOpen)) {  // ab 1.73 Polymerisator (ab 1.76 auch Zerkleinerer): Name und was er macht, über dem Eingang
            float ax = 0, ay = 0, s = H * 0.088f;
            for (auto& u : uiSlots) if (u.st == &curFurnace().in) { ax = u.x; ay = u.y; s = u.s; }
            const char* h1 = crushOpen ? "ZERKLEINERER" : "POLYMERISATOR";
            const char* h2 = crushOpen ? "STEIN ZU KIES, KIES ZU SAND" : "ERDOEL UND KOHLE ODER WALFETT: 16 GRANULAT";
            const float wdt = s * 4.2f, cx = ax + s * 0.5f;
            const float p1 = fitPx(h1, wdt, std::floor(H * 0.0058f)), p2 = fitPx(h2, wdt, std::floor(H * 0.0042f));
            drawTextShadowC(h1, cx, ay - s * 0.95f, p1, 0.90f, 0.90f, 0.92f);
            drawTextShadowC(h2, cx, ay - s * 0.95f + 7 * p1 + p1 * 3, p2, 0.75f, 0.75f, 0.78f);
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
                    rect(u.x, u.y, u.s, u.s, 0.11f, 0.11f, 0.14f, 0.55f);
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
            drawTextShadowC(h, ax + (uiSlots.empty() ? 0.f : uiSlots[0].s * 4.f), ay - hp2 * 10.f, hp2, 0.92f, 0.92f, 0.95f);
        }
        if (screenMode == 7) {  // Überschrift des Rucksacks
            const char* h = "RUCKSACK";
            float ax = 0, ay = 0;
            for (auto& u : uiSlots) if (u.st == &inv.bag[0]) { ax = u.x; ay = u.y; }
            const float hp2 = std::floor(H * 0.006f);
            drawTextShadowC(h, ax + (uiSlots.empty() ? 0.f : uiSlots[0].s * 4.f), ay - hp2 * 10.f, hp2, 0.92f, 0.92f, 0.95f);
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
    void drawStar(float cx, float cy, float r, float cr, float cg, float cb) {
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
    static const char* effectText(const Stack& s) {
        if (const AccDef* a = accDef(s)) return lang::current() == lang::EN ? a->en : a->de;
        return armorEffectText(s.type);
    }
    // ab 1.56: Sonderwirkung einer Rüstung aus Edelstein (Zeile unter dem Namen)
    static const char* armorEffectText(uint8_t t) {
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
    void drawItemLabel(const char* nm, float panelTop, const char* sub = nullptr) {
        const float np = fitPx(nm, W * 0.8f, std::max(2.f, std::floor(H * 0.0072f)));
        float tw = textW(nm, np), th = 7.f * np;
        const float pad = np * 3.f;
        const char* st = sub ? lang::tr(sub) : nullptr;  // ab 1.56 zweite, kleinere Zeile (Sonderwirkung)
        const float sp = st ? fitPx(st, W * 0.8f, std::max(2.f, std::floor(H * 0.0045f))) : 0.f;
        if (st) { tw = std::max(tw, textW(st, sp)); th += 7.f * sp + pad; }
        const float ny = std::max(H * 0.01f, panelTop - th - pad * 2.f - H * 0.012f);
        rect(W * 0.5f - tw * 0.5f - pad, ny - pad, tw + 2.f * pad, th + 2.f * pad, 0.f, 0.f, 0.f, 0.72f);
        drawTextShadowC(nm, W * 0.5f, ny, np, 1.f, 1.f, 1.f);
        if (st) drawTextShadowC(st, W * 0.5f, ny + 7.f * np + pad, sp, 0.65f, 0.95f, 1.f);
    }

    // Lautsprecher-Knopf oben links: durchgestrichen = Ton aus
    float sndX() const { return H * 0.075f; }
    float sndY() const { return H * 0.085f; }
    void drawSoundButton() {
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

    // Koordinatenanzeige oben links, rechts neben dem Ton-Knopf
    // ab 1.64: Bilder pro Sekunde oben rechts (gemittelt über eine halbe Sekunde)
    double fpsT0 = 0.0; int fpsFrames = 0; float fpsShown = 0.f;
    void drawFps() {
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
    static long readRssMb() {
        long pages = 0, rss = 0;
        if (FILE* f = std::fopen("/proc/self/statm", "r")) { if (std::fscanf(f, "%ld %ld", &pages, &rss) != 2) rss = 0; std::fclose(f); }
        return rss * long(sysconf(_SC_PAGESIZE)) / (1024L * 1024L);
    }
    void perfAdd(double frameDt, double upd, double str, double ren) {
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
    // Für alle verständlich (ab 1.96 überarbeitet): eine kleine Zeile oben links mit drei Ampelwerten, Bilder pro Sekunde,
    // Handy-Auslastung und Arbeitsspeicher. Antippen klappt sie mit Erklärung und Tipp auf. Steht unter den Koordinaten,
    // wenn diese an sind. Die Handy-Auslastung ist der Anteil der Zeit je Bild, den das Spiel braucht (Hauptfaden); schafft das
    // Handy die Ziel-Bildrate nicht, zählt die tatsächliche Bildzeit (dann auch die Grafik). 100 % = am Limit.
    bool perfOpen = false;
    float perfBox[4] = {0, 0, 0, 0};  // zuletzt gezeichneter Bereich (zum Antippen)
    static long memTotalMb() {
        static long mb = -1;
        if (mb >= 0) return mb;
        mb = 0;
        if (FILE* f = std::fopen("/proc/meminfo", "r")) {
            char line[128];
            while (std::fgets(line, sizeof line, f)) { long kb = 0; if (std::sscanf(line, "MemTotal: %ld kB", &kb) == 1) { mb = kb / 1024; break; } }
            std::fclose(f);
        }
        return mb;
    }
    // Wärme (Android 11+): 0 normal, 1 leicht, 2 mittel, 3 stark gedrosselt ... ; -1 unbekannt. Über dlsym, damit ältere Geräte starten.
    static int thermalStatus() {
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
    float targetFps() const { return fpsLimit < FPS_MAX ? float(fpsLimit) : 60.f; }
    int perfLoadPct() const {
        const float budget = 1000.f / targetFps();
        float l = (perf.updMs + perf.strMs + perf.renMs) / budget;
        if (perf.fps > 0.f && perf.fps < targetFps() * 0.9f) l = std::max(l, perf.avgMs / budget);
        return int(std::lround(std::min(1.f, std::max(0.f, l)) * 100.f));
    }
    int perfRamPct() const { const long t = memTotalMb(); return t > 0 ? int(std::lround(100.0 * double(perf.rssMb) / double(t))) : 0; }
    // Ampel: 0 grün, 1 gelb, 2 rot
    int fpsLevel() const { const float f = perf.fps; return f >= std::min(45.f, targetFps() * 0.9f) ? 0 : (f >= 25.f ? 1 : 2); }
    static int pctLevel(int p, int y, int r) { return p >= r ? 2 : (p >= y ? 1 : 0); }
    float perfTop() const {  // unter den Koordinaten, wenn sie angezeigt werden
        const float cpx = std::max(1.f, std::floor(H * 0.0060f));
        const float cy = bagY() - 3.5f * cpx;
        return showCoords ? cy + 11.f * cpx + std::max(2.f, std::floor(H * 0.008f)) : cy;
    }
    void drawPerf() {
        static const float AMP[3][3] = {{0.45f, 0.86f, 0.35f}, {1.f, 0.76f, 0.20f}, {1.f, 0.36f, 0.30f}};
        const bool en = lang::current() == lang::EN;
        const float px = std::max(1.f, std::floor(H * 0.0050f));
        const float x = H * 0.03f, y = perfTop(), pad = 2.f * px;
        const int load = perfLoadPct(), ram = perfRamPct(), lf = fpsLevel(), ll = pctLevel(load, 70, 90), lr = pctLevel(ram, 25, 40);
        auto dot = [&](float dx, float dy, int lv) { rect(dx, dy + px, 5.f * px, 5.f * px, AMP[lv][0], AMP[lv][1], AMP[lv][2], 1.f); };
        if (!perfOpen) {  // eine Zeile: Punkt + Wert, dreimal
            char a[24], b[32], c[24];
            std::snprintf(a, sizeof a, "%d FPS", int(perf.fps + 0.5f));
            std::snprintf(b, sizeof b, en ? "PHONE %d %%" : "HANDY %d %%", load);
            std::snprintf(c, sizeof c, "RAM %d %%", ram);
            const char* T[3] = {a, b, c}; const int L[3] = {lf, ll, lr};
            float w = 0.f; for (const char* t : T) w += 7.f * px + textW(t, px); w += 2.f * 9.f * px;
            perfBox[0] = x - pad; perfBox[1] = y - pad; perfBox[2] = w + 2.f * pad; perfBox[3] = 7.f * px + 2.f * pad;
            rect(perfBox[0], perfBox[1], perfBox[2], perfBox[3], 0, 0, 0, 0.35f);
            float cx = x;
            for (int i = 0; i < 3; ++i) {
                dot(cx, y, L[i]); cx += 7.f * px;
                drawText(T[i], cx, y, px, 1.f, 1.f, 1.f, 1.f); cx += textW(T[i], px) + 9.f * px;
            }
            return;
        }
        // aufgeklappt: drei Zeilen mit Erklärung, darunter ein Tipp (gelb), wenn es eng wird
        char l0[48], l1[48], l2[64], l3[48] = "";
        std::snprintf(l0, sizeof l0, en ? "FRAMES PER SECOND: %d" : "BILDER PRO SEKUNDE: %d", int(perf.fps + 0.5f));
        std::snprintf(l1, sizeof l1, en ? "PHONE LOAD: %d %%" : "HANDY-AUSLASTUNG: %d %%", load);
        const long tot = memTotalMb();
        const int gb10 = int(std::lround(double(tot) / 102.4));
        if (tot > 0) std::snprintf(l2, sizeof l2, en ? "MEMORY: %ld MB OF %d.%d GB" : "SPEICHER: %ld MB VON %d,%d GB", perf.rssMb, gb10 / 10, gb10 % 10);
        else std::snprintf(l2, sizeof l2, en ? "MEMORY: %ld MB" : "SPEICHER: %ld MB", perf.rssMb);
        const int th = thermalStatus();
        if (th >= 2) std::snprintf(l3, sizeof l3, "%s", en ? "PHONE IS GETTING WARM" : "HANDY WIRD WARM");
        else if ((ll == 2 || lf == 2) && viewR > VIEW_MIN) std::snprintf(l3, sizeof l3, "%s", en ? "TIP: LOWER THE VIEW DISTANCE" : "TIPP: SICHTWEITE SENKEN");
        else if (lr == 2) std::snprintf(l3, sizeof l3, "%s", en ? "TIP: LOWER THE VIEW DISTANCE" : "TIPP: SICHTWEITE SENKEN");
        // ab 2.00 Aufteilung der Rechenzeit je Bild (Mittel) und das längste Bild: zeigt, woher eine Spitze kommt
        char l4[96];
        auto ms = [&](float v) { char b[16]; std::snprintf(b, sizeof b, "%.1f", double(v)); if (!en) for (char* c = b; *c; ++c) if (*c == '.') *c = ','; return std::string(b); };
        const float loadMs = std::max(0.f, perf.strMs - perf.lodMs);
        std::snprintf(l4, sizeof l4, en ? "MS: GAME %s  LOADING %s  LOD %s  DRAWING %s  PEAK %d" : "MS: SPIEL %s  LADEN %s  LOD %s  ZEICHNEN %s  SPITZE %d",
                      ms(perf.updMs).c_str(), ms(loadMs).c_str(), ms(perf.lodMs).c_str(), ms(perf.renMs).c_str(), int(perf.maxMs + 0.5f));
        const int L[3] = {lf, ll, lr};
        std::vector<const char*> lines = {l0, l1, l2};
        if (l3[0]) lines.push_back(l3);
        lines.push_back(l4);

        const int n = int(lines.size());
        const float lh = 10.f * px;
        float w = 0.f; for (const char* t : lines) w = std::max(w, 7.f * px + textW(t, px));
        perfBox[0] = x - pad; perfBox[1] = y - pad; perfBox[2] = w + 2.f * pad; perfBox[3] = lh * float(n) - 3.f * px + 2.f * pad;
        rect(perfBox[0], perfBox[1], perfBox[2], perfBox[3], 0, 0, 0, 0.45f);
        for (int i = 0; i < n; ++i) {
            const float yy = y + float(i) * lh;
            if (i < 3) { dot(x, yy, L[i]); drawText(lines[size_t(i)], x + 7.f * px, yy, px, 1.f, 1.f, 1.f, 1.f); }
            else if (lines[size_t(i)] == l3) drawText(l3, x + 7.f * px, yy, px, AMP[1][0], AMP[1][1], AMP[1][2], 1.f);
            else drawText(lines[size_t(i)], x + 7.f * px, yy, px, 0.72f, 0.74f, 0.78f, 1.f);
        }
    }
    bool perfHit(float tx, float ty) const { return tx >= perfBox[0] && tx <= perfBox[0] + perfBox[2] && ty >= perfBox[1] - H * 0.01f && ty <= perfBox[1] + perfBox[3] + H * 0.01f; }
    // ab 1.67: Weltpunkt -> Bildschirm (false = hinter der Kamera)
    bool worldToScreen(float x, float y, float z, float& sx, float& sy) const {
        const float* m = frameMvp;
        const float cx = m[0] * x + m[4] * y + m[8] * z + m[12], cy = m[1] * x + m[5] * y + m[9] * z + m[13];
        const float cw = m[3] * x + m[7] * y + m[11] * z + m[15];
        if (cw <= 0.05f) return false;
        sx = (cx / cw * 0.5f + 0.5f) * W;
        sy = (1.f - (cy / cw * 0.5f + 0.5f)) * H;
        return true;
    }
    // ab 1.67: Schadenszahlen steigen über dem getroffenen Tier auf und verblassen in einer Sekunde
    void drawDmgNums() {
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
    void drawClock() {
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
    // ab 1.87: In der Schwefeltiefe zählen die angezeigten Koordinaten vom Schwefelloch aus: sein mittlerer Block liegt bei 0, 0.
    // (Intern liegt die Schwefeltiefe weiter bei x 36864 bis 65536, damit sich ihre Koordinaten nie mit der Oberwelt überschneiden.)
    static int shownX(int x) { return sulfur::inZoneX(x) ? x - sulfur::SD_PORTAL_X : x; }
    static int shownZ(int x, int z) { return sulfur::inZoneX(x) ? z - sulfur::SD_PORTAL_Z : z; }
    void drawCoords() {
        char buf[64];
        std::snprintf(buf, sizeof buf, "X: %d  Y: %d  Z: %d",
                      shownX((int)std::floor(pos.x)), (int)std::floor(pos.y), shownZ((int)std::floor(pos.x), (int)std::floor(pos.z)));
        const float px = std::max(1.f, std::floor(H * 0.0060f));
        const float x = H * 0.03f, y = bagY() - 3.5f * px;
        rect(x - px * 2, y - px * 2, textW(buf, px) + px * 4, 7 * px + px * 4, 0, 0, 0, 0.35f);
        drawText(buf, x, y, px, 1.f, 1.f, 1.f, 1.f);
    }

    // ab 1.61: Knopf für die Außenperspektive: Feld wie der Inventar-Knopf mit einem kleinen Pixel-Auge (Ich-Sicht) bzw. einer Figur
    void drawCameraButton() {
        const float r = bagR() * 0.95f, x = camBtnX() - r, y = bagY() - r, sz = 2 * r;
        const bool thirdPerson = thirdPersonOn();
        panelBox(x, y, sz, sz, thirdPerson ? 0.95f : 0.65f);
        if (thirdPerson) rect(x - 2 * uiPx(), y - 2 * uiPx(), sz + 4 * uiPx(), 2 * uiPx(), 0.74f, 0.79f, 0.93f, 1.f);
        static const char* EYE[9] = {"...........", "...#####...", "..#.....#..", ".#..###..#.", "#..#####..#", ".#..###..#.", "..#.....#..", "...#####...", "..........."};
        static const char* FIG[9] = {"....###....", "....###....", "....###....", "..#######..", "..#.###.#..", "..#.###.#..", "....#.#....", "....#.#....", "....#.#...."};
        static const char* FACE[9] = {"..#######..", ".#.......#.", ".#.##.##.#.", ".#.##.##.#.", ".#.......#.", ".#..###..#.", ".#.......#.", "..#######..", "..........."};
        const char** G = camMode == 2 ? FACE : thirdPerson ? FIG : EYE;  // ab 1.62: Gesicht für die Sicht von vorn
        const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = camBtnX() - p * 5.5f, gy = bagY() - p * 4.5f;
        for (int j = 0; j < 9; ++j)
            for (int i = 0; i < 11; ++i)
                if (G[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.74f, 0.79f, 0.93f, thirdPerson ? 1.f : 0.85f);
    }
    // ab 1.72: Handbuch-Knopf (nur bei geöffnetem Inventar): Feld wie der Perspektive-Knopf mit einem kleinen, aufgeschlagenen Buch
    void drawHandbookButton() {
        const float r = bagR() * 0.95f, x = hbBtnX() - r, y = bagY() - r, sz = 2 * r;
        panelBox(x, y, sz, sz, 0.65f);
        static const char* BOOK[9] = {"...........", ".###...###.", "#...#.#...#", "#.#.#.#.#.#", "#...#.#...#", "#.#.#.#.#.#", "#...#.#...#", ".####.####.", "....###...."};
        const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = hbBtnX() - p * 5.5f, gy = bagY() - p * 4.5f;
        for (int j = 0; j < 9; ++j)
            for (int i = 0; i < 11; ++i)
                if (BOOK[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.74f, 0.79f, 0.93f, 0.85f);
    }
    // ab 1.73: Zahnrad-Knopf (nur bei geöffnetem Inventar): öffnet die Einstellungen, der Pfeil führt zurück ins Inventar
    void drawOptionsButton() {
        const float r = bagR() * 0.95f, x = optBtnX() - r, y = bagY() - r, sz = 2 * r;
        panelBox(x, y, sz, sz, 0.65f);
        static const char* GEAR[11] = {"....#.#....", "..#.###.#..", ".#########.", "..###.###..", "###.....###", ".##.....##.", "###.....###", "..###.###..", ".#########.", "..#.###.#..", "....#.#...."};
        const float p = std::max(1.f, std::floor(sz * 0.62f / 11.f)), gx = optBtnX() - p * 5.5f, gy = bagY() - p * 5.5f;
        for (int j = 0; j < 11; ++j)
            for (int i = 0; i < 11; ++i)
                if (GEAR[j][i] == '#') rect(gx + i * p, gy + j * p, p, p, 0.74f, 0.79f, 0.93f, 0.85f);
    }
    // Aussteigen aus dem Ballon: Feld wie der Inventar-Knopf, darin eine Figur, die aus einem Korb nach links unten steigt
    // ab 1.62 im Stil der Höhensteuerung (gleicher Rahmen, gleich durchsichtig): Pfeil aus dem Korb heraus
    void drawExitButton() {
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
                if (c == 'B') { r = 0.23f; g = 0.24f; b = 0.27f; }
                else if (c == 'L') { r = 0.66f; g = 0.68f; b = 0.71f; }
                else if (c == 'D') { r = 0.18f; g = 0.20f; b = 0.23f; if (pressed) { r += 0.10f; g += 0.10f; b += 0.12f; } }
                else { const float k = x >= 8 ? 0.80f : 0.92f; r = g = b = k; b += 0.02f; if (pressed) { r = 1.f; g = 0.93f; b = 0.55f; } }
                rect(x0 + x * px, y0 + y * px, px, px, r, g, b, a);
            }
    }
    // ab 1.76 Knopf ESSEN (über dem Sprung-Knopf, an der Stelle des Aussteigen-Knopfs): Rahmen wie dieser, darin das Essen,
    // darunter die Aufschrift; beim Essen füllt sich der Rand von unten. Satt (Fleisch, Fisch bei vollem Leben) blasser.
    void drawEatButton() {
        const float px = altPx(), w = px * 16.f;
        const float x0 = std::floor(eatBtnX() - w * 0.5f), y0 = std::floor(eatBtnY() - w * 0.5f);
        const Stack& s = inv.slots[selected];
        const bool bandage = isBandage(s);  // ab 1.87 Knopf VERBINDEN für den Chitinverband
        const bool useful = bandage ? hp < MAX_HP : eatUseful(s), eating = eatT >= 0.f;
        const float a = eating ? 0.85f : (useful ? 0.60f : 0.32f);
        rect(x0 + px, y0, w - 2 * px, px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + px, y0 + w - px, w - 2 * px, px, 0.23f, 0.24f, 0.27f, a);
        rect(x0, y0 + px, px, w - 2 * px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + w - px, y0 + px, px, w - 2 * px, 0.23f, 0.24f, 0.27f, a);
        rect(x0 + px, y0 + px, w - 2 * px, w - 2 * px, 0.66f, 0.68f, 0.71f, a);
        rect(x0 + 2 * px, y0 + 2 * px, w - 4 * px, w - 4 * px, eating ? 0.26f : 0.18f, eating ? 0.24f : 0.20f, eating ? 0.20f : 0.23f, a);
        if (eating) {  // Fortschritt: von unten gefüllt
            const float p = std::min(1.f, eatT / eatDur()), hh = (w - 4 * px) * p;
            rect(x0 + 2 * px, y0 + w - 2 * px - hh, w - 4 * px, hh, 0.95f, 0.78f, 0.35f, 0.55f);
        }
        const float bounce = eating ? (bandage ? std::sin(eatT * 10.5f) * px * 0.5f : std::sin(eatT * 16.f) * px * 0.6f) : 0.f;
        const float is = w - 5 * px;
        texRect(x0 + 2.5f * px, y0 + 2.5f * px + bounce, is, is, iconTile(s.type, s.dmg), useful || eating ? 1.f : 0.5f);
        const char* lbl = bandage ? "VERBINDEN" : "ESSEN";
        const float tp = std::max(1.f, std::floor(px * 0.34f));
        drawTextShadowC(lbl, eatBtnX(), y0 + w + px * 0.6f, tp, 1.f, 0.95f, 0.85f);
    }
    void drawBagButton() {  // Inventar-Knopf oben rechts: kleines Feld im Stil von Inventar/Hotbar mit 2x2-Raster
        const float r = bagR() * 0.95f, x = bagX() - r, y = bagY() - r, sz = 2 * r;
        panelBox(x, y, sz, sz, invOpen ? 0.95f : 0.65f);
        if (invOpen) rect(x - 2 * uiPx(), y - 2 * uiPx(), sz + 4 * uiPx(), 2 * uiPx(), 0.74f, 0.79f, 0.93f, 1.f);
        const float q = r * 0.42f, gp = r * 0.14f, tot = 2 * q + gp;
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {
                const float qx = bagX() - tot * 0.5f + i * (q + gp), qy = bagY() - tot * 0.5f + j * (q + gp);
                slotBox(qx, qy, q, false, false, invOpen ? 1.f : 0.8f);
                rect(qx + q * 0.3f, qy + q * 0.3f, q * 0.4f, q * 0.4f, 0.74f, 0.79f, 0.93f, invOpen ? 1.f : 0.85f);
            }
    }

    // ----- Graue Knöpfe mit Symbolen -----
    void grayButton(float cx, float cy, float r, bool pressed) {
        circle(cx, cy, r * 1.06f, 0.08f, 0.08f, 0.09f, pressed ? 0.80f : 0.60f);       // dunkler Rand
        circle(cx, cy, r, 0.52f, 0.52f, 0.55f, pressed ? 0.92f : 0.66f);               // graue Fläche
    }
    void triangle(float x0, float y0, float x1, float y1, float x2, float y2, float r, float g, float b, float a) {
        uiTri(x0, y0, x1, y1, x2, y2, r, g, b, a);
    }
    void iconArrowUp(float cx, float cy, float r) {
        // gefüllter Pfeilkopf und Schaft, voll deckend (keine Nähte)
        triangle(cx, cy - r * 0.62f, cx - r * 0.50f, cy - r * 0.02f, cx + r * 0.50f, cy - r * 0.02f, 1, 1, 1, 1);
        rect(cx - r * 0.12f, cy - r * 0.05f, r * 0.24f, r * 0.62f, 1, 1, 1, 1);
    }
    void iconPickaxe(float cx, float cy, float r) {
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

    // ----- Schrift (Pixelbuchstaben), Menü und Ladebildschirm -----
    float textW(const char* t, float px) const { t = lang::tr(t); int n = int(std::strlen(t)); return n > 0 ? float(n * 6 - 1) * px : 0.f; }
    float fitPx(const char* t, float maxW, float wantPx) const {  // ganze Pixel, damit die Schrift scharf bleibt
        float px = std::min(wantPx, maxW / std::max(1.f, textW(t, 1.f)));
        return std::max(1.f, std::floor(px));
    }
    void drawText(const char* t, float x, float y, float px, float r, float g, float b, float a, int row0 = 0, int row1 = 7) {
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
    void drawTextC(const char* t, float cx, float y, float px, float r, float g, float b, float a) {
        px = std::max(1.f, std::floor(px + 0.5f));
        drawText(t, cx - textW(t, px) * 0.5f, y, px, r, g, b, a);
    }
    void drawTextShadowC(const char* t, float cx, float y, float px, float r, float g, float b) {
        px = std::max(1.f, std::floor(px + 0.5f));
        drawTextC(t, cx + px * 0.6f, y + px * 0.6f, px, 0.f, 0.f, 0.f, 0.7f);
        drawTextC(t, cx, y, px, r, g, b, 1.f);
    }

    // Kasten mit hellem Rand oben/links und dunklem unten/rechts
    void bevel(float x, float y, float w, float h, float r, float g, float b, float a) {
        const float e = std::max(2.f, std::floor(H * 0.004f));
        auto hi = [](float c) { return std::min(1.f, c * 1.28f + 0.06f); };
        rect(x, y, w, h, r * 0.2f, g * 0.2f, b * 0.2f, a);
        rect(x + e, y + e, w - 2 * e, h - 2 * e, r, g, b, a);
        rect(x + e, y + e, w - 2 * e, e, hi(r), hi(g), hi(b), a);
        rect(x + e, y + e, e, h - 2 * e, hi(r), hi(g), hi(b), a);
        rect(x + e, y + h - 2 * e, w - 2 * e, e, r * 0.6f, g * 0.6f, b * 0.6f, a);
        rect(x + w - 2 * e, y + e, e, h - 2 * e, r * 0.6f, g * 0.6f, b * 0.6f, a);
    }

    static uint32_t hash2(int a, int b) {
        uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return h ^ (h >> 16);
    }

    // Hintergrund aus Stein- und Bruchsteinblöcken (wie eine Wand), abgedunkelt und mit Fugen
    void drawStoneBackground() {
        const float ts = std::max(8.f, std::floor(H * 0.125f));
        const int cols = int(W / ts) + 1, rows = int(H / ts) + 1;
        const float e = std::max(1.f, std::floor(ts * 0.03f));
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c) {
                const uint32_t h = hash2(c, r);
                const float x = float(c) * ts, y = float(r) * ts;
                texRect(x, y, ts, ts, (h % 7 == 0) ? TILE_COBBLE : TILE_STONE);
                rect(x, y, ts, ts, 0, 0, 0, 0.42f + 0.16f * float((h >> 8) & 255) / 255.f);
                rect(x, y + ts - e, ts, e, 0, 0, 0, 0.32f);
                rect(x + ts - e, y, e, ts, 0, 0, 0, 0.32f);
                rect(x, y, ts, e, 1, 1, 1, 0.05f);
                rect(x, y, e, ts, 1, 1, 1, 0.05f);
            }
    }

    void drawTitle(float y, float px) {
        px = std::max(2.f, std::floor(px));
        const char* t = "DELVEHOLLOW";
        const float x = (W - textW(t, px)) * 0.5f, sh = std::max(2.f, std::floor(px * 0.7f));
        drawText(t, x + sh, y + sh, px, 0.03f, 0.03f, 0.04f, 0.85f);              // Schatten
        drawText(t, x, y, px, 0.88f, 0.88f, 0.90f, 1.f, 0, 4);                      // obere Hälfte heller
        drawText(t, x, y, px, 0.62f, 0.62f, 0.66f, 1.f, 4, 7);                      // untere Hälfte dunkler
    }

    struct MenuGeo { float cw, ch, gap, x0, y0, titlePx, titleY, ds; };
    MenuGeo menuGeo() const {  // ab 1.68 Weltenauswahl mit fünf Karten
        MenuGeo m;
        m.gap = H * 0.03f;
        // ab 1.94 quadratische Karten (vorher schmal und hoch), so groß wie es neben- und untereinander passt
        m.cw = std::min(H * 0.58f, (W * 0.95f - float(NUM_WORLDS - 1) * m.gap) / float(NUM_WORLDS));
        m.ch = m.cw;
        m.x0 = (W - (float(NUM_WORLDS) * m.cw + float(NUM_WORLDS - 1) * m.gap)) * 0.5f;
        m.y0 = std::max(H * 0.27f, H * 0.57f - m.ch * 0.5f);  // mittig unter der Überschrift
        m.titlePx = std::floor(std::min(H * 0.020f, W * 0.94f / 59.f));
        m.titleY = H * 0.09f;
        m.ds = std::min(H * 0.07f, m.cw * 0.22f);
        return m;
    }
    float cardX(const MenuGeo& m, int i) const { return m.x0 + float(i) * (m.cw + m.gap); }
    void deleteRect(const MenuGeo& m, int i, float& x, float& y) const {
        x = cardX(m, i) + m.cw - m.ds - H * 0.012f;
        y = m.y0 + H * 0.012f;
    }
    void gearRect(const MenuGeo& m, int i, float& x, float& y) const {  // Zahnrad unter dem Löschen-Kreuz
        deleteRect(m, i, x, y);
        y += m.ds + H * 0.014f;
    }

    // ----- ab 1.68: Pfeil nach links oben links (zurück zur vorherigen Seite), im Stil der übrigen Knöpfe -----
    void backArrowRect(float& x, float& y, float& s) const { s = H * 0.10f; x = H * 0.035f; y = H * 0.035f; }
    bool backArrowHit(float px, float py) const {
        float x, y, s;
        backArrowRect(x, y, s);
        const float pad = s * 0.15f;
        return px >= x - pad && px <= x + s + pad && py >= y - pad && py <= y + s + pad;
    }
    void drawBackArrow() {
        float x, y, s;
        backArrowRect(x, y, s);
        slotBox(x, y, s, false, true);
        const float cx = x + s * 0.5f, cy = y + s * 0.5f, th = s * 0.09f;
        rect(cx - s * 0.25f, cy - th * 0.5f, s * 0.52f, th, 0.95f, 0.95f, 0.97f, 1.f);
        line(cx - s * 0.25f, cy, cx - s * 0.04f, cy - s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
        line(cx - s * 0.25f, cy, cx - s * 0.04f, cy + s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
    }

    // ----- ab 1.68: Hauptmenü: Knöpfe untereinander -----
    static constexpr int MAIN_BTNS = 7;  // ab 1.74 mit SKINS, ab 2.03 mit MEHRSPIELER (WELTEN heißt jetzt EINZELSPIELER)
    static const char* mainBtnLabel(int i) {
        static const char* L[MAIN_BTNS] = {"EINZELSPIELER", "MEHRSPIELER", "OPTIONEN", "STATISTIKEN", "HANDBUCH", "SKINS", "SPIEL VERLASSEN"};
        return L[i];
    }
    void mainBtnRect(int i, float& x, float& y, float& w, float& h) const {
        w = std::min(W * 0.6f, H * 0.70f); h = H * 0.072f;
        x = (W - w) * 0.5f;
        y = H * 0.275f + float(i) * H * 0.0925f;
    }
    void drawMenu() {
        const MenuGeo m = menuGeo();
        drawTitle(m.titleY, m.titlePx);
        float p = std::floor(H * 0.0085f);
        for (int i = 0; i < MAIN_BTNS; ++i) {
            float x, y, w, h;
            mainBtnRect(i, x, y, w, h);
            p = std::min(p, fitPx(mainBtnLabel(i), w * 0.8f, p));
        }
        for (int i = 0; i < MAIN_BTNS; ++i) {
            float x, y, w, h;
            mainBtnRect(i, x, y, w, h);
            if (i == MAIN_BTNS - 1) bevel(x, y, w, h, 0.55f, 0.24f, 0.22f, 1.f);  // Verlassen: rot
            else bevel(x, y, w, h, 0.42f, 0.42f, 0.45f, 1.f);  // ab 1.97 auch WELTEN grau (vorher grün)
            drawTextShadowC(mainBtnLabel(i), W * 0.5f, y + (h - 7 * p) * 0.5f, p, 1.f, 1.f, 1.f);
        }
        const char* ver = "VERSION " DELVEHOLLOW_VERSION;
        const float vp = std::max(1.f, std::floor(H * 0.0050f));
        drawText(ver, W - textW(ver, vp) - H * 0.03f, H - 7 * vp - H * 0.03f, vp, 0.75f, 0.75f, 0.78f, 1.f);
        mpDrawNote();  // ab 2.03 (z. B. Verbindung zum Gastgeber verloren)
    }
    void menuTap(float x, float y) {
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
            else if (i == 4) openHandbook();
            else if (i == 5) openSkins();  // ab 1.74
            else quitApp();
            return;
        }
    }

    // ----- Weltenauswahl (bis 1.67 das Startmenü selbst): fünf Karten -----
    void drawWorlds() {
        const MenuGeo m = menuGeo();
        drawTitle(H * 0.035f, std::max(2.f, std::floor(m.titlePx * 0.55f)));
        drawBackArrow();
        const float hp0 = std::floor(H * 0.0085f);
        drawTextShadowC("EINZELSPIELER", W * 0.5f, H * 0.17f, fitPx("EINZELSPIELER", W * 0.5f, hp0), 1.f, 0.85f, 0.45f);  // ab 2.03 (vorher WELTEN)
        if (armedSlot >= 0 && now() - armedT > 4.0) armedSlot = -1;
        const float lp = std::floor(H * 0.0085f);
        // alle Namen gleich groß (der längste bestimmt die Größe); ab 1.94 höchstens so hoch, dass sie über dem Vorschaubild enden
        float namePx = std::max(1.f, std::min(lp, std::floor(m.ch * 0.105f / 7.f)));
        for (int i = 0; i < NUM_WORLDS; ++i) namePx = std::min(namePx, fitPx(worldName(i).c_str(), slotInfo[i].exists ? m.cw - m.ds - H * 0.04f - m.cw * 0.07f : m.cw * 0.86f, lp));
        for (int i = 0; i < NUM_WORLDS; ++i) {
            const SlotInfo& si = slotInfo[i];
            const float x = cardX(m, i), y = m.y0, w = m.cw, h = m.ch, cx = x + w * 0.5f;
            const bool armed = armedSlot == i;
            bevel(x, y, w, h, 0.17f, 0.17f, 0.19f, 0.94f);
            const std::string nm = worldName(i);
            const float nameW = si.exists ? w - m.ds - H * 0.04f : w * 0.86f;  // neben dem Löschen-Kreuz
            (void)nameW;
            if (si.exists) drawText(nm.c_str(), x + w * 0.07f, y + h * 0.06f, namePx, 0.92f, 0.92f, 0.94f, 1.f);
            else drawTextC(nm.c_str(), cx, y + h * 0.06f, namePx, 0.70f, 0.70f, 0.74f, 1.f);
            if (si.exists) {
                // ab 1.70 Vorschaubild vom letzten Moment (quadratisch); ohne Bild der Gras-Block. Ab 1.94 erst unter dem Namen
                const float ty = std::max(y + h * 0.19f, y + h * 0.06f + 7.f * namePx + h * 0.025f);
                const float ts = std::min(y + h * 0.53f - ty, w * 0.56f);
                rect(cx - ts * 0.5f - 3, ty - 3, ts + 6, ts + 6, 0, 0, 0, 0.7f);
                if (!drawThumb(i, cx - ts * 0.5f, ty, ts)) {
                    const float is = ts * 0.6f;
                    texRect(cx - is * 0.5f, ty + (ts - is) * 0.5f, is, is, TILE_GRASS_SIDE);
                }
                if (armed) {
                    drawTextC("LOESCHEN?", cx, y + h * 0.58f, fitPx("LOESCHEN?", w * 0.86f, lp), 1.f, 0.40f, 0.35f, 1.f);
                    drawTextC("NOCHMAL TIPPEN", cx, y + h * 0.67f, fitPx("NOCHMAL TIPPEN", w * 0.86f, lp * 0.6f), 0.85f, 0.85f, 0.87f, 1.f);
                } else {
                    drawTextC("SEED", cx, y + h * 0.575f, fitPx("SEED", w * 0.5f, lp * 0.55f), 0.65f, 0.65f, 0.70f, 1.f);
                    char buf[24];
                    std::snprintf(buf, sizeof buf, "%u", si.seed);
                    drawTextC(buf, cx, y + h * 0.655f, fitPx(buf, w * 0.86f, lp * 0.7f), 0.92f, 0.92f, 0.94f, 1.f);
                }
            } else {
                const float ps = std::min(h * 0.10f, w * 0.18f), th = std::max(2.f, ps * 0.30f), py = y + h * 0.36f;
                line(cx - ps, py, cx + ps, py, th, 0.55f, 0.55f, 0.58f, 1.f);
                line(cx, py - ps, cx, py + ps, th, 0.55f, 0.55f, 0.58f, 1.f);
                drawTextC("LEER", cx, y + h * 0.58f, fitPx("LEER", w * 0.5f, lp * 0.8f), 0.65f, 0.65f, 0.70f, 1.f);
            }
            const float bx = x + w * 0.08f, by = y + h * 0.80f, bw = w * 0.84f, bh = h * 0.13f;
            bevel(bx, by, bw, bh, si.exists ? 0.20f : 0.50f, si.exists ? 0.50f : 0.50f, si.exists ? 0.24f : 0.53f, 1.f);
            const char* label = si.exists ? "SPIELEN" : "NEUE WELT";
            const float lpx = std::min(fitPx("NEUE WELT", bw * 0.88f, lp), fitPx("SPIELEN", bw * 0.88f, lp));
            drawTextShadowC(label, cx, by + (bh - 7 * lpx) * 0.5f, lpx, 1.f, 1.f, 1.f);
            if (si.exists) {  // Löschen: erst antippen, dann bestätigen
                float dx, dy;
                deleteRect(m, i, dx, dy);
                if (armed) bevel(dx, dy, m.ds, m.ds, 0.62f, 0.20f, 0.20f, 1.f); else bevel(dx, dy, m.ds, m.ds, 0.42f, 0.42f, 0.45f, 1.f);
                const float c = m.ds * 0.5f, d = m.ds * 0.22f, tt = m.ds * 0.10f;
                line(dx + c - d, dy + c - d, dx + c + d, dy + c + d, tt, 1, 1, 1, 0.95f);
                line(dx + c - d, dy + c + d, dx + c + d, dy + c - d, tt, 1, 1, 1, 0.95f);
                float gx, gy;  // Zahnrad: Einstellungen der Welt
                gearRect(m, i, gx, gy);
                bevel(gx, gy, m.ds, m.ds, 0.42f, 0.42f, 0.45f, 1.f);
                const float gcx = gx + c, gcy = gy + c, r0 = m.ds * 0.20f, r1 = m.ds * 0.33f;
                for (int k = 0; k < 8; ++k) {  // 8 Zähne
                    const float a = k * 0.7853982f;
                    line(gcx + std::cos(a) * r0, gcy + std::sin(a) * r0, gcx + std::cos(a) * r1, gcy + std::sin(a) * r1, m.ds * 0.11f, 1, 1, 1, 0.95f);
                }
                circle(gcx, gcy, m.ds * 0.24f, 1, 1, 1, 0.95f);
                circle(gcx, gcy, m.ds * 0.10f, 0.42f, 0.42f, 0.45f, 1.f);  // Loch in der Mitte
            }
        }
    }
    void worldsTap(float x, float y) {
        if (backArrowHit(x, y)) { sfx.playFx(FX_CLICK, 0.6f); armedSlot = -1; mode = Mode::MENU; return; }
        const MenuGeo m = menuGeo();
        for (int i = 0; i < NUM_WORLDS; ++i) {
            const float x0 = cardX(m, i);
            if (x < x0 || x > x0 + m.cw || y < m.y0 || y > m.y0 + m.ch) continue;
            float dx, dy;
            deleteRect(m, i, dx, dy);
            const float pad = H * 0.015f;
            float gx, gy;
            gearRect(m, i, gx, gy);
            if (slotInfo[i].exists && x >= gx - pad && x <= gx + m.ds + pad && y >= gy - pad * 0.5f && y <= gy + m.ds + pad) {  // Zahnrad: Einstellungen
                sfx.playFx(FX_CLICK, 0.6f);
                openCreate(i, true);
                return;
            }
            if (slotInfo[i].exists && x >= dx - pad && x <= dx + m.ds + pad && y >= dy - pad && y <= dy + m.ds + pad * 0.5f) {
                if (armedSlot == i) {  // zweiter Tipp: Welt wirklich löschen
                    saver.wait();
                    std::remove(slotPath(i).c_str());
                    std::remove(cfgPath(i).c_str());
                    std::remove(thumbPath(i).c_str());  // ab 1.70
                    thumbPix[i].clear();
                    armedSlot = -1;
                    if (curSlot == i) { curSlot = -1; worldInit = false; }
                    refreshSlots();
                    sfx.playFx(FX_POP, 0.6f);
                } else {
                    armedSlot = i;
                    armedT = now();
                    sfx.playFx(FX_CLICK, 0.5f);
                }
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
    void drawStats() {
        const MenuGeo m = menuGeo();
        drawTitle(H * 0.035f, std::max(2.f, std::floor(m.titlePx * 0.55f)));
        const float hp0 = std::floor(H * 0.0085f);
        drawTextShadowC("STATISTIKEN", W * 0.5f, H * 0.125f, fitPx("STATISTIKEN", W * 0.5f, hp0), 1.f, 0.85f, 0.45f);
        static const char* MOBN[MOB_COUNT] = {"SKORPION", "PINGUIN", "WILDSCHWEIN", "MAGMAKROKODIL", "GRUFTSCHREITER", "RUBINFUCHS", "KRABBE", "AZURLUCHS", "GEIST", "GOLDADLER", "QUALLE", "MUMIE", "TROLL", "YETI", "SPINNE", "SPINNENKOENIGIN", "BASALTKOLOSS", "GLIMMAUGE", "BASALTKOENIG", "SALZKRABBE", "FUCHS", "ORCA"};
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
        const float pw = std::min(W * 0.92f, H * 2.0f), x0 = (W - pw) * 0.5f, colW = pw * 0.5f - H * 0.02f;
        const float top = H * 0.235f, rowH = std::min(H * 0.050f, (H * 0.960f - top) / float(std::max(L.size(), R.size())));  // ab 1.68 bis fast unten (ZURÜCK ist jetzt der Pfeil oben links)
        float px = std::floor(H * 0.0058f);
        for (const auto* col : {&L, &R}) for (const Row& r : *col) px = std::min(px, fitPx((r.k + "  " + r.v).c_str(), colW * 0.98f, px));
        for (int c = 0; c < 2; ++c) {
            const auto& col = c == 0 ? L : R;
            const float cx0 = x0 + c * (pw * 0.5f + H * 0.02f);
            for (size_t i = 0; i < col.size(); ++i) {
                const float y = top + float(i) * rowH;
                if (i % 2 == 0) rect(cx0 - H * 0.01f, y - H * 0.006f, colW + H * 0.02f, rowH, 0.f, 0.f, 0.f, 0.18f);  // leichte Streifen auf dem Menü-Hintergrund
                const bool head = c == 1 && i == headRow;
                const float ty = y + (rowH - 7 * px) * 0.35f, vx = cx0 + colW - textW(col[i].v.c_str(), px), sh = std::max(1.f, px * 0.6f);
                drawText(col[i].k.c_str(), cx0 + sh, ty + sh, px, 0.f, 0.f, 0.f, 0.8f);  // Schatten (lesbar auf dem Stein)
                drawText(col[i].v.c_str(), vx + sh, ty + sh, px, 0.f, 0.f, 0.f, 0.8f);
                drawText(col[i].k.c_str(), cx0, y + (rowH - 7 * px) * 0.35f, px, head ? 1.f : 0.80f, head ? 0.85f : 0.80f, head ? 0.45f : 0.84f, 1.f);
                drawText(col[i].v.c_str(), cx0 + colW - textW(col[i].v.c_str(), px), y + (rowH - 7 * px) * 0.35f, px, 1.f, 1.f, 1.f, 1.f);
            }
        }
        drawBackArrow();  // ab 1.68 statt des Knopfs ZURÜCK unten
    }
    void statsTap(float x, float y) {
        if (backArrowHit(x, y)) { sfx.playFx(FX_CLICK, 0.6f); mode = Mode::MENU; }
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
    void writeSkinTiles(std::vector<uint8_t>& atlas) const {  // die 36 Kacheln des Spielermodells im Atlas (RGBA)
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
    void applySkinGpu() {  // gewählten Skin sofort in die Textur schreiben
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
    void openSkins() { mode = Mode::SKINS; skinEditing = false; skinDelArmed = false; skinSel = skinStore.active; }
    void skinBack() {
        sfx.playFx(FX_CLICK, 0.6f);
        if (skinEditing) { skinSaveEdit(); return; }
        mode = Mode::MENU;
    }
    const skins::Skin& skinOf(int slot) const { return slot >= 0 && slot < skins::SLOTS && skinStore.used[slot] ? skinStore.slot[size_t(slot)] : skins::standard(); }
    void skinStartEdit(int slot, const skins::Skin& from) {
        skinEditing = true; skinEditSlot = slot;
        skinWork() = from;
        skinUndo.clear();
        skinView = skins::V_FRONT; skinTool = ST_PEN; skinStroke = false; skinMirror = false;  // ab 1.75 ohne Spiegeln
        skinZoom = 1; skinPanMode = false; skinPanX = 7.f; skinPanY = 16.f;
    }
    void skinSaveEdit() {
        skins::Skin& w = skinWork();
        skins::derive(w);
        skinStore.slot[size_t(skinEditSlot)] = w;
        skinStore.used[skinEditSlot] = true;
        skinSel = skinEditSlot;
        skinEditing = false;
        saveSkins();
        if (skinStore.active == skinEditSlot) applySkinGpu();
    }
    // ----- Geometrie -----
    struct SkinOvGeo { float pvX, pvY, pvP, gx, gy, cs, gap, btnY, btnW, btnH, bx = 0.f; };
    float skinBtnY(const SkinOvGeo& g, int k) const { return g.btnY + float(k) * (g.btnH + H * 0.018f); }
    SkinOvGeo skinOvGeo() const {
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
    void skinCardRect(const SkinOvGeo& g, int i, float& x, float& y) const { x = g.gx + float(i % 3) * (g.cs + g.gap); y = g.gy + float(i / 3) * (g.cs + g.gap); }
    struct SkinEdGeo { float zX, zY, zS, zGap, tabX, tabY, tabW, tabH, boxX, boxY, boxW, boxH, cP, cX, cY, prX, prY, prP, toolX, toolY, toolW, toolH, palX, palY, palS, curX, curY, curS, shW, shH, doneX, doneY, doneW, doneH; };
    SkinEdGeo skinEdGeo() const {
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
    static const char* skinViewName(int v) { static const char* N[skins::VIEWS] = {"VORNE", "HINTEN", "LINKS", "RECHTS", "OBEN"}; return N[v]; }
    static const char* skinToolName(int t) { static const char* N[ST_TOOLS] = {"STIFT", "FUELLEN", "PIPETTE", "RADIERER", "SPIEGELN", "RUECKGAENGIG"}; return N[t]; }
    // ----- Zeichnen -----
    // clip (ab 1.74 Zoom): nur innerhalb dieses Rechtecks zeichnen (x0, y0, x1, y1)
    void drawSkinView(const skins::Skin& sk, int view, float x, float y, float p, bool grid, const float* clip = nullptr) {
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
    void skinClampPan() {  // Ausschnitt bleibt im Bild
        int vw, vh;
        skins::viewSize(skinView, vw, vh);
        const SkinEdGeo g = skinEdGeo();
        const float hx = g.boxW * 0.5f / g.cP, hy = g.boxH * 0.5f / g.cP;
        skinPanX = float(vw) * g.cP <= g.boxW ? vw * 0.5f : std::max(hx, std::min(float(vw) - hx, skinPanX));
        skinPanY = float(vh) * g.cP <= g.boxH ? vh * 0.5f : std::max(hy, std::min(float(vh) - hy, skinPanY));
    }
    void drawZoomButtons(const SkinEdGeo& g) {
        const float s = g.zS;
        for (int k = 0; k < 3; ++k) {
            const float x = g.zX, y = g.zY + k * (s + g.zGap);
            const bool on = k == 2 && skinPanMode, en = k == 0 ? skinZoom < SKIN_ZOOM_MAX : (k == 1 ? skinZoom > 1 : skinZoom > 1);
            slotBox(x, y, s, on, en);
            if (on) rect(x + 2 * uiPx(), y + 2 * uiPx(), s - 4 * uiPx(), s - 4 * uiPx(), 0.25f, 0.45f, 0.70f, 0.85f);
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
    void skinButton(float x, float y, float w, float h, const char* label, bool on, bool enabled = true, int color = 0, float px = 0.f) {
        if (!enabled) bevel(x, y, w, h, 0.26f, 0.26f, 0.28f, 1.f);
        else if (color == 1) bevel(x, y, w, h, 0.20f, 0.50f, 0.24f, 1.f);            // grün
        else if (color == 2) bevel(x, y, w, h, 0.55f, 0.24f, 0.22f, 1.f);            // rot
        else if (on) bevel(x, y, w, h, 0.25f, 0.45f, 0.70f, 1.f);                   // gewählt: blau
        else bevel(x, y, w, h, 0.42f, 0.42f, 0.45f, 1.f);
        const float tp = px > 0.f ? px : fitPx(label, w * 0.86f, std::floor(H * 0.0062f));  // px: gemeinsame Schriftgröße einer Knopfgruppe
        drawTextShadowC(label, x + w * 0.5f, y + (h - 7 * tp) * 0.5f, tp, enabled ? 1.f : 0.6f, enabled ? 1.f : 0.6f, enabled ? 1.f : 0.62f);
    }
    void drawSkins() {
        drawBackArrow();
        if (skinEditing) { drawSkinEditor(); return; }
        const SkinOvGeo g = skinOvGeo();
        const float tp = std::floor(H * 0.011f);
        drawTextShadowC("SKINS", W * 0.5f, H * 0.04f, tp, 1.f, 0.85f, 0.45f);
        // große Vorschau des gewählten Skins von vorn und hinten
        const skins::Skin& sel = skinOf(skinSel);
        drawSkinView(sel, skins::V_FRONT, g.pvX, g.pvY, g.pvP, false);
        drawSkinView(sel, skins::V_BACK, g.pvX + 18 * g.pvP, g.pvY, g.pvP, false);
        const float lp = std::floor(H * 0.0050f);
        drawTextShadowC("VORNE", g.pvX + 7 * g.pvP, g.pvY + 33 * g.pvP, lp, 0.85f, 0.85f, 0.9f);
        drawTextShadowC("HINTEN", g.pvX + 25 * g.pvP, g.pvY + 33 * g.pvP, lp, 0.85f, 0.85f, 0.9f);
        // Plätze: Standard und 8 eigene
        for (int i = 0; i < 9; ++i) {
            float x, y;
            skinCardRect(g, i, x, y);
            const int slot = i - 1;
            const bool used = slot < 0 || skinStore.used[slot];
            const bool chosen = slot == skinSel, active = slot == skinStore.active;
            if (chosen) rect(x - 4 * uiPx(), y - 4 * uiPx(), g.cs + 8 * uiPx(), g.cs + 8 * uiPx(), 0.95f, 0.80f, 0.30f, 1.f);
            panelBox(x, y, g.cs, g.cs, 0.95f);
            const float p = std::floor(g.cs * 0.72f / 32.f);
            if (used) drawSkinView(skinOf(slot), skins::V_FRONT, x + (g.cs - 14 * p) * 0.5f, y + g.cs * 0.06f, p, false);
            else {  // freier Platz: ein Plus
                const float a = g.cs * 0.20f, t = g.cs * 0.055f, cx = x + g.cs * 0.5f, cy = y + g.cs * 0.40f;
                rect(cx - a, cy - t * 0.5f, 2 * a, t, 0.55f, 0.55f, 0.60f, 1.f);
                rect(cx - t * 0.5f, cy - a, t, 2 * a, 0.55f, 0.55f, 0.60f, 1.f);
            }
            char nm[24];
            if (slot < 0) std::snprintf(nm, sizeof nm, "%s", lang::tr("STANDARD"));
            else if (used) std::snprintf(nm, sizeof nm, lang::tr("SKIN %d"), slot + 1);
            else std::snprintf(nm, sizeof nm, "%s", lang::tr("FREI"));
            const float np = fitPx(nm, g.cs * 0.9f, std::floor(H * 0.0042f));
            drawTextShadowC(nm, x + g.cs * 0.5f, y + g.cs - 7 * np - g.cs * 0.05f, np, active ? 0.55f : 0.9f, active ? 0.95f : 0.9f, active ? 0.55f : 0.92f);
            if (active) {  // im Spiel benutzt: grüner Haken oben rechts
                const float d = g.cs * 0.16f, cx = x + g.cs - d * 0.8f, cy = y + d * 0.8f, th = d * 0.22f;
                line(cx - d * 0.45f, cy, cx - d * 0.1f, cy + d * 0.35f, th, 0.35f, 0.95f, 0.40f, 1.f);
                line(cx - d * 0.1f, cy + d * 0.35f, cx + d * 0.5f, cy - d * 0.35f, th, 0.35f, 0.95f, 0.40f, 1.f);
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
    void drawSkinEditor() {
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
    void skinPaintAt(int view, int c, int r, bool erase) {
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
    void skinFill(int view, int c, int r) {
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
    void skinPushUndo() { skinUndo.push_back(skinWork()); if (skinUndo.size() > 30) skinUndo.erase(skinUndo.begin()); }
    void skinTouch(float x, float y, bool down) {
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
    std::string hbFacts(uint8_t t) const {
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
    const Recipe* hbRecipe(uint8_t t, uint16_t dmg) const {
        for (const Recipe& r : recipes()) if (r.out == t && r.outDmg == dmg) return &r;
        return nullptr;
    }
    // ab 1.95 Handbuchseite ACCESSOIRES: Plätze, Fundorte und je Accessoire eine Zeile mit Wirkung (aus accessoryDefs())
    static std::string accessoryPage(bool en) {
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
    std::vector<HbItem> hbList(int cat) const {
        const bool en = hbEn();
        std::vector<HbItem> L;
        auto title = [&](uint8_t item, uint16_t dmg, const char* de, const char* e2) -> std::string {
            if (de) return en ? e2 : de;
            const char* n = stackName(Stack{item, 1, dmg});
            return en ? lang::trTo(n, lang::EN) : n;
        };
        if (cat == 0 || cat == 2) {
            for (const hb::Entry& e : (cat == 0 ? hb::basics() : hb::blocks())) {
                HbItem h;
                h.item = e.item; h.dmg = e.dmg; h.tile = e.tile;
                h.title = title(e.item, e.dmg, e.titleDe, e.titleEn);
                h.body = en ? e.en : e.de;
                if (e.item == ACCESSORY) h.body = accessoryPage(en);  // ab 1.95 aus der Liste aller Accessoires
                h.recipe = cat == 2 && hbRecipe(e.item, e.dmg) != nullptr;
                L.push_back(h);
            }
        } else if (cat == 1) {
            std::vector<uint8_t> T;
            for (int t = 1; t < 256; ++t) if (isItem(uint8_t(t))) T.push_back(uint8_t(t));
            std::stable_sort(T.begin(), T.end(), [](uint8_t a, uint8_t b) { return bookSortKey(a) < bookSortKey(b); });
            for (uint8_t t : T) {
                if (t == ACCESSORY) continue;  // ab 1.95 alle zusammen auf der Seite ACCESSOIRES (Grundlagen)
                if (t == XITEM) {  // ab 1.75 Höhlenfunde: je Sorte ein Eintrag
                    for (int k = XI_HEART; k < XI_END; ++k) {  // ab 1.76 ohne Spinnenseide
                        if (k == XI_SALT) continue;  // ab 1.82: wird beim Laden zu Salz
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
    static std::vector<std::string> wrapText(const std::string& s, int maxChars) {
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
    struct HbGeo { float tabX[HB_CATS], tabY, tabW, tabH, lx, ly, lw, rowH, px, py, pw, ph, navY, navS, prevX, nextX, tPrevX, tNextX; };
    HbGeo hbGeo() const {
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
    void openHandbook() { hbCat = 0; hbPage = 0; hbSel = 0; hbTextPage = 0; mode = Mode::HANDBOOK; }
    bool hbFromGame = false;  // ab 1.72: aus dem Inventar geöffnet -> Zurück führt ins Inventar
    void handbookBack() { sfx.playFx(FX_CLICK, 0.6f); if (hbFromGame) { hbFromGame = false; mode = Mode::PLAY; } else mode = Mode::MENU; }
    void hbIcon(const HbItem& h, float x, float y, float s) {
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
    void hbTextLayout(const HbGeo& g, const HbItem& h, float& tx, float& ty, float& px, int& perPage, std::vector<std::string>& lines) const {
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
    void drawHandbook() {
        const HbGeo g = hbGeo();
        drawBackArrow();
        const float tabPx = stablePx([&](std::vector<std::string>& o) { for (int c = 0; c < HB_CATS; ++c) o.push_back(lang::tr(hbCatName(c))); },
                                     g.tabW * 0.82f, std::floor(H * 0.0072f));
        for (int c = 0; c < HB_CATS; ++c) {
            if (c == hbCat) bevel(g.tabX[c], g.tabY, g.tabW, g.tabH, 0.20f, 0.50f, 0.24f, 1.f);
            else bevel(g.tabX[c], g.tabY, g.tabW, g.tabH, 0.36f, 0.36f, 0.39f, 1.f);
            drawTextShadowC(hbCatName(c), g.tabX[c] + g.tabW * 0.5f, g.tabY + (g.tabH - 7 * tabPx) * 0.5f, tabPx, 1.f, 1.f, 1.f);
        }
        const std::vector<HbItem> L = hbList(hbCat);
        const int pages = std::max(1, (int(L.size()) + HB_ROWS - 1) / HB_ROWS);
        hbPage = std::max(0, std::min(pages - 1, hbPage));
        hbSel = std::max(0, std::min(int(L.size()) - 1, hbSel));
        // Liste
        panelBox(g.lx - H * 0.01f, g.ly - H * 0.01f, g.lw + H * 0.02f, g.navY - g.ly + H * 0.005f);
        float rowPx = std::max(1.f, std::floor(H * 0.0052f));
        for (int k = 0; k < HB_ROWS; ++k) {
            const int i = hbPage * HB_ROWS + k;
            if (i >= int(L.size())) break;
            const float y = g.ly + float(k) * g.rowH;
            if (i == hbSel) rect(g.lx, y, g.lw, g.rowH - H * 0.006f, 0.30f, 0.42f, 0.62f, 0.85f);
            else if (k % 2 == 0) rect(g.lx, y, g.lw, g.rowH - H * 0.006f, 1.f, 1.f, 1.f, 0.04f);
            const float is = g.rowH * 0.86f;
            hbIcon(L[size_t(i)], g.lx + H * 0.006f, y + (g.rowH - H * 0.006f - is) * 0.5f, is);
            const float tx = g.lx + is + H * 0.02f;
            const float tp = fitPx(L[size_t(i)].title.c_str(), g.lx + g.lw - tx - H * 0.01f, rowPx);
            drawText(L[size_t(i)].title.c_str(), tx, y + (g.rowH - H * 0.006f - 7 * tp) * 0.5f, tp, 1.f, 1.f, 1.f, 1.f);
        }
        // Blättern in der Liste
        auto arrowBtn = [&](float x, float y, float s, bool left, bool enabled) {
            slotBox(x, y, s, false, enabled, enabled ? 1.f : 0.45f);
            const float cx = x + s * 0.5f, cy = y + s * 0.5f, a = s * 0.18f, th = s * 0.10f, sg = left ? -1.f : 1.f;
            const float c = enabled ? 0.95f : 0.5f;
            line(cx + sg * a, cy, cx - sg * a * 0.4f, cy - a * 1.2f, th, c, c, c, 1.f);
            line(cx + sg * a, cy, cx - sg * a * 0.4f, cy + a * 1.2f, th, c, c, c, 1.f);
        };
        arrowBtn(g.prevX, g.navY, g.navS, true, hbPage > 0);
        arrowBtn(g.nextX, g.navY, g.navS, false, hbPage < pages - 1);
        char pb[32];
        std::snprintf(pb, sizeof pb, "%d / %d", hbPage + 1, pages);
        const float pp = std::max(1.f, std::floor(H * 0.0050f));
        drawTextShadowC(pb, g.lx + g.lw * 0.5f, g.navY + (g.navS - 7 * pp) * 0.5f, pp, 0.85f, 0.85f, 0.88f);
        // Text rechts
        panelBox(g.px, g.py, g.pw, g.ph);
        if (L.empty()) return;
        const HbItem& h = L[size_t(hbSel)];
        const float pad = H * 0.03f, bigS = H * 0.11f;
        hbIcon(h, g.px + pad, g.py + pad, bigS);
        const float titlePx = fitPx(h.title.c_str(), g.pw - bigS - 3.f * pad, std::floor(H * 0.0080f));
        drawTextShadowC(h.title.c_str(), g.px + pad + bigS + pad + (g.pw - bigS - 3.f * pad) * 0.5f, g.py + pad + (bigS - 7 * titlePx) * 0.5f, titlePx, 1.f, 0.85f, 0.45f);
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
            rect(ax, ay - th * 0.5f, aw, th, 0.85f, 0.85f, 0.88f, 1.f);
            line(ax + aw, ay, ax + aw - cs * 0.28f, ay - cs * 0.25f, th, 0.85f, 0.85f, 0.88f, 1.f);
            line(ax + aw, ay, ax + aw - cs * 0.28f, ay + cs * 0.25f, th, 0.85f, 0.85f, 0.88f, 1.f);
            const float ox = ax + aw + H * 0.02f, oy = gy + cs;
            slotBox(ox, oy, cs);
            drawStack(Stack{r->out, r->n, r->outDmg}, ox, oy, cs);
            if (r->n > 1) { char nb[8]; std::snprintf(nb, sizeof nb, "%d", int(r->n)); drawText(nb, ox + cs + H * 0.012f, oy + cs * 0.5f - 3.5f * pp, pp, 1.f, 1.f, 1.f, 1.f); }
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
            drawText(lines[i].c_str(), tx + px * 0.6f, ty + float(k) * lineH + px * 0.6f, px, 0.f, 0.f, 0.f, 0.7f);
            drawText(lines[i].c_str(), tx, ty + float(k) * lineH, px, 0.92f, 0.92f, 0.95f, 1.f);
        }
        if (tpages > 1) {
            arrowBtn(g.tPrevX, g.py + g.ph - g.navS - H * 0.015f, g.navS, true, hbTextPage > 0);
            arrowBtn(g.tNextX, g.py + g.ph - g.navS - H * 0.015f, g.navS, false, hbTextPage < tpages - 1);
        }
    }
    void handbookTap(float x, float y) {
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

    // ----- Optionen-Bildschirm. ab 1.68 in drei Rubriken (Reiter oben): ALLGEMEIN (mit Steuerung), GRAFIK, SOUND; ZURÜCK = Pfeil oben links -----
    // Regler (feste Nummern, auch fürs Speichern): 0 Sichtweite, 1 Gesamtlautstärke, 2 Musik, 3 FPS-Limit, 4 Helligkeit, 5 Sichtfeld,
    // 6 Blickempfindlichkeit, ab 1.68 7-12 Geräuscharten (Blöcke, Tiere, Kampf/Zauber, Umgebung, Einsammeln, Menüs).
    // Schalter: 0 Koordinaten, 1 Sprache, 2 Auto-Springen, 3 FPS-Anzeige, 4 Uhr, 5 Leistungsmodus, 6 Texturdrehung, 7 Blick umkehren
    static constexpr int OPT_SLIDERS = 17, OPT_TOGGLES = 12, OPT_TABS = 3;  // ab 2.03 Schalter 11: Name im Mehrspieler  // ab 1.96 Schalter 9: Leistungsanzeige; ab 1.99 Schalter 10: LOD  // ab 1.85 Schalter 8: Musik normal/immer  // ab 1.79 Regler 15: Renderqualität  // ab 1.69 Regler 13: Transparenz der Oberfläche, ab 1.73 14: Wetter
    int optTab = 0;
    static const char* optTabName(int t) { static const char* N[OPT_TABS] = {"ALLGEMEIN", "GRAFIK", "SOUND"}; return N[t]; }
    static const std::vector<int>& tabSliders(int t) {
        static const std::vector<int> S[OPT_TABS] = {{6}, {0, 15, 3, 4, 5, 13, 16}, {1, 2, 7, 8, 9, 10, 14, 11, 12}};  // Regler 16 (ab 1.91): Größe der Anzeige, ab 1.92 unter GRAFIK
        return S[t];
    }
    static const std::vector<int>& tabToggles(int t) {
        static const std::vector<int> T[OPT_TABS] = {{1, 0, 4, 2, 7, 9, 11}, {3, 5, 6, 10}, {8}};
        return T[t];
    }
    struct OptGeo {
        float x0, w, rowY[OPT_SLIDERS], trackY, trackH, btn, togX[OPT_TOGGLES], togYs[OPT_TOGGLES], togW, togH, k = 1.f;  // k ab 1.85: Größe der Regler
        bool sVis[OPT_SLIDERS], tVis[OPT_TOGGLES];
        float tabX[OPT_TABS], tabY, tabW, tabH;
    };
    OptGeo optGeo() const {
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
        g.togW = (g.w - 2.f * gap) / 3.f; g.togH = H * 0.090f;  // Reihen zu je drei Schaltern unter den Reglern
        // ab 1.85: Platz für die Schalter freihalten (im Sound-Reiter stehen 9 Regler und ein Schalter); werden die Reihen dadurch
        // enger, werden die Regler im selben Verhältnis kleiner
        const size_t togRows = (T.size() + 2) / 3;
        const float togArea = T.empty() ? 0.f : H * 0.035f + float(togRows) * g.togH + float(togRows - 1) * H * 0.025f;
        const float y0 = H * 0.175f, nS = float(std::max<size_t>(1, S.size()));
        const float stepFree = std::min(H * 0.098f, (H * 0.925f - y0) / nS);  // ab 1.73: 9 Regler im Sound-Reiter
        const float step = std::min(stepFree, (H * 0.925f - togArea - y0) / nS);
        g.k = std::max(0.6f, step / stepFree);
        g.trackY *= g.k; g.trackH *= g.k; g.btn *= g.k;
        for (size_t k = 0; k < S.size(); ++k) { g.rowY[S[k]] = y0 + float(k) * step; g.sVis[S[k]] = true; }
        const float ty0 = S.empty() ? y0 : y0 + float(S.size()) * step + H * 0.035f;
        const float togX0 = T.size() == 1 ? g.x0 + g.togW + gap : g.x0;  // ein einzelner Schalter steht in der Mitte
        for (size_t k = 0; k < T.size(); ++k) {
            g.togX[T[k]] = togX0 + float(k % 3) * (g.togW + gap);
            g.togYs[T[k]] = ty0 + float(k / 3) * (g.togH + H * 0.025f);
            g.tVis[T[k]] = true;
        }
        float ax, ay, as;
        backArrowRect(ax, ay, as);
        g.tabY = ay; g.tabH = as;
        const float tgap = H * 0.02f, avail = W - 2.f * (ax + as + H * 0.04f);
        g.tabW = std::min(H * 0.46f, (avail - 2.f * tgap) / 3.f);
        const float tx0 = (W - (3.f * g.tabW + 2.f * tgap)) * 0.5f;
        for (int t = 0; t < OPT_TABS; ++t) g.tabX[t] = tx0 + float(t) * (g.tabW + tgap);
        return g;
    }
    // Regler i: Spur zwischen [-] und [+]; liefert Spur-Anfang und -Breite
    void optTrack(const OptGeo& g, int i, float& tx, float& tw, float& ty) const {
        tx = g.x0 + g.btn + H * 0.04f; tw = g.w - 2.f * (g.btn + H * 0.04f); ty = g.rowY[i] + g.trackY;
    }
    // Wert, Grenzen und Schritt (Antippen von [-]/[+]) je Regler
    struct OptRange { int* v; int lo, hi, step, drag; const char* fmt; };
    OptRange optRange(int i) {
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
            default: {
                static const char* F[SND_CATS] = {"BLOECKE UND SCHRITTE: %d", "TIERE: %d", "KAMPF UND ZAUBER: %d", "WASSER UND UMGEBUNG: %d",
                                                  "EINSAMMELN: %d", "MENUES UND KNOEPFE: %d", "WETTER: %d"};
                const int c = std::max(0, std::min(SND_CATS - 2, i - 7));
                return {&sndPct[c], 0, 100, 5, 1, F[c]};
            }
        }
    }
    float optFrac(int i) {
        const OptRange r = optRange(i);
        return float(*r.v - r.lo) / float(r.hi - r.lo);
    }
    void setOptionFromX(int i, float x) {
        const OptGeo g = optGeo();
        float tx, tw, ty;
        optTrack(g, i, tx, tw, ty);
        const float f = std::max(0.f, std::min(1.f, (x - tx) / tw));
        const OptRange r = optRange(i);
        *r.v = r.lo + r.drag * int(std::lround(f * float(r.hi - r.lo) / float(r.drag)));
        applyOptions();
    }
    // Schalter i: Name (obere Zeile) und Wert (untere Zeile)
    void optToggleText(int i, const char*& name, const char*& value) const {
        if (i == 0) { name = "KOORDINATEN"; value = showCoords ? "AN" : "AUS"; }
        else if (i == 1) { name = "SPRACHE"; value = lang::current() == lang::EN ? "ENGLISCH" : "DEUTSCH"; }
        else if (i == 2) { name = "AUTO-SPRINGEN"; value = autoJump ? "AN" : "AUS"; }
        else if (i == 3) { name = "FPS-ANZEIGE"; value = showFps ? "AN" : "AUS"; }
        else if (i == 4) { name = "UHR"; value = showClock ? "AN" : "AUS"; }
        else if (i == 5) { name = "LEISTUNGSMODUS"; value = lowPerf ? "AN" : "AUS"; }
        else if (i == 6) { name = "TEXTURDREHUNG"; value = texRotate ? "AN" : "AUS"; }
        else if (i == 8) { name = "MUSIK"; value = musicAlways ? "IMMER" : "NORMAL"; }  // ab 1.85
        else if (i == 9) { name = "LEISTUNGSANZEIGE"; value = showPerf ? "AN" : "AUS"; }  // ab 1.96
        else if (i == 10) { name = "LOD"; value = lodOn ? "AN" : "AUS"; }  // ab 1.99
        else if (i == 11) { name = "SPIELERNAME"; value = playerName.empty() ? "-" : playerName.c_str(); }  // ab 2.03
        else { name = "BLICK UMKEHREN"; value = invertLook ? "AN" : "AUS"; }
    }
    bool optToggleOn(int i) const {
        switch (i) {
            case 0: return showCoords; case 1: return true; case 2: return autoJump; case 3: return showFps;
            case 4: return showClock; case 5: return lowPerf; case 6: return texRotate; case 8: return musicAlways; case 9: return showPerf; case 10: return lodOn; case 11: return true; default: return invertLook;
        }
    }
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
    void drawOptions() {
        const OptGeo g = optGeo();
        drawBackArrow();
        const float tabPx = stablePx([&](std::vector<std::string>& o) { for (int t = 0; t < OPT_TABS; ++t) o.push_back(lang::tr(optTabName(t))); },
                                     g.tabW * 0.82f, std::floor(H * 0.0080f));
        for (int t = 0; t < OPT_TABS; ++t) {  // Reiter: gewählter grün, die anderen grau
            if (t == optTab) bevel(g.tabX[t], g.tabY, g.tabW, g.tabH, 0.20f, 0.50f, 0.24f, 1.f);
            else bevel(g.tabX[t], g.tabY, g.tabW, g.tabH, 0.36f, 0.36f, 0.39f, 1.f);
            drawTextShadowC(optTabName(t), g.tabX[t] + g.tabW * 0.5f, g.tabY + (g.tabH - 7 * tabPx) * 0.5f, tabPx, 1.f, 1.f, 1.f);
        }
        const float lp = stablePx([&](std::vector<std::string>& o) {  // größte Werte: längste Texte (in allen Rubriken gleich groß)
            for (int i = 0; i < OPT_SLIDERS; ++i) { const OptRange r = optRange(i); o.push_back(fmt1(r.fmt, unsigned(r.hi))); }
        }, g.w, std::floor(H * 0.0060f));
        const float lpS = g.k < 1.f ? std::max(1.f, std::floor(lp * g.k + 0.25f)) : lp;  // ab 1.85: engere Reihen, kleinere Schrift
        for (int i = 0; i < OPT_SLIDERS; ++i) {
            if (!g.sVis[i]) continue;
            const OptRange r = optRange(i);
            char buf[64];
            std::snprintf(buf, sizeof buf, lang::tr(r.fmt), *r.v);
            drawTextShadowC(buf, W * 0.5f, g.rowY[i], lpS, 1.f, 1.f, 1.f);
            float tx, tw, ty;
            optTrack(g, i, tx, tw, ty);
            const float f = optFrac(i);
            bevel(tx, ty + g.btn * 0.5f - g.trackH * 0.5f, tw, g.trackH, 0.12f, 0.12f, 0.13f, 1.f);
            rect(tx + 3, ty + g.btn * 0.5f - g.trackH * 0.5f + 3, (tw - 6) * f, g.trackH - 6, 0.55f, 0.55f, 0.60f, 1.f);
            const float kw = H * 0.035f * g.k;
            bevel(tx + tw * f - kw * 0.5f, ty, kw, g.btn, 0.62f, 0.62f, 0.66f, 1.f);  // Schieber
            const float bxm = g.x0, bxp = g.x0 + g.w - g.btn;
            bevel(bxm, ty, g.btn, g.btn, 0.42f, 0.42f, 0.45f, 1.f);
            bevel(bxp, ty, g.btn, g.btn, 0.42f, 0.42f, 0.45f, 1.f);
            const float c = g.btn * 0.5f, d = g.btn * 0.22f, th = g.btn * 0.09f;
            line(bxm + c - d, ty + c, bxm + c + d, ty + c, th, 1, 1, 1, 1.f);
            line(bxp + c - d, ty + c, bxp + c + d, ty + c, th, 1, 1, 1, 1.f);
            line(bxp + c, ty + c - d, bxp + c, ty + c + d, th, 1, 1, 1, 1.f);
        }
        const float togPx = stablePx([&](std::vector<std::string>& o) {  // alle Namen und alle möglichen Werte
            for (const char* s : {"KOORDINATEN", "SPRACHE", "AUTO-SPRINGEN", "FPS-ANZEIGE", "UHR", "LEISTUNGSMODUS", "TEXTURDREHUNG", "BLICK UMKEHREN", "LEISTUNGSANZEIGE", "LOD", "SPIELERNAME",
                                  "AN", "AUS", "DEUTSCH", "ENGLISCH", "MUSIK", "NORMAL", "IMMER"}) o.push_back(lang::tr(s));
        }, g.togW * 0.88f, std::floor(H * 0.0072f));
        for (int i = 0; i < OPT_TOGGLES; ++i) {  // Schalter (ab 1.97 alle grau)
            if (!g.tVis[i]) continue;
            const bool on = optToggleOn(i);
            const float togY = g.togYs[i];
            (void)on;  // ab 1.97 alle Schalter grau (vorher grün = an, Sprache blau); der Zustand steht in der unteren Zeile
            bevel(g.togX[i], togY, g.togW, g.togH, 0.42f, 0.42f, 0.45f, 1.f);
            const char *nm, *val;
            optToggleText(i, nm, val);
            const float tp = togPx, lineGap = tp * 3.f, top = togY + (g.togH - (14.f * tp + lineGap)) * 0.5f;
            drawTextShadowC(nm, g.togX[i] + g.togW * 0.5f, top, tp, 0.85f, 0.85f, 0.88f);
            drawTextShadowC(val, g.togX[i] + g.togW * 0.5f, top + 7.f * tp + lineGap, tp, 1.f, 1.f, 1.f);
        }
        if (kbOpen && kbFor == 3) {  // ab 2.03 Name im Mehrspieler
            rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f);
            drawTextShadowC("DEIN NAME IM MEHRSPIELER", W * 0.5f, H * 0.12f, std::max(2.f, std::floor(H * 0.0060f)), 1.f, 0.9f, 0.5f);
            drawKeyboard();
        }
    }
    void optionsTap(float x, float y) {
        if (kbOpen && kbFor == 3) { keyboardTap(x, y); return; }  // ab 2.03 Name im Mehrspieler
        const OptGeo g = optGeo();
        auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
        if (backArrowHit(x, y)) { leaveOptions(); return; }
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
                else if (i == 5) { lowPerf = !lowPerf; applyOptions(); world.markAllChunks(); }  // Blätter anders: alles neu bauen
                else if (i == 6) { texRotate = !texRotate; applyOptions(); world.markAllChunks(); }  // ab 1.67: Kacheln anders: alles neu bauen
                else if (i == 8) setMusicAlways(!musicAlways);  // ab 1.85
                else if (i == 9) showPerf = !showPerf;  // ab 1.96
                else if (i == 10) lodOn = !lodOn;  // ab 1.99 (umgestellt wird im nächsten Bild, siehe lodUpdate)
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
                const int dir = x < W * 0.5f ? -1 : 1;
                const OptRange r = optRange(i);
                *r.v = std::max(r.lo, std::min(r.hi, *r.v + r.step * dir));
                applyOptions();
                sfx.playFx(FX_CLICK, 0.6f);
                return;
            }
            if (in(tx - H * 0.02f, ty - H * 0.02f, tw + H * 0.04f, g.btn + H * 0.04f)) {  // Regler antippen/ziehen
                optDrag = i;
                setOptionFromX(i, x);
                return;
            }
        }
    }
    void openOptions() { optTab = 0; optDrag = -1; mode = Mode::OPTIONS; }
    bool optFromGame = false;  // ab 1.73: aus dem Inventar geöffnet -> Zurück führt ins Inventar
    void leaveOptions() {
        saveOptions();
        sfx.playFx(FX_CLICK, 0.6f);
        optDrag = -1;
        if (optFromGame) { optFromGame = false; mode = Mode::PLAY; return; }
        mode = Mode::MENU;
    }
    // ab 1.73: Handbuch oder Einstellungen über dem laufenden Spiel (aus dem Inventar geöffnet)
    bool gameOverlay() const { return (mode == Mode::HANDBOOK && hbFromGame) || (mode == Mode::OPTIONS && optFromGame); }

    void drawLoading() {
        const MenuGeo m = menuGeo();
        drawTitle(H * 0.12f, std::max(2.f, std::floor(m.titlePx * 0.8f)));
        char buf[64];
        if (travelLoad) std::snprintf(buf, sizeof buf, lang::tr("%s WIRD GELADEN"), lang::tr(travelLoad == 1 ? "SCHWEFELBRUCH" : "OBERWELT"));  // ab 1.85 Weltwechsel
        else std::snprintf(buf, sizeof buf, lang::tr(loadExisting ? "%s WIRD GELADEN" : "%s WIRD ERSTELLT"), worldName(curSlot).c_str());  // ab 1.68 mit Namen
        drawTextShadowC(buf, W * 0.5f, H * 0.42f, fitPx(buf, W * 0.9f, std::floor(H * 0.011f)), 1.f, 1.f, 1.f);
        std::snprintf(buf, sizeof buf, lang::tr("SEED: %u"), loadingSeed());
        if (loadingSeed() != 0u || loadStage != -2) drawTextShadowC(buf, W * 0.5f, H * 0.53f, fitPx(buf, W * 0.9f, std::floor(H * 0.0075f)), 0.80f, 0.80f, 0.83f);
        const float bw = std::min(W * 0.8f, H * 1.0f), bh = H * 0.055f, bx = (W - bw) * 0.5f, by = H * 0.65f, e = std::max(2.f, std::floor(H * 0.004f));
        const float pr = std::max(0.f, std::min(1.f, loadProgress()));
        bevel(bx, by, bw, bh, 0.12f, 0.12f, 0.13f, 1.f);
        rect(bx + 2 * e, by + 2 * e, (bw - 4 * e) * pr, bh - 4 * e, 0.30f, 0.62f, 0.32f, 1.f);  // ab 1.47 grün, mit Prozent und Stufe
        std::snprintf(buf, sizeof buf, lang::tr("%d PROZENT"), int(pr * 100.f + 0.5f));
        const float pp = std::floor(H * 0.0065f);
        drawTextShadowC(buf, W * 0.5f, by + (bh - 7 * pp) * 0.5f, pp, 1.f, 1.f, 1.f);
        const char* st = loadStageText();
        drawTextShadowC(st, W * 0.5f, by + bh + H * 0.035f, fitPx(st, W * 0.9f, std::floor(H * 0.0060f)), 0.75f, 0.75f, 0.78f);
    }

    void beginUi() {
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

    void renderMenuContent() {
        if (mode == Mode::LOADING) drawLoading(); else if (mode == Mode::OPTIONS) drawOptions(); else if (mode == Mode::STATS) drawStats(); else if (mode == Mode::CREATE) drawCreate();
        else if (mode == Mode::WORLDS) drawWorlds(); else if (mode == Mode::MULTI) drawMulti(); else if (mode == Mode::HANDBOOK) drawHandbook(); else if (mode == Mode::SKINS) drawSkins(); else drawMenu();
    }
    void renderMenu() {
        glViewport(insL, insB, W, H);  // ab 1.73 sicherer Bereich
        glClearColor(0.12f, 0.12f, 0.13f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        beginUi();
        drawStoneBackground();
        renderMenuContent();
        drawPadFocus();
        glDisableVertexAttribArray(0);
    }

    // ab 1.73: sichere Ränder (Systemleisten und Kameraausschnitt) über JNI abfragen; nur ab Android 15, vorher legt das System
    // das Fenster selbst neben die Leisten
    void queryInsets() {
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
    // ab 1.47: "Spiel verlassen" schließt die App ganz (nicht nur in den Hintergrund): speichern,
    // Aufgabe aus der Liste der letzten Apps entfernen (finishAndRemoveTask), dann den Prozess beenden.
    bool quitRequested = false;
    void quitApp() {
        saveGame(true);
        saveOptions();
        quitRequested = true;
        JNIEnv* env = nullptr;
        JavaVM* vm = app->activity->vm;
        bool done = false;
        if (vm && vm->AttachCurrentThread(&env, nullptr) == 0 && env) {
            jclass cls = env->GetObjectClass(app->activity->clazz);
            jmethodID m = cls ? env->GetMethodID(cls, "finishAndRemoveTask", "()V") : nullptr;
            if (env->ExceptionCheck()) { env->ExceptionClear(); m = nullptr; }
            if (m) {
                env->CallVoidMethod(app->activity->clazz, m);
                if (env->ExceptionCheck()) env->ExceptionClear(); else done = true;
            }
            if (cls) env->DeleteLocalRef(cls);
            vm->DetachCurrentThread();
        }
        if (!done) ANativeActivity_finish(app->activity);
    }

    // ----- Neue Welt erstellen bzw. Einstellungen einer Welt (Zahnrad) -----
    // ab 1.47 zwei Spalten: links alle Rohstoffe / unsterblich / Inventar behalten, rechts Schwierigkeit / Start-Biom / Seed.
    // Start-Biom und Seed gibt es nur beim Erstellen; der Seed wird über einen Ziffernblock eingegeben (leer = zufällig).
    static constexpr int CREATE_ROWS = 5, NUM_START_BIOMES = 8;  // ab 1.70 vierte Zeile: Noclip, X-Ray; ab 1.71 fünfte: Tag/Nacht (eine breite Zelle)  // Start-Biom: zufällig + 7 Biome
    static int startBiomeId(int i) {
        static const int ID[NUM_START_BIOMES] = {-1, int(wgen::FOREST), int(wgen::SAVANNA), int(wgen::DESERT), int(wgen::RUBY_FOREST),
                                                 int(wgen::AZURE_FOREST), int(wgen::RUST_WOOD), int(wgen::TUNDRA)};  // ab 1.89 Rosthain statt Ascheöde
        return ID[std::max(0, std::min(NUM_START_BIOMES - 1, i))];
    }
    static const char* startBiomeName(int id) {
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
    std::string seedText;      // eingegebener Seed (nur Ziffern), leer = zufällig
    bool seedPad = false;      // Ziffernblock für den Seed ist offen
    uint32_t createSeedShown = 0;  // Seed der vorhandenen Welt (Zahnrad), nur zur Anzeige
    struct CreateGeo { float x, w, colW, colX[2], h, rowY[CREATE_ROWS], btnY, btnW, createX, nameY; };
    CreateGeo createGeo() const {  // ab 1.68 mit Namensfeld oben; ZURÜCK ist der Pfeil oben links
        CreateGeo g;
        g.w = std::min(W * 0.92f, H * 1.75f); g.x = (W - g.w) * 0.5f; g.h = H * 0.072f;  // ab 1.97 ohne Hinweise darunter: etwas höher, enger gesetzt
        const float gap = H * 0.04f;
        g.colW = (g.w - gap) * 0.5f; g.colX[0] = g.x; g.colX[1] = g.x + g.colW + gap;
        g.nameY = H * 0.228f;
        for (int r = 0; r < CREATE_ROWS; ++r) g.rowY[r] = H * (0.33f + 0.095f * float(r));
        g.btnW = H * 0.50f; g.btnY = H * 0.885f;
        g.createX = (W - g.btnW) * 0.5f;
        return g;
    }
    // Feld (Spalte c, Zeile r): Text auf dem Knopf, an/aus und ob es antippbar ist (ab 1.97 ohne Hinweis darunter)
    void createCell(int c, int r, char* buf, size_t n, bool& on, bool& enabled) const {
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
    void drawCreate() {
        const MenuGeo m = menuGeo();
        drawTitle(H * 0.055f, std::max(2.f, std::floor(m.titlePx * 0.65f)));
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
        }, g.colW * 0.88f, std::floor(H * 0.0072f));
        if (createExisting) std::snprintf(buf, sizeof buf, lang::tr("WELT %d: EINSTELLUNGEN"), createSlot + 1);
        else std::snprintf(buf, sizeof buf, lang::tr("NEUE WELT %d"), createSlot + 1);
        drawTextShadowC(buf, W * 0.5f, H * 0.165f, fitPx(buf, g.w * 0.7f, std::floor(H * 0.0075f)), 1.f, 1.f, 1.f);
        drawBackArrow();  // ab 1.68
        {   // ab 1.68: Name der Welt (Antippen öffnet die Tastatur; leer = "WELT n")
            bevel(g.x, g.nameY, g.w, g.h, 0.10f, 0.10f, 0.11f, 1.f);
            std::string nm = newCfg.name;
            const bool dflt = nm.empty();
            if (dflt) { char d[32]; std::snprintf(d, sizeof d, lang::tr("WELT %d"), createSlot + 1); nm = d; }
            std::string label = std::string(lang::tr("NAME")) + ": " + nm;
            const float np = fitPx(label.c_str(), g.w * 0.9f, std::floor(H * 0.0072f));
            const float nc = dflt ? 0.62f : 1.f;
            drawTextShadowC(label.c_str(), W * 0.5f, g.nameY + (g.h - 7 * np) * 0.5f, np, nc, nc, nc);
        }
        for (int c = 0; c < 2; ++c)
            for (int r = 0; r < CREATE_ROWS; ++r) {
                bool on = false, en = true;
                createCell(c, r, buf, sizeof buf, on, en);  // ab 1.72: Zeile 5 = Tag/Nacht und Wetter nebeneinander
                const float x = g.colX[c], y = g.rowY[r], cw = g.colW;
                // ab 1.97 alle Knöpfe grau, egal was gewählt ist (vorher grün für an und blau für Auswahlknöpfe), und ohne Hinweis
                // darunter; nicht änderbare (Start-Biom und Seed einer bestehenden Welt) dunkler mit blasserer Schrift
                (void)on;
                if (!en) bevel(x, y, cw, g.h, 0.28f, 0.28f, 0.30f, 1.f);
                else bevel(x, y, cw, g.h, 0.42f, 0.42f, 0.45f, 1.f);
                const float lp = cellPx;
                const float col = en ? 1.f : 0.72f;
                drawTextShadowC(buf, x + cw * 0.5f, y + (g.h - 7 * lp) * 0.5f, lp, col, col, col);
            }
        const char* ok = createExisting ? "SPEICHERN" : "ERSTELLEN";
        bevel(g.createX, g.btnY, g.btnW, H * 0.085f, 0.42f, 0.42f, 0.45f, 1.f);  // ab 1.97 grau wie alle Knöpfe (vorher grün)
        const float bp = std::min(fitPx("SPEICHERN", g.btnW * 0.8f, std::floor(H * 0.0080f)), fitPx("ERSTELLEN", g.btnW * 0.8f, std::floor(H * 0.0080f)));
        drawTextShadowC(ok, g.createX + g.btnW * 0.5f, g.btnY + (H * 0.085f - 7 * bp) * 0.5f, bp, 1.f, 1.f, 1.f);
        if (seedPad) drawSeedPad();
        if (kbOpen) { rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f); drawKeyboard(); }  // ab 1.68 Name eingeben
    }
    void createTap(float x, float y) {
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
    void openCreate(int slot, bool existing) {
        createSlot = slot; createExisting = existing; armedSlot = -1; seedPad = false; seedText.clear(); kbOpen = false;
        if (existing) { newCfg = readWorldCfg(slot); createSeedShown = slotInfo[slot].seed; }
        else { newCfg = WorldCfg(); newCfg.keep = legacyKeepInv; createSeedShown = 0; }
        mode = Mode::CREATE;
    }

    // Ziffernblock für den Seed: 1-9, LEEREN, 0, Löschen (<); OK schließt. Höchstens 10 Ziffern bis 4294967295.
    struct SeedPadGeo { float x, y, w, h, fieldY, fieldH, keyW, keyH, gap, keysY, okX, okY, okW, okH; };
    SeedPadGeo seedPadGeo() const {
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
    void seedKeyRect(const SeedPadGeo& s, int k, float& x, float& y) const {  // k = 0..11 (Zeilen 1-2-3, 4-5-6, 7-8-9, LEEREN-0-<)
        x = s.x + s.gap + float(k % 3) * (s.keyW + s.gap);
        y = s.keysY + float(k / 3) * (s.keyH + s.gap);
    }
    static const char* seedKeyLabel(int k) {
        static const char* L[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "LEEREN", "0", "<"};
        return L[k];
    }
    void drawSeedPad() {
        rect(0, 0, float(W), float(H), 0.f, 0.f, 0.f, 0.55f);
        const SeedPadGeo s = seedPadGeo();
        bevel(s.x, s.y, s.w, s.h, 0.30f, 0.30f, 0.33f, 1.f);
        const char* title = "SEED EINGEBEN";
        const float tp = fitPx(title, s.w * 0.8f, std::floor(H * 0.0060f));
        drawTextShadowC(title, W * 0.5f, s.y + (H * 0.065f - 7 * tp) * 0.5f, tp, 1.f, 1.f, 1.f);
        bevel(s.x + s.gap, s.fieldY, s.w - 2.f * s.gap, s.fieldH, 0.10f, 0.10f, 0.11f, 1.f);
        const bool empty = seedText.empty();
        const char* ft = empty ? "ZUFAELLIG" : seedText.c_str();
        const float fp = fitPx(ft, s.w * 0.8f, std::floor(H * 0.0085f));
        const float fc = empty ? 0.55f : 1.f;
        drawTextShadowC(ft, W * 0.5f, s.fieldY + (s.fieldH - 7 * fp) * 0.5f, fp, fc, fc, fc);
        for (int k = 0; k < 12; ++k) {
            float x, y;
            seedKeyRect(s, k, x, y);
            bevel(x, y, s.keyW, s.keyH, k >= 9 && k != 10 ? 0.36f : 0.46f, k >= 9 && k != 10 ? 0.36f : 0.46f, k >= 9 && k != 10 ? 0.40f : 0.50f, 1.f);
            const char* l = seedKeyLabel(k);
            const float lp = fitPx(l, s.keyW * 0.8f, std::floor(H * 0.0080f));
            drawTextShadowC(l, x + s.keyW * 0.5f, y + (s.keyH - 7 * lp) * 0.5f, lp, 1.f, 1.f, 1.f);
        }
        bevel(s.okX, s.okY, s.okW, s.okH, 0.20f, 0.50f, 0.24f, 1.f);
        const float op = fitPx("OK", s.okW * 0.8f, std::floor(H * 0.0080f));
        drawTextShadowC("OK", W * 0.5f, s.okY + (s.okH - 7 * op) * 0.5f, op, 1.f, 1.f, 1.f);
    }
    void seedPadTap(float x, float y) {
        const SeedPadGeo s = seedPadGeo();
        auto in = [&](float rx, float ry, float rw, float rh) { return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh; };
        if (in(s.okX, s.okY, s.okW, s.okH)) { closeSeedPad(); return; }
        for (int k = 0; k < 12; ++k) {
            float kx, ky;
            seedKeyRect(s, k, kx, ky);
            if (!in(kx, ky, s.keyW, s.keyH)) continue;
            if (k == 9) seedText.clear();
            else if (k == 11) { if (!seedText.empty()) seedText.pop_back(); }
            else {
                const char d = k == 10 ? '0' : char('1' + k);
                if (!(seedText.empty() && d == '0')) {  // keine führende Null
                    const std::string next = seedText + d;
                    if (next.size() <= 10 && std::stoull(next) <= 4294967295ull) seedText = next;
                }
            }
            sfx.playFx(FX_CLICK, 0.5f);
            return;
        }
    }
    void closeSeedPad() { seedPad = false; pad.fsel = -1; sfx.playFx(FX_CLICK, 0.6f); }

    // "MENU"-Knopf im Inventar-Bildschirm (oben links neben dem Lautsprecher)
    void menuBtnRect(float& x, float& y, float& w, float& h) const {
        w = H * 0.22f * hudK(); h = bagR() * 2.f; x = H * 0.03f * hudK(); y = bagY() - bagR();  // ab 1.92 auch die Breite mit der Größe der Anzeige
    }
    void drawMenuButton() {
        float x, y, w, h;
        menuBtnRect(x, y, w, h);
        panelBox(x, y, w, h);
        const float px = fitPx("MENU", w * 0.8f, std::max(1.f, std::floor(H * 0.0075f * hudK())));  // ab 1.92 Schrift mit der Größe der Anzeige
        drawTextShadowC("MENU", x + w * 0.5f, y + (h - 7 * px) * 0.5f, px, 1.f, 1.f, 1.f);
    }

    // ---------- Karte (ab 1.56) ----------
    // Erkundete Chunks (alle, die einmal im Sichtkreis berechnet wurden) von oben, Norden oben, nicht gedreht. Verschieben mit
    // einem Finger, Zoomen mit zwei Fingern oder +/-. Spieler (Pfeil in Blickrichtung) und Startpunkt sind markiert.
    wmap::WorldMap worldMap;
    wmap::Colors mapColors;
    bool mapOpen = false;
    // ab 1.66: Karte nur bei Bedarf aktualisieren. Neu gebaute Chunks werden gesammelt; eingetragen werden sie bei offener
    // Karte alle sofort, sonst nur zwei je Bild (und alle vor dem Speichern), statt bei jedem Hochladen 256 Spalten abzusuchen.
    std::unordered_set<int64_t> mapPending;
    void flushMap(size_t budget) {
        for (auto it = mapPending.begin(); it != mapPending.end() && budget > 0; --budget) {
            const int cx = int(*it >> 32), cz = int(int32_t(uint32_t(*it & 0xFFFFFFFFu)));
            if (const Chunk* mc = world.find(cx, cz)) worldMap.record(*mc);
            it = mapPending.erase(it);
        }
    }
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
    void mapBtnRect(float& x, float& y, float& w, float& h) const {
        menuBtnRect(x, y, w, h);
        y += h + H * 0.025f * hudK();  // unter dem MENU-Knopf
    }
    void mapRect(float& x, float& y, float& w, float& h) const {  // etwa so groß wie das Inventar
        w = std::min(W * 0.70f, H * 1.40f); h = H * 0.66f;
        x = W * 0.5f - w * 0.5f; y = H * 0.5f - h * 0.5f + H * 0.03f;
    }
    float mapScreenZoom() const { return mapZoom * float(H) / 720.f; }  // Bildschirmpunkte je Block
    // Knöpfe auf der Karte: 0 zurück (oben links), 1 plus, 2 minus, 3 zum Spieler (rechts unten)
    void mapButton(int i, float& cx, float& cy, float& r) const {
        float x, y, w, h;
        mapRect(x, y, w, h);
        r = H * 0.045f;
        if (i == 0) { cx = x + r * 1.3f; cy = y + r * 1.3f; return; }
        if (i == 4) { cx = x + r * 1.3f; cy = y + h - r * 1.3f; return; }  // ab 1.67: Wegpunkt setzen (unten links)
        if (i == 5) { cx = x + w - r * 1.3f; cy = y + r * 1.3f; return; }  // ab 2.04: Mitspieler ein/aus (oben rechts, nur im Mehrspieler)
        cx = x + w - r * 1.3f;
        cy = y + h - r * 1.3f - float(3 - i) * r * 2.4f;
    }
    void openMap() {
        inv.closeHeld();
        mapOpen = true;
        mapCX = pos.x; mapCZ = pos.z;
        wpEdit = -1; kbOpen = false;  // ab 1.67
    }
    // ab 2.04: im Mehrspieler alle Spieler auf der Karte (Punkt in eigener Farbe mit Namen); abschaltbar, gespeichert in options.cfg
    bool mapShowPlayers = true;
    int mapButtons() const { return mpActive() ? 6 : 5; }
    static void mpPlayerColor(int id, float& r, float& g, float& b) {
        static const float C[8][3] = {{1.f, 0.85f, 0.25f}, {0.35f, 0.80f, 1.f}, {1.f, 0.45f, 0.45f}, {0.55f, 1.f, 0.45f},
                                      {0.85f, 0.55f, 1.f}, {1.f, 0.65f, 0.25f}, {0.35f, 1.f, 0.85f}, {1.f, 0.55f, 0.85f}};
        const float* c = C[id & 7];
        r = c[0]; g = c[1]; b = c[2];
    }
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
    void mapTouchDown(Touch& t, float x, float y) {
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
    void mapTouchMove(Touch& t, float x, float y) {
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
    void drawMapButton() {
        float x, y, w, h;
        mapBtnRect(x, y, w, h);
        panelBox(x, y, w, h);
        const float px = fitPx("KARTE", w * 0.8f, std::max(1.f, std::floor(H * 0.0075f * hudK())));
        drawTextShadowC("KARTE", x + w * 0.5f, y + (h - 7 * px) * 0.5f, px, 1.f, 1.f, 1.f);
    }
    // Kartenbild neu berechnen, wenn sich Ausschnitt, Zoom oder erkundete Chunks geändert haben
    void updateMapTexture(int tw, int th, float texZoom) {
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
    void drawMap() {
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
                drawTextShadowC(lb, sx, sy + ms * 1.4f, lp, 1.f, 1.f, 1.f);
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
            const float wr = 0.95f, wg = 0.95f, wb = 0.97f;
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
                circle(cx, cy, s * 0.20f - th, 0.11f, 0.11f, 0.14f, 1.f);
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
        drawTextShadowC(lang::tr("KARTE"), x + w * 0.5f, y - p - 7 * hp - H * 0.018f, hp, 0.95f, 0.95f, 0.97f);
        const char* hint = lang::tr("ZIEHEN: VERSCHIEBEN  -  ZWEI FINGER ODER +/-: ZOOM");
        const float sp = fitPx(hint, w * 0.9f, std::max(1.f, std::floor(H * 0.0036f)));
        drawTextShadowC(hint, x + w * 0.5f, y + h + p + H * 0.012f, sp, 0.78f, 0.78f, 0.82f);
        if (wpEdit >= 0 && wpEdit < int(waypoints.size())) drawWpPopup();  // ab 1.67: über allem anderen
        if (kbOpen) drawKeyboard();
    }

    // ----- Rezeptbuch (Bildschirm 4): alle Rezepte, Zutaten ansehen, per Knopfdruck ins Gitter legen -----
    static constexpr int BOOK_COLS = 9, BOOK_ROWS = 4, BOOK_PER = BOOK_COLS * BOOK_ROWS;  // ab 1.52 neun Spalten: je Werkzeugart Holz -> Azurit in einer Zeile
    // ab 1.73 Rubriken über der Liste: alles, Werkzeuge und Rüstung, Blöcke, Möbel, Sonstiges
    static constexpr int BOOK_CATS = 5;
    static const char* bookCatName(int c) { static const char* N[BOOK_CATS] = {"ALLES", "AUSRUESTUNG", "BLOECKE", "MOEBEL", "SONSTIGES"}; return N[c]; }  // ab 1.85 Ausrüstung statt Werkzeuge
    int bookCat = 0;
    static int recipeCat(const Recipe& rc) {
        const uint8_t t = rc.out;
        ToolInfo ti; SwordInfo si; ArmorInfo ai;
        if (toolInfo(t, ti) || swordInfo(t, si) || armorInfo(t, ai) || t == FISHING_ROD || t == SLINGSHOT || isWand(t)) return 1;
        if (t == BACKPACK || isAccessory(Stack{t, 1, rc.outDmg})) return 1;  // ab 1.98 Ketten, Accessoires und Rucksack unter AUSRÜSTUNG
        if (t == FURNITURE) return 3;
        if (t == PLASTIC) return plasticForm(rc.outDmg) == PF_GRANULATE ? 4 : 2;
        if (isBlockType(t) || t == STONE_BRICKS_ITEM || t == SNOW_BRICKS_ITEM || t == POLYMERIZER_ITEM || t == WOOD_DOOR || (t == XITEM && xitemBlock(rc.outDmg) != AIR)) return 2;
        return 4;
    }
    // ab 1.73: Kunststoff-Rezepte einer Farbe zeigt die Liste "alle" nur, wenn man Kunststoff dieser Farbe hat (weiß immer)
    bool ownsGranulate() const {
        for (const Stack& q : inv.slots) if (!q.empty() && q.type == PLASTIC && plasticForm(q.dmg) == PF_GRANULATE) return true;
        for (const Stack* q : inv.ext) if (q && !q->empty() && q->type == PLASTIC && plasticForm(q->dmg) == PF_GRANULATE) return true;
        return false;
    }
    bool ownsPlasticColor(int c) const {
        for (const Stack& q : inv.slots) if (!q.empty() && q.type == PLASTIC && plasticColor(q.dmg) == c) return true;
        for (const Stack* q : inv.ext) if (q && !q->empty() && q->type == PLASTIC && plasticColor(q->dmg) == c) return true;
        return false;
    }
    struct BookGeo { float s, g, step, x0, top, gridW, detX, navY, ns, backX, prevX, nextX, filtX, fillX, fillW, arrW, tabY, tabH, tabW, tabX[BOOK_CATS]; };
    BookGeo bookGeo() const {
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
    // Rezeptbuch: im Gottmodus "alle Rohstoffe" ein Katalog aller Blöcke und Items (ohne Zutaten), sonst die echten Rezepte
    const std::vector<Recipe>& bookRecipes() const { return godCraft ? creativeRecipes() : recipes(); }
    // ab 1.93: Rezepte schalten sich frei. Ein Rezept steht im Rezeptbuch, sobald man eine seiner Zutaten einmal im Inventar hatte
    // (aufgehoben, hergestellt, aus Truhe oder Ofen genommen). Welten aus älteren Versionen zeigen weiter alle Rezepte.
    std::vector<uint8_t> knownIng = std::vector<uint8_t>(1024, 0);  // je ingKey: schon einmal gehabt
    bool recipesAll = true;   // alles frei (Welten vor 1.93)
    float recipeScanT = 0.f;
    bool recipeKnown(const Recipe& r) const {
        if (recipesAll || godCraft) return true;
        for (const Ing& i : r.ing) { const int k = ingKey(i.t, i.d); if (k >= 0 && k < int(knownIng.size()) && knownIng[size_t(k)]) return true; }
        return false;
    }
    void resetRecipeKnowledge(bool all) { recipesAll = all; std::fill(knownIng.begin(), knownIng.end(), uint8_t(0)); }
    // neue Zutaten im Inventar eintragen; liefert die Zahl der dadurch neu sichtbaren Rezepte (je Ergebnis einmal) und zeigt den Hinweis
    int scanRecipeUnlocks() {
        if (recipesAll || godCraft) return 0;
        std::vector<int> fresh;
        auto mark = [&](int k) {
            if (k < 0 || k >= int(knownIng.size()) || knownIng[size_t(k)]) return;
            knownIng[size_t(k)] = 1; fresh.push_back(k);
        };
        auto see = [&](const Stack& s) {
            if (s.empty()) return;
            mark(ingKey(s.type, s.dmg));
            // ab 1.96: jede Bretter- bzw. Stammart schaltet auch die allgemeinen Holzrezepte frei (Werkbank, Truhe, Stöcke, Werkzeuge
            // usw. verlangen "Bretter" und nehmen beim Herstellen jede Holzart); vorher ging das nur mit Eichenholz
            if (isPlanks(s.type)) mark(ingKey(PLANKS, 0));
            if (isLog(s.type)) mark(ingKey(WOOD, 0));
        };
        for (const Stack& s : inv.slots) see(s);
        for (const Stack& s : inv.bag) see(s);
        for (const Stack& s : inv.armor) see(s);
        see(inv.offhand); see(inv.held); see(inv.backpack);
        for (const auto& a : inv.acc) see(a);  // ab 1.95
        if (fresh.empty()) return 0;
        needsSave = true;
        std::vector<std::pair<uint8_t, uint16_t>> outs;
        for (const Recipe& r : recipes()) {
            bool hasFresh = false, hadOld = false;
            for (const Ing& i : r.ing) {
                const int k = ingKey(i.t, i.d);
                if (std::find(fresh.begin(), fresh.end(), k) != fresh.end()) hasFresh = true;
                else if (k >= 0 && k < int(knownIng.size()) && knownIng[size_t(k)]) hadOld = true;
            }
            if (!hasFresh || hadOld) continue;
            const std::pair<uint8_t, uint16_t> o{r.out, r.outDmg};
            if (std::find(outs.begin(), outs.end(), o) == outs.end()) outs.push_back(o);
        }
        return int(outs.size());  // ab 1.96 ohne Hinweis auf dem Bildschirm (entfernt)
    }
    void serializeRecipeKnowledge(std::vector<uint8_t>& d) const {
        d.push_back(uint8_t(recipesAll ? 1 : 0));
        std::vector<uint16_t> ks;
        for (size_t k = 0; k < knownIng.size(); ++k) if (knownIng[k]) ks.push_back(uint16_t(k));
        putU32(d, uint32_t(ks.size()));
        for (uint16_t k : ks) { d.push_back(uint8_t(k & 255)); d.push_back(uint8_t(k >> 8)); }
    }
    void deserializeRecipeKnowledge(const uint8_t*& p, const uint8_t* e) {
        if (p >= e) return;
        const bool all = *p++ != 0;
        uint32_t n;
        if (!getU32(p, e, n) || n > 1024 || uint32_t(e - p) < n * 2) return;
        resetRecipeKnowledge(all);
        for (uint32_t i = 0; i < n; ++i) { const int k = p[0] | (p[1] << 8); p += 2; if (k < int(knownIng.size())) knownIng[size_t(k)] = 1; }
    }
    bool bookCan(const Recipe& rc, int sets = 1) const { return godCraft ? true : inv.canCraft(rc, sets); }
    int bookMax(const Recipe& rc) const { return godCraft ? std::max(1, stackMax(rc.out, rc.outDmg) / int(rc.n)) : inv.maxSets(rc); }
    bool bookCraft(const Recipe& rc, int sets) {
        if (!godCraft) { const bool ok = inv.craftDirect(rc, sets); if (ok) stats.crafted += int(rc.n) * sets; return ok; }  // ab 1.74 zählt die Statistik wieder
        const Stack st{rc.out, uint8_t(rc.n * sets), rc.outDmg};
        if (!inv.canFit(st)) return false;  // Inventar voll
        inv.addStack(st);
        return true;
    }
    int craftableCount() const {
        int n = 0;
        for (const Recipe& rc : bookRecipes()) if (bookCan(rc)) ++n;
        return n;
    }
    // Rezepte, die das Buch zeigt: nur baubare (mit den Sachen im Inventar und dem Gitter dieses Bildschirms) oder alle
    // ab 1.48 neu geordnet, nach Art statt nach Material: jede Gruppe beginnt (bei "alle Rezepte") in einer neuen Zeile.
    // Grundlagen, Bauen, Gesteine, dann (ab 1.58 nach Material) Werkzeuge, Schwerter und Rüstung aus Holz, Stein, Eisen, Diamant,
    // Feueropal, Glasit, Frostium, Rubin, Azurit, Schatten; Besonderes; im Katalog danach Blöcke, Rohstoffe und Essen.
    // Ab 1.54 ohne Lücken zwischen den Gruppen (die Liste kann trotzdem -1 enthalten; die Zeichenroutinen überspringen sie).
    // ab 1.95 Suche im Rezeptbuch: zeigt nur Rezepte, deren Ergebnis den Suchtext im Namen trägt (deutsch oder englisch)
    std::string bookSearch;
    void setBookSearch(const std::string& s) {
        std::string t = s;
        while (!t.empty() && t.back() == ' ') t.pop_back();
        if (t != bookSearch) { bookSearch = t; bookPage = 0; bookSel = -1; }
    }
    static std::string upperAscii(std::string s) { for (char& c : s) c = char(std::toupper((unsigned char)c)); return s; }
    bool bookSearchHit(const Recipe& r) const {
        if (bookSearch.empty()) return true;
        const char* de = stackName(Stack{r.out, 1, r.outDmg});
        const std::string q = upperAscii(bookSearch);
        return upperAscii(de).find(q) != std::string::npos || upperAscii(lang::trTo(de, lang::EN)).find(q) != std::string::npos;
    }
    // ab 1.96: Ergebnis zwischengespeichert (wird mehrmals je Bild gebraucht: Seitenzahl, Zeichnen, Tippen). Neu berechnet, wenn
    // sich Suche, Rubrik, Filter, Station, Freischaltungen, Lieblingsrezepte oder der Inhalt von Inventar und Truhen ändern.
    struct BookCache { uint64_t key = 0; bool valid = false; std::vector<int> list; };
    mutable BookCache bookCache;
    uint64_t bookListKey() const {
        uint64_t h = 1469598103934665603ULL;
        auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
        for (char c : bookSearch) mix(uint8_t(c));
        mix(0xFF); mix(uint64_t(bookCat)); mix(bookOnlyCraftable); mix(godCraft); mix(recipesAll); mix(uint64_t(inv.anvilStation)); mix(inv.atTable);
        for (size_t i = 0; i < knownIng.size(); ++i) if (knownIng[i]) mix(i);
        mix(0xFE);
        for (const auto& f : bookFavs) mix(uint64_t(f));
        auto st = [&](const Stack& s) { mix(uint64_t(s.type) | uint64_t(s.count) << 8 | uint64_t(s.dmg) << 16); };
        for (const Stack& s : inv.slots) st(s);
        for (const Stack& s : inv.bag) st(s);
        st(inv.offhand); st(inv.backpack);
        for (const Stack* s : inv.ext) if (s) st(*s);
        mix(uint64_t(inv.ext.size()));
        return h;
    }
    std::vector<int> bookList() const {
        const uint64_t key = bookListKey();
        if (bookCache.valid && bookCache.key == key) return bookCache.list;
        bookCache.list = bookListCompute();
        bookCache.key = key; bookCache.valid = true;
        return bookCache.list;
    }
    std::vector<int> bookListCompute() const {
        std::vector<int> v;
        const auto& R = bookRecipes();
        for (int i = 0; i < int(R.size()); ++i) {
            if (!bookSearchHit(R[i])) continue;  // ab 1.95 Suche
            if (!godCraft && inv.anvilStation != anvilItem(R[i].out)) continue;  // ab 1.71: am Amboss nur seine Rezepte; ab 1.72 an Werkbank und im Inventar keine Amboss-Rezepte mehr
            if (bookCat != 0 && recipeCat(R[i]) != bookCat) continue;  // ab 1.73 Rubrik
            if (!recipeKnown(R[i])) continue;  // ab 1.93: noch nicht freigeschaltet
            if (!godCraft && !bookOnlyCraftable && R[i].pcolor > 0 && !ownsPlasticColor(R[i].pcolor) &&  // ab 1.73 Kunststoff fremder Farben
                !(R[i].out == PLASTIC && plasticForm(R[i].outDmg) == PF_GRANULATE && ownsGranulate())) continue;  // Färben zeigt jede Farbe, sobald Granulat da ist
            if (!bookOnlyCraftable || !bookSearch.empty() || bookCan(R[i])) v.push_back(i);  // ab 1.95: die Suche zeigt auch, was noch nicht baubar ist
        }
        {   // ab 1.48: jedes Ergebnis nur einmal (z.B. Bretter aus Holz oder Palmenstamm): bevorzugt das Rezept, das gerade baubar ist
            std::vector<int> u;
            for (int i : v) {
                auto it = std::find_if(u.begin(), u.end(), [&](int j) { return R[j].out == R[i].out && R[j].n == R[i].n && R[j].outDmg == R[i].outDmg; });  // ab 1.69 mit dmg (Möbel)
                if (it == u.end()) u.push_back(i);
                else if (!bookCan(R[*it]) && bookCan(R[i])) *it = i;
            }
            v.swap(u);
        }
        std::stable_sort(v.begin(), v.end(), [&](int a, int b) {
            const bool fa = isFav(R[a]), fb = isFav(R[b]);  // ab 1.74 Lieblingsrezepte zuerst
            if (fa != fb) return fa;
            const int ka = bookSortKey(R[a].out, R[a].outDmg), kb = bookSortKey(R[b].out, R[b].outDmg);  // ab 1.75 nach Typen
            return ka != kb ? ka < kb : (R[a].out == R[b].out && R[a].outDmg < R[b].outDmg);
        });
        return v;  // ab 1.54: alle Gruppen dicht hintereinander (sortiert, aber ohne Lücken: weniger Seiten)
    }
    // ab 1.75: Reihenfolge nach Typen. Erst die Art (z. B. alle Spitzhacken, alle Treppen, alle Stühle), darin das Material
    // (Holz, Stein, Eisen, Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit, Voltarit, Schatten) bzw. Holzart und Farbe.
    static int toolMat(uint8_t t) {
        static const uint8_t SW[11] = {WOOD_SWORD, STONE_SWORD, IRON_SWORD, DIAMOND_SWORD, FIRE_OPAL_SWORD, GLASIT_SWORD, FROSTIUM_SWORD, RUBY_SWORD, AZURITE_SWORD, VOLTARITE_SWORD, SHADOW_SWORD};
        for (int i = 0; i < 11; ++i) if (SW[i] == t) return i;
        if (isVoltariteTool(t)) return 9;
        if (t >= GLASIT_PICK && t <= GLASIT_SHOVEL) return 5;
        if (t >= FROSTIUM_PICK && t <= FROSTIUM_SHOVEL) return 6;
        if (t >= RUBY_PICK && t <= RUBY_SHOVEL) return 7;
        if (t >= AZURITE_PICK && t <= AZURITE_SHOVEL) return 8;
        if (t >= SHADOW_PICK && t <= SHADOW_SHOVEL) return 10;
        ToolInfo ti; if (toolInfo(t, ti)) return ti.tier;
        ArmorInfo ai;
        if (armorInfo(t, ai)) { static const int M[9] = {2, 3, 4, 5, 6, 10, 7, 8, 9}; return M[ai.tier]; }
        return 0;
    }
    static int bookSortKey(uint8_t t, uint16_t d = 0) {
        auto idx = [](uint8_t v, std::initializer_list<uint8_t> l) { int i = 0; for (uint8_t x : l) { if (x == v) return i; ++i; } return -1; };
        int k;
        // Kunststoff und Buntglas: nach Form (Granulat, Block, Treppe, Stufe, Lampe, Buntglas, Scheibe), darin nach Farbe
        if (t == PLASTIC) {
            static const int FORM[PF_FORMS] = {0, 1, 3, 2, 4, 6, 9, 5};  // Granulat, Block, Stufe, Treppe, Lampe, Scheibe, (alt), Buntglas
            const int f = plasticForm(d);
            return (f == PF_GRANULATE ? 900000 : 400000) + FORM[f] * 100 + plasticColor(d);
        }
        if (t == FURNITURE) {  // je Möbelart: alle Holzarten, dann alle Kunststofffarben; der Sägetisch zuerst
            const int kind = furnDmgKind(d);
            if (kind == FK_SAWTABLE) return 500000;
            int row = 0; for (int i = 0; i < FURN_KINDS; ++i) if (saw::ORDER[i] == kind) row = i;
            return 500100 + row * 100 + (furnDmgIsPlastic(d) ? 20 + (d & 15) : furnDmgWood(d));
        }
        if ((k = idx(t, {STICK, TORCH, PHANTOM_TORCH, CRAFTING_TABLE, FURNACE, CHEST, PHANTOM_CHEST, RECYCLER, POLYMERIZER_ITEM, ANVIL, RESPAWN_CORE,
                         EMPTY_BUCKET, WATER_BUCKET, LAVA_BUCKET, OIL_BUCKET})) >= 0) return 100000 + k * 10;  // Grundlagen und Arbeitsplätze (ab 1.82 mit Lücken)
        // Natur (Katalog): Böden, Sand und Gestein, Erze, Stämme, Laub, Setzlinge, Pflanzen
        if ((k = idx(t, {GRASS, RUBY_GRASS, AZURE_GRASS, YELLOW_GRASS, DIRT, SNOW, SAND, GRAVEL, SANDSTONE, STONE, COBBLE,
                         SERPENTINITE, GNEISS, FLUORITE, RHYOLITE, LIMONITE, BLUESCHIST})) >= 0) return 200000 + 2 * k;  // ab 1.87 ohne Grundgestein (23 ist der Schwefelstab); ab 1.90 Abstand 2
        if (t == MARBLE) return 200021;  // ab 1.82 Salz: hinter dem Basalt
        if ((k = idx(t, {COAL_ORE, IRON_ORE, GOLD_ORE, DIAMOND_ORE, FIRE_OPAL_ORE, GLASIT_ORE, FROSTIUM_ORE, RUBY_ORE, AZURITE_ORE})) >= 0) return 201000 + k;
        if ((k = idx(t, {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG})) >= 0) return 202000 + k;
        if ((k = idx(t, {LEAVES, RUBY_LEAVES, PALM_LEAVES, SPRUCE_LEAVES, AZURE_LEAVES, GOLD_LEAVES})) >= 0) return 203000 + k;
        if ((k = idx(t, {SAPLING, RUBY_SAPLING, PALM_SAPLING, SPRUCE_SAPLING, AZURE_SAPLING, GOLD_SAPLING, RUST_SAPLING, CACTUS})) >= 0) return 204000 + k;
        // Bauen: Bretter, Ziegel, Treppen, Stufen, Glas, Türen und Zäune
        if ((k = idx(t, {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS})) >= 0) return 300000 + k;
        if ((k = idx(t, {STONE_BRICKS_ITEM, SNOW_BRICKS_ITEM, SERP_BRICKS, GNEISS_BRICKS, FLUORITE_BRICKS, RHYOLITE_BRICKS, LIMONITE_BRICKS, BLUESCHIST_BRICKS})) >= 0) return 301000 + k;
        if (t == MARBLE_BRICKS) return 301010;  // ab 1.82 Salzziegel: hinter den Basaltziegeln
        // ab 1.81 Treppen und Stufen der Schwefeltiefe am Ende: Basalt, Basaltziegel, (ab 1.82) Salz, Salzziegel, Schwefelziegel
        if ((t == PALM_STAIRS || t == SPRUCE_STAIRS || t == AZURE_STAIRS) && (d & 1)) return 302040 + (t == SPRUCE_STAIRS ? 1 : (t == AZURE_STAIRS ? 4 : 0));
        if (t == MARBLE_STAIRS) return 302042 + ((d & 1) ? 0 : 1);
        if (t == RUBY_STAIRS && (d & 1)) return 302011;             // ab 1.89 Rostholztreppe: hinter der Goldholztreppe
        if (t == SPRUCE_PLANK_SLAB && (d & 1)) return 303011;       // ab 1.89 Rostholzstufe: hinter der Goldholzstufe
        if ((t == RUBY_PLANK_SLAB || t == PALM_PLANK_SLAB || t == AZURE_PLANK_SLAB) && (d & 1)) return 303060 + (t == PALM_PLANK_SLAB ? 1 : (t == AZURE_PLANK_SLAB ? 4 : 0));
        if (t == PLANK_SLAB && (d & 1)) return 303013;              // ab 1.84 Schneestufe: bei der Schneeziegelstufe (das Rezept steht davor)
        if (t == MARBLE_SLAB) return 303062;
        if (t == MARBLE_BRICK_SLAB) return 303063;
        if ((k = idx(t, {PLANK_STAIRS, RUBY_STAIRS, PALM_STAIRS, SPRUCE_STAIRS, AZURE_STAIRS, GOLD_STAIRS, STONE_STAIRS, COBBLE_STAIRS,
                         SERP_STAIRS, GNEISS_STAIRS, FLUORITE_STAIRS, RHYOLITE_STAIRS, LIMONITE_STAIRS, MARBLE_STAIRS, BLUESCHIST_STAIRS})) >= 0)
            return 302000 + ((d & 1) ? (k < 6 ? 15 : k * 2 + 1) : k * 2);  // zweites Material (z. B. Schneeziegel) nach Bruchstein bzw. hinter seiner Grundform
        if ((k = idx(t, {PLANK_SLAB, RUBY_PLANK_SLAB, PALM_PLANK_SLAB, SPRUCE_PLANK_SLAB, AZURE_PLANK_SLAB, GOLD_PLANK_SLAB, STONE_SLAB, COBBLE_SLAB, SANDSTONE_SLAB,
                         SERPENTINITE_SLAB, GNEISS_SLAB, FLUORITE_SLAB, RHYOLITE_SLAB, LIMONITE_SLAB, MARBLE_SLAB, BLUESCHIST_SLAB,
                         SERP_BRICK_SLAB, GNEISS_BRICK_SLAB, FLUORITE_BRICK_SLAB, RHYOLITE_BRICK_SLAB, LIMONITE_BRICK_SLAB, MARBLE_BRICK_SLAB, BLUESCHIST_BRICK_SLAB})) >= 0)
            return 303000 + ((d & 1) ? (k < 6 ? 17 : k * 2 + 1) : k * 2);
        if (t == XITEM && isGlassStairX(d)) return 302050 + glassShapeColor(d) + 1;  // ab 1.93 Glastreppen: hinter allen Treppen
        if (t == XITEM && isGlassSlabX(d)) return 303070 + glassShapeColor(d) + 1;   // ab 1.93 Glasstufen: hinter allen Stufen
        if ((k = idx(t, {GLASS, GLASS_PANE, JELLY_BLOCK})) >= 0) return 304000 + k * 2;
        if (t == XITEM && d == XI_IRON_BARS) return 304003;  // ab 1.87 Metallgitter: hinter der Glasscheibe
        if (t == WOOD_DOOR) return 305000 + d;
        if ((k = idx(t, {FENCE, FENCE_GATE, LADDER})) >= 0) return 305100 + k;
        // Werkzeuge und Waffen nach Art, darin nach Material; danach die Rüstung je Teil
        ToolInfo ti;
        if (toolInfo(t, ti)) return 600000 + ti.cls * 100 + toolMat(t);
        if (isSword(t)) return 600300 + toolMat(t);
        if ((k = idx(t, {FISHING_ROD, SLINGSHOT, FIRE_WAND, FROST_WAND, BOLT_WAND, SULFUR_WAND})) >= 0) return 600500 + k;
        ArmorInfo ai;
        if (armorInfo(t, ai)) return 700000 + ai.slot * 100 + toolMat(t);
        // Besonderes: Ketten, Kerne, Rucksack, Ballon und Floß, Verband, Leuchtstab
        if ((k = idx(t, {AMBER_NECKLACE, CROSS_NECKLACE, FEATHER_NECKLACE, BOLT_NECKLACE})) >= 0) return 800000 + k;
        if ((k = idx(t, {FIRE_CORE, FROST_CORE, BOLT_CORE})) >= 0) return 800100 + k;
        if (t == XITEM && d == XI_SULFUR_CORE) return 800103;  // ab 1.87 Schwefelkern: hinter den anderen Kernen
        if (t == BALLOON) return 800200 + d;
        if ((k = idx(t, {BACKPACK, CHITIN_BANDAGE, GLOWSTICK})) >= 0) return 800300 + k;
        if ((k = idx(t, {MEAT, COOKED_MEAT, FISH, COOKED_FISH})) >= 0) return 950000 + k;  // Essen
        if (t == XITEM && d >= XI_SEED0 && d < XI_SEED0 + VEG_KINDS) return 910000 + int(COTTON_SEED) * 10 + 1 + (d - XI_SEED0);  // ab 1.78 bei den Samen
        if (t == XITEM && d >= XI_VEG0 && d < XI_VEG0 + VEG_KINDS) return 950005 + (d - XI_VEG0);   // ab 1.78 beim Essen
        if (t == XITEM && d == XI_SOUP) return 950010;
        if (t == XITEM && d == XI_CAN) return 600510;      // ab 1.80 Gießkanne: bei den Werkzeugen, hinter Angel, Schleuder und Zauberstäben
        if (t == XITEM && d == XI_BASALT) return 200020;          // ab 1.81 Basalt: beim Gestein, hinter dem Grundgestein
        if (t == XITEM && d == XI_BASALT_BRICKS) return 301009;   // Basaltziegel: hinter den übrigen Ziegeln
        if (t == XITEM && d == XI_SUD_BUCKET) return 100145;      // Schwefelsudeimer: bei den Eimern
        if (t == XITEM && d == XI_SULFUR_TORCH) return 100025;    // ab 1.82 Schwefelfackel: hinter der Phantomfackel
        if (t == XITEM && d == XI_SULFUR_BLOCK) return 200022;    // Schwefelblock: hinter dem Salz
        if (t == XITEM && d == XI_SULFUR_BRICKS) return 301011;   // Schwefelziegel: hinter den Salzziegeln
        if (t == XITEM && d == XI_RUST_GRASS) return 200007;      // ab 1.90 Rostgrasblock: hinter dem gelben Gras
        if (t == XITEM && d == XI_SNOW_BLOCK) return 301001;      // ab 1.84 Schneeblock: bei den Schneeziegeln (das Rezept steht davor)
        if (t == XITEM && d == XI_CRYSTAL) return 201009;         // Schwefelkristall: hinter den Erzen
        if (t == XITEM && d == XI_CRUSHER) return 100085;  // ab 1.76 Zerkleinerer: bei den Arbeitsplätzen, gleich hinter dem Polymerisator
        if (t == XITEM && d == XI_SULFUR_NECKLACE) return 800006;  // ab 1.89 Schwefelkette: hinter der Spinnenkette
        if (t == ACCESSORY) return 800010 + d;  // ab 1.98 Accessoires: hinter den Ketten
        if (t == XITEM) return d == XI_SPIDER_NECKLACE ? 800004 : (d == XI_MUSHROOM ? 950004 : 905000 + d);  // ab 1.75 Höhlenfunde
        if (!isItem(t)) return 210000 + t;  // übrige Blöcke (Katalog)
        return 910000 + int(t) * 10;  // Rohstoffe und Sonstiges (ab 1.78 mit Platz für Sorten dazwischen)
    }
    int bookPages() const { return std::max(1, (int(bookList().size()) + BOOK_PER - 1) / BOOK_PER); }

    // ----- ab 1.71 Knöpfe im einheitlichen Stil -----
    void uiBackBtn(float x, float y, float s) {  // wie der Zurück-Pfeil der Menüs
        slotBox(x, y, s, false, true);
        const float cx = x + s * 0.5f, cy = y + s * 0.5f, th = s * 0.09f;
        rect(cx - s * 0.25f, cy - th * 0.5f, s * 0.52f, th, 0.95f, 0.95f, 0.97f, 1.f);
        line(cx - s * 0.25f, cy, cx - s * 0.04f, cy - s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
        line(cx - s * 0.25f, cy, cx - s * 0.04f, cy + s * 0.21f, th, 0.95f, 0.95f, 0.97f, 1.f);
    }
    void uiArrowBtn(float x, float y, float s, bool left, bool enabled) {  // wie die Seitenpfeile im Handbuch
        slotBox(x, y, s, false, enabled, enabled ? 1.f : 0.45f);
        const float cx = x + s * 0.5f, cy = y + s * 0.5f, a = s * 0.18f, th = s * 0.10f, sg = left ? -1.f : 1.f;
        const float c = enabled ? 0.95f : 0.5f;
        line(cx + sg * a, cy, cx - sg * a * 0.4f, cy - a * 1.2f, th, c, c, c, 1.f);
        line(cx + sg * a, cy, cx - sg * a * 0.4f, cy + a * 1.2f, th, c, c, c, 1.f);
    }
    // Herstellen: abgesetzter Knopf wie SPIELEN/SPEICHERN (grün, sonst grau), Haken und Schrift
    void uiCraftBtn(float x, float y, float w, float h, bool can) {
        if (can) bevel(x, y, w, h, 0.20f, 0.50f, 0.24f, 1.f); else bevel(x, y, w, h, 0.30f, 0.30f, 0.33f, 1.f);
        const char* label = "HERSTELLEN";
        const float tp = std::max(2.f, std::floor(std::min(h * 0.075f, fitPx(label, w * 0.58f, h * 0.075f))));
        const float tw = textW(label, tp), ck = h * 0.42f, gap = h * 0.16f, total = ck + gap + tw;
        const float x0 = x + (w - total) * 0.5f, cy = y + h * 0.5f, th = std::max(2.f, h * 0.085f);
        const float c = can ? 1.f : 0.55f;
        line(x0, cy, x0 + ck * 0.36f, cy + ck * 0.38f, th, c, c, c, 1.f);
        line(x0 + ck * 0.36f, cy + ck * 0.38f, x0 + ck, cy - ck * 0.45f, th, c, c, c, 1.f);
        drawTextShadowC(label, x0 + ck + gap + tw * 0.5f, cy - 3.5f * tp, tp, c, c, c);
    }
    // ab 1.71 Zutaten eines Rezepts zusammengezählt (statt Muster) und wie viel davon da ist. Verlangt das Rezept Bretter oder
    // Holzstämme, zählt jede Holzart mit (wie beim Herstellen), außer für Bretter, Treppen und Stufen selbst.
    struct Ingr { uint8_t t; int n; uint16_t d = 0; };  // d ab 1.73 (Kunststoff: Form und Farbe)
    static int recipeIngredients(const Recipe& rc, Ingr out[9]) {
        int n = 0;
        auto add = [&](uint8_t t, uint16_t d) {
            if (t == AIR) return;
            if (!dmgKeyed(t)) d = 0;  // ab 1.75 auch die Höhlenfunde nach Sorte
            for (int i = 0; i < n; ++i) if (out[i].t == t && out[i].d == d) { ++out[i].n; return; }
            if (n < 9) out[n++] = Ingr{t, 1, d};
        };
        for (const Ing& i : rc.ing) for (int k = 0; k < i.n; ++k) add(i.t, i.d);
        return n;
    }
    // ab 1.74: im Modus "alle Rohstoffe" zeigt die Liste trotzdem das echte Rezept an (nur zur Info, hergestellt wird weiter gratis)
    static const Recipe* realRecipeFor(uint8_t out, uint16_t dmg) {
        for (const Recipe& r : recipes()) if (r.out == out && r.outDmg == dmg) return &r;
        if (out == FURNITURE && !furnDmgIsPlastic(dmg) && furnDmgKind(dmg) < FURN_KINDS) {  // ab 1.75 Holzmöbel: Kosten am Sägetisch
            static const std::vector<Recipe> SAW = [] {
                std::vector<Recipe> v;
                for (int k = 0; k < FURN_KINDS; ++k)
                    for (int w = 0; w < WOOD_TYPES; ++w) {
                        Recipe r; r.out = FURNITURE; r.n = 1; r.outDmg = furnDmg(k, w); r.table = false;
                        saw::Cost c[2]; const int n = saw::cost(k, w, c);
                        for (int i = 0; i < n; ++i) r.ing.push_back(Ing{c[i].type, uint8_t(c[i].n), 0});
                        v.push_back(r);
                    }
                return v;
            }();
            for (const Recipe& r : SAW) if (r.outDmg == dmg) return &r;
        }
        return nullptr;
    }
    static bool sawRecipe(const Recipe& r) { return r.out == FURNITURE && !furnDmgIsPlastic(r.outDmg) && furnDmgKind(r.outDmg) < FURN_KINDS; }
    static uint8_t smeltSourceFor(uint8_t out) {
        for (int t = 1; t < 256; ++t) if (smeltResult(uint8_t(t)) == out) return uint8_t(t);
        return AIR;
    }
    int ingredientHave(const Recipe& rc, uint8_t t, uint16_t d = 0) const {
        if (dmgKeyed(t)) { const int k = ingKey(t, d); return inv.totalK(k) + inv.extTotalK(k); }  // ab 1.73 (ab 1.75 auch Höhlenfunde)
        auto av = [&](uint8_t x) { return inv.total(x) + inv.extTotal(x); };
        if (t == TORCH && rc.out == PLASTIC && plasticForm(rc.outDmg) == PF_LAMP) return av(TORCH) + av(PHANTOM_TORCH);  // ab 1.75 beide Fackeln
        const bool anyWood = !isStairItem(rc.out) && !isPlanks(rc.out) && !isSlabItem(rc.out) && rc.out != WOOD_DOOR && !(rc.out == BALLOON && rc.outDmg != 0);  // ab 1.74 wie beim Herstellen
        if (anyWood && t == PLANKS) { int n = 0; for (uint8_t p : std::initializer_list<uint8_t>{PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS}) n += av(p); return n; }
        if (anyWood && t == WOOD) { int n = 0; for (uint8_t p : std::initializer_list<uint8_t>{WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG}) n += av(p); return n; }
        return av(t);
    }
    // ab 1.74 Stern fürs Lieblingsrezept (Pixelbild 9x9): gefüllt gelb = Liebling, sonst grauer Umriss
    void favRect(const BookGeo& b, float& x, float& y, float& sz) const {
        sz = b.s * 0.80f;
        x = b.detX + 3 * b.s + 2 * b.g + b.arrW + (b.s - sz) * 0.5f;
        y = b.top + (b.s - sz) * 0.5f - b.g * 0.3f;
    }
    void drawStar(float x, float y, float sz, bool on, bool small = false) {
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
    void drawBook() {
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
                if (t == bookCat) bevel(b.tabX[t], b.tabY, b.tabW, b.tabH, 0.20f, 0.50f, 0.24f, 1.f);
                else bevel(b.tabX[t], b.tabY, b.tabW, b.tabH, 0.36f, 0.36f, 0.39f, 1.f);
                drawTextShadowC(bookCatName(t), b.tabX[t] + b.tabW * 0.5f, b.tabY + (b.tabH - 7 * tpx) * 0.5f, tpx, 1.f, 1.f, 1.f);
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
            drawTextShadowC(pg, (b.prevX + b.ns + b.nextX) * 0.5f, b.navY + (b.ns - 7 * ppx) * 0.5f, ppx, 0.85f, 0.85f, 0.88f);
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
                    for (int j = 0; j < 3; ++j) rect(ox + j * (q + g2), oy + i * (q + g2), q, q, 0.95f, 0.95f, 0.97f, (i + j) % 2 ? 0.45f : 0.95f);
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
                    drawTextC(t, x + is * 0.5f, y + is + b.g * 0.6f * sc, fitPx(t, istep * 0.94f, tp), 0.92f, 0.92f, 0.95f, 1.f);
                    continue;
                }
                const int hv = ingredientHave(rc, ing[i].t, ing[i].d);
                const bool ok = hv >= need;
                std::snprintf(t, sizeof t, "%d/%d", std::min(hv, 9999), need);  // lange Zahlen werden kleiner statt in die Nachbarzahl zu laufen
                drawTextC(t, x + is * 0.5f, y + is + b.g * 0.6f * sc, fitPx(t, istep * 0.94f, tp), ok ? 0.55f : 1.f, ok ? 0.95f : 0.45f, ok ? 0.55f : 0.40f, 1.f);
            }
            if (godCraft && ni == 0) {  // weder Rezept noch Ofen: nur zu finden
                const char* t = "KEIN REZEPT";
                drawTextC(t, b.detX + 1.5f * b.step, b.top + b.step + b.s * 0.35f, fitPx(t, 3 * b.step * 0.9f, std::max(2.f, std::floor(b.s * 0.06f))), 0.75f, 0.75f, 0.80f, 1.f);
            }
            if (godCraft && info) {  // unter den Zutaten: so viele ergibt das echte Rezept, und wo es entsteht
                const float tp2 = std::max(2.f, std::floor(b.s * 0.045f)), rows = float((std::min(ni, 9) + 2) / 3);
                const float rowH2 = (ni > 6 ? b.step * 0.72f : b.step) + 8.f * std::max(2.f, std::floor(b.s * 0.06f)), y2 = b.top + rows * rowH2 + b.g * 3.f;
                char t[32];
                std::snprintf(t, sizeof t, lang::tr("ERGIBT %d"), int(info->n));
                const bool saw = sawRecipe(*info), station = saw || info->table || anvilItem(info->out);  // ab 1.75 Holzmöbel: Sägetisch
                const float is2 = b.s * 0.5f, tw = textW(t, tp2), tot = tw + (station ? is2 + b.g : 0.f), x2 = b.detX + 1.5f * b.step - tot * 0.5f;
                drawText(t, x2, y2 + (is2 - 7.f * tp2) * 0.5f, tp2, 0.92f, 0.92f, 0.95f, 1.f);
                if (saw) drawStack(Stack{FURNITURE, 1, furnDmg(FK_SAWTABLE, 0)}, x2 + tw + b.g, y2, is2);
                else if (station) texRect(x2 + tw + b.g, y2, is2, is2, anvilItem(info->out) ? int(TILE_ANVIL_ICON) : int(TILE_CRAFT_TOP));
            }
            {   // ab 1.71 Pfeil wie im Handbuch
                const float ax = b.detX + 3 * b.s + 2 * b.g + b.arrW * 0.12f, ay = b.top + b.step + b.s * 0.5f, aw = b.arrW * 0.72f, th = b.s * 0.10f;
                rect(ax, ay - th * 0.5f, aw, th, 0.85f, 0.85f, 0.88f, 1.f);
                line(ax + aw, ay, ax + aw - b.s * 0.24f, ay - b.s * 0.22f, th, 0.85f, 0.85f, 0.88f, 1.f);
                line(ax + aw, ay, ax + aw - b.s * 0.24f, ay + b.s * 0.22f, th, 0.85f, 0.85f, 0.88f, 1.f);
            }
            if (!godCraft) {  // ab 1.74 Stern über dem Ergebnis: Lieblingsrezept an/aus
                float fx, fy, fs;
                favRect(b, fx, fy, fs);
                drawStar(fx, fy, fs, isFav(rc));
            }
            float rx = b.detX + 3 * b.s + 2 * b.g + b.arrW, ry = b.top + b.step;
            rect(rx - 4 * uiPx(), ry - 4 * uiPx(), b.s + 8 * uiPx(), b.s + 8 * uiPx(), 0.40f, 0.38f, 0.55f, 1.f);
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
    // ab 1.95 Suchfeld rechts neben den Rubriken (über der Detailspalte): Lupe, Suchtext oder Hinweis, X zum Leeren
    void bookSearchRect(const BookGeo& b, float& x, float& y, float& w, float& h) const { x = b.fillX; y = b.tabY; w = b.fillW; h = b.tabH; }
    void drawBookSearch(const BookGeo& b) {
        float x, y, w, h; bookSearchRect(b, x, y, w, h);
        const bool active = kbOpen && kbFor == 2;
        rect(x, y, w, h, 0.07f, 0.07f, 0.09f, 1.f);
        rect(x, y, w, uiPx(), 0.55f, 0.55f, 0.62f, 1.f); rect(x, y + h - uiPx(), w, uiPx(), 0.55f, 0.55f, 0.62f, 1.f);
        rect(x, y, uiPx(), h, 0.55f, 0.55f, 0.62f, 1.f); rect(x + w - uiPx(), y, uiPx(), h, 0.55f, 0.55f, 0.62f, 1.f);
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
            drawTextShadowC(nf, b.x0 + b.gridW * 0.5f, b.top + b.step * 2.4f, np, 0.85f, 0.85f, 0.9f);
        }
    }

    // ----- ab 1.69 Sägetisch: links alle Möbel (Zeilen: Stuhl, Hocker, Tisch, Kommode, Bank, Couch; Spalten: Holzarten),
    // rechts nur die Kosten und der Knopf zum Herstellen. Kein Crafting-Gitter.
    struct SawGeo { float s, g, step, x0, top, gridW, gridH, detX, detW, cs, costY, btnY, btnH, closeX, closeS; };
    SawGeo sawGeo() const {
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
    void drawSawTable() {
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
    void sawTap(float x, float y) {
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

    void bookTap(float x, float y) {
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
            // Grüner Haken: sofort herstellen (so oft wie gewählt) und ins Inventar legen; das Buch bleibt offen
            if (bookCraft(R[bookSel], bookQty)) {
                sfx.playFx(FX_POP, 0.7f);
                needsSave = true;
                if (!godCraft) bookQty = 1;
            } else {
                sfx.playFx(FX_CLICK, 0.25f);  // Zutaten fehlen oder das Inventar ist voll
            }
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

    // ----- Inventar per Finger: Stapel ziehen und Doppeltippen zum Teilen -----
    // Stapel antippen und ziehen: er folgt dem Finger; Loslassen auf einem Platz legt ihn ab (auch zusammenführen oder tauschen),
    // im Leeren geht er zurück, auf dem Mülleimer wird er gelöscht. Doppeltippen auf einen Stapel teilt ihn:
    // die halbe Menge kommt in die Hand und wird mit einem Tipp auf einen Platz abgelegt (oder dorthin gezogen).
    bool invTouchActive() const {
        for (auto& t : touches) if (t.active && t.role == Touch::INV) return true;
        return false;
    }

    // Darf dieser Stapel in diesen Rüstungsplatz? (slot zeigt in inv.armor)
    // Sonderplätze (kind 7): Rüstung und Zweithand nehmen nur Passendes an
    bool specialSlot(const Stack* p) const { return (p >= inv.armor && p < inv.armor + 4) || p == &inv.offhand; }
    bool fitsArmorSlot(const Stack& st, const Stack& slot) const {
        if (st.empty()) return true;
        if (&slot == &inv.offhand) return Inventory::offhandOk(st);
        if (&slot == &inv.backpack) return st.type == BACKPACK;
        if (isAccSlot(&slot)) return isAccessory(st);  // ab 1.95 jede Kette und jedes Accessoire in jedem Accessoire-Platz
        if (&slot < inv.armor || &slot >= inv.armor + 4) return true;
        ArmorInfo ai;
        return armorInfo(st.type, ai) && ai.slot == int(&slot - inv.armor);
    }
    int slotUnder(float x, float y) const {  // Index in uiSlots (nur Plätze und Crafting-Gitter), sonst -1
        for (size_t i = 0; i < uiSlots.size(); ++i) {
            const UiSlot& u = uiSlots[i];
            if ((u.kind > 1 && u.kind != 7) || !u.st) continue;
            if (x >= u.x && x <= u.x + u.s && y >= u.y && y <= u.y + u.s) return int(i);
        }
        return -1;
    }

    bool overTrash(float x, float y) const {
        for (auto& u : uiSlots)
            if (u.kind == 4 && x >= u.x && x <= u.x + u.s && y >= u.y && y <= u.y + u.s) return true;
        return false;
    }

    void finishSlotPress(Touch& tc) {
        layoutScreen(uiSlots, nullptr);
        if (!tc.lifted || inv.held.empty()) return;
        if (tc.splitNow && !tc.moved) {  // gerade geteilt: Hälfte bleibt in der Hand, bis man sie ablegt
            return;
        }
        int target = slotUnder(tc.x, tc.y);
        if (target >= 0 && uiSlots[target].kind == 7 && !fitsArmorSlot(inv.held, *uiSlots[target].st)) target = -1;  // passt nicht: zurück
        if (target >= 0 && uiSlots[target].kind != 7 && handOrigin && specialSlot(handOrigin) &&
            !uiSlots[target].st->empty() && !fitsArmorSlot(*uiSlots[target].st, *handOrigin))
            target = -1;  // Tausch würde etwas Unpassendes in den Rüstungsplatz legen
        if (target >= 0) {
            const bool poison = inv.held.type == POISON_BOTTLE && isSword(uiSlots[target].st->type);
            placeHeld(*uiSlots[target].st);  // ablegen / zusammenführen / tauschen (ab 1.71: Giftflasche auf Schwert = vergiften; ab 1.95 mit Stern)
            if (poison && !inv.held.empty() && inv.held.type == POISON_BOTTLE && handOrigin && handOrigin->empty()) { *handOrigin = inv.held; inv.held = Stack(); }  // übrige Flaschen zurück
        } else if (overTrash(tc.x, tc.y)) {
            inv.trashHeld();
        } else if (handOrigin) {
            if (fitsArmorSlot(inv.held, *handOrigin)) placeHeld(*handOrigin);  // ins Leere losgelassen: zurück zum Ursprungsplatz
            else inv.closeHeld();
        }
        if (inv.held.empty()) { handOrigin = nullptr; heldFav = false; inv.clearEmptyFav(); }
        if (!tc.moved && tc.pressSlot >= 0) {  // einfacher Tipp (Stapel wurde zurückgelegt): für den Doppeltipp merken
            lastTapSlot = tc.pressSlot;
            lastTapT = now();
        }
        sfx.playFx(FX_CLICK, 0.5f);
        needsSave = true;
    }

    // Grabstein: alles zurück ins Inventar (Rüstung in freie Rüstungsplätze, Fackeln in die leere Zweithand); was nicht passt, bleibt
    void graveTakeAll() {
        auto it = graves.find(graveKey);
        if (it == graves.end()) return;
        for (auto& st : it->second.slots) {
            if (st.empty()) continue;
            ArmorInfo ai;
            if (armorInfo(st.type, ai) && inv.armor[ai.slot].empty()) { inv.armor[ai.slot] = st; st = Stack(); continue; }
            if (Inventory::offhandOk(st) && inv.offhand.empty()) { inv.offhand = st; st = Stack(); continue; }
            if (maxDurability(st.type) > 0) { if (inv.addStack(st)) st = Stack(); continue; }  // Werkzeug/Rüstung: ganz oder gar nicht
            const int rest = inv.add(st.type, st.count);  // Stapel: so viel wie passt
            if (rest == 0) st = Stack(); else st.count = uint8_t(rest);
        }
        needsSave = true;
    }
    // ab 1.62: alle Truhen im Umkreis von 16 Blöcken um die Werkbank liefern Zutaten fürs Rezeptbuch
    static constexpr int TABLE_CHEST_R = 16;
    void gatherTableChests(int x, int y, int z) {
        inv.ext.clear();
        if (mpRole == MP_CLIENT) return;  // ab 2.03: Truhen gehören dem Gastgeber
        for (auto& kv : chests) {
            if (mpLockedByPeer(MC_CHEST, kv.first)) continue;
            const int dx = kv.first[0] - x, dy = kv.first[1] - y, dz = kv.first[2] - z;
            if (dx * dx + dy * dy + dz * dz > TABLE_CHEST_R * TABLE_CHEST_R) continue;
            { const uint8_t cb = world.get(kv.first[0], kv.first[1], kv.first[2]); if (!isChest(cb) && cb != PHANTOM_CHEST) continue; }
            for (Stack& st : kv.second.slots) inv.ext.push_back(&st);
        }
    }
    void openScreen(int mode) {  // 0 Inventar, 1 Werkbank, 2 Ofen, 3 Truhe, 5 Amboss, 6 Grabstein, 7 Rucksack, 8 Recycler, 9 Sägetisch (ab 1.69)
        screenMode = mode;
        invOpen = true;
        releaseAll();
        inv.atTable = mode == 1;  // Werkbank (der Amboss öffnet ebenso Bildschirm 1)
        inv.ext.clear();  // (die Werkbank sammelt ihre Truhen gleich danach)
        inv.anvilStation = false;   // ab 1.71: setzt nur der Amboss
        polyOpen = false;           // ab 1.73: setzt nur der Polymerisator
        crushOpen = false;          // ab 1.76: setzt nur der Zerkleinerer
        handOrigin = nullptr;
        invX = W * 0.5f;
        invY = H * 0.5f;
    }
    void openInventory() { openScreen(0); }
    double bagHintUntil = 0.0;  // Hinweis "Rucksack erst leeren" im Inventar
    void bagFullHint() { bagHintUntil = clockT + 2.5; sfx.playFx(FX_CLICK, 0.2f); }
    void bagBack() { inv.closeHeld(); handOrigin = nullptr; screenMode = 0; inv.atTable = false; inv.ext.clear(); }
    void openBag() { if (inv.hasBag()) { inv.closeHeld(); handOrigin = nullptr; screenMode = 7; } }
    // Rezeptbuch öffnen. Ein Stapel in der Hand (z.B. gerade aus der Hotbar gegriffen) kommt vorher zurück ins Inventar,
    // sonst würde das Buch ihn bei den Zutaten nicht mitzählen.
    // ab 1.71: von der Werkbank aus führt Zurück aus der Liste ganz hinaus (es gibt keinen Werkbank-Bildschirm mehr), vom Inventar
    // aus zurück ins Inventar
    void bookBack() { if (kbOpen && kbFor == 2) { kbOpen = false; kbFor = 0; } if (bookReturn == 1) closeInventory(); else screenMode = bookReturn; }
    void openBook() {
        inv.closeHeld();
        handOrigin = nullptr;
        bookReturn = screenMode; screenMode = 4; bookPage = 0; bookSel = -1;
    }
    void closeInventory() {
        mpOnClose();  // ab 2.03 Mehrspieler: Behälter freigeben
        favMode = false;  // ab 1.95
        if (kbOpen && kbFor == 2) { kbOpen = false; kbFor = 0; }  // ab 1.95 Tastatur der Rezeptsuche
        crushOpen = false;  // ab 1.76
        if (screenMode == 6) {  // leerer Grabstein verschwindet
            auto it = graves.find(graveKey);
            bool empty = true;
            if (it != graves.end()) for (auto& st : it->second.slots) if (!st.empty()) { empty = false; break; }
            if (empty && world.get(graveKey[0], graveKey[1], graveKey[2]) == GRAVE) {
                world.set(graveKey[0], graveKey[1], graveKey[2], AIR);
                graves.erase(graveKey);
            }
        }
        inv.closeHeld();
        inv.ext.clear();    // ab 1.62: Truhen der Werkbank nicht mehr benutzen
        handOrigin = nullptr;
        invOpen = false;
        mapOpen = false;
        releaseAll();
        needsSave = true;
    }

    void drawBuf(GLuint vbo, GLuint ibo, GLsizei count) {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(6 * sizeof(float)));
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));
        glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, (void*)0);
    }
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
    void drawClouds(const float* mvp, const V3& cam) {
        (void)mvp;
        const double wind = clockT * double(clouds::WIND);
        const int ci = (int)std::floor((double(pos.x) - wind) / clouds::CELL), cj = (int)std::floor(pos.z / clouds::CELL);
        const int need = std::max(8, int(std::ceil(fogEnd() / clouds::CELL)) + 1);
        if (std::abs(ci - cloudCi) >= clouds::MARGIN || std::abs(cj - cloudCj) >= clouds::MARGIN || need + clouds::MARGIN != cloudR ||
            world.seed() != cloudSeed) {
            cloudCi = ci; cloudCj = cj; cloudR = need + clouds::MARGIN; cloudSeed = world.seed();
            clouds::build(ci, cj, cloudR, cloudSeed ^ 0xC10D5u, cloudV);
            if (!cloudVbo) glGenBuffers(1, &cloudVbo);
            glBindBuffer(GL_ARRAY_BUFFER, cloudVbo);
            glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(cloudV.size() * sizeof(Vertex)), cloudV.empty() ? nullptr : cloudV.data(), GL_STATIC_DRAW);
            cloudCount = GLsizei(cloudV.size());
        }
        if (cloudCount == 0) return;
        glUniform3f(uPosOff, float(double(cloudCi) * clouds::CELL + wind - rOrg[0]), clouds::BASE_Y, float(double(cloudCj) * clouds::CELL - rOrg[2]));
        glUniform4f(uHand, 0.f, 0.f, 0.f, 0.f);
        glDisable(GL_CULL_FACE);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, cloudVbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
        glDisableVertexAttribArray(5);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(6 * sizeof(float)));
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));
        // ab 2.01 eine flache Schicht: keine Fläche liegt hinter einer anderen, ein Durchgang genügt (vorher erst nur Tiefe)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glUniform1f(uAlpha, 0.82f + 0.14f * wxHide);  // ab 1.72 bei Wetter dichter und grauer
        glUniform3f(uTint, wxCloud, wxCloud, wxCloud);
        glDrawArrays(GL_TRIANGLES, 0, cloudCount);
        glUniform3f(uTint, 1.f, 1.f, 1.f);
        glDepthMask(GL_TRUE);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glUniform1f(uAlpha, 1.f);
        glDisable(GL_BLEND);
        posOffWorld();
        glUniform3f(uCam, cam.x - rOrg[0], cam.y, cam.z - rOrg[2]);
        glUniform4f(uHand, pos.x - rOrg[0], pos.y + 1.2f, pos.z - rOrg[2], !dead ? handLightKind() : 0.f);
    }

    // ab 1.54: die (höchstens 4) nächsten Geister leuchten schwach hellblau in ihre Umgebung (wie eine schwache Phantomfackel)
    void setGhostLights(bool on) {
        constexpr int NL = 8;  // ab 1.64: acht Lichter, Geister und Quallen (Quallen leuchten wie Geister hellblau)
        float g[NL * 4] = {0};
        if (on) {
            int n = 0;
            float d2[NL];
            for (float& v : d2) v = 1e9f;
            for (const Mob& m : mobs) {
                if (m.type != MOB_GHOST && m.type != MOB_JELLY) continue;
                const float dx = m.x - pos.x, dz = m.z - pos.z, dd = dx * dx + dz * dz;
                if (dd > 60.f * 60.f) continue;
                int k = n < NL ? n++ : -1;
                if (k < 0) { int far = 0; for (int i = 1; i < NL; ++i) if (d2[i] > d2[far]) far = i; if (dd >= d2[far]) continue; k = far; }
                d2[k] = dd;
                const float fade = m.vanish >= 0.f ? std::max(0.f, 1.f - m.vanish / 1.85f) : 1.f;
                const bool jelly = m.type == MOB_JELLY;
                g[k * 4 + 0] = m.x - rOrg[0]; g[k * 4 + 1] = m.y + (jelly ? 0.7f : 1.1f); g[k * 4 + 2] = m.z - rOrg[2]; g[k * 4 + 3] = (jelly ? 0.40f : 0.45f) * fade;
            }
        }
        glUniform4fv(uGhost, NL, g);
    }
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
    uint8_t sectionMask(int cx, int cz) const {
        const int dx = cx - visCX + visR, dz = cz - visCZ + visR, n = 2 * visR + 1;
        if (!occlusionActive() || dx < 0 || dz < 0 || dx >= n || dz >= n) return 0xFF;
        return visMask[size_t(dx) * n + dz];
    }
    int visDrawnSections = 0;  // (für Tests)
    void computeVisibleSections(const Frustum& fr, V3 cam, int pcx, int pcz) {
        visR = fullR() + 1; visCX = pcx; visCZ = pcz;
        const int n = 2 * visR + 1, SEC = Mesh::SECTIONS;
        visMask.assign(size_t(n) * n, 0);
        if (!occlusionActive()) return;
        static std::vector<uint8_t> seen;
        seen.assign(size_t(n) * n * SEC, 0);
        struct Q { int8_t dx, dz; int8_t sy, from; uint8_t dirs; };
        static std::vector<Q> q;
        q.clear();
        const int ccx = World::floorDiv((int)std::floor(cam.x), CX), ccz = World::floorDiv((int)std::floor(cam.z), CZ);
        const int csy = std::max(0, std::min(SEC - 1, (int)std::floor(cam.y / 16.f)));
        static const int DX[6] = {1, -1, 0, 0, 0, 0}, DY[6] = {0, 0, 1, -1, 0, 0}, DZ[6] = {0, 0, 0, 0, 1, -1};
        auto idx = [&](int dx, int dz, int sy) { return (size_t(dx) * n + dz) * SEC + sy; };
        const int sx0 = ccx - pcx + visR, sz0 = ccz - pcz + visR;
        if (sx0 < 0 || sz0 < 0 || sx0 >= n || sz0 >= n) { std::fill(visMask.begin(), visMask.end(), 0xFF); return; }
        q.push_back(Q{int8_t(sx0), int8_t(sz0), int8_t(csy), -1, 0});
        seen[idx(sx0, sz0, csy)] = 1;
        visDrawnSections = 0;
        for (size_t h = 0; h < q.size(); ++h) {
            const Q c = q[h];
            visMask[size_t(c.dx) * n + c.dz] |= uint8_t(1u << c.sy);
            ++visDrawnSections;
            const int wcx = pcx + c.dx - visR, wcz = pcz + c.dz - visR;
            uint64_t m = ~0ULL;  // ohne Mesh (noch nicht geladen): offen
            auto it = gpu.find(ckey(wcx, wcz));
            if (it != gpu.end() && it->second.hasVis) m = it->second.vis[c.sy];
            for (int g = 0; g < 6; ++g) {
                if (g == c.from) continue;
                const int opp = g ^ 1;
                if (c.dirs & (1 << opp)) continue;  // nicht zurück zur Kamera
                if (c.from >= 0 && !(m >> (c.from * 6 + g) & 1)) continue;  // Ein- und Ausgang nicht verbunden
                const int nx = c.dx + DX[g], nz = c.dz + DZ[g], ny = c.sy + DY[g];
                if (nx < 0 || nz < 0 || nx >= n || nz >= n || ny < 0 || ny >= SEC) continue;
                const size_t k = idx(nx, nz, ny);
                if (seen[k]) continue;
                const float x0 = float(pcx + nx - visR) * 16.f, z0 = float(pcz + nz - visR) * 16.f;
                if (!fr.box(x0, ny * 16.f - 0.5f, z0, x0 + 16.f, ny * 16.f + 16.5f, z0 + 16.f)) continue;
                seen[k] = 1;
                q.push_back(Q{int8_t(nx), int8_t(nz), int8_t(ny), int8_t(opp), uint8_t(c.dirs | (1 << g))});
            }
        }
    }
    // ab 1.65: ein Chunk, Abschnitt für Abschnitt (je ein VAO-Bind und ein Zeichenaufruf); water = Wasser-Puffer
    // ab 1.96 part: 0 = ganz deckende Dreiecke (Programm ohne discard), 1 = Dreiecke mit durchsichtigen Stellen, 2 = Wasser
    GLint dcPosOff = -1, dcFade = -1;  // Uniform-Orte im gerade benutzten Programm
    int drawChunk(const Frustum& fr, int cx, int cz, const GpuChunk& g, uint8_t secMask, int part) {
        const float x0 = cx * 16.f, z0 = cz * 16.f;
        int drawn = 0;
        bool first = true;
        for (int s = 0; s < Mesh::SECTIONS; ++s) {
            const GpuSec& q = part == 2 ? g.w[s] : g.s[s];
            const GLsizei cnt = part == 0 ? q.nSolid : part == 1 ? q.n - q.nSolid : q.n;
            if (cnt <= 0 || !(secMask >> s & 1) || !fr.box(x0, s * 16.f - 0.5f, z0, x0 + 16.f, s * 16.f + 16.5f, z0 + 16.f)) continue;
            if (first) {
                first = false;
                glUniform3f(dcPosOff, x0 - rOrg[0] - PV_OFF, -PV_OFF, z0 - rOrg[2] - PV_OFF);
                // ab 1.55: neuer Chunk blendet in 0,7 s aus der Himmelsfarbe ein, statt hart aufzuploppen (ab 1.99 mit LOD
                // stattdessen die Überblendung mit dem LOD)
                const float fade = (g.born < 0 || (lodWasActive && !g.skyFade)) ? 1.f : float(std::min(1.0, (now() - g.born) / 0.7));
                glUniform1f(dcFade, fade * fade * (3.f - 2.f * fade));
            }
            glBindVertexArray(q.vao);
            const size_t off = part == 1 ? size_t(q.nSolid) * (q.i16 ? 2 : 4) : 0;
            glDrawElements(GL_TRIANGLES, cnt, q.i16 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, (void*)off);
            drawn += cnt;
            ++statDraws;
        }
        return drawn;
    }
    void beginChunks() { glUniform1f(uPosScale, 1.f / PV_SCALE); dcPosOff = uPosOff; dcFade = uFade; }
    void endChunks() {  // zurück zu Ecken in Weltkoordinaten (Tiere, Teilchen, Hand) ohne VAO
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glUniform1f(uPosScale, 1.f);
        posOffWorld();
        glUniform1f(uFade, 1.f);
    }

    // Himmel: Sterne, Sonne und Mond als Flächen (hinter allem, was danach gezeichnet wird)
    // Himmelsfläche (ab 1.55): Verlauf vom Horizont nach oben, Morgen- und Abendrot; im Aschebiom grau wie bisher
    void drawSkyGradient(const daynight::State& ds, V3 fwd, V3 up) {
        auto grey = [&](const float* c, float* o) {
            for (int i = 0; i < 3; ++i) o[i] = c[i];
            if (ashSky <= 0.001f) return;
            const float g = (0.30f * c[0] + 0.59f * c[1] + 0.11f * c[2]) * 0.82f;
            const float gc[3] = {g, g * 0.99f, g * 1.01f};
            for (int i = 0; i < 3; ++i) o[i] += (gc[i] - o[i]) * ashSky;
        };
        float hor[3], zen[3];
        grey(ds.sky, hor); grey(ds.zenith, zen);
        const float th = std::tan(0.5f * 70.f * 3.14159265f / 180.f), asp = float(W) / float(H);
        const V3 rgt = normalize(cross(fwd, up)), u2 = cross(rgt, fwd);
        float sun[3];
        daynight::sunDir(worldTime, sun);
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDisable(GL_BLEND);
        glDisable(GL_CULL_FACE);
        glUseProgram(progSky);
        glUniform3f(uSkFwd, fwd.x, fwd.y, fwd.z);
        glUniform3f(uSkRight, rgt.x * th * asp, rgt.y * th * asp, rgt.z * th * asp);
        glUniform3f(uSkUp, u2.x * th, u2.y * th, u2.z * th);
        glUniform3f(uSkSun, sun[0], sun[1], sun[2]);
        glUniform3f(uSkHor, hor[0], hor[1], hor[2]);
        glUniform3f(uSkZen, zen[0], zen[1], zen[2]);
        glUniform3f(uSkGlow, ds.glow[0], ds.glow[1], ds.glow[2]);
        glUniform1f(uSkGlowAmt, ds.glowAmt * (1.f - ashSky));
        glUniform4fv(uSkGrade, 1, frameLook.grade); glUniform3fv(uSkGradeTint, 1, frameLook.tint); glUniform4fv(uSkVig, 1, frameLook.vig);  // ab 2.04
        static const float quad[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glEnableVertexAttribArray(0);
        glDisableVertexAttribArray(1); glDisableVertexAttribArray(2); glDisableVertexAttribArray(3); glDisableVertexAttribArray(4);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, quad);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glDepthMask(GL_TRUE);
    }
    void drawSky(const daynight::State& ds, const float* proj, V3 fwd, V3 up, float camY) {
        drawSkyGradient(ds, fwd, up);
        if (sulfurView) return;  // ab 1.81 Schwefeltiefe: keine Sonne, kein Mond, keine Sterne
        float view0[16], m0[16];
        lookAt(view0, V3{0, 0, 0}, fwd, up);
        mul(m0, proj, view0);
        beginUi();
        auto project = [&](const float d[3], float& sx, float& sy) {
            const float cx = m0[0] * d[0] + m0[4] * d[1] + m0[8] * d[2] + m0[12];
            const float cy = m0[1] * d[0] + m0[5] * d[1] + m0[9] * d[2] + m0[13];
            const float cw = m0[3] * d[0] + m0[7] * d[1] + m0[11] * d[2] + m0[15];
            if (cw <= 0.05f) return false;
            sx = (cx / cw * 0.5f + 0.5f) * W;
            sy = (1.f - (cy / cw * 0.5f + 0.5f)) * H;
            return true;
        };
        const float starA = daynight::smooth01((ds.night - 0.6f) / 0.4f) * (1.f - wxHide);  // Sterne erst, wenn der Himmel wirklich dunkel ist (ab 1.72 nicht bei Wetter)
        if (starA > 0.01f) {  // Sterne drehen sich mit dem Himmel
            const float ang = daynight::sunAngle(worldTime), ca = std::cos(ang), sa = std::sin(ang);
            const float sz = std::max(2.f, std::floor(H * 0.0035f));
            for (size_t i = 0; i < stars.size(); ++i) {
                const float d[3] = {stars[i].x * ca - stars[i].y * sa, stars[i].x * sa + stars[i].y * ca, stars[i].z};
                float sx, sy;
                if (d[1] < 0.03f || !project(d, sx, sy)) continue;
                const float tw = 0.55f + 0.45f * float((i * 2654435761u >> 8) & 255) / 255.f;
                rect(std::floor(sx), std::floor(sy), sz, sz, 1.f, 1.f, 0.95f, starA * tw * std::min(1.f, d[1] * 6.f));
            }
        }
        if (aurora * starA > 0.01f && ashSky < 0.98f && wxHide < 0.98f) drawAurora(project, aurora * starA * (1.f - ashSky) * (1.f - wxHide), ds.night);  // Polarlichter (ab 1.71 überall außer in der Ascheöde)
        // ab 1.47: Sonne und Mond sind feste Flächen am Himmel (vier Ecken in Weltrichtungen projiziert),
        // sie drehen sich also nicht mehr mit dem Blick mit; der quadratische Schein um die Sonne ist weg.
        // Ihre Bahn liegt in der x-y-Ebene: "rechts" ist immer +z, "oben" senkrecht zur Bahn und zur Richtung.
        // ab 1.61: Sonne und Mond stehen fest am Himmel: ihre Bahn ist ein Bogen mit 250 Blöcken Halbmesser um einen Punkt in fester
        // Höhe (y 70) über dem Spieler. Springt oder fliegt man nach oben, bleiben sie stehen und wandern im Bild etwas nach unten,
        // statt wie bisher (unendlich weit weg) jede Bewegung mitzumachen.
        const float SKY_R = 250.f, SKY_Y = 70.f;
        const float lift = (SKY_Y - camY) / SKY_R;
        auto skyDisc = [&](const float d[3], float half, int tile, float alpha) {
            const float a[3] = {0.f, 0.f, 1.f};
            const float u[3] = {-d[1], d[0], 0.f};  // = a x d (a = z-Achse)
            float px[4], py[4];
            const float sg[4][2] = {{-1.f, 1.f}, {1.f, 1.f}, {-1.f, -1.f}, {1.f, -1.f}};  // oben links, oben rechts, unten links, unten rechts
            for (int k = 0; k < 4; ++k) {
                const float c[3] = {d[0] + (a[0] * sg[k][0] + u[0] * sg[k][1]) * half,
                                    d[1] + (a[1] * sg[k][0] + u[1] * sg[k][1]) * half + lift,
                                    d[2] + (a[2] * sg[k][0] + u[2] * sg[k][1]) * half};
                if (!project(c, px[k], py[k])) return;
            }
            texQuad(px, py, tile, false, 1.f, alpha);
        };
        float d[3];
        daynight::sunDir(worldTime, d);
        const float SKY_DISC = 0.09f;  // ab 1.66: Sonne und Mond gleich groß (neue Texturen)
        if (d[1] > -0.3f && wxHide < 0.95f) skyDisc(d, SKY_DISC, TILE_SUN, 1.f - wxHide);  // Sonne (ab 1.72 hinter Wetterwolken blasser)
        daynight::moonDir(worldTime, d);
        if (d[1] > -0.3f && ds.night > 0.05f && wxHide < 0.95f) skyDisc(d, SKY_DISC, TILE_MOON, ds.night * (1.f - wxHide));  // Mond blendet mit der Nacht ein
        uiFlush();  // ab 1.66: sofort zeichnen - sonst landeten Sterne, Sonne und Mond erst nach der Welt, also vor den Blöcken
        glDisableVertexAttribArray(0);
    }

    // ----- Polarlichter (ab 1.69 im Winterwald, ab 1.71 in allen Biomen außer der Ascheöde) -----
    // Wehende Vorhänge am Nordhimmel. Ab 1.71 sieht jede Nacht anders aus: zu Beginn der Nacht wird eine Spielart gewürfelt
    // (Farben aus 6 Paletten, grün, violett, blau, blaugrün, grün-violett, grün-rosa, dazu Zahl, Lage, Höhe und Tempo der Bänder
    // und wo im Vorhang die Farben ineinander übergehen).
    float aurora = 0.f;
    bool auroraInit = false;
    void updateAurora(float dt) {
        if (!auroraInit) { aurora = 1.f; auroraInit = true; }
        aurora += (1.f - aurora) * std::min(1.f, dt * 0.4f);  // (die Ascheöde blendet sie in drawSky aus)
    }
    struct AurBand { float az0, span, elev, height, speed, ph, freq; };
    struct AurVariant { int n = 3; AurBand b[4]; float lo[3], mid[3], hi[3]; float split = 0.5f, amp = 1.f, hueJ = 0.f; };
    AurVariant aurVar;
    bool aurValid = false;
    float aurPrevNight = 0.f;
    int aurPalette = 0;  // (für Tests und Bilder)
    void pickAuroraVariant(int palette = -1) {
        static const float PAL[6][3][3] = {
            {{0.45f, 1.00f, 0.70f}, {0.20f, 0.85f, 0.55f}, {0.55f, 0.25f, 0.85f}},  // klassisch grün, oben violett
            {{0.78f, 0.50f, 1.00f}, {0.55f, 0.30f, 0.95f}, {0.95f, 0.35f, 0.75f}},  // violett, oben rosa
            {{0.45f, 0.80f, 1.00f}, {0.25f, 0.50f, 1.00f}, {0.55f, 0.35f, 0.95f}},  // blau
            {{0.35f, 1.00f, 0.90f}, {0.20f, 0.75f, 0.85f}, {0.30f, 0.45f, 1.00f}},  // blaugrün
            {{0.50f, 1.00f, 0.55f}, {0.55f, 0.55f, 0.95f}, {0.85f, 0.30f, 0.85f}},  // grün, Mitte violett
            {{0.55f, 1.00f, 0.60f}, {0.30f, 0.90f, 0.60f}, {1.00f, 0.38f, 0.58f}}}; // grün, oben rosa
        aurPalette = palette >= 0 ? palette % 6 : int(frand() * 6.f) % 6;
        AurVariant& v = aurVar;
        for (int c = 0; c < 3; ++c) { v.lo[c] = PAL[aurPalette][0][c]; v.mid[c] = PAL[aurPalette][1][c]; v.hi[c] = PAL[aurPalette][2][c]; }
        v.n = 2 + int(frand() * 3.f) % 3;
        for (int i = 0; i < v.n; ++i) {
            AurBand& b = v.b[i];
            b.span = 1.0f + 1.2f * frand();
            b.az0 = -1.5708f - b.span * 0.5f + (frand() - 0.5f) * 1.6f;  // um Norden herum
            b.elev = 0.20f + 0.30f * frand();
            b.height = 0.18f + 0.24f * frand();
            b.speed = (0.12f + 0.20f * frand()) * (frand() < 0.5f ? -1.f : 1.f);
            b.ph = frand() * 6.2832f;
            b.freq = 6.f + 10.f * frand();
        }
        v.split = 0.35f + 0.30f * frand();   // wo der Vorhang von der unteren in die mittlere Farbe übergeht
        v.amp = 0.70f + 0.30f * frand();     // Helligkeit dieser Nacht
        v.hueJ = (frand() - 0.5f) * 0.25f;   // leichte Farbverschiebung je Nacht
        aurValid = true;
    }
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

    // ab 1.72 Wetter: Zeitplan, Höhen der Spalten (kein Regen unter Dächern), Geräusche (Regen, Sandsturm; Schnee und Asche still)
    int weatherHere() const {
        if (noclip || pos.y < 0.f || inSulfurNow()) return -1;  // ab 1.81 in der Schwefeltiefe kein Wetter
        return weather::kindForBiome(int(world.biomeAt(int(std::floor(pos.x)), int(std::floor(pos.z)))));
    }
    // ab 1.75: Hall in Höhlen. Alle 0,3 s: über dem Kopf und an vier Stellen ringsum nach oben schauen. Ist überall eine Decke und
    // liegt man unter der Oberfläche, hallen alle Geräusche (Schritte, Abbauen, Monster); je tiefer und geschlossener, desto mehr.
    float caveCheckT = 0.f, caveReverb = 0.f;
    float caveEnclosure() const {
        const int hx = (int)std::floor(pos.x), hy = (int)std::floor(pos.y + EYE_H), hz = (int)std::floor(pos.z);
        if (hy <= 1 || hy >= CY - 2) return 0.f;
        static const int OFF[5][2] = {{0, 0}, {3, 0}, {-3, 0}, {0, 3}, {0, -3}};
        int covered = 0;
        for (const auto& o : OFF) {
            const int x = hx + o[0], z = hz + o[1];
            if (!world.loaded(x, z)) continue;
            for (int y = hy + 1; y <= std::min(CY - 1, hy + 28); ++y) {
                const uint8_t b = world.get(x, y, z);
                if (blocksLight(b) || isLiquid(b)) { ++covered; break; }
            }
        }
        if (covered < 4) return 0.f;
        // ab 1.77 nur in Höhlen, nicht unter einem Überhang oder Dach an der Oberfläche: ist ringsum (bis 16 Blöcke) irgendwo
        // auf Kopfhöhe freier Himmel, gibt es keinen Hall; liegt die Oberfläche ringsum überall hoch über dem Kopf, voller Hall
        static const int DIR[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
        int deep = 0, n = 0;
        for (const auto& d : DIR)
            for (int r : {4, 8, 12, 16}) {
                const int x = hx + d[0] * r, z = hz + d[1] * r;
                if (!world.loaded(x, z)) continue;
                const int sh = world.surfaceHeight(x, z);
                ++n;
                if (sh <= hy + 1) return 0.f;   // dort reicht der Himmel bis auf Kopfhöhe herab: kein Hall
                if (sh >= hy + 6) ++deep;
            }
        if (n == 0) return 0.f;
        const int surf = world.surfaceHeight(hx, hz);
        const float depth = std::max(0.f, std::min(1.f, float(surf - hy - 2) / 8.f));
        const float closed = float(deep) / float(n);
        return depth * closed * (covered == 5 ? 1.f : 0.6f);
    }
    float caveFogAmt = 0.f, caveFogTarget = 0.f;  // ab 1.79
    void updateCaveReverb(float dt) {
        caveCheckT -= dt;
        if (caveCheckT <= 0.f) {
            caveCheckT = 0.3f;
            const float enc = dead ? 0.f : caveEnclosure();
            caveReverb = noclip ? 0.f : enc;
            caveFogTarget = enc;  // ab 1.79: in der Höhle geht der Nebel ins Dunkle
        }
        caveFogAmt += (caveFogTarget - caveFogAmt) * std::min(1.f, dt * 1.5f);
        sfx.mixer.setReverb(caveReverb);
    }
    void updateWeather(float dt) {
        wx.update(dt, weatherMode, weatherHere(), daynight::daylightAt(worldTime));  // ab 1.73: Sandsturm nur am Tag
        float any = 0.f;
        for (int k = 0; k < weather::KINDS; ++k) any = std::max(any, wx.local[k]);
        const int px = int(std::floor(pos.x)), pz = int(std::floor(pos.z));
        if (any > 0.f || wx.level[0] + wx.level[1] + wx.level[2] + wx.level[3] > 0.f)
            wxH.update(px, pz, [&](int x, int z) { return world.loaded(x, z) ? world.surfaceHeight(x, z) : (1 << 14); }, 200);
        wxExposure = any > 0.f ? wxH.exposure(pos.x, pos.y + EYE_H, pos.z) : 0.f;
        const float amb = sfx.cat[SoundSystem::SC_WEATHER];  // ab 1.73 eigener Regler (vorher Umgebung) und leiser
        sfx.mixer.setLoopTargetN(1, wx.local[weather::RAIN] * wxExposure * 0.36f * amb);
        sfx.mixer.setLoopTargetN(2, wx.local[weather::SAND] * wxExposure * 0.45f * amb);
    }
    // Grauer Himmel im Aschebiom (ab 1.43): Ziel aus 5 Stichproben um den Spieler (alle 0,3 s), weich über die Zeit angeglichen
    float ashSky = 0.f, ashSkyTarget = 0.f;
    double ashSkyNext = 0.0;
    bool ashSkyInit = false;
    void updateAshSky(float dt) {
        if (inSulfurNow()) { ashSky = ashSkyTarget = 0.f; return; }  // ab 1.82: in der Schwefeltiefe kein grauer Aschehimmel
        if (clockT >= ashSkyNext || !ashSkyInit) {
            ashSkyNext = clockT + 0.3;
            const int x = (int)std::floor(pos.x), z = (int)std::floor(pos.z);
            ashSkyTarget = (2.f * world.ashSkyAt(x, z) + world.ashSkyAt(x + 24, z) + world.ashSkyAt(x - 24, z) +
                            world.ashSkyAt(x, z + 24) + world.ashSkyAt(x, z - 24)) / 6.f;
            if (!ashSkyInit) { ashSky = ashSkyTarget; ashSkyInit = true; }
        }
        ashSky += (ashSkyTarget - ashSky) * std::min(1.f, dt * 0.6f);
    }
    float wxFogMul = 1.f, wxLight = 1.f, wxCloud = 1.f, wxHide = 0.f;  // ab 1.72, je Bild aus dem Wetter
    static constexpr float WX_ALPHA[weather::KINDS] = {0.42f, 0.95f, 0.92f, 0.34f};  // Deckkraft der Teilchen
    static int wxTile(int k) { static const int T[weather::KINDS] = {TILE_WX_RAIN, TILE_WX_SNOW, TILE_WX_ASH, TILE_WX_SAND}; return T[k]; }
    // Teilchen aller sichtbaren Wetterarten (je Art ein Bereich in wxV); start/cnt für das Zeichnen
    void buildWeatherVerts(const V3& cam, const V3& look, const V3& up, int start[weather::KINDS], int cnt[weather::KINDS]) {
        wxV.clear();
        V3 r = cross(look, up);
        float rl = std::sqrt(r.x * r.x + r.z * r.z);
        if (rl < 1e-4f) { r = V3{1, 0, 0}; rl = 1.f; }
        for (int k = 0; k < weather::KINDS; ++k) {
            start[k] = int(wxV.size());
            weather::build(wxV, k, wx.local[k], clockT, cam.x, cam.y, cam.z, r.x / rl, r.z / rl, wxH, wxTile(k), ATLAS_N, 1.f);
            cnt[k] = int(wxV.size()) - start[k];
        }
    }
    void drawWeather(const V3& cam, const V3& look, const V3& up) {
        if (wxHide <= 0.01f) return;
        int start[weather::KINDS], cnt[weather::KINDS];
        buildWeatherVerts(cam, look, up, start, cnt);
        if (wxV.empty()) return;
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &wxV[0].x);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &wxV[0].u);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &wxV[0].shade);
        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &wxV[0].torch);
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &wxV[0].sky);
        for (int k = 0; k < weather::KINDS; ++k) {
            if (cnt[k] == 0) continue;
            glUniform1f(uAlpha, WX_ALPHA[k] * std::min(1.f, wx.local[k] * 1.5f));
            glDrawArrays(GL_TRIANGLES, start[k], cnt[k]);
        }
        glUniform1f(uAlpha, 1.f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
    }
    void render() {
        statDraws = 0; statTris = 0; statChunksDrawn = 0;  // ab 1.96 (Leistungsanzeige)
        glViewport(insL, insB, W, H);  // ab 1.73 sicherer Bereich
        beginWorldTarget();  // ab 1.79 Renderqualität
        daynight::State ds = daynight::state(worldTime);
        sulfurView = inSulfurNow();
        if (sulfurView) sulfurSky(ds);  // ab 1.81 Schwefeltiefe: grüner Himmel, kein Tag und keine Nacht
        // ab 1.72 Wetter: Himmel und Nebel grauer bzw. staubig, Nebel näher, etwas dunkler; Sonne, Mond und Sterne verblassen
        if (sulfurView) { wxFogMul = wxLight = wxCloud = 1.f; }  // ab 1.82: dort kein Wetter, das den Himmel grau färbt
        else weather::applySky(wx.local, ds.sky, ds.zenith, wxFogMul, wxLight, wxCloud);
        for (int i = 0; i < 3; ++i) ds.amb[i] *= wxLight;
        wxHide = sulfurView ? 0.f : wx.strongest();
        ds.glowAmt *= 1.f - wxHide;
        float skyC[3] = {ds.sky[0], ds.sky[1], ds.sky[2]};
        if (ashSky > 0.001f) {  // Richtung Grau, nachts entsprechend dunkler (Helligkeit des normalen Himmels bleibt die Grundlage)
            const float lum = 0.30f * skyC[0] + 0.59f * skyC[1] + 0.11f * skyC[2];
            const float g = lum * 0.82f;
            const float gc[3] = {g, g * 0.99f, g * 1.01f};
            for (int i = 0; i < 3; ++i) skyC[i] += (gc[i] - skyC[i]) * ashSky;
        }
        const float* sky = skyC;
        // ab 1.79 unter Wasser: naher blauer Nebel statt Himmel (Farbe nach Tageslicht, mit Nachtsicht heller)
        const uint8_t eyeB = world.get((int)std::floor(pos.x), (int)std::floor(pos.y + EYE_H), (int)std::floor(pos.z));
        // ab 1.94: Kopf in Lava wie unter Wasser, nur mit glühend orangem Nebel nach gut zwei Blöcken: durch Wände sieht man nichts mehr
        const bool underL = isLava(eyeB) && !dead;
        const bool underW = eyeB == WATER || underL;
        const float nvNow = nightVision();
        float waterFog[3] = {0.045f, 0.18f, 0.27f};
        for (int i = 0; i < 3; ++i) waterFog[i] *= (0.22f + 0.78f * ds.dl) * wxLight + nvNow * 0.5f;
        if (underL) { waterFog[0] = 0.86f; waterFog[1] = 0.33f; waterFog[2] = 0.05f; }
        if (underW) glClearColor(waterFog[0], waterFog[1], waterFog[2], 1.f);
        else glClearColor(sky[0], sky[1], sky[2], 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        V3 eye{pos.x, pos.y + EYE_H, pos.z};  // echte Augenposition (Zielen, Fadenkreuz)
        // Kamera wippt beim Laufen leicht: etwas auf und ab, seitlich und mit minimaler Neigung
        const V3 fwd = forward();
        const V3 rgt = normalize(cross(fwd, V3{0, 1, 0}));
        const float bs = std::sin(bobPhase), ba = std::fabs(bs);
        V3 cam = eye;
        cam.y += -ba * 0.040f * bobAmp - landDip;
        cam = cam + rgt * (bs * 0.020f * bobAmp);
        const float roll = bs * 0.008f * bobAmp;
        const V3 up = normalize(V3{0, 1, 0} * std::cos(roll) + rgt * std::sin(roll));
        V3 look = fwd;  // Blickrichtung der Kamera (von vorn: zurück auf den Spieler)
        if (thirdPersonOn() && !dead) {  // ab 1.61: Kamera hinter dem Spieler; ab 1.62 auch vor ihm
            cam = thirdPersonCam(eye, fwd, camMode == 2);
            if (camMode == 2) look = fwd * -1.f;
        }
        float proj[16], view[16], mvp[16];
        perspective(proj, float(fovDeg) * 3.14159265f / 180.f, float(W) / float(H), 0.1f, std::max(300.f, viewR * 16.f + 120.f));  // ab 1.64 Sichtfeld einstellbar
        lookAt(view, cam, cam + look, up);
        mul(mvp, proj, view);
        computeLook(ds);  // ab 2.04
        if (!underW) drawSky(ds, proj, look, up, cam.y);
        std::copy(mvp, mvp + 16, frameMvp);  // ab 1.67: für Schadenszahlen und Wegpunkte in der Oberfläche
        // ab 1.82: gezeichnet wird relativ zu einem Bezugspunkt nahe der Kamera (genau auch weit vom Ursprung)
        rOrg[0] = std::floor(cam.x / 16.f) * 16.f; rOrg[2] = std::floor(cam.z / 16.f) * 16.f;
        const V3 camR{cam.x - rOrg[0], cam.y, cam.z - rOrg[2]};
        float mvpR[16];
        { float viewR[16]; lookAt(viewR, camR, camR + look, up); mul(mvpR, proj, viewR); }

        // Welt
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glUseProgram(progWorld);
        glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
        glUniform1f(uFade, 1.f);
        glUniformMatrix4fv(uMvp, 1, GL_FALSE, mvpR);
        posOffWorld();
        glUniform3f(uCam, camR.x, camR.y, camR.z);
        glUniform3f(uTint, 1.f, 1.f, 1.f);
        glUniform4f(uHand, pos.x - rOrg[0], pos.y + 1.2f, pos.z - rOrg[2], !dead ? handLightKind() : 0.f);
        setGhostLights(true);
        glUniform1f(uFog, fogEnd() * wxFogMul * (sulfurView ? sulfurFogMul(cam.y) : 1.f));  // ab 1.72 Wetter: Nebel näher (Sandsturm sehr nah); ab 1.81 Schwefeltiefe dichter, unten am dichtesten
        glUniform3f(uSky, sky[0], sky[1], sky[2]);
        glUniform3f(uAmb, ds.amb[0], ds.amb[1], ds.amb[2]);
        glUniform1f(uAlpha, 1.f);
        applyLookWorld();  // ab 2.04
        {   // ab 1.79: Höhlennebel, Unterwasser, Leuchtmaske nur auf markierten Flächen
            glUniform1f(uTime, float(std::fmod(clockT, 3600.0)));
            glUniform3f(uCaveFog, 0.032f + 0.30f * nvNow, 0.027f + 0.29f * nvNow, 0.024f + 0.33f * nvNow);  // dunkel bräunlich
            glUniform1f(uCamOpen, 1.f - std::min(1.f, caveFogAmt * 1.6f));
            glUniform3f(uWaterFog, waterFog[0], waterFog[1], waterFog[2]);
            glUniform1f(uUnder, underW ? 1.f : 0.f);
            glUniform1f(uWater, 0.f);
            glUniform1f(uEmitAll, 0.f);
            glUniform1f(uCut, 0.5f);
            if (underW) glUniform1f(uFog, underL ? LAVA_VIEW : std::min(fogEnd(), 60.f + 30.f * nvNow));  // unter Wasser: ab 1.91 dreimal so weit (vorher 20 Blöcke); ab 1.94 in Lava gut zwei Blöcke
        }
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, tex);
        glUniform1i(uTexW, 0);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);
        glEnableVertexAttribArray(4);
        int pcx, pcz;
        playerChunk(pcx, pcz);
        const Frustum frustum(mvp);  // nur zeichnen, was im Blickfeld liegt (je Chunk und Höhenabschnitt)
        computeVisibleSections(frustum, cam, pcx, pcz);  // ab 1.64: Verdeckungsprüfung (Höhlen, Hinter-dem-Berg)
        beginChunks();
        // ab 1.96 zwei Durchgänge: erst alle ganz deckenden Flächen mit dem Programm ohne discard (frühe Tiefenprüfung bleibt
        // wirksam), dann Laub, Glas und Pflanzen mit Alpha-Test. Das zweite Programm bekommt dieselben Uniform-Werte.
        static std::vector<std::pair<const GpuChunk*, std::array<int, 3>>> todo, fading;
        todo.clear(); fading.clear();
        const bool lodNow = lodWasActive;  // ab 1.99: echte Chunks, die gerade mit dem LOD überblenden, kommen extra
        for (auto& o : offsets) {
            const int cx = pcx + o.first, cz = pcz + o.second;
            auto it = gpu.find(ckey(cx, cz));
            if (it == gpu.end() || it->second.count == 0) continue;
            if (lodNow && it->second.realA < 1.f) continue;
            const uint8_t sm = sectionMask(cx, cz);
            if (!sm) continue;
            if (!frustum.box(cx * 16.f, 0.f, cz * 16.f, cx * 16.f + 16.f, float(CY), cz * 16.f + 16.f)) continue;  // ganzer Chunk außerhalb
            todo.push_back({&it->second, {cx, cz, int(sm)}});
            ++statChunksDrawn;
        }
        if (lodNow)
            for (auto& kv : gpu) {
                const GpuChunk& g = kv.second;
                if (g.realA <= 0.f || g.realA >= 1.f) continue;
                const int cx = int(kv.first >> 32), cz = int(int32_t(uint32_t(kv.first & 0xffffffffu)));
                if (!frustum.box(cx * 16.f, 0.f, cz * 16.f, cx * 16.f + 16.f, float(CY), cz * 16.f + 16.f)) continue;
                uint8_t sm = sectionMask(cx, cz);
                if (!sm) sm = 0xFF;
                fading.push_back({&g, {cx, cz, int(sm)}});
                ++statChunksDrawn;
            }
        const bool twoPass = progSolid != 0;
        if (twoPass) {
            glUseProgram(progSolid);
            syncSolidUniforms();
            dcPosOff = uSolidPosOff; dcFade = uSolidFade;
        }
        for (auto& t : todo) statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 0) / 3;
        if (twoPass) { glUseProgram(progWorld); dcPosOff = uPosOff; dcFade = uFade; }
        for (auto& t : todo) statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 1) / 3;
        if (!fading.empty()) {  // ab 1.99: Pixel mit Blue-Noise-Wert unter realA zeigen den echten Chunk, der Rest das LOD
            glUniform1f(uDith, 1.f); glUniform1f(uDLo, 0.f);
            for (auto& t : fading) {
                glUniform1f(uDHi, t.first->realA);
                statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 0) / 3;
                statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 1) / 3;
            }
            glUniform1f(uDith, 0.f); glUniform1f(uDHi, 1.f);
        }
        lodDraw(frustum);  // ab 1.99 ferne Landschaft
        endChunks();
        glUniform1f(uEmitAll, 1.f);  // ab 1.79: Tiere, Teilchen, Gegenstände lesen die Leuchtmaske immer (Augen)
        drawShadows(frustum);  // ab 1.79

        // Abbau-Partikel: Bruchstücke des Blocks, fallen kurz und schrumpfen
        if (!particles.empty() || !drops.empty() || fishing) {
            glDisable(GL_CULL_FACE);
            V3 f = forward();
            V3 sR = normalize(cross(f, V3{0, 1, 0})), uU = cross(sR, f);
            pv.clear();
            for (auto& q : particles) {
                float sz = q.size * std::min(1.f, q.life * 3.f);
                V3 a = sR * sz, b = uU * sz;
                float du = 0.25f / ATLAS_N * 0.96f;
                float u1 = q.u0 + du, v1 = q.v0 + du;
                V3 c0 = q.p - a - b, c1 = q.p + a - b, c2 = q.p + a + b, c3 = q.p - a + b;
                Vertex q0{c0.x, c0.y, c0.z, q.u0, v1, q.lt, q.tl, q.lt}, q1{c1.x, c1.y, c1.z, u1, v1, q.lt, q.tl, q.lt},
                       q2{c2.x, c2.y, c2.z, u1, q.v0, q.lt, q.tl, q.lt}, q3{c3.x, c3.y, c3.z, q.u0, q.v0, q.lt, q.tl, q.lt};
                pv.insert(pv.end(), {q0, q1, q2, q0, q2, q3});
            }
            if (fishing) {  // Angelhaken (ab 1.45): Bild wie ein liegender Gegenstand, halb im Wasser; beißt etwas an, wird er hinabgezogen
                const bool bite = clockT >= fishCatchAt;
                const float t = float(clockT);
                const float dy = bite ? -0.22f - 0.05f * std::sin(t * 18.f) : 0.015f * std::sin(t * 2.5f);
                const int tile = TILE_HOOK;
                const float invN = 1.f / ATLAS_N, e = 0.02f;
                const float tu0 = ((tile % ATLAS_N) + e) * invN, tu1 = ((tile % ATLAS_N) + 1 - e) * invN;
                const float tv0 = ((tile / ATLAS_N) + e) * invN, tv1 = ((tile / ATLAS_N) + 1 - e) * invN;
                const float hs = 0.18f;
                const V3 a = sR * hs, b = uU * hs, ctr = V3{bobber.x, bobber.y - 0.02f + hs * 0.6f + dy, bobber.z};
                const V3 c0 = ctr - a - b, c1 = ctr + a - b, c2 = ctr + a + b, c3 = ctr - a + b;
                Vertex q0{c0.x, c0.y, c0.z, tu0, tv1, 1.f, 0.f}, q1{c1.x, c1.y, c1.z, tu1, tv1, 1.f, 0.f},
                       q2{c2.x, c2.y, c2.z, tu1, tv0, 1.f, 0.f}, q3{c3.x, c3.y, c3.z, tu0, tv0, 1.f, 0.f};
                pv.insert(pv.end(), {q0, q1, q2, q0, q2, q3});
            }
            for (const ItemDrop& dr : drops) {  // Gegenstände am Boden: schwebendes Symbol, das leicht auf und ab wippt
                const int tile = iconTile(dr.type, dr.dmg);
                const float invN = 1.f / ATLAS_N, e = 0.02f;
                const float tu0 = ((tile % ATLAS_N) + e) * invN, tu1 = ((tile % ATLAS_N) + 1 - e) * invN;
                const float tv0 = ((tile / ATLAS_N) + e) * invN, tv1 = ((tile / ATLAS_N) + 1 - e) * invN;
                const float bob = 0.14f + 0.05f * std::sin(float(clockT) * 2.6f + dr.phase), hs = 0.20f;
                const float ta = tickAlpha();  // ab 1.55 zwischen den Welttakten weich bewegt
                const V3 dp = dr.hasPrev ? dr.pp + (dr.p - dr.pp) * ta : dr.p;
                const V3 a = sR * hs, b = uU * hs, ctr = dp + V3{0.f, bob, 0.f};
                const V3 c0 = ctr - a - b, c1 = ctr + a - b, c2 = ctr + a + b, c3 = ctr - a + b;
                Vertex q0{c0.x, c0.y, c0.z, tu0, tv1, 1.f, 0.f}, q1{c1.x, c1.y, c1.z, tu1, tv1, 1.f, 0.f},
                       q2{c2.x, c2.y, c2.z, tu1, tv0, 1.f, 0.f}, q3{c3.x, c3.y, c3.z, tu0, tv0, 1.f, 0.f};
                pv.insert(pv.end(), {q0, q1, q2, q0, q2, q3});
            }
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].sky);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)pv.size());
        }

        {   // ab 1.79 Schmetterlinge, Glühwürmchen, Vögel: ein Zeichenaufruf
            const V3 f = forward();
            const V3 sR = normalize(cross(f, V3{0, 1, 0})), uU = cross(sR, f);
            buildCritters(sR, uU);
            if (!critterV.empty()) {
                glDisable(GL_CULL_FACE);
                glBindVertexArray(0);
                glBindBuffer(GL_ARRAY_BUFFER, 0);
                for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
                glDisableVertexAttribArray(5); glDisableVertexAttribArray(6);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &critterV[0].x);
                glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &critterV[0].u);
                glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &critterV[0].shade);
                glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &critterV[0].torch);
                glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &critterV[0].sky);
                glDrawArrays(GL_TRIANGLES, 0, (GLsizei)critterV.size());
            }
            if (!puffV.empty()) {  // ab 1.81 Nebel über dem Sud: weich überblendet, ohne Tiefe zu schreiben
                glDisable(GL_CULL_FACE);
                glBindVertexArray(0);
                glBindBuffer(GL_ARRAY_BUFFER, 0);
                for (int i = 0; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
                glDisableVertexAttribArray(5); glDisableVertexAttribArray(6);
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
                glUniform1f(uCut, 0.01f);
                glUniform1f(uAlpha, 0.45f);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &puffV[0].x);
                glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &puffV[0].u);
                glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &puffV[0].shade);
                glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &puffV[0].torch);
                glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &puffV[0].sky);
                glDrawArrays(GL_TRIANGLES, 0, (GLsizei)puffV.size());
                glUniform1f(uAlpha, 1.f);
                glUniform1f(uCut, 0.5f);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
        }
        drawWeather(cam, look, up);  // ab 1.72

        // Risse auf dem Block, der gerade abgebaut wird (10 Stufen je nach Fortschritt)
        if (mbValid && mbProg > 0.f && !invOpen) {
            int stage = std::min(9, int(mbProg * 10.f));
            int tile = TILE_CRACK0 + stage;
            const float invN = 1.f / ATLAS_N, eu = 0.01f;
            float u0 = ((tile % ATLAS_N) + eu) * invN, u1 = ((tile % ATLAS_N) + 1 - eu) * invN;
            float v0 = ((tile / ATLAS_N) + eu) * invN, v1 = ((tile / ATLAS_N) + 1 - eu) * invN;
            const float e = 0.003f;
            Box sb{0.f, 0.f, 0.f, 1.f, 1.f, 1.f};  // Risse nur auf der Form kleiner Blöcke
            world.shapeAt(mbx, mby, mbz, world.get(mbx, mby, mbz), sb);
            const float rx = float(mbx) - rOrg[0], rz = float(mbz) - rOrg[2];  // ab 1.82 relativ zum Bezugspunkt (posOff 0)
            float xs[2] = {rx + sb.x0 - e, rx + sb.x1 + e}, ys[2] = {mby + sb.y0 - e, mby + sb.y1 + e}, zs[2] = {rz + sb.z0 - e, rz + sb.z1 + e};
            glUniform3f(uPosOff, 0.f, 0.f, 0.f);
            static const int quad[6][4] = {{0, 2, 6, 4}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 5, 7, 6}};
            const float cu[4] = {u0, u1, u1, u0}, cv[4] = {v0, v0, v1, v1};
            pv.clear();
            for (auto& q : quad) {
                Vertex vv[4];
                for (int k = 0; k < 4; ++k) {
                    int i = q[k];
                    vv[k] = Vertex{xs[i & 1], ys[(i >> 1) & 1], zs[(i >> 2) & 1], cu[k], cv[k], 1.f, 0.f};
                }
                pv.insert(pv.end(), {vv[0], vv[1], vv[2], vv[0], vv[2], vv[3]});
            }
            glDisable(GL_CULL_FACE);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            glUniform1f(uAlpha, 0.8f);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].x);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].u);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].shade);
            glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].torch);
            glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), &pv[0].sky);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)pv.size());
            glUniform1f(uAlpha, 1.f);
            glDepthMask(GL_TRUE);
            posOffWorld();
        }

        // Zielmarkierung: Block, auf den das Fadenkreuz zeigt (wichtig, da Abbauen/Setzen nur per Button geht)
        if (!invOpen) {
            V3 fw = forward();
            RayHit hh = world.raycast(eye.x, eye.y, eye.z, fw.x, fw.y, fw.z, 6.f);
            int lqx, lqy, lqz;  // kein fester Block in Reichweite, aber Wasser/Lava: dorthin würde ein Block gesetzt
            const Stack& selSt = inv.slots[selected];
            const bool liqTarget = !hh.hit && !selSt.empty() && isBlockType(selSt.type) && placeTarget(hh, lqx, lqy, lqz);
            if (liqTarget) { hh.x = lqx; hh.y = lqy; hh.z = lqz; }
            if (hh.hit || liqTarget) {
                const float e = 0.004f;
                Box sb{0.f, 0.f, 0.f, 1.f, 1.f, 1.f};  // kleine Blöcke (Fackel, Setzling, Leiter ...): Rahmen nur um ihre Form
                if (hh.hit) world.shapeAt(hh.x, hh.y, hh.z, world.get(hh.x, hh.y, hh.z), sb);
                const float rx = float(hh.x) - rOrg[0], rz = float(hh.z) - rOrg[2];  // ab 1.82 relativ zum Bezugspunkt
                float x0 = rx + sb.x0 - e, x1 = rx + sb.x1 + e, y0 = hh.y + sb.y0 - e, y1 = hh.y + sb.y1 + e, z0 = rz + sb.z0 - e, z1 = rz + sb.z1 + e;
                float cv[24];
                for (int i = 0; i < 8; ++i) {
                    cv[i * 3] = (i & 1) ? x1 : x0;
                    cv[i * 3 + 1] = (i & 2) ? y1 : y0;
                    cv[i * 3 + 2] = (i & 4) ? z1 : z0;
                }
                static const uint16_t faces[36] = {0,2,6, 0,6,4, 1,3,7, 1,7,5, 0,1,5, 0,5,4,
                                                   2,3,7, 2,7,6, 0,1,3, 0,3,2, 4,5,7, 4,7,6};
                static const uint16_t edges[24] = {0,1, 2,3, 4,5, 6,7, 0,2, 1,3, 4,6, 5,7, 0,4, 1,5, 2,6, 3,7};
                glUseProgram(progLine);
                glUniformMatrix4fv(uLMvp, 1, GL_FALSE, mvpR);
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDisable(GL_CULL_FACE);
                glDepthMask(GL_FALSE);
                glBindBuffer(GL_ARRAY_BUFFER, 0);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, cv);
                (void)faces;  // ab 1.72 keine weiße, durchsichtige Fläche mehr: nur eine dünne schwarze Umrandung an allen Kanten
                glLineWidth(std::max(1.f, std::floor(float(H) / 540.f)));
                glUniform4f(uLColor, 0.f, 0.f, 0.f, 0.90f);
                glDrawElements(GL_LINES, 24, GL_UNSIGNED_SHORT, edges);
                glLineWidth(1.f);
                glDepthMask(GL_TRUE);
                glUseProgram(progWorld);
                glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
                glUniform1f(uFade, 1.f);
            }
        }

        drawMobs(frustum);  // Tiere (vor dem Wasser, damit es sie überdeckt)
        if (!lowPerf && !sulfurView) drawClouds(mvp, cam);  // ab 1.81 nicht in der Schwefeltiefe  // Wolken (eine Schicht) an der Baugrenze (ab 1.67 nicht im Leistungsmodus)

        // Wasser: halbtransparent, von fern nach nah, ohne Tiefenschreiben; ab 1.66 mit Rückseiten-Culling
        // (jede Wasserfläche hat ihre Rückseite als eigene Dreiecke: Oberfläche von oben, Unterseite von unten)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glEnable(GL_CULL_FACE);
        glUniform1f(uAlpha, 0.80f);  // Wasser: weniger durchsichtig (bis 1.25: 0,65)
        glUniform1f(uWater, 1.f);    // ab 1.79 tiefes Wasser dunkler und dichter
        glUniform1f(uEmitAll, 0.f);
        beginChunks();
        auto waterOne = [&](int cx, int cz, const GpuChunk& g, uint8_t sm) {
            const bool part = lodNow && g.realA < 1.f;  // ab 1.99 überblendender Chunk: Wasser ebenso
            if (part) { glUniform1f(uDith, 1.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, g.realA); }
            statTris += drawChunk(frustum, cx, cz, g, sm, 2) / 3;
            if (part) { glUniform1f(uDith, 0.f); glUniform1f(uDHi, 1.f); }
        };
        for (auto& t : fading) if (t.first->wcount) waterOne(t.second[0], t.second[1], *t.first, uint8_t(t.second[2]));  // (weiter weg: zuerst)
        for (auto o = offsets.rbegin(); o != offsets.rend(); ++o) {
            const int cx = pcx + o->first, cz = pcz + o->second;
            auto g = gpu.find(ckey(cx, cz));
            if (g == gpu.end() || g->second.wcount == 0) continue;
            if (lodNow && g->second.realA < 1.f) continue;
            const uint8_t sm = sectionMask(cx, cz);
            if (!sm) continue;
            waterOne(cx, cz, g->second, sm);
        }
        endChunks();
        glUniform1f(uWater, 0.f);
        glDepthMask(GL_TRUE);


        // ab 1.70 Vorschaubild der Welt: beim Verlassen übers Menü und sonst einmal je Minute (nach der Welt, vor Hand und Bedienelementen)
        if (curSlot >= 0 && worldInit && !dead && (menuAfterThumb || clockT >= thumbNextT)) {
            if (thumbNextT == 0.0 && !menuAfterThumb) thumbNextT = clockT + 8.0;  // nicht gleich beim Betreten (Chunks laden noch)
            else { captureThumb(); thumbNextT = clockT + 60.0; }
        }
        if (!invOpen && !dead && !thirdPersonOn()) draw3DHand(sky);  // Gegenstand in der Hand, räumlich, vor allem anderen
        endWorldTarget();  // ab 1.79

        // Bedienelemente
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

        {
            const uint8_t eyeB = world.get((int)std::floor(eye.x), (int)std::floor(eye.y), (int)std::floor(eye.z));
            if (eyeB == WATER) rect(0, 0, (float)W, (float)H, 0.1f, 0.3f, 0.7f, 0.12f);   // Unterwasser-Tönung (ab 1.79 schwächer: der Nebel macht den Rest)
            else if (eyeB == OIL) rect(0, 0, (float)W, (float)H, 0.03f, 0.02f, 0.04f, 0.88f);  // ab 1.69 im Erdöl: fast schwarz
            else if (eyeB == SUD) rect(0, 0, (float)W, (float)H, 0.42f, 0.70f, 0.08f, 0.72f);  // ab 1.81 im Schwefelsud: giftgrün
            else if (eyeB == SULFUR_MIST_B) rect(0, 0, (float)W, (float)H, 0.30f, 0.52f, 0.10f, 0.92f);  // ab 1.81 im Schwefelloch: dichter Nebel
            else if (isLava(eyeB)) rect(0, 0, (float)W, (float)H, 0.95f, 0.35f, 0.05f, 0.85f);  // in der Lava: fast nur noch Glut
            if (portalFade > 0.f) rect(0, 0, (float)W, (float)H, 0.30f, 0.52f, 0.10f, std::min(1.f, portalFade * 1.3f));  // ab 1.81 Übergang durchs Schwefelloch
        }
        if (burnT > 0.f && !dead) {  // man brennt: flackernder Glutrand unten
            const float fl = 0.22f + 0.08f * std::sin(float(clockT) * 17.f);
            rect(0, H * 0.72f, (float)W, H * 0.28f, 1.f, 0.45f, 0.05f, fl);
            rect(0, H * 0.86f, (float)W, H * 0.14f, 1.f, 0.30f, 0.02f, fl);
        }
        if (hurtFlash > 0.f) rect(0, 0, (float)W, (float)H, 0.85f, 0.f, 0.f, 0.35f * hurtFlash);  // Schaden: kurz rot

        uiFade = 1.f - 0.75f * float(uiTransPct) / 100.f;  // ab 1.69: Transparenz der Oberfläche (Optionen > Grafik)
        if (dead) {
            drawDeathScreen();
        } else if (!invOpen) {
            float cx = W * 0.5f, cy = H * 0.5f, s = H * 0.012f * hudK();
            rect(cx - s * 2, cy - s * 0.25f, s * 4, s * 0.5f, 1, 1, 1, 0.8f);
            rect(cx - s * 0.25f, cy - s * 2, s * 0.5f, s * 4, 1, 1, 1, 0.8f);

            // Springen (Pfeil nach oben): grau, heller solange gedrückt
            if (riding >= 0) { if (!ridingRaft()) drawAltitudeControl(); drawExitButton(); }  // ab 1.61 im Ballon: Höhensteuerung statt Springen, Aussteigen (ab 1.74 Floß: nur Aussteigen)
            else if (noclip && !seated) drawAltitudeControl();  // ab 1.70 Noclip: steigen und sinken
            else if (seated) drawExitButton();  // ab 1.69 sitzend: Aufstehen
            else {   // Sprung-Knopf (Pixelbild nach Vorlage), halb durchsichtig; gedrückt etwas deutlicher
                const float js = jumpR() * 2.f;
                texRect(jumpX() - jumpR(), jumpY() - jumpR(), js, js, TILE_JUMP, heldRole(Touch::JUMP) ? 0.80f : 0.50f);
            }
            if (showEatBtn()) drawEatButton();  // ab 1.76
            if (showWaterBtn()) drawWaterButton();  // ab 1.80
            drawHotbar();
            if (!godImmortal) { drawHearts(); drawAirBar(); }  // unsterblich: keine Herzen, keine Rüstungs- und Luftanzeige; ab 1.94 auch kein Manabalken (Mana ist dann unendlich)
            drawBossBar();  // ab 1.75 Spinnenkönigin

            const float joyR = H * 0.15f * hudK();
            for (auto& tc : touches) {
                if (!tc.active || tc.role != Touch::MOVE) continue;
                float dx = tc.x - tc.sx, dy = tc.y - tc.sy;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len > joyR) { dx *= joyR / len; dy *= joyR / len; }
                circle(tc.sx, tc.sy, joyR, 1, 1, 1, 0.15f);
                circle(tc.sx + dx, tc.sy + dy, H * 0.06f * hudK(), 1, 1, 1, 0.4f);
            }
        } else if (mapOpen) {
            beginPanelXf(); drawMap(); endPanelXf();  // ab 1.56: Karte statt Inventar (ab 1.92 mit der Größe der Anzeige)
        } else {
            beginPanelXf(); drawInventory(); endPanelXf();
        }
        if (!dead) drawBagButton();
        if (!dead && invOpen && !mapOpen) { drawCameraButton(); drawHandbookButton(); drawOptionsButton(); }  // nur bei geöffnetem Inventar wählbar (Handbuch ab 1.72, Einstellungen ab 1.73)
        if (!invOpen && !dead && showCoords) drawCoords();
        if (!invOpen) { drawDmgNums(); drawWaypointsWorld(); if (mpActive()) mpDrawNames(); }  // ab 1.67, ab 2.03 Namen der Mitspieler
        mpDrawNote();
        if (showClock && !dead) drawClock();
        if (showFps) drawFps();
        if (showPerf && !dead && !invOpen) drawPerf(); else perfBox[2] = 0.f;  // ab 1.96 (nicht bei offenem Inventar: dort liegen Knöpfe)
        if (invOpen) { drawMenuButton(); if (!mapOpen) drawMapButton(); }
        drawPadFocus();
        uiFlush();
        uiFade = 1.f;
        glDisableVertexAttribArray(0);
    }

    void frame() {
        if (g_audioLost.exchange(false) && astream) { closeAudio(); startAudio(); }  // ab 1.72: Ausgabe gewechselt
        double t = now();
        if (focused) watchAudio(t);  // ab 1.94
        float dt = float(t - lastT);
        lastT = t;
        if (dt > 0.05f) dt = 0.05f;
        EGLint w = 0, h = 0;
        eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
        eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
        if (t >= insetsNextT) { insetsNextT = t + 2.0; queryInsets(); }  // ab 1.73 (Leisten können sich ändern)
        if (w > 0 && h > 0) {
            if (insL + insR >= w / 2 || insT + insB >= h / 2) insL = insT = insR = insB = 0;  // unplausibel: ganzer Bildschirm
            W = std::max(1, int(w) - insL - insR); H = std::max(1, int(h) - insT - insB);
        }
        if (insL || insT || insR || insB) {  // Ränder schwarz, gezeichnet wird nur im sicheren Bereich
            glDisable(GL_SCISSOR_TEST);
            glViewport(0, 0, w, h);
            glClearColor(0.f, 0.f, 0.f, 1.f);
            glClear(GL_COLOR_BUFFER_BIT);
            glEnable(GL_SCISSOR_TEST);
            glScissor(insL, insB, W, H);
        } else {
            glDisable(GL_SCISSOR_TEST);
        }
        padFrame(dt);
        if (mode == Mode::PLAY) {
            if (needsSave && t - lastSaveT > 30.0) saveGame();  // Autosave alle 30 s nach Änderungen
            const double t1 = now();
            update(dt);
            updateMusic(dt);
            mpFrame(dt);  // ab 2.03 Mehrspieler
            if (mpHostOnStart && worldInit && mode == Mode::PLAY) { mpHostOnStart = false; mpHostStart(); }
            const double t2 = now();
            stream();
            const double t3 = now();
            if (mpActive()) mpUploadSkins();
            render();
            perfAdd(t - perfLastFrameT, t2 - t1, t3 - t2, now() - t3);  // ab 1.96 Leistungsanzeige
            perfLastFrameT = t;
            if (menuAfterThumb) goMenu();  // ab 1.70: Vorschaubild ist aufgenommen
        } else {
            setSwimLoop(0.f);  // im Menü kein Schwimmgeräusch
            sfx.mixer.setLoopTargetN(1, 0.f); sfx.mixer.setLoopTargetN(2, 0.f);  // ab 1.72 auch kein Wetter
            sfx.mixer.setReverb(0.f);  // ab 1.75 kein Hall im Menü
            if (mode == Mode::LOADING) updateLoading();
            mpFrame(dt);  // ab 2.03: Verbindung auch im Menü (Beitreten, Gastgeber im Handbuch)
            if (mpRole == MP_HOST && gameOverlay()) { mpHostBackgroundTick(dt); stream(); }  // die Welt läuft für die Mitspieler weiter
            renderMenu();
        }
        uiFlush();  // ab 1.65: Rest der Oberfläche
        eglSwapBuffers(dpy, surf);
        limitFps();
    }

    // ab 1.47: FPS-Limit (30..120). Nach dem Bild so lange warten, bis die Bildzeit erreicht ist;
    // bei 120 bestimmt wie bisher nur das Display (VSync) die Rate.
    double nextFrameT = 0.0;
    void limitFps() {
        if (fpsLimit >= FPS_MAX) { nextFrameT = 0.0; return; }
        const double period = 1.0 / double(std::max(FPS_MIN, fpsLimit));
        double t = now();
        if (nextFrameT <= 0.0 || t - nextFrameT > period * 2.0) nextFrameT = t;  // Neustart oder weit zurück: nicht nachholen
        nextFrameT += period;
        const double wait = nextFrameT - t;
        if (wait > 0.0005) usleep(useconds_t(wait * 1e6));
    }

    // ----- Touch -----
    static float dist(float ax, float ay, float bx, float by) {
        return std::sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
    }

    Touch* findTouch(int id) {
        for (auto& t : touches)
            if (t.active && t.id == id) return &t;
        return nullptr;
    }

    void touchDown(int id, float x, float y) {
        if (mode == Mode::MENU) { menuTap(x, y); return; }
        if (mode == Mode::WORLDS) { worldsTap(x, y); return; }
        if (mode == Mode::MULTI) { multiTap(x, y); return; }  // ab 2.03
        if (mode == Mode::HANDBOOK) { handbookTap(x, y); return; }
        if (mode == Mode::OPTIONS) { optionsTap(x, y); return; }
        if (mode == Mode::STATS) { statsTap(x, y); return; }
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
                goMenuSoon();  // ab 1.70: vorher noch das Vorschaubild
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
            if (screenMode == 4) { bookTap(x, y); return; }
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

    void touchMove(int id, float x, float y) {
        if (mode == Mode::OPTIONS) { if (optDrag >= 0) setOptionFromX(optDrag, x); return; }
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

    void touchUp(int id) {
        if (mode == Mode::OPTIONS) { optDrag = -1; return; }
        if (mode == Mode::SKINS) { skinStroke = false; return; }
        Touch* t = findTouch(id);
        if (!t) return;
        if (t->role == Touch::INV && invOpen && screenMode != 4 && screenMode != 9 && t->pressSlot >= 0) finishSlotPress(*t);
        // Kurz angetippt (nicht gewischt, nicht abgebaut): Block setzen bzw. Werkbank/Ofen/Truhe öffnen
        if (t->role == Touch::LOOK && !t->moved && !t->breaking && !invOpen && (now() - t->t0 < HOLD_BREAK_S || t->frames < 3)) doPlace();
        t->active = false;
    }

    void releaseAll() {
        for (auto& t : touches) t.active = false;
    }
};

// ---------- Android-Callbacks ----------
void onCmd(android_app* app, int32_t cmd) {
    Game* g = (Game*)app->userData;
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) g->initGL(app->window);
            for (auto& p : g->mpPeers) p.skinDirty = true;  // ab 2.04: neue Grafik -> Skins der Mitspieler wieder in den Atlas
            break;
        case APP_CMD_TERM_WINDOW:
            g->termGL();
            break;
        case APP_CMD_PAUSE:  // App geht in den Hintergrund (kann danach beendet werden)
            g->saveGame(true);
            g->saveThumb();  // ab 1.70 letztes Vorschaubild
            g->closeAudio();  // ab 1.94 ganz schließen (beim Zurückkehren frisch geöffnet), sonst blieb es nach langer Pause stumm
            break;
        case APP_CMD_GAINED_FOCUS:
            g->startAudio();
            g->focused = true;
            g->lastT = now();
            break;
        case APP_CMD_LOST_FOCUS:
            g->stopAudio();
            g->focused = false;
            g->releaseAll();
            break;
        default:
            break;
    }
}

int32_t onInput(android_app* app, AInputEvent* ev) {
    Game* g = (Game*)app->userData;
    const int32_t src = AInputEvent_getSource(ev);
    const bool fromPad = (src & AINPUT_SOURCE_GAMEPAD) == AINPUT_SOURCE_GAMEPAD || (src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK ||
                         (src & AINPUT_SOURCE_DPAD) == AINPUT_SOURCE_DPAD;
    if (AInputEvent_getType(ev) == AINPUT_EVENT_TYPE_KEY) {
        const int32_t code = AKeyEvent_getKeyCode(ev);
        const bool padButton = (code >= AKEYCODE_BUTTON_A && code <= AKEYCODE_BUTTON_MODE) ||
                               (fromPad && code >= AKEYCODE_DPAD_UP && code <= AKEYCODE_DPAD_RIGHT);
        if (padButton) {  // Controller-Taste (Xbox, PlayStation ...)
            const int32_t act = AKeyEvent_getAction(ev);
            if (act == AKEY_EVENT_ACTION_DOWN || act == AKEY_EVENT_ACTION_UP) g->padKey(code, act == AKEY_EVENT_ACTION_DOWN);
            return 1;
        }
        // Zurück: im Spiel ins Menü, im Menü beendet das System die App
        if (code != AKEYCODE_BACK) return 0;
        if (!g->backHandled()) return 0;
        if (AKeyEvent_getAction(ev) == AKEY_EVENT_ACTION_UP) g->onBack();
        return 1;
    }
    if (AInputEvent_getType(ev) != AINPUT_EVENT_TYPE_MOTION) return 0;
    if ((src & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) {  // Sticks, Trigger und Steuerkreuz eines Controllers
        auto ax = [&](int32_t axis) { return AMotionEvent_getAxisValue(ev, axis, 0); };
        float rx = ax(AMOTION_EVENT_AXIS_Z), ry = ax(AMOTION_EVENT_AXIS_RZ);  // rechter Stick (Xbox, DualShock/DualSense)
        if (rx == 0.f && ry == 0.f) { rx = ax(AMOTION_EVENT_AXIS_RX); ry = ax(AMOTION_EVENT_AXIS_RY); }  // andere Geräte
        const float lt = std::max(ax(AMOTION_EVENT_AXIS_LTRIGGER), ax(AMOTION_EVENT_AXIS_BRAKE));
        const float rt = std::max(ax(AMOTION_EVENT_AXIS_RTRIGGER), ax(AMOTION_EVENT_AXIS_GAS));
        g->padAxes(ax(AMOTION_EVENT_AXIS_X), ax(AMOTION_EVENT_AXIS_Y), rx, ry, lt, rt, ax(AMOTION_EVENT_AXIS_HAT_X), ax(AMOTION_EVENT_AXIS_HAT_Y));
        return 1;
    }
    int32_t a = AMotionEvent_getAction(ev);
    int act = a & AMOTION_EVENT_ACTION_MASK;
    int idx = (a & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    switch (act) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN:
            g->touchDown(AMotionEvent_getPointerId(ev, idx), AMotionEvent_getX(ev, idx) - float(g->insL), AMotionEvent_getY(ev, idx) - float(g->insT));  // ab 1.73 sicherer Bereich
            break;
        case AMOTION_EVENT_ACTION_MOVE: {
            size_t n = AMotionEvent_getPointerCount(ev);
            for (size_t i = 0; i < n; ++i)
                g->touchMove(AMotionEvent_getPointerId(ev, i), AMotionEvent_getX(ev, i) - float(g->insL), AMotionEvent_getY(ev, i) - float(g->insT));
            break;
        }
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP:
            g->touchUp(AMotionEvent_getPointerId(ev, idx));
            break;
        case AMOTION_EVENT_ACTION_CANCEL:
            g->releaseAll();
            break;
        default:
            break;
    }
    return 1;
}

}  // namespace

void android_main(android_app* app) {
    Game g;
    g.app = app;
    app->userData = &g;
    g.loadOptions();  // Sichtweite und Lautstärke aus options.cfg
    g.loadStats();    // ab 1.60
    g.loadSkins();    // ab 1.74
    // ab 1.55: Blockdaten (Name, Härte, Werkzeug, Drops) aus assets/blocks.json; ohne Datei gelten die eingebauten Werte
    if (AAsset* a = AAssetManager_open(app->activity->assetManager, "blocks.json", AASSET_MODE_BUFFER)) {
        std::string err;
        const int n = reg::loadJson(static_cast<const char*>(AAsset_getBuffer(a)), size_t(AAsset_getLength(a)), &err);
        if (n == 0) LOGE("blocks.json nicht geladen: %s", err.c_str());
        AAsset_close(a);
    }
    app->onAppCmd = onCmd;
    app->onInputEvent = onInput;

    while (true) {
        int events = 0;
        android_poll_source* src = nullptr;
        // ab 2.04: Ist das Handy Gastgeber, läuft die Welt im Hintergrund für die Mitspieler weiter (alle 50 ms, ohne Grafik)
        while (ALooper_pollOnce(g.running() ? 0 : g.mpHostAwayActive() ? 50 : -1, nullptr, &events, (void**)&src) >= 0) {
            if (src) src->process(app, src);
            if (app->destroyRequested) {
                g.saveGame(true);
                g.saveThumb();
                g.closeAudio();
                g.termGL();
                if (g.quitRequested) _exit(0);  // ab 1.47: "Spiel verlassen" beendet auch den Prozess
                return;
            }
        }
        if (g.running()) { if (g.mpAway) g.mpAwayEnd(); g.frame(); }
        else if (g.mpHostAwayActive()) g.mpAwayFrame();
    }
}
