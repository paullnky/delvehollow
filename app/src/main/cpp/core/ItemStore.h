#pragma once
// Inventar: 40 Plätze (die ersten 8 sind die Hotbar, dann 4 Reihen Rucksack), Stapel bis 128 (ab 1.61, vorher 64; Werkzeuge einzeln, mit Abnutzung),
// Stapel "in der Hand" für den Inventar-Bildschirm, Crafting-Gitter (2x2 bzw. 3x3) mit Ergebnis,
// dazu Speichern/Laden von Inventar und Öfen.
#include "Items.h"
#include "BlockWorld.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <vector>

constexpr int HOTBAR_N = 8, INV_ROWS = 5, INV_SLOTS = HOTBAR_N * INV_ROWS;
// Spielstände bis 1.17 hatten 32 Plätze; die ersten 32 stehen weiter an der alten Stelle, die übrigen in einem Zusatzblock
constexpr int INV_BASE_SLOTS = 32;
static_assert(INV_SLOTS >= INV_BASE_SLOTS, "Inventar kleiner als im alten Spielstand");

inline bool validStack(const Stack& s) {
    if (s.empty()) return true;
    if (!validType(s.type)) return false;
    if (s.type == FURNITURE && !validFurnDmg(s.dmg)) return false;  // ab 1.69
    if (s.type == PLASTIC && !validPlasticDmg(s.dmg)) return false;  // ab 1.73
    if (s.type == BALLOON && s.dmg != 0 && !isRaftDmg(s.dmg)) return false;  // ab 1.74 Floß
    if (const int md = maxDurability(s.type)) {  // Werkzeuge und Rüstung (Rüstung: oben Amboss-Eigenschaften, unten Abnutzung)
        ArmorInfo ai;
        if (armorInfo(s.type, ai)) return s.count == 1 && armorWear(s.dmg) < md;
        if (isSword(s.type)) return s.count == 1 && swordWear(s.dmg) < md;  // obere Bits: Giftladungen
        return s.count == 1 && s.dmg < md;
    }
    if (s.type == XITEM && !validXDmg(s.dmg)) return false;  // ab 1.75
    return s.count <= stackMax(s.type, s.dmg);
}
inline void putStack(std::vector<uint8_t>& out, const Stack& s) {
    bool e = s.empty();
    out.push_back(e ? uint8_t(AIR) : s.type);
    out.push_back(e ? uint8_t(0) : s.count);
    uint16_t d = e ? uint16_t(0) : s.dmg;
    out.push_back(uint8_t(d & 0xFF));
    out.push_back(uint8_t(d >> 8));
}
inline bool getStack(const uint8_t*& p, const uint8_t* e, Stack& s) {
    if (e - p < 4) return false;
    Stack t{p[0], p[1], uint16_t(p[2] | (p[3] << 8))};
    if (t.type == PLASTIC && (t.dmg >> 4) == PF_PHLAMP) t.dmg = plasticDmg(PF_LAMP, t.dmg & 15);  // ab 1.75: Phantomlampen werden normale Lampen
    if (t.type == XITEM && t.dmg == 0) t = Stack();  // ab 1.75: die Kletterkrallen gibt es nicht mehr
    if (t.type == XITEM && t.dmg == XI_SILK) t = Stack{CHITIN, t.count, 0};  // ab 1.76: aus Spinnenseide wird Chitin
    // ab 1.82: das Bleichsalz aus 1.81 ist jetzt Salz (früher weißer Marmor); seine Treppe und Stufe die Salztreppe bzw. -stufe
    if (t.type == XITEM && t.dmg == XI_SALT) t = Stack{MARBLE, t.count, 0};
    if (t.type == XITEM && t.dmg == XI_LOCKPICK_REMOVED) t = Stack();  // ab 2.09: den Dietrich gibt es nicht mehr
    // (bis 1.88 wurden hier auch Bleichsalztreppe und -stufe umgewandelt; ab 1.89 tragen diese Formen das Rostholz)
    if (t.type == ACCESSORY && !accKindValid(t.dmg)) t = Stack();  // ab 1.96 auch das entfernte Grubenlicht, ab 1.99 der Böenkristall  // ab 1.89 gibt es keine Asche mehr (ID 232, Zusatzwert 0); ab 1.95 tragen gültige Werte die Accessoires
    // bis 1.68 verschwanden hier Kakteen (ID 18); ab 1.69 trägt die 18 die Möbel
    // ab 1.59 tragen 116 (früher Goldschwert) und 128/129 (Pinguinfleisch aus 1.29) Glasscheibe, Zaun und Zauntor
    if (!validStack(t)) return false;
    p += 4;
    s = t.empty() ? Stack() : t;
    return true;
}

