// Tiere und bewegliche Dinge: Tiere und ihre KI, Kampf, Teilchen, Gegenstände am Boden, Ballons, Flöße, Zauber und
// Geschosse.
// Was es gibt, steht in entities.h.
#include "game.h"

// Tier zum Zeichnen: Lage, Blickrichtung und Laufphase zwischen dem vorletzten und letzten Welttakt
Mob Game::interpMob(const Mob& m) const {
    if (!m.hasPrev) return m;
    const float a = m.stepN > 1 ? std::min(1.f, (float(m.stepI) + tickAlpha()) / float(m.stepN)) : tickAlpha();  // ab 1.66: über mehrere Takte
    const float dx = m.x - m.px, dy = m.y - m.py, dz = m.z - m.pz;
    if (dx * dx + dy * dy + dz * dz > 16.f) return m;  // versetzt (z. B. neu erschienen): nicht durch die Welt gleiten
    Mob r = m;
    r.x = m.px + dx * a; r.y = m.py + dy * a; r.z = m.pz + dz * a;
    float dyaw = m.yaw - m.pyaw;
    while (dyaw > 3.14159265f) dyaw -= 6.2831853f;
    while (dyaw < -3.14159265f) dyaw += 6.2831853f;
    r.yaw = m.pyaw + dyaw * a;
    if (std::fabs(m.phase - m.pphase) < 2.f) r.phase = m.pphase + (m.phase - m.pphase) * a;
    return r;
}

// ab 1.62: kleine rote Blutpartikel, wenn ein Tier getroffen wird (nicht bei Geist und Qualle)
void Game::spawnBlood(float x, float y, float z, int count) {
    if (lowPerf) count = std::max(1, count / 3);  // ab 1.67 Leistungsmodus: weniger Partikel
    const float invN = 1.f / ATLAS_N;
    float lt, tl, bl;
    approxLight(x, y, z, lt, tl, bl);
    tl = std::max(tl, bl);
    for (int i = 0; i < count; ++i) {
        Particle q;
        q.p = {x + (frand() - 0.5f) * 0.5f, y + (frand() - 0.5f) * 0.5f, z + (frand() - 0.5f) * 0.5f};
        q.v = {(frand() - 0.5f) * 2.6f, 1.0f + frand() * 2.4f, (frand() - 0.5f) * 2.6f};
        q.life = 0.35f + 0.35f * frand();
        q.size = 0.025f + 0.025f * frand();
        const int rx = int(frand() * 3.99f), ry = int(frand() * 3.99f);
        q.u0 = ((TILE_BLOOD % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
        q.v0 = ((TILE_BLOOD / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
        q.lt = lt; q.tl = tl;
        particles.push_back(q);
    }
    if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
}

void Game::spawnBreakParticles(int bx, int by, int bz, uint8_t block, int count) {
    if (lowPerf) count = std::max(1, count / 3);  // ab 1.67 Leistungsmodus: weniger Partikel
    const float invN = 1.f / ATLAS_N;  // (nicht mit dem Inventar 'inv' verwechseln)
    float lt, tl, bl;
    approxLight(bx + 0.5f, by - 0.3f, bz + 0.5f, lt, tl, bl);
    tl = std::max(tl, bl);
    for (int i = 0; i < count; ++i) {
        Particle q;
        q.p = {bx + 0.15f + 0.7f * frand(), by + 0.15f + 0.7f * frand(), bz + 0.15f + 0.7f * frand()};
        q.v = {(frand() - 0.5f) * 3.2f, 1.2f + frand() * 2.8f, (frand() - 0.5f) * 3.2f};
        q.life = 0.45f + 0.35f * frand();
        q.size = 0.05f + 0.05f * frand();  // halbe Kantenlänge
        int tile = tileFor(block, int(frand() * 5.99f));
        int rx = int(frand() * 3.99f), ry = int(frand() * 3.99f);  // zufälliger 4x4-Pixel-Ausschnitt
        q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
        q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
        q.lt = lt; q.tl = tl;
        particles.push_back(q);
    }
    if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
}

void Game::updateParticles(float dt) {
    for (size_t i = 0; i < particles.size();) {
        Particle& q = particles[i];
        q.life -= dt;
        if (q.life <= 0.f) { particles[i] = particles.back(); particles.pop_back(); continue; }
        q.v.y -= q.grav * dt;
        q.p = q.p + q.v * dt;
        ++i;
    }
}

void Game::spawnDropStack(const Stack& st, float x, float y, float z) {
    if (st.empty()) return;
    if (mpLootTo >= 0) { mpLootBuf.push_back(st); return; }  // ab 2.03 Beute für einen Mitspieler
    spawnDrop(st.type, x, y, z);
    drops.back().count = st.count;
    drops.back().dmg = st.dmg;
}

void Game::spawnDrop(uint8_t type, float x, float y, float z) {
    if (mpLootTo >= 0) { mpLootBuf.push_back(Stack{type, 1, 0}); return; }  // ab 2.03 Beute für einen Mitspieler
    ItemDrop d;
    d.p = {x, y, z};
    d.v = {(frand() - 0.5f) * 2.2f, 2.0f + frand() * 1.5f, (frand() - 0.5f) * 2.2f};
    d.type = type;
    d.age = 0.f;
    d.phase = frand() * 6.2831853f;
    drops.push_back(d);
    if (drops.size() > 256) drops.erase(drops.begin());  // Obergrenze: die ältesten verschwinden zuerst
}

bool Game::canTake(uint8_t type, uint16_t dmg) const {  // passt der Gegenstand noch ins Inventar (Hauptplätze oder Rucksack)?
    const bool single = maxDurability(type) > 0 || stackMax(type, dmg) == 1;
    auto ok = [&](const Stack& s) { return s.empty() || (!single && s.type == type && s.dmg == dmg && s.count < stackMax(type, dmg)); };
    for (const Stack& s : inv.slots) if (ok(s)) return true;
    if (inv.hasBag()) for (const Stack& s : inv.bag) if (ok(s)) return true;
    return false;
}

void Game::updateDrops(float dt) {
    if (dt <= 0.f) return;
    const int n = std::max(1, int(std::ceil(dt / DROP_SUBSTEP - 1e-4f)));
    for (int i = 0; i < n; ++i) updateDropsStep(dt / float(n));
}

void Game::updateDropsStep(float dt) {
    const float hr = 0.15f;
    for (size_t i = 0; i < drops.size();) {
        ItemDrop& d = drops[i];
        d.age += dt;
        bool remove = d.age > 300.f || d.p.y < -10.f ||
                      isLava(world.get((int)std::floor(d.p.x), (int)std::floor(d.p.y), (int)std::floor(d.p.z)));  // Lava verbrennt Gegenstände
        d.v.y = std::max(-30.f, d.v.y - 20.f * dt);
        const float nx = d.p.x + d.v.x * dt;
        if (solid((int)std::floor(nx), (int)std::floor(d.p.y), (int)std::floor(d.p.z))) d.v.x = 0.f; else d.p.x = nx;
        const float nz = d.p.z + d.v.z * dt;
        if (solid((int)std::floor(d.p.x), (int)std::floor(d.p.y), (int)std::floor(nz))) d.v.z = 0.f; else d.p.z = nz;
        const float ny = d.p.y + d.v.y * dt;
        if (d.v.y < 0.f && solid((int)std::floor(d.p.x), (int)std::floor(ny - hr), (int)std::floor(d.p.z))) {
            // liegt auf dem Boden: ab 2.03 auf dem obersten festen Block zwischen Start und Ziel (vorher eine Zelle über dem Ziel)
            int ly = (int)std::floor(ny - hr);
            while (float(ly + 1) + hr < d.p.y && solid((int)std::floor(d.p.x), ly + 1, (int)std::floor(d.p.z))) ++ly;
            d.p.y = std::min(d.p.y, float(ly) + 1.f + hr);
            d.v.y = 0.f;
            const float f = std::max(0.f, 1.f - 10.f * dt);
            d.v.x *= f;
            d.v.z *= f;
        } else {
            d.p.y = ny;
        }
        if (!remove && !dead && d.age > 0.6f) {  // ab 1.67 Magnet: Gegenstände in der Nähe fliegen zum Spieler (wenn Platz ist)
            const float mx = pos.x - d.p.x, my = pos.y + 0.9f - d.p.y, mz = pos.z - d.p.z, md = std::sqrt(mx * mx + my * my + mz * mz);
            if (md < MAGNET_R && md > 0.3f && canTake(d.type, d.dmg)) {
                const float sp = 3.f + 9.f * (1.f - md / MAGNET_R), step = std::min(md, sp * dt);
                const float tx = d.p.x + mx / md * step, ty = d.p.y + my / md * step, tz = d.p.z + mz / md * step;
                if (!solid((int)std::floor(tx), (int)std::floor(ty), (int)std::floor(tz))) { d.p = {tx, ty, tz}; d.v = {0.f, 0.f, 0.f}; }
            }
        }
        if (!remove && d.age > 0.6f) {  // in Reichweite: einsammeln
            const float dx = pos.x - d.p.x, dy = pos.y + 0.9f - d.p.y, dz = pos.z - d.p.z;
            if (!dead && dx * dx + dy * dy + dz * dz < 1.6f * 1.6f) {
                bool took;
                if (maxDurability(d.type) > 0) {
                    took = inv.addStack(Stack{d.type, 1, d.dmg});  // Werkzeug/Rüstung samt Abnutzung
                    if (took) remove = true;
                } else {
                    const int rest = inv.add(d.type, d.count, d.dmg);  // was nicht passt, bleibt liegen (dmg ab 1.67: Treppenmaterial)
                    took = rest < d.count;
                    if (rest == 0) remove = true; else d.count = uint8_t(rest);
                }
                if (took) { sfx.playFx(FX_POP, 0.6f); needsSave = true; }
            }
        }
        if (remove) { drops[i] = drops.back(); drops.pop_back(); } else ++i;
    }
}

// Kurz antippen: Werkbank/Ofen/Truhe anvisiert -> Bildschirm öffnen, sonst den Block aus der Hotbar setzen
// ----- Tiere -----
// Biom eines Chunks aus der Oberfläche (4x4 Stichproben): Wüste = fast nur Sand, Schnee = viel Schnee, Asche, sonst Gras
int Game::chunkMobType(int cx, int cz, uint8_t& ground) const {
    int sand = 0, snow = 0, grass = 0, water = 0, canopy = 0, desert = 0, ruby = 0, azure = 0, rust = 0, tundra = 0;
    const Chunk* ch = world.find(cx, cz);
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            const int wx = cx * CX + 2 + 4 * i, wz = cz * CZ + 2 + 4 * j;
            int y = CY - 1;
            while (y > 0 && world.get(wx, y, wz) == AIR) --y;
            bool tree = false;
            while (y > 0) {
                const uint8_t b = world.get(wx, y, wz);
                if (isCrossPlant(b) || b == TORCH) { --y; continue; }  // Pflanzen u. Ä. übergehen
                if (isLeaves(b) || isLog(b) || b == AIR) { tree = tree || b != AIR; --y; continue; }
                break;
            }
            const uint8_t b = world.get(wx, y, wz);
            if (tree) ++canopy;
            if (b == SAND) ++sand; else if (b == SNOW) ++snow; else if (isGrassB(b)) ++grass; else if (isLiquid(b)) ++water;
            if (ch) {
                const uint8_t bio = ch->biome[(2 + 4 * j) * CX + (2 + 4 * i)];
                if (bio == wgen::DESERT) ++desert;
                if (bio == wgen::RUBY_FOREST) ++ruby;
                if (bio == wgen::AZURE_FOREST) ++azure;
                if (bio == wgen::RUST_WOOD) ++rust;  // ab 1.89
                if (bio == wgen::TUNDRA) ++tundra;  // ab 2.06 Winterwald
            }
        }
    if (sand >= 9 && water <= 1 && desert >= 8) { ground = SAND; return MOB_SCORPION; }  // Wüste
    if (sand >= 3 && water >= 2 && desert == 0) { ground = SAND; return MOB_CRAB; }       // Strand (nicht in der Wüste): Krabben
    if (snow >= 8 && tundra >= 8 && (hash2(cx, cz) & 1u)) { ground = SNOW; return MOB_SFOX; }  // ab 2.06 Winterwald: in der Hälfte der Chunks Schneefüchse statt Pinguine
    if (snow >= 8) { ground = SNOW; return MOB_PENGUIN; }
    (void)canopy;
    if (grass >= 6 && ruby >= 8) { ground = GRASS; return MOB_FOX; }  // Rubinwald: Rubinfuchs
    if (grass >= 6 && azure >= 8) { ground = GRASS; return MOB_LYNX; }  // Azurwald (ab 1.52): Azurluchs
    if (grass >= 6 && rust >= 8) { ground = GRASS; return MOB_RFOX; }  // ab 1.89 Rosthain: Fuchs
    if (grass >= 6) { ground = GRASS; return MOB_BOAR; }               // normale Biome (Gras): Wildschwein
    return -1;
}

// Gruppe von 2-4 Tieren in diesem Chunk (nur passender Boden, 2 freie Blöcke darüber)
void Game::spawnPack(int cx, int cz) {
    if (mobs.size() >= 300 || inSulfurNow() || sulfur::inSulfur(float(cx * 16))) return;  // ab 1.81 keine Tiere der Oberwelt in der Schwefeltiefe
    uint8_t ground = AIR;
    const int type = chunkMobType(cx, cz, ground);
    if (type < 0) return;
    if (type == MOB_BOAR) {  // ab 1.40: in der Savanne halb so viele Wildschweine
        const Chunk* ch = world.find(cx, cz);
        if (ch && ch->biome[8 * CX + 8] == wgen::SAVANNA && mrnd() < 0.5f) return;
    }
    const int n = 2 + int(mrnd() * 3.f);
    for (int i = 0, tries = 0; i < n && tries < 24; ++tries) {
        const int wx = cx * CX + int(mrnd() * CX), wz = cz * CZ + int(mrnd() * CZ);
        int y = CY - 2;
        while (y > 0 && (world.get(wx, y, wz) == AIR || world.get(wx, y, wz) == WILD_GRASS)) --y;
        if (world.get(wx, y, wz) != ground) continue;
        if ((world.get(wx, y + 1, wz) != AIR && world.get(wx, y + 1, wz) != WILD_GRASS) || world.get(wx, y + 2, wz) != AIR) continue;
        if (const Chunk* ch = world.find(cx, cz)) {  // Krabben nie in der Wüste, Füchse nur im Rubinwald
            const uint8_t bio = ch->biome[(wz - cz * CZ) * CX + (wx - cx * CX)];
            if (type == MOB_CRAB && bio == wgen::DESERT) continue;
            if (type == MOB_FOX && bio != wgen::RUBY_FOREST) continue;
            if (type == MOB_LYNX && bio != wgen::AZURE_FOREST) continue;
            if (type == MOB_RFOX && bio != wgen::RUST_WOOD) continue;  // ab 1.89
            if (type == MOB_SFOX && bio != wgen::TUNDRA) continue;     // ab 2.06
        }
        Mob m;
        m.type = uint8_t(type);
        m.x = wx + 0.5f; m.y = float(y + 1); m.z = wz + 0.5f;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 4.f * mrnd();
        m.rng = mobRng | 1u;
        mobs.push_back(m);
        ++i;
    }
}

bool Game::lightCache(int x, int z) {  // Himmels- und Fackellicht des Chunks berechnen (zwischengespeichert)
    const int cx = World::floorDiv(x, CX), cz = World::floorDiv(z, CZ);
    if (!ratLight.valid || ratLight.cx != cx || ratLight.cz != cz) {
        const Chunk* c = world.find(cx, cz);
        if (!c) { ratLight.valid = false; return false; }
        std::vector<uint8_t> blk;
        const Chunk* nb[3][3];
        regionBlocks(world, *c, blk, nb);
        computeSkyLight(blk, ratLight.sky);
        ratLight.lit = computeTorchLight(*c, blk, nb, ratLight.torch);
        ratLight.valid = true; ratLight.cx = cx; ratLight.cz = cz;
    }
    return true;
}

bool Game::absoluteDark(int x, int y, int z) {
    if (!lightCache(x, z)) return false;
    const int lx = x - ratLight.cx * CX, lz = z - ratLight.cz * CZ;
    return ratLight.sky.at(lx, y, lz) == 0 && (!ratLight.lit || ratLight.torch.at(lx, y, lz) == 0);
}

void Game::spawnRats(float dt) {
    ratSpawnT += dt;
    if (ratSpawnT < 2.5f) return;  // ab 1.38 doppelt so oft versuchen (bis 1.37: alle 5 s)
    ratSpawnT = 0.f;
    if (dead || mobs.size() >= 300) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_CRYPT && std::fabs(m.x - pos.x) < 48.f && std::fabs(m.z - pos.z) < 48.f) ++near;
    if (near >= 10) return;  // ab 1.38 bis zu 10 Ratten in der Nähe (bis 1.37: 4)
    int lightChecks = 0;
    ratLight.valid = false;
    for (int tries = 0; tries < 40; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 12.f + 28.f * mrnd();
        const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(wx, wz)) continue;
        const int top = world.surfaceHeight(wx, wz);
        if (top < 12) continue;
        // Höhlenboden in dieser Spalte suchen (freie Zelle über festem Boden), nicht zu weit über/unter dem Spieler
        int cand[16], nc = 0;
        const int y0 = std::max(4, (int)pos.y - 24), y1 = std::min(top - 6, (int)pos.y + 24);
        for (int yy = y0; yy <= y1 && nc < 16; ++yy)  // ab 1.34 nur auf Stein
            if (world.get(wx, yy, wz) == AIR && world.get(wx, yy + 1, wz) == AIR && world.get(wx, yy - 1, wz) == STONE) cand[nc++] = yy;
        if (nc == 0) continue;
        const int y = cand[int(mrnd() * float(nc)) % nc];
        // absolute Dunkelheit: kein Himmelslicht und kein Fackel-/Lavalicht (wie es das Meshen berechnet). Das kostet etwas,
        // daher höchstens sechs solche Prüfungen pro Versuch (bis 1.37: drei).
        if (++lightChecks > 6) return;
        if (!absoluteDark(wx, y, wz) || !absoluteDark(wx, y + 1, wz)) continue;
        Mob m;
        m.type = MOB_CRYPT;
        m.hp = MOB_MAX_HP;  // Gruftschreiter: so viel Leben wie der Spieler
        m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 2.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
        return;
    }
}

void Game::spawnGhosts(float dt) {
    ghostSpawnT += dt;
    if (ghostSpawnT < NIGHT_SPAWN_EVERY) return;
    ghostSpawnT = 0.f;
    if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f || mrnd() > NIGHT_SPAWN_P) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_GHOST && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
    if (near >= NIGHT_SPAWN_MAX) return;
    ratLight.valid = false;
    for (int tries = 0; tries < 24; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
        const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(wx, wz)) continue;
        int gy = world.surfaceHeight(wx, wz);  // Boden: unter Laub, Stämmen und Pflanzen weitersuchen
        while (gy > 1) { const uint8_t g = world.get(wx, gy, wz); if (g == AIR || isLeaves(g) || isLog(g) || isCrossPlant(g) || isTorch(g)) --gy; else break; }
        const int y = gy + 1;  // erste freie Zelle über dem Boden
        if (y < 2 || y + 2 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
        const uint8_t below = world.get(wx, y - 1, wz);
        if (isLiquid(below) || world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR) continue;
        if (!noTorchLight(wx, y, wz) || !noTorchLight(wx, y + 1, wz)) continue;
        Mob m;
        m.type = MOB_GHOST;
        m.hp = MOB_MAX_HP;  // ab 1.54: 10 Herzen (vorher 8)
        m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 2.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
        return;
    }
}

void Game::spawnCrocs(float dt) {
    crocSpawnT += dt;
    if (crocSpawnT < 6.f) return;
    crocSpawnT = 0.f;
    if (dead || mobs.size() >= 300 || pos.y > float(lavafeat::TOP) + 40.f) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_CROC && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
    if (near >= 4) return;
    std::vector<lavafeat::Lake> lakes;
    lavafeat::forNear(int64_t(world.seed()), (int)pos.x - 40, (int)pos.z - 40, (int)pos.x + 40, (int)pos.z + 40, [&](const lavafeat::Lake& L) { if (world.lavaLakeReal(L)) lakes.push_back(L); });  // ab 1.94 nur Seen, die es wirklich gibt
    if (lakes.empty()) return;
    for (int tries = 0; tries < 12; ++tries) {
        const lavafeat::Lake& L = lakes[size_t(mrnd() * float(lakes.size())) % lakes.size()];
        const int lb = int(mrnd() * float(L.nl)) % L.nl;
        const float a = mrnd() * 6.2831853f, r = L.lr[lb] * (0.4f + 0.9f * mrnd());
        const int wx = (int)std::floor(L.lx[lb] + std::cos(a) * r), wz = (int)std::floor(L.lz[lb] + std::sin(a) * r);
        const float d = std::hypot(wx + 0.5f - pos.x, wz + 0.5f - pos.z);
        if (d < 12.f || d > 40.f || !world.loaded(wx, wz)) continue;
        int y = -1;
        for (int yy = lavafeat::TOP + 2; yy <= lavafeat::TOP + 6; ++yy)  // Boden der Halle über der Lava bzw. am Ufer
            if (world.get(wx, yy, wz) == AIR && world.get(wx, yy + 1, wz) == AIR && (mobSolid(wx, yy - 1, wz) || isLava(world.get(wx, yy - 1, wz)))) { y = yy; break; }
        if (y < 0) continue;
        Mob m;
        m.type = MOB_CROC;
        m.hp = MOB_MAX_HP;
        m.x = wx + 0.5f; m.y = isLava(world.get(wx, y - 1, wz)) ? float(y - 1) : float(y); m.z = wz + 0.5f;
        m.tx = L.lx[0]; m.tz = L.lz[0];
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 2.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
        return;
    }
}

