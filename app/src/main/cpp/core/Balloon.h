#pragma once
// Heißluftballon (ab 1.61): wird als Gegenstand in die Welt gesetzt, schwebt dort, man steigt durch Antippen in den Korb.
// Ursprung (x, y, z) = Mitte der Korb-Unterseite. Das Modell besteht aus Quadern nach der Vorlage: Korb mit Eisenecken,
// vier Seile, gestufte Stoffhülle mit Holzband und Holzleisten, Holzkappe oben (ab 1.61 ohne Sandsäcke und Laterne).
#include "Mobs.h"
#include <cmath>
#include <cstdint>
#include <vector>

struct Balloon {
    float x = 0, y = 0, z = 0;
    float px = 0, py = 0, pz = 0;  // Lage vor dem letzten Welttakt (weich zeichnen)
    bool hasPrev = false;
    // ab 1.74 dieselbe Liste trägt auch Flöße: kind 1, Holzart, Ausrichtung (Bug zeigt nach -Z bei yaw 0) und Fahrt
    uint8_t kind = 0, wood = 0;
    float yaw = 0.f, speed = 0.f, splashT = 0.f, vx = 0.f, vz = 0.f;
    bool isRaft() const { return kind == 1; }
};

constexpr float BAL_BASKET = 0.75f;   // halbe Breite des Korbs
constexpr float BAL_FLOOR = 0.12f;    // Oberkante des Korbbodens (hier steht der Spieler)
constexpr float BAL_RIM = 0.95f;      // Höhe des Korbrands
constexpr float BAL_ENV_Y0 = 2.45f;   // Unterkante der Hülle
constexpr float BAL_ENV_R = 1.5f;     // halbe Breite der Hülle
constexpr float BAL_TOP = 5.35f;      // Oberkante der Kappe
constexpr float BAL_HSPEED = 5.0f;    // Blöcke/s waagerecht (Joystick)
constexpr float BAL_VSPEED = 3.0f;    // Blöcke/s auf und ab (Höhensteuerung)

// Stoßt der Ballon an feste Blöcke? (Korb und Hülle als zwei Quader; die Seile zählen nicht)
template <class S>
inline bool balloonBlocked(const S& solid, float x, float y, float z) {
    auto box = [&](float r, float y0, float y1) {
        const float e = 0.001f;
        for (int yy = (int)std::floor(y + y0); yy <= (int)std::floor(y + y1 - e); ++yy)
            for (int zz = (int)std::floor(z - r); zz <= (int)std::floor(z + r - e); ++zz)
                for (int xx = (int)std::floor(x - r); xx <= (int)std::floor(x + r - e); ++xx)
                    if (solid(xx, yy, zz)) return true;
        return false;
    };
    return box(BAL_BASKET, 0.f, BAL_RIM) || box(BAL_ENV_R, BAL_ENV_Y0, BAL_TOP - 0.2f);
}

// Strahl gegen einen Quader (relativ zum Ballon); Entfernung oder -1
inline float balloonBoxHit(const Balloon& b, float r, float y0, float y1, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) {
    const float lo[3] = {b.x - r, b.y + y0, b.z - r}, hi[3] = {b.x + r, b.y + y1, b.z + r};
    const float o[3] = {ox, oy, oz}, d[3] = {dx, dy, dz};
    float t0 = 0.f, t1 = maxD;
    for (int a = 0; a < 3; ++a) {
        if (std::fabs(d[a]) < 1e-6f) { if (o[a] < lo[a] || o[a] > hi[a]) return -1.f; continue; }
        float ta = (lo[a] - o[a]) / d[a], tb = (hi[a] - o[a]) / d[a];
        if (ta > tb) std::swap(ta, tb);
        t0 = std::max(t0, ta); t1 = std::min(t1, tb);
        if (t0 > t1) return -1.f;
    }
    return t0;
}
// ganzer Ballon (zum Einsteigen und Abbauen) bzw. nur der Korb (Aussteigen von innen: Boden oder Wand antippen)
inline float balloonRayHit(const Balloon& b, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) {
    float best = -1.f;
    for (int k = 0; k < 2; ++k) {
        const float t = k == 0 ? balloonBoxHit(b, BAL_BASKET, 0.f, BAL_RIM, ox, oy, oz, dx, dy, dz, maxD)
                               : balloonBoxHit(b, BAL_ENV_R, BAL_ENV_Y0, BAL_TOP, ox, oy, oz, dx, dy, dz, maxD);
        if (t >= 0.f && (best < 0.f || t < best)) best = t;
    }
    return best;
}
inline float basketRayHit(const Balloon& b, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) {
    return balloonBoxHit(b, BAL_BASKET, 0.f, BAL_RIM, ox, oy, oz, dx, dy, dz, maxD);
}

