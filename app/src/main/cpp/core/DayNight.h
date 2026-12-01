#pragma once
// Tag-und-Nacht-Rhythmus: ab 1.67 16 Minuten Tag, 8 Minuten Nacht (zusammen 24 Minuten; bis 1.66 15 + 10 Minuten).
// Eine Spielstunde dauert eine Minute: Zeit 0 = Sonnenaufgang = 06:00, Sonnenuntergang 22:00.
// Reine Mathematik, ohne Grafik.
#include <algorithm>
#include <cmath>

namespace daynight {

constexpr float DAY_LEN = 960.f;                  // 16 Minuten Tag (06:00 bis 22:00)
constexpr float NIGHT_LEN = 480.f;                // 8 Minuten Nacht (22:00 bis 06:00)
constexpr float CYCLE = DAY_LEN + NIGHT_LEN;      // 24 Minuten
constexpr float FADE = 60.f;                      // Dämmerung: je 1 Minute nach Aufgang und vor Untergang
constexpr float PI = 3.14159265f;

inline float wrapTime(float t) {
    t = std::fmod(t, CYCLE);
    return t < 0.f ? t + CYCLE : t;
}
// ab 1.67: Uhrzeit (eine Spielstunde = 60 s, Zeit 0 = 06:00)
inline void clockOf(float t, int& hour, int& minute) {
    const float h = 6.f + wrapTime(t) / 60.f;
    const int total = int(std::floor(h * 60.f)) % (24 * 60);
    hour = total / 60; minute = total % 60;
}
inline float smooth01(float x) {
    x = std::min(1.f, std::max(0.f, x));
    return x * x * (3.f - 2.f * x);
}

// 0 = Nacht, 1 = voller Tag
inline float daylightAt(float t) {
    t = wrapTime(t);
    if (t >= DAY_LEN) return 0.f;
    return std::min(smooth01(t / FADE), smooth01((DAY_LEN - t) / FADE));
}

struct State {
    float sky[3];   // Himmelsfarbe am Horizont = Nebelfarbe
    float amb[3];   // Umgebungslicht, das das Himmelslicht der Welt färbt (Tag: 1,1,1)
    float dl;       // Tageslicht 0..1
    float night;    // 1 - dl
    // ab 1.55: Himmel mit Verlauf und Abend-/Morgenrot
    float zenith[3];  // Farbe oben
    float glow[3];    // Farbe des Leuchtens um die Sonne (Morgen- bzw. Abendrot)
    float glowAmt;    // Stärke 0..1 (nur in der Dämmerung)
};

// Sonnenwinkel (siehe unten) schon hier gebraucht
inline float sunAngle(float t);

// ab 1.55: Dämmerung nach der Höhe der Sonne über/unter dem Horizont (statt nur 1 Minute): kräftige Farben, solange sie
// tief steht. Morgens rosa-golden, abends rot-orange; der Himmel oben wird violett.
inline float twilightAt(float t) {
    const float e = std::sin(sunAngle(t)), w = 0.30f;  // Sonnenhöhe; etwa +-17 Grad um den Horizont
    return std::exp(-(e / w) * (e / w));
}

inline State state(float t) {
    State s{};
    s.dl = daylightAt(t);
    s.night = 1.f - s.dl;
    const float tw = twilightAt(t);
    const bool morning = std::cos(sunAngle(t)) > 0.f;  // Sonne im Osten
    static const float horDay[3] = {0.60f, 0.82f, 0.95f}, horNight[3] = {0.020f, 0.030f, 0.090f};
    static const float zenDay[3] = {0.28f, 0.52f, 0.90f}, zenNight[3] = {0.008f, 0.012f, 0.050f};
    static const float horDawn[3] = {1.00f, 0.62f, 0.48f}, horDusk[3] = {1.00f, 0.44f, 0.20f};   // Horizont morgens / abends
    static const float glowDawn[3] = {1.00f, 0.58f, 0.32f}, glowDusk[3] = {1.00f, 0.32f, 0.08f}; // Leuchten um die Sonne
    static const float zenTw[3] = {0.24f, 0.20f, 0.44f};                                        // violetter Himmel oben
    static const float ambNight[3] = {0.07f, 0.09f, 0.20f}, ambDawn[3] = {1.00f, 0.80f, 0.70f}, ambDusk[3] = {1.00f, 0.66f, 0.46f};  // ab 1.56: nur noch für den Himmelsanteil über dem Grundlicht (nachts draußen = Grundlicht + etwas Mondlicht)
    const float* hT = morning ? horDawn : horDusk;
    const float* gT = morning ? glowDawn : glowDusk;
    const float* aT = morning ? ambDawn : ambDusk;
    // In der tiefen Nacht (Sonne weit unter dem Horizont) verblassen die Farben mit der Helligkeit des Himmels
    const float colorK = tw * (0.35f + 0.65f * std::max(s.dl, std::min(1.f, tw)));
    for (int i = 0; i < 3; ++i) {
        const float hor = horNight[i] + (horDay[i] - horNight[i]) * s.dl;
        const float zen = zenNight[i] + (zenDay[i] - zenNight[i]) * s.dl;
        // Farbe der Dämmerung, etwas abgedunkelt, wenn die Sonne schon unter dem Horizont ist
        const float twBright = 0.25f + 0.75f * s.dl;
        const float k = std::min(1.f, colorK * 1.5f);
        s.sky[i] = hor + (hT[i] * twBright - hor) * k * 0.90f;
        s.zenith[i] = zen + (zenTw[i] * twBright - zen) * k * 0.60f;
        s.glow[i] = gT[i];
        const float amb = ambNight[i] + (1.f - ambNight[i]) * s.dl;
        s.amb[i] = amb * (1.f + (aT[i] - 1.f) * tw * s.dl);
    }
    s.glowAmt = colorK;
    return s;
}

// Winkel der Sonne: am Tag von 0 (Osten) über Mittag bis Pi (Westen); in der Nacht läuft sie unter dem Horizont weiter (Pi..2 Pi).
// Der Mond steht ihr gegenüber: Er geht beim Sonnenuntergang auf und beim Sonnenaufgang unter.
inline float sunAngle(float t) {
    t = wrapTime(t);
    return t < DAY_LEN ? PI * t / DAY_LEN : PI + PI * (t - DAY_LEN) / NIGHT_LEN;
}
inline void sunDir(float t, float out[3]) {
    // ab 1.46 genau über den Spieler hinweg (vorher seitlich versetzt, z = 0,25): Ost -> Zenit -> West
    const float a = sunAngle(t), x = std::cos(a), y = std::sin(a), z = 0.f, l = std::sqrt(x * x + y * y + z * z);
    out[0] = x / l; out[1] = y / l; out[2] = z / l;
}
inline void moonDir(float t, float out[3]) {
    sunDir(t, out);
    out[0] = -out[0]; out[1] = -out[1]; out[2] = -out[2];
}

}  // namespace daynight
