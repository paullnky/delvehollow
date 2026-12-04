#pragma once
// ab 1.69: Möbel (Stuhl, Tisch, Kommode, Hocker, Bank, Couch) in allen Holzarten und der Sägetisch.
// Modelle aus einfachen Quadern (lokal 0..1, Vorderseite nach Norden/-Z), gedreht nach der Blickrichtung beim Setzen.
// Bank und Couch sind zwei Blöcke breit: linke Hälfte (Zustand Bit 2 = 0) und rechte Hälfte (Bit 2 = 1), jede mit eigenem Sitzplatz.
#include "Chunk.h"
#include "Atlas.h"
#include <cstdint>

namespace furn {

constexpr float P = 1.f / 16.f;
// Teil eines Modells: Quader und Art der Fläche (0 Holz, 1 Polster, 2 Schubladen-Front, 3 Metall, 4 Sägeblatt, 5 Sägetisch-Seite, 6 Sägetisch-Platte)
struct Part { Box b; int mat; };

inline Box bx(float x0, float y0, float z0, float x1, float y1, float z1) { return {x0 * P, y0 * P, z0 * P, x1 * P, y1 * P, z1 * P}; }
// Quader von Vorderseite Norden (Richtung 0) in Richtung f drehen
inline Box rot(const Box& q, int f) {
    switch (f & 3) {
        case 1: return {1.f - q.z1, q.y0, q.x0, 1.f - q.z0, q.y1, q.x1};   // Vorderseite nach Osten
        case 2: return {1.f - q.x1, q.y0, 1.f - q.z1, 1.f - q.x0, q.y1, 1.f - q.z0};  // Süden
        case 3: return {q.z0, q.y0, 1.f - q.x1, q.z1, q.y1, 1.f - q.x0};   // Westen
        default: return q;
    }
}
// Modell (in Richtung Norden); right: rechte Hälfte von Bank/Couch (deren Außenende liegt dann bei +X)
inline int model(int kind, bool right, Part out[12]) {
    int n = 0;
    auto add = [&](Box b, int mat) { out[n++] = {b, mat}; };
    auto mirror = [&](Box b) { return right ? Box{1.f - b.x1, b.y0, b.z0, 1.f - b.x0, b.y1, b.z1} : b; };  // Außenende links (x=0) bzw. rechts
    switch (kind) {
        case FK_CHAIR:
            add(bx(2, 7, 2, 14, 9, 14), 0);                                  // Sitz
            add(bx(2, 0, 2, 4, 7, 4), 0); add(bx(12, 0, 2, 14, 7, 4), 0);    // Beine vorn
            add(bx(2, 0, 12, 4, 7, 14), 0); add(bx(12, 0, 12, 14, 7, 14), 0);  // Beine hinten
            add(bx(2, 9, 12, 4, 16, 14), 0); add(bx(12, 9, 12, 14, 16, 14), 0);  // Pfosten der Lehne
            add(bx(4, 10.5f, 12.5f, 12, 12.5f, 13.5f), 0); add(bx(4, 13.5f, 12.5f, 12, 15.5f, 13.5f), 0);  // Querlatten
            break;
        case FK_STOOL:
            add(bx(2, 7, 2, 14, 9, 14), 0);
            add(bx(3, 0, 3, 5, 7, 5), 0); add(bx(11, 0, 3, 13, 7, 5), 0);
            add(bx(3, 0, 11, 5, 7, 13), 0); add(bx(11, 0, 11, 13, 7, 13), 0);
            break;
        case FK_TABLE:  // Platte oben bündig (Fackeln können darauf stehen)
            add(bx(0, 13, 0, 16, 16, 16), 0);
            add(bx(1, 0, 1, 3, 13, 3), 0); add(bx(13, 0, 1, 15, 13, 3), 0);
            add(bx(1, 0, 13, 3, 13, 15), 0); add(bx(13, 0, 13, 15, 13, 15), 0);
            break;
        case FK_DRESSER:  // ab 1.70 zwei Blöcke breit wie das Symbol: je Hälfte zwei Schubladen übereinander, Füße an den Außenecken
            add(bx(0, 2, 1, 16, 14, 16), 2);       // Korpus mit Schubladen vorn
            add(bx(0, 14, 0.f, 16, 16, 16), 0);    // Deckplatte, oben bündig (Fackeln)
            add(mirror(bx(0.5f, 0, 1.5f, 3, 2, 4)), 0); add(mirror(bx(0.5f, 0, 13, 3, 2, 15.5f)), 0);  // Füße außen
            add(mirror(bx(15, 0, 1.5f, 16, 2, 4)), 0); add(mirror(bx(15, 0, 13, 16, 2, 15.5f)), 0);    // Füße innen (in der Mitte)
            break;
        case FK_BENCH:
            add(mirror(bx(0, 6, 2, 16, 8, 12)), 0);         // Sitzfläche
            add(mirror(bx(0, 9, 11, 16, 14, 13)), 0);       // Lehne
            add(mirror(bx(1, 0, 3, 3, 6, 5)), 0); add(mirror(bx(1, 0, 9, 3, 6, 11)), 0);  // Beine am Außenende
            add(mirror(bx(1, 8, 11.f, 3, 9, 13)), 0);       // Stütze der Lehne
            break;
        case FK_COUCH:
            add(mirror(bx(0, 1, 2, 16, 5, 16)), 0);          // Gestell
            add(mirror(bx(0, 5, 13, 16, 14, 16)), 0);        // Rückwand
            add(mirror(bx(0, 1, 2, 3, 10, 16)), 0);          // Armlehne außen
            add(mirror(bx(3, 5, 2.5f, 16, 8, 13)), 1);       // Sitzpolster
            add(mirror(bx(3, 8, 10.5f, 16, 14.5f, 13)), 1);  // Rückenpolster
            add(mirror(bx(0.5f, 0, 2.5f, 2.5f, 1, 4.5f)), 0); add(mirror(bx(0.5f, 0, 13.5f, 2.5f, 1, 15.5f)), 0);  // Füße außen
            break;
        default:  // Sägetisch: Kiste, Platte, gerades Sägeblatt, Anschlag aus Metall
            add(bx(0, 0, 0, 16, 14, 16), 5);
            add(bx(0, 14, 0, 16, 16, 16), 6);
            add(bx(7.5f, 16, 3, 8.5f, 22, 13), 4);
            add(bx(11, 16, 2, 13, 17.5f, 14), 3);
            break;
    }
    return n;
}
// Kollision/Auswahl (vereinfacht, lokal, schon gedreht); max 3
inline int collision(int kind, int meta, Box out[6]) {
    const int f = furnFacing(meta);
    const bool right = furnRight(meta);
    auto mirror = [&](Box b) { return right ? Box{1.f - b.x1, b.y0, b.z0, 1.f - b.x0, b.y1, b.z1} : b; };
    int n = 0;
    switch (kind) {
        case FK_CHAIR: out[n++] = rot(bx(2, 0, 2, 14, 9, 14), f); out[n++] = rot(bx(2, 9, 12, 14, 16, 14), f); break;
        case FK_STOOL: out[n++] = rot(bx(2, 0, 2, 14, 9, 14), f); break;
        case FK_BENCH: out[n++] = rot(mirror(bx(0, 0, 2, 16, 8, 12)), f); out[n++] = rot(mirror(bx(0, 8, 11, 16, 14, 13)), f); break;
        case FK_COUCH: out[n++] = rot(mirror(bx(0, 0, 2, 16, 8, 16)), f); out[n++] = rot(mirror(bx(0, 8, 10.5f, 16, 14.5f, 16)), f);
                       out[n++] = rot(mirror(bx(0, 8, 2, 3, 10, 10.5f)), f); break;
        default: out[n++] = {0.f, 0.f, 0.f, 1.f, 1.f, 1.f}; break;  // Tisch, Kommode, Sägetisch: voller Block (oben begehbar)
    }
    return n;
}
// Sitzhöhe (lokal) über dem Blockboden
inline float seatHeight(int kind) { return kind == FK_BENCH ? 8.f * P : kind == FK_COUCH ? 8.f * P : 9.f * P; }

inline int planksTile(int wood) {
    static const int T[WOOD_TYPES] = {TILE_PLANKS, TILE_RUBY_PLANKS, TILE_PALM_PLANKS, TILE_SPRUCE_PLANKS, TILE_AZURE_PLANKS, TILE_GOLD_PLANKS, TILE_RUST_PLANKS};
    return T[wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
inline uint8_t planksBlock(int wood) {
    static const uint8_t B[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};
    return B[wood < 0 || wood >= WOOD_TYPES ? 0 : wood];
}
inline int woodOfPlanks(uint8_t b) { for (int w = 0; w < WOOD_TYPES; ++w) if (planksBlock(w) == b) return w; return -1; }

}  // namespace furn
