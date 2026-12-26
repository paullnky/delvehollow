// Erfolge: Auslöser, Einblendung und die Seite ERFOLGE (die Liste selbst steht in core/AchievementList.h).
#include "game.h"
#include <ctime>

// ----- Freischalten und Zählen -----
void Game::achUnlock(int id) {
    if (id < 0 || id >= ach::COUNT || achv.e[id].done || !achOk()) return;
    ach::Store::E& x = achv.e[id];
    x.done = true;
    x.when = int64_t(std::time(nullptr));
    x.val = std::max(x.val, ach::defs()[id].goal);
    achQueue.push_back(id);
    achDirty = true;
    if (id != ach::MASTER && achv.count() == int(ach::COUNT) - 1) achUnlock(ach::MASTER);  // alle anderen sind geschafft
    saveAch();
}

void Game::achAdd(int id, double n) {
    if (n <= 0.0 || achv.e[id].done || !achOk()) return;
    achv.e[id].val += n;
    achDirty = true;
    if (achv.reached(id)) achUnlock(id);
}

void Game::achMark(int id, int bit) {
    if (bit < 0 || bit > 31 || achv.e[id].done || (achv.e[id].mask >> bit & 1u) || !achOk()) return;
    achv.e[id].mask |= 1u << bit;
    achv.e[id].val = double(ach::bitsOf(achv.e[id].mask));
    achDirty = true;
    if (achv.reached(id)) achUnlock(id);
}

void Game::achCrafted(const Recipe& rc) {
    const uint8_t t = rc.out;
    if (t == CRAFTING_TABLE) achUnlock(ach::CRAFT_TABLE);
    else if (t == STONE_PICK) achUnlock(ach::STONE_PICKAXE);
    else if (t == TORCH) achUnlock(ach::FIRST_TORCH);
    else if (t == BACKPACK) achUnlock(ach::FIRST_BACKPACK);
    else if (t == ANVIL) achUnlock(ach::FIRST_ANVIL);
    else if (isShadowGear(t)) achUnlock(ach::SHADOW_PIECE);
    if (isWand(t)) achUnlock(ach::FIRST_WAND);
    if (t == SULFUR_WAND || (t == XITEM && rc.outDmg == XI_SULFUR_NECKLACE)) achUnlock(ach::CORE);
    if (t == PLASTIC && plasticForm(rc.outDmg) == PF_GRANULATE) { achUnlock(ach::GRANULATE); achMark(ach::ALL_COLORS, plasticColor(rc.outDmg)); }
}

void Game::achKill(int type, int hitBy) {
    if (hitBy >= 0) return;  // der Sieg gehört einem Mitspieler
    if (type >= 0 && type < MOB_COUNT) achMark(ach::ALL_MOBS, type);
    switch (type) {
        case MOB_GHOST: achUnlock(ach::GHOST); achMark(ach::NIGHT_WATCH, 0); break;
        case MOB_MUMMY: achMark(ach::NIGHT_WATCH, 1); break;
        case MOB_TROLL: achMark(ach::NIGHT_WATCH, 2); break;
        case MOB_YETI: achMark(ach::NIGHT_WATCH, 3); break;
        case MOB_CRYPT: achAdd(ach::CRYPT_25, 1.0); break;
        case MOB_QUEEN: achUnlock(ach::QUEEN); break;
        case MOB_CROC: achUnlock(ach::CROC); break;
        case MOB_ORCA: achUnlock(ach::ORCA); break;
        case MOB_WALKER: achUnlock(ach::WALKER); break;
        case MOB_EYE: achUnlock(ach::EYE); break;
        case MOB_WARDEN: achUnlock(ach::KING); break;
        default: break;
    }
}