// Dünner Balken (Seil) von A nach B mit quadratischem Querschnitt
inline void addBeam(std::vector<Vertex>& V, const float A[3], const float B[3], float t, int tile, float light) {
    float d[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]};
    const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len < 1e-4f) return;
    for (float& c : d) c /= len;
    float u[3] = {d[1], -d[0], 0.f};  // d x (0,0,1), unten normiert
    float ul = std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    if (ul < 1e-3f) { u[0] = 1.f; u[1] = 0.f; u[2] = 0.f; ul = 1.f; }
    for (float& c : u) c /= ul;
    const float w[3] = {d[1] * u[2] - d[2] * u[1], d[2] * u[0] - d[0] * u[2], d[0] * u[1] - d[1] * u[0]};
    const float inv = 1.f / ATLAS_N, e = 0.02f, tx = float(tile % ATLAS_N), ty = float(tile / ATLAS_N);
    const float h = t * 0.5f;
    const float cs[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    static const float SH[4] = {0.8f, 0.95f, 0.8f, 0.65f};
    for (int f = 0; f < 4; ++f) {
        const float* c0 = cs[f];
        const float* c1 = cs[(f + 1) % 4];
        auto P = [&](const float* base, const float* c, float out[3]) {
            for (int i = 0; i < 3; ++i) out[i] = base[i] + (u[i] * c[0] + w[i] * c[1]) * h;
        };
        float a0[3], a1[3], b0[3], b1[3];
        P(A, c0, a0); P(A, c1, a1); P(B, c0, b0); P(B, c1, b1);
        const float sh = SH[f] * light;
        auto vx = [&](const float* p, float cu, float cv) { return Vertex{p[0], p[1], p[2], (tx + e + cu * (1.f - 2 * e)) * inv, (ty + e + cv * (1.f - 2 * e)) * inv, sh, 0.f, light}; };
        const Vertex q0 = vx(a0, 0.f, 1.f), q1 = vx(a1, 0.3f, 1.f), q2 = vx(b1, 0.3f, 0.f), q3 = vx(b0, 0.f, 0.f);
        V.insert(V.end(), {q0, q1, q2, q0, q2, q3});
    }
}

inline void balloonMesh(const Balloon& b, float time, float light, std::vector<Vertex>& V) {
    (void)time;
    Mob m;  // Hilfsobjekt: mobAddPart setzt die Teile an diese Stelle (ohne Drehung)
    m.type = MOB_BOAR;
    m.x = b.x; m.y = b.y; m.z = b.z; m.yaw = 0.f;
    auto box = [&](Box bx, int tile, float texel = 16.f, float glow = 0.f) {
        MobPart p{bx, {tile, tile, tile, tile, tile, tile}, 0.f, 0.f, 0.f, -1, 0.f};
        p.texel = texel;
        p.anchor = 2;
        mobAddPart(V, p, m, 1.f, 0.f, light, glow);
        return V.size();
    };
    auto boxT = [&](Box bx, const int t[6], float texel) {
        MobPart p{bx, {t[0], t[1], t[2], t[3], t[4], t[5]}, 0.f, 0.f, 0.f, -1, 0.f};
        p.texel = texel;
        p.anchor = 2;
        mobAddPart(V, p, m, 1.f, 0.f, light, 0.f);
    };
    const float R = BAL_BASKET, wt = 0.08f;
    // Korb: Boden, vier Wände (innen und außen sichtbar), Eckpfosten mit Eisenbeschlag
    box({-R, 0.f, -R, R, BAL_FLOOR, R}, TILE_BL_FLOOR, 0.f);
    {
        const int side[6] = {TILE_BL_SIDE, TILE_BL_SIDE, TILE_BL_ROPE, TILE_BL_ROPE, TILE_BL_SIDE, TILE_BL_SIDE};
        boxT({-R, 0.f, -R, R, BAL_RIM, -R + wt}, side, 0.f);
        boxT({-R, 0.f, R - wt, R, BAL_RIM, R}, side, 0.f);
        boxT({-R, 0.f, -R + wt, -R + wt, BAL_RIM, R - wt}, side, 0.f);
        boxT({R - wt, 0.f, -R + wt, R, BAL_RIM, R - wt}, side, 0.f);
    }
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) {
            const float cx = sx * (R - 0.04f), cz = sz * (R - 0.04f);
            box({cx - 0.07f, -0.02f, cz - 0.07f, cx + 0.07f, BAL_RIM + 0.10f, cz + 0.07f}, TILE_BL_POST, 0.f);
        }
    // Hülle: gestufte Kugel aus Stoff
    struct L { float r, y0, y1; };
    static const L LAY[8] = {{0.75f, 2.45f, 2.70f}, {1.10f, 2.70f, 2.95f}, {1.35f, 2.95f, 3.30f}, {1.50f, 3.30f, 4.30f},
                             {1.35f, 4.30f, 4.60f}, {1.10f, 4.60f, 4.85f}, {0.75f, 4.85f, 5.05f}, {0.36f, 5.05f, 5.17f}};
    for (const L& l : LAY) box({-l.r, l.y0, -l.r, l.r, l.y1, l.r}, TILE_BL_CLOTH, 5.f);
    box({-0.17f, 5.17f, -0.17f, 0.17f, BAL_TOP, 0.17f}, TILE_BL_POST, 0.f);              // Holzkappe
    box({-1.53f, 3.66f, -1.53f, 1.53f, 3.84f, 1.53f}, TILE_BL_ROPE, 16.f);               // Holzband um die dickste Stelle
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) {  // Holzleisten an den Ecken der Hülle und die Seile hinunter zum Korb
            const float ex = sx * 1.47f, ez = sz * 1.47f;
            box({ex - 0.07f, 2.95f, ez - 0.07f, ex + 0.07f, 4.32f, ez + 0.07f}, TILE_BL_ROPE, 16.f);
            const float A[3] = {b.x + sx * (R - 0.04f), b.y + BAL_RIM + 0.08f, b.z + sz * (R - 0.04f)};
            const float B[3] = {b.x + sx * 1.30f, b.y + 2.98f, b.z + sz * 1.30f};
            addBeam(V, A, B, 0.07f, TILE_BL_ROPE, light);
        }
}

