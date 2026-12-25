#pragma once
// Soundeffekte: im Code erzeugt (gefiltertes Rauschen + Töne). Ab 1.46 kommen Schritte, Schwimmen, die Schläge beim Abbauen
// (Spitzhacke/Schaufel) und der Treffer an Tieren aus den Aufnahmen (SoundData.h).
// Dazu ein kleiner Mixer, der mehrere Geräusche gleichzeitig mit leicht variierter Tonhöhe abspielt.
#include "Chunk.h"
#include "SoundData.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <atomic>
#include <mutex>
#include <vector>

constexpr int SND_RATE = 44100;

enum SoundMat { SM_STONE, SM_DIRT, SM_SAND, SM_WOOD, SM_LEAVES, SM_GLASS, SM_SNOW, SM_WATER, SM_GRASS /* ab 1.46 */, SM_COUNT };
enum SoundKind { SK_STEP, SK_HIT, SK_BREAK, SK_PLACE, SK_LAND, SK_COUNT };  // Schritt, Schlag beim Abbauen, Zerbrechen, Setzen, Landen
enum Fx { FX_CLICK, FX_POP, FX_COUNT };                                      // Oberflächen-Klick, Einsammeln

inline SoundMat soundMat(uint8_t b) {
    if (isShaped(b)) b = shapeMat(b);
    if (isDoor(b)) return SM_WOOD;
    if (isCraftTable(b) || isChest(b)) return SM_WOOD;
    if (isFurniture(b)) return SM_WOOD;  // ab 1.69 Möbel
    if (isFreePane(b)) return SM_GLASS;
    if (b == OIL || b == SUD) return SM_WATER;  // ab 1.81 Schwefelsud
    if (b == 117 /* violettes Gras */) return SM_GRASS;  // ab 1.75
    if (b == 120 || b == 121) return SM_WOOD;          // Großpilz
    if (b == 122 || b == 123 || b == 124 || b == 126) return SM_LEAVES;  // Leuchtpilz, Spinnwebe, Eiersack, Ranke
    switch (b) {
        case GRASS: case RUBY_GRASS: case AZURE_GRASS: case YELLOW_GRASS: case RUST_GRASS: return SM_GRASS;  // ab 1.46 eigene Schritte auf Gras
        case DIRT: return SM_DIRT;
        case SAND: case GRAVEL: return SM_SAND;
        case WOOD: case PLANKS: case RUBY_WOOD: case RUBY_PLANKS: case PALM_LOG: case PALM_PLANKS: case SPRUCE_LOG: case SPRUCE_PLANKS: case AZURE_LOG: case AZURE_PLANKS: case GOLD_LOG: case GOLD_PLANKS: case RUST_LOG: case RUST_PLANKS: case CRAFTING_TABLE: case CHEST: case PHANTOM_CHEST: case PHANTOM_TORCH: case TORCH: case TORCH_N: case TORCH_E: case TORCH_S: case TORCH_W:
        case 200: case 201: case 202: case 203: case 204: case 205: case 206: case 207:  // Holztür
        case 208: case 209: case 210: case 211: case 212: case 213: case 214: case 215:
        case LADDER: case LADDER_E: case LADDER_S: case LADDER_W: return SM_WOOD;
        case LEAVES: case RUBY_LEAVES: case PALM_LEAVES: case SPRUCE_LEAVES: case AZURE_LEAVES: case AZURE_SAPLING: case GOLD_LEAVES: case GOLD_SAPLING: case PALM_SAPLING: case SPRUCE_SAPLING: case SAPLING: case RUBY_SAPLING: case RUST_SAPLING: case RUST_LEAVES: case COTTON_LOWER: case COTTON_UPPER: case COTTON_SPROUT: return SM_LEAVES;
        case GLASS: case GLASS_PANE: case DGLASS_B: return SM_GLASS;
        case JELLY_BLOCK: return SM_SNOW;  // ab 1.63: weich
        case FENCE: case FENCE_GATE: return SM_WOOD;
        case SNOW: case SNOW_BRICKS_B: case SNOW_BLOCK_B: return SM_SNOW;  // ab 1.73 auch Schneeziegel (samt Treppen und Stufen)
        case WATER: return SM_WATER;
        default: return SM_STONE;  // Stein, Erze, Bruchstein, Sandstein, Ofen
    }
}
// ab 1.73 mit Blockzustand: Treppen und Stufen aus dem zweiten Material (z.B. Schneeziegeltreppe auf der Brettertreppen-ID) klingen nach ihm
inline SoundMat soundMatM(uint8_t b, int meta) { if (isBarsPane(b, meta)) return SM_STONE; return soundMat(isShaped(b) ? shapeMatM(b, meta) : b); }  // ab 1.87 Metallgitter klingt hart

