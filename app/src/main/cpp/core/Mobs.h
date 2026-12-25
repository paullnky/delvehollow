#pragma once
// Tiere: Skorpion (Wüste), Pinguin (Schneebiom), Wildschwein (normale Biome), Magmakrokodil (Aschebiom), Grottenratte (Höhlen, greift an), Rubinfuchs (Rubinwald), Krabbe (Strände). 10 Herzen (20 Lebenspunkte), laufen langsam umher.
// Modelle aus Quadern mit den Felltexturen aus der Vorlage; Beine (beim Pinguin auch die Flügel) bewegen sich beim Laufen.
#include "Mesher.h"
#include <cmath>
#include <cstdint>
#include <vector>

enum MobType : uint8_t { MOB_SCORPION = 0, MOB_PENGUIN = 1, MOB_BOAR = 2 /* bis 1.30 Reh: alte Rehe werden beim Laden zu Wildschweinen */, MOB_CROC = 3, MOB_CRYPT = 4 /* bis 1.43 Grottenratte: alte Ratten werden beim Laden zu Gruftschreitern */, MOB_FOX = 5, MOB_CRAB = 6, MOB_LYNX = 7 /* ab 1.52 Azurluchs (Azurwald) */, MOB_GHOST = 8 /* ab 1.53 Geist (nachts im Dunkeln) */, MOB_EAGLE = 9 /* ab 1.61 Goldadler (fliegende Inseln) */, MOB_JELLY = 10 /* ab 1.62 Qualle (Seen und Flüsse) */, MOB_MUMMY = 11 /* ab 1.72 Mumie (nachts in der Wüste) */, MOB_TROLL = 12 /* ab 1.73 Troll (nachts in den Wäldern) */, MOB_YETI = 13 /* ab 1.73 Yeti (nachts im Winterwald) */, MOB_SPIDER = 14 /* ab 1.75 Spinne (Spinnenhöhle) */, MOB_QUEEN = 15 /* ab 1.75 Spinnenkönigin */, MOB_WALKER = 16 /* ab 1.81 Basaltkoloss */, MOB_EYE = 17 /* ab 1.81 Glimmauge */, MOB_WARDEN = 18 /* ab 1.85 Basaltkönig (Endgegner der Basaltfestung) */, MOB_SALTCRAB = 19 /* ab 1.85 Salzkrabbe */, MOB_RFOX = 20 /* ab 1.89 Fuchs im Rosthain */, MOB_ORCA = 21 /* ab 1.90 Orca (Ozean) */, MOB_SFOX = 22 /* ab 2.06 Schneefuchs (Winterwald) */, MOB_COUNT };
// ab 1.81 Wesen der Schwefeltiefe (eigenes Verhalten im Spiel: Ausholen und Seitschlag bzw. Schweben und Nebelkugeln)
inline bool sulfurMob(int t) { return t == 16 || t == 17 || t == 18; }  // ab 1.85 auch der Basaltkönig
// ab 1.72: Gruftschreiter und Mumie jagen den Spieler von sich aus und verhalten sich gleich; ab 1.73 auch Troll und Yeti
inline bool mobHunts(int t) { return t == 4 /* MOB_CRYPT */ || t == 11 /* MOB_MUMMY */ || t == 12 /* MOB_TROLL */ || t == 13 /* MOB_YETI */ || t == 14 || t == 15 /* ab 1.75 Spinnen */ || t == 3 /* ab 1.89 Magmakrokodil */; }
// ab 1.89: das Magmakrokodil schwimmt in Lava (wie andere Tiere im Wasser) und geht von selbst hinein und wieder heraus
inline bool lavaSwimmer(int t) { return t == 3; }
// ab 1.75: Spinnen klettern Wände hoch (auch um den Spieler zu verfolgen) und gehen ohne Zögern über Kanten
inline bool mobClimbs(int t) { return t == 14 || t == 15; }
// ab 1.73: Wesen der Nacht (Geist, Mumie, Troll, Yeti): verschwinden bei Tagesanbruch, nachts bemerken sie den Spieler früher und jagen schneller
inline bool nightHunter(int t) { return t == 8 /* MOB_GHOST */ || t == 11 || t == 12 || t == 13; }
// Menschenähnliche Wesen mit Hauttextur (Gruftschreiter-Aufbau): Mumie, Troll, Yeti
inline bool skinHumanoid(int t) { return t == 11 || t == 12 || t == 13; }
// Verhalten bei einem Treffer: der Gruftschreiter greift ohnehin an; diese Tiere wehren sich (verfolgen und beißen wie die Ratte),
// die übrigen (Pinguin) laufen weg.
inline bool mobDefends(int t) { return t == MOB_ORCA /* ab 1.90 */ || t == MOB_FOX || t == MOB_RFOX || t == MOB_SFOX || t == MOB_LYNX || t == MOB_CRAB || t == MOB_SALTCRAB || t == MOB_BOAR || t == MOB_SCORPION || t == MOB_EAGLE; }

struct MobInfo {
    float radius, height;  // Kollision und Treffer: halbe Breite, Höhe
    float speed;           // Laufgeschwindigkeit (Blöcke/s)
    float stride;          // Beinschwung pro gelaufenem Block (Bogenmaß)
    float scale;           // Modellgröße
};
inline float mobColH(int t);
inline const MobInfo& mobInfo(int t) {
    static const MobInfo I[MOB_COUNT] = {
        {0.36f, 0.45f, 0.75f, 9.0f, 0.85f},   // Skorpion: flach, klein
        {0.26f, 1.10f, 0.55f, 10.f, 1.0f},    // Pinguin: watschelt langsam
        {0.36f, 1.10f, 0.85f, 8.0f, 1.0f},    // Wildschwein: gedrungen, trabt
        {0.48f, 0.60f, 0.50f, 7.0f, 1.0f},    // Magmakrokodil: lang und flach, gemächlich
        {0.33f, 2.00f, 0.50f, 6.f, 0.9f},     // Gruftschreiter (ab 1.44): so groß wie der Spieler (2,0 x 0,9 = 1,8), jagt den Spieler; ab 1.46 halb so schnell
        {0.30f, 0.95f, 1.15f, 9.f, 1.0f},     // Rubinfuchs
        {0.50f, 0.50f, 0.70f, 14.f, 1.3f},    // Krabbe: breit und flach, trippelt
        {0.30f, 1.05f, 1.15f, 9.f, 1.0f},     // Azurluchs (ab 1.52): wie der Rubinfuchs, etwas hochbeiniger
        {0.30f, 1.85f, 0.60f, 4.f, 1.0f},     // Geist (ab 1.53): schwebt etwa 0,35 über dem Boden, gleitet langsam
        {0.55f, 1.25f, 4.0f, 0.f, 1.0f},      // Goldadler (ab 1.61): fliegt langsam (4 Blöcke/s); Trefferbox breiter wegen der Flügel
        {0.32f, 0.95f, 0.5f, 0.f, 1.0f},      // Qualle (ab 1.62): Schirm oben, Tentakel darunter; treibt langsam
        {0.33f, 2.00f, 0.42f, 5.f, 0.9f},     // Mumie (ab 1.72): so groß wie der Gruftschreiter, schlurft etwas langsamer
        {0.40f, 2.00f, 0.40f, 4.5f, 1.25f},   // Troll (ab 1.73): 2,5 Blöcke groß und breit, stapft langsam (stößt mit 2,4 an, siehe mobColH)
        {0.40f, 2.00f, 0.48f, 4.5f, 1.25f},   // Yeti (ab 1.73; ab 1.74 so groß wie der Troll): etwas schneller als der Troll
        {0.40f, 0.55f, 1.15f, 13.f, 1.0f},    // Spinne (ab 1.75): klein und flink (jagt mit etwa 3 Blöcken/s), klettert
        {0.90f, 1.25f, 0.62f, 6.f, 2.2f},     // Spinnenkönigin (ab 1.75): dasselbe Modell 2,2-mal so groß, langsamer, klettert auch
        {0.34f, 2.00f, 0.55f, 3.2f, 2.0f},    // Basaltkoloss (ab 1.81): etwa 4 Blöcke hoch, lange Beine, läuft langsam
        {0.40f, 1.10f, 1.8f, 0.f, 1.0f},      // Glimmauge (ab 1.81): schwebt (Kern und kreisende Scherben)
        {0.72f, 2.00f, 0.75f, 2.4f, 3.0f},    // Basaltkönig (ab 1.85): breiter als der Basaltkoloss; ab 1.88 nur noch 1,5-mal so groß (vorher doppelt)
        {0.50f, 0.50f, 0.70f, 14.f, 1.3f},    // Salzkrabbe (ab 1.85): wie die Krabbe
        {0.30f, 0.95f, 1.15f, 9.f, 1.0f},     // Fuchs (ab 1.89, Rosthain): wie der Rubinfuchs
        {0.75f, 0.90f, 2.4f, 0.f, 1.0f},      // Orca (ab 1.90): etwa 4 Blöcke lang, schwimmt (eigenes Verhalten)
        {0.28f, 0.88f, 1.15f, 9.f, 0.92f},    // Schneefuchs (ab 2.06, Winterwald): wie der Rubinfuchs, etwas kleiner
    };
    return I[t];
}
inline float mobColH(int t) { return (t == MOB_TROLL || t == MOB_YETI) ? 2.4f : (t == MOB_WALKER ? 3.8f : (t == MOB_WARDEN ? 5.7f : mobInfo(t).height)); }  // ab 1.88 Basaltkönig 5,7 (1,5 x Basaltkoloss; 1.85-1.87: 7,4)  // ab 1.81 Basaltkoloss: 3,8 Blöcke  // ab 1.73 Troll (ab 1.74 auch Yeti) passen nicht durch zwei Blöcke hohe Türen
// ab 1.69: alle Lebens-, Schadens-, Heil- und Manawerte sind zehnmal so groß (gleiche Zahl an Treffern, nur größere Zahlen).
// Die Tabellen (Schwerter, Essen, Schaden der Tiere ...) bleiben in den alten Einheiten; umgerechnet wird beim Anwenden.
constexpr float HP_SCALE = 10.f;
constexpr float MOB_MAX_HP = 20.f * HP_SCALE;  // ab 1.69 200 (vorher 20)