void Game::spawnMummies(float dt) {
    mummySpawnT += dt;
    if (mummySpawnT < NIGHT_SPAWN_EVERY) return;
    mummySpawnT = 0.f;
    if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f || mrnd() > NIGHT_SPAWN_P) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_MUMMY && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
    if (near >= NIGHT_SPAWN_MAX) return;
    for (int tries = 0; tries < 24; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
        const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(wx, wz) || world.biomeAt(wx, wz) != wgen::DESERT) continue;
        const int gy = world.surfaceHeight(wx, wz);
        const int y = gy + 1;
        if (y < 2 || y + 2 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
        const uint8_t below = world.get(wx, gy, wz);
        if (below != SAND && below != SANDSTONE) continue;
        if (world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR) continue;
        Mob m;
        m.type = MOB_MUMMY;
        m.hp = MOB_MAX_HP;
        m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 2.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
        return;
    }
}

bool Game::spawnNightWalker(uint8_t type, bool (*biomeOk)(int), int maxNear) {
    int near = 0;
    for (const Mob& m : mobs) if (m.type == type && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
    if (near >= maxNear) return false;
    for (int tries = 0; tries < 24; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 16.f + 24.f * mrnd();
        const int wx = (int)std::floor(pos.x + std::cos(a) * r), wz = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(wx, wz) || !biomeOk(int(world.biomeAt(wx, wz)))) continue;
        int gy = world.surfaceHeight(wx, wz);  // unter Laub, Stämmen und Pflanzen weitersuchen
        while (gy > 1) { const uint8_t gb = world.get(wx, gy, wz); if (gb == AIR || isLeaves(gb) || isLog(gb) || isCrossPlant(gb) || isTorch(gb)) --gy; else break; }
        const int y = gy + 1;
        if (y < 2 || y + 3 >= CY || std::fabs(float(y) - pos.y) > 20.f) continue;
        const uint8_t below = world.get(wx, gy, wz);
        if (isLiquid(below) || isLeaves(below) || world.get(wx, y, wz) != AIR || world.get(wx, y + 1, wz) != AIR ||
            (mobColH(type) > 2.f && world.get(wx, y + 2, wz) != AIR)) continue;  // der Troll braucht drei Blöcke Platz
        Mob m;
        m.type = type;
        m.hp = MOB_MAX_HP * 1.5f;  // Troll und (ab 1.74) Yeti: 15 Herzen
        m.x = wx + 0.5f; m.y = float(y); m.z = wz + 0.5f;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 1.f + 2.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        mobs.push_back(m);
        return true;
    }
    return false;
}

void Game::spawnTrollsYetis(float dt) {
    if (dead || mobs.size() >= 300 || daynight::daylightAt(worldTime) > 0.f) { trollSpawnT = yetiSpawnT = 0.f; return; }
    trollSpawnT += dt; yetiSpawnT += dt;
    if (trollSpawnT >= NIGHT_SPAWN_EVERY) { trollSpawnT = 0.f; if (mrnd() < NIGHT_SPAWN_P) spawnNightWalker(MOB_TROLL, trollBiome, NIGHT_SPAWN_MAX); }
    if (yetiSpawnT >= NIGHT_SPAWN_EVERY) { yetiSpawnT = 0.f; if (mrnd() < NIGHT_SPAWN_P) spawnNightWalker(MOB_YETI, yetiBiome, NIGHT_SPAWN_MAX); }
}

bool Game::noTorchLight(int x, int y, int z) {  // wie absoluteDark, aber ohne Himmelslicht (nachts ist der Himmel dunkel)
    if (!lightCache(x, z)) return false;
    const int lx = x - ratLight.cx * CX, lz = z - ratLight.cz * CZ;
    return !ratLight.lit || ratLight.torch.at(lx, y, lz) == 0;
}

void Game::updateMobs(float dt) {
    // gelegentlich neue Tiere: alle 20 s, wenn in der Nähe weniger als 10 sind, eine Gruppe 3-8 Chunks entfernt
    mobSpawnT += dt;
    if (mobSpawnT >= 20.f) {
        mobSpawnT = 0.f;
        // ab 2.03 Mehrspieler: abwechselnd um den Gastgeber und um einen Mitspieler
        float cx0 = pos.x, cz0 = pos.z;
        if (mpRole == MP_HOST && !mpPeers.empty()) {
            const int pick = int(mrnd() * float(mpPeers.size() + 1)) % int(mpPeers.size() + 1);
            if (pick > 0 && mpPeers[size_t(pick - 1)].joined && mpPeers[size_t(pick - 1)].hasPos) { cx0 = mpPeers[size_t(pick - 1)].x; cz0 = mpPeers[size_t(pick - 1)].z; }
        }
        int near = 0;
        for (const Mob& m : mobs) if (m.type != MOB_CRYPT && m.type != MOB_CROC && m.type != MOB_GHOST && m.type != MOB_EAGLE && m.type != MOB_MUMMY && m.type != MOB_TROLL && m.type != MOB_YETI && std::fabs(m.x - cx0) < 128.f && std::fabs(m.z - cz0) < 128.f) ++near;
        if (near < 10 && !offsets.empty()) {
            const int pcx = World::floorDiv(int(std::floor(cx0)), CX), pcz = World::floorDiv(int(std::floor(cz0)), CZ);
            const auto& o = offsets[size_t(mrnd() * float(offsets.size())) % offsets.size()];
            const int d2 = o.first * o.first + o.second * o.second;
            const int cheb = std::max(std::abs(o.first), std::abs(o.second));
            (void)d2;
            if (cheb >= 2 && cheb <= MOB_CHUNKS && world.find(pcx + o.first, pcz + o.second)) spawnPack(pcx + o.first, pcz + o.second);
        }
    }
    if (inSulfurNow()) { spawnSulfurMobs(dt); updateWardenSpawn(dt); }  // ab 1.81: in der Schwefeltiefe nur ihre eigenen Wesen (ab 1.85 dazu Salzkrabben und der Basaltkönig)
    else {
        spawnRats(dt);
        spawnGhosts(dt);
        spawnMummies(dt);  // ab 1.72
        spawnCrocs(dt);    // ab 1.89 Magmakrokodile an den Lavaseen in der Tiefe
        spawnTrollsYetis(dt);  // ab 1.73
        spawnEagles(dt);
        spawnJellies(dt);
        spawnOrcas(dt);    // ab 1.90 Orcas im Ozean
        updateFeatureCaves(dt);  // ab 1.75 Spinnen, Königin, Quallen der Pilzhöhle
    }
    const bool ghostDay = daynight::daylightAt(worldTime) > 0.f;
    auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
    auto liquidF = [&](int x, int y, int z) { return isLiquid(world.get(x, y, z)); };
    auto waterF = [&](int x, int y, int z) { return isWaterLike(world.get(x, y, z)); };  // ab 1.73 schwimmen
    auto lavaF = [&](int x, int y, int z) { return isLava(world.get(x, y, z)); };
    const float nightK = 1.f - daynight::daylightAt(worldTime);  // ab 1.73: Wesen der Nacht
    const bool ratProof = fullArmorSet(inv.armor, ARMOR_RUBY);  // volle Rubin- (oder Schatten-)Rüstung: Tiere können nichts anhaben
    for (size_t i = 0; i < mobs.size();) {
        if (tickMobEffects(i, dt)) continue;  // ab 1.67: Nachschaden der Zauberstäbe (Tier kann dabei sterben)
        Mob& m = mobs[i];
        const float effMul = m.slowT > 0.f ? 0.35f : 1.f;  // ab 1.67: Frost verlangsamt
        const bool stunned = m.stunT > 0.f;                // ab 1.67: Blitz lähmt (keine Bewegung, kein Angriff)
        if ((m.type == MOB_CRYPT || m.type == MOB_CROC || m.type == MOB_GHOST || m.type == MOB_MUMMY || m.type == MOB_TROLL || m.type == MOB_YETI || mobClimbs(m.type)) && (std::fabs(m.x - pos.x) > 80.f || std::fabs(m.z - pos.z) > 80.f) && !mpNearAnyPeer(m.x, m.z, 80.f)) {  // weit weg: verschwindet (ab 2.03 von allen Spielern)
            mobs[i] = mobs.back(); mobs.pop_back(); continue;
        }
        if (skinHumanoid(m.type) && (m.vanish >= 0.f || (ghostDay && m.hp > 0.f))) {  // ab 1.72: bei Tagesanbruch versinkt die Mumie im Sand (ab 1.73 Troll und Yeti ebenso)
            if (m.vanish < 0.f) { m.vanish = 0.f; m.chaseT = 0.f; m.speed = 0.f; }
            m.vanish += dt * 0.7f;
            m.hurt = std::max(0.f, m.hurt - dt);
            if (m.vanish > 2.1f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
            ++i;
            continue;
        }
        if (m.type == MOB_GHOST) {  // Geist: besiegt oder Tagesanbruch -> versinkt langsam im Boden und ist weg, sobald nichts mehr zu sehen ist
            if (m.vanish < 0.f && (m.hp <= 0.f || ghostDay)) {
                if (m.hp <= 0.f && mrnd() < 0.5f) spawnDrop(ECTOPLASM, m.x, m.y + 0.8f, m.z);  // ab 1.54: besiegt -> 50 % Ektoplasma
                if (m.hp <= 0.f) { ++stats.kills[MOB_GHOST]; achKill(MOB_GHOST, mpRole == MP_HOST ? m.hitBy : -1); }
                m.vanish = 0.f; m.hp = std::max(m.hp, 0.01f); m.chaseT = 0.f; m.speed = 0.f;
            }
            if (m.vanish >= 0.f) {
                m.vanish += dt * 0.7f;           // etwa 2,6 s, bis auch der Kopf im Boden ist
                m.hurt = std::max(0.f, m.hurt - dt);
                if (m.vanish > 1.85f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
                ++i;
                continue;
            }
        }
        if (m.type == MOB_ORCA) {  // ab 1.90 Orca: schwimmt im Ozean, greift nur an, wenn man ihn angreift
            if (std::fabs(m.x - pos.x) > 128.f || std::fabs(m.z - pos.z) > 128.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
            if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z)))
                { if (!stunned) updateOrca(m, dt * effMul); }
            if (m.y < -20.f) m.hp = 0.f;
            if (m.hp <= 0.f) { killMob(i); continue; }
            ++i;
            continue;
        }
        if (m.type == MOB_JELLY) {  // ab 1.62 Qualle: treibt langsam im Wasser, wehrt sich nicht
            if (std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
            if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z)))
                { if (!stunned) updateJelly(m, dt * effMul); }
            if (m.y < -20.f) m.hp = 0.f;
            if (m.hp <= 0.f) { killMob(i); continue; }
            ++i;
            continue;
        }
        if (m.type == MOB_SALTCRAB && (!inSulfurNow() || std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f)) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }  // ab 1.85
        if (sulfurMob(m.type)) {  // ab 1.81 Basaltkoloss und Glimmauge: eigenes Verhalten, nur in der Schwefeltiefe
            if (!inSulfurNow() || std::fabs(m.x - pos.x) > 96.f || std::fabs(m.z - pos.z) > 96.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
            if (std::fabs(m.x - pos.x) < MOB_RANGE && std::fabs(m.z - pos.z) < MOB_RANGE && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
                if (stunned) { m.speed = 0.f; m.mode = 0; }
                else if (m.type == MOB_WALKER) updateWalker(m, dt * effMul, solidF, liquidF, waterF, lavaF);
                else if (m.type == MOB_WARDEN) updateWarden(m, dt * effMul, solidF, liquidF, waterF, lavaF);
                else updateEye(m, dt * effMul);
            }
            if (m.y < -20.f) m.hp = 0.f;
            if (m.hp <= 0.f) { killMob(i); continue; }
            ++i;
            continue;
        }
        if (m.type == MOB_EAGLE) {  // ab 1.61 Goldadler: eigener Flug, größerer Bereich (er fliegt von Insel zu Insel)
            if (std::fabs(m.x - pos.x) > 220.f || std::fabs(m.z - pos.z) > 220.f) { mobs[i] = mobs.back(); mobs.pop_back(); continue; }
            if (std::fabs(m.x - pos.x) < 160.f && std::fabs(m.z - pos.z) < 160.f && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
                if (!stunned) updateEagle(m, dt * effMul, ratProof);
                m.callT -= dt;
                if (m.callT <= 0.f) { m.callT = 6.f + 10.f * mrnd(); mobSound(m, 0); }
            }
            if (m.y < -20.f) m.hp = 0.f;
            if (m.hp <= 0.f) { killMob(i); continue; }
            ++i;
            continue;
        }
        // ab 1.66: Tiere sparsamer aktualisieren: ruhige Tiere ab 24 Blöcken nur jeden 2., ab 40 Blöcken jeden 4. Takt
        // (ab 1.96 ab 64 Blöcken jeden 8. Takt)
        // (dann mit entsprechend größerem Zeitschritt; gezeichnet wird weich über die Takte dazwischen)
        if (m.stepI != 0) {
            if (m.hp <= 0.f) { killMob(i); continue; }
            if (m.hurt <= 0.f && m.aggroT <= 0.f) { ++i; continue; }
            m.stepI = 0; m.stepN = 1;  // getroffen: sofort wieder jeden Takt
        }
        // ab 2.03 Mehrspieler: Ziel ist der nächste lebende Spieler (Gastgeber oder Mitspieler)
        float tpx = pos.x, tpy = pos.y, tpz = pos.z; int tWho = -1; bool tDead = dead;
        if (mpRole == MP_HOST) mpNearestPlayer(m.x, m.z, tpx, tpy, tpz, tWho, tDead);
        {
            const float fdx = m.x - tpx, fdz = m.z - tpz, fd2 = fdx * fdx + fdz * fdz;
            // ab 2.07 auch Jäger, solange sie weiter als 40 Blöcke weg sind und nicht jagen (sie bemerken einen höchstens auf 24 Blöcke)
            const bool calm = m.aggroT <= 0.f && m.chaseT <= 0.f && m.hurt <= 0.f && m.panicT <= 0.f && m.poisonLeft <= 0.f && m.onGround &&
                              (!mobHunts(m.type) || fd2 > 40.f * 40.f) &&
                              m.dotT <= 0.f && m.slowT <= 0.f && m.stunT <= 0.f;
            m.stepN = !calm ? 1 : (fd2 > 64.f * 64.f ? 8 : (fd2 > 40.f * 40.f ? 4 : (fd2 > 24.f * 24.f ? 2 : 1)));
        }
        const float dtS = dt * float(m.stepN);
        const bool nearP = std::fabs(m.x - tpx) < MOB_RANGE && std::fabs(m.z - tpz) < MOB_RANGE;  // nur bis 4 Chunks (ab 2.03 um jeden Spieler)
        if (nearP && world.loaded((int)std::floor(m.x), (int)std::floor(m.z))) {
            // Gruftschreiter: jagt den Spieler in der Nähe. Tiere, die sich wehren (Fuchs, Krabbe, Krokodil, Wildschwein, Skorpion),
            // tun das nur nach einem Treffer (aggroT). Beide beißen höchstens einmal pro Sekunde für 2 Herzen.
            m.aggroT = std::max(0.f, m.aggroT - dtS);
            if (!calmMobs() && !stunned && (mobHunts(m.type) || m.type == MOB_GHOST || m.aggroT > 0.f)) {  // friedlich (ab 1.47): niemand greift an
                m.attackCD = std::max(0.f, m.attackCD - dtS);
                const float dx = tpx - m.x, dz = tpz - m.z, dy = tpy - m.y, hd = std::sqrt(dx * dx + dz * dz);
                m.rage = nightHunter(m.type) ? nightK : 0.f;  // ab 1.73: nachts schneller und aufmerksamer
                float range = mobClimbs(m.type) ? 20.f : (mobHunts(m.type) || m.type == MOB_GHOST) ? 14.f + 8.f * m.rage : 24.f;  // ab 1.75 Spinnen: 20 Blöcke
                if (m.aggroT <= 0.f && m.chaseT <= 0.f) range *= stealthMul();  // ab 1.95 Schattenmantel: erst viel näher bemerkt (ab 2.06 auch Schleiermond)
                if (tDead || hd > 32.f) m.aggroT = 0.f;  // Spieler weg: der Ärger ist vorbei
                if (!tDead && hd < range && std::fabs(dy) < (mobClimbs(m.type) ? 14.f : 5.f)) {  // Spinnen klettern hinterher
                    m.burrowT = 0.f;  // eine eingegrabene Krabbe kommt heraus
                    m.chaseT = 0.25f;
                    const float reach = mobInfo(m.type).radius * mobInfo(m.type).scale + BODY_R + 0.35f;
                    // ab 2.06: der Geist hält beim Angreifen seine Richtung, wenn er schon ganz nah ist (sonst dreht er sich um
                    // den Spieler herum hin und her) und bleibt vor ihm stehen, statt in ihn hinein- und wieder zurückzuschweben
                    if (m.type != MOB_GHOST || hd > reach + 0.6f) m.targetYaw = std::atan2(dx, -dz);
                    if (m.type == MOB_GHOST && hd < reach + 0.25f) m.holdT = 0.15f;
                    if (hd < reach && dy > -1.2f && dy < 1.0f) {
                        m.speed = std::min(m.speed, 0.3f);  // nicht in den Spieler hineinlaufen
                        if (m.attackCD <= 0.f) {
                            m.attackCD = m.type == MOB_QUEEN ? 1.3f : 1.f;
                            // Gruftschreiter: wie ein Eisenschwert (3 Herzen), sonst 2 Herzen; ab 1.72 Mumie so stark wie der Gruftschreiter,
                            // ab 1.73 auch Yeti und Geist (der Geist nachts), Troll 3,5 Herzen
                            const float dmg = m.type == MOB_SPIDER ? 2.f : m.type == MOB_QUEEN ? 8.f :  /* ab 1.75 Spinne 1 Herz, Königin 4 Herzen */
                                              nightHunter(m.type) ? NIGHT_HUNTER_DMG :  /* ab 1.94 alle gleich: 50 HP ohne Rüstung */ ((mobHunts(m.type) || m.type == MOB_GHOST) ? 6.f : 4.f);
                            if (tWho >= 0) mpHurtPeer(tWho, dmg, causeMob(m.type), m.x, m.z);  // ab 2.03 trifft einen Mitspieler (Rüstung rechnet er selbst)
                            else if (!ratProof) { const float hp0 = hp; hurt(dmg, false, causeMob(m.type)); thornsBack(m, hp0); if (hp < hp0) knockFrom(m.x, m.z, knockFor(dmg), 4.f); }  // ab 1.91 mit Rückstoß, ab 1.95 Dornenreif
                            else sfx.play(SM_STONE, SK_HIT, 0.4f);
                        }
                    }
                }
            }
            {   // Spieler läuft gegen das Tier: es wird langsam weggeschoben, der Spieler kommt nur so schnell nach
                const MobInfo& mi = mobInfo(m.type);
                const float pdx = m.x - pos.x, pdz = m.z - pos.z, pd = std::sqrt(pdx * pdx + pdz * pdz);
                const float rr = mi.radius * mi.scale + BODY_R;
                if (!dead && pd < rr && pd > 1e-4f && m.y < pos.y + BODY_H && pos.y < m.y + mi.height * mi.scale) {
                    const float ux = pdx / pd, uz = pdz / pd;
                    const float push = std::min(rr - pd, 1.5f * dt);  // höchstens 1,5 Blöcke pro Sekunde
                    if (!mobBlocked(solidF, m.x + ux * push, m.y + 0.01f, m.z, mi.radius, mi.height)) m.x += ux * push;
                    if (!mobBlocked(solidF, m.x, m.y + 0.01f, m.z + uz * push, mi.radius, mi.height)) m.z += uz * push;
                    const float qx = m.x - pos.x, qz = m.z - pos.z, qd = std::sqrt(qx * qx + qz * qz);
                    if (qd < rr && qd > 1e-4f) {  // noch zu nah: Spieler zurücksetzen (er wird gebremst)
                        const float back = (rr - qd) * 0.9f, bx = -qx / qd * back, bz = -qz / qd * back;
                        if (!collides(pos.x + bx, pos.y, pos.z)) pos.x += bx;
                        if (!collides(pos.x, pos.y, pos.z + bz)) pos.z += bz;
                    }
                }
            }
            // ab 1.77 ruft die Königin keine kleinen Spinnen mehr herbei (es gibt nur die paar um sie herum)
            if (stunned) { m.speed = 0.f; m.chaseT = 0.f; }  // gelähmt: steht still
            else mobUpdate(m, dtS * effMul, solidF, liquidF, waterF, lavaF);
            m.callT -= dtS;  // ab 1.62: ab und zu ein Ruf (alle 5-14 s)
            if (m.callT <= 0.f) { m.callT = 5.f + 9.f * mrnd(); mobSound(m, 0); }
            // Gift (Schwert, ab 1.87 Schwefelstab): siehe tickMobEffects, wirkt dort auf alle Tiere
            if (m.y < -20.f) m.hp = 0.f;
        }
        if (m.hp <= 0.f) { killMob(i); continue; }
        ++i;
    }
}

void Game::addCorpse(const Mob& m) {
    if (m.type == MOB_GHOST) return;  // der Geist versinkt im Boden
    Corpse c;
    float light, torchL, blueL;
    approxLight(m.x, m.y + 0.5f, m.z, light, torchL, blueL);
    mobMesh(m, float(clockT), light, c.v, torchL);
    if (c.v.empty()) return;
    for (Vertex& v : c.v) { v.sky = light; if (blueL > 0.f) v.blue = blueL; }
    c.x = m.x; c.y = m.y; c.z = m.z; c.ax = std::sin(m.yaw); c.az = -std::cos(m.yaw);  // Achse = Blickrichtung: kippt zur Seite
    c.r = mobInfo(m.type).radius * mobInfo(m.type).scale;
    corpses.push_back(std::move(c));
    if (corpses.size() > 24) corpses.erase(corpses.begin());
}

void Game::updateCorpses(float dt) {
    for (size_t i = 0; i < corpses.size();) {
        corpses[i].t += dt;
        if (corpses[i].t >= CORPSE_TIME) { corpses[i] = std::move(corpses.back()); corpses.pop_back(); } else ++i;
    }
}