void Game::achOwned(const Stack& s) {
    if (s.empty()) return;
    if (s.type == DIAMOND) achUnlock(ach::FIRST_DIAMOND);
    static const uint8_t GEM[ach::GEMS] = {DIAMOND, FIRE_OPAL, GLASIT, FROSTIUM, RUBY, AZURITE, VOLTARITE};
    for (int i = 0; i < ach::GEMS; ++i) if (s.type == GEM[i]) achMark(ach::ALL_GEMS, i);
    static const uint8_t NECK[4] = {AMBER_NECKLACE, CROSS_NECKLACE, FEATHER_NECKLACE, BOLT_NECKLACE};
    for (int i = 0; i < 4; ++i) if (s.type == NECK[i]) achMark(ach::ALL_JEWELS, i);
    if (isX(s, XI_SPIDER_NECKLACE)) achMark(ach::ALL_JEWELS, 4);
    if (isX(s, XI_SULFUR_NECKLACE)) achMark(ach::ALL_JEWELS, 5);
    if (s.type == ACCESSORY && accKindValid(s.dmg)) achMark(ach::ALL_JEWELS, 5 + int(s.dmg));
}

// ----- je Bild im Spiel -----
void Game::achTick(float dt) {
    // Zähler: der Zuwachs der Statistik seit dem letzten Bild. So zählt nur, was in normalen Welten geschieht.
    if (achEpoch != uint32_t(genEpoch)) {  // andere Welt
        achEpoch = uint32_t(genEpoch); achLast = stats;
        achNight = false; achPrevTime = -1.f; achLavaT = 0.f; achT = 0.f; achOnWater = false; achX = pos.x; achZ = pos.z;
    }
    const GameStats was = achLast;
    achLast = stats;
    const float moved = std::hypot(pos.x - achX, pos.z - achZ);
    achX = pos.x; achZ = pos.z;
    if (!achOk() || dead) { achNight = false; achPrevTime = -1.f; achLavaT = 0.f; achOnWater = false; return; }
    if (stats.mined > was.mined) { achUnlock(ach::FIRST_BLOCK); achAdd(ach::MINE_10000, double(stats.mined - was.mined)); }
    if (stats.placed > was.placed) achAdd(ach::PLACE_5000, double(stats.placed - was.placed));
    if (stats.fish > was.fish) achAdd(ach::FISH_50, double(stats.fish - was.fish));
    achAdd(ach::MARATHON, stats.walked - was.walked);
    achAdd(ach::CLIMB_500, stats.climbed - was.climbed);
    achAdd(ach::BALLOON_1000, stats.ballooned - was.ballooned);
    achAdd(ach::RAFT_1000, stats.rafted - was.rafted);
    if (achOnWater && moved < 3.f) achAdd(ach::DRY_FEET, moved);
    achOnWater = false;
    if (seated) achUnlock(ach::SEAT);
    if (danceId >= 0) achMark(ach::ALL_DANCES, danceId);
    if (pos.y >= float(CY - 1)) achUnlock(ach::SKY_LIMIT);

    // Erste Nacht: von 22 Uhr (Sonnenuntergang) bis 6 Uhr ohne Tod und ohne Zeitsprung
    const float day = std::fmod(worldTime, daynight::DAY_LEN + daynight::NIGHT_LEN);
    if (achPrevTime >= 0.f) {
        const float step = day - achPrevTime;
        if (step > 30.f || (step < 0.f && step > -(daynight::DAY_LEN + daynight::NIGHT_LEN) + 30.f)) achNight = false;
        else if (achPrevTime < daynight::DAY_LEN && day >= daynight::DAY_LEN) achNight = true;
        else if (step < 0.f && achNight) { achNight = false; achUnlock(ach::FIRST_NIGHT); }
    }
    achPrevTime = day;

    // Badetag: 30 Sekunden am Stück in Lava, alle vier Teile aus Feueropal
    {
        bool full = true;
        for (int i = 0; i < 4; ++i) full = full && !inv.armor[i].empty() && inv.armor[i].type == uint8_t(FIRE_OPAL_HELMET + i);
        const int bx = (int)std::floor(pos.x), bz = (int)std::floor(pos.z);
        const bool lava = isLava(world.get(bx, (int)std::floor(pos.y + 0.1f), bz)) || isLava(world.get(bx, (int)std::floor(pos.y + 1.f), bz));
        achLavaT = full && lava ? achLavaT + dt : 0.f;
        if (achLavaT >= 30.f) achUnlock(ach::LAVA_BATH);
    }

    // alles Weitere zweimal je Sekunde
    achT += dt;
    if (achT < 0.5f) return;
    achT = 0.f;
    for (const Stack& s : inv.slots) achOwned(s);
    if (inv.hasBag()) for (const Stack& s : inv.bag) achOwned(s);
    for (const Stack& s : inv.acc) achOwned(s);
    int tier = -2;
    for (int i = 0; i < 4; ++i) {
        ArmorInfo ai;
        const int t = !inv.armor[i].empty() && armorInfo(inv.armor[i].type, ai) ? ai.tier : -1;
        tier = i == 0 ? t : (t == tier ? tier : -1);
    }
    if (tier == 5) achUnlock(ach::SHADOW_ARMOR);
    else if (tier >= 1) achUnlock(ach::GEM_ARMOR);  // (0 = Eisen)
    // Öfen, Polymerisatoren und Recycler: das erste fertige Stück
    if (!achv.e[ach::FIRST_IRON].done) for (const auto& f : furnaces) if (!f.second.out.empty() && f.second.out.type == IRON_INGOT) achUnlock(ach::FIRST_IRON);
    if (!achv.e[ach::ALL_COLORS].done)
        for (const auto& f : polymers) if (!f.second.out.empty() && f.second.out.type == PLASTIC) { achUnlock(ach::GRANULATE); achMark(ach::ALL_COLORS, plasticColor(f.second.out.dmg)); }
    if (!achv.e[ach::RECYCLED].done) for (const auto& r : recyclers) for (const Stack& s : r.second.out) if (!s.empty()) achUnlock(ach::RECYCLED);
    if (mpActive()) for (const MpPeer& p : mpPeers) if (p.joined || mpRole == MP_CLIENT) achUnlock(ach::TOGETHER);

    const int px = (int)std::floor(pos.x), pz = (int)std::floor(pos.z), under = world.get(px, (int)std::floor(pos.y - 0.2f), pz);
    if (inSulfurNow()) {
        achUnlock(ach::RIFT);
        if (!achv.e[ach::FORTRESS].done && onGround && (under == BASALT_BRICK_B || under == PALM_PLANK_SLAB || under == SPRUCE_STAIRS) && world.fortressHall(px, pz).ok) achUnlock(ach::FORTRESS);
        return;
    }
    // nur in der Oberwelt: Biome, Inseln, Pilzhöhlen, Wetter
    if (!achv.e[ach::ALL_BIOMES].done) {
        if (world.mountainAt(px, pz) > 0.4 && pos.y > float(SEA_LEVEL + 12)) achMark(ach::ALL_BIOMES, 7);
        switch (world.biomeAt(px, pz)) {
            case wgen::FOREST: achMark(ach::ALL_BIOMES, 0); break;
            case wgen::SAVANNA: achMark(ach::ALL_BIOMES, 1); break;
            case wgen::DESERT: achMark(ach::ALL_BIOMES, 2); break;
            case wgen::RUBY_FOREST: achMark(ach::ALL_BIOMES, 3); break;
            case wgen::AZURE_FOREST: achMark(ach::ALL_BIOMES, 4); break;
            case wgen::RUST_WOOD: achMark(ach::ALL_BIOMES, 5); break;
            case wgen::TUNDRA: achMark(ach::ALL_BIOMES, 6); break;
            case wgen::OCEAN: achMark(ach::ALL_BIOMES, 8); break;
            default: break;
        }
    }
    if (!achv.e[ach::ISLAND].done && onGround && riding < 0) {
        std::vector<wgen::Gen::Island> isl;
        world.islandsNear(pos.x - 60.0, pos.z - 60.0, pos.x + 60.0, pos.z + 60.0, isl);
        for (const auto& is : isl)
            if (std::hypot(is.x - double(pos.x), is.z - double(pos.z)) < is.R * 1.2 && std::fabs(float(is.top) - pos.y) < 12.f) achUnlock(ach::ISLAND);
    }
    if (!achv.e[ach::SEA_RUIN].done && pos.y < float(SEA_LEVEL - 4) && world.terrain() >= 11) {  // ab 2.36: getaucht, eine Ruine in der Nähe
        const ruins::Site s = ruins::siteOf(world.seed(), World::floorDiv(px, ruins::CELL), World::floorDiv(pz, ruins::CELL));
        if (s.on && std::hypot(float(s.x - px), float(s.z - pz)) < 20.f) {
            const int py = (int)std::floor(pos.y);
            bool near = false;  // Treppen gibt es dort unten nur an Ruinen
            for (int y = py - 7; y <= py + 7 && !near; ++y)
                for (int x = px - 8; x <= px + 8 && !near; ++x)
                    for (int z = pz - 8; z <= pz + 8 && !near; ++z) near = world.get(x, y, z) == STONE_STAIRS;
            if (near) achUnlock(ach::SEA_RUIN);
        }
    }
    if (inSporeHall) achUnlock(ach::MUSHROOM_CAVE);
    if (wx.local[weather::RAIN] > 0.3f) achMark(ach::ALL_WEATHER, 0);
    if (wx.local[weather::SNOW] > 0.3f) achMark(ach::ALL_WEATHER, 1);
    if (wx.local[weather::SAND] > 0.3f) achMark(ach::ALL_WEATHER, 2);
}