struct Mob {
    uint8_t type = MOB_BOAR;
    float x = 0, y = 0, z = 0, yaw = 0, hp = MOB_MAX_HP, vy = 0;
    float walkT = 0, idleT = 1, phase = 0, speed = 0, targetYaw = 0;
    float hurt = 0;        // rotes Aufleuchten nach einem Treffer
    float panicT = 0;      // nach einem Treffer: schnell weglaufen
    float poisonT = 0, poisonLeft = 0;  // Gift: alle 1 s ein Herz, bis poisonLeft (Lebenspunkte) aufgebraucht ist
    float chaseT = 0;      // Grottenratte: > 0 = verfolgt gerade den Spieler (Richtung setzt das Spiel in targetYaw)
    float rage = 0;        // ab 1.73: Wesen der Nacht jagen nachts schneller (0..1)
    bool inWater = false;  // ab 1.73: schwimmt gerade
    float attackCD = 0;    // Wartezeit bis zum nächsten Biss (1 s)
    float aggroT = 0;      // getroffen (Tiere, die sich wehren): so lange verfolgen sie den Spieler
    float burrowT = 0;     // Krabbe: so lange bleibt sie eingegraben
    float climb = 0;       // ab 1.75 Spinne: > 0 = klettert gerade eine Wand hoch
    float sink = 0;        // Krabbe: 0 = oben, 1 = halb im Sand (nur fürs Aussehen)
    float vanish = -1.f;   // Geist (ab 1.53): >= 0 = versinkt gerade im Boden (so viele Blöcke tief)
    float holdT = 0.f;     // ab 2.06 Geist: steht so lange still vor dem Spieler (statt hinein- und zurückzuschweben)
    bool onGround = false;
    // ab 1.61 Goldadler: 0 = sitzt, 1 = fliegt zu einer Insel, 2 = greift an; Ziel (Landeplatz), Flügelschlag, Neigung des Körpers
    uint8_t mode = 0;
    float modeT = 0, tx = 0, ty = 0, tz = 0, flapPh = 0, flapAmp = 0, glideT = 0;
    float pitch = 0;       // Neigung des ganzen Modells um die Querachse (fliegend waagerecht)
    float callT = 3.f;     // ab 1.62: Zeit bis zum nächsten Ruf (Tierstimmen)
    float pulse = 0;       // ab 1.62 Qualle: Phase des Schirms (0..1 je Stoß)
    float fold = 1.f;      // 1 = Flügel angelegt, 0 = ausgebreitet
    float px = 0, py = 0, pz = 0, pyaw = 0, pphase = 0;  // ab 1.55: Lage vor dem letzten Welttakt (zum weichen Zeichnen)
    bool hasPrev = false;
    // ab 1.66: zwischengespeichertes Licht (nur fürs Zeichnen): neu berechnet, wenn das Tier den Block wechselt oder nach 0,5 s
    mutable int litX = -999999, litY = 0, litZ = 0;
    mutable float litL = 1.f, litT = 0.f, litB = 0.f, litAge = 0.f;
    mutable float litShow = 1.f, litShowT = -1e9f;  // ab 2.34 weich nachgeführtes Himmelslicht
    // ab 1.67 Zauberstäbe: Nachschaden (1 Punkt je Sekunde), Brennen, Verlangsamung, Lähmung (Sekunden)
    float dotT = 0.f, dotTick = 0.f, fireT = 0.f, slowT = 0.f, stunT = 0.f;
    uint8_t stepN = 1, stepI = 0;  // ab 1.66: ferne, ruhige Tiere rechnen nur jeden 2./4. Welttakt (stepN), stepI = Takte seither
    uint32_t netId = 0;    // ab 2.03 Mehrspieler: Nummer des Tiers beim Gastgeber (0 = noch keine)
    int8_t hitBy = -1;     // ab 2.03: zuletzt getroffen von Mitspieler Nr. (-1 = Gastgeber); bekommt die Beute
    uint32_t rng = 1;
    float rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return float(rng & 0xFFFFFF) / 16777216.f; }
};

// ---------- Bewegung ----------
// S: solid(x, y, z) -> bool (fest für Tiere); L: liquid(x, y, z) -> bool
template <class S>
inline bool mobBlocked(const S& solid, float x, float y, float z, float r, float h) {
    const float e = 0.001f;
    const int x0 = (int)std::floor(x - r), x1 = (int)std::floor(x + r - e);
    const int y0 = (int)std::floor(y), y1 = (int)std::floor(y + h - e);
    const int z0 = (int)std::floor(z - r), z1 = (int)std::floor(z + r - e);
    for (int yy = y0; yy <= y1; ++yy)
        for (int zz = z0; zz <= z1; ++zz)
            for (int xx = x0; xx <= x1; ++xx)
                if (solid(xx, yy, zz)) return true;
    return false;
}

// W: water(x, y, z) -> bool (Wasser, ab 1.73: darin schwimmen die Tiere), A: lava(x, y, z) -> bool
template <class S, class L, class W, class A>
inline void mobUpdateStep(Mob& m, float dt, const S& solid, const L& liquid, const W& water, const A& lava);
// ab 2.03 in festen Teilschritten: ein Schritt höchstens 1/30 s (bei der höchsten Fallgeschwindigkeit genau ein Block). Ferne
// Tiere bekommen seit 1.96 seltener, dafür größere Schritte; ein Ruckler macht den Schritt ebenso groß. Mit Teilschritten verhält
// sich ein Tier bei jedem Zeitschritt gleich (kein Einsinken, kein Durchrutschen).
constexpr float MOB_SUBSTEP = 1.f / 30.f;
template <class S, class L, class W, class A>
inline void mobUpdate(Mob& m, float dt, const S& solid, const L& liquid, const W& water, const A& lava) {
    if (dt <= 0.f) return;
    const int n = std::max(1, int(std::ceil(dt / MOB_SUBSTEP - 1e-4f)));
    const float h = dt / float(n);
    for (int i = 0; i < n; ++i) mobUpdateStep(m, h, solid, liquid, water, lava);
}
template <class S, class L, class W, class A>
inline void mobUpdateStep(Mob& m, float dt, const S& solid, const L& liquid, const W& water, const A& lava) {
    const MobInfo& mi = mobInfo(m.type);
    const float PI = 3.14159265f;
    // Verhalten: abwechselnd stehen (2-7 s) und in eine zufällige Richtung laufen (2-5 s); getroffen: weglaufen
    bool walking;
    if (m.chaseT > 0.f) {  // Jagd: immer laufen, Richtung kommt von außen
        m.chaseT -= dt;
        walking = true;
        m.idleT = 0.f;
        m.walkT = 1.f;
    } else if (m.burrowT > 0.f) {  // Krabbe im Sand: stillhalten
        m.burrowT -= dt;
        walking = false;
    } else if (m.panicT > 0.f) {
        m.panicT -= dt;
        walking = true;
        if (m.rnd() < dt * 0.8f) m.targetYaw = m.yaw + (m.rnd() - 0.5f) * 2.f;
    } else if (m.idleT > 0.f) {
        m.idleT -= dt;
        walking = false;
        if (m.idleT <= 0.f) {
            m.walkT = 2.f + 3.f * m.rnd(); m.targetYaw = m.rnd() * 2.f * PI;
            if (m.type == MOB_SALTCRAB && std::hypot(m.tx - m.x, m.tz - m.z) > 4.f) m.targetYaw = std::atan2(m.tx - m.x, -(m.tz - m.z));  // ab 1.85 bleibt am Salzufer
        }
        else if ((m.type == MOB_CRAB || m.type == MOB_SALTCRAB) && m.onGround && m.rnd() < dt * 0.12f) m.burrowT = 3.f + 4.f * m.rnd();  // ab und zu eingraben
    } else {
        m.walkT -= dt;
        walking = true;
        if (m.walkT <= 0.f) m.idleT = 2.f + 5.f * m.rnd();
        if (m.type == MOB_SALTCRAB && std::hypot(m.tx - m.x, m.tz - m.z) > 7.f) m.targetYaw = std::atan2(m.tx - m.x, -(m.tz - m.z));  // ab 1.85 zurück zum Salz
    }
    // zur Zielrichtung drehen
    float d = m.targetYaw - m.yaw;
    while (d > PI) d -= 2 * PI;
    while (d < -PI) d += 2 * PI;
    // ab 2.06 der Geist dreht sich ruhig (er schwebt; schnelles Herumdrehen um den nahen Spieler sah wie Flackern aus)
    const float turn = (m.type == MOB_GHOST ? 2.2f : m.chaseT > 0.f ? 7.f : 3.f) * dt;
    m.yaw += std::max(-turn, std::min(turn, d));
    float want = walking ? mi.speed * (m.chaseT > 0.f ? 2.6f + 0.6f * m.rage : (m.panicT > 0.f ? 2.2f : 1.f)) : 0.f;  // jagende Ratte: ~3,2 Blöcke/s
    if (m.holdT > 0.f) { m.holdT -= dt; want = 0.f; }
    // ab 1.73 schwimmen: im Wasser langsamer, der Kopf bleibt über Wasser (ab 1.89 das Magmakrokodil ebenso in Lava)
    const bool ls = lavaSwimmer(m.type);
    auto swimIn = [&](int x, int y, int z) { return water(x, y, z) || (ls && lava(x, y, z)); };
    const int wfx = (int)std::floor(m.x), wfz = (int)std::floor(m.z);
    const bool feetWet = swimIn(wfx, (int)std::floor(m.y + 0.1f), wfz);
    const bool bodyWet = swimIn(wfx, (int)std::floor(m.y + std::min(1.2f, mi.height * mi.scale * 0.55f)), wfz);
    if (ls && m.chaseT <= 0.f && m.panicT <= 0.f && std::hypot(m.tx - m.x, m.tz - m.z) > 14.f && (m.tx != 0.f || m.tz != 0.f))
        m.targetYaw = std::atan2(m.tx - m.x, -(m.tz - m.z));  // ab 1.89 bleibt bei seinem Lavasee
    m.inWater = feetWet;
    if (feetWet) want *= 0.6f;
    m.speed += (want - m.speed) * std::min(1.f, dt * 6.f);
    float dx = std::sin(m.yaw) * m.speed * dt, dz = -std::cos(m.yaw) * m.speed * dt;
    // nicht freiwillig in Wasser/Lava und nicht über Kanten (mehr als 2 Blöcke tief) laufen. ab 1.73: wer den Spieler jagt oder
    // verfolgt, folgt ihm auch ins Wasser (nie in Lava) und springt dabei bis zu 3 Blöcke tief hinunter (vorher nur der Gruftschreiter)
    const bool hunting = m.chaseT > 0.f;
    if (m.speed > 0.05f && (m.onGround || feetWet)) {
        const float ax = m.x + std::sin(m.yaw) * (mi.radius + 0.35f), az = m.z - std::cos(m.yaw) * (mi.radius + 0.35f);
        const int fx = (int)std::floor(ax), fz = (int)std::floor(az), fy = (int)std::floor(m.y + 0.01f);
        // freier Fall vor dem Tier: so viele Zellen sind unter der nächsten Zelle frei (Wasser bremst den Sturz: zählt als Boden)
        auto freeBelow = [&](int k) { return !solid(fx, fy - k, fz) && !swimIn(fx, fy - k, fz); };
        const bool drop = freeBelow(1) && freeBelow(2) && freeBelow(3) && (!hunting || freeBelow(4)) && !(hunting && mobClimbs(m.type));  // ab 1.75 Spinnen springen auf der Jagd hinunter
        const bool wetAhead = ls ? (water(fx, fy, fz) || water(fx, fy - 1, fz)) : (liquid(fx, fy, fz) || liquid(fx, fy - 1, fz));
        const bool lavaAhead = !ls && (lava(fx, fy, fz) || lava(fx, fy - 1, fz));  // ab 1.89 das Magmakrokodil geht gern in die Lava
        if (lavaAhead || drop || (wetAhead && !hunting && !feetWet)) {
            m.targetYaw = m.yaw + PI * (0.6f + 0.8f * m.rnd());
            m.speed = 0.f;
            dx = dz = 0.f;
        }
    }
    bool blockedH = false;
    if (dx != 0.f) { if (!mobBlocked(solid, m.x + dx, m.y, m.z, mi.radius, mobColH(m.type))) m.x += dx; else blockedH = true; }
    if (dz != 0.f) { if (!mobBlocked(solid, m.x, m.y, m.z + dz, mi.radius, mobColH(m.type))) m.z += dz; else blockedH = true; }
    if (blockedH && mobClimbs(m.type) && walking) {  // ab 1.75 Spinne: an der Wand hochklettern (statt umzudrehen)
        m.climb = 0.25f;
        m.vy = mobInfo(m.type).scale > 1.5f ? 2.6f : 3.4f;
        m.onGround = false;
    } else if (blockedH && (m.onGround || feetWet)) {  // Stufe von einem Block: hochspringen (auch aus dem Wasser ans Ufer), sonst umdrehen
        // 7,2 Blöcke/s nach oben reichen bei 22 Blöcken/s² für gut 1,1 Blöcke Höhe: jedes Tier kommt einen Block hoch
        if (!mobBlocked(solid, m.x + dx * 4.f, m.y + 1.05f, m.z + dz * 4.f, mi.radius, mobColH(m.type))) m.vy = feetWet ? 7.6f : 7.2f;
        else m.targetYaw = m.yaw + PI * (0.5f + m.rnd());
    }
    // Schwerkraft; im Wasser Auftrieb, bis der Körper zur Hälfte herausschaut (ab 1.75: kletternde Spinnen halten sich an der Wand)
    const bool climbing = m.climb > 0.f;
    if (climbing) m.climb -= dt;
    if (climbing) { /* vy bleibt: gleichmäßig nach oben */ }
    else if (feetWet && bodyWet) m.vy = std::min(2.2f, m.vy + 26.f * dt);
    else if (feetWet) m.vy = std::max(-2.f, std::min(m.vy, 7.6f) - 10.f * dt);
    else m.vy = std::max(-30.f, m.vy - 22.f * dt);
    const float ny = m.y + m.vy * dt;
    if (mobBlocked(solid, m.x, ny, m.z, mi.radius, mobColH(m.type))) {
        if (m.vy < 0.f) {
            // ab 2.01 auf der obersten freien Höhe zwischen Ziel und Start aufsetzen. Vorher immer eine über dem Ziel: Bei großem
            // Zeitschritt (ferne Tiere werden seit 1.96 nur jeden 8. Takt bewegt) ging es in einem Schritt mehr als einen Block
            // tief, das Tier landete im Boden statt darauf und sank so Schritt für Schritt bis unter die Welt.
            float ly = std::floor(ny) + 1.f;
            while (ly < m.y && mobBlocked(solid, m.x, ly, m.z, mi.radius, mobColH(m.type))) ly += 1.f;
            m.y = std::min(ly, m.y);
            m.onGround = true;
        }
        m.vy = 0.f;
    } else {
        m.y = ny;
        m.onGround = false;
    }
    // Krabbe: langsam ein- bzw. ausgraben (halb sichtbar)
    const float sinkTo = (m.burrowT > 0.f && m.chaseT <= 0.f) ? 1.f : 0.f;
    m.sink += (sinkTo - m.sink) * std::min(1.f, dt * 2.5f);
    m.phase += m.speed * dt * mi.stride;
    if (climbing) m.phase += dt * 9.f;  // Beine bewegen sich beim Klettern
    if (mobClimbs(m.type)) m.pitch += ((climbing ? 1.25f : 0.f) - m.pitch) * std::min(1.f, dt * 10.f);  // kletternd: Kopf nach oben
    m.hurt = std::max(0.f, m.hurt - dt);
}