// Ecken eines kippenden Tiers: Drehung um die Kante auf der Seite, zu der es fällt (Achse = Blickrichtung)
void Game::corpsePose(const Corpse& c, std::vector<Vertex>& out, float& alpha) {
    const float k = std::min(1.f, c.t / 0.45f), ang = 1.5707963f * k * k;
    alpha = 1.f - std::max(0.f, std::min(1.f, (c.t - 0.55f) / (CORPSE_TIME - 0.55f)));
    const float ca = std::cos(ang), sa = std::sin(ang);
    const float dx = -c.az, dz = c.ax;  // Fallrichtung
    const float px = c.x + dx * c.r, pz = c.z + dz * c.r, py = c.y;
    out = c.v;
    for (Vertex& v : out) {
        const float vx = v.x - px, vy = v.y - py, vz = v.z - pz;
        // Rodrigues: k = (ax, 0, az)
        const float kx = c.ax, kz = c.az;
        const float cxv = 0.f * vz - kz * vy, cyv = kz * vx - kx * vz, czv = kx * vy - 0.f * vx;  // k x v
        const float kd = kx * vx + kz * vz;
        v.x = px + vx * ca + cxv * sa + kx * kd * (1.f - ca);
        v.y = py + vy * ca + cyv * sa;
        v.z = pz + vz * ca + czv * sa + kz * kd * (1.f - ca);
    }
}

void Game::killMob(size_t i) {
    const Mob m = mobs[i];
    if (m.y < -15.f) { mobs.erase(mobs.begin() + long(i)); return; }  // ab 2.01 unter die Welt gefallen: still weg (ohne Beute und Geräusch)
    addCorpse(interpMob(m));  // ab 1.79
    mobSound(m, 1);  // ab 1.62: Todesgeräusch
    if (m.type < GameStats::MOBS) ++stats.kills[m.type];
    achKill(m.type, mpRole == MP_HOST ? m.hitBy : -1);  // ab 2.33
    mobs.erase(mobs.begin() + long(i));
    if (mpRole == MP_CLIENT) return;  // ab 2.03: die Beute kommt vom Gastgeber
    mpOnMobKilled(m);
    mpLootTo = (mpRole == MP_HOST && m.hitBy >= 0 && mpPeerById(m.hitBy)) ? m.hitBy : -1;  // getötet von einem Mitspieler: Beute an ihn
    mpLootBuf.clear();
    const float y = m.y + 0.4f;
    if (m.type == MOB_SCORPION || m.type == MOB_CRAB || m.type == MOB_SALTCRAB) {  // 1-3 Chitin (ab 1.85 auch die Salzkrabbe) (Skorpion dazu weiterhin die Giftflasche)
        const int n = 1 + int(mrnd() * 3.f) % 3;
        for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y, m.z);
        if (m.type == MOB_SCORPION) spawnDrop(POISON_BOTTLE, m.x, y, m.z);
    }
    else if (m.type == MOB_CRYPT) {
        if (mrnd() < 0.25f) spawnDrop(IRON_SWORD, m.x, y + 0.5f, m.z);
        if (mrnd() < CRYPT_KEY_P) spawnDropStack(Stack{XITEM, 1, XI_SILVER_KEY}, m.x, y + 0.6f, m.z);  // ab 2.09 Silberschlüssel
    }
    else if (m.type == MOB_MUMMY) { const int n = int(mrnd() * 4.f) % 4; for (int k = 0; k < n; ++k) spawnDrop(CLOTH, m.x, y + 0.4f, m.z); }  // ab 1.72: 0-3 Stoff
    else if (m.type == MOB_TROLL) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(LEATHER, m.x, y + 0.4f, m.z); }  // ab 1.73: 1-3 Leder
    else if (m.type == MOB_YETI) {  // ab 1.73: 1-3 Schneebälle und 1-2 Leder
        const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(SNOWBALL, m.x, y + 0.4f, m.z);
        const int l = 1 + int(mrnd() * 2.f) % 2; for (int k = 0; k < l; ++k) spawnDrop(LEATHER, m.x, y + 0.4f, m.z);
    }
    else if (m.type == MOB_JELLY) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(JELLY_GOO, m.x, y, m.z); }  // ab 1.63: 1-3 Quallengelee
    else if (m.type == MOB_ORCA) {  // ab 1.90: 8 bis 16 Walfett
        const int n = 8 + int(mrnd() * 9.f) % 9;
        spawnDropStack(Stack{XITEM, uint8_t(n), XI_WHALE_FAT}, m.x, y + 0.3f, m.z);
    }
    else if (m.type == MOB_SPIDER) { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y, m.z); }  // ab 1.76: 1-3 Chitin (vorher Seide)
    else if (m.type == MOB_QUEEN) {  // ab 1.76: 3-5 Chitin und das Spinnenherz; das Nest bleibt danach leer
        const int n = 3 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(CHITIN, m.x, y + 0.5f, m.z);
        spawnDropStack(Stack{XITEM, 1, XI_HEART}, m.x, y + 0.8f, m.z);
        queensDone.insert(nestKey(int(m.tx), int(m.tz)));
    }
    else if (m.type == MOB_WALKER) {  // ab 1.81: 1-3 Basalt, zur Hälfte ein Schwefelkristall
        const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_BASALT}, m.x, y + 0.8f, m.z);
        if (mrnd() < 0.5f) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x, y + 1.f, m.z);
    }
    else if (m.type == MOB_EYE) { const int n = 1 + int(mrnd() * 2.f) % 2; for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x, y + 0.4f, m.z); }  // ab 1.81: 1-2 Schwefelkristalle
    else if (m.type == MOB_WARDEN) wardenDefeated(m, y);  // ab 1.85
    else if (m.type == MOB_EAGLE) { if (mrnd() < 0.5f) spawnDrop(FEATHER, m.x, y + 0.3f, m.z); }  // ab 1.61: 0 oder 1 Feder  // Gruftschreiter: ab 1.50 nur zu 25 % sein Eisenschwert
    else { const int n = 1 + int(mrnd() * 3.f) % 3; for (int k = 0; k < n; ++k) spawnDrop(MEAT, m.x, y, m.z); }  // 1-3 Fleisch
    if (m.type == MOB_BOAR || m.type == MOB_FOX || m.type == MOB_RFOX || m.type == MOB_SFOX || m.type == MOB_LYNX) {  // Wildschwein, Fuchs und Luchs: zusätzlich 1-3 Leder
        const int n = 1 + int(mrnd() * 3.f) % 3;
        for (int k = 0; k < n; ++k) spawnDrop(LEATHER, m.x, y, m.z);
    }
    if (mpLootTo >= 0) {  // ab 2.03
        if (MpPeer* lp = mpPeerById(mpLootTo)) mpSendLoot(*lp, m.x, m.y + 0.4f, m.z, mpLootBuf);
        mpLootTo = -1; mpLootBuf.clear();
        return;
    }
    {   // ab 2.01 leiser mit der Entfernung (vorher überall gleich laut, auch bei Tieren weit weg)
        const float ddx = m.x - pos.x, ddy = m.y - pos.y, ddz = m.z - pos.z;
        const float vol = 0.5f * std::max(0.f, 1.f - std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz) / LOOT_SOUND_R);
        if (vol > 0.02f) sfx.play(SM_DIRT, SK_BREAK, vol);
    }
    needsSave = true;
}

void Game::hitMob(size_t best, float dmg, V3 d, bool swordHit, bool melee) {  // dmg in alten Einheiten (Schwerttabelle usw.), ab 1.69 x10; melee ab 1.95 (Accessoires)
    dmg *= HP_SCALE * soupBoost();  // ab 1.78 Gemüsesuppe: 15 % mehr Schaden
    if (melee) {  // ab 1.95 Accessoires im Nahkampf
        dmg *= rageMul();
        Mob& t = mobs[best];
        if (wearsAcc(ACC_VENOM)) t.poisonLeft = std::max(t.poisonLeft, ACC_VENOM_S * 2.f * HP_SCALE);  // Gift: 20 HP je Sekunde
        if (wearsAcc(ACC_SPARK) && frand() < ACC_SPARK_P) { t.fireT = 3.f; t.dotT = 3.f; t.dotTick = 0.f; }  // wie der Feuerstab; ab 1.99 immer (vorher 10 Prozent)
    }
    if (sulfurMob(mobs[best].type) && mobs[best].type != MOB_WARDEN) dmg *= SULFUR_HIT_MUL;  // ab 1.82: Basaltkoloss und Glimmauge nehmen nur halben Schaden
    Mob& m = mobs[best];
    {   const MobInfo& ni = mobInfo(m.type); addDmgNum(m.x, m.y + ni.height * ni.scale + 0.2f, m.z, dmg); }  // ab 1.67 Schadenszahl
    stats.dmgDealt += std::min(dmg, std::max(0.f, m.hp));
    m.hp -= dmg;
    m.hurt = 0.35f;
    if (m.type != MOB_GHOST && m.type != MOB_JELLY) {  // ab 1.62 Blutpartikel
        const MobInfo& bi = mobInfo(m.type);
        spawnBlood(m.x, m.y + bi.height * bi.scale * 0.6f, m.z, 10);
    }
    m.panicT = (mobHunts(m.type) || m.type == MOB_GHOST || mobDefends(m.type) || sulfurMob(m.type)) ? 0.f : 5.f;  // ab 1.81 Wesen der Schwefeltiefe fliehen nicht  // Gruftschreiter greift weiter an, andere wehren sich, der Pinguin flieht
    if (calmMobs()) m.panicT = 5.f;  // friedlich (ab 1.48, ab 1.76 auch unsterblich): angreifen geht, aber getroffene Mobs fliehen nur und schlagen nie zurück
    if (mobDefends(m.type)) { m.aggroT = 30.f; m.burrowT = 0.f; }
    m.vy = 4.f;  // kleiner Rückstoß
    // ab 1.53: ein Schwert stößt doppelt so weit zurück (1,2 statt 0,6 Blöcke); in kleinen Schritten, damit nichts durch Wände rutscht
    const float kb = (swordHit ? 1.2f : 0.6f) * (melee && wearsAcc(ACC_FIST) ? ACC_FIST_KB : 1.f);  // ab 1.95 Kraftfaust
    auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
    const MobInfo& mi = mobInfo(m.type);
    const int ksteps = int(std::lround(kb / 0.2f));
    const float kx = d.x * kb / float(ksteps), kz = d.z * kb / float(ksteps);
    for (int k = 0; k < ksteps; ++k) {
        if (mobBlocked(solidF, m.x + kx, m.y + 0.05f, m.z + kz, mi.radius, mi.height)) break;
        m.x += kx; m.z += kz;
    }
    if (calmMobs() || (!mobHunts(m.type) && !mobDefends(m.type))) m.targetYaw = std::atan2(d.x, -d.z);  // vom Spieler weg
    sfx.playRec(REC_MOBHIT, 0.7f);  // ab 1.46: Trefferaufnahme für alle Tiere
    if (m.hp <= 0.f) {  // ab 2.33 Erfolge: besiegt mit diesem Zauberstab; der Geist zählt beim Mitspieler hier (sein Ende rechnet der Gastgeber)
        if (achWand >= 0 && achWand < 3) achMark(ach::THREE_WANDS, achWand);
        if (m.type == MOB_GHOST && mpRole == MP_CLIENT) achKill(MOB_GHOST, -1);
    }
    mpSendHit(m);  // ab 2.03 Mitspieler: der Gastgeber übernimmt den Treffer
    if (m.hp <= 0.f && m.type != MOB_GHOST) killMob(size_t(best));  // der Geist versinkt stattdessen (updateMobs)
    needsSave = true;
}

// Antippen trifft ein Tier, wenn es näher ist als der anvisierte Block (Reichweite 4)
bool Game::tryAttack() {
    const V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
    const RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
    float blockD = 1e9f;
    if (h.hit) { const float bx = h.x + 0.5f - e.x, by = h.y + 0.5f - e.y, bz = h.z + 0.5f - e.z; blockD = std::sqrt(bx * bx + by * by + bz * bz) - 0.5f; }
    int best = -1;
    float bt = 4.f;
    for (size_t i = 0; i < mobs.size(); ++i) {
        const float t = mobRayHit(mobs[i], e.x, e.y, e.z, d.x, d.y, d.z, 4.f);
        if (t >= 0.f && t < bt && t < blockD) { bt = t; best = int(i); }
    }
    // ab 2.04 Mehrspieler: andere Spieler lassen sich ebenfalls schlagen (wenn sie näher sind als Tier und Block)
    float pt = std::min(bt, blockD);
    const int peer = mpActive() ? mpPickPeer(e, d, pt) : -1;
    if (best < 0 && peer < 0) return false;
    if (clockT - lastAttackT < (wearsAcc(ACC_FIST) ? ACC_FIST_CD : 0.5f)) return true;  // höchstens ein Schlag alle 0,5 s (ab 1.95 mit Kraftfaust 0,45 s)
    lastAttackT = clockT;
    Mob* mp = peer < 0 ? &mobs[size_t(best)] : nullptr;
    Stack& held = inv.slots[selected];
    const bool swordHit = !held.empty() && isSword(held.type);  // vor der Abnutzung merken (das Schwert kann dabei zerbrechen)
    float dmg = 1.f;  // Faust: halbes Herz
    SwordInfo si; ToolInfo ti;
    if (!held.empty() && swordInfo(held.type, si)) {
        dmg = si.damage;
        const int pc = swordPoison(held.dmg);
        if (pc > 0 && mp) { mp->poisonLeft = 10.f * HP_SCALE; mp->poisonT = 0.f; held.dmg = withPoison(held.dmg, pc - 1); }  // bis zu 5 Herzen Gift
        const int w = swordWear(held.dmg) + 1;
        if (w >= si.maxDur) { held = Stack(); sfx.play(SM_STONE, SK_BREAK, 0.6f); }
        else held.dmg = uint16_t((held.dmg & 0xF000) | w);
    } else if (!held.empty() && toolInfo(held.type, ti)) {
        dmg = 2.f + float(std::min(ti.tier, 3)) * 0.5f;  // ab 1.37: Feueropal, Glasit, Frostium, Rubin wie Diamant
        if (held.dmg + 2 >= ti.maxDur) held = Stack(); else held.dmg = uint16_t(held.dmg + 2);
    }
    if (peer >= 0) {
        // Schaden wie bei einem Tier (Gemüsesuppe, Zornstein), Rüstung rechnet der Getroffene selbst; Rückstoß vom Schlagenden weg
        const float pd = dmg * soupBoost() * rageMul();
        mpHitPlayer(peer, pd, swordHit || wearsAcc(ACC_FIST));
        swingPh = 0.f;
        needsSave = true;
        return true;
    }
    hitMob(size_t(best), dmg, d, swordHit, true);
    swingPh = 0.f;
    needsSave = true;
    return true;
}

// Landeplatz auf einer Insel: oberster fester Block (auch Laub) an einer zufälligen Stelle nahe der Mitte
bool Game::eagleSpot(const wgen::Gen::Island& is, float& x, float& y, float& z) {
    for (int tries = 0; tries < 6; ++tries) {
        const float a = mrnd() * 6.2831853f, r = float(is.R) * 0.55f * mrnd();
        const int wx = (int)std::floor(float(is.x) + std::cos(a) * r), wz = (int)std::floor(float(is.z) + std::sin(a) * r);
        if (!world.loaded(wx, wz)) continue;
        for (int yy = CY - 2; yy > wgen::ISLAND_LOW - 6; --yy) {
            const uint8_t b = world.get(wx, yy, wz);
            if (b == AIR || isCrossPlant(b)) continue;
            auto freeC = [&](int fy) { const uint8_t c = world.get(wx, fy, wz); return c == AIR || isCrossPlant(c); };  // Wildgras (ab 1.62) stört nicht
            if (isLiquid(b) || !freeC(yy + 1) || !freeC(yy + 2)) break;
            x = wx + 0.5f; y = float(yy + 1); z = wz + 0.5f;
            return true;
        }
    }
    return false;
}

void Game::eaglePickTarget(Mob& m) {  // nächstes Ziel: eine andere Insel in der Nähe (sonst dieselbe, an anderer Stelle)
    std::vector<wgen::Gen::Island> isl;
    world.islandsNear(m.x - 150.0, m.z - 150.0, m.x + 150.0, m.z + 150.0, isl);
    std::vector<const wgen::Gen::Island*> other;
    const wgen::Gen::Island* here = nullptr;
    for (const auto& is : isl) {
        const float d = std::hypot(float(is.x) - m.x, float(is.z) - m.z);
        if (d < float(is.R) + 4.f) here = &is;
        else if (std::hypot(float(is.x) - pos.x, float(is.z) - pos.z) < 140.f) other.push_back(&is);  // ab 1.63: nur Inseln, die nah genug am Spieler liegen (weiter weg würde der Adler nicht mehr bewegt)
    }
    for (int k = 0; k < 4; ++k) {
        const wgen::Gen::Island* t = !other.empty() && (here == nullptr || mrnd() < 0.8f) ? other[size_t(mrnd() * float(other.size())) % other.size()] : here;
        if (!t) break;
        if (eagleSpot(*t, m.tx, m.ty, m.tz)) { m.mode = 1; m.modeT = 0.f; return; }
    }
    // kein Landeplatz geladen: eine Runde in der Nähe drehen
    const float a = mrnd() * 6.2831853f;
    m.tx = m.x + std::cos(a) * 30.f; m.tz = m.z + std::sin(a) * 30.f; m.ty = -1.f;
    m.mode = 1; m.modeT = 0.f;
}

void Game::updateEagle(Mob& m, float dt, const bool ratProof) {
    const float PI = 3.14159265f;
    auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z); };
    const MobInfo& mi = mobInfo(m.type);
    m.hurt = std::max(0.f, m.hurt - dt);
    m.aggroT = std::max(0.f, m.aggroT - dt);
    m.attackCD = std::max(0.f, m.attackCD - dt);
    m.panicT = std::max(0.f, m.panicT - dt);
    if (m.flapPh == 0.f) m.flapPh = float(m.rng % 628) * 0.01f + 0.01f;
    if (m.aggroT > 0.f && !calmMobs() && !dead) m.mode = 2;
    else if (m.mode == 2) eaglePickTarget(m);
    float goalX = m.tx, goalY = m.ty, goalZ = m.tz, speed = mi.speed;
    if (m.mode == 0) {  // sitzt: Flügel angelegt, schaut sich ab und zu um
        m.fold = 1.f; m.flapAmp = 0.f; m.pitch += (-0.12f - m.pitch) * std::min(1.f, dt * 4.f);
        m.speed = 0.f;
        if (!mobBlocked(solidF, m.x, m.y - 0.1f, m.z, 0.2f, 0.1f)) { eaglePickTarget(m); return; }  // kein Halt (z. B. Block weg)
        m.modeT -= dt;
        if (m.rnd() < dt * 0.25f) m.yaw += (m.rnd() - 0.5f) * 1.6f;
        if (m.panicT > 0.f || m.modeT <= 0.f) eaglePickTarget(m);
        return;
    }
    if (m.mode == 2) {  // Angriff: zum Kopf des Spielers fliegen, im Vorbeiflug hacken
        goalX = pos.x; goalY = pos.y + 1.0f; goalZ = pos.z; speed = 5.5f;
    }
    const float dx = goalX - m.x, dz = goalZ - m.z, hd = std::sqrt(dx * dx + dz * dz);
    // Höhe: in der Reiseflughöhe fliegen, erst kurz vor dem Ziel hinunter (beim Angriff direkt auf den Spieler zu)
    float wantY;
    if (m.mode == 2) wantY = goalY;
    else if (goalY < 0.f) wantY = EAGLE_CRUISE;
    else wantY = hd < 7.f ? goalY : std::max(goalY + 2.f, std::min(EAGLE_CRUISE, m.y + 4.f));
    const float wantYaw = std::atan2(dx, -dz);
    float dyaw = wantYaw - m.yaw;
    while (dyaw > PI) dyaw -= 2 * PI;
    while (dyaw < -PI) dyaw += 2 * PI;
    m.yaw += std::max(-1.6f * dt, std::min(1.6f * dt, dyaw));  // weite, ruhige Kurven
    const float slow = m.mode == 2 ? 1.f : std::min(1.f, 0.35f + hd / 8.f);
    m.speed += (speed * slow * (std::fabs(dyaw) > 1.2f ? 0.6f : 1.f) - m.speed) * std::min(1.f, dt * 2.f);
    float vy = std::max(-2.5f, std::min(2.5f, (wantY - m.y) * 1.2f));
    float nx = m.x + std::sin(m.yaw) * m.speed * dt, nz = m.z - std::cos(m.yaw) * m.speed * dt, ny = m.y + vy * dt;
    if (mobBlocked(solidF, nx, ny, nz, 0.35f, 0.9f)) {  // Hindernis: steigen statt hindurch
        ny = m.y + 3.f * dt; nx = m.x + (nx - m.x) * 0.3f; nz = m.z + (nz - m.z) * 0.3f;
        if (mobBlocked(solidF, nx, ny, nz, 0.35f, 0.9f)) { nx = m.x; nz = m.z; if (mobBlocked(solidF, m.x, ny, m.z, 0.35f, 0.9f)) ny = m.y; }
    }
    if (nx == m.x && nz == m.z && ny == m.y) {  // ab 1.62: festgeklemmt (z. B. unter einer Baumkrone): seitlich, abwärts oder zurück ausweichen
        const float st = std::max(0.05f, 2.f * dt);
        bool moved = false;
        for (int dyi = 0; dyi < 3 && !moved; ++dyi) {
            const float ey = dyi == 0 ? 0.f : (dyi == 1 ? -st : st);
            for (int k = 0; k < 8 && !moved; ++k) {
                const float a = m.yaw + float((k + 1) / 2) * (k % 2 ? 0.785f : -0.785f) + (k == 7 ? 3.14159265f : 0.f);
                const float ex = m.x + std::sin(a) * st, ez = m.z - std::cos(a) * st;
                if (!mobBlocked(solidF, ex, m.y + ey, ez, 0.35f, 0.9f)) { nx = ex; ny = m.y + ey; nz = ez; m.yaw = a; moved = true; }
            }
        }
    }
    m.x = nx; m.y = std::min(float(CY) - 2.f, ny); m.z = nz;
    // Aussehen: Flügel ausgebreitet, Körper waagerecht; abwechselnd schlagen (steigen, beschleunigen) und gleiten
    m.fold = 0.f;
    m.glideT -= dt;
    if (m.glideT <= -3.f) m.glideT = 2.f + 2.f * m.rnd();
    const bool flapping = m.glideT <= 0.f || vy > 0.6f || m.mode == 2 || m.speed < 2.f;
    m.flapAmp += ((flapping ? 0.55f : 0.f) - m.flapAmp) * std::min(1.f, dt * 3.f);
    m.pitch += ((-1.35f + std::max(-0.25f, std::min(0.25f, vy * 0.10f))) - m.pitch) * std::min(1.f, dt * 3.f);
    m.phase += dt;
    if (m.mode == 2) {
        const float pdx = pos.x - m.x, pdz = pos.z - m.z, pdy = pos.y + 1.0f - m.y;
        if (pdx * pdx + pdz * pdz < 1.6f * 1.6f && std::fabs(pdy) < 1.6f && m.attackCD <= 0.f) {
            m.attackCD = 1.5f;
            if (!ratProof) { const float hp0 = hp; hurt(4.f, false, causeMob(m.type)); thornsBack(m, hp0); if (hp < hp0) knockFrom(m.x, m.z, knockFor(4.f), 3.5f); }  // 2 HP, ab 1.91 mit Rückstoß
            else sfx.play(SM_STONE, SK_HIT, 0.4f);
        }
        return;
    }
    // Landen: nah genug am Landeplatz
    // ab 1.62: auch, wenn er knapp darüber kreist (Äste daneben verhindern sonst das letzte Stück Sinkflug)
    if (m.ty >= 0.f && ((hd < 0.6f && std::fabs(m.y - m.ty) < 0.6f) || (hd < 1.0f && m.y > m.ty - 0.6f && m.y - m.ty < 2.6f && m.modeT > 4.f))) {
        m.x = m.tx; m.y = m.ty; m.z = m.tz;
        m.mode = 0; m.modeT = 8.f + 14.f * m.rnd(); m.speed = 0.f;
    } else if (m.ty < 0.f && hd < 3.f) eaglePickTarget(m);
    m.modeT += dt;
    if (m.modeT > 90.f) eaglePickTarget(m);  // nach anderthalb Minuten ohne Landung ein neues Ziel
}

