#pragma once
// Spielermodell (ab 1.61) nach der Texturvorlage: Kopf 8x8x8, Rumpf 8x12x4, schmale Arme 3x12x4, Beine 4x12x4 Pixel,
// 0,9 Blöcke je 16 Pixel (zusammen 1,8 Blöcke hoch wie der Spieler). Vorn = -Z (wie bei den Tieren), rechts = +X.
// Kacheln: TILE_PL0 + Teil * 6 + Seite (Teile 0 Kopf, 1 Rumpf, 2 rechter Arm, 3 linker Arm, 4 rechtes Bein, 5 linkes Bein;
// Seiten in der Reihenfolge von MobPart). Die Pixel liegen 1:1 oben links in der Kachel (feste Pixeldichte beim Zeichnen).
// - playerMesh: ganze Figur (Außenperspektive), playerHeldItem: Gegenstand in ihrer rechten Hand
// - firstPersonTool: rechter Arm mit Werkzeug in der Ich-Sicht (dasselbe Modell, Schlag nach vorn)
// - firstPersonArm: rechter Arm allein bzw. unter Blöcken und Gegenständen (Ich-Sicht)
#include "Mobs.h"
#include <cmath>
#include <utility>
#include <vector>

constexpr float PL_PX = 0.9f / 16.f;  // Blöcke je Modellpixel
constexpr float PL_SHOULDER_X = 5.5f, PL_SHOULDER_Y = 22.f;  // Schultergelenk des rechten Arms (Modellpixel)

// ab 2.03: erste Kachel der Haut (eigene: TILE_PL0; Mitspieler im Mehrspieler: eigene Plätze im Atlas)
inline int& playerTileBase() { static int b = TILE_PL0; return b; }
inline MobPart playerPart(int part, float x0, float y0, float z0, float x1, float y1, float z1, float px, float py, float pz, int axis, float ang) {
    const float S = PL_PX;
    const int b = playerTileBase() + part * 6;
    MobPart p{Box{x0 * S, y0 * S, z0 * S, x1 * S, y1 * S, z1 * S}, {b, b + 1, b + 2, b + 3, b + 4, b + 5}, px * S, py * S, pz * S, axis, ang};
    p.texel = 1.f / S;  // ein Modellpixel = ein Kachelpixel
    p.anchor = 0;
    return p;
}

// Winkel des rechten Arms (um die Schulter, positiv = nach vorn): Gehen, Schlag; hält er etwas, ist er leicht nach vorn gehoben
inline float playerRightArmAngle(float walk, float walkAmt, float swing, bool holding) {
    const float sw = std::sin(walk) * 0.75f * walkAmt;
    const float hit = swing > 0.f && swing < 1.f ? std::sin(swing * 3.14159265f) : 0.f;
    return sw * 0.8f * (holding ? 0.5f : 1.f) + hit * 1.3f + (holding ? 0.35f : 0.f);
}