namespace snd_detail {
struct Rng {
    uint32_t s;
    explicit Rng(uint32_t x) : s(x ? x : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return float(next() & 0xFFFFFF) / 8388608.f - 1.f; }   // -1..1
    float u() { return float(next() & 0xFFFFFF) / 16777216.f; }         // 0..1
};

// Klangprofil eines Materials: Band (Hochpass/Tiefpass in Hz), Dauer, Abklingzeit, Ton (Aufschlag), Knirschen, Einschwingzeit (ms)
// Dumpf und weich: viel tiefer "Aufschlag", wenig Zischen, langsames Einschwingen.
struct Prof { float lp, hp, ms, tau, tone, toneAmt, crunch, att; };

inline Prof profile(SoundMat m) {
    switch (m) {
        case SM_STONE:  return {1500.f, 100.f, 150.f, 38.f, 200.f, 1.00f, 0.f, 9.f};      // dumpfes "Dock"
        case SM_DIRT:   return {800.f, 70.f, 170.f, 48.f, 150.f, 0.90f, 0.f, 12.f};       // weiches, tiefes "Fump"
        case SM_SAND:   return {1500.f, 220.f, 210.f, 66.f, 0.f, 0.f, 0.f, 14.f};        // weiches "Schhh"
        case SM_WOOD:   return {1300.f, 110.f, 170.f, 42.f, 250.f, 1.10f, 0.f, 8.f};      // hohles "Tonk"
        case SM_LEAVES: return {1700.f, 350.f, 190.f, 56.f, 0.f, 0.f, 0.35f, 12.f};      // sanftes Rascheln
        case SM_SNOW:   return {1300.f, 300.f, 200.f, 62.f, 0.f, 0.f, 0.28f, 12.f};      // gedämpftes Knirschen
        case SM_WATER:  return {1400.f, 200.f, 300.f, 100.f, 0.f, 0.f, 0.f, 16.f};       // Plätschern
        default:        return {1500.f, 100.f, 150.f, 38.f, 0.f, 0.f, 0.f, 8.f};
    }
}

// Obergrenze der Frequenzen je Material (letzter, weicher Filter über dem fertigen Geräusch)
inline float topHz(SoundMat m) {
    switch (m) {
        case SM_STONE: return 1900.f;
        case SM_DIRT: return 1000.f;
        case SM_SAND: return 1800.f;
        case SM_WOOD: return 1700.f;
        case SM_LEAVES: return 2100.f;
        case SM_SNOW: return 1700.f;
        case SM_WATER: return 1800.f;
        default: return 2800.f;
    }
}

// Ein weicher Stoß: doppelt tiefpassgefiltertes Rauschen plus (je nach Material) ein tiefer, leicht absinkender Ton
inline void burst(std::vector<float>& out, size_t start, const Prof& p, float durMul, float pitch, float gain, float lpMul, Rng& r) {
    int n = int(p.ms * durMul * 0.001f * SND_RATE);
    if (start + n > out.size()) out.resize(start + n, 0.f);
    float lpA = 1.f - std::exp(-6.2831853f * std::min(p.lp * pitch * lpMul, 18000.f) / SND_RATE);
    float hpA = 1.f - std::exp(-6.2831853f * std::max(20.f, p.hp * pitch) / SND_RATE);
    float lp1 = 0.f, lp2 = 0.f, hpS = 0.f, ph = 0.f, cg = 1.f, cgT = 1.f;
    const float tau = p.tau * durMul * 0.001f * SND_RATE;
    const float attN = std::max(1.f, p.att * 0.001f * SND_RATE);
    const int gateN = std::max(1, int(0.006f * SND_RATE));
    for (int i = 0; i < n; ++i) {
        float ramp = float(i) < attN ? 0.5f - 0.5f * std::cos(3.14159265f * float(i) / attN) : 1.f;  // weiches Einschwingen
        float env = std::exp(-float(i) / tau) * ramp;
        float x = r.f();
        if (p.crunch > 0.f) {  // Rascheln/Knirschen: weich wechselnde Lautstärke statt hartem Knistern
            if (i % gateN == 0) cgT = (r.u() < p.crunch ? 1.f : 0.3f);
            cg += 0.02f * (cgT - cg);
            x *= cg;
        }
        lp1 += lpA * (x - lp1);
        lp2 += lpA * (lp1 - lp2);  // zweiter Tiefpass: sanfterer Abfall, weniger Zischen
        hpS += hpA * (lp2 - hpS);
        float y = (lp2 - hpS) * 3.4f;
        if (p.tone > 0.f) {        // tiefer "Aufschlag": Ton, der nach unten gleitet
            float f = p.tone * pitch * (1.f - 0.25f * (1.f - std::exp(-float(i) / (tau * 0.8f))));
            y += p.toneAmt * std::sin(ph) * std::exp(-float(i) / (tau * 1.3f));
            ph += 6.2831853f * f / SND_RATE;
        }
        out[start + i] += y * env * gain;
    }
}

// Heller, klirrender Ton (Glas)
inline void ping(std::vector<float>& out, size_t start, float freq, float ms, float gain) {
    int n = int(ms * 0.001f * SND_RATE);
    if (start + n > out.size()) out.resize(start + n, 0.f);
    float ph = 0.f, ph2 = 0.f;
    for (int i = 0; i < n; ++i) {
        float env = std::exp(-float(i) / (ms * 0.40f * 0.001f * SND_RATE)) * (float(i) < 0.004f * SND_RATE ? 0.5f - 0.5f * std::cos(3.14159265f * float(i) / (0.004f * SND_RATE)) : 1.f);
        out[start + i] += (std::sin(ph) + 0.45f * std::sin(ph2)) * env * gain;
        ph += 6.2831853f * freq / SND_RATE;
        ph2 += 6.2831853f * freq * 2.76f / SND_RATE;  // unharmonischer Oberton -> glasig
    }
}

inline std::vector<int16_t> finish(std::vector<float>& v, float peak, float topHzLimit = 3800.f) {
    // zwei hintereinander geschaltete Tiefpässe: nimmt allen Höhen die Schärfe
    float a = 1.f - std::exp(-6.2831853f * topHzLimit / SND_RATE), s1 = 0.f, s2 = 0.f;
    for (float& x : v) { s1 += a * (x - s1); s2 += a * (s1 - s2); x = s2; }
    float m = 1e-6f;
    for (float x : v) m = std::max(m, std::fabs(x));
    std::vector<int16_t> o(v.size());
    int fade = std::min<int>(int(v.size()) / 2, std::max(int(0.025f * SND_RATE), int(v.size()) / 5));  // weiches, längeres Ausblenden
    for (size_t i = 0; i < v.size(); ++i) {
        float g = 1.f;
        if (i + fade > v.size()) { float t = float(v.size() - i) / fade; g = t * t * (3.f - 2.f * t); }  // geglättet statt linear
        float y = std::tanh(1.5f * (v[i] / m)) / std::tanh(1.5f);  // sanfte Sättigung: rundet Spitzen ab, Geräusch wirkt voller statt knackig
        o[i] = int16_t(std::max(-1.f, std::min(1.f, y * peak * g)) * 32767.f);
    }
    return o;
}

inline std::vector<int16_t> synth(SoundMat mat, SoundKind kind, uint32_t seed) {
    if (mat == SM_GRASS) mat = SM_DIRT;  // erzeugte Geräusche: Gras klingt wie Erde
    Rng r(seed * 2654435761u + uint32_t(mat) * 97u + uint32_t(kind) * 1013u + 7u);
    Prof p = profile(mat);
    float top = topHz(mat);
    if (kind == SK_STEP || kind == SK_HIT || kind == SK_BREAK) {  // ab 1.28 viel weicher: dumpfer, langsamer einsetzend, leiser
        top *= 0.55f;
        p.lp *= 0.65f;
        p.att *= 2.2f;
        p.toneAmt *= 0.6f;
    }
    std::vector<float> out;
    float var = 0.94f + 0.12f * r.u();  // jede Variante etwas anders
    if (mat == SM_GLASS) {              // Glas: gedämpfte, tiefere Klirrtöne
        static const float F[4] = {700.f, 1000.f, 1400.f, 1900.f};
        int pings = kind == SK_BREAK ? 6 : (kind == SK_STEP || kind == SK_HIT ? 2 : 3);
        for (int i = 0; i < pings; ++i)
            ping(out, size_t(r.u() * (kind == SK_BREAK ? 0.16f : 0.03f) * SND_RATE), F[int(r.u() * 3.99f)] * (0.92f + 0.16f * r.u()),
                 kind == SK_BREAK ? 320.f : 180.f, 0.5f + 0.5f * r.u());
        Prof n{1800.f, 500.f, 90.f, 24.f, 0.f, 0.f, 0.f, 8.f};
        burst(out, 0, n, 1.f, var, 0.5f, 1.f, r);
        return finish(out, kind == SK_STEP ? 0.30f : 0.65f, top);
    }
    switch (kind) {
        case SK_STEP:  burst(out, 0, p, 1.f, var, 1.f, 1.f, r); return finish(out, 0.17f, top);
        case SK_HIT:   burst(out, 0, p, 0.85f, var * 1.05f, 1.f, 1.f, r); return finish(out, 0.24f, top);
        case SK_PLACE: burst(out, 0, p, 0.95f, var * 0.88f, 1.f, 0.8f, r); return finish(out, 0.50f, top);
        case SK_LAND: {
            Prof q = p;
            q.tone = 95.f; q.toneAmt = 0.95f;
            burst(out, 0, q, 1.5f, var * 0.8f, 1.f, 0.6f, r);
            return finish(out, 0.70f, top);
        }
        case SK_BREAK: {
            burst(out, 0, p, 2.4f, var, 1.f, 1.f, r);  // Hauptgeräusch
            for (int i = 0; i < 4; ++i)               // herabfallende Brocken, tief und gedämpft
                burst(out, size_t((0.03f + 0.18f * r.u()) * SND_RATE), p, 0.9f, 0.8f + 0.35f * r.u(), 0.30f, 0.9f, r);
            return finish(out, 0.42f, top);
        }
        default: return finish(out, 0.5f, top);
    }
}

inline std::vector<int16_t> synthFx(Fx fx, uint32_t seed) {
    Rng r(seed * 2246822519u + uint32_t(fx) * 3266489917u + 11u);
    std::vector<float> out;
    if (fx == FX_CLICK) {  // leises, tiefes Klopfen
        int n = int(0.05f * SND_RATE);
        out.assign(n, 0.f);
        float f = 420.f * (0.95f + 0.1f * r.u()), ph = 0.f;
        for (int i = 0; i < n; ++i) {
            float ramp = float(i) < 0.005f * SND_RATE ? 0.5f - 0.5f * std::cos(3.14159265f * float(i) / (0.005f * SND_RATE)) : 1.f;
            out[i] = (std::sin(ph) * 0.97f + r.f() * 0.03f) * std::exp(-float(i) / (0.011f * SND_RATE)) * ramp;
            ph += 6.2831853f * f / SND_RATE;
        }
        return finish(out, 0.30f, 1800.f);
    }
    int n = int(0.14f * SND_RATE);  // Einsammeln: kurzes, tiefes, aufsteigendes "Plop"
    out.assign(n, 0.f);
    float ph = 0.f, f0 = 280.f * (0.95f + 0.1f * r.u());
    for (int i = 0; i < n; ++i) {
        float t = float(i) / n;
        float ramp = float(i) < 0.004f * SND_RATE ? 0.5f - 0.5f * std::cos(3.14159265f * float(i) / (0.004f * SND_RATE)) : 1.f;
        out[i] = std::sin(ph) * std::exp(-t * 4.f) * ramp;
        ph += 6.2831853f * (f0 + 300.f * t) / SND_RATE;
    }
    return finish(out, 0.40f, 1600.f);
}
// ab 1.72 Wetter: Regen und Sandsturm als nahtlose Schleifen (8 s, das Ende geht weich in den Anfang über)
inline std::vector<int16_t> loopFinish(std::vector<float>& v, int n, int xf, float rms) {
    for (int i = 0; i < xf; ++i) {  // Überblendung mit gleicher Leistung
        const float t = (float(i) + 0.5f) / float(xf);
        v[size_t(i)] = v[size_t(i)] * std::sqrt(t) + v[size_t(n + i)] * std::sqrt(1.f - t);
    }
    v.resize(size_t(n));
    double e = 0.0;
    for (float x : v) e += double(x) * x;
    const float k = rms / float(std::sqrt(e / n) + 1e-9);
    std::vector<int16_t> o(v.size());
    for (size_t i = 0; i < v.size(); ++i) o[i] = int16_t(std::max(-1.f, std::min(1.f, std::tanh(v[i] * k * 1.2f) / 1.2f)) * 32767.f);
    return o;
}
inline std::vector<int16_t> synthRain(uint32_t seed = 7u) {
    const int n = 8 * SND_RATE, xf = SND_RATE / 2, m = n + xf;
    std::vector<float> v(size_t(m), 0.f);
    Rng r(seed * 747796405u + 1u);
    // gleichmäßiges Rauschen der vielen fernen Tropfen (Band etwa 350 Hz bis 5 kHz), leicht schwankend
    const float aL = 1.f - std::exp(-6.2831853f * 5200.f / SND_RATE), aH = 1.f - std::exp(-6.2831853f * 350.f / SND_RATE);
    float l1 = 0.f, l2 = 0.f, hp = 0.f, sw = 1.f;
    for (int i = 0; i < m; ++i) {
        if (i % 2205 == 0) sw = 0.85f + 0.3f * r.u();
        l1 += aL * (r.f() - l1); l2 += aL * (l1 - l2); hp += aH * (l2 - hp);
        v[size_t(i)] = (l2 - hp) * 0.9f * sw;
    }
    // dichtes Prasseln: kurze, weiche Tropfen in der Nähe (gefiltertes Rauschen mit hellem Anschlag)
    const int drops = int(float(m) / SND_RATE * 260.f);
    for (int d = 0; d < drops; ++d) {
        const int at = int(r.u() * float(m - 600));
        const float a = 0.15f + 0.85f * r.u() * r.u();
        const int len = 90 + int(r.u() * 260.f);
        const float fc = 1800.f + 3200.f * r.u(), al = 1.f - std::exp(-6.2831853f * fc / SND_RATE);
        float s1 = 0.f, s2 = 0.f;
        for (int k = 0; k < len; ++k) {
            s1 += al * (r.f() - s1); s2 += al * (s1 - s2);
            const float env = std::exp(-float(k) / (float(len) * 0.28f)) * (k < 8 ? float(k) / 8.f : 1.f);
            v[size_t(at + k)] += (s1 - s2) * 6.f * a * env;
        }
    }
    // tiefes Rauschen (Regen auf Laub und Boden)
    const float aL2 = 1.f - std::exp(-6.2831853f * 450.f / SND_RATE);
    float b1 = 0.f, b2 = 0.f;
    for (int i = 0; i < m; ++i) { b1 += aL2 * (r.f() - b1); b2 += aL2 * (b1 - b2); v[size_t(i)] += b2 * 1.6f; }
    {   // zuletzt die Höhen weicher (kein Zischen)
        const float a = 1.f - std::exp(-6.2831853f * 7000.f / SND_RATE);
        float s1 = 0.f, s2 = 0.f;
        for (float& x : v) { s1 += a * (x - s1); s2 += a * (s1 - s2); x = s2; }
    }
    return loopFinish(v, n, xf, 0.15f);
}
inline std::vector<int16_t> synthWind(uint32_t seed = 11u) {
    const int n = 8 * SND_RATE, xf = SND_RATE / 2, m = n + xf;
    std::vector<float> v(size_t(m), 0.f);
    Rng r(seed * 2891336453u + 3u);
    float lp = 0.f, bp = 0.f, hs1 = 0.f, hs2 = 0.f;  // Zustandsvariablen-Filter (Heulen) und Sandrieseln
    const float T = float(n);
    for (int i = 0; i < m; ++i) {
        const float t = float(i) / T;  // Perioden passen genau in die Schleife
        const float gust = 0.62f + 0.22f * std::sin(6.2831853f * 3.f * t) + 0.16f * std::sin(6.2831853f * 7.f * t + 1.3f);
        const float fc = 380.f + 260.f * std::sin(6.2831853f * 2.f * t + 0.4f) + 120.f * std::sin(6.2831853f * 5.f * t);
        const float f = 2.f * std::sin(3.14159265f * fc / SND_RATE), q = 0.35f;
        const float x = r.f();
        const float hpv = x - lp - q * bp;
        bp += f * hpv; lp += f * bp;
        // Sand: helles Rieseln, in Böen stärker
        const float ah = 1.f - std::exp(-6.2831853f * 6000.f / SND_RATE);
        hs1 += ah * (x - hs1); hs2 += ah * (hs1 - hs2);
        const float hiss = (x - hs2) * 0.10f * gust * gust;
        v[size_t(i)] = (bp * 0.55f + lp * 0.35f) * gust + hiss;
    }
    return loopFinish(v, n, xf, 0.17f);
}
// ab 1.75: weiches Wasser. Ein langsam an- und abschwellender, tief gefilterter Schwall (Schwimmzug, Floß am Bug), ohne Blubbern
// und ohne harten Anfang; raft: länger und tiefer, mit leisem Glucksen am Holz.
inline std::vector<int16_t> synthSoftWater(uint32_t seed, bool raft) {
    Rng r(seed * 2891336453u + 17u);
    const float len = raft ? 1.05f : 0.75f;
    const int n = int(len * SND_RATE);
    std::vector<float> v(size_t(n), 0.f);
    const float att = (raft ? 0.36f : 0.26f) * SND_RATE, rel = float(n) - att;
    const float aHp = 1.f - std::exp(-6.2831853f * 70.f / SND_RATE);
    float l1 = 0.f, l2 = 0.f, l3 = 0.f, hp = 0.f, wob = 0.f;
    const float base = raft ? 260.f : 340.f, swing = raft ? 300.f : 420.f, wobHz = 5.f + 3.f * r.u();
    for (int i = 0; i < n; ++i) {
        const float t = float(i) / float(n);
        float env = i < att ? std::sin(1.5707963f * float(i) / att) : std::cos(1.5707963f * float(i - att) / rel);
        env *= env;
        const float fc = base + swing * std::sin(3.14159265f * t) + 60.f * std::sin(6.2831853f * 1.7f * t + float(seed));
        const float a = 1.f - std::exp(-6.2831853f * fc / SND_RATE);
        const float x = r.f();
        l1 += a * (x - l1); l2 += a * (l1 - l2); l3 += a * (l2 - l3);  // drei Tiefpässe: sehr weich
        hp += aHp * (l3 - hp);
        wob = 0.85f + 0.15f * std::sin(6.2831853f * wobHz * float(i) / SND_RATE);
        v[size_t(i)] = (l3 - hp) * env * wob;
    }
    if (raft) {  // leises Glucksen: zwei tiefe, weich gedämpfte Töne
        for (int k = 0; k < 2; ++k) {
            const int at = int((0.18f + 0.38f * k + 0.08f * r.u()) * SND_RATE), m = int(0.22f * SND_RATE);
            const float f0 = 150.f + 60.f * r.u();
            float ph = 0.f;
            for (int i = 0; i < m && at + i < n; ++i) {
                const float e = std::sin(3.14159265f * float(i) / float(m));
                v[size_t(at + i)] += 0.05f * std::sin(ph) * e * e;
                ph += 6.2831853f * f0 * (1.f + 0.25f * float(i) / float(m)) / SND_RATE;
            }
        }
    }
    float m = 1e-6f;
    for (float x : v) m = std::max(m, std::fabs(x));
    std::vector<int16_t> o(v.size());
    for (size_t i = 0; i < v.size(); ++i) o[i] = int16_t(std::tanh(1.2f * v[i] / m) / std::tanh(1.2f) * 0.42f * 32767.f);
    return o;
}
// ab 1.75 Spinnen: leises Klicken der Kieferklauen mit einem Zischen; death = kurzes, abfallendes Fiepen mit Zischen
inline std::vector<int16_t> synthSpider(uint32_t seed, bool death) {
    Rng r(seed * 1103515245u + 12345u);
    const int n = int((death ? 0.55f : 0.42f) * SND_RATE);
    std::vector<float> v(size_t(n), 0.f);
    const float aHi = 1.f - std::exp(-6.2831853f * 2600.f / SND_RATE), aLo = 1.f - std::exp(-6.2831853f * 6200.f / SND_RATE);
    float h1 = 0.f, l1 = 0.f, l2 = 0.f;
    for (int i = 0; i < n; ++i) {  // Zischen: Band 2,6-6 kHz, an- und abschwellend
        const float t = float(i) / float(n);
        const float env = std::sin(3.14159265f * std::min(1.f, t * 1.15f)) * (death ? 0.9f : 0.55f);
        const float x = r.f();
        l1 += aLo * (x - l1); l2 += aLo * (l1 - l2); h1 += aHi * (l2 - h1);
        v[size_t(i)] = (l2 - h1) * env * 0.6f;
    }
    const int clicks = death ? 4 : 6 + int(r.u() * 4.f);
    int at = int(0.02f * SND_RATE);
    for (int c = 0; c < clicks && at < n - 200; ++c) {  // Klicken
        const int len = int(0.003f * SND_RATE);
        for (int k = 0; k < len; ++k) v[size_t(at + k)] += r.f() * (1.f - float(k) / float(len)) * 0.9f;
        at += int((0.025f + 0.025f * r.u()) * SND_RATE);
    }
    if (death) {  // abfallendes Fiepen
        float ph = 0.f;
        for (int i = 0; i < n; ++i) {
            const float t = float(i) / float(n), f = 1100.f - 750.f * t;
            v[size_t(i)] += 0.25f * std::sin(ph) * std::sin(3.14159265f * t);
            ph += 6.2831853f * f / SND_RATE;
        }
    }
    float m = 1e-6f;
    for (float x : v) m = std::max(m, std::fabs(x));
    std::vector<int16_t> o(v.size());
    for (size_t i = 0; i < v.size(); ++i) o[i] = int16_t(std::tanh(1.3f * v[i] / m) / std::tanh(1.3f) * 0.38f * 32767.f);
    return o;
}
// ab 1.75: ruhige Dauerschleife zum Schwimmen (sanftes Wellenrauschen, langsam atmend)
inline std::vector<int16_t> synthSwimLoop(uint32_t seed = 11u) {
    const int n = 6 * SND_RATE, xf = SND_RATE / 2, m = n + xf;
    std::vector<float> v(size_t(m), 0.f);
    Rng r(seed * 747796405u + 3u);
    const float aHp = 1.f - std::exp(-6.2831853f * 60.f / SND_RATE);
    float l1 = 0.f, l2 = 0.f, l3 = 0.f, hp = 0.f;
    for (int i = 0; i < m; ++i) {
        const float t = float(i) / SND_RATE;
        const float swell = 0.55f + 0.30f * std::sin(6.2831853f * 0.33f * t) + 0.15f * std::sin(6.2831853f * 0.71f * t + 1.3f);
        const float fc = 300.f + 260.f * swell;
        const float a = 1.f - std::exp(-6.2831853f * fc / SND_RATE);
        l1 += a * (r.f() - l1); l2 += a * (l1 - l2); l3 += a * (l2 - l3);
        hp += aHp * (l3 - hp);
        v[size_t(i)] = (l3 - hp) * swell;
    }
    return loopFinish(v, n, xf, 0.08f);
}
// ab 1.75: Schritte auf Gras weicher: Höhen dämpfen, leiser, weicher Anfang
inline std::vector<int16_t> softenStep(const std::vector<int16_t>& in, float gain, float lpHz) {
    std::vector<int16_t> o(in.size());
    const float a = 1.f - std::exp(-6.2831853f * lpHz / SND_RATE);
    float s1 = 0.f, s2 = 0.f;
    const int fadeIn = int(0.006f * SND_RATE);
    for (size_t i = 0; i < in.size(); ++i) {
        s1 += a * (in[i] / 32768.f - s1); s2 += a * (s1 - s2);
        const float g = int(i) < fadeIn ? float(i) / float(fadeIn) : 1.f;
        o[i] = int16_t(std::max(-1.f, std::min(1.f, s2 * gain * g)) * 32767.f);
    }
    return o;
}
// ab 1.76 Essen: ein kurzer, weicher Biss (gedämpftes Knuspern, zwei, drei Krümel) mit leichtem Schmatzen danach
// ab 1.95 Tür: Öffnen = Klinke klackt, dann ein kurzes Holzknarren (Haft-Gleit-Impulse durch eine Holzresonanz);
// Schließen = dumpfer Schlag des Türblatts gegen den Rahmen, gleich danach rastet die Klinke ein
inline std::vector<int16_t> synthDoor(bool open, uint32_t seed) {
    const int n = int((open ? 0.42f : 0.30f) * SND_RATE);
    std::vector<float> f(size_t(n), 0.f);
    uint32_t r = seed * 2654435761u + 91u;
    auto rnd = [&r]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return float(r & 0xFFFF) / 65535.f * 2.f - 1.f; };
    // einfacher Resonator (Bandpass zweiter Ordnung)
    struct Res { float a1 = 0, a2 = 0, g = 0, y1 = 0, y2 = 0; void set(float f, float q) { const float w = 6.2831853f * f / SND_RATE, rr = std::exp(-w / (2.f * q)); a1 = 2.f * rr * std::cos(w); a2 = -rr * rr; g = 1.f - rr; } float run(float x) { const float y = g * x + a1 * y1 + a2 * y2; y2 = y1; y1 = y; return y; } };
    Res clickR, woodR, woodR2, bodyR;
    clickR.set(3400.f, 6.f); woodR.set(open ? 720.f : 520.f, open ? 9.f : 4.f); woodR2.set(1350.f, 7.f); bodyR.set(190.f, 4.f);  // Schlag ohne tiefes Brummen (Handylautsprecher)
    auto click = [&](float d, float amp) { return (d >= 0.f && d < 0.012f) ? amp * rnd() * std::exp(-d * 420.f) : 0.f; };
    float creakPh = 0.f, lpN = 0.f;
    for (int i = 0; i < n; ++i) {
        const float t = float(i) / SND_RATE;
        float v = 0.f;
        if (open) {
            v += clickR.run(click(t, 2.2f) + click(t - 0.018f, 1.2f)) * 2.4f;
            const float d = t - 0.05f;  // Knarren 0,05 .. 0,40 s, die Impulsrate steigt und fällt
            if (d > 0.f && d < 0.35f) {
                const float rate = 55.f + 70.f * std::sin(3.14159265f * d / 0.35f) + 8.f * rnd();
                creakPh += rate / SND_RATE;
                float imp = 0.f;
                if (creakPh >= 1.f) { creakPh -= 1.f; imp = 1.f + 0.3f * rnd(); }
                const float env = std::sin(3.14159265f * d / 0.35f);
                v += (woodR.run(imp) * 3.0f + woodR2.run(imp) * 1.4f) * env * 0.55f;
            }
        } else {
            const float d = t - 0.004f;  // Schlag: tiefer Körper und kurzes dumpfes Rauschen
            if (d >= 0.f) {
                lpN += 0.08f * (rnd() - lpN);
                const float env = d < 0.003f ? d / 0.003f : std::exp(-(d - 0.003f) * 38.f);
                v += bodyR.run(lpN * env * 6.f) * 0.45f + woodR.run(lpN * env * 6.f) * 2.2f + lpN * env * 0.35f;
            }
            v += clickR.run(click(t - 0.075f, 1.8f) + click(t - 0.088f, 0.9f)) * 9.f;
        }
        f[size_t(i)] = v;
    }
    // leise beginnen und enden, dann auf eine feste Spitze bringen (Öffnen etwas leiser als Schließen)
    const int fade = int(0.004f * SND_RATE);
    for (int i = 0; i < fade && i < n; ++i) { f[size_t(i)] *= float(i) / fade; f[size_t(n - 1 - i)] *= float(i) / fade; }
    float pk = 1e-6f;
    for (float v : f) pk = std::max(pk, std::fabs(v));
    const float k = (open ? 0.30f : 0.38f) / pk;
    std::vector<int16_t> o(f.size());
    for (int i = 0; i < n; ++i) o[size_t(i)] = int16_t(std::max(-1.f, std::min(1.f, f[size_t(i)] * k)) * 32767.f);
    return o;
}
inline std::vector<int16_t> synthChew(uint32_t seed) {
    const int n = int(0.30f * SND_RATE);
    std::vector<int16_t> o(size_t(n), 0);
    uint32_t r = seed * 2654435761u + 17u;
    auto rnd = [&r]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return float(r & 0xFFFF) / 65535.f * 2.f - 1.f; };
    float lp1 = 0.f, lp2 = 0.f, hp = 0.f, lpm = 0.f;
    const float a = 1.f - std::exp(-6.2831853f * 1400.f / SND_RATE), ah = 1.f - std::exp(-6.2831853f * 260.f / SND_RATE);
    const float am = 1.f - std::exp(-6.2831853f * 500.f / SND_RATE);
    // Krümel: kurze Knackser zu festen Zeiten nach dem Biss
    const float crumbT[3] = {0.012f, 0.050f, 0.094f}, crumbA[3] = {1.f, 0.55f, 0.35f};
    for (int i = 0; i < n; ++i) {
        const float t = float(i) / SND_RATE;
        float env = 0.f;
        for (int k = 0; k < 3; ++k) { const float d = t - crumbT[k]; if (d >= 0.f && d < 0.05f) env += crumbA[k] * (d < 0.003f ? d / 0.003f : std::exp(-(d - 0.003f) * 70.f)); }
        lp1 += a * (rnd() - lp1); lp2 += a * (lp1 - lp2); hp += ah * (lp2 - hp);
        float v = (lp2 - hp) * env * 1.6f;
        // Schmatzen: leises, tiefes Rauschen mit Hüllkurve um 0,2 s
        const float dm = t - 0.17f;
        if (dm > 0.f && dm < 0.12f) { lpm += am * (rnd() - lpm); v += lpm * 0.9f * std::sin(3.14159265f * dm / 0.12f); }
        o[size_t(i)] = int16_t(std::max(-1.f, std::min(1.f, v * 0.55f)) * 32767.f);
    }
    return o;
}
}  // namespace snd_detail