// ----- Einblendung: oben in der Mitte, eine nach der anderen -----
void Game::drawAchToast() {
    if (achQueue.empty()) return;
    const double t = now();
    constexpr double SHOW_S = 4.5;
    if (achShowUntil <= 0.0) { achShowUntil = t + SHOW_S; sfx.playFx(FX_POP, 0.9f); }
    const double left = achShowUntil - t;
    if (left <= 0.0) { achQueue.erase(achQueue.begin()); achShowUntil = 0.0; return; }
    const ach::Def& d = ach::defs()[achQueue.front()];
    const bool en = hbEn();
    const char* head = en ? "ACHIEVEMENT UNLOCKED" : "ERFOLG FREIGESCHALTET";
    const char* name = en ? d.en : d.de;
    // gleitet von oben herein und wieder hinaus
    const float k = float(std::min(1.0, std::min(left / 0.35, (SHOW_S - left) / 0.35)));
    const float h = H * 0.125f, is = h * 0.68f, pad = H * 0.022f;
    const float hp0 = std::max(1.f, std::floor(H * 0.0042f));
    const float np = fitPx(name, W * 0.6f, std::max(hp0, std::floor(H * 0.0068f)));
    const float w = is + 3.f * pad + std::max(textW(head, hp0), textW(name, np)), x = (W - w) * 0.5f;
    const float y = H * 0.03f - (1.f - k) * (h + H * 0.05f);
    uiBox(x, y, w, h, UB_PANEL);
    slotBox(x + pad, y + (h - is) * 0.5f, is, false, true);
    drawStack(d.icon, x + pad, y + (h - is) * 0.5f, is);
    const float tx = x + pad + is + pad;
    drawTextShadow(head, tx, y + h * 0.24f, hp0, 1.f, 0.62f, 0.43f);
    drawTextShadow(name, tx, y + h * 0.24f + 7.f * hp0 + H * 0.018f, np, 1.f, 0.96f, 0.91f);
}