struct Inventory {
    Stack slots[INV_SLOTS];  // 0..7 = Hotbar
    Stack held;              // Stapel in der Hand
    Stack armor[4];          // getragene Rüstung: 0 Helm, 1 Brustpanzer, 2 Hose, 3 Stiefel
    Stack offhand;           // Zweithand links neben der Hotbar: nur Fackeln; leuchten dann rund um den Spieler
    // Rucksack (ab 1.35): eigener Platz neben der Rüstung. Liegt dort ein Rucksack, gibt es 32 weitere Plätze (so viele wie das
    // Inventar ohne Hotbar), die man über einen eigenen Bildschirm erreicht.
    static constexpr int BAG_SLOTS = 32;
    Stack backpack;
    Stack bag[BAG_SLOTS];
    // ab 1.95 acht Accessoire-Plätze neben der Rüstung (zwei Spalten zu je vier, von oben nach unten). Sie ersetzen die früheren
    // Kettenplätze: acc[0..3] stehen im Spielstand dort, wo bis 1.94 die vier Ketten lagen (Zusatzblöcke A, C, G, J), acc[4] und
    // acc[5] dort, wo Spinnen- und Schwefelkette lagen (Block Q), acc[6] und acc[7] im neuen Block T.
    static constexpr int ACC_SLOTS = 8;
    Stack acc[ACC_SLOTS];
    bool hasBag() const { return !backpack.empty() && backpack.type == BACKPACK; }
    bool bagEmpty() const { for (auto& s : bag) if (!s.empty()) return false; return true; }
    // Alles aus dem Inventar (ohne Hotbar) in den Rucksack bzw. zurück; was nicht passt, bleibt liegen
    // ab 1.95 Favoriten: je Inventarplatz ein Stern; favorisierte Stapel bleiben beim Einlagern, Schnellstapeln und Sortieren liegen
    bool fav[INV_SLOTS] = {};
    void clearEmptyFav() { for (int i = 0; i < INV_SLOTS; ++i) if (slots[i].empty()) fav[i] = false; }
    static void moveAll(Stack* from, int nf, Stack* to, int nt, const bool* skip = nullptr) {  // skip: ab 1.95 Favoriten bleiben
        for (int i = 0; i < nf; ++i) {
            Stack& s = from[i];
            if (s.empty() || (skip && skip[i])) continue;
            const int mx = stackMax(s.type, s.dmg);
            if (mx > 1)  // erst auffüllen
                for (int j = 0; j < nt && s.count > 0; ++j)
                    if (!to[j].empty() && to[j].type == s.type && to[j].dmg == s.dmg && to[j].count < mx) {
                        const int k = std::min(int(s.count), mx - int(to[j].count));
                        to[j].count = uint8_t(to[j].count + k);
                        s.count = uint8_t(s.count - k);
                    }
            if (s.count == 0) { s = Stack(); continue; }
            for (int j = 0; j < nt; ++j)
                if (to[j].empty()) { to[j] = s; s = Stack(); break; }
        }
    }
    void allToBag() { moveAll(slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, bag, BAG_SLOTS, fav + HOTBAR_N); }
    void allFromBag() { moveAll(bag, BAG_SLOTS, slots + HOTBAR_N, INV_SLOTS - HOTBAR_N); }
    // Zweithand: Fackel (warmes Licht) oder ab 1.55 Phantomfackel (hellblaues Licht)
    static bool offhandOk(const Stack& st) { return st.type == TORCH || st.type == PHANTOM_TORCH || (st.type == XITEM && st.dmg == XI_SULFUR_TORCH); }  // ab 1.82 auch die Schwefelfackel
    bool handLight() const { return !offhand.empty() && offhandOk(offhand); }
    float handLightKind() const { return !handLight() ? 0.f : (offhand.type == PHANTOM_TORCH ? 2.f : (offhand.type == XITEM ? 3.f : 1.f)); }  // für u_hand.w (3: hellgrün)