bool Game::jellyFits(float x, float y, float z) const {  // Schirm und Tentakel ganz im Wasser
    const int ix = (int)std::floor(x), iz = (int)std::floor(z);
    return jellyWater(ix, (int)std::floor(y + 0.05f), iz) && jellyWater(ix, (int)std::floor(y + 0.9f), iz);
}

void Game::updateJelly(Mob& m, float dt) {
    m.hurt = std::max(0.f, m.hurt - dt);
    m.pulse += dt * 0.42f;  // ein Schwimmstoß etwa alle 2,4 s
    if (m.pulse >= 1.f) m.pulse -= 1.f;
    const float k = std::sin(m.pulse * 6.2831853f), push = std::max(0.f, k);
    if (!jellyFits(m.x, m.y, m.z)) {  // auf dem Trockenen (Wasser weg): fällt hinunter und vertrocknet langsam
        const float ny = m.y - 3.f * dt;
        if (!mobSolid((int)std::floor(m.x), (int)std::floor(ny), (int)std::floor(m.z))) m.y = ny;
        m.hp -= dt * 0.5f * HP_SCALE;
        m.speed = 0.f;
        return;
    }
    m.idleT -= dt;
    if (m.idleT <= 0.f || m.ty <= 0.f) {  // ab 1.70: neue Richtung und eine neue Zieltiefe irgendwo in der Wassersäule
        m.idleT = 4.f + 6.f * m.rnd(); m.targetYaw = m.rnd() * 6.2831853f; m.tx = (m.rnd() - 0.5f);
        const int ix = (int)std::floor(m.x), iz = (int)std::floor(m.z), iy = (int)std::floor(m.y + 0.5f);
        int lo = iy, hi = iy;
        while (lo > 1 && iy - lo < 40 && jellyWater(ix, lo - 1, iz)) --lo;
        while (hi < CY - 2 && hi - iy < 40 && jellyWater(ix, hi + 1, iz)) ++hi;
        const float bot = float(lo) + 0.1f, top = float(hi) - 0.95f;  // Schirm bleibt unter der Oberfläche
        m.ty = top > bot ? bot + (top - bot) * m.rnd() : bot;
    }
    float dy = m.yaw - m.targetYaw;  // langsam in die neue Richtung drehen
    while (dy > 3.14159265f) dy -= 6.2831853f;
    while (dy < -3.14159265f) dy += 6.2831853f;
    m.yaw -= dy * std::min(1.f, dt * 0.6f);
    const float sp = 0.12f + 0.45f * push;  // Stoß: etwas schneller, dazwischen gleitet sie nur
    m.speed = sp;
    const float vx = std::sin(m.yaw) * sp, vz = -std::cos(m.yaw) * sp;
    // ab 1.70 schwimmt sie in allen Tiefen umher: sie steuert eine Zieltiefe an (beim Stoß nach oben, dazwischen leicht sinkend)
    const float steer = std::max(-0.35f, std::min(0.35f, (m.ty - m.y) * 0.6f));
    const float vy = steer + 0.22f * (push - 0.32f) + m.vy * 0.25f;
    m.vy *= std::max(0.f, 1.f - dt * 3.f);
    const float nx = m.x + vx * dt, nz = m.z + vz * dt, ny = m.y + vy * dt;
    if (jellyFits(nx, m.y, m.z)) m.x = nx; else { m.targetYaw = m.yaw + 3.14159265f; m.idleT = 3.f; }
    if (jellyFits(m.x, m.y, nz)) m.z = nz; else { m.targetYaw = m.yaw + 3.14159265f; m.idleT = 3.f; }
    if (jellyFits(m.x, ny, m.z)) m.y = ny; else m.ty = -1.f;  // oben oder unten angestoßen: neue Zieltiefe
    m.phase += dt;
}

// Ein See oder Fluss (kein offenes Meer): in mindestens 5 von 8 Richtungen liegt binnen 64 Blöcken Ufer (1.62: 6 von 8 binnen 32,
// das schloss die meisten größeren Seen aus)
bool Game::lakeOrRiver(int x, int y, int z) const {
    static const int D[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    int shore = 0;
    for (const auto& d : D) {
        for (int s = 1; s <= 64; ++s) {
            const int qx = x + d[0] * s, qz = z + d[1] * s;
            if (!world.loaded(qx, qz)) break;  // unbekannt zählt nicht als Ufer
            if (!jellyWater(qx, y, qz)) { ++shore; break; }
        }
    }
    return shore >= 5;
}

bool Game::orcaFits(float x, float y, float z, float yaw) const {  // Rumpf und Kopf ganz im Wasser
    const float fx = x + std::sin(yaw) * 1.6f, fz = z - std::cos(yaw) * 1.6f;   // Kopf vorn (Modell: -z, vorwärts = (sin, -cos) wie bei allen Tieren)
    const float bx = x - std::sin(yaw) * 1.4f, bz = z + std::cos(yaw) * 1.4f;   // Schwanz
    for (float yy : {y + 0.1f, y + 0.8f})
        if (!orcaWater((int)std::floor(x), (int)std::floor(yy), (int)std::floor(z)) ||
            !orcaWater((int)std::floor(fx), (int)std::floor(yy), (int)std::floor(fz)) ||
            !orcaWater((int)std::floor(bx), (int)std::floor(yy), (int)std::floor(bz))) return false;
    return true;
}

// ab 1.94 ruft der Orca ab und zu leise; ab 1.95 öfter (alle 10 bis 24 s, vorher 25 bis 55 s)
void Game::updateOrcaCall(Mob& m, float dt) {
    m.callT -= dt;
    if (m.callT <= 0.f) { m.callT = 10.f + 14.f * mrnd(); mobSound(m, 0); }
}

void Game::updateOrca(Mob& m, float dt) {
    updateOrcaCall(m, dt);
    m.hurt = std::max(0.f, m.hurt - dt);
    m.attackCD = std::max(0.f, m.attackCD - dt);
    m.aggroT = std::max(0.f, m.aggroT - dt);
    m.phase += dt;
    if (!orcaFits(m.x, m.y, m.z, m.yaw) && !orcaWater((int)std::floor(m.x), (int)std::floor(m.y + 0.4f), (int)std::floor(m.z))) {
        // auf dem Trockenen: fällt und verliert langsam Leben
        const float ny = m.y - 4.f * dt;
        if (!mobSolid((int)std::floor(m.x), (int)std::floor(ny), (int)std::floor(m.z))) m.y = ny;
        m.hp -= dt * 2.f * HP_SCALE;
        m.speed = 0.f;
        return;
    }
    const int ix = (int)std::floor(m.x), iz = (int)std::floor(m.z), iy = (int)std::floor(m.y + 0.4f);
    int lo = iy, hi = iy;
    while (lo > 1 && iy - lo < 60 && orcaWater(ix, lo - 1, iz)) --lo;
    while (hi < CY - 2 && hi - iy < 60 && orcaWater(ix, hi + 1, iz)) ++hi;
    const float bot = float(lo) + 0.3f, top = float(hi) - 0.55f;  // ganz oben schaut der Rücken mit der Flosse heraus
    const bool angry = m.aggroT > 0.f && !dead && !calmMobs();
    const float pdx = pos.x - m.x, pdz = pos.z - m.z, pdy = pos.y + 0.6f - (m.y + 0.45f);
    const float pd = std::sqrt(pdx * pdx + pdz * pdz);
    float sp;
    if (angry && pd < 32.f) {  // verfolgen: auf den Spieler zu, in seiner Höhe (soweit Wasser da ist)
        m.targetYaw = std::atan2(pdx, -pdz);
        m.ty = std::max(bot, std::min(top, pos.y + 0.2f));
        sp = 4.6f;
        // Biss: Kopf nah am Spieler
        const float hx = m.x + std::sin(m.yaw) * 1.7f, hz = m.z - std::cos(m.yaw) * 1.7f;
        const float bdx = pos.x - hx, bdz = pos.z - hz;
        if (bdx * bdx + bdz * bdz < 1.5f * 1.5f && std::fabs(pdy) < 1.6f && m.attackCD <= 0.f) {
            m.attackCD = 1.4f;
            { const float hp0 = hp; hurt(ORCA_BITE, false, causeMob(MOB_ORCA)); thornsBack(m, hp0); }
            knockFrom(m.x, m.z, 9.f, 2.f);  // stößt den Spieler weg
        }
    } else {
        m.idleT -= dt;
        if (m.idleT <= 0.f || m.ty <= 0.f) {  // neue Richtung und Tiefe; manchmal zum Atmen an die Oberfläche
            m.idleT = 5.f + 8.f * m.rnd();
            m.targetYaw = m.yaw + (m.rnd() - 0.5f) * 2.6f;
            m.ty = m.rnd() < 0.3f ? top : bot + (top - bot) * m.rnd();
        }
        sp = 2.4f;
    }
    float dy = m.yaw - m.targetYaw;
    while (dy > 3.14159265f) dy -= 6.2831853f;
    while (dy < -3.14159265f) dy += 6.2831853f;
    m.yaw -= dy * std::min(1.f, dt * (angry ? 2.5f : 0.8f));
    m.speed += (sp - m.speed) * std::min(1.f, dt * 1.5f);
    // vorwärts: Kopf zeigt nach -z des Modells, also in Richtung (sin, -cos) wie beim Biss
    const float vx = std::sin(m.yaw) * m.speed, vz = -std::cos(m.yaw) * m.speed;
    const float vy = std::max(-1.6f, std::min(1.6f, (m.ty - m.y) * 0.9f));
    m.pitch += (std::max(-0.45f, std::min(0.45f, vy * 0.28f)) - m.pitch) * std::min(1.f, dt * 3.f);
    const float nx = m.x + vx * dt, nz = m.z + vz * dt, ny = m.y + vy * dt;
    bool blocked = false;
    if (orcaFits(nx, m.y, m.z, m.yaw)) m.x = nx; else blocked = true;
    if (orcaFits(m.x, m.y, nz, m.yaw)) m.z = nz; else blocked = true;
    if (orcaFits(m.x, ny, m.z, m.yaw)) m.y = ny; else m.ty = -1.f;
    if (blocked && !angry) { m.targetYaw = m.yaw + 3.14159265f * (0.6f + 0.6f * m.rnd()); m.idleT = 4.f; }
}

void Game::spawnOrcas(float dt) {
    orcaSpawnT += dt;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_ORCA && std::fabs(m.x - pos.x) < 96.f && std::fabs(m.z - pos.z) < 96.f) ++near;
    if (orcaSpawnT < (near == 0 ? 3.f : 8.f)) return;
    orcaSpawnT = 0.f;
    if (dead || mobs.size() >= 300) return;
    if (near >= 2) return;
    for (int tries = 0; tries < 28; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 20.f + 36.f * mrnd();
        const int x = (int)std::floor(pos.x + std::cos(a) * r), z = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(x, z)) continue;
        const Chunk* ch = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
        if (!ch || ch->biome[(z - ch->cz * CZ) * CX + (x - ch->cx * CX)] != wgen::OCEAN) continue;
        int topW = -1;
        for (int y = CY - 2; y > 2; --y) { const uint8_t b = world.get(x, y, z); if (b == WATER) { topW = y; break; } if (b != AIR) break; }
        if (topW < 0) continue;
        int floorY = topW;
        while (floorY > 1 && orcaWater(x, floorY - 1, z)) --floorY;
        if (topW - floorY < ORCA_MIN_DEPTH) continue;
        Mob m;
        m.type = MOB_ORCA;
        m.hp = ORCA_HP;
        m.x = x + 0.5f; m.z = z + 0.5f;
        m.y = float(floorY) + 1.2f + float(std::max(0, topW - floorY - 3)) * mrnd();
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        m.idleT = 2.f + 4.f * mrnd();
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        if (!orcaFits(m.x, m.y, m.z, m.yaw)) continue;
        mobs.push_back(m);
        return;
    }
}

void Game::spawnSpiderAt(float x, float y, float z, bool queen) {
    if (mobs.size() >= 300) return;
    Mob m;
    m.type = queen ? MOB_QUEEN : MOB_SPIDER;
    m.hp = queen ? QUEEN_HP : SPIDER_HP;
    m.x = x; m.y = y; m.z = z;
    m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
    m.idleT = 0.5f + mrnd();
    m.callT = 2.f + 4.f * mrnd();
    m.rng = uint32_t(mrnd() * 4e9f) | 1u;
    mobs.push_back(m);
}

void Game::updateAmbientParticles(float dt) {
    if (dead) return;
    const int px = (int)std::floor(pos.x), py = (int)std::floor(pos.y), pz = (int)std::floor(pos.z);
    const float invN = 1.f / ATLAS_N;
    {   // Funken: je Bild ein paar zufällige Spalten in der Nähe prüfen (Stichprobe statt großer Suche); je mehr Lava ringsum,
        // desto mehr Funken (höchstens etwa 30 je Sekunde)
        const int probes = lowPerf ? 2 : 4;
        const int tile = tileFor(LAVA, 2);
        for (int k = 0; k < probes; ++k) {
            const float a = frand() * 6.2831853f, d = 18.f * std::sqrt(frand());
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            const Chunk* c = world.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
            if (!c || c->lavaTop < 0) continue;
            const int lx = x - c->cx * CX, lz = z - c->cz * CZ;
            const int y1 = std::min(c->lavaTop, py + 10), y0 = std::max(1, py - 20);
            int hit = -1;
            for (int y = y1; y >= y0; --y) if (isLava(c->get(lx, y, lz))) { if (c->get(lx, y + 1, lz) == AIR) hit = y; break; }
            if (hit < 0 || frand() > dt * 30.f / float(probes) * 1.6f) continue;
            Particle q;
            q.p = {x + frand(), hit + 0.95f, z + frand()};
            q.v = {(frand() - 0.5f) * 0.5f, 0.6f + 1.2f * frand(), (frand() - 0.5f) * 0.5f};
            q.life = 1.2f + 1.8f * frand();
            q.size = 0.035f + 0.035f * frand();
            q.u0 = ((tile % ATLAS_N) + (1 + int(frand() * 1.99f)) * 0.25f + 0.005f) * invN;
            q.v0 = ((tile / ATLAS_N) + (1 + int(frand() * 1.99f)) * 0.25f + 0.005f) * invN;
            q.lt = 0.05f; q.tl = 0.f; q.grav = -0.25f;  // leuchtet über die Leuchtmaske (Lava), nicht über das Licht
            particles.push_back(q);
            ++ambientSparks;
        }
    }
    (void)px; (void)pz;
    sporeHallT -= dt;
    if (sporeHallT <= 0.f) {  // liegt der Spieler in einer Pilzhöhle?
        sporeHallT = 1.f;
        inSporeHall = false;
        world.caveFeaturesNear(px - 40, pz - 40, px + 40, pz + 40, [&](const cavefeat::Feature& f) {
            if (f.kind == cavefeat::MUSHROOM && cavefeat::ellipse(f, px, pz) < 1.3f && pos.y > f.floorY - 4 && pos.y < f.floorY + f.hy + 4) { sporeHall = f; inSporeHall = true; }
        });
    }
    if (inSporeHall) {  // Sporen: schweben langsam, leuchten violett
        sporeAcc += dt * (lowPerf ? 6.f : 20.f);
        const int tile = TILE_SPORE;
        while (sporeAcc >= 1.f) {
            sporeAcc -= 1.f;
            const float a = frand() * 6.2831853f, d = 1.5f + 11.f * frand();
            const float x = pos.x + std::cos(a) * d, z = pos.z + std::sin(a) * d, y = pos.y + (frand() - 0.3f) * 7.f;
            if (world.get((int)std::floor(x), (int)std::floor(y), (int)std::floor(z)) != AIR) continue;
            if (fireflies.size() > 90) break;
            Firefly q;
            q.p = {x, y, z};
            q.v = {(frand() - 0.5f) * 0.35f, 0.05f + 0.15f * frand(), (frand() - 0.5f) * 0.35f};
            q.life = 3.5f + 3.5f * frand();
            q.ph = frand() * 6.28f; q.w = 0.8f + 0.6f * frand(); q.spore = true;
            fireflies.push_back(q);
            ++ambientSpores;
        }
    }
    if (particles.size() > 700) particles.erase(particles.begin(), particles.end() - 700);
}

void Game::updateFish(float dt, bool spawnTick) {
    auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
    if (spawnTick) {
        fishSchools.erase(std::remove_if(fishSchools.begin(), fishSchools.end(), [&](const FishSchool& s) { return far(s.c, 44.f) || !fishWater(s.c); }), fishSchools.end());
        const size_t maxS = lowPerf ? 3 : 7;
        // ab 1.98 in allen Gewässern (vorher nur im Ozean): Seen und Flüsse ab drei Blöcken Tiefe, wenn das Wasser auch ein Stück
        // daneben noch da ist (keine Pfützen); im Ozean wie bisher ab fünf Blöcken
        for (int tries = 0; tries < 3 && !dead && fishSchools.size() < maxS && !inSulfurNow(); ++tries) {
            const float a = frand() * 6.2831853f, d = 8.f + 26.f * frand();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            if (world.loaded(x, z)) {
                const int ground = world.surfaceHeight(x, z);  // Grund unter dem Wasser
                int top = ground + 1;
                while (top < CY - 2 && world.get(x, top + 1, z) == WATER) ++top;
                const bool ocean = world.biomeAt(x, z) == wgen::OCEAN;
                const int depth = top - ground;
                bool wide = true;
                for (int k = 0; k < 4 && wide; ++k) wide = world.get(x + (k == 0 ? 3 : k == 1 ? -3 : 0), top, z + (k == 2 ? 3 : k == 3 ? -3 : 0)) == WATER;
                if (world.get(x, top, z) == WATER && depth >= (ocean ? 5 : 3) && wide) {
                    FishSchool s;
                    s.kind = int(frand() * 2.99f);
                    s.anchor = {x + 0.5f, float(ground) + 1.5f + frand() * float(depth - 2), z + 0.5f};
                    s.c = s.anchor; s.target = s.anchor;
                    s.speed = 1.2f + 1.2f * frand();
                    const int n = 6 + int(frand() * 9.f);
                    for (int i = 0; i < n; ++i) {
                        Fish f;
                        f.off = {(frand() - 0.5f) * 2.4f, (frand() - 0.5f) * 0.9f, (frand() - 0.5f) * 2.4f};
                        f.ph = frand() * 6.28f;
                        s.fish.push_back(f);
                    }
                    fishSchools.push_back(std::move(s));
                }
            }
        }
    }
    for (auto& s : fishSchools) {  // der Schwarm zieht zu immer neuen Zielen um seinen Platz, alle drehen gemeinsam
        s.retarget -= dt;
        V3 dd = s.target - s.c;
        float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
        if (s.retarget <= 0.f || len < 0.5f) {
            s.retarget = 3.f + 4.f * frand();
            for (int k = 0; k < 6; ++k) {
                const V3 t = s.anchor + V3{(frand() - 0.5f) * 18.f, (frand() - 0.5f) * 3.f, (frand() - 0.5f) * 18.f};
                if (fishWater(t)) { s.target = t; break; }
            }
            continue;
        }
        const V3 want = dd * (1.f / len);
        s.dir = s.dir + (want - s.dir) * std::min(1.f, dt * 1.8f);
        const float dl = std::sqrt(s.dir.x * s.dir.x + s.dir.y * s.dir.y + s.dir.z * s.dir.z);
        if (dl > 1e-3f) s.dir = s.dir * (1.f / dl);
        const V3 np = s.c + s.dir * (s.speed * dt);
        if (fishWater(np)) s.c = np; else { s.target = s.anchor; s.retarget = 0.5f; }
    }
}

