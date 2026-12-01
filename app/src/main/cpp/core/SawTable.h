#pragma once
// ab 1.69: Sägetisch. Eigener Bildschirm ohne Crafting-Gitter: links alle Möbel (Art x Holz), rechts nur die Kosten.
// Die Bretter müssen von der Holzart des Möbels sein; Stöcke und Stoff gehen aus jeder Quelle.
#include "Inventory.h"
#include "Furniture.h"

namespace saw {

struct Cost { uint8_t type; int n; };
// Kosten je Möbel (höchstens zwei Zutaten); die Bank ergibt ein zwei Blöcke breites Möbelstück
inline int cost(int kind, int wood, Cost out[2]) {
    const uint8_t P = furn::planksBlock(wood);
    switch (kind) {
        case FK_STOOL:   out[0] = {P, 2}; out[1] = {STICK, 2}; return 2;
        case FK_CHAIR:   out[0] = {P, 3}; out[1] = {STICK, 2}; return 2;
        case FK_TABLE:   out[0] = {P, 3}; out[1] = {STICK, 4}; return 2;
        case FK_DRESSER: out[0] = {P, 6}; return 1;
        case FK_BENCH:   out[0] = {P, 4}; out[1] = {STICK, 2}; return 2;
        case FK_COUCH:   out[0] = {P, 4}; out[1] = {CLOTH, 3}; return 2;
        default: return 0;
    }
}
// Reihenfolge in der Liste (Zeilen): Stuhl, Hocker, Tisch, Kommode, Bank, Couch
constexpr int ORDER[FURN_KINDS] = {FK_CHAIR, FK_STOOL, FK_TABLE, FK_DRESSER, FK_BENCH, FK_COUCH};

inline int have(const Inventory& inv, uint8_t t) { return inv.total(t); }
inline bool can(const Inventory& inv, int kind, int wood, bool god = false) {
    if (kind < 0 || kind >= FURN_KINDS || wood < 0 || wood >= WOOD_TYPES) return false;
    const Stack out{FURNITURE, 1, furnDmg(kind, wood)};
    if (!inv.canFit(out)) return false;
    if (god) return true;
    Cost c[2];
    const int n = cost(kind, wood, c);
    for (int i = 0; i < n; ++i) if (have(inv, c[i].type) < c[i].n) return false;
    return true;
}
inline void take(Inventory& inv, uint8_t t, int n) {
    for (int i = INV_SLOTS - 1; i >= 0 && n > 0; --i) {  // erst aus dem Rucksackteil, die Hotbar zuletzt
        Stack& s = inv.slots[i];
        if (s.empty() || s.type != t) continue;
        const int k = std::min(n, int(s.count));
        s.count = uint8_t(s.count - k);
        if (s.count == 0) s = Stack();
        n -= k;
    }
}
// Möbel herstellen: Kosten abziehen und ins Inventar legen
inline bool make(Inventory& inv, int kind, int wood, bool god = false) {
    if (!can(inv, kind, wood, god)) return false;
    if (!god) {
        Cost c[2];
        const int n = cost(kind, wood, c);
        for (int i = 0; i < n; ++i) take(inv, c[i].type, c[i].n);
    }
    inv.addStack(Stack{FURNITURE, 1, furnDmg(kind, wood)});
    return true;
}

}  // namespace saw
