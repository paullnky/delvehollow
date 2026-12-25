// Grafik: Shader, Texturen, Zeichnen der Welt, der Tiere und der Hand, Himmel, Wasser, Schatten, Raytracing und die
// ferne Landschaft (LOD).
// Was es gibt, steht in renderer.h.
#include "game.h"

// Spaltenweise (OpenGL-Konvention)
void perspective(float* m, float fovy, float aspect, float n, float f) {
    float t = 1.f / std::tan(fovy * 0.5f);
    for (int i = 0; i < 16; ++i) m[i] = 0;
    m[0] = t / aspect; m[5] = t;
    m[10] = (f + n) / (n - f); m[11] = -1;
    m[14] = 2 * f * n / (n - f);
}

void lookAt(float* m, V3 eye, V3 center, V3 up) {
    V3 f = normalize(center - eye);
    V3 s = normalize(cross(f, up));
    V3 u = cross(s, f);
    m[0] = s.x; m[4] = s.y; m[8]  = s.z; m[12] = -dot(s, eye);
    m[1] = u.x; m[5] = u.y; m[9]  = u.z; m[13] = -dot(u, eye);
    m[2] = -f.x; m[6] = -f.y; m[10] = -f.z; m[14] = dot(f, eye);
    m[3] = 0; m[7] = 0; m[11] = 0; m[15] = 1;
}

// ab 2.20 Kehrmatrix (für das Schattenbild: vom Bildpunkt zurück zur Lage in der Welt); false = nicht umkehrbar
bool invert4(const float* m, float* out) {
    double a[4][8];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) { a[r][c] = double(m[c * 4 + r]); a[r][c + 4] = r == c ? 1.0 : 0.0; }
    for (int i = 0; i < 4; ++i) {
        int p = i;
        for (int r = i + 1; r < 4; ++r) if (std::fabs(a[r][i]) > std::fabs(a[p][i])) p = r;
        if (std::fabs(a[p][i]) < 1e-12) return false;
        if (p != i) for (int c = 0; c < 8; ++c) std::swap(a[p][c], a[i][c]);
        const double d = 1.0 / a[i][i];
        for (int c = 0; c < 8; ++c) a[i][c] *= d;
        for (int r = 0; r < 4; ++r) {
            if (r == i) continue;
            const double f = a[r][i];
            if (f != 0.0) for (int c = 0; c < 8; ++c) a[r][c] -= f * a[i][c];
        }
    }
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) out[c * 4 + r] = float(a[r][c + 4]);
    return true;
}

void mul(float* r, const float* a, const float* b) {
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a[k * 4 + row] * b[c * 4 + k];
            r[c * 4 + row] = s;
        }
}

// ---------- Shader ----------
static const char* WORLD_VS = R"(#version 300 es
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in float a_shade;
layout(location = 3) in float a_torch;
layout(location = 4) in float a_sky;
layout(location = 5) in float a_blue;  // ab 1.54 hellblaues Phantomlicht (ohne Attribut: 0)
layout(location = 6) in vec2 a_lamp;   // ab 1.74 Kunststofflampen: x = Stärke 0..255, y = Lichtfarbe 0..27 (ohne Attribut: 0); ab 1.79 Bit 5-7: Wassertiefe bzw. "kann leuchten"
layout(location = 7) in vec4 a_ao;     // ab 2.04 Dunkelheit der vier Kachelecken 0..1 (ab 2.05 je ein Byte; ohne Attribut: 0 = keine)
uniform vec3 u_lampCol[28];
uniform mat4 u_mvp;
uniform float u_posScale;  // ab 1.65: Chunk-Ecken kommen kompakt (16 Bit je Achse, 1/256 Block, relativ zum Chunk); sonst 1
uniform vec3 u_posOff;     // ab 1.65: Verschiebung dazu (Chunk-Ursprung); sonst 0
uniform vec4 u_ghost[8];  // ab 1.54: leuchtende Geister in der Nähe (xyz, w = Stärke 0..1); ab 1.64 acht, auch Quallen
uniform int u_ghostN;     // ab 2.19: wie viele davon belegt sind (die ersten u_ghostN; meist 0)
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
// ab 2.29 Einstellung WIND: x = Stärke (0 = aus), y = Zeit in Sekunden, zw = Richtung, in die der Wind weht. Welche Ecken sich
// bewegen dürfen, steht in Bit 6 und 7 von a_lamp.y (core/Mesher.h): 1 = Spitze einer Pflanze, 2 = Laub, 3 = Spitze einer
// zwei Blöcke hohen Pflanze. Bit 5 heißt weiter: die Kachel kann leuchten.
uniform vec4 u_wind;
uniform float u_leafSolid;  // ab 2.33 1 = Laub aus den Kacheln ohne Löcher (ferne Chunks; sie liegen einen halben Atlas tiefer)
out vec2 v_uv;
out vec3 v_light;  // ab 1.66: fertiges Licht je Ecke (die Rechnung samt pow lief bis 1.65 für jedes Pixel)
out float v_fog;
// ab 1.79 in einem Wert: x = wie offen (1 Himmel, 0 tief in der Höhle; für die Nebelfarbe), y = 2 Leuchtmaske lesen, sonst
// Faktor für die Deckkraft (tiefes Wasser dichter, 1 = unverändert), zw = Lage für die Lichtflecken unter Wasser
out vec4 v_ext;
flat out vec4 v_ao;   // ab 2.04 (gleich für alle vier Ecken einer Fläche)
out float v_sk;       // ab 2.04 Anteil des Himmelslichts am Licht (Fackellicht wird von den Ecken-Schatten nur leicht gedämpft)
out vec3 v_fogC;      // ab 2.05 Nebelfarbe = Himmelsfarbe in Blickrichtung, je Ecke berechnet
out vec3 v_wp;        // ab 2.13 Weltlage (für die geworfenen Schatten)
out vec3 v_rp;        // ab 2.16 Lage zum Zeichen-Ursprung (kleine Zahlen: genaue Flächenrichtung auch weit draußen)
#ifdef DVH_RT
out mediump vec3 v_light0;  // ab 2.19 RAYTRACING: dasselbe Licht ohne Lichtquellen (Fackeln, Lampen, Licht in der Hand), für deren Schatten
#endif
// ab 2.04/2.05: Himmelsfarbe in einer Richtung, dieselbe Formel wie SKY_FS (u_fogDir 0, z. B. in Vorschaubildern: u_sky wie bisher)
uniform vec3 u_sky;
uniform vec3 u_hor, u_zen, u_glow, u_sunDir;
uniform float u_glowAmt;
uniform float u_fogDir;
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
void main() {
    vec3 p = a_pos * u_posScale + u_posOff;
    v_ao = a_ao;
    float flag = floor(a_lamp.y / 32.0 + 0.01);
    if (u_wind.x > 0.0 && u_water < 0.5 && flag > 1.5) {  // ab 2.29 WIND
        float kind = floor(flag * 0.5 + 0.01);
        vec2 wp = p.xz + u_org.xz;
        // Böen: eine langsame Welle, die mit dem Wind über das Land zieht; darauf wiegt sich jede Pflanze ein wenig für sich.
        // Alles hängt nur von der Lage in der Welt ab: Ecken, die aufeinanderliegen, bewegen sich gleich (keine Risse im Laub).
        float gust = (0.5 + 0.5 * sin(dot(wp, u_wind.zw) * 0.11 - u_wind.y * 0.9)) *
                     (0.6 + 0.4 * sin(dot(wp, vec2(-u_wind.w, u_wind.z)) * 0.07 + u_wind.y * 0.23));
        float ph = wp.x * 1.7 + wp.y * 2.3;
        vec2 sway = u_wind.zw * (0.25 + gust) + vec2(sin(u_wind.y * 2.6 + ph), cos(u_wind.y * 2.1 + ph * 1.3)) * 0.35;
        // (unter freiem Himmel voll, in Höhlen nicht: dort weht kein Wind)
        float k = u_wind.x * smoothstep(0.25, 0.60, a_sky);
        if (kind > 1.5 && kind < 2.5) {  // Laub: die Krone wiegt sich leicht, dazu zittert jede Ecke ein wenig
            p.xz += (sway * 0.035 + vec2(sin(u_wind.y * 1.7 + wp.x * 0.9 + p.y * 1.1), sin(u_wind.y * 1.4 + wp.y * 0.8 + p.y * 0.7)) * 0.018) * k;
            p.y += sin(u_wind.y * 1.9 + wp.x * 1.3 + wp.y * 1.1) * 0.012 * k;
        } else p.xz += sway * ((kind < 1.5 ? 0.085 : 0.15) * k);
    }
    gl_Position = u_mvp * vec4(p, 1.0);
    v_uv = a_uv;
#ifdef DVH_SOLID
    if (flag > 3.5 && flag < 5.5) v_uv.y += 0.5;  // (im Programm ohne discard ist jedes Laub fernes Laub)
#else
    if (u_leafSolid > 0.5 && flag > 3.5 && flag < 5.5) v_uv.y += 0.5;
#endif
    // Wasser: tiefes Wasser dunkler (Faktor fürs Licht) und dichter (Faktor für die Deckkraft); sonst beides 1
    float d = (u_water > 0.5 && flag > 0.5) ? clamp((flag - 1.0) / 6.0, 0.0, 1.0) : 0.0;
    float wet = (u_water > 0.5 && flag > 0.5) ? 1.0 : 0.0;
    // (ab 2.29 nur Bit 5 der Lichtfarbe: die Bits darüber gehören dem Wind)
    float glow = (u_water < 0.5 && (u_emitAll > 0.5 || flag - 2.0 * floor(flag * 0.5) > 0.5)) ? 2.0 : 1.0;
    // zw ab 1.99 Weltlage (Chunk-Maske). ab 2.01 ein Hauch von der Kamera weg: eine Wand, die genau auf einer Chunkgrenze steht,
    // gehört so eindeutig zur Säule dahinter (vorher entschied die Rundung je Pixel, und die Wand flimmerte beim Bewegen)
    v_ext = vec4(max(smoothstep(0.18, 0.62, a_sky), u_camOpen), wet > 0.5 ? mix(0.82, 1.18, d) : glow, p.xz + u_org.xz + sign(p.xz - u_cam.xz) * 0.03);
    // Handfackel: nimmt wie eine gesetzte Fackel je Block Abstand eine Stufe ab (Stufe 13 an der Quelle), ohne Schatten
    // ab 2.19 nur gerechnet, wenn etwas in der Hand leuchtet (vorher Abstand und Potenz für jede Ecke, auch ohne Licht)
    float handL = 0.0;
    if (u_hand.w > 0.5) handL = pow(clamp((13.0 - distance(p, u_hand.xyz)) / 14.0, 0.0, 1.0), 1.8);
    float torch = max(a_torch, u_hand.w < 1.5 ? handL : 0.0);
    float gb = (u_hand.w > 1.5 && u_hand.w < 2.5) ? handL : 0.0;  // Phantomfackel: hellblau
    float gh = u_hand.w > 2.5 ? handL : 0.0;  // ab 1.82 Schwefelfackel: hellgrün
    // ab 2.19 nur die belegten Lichter: Bis 2.18 liefen für jede Ecke der Welt alle acht durch (je ein Abstand und eine Potenz),
    // auch wenn kein Geist und keine Qualle in der Nähe war. Unbelegte Lichter haben Stärke 0, das Ergebnis ist dasselbe.
    float gg = 0.0;  // Licht der Geister und Quallen
    for (int i = 0; i < 8; ++i) {
        if (i >= u_ghostN) break;
        gg += u_ghost[i].w * pow(clamp((6.0 - distance(p, u_ghost[i].xyz)) / 6.0, 0.0, 1.0), 1.6);
    }
    gb += gg;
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
    v_light = clamp(l + tw * (1.0 - l), 0.0, 1.0);
    if (u_gamma != 1.0) v_light = pow(v_light, vec3(u_gamma));  // ab 2.19: bei HELLIGKEIT 50 (Vorgabe, hoch 1) ohne Potenz
    float skyL = max(a_sky - BASE, 0.0) * dot(u_amb, vec3(0.3333));
    v_sk = skyL / (skyL + dot(tw, vec3(0.3333)) + 0.04);
    vec3 toP = p - u_cam;        // ab 2.19: der Abstand zur Kamera wird einmal berechnet (für Nebelfarbe und Nebelstärke)
    float camD = length(toP);
    v_fogC = u_sky;
    if (u_fogDir > 0.5) v_fogC = skyDir(toP / max(camD, 1e-5));
    v_light = max(v_light, vec3(0.80, 0.78, 0.84) * u_nv * min(1.0, a_shade / max(a_sky, 0.05)));  // Nachtsicht: hell, die Flächen behalten ihre Schattierung
    v_light *= mix(1.0, 0.50, d);  // ab 1.79 tiefes Wasser dunkler
#ifdef DVH_RT
    {   // ab 2.19 RAYTRACING: das Licht noch einmal ohne die Lichtquellen (Fackeln, Lampen und Lava der Welt, Licht in der
        // Hand): nur Himmel und Geister. Wo ein Block zwischen Pixel und Lichtquelle steht, blendet der Pixel-Shader dorthin
        // (rtLightVis).
        vec3 tw0 = min(vec3(1.0), min(gg, 1.0) * vec3(0.45, 0.78, 1.0));
        v_light0 = clamp(l + tw0 * (1.0 - l), 0.0, 1.0);
        if (u_gamma != 1.0) v_light0 = pow(v_light0, vec3(u_gamma));
        v_light0 = max(v_light0, vec3(0.80, 0.78, 0.84) * u_nv * min(1.0, a_shade / max(a_sky, 0.05)));
        v_light0 *= mix(1.0, 0.50, d);
    }
#endif
    v_fog = clamp(camD / u_fogEnd, 0.0, 1.0);
    v_wp = p + u_org;
    v_rp = p;
})";

static_assert(ATLAS_N == 64, "WORLD_FS rechnet mit 64 Kacheln je Atlaszeile (u_flowCells)");

// ab 1.66 schlank: nur noch Textur x Licht (aus dem Vertex-Shader), Färbung und Nebel
// Der Microsoft-Compiler (Xbox-Fassung) nimmt eine Zeichenkette nur bis 16380 Bytes am Stück (Fehler C2026). Der Shader
// steht deshalb in mehreren Stücken hintereinander, die der Compiler zu einer Zeichenkette zusammenfügt: `)" R"(` am Anfang
// einer Zeile beendet ein Stück und beginnt das nächste und gehört nicht zum Shader. Ob wieder ein Stück zu lang geworden
// ist, prüft xbox/zeichenketten-pruefen.py.
static const char* WORLD_FS = R"(#version 300 es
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
// ab 2.28 Einstellung GLUEHEN: 1 = die Deckkraft im Bild trägt, wie stark der Bildpunkt selbst leuchtet (ATMO_PRE_FS):
// 1 = gar nicht, 0,7 bis 0,4 = er leuchtet (0,4 = voll); 0 bis 0,3 steht für die Scheibe von Sonne oder Mond (ATMO_SUN_FS:
// 0 = frei zu sehen, 0,3 = ganz hinter Wolken).
// Nur in den Durchgängen ohne Mischen (Blöcke). Alles, was danach deckend gezeichnet wird, schreibt wieder 1; halb
// Durchsichtiges (Wasser, Wolken, Regen) lässt nicht Leuchtendes über 0,75.
uniform float u_emitA;
uniform vec2 u_lavaCell;  // (Kachel der Lava: sie ist durch ihr eigenes Licht hell und liest die Leuchtmaske nicht)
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
// ab 2.04 Ecken-Schatten gleichmäßig über die Fläche; ab 2.05 Nebelfarbe aus dem Vertex-Shader (ohne Rechnung je Pixel)
flat in vec4 v_ao;
in float v_sk;
in vec3 v_fogC;
// ab 2.13 geworfene Schatten (Einstellung SCHATTEN): u_shadow = Stärke (0 = aus), u_shL = Richtung zum Licht, u_shMap = Höhe je
// Spalte (512 x 512, umlaufend), u_shPl = Spieler (xz), u_cam / u_org wie oben
in vec3 v_wp;
in vec3 v_rp;
uniform vec2 u_waterCell;  // ab 2.16 Kachel des stehenden Wassers (lebendige Oberfläche)
// ab 2.21 Wellen (core/Ripples.h): u_rip = Stärke (0 = aus), u_ripTex = Steigung der Wasseroberfläche um den Spieler
// (r, g; 128 = eben), 2 Zellen je Block, 256 x 256 umlaufend
uniform float u_rip;
uniform mediump sampler2D u_ripTex;
uniform float u_shadow;
uniform vec2 u_shPl;
uniform vec3 u_cam;
uniform vec3 u_org;
#ifdef DVH_RTX
uniform float u_rtx;  // ab 2.24 RAYTRACING: ULTRA: 1 = in diesem Bild
#endif
#ifdef DVH_SHD
// ab 2.20 Schattenbild: Die geworfenen Schatten (und mit RAYTRACING die Schatten im Licht der Lichtquellen) werden nicht hier
// für jede gezeichnete Fläche berechnet, sondern danach einmal je Bildpunkt (SHD_FS_MAIN). Die Welt schreibt dafür eine Maske
// mit: r: obere 3 Bit = Richtung der Fläche (0 nichts, 1..6 die Achsen, 7 schräg), untere 5 Bit = wie stark ein geworfener
// Schatten diesen Bildpunkt abdunkeln darf; g = Anteil der Lichtquellen an seiner Helligkeit. Dieses Programm enthält dann
// keine Schatten- und Strahlenfunktionen (der Teil bis SHD_LIB_END geht ins Programm des Schattenbilds).
layout(location = 0) out vec4 o_color;
layout(location = 1) out vec4 o_mask;
#ifdef DVH_RT
uniform int u_rtLN;
#endif
// ab 2.24 RAYTRACING: ULTRA (DVH_RTX): die Maske hat vier Werte, dazu b = Helligkeit der Fläche und a = ihr Anteil am
// Bildpunkt (für das Licht, das von anderen Flächen zurückfällt, siehe RTX_APPLY_FS), und jede Fläche trägt ihre Richtung ein
#else
out vec4 o_color;
/*SHD_LIB*/
uniform vec3 u_shL;
uniform highp sampler2D u_shMap;
uniform float u_shMaxH;  // ab 2.15
// ab 2.15 Schatten Spalte für Spalte: Der Strahl vom Pixel Richtung Licht geht durch jede Spalte, die er überquert (keine
// übersprungenen Säulen), und misst, wie lang sein Weg durch lichtundurchlässige Stücke ist (r oben, g unten, a Laub). Ein Strahl,
// der eine Kante nur streift, hat einen kurzen Weg: so werden die Ränder weich, die Formen bleiben eckig wie die Blöcke. Laub
// zählt etwa halb. u_shMaxH = höchste Spalte in der Nähe: darüber kann nichts mehr Schatten werfen.
vec4 shTap(vec2 xz) { return texture(u_shMap, xz * (1.0 / 512.0)) * 255.0; }  // weich gelesen (nur für das Kronendach)
// 1 = im Licht, 0 = im Schatten
float sunLit(vec3 wp, vec3 n, bool axis) {
    float nl = dot(n, u_shL);
    float face = axis ? smoothstep(-0.08, 0.3, nl) : 1.0;  // Seiten, die vom Licht weg zeigen, gehen weich in den Schatten
    if (face <= 0.0) return 0.0;
    vec3 o = wp + n * (axis ? 0.03 : 0.0) + u_shL * 0.02;
    float hl = max(length(u_shL.xz), 1e-3);  // ab 2.18 nie durch 0 (Sonne genau im Zenit)
    vec2 dir = u_shL.xz / hl;
    float slope = u_shL.y / hl;  // Anstieg je Block waagerecht
    vec2 cell = floor(o.xz);
    vec2 sg = vec2(dir.x >= 0.0 ? 1.0 : -1.0, dir.y >= 0.0 ? 1.0 : -1.0);
    vec2 inv = 1.0 / max(abs(dir), vec2(1e-4));
    vec2 tMax = vec2(dir.x >= 0.0 ? cell.x + 1.0 - o.x : o.x - cell.x, dir.y >= 0.0 ? cell.y + 1.0 - o.z : o.z - cell.y) * inv;
    float tc = 0.0, acc = 0.0;
    for (int i = 0; i < 30; ++i) {
        float tn = min(tMax.x, tMax.y);
        if (o.y + tc * slope > u_shMaxH) break;
        vec4 h = texelFetch(u_shMap, ivec2(mod(cell, 512.0)), 0) * 255.0;
        if (h.r > 0.0) {
            float lo = max(tc, (h.g - o.y) / slope), hi = min(tn, (h.r - o.y) / slope);
            float pw = 0.3 + 0.05 * tc;  // Halbschatten wächst mit der Entfernung
            // ab 2.16 auch senkrecht weich: wie tief der Strahl unter die Oberkante bzw. über die Unterkante kommt. Bei tiefer
            // Sonne hing der Rand sonst nur am waagerechten Weg und wurde hart und gezackt.
            float ya = o.y + tc * slope, yb = o.y + tn * slope;
            float dv = min(h.r - ya, yb - h.g);
            float c = min(max(hi - lo, 0.0), max(dv, 0.0)) / pw * (h.a > 127.0 ? 0.5 : 1.0);
            acc += c * (1.0 - smoothstep(16.0, 22.0, tc));
            if (acc >= 1.0) break;
        }
        if (tMax.x < tMax.y) { cell.x += sg.x; tMax.x += inv.x; } else { cell.y += sg.y; tMax.y += inv.y; }
        tc = tn;
    }
    float occ = clamp(acc, 0.0, 1.0);
    return face * (1.0 - occ * occ * (3.0 - 2.0 * occ));
}
#ifdef DVH_RT
// ---- ab 2.19 RAYTRACING (Einstellung unter GRAFIK; dieser Teil ist nur dann im Programm): Strahlen durch das Blockgitter der
// Umgebung (core/RayTrace.h). u_rtVox: ein Byte je Block (0 leer, ab 16 Laub, ab 48 fest), u_rtCoarse: Zellen aus 4 x 4 x 4
// Blöcken (ab 0,5: etwas in der Zelle hält Licht ab; über 0: etwas ist sichtbar), u_rtLut: Kacheln je Material. Gerechnet wird
// in Gitterkoordinaten = Zeichenkoordinaten + u_rtOrg (kleine Zahlen; die Texturen laufen in x und z um). u_rtBox: Spieler
// (x, z in Zeichenkoordinaten) und halbe Kantenlänge des Bereichs, in dem die Daten vollständig sind; u_shMaxH: darüber ist nichts.
uniform highp sampler3D u_rtVox;
uniform highp sampler3D u_rtCoarse;
uniform highp sampler3D u_rtL2;
uniform float u_rt;       // 1 = in diesem Bild mit Strahlen (sonst die Höhenkarte bzw. nichts)
uniform vec3 u_rtOrg;
uniform vec3 u_rtBox;
uniform vec4 u_rtL[16];   // die nächsten Lichtquellen: xyz Lage (Zeichenkoordinaten), w = so weit vor ihr endet der Strahl
uniform int u_rtLN;       // wie viele (0 = keine Schatten von Lichtquellen)
float rtCoarse(vec3 c4) { return textureLod(u_rtCoarse, (c4.xzy + 0.5) * vec3(1.0 / 64.0, 1.0 / 64.0, 1.0 / 32.0), 0.0).r; }
// ab 2.20 dritte Stufe: Zellen aus 16 x 16 x 16 Blöcken (Wert wie im groben Gitter). Über offenem Wasser und über dem Gelände
// überspringt ein Strahl damit 16 Blöcke in einem Schritt statt 4.
float rtL2(vec3 c16) { return textureLod(u_rtL2, (c16.xzy + 0.5) * vec3(1.0 / 16.0, 1.0 / 16.0, 1.0 / 8.0), 0.0).r; }
float rtCode(vec3 c) { return textureLod(u_rtVox, (c.xzy + 0.5) * vec3(1.0 / 256.0, 1.0 / 256.0, 1.0 / 128.0), 0.0).r * 255.0; }
bool rtOut(vec3 p) {
    vec2 q = abs(p.xz - (u_rtBox.xy + u_rtOrg.xz));
    return p.y >= u_shMaxH || p.y < 0.0 || max(q.x, q.y) > u_rtBox.z;
}
// Sonnenlicht am Punkt rp (Zeichenkoordinaten) einer Fläche mit Richtung n: 1 = im Licht, 0 = im Schatten.
// Der Strahl geht Zelle für Zelle Richtung Licht. Leere Zellen des groben Gitters überspringt er in einem Schritt; sonst prüft
// er Block für Block und zählt, wie lang sein Weg durch feste Blöcke ist (Laub zur Hälfte). Ein Strahl, der eine Kante nur
// streift, hat einen kurzen Weg: so werden die Ränder weich und mit der Entfernung zum Schattenwerfer breiter, wie bei der
// Höhenkarte (sunLit). Die Zelle, in der der Strahl beginnt, zählt nicht (Treppen und Stufen beschatten sich nicht selbst).
float rtSunLit(vec3 rp, vec3 n, bool axis) {
    float nl = dot(n, u_shL);
    float face = axis ? smoothstep(-0.08, 0.3, nl) : 1.0;  // Seiten, die vom Licht weg zeigen, gehen weich in den Schatten
    if (face <= 0.0) return 0.0;
    vec3 d = u_shL;
    vec3 o = rp + u_rtOrg + n * (axis ? 0.03 : 0.0) + d * 0.02;
    vec3 fw = vec3(d.x >= 0.0 ? 1.0 : 0.0, d.y >= 0.0 ? 1.0 : 0.0, d.z >= 0.0 ? 1.0 : 0.0);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    float t = 0.0, acc = 0.0;
    vec3 l16 = vec3(-1e6);  // (die zuletzt gelesene große Zelle: sie wird nur beim Wechsel neu gelesen)
    float occ16 = 1.0;
    for (int i = 0; i < 40; ++i) {
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) break;
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.5) {
            tt = ((c16 + fw) * 16.0 - o) * inv;  // ab 2.20 nichts in den 16 x 16 x 16 Blöcken
        } else {
        vec3 c4 = floor(p * 0.25);
        if (rtCoarse(c4) < 0.5) {
            tt = ((c4 + fw) * 4.0 - o) * inv;
        } else {
            vec3 c = floor(p);
            tt = (c + fw - o) * inv;
            float code = rtCode(c);
            if (code > 15.5 && t > 0.0) {
                float tn = min(tt.x, min(tt.y, tt.z));
                acc += max(tn - t, 0.0) * (code > 47.5 ? 1.0 : 0.5) / (0.3 + 0.05 * t);
                if (acc >= 1.0) break;
            }
        }
        }
        t = max(min(tt.x, min(tt.y, tt.z)), t + 0.004);
        if (t > 64.0) break;
    }
    float occ = clamp(acc, 0.0, 1.0);
    return face * (1.0 - occ * occ * (3.0 - 2.0 * occ));
}
// Licht der Lichtquellen (Fackeln, Lampen, Leuchtpilze ..., das Licht in der Hand): 1 = kommt ganz an, kleiner = ein Block
// steht im Weg. Das Licht selbst bleibt das gespeicherte Blocklicht des Spiels; hier entsteht nur sein Schatten. Der Strahl geht
// zur für dieses Pixel stärksten Quelle in der Nähe. Leuchten mehrere Quellen ähnlich stark, hellen die anderen den Schatten
// auf (Anteil e1 / es); auch im vollen Schatten bleibt ein Rest (das Blocklicht geht um Ecken). Flächen, die von der Quelle
// weg zeigen, sind ebenfalls dunkler.
)" R"(float rtLightVis(vec3 rp, vec3 nrm) {
    float e1 = 0.0, es = 0.0;
    vec4 L = vec4(0.0);
    for (int i = 0; i < 16; ++i) {
        if (i >= u_rtLN) break;
        vec3 dl = u_rtL[i].xyz - rp;
        float e = max(1.0 - dot(dl, dl) * (1.0 / 169.0), 0.0);  // eine Quelle reicht 13 Blöcke
        e *= e;
        es += e;
        if (e > e1) { e1 = e; L = u_rtL[i]; }
    }
    if (e1 <= 0.0) return 1.0;
    vec3 dl = L.xyz - rp;
    float len = length(dl);
    vec3 d = dl / max(len, 1e-4);
    float ln = dot(nrm, nrm);
    vec3 n = ln > 1e-12 ? nrm * inversesqrt(ln) : vec3(0.0);
    if (dot(n, u_cam - rp) < 0.0) n = -n;
    // nur Flächen, die von der Quelle weg zeigen, werden dunkler; flach angestrahlte Böden bleiben so hell wie ohne Strahlen
    float face = smoothstep(-0.2, 0.02, dot(n, d));
    float tEnd = len - L.w;
    float acc = 0.0;
    if (face > 0.0 && tEnd > 0.05) {
        vec3 o = rp + u_rtOrg + n * 0.03 + d * 0.02;
        vec3 fw = vec3(d.x >= 0.0 ? 1.0 : 0.0, d.y >= 0.0 ? 1.0 : 0.0, d.z >= 0.0 ? 1.0 : 0.0);
        vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
        float t = 0.0;
        vec3 l16 = vec3(-1e6);
        float occ16 = 1.0;
        for (int i = 0; i < 30; ++i) {
            vec3 p = o + d * (t + 0.003);
            if (rtOut(p)) break;
            vec3 tt;
            vec3 c16 = floor(p * 0.0625);
            if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
            if (occ16 < 0.5) {
                tt = ((c16 + fw) * 16.0 - o) * inv;  // ab 2.20 nichts in den 16 x 16 x 16 Blöcken
            } else {
            vec3 c4 = floor(p * 0.25);
            if (rtCoarse(c4) < 0.5) {
                tt = ((c4 + fw) * 4.0 - o) * inv;
            } else {
                vec3 c = floor(p);
                tt = (c + fw - o) * inv;
                float code = rtCode(c);
                if (code > 15.5 && t > 0.0) {
                    float tn = min(min(tt.x, min(tt.y, tt.z)), tEnd);
                    acc += max(tn - t, 0.0) * (code > 47.5 ? 1.0 : 0.5) / (0.22 + 0.07 * t);
                    if (acc >= 1.0) break;
                }
            }
            }
            t = max(min(tt.x, min(tt.y, tt.z)), t + 0.004);
            if (t >= tEnd) break;
        }
    }
    float occ = clamp(acc, 0.0, 1.0);
    float vis = face * (1.0 - occ * occ * (3.0 - 2.0 * occ));
    // ganz nah an der Quelle kein Schatten: die Fackel selbst und ihr Sockel bleiben hell
    return 1.0 - (e1 / max(es, 1e-4)) * 0.80 * (1.0 - vis) * smoothstep(0.7, 1.4, len);
}
#endif
// wie dunkel ein Pixel wird (0 = gar nicht): Schatten der Sonne und unter Baumkronen und Überhängen ein gedämpftes Licht
float shadowDark(vec3 wp, vec3 rp, vec3 n) {
    float ln = length(n);
    if (!(ln > 1e-12) || isinf(ln)) return 0.0;  // ab 2.18 auch NaN (winzige Dreiecke an Tieren)
    n /= ln;
    if (dot(n, u_cam - rp) < 0.0) n = -n;  // Fläche zeigt immer zur Kamera
    bool axis = max(abs(n.x), max(abs(n.y), abs(n.z))) > 0.9;
    if (axis) n = abs(n.x) > 0.9 ? vec3(sign(n.x), 0.0, 0.0) : abs(n.y) > 0.9 ? vec3(0.0, sign(n.y), 0.0) : vec3(0.0, 0.0, sign(n.z));  // ab 2.16 genau
#ifdef DVH_RT
    float lit;
    if (u_rt > 0.5) lit = rtSunLit(rp, n, axis);  // ab 2.19 RAYTRACING: Strahl durch die echten Blöcke statt der Höhenkarte
    else lit = sunLit(wp, n, axis);
#else
    float lit = sunLit(wp, n, axis);
#endif
    // Kronendach: wie viel über und um das Pixel herum etwas über ihm schwebt (Kronen, Überhänge; ein Hang daneben zählt
    // nicht), fünf Stellen mit 2,5 Blöcken Abstand
    vec3 c = wp + n * 0.5;
    float cov = 0.0;
    for (int i = 0; i < 5; ++i) {
        vec2 o = i == 0 ? vec2(0.0) : i == 1 ? vec2(2.5, 0.0) : i == 2 ? vec2(-2.5, 0.0) : i == 3 ? vec2(0.0, 2.5) : vec2(0.0, -2.5);
        vec4 h = shTap(c.xz + o);
        cov += smoothstep(c.y + 1.0, c.y + 4.0, h.r) * smoothstep(c.y + 0.5, c.y + 1.5, h.g);
    }
    cov *= 0.2;
    float dark = 1.0 - lit * (1.0 - 0.5 * cov) + 0.2 * cov;  // ab 2.16 etwas heller (Stämme im Schatten wurden fast schwarz)
    if (wp.y < shTap(wp.xz).b - 0.1) dark *= 0.4;  // unter Wasser streut das Licht
    return clamp(dark, 0.0, 1.0);
}
/*SHD_LIB_END*/
#endif
// ab 2.16 lebendiges stehendes Wasser: weiches Rauschen, das sich langsam verschiebt (ohne Wellen, die Fläche bleibt flach).
// Gerechnet wird je Texel der Oberfläche (16 je Block), damit es zu den Pixel-Texturen passt. per = Wiederholung des Gitters.
float wHash(vec2 i, float per) { i = mod(i, per); return fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5453); }
float wNoise(vec2 p, float per) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(wHash(i, per), wHash(i + vec2(1.0, 0.0), per), f.x), mix(wHash(i + vec2(0.0, 1.0), per), wHash(i + vec2(1.0, 1.0), per), f.x), f.y);
}
#ifdef DVH_RT
in mediump vec3 v_light0;
#ifdef DVH_WATERPROG
// ab 2.20 nur im Programm für das Wasser: Auf manchen Grafikeinheiten kostete dieser Teil in jedem Programm Zeit, das ihn
// enthielt, auch wo er nie ausgeführt wurde (Gelände, Laub)
uniform mediump sampler2D u_rtLut;
uniform vec3 u_hor, u_zen, u_glow, u_sunDir;  // (wie im Vertex-Shader)
uniform float u_glowAmt;
uniform float u_fogEnd;
// Spiegelung: der erste sichtbare Block entlang des Strahls ab o (Gitterkoordinaten). rgb = seine Kachel im Licht light
// (oben hell, Seiten und Unterseite dunkler), a = 1 und dist = Weg dorthin; a = 0: nichts getroffen (Himmel).
vec4 rtTrace(vec3 o, vec3 d, vec3 light, out float dist) {
    vec3 fw = vec3(d.x >= 0.0 ? 1.0 : 0.0, d.y >= 0.0 ? 1.0 : 0.0, d.z >= 0.0 ? 1.0 : 0.0);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    vec3 ax = vec3(0.0, 1.0, 0.0);  // Achse der zuletzt durchquerten Zellwand
    float t = 0.0;
    dist = 0.0;
    vec3 l16 = vec3(-1e6);
    float occ16 = 1.0;
    for (int i = 0; i < 56; ++i) {
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) break;
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.1) {
            tt = ((c16 + fw) * 16.0 - o) * inv;  // ab 2.20 nichts in den 16 x 16 x 16 Blöcken
        } else {
        vec3 c4 = floor(p * 0.25);
        if (rtCoarse(c4) < 0.1) {
            tt = ((c4 + fw) * 4.0 - o) * inv;
        } else {
            vec3 c = floor(p);
            float code = rtCode(c);
            if (code > 0.5 && t > 0.0) {
                vec3 ph = o + d * t;
                vec2 uv;
                float row = 2.0, sh = 0.85;
                if (ax.y > 0.5) { uv = fract(ph.xz); row = d.y > 0.0 ? 1.0 : 0.0; sh = d.y > 0.0 ? 0.55 : 1.0; }
                else if (ax.x > 0.5) { uv = vec2(fract(ph.z), 1.0 - fract(ph.y)); sh = 0.70; }
                else uv = vec2(fract(ph.x), 1.0 - fract(ph.y));
                vec4 m = texelFetch(u_rtLut, ivec2(int(code + 0.5), int(row)), 0);
                float lod = clamp(log2(max(t, 1.0) * 0.12), 0.0, 4.0);  // weiter weg gröber (kein Flimmern)
                if (code < 47.5) lod = max(lod, 2.0);                      // Laub: Löcher und Blätter gemittelt
                vec3 col = textureLod(u_tex, (floor(m.rg * 255.0 + 0.5) + clamp(uv, 0.03, 0.97)) / 64.0, lod).rgb;
                dist = t;
                return vec4(col * (m.b > 0.5 ? vec3(1.0) : light * sh), 1.0);
            }
            tt = (c + fw - o) * inv;
        }
        }
        float tn = min(tt.x, min(tt.y, tt.z));
        ax = vec3(tt.x <= tn ? 1.0 : 0.0, tt.y <= tn ? 1.0 : 0.0, tt.z <= tn ? 1.0 : 0.0);
        t = max(tn, t + 0.004);
    }
    return vec4(0.0);
}
// Himmelsfarbe in einer Richtung: dieselbe Formel wie skyDir im Vertex-Shader
vec3 rtSky(vec3 d) {
    float e = d.y;
    vec3 c = mix(u_hor, u_zen, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_sunDir), 0.0);
    float s2 = s * s, s4 = s2 * s2;
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));
    float g = u_glowAmt * (0.95 * s4 * s4 + 0.45 * s2) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));
    return mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
}
/*RTX_WATER*/
#ifdef DVH_FAR
// ab 2.31: Was die Stelle rp des Wassers (Höhe wy) in Richtung d von der fernen Landschaft spiegelt: rgb = Farbe ohne Licht,
// schon mit der Deckkraft malgenommen, a = Deckkraft. Liegt das Wasser auf der Höhe des Fernbilds (u_farPlane), wird es
// dort gelesen, wohin die Spiegelrichtung zeigt (u_farX, u_farY, u_farL: Richtung -> Stelle im Bild); sonst (ein Teich auf
// anderer Höhe) sucht der Strahl selbst.
uniform mediump sampler2D u_farBuf;
uniform vec3 u_farX, u_farY, u_farL;
uniform float u_farPlane;
vec4 farWater(vec3 rp, float wy, vec3 d, float camD) {
    if (u_farP.z <= 0.0) return vec4(0.0);
    if (abs(wy - u_farPlane) < 0.5) {
        vec3 v = vec3(d.x, -d.y, d.z);
        float f = dot(v, u_farL);
        if (f > 1e-3) return textureLod(u_farBuf, clamp(vec2(dot(v, u_farX), dot(v, u_farY)) / f + 0.5, 0.0, 1.0), 0.0);
    }
    vec3 col;
    float sh, k;
    float t = farTrace(rp, d, col, sh, k);
    if (t < 0.0) return vec4(0.0);
    float fg = clamp((camD + t) / max(u_fogEnd, 1.0), 0.0, 1.0);
    float a = k * (1.0 - fg * fg);
    return vec4(col * sh * a, a);
}
#endif
#endif
#endif
void main() {
    vec3 shN = vec3(0.0);
    vec2 wpFw = fwidth(v_wp.xz);  // ab 2.32 Blöcke je Bildpunkt (für alle Pixel gerechnet; das Wasser blendet damit sein feines Muster aus)
#if defined(DVH_RTX) && defined(DVH_SHD)
    shN = cross(dFdx(v_rp), dFdy(v_rp));  // ab 2.24 ULTRA: jede Fläche braucht ihre Richtung
#elif defined(DVH_RT)
    if (u_shadow > 0.0 || u_rtLN > 0) shN = cross(dFdx(v_rp), dFdy(v_rp));  // (für alle Pixel gleich; ab 2.16 aus v_rp: genau)
#else
    if (u_shadow > 0.0) shN = cross(dFdx(v_rp), dFdy(v_rp));  // (u_shadow ist für alle Pixel gleich; ab 2.16 aus v_rp: genau)
#endif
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
    float glint = 0.0, fres = 0.0;
    vec2 ripG = vec2(0.0);  // ab 2.21 Steigung der Wellen an dieser Stelle
#ifdef DVH_WATERPROG
    vec3 rtDir = vec3(0.0, 1.0, 0.0);  // ab 2.19 RAYTRACING: Richtung der Spiegelung, Stärke (0 = keine) und Blickwinkel
    float rtK = 0.0, rtCos = 1.0;
#ifdef DVH_RTX
    float rtxW = 0.0;        // ab 2.24 ULTRA: stehendes Wasser von oben gesehen: durchsichtig, mit Brechung
    vec2 rtxOff = vec2(0.0);
#endif
#endif
    if (u_water > 0.5 && sp == 0.0 && all(equal(cell, u_waterCell))) {  // ab 2.16 stehendes Wasser lebendiger
        vec3 wn = cross(dFdx(v_rp), dFdy(v_rp));
        if (abs(wn.y) > 0.7 * length(wn)) {  // nur die Oberfläche (ab 2.21 auch, wo sie schräg zwischen zwei Höhen verläuft)
)" R"(            vec2 tq = mod(floor(v_wp.xz * 16.0), 1600.0) + 0.5;  // Texel; das Rauschgitter wiederholt sich alle 100 Blöcke nahtlos
            float tm = u_time;
            float n1 = wNoise(tq * 0.1 + vec2(tm * 0.30, tm * 0.11), 160.0);
            float n2 = wNoise(tq * 0.15 - vec2(tm * 0.09, tm * 0.27), 240.0);
            float r = n1 * n2;
            // ab 2.32: Ist ein Texel des Rauschens (1/16 Block) kleiner als ein Bildpunkt, wird das Muster ausgeblendet. Bis 2.31
            // entstanden in der Ferne und bei flachem Blick Streifen und Ringe (Moire), vor allem in den Spiegelungen, deren
            // Richtung das Rauschen leicht dreht. Ebenso die Wellen (ein Feld je halben Block).
            float pxB = max(wpFw.x, wpFw.y);
            float nAA = 1.0 - smoothstep(0.035, 0.11, pxB);
            float rAA = 1.0 - smoothstep(0.25, 0.7, pxB);
            n1 = mix(0.5, n1, nAA); n2 = mix(0.5, n2, nAA);
            t.rgb *= mix(0.96, 0.9 + 0.22 * smoothstep(0.12, 0.5, r), nAA);  // hellere und dunklere Flecken wandern langsam
            glint = smoothstep(0.58, 0.78, r) * nAA;               // kleine Lichtfunken auf den hellsten Stellen
            if (u_rip > 0.0) {  // ab 2.21 Wellen: eine Flanke heller, die andere dunkler, Lichtfunken auf den steilsten Stellen
                vec4 rw = texture(u_ripTex, v_wp.xz * (2.0 / 256.0));
                ripG = (rw.rg - 0.502) * 2.0 * u_rip * rAA * (1.0 - smoothstep(46.0, 60.0, distance(v_wp.xz, u_shPl)));
                t.rgb *= 1.0 + clamp(dot(ripG, vec2(0.6, 0.8)) * 2.2, -0.35, 0.6);
                glint = max(glint, smoothstep(0.14, 0.42, length(ripG)));
            }
            vec3 vd = normalize(u_cam - v_rp);
            fres = pow(1.0 - clamp(abs(vd.y), 0.0, 1.0), 4.0);     // flacher Blick: mehr Himmel, steiler Blick: klarer
            t.rgb = mix(vec3(dot(t.rgb, vec3(0.299, 0.587, 0.114))), t.rgb, 0.88);  // etwas weniger satt
#ifdef DVH_WATERPROG
            // ab 2.19 RAYTRACING: gespiegelter Blick; die Fläche bleibt flach, das Rauschen lässt die Spiegelung leicht schwanken
            if (u_rt > 0.5 && u_under < 0.5 && vd.y > 0.0) {
                // ab 2.20 steil von oben gesehen spiegelt Wasser kaum (unter einem Zehntel): dort ohne Strahl, mit weichem Übergang
                rtK = (1.0 - smoothstep(76.0, 90.0, distance(v_wp.xz, u_shPl))) * (1.0 - smoothstep(0.62, 0.78, vd.y));
                rtDir = reflect(-vd, normalize(vec3((n1 - 0.5) * 0.07 - ripG.x * 0.5, 1.0, (n2 - 0.5) * 0.07 - ripG.y * 0.5)));  // ab 2.21 mit den Wellen
                rtDir.y = max(rtDir.y, 0.02);
                rtDir = normalize(rtDir);
                rtCos = vd.y;
#ifdef DVH_RTX
                if (u_rtx > 0.5) { rtxW = 1.0; rtxOff = vec2(n1 - 0.5, n2 - 0.5) * 0.014 + ripG * 0.05; }
#endif
            }
#endif
        }
    }
    /*CUT*/if (t.a < u_cut) discard;  // durchsichtige Stellen (Laub)
    if (u_dith > 0.5) {
        float n = texture(u_noise, gl_FragCoord.xy / 64.0).r * (255.0 / 256.0) + 0.5 / 256.0;
        float lo = u_dLo;
        if (u_lodMaskOn > 0.5) lo = max(lo, texture(u_lodMask, (mod(floor(v_ext.zw / 16.0), 128.0) + 0.5) / 128.0).r);
        if (n < lo || n >= u_dHi) discard;
    }/*CUT_END*/
    vec3 lit = v_light;
    float wFade = 0.0;
#ifdef DVH_SHD
    float shM = 0.0, shB = 0.0, shCls = 0.0;  // ab 2.20 Schattenbild: Werte für die Maske (siehe oben)
#endif
#if defined(DVH_RT) && !defined(DVH_WATERPROG)
    // ab 2.19 RAYTRACING: Schatten im Licht der Lichtquellen (nur wo dieses Licht überhaupt etwas ausmacht)
    if (u_rtLN > 0 && u_water < 0.5) {
        vec3 dv = v_light - v_light0;
#ifdef DVH_SHD
        // ab 2.20 hier nur der Anteil dieses Lichts an der Helligkeit; der Schatten selbst kommt aus dem Schattenbild
        if (dot(dv, dv) > 0.0004) shB = 1.0 - dot(v_light0, vec3(0.299, 0.587, 0.114)) / max(dot(v_light, vec3(0.299, 0.587, 0.114)), 1e-4);
#else
        if (dot(dv, dv) > 0.0004) lit = mix(v_light0, v_light, rtLightVis(v_rp, shN));
#endif
    }
#endif
    if (v_ao != vec4(0.0)) {  // ab 2.04 Ecken-Schatten bilinear über die ganze Fläche (ab 2.05 fertige Werte je Ecke)
        vec2 l = clamp(v_uv * 64.0 - cell, 0.0, 1.0);
        float d = mix(mix(v_ao.x, v_ao.y, l.x), mix(v_ao.z, v_ao.w, l.x), l.y);
        if (u_water > 0.5) wFade = d;  // ab 2.21 im Wasser-Durchgang: so durchsichtig läuft dünnes Wasser am Rand aus (Mesher)
        else lit *= 1.0 - d * mix(0.35, 1.0, v_sk);  // Fackellicht nur leicht
    }
#ifdef DVH_SHD
    if (u_shadow > 0.0 && v_sk > 0.02) shM = smoothstep(0.1, 0.5, v_sk);  // ab 2.20 der Schatten selbst kommt aus dem Schattenbild
#ifdef DVH_RTX
    {  // ab 2.24 ULTRA: immer
#else
    if (shM > 0.0 || shB > 0.0) {  // Richtung der Fläche
#endif
        float nl = length(shN);
        if (nl > 1e-12 && !isinf(nl)) {
            vec3 n = shN / nl;
            if (dot(n, u_cam - v_rp) < 0.0) n = -n;
            vec3 an = abs(n);
            shCls = an.x > 0.9 ? (n.x > 0.0 ? 1.0 : 2.0) : an.y > 0.9 ? (n.y > 0.0 ? 3.0 : 4.0) : an.z > 0.9 ? (n.z > 0.0 ? 5.0 : 6.0) : 7.0;
        } else { shM = 0.0; shB = 0.0; }
    }
#elif !defined(DVH_WATERPROG)
    if (u_shadow > 0.0 && v_sk > 0.02) {  // ab 2.13 geworfene Schatten: dämpfen nur den Anteil des Himmelslichts
#ifdef DVH_RT
        // ab 2.19 mit RAYTRACING reichen die Schatten so weit wie die Blockdaten (core/RayTrace.h: FADE0, FADE1)
        float fd = u_rt > 0.5 ? 1.0 - smoothstep(76.0, 90.0, distance(v_wp.xz, u_shPl)) : 1.0 - smoothstep(96.0, 120.0, distance(v_wp.xz, u_shPl));
#else
        float fd = 1.0 - smoothstep(96.0, 120.0, distance(v_wp.xz, u_shPl));
#endif
        if (fd > 0.0) {  // ab 2.14 weich; im Schatten etwas kühler, wie vom blauen Himmel beleuchtet
            // ab 2.16 Himmelsanteil nur grob: v_sk ändert sich von Ecke zu Ecke, und über die zwei Dreiecke einer Fläche
            // gemittelt zeichnete das diagonale Muster in die Schatten
            float k = u_shadow * fd * smoothstep(0.1, 0.5, v_sk) * shadowDark(v_wp, v_rp, shN);
            // ab 2.18 abgesichert: ein ungültiger Wert (NaN) machte auf Direct3D (Xbox) ganze Flächen schwarz, z. B. Tiere unter
            // Bäumen; ganz schwarz wird ein Schatten nie
            if (isnan(k) || isinf(k)) k = 0.0;
            k = clamp(k, 0.0, 0.85);
            lit *= (1.0 - k) * mix(vec3(1.0), vec3(0.93, 0.97, 1.07), min(k * 2.0, 1.0));
        }
    }
#endif
    float emA = 0.0;
    if (v_ext.y > 1.5) {  // leuchtet, ohne Licht auszusenden
        float em = texture(u_emit, v_uv).r;
        lit = max(lit, vec3(em));
        emA = em;
#ifdef DVH_SHD
        shM *= 1.0 - em; shB *= 1.0 - em;  // (was selbst leuchtet, dunkelt ein Schatten nicht ab)
#endif
    }
    vec3 c = t.rgb * lit * u_tint;
    float ta = t.a > 0.99 ? 1.0 : t.a;  // ab 1.63: halbdurchsichtige Kacheln (Geleeblock) im Wasser-Durchgang
    float a = u_alpha * ta * min(v_ext.y, 1.18) * (1.0 - wFade);  // ab 1.79 tiefes Wasser dichter
    if (glint > 0.0 || fres > 0.0) {  // ab 2.16 Wasser: Funken (folgen dem Licht, nachts kaum), Himmel bei flachem Blick
        c += glint * 0.28 * lit * vec3(0.95, 0.98, 1.0);
#ifdef DVH_WATERPROG
#ifdef DVH_RTX
        if (rtxW > 0.5 && u_gSize.x > 0.5) {
            // ab 2.24 ULTRA: Das Wasser ist durchsichtig. Hinter ihm steht das Bild der Welt ohne Wasser (u_scene, halbe
            // Auflösung), leicht versetzt gelesen (Brechung: das Rauschen und die Wellen verschieben es). Je länger der Weg
            // des Blicks durch das Wasser, desto mehr schluckt es (Rot zuerst) und desto mehr zeigt es seine eigene Farbe.
            vec2 suv = gl_FragCoord.xy / u_gSize;
            float zsn = gl_FragCoord.z * 2.0 - 1.0;
            float zs = 2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zsn * (u_zNF.y - u_zNF.x));
            vec2 hs = vec2(textureSize(u_shBuf, 0));
            vec2 ruv = clamp(suv + rtxOff * clamp(8.0 / zs, 0.12, 1.0), vec2(0.001), vec2(0.999));
            vec4 tb = texelFetch(u_shBuf, ivec2(ruv * hs), 0);
            float zb = (tb.g * 65280.0 + tb.b * 255.0) * (256.0 / 65535.0);
            if (zb < zs + 0.03) {  // an der versetzten Stelle liegt etwas vor dem Wasser: ohne Versatz
                ruv = suv;
                tb = texelFetch(u_shBuf, ivec2(suv * hs), 0);
                zb = (tb.g * 65280.0 + tb.b * 255.0) * (256.0 / 65535.0);
            }
            float thick = max(zb - zs, 0.0) * distance(v_rp, u_cam) / max(zs, 1e-3);
            vec3 scene = texture(u_scene, ruv).rgb;
            vec3 T = exp(-thick * vec3(0.30, 0.085, 0.07));
            float body = clamp(1.0 - exp(-thick * 0.20), 0.10, 0.92);
            c = mix(scene * T, c, body);
            a = 1.0 - wFade;
        }
        if (rtK > 0.0 && u_rtx > 0.5) {
            // ab 2.24 ULTRA: der gespiegelte Strahl sieht alles (Formen, Pflanzen, Tiere, Spieler, Wolken)
            bool rMiss;
            vec3 refl = rtxReflectNear(v_rp + vec3(0.0, 0.02, 0.0), rtDir, lit, distance(v_rp, u_cam), v_ext.x, rMiss);
#ifdef DVH_FAR
            if (rMiss && v_ext.x > 0.02) {  // ab 2.31: jenseits der Blockdaten die ferne Landschaft (farWater)
                vec4 fw4 = farWater(v_rp + vec3(0.0, 0.02, 0.0), v_wp.y, rtDir, distance(v_rp, u_cam));
                float fs = min(v_ext.x * 4.0, 1.0);
                refl = refl * (1.0 - fw4.a * fs) + fw4.rgb * lit * fs;
            }
#endif
            float fresFar = fres * (1.0 - rtK);
            c = mix(c, v_fogC * max(lit.g, 0.25), fresFar * 0.4);
            a = mix(a * 0.92, min(1.0, a + 0.12), fresFar);
            float F = (0.06 + 0.94 * pow(1.0 - clamp(rtCos, 0.0, 1.0), 3.0)) * rtK * clamp(0.75 + u_sunDir.y * 3.0, 0.5, 1.0);
            c = mix(c, refl, F);
            a = a + (1.0 - a) * F;
        } else
#endif
        if (rtK > 0.0) {
            // ab 2.19 RAYTRACING: Das Wasser spiegelt, was der gespiegelte Strahl trifft: einen Block (im Licht der Wasserfläche,
            // mit dem Nebel der ganzen Strecke) oder den Himmel samt Sonne bzw. Mond. Flach gesehen spiegelt es stark, von oben
            // kaum. Wo die Strahlen ausblenden (rtK), übernimmt die einfache Himmelsfarbe wie ohne Raytracing.
            float rd = 0.0;
            vec4 h = rtTrace(v_rp + u_rtOrg + vec3(0.0, 0.02, 0.0), rtDir, lit, rd);
            vec3 skyR = mix(u_caveFog, rtSky(rtDir), v_ext.x);  // (in der Höhle gibt es keinen Himmel)
            vec3 refl;
            if (h.a > 0.5) {
                float fgr = clamp((distance(v_rp, u_cam) + rd) / u_fogEnd, 0.0, 1.0);
                refl = mix(h.rgb, skyR, fgr * fgr);
            } else {
                float day = clamp(u_sunDir.y * 6.0, 0.0, 1.0), night = clamp(-u_sunDir.y * 6.0, 0.0, 1.0);
                refl = skyR + v_ext.x * (vec3(1.0, 0.93, 0.78) * 1.4 * day * pow(max(dot(rtDir, u_sunDir), 0.0), 220.0) +
                                         vec3(0.75, 0.82, 1.0) * 0.5 * night * pow(max(dot(rtDir, -u_sunDir), 0.0), 260.0));
#ifdef DVH_FAR
                if (v_ext.x > 0.02) {  // ab 2.31: jenseits der Blockdaten spiegelt die ferne Landschaft, nicht mehr nur der Himmel
                    vec4 fw4 = farWater(v_rp + vec3(0.0, 0.02, 0.0), v_wp.y, rtDir, distance(v_rp, u_cam));
                    float fs = min(v_ext.x * 4.0, 1.0);
                    refl = refl * (1.0 - fw4.a * fs) + fw4.rgb * lit * fs;
                }
#endif
            }
            float fresFar = fres * (1.0 - rtK);
            c = mix(c, v_fogC * max(lit.g, 0.25), fresFar * 0.4);
            a = mix(a * 0.92, min(1.0, a + 0.12), fresFar);
            // nachts spiegelt das Wasser schwächer: der Himmel ist dann fast schwarz, und das Wasser soll erkennbar bleiben
            float F = (0.06 + 0.94 * pow(1.0 - clamp(rtCos, 0.0, 1.0), 3.0)) * rtK * clamp(0.75 + u_sunDir.y * 3.0, 0.5, 1.0);
            c = mix(c, refl, F);
            a = a + (1.0 - a) * F;
        } else {
            c = mix(c, v_fogC * max(lit.g, 0.25), fres * 0.4);
            a = mix(a * 0.92, min(1.0, a + 0.12), fres);
        }
#else
        c = mix(c, v_fogC * max(lit.g, 0.25), fres * 0.4);
        a = mix(a * 0.92, min(1.0, a + 0.12), fres);
#endif
    }
    vec3 fogC = mix(u_caveFog, v_fogC, v_ext.x);  // ab 2.04 Himmelsfarbe in Blickrichtung (ab 2.05 je Ecke)
    float fg = v_fog * v_fog;
    if (u_under > 0.5) {  // naher blauer Nebel (ab 1.96 ohne Lichtflecken bzw. Lichtnetze: entfernt)
        fogC = u_waterFog; fg = v_fog;
    }
    float fogK = max(fg, 1.0 - u_fade);
    vec3 fin = mix(c, fogC, fogK);
    if (u_emitA > 0.5) {  // ab 2.28
        if (all(equal(cell, u_lavaCell))) emA = 1.0;
        a = emA > 0.004 ? 0.70 - 0.30 * emA * (1.0 - fogK) : 1.0;
    }
    o_color = vec4(fin, a);
#ifdef DVH_SHD
    // Der Schatten nimmt nur vom Licht der Fläche, nicht vom Nebel davor: Anteil der Fläche an der fertigen Farbe (Helligkeit)
    const vec3 LUM = vec3(0.299, 0.587, 0.114);
    float shR = (1.0 - fogK) * dot(c, LUM) / max(dot(fin, LUM), 1e-4);
#ifdef DVH_RTX
    o_mask = vec4((shCls * 32.0 + floor(clamp(shM * shR, 0.0, 1.0) * 31.0 + 0.5)) / 255.0, clamp(shB * shR, 0.0, 1.0),
                  clamp(dot(lit, LUM), 0.0, 1.0), clamp(shR, 0.0, 1.0));
#else
    o_mask = vec4((shCls * 32.0 + floor(clamp(shM * shR, 0.0, 1.0) * 31.0 + 0.5)) / 255.0, clamp(shB * shR, 0.0, 1.0), 0.0, 0.0);
#endif
#endif
})";

// ab 2.10 ferne Landschaft (LOD): eigener, schlanker Fragment-Shader. Farbe aus der Palette, Licht und Nebelfarbe wie im
// Welt-Shader (gleicher Vertex-Shader, dazu die Weltlage v_wpos), dazu ein leichtes Hell-Dunkel je Block, damit die Ferne
// nicht glatt wie Plastik wirkt und zu den Texturen in der Nähe passt. /*DITH*/../*DITH_END*/ = Überblendung (nur im zweiten Programm).
static const char* LOD_FS = R"(#version 300 es
precision highp float;
precision highp int;
in vec2 v_uv;
in mediump vec3 v_light;
in mediump float v_fog;
in vec4 v_ext;
in vec3 v_fogC;
in vec3 v_wpos;
uniform sampler2D u_tex;
uniform float u_fade;
uniform float u_under;
uniform vec3 u_caveFog;
uniform vec3 u_waterFog;
uniform float u_dith;
uniform float u_dLo;
uniform float u_dHi;
uniform float u_lodMaskOn;
uniform sampler2D u_noise;
uniform sampler2D u_lodMask;
out vec4 o_color;
void main() {
    /*DITH*/if (u_dith > 0.5) {
        float n = texture(u_noise, gl_FragCoord.xy / 64.0).r * (255.0 / 256.0) + 0.5 / 256.0;
        float lo = u_dLo;
        if (u_lodMaskOn > 0.5) lo = max(lo, texture(u_lodMask, (mod(floor(v_ext.zw / 16.0), 128.0) + 0.5) / 128.0).r);
        if (n < lo || n >= u_dHi) discard;
    }/*DITH_END*/
    vec3 c = texture(u_tex, v_uv).rgb;
    // Block hinter der Fläche: Flächenrichtung aus den Ableitungen der Weltlage, dann eine halbe Einheit in den Block hinein
    vec3 nr = cross(dFdx(v_wpos), dFdy(v_wpos));
    vec3 an = abs(nr);
    vec3 off = (an.x >= an.y && an.x >= an.z) ? vec3(sign(nr.x), 0.0, 0.0) : (an.y >= an.z ? vec3(0.0, sign(nr.y), 0.0) : vec3(0.0, 0.0, sign(nr.z)));
    ivec3 q = ivec3(mod(floor(v_wpos - off * 0.5), 1024.0));
    uint h = uint(q.x) * 73856093u ^ uint(q.y) * 19349663u ^ uint(q.z) * 83492791u;
    h ^= h >> 13u; h *= 0x5bd1e995u; h ^= h >> 15u;
    c *= 0.94 + 0.12 * (float(h & 255u) / 255.0);
    vec3 fogC = mix(u_caveFog, v_fogC, v_ext.x);
    float fg = v_fog * v_fog;
    if (u_under > 0.5) { fogC = u_waterFog; fg = v_fog; }
    o_color = vec4(mix(c * v_light, fogC, max(fg, 1.0 - u_fade)), 1.0);
})";

// ab 1.79 Renderqualität: das kleinere Zwischenbild der Welt bildschirmfüllend und weich vergrößert zeichnen
static const char* BLIT_VS = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
out vec2 v_uv;
void main() {
    v_uv = a_pos * 0.5 + 0.5;
    gl_Position = vec4(a_pos, 0.0, 1.0);
})";

static const char* BLIT_FS = R"(#version 300 es
precision mediump float;
in vec2 v_uv;
uniform sampler2D u_tex;
uniform vec3 u_gain;  // ab 2.05 Farbkurve: Farbe * (1 + u_gain) - u_off (0 = unverändert)
uniform vec3 u_off;
uniform float u_gammaInv;  // ab 2.18 Gamma: Farbe hoch u_gammaInv (1 = unverändert)
out vec4 o_color;
void main() {
    // ab 2.20 wie ohne Zwischenbild (drawColorCurve): dort wird schon nach dem ersten Schritt auf 1 begrenzt. Vorher war der
    // helle Himmel mit Zwischenbild eine Spur anders gefärbt als ohne.
    vec3 c = clamp(min(texture(u_tex, v_uv).rgb * (vec3(1.0) + u_gain), 1.0) - u_off, 0.0, 1.0);
    o_color = vec4(pow(c, vec3(u_gammaInv)), 1.0);
}
)";

// ab 2.28 vier Einstellungen unter GRAFIK, jede für sich schaltbar (Vorgabe AUS): GLUEHEN, FILMLOOK, LICHTFARBEN, NEBEL.
// Die ersten beiden wirken beim Übertragen des fertigen Weltbilds auf den Bildschirm:
//   GLUEHEN: Was sehr hell ist oder selbst leuchtet (Sonne, Mond, Lava, Lampen, Fackeln, Erzadern, Glanzlichter auf dem
//      Wasser), strahlt in seine Umgebung aus. ATMO_PRE_FS sucht diese Stellen heraus (ein Viertel der Auflösung),
//      ATMO_DOWN_FS halbiert weiter (jede Stufe ein breiterer Schein), ATMO_UP_FS legt die Stufen von der kleinsten her
//      wieder zusammen.
//   FILMLOOK: Farbkurve wie bei einem Film (ATMO_FINAL_FS). Bild und Glühen werden als Lichtmengen zusammengezählt (nicht
//      als Bildschirmwerte); was über einen Schwellwert hinausgeht, läuft weich aus, statt hart abzuschneiden. Dunkle und
//      mittlere Töne bleiben, wie sie sind.
// LICHTFARBEN (warmes Sonnenlicht, kühlere Schatten, eigene Himmelsfarben) steckt in atmoSky und u_atmo der Schatten-
// Programme, NEBEL in ATMO_FOG_FS weiter unten.
// Die Zwischenbilder des Glühens speichern die Wurzel aus Lichtmenge / 16: so reichen 8 Bit je Farbe auch im Dunkeln, und es
// passt bis zum Sechzehnfachen von Weiß hinein (Sonne, Glut im Dunkeln).
static const char* ATMO_PRE_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
uniform sampler2D u_tex;       // Bild der Welt; seine Deckkraft trägt das Leuchten (siehe WORLD_FS, u_emitA)
uniform vec2 u_texel;          // 1 / Größe des Bildes
uniform vec4 u_thr;            // x = ab dieser Lichtmenge glüht es, y = Breite des Übergangs, z = Verstärkung, w = Verstärkung für selbst Leuchtendes
uniform vec3 u_ray0, u_rayX, u_rayY;  // Blickrichtung je Bildpunkt (nicht normiert), für die Sonne
uniform vec4 u_sun;            // xyz = Richtung zur Sonne bzw. zum Mond, w = Stärke ihres Scheins (0 = keiner)
uniform vec4 u_sunCol;         // rgb = Farbe des Scheins, a = Kosinus des Randes der Scheibe
out vec4 o_color;
vec3 pick(vec2 uv) {
    vec4 c = texture(u_tex, uv);
    vec3 l = c.rgb * c.rgb;
    // Rot zählt voll, Grün und Blau weniger: Glut und Feuer glühen, der blaue Himmel und Wiesen nicht
    float br = max(l.r, max(l.g * 0.85, l.b * 0.55));
    // was selbst leuchtet (Lava, Erzadern, Leuchtpilze), steht in der Deckkraft des Bildes (WORLD_FS, u_emitA): auch wenn es
    // im Bild gar nicht hell ist, glüht es
    float glow = c.a > 0.35 ? clamp((0.70 - c.a) * (1.0 / 0.30), 0.0, 1.0) : 0.0;
    return l * (u_thr.z * smoothstep(u_thr.x, u_thr.x + u_thr.y, br) + u_thr.w * glow);
}
void main() {
    // vier Proben, jede mittelt 2 x 2 Bildpunkte: zusammen die 4 x 4 Bildpunkte, für die dieser Viertel-Bildpunkt steht.
    // Einzelne sehr helle Punkte zählen weniger, sonst flackert ihr Schein, wenn sie beim Bewegen über die Bildpunkte wandern.
    vec3 a = pick(v_uv + u_texel * vec2(-1.0, -1.0)), b = pick(v_uv + u_texel * vec2(1.0, -1.0));
    vec3 c = pick(v_uv + u_texel * vec2(-1.0, 1.0)), d = pick(v_uv + u_texel * vec2(1.0, 1.0));
    float wa = 1.0 / (1.0 + max(a.r, max(a.g, a.b))), wb = 1.0 / (1.0 + max(b.r, max(b.g, b.b)));
    float wc = 1.0 / (1.0 + max(c.r, max(c.g, c.b))), wd = 1.0 / (1.0 + max(d.r, max(d.g, d.b)));
    vec3 s = (a * wa + b * wb + c * wc + d * wd) / (wa + wb + wc + wd);
    if (u_sun.w > 0.0) {  // die Scheibe von Sonne oder Mond, wo sie zu sehen ist: viel heller als Weiß
        vec2 px = v_uv / u_texel;
        vec3 rd = normalize(u_ray0 + u_rayX * px.x + u_rayY * px.y);
        float cs = dot(rd, u_sun.xyz);
        if (cs > u_sunCol.a - 0.004) {
            // sichtbar ist sie, wo ATMO_SUN_FS sie markiert hat (Deckkraft 0, hinter Wolken bis 0,3): nicht hinter Bergen,
            // Bäumen und der Hand, hinter Wolken schwächer
            float open = clamp((0.30 - texture(u_tex, v_uv).a) * (1.0 / 0.30), 0.0, 1.0);
            s += u_sunCol.rgb * (u_sun.w * open * smoothstep(u_sunCol.a - 0.004, u_sunCol.a, cs));
        }
    }
    o_color = vec4(sqrt(min(s * 0.0625, vec3(1.0))), 1.0);
})";

static const char* ATMO_DOWN_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
uniform sampler2D u_tex;
uniform vec2 u_texel;  // 1 / Größe der Quelle
out vec4 o_color;
vec3 rd(vec2 uv) { vec3 v = texture(u_tex, uv).rgb; return v * v; }
void main() {
    vec3 s = rd(v_uv) * 4.0 + rd(v_uv + u_texel * vec2(-1.0, -1.0)) + rd(v_uv + u_texel * vec2(1.0, -1.0)) +
             rd(v_uv + u_texel * vec2(-1.0, 1.0)) + rd(v_uv + u_texel * vec2(1.0, 1.0));
    o_color = vec4(sqrt(s * 0.125), 1.0);
})";

static const char* ATMO_UP_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
uniform sampler2D u_tex;   // die kleinere (breitere) Stufe
uniform sampler2D u_tex2;  // diese Stufe
uniform vec2 u_texel;      // 1 / Größe der kleineren Stufe
uniform vec2 u_k;          // Gewichte: kleinere Stufe, diese Stufe
out vec4 o_color;
vec3 rd(vec2 uv) { vec3 v = texture(u_tex, uv).rgb; return v * v; }
void main() {
    vec3 s = (rd(v_uv + u_texel * vec2(-0.5, -0.5)) + rd(v_uv + u_texel * vec2(0.5, -0.5)) +
              rd(v_uv + u_texel * vec2(-0.5, 0.5)) + rd(v_uv + u_texel * vec2(0.5, 0.5))) * 0.25;
    vec3 t = texture(u_tex2, v_uv).rgb;
    o_color = vec4(sqrt(min(s * u_k.x + t * t * u_k.y, vec3(1.0))), 1.0);
})";

static const char* ATMO_FINAL_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
uniform sampler2D u_tex;    // Bild der Welt
uniform sampler2D u_bloom;  // Glühen (ein Viertel der Auflösung)
uniform vec3 u_gain;        // Farbkurve der Einstellung KONTRAST wie in BLIT_FS
uniform vec3 u_off;
uniform float u_gammaInv;
uniform vec4 u_film;        // x = Stärke des Glühens (0 = ohne GLUEHEN), y = Belichtung, z = ab hier läuft Helles weich aus (1 = ohne FILMLOOK), w = Farbsättigung
out vec4 o_color;
void main() {
    vec3 c = texture(u_tex, v_uv).rgb;
    vec3 b = texture(u_bloom, v_uv).rgb;
    vec3 l = c * c * u_film.y + b * b * (16.0 * u_film.x);
    // Schulter: bis u_film.z unverändert, darüber nähert sich jede Farbe dem vollen Wert, ohne ihn zu erreichen. Sehr helle
    // farbige Stellen werden dabei heller und blasser (Glut geht von Rot über Orange nach Gelbweiß).
    float k = u_film.z;
    if (k < 0.999) {
        vec3 hi = k + (1.0 - k) * (1.0 - exp(-max(l - k, 0.0) / (1.0 - k)));
        l = mix(l, hi, step(vec3(k), l));
    }
    float g = dot(l, vec3(0.2126, 0.7152, 0.0722));
    l = max(mix(vec3(g), l, u_film.w), 0.0);
    c = sqrt(l);
    // feines Raster gegen Stufen in dunklen Verläufen (ein halber Schritt von 8 Bit)
    float n = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    c += (n - 0.5) * (1.0 / 255.0);
    c = clamp(min(c * (vec3(1.0) + u_gain), 1.0) - u_off, 0.0, 1.0);
    o_color = vec4(pow(c, vec3(u_gammaInv)), 1.0);
})";

// ab 2.28 GLUEHEN: Die Scheibe von Sonne bzw. Mond markieren, wo sie zu sehen ist (freier Himmel): Deckkraft 0. Läuft nach
// der Welt und vor der Hand (die Hand löscht die Tiefe und überdeckt mit ihrer eigenen Deckkraft, was sie verdeckt). Das
// Glühen (ATMO_PRE_FS) strahlt nur von den markierten Bildpunkten aus.
static const char* ATMO_SUN_FS = R"(#version 300 es
precision highp float;
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_cloudBuf;  // ab 2.29 WOLKEN: REALISTISCH (ATMO_CLOUD_FS); a = Durchlass
uniform vec4 u_cloudK;                 // x = 1: es gibt diese Wolken, zw = 1 / Größe des Weltbilds
uniform vec3 u_ray0, u_rayX, u_rayY;
uniform vec4 u_sun;  // xyz = Richtung zur Scheibe, w = Kosinus ihres Randes
// ab 2.29 zwei Durchgänge. u_disc.a >= 0: die Scheibe der Sonne zeichnen (rgb = Farbe, a = Deckkraft; rund und hell, statt der
// gezeichneten Kachel, deren gelber Rand als Ring um das Glühen stand; die Wolken legt ATMO_FOG_FS danach darüber).
// u_disc.a < 0: markieren (nur die Deckkraft des Bildes): 0 = frei, hinter Wolken entsprechend mehr, bis 0,3.
uniform vec4 u_disc;
out vec4 o_color;
void main() {
    if (texelFetch(u_gDepth, ivec2(gl_FragCoord.xy), 0).r < 0.99999) discard;
    vec3 rd = normalize(u_ray0 + u_rayX * gl_FragCoord.x + u_rayY * gl_FragCoord.y);
    float cs = dot(rd, u_sun.xyz);
    if (cs < u_sun.w - 0.0008) discard;
    if (u_disc.a < 0.0) {
        float tc = u_cloudK.x > 0.5 ? texture(u_cloudBuf, gl_FragCoord.xy * u_cloudK.zw).a : 1.0;
        o_color = vec4(0.0, 0.0, 0.0, 0.30 * (1.0 - tc));
    } else o_color = vec4(u_disc.rgb, u_disc.a * smoothstep(u_sun.w - 0.0008, u_sun.w + 0.0004, cs));
})";

// ab 2.29 Einstellung WOLKEN: REALISTISCH. Statt der flachen Kästen (core/Clouds.h) eine 14 Blöcke dicke Schicht aus weichen
// Wolken über der Baugrenze: unten flach, oben bauschig, von Sonne bzw. Mond beschienen, mit Schatten in sich selbst und
// hellem Rand gegen das Licht. Wo Wolken stehen, sagt dieselbe Karte aus Wolkenzellen, aus der die Kästen gebaut werden und
// aus der mit ULTRA die Wolkenschatten kommen (u_cells, weich gelesen); ein umlaufendes Rauschen (u_noise) gibt die Buckel und
// Fransen. Je Viertel-Bildpunkt geht der Blickstrahl in 14 Schritten durch die Schicht; je Schritt zwei Proben Richtung Licht.
// Ausgabe: rgb = Licht der Wolken (schon mit ihrer Deckkraft), a = Durchlass. ATMO_FOG_FS legt sie auf den Himmel.
static const char* ATMO_CLOUD_FS = R"(#version 300 es
precision highp float;
in vec2 v_uv;
uniform mediump sampler2D u_cells;    // Wolkenzellen, geglättet (128 x 128, umlaufend; 8 Blöcke je Zelle)
uniform mediump sampler2D u_noise;    // Rauschen (128 x 128, umlaufend)
uniform vec3 u_ray0, u_rayX, u_rayY;  // Blickstrahl je Bildpunkt des Weltbilds
uniform vec2 u_gSize;                 // Größe des Weltbilds
uniform vec3 u_camPos;                // Kamera (Zeichenkoordinaten)
uniform vec4 u_cloud;                 // xy = Zeichenkoordinaten -> Wolkenraum (Blöcke), z = Wetter (0..1: mehr und dichtere Wolken), w = Unterkante
uniform vec4 u_cloudB;                // x = Dicke der Schicht, y = Zeit, z = so weit sind Wolken zu sehen, w = Dichte
uniform vec3 u_sunDir;                // Richtung zu Sonne bzw. Mond
uniform vec3 u_sunCol, u_ambTop, u_ambBot;
uniform highp sampler2D u_gDepth;     // ab 2.33 Tiefe des Weltbilds
uniform vec3 u_occ;                   // nahe und ferne Grenze der Tiefe, z = so nah verdeckt Gelände die Wolken ganz (0 = nicht prüfen)
out vec4 o_color;
// Dichte am Punkt cp (Wolkenraum; y = Höhe über der Unterkante)
float dens(vec3 cp) {
    float h = cp.y / u_cloudB.x;
    if (h <= 0.0 || h >= 1.0) return 0.0;
    vec2 q = cp.xz * (1.0 / 96.0) + u_cloudB.y * vec2(0.0022, 0.0009);  // (das Rauschen wandert langsam gegen die Zellen: die Wolken verändern sich im Ziehen)
    vec4 n = texture(u_noise, q);
    // die Zellen ein Stück verschoben lesen: so folgen die Ränder nicht dem Raster der Zellen
    float c = texture(u_cells, (cp.xz + (n.ba - 0.5) * 14.0) * (1.0 / 1024.0)).r;
    float cov = c + (n.r - 0.5) * 0.50 + u_cloud.z * 0.45;  // so viel Wolke steht hier (Wetter: mehr)
    // unten flach, oben rund: wo wenig Wolke ist, endet sie tiefer
    float top = clamp((cov - 0.38) * 2.4, 0.12, 1.0);
    float d = (cov - 0.52) * 3.2 * smoothstep(0.0, 0.08, h) * (1.0 - smoothstep(top * 0.5, top, h));
    if (d <= 0.0) return 0.0;
    // feines Rauschen nagt an Rändern und Oberseite (nimmt nur weg: im freien Himmel entsteht daraus nichts)
    float n2 = texture(u_noise, q * 3.3 + vec2(h * 0.31, 0.0)).g, n3 = texture(u_noise, q * 8.7 + vec2(0.0, h * 0.53)).r;
    return clamp(d - (n2 * 0.55 + n3 * 0.25) * (0.35 + 0.65 * h) * 0.9, 0.0, 1.0);
}
void main() {
    vec2 px = v_uv * u_gSize;
    vec3 rd = normalize(u_ray0 + u_rayX * px.x + u_rayY * px.y);
    o_color = vec4(0.0, 0.0, 0.0, 1.0);
    if (abs(rd.y) < 1.0e-4) return;
    float ta = (u_cloud.w - u_camPos.y) / rd.y, tb = (u_cloud.w + u_cloudB.x - u_camPos.y) / rd.y;
    float t0 = max(min(ta, tb), 0.0), t1 = min(max(ta, tb), u_cloudB.z);
    if (t1 <= t0) return;
    // ab 2.33: Wo Gelände, Bäume oder Höhlenwände den Himmel verdecken, wird die Wolke dahinter gar nicht erst gerechnet. Geprüft
    // wird alles, was dieser Bildpunkt nach dem Mitteln und beim Auflegen erreicht (gut 8 Bildpunkte ringsum); ist irgendwo
    // davon Himmel oder fernes Gelände zu sehen, wird gerechnet. Freier Himmel braucht dafür nur einen Lesezugriff.
    if (u_occ.z > 0.0) {
        ivec2 pc = ivec2(px), mx = ivec2(u_gSize) - 1;
        float lim = (u_occ.x + u_occ.y - 2.0 * u_occ.x * u_occ.y / u_occ.z) / (u_occ.y - u_occ.x) * 0.5 + 0.5;  // Tiefe in dieser Entfernung
        bool open = texelFetch(u_gDepth, clamp(pc, ivec2(0), mx), 0).r >= lim;
        for (int k = 0; k < 16 && !open; ++k) {
            ivec2 o = ivec2(k & 3, k >> 2) * 6 - 9;
            open = texelFetch(u_gDepth, clamp(pc + o, ivec2(0), mx), 0).r >= lim;
        }
        if (!open) return;
    }
    const int N = 14;
    float dt = (t1 - t0) / float(N);
    // jeder Bildpunkt setzt seine Proben etwas anders (festes Muster): so entstehen keine Stufen
    float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
    float cs = max(dot(rd, u_sunDir), 0.0);
    float cs2 = cs * cs;
    float ph = 0.62 + 0.85 * cs2 * cs2 * cs2;  // gegen das Licht gesehen leuchtet der Rand
    float low = 1.0 - smoothstep(0.05, 0.50, u_sunDir.y);  // tief stehende Sonne: ihr Licht trifft die Unterseiten
    float T = 1.0;
    vec3 L = vec3(0.0);
    for (int i = 0; i < N; ++i) {
        float t = t0 + (float(i) + jit) * dt;
        vec3 p = u_camPos + rd * t;
        vec3 cp = vec3(p.x + u_cloud.x, p.y - u_cloud.w, p.z + u_cloud.y);
        float d = dens(cp);
        if (d > 0.004) {
            float sh = exp(-(dens(cp + u_sunDir * 2.5) * 1.1 + dens(cp + u_sunDir * 7.0) * 1.7));
            float h = cp.y / u_cloudB.x;
            // dünne Stellen und Ränder sind heller: dort kommt mehr Licht hindurch
            vec3 col = (u_sunCol * (sh * ph + low * (1.0 - h) * 0.55) + mix(u_ambBot, u_ambTop, h)) * (1.12 - 0.22 * d);
            float a = (1.0 - exp(-d * dt * u_cloudB.w)) * (1.0 - smoothstep(u_cloudB.z * 0.62, u_cloudB.z, t));
            L += col * (T * a);
            T *= 1.0 - a;
            if (T < 0.03) break;
        }
    }
    o_color = vec4(L, T);
})";

// ab 2.30: Mittel über 3 x 3 Viertel-Bildpunkte des Wolkenbilds. ATMO_CLOUD_FS versetzt die Proben jedes Bildpunkts nach einem
// festen Muster (sonst stünden Stufen in den Wolken); dieses Muster war in 2.29 selbst zu sehen, als feines Raster in den
// Wolken, am deutlichsten an ihren Rändern. Es ist so gebaut, dass je 3 x 3 Nachbarn zusammen alle Versätze gleichmäßig
// abdecken: gemittelt bleibt davon nichts, und jeder Bildpunkt hat die Güte von neunmal so vielen Proben.
static const char* ATMO_CLOUDBLUR_FS = R"(#version 300 es
precision highp float;
uniform mediump sampler2D u_tex;
out vec4 o_color;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), mx = textureSize(u_tex, 0) - 1;
    vec4 s = vec4(0.0);
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) s += texelFetch(u_tex, clamp(p + ivec2(i, j), ivec2(0), mx), 0);
    o_color = s * (1.0 / 9.0);
})";

// ab 2.28 Einstellung NEBEL: Nebel und Dunst in der Luft. Am Boden liegt Nebel, der nach oben schnell dünner wird (morgens dicht, bei
// Regen und nachts etwas, mittags fast keiner), dazu überall ein Hauch Dunst. Für jeden Bildpunkt steht fest, wie viel davon
// zwischen Kamera und Fläche liegt (geschlossene Formel, kein Abtasten): so viel vom Bild geht verloren, und so viel Licht
// streut der Nebel zum Auge: die Farbe des Himmels in dieser Richtung und das Licht von Sonne bzw. Mond, gegen das Licht
// gesehen am stärksten. Mit RAYTRACING: ULTRA weiß RTX_GI_MAIN zusätzlich, welcher Teil des Nebels vor dem Bildpunkt im
// Schatten liegt (u_gi.a): Dort fehlt das Sonnenlicht, und zwischen Bäumen, unter Dächern und in Höhleneingängen stehen
// Lichtstrahlen im Nebel. Ausgabe: rgb = gestreutes Licht, a = Durchlass (gemischt als Bild * a + rgb).
static const char* ATMO_FOG_FS = R"(#version 300 es
precision highp float;
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gi;       // a = Anteil des Nebels vor dem Bildpunkt, den das Licht trifft (ein Viertel der Auflösung)
uniform mediump sampler2D u_giAux;    // r g = Entfernung je Viertel-Bildpunkt (16 Bit, in 256 Blöcken)
uniform vec3 u_ray0, u_rayX, u_rayY;  // Blickstrahl je Bildpunkt; sein Anteil in Blickrichtung ist 1
uniform vec2 u_zNF;
uniform vec4 u_fog;      // x = Dichte des Bodennebels in Kamerahöhe, y = 1 / Höhe, über die er abnimmt, z = Dichte des Dunstes überall, w = so weit reicht u_gi
uniform vec4 u_fogB;     // x = 1: u_gi lesen, y = Anteil der Himmelsfarbe, z = Anteil des Lichts von Sonne bzw. Mond
uniform vec3 u_sunCol;   // Farbe dieses Lichts
uniform vec3 u_sunDir;   // Richtung zu Sonne bzw. Mond
uniform vec3 u_beam;     // Farbe der Lichtstrahlen der Stufe ULTRA (0 = keine)
uniform mediump sampler2D u_cloudBuf;  // ab 2.29 WOLKEN: REALISTISCH (ATMO_CLOUD_FS, ein Viertel der Auflösung)
uniform vec4 u_cloudK;   // x = 1: Wolken auflegen, y = 1: die Kamera ist über ihrer Unterkante (dann auch vor dem Gelände), zw = 1 / Größe des Weltbilds
uniform float u_wFogEnd; // Entfernung, in der das Gelände ganz in der Himmelsfarbe aufgeht (u_fogEnd des Welt-Shaders)
uniform vec3 u_hor, u_zen, u_glow, u_skySun;  // Himmelsfarben wie in SKY_VS
uniform float u_glowAmt;
out vec4 o_color;
vec3 skyDir(vec3 d) {
    float e = d.y;
    vec3 c = mix(u_hor, u_zen, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_skySun), 0.0);
    float s2 = s * s, s4 = s2 * s2;
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));
    float g = u_glowAmt * (0.95 * s4 * s4 + 0.45 * s2) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));
    return mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
}
// so viel Nebel liegt auf dem Weg t in der Richtung mit Steigung dy
float fogTau(float t, float dy) {
    float x = dy * t * u_fog.y;
    float k = abs(x) > 0.002 ? (1.0 - exp(-x)) / x : 1.0 - 0.5 * x;
    return (u_fog.x * k + u_fog.z) * t;
}
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    float zb = texelFetch(u_gDepth, p, 0).r;
    vec3 r = u_ray0 + u_rayX * gl_FragCoord.x + u_rayY * gl_FragCoord.y;
    float rl = length(r);
    vec3 vd = r / rl;
    float zn = zb * 2.0 - 1.0;
    float lin = 2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x));
    float d = lin * rl;
    float tau;
    // Himmel: der Weg ist unendlich lang, nur der Bodennebel zählt (der Dunst überall steckt schon in der Himmelsfarbe)
    if (zb >= 0.99999) { d = 1.0e4; tau = min(u_fog.x / max(vd.y * u_fog.y, 1.0e-4), 30.0); }
    else tau = fogTau(d, vd.y);
    float T = exp(-tau);
    float S = 1.0;
    vec3 beam = vec3(0.0);
    if (u_fogB.x > 0.5) {
        // Die vier Viertel-Bildpunkte ringsum, aber vor allem die in ähnlicher Entfernung: Der Wert eines nahen Stamms läuft
        // nicht auf den fernen Hintergrund über.
        vec2 qf = (gl_FragCoord.xy - 1.5) * 0.25;
        ivec2 i0 = ivec2(floor(qf));
        vec2 fr = qf - vec2(i0);
        ivec2 qmax = textureSize(u_gi, 0) - 1;
        float zq = min(lin, 256.0);
        float ss = 0.0, sw = 0.0;
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i) {
                ivec2 q = clamp(i0 + ivec2(i, j), ivec2(0), qmax);
                vec4 a = texelFetch(u_giAux, q, 0);
                float z = (a.r * 65280.0 + a.g * 255.0) * (256.0 / 65535.0);
                float w = ((i == 0 ? 1.0 - fr.x : fr.x) * (j == 0 ? 1.0 - fr.y : fr.y) + 0.02) / (1.0 + abs(z - zq) * 0.6);
                ss += texelFetch(u_gi, q, 0).a * w; sw += w;
            }
        // u_gi kennt nur die ersten u_fog.w Blöcke; dahinter gilt der Nebel als beschienen
        float Sq = ss / sw;
        float tN = min(d, u_fog.w);
        float aN = 1.0 - exp(-fogTau(tN, vd.y));
        float aAll = 1.0 - T;
        if (aAll > 1.0e-4) S = mix(1.0, Sq, clamp(aN / aAll, 0.0, 1.0));
        // dazu die Lichtstrahlen der Stufe ULTRA wie bis 2.27: zu sehen, wo Licht und Schatten sich abwechseln (auch ohne Nebel)
        float cb = max(dot(vd, u_sunDir), 0.0);
        beam = u_beam * ((1.0 - exp(-Sq * tN * 0.17)) * (1.0 - 0.8 * Sq) * (0.35 + 0.65 * cb * cb * cb));
    }
    float cs = max(dot(vd, u_sunDir), 0.0);
    float cs2 = cs * cs, cs4 = cs2 * cs2;
    float ph = 0.24 + 0.50 * cs4 * cs4;
    // ab 2.29: die Wolken liegen hinter dem Nebel (nur vor dem Himmel; über der Schicht auch vor allem darunter)
    // Gelände am Rand der Sichtweite geht in der Himmelsfarbe auf: So weit es das tut, gehören die Wolken dahinter dazu
    // (sonst stünde es als Loch in Himmelsfarbe vor den Wolken).
    vec4 cl = vec4(0.0, 0.0, 0.0, 1.0);
    if (u_cloudK.x > 0.5) {
        float fk = clamp(d / max(u_wFogEnd, 1.0), 0.0, 1.0);
        float fq = max((fk - 0.35) / 0.65, 0.0);  // ab 2.33 erst ab gut einem Drittel dieser Entfernung (ATMO_CLOUD_OCC; siehe ATMO_CLOUD_FS, u_occ)
        float w = (zb >= 0.99999 || u_cloudK.y > 0.5) ? 1.0 : fq * fq;
        if (w > 0.002) {
            cl = texture(u_cloudBuf, gl_FragCoord.xy * u_cloudK.zw);
            cl = vec4(cl.rgb * w, mix(1.0, cl.a, w));
        }
    }
    o_color = vec4((skyDir(vd) * u_fogB.y + u_sunCol * (ph * S * u_fogB.z)) * (1.0 - T) + beam + cl.rgb * T, T * cl.a);
})";

// ab 2.20 Schattenbild (Einstellungen SCHATTEN und RAYTRACING). Bis 2.19 rechnete der Welt-Shader den geworfenen Schatten für
// jedes Pixel jeder gezeichneten Dreiecksfläche: bei den vielen kleinen Flächen in der Ferne mehrfach je Bildpunkt (die
// Grafikeinheit rechnet immer in Vierergruppen von Pixeln) und auch für Flächen, die später verdeckt werden. Jetzt:
//   1. Die Welt wird in ein Zwischenbild gezeichnet und schreibt eine Maske mit (WORLD_FS, DVH_SHD).
//   2. SHD_FS_MAIN: ein Durchgang in halber Auflösung berechnet aus der Tiefe jedes Bildpunkts dessen Lage und daraus den
//      Schatten: genau einmal je Bildpunkt, mit denselben Funktionen wie bisher (der Teil /*SHD_LIB*/ aus WORLD_FS).
//      Ausgabe: r = Schatten (0 keiner), g und b = Entfernung (16 Bit, in 256 Blöcken), a = Schatten im Licht der
//      Lichtquellen (mit RAYTRACING: ein Strahl zur stärksten Quelle, rtLightVis).
//   3. SHD_APPLY_FS: legt das Ergebnis in voller Auflösung auf das Bild (abdunkeln). Zwischen den Stützstellen wird gemittelt,
//      aber nur über solche in ähnlicher Entfernung: Kanten vor einem fernen Hintergrund bleiben scharf.
static const char* SHD_FS_HEAD = R"(#version 300 es
precision highp float;
uniform vec2 u_shPl;
uniform vec3 u_cam;
uniform vec3 u_org;
)";

static const char* SHD_REUSE = R"(
// ab 2.33 ferne Schatten nicht in jedem Bild: Ab u_shHist.z Blöcken rechnet nur jedes zweite Feld aus 8 x 8 Stützstellen neu, ab
// u_shHist.w nur jedes vierte (reihum, u_shHist.y = Nummer des Bildes). Die anderen übernehmen den Wert, den dieselbe Stelle
// der Welt im letzten Bild hatte (u_shPrevVP); passt dort die Entfernung nicht (neu zu sehen, verdeckt), wird doch gerechnet.
// Felder statt einzelner Stützstellen, weil die Grafikeinheit immer Gruppen von Bildpunkten zusammen rechnet.
uniform highp sampler2D u_shPrev;
uniform mat4 u_shPrevVP;
uniform vec4 u_shHist;  // x = 1: es gibt ein letztes Bild
bool shReuse(vec3 rp, float lin, vec2 gSize, out vec2 old) {
    old = vec2(0.0);
    if (u_shHist.x < 0.5 || lin < u_shHist.z) return false;
    ivec2 c = ivec2(gl_FragCoord.xy) / 8;
    int fr = int(u_shHist.y + 0.5);
    if (lin < u_shHist.w ? ((c.x + c.y + fr) & 1) == 0 : (((c.x & 1) + 2 * ((c.x + c.y) & 1) + fr) & 3) == 0) return false;
    vec4 h = u_shPrevVP * vec4(rp, 1.0);
    if (h.w < 1.0) return false;
    vec2 p = (h.xy / h.w * 0.5 + 0.5) * gSize - 0.5;
    ivec2 q = ivec2(floor(p * 0.5 + 0.5)), sz = textureSize(u_shPrev, 0);
    if (q.x < 0 || q.y < 0 || q.x >= sz.x || q.y >= sz.y) return false;
    vec4 t = texelFetch(u_shPrev, q, 0);
    float z = (t.g * 65280.0 + t.b * 255.0) * (256.0 / 65535.0);
    if (abs(z - h.w) > 0.35 + 0.012 * h.w) return false;
    old = t.ra;
    return true;
}
)";

static const char* SHD_FS_MAIN = R"(
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gMask;
uniform mat4 u_invVP;  // Bildschirm -> Zeichenkoordinaten
uniform vec2 u_gSize;  // Größe des Zwischenbilds in Bildpunkten
uniform vec2 u_zNF;    // nahe und ferne Grenze der Tiefe
out vec4 o_color;
void main() {
    ivec2 q = min(ivec2(gl_FragCoord.xy) * 2, ivec2(u_gSize) - 1);
    vec2 mk = texelFetch(u_gMask, q, 0).rg;
    float b = floor(mk.r * 255.0 + 0.5);
    float cls = floor(b / 32.0);
    float zn = texelFetch(u_gDepth, q, 0).r * 2.0 - 1.0;
    float lin = 2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x));
    float zq = floor(clamp(lin * (1.0 / 256.0), 0.0, 1.0) * 65535.0 + 0.5);
    float zh = floor(zq / 256.0);
    float k = 0.0, lk = 0.0;
    if (cls > 0.5) {
        vec4 h = u_invVP * vec4((vec2(q) + 0.5) / u_gSize * 2.0 - 1.0, zn, 1.0);
        vec3 rp = h.xyz / h.w;
        vec3 wp = rp + u_org;
        vec3 n = cls < 1.5 ? vec3(1.0, 0.0, 0.0) : cls < 2.5 ? vec3(-1.0, 0.0, 0.0) : cls < 3.5 ? vec3(0.0, 1.0, 0.0) :
                 cls < 4.5 ? vec3(0.0, -1.0, 0.0) : cls < 5.5 ? vec3(0.0, 0.0, 1.0) : cls < 6.5 ? vec3(0.0, 0.0, -1.0) : vec3(0.577);
        vec2 old;
        if (shReuse(rp, lin, u_gSize, old)) {  // ab 2.33
            o_color = vec4(old.x, zh * (1.0 / 255.0), (zq - zh * 256.0) * (1.0 / 255.0), old.y);
            return;
        }
        if (b - cls * 32.0 > 0.5) {
            float dist = distance(wp.xz, u_shPl);
#ifdef DVH_RT
            float fd = u_rt > 0.5 ? 1.0 - smoothstep(76.0, 90.0, dist) : 1.0 - smoothstep(96.0, 120.0, dist);
#else
            float fd = 1.0 - smoothstep(96.0, 120.0, dist);
#endif
            if (fd > 0.0) k = fd * shadowDark(wp, rp, n);
            if (isnan(k) || isinf(k)) k = 0.0;
        }
#ifdef DVH_RT
        // schräge Flächen (Pflanzen) haben für die Lichtquelle keine Vorder- und Rückseite
        if (mk.g > 0.003 && u_rtLN > 0) lk = 1.0 - rtLightVis(rp, cls > 6.5 ? vec3(0.0) : n);
        if (isnan(lk) || isinf(lk)) lk = 0.0;
#endif
    }
    o_color = vec4(clamp(k, 0.0, 1.0), zh * (1.0 / 255.0), (zq - zh * 256.0) * (1.0 / 255.0), clamp(lk, 0.0, 1.0));
})";

static const char* SHD_APPLY_FS = R"(#version 300 es
precision highp float;
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gMask;
uniform mediump sampler2D u_shBuf;
uniform vec2 u_zNF;
uniform float u_str;  // Stärke des Schattens (Tageszeit)
uniform vec4 u_atmo;  // ab 2.28 LICHTFARBEN: rgb = Farbe des direkten Lichts (1 = unverändert), a = so viel kühler die Schatten (0..1)
out vec4 o_color;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    vec2 mk = texelFetch(u_gMask, p, 0).rg;
    float b = floor(mk.r * 255.0 + 0.5);
    float cls = floor(b / 32.0);
    float m = (b - cls * 32.0) * (1.0 / 31.0);
    if (cls < 0.5 || (m <= 0.0 && mk.g <= 0.003)) discard;
    float zn = texelFetch(u_gDepth, p, 0).r * 2.0 - 1.0;
    float lin = clamp(2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x)) * (1.0 / 256.0), 0.0, 1.0);
    ivec2 b0 = p / 2;
    ivec2 odd = p - b0 * 2;  // gerade: genau auf einer Stützstelle, ungerade: in der Mitte zwischen zweien
    ivec2 hmax = textureSize(u_shBuf, 0) - 1;
    float tol = 0.004 + lin * 0.03;  // gut ein Block und 3 % der Entfernung
    vec2 sum = vec2(0.0), bestS = vec2(0.0);
    float ws = 0.0, bestD = 1e9;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            if ((i == 1 && odd.x == 0) || (j == 1 && odd.y == 0)) continue;
            vec4 t = texelFetch(u_shBuf, min(b0 + ivec2(i, j), hmax), 0);
            float dz = abs((t.g * 65280.0 + t.b * 255.0) * (1.0 / 65535.0) - lin);
            float w = max(1.0 - dz / tol, 0.0);
            sum += t.ra * w; ws += w;
            if (dz < bestD) { bestD = dz; bestS = t.ra; }
        }
    vec2 s = ws > 0.001 ? sum / ws : bestS;
    // wie im Welt-Shader: nie ganz schwarz, im Schatten etwas kühler (wie vom blauen Himmel beleuchtet)
    float k = clamp(u_str * s.x * m, 0.0, 0.85);
    vec3 f = (1.0 - k) * mix(vec3(1.0), mix(vec3(0.93, 0.97, 1.07), vec3(0.80, 0.91, 1.10), u_atmo.a), min(k * 2.0, 1.0));
    f *= mix(vec3(1.0), u_atmo.rgb, m * (1.0 - s.x));  // ab 2.28: warmes Licht, wo die Sonne hinkommt
    o_color = vec4(f * (1.0 - s.y * mk.g), 1.0);  // dazu der Schatten im Licht der Lichtquellen: nimmt nur deren Anteil
})";

// ===================== ab 2.24 RAYTRACING: ULTRA =====================
// Die Stufe ULTRA der Einstellung RAYTRACING. Sie baut auf den Blockdaten der Stufe AN auf (core/RayTrace.h), nur sehen die
// Strahlen jetzt alles, was in der Welt steht:
//   * jeder Block hat zwei Bytes (Code, Form): Treppen, Stufen, Türen, Zäune, Scheiben, Leitern, Fackeln, Möbel und Pflanzen
//     werfen Schatten in ihrer Form und erscheinen in Spiegelungen (RTX_LIB: rtxShapeOcc, rtxShapeHit),
//   * Tiere, Mitspieler und die eigene Figur sind Quader in einer kleinen Textur (u_obTex; rtxObjOcc, rtxObjHit),
//   * Wolken werfen Schatten und spiegeln sich (u_cloudTex).
// Dazu kommen: Licht, das von beschienenen Flächen und von Lava und Lampen zurückfällt (RTX_GI_MAIN, ein Viertel der
// Auflösung, über die Bilder gemittelt), Lichtstrahlen in der Luft, spiegelnde Blöcke und nasser Boden bei Regen, Lichtmuster
// am Grund flacher Gewässer und durchsichtiges Wasser, das mit der Tiefe dunkler wird (WORLD_FS, DVH_RTX).
// Ablauf je Bild (rtxCompose): 1. RTX_DIRECT_MAIN (halbe Auflösung): Schatten der Sonne und der Lichtquellen, Spiegelung
// glänzender Flächen; 2. RTX_GI_MAIN (ein Viertel): zurückgeworfenes Licht und Lichtstrahlen; 3. RTX_BLUR_FS glättet;
// 4. RTX_APPLY_FS legt Schatten und Licht auf das Bild, RTX_REFL_FS die Spiegelungen; am Ende des Bildes RTX_SHAFT_FS die
// Lichtstrahlen.

// Uniforms, die der Welt-Shader schon hat (nur für die eigenen Programme der Stufe ULTRA)
static const char* RTX_DECL = R"(
uniform sampler2D u_tex;
uniform mediump sampler2D u_rtLut;
uniform vec3 u_hor, u_zen, u_glow, u_sunDir;
uniform float u_glowAmt;
uniform float u_fogEnd;
uniform float u_time;
uniform vec3 u_caveFog;
)";

// (in Stücken wegen des Microsoft-Compilers, siehe WORLD_FS)
static const char* RTX_LIB = R"(
// ---- ab 2.24 RAYTRACING: ULTRA ----
uniform mediump sampler2D u_rtShape;   // Formen: Spalte = Nummer (core/RayTrace.h, Shapes::table)
uniform highp sampler2D u_obTex;       // Quader der Tiere und Spieler: je Zeile einer, 6 Texel (3 Zeilen der Matrix
                                       // Zeichenkoordinaten -> Einheitswürfel, 6 Kacheln, Ausschnitt, Maße)
uniform vec4 u_obS[16];                // Gruppen (ein Tier, ein Spieler): Mitte in Zeichenkoordinaten, Radius
uniform vec4 u_obI[16];                // erster Quader, Zahl der Quader, Licht, 1 = die eigene Figur
uniform int u_obN;
uniform mediump sampler2D u_cloudTex;  // Wolkenzellen (128 x 128, umlaufend; 8 Blöcke je Zelle)
uniform vec4 u_cloud;                  // xy = Zeichenkoordinaten -> Wolkenraum (Blöcke), z = Deckkraft (0 = keine), w = Unterkante
uniform vec3 u_cloudCol;
const float RTX_LEAF = 15.5, RTX_SOLID = 79.5;  // Bereiche der Codes (rt::X_LEAF, rt::X_SOLID)
float rxHash(vec2 i) { return fract(sin(dot(i, vec2(127.1, 311.7))) * 43758.5453); }
float rxNoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(rxHash(i), rxHash(i + vec2(1.0, 0.0)), f.x), mix(rxHash(i + vec2(0.0, 1.0)), rxHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
// Wo das Wasser das Sonnenlicht bündelt: zwei wandernde Rauschfelder, hell, wo sie sich treffen (ps = Stelle an der
// Oberfläche, in Blöcken). Für die Lichtmuster am Grund und die Lichtstrahlen unter Wasser.
float rxCaustic(vec2 ps) {
    float n1 = rxNoise(ps * 1.15 + vec2(u_time * 0.21, u_time * 0.13));
    float n2 = rxNoise(ps * 1.55 - vec2(u_time * 0.17, u_time * 0.24) + 19.7);
    return pow(clamp(1.0 - abs(n1 - n2) * 3.2, 0.0, 1.0), 5.0);
}
vec2 rtCode2(vec3 c) { return textureLod(u_rtVox, (c.xzy + 0.5) * vec3(1.0 / 256.0, 1.0 / 256.0, 1.0 / 128.0), 0.0).rg * 255.0; }

// Schatten einer Form in der Zelle c: wie viel Licht sie dem Strahl (o, d; bis tEnd) nimmt. pw = Breite des Halbschattens,
// lod = Stufe der Kachel einer Pflanze (wie leafLod in rtxOcc)
float rtxShapeOcc(vec2 cg, vec3 c, vec3 o, vec3 d, vec3 inv, float tEnd, float pw, bool plants, float lod) {
    int si = int(cg.y + 0.5);
    vec4 h = texelFetch(u_rtShape, ivec2(si, 0), 0) * 255.0;
    vec3 lo = o - c;
    float acc = 0.0;
    if (h.r > 0.5) {  // Pflanze: zwei gekreuzte Flächen, durchsichtig, wo ihre Kachel es ist
        if (!plants) return 0.0;
        float a = h.b * (1.0 / 200.0), hg = h.a * (1.0 / 200.0);
        vec2 tile = floor(texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), 2), 0).rg * 255.0 + 0.5);
        for (int k = 0; k < 2; ++k) {
            float den = k == 0 ? d.x - d.z : d.x + d.z;
            if (abs(den) < 1e-4) continue;
            float tp = (k == 0 ? lo.z - lo.x : 1.0 - lo.x - lo.z) / den;
            if (tp < 0.004 || tp > tEnd) continue;
            vec3 q = lo + d * tp;
            if (q.x < a || q.x > 1.0 - a || q.y < 0.0 || q.y > hg || q.z < 0.0 || q.z > 1.0) continue;
            float u = (q.x - a) / (1.0 - 2.0 * a);
            if (k == 1) u = 1.0 - u;
            float al = textureLod(u_tex, (tile + clamp(vec2(u, 1.0 - q.y / hg), 0.03, 0.97)) / 64.0, lod).a;
            acc += 0.6 * (lod > 0.01 ? al : step(0.5, al));  // (ab 2.26 mit Stufe: gemittelt deckt die Kachel nur zum Teil)
        }
        return acc;
    }
    float w = cg.x > RTX_SOLID ? 1.0 : (cg.x > RTX_LEAF ? 0.5 : 0.0);
    if (w <= 0.0) return 0.0;
    int n = int(h.g + 0.5);
    for (int k = 0; k < 6; ++k) {
        if (k >= n) break;
        vec3 b0 = texelFetch(u_rtShape, ivec2(si, 1 + 2 * k), 0).rgb * (255.0 / 200.0);
        vec3 b1 = texelFetch(u_rtShape, ivec2(si, 2 + 2 * k), 0).rgb * (255.0 / 200.0);
        vec3 ta = (b0 - lo) * inv, tb = (b1 - lo) * inv;
        vec3 mn = min(ta, tb), mx = max(ta, tb);
        float tn = max(mn.x, max(mn.y, mn.z)), tf = min(mx.x, min(mx.y, mx.z));
        float len = min(tf, tEnd) - max(tn, 0.0);
        if (len > 0.0) acc += w * min(len / pw, 1.0);
    }
    return acc;
}
// Nächster Treffer mit der Form in der Zelle c: t oder 1e9. nrm = Richtung der Fläche; pc.a > 0.5: pc.rgb ist schon die Farbe
float rtxShapeHit(vec2 cg, vec3 c, vec3 o, vec3 d, vec3 inv, out vec3 nrm, out vec4 pc) {
    int si = int(cg.y + 0.5);
    vec4 h = texelFetch(u_rtShape, ivec2(si, 0), 0) * 255.0;
    vec3 lo = o - c;
    float best = 1e9;
    nrm = vec3(0.0, 1.0, 0.0);
    pc = vec4(0.0);
    if (h.r > 0.5) {
        float a = h.b * (1.0 / 200.0), hg = h.a * (1.0 / 200.0);
        vec2 tile = floor(texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), 2), 0).rg * 255.0 + 0.5);
        for (int k = 0; k < 2; ++k) {
            float den = k == 0 ? d.x - d.z : d.x + d.z;
            if (abs(den) < 1e-4) continue;
            float tp = (k == 0 ? lo.z - lo.x : 1.0 - lo.x - lo.z) / den;
            if (tp < 0.004 || tp > best) continue;
            vec3 q = lo + d * tp;
            if (q.x < a || q.x > 1.0 - a || q.y < 0.0 || q.y > hg || q.z < 0.0 || q.z > 1.0) continue;
            float u = (q.x - a) / (1.0 - 2.0 * a);
            if (k == 1) u = 1.0 - u;
            vec4 tx = textureLod(u_tex, (tile + clamp(vec2(u, 1.0 - q.y / hg), 0.03, 0.97)) / 64.0, 0.0);
            if (tx.a > 0.5) { best = tp; pc = vec4(tx.rgb, 1.0); }
        }
        return best;
    }
    int n = int(h.g + 0.5);
    for (int k = 0; k < 6; ++k) {
        if (k >= n) break;
        vec3 b0 = texelFetch(u_rtShape, ivec2(si, 1 + 2 * k), 0).rgb * (255.0 / 200.0);
        vec3 b1 = texelFetch(u_rtShape, ivec2(si, 2 + 2 * k), 0).rgb * (255.0 / 200.0);
        vec3 ta = (b0 - lo) * inv, tb = (b1 - lo) * inv;
        vec3 mn = min(ta, tb), mx = max(ta, tb);
        float tn = max(mn.x, max(mn.y, mn.z)), tf = min(mx.x, min(mx.y, mx.z));
        if (tn <= tf && tn > 0.002 && tn < best) {
            best = tn;
            nrm = mn.x >= tn ? vec3(-sign(d.x), 0.0, 0.0) : (mn.y >= tn ? vec3(0.0, -sign(d.y), 0.0) : vec3(0.0, 0.0, -sign(d.z)));
        }
    }
    return best;
}
// Wie viel Licht die Blöcke dem Strahl ab o (Gitterkoordinaten) bis tEnd nehmen (ab 1: ganz im Schatten). Wie rtSunLit zählt
// die Länge des Wegs durch feste Blöcke: streifende Strahlen geben weiche Ränder (Breite pw0 + pwK * t). Laub hält das Licht
// nur ab, wo seine Kachel deckt: durch die Lücken fällt es hindurch (Lichtflecken unter Bäumen). leafLod = Stufe der Kachel:
// 0 aus der Nähe (einzelne Lücken), größer in der Ferne (gemittelt: rund das halbe Licht, ohne Flimmern) und ab 2.26 auch
// auf Flächen, die das Licht nur streift (rtxGrazeLod): dort zog es die Lücken zu langen, harten Streifen.
float rtxOcc(vec3 o, vec3 d, float tEnd, float pw0, float pwK, bool plants, float leafLod) {
    vec3 fw = step(vec3(0.0), d);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    vec3 ax = vec3(0.0, 1.0, 0.0);
    float t = 0.0, acc = 0.0;
    vec3 l16 = vec3(-1e6);
    float occ16 = 1.0;
    for (int i = 0; i < 40; ++i) {
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) break;
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.5) {
            tt = ((c16 + fw) * 16.0 - o) * inv;
        } else {
            vec3 c4 = floor(p * 0.25);
            if (rtCoarse(c4) < 0.5) {
                tt = ((c4 + fw) * 4.0 - o) * inv;
            } else {
                vec3 c = floor(p);
                tt = (c + fw - o) * inv;
                vec2 cg = rtCode2(c);
                if (cg.x > RTX_LEAF) {
                    if (cg.y > 0.5) acc += rtxShapeOcc(cg, c, o, d, inv, tEnd, 0.05 + 0.03 * t, plants, leafLod);
                    else if (t > 0.0) {
                        if (cg.x > RTX_SOLID) {
                            float tn = min(min(tt.x, min(tt.y, tt.z)), tEnd);
                            acc += max(tn - t, 0.0) / (pw0 + pwK * t);
                        } else {  // Laub: die Stelle, an der der Strahl in den Block eintritt, in seiner Kachel nachsehen
                            vec3 ph = o + d * t;
                            vec2 uv = ax.y > 0.5 ? fract(ph.xz) : (ax.x > 0.5 ? vec2(fract(ph.z), 1.0 - fract(ph.y)) : vec2(fract(ph.x), 1.0 - fract(ph.y)));
                            float row = ax.y > 0.5 ? (d.y > 0.0 ? 1.0 : 0.0) : 2.0;
                            vec2 tile = floor(texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), int(row)), 0).rg * 255.0 + 0.5);
                            acc += textureLod(u_tex, (tile + clamp(uv, 0.03, 0.97)) / 64.0, leafLod).a * 0.8;
                        }
                    }
                    if (acc >= 1.0) break;
                }
            }
        }
        float tm = min(tt.x, min(tt.y, tt.z));
        ax = vec3(tt.x <= tm ? 1.0 : 0.0, tt.y <= tm ? 1.0 : 0.0, tt.z <= tm ? 1.0 : 0.0);
        t = max(tm, t + 0.004);
        if (t >= tEnd) break;
    }
    return acc;
}
// Schlanke Fassung (nur ganze Würfel, harte Ränder): Anteil des Lichts, der in Richtung d ankommt. Für das zurückgeworfene
// Licht und die Lichtstrahlen in der Luft.
float rtxVis(vec3 o, vec3 d, int steps) {
    vec3 fw = step(vec3(0.0), d);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    float t = 0.0, vis = 1.0;
    vec3 l16 = vec3(-1e6);
    float occ16 = 1.0;
    for (int i = 0; i < 32; ++i) {
        if (i >= steps) break;
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) break;
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.5) {
            tt = ((c16 + fw) * 16.0 - o) * inv;
        } else {
            vec3 c4 = floor(p * 0.25);
            if (rtCoarse(c4) < 0.5) {
                tt = ((c4 + fw) * 4.0 - o) * inv;
            } else {
                vec3 c = floor(p);
                tt = (c + fw - o) * inv;
                vec2 cg = rtCode2(c);
                if (cg.y < 0.5 && cg.x > RTX_LEAF && t > 0.0) {
                    if (cg.x > RTX_SOLID) return 0.0;
                    vis *= 0.6;
                }
            }
        }
        t = max(min(tt.x, min(tt.y, tt.z)), t + 0.004);
    }
    return vis;
}
// Erster ganzer Würfel in Richtung d (für das zurückgeworfene Licht): t oder -1. code = sein Material, nrm = getroffene Fläche.
// Glas lässt den Strahl durch; Formen und Pflanzen zählen hier nicht.
float rtxCube(vec3 o, vec3 d, float tMax, out float code, out vec3 nrm) {
    vec3 fw = step(vec3(0.0), d);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    vec3 ax = vec3(0.0, 1.0, 0.0);
    float t = 0.0;
    code = 0.0;
    nrm = vec3(0.0, 1.0, 0.0);
    vec3 l16 = vec3(-1e6);
    float occ16 = 1.0;
    for (int i = 0; i < 30; ++i) {
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) break;
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.1) {
            tt = ((c16 + fw) * 16.0 - o) * inv;
        } else {
            vec3 c4 = floor(p * 0.25);
            if (rtCoarse(c4) < 0.1) {
                tt = ((c4 + fw) * 4.0 - o) * inv;
            } else {
                vec3 c = floor(p);
                tt = (c + fw - o) * inv;
                vec2 cg = rtCode2(c);
                if (cg.x > 0.5 && cg.y < 0.5 && t > 0.0) {
                    bool hit = true;
                    if (cg.x < RTX_LEAF) hit = texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), 3), 0).r > 0.004;  // Glas: weiter
                    if (hit) { code = cg.x; nrm = -sign(d) * ax; return t; }
                }
            }
        }
        float tn = min(tt.x, min(tt.y, tt.z));
        ax = vec3(tt.x <= tn ? 1.0 : 0.0, tt.y <= tn ? 1.0 : 0.0, tt.z <= tn ? 1.0 : 0.0);
        t = max(tn, t + 0.004);
        if (t > tMax) break;
    }
    return -1.0;
}
)" R"(// Erster sichtbarer Block in Richtung d (Spiegelungen): t oder -1 (dann tOut = so weit kam der Strahl, bevor die Daten
// endeten). col = Farbe seiner Kachel, nrm = Richtung der Fläche, em = leuchtet selbst.
float rtxTrace(vec3 o, vec3 d, float tMax, out vec3 col, out vec3 nrm, out float em, out float tOut) {
    vec3 fw = step(vec3(0.0), d);
    vec3 inv = (fw * 2.0 - 1.0) / max(abs(d), vec3(1e-5));
    vec3 ax = vec3(0.0, 1.0, 0.0);
    float t = 0.0;
    col = vec3(0.0);
    nrm = vec3(0.0, 1.0, 0.0);
    em = 0.0;
    tOut = tMax;
    vec3 l16 = vec3(-1e6);
    float occ16 = 1.0;
    for (int i = 0; i < 64; ++i) {
        vec3 p = o + d * (t + 0.003);
        if (rtOut(p)) { tOut = t; return -1.0; }
        vec3 tt;
        vec3 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; occ16 = rtL2(c16); }
        if (occ16 < 0.1) {
            tt = ((c16 + fw) * 16.0 - o) * inv;
        } else {
            vec3 c4 = floor(p * 0.25);
            if (rtCoarse(c4) < 0.1) {
                tt = ((c4 + fw) * 4.0 - o) * inv;
            } else {
                vec3 c = floor(p);
                tt = (c + fw - o) * inv;
                vec2 cg = rtCode2(c);
                if (cg.x > 0.5) {
                    if (cg.y > 0.5) {
                        vec3 n2;
                        vec4 pc;
                        float th = rtxShapeHit(cg, c, o, d, inv, n2, pc);
                        if (th < 1e8) {
                            vec3 ph = o + d * th - c;
                            vec4 m;
                            if (pc.a > 0.5) {
                                col = pc.rgb;
                                m = texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), 2), 0);
                            } else {
                                float row = n2.y > 0.5 ? 0.0 : (n2.y < -0.5 ? 1.0 : 2.0);
                                vec2 uv = abs(n2.y) > 0.5 ? ph.xz : (abs(n2.x) > 0.5 ? vec2(ph.z, 1.0 - ph.y) : vec2(ph.x, 1.0 - ph.y));
                                m = texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), int(row)), 0);
                                float lod = clamp(log2(max(th, 1.0) * 0.12), 0.0, 4.0);
                                col = textureLod(u_tex, (floor(m.rg * 255.0 + 0.5) + clamp(uv, 0.03, 0.97)) / 64.0, lod).rgb;
                            }
                            nrm = n2;
                            em = m.b;
                            return th;
                        }
                    } else if (t > 0.0) {
                        vec3 ph = o + d * t;
                        vec2 uv;
                        float row = 2.0;
                        if (ax.y > 0.5) { uv = fract(ph.xz); row = d.y > 0.0 ? 1.0 : 0.0; }
                        else if (ax.x > 0.5) uv = vec2(fract(ph.z), 1.0 - fract(ph.y));
                        else uv = vec2(fract(ph.x), 1.0 - fract(ph.y));
                        vec4 m = texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), int(row)), 0);
                        vec2 auv = (floor(m.rg * 255.0 + 0.5) + clamp(uv, 0.03, 0.97)) / 64.0;
                        float lod = clamp(log2(max(t, 1.0) * 0.12), 0.0, 4.0);
                        bool hit = true;
                        vec3 tc = vec3(0.0);
                        if (cg.x < RTX_SOLID && t < 28.0) {  // Laub und Glas aus der Nähe: durch ihre Lücken geht der Strahl weiter
                            vec4 tx = textureLod(u_tex, auv, 0.0);
                            hit = tx.a > 0.5;
                            tc = tx.rgb;
                        } else {
                            if (cg.x < RTX_SOLID) lod = max(lod, 2.0);
                            tc = textureLod(u_tex, auv, lod).rgb;
                        }
                        if (hit) {
                            col = tc;
                            nrm = -sign(d) * ax;
                            em = m.b;
                            return t;
                        }
                    }
                }
            }
        }
        float tn = min(tt.x, min(tt.y, tt.z));
        ax = vec3(tt.x <= tn ? 1.0 : 0.0, tt.y <= tn ? 1.0 : 0.0, tt.z <= tn ? 1.0 : 0.0);
        t = max(tn, t + 0.004);
        if (t > tMax) break;
    }
    return -1.0;
}
// Tiere und Spieler: wie viel Licht ihre Quader dem Strahl nehmen (oD in Zeichenkoordinaten)
float rtxObjOcc(vec3 oD, vec3 d, float tEnd, bool skipSelf) {
    float acc = 0.0;
    for (int g = 0; g < 16; ++g) {
        if (g >= u_obN) break;
        vec4 S = u_obS[g], I = u_obI[g];
        if (skipSelf && I.w > 0.5) continue;
        vec3 oc = oD - S.xyz;
        float b = dot(oc, d), h = b * b - dot(oc, oc) + S.w * S.w;
        if (h < 0.0) continue;
        h = sqrt(h);
        if (-b + h < 0.0 || -b - h > tEnd) continue;
        int i0 = int(I.x + 0.5), n = int(I.y + 0.5);
        for (int k = 0; k < 16; ++k) {
            if (k >= n) break;
            vec4 r0 = texelFetch(u_obTex, ivec2(0, i0 + k), 0), r1 = texelFetch(u_obTex, ivec2(1, i0 + k), 0), r2 = texelFetch(u_obTex, ivec2(2, i0 + k), 0);
            vec3 lo = vec3(dot(r0.xyz, oD) + r0.w, dot(r1.xyz, oD) + r1.w, dot(r2.xyz, oD) + r2.w);
            vec3 ld = vec3(dot(r0.xyz, d), dot(r1.xyz, d), dot(r2.xyz, d));
            ld = mix(ld, vec3(1e-6), lessThan(abs(ld), vec3(1e-6)));
            vec3 ta = -lo / ld, tb = (1.0 - lo) / ld;
            vec3 mn = min(ta, tb), mx = max(ta, tb);
            float tn = max(mn.x, max(mn.y, mn.z)), tf = min(mx.x, min(mx.y, mx.z));
            float len = min(tf, tEnd) - max(tn, 0.0);
            if (len > 0.0 && tf > 0.03) acc += min(len / (0.04 + 0.03 * max(tn, 0.0)), 1.0);
        }
        if (acc >= 1.0) break;
    }
    return acc;
}
// Tiere und Spieler in Spiegelungen: nächster Treffer vor tMax (t oder -1), col = Farbe mit dem Licht der Figur
float rtxObjHit(vec3 oD, vec3 d, float tMax, out vec3 col) {
    float best = tMax;
    bool any = false;
    col = vec3(0.0);
    for (int g = 0; g < 16; ++g) {
        if (g >= u_obN) break;
        vec4 S = u_obS[g], I = u_obI[g];
        vec3 oc = oD - S.xyz;
        float b = dot(oc, d), h = b * b - dot(oc, oc) + S.w * S.w;
        if (h < 0.0) continue;
        h = sqrt(h);
        if (-b + h < 0.0 || -b - h > best) continue;
        int i0 = int(I.x + 0.5), n = int(I.y + 0.5);
        for (int k = 0; k < 16; ++k) {
            if (k >= n) break;
            int row = i0 + k;
            vec4 r0 = texelFetch(u_obTex, ivec2(0, row), 0), r1 = texelFetch(u_obTex, ivec2(1, row), 0), r2 = texelFetch(u_obTex, ivec2(2, row), 0);
            vec3 lo = vec3(dot(r0.xyz, oD) + r0.w, dot(r1.xyz, oD) + r1.w, dot(r2.xyz, oD) + r2.w);
            vec3 ld = vec3(dot(r0.xyz, d), dot(r1.xyz, d), dot(r2.xyz, d));
            ld = mix(ld, vec3(1e-6), lessThan(abs(ld), vec3(1e-6)));
            vec3 ta = -lo / ld, tb = (1.0 - lo) / ld;
            vec3 mn = min(ta, tb), mx = max(ta, tb);
            float tn = max(mn.x, max(mn.y, mn.z)), tf = min(mx.x, min(mx.y, mx.z));
            if (tn > tf || tn < 0.02 || tn > best) continue;
            // Fläche und Lage in der Kachel wie beim Zeichnen (core/Mobs.h, mobAddPart)
            vec3 q = clamp(lo + ld * tn, 0.0, 1.0);
            vec4 ti = texelFetch(u_obTex, ivec2(3, row), 0), tj = texelFetch(u_obTex, ivec2(4, row), 0), dm = texelFetch(u_obTex, ivec2(5, row), 0);
            float tile, cu, cv, su, sv, sh;
            if (mn.x >= tn) { tile = ld.x > 0.0 ? ti.y : ti.x; cu = q.z; cv = 1.0 - q.y; su = dm.z; sv = dm.y; sh = 0.8; }
            else if (mn.y >= tn) { tile = ld.y > 0.0 ? ti.w : ti.z; cu = q.x; cv = q.z; su = dm.x; sv = dm.z; sh = ld.y > 0.0 ? 0.5 : 1.0; }
            else { tile = ld.z > 0.0 ? tj.y : tj.x; cu = q.x; cv = 1.0 - q.y; su = dm.x; sv = dm.y; sh = 0.9; }
            if (tile < 0.0) continue;
            float fl = floor(tj.w * 0.25 + 0.01), an = tj.w - fl * 4.0;
            if (fl > 0.5) cu = 1.0 - cu;
            if (tj.z > 0.0) {
                float ku = min(1.0, su * tj.z / 16.0), kv = min(1.0, sv * tj.z / 16.0);
                if (an > 1.5) { cu = 0.5 - 0.5 * ku + cu * ku; cv = 0.5 - 0.5 * kv + cv * kv; }
                else if (an > 0.5) { cu = 0.5 - 0.5 * ku + cu * ku; cv = 1.0 - kv + cv * kv; }
                else { cu *= ku; cv *= kv; }
            }
            vec2 tc = vec2(mod(tile, 64.0), floor(tile / 64.0));
            vec4 tx = textureLod(u_tex, (tc + 0.02 + vec2(cu, cv) * 0.96) / 64.0, 0.0);
            if (tx.a < 0.5) continue;
            best = tn;
            any = true;
            col = tx.rgb * (sh * I.z);
        }
    }
    return any ? best : -1.0;
}
// Himmelsfarbe in einer Richtung (dieselbe Formel wie skyDir im Vertex-Shader), dazu Sonne bzw. Mond
vec3 rtxSky(vec3 d) {
    float e = d.y;
    vec3 c = mix(u_hor, u_zen, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_sunDir), 0.0);
    float s2 = s * s, s4 = s2 * s2;
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));
    float g = u_glowAmt * (0.95 * s4 * s4 + 0.45 * s2) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));
    c = mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
    float day = clamp(u_sunDir.y * 6.0, 0.0, 1.0), night = clamp(-u_sunDir.y * 6.0, 0.0, 1.0);
    return c + vec3(1.0, 0.93, 0.78) * 1.4 * day * pow(s, 220.0) + vec3(0.75, 0.82, 1.0) * 0.5 * night * pow(max(dot(d, -u_sunDir), 0.0), 260.0);
}
// Wolken in Richtung d von oD (Zeichenkoordinaten) aus: Deckkraft 0..1
float rtxCloud(vec3 oD, vec3 d) {
    if (u_cloud.z <= 0.0 || d.y < 0.03) return 0.0;
    float t = (u_cloud.w - oD.y) / d.y;
    if (t < 0.0) return 0.0;
    vec2 cp = (oD.xz + d.xz * t + u_cloud.xy) * 0.125;
    float cv = texelFetch(u_cloudTex, ivec2(mod(floor(cp), 128.0)), 0).r;
    float fg = clamp(t / max(u_fogEnd, 1.0), 0.0, 1.0);
    return cv > 0.5 ? u_cloud.z * (1.0 - fg * fg) : 0.0;
}
// Schatten der Wolken: Anteil des Lichts, den sie am Punkt oD in Richtung zum Licht wegnehmen (weicher Rand)
float rtxCloudShade(vec3 oD, vec3 L) {
    if (u_cloud.z <= 0.0 || L.y < 0.06) return 0.0;
    float t = (u_cloud.w + 2.0 - oD.y) / L.y;
    vec2 cp = (oD.xz + L.xz * t + u_cloud.xy) * 0.125;
    return smoothstep(0.35, 0.65, texture(u_cloudTex, cp * (1.0 / 128.0)).r) * u_cloud.z;
}
// Was ein gespiegelter Strahl sieht: Blöcke (mit Formen), Tiere und Spieler, Wolken, Himmel. oD = Start in
// Zeichenkoordinaten, lgt = Licht an der spiegelnden Stelle (damit sind die gespiegelten Flächen beleuchtet), camD = Abstand
// der Stelle von der Kamera (für den Nebel)
// (ab 2.31 geteilt: rtxReflectNear sieht, was in den Blockdaten liegt; miss = nichts getroffen, die Rückgabe ist dann der
// Himmel. rtxReflect sucht danach in der fernen Landschaft weiter (FAR_LIB); das Wasser liest sie stattdessen aus dem Fernbild.)
vec3 rtxReflectNear(vec3 oD, vec3 d, vec3 lgt, float camD, float sky, out bool miss) {
    vec3 col, nrm, ocol;
    float em, tOut;
    miss = false;
    float t = rtxTrace(oD + u_rtOrg, d, 96.0, col, nrm, em, tOut);
    float to = rtxObjHit(oD, d, t > 0.0 ? t : 96.0, ocol);
    vec3 skyC = mix(u_caveFog, rtxSky(d), sky);  // (in der Höhle gibt es keinen Himmel)
    float cl = rtxCloud(oD, d);
    skyC = mix(skyC, u_cloudCol, cl * sky);
    if (to > 0.0) { col = ocol * max(lgt, vec3(0.25)); t = to; }
    else if (t > 0.0) {
        float sh = nrm.y > 0.5 ? 1.0 : (nrm.y < -0.5 ? 0.55 : (abs(nrm.x) > 0.5 ? 0.70 : 0.85));
        col *= em > 0.5 ? vec3(1.0) : lgt * sh;
    } else { miss = true; return skyC; }
    float fg = clamp((camD + t) / max(u_fogEnd, 1.0), 0.0, 1.0);
    return mix(col, skyC, fg * fg);
}
vec3 rtxReflect(vec3 oD, vec3 d, vec3 lgt, float camD, float sky) {
    bool miss;
    vec3 c = rtxReflectNear(oD, d, lgt, camD, sky, miss);
    if (!miss || sky <= 0.02) return c;
    // ab 2.31: jenseits der Blockdaten spiegelt die ferne Landschaft, nicht mehr nur der Himmel
    vec3 col;
    float fsh, fk;
    float t = farTrace(oD, d, col, fsh, fk);
    if (t < 0.0) return c;
    float fg = clamp((camD + t) / max(u_fogEnd, 1.0), 0.0, 1.0);
    return mix(c, mix(col * lgt * fsh, c, fg * fg), fk * min(sky * 4.0, 1.0));
}
)";

// ab 2.31 Spiegelungen der fernen Landschaft (Fernkarte). Die Strahlen der Spiegelungen kennen die Blöcke nur bis rt::CLIP
// Blöcke um den Spieler. Dahinter spiegelte bisher nur der Himmel: ein Gebirge hinter einem See erschien im Wasser erst, wenn
// man nah genug war, und dann schlagartig mit harter Kante. Jetzt geht ein Strahl, der die Blockdaten ohne Treffer verlässt,
// über die Fernkarte weiter: je Spalte die Höhen von Boden, Baumkrone und schwebender Insel samt Farben (aus den
// Zusammenfassungen des LOD, core/Lod.h), eine Textur mit 512 x 512 Spalten (umlaufend) in vier Lagen:
//   Lage 0: Boden oben, Krone oben, Insel unten, Insel oben      Lage 1: Krone unten, Tiefe des oberen Wandbands, Farbe tief
//   Lage 2: Farbe der Wand oben, Farbe der Oberseite             Lage 3: Farbe der Krone, Farbe der Insel
// (Farben in 5-6-5 auf zwei Bytes). Die Stufen 2, 4 und 6 der Lage 0 fassen je 4 x 4, 16 x 16 bzw. 64 x 64 Spalten zusammen:
// r = höchste Zelle dessen, was vom Boden aufragt, g und b = tiefste und höchste Zelle dessen, was darüber schwebt (Inseln,
// Kronen; g = 255: nichts). Leere Luft überspringt der Strahl damit in großen Schritten, auch unter einer schwebenden Insel
// hindurch (Stufe 4 mit r = 0 und g = 255: dort gibt es keine Daten). Die meisten Strahlen sehen nur Himmel; sie sind so
// nach wenigen Schritten durch die ganze Karte.
static const char* FAR_LIB = R"(
#ifdef DVH_FAR
uniform highp sampler2DArray u_far;
uniform vec4 u_farP;  // xy: Zeichenkoordinaten + xy = Spalte der Karte; z = Reichweite um den Spieler (0 = aus); w = höchste Zelle
vec3 far565(vec2 hl) {
    highp int c = int(hl.x * 255.0 + 0.5) * 256 + int(hl.y * 255.0 + 0.5);
    return vec3(float(c >> 11), float((c >> 5) & 63), float(c & 31)) * vec3(1.0 / 31.0, 1.0 / 63.0, 1.0 / 31.0);
}
// Stück [lo, hi) einer Spalte, die der Strahl von t an durchquert (Höhe am Eintritt y0, am Austritt y1, Steigung dy):
// wo er es trifft; 1e9 = gar nicht
float farSeg(float lo, float hi, float y0, float y1, float t, float dy) {
    if (y0 >= lo && y0 < hi) return t;                   // durch die Wand
    if (y0 >= hi && y1 < hi) return t + (hi - y0) / dy;  // von oben
    if (y0 < lo && y1 >= lo) return t + (lo - y0) / dy;  // von unten
    return 1e9;
}
// Kann der Strahl in einer Zelle der groben Stufen etwas treffen? m = ihre Schranken (siehe oben), ya und yb = seine Höhe
// an Ein- und Austritt
bool farMay(vec3 m, float ya, float yb) {
    float lo = min(ya, yb);
    return lo < m.r || (lo < m.b && max(ya, yb) >= m.g);
}
// Erste Stelle der fernen Landschaft in Richtung d ab oD (Zeichenkoordinaten): t oder -1. col = ihre Farbe (ohne Licht),
// sh = Helligkeit der Fläche wie bei den Blöcken (oben 1, Seiten 0,70 und 0,85, unten 0,55), k = 1..0: blendet zum Rand
// der Karte hin aus
float farTrace(vec3 oD, vec3 d, out vec3 col, out float sh, out float k) {
    col = vec3(0.0); sh = 1.0; k = 0.0;
    if (u_farP.z <= 0.0) return -1.0;
    vec2 fw = step(vec2(0.0), d.xz), sg = fw * 2.0 - 1.0;
    vec2 inv = sg / max(abs(d.xz), vec2(1e-5));
    // der Strahl beginnt, wo er die Blockdaten verlässt (Quadrat um den Spieler), und endet am Rand der Karte
    vec2 e0 = (u_rtBox.xy + sg * u_rtBox.z - oD.xz) * inv, e1 = (u_rtBox.xy + sg * u_farP.z - oD.xz) * inv;
    float t = max(min(e0.x, e0.y), 0.0), tEnd = min(e1.x, e1.y);
    float ax = e0.x < e0.y ? 0.0 : 1.0;  // Achse der zuletzt durchquerten Wand: 0 = x, 1 = z
    vec3 o = oD + vec3(u_farP.x, 0.0, u_farP.y);
    vec2 l64 = vec2(-1e6), l16 = vec2(-1e6);
    vec3 m64 = vec3(0.0), m16 = vec3(0.0);
    for (int i = 0; i < 80; ++i) {
        float y0 = o.y + d.y * t;
        if (t >= tEnd || (d.y >= 0.0 ? y0 >= u_farP.w : y0 < 0.0)) break;
        vec2 p = o.xz + d.xz * (t + 0.003);
        vec2 c64 = floor(p * 0.015625);
        if (c64 != l64) { l64 = c64; m64 = floor(texelFetch(u_far, ivec3(ivec2(c64) & 7, 0), 6).rgb * 255.0 + 0.5); }
        vec2 tt = ((c64 + fw) * 64.0 - o.xz) * inv;
        float tn = min(tt.x, tt.y);
        if (farMay(m64, y0, o.y + d.y * tn)) {
        vec2 c16 = floor(p * 0.0625);
        if (c16 != l16) { l16 = c16; m16 = floor(texelFetch(u_far, ivec3(ivec2(c16) & 31, 0), 4).rgb * 255.0 + 0.5); }
        tt = ((c16 + fw) * 16.0 - o.xz) * inv;
        tn = min(tt.x, tt.y);
        if (farMay(m16, y0, o.y + d.y * tn)) {
            vec2 c4 = floor(p * 0.25);
            tt = ((c4 + fw) * 4.0 - o.xz) * inv;
            tn = min(tt.x, tt.y);
            if (farMay(floor(texelFetch(u_far, ivec3(ivec2(c4) & 127, 0), 2).rgb * 255.0 + 0.5), y0, o.y + d.y * tn)) {
                vec2 c = floor(p);
                tt = (c + fw - o.xz) * inv;
                tn = min(tt.x, tt.y);
                float y1 = o.y + d.y * tn;
                ivec3 ci = ivec3(ivec2(c) & 511, 0);
                vec4 a = floor(texelFetch(u_far, ci, 0) * 255.0 + 0.5);
                float tg = farSeg(0.0, a.r, y0, y1, t, d.y);
                float ti = a.a > 0.5 ? farSeg(a.b, a.a, y0, y1, t, d.y) : 1e9;
                float tc = 1e9;
                if (a.g > 0.5 && min(y0, y1) < a.g) {
                    ci.z = 1;
                    tc = farSeg(floor(texelFetch(u_far, ci, 0).r * 255.0 + 0.5), a.g, y0, y1, t, d.y);
                }
                float th = min(tg, min(ti, tc));
                if (th < 1e8) {
                    if (tc <= th) { ci.z = 3; col = far565(texelFetch(u_far, ci, 0).rg); }
                    else if (ti <= th) { ci.z = 3; col = far565(texelFetch(u_far, ci, 0).ba); }
                    else {
                        ci.z = 2;
                        vec4 w = texelFetch(u_far, ci, 0);
                        if (th > t) col = far565(w.ba);  // von oben: die Oberseite
                        else {  // die Wand: oben ihr erstes Band (etwa die Grasseite samt Erde), tiefer das zweite (etwa Stein)
                            ci.z = 1;
                            vec4 b = texelFetch(u_far, ci, 0);
                            col = a.r - y0 < 1.5 + floor(b.g * 255.0 + 0.5) ? far565(w.rg) : far565(b.ba);
                        }
                    }
                    sh = th > t ? (d.y > 0.0 ? 0.55 : 1.0) : (ax < 0.5 ? 0.70 : 0.85);
                    vec2 q = abs(oD.xz + d.xz * th - u_rtBox.xy);
                    k = 1.0 - smoothstep(u_farP.z - 40.0, u_farP.z - 4.0, max(q.x, q.y));
                    return th;
                }
            }
        }
        }
        ax = tt.x <= tn ? 0.0 : 1.0;
        t = max(tn, t + 0.004);
    }
    return -1.0;
}
#else
float farTrace(vec3 oD, vec3 d, out vec3 col, out float sh, out float k) { col = vec3(0.0); sh = 1.0; k = 0.0; return -1.0; }
#endif
)";

// ab 2.31 Fernbild: Für die Wasserfläche wird die Spiegelung der fernen Landschaft nicht je Bildpunkt des Wassers gesucht
// (das kostete bei einem See, der das halbe Bild füllt, spürbar Zeit), sondern einmal je Bild in einem Viertel der Auflösung:
// Jeder Bildpunkt unter dem Horizont steht für die Stelle der Wasserfläche (Höhe u_plane.x), die man dort sähe, und bekommt,
// was ein dort gespiegelter Strahl von der fernen Landschaft trifft (farTrace). Das Wasser liest das Bild an der Stelle, an
// die seine Spiegelrichtung zeigt (farWater in WORLD_FS): so wackelt die Spiegelung mit den Wellen wie die der nahen Blöcke.
// rgb = Farbe ohne Licht, schon mit der Deckkraft malgenommen; a = Deckkraft (Nebel der Strecke und Rand der Karte abgezogen).
static const char* FARBUF_HEAD = R"(#version 300 es
precision highp float;
#define DVH_FAR 1
uniform vec3 u_rtBox;
)";

static const char* FARBUF_MAIN = R"(
uniform vec3 u_ray0, u_rayX, u_rayY;  // Blickstrahl je Bildpunkt des Weltbilds
uniform vec2 u_gSize;
uniform vec3 u_camPos;                // Kamera (Zeichenkoordinaten)
uniform vec2 u_plane;                 // x = Höhe der Wasserfläche, y = Entfernung, in der das Gelände im Nebel aufgeht
in vec2 v_uv;
out vec4 o_color;
void main() {
    vec2 px = v_uv * u_gSize;
    vec3 v = normalize(u_ray0 + u_rayX * px.x + u_rayY * px.y);
    o_color = vec4(0.0);
    if (v.y > -0.003) return;  // am und über dem Horizont liegt kein Wasser dieser Höhe
    float s = (u_plane.x - u_camPos.y) / v.y;
    if (s <= 0.0) return;
    vec3 r = normalize(vec3(v.x, max(-v.y, 0.02), v.z));
    vec3 col;
    float sh, k;
    float t = farTrace(u_camPos + v * s + vec3(0.0, 0.02, 0.0), r, col, sh, k);
    if (t < 0.0) return;
    float fg = clamp((s + t) / max(u_plane.y, 1.0), 0.0, 1.0);
    float a = k * (1.0 - fg * fg);
    o_color = vec4(col * sh * a, a);
})";

// 1. Schatten und Spiegelungen glänzender Flächen, einmal je Bildpunkt in halber Auflösung (statt SHD_FS_MAIN)
static const char* RTX_DIRECT_MAIN = R"(
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gMask;
uniform mat4 u_invVP;
uniform vec2 u_gSize;
uniform vec2 u_zNF;
uniform float u_rtHand;   // 1 = die erste Lichtquelle ist das Licht in der Hand (die eigene Figur beschattet es nicht)
uniform float u_wet;      // Regen: so nass ist der Boden (0..1)
uniform float u_gloss;    // 1 = es gibt glänzende Blöcke oder nassen Boden (sonst wird nicht danach gesucht)
uniform float u_caust;    // Stärke der Lichtmuster unter Wasser (0 = keine)
uniform float u_rip;
uniform mediump sampler2D u_ripTex;
layout(location = 0) out vec4 o_color;  // r = Schatten, g b = Entfernung, a = Schatten im Licht der Lichtquellen (wie SHD_FS_MAIN)
layout(location = 1) out vec4 o_refl;   // a > 0: rgb = Spiegelung, a = ihre Stärke; a = 0: r = Lichtmuster unter Wasser
// ab 2.26: Stufe der Laubkachel für eine Fläche, auf die das Licht unter dem Winkel mit Kosinus nl fällt. Fällt es steil
// ein (Boden am Tag), bleibt es bei lod: einzelne Lichtflecken. Je flacher es die Fläche streift (Wände, Seiten der Blöcke),
// desto länger zieht es jede Lücke im Laub: dort gemittelt, als weicher Halbschatten statt harter Streifen.
float rtxGrazeLod(float lod, float nl) { return max(lod, clamp(log2(1.0 / max(nl, 0.05)) - 0.5, 0.0, 3.0)); }
// Sonnenlicht wie rtSunLit, aber mit Formen, Pflanzen, Tieren und Wolken
float rtxSunLit(vec3 rp, vec3 n, bool axis, bool plants, float leafLod) {
    float nl = dot(n, u_shL);
    float face = axis ? smoothstep(-0.08, 0.3, nl) : 1.0;
    if (face <= 0.0) return 0.0;
    vec3 oD = rp + n * (axis ? 0.03 : 0.0) + u_shL * 0.02;
    float acc = rtxOcc(oD + u_rtOrg, u_shL, 64.0, 0.3, 0.05, plants, axis ? rtxGrazeLod(leafLod, nl) : leafLod);
    if (acc < 1.0) acc += rtxObjOcc(oD, u_shL, 48.0, false);
    float occ = clamp(acc, 0.0, 1.0);
    return face * (1.0 - occ * occ * (3.0 - 2.0 * occ)) * (1.0 - 0.42 * rtxCloudShade(oD, u_shL));
}
// Schatten im Licht der Lichtquellen wie rtLightVis, mit Formen und Tieren
float rtxLightVis(vec3 rp, vec3 nrm, float leafLod) {
    float e1 = 0.0, es = 0.0;
    vec4 L = vec4(0.0);
    int li = 0;
    for (int i = 0; i < 16; ++i) {
        if (i >= u_rtLN) break;
        vec3 dl = u_rtL[i].xyz - rp;
        float e = max(1.0 - dot(dl, dl) * (1.0 / 169.0), 0.0);
        e *= e;
        es += e;
        if (e > e1) { e1 = e; L = u_rtL[i]; li = i; }
    }
    if (e1 <= 0.0) return 1.0;
    vec3 dl = L.xyz - rp;
    float len = length(dl);
    vec3 d = dl / max(len, 1e-4);
    float ln = dot(nrm, nrm);
    vec3 n = ln > 1e-12 ? nrm * inversesqrt(ln) : vec3(0.0);
    if (dot(n, u_cam - rp) < 0.0) n = -n;
    float face = smoothstep(-0.2, 0.02, dot(n, d));
    float tEnd = len - L.w;
    float acc = 0.0;
    if (face > 0.0 && tEnd > 0.05) {
        vec3 oD = rp + n * 0.03 + d * 0.02;
        acc = rtxOcc(oD + u_rtOrg, d, tEnd, 0.22, 0.07, true, ln > 1e-12 ? rtxGrazeLod(leafLod, dot(n, d)) : leafLod);
        if (acc < 1.0) acc += rtxObjOcc(oD, d, tEnd, li == 0 && u_rtHand > 0.5);
    }
    float occ = clamp(acc, 0.0, 1.0);
    float vis = face * (1.0 - occ * occ * (3.0 - 2.0 * occ));
    // (zum Rand der Reichweite der Quelle hin läuft der Schatten aus: dort trägt sie kaum noch Licht bei)
    return 1.0 - (e1 / max(es, 1e-4)) * 0.80 * (1.0 - vis) * smoothstep(0.7, 1.4, len) * min(e1 * 10.0, 1.0);
}
void main() {
    ivec2 q = min(ivec2(gl_FragCoord.xy) * 2, ivec2(u_gSize) - 1);
    vec4 mk = texelFetch(u_gMask, q, 0);
    float b = floor(mk.r * 255.0 + 0.5);
    float cls = floor(b / 32.0);
    float zn = texelFetch(u_gDepth, q, 0).r * 2.0 - 1.0;
    float lin = 2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x));
    float zq = floor(clamp(lin * (1.0 / 256.0), 0.0, 1.0) * 65535.0 + 0.5);
    float zh = floor(zq / 256.0);
    float k = 0.0, lk = 0.0;
    vec4 refl = vec4(0.0);
    if (cls > 0.5) {
        vec4 h = u_invVP * vec4((vec2(q) + 0.5) / u_gSize * 2.0 - 1.0, zn, 1.0);
        vec3 rp = h.xyz / h.w;
        vec3 wp = rp + u_org;
        bool axis = cls < 6.5;
        vec3 n = cls < 1.5 ? vec3(1.0, 0.0, 0.0) : cls < 2.5 ? vec3(-1.0, 0.0, 0.0) : cls < 3.5 ? vec3(0.0, 1.0, 0.0) :
                 cls < 4.5 ? vec3(0.0, -1.0, 0.0) : cls < 5.5 ? vec3(0.0, 0.0, 1.0) : cls < 6.5 ? vec3(0.0, 0.0, -1.0) : vec3(0.0, 1.0, 0.0);
        float fd = 1.0 - smoothstep(76.0, 90.0, distance(wp.xz, u_shPl));
        float camD = distance(rp, u_cam);
        float leafLod = clamp(log2(max(camD, 1.0) * 0.08), 0.0, 3.0);
        float m5 = b - cls * 32.0;
        vec4 hm = shTap(wp.xz);
        bool under = wp.y < hm.b - 0.1;
        vec2 old;
        // ab 2.33 (nicht, wo etwas spiegelt oder Lichtmuster liegen: die hängen vom Blick bzw. von der Zeit ab)
        float glq = 0.0;
        if (axis && !under && u_gloss > 0.5) {
            float cq = rtCode2(floor(rp + u_rtOrg - n * 0.02)).x;
            glq = (u_wet > 0.0 && cls > 2.5 && cls < 3.5) ? 1.0 : cq > 0.5 ? texelFetch(u_rtLut, ivec2(int(cq + 0.5), 3), 0).g : 0.0;
        }
        if (!(under && u_caust > 0.0) && glq < 0.02 && shReuse(rp, lin, u_gSize, old)) {
            o_color = vec4(old.x, zh * (1.0 / 255.0), (zq - zh * 256.0) * (1.0 / 255.0), old.y);
            o_refl = refl;
            return;
        }
        if (u_rt < 0.5) {  // die Blockdaten sind noch nicht vollständig: Schatten aus der Höhenkarte wie mit der Einstellung SCHATTEN
            float fh = 1.0 - smoothstep(96.0, 120.0, distance(wp.xz, u_shPl));
            if (m5 > 0.5 && fh > 0.0) k = fh * shadowDark(wp, rp, cls > 6.5 ? vec3(0.577) : n);
            if (isnan(k) || isinf(k)) k = 0.0;
        } else if (fd > 0.0) {
            float lit = 1.0;
            if (m5 > 0.5) {
                lit = rtxSunLit(rp, n, axis, camD < 44.0, leafLod);
                // Kronendach wie in shadowDark: gedämpftes Licht unter Kronen und Überhängen
                vec3 c = wp + n * 0.5;
                float cov = 0.0;
                for (int i = 0; i < 5; ++i) {
                    vec2 o = i == 0 ? vec2(0.0) : i == 1 ? vec2(2.5, 0.0) : i == 2 ? vec2(-2.5, 0.0) : i == 3 ? vec2(0.0, 2.5) : vec2(0.0, -2.5);
                    vec4 hh = shTap(c.xz + o);
                    cov += smoothstep(c.y + 1.0, c.y + 4.0, hh.r) * smoothstep(c.y + 0.5, c.y + 1.5, hh.g);
                }
                cov *= 0.2;
                float dark = 1.0 - lit * (1.0 - 0.5 * cov) + 0.2 * cov;
                if (under) dark *= 0.4;
                k = fd * clamp(dark, 0.0, 1.0);
                if (isnan(k) || isinf(k)) k = 0.0;
            }
            // Lichtmuster am Grund: wo das Wasser darüber Sonnenlicht bündelt (zwei wandernde Rauschfelder, dazu die Wellen)
            if (under && u_caust > 0.0 && m5 > 0.5 && n.y > -0.5) {
                float dep = hm.b - wp.y;
                vec2 ps = wp.xz + u_shL.xz * (dep / max(u_shL.y, 0.25)) * 0.55;
                float cw = rxCaustic(ps);
                if (u_rip > 0.0) {
                    vec2 rg = (texture(u_ripTex, ps * (2.0 / 256.0)).rg - 0.502) * 2.0;
                    cw += clamp(length(rg) * 3.0, 0.0, 1.0);
                }
                refl.r = clamp(cw, 0.0, 1.0) * u_caust * lit * fd * exp(-dep * 0.16) * smoothstep(0.0, 0.4, dep);
            }
            // glänzende Blöcke und nasser Boden: gespiegelter Blick
            if (axis && !under && u_gloss > 0.5) {
                vec2 cg = rtCode2(floor(rp + u_rtOrg - n * 0.02));
                float gl = cg.x > 0.5 ? texelFetch(u_rtLut, ivec2(int(cg.x + 0.5), 3), 0).g : 0.0;
                if (u_wet > 0.0 && cls > 2.5 && cls < 3.5 && m5 > 8.0) {
                    float pud = smoothstep(0.42, 0.62, rxNoise(wp.xz * 0.37 + 3.1) * 0.7 + rxNoise(wp.xz * 1.3) * 0.3);
                    gl = max(gl, u_wet * (0.10 + 0.34 * pud));
                }
                if (gl > 0.02) {
                    vec3 vd = (rp - u_cam) / max(camD, 1e-4);
                    float cosv = clamp(dot(-vd, n), 0.0, 1.0);
                    float F = gl * (0.22 + 0.78 * pow(1.0 - cosv, 4.0)) * fd;
                    if (F > 0.012) {
                        vec3 rd = reflect(vd, n);
                        float lum = max(mk.b, 0.22);
                        vec3 rc = rtxReflect(rp + n * 0.03, rd, vec3(lum), camD, 1.0);
                        refl = vec4(rc, min(F, 0.9));
                    }
                }
            }
        }
        if (mk.g > 0.003 && u_rtLN > 0 && u_rt > 0.5) lk = 1.0 - rtxLightVis(rp, cls > 6.5 ? vec3(0.0) : n, leafLod);
        if (isnan(lk) || isinf(lk)) lk = 0.0;
    }
    o_color = vec4(clamp(k, 0.0, 1.0), zh * (1.0 / 255.0), (zq - zh * 256.0) * (1.0 / 255.0), clamp(lk, 0.0, 1.0));
    o_refl = refl;
})";

// 2. Zurückgeworfenes Licht und Lichtstrahlen, ein Viertel der Auflösung. Je Bildpunkt ein Strahl in eine zufällige Richtung
// über der Fläche (häufiger steil als flach): Trifft er einen Block, zählt dessen Farbe mal dem Licht, das dort ankommt (Sonne
// bzw. Mond mit eigenem Schattenstrahl, ein Rest Himmelslicht) oder sein eigenes Leuchten (Lava, Lampen). Das Ergebnis wird
// mit dem der letzten Bilder gemittelt (u_hist; die Stelle im alten Bild kommt aus u_prevVP, verworfen wird, wo dort etwas
// anderes zu sehen war). Die Lichtstrahlen: entlang des Blicks acht Stellen, an jeder ein kurzer Strahl zum Licht.
// ab 2.26 gegen das Flimmern an den Seiten der Blöcke (das zurückgeworfene Licht änderte sich von Bild zu Bild um einige
// Prozent): Die Richtungen der Strahlen sind geschichtet statt rein zufällig (rxOrder), gemittelt wird über bis zu
// u_frame.y Bilder zu gleichen Teilen (die Zahl steht je Bildpunkt in o_aux.a), und das alte Ergebnis gilt nur für dieselbe
// Fläche (o_aux.b = ihre Richtung).
static const char* RTX_GI_MAIN = R"(
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gMask;
uniform mediump sampler2D u_hist;
uniform mediump sampler2D u_histAux;
uniform mat4 u_invVP;
uniform mat4 u_prevVP;   // Zeichenkoordinaten dieses Bildes -> Bildschirm des letzten Bildes
uniform vec2 u_gSize;
uniform vec2 u_zNF;
uniform vec4 u_frame;    // x = Nummer des Bildes, y = über so viele Bilder wird gemittelt (0 = ohne die letzten), z = Lichtstrahlen an, w = Licht zurückwerfen an
uniform vec3 u_sunCol;   // Farbe des direkten Lichts
uniform vec3 u_ambCol;   // Farbe des Himmelslichts
uniform float u_uw;      // 1 = die Kamera ist unter Wasser: Lichtstrahlen, wo die Wellen das Licht bündeln
// ab 2.28 NEBEL: x = 1: statt der Lichtstrahlen den Anteil des Nebels vor dem Bildpunkt ausgeben, den das Licht trifft
// (ATMO_FOG_FS legt den Nebel damit auf); y = Dichte des Bodennebels in Kamerahöhe, z = 1 / Höhe, über die er abnimmt,
// w = Dichte des Dunstes überall
uniform vec4 u_fog;
layout(location = 0) out vec4 o_gi;   // rgb = zurückgeworfenes Licht (Wurzel), a = Lichtstrahlen
layout(location = 1) out vec4 o_aux;  // r g = Entfernung (16 Bit, in 256 Blöcken), b = Richtung der Fläche / 7 (0 = keine), a = gemittelte Bilder / 255
// Reihenfolge der 16 Felder in 4 x 4 Bildpunkten, wie beim geordneten Rastern (0 8 2 10 / 12 4 14 6 / 3 11 1 9 / 15 7 13 5):
// Nachbarn liegen weit auseinander
int rxOrder(ivec2 p) {
    int x = p.x & 3, y = p.y & 3;
    return 4 * (2 * ((x ^ y) & 1) + (y & 1)) + 2 * (((x >> 1) ^ (y >> 1)) & 1) + ((y >> 1) & 1);
}
float rxRnd(inout uint s) {
    s = s * 747796405u + 2891336453u;
    uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    w = (w >> 22u) ^ w;
    return float(w >> 8u) * (1.0 / 16777216.0);
}
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy);
    ivec2 q = min(px * 4 + 1, ivec2(u_gSize) - 1);
    vec4 mk = texelFetch(u_gMask, q, 0);
    float b = floor(mk.r * 255.0 + 0.5);
    float cls = floor(b / 32.0);
    float zn = texelFetch(u_gDepth, q, 0).r * 2.0 - 1.0;
    float lin = 2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x));
    float zq = floor(clamp(lin * (1.0 / 256.0), 0.0, 1.0) * 65535.0 + 0.5);
    float zh = floor(zq / 256.0);
    vec4 h = u_invVP * vec4((vec2(q) + 0.5) / u_gSize * 2.0 - 1.0, zn, 1.0);
    vec3 rp = h.xyz / h.w;
    uint seed = uint(px.x) * 1973u + uint(px.y) * 9277u + uint(u_frame.x) * 26699u + 17u;
    // ab 2.26 Schichten: Die Zufallszahlen eines Strahls liegen in einem von 16 Feldern (4 x 4) des Einheitsquadrats. Jeder
    // Bildpunkt nimmt je Bild ein anderes Feld und hat nach 16 Bildern alle gehabt; in jedem Bild haben 4 x 4 Bildpunkte
    // nebeneinander alle 16. So decken die Bilder nacheinander und die Nachbarn nebeneinander alle Richtungen gleich ab.
    int st = (rxOrder(px) + int(u_frame.x) * 7) & 15;
    vec3 gi = vec3(0.0);
    float shaft = 0.0;
    vec3 v = rp - u_cam;
    float camD = length(v);
    vec3 vd = v / max(camD, 1e-4);
    if (u_frame.z > 0.5) {  // Lichtstrahlen
        float tEnd = min(camD, u_fog.x > 0.5 ? 64.0 : 44.0);
        float jit = (float(st) + rxRnd(seed)) * 0.0625;
        float beam = 0.0;
        float fogW = 0.0, fogLit = 0.0;
        for (int i = 0; i < 10; ++i) {
            float t = tEnd * (float(i) + jit) * 0.1;
            vec3 sp = u_cam + vd * t;
            float vis = rtxVis(sp + u_rtOrg, u_shL, 14);
            shaft += vis;
            if (u_fog.x > 0.5) {  // Gewicht der Probe: Dichte des Nebels dort mal dem, was von dort bis zur Kamera durchkommt
                float x = vd.y * t * u_fog.z;
                float k = abs(x) > 0.002 ? (1.0 - exp(-x)) / x : 1.0 - 0.5 * x;
                float w = (u_fog.y * exp(-x) + u_fog.w) * exp(-(u_fog.y * k + u_fog.w) * t);
                fogW += w; fogLit += w * vis;
            }
            if (u_uw > 0.5 && vis > 0.0) {  // unter Wasser: das Muster an der Stelle, an der das Licht ins Wasser kam
                vec3 sw = sp + u_org;
                float wl = shTap(sw.xz).b;
                if (sw.y < wl) beam += vis * rxCaustic(sw.xz + u_shL.xz * ((wl - sw.y) / max(u_shL.y, 0.25)) * 0.55) * exp(-(wl - sw.y) * 0.10);
            }
        }
        // f = Anteil des Blicks, der durch beschienene Luft geht. Hell wird die Luft mit der Länge dieses Stücks; zu sehen sind
        // Strahlen aber nur, wo Licht und Schatten sich abwechseln (Wald, Höhleneingang, Loch im Dach): ganz im Freien bleibt
        // nur ein leichter Schein. Gegen das Licht gesehen streut die Luft am stärksten.
        float f = shaft * 0.1;
        shaft = (1.0 - exp(-f * tEnd * 0.25)) * (1.0 - 0.8 * f) * (0.35 + 0.65 * pow(max(dot(vd, u_shL), 0.0), 3.0));
        if (u_uw > 0.5) shaft = min(beam * 0.1 * min(tEnd, 28.0) * (1.0 / 28.0) * 2.2, 1.0);
        else if (u_fog.x > 0.5) shaft = fogW > 1.0e-7 ? fogLit / fogW : 1.0;  // ab 2.28
    }
    float surf = 0.0;
    if (cls > 0.5 && u_frame.w > 0.5) {
        vec3 wp = rp + u_org;
        float fd = 1.0 - smoothstep(70.0, 88.0, distance(wp.xz, u_shPl));
        if (fd > 0.0) {
            surf = 1.0;
            vec3 n = cls < 1.5 ? vec3(1.0, 0.0, 0.0) : cls < 2.5 ? vec3(-1.0, 0.0, 0.0) : cls < 3.5 ? vec3(0.0, 1.0, 0.0) :
                     cls < 4.5 ? vec3(0.0, -1.0, 0.0) : cls < 5.5 ? vec3(0.0, 0.0, 1.0) : cls < 6.5 ? vec3(0.0, 0.0, -1.0) : vec3(0.0, 1.0, 0.0);
            float u1 = (float(st & 3) + rxRnd(seed)) * 0.25, u2 = (float(st >> 2) + rxRnd(seed)) * 0.25;
            float r = sqrt(u1), ph = 6.2831853 * u2;
            vec3 tg = abs(n.y) > 0.5 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
            vec3 bx = normalize(cross(n, tg));
            vec3 by = cross(n, bx);
            vec3 dir = normalize(bx * (r * cos(ph)) + by * (r * sin(ph)) + n * sqrt(max(1.0 - u1, 0.0)));
            float code;
            vec3 hn;
            vec3 o = rp + n * 0.04 + u_rtOrg;
            float t = rtxCube(o, dir, 26.0, code, hn);
            if (t > 0.0) {
                float row = hn.y > 0.5 ? 4.0 : (hn.y < -0.5 ? 5.0 : 6.0);
                vec3 alb = texelFetch(u_rtLut, ivec2(int(code + 0.5), int(row)), 0).rgb;
                float em = texelFetch(u_rtLut, ivec2(int(code + 0.5), 3), 0).r;
                vec3 hp = o + dir * t + hn * 0.03;
                float nl = max(dot(hn, u_shL), 0.0);
                float vis = nl > 0.0 ? rtxVis(hp, u_shL, 18) : 0.0;
                // Himmelslicht an der getroffenen Stelle: liegt sie unter freiem Himmel? (Höhenkarte)
                vec3 hw = hp - u_rtOrg + u_org;
                float open = hp.y > shTap(hw.xz).r - 0.6 ? 1.0 : 0.25;
                vec3 Lh = u_sunCol * (vis * nl) + u_ambCol * (open * (0.5 + 0.5 * max(hn.y, 0.0)));
                gi = alb * Lh + alb * (em * 2.4);
                gi *= fd * (1.0 - smoothstep(18.0, 26.0, t));
            }
        }
    }
    vec3 enc = sqrt(clamp(gi, 0.0, 1.0));
    vec4 cur = vec4(enc, clamp(shaft, 0.0, 1.0));
    float kind = surf > 0.5 ? cls : 0.0;  // Richtung der Fläche (0 = keine Fläche: kein zurückgeworfenes Licht)
    float cnt = 1.0;                      // so viele Bilder stecken im Ergebnis dieses Bildpunkts
    if (u_frame.y > 0.0) {  // mit dem Ergebnis der letzten Bilder mitteln
        vec4 pc = u_prevVP * vec4(rp, 1.0);
        vec2 puv = pc.xy / max(pc.w, 1e-4) * 0.5 + 0.5;
        if (pc.w > 0.05 && puv.x > 0.0 && puv.y > 0.0 && puv.x < 1.0 && puv.y < 1.0) {
            // ab 2.26: Das alte Ergebnis kommt aus den vier Viertel-Bildpunkten um die alte Stelle (Viertel-Bildpunkt i steht
            // für den Bildpunkt 4 i + 1 des großen Bildes; ein stehendes Bild trifft so genau seinen alten Wert, statt ihn
            // jedes Mal ein Stück zu verschieben). Es zählen nur die in ähnlicher Entfernung und, für das zurückgeworfene
            // Licht, nur die auf derselben Fläche (gleiche Richtung): an Kanten mischt sich nichts von der Nachbarfläche ein.
            vec2 hq = (puv * u_gSize - 1.5) * 0.25;
            ivec2 h0 = ivec2(floor(hq));
            vec2 hf = hq - vec2(h0);
            ivec2 hmax = textureSize(u_hist, 0) - 1;
            vec3 hs = vec3(0.0);
            float hw = 0.0, hc = 0.0, shS = 0.0, shW = 0.0;
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    ivec2 t = h0 + ivec2(i, j);
                    if (t.x < 0 || t.y < 0 || t.x > hmax.x || t.y > hmax.y) continue;
                    vec4 ha = texelFetch(u_histAux, t, 0);
                    float hz = (ha.r * 65280.0 + ha.g * 255.0) * (256.0 / 65535.0);
                    if (abs(hz - pc.w) > 0.5 + 0.05 * pc.w || (ha.b < 0.07 && kind > 0.5)) continue;
                    float wb = (i == 0 ? 1.0 - hf.x : hf.x) * (j == 0 ? 1.0 - hf.y : hf.y);
                    vec4 hv = texelFetch(u_hist, t, 0);
                    shS += hv.a * wb; shW += wb;
                    if (kind > 0.5 && abs(ha.b * 7.0 - kind) < 0.5) { hs += hv.rgb * wb; hw += wb; hc += ha.a * (255.0 * wb); }
                }
            if (shW > 0.02) cur.a = mix(shS / shW, cur.a, 0.2);
            // Gemittelt wird über alle bisherigen Bilder zu gleichen Teilen, höchstens über u_frame.y: eine neu sichtbare
            // Stelle wird so schnell ruhig, und eine alte flimmert weniger als mit einem festen Anteil.
            if (hw > 0.02) {
                cnt = min(floor(hc / hw + 0.5) + 1.0, u_frame.y);
                cur.rgb = mix(hs / hw, cur.rgb, 1.0 / cnt);
            }
        }
    }
    // (8 Bit je Farbe: zufällig auf- oder abrunden, sonst bleibt der Mittelwert bei kleinen Schritten hängen)
    cur.rgb += (rxRnd(seed) - 0.5) * (1.0 / 255.0);
    o_gi = cur;
    o_aux = vec4(zh * (1.0 / 255.0), (zq - zh * 256.0) * (1.0 / 255.0), kind * (1.0 / 7.0), cnt * (1.0 / 255.0));
})";

// 3. Glätten (ein Viertel der Auflösung). Bis 2.25: einmal mit 5 x 5 Stützstellen, gewichtet nach Abstand und danach, ob
// sie in ähnlicher Entfernung liegen. ab 2.26 breiter und in Zeilen und Spalten getrennt: erst 15 Stützstellen nebeneinander,
// dann 15 übereinander (Gewichte 1 2 ... 8 ... 2 1; zusammen 30 statt 25 je Bildpunkt, aber die Fläche von 15 x 15). Es
// zählen nur Stützstellen auf derselben Fläche: gleiche Richtung und gleiche Ebene (ihre Lage kommt aus der Entfernung und
// dem Blickstrahl des Bildpunkts, u_ray...), so bleiben Kanten scharf, auch wenn die Fläche schräg gesehen wird. Eine
// Stützstelle zählt mehr, je mehr Bilder schon in ihr stecken. (Diese Gewichte nehmen von allen 16 Feldern der Schichten
// gleich viel: ihr Muster hebt sich genau auf.) Die Lichtstrahlen (a) werden wie bisher mit 5 x 5 geglättet.
static const char* RTX_BLUR_FS = R"(#version 300 es
precision highp float;
uniform mediump sampler2D u_gi;
uniform mediump sampler2D u_giAux;
uniform vec4 u_blur;                  // x = Halbbreite (7), y = Abstand der Stützstellen (1), z = 1: nach der Zahl der Bilder gewichten und die Lichtstrahlen mitglätten
uniform vec2 u_dir;                   // (1, 0) = nebeneinander, (0, 1) = übereinander
uniform vec3 u_ray0, u_rayX, u_rayY;  // Bildpunkt (x, y) des großen Bildes in der Entfernung 1, von der Kamera aus: u_ray0 + u_rayX * x + u_rayY * y
out vec4 o_color;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 mx = textureSize(u_gi, 0) - 1;
    vec4 a0 = texelFetch(u_giAux, p, 0);
    vec4 c = texelFetch(u_gi, p, 0);
    float k0 = floor(a0.b * 7.0 + 0.5);
    float z0 = (a0.r * 65280.0 + a0.g * 255.0) * (256.0 / 65535.0);
    bool first = u_blur.z > 0.5;
    int R = int(u_blur.x + 0.5);
    ivec2 stp = ivec2(u_dir) * int(u_blur.y + 0.5);
    vec3 r0 = u_ray0 + u_rayX * (float(p.x) * 4.0 + 1.5) + u_rayY * (float(p.y) * 4.0 + 1.5);
    float pl0 = (k0 < 2.5 ? r0.x : (k0 < 4.5 ? r0.y : r0.z)) * z0;
    float tolZ = (1.0 + z0 * 0.04) * u_blur.y;
    vec3 sum = vec3(0.0);
    float ws = 0.0, sa = 0.0, wa = 0.0;
    for (int i = -7; i <= 7; ++i) {
        if (abs(i) > R) continue;
        ivec2 s = clamp(p + stp * i, ivec2(0), mx);
        vec4 g = texelFetch(u_gi, s, 0);
        float ai = abs(float(i));
        if (first && ai < 2.5) { sa += g.a * (3.0 - ai); wa += 3.0 - ai; }
        if (k0 < 0.5) continue;
        vec4 a = texelFetch(u_giAux, s, 0);
        if (abs(a.b * 7.0 - k0) > 0.5) continue;
        float z = (a.r * 65280.0 + a.g * 255.0) * (256.0 / 65535.0);
        float wz;
        if (k0 < 6.5) {  // Fläche eines Blocks: dieselbe Ebene (auf 0,3 Blöcke genau)
            vec3 rs = u_ray0 + u_rayX * (float(s.x) * 4.0 + 1.5) + u_rayY * (float(s.y) * 4.0 + 1.5);
            wz = max(1.0 - abs((k0 < 2.5 ? rs.x : (k0 < 4.5 ? rs.y : rs.z)) * z - pl0) * (1.0 / 0.3), 0.0);
        } else wz = max(1.0 - abs(z - z0) / tolZ, 0.0);  // schräge Flächen (Pflanzen): ähnliche Entfernung
        wz *= u_blur.x + 1.0 - ai;
        if (first) wz *= max(a.a * 255.0, 1.0);
        sum += g.rgb * wz; ws += wz;
    }
    o_color = vec4(ws > 0.001 ? sum / ws : c.rgb, first ? sa / max(wa, 1.0) : c.a);
})";

// 4. Auf das Bild legen (statt SHD_APPLY_FS): Schatten wie dort, dazu das zurückgeworfene Licht und die Lichtmuster unter
// Wasser. Gemischt wird mit dem Doppelten des Bildes (Ergebnis = Bild * 2 * Ausgabe): so kann das Bild auch heller werden.
static const char* RTX_APPLY_FS = R"(#version 300 es
precision highp float;
uniform highp sampler2D u_gDepth;
uniform mediump sampler2D u_gMask;
uniform mediump sampler2D u_shBuf;
uniform mediump sampler2D u_refl;
uniform mediump sampler2D u_gi;
uniform mediump sampler2D u_giAux;    // ab 2.26: Entfernung und Richtung der Fläche je Viertel-Bildpunkt (RTX_GI_MAIN: o_aux)
uniform vec3 u_ray0, u_rayX, u_rayY;  // wie in RTX_BLUR_FS
uniform vec2 u_zNF;
uniform float u_str;    // Stärke des Schattens (Tageszeit)
uniform vec4 u_atmo;    // ab 2.28 LICHTFARBEN: rgb = Farbe des direkten Lichts (1 = unverändert), a = so viel kühler die Schatten (0..1)
uniform vec3 u_giK;     // Stärke des zurückgeworfenen Lichts, der Lichtmuster unter Wasser; z frei
out vec4 o_color;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    vec4 mk = texelFetch(u_gMask, p, 0);
    float b = floor(mk.r * 255.0 + 0.5);
    float cls = floor(b / 32.0);
    if (cls < 0.5) discard;
    float m = (b - cls * 32.0) * (1.0 / 31.0);
    float zn = texelFetch(u_gDepth, p, 0).r * 2.0 - 1.0;
    float lin = clamp(2.0 * u_zNF.x * u_zNF.y / (u_zNF.x + u_zNF.y - zn * (u_zNF.y - u_zNF.x)) * (1.0 / 256.0), 0.0, 1.0);
    ivec2 b0 = p / 2;
    ivec2 odd = p - b0 * 2;
    ivec2 hmax = textureSize(u_shBuf, 0) - 1;
    float tol = 0.004 + lin * 0.03;
    vec2 sum = vec2(0.0), bestS = vec2(0.0);
    float ws = 0.0, bestD = 1e9;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            if ((i == 1 && odd.x == 0) || (j == 1 && odd.y == 0)) continue;
            vec4 t = texelFetch(u_shBuf, min(b0 + ivec2(i, j), hmax), 0);
            float dz = abs((t.g * 65280.0 + t.b * 255.0) * (1.0 / 65535.0) - lin);
            float w = max(1.0 - dz / tol, 0.0);
            sum += t.ra * w; ws += w;
            if (dz < bestD) { bestD = dz; bestS = t.ra; }
        }
    vec2 s = ws > 0.001 ? sum / ws : bestS;
    float k = clamp(u_str * s.x * m, 0.0, 0.85);
    vec3 f = (1.0 - k) * mix(vec3(1.0), mix(vec3(0.93, 0.97, 1.07), vec3(0.78, 0.90, 1.14), u_atmo.a), min(k * 2.0, 1.0));
    f *= mix(vec3(1.0), u_atmo.rgb, m * (1.0 - s.x));  // ab 2.28: warmes Licht, wo die Sonne hinkommt
    f *= 1.0 - s.y * mk.g;
    vec2 uv = gl_FragCoord.xy / vec2(textureSize(u_gMask, 0));
    // zurückgeworfenes Licht: relativ zum Licht, das die Fläche schon hat (b = ihre Helligkeit, a = ihr Anteil am Bildpunkt).
    // ab 2.26 aus den vier Viertel-Bildpunkten ringsum, aber nur von solchen auf derselben Fläche (gleiche Richtung, gleiche
    // Ebene): das Licht einer Fläche läuft an den Kanten nicht auf die Nachbarfläche über.
    if (u_giK.x > 0.0) {
        vec2 qf = (gl_FragCoord.xy - 1.5) * 0.25;  // (Viertel-Bildpunkt i steht für den Bildpunkt 4 i + 1)
        vec2 qs = vec2(textureSize(u_gi, 0));
        vec2 quv = (qf + 0.5) / qs;
        float zb = lin * 256.0;
        // Im Inneren einer Fläche (alle vier dieselbe Richtung, die Entfernung passt): einfach zwischen den vieren gemittelt.
        vec4 ab = textureLod(u_giAux, quv, 0.0);
        vec3 gi;
        if (abs(ab.b * 7.0 - cls) < 0.03 && abs((ab.r * 65280.0 + ab.g * 255.0) * (256.0 / 65535.0) - zb) < 0.05 + 0.01 * zb) {
            gi = textureLod(u_gi, quv, 0.0).rgb;
        } else {  // an Kanten: jeden der vier einzeln prüfen
            ivec2 i0 = ivec2(floor(qf));
            vec2 fr = qf - vec2(i0);
            ivec2 qmax = ivec2(qs) - 1;
            vec3 r0 = u_ray0 + u_rayX * gl_FragCoord.x + u_rayY * gl_FragCoord.y;
            float pl0 = (cls < 2.5 ? r0.x : (cls < 4.5 ? r0.y : r0.z)) * zb;
            vec3 gs = vec3(0.0);
            float gw = 0.0;
            for (int j = 0; j < 2; ++j)
                for (int i = 0; i < 2; ++i) {
                    ivec2 q = clamp(i0 + ivec2(i, j), ivec2(0), qmax);
                    vec4 a = texelFetch(u_giAux, q, 0);
                    if (abs(a.b * 7.0 - cls) > 0.5) continue;
                    float z = (a.r * 65280.0 + a.g * 255.0) * (256.0 / 65535.0);
                    float wz;
                    if (cls < 6.5) {
                        vec3 rs = u_ray0 + u_rayX * (float(q.x) * 4.0 + 1.5) + u_rayY * (float(q.y) * 4.0 + 1.5);
                        wz = max(1.0 - abs((cls < 2.5 ? rs.x : (cls < 4.5 ? rs.y : rs.z)) * z - pl0) * (1.0 / 0.3), 0.0);
                    } else wz = max(1.0 - abs(z - zb) / (1.0 + zb * 0.04), 0.0);
                    float w = ((i == 0 ? 1.0 - fr.x : fr.x) * (j == 0 ? 1.0 - fr.y : fr.y) + 0.02) * wz;
                    gs += texelFetch(u_gi, q, 0).rgb * w; gw += w;
                }
            gi = gw > 1e-4 ? gs / gw : textureLod(u_gi, quv, 0.0).rgb;
        }
        gi *= gi;
        f += gi * (u_giK.x * mk.a / max(mk.b, 0.10));
    }
    vec4 rf = texture(u_refl, uv);
    if (rf.a < 0.004) f *= 1.0 + rf.r * u_giK.y * m;
    o_color = vec4(min(f, vec3(2.0)) * 0.5, 0.5);  // (Deckkraft 0,5: die des Bildes bleibt beim Mischen, wie sie ist; ab 2.28 steht dort das Leuchten)
})";

// Spiegelungen glänzender Flächen auflegen (Ergebnis = Spiegelung * Stärke + Bild * (1 - Stärke))
static const char* RTX_REFL_FS = R"(#version 300 es
precision highp float;
uniform mediump sampler2D u_gMask;
uniform mediump sampler2D u_refl;
out vec4 o_color;
void main() {
    vec4 mk = texelFetch(u_gMask, ivec2(gl_FragCoord.xy), 0);
    if (mk.r < 0.12) discard;
    vec4 rf = texture(u_refl, gl_FragCoord.xy / vec2(textureSize(u_gMask, 0)));
    if (rf.a < 0.01) discard;
    o_color = vec4(rf.rgb * rf.a, 1.0 - rf.a);
})";

// Lichtstrahlen am Ende des Bildes dazuzählen
static const char* RTX_SHAFT_FS = R"(#version 300 es
precision mediump float;
in vec2 v_uv;
uniform mediump sampler2D u_gi;
uniform vec3 u_shaftCol;
out vec4 o_color;
void main() {
    o_color = vec4(u_shaftCol * texture(u_gi, v_uv).a, 0.0);  // (Deckkraft 0: die des Bildes bleibt)
})";

// ab 1.65: Farbe, Deckkraft und "mit Kachel" je Ecke, damit die ganze Oberfläche in wenigen Zeichenaufrufen aus einem Puffer kommt
static const char* UI_VS = R"(#version 300 es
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

static const char* UI_FS = R"(#version 300 es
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

static const char* SKY_VS = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
uniform vec3 u_fwd, u_right, u_up;  // Blickrichtung; rechts/oben schon mit tan(halber Blickwinkel) skaliert
uniform vec3 u_sunDir;
uniform vec3 u_horizon, u_zenith, u_glow;
uniform float u_glowAmt;
out mediump vec3 v_col;
void main() {
    vec3 d = normalize(u_fwd + a_pos.x * u_right + a_pos.y * u_up);
    float e = d.y;
    vec3 c = mix(u_horizon, u_zenith, smoothstep(0.0, 0.65, max(e, 0.0)));
    float s = max(dot(d, u_sunDir), 0.0);
    float s2 = s * s, s4 = s2 * s2;
    float low = 1.0 - smoothstep(0.0, 0.55, abs(e));          // Färbung vor allem tief am Himmel
    float g = u_glowAmt * (0.95 * s4 * s4 + 0.45 * s2) * (0.35 + 0.65 * low);
    float band = u_glowAmt * 0.30 * (1.0 - smoothstep(0.0, 0.22, abs(e)));  // ganzer Horizont leicht gefärbt
    v_col = mix(c, u_glow, clamp(g + band * (0.4 + 0.6 * s), 0.0, 0.92));
    gl_Position = vec4(a_pos, 0.0, 1.0);
})";

static const char* SKY_FS = R"(#version 300 es
precision mediump float;
in vec3 v_col;
out vec4 o_color;
void main() { o_color = vec4(v_col, 1.0); })";

static const char* LINE_VS = R"(#version 300 es
layout(location = 0) in vec3 a_pos;
uniform mat4 u_mvp;
void main() { gl_Position = u_mvp * vec4(a_pos, 1.0); })";

static const char* LINE_FS = R"(#version 300 es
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
    // ab 2.33 zuerst im Zwischenspeicher nachsehen (core/ShaderCache.h)
    const bool cached = shadercache::active();
    const uint64_t key = cached ? shadercache::keyOf(vs, fs) : 0;
    if (cached) {
        if (shadercache::load(p, key)) return p;
        glProgramParameteri(p, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
    }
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
    } else if (cached) shadercache::store(p, key, now());
    glDeleteShader(a);
    glDeleteShader(b);
    return p;
}

std::string Game::worldFsSource() const {
    std::string fs = WORLD_FS;
    if (rtProg) fs.insert(fs.find('\n') + 1, "#define DVH_RT 1\n");
    if (shdProg) fs.insert(fs.find('\n') + 1, "#define DVH_SHD 1\n");  // ab 2.20 Schattenbild: die Maske mitschreiben
    if (rtxProg) fs.insert(fs.find('\n') + 1, "#define DVH_RTX 1\n");  // ab 2.24 RAYTRACING: ULTRA
    return fs;
}

std::string Game::worldVsSource() const {
    std::string vs = WORLD_VS;
    if (rtProg) vs.insert(vs.find('\n') + 1, "#define DVH_RT 1\n");
    return vs;
}

void Game::initSolidProgram() {
    uSync.clear();
    std::string fs = worldFsSource();
    const size_t at = fs.find("/*CUT*/"), end = fs.find("/*CUT_END*/");  // ab 1.99 Alpha-Test samt Überblendung
    if (at == std::string::npos || end == std::string::npos || end < at) { progSolid = 0; return; }
    fs.erase(at, end + 11 - at);
    std::string vs = worldVsSource();
    vs.insert(vs.find('\n') + 1, "#define DVH_SOLID 1\n");  // ab 2.33 fernes Laub ohne Löcher
    progSolid = buildProgram(vs.c_str(), fs.c_str());
    GLint ok = 0;
    glGetProgramiv(progSolid, GL_LINK_STATUS, &ok);
    if (!ok) { glDeleteProgram(progSolid); progSolid = 0; return; }
    uSolidPosOff = glGetUniformLocation(progSolid, "u_posOff");
    uSolidFade = glGetUniformLocation(progSolid, "u_fade");
    uSolidPosScale = glGetUniformLocation(progSolid, "u_posScale");
    buildSync(progSolid, uSync);
}

std::string Game::lodVertexShader() {
    std::string vs = WORLD_VS;
    const size_t o = vs.find("out vec3 v_fogC;");
    const size_t e = vs.rfind('}');
    if (o == std::string::npos || e == std::string::npos || e < o) return std::string();
    vs.insert(e, "    v_wpos = p + u_org;  // Weltlage (ab 2.10 für das Muster je Block der fernen Landschaft)\n");
    vs.insert(o, "out vec3 v_wpos;\n");
    return vs;
}

void Game::initLodPrograms() {
    const std::string vs = lodVertexShader();
    for (int d = 0; d < 2; ++d) {
        LodProg& L = lodProg[d];
        L = LodProg();  // (nach einem neuen GL-Kontext sind die alten Namen ohnehin ungültig)
        if (vs.empty()) continue;
        std::string fs = LOD_FS;
        if (!d) {
            const size_t at = fs.find("/*DITH*/"), end = fs.find("/*DITH_END*/");
            if (at == std::string::npos || end == std::string::npos || end < at) continue;
            fs.erase(at, end + 12 - at);
        }
        L.prog = buildProgram(vs.c_str(), fs.c_str());
        GLint ok = 0;
        if (L.prog) glGetProgramiv(L.prog, GL_LINK_STATUS, &ok);
        if (!ok) { if (L.prog) glDeleteProgram(L.prog); L.prog = 0; continue; }
        L.posOff = glGetUniformLocation(L.prog, "u_posOff"); L.posScale = glGetUniformLocation(L.prog, "u_posScale");
        L.fade = glGetUniformLocation(L.prog, "u_fade"); L.dith = glGetUniformLocation(L.prog, "u_dith");
        L.dLo = glGetUniformLocation(L.prog, "u_dLo"); L.dHi = glGetUniformLocation(L.prog, "u_dHi"); L.maskOn = glGetUniformLocation(L.prog, "u_lodMaskOn");
        buildSync(L.prog, L.sync);
    }
}

// Werte für dieses Bild: Himmelsfarben für den Nebel, Farbkurve (Farbe * (1 + gain) - off) und Stärke der Vignette
void Game::computeLook(const daynight::State& ds) {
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
    // Farbkurve: etwas mehr Kontrast um die Mitte; morgens und abends golden, nachts kühl (nicht in Höhlen)
    const float cave = std::min(1.f, caveFogAmt * 1.4f);
    // (ab 2.28: mit LICHTFARBEN trägt ds.glowAmt auch den Hof um die Sonne am Tag; golden wird es weiter nur in der Dämmerung)
    const float gold = ((atmoLightNow && !sulfurView) ? atmoGold * (1.f - wxHide) : ds.glowAmt) * (1.f - wxHide) * (1.f - cave), cool = ds.night * (1.f - cave);
    const float K = 0.10f;
    L.gain[0] = K + 0.05f * gold - 0.04f * cool;
    L.gain[1] = K;
    L.gain[2] = K - 0.08f * gold + 0.04f * cool;
    for (int i = 0; i < 3; ++i) { L.gain[i] = std::max(0.f, L.gain[i]); L.off[i] = 0.5f * K; }
    L.vig = 0.24f + 0.10f * cave;
    // ab 2.06 nur mit KONTRAST HOCH (Grafik-Optionen; ab 2.11 Vorgabe HOCH, NORMAL = wie bis 2.03), auch im Schwefelbruch; im Leistungsmodus immer aus
    if (lowPerf || !contrastHigh) { for (int i = 0; i < 3; ++i) L.gain[i] = L.off[i] = 0.f; L.vig = 0.f; }
    frameLook = L;
}

void Game::applyLookWorld() {  // progWorld muss gerade benutzt werden
    const Look& L = frameLook;
    glUniform3fv(uWHor, 1, L.hor); glUniform3fv(uWZen, 1, L.zen); glUniform3fv(uWGlow, 1, L.glow); glUniform3fv(uWSunDir, 1, L.sunDir);
    glUniform1f(uWGlowAmt, L.glowAmt); glUniform1f(uFogDir, 1.f);
}

Game::ShU Game::shuLookup(GLuint prog) {
    ShU u;
    u.rt = glGetUniformLocation(prog, "u_rt"); u.rtOrg = glGetUniformLocation(prog, "u_rtOrg"); u.rtBox = glGetUniformLocation(prog, "u_rtBox");
    u.rtL = glGetUniformLocation(prog, "u_rtL"); u.rtLN = glGetUniformLocation(prog, "u_rtLN");
    u.shL = glGetUniformLocation(prog, "u_shL"); u.shPl = glGetUniformLocation(prog, "u_shPl"); u.shMaxH = glGetUniformLocation(prog, "u_shMaxH");
    u.farP = glGetUniformLocation(prog, "u_farP");  // ab 2.31 (nur in Programmen mit Spiegelungen vorhanden)
    return u;
}

// einmal je Bild im Spiel: Fenster dem Spieler nachführen, Stöße einsammeln, weiterrechnen
void Game::ripUpdate(float dt) {
    if (!wavesOn) return;
    rip.recenter(pos.x, pos.z);
    const double t = now();
    if ((rip.wetMoved(16) || ripMapVer != shMap.version) && t - ripWetT > 0.3) {  // wo ist Wasser? (aus der Höhenkarte)
        ripMapVer = shMap.version; ripWetT = t;
        rip.refreshWet([&](int bx, int bz) { return shMap.at(bx, bz, 2) > 0; });
    }
    for (const Mob& m : mobs)  // Tiere im Wasser
        if (m.inWater && frand() < dt * 1.5f) rip.splash(m.x, m.z, 0.22f, 0.7f);
    const float rain = wx.local[weather::RAIN];
    if (rain > 0.3f) {  // Regentropfen
        ripRainAcc += dt * 45.f * rain;
        while (ripRainAcc >= 1.f) { ripRainAcc -= 1.f; rip.splash(pos.x + (frand() - 0.5f) * 90.f, pos.z + (frand() - 0.5f) * 90.f, 0.16f, 0.4f); }
    }
    if (rip.update(dt)) ripTexDirty = true;
}

// Textur anlegen bzw. den neuen Stand hochladen (vor dem Wasser-Durchgang)
void Game::ripBind() {
    glActiveTexture(GL_TEXTURE0 + RIP_UNIT);
    if (!ripTex) {
        glGenTextures(1, &ripTex);
        glBindTexture(GL_TEXTURE_2D, ripTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ripple::N, ripple::N, 0, GL_RGBA, GL_UNSIGNED_BYTE, rip.px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        ripTexDirty = false;
    } else {
        glBindTexture(GL_TEXTURE_2D, ripTex);
        if (ripTexDirty) { glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, ripple::N, ripple::N, GL_RGBA, GL_UNSIGNED_BYTE, rip.px.data()); ripTexDirty = false; }
    }
    glActiveTexture(GL_TEXTURE0);
}

void Game::initWaterProgram() {
    if (progWater) glDeleteProgram(progWater);
    progWater = 0; waterSync.clear(); shuWater = ShU();
    if (!rtProg) return;
    // ab 2.31 mit der fernen Landschaft in den Spiegelungen (FAR_LIB). Sie braucht eine Textur mehr; lässt sich das Programm
    // damit auf einem Gerät nicht bauen, dann ohne sie (wie bis 2.30)
    for (int tryFar = farShaderOff ? 0 : 1; tryFar >= 0 && !progWater; --tryFar) {
        std::string fs = WORLD_FS;
        fs.insert(fs.find('\n') + 1, "#define DVH_RT 1\n#define DVH_WATERPROG 1\n");
        if (tryFar) fs.insert(fs.find('\n') + 1, "#define DVH_FAR 1\n");
        const size_t lib = fs.find("/*RTX_WATER*/");
        if (lib == std::string::npos) return;
        if (rtxProg) {  // ab 2.24 RAYTRACING: ULTRA: Spiegelungen, die alles sehen, und durchsichtiges Wasser
            fs.replace(lib, 13, std::string("uniform mediump sampler2D u_scene;\nuniform mediump sampler2D u_shBuf;\nuniform vec2 u_gSize;\nuniform vec2 u_zNF;\n") + FAR_LIB + RTX_LIB);
            fs.insert(fs.find('\n') + 1, "#define DVH_RTX 1\n");
        } else fs.replace(lib, 13, FAR_LIB);
        const size_t at = fs.find("/*CUT*/"), end = fs.find("/*CUT_END*/");
        if (at == std::string::npos || end == std::string::npos || end < at) return;
        fs.erase(at, end + 11 - at);
        progWater = buildProgram(worldVsSource().c_str(), fs.c_str());
        GLint ok = 0;
        if (progWater) glGetProgramiv(progWater, GL_LINK_STATUS, &ok);
        if (!ok) {
            if (progWater) glDeleteProgram(progWater);
            progWater = 0;
            if (tryFar) { farShaderOff = true; LOGE("RAYTRACING: Wasser ohne Spiegelungen der fernen Landschaft (Programm damit nicht moeglich)"); }
        }
    }
    if (!progWater) {
        LOGE("RAYTRACING: Programm fuer das Wasser nicht moeglich, Wasser ohne Spiegelungen");
        return;
    }
    glUseProgram(progWater);
    glUniform1i(glGetUniformLocation(progWater, "u_far"), FAR_UNIT);  // ab 2.31
    glUniform1i(glGetUniformLocation(progWater, "u_farBuf"), FARBUF_UNIT);
    uWaterFarX = glGetUniformLocation(progWater, "u_farX"); uWaterFarY = glGetUniformLocation(progWater, "u_farY");
    uWaterFarL = glGetUniformLocation(progWater, "u_farL"); uWaterFarPlane = glGetUniformLocation(progWater, "u_farPlane");
    uWaterPosOff = glGetUniformLocation(progWater, "u_posOff"); uWaterFade = glGetUniformLocation(progWater, "u_fade");
    glUniform1i(glGetUniformLocation(progWater, "u_rtVox"), RT_VOX_UNIT);
    glUniform1i(glGetUniformLocation(progWater, "u_rtCoarse"), RT_COARSE_UNIT);
    glUniform1i(glGetUniformLocation(progWater, "u_rtL2"), RT_L2_UNIT);
    glUniform1i(glGetUniformLocation(progWater, "u_ripTex"), RIP_UNIT);  // ab 2.21
    glUniform1i(glGetUniformLocation(progWater, "u_rtLut"), RT_LUT_UNIT);
    glUniform1i(glGetUniformLocation(progWater, "u_shMap"), SHADOW_UNIT);
    if (rtxProg) {  // ab 2.24
        glUniform1i(glGetUniformLocation(progWater, "u_scene"), RTX_SCENE_UNIT);
        glUniform1i(glGetUniformLocation(progWater, "u_shBuf"), SHD_BUF_UNIT);
        rtxUWater = rtxULookup(progWater);
        uWaterGSize = glGetUniformLocation(progWater, "u_gSize"); uWaterZNF = glGetUniformLocation(progWater, "u_zNF");
    }
    shuWater = shuLookup(progWater);
    buildSync(progWater, waterSync);
}

void Game::shdFreeTargets() {
    if (shdFboB) glDeleteFramebuffers(1, &shdFboB);
    if (shdFbo) glDeleteFramebuffers(1, &shdFbo);
    if (shdMask) glDeleteTextures(1, &shdMask);
    if (shdDepthTex) glDeleteTextures(1, &shdDepthTex);
    if (shdTex) glDeleteTextures(1, &shdTex);
    if (shdPrevTex) glDeleteTextures(1, &shdPrevTex);
    shdPrevTex = 0; shdHistOk = false;
    rtxFreeTargets();  // ab 2.24
    shdMask = shdDepthTex = shdFboB = shdFbo = shdTex = 0; shdW = shdH = 0;
}

// Die beiden Programme bauen (nach progWorld, mit dessen Stand von rtProg). false = nicht möglich
bool Game::shdBuildPrograms() {
    if (progShd) glDeleteProgram(progShd);
    if (progShdApply) glDeleteProgram(progShdApply);
    progShd = progShdApply = 0;
    const std::string w = WORLD_FS;
    const size_t a = w.find("/*SHD_LIB*/"), e = w.find("/*SHD_LIB_END*/");
    if (a == std::string::npos || e == std::string::npos || e < a) return false;
    rtxFreePrograms();
    // ab 2.24 RAYTRACING: ULTRA: eigene Fassungen (RTX_DIRECT_MAIN, RTX_APPLY_FS) und die weiteren Programme
    const std::string lib = std::string(SHD_FS_HEAD) + (rtProg ? "#define DVH_RT 1\n" : "") + w.substr(a, e - a);
    const std::string fs = rtxProg ? lib + RTX_DECL + "#define DVH_FAR 1\n" + FAR_LIB + RTX_LIB + SHD_REUSE + RTX_DIRECT_MAIN : lib + SHD_REUSE + SHD_FS_MAIN;  // (ab 2.31 mit FAR_LIB)
    progShd = buildProgram(BLIT_VS, fs.c_str());
    progShdApply = buildProgram(BLIT_VS, rtxProg ? RTX_APPLY_FS : SHD_APPLY_FS);
    GLint ok1 = 0, ok2 = 0;
    if (progShd) glGetProgramiv(progShd, GL_LINK_STATUS, &ok1);
    if (progShdApply) glGetProgramiv(progShdApply, GL_LINK_STATUS, &ok2);
    if (ok1 && ok2 && rtxProg && !rtxBuildPrograms(lib)) ok1 = 0;
    if (!ok1 || !ok2) {
        if (progShd) glDeleteProgram(progShd);
        if (progShdApply) glDeleteProgram(progShdApply);
        progShd = progShdApply = 0;
        rtxFreePrograms();
        if (rtxProg) LOGE("RAYTRACING ULTRA: Shader auf diesem Geraet nicht moeglich, weiter mit der Stufe AN");
        else LOGE("Schattenbild: Shader auf diesem Geraet nicht moeglich, Schatten wie bis 2.19");
        return false;
    }
    glUseProgram(progShd);
    uShdInvVP = glGetUniformLocation(progShd, "u_invVP"); uShdSize = glGetUniformLocation(progShd, "u_gSize"); uShdZ = glGetUniformLocation(progShd, "u_zNF");
    glUniform1i(glGetUniformLocation(progShd, "u_gDepth"), SHD_DEPTH_UNIT);
    glUniform1i(glGetUniformLocation(progShd, "u_gMask"), SHD_MASK_UNIT);
    glUniform1i(glGetUniformLocation(progShd, "u_shMap"), SHADOW_UNIT);
    glUniform1i(glGetUniformLocation(progShd, "u_shPrev"), RTX_HIST_UNIT);  // ab 2.33
    uShdPrevVP = glGetUniformLocation(progShd, "u_shPrevVP"); uShdHist = glGetUniformLocation(progShd, "u_shHist");
    shdHistOk = false;
    if (rtProg) {
        glUniform1i(glGetUniformLocation(progShd, "u_rtVox"), RT_VOX_UNIT);
        glUniform1i(glGetUniformLocation(progShd, "u_rtCoarse"), RT_COARSE_UNIT);
        glUniform1i(glGetUniformLocation(progShd, "u_rtL2"), RT_L2_UNIT);
    }
    shuShd = shuLookup(progShd);
    if (rtxProg) {  // ab 2.24
        glUniform1i(glGetUniformLocation(progShd, "u_far"), FAR_UNIT);  // ab 2.31
        glUniform1i(glGetUniformLocation(progShd, "u_rtLut"), RT_LUT_UNIT);
        glUniform1i(glGetUniformLocation(progShd, "u_tex"), 0);
        glUniform1i(glGetUniformLocation(progShd, "u_ripTex"), RIP_UNIT);
        rtxUShd = rtxULookup(progShd);
        uRxHand = glGetUniformLocation(progShd, "u_rtHand"); uRxWet = glGetUniformLocation(progShd, "u_wet");
        uRxCaust = glGetUniformLocation(progShd, "u_caust"); uRxRip = glGetUniformLocation(progShd, "u_rip");
        uRxGloss = glGetUniformLocation(progShd, "u_gloss");
    }
    glUseProgram(progShdApply);
    uShaZ = glGetUniformLocation(progShdApply, "u_zNF"); uShaStr = glGetUniformLocation(progShdApply, "u_str");
    uShaAtmo = glGetUniformLocation(progShdApply, "u_atmo");  // ab 2.28
    glUniform1i(glGetUniformLocation(progShdApply, "u_gDepth"), SHD_DEPTH_UNIT);
    glUniform1i(glGetUniformLocation(progShdApply, "u_gMask"), SHD_MASK_UNIT);
    glUniform1i(glGetUniformLocation(progShdApply, "u_shBuf"), SHD_BUF_UNIT);
    if (rtxProg) {
        uRxGiK = glGetUniformLocation(progShdApply, "u_giK");
        glUniform1i(glGetUniformLocation(progShdApply, "u_refl"), RTX_REFL_UNIT);
        glUniform1i(glGetUniformLocation(progShdApply, "u_gi"), RTX_GI_UNIT);
        glUniform1i(glGetUniformLocation(progShdApply, "u_giAux"), RTX_GIAUX_UNIT);  // ab 2.26
        uShaRay[0] = glGetUniformLocation(progShdApply, "u_ray0"); uShaRay[1] = glGetUniformLocation(progShdApply, "u_rayX");
        uShaRay[2] = glGetUniformLocation(progShdApply, "u_rayY");
    }
    return true;
}

// Maske, Tiefe als Textur und das Schattenbild für ein Zwischenbild der Größe w x h; hängt Maske und Tiefe an fbo
// (dessen Farbtextur fboColor es schon gibt). false = auf diesem Gerät nicht möglich (alles wieder freigegeben)
bool Game::shdCreateTargets(GLuint fboMain, GLuint color, int w, int h) {
    auto tex2d = [](GLuint& t, GLenum internal, int tw, int th, GLenum fmt, GLenum type) {
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GLint(internal), tw, th, 0, fmt, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    shdFreeTargets();
    shdW = (w + 1) / 2; shdH = (h + 1) / 2;
    tex2d(shdDepthTex, GL_DEPTH_COMPONENT24, w, h, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
    if (rtxProg && !rtxFailed) tex2d(shdMask, GL_RGBA8, w, h, GL_RGBA, GL_UNSIGNED_BYTE);  // ab 2.24 ULTRA: vier Werte (siehe WORLD_FS)
    else tex2d(shdMask, GL_RG8, w, h, GL_RG, GL_UNSIGNED_BYTE);
    tex2d(shdTex, GL_RGBA8, shdW, shdH, GL_RGBA, GL_UNSIGNED_BYTE);
    tex2d(shdPrevTex, GL_RGBA8, shdW, shdH, GL_RGBA, GL_UNSIGNED_BYTE);  // ab 2.33 das Schattenbild des letzten Bildes
    glBindFramebuffer(GL_FRAMEBUFFER, fboMain);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, shdMask, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shdDepthTex, 0);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenFramebuffers(1, &shdFboB);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenFramebuffers(1, &shdFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, shdTex, 0);
    ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (ok && rtxProg && !rtxFailed && !rtxCreateTargets(w, h)) {  // ab 2.24: ULTRA geht hier nicht -> Stufe AN (ab dem nächsten Bild)
        rtxFreeTargets();
        rtxFailed = true;
        LOGE("RAYTRACING ULTRA: Zwischenbilder nicht moeglich, weiter mit der Stufe AN");
    }
    if (!ok) {
        glBindFramebuffer(GL_FRAMEBUFFER, fboMain);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, 0, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, 0, 0);
        shdFreeTargets();
        LOGE("Schattenbild: Zwischenbild mit Maske nicht moeglich, Schatten wie bis 2.19");
    }
    return ok;
}

void Game::shdDrawBuffers(bool mask) {
    static const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(mask ? 2 : 1, both);
}

// ab 2.33 ferne Schatten aus dem letzten Bild (SHD_REUSE): das Schattenbild des letzten Bildes wird zum Lesen gebunden, das
// andere ist das Ziel dieses Bildes
void Game::shdHistSwap() {
    std::swap(shdTex, shdPrevTex);
    glActiveTexture(GL_TEXTURE0 + SHD_BUF_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + RTX_HIST_UNIT); glBindTexture(GL_TEXTURE_2D, shdPrevTex);
    glActiveTexture(GL_TEXTURE0 + SHD_BUF_UNIT);  // (so erwarten es die Aufrufer)
    glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, shdTex, 0);
}
// Gültig ist das letzte Bild nur, wenn es unmittelbar davor entstand (keine Pause, kein Menü), mit derselben Art zu rechnen und
// fast demselben Stand der Sonne.
void Game::shdHistUniforms(const float* mvpWorld) {
    const float dot = shdPrevL[0] * frShL[0] + shdPrevL[1] * frShL[1] + shdPrevL[2] * frShL[2];
    const bool ok = shdReuseOn && shdHistOk && shdPrevRt == frRt && dot > 0.99995f && clockT - shdPrevT < 0.25 && clockT >= shdPrevT;
    float prevVP[16];
    // Zeichenkoordinaten dieses Bildes -> Bildschirm des letzten (der Bezugspunkt kann gewandert sein)
    const float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, rOrg[0] - shdPrevOrg[0], 0.f, rOrg[2] - shdPrevOrg[1], 1};
    if (ok) mul(prevVP, shdPrevMvp, T); else std::copy(mvpWorld, mvpWorld + 16, prevVP);
    glUniformMatrix4fv(uShdPrevVP, 1, GL_FALSE, prevVP);
    glUniform4f(uShdHist, ok ? 1.f : 0.f, float(++shdFrame & 1023u), 20.f, 52.f);
    std::copy(mvpWorld, mvpWorld + 16, shdPrevMvp);
    shdPrevOrg[0] = rOrg[0]; shdPrevOrg[1] = rOrg[2];
    std::copy(frShL, frShL + 3, shdPrevL);
    shdPrevRt = frRt; shdPrevT = clockT; shdHistOk = true;
}

// Nach der Welt (Maske und Tiefe stehen): Schatten berechnen und auf das Bild legen. Danach ist wieder das Zwischenbild
// der Welt das Ziel und progWorld in Benutzung; der Zustand ist wie nach endChunks.
void Game::shdCompose(const float* mvpWorld, float zNear, float zFar) {
    float inv[16];
    if (!invert4(mvpWorld, inv)) return;
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glActiveTexture(GL_TEXTURE0 + SHD_DEPTH_UNIT); glBindTexture(GL_TEXTURE_2D, shdDepthTex);
    glActiveTexture(GL_TEXTURE0 + SHD_MASK_UNIT); glBindTexture(GL_TEXTURE_2D, shdMask);
    glActiveTexture(GL_TEXTURE0 + SHD_BUF_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    // 1. Schatten je Bildpunkt, halbe Auflösung
    shdHistSwap();
    glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
    glViewport(0, 0, shdW, shdH);
    glUseProgram(progShd);
    syncFromWorld(shdSync);
    shuApply(shuShd);
    glUniformMatrix4fv(uShdInvVP, 1, GL_FALSE, inv);
    glUniform2f(uShdSize, float(fboW), float(fboH));
    glUniform2f(uShdZ, zNear, zFar);
    shdHistUniforms(mvpWorld);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    // 2. auf das Bild der Welt legen
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glViewport(0, 0, fboW, fboH);
    glBindTexture(GL_TEXTURE_2D, shdTex);
    glUseProgram(progShdApply);
    glUniform2f(uShaZ, zNear, zFar);
    glUniform1f(uShaStr, shStrNow);
    atmoLightUniform(false);  // ab 2.28
    glEnable(GL_BLEND);
    glBlendFunc(GL_ZERO, GL_SRC_COLOR);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // zurück zur Welt
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
}

float Game::shadowMaxHeight(float px, float pz) {
    const int bx = int(std::floor(px / 8.f)), bz = int(std::floor(pz / 8.f));
    if (shMaxVer == shMap.version && bx == shMaxX && bz == shMaxZ) return shMaxH;
    shMaxVer = shMap.version; shMaxX = bx; shMaxZ = bz;
    int m = 0;
    const int x0 = int(px) - 130, z0 = int(pz) - 130;
    for (int z = 0; z <= 260; ++z)
        for (int x = 0; x <= 260; ++x) m = std::max<int>(m, shMap.at(x0 + x, z0 + z, 0));
    shMaxH = float(m) + 0.5f;
    return shMaxH;
}

void Game::shadowChunk(int cx, int cz) {  // Höhen eines (neu gebauten) Chunks eintragen
    const Chunk* c = world.find(cx, cz);
    if (!c) return;
    uint8_t col[CX * CZ * shadowmap::HeightMap::BPP];
    shMap.fillChunk(*c, cx, cz, col);
    if (!shTex || shTexFull) return;
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, shTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, (cx * CX) & (shadowmap::N - 1), (cz * CZ) & (shadowmap::N - 1), CX, CZ, GL_RGBA, GL_UNSIGNED_BYTE, col);
    glActiveTexture(GL_TEXTURE0);
}

void Game::shadowUnload(int cx, int cz) {
    if (!shMap.clearChunk(cx, cz) || !shTex || shTexFull) return;
    static const uint8_t zero[CX * CZ * shadowmap::HeightMap::BPP] = {};
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    glBindTexture(GL_TEXTURE_2D, shTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, (cx * CX) & (shadowmap::N - 1), (cz * CZ) & (shadowmap::N - 1), CX, CZ, GL_RGBA, GL_UNSIGNED_BYTE, zero);
    glActiveTexture(GL_TEXTURE0);
}

// Textur anlegen bzw. ganz hochladen und an ihre Einheit binden (nur wenn Schatten gerade gezeichnet werden)
void Game::shadowBind() {
    glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
    if (!shTex) { glGenTextures(1, &shTex); shTexFull = true; }
    glBindTexture(GL_TEXTURE_2D, shTex);
    if (shTexFull) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, shadowmap::N, shadowmap::N, 0, GL_RGBA, GL_UNSIGNED_BYTE, shMap.h.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);  // ab 2.14 weich gefiltert: weiche Schattenränder
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        shTexFull = false;
    }
    glActiveTexture(GL_TEXTURE0);
}

void Game::shuApply(const ShU& u) {
    glUniform1f(u.rt, frRt);
    glUniform3fv(u.rtOrg, 1, frRtOrg);
    glUniform3fv(u.rtBox, 1, frRtBox);
    if (frRtLN > 0) glUniform4fv(u.rtL, RT_LIGHTS, rtLights);
    glUniform1i(u.rtLN, frRtLN);
    glUniform3fv(u.shL, 1, frShL);
    glUniform2fv(u.shPl, 1, frShPl);
    glUniform1f(u.shMaxH, frShMaxH);
    if (u.farP >= 0) glUniform4fv(u.farP, 1, frFarP);  // ab 2.31
}

void Game::rtGatherLights(const V3& cam) {
    struct Cand { float d2, x, y, z, w; };
    static std::vector<Cand> cand;
    cand.clear();
    if (!dead && handLightKind() > 0.f) {
        // das Licht in der Hand: ein Stück neben und vor dem Körper gehalten, damit seine Schatten auch aus der Ich-Sicht
        // zu sehen sind (genau am Auge fielen sie alle hinter die Dinge, die sie werfen); zählt immer als nächste Quelle
        const V3 f = forward();
        const V3 r = normalize(cross(f, V3{0, 1, 0}));
        cand.push_back(Cand{-1.f, pos.x - r.x * 0.38f + f.x * 0.30f, pos.y + 1.30f, pos.z - r.z * 0.38f + f.z * 0.30f, 0.10f});
    }
    const int ccx = World::floorDiv(int(std::floor(cam.x)), CX), ccz = World::floorDiv(int(std::floor(cam.z)), CZ);
    constexpr float R = 30.f;  // so weit entfernte Quellen zählen noch (ihr Licht reicht 13 Blöcke)
    for (int dz = -2; dz <= 2; ++dz)
        for (int dx = -2; dx <= 2; ++dx) {
            const Chunk* c = world.find(ccx + dx, ccz + dz);
            if (!c) continue;
            for (const auto& t : c->torches) {
                const float x = float(t[0]) + 0.5f, y = float(t[1]) + 0.5f, z = float(t[2]) + 0.5f;
                const float d2 = (x - cam.x) * (x - cam.x) + (y - cam.y) * (y - cam.y) + (z - cam.z) * (z - cam.z);
                if (d2 > R * R) continue;
                const uint8_t b = c->get(t[0] - c->cx * CX, t[1], t[2] - c->cz * CZ);
                if (!isLightBlock(b)) continue;
                const bool cube = fullCube(b);  // leuchtet ein ganzer Block (Lampe, Ofen), endet der Strahl vor ihm; eine Fackel leuchtet an ihrer Spitze
                cand.push_back(Cand{d2, x, cube ? y : y + 0.15f, z, cube ? 0.95f : 0.30f});
            }
        }
    const size_t n = std::min(cand.size(), size_t(RT_LIGHTS));
    std::partial_sort(cand.begin(), cand.begin() + long(n), cand.end(), [](const Cand& a, const Cand& b) { return a.d2 < b.d2; });
    rtLightN = int(n);
    for (size_t i = 0; i < size_t(RT_LIGHTS); ++i) {
        const bool on = i < n;
        rtLights[i * 4 + 0] = on ? cand[i].x - rOrg[0] : 0.f; rtLights[i * 4 + 1] = on ? cand[i].y : 0.f;
        rtLights[i * 4 + 2] = on ? cand[i].z - rOrg[2] : 0.f; rtLights[i * 4 + 3] = on ? cand[i].w : 0.f;
    }
}

// neuer Grafik-Kontext: die Texturen sind weg
void Game::rtLoseGL() {
    rtVoxTex = rtCoarseTex = rtLutTex = rtL2Tex = 0; rtLutVer = 0; rtResetSlots();
    rtShapeTex = rtxObjTex = rtxCloudTex = 0; rtShapeVer = 0; rtxCloudCi = 1 << 30; rtxTileCol.ready = false;  // ab 2.24
}

void Game::rtFreeTextures() {
    if (rtVoxTex) { glDeleteTextures(1, &rtVoxTex); glDeleteTextures(1, &rtCoarseTex); glDeleteTextures(1, &rtLutTex); glDeleteTextures(1, &rtL2Tex); }
    if (rtShapeTex) glDeleteTextures(1, &rtShapeTex);
    if (rtxObjTex) glDeleteTextures(1, &rtxObjTex);
    if (rtxCloudTex) glDeleteTextures(1, &rtxCloudTex);
    rtLoseGL();
}

// Texturen anlegen (leer) und an ihre Einheiten binden; dort bleiben sie (alles andere nutzt die Einheiten 0, 1, 5, 6, 7)
void Game::rtEnsureTextures() {
    if (rtVoxTex) return;
    rtVoxExt = rtxProg;  // ab 2.24 ULTRA: zwei Bytes je Block (Code, Form)
    const std::vector<uint8_t> zero(size_t(rt::N) * rt::N * CY * (rtVoxExt ? 2 : 1), 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    auto tex3 = [&](GLuint& t, int unit, int n, int h, bool two = false) {
        glGenTextures(1, &t);
        glActiveTexture(GLenum(GL_TEXTURE0 + unit));
        glBindTexture(GL_TEXTURE_3D, t);
        glTexImage3D(GL_TEXTURE_3D, 0, two ? GL_RG8 : GL_R8, n, n, h, 0, two ? GL_RG : GL_RED, GL_UNSIGNED_BYTE, zero.data());
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    };
    tex3(rtVoxTex, RT_VOX_UNIT, rt::N, CY, rtVoxExt);
    tex3(rtCoarseTex, RT_COARSE_UNIT, rt::N / rt::BRICK, CY / rt::BRICK);
    tex3(rtL2Tex, RT_L2_UNIT, rt::N / 16, CY / 16);
    glGenTextures(1, &rtLutTex);
    glActiveTexture(GL_TEXTURE0 + RT_LUT_UNIT);
    glBindTexture(GL_TEXTURE_2D, rtLutTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, rtVoxExt ? 8 : 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (rtVoxExt) {  // ab 2.24 Tabelle der Formen
        glGenTextures(1, &rtShapeTex);
        glActiveTexture(GL_TEXTURE0 + RT_SHAPE_UNIT);
        glBindTexture(GL_TEXTURE_2D, rtShapeTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 256, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        rtShapeVer = 0;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glActiveTexture(GL_TEXTURE0);
    rtLutVer = 0;
    rtResetSlots();
}

// einen Chunk übertragen (c) bzw. seine Stelle leeren (nullptr)
void Game::rtWrite(int cx, int cz, const Chunk* c) {
    static uint8_t vox[rt::VOX_BYTES * 2], coarse[rt::COARSE_BYTES];
    static const std::vector<uint8_t> zero(size_t(rt::VOX_BYTES) * 2, 0);
    const uint8_t *v = zero.data(), *q = zero.data();
    if (c && rtVoxExt) {  // ab 2.24 ULTRA: mit Formen; Nachbarn (Ecktreppen, Zäune, Scheiben) aus der Welt
        rt::fillChunkX(*c, rtMats, rtShapes, [this](int x, int y, int z) { return world.get(x, y, z); },
                       [this](int x, int y, int z) { return int(world.getMeta(x, y, z)); }, vox, coarse);
        v = vox; q = coarse;
    } else if (c) { rt::fillChunk(*c, rtMats, vox, coarse); v = vox; q = coarse; }
    const int x0 = (cx * CX) & (rt::N - 1), z0 = (cz * CZ) & (rt::N - 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glActiveTexture(GL_TEXTURE0 + RT_VOX_UNIT);
    glBindTexture(GL_TEXTURE_3D, rtVoxTex);
    glTexSubImage3D(GL_TEXTURE_3D, 0, x0, z0, 0, CX, CZ, CY, rtVoxExt ? GL_RG : GL_RED, GL_UNSIGNED_BYTE, v);
    glActiveTexture(GL_TEXTURE0 + RT_COARSE_UNIT);
    glBindTexture(GL_TEXTURE_3D, rtCoarseTex);
    glTexSubImage3D(GL_TEXTURE_3D, 0, x0 / rt::BRICK, z0 / rt::BRICK, 0, CX / rt::BRICK, CZ / rt::BRICK, CY / rt::BRICK, GL_RED, GL_UNSIGNED_BYTE, q);
    {   // ab 2.20 dritte Stufe: je 16 Blöcke Höhe der größte Wert des groben Gitters im ganzen Chunk
        static_assert(CX == 16 && CZ == 16 && rt::BRICK == 4 && CY % 16 == 0, "eine Zelle der dritten Stufe je Chunk und 16 Blöcken Höhe");
        uint8_t l2[CY / 16];
        for (int j = 0; j < CY / 16; ++j) {
            uint8_t mx = 0;
            for (int i = 0; i < 4 * 16; ++i) mx = std::max(mx, q[size_t(j) * 64 + size_t(i)]);
            l2[j] = mx;
        }
        glActiveTexture(GL_TEXTURE0 + RT_L2_UNIT);
        glBindTexture(GL_TEXTURE_3D, rtL2Tex);
        glTexSubImage3D(GL_TEXTURE_3D, 0, x0 / 16, z0 / 16, 0, 1, 1, CY / 16, GL_RED, GL_UNSIGNED_BYTE, l2);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glActiveTexture(GL_TEXTURE0);
    rt::Slot& sl = rtSlots[rt::slotIndex(cx, cz)];
    sl.cx = cx; sl.cz = cz; sl.state = c ? 2 : 1;
    sl.uid = c ? c->uid : 0u; sl.seq = c ? c->modSeq : 0u;
    ++rtUploads;
}

// der Chunk hat ein neues Mesh oder ist nicht mehr gezeichnet: seine Stelle beim nächsten rtUpdate prüfen (übertragen wird
// nur, wenn sich seine Blöcke geändert haben; ein neues Mesh entsteht auch bei anderem Licht)
void Game::rtDirty(int cx, int cz) {
    rt::Slot& sl = rtSlots[rt::slotIndex(cx, cz)];
    if (sl.cx == cx && sl.cz == cz && sl.state == 2) sl.state = 3;
    else if (sl.cx == cx && sl.cz == cz && sl.state == 1) sl.state = 0;
}

// einmal je Bild, ganz am Anfang des Zeichnens (vor dem ersten Zeichenaufruf: eine Textur mitten im Bild zu ändern zwingt die
// Grafikeinheit, das angefangene Bild zu unterbrechen). true = im Bereich der Strahlen stimmt jede Stelle (sonst dieses Bild
// ohne Strahlen)
bool Game::rtUpdate(int pcx, int pcz) {
    if (rtVoxTex && rtVoxExt != rtxProg) rtFreeTextures();  // ab 2.24 andere Stufe: andere Daten
    if (rtMats.ext != rtxProg) { rtMats.reset(rtxProg); rtShapes.reset(); rtResetSlots(); }
    rtEnsureTextures();
    const int R = rt::REACH + 1;
    int budget = mode == Mode::LOADING ? 40 : rtBehind ? 14 : 6;  // (ab 2.33 beim Laden 40)
    rtLeft = 0;  // ab 2.32 beim Aufholen 14 statt 28 Chunks je Bild (der Einstieg in eine Welt ruckelte stark)
    bool complete = true;
    for (int ring = 0; ring <= R; ++ring)
        for (int dz = -ring; dz <= ring; ++dz)
            for (int dx = -ring; dx <= ring; ++dx) {
                if (std::max(std::abs(dx), std::abs(dz)) != ring) continue;
                const int cx = pcx + dx, cz = pcz + dz;
                rt::Slot& sl = rtSlots[rt::slotIndex(cx, cz)];
                const bool mine = sl.cx == cx && sl.cz == cz;
                const Chunk* c = world.find(cx, cz);
                const bool have = c && gpu.count(ckey(cx, cz)) != 0;  // erst mit Mesh: so erscheinen Block und Schatten zusammen
                if (mine && ((sl.state == 2 && have) || (sl.state == 1 && !have))) continue;
                if (mine && sl.state == 3 && have && sl.uid == c->uid && sl.seq == c->modSeq) { sl.state = 2; continue; }  // nur das Licht war neu
                const bool urgent = mine && sl.state == 3 && have;  // Block gesetzt oder abgebaut: noch in diesem Bild
                if (!urgent) {
                    if (budget <= 0) { if (ring <= rt::REACH) { complete = false; ++rtLeft; } continue; }
                    --budget;
                }
                rtWrite(cx, cz, have ? c : nullptr);
            }
    rtBehind = !complete;
    if (rtLutVer != rtMats.version) {  // neue Materialien: Tabelle der Kacheln neu
        static std::vector<uint8_t> px;
        if (rtVoxExt) {  // ab 2.24 ULTRA: dazu Leuchten, Glanz und mittlere Farben
            if (!rtxTileCol.ready && !atlasPx.empty()) rtxTileCol.build(atlasPx);
            rtMats.lutX(px, rtxTileCol.ready ? &rtxTileCol : nullptr);
            rtxGlossMats = false;
            for (const rt::Material& m : rtMats.list) if (m.gloss) rtxGlossMats = true;
        } else rtMats.lut(px);
        glActiveTexture(GL_TEXTURE0 + RT_LUT_UNIT);
        glBindTexture(GL_TEXTURE_2D, rtLutTex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, rtVoxExt ? 8 : 4, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glActiveTexture(GL_TEXTURE0);
        rtLutVer = rtMats.version;
    }
    if (rtVoxExt && rtShapeVer != rtShapes.version) {  // ab 2.24 neue Formen
        static std::vector<uint8_t> px;
        rtShapes.table(px);
        glActiveTexture(GL_TEXTURE0 + RT_SHAPE_UNIT);
        glBindTexture(GL_TEXTURE_2D, rtShapeTex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 16, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glActiveTexture(GL_TEXTURE0);
        rtShapeVer = rtShapes.version;
    }
    return complete;
}

Game::RtxU Game::rtxULookup(GLuint prog) {
    RtxU u;
    u.obS = glGetUniformLocation(prog, "u_obS"); u.obI = glGetUniformLocation(prog, "u_obI"); u.obN = glGetUniformLocation(prog, "u_obN");
    u.cloud = glGetUniformLocation(prog, "u_cloud"); u.cloudCol = glGetUniformLocation(prog, "u_cloudCol");
    glUniform1i(glGetUniformLocation(prog, "u_rtShape"), RT_SHAPE_UNIT);
    glUniform1i(glGetUniformLocation(prog, "u_obTex"), RTX_OBJ_UNIT);
    glUniform1i(glGetUniformLocation(prog, "u_cloudTex"), RTX_CLOUD_UNIT);
    return u;
}

void Game::rtxUApply(const RtxU& u) {
    if (rtxObN > 0) { glUniform4fv(u.obS, RTX_GROUPS, rtxObS); glUniform4fv(u.obI, RTX_GROUPS, rtxObI); }
    glUniform1i(u.obN, rtxObN);
    glUniform4fv(u.cloud, 1, rtxCloudU);
    glUniform3fv(u.cloudCol, 1, rtxCloudC);
}

void Game::rtxFreePrograms() {
    for (GLuint* pr : {&progRtxGi, &progRtxBlur, &progRtxRefl, &progRtxShaft}) { if (*pr) glDeleteProgram(*pr); *pr = 0; }
    rtxGiSync.clear();
}

// die weiteren Programme der Stufe ULTRA (lib = Kopf und Schattenfunktionen des Welt-Shaders). false = nicht möglich
bool Game::rtxBuildPrograms(const std::string& lib) {
    GLint units = 0;
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &units);
    if (units <= RTX_SCENE_UNIT) return false;
    const std::string gi = lib + RTX_DECL + FAR_LIB + RTX_LIB + RTX_GI_MAIN;  // (ab 2.31: FAR_LIB ohne DVH_FAR = leere Fassung)
    progRtxGi = buildProgram(BLIT_VS, gi.c_str());
    progRtxBlur = buildProgram(BLIT_VS, RTX_BLUR_FS);
    progRtxRefl = buildProgram(BLIT_VS, RTX_REFL_FS);
    progRtxShaft = buildProgram(BLIT_VS, RTX_SHAFT_FS);
    for (GLuint pr : {progRtxGi, progRtxBlur, progRtxRefl, progRtxShaft}) {
        GLint ok = 0;
        if (pr) glGetProgramiv(pr, GL_LINK_STATUS, &ok);
        if (!ok) return false;
    }
    glUseProgram(progRtxGi);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_gDepth"), SHD_DEPTH_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_gMask"), SHD_MASK_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_shMap"), SHADOW_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_rtVox"), RT_VOX_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_rtCoarse"), RT_COARSE_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_rtL2"), RT_L2_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_rtLut"), RT_LUT_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_tex"), 0);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_hist"), RTX_HIST_UNIT);
    glUniform1i(glGetUniformLocation(progRtxGi, "u_histAux"), RTX_HISTAUX_UNIT);
    (void)rtxULookup(progRtxGi);
    shuGi = shuLookup(progRtxGi);
    uGiInvVP = glGetUniformLocation(progRtxGi, "u_invVP"); uGiPrevVP = glGetUniformLocation(progRtxGi, "u_prevVP");
    uGiSize = glGetUniformLocation(progRtxGi, "u_gSize"); uGiZ = glGetUniformLocation(progRtxGi, "u_zNF");
    uGiFrame = glGetUniformLocation(progRtxGi, "u_frame"); uGiSun = glGetUniformLocation(progRtxGi, "u_sunCol"); uGiAmb = glGetUniformLocation(progRtxGi, "u_ambCol");
    uGiUw = glGetUniformLocation(progRtxGi, "u_uw");
    uGiFog = glGetUniformLocation(progRtxGi, "u_fog");  // ab 2.28
    glUseProgram(progRtxBlur);
    glUniform1i(glGetUniformLocation(progRtxBlur, "u_gi"), RTX_GIRAW_UNIT);
    glUniform1i(glGetUniformLocation(progRtxBlur, "u_giAux"), RTX_GIAUX_UNIT);
    uBlurK = glGetUniformLocation(progRtxBlur, "u_blur"); uBlurDir = glGetUniformLocation(progRtxBlur, "u_dir");
    uBlurRay[0] = glGetUniformLocation(progRtxBlur, "u_ray0"); uBlurRay[1] = glGetUniformLocation(progRtxBlur, "u_rayX");
    uBlurRay[2] = glGetUniformLocation(progRtxBlur, "u_rayY");
    glUseProgram(progRtxRefl);
    glUniform1i(glGetUniformLocation(progRtxRefl, "u_gMask"), SHD_MASK_UNIT);
    glUniform1i(glGetUniformLocation(progRtxRefl, "u_refl"), RTX_REFL_UNIT);
    glUseProgram(progRtxShaft);
    glUniform1i(glGetUniformLocation(progRtxShaft, "u_gi"), RTX_GI_UNIT);
    uShaftCol = glGetUniformLocation(progRtxShaft, "u_shaftCol");
    return true;
}

void Game::rtxLoseTargets() {
    rtxReflTex = rtxBlurTex = rtxBlurFbo = rtxBlur2Tex = rtxBlur2Fbo = rtxSceneTex = rtxSceneFbo = 0;
    for (int i = 0; i < 2; ++i) rtxGiTex[i] = rtxAuxTex[i] = rtxGiFbo[i] = 0;
    rtxQW = rtxQH = 0; rtxHistOk = false; rtxPrevValid = false;
}

void Game::rtxFreeTargets() {
    if (rtxReflTex && shdFbo) {  // (hängt am Schattenbild)
        glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, 0, 0);
        static const GLenum one[1] = {GL_COLOR_ATTACHMENT0};
        glDrawBuffers(1, one);
    }
    for (GLuint* t : {&rtxReflTex, &rtxGiTex[0], &rtxGiTex[1], &rtxAuxTex[0], &rtxAuxTex[1], &rtxBlurTex, &rtxBlur2Tex, &rtxSceneTex}) if (*t) glDeleteTextures(1, t);
    for (GLuint* f : {&rtxGiFbo[0], &rtxGiFbo[1], &rtxBlurFbo, &rtxBlur2Fbo, &rtxSceneFbo}) if (*f) glDeleteFramebuffers(1, f);
    rtxLoseTargets();
}

// Zwischenbilder für ein Bild der Größe w x h (shdW, shdH und shdFbo stehen schon). false = nicht möglich
bool Game::rtxCreateTargets(int w, int h) {
    auto tex2d = [](GLuint& t, int tw, int th, GLenum filter) {
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GLint(filter));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GLint(filter));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    };
    static const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    tex2d(rtxReflTex, shdW, shdH, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, rtxReflTex, 0);
    glDrawBuffers(2, both);
    bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    rtxQW = (w + 3) / 4; rtxQH = (h + 3) / 4;
    for (int i = 0; i < 2; ++i) {
        tex2d(rtxGiTex[i], rtxQW, rtxQH, GL_LINEAR);
        tex2d(rtxAuxTex[i], rtxQW, rtxQH, GL_LINEAR);  // (ab 2.26 gemittelt lesbar, für RTX_APPLY_FS; alle anderen lesen einzelne Bildpunkte)
        glGenFramebuffers(1, &rtxGiFbo[i]);
        glBindFramebuffer(GL_FRAMEBUFFER, rtxGiFbo[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rtxGiTex[i], 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, rtxAuxTex[i], 0);
        glDrawBuffers(2, both);
        ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glClearColor(0.f, 0.f, 0.f, 0.f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    tex2d(rtxBlurTex, rtxQW, rtxQH, GL_LINEAR);
    glGenFramebuffers(1, &rtxBlurFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rtxBlurFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rtxBlurTex, 0);
    ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glClear(GL_COLOR_BUFFER_BIT);
    tex2d(rtxBlur2Tex, rtxQW, rtxQH, GL_LINEAR);  // ab 2.26
    glGenFramebuffers(1, &rtxBlur2Fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rtxBlur2Fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rtxBlur2Tex, 0);
    ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glClear(GL_COLOR_BUFFER_BIT);
    tex2d(rtxSceneTex, shdW, shdH, GL_LINEAR);
    glGenFramebuffers(1, &rtxSceneFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rtxSceneFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rtxSceneTex, 0);
    ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    rtxHistOk = false; rtxCur = 0;
    return ok;
}

void Game::rtxCollectObjects(const V3& cam, float orgX, float orgZ) {
    rtxObN = 0; rtxObBoxes = 0;
    rtxObMobs.clear();
    if (!rtxObjOn) return;
    static std::vector<Vertex> scratch;
    static std::vector<RtBox> boxes;
    struct G { size_t b0, b1; bool self; };
    static std::vector<G> groups;
    boxes.clear(); groups.clear();
    auto close = [&](size_t b0, bool self) {
        // (Mitspieler: mpPeerMeshes baut alle in einem Zug; getrennt werden sie an group)
        size_t a = b0;
        while (a < boxes.size()) {
            size_t e = a + 1;
            while (e < boxes.size() && boxes[e].group == boxes[a].group) ++e;
            if (int(groups.size()) < RTX_GROUPS) groups.push_back({a, std::min(e, a + size_t(RTX_GROUP_BOXES)), self});
            a = e;
        }
    };
    g_rtBoxGroup = 0;
    if (!dead && !wearsAcc(ACC_VEIL)) {  // die eigene Figur (auch in der Ich-Sicht: ihr Schatten, ihr Spiegelbild)
        float light, torchL, blueL;
        approxLight(pos.x, pos.y + 1.f, pos.z, light, torchL, blueL);
        PlayerPose dposeBuf;
        const PlayerPose* dpose = dancePoseNow(dposeBuf);
        const bool holding = !dpose && !inv.slots[selected].empty();
        const size_t b0 = boxes.size();
        scratch.clear();
        g_rtBoxSink = &boxes;
        playerMesh(pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, scratch, torchL, holding, dpose);
        g_rtBoxSink = nullptr;
        close(b0, true);
    }
    if (mpActive()) {
        const size_t b0 = boxes.size();
        scratch.clear();
        g_rtBoxSink = &boxes;
        mpPeerMeshes(scratch, 48.f, nullptr);
        g_rtBoxSink = nullptr;
        close(b0, false);
    }
    for (const Balloon& b : balloons) {  // Heißluftballons und Flöße
        const float dx = b.x - cam.x, dz = b.z - cam.z;
        if (dx * dx + dz * dz > 48.f * 48.f || int(groups.size()) >= RTX_GROUPS) continue;
        const size_t b0 = boxes.size();
        scratch.clear();
        ++g_rtBoxGroup;
        g_rtBoxSink = &boxes;
        if (b.isRaft()) {
            static const uint8_t LOGS[WOOD_TYPES] = {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG};
            static const uint8_t PLK[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};
            const int w = std::min(WOOD_TYPES - 1, int(b.wood));
            raftMesh(b, raftBob(b), raftRoll(b), tileFor(LOGS[w], 0), tileFor(LOGS[w], 2), tileFor(PLK[w], 0), TILE_RAFT_SAIL, 1.f, scratch);
        } else balloonMesh(b, float(clockT), 1.f, scratch);
        g_rtBoxSink = nullptr;
        close(b0, false);
    }
    {   // Tiere: die nächsten zuerst
        static std::vector<std::pair<float, const Mob*>> near;
        near.clear();
        for (const Mob& m0 : mobs) {
            if (m0.type == MOB_GHOST || m0.vanish >= 0.f) continue;  // Geister werfen keinen Schatten
            const float dx = m0.x - cam.x, dy = m0.y - cam.y, dz = m0.z - cam.z, d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < 48.f * 48.f) near.push_back({d2, &m0});
        }
        std::sort(near.begin(), near.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& nm : near) {
            if (int(groups.size()) >= RTX_GROUPS) break;
            const Mob m = interpMob(*nm.second);
            float light, torchL, blueL;
            mobLight(*nm.second, m, light, torchL, blueL);
            const size_t b0 = boxes.size();
            scratch.clear();
            ++g_rtBoxGroup;
            g_rtBoxSink = &boxes;
            mobMesh(m, float(clockT), light, scratch, torchL);
            g_rtBoxSink = nullptr;
            if (boxes.size() > b0) { close(b0, false); rtxObMobs.push_back(nm.second); }
        }
    }
    if (groups.empty()) return;
    static std::vector<float> px;
    px.assign(size_t(8) * RTX_BOX_ROWS * 4, 0.f);
    int row = 0;
    for (const G& g : groups) {
        if (row + int(g.b1 - g.b0) > RTX_BOX_ROWS) break;
        const int start = row;
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (size_t bi = g.b0; bi < g.b1; ++bi) {
            RtBox r = boxes[bi];
            r.o[0] -= orgX; r.o[2] -= orgZ;
            // flache Teile (Flügel, Ohren) bekommen eine kleine Dicke
            float* E[3] = {r.u, r.v, r.w};
            for (int k = 0; k < 3; ++k) {
                const float len = std::sqrt(E[k][0] * E[k][0] + E[k][1] * E[k][1] + E[k][2] * E[k][2]);
                if (len >= 0.02f) continue;
                const float* a = E[(k + 1) % 3]; const float* b = E[(k + 2) % 3];
                float c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
                const float cl = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
                if (cl < 1e-9f) { c[0] = 0.f; c[1] = 1.f; c[2] = 0.f; } else { c[0] /= cl; c[1] /= cl; c[2] /= cl; }
                for (int q = 0; q < 3; ++q) { E[k][q] = c[q] * 0.04f; r.o[q] -= c[q] * 0.02f; }
            }
            const float a = r.u[0], b = r.v[0], c = r.w[0], d = r.u[1], e = r.v[1], f = r.w[1], gg = r.u[2], h = r.v[2], i = r.w[2];
            const float det = a * (e * i - f * h) - b * (d * i - f * gg) + c * (d * h - e * gg);
            if (std::fabs(det) < 1e-9f) continue;
            const float id = 1.f / det;
            const float R[3][3] = {{(e * i - f * h) * id, -(b * i - c * h) * id, (b * f - c * e) * id},
                                   {-(d * i - f * gg) * id, (a * i - c * gg) * id, -(a * f - c * d) * id},
                                   {(d * h - e * gg) * id, -(a * h - b * gg) * id, (a * e - b * d) * id}};
            float* t = &px[size_t(row) * 8 * 4];
            for (int k = 0; k < 3; ++k) {
                t[k * 4] = R[k][0]; t[k * 4 + 1] = R[k][1]; t[k * 4 + 2] = R[k][2];
                t[k * 4 + 3] = -(R[k][0] * r.o[0] + R[k][1] * r.o[1] + R[k][2] * r.o[2]);
            }
            t[12] = float(r.tile[0]); t[13] = float(r.tile[1]); t[14] = float(r.tile[2]); t[15] = float(r.tile[3]);
            t[16] = float(r.tile[4]); t[17] = float(r.tile[5]); t[18] = r.texel; t[19] = float(r.anchor) + (r.flipU ? 4.f : 0.f);
            t[20] = r.dim[0]; t[21] = r.dim[1]; t[22] = r.dim[2]; t[23] = 0.f;
            for (int cn = 0; cn < 8; ++cn)
                for (int q = 0; q < 3; ++q) {
                    const float v = r.o[q] + ((cn & 1) ? r.u[q] : 0.f) + ((cn & 2) ? r.v[q] : 0.f) + ((cn & 4) ? r.w[q] : 0.f);
                    lo[q] = std::min(lo[q], v); hi[q] = std::max(hi[q], v);
                }
            ++row;
        }
        if (row == start) continue;
        const float cx = (lo[0] + hi[0]) * 0.5f, cy = (lo[1] + hi[1]) * 0.5f, cz = (lo[2] + hi[2]) * 0.5f;
        const float rad = 0.5f * std::sqrt((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2])) + 0.05f;
        float* S = &rtxObS[rtxObN * 4];
        float* I = &rtxObI[rtxObN * 4];
        S[0] = cx; S[1] = cy; S[2] = cz; S[3] = rad;
        I[0] = float(start); I[1] = float(row - start); I[2] = 1.f; I[3] = g.self ? 1.f : 0.f;
        ++rtxObN;
    }
    rtxObBoxes = row;
    glActiveTexture(GL_TEXTURE0 + RTX_OBJ_UNIT);
    if (!rtxObjTex) {
        glGenTextures(1, &rtxObjTex);
        glBindTexture(GL_TEXTURE_2D, rtxObjTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 8, RTX_BOX_ROWS, 0, GL_RGBA, GL_FLOAT, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glBindTexture(GL_TEXTURE_2D, rtxObjTex);
        if (row > 0) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 8, row, GL_RGBA, GL_FLOAT, px.data());
    }
    glActiveTexture(GL_TEXTURE0);
}

void Game::rtxCloudUpdate(const daynight::State& ds, float orgX, float orgZ) {
    const double wind = clockT * double(clouds::WIND);
    const int ci = (int)std::floor((double(pos.x) - wind) / clouds::CELL), cj = (int)std::floor(pos.z / clouds::CELL);
    glActiveTexture(GL_TEXTURE0 + RTX_CLOUD_UNIT);
    if (!rtxCloudTex || std::abs(ci - rtxCloudCi) > 20 || std::abs(cj - rtxCloudCj) > 20 || world.seed() != rtxCloudSeed || (fxCloudsOn && !atmoCellTex)) {
        rtxCloudCi = ci; rtxCloudCj = cj; rtxCloudSeed = world.seed();
        static std::vector<uint8_t> px;
        px.assign(128 * 128, 0);
        for (int j = -64; j < 64; ++j)
            for (int i = -64; i < 64; ++i)
                px[size_t((cj + j) & 127) * 128 + size_t((ci + i) & 127)] = clouds::cloudAt(ci + i, cj + j, rtxCloudSeed ^ 0xC10D5u) ? 255 : 0;
        if (!rtxCloudTex) {
            glGenTextures(1, &rtxCloudTex);
            glBindTexture(GL_TEXTURE_2D, rtxCloudTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        } else glBindTexture(GL_TEXTURE_2D, rtxCloudTex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 128, 0, GL_RED, GL_UNSIGNED_BYTE, px.data());
        if (fxCloudsOn) {  // ab 2.29 WOLKEN: REALISTISCH: dieselben Zellen geglättet (jede mit ihren acht Nachbarn): runde
            // Wolken statt Kästen, und einzelne Zellen für sich ergeben keine Wolke mehr
            static std::vector<uint8_t> sm;
            sm.assign(128 * 128, 0);
            for (int j = 0; j < 128; ++j)
                for (int i = 0; i < 128; ++i) {
                    int sum = 0;
                    for (int dj = -1; dj <= 1; ++dj)
                        for (int di = -1; di <= 1; ++di)
                            sum += (px[size_t((j + dj) & 127) * 128 + size_t((i + di) & 127)] ? 1 : 0) * (2 - std::abs(di)) * (2 - std::abs(dj));
                    sm[size_t(j) * 128 + size_t(i)] = uint8_t(sum * 255 / 16);
                }
            glActiveTexture(GL_TEXTURE0 + ATMO_CELL_UNIT);
            if (!atmoCellTex) {
                glGenTextures(1, &atmoCellTex);
                glBindTexture(GL_TEXTURE_2D, atmoCellTex);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            } else glBindTexture(GL_TEXTURE_2D, atmoCellTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128, 128, 0, GL_RED, GL_UNSIGNED_BYTE, sm.data());
            glActiveTexture(GL_TEXTURE0 + RTX_CLOUD_UNIT);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    } else glBindTexture(GL_TEXTURE_2D, rtxCloudTex);
    glActiveTexture(GL_TEXTURE0);
    // Zeichenkoordinaten -> Wolkenraum (die Wolken ziehen mit dem Wind nach +X); kleine Zahlen: modulo 1024 Blöcke
    const double span = 128.0 * double(clouds::CELL);
    double ox = std::fmod(double(orgX) - wind, span), oz = std::fmod(double(orgZ), span);
    if (ox < 0) ox += span;
    if (oz < 0) oz += span;
    const bool on = rtxCloudOn && !lowPerf && !sulfurView;
    rtxCloudU[0] = float(ox); rtxCloudU[1] = float(oz); rtxCloudU[2] = on ? 0.82f + 0.14f * wxHide : 0.f; rtxCloudU[3] = clouds::BASE_Y;
    const float* tc = rtxTileCol.ready ? rtxTileCol.of(TILE_CLOUD) : nullptr;
    for (int k = 0; k < 3; ++k) rtxCloudC[k] = (tc ? tc[k] : 0.95f) * (0.17f + 0.83f * ds.amb[k]) * 0.92f * wxCloud;
}

// ----- die Durchgänge -----
// Nach der Welt (statt shdCompose): Schatten, Spiegelungen glänzender Flächen, zurückgeworfenes Licht berechnen und auf das
// Bild legen. full = in diesem Bild mit allem (rtxNow); sonst nur die Schatten der Einstellung SCHATTEN (Höhenkarte).
void Game::rtxCompose(const float* mvpWorld, float zNear, float zFar, bool full, bool underWater) {
    float inv[16];
    if (!invert4(mvpWorld, inv)) return;
    // ab 2.26 Blickstrahlen (RTX_BLUR_FS, RTX_APPLY_FS): Lage eines Bildpunkts (x, y) in der Entfernung 1, von der Kamera
    // aus gesehen, = ray[0] + ray[1] * x + ray[2] * y. Mal der Entfernung des Bildpunkts ergibt das seine Lage: daran
    // erkennen die beiden Programme, ob zwei Bildpunkte auf derselben Ebene liegen.
    float ray[3][3] = {};
    {
        auto unproj = [&inv](float x, float y, float z, float* out) {
            float hv[4];
            for (int r = 0; r < 4; ++r) hv[r] = inv[r] * x + inv[4 + r] * y + inv[8 + r] * z + inv[12 + r];
            const float iw = std::fabs(hv[3]) > 1e-20f ? 1.f / hv[3] : 0.f;
            for (int k = 0; k < 3; ++k) out[k] = hv[k] * iw;
        };
        float pn[3], pf[3], p00[3], p10[3], p01[3];
        unproj(0.f, 0.f, -1.f, pn); unproj(0.f, 0.f, 1.f, pf);
        unproj(-1.f, -1.f, 1.f, p00); unproj(1.f, -1.f, 1.f, p10); unproj(-1.f, 1.f, 1.f, p01);
        const float kn = zNear / std::max(zFar - zNear, 1e-6f), izf = 1.f / std::max(zFar, 1e-6f);
        for (int k = 0; k < 3; ++k) {
            const float camK = pn[k] - (pf[k] - pn[k]) * kn;  // Kamera: dort treffen sich die Strahlen
            ray[0][k] = (p00[k] - camK) * izf;
            ray[1][k] = (p10[k] - p00[k]) * izf / float(std::max(fboW, 1));
            ray[2][k] = (p01[k] - p00[k]) * izf / float(std::max(fboH, 1));
        }
    }
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    if (wavesOn) ripBind();
    glActiveTexture(GL_TEXTURE0 + SHD_DEPTH_UNIT); glBindTexture(GL_TEXTURE_2D, shdDepthTex);
    glActiveTexture(GL_TEXTURE0 + SHD_MASK_UNIT); glBindTexture(GL_TEXTURE_2D, shdMask);
    glActiveTexture(GL_TEXTURE0 + RTX_REFL_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + RTX_GI_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + RTX_SCENE_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0 + SHD_BUF_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    // 1. Schatten und Spiegelungen je Bildpunkt, halbe Auflösung
    shdHistSwap();
    glBindFramebuffer(GL_FRAMEBUFFER, shdFbo);
    glViewport(0, 0, shdW, shdH);
    glUseProgram(progShd);
    syncFromWorld(shdSync);
    shuApply(shuShd);
    rtxUApply(rtxUShd);
    glUniformMatrix4fv(uShdInvVP, 1, GL_FALSE, inv);
    glUniform2f(uShdSize, float(fboW), float(fboH));
    glUniform2f(uShdZ, zNear, zFar);
    shdHistUniforms(mvpWorld);
    glUniform1f(uRxHand, (!dead && handLightKind() > 0.f) ? 1.f : 0.f);
    const float wet = (full && rtxReflOn) ? std::max(0.f, std::min(1.f, wx.local[weather::RAIN] * 1.4f)) : 0.f;
    const bool gloss = full && rtxReflOn && (rtxGlossMats || wet > 0.f);
    glUniform1f(uRxWet, wet);
    glUniform1f(uRxGloss, gloss ? 1.f : 0.f);
    glUniform1f(uRxCaust, (full && rtxCaustOn) ? shStrNow : 0.f);
    glUniform1f(uRxRip, wavesOn ? 1.f : 0.f);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    // 2. zurückgeworfenes Licht und Lichtstrahlen, ein Viertel der Auflösung; 3. glätten
    const bool fogRays = full && atmoFogRaysWanted();  // ab 2.28 NEBEL: Schatten im Nebel statt der Lichtstrahlen
    const bool gi = full && (rtxGiOn || rtxShaftNow > 0.f || fogRays) && rtxGiFbo[0] != 0;
    if (gi) {
        const int cur = rtxCur, prev = 1 - rtxCur;
        glBindFramebuffer(GL_FRAMEBUFFER, rtxGiFbo[cur]);
        glViewport(0, 0, rtxQW, rtxQH);
        glActiveTexture(GL_TEXTURE0 + RTX_HIST_UNIT); glBindTexture(GL_TEXTURE_2D, rtxGiTex[prev]);
        glActiveTexture(GL_TEXTURE0 + RTX_HISTAUX_UNIT); glBindTexture(GL_TEXTURE_2D, rtxAuxTex[prev]);
        glActiveTexture(GL_TEXTURE0 + RTX_GIRAW_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0 + RTX_GIAUX_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
        glUseProgram(progRtxGi);
        syncFromWorld(rtxGiSync);
        shuApply(shuGi);
        glUniformMatrix4fv(uGiInvVP, 1, GL_FALSE, inv);
        float prevVP[16];
        const bool hist = rtxHistOk && rtxPrevValid;
        if (hist) {  // Zeichenkoordinaten dieses Bildes -> Bildschirm des letzten (der Bezugspunkt kann gewandert sein)
            float T[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, rOrg[0] - rtxPrevOrg[0], 0.f, rOrg[2] - rtxPrevOrg[2], 1};
            mul(prevVP, rtxPrevMvp, T);
        } else std::copy(mvpWorld, mvpWorld + 16, prevVP);
        glUniformMatrix4fv(uGiPrevVP, 1, GL_FALSE, prevVP);
        glUniform2f(uGiSize, float(fboW), float(fboH));
        glUniform2f(uGiZ, zNear, zFar);
        glUniform4f(uGiFrame, float(rtxFrame & 1023u), hist ? std::max(1.f, std::min(rtxGiN, 250.f)) : 0.f, (rtxShaftNow > 0.f || fogRays) ? 1.f : 0.f, rtxGiOn ? 1.f : 0.f);
        glUniform4f(uGiFog, fogRays ? 1.f : 0.f, atmoFogA, atmoFogInvH, atmoFogBase);
        glUniform3fv(uGiSun, 1, rtxSunCol);
        glUniform3fv(uGiAmb, 1, rtxAmbCol);
        glUniform1f(uGiUw, underWater ? 1.f : 0.f);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glActiveTexture(GL_TEXTURE0 + RTX_HIST_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0 + RTX_HISTAUX_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0 + RTX_GIAUX_UNIT); glBindTexture(GL_TEXTURE_2D, rtxAuxTex[cur]);
        glUseProgram(progRtxBlur);
        for (int k = 0; k < 3; ++k) glUniform3fv(uBlurRay[k], 1, ray[k]);
        // ab 2.26 zwei Durchgänge: 15 Stützstellen nebeneinander (in rtxBlurTex), dann 15 übereinander (in rtxBlur2Tex)
        glActiveTexture(GL_TEXTURE0 + RTX_GIRAW_UNIT);
        glUniform4f(uBlurK, 7.f, 1.f, 1.f, 0.f);
        for (int pass = 0; pass < 2; ++pass) {
            glBindFramebuffer(GL_FRAMEBUFFER, pass ? rtxBlur2Fbo : rtxBlurFbo);
            glBindTexture(GL_TEXTURE_2D, pass ? rtxBlurTex : rtxGiTex[cur]);
            glUniform2f(uBlurDir, pass ? 0.f : 1.f, pass ? 1.f : 0.f);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
        rtxCur = prev;
        rtxHistOk = true;
        std::copy(mvpWorld, mvpWorld + 16, rtxPrevMvp);
        rtxPrevOrg[0] = rOrg[0]; rtxPrevOrg[2] = rOrg[2];
        rtxPrevValid = true;
        ++rtxFrame;
    } else rtxHistOk = false;
    // 4. auf das Bild der Welt legen
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glViewport(0, 0, fboW, fboH);
    glActiveTexture(GL_TEXTURE0 + SHD_BUF_UNIT); glBindTexture(GL_TEXTURE_2D, shdTex);
    glActiveTexture(GL_TEXTURE0 + RTX_REFL_UNIT); glBindTexture(GL_TEXTURE_2D, rtxReflTex);
    glActiveTexture(GL_TEXTURE0 + RTX_GI_UNIT); glBindTexture(GL_TEXTURE_2D, rtxBlur2Tex);
    glUseProgram(progShdApply);
    for (int k = 0; k < 3; ++k) glUniform3fv(uShaRay[k], 1, ray[k]);
    glUniform2f(uShaZ, zNear, zFar);
    glUniform1f(uShaStr, full ? rtxShadowStr() : shStrNow);
    atmoLightUniform(true);  // ab 2.28
    glUniform3f(uRxGiK, (gi && rtxGiOn) ? rtxGiK : 0.f, full ? 0.9f : 0.f, 0.f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_DST_COLOR, GL_SRC_COLOR);  // Bild * 2 * Ausgabe
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    if (gloss) {
        glUseProgram(progRtxRefl);
        glBlendFunc(GL_ONE, GL_SRC_ALPHA);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);  // ab 2.28: die Deckkraft des Bildes (das Leuchten) bleibt
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // zurück zur Welt
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
}

// Vor dem Wasser: das Bild der Welt in halber Auflösung kopieren. Das Wasser liest es als das, was hinter ihm liegt.
void Game::rtxSceneCopy() {
    if (!rtxSceneFbo) return;
    glActiveTexture(GL_TEXTURE0 + RTX_SCENE_UNIT); glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rtxSceneFbo);
    glBlitFramebuffer(0, 0, fboW, fboH, 0, 0, shdW, shdH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glBindTexture(GL_TEXTURE_2D, rtxSceneTex);
    glActiveTexture(GL_TEXTURE0);
}

// Am Ende der Welt (vor der Hand): die Lichtstrahlen dazuzählen
void Game::rtxShafts() {
    if (rtxShaftNow <= 0.f || !rtxHistOk || !progRtxShaft) return;
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glViewport(0, 0, fboW, fboH);
    glUseProgram(progRtxShaft);
    glUniform3f(uShaftCol, rtxShaftCol[0] * rtxShaftNow, rtxShaftCol[1] * rtxShaftNow, rtxShaftCol[2] * rtxShaftNow);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
}

// Farbkurve über das fertige Weltbild: zwei Flächen über den ganzen Bildschirm, nur Mischen, ohne Textur
// (1. Farbe * (1 + gain), 2. minus off). Mit Zwischenbild (Renderqualität unter 100) erledigt das der Vergrößerungs-Shader.
void Game::drawColorCurve() {
    const Look& L = frameLook;
    if (gradeInBlit || (L.gain[0] <= 0.f && L.gain[1] <= 0.f && L.gain[2] <= 0.f)) return;
    uiFlush();
    rect(0, 0, float(W), float(H), L.gain[0], L.gain[1], L.gain[2], 1.f);
    uiFlushBlend(GL_DST_COLOR, GL_ONE, GL_FUNC_ADD);
    rect(0, 0, float(W), float(H), L.off[0], L.off[1], L.off[2], 1.f);
    uiFlushBlend(GL_ONE, GL_ONE, GL_FUNC_REVERSE_SUBTRACT);
}

// Vignette: nur ein schmaler Ring am Bildrand (innen durchsichtig, außen dunkel), nicht jedes Pixel
void Game::drawVignette() {
    const float v = frameLook.vig;
    if (v <= 0.f) return;
    const int N = 40;
    const float cx = W * 0.5f, cy = H * 0.5f, rx = W * 0.5f, ry = H * 0.5f;
    const float R0 = 0.80f, R1 = 1.50f;  // innen (bezogen auf die halbe Bildgröße) ganz klar, außen (über die Ecken hinaus) dunkel
    for (int i = 0; i < N; ++i) {
        const float a0 = 6.2831853f * float(i) / N, a1 = 6.2831853f * float(i + 1) / N;
        const float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
        const UiV i0{cx + c0 * rx * R0, cy + s0 * ry * R0, 0, 0, 0, 0, 0, 0, 0}, i1{cx + c1 * rx * R0, cy + s1 * ry * R0, 0, 0, 0, 0, 0, 0, 0};
        const UiV o0{cx + c0 * rx * R1, cy + s0 * ry * R1, 0, 0, 0, 0, 0, v, 0}, o1{cx + c1 * rx * R1, cy + s1 * ry * R1, 0, 0, 0, 0, 0, v, 0};
        uiB.push_back(i0); uiB.push_back(o0); uiB.push_back(o1);
        uiB.push_back(i0); uiB.push_back(o1); uiB.push_back(i1);
    }
}

// ab 1.77: Handlicht auch von einer Fackel, die in der Hotbar ausgewählt ist (wie in der Zweithand); 1 Fackel, 2 Phantomfackel
float Game::handLightKind() const {
    const Stack& h = inv.slots[selected];
    if (!h.empty() && h.type == PHANTOM_TORCH) return 2.f;
    if (!h.empty() && h.type == XITEM && h.dmg == XI_SULFUR_TORCH) return 3.f;  // ab 1.82 Schwefelfackel: hellgrün
    if (!h.empty() && h.type == TORCH) return std::max(1.f, inv.handLightKind());
    return inv.handLightKind();
}  // ab 1.76: auch wer unsterblich ist, wird nicht angegriffen

void Game::sulfurSky(daynight::State& ds) {
    const float sky[3] = {0.56f, 0.82f, 0.13f}, zen[3] = {0.36f, 0.62f, 0.06f}, amb[3] = {0.84f, 0.88f, 0.74f};  // ab 1.82 giftgrün (Licht fast neutral: Salz bleibt cremeweiß)
    for (int i = 0; i < 3; ++i) { ds.sky[i] = sky[i]; ds.zenith[i] = zen[i]; ds.amb[i] = amb[i]; ds.glow[i] = sky[i]; }
    ds.dl = 0.85f; ds.night = 0.15f; ds.glowAmt = 0.f;
}

float Game::sulfurFogMul(float camY) {
    const float k = std::min(1.f, std::max(0.f, (camY - 42.f) / 40.f));  // ab 1.82: Talboden um 40, Tafelberge bis etwa 85
    return 0.68f + 0.30f * k;
}

void Game::applyOptions() {
    rebuildOffsets();
    lowPerf = perfLevel > 0;  // ab 2.07
    g_simpleLeaves = lowPerf;  // ab 1.67
    g_opaqueLeaves = perfLevel >= 2;  // ab 2.07 HOCH: Laub ohne Löcher
#ifdef DVH_OKTA
    g_oktaR = perfLevel >= 2 ? 2 : (perfLevel == 1 ? 3 : 4);  // Stumpfhollow: mit dem LEISTUNGSMODUS weniger Chunks aus Oktaedern
#endif
    g_texRotate = texRotate;
    sfx.mixer.setVolume(volumePct / 100.f);
    sfx.mixer.setMusicVolume(musicPct / 100.f);
    for (int c = 0; c < SND_CATS; ++c) sfx.cat[c] = sndPct[c] / 100.f;  // ab 1.68
}

void Game::makeStars() {
    uint32_t sr = 987654321u;
    auto rf = [&]() { sr = sr * 1664525u + 1013904223u; return float(sr >> 8) / float(1u << 24); };
    for (int i = 0; i < 170; ++i) {
        const float z = rf() * 2.f - 1.f, a = rf() * 6.2831853f, r = std::sqrt(std::max(0.f, 1.f - z * z));
        stars.push_back({r * std::cos(a), r * std::sin(a), z});
    }
}

// ----- EGL -----
// ab 2.19: das Welt-Programm samt seinen Abkömmlingen (ohne discard, ferne Landschaft) bauen, alle Orte holen und die festen
// Werte setzen. Eigene Funktion (vorher Teil von initGL), weil die Programme beim Umschalten von RAYTRACING neu gebaut werden:
// mit oder ohne den Strahlen-Code (rtProg, siehe worldFsSource).
void Game::initWorldPrograms() {
    if (progWorld) glDeleteProgram(progWorld);
    if (progSolid) glDeleteProgram(progSolid);
    for (LodProg& L : lodProg) { if (L.prog) glDeleteProgram(L.prog); L = LodProg(); }
    progSolid = 0;
    progWorld = buildProgram(worldVsSource().c_str(), worldFsSource().c_str());
    if (shdProg) {  // ab 2.20 Schattenbild: geht die Fassung mit Maske auf diesem Gerät nicht, dann Schatten wie bis 2.19
        GLint ok = 0;
        glGetProgramiv(progWorld, GL_LINK_STATUS, &ok);
        if (!ok) {
            LOGE("Schattenbild: Welt-Shader mit Maske nicht moeglich, Schatten wie bis 2.19");
            glDeleteProgram(progWorld);
            shdProg = false; shdFailed = true;
            progWorld = buildProgram(worldVsSource().c_str(), worldFsSource().c_str());
        }
    }
    if (rtProg) {  // kann das Gerät die Fassung mit Strahlen nicht übersetzen: ohne weiter, die Einstellung geht aus
        GLint ok = 0;
        glGetProgramiv(progWorld, GL_LINK_STATUS, &ok);
        if (!ok) {
            LOGE("RAYTRACING: Shader auf diesem Geraet nicht moeglich, ausgeschaltet");
            glDeleteProgram(progWorld);
            rtProg = false; rtOn = false;
            progWorld = buildProgram(worldVsSource().c_str(), worldFsSource().c_str());
        }
    }
    bool shdBuilt = false;
    if (rtxProg) {  // ab 2.24 RAYTRACING: ULTRA: geht die Fassung auf diesem Gerät nicht, dann weiter mit der Stufe AN
        GLint ok = 0;
        glGetProgramiv(progWorld, GL_LINK_STATUS, &ok);
        if (ok && shdProg && rtProg) shdBuilt = shdBuildPrograms();
        if (!shdBuilt) {
            LOGE("RAYTRACING ULTRA: auf diesem Geraet nicht moeglich, weiter mit der Stufe AN");
            rtxProg = false; rtxFailed = true;
            glDeleteProgram(progWorld);
            progWorld = buildProgram(worldVsSource().c_str(), worldFsSource().c_str());
        }
    }
    if (shdProg && !shdBuilt && !shdBuildPrograms()) {  // ab 2.20 (nach progWorld: mit dem endgültigen Stand von rtProg)
        shdProg = false; shdFailed = true;
        glDeleteProgram(progWorld);
        progWorld = buildProgram(worldVsSource().c_str(), worldFsSource().c_str());
    }
    if (!shdProg) {
        if (progShd) glDeleteProgram(progShd);
        if (progShdApply) glDeleteProgram(progShdApply);
        progShd = progShdApply = 0;
        rtxFreePrograms();
    }
    initSolidProgram();  // ab 1.96
    initLodPrograms();   // ab 2.10
    uMvp = glGetUniformLocation(progWorld, "u_mvp");
    uPosScale = glGetUniformLocation(progWorld, "u_posScale");
    uPosOff = glGetUniformLocation(progWorld, "u_posOff");
    glUseProgram(progWorld);
    glUniform1f(uPosScale, 1.f);  // Vorgabe: Ecken in Weltkoordinaten (Tiere, Hand, Teilchen)
    glUniform3f(uPosOff, 0.f, 0.f, 0.f);
    uCam = glGetUniformLocation(progWorld, "u_cam");
    uHand = glGetUniformLocation(progWorld, "u_hand");
    uGhost = glGetUniformLocation(progWorld, "u_ghost");
    uGhostN = glGetUniformLocation(progWorld, "u_ghostN");  // ab 2.19
    uGamma = glGetUniformLocation(progWorld, "u_gamma");
    uNv = glGetUniformLocation(progWorld, "u_nv");  // ab 1.75
    uTime = glGetUniformLocation(progWorld, "u_time");  // ab 1.79
    uFlowCells = glGetUniformLocation(progWorld, "u_flowCells");  // ab 1.80
    uWaterCell = glGetUniformLocation(progWorld, "u_waterCell");  // ab 2.16
    uRip = glGetUniformLocation(progWorld, "u_rip");  // ab 2.21 Wellen
    glUniform1f(uRip, 0.f);
    glUniform1i(glGetUniformLocation(progWorld, "u_ripTex"), RIP_UNIT);
    uFlowCells2 = glGetUniformLocation(progWorld, "u_flowCells2"); uMistCell = glGetUniformLocation(progWorld, "u_mistCell");  // ab 1.81
    uCaveFog = glGetUniformLocation(progWorld, "u_caveFog");
    uWaterFog = glGetUniformLocation(progWorld, "u_waterFog");
    uUnder = glGetUniformLocation(progWorld, "u_under");
    uWater = glGetUniformLocation(progWorld, "u_water");
    uEmit = glGetUniformLocation(progWorld, "u_emit");
    uEmitAll = glGetUniformLocation(progWorld, "u_emitAll");
    uEmitA = glGetUniformLocation(progWorld, "u_emitA");  // ab 2.28
    uWind = glGetUniformLocation(progWorld, "u_wind");  // ab 2.29
    uCamOpen = glGetUniformLocation(progWorld, "u_camOpen");
    uCut = glGetUniformLocation(progWorld, "u_cut");
    uLeafSolid = glGetUniformLocation(progWorld, "u_leafSolid");  // ab 2.33
    glUniform1f(uLeafSolid, 0.f);
    uDith = glGetUniformLocation(progWorld, "u_dith"); uDLo = glGetUniformLocation(progWorld, "u_dLo"); uDHi = glGetUniformLocation(progWorld, "u_dHi");
    uLodMaskOn = glGetUniformLocation(progWorld, "u_lodMaskOn"); uOrg = glGetUniformLocation(progWorld, "u_org");
    uShadow = glGetUniformLocation(progWorld, "u_shadow"); uShL = glGetUniformLocation(progWorld, "u_shL"); uShPl = glGetUniformLocation(progWorld, "u_shPl");  // ab 2.13
    uShMaxH = glGetUniformLocation(progWorld, "u_shMaxH");  // ab 2.15
    glUniform1i(glGetUniformLocation(progWorld, "u_shMap"), SHADOW_UNIT); glUniform1f(uShadow, 0.f);
    glUniform1i(glGetUniformLocation(progWorld, "u_noise"), LOD_NOISE_UNIT); glUniform1i(glGetUniformLocation(progWorld, "u_lodMask"), LOD_MASK_UNIT);
    glUniform1f(uDith, 0.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, 1.f); glUniform1f(uLodMaskOn, 0.f);
    glUniform1i(uEmit, 1);
    glUniform1f(uCut, 0.5f); glUniform1f(uEmitAll, 1.f); glUniform1f(uCamOpen, 1.f);
    glUniform1f(uUnder, 0.f); glUniform1f(uWater, 0.f); glUniform1f(uTime, 0.f);
    glUniform4f(uFlowCells, float(TILE_WATER_FALL % ATLAS_N), float(TILE_WATER_FALL / ATLAS_N), float(TILE_WATER_FLOW % ATLAS_N), float(TILE_WATER_FLOW / ATLAS_N));  // ab 1.80
    glUniform2f(uWaterCell, float(TILE_WATER % ATLAS_N), float(TILE_WATER / ATLAS_N));  // ab 2.16
    glUniform2f(glGetUniformLocation(progWorld, "u_lavaCell"), float(TILE_LAVA % ATLAS_N), float(TILE_LAVA / ATLAS_N));  // ab 2.28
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
    uTexW = glGetUniformLocation(progWorld, "u_tex");
    uAlpha = glGetUniformLocation(progWorld, "u_alpha");
    uWHor = glGetUniformLocation(progWorld, "u_hor"); uWZen = glGetUniformLocation(progWorld, "u_zen"); uWGlow = glGetUniformLocation(progWorld, "u_glow");  // ab 2.04
    uWSunDir = glGetUniformLocation(progWorld, "u_sunDir"); uWGlowAmt = glGetUniformLocation(progWorld, "u_glowAmt"); uFogDir = glGetUniformLocation(progWorld, "u_fogDir");
    uRt = uRtOrg = uRtBox = uRtL = uRtLN = -1;
    if (rtProg) {  // ab 2.19
        uRt = glGetUniformLocation(progWorld, "u_rt"); uRtOrg = glGetUniformLocation(progWorld, "u_rtOrg"); uRtBox = glGetUniformLocation(progWorld, "u_rtBox");
        uRtL = glGetUniformLocation(progWorld, "u_rtL"); uRtLN = glGetUniformLocation(progWorld, "u_rtLN");
        glUniform1i(uRtLN, 0);
        glUniform1i(glGetUniformLocation(progWorld, "u_rtVox"), RT_VOX_UNIT);
        glUniform1i(glGetUniformLocation(progWorld, "u_rtCoarse"), RT_COARSE_UNIT);
        glUniform1i(glGetUniformLocation(progWorld, "u_rtL2"), RT_L2_UNIT);
        glUniform1i(glGetUniformLocation(progWorld, "u_rtLut"), RT_LUT_UNIT);
        glUniform1f(uRt, 0.f);
    }
    shuWorld = shuLookup(progWorld);  // ab 2.20
    uRtx = glGetUniformLocation(progWorld, "u_rtx");  // ab 2.24 (nur in der Fassung ULTRA)
    glUniform1f(uRtx, 0.f);
    shdSync.clear();
    if (shdProg) buildSync(progShd, shdSync);
    rtxGiSync.clear();
    if (rtxProg) buildSync(progRtxGi, rtxGiSync);
    initWaterProgram();
    if (rtxProg && !progWater) rtxFailed = true;  // (ohne das Wasser-Programm der Stufe ULTRA: ab dem nächsten Bild Stufe AN)
    glUseProgram(progWorld);
}

void Game::applyRaytracing() {
    if (!ready) return;
    const bool wantShd = shdOn && !shdFailed && (shadowsOn || rtOn);  // ab 2.20 Schattenbild: nur wenn Schatten gezeichnet werden
    const bool wantRtx = rtOn && rtUltra && !rtxFailed && wantShd;    // ab 2.24 ULTRA braucht das Schattenbild
    if (rtProg == rtOn && shdProg == wantShd && rtxProg == wantRtx) return;
    rtProg = rtOn; shdProg = wantShd; rtxProg = wantRtx;
    initWorldPrograms();
    if (!rtProg) rtFreeTextures();
}

bool Game::initGL(ANativeWindow* win) {
#if defined(DVH_UWP)
    dpy = dvhUwpEglDisplay();  // ab 2.17 Xbox
#elif defined(DVH_MAC)
    dpy = dvhMacEglDisplay();  // ab 2.27 Mac: Metal über ANGLE
#else
    dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(dpy, nullptr, nullptr);
#endif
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
#if defined(DVH_UWP)
    if (surf == EGL_NO_SURFACE) {  // ab 2.18: Fläche in der Größe des Fernsehers ging nicht -> wie bis 2.17 (Größe des Fensters)
        LOGE("EGL: Fläche mit Größenvorgabe nicht möglich (0x%x), ohne Vorgabe", unsigned(eglGetError()));
        surf = eglCreateWindowSurface(dpy, cfg, dvhUwpPlainWindow(), nullptr);
    }
    swapIv = -1;
#endif
    const EGLint ctxAttr[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctxAttr);
    if (eglMakeCurrent(dpy, surf, surf, ctx) == EGL_FALSE) {
        LOGE("eglMakeCurrent fehlgeschlagen");
        return false;
    }
#if defined(DVH_UWP)
    {   // ab 2.17.3 Xbox: Angaben zur Grafik ins Protokoll
        EGLint sw = 0, sh = 0;
        eglQuerySurface(dpy, surf, EGL_WIDTH, &sw);
        eglQuerySurface(dpy, surf, EGL_HEIGHT, &sh);
        const char* rn = (const char*)glGetString(GL_RENDERER);
        const char* vs = (const char*)glGetString(GL_VERSION);
        LOGE("EGL: Fläche %dx%d, Surface %p, Kontext %p, Renderer %s, %s", int(sw), int(sh), (void*)surf, (void*)ctx, rn ? rn : "?", vs ? vs : "?");
    }
#endif

    glu::reset();  // ab 2.19 Uniform-Speicher: neuer Kontext, neue Programme
    shadercache::open((app && app->activity) ? app->activity->internalDataPath : nullptr, DELVEHOLLOW_VERSION, now());  // ab 2.33
    progShd = progShdApply = progWater = 0;  // ab 2.20 (Namen aus dem alten Kontext)
    progRtxGi = progRtxBlur = progRtxRefl = progRtxShaft = 0;  // ab 2.24
    progWorld = progSolid = 0;  // (Namen aus einem früheren Kontext gelten nicht mehr)
    for (LodProg& L : lodProg) L = LodProg();
    rtProg = rtOn;  // ab 2.19 RAYTRACING: Welt-Programme gleich in der passenden Fassung
    initWorldPrograms();
    progUi = buildProgram(UI_VS, UI_FS);
    progBlit = buildProgram(BLIT_VS, BLIT_FS);  // ab 1.79
    uBlitTex = glGetUniformLocation(progBlit, "u_tex");
    uRes = glGetUniformLocation(progUi, "u_res");
    uColor = glGetUniformLocation(progUi, "u_color");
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
    uBlitGain = glGetUniformLocation(progBlit, "u_gain"); uBlitOff = glGetUniformLocation(progBlit, "u_off");  // ab 2.05
    uBlitGamma = glGetUniformLocation(progBlit, "u_gammaInv");  // ab 2.18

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
    shTex = 0; shTexFull = true;  // ab 2.13 Höhenkarte für die Schatten (die Werte bleiben, sie werden neu hochgeladen)
    rtLoseGL();  // ab 2.19 ebenso die Texturen der Strahlen (werden neu gefüllt)
    lodLoseGL();  // ab 1.99 ebenso die LOD-Kacheln und -Texturen
    farLoseGL();  // ab 2.31 ebenso die Fernkarte der Spiegelungen
    fbo = fboColor = fboDepth = 0; fboW = fboH = 0; fboOn = false; fboFailed = false;  // ab 1.79 Zwischenbild neu anlegen
    fboGbuf = false; shdMask = shdDepthTex = shdFboB = shdFbo = shdTex = shdPrevTex = 0; shdHistOk = false; shdW = shdH = 0;  // ab 2.20 ebenso die Ziele des Schattenbilds
    rtxLoseTargets();  // ab 2.24
    atmoLoseGL();  // ab 2.28
    ripTex = 0; ripTexDirty = true;  // ab 2.21 und die Textur der Wellen
    cloudVbo = 0; cloudCount = 0; cloudCi = 1 << 30;  // Wolken neu aufbauen
    skyVbo = skyIbo = 0;  // ab 2.19 Himmelsgitter ebenso
    loseStreamGL();  // ab 2.11
    // ab 1.67: auch der UI-Puffer gehört zum alten Kontext. Bis dahin blieb sein Name stehen und fiel nach dem Zurückkehren
    // in die App mit einem neu angelegten Puffer (Wolken, Wasser, Chunks) zusammen: die Oberfläche schrieb dann jedes Bild
    // ihre Ecken hinein -> riesige flackernde Flächen/Dreiecke am Himmel.
    uiVbo = 0; uiVboCap = 0;
    if (mode == Mode::MENU || mode == Mode::WORLDS) { migrateOldSave(); refreshSlots(); }
    lastT = now();
    ready = true;
    return true;
}

void Game::termGL() {
    ready = false;
    gpu.clear();
    shTex = 0; shTexFull = true;  // ab 2.13
    glu::reset();  // ab 2.19
    rtLoseGL();
    lodLoseGL();
    farLoseGL();  // ab 2.31
    cloudVbo = 0; cloudCount = 0; cloudCi = 1 << 30;
    skyVbo = skyIbo = 0;  // ab 2.19
    loseStreamGL();  // ab 2.11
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

void Game::clearGpu() {
    for (auto& kv : gpu) freeChunk(kv.second);
    gpu.clear();
    shMap.clearAll(); shTexFull = true;  // ab 2.13
    rtResetSlots();  // ab 2.19 (die Stellen der 3D-Textur gelten nicht mehr: sie werden neu geschrieben)
    pendingEdit.clear(); heldEdits.clear();
}

// Zeichenbereich: im Zwischenbild dessen ganze Fläche, sonst der sichere Bereich des Bildschirms
void Game::screenViewport() {
    if (fboOn) glViewport(0, 0, fboW, fboH);
    else glViewport(insL, insB, W, H);
}

void Game::freeFbo() {
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (fboColor) glDeleteTextures(1, &fboColor);
    if (fboDepth) glDeleteRenderbuffers(1, &fboDepth);
    shdFreeTargets();  // ab 2.20
    fbo = fboColor = fboDepth = 0; fboW = fboH = 0; fboGbuf = false;
}

bool Game::ensureFbo(int w, int h, bool gbuf) {
    if (fboFailed) return false;
    if (fbo && fboW == w && fboH == h && fboGbuf == gbuf && fboRtx == (gbuf && rtxProg && !rtxFailed)) return true;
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
    // ab 2.20 fürs Schattenbild: Tiefe als Textur (lesbar) und eine Maske als zweites Ziel
    if (gbuf) {
        ok = shdCreateTargets(fbo, fboColor, w, h);
        if (ok) { fboDepthBits = 24; glBindFramebuffer(GL_FRAMEBUFFER, fbo); shdDrawBuffers(false); }
        else { gbuf = false; shdFailed = true; }
    }
    if (!ok) for (GLenum df : {GLenum(GL_DEPTH_COMPONENT24), GLenum(GL_DEPTH_COMPONENT16)}) {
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
    fboW = w; fboH = h; fboGbuf = gbuf;
    fboRtx = gbuf && rtxProg && !rtxFailed;
    return true;
}

// vor dem Zeichnen der Welt: ins Zwischenbild umlenken (bei 100 % nichts)
// ----- ab 2.18 dynamische Auflösung -----
// Bildwiederholrate der Anzeige (Xbox: vom Fernseher; Mac: vom Bildschirm; Android: 60 als sichere Annahme)
float Game::displayHz() const {
#if defined(DVH_UWP)
    return float(dvhUwpRefreshHz());
#elif defined(DVH_MAC)
    return float(dvhMacRefreshHz());  // ab 2.27
#else
    return 60.f;
#endif
}

// Einmal je Bild im Spiel mit der echten Zeit seit dem letzten Bild. Je Sekunde wird gezählt, wie viele Bilder zu spät kamen
// (mehr als 25 % über der Bildzeit): über 10 % -> die Welt gröber zeichnen (8 bzw. 15 Prozentpunkte), drei ruhige Sekunden
// nacheinander -> 5 Punkte feiner. Bringt eine Senkung nichts (es liegt dann nicht an der Grafik, z. B. beim Laden von Chunks),
// wird sie zurückgenommen und 30 s lang nicht wieder gesenkt. Hat eine Erhöhung sofort Ruckeln gebracht, wird 20 s lang nicht
// erhöht.
void Game::dynResUpdate(double frameT) {
    if (!dynResOn || menuFps() || dead) { dynFrames = dynMiss = 0; dynWin = 0.0; dynDrop = 0; return; }
    if (dynPct > renderPct) dynPct = renderPct;
    const double period = 1.0 / double(std::max(10.f, dynTargetFps()));
    ++dynFrames;
    if (frameT > period * 1.25) ++dynMiss;
    const double t = now();
    if (dynWin <= 0.0) { dynWin = t; dynFrames = dynMiss = 0; return; }
    if (t - dynWin < 1.0) return;
    const float miss = float(dynMiss) / float(std::max(1, dynFrames));
    dynFrames = dynMiss = 0; dynWin = t;
    if (dynDrop > 0) {  // erste Sekunde nach einer Senkung
        const int d = dynDrop;
        dynDrop = 0;
        if (miss > 0.10f && miss >= dynDropMiss * 0.8f) { dynPct = std::min(renderPct, dynPct + d); dynNoDrop = t + 30.0; dynCalm = 0; return; }
    }
    if (miss > 0.10f) {
        dynCalm = 0;
        if (t < dynNoDrop || dynPct <= RENDER_MIN) return;
        if (t - dynLastUp < 2.5) dynHold = t + 20.0;  // die letzte Erhöhung war zu viel
        const int d = std::min(dynPct - RENDER_MIN, miss > 0.35f ? 15 : 8);
        dynPct -= d; dynDrop = d; dynDropMiss = miss;
    } else if (miss < 0.02f) {
        if (++dynCalm >= 3 && t >= dynHold && dynPct < renderPct) { dynPct = std::min(renderPct, dynPct + 5); dynLastUp = t; dynCalm = 0; }
    } else dynCalm = 0;
}

// Farbe des direkten Lichts an das Programm, das die Schatten auflegt (es muss gerade benutzt werden). over = das
// Programm kann auch aufhellen (ULTRA: Bild mal zwei mal Ausgabe); sonst bleibt die hellste Farbe bei 1.
void Game::atmoLightUniform(bool over) {
    if (uShaAtmo < 0) return;
    float c[4] = {1.f, 1.f, 1.f, 0.f};
    if (atmoLightNow) {
        for (int k = 0; k < 4; ++k) c[k] = atmoLight[k];
        if (!over) { const float mx = std::max(c[0], std::max(c[1], c[2])); for (int k = 0; k < 3; ++k) c[k] /= mx; }
    }
    glUniform4fv(uShaAtmo, 1, c);
}

// Himmelsfarben für dieses Bild (statt der Werte aus core/DayNight.h, vor dem Wetter): oben ein tieferes Blau, um die Sonne
// auch am Tag ein heller Hof, und in der Dämmerung färbt sich vor allem die Seite der Sonne, der übrige Horizont nur zart.
void Game::atmoSky(daynight::State& s) {
    const float tw = daynight::twilightAt(worldTime);
    const bool morning = std::cos(daynight::sunAngle(worldTime)) > 0.f;
    static const float horDay[3] = {0.66f, 0.83f, 0.96f}, horNight[3] = {0.020f, 0.030f, 0.090f};
    static const float zenDay[3] = {0.20f, 0.44f, 0.88f}, zenNight[3] = {0.008f, 0.012f, 0.050f};
    static const float horDawn[3] = {0.98f, 0.72f, 0.62f}, horDusk[3] = {0.98f, 0.62f, 0.42f};
    static const float glowDawn[3] = {1.00f, 0.72f, 0.45f}, glowDusk[3] = {1.00f, 0.56f, 0.22f}, glowDay[3] = {1.00f, 0.98f, 0.92f};
    static const float zenTw[3] = {0.20f, 0.24f, 0.52f};
    const float colorK = tw * (0.35f + 0.65f * std::max(s.dl, std::min(1.f, tw)));
    const float k = std::min(1.f, colorK * 1.5f), twBright = 0.25f + 0.75f * s.dl;
    const float* hT = morning ? horDawn : horDusk;
    const float* gT = morning ? glowDawn : glowDusk;
    for (int i = 0; i < 3; ++i) {
        const float hor = horNight[i] + (horDay[i] - horNight[i]) * s.dl;
        const float zen = zenNight[i] + (zenDay[i] - zenNight[i]) * s.dl;
        s.sky[i] = hor + (hT[i] * twBright - hor) * k * 0.55f;
        s.zenith[i] = zen + (zenTw[i] * twBright - zen) * k * 0.55f;
        s.glow[i] = glowDay[i] + (gT[i] - glowDay[i]) * std::min(1.f, colorK * 2.f);
    }
    // (höchstens 0,62: darüber erreicht der Hof um die Sonne in SKY_VS seinen Höchstwert schon weit vor der Mitte und
    // bekommt einen harten Rand)
    s.glowAmt = std::max(std::min(colorK, 1.f) * 0.62f, 0.26f * s.dl);
}

void Game::atmoLoseGL() {  // neuer Kontext: die alten Namen gelten nicht mehr
    progAtmoPre = progAtmoDown = progAtmoUp = progAtmoFinal = progAtmoFog = progAtmoSun = progAtmoCloud = progAtmoCloudBlur = 0;
    atmoCloudTex = atmoCloudFbo = atmoCloudRawTex = atmoCloudRawFbo = atmoNoiseTex = atmoCellTex = 0; atmoCloudSrcW = atmoCloudSrcH = 0;
    for (int i = 0; i < ATMO_LV; ++i) atmoTex[i] = atmoFbo[i] = atmoUpTex[i] = atmoUpFbo[i] = 0;
    atmoSrcW = atmoSrcH = 0; atmoFailed = false;
}

void Game::atmoFreeTargets() {
    for (int i = 0; i < ATMO_LV; ++i) {
        if (atmoFbo[i]) glDeleteFramebuffers(1, &atmoFbo[i]);
        if (atmoUpFbo[i]) glDeleteFramebuffers(1, &atmoUpFbo[i]);
        if (atmoTex[i]) glDeleteTextures(1, &atmoTex[i]);
        if (atmoUpTex[i]) glDeleteTextures(1, &atmoUpTex[i]);
        atmoTex[i] = atmoFbo[i] = atmoUpTex[i] = atmoUpFbo[i] = 0;
    }
    atmoSrcW = atmoSrcH = 0;
}

bool Game::atmoBuildPrograms() {
    progAtmoPre = buildProgram(BLIT_VS, ATMO_PRE_FS);
    progAtmoDown = buildProgram(BLIT_VS, ATMO_DOWN_FS);
    progAtmoUp = buildProgram(BLIT_VS, ATMO_UP_FS);
    progAtmoFinal = buildProgram(BLIT_VS, ATMO_FINAL_FS);
    progAtmoFog = buildProgram(BLIT_VS, ATMO_FOG_FS);
    progAtmoSun = buildProgram(BLIT_VS, ATMO_SUN_FS);
    progAtmoCloud = buildProgram(BLIT_VS, ATMO_CLOUD_FS);
    progAtmoCloudBlur = buildProgram(BLIT_VS, ATMO_CLOUDBLUR_FS);
    bool ok = true;
    for (GLuint p : {progAtmoPre, progAtmoDown, progAtmoUp, progAtmoFinal, progAtmoFog, progAtmoSun, progAtmoCloud, progAtmoCloudBlur}) {
        GLint linked = 0;
        if (p) glGetProgramiv(p, GL_LINK_STATUS, &linked);
        ok = ok && linked;
    }
    if (!ok) {
        for (GLuint* p : {&progAtmoPre, &progAtmoDown, &progAtmoUp, &progAtmoFinal, &progAtmoFog, &progAtmoSun, &progAtmoCloud, &progAtmoCloudBlur}) { if (*p) glDeleteProgram(*p); *p = 0; }
        return false;
    }
    glUseProgram(progAtmoFog);
    glUniform1i(glGetUniformLocation(progAtmoFog, "u_gDepth"), SHD_DEPTH_UNIT);
    glUniform1i(glGetUniformLocation(progAtmoFog, "u_gi"), RTX_GI_UNIT);
    glUniform1i(glGetUniformLocation(progAtmoFog, "u_giAux"), RTX_GIAUX_UNIT);
    uFgRay[0] = glGetUniformLocation(progAtmoFog, "u_ray0"); uFgRay[1] = glGetUniformLocation(progAtmoFog, "u_rayX");
    uFgRay[2] = glGetUniformLocation(progAtmoFog, "u_rayY"); uFgZ = glGetUniformLocation(progAtmoFog, "u_zNF");
    uFgFog = glGetUniformLocation(progAtmoFog, "u_fog"); uFgFogB = glGetUniformLocation(progAtmoFog, "u_fogB");
    uFgSunCol = glGetUniformLocation(progAtmoFog, "u_sunCol"); uFgSunDir = glGetUniformLocation(progAtmoFog, "u_sunDir");
    uFgHor = glGetUniformLocation(progAtmoFog, "u_hor"); uFgZen = glGetUniformLocation(progAtmoFog, "u_zen");
    uFgGlow = glGetUniformLocation(progAtmoFog, "u_glow"); uFgSkySun = glGetUniformLocation(progAtmoFog, "u_skySun");
    uFgGlowAmt = glGetUniformLocation(progAtmoFog, "u_glowAmt"); uFgBeam = glGetUniformLocation(progAtmoFog, "u_beam");
    glUniform1i(glGetUniformLocation(progAtmoFog, "u_cloudBuf"), ATMO_CLOUD_UNIT);  // ab 2.29
    uFgCloudK = glGetUniformLocation(progAtmoFog, "u_cloudK"); uFgWFogEnd = glGetUniformLocation(progAtmoFog, "u_wFogEnd");
    glUseProgram(progAtmoCloud);
    glUniform1i(glGetUniformLocation(progAtmoCloud, "u_cells"), ATMO_CELL_UNIT);
    glUniform1i(glGetUniformLocation(progAtmoCloud, "u_noise"), ATMO_NOISE_UNIT);
    uAcRay[0] = glGetUniformLocation(progAtmoCloud, "u_ray0"); uAcRay[1] = glGetUniformLocation(progAtmoCloud, "u_rayX");
    uAcRay[2] = glGetUniformLocation(progAtmoCloud, "u_rayY"); uAcSize = glGetUniformLocation(progAtmoCloud, "u_gSize");
    uAcCam = glGetUniformLocation(progAtmoCloud, "u_camPos"); uAcCloud = glGetUniformLocation(progAtmoCloud, "u_cloud");
    uAcCloudB = glGetUniformLocation(progAtmoCloud, "u_cloudB"); uAcSunDir = glGetUniformLocation(progAtmoCloud, "u_sunDir");
    uAcSunCol = glGetUniformLocation(progAtmoCloud, "u_sunCol"); uAcTop = glGetUniformLocation(progAtmoCloud, "u_ambTop");
    uAcBot = glGetUniformLocation(progAtmoCloud, "u_ambBot");
    glUniform1i(glGetUniformLocation(progAtmoCloud, "u_gDepth"), SHD_DEPTH_UNIT);  // ab 2.33
    uAcOcc = glGetUniformLocation(progAtmoCloud, "u_occ");
    glUseProgram(progAtmoCloudBlur);
    glUniform1i(glGetUniformLocation(progAtmoCloudBlur, "u_tex"), ATMO_CLOUD_UNIT);
    glUseProgram(progAtmoSun);
    glUniform1i(glGetUniformLocation(progAtmoSun, "u_cloudBuf"), ATMO_CLOUD_UNIT);
    uAsCloudK = glGetUniformLocation(progAtmoSun, "u_cloudK"); uAsDisc = glGetUniformLocation(progAtmoSun, "u_disc");
    glUniform1i(glGetUniformLocation(progAtmoSun, "u_gDepth"), SHD_DEPTH_UNIT);
    uAsRay[0] = glGetUniformLocation(progAtmoSun, "u_ray0"); uAsRay[1] = glGetUniformLocation(progAtmoSun, "u_rayX");
    uAsRay[2] = glGetUniformLocation(progAtmoSun, "u_rayY"); uAsSun = glGetUniformLocation(progAtmoSun, "u_sun");
    glUseProgram(progAtmoPre);
    glUniform1i(glGetUniformLocation(progAtmoPre, "u_tex"), 0);
    uApTexel = glGetUniformLocation(progAtmoPre, "u_texel"); uApThr = glGetUniformLocation(progAtmoPre, "u_thr");
    uApRay[0] = glGetUniformLocation(progAtmoPre, "u_ray0"); uApRay[1] = glGetUniformLocation(progAtmoPre, "u_rayX");
    uApRay[2] = glGetUniformLocation(progAtmoPre, "u_rayY");
    uApSun = glGetUniformLocation(progAtmoPre, "u_sun"); uApSunCol = glGetUniformLocation(progAtmoPre, "u_sunCol");
    glUseProgram(progAtmoDown);
    glUniform1i(glGetUniformLocation(progAtmoDown, "u_tex"), 0);
    uAdTexel = glGetUniformLocation(progAtmoDown, "u_texel");
    glUseProgram(progAtmoUp);
    glUniform1i(glGetUniformLocation(progAtmoUp, "u_tex"), 0);
    glUniform1i(glGetUniformLocation(progAtmoUp, "u_tex2"), SHD_MASK_UNIT);
    uAuTexel = glGetUniformLocation(progAtmoUp, "u_texel"); uAuK = glGetUniformLocation(progAtmoUp, "u_k");
    glUseProgram(progAtmoFinal);
    glUniform1i(glGetUniformLocation(progAtmoFinal, "u_tex"), 0);
    glUniform1i(glGetUniformLocation(progAtmoFinal, "u_bloom"), SHD_MASK_UNIT);
    uAfGain = glGetUniformLocation(progAtmoFinal, "u_gain"); uAfOff = glGetUniformLocation(progAtmoFinal, "u_off");
    uAfGamma = glGetUniformLocation(progAtmoFinal, "u_gammaInv"); uAfFilm = glGetUniformLocation(progAtmoFinal, "u_film");
    return true;
}

// Zwischenbilder des Glühens für ein Weltbild der Größe w x h: Stufe 0 ein Viertel so groß, jede weitere halb so groß
bool Game::atmoEnsureTargets(int w, int h) {
    if (atmoTex[0] && atmoSrcW == w && atmoSrcH == h) return true;
    atmoFreeTargets();
    bool ok = true;
    int lw = w, lh = h;
    auto make = [&](GLuint& t, GLuint& f, int tw, int th) {
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &f);
        glBindFramebuffer(GL_FRAMEBUFFER, f);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
        ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    };
    glActiveTexture(GL_TEXTURE0);
    for (int i = 0; i < ATMO_LV; ++i) {
        if (i == 0) { lw = std::max(1, (lw + 3) / 4); lh = std::max(1, (lh + 3) / 4); }
        else { lw = std::max(1, (lw + 1) / 2); lh = std::max(1, (lh + 1) / 2); }
        atmoW[i] = lw; atmoH[i] = lh;
        make(atmoTex[i], atmoFbo[i], lw, lh);
        if (i < ATMO_LV - 1) make(atmoUpTex[i], atmoUpFbo[i], lw, lh);
    }
    glBindTexture(GL_TEXTURE_2D, tex);
    if (!ok) { atmoFreeTargets(); return false; }
    atmoSrcW = w; atmoSrcH = h;
    return true;
}

// Vor dem Zeichnen: Wirkt GLUEHEN, FILMLOOK oder NEBEL in diesem Bild? Baut beim ersten Mal die Programme.
bool Game::atmoPrepare() {
    if (!atmoWanted()) return false;
    if (!progAtmoFinal && !atmoBuildPrograms()) {
        atmoFailed = true;
        LOGE("GLUEHEN, FILMLOOK, NEBEL: Shader auf diesem Geraet nicht moeglich, die Einstellungen wirken nicht");
        return false;
    }
    return true;
}

// Nach beginWorldTarget (das kann atmoNow noch zurücknehmen): welche der vier Einstellungen in diesem Bild wirken, und
// die Stärke der Dämmerung. NEBEL (atmoFogNow) entscheidet sich erst, wenn feststeht, ob die Kamera unter Wasser ist.
void Game::atmoResolve() {
    atmoGlowNow = atmoNow && fxGlowOn && atmoTex[0] != 0;
    atmoFilmNow = atmoNow && fxFilmOn;
    atmoLightNow = fxLightOn && !lowPerf;
    const float tw = daynight::twilightAt(worldTime), dl = daynight::daylightAt(worldTime);
    atmoGold = tw * (0.35f + 0.65f * std::max(dl, std::min(1.f, tw)));
}

// Werte dieses Bildes (nach beginWorldTarget, mit der Kamera dieses Bildes)
void Game::atmoFrame(const daynight::State& ds, const V3& look, const V3& up, float camY) {
    const float th = std::tan(0.5f * float(fovDeg) * 3.14159265f / 180.f), asp = float(W) / float(H);
    const V3 rgt = normalize(cross(look, up)), u2 = cross(rgt, look);
    const float fw = float(std::max(1, fboW)), fh = float(std::max(1, fboH));
    const float l[3] = {look.x, look.y, look.z}, r[3] = {rgt.x, rgt.y, rgt.z}, u[3] = {u2.x, u2.y, u2.z};
    for (int k = 0; k < 3; ++k) {
        atmoRay[0][k] = l[k] - r[k] * th * asp - u[k] * th;
        atmoRay[1][k] = r[k] * 2.f * th * asp / fw;
        atmoRay[2][k] = u[k] * 2.f * th / fh;
    }
    // so dunkel ist es gerade (0 = heller Tag im Freien, 1 = Nacht oder tief in einer Höhle)
    const float cave = std::min(1.f, caveFogAmt * 1.4f);
    atmoDark = std::max(0.f, std::min(1.f, 1.f - ds.dl * (1.f - cave)));
    // Nebel: am dichtesten um den Sonnenaufgang (Zeit 0), abends und nachts etwas, bei Regen und Schneefall mehr; in
    // Höhlen keiner. Die Dichte gilt auf Höhe des Meeresspiegels und halbiert sich etwa alle 8 Blöcke nach oben.
    {
        auto bump = [](float x, float c, float w) { const float q = (x - c) / w; return std::exp(-q * q); };
        const float t = daynight::wrapTime(worldTime);
        float mist = std::max(bump(t, 25.f, 120.f), bump(t, daynight::CYCLE + 25.f, 120.f)) + 0.20f * bump(t, daynight::DAY_LEN, 130.f) + 0.15f * ds.night;
        mist += 0.50f * wx.local[weather::RAIN] + 0.40f * wx.local[weather::SNOW];
        atmoMist = atmoMistDev >= 0.f ? atmoMistDev : std::max(0.f, std::min(1.f, mist));
        const float SEA = 62.f, HF = 11.f, open = 1.f - std::min(1.f, caveFogAmt * 1.6f);
        atmoFogInvH = 1.f / HF;
        atmoFogA = (0.0035f + 0.030f * atmoMist) * atmoFogK * open * std::exp(std::max(-6.f, std::min(1.2f, (SEA - camY) / HF)));
        atmoFogBase = 0.0004f * (1.f + 2.f * atmoMist) * atmoFogK * open;
        // gestreutes Licht: das der Sonne (in der Dämmerung in deren Farbe), nachts das schwache des Mondes
        float sd[3];
        daynight::sunDir(worldTime, sd);
        const bool day = sd[1] > -0.05f;
        if (!day) daynight::moonDir(worldTime, sd);
        const float gold = std::min(1.f, atmoGold * 1.4f);
        const float sunC[3] = {1.f, 0.94f - 0.30f * gold, 0.82f - 0.52f * gold}, moonC[3] = {0.20f, 0.27f, 0.42f};
        const float up = daynight::smooth01((sd[1] + 0.05f) / 0.20f);  // (am Horizont blendet das Licht aus)
        for (int k = 0; k < 3; ++k) {
            atmoFogSun[k] = (day ? sunC[k] * (0.30f + 0.70f * ds.dl) : moonC[k] * ds.night) * up * (1.f - 0.75f * wxHide);
            atmoFogDir[k] = sd[k];
        }
        // ab 2.29 Licht der Wolken: direkt von Sonne bzw. Mond, dazu von oben das des Himmels und von unten das vom Land
        {
            const float topD[3] = {0.60f, 0.66f, 0.76f}, botD[3] = {0.50f, 0.54f, 0.62f}, topN[3] = {0.030f, 0.038f, 0.070f}, botN[3] = {0.014f, 0.018f, 0.036f};
            const float duskT[3] = {0.52f, 0.42f, 0.50f}, duskB[3] = {0.34f, 0.26f, 0.32f};
            const float g2 = gold * (0.25f + 0.75f * ds.dl);
            for (int k = 0; k < 3; ++k) {
                const float sunK = day ? sunC[k] * (0.20f + 0.62f * ds.dl) : moonC[k] * 0.55f * ds.night;
                atmoCloudSun[k] = sunK * up * (1.f - 0.80f * wxHide) * wxCloud;
                const float top = topN[k] + (topD[k] - topN[k]) * ds.dl, bot = botN[k] + (botD[k] - botN[k]) * ds.dl;
                atmoCloudTop[k] = (top + (duskT[k] * (0.25f + 0.75f * ds.dl) - top) * g2) * wxCloud;
                atmoCloudBot[k] = (bot + (duskB[k] * (0.25f + 0.75f * ds.dl) - bot) * g2) * wxCloud * (1.f - 0.25f * wxHide);
            }
        }
    }
    // Sonne bzw. Mond: dieselbe Lage wie die gezeichnete Scheibe (drawSky: Bogen mit 250 Blöcken Halbmesser um y 70)
    float d[3];
    const float lift = (70.f - camY) / 250.f;
    atmoSun[3] = 0.f;
    daynight::sunDir(worldTime, d);
    float amt = 0.f;
    // Farbe des direkten Lichts: am Tag leicht warm, in der Dämmerung golden, im Mondlicht kühl; Schatten entsprechend kühler
    {
        const float gold = std::min(1.f, atmoGold * 1.3f) * (1.f - wxHide);
        const float day[3] = {1.07f + 0.09f * gold, 1.00f - 0.02f * gold, 0.90f - 0.12f * gold}, moon[3] = {0.94f, 0.98f, 1.06f};
        for (int k = 0; k < 3; ++k) atmoLight[k] = 1.f + (moon[k] + (day[k] - moon[k]) * ds.dl - 1.f) * atmoLightK * (1.f - 0.6f * wxHide);
        atmoLight[3] = (0.35f + 0.65f * ds.dl) * atmoLightK;
    }
    atmoDisc[3] = 0.f;
    if (!sulfurView && d[1] > -0.12f && wxHide < 0.95f) {
        // tief am Horizont schwächer und wärmer (dort kommt weniger und röteres Licht an)
        const float hi = daynight::smooth01((d[1] + 0.12f) / 0.36f);
        amt = 1.f - wxHide;
        atmoSunCol[0] = 1.f; atmoSunCol[1] = 0.50f + 0.43f * hi; atmoSunCol[2] = 0.16f + 0.62f * hi;
        for (int k = 0; k < 3; ++k) atmoDisc[k] = 0.35f + 0.65f * atmoSunCol[k];  // ab 2.29 die Scheibe selbst: hell, zum Horizont hin orange
        atmoDisc[3] = 1.f - wxHide;  // (hinter Wetterwolken blasser, wie die Kachel)
        for (int k = 0; k < 3; ++k) atmoSunCol[k] *= 1.4f + 6.6f * hi;
    } else if (!sulfurView) {
        daynight::moonDir(worldTime, d);
        if (d[1] > -0.12f && ds.night > 0.05f && wxHide < 0.95f) {
            amt = ds.night * (1.f - wxHide);
            atmoSunCol[0] = 0.62f * 1.3f; atmoSunCol[1] = 0.74f * 1.3f; atmoSunCol[2] = 1.f * 1.3f;
            atmoDisc[3] = 0.f;  // (der Mond behält seine Kachel)
        }
    }
    if (amt > 0.f) {
        const float dl[3] = {d[0], d[1] + lift, d[2]};
        const float n = std::sqrt(dl[0] * dl[0] + dl[1] * dl[1] + dl[2] * dl[2]);
        for (int k = 0; k < 3; ++k) atmoSun[k] = dl[k] / std::max(1e-4f, n);
        atmoSun[3] = amt;
        const float RAD = 0.050f;  // Halbmesser der glühenden Scheibe (im Bogenmaß): etwas größer als die Scheibe in der Kachel der Sonne
        atmoSunCol[3] = std::cos(RAD);
        // Lage im Zwischenbild (für das Rechteck, in dem ATMO_SUN_FS sie markiert)
        const float c = atmoSun[0] * l[0] + atmoSun[1] * l[1] + atmoSun[2] * l[2];
        atmoSunPx[2] = 0.f;
        if (c > 0.05f) {
            const float x = (atmoSun[0] * r[0] + atmoSun[1] * r[1] + atmoSun[2] * r[2]) / (c * th * asp);
            const float y = (atmoSun[0] * u[0] + atmoSun[1] * u[1] + atmoSun[2] * u[2]) / (c * th);
            const float rp = std::tan(RAD) / (c * c) / (2.f * th) * fh * 1.3f;  // (zum Bildrand hin wird die Scheibe im Bild größer)
            atmoSunPx[0] = (x * 0.5f + 0.5f) * fw; atmoSunPx[1] = (y * 0.5f + 0.5f) * fh;
            if (atmoSunPx[0] > -rp && atmoSunPx[0] < fw + rp && atmoSunPx[1] > -rp && atmoSunPx[1] < fh + rp) atmoSunPx[2] = rp;
        }
    }
}

// ab 2.29 WOLKEN: REALISTISCH. Zwischenbild für ein Weltbild der Größe w x h (ein Viertel so groß) und das Rauschen.
bool Game::atmoEnsureCloudTarget(int w, int h) {
    if (!atmoNoiseTex) {  // umlaufendes Rauschen: je Farbkanal drei Schichten weicher Zufallswerte (4, 8 und 16 Felder je Kante)
        const int NS = 128;
        std::vector<uint8_t> px(size_t(NS) * NS * 4);
        auto hash = [](int x, int y, uint32_t sd) {
            uint32_t hh = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + sd * 2246822519u;
            hh = (hh ^ (hh >> 13)) * 1274126177u;
            return float((hh ^ (hh >> 16)) & 0xFFFFu) / 65535.f;
        };
        for (int ch = 0; ch < 4; ++ch)
            for (int y = 0; y < NS; ++y)
                for (int x = 0; x < NS; ++x) {
                    float v = 0.f, wsum = 0.f, wgt = 0.55f;
                    for (int o = 0; o < 3; ++o) {
                        const int cells = 4 << o, cs = NS / cells;
                        const int cx0 = x / cs, cy0 = y / cs;
                        float fx = float(x - cx0 * cs) / float(cs), fy = float(y - cy0 * cs) / float(cs);
                        fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
                        const uint32_t sd = uint32_t(ch * 17 + o * 5 + 3);
                        const float a = hash(cx0 % cells, cy0 % cells, sd), b = hash((cx0 + 1) % cells, cy0 % cells, sd);
                        const float c = hash(cx0 % cells, (cy0 + 1) % cells, sd), d = hash((cx0 + 1) % cells, (cy0 + 1) % cells, sd);
                        v += ((a * (1.f - fx) + b * fx) * (1.f - fy) + (c * (1.f - fx) + d * fx) * fy) * wgt;
                        wsum += wgt; wgt *= 0.55f;
                    }
                    px[(size_t(y) * NS + size_t(x)) * 4 + size_t(ch)] = uint8_t(std::lround(std::max(0.f, std::min(1.f, v / wsum)) * 255.f));
                }
        glGenTextures(1, &atmoNoiseTex);
        glActiveTexture(GL_TEXTURE0 + ATMO_NOISE_UNIT);
        glBindTexture(GL_TEXTURE_2D, atmoNoiseTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, NS, NS, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glActiveTexture(GL_TEXTURE0);
    }
    if (atmoCloudTex && atmoCloudSrcW == w && atmoCloudSrcH == h) return true;
    auto drop = [&] {
        if (atmoCloudFbo) glDeleteFramebuffers(1, &atmoCloudFbo);
        if (atmoCloudRawFbo) glDeleteFramebuffers(1, &atmoCloudRawFbo);
        if (atmoCloudTex) glDeleteTextures(1, &atmoCloudTex);
        if (atmoCloudRawTex) glDeleteTextures(1, &atmoCloudRawTex);
        atmoCloudFbo = atmoCloudTex = atmoCloudRawFbo = atmoCloudRawTex = 0;
    };
    drop();
    atmoCloudW = std::max(1, (w + 3) / 4); atmoCloudH = std::max(1, (h + 3) / 4);
    bool ok = true;
    // zwei Bilder: das gerechnete (atmoCloudRawTex) und das über 3 x 3 gemittelte (atmoCloudTex, ab 2.30), das aufgelegt wird
    auto make = [&](GLuint& t, GLuint& f) {
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, atmoCloudW, atmoCloudH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &f);
        glBindFramebuffer(GL_FRAMEBUFFER, f);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
        ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    };
    glActiveTexture(GL_TEXTURE0 + ATMO_CLOUD_UNIT);
    make(atmoCloudRawTex, atmoCloudRawFbo);
    make(atmoCloudTex, atmoCloudFbo);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    if (!ok) { drop(); return false; }
    atmoCloudSrcW = w; atmoCloudSrcH = h;
    return true;
}

// Die Wolken dieses Bildes rechnen (ATMO_CLOUD_FS, ein Viertel der Auflösung): nach der Welt, vor atmoSunMark und atmoFog.
// cam = Kamera in Zeichenkoordinaten; die Wolkenzellen hat rtxCloudUpdate schon hochgeladen. Danach ist der Zustand wie
// nach rtxShafts.
void Game::atmoCloudPass(const V3& cam) {
    atmoCloudDrawn = false;
    if (!atmoCloudFbo || !atmoCloudRawFbo || !progAtmoCloud || !progAtmoCloudBlur || !atmoCellTex) return;
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glActiveTexture(GL_TEXTURE0 + ATMO_CLOUD_UNIT); glBindTexture(GL_TEXTURE_2D, 0);  // (Ziel dieses Durchgangs)
    glActiveTexture(GL_TEXTURE0 + ATMO_NOISE_UNIT); glBindTexture(GL_TEXTURE_2D, atmoNoiseTex);
    glActiveTexture(GL_TEXTURE0 + ATMO_CELL_UNIT); glBindTexture(GL_TEXTURE_2D, atmoCellTex);
    glBindFramebuffer(GL_FRAMEBUFFER, atmoCloudRawFbo);
    static const GLenum COL0[1] = {GL_COLOR_ATTACHMENT0};
    glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
    glViewport(0, 0, atmoCloudW, atmoCloudH);
    glUseProgram(progAtmoCloud);
    for (int k = 0; k < 3; ++k) glUniform3fv(uAcRay[k], 1, atmoRay[k]);
    glUniform2f(uAcSize, float(fboW), float(fboH));
    glUniform3f(uAcCam, cam.x, cam.y, cam.z);
    // (Wetter: bei Regen, Schnee und Sturm zieht es zu)
    glUniform4f(uAcCloud, rtxCloudU[0], rtxCloudU[1], std::min(1.f, wxHide), clouds::BASE_Y);
    glUniform4f(uAcCloudB, ATMO_CLOUD_THICK, float(std::fmod(clockT, 7200.0)), ATMO_CLOUD_RANGE, atmoCloudDen);
    glUniform3fv(uAcSunDir, 1, atmoFogDir);
    // ab 2.33 Wolken hinter Gelände nicht rechnen. Gemessen wird die Tiefe in Blickrichtung; am Bildrand ist der Weg bis zur Fläche
    // länger, daher geteilt durch die Länge des Strahls in der Bildecke.
    glActiveTexture(GL_TEXTURE0 + SHD_DEPTH_UNIT); glBindTexture(GL_TEXTURE_2D, shdDepthTex);
    float occ = 0.f;
    if (cloudOccOn && cam.y < clouds::BASE_Y) {
        float l2 = 0.f;
        for (int k = 0; k < 3; ++k) l2 += atmoRay[0][k] * atmoRay[0][k];
        occ = ATMO_CLOUD_OCC * fogEnd() * wxFogMul / std::max(1.f, std::sqrt(l2));
    }
    glUniform3f(uAcOcc, 0.1f, std::max(300.f, viewR * 16.f + 120.f), occ > 1.f ? occ : 0.f);
    glUniform3fv(uAcSunCol, 1, atmoCloudSun); glUniform3fv(uAcTop, 1, atmoCloudTop); glUniform3fv(uAcBot, 1, atmoCloudBot);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    // ab 2.30: über 3 x 3 mitteln (ATMO_CLOUDBLUR_FS); das gemittelte Bild wird aufgelegt
    glActiveTexture(GL_TEXTURE0 + ATMO_CLOUD_UNIT); glBindTexture(GL_TEXTURE_2D, atmoCloudRawTex);
    glBindFramebuffer(GL_FRAMEBUFFER, atmoCloudFbo);
    glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
    glUseProgram(progAtmoCloudBlur);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindTexture(GL_TEXTURE_2D, atmoCloudTex);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fboW, fboH);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
    atmoCloudDrawn = true;
}

// Die sichtbare Scheibe von Sonne bzw. Mond in der Deckkraft des Bildes markieren (ATMO_SUN_FS): nach der Welt, vor der
// Hand. Gezeichnet wird nur das Rechteck um die Scheibe. Danach ist der Zustand wie nach rtxShafts.
void Game::atmoSunMark() {
    if (atmoSun[3] <= 0.f || atmoSunPx[2] <= 0.f || !shdFboB || !progAtmoSun) return;
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glViewport(0, 0, fboW, fboH);
    const int r = int(atmoSunPx[2]) + 3;
    glEnable(GL_SCISSOR_TEST);
    glScissor(int(atmoSunPx[0]) - r, int(atmoSunPx[1]) - r, 2 * r + 1, 2 * r + 1);
    glUseProgram(progAtmoSun);
    glActiveTexture(GL_TEXTURE0 + SHD_DEPTH_UNIT); glBindTexture(GL_TEXTURE_2D, shdDepthTex);
    for (int k = 0; k < 3; ++k) glUniform3fv(uAsRay[k], 1, atmoRay[k]);
    glUniform4f(uAsSun, atmoSun[0], atmoSun[1], atmoSun[2], atmoSunCol[3]);
    glUniform4f(uAsCloudK, atmoCloudDrawn ? 1.f : 0.f, 0.f, 1.f / float(std::max(1, fboW)), 1.f / float(std::max(1, fboH)));
    if (atmoDisc[3] > 0.f) {  // 1. die Scheibe der Sonne (ihre Kachel zeichnet drawSky dann nicht)
        glUniform4fv(uAsDisc, 1, atmoDisc);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glDisable(GL_BLEND);
    }
    glUniform4f(uAsDisc, 0.f, 0.f, 0.f, -1.f);  // 2. markieren
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
}

// Nebel und Dunst auf das Bild der Welt legen (nach dem Wasser, vor der Hand): Bild * Durchlass + gestreutes Licht.
// rays = RTX_GI_MAIN hat in diesem Bild die Schatten im Nebel berechnet. Danach ist der Zustand wie nach rtxShafts.
void Game::atmoFog(float zNear, float zFar, bool rays, float camY) {
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glBindFramebuffer(GL_FRAMEBUFFER, shdFboB);
    glViewport(0, 0, fboW, fboH);
    glUseProgram(progAtmoFog);
    glActiveTexture(GL_TEXTURE0 + SHD_DEPTH_UNIT); glBindTexture(GL_TEXTURE_2D, shdDepthTex);
    if (rays) {  // (rtxCur zeigt nach rtxCompose schon auf das Ziel des nächsten Bildes)
        glActiveTexture(GL_TEXTURE0 + RTX_GI_UNIT); glBindTexture(GL_TEXTURE_2D, rtxBlur2Tex);
        glActiveTexture(GL_TEXTURE0 + RTX_GIAUX_UNIT); glBindTexture(GL_TEXTURE_2D, rtxAuxTex[1 - rtxCur]);
    }
    for (int k = 0; k < 3; ++k) glUniform3fv(uFgRay[k], 1, atmoRay[k]);
    glUniform2f(uFgZ, zNear, zFar);
    // (ab 2.29 läuft der Durchgang auch nur für die Wolken: dann ohne Nebel)
    glUniform4f(uFgFog, atmoFogNow ? atmoFogA : 0.f, atmoFogInvH, atmoFogNow ? atmoFogBase : 0.f, ATMO_FOG_RANGE);
    glUniform4f(uFgFogB, (rays && atmoFogNow) ? 1.f : 0.f, 0.80f, 0.80f, 0.f);
    glUniform4f(uFgCloudK, atmoCloudDrawn ? 1.f : 0.f, camY > clouds::BASE_Y ? 1.f : 0.f, 1.f / float(std::max(1, fboW)), 1.f / float(std::max(1, fboH)));
    glUniform1f(uFgWFogEnd, fogEnd() * wxFogMul);
    const float bk = (rays && atmoFogNow) ? rtxShaftNow : 0.f;
    glUniform3f(uFgBeam, rtxShaftCol[0] * bk, rtxShaftCol[1] * bk, rtxShaftCol[2] * bk);
    glUniform3fv(uFgSunCol, 1, atmoFogSun);
    glUniform3fv(uFgSunDir, 1, atmoFogDir);
    const Look& L = frameLook;
    glUniform3fv(uFgHor, 1, L.hor); glUniform3fv(uFgZen, 1, L.zen); glUniform3fv(uFgGlow, 1, L.glow);
    glUniform3fv(uFgSkySun, 1, L.sunDir); glUniform1f(uFgGlowAmt, L.glowAmt);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_SRC_ALPHA);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);  // (die Deckkraft des Bildes trägt das Leuchten)
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
}

// Das Glühen des fertigen Weltbilds berechnen (Ergebnis: atmoUpTex[0], ein Viertel der Auflösung). Benutzt die Textur-
// Einheiten 0 und SHD_MASK_UNIT (das Schattenbild bindet sie in jedem Bild neu). Programm, Ziel und Einheit 0 sind danach
// beliebig; Tiefenprüfung, Mischen und die Ecken-Attribute stellt der Aufrufer.
void Game::atmoBloom() {
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    // (jedes Ziel wird ganz überschrieben: sein alter Inhalt muss nicht erst geladen werden, das spart auf Handys Zeit)
    static const GLenum COL0[1] = {GL_COLOR_ATTACHMENT0};
    // 1. helle Stellen heraussuchen
    glBindFramebuffer(GL_FRAMEBUFFER, atmoFbo[0]);
    glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
    glViewport(0, 0, atmoW[0], atmoH[0]);
    glUseProgram(progAtmoPre);
    const bool sun = fboGbuf && atmoSun[3] > 0.f && atmoSunPx[2] > 0.f;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboColor);
    glUniform2f(uApTexel, 1.f / float(fboW), 1.f / float(fboH));
    // im Dunkeln (Nacht, Höhle) glüht schon weniger Helles, und der Schein ist kräftiger: das Auge ist dann empfindlicher
    glUniform4f(uApThr, atmoThr - 0.12f * atmoDark, atmoThrW, 1.f + 2.f * atmoDark, atmoEmitK * (0.35f + 0.65f * atmoDark));
    for (int k = 0; k < 3; ++k) glUniform3fv(uApRay[k], 1, atmoRay[k]);
    glUniform4f(uApSun, atmoSun[0], atmoSun[1], atmoSun[2], sun ? atmoSun[3] * atmoSunK : 0.f);
    glUniform4fv(uApSunCol, 1, atmoSunCol);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    // 2. immer kleiner (breiter)
    glUseProgram(progAtmoDown);
    for (int i = 1; i < ATMO_LV; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, atmoFbo[i]);
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
        glViewport(0, 0, atmoW[i], atmoH[i]);
        glBindTexture(GL_TEXTURE_2D, atmoTex[i - 1]);
        glUniform2f(uAdTexel, 1.f / float(atmoW[i - 1]), 1.f / float(atmoH[i - 1]));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    // 3. von der kleinsten Stufe her zusammenlegen: am Ende der Mittelwert aller Stufen
    glUseProgram(progAtmoUp);
    for (int i = ATMO_LV - 2; i >= 0; --i) {
        const float n = float(ATMO_LV - 1 - i);
        glBindFramebuffer(GL_FRAMEBUFFER, atmoUpFbo[i]);
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
        glViewport(0, 0, atmoW[i], atmoH[i]);
        glActiveTexture(GL_TEXTURE0 + SHD_MASK_UNIT);
        glBindTexture(GL_TEXTURE_2D, atmoTex[i]);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, i == ATMO_LV - 2 ? atmoTex[i + 1] : atmoUpTex[i + 1]);
        glUniform2f(uAuTexel, 1.f / float(atmoW[i + 1]), 1.f / float(atmoH[i + 1]));
        glUniform2f(uAuK, n / (n + 1.f), 1.f / (n + 1.f));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
}

void Game::beginWorldTarget() {
    fboOn = false;
    if (!worldTargetNeeded() || W <= 0 || H <= 0) { shdNow = false; atmoNow = false; return; }
    const int pct = worldPct();
    const int rw = std::max(16, W * pct / 100), rh = std::max(16, H * pct / 100);
    if (!ensureFbo(rw, rh, shdNow || atmoNow)) { shdNow = false; atmoNow = false; return; }  // ab 2.28 auch für GLUEHEN, FILMLOOK, NEBEL (mit lesbarer Tiefe)
    if (!fboGbuf) shdNow = false;  // (Schattenbild auf diesem Gerät nicht möglich)
    if (atmoNow && fxCloudsOn && !atmoEnsureCloudTarget(rw, rh)) {  // ab 2.29 WOLKEN: REALISTISCH
        atmoNow = false; atmoFailed = true;
        LOGE("WOLKEN: Zwischenbild auf diesem Geraet nicht moeglich, GLUEHEN, FILMLOOK, NEBEL und WOLKEN wirken nicht");
    }
    if (atmoNow && fxGlowOn && !atmoEnsureTargets(rw, rh)) {  // ab 2.28 GLUEHEN: eigene Zwischenbilder
        atmoNow = false; atmoFailed = true;
        LOGE("GLUEHEN: Zwischenbilder auf diesem Geraet nicht moeglich, GLUEHEN, FILMLOOK und NEBEL wirken nicht");
    }
    fboOn = true;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, rw, rh);
}

// nach der Welt (vor der Oberfläche): Zwischenbild als Fläche in den sicheren Bereich des Bildschirms zeichnen
void Game::endWorldTarget() {
    if (!fboOn) return;
    fboOn = false;
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    if (atmoGlowNow) atmoBloom();  // ab 2.28 GLUEHEN: erst das Glühen (eigene Zwischenbilder)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(insL, insB, W, H);
    if (insL || insT || insR || insB) { glEnable(GL_SCISSOR_TEST); glScissor(insL, insB, W, H); }
    if (atmoGlowNow || atmoFilmNow) {  // ... dann Bild und Glühen zusammen durch die Farbkurve (ATMO_FINAL_FS statt BLIT_FS)
        glUseProgram(progAtmoFinal);
        glActiveTexture(GL_TEXTURE0 + SHD_MASK_UNIT);
        glBindTexture(GL_TEXTURE_2D, atmoGlowNow ? atmoUpTex[0] : fboColor);  // (ohne GLUEHEN zählt die Textur nicht: Stärke 0)
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboColor);
        glUniform3fv(uAfGain, 1, frameLook.gain); glUniform3fv(uAfOff, 1, frameLook.off);
        glUniform1f(uAfGamma, gammaInv());
        glUniform4f(uAfFilm, atmoGlowNow ? atmoBloomK : 0.f, 1.f, atmoFilmNow ? std::min(atmoKnee, 0.99f) : 1.f, atmoSat);
    } else {
    glUseProgram(progBlit);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboColor);
    glUniform1i(uBlitTex, 0);
    glUniform3fv(uBlitGain, 1, frameLook.gain); glUniform3fv(uBlitOff, 1, frameLook.off);  // ab 2.05 Farbkurve gleich hier
    glUniform1f(uBlitGamma, gammaInv());  // ab 2.18
    }
    gradeInBlit = true;
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUseProgram(progWorld);
}

void Game::captureThumb() {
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
bool Game::drawThumb(int slot, float x, float y, float s) {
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

// ----- Abbauen / Setzen -----
// Ungefähres Licht an einer Stelle für Tiere und Splitter (ab 1.55 aus drawMobs herausgelöst): Himmelslicht nach Tiefe unter
// der Oberfläche, Fackel- und Phantomlicht nach Abstand zu den Fackeln der Nachbar-Chunks
void Game::approxLight(float x, float y, float z, float& light, float& torchL, float& blueL) const {
    const int sh = world.surfaceHeight((int)std::floor(x), (int)std::floor(z));
    const float depth = sh < 0 ? 0.f : float(sh) - (y + 0.5f);
    // ab 1.45: in Höhlen fällt das Himmelslicht nach wenigen Blöcken auf 0; unter Bäumen und Dächern bleibt es hell.
    // ab 1.46 nie dunkler als Blöcke ohne Himmelslicht: die Textur bleibt erkennbar; ab 1.55 dunklere Höhlen (0,30 statt 0,45)
    light = 1.f;
    // ab 2.34 mit dem Himmelslicht, das auch die Blöcke an dieser Stelle haben. Bis 2.33 zählte nur, wie weit die oberste Stelle
    // der Spalte darüber lag: unter einem hohen Baum waren Tiere so dunkel wie in einer Höhle. Wo Tageslicht hinkommt, bleibt es
    // außerdem bei mindestens FIGURE_MIN, damit ihre Texturen zu sehen sind; ohne Tageslicht ist es dunkel wie bisher.
    if (depth > 0.f) {
        struct Memo { int x = INT32_MIN, y = 0, z = 0; float t = 0.f, l = 1.f; };
        static Memo memo[256];
        const int bx = (int)std::floor(x), by = (int)std::floor(y + 0.5f), bz = (int)std::floor(z);
        Memo& m = memo[(uint32_t(bx) * 73u ^ uint32_t(by) * 179u ^ uint32_t(bz) * 283u) & 255u];
        const float t = float(clockT);
        if (m.x != bx || m.y != by || m.z != bz || t < m.t || t - m.t > 0.4f) {
            const float lvl = float(by < 0 ? 0 : skyLevelAt(world, bx, by, bz));
            m = Memo{bx, by, bz, t, std::max(skyBrightness(lvl), skyBrightness(0.f) + (FIGURE_MIN - skyBrightness(0.f)) * std::min(1.f, lvl / 5.f))};
        }
        light = m.l;
    }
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
// ab 2.24 RAYTRACING: ULTRA: Tiere und Figuren werden nicht Bildpunkt für Bildpunkt beschattet. Damit sie im Schatten
// nicht hell herausstechen, geht für jede ein Strahl durch die Blöcke Richtung Sonne bzw. Mond (in halben Blöcken):
// 1 = frei, 0 = im Schatten; Laub nimmt einen Teil.
float Game::rtxSunAt(float x, float y, float z) const {
    float vis = 1.f;
    for (int i = 1; i <= 80 && vis > 0.05f; ++i) {
        const float t = 0.5f * float(i), py = y + frShL[1] * t;
        if (py >= float(CY)) break;
        const uint8_t b = world.get((int)std::floor(x + frShL[0] * t), (int)std::floor(py), (int)std::floor(z + frShL[2] * t));
        if (b == AIR) continue;
        if (isLeaves(b)) vis *= 0.8f;
        else if (fullCube(b) && shadowmap::caster(b)) return 0.f;
    }
    return vis;
}

// Licht einer Figur an dieser Stelle mit dem geworfenen Schatten (ohne ULTRA unverändert). ab 2.34 nur noch halb so stark und nie
// unter FIGURE_MIN: Auf Figuren fällt kein zurückgeworfenes Licht, das den Schatten wie bei den Blöcken wieder aufhellt.
float Game::rtxFigureLight(float light, float x, float y, float z) const {
    if (!rtxNow || shStrNow <= 0.f) return light;
    return std::max(std::min(light, FIGURE_MIN), light * (1.f - 0.5f * rtxShadowStr() * (1.f - rtxSunAt(x, y, z))));
}

void Game::mobLight(const Mob& m0, const Mob& m, float& light, float& torchL, float& blueL) {
    const int bx = (int)std::floor(m.x), by = (int)std::floor(m.y), bz = (int)std::floor(m.z);
    const float t = float(clockT);
    if (bx != m0.litX || by != m0.litY || bz != m0.litZ || t - m0.litAge > 0.5f || t < m0.litAge) {
        approxLight(m.x, m.y, m.z, m0.litL, m0.litT, m0.litB);
        m0.litL = rtxFigureLight(m0.litL, m.x, m.y + 0.6f, m.z);  // ab 2.24
        m0.litX = bx; m0.litY = by; m0.litZ = bz; m0.litAge = t;
    }
    // ab 2.34 weich nachgeführt (etwa 0,3 s), damit ein Tier beim Verlassen des Schattens nicht schlagartig hell wird
    const float dt = t - m0.litShowT;
    if (dt < 0.f || dt > 1.f) m0.litShow = m0.litL;
    else m0.litShow += (m0.litL - m0.litShow) * (1.f - std::exp(-dt * 8.f));
    m0.litShowT = t;
    light = m0.litShow; torchL = m0.litT; blueL = m0.litB;
}

// Boden unter (x, y, z) bis 6 Blöcke tiefer: Höhe der Oberkante, oder -1e9 ohne Boden
float Game::shadowGround(float x, float y, float z) const {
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

void Game::addShadow(float x, float y, float z, float radius, float strength) {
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

void Game::drawShadows(const Frustum& fr) {
    shadowV.clear();
    shadowCount = 0;
    if (lowPerf) return;
    for (const Mob& m0 : mobs) {
        const Mob m = interpMob(m0);
        const float dx = m.x - pos.x, dz = m.z - pos.z;
        if (dx * dx + dz * dz > 36.f * 36.f || m.type == MOB_EAGLE || m.type == MOB_JELLY || m.type == MOB_ORCA || m.vanish >= 0.f) continue;
        if (!fr.box(m.x - 2.f, m.y - 6.f, m.z - 2.f, m.x + 2.f, m.y + 1.f, m.z + 2.f)) continue;
        if (hiddenByTerrain(m.x, m.y - 6.f, m.y + 1.f, m.z, 1.f)) continue;  // ab 2.13 hinter Gelände
        // ab 2.24 RAYTRACING: ULTRA: diese Tiere werfen echte Schatten in ihrer Form
        if (rtxNow && std::find(rtxObMobs.begin(), rtxObMobs.end(), &m0) != rtxObMobs.end()) continue;
        const MobInfo& mi = mobInfo(m.type);
        addShadow(m.x, m.y, m.z, std::max(0.3f, mi.radius * mi.scale * 1.75f), m.type == MOB_GHOST ? 0.25f : 0.62f);
    }
    if (thirdPersonOn() && !dead && !(rtxNow && rtxObN > 0)) addShadow(pos.x, pos.y, pos.z, 0.5f, 0.62f);  // (ab 2.24 mit ULTRA: echter Schatten)
    for (const ItemDrop& dr : drops) {
        const float ta = tickAlpha();
        const V3 dp = dr.hasPrev ? dr.pp + (dr.p - dr.pp) * ta : dr.p;
        if (hiddenByTerrain(dp.x, dp.y - 6.f, dp.y + 0.5f, dp.z, 0.3f)) continue;  // ab 2.13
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
        streamVerts(V.data(), V.size(), false);  // ab 2.07 über den Strompuffer
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
    }
    glUniform1f(uAlpha, 1.f);
    glUniform1f(uCut, 0.5f);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
}

void Game::collectMobVerts(const Frustum* fr, float maxD) {
    for (auto& v : mobVerts) v.clear();
    for (const Mob& m0 : mobs) {
        const Mob m = interpMob(m0);  // ab 1.55: zwischen den Welttakten weich gezeichnet
        const float dx = m.x - pos.x, dz = m.z - pos.z;
        if (dx * dx + dz * dz > maxD * maxD) continue;
        if (m.type != MOB_EAGLE && (std::fabs(dx) >= MOB_RANGE || std::fabs(dz) >= MOB_RANGE)) continue;  // ab 1.36: außerhalb von 4 Chunks gar nicht da (Adler ab 1.61 weiter)
        if (fr && !fr->box(m.x - 2.5f, m.y - 1.5f, m.z - 2.5f, m.x + 2.5f, m.y + 3.5f, m.z + 2.5f)) continue;  // ab 1.65: außerhalb des Blickfelds
        // ab 2.07 nicht, wenn alle Abschnitte, in denen das Tier steckt, verdeckt sind (Höhlen hinter Fels); ab 2.13 auch über
        // Chunkgrenzen hinweg geprüft
        if (fr && hiddenByTerrain(m.x, m.y - 1.5f, m.y + 3.5f, m.z, 1.f)) continue;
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

void Game::drawMobVerts(const Frustum& fr, float maxD) {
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
        streamVerts(V.data(), V.size(), true);  // ab 2.07 über den Strompuffer
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
        glDisableVertexAttribArray(5);
        ++mobDrawCalls;
    }
    glUniform3f(uTint, 1.f, 1.f, 1.f);
}

void Game::drawMobs(const Frustum& fr) {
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
            if (hiddenByTerrain(c.x, c.y - 1.f, c.y + 2.f, c.z, 1.5f)) continue;  // ab 2.13 hinter Gelände
            float alpha;
            corpsePose(c, CV, alpha);
            if (CV.empty() || alpha <= 0.01f) continue;
            glUniform1f(uAlpha, alpha);
            streamVerts(CV.data(), CV.size(), true);  // ab 2.07 über den Strompuffer
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)CV.size());
        }
        glDisableVertexAttribArray(5);
        glUniform1f(uAlpha, 1.f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    // ab 1.61: Heißluftballons und fliegende Steine der Steinschleuder, in der Außenperspektive der Spieler selbst
    V.clear();
    static std::vector<Vertex> veilV;  // ab 2.06 Schleiermond: der Spieler (mit Rüstung und Gegenstand) halb durchsichtig, zuletzt gezeichnet
    veilV.clear();
    if (thirdPersonOn() && !dead) {
        float light, torchL, blueL;
        approxLight(pos.x, pos.y + 1.f, pos.z, light, torchL, blueL);
        light = rtxFigureLight(light, pos.x, pos.y + 1.f, pos.z);  // ab 2.24 RAYTRACING: ULTRA: im Schatten dunkler
        const size_t v0 = V.size();
        const float tl = std::max(torchL, handLightKind() > 0.f ? 0.5f : 0.f);
        PlayerPose dposeBuf;
        const PlayerPose* dpose = dancePoseNow(dposeBuf);  // ab 2.23: tanzt gerade
        static const Stack noStack{};
        const Stack& held = dpose ? noStack : inv.slots[selected];  // beim Tanzen sind die Hände leer
        playerMesh(pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty(), dpose);
        {   // ab 1.67: Rüstung sichtbar
            int at[4];
            for (int k = 0; k < 4; ++k) { ArmorInfo ai; at[k] = (!inv.armor[k].empty() && armorInfo(inv.armor[k].type, ai)) ? TILE_ITEM0 + 131 + ai.tier : -1; }
            // ab 1.85: unzerstörbare Teile einzeln, damit ihre Ecken schimmern (violettes Licht, ein wandernder Glanzstreifen)
            int plain[4], shine[4];
            bool anyShine = false;
            const int frame = int(clockT * 6.0) & 3;
            for (int k = 0; k < 4; ++k) { const bool u = at[k] >= 0 && armorUnbreakable(inv.armor[k]); plain[k] = u ? -1 : at[k]; shine[k] = u ? TILE_ENCH0 + (at[k] - TILE_ITEM0 - 131) * 4 + frame : -1; anyShine |= u; }
            playerArmorMesh(plain, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty(), dpose);
            if (anyShine) {
                const size_t s0 = V.size();
                playerArmorMesh(shine, pos.x, pos.y, pos.z, yaw, pitch, bobPhase, bobAmp, swingPh, light, V, tl, !held.empty(), dpose);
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
        if (wearsAcc(ACC_VEIL)) { veilV.assign(V.begin() + long(v0), V.end()); V.resize(v0); }
    }
    if (mpActive()) mpPeerMeshes(V, maxD, &veilV);  // ab 2.03 Mitspieler (ab 2.06 mit Schleiermond durchsichtig)
    for (size_t i = 0; i < balloons.size(); ++i) {
        const Balloon& b = balloons[i];
        const float dx = b.x - pos.x, dz = b.z - pos.z;
        if (dx * dx + dz * dz > maxD * maxD) continue;
        if (hiddenByTerrain(b.x, b.y - 1.f, b.y + 6.f, b.z, 3.f)) continue;  // ab 2.13 hinter Gelände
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
        streamVerts(V.data(), V.size(), true);  // ab 2.07 über den Strompuffer
        glEnableVertexAttribArray(5);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
        glDisableVertexAttribArray(5);
    }
    if (!veilV.empty()) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glUniform1f(uAlpha, VEIL_ALPHA);
        streamVerts(veilV.data(), veilV.size(), true);  // ab 2.07 über den Strompuffer
        glEnableVertexAttribArray(5);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)veilV.size());
        glDisableVertexAttribArray(5);
        glUniform1f(uAlpha, 1.f);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    glEnable(GL_CULL_FACE);
}

// ----- Chunk-Streaming -----
// Ab 1.36 werden Chunk-Meshes kompakt hochgeladen (Leistung): Ecke 20 statt 32 Byte (Position als float, Texturkoordinaten
// als 16 Bit, Helligkeiten als 8 Bit) und Indizes nach Möglichkeit als 16 Bit. Das halbiert fast den Speicher und die
// Datenmenge, die die Grafikkarte pro Bild lesen muss.
// ab 1.65 kompakte Ecken (16 statt 20 Byte): Lage relativ zum Chunk in 1/256 Block (mit 32 Blöcken Rand, damit nichts negativ wird)
// Felder auf 4 Byte ausgerichtet (Texturkoordinaten ab Byte 8): viele Handy-Grafikchips lesen nicht ausgerichtete Attribute falsch
void Game::setChunkAttribs() {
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
    glVertexAttribPointer(7, 4, GL_UNSIGNED_BYTE, GL_TRUE, st, (void*)16);  // ab 2.04 Ecken-Verdunklung (nur im VAO der Chunks)
}

// Abschnitte (mask) eines Chunk-Puffers ersetzen: newPv/newLoc/newSolid gelten für die Abschnitte in mask
void Game::rebuildBuf(GpuBuf& g, uint8_t mask, std::vector<PackedVertex>* newPv, std::vector<uint32_t>* newLoc, const uint32_t* newSolid,
                       const uint32_t (*newGrp)[2 * (FACE_GROUPS + 1)], const uint32_t (*newLgrp)[2 * FACE_GROUPS], uint8_t cls) {
    constexpr int S = Mesh::SECTIONS;
    const GLsizei st = sizeof(PackedVertex);
    uint32_t nV[S], vB[S + 1];
    vB[0] = 0;
    for (int s = 0; s < S; ++s) { nV[s] = (mask >> s & 1) ? uint32_t(newPv[s].size()) : g.nV[s]; vB[s + 1] = vB[s] + nV[s]; }
    const uint32_t totalV = vB[S];
    for (int s = 0; s < S; ++s) {
        if (!(mask >> s & 1)) continue;
        g.nSolid[s] = newSolid[s];
        std::copy(newGrp[s], newGrp[s] + 2 * (FACE_GROUPS + 1), g.grp[s]);
        std::copy(newLgrp[s], newLgrp[s] + 2 * FACE_GROUPS, g.lgrp[s]);
        g.loc[s].clear(); g.loc32[s].clear();
        if (nV[s] < 65536) { g.loc[s].assign(newLoc[s].begin(), newLoc[s].end()); g.loc[s].shrink_to_fit(); }
        else { g.loc32[s].swap(newLoc[s]); g.loc[s].shrink_to_fit(); }
    }
    if (totalV == 0) {  // nichts mehr da: Puffer freigeben
        if (g.vao) { glDeleteVertexArrays(1, &g.vao); glDeleteBuffers(1, &g.vbo); glDeleteBuffers(1, &g.ibo); }
        g.vao = g.vbo = g.ibo = 0;
        for (int s = 0; s < S; ++s) { g.nV[s] = 0; std::vector<uint16_t>().swap(g.loc[s]); std::vector<uint32_t>().swap(g.loc32[s]); g.nSolid[s] = 0; }
        std::fill(std::begin(g.vBase), std::end(g.vBase), 0u); std::fill(std::begin(g.sOff), std::end(g.sOff), 0u); std::fill(std::begin(g.cOff), std::end(g.cOff), 0u);
        for (auto& gr : g.grp) std::fill(std::begin(gr), std::end(gr), 0u);  // ab 2.13
        for (auto& gr : g.lgrp) std::fill(std::begin(gr), std::end(gr), 0u);
        g.fullN = 0; g.cls = cls;
        return;
    }
    // Ecken: neuer Puffer; unveränderte Abschnitte kopiert die Grafikeinheit aus dem alten
    GLuint nvbo = 0;
    glGenBuffers(1, &nvbo);
    glBindBuffer(GL_COPY_WRITE_BUFFER, nvbo);
    glBufferData(GL_COPY_WRITE_BUFFER, GLsizeiptr(totalV) * st, nullptr, GL_STATIC_DRAW);
    if (g.vbo) glBindBuffer(GL_COPY_READ_BUFFER, g.vbo);
    for (int s = 0; s < S; ++s) {
        if (!nV[s]) continue;
        if (mask >> s & 1) glBufferSubData(GL_COPY_WRITE_BUFFER, GLintptr(vB[s]) * st, GLsizeiptr(nV[s]) * st, newPv[s].data());
        else if (g.vbo) glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, GLintptr(g.vBase[s]) * st, GLintptr(vB[s]) * st, GLsizeiptr(nV[s]) * st);
    }
    glBindBuffer(GL_COPY_READ_BUFFER, 0);
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    if (g.vbo) glDeleteBuffers(1, &g.vbo);
    g.vbo = nvbo;
    for (int s = 0; s < S; ++s) g.nV[s] = nV[s];
    std::copy(vB, vB + S + 1, g.vBase);
    g.i16 = totalV < 65536;
    const bool fresh = !g.vao;
    if (fresh) { glGenVertexArrays(1, &g.vao); glGenBuffers(1, &g.ibo); }
    glBindVertexArray(g.vao);
    glBindBuffer(GL_ARRAY_BUFFER, g.vbo);
    setChunkAttribs();  // zeigt jetzt auf den neuen Eckenpuffer (im VAO gespeichert)
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ibo);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);          // (gehört nicht zum VAO: sonst lesen spätere Zeichnungen ohne Puffer daraus)
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);  // (VAO 0)
    writeIbo(g, cls);
}

// ab 2.13 Indexpuffer neu schreiben, nur mit den Richtungsgruppen in cls (Bit g = Gruppe g). Erst alle deckenden Dreiecke
// (Abschnitt 0..7), dann alle mit Alpha-Test; je Abschnitt die gewählten Gruppen hintereinander.
// ab 2.33 mit LEAF_FAR: Das Laub steht bei den deckenden Dreiecken (gezeichnet ohne discard, aus den Kacheln ohne Löcher). So kann
// der Grafikchip Verdecktes sofort verwerfen, und die Flächen zwischen zwei Laubblöcken, die dann niemand sehen kann, fallen weg.
void Game::writeIbo(GpuBuf& g, uint8_t cls) {
    constexpr int S = Mesh::SECTIONS, G = FACE_GROUPS;
    if (!g.vao) return;
    g.cls = cls;
    uint32_t nI = 0;
    g.fullN = 0;
    for (int s = 0; s < S; ++s)
        for (int pi = 0; pi < 2; ++pi)
            for (int gi = 0; gi < G; ++gi) {
                const uint32_t n = g.grp[s][pi * (G + 1) + gi + 1] - g.grp[s][pi * (G + 1) + gi];
                g.fullN += n;
                if (cls >> gi & 1) nI += n;
            }
    static std::vector<uint16_t> i16v;
    static std::vector<uint32_t> i32v;
    if (g.i16) i16v.resize(nI); else i32v.resize(nI);
    uint32_t k = 0;
    for (int pi = 0; pi < 2; ++pi) {
        uint32_t* off = pi ? g.cOff : g.sOff;
        for (int s = 0; s < S; ++s) {
            off[s] = k;
            const uint32_t partBase = pi ? g.nSolid[s] : 0u, vb = g.vBase[s];
            for (int gi = 0; gi < G; ++gi) {
                if (!(cls >> gi & 1)) continue;
                auto put = [&](uint32_t a, uint32_t b) {
                    if (g.i16) { for (uint32_t i = a; i < b; ++i) i16v[k++] = uint16_t(g.locAt(s, i) + vb); }
                    else { for (uint32_t i = a; i < b; ++i) i32v[k++] = g.locAt(s, i) + vb; }
                };
                const uint32_t a = partBase + g.grp[s][pi * (G + 1) + gi], b = partBase + g.grp[s][pi * (G + 1) + gi + 1];
                if (!(cls & LEAF_FAR)) { put(a, b); continue; }
                const uint32_t l0 = g.nSolid[s] + g.lgrp[s][2 * gi], l1 = g.nSolid[s] + g.lgrp[s][2 * gi + 1];
                if (pi) put(a, l0); else { put(a, b); put(l0, l1); }
            }
        }
        off[S] = k;
    }
    nI = k;  // (mit LEAF_FAR weniger als gezählt)
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g.ibo);
    if (g.i16) glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(std::max<uint32_t>(nI, 1)) * 2, nI ? i16v.data() : nullptr, GL_STATIC_DRAW);
    else glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(std::max<uint32_t>(nI, 1)) * 4, nI ? i32v.data() : nullptr, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void Game::freeBuf(GpuBuf& g) {
    if (g.vao) { glDeleteVertexArrays(1, &g.vao); glDeleteBuffers(1, &g.vbo); glDeleteBuffers(1, &g.ibo); }
    g = GpuBuf();
}

uint8_t Game::faceClass(int cx, int cz, uint8_t cur) const {
    const float x0 = float(cx * CX), z0 = float(cz * CZ);
    // ab 2.33 fernes Laub ganz deckend; mit etwas Spielraum, damit ein Chunk am Rand nicht hin und her wechselt
    uint8_t leaf = 0;
    if (leafFarOn && progSolid && !xray && !sulfurView) {
        const float dx = std::max(0.f, std::max(x0 - faceCam.x, faceCam.x - (x0 + float(CX))));
        const float dz = std::max(0.f, std::max(z0 - faceCam.z, faceCam.z - (z0 + float(CZ))));
        const float lim = LEAF_FAR_D - ((cur & LEAF_FAR) ? 8.f : 0.f);
        if (dx * dx + dz * dz > lim * lim) leaf = LEAF_FAR;
    }
    if (!faceCullOn || noclip) return uint8_t(((1u << FACE_GROUPS) - 1) | leaf);
    uint8_t c = uint8_t(1 | leaf);  // oben, unten, schräg: immer
    if (faceCam.x > x0 - FACE_MARGIN) c |= 2;              // +x
    if (faceCam.x < x0 + float(CX) + FACE_MARGIN) c |= 4;  // -x
    if (faceCam.z > z0 - FACE_MARGIN) c |= 8;              // +z
    if (faceCam.z < z0 + float(CZ) + FACE_MARGIN) c |= 16; // -z
    return c;
}

// vor dem Zeichnen: fehlt einem Chunk eine nötige Gruppe, sofort neu schreiben; überflüssige Gruppen nach und nach entfernen
void Game::updateFaceClasses(const std::vector<std::pair<const GpuChunk*, std::array<int, 3>>>& list, int budget) {
    for (const auto& t : list) {
        GpuChunk& g = const_cast<GpuChunk&>(*t.first);
        if (!g.s.vao) continue;
        const uint8_t want = faceClass(t.second[0], t.second[1], g.s.cls);
        if (want == g.s.cls) continue;
        const bool missing = (want & ~g.s.cls & ((1u << FACE_GROUPS) - 1)) != 0;  // (der Wechsel des Laubs hat Zeit)
        if (!missing && budget <= 0) continue;
        if (!missing) --budget;
        writeIbo(g.s, want);
        ++faceRewrites;
    }
}

void Game::upload(GpuChunk& g, PackedChunk& pc, const uint64_t* vis, int cx, int cz, uint64_t seq) {
    if (!seq) seq = ++meshSeq;
    uint8_t mask = 0;
    for (int s = 0; s < Mesh::SECTIONS; ++s) {
        if (!(pc.mask >> s & 1) || seq < g.secSeq[s]) continue;
        mask |= uint8_t(1u << s);
        g.secSeq[s] = seq;
        g.vis[s] = vis[s];
    }
    if (mask) {
        std::vector<PackedVertex>* pvS = pc.s.pv; std::vector<uint32_t>* locS = pc.s.loc;
        std::vector<PackedVertex>* pvW = pc.w.pv; std::vector<uint32_t>* locW = pc.w.loc;
        rebuildBuf(g.s, mask, pvS, locS, pc.s.nSolid, pc.s.grp, pc.s.lgrp, faceClass(cx, cz, g.s.cls));  // ab 2.13 gleich mit den nötigen Richtungen
        rebuildBuf(g.w, mask, pvW, locW, pc.w.nSolid, pc.w.grp, pc.w.lgrp, (1u << FACE_GROUPS) - 1);
    }
    g.hasVis = true;
    g.count = GLsizei(g.s.fullN);  // ab 2.13 alle Gruppen (ob gerade welche weggelassen sind, entscheidet erst das Zeichnen)
    g.wcount = g.w.count();
    g.seq = std::max(g.seq, seq);
    shadowChunk(cx, cz);  // ab 2.13 Höhen für die geworfenen Schatten (bei jedem neuen Mesh, also auch nach Bauen und Abbauen)
    rtDirty(cx, cz);      // ab 2.19 ebenso die Blöcke für die Strahlen (RAYTRACING)
}

// aus einem fertigen Mesh (Tests, Sonderfälle): erst packen, dann hochladen
void Game::upload(GpuChunk& g, const Mesh& m, int cx, int cz, uint64_t seq) {
    static PackedChunk pc;
    packMesh(m, cx, cz, pc);
    upload(g, pc, m.vis, cx, cz, seq);
}

void Game::playerChunk(int& pcx, int& pcz) const {
    pcx = World::floorDiv((int)std::floor(pos.x), CX);
    pcz = World::floorDiv((int)std::floor(pos.z), CZ);
}

bool Game::lodWork(LodGenState& g, LodJob& j, LodResult& r) {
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

void Game::lodRect(int lvl, int tx, int tz, float& x0, float& z0, float& x1, float& z1) {
    const float T = float(lod::tileBlocks(lvl));
    x0 = tx * T; z0 = tz * T; x1 = x0 + T; z1 = z0 + T;
}

float Game::lodDist(int lvl, int tx, int tz) const {
    float x0, z0, x1, z1; lodRect(lvl, tx, tz, x0, z0, x1, z1);
    const float dx = std::max({x0 - pos.x, 0.f, pos.x - x1}), dz = std::max({z0 - pos.z, 0.f, pos.z - z1});
    return std::sqrt(dx * dx + dz * dz);
}

void Game::lodEnsure() {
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
void Game::lodLoseGL() {
    for (auto& kv : lodNodes) { kv.second.vao = kv.second.vbo = kv.second.ibo = 0; kv.second.n = 0; }
    lodNodes.clear();
    lodPalTex = lodNoiseTex = lodMaskTex = lodMaskTex2 = 0;
    lodWasActive = false;  // beim nächsten Bild sauber neu beginnen
}

void Game::lodFreeNode(LodNode& n) {
    if (n.vao) glDeleteVertexArrays(1, &n.vao);
    if (n.vbo) glDeleteBuffers(1, &n.vbo);
    if (n.ibo) glDeleteBuffers(1, &n.ibo);
    n.vao = n.vbo = n.ibo = 0; n.n = 0; n.ready = false;
}

// alles verwerfen (Welt gewechselt, LOD aus): neue Epoche, Ergebnisse alter Aufträge werden verworfen
void Game::lodClear() {
    for (auto& kv : lodNodes) lodFreeNode(kv.second);
    lodNodes.clear(); lodDesired.clear(); lodDesiredSet.clear(); lodPinSeq.clear(); lodPinQueue.clear(); lodPinQueued.clear(); lodParkScanT = -1e9;
    ++lodEpoch;
    lodStore->clear();
    lodStore->epoch = lodEpoch;
    lodRaw->clear();
    lodRaw->epoch = lodEpoch;
    for (auto& kv : gpu) kv.second.realA = 1.f;
}

std::shared_ptr<lod::ChunkSum> Game::lodSummarize(const Chunk& c) const {
    auto s = std::make_shared<lod::ChunkSum>();
    uint8_t il[256]; lodIslands(c.cx, c.cz, il);
    lod::summarize(c.raw(), c.rawMeta(), c.biome.data(), *lodColors, *s, il);
    return s;
}

// Kacheln, die den Chunk enthalten, neu bauen lassen (die alte bleibt sichtbar, bis die neue da ist)
void Game::lodInvalidate(int cx, int cz) {
    for (int l = 1; l <= lod::LEVELS; ++l) {
        const int tc = lod::tileChunks(l);
        auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
        if (it != lodNodes.end() && (it->second.ready || it->second.requested)) { it->second.stale = true; it->second.requested = false; }
    }
}

// veränderte Chunks: Zusammenfassung aus dem echten Inhalt (auch ausgelagerte), damit das LOD die Bauten zeigt
void Game::lodPinEdited(bool all, int pcx, int pcz) {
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

void Game::lodPinStep() {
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

bool Game::lodShownAt(int cx, int cz) const {  // irgendeine gezeigte Kachel (auch beim Überblenden) über diesem Chunk?
    for (int l = 1; l <= lod::LEVELS; ++l) {
        const int tc = lod::tileChunks(l);
        auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
        if (it != lodNodes.end() && it->second.mode != 0) return true;
    }
    return false;
}

bool Game::lodCovered(int cx, int cz) const {  // zeigt das LOD diesen Chunk vollständig (fertig, nicht veraltet)?
    for (int l = 1; l <= lod::LEVELS; ++l) {
        const int tc = lod::tileChunks(l);
        auto it = lodNodes.find(lod::tkey(l, floorDivI(cx, tc), floorDivI(cz, tc)));
        if (it != lodNodes.end() && it->second.mode == 2 && !it->second.stale) return true;
    }
    return false;
}

void Game::lodUpload(LodNode& n, const lod::TileMesh& m) {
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
void Game::lodCollect(int lvl, int tx, int tz, float R, float D1, double t) {
    const float d = lodDist(lvl, tx, tz);
    if (d > R) return;
    LodNode& n = lodNodes[lod::tkey(lvl, tx, tz)];
    n.lvl = lvl; n.tx = tx; n.tz = tz; n.seen = t;
    if (lvl > 1) {
        const float Dk = std::max(lod::splitDist(lvl), D1 + 32.f);  // ab 2.10 feste Grenzen (bis 2.09 D1 * 2^(Stufe-1))
        n.split = n.split ? d < Dk * 1.1f : d < Dk * 0.9f;
        if (n.split) {
            for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) lodCollect(lvl - 1, tx * 2 + a, tz * 2 + b, R, D1, t);
            return;
        }
    }
    lodDesired.push_back(lod::tkey(lvl, tx, tz));
}

bool Game::lodInside(const LodNode& a, const LodNode& b) {  // liegt a (feiner) in b?
    if (a.lvl >= b.lvl) return false;
    const int sh = b.lvl - a.lvl;
    return (a.tx >> sh) == b.tx && (a.tz >> sh) == b.tz;
}

void Game::farReset() {  // alle Einträge vergessen (neue Welt, neuer Kontext)
    farSlots.assign(size_t(FAR_CN * FAR_CN), FarSlot());
    farTop.assign(size_t(FAR_CN * FAR_CN * 4), uint8_t(0));
    for (size_t i = 1; i < farTop.size(); i += 4) farTop[i] = 255;  // (leer: r = 0, g = 255, b = 0)
    farTopDirty = true; farPcx = farPcz = INT32_MIN; farCursor = 0; farFilled = 0; farMaxH = 0.f;
}

bool Game::farEnsure() {
    if (farTex) return true;
    GLint units = 0;
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &units);
    if (units <= FAR_UNIT) return false;
    glActiveTexture(GL_TEXTURE0 + FAR_UNIT);
    glGenTextures(1, &farTex);
    glBindTexture(GL_TEXTURE_2D_ARRAY, farTex);
    glTexStorage3D(GL_TEXTURE_2D_ARRAY, 7, GL_RGBA8, FAR_N, FAR_N, FAR_LAYERS);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 6);
    glActiveTexture(GL_TEXTURE0);
    farReset();
    if (farOrder.empty()) {
        for (int dz = -FAR_R; dz <= FAR_R; ++dz)
            for (int dx = -FAR_R; dx <= FAR_R; ++dx)
                if (std::max(std::abs(dx), std::abs(dz)) > FAR_SKIP) farOrder.push_back({int8_t(dx), int8_t(dz)});
        std::sort(farOrder.begin(), farOrder.end(), [](const auto& a, const auto& b) {
            const int da = a.first * a.first + a.second * a.second, db = b.first * b.first + b.second * b.second;
            return da != db ? da < db : (a.second != b.second ? a.second < b.second : a.first < b.first);
        });
    }
    return true;
}

// einen Chunk eintragen
void Game::farWrite(int cx, int cz, const lod::ChunkSum& sum) {
    static uint8_t px[FAR_LAYERS][CX * CZ * 4];
    // Schranken (siehe FAR_LIB): r = vom Boden aufragend, g und b = Unter- und Oberkante dessen, was schwebt
    uint8_t m4[16 * 4];
    for (int i = 0; i < 16; ++i) { m4[i * 4] = 0; m4[i * 4 + 1] = 255; m4[i * 4 + 2] = 0; m4[i * 4 + 3] = 0; }
    int top = 1, fLo = 255, fHi = 0;  // (top mindestens 1: der Eintrag gilt)
    for (int z = 0; z < CZ; ++z)
        for (int x = 0; x < CX; ++x) {
            const lod::ColSum& c = sum[size_t(z * 16 + x)];
            const size_t i = size_t(z * CX + x) * 4;
            const uint8_t cTop = c.cTop;
            // die Krone reicht in der Spalte des Stamms bis auf dessen Fuß (der Stamm bekommt so die Farbe des Laubs)
            const uint8_t cBot = cTop ? (c.trunk ? std::min(c.cBot, c.tBot) : c.cBot) : uint8_t(0);
            const uint8_t iTop = c.iTop > c.iBot ? c.iTop : uint8_t(0);
            px[0][i] = c.h; px[0][i + 1] = cTop; px[0][i + 2] = iTop ? c.iBot : uint8_t(0); px[0][i + 3] = iTop;
            px[1][i] = cBot; px[1][i + 1] = uint8_t(std::min<int>(c.midD, 15)); px[1][i + 2] = uint8_t(c.deep >> 8); px[1][i + 3] = uint8_t(c.deep & 255);
            px[2][i] = uint8_t(c.side >> 8); px[2][i + 1] = uint8_t(c.side & 255); px[2][i + 2] = uint8_t(c.top >> 8); px[2][i + 3] = uint8_t(c.top & 255);
            px[3][i] = uint8_t(c.cCol >> 8); px[3][i + 1] = uint8_t(c.cCol & 255); px[3][i + 2] = uint8_t(c.iDeep >> 8); px[3][i + 3] = uint8_t(c.iDeep & 255);
            uint8_t* q = &m4[size_t((z / 4) * 4 + x / 4) * 4];
            int g = c.h, lo = 255, hi = 0;
            if (cTop) { if (cBot <= c.h) g = std::max<int>(g, cTop); else { lo = cBot; hi = cTop; } }
            if (iTop) { lo = std::min<int>(lo, c.iBot); hi = std::max<int>(hi, iTop); }
            q[0] = uint8_t(std::max<int>(q[0], g)); q[1] = uint8_t(std::min<int>(q[1], lo)); q[2] = uint8_t(std::max<int>(q[2], hi));
            top = std::max(top, g); fLo = std::min(fLo, lo); fHi = std::max(fHi, hi);
        }
    const int x0 = (cx * CX) & (FAR_N - 1), z0 = (cz * CZ) & (FAR_N - 1);
    glActiveTexture(GL_TEXTURE0 + FAR_UNIT);
    glBindTexture(GL_TEXTURE_2D_ARRAY, farTex);
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, x0, z0, 0, CX, CZ, FAR_LAYERS, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 2, x0 / 4, z0 / 4, 0, 4, 4, 1, GL_RGBA, GL_UNSIGNED_BYTE, m4);
    glActiveTexture(GL_TEXTURE0);
    uint8_t* ft = &farTop[farSlotIdx(cx, cz) * 4];
    ft[0] = uint8_t(std::min(top, 255)); ft[1] = uint8_t(fLo); ft[2] = uint8_t(fHi);
    farTopDirty = true;
    ++farUploads;
}

// einmal je Bild, solange mit Strahlen gezeichnet wird: Fenster nachführen, ein paar Chunks prüfen; setzt frFarP
void Game::farUpdate() {
    frFarP[2] = 0.f;
    if (!farOn || !farEnsure()) return;
    if (farEpoch != genEpoch) { farEpoch = genEpoch; farReset(); }
    if (!lodColors) lodColors = std::make_shared<lod::TileColors>();
    if (!lodColors->ready) { if (atlasPx.empty()) return; lodColors->build(atlasPx); }
    int pcx, pcz; playerChunk(pcx, pcz);
    if (pcx != farPcx || pcz != farPcz) {
        // das Fenster hat sich verschoben: Einträge, die einem anderen Chunk gehören (die Textur läuft um), gelten nicht mehr
        farPcx = pcx; farPcz = pcz;
        for (int dz = -FAR_R; dz <= FAR_R; ++dz)
            for (int dx = -FAR_R; dx <= FAR_R; ++dx) {
                const int cx = pcx + dx, cz = pcz + dz;
                const size_t si = farSlotIdx(cx, cz);
                FarSlot& sl = farSlots[si];
                if (sl.cx == cx && sl.cz == cz) continue;
                if (farTop[si * 4]) { farTop[si * 4] = 0; farTop[si * 4 + 1] = 255; farTop[si * 4 + 2] = 0; farTopDirty = true; --farFilled; }
                sl = FarSlot();
            }
    }
    int uploads = FAR_PER_FRAME;
    for (int n = 0; n < FAR_CHECKS && uploads > 0 && !farOrder.empty(); ++n) {
        if (farCursor >= farOrder.size()) farCursor = 0;
        const auto o = farOrder[farCursor++];
        const int cx = pcx + o.first, cz = pcz + o.second;
        const size_t si = farSlotIdx(cx, cz);
        FarSlot& sl = farSlots[si];
        const Chunk* c = world.find(cx, cz);
        std::shared_ptr<const lod::ChunkSum> s;
        if (!c || !c->edited) s = lodStore->get(cx, cz);
        const bool real = c && !s;
        const bool same = sl.cx == cx && sl.cz == cz;
        if (same && sl.real == real && (real ? sl.seq == c->modSeq : sl.sum == s)) continue;
        if (!real && !s) continue;  // (noch) nichts bekannt: der Eintrag bleibt leer bzw. beim alten Stand
        if (real) {
            const double t0 = now();
            s = lodSummarize(*c);
            farSumMs += (now() - t0) * 1000.0;
        }
        if (!farTop[si * 4]) ++farFilled;
        farWrite(cx, cz, *s);
        sl.cx = cx; sl.cz = cz; sl.real = real; sl.seq = real ? c->modSeq : 0u; sl.sum = real ? nullptr : s;
        --uploads;
    }
    if (farTopDirty) {
        farTopDirty = false;
        glActiveTexture(GL_TEXTURE0 + FAR_UNIT);
        glBindTexture(GL_TEXTURE_2D_ARRAY, farTex);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 4, 0, 0, 0, FAR_CN, FAR_CN, 1, GL_RGBA, GL_UNSIGNED_BYTE, farTop.data());
        // Stufe 6: höchste Zelle je 4 x 4 Chunks
        uint8_t top6[(FAR_CN / 4) * (FAR_CN / 4) * 4];
        for (size_t i = 0; i < sizeof top6; i += 4) { top6[i] = 0; top6[i + 1] = 255; top6[i + 2] = 0; top6[i + 3] = 0; }
        int m = 0;
        for (int z = 0; z < FAR_CN; ++z)
            for (int x = 0; x < FAR_CN; ++x) {
                const uint8_t* v = &farTop[size_t(z * FAR_CN + x) * 4];
                uint8_t* q = &top6[size_t((z / 4) * (FAR_CN / 4) + x / 4) * 4];
                q[0] = std::max(q[0], v[0]); q[1] = std::min(q[1], v[1]); q[2] = std::max(q[2], v[2]);
                m = std::max<int>({m, v[0], v[2]});
            }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 6, 0, 0, 0, FAR_CN / 4, FAR_CN / 4, 1, GL_RGBA, GL_UNSIGNED_BYTE, top6);
        glActiveTexture(GL_TEXTURE0);
        farMaxH = float(m);
    }
    // bei kleiner Sichtweite verdeckt der Nebel alles jenseits der Blockdaten: dort braucht kein Strahl die Karte
    if (farFilled <= 0 || fogEnd() <= rt::CLIP + 2.f) return;
    auto wrap = [](float v) { const int i = int(v) % FAR_N; return float(i < 0 ? i + FAR_N : i); };
    frFarP[0] = wrap(rOrg[0]); frFarP[1] = wrap(rOrg[2]);
    frFarP[2] = float(std::min(FAR_R, viewR + 1) * 16);
    frFarP[3] = farMaxH + 0.5f;
}

void Game::farPlaneUpdate(float wx, float wz) {
    const double t = now();
    const float dx = wx - farPlaneX, dz = wz - farPlaneZ;
    if (t - farPlaneT < 0.5 && dx * dx + dz * dz < 16.f) return;
    farPlaneT = t; farPlaneX = wx; farPlaneZ = wz;
    static const int R[9] = {0, 5, 11, 18, 27, 38, 52, 68, 84};
    int votes[CY] = {};
    const int bx = int(std::floor(wx)), bz = int(std::floor(wz));
    for (int ri = 0; ri < 9; ++ri)
        for (int a = 0; a < (ri ? 12 : 1); ++a) {
            const float an = float(a) * 0.5235988f + float(ri) * 0.26f;
            const int x = bx + int(std::lround(std::cos(an) * float(R[ri]))), z = bz + int(std::lround(std::sin(an) * float(R[ri])));
            const Chunk* c = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
            if (!c) continue;
            for (int y = CY - 1; y > 0; --y) {
                const uint8_t b = c->get(x & (CX - 1), y, z & (CZ - 1));
                if (b == WATER) { ++votes[y]; break; }
                if (!wmap::seeThrough(b)) break;
            }
        }
    int best = -1, bn = 0;
    for (int y = 1; y < CY; ++y) if (votes[y] > bn) { bn = votes[y]; best = y; }
    farPlaneWater = best >= 0;
    if (best < 0) return;  // kein Wasser in der Nähe: bei der bisherigen Höhe bleiben (das Fernbild entfällt)
    const int cur = int(std::floor(farPlaneY));
    if (cur >= 1 && cur < CY && votes[cur] * 5 >= bn * 3) return;  // die bisherige Fläche ist noch gut vertreten
    farPlaneY = float(best) + 0.9f;
}

bool Game::farBufEnsure() {
    if (farBufFailed) return false;
    if (!progFarBuf) {
        const std::string fs = std::string(FARBUF_HEAD) + FAR_LIB + FARBUF_MAIN;
        progFarBuf = buildProgram(BLIT_VS, fs.c_str());
        GLint ok = 0;
        if (progFarBuf) glGetProgramiv(progFarBuf, GL_LINK_STATUS, &ok);
        if (!ok) {
            if (progFarBuf) glDeleteProgram(progFarBuf);
            progFarBuf = 0; farBufFailed = true;
            LOGE("RAYTRACING: Fernbild der Spiegelungen nicht moeglich, das Wasser sucht je Bildpunkt");
            return false;
        }
        glUseProgram(progFarBuf);
        glUniform1i(glGetUniformLocation(progFarBuf, "u_far"), FAR_UNIT);
        uFbRay[0] = glGetUniformLocation(progFarBuf, "u_ray0"); uFbRay[1] = glGetUniformLocation(progFarBuf, "u_rayX"); uFbRay[2] = glGetUniformLocation(progFarBuf, "u_rayY");
        uFbSize = glGetUniformLocation(progFarBuf, "u_gSize"); uFbCam = glGetUniformLocation(progFarBuf, "u_camPos"); uFbPlane = glGetUniformLocation(progFarBuf, "u_plane");
        uFbBox = glGetUniformLocation(progFarBuf, "u_rtBox"); uFbFarP = glGetUniformLocation(progFarBuf, "u_farP");
    }
    const int w = std::max(1, (fboW + 3) / 4), hh = std::max(1, (fboH + 3) / 4);
    if (!farBufTex || w != farBufW || hh != farBufH) {
        if (farBufFbo) glDeleteFramebuffers(1, &farBufFbo);
        if (farBufTex) glDeleteTextures(1, &farBufTex);
        farBufW = w; farBufH = hh;
        glActiveTexture(GL_TEXTURE0 + FARBUF_UNIT);
        glGenTextures(1, &farBufTex);
        glBindTexture(GL_TEXTURE_2D, farBufTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, hh, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &farBufFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, farBufFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, farBufTex, 0);
        const bool okF = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glActiveTexture(GL_TEXTURE0);
        if (!okF) {
            glDeleteFramebuffers(1, &farBufFbo); glDeleteTextures(1, &farBufTex);
            farBufFbo = farBufTex = 0; farBufW = farBufH = 0; farBufFailed = true;
            return false;
        }
    }
    return true;
}

// einmal je Bild vor dem Wasser (camR = Kamera in Zeichenkoordinaten); danach ist der Zustand wie nach dem Schattenbild
void Game::farBufPass(const V3& camR, const V3& look, const V3& up) {
    farBufNow = false;
    if (!farBufOn || frFarP[2] <= 0.f || !progWater || farShaderOff || !fboOn || fboW <= 0) return;
    const bool ok = farBufEnsure();
    if (!ok) { glUseProgram(progWorld); return; }
    farPlaneUpdate(camR.x + rOrg[0], camR.z + rOrg[2]);
    // ohne offenes Wasser in der Nähe kein Fernbild (ein übersehener Tümpel sucht je Bildpunkt selbst)
    if (!farPlaneWater) { glUseProgram(progWorld); return; }
    const float th = std::tan(0.5f * float(fovDeg) * 3.14159265f / 180.f), asp = float(W) / float(H);
    const V3 rgt = normalize(cross(look, up)), u2 = cross(rgt, look);
    const float fw = float(fboW), fh = float(fboH);
    const float l[3] = {look.x, look.y, look.z}, r[3] = {rgt.x, rgt.y, rgt.z}, u[3] = {u2.x, u2.y, u2.z};
    float ray[3][3];
    for (int k = 0; k < 3; ++k) {
        ray[0][k] = l[k] - r[k] * th * asp - u[k] * th;
        ray[1][k] = r[k] * 2.f * th * asp / fw;
        ray[2][k] = u[k] * 2.f * th / fh;
        // (für das Wasser: Richtung -> Stelle im Bild)
        frFarX[k] = r[k] / (2.f * th * asp); frFarY[k] = u[k] / (2.f * th); frFarL[k] = l[k];
    }
    const GLboolean cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    for (int i = 1; i < 7; ++i) glDisableVertexAttribArray(GLuint(i));
    glEnableVertexAttribArray(0);
    static const float Q[8] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, Q);
    glBindFramebuffer(GL_FRAMEBUFFER, farBufFbo);
    static const GLenum COL0[1] = {GL_COLOR_ATTACHMENT0};
    glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, COL0);
    glViewport(0, 0, farBufW, farBufH);
    glUseProgram(progFarBuf);
    for (int k = 0; k < 3; ++k) glUniform3fv(uFbRay[k], 1, ray[k]);
    glUniform2f(uFbSize, fw, fh);
    glUniform3f(uFbCam, camR.x, camR.y, camR.z);
    glUniform2f(uFbPlane, farPlaneY, fogEnd() * wxFogMul);
    glUniform3fv(uFbBox, 1, frRtBox);
    glUniform4fv(uFbFarP, 1, frFarP);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, fboW, fboH);
    glActiveTexture(GL_TEXTURE0 + FARBUF_UNIT);
    glBindTexture(GL_TEXTURE_2D, farBufTex);
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (cull) glEnable(GL_CULL_FACE);
    if (blend) glEnable(GL_BLEND);
    for (int i = 1; i < 5; ++i) glEnableVertexAttribArray(GLuint(i));
    glUseProgram(progWorld);
    farBufNow = true;
}

// ab 2.33 so viele gewünschte Kacheln der fernen Landschaft gibt es noch nicht (für den Ladebildschirm)
int Game::lodPending() const {
    if (!lodWasActive) return 0;
    int n = 0;
    for (uint64_t k : lodDesired) { auto it = lodNodes.find(k); if (it == lodNodes.end() || !it->second.ready) ++n; }
    return n;
}

void Game::lodUpdate() {
    const double t = now();
    const float dt = lodLastT > 0.0 ? float(std::min(0.1, t - lodLastT)) : 0.f;
    lodLastT = t;
    const bool act = lodActive();
    if (act != lodWasActive || (act && lodGenEpochSeen != genEpoch)) {  // an/aus, neue Welt oder Weltwechsel: neu beginnen
        lodWasActive = act;
        lodGenEpochSeen = genEpoch;
        lodClear();
        rebuildOffsets();
        if (act) { lodEnsure(); lodPinPending = true; }  // (ab 2.11 erst, wenn die Kachelfarben da sind)
    }
    if (!act) return;
    lodEnsure();
    if (!lodColors->ready) { if (atlasPx.empty()) return; lodColors->build(atlasPx); }
    if (lodPinPending) { lodPinPending = false; int pcx, pcz; playerChunk(pcx, pcz); lodPinEdited(true, pcx, pcz); }
    int pcx, pcz; playerChunk(pcx, pcz);
    if (t - lodPinT > 0.5) { lodPinT = t; lodPinEdited(false, pcx, pcz); }
    lodPinStep();  // ab 2.01
    // 1. fertige Kacheln übernehmen: ab 2.00 höchstens eine je Bild (eine Kachel sind bis einige hundert KB für die Grafikeinheit;
    // vorher kamen beim Nachladen mehrere in einem Bild an)
    int lodUploads = 0;
    const int lodUpMax = mode == Mode::LOADING ? 4 : 1;  // ab 2.33
    for (int wi = 0; wi < 2 && lodUploads < lodUpMax; ++wi) {
        auto& w = lodW[size_t((wi + lodPopTurn) & 1)];
        LodResult r;
        while (lodUploads < lodUpMax && w->pop(r)) {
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
        // ab 2.32 mit Abstand beim Ausblenden: ein echter Chunk bleibt, bis er einen ganzen Chunk weiter draußen liegt (Meshes
        // gibt es bis r + 1). Bis 2.31 wechselte ein Chunk am Rand bei jedem Schritt vor und zurück zwischen echtem Gelände und
        // LOD, etwa ein Berg mit Höhle, der im LOD als glatte Wand erscheint.
        const int d2 = dx * dx + dz * dz, r1 = r + 1;
        const bool keep = g.realA > 0.f && d2 <= r1 * r1 + r1 && r < viewR;
        if (d2 <= r * r + r || keep) {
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
void Game::lodDraw(const Frustum& fr) {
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
    auto drawSet = [&](const std::vector<const LodNode*>& set, GLint locOff, bool dither, GLint locLo, GLint locHi) {
        for (const LodNode* np : set) {
            const LodNode& n = *np;
            float x0, z0, x1, z1; lodRect(n.lvl, n.tx, n.tz, x0, z0, x1, z1);
            glUniform3f(locOff, x0 - rOrg[0], 0.f, z0 - rOrg[2]);
            if (dither) { glUniform1f(locLo, n.mode == 3 ? n.f : 0.f); glUniform1f(locHi, n.mode == 1 ? n.f : 1.f); }
            glBindVertexArray(n.vao);
            glDrawElements(GL_TRIANGLES, n.n, GL_UNSIGNED_INT, (void*)0);
            lodTris += n.n / 3; ++lodDraws; ++statDraws;
        }
    };
    if (!calm.empty()) {
        const LodProg& L = lodProg[0];
        if (L.prog) {  // ab 2.10 eigenes Programm
            glUseProgram(L.prog);
            syncFromWorld(L.sync);
            glUniform1f(L.posScale, 1.f); glUniform1f(L.fade, 1.f);
            drawSet(calm, L.posOff, false, -1, -1);
        } else {
            glUseProgram(progSolid);  // (seine Uniform-Werte stammen vom festen Durchgang dieses Bildes)
            glUniform1f(uSolidPosScale, 1.f); glUniform1f(uSolidFade, 1.f);
            drawSet(calm, uSolidPosOff, false, -1, -1);
        }
        lodSolidDraws = int(calm.size());
        glUseProgram(progWorld);
    }
    if (!dith.empty()) {
        const LodProg& L = lodProg[1];
        if (L.prog) {
            glUseProgram(L.prog);
            syncFromWorld(L.sync);
            glUniform1f(L.posScale, 1.f); glUniform1f(L.fade, 1.f); glUniform1f(L.dith, 1.f); glUniform1f(L.maskOn, 1.f);
            drawSet(dith, L.posOff, true, L.dLo, L.dHi);
            glUseProgram(progWorld);
        } else {
            glUniform1f(uPosScale, 1.f);
            glUniform1f(uFade, 1.f);
            glUniform1f(uDith, 1.f);
            glUniform1f(uLodMaskOn, 1.f);
            drawSet(dith, uPosOff, true, uDLo, uDHi);
            glUniform1f(uDith, 0.f); glUniform1f(uLodMaskOn, 0.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, 1.f);
        }
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, tex);
    statTris += lodTris;
}

const std::vector<Vertex>& Game::handMesh(uint8_t t, uint16_t variant) {  // variant ab 1.67: zweites Treppenmaterial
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
        if (t == XITEM) { m = xitemBlock(variant); mmeta = m == CRUSHER_B ? 2 : 0; if (isRhodoShapeX(variant)) m = rhodoShapeMat(variant); }  // ab 1.81 auch Basalt und Basaltziegel
        const bool slabLike = isSlabItem(t) || (t == XITEM && isRhodoSlabX(variant)) || (t == PLASTIC && plasticForm(variant) == PF_SLAB);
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

void Game::mRot(float* m, int axis, float a) {  // 0 = um X, 1 = um Y, 2 = um Z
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

void Game::draw3DHand(const float* skyCol) {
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
        streamVerts(A.data(), A.size(), false);  // ab 2.07 über den Strompuffer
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
        streamVerts(A.data(), A.size(), false);  // ab 2.07 über den Strompuffer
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
    streamVerts(V.data(), V.size(), false);  // ab 2.07 über den Strompuffer
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)V.size());
}

void Game::drawHeldItem() {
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

void Game::drawBuf(GLuint vbo, GLuint ibo, GLsizei count) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(6 * sizeof(float)));
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(7 * sizeof(float)));
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, (void*)0);
}

void Game::drawClouds(const float* mvp, const V3& cam) {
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
    // ab 2.10 wieder Kästen (wie bis 2.00): 1. nur Tiefe, danach hat jedes Pixel genau die vorderste Wolkenfläche (keine
    // doppelt überblendeten Flächen)
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDrawArrays(GL_TRIANGLES, 0, cloudCount);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    // 2. Farbe, halbdurchsichtig, nur die vorderste Fläche
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glUniform1f(uAlpha, 0.82f + 0.14f * wxHide);  // ab 1.72 bei Wetter dichter und grauer
    glUniform3f(uTint, wxCloud, wxCloud, wxCloud);
    glDrawArrays(GL_TRIANGLES, 0, cloudCount);
    glUniform3f(uTint, 1.f, 1.f, 1.f);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUniform1f(uAlpha, 1.f);
    glDisable(GL_BLEND);
    posOffWorld();
    glUniform3f(uCam, cam.x - rOrg[0], cam.y, cam.z - rOrg[2]);
    glUniform4f(uHand, pos.x - rOrg[0], pos.y + 1.2f, pos.z - rOrg[2], !dead ? handLightKind() : 0.f);
}

// ab 1.54: die (höchstens 4) nächsten Geister leuchten schwach hellblau in ihre Umgebung (wie eine schwache Phantomfackel)
void Game::setGhostLights(bool on) {
    constexpr int NL = 8;  // ab 1.64: acht Lichter, Geister und Quallen (Quallen leuchten wie Geister hellblau)
    float g[NL * 4] = {0};
    int n = 0;  // ab 2.19 an den Shader: nur so viele Lichter rechnet er (die belegten stehen vorn)
    if (on) {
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
    glUniform1i(uGhostN, n);
}

uint8_t Game::sectionMask(int cx, int cz) const {
    const int dx = cx - visCX + visR, dz = cz - visCZ + visR, n = 2 * visR + 1;
    if (!occlusionActive() || dx < 0 || dz < 0 || dx >= n || dz >= n) return 0xFF;
    return visMask[size_t(dx) * n + dz];
}

bool Game::hiddenByTerrain(float x, float y0, float y1, float z, float r) {
    if (!occlusionActive()) return false;
    const int s0 = int(std::floor(y0 / 16.f)), s1 = int(std::floor(y1 / 16.f));
    if (s1 < 0 || s0 >= Mesh::SECTIONS || s1 >= Mesh::SECTIONS) return false;  // über der Bauhöhe: frei
    const int cx0 = World::floorDiv(int(std::floor(x - r)), CX), cx1 = World::floorDiv(int(std::floor(x + r)), CX);
    const int cz0 = World::floorDiv(int(std::floor(z - r)), CZ), cz1 = World::floorDiv(int(std::floor(z + r)), CZ);
    uint8_t bits = 0;
    for (int s = std::max(0, s0); s <= s1; ++s) bits = uint8_t(bits | (1u << s));
    for (int cx = cx0; cx <= cx1; ++cx)
        for (int cz = cz0; cz <= cz1; ++cz)
            if (sectionMask(cx, cz) & bits) return false;
    ++hiddenSkips;
    return true;
}

void Game::computeVisibleSections(const Frustum& fr, V3 cam, int pcx, int pcz) {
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

// ab 2.07: nebeneinanderliegende sichtbare Abschnitte (leere dazwischen zählen mit) in einem Zeichenaufruf
int Game::drawChunk(const Frustum& fr, int cx, int cz, const GpuChunk& g, uint8_t secMask, int part) {
    const GpuBuf& b = part == 2 ? g.w : g.s;
    if (!b.vao) return 0;
    const uint32_t* off = part == 1 ? b.cOff : b.sOff;
    const float x0 = cx * 16.f, z0 = cz * 16.f;
    const size_t isz = b.i16 ? 2 : 4;
    int drawn = 0, run = -1;
    bool first = true;
    for (int s = 0; s <= Mesh::SECTIONS; ++s) {
        bool vis = false, empty = false;
        if (s < Mesh::SECTIONS) {
            const uint32_t cnt = off[s + 1] - off[s];
            empty = cnt == 0;
            vis = !empty && (secMask >> s & 1) && fr.box(x0, s * 16.f - 0.5f, z0, x0 + 16.f, s * 16.f + 16.5f, z0 + 16.f);
        }
        if (vis && run < 0) run = s;
        if (run >= 0 && !vis && !empty) {  // Lauf endet (an einem unsichtbaren Abschnitt oder am Ende)
            if (first) {
                first = false;
                glUniform3f(dcPosOff, x0 - rOrg[0] - PV_OFF, -PV_OFF, z0 - rOrg[2] - PV_OFF);
                // ab 1.55: neuer Chunk blendet in 0,7 s aus der Himmelsfarbe ein, statt hart aufzuploppen (ab 1.99 mit LOD
                // stattdessen die Überblendung mit dem LOD)
                const float fade = (g.born < 0 || (lodWasActive && !g.skyFade)) ? 1.f : float(std::min(1.0, (now() - g.born) / 0.7));
                glUniform1f(dcFade, fade * fade * (3.f - 2.f * fade));
                glBindVertexArray(b.vao);
            }
            int e = s;  // leere Abschnitte am Ende des Laufs nicht mitzählen (ändert nichts, nur sauber)
            const GLsizei cnt = GLsizei(off[e] - off[run]);
            if (cnt > 0) {
                glDrawElements(GL_TRIANGLES, cnt, b.i16 ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, (void*)(size_t(off[run]) * isz));
                drawn += cnt;
                ++statDraws;
            }
            run = -1;
        }
    }
    return drawn;
}

void Game::streamVerts(const Vertex* v, size_t n, bool blue) {
    const size_t bytes = n * sizeof(Vertex);
    if (!streamVbo) glGenBuffers(1, &streamVbo);
    glBindBuffer(GL_ARRAY_BUFFER, streamVbo);
    if (streamFresh || streamOff + bytes > streamCap) {
        streamCap = std::max({streamCap, bytes * 2, size_t(1) << 20});
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(streamCap), nullptr, GL_STREAM_DRAW);
        streamOff = 0;
        streamFresh = false;
    }
    if (bytes) {
        // ab 2.19: das Stück direkt in den noch unbenutzten Teil des Puffers schreiben, ohne Abgleich mit der Grafikeinheit
        // (GL_MAP_UNSYNCHRONIZED). Bis 2.18 kam es mit glBufferSubData hinein: Der Puffer ist in diesem Bild aber schon von
        // früheren Zeichenaufrufen in Gebrauch, und viele Treiber legen dafür jedes Mal eine Kopie des ganzen Puffers an oder
        // warten auf die Grafikeinheit. Geht das Einblenden nicht, gilt wieder der alte Weg.
        void* dst = streamMapOk ? glMapBufferRange(GL_ARRAY_BUFFER, GLintptr(streamOff), GLsizeiptr(bytes),
                                                   GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT) : nullptr;
        if (dst) {
            std::memcpy(dst, v, bytes);
            if (glUnmapBuffer(GL_ARRAY_BUFFER) == GL_FALSE) glBufferSubData(GL_ARRAY_BUFFER, GLintptr(streamOff), GLsizeiptr(bytes), v);
        } else {
            if (streamMapOk) { streamMapOk = false; while (glGetError() != GL_NO_ERROR) {} }
            glBufferSubData(GL_ARRAY_BUFFER, GLintptr(streamOff), GLsizeiptr(bytes), v);
        }
    }
    const char* b = reinterpret_cast<const char*>(streamOff);
    const GLsizei st = sizeof(Vertex);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, x));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, u));
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, shade));
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, torch));
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, sky));
    if (blue) glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, st, b + offsetof(Vertex, blue));
    streamOff += (bytes + 15) & ~size_t(15);
    ++streamUploads;
    glBindBuffer(GL_ARRAY_BUFFER, 0);  // spätere Zeichnungen aus dem Speicher dürfen keinen Puffer gebunden finden
}

// ab 2.11: neuer Grafik-Kontext (App war im Hintergrund): auch der Strompuffer (ab 2.07) und die Zeitabfragen der
// Leistungsanzeige (ab 2.09) gehören zum alten Kontext. Bis 2.10 blieb der Name des Strompuffers stehen; bekam danach ein
// Chunk- oder LOD-Puffer denselben Namen, schrieben Tiere, Hand und Teilchen jedes Bild ihre Ecken hinein -> riesige
// verzerrte, bunte Dreiecke über dem ganzen Bild.
void Game::loseStreamGL() {
    streamVbo = 0; streamCap = 0; streamOff = 0; streamFresh = true; streamMapOk = true;
    gpuT = GpuTimer();
}

void Game::endChunks() {  // zurück zu Ecken in Weltkoordinaten (Tiere, Teilchen, Hand) ohne VAO
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glUniform1f(uPosScale, 1.f);
    posOffWorld();
    glUniform1f(uFade, 1.f);
}

void Game::drawSkyGradient(const daynight::State& ds, V3 fwd, V3 up) {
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
    // ab 2.19 ein Gitter statt einer Fläche: die Farbe entsteht je Ecke (siehe SKY_VS); das Gitter liegt fest auf der Grafikeinheit
    constexpr int GX = SKY_GRID_X, GY = SKY_GRID_Y;
    if (!skyVbo) {
        std::vector<float> v;
        v.reserve(size_t(GX + 1) * (GY + 1) * 2);
        for (int j = 0; j <= GY; ++j)
            for (int i = 0; i <= GX; ++i) { v.push_back(-1.f + 2.f * float(i) / GX); v.push_back(-1.f + 2.f * float(j) / GY); }
        std::vector<uint16_t> ix;
        ix.reserve(size_t(GX) * GY * 6);
        for (int j = 0; j < GY; ++j)
            for (int i = 0; i < GX; ++i) {
                const uint16_t a = uint16_t(j * (GX + 1) + i), b = uint16_t(a + 1), c = uint16_t(a + GX + 1), d = uint16_t(c + 1);
                ix.insert(ix.end(), {a, b, c, b, d, c});
            }
        glGenBuffers(1, &skyVbo);
        glBindBuffer(GL_ARRAY_BUFFER, skyVbo);
        glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * sizeof(float)), v.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &skyIbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyIbo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(ix.size() * sizeof(uint16_t)), ix.data(), GL_STATIC_DRAW);
    }
    glBindBuffer(GL_ARRAY_BUFFER, skyVbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyIbo);
    glEnableVertexAttribArray(0);
    glDisableVertexAttribArray(1); glDisableVertexAttribArray(2); glDisableVertexAttribArray(3); glDisableVertexAttribArray(4);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glDrawElements(GL_TRIANGLES, GX * GY * 6, GL_UNSIGNED_SHORT, (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDepthMask(GL_TRUE);
}

void Game::drawSky(const daynight::State& ds, const float* proj, V3 fwd, V3 up, float camY) {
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
    if (starA > 0.01f) drawMeteors(project, starA);  // ab 2.06 Sternschnuppen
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
    // (ab 2.29 nicht mit GLUEHEN: dort zeichnet atmoSunMark die Sonne als runde, helle Scheibe)
    if (d[1] > -0.3f && wxHide < 0.95f && !(atmoGlowNow && fboGbuf && atmoDisc[3] > 0.f)) skyDisc(d, SKY_DISC, TILE_SUN, 1.f - wxHide);  // Sonne (ab 1.72 hinter Wetterwolken blasser)
    daynight::moonDir(worldTime, d);
    if (d[1] > -0.3f && ds.night > 0.05f && wxHide < 0.95f) skyDisc(d, SKY_DISC, TILE_MOON, ds.night * (1.f - wxHide));  // Mond blendet mit der Nacht ein
    uiFlush();  // ab 1.66: sofort zeichnen - sonst landeten Sterne, Sonne und Mond erst nach der Welt, also vor den Blöcken
    glDisableVertexAttribArray(0);
}

void Game::updateAurora(float dt) {
    if (!auroraInit) { aurora = 1.f; auroraInit = true; }
    aurora += (1.f - aurora) * std::min(1.f, dt * 0.4f);  // (die Ascheöde blendet sie in drawSky aus)
}

void Game::pickAuroraVariant(int palette) {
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
    // ab 2.06 nicht mehr nur im Norden: 3 bis 6 Vorhänge, verstreut über den ganzen Himmel (jeder in seinem Abschnitt,
    // dort zufällig verschoben, verschieden lang und hoch)
    v.n = 3 + int(frand() * 4.f) % 4;
    const float base = frand() * 6.2832f, sector = 6.2832f / float(v.n);
    for (int i = 0; i < v.n; ++i) {
        AurBand& b = v.b[i];
        b.span = 0.7f + 0.9f * frand();
        b.az0 = base + sector * (float(i) + 0.5f + (frand() - 0.5f) * 0.5f) - b.span * 0.5f;
        b.elev = 0.16f + 0.36f * frand();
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

// Teilchen aller sichtbaren Wetterarten (je Art ein Bereich in wxV); start/cnt für das Zeichnen
void Game::buildWeatherVerts(const V3& cam, const V3& look, const V3& up, int start[weather::KINDS], int cnt[weather::KINDS]) {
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

void Game::drawWeather(const V3& cam, const V3& look, const V3& up) {
    if (wxHide <= 0.01f) return;
    // ab 2.18: mit dem Kopf unter Wasser (oder in Lava, Erdöl, Sud) keine Regentropfen, Schneeflocken und Sandstreifen; das
    // Wetter selbst läuft weiter und ist beim Auftauchen sofort wieder voll da
    const uint8_t eb = world.get((int)std::floor(cam.x), (int)std::floor(cam.y), (int)std::floor(cam.z));
    if (eb == WATER || eb == OIL || eb == SUD || isLava(eb)) return;
    int start[weather::KINDS], cnt[weather::KINDS];
    buildWeatherVerts(cam, look, up, start, cnt);
    if (wxV.empty()) return;
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    streamVerts(wxV.data(), wxV.size(), false);  // ab 2.07 über den Strompuffer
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

void Game::render() {
    statDraws = 0; statTris = 0; statChunksDrawn = 0;  // ab 1.96 (Leistungsanzeige)
    // ab 2.19 RAYTRACING: die Blöcke der Umgebung nachführen, bevor irgendetwas gezeichnet wird. Sind sie vollständig, zeichnet
    // dieses Bild mit Strahlen (rtNow).
    sulfurView = inSulfurNow();
    rtNow = false;
    if (rtProg && !sulfurView && !xray) { int rcx, rcz; playerChunk(rcx, rcz); rtNow = rtUpdate(rcx, rcz); }
    rtxNow = rtNow && rtxProg && !rtxFailed;  // ab 2.24 RAYTRACING: ULTRA
    // ab 2.20 Schattenbild: Werden in diesem Bild Schatten geworfen, geht die Welt in ein Zwischenbild mit Maske und lesbarer Tiefe
    shdNow = false;
    if (shdProg && !shdFailed && (shadowsOn || rtNow) && !sulfurView && !xray) {
        float sun[3], sl[3];
        daynight::sunDir(worldTime, sun);
        // (Lichtquellen: Stand des letzten Bildes; sie werden erst mit der Kamera dieses Bildes gesammelt)
        shdNow = shadowmap::lightFor(sun, sl) > 0.f || (rtNow && rtLightN > 0) || rtxNow;  // ab 2.24 ULTRA: immer
    }
    glViewport(insL, insB, W, H);  // ab 1.73 sicherer Bereich
    atmoNow = atmoPrepare();  // ab 2.28 GLUEHEN, FILMLOOK, NEBEL
    beginWorldTarget();  // ab 1.79 Renderqualität
    atmoResolve();
    if (rtxNow && (!shdNow || !rtxGiFbo[0] || rtxFailed)) rtxNow = false;  // (Zwischenbilder nicht möglich)
    // ab 2.07: Ecken ohne eigenes Ecken-Schatten-Attribut (Tiere, Spieler, Gegenstand in der Hand, Partikel) bekommen 0 = kein
    // Schatten. Ohne diese Zeile gilt der GL-Vorgabewert (0, 0, 0, 1): eine Ecke jeder Fläche wurde dunkel (Verläufe auf Tieren).
    glVertexAttrib4f(7, 0.f, 0.f, 0.f, 0.f);
    streamFresh = true; streamUploads = 0;  // ab 2.07 Strompuffer: neues Bild
    daynight::State ds = daynight::state(worldTime);
    sulfurView = inSulfurNow();
    if (atmoLightNow && !sulfurView) atmoSky(ds);  // ab 2.28 LICHTFARBEN: eigene Himmelsfarben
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
    const bool eyeWet = eyeB == WATER;
    const bool underW = eyeWet || underL;
    const float nvNow = nightVision();
    float waterFog[3] = {0.045f, 0.18f, 0.27f};
    for (int i = 0; i < 3; ++i) waterFog[i] *= (0.22f + 0.78f * ds.dl) * wxLight + nvNow * 0.5f;
    if (underL) { waterFog[0] = 0.86f; waterFog[1] = 0.33f; waterFog[2] = 0.05f; }
    if (underW) glClearColor(waterFog[0], waterFog[1], waterFog[2], 1.f);
    else glClearColor(sky[0], sky[1], sky[2], 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (shdNow) {  // ab 2.20 die Maske leeren (0 = kein Schatten); geschrieben wird sie nur von den Chunks
        static const float none[4] = {0.f, 0.f, 0.f, 0.f};
        shdDrawBuffers(true);
        glClearBufferfv(GL_COLOR, 1, none);
        shdDrawBuffers(false);
    }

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
    if (camMode != 0 && !dead) {  // ab 1.61: Kamera hinter dem Spieler; ab 1.62 auch vor ihm
        cam = thirdPersonCam(eye, fwd, camMode == 2);
        if (camMode == 2) look = fwd * -1.f;
    }
    if (danceCam > 0.f && !dead) danceCamera(eye, cam, look);  // ab 2.23 Tänze
    float proj[16], view[16], mvp[16];
    perspective(proj, float(fovDeg) * 3.14159265f / 180.f, float(W) / float(H), 0.1f, std::max(300.f, viewR * 16.f + 120.f));  // ab 1.64 Sichtfeld einstellbar
    lookAt(view, cam, cam + look, up);
    mul(mvp, proj, view);
    computeLook(ds);  // ab 2.04
    atmoFogNow = atmoNow && fxFogOn && fboGbuf && shdFboB && progAtmoFog && !underW && !sulfurView && !xray;  // ab 2.28 NEBEL
    atmoCloudNow = atmoNow && fxCloudsOn && fboGbuf && shdFboB && progAtmoCloud && atmoCloudFbo && !underW && !sulfurView && !xray;  // ab 2.29 WOLKEN
    atmoCloudDrawn = false;
    if (atmoNow || atmoLightNow) atmoFrame(ds, look, up, cam.y);
    if (rtxNow) {  // ab 2.24 ULTRA: Figuren als Quader und die Wolken für die Strahlen. Vor dem ersten Zeichenaufruf (dabei
        // werden Texturen geändert), mit dem Bezugspunkt, den dieses Bild gleich bekommt (rOrg)
        const float ox = std::floor(cam.x / 16.f) * 16.f, oz = std::floor(cam.z / 16.f) * 16.f;
        rtxCollectObjects(cam, ox, oz);
        rtxCloudUpdate(ds, ox, oz);
    } else {
        rtxObN = 0; rtxObMobs.clear();
        if (atmoCloudNow) rtxCloudUpdate(ds, std::floor(cam.x / 16.f) * 16.f, std::floor(cam.z / 16.f) * 16.f);  // ab 2.29: die Wolkenzellen auch ohne ULTRA
    }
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
    glUniform3f(uOrg, rOrg[0], 0.f, rOrg[2]);  // ab 2.09 (war nie gesetzt: die Chunk-Maske der Überblendung lag abseits des Ursprungs daneben)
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
    faceCam = cam;  // ab 2.13 Richtungsgruppen: nötige sofort, überflüssige höchstens 4 Chunks je Bild
    updateFaceClasses(todo, 4);
    updateFaceClasses(fading, 0);
    // ab 2.19 RAYTRACING (rtNow, siehe oben): die Schatten gehen durch die echten Blöcke (auch ohne die Einstellung SCHATTEN),
    // stehendes Wasser spiegelt
    // ab 2.20 als Werte dieses Bildes (frRt ...): das Welt-Programm, das Schattenbild und das Wasser bekommen sie je für sich
    frRt = rtNow ? 1.f : 0.f;
    frRtLN = 0;
    frShPl[0] = pos.x; frShPl[1] = pos.z;
    const bool shAny = (shadowsOn || rtNow) && !sulfurView && !xray;
    if (shAny) frShMaxH = std::min(shadowMaxHeight(pos.x, pos.z), float(CY));
    if (rtNow) {
        auto wrap = [](float v) { const int i = int(v) % rt::N; return float(i < 0 ? i + rt::N : i); };
        frRtOrg[0] = wrap(rOrg[0]); frRtOrg[1] = 0.f; frRtOrg[2] = wrap(rOrg[2]);
        frRtBox[0] = pos.x - rOrg[0]; frRtBox[1] = pos.z - rOrg[2]; frRtBox[2] = rtClipDev > 0.f ? rtClipDev : rt::CLIP;
        rtGatherLights(cam);  // Schatten im Licht der nächsten Lichtquellen
        frRtLN = rtLightN;
        farUpdate();          // ab 2.31 ferne Landschaft für die Spiegelungen
    } else { rtLightN = 0; frFarP[2] = 0.f; }
    shStrNow = 0.f;  // ab 2.13 geworfene Schatten (nicht in der Schwefeltiefe: dort gibt es keinen Himmel)
    if (shAny) {
        float sun[3];
        daynight::sunDir(worldTime, sun);
        shStrNow = shadowmap::lightFor(sun, frShL);
        if (shStrNow > 0.f) {
            shadowBind();
            glActiveTexture(GL_TEXTURE0 + SHADOW_UNIT);
            glBindTexture(GL_TEXTURE_2D, shTex);
            glActiveTexture(GL_TEXTURE0);
        }
    }
    shuApply(shuWorld);
    glUniform1f(uShadow, shStrNow);
    glUniform1f(uRtx, rtxNow ? 1.f : 0.f);  // ab 2.24
    glUniform1f(uEmitA, atmoGlowNow ? 1.f : 0.f);  // ab 2.28 GLUEHEN: die Blöcke schreiben ihr Leuchten in die Deckkraft
    {   // ab 2.29 WIND: bei Regen, Schnee und Sandsturm kräftiger; der Wind weht wie die Wolken nach +X
        float ws = 0.f;
        if (fxWindOn && !lowPerf && !sulfurView)
            ws = (0.75f + 0.9f * std::min(1.f, wx.local[weather::RAIN] + 0.6f * wx.local[weather::SNOW] + 1.5f * wx.local[weather::SAND])) * windK;
        glUniform4f(uWind, ws, float(std::fmod(clockT, 3600.0)), 1.f, 0.f);
    }
    rtxShaftNow = 0.f;
    if (rtxNow) {
        // Licht der Sonne bzw. des Mondes und Rest des Himmelslichts (so hell, wie es der Welt-Shader zeichnet)
        for (int k = 0; k < 3; ++k) {
            const float base = 0.17f + 0.83f * ds.amb[k];
            rtxSunCol[k] = base * rtxShadowStr();
            rtxAmbCol[k] = base * (1.f - rtxShadowStr()) * 0.6f;
            static const float WARM[3] = {1.f, 0.95f, 0.82f};
            rtxShaftCol[k] = base * WARM[k];
        }
        // (volle Stärke am Tag, der Mond gut halb so stark; bei Regen und Sturm schwächer, unter Wasser kräftiger)
        if (rtxShaftOn && !underL) rtxShaftNow = rtxShaftK * std::min(1.f, shStrNow / 0.40f) * (1.f - 0.6f * std::min(1.f, wxHide)) * (underW ? 2.f : 1.f);
        if (underW) { rtxShaftCol[0] *= 0.55f; rtxShaftCol[1] *= 0.85f; }  // (unter Wasser: bläulich)
    }
    if (shdNow) shdDrawBuffers(true);  // ab 2.20 Schattenbild: die Chunks schreiben die Maske mit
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
            const bool far = (t.first->s.cls & LEAF_FAR) != 0;  // ab 2.33 fernes Laub (hier ohne das Programm ohne discard)
            if (far) glUniform1f(uLeafSolid, 1.f);
            statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 0) / 3;
            if (far) glUniform1f(uLeafSolid, 0.f);
            statTris += drawChunk(frustum, t.second[0], t.second[1], *t.first, uint8_t(t.second[2]), 1) / 3;
        }
        glUniform1f(uDith, 0.f); glUniform1f(uDHi, 1.f);
    }
    if (shdNow) shdDrawBuffers(false);
    if (atmoGlowNow) glUniform1f(uEmitA, 0.f);  // ab 2.28 (alles Weitere schreibt die Deckkraft wie bisher)
    if (shStrNow > 0.f) glUniform1f(uShadow, 0.f);  // ab 2.13 nur für die Chunks (Tiere, Wasser, Teilchen ohne)
    lodDraw(frustum);  // ab 1.99 ferne Landschaft
    endChunks();
    if (shdNow) {  // ab 2.20 Schatten berechnen und auflegen; ab 2.24 mit ULTRA alles weitere dazu
        if (rtxProg && progRtxGi && rtxReflTex) rtxCompose(mvpR, 0.1f, std::max(300.f, viewR * 16.f + 120.f), rtxNow, underW);
        else shdCompose(mvpR, 0.1f, std::max(300.f, viewR * 16.f + 120.f));
    }
    if (rtNow && !rtReflOff && !underW) farBufPass(camR, look, up); else farBufNow = false;  // ab 2.31 Spiegelung der fernen Landschaft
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
            if (hiddenByTerrain(dp.x, dp.y, dp.y + 0.6f, dp.z, 0.3f)) continue;  // ab 2.13 hinter Gelände: weglassen
            const V3 a = sR * hs, b = uU * hs, ctr = dp + V3{0.f, bob, 0.f};
            const V3 c0 = ctr - a - b, c1 = ctr + a - b, c2 = ctr + a + b, c3 = ctr - a + b;
            Vertex q0{c0.x, c0.y, c0.z, tu0, tv1, 1.f, 0.f}, q1{c1.x, c1.y, c1.z, tu1, tv1, 1.f, 0.f},
                   q2{c2.x, c2.y, c2.z, tu1, tv0, 1.f, 0.f}, q3{c3.x, c3.y, c3.z, tu0, tv0, 1.f, 0.f};
            pv.insert(pv.end(), {q0, q1, q2, q0, q2, q3});
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        streamVerts(pv.data(), pv.size(), false);  // ab 2.07 über den Strompuffer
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
            streamVerts(critterV.data(), critterV.size(), false);  // ab 2.07 über den Strompuffer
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
            streamVerts(puffV.data(), puffV.size(), false);  // ab 2.07 über den Strompuffer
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
#ifdef DVH_OKTA
        const bool crackOkta = g_oktaR.load(std::memory_order_relaxed) > 0 && oktaShaped(world.get(mbx, mby, mbz));
        if (crackOkta) {  // Stumpfhollow: Risse auf den 14 Flächen des Oktaeders (ein Hauch größer als der Block)
            const okta::Tables& OT = okta::tables();
            auto vert = [&](const float* q, int f) {  // Lage im Rissbild wie bei den Blockflächen (f = Würfelfläche)
                const float g = 1.f + 2.f * e;
                const float lu = f < 2 ? q[2] : q[0], lv = (f == 2 || f == 3) ? q[2] : 1.f - q[1];
                return Vertex{rx + 0.5f + (q[0] - 0.5f) * g, float(mby) + 0.5f + (q[1] - 0.5f) * g, rz + 0.5f + (q[2] - 0.5f) * g,
                              u0 + (u1 - u0) * lu, v0 + (v1 - v0) * lv, 1.f, 0.f};
            };
            for (int f = 0; f < 6; ++f) {
                const Vertex a = vert(OT.sq[f][0], f), b = vert(OT.sq[f][1], f), c2 = vert(OT.sq[f][2], f), d = vert(OT.sq[f][3], f);
                pv.insert(pv.end(), {a, b, c2, a, c2, d});
            }
            for (int h = 0; h < 8; ++h) {
                const int tf = (h & 2) ? 2 : 3;
                for (int k = 1; k + 1 < 6; ++k) pv.insert(pv.end(), {vert(OT.hx[h][0], tf), vert(OT.hx[h][k], tf), vert(OT.hx[h][k + 1], tf)});
            }
        } else
#endif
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
        streamVerts(pv.data(), pv.size(), false);  // ab 2.07 über den Strompuffer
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
#ifdef DVH_OKTA
            // Stumpfhollow: Rahmen entlang der 36 Kanten des Oktaeders (ein Hauch größer als der Block)
            if (hh.hit && g_oktaR.load(std::memory_order_relaxed) > 0 && oktaShaped(world.get(hh.x, hh.y, hh.z))) {
                const okta::Tables& OT = okta::tables();
                float ov[36 * 2 * 3];
                const float g = 1.f + 2.f * e;
                for (int i = 0; i < 36; ++i)
                    for (int q = 0; q < 2; ++q) {
                        ov[(i * 2 + q) * 3] = rx + 0.5f + (OT.edge[i][q][0] - 0.5f) * g;
                        ov[(i * 2 + q) * 3 + 1] = float(hh.y) + 0.5f + (OT.edge[i][q][1] - 0.5f) * g;
                        ov[(i * 2 + q) * 3 + 2] = rz + 0.5f + (OT.edge[i][q][2] - 0.5f) * g;
                    }
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, ov);
                glDrawArrays(GL_LINES, 0, 72);
            } else
#endif
            glDrawElements(GL_LINES, 24, GL_UNSIGNED_SHORT, edges);
            glLineWidth(1.f);
            glDepthMask(GL_TRUE);
            glUseProgram(progWorld);
            glUniform1f(uGamma, brightGamma()); glUniform1f(uNv, nightVision());
            glUniform1f(uFade, 1.f);
        }
    }

    drawMobs(frustum);  // Tiere (vor dem Wasser, damit es sie überdeckt)
    if (!lowPerf && !sulfurView && !atmoCloudNow) drawClouds(mvp, cam);  // ab 2.29 nicht mit WOLKEN: REALISTISCH  // ab 1.81 nicht in der Schwefeltiefe  // Wolken (eine Schicht) an der Baugrenze (ab 1.67 nicht im Leistungsmodus)

    if (rtxNow && rtxRefrOn && !underW) rtxSceneCopy();  // ab 2.24 ULTRA: das Wasser liest, was hinter ihm liegt
    // Wasser: halbtransparent, von fern nach nah, ohne Tiefenschreiben; ab 1.66 mit Rückseiten-Culling
    // (jede Wasserfläche hat ihre Rückseite als eigene Dreiecke: Oberfläche von oben, Unterseite von unten)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glEnable(GL_CULL_FACE);
    glUniform1f(uAlpha, 0.80f);  // Wasser: weniger durchsichtig (bis 1.25: 0,65)
    glUniform1f(uWater, 1.f);    // ab 1.79 tiefes Wasser dunkler und dichter
    if (wavesOn) ripBind();      // ab 2.21 Wellen
    glUniform1f(uRip, wavesOn ? 1.f : 0.f);
    glUniform1f(uEmitAll, 0.f);
    beginChunks();
    auto waterOne = [&](int cx, int cz, const GpuChunk& g, uint8_t sm) {
        const bool part = lodNow && g.realA < 1.f;  // ab 1.99 überblendender Chunk: Wasser ebenso
        if (part) { glUniform1f(uDith, 1.f); glUniform1f(uDLo, 0.f); glUniform1f(uDHi, g.realA); }
        statTris += drawChunk(frustum, cx, cz, g, sm, 2) / 3;
        if (part) { glUniform1f(uDith, 0.f); glUniform1f(uDHi, 1.f); }
    };
    for (auto& t : fading) if (t.first->wcount) waterOne(t.second[0], t.second[1], *t.first, uint8_t(t.second[2]));  // (weiter weg: zuerst)
    // ab 2.20 mit RAYTRACING das Programm fürs Wasser (Spiegelungen). Überblendende Chunks oben bleiben beim Welt-Programm:
    // sie liegen an der Sichtgrenze, weit außerhalb der Spiegelungen.
    const bool waterProg = progWater != 0 && rtNow && !rtReflOff;
    if (waterProg) {
        glUseProgram(progWater); syncFromWorld(waterSync); shuApply(shuWater); dcPosOff = uWaterPosOff; dcFade = uWaterFade;
        if (uWaterFarPlane >= 0) {  // ab 2.31 (ohne Fernbild: eine Höhe, auf der kein Wasser liegt)
            glUniform1f(uWaterFarPlane, farBufNow ? farPlaneY : -1.0e6f);
            glUniform3fv(uWaterFarX, 1, frFarX); glUniform3fv(uWaterFarY, 1, frFarY); glUniform3fv(uWaterFarL, 1, frFarL);
        }
        if (rtxProg) {  // ab 2.24 (u_gSize 0 = ohne das durchsichtige Wasser)
            rtxUApply(rtxUWater);
            const bool refr = rtxNow && rtxRefrOn && !underW && rtxSceneFbo != 0;
            glUniform2f(uWaterGSize, refr ? float(fboW) : 0.f, refr ? float(fboH) : 0.f);
            glUniform2f(uWaterZNF, 0.1f, std::max(300.f, viewR * 16.f + 120.f));
        }
    }
    for (auto o = offsets.rbegin(); o != offsets.rend(); ++o) {
        const int cx = pcx + o->first, cz = pcz + o->second;
        auto g = gpu.find(ckey(cx, cz));
        if (g == gpu.end() || g->second.wcount == 0) continue;
        if (lodNow && g->second.realA < 1.f) continue;
        const uint8_t sm = sectionMask(cx, cz);
        if (!sm) continue;
        waterOne(cx, cz, g->second, sm);
    }
    if (waterProg) { glUseProgram(progWorld); dcPosOff = uPosOff; dcFade = uFade; }
    endChunks();
    if (atmoFogNow) {  // ab 2.28 NEBEL: die Tiefe der Wasserflächen nachtragen, damit der Nebel an ihnen endet (und nicht erst am Grund)
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        beginChunks();
        const int keepTris = statTris;
        for (auto& t : fading) if (t.first->wcount) waterOne(t.second[0], t.second[1], *t.first, uint8_t(t.second[2]));
        for (auto o = offsets.rbegin(); o != offsets.rend(); ++o) {
            const int cx = pcx + o->first, cz = pcz + o->second;
            auto g = gpu.find(ckey(cx, cz));
            if (g == gpu.end() || g->second.wcount == 0) continue;
            if (lodNow && g->second.realA < 1.f) continue;
            const uint8_t sm = sectionMask(cx, cz);
            if (!sm) continue;
            waterOne(cx, cz, g->second, sm);
        }
        statTris = keepTris;
        endChunks();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    }
    glUniform1f(uWater, 0.f);
    glDepthMask(GL_TRUE);
    if (atmoCloudNow) atmoCloudPass(camR);  // ab 2.29 WOLKEN: REALISTISCH
    if (atmoGlowNow && fboGbuf && !underW) atmoSunMark();  // ab 2.28 GLUEHEN: die sichtbare Scheibe von Sonne bzw. Mond markieren
    if (atmoFogNow || atmoCloudDrawn) {  // ab 2.28 Nebel (mit ULTRA samt Lichtstrahlen), ab 2.29 auch die Wolken
        atmoFog(0.1f, std::max(300.f, viewR * 16.f + 120.f), rtxNow && rtxHistOk && atmoFogRaysWanted(), cam.y);
        if (!atmoFogNow && rtxNow) rtxShafts();  // (ohne NEBEL bleiben die Lichtstrahlen der Stufe ULTRA ein eigener Durchgang)
    } else if (rtxNow) rtxShafts();  // ab 2.24 ULTRA: Lichtstrahlen in der Luft

    // ab 1.70 Vorschaubild der Welt: beim Verlassen übers Menü und sonst einmal je Minute (nach der Welt, vor Hand und Bedienelementen)
    if (curSlot >= 0 && worldInit && !dead && (menuAfterThumb || clockT >= thumbNextT)) {
        if (thumbNextT == 0.0 && !menuAfterThumb) thumbNextT = clockT + 8.0;  // nicht gleich beim Betreten (Chunks laden noch)
        else { captureThumb(); thumbNextT = clockT + 60.0; }
    }
    if (rtProg) glUniform1i(shuWorld.rtLN, 0);  // ab 2.19: die Hand hat eigene Koordinaten (keine Strahlen zu Lichtquellen der Welt)
    if (!invOpen && !dead && !thirdPersonOn()) draw3DHand(sky);  // Gegenstand in der Hand, räumlich, vor allem anderen
    gradeInBlit = false;
    endWorldTarget();  // ab 1.79
    drawColorCurve();  // ab 2.05 einmal am Ende (mit Zwischenbild schon beim Vergrößern)
    if (warmRender) return;  // ab 2.33 hinter dem Ladebildschirm: ohne Bedienelemente
    drawVignette();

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
        // ab 2.21 Fadenkreuz: ein kleiner quadratischer Punkt in der Gegenfarbe des Bildes dahinter (vorher ein weißes Kreuz).
        // Gegenfarbe über die Mischung: Ergebnis = 1 - Bild. So hebt er sich vor hellem wie vor dunklem Hintergrund ab.
        {
            const float cs = std::max(4.f, std::floor(H * 0.010f * hudK()));
            uiFlush();
            rect(std::floor(W * 0.5f - cs * 0.5f), std::floor(H * 0.5f - cs * 0.5f), cs, cs, 1, 1, 1, 1);
            uiFlushBlend(GL_ONE_MINUS_DST_COLOR, GL_ZERO, GL_FUNC_ADD);
        }

        // Springen (Pfeil nach oben): grau, heller solange gedrückt
        // ab 2.18 auf der Xbox ohne die Touch-Knöpfe Springen und Höhensteuerung (A springt bzw. steigt, X sinkt)
        if (riding >= 0) { if (!ridingRaft() && touchHud()) drawAltitudeControl(); drawExitButton(); }  // ab 1.61 im Ballon: Höhensteuerung statt Springen, Aussteigen (ab 1.74 Floß: nur Aussteigen)
        else if (noclip && !seated) { if (touchHud()) drawAltitudeControl(); }  // ab 1.70 Noclip: steigen und sinken
        else if (seated) drawExitButton();  // ab 1.69 sitzend: Aufstehen
        else if (touchHud()) {   // Sprung-Knopf (Pixelbild nach Vorlage), halb durchsichtig; gedrückt etwas deutlicher (ab 2.27 Mac: nicht bei gefangener Maus)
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
    if (!dead && (touchHud() || invOpen)) drawBagButton();  // ab 2.18 Xbox: Y öffnet das Inventar, der Knopf nur darin
    if (!dead && invOpen && !mapOpen) { drawCameraButton(); drawHandbookButton(); drawOptionsButton(); drawDanceButton(); }  // nur bei geöffnetem Inventar wählbar (Handbuch ab 1.72, Einstellungen ab 1.73, Tänze ab 2.23)
    if (!invOpen && !dead && showCoords) drawCoords();
    if (!invOpen) { drawDmgNums(); drawWaypointsWorld(); if (mpActive()) mpDrawNames(); }  // ab 1.67, ab 2.03 Namen der Mitspieler
    mpDrawNote();
    drawAchToast();  // ab 2.33
    if (showClock && !dead) drawClock();
    if (showFps) drawFps();
    if (showPerf && !dead && !invOpen) drawPerf(); else perfBox[2] = 0.f;  // ab 1.96 (nicht bei offenem Inventar: dort liegen Knöpfe)
    if (invOpen) { drawMenuButton(); if (!mapOpen) drawMapButton(); }
    if (danceMenu && invOpen && !mapOpen && !dead) drawDanceMenu();  // ab 2.23 (über allem)
    else danceMenu = false;
    drawPadFocus();
    uiFlush();
    uiFade = 1.f;
    glDisableVertexAttribArray(0);
}