// ab 2.23 Tänze: Haltung der ganzen Figur (Winkel im Bogenmaß, 0 = steht aufrecht, Arme hängen). Sie ersetzt beim Tanzen
// Laufschwung, Schlag und Kopfnicken. Was die Tänze daraus machen, steht in Dance.h.
struct PlayerPose {
    float hop = 0.f;                    // ganze Figur angehoben (Blöcke)
    float turn = 0.f;                   // ganze Figur um die Hochachse gedreht (zusätzlich zur Blickrichtung, positiv = nach links)
    float tilt = 0.f, pitch = 0.f;      // ganze Figur um die Füße gekippt: nach rechts, nach vorn
    float sway = 0.f, bend = 0.f;       // Oberkörper (Rumpf, Arme, Kopf) in der Hüfte geneigt: nach rechts, nach vorn
    float twist = 0.f;                  // Oberkörper um die Hochachse verdreht (positiv = nach links)
    float headYaw = 0.f, headPitch = 0.f, headRoll = 0.f;  // Kopf: nach links gedreht, nach oben genickt, nach rechts geneigt
    float armR[2] = {0.f, 0.f}, armL[2] = {0.f, 0.f};      // Arme: [0] nach vorn gehoben, [1] zur Seite abgespreizt (3,14 = ganz oben)
    float legR[2] = {0.f, 0.f}, legL[2] = {0.f, 0.f};      // Beine: [0] nach vorn geschwungen, [1] zur Seite gespreizt
};
inline void playerPoseScale(PlayerPose& q, float w) {  // weich in die Haltung hinein (w 0..1)
    q.hop *= w; q.turn *= w; q.tilt *= w; q.pitch *= w; q.sway *= w; q.bend *= w; q.twist *= w;
    q.headYaw *= w; q.headPitch *= w; q.headRoll *= w;
    for (int i = 0; i < 2; ++i) { q.armR[i] *= w; q.armL[i] *= w; q.legR[i] *= w; q.legL[i] *= w; }
}
// Lage der Körperteile zu einer Haltung: je Teil eine 3x4-Matrix im Modell (Blöcke; Füße im Ursprung, vorn = -Z, rechts = +X).
// Drehsinn wie in mobAddPart: Was am Gelenk nach unten hängt (Arme, Beine), schwingt bei positivem Winkel um X nach vorn; was
// über dem Gelenk steht (Körper über den Füßen, Kopf über dem Hals), kippt dabei nach hinten.
struct PlayerAff { float m[12]; };
inline PlayerAff plAffMul(const PlayerAff& a, const PlayerAff& b) {  // erst b, dann a
    PlayerAff r;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) r.m[i * 4 + j] = a.m[i * 4] * b.m[j] + a.m[i * 4 + 1] * b.m[4 + j] + a.m[i * 4 + 2] * b.m[8 + j];
        r.m[i * 4 + 3] = a.m[i * 4] * b.m[3] + a.m[i * 4 + 1] * b.m[7] + a.m[i * 4 + 2] * b.m[11] + a.m[i * 4 + 3];
    }
    return r;
}
inline PlayerAff plAffRot(int axis, float ang, float px, float py, float pz) {  // Drehung um die Achse (0 X, 1 Y, 2 Z) durch den Punkt
    const float c = std::cos(ang), s = std::sin(ang);
    PlayerAff r{{1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f}};
    if (axis == 0) { r.m[5] = c; r.m[6] = -s; r.m[9] = s; r.m[10] = c; }
    else if (axis == 1) { r.m[0] = c; r.m[2] = s; r.m[8] = -s; r.m[10] = c; }
    else { r.m[0] = c; r.m[1] = -s; r.m[4] = s; r.m[5] = c; }
    r.m[3] = px - (r.m[0] * px + r.m[1] * py + r.m[2] * pz);
    r.m[7] = py - (r.m[4] * px + r.m[5] * py + r.m[6] * pz);
    r.m[11] = pz - (r.m[8] * px + r.m[9] * py + r.m[10] * pz);
    return r;
}
struct PlayerRig { PlayerAff root, upper, head, armR, armL, legR, legL; };
inline PlayerRig playerRig(const PlayerPose& q) {
    const float S = PL_PX, sx = PL_SHOULDER_X * S, sy = PL_SHOULDER_Y * S, hy = 12.f * S, ny = 24.f * S, lx = 2.f * S;
    PlayerRig g;
    g.root = plAffRot(1, q.turn, 0.f, 0.f, 0.f);
    g.root.m[7] += q.hop;
    g.root = plAffMul(g.root, plAffMul(plAffRot(2, -q.tilt, 0.f, 0.f, 0.f), plAffRot(0, -q.pitch, 0.f, 0.f, 0.f)));
    g.upper = plAffMul(g.root, plAffMul(plAffRot(1, q.twist, 0.f, hy, 0.f), plAffMul(plAffRot(2, -q.sway, 0.f, hy, 0.f), plAffRot(0, -q.bend, 0.f, hy, 0.f))));
    g.head = plAffMul(g.upper, plAffMul(plAffRot(1, q.headYaw, 0.f, ny, 0.f), plAffMul(plAffRot(0, q.headPitch, 0.f, ny, 0.f), plAffRot(2, -q.headRoll, 0.f, ny, 0.f))));
    g.armR = plAffMul(g.upper, plAffMul(plAffRot(0, q.armR[0], sx, sy, 0.f), plAffRot(2, q.armR[1], sx, sy, 0.f)));
    g.armL = plAffMul(g.upper, plAffMul(plAffRot(0, q.armL[0], -sx, sy, 0.f), plAffRot(2, -q.armL[1], -sx, sy, 0.f)));
    g.legR = plAffMul(g.root, plAffMul(plAffRot(0, q.legR[0], lx, hy, 0.f), plAffRot(2, q.legR[1], lx, hy, 0.f)));
    g.legL = plAffMul(g.root, plAffMul(plAffRot(0, q.legL[0], -lx, hy, 0.f), plAffRot(2, -q.legL[1], -lx, hy, 0.f)));
    return g;
}