// ===================== ab 1.74 Floß =====================
// Ursprung (x, y, z) = Mitte der Unterseite der Stämme; schwimmt mit RAFT_SINK unter der Wasseroberfläche. Fünf Stämme längs (Rinde
// und Jahresringe wie die Stämme der Welt), darauf ein Deck aus Brettern, zwei Querbalken, Mast mit Rah und einem Segel aus Stoff.
// Alles im eigenen Koordinatensystem: Länge entlang Z (vorn = -Z), Breite entlang X, gedreht um yaw.
constexpr float RAFT_HL = 1.0f;     // halbe Länge
constexpr float RAFT_HW = 0.75f;    // halbe Breite (5 Stämme zu 0,3)
constexpr float RAFT_LOG = 0.30f;   // Stammdicke
constexpr float RAFT_DECK = 0.36f;  // Oberkante des Decks (hier steht der Spieler)
constexpr float RAFT_SINK = 0.16f;  // so tief liegt das Floß im Wasser
constexpr float RAFT_MAST = 2.25f;  // Oberkante des Masts
constexpr float RAFT_SPEED = 3.6f;  // Blöcke/s mit vollem Joystick

// Strahl gegen den gedrehten Rumpf (Stämme und Deck); Entfernung oder -1
inline float raftRayHit(const Balloon& b, float ox, float oy, float oz, float dx, float dy, float dz, float maxD, bool withMast = true) {
    const float c = std::cos(b.yaw), sn = std::sin(b.yaw);
    // in das Floß drehen (yaw wie bei den Tieren, mobAddPart: Welt = (x cos - z sin, x sin + z cos); Bug -Z zeigt bei yaw wie der Blick)
    auto toLocal = [&](float wx, float wz, float& lx, float& lz) { lx = wx * c + wz * sn; lz = -wx * sn + wz * c; };
    float lox, loz, ldx, ldz;
    toLocal(ox - b.x, oz - b.z, lox, loz);
    toLocal(dx, dz, ldx, ldz);
    const float loy = oy - b.y;
    auto boxHit = [&](float x0, float y0, float z0, float x1, float y1, float z1) {
        const float lo[3] = {x0, y0, z0}, hi[3] = {x1, y1, z1}, o[3] = {lox, loy, loz}, d[3] = {ldx, dy, ldz};
        float t0 = 0.f, t1 = maxD;
        for (int a = 0; a < 3; ++a) {
            if (std::fabs(d[a]) < 1e-6f) { if (o[a] < lo[a] || o[a] > hi[a]) return -1.f; continue; }
            float ta = (lo[a] - o[a]) / d[a], tb = (hi[a] - o[a]) / d[a];
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta); t1 = std::min(t1, tb);
            if (t0 > t1) return -1.f;
        }
        return t0;
    };
    float best = boxHit(-RAFT_HW, 0.f, -RAFT_HL, RAFT_HW, RAFT_DECK + 0.14f, RAFT_HL);
    if (withMast) {
        const float m = boxHit(-0.7f, RAFT_DECK, 0.0f, 0.7f, RAFT_MAST, 0.35f);  // Mast, Rah und Segel
        if (m >= 0.f && (best < 0.f || m < best)) best = m;
    }
    return best;
}