    int armorPoints() const {
        int p = 0;
        ArmorInfo ai;
        for (auto& a : armor) if (!a.empty() && armorInfo(a.type, ai)) p += ai.points;
        return p;
    }
    // Rüstung nutzt sich bei Schaden ab (je Teil 1 pro angefangene 4 Schadenspunkte). true = ein Teil ist zerbrochen
    bool wearArmor(float damage) {
        bool broke = false;
        const int w = std::max(1, int(damage / 4.f));
        for (auto& a : armor) {
            ArmorInfo ai;
            if (a.empty() || !armorInfo(a.type, ai) || (a.dmg & ARMOR_UNBREAKABLE)) continue;  // ab 1.85 nur noch nach dem Sieg über den Basaltkönig unzerstörbar
            if (armorWear(a.dmg) + w >= ai.maxDur) { a = Stack(); broke = true; }
            else a.dmg = uint16_t(a.dmg + w);  // Abnutzung steigt in den unteren Bits, die Amboss-Bits bleiben
        }
        return broke;
    }
    bool anvilStation = false;  // ab 1.71: Herstellungsliste des Ambosses (nur Teile ab Diamant)
    bool atTable = false;  // ab 1.74 an der Werkbank bzw. am Amboss (Rezepte mit table nur dort; vorher das 3x3-Gitter)
    // ab 1.62: Truhenplätze im Umkreis der Werkbank (nur solange sie offen ist). Das Rezeptbuch nimmt fehlende Zutaten von dort.
    std::vector<Stack*> ext;
    int extTotal(uint8_t type) const {
        int n = 0;
        for (const Stack* s : ext) if (s && !s->empty() && s->type == type) n += s->count;
        return n;
    }
    // ab 1.73 nach Zutat-Schlüssel (Kunststoff nach Form und Farbe, siehe ingKey)
    static bool keyMatch(const Stack& s, int k) { return !s.empty() && ingKey(s.type, s.dmg) == k; }
    int totalK(int k) const { int n = 0; for (auto& s : slots) if (keyMatch(s, k)) n += s.count; return n; }
    int extTotalK(int k) const { int n = 0; for (const Stack* s : ext) if (s && keyMatch(*s, k)) n += s->count; return n; }
    int haveK(int k) const { return totalK(k) + extTotalK(k); }

    // Legt n Stück ab (erst auffüllen, dann freie Plätze). Gibt den Rest zurück, der nicht mehr passte.
    int add(uint8_t type, int n = 1, uint16_t dmg = 0) {  // dmg ab 1.67 (zweites Treppenmaterial)
        if (!validType(type)) return n;
        const int mx = stackMax(type, dmg);
        for (auto& s : slots) {
            if (n <= 0) return 0;
            if (!s.empty() && s.type == type && s.dmg == dmg && s.count < mx) {
                int k = std::min(n, mx - int(s.count));
                s.count = uint8_t(s.count + k);
                n -= k;
            }
        }
        for (auto& s : slots) {
            if (n <= 0) return 0;
            if (s.empty()) {
                int k = std::min(n, mx);
                s = Stack{type, uint8_t(k), dmg};
                n -= k;
            }
        }
        return n;
    }

    // Legt einen ganzen Stapel ab (Werkzeuge behalten ihre Abnutzung). true = alles untergebracht
    bool addStack(const Stack& st) {
        if (st.empty()) return true;
        if (maxDurability(st.type) > 0) {  // Werkzeug/Rüstung: einzeln, Abnutzung bleibt erhalten
            for (auto& s : slots)
                if (s.empty()) { s = st; return true; }
            return false;
        }
        return add(st.type, st.count, st.dmg) == 0;  // ab 1.67 mit dmg (zweites Treppenmaterial)
    }

    bool consume(int i) {  // einen Block aus Platz i verbrauchen
        Stack& s = slots[i];
        if (s.empty()) return false;
        if (--s.count == 0) s = Stack();
        return true;
    }

