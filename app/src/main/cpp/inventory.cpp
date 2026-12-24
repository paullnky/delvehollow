// Inventar: Gegenstände, Truhen, Rucksack, Essen, Rezepte und Handwerk.
// Was es gibt, steht in inventory.h.
#include "game.h"

// ab 1.80 Schnellstapeln: alles aus Inventar (ohne Hotbar) und Rucksack, was es in der Truhe schon gibt (gleiche Sorte),
// kommt hinein: erst auf die passenden Stapel, dann auf freie Plätze. Ergebnis: Anzahl verschobener Stücke
int Game::quickStack() {
    if (screenMode != 3) return 0;
    Stack* cs = openChest().slots;
    std::vector<std::pair<uint8_t, uint16_t>> kinds;
    for (int j = 0; j < CHEST_SLOTS; ++j) if (!cs[j].empty()) kinds.push_back({cs[j].type, cs[j].dmg});
    int moved = 0;
    auto from = [&](Stack* sl, int n) {
        for (int i = 0; i < n; ++i) {
            Stack& st = sl[i];
            if (st.empty() || std::find(kinds.begin(), kinds.end(), std::make_pair(st.type, st.dmg)) == kinds.end()) continue;
            if (sl >= inv.slots && sl < inv.slots + INV_SLOTS && inv.fav[(sl - inv.slots) + i]) continue;  // ab 1.95 Favoriten bleiben
            const int before = st.count;
            Inventory::moveAll(&st, 1, cs, CHEST_SLOTS);
            moved += before - (st.empty() ? 0 : int(st.count));
        }
    };
    from(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N);
    if (inv.hasBag()) from(inv.bag, Inventory::BAG_SLOTS);
    if (moved) needsSave = true;
    return moved;
}

void Game::sortRange(Stack* sl, int n, const bool* keep) {
    std::vector<Stack> items;
    for (int i = 0; i < n; ++i) if (!sl[i].empty() && !(keep && keep[i])) items.push_back(sl[i]);
    std::vector<Stack> merged;
    for (const Stack& st : items) {
        int left = st.count;
        if (stackMax(st.type, st.dmg) > 1)
            for (Stack& m : merged) {
                if (left == 0) break;
                if (m.type != st.type || m.dmg != st.dmg || m.count >= stackMax(m.type, m.dmg)) continue;
                const int k = std::min(left, stackMax(m.type, m.dmg) - int(m.count));
                m.count = uint8_t(m.count + k); left -= k;
            }
        if (left > 0) { Stack r = st; r.count = uint8_t(left); merged.push_back(r); }
    }
    std::stable_sort(merged.begin(), merged.end(), [](const Stack& a, const Stack& b) {
        const bool va = a.type == PLASTIC || a.type == FURNITURE || a.type == WOOD_DOOR || a.type == BALLOON;  // ab 1.75 Sorten nach dmg
        const bool vb = b.type == PLASTIC || b.type == FURNITURE || b.type == WOOD_DOOR || b.type == BALLOON;
        const int ka = bookSortKey(a.type, va ? a.dmg : 0), kb = bookSortKey(b.type, vb ? b.dmg : 0);
        if (ka != kb) return ka < kb;
        if (a.type != b.type) return a.type < b.type;
        return a.count > b.count;
    });
    size_t k = 0;
    for (int i = 0; i < n; ++i) { if (keep && keep[i] && !sl[i].empty()) continue; sl[i] = k < merged.size() ? merged[k++] : Stack(); }
    needsSave = true;
}

bool Game::toggleFav(Stack* p) {
    const int i = invIndex(p);
    if (i < 0 || p->empty()) return false;
    inv.fav[i] = !inv.fav[i];
    needsSave = true;
    return true;
}

// Stapel aus der Hand auf einen Platz legen (wie inv.tapStack) und den Stern mitnehmen bzw. tauschen
void Game::placeHeld(Stack& target) {
    const int ti = invIndex(&target);
    const bool tf = ti >= 0 && inv.fav[ti];
    const Stack before = target, held0 = inv.held;
    inv.tapStack(target);
    const bool swapped = !before.empty() && !inv.held.empty() && inv.held.type == before.type && inv.held.dmg == before.dmg && inv.held.count == before.count &&
                         target.type == held0.type && target.dmg == held0.dmg;
    if (ti >= 0) {
        if (swapped) { inv.fav[ti] = heldFav; heldFav = tf; }
        else inv.fav[ti] = !target.empty() && (tf || heldFav);
    } else if (swapped) heldFav = false;
    if (inv.held.empty()) heldFav = false;
}

void Game::toggleFav(const Recipe& r) {
    auto it = std::find(bookFavs.begin(), bookFavs.end(), favKey(r));
    if (it != bookFavs.end()) bookFavs.erase(it); else bookFavs.push_back(favKey(r));
    saveOptions();
}

void Game::startEat() {
    const Stack& s = inv.slots[selected];
    if (eatT >= 0.f || !(edible(s) || isBandage(s))) return;
    if (!eatUseful(s)) { sfx.playFx(FX_CLICK, 0.25f); return; }
    eatT = 0.f; eatSlot = selected; eatStack = s; eatChews = 0; eatCrumbT = 0.f;
}

void Game::updateEating(float dt) {
    if (eatT < 0.f) return;
    const Stack& s = inv.slots[selected];
    if (selected != eatSlot || s.empty() || s.type != eatStack.type || s.dmg != eatStack.dmg || invOpen || dead || riding >= 0 || seated) { eatT = -1.f; return; }
    eatT += dt;
    if (isBandage(eatStack)) {  // ab 1.87 Verband: bei jeder Windung ein leises Rascheln, keine Krümel
        static const float WRAP[4] = {0.25f, 0.85f, 1.45f, 2.05f};
        while (eatChews < 4 && eatT >= WRAP[eatChews]) { sfx.play(SM_LEAVES, SK_STEP, 0.30f); ++eatChews; }
    } else {
        static const float CHEW[3] = {0.10f, 0.50f, 0.90f};
        while (eatChews < 3 && eatT >= CHEW[eatChews]) { sfx.playRec(REC_EAT, 0.50f + 0.08f * frand()); ++eatChews; }
        eatCrumbT -= dt;
        if (eatCrumbT <= 0.f && eatT > 0.08f) { spawnEatCrumbs(3); eatCrumbT = 0.14f; }
    }
    if (eatT >= eatDur()) { eatT = -1.f; finishEat(); }
}