enum Rec { REC_PICK, REC_SHOVEL, REC_MOBHIT, REC_BREAK, REC_BREAK_STONE /* ab 1.76 weicher für Gestein */, REC_EAT /* ab 1.76 Kauen */,
           REC_DOOR_OPEN, REC_DOOR_CLOSE /* ab 1.95 Türen */, REC_COUNT };
// ab 1.62: Tierstimmen aus den Aufnahmen (assets/sounds/*.raw, mono, 44100 Hz, 16 Bit): je 3 Rufe und ein Todesgeräusch
enum AnimalVoice { AV_EAGLE, AV_FOX, AV_BOAR, AV_CRYPT, AV_ORCA /* ab 1.94 */, AV_COUNT };
inline const char* animalVoiceName(int v) { static const char* N[AV_COUNT] = {"eagle", "fox", "boar", "crypt", "orca"}; return N[v]; }  // Aufnahmen ohne Material (ab 1.46, Blockbruch ab 1.47)

struct SoundBank {
    static constexpr int VARIANTS = 4;
    std::vector<int16_t> mat[SM_COUNT][SK_COUNT][VARIANTS];
    std::vector<int16_t> fx[FX_COUNT][VARIANTS];
    std::vector<int16_t> rec[REC_COUNT];
    std::vector<int16_t> animal[AV_COUNT][4];  // 0..2 Rufe, 3 Tod (werden vom Spiel aus den Assets geladen)
    std::vector<int16_t> rain, wind;  // ab 1.72 Wetter (Schleifen)
    std::vector<int16_t> raftLap[VARIANTS];  // ab 1.75 Floß: weiches Plätschern am Bug
    std::vector<int16_t> swimLoop;           // ab 1.75 Schwimmen: ruhige Schleife (erzeugt, statt der Aufnahme)
    std::vector<int16_t> spider[4];          // ab 1.75 Spinnen: drei Rufe, Tod
    std::vector<int16_t> spell[3];  // ab 1.67: Zauber von Feuer-, Frost- und Blitzstab (den Aufnahmen, assets/sounds/spell_*.raw)
    // Aufnahme (22050 Hz) auf die Mischrate (44100 Hz) bringen: linear verdoppeln
    template <size_t N>
    static std::vector<int16_t> up(const int16_t (&a)[N]) {
        std::vector<int16_t> o;
        o.reserve(N * 2);
        for (size_t i = 0; i < N; ++i) {
            o.push_back(a[i]);
            o.push_back(int16_t((int(a[i]) + int(i + 1 < N ? a[i + 1] : a[i])) / 2));
        }
        return o;
    }
    void build() {
        static_assert(snddata::RATE * 2 == SND_RATE, "Aufnahmen: halbe Mischrate erwartet");
        for (int m = 0; m < SM_COUNT; ++m)
            for (int k = 0; k < SK_COUNT; ++k)
                for (int v = 0; v < VARIANTS; ++v) mat[m][k][v] = snd_detail::synth(SoundMat(m), SoundKind(k), uint32_t(v + 1));
        for (int f = 0; f < FX_COUNT; ++f)
            for (int v = 0; v < VARIANTS; ++v) fx[f][v] = snd_detail::synthFx(Fx(f), uint32_t(v + 1));
        // Schritte aus den Aufnahmen (je 4 Varianten); Sand gilt auch für Asche und Kies (soundMat)
        auto steps = [&](SoundMat m, const std::vector<int16_t>& a, const std::vector<int16_t>& b, const std::vector<int16_t>& c, const std::vector<int16_t>& d) {
            mat[m][SK_STEP][0] = a; mat[m][SK_STEP][1] = b; mat[m][SK_STEP][2] = c; mat[m][SK_STEP][3] = d;
        };
        using namespace snddata;
        steps(SM_STONE, up(STEP_STONE_0), up(STEP_STONE_1), up(STEP_STONE_2), up(STEP_STONE_3));
        steps(SM_SAND, up(STEP_SAND_0), up(STEP_SAND_1), up(STEP_SAND_2), up(STEP_SAND_3));
        steps(SM_WOOD, up(STEP_WOOD_0), up(STEP_WOOD_1), up(STEP_WOOD_2), up(STEP_WOOD_3));
        steps(SM_DIRT, up(STEP_DIRT_0), up(STEP_DIRT_1), up(STEP_DIRT_2), up(STEP_DIRT_3));
        steps(SM_SNOW, up(STEP_SNOW_0), up(STEP_SNOW_1), up(STEP_SNOW_2), up(STEP_SNOW_3));
        steps(SM_GRASS, up(STEP_GRASS_0), up(STEP_GRASS_1), up(STEP_GRASS_2), up(STEP_GRASS_3));
        for (auto& g : mat[SM_GRASS][SK_STEP]) g = snd_detail::softenStep(g, 0.68f, 2100.f);  // ab 1.75 weicher und leiser
        for (auto& g : mat[SM_SAND][SK_STEP]) g = snd_detail::softenStep(g, 0.50f, 1500.f);   // ab 1.76 Sand und Kies ebenso, noch etwas leiser
        for (int k = 0; k < SK_COUNT; ++k)  // ab 1.76 Gestein beim Abbauen weicher: Schlag und Bruch dumpfer und leiser
            if (k == SK_HIT || k == SK_BREAK) for (auto& g : mat[SM_STONE][k]) g = snd_detail::softenStep(g, 0.62f, 1700.f);
        for (int v = 0; v < VARIANTS; ++v) {  // ab 1.75 Schwimmen und Floß: eigene weiche Wassergeräusche
            mat[SM_WATER][SK_STEP][v] = snd_detail::synthSoftWater(uint32_t(v + 1), false);
            raftLap[v] = snd_detail::synthSoftWater(uint32_t(v + 11), true);
        }
        swimLoop = snd_detail::synthSwimLoop();
        for (int k = 0; k < 4; ++k) spider[k] = snd_detail::synthSpider(uint32_t(k + 3), k == 3);
        rec[REC_PICK] = snd_detail::softenStep(up(PICK), 0.55f, 1900.f);  // ab 1.76 wesentlich weicher (vorher die Aufnahme unverändert)
        rec[REC_SHOVEL] = up(SHOVEL);
        rec[REC_MOBHIT] = up(MOBHIT);
        rec[REC_BREAK] = up(BREAK);  // ab 1.47: aufgenommenes Block-bricht-Geräusch
        rec[REC_BREAK_STONE] = snd_detail::softenStep(rec[REC_BREAK], 0.60f, 1600.f);  // ab 1.76 für Stein, Erze und Ziegel
        rec[REC_EAT] = snd_detail::synthChew(7u);  // ab 1.76 Essen
        rec[REC_DOOR_OPEN] = snd_detail::synthDoor(true, 3u);    // ab 1.95
        rec[REC_DOOR_CLOSE] = snd_detail::synthDoor(false, 5u);
        rain = snd_detail::synthRain();
        wind = snd_detail::synthWind();
    }
};