// ----- Seite ERFOLGE -----
const char* Game::achCatName(int c) {
    static const char* const N[ach::CATS] = {"EINSTIEG", "BERGBAU", "ERKUNDUNG", "KAMPF", "SCHWEFELBRUCH", "BAUEN", "VERSTECKT"};
    return N[std::max(0, std::min(int(ach::CATS) - 1, c))];
}

std::vector<int> Game::achList(int cat) const {
    std::vector<int> L;
    for (int i = 0; i < ach::COUNT; ++i) if (ach::defs()[i].cat == cat) L.push_back(i);
    return L;
}

Game::AchGeo Game::achGeo() const {
    AchGeo g;
    float ax, ay, as;
    backArrowRect(ax, ay, as);
    const float gap = H * 0.012f, avail = std::min(W - 2.f * ax, H * 2.3f), x0 = (W - avail) * 0.5f;
    g.tabY = ay + as + H * 0.025f; g.tabH = H * 0.078f;
    g.tabW = (avail - float(ach::CATS - 1) * gap) / float(ach::CATS);
    for (int c = 0; c < ach::CATS; ++c) g.tabX[c] = x0 + float(c) * (g.tabW + gap);
    g.w = (avail - H * 0.025f) * 0.5f;
    g.x[0] = x0; g.x[1] = x0 + g.w + H * 0.025f;
    g.y = g.tabY + g.tabH + H * 0.022f;
    g.rowH = (H * 0.965f - g.y) / float(ACH_ROWS);
    // Blättern (nur mit mehr als einer Seite): oben rechts neben dem Titel
    g.navS = as; g.navY = ay;
    g.nextX = x0 + avail - as; g.prevX = g.nextX - as - H * 0.02f;
    return g;
}