void Game::spawnEatCrumbs(int count) {  // Krümel aus dem Bild des Essens, vor dem Mund
    if (lowPerf) count = 1;
    const float invN = 1.f / ATLAS_N;
    const V3 f = forward();
    const V3 m{pos.x + f.x * 0.32f, pos.y + EYE_H - 0.22f, pos.z + f.z * 0.32f};
    float lt, tl, bl;
    approxLight(m.x, m.y, m.z, lt, tl, bl);
    const int tile = iconTile(eatStack.type, eatStack.dmg);
    for (int i = 0; i < count; ++i) {
        Particle q;
        q.p = {m.x + (frand() - 0.5f) * 0.12f, m.y + (frand() - 0.5f) * 0.06f, m.z + (frand() - 0.5f) * 0.12f};
        q.v = {f.x * 0.8f + (frand() - 0.5f) * 1.2f, 0.6f + frand() * 1.0f, f.z * 0.8f + (frand() - 0.5f) * 1.2f};
        q.life = 0.35f + 0.25f * frand();
        q.size = 0.025f + 0.02f * frand();
        const int rx = 1 + int(frand() * 1.99f), ry = 1 + int(frand() * 1.99f);  // aus der Mitte des Bilds (dort ist es nicht durchsichtig)
        q.u0 = ((tile % ATLAS_N) + rx * 0.25f + 0.005f) * invN;
        q.v0 = ((tile / ATLAS_N) + ry * 0.25f + 0.005f) * invN;
        q.lt = lt; q.tl = std::max(tl, bl);
        particles.push_back(q);
    }
    if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
}

void Game::finishEat() {
    const Stack& s = inv.slots[selected];
    if (isBandage(s)) {  // ab 1.87 Chitinverband: alle fehlenden Lebenspunkte, zählt nicht als Mahlzeit
        hp = std::min(MAX_HP, hp + float(foodHeal(CHITIN_BANDAGE)) * HP_SCALE);
        inv.consume(selected);
        sfx.playFx(FX_POP, 0.6f);
        needsSave = true;
        return;
    }
    if (isX(s, XI_MUSHROOM)) {  // ab 1.75 Leuchtpilz: 4 Minuten Nachtsicht und 10 HP
        nightVisionT = NIGHT_VISION_S;
        hp = std::min(MAX_HP, hp + 1.f * HP_SCALE);
    } else if (vegKind(s) >= 0) {  // ab 1.78 Gemüse: 10 HP
        hp = std::min(MAX_HP, hp + VEG_HEAL);
    } else if (isX(s, XI_SOUP)) {  // ab 1.78 Gemüsesuppe: 100 HP, einen Tag lang 15 % stärker und schneller
        hp = std::min(MAX_HP, hp + SOUP_HEAL);
        soupT = SOUP_TIME;
        achUnlock(ach::SOUP);  // ab 2.33
    } else {
        hp = std::min(MAX_HP, hp + float(foodHeal(s.type)) * HP_SCALE);  // ab 1.69 zehnfach
    }
    if (s.type == COOKED_MEAT || s.type == COOKED_FISH) achUnlock(ach::WARM_MEAL);  // ab 2.33
    ++stats.meals;
    inv.consume(selected);
    sfx.playFx(FX_POP, 0.45f);
    needsSave = true;
}

float Game::canTilt() const {  // 0 = aufrecht, 1 = ganz gekippt (Ausguss nach unten)
    if (waterT < 0.f) return 0.f;
    const float a = std::min(1.f, waterT / 0.22f), b = std::min(1.f, std::max(0.f, (WATER_TIME - waterT) / 0.25f));
    const float k = std::min(a, b);
    return k * k * (3.f - 2.f * k);
}

bool Game::soilOpen(int x, int y, int z) const {  // Erde mit freier Oberseite (Luft oder eine Beetpflanze darüber)
    if (world.get(x, y, z) != DIRT) return false;
    const uint8_t a = world.get(x, y + 1, z);
    return a == AIR || a == VEG_B || a == COTTON_SPROUT || a == COTTON_LOWER || a == WILD_GRASS;
}

// Mitte des Gießfelds aus dem anvisierten Block: auf ein Beet zielt man meist auf die Pflanze, die Erde liegt darunter
bool Game::waterTarget(int& cx, int& cy, int& cz) const {
    const V3 e{pos.x, pos.y + EYE_H, pos.z}, d = forward();
    const RayHit h = world.raycast(e.x, e.y, e.z, d.x, d.y, d.z, 6.f);
    if (!h.hit) return false;
    cx = h.x; cz = h.z;
    cy = h.y;
    for (int k = 0; k < 2; ++k) {  // durch die Pflanze hindurch auf die Erde darunter
        const uint8_t b = world.get(h.x, cy, h.z);
        if (b == VEG_B || b == COTTON_SPROUT || b == COTTON_LOWER || b == COTTON_UPPER || b == WILD_GRASS || isCrossPlant(b)) --cy; else break;
    }
    return true;
}

// Gießt das Feld 3 x 3 um (cx, cy, cz): je Spalte die oberste freie Erde von cy + 1 bis cy - 1. Ergebnis: nass gemachte Blöcke
int Game::waterArea(int cx, int cy, int cz, std::vector<std::array<int, 3>>* hit) {
    int n = 0;
    for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz)
            for (int y = cy + 1; y >= cy - 1; --y) {
                const int x = cx + dx, z = cz + dz;
                if (!soilOpen(x, y, z)) continue;
                if (!(world.getMeta(x, y, z) & DIRT_WET)) world.set(x, y, z, DIRT, DIRT_WET);
                if (hit) hit->push_back({x, y, z});
                ++n;
                break;
            }
    if (n) needsSave = true;
    return n;
}

void Game::startWatering() {
    if (waterT >= 0.f || !holdingCan()) return;
    waterT = 0.f; waterSlot = selected; waterDone = false;
    waterHasTarget = waterTarget(waterX, waterY, waterZ);
    sfx.play(SM_WATER, SK_STEP, 0.45f);
}

V3 Game::spoutPos() const {  // Ausguss der Kanne in der Welt (Ich-Sicht: links unten vor der Kamera; sonst an der rechten Hand)
    const V3 f = forward();
    const float rl = std::sqrt(f.x * f.x + f.z * f.z) + 1e-5f;
    const V3 r{-f.z / rl, 0.f, f.x / rl};
    const V3 u{r.y * f.z - r.z * f.y, r.z * f.x - r.x * f.z, r.x * f.y - r.y * f.x};
    if (thirdPersonOn()) { const float s = std::sin(yaw), c = std::cos(yaw); return {pos.x + s * 0.55f + c * 0.2f, pos.y + 1.05f, pos.z - c * 0.55f + s * 0.2f}; }
    // Ich-Sicht: die Spitze des Ausgusses so, wie die Kanne gerade in der Hand gezeichnet wird (Kamerakoordinaten -> Welt)
    static std::vector<Vertex> tip(1), out;
    tip[0] = Vertex{0.06f, 0.76f, 0.f, 0.f, 0.f, 1.f, 0.f, 1.f};
    out.clear();
    firstPersonCan(tip, canTilt(), 1.f, 0.f, float(W) / float(std::max(1, H)), 1.f, out);
    const Vertex& c = out.back();
    const V3 e{pos.x, pos.y + EYE_H, pos.z};
    const V3 cr{std::cos(yaw), 0.f, std::sin(yaw)};
    const V3 cu{cr.y * f.z - cr.z * f.y, cr.z * f.x - cr.x * f.z, cr.x * f.y - cr.y * f.x};
    (void)r; (void)u;
    return {e.x + cr.x * c.x + cu.x * c.y - f.x * c.z, e.y + cr.y * c.x + cu.y * c.y - f.y * c.z, e.z + cr.z * c.x + cu.z * c.y - f.z * c.z};
}