// Ecke bzw. Punkt des Floßes in Weltkoordinaten (lokal lx, lz)
inline void raftPoint(const Balloon& b, float lx, float lz, float& wx, float& wz) {
    const float c = std::cos(b.yaw), sn = std::sin(b.yaw);
    wx = b.x + lx * c - lz * sn;
    wz = b.z + lx * sn + lz * c;
}

// Modell. logSide/logTop/plank: Kacheln der Holzart (wie die Blöcke der Welt), sail: Segel. bob: Schaukeln (Höhe), roll: Neigung
inline void raftMesh(const Balloon& b, float bob, float roll, int logSide, int logTop, int plank, int sail, float light, std::vector<Vertex>& V) {
    Mob m;
    m.type = MOB_BOAR;
    m.x = b.x; m.y = b.y + bob; m.z = b.z; m.yaw = b.yaw;
    auto part = [&](Box bx, const int t[6], float texel, int anchor = 0) {
        MobPart p{bx, {t[0], t[1], t[2], t[3], t[4], t[5]}, 0.f, 0.f, 0.f, -1, 0.f};
        p.texel = texel;
        p.anchor = anchor;
        mobAddPart(V, p, m, 1.f, roll, light, 0.f);
    };
    auto same = [](int t, int out[6]) { for (int k = 0; k < 6; ++k) out[k] = t; };
    int BARK[6], RING[6], PLK[6], SAIL[6];
    same(logSide, BARK); same(logTop, RING); same(plank, PLK); same(sail, SAIL);
    const float L = RAFT_LOG, e = 0.004f;
    // fünf Stämme, je zwei Stücke zu einem Block Länge (Rinde in der Pixeldichte der Welt), Stirnseiten mit Jahresringen
    for (int i = 0; i < 5; ++i) {
        const float x0 = -RAFT_HW + i * L, x1 = x0 + L;
        part({x0, 0.f, -RAFT_HL, x1, L, 0.f}, BARK, 16.f);
        part({x0, 0.f, 0.f, x1, L, RAFT_HL}, BARK, 16.f);
        part({x0 + e, e, -RAFT_HL - e, x1 - e, L - e, -RAFT_HL}, RING, 0.f);  // ganze Ringkachel auf der kleinen Stirnseite
        part({x0 + e, e, RAFT_HL, x1 - e, L - e, RAFT_HL + e}, RING, 0.f);
    }
    // Deck: Bretter quer über den Stämmen (vier Stücke, damit die Bretter ihre Größe behalten)
    const float dz = 0.88f;
    for (int sx = 0; sx < 2; ++sx)
        for (int sz = 0; sz < 2; ++sz)
            part({sx ? 0.f : -RAFT_HW + 0.02f, L, sz ? 0.f : -dz, sx ? RAFT_HW - 0.02f : 0.f, RAFT_DECK, sz ? dz : 0.f}, PLK, 16.f);
    // zwei Querbalken vorn und hinten
    for (float cz : {-0.74f, 0.74f})
        for (int sx = 0; sx < 2; ++sx)
            part({sx ? 0.f : -RAFT_HW - 0.03f, RAFT_DECK, cz - 0.09f, sx ? RAFT_HW + 0.03f : 0.f, RAFT_DECK + 0.13f, cz + 0.09f}, PLK, 16.f);
    // Mast (Stamm), oben die Rah, dazwischen das Segel
    const float mz = 0.20f, mw = 0.075f;
    part({-mw, RAFT_DECK, mz - mw, mw, 1.30f, mz + mw}, BARK, 16.f);
    part({-mw, 1.30f, mz - mw, mw, RAFT_MAST, mz + mw}, BARK, 16.f);
    part({-mw - e, RAFT_MAST, mz - mw - e, mw + e, RAFT_MAST + e, mz + mw + e}, RING, 0.f);
    for (int sx = 0; sx < 2; ++sx) part({sx ? 0.f : -0.72f, 2.02f, mz - mw - 0.05f, sx ? 0.72f : 0.f, 2.11f, mz - mw + 0.04f}, BARK, 16.f);
    part({-0.62f, 1.02f, mz - mw - 0.035f, 0.62f, 2.02f, mz - mw - 0.005f}, SAIL, 0.f);
}