// walk: Laufphase (Bogenmaß), walkAmt 0..1 (Stärke des Beinschwungs), swing 0..1 Schlag des rechten Arms (1 = Ruhe)
// pose (ab 2.23): beim Tanzen die Haltung; dann gelten walk, swing und headPitch nicht
inline void playerMesh(float x, float y, float z, float yaw, float headPitch, float walk, float walkAmt, float swing, float light,
                       std::vector<Vertex>& V, float torch = 0.f, bool holding = false, const PlayerPose* pose = nullptr) {
    Mob m;
    m.x = x; m.y = y; m.z = z; m.yaw = yaw;
    auto add = [&](const MobPart& p) { mobAddPart(V, p, m, 1.f, 0.f, light, torch); };
    if (pose) {
        const PlayerRig g = playerRig(*pose);
        auto at = [&](MobPart p, const PlayerAff& a) { p.mat = a.m; add(p); };
        at(playerPart(4, 0.f, 0.f, -2.f, 4.f, 12.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), g.legR);
        at(playerPart(5, -4.f, 0.f, -2.f, 0.f, 12.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), g.legL);
        at(playerPart(1, -4.f, 12.f, -2.f, 4.f, 24.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), g.upper);
        at(playerPart(2, 4.f, 12.f, -2.f, 7.f, 24.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), g.armR);
        at(playerPart(3, -7.f, 12.f, -2.f, -4.f, 24.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), g.armL);
        at(playerPart(0, -4.f, 24.f, -4.f, 4.f, 32.f, 4.f, 0.f, 0.f, 0.f, -1, 0.f), g.head);
        return;
    }
    const float sw = std::sin(walk) * 0.75f * walkAmt;
    add(playerPart(4, 0.f, 0.f, -2.f, 4.f, 12.f, 2.f, 2.f, 12.f, 0.f, 0, -sw));    // rechtes Bein
    add(playerPart(5, -4.f, 0.f, -2.f, 0.f, 12.f, 2.f, -2.f, 12.f, 0.f, 0, sw));   // linkes Bein
    add(playerPart(1, -4.f, 12.f, -2.f, 4.f, 24.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f));  // Rumpf
    add(playerPart(2, 4.f, 12.f, -2.f, 7.f, 24.f, 2.f, PL_SHOULDER_X, PL_SHOULDER_Y, 0.f, 0, playerRightArmAngle(walk, walkAmt, swing, holding)));
    add(playerPart(3, -7.f, 12.f, -2.f, -4.f, 24.f, 2.f, -PL_SHOULDER_X, PL_SHOULDER_Y, 0.f, 0, -sw * 0.8f));
    add(playerPart(0, -4.f, 24.f, -4.f, 4.f, 32.f, 4.f, 0.f, 24.f, 0.f, 0, headPitch));  // Kopf nickt mit dem Blick
}