void Game::spawnPour(int count) {  // Tropfen aus dem Ausguss, die auf dem Gießfeld (oder 2 Blöcke voraus) ankommen
    if (lowPerf) count = std::max(1, count / 2);
    const V3 s = spoutPos(), f = forward();
    V3 tgt = waterHasTarget ? V3{waterX + 0.5f, waterY + 1.02f, waterZ + 0.5f} : V3{pos.x + f.x * 2.f, pos.y + 0.1f, pos.z + f.z * 2.f};
    float lt, tl, bl;
    approxLight(s.x, s.y, s.z, lt, tl, bl);
    const float invN = 1.f / ATLAS_N;
    const int tile = TILE_WATER_FALL;
    for (int i = 0; i < count; ++i) {
        Particle q;
        q.p = {s.x + (frand() - 0.5f) * 0.05f, s.y, s.z + (frand() - 0.5f) * 0.05f};
        const V3 t{tgt.x + (frand() - 0.5f) * 2.6f, tgt.y, tgt.z + (frand() - 0.5f) * 2.6f};
        const float T = 0.32f + 0.12f * frand();
        q.grav = 16.f;
        q.v = {(t.x - q.p.x) / T, (t.y - q.p.y) / T + 0.5f * q.grav * T, (t.z - q.p.z) / T};
        q.life = T;
        q.size = 0.010f + 0.008f * frand();
        q.u0 = ((tile % ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
        q.v0 = ((tile / ATLAS_N) + int(frand() * 3.99f) * 0.25f + 0.005f) * invN;
        q.lt = lt; q.tl = std::max(tl, bl);
        particles.push_back(q);
    }
    if (particles.size() > 400) particles.erase(particles.begin(), particles.end() - 400);
}

void Game::updateWatering(float dt) {
    if (waterT < 0.f) return;
    if (selected != waterSlot || !holdingCan() || invOpen || dead || riding >= 0 || seated) { waterT = -1.f; return; }
    waterT += dt;
    if (waterT > 0.2f && waterT < WATER_TIME - 0.15f) spawnPour(3);
    if (!waterDone && waterT >= WATER_AT) {
        waterDone = true;
        if (waterHasTarget) {
            std::vector<std::array<int, 3>> hit;
            waterArea(waterX, waterY, waterZ, &hit);
            for (const auto& b : hit) splash(b[0] + 0.5f, b[1] + 1.02f, b[2] + 0.5f, 2);
            if (!hit.empty()) sfx.play(SM_WATER, SK_LAND, 0.35f);
        }
    }
    if (waterT >= WATER_TIME) waterT = -1.f;
}

int Game::recipeCat(const Recipe& rc) {
    const uint8_t t = rc.out;
    ToolInfo ti; SwordInfo si; ArmorInfo ai;
    if (toolInfo(t, ti) || swordInfo(t, si) || armorInfo(t, ai) || t == FISHING_ROD || t == SLINGSHOT || isWand(t)) return 1;
    if (t == BACKPACK || isAccessory(Stack{t, 1, rc.outDmg})) return 1;  // ab 1.98 Ketten, Accessoires und Rucksack unter AUSRÜSTUNG
    if (t == FURNITURE) return 3;
    if (t == PLASTIC) return plasticForm(rc.outDmg) == PF_GRANULATE ? 4 : 2;
    if (isBlockType(t) || t == STONE_BRICKS_ITEM || t == SNOW_BRICKS_ITEM || t == POLYMERIZER_ITEM || t == WOOD_DOOR || (t == XITEM && xitemBlock(rc.outDmg) != AIR)) return 2;
    return 4;
}

// ab 1.73: Kunststoff-Rezepte einer Farbe zeigt die Liste "alle" nur, wenn man Kunststoff dieser Farbe hat (weiß immer)
bool Game::ownsGranulate() const {
    for (const Stack& q : inv.slots) if (!q.empty() && q.type == PLASTIC && plasticForm(q.dmg) == PF_GRANULATE) return true;
    for (const Stack* q : inv.ext) if (q && !q->empty() && q->type == PLASTIC && plasticForm(q->dmg) == PF_GRANULATE) return true;
    return false;
}

bool Game::ownsPlasticColor(int c) const {
    for (const Stack& q : inv.slots) if (!q.empty() && q.type == PLASTIC && plasticColor(q.dmg) == c) return true;
    for (const Stack* q : inv.ext) if (q && !q->empty() && q->type == PLASTIC && plasticColor(q->dmg) == c) return true;
    return false;
}

bool Game::recipeKnown(const Recipe& r) const {
    if (recipesAll || godCraft) return true;
    for (const Ing& i : r.ing) { const int k = ingKey(i.t, i.d); if (k >= 0 && k < int(knownIng.size()) && knownIng[size_t(k)]) return true; }
    return false;
}

// neue Zutaten im Inventar eintragen; liefert die Zahl der dadurch neu sichtbaren Rezepte (je Ergebnis einmal) und zeigt den Hinweis
int Game::scanRecipeUnlocks() {
    if (recipesAll || godCraft) return 0;
    std::vector<int> fresh;
    auto mark = [&](int k) {
        if (k < 0 || k >= int(knownIng.size()) || knownIng[size_t(k)]) return;
        knownIng[size_t(k)] = 1; fresh.push_back(k);
    };
    auto see = [&](const Stack& s) {
        if (s.empty()) return;
        mark(ingKey(s.type, s.dmg));
        // ab 1.96: jede Bretter- bzw. Stammart schaltet auch die allgemeinen Holzrezepte frei (Werkbank, Truhe, Stöcke, Werkzeuge
        // usw. verlangen "Bretter" und nehmen beim Herstellen jede Holzart); vorher ging das nur mit Eichenholz
        if (isPlanks(s.type)) mark(ingKey(PLANKS, 0));
        if (isLog(s.type)) mark(ingKey(WOOD, 0));
    };
    for (const Stack& s : inv.slots) see(s);
    for (const Stack& s : inv.bag) see(s);
    for (const Stack& s : inv.armor) see(s);
    see(inv.offhand); see(inv.held); see(inv.backpack);
    for (const auto& a : inv.acc) see(a);  // ab 1.95
    if (fresh.empty()) return 0;
    needsSave = true;
    std::vector<std::pair<uint8_t, uint16_t>> outs;
    for (const Recipe& r : recipes()) {
        bool hasFresh = false, hadOld = false;
        for (const Ing& i : r.ing) {
            const int k = ingKey(i.t, i.d);
            if (std::find(fresh.begin(), fresh.end(), k) != fresh.end()) hasFresh = true;
            else if (k >= 0 && k < int(knownIng.size()) && knownIng[size_t(k)]) hadOld = true;
        }
        if (!hasFresh || hadOld) continue;
        const std::pair<uint8_t, uint16_t> o{r.out, r.outDmg};
        if (std::find(outs.begin(), outs.end(), o) == outs.end()) outs.push_back(o);
    }
    return int(outs.size());  // ab 1.96 ohne Hinweis auf dem Bildschirm (entfernt)
}

void Game::serializeRecipeKnowledge(std::vector<uint8_t>& d) const {
    d.push_back(uint8_t(recipesAll ? 1 : 0));
    std::vector<uint16_t> ks;
    for (size_t k = 0; k < knownIng.size(); ++k) if (knownIng[k]) ks.push_back(uint16_t(k));
    putU32(d, uint32_t(ks.size()));
    for (uint16_t k : ks) { d.push_back(uint8_t(k & 255)); d.push_back(uint8_t(k >> 8)); }
}

void Game::deserializeRecipeKnowledge(const uint8_t*& p, const uint8_t* e) {
    if (p >= e) return;
    const bool all = *p++ != 0;
    uint32_t n;
    if (!getU32(p, e, n) || n > 1024 || uint32_t(e - p) < n * 2) return;
    resetRecipeKnowledge(all);
    for (uint32_t i = 0; i < n; ++i) { const int k = p[0] | (p[1] << 8); p += 2; if (k < int(knownIng.size())) knownIng[size_t(k)] = 1; }
}

bool Game::bookCraft(const Recipe& rc, int sets) {
    if (!godCraft) { const bool ok = inv.craftDirect(rc, sets); if (ok) { stats.crafted += int(rc.n) * sets; achCrafted(rc); } return ok; }  // ab 1.74 zählt die Statistik wieder
    const Stack st{rc.out, uint8_t(rc.n * sets), rc.outDmg};
    if (!inv.canFit(st)) return false;  // Inventar voll
    inv.addStack(st);
    return true;
}

int Game::craftableCount() const {
    int n = 0;
    for (const Recipe& rc : bookRecipes()) if (bookCan(rc)) ++n;
    return n;
}

void Game::setBookSearch(const std::string& s) {
    std::string t = s;
    while (!t.empty() && t.back() == ' ') t.pop_back();
    if (t != bookSearch) { bookSearch = t; bookPage = 0; bookSel = -1; }
}

bool Game::bookSearchHit(const Recipe& r) const {
    if (bookSearch.empty()) return true;
    const char* de = stackName(Stack{r.out, 1, r.outDmg});
    const std::string q = upperAscii(bookSearch);
    return upperAscii(de).find(q) != std::string::npos || upperAscii(lang::trTo(de, lang::EN)).find(q) != std::string::npos;
}

uint64_t Game::bookListKey() const {
    uint64_t h = 1469598103934665603ULL;
    auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ULL; };
    for (char c : bookSearch) mix(uint8_t(c));
    mix(0xFF); mix(uint64_t(bookCat)); mix(bookOnlyCraftable); mix(godCraft); mix(recipesAll); mix(uint64_t(inv.anvilStation)); mix(inv.atTable);
    for (size_t i = 0; i < knownIng.size(); ++i) if (knownIng[i]) mix(i);
    mix(0xFE);
    for (const auto& f : bookFavs) mix(uint64_t(f));
    auto st = [&](const Stack& s) { mix(uint64_t(s.type) | uint64_t(s.count) << 8 | uint64_t(s.dmg) << 16); };
    for (const Stack& s : inv.slots) st(s);
    for (const Stack& s : inv.bag) st(s);
    st(inv.offhand); st(inv.backpack);
    for (const Stack* s : inv.ext) if (s) st(*s);
    mix(uint64_t(inv.ext.size()));
    return h;
}

std::vector<int> Game::bookList() const {
    const uint64_t key = bookListKey();
    if (bookCache.valid && bookCache.key == key) return bookCache.list;
    bookCache.list = bookListCompute();
    bookCache.key = key; bookCache.valid = true;
    return bookCache.list;
}

std::vector<int> Game::bookListCompute() const {
    std::vector<int> v;
    const auto& R = bookRecipes();
    for (int i = 0; i < int(R.size()); ++i) {
        if (!bookSearchHit(R[i])) continue;  // ab 1.95 Suche
        if (!godCraft && inv.anvilStation != anvilItem(R[i].out)) continue;  // ab 1.71: am Amboss nur seine Rezepte; ab 1.72 an Werkbank und im Inventar keine Amboss-Rezepte mehr
        if (bookCat != 0 && recipeCat(R[i]) != bookCat) continue;  // ab 1.73 Rubrik
        if (!recipeKnown(R[i])) continue;  // ab 1.93: noch nicht freigeschaltet
        if (!godCraft && !bookOnlyCraftable && R[i].pcolor > 0 && !ownsPlasticColor(R[i].pcolor) &&  // ab 1.73 Kunststoff fremder Farben
            !(R[i].out == PLASTIC && plasticForm(R[i].outDmg) == PF_GRANULATE && ownsGranulate())) continue;  // Färben zeigt jede Farbe, sobald Granulat da ist
        if (!bookOnlyCraftable || !bookSearch.empty() || bookCan(R[i])) v.push_back(i);  // ab 1.95: die Suche zeigt auch, was noch nicht baubar ist
    }
    {   // ab 1.48: jedes Ergebnis nur einmal (z.B. Bretter aus Holz oder Palmenstamm): bevorzugt das Rezept, das gerade baubar ist
        std::vector<int> u;
        for (int i : v) {
            auto it = std::find_if(u.begin(), u.end(), [&](int j) { return R[j].out == R[i].out && R[j].n == R[i].n && R[j].outDmg == R[i].outDmg; });  // ab 1.69 mit dmg (Möbel)
            if (it == u.end()) u.push_back(i);
            else if (!bookCan(R[*it]) && bookCan(R[i])) *it = i;
        }
        v.swap(u);
    }
    std::stable_sort(v.begin(), v.end(), [&](int a, int b) {
        const bool fa = isFav(R[a]), fb = isFav(R[b]);  // ab 1.74 Lieblingsrezepte zuerst
        if (fa != fb) return fa;
        const int ka = bookSortKey(R[a].out, R[a].outDmg), kb = bookSortKey(R[b].out, R[b].outDmg);  // ab 1.75 nach Typen
        return ka != kb ? ka < kb : (R[a].out == R[b].out && R[a].outDmg < R[b].outDmg);
    });
    return v;  // ab 1.54: alle Gruppen dicht hintereinander (sortiert, aber ohne Lücken: weniger Seiten)
}

// ab 1.75: Reihenfolge nach Typen. Erst die Art (z. B. alle Spitzhacken, alle Treppen, alle Stühle), darin das Material
// (Holz, Stein, Eisen, Diamant, Feueropal, Glasit, Frostium, Rubin, Azurit, Voltarit, Schatten) bzw. Holzart und Farbe.
int Game::toolMat(uint8_t t) {
    static const uint8_t SW[11] = {WOOD_SWORD, STONE_SWORD, IRON_SWORD, DIAMOND_SWORD, FIRE_OPAL_SWORD, GLASIT_SWORD, FROSTIUM_SWORD, RUBY_SWORD, AZURITE_SWORD, VOLTARITE_SWORD, SHADOW_SWORD};
    for (int i = 0; i < 11; ++i) if (SW[i] == t) return i;
    if (isVoltariteTool(t)) return 9;
    if (t >= GLASIT_PICK && t <= GLASIT_SHOVEL) return 5;
    if (t >= FROSTIUM_PICK && t <= FROSTIUM_SHOVEL) return 6;
    if (t >= RUBY_PICK && t <= RUBY_SHOVEL) return 7;
    if (t >= AZURITE_PICK && t <= AZURITE_SHOVEL) return 8;
    if (t >= SHADOW_PICK && t <= SHADOW_SHOVEL) return 10;
    ToolInfo ti; if (toolInfo(t, ti)) return ti.tier;
    ArmorInfo ai;
    if (armorInfo(t, ai)) { static const int M[9] = {2, 3, 4, 5, 6, 10, 7, 8, 9}; return M[ai.tier]; }
    return 0;
}

int Game::bookSortKey(uint8_t t, uint16_t d) {
    auto idx = [](uint8_t v, std::initializer_list<uint8_t> l) { int i = 0; for (uint8_t x : l) { if (x == v) return i; ++i; } return -1; };
    int k;
    // Kunststoff und Buntglas: nach Form (Granulat, Block, Treppe, Stufe, Lampe, Buntglas, Scheibe), darin nach Farbe
    if (t == PLASTIC) {
        static const int FORM[PF_FORMS] = {0, 1, 3, 2, 4, 6, 9, 5};  // Granulat, Block, Stufe, Treppe, Lampe, Scheibe, (alt), Buntglas
        const int f = plasticForm(d);
        return (f == PF_GRANULATE ? 900000 : 400000) + FORM[f] * 100 + plasticColor(d);
    }
    if (t == FURNITURE) {  // je Möbelart: alle Holzarten, dann alle Kunststofffarben; der Sägetisch zuerst
        const int kind = furnDmgKind(d);
        if (kind == FK_SAWTABLE) return 500000;
        int row = 0; for (int i = 0; i < FURN_KINDS; ++i) if (saw::ORDER[i] == kind) row = i;
        return 500100 + row * 100 + (furnDmgIsPlastic(d) ? 20 + (d & 15) : furnDmgWood(d));
    }
    if ((k = idx(t, {STICK, TORCH, PHANTOM_TORCH, CRAFTING_TABLE, FURNACE, CHEST, PHANTOM_CHEST, RECYCLER, POLYMERIZER_ITEM, ANVIL, RESPAWN_CORE,
                     EMPTY_BUCKET, WATER_BUCKET, LAVA_BUCKET, OIL_BUCKET})) >= 0) return 100000 + k * 10;  // Grundlagen und Arbeitsplätze (ab 1.82 mit Lücken)
    // Natur (Katalog): Böden, Sand und Gestein, Erze, Stämme, Laub, Setzlinge, Pflanzen
    if ((k = idx(t, {GRASS, RUBY_GRASS, AZURE_GRASS, YELLOW_GRASS, DIRT, SNOW, SAND, GRAVEL, SANDSTONE, STONE, COBBLE,
                     SERPENTINITE, GNEISS, FLUORITE, RHYOLITE, LIMONITE, BLUESCHIST})) >= 0) return 200000 + 2 * k;  // ab 1.87 ohne Grundgestein (23 ist der Schwefelstab); ab 1.90 Abstand 2
    if (t == MARBLE) return 200021;  // ab 1.82 Salz: hinter dem Basalt
    if ((k = idx(t, {COAL_ORE, IRON_ORE, GOLD_ORE, DIAMOND_ORE, FIRE_OPAL_ORE, GLASIT_ORE, FROSTIUM_ORE, RUBY_ORE, AZURITE_ORE})) >= 0) return 201000 + k;
    if ((k = idx(t, {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG})) >= 0) return 202000 + k;
    if ((k = idx(t, {LEAVES, RUBY_LEAVES, PALM_LEAVES, SPRUCE_LEAVES, AZURE_LEAVES, GOLD_LEAVES})) >= 0) return 203000 + k;
    if ((k = idx(t, {SAPLING, RUBY_SAPLING, PALM_SAPLING, SPRUCE_SAPLING, AZURE_SAPLING, GOLD_SAPLING, RUST_SAPLING})) >= 0) return 204000 + k;
    // Bauen: Bretter, Ziegel, Treppen, Stufen, Glas, Türen und Zäune
    if ((k = idx(t, {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS})) >= 0) return 300000 + k;
    if ((k = idx(t, {STONE_BRICKS_ITEM, SNOW_BRICKS_ITEM, SERP_BRICKS, GNEISS_BRICKS, FLUORITE_BRICKS, RHYOLITE_BRICKS, LIMONITE_BRICKS, BLUESCHIST_BRICKS})) >= 0) return 301000 + k;
    if (t == MARBLE_BRICKS) return 301010;  // ab 1.82 Salzziegel: hinter den Basaltziegeln
    // ab 1.81 Treppen und Stufen der Schwefeltiefe am Ende: Basalt, Basaltziegel, (ab 1.82) Salz, Salzziegel, Schwefelziegel
    if ((t == PALM_STAIRS || t == SPRUCE_STAIRS || t == AZURE_STAIRS) && (d & 1)) return 302040 + (t == SPRUCE_STAIRS ? 1 : (t == AZURE_STAIRS ? 4 : 0));
    if (t == MARBLE_STAIRS) return 302042 + ((d & 1) ? 0 : 1);
    if (t == RUBY_STAIRS && (d & 1)) return 302011;             // ab 1.89 Rostholztreppe: hinter der Goldholztreppe
    if (t == SPRUCE_PLANK_SLAB && (d & 1)) return 303011;       // ab 1.89 Rostholzstufe: hinter der Goldholzstufe
    if ((t == RUBY_PLANK_SLAB || t == PALM_PLANK_SLAB || t == AZURE_PLANK_SLAB) && (d & 1)) return 303060 + (t == PALM_PLANK_SLAB ? 1 : (t == AZURE_PLANK_SLAB ? 4 : 0));
    if (t == PLANK_SLAB && (d & 1)) return 303013;              // ab 1.84 Schneestufe: bei der Schneeziegelstufe (das Rezept steht davor)
    if (t == MARBLE_SLAB) return 303062;
    if (t == MARBLE_BRICK_SLAB) return 303063;
    if ((k = idx(t, {PLANK_STAIRS, RUBY_STAIRS, PALM_STAIRS, SPRUCE_STAIRS, AZURE_STAIRS, GOLD_STAIRS, STONE_STAIRS, COBBLE_STAIRS,
                     SERP_STAIRS, GNEISS_STAIRS, FLUORITE_STAIRS, RHYOLITE_STAIRS, LIMONITE_STAIRS, MARBLE_STAIRS, BLUESCHIST_STAIRS})) >= 0)
        return 302000 + ((d & 1) ? (k < 6 ? 15 : k * 2 + 1) : k * 2);  // zweites Material (z. B. Schneeziegel) nach Bruchstein bzw. hinter seiner Grundform
    if ((k = idx(t, {PLANK_SLAB, RUBY_PLANK_SLAB, PALM_PLANK_SLAB, SPRUCE_PLANK_SLAB, AZURE_PLANK_SLAB, GOLD_PLANK_SLAB, STONE_SLAB, COBBLE_SLAB, SANDSTONE_SLAB,
                     SERPENTINITE_SLAB, GNEISS_SLAB, FLUORITE_SLAB, RHYOLITE_SLAB, LIMONITE_SLAB, MARBLE_SLAB, BLUESCHIST_SLAB,
                     SERP_BRICK_SLAB, GNEISS_BRICK_SLAB, FLUORITE_BRICK_SLAB, RHYOLITE_BRICK_SLAB, LIMONITE_BRICK_SLAB, MARBLE_BRICK_SLAB, BLUESCHIST_BRICK_SLAB})) >= 0)
        return 303000 + ((d & 1) ? (k < 6 ? 17 : k * 2 + 1) : k * 2);
    if (t == XITEM && isGlassStairX(d)) return 302050 + glassShapeColor(d) + 1;  // ab 1.93 Glastreppen: hinter allen Treppen
    if (t == XITEM && isGlassSlabX(d)) return 303070 + glassShapeColor(d) + 1;   // ab 1.93 Glasstufen: hinter allen Stufen
    if ((k = idx(t, {GLASS, GLASS_PANE, JELLY_BLOCK})) >= 0) return 304000 + k * 2;
    if (t == XITEM && d == XI_IRON_BARS) return 304003;  // ab 1.87 Metallgitter: hinter der Glasscheibe
    if (t == WOOD_DOOR) return 305000 + d;
    if ((k = idx(t, {FENCE, FENCE_GATE, LADDER})) >= 0) return 305100 + k;
    // Werkzeuge und Waffen nach Art, darin nach Material; danach die Rüstung je Teil
    ToolInfo ti;
    if (toolInfo(t, ti)) return 600000 + ti.cls * 100 + toolMat(t);
    if (isSword(t)) return 600300 + toolMat(t);
    if ((k = idx(t, {FISHING_ROD, SLINGSHOT, FIRE_WAND, FROST_WAND, BOLT_WAND, SULFUR_WAND})) >= 0) return 600500 + k;
    ArmorInfo ai;
    if (armorInfo(t, ai)) return 700000 + ai.slot * 100 + toolMat(t);
    // Besonderes: Ketten, Kerne, Rucksack, Ballon und Floß, Verband, Leuchtstab
    if ((k = idx(t, {AMBER_NECKLACE, CROSS_NECKLACE, FEATHER_NECKLACE, BOLT_NECKLACE})) >= 0) return 800000 + k;
    if ((k = idx(t, {FIRE_CORE, FROST_CORE, BOLT_CORE})) >= 0) return 800100 + k;
    if (t == XITEM && d == XI_SULFUR_CORE) return 800103;  // ab 1.87 Schwefelkern: hinter den anderen Kernen
    if (t == BALLOON) return 800200 + d;
    if ((k = idx(t, {BACKPACK, CHITIN_BANDAGE, GLOWSTICK})) >= 0) return 800300 + k;
    if ((k = idx(t, {MEAT, COOKED_MEAT, FISH, COOKED_FISH})) >= 0) return 950000 + k;  // Essen
    if (t == XITEM && d >= XI_SEED0 && d < XI_SEED0 + VEG_KINDS) return 910000 + int(COTTON_SEED) * 10 + 1 + (d - XI_SEED0);  // ab 1.78 bei den Samen
    if (t == XITEM && d >= XI_VEG0 && d < XI_VEG0 + VEG_KINDS) return 950005 + (d - XI_VEG0);   // ab 1.78 beim Essen
    if (t == XITEM && d == XI_SOUP) return 950010;
    if (t == XITEM && d == XI_CAN) return 600510;      // ab 1.80 Gießkanne: bei den Werkzeugen, hinter Angel, Schleuder und Zauberstäben
    if (t == XITEM && d == XI_SILVER_KEY) return 600511;  // ab 2.09 Silberschlüssel: bei den Werkzeugen, hinter der Gießkanne
    if (t == XITEM && d == XI_BASALT) return 200020;          // ab 1.81 Basalt: beim Gestein, hinter dem Grundgestein
    if (t == XITEM && d == XI_BASALT_BRICKS) return 301009;   // Basaltziegel: hinter den übrigen Ziegeln
    if (t == XITEM && d == XI_SUD_BUCKET) return 100145;      // Schwefelsudeimer: bei den Eimern
    if (t == XITEM && d == XI_SULFUR_TORCH) return 100025;    // ab 1.82 Schwefelfackel: hinter der Phantomfackel
    if (t == XITEM && d == XI_SULFUR_BLOCK) return 200022;    // Schwefelblock: hinter dem Salz
    if (t == XITEM && d == XI_SULFUR_BRICKS) return 301011;   // Schwefelziegel: hinter den Salzziegeln
    if (t == XITEM && d == XI_RHODO) return 200033;           // ab 2.33 Rhodochrosit: hinter dem Blauschiefer
    if (t == XITEM && d == XI_RHODO_BRICKS) return 301008;    // Ziegel: hinter den Blauschieferziegeln
    if (t == XITEM && isRhodoStairX(d)) return 302030 + (d == XI_RHODO_STAIRS ? 1 : 0);  // hinter den Blauschiefertreppen
    if (t == XITEM && d == XI_RHODO_SLAB) return 303031;      // hinter der Blauschieferstufe
    if (t == XITEM && d == XI_RHODO_BRICK_SLAB) return 303045;  // hinter der Blauschieferziegelstufe
    if (t == XITEM && d == XI_RUST_GRASS) return 200007;      // ab 1.90 Rostgrasblock: hinter dem gelben Gras
    if (t == XITEM && d == XI_SNOW_BLOCK) return 301001;      // ab 1.84 Schneeblock: bei den Schneeziegeln (das Rezept steht davor)
    if (t == XITEM && d == XI_CRYSTAL) return 201009;         // Schwefelkristall: hinter den Erzen
    if (t == XITEM && d == XI_CRUSHER) return 100085;  // ab 1.76 Zerkleinerer: bei den Arbeitsplätzen, gleich hinter dem Polymerisator
    if (t == XITEM && d == XI_SULFUR_NECKLACE) return 800006;  // ab 1.89 Schwefelkette: hinter der Spinnenkette
    if (t == ACCESSORY) return 800010 + d;  // ab 1.98 Accessoires: hinter den Ketten
    if (t == XITEM) return d == XI_SPIDER_NECKLACE ? 800004 : (d == XI_MUSHROOM ? 950004 : 905000 + d);  // ab 1.75 Höhlenfunde
    if (!isItem(t)) return 210000 + t;  // übrige Blöcke (Katalog)
    return 910000 + int(t) * 10;  // Rohstoffe und Sonstiges (ab 1.78 mit Platz für Sorten dazwischen)
}

int Game::recipeIngredients(const Recipe& rc, Ingr out[9]) {
    int n = 0;
    auto add = [&](uint8_t t, uint16_t d) {
        if (t == AIR) return;
        if (!dmgKeyed(t)) d = 0;  // ab 1.75 auch die Höhlenfunde nach Sorte
        for (int i = 0; i < n; ++i) if (out[i].t == t && out[i].d == d) { ++out[i].n; return; }
        if (n < 9) out[n++] = Ingr{t, 1, d};
    };
    for (const Ing& i : rc.ing) for (int k = 0; k < i.n; ++k) add(i.t, i.d);
    return n;
}

// ab 1.74: im Modus "alle Rohstoffe" zeigt die Liste trotzdem das echte Rezept an (nur zur Info, hergestellt wird weiter gratis)
const Recipe* Game::realRecipeFor(uint8_t out, uint16_t dmg) {
    for (const Recipe& r : recipes()) if (r.out == out && r.outDmg == dmg) return &r;
    if (out == FURNITURE && !furnDmgIsPlastic(dmg) && furnDmgKind(dmg) < FURN_KINDS) {  // ab 1.75 Holzmöbel: Kosten am Sägetisch
        static const std::vector<Recipe> SAW = [] {
            std::vector<Recipe> v;
            for (int k = 0; k < FURN_KINDS; ++k)
                for (int w = 0; w < WOOD_TYPES; ++w) {
                    Recipe r; r.out = FURNITURE; r.n = 1; r.outDmg = furnDmg(k, w); r.table = false;
                    saw::Cost c[2]; const int n = saw::cost(k, w, c);
                    for (int i = 0; i < n; ++i) r.ing.push_back(Ing{c[i].type, uint8_t(c[i].n), 0});
                    v.push_back(r);
                }
            return v;
        }();
        for (const Recipe& r : SAW) if (r.outDmg == dmg) return &r;
    }
    return nullptr;
}

uint8_t Game::smeltSourceFor(uint8_t out) {
    for (int t = 1; t < 256; ++t) if (smeltResult(uint8_t(t)) == out) return uint8_t(t);
    return AIR;
}

int Game::ingredientHave(const Recipe& rc, uint8_t t, uint16_t d) const {
    if (dmgKeyed(t)) { const int k = ingKey(t, d); return inv.totalK(k) + inv.extTotalK(k); }  // ab 1.73 (ab 1.75 auch Höhlenfunde)
    auto av = [&](uint8_t x) { return inv.total(x) + inv.extTotal(x); };
    if (t == TORCH && rc.out == PLASTIC && plasticForm(rc.outDmg) == PF_LAMP) return av(TORCH) + av(PHANTOM_TORCH);  // ab 1.75 beide Fackeln
    const bool anyWood = !isStairItem(rc.out) && !isPlanks(rc.out) && !isSlabItem(rc.out) && rc.out != WOOD_DOOR && !(rc.out == BALLOON && rc.outDmg != 0);  // ab 1.74 wie beim Herstellen
    if (anyWood && t == PLANKS) { int n = 0; for (uint8_t p : std::initializer_list<uint8_t>{PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS}) n += av(p); return n; }
    if (anyWood && t == WOOD) { int n = 0; for (uint8_t p : std::initializer_list<uint8_t>{WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG}) n += av(p); return n; }
    return av(t);
}

bool Game::refillSame(const Stack& a, const Stack& b) {
    if (a.empty() || b.empty() || a.type != b.type) return false;
    return maxDurability(a.type) > 0 || a.dmg == b.dmg;
}

void Game::updateRefill() {
    if (invOpen || dead || mode != Mode::PLAY) { refillSlot = -1; return; }
    Stack& cur = inv.slots[selected];
    if (refillSlot == selected && !refillLast.empty() && cur.empty()) {
        auto pull = [&](Stack* a, int n) {
            for (int i = 0; i < n; ++i) if (refillSame(a[i], refillLast)) { cur = a[i]; a[i] = Stack(); return true; }
            return false;
        };
        if (pull(inv.slots + HOTBAR_N, INV_SLOTS - HOTBAR_N) || (inv.hasBag() && pull(inv.bag, Inventory::BAG_SLOTS))) {
            sfx.playFx(FX_POP, 0.25f);
            needsSave = true;
        }
    }
    refillSlot = selected; refillLast = cur;
}

int Game::silverKeyCount() const {
    int n = 0;
    for (const Stack& s : inv.slots) if (isSilverKey(s)) n += s.count;
    if (inv.hasBag()) for (const Stack& s : inv.bag) if (isSilverKey(s)) n += s.count;
    return n;
}

bool Game::useSilverKey() {  // erst aus dem Inventar, dann aus dem Rucksack
    auto take = [](Stack* a, int n) { for (int i = n - 1; i >= 0; --i) if (isSilverKey(a[i])) { if (--a[i].count == 0) a[i] = Stack(); return true; } return false; };
    if (take(inv.slots, INV_SLOTS)) return true;
    return inv.hasBag() && take(inv.bag, Inventory::BAG_SLOTS);
}

void Game::openLock(int x, int y, int z) {
    if (!useSilverKey()) { mpNote(lang::tr("VERSCHLOSSEN - DU BRAUCHST EINEN SILBERSCHLUESSEL"), 3.0); sfx.playFx(FX_CLICK, 0.3f); return; }
    needsSave = true;
    achUnlock(ach::SILVER_KEY);  // ab 2.33
    sfx.playRec(REC_DOOR_OPEN, 0.8f);
    mpNote(lang::tr("MIT DEM SILBERSCHLUESSEL GEOEFFNET"), 2.0);
    // wie das normale Öffnen (im Mehrspieler fragt der Mitspieler erst den Gastgeber, der dann die Beute legt)
    const std::array<int, 3> k{x, y, z};
    if (mpBeforeOpen(MC_CHEST, k)) return;
    ensureRoomLoot(x, y, z);
    chestKey = k; chests[chestKey]; phantomOpen = false;
    openScreen(3);
}

void Game::bookDoCraft(int sets) {
    const auto& R = bookRecipes();
    if (bookSel < 0 || bookSel >= int(R.size())) return;
    if (bookCraft(R[bookSel], sets)) {
        sfx.playFx(FX_POP, 0.7f);
        needsSave = true;
        if (!godCraft) bookQty = 1;
    } else {
        sfx.playFx(FX_CLICK, 0.25f);  // Zutaten fehlen oder das Inventar ist voll
    }
}

// ----- Inventar per Finger: Stapel ziehen und Doppeltippen zum Teilen -----
// Stapel antippen und ziehen: er folgt dem Finger; Loslassen auf einem Platz legt ihn ab (auch zusammenführen oder tauschen),
// im Leeren geht er zurück, auf dem Mülleimer wird er gelöscht. Doppeltippen auf einen Stapel teilt ihn:
// die halbe Menge kommt in die Hand und wird mit einem Tipp auf einen Platz abgelegt (oder dorthin gezogen).
bool Game::invTouchActive() const {
    for (auto& t : touches) if (t.active && t.role == Touch::INV) return true;
    return false;
}

bool Game::fitsArmorSlot(const Stack& st, const Stack& slot) const {
    if (st.empty()) return true;
    if (&slot == &inv.offhand) return Inventory::offhandOk(st);
    if (&slot == &inv.backpack) return st.type == BACKPACK;
    if (isAccSlot(&slot)) return isAccessory(st);  // ab 1.95 jede Kette und jedes Accessoire in jedem Accessoire-Platz
    if (&slot < inv.armor || &slot >= inv.armor + 4) return true;
    ArmorInfo ai;
    return armorInfo(st.type, ai) && ai.slot == int(&slot - inv.armor);
}

int Game::slotUnder(float x, float y) const {  // Index in uiSlots (nur Plätze und Crafting-Gitter), sonst -1
    for (size_t i = 0; i < uiSlots.size(); ++i) {
        const UiSlot& u = uiSlots[i];
        if ((u.kind > 1 && u.kind != 7) || !u.st) continue;
        if (x >= u.x && x <= u.x + u.s && y >= u.y && y <= u.y + u.s) return int(i);
    }
    return -1;
}

bool Game::overTrash(float x, float y) const {
    for (auto& u : uiSlots)
        if (u.kind == 4 && x >= u.x && x <= u.x + u.s && y >= u.y && y <= u.y + u.s) return true;
    return false;
}

void Game::finishSlotPress(Touch& tc) {
    layoutScreen(uiSlots, nullptr);
    if (!tc.lifted || inv.held.empty()) return;
    if (tc.splitNow && !tc.moved) {  // gerade geteilt: Hälfte bleibt in der Hand, bis man sie ablegt
        return;
    }
    int target = slotUnder(tc.x, tc.y);
    if (target >= 0 && uiSlots[target].kind == 7 && !fitsArmorSlot(inv.held, *uiSlots[target].st)) target = -1;  // passt nicht: zurück
    if (target >= 0 && uiSlots[target].kind != 7 && handOrigin && specialSlot(handOrigin) &&
        !uiSlots[target].st->empty() && !fitsArmorSlot(*uiSlots[target].st, *handOrigin))
        target = -1;  // Tausch würde etwas Unpassendes in den Rüstungsplatz legen
    if (target >= 0) {
        const bool poison = inv.held.type == POISON_BOTTLE && isSword(uiSlots[target].st->type);
        placeHeld(*uiSlots[target].st);  // ablegen / zusammenführen / tauschen (ab 1.71: Giftflasche auf Schwert = vergiften; ab 1.95 mit Stern)
        if (poison && !inv.held.empty() && inv.held.type == POISON_BOTTLE && handOrigin && handOrigin->empty()) { *handOrigin = inv.held; inv.held = Stack(); }  // übrige Flaschen zurück
    } else if (overTrash(tc.x, tc.y)) {
        inv.trashHeld();
    } else if (handOrigin) {
        if (fitsArmorSlot(inv.held, *handOrigin)) placeHeld(*handOrigin);  // ins Leere losgelassen: zurück zum Ursprungsplatz
        else inv.closeHeld();
    }
    if (inv.held.empty()) { handOrigin = nullptr; heldFav = false; inv.clearEmptyFav(); }
    if (!tc.moved && tc.pressSlot >= 0) {  // einfacher Tipp (Stapel wurde zurückgelegt): für den Doppeltipp merken
        lastTapSlot = tc.pressSlot;
        lastTapT = now();
    }
    sfx.playFx(FX_CLICK, 0.5f);
    needsSave = true;
}

// Grabstein: alles zurück ins Inventar (Rüstung in freie Rüstungsplätze, Fackeln in die leere Zweithand); was nicht passt, bleibt
void Game::graveTakeAll() {
    auto it = graves.find(graveKey);
    if (it == graves.end()) return;
    for (auto& st : it->second.slots) {
        if (st.empty()) continue;
        ArmorInfo ai;
        if (armorInfo(st.type, ai) && inv.armor[ai.slot].empty()) { inv.armor[ai.slot] = st; st = Stack(); continue; }
        if (Inventory::offhandOk(st) && inv.offhand.empty()) { inv.offhand = st; st = Stack(); continue; }
        if (maxDurability(st.type) > 0) { if (inv.addStack(st)) st = Stack(); continue; }  // Werkzeug/Rüstung: ganz oder gar nicht
        const int rest = inv.add(st.type, st.count);  // Stapel: so viel wie passt
        if (rest == 0) st = Stack(); else st.count = uint8_t(rest);
    }
    needsSave = true;
}

void Game::gatherTableChests(int x, int y, int z) {
    inv.ext.clear();
    if (mpRole == MP_CLIENT) return;  // ab 2.03: Truhen gehören dem Gastgeber
    for (auto& kv : chests) {
        if (mpLockedByPeer(MC_CHEST, kv.first)) continue;
        const int dx = kv.first[0] - x, dy = kv.first[1] - y, dz = kv.first[2] - z;
        if (dx * dx + dy * dy + dz * dz > TABLE_CHEST_R * TABLE_CHEST_R) continue;
        { const uint8_t cb = world.get(kv.first[0], kv.first[1], kv.first[2]); if (!isChest(cb) && cb != PHANTOM_CHEST) continue; }
        for (Stack& st : kv.second.slots) inv.ext.push_back(&st);
    }
}

void Game::openScreen(int mode) {  // 0 Inventar, 1 Werkbank, 2 Ofen, 3 Truhe, 5 Amboss, 6 Grabstein, 7 Rucksack, 8 Recycler, 9 Sägetisch (ab 1.69)
    screenMode = mode;
    invOpen = true;
    releaseAll();
    inv.atTable = mode == 1;  // Werkbank (der Amboss öffnet ebenso Bildschirm 1)
    inv.ext.clear();  // (die Werkbank sammelt ihre Truhen gleich danach)
    inv.anvilStation = false;   // ab 1.71: setzt nur der Amboss
    polyOpen = false;           // ab 1.73: setzt nur der Polymerisator
    crushOpen = false;          // ab 1.76: setzt nur der Zerkleinerer
    handOrigin = nullptr;
    invX = W * 0.5f;
    invY = H * 0.5f;
}

void Game::openBook() {
    inv.closeHeld();
    handOrigin = nullptr;
    bookReturn = screenMode; screenMode = 4; bookPage = 0; bookSel = -1;
}

void Game::closeInventory() {
    mpOnClose();  // ab 2.03 Mehrspieler: Behälter freigeben
    favMode = false;  // ab 1.95
    if (kbOpen && kbFor == 2) { kbOpen = false; kbFor = 0; }  // ab 1.95 Tastatur der Rezeptsuche
    crushOpen = false;  // ab 1.76
    if (screenMode == 6) {  // leerer Grabstein verschwindet
        auto it = graves.find(graveKey);
        bool empty = true;
        if (it != graves.end()) for (auto& st : it->second.slots) if (!st.empty()) { empty = false; break; }
        if (empty && world.get(graveKey[0], graveKey[1], graveKey[2]) == GRAVE) {
            world.set(graveKey[0], graveKey[1], graveKey[2], AIR);
            graves.erase(graveKey);
            if (mpRole == MP_NONE || graveKey == lastDeath) achUnlock(ach::OWN_GRAVE);  // ab 2.33
        }
    }
    inv.closeHeld();
    inv.ext.clear();    // ab 1.62: Truhen der Werkbank nicht mehr benutzen
    handOrigin = nullptr;
    invOpen = false;
    mapOpen = false;
    releaseAll();
    needsSave = true;
}
