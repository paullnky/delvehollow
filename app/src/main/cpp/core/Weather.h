#pragma once
// ab 1.72: Wetter. Jede Wetterart hat ihren eigenen Zeitplan (normal: selten, ein paar Minuten lang) und zeigt sich nur in
// ihren Biomen: Regen in Wald, Sonnenheide, Rubinwald und Azurwald, Schneefall im Winterwald, Ascheregen in der Ascheöde,
// Sandsturm in der Wüste. Welteinstellung WETTER: 0 normal, 1 immer an, 2 immer aus.
// Die Teilchen hängen fest an Weltspalten (kein Zustand je Teilchen): Spalte, Nummer und Zeit ergeben die Lage. Unter Dächern,
// Bäumen und in Höhlen fällt nichts (Höhe der Spalte).
#include "Chunk.h"
#include "WorldGen.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace weather {

enum Kind : int { RAIN = 0, SNOW, ASH, SAND, KINDS };

inline int kindForBiome(int b) {
    switch (b) {
        case wgen::DESERT: return SAND;
        case wgen::TUNDRA: case wgen::TAIGA: return SNOW;
        default: return RAIN;  // Wald, Sonnenheide, Rubinwald, Azurwald, Rosthain (ab 1.89 kein Ascheregen mehr)
    }
}
inline const char* kindName(int k) { static const char* N[KINDS] = {"REGEN", "SCHNEEFALL", "-", "SANDSTURM"}; return N[k < 0 || k >= KINDS ? 0 : k]; }