// ab 1.67: getragene Rüstung über der Figur (etwas größere Quader in den Farben des Materials). tiles: Helm, Brustpanzer, Hose,
// Stiefel (Kachel des Rüstungsstoffs oder -1 = nichts an). Gleiche Gelenke und Winkel wie playerMesh.
inline MobPart armorPart(int tile, float x0, float y0, float z0, float x1, float y1, float z1, float px, float py, float pz, int axis, float ang) {
    const float S = PL_PX;
    MobPart p{Box{x0 * S, y0 * S, z0 * S, x1 * S, y1 * S, z1 * S}, {tile, tile, tile, tile, tile, tile}, px * S, py * S, pz * S, axis, ang};
    p.texel = 1.f / S;
    p.anchor = 0;
    return p;
}
inline void playerArmorMesh(const int tiles[4], float x, float y, float z, float yaw, float headPitch, float walk, float walkAmt, float swing,
                            float light, std::vector<Vertex>& V, float torch = 0.f, bool holding = false, const PlayerPose* pose = nullptr) {
    Mob m;
    m.x = x; m.y = y; m.z = z; m.yaw = yaw;
    auto add = [&](const MobPart& p) { mobAddPart(V, p, m, 1.f, 0.f, light, torch); };
    const float sw = std::sin(walk) * 0.75f * walkAmt, e = 0.55f, f = 0.85f;
    const float arm = playerRightArmAngle(walk, walkAmt, swing, holding);
    if (pose) {  // ab 2.23 beim Tanzen: dieselben Teile, jedes mit der Lage seines Körperteils
        const PlayerRig g = playerRig(*pose);
        auto at = [&](int tile, float x0, float y0, float z0, float x1, float y1, float z1, const PlayerAff& a) {
            MobPart p = armorPart(tile, x0, y0, z0, x1, y1, z1, 0.f, 0.f, 0.f, -1, 0.f);
            p.mat = a.m;
            add(p);
        };
        if (tiles[0] >= 0) {
            at(tiles[0], -4.f - e, 29.5f, -4.f - e, 4.f + e, 32.f + e, 4.f + e, g.head);
            at(tiles[0], -4.f - e, 24.5f, 1.5f, 4.f + e, 29.5f, 4.f + e, g.head);
            at(tiles[0], 4.f - e * 0.2f, 25.5f, -4.f - e, 4.f + e, 29.5f, 1.5f, g.head);
            at(tiles[0], -4.f - e, 25.5f, -4.f - e, -4.f + e * 0.2f, 29.5f, 1.5f, g.head);
        }
        if (tiles[1] >= 0) {
            at(tiles[1], -4.f - e, 12.f, -2.f - e, 4.f + e, 24.f + e, 2.f + e, g.upper);
            at(tiles[1], 4.f - e * 0.2f, 18.f, -2.f - e, 7.f + e, 24.f + e, 2.f + e, g.armR);
            at(tiles[1], -7.f - e, 18.f, -2.f - e, -4.f + e * 0.2f, 24.f + e, 2.f + e, g.armL);
        }
        if (tiles[2] >= 0) {
            at(tiles[2], -4.f - e, 10.f, -2.f - e, 4.f + e, 13.f, 2.f + e, g.upper);
            at(tiles[2], 0.f - e * 0.3f, 4.f, -2.f - e, 4.f + e, 12.f, 2.f + e, g.legR);
            at(tiles[2], -4.f - e, 4.f, -2.f - e, 0.f + e * 0.3f, 12.f, 2.f + e, g.legL);
        }
        if (tiles[3] >= 0) {
            at(tiles[3], 0.f - e * 0.3f, -0.3f, -2.f - f, 4.f + f, 4.f, 2.f + f, g.legR);
            at(tiles[3], -4.f - f, -0.3f, -2.f - f, 0.f + e * 0.3f, 4.f, 2.f + f, g.legL);
        }
        return;
    }
    if (tiles[0] >= 0) {  // Helm: Kappe, Hinterkopf und Seiten (das Gesicht bleibt frei)
        add(armorPart(tiles[0], -4.f - e, 29.5f, -4.f - e, 4.f + e, 32.f + e, 4.f + e, 0.f, 24.f, 0.f, 0, headPitch));
        add(armorPart(tiles[0], -4.f - e, 24.5f, 1.5f, 4.f + e, 29.5f, 4.f + e, 0.f, 24.f, 0.f, 0, headPitch));
        add(armorPart(tiles[0], 4.f - e * 0.2f, 25.5f, -4.f - e, 4.f + e, 29.5f, 1.5f, 0.f, 24.f, 0.f, 0, headPitch));
        add(armorPart(tiles[0], -4.f - e, 25.5f, -4.f - e, -4.f + e * 0.2f, 29.5f, 1.5f, 0.f, 24.f, 0.f, 0, headPitch));
    }
    if (tiles[1] >= 0) {  // Brustpanzer mit Schulterstücken
        add(armorPart(tiles[1], -4.f - e, 12.f, -2.f - e, 4.f + e, 24.f + e, 2.f + e, 0.f, 0.f, 0.f, -1, 0.f));
        add(armorPart(tiles[1], 4.f - e * 0.2f, 18.f, -2.f - e, 7.f + e, 24.f + e, 2.f + e, PL_SHOULDER_X, PL_SHOULDER_Y, 0.f, 0, arm));
        add(armorPart(tiles[1], -7.f - e, 18.f, -2.f - e, -4.f + e * 0.2f, 24.f + e, 2.f + e, -PL_SHOULDER_X, PL_SHOULDER_Y, 0.f, 0, -sw * 0.8f));
    }
    if (tiles[2] >= 0) {  // Hose: Gürtel und Beine bis über die Stiefel
        add(armorPart(tiles[2], -4.f - e, 10.f, -2.f - e, 4.f + e, 13.f, 2.f + e, 0.f, 0.f, 0.f, -1, 0.f));
        add(armorPart(tiles[2], 0.f - e * 0.3f, 4.f, -2.f - e, 4.f + e, 12.f, 2.f + e, 2.f, 12.f, 0.f, 0, -sw));
        add(armorPart(tiles[2], -4.f - e, 4.f, -2.f - e, 0.f + e * 0.3f, 12.f, 2.f + e, -2.f, 12.f, 0.f, 0, sw));
    }
    if (tiles[3] >= 0) {  // Stiefel
        add(armorPart(tiles[3], 0.f - e * 0.3f, -0.3f, -2.f - f, 4.f + f, 4.f, 2.f + f, 2.f, 12.f, 0.f, 0, -sw));
        add(armorPart(tiles[3], -4.f - f, -0.3f, -2.f - f, 0.f + e * 0.3f, 4.f, 2.f + f, -2.f, 12.f, 0.f, 0, sw));
    }
}