void Game::buildFish(const V3& sR, const V3& uU) {
    const float t = float(clockT), invN = 1.f / ATLAS_N, e = 0.03f;
    for (const auto& s : fishSchools) {
        const int tile = TILE_FISH0 + s.kind;
        const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
        const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
        // Blickrichtung: schwimmt der Schwarm auf dem Bild nach links, wird das Bild gespiegelt
        const bool left = dot(s.dir, sR) < 0.f;
        const float ua = left ? u1 : u0, ub = left ? u0 : u1;
        float lt, tl, bl; approxLight(s.c.x, s.c.y, s.c.z, lt, tl, bl);  // ab 1.96 einmal je Schwarm (vorher je Fisch)
        for (const auto& f : s.fish) {
            const V3 p = s.c + f.off + V3{0.f, std::sin(t * 1.7f + f.ph) * 0.12f, 0.f} + s.dir * (std::sin(t * 2.3f + f.ph) * 0.15f);
            if (!fishWater(p)) continue;
            const float sz = 0.2f, wig = 1.f + 0.08f * std::sin(t * 12.f + f.ph);  // Schwanzschlag: leichtes Strecken
            const V3 a = sR * (sz * wig), b = uU * sz;
            const V3 c0 = p - a - b, c1 = p + a - b, c2 = p + a + b, c3 = p - a + b;
            Vertex q0{c0.x, c0.y, c0.z, ua, v1, lt, tl, lt}, q1{c1.x, c1.y, c1.z, ub, v1, lt, tl, lt},
                   q2{c2.x, c2.y, c2.z, ub, v0, lt, tl, lt}, q3{c3.x, c3.y, c3.z, ua, v0, lt, tl, lt};
            critterV.insert(critterV.end(), {q0, q1, q2, q0, q2, q3});
        }
    }
}

bool Game::flyFree(const V3& p) const {
    const uint8_t b = world.get((int)std::floor(p.x), (int)std::floor(p.y), (int)std::floor(p.z));
    return b == AIR || isCrossPlant(b);
}

// Wasseroberfläche (oberster Wasserblock) über dem Grund an x/z, -1 wenn dort kein Wasser ist
int Game::seaTop(int x, int z) const {
    const int g = world.surfaceHeight(x, z);
    int y = g + 1;
    if (world.get(x, y, z) != WATER) return -1;
    while (y < CY - 2 && world.get(x, y + 1, z) == WATER) ++y;
    return y;
}

void Game::updateFlyers(float dt, bool spawnTick) {
    const bool sulfurHere = inSulfurNow();
    const float day = daynight::daylightAt(worldTime);
    const bool oceanHere = !sulfurHere && world.biomeAt((int)std::floor(pos.x), (int)std::floor(pos.z)) == wgen::OCEAN;
    auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
    if (spawnTick) {
        flyers.erase(std::remove_if(flyers.begin(), flyers.end(), [&](const Flyer& f) {
            if (f.kind == FLY_BAT) return !sulfurHere || far(f.p, 36.f);
            return sulfurHere || far(f.p, 70.f) || day < 0.2f;
        }), flyers.end());
        int bats = 0, gulls = 0;
        for (const Flyer& f : flyers) (f.kind == FLY_BAT ? bats : gulls)++;
        if (!dead && sulfurHere && bats < (lowPerf ? 3 : 7)) {  // Fledermaus: irgendwo in der Luft in der Nähe
            const float a = frand() * 6.2831853f, d = 6.f + 18.f * frand();
            const V3 p{pos.x + std::cos(a) * d, pos.y + 1.f + (frand() - 0.3f) * 10.f, pos.z + std::sin(a) * d};
            if (world.loaded((int)std::floor(p.x), (int)std::floor(p.z)) && flyFree(p) && flyFree(p + V3{0.f, 1.f, 0.f}) && flyFree(p + V3{0.f, -1.f, 0.f})) {
                Flyer f; f.kind = FLY_BAT; f.p = p; f.c = p; f.target = p; f.ph = frand() * 6.28f;
                flyers.push_back(f);
            }
        }
        if (!dead && oceanHere && day >= 0.2f && gulls < (lowPerf ? 2 : 5)) {  // Möwe: kreist über offenem Wasser
            const float a = frand() * 6.2831853f, d = 12.f + 34.f * frand();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            const int top = world.loaded(x, z) && world.biomeAt(x, z) == wgen::OCEAN ? seaTop(x, z) : -1;
            if (top > 0) {
                Flyer f; f.kind = FLY_GULL;
                f.alt = float(top) + 7.f + 9.f * frand();
                f.c = {x + 0.5f, f.alt, z + 0.5f}; f.r = 6.f + 9.f * frand(); f.ang = frand() * 6.28f;
                f.angV = (frand() < 0.5f ? -1.f : 1.f) * (5.5f / f.r);  // etwa 5,5 Blöcke je Sekunde
                f.p = f.c + V3{std::cos(f.ang) * f.r, 0.f, std::sin(f.ang) * f.r};
                f.retarget = 8.f + 10.f * frand(); f.flapT = 2.f * frand(); f.ph = frand() * 6.28f;
                if (flyFree(f.p)) flyers.push_back(f);
            }
        }
    }
    for (Flyer& f : flyers) {
        f.ph += dt;
        if (f.kind == FLY_BAT) {  // unruhig: kurze Strecken zu neuen Zielen nahe dem Spieler, mit Zittern
            f.retarget -= dt;
            V3 dd = f.target - f.p;
            const float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
            if (f.retarget <= 0.f || len < 0.4f) {
                f.retarget = 0.6f + 0.9f * frand();
                for (int k = 0; k < 5; ++k) {
                    const V3 t = V3{pos.x, pos.y + 2.5f, pos.z} + V3{(frand() - 0.5f) * 22.f, (frand() - 0.4f) * 7.f, (frand() - 0.5f) * 22.f};
                    if (flyFree(t)) { f.target = t; break; }
                }
                continue;
            }
            const V3 want = dd * (4.2f / len) + V3{(frand() - 0.5f) * 3.f, (frand() - 0.5f) * 3.f, (frand() - 0.5f) * 3.f};
            f.v = f.v + (want - f.v) * std::min(1.f, dt * 5.f);
            const V3 np = f.p + f.v * dt;
            if (flyFree(np)) f.p = np; else { f.v = f.v * -0.5f; f.retarget = 0.f; }
        } else {  // Möwe: gleitet im Kreis, der Kreis wandert ab und zu weiter
            f.retarget -= dt;
            if (f.retarget <= 0.f) {
                f.retarget = 8.f + 10.f * frand();
                const float a = frand() * 6.28f;
                const V3 nc = f.c + V3{std::cos(a) * 10.f, 0.f, std::sin(a) * 10.f};
                const int top = seaTop((int)std::floor(nc.x), (int)std::floor(nc.z));
                if (top > 0) f.c = {nc.x, f.alt, nc.z};
            }
            f.ang += f.angV * dt;
            const V3 want{f.c.x + std::cos(f.ang) * f.r, f.alt + std::sin(f.ph * 0.7f) * 0.8f, f.c.z + std::sin(f.ang) * f.r};
            const V3 np = f.p + (want - f.p) * std::min(1.f, dt * 1.5f);
            f.v = (np - f.p) * (1.f / std::max(dt, 1e-3f));
            if (flyFree(np)) f.p = np; else f.alt += 2.f * dt;
            f.flapT -= dt;
            if (f.flapT < -1.2f) f.flapT = 3.f + 4.f * frand();  // ab und zu gut eine Sekunde Flügelschlag
        }
    }
}

// wie Schmetterling und Libelle: zwei angelenkte Flügel, ein flacher Körperstreifen und eine senkrechte Körperfläche, alles
// nach der Flugrichtung gedreht (6 kleine Flächen je Tier). Fledermaus: schneller, flattriger Schlag. Möwe: gleitet mit leicht
// angehobenen Flügeln und schlägt ab und zu kräftig.
void Game::buildFlyers(const V3& sR, const V3& uU) {
    (void)sR; (void)uU;
    const float t = float(clockT);
    for (const Flyer& f : flyers) {
        const bool bat = f.kind == FLY_BAT;
        float lt, tl, bl; approxLight(f.p.x, f.p.y, f.p.z, lt, tl, bl);
        const float sp = std::sqrt(f.v.x * f.v.x + f.v.z * f.v.z);
        const float yaw = sp > 0.05f ? std::atan2(f.v.x, -f.v.z) : f.ph;
        float flap;
        if (bat) flap = 0.10f + 0.85f * std::sin(t * 15.f + f.ph);
        else flap = f.flapT < 0.f ? 0.12f + 0.55f * std::sin(t * 7.5f + f.ph) : 0.16f + 0.04f * std::sin(t * 1.3f + f.ph);
        const int wing = bat ? TILE_BAT0 : TILE_GULL0, body = wing + 1;
        const float wl = bat ? 0.26f : 0.58f, wc = bat ? 0.10f : 0.13f;   // Spannweite je Flügel, halbe Flügeltiefe
        const float bl2 = bat ? 0.11f : 0.24f, bw = bat ? 0.06f : 0.08f;  // halbe Körperlänge, halbe Körperbreite
        const float bob = bat ? 0.f : -0.03f * std::sin(flap);           // Körper hebt sich beim Abschlag leicht
        const V3 p = f.p + V3{0.f, bob, 0.f};
        wingPair(critterV, p, yaw, 0.f, bl2, bw, body, lt, tl);             // Körper von oben
        wingPair(critterV, p, yaw, 1.5707963f, bl2, bw * 1.1f, body, lt, tl);  // Körper von der Seite
        wingPair(critterV, p, yaw, flap, wc, wl, wing, lt, tl);             // Flügel
    }
}

void Game::updateCritters(float dt) {
    const float day = daynight::daylightAt(worldTime);
    const bool outside = caveFogAmt < 0.3f && !dead;
    const bool wet = wx.strongest() > 0.3f;
    critterT -= dt;
    const bool critterTick = critterT <= 0.f;
    updateFish(dt, critterTick);  // ab 1.94
    updateFlyers(dt, critterTick);  // ab 1.95
    if (critterT <= 0.f) {  // zweimal je Sekunde: neue erscheinen, ferne verschwinden
        critterT = 0.5f;
        auto far = [&](const V3& p, float d) { const float dx = p.x - pos.x, dz = p.z - pos.z; return dx * dx + dz * dz > d * d; };
        butterflies.erase(std::remove_if(butterflies.begin(), butterflies.end(), [&](const Butterfly& b) { return far(b.p, 30.f) || day < 0.25f || wet; }), butterflies.end());
        fireflies.erase(std::remove_if(fireflies.begin(), fireflies.end(), [&](const Firefly& f) { return far(f.p, 24.f) || f.life <= 0.f || (!f.spore && day > 0.25f); }), fireflies.end());
        const int bio = int(world.biomeAt((int)std::floor(pos.x), (int)std::floor(pos.z)));
        const size_t maxB = lowPerf ? 3 : 7, maxF = lowPerf ? 8 : 26;
        if (outside && !wet && day > 0.4f && butterflyBiome(bio) && butterflies.size() < maxB) {
            const float a = frand() * 6.2831853f, d = 6.f + 12.f * frand();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            const int sh = world.surfaceHeight(x, z);
            if (sh > 0 && isGrassB(world.get(x, sh, z)) && butterflyBiome(int(world.biomeAt(x, z)))) {
                Butterfly b;
                b.anchor = {x + 0.5f, float(sh) + 1.6f, z + 0.5f};
                b.p = b.anchor + V3{0.f, 0.4f, 0.f}; b.target = b.anchor;
                b.ph = frand() * 6.28f; b.col = int(frand() * 2.99f);
                butterflies.push_back(b);
            }
        }
        // ab 1.84 Libellen über Wasser (am Tag); ab 1.89 keine Grillen mehr
        dragonflies.erase(std::remove_if(dragonflies.begin(), dragonflies.end(), [&](const Dragonfly& d) { return far(d.p, 32.f) || day < 0.3f || wet; }), dragonflies.end());
        const size_t maxD = lowPerf ? 2 : 4;
        if (outside && !wet && day > 0.4f && butterflyBiome(bio) && dragonflies.size() < maxD) {
            const float a = frand() * 6.2831853f, d = 4.f + 14.f * frand();
            const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
            const int sh = world.surfaceHeight(x, z);
            int wy = sh + 1;  // Wasseroberfläche (surfaceHeight liefert den Grund darunter)
            while (wy < CY - 2 && world.get(x, wy + 1, z) == WATER) ++wy;
            if (sh > 0 && world.get(x, wy, z) == WATER && world.get(x, wy + 1, z) == AIR && world.get(x, wy + 2, z) == AIR) {
                Dragonfly df; df.anchor = {x + 0.5f, float(wy) + 1.4f + frand(), z + 0.5f}; df.p = df.anchor; df.target = df.anchor;
                df.ph = frand() * 6.28f; df.yaw = frand() * 6.2831853f;
                dragonflies.push_back(df);
            }
        }
        if (outside && day < 0.15f && fireflyBiome(bio))
            for (int k = 0; k < 3 && size_t(std::count_if(fireflies.begin(), fireflies.end(), [](const Firefly& f) { return !f.spore; })) < maxF; ++k) {
                const float a = frand() * 6.2831853f, d = 2.f + 14.f * frand();
                const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
                const int sh = world.surfaceHeight(x, z);
                if (sh <= 0 || !fireflyBiome(int(world.biomeAt(x, z)))) continue;
                const uint8_t top = world.get(x, sh, z);
                if (!isGrassB(top) && !isLeaves(top)) continue;
                int gy = sh;  // unter Baumkronen: bis zum Boden hinab
                if (isLeaves(top)) { gy = sh - 1; while (gy > 1 && (world.get(x, gy, z) == AIR || isLeaves(world.get(x, gy, z)) || isLog(world.get(x, gy, z)))) --gy; if (!isGrassB(world.get(x, gy, z))) continue; }
                Firefly f;
                f.p = {x + frand(), float(gy) + 1.3f + 2.2f * frand(), z + frand()};
                if (world.get(x, (int)std::floor(f.p.y), z) != AIR) continue;
                f.v = {(frand() - 0.5f) * 0.5f, (frand() - 0.5f) * 0.2f, (frand() - 0.5f) * 0.5f};
                f.ph = frand() * 6.28f; f.w = 1.6f + 1.4f * frand(); f.life = 12.f + 18.f * frand();
                fireflies.push_back(f);
            }
    }
    // Vogelschwarm: am Tag alle 45 bis 150 s, quer über den Himmel knapp unter den Wolken
    flockT -= dt;
    if (flockT <= 0.f) {
        flockT = (lowPerf ? 90.f : 45.f) + 105.f * frand();
        if (day > 0.35f && !wet && flocks.size() < 2 && outside) {
            Flock fl;
            const float a = frand() * 6.2831853f;
            fl.dir = {std::cos(a), 0.f, std::sin(a)};
            const V3 side{-fl.dir.z, 0.f, fl.dir.x};
            const float off = (frand() < 0.5f ? -1.f : 1.f) * (10.f + 45.f * frand());
            const float y = clouds::BASE_Y - 6.f - 6.f * frand();
            const V3 c = V3{pos.x, y, pos.z} - fl.dir * 110.f + side * off;
            fl.speed = 8.f + 3.f * frand(); fl.length = 220.f;
            const int n = 5 + int(frand() * 8.f);
            for (int i = 0; i < n; ++i) {  // lockeres V
                const int row = (i + 1) / 2, sgn = (i % 2) ? -1 : 1;
                Bird b;
                b.p = c - fl.dir * (1.6f * row + frand() * 0.8f) + side * (sgn * 1.5f * row + (frand() - 0.5f)) + V3{0.f, (frand() - 0.5f) * 1.2f, 0.f};
                b.ph = frand() * 6.28f;
                fl.birds.push_back(b);
            }
            flocks.push_back(std::move(fl));
        }
    }
    for (auto& fl : flocks) {
        fl.travelled += fl.speed * dt;
        for (auto& b : fl.birds) { b.p = b.p + fl.dir * (fl.speed * dt); b.p.y += std::sin(float(clockT) * 0.7f + b.ph) * 0.15f * dt; }
    }
    flocks.erase(std::remove_if(flocks.begin(), flocks.end(), [](const Flock& f) { return f.travelled > f.length; }), flocks.end());
    for (auto& b : butterflies) {  // flattern ziellos um ihren Platz
        b.retarget -= dt;
        if (b.retarget <= 0.f) {
            b.retarget = 0.8f + 2.f * frand();
            b.target = b.anchor + V3{(frand() - 0.5f) * 5.f, (frand() - 0.3f) * 1.4f, (frand() - 0.5f) * 5.f};
        }
        const V3 d = b.target - b.p;
        const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        if (len > 0.05f) {
            const V3 step = d * (std::min(len, 1.6f * dt) / len);
            const V3 np = b.p + step + V3{0.f, std::sin(float(clockT) * 6.f + b.ph) * 0.6f * dt, 0.f};
            if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) b.p = np; else b.retarget = 0.f;
            const float ty = std::atan2(d.x, -d.z);
            b.yaw += std::remainder(ty - b.yaw, 6.2831853f) * std::min(1.f, dt * 4.f);
        }
    }
    for (auto& d : dragonflies) {  // schnelle gerade Flüge, dazwischen stehen sie in der Luft
        if (d.wait > 0.f) { d.wait -= dt; d.p.y += std::sin(float(clockT) * 3.f + d.ph) * 0.05f * dt; continue; }
        const V3 dd = d.target - d.p;
        const float len = std::sqrt(dd.x * dd.x + dd.y * dd.y + dd.z * dd.z);
        if (len < 0.1f) {
            d.wait = 0.4f + 1.4f * frand();
            d.target = d.anchor + V3{(frand() - 0.5f) * 8.f, (frand() - 0.5f) * 0.8f, (frand() - 0.5f) * 8.f};
            continue;
        }
        const V3 np = d.p + dd * (std::min(len, 6.5f * dt) / len);
        if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) d.p = np; else { d.target = d.anchor; d.wait = 0.2f; }
        d.yaw = std::atan2(dd.x, -dd.z);
    }
    for (auto& f : fireflies) {  // treiben langsam
        f.life -= dt;
        if (frand() < dt * 0.6f) f.v = {(frand() - 0.5f) * 0.5f, (frand() - 0.5f) * 0.25f, (frand() - 0.5f) * 0.5f};
        const V3 np = f.p + f.v * dt;
        if (world.get((int)std::floor(np.x), (int)std::floor(np.y), (int)std::floor(np.z)) == AIR) f.p = np; else f.v = f.v * -1.f;
    }
}

// Flügel: zwei Flächen am Gelenk (Länge hl entlang der Blickrichtung), jede um flap gegen die Waagrechte gekippt
void Game::wingPair(std::vector<Vertex>& V, const V3& p, float yaw, float flap, float hl, float len, int tile, float lt, float tl) {
    const V3 f{std::sin(yaw), 0.f, -std::cos(yaw)}, rgt{std::cos(yaw), 0.f, std::sin(yaw)}, up{0.f, 1.f, 0.f};
    const float invN = 1.f / ATLAS_N, e = 0.02f;
    const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
    const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
    const V3 hf = p + f * hl, hb = p - f * hl;
    for (int s = -1; s <= 1; s += 2) {
        const V3 d = rgt * (float(s) * std::cos(flap) * len) + up * (std::sin(flap) * len);
        const V3 tf = hf + d, tb = hb + d;
        Vertex a{hf.x, hf.y, hf.z, u0, v0, lt, tl, lt}, b{tf.x, tf.y, tf.z, u1, v0, lt, tl, lt}, c{tb.x, tb.y, tb.z, u1, v1, lt, tl, lt}, dd{hb.x, hb.y, hb.z, u0, v1, lt, tl, lt};
        V.insert(V.end(), {a, b, c, a, c, dd});
    }
}

void Game::buildCritters(const V3& sR, const V3& uU) {
    critterV.clear();
    const float t = float(clockT);
    for (const auto& b : butterflies) {
        float lt, tl, bl; approxLight(b.p.x, b.p.y, b.p.z, lt, tl, bl);
        const float flap = 0.15f + 1.15f * std::fabs(std::sin(t * 11.f + b.ph));  // schnelles Flattern
        wingPair(critterV, b.p, b.yaw, flap, 0.08f, 0.2f, TILE_BUTTERFLY0 + b.col, lt, tl);
    }
    for (const auto& d : dragonflies) {  // ab 1.84: schmaler Körper, zwei Flügelpaare, die schnell schwirren
        float lt, tl, bl; approxLight(d.p.x, d.p.y, d.p.z, lt, tl, bl);
        const V3 f{std::sin(d.yaw), 0.f, -std::cos(d.yaw)};
        wingPair(critterV, d.p, d.yaw, 0.f, 0.19f, 0.022f, TILE_DFLY_BODY, lt, tl);
        const float flap = 0.08f + 0.35f * std::fabs(std::sin(t * 45.f + d.ph));
        wingPair(critterV, d.p + f * 0.07f + V3{0.f, 0.01f, 0.f}, d.yaw, flap, 0.035f, 0.17f, TILE_DFLY_WING, lt, tl);
        wingPair(critterV, d.p - f * 0.02f + V3{0.f, 0.01f, 0.f}, d.yaw, 0.43f - flap, 0.035f, 0.15f, TILE_DFLY_WING, lt, tl);
    }
    puffV.clear();
    for (const auto& f : fireflies) {
        if (f.kind == 2) {  // ab 1.81 Nebelschwade: wächst auf, löst sich am Ende auf (eigener, halbdurchsichtiger Durchgang)
            const float k = std::min(1.f, std::min(f.life / 1.5f, (7.f - f.life) / 2.f));
            const float sz = 0.6f + 1.25f * std::max(0.f, k) + 0.12f * std::sin(t * f.w + f.ph);
            if (sz < 0.05f) continue;
            const int tile = TILE_MIST_PUFF;
            const float invN = 1.f / ATLAS_N, e = 0.02f;
            const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
            const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
            const V3 a = sR * sz, b = uU * sz;
            const V3 c0 = f.p - a - b, c1 = f.p + a - b, c2 = f.p + a + b, c3 = f.p - a + b;
            Vertex q0{c0.x, c0.y, c0.z, u0, v1, 1.f, 0.f, 1.f}, q1{c1.x, c1.y, c1.z, u1, v1, 1.f, 0.f, 1.f},
                   q2{c2.x, c2.y, c2.z, u1, v0, 1.f, 0.f, 1.f}, q3{c3.x, c3.y, c3.z, u0, v0, 1.f, 0.f, 1.f};
            puffV.insert(puffV.end(), {q0, q1, q2, q0, q2, q3});
            continue;
        }
        const float glow = f.spore ? 0.55f + 0.35f * std::sin(t * f.w + f.ph) : std::pow(std::max(0.f, std::sin(t * f.w + f.ph)), 2.f);
        const float sz = f.spore ? 0.016f + 0.012f * glow : 0.018f + 0.03f * glow;
        if (glow < 0.05f) continue;  // aus
        const int tile = f.spore ? TILE_SPORE : TILE_FIREFLY;
        const float invN = 1.f / ATLAS_N, e = 0.1f;
        const float u0 = ((tile % ATLAS_N) + e) * invN, u1 = ((tile % ATLAS_N) + 1 - e) * invN;
        const float v0 = ((tile / ATLAS_N) + e) * invN, v1 = ((tile / ATLAS_N) + 1 - e) * invN;
        const V3 a = sR * sz, b = uU * sz;
        const V3 c0 = f.p - a - b, c1 = f.p + a - b, c2 = f.p + a + b, c3 = f.p - a + b;
        Vertex q0{c0.x, c0.y, c0.z, u0, v1, 0.05f, 0.f, 0.05f}, q1{c1.x, c1.y, c1.z, u1, v1, 0.05f, 0.f, 0.05f},
               q2{c2.x, c2.y, c2.z, u1, v0, 0.05f, 0.f, 0.05f}, q3{c3.x, c3.y, c3.z, u0, v0, 0.05f, 0.f, 0.05f};
        critterV.insert(critterV.end(), {q0, q1, q2, q0, q2, q3});
    }
    for (const auto& fl : flocks) {
        const float yaw = std::atan2(fl.dir.x, -fl.dir.z);
        for (const auto& b : fl.birds) wingPair(critterV, b.p, yaw, 0.55f * std::sin(t * 7.5f + b.ph), 0.22f, 0.95f, TILE_BIRD, 1.f, 0.f);
    }
    buildFish(sR, uU);  // ab 1.94
    buildFlyers(sR, uU);  // ab 1.95
    critterQuads = int(critterV.size() / 6);
}