// Mischt bis zu 32 Geräusche gleichzeitig, dazu drei Dauerschleifen (Schwimmen, Regen, Sandsturm) und die Musik.
// ab 1.72 ohne Knacken:
//  - play() legt nur einen Auftrag in eine Warteschlange; der Audio-Thread wartet nie auf eine Sperre und gibt nie mehr einen
//    stummen Block aus (vorher: Sperre belegt -> ganzer Block still -> Knacks, auch in der Musik)
//  - jedes Geräusch wird am Anfang und Ende kurz ein- und ausgeblendet, ein verdrängtes Geräusch blendet in 3 ms aus
//  - Musik in Stereo (vorher zu Mono gemischt), Vorlauf aus einem eigenen Thread; läuft der Puffer doch einmal leer, blendet sie
//    weich aus und wieder ein statt hart abzureißen
//  - Begrenzer erst ab 80 % Aussteuerung (vorher tanh auf alles: leichte Verzerrung bei lauter Musik)
class Mixer {
public:
    static constexpr int LOOPS = 3;  // 0 Schwimmen, 1 Regen, 2 Sandsturm (ab 1.72)
    void setOutputRate(int hz) { outRate_ = hz > 0 ? hz : SND_RATE; }
    void setChannels(int c) { ch_ = c >= 2 ? 2 : 1; }
    int channels() const { return ch_; }