    // Antippen eines Platzes im Inventar-Bildschirm: aufnehmen / ablegen / zusammenführen / tauschen
    void tapStack(Stack& s) {
        // ab 1.71 (ohne Crafting-Gitter): Giftflasche auf ein Schwert legen vergiftet es mit 5 Ladungen, die Flasche ist verbraucht
        if (!held.empty() && held.type == POISON_BOTTLE && !s.empty() && isSword(s.type) && swordPoison(s.dmg) < POISON_CHARGES) {
            s.dmg = withPoison(s.dmg, POISON_CHARGES);
            if (--held.count == 0) held = Stack();
            return;
        }
        if (held.empty()) {
            if (!s.empty()) { held = s; s = Stack(); }
        } else if (s.empty()) {
            s = held;
            held = Stack();
        } else if (s.type == held.type && s.dmg == held.dmg && stackMax(s.type, s.dmg) > 1 && s.count < stackMax(s.type, s.dmg)) {
            int k = std::min(int(held.count), stackMax(s.type, s.dmg) - int(s.count));
            s.count = uint8_t(s.count + k);
            held.count = uint8_t(held.count - k);
            if (held.count == 0) held = Stack();
        } else {
            std::swap(s, held);
        }
    }
    void tap(int i) { tapStack(slots[i]); }

    // ---- Bedienung per Finger ----
    // Stapel ziehen = aufnehmen und per Loslassen auf einem Platz ablegen (tapStack: ablegen/zusammenführen/tauschen).
    // Doppeltippen auf einen Stapel teilt ihn: die halbe Menge (aufgerundet) kommt in die Hand, der Rest bleibt liegen.
    bool splitHalf(Stack& s) {
        if (!held.empty() || s.empty() || stackMax(s.type, s.dmg) == 1 || s.count < 2) return false;
        int take = (int(s.count) + 1) / 2;
        held = Stack{s.type, uint8_t(take), s.dmg};  // ab 1.71 mit dmg (Holzart, zweites Material)
        s.count = uint8_t(s.count - take);
        return true;
    }

    bool canFit(const Stack& st) const {  // würde dieser Stapel noch ins Inventar passen?
        Inventory t = *this;
        return t.addStack(st);
    }

    // Inhalt eines Ausgabeplatzes (z.B. Ofen) ins Inventar nehmen
    bool takeToInventory(Stack& out) {
        if (out.empty() || !canFit(out)) return false;
        addStack(out);
        out = Stack();
        return true;
    }

    // Ausgabeplatz (Crafting-Ergebnis, Ofen-Ausgabe): nur entnehmen, wenn die Hand leer ist oder dasselbe hält
    bool takeFrom(Stack& out) {
        if (out.empty()) return false;
        if (held.empty()) { held = out; out = Stack(); return true; }
        if (held.type == out.type && held.dmg == out.dmg && stackMax(out.type, out.dmg) > 1 && held.count + out.count <= stackMax(out.type, out.dmg)) {
            held.count = uint8_t(held.count + out.count);
            out = Stack();
            return true;
        }
        return false;
    }

    // Passen alle diese Stapel zusammen noch ins Inventar? (z.B. Inhalt einer Truhe, bevor man sie abbaut)
    bool canFitAll(const std::vector<Stack>& stacks) const {
        Inventory t = *this;
        for (const Stack& st : stacks)
            if (!t.addStack(st)) return false;
        return true;
    }

    // Wie viele Sätze dieses Rezepts sind höchstens auf einmal möglich (Zutaten und Stapelgröße des Ergebnisses)?
    int maxSets(const Recipe& rc) const {
        const int cap = std::max(1, stackMax(rc.out, rc.outDmg) / int(rc.n));
        int n = 0;
        while (n < cap && canCraft(rc, n + 1)) ++n;
        return n;
    }

