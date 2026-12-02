#pragma once
// ab 1.74 Skins: eigene Aussehen der Spielfigur, im Skin-Editor (Hauptmenü) gemalt und gespeichert.
// Ein Skin enthält dieselben 36 Kacheln wie das Spielermodell (6 Teile x 6 Seiten, siehe Player.h), je Kachel 16x16 RGB; benutzt
// wird je Seite nur die Fläche oben links in der Größe der Seite (z. B. Kopf 8x8, Arm vorn 3x12).
// Der Editor zeigt die Figur flach von vorn, hinten, links, rechts und oben. Jedes Bildpixel gehört zu genau einem Pixel einer
// Seite; was man nie direkt sieht (Seiten des Rumpfs, Innenseiten von Armen und Beinen, Unterseiten), wird daraus abgeleitet.
#include "PlayerTextures.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace skins {

constexpr int FACES = 36, TILE = 16;
constexpr int BYTES = FACES * TILE * TILE * 3;
using Skin = std::array<uint8_t, BYTES>;
constexpr int SLOTS = 8;  // eigene Skins (dazu der Standard-Skin)

// Teile in Modellpixeln (wie playerMesh): 0 Kopf, 1 Rumpf, 2 rechter Arm, 3 linker Arm, 4 rechtes Bein, 5 linkes Bein
struct PartDim { int x0, y0, z0, x1, y1, z1; };
inline const PartDim& part(int p) {
    static const PartDim P[6] = {{-4, 24, -4, 4, 32, 4}, {-4, 12, -2, 4, 24, 2}, {4, 12, -2, 7, 24, 2},
                                 {-7, 12, -2, -4, 24, 2}, {0, 0, -2, 4, 12, 2}, {-4, 0, -2, 0, 12, 2}};
    return P[p < 0 || p > 5 ? 0 : p];
}
// Seiten wie MobPart: 0 +X (rechte Seite der Figur), 1 -X, 2 oben, 3 unten, 4 +Z (hinten), 5 -Z (vorn)
inline void faceSize(int p, int f, int& w, int& h) {
    const PartDim& d = part(p);
    const int dx = d.x1 - d.x0, dy = d.y1 - d.y0, dz = d.z1 - d.z0;
    if (f < 2) { w = dz; h = dy; }
    else if (f < 4) { w = dx; h = dz; }
    else { w = dx; h = dy; }
}
inline uint8_t* px(Skin& s, int p, int f, int tu, int tv) { return &s[(size_t((p * 6 + f) * TILE * TILE) + size_t(tv) * TILE + size_t(tu)) * 3]; }
inline const uint8_t* px(const Skin& s, int p, int f, int tu, int tv) { return &s[(size_t((p * 6 + f) * TILE * TILE) + size_t(tv) * TILE + size_t(tu)) * 3]; }

inline const Skin& standard() {
    static const Skin S = [] {
        Skin s{};
        for (int k = 0; k < FACES; ++k)
            for (int i = 0; i < TILE * TILE; ++i)
                for (int c = 0; c < 3; ++c) s[(size_t(k) * TILE * TILE + size_t(i)) * 3 + size_t(c)] = playertex::PL_TILES[k][i * 4 + c];
        return s;
    }();
    return S;
}