    // dry (ab 1.77): ohne Hall (Klicks der Oberfläche, Einsammeln)
    void play(const std::vector<int16_t>& s, float vol, float pitch, bool dry = false) {
        if (s.size() < 2 || muted_) return;
        while (qlock_.test_and_set(std::memory_order_acquire)) {}  // nur zwischen mehreren Spiel-Threads, nie im Audio-Thread
        const uint32_t w = qw_.load(std::memory_order_relaxed);
        if (w - qr_.load(std::memory_order_acquire) < QN) {
            q_[w & (QN - 1)] = Cmd{&s, vol, pitch, dry};
            qw_.store(w + 1, std::memory_order_release);
        }
        qlock_.clear(std::memory_order_release);
    }

    // Dauerschleifen: das Spiel setzt nur die Ziellautstärke, der Audio-Thread blendet weich über
    void setLoopN(int i, std::vector<int16_t> s) {
        if (i < 0 || i >= LOOPS) return;
        std::lock_guard<std::mutex> lk(lmu_);
        pend_[i] = std::move(s);
        pendHas_[i].store(true);
        has_[i].store(pend_[i].size() > 2);
    }
    void setLoopTargetN(int i, float v) { if (i >= 0 && i < LOOPS) target_[i].store(std::max(0.f, std::min(1.f, v))); }
    bool hasLoopN(int i) const { return i >= 0 && i < LOOPS && has_[i].load(); }
    void setLoop(std::vector<int16_t> s) { setLoopN(0, std::move(s)); }  // Schwimmen (wie bis 1.71)
    void setLoopTarget(float v) { setLoopTargetN(0, v); }
    bool hasLoop() const { return hasLoopN(0); }