    // ab 1.74 (ohne Gitter): Zutaten des Rezepts (sets-mal) aus Inventar und Truhen neben der Werkbank auflösen. Verlangt das
    // Rezept Bretter bzw. Holzstämme, gilt jede Holzart: zuerst eine, von der allein genug da ist (normal, Rubin, Palme, Nadelholz,
    // Azur, Gold), sonst gemischt. Bretter, Treppen, Stufen und Türen behalten ihre Holzart. use bekommt, was genommen wird.
    struct Take { uint8_t t; uint16_t d; int n; };
    int availK(int k) const { return k >= 256 ? haveK(k) : total(uint8_t(k)) + extTotal(uint8_t(k)); }
    bool resolve(const Recipe& rc, int sets, std::vector<Take>* use = nullptr) const {
        if (sets < 1) return false;
        int need[ING_KEYS] = {0};
        for (const Ing& i : rc.ing) need[ingKey(i.t, i.d)] += int(i.n) * sets;
        if (!isStairItem(rc.out) && !isPlanks(rc.out) && !isSlabItem(rc.out) && rc.out != WOOD_DOOR && !(rc.out == BALLOON && rc.outDmg != 0)) {  // ab 1.74 Floß: Holz seiner Art
            static const uint8_t FAM[2][7] = {{PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS}, {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG, RUST_LOG}};  // ab 1.89 mit Rostholz
            for (const auto& fam : FAM) {
                const int want = need[fam[0]];
                if (want == 0) continue;
                need[fam[0]] = 0;
                int left[7];
                for (int k = 0; k < 7; ++k) left[k] = availK(fam[k]) - need[fam[k]];
                int pick = -1;
                for (int k = 0; k < 7 && pick < 0; ++k) if (left[k] >= want) pick = k;
                if (pick >= 0) { need[fam[pick]] += want; continue; }
                int rest = want;  // keine Holzart reicht allein: mischen
                for (int k = 0; k < 7 && rest > 0; ++k) { const int t = std::min(rest, std::max(0, left[k])); need[fam[k]] += t; rest -= t; }
                if (rest > 0) return false;
            }
        }
        if (rc.out == PLASTIC && plasticForm(rc.outDmg) == PF_LAMP && need[TORCH] > 0) {  // ab 1.75: Lampe mit normaler oder Phantomfackel
            const int want = need[TORCH];
            const int fromT = std::min(want, std::max(0, availK(TORCH)));
            need[TORCH] = fromT; need[PHANTOM_TORCH] += want - fromT;
        }
        for (int k = 1; k < ING_KEYS; ++k) {
            if (need[k] <= 0) continue;
            if (need[k] > availK(k)) return false;
            if (use) use->push_back(Take{ingType(k), ingDmg(k), need[k]});
        }
        return true;
    }
    // Reichen die Zutaten (Inventar + Truhen) für dieses Rezept (sets-mal), und ist man am richtigen Ort?
    bool canCraft(const Recipe& rc, int sets = 1) const {
        if (rc.table && !atTable) return false;  // z.B. Werkzeuge brauchen die Werkbank
        if (anvilItem(rc.out) != anvilStation) return false;  // ab 1.71: Diamant, Edelsteine und Schatten nur am Amboss, dort nur sie
        if (int(rc.n) * sets > stackMax(rc.out, rc.outDmg) && sets > 1) return false;
        return resolve(rc, sets);
    }
    // n Stück der Zutat (Kunststoff nach dmg) nehmen: erst aus dem Inventar, dann (wenn erlaubt) aus den Truhen. Gibt den Rest zurück.
    int takeK(int k, int n, bool fromExt) {
        for (auto& s : slots) {
            if (n == 0) return 0;
            if (!keyMatch(s, k)) continue;
            const int t = std::min(n, int(s.count));
            s.count = uint8_t(s.count - t); n -= t;
            if (s.count == 0) s = Stack();
        }
        if (fromExt)
            for (Stack* sp : ext) {
                if (n == 0) return 0;
                if (!sp || !keyMatch(*sp, k)) continue;
                const int t = std::min(n, int(sp->count));
                sp->count = uint8_t(sp->count - t); n -= t;
                if (sp->count == 0) *sp = Stack();
            }
        return n;
    }
    // Rezeptbuch, grüner Haken: Rezept sets-mal herstellen und das Ergebnis ins Inventar legen. Passt es nicht hinein
    // (auch nachdem die Zutaten weg sind), passiert nichts.
    bool craftDirect(const Recipe& rc, int sets) {
        std::vector<Take> use;
        if (!canCraft(rc, sets) || !resolve(rc, sets, &use)) return false;
        const Stack res{rc.out, uint8_t(int(rc.n) * sets), rc.outDmg};
        {   // Probe nur mit den eigenen Plätzen (Truhen bleiben unberührt)
            Inventory t;
            for (int i = 0; i < INV_SLOTS; ++i) t.slots[i] = slots[i];
            for (const Take& u : use) t.takeK(ingKey(u.t, u.d), u.n, false);
            if (!t.addStack(res)) return false;
        }
        for (const Take& u : use) takeK(ingKey(u.t, u.d), u.n, true);
        addStack(res);
        return true;
    }

    void trashHeld() { held = Stack(); }

    void closeHeld() {  // Stapel aus der Hand zurücklegen (passt er nicht, bleibt er in der Hand: nichts geht verloren)
        if (held.empty()) return;
        if (addStack(held)) held = Stack();
    }

