// Spieler: Bewegung, Kamera, Kollision, Leben, Tod, Angeln, Sitzen und Tänze.
// Was es gibt, steht in player.h.
#include "game.h"

bool Game::onJellyBlock() const {  // steht der Spieler (irgendwo unter seinen Füßen) auf einem Geleeblock?
    const int y = (int)std::floor(pos.y - 0.05f);
    for (int k = 0; k < 5; ++k) {
        static const float O[5][2] = {{0, 0}, {-0.29f, -0.29f}, {0.29f, -0.29f}, {-0.29f, 0.29f}, {0.29f, 0.29f}};
        if (world.get((int)std::floor(pos.x + O[k][0]), y, (int)std::floor(pos.z + O[k][1])) == JELLY_BLOCK) return true;
    }
    return false;
}

float Game::frand() {
    rng = rng * 1664525u + 1013904223u;
    return float(rng >> 8) / float(1u << 24);
}

// Nicht geladene Chunks gelten als fest, damit man nicht ins Leere fällt
bool Game::solid(int x, int y, int z) const {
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
bool Game::mobSolid(int x, int y, int z) const {
    if (solid(x, y, z)) return true;
    const uint8_t b = world.get(x, y - 1, z);
    return isFence(b) || (isGate(b) && !gateOpen(world.getMeta(x, y - 1, z))) || isPane(b);
}

// Kollision des Spielers (Quader) mit festen Blöcken; Treppen bestehen aus zwei Teilquadern.
// top (optional): höchste Oberkante aller berührten Quader (zum Aufsetzen und Hochsteigen).
bool Game::collides(float px, float py, float pz, float* top) const {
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

// Fällt der Spieler (von oben kommend) auf eine Wasseroberfläche? Dann steht er auf ihr (pos.y = Oberkante der Wasserzelle).
bool Game::landOnWater(float ny) {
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
bool Game::tryStepUp(float nx, float nz, bool allowed) {
    if (!allowed) return false;
    float top;
    if (!collides(nx, pos.y, nz, &top)) return false;
    const float rise = top - pos.y;
    if (rise <= 0.f || rise > 0.6f || collides(nx, top + 0.001f, nz)) return false;
    pos.x = nx; pos.z = nz; pos.y = top + 0.001f;
    return true;
}

void Game::playerUpdate(float dt) {
    double t = now();
    moveX = moveY = 0;
    jumpHeld = false;
    bool breakHeld = false, touchBreak = false;  // touchBreak ab 2.34: mit dem Finger, dann vibriert das Gerät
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
            if (tc.breaking) breakHeld = touchBreak = true;
        }
    }
    padPlay(dt, breakHeld);  // Controller (falls benutzt)
    keyPlay(dt, breakHeld);  // ab 2.25 Tastatur
    // ab 2.23 Tänze: enden, sobald man läuft, springt, abbaut oder das Inventar öffnet. Die Kamera fährt weich heraus und
    // kreist; nach dem Tanz schwenkt sie zurück hinter die Figur und fährt wieder hinein.
    if (danceId >= 0 && (moveX * moveX + moveY * moveY > 0.02f || jumpHeld || breakHeld || invOpen || dead || riding >= 0)) stopDance();
    if (danceId >= 0) { danceCam = std::min(1.f, danceCam + dt / 0.7f); danceOrbit += dt * 0.45f; }
    else if (danceCam > 0.f) { danceCam = std::max(0.f, danceCam - dt / 0.5f); if (danceCam <= 0.f) danceOrbit = 0.f; }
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
                if (touchBreak && balProg < 1.f) haptic(HAPTIC_HIT);  // ab 2.34
                spawnBreakParticles((int)std::floor(b.x), (int)std::floor(b.y), (int)std::floor(b.z), PLANKS, 2);
                mbHitT = 0.27f;
            }
            if (balProg >= 1.f) { if (touchBreak) haptic(HAPTIC_BREAK); breakBalloon(bi); balBreak = -1; balProg = 0.f; }
        } else if (!h.hit || unbreakable(world.get(h.x, h.y, h.z)) || roomChestLocked(h.x, h.y, h.z)) {  // Grundgestein lässt sich nicht abbauen (ab 2.06 auch keine verschlossene Truhe)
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
                if (touchBreak && mbProg < 1.f) haptic(HAPTIC_HIT);  // ab 2.34
                mbHitT = 0.27f;
            }
            mbPartT -= dt;
            if (mbPartT <= 0.f) {  // beim Abbauen bröseln kleine Splitter
                spawnBreakParticles(mbx, mby, mbz, world.get(mbx, mby, mbz), 2);
                mbPartT = 0.2f;
            }
            if (mbProg >= 1.f) {
                if (touchBreak) haptic(HAPTIC_BREAK);  // ab 2.34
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
        worldPlaySum += dt;
        if (worldTime < dayLastT - daynight::DAY_LEN * 0.5f) ++worldDay;  // ab 2.34 ein neuer Morgen
        dayLastT = worldTime;
        worldPlayAcc += dt;  // ab 2.09 Spielzeit dieser Welt (beim Speichern in die .cfg)
        const float ddx = pos.x - statPX, ddz = pos.z - statPZ, dd = std::sqrt(ddx * ddx + ddz * ddz);
        if (statPrevOk && dd < 3.f && riding < 0) {  // im Ballon zählt nichts als gelaufen
            if (world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.5f), (int)std::floor(pos.z)) == WATER) stats.swum += dd;
            else stats.walked += dd;
        }
        statPX = pos.x; statPZ = pos.z; statPrevOk = true;
    }
}

