#pragma once
// ab 2.23 Tänze: alberne Tanzeinlagen der Spielfigur. Gewählt wird im Inventar (Knopf mit der tanzenden Figur) oder mit dem
// Steuerkreuz nach unten; die Kamera fährt dabei aus der Figur heraus und kreist langsam um sie, bis man sich wieder bewegt.
// Diese Datei beschreibt nur die Bewegungen: zu einem Tanz und einer Zeit (Sekunden seit Beginn) die Haltung der Figur
// (PlayerPose in Player.h). Alles sind einfache Schwingungen, es gibt keine gespeicherten Abläufe.
// Ein neuer Tanz: COUNT erhöhen, Namen eintragen (und in Lang.h übersetzen), in pose() einen Fall ergänzen.
#include "PlayerModel.h"
#include <algorithm>
#include <cmath>

namespace dance {

constexpr int COUNT = 8;
inline const char* name(int i) {
    static const char* N[COUNT] = {"HAMPELMANN", "SCHEIBENWISCHER", "ROBOTER", "FLATTERHUHN", "PROPELLER", "WURM", "DISCOFINGER", "ZAPPELPHILIPP"};
    return N[((i % COUNT) + COUNT) % COUNT];
}

constexpr float PI = 3.14159265f, TAU = 6.2831853f;
inline float ease(float x) { x = std::min(1.f, std::max(0.f, x)); return x * x * (3.f - 2.f * x); }

inline PlayerPose pose(int id, float t) {
    PlayerPose p;
    switch (((id % COUNT) + COUNT) % COUNT) {
    case 0: {  // Hampelmann: Arme über den Kopf und Beine auseinander, wieder zusammen, bei jedem Wechsel ein Hüpfer
        const float u = t / 0.56f, a = 0.5f - 0.5f * std::cos(TAU * u);  // 0 = zu, 1 = auf
        p.armR[1] = p.armL[1] = 0.12f + 2.75f * a;
        p.legR[1] = p.legL[1] = 0.42f * a;
        p.hop = 0.20f * std::sin(PI * (u * 2.f - std::floor(u * 2.f)));
        p.headPitch = 0.18f * a;
        break;
    }
    case 1: {  // Scheibenwischer: beide Arme gestreckt von einer Seite zur anderen, die Hüfte hält dagegen
        const float w = TAU * t / 0.62f, s = std::sin(w);
        p.armR[1] = 0.95f * s; p.armL[1] = -0.95f * s;
        p.armR[0] = p.armL[0] = 0.45f * std::sin(w * 0.5f + 0.9f);  // mal vor, mal hinter dem Körper vorbei
        p.sway = -0.24f * s; p.tilt = 0.05f * s;
        p.hop = 0.05f * std::fabs(std::cos(w));
        p.headRoll = 0.22f * s; p.headYaw = 0.25f * std::sin(w * 0.5f);
        p.legR[1] = 0.10f + 0.10f * std::max(0.f, s); p.legL[1] = 0.10f + 0.10f * std::max(0.f, -s);
        break;
    }
    case 2: {  // Roboter: ruckt von einer steifen Haltung in die nächste und bleibt kurz stehen
        struct K { float ar0, ar1, al0, al1, hy, tw, bd; };
        static const K KEY[8] = {
            {1.57f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f},      {1.57f, 0.f, 0.f, 1.57f, 0.8f, 0.f, 0.f},
            {0.f, 1.57f, 0.f, 1.57f, 0.f, 0.5f, 0.f},   {0.f, 1.57f, 1.57f, 0.f, -0.8f, 0.5f, 0.f},
            {3.0f, 0.f, 1.57f, 0.f, 0.f, 0.f, 0.f},     {3.0f, 0.f, 3.0f, 0.f, 0.f, -0.5f, 0.25f},
            {1.57f, 0.f, 3.0f, 0.f, 0.8f, -0.5f, 0.25f}, {0.f, 0.f, 0.f, 0.f, -0.8f, 0.f, 0.f}};
        const float u = t / 0.42f, fl = std::floor(u);
        const int k = int(fl) & 7, k0 = (k + 7) & 7;
        const float f = ease((u - fl) / 0.28f);
        auto mixK = [&](float K::*m) { return KEY[k0].*m + (KEY[k].*m - KEY[k0].*m) * f; };
        p.armR[0] = mixK(&K::ar0); p.armR[1] = mixK(&K::ar1); p.armL[0] = mixK(&K::al0); p.armL[1] = mixK(&K::al1);
        p.headYaw = mixK(&K::hy); p.twist = mixK(&K::tw); p.bend = mixK(&K::bd);
        p.hop = 0.03f * (1.f - f);
        break;
    }
    case 3: {  // Flatterhuhn: vorgebeugt, die Arme flattern als Flügel, die Füße scharren, der Kopf pickt
        const float w = TAU * t * 2.4f, s = std::sin(w);
        p.bend = 0.30f;
        p.headPitch = 0.10f - 0.45f * std::max(0.f, s);
        p.armR[1] = p.armL[1] = 0.85f + 0.55f * std::sin(TAU * t * 6.5f);
        p.armR[0] = p.armL[0] = -0.35f;
        p.legR[0] = 0.55f * std::max(0.f, s); p.legL[0] = 0.55f * std::max(0.f, -s);
        p.hop = 0.05f * std::fabs(s);
        p.turn = 0.30f * std::sin(TAU * t * 0.6f);
        break;
    }
    case 4: {  // Propeller: Arme waagerecht, ein Bein ab, und dann im Kreis
        p.turn = TAU * 1.15f * t;
        p.armR[1] = p.armL[1] = 1.57f + 0.25f * std::sin(TAU * t * 2.3f);
        p.legR[1] = 0.55f; p.tilt = 0.10f;
        p.hop = 0.06f + 0.05f * std::sin(TAU * t * 2.3f);
        p.headPitch = 0.35f;
        break;
    }
    case 5: {  // Wurm: bäuchlings am Boden, Brust und Beine heben sich abwechselnd
        const float w = TAU * t * 1.5f;
        p.pitch = 1.42f;
        p.hop = 0.16f + 0.10f * std::fabs(std::sin(w));
        p.bend = -0.45f * (0.5f + 0.5f * std::sin(w));
        p.legR[0] = p.legL[0] = -0.55f * (0.5f + 0.5f * std::sin(w - 1.6f));
        p.armR[0] = p.armL[0] = 2.75f + 0.3f * std::sin(w);
        p.headPitch = 0.5f + 0.3f * std::sin(w);
        break;
    }
    case 6: {  // Discofinger: der rechte Arm zeigt nach oben rechts, dann quer nach unten links, die Hüfte schwingt mit
        const float w = TAU * t, s = std::sin(w), up = 0.5f + 0.5f * s;
        p.armR[1] = 2.35f * up - 0.75f * (1.f - up);
        p.armR[0] = 0.25f + 0.9f * (1.f - up);
        p.armL[1] = 0.55f; p.armL[0] = -0.25f;
        p.sway = 0.20f * s; p.twist = -0.30f * s;
        p.headYaw = -0.45f * s; p.headPitch = 0.25f * up - 0.2f * (1.f - up);
        p.hop = 0.05f * std::fabs(std::cos(w));
        p.legL[1] = 0.18f; p.legR[1] = 0.10f + 0.12f * up;
        break;
    }
    default: {  // Zappelphilipp: alles wackelt durcheinander, jedes Glied in seinem eigenen Takt
        p.armR[0] = 1.2f * std::sin(t * 9.1f); p.armR[1] = 1.3f + 1.1f * std::sin(t * 7.3f + 1.f);
        p.armL[0] = 1.2f * std::sin(t * 8.3f + 2.f); p.armL[1] = 1.3f + 1.1f * std::sin(t * 6.7f + 4.f);
        p.legR[0] = 0.7f * std::max(0.f, std::sin(t * 10.3f)); p.legL[0] = 0.7f * std::max(0.f, std::sin(t * 10.3f + PI));
        p.headYaw = 0.6f * std::sin(t * 5.9f); p.headRoll = 0.35f * std::sin(t * 11.f); p.headPitch = 0.3f * std::sin(t * 4.7f);
        p.sway = 0.25f * std::sin(t * 6.1f); p.twist = 0.4f * std::sin(t * 3.7f);
        p.hop = 0.10f * std::fabs(std::sin(t * 10.3f)); p.turn = 0.5f * std::sin(t * 1.9f);
        break;
    }
    }
    return p;
}

}  // namespace dance