inline uint32_t hash3(int x, int z, uint32_t k) {
    uint32_t h = uint32_t(x) * 0x8da6b343u ^ uint32_t(z) * 0xd8163841u ^ k * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
inline float h01(uint32_t h) { return float(h & 0xFFFFFF) / 16777216.f; }

struct State {
    float level[KINDS] = {};   // Stärke des Ereignisses (überall), 0..1
    float local[KINDS] = {};   // Stärke beim Spieler (nur die Art seines Biomes, weich übergeblendet)
    float timer[KINDS] = {};
    bool active[KINDS] = {};
    uint32_t rng = 0x9e3779b9u;
    float rnd() { rng = rng * 1664525u + 1013904223u; return float(rng >> 8) / 16777216.f; }
    void init(uint32_t seed) {
        rng = seed * 2654435761u + 12345u;
        for (int k = 0; k < KINDS; ++k) { active[k] = false; level[k] = local[k] = 0.f; timer[k] = 240.f + 600.f * rnd(); }  // erstes Wetter nach 4-14 Minuten
    }
    // mode: 0 normal, 1 immer an, 2 immer aus; here = Wetterart am Spieler (-1: keine); day: Tageslicht 0..1 (ab 1.73 Sandsturm nur am Tag)
    void update(float dt, int mode, int here, float day = 1.f) {
        for (int k = 0; k < KINDS; ++k) {
            float target;
            if (mode == 1) target = 1.f;
            else if (mode == 2) target = 0.f;
            else {
                timer[k] -= dt;
                if (timer[k] <= 0.f) {
                    active[k] = !active[k];
                    timer[k] = active[k] ? 150.f + 210.f * rnd()    // 2,5 - 6 Minuten Wetter
                                         : 720.f + 900.f * rnd();   // dann 12 - 27 Minuten Ruhe
                }
                target = active[k] ? 1.f : 0.f;
            }
            if (k == SAND && mode != 2) target *= day > 0.5f ? 1.f : 0.f;  // ab 1.73: Sandstürme nur tagsüber (legen sich in der Dämmerung)
            const float rate = dt / 25.f;  // zieht in etwa 25 s auf bzw. ab
            level[k] += std::max(-rate, std::min(rate, target - level[k]));
            const float lt = k == here ? level[k] : 0.f;
            const float r2 = dt / 4.f;     // Biomwechsel: 4 s Überblendung
            local[k] += std::max(-r2, std::min(r2, lt - local[k]));
        }
    }
    // ab 1.73: Zustand speichern und laden (vorher war ein laufender Regen nach dem Neuladen der Welt weg)
    template <class PutF, class PutU>
    void save(PutF putF, PutU putU) const {
        for (int k = 0; k < KINDS; ++k) { putF(level[k]); putF(timer[k]); putU(active[k] ? 1u : 0u); }
        putU(rng);
    }
    template <class GetF, class GetU>
    bool load(GetF getF, GetU getU) {
        State t = *this;
        for (int k = 0; k < KINDS; ++k) {
            float lv, tm; uint32_t ac;
            if (!getF(lv) || !getF(tm) || !getU(ac)) return false;
            if (!std::isfinite(lv) || !std::isfinite(tm) || tm < 0.f || tm > 4000.f) return false;
            t.level[k] = std::max(0.f, std::min(1.f, lv));
            t.timer[k] = tm;
            t.active[k] = ac != 0;
            t.local[k] = 0.f;
        }
        uint32_t r;
        if (!getU(r)) return false;
        t.rng = r;
        *this = t;
        return true;
    }
    float strongest(int* kind = nullptr) const {
        int b = 0; for (int k = 1; k < KINDS; ++k) if (local[k] > local[b]) b = k;
        if (kind) *kind = b;
        return local[b];
    }
};

// Wie stark verändert ein Wetter Himmel und Nebel? (Farbe, Nebelweite als Anteil)
struct Look { float sky[3]; float fogMul; float light; float cloud; };
inline Look look(int k) {
    switch (k) {
        case RAIN: return {{0.50f, 0.55f, 0.62f}, 0.55f, 0.78f, 0.62f};
        case SNOW: return {{0.80f, 0.83f, 0.88f}, 0.50f, 0.92f, 0.85f};
        case ASH:  return {{0.42f, 0.39f, 0.37f}, 0.48f, 0.80f, 0.55f};
        default:   return {{0.80f, 0.60f, 0.36f}, 0.36f, 0.86f, 0.80f};  // Sandsturm: dichter Staub (ab 1.73 Sicht etwa 45 statt 25 Blöcke)
    }
}
// Himmels-/Nebelfarbe, Nebelweite und Helligkeit für die Stärken local[] (Nacht bleibt dunkel: Farbe mal Helligkeit des Himmels)
inline void applySky(const float local[KINDS], float sky[3], float zenith[3], float& fogMul, float& light, float& cloudTint) {
    fogMul = 1.f; light = 1.f; cloudTint = 1.f;
    const float lum = std::max(0.02f, 0.30f * sky[0] + 0.59f * sky[1] + 0.11f * sky[2]);
    const float dayLum = 0.72f;  // Helligkeit des Taghimmels am Horizont
    for (int k = 0; k < KINDS; ++k) {
        const float a = local[k];
        if (a <= 0.001f) continue;
        const Look L = look(k);
        const float s = std::min(1.f, lum / dayLum);
        for (int i = 0; i < 3; ++i) {
            const float c = L.sky[i] * s;
            sky[i] += (c - sky[i]) * a;
            zenith[i] += (c * 0.92f - zenith[i]) * a * 0.95f;  // ganz bedeckt
        }
        fogMul *= 1.f + (L.fogMul - 1.f) * a;
        light *= 1.f + (L.light - 1.f) * a;
        cloudTint *= 1.f + (L.cloud - 1.f) * a;
    }
}

// Höhen der Spalten um den Spieler (oberster fester Block), damit unter Dächern kein Regen fällt
struct Heights {
    static constexpr int R = 24, N = 2 * R + 1;
    int cx = 1 << 30, cz = 1 << 30;
    std::vector<int16_t> h = std::vector<int16_t>(size_t(N) * N, int16_t(-1));
    int next = 0;
    static constexpr int16_t UNKNOWN = 32767;
    template <class TopFn>
    void update(int px, int pz, TopFn top, int budget = 160) {
        const int dx = px - cx, dz = pz - cz;
        if (cx == (1 << 30) || std::abs(dx) >= N || std::abs(dz) >= N) {
            cx = px; cz = pz;
            std::fill(h.begin(), h.end(), UNKNOWN);
        } else if (dx != 0 || dz != 0) {  // gelaufen: Raster verschieben, nur die neuen Spalten fehlen
            std::vector<int16_t> o(size_t(N) * N, UNKNOWN);
            for (int j = 0; j < N; ++j)
                for (int i = 0; i < N; ++i) {
                    const int oi = i + dx, oj = j + dz;
                    if (oi >= 0 && oj >= 0 && oi < N && oj < N) o[size_t(j * N + i)] = h[size_t(oj * N + oi)];
                }
            h.swap(o);
            cx = px; cz = pz;
        }
        int left = budget * 3;  // zuerst fehlende Spalten (vom Spieler aus nach außen ist nicht nötig: das Raster ist klein)
        for (int i = 0; i < N * N && left > 0; ++i)
            if (h[size_t(i)] == UNKNOWN) { h[size_t(i)] = int16_t(std::min(32000, top(cx - R + i % N, cz - R + i / N))); --left; }
        for (int k = 0; k < budget; ++k) {  // dann nach und nach auffrischen (Bauen, Abbauen)
            const int i = next; next = (next + 1) % (N * N);
            h[size_t(i)] = int16_t(std::min(32000, top(cx - R + i % N, cz - R + i / N)));
        }
    }
    int at(int x, int z) const {
        const int i = x - (cx - R), j = z - (cz - R);
        if (i < 0 || j < 0 || i >= N || j >= N) return 1 << 20;  // außerhalb: nichts zeichnen
        const int16_t v = h[size_t(j * N + i)];
        return v == UNKNOWN ? (1 << 20) : int(v);
    }
    // Anteil offener Himmel über dem Kopf (5x5 Spalten um den Spieler): 1 draußen, 0 in Höhlen
    float exposure(float x, float eyeY, float z) const {
        int open = 0, n = 0;
        for (int dz = -4; dz <= 4; dz += 2)
            for (int dx = -4; dx <= 4; dx += 2) { ++n; if (at(int(std::floor(x)) + dx, int(std::floor(z)) + dz) < eyeY) ++open; }
        float e = float(open) / float(n);
        if (e == 0.f && at(int(std::floor(x)), int(std::floor(z))) - eyeY < 6.f) e = 0.18f;  // unter einem Dach: gedämpft hörbar
        return e;
    }
};

// Ein Viereck (zwei Dreiecke) für die Teilchen; V ist der Vertex-Typ der Welt
template <class V>
inline void quad(std::vector<V>& out, float ax, float ay, float az, float bx, float by, float bz, float sx, float sy, float sz,
                 float u0, float v0, float u1, float v1, float light) {
    // a = Mitte unten, b = Mitte oben, s = halbe Breite (Richtung)
    V p0{ax - sx, ay - sy, az - sz, u0, v1, light, 0.f}, p1{ax + sx, ay + sy, az + sz, u1, v1, light, 0.f},
      p2{bx + sx, by + sy, bz + sz, u1, v0, light, 0.f}, p3{bx - sx, by - sy, bz - sz, u0, v0, light, 0.f};
    p0.sky = p1.sky = p2.sky = p3.sky = light;
    out.insert(out.end(), {p0, p1, p2, p0, p2, p3});
}

// Teilchen einer Wetterart um die Kamera erzeugen. tile = Kachel im Atlas, t = Zeit (s), amt = Stärke 0..1,
// right = Rechts-Vektor der Kamera (waagerecht), cam = Kamera. Gibt die Zahl der Teilchen zurück.
template <class V>
inline int build(std::vector<V>& out, int kind, float amt, double t, float camX, float camY, float camZ, float rightX, float rightZ,
                 const Heights& hts, int tile, int atlasN, float light) {
    if (amt <= 0.01f) return 0;
    const float inv = 1.f / float(atlasN), e = 0.02f;
    const float tu0 = ((tile % atlasN) + e) * inv, tu1 = ((tile % atlasN) + 1 - e) * inv;
    const float tv0 = ((tile / atlasN) + e) * inv, tv1 = ((tile / atlasN) + 1 - e) * inv;
    int R, per; float H, speed, len, wid;
    switch (kind) {
        case RAIN: R = 14; per = 3; H = 26.f; speed = 13.f; len = 0.65f; wid = 0.018f; break;
        case SNOW: R = 14; per = 3; H = 20.f; speed = 1.3f; len = 0.07f; wid = 0.07f; break;
        case ASH:  R = 13; per = 3; H = 20.f; speed = 2.0f; len = 0.06f; wid = 0.06f; break;
        default:   R = 12; per = 2; H = 9.f; speed = 0.f; len = 0.035f; wid = 0.55f; break;  // Sand: waagerechte Streifen
    }
    const int x0 = int(std::floor(camX)), z0 = int(std::floor(camZ));
    const float base = camY - H * 0.42f;
    // ab 2.09: Sand am Boden um den Spieler festgemacht (vorher an der Augenhöhe: beim Springen flogen die Streifen mit hoch)
    const float groundY = std::min(float(hts.at(x0, z0)) + 1.f, camY);
    int n = 0;
    for (int dz = -R; dz <= R; ++dz)
        for (int dx = -R; dx <= R; ++dx) {
            if (dx * dx + dz * dz > R * R) continue;
            const int x = x0 + dx, z = z0 + dz;
            const float top = float(hts.at(x, z)) + 1.f;  // Oberkante des höchsten Blocks
            if (top > camY + H) continue;
            for (int k = 0; k < per; ++k) {
                const uint32_t h = hash3(x, z, uint32_t(k) * 7919u + uint32_t(kind) * 104729u);
                if (h01(h) > amt) continue;  // Dichte folgt der Stärke
                const float jx = h01(h * 747796405u), jz = h01(h * 2891336453u), ph = h01(h * 1103515245u), sv = 0.8f + 0.4f * h01(h * 22695477u);
                float px = float(x) + jx, pz = float(z) + jz, py;
                if (kind == SAND) {  // Sand fliegt waagerecht (Wind nach +X), in Bodennähe
                    const float span = float(2 * R);
                    float off = std::fmod(float(t) * 14.f * sv + ph * span, span);
                    px = float(x0 - R) + std::fmod(float(x - (x0 - R)) + off + span * 4.f, span) + jx;  // in X umlaufend
                    py = std::max(top, groundY - 1.f) + h01(h * 69069u) * 5.f;
                    const float tp = float(hts.at(int(std::floor(px)), z)) + 1.f;
                    if (py < tp) continue;
                    const float L = wid * (0.6f + 0.8f * h01(h * 362437u));
                    quad(out, px - L, py, pz, px + L, py, pz, 0.f, len, 0.f, tu0, tv0, tu1, tv1, light);
                    ++n;
                    continue;
                }
                // ab 2.09: Lage in der Welt (fällt mit festem Takt, wiederholt sich alle H Blöcke); die Kamera wählt nur, welche
                // Wiederholung im Fenster um sie herum liegt. Vorher hing die Höhe an der Kamera: beim Springen sprang alles mit.
                {
                    const float yw = -std::fmod(float(t) * speed * sv + ph * H, H);
                    py = yw + H * std::ceil((base - yw) / H);
                }
                if (py < top) continue;  // unter dem Dach bzw. im Boden
                {   // direkt vor dem Auge nichts (wäre riesig groß)
                    const float ex = px - camX, ey = py - camY, ez = pz - camZ;
                    if (ex * ex + ey * ey + ez * ez < (kind == RAIN ? 0.8f : 2.2f)) continue;
                }
                if (kind == RAIN) {
                    const float sl = 0.08f;  // leicht schräg im Wind
                    quad(out, px, py, pz, px + sl, py + len, pz, rightX * wid, 0.f, rightZ * wid, tu0, tv0, tu1, tv1, light);
                } else {  // Schnee und Asche: kleine, taumelnde Flocken (Kamera zugewandt)
                    const float w = float(t) * (kind == SNOW ? 1.1f : 2.3f) + ph * 6.283f;
                    px += 0.35f * std::sin(w) * (kind == SNOW ? 1.f : 0.6f);
                    pz += 0.35f * std::cos(w * 0.8f) * (kind == SNOW ? 1.f : 0.6f);
                    const float s = wid * (0.7f + 0.6f * h01(h * 1664525u));
                    const float c = kind == ASH ? std::cos(w * 1.7f) : 1.f, si = kind == ASH ? std::sin(w * 1.7f) : 0.f;  // Asche dreht sich
                    // U = (oben * c + rechts * si) * s (Mitte -> oberer Rand), S = (rechts * c - oben * si) * s (halbe Breite)
                    const float ux = rightX * si * s, uy = c * s, uz = rightZ * si * s;
                    const float sx = rightX * c * s, sy = -si * s, sz = rightZ * c * s;
                    quad(out, px - ux, py - uy, pz - uz, px + ux, py + uy, pz + uz, sx, sy, sz, tu0, tv0, tu1, tv1, light);
                }
                ++n;
            }
        }
    return n;
}

}  // namespace weather