void Game::moveNoclip(float dt) {
    const float fwd = -moveY, str = moveX;
    const float fx = std::sin(yaw), fz = -std::cos(yaw), rx = std::cos(yaw), rz = std::sin(yaw);
    pos.x += (fx * fwd + rx * str) * NOCLIP_SPEED * dt;
    pos.z += (fz * fwd + rz * str) * NOCLIP_SPEED * dt;
    pos.y = std::max(1.f, std::min(float(CY) + 40.f, pos.y + balVert * NOCLIP_SPEED * 0.8f * dt));
    vy = 0.f; fallPeak = pos.y; onGround = false;
    air = AIR_MAX; drownT = 1.f; burnT = 0.f; lavaDmgT = 0.f;
}

// ab 1.91: jeder Gegnertreffer stößt den Spieler zurück, weg von (fx, fz); kräftiger bei mehr Schaden, dazu ein kleiner Hüpfer
void Game::knockFrom(float fx, float fz, float strength, float lift) {
    if (dead || godImmortal || wearsAcc(ACC_ROOT)) return;  // ab 1.95 Wurzelschild: kein Rückstoß
    float ex = pos.x - fx, ez = pos.z - fz;
    float ed = std::sqrt(ex * ex + ez * ez);
    if (ed < 0.01f) { ex = std::sin(yaw + 3.14159265f); ez = -std::cos(yaw + 3.14159265f); ed = 1.f; }  // genau darauf: nach hinten
    kbX = ex / ed * strength; kbZ = ez / ed * strength;
    if (onGround) { vy = std::max(vy, lift); onGround = false; }
}