    int total(uint8_t type) const {
        int n = 0;
        for (auto& s : slots) if (!s.empty() && s.type == type) n += s.count;
        return n;
    }

    void serialize(std::vector<uint8_t>& out) const {  // die ersten 32 Plätze (altes Format)
        for (int i = 0; i < INV_BASE_SLOTS; ++i) putStack(out, slots[i]);
    }
    void serializeExtra(std::vector<uint8_t>& out) const {  // Plätze ab 32 (Zusatzblock)
        for (int i = INV_BASE_SLOTS; i < INV_SLOTS; ++i) putStack(out, slots[i]);
    }
    bool deserializeExtra(const uint8_t*& p, const uint8_t* e) {
        Stack tmp[INV_SLOTS - INV_BASE_SLOTS];
        for (auto& st : tmp) if (!getStack(p, e, st)) return false;
        for (int i = INV_BASE_SLOTS; i < INV_SLOTS; ++i) slots[i] = tmp[i - INV_BASE_SLOTS];
        return true;
    }

    // legacy = altes Format mit 2 Bytes je Platz (ohne Abnutzung). Nur gültige Daten werden übernommen.
    static bool deserialize(const uint8_t*& p, const uint8_t* e, Inventory& inv, bool legacy = false) {
        Inventory tmp;
        if (legacy) {
            if (e - p < INV_BASE_SLOTS * 2) return false;
            for (int i = 0; i < INV_BASE_SLOTS; ++i) {
                Stack t{p[i * 2], p[i * 2 + 1], 0};
                if (!validStack(t)) return false;
                if (!t.empty()) tmp.slots[i] = t;
            }
            p += INV_BASE_SLOTS * 2;
        } else {
            for (int i = 0; i < INV_BASE_SLOTS; ++i)
                if (!getStack(p, e, tmp.slots[i])) return false;
        }
        inv = tmp;
        return true;
    }
};

// Öfen werden je Blockposition gespeichert
using FurnaceMap = std::map<std::array<int, 3>, Furnace>;

inline void serializeFurnaces(std::vector<uint8_t>& out, const FurnaceMap& m) {
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        putStack(out, kv.second.in); putStack(out, kv.second.fuel); putStack(out, kv.second.out);
        putF32(out, kv.second.burn); putF32(out, kv.second.burnMax); putF32(out, kv.second.cook);
    }
}

inline bool deserializeFurnaces(const uint8_t*& p, const uint8_t* e, FurnaceMap& m) {
    uint32_t n;
    if (!getU32(p, e, n) || n > 10000) return false;
    FurnaceMap tmp;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Furnace f;
        if (!getStack(p, e, f.in) || !getStack(p, e, f.fuel) || !getStack(p, e, f.out)) return false;
        if (!getF32(p, e, f.burn) || !getF32(p, e, f.burnMax) || !getF32(p, e, f.cook)) return false;
        if (!(f.burn >= 0.f && f.burn < 1e5f && f.burnMax > 0.f && f.burnMax < 1e5f && f.cook >= 0.f && f.cook < 100.f)) return false;
        tmp[key] = f;
    }
    m = tmp;
    return true;
}

// Recycler (ab 1.38), je Blockposition
using RecyclerMap = std::map<std::array<int, 3>, Recycler>;
inline void serializeRecyclers(std::vector<uint8_t>& out, const RecyclerMap& m) {
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        const Recycler& r = kv.second;
        for (const Stack& st : r.in) putStack(out, st);
        for (const Stack& st : r.out) putStack(out, st);
        putStack(out, r.fuel);
        putF32(out, r.work);
        out.push_back(uint8_t(r.job < 0 ? 255 : r.job));
        out.push_back(uint8_t(r.paid ? 1 : 0));
    }
}
inline bool deserializeRecyclers(const uint8_t*& p, const uint8_t* e, RecyclerMap& m) {
    uint32_t n;
    if (!getU32(p, e, n) || n > 10000) return false;
    RecyclerMap tmp;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Recycler r;
        for (Stack& st : r.in) if (!getStack(p, e, st)) return false;
        for (Stack& st : r.out) if (!getStack(p, e, st)) return false;
        if (!getStack(p, e, r.fuel) || !getF32(p, e, r.work) || e - p < 2) return false;
        r.job = p[0] < Recycler::IN ? int(p[0]) : -1;
        r.paid = p[1] != 0;
        p += 2;
        if (!(r.work >= 0.f && r.work <= RECYCLE_TIME)) r.work = 0.f;
        tmp[key] = r;
    }
    m = tmp;
    return true;
}