    void setMuted(bool m) { muted_ = m; }
    // ab 1.75: Hall (0 = keiner, 1 = große Höhle); das Spiel setzt das Ziel, der Audio-Thread blendet weich über
    void setReverb(float w) { revTarget_.store(std::max(0.f, std::min(1.f, w))); }
    float reverb() const { return revWet_; }
    void setVolume(float v) { master_ = 1.1f * std::max(0.f, std::min(1.f, v)); }  // 0..1 (Optionen: Lautstärke 0-100)
    bool muted() const { return muted_; }

    static float softClip(float x) {  // bis 0,8 unverändert, darüber weich bis höchstens 1
        const float a = std::fabs(x);
        if (a <= 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh((a - 0.8f) / 0.2f);
        return x < 0.f ? -y : y;
    }

    // out: frames Rahmen mit channels() Kanälen (verschachtelt)
    void mix(int16_t* out, int frames) {
        if (int(acc_.size()) < frames) { acc_.resize(frames); ml_.resize(frames); mr2_.resize(frames); }
        std::fill(acc_.begin(), acc_.begin() + frames, 0.f);
        std::fill(ml_.begin(), ml_.begin() + frames, 0.f);
        std::fill(mr2_.begin(), mr2_.begin() + frames, 0.f);
        drainQueue();
        for (auto& v : voices_) if (!v.dry) mixVoice(v, frames);
        for (auto& v : tails_) if (!v.dry) mixVoice(v, frames);
        applyReverb(frames);  // ab 1.75 Hall in Höhlen (nur die Geräusche, nicht Schleifen und Musik)
        for (auto& v : voices_) if (v.dry) mixVoice(v, frames);  // ab 1.77 ohne Hall
        for (auto& v : tails_) if (v.dry) mixVoice(v, frames);
        mixLoops(frames);
        mixMusic(frames);
        for (int i = 0; i < frames; ++i) {
            const float fx = acc_[i] * master_;
            if (ch_ == 2) {
                out[2 * i] = int16_t(softClip(fx + ml_[i]) * 32767.f);
                out[2 * i + 1] = int16_t(softClip(fx + mr2_[i]) * 32767.f);
            } else {
                out[i] = int16_t(softClip(fx + 0.5f * (ml_[i] + mr2_[i])) * 32767.f);
            }
        }
    }

    // ----- Musik (ab 1.50, ab 1.72 Stereo): Rahmen (L, R) in einem Ringpuffer. Ein Thread des Spiels schreibt (musicPush), der
    // Audio-Thread liest (in mix). Eigene Lautstärke (Optionen: Musik 0-100), dazu Ein- und Ausblenden. -----
    static constexpr uint32_t MUSIC_RING = 1u << 18;  // Rahmen, ca. 6 s
    uint32_t musicSpace() const { return MUSIC_RING - 4 - (mw_.load() - mr_.load()); }
    void musicPush(const int16_t* lr, uint32_t frames) {  // verschachtelt L, R
        uint32_t w = mw_.load();
        for (uint32_t i = 0; i < frames; ++i) {
            const uint32_t k = ((w + i) & (MUSIC_RING - 1)) * 2;
            mbuf_[k] = lr[2 * i]; mbuf_[k + 1] = lr[2 * i + 1];
        }
        mw_.store(w + frames);
    }
    void musicStop() { mstop_.store(true); }          // Audio-Thread blendet in 20 ms aus und verwirft den Rest
    bool musicStopping() const { return mstop_.load(); }
    uint32_t musicBuffered() const { return mw_.load() - mr_.load(); }
    void setMusicVolume(float v) { mvol_.store(std::max(0.f, std::min(1.f, v))); }
    void setMusicFade(float f) { mfade_.store(std::max(0.f, std::min(1.f, f))); }
    int musicUnderruns() const { return munder_.load(); }  // für Tests

private:
    struct Cmd { const std::vector<int16_t>* snd; float vol, pitch; bool dry; };
    static constexpr uint32_t QN = 128;
    Cmd q_[QN];
    std::atomic<uint32_t> qw_{0}, qr_{0};
    std::atomic_flag qlock_ = ATOMIC_FLAG_INIT;
    struct Voice { const std::vector<int16_t>* snd = nullptr; double pos = 0.0, step = 1.0; float vol = 1.f; int fade = 0; bool dry = false; };
    static constexpr int NV = 32, NT = 8, RAMP_IN = 48, RAMP_OUT = 96, STEAL_FADE = 128;
    Voice voices_[NV], tails_[NT];

    void drainQueue() {
        uint32_t r = qr_.load(std::memory_order_relaxed);
        const uint32_t w = qw_.load(std::memory_order_acquire);
        for (; r != w; ++r) {
            const Cmd& c = q_[r & (QN - 1)];
            Voice* slot = nullptr;
            for (auto& v : voices_) if (!v.snd) { slot = &v; break; }
            if (!slot) {  // alle belegt: das am weitesten fortgeschrittene verdrängen (es blendet als "Schwanz" kurz aus)
                double best = -1.0;
                for (auto& v : voices_) { const double prog = v.pos / double(v.snd->size()); if (prog > best) { best = prog; slot = &v; } }
                for (auto& t : tails_) if (!t.snd) { t = *slot; t.fade = STEAL_FADE; break; }
            }
            slot->snd = c.snd;
            slot->pos = 0.0;
            slot->step = double(c.pitch) * double(SND_RATE) / double(outRate_);
            slot->vol = c.vol;
            slot->fade = 0;
            slot->dry = c.dry;
        }
        qr_.store(r, std::memory_order_release);
    }
    void mixVoice(Voice& v, int frames) {
        if (!v.snd) return;
        const std::vector<int16_t>& s = *v.snd;
        const double n = double(s.size());
        for (int i = 0; i < frames; ++i) {
            const size_t idx = size_t(v.pos);
            if (idx + 1 >= s.size()) { v.snd = nullptr; return; }
            const float fr = float(v.pos - double(idx));
            const float a = s[idx] * (1.f / 32768.f), b = s[idx + 1] * (1.f / 32768.f);
            // weiche Ränder: Aufnahmen beginnen und enden nicht immer bei null
            float g = std::min(1.f, float(v.pos / v.step) / float(RAMP_IN));
            g = std::min(g, float((n - 1.0 - v.pos) / v.step) / float(RAMP_OUT));
            if (v.fade > 0) { g *= float(v.fade) / float(STEAL_FADE); if (--v.fade == 0) { v.snd = nullptr; return; } }
            acc_[i] += (a + (b - a) * fr) * v.vol * std::max(0.f, g);
            v.pos += v.step;
        }
    }

    std::mutex lmu_;
    std::vector<int16_t> pend_[LOOPS], loop_[LOOPS];
    std::atomic<bool> pendHas_[LOOPS] = {}, has_[LOOPS] = {};
    std::atomic<float> target_[LOOPS] = {};
    double lpos_[LOOPS] = {};
    float lvol_[LOOPS] = {};
    void mixLoops(int frames) {
        for (int L = 0; L < LOOPS; ++L) {
            if (pendHas_[L].load()) {  // neue Schleife übernehmen, aber nur ohne Warten
                std::unique_lock<std::mutex> lk(lmu_, std::try_to_lock);
                if (lk.owns_lock()) { loop_[L].swap(pend_[L]); pend_[L].clear(); pendHas_[L].store(false); lpos_[L] = 0.0; }
            }
            const std::vector<int16_t>& lp = loop_[L];
            if (lp.size() <= 2) continue;
            const float tgt = muted_ ? 0.f : target_[L].load();
            if (tgt == 0.f && lvol_[L] == 0.f) continue;
            const float k = 1.f - std::exp(-1.f / (0.25f * float(outRate_)));  // Lautstärke folgt dem Ziel in etwa 0,25 s
            const double step = double(SND_RATE) / double(outRate_);
            const size_t n = lp.size();
            for (int i = 0; i < frames; ++i) {
                lvol_[L] += (tgt - lvol_[L]) * k;
                if (lvol_[L] < 1e-4f && tgt == 0.f) { lvol_[L] = 0.f; break; }
                const size_t idx = size_t(lpos_[L]) % n;
                const float fr = float(lpos_[L] - std::floor(lpos_[L]));
                const float a = lp[idx] * (1.f / 32768.f), b = lp[(idx + 1) % n] * (1.f / 32768.f);
                acc_[i] += (a + (b - a) * fr) * lvol_[L];
                lpos_[L] += step;
                if (lpos_[L] >= double(n)) lpos_[L] -= double(n);
            }
        }
    }

    std::vector<int16_t> mbuf_ = std::vector<int16_t>(size_t(MUSIC_RING) * 2, 0);
    std::atomic<uint32_t> mw_{0}, mr_{0};
    std::atomic<bool> mstop_{false};
    std::atomic<float> mvol_{0.5f}, mfade_{1.f};
    std::atomic<int> munder_{0};
    std::vector<float> ml_, mr2_;
    double mfrac_ = 0.0;     // Bruchteil der Leseposition (andere Ausgaberate als 44100 Hz)
    float mgain_ = 0.f;      // Ein-/Ausblenden bei Pufferende, Stopp und Start (gegen Knacken)
    float mlastL_ = 0.f, mlastR_ = 0.f;
    bool mstarved_ = false;
    void mixMusic(int frames) {
        const float vol = mvol_.load() * mfade_.load() * (muted_ ? 0.f : 1.f) * 0.8f;
        const double step = double(SND_RATE) / double(outRate_);
        const float kIn = 1.f / (0.010f * float(outRate_)), kOut = 1.f / (0.020f * float(outRate_));
        const bool stop = mstop_.load();
        uint32_t r = mr_.load();
        const uint32_t w = mw_.load();
        for (int i = 0; i < frames; ++i) {
            const bool have = r + 1 < w;
            if (have) {
                const uint32_t k0 = (r & (MUSIC_RING - 1)) * 2, k1 = ((r + 1) & (MUSIC_RING - 1)) * 2;
                const float f = float(mfrac_);
                mlastL_ = (mbuf_[k0] + (mbuf_[k1] - mbuf_[k0]) * f) * (1.f / 32768.f);
                mlastR_ = (mbuf_[k0 + 1] + (mbuf_[k1 + 1] - mbuf_[k0 + 1]) * f) * (1.f / 32768.f);
                mgain_ = stop ? std::max(0.f, mgain_ - kOut) : std::min(1.f, mgain_ + kIn);
                mstarved_ = false;
                mfrac_ += step;
                const uint32_t adv = uint32_t(mfrac_);
                r += adv;
                mfrac_ -= adv;
            } else {  // nichts da (Ende, Stopp oder Puffer leer): letzten Wert weich auf null bringen
                if (!stop && !mstarved_ && mgain_ > 0.5f && w != 0) { munder_.fetch_add(1); mstarved_ = true; }
                mgain_ = std::max(0.f, mgain_ - kOut);
            }
            ml_[i] += mlastL_ * mgain_ * vol;
            mr2_[i] += mlastR_ * mgain_ * vol;
        }
        if (stop && mgain_ <= 0.f) { r = w; mfrac_ = 0.0; mgain_ = 0.f; mlastL_ = mlastR_ = 0.f; mstop_.store(false); }
        mr_.store(r);
    }
    // ----- ab 1.75 Hall: sechs gedämpfte Kammfilter parallel, dann drei Allpässe (wie ein Freeverb, mono) -----
    static constexpr int REV_C = 6, REV_A = 3;
    std::vector<float> combBuf_[REV_C], apBuf_[REV_A];
    int combPos_[REV_C] = {}, apPos_[REV_A] = {};
    float combLp_[REV_C] = {};
    int revRate_ = 0;
    std::atomic<float> revTarget_{0.f};
    float revWet_ = 0.f, revIdle_ = 0.f;
    void applyReverb(int frames) {
        const float tgt = muted_ ? 0.f : revTarget_.load();
        if (tgt == 0.f && revWet_ < 1e-4f && revIdle_ > float(outRate_) * 3.f) { revWet_ = 0.f; return; }  // ganz aus und abgeklungen
        if (revRate_ != outRate_) {
            static const int C[REV_C] = {1557, 1617, 1491, 1422, 1277, 1356}, A[REV_A] = {556, 441, 341};
            const float k = float(outRate_) / 44100.f * 1.18f;  // etwas längere Wege: Höhle statt Zimmer
            for (int i = 0; i < REV_C; ++i) { combBuf_[i].assign(size_t(std::max(8.f, C[i] * k)), 0.f); combPos_[i] = 0; combLp_[i] = 0.f; }
            for (int i = 0; i < REV_A; ++i) { apBuf_[i].assign(size_t(std::max(8.f, A[i] * k)), 0.f); apPos_[i] = 0; }
            revRate_ = outRate_;
        }
        const float kw = 1.f - std::exp(-1.f / (0.6f * float(outRate_)));  // Übergang in etwa 0,6 s
        const float fb = 0.83f, damp = 0.38f;
        bool loud = false;
        for (int i = 0; i < frames; ++i) {
            revWet_ += (tgt - revWet_) * kw;
            const float x = acc_[i] * 0.045f;
            if (std::fabs(acc_[i]) > 1e-4f) loud = true;
            float y = 0.f;
            for (int c = 0; c < REV_C; ++c) {
                std::vector<float>& b = combBuf_[c];
                const float o = b[size_t(combPos_[c])];
                combLp_[c] = o * (1.f - damp) + combLp_[c] * damp;
                b[size_t(combPos_[c])] = x + combLp_[c] * fb;
                if (++combPos_[c] >= int(b.size())) combPos_[c] = 0;
                y += o;
            }
            for (int a = 0; a < REV_A; ++a) {
                std::vector<float>& b = apBuf_[a];
                const float o = b[size_t(apPos_[a])];
                b[size_t(apPos_[a])] = y + o * 0.5f;
                y = o - y;
                if (++apPos_[a] >= int(b.size())) apPos_[a] = 0;
            }
            acc_[i] += y * revWet_ * 0.9f;
        }
        revIdle_ = loud ? 0.f : revIdle_ + float(frames);
    }
    int outRate_ = SND_RATE, ch_ = 1;
    float master_ = 1.1f;
    std::vector<float> acc_;
    bool muted_ = false;
};

// Bank + Mixer + Zufall für Variante und Tonhöhe
struct SoundSystem {
    SoundBank bank;
    Mixer mixer;
    // ab 1.68: Lautstärke je Geräuschart (Optionen > Sound), 0..1
    enum Cat { SC_BLOCKS, SC_ANIMALS, SC_FIGHT, SC_AMBIENT, SC_ITEMS, SC_UI, SC_WEATHER /* ab 1.73 Regen, Sandsturm */, CATS };
    float cat[CATS] = {1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 0.7f};
    uint32_t rng = 20240607u;
    float rnd() { rng = rng * 1664525u + 1013904223u; return float(rng >> 8) / 16777216.f; }