void Game::drawAch() {
    const AchGeo g = achGeo();
    const bool en = hbEn();
    drawBackArrow();
    // Kopf: Titel, Zahl und Balken über alle Erfolge
    char b[64];
    std::snprintf(b, sizeof b, "%s  %d / %d", lang::tr("ERFOLGE"), achv.count(), int(ach::COUNT));
    const float tp = fitPx(b, W * 0.45f, std::floor(H * 0.0066f));
    drawTextShadowC(b, W * 0.5f, H * 0.050f, tp, 1.f, 0.96f, 0.91f);
    const float bw = std::min(W * 0.40f, H * 0.80f), bh = H * 0.020f, bx = (W - bw) * 0.5f, by = H * 0.114f;
    uiBox(bx - H * 0.004f, by - H * 0.004f, bw + H * 0.008f, bh + H * 0.008f, UB_PANEL);
    rect(bx, by, bw * float(achv.count()) / float(ach::COUNT), bh, UC::ORANGE[0], UC::ORANGE[1], UC::ORANGE[2], 1.f);
    // Rubriken
    const float tabPx = stablePx([&](std::vector<std::string>& o) { for (int c = 0; c < ach::CATS; ++c) o.push_back(lang::tr(achCatName(c))); },
                                 g.tabW * 0.90f, std::floor(H * 0.0062f));
    for (int c = 0; c < ach::CATS; ++c) {
        const std::vector<int> L = achList(c);
        int n = 0;
        for (int i : L) n += achv.e[i].done ? 1 : 0;
        const bool on = c == achCat;
        uiBox(g.tabX[c], g.tabY, g.tabW, g.tabH, on ? UB_SEL : UB_PANEL);
        const float cx = g.tabX[c] + g.tabW * 0.5f, sp = tabPx;
        uiLabelC(achCatName(c), cx, g.tabY + g.tabH * 0.31f - 7.f * tabPx * 0.5f, tabPx, on ? UB_SEL : UB_PANEL);
        std::snprintf(b, sizeof b, "%d / %d", n, int(L.size()));
        const bool all = n == int(L.size());
        const float* sc = on ? UC::INK : all ? UC::ORANGE : UC::LILAC;
        drawTextC(b, cx, g.tabY + g.tabH * 0.71f - 7.f * sp * 0.5f, sp, sc[0], sc[1], sc[2], 1.f);
    }
    // Karten
    const std::vector<int> L = achList(achCat);
    const int pages = achPages(achCat);
    achPage = std::max(0, std::min(pages - 1, achPage));
    const float cardH = g.rowH - H * 0.014f, is = cardH * 0.74f, pad = (cardH - is) * 0.5f;
    float namePx = std::max(1.f, std::floor(H * 0.0048f));
    for (int i : L) namePx = std::min(namePx, fitPx(en ? ach::defs()[i].en : ach::defs()[i].de, (g.w - 3.f * pad - is - H * 0.018f) * 0.66f, namePx));  // auf der Seite alle gleich groß
    const float condPx = std::max(1.f, std::min(namePx, std::floor(H * 0.0044f)));
    for (int k = 0; k < ACH_PER_PAGE; ++k) {
        const int at = achPage * ACH_PER_PAGE + k;
        if (at >= int(L.size())) break;
        const int id = L[size_t(at)];
        const ach::Def& d = ach::defs()[id];
        const ach::Store::E& e = achv.e[id];
        const bool hide = d.cat == ach::C_HIDDEN && !e.done;
        const float x = g.x[k / ACH_ROWS], y = g.y + float(k % ACH_ROWS) * g.rowH;
        uiBox(x, y, g.w, cardH, UB_PANEL);  // ab 2.34 geschafft: Name orange, Platz violett
        slotBox(x + pad, y + pad, is, false, e.done);
        if (hide) { const float qp = std::floor(is / 11.f); drawTextShadowC("?", x + pad + is * 0.5f, y + pad + (is - 7.f * qp) * 0.5f, qp, 0.79f, 0.75f, 0.88f); }
        else {
            drawStack(d.icon, x + pad, y + pad, is);
            if (!e.done) uiBoxC(x + pad, y + pad, is, is, 0.224f, 0.180f, 0.333f, 0.62f);  // noch nicht geschafft: abgedunkelt
        }
        const float tx = x + 2.f * pad + is + H * 0.010f, tw = g.w - (tx - x) - pad - H * 0.008f;
        const char* name = hide ? "???" : (en ? d.en : d.de);
        // rechts oben: Datum bzw. Stand
        std::string right;
        const bool bar = !e.done && !hide && d.goal > 1.0;
        if (e.done) right = dateText((long long)e.when);
        else if (bar) { std::snprintf(b, sizeof b, "%ld / %ld", long(std::min(e.val, d.goal)), long(d.goal)); right = b; }
        const float rpx = fitPx(right.c_str(), tw * 0.30f, condPx), rw = right.empty() ? 0.f : textW(right.c_str(), rpx) + H * 0.02f;
        const float np = fitPx(name, tw - rw, namePx), ny = y + cardH * 0.13f;
        drawTextShadow(name, tx, ny, np, 1.f, e.done ? 0.62f : 0.96f, e.done ? 0.43f : 0.91f);
        if (!right.empty()) drawText(right.c_str(), tx + tw - textW(right.c_str(), rpx), ny + 7.f * (np - rpx) * 0.5f, rpx, 0.79f, 0.75f, 0.88f, 1.f);
        const std::string cond = hide ? "???" : (en ? d.condEn : d.condDe);
        // die Bedingung in der größten Schrift, mit der sie (samt Balken) in die Karte passt
        const float ly = ny + 7.f * namePx + H * 0.0095f, yb = y + cardH - H * 0.017f, room = (bar ? yb - H * 0.004f : y + cardH * 0.95f) - ly;
        std::vector<std::string> lines;
        float cpx = condPx, lh = 0.f;
        for (;; cpx -= 1.f) {  // (die Schrift gibt es nur in ganzen Bildpunkten)
            lines = wrapText(cond, std::max(8, int((tw + cpx) / (6.f * cpx))));
            lh = 8.5f * cpx;
            if (float(lines.size()) * lh <= room + cpx * 1.5f || cpx <= 1.f) break;
        }
        for (size_t i = 0; i < lines.size(); ++i) drawText(lines[i].c_str(), tx, ly + float(i) * lh, cpx, 0.79f, 0.75f, 0.88f, 1.f);
        if (bar) {
            rect(tx, yb, tw, H * 0.008f, 0.224f, 0.180f, 0.333f, 1.f);
            rect(tx, yb, tw * float(std::min(1.0, e.val / d.goal)), H * 0.008f, UC::ORANGE[0], UC::ORANGE[1], UC::ORANGE[2], 1.f);
        }
    }
    if (pages > 1) {
        auto arrow = [&](float x, bool left, bool on) { uiArrowBtn(x, g.navY, g.navS, left, on); };
        arrow(g.prevX, true, achPage > 0);
        arrow(g.nextX, false, achPage < pages - 1);
    }
}

void Game::achTap(float x, float y) {
    if (backArrowHit(x, y)) { onBack(); return; }
    const AchGeo g = achGeo();
    for (int c = 0; c < ach::CATS; ++c)
        if (x >= g.tabX[c] && x <= g.tabX[c] + g.tabW && y >= g.tabY && y <= g.tabY + g.tabH) { achSetCat(c); sfx.playFx(FX_CLICK, 0.5f); return; }
    const int pages = achPages(achCat);
    if (pages < 2 || y < g.navY || y > g.navY + g.navS) return;
    if (x >= g.prevX && x <= g.prevX + g.navS && achPage > 0) { --achPage; sfx.playFx(FX_CLICK, 0.5f); }
    else if (x >= g.nextX && x <= g.nextX + g.navS && achPage < pages - 1) { ++achPage; sfx.playFx(FX_CLICK, 0.5f); }
}