void Game::movePlayer(float dt) {
    const uint8_t bodyB = world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.5f), (int)std::floor(pos.z));
    const bool inLava = isLava(bodyB) || isLava(world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.05f), (int)std::floor(pos.z)));
    bool inWater = isWaterLike(bodyB);  // ab 1.69 schwimmt man auch in Erdöl (langsamer)
    if (wavesOn) {  // ab 2.21 Wellen: Eintauchen und Bewegen im Wasser stoßen es an
        const bool feetWet = isWaterLike(world.get((int)std::floor(pos.x), (int)std::floor(pos.y + 0.1f), (int)std::floor(pos.z)));
        if (feetWet && !ripInWater) rip.splash(pos.x, pos.z, std::min(2.f, 0.5f + std::fabs(vy) * 0.12f), 1.3f);
        ripInWater = feetWet;
        ripStepT -= dt;
        if (feetWet && ripStepT <= 0.f && moveX * moveX + moveY * moveY > 0.05f) { ripStepT = 0.14f; rip.splash(pos.x, pos.z, 0.30f, 0.8f); }
    }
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
                if (onJellyBlock() && fall >= 20.f) achUnlock(ach::SOFT_LANDING);  // ab 2.33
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
        achOnWater = true;  // ab 2.33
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
float Game::waterLeapSpeed(float vx, float vz) const {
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

bool Game::playerInWater() const {
    const int x = (int)std::floor(pos.x), z = (int)std::floor(pos.z);
    return world.get(x, (int)std::floor(pos.y + 0.4f), z) == WATER || world.get(x, (int)std::floor(pos.y + EYE_H), z) == WATER;
}  // ab 1.64 (vorher 28): nur in der Nähe hörbar

// Text der Todesursache (deutsch, die Übersetzung kommt aus Lang.h); nullptr ohne bekannte Ursache
const char* Game::deathCauseText(int c) {
    static const char* MOBT[MOB_COUNT] = {
        "VOM SKORPION TOEDLICH GESTOCHEN", "VOM PINGUIN GETOETET", "VOM WILDSCHWEIN UEBERRANNT", "VOM MAGMAKROKODIL GEFRESSEN",
        "VOM GRUFTSCHREITER ERSCHLAGEN", "VOM RUBINFUCHS GEBISSEN", "VON DER KRABBE GEZWICKT", "VOM AZURLUCHS ZERKRATZT",
        "VOM GEIST HEIMGESUCHT", "VOM GOLDADLER ERLEGT", "VON DER QUALLE GENESSELT", "VON DER MUMIE ERWUERGT",
        "VOM TROLL ERSCHLAGEN", "VOM YETI ZERMALMT", "VON DER SPINNE GEBISSEN", "VON DER SPINNENKOENIGIN ERLEGT",
        "VOM BASALTKOLOSS ZERSCHMETTERT", "VOM GLIMMAUGE ERLEGT", "VOM BASALTKOENIG BESIEGT", "VON DER SALZKRABBE GEZWICKT",
        "VOM FUCHS GEBISSEN", "VOM ORCA GEPACKT", "VOM SCHNEEFUCHS GEBISSEN"};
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

// ab 1.95 Dornenreif: wer im Nahkampf trifft, bekommt 25 % des Schadens (nach der Rüstung) zurück
void Game::thornsBack(Mob& m, float hpBefore) {
    if (!wearsAcc(ACC_THORNS)) return;
    const float back = std::max(0.f, hpBefore - std::max(0.f, hp)) * ACC_THORNS_PART;
    if (back <= 0.f) return;
    const MobInfo& mi = mobInfo(m.type);
    stats.dmgDealt += std::min(back, std::max(0.f, m.hp));
    m.hp -= back; m.hurt = std::max(m.hurt, 0.2f);
    addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, back);
}

void Game::hurt(float amount, bool ignoreArmor, int cause, bool projectile) {  // ignoreArmor: Ertrinken geht durch jede Rüstung; amount in alten Einheiten (ab 1.69 x10)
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
    if (danceId >= 0) stopDance();  // ab 2.23
    landDip = std::max(landDip, 0.06f);
    sfx.play(SM_DIRT, SK_LAND, 1.f);
    needsSave = true;
    if (hp <= 0.05f * HP_SCALE) { deathCause = cause; if (cause == CAUSE_LAVA) achUnlock(ach::LAVA_DEATH); die(); }  // ab 1.69 mit skaliert (gleich viele Treffer wie vorher)
}

// Tod: alles im Inventar (samt Rüstung) fällt an Ort und Stelle zu Boden; in Lava verbrennt es.
// Mit der Welt-Einstellung "Inventar behalten" bleibt alles im Inventar und ist nach dem Wiederbeleben noch da.
void Game::die() {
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
void Game::respawn() {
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

void Game::finishRespawn() {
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
bool Game::fullWall(uint8_t b) {
    return b != AIR && !isLiquid(b) && !isTorch(b) && !isCrossPlant(b) && !isLadder(b) && !isShaped(b) && b != ANVIL && b != RESPAWN_CORE && b != GRAVE && b != SULFUR_MIST_B && !isDoor(b) && !isLeaves(b) && !isConnBlock(b);
}

// Spieler berührt eine Leiter (Füße oder Körper)?
bool Game::onLadder() const {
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
bool Game::clawsOnWall() const {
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

bool Game::overlapsBody(int bx, int by, int bz) const {
    return bx < pos.x + BODY_R && bx + 1 > pos.x - BODY_R && by < pos.y + BODY_H && by + 1 > pos.y &&
           bz < pos.z + BODY_R && bz + 1 > pos.z - BODY_R;
}

// Richtung einer neuen Treppe aus der Blickrichtung (0 N, 1 O, 2 S, 3 W)
int Game::stairFacing() const {
    const float fx = std::sin(yaw), fz = -std::cos(yaw);
    if (std::fabs(fx) > std::fabs(fz)) return fx > 0.f ? 1 : 3;
    return fz < 0.f ? 0 : 2;
}

// Zielzelle fürs Setzen: vor der getroffenen Blockfläche (darf Wasser/Lava enthalten).
// Trifft der Strahl keinen festen Block (z.B. tiefes Wasser, Lavasee), wird in die erste Flüssigkeitszelle gesetzt,
// die nicht im Spieler liegt. Hat der Strahl einen festen Block getroffen, bleibt es beim normalen Ziel.
bool Game::placeTarget(const RayHit& h, int& bx, int& by, int& bz) const {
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

V3 Game::seatPos(int x, int y, int z) const {
    const uint8_t b = world.get(x, y, z);
    const int k = isFurnB(b) ? furnKind(b) : int(FK_CHAIR);
    const float lz = k == FK_BENCH ? 7.f / 16.f : (k == FK_COUCH ? 7.75f / 16.f : 0.5f);  // Mitte der Sitzfläche (lokal)
    const Box q = furn::rot(Box{0.5f, 0.f, lz, 0.5f, 0.f, lz}, furnFacing(world.getMeta(x, y, z)));
    return {x + q.x0, y + furn::seatHeight(k) + SIT_EYE - EYE_H, z + q.z0};
}

void Game::sitDown(int x, int y, int z) {
    if (riding >= 0) return;
    seated = true; seatX = x; seatY = y; seatZ = z;
    pos = seatPos(x, y, z);
    yaw = float(furnFacing(world.getMeta(x, y, z))) * 1.5707963f;  // Blick nach vorn, aus dem Möbel heraus
    vy = 0.f; fallPeak = pos.y;
    mbValid = false;
    sfx.play(SM_WOOD, SK_PLACE, 0.6f);
}

void Game::standUp() {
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

// ab 1.61 Außenperspektive: bis 4 Blöcke hinter den Kopf, aber nie in einen Block hinein
V3 Game::thirdPersonCam(V3 eye, V3 fwd, bool front) const {  // front (ab 1.62): vor dem Gesicht, Blick zurück auf den Spieler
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

// ----- ab 2.23 Tänze -----
void Game::startDance(int id) {
    if (dead || mode != Mode::PLAY || riding >= 0) return;
    danceId = ((id % dance::COUNT) + dance::COUNT) % dance::COUNT;
    danceT0 = now();
    danceMenu = false;
    if (invOpen) closeInventory();
    sfx.playFx(FX_CLICK, 0.6f);
}

void Game::stopDance() {
    danceId = -1;
    danceOrbit = std::remainder(danceOrbit, 6.2831853f);  // auf dem kürzeren Weg zurück hinter die Figur
}

// Haltung der eigenen Figur gerade jetzt (nullptr = tanzt nicht); die ersten 0,35 s gleitet sie in den Tanz hinein
const PlayerPose* Game::dancePoseNow(PlayerPose& buf) const {
    if (danceId < 0) return nullptr;
    const float t = float(now() - danceT0);
    buf = dance::pose(danceId, t);
    playerPoseScale(buf, dance::ease(t / 0.35f));
    return &buf;
}

// Kamera beim Tanzen: Sie springt hinter den Kopf der Figur (nie durch ihn hindurch), fährt von dort heraus und nach oben
// und wandert langsam im Kreis um die Figur; nie in einen Block hinein. danceCam (0..1) ist, wie weit sie draußen ist.
// Ist in der gewünschten Richtung kein Platz (Höhle, Haus, Gang), nimmt sie die Richtung mit dem meisten Platz: erst
// dieselbe flacher, dann ringsum in Achtelschritten, zuletzt steil von oben.
void Game::danceCamera(V3 eye, V3& cam, V3& look) const {
    const float e = dance::ease(danceCam), a0 = yaw + danceOrbit * e, el0 = 0.36f * e;
    const V3 chest{pos.x, pos.y + 1.0f, pos.z};
    const V3 target = eye + (chest - eye) * e;
    const float want = 0.95f + 2.15f * e;  // bis 3,1 Blöcke: die Figur füllt gut ein Drittel der Bildhöhe
    auto dirOf = [](float a, float el) { return V3{-std::sin(a) * std::cos(el), std::sin(el), std::cos(a) * std::cos(el)}; };
    auto freeDist = [&](const V3& dir) {
        float d = 0.f;
        while (d < want) {
            const float nd = d + 0.1f;
            const V3 p = target + dir * nd;
            static const float O[7][3] = {{0, 0, 0}, {0.2f, 0, 0}, {-0.2f, 0, 0}, {0, 0.2f, 0}, {0, -0.2f, 0}, {0, 0, 0.2f}, {0, 0, -0.2f}};
            bool hit = false;
            for (int k = 0; k < 7 && !hit; ++k)
                if (solid((int)std::floor(p.x + O[k][0]), (int)std::floor(p.y + O[k][1]), (int)std::floor(p.z + O[k][2]))) hit = true;
            if (hit) break;
            d = nd;
        }
        return d;
    };
    V3 best = dirOf(a0, el0);
    float bestD = freeDist(best);
    for (int k = 1; k < 18 && bestD < want - 0.05f; ++k) {
        V3 dir;
        if (k == 17) dir = dirOf(a0, 1.25f * e);
        else {
            // k = 1: dieselbe Richtung flacher; dann je Achtelkreis nach links und rechts (bis gegenüber), erst so hoch, dann flach
            const float az = a0 + ((k / 2) % 2 ? -1.f : 1.f) * float(k < 2 ? 0 : (k / 2 + 1) / 2) * 0.7853982f;
            dir = dirOf(az, (k % 2) ? 0.05f * e : el0);
        }
        const float d = freeDist(dir);
        if (d > bestD + 0.05f) { bestD = d; best = dir; }
    }
    cam = target + best * std::max(0.3f, bestD);
    look = normalize(target - cam);
}

void Game::splash(float x, float y, float z, int n) {
    if (wavesOn) rip.splash(x, z, 0.5f + 0.08f * float(n), 1.0f);  // ab 2.21: wo es spritzt, läuft auch ein Ring über das Wasser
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
bool Game::castRod() {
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

void Game::updateFishing() {
    if (!fishing) return;
    const Stack& sel = inv.slots[selected];
    const float dx = bobber.x - pos.x, dz = bobber.z - pos.z;
    if (dead || selected != fishSlot || sel.empty() || sel.type != FISHING_ROD || dx * dx + dz * dz > 24.f * 24.f ||
        !isFishWater(world.get((int)std::floor(bobber.x), (int)std::floor(bobber.y), (int)std::floor(bobber.z))))
        stopFishing();
}

// Einholen: hat schon etwas angebissen (nach 5-10 s), kommt es heraus: 95 % Fisch, 5 % Bernstein
void Game::reelIn() {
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