    void play(SoundMat m, SoundKind k, float vol = 1.f) {
        int v = int(rnd() * SoundBank::VARIANTS) % SoundBank::VARIANTS;
        mixer.play(bank.mat[m][k][v], vol * cat[SC_BLOCKS], 0.93f + 0.14f * rnd());
    }
    void playRec(Rec r, float vol = 1.f) { mixer.play(bank.rec[r], vol * cat[r == REC_MOBHIT ? SC_FIGHT : SC_BLOCKS], 0.94f + 0.12f * rnd()); }
    // Tierstimme: kind 0 = zufälliger Ruf (einer von dreien), 1 = Tod
    void playSpell(int k, float vol) {  // ab 1.67
        if (k < 0 || k > 2 || vol <= 0.01f) return;
        mixer.play(bank.spell[k], vol * cat[SC_FIGHT], 0.97f + 0.06f * rnd());
    }
    void playAnimal(AnimalVoice v, int kind, float vol, float pitch = 1.f) {  // pitch ab 1.73 (tiefere Stimmen für Troll und Yeti)
        if (vol <= 0.01f) return;
        const int i = kind ? 3 : int(rnd() * 3.f) % 3;
        mixer.play(bank.animal[v][i], vol * cat[SC_ANIMALS], (0.96f + 0.08f * rnd()) * pitch);
    }
    uint32_t fxCount = 0;  // ab 2.35 so viele Töne der Oberfläche bisher (für die Vibration bei Knöpfen)
    void playFx(Fx f, float vol = 1.f) {
        ++fxCount;
        int v = int(rnd() * SoundBank::VARIANTS) % SoundBank::VARIANTS;
        mixer.play(bank.fx[f][v], vol * cat[f == FX_CLICK ? SC_UI : SC_ITEMS], 0.97f + 0.06f * rnd(), true);  // ab 1.77 ohne Hall
    }
};