// Truhen: ab 1.52 32 Plätze (4 Reihen à 8, vorher 24), gespeichert je Blockposition. Die ersten 24 stehen wie bisher im
// Truhenblock (ältere Versionen lesen ihn weiter), die vierte Reihe in einem eigenen Zusatzblock (FCXD).
constexpr int CHEST_SLOTS = 32, CHEST_SLOTS_OLD = 24;
struct Chest { Stack slots[CHEST_SLOTS]; };
using ChestMap = std::map<std::array<int, 3>, Chest>;

inline void serializeChests(std::vector<uint8_t>& out, const ChestMap& m) {
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        for (int s = 0; s < CHEST_SLOTS_OLD; ++s) putStack(out, kv.second.slots[s]);
    }
}
inline void serializeChestsExtra(std::vector<uint8_t>& out, const ChestMap& m) {
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        for (int s = CHEST_SLOTS_OLD; s < CHEST_SLOTS; ++s) putStack(out, kv.second.slots[s]);
    }
}
inline bool deserializeChestsExtra(const uint8_t*& p, const uint8_t* e, ChestMap& m) {
    uint32_t n;
    if (!getU32(p, e, n) || n > 10000) return false;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Stack ex[CHEST_SLOTS - CHEST_SLOTS_OLD];
        for (auto& st : ex) if (!getStack(p, e, st)) return false;
        auto it = m.find(key);
        if (it != m.end()) for (int s = 0; s < CHEST_SLOTS - CHEST_SLOTS_OLD; ++s) it->second.slots[CHEST_SLOTS_OLD + s] = ex[s];
    }
    return true;
}

inline bool deserializeChests(const uint8_t*& p, const uint8_t* e, ChestMap& m) {
    uint32_t n;
    if (!getU32(p, e, n) || n > 10000) return false;
    ChestMap tmp;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Chest c;
        for (int s = 0; s < CHEST_SLOTS_OLD; ++s) if (!getStack(p, e, c.slots[s])) return false;
        tmp[key] = c;
    }
    m = tmp;
    return true;
}

// Grabsteine: entstehen beim Tod und nehmen alle Sachen des Spielers auf; gespeichert je Blockposition
// ab 2.32: 96 Plätze (16 x 6), genug für alles, was man tragen kann: Inventar 40, Rucksack 32, Rüstung 4, Ketten 8, Zweithand,
// Rucksack selbst und den Stapel in der Hand (87). Bis 2.31: 48 Plätze, der Rest kam in einen zweiten Grabstein darüber.
constexpr int GRAVE_SLOTS = 96;
constexpr int GRAVE_SLOTS_OLD = 48;      // Spielstände bis 2.31
constexpr uint32_t GRAVE_FMT2 = 0xF6A2E002u;  // ab 2.32: Kennung vor der Anzahl der Plätze je Grabstein
struct Grave { Stack slots[GRAVE_SLOTS]; };
using GraveMap = std::map<std::array<int, 3>, Grave>;

inline void serializeGraves(std::vector<uint8_t>& out, const GraveMap& m) {
    putU32(out, GRAVE_FMT2);  // ab 2.32: Kennung und Plätze je Grabstein (bis 2.31 stand hier gleich die Anzahl, je 48 Plätze)
    putU32(out, uint32_t(GRAVE_SLOTS));
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        for (auto& st : kv.second.slots) putStack(out, st);
    }
}
inline bool deserializeGraves(const uint8_t*& p, const uint8_t* e, GraveMap& m) {
    uint32_t n, per = GRAVE_SLOTS_OLD;
    if (!getU32(p, e, n)) return false;
    if (n == GRAVE_FMT2) { if (!getU32(p, e, per) || per == 0 || per > 4096 || !getU32(p, e, n)) return false; }
    if (n > 10000) return false;
    GraveMap tmp;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Grave g;
        for (uint32_t i = 0; i < per; ++i) {
            Stack st;
            if (!getStack(p, e, st)) return false;
            if (i < uint32_t(GRAVE_SLOTS)) g.slots[i] = st;
        }
        tmp[key] = g;
    }
    m = tmp;
    return true;
}