// Gegenstand in der rechten Hand, relativ zum Schultergelenk bei herabhängendem Arm (Blöcke). kind: 0 Werkzeug (Griff in der
// Faust, zeigt nach vorn und leicht nach oben), 1 Block (klein vor der Faust), 2 sonstiger Gegenstand (aufrecht in der Faust)
// kind 3 (ab 1.61): Steinschleuder: Griff unten in der Mitte des Bildes, Stiel senkrecht im Bild (sonst wie ein Werkzeug)
inline void heldItemLocal(const std::vector<Vertex>& item, int kind, std::vector<Vertex>& out, float itemScale = 1.f) {
    const float S = PL_PX, D = 3.14159265f / 180.f;
    const float hx = 0.f, hy = (12.6f - PL_SHOULDER_Y) * S, hz = -0.6f * S;  // Faust
    const float phi = 10.f * D, a1 = phi - 45.f * D, b1 = phi + 45.f * D;
    const float ax[3] = {0.f, std::sin(a1), -std::cos(a1)}, bx[3] = {0.f, std::sin(b1), -std::cos(b1)};
    const float cb = std::cos(0.5f), sb = std::sin(0.5f);
    for (const Vertex& v : item) {
        Vertex o = v;
        if (kind == 1) {
            const float qx = (v.x - 0.5f) * 0.3f, qy = (v.y - 0.5f) * 0.3f, qz = (v.z - 0.5f) * 0.3f;
            o.x = hx + qx * cb + qz * sb; o.y = hy - 0.12f + qy; o.z = hz - 0.13f - qx * sb + qz * cb;
        } else if (kind == 5) {  // ab 1.80 Gießkanne: Henkel in der Faust, aufrecht, Ausguss nach vorn (von der Seite zu sehen)
            const float sc = 0.50f * itemScale, qx = (v.x - 0.92f) * sc, qy = (v.y - 0.47f) * sc, qz = v.z * sc;
            o.x = hx + qz; o.y = hy + qy; o.z = hz + qx;
        } else if (kind == 3) {
            const float sc = 0.62f * itemScale, qx = (v.x - 0.5f) * sc, qy = (v.y - 0.04f) * sc, qz = v.z * sc;
            const float ty = std::sin(phi), tz = -std::cos(phi);  // Stielrichtung wie die Diagonale eines Werkzeugs
            o.x = hx + qz; o.y = hy + ty * qy - tz * qx; o.z = hz + tz * qy + ty * qx;
        } else {
            const float gx = kind == 0 ? 0.12f : 0.5f, gy = kind == 0 ? 0.12f : 0.10f, sc = (kind == 0 ? 0.62f : 0.55f) * itemScale;
            const float qx = (v.x - gx) * sc, qy = (v.y - gy) * sc, qz = v.z * sc;
            o.x = hx + qz; o.y = hy + ax[1] * qx + bx[1] * qy; o.z = hz + ax[2] * qx + bx[2] * qy;
        }
        out.push_back(o);
    }
}

inline void playerHeldItem(const std::vector<Vertex>& item, int kind, float x, float y, float z, float yaw, float walk, float walkAmt,
                           float swing, float light, float torch, std::vector<Vertex>& V) {
    const float S = PL_PX;
    const float arm = playerRightArmAngle(walk, walkAmt, swing, true), ca = std::cos(arm), sa = std::sin(arm);
    const float cy = std::cos(-yaw), sy = std::sin(-yaw);
    static std::vector<Vertex> L;
    L.clear();
    heldItemLocal(item, kind, L);
    for (Vertex o : L) {
        const float py = o.y * ca - o.z * sa + PL_SHOULDER_Y * S, pz = o.y * sa + o.z * ca, px = o.x + PL_SHOULDER_X * S;
        o.x = x + px * cy + pz * sy; o.z = z - px * sy + pz * cy; o.y = y + py;
        o.shade *= light; o.torch = torch; o.sky = light;
        V.push_back(o);
    }
}