void Game::updateFeatureCaves(float dt) {
    caveFeatT += dt;
    if (caveFeatT < 1.f || dead) return;
    caveFeatT = 0.f;
    spiderSpawnT += 1.f;
    const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
    world.caveFeaturesNear(px - 40, pz - 40, px + 40, pz + 40, [&](const cavefeat::Feature& f) {
        const bool nearHall = cavefeat::ellipse(f, px, pz) < 2.2f && pos.y > f.floorY - 8 && pos.y < f.floorY + f.hy + 6;
        if (!nearHall) return;
        if (f.kind == cavefeat::SPIDER) {
            // Königin: eine je Nest, bis sie besiegt ist
            const int64_t key = nestKey(f.nx, f.nz);
            const float dn = std::hypot(pos.x - (f.nx + 0.5f), pos.z - (f.nz + 0.5f));
            bool alive = false;
            for (const Mob& m : mobs) if (m.type == MOB_QUEEN && int(m.tx) == f.nx && int(m.tz) == f.nz) alive = true;
            if (!alive && dn < 30.f && !queensDone.count(key) && world.loaded(f.nx, f.nz) && !peaceful) {
                spawnSpiderAt(f.nx + 0.5f, float(f.floorY + 2), f.nz + 0.5f, true);
                mobs.back().tx = float(f.nx); mobs.back().tz = float(f.nz); mobs.back().ty = float(f.floorY + 2);
                // ab 1.77: mit ihr erscheinen ein paar kleine Spinnen (3-5) rings um das Nest, sonst keine
                const int n = 3 + int(mrnd() * 3.f) % 3;
                for (int k = 0, tries = 0; k < n && tries < 40; ++tries) {
                    const float a = mrnd() * 6.2831853f, d = 3.5f + mrnd() * 3.f;
                    const int x = (int)std::floor(f.nx + 0.5f + std::cos(a) * d), z = (int)std::floor(f.nz + 0.5f + std::sin(a) * d);
                    if (!world.loaded(x, z)) continue;
                    int y = -1;
                    for (int yy = f.floorY + 4; yy >= f.floorY - 2; --yy) if (mobSolid(x, yy - 1, z) && !mobSolid(x, yy, z) && !mobSolid(x, yy + 1, z)) { y = yy; break; }
                    if (y < 0) continue;
                    spawnSpiderAt(x + 0.5f, float(y), z + 0.5f, false);
                    ++k;
                }
            }
        } else if (f.kind == cavefeat::MUSHROOM) {  // Quallen im See der Pilzhöhle
            int near = 0;  // ab 1.76 im Teich bzw. See (ein großer See hat mehr Quallen)
            const float reach = f.pondR + 6.f;
            for (const Mob& m : mobs) if (m.type == MOB_JELLY && std::fabs(m.x - f.pondX) < reach && std::fabs(m.z - f.pondZ) < reach) ++near;
            if (near >= (f.pondR > 5.f ? 5 : 3) || mrnd() > 0.3f) return;
            const float a = mrnd() * 6.2831853f, d = std::sqrt(mrnd()) * f.pondR * 0.6f;
            const int x = (int)std::floor(f.pondX + std::cos(a) * d), z = (int)std::floor(f.pondZ + std::sin(a) * d);
            const int top = f.floorY - 1;
            if (!world.loaded(x, z) || !jellyWater(x, top, z) || !jellyWater(x, top - 1, z)) return;
            Mob m;
            m.type = MOB_JELLY;
            m.x = x + 0.2f + 0.6f * mrnd(); m.z = z + 0.2f + 0.6f * mrnd();
            m.y = float(top - 1) + 0.03f;
            if (!jellyFits(m.x, m.y, m.z)) return;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.pulse = mrnd();
            m.idleT = 2.f + 4.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
        }
    });
}

void Game::spawnJellies(float dt) {
    jellySpawnT += dt;
    if (jellySpawnT < 5.f) return;
    jellySpawnT = 0.f;
    if (dead || mobs.size() >= 300) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_JELLY && std::fabs(m.x - pos.x) < 64.f && std::fabs(m.z - pos.z) < 64.f) ++near;
    if (near >= 8) return;
    for (int tries = 0; tries < 24; ++tries) {
        const float a = mrnd() * 6.2831853f, r = 10.f + 38.f * mrnd();
        const int x = (int)std::floor(pos.x + std::cos(a) * r), z = (int)std::floor(pos.z + std::sin(a) * r);
        if (!world.loaded(x, z)) continue;
        int top = -1;  // oberste Wasserzelle der Säule
        const bool under = (tries & 1) != 0;  // ab 1.69 jeder zweite Versuch: unterirdische Seen in der Nähe des Spielers
        if (!under) {
            for (int y = std::min(CY - 1, int(pos.y) + 24); y > 30; --y) {
                const uint8_t b = world.get(x, y, z);
                if (b == WATER) { top = y; break; }
                if (b != AIR) break;
            }
        } else {
            for (int y = std::min(CY - 2, int(pos.y) + 10); y > std::max(2, int(pos.y) - 20); --y)
                if (world.get(x, y, z) == WATER && world.get(x, y + 1, z) == AIR) { top = y; break; }
            if (top >= 0 && top > world.surfaceHeight(x, z) - 8) top = -1;  // nur unter der Erde
        }
        if (top < 0 || !jellyWater(x, top - 1, z)) continue;  // mindestens 2 Blöcke tief
        if (!under && !lakeOrRiver(x, top, z)) continue;
        const int n = 1 + int(mrnd() * 3.f) % 3;  // 1-3 zusammen
        for (int q = 0; q < n; ++q) {
            Mob m;
            m.type = MOB_JELLY;
            m.x = x + 0.2f + 0.6f * mrnd(); m.z = z + 0.2f + 0.6f * mrnd();
            m.y = float(top - 1) + 0.03f + (jellyWater(x, top - 2, z) ? -0.8f * mrnd() : 0.f);
            if (!jellyFits(m.x, m.y, m.z)) continue;
            m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
            m.pulse = mrnd();
            m.idleT = 2.f + 4.f * mrnd();
            m.rng = uint32_t(mrnd() * 4e9f) | 1u;
            mobs.push_back(m);
        }
        return;
    }
}

// ----- Glimmauge: schwebt einige Blöcke über dem Boden und hält Abstand. Sieht es den Spieler, ziehen sich die Scherben eng um
// den Kern zusammen (0,7 s), dann fliegt eine Nebelkugel auf ihn zu (30 HP).
bool Game::lineOfSight(const V3& a, const V3& b) const {
    const V3 d = b - a;
    const float len = std::sqrt(dot(d, d));
    if (len < 0.01f) return true;
    const RayHit h = world.raycast(a.x, a.y, a.z, d.x / len, d.y / len, d.z / len, len);
    if (!h.hit) return true;
    const float hx = h.x + 0.5f - a.x, hy = h.y + 0.5f - a.y, hz = h.z + 0.5f - a.z;
    return std::sqrt(hx * hx + hy * hy + hz * hz) > len - 0.8f;
}

void Game::updateEye(Mob& m, float dt) {
    m.hurt = std::max(0.f, m.hurt - dt);
    m.modeT += dt;
    m.attackCD = std::max(0.f, m.attackCD - dt);
    m.phase += dt * 0.4f;
    const float dx = pos.x - m.x, dz = pos.z - m.z, hd = std::sqrt(dx * dx + dz * dz);
    const V3 core{m.x, m.y + 0.62f, m.z}, chest{pos.x, pos.y + 1.1f, pos.z};
    const bool sees = !dead && !calmMobs() && hd < 26.f * stealthMul() && std::fabs(pos.y - m.y) < 18.f && lineOfSight(core, chest);  // ab 1.95 Schattenmantel
    // Ziel: über dem Boden schweben, beim Spieler auf etwa 9 Blöcke Abstand kreisen, sonst langsam treiben
    int gy = (int)std::floor(m.y);
    while (gy > 1 && !mobSolid((int)std::floor(m.x), gy - 1, (int)std::floor(m.z)) && !isLiquid(world.get((int)std::floor(m.x), gy - 1, (int)std::floor(m.z))) && (int)std::floor(m.y) - gy < 24) --gy;
    float tx = m.x + std::sin(m.targetYaw) * 3.f, tz = m.z - std::cos(m.targetYaw) * 3.f;
    if (sees || hd < 26.f) {
        const float a = std::atan2(-dx, -dz) + 0.6f * std::sin(m.phase);
        tx = pos.x + std::sin(a) * 9.f; tz = pos.z + std::cos(a) * 9.f;
        m.yaw = std::atan2(dx, -dz);
    } else if (m.rnd() < dt * 0.3f) m.targetYaw = m.rnd() * 6.2831853f;
    const float ty = float(gy) + 5.f + 1.2f * std::sin(float(clockT) * 0.9f + m.tx);
    const MobInfo& mi = mobInfo(m.type);
    auto solidF = [&](int x, int y, int z) { return mobSolid(x, y, z) || isLiquid(world.get(x, y, z)); };
    auto step = [&](float vx, float vy2, float vz) {
        const float nx = m.x + vx * dt, ny = m.y + vy2 * dt, nz = m.z + vz * dt;
        if (!mobBlocked(solidF, nx, m.y, m.z, mi.radius, mi.height)) m.x = nx;
        if (!mobBlocked(solidF, m.x, m.y, nz, mi.radius, mi.height)) m.z = nz;
        if (!mobBlocked(solidF, m.x, ny, m.z, mi.radius, mi.height)) m.y = ny;
    };
    float vx = tx - m.x, vz = tz - m.z;
    const float vl = std::sqrt(vx * vx + vz * vz);
    const float sp = std::min(mi.speed, vl * 0.8f);
    if (vl > 0.01f) { vx = vx / vl * sp; vz = vz / vl * sp; }
    step(vx, std::max(-1.5f, std::min(1.5f, (ty - m.y) * 0.8f)), vz);
    if (m.mode == 0 && sees && m.attackCD <= 0.f && hd < 24.f) { m.mode = 1; m.modeT = 0.f; }
    if (m.mode == 1 && m.modeT >= 0.7f) {
        m.mode = 0; m.modeT = 0.f; m.attackCD = 2.6f + 1.5f * m.rnd();
        if (sees) {
            const V3 d = chest - core;
            const float l = std::sqrt(dot(d, d)) + 1e-4f;
            mistOrbs.push_back(MistOrb{core + d * (0.5f / l), d * (9.f / l), 4.f});
            sfx.play(SM_WATER, SK_STEP, 0.6f);
        }
    }
}

void Game::updateMistOrbs(float dt) {
    for (size_t i = 0; i < mistOrbs.size();) {
        MistOrb& o = mistOrbs[i];
        bool gone = false;
        o.life -= dt;
        const int sub = 3;
        for (int s = 0; s < sub && !gone; ++s) {
            const float h = dt / sub;
            o.p = o.p + o.v * h;
            // Spieler: Abstand zur Körperachse
            const float cy = std::max(pos.y + 0.2f, std::min(pos.y + 1.6f, o.p.y));
            const float ddx = o.p.x - pos.x, ddy = o.p.y - cy, ddz = o.p.z - pos.z;
            if (!dead && ddx * ddx + ddy * ddy + ddz * ddz < 0.55f * 0.55f * o.size * o.size) {
                hurt(o.dmg, false, causeMob(o.size > 1.2f ? MOB_WARDEN : MOB_EYE), true);  // große Kugeln schießt nur der Basaltkönig
                knockFrom(o.p.x - o.v.x, o.p.z - o.v.z, knockFor(o.dmg) * 0.8f, 3.f);  // ab 1.91 Rückstoß in Flugrichtung
                spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 12, 0.4f, 1.2f, 0.6f, -0.5f, 0.07f);
                gone = true;
            } else if (mobSolid((int)std::floor(o.p.x), (int)std::floor(o.p.y), (int)std::floor(o.p.z))) {
                spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 10, 0.4f, 1.0f, 0.6f, -0.5f, 0.07f);
                gone = true;
            }
        }
        if (!gone && frand() < 0.6f) spawnTileParticles(o.p.x, o.p.y, o.p.z, TILE_EYE0 + 1, 1, 0.12f, 0.2f, 0.4f, -0.4f, 0.05f);  // Schweif
        if (gone || o.life <= 0.f) { mistOrbs[i] = mistOrbs.back(); mistOrbs.pop_back(); } else ++i;
    }
}

void Game::spawnSulfurMobs(float dt) {
    sulfurSpawnT += dt;
    if (sulfurSpawnT < 1.f) return;  // ab 1.83 öfter (vorher alle 2 s)
    sulfurSpawnT = 0.f;
    if (dead || mobs.size() >= 300 || peaceful) return;
    int walkers = 0, eyes = 0;
    for (const Mob& m : mobs) {
        if (std::fabs(m.x - pos.x) > 80.f || std::fabs(m.z - pos.z) > 80.f) continue;
        if (m.type == MOB_WALKER) ++walkers; else if (m.type == MOB_EYE) ++eyes;
    }
    spawnSaltCrab();  // ab 1.85
    const bool wantWalker = walkers < 5 && mrnd() < 0.7f, wantEye = eyes < 4 && mrnd() < 0.5f;  // ab 1.83 mehr (vorher bis 3 bzw. 2)
    if (!wantWalker && !wantEye) return;
    const bool walker = wantWalker && (!wantEye || mrnd() < 0.6f);
    for (int tries = 0; tries < 8; ++tries) {
        const float a = mrnd() * 6.2831853f, d = 22.f + 24.f * mrnd();
        const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
        if (!world.loaded(x, z) || !sulfur::inZoneX(x)) continue;
        const int h = world.surfaceHeight(x, z);
        if (h <= sulfur::SD_POOL_Y || h >= CY - 8 || isLiquid(world.get(x, h, z))) continue;
        Mob m;
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        if (walker) {
            bool free = true;
            for (int k = 1; k <= 4 && free; ++k) free = !mobSolid(x, h + k, z);
            if (!free) continue;
            m.type = MOB_WALKER; m.hp = WALKER_HP;
            m.x = x + 0.5f; m.y = float(h + 1); m.z = z + 0.5f;
        } else {
            const int y = h + 6;
            bool free = true;
            for (int k = 0; k <= 2 && free; ++k) free = !mobSolid(x, y + k, z);
            if (!free) continue;
            m.type = MOB_EYE; m.hp = EYE_HP;
            m.x = x + 0.5f; m.y = float(y); m.z = z + 0.5f; m.tx = mrnd() * 6.f;
            m.attackCD = 2.f;
        }
        mobs.push_back(m);
        return;
    }
}

// ----- ab 1.85 Salzkrabbe: nur am Ufer auf Salz, nahe am Sud; verhält sich wie die Krabbe und bleibt in der Nähe ihres Fundorts
void Game::spawnSaltCrab() {
    int n = 0;
    for (const Mob& m : mobs) if (m.type == MOB_SALTCRAB && std::fabs(m.x - pos.x) < 80.f && std::fabs(m.z - pos.z) < 80.f) ++n;
    if (n >= 4 || mrnd() > 0.5f) return;
    for (int tries = 0; tries < 12; ++tries) {
        const float a = mrnd() * 6.2831853f, d = 10.f + 26.f * mrnd();
        const int x = (int)std::floor(pos.x + std::cos(a) * d), z = (int)std::floor(pos.z + std::sin(a) * d);
        if (!world.loaded(x, z)) continue;
        const int h = world.surfaceHeight(x, z);
        if (h <= 2 || world.get(x, h, z) != MARBLE || mobSolid(x, h + 1, z) || isLiquid(world.get(x, h + 1, z))) continue;
        bool sud = false;
        for (int dx = -3; dx <= 3 && !sud; ++dx) for (int dz = -3; dz <= 3 && !sud; ++dz) for (int dy = -1; dy <= 1 && !sud; ++dy) sud = world.get(x + dx, h + dy, z + dz) == SUD;
        if (!sud) continue;
        Mob m;
        m.rng = uint32_t(mrnd() * 4e9f) | 1u;
        m.type = MOB_SALTCRAB; m.hp = MOB_MAX_HP;
        m.x = x + 0.5f; m.y = float(h + 1); m.z = z + 0.5f; m.tx = m.x; m.tz = m.z;  // Fundort
        m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
        mobs.push_back(m);
        return;
    }
}

void Game::noteWardenHp() {
    for (const auto* lst : {&mobs, &otherMobs})
        for (const Mob& m : *lst) {
            if (m.type != MOB_WARDEN || m.hp <= 0.f || m.hp >= WARDEN_HP) continue;
            const fortress::Hall h = world.fortressHall((int)std::floor(m.x), (int)std::floor(m.z));
            if (h.ok && !wardensDone.count(h.key)) wardenHpLeft[h.key] = m.hp;
        }
}

void Game::patchFortressStairs() {
    const fortress::Hall h = world.fortressHall((int)std::floor(pos.x), (int)std::floor(pos.z));
    if (!h.ok || !h.lay || fortressStairsDone.count(h.key)) return;
    static const int SX[4] = {0, 1, 0, -1}, SZ[4] = {-1, 0, 1, 0};
    bool all = true;
    for (const auto& s : h.lay->lowStairs) {
        const int x = s[0], y = s[1], z = s[2], d = s[3], px = x + SX[d], pz = z + SZ[d];
        if (!world.loaded(x, z) || !world.loaded(px, pz)) { all = false; continue; }
        if (world.get(x, y, z) != AIR || world.get(px, y, pz) != BASALT_BRICK_B || world.get(px, y + 1, pz) != SPRUCE_STAIRS) continue;
        world.set(x, y, z, SPRUCE_STAIRS, fortress::stairMeta(d, false));
        needsSave = true;
    }
    if (all) fortressStairsDone.insert(h.key);
}

void Game::updateWardenSpawn(float dt) {
    wardenCheckT += dt;
    if (wardenCheckT < 0.5f) return;
    wardenCheckT = 0.f;
    noteWardenHp();
    patchFortressStairs();
    if (dead || peaceful) return;  // ab 1.87 auch beim Fliegen (Noclip) und bei unendlichem Leben
    const fortress::Hall h = world.fortressHall((int)std::floor(pos.x), (int)std::floor(pos.z));
    if (!h.ok || wardensDone.count(h.key)) return;
    const bool inside = pos.x >= h.x0 - 1 && pos.x <= h.x1 + 2 && pos.z >= h.z0 - 1 && pos.z <= h.z1 + 2 && pos.y >= h.y - 4 && pos.y <= h.y + 12;
    if (!inside) return;
    for (const Mob& m : mobs) if (m.type == MOB_WARDEN) return;
    Mob m;
    m.rng = uint32_t(mrnd() * 4e9f) | 1u;
    m.type = MOB_WARDEN; m.hp = WARDEN_HP;
    if (auto it = wardenHpLeft.find(h.key); it != wardenHpLeft.end()) m.hp = std::max(1.f, std::min(WARDEN_HP, it->second));  // ab 1.94 angeschlagen bleibt angeschlagen
    m.x = h.x + 0.5f; m.y = float(h.y); m.z = h.z + 0.5f;
    m.px = m.x; m.py = m.y; m.pz = m.z;
    m.yaw = std::atan2(pos.x - m.x, -(pos.z - m.z)); m.targetYaw = m.yaw; m.pyaw = m.yaw;
    m.attackCD = 1.5f; m.glideT = 2.f;
    mobs.push_back(m);
    mobSound(mobs.back(), 0);
}

// Sieg: die gerade getragene Rüstung wird unzerstörbar (und ist wieder wie neu); dazu viele Schwefelkristalle
void Game::wardenDefeated(const Mob& m, float y) {
    rewardPieces = 0;
    for (Stack& a : inv.armor) {
        ArmorInfo ai;
        if (a.empty() || !armorInfo(a.type, ai)) continue;
        a.dmg = uint16_t((a.dmg & ~ARMOR_DMG_MASK) | ARMOR_UNBREAKABLE);
        ++rewardPieces;
    }
    rewardMsgUntil = clockT + 7.0;
    const int n = 8 + int(mrnd() * 5.f) % 5;
    for (int k = 0; k < n; ++k) spawnDropStack(Stack{XITEM, 1, XI_CRYSTAL}, m.x + (mrnd() - 0.5f) * 2.f, y + 1.f, m.z + (mrnd() - 0.5f) * 2.f);
    for (int k = 0; k < 4; ++k) spawnDropStack(Stack{XITEM, 1, XI_BASALT}, m.x, y + 1.f, m.z);
    spawnDropStack(Stack{XITEM, 1, XI_SULFUR_CORE}, m.x, y + 1.f, m.z);  // ab 1.87 immer genau ein Schwefelkern
    const fortress::Hall h = world.fortressHall((int)std::floor(m.x), (int)std::floor(m.z));
    if (h.ok) { wardensDone.insert(h.key); wardenHpLeft.erase(h.key); }
    sfx.playFx(FX_CLICK, 0.9f);
}