// ----- Ansichten des Editors -----
enum View : int { V_FRONT = 0, V_BACK, V_LEFT, V_RIGHT, V_TOP, VIEWS };
inline void viewSize(int v, int& w, int& h) {
    if (v == V_FRONT || v == V_BACK) { w = 14; h = 32; }
    else if (v == V_TOP) { w = 14; h = 8; }
    else { w = 8; h = 32; }
}
struct Hit { int p = -1, f = 0, tu = 0, tv = 0; };
// Welches Pixel welcher Seite liegt in der Ansicht v bei Spalte c, Zeile r? (p = -1: dort ist nichts)
inline Hit pick(int v, int c, int r) {
    Hit h;
    int vw, vh;
    viewSize(v, vw, vh);
    if (c < 0 || r < 0 || c >= vw || r >= vh) return h;
    float best = 0.f;
    for (int p = 0; p < 6; ++p) {
        const PartDim& d = part(p);
        float a = 0.f, b = 0.f;  // Koordinaten in der Bildebene
        bool in = false;
        float depth = 0.f;
        int face = 0;
        if (v == V_FRONT) { a = 7.f - c - 0.5f; b = 31.5f - r; in = a >= d.x0 && a < d.x1 && b >= d.y0 && b < d.y1; depth = -float(d.z0); face = 5; }
        else if (v == V_BACK) { a = -7.f + c + 0.5f; b = 31.5f - r; in = a >= d.x0 && a < d.x1 && b >= d.y0 && b < d.y1; depth = float(d.z1); face = 4; }
        else if (v == V_RIGHT) { a = 4.f - c - 0.5f; b = 31.5f - r; in = a >= d.z0 && a < d.z1 && b >= d.y0 && b < d.y1; depth = float(d.x1); face = 0; }
        else if (v == V_LEFT) { a = -4.f + c + 0.5f; b = 31.5f - r; in = a >= d.z0 && a < d.z1 && b >= d.y0 && b < d.y1; depth = -float(d.x0); face = 1; }
        else { a = 7.f - c - 0.5f; b = 4.f - r - 0.5f; in = a >= d.x0 && a < d.x1 && b >= d.z0 && b < d.z1; depth = float(d.y1); face = 2; }
        if (!in || (h.p >= 0 && depth <= best)) continue;
        best = depth;
        h.p = p; h.f = face;
        if (v == V_FRONT || v == V_BACK) { h.tu = int(std::floor(a - d.x0)); h.tv = int(std::floor(d.y1 - b)); }
        else if (v == V_RIGHT || v == V_LEFT) { h.tu = int(std::floor(a - d.z0)); h.tv = int(std::floor(d.y1 - b)); }
        else { h.tu = int(std::floor(a - d.x0)); h.tv = int(std::floor(b - d.z0)); }
    }
    return h;
}
// Spiegelbild beim Malen mit "Spiegeln": gleiche Ansicht (vorn, hinten, oben) bzw. die andere Seitenansicht
inline void mirrorOf(int v, int c, int r, int& v2, int& c2, int& r2) {
    r2 = r;
    if (v == V_RIGHT) { v2 = V_LEFT; c2 = 7 - c; }
    else if (v == V_LEFT) { v2 = V_RIGHT; c2 = 7 - c; }
    else { v2 = v; c2 = 13 - c; }
}

// Verdeckte Seiten aus den sichtbaren ableiten (beim Speichern und Anwenden)
inline void derive(Skin& s) {
    auto copy = [&](int p, int f, int tu, int tv, int p2, int f2, int tu2, int tv2) {
        const uint8_t* a = px(s, p2, f2, tu2, tv2);
        uint8_t* b = px(s, p, f, tu, tv);
        b[0] = a[0]; b[1] = a[1]; b[2] = a[2];
    };
    // Rumpf-Seiten: vordere Hälfte wie der Rand der Vorderseite, hintere wie der Rand der Rückseite
    for (int tv = 0; tv < 12; ++tv)
        for (int tu = 0; tu < 4; ++tu) {
            const bool front = tu < 2;  // tu = z - z0: 0 vorn
            copy(1, 0, tu, tv, 1, front ? 5 : 4, 7, tv);  // +X: Spalte x = 3.5
            copy(1, 1, tu, tv, 1, front ? 5 : 4, 0, tv);  // -X: Spalte x = -3.5
        }
    // Innenseiten der Arme und Beine wie ihre Außenseite
    for (int tv = 0; tv < 12; ++tv)
        for (int tu = 0; tu < 4; ++tu) {
            copy(2, 1, tu, tv, 2, 0, tu, tv);
            copy(3, 0, tu, tv, 3, 1, tu, tv);
            copy(4, 1, tu, tv, 4, 0, tu, tv);
            copy(5, 0, tu, tv, 5, 1, tu, tv);
        }
    // Unterseiten (und die verdeckten Oberseiten von Rumpf und Beinen): vordere Hälfte wie die unterste (oberste) Zeile vorn, sonst hinten
    for (int p = 0; p < 6; ++p) {
        int w, d;
        faceSize(p, 3, w, d);
        int fw, fh;
        faceSize(p, 5, fw, fh);
        for (int tv = 0; tv < d; ++tv)
            for (int tu = 0; tu < w; ++tu) {
                const bool front = tv < d / 2;  // tv = z - z0: 0 vorn
                copy(p, 3, tu, tv, p, front ? 5 : 4, tu, fh - 1);
                if (p == 1 || p == 4 || p == 5) copy(p, 2, tu, tv, p, front ? 5 : 4, tu, 0);
            }
    }
}