// ---------- Modell ----------
// Ein Teil = Quader (lokal, Füße in der Mitte bei y = 0, vorn = -Z) mit Kachel je Seite (+X, -X, +Y, -Y, +Z, -Z)
// und optionaler Drehung um einen Gelenkpunkt (Beine, Flügel, Schwanz).
// texel > 0: die Kachel wird nicht auf jede Fläche gestreckt, sondern mit fester Pixeldichte (Kachelpixel pro Block) aufgelegt.
// So bekommen kleine Teile (Borsten, Rückenschuppen) grobe Pixel wie der Rest statt einer winzigen, viel zu feinen Kachel.
// anchor (ab 1.42): 0 = Ausschnitt oben links (wie bisher), 1 = waagerecht mittig und unten bündig (Beine: Spitze/Fuß bleibt sichtbar),
// 2 = mittig
// yaw2 (ab 1.77): danach noch eine Drehung um die senkrechte Achse durch (qx, qz), z. B. Spinnenbeine nach vorn oder hinten
struct MobPart { Box b; int tile[6]; float px, py, pz; int axis; float angle; float texel = 0.f; int anchor = 0; bool flipU = false; float yaw2 = 0.f, qx = 0.f, qz = 0.f;
                 const float* mat = nullptr; };  // mat (ab 2.23, Tänze): fertige Lage des Teils im Modell (3x4, zeilenweise) statt der Gelenkwinkel

// ab 2.24 RAYTRACING: ULTRA: Ist g_rtBoxSink gesetzt, schreibt mobAddPart jeden Quader mit (Ecke o und die drei Kanten u, v, w
// in der Welt, dazu, was für die Lage in der Kachel nötig ist). Daraus werden die Schatten und Spiegelbilder der Tiere und
// Spieler (renderer.cpp, rtxCollectObjects). group = g_rtBoxGroup beim Mitschreiben (trennt mehrere Figuren).
struct RtBox { float o[3], u[3], v[3], w[3], dim[3], texel; int tile[6], anchor, group; bool flipU; };
inline std::vector<RtBox>* g_rtBoxSink = nullptr;
inline int g_rtBoxGroup = 0;

inline void mobAddPart(std::vector<Vertex>& V, const MobPart& p, const Mob& m, float sc, float roll, float light, float glow = 0.f) {
    static const float F[6][4][3] = {
        {{1,0,0},{1,1,0},{1,1,1},{1,0,1}}, {{0,0,1},{0,1,1},{0,1,0},{0,0,0}}, {{0,1,1},{1,1,1},{1,1,0},{0,1,0}},
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}, {{1,0,1},{1,1,1},{0,1,1},{0,0,1}}, {{0,0,0},{0,1,0},{1,1,0},{1,0,0}}};
    static const float SH[6] = {0.8f, 0.8f, 1.0f, 0.5f, 0.9f, 0.9f};
    const float inv = 1.f / ATLAS_N, e = 0.02f;
    const float ca = std::cos(p.angle), sa = std::sin(p.angle), cr = std::cos(roll), sr = std::sin(roll);
    const float cy = std::cos(-m.yaw), sy = std::sin(-m.yaw);
    const float cpt = std::cos(m.pitch), spt = std::sin(m.pitch), PIV = 0.6f;  // ab 1.61: ganzes Modell neigen (Goldadler im Flug)
    auto xf = [&](float x, float y, float z, float& ox, float& oy, float& oz) {
        if (p.mat) {  // ab 2.23 (Tänze): das Teil bringt seine fertige Lage mit
            const float* M = p.mat;
            const float tx = M[0] * x + M[1] * y + M[2] * z + M[3], ty = M[4] * x + M[5] * y + M[6] * z + M[7], tz = M[8] * x + M[9] * y + M[10] * z + M[11];
            x = tx; y = ty; z = tz;
        } else {
        // Gelenk drehen
        x -= p.px; y -= p.py; z -= p.pz;
        float nx = x, ny = y, nz = z;
        if (p.axis == 0) { ny = y * ca - z * sa; nz = y * sa + z * ca; }
        else if (p.axis == 1) { nx = x * ca + z * sa; nz = -x * sa + z * ca; }
        else if (p.axis == 2) { nx = x * ca - y * sa; ny = x * sa + y * ca; }
        x = nx + p.px; y = ny + p.py; z = nz + p.pz;
        if (p.yaw2 != 0.f) { const float c2 = std::cos(p.yaw2), s2 = std::sin(p.yaw2), dx = x - p.qx, dz = z - p.qz; x = p.qx + dx * c2 + dz * s2; z = p.qz - dx * s2 + dz * c2; }
        }
        if (spt != 0.f) { const float yy = y - PIV, zz = z; y = yy * cpt - zz * spt + PIV; z = yy * spt + zz * cpt; }
        // Watscheln (Neigung um die Längsachse), Größe, Blickrichtung, Weltposition
        const float rx = x * cr - y * sr, ry = x * sr + y * cr;
        x = rx * sc; y = ry * sc; z *= sc;
        ox = m.x + x * cy + z * sy;
        oz = m.z - x * sy + z * cy;
        oy = m.y + y - m.sink * 0.22f - (m.vanish > 0.f ? m.vanish : 0.f);  // eingegrabene Krabbe sitzt halb im Sand; Geist versinkt
    };
    if (g_rtBoxSink) {  // ab 2.24 (siehe RtBox)
        RtBox r;
        float ex[3], ey[3], ez[3];
        xf(p.b.x0, p.b.y0, p.b.z0, r.o[0], r.o[1], r.o[2]);
        xf(p.b.x1, p.b.y0, p.b.z0, ex[0], ex[1], ex[2]);
        xf(p.b.x0, p.b.y1, p.b.z0, ey[0], ey[1], ey[2]);
        xf(p.b.x0, p.b.y0, p.b.z1, ez[0], ez[1], ez[2]);
        for (int k = 0; k < 3; ++k) { r.u[k] = ex[k] - r.o[k]; r.v[k] = ey[k] - r.o[k]; r.w[k] = ez[k] - r.o[k]; }
        r.dim[0] = p.b.x1 - p.b.x0; r.dim[1] = p.b.y1 - p.b.y0; r.dim[2] = p.b.z1 - p.b.z0;
        for (int f = 0; f < 6; ++f) r.tile[f] = p.tile[f];
        r.texel = p.texel; r.anchor = p.anchor; r.flipU = p.flipU; r.group = g_rtBoxGroup;
        g_rtBoxSink->push_back(r);
    }
    for (int f = 0; f < 6; ++f) {
        const int t = p.tile[f];
        const float tx = float(t % ATLAS_N), ty = float(t / ATLAS_N);
        Vertex q[4];
        for (int k = 0; k < 4; ++k) {
            const float lx = F[f][k][0] > 0.5f ? p.b.x1 : p.b.x0, ly = F[f][k][1] > 0.5f ? p.b.y1 : p.b.y0, lz = F[f][k][2] > 0.5f ? p.b.z1 : p.b.z0;
            float cu, cv;
            if (f < 2)       { cu = F[f][k][2]; cv = 1.f - F[f][k][1]; }
            else if (f >= 4) { cu = F[f][k][0]; cv = 1.f - F[f][k][1]; }
            else             { cu = F[f][k][0]; cv = F[f][k][2]; }
            if (p.flipU) cu = 1.f - cu;
            if (p.texel > 0.f) {  // Ausschnitt passend zur Größe der Fläche (in Kachelpixeln), höchstens die ganze Kachel
                const float dx = p.b.x1 - p.b.x0, dy = p.b.y1 - p.b.y0, dz = p.b.z1 - p.b.z0;
                const float su = (f < 2 ? dz : dx) * p.texel / 16.f, sv = (f < 2 || f >= 4 ? dy : dz) * p.texel / 16.f;
                const float ku = std::min(1.f, su), kv = std::min(1.f, sv);
                if (p.anchor == 1) { cu = 0.5f - 0.5f * ku + cu * ku; cv = 1.f - kv + cv * kv; }
                else if (p.anchor == 2) { cu = 0.5f - 0.5f * ku + cu * ku; cv = 0.5f - 0.5f * kv + cv * kv; }
                else { cu *= ku; cv *= kv; }
            }
            float wx, wy, wz;
            xf(lx, ly, lz, wx, wy, wz);
            q[k] = Vertex{wx, wy, wz, (tx + e + cu * (1.f - 2 * e)) * inv, (ty + e + cv * (1.f - 2 * e)) * inv, SH[f] * light, glow, light};
        }
        V.insert(V.end(), {q[0], q[1], q[2], q[0], q[2], q[3]});
    }
}