// Nebel über dem Schwefelsud (auch über ausgegossenem in der Oberwelt): grüne Schwaden steigen auf, über weiten Becken dichter
void Game::updateSudMist(float dt) {
    sudMistT += dt * (lowPerf ? 24.f : 70.f);  // viele Versuche: die meisten treffen keinen Sud
    const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z);
    int tries = 0;
    int puffs = 0;
    for (const auto& f : fireflies) puffs += f.kind == 2;
    while (sudMistT >= 1.f && tries < 80) {
        sudMistT -= 1.f; ++tries;
        const float a = frand() * 6.2831853f, d = 1.f + 19.f * frand();  // nah dichter als fern
        const int x = px + int(std::cos(a) * d), z = pz + int(std::sin(a) * d);
        if (!world.loaded(x, z)) continue;
        int y = std::min(CY - 2, (int)std::floor(pos.y) + 10);
        const int lo = std::max(1, (int)std::floor(pos.y) - 30);
        while (y > lo && world.get(x, y, z) == AIR) --y;
        if (world.get(x, y, z) != SUD || world.get(x, y + 1, z) != AIR) continue;
        if (puffs >= (lowPerf ? 90 : 220) || fireflies.size() > 320) break;
        ++puffs;
        Firefly q;
        q.p = {x + frand(), y + 0.9f + frand() * 0.5f, z + frand()};
        q.v = {(frand() - 0.5f) * 0.25f, 0.25f + 0.25f * frand(), (frand() - 0.5f) * 0.25f};
        q.life = 5.f + 2.f * frand();
        q.ph = frand() * 6.28f; q.w = 0.9f + 0.8f * frand(); q.kind = 2; q.spore = true;
        fireflies.push_back(q);
    }
    sudMistT = std::min(sudMistT, 3.f);
}

void Game::spawnEagles(float dt) {
    eagleSpawnT += dt;
    if (eagleSpawnT < 10.f) return;
    eagleSpawnT = 0.f;
    if (dead || mobs.size() >= 300) return;
    std::vector<wgen::Gen::Island> isl;
    world.islandsNear(pos.x - 110.0, pos.z - 110.0, pos.x + 110.0, pos.z + 110.0, isl);
    if (isl.empty()) return;
    int near = 0;
    for (const Mob& m : mobs) if (m.type == MOB_EAGLE && std::fabs(m.x - pos.x) < 140.f && std::fabs(m.z - pos.z) < 140.f) ++near;
    if (near >= std::min(3, int(isl.size()))) return;
    const auto& is = isl[size_t(mrnd() * float(isl.size())) % isl.size()];
    if (std::hypot(float(is.x) - pos.x, float(is.z) - pos.z) < 20.f) return;  // nicht direkt neben dem Spieler auftauchen
    Mob m;
    m.type = MOB_EAGLE;
    m.hp = MOB_MAX_HP;  // ab 1.67: so viel Leben wie die anderen Tiere (vorher 16)
    if (!eagleSpot(is, m.x, m.y, m.z)) return;
    m.yaw = mrnd() * 6.2831853f; m.targetYaw = m.yaw;
    m.mode = 0; m.modeT = 4.f + 10.f * mrnd();
    m.rng = uint32_t(mrnd() * 4e9f) | 1u;
    mobs.push_back(m);
}

// ===== ab 1.61: Steinschleuder =====
bool Game::takePebble() {  // einen kleinen Stein aus Hotbar, Inventar oder Rucksack nehmen
    auto take = [](Stack& st) { if (st.empty() || st.type != PEBBLE) return false; if (--st.count == 0) st = Stack(); return true; };
    for (auto& st : inv.slots) if (take(st)) return true;
    for (auto& st : inv.bag) if (take(st)) return true;
    return false;
}

// ab 1.87: jeder Zauber nutzt den Stab um einen Einsatz ab; verbraucht zerbricht er
void Game::wearWand(uint8_t t) {
    Stack& w = inv.slots[selected];
    if (w.empty() || w.type != t) return;
    if (++w.dmg >= maxDurability(t)) { w = Stack(); sfx.play(SM_WOOD, SK_BREAK, 0.8f); sfx.playFx(FX_POP, 0.6f); }
    needsSave = true;
}

void Game::spawnTileParticles(float x, float y, float z, int tile, int count, float spread, float up, float life, float grav, float size) {
    if (lowPerf) count = std::max(1, count / 3);
    const float invN = 1.f / ATLAS_N;
    for (int i = 0; i < count; ++i) {
        Particle q;
        q.p = {x + (frand() - 0.5f) * spread, y + (frand() - 0.5f) * spread, z + (frand() - 0.5f) * spread};
        q.v = {(frand() - 0.5f) * 2.f * up, up * (0.3f + frand()), (frand() - 0.5f) * 2.f * up};
        q.life = life * (0.6f + 0.6f * frand());
        q.size = size * (0.7f + 0.6f * frand());
        const int rx = 1 + int(frand() * 1.99f), ry = 1 + int(frand() * 1.99f);  // aus der Mitte der Kachel (dort ist Farbe)
        q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
        q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
        q.lt = 1.f; q.tl = 1.f; q.grav = grav;
        particles.push_back(q);
    }
    if (particles.size() > 600) particles.erase(particles.begin(), particles.end() - 600);
}

void Game::castWand(uint8_t t) {
    const int k = wandKind(t);
    if (wandCd[k] > 0.f) return;
    if (!godImmortal) {  // ab 1.87: unendliches Leben und Mana
        if (mana < WAND_MANA) { sfx.playFx(FX_CLICK, 0.25f); return; }
        mana -= WAND_MANA;
    }
    wandCd[k] = WAND_CD;
    swingPh = 0.f;
    if (!spellsLoaded) loadSpellSounds();
    if (k == 3) sfx.play(SM_WATER, SK_STEP, 0.8f);  // ab 1.87 Schwefelstab: das Geräusch der Nebelkugel
    else sfx.playSpell(k, 0.85f);  // ab 1.67: das Zaubergeräusch je Stab
    wearWand(t);
    const V3 d = forward();
    const float ox = pos.x + d.x * 0.5f, oy = pos.y + EYE_H - 0.15f + d.y * 0.5f, oz = pos.z + d.z * 0.5f;
    if (k == 2) {  // Blitz: sofort
        const RayHit rh = world.raycast(ox, oy, oz, d.x, d.y, d.z, WAND_RANGE);
        float blockT = WAND_RANGE;
        if (rh.hit) { const float bx = rh.x + 0.5f - ox, by = rh.y + 0.5f - oy, bz = rh.z + 0.5f - oz; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
        int best = -1;
        float bt = blockT;
        for (size_t i = 0; i < mobs.size(); ++i) {
            const float tt = mobRayHitWide(mobs[i], ox, oy, oz, d.x, d.y, d.z, bt);
            if (tt >= 0.f && tt < bt) { bt = tt; best = int(i); }
        }
        const V3 hit{ox + d.x * bt, oy + d.y * bt, oz + d.z * bt};
        bolts.push_back(BoltFx{V3{ox, oy, oz}, hit, 0.30f, uint32_t(frand() * 1e6f) + 1u});
        spawnTileParticles(hit.x, hit.y, hit.z, kindTile(2), 14, 0.4f, 2.f, 0.4f, 3.f);
        if (best >= 0) { wandHit(size_t(best), 2, d); sfx.playRec(REC_MOBHIT, 0.5f); }
        return;
    }
    const float sp = 22.f;
    spells.push_back(Spell{k, ox, oy, oz, d.x * sp, d.y * sp, d.z * sp, 0.f});
}

// Strahl gegen ein Tier, etwas großzügiger als beim Schlagen (Zauber sollen auch knapp vorbei treffen)
float Game::mobRayHitWide(const Mob& m, float ox, float oy, float oz, float dx, float dy, float dz, float maxD) const {
    float t = mobRayHit(m, ox, oy, oz, dx, dy, dz, maxD);
    if (t >= 0.f) return t;
    const MobInfo& mi = mobInfo(m.type);
    const float cy = m.y + mi.height * mi.scale * 0.5f;
    const float px = m.x - ox, py = cy - oy, pz = m.z - oz;
    const float along = px * dx + py * dy + pz * dz;
    if (along < 0.f || along > maxD) return -1.f;
    const float qx = px - dx * along, qy = py - dy * along, qz = pz - dz * along;
    const float r = mi.radius * mi.scale + 0.45f;
    return qx * qx + qy * qy + qz * qz <= r * r ? along : -1.f;
}

void Game::wandHit(size_t i, int k, V3 d) {
    Mob& m = mobs[i];
    if (k == 3) {  // ab 1.87 Schwefelstab: doppelter Treffer, danach Gift statt des normalen Nachschadens
        m.poisonLeft = std::max(m.poisonLeft, SULFUR_WAND_POISON); m.poisonT = 0.f;
        const MobInfo& mi = mobInfo(m.type);
        spawnTileParticles(m.x, m.y + mi.height * mi.scale * 0.6f, m.z, kindTile(3), 18, 0.6f, 1.6f, 0.6f, -0.5f, 0.07f);
        hitMob(i, 2.f * WAND_DMG, V3{d.x, 0.f, d.z}, false);
        return;
    }
    m.dotT = 3.f; m.dotTick = 0.f;
    if (k == 0) m.fireT = 3.f;
    if (k == 1) m.slowT = 3.f;
    if (k == 2) { m.stunT = 3.f; m.speed = 0.f; m.chaseT = 0.f; }
    const MobInfo& mi = mobInfo(m.type);
    spawnTileParticles(m.x, m.y + mi.height * mi.scale * 0.6f, m.z, kindTile(k), 16, 0.6f, 2.f, 0.5f, k == 1 ? 4.f : 1.f);
    achWand = k;  // ab 2.33
    if (k == 0) achFireT = clockT;
    hitMob(i, WAND_DMG, V3{d.x, 0.f, d.z}, false);
    achWand = -1;
}

void Game::addDmgNum(float x, float y, float z, float dmg) {
    if (dmg <= 0.f) return;
    dmgNums.push_back(DmgNum{x + (frand() - 0.5f) * 0.3f, y, z + (frand() - 0.5f) * 0.3f, 0.f, int(std::lround(dmg))});
    if (dmgNums.size() > 40) dmgNums.erase(dmgNums.begin());
}

// Mana, Abklingzeiten, Geschosse, Blitzbilder, Schadenszahlen, Leuchtstäbe (jedes Bild)
void Game::updateMagic(float dt) {
    mana = godImmortal ? MANA_MAX : std::min(MANA_MAX, mana + MANA_REGEN * (wearsAcc(ACC_MANA) ? ACC_MANA_MUL : 1.f) * dt);  // ab 1.95 Manaquarz-Ring  // ab 1.87 unendliches Mana
    for (float& c : wandCd) c = std::max(0.f, c - dt);
    for (size_t i = 0; i < spells.size();) {
        Spell& sp = spells[i];
        bool gone = false;
        const int sub = 4;
        for (int s = 0; s < sub && !gone; ++s) {
            const float h = dt / sub;
            const float len = std::sqrt(sp.vx * sp.vx + sp.vy * sp.vy + sp.vz * sp.vz) * h;
            if (len < 1e-5f) continue;
            const float dx = sp.vx * h / len, dy = sp.vy * h / len, dz = sp.vz * h / len;
            const RayHit rh = world.raycast(sp.x, sp.y, sp.z, dx, dy, dz, len);
            float blockT = 1e9f;
            if (rh.hit) { const float bx = rh.x + 0.5f - sp.x, by = rh.y + 0.5f - sp.y, bz = rh.z + 0.5f - sp.z; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
            int best = -1;
            float bt = len;
            for (size_t k = 0; k < mobs.size(); ++k) {
                const float t = mobRayHitWide(mobs[k], sp.x, sp.y, sp.z, dx, dy, dz, len);
                if (t >= 0.f && t < bt && t <= blockT) { bt = t; best = int(k); }
            }
            if (best >= 0) { wandHit(size_t(best), sp.kind, V3{dx, dy, dz}); gone = true; break; }
            if (rh.hit) {
                spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 10, 0.3f, 1.5f, 0.4f, sp.kind == 1 ? 6.f : 1.f);
                gone = true;
                break;
            }
            sp.x += sp.vx * h; sp.y += sp.vy * h; sp.z += sp.vz * h;
            sp.dist += len;
            if (sp.dist >= WAND_RANGE) { spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 6, 0.3f, 1.f, 0.3f, 1.f); gone = true; }
        }
        if (!gone && sp.kind == 3) { if (frand() < 0.6f) spawnTileParticles(sp.x, sp.y, sp.z, TILE_EYE0 + 1, 1, 0.12f, 0.2f, 0.4f, -0.4f, 0.05f); }  // ab 1.87 Schweif wie die Nebelkugel
        else if (!gone && frand() < 0.8f) spawnTileParticles(sp.x, sp.y, sp.z, kindTile(sp.kind), 1, 0.15f, 0.3f, 0.35f, sp.kind == 1 ? 3.f : -1.f, 0.04f);  // Schweif
        if (gone) { spells[i] = spells.back(); spells.pop_back(); } else ++i;
    }
    for (size_t i = 0; i < bolts.size();) { bolts[i].t -= dt; if (bolts[i].t <= 0.f) { bolts[i] = bolts.back(); bolts.pop_back(); } else ++i; }
    for (size_t i = 0; i < dmgNums.size();) { dmgNums[i].t += dt; if (dmgNums[i].t >= 1.0f) dmgNums.erase(dmgNums.begin() + long(i)); else ++i; }
    updateGlowsticks(dt);
}

// Wirkungen der Stäbe auf ein Tier (im Welttakt): Nachschaden, Partikel; true = Tier ist dadurch gestorben
bool Game::tickMobEffects(size_t i, float dt) {
    Mob& m = mobs[i];
    if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }  // ab 1.95 z. B. durch den Dornenreif gestorben
    m.slowT = std::max(0.f, m.slowT - dt);
    m.stunT = std::max(0.f, m.stunT - dt);
    const MobInfo& mi = mobInfo(m.type);
    const float hy = m.y + mi.height * mi.scale * 0.6f;
    if (m.fireT > 0.f) { m.fireT -= dt; if (frand() < 0.5f) spawnTileParticles(m.x, hy, m.z, kindTile(0), 1, mi.radius * 2.f, 0.6f, 0.5f, -1.5f, 0.06f); }
    if (m.slowT > 0.f && frand() < 0.25f) spawnTileParticles(m.x, hy, m.z, kindTile(1), 1, mi.radius * 2.f, 0.3f, 0.6f, 2.f, 0.045f);
    if (m.stunT > 0.f && frand() < 0.35f) spawnTileParticles(m.x, m.y + mi.height * mi.scale + 0.15f, m.z, kindTile(2), 1, 0.5f, 0.4f, 0.3f, 0.f, 0.04f);
    if (m.poisonLeft > 0.f) {  // Gift: 1 Herz (20) je Sekunde; ab 1.87 für alle Tiere (auch in der Schwefeltiefe), mit Schadenszahl
        m.poisonT += dt;
        if (frand() < 0.3f) spawnTileParticles(m.x, hy, m.z, TILE_EYE0 + 1, 1, mi.radius * 2.f, 0.4f, 0.5f, -0.6f, 0.045f);
        if (m.poisonT >= 1.f) {
            m.poisonT -= 1.f;
            const float dmg = std::min(2.f * HP_SCALE, m.poisonLeft);
            stats.dmgDealt += std::min(dmg, std::max(0.f, m.hp));
            m.hp -= dmg;
            m.poisonLeft -= dmg;
            m.hurt = std::max(m.hurt, 0.2f);
            addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, dmg);
            if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }
        }
    }
    if (m.dotT > 0.f) {
        m.dotT -= dt;
        m.dotTick += dt;
        if (m.dotTick >= 1.f) {
            m.dotTick -= 1.f;
            stats.dmgDealt += std::min(HP_SCALE, std::max(0.f, m.hp));
            m.hp -= HP_SCALE;  // ab 1.69: 10 je Sekunde (vorher 1)
            m.hurt = std::max(m.hurt, 0.2f);
            addDmgNum(m.x, m.y + mi.height * mi.scale + 0.2f, m.z, HP_SCALE);
            if (m.hp <= 0.f && m.fireT > 0.f && clockT >= achFireT && clockT - achFireT < 4.0) achMark(ach::THREE_WANDS, 0);  // ab 2.33 am Feuerstab verbrannt
            if (m.hp <= 0.f && m.type != MOB_GHOST) { killMob(i); return true; }
        }
    }
    return false;
}

void Game::throwGlowstick() {
    if (clockT - lastGlowT < 0.35) return;
    Stack& st = inv.slots[selected];
    if (st.empty() || st.type != GLOWSTICK) return;
    lastGlowT = clockT;
    if (--st.count == 0) st = Stack();  // ab 1.68 immer verbraucht (vorher im Modus "alle Rohstoffe" nicht)
    const V3 d = forward();
    GlowProj g;
    g.x = pos.x + d.x * 0.4f; g.y = pos.y + EYE_H - 0.15f + d.y * 0.4f; g.z = pos.z + d.z * 0.4f;
    const float sp = 11.f;
    g.vx = d.x * sp; g.vy = d.y * sp + 2.5f; g.vz = d.z * sp; g.life = 6.f;
    glowProj.push_back(g);
    swingPh = 0.f;
    sfx.playFx(FX_CLICK, 0.5f);
    needsSave = true;
}

bool Game::placeGlowstick(float fx, float fy, float fz) {  // an der Stelle ablegen (fällt bis zum Boden)
    const int x = (int)std::floor(fx), z = (int)std::floor(fz);
    int y = (int)std::floor(fy);
    if (y < 1 || y >= CY) return false;
    for (int k = 0; k < 40 && y > 1 && world.get(x, y, z) == AIR && !solid(x, y - 1, z); ++k) --y;
    const uint8_t here = world.get(x, y, z);
    if (here != AIR && here != WILD_GRASS) return false;
    if (!solid(x, y - 1, z) || isTorch(world.get(x, y - 1, z))) return false;
    world.set(x, y, z, GLOWSTICK_B, uint8_t(int(frand() * 3.99f)));  // Zustand: Lage (gedreht)
    glowLife.push_back(GlowLife{x, y, z, GLOW_LIFE});
    lastEditT = now();
    needsSave = true;
    return true;
}

void Game::updateGlowsticks(float dt) {
    for (size_t i = 0; i < glowProj.size();) {
        GlowProj& g = glowProj[i];
        g.life -= dt;
        bool done = g.life <= 0.f;
        const int sub = 4;
        for (int s = 0; s < sub && !done; ++s) {
            const float h = dt / sub;
            g.vy -= 18.f * h;
            const float nx = g.x + g.vx * h, ny = g.y + g.vy * h, nz = g.z + g.vz * h;
            if (solid((int)std::floor(nx), (int)std::floor(ny), (int)std::floor(nz)) || isLiquid(world.get((int)std::floor(nx), (int)std::floor(ny), (int)std::floor(nz)))) {
                if (!placeGlowstick(g.x, g.y, g.z)) spawnDrop(GLOWSTICK, g.x, g.y, g.z);  // kein Platz: liegt als Gegenstand da
                done = true;
                break;
            }
            g.x = nx; g.y = ny; g.z = nz;
        }
        if (!done && frand() < 0.5f) spawnTileParticles(g.x, g.y, g.z, TILE_ITEM0 + 128, 1, 0.1f, 0.2f, 0.3f, 0.f, 0.03f);
        if (done) { glowProj[i] = glowProj.back(); glowProj.pop_back(); } else ++i;
    }
    for (size_t i = 0; i < glowLife.size();) {
        GlowLife& g = glowLife[i];
        g.left -= dt;
        if (world.get(g.x, g.y, g.z) != GLOWSTICK_B && world.loaded(g.x, g.z)) { glowLife[i] = glowLife.back(); glowLife.pop_back(); continue; }  // aufgehoben
        if (g.left <= 0.f && world.loaded(g.x, g.z)) {
            world.set(g.x, g.y, g.z, AIR);
            spawnTileParticles(g.x + 0.5f, g.y + 0.1f, g.z + 0.5f, TILE_ITEM0 + 128, 6, 0.4f, 0.6f, 0.4f, 1.f, 0.035f);
            needsSave = true;
            glowLife[i] = glowLife.back(); glowLife.pop_back();
            continue;
        }
        ++i;
    }
}

void Game::serializeGlowsticks(std::vector<uint8_t>& d) const {
    putU32(d, uint32_t(glowLife.size()));
    for (const GlowLife& g : glowLife) { putU32(d, uint32_t(g.x)); putU32(d, uint32_t(g.y)); putU32(d, uint32_t(g.z)); putF32(d, g.left); }
}

void Game::deserializeGlowsticks(const uint8_t* p, const uint8_t* e) {
    glowLife.clear();
    uint32_t n;
    if (!getU32(p, e, n) || n > 100000) return;
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t x, y, z; float l;
        if (!getU32(p, e, x) || !getU32(p, e, y) || !getU32(p, e, z) || !getF32(p, e, l)) return;
        glowLife.push_back(GlowLife{int(x), int(y), int(z), std::isfinite(l) ? std::max(0.f, std::min(GLOW_LIFE, l)) : GLOW_LIFE});
    }
}