// Ich-Sicht mit Werkzeug (ab 1.61, wie in der Außenperspektive): der rechte Arm der Figur kommt von rechts unten ins Bild, die
// Faust hält das Werkzeug am Griff, die Klinge bzw. der Kopf zeigt nach vorn oben. Ein Schlag holt kurz nach oben aus und
// schlägt dann nach vorn unten durch (um die Schulter), mit einer leichten Drehung zur Bildmitte.
// Ausgabe in Kamerakoordinaten (x rechts, y oben, Blick nach -Z). p: Fortschritt des Schlags 0..1 (1 = Ruhe), aspect = W / H.
#ifndef FP_YAW
#define FP_YAW 0.35f    // Drehung des ganzen Arms zur Bildmitte
#define FP_ROLL -0.25f  // Werkzeug um die Armachse geneigt
#define FP_LIFT 1.10f   // Arm in Ruhe: so weit nach vorn gehoben (1,57 = waagerecht)
#define FP_SX 0.42f     // Schulter: rechts (Anteil der halben Bildbreite), unten, vorn
#define FP_SY -0.30f
#define FP_SZ -0.36f
#define FP_SCALE 0.55f  // Größe von Arm und Werkzeug in der Ich-Sicht
#define FP_TWIST 0.0f   // Werkzeug um seinen Stiel gedreht, damit man seine Fläche sieht
#define FP_SWAP 1
#define FP_ITEMSCALE 1.12f  // Gegenstände in der Ich-Sicht etwas größer
#define FP_TILT 0.0f    // Werkzeug in der Faust nach vorn gekippt (0 = Griff im rechten Winkel zum Arm, wie in der Hand gehalten)
#endif
// mirror: Bild am Stiel spiegeln (Kopf bzw. Klinge nach vorn); die Angel nicht, sonst hängt die Schnur nach oben
inline void firstPersonTool(const std::vector<Vertex>& item, int kind, float p, float bob, float aspect, float light, std::vector<Vertex>& V, bool mirror = true) {
    const float PI = 3.14159265f;
    static std::vector<Vertex> L;
    L.clear();
    {   // Arm (Schulter im Ursprung, hängend)
        Mob m;
        mobAddPart(L, playerPart(2, -1.5f, -10.f, -2.f, 1.5f, 2.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), m, 1.f, 0.f, 1.f, 0.f);
    }
    {   // Werkzeug um die Armachse (y) rollen, damit seine Fläche zur Kamera zeigt
        const size_t n0 = L.size();
        // erst um den Stiel (Bilddiagonale durch den Griff) drehen
        static std::vector<Vertex> T;
        T = item;
        const float k = 0.70710678f, ct = std::cos(FP_TWIST), st = std::sin(FP_TWIST);
        for (Vertex& v : T) {
            if (kind == 3) continue;  // Steinschleuder: Bild bleibt wie es ist
            if (FP_SWAP && mirror) std::swap(v.x, v.y);  // am Stiel gespiegelt: Kopf bzw. Klinge zeigen nach vorn
            const float x = v.x - 0.12f, y = v.y - 0.12f, z = v.z;
            const float d = (x + y) * k;                                   // Anteil längs des Stiels
            const float ox = x - d * k, oy = y - d * k, oz = z;            // senkrecht dazu
            const float cx = k * oz - 0.f, cy = -k * oz, cz = k * oy - k * ox;  // Achse x Rest
            v.x = d * k + ox * ct + cx * st + 0.12f; v.y = d * k + oy * ct + cy * st + 0.12f; v.z = oz * ct + cz * st;
        }
        heldItemLocal(T, kind, L, FP_ITEMSCALE);
        // in der Faust nach vorn kippen (um die Querachse durch die Faust), dann um die Armachse rollen
        const float S = PL_PX, fy = (12.6f - PL_SHOULDER_Y) * S, fz = -0.6f * S;
        const float ck = std::cos(-FP_TILT), sk = std::sin(-FP_TILT), cr = std::cos(FP_ROLL), sr = std::sin(FP_ROLL);
        for (size_t i = n0; i < L.size(); ++i) {
            const float y = L[i].y - fy, z = L[i].z - fz;
            L[i].y = y * ck - z * sk + fy; L[i].z = y * sk + z * ck + fz;
            const float x = L[i].x, zz = L[i].z;
            L[i].x = x * cr + zz * sr; L[i].z = -x * sr + zz * cr;
        }
    }
    // Schlag: erst ausholen (Arm höher), dann kräftig nach vorn unten, zurück in die Ruhelage
    float lift = 0.f, turn = 0.f, push = 0.f;
    if (p < 1.f) {
        const float e = p < 0.25f ? std::sin(p / 0.25f * PI * 0.5f) * 0.35f                       // ausholen
                                  : 0.35f - 0.80f * std::sin(std::min(1.f, (p - 0.25f) / 0.45f) * PI * 0.5f)  // durchziehen
                                    + (p > 0.70f ? 0.45f * (p - 0.70f) / 0.30f : 0.f);           // zurück
        lift = e;
        turn = 0.30f * std::sin(p * PI);  // beim Schlag etwas zur Mitte
        push = -0.10f * std::sin(p * PI);
    }
    const float A = FP_LIFT + lift;  // Ruhe: Arm fast waagerecht nach vorn
    const float ca = std::cos(A), sa = std::sin(A), ct = std::cos(FP_YAW + turn), st = std::sin(FP_YAW + turn);
    const float halfH = std::tan(35.f * PI / 180.f), halfW = halfH * aspect;
    const float sx = halfW * FP_SX, syy = FP_SY + bob, sz = FP_SZ + push;  // Schulter rechts unten neben dem Kopf
    for (Vertex o : L) {
        const float y1 = o.y * ca - o.z * sa, z1 = o.y * sa + o.z * ca;     // um die Schulter nach vorn heben
        const float x2 = o.x * ct + z1 * st, z2 = -o.x * st + z1 * ct;      // leicht zur Mitte gedreht
        o.x = sx + x2 * FP_SCALE; o.y = syy + y1 * FP_SCALE; o.z = sz + z2 * FP_SCALE;
        o.shade *= light; o.sky = light;
        V.push_back(o);
    }
}

