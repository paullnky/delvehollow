#pragma once
// Inventar: 40 Plätze (die ersten 8 sind die Hotbar, dann 4 Reihen Rucksack), Stapel bis 128 (ab 1.61, vorher 64; Werkzeuge einzeln, mit Abnutzung),
// Stapel "in der Hand" für den Inventar-Bildschirm, Crafting-Gitter (2x2 bzw. 3x3) mit Ergebnis,
// dazu Speichern/Laden von Inventar und Öfen.
#include "Items.h"
#include "World.h"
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
    if (const int md = maxDurability(s.type)) {  // Werkzeuge und Rüstung (Rüstung: oben Amboss-Eigenschaften, unten Abnutzung)
        ArmorInfo ai;
        if (armorInfo(s.type, ai)) return s.count == 1 && armorWear(s.dmg) < md;
        if (isSword(s.type)) return s.count == 1 && swordWear(s.dmg) < md;  // obere Bits: Giftladungen
        return s.count == 1 && s.dmg < md;
    }
    return s.count <= stackMax(s.type);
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
    Stack craft[9];          // Crafting-Gitter (3x3, zeilenweise); bei craftSize 2 zählt nur die obere linke 2x2-Ecke
    Stack result;            // Ergebnis des Rezepts (bei mehreren Sätzen im Gitter entsprechend mehr)
    int resultSets = 0;      // so oft passt das Rezept gerade ins Gitter (je Zelle so viele Stück)
    Stack armor[4];          // getragene Rüstung: 0 Helm, 1 Brustpanzer, 2 Hose, 3 Stiefel
    Stack offhand;           // Zweithand links neben der Hotbar: nur Fackeln; leuchten dann rund um den Spieler
    // Rucksack (ab 1.35): eigener Platz neben der Rüstung. Liegt dort ein Rucksack, gibt es 32 weitere Plätze (so viele wie das
    // Inventar ohne Hotbar), die man über einen eigenen Bildschirm erreicht.
    static constexpr int BAG_SLOTS = 32;
    Stack backpack;
    Stack bag[BAG_SLOTS];
    Stack jewel;             // Schmuckplatz (ab 1.36): Bernsteinkette
    Stack jewel2;            // zweiter Kettenplatz (ab 1.44): Bernstein- oder Kreuzkette
    Stack jewel3;            // dritter Kettenplatz (ab 1.61, für die Federkette)
    Stack jewel4;            // vierter Kettenplatz (ab 1.67, für die Blitzkette)
    bool hasBag() const { return !backpack.empty() && backpack.type == BACKPACK; }
    bool bagEmpty() const { for (auto& s : bag) if (!s.empty()) return false; return true; }
    // Alles aus dem Inventar (ohne Hotbar) in den Rucksack bzw. zurück; was nicht passt, bleibt liegen
    static void moveAll(Stack* from, int nf, Stack* to, int nt) {
        for (int i = 0; i < nf; ++i) {
            Stack& s = from[i];
            if (s.empty()) continue;
            const int mx = stackMax(s.type);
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
    void allToBag() { moveAll(slots + HOTBAR_N, INV_SLOTS - HOTBAR_N, bag, BAG_SLOTS); }
    void allFromBag() { moveAll(bag, BAG_SLOTS, slots + HOTBAR_N, INV_SLOTS - HOTBAR_N); }
    // Zweithand: Fackel (warmes Licht) oder ab 1.55 Phantomfackel (hellblaues Licht)
    bool handLight() const { return !offhand.empty() && (offhand.type == TORCH || offhand.type == PHANTOM_TORCH); }
    float handLightKind() const { return !handLight() ? 0.f : (offhand.type == PHANTOM_TORCH ? 2.f : 1.f); }  // für u_hand.w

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
            if (a.empty() || !armorInfo(a.type, ai) || isIndestructible(a.type)) continue;  // Schattenrüstung (ab 1.52) hält ewig
            if (armorWear(a.dmg) + w >= ai.maxDur) { a = Stack(); broke = true; }
            else a.dmg = uint16_t(a.dmg + w);  // Abnutzung steigt in den unteren Bits, die Amboss-Bits bleiben
        }
        return broke;
    }
    bool anvilStation = false;  // ab 1.71: Herstellungsliste des Ambosses (nur Teile ab Diamant)
    int craftSize = 2;  // Crafting-Gitter: 2x2 im Inventar, 3x3 an der Werkbank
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
    int gridCountK(int k) const { int n = 0; for (auto& s : craft) if (keyMatch(s, k)) n += s.count; return n; }
    int extTotalK(int k) const { int n = 0; for (const Stack* s : ext) if (s && keyMatch(*s, k)) n += s->count; return n; }
    int haveK(int k) const { return totalK(k) + gridCountK(k) + extTotalK(k); }
    bool anvilMode = false;  // Amboss-Bildschirm: craft[0..4] (ab 1.52 fünf Felder) sind die Rüstungsteile/Werkzeuge, result das Schattenteil

    // Legt n Stück ab (erst auffüllen, dann freie Plätze). Gibt den Rest zurück, der nicht mehr passte.
    int add(uint8_t type, int n = 1, uint16_t dmg = 0) {  // dmg ab 1.67 (zweites Treppenmaterial)
        if (!validType(type)) return n;
        const int mx = stackMax(type);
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
        } else if (s.type == held.type && s.dmg == held.dmg && stackMax(s.type) > 1 && s.count < stackMax(s.type)) {
            int k = std::min(int(held.count), stackMax(s.type) - int(s.count));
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
        if (!held.empty() || s.empty() || stackMax(s.type) == 1 || s.count < 2) return false;
        int take = (int(s.count) + 1) / 2;
        held = Stack{s.type, uint8_t(take), s.dmg};  // ab 1.71 mit dmg (Holzart, zweites Material)
        s.count = uint8_t(s.count - take);
        return true;
    }

    bool canFit(const Stack& st) const {  // würde dieser Stapel noch ins Inventar passen?
        Inventory t = *this;
        return t.addStack(st);
    }

    // Ergebnis des Crafting-Gitters direkt ins Inventar nehmen (Zutaten werden verbraucht)
    bool craftTake() {
        if (result.empty() || !canFit(result)) return false;
        addStack(result);
        consumeSets(resultSets);
        updateResult();
        return true;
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
        if (held.type == out.type && held.dmg == out.dmg && stackMax(out.type) > 1 && held.count + out.count <= stackMax(out.type)) {
            held.count = uint8_t(held.count + out.count);
            out = Stack();
            return true;
        }
        return false;
    }

    // Ergebnis: das Rezept so oft, wie jede belegte Zelle Stück hat (z.B. 2 Bretter je Zelle -> 2 Werkbänke).
    // Begrenzt durch die Stapelgröße des Ergebnisses (Werkzeuge und Rüstung also einzeln).
    void updateResult() {
        if (anvilMode) {
            const Stack* in[ANVIL_IN] = {&craft[0], &craft[1], &craft[2], &craft[3], &craft[4], &craft[5], &craft[6]};  // ab 1.56 sechs, ab 1.67 sieben Felder
            result = forgeShadow(in);
            if (result.empty()) result = forgeShadowTool(in);  // ab 1.52 auch Werkzeuge und Schwerter
            resultSets = result.empty() ? 0 : 1;
            return;
        }
        {   // Schwert + Giftflasche (irgendwo im Gitter, sonst leer): vergiftetes Schwert mit 5 Ladungen
            const Stack* sword = nullptr;
            int bottles = 0, others = 0;
            for (int r = 0; r < craftSize; ++r)
                for (int c = 0; c < craftSize; ++c) {
                    const Stack& g = craft[r * 3 + c];
                    if (g.empty()) continue;
                    if (isSword(g.type) && !sword) sword = &g;
                    else if (g.type == POISON_BOTTLE) ++bottles;
                    else ++others;
                }
            if (sword && bottles == 1 && others == 0) {
                result = Stack{sword->type, 1, withPoison(sword->dmg, POISON_CHARGES)};
                resultSets = 1;
                return;
            }
        }
        result = matchRecipe(craft, craftSize);
        resultSets = 0;
        if (result.empty()) return;
        int sets = STACK_MAX;
        for (int r = 0; r < craftSize; ++r)
            for (int c = 0; c < craftSize; ++c) {
                const Stack& s = craft[r * 3 + c];
                if (!s.empty()) sets = std::min(sets, int(s.count));
            }
        sets = std::max(1, std::min(sets, std::max(1, stackMax(result.type) / int(result.count))));
        resultSets = sets;
        result.count = uint8_t(result.count * sets);
    }
    void consumeSets(int sets) {
        for (auto& s : craft) {
            if (s.empty()) continue;
            s.count = uint8_t(std::max(0, int(s.count) - sets));
            if (s.count == 0) s = Stack();
        }
    }

    // Ergebnis nehmen: je Zutat im Gitter wird ein Stück verbraucht
    bool takeResult() {
        if (result.empty()) return false;
        Stack r = result;
        if (!takeFrom(r)) return false;
        consumeSets(resultSets);
        updateResult();
        return true;
    }

    void returnCraft() {  // beim Schließen: Zutaten zurück ins Inventar (ist es voll, bleiben sie im Gitter)
        for (auto& s : craft) {
            if (s.empty()) continue;
            if (addStack(s)) s = Stack();
        }
        updateResult();
    }

    // Passen alle diese Stapel zusammen noch ins Inventar? (z.B. Inhalt einer Truhe, bevor man sie abbaut)
    bool canFitAll(const std::vector<Stack>& stacks) const {
        Inventory t = *this;
        for (const Stack& st : stacks)
            if (!t.addStack(st)) return false;
        return true;
    }

    int gridCount(uint8_t type) const {
        int n = 0;
        for (auto& s : craft) if (!s.empty() && s.type == type) n += s.count;
        return n;
    }

    // Wie viele Sätze dieses Rezepts sind höchstens auf einmal möglich (Zutaten und Stapelgröße des Ergebnisses)?
    int maxSets(const Recipe& rc) const {
        const int cap = std::max(1, stackMax(rc.out) / int(rc.n));
        int n = 0;
        while (n < cap && canCraft(rc, n + 1)) ++n;
        return n;
    }

    // Zutaten des Rezepts (sets-mal) mit Inventar + Gitter auflösen. Ab 1.49 gilt jede Holzart: Verlangt das Rezept Bretter
    // bzw. Holzstämme, wird die erste Holzart genommen, von der genug da ist (normal, Rubin, Palme, Nadelholz). Treppen
    // behalten ihr eigenes Holz. cells bekommt die tatsächlich benutzten Zutaten; false, wenn etwas fehlt.
    bool resolveCells(const Recipe& rc, int sets, uint8_t cells[9], uint16_t* cellDmg = nullptr) const {
        uint16_t cd[9];
        recipeCells(rc, cells, craftSize, cd);
        if (cellDmg) for (int i = 0; i < 9; ++i) cellDmg[i] = cd[i];
        int need[256] = {0};
        int needP[256] = {0};  // ab 1.73 Kunststoff je dmg
        for (int i = 0; i < 9; ++i) if (cells[i]) { if (cells[i] == PLASTIC) ++needP[cd[i] & 255]; else ++need[cells[i]]; }
        for (int d = 0; d < 256; ++d) if (needP[d] > 0 && needP[d] * sets > haveK(256 + d)) return false;
        auto avail = [&](uint8_t t) { return total(t) + gridCount(t) + extTotal(t); };
        // ab 1.56: Bretter, Treppen und Stufen behalten ihre Holzart (aus Rubinholz nur Rubinbretter usw., normale Bretter
        // nur aus normalen Stämmen); alles andere aus Holz darf weiterhin jede Holzart nehmen
        if (!isStairItem(rc.out) && !isPlanks(rc.out) && !isSlab(rc.out) && rc.out != WOOD_DOOR) {  // ab 1.71 auch Türen
            static const uint8_t FAM[2][6] = {{PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS}, {WOOD, RUBY_WOOD, PALM_LOG, SPRUCE_LOG, AZURE_LOG, GOLD_LOG}};
            for (const auto& fam : FAM) {
                const uint8_t base = fam[0];
                if (need[base] == 0) continue;
                bool one = false;
                for (uint8_t m : fam) {
                    if ((need[base] + (m == base ? 0 : need[m])) * sets > avail(m)) continue;
                    if (m != base) {
                        for (int i = 0; i < 9; ++i) if (cells[i] == base) cells[i] = m;
                        need[m] += need[base];
                        need[base] = 0;
                    }
                    one = true;
                    break;
                }
                if (one) continue;
                // ab 1.69: reicht keine Holzart allein, werden die Holzarten gemischt (Zelle für Zelle)
                int left[6];
                for (int k = 0; k < 6; ++k) left[k] = avail(fam[k]) - (fam[k] == base ? 0 : need[fam[k]] * sets);
                bool ok = true;
                for (int i = 0; i < 9 && ok; ++i) {
                    if (cells[i] != base) continue;
                    ok = false;
                    for (int k = 0; k < 6; ++k)
                        if (left[k] >= sets) { left[k] -= sets; cells[i] = fam[k]; ok = true; break; }
                }
                if (!ok) return false;
                for (int k = 0; k < 6; ++k) need[fam[k]] = 0;  // schon geprüft
                for (int i = 0; i < 9; ++i) for (int k = 0; k < 6; ++k) if (cells[i] == fam[k]) ++need[fam[k]];
            }
        }
        for (int t = 1; t < 256; ++t)
            if (t != PLASTIC && need[t] > 0 && need[t] * sets > avail(uint8_t(t))) return false;
        return true;
    }
    // Reichen die Zutaten (Inventar + Gitter) für dieses Rezept (sets-mal)?
    bool canCraft(const Recipe& rc, int sets = 1) const {
        if (!recipeFits(rc, craftSize)) return false;  // z.B. Werkzeuge brauchen die Werkbank (3x3)
        if (anvilItem(rc.out) != anvilStation) return false;  // ab 1.71: Diamant, Sondererze und Schatten nur am Amboss, dort nur sie
        uint8_t cells[9];
        return resolveCells(rc, sets, cells);
    }

    // Rezeptbuch: legt die Zutaten des Rezepts automatisch ins Crafting-Gitter (sets Sätze: je Zelle so viele Stück)
    bool fillRecipe(const Recipe& rc, int sets = 1) {
        if (sets < 1 || !canCraft(rc, sets)) return false;
        uint8_t cells[9];
        uint16_t cdm[9];
        resolveCells(rc, sets, cells, cdm);  // welche Holzart genommen wird (Gitter zählt mit, darum vor dem Leeren)
        returnCraft();  // Gitter erst leeren
        for (auto& s : craft) if (!s.empty()) return false;  // Inventar voll: Zutaten konnten nicht zurück
        for (int i = 0; i < 9; ++i) {
            if (!cells[i]) continue;
            int want = sets;
            const uint16_t wd = cells[i] == PLASTIC ? cdm[i] : uint16_t(0);  // ab 1.73: Kunststoff nur in Form und Farbe des Rezepts
            for (auto& s : slots) {
                if (want == 0) break;
                if (s.empty() || s.type != cells[i] || (cells[i] == PLASTIC && s.dmg != wd)) continue;
                const int k = std::min(want, int(s.count));
                s.count = uint8_t(s.count - k);
                if (s.count == 0) s = Stack();
                want -= k;
            }
            for (Stack* sp : ext) {  // ab 1.62: Rest aus den Truhen neben der Werkbank
                if (want == 0) break;
                if (!sp || sp->empty() || sp->type != cells[i] || (cells[i] == PLASTIC && sp->dmg != wd)) continue;
                const int k = std::min(want, int(sp->count));
                sp->count = uint8_t(sp->count - k);
                if (sp->count == 0) *sp = Stack();
                want -= k;
            }
            craft[i] = Stack{cells[i], uint8_t(sets - want), wd};
            if (want > 0) { returnCraft(); return false; }  // sollte nach canCraft nicht vorkommen
        }
        updateResult();
        return true;
    }

    // Rezeptbuch, grüner Haken: Rezept sets-mal sofort herstellen und das Ergebnis ins Inventar legen.
    // Die Zutaten kommen aus dem Inventar (das Gitter wird vorher geleert). Passt das Ergebnis nicht hinein, passiert nichts.
    bool craftDirect(const Recipe& rc, int sets) {
        if (!fillRecipe(rc, sets)) return false;
        if (craftTake()) return true;
        returnCraft();  // Ergebnis passte nicht ins Inventar: Zutaten zurück
        return false;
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

// Grabsteine: 48 Plätze (6 Reihen à 8), entstehen beim Tod und nehmen alle Sachen des Spielers auf; gespeichert je Blockposition
constexpr int GRAVE_SLOTS = 48;
struct Grave { Stack slots[GRAVE_SLOTS]; };
using GraveMap = std::map<std::array<int, 3>, Grave>;

inline void serializeGraves(std::vector<uint8_t>& out, const GraveMap& m) {
    putU32(out, uint32_t(m.size()));
    for (auto& kv : m) {
        for (int i = 0; i < 3; ++i) putU32(out, uint32_t(kv.first[i]));
        for (auto& st : kv.second.slots) putStack(out, st);
    }
}
inline bool deserializeGraves(const uint8_t*& p, const uint8_t* e, GraveMap& m) {
    uint32_t n;
    if (!getU32(p, e, n) || n > 10000) return false;
    GraveMap tmp;
    for (uint32_t k = 0; k < n; ++k) {
        std::array<int, 3> key{};
        for (int i = 0; i < 3; ++i) { uint32_t u; if (!getU32(p, e, u)) return false; key[i] = int(u); }
        Grave g;
        for (auto& st : g.slots) if (!getStack(p, e, st)) return false;
        tmp[key] = g;
    }
    m = tmp;
    return true;
}