// Teile, die ihre ganze Kachel behalten
inline bool coarseSkip(int type, int idx) {
    (void)idx;
    return (type == MOB_CRAB || type == MOB_SALTCRAB) && idx == 0;  // ab 1.42 auch Körper und Kopf von Skorpion und Krokodil grob; nur der Krabbenpanzer bleibt
}
// ab 1.65: die Teile (Quader) eines Tiers mit Gelenkwinkeln; das Spiel zeichnet sie als Instanzen auf der Grafikkarte,
// mobMesh baut daraus wie bisher Ecken (für Werkzeuge und Tests). P wird geleert.
inline void mobParts(const Mob& m, float time, std::vector<MobPart>& P, float& roll, float& glow, float torchLight = 0.f) {
    const MobInfo& mi = mobInfo(m.type);
    const float sw = std::sin(m.phase) * std::min(1.f, m.speed / std::max(0.01f, mi.speed)) * 0.7f;  // Beinschwung
    auto all = [](int t, int* o) { for (int i = 0; i < 6; ++i) o[i] = t; };
    auto part = [&](Box b, int tAll, float px = 0, float py = 0, float pz = 0, int axis = -1, float ang = 0.f) {
        MobPart p{b, {}, px, py, pz, axis, ang};
        all(tAll, p.tile);
        return p;
    };
    P.clear();
    roll = 0.f;
    glow = 0.f;
    if (m.type == MOB_WALKER) {  // ab 1.81 Basaltkoloss: aufrecht, breite Schultern, lange Arme, grüne Spalten im Brustkorb
        // m.mode: 0 gehen, 1 Ausholen (rechter Arm zurück), 2 Schritt und Schlag nach vorn (ab 1.82), 3 Erholen; m.modeT je Abschnitt ab 0
        auto bx = [&](Box b, int t, float px = 0, float py = 0, float pz = 0, int axis = -1, float ang = 0.f) { MobPart p = part(b, t, px, py, pz, axis, ang); p.texel = 16.f; return p; };
        const float legA = sw * 0.9f;
        const int T = TILE_WALKER0;
        MobPart legL = bx({-0.19f, 0.f, -0.08f, -0.03f, 0.80f, 0.08f}, T + 5, -0.11f, 0.80f, 0.f, 0, legA);
        MobPart legR = bx({0.03f, 0.f, -0.08f, 0.19f, 0.80f, 0.08f}, T + 5, 0.11f, 0.80f, 0.f, 0, -legA);
        P.push_back(legL); P.push_back(legR);
        P.push_back(bx({-0.20f, 0.78f, -0.11f, 0.20f, 0.94f, 0.11f}, T + 3));               // Becken
        MobPart chest = bx({-0.28f, 0.92f, -0.15f, 0.28f, 1.56f, 0.15f}, T + 3);           // Rumpf, vorn die Spalten
        chest.tile[5] = T + 2;
        chest.texel = 0.f;  // ab 1.88 das ganze Bild auf dem Rumpf: die Spalten sitzen mittig
        P.push_back(chest);
        // Kopf mit Gesicht (ganze Kachel auf der Vorderseite): grüne Augen, Brauenwulst, glühender Mundspalt
        MobPart head = bx({-0.17f, 1.50f, -0.26f, 0.17f, 1.84f, 0.06f}, T + 1);
        head.texel = 0.f;
        head.tile[5] = T + 0;
        P.push_back(head);
        // Arme: hängen lang herab und pendeln beim Gehen. Ausholen: rechter Arm weit nach hinten; Schlag: in einem Zug nach vorn
        // bis über die Waagerechte; danach sinkt er zurück. Die Schulterkruste sitzt auf dem Arm und dreht mit (kein Versatz).
        float aL = -legA * 0.7f, aR = legA * 0.7f;
        auto ease = [](float t) { t = std::min(1.f, std::max(0.f, t)); return t * t * (3.f - 2.f * t); };
        if (m.mode == 1) aR = -1.25f * ease(m.modeT / 0.55f);
        else if (m.mode == 2) aR = -1.25f + 3.0f * ease(m.modeT / 0.2f);
        else if (m.mode == 3) aR = 1.75f * (1.f - ease(m.modeT / 0.7f));
        const float SX = 0.38f, SY = 1.44f;  // Schultergelenk
        P.push_back(bx({-0.46f, 0.36f, -0.08f, -0.30f, 1.44f, 0.08f}, T + 4, -SX, SY, 0.f, 0, aL));
        P.push_back(bx({-0.49f, 0.24f, -0.11f, -0.27f, 0.44f, 0.11f}, T + 7, -SX, SY, 0.f, 0, aL));  // Faust
        P.push_back(bx({-0.50f, 1.32f, -0.16f, -0.26f, 1.60f, 0.16f}, T + 6, -SX, SY, 0.f, 0, aL));  // Schulter
        P.push_back(bx({0.30f, 0.36f, -0.08f, 0.46f, 1.44f, 0.08f}, T + 4, SX, SY, 0.f, 0, aR));
        P.push_back(bx({0.27f, 0.24f, -0.11f, 0.49f, 0.44f, 0.11f}, T + 7, SX, SY, 0.f, 0, aR));
        P.push_back(bx({0.26f, 1.32f, -0.16f, 0.50f, 1.60f, 0.16f}, T + 6, SX, SY, 0.f, 0, aR));
        glow = 0.f;
    } else if (m.type == MOB_WARDEN) {  // ab 1.85 Basaltkönig: Körper des Basaltkolosses, breiter und massiger, statt des Gesichts
        // das grüne Auge des Glimmauges; drei Scherben kreisen um den Kopf. m.mode wie beim Basaltkoloss, 4 = Nebelkugeln laden
        auto bx = [&](Box b, int t, float px = 0, float py = 0, float pz = 0, int axis = -1, float ang = 0.f) {
            const float W = 1.35f;  // breiter
            b.x0 *= W; b.x1 *= W; b.z0 *= 1.15f; b.z1 *= 1.15f; px *= W;
            MobPart p = part(b, t, px, py, pz, axis, ang); p.texel = 16.f; return p;
        };
        const float legA = sw * 0.7f;
        const int T = TILE_WALKER0;
        P.push_back(bx({-0.21f, 0.f, -0.09f, -0.02f, 0.80f, 0.09f}, T + 5, -0.11f, 0.80f, 0.f, 0, legA));
        P.push_back(bx({0.02f, 0.f, -0.09f, 0.21f, 0.80f, 0.09f}, T + 5, 0.11f, 0.80f, 0.f, 0, -legA));
        P.push_back(bx({-0.22f, 0.78f, -0.12f, 0.22f, 0.95f, 0.12f}, T + 3));                // Becken
        MobPart chest = bx({-0.30f, 0.92f, -0.17f, 0.30f, 1.58f, 0.17f}, T + 3);            // Rumpf mit glühenden Spalten
        chest.tile[5] = T + 2;
        chest.texel = 0.f;  // ab 1.88 das ganze Bild auf dem Rumpf: die Spalten sitzen mittig
        P.push_back(chest);
        MobPart head = bx({-0.17f, 1.52f, -0.24f, 0.17f, 1.84f, 0.08f}, T + 1);
        head.texel = 0.f;
        head.tile[5] = TILE_EYE0 + 0;  // das Auge als Gesicht
        P.push_back(head);
        float aL = -legA * 0.7f, aR = legA * 0.7f;
        auto ease = [](float t) { t = std::min(1.f, std::max(0.f, t)); return t * t * (3.f - 2.f * t); };
        if (m.mode == 1) aR = -1.25f * ease(m.modeT / 0.7f);
        else if (m.mode == 2) aR = -1.25f + 3.0f * ease(m.modeT / 0.22f);
        else if (m.mode == 3) aR = 1.75f * (1.f - ease(m.modeT / 0.8f));
        else if (m.mode == 4) { const float k = ease(m.modeT / 0.5f); aL = -1.1f * k; aR = -1.1f * k; }  // beide Arme heben sich zum Kopf
        const float SX = 0.38f, SY = 1.44f;
        P.push_back(bx({-0.47f, 0.34f, -0.09f, -0.30f, 1.44f, 0.09f}, T + 4, -SX, SY, 0.f, 0, aL));
        P.push_back(bx({-0.50f, 0.20f, -0.12f, -0.27f, 0.44f, 0.12f}, T + 7, -SX, SY, 0.f, 0, aL));
        P.push_back(bx({-0.52f, 1.30f, -0.18f, -0.25f, 1.62f, 0.18f}, T + 6, -SX, SY, 0.f, 0, aL));
        P.push_back(bx({0.30f, 0.34f, -0.09f, 0.47f, 1.44f, 0.09f}, T + 4, SX, SY, 0.f, 0, aR));
        P.push_back(bx({0.27f, 0.20f, -0.12f, 0.50f, 0.44f, 0.12f}, T + 7, SX, SY, 0.f, 0, aR));
        P.push_back(bx({0.25f, 1.30f, -0.18f, 0.52f, 1.62f, 0.18f}, T + 6, SX, SY, 0.f, 0, aR));
        // Scherben des Glimmauges kreisen um den Kopf (beim Laden enger und schneller)
        const float tight = m.mode == 4 ? std::min(1.f, m.modeT / 0.5f) : 0.f;
        const float rad = 0.36f - 0.12f * tight, spin = time * (1.2f + 3.f * tight) + m.phase;
        for (int k = 0; k < 3; ++k) {
            const float a = spin + float(k) * 2.0943951f;
            const float sx = std::cos(a) * rad, sz = std::sin(a) * rad;
            MobPart sh = part({sx - 0.07f, 1.86f - 0.035f, sz - 0.03f, sx + 0.07f, 1.86f + 0.035f, sz + 0.03f}, TILE_EYE0 + 2, sx, 1.86f, sz, 1, -a);
            sh.texel = 32.f;
            P.push_back(sh);
        }
        glow = 0.2f;
    } else if (m.type == MOB_EYE) {  // ab 1.81 Glimmauge: grüner Kern mit Pupille (vorn), drei Scherben kreisen; vor dem Schuss eng am Kern
        const float c = 0.62f, r = 0.24f;
        MobPart core = part({-r, c - r, -r, r, c + r, r}, TILE_EYE0 + 1);
        core.tile[5] = TILE_EYE0 + 0;
        P.push_back(core);
        const float tight = m.mode == 1 ? std::min(1.f, m.modeT / 0.5f) : 0.f;
        const float rad = 0.62f - 0.30f * tight, spin = time * (1.6f + 3.f * tight) + m.phase;
        for (int k = 0; k < 3; ++k) {
            const float a = spin + float(k) * 2.0943951f;
            const float sx = std::cos(a) * rad, sy = c + std::sin(a) * rad;
            MobPart sh = part({sx - 0.17f, sy - 0.09f, -0.06f, sx + 0.17f, sy + 0.09f, 0.06f}, TILE_EYE0 + 2, sx, sy, 0.f, 2, a + 1.5707963f);
            sh.texel = 32.f;
            P.push_back(sh);
        }
        glow = 0.35f;
    } else if (m.type == MOB_BOAR) {  // Wildschwein nach der Vorlage: Texturen je Seite von Kopf und Körper, Rüssel, Hauer, Borstenkamm
        MobPart body = part({-0.30f, 0.36f, -0.50f, 0.30f, 0.92f, 0.50f}, TILE_BR_SIDE);
        body.tile[0] = TILE_BR_SIDE2;
        body.tile[2] = TILE_BR_TOP;
        body.tile[3] = TILE_BR_BOT;
        body.tile[4] = TILE_BR_BACK;
        body.tile[5] = TILE_BR_FRONT;
        P.push_back(body);
        MobPart head = part({-0.24f, 0.42f, -0.88f, 0.24f, 0.88f, -0.48f}, TILE_BR_HLEFT);  // Seiten: Auge und Hauer vorn
        head.tile[2] = TILE_BR_HTOP;
        head.tile[3] = TILE_BR_HBOT;
        head.tile[4] = TILE_BR_HBACK;
        head.tile[5] = TILE_BR_HFRONT;
        P.push_back(head);
        MobPart snout = part({-0.13f, 0.47f, -0.98f, 0.13f, 0.65f, -0.88f}, TILE_BR_PINK);  // Rüssel mit Nasenlöchern
        snout.tile[5] = TILE_BR_SNOUT;
        P.push_back(snout);
        P.push_back(part({-0.19f, 0.46f, -0.97f, -0.13f, 0.63f, -0.90f}, TILE_BR_TUSK));  // Hauer neben dem Rüssel (unter den Augen)
        P.push_back(part({0.13f, 0.46f, -0.97f, 0.19f, 0.63f, -0.90f}, TILE_BR_TUSK));
        for (int e = -1; e <= 1; e += 2) {  // Ohren (grobe Pixel)
            MobPart ear = part({e < 0 ? -0.28f : 0.16f, 0.84f, -0.62f, e < 0 ? -0.16f : 0.28f, 0.98f, -0.55f}, TILE_BR_HBACK);
            ear.texel = 16.f;
            P.push_back(ear);
        }
        static const float MH[8] = {0.10f, 0.16f, 0.12f, 0.20f, 0.14f, 0.18f, 0.11f, 0.07f};  // Borstenkamm über Kopf und Rücken
        for (int i = 0; i < 8; ++i) {
            const float z0 = -0.82f + 0.14f * i, top = (z0 < -0.48f ? 0.88f : 0.92f);
            MobPart br = part({-0.07f, top - 0.02f, z0, 0.07f, top + MH[i], z0 + 0.13f}, TILE_ANTLER);
            br.texel = 16.f;  // grobe Pixel wie beim Körper
            P.push_back(br);
        }
        const float ts = std::sin(time * 3.f + m.phase) * 0.35f;  // Ringelschwänzchen pendelt
        MobPart tail = part({-0.035f, 0.60f, 0.50f, 0.035f, 0.86f, 0.56f}, TILE_ANTLER, 0.f, 0.86f, 0.53f, 2, ts);
        tail.texel = 16.f;
        P.push_back(tail);
        const float lx[2] = {-0.17f, 0.17f}, lz[2] = {-0.33f, 0.33f};
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {  // kurze, kräftige Beine mit dunklen Hufen (diagonal gegengleich)
                const float a = ((i + j) % 2 == 0 ? 1.f : -1.f) * sw;
                P.push_back(part({lx[i] - 0.09f, 0.f, lz[j] - 0.09f, lx[i] + 0.09f, 0.40f, lz[j] + 0.09f}, TILE_BR_LEG, lx[i], 0.40f, lz[j], 0, a));
            }
    } else if (m.type == MOB_CROC) {  // Magmakrokodil: flach und lang, dunkle Schuppen mit glühenden Rissen, leuchtet leicht
        glow = 0.35f;
        MobPart body = part({-0.30f, 0.18f, -0.55f, 0.30f, 0.50f, 0.55f}, TILE_CR_SIDE);
        body.tile[2] = TILE_CR_TOP;
        body.tile[3] = TILE_CR_BELLY;
        P.push_back(body);
        for (int i = 0; i < 4; ++i) {  // Rückenhöcker: grobe Pixel (feste Pixeldichte statt der ganzen Kachel)
            MobPart rd = part({-0.12f, 0.50f, -0.45f + 0.26f * i, 0.12f, 0.58f, -0.33f + 0.26f * i}, TILE_CR_TOP);
            rd.texel = 16.f;
            P.push_back(rd);
        }
        MobPart head = part({-0.22f, 0.20f, -1.05f, 0.22f, 0.44f, -0.55f}, TILE_CR_SIDE);  // lange Schnauze
        head.tile[2] = TILE_CR_TOP;
        head.tile[3] = TILE_CR_BELLY;
        head.tile[5] = TILE_CR_FACE;
        P.push_back(head);
        P.push_back(part({-0.20f, 0.44f, -0.72f, -0.10f, 0.52f, -0.62f}, TILE_MOB_ORANGE));  // Augen
        P.push_back(part({0.10f, 0.44f, -0.72f, 0.20f, 0.52f, -0.62f}, TILE_MOB_ORANGE));
        const float ts = std::sin(m.phase * 0.5f + time * 1.5f) * 0.18f;  // Schwanz schwingt
        MobPart t1 = part({-0.22f, 0.22f, 0.55f, 0.22f, 0.44f, 0.98f}, TILE_CR_TAIL, 0.f, 0.32f, 0.55f, 1, ts);
        t1.tile[2] = TILE_CR_TOP;
        P.push_back(t1);
        P.push_back(part({-0.15f, 0.24f, 0.96f, 0.15f, 0.39f, 1.38f}, TILE_CR_TAIL, 0.f, 0.32f, 0.55f, 1, ts * 1.6f));
        P.push_back(part({-0.08f, 0.26f, 1.36f, 0.08f, 0.34f, 1.78f}, TILE_CR_TAIL, 0.f, 0.32f, 0.55f, 1, ts * 2.2f));
        const float lx[2] = {-0.36f, 0.36f}, lz[2] = {-0.36f, 0.36f};
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {  // kurze, seitlich abstehende Beine
                const float a = ((i + j) % 2 == 0 ? 1.f : -1.f) * sw;
                const float x0 = i == 0 ? -0.48f : 0.28f, x1 = i == 0 ? -0.28f : 0.48f;
                P.push_back(part({x0, 0.f, lz[j] - 0.09f, x1, 0.26f, lz[j] + 0.09f}, TILE_CR_LEG, lx[i], 0.26f, lz[j], 0, a));
            }
    } else if (m.type == MOB_CRYPT) {  // Gruftschreiter nach der Vorlage: Skelett mit Helm, Lederfetzen und Eisenschwert
        // Teile in Originalpixeln (16 je Block, Ausschnitt oben links der Kachel): Kopf 8x8, Rumpf 8x12x4, Arme und Beine 4x12x4
        auto limb = [&](Box b, int f, int bk, int sd, float px, float py, float pz, float ang) {
            MobPart p = part(b, sd, px, py, pz, 0, ang);
            p.tile[5] = f; p.tile[4] = bk;
            p.texel = 16.f;
            return p;
        };
        MobPart body = part({-0.25f, 0.75f, -0.125f, 0.25f, 1.50f, 0.125f}, TILE_GS_ARM_S);
        body.tile[5] = TILE_GS_BODY_F; body.tile[4] = TILE_GS_BODY_B; body.tile[2] = TILE_GS_BODY_F; body.tile[3] = TILE_GS_BODY_F;
        body.texel = 16.f;
        P.push_back(body);
        MobPart head = part({-0.25f, 1.50f, -0.25f, 0.25f, 2.00f, 0.25f}, TILE_GS_HEAD_S);
        head.tile[5] = TILE_GS_HEAD_F; head.tile[4] = TILE_GS_HEAD_B; head.tile[2] = TILE_GS_HEAD_T; head.tile[3] = TILE_GS_HEAD_T;
        head.texel = 16.f;
        P.push_back(head);
        const float legA = sw * 1.1f;
        P.push_back(limb({-0.25f, 0.f, -0.125f, 0.f, 0.75f, 0.125f}, TILE_GS_LEG_F, TILE_GS_LEG_B, TILE_GS_LEG_S, -0.125f, 0.75f, 0.f, legA));
        P.push_back(limb({0.f, 0.f, -0.125f, 0.25f, 0.75f, 0.125f}, TILE_GS_LEG_F, TILE_GS_LEG_B, TILE_GS_LEG_S, 0.125f, 0.75f, 0.f, -legA));
        // linker Arm schwingt beim Gehen, rechter Arm hält das Schwert nach vorn und holt beim Angriff aus
        P.push_back(limb({-0.50f, 0.75f, -0.125f, -0.25f, 1.50f, 0.125f}, TILE_GS_ARM_F, TILE_GS_ARM_B, TILE_GS_ARM_S, -0.375f, 1.40f, 0.f, -legA * 0.8f));
        const float atk = m.attackCD > 0.6f ? std::sin((1.f - m.attackCD) / 0.4f * 3.14159265f) : 0.f;  // Schlag in den ersten 0,4 s
        const float armA = 0.55f + 1.0f * atk;  // positiver Winkel: Arm nach vorn
        P.push_back(limb({0.25f, 0.75f, -0.125f, 0.50f, 1.50f, 0.125f}, TILE_GS_ARM_F, TILE_GS_ARM_B, TILE_GS_ARM_S, 0.375f, 1.40f, 0.f, armA));
        // Eisenschwert in der rechten Hand (ab 1.45 das echte Eisenschwert-Bild): dünne Platte in der Ebene des Arms, der Griff
        // (Bild unten links) liegt in der Hand, die Spitze zeigt nach vorn oben; dreht mit dem Arm
        MobPart sword = part({0.372f, 0.70f, -0.62f, 0.378f, 1.42f, 0.10f}, TILE_ITEM0 + 51 /* IRON_SWORD */, 0.375f, 1.40f, 0.f, 0, armA);
        sword.flipU = true;  // Bild-u läuft sonst nach hinten (+Z)
        P.push_back(sword);
    } else if (skinHumanoid(m.type)) {  // ab 1.72 Mumie, ab 1.73 Troll und Yeti: Körper wie der Gruftschreiter, Teile aus der Hauttextur
        const int T0 = m.type == MOB_MUMMY ? TILE_MM_HEAD_F : (m.type == MOB_TROLL ? TILE_TR0 : TILE_YT0);  // gleiche Reihenfolge (SKN_*)
        auto limb = [&](Box b, int f, int bk, int sd, float px, float py, float pz, float ang) {
            MobPart p = part(b, sd, px, py, pz, 0, ang);
            p.tile[5] = f; p.tile[4] = bk;
            p.texel = 16.f;
            return p;
        };
        MobPart body = part({-0.25f, 0.75f, -0.125f, 0.25f, 1.50f, 0.125f}, T0 + SKN_ARM_S);
        body.tile[5] = T0 + SKN_BODY_F; body.tile[4] = T0 + SKN_BODY_B; body.tile[2] = T0 + SKN_BODY_F; body.tile[3] = T0 + SKN_BODY_F;
        body.texel = 16.f;
        P.push_back(body);
        MobPart head = part({-0.25f, 1.50f, -0.25f, 0.25f, 2.00f, 0.25f}, T0 + SKN_HEAD_S);
        head.tile[5] = T0 + SKN_HEAD_F; head.tile[4] = T0 + SKN_HEAD_B; head.tile[2] = T0 + SKN_HEAD_T; head.tile[3] = T0 + SKN_HEAD_T;
        head.texel = 16.f;
        P.push_back(head);
        const bool mummy = m.type == MOB_MUMMY;
        const float legA = sw * (mummy ? 0.8f : 1.0f);  // Mumie: kurze, schlurfende Schritte
        P.push_back(limb({-0.25f, 0.f, -0.125f, 0.f, 0.75f, 0.125f}, T0 + SKN_LEG_F, T0 + SKN_LEG_B, T0 + SKN_LEG_S, -0.125f, 0.75f, 0.f, legA));
        P.push_back(limb({0.f, 0.f, -0.125f, 0.25f, 0.75f, 0.125f}, T0 + SKN_LEG_F, T0 + SKN_LEG_B, T0 + SKN_LEG_S, 0.125f, 0.75f, 0.f, -legA));
        const float atk = m.attackCD > 0.6f ? std::sin((1.f - m.attackCD) / 0.4f * 3.14159265f) : 0.f;
        float armL, armR;
        if (mummy) {  // Arme waagerecht nach vorn (wie in den Filmen), leicht gegeneinander wippend; beim Angriff kurz nach unten schlagend
            const float bob = 0.06f * std::sin(time * 2.2f + m.phase);
            const float armA = 1.50f - 0.55f * atk;
            armL = armA + bob; armR = armA - bob;
        } else if (m.type == MOB_TROLL) {  // Troll: lange, schwere Arme pendeln beim Stapfen; zum Angriff holt er mit beiden aus und schlägt zu
            armL = -legA * 0.9f + 0.15f + 1.7f * atk; armR = legA * 0.9f + 0.15f + 1.7f * atk;
        } else {  // Yeti: Arme halb erhoben (drohend), beim Angriff hoch und nach vorn
            const float bob = 0.08f * std::sin(time * 3.0f + m.phase);
            armL = 0.55f - legA * 0.5f + bob + 1.2f * atk; armR = 0.55f + legA * 0.5f - bob + 1.2f * atk;
        }
        P.push_back(limb({-0.50f, 0.75f, -0.125f, -0.25f, 1.50f, 0.125f}, T0 + SKN_ARM_F, T0 + SKN_ARM_B, T0 + SKN_ARM_S, -0.375f, 1.40f, 0.f, armL));
        P.push_back(limb({0.25f, 0.75f, -0.125f, 0.50f, 1.50f, 0.125f}, T0 + SKN_ARM_F, T0 + SKN_ARM_B, T0 + SKN_ARM_S, 0.375f, 1.40f, 0.f, armR));
    } else if (m.type == MOB_FOX || m.type == MOB_RFOX || m.type == MOB_SFOX) {  // ab 2.06 auch der Schneefuchs (weißes Fell)  // Rubinfuchs nach der Vorlage: rotes Fell, helle Brust und Schnauze, dunkle Pfoten, Schwanz mit heller Spitze
        const size_t foxFirst = P.size();  // ab 1.89: der Fuchs im Rosthain bekommt dieselben Teile in Fuchsfarben
        MobPart body = part({-0.17f, 0.38f, -0.44f, 0.17f, 0.70f, 0.42f}, TILE_FX_SIDE);
        body.tile[2] = TILE_FX_TOP;
        body.tile[3] = TILE_FX_CHEST;
        body.tile[4] = TILE_FX_TOP;
        body.tile[5] = TILE_FX_CHEST;
        P.push_back(body);
        MobPart head = part({-0.19f, 0.55f, -0.74f, 0.19f, 0.90f, -0.42f}, TILE_FX_HSIDE);
        head.tile[2] = TILE_FX_TOP;
        head.tile[3] = TILE_FX_CHEST;
        head.tile[5] = TILE_FX_FACE;
        P.push_back(head);
        MobPart snout = part({-0.07f, 0.56f, -0.83f, 0.07f, 0.67f, -0.74f}, TILE_FX_CHEST);  // helle Schnauze
        snout.tile[5] = TILE_MOB_DARK;   // schwarze Nase vorn
        snout.texel = 16.f;
        P.push_back(snout);
        for (int e = -1; e <= 1; e += 2) {  // spitze Ohren, innen rosa
            MobPart ear = part({e < 0 ? -0.18f : 0.06f, 0.90f, -0.60f, e < 0 ? -0.06f : 0.18f, 1.08f, -0.53f}, TILE_FX_EAR);
            ear.texel = 16.f;
            P.push_back(ear);
        }
        const float ts = std::sin(m.phase * 0.6f + time * 2.2f) * 0.25f;
        MobPart tail = part({-0.09f, 0.50f, 0.40f, 0.09f, 0.69f, 0.84f}, TILE_FX_TAIL, 0.f, 0.62f, 0.40f, 1, ts);  // buschiger Schwanz
        tail.tile[2] = TILE_FX_TAIL;
        tail.tile[4] = TILE_FX_TIP;
        P.push_back(tail);
        const float lx[2] = {-0.10f, 0.10f}, lz[2] = {-0.32f, 0.30f};
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {
                const float a = ((i + j) % 2 == 0 ? 1.f : -1.f) * sw;
                P.push_back(part({lx[i] - 0.055f, 0.f, lz[j] - 0.055f, lx[i] + 0.055f, 0.40f, lz[j] + 0.055f}, TILE_FX_LEG, lx[i], 0.40f, lz[j], 0, a));
            }
        if (m.type == MOB_RFOX)
            for (size_t k = foxFirst; k < P.size(); ++k)
                for (int& t : P[k].tile) if (t >= TILE_FX_FACE && t <= TILE_FX_TIP) t += TILE_RFX0 - TILE_FX_FACE;
        if (m.type == MOB_SFOX)
            for (size_t k = foxFirst; k < P.size(); ++k)
                for (int& t : P[k].tile) if (t >= TILE_FX_FACE && t <= TILE_FX_TIP) t += TILE_SFX0 - TILE_FX_FACE;
    } else if (m.type == MOB_LYNX) {  // Azurluchs nach der Vorlage (ab 1.52): blaugrau gesprenkelt, helle Brust, Pinselohren, kurzer Stummelschwanz
        MobPart body = part({-0.18f, 0.46f, -0.44f, 0.18f, 0.80f, 0.42f}, TILE_LX_SIDE);
        body.tile[2] = TILE_LX_TOP;
        body.tile[3] = TILE_LX_CHEST;
        body.tile[4] = TILE_LX_TOP;
        body.tile[5] = TILE_LX_CHEST;
        P.push_back(body);
        MobPart head = part({-0.20f, 0.62f, -0.76f, 0.20f, 1.00f, -0.42f}, TILE_LX_HSIDE);
        head.tile[2] = TILE_LX_TOP;
        head.tile[3] = TILE_LX_CHEST;
        head.tile[5] = TILE_LX_FACE;
        P.push_back(head);
        for (int e = -1; e <= 1; e += 2) {  // spitze Ohren mit dunklen Pinseln, innen rosa
            MobPart ear = part({e < 0 ? -0.19f : 0.07f, 1.00f, -0.62f, e < 0 ? -0.07f : 0.19f, 1.24f, -0.55f}, TILE_LX_EAR);
            P.push_back(ear);
        }
        const float ts = std::sin(m.phase * 0.6f + time * 2.2f) * 0.20f;
        MobPart tail = part({-0.07f, 0.66f, 0.40f, 0.07f, 0.80f, 0.62f}, TILE_LX_TAIL, 0.f, 0.74f, 0.40f, 1, ts);  // kurzer Schwanz
        tail.tile[2] = TILE_LX_TAIL;
        tail.tile[4] = TILE_LX_TIP;
        P.push_back(tail);
        const float lx[2] = {-0.11f, 0.11f}, lz[2] = {-0.32f, 0.30f};
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {
                const float a = ((i + j) % 2 == 0 ? 1.f : -1.f) * sw;
                P.push_back(part({lx[i] - 0.06f, 0.f, lz[j] - 0.06f, lx[i] + 0.06f, 0.48f, lz[j] + 0.06f}, TILE_LX_LEG, lx[i], 0.48f, lz[j], 0, a));
            }
    } else if (m.type == MOB_GHOST) {  // Geist nach der Vorlage (ab 1.53): Kopfwürfel über einem Körper aus Fransen, schwebt und wiegt sich
        const float hover = 0.35f + 0.06f * std::sin(time * 2.1f + m.phase * 0.3f + float(m.rng % 13));
        const float lean = std::sin(time * 1.3f + float(m.rng % 7)) * 0.06f;
        MobPart body = part({-0.26f, hover, -0.26f, 0.26f, hover + 0.92f, 0.26f}, TILE_GH_BL, 0.f, hover + 0.92f, 0.f, 0, lean);
        body.tile[0] = TILE_GH_BR; body.tile[1] = TILE_GH_BL; body.tile[2] = TILE_GH_BT; body.tile[3] = TILE_GH_BD;
        body.tile[4] = TILE_GH_BB; body.tile[5] = TILE_GH_BF;
        P.push_back(body);
        MobPart head = part({-0.30f, hover + 0.90f, -0.30f, 0.30f, hover + 1.50f, 0.30f}, TILE_GH_HL);
        head.tile[0] = TILE_GH_HR; head.tile[1] = TILE_GH_HL; head.tile[2] = TILE_GH_HT; head.tile[3] = TILE_GH_HD;
        head.tile[4] = TILE_GH_HB; head.tile[5] = TILE_GH_HF;
        P.push_back(head);
        for (int k = 0; k < 4; ++k) {  // kleine Fetzen, die um den Körper nach unten treiben
            const float ph = std::fmod(time * 0.35f + float(k) * 0.25f + float(m.rng % 17) * 0.05f, 1.f);
            const float a = float(k) * 1.7f + float(m.rng % 5), r = 0.34f + 0.06f * float(k % 2);
            // ab 2.06: wachsen oben aus dem Nichts und schrumpfen unten wieder weg, statt am Ende des Wegs zurückzuspringen
            const float grow = std::sin(ph * 3.14159265f);
            const float cx = std::cos(a) * r, cz = std::sin(a) * r, cy = hover + 1.0f - ph * 1.0f, s = (0.045f + 0.015f * float(k % 2)) * grow;
            if (s < 0.008f) continue;
            P.push_back(part({cx - s, cy - s, cz - s, cx + s, cy + s, cz + s}, TILE_GH_BT));
        }
    } else if (m.type == MOB_CRAB || m.type == MOB_SALTCRAB) {  // Krabbe nach der Vorlage: flacher Panzer, Stielaugen, zwei große Scheren, je Seite drei Beine
        // ab 1.85 Salzkrabbe: dasselbe Modell mit salzweißen Kacheln
        const bool sc = m.type == MOB_SALTCRAB;
        const int CB_SIDE = sc ? TILE_SALC_SIDE : TILE_CB_SIDE, CB_TOP = sc ? TILE_SALC_TOP : TILE_CB_TOP, CB_UNDER = sc ? TILE_SALC_UNDER : TILE_CB_UNDER,
                  CB_FRONT = sc ? TILE_SALC_FRONT : TILE_CB_FRONT, CB_EYE = sc ? TILE_SALC_EYE : TILE_CB_EYE, CB_ARM = sc ? TILE_SALC_ARM : TILE_CB_ARM,
                  CB_CLAW = sc ? TILE_SALC_CLAW : TILE_CB_CLAW, CB_LEG = sc ? TILE_SALC_LEG : TILE_CB_LEG;
        MobPart body = part({-0.32f, 0.14f, -0.26f, 0.32f, 0.36f, 0.26f}, CB_SIDE);
        body.tile[2] = CB_TOP;
        body.tile[3] = CB_UNDER;
        body.tile[5] = CB_FRONT;
        P.push_back(body);
        for (int e = -1; e <= 1; e += 2) {
            const float sx = float(e);
            auto bx = [&](float x0, float y0, float z0, float x1, float y1, float z1) { return Box{std::min(sx * x0, sx * x1), y0, z0, std::max(sx * x0, sx * x1), y1, z1}; };
            MobPart eye = part(bx(0.09f, 0.36f, -0.25f, 0.17f, 0.47f, -0.17f), CB_EYE);  // Stielauge
            P.push_back(eye);
            const float cl = std::sin(time * 3.f + m.phase + sx) * 0.12f;  // Scheren bewegen sich leicht
            MobPart arm = part(bx(0.26f, 0.18f, -0.42f, 0.40f, 0.29f, -0.18f), CB_ARM, sx * 0.33f, 0.23f, -0.20f, 1, -sx * cl);
            P.push_back(arm);
            MobPart claw = part(bx(0.25f, 0.12f, -0.60f, 0.42f, 0.30f, -0.40f), CB_CLAW, sx * 0.33f, 0.23f, -0.20f, 1, -sx * cl);
            claw.tile[5] = CB_CLAW;
            P.push_back(claw);
            for (int k = 0; k < 3; ++k) {  // Beine: waagerechtes Stück nach außen, dann nach unten (orange Spitzen)
                const float zc = -0.13f + 0.15f * k;
                const float a = ((k + (e > 0 ? 1 : 0)) % 2 == 0 ? 1.f : -1.f) * sw * 0.6f;
                MobPart up = part(bx(0.30f, 0.20f, zc - 0.035f, 0.50f, 0.27f, zc + 0.035f), CB_LEG, sx * 0.32f, 0.23f, zc, 1, a);
                P.push_back(up);
                MobPart dn = part(bx(0.46f, 0.f, zc - 0.035f, 0.53f, 0.25f, zc + 0.035f), CB_LEG, sx * 0.32f, 0.23f, zc, 1, a);
                P.push_back(dn);  // ganze Kachel: unten die orange Spitze
            }
        }
    } else if (m.type == MOB_PENGUIN) {
        roll = std::sin(m.phase) * 0.10f * std::min(1.f, m.speed / mi.speed);  // watscheln
        MobPart body = part({-0.22f, 0.12f, -0.18f, 0.22f, 0.80f, 0.18f}, TILE_PG_BACK);
        body.tile[5] = TILE_PG_BELLY;
        P.push_back(body);
        MobPart head = part({-0.17f, 0.80f, -0.16f, 0.17f, 1.10f, 0.16f}, TILE_PG_BACK);
        head.tile[5] = TILE_PG_FACE;
        P.push_back(head);
        P.push_back(part({-0.05f, 0.85f, -0.28f, 0.05f, 0.93f, -0.16f}, TILE_MOB_ORANGE));    // Schnabel
        const float flap = 0.15f + std::fabs(sw) * 0.5f;
        P.push_back(part({-0.27f, 0.30f, -0.10f, -0.22f, 0.76f, 0.10f}, TILE_PG_WING, -0.22f, 0.76f, 0.f, 2, -flap));  // Flügel
        P.push_back(part({0.22f, 0.30f, -0.10f, 0.27f, 0.76f, 0.10f}, TILE_PG_WING, 0.22f, 0.76f, 0.f, 2, flap));
        P.push_back(part({-0.14f, 0.f, -0.25f, -0.02f, 0.12f, 0.04f}, TILE_PG_FEET, -0.08f, 0.12f, 0.f, 0, sw));        // Füße
        P.push_back(part({0.02f, 0.f, -0.25f, 0.14f, 0.12f, 0.04f}, TILE_PG_FEET, 0.08f, 0.12f, 0.f, 0, -sw));
    } else if (m.type == MOB_EAGLE) {  // Goldadler nach der Vorlage (ab 1.61): goldgelbes Gefieder, helle Brust, dunkler Hakenschnabel
        // Modell aufrecht (sitzend); im Flug neigt m.pitch den ganzen Vogel nach vorn, die Flügel sind dann ausgebreitet und schlagen
        auto tex = [](MobPart p) { p.texel = 16.f; p.anchor = 2; return p; };
        MobPart body = part({-0.22f, 0.36f, -0.20f, 0.22f, 0.94f, 0.20f}, TILE_EG_BODY);
        body.tile[5] = TILE_EG_BIB;     // vorn: helle Brust oben, gelber Bauch unten
        body.tile[3] = TILE_EG_CHEST;
        P.push_back(body);
        MobPart head = part({-0.17f, 0.90f, -0.22f, 0.17f, 1.20f, 0.10f}, TILE_EG_HEADS);
        head.tile[5] = TILE_EG_HEADF; head.tile[2] = TILE_EG_HEADT; head.tile[4] = TILE_EG_HEADT; head.tile[3] = TILE_EG_CHEST;
        P.push_back(head);
        for (int k = 0; k < 3; ++k) {  // zerzauste Haube hinten am Kopf
            const float x0 = -0.11f + 0.075f * k;
            P.push_back(tex(part({x0, 1.17f, -0.02f + 0.03f * (k % 2), x0 + 0.07f, 1.28f + 0.03f * (k == 1), 0.10f}, TILE_EG_HEADT, 0.f, 1.18f, 0.06f, 0, 0.35f)));
        }
        P.push_back(tex(part({-0.065f, 0.99f, -0.37f, 0.065f, 1.11f, -0.21f}, TILE_EG_BEAK)));   // Schnabel
        P.push_back(tex(part({-0.050f, 0.93f, -0.37f, 0.050f, 1.00f, -0.30f}, TILE_EG_BEAK)));   // Haken
        MobPart tail = part({-0.17f, 0.04f, 0.04f, 0.17f, 0.44f, 0.15f}, TILE_EG_TAIL, 0.f, 0.44f, 0.10f, 0, -0.45f);
        P.push_back(tail);
        for (int sd = -1; sd <= 1; sd += 2) {  // befiederte Beine, dunkle Krallen
            const float lx = 0.10f * sd;
            P.push_back(tex(part({lx - 0.055f, 0.08f, -0.06f, lx + 0.055f, 0.40f, 0.06f}, TILE_EG_BODY)));
            P.push_back(tex(part({lx - 0.065f, 0.0f, -0.17f, lx + 0.065f, 0.08f, 0.05f}, TILE_EG_FOOT)));
            P.push_back(tex(part({lx - 0.06f, -0.03f, -0.21f, lx + 0.06f, 0.04f, -0.15f}, TILE_EG_FOOT)));
        }
        if (m.fold > 0.5f) {  // angelegte Flügel an den Körperseiten, Spitzen hinten unten
            for (int sd = -1; sd <= 1; sd += 2) {
                const float x0 = sd < 0 ? -0.31f : 0.22f, x1 = sd < 0 ? -0.22f : 0.31f;
                MobPart w = part({x0, 0.22f, -0.15f, x1, 0.92f, 0.24f}, TILE_EG_WING, 0.f, 0.92f, 0.f, 0, -0.12f);
                w.tile[2] = TILE_EG_BODY;
                P.push_back(w);
            }
        } else {  // ausgebreitete Flügel: schlagen um das Schultergelenk (im Flug ist "vorn" des aufrechten Modells unten)
            const float a = m.flapAmp * std::sin(m.flapPh + time * 4.4f) + 0.10f;  // Schlag nach der Zeichenzeit (weich)
            for (int sd = -1; sd <= 1; sd += 2) {
                // ab 1.61 (überarbeitet): ein durchgehender Flügel je Seite (vorher zwei Stücke, die sich am Knick überlappten)
                const float x0 = sd < 0 ? -1.80f : 0.18f, x1 = sd < 0 ? -0.18f : 1.80f;
                MobPart w = part({x0, 0.40f, -0.035f, x1, 0.92f, 0.035f}, TILE_EG_WING, 0.18f * sd, 0.70f, 0.f, 1, a * float(sd));
                w.flipU = sd > 0;
                P.push_back(w);
            }
        }
    } else if (m.type == MOB_ORCA) {  // ab 1.90 Orca nach der Vorlage: Rumpf aus vier Abschnitten, Rückenflosse, Brustflossen, Fluke
        // Kopf zeigt nach -z. Kacheln: orcatex (Seiten links/rechts, Rücken, Bauch je 4 Abschnitte, Kopf, Ende, Flossen)
        const int T = TILE_ORCA0;
        const float beat = std::sin(m.phase * 2.2f) * (0.12f + 0.25f * std::min(1.f, m.speed / 3.f));  // Schwanzschlag
        struct Seg { float z0, z1, hw, y0, y1; };
        static const Seg S[4] = {{-1.85f, -0.95f, 0.40f, 0.10f, 0.80f}, {-0.95f, -0.05f, 0.46f, 0.02f, 0.90f},
                                 {-0.05f, 0.85f, 0.42f, 0.06f, 0.84f}, {0.85f, 1.70f, 0.30f, 0.18f, 0.66f}};
        for (int i = 0; i < 4; ++i) {
            const Seg& s = S[i];
            // der hintere Abschnitt schwingt mit dem Schwanz (um seine Vorderkante)
            MobPart p = part({-s.hw, s.y0, s.z0, s.hw, s.y1, s.z1}, T + 0, 0.f, 0.45f, s.z0, i == 3 ? 0 : -1, i == 3 ? beat * 0.5f : 0.f);
            p.tile[0] = T + 0 + i;   // +x
            p.tile[1] = T + 4 + i;   // -x
            p.tile[2] = T + 8 + i;   // Rücken
            p.tile[3] = T + 12 + i;  // Bauch
            // ab 1.91: Stirnflächen gerade wie die Seiten (dunkel, unten weißer Streifen); die Ringe an den Übergängen der
            // Abschnitte nutzen die Endkachel statt der Rückenkachel (vorher schräge helle Flecken von vorn)
            p.tile[4] = T + 17;                        // hinten: Ende (Ring zum nächsten Abschnitt, am Schwanz das Ende)
            p.tile[5] = i == 0 ? T + 16 : T + 17;      // vorn: Kopf, sonst Ring
            P.push_back(p);
        }
        // Rückenflosse: hoch und schmal, Kachel mit durchsichtigem Rand
        MobPart fin = part({-0.04f, 0.88f, -0.75f, 0.04f, 1.75f, -0.05f}, T + 18);
        fin.tile[2] = fin.tile[3] = fin.tile[4] = fin.tile[5] = TILE_CLEAR;  // ab 1.91 nur die Seiten: sonst Linien um die Flosse
        P.push_back(fin);
        // Brustflossen: seitlich nach unten
        for (int sd = -1; sd <= 1; sd += 2) {
            const float x0 = sd < 0 ? -0.95f : 0.40f, x1 = sd < 0 ? -0.40f : 0.95f;
            MobPart fl = part({x0, 0.12f, -1.15f, x1, 0.20f, -0.70f}, T + 19, 0.42f * sd, 0.16f, -0.9f, 2, -0.45f * sd + beat * 0.3f * sd);
            fl.tile[0] = fl.tile[1] = fl.tile[4] = fl.tile[5] = TILE_CLEAR;  // ab 1.91 nur oben und unten
            P.push_back(fl);
        }
        // Fluke: zwei waagerechte Hälften am Schwanzende, schlagen auf und ab
        for (int sd = -1; sd <= 1; sd += 2) {
            const float x0 = sd < 0 ? -0.80f : 0.f, x1 = sd < 0 ? 0.f : 0.80f;
            MobPart fk = part({x0, 0.38f, 1.62f, x1, 0.46f, 2.30f}, sd < 0 ? T + 20 : T + 21, 0.f, 0.42f, 0.85f, 0, beat);
            fk.tile[0] = fk.tile[1] = fk.tile[4] = fk.tile[5] = TILE_CLEAR;  // ab 1.91 nur oben und unten
            P.push_back(fk);
        }
    } else if (m.type == MOB_JELLY) {  // Qualle nach der Vorlage (ab 1.62): Schirm, der sich beim Schwimmstoß zusammenzieht; Tentakel wehen nach
        glow = 0.30f;  // leuchtet leicht (auch im trüben Wasser zu sehen)
        const float k = std::sin(m.pulse * 6.2831853f);
        const float sq = 0.10f * std::max(0.f, k);            // zusammenziehen: schmaler und höher
        const float r = 0.32f - sq * 0.6f, y0 = 0.50f - sq * 0.3f, y1 = 0.92f + sq * 0.4f;
        MobPart bell = part({-r, y0, -r, r, y1, r}, TILE_JF_SIDE);
        bell.tile[2] = TILE_JF_TOP; bell.tile[3] = TILE_JF_BOTTOM;
        P.push_back(bell);
        MobPart cap = part({-r * 0.72f, y1, -r * 0.72f, r * 0.72f, y1 + 0.07f, r * 0.72f}, TILE_JF_TOP);  // gewölbte Kuppe
        cap.texel = 16.f; cap.anchor = 2;
        P.push_back(cap);
        const float sway = std::sin(time * 1.7f + float(m.rng % 13)) * 0.18f - k * 0.12f;
        for (int q = 0; q < 2; ++q) {  // zwei gekreuzte Tentakel-Flächen (die Kachel zeigt vier Tentakel)
            MobPart t = q == 0 ? part({-r * 0.9f, 0.f, -0.004f, r * 0.9f, y0 + 0.02f, 0.004f}, TILE_JF_TENT, 0.f, y0, 0.f, 0, sway)
                               : part({-0.004f, 0.f, -r * 0.9f, 0.004f, y0 + 0.02f, r * 0.9f}, TILE_JF_TENT, 0.f, y0, 0.f, 2, sway);
            P.push_back(t);
        }
    } else if (m.type != MOB_SPIDER && m.type != MOB_QUEEN) {  // Skorpion (ab 1.77 nicht mehr zusätzlich unter den Spinnen)
        MobPart body = part({-0.17f, 0.10f, -0.25f, 0.17f, 0.26f, 0.25f}, TILE_SC_SIDE);
        body.tile[2] = TILE_SC_TOP;
        body.tile[3] = TILE_SC_BELLY;
        P.push_back(body);
        MobPart head = part({-0.13f, 0.10f, -0.40f, 0.13f, 0.24f, -0.25f}, TILE_SC_TOP);
        head.tile[5] = TILE_SC_HEAD;
        P.push_back(head);
        const float pinch = std::sin(time * 3.f + float(m.rng % 7)) * 0.12f;  // Scheren bewegen sich leicht
        P.push_back(part({-0.25f, 0.13f, -0.52f, -0.13f, 0.20f, -0.36f}, TILE_SC_CLAW, -0.17f, 0.16f, -0.38f, 1, pinch));
        P.push_back(part({-0.32f, 0.10f, -0.70f, -0.12f, 0.22f, -0.52f}, TILE_SC_CLAW, -0.17f, 0.16f, -0.38f, 1, pinch));
        P.push_back(part({0.13f, 0.13f, -0.52f, 0.25f, 0.20f, -0.36f}, TILE_SC_CLAW, 0.17f, 0.16f, -0.38f, 1, -pinch));
        P.push_back(part({0.12f, 0.10f, -0.70f, 0.32f, 0.22f, -0.52f}, TILE_SC_CLAW, 0.17f, 0.16f, -0.38f, 1, -pinch));
        const float tsw = std::sin(time * 2.f + float(m.rng % 11)) * 0.08f;  // Schwanz wiegt sich
        P.push_back(part({-0.05f, 0.18f, 0.24f, 0.05f, 0.30f, 0.40f}, TILE_SC_TAIL, 0.f, 0.24f, 0.25f, 0, tsw));
        P.push_back(part({-0.05f, 0.28f, 0.34f, 0.05f, 0.45f, 0.46f}, TILE_SC_TAIL, 0.f, 0.24f, 0.25f, 0, tsw));
        P.push_back(part({-0.05f, 0.43f, 0.28f, 0.05f, 0.57f, 0.42f}, TILE_SC_TAIL, 0.f, 0.24f, 0.25f, 0, tsw));
        P.push_back(part({-0.045f, 0.50f, 0.16f, 0.045f, 0.61f, 0.29f}, TILE_SC_STING, 0.f, 0.24f, 0.25f, 0, tsw));
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 3; ++i) {  // 3 Beine je Seite, schwingen versetzt
                const float zc = -0.15f + 0.15f * i;
                const float a = std::sin(m.phase + float(i) * 2.1f + (s > 0 ? 3.14159f : 0.f)) * 0.45f * std::min(1.f, m.speed / mi.speed);
                const float xi = s < 0 ? -0.43f : 0.17f, xo = s < 0 ? -0.17f : 0.43f;
                P.push_back(part({xi, 0.02f, zc - 0.025f, xo, 0.07f, zc + 0.025f}, TILE_SC_LEG, s * 0.17f, 0.07f, zc, 1, a));
            }
    }
    if (m.type == MOB_SPIDER || m.type == MOB_QUEEN) {
        // ab 1.77 nach der Vorlage: hoher Hinterleib mit hellem Kreuz oben, davor die niedrigere Kopfbrust mit leuchtend
        // magentafarbenen Augen und zwei hellen Kieferklauen, je Seite vier kräftige Beine: schräg hinauf zum Knie, dann schräg
        // nach außen hinunter zum Boden. Beim Laufen heben sich die Beine wechselweise und schwingen vor und zurück.
        const bool q = m.type == MOB_QUEEN;
        const int TB = q ? TILE_QUEEN_BODY : TILE_SPIDER_BODY, TH = q ? TILE_QUEEN_HEAD : TILE_SPIDER_HEAD, TL = q ? TILE_QUEEN_LEG : TILE_SPIDER_LEG;
        const int TT = q ? TILE_QUEEN_TOP : TILE_SPIDER_TOP, TF = TILE_SPIDER_FANG;
        const float act = std::min(1.f, m.speed / std::max(0.01f, mi.speed) + (m.climb > 0.f ? 1.f : 0.f));
        const float bob = std::fabs(std::sin(m.phase * 2.f)) * 0.018f * act;
        MobPart abd = part({-0.27f, 0.20f + bob, -0.03f, 0.27f, 0.54f + bob, 0.47f}, TB);
        abd.tile[2] = TT;
        P.push_back(abd);
        MobPart head = part({-0.19f, 0.13f + bob, -0.38f, 0.19f, 0.41f + bob, -0.02f}, TB);
        head.tile[5] = TH;
        P.push_back(head);
        const float bite = std::max(0.f, std::sin(time * 2.3f + float(m.rng % 9))) * 0.10f;  // Kieferklauen zucken
        P.push_back(part({-0.13f, 0.02f, -0.42f, -0.04f, 0.17f, -0.33f}, TF, -0.085f, 0.17f, -0.37f, 0, -bite));
        P.push_back(part({0.04f, 0.02f, -0.42f, 0.13f, 0.17f, -0.33f}, TF, 0.085f, 0.17f, -0.37f, 0, -bite));
        static const float ZC[4] = {-0.28f, -0.14f, 0.02f, 0.18f};
        static const float SPLAY[4] = {0.70f, 0.24f, -0.24f, -0.70f};  // vorderstes Bein nach vorn, hinterstes nach hinten
        for (int s2 = -1; s2 <= 1; s2 += 2)
            for (int i = 0; i < 4; ++i) {
                const float sx = float(s2);
                const float ph = m.phase * 1.6f + float(i) * 1.7f + (s2 > 0 ? 3.14159f : 0.f);
                const float lift = std::max(0.f, std::sin(ph)) * 0.30f * act, swing = std::cos(ph) * 0.28f * act;
                const float zc = ZC[i];
                const float lu = 0.30f + (i == 0 || i == 3 ? 0.03f : 0.f);                    // Oberschenkel
                const float th = 0.62f + lift, ph2 = 0.38f + (i == 0 ? -0.08f : (i == 3 ? 0.06f : 0.f));  // Winkel hinauf, Winkel hinunter
                const float hx = 0.15f, hy = 0.40f;                                             // Hüfte
                const float kx = hx + lu * std::cos(th), ky = hy + lu * std::sin(th);         // Knie
                const float ld = ky / std::cos(ph2) + 0.02f;                                  // Unterschenkel bis zum Boden
                const float t = 0.05f;  // halbe Dicke
                auto bx = [&](float x0, float y0, float z0, float x1, float y1, float z1) { return Box{std::min(sx * x0, sx * x1), y0, z0, std::max(sx * x0, sx * x1), y1, z1}; };
                MobPart up = part(bx(hx, hy - t, zc - t, hx + lu + t, hy + t, zc + t), TL, sx * hx, hy, zc, 2, sx * th);
                MobPart dn = part(bx(kx - t, ky - ld, zc - t, kx + t, ky + t * 0.5f, zc + t), TL, sx * kx, ky, zc, 2, sx * ph2);
                up.texel = dn.texel = 16.f * mi.scale; up.anchor = 2; dn.anchor = 1;
                up.yaw2 = dn.yaw2 = sx * (SPLAY[i] + swing); up.qx = dn.qx = sx * hx; up.qz = dn.qz = zc;
                P.push_back(up); P.push_back(dn);
            }
    }
    // ab 1.42: Skorpion, Magmakrokodil und Krabbe bekommen auf kleinen Teilen (Beine, Schwanz, Scheren ...) dieselbe grobe
    // Pixeldichte wie das Wildschwein (16 Kachelpixel je Block in der Welt) statt einer auf das Teil gestauchten ganzen Kachel
    if (m.type == MOB_SCORPION || m.type == MOB_CROC || m.type == MOB_CRAB || m.type == MOB_SALTCRAB)
        for (size_t i = 0; i < P.size(); ++i) {
            MobPart& p = P[i];
            if (p.texel > 0.f || coarseSkip(m.type, int(i)) || p.tile[0] == TILE_CB_EYE || p.tile[0] == TILE_SALC_EYE) continue;  // Stielaugen behalten ihr Bild
            p.texel = 16.f * mi.scale;
            const bool upright = p.b.y1 - p.b.y0 > std::max(p.b.x1 - p.b.x0, p.b.z1 - p.b.z0);
            p.anchor = (upright && p.tile[0] == TILE_CB_LEG) || p.tile[0] == TILE_CR_LEG || p.tile[0] == TILE_SC_CLAW ? 1 : 2;  // Beine: Fuß unten; Skorpionscheren: helle Spitze
        }
    glow = std::max(glow, torchLight);  // Fackellicht in der Nähe (ab 1.45)
}
inline void mobMesh(const Mob& m, float time, float light, std::vector<Vertex>& V, float torchLight = 0.f) {
    thread_local std::vector<MobPart> P;
    float roll = 0.f, glow = 0.f;
    mobParts(m, time, P, roll, glow, torchLight);
    const float sc = mobInfo(m.type).scale;
    for (const MobPart& p : P) mobAddPart(V, p, m, sc, roll, light, glow);
}

// Strahl gegen den Quader eines Tiers; Entfernung oder -1
inline float mobRayHit(const Mob& m, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) {
    const MobInfo& mi = mobInfo(m.type);
    if (m.vanish >= 0.f) return -1.f;  // ein versinkender Geist ist nicht mehr zu treffen
    // ab 1.88 so hoch wie das Tier (Basaltkoloss und Basaltkönig ließen sich vorher nur unten treffen)
    const float lo[3] = {m.x - mi.radius, m.y, m.z - mi.radius}, hi[3] = {m.x + mi.radius, m.y + std::max(mi.height, mobColH(m.type)), m.z + mi.radius};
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