// ab 1.80 Gießkanne in der Ich-Sicht: derselbe Arm wie bei den Werkzeugen, die Faust hält den senkrechten Teil des Henkels. Die
// Kanne steht aufrecht (Öffnung oben, nicht gespiegelt), der Ausguss zeigt wie der Kopf einer Spitzhacke nach vorn links ins Bild;
// man sieht ihre Seite und ihre Dicke. tilt 0..1 (Gießen) kippt sie in ihrer Ebene um den Henkel, bis der Ausguss nach vorn unten
// zeigt. Ausgabe in Kamerakoordinaten wie firstPersonTool.
#ifndef CAN_YAW
#define CAN_YAW -1.00f    // Ausguss nach vorn gedreht (0 = quer im Bild, -1,57 = genau vom Betrachter weg)
#define CAN_PITCH 0.12f   // Öffnung oben etwas zum Betrachter
#define CAN_SIZE 0.27f    // Bildbreite in Kameraeinheiten
#define CAN_GX 0.92f      // Griffpunkt im Bild (senkrechter Teil des Henkels, rechts)
#define CAN_GY 0.47f
#define CAN_TILT 0.85f    // so weit kippt sie beim Gießen
#define CAN_LIFT 1.12f    // Arm zusätzlich gehoben (die Kanne hängt neben der Faust, also höher als ein Werkzeug)
#define CAN_TURN 0.45f    // Arm zusätzlich zur Bildmitte gedreht
#endif
inline void firstPersonCan(const std::vector<Vertex>& item, float tilt, float p, float bob, float aspect, float light, std::vector<Vertex>& V) {
    const float PI = 3.14159265f;
    static std::vector<Vertex> L;
    L.clear();
    {   Mob m;
        mobAddPart(L, playerPart(2, -1.5f, -10.f, -2.f, 1.5f, 2.f, 2.f, 0.f, 0.f, 0.f, -1, 0.f), m, 1.f, 0.f, 1.f, 0.f);
    }
    float lift = CAN_LIFT - 0.04f * tilt, turn = CAN_TURN + 0.06f * tilt, push = -0.03f * tilt;  // beim Gießen den Arm etwas senken und nach vorn
    if (p < 1.f) lift += 0.25f * std::sin(p * PI);                                                 // Tippen: kurz anheben
    const float A = FP_LIFT + lift;
    const float ca = std::cos(A), sa = std::sin(A), ct = std::cos(FP_YAW + turn), st = std::sin(FP_YAW + turn);
    const float halfH = std::tan(35.f * PI / 180.f), halfW = halfH * aspect;
    const float sx = halfW * FP_SX, syy = FP_SY + bob, sz = FP_SZ + push;
    auto toCam = [&](float x, float y, float z, float out[3]) {
        const float y1 = y * ca - z * sa, z1 = y * sa + z * ca;
        const float x2 = x * ct + z1 * st, z2 = -x * st + z1 * ct;
        out[0] = sx + x2 * FP_SCALE; out[1] = syy + y1 * FP_SCALE; out[2] = sz + z2 * FP_SCALE;
    };
    for (Vertex o : L) {
        float c[3]; toCam(o.x, o.y, o.z, c);
        o.x = c[0]; o.y = c[1]; o.z = c[2];
        o.shade *= light; o.sky = light;
        V.push_back(o);
    }
    const float S = PL_PX;
    float fist[3]; toCam(0.f, (12.6f - PL_SHOULDER_Y) * S, -0.6f * S, fist);
    const float r = CAN_TILT * tilt, cr = std::cos(r), sr = std::sin(r);
    const float cy = std::cos(CAN_YAW), sy = std::sin(CAN_YAW), cp = std::cos(CAN_PITCH), spp = std::sin(CAN_PITCH);
    for (Vertex o : item) {
        const float x = (o.x - CAN_GX) * CAN_SIZE, y = (o.y - CAN_GY) * CAN_SIZE, z = o.z * CAN_SIZE;
        const float x1 = x * cr - y * sr, y1 = x * sr + y * cr;      // gießen: in der Ebene der Kanne kippen (Ausguss nach unten)
        const float x2 = x1 * cy + z * sy, z2 = -x1 * sy + z * cy;   // Ausguss nach vorn drehen
        const float y3 = y1 * cp - z2 * spp, z3 = y1 * spp + z2 * cp;
        o.x = fist[0] + x2; o.y = fist[1] + y3; o.z = fist[2] + z3 + 0.02f;
        o.shade *= light; o.sky = light;
        V.push_back(o);
    }
}