// ab 1.67: leuchtende Würfel für Zauber, Blitze und fliegende Leuchtstäbe (warm = Fackellicht, kalt = hellblaues Licht)
void Game::addGlowCube(std::vector<Vertex>& V, float x, float y, float z, float h, int tile, float warm, float cold) {
    Mob dm;
    dm.x = x; dm.y = y; dm.z = z; dm.yaw = 0.f;
    MobPart pp{{-h, -h, -h, h, h, h}, {tile, tile, tile, tile, tile, tile}, 0.f, 0.f, 0.f, -1, 0.f};
    pp.texel = 16.f; pp.anchor = 2;
    const size_t v0 = V.size();
    mobAddPart(V, pp, dm, 1.f, 0.f, 1.f, warm);
    for (size_t k = v0; k < V.size(); ++k) { V[k].sky = 1.f; V[k].torch = warm; V[k].blue = cold; }
}

void Game::addMagicMeshes(std::vector<Vertex>& V) {
    for (const Spell& sp : spells) {
        if (sp.kind == 3) { addGlowCube(V, sp.x, sp.y, sp.z, 0.17f + 0.02f * std::sin(float(clockT) * 20.f), TILE_EYE0 + 1, 0.6f, 0.f); continue; }  // ab 1.87 wie die Nebelkugel
        const float pulse = 0.16f + 0.03f * std::sin(float(clockT) * 30.f);
        addGlowCube(V, sp.x, sp.y, sp.z, pulse, kindTile(sp.kind), sp.kind == 0 ? 1.f : 0.f, sp.kind == 1 ? 1.f : 0.f);
    }
    for (const GlowProj& g : glowProj) addGlowCube(V, g.x, g.y, g.z, 0.07f, TILE_ITEM0 + 128, 0.f, 1.f);
    for (const MistOrb& o : mistOrbs) addGlowCube(V, o.p.x, o.p.y, o.p.z, (0.17f + 0.02f * std::sin(float(clockT) * 20.f)) * o.size, TILE_EYE0 + 1, 0.6f, 0.f);  // ab 1.85 größer beim Basaltkönig  // ab 1.81 Nebelkugeln
    for (const BoltFx& b : bolts) {  // Zickzack aus kleinen Würfeln, flackert (jedes Bild neu verschoben)
        const V3 d = b.b - b.a;
        const float len = std::sqrt(dot(d, d));
        if (len < 0.1f) continue;
        const V3 f = d * (1.f / len);
        V3 s1 = normalize(cross(f, V3{0, 1, 0}));
        if (dot(s1, s1) < 0.5f) s1 = V3{1, 0, 0};
        const V3 s2 = cross(f, s1);
        uint32_t r = b.seed ^ uint32_t(clockT * 25.0) * 2654435761u;
        auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return float(r & 0xFFFF) / 65535.f - 0.5f; };
        const int N = std::max(3, int(len / 1.2f));
        V3 prev = b.a;
        for (int i = 1; i <= N; ++i) {
            const float t = float(i) / float(N);
            V3 p = b.a + d * t;
            if (i < N) p = p + s1 * (rnd() * 0.7f) + s2 * (rnd() * 0.7f);
            const V3 seg = p - prev;
            const float sl = std::sqrt(dot(seg, seg));
            const int n = std::max(1, int(sl / 0.12f));
            for (int k = 0; k < n; ++k) { const V3 q = prev + seg * (float(k) / float(n)); addGlowCube(V, q.x, q.y, q.z, 0.045f, kindTile(2), 1.f, 1.f); }
            prev = p;
        }
    }
}

void Game::shootSlingshot() {
    if (clockT - lastShotT < 1.0) return;  // eine Sekunde Pause zwischen zwei Schüssen
    if (!takePebble()) { sfx.playFx(FX_CLICK, 0.25f); return; }
    lastShotT = clockT;
    const V3 d = forward();
    Pebble pb;
    pb.x = pos.x + d.x * 0.4f; pb.y = pos.y + EYE_H - 0.1f + d.y * 0.4f; pb.z = pos.z + d.z * 0.4f;
    const float sp = 26.f;  // Blöcke/s
    pb.vx = d.x * sp; pb.vy = d.y * sp; pb.vz = d.z * sp; pb.life = 3.f;
    pebbles.push_back(pb);
    sfx.playFx(FX_CLICK, 0.7f);
    swingPh = 0.f;
    needsSave = true;
}

void Game::updatePebbles(float dt) {
    for (size_t i = 0; i < pebbles.size();) {
        Pebble& p = pebbles[i];
        bool gone = false;
        p.life -= dt;
        const int sub = 4;
        for (int s = 0; s < sub && !gone; ++s) {
            const float h = dt / sub;
            p.vy -= 7.f * h;  // fällt leicht, je weiter er fliegt
            const float len = std::sqrt(p.vx * p.vx + p.vy * p.vy + p.vz * p.vz) * h;
            if (len < 1e-5f) continue;
            const float dx = p.vx * h / len, dy = p.vy * h / len, dz = p.vz * h / len;
            // Tier getroffen? (näher als ein Block auf dem Weg)
            const RayHit rh = world.raycast(p.x, p.y, p.z, dx, dy, dz, len);
            float blockT = rh.hit ? 0.f : 1e9f;
            if (rh.hit) { const float bx = rh.x + 0.5f - p.x, by = rh.y + 0.5f - p.y, bz = rh.z + 0.5f - p.z; blockT = std::max(0.f, std::sqrt(bx * bx + by * by + bz * bz) - 0.5f); }
            int best = -1;
            float bt = len;
            for (size_t k = 0; k < mobs.size(); ++k) {
                const float t = mobRayHit(mobs[k], p.x, p.y, p.z, dx, dy, dz, len);
                if (t >= 0.f && t < bt && t <= blockT) { bt = t; best = int(k); }
            }
            if (best >= 0) {
                hitMob(size_t(best), 4.f, V3{dx, 0.f, dz}, false);  // 2 HP
                gone = true;
            } else if (rh.hit) {
                spawnBreakParticles(rh.x, rh.y, rh.z, COBBLE, 2);
                sfx.play(SM_STONE, SK_HIT, 0.35f);
                gone = true;
            } else { p.x += p.vx * h; p.y += p.vy * h; p.z += p.vz * h; }
        }
        if (gone || p.life <= 0.f || p.y < -10.f) { pebbles[i] = pebbles.back(); pebbles.pop_back(); continue; }
        ++i;
    }
}

void Game::moveBalloon(float dt) {
    if (balloons[size_t(riding)].isRaft()) { moveRaft(dt); return; }  // ab 1.74
    Balloon& b = balloons[size_t(riding)];
    auto solidF = [&](int x, int y, int z) { return balloonSolid(x, y, z); };
    auto liquidF = [&](int x, int y, int z) { return isLiquid(world.get(x, y, z)); };
    for (int k = 0; k < 12 && balloonBlocked(liquidF, b.x, b.y, b.z) && b.y + BAL_TOP < float(CY) - 0.1f; ++k)
        b.y = std::floor(b.y) + 1.f;  // steckt (z. B. aus älteren Spielständen) im Wasser: auf die Oberfläche heben
    const float fwd = -moveY, str = moveX;
    const float vx = (std::sin(yaw) * fwd + std::cos(yaw) * str) * BAL_HSPEED;
    const float vz = (-std::cos(yaw) * fwd + std::sin(yaw) * str) * BAL_HSPEED;
    const float vyB = balVert * BAL_VSPEED;
    const int steps = std::max(1, int(std::ceil(dt / 0.02f)));
    const float h = dt / float(steps);
    const float bx0 = b.x, bz0 = b.z;
    for (int k = 0; k < steps; ++k) {
        if (vx != 0.f && !balloonBlocked(solidF, b.x + vx * h, b.y, b.z)) b.x += vx * h;
        if (vz != 0.f && !balloonBlocked(solidF, b.x, b.y, b.z + vz * h)) b.z += vz * h;
        const float ny = std::min(float(CY) - BAL_TOP - 0.05f, std::max(0.5f, b.y + vyB * h));
        if (vyB != 0.f && !balloonBlocked(solidF, b.x, ny, b.z)) b.y = ny;
    }
    stats.ballooned += std::hypot(b.x - bx0, b.z - bz0);  // ab 1.66: Statistik (waagerecht geflogene Strecke)
    pos = {b.x, b.y + BAL_FLOOR, b.z};
    vy = 0.f; onGround = true; fallPeak = pos.y;
    bobAmp += (0.f - bobAmp) * std::min(1.f, dt * 8.f);
    if (vx != 0.f || vz != 0.f || vyB != 0.f) needsSave = true;
}

// Ballon im Blick (ganzer Ballon, im Korb sitzend nur der eigene Korb); Entfernung oder -1
int Game::balloonAtRay(const V3& e, const V3& d, float maxD, float& t) const {
    int best = -1;
    t = maxD;
    for (size_t i = 0; i < balloons.size(); ++i) {
        const float h = balloons[i].isRaft() ? raftRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD, int(i) != riding)  // ab 1.74 Floß (darauf: nur das Deck)
                      : int(i) == riding ? basketRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD)
                                         : balloonRayHit(balloons[i], e.x, e.y, e.z, d.x, d.y, d.z, maxD);
        if (h >= 0.f && h < t) { t = h; best = int(i); }
    }
    return best;
}

float Game::blockRayDist(const V3& e, const RayHit& h) const {
    if (!h.hit) return 1e9f;
    const float bx = h.x + 0.5f - e.x, by = h.y + 0.5f - e.y, bz = h.z + 0.5f - e.z;
    return std::sqrt(bx * bx + by * by + bz * bz) - 0.5f;
}

void Game::mountBalloon(int i) {
    if (seated) standUp();
    riding = i;
    const Balloon& b = balloons[size_t(i)];
    pos = b.isRaft() ? raftDeckPos(b) : V3{b.x, b.y + BAL_FLOOR, b.z};
    vy = 0.f; fallPeak = pos.y;
    sfx.play(SM_WOOD, SK_PLACE, 0.7f);
    if (b.isRaft()) sfx.play(SM_WATER, SK_LAND, 0.35f);
    needsSave = true;
}

void Game::dismountBalloon() {
    if (riding < 0) return;
    const Balloon& b = balloons[size_t(riding)];
    riding = -1;
    if (b.isRaft()) { dismountRaft(b); return; }  // ab 1.74
    // neben den Korb stellen (die Seite, in die man schaut, zuerst); kein Platz: oben auf den Rand
    const V3 f = forward();
    const float a0 = std::atan2(f.z, f.x);
    for (int k = 0; k < 8; ++k) {
        const float a = a0 + float(k) * 0.785398f, r = BAL_BASKET + BODY_R + 0.15f;
        const float x = b.x + std::cos(a) * r, z = b.z + std::sin(a) * r;
        for (float dy : {0.f, 1.f, -1.f}) {
            const float y = b.y + dy;
            if (!collides(x, y, z)) { pos = {x, y, z}; vy = 0.f; fallPeak = pos.y; sfx.play(SM_WOOD, SK_PLACE, 0.6f); needsSave = true; return; }
        }
    }
    pos = {b.x, b.y + BAL_RIM + 0.01f, b.z};
    vy = 0.f; fallPeak = pos.y;
    needsSave = true;
}

bool Game::placeBalloon(const RayHit& h) {  // Ballon in die angetippte Zelle setzen, wenn ringsum genug Platz ist
    if (!h.hit) return false;
    const int bx = h.x + h.nx, by = h.y + h.ny, bz = h.z + h.nz;
    Balloon b;
    b.x = bx + 0.5f; b.y = float(by); b.z = bz + 0.5f;
    auto solidF = [&](int x, int y, int z) { return balloonSolid(x, y, z) || isLiquid(world.get(x, y, z)); };
    if (b.y + BAL_TOP > float(CY) || balloonBlocked(solidF, b.x, b.y, b.z)) { sfx.playFx(FX_CLICK, 0.25f); return true; }  // zu eng
    for (const Balloon& o : balloons)
        if (std::fabs(o.x - b.x) < 2.f * BAL_ENV_R && std::fabs(o.z - b.z) < 2.f * BAL_ENV_R && std::fabs(o.y - b.y) < BAL_TOP) { sfx.playFx(FX_CLICK, 0.25f); return true; }
    balloons.push_back(b);
    inv.consume(selected);
    ++stats.placed; ++stats.placedBy[BALLOON];
    sfx.play(SM_WOOD, SK_PLACE, 0.9f);
    swingPh = 0.f;
    needsSave = true;
    return true;
}

void Game::breakBalloon(int i) {  // abgebaut: zurück ins Inventar (voll: fällt als Gegenstand heraus)
    const Balloon b = balloons[size_t(i)];
    balloons.erase(balloons.begin() + i);
    if (riding == i) riding = -1; else if (riding > i) --riding;
    const Stack item{BALLOON, 1, b.isRaft() ? raftDmg(b.wood) : uint16_t(0)};  // ab 1.74 Floß mit Holzart
    if (!inv.addStack(item)) spawnDropStack(item, b.x, b.y + 0.5f, b.z);
    ++stats.mined;
    sfx.play(SM_WOOD, SK_BREAK, 0.9f);
    needsSave = true;
}

V3 Game::raftDeckPos(const Balloon& b) const {  // Platz des Spielers: ab 1.75 vorn am Bug, vor dem Mast (das Segel verdeckte sonst die Sicht nach vorn)
    float wx, wz;
    raftPoint(b, 0.f, -0.52f, wx, wz);
    return {wx, b.y + RAFT_DECK + raftBob(b), wz};
}

// Wasseroberfläche (Quelle 0,9 hoch) in der Spalte bei (x, z) nahe der Höhe y; -1 = kein Wasser
float Game::waterTopAt(float x, float y, float z) const {
    const int ix = (int)std::floor(x), iz = (int)std::floor(z), iy = (int)std::floor(y);
    for (int yy = iy + 1; yy >= iy - 2; --yy) {
        if (yy < 0 || yy + 1 >= CY) continue;
        if (raftLiquid(world.get(ix, yy, iz)) && !raftLiquid(world.get(ix, yy + 1, iz))) return float(yy) + 0.9f;
    }
    return -1.f;
}

// Passt das Floß (lokale Ecken und Mitte) mit Ausrichtung yaw bei (x, z) auf das Wasser der Ebene wy (Zelle mit der Oberfläche)?
bool Game::raftWaterOk(float x, float z, float yaw, int wy) const {
    Balloon t; t.x = x; t.z = z; t.yaw = yaw;
    static const float P[9][2] = {{0, 0}, {-0.62f, -0.88f}, {0.62f, -0.88f}, {-0.62f, 0.88f}, {0.62f, 0.88f}, {0, -0.92f}, {0, 0.92f}, {-0.68f, 0}, {0.68f, 0}};
    for (const auto& p : P) {
        float wx, wz;
        raftPoint(t, p[0], p[1], wx, wz);
        const int ix = (int)std::floor(wx), iz = (int)std::floor(wz);
        if (!raftLiquid(world.get(ix, wy, iz))) return false;                  // Land oder Ufer
        if (solid(ix, wy + 1, iz) || solid(ix, wy + 2, iz)) return false;   // Brücke, Steg, Felsen über dem Wasser
    }
    return true;
}

void Game::moveRaft(float dt) {
    Balloon& b = balloons[size_t(riding)];
    const float fwd = -moveY, str = moveX;
    const float tvx = (std::sin(yaw) * fwd + std::cos(yaw) * str) * RAFT_SPEED;
    const float tvz = (-std::cos(yaw) * fwd + std::sin(yaw) * str) * RAFT_SPEED;
    // träge: beschleunigt und gleitet aus wie ein Floß
    const float k = std::min(1.f, dt * ((tvx != 0.f || tvz != 0.f) ? 1.8f : 0.9f));
    float vx = b.vx + (tvx - b.vx) * k, vz = b.vz + (tvz - b.vz) * k;
    const int wy = (int)std::floor(b.y + RAFT_SINK - 0.05f);
    const float x0 = b.x, z0 = b.z;
    const int steps = std::max(1, int(std::ceil(dt / 0.02f)));
    const float h = dt / float(steps);
    for (int s2 = 0; s2 < steps; ++s2) {
        if (vx != 0.f) { if (raftWaterOk(b.x + vx * h, b.z, b.yaw, wy)) b.x += vx * h; else vx = 0.f; }
        if (vz != 0.f) { if (raftWaterOk(b.x, b.z + vz * h, b.yaw, wy)) b.z += vz * h; else vz = 0.f; }
    }
    b.vx = vx; b.vz = vz;
    b.speed = std::hypot(vx, vz);
    if (b.speed > 0.4f) {  // Bug dreht sich langsam in die Fahrtrichtung (wenn es dabei passt)
        const float want = std::atan2(vx, -vz);
        float dyaw = want - b.yaw;
        while (dyaw > 3.14159265f) dyaw -= 6.2831853f;
        while (dyaw < -3.14159265f) dyaw += 6.2831853f;
        const float turn = std::max(-dt * 1.6f, std::min(dt * 1.6f, dyaw));
        if (std::fabs(turn) > 1e-4f && raftWaterOk(b.x, b.z, b.yaw + turn, wy)) b.yaw += turn;
    }
    const float top = waterTopAt(b.x, b.y + RAFT_SINK, b.z);
    if (top > 0.f) b.y += (top - RAFT_SINK - b.y) * std::min(1.f, dt * 5.f);
    const float moved = std::hypot(b.x - x0, b.z - z0);
    stats.rafted += moved;
    if (world.get((int)std::floor(b.x), (int)std::floor(b.y + RAFT_SINK - 0.05f), (int)std::floor(b.z)) == SUD) achAdd(ach::TOXIC_CRUISE, moved);  // ab 2.33
    // Geräusche: Plätschern am Bug, je schneller desto öfter; ab und zu knarrt das Holz
    b.splashT -= dt;
    if (b.speed > 0.35f && b.splashT <= 0.f) {
        const float f = std::min(1.f, b.speed / RAFT_SPEED);
        sfx.mixer.play(sfx.bank.raftLap[int(frand() * 3.99f)], (0.22f + 0.22f * f) * sfx.cat[SoundSystem::SC_AMBIENT], 0.94f + 0.12f * frand());  // ab 1.75 weiches Plätschern
        if (frand() < 0.18f) sfx.play(SM_WOOD, SK_STEP, 0.18f);
        b.splashT = 0.62f - 0.30f * f;
        if (frand() < 0.5f) { float sx, sz; raftPoint(b, (frand() - 0.5f) * 1.2f, -RAFT_HL - 0.05f, sx, sz); splash(sx, b.y + RAFT_SINK, sz, 2); }
    }
    pos = raftDeckPos(b);
    vy = 0.f; onGround = true; fallPeak = pos.y;
    bobAmp += (0.f - bobAmp) * std::min(1.f, dt * 8.f);
    if (moved > 0.f) needsSave = true;
}

void Game::dismountRaft(const Balloon& b) {
    // erst ans Ufer (fester Boden unter den Füßen, die Seite in Blickrichtung zuerst), sonst neben das Floß ins Wasser
    const V3 f = forward();
    const float a0 = std::atan2(f.z, f.x);
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < 16; ++k) {
            const float a = a0 + float(k) * 0.3926991f;
            for (float r : {RAFT_HL + BODY_R + 0.25f, RAFT_HL + BODY_R + 1.1f}) {
                const float x = b.x + std::cos(a) * r, z = b.z + std::sin(a) * r;
                for (float dy : {0.f, 1.f, -1.f}) {
                    const float y = std::floor(b.y + RAFT_DECK + 0.5f) + dy;
                    if (collides(x, y, z)) continue;
                    const bool ground = solid((int)std::floor(x), (int)std::floor(y) - 1, (int)std::floor(z));
                    if (pass == 0 && !ground) continue;
                    pos = {x, y, z}; vy = 0.f; fallPeak = pos.y;
                    sfx.play(pass == 0 ? SM_WOOD : SM_WATER, pass == 0 ? SK_PLACE : SK_LAND, 0.6f);
                    needsSave = true;
                    return;
                }
            }
        }
    pos = raftDeckPos(b); pos.y += 0.05f;  // nirgends Platz: auf dem Deck bleiben (ausgestiegen)
    vy = 0.f; fallPeak = pos.y;
    needsSave = true;
}

// Floß setzen: auf die erste Wasseroberfläche im Blick (bis 6 Blöcke), quer zum Blick ausgerichtet wie der Spieler
bool Game::placeRaft(const V3& e, const V3& d) {
    int wx = 0, wy = -1, wz = 0;
    for (float t = 0.f; t < 6.f; t += 0.05f) {
        const int x = (int)std::floor(e.x + d.x * t), y = (int)std::floor(e.y + d.y * t), z = (int)std::floor(e.z + d.z * t);
        if (y < 0 || y + 1 >= CY) break;
        const uint8_t bl = world.get(x, y, z);
        if (raftLiquid(bl)) { int top = y; while (top + 1 < CY && raftLiquid(world.get(x, top + 1, z))) ++top; wx = x; wy = top; wz = z; break; }
        if (solid(x, y, z)) break;
    }
    if (wy < 0) { sfx.playFx(FX_CLICK, 0.25f); return false; }
    Balloon b;
    b.kind = 1; b.wood = uint8_t(raftWood(inv.slots[selected].dmg));
    b.x = wx + 0.5f; b.z = wz + 0.5f; b.y = float(wy) + 0.9f - RAFT_SINK;
    b.yaw = std::round(yaw / 1.5707963f) * 1.5707963f;  // gerade zum Blick (in Vierteldrehungen)
    bool ok = raftWaterOk(b.x, b.z, b.yaw, wy);
    if (!ok) { b.yaw += 1.5707963f; ok = raftWaterOk(b.x, b.z, b.yaw, wy); }  // quer passt es vielleicht
    for (const Balloon& o : balloons) if (o.isRaft() && std::hypot(o.x - b.x, o.z - b.z) < 2.0f && std::fabs(o.y - b.y) < 1.f) ok = false;
    if (!ok) { sfx.playFx(FX_CLICK, 0.25f); return true; }  // zu eng oder kein offenes Wasser
    balloons.push_back(b);
    inv.consume(selected);
    ++stats.placed; ++stats.placedBy[BALLOON];
    sfx.play(SM_WATER, SK_LAND, 0.7f);
    sfx.play(SM_WOOD, SK_PLACE, 0.6f);
    splash(b.x, b.y + RAFT_SINK, b.z, 8);
    swingPh = 0.f;
    needsSave = true;
    return true;
}