// ----- Speichern: "DHSK", Version, Anzahl, aktiver Skin (+1, 0 = Standard), je Platz: belegt + Pixel -----
struct Store {
    std::vector<Skin> slot = std::vector<Skin>(SLOTS, standard());
    bool used[SLOTS] = {};
    int active = -1;  // -1 = Standard
    const Skin& activeSkin() const { return active >= 0 && active < SLOTS && used[active] ? slot[size_t(active)] : standard(); }
    bool save(const std::string& path) const {
        FILE* f = std::fopen(path.c_str(), "wb");
        if (!f) return false;
        const uint8_t head[7] = {'D', 'H', 'S', 'K', 1, uint8_t(SLOTS), uint8_t(active + 1)};
        bool ok = std::fwrite(head, 1, 7, f) == 7;
        for (int i = 0; i < SLOTS && ok; ++i) {
            const uint8_t u = used[i] ? 1 : 0;
            ok = std::fwrite(&u, 1, 1, f) == 1 && std::fwrite(slot[size_t(i)].data(), 1, BYTES, f) == size_t(BYTES);
        }
        std::fclose(f);
        return ok;
    }
    bool load(const std::string& path) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return false;
        uint8_t head[7];
        bool ok = std::fread(head, 1, 7, f) == 7 && head[0] == 'D' && head[1] == 'H' && head[2] == 'S' && head[3] == 'K' && head[4] == 1;
        Store t;
        const int n = ok ? std::min(int(head[5]), SLOTS) : 0;
        for (int i = 0; i < n && ok; ++i) {
            uint8_t u = 0;
            ok = std::fread(&u, 1, 1, f) == 1 && std::fread(t.slot[size_t(i)].data(), 1, BYTES, f) == size_t(BYTES);
            t.used[i] = ok && u != 0;
        }
        std::fclose(f);
        if (!ok) return false;
        t.active = int(head[6]) - 1;
        if (t.active < -1 || t.active >= SLOTS || (t.active >= 0 && !t.used[t.active])) t.active = -1;
        *this = t;
        return true;
    }
};

// Malfarben: Haut, Haare, Grautöne, Farben
inline const uint8_t* paletteColor(int i) {
    static const uint8_t C[32][3] = {
        {255, 220, 177}, {241, 194, 125}, {224, 172, 105}, {198, 134, 66}, {141, 85, 36}, {92, 56, 30}, {40, 28, 20}, {230, 200, 120},
        {255, 255, 255}, {200, 200, 205}, {130, 130, 138}, {70, 70, 78}, {25, 25, 30}, {120, 80, 50}, {210, 190, 150}, {180, 130, 70},
        {200, 40, 40}, {120, 20, 30}, {255, 140, 120}, {240, 140, 40}, {250, 220, 60}, {140, 210, 60}, {50, 150, 60}, {30, 90, 40},
        {40, 170, 170}, {110, 180, 240}, {40, 80, 200}, {30, 40, 110}, {130, 70, 190}, {240, 130, 190}, {200, 50, 150}, {90, 60, 30}};
    return C[i < 0 || i >= 32 ? 0 : i];
}

}  // namespace skins