// Rechter Arm in der Ich-Sicht (Kamerakoordinaten). hand: Mittelpunkt der Hand, shoulder: wohin der Arm aus dem Bild läuft.
inline void firstPersonArm(std::vector<Vertex>& V, const float hand[3], const float shoulder[3], float width, float light) {
    float d[3] = {shoulder[0] - hand[0], shoulder[1] - hand[1], shoulder[2] - hand[2]};
    const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len < 1e-4f) return;
    for (float& c : d) c /= len;
    float u[3] = {-d[2], 0.f, d[0]};
    float ul = std::sqrt(u[0] * u[0] + u[2] * u[2]);
    if (ul < 1e-3f) { u[0] = 1.f; u[2] = 0.f; ul = 1.f; }
    u[0] /= ul; u[2] /= ul;
    const float w[3] = {d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]};
    const float h = width * 0.5f, inv = 1.f / ATLAS_N, e = 0.02f;
    auto P = [&](float t, float cu, float cw, float o[3]) { for (int i = 0; i < 3; ++i) o[i] = hand[i] + d[i] * t + (u[i] * cu + w[i] * cw) * h; };
    // Ausschnitt der Kachel (Pixel oben links): Breite uw/16, Höhe vh/16
    auto quad = [&](int tile, float uw, float vh, const float a[3], const float b[3], const float c[3], const float dd[3], float sh) {
        const float tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N), U = uw / 16.f, Vv = vh / 16.f;
        auto vx = [&](const float* p, float cu, float cv) { return Vertex{p[0], p[1], p[2], (tx + e + cu * U * (1.f - 2 * e)) * inv, (ty + e + cv * Vv * (1.f - 2 * e)) * inv, sh * light, 0.f, light}; };
        const Vertex q0 = vx(a, 0.f, 1.f), q1 = vx(b, 1.f, 1.f), q2 = vx(c, 1.f, 0.f), q3 = vx(dd, 0.f, 0.f);  // Hand-Ende unten in der Kachel
        V.insert(V.end(), {q0, q1, q2, q0, q2, q3});
    };
    static const float CS[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    static const float SH[4] = {0.75f, 0.95f, 0.85f, 0.65f};
    static const int SIDE[4] = {5, 0, 4, 1};        // vorne, rechts, hinten, links
    static const float SW[4] = {3.f, 4.f, 3.f, 4.f};
    const int b0 = playerTileBase() + 2 * 6;
    for (int f = 0; f < 4; ++f) {
        float a[3], b[3], c[3], dd[3];
        P(0.f, CS[f][0], CS[f][1], a); P(0.f, CS[(f + 1) % 4][0], CS[(f + 1) % 4][1], b);
        P(len, CS[(f + 1) % 4][0], CS[(f + 1) % 4][1], c); P(len, CS[f][0], CS[f][1], dd);
        quad(b0 + SIDE[f], SW[f], 12.f, a, b, c, dd, SH[f]);
    }
    float a[3], b[3], c[3], dd[3];  // Handfläche (Unterseite des Arms)
    P(0.f, -1, -1, a); P(0.f, 1, -1, b); P(0.f, 1, 1, c); P(0.f, -1, 1, dd);
    quad(b0 + 3, 3.f, 4.f, a, b, c, dd, 1.f);
}
