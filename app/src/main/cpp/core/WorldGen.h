#pragma once
// Weltgenerierung:
//  * 48-Bit-LCG als Zufallsgenerator, Perlin-Oktaven (Gelände, Oberfläche) und Simplex-Oktaven (Temperatur/Feuchtigkeit)
//  * Dichteraster 5x17x5 je Chunk mit Interpolation (Gelände, Ozeane bei y < 64)
//  * Biome aus Temperatur und Feuchtigkeit, Oberflächenschichten (Gras, Sand, Kies, Sandstein, Grundgestein)
//  * Höhlen als gewundene Gänge
//  * Erze (Venen), Bäume, Kakteen, Schnee
//  * Lava: Höhlen unter y = 10 füllen sich mit Lava
// Nicht enthalten: Lavaseen/-quellen an der Oberfläche, Eis, Seen/Verliese/Ton, Pflanzen, Redstone/Lapis (dafür fehlen Blöcke oder Spielregeln).
#include "Chunk.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

#include "CaveFeatures.h"
#include "SulfurDepth.h"
#include "Fortress.h"
#include "Ruins.h"

namespace wgen {

// ---------- java.util.Random ----------
struct JRandom {
    uint64_t seed = 0;
    explicit JRandom(int64_t s = 0) { setSeed(s); }
    void setSeed(int64_t s) { seed = (uint64_t(s) ^ 0x5DEECE66DULL) & ((1ULL << 48) - 1); }
    int next(int bits) {
        seed = (seed * 0x5DEECE66DULL + 0xBULL) & ((1ULL << 48) - 1);
        return int(int32_t(uint32_t(seed >> (48 - bits))));
    }
    int nextInt() { return next(32); }
    int nextInt(int n) {
        if ((n & -n) == n) return int((int64_t(n) * int64_t(next(31))) >> 31);
        int bits, val;
        do {
            bits = next(31);
            val = bits % n;
        } while (int32_t(uint32_t(bits) - uint32_t(val) + uint32_t(n - 1)) < 0);
        return val;
    }
    int64_t nextLong() {
        int64_t hi = next(32);
        int64_t lo = next(32);
        return int64_t((uint64_t(hi) << 32) + uint64_t(lo));
    }
    float nextFloat() { return float(next(24)) / float(1 << 24); }
    double nextDouble() { return double((int64_t(next(26)) << 27) + next(27)) * (1.0 / double(1LL << 53)); }
};

// ---------- Sinus-Tabelle ----------
struct SinTable {
    float t[65536];
    SinTable() { for (int i = 0; i < 65536; ++i) t[i] = float(std::sin(double(i) * 3.141592653589793 * 2.0 / 65536.0)); }
};
inline const SinTable& sinTable() { static SinTable s; return s; }
inline float jsin(float f) { return sinTable().t[int(f * 10430.378f) & 0xFFFF]; }
inline float jcos(float f) { return sinTable().t[int(f * 10430.378f + 16384.0f) & 0xFFFF]; }
inline int floorD(double d) { int i = int(d); return d < double(i) ? i - 1 : i; }
inline int64_t floorL(double d) { int64_t l = int64_t(d); return d < double(l) ? l - 1 : l; }

// ---------- Perlin-Rauschen (NoiseGeneratorPerlin) ----------
struct Perlin {
    int perm[512];
    double xc, yc, zc;
    explicit Perlin(JRandom& r) {
        xc = r.nextDouble() * 256.0;
        yc = r.nextDouble() * 256.0;
        zc = r.nextDouble() * 256.0;
        for (int i = 0; i < 256; ++i) perm[i] = i;
        for (int j = 0; j < 256; ++j) {
            int k = r.nextInt(256 - j) + j;
            int l = perm[j];
            perm[j] = perm[k];
            perm[k] = l;
            perm[j + 256] = perm[j];
        }
    }
    static double lerp(double t, double a, double b) { return a + t * (b - a); }
    static double fade(double t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }
    static double grad2(int i, double d, double d1) {
        int j = i & 15;
        double d2 = double(1 - ((j & 8) >> 3)) * d;
        double d3 = j < 4 ? 0.0 : (j != 12 && j != 14 ? d1 : d);
        return ((j & 1) == 0 ? d2 : -d2) + ((j & 2) == 0 ? d3 : -d3);
    }
    static double grad(int i, double d, double d1, double d2) {
        int j = i & 15;
        double d3 = j < 8 ? d : d1;
        double d4 = j < 4 ? d1 : (j != 12 && j != 14 ? d2 : d);
        return ((j & 1) == 0 ? d3 : -d3) + ((j & 2) == 0 ? d4 : -d4);
    }

    // Einzelner Punkt
    double point(double x, double y, double z) const {
        double d3 = x + xc, d4 = y + yc, d5 = z + zc;
        int i = int(d3); if (d3 < double(i)) --i;
        int j = int(d4); if (d4 < double(j)) --j;
        int k = int(d5); if (d5 < double(k)) --k;
        int l = i & 0xff, i1 = j & 0xff, j1 = k & 0xff;
        d3 -= i; d4 -= j; d5 -= k;
        double d6 = fade(d3), d7 = fade(d4), d8 = fade(d5);
        int k1 = perm[l] + i1, l1 = perm[k1] + j1, i2 = perm[k1 + 1] + j1;
        int j2 = perm[l + 1] + i1, k2 = perm[j2] + j1, l2 = perm[j2 + 1] + j1;
        return lerp(d8,
            lerp(d7, lerp(d6, grad(perm[l1], d3, d4, d5), grad(perm[k2], d3 - 1.0, d4, d5)),
                     lerp(d6, grad(perm[i2], d3, d4 - 1.0, d5), grad(perm[l2], d3 - 1.0, d4 - 1.0, d5))),
            lerp(d7, lerp(d6, grad(perm[l1 + 1], d3, d4, d5 - 1.0), grad(perm[k2 + 1], d3 - 1.0, d4, d5 - 1.0)),
                     lerp(d6, grad(perm[i2 + 1], d3, d4 - 1.0, d5 - 1.0), grad(perm[l2 + 1], d3 - 1.0, d4 - 1.0, d5 - 1.0))));
    }

    // Feld füllen (addiert Beitrag * 1/amp). Koordinate eines Rasterpunkts = Offset + Index * Skala + Versatz.
    void fill(double* out, double xo, double yo, double zo, int xs, int ys, int zs, double xsc, double ysc, double zsc, double amp) const {
        const double inv = 1.0 / amp;
        int idx = 0;
        if (ys == 1) {  // 2D-Fall
            for (int xi = 0; xi < xs; ++xi) {
                double dx = xo + double(xi) * xsc + xc;
                int ix = int(dx); if (dx < double(ix)) --ix;
                int px = ix & 0xff;
                dx -= ix;
                double u = fade(dx);
                for (int zi = 0; zi < zs; ++zi) {
                    double dz = zo + double(zi) * zsc + zc;
                    int iz = int(dz); if (dz < double(iz)) --iz;
                    int pz = iz & 0xff;
                    dz -= iz;
                    double w = fade(dz);
                    int l = perm[px] + 0, j1 = perm[l] + pz, k1 = perm[px + 1] + 0, l1 = perm[k1] + pz;
                    double d8 = lerp(u, grad2(perm[j1], dx, dz), grad(perm[l1], dx - 1.0, 0.0, dz));
                    double d10 = lerp(u, grad(perm[j1 + 1], dx, 0.0, dz - 1.0), grad(perm[l1 + 1], dx - 1.0, 0.0, dz - 1.0));
                    out[idx++] += lerp(w, d8, d10) * inv;
                }
            }
            return;
        }
        int lastY = -1;
        double d9 = 0, d11 = 0, d13 = 0, d15 = 0;
        for (int xi = 0; xi < xs; ++xi) {
            double dx = xo + double(xi) * xsc + xc;
            int ix = int(dx); if (dx < double(ix)) --ix;
            int px = ix & 0xff;
            dx -= ix;
            double u = fade(dx);
            for (int zi = 0; zi < zs; ++zi) {
                double dz = zo + double(zi) * zsc + zc;
                int iz = int(dz); if (dz < double(iz)) --iz;
                int pz = iz & 0xff;
                dz -= iz;
                double w = fade(dz);
                for (int yi = 0; yi < ys; ++yi) {
                    double dy = yo + double(yi) * ysc + yc;
                    int iy = int(dy); if (dy < double(iy)) --iy;
                    int py = iy & 0xff;
                    dy -= iy;
                    double v = fade(dy);
                    if (yi == 0 || py != lastY) {
                        lastY = py;
                        int l4 = perm[px] + py, i6 = perm[l4] + pz, j6 = perm[l4 + 1] + pz;
                        int k6 = perm[px + 1] + py, l6 = perm[k6] + pz, i7 = perm[k6 + 1] + pz;
                        d9 = lerp(u, grad(perm[i6], dx, dy, dz), grad(perm[l6], dx - 1.0, dy, dz));
                        d11 = lerp(u, grad(perm[j6], dx, dy - 1.0, dz), grad(perm[i7], dx - 1.0, dy - 1.0, dz));
                        d13 = lerp(u, grad(perm[i6 + 1], dx, dy, dz - 1.0), grad(perm[l6 + 1], dx - 1.0, dy, dz - 1.0));
                        d15 = lerp(u, grad(perm[j6 + 1], dx, dy - 1.0, dz - 1.0), grad(perm[i7 + 1], dx - 1.0, dy - 1.0, dz - 1.0));
                    }
                    double d26 = lerp(v, d9, d11), d27 = lerp(v, d13, d15);
                    out[idx++] += lerp(w, d26, d27) * inv;
                }
            }
        }
    }
};

// Mehrere Perlin-Oktaven (NoiseGeneratorOctaves): Oktave 0 ist die feinste, jede weitere halb so fein und doppelt so stark
struct Octaves {
    std::vector<Perlin> g;
    Octaves(JRandom& r, int n) { g.reserve(n); for (int i = 0; i < n; ++i) g.emplace_back(r); }
    void gen(std::vector<double>& out, int xo, int yo, int zo, int xs, int ys, int zs, double xsc, double ysc, double zsc) const {
        out.assign(size_t(xs) * ys * zs, 0.0);
        double d3 = 1.0;
        for (size_t l = 0; l < g.size(); ++l) {
            double d4 = double(xo) * d3 * xsc, d5 = double(yo) * d3 * ysc, d6 = double(zo) * d3 * zsc;
            int64_t l2 = floorL(d4), l3 = floorL(d6);
            d4 -= double(l2); d6 -= double(l3);
            l2 %= 0x1000000LL; l3 %= 0x1000000LL;
            d4 += double(l2); d6 += double(l3);
            g[l].fill(out.data(), d4, d5, d6, xs, ys, zs, xsc * d3, ysc * d3, zsc * d3, d3);
            d3 /= 2.0;
        }
    }
    void gen2D(std::vector<double>& out, int xo, int zo, int xs, int zs, double xsc, double zsc) const {
        gen(out, xo, 10, zo, xs, 1, zs, xsc, 1.0, zsc);
    }
    double point(double x, double z) const {  // einzelner Wert (für die Baumdichte)
        double d3 = 0.0, d4 = 1.0;
        for (size_t i = 0; i < g.size(); ++i) { d3 += g[i].point(x * d4, 10.0 * d4, z * d4) / d4; d4 /= 2.0; }
        return d3;
    }
};

// ---------- Simplex-Rauschen (NoiseGenerator2) für Temperatur und Feuchtigkeit ----------
struct Simplex {
    int perm[512];
    double xo, yo, zo;
    static constexpr double F2 = 0.3660254037844386;   // 0,5 * (sqrt(3) - 1)
    static constexpr double G2 = 0.21132486540518713;  // (3 - sqrt(3)) / 6
    explicit Simplex(JRandom& r) {
        xo = r.nextDouble() * 256.0;
        yo = r.nextDouble() * 256.0;
        zo = r.nextDouble() * 256.0;
        for (int i = 0; i < 256; ++i) perm[i] = i;
        for (int j = 0; j < 256; ++j) {
            int k = r.nextInt(256 - j) + j;
            int l = perm[j];
            perm[j] = perm[k];
            perm[k] = l;
            perm[j + 256] = perm[j];
        }
    }
    static int wrap(double d) { return d > 0.0 ? int(d) : int(d) - 1; }
    void fill(double* out, double x0, double z0, int xs, int zs, double xsc, double zsc, double amp) const {
        static const int grad3[12][3] = {{1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},{1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},{0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1}};
        int k = 0;
        for (int l = 0; l < xs; ++l) {
            double d5 = (x0 + double(l)) * xsc + xo;
            for (int i1 = 0; i1 < zs; ++i1) {
                double d6 = (z0 + double(i1)) * zsc + yo;
                double d10 = (d5 + d6) * F2;
                int j1 = wrap(d5 + d10), k1 = wrap(d6 + d10);
                double d11 = double(j1 + k1) * G2;
                double d14 = d5 - (double(j1) - d11), d15 = d6 - (double(k1) - d11);
                int b0, b1;
                if (d14 > d15) { b0 = 1; b1 = 0; } else { b0 = 0; b1 = 1; }
                double d16 = (d14 - double(b0)) + G2, d17 = (d15 - double(b1)) + G2;
                double d18 = (d14 - 1.0) + 2.0 * G2, d19 = (d15 - 1.0) + 2.0 * G2;
                int l1 = j1 & 0xff, i2 = k1 & 0xff;
                int j2 = perm[l1 + perm[i2]] % 12, k2 = perm[l1 + b0 + perm[i2 + b1]] % 12, l2 = perm[l1 + 1 + perm[i2 + 1]] % 12;
                double d7 = 0, d8 = 0, d9 = 0;
                double t0 = 0.5 - d14 * d14 - d15 * d15;
                if (t0 >= 0.0) { t0 *= t0; d7 = t0 * t0 * (grad3[j2][0] * d14 + grad3[j2][1] * d15); }
                double t1 = 0.5 - d16 * d16 - d17 * d17;
                if (t1 >= 0.0) { t1 *= t1; d8 = t1 * t1 * (grad3[k2][0] * d16 + grad3[k2][1] * d17); }
                double t2 = 0.5 - d18 * d18 - d19 * d19;
                if (t2 >= 0.0) { t2 *= t2; d9 = t2 * t2 * (grad3[l2][0] * d18 + grad3[l2][1] * d19); }
                out[k++] += 70.0 * (d7 + d8 + d9) * amp;
            }
        }
    }
};

struct SimplexOctaves {
    std::vector<Simplex> g;
    SimplexOctaves(JRandom& r, int n) { g.reserve(n); for (int i = 0; i < n; ++i) g.emplace_back(r); }
    void gen(std::vector<double>& out, double x0, double z0, int xs, int zs, double xsc, double zsc, double freqMul, double ampMul = 0.5) const {
        xsc /= 1.5; zsc /= 1.5;
        out.assign(size_t(xs) * zs, 0.0);
        double d6 = 1.0, d7 = 1.0;
        for (size_t l = 0; l < g.size(); ++l) {
            g[l].fill(out.data(), x0, z0, xs, zs, xsc * d7, zsc * d7, 0.55 / d6);
            d7 *= freqMul;
            d6 *= ampMul;
        }
    }
};

// ---------- Biome ----------
enum Biome : uint8_t { RAINFOREST, SWAMPLAND, SEASONAL_FOREST, FOREST, SAVANNA, SHRUBLAND, TAIGA, DESERT, PLAINS, TUNDRA,
                       RUST_WOOD,  // ab 1.89 Rosthain: Wald mit orange-braunem Gras und Laub, darunter Feueropal (bis 1.88 an dieser Stelle die Ascheöde)
                       RUBY_FOREST,  // Rubinwald (ab 1.33): Wald mit Rubinbäumen und rötlichem Gras, darunter Rubinerz
                       AZURE_FOREST, // Azurwald (ab 1.52): Wald mit blauen Bäumen und blauem Gras, darunter Diamant
                       RIFT_EDGE,    // ab 1.89 Weltrand zum Schwefelbruch und der Schwefelbruch selbst (eigene Regeln im Spiel)
                       OCEAN,        // ab 1.90 Ozean (nur Welten ab Geländestand 6): weite, tiefe See mit Sandgrund, dort lebt der Orca
                       BIOME_COUNT };
// ab 1.94: alle Wälder (dort erscheinen nachts Trolle). Neue Waldbiome hier eintragen. Der Winterwald (Taiga, Tundra)
// gehört dem Yeti und zählt hier nicht.
inline bool isForestBiome(int b) {
    return b == FOREST || b == RUBY_FOREST || b == AZURE_FOREST || b == RUST_WOOD || b == SEASONAL_FOREST || b == RAINFOREST;
}

// Ab 1.40 gibt es nur noch sechs Biome: Wald, Savanne (beide aus dem Klima), Wüste, Rubinwald, Aschebiom, Schneebiom (je aus
// eigenem Rauschen). Regenwald, Sumpf, Buschland, Laubwald, Ebene und Taiga werden nicht mehr erzeugt (die Werte bleiben im Enum,
// damit ältere Spielstände lesbar bleiben). Das Klima entscheidet nur noch zwischen feucht (Wald) und trocken (Savanne).
// ab 1.90 abgestimmt über 8 Welten zu je 14 x 14 km: jeder Ozean ist doppelt so groß wie ein Gebiet der anderen Biome und es gibt
// etwa gleich viele, zusammen also 2/9 der Fläche (etwa 22 %); die sieben Landbiome teilen sich den Rest gleich (je 1/9, etwa 11 %). Welten vor Geländestand 6 haben keinen Ozean; dort sind die
// Landbiome entsprechend etwas größer.
struct BiomeTuning {
    double savannaClimate = 0.3668;  // Feuchtigkeit x Temperatur darunter: Savanne
    double ash = 0.8099, desert = 1.2494, ruby = 1.1416, azure = 1.0181, snow = 0.4594;  // je Rauschen: darüber liegt das Biom (in dieser Reihenfolge); ash: ab 1.89 Rosthain
};
inline BiomeTuning& biomeTuning() { static BiomeTuning t; return t; }
// Welten vor Geländestand 6 (ohne Ozean) behalten die Schwellen bis 1.89, damit ihre Biome an derselben Stelle bleiben
inline BiomeTuning& biomeTuningLegacy() { static BiomeTuning t{0.3686, 0.95, 1.2923, 1.1900, 1.0601, 0.8147}; return t; }
inline Biome biomeFor(float t, float h, const BiomeTuning& bt = biomeTuning()) { return double(h) * double(t) < bt.savannaClimate ? SAVANNA : FOREST; }
inline Biome biomeLookup(double t, double h, const BiomeTuning& bt = biomeTuning()) { return biomeFor(float(t), float(h), bt); }

constexpr int H = 128;  // Höhe
constexpr int SEA_Y = 63;  // Meeresspiegel (oberste Wasserzelle)
// ab 1.60 fliegende Inseln: Oberseite so hoch, dass die höchste Baumkrone (11 über dem Stammfuß) gerade noch passt
constexpr int ISLAND_TOP = 113, ISLAND_LOW = 104;  // höchste Grasschicht; alles darüber gilt als Insel (keine normalen Bäume)

// Ein erzeugter Chunk vor dem Verteilen von Erzen/Bäumen: Blöcke im Layout [(x*16+z)*128 + y]
struct BaseChunk {
    std::array<uint8_t, 16 * 16 * H> b{};
    std::array<uint8_t, 256> biome{};  // [x*16+z]
};

// Blöcke, die Laub/Wasser/Fackeln durchlassen (für die Baumform)
inline bool opaqueBlockB(uint8_t b) { return b != AIR && b != WATER && !isLava(b) && !isLadder(b) && !isCrossPlant(b) && !isLeaves(b) && b != GLASS && !isTorch(b); }

// Eiche. B braucht get(x, y, z) und set(x, y, z, block); (i, j, k) ist die Zelle über dem Boden.
// Wird auch fürs Wachsen von Setzlingen benutzt.
template <class B>
bool treeOakT(B& w, JRandom& r, int i, int j, int k, int minH) {
        int l = r.nextInt(3) + minH;
        bool flag = true;
        if (j < 1 || j + l + 1 > H) return false;
        for (int i1 = j; i1 <= j + 1 + l; ++i1) {
            int b0 = 1;
            if (i1 == j) b0 = 0;
            if (i1 >= (j + 1 + l) - 2) b0 = 2;
            for (int i2 = i - b0; i2 <= i + b0 && flag; ++i2)
                for (int l2 = k - b0; l2 <= k + b0 && flag; ++l2) {
                    if (i1 >= 0 && i1 < H) {
                        uint8_t t = w.get(i2, i1, l2);
                        if (t != AIR && t != LEAVES) flag = false;
                    } else flag = false;
                }
        }
        if (!flag) return false;
        uint8_t below = w.get(i, j - 1, k);
        if ((below != GRASS && below != DIRT) || j >= H - l - 1) return false;
        w.set(i, j - 1, k, DIRT);
        for (int k1 = (j - 3) + l; k1 <= j + l; ++k1) {
            int j2 = k1 - (j + l);
            int i3 = 1 - j2 / 2;
            for (int k3 = i - i3; k3 <= i + i3; ++k3) {
                int l3 = k3 - i;
                for (int i4 = k - i3; i4 <= k + i3; ++i4) {
                    int j4 = i4 - k;
                    // Bedingung: (|l3| != i3 || |j4| != i3 || (rand.nextInt(2) != 0 && j2 != 0)) && !opaque
                    bool place = (std::abs(l3) != i3 || std::abs(j4) != i3) ? true : (r.nextInt(2) != 0 && j2 != 0);
                    if (place && !opaqueBlockB(w.get(k3, k1, i4))) w.set(k3, k1, i4, LEAVES);
                }
            }
        }
        for (int l1 = 0; l1 < l; ++l1) {
            uint8_t t = w.get(i, j + l1, k);
            if (t == AIR || t == LEAVES) w.set(i, j + l1, k, WOOD);
        }
        return true;
}

// Rubinbaum: dieselbe Baumform, nur mit Rubinholz und Rubinlaub. Der Puffer übersetzt beim Setzen (und beim Lesen zurück),
// damit die Baumformen nichts davon wissen müssen.
template <class B>
struct RubyTreeBuf {
    B& w;
    uint8_t get(int x, int y, int z) const { const uint8_t b = w.get(x, y, z); return b == RUBY_LEAVES ? uint8_t(LEAVES) : (b == RUBY_WOOD ? uint8_t(WOOD) : b); }
    void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b == LEAVES ? uint8_t(RUBY_LEAVES) : (b == WOOD ? uint8_t(RUBY_WOOD) : b)); }
};

// ab 1.52: Azurbaum aus Azurholz und Azurblättern (gleiche Baumformen wie Wald und Rubinwald)
template <class B>
struct AzureTreeBuf {
    B& w;
    uint8_t get(int x, int y, int z) const { const uint8_t b = w.get(x, y, z); return b == AZURE_LEAVES ? uint8_t(LEAVES) : (b == AZURE_LOG ? uint8_t(WOOD) : b); }
    void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b == LEAVES ? uint8_t(AZURE_LEAVES) : (b == WOOD ? uint8_t(AZURE_LOG) : b)); }
};

// ab 1.89: Rostbaum (Rosthain): gleiche Kronenformen wie im Wald, Rostholz und orange-braunes Laub
template <class B>
struct RustTreeBuf {
    B& w;
    uint8_t get(int x, int y, int z) const { const uint8_t b = w.get(x, y, z); return b == RUST_LEAVES ? uint8_t(LEAVES) : (b == RUST_LOG ? uint8_t(WOOD) : b); }
    void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b == LEAVES ? uint8_t(RUST_LEAVES) : (b == WOOD ? uint8_t(RUST_LOG) : b)); }
};

// ab 1.60: Goldbaum (fliegende Inseln): gleiche Kronenformen, Goldholz und gelbes Laub
template <class B>
struct GoldTreeBuf {
    B& w;
    uint8_t get(int x, int y, int z) const { const uint8_t b = w.get(x, y, z); return b == GOLD_LEAVES ? uint8_t(LEAVES) : (b == GOLD_LOG ? uint8_t(WOOD) : b); }
    void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b == LEAVES ? uint8_t(GOLD_LEAVES) : (b == WOOD ? uint8_t(GOLD_LOG) : b)); }
};

// ab 1.52: Laubbaum mit einer von 13 Kronenformen nach der Vorlage (alle gleich wahrscheinlich). Ersetzt die alten Eichen-
// und Großeichenkronen in Wald, Savanne, Rubin- und Azurwald und beim Wachsen der Setzlinge (Palmen und Fichten bleiben).
// Eine Krone besteht aus Schichten: Höhe über dem Boden, Radius, Form (0 Kreis, 1 Quadrat, 2 Raute, 3 Stern) und Versatz.
enum CrownShape { CROWN_KUGEL, CROWN_SCHEIBE, CROWN_KEGEL, CROWN_SAEULE, CROWN_KUPPEL, CROWN_ETAGEN, CROWN_SPITZE, CROWN_RAUTE,
                  CROWN_SPIRALE, CROWN_WIND, CROWN_KLEEBLATT, CROWN_WUERFEL, CROWN_STERN, CROWN_COUNT };
struct CrownLayer { int y; float r; int kind, ox, oz; };
inline int crownLayers(int shape, int dir, CrownLayer* L, int& trunk) {
    int n = 0;
    auto add = [&](int y, float r, int kind = 0, int ox = 0, int oz = 0) { L[n++] = CrownLayer{y, r, kind, ox, oz}; };
    static const int DX[4] = {1, 0, -1, 0}, DZ[4] = {0, 1, 0, -1};
    switch (shape) {
        case CROWN_KUGEL:    trunk = 6; for (int y = 3; y <= 9; ++y) { const float d = float(y - 6); add(y, std::sqrt(std::max(0.f, 10.f - d * d))); } break;
        case CROWN_SCHEIBE:  trunk = 7; add(6, 3.5f); add(7, 5.f); add(8, 4.5f); add(9, 2.5f); break;
        case CROWN_KEGEL:    trunk = 9; add(3, 3.2f); add(4, 2.4f); add(5, 2.8f); add(6, 2.f); add(7, 2.2f); add(8, 1.4f); add(9, 1.f); add(10, 0.f); break;
        case CROWN_SAEULE:   trunk = 10; for (int y = 3; y <= 10; ++y) add(y, 1.f, 1); add(11, 0.f); break;
        case CROWN_KUPPEL:   trunk = 7; add(5, 4.6f); add(6, 4.6f); add(7, 4.f); add(8, 3.2f); add(9, 2.f); break;
        case CROWN_ETAGEN:   trunk = 10; add(4, 4.4f); add(6, 4.f); add(8, 3.f); add(10, 2.f); add(11, 1.f); break;
        case CROWN_SPITZE:   trunk = 10; add(3, 3.f); add(4, 3.f); add(5, 2.6f); add(6, 2.2f); add(7, 1.8f); add(8, 1.4f); add(9, 1.f); add(10, 0.9f, 2); add(11, 0.f); break;
        case CROWN_RAUTE:    trunk = 8; add(3, 1.f, 2); add(4, 2.f, 2); add(5, 3.f, 2); add(6, 4.f, 2); add(7, 3.f, 2); add(8, 2.f, 2); add(9, 1.f, 2); add(10, 0.f); break;
        case CROWN_SPIRALE:  trunk = 9; for (int s = 0; s < 6; ++s) { const int d = (dir + s) & 3; add(4 + s, 2.2f - 0.15f * s, 0, DX[d] * 2, DZ[d] * 2); } add(9, 0.f); add(10, 1.f); break;  // ab 1.56 Laub direkt über dem Stamm
        case CROWN_WIND:     trunk = 7; add(5, 3.f, 0, 0, 0); add(6, 3.6f, 0, DX[dir], DZ[dir]); add(7, 3.8f, 0, DX[dir] * 2, DZ[dir] * 2); add(8, 3.f, 0, DX[dir] * 3, DZ[dir] * 3); break;
        case CROWN_KLEEBLATT:
            trunk = 7;
            for (int q = 0; q < 4; ++q) { add(5, 1.6f, 0, DX[q] * 2, DZ[q] * 2); add(6, 1.6f, 0, DX[q] * 2, DZ[q] * 2); }
            add(5, 1.5f); add(6, 1.5f); add(7, 2.2f); add(8, 1.6f); break;
        case CROWN_WUERFEL:  trunk = 7; add(4, 3.f, 1); add(5, 3.f, 1); add(6, 2.f, 1); add(7, 2.f, 1); add(8, 1.f, 1); add(9, 0.f); break;
        default:             trunk = 7; add(4, 3.6f, 3); add(5, 2.2f); add(6, 3.6f, 3); add(7, 2.f); add(8, 1.f); break;  // Stern
    }
    return n;
}
inline bool crownCell(const CrownLayer& c, int dx, int dz) {
    dx -= c.ox; dz -= c.oz;
    const int ax = std::abs(dx), az = std::abs(dz);
    switch (c.kind) {
        case 1: return ax <= int(c.r) && az <= int(c.r);
        case 2: return ax + az <= int(c.r + 0.01f);
        case 3: return float(dx * dx + dz * dz) <= (c.r + 0.3f) * (c.r + 0.3f) && std::min(ax, az) <= 1;
        default: return float(dx * dx + dz * dz) <= (c.r + 0.3f) * (c.r + 0.3f);
    }
}
template <class B>
bool treeCrownT(B& w, JRandom& r, int i, int j, int k, int shape = -1) {
    if (shape < 0) shape = r.nextInt(CROWN_COUNT);
    const int dir = r.nextInt(4), extra = r.nextInt(2);  // Richtung (Spirale, Wind) und etwas höher oder niedriger
    CrownLayer L[24];
    int trunk = 6;
    const int n = crownLayers(shape, dir, L, trunk);
    int top = 0;
    for (int q = 0; q < n; ++q) top = std::max(top, L[q].y);
    if (j < 1 || j + top + extra + 2 > H) return false;
    const uint8_t below = w.get(i, j - 1, k);
    if (!isGrassB(below) && below != DIRT) return false;
    for (int y = j; y < j + trunk + extra; ++y) {  // Stamm frei
        const uint8_t b = w.get(i, y, k);
        if (b != AIR && !isLeaves(b)) return false;
    }
    for (int q = 0; q < n; ++q)  // Kronenmitte frei (kein Hang und kein anderer Stamm mitten in der Krone)
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                if (!crownCell(L[q], dx + L[q].ox, dz + L[q].oz)) continue;
                const uint8_t b = w.get(i + L[q].ox + dx, j + L[q].y + extra, k + L[q].oz + dz);
                if (b != AIR && !isLeaves(b)) return false;
            }
    w.set(i, j - 1, k, DIRT);
    for (int q = 0; q < n; ++q) {
        const int R = int(std::ceil(L[q].r)) + 1;
        for (int dx = -R + L[q].ox; dx <= R + L[q].ox; ++dx)
            for (int dz = -R + L[q].oz; dz <= R + L[q].oz; ++dz) {
                if (!crownCell(L[q], dx, dz)) continue;
                const int x = i + dx, y = j + L[q].y + extra, z = k + dz;
                if (!opaqueBlockB(w.get(x, y, z))) w.set(x, y, z, LEAVES);
            }
    }
    // Spirale und Windform: Laub vom Stamm zur versetzten Krone, damit nichts in der Luft hängt. Ab 1.62 Laub statt Holz:
    // ein Ast-Stamm neben dem Hauptstamm blieb nach dem Fällen mit den Blättern in der Luft hängen.
    for (int q = 0; q < n; ++q) {
        if (L[q].ox == 0 && L[q].oz == 0) continue;
        const int y = j + L[q].y + extra;
        const int sx = L[q].ox > 0 ? 1 : (L[q].ox < 0 ? -1 : 0), sz = L[q].oz > 0 ? 1 : (L[q].oz < 0 ? -1 : 0);
        for (int s = 1; s < std::max(std::abs(L[q].ox), std::abs(L[q].oz)); ++s) {
            const uint8_t b = w.get(i + sx * s, y, k + sz * s);
            if (b == AIR) w.set(i + sx * s, y, k + sz * s, LEAVES);
        }
    }
    for (int y = 0; y < trunk + extra; ++y) w.set(i, j + y, k, WOOD);
    return true;
}

// ab 1.49: Fichten im Winterwald (Stamm und Blätter); wie beim Rubinbaum übersetzt der Puffer
template <class B>
struct SpruceTreeBuf {
    B& w;
    uint8_t get(int x, int y, int z) const { const uint8_t b = w.get(x, y, z); return b == SPRUCE_LEAVES ? uint8_t(LEAVES) : (b == SPRUCE_LOG ? uint8_t(WOOD) : b); }
    void set(int x, int y, int z, uint8_t b) { w.set(x, y, z, b == LEAVES ? uint8_t(SPRUCE_LEAVES) : (b == WOOD ? uint8_t(SPRUCE_LOG) : b)); }
};

template <class B>
inline bool treeSpruceT(B& w, JRandom& r, int i, int j, int k) {  // Fichte (ab 1.49 als Vorlage, auch für Setzlinge)
    int l = r.nextInt(4) + 6;
    int i1 = 1 + r.nextInt(2);
    int j1 = l - i1;
    int k1 = 2 + r.nextInt(2);
    bool flag = true;
    if (j < 1 || j + l + 1 > H) return false;
    for (int l1 = j; l1 <= j + 1 + l && flag; ++l1) {
        int b = (l1 - j < i1) ? 0 : k1;
        for (int i2 = i - b; i2 <= i + b && flag; ++i2)
            for (int k2 = k - b; k2 <= k + b && flag; ++k2) {
                if (l1 >= 0 && l1 < H) {
                    uint8_t t = w.get(i2, l1, k2);
                    if (t != AIR && t != LEAVES) flag = false;
                } else flag = false;
            }
    }
    if (!flag) return false;
    uint8_t below = w.get(i, j - 1, k);
    // ab 1.32 auch auf Schnee: die Schneedecke der Nachbar-Chunks liegt oft schon, bevor hier Bäume wachsen
    if ((below != GRASS && below != DIRT && below != SNOW) || j >= H - l - 1) return false;
    w.set(i, j - 1, k, DIRT);
    int i3 = r.nextInt(2), j3 = 1, b1 = 0;
    for (int k3 = 0; k3 <= j1; ++k3) {
        int j4 = (j + l) - k3;
        for (int l2 = i - i3; l2 <= i + i3; ++l2) {
            int k4 = l2 - i;
            for (int l4 = k - i3; l4 <= k + i3; ++l4) {
                int i5 = l4 - k;
                if ((std::abs(k4) != i3 || std::abs(i5) != i3 || i3 <= 0) && !opaqueBlockB(w.get(l2, j4, l4))) w.set(l2, j4, l4, LEAVES);
            }
        }
        if (i3 >= j3) { i3 = b1; b1 = 1; if (++j3 > k1) j3 = k1; } else ++i3;
    }
    int l3 = r.nextInt(3);
    for (int k4 = 0; k4 < l - l3; ++k4) {
        uint8_t t = w.get(i, j + k4, k);
        if (t == AIR || t == LEAVES) w.set(i, j + k4, k, WOOD);
    }
    return true;
}


// Palme: gerader Stamm, oben eine Krone aus vier langen, nach außen hängenden Wedeln und vier kurzen schrägen.
// check (Setzlinge, ab 1.49): nur wachsen, wenn Stamm und Kronenmitte frei sind.
template <class B>
inline bool palmTreeT(B& w, int x, int y0, int z, int height, bool check = false) {
    const int T = y0 + height - 1;  // oberster Stammblock
    if (T + 2 >= H) return false;
    if (check)
        for (int y = y0; y <= T + 1; ++y)
            if (w.get(x, y, z) != AIR) return false;
    for (int y = y0; y <= T; ++y) w.set(x, y, z, PALM_LOG);
    auto leaf = [&](int dx, int dy, int dz) { if (w.get(x + dx, T + dy, z + dz) == AIR) w.set(x + dx, T + dy, z + dz, PALM_LEAVES); };
    leaf(0, 1, 0);
    static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto& d : D4) {
        leaf(d[0], 1, d[1]);
        leaf(2 * d[0], 1, 2 * d[1]);
        leaf(2 * d[0], 0, 2 * d[1]);   // hängt herab
        leaf(3 * d[0], 0, 3 * d[1]);
        leaf(3 * d[0], -1, 3 * d[1]);  // Spitze hängt noch tiefer
    }
    static const int DG[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (auto& d : DG) {
        leaf(d[0], 1, d[1]);
        leaf(2 * d[0], 0, 2 * d[1]);
    }
    return true;
}

class Gen {
public:
#ifdef WORLDGEN_STATS
    inline static long stAttempts = 0, stOk = 0, stNoGround = 0, stNoSpace = 0, stWater = 0;
#endif
    explicit Gen(int64_t seed)
        : seed_(seed), rnd_(seed),
          n1_(rnd_, 16), n2_(rnd_, 16), n3_(rnd_, 8), n4_(rnd_, 4), n5_(rnd_, 4), n6_(rnd_, 10), n7_(rnd_, 16), n8_(rnd_, 8),
          tempR_(int64_t(uint64_t(seed) * 9871ULL)), humR_(int64_t(uint64_t(seed) * 39811ULL)), n3R_(int64_t(uint64_t(seed) * 543321ULL)),
          temp_(tempR_, 4), hum_(humR_, 4), nz_(n3R_, 2),
          ashR_(int64_t(uint64_t(seed) * 2862933555777941757ULL + 3037000493ULL)), ash_(ashR_, 3),
          desR_(int64_t(uint64_t(seed) * 6364136223846793005ULL + 1442695040888963407ULL)), des_(desR_, 3),
          snowR_(int64_t(uint64_t(seed) * 3935559000370003845ULL + 2691343689449507681ULL)), snow_(snowR_, 3),
          rubyR_(int64_t(uint64_t(seed) * 2685821657736338717ULL + 1181783497276652981ULL)), ruby_(rubyR_, 3),
          azureR_(int64_t(uint64_t(seed) * 1442695040888963407ULL + 0x2A2A2A2AULL)), azure_(azureR_, 3),
          rivR_(int64_t(uint64_t(seed) * 1103515245ULL + 12345ULL) ^ 0x52495645LL), riv_(rivR_, 3), rivWA_(rivR_, 2), rivWB_(rivR_, 2),
          mntR_(int64_t(uint64_t(seed) * 0x9E3779B97F4A7C15ULL + 0x4D4F554EULL)), mnt_(mntR_, 3), mnt3_(mntR_, 2),
          edgeR_(int64_t(uint64_t(seed) * 0xD1B54A32D192ED03ULL + 0x45444745ULL)), edge_(edgeR_, 3),
          oceanR_(int64_t(uint64_t(seed) * 0x94D049BB133111EBULL + 0x4F4345414EULL)), ocean_(oceanR_, 3) { sd_ = sulfur::Gen(seed); }

    // Erzeugt den fertigen Chunk (Blöcke im Layout von Chunk: (y*16+z)*16+x)
    // biomeCols (optional, [z*16+x]): Biom jeder Spalte
    // sdVer (ab 1.85): Stand des Generators für Chunks der Schwefeltiefe (siehe sulfur::SD_VER_LATEST)
    void generate(int cx, int cz, uint8_t* out, uint8_t* biomeCols = nullptr, uint8_t* metaOut = nullptr, int sdVer = sulfur::SD_VER_LATEST) {  // metaOut ab 1.70 (Zustand, ab 1.73 ein Byte je Block wie im Chunk)
        const bool sdArea = sulfur::inZoneChunk(cx) || sulfur::borderChunk(cx) || cx * 16 >= sulfur::SD_X1;
        if (worldMode_ == WM_SULFUR || (worldMode_ == WM_AUTO && sdArea)) {  // ab 1.81 Schwefeltiefe bzw. Grenze (ab 1.86 eigene Welt)
            generateSulfur(cx, cz, out, biomeCols, metaOut, sdVer);
            return;
        }
        if (sdArea) {  // ab 1.85 Oberwelt: wo früher die Schwefeltiefe lag, ist der Weltrand (Grundgestein bis oben)
            std::memset(out, BEDROCK, size_t(16) * 16 * H);
            if (biomeCols) std::memset(biomeCols, PLAINS, 256);
            if (metaOut) std::memset(metaOut, 0, size_t(16) * 16 * H);
            return;
        }
        // Basis dieses Chunks und der 8 Nachbarn (Erze/Bäume reichen über Chunk-Grenzen)
        const BaseChunk* bases[3][3];
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) bases[dx + 1][dz + 1] = &base(cx + dx, cz + dz);
        // Arbeitspuffer 48x48 Blöcke; Layout [(x*48+z)*128+y]
        constexpr int W = 48;
        std::vector<uint8_t> w(size_t(W) * W * H, AIR);
        for (int dx = 0; dx < 3; ++dx)
            for (int dz = 0; dz < 3; ++dz) {
                const BaseChunk& bc = *bases[dx][dz];
                for (int x = 0; x < 16; ++x)
                    for (int z = 0; z < 16; ++z)
                        std::memcpy(&w[(size_t(dx * 16 + x) * W + (dz * 16 + z)) * H], &bc.b[(x * 16 + z) * H], H);
            }
        // Verteilen der Erze, Bäume, Kakteen und des Schnees. Jedes Nachbar-Gebiet wird gegen das unberührte Gelände ausgewertet
        // (nicht gegen die Bäume eines anderen Gebiets) und danach in fester Reihenfolge zusammengeführt. So gelingt derselbe Baum
        // in jedem Durchlauf, und Stamm und Krone passen über Chunk-Grenzen zusammen.
        const std::vector<uint8_t> clean = w;
        std::vector<uint8_t> work = w;
        const int ox = (cx - 1) * 16, oz = (cz - 1) * 16;
        for (int X = cx - 1; X <= cx; ++X)
            for (int Z = cz - 1; Z <= cz; ++Z) {
                populate(work, W, ox, oz, X, Z);
                const int MG = 9;  // so weit reichen die Verteilungen über ihr Gebiet [X*16+8, X*16+24) hinaus
                const int lx0 = std::max(0, X * 16 + 8 - MG - ox), lx1 = std::min(W, X * 16 + 24 + MG - ox);
                const int lz0 = std::max(0, Z * 16 + 8 - MG - oz), lz1 = std::min(W, Z * 16 + 24 + MG - oz);
                for (int lx = lx0; lx < lx1; ++lx)
                    for (int lz = lz0; lz < lz1; ++lz) {
                        const size_t base = (size_t(lx) * W + lz) * H;
                        for (int y = 0; y < H; ++y) {
                            const uint8_t v = work[base + y];
                            if (v == clean[base + y]) continue;
                            uint8_t& f = w[base + y];
                            if (isLog(v)) f = v;                                                      // Stämme gehen vor
                            else if (v == AIR) { if (!isLog(f) && !isLeaves(f)) f = AIR; }            // ausgehoben (Lavaseen)
                            else if (isLeaves(v)) { if (f == AIR || isLeaves(f)) f = v; }             // Laub nur in freie Zellen
                            else if (v != AIR && !isLog(f) && !isLeaves(f)) f = v;                    // Erze, Erde unter Bäumen, Schnee, Kakteen
                            work[base + y] = clean[base + y];                                         // Arbeitskopie zurücksetzen
                        }
                    }
            }
        // ab 1.59: flachere Ufer. Nach dem Land kommt erst etwa zwei Blöcke breit nur 1 Block tiefes Wasser, dann 2, dann 3,
        // erst danach die volle Tiefe. Entschieden wird über das unveränderte Gelände (clean) der 3x3 Chunks, damit benachbarte
        // Chunks an ihrer Grenze dasselbe Ergebnis haben. Aufgefüllt wird nur Wasser, mit dem Boden des Gewässers (Sand, Kies,
        // sonst Erde).
        {
            int8_t land[W * W];  // (nicht static: mehrere Threads erzeugen gleichzeitig)
            uint8_t landTop[W * W];
            for (int lx = 0; lx < W; ++lx)
                for (int lz = 0; lz < W; ++lz) {
                    const uint8_t* col = &clean[(size_t(lx) * W + lz) * H];
                    int y = H - 1;
                    while (y > 0 && (col[y] == AIR || col[y] == WATER)) --y;
                    land[lx * W + lz] = int8_t(col[SEA_Y] != WATER && y >= SEA_Y ? 1 : 0);
                    landTop[lx * W + lz] = col[y];
                }
            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z) {
                    const int lx = 16 + x, lz = 16 + z;
                    uint8_t* col = &w[(size_t(lx) * W + lz) * H];
                    if (col[SEA_Y] != WATER || col[SEA_Y + 1] != AIR) continue;
                    // ab 1.91 (Geländestand 7): weiter hinaus und danach je Block gut einen Block tiefer, so fällt der Grund in Stufen
                    // ab statt nach 4 Blöcken senkrecht (vorher Sandwände bis 20 Blöcke hoch an tiefen Ozeanen)
                    const bool slope = terrain_ >= 7;
                    const int R = slope ? SHORE_SLOPE_R : 4;
                    float best = slope ? float(R * R) + 0.5f : 99.f;
                    uint8_t shore = DIRT;  // Boden des nächsten Landes: Sandstrand bleibt Sand
                    for (int dx = -R; dx <= R; ++dx)
                        for (int dz = -R; dz <= R; ++dz)
                            if (land[(lx + dx) * W + lz + dz] && float(dx * dx + dz * dz) < best) { best = float(dx * dx + dz * dz); shore = landTop[(lx + dx) * W + lz + dz]; }
                    if (best > (slope ? float(R * R) : 20.25f)) continue;
                    const float d = std::sqrt(best);
                    const int maxDepth = d < 2.5f ? 1 : (d < 3.5f ? 2 : (d <= 4.5f || !slope) ? 3 : 3 + int(std::lround((d - 4.5f) * SHORE_SLOPE + (d - 4.5f) * (d - 4.5f) * SHORE_SLOPE2)));
                    int floorY = SEA_Y;
                    while (floorY > 1 && col[floorY] == WATER) --floorY;
                    const int fillTo = SEA_Y - maxDepth;
                    if (floorY >= fillTo) continue;
                    const uint8_t fb = col[floorY];
                    const uint8_t mat = (shore == SAND || shore == SANDSTONE) ? uint8_t(SAND) : (fb == SAND || fb == GRAVEL || fb == DIRT) ? fb : uint8_t(DIRT);
                    for (int y = floorY + 1; y <= fillTo; ++y) if (col[y] == WATER) col[y] = mat;
                }
        }
        undergroundPools(w, W, clean, cx, cz);  // ab 1.69: unterirdische Seen und kleine Erdölteiche
        std::vector<uint8_t> wm(size_t(16) * 16 * H, 0);  // ab 1.70 Zustand der Blöcke im mittleren Chunk [(x*16+z)*H+y]
        undergroundRoom(w, W, wm, clean, cx, cz);    // ab 1.70: unterirdische Räume mit Möbeln
        basaltCave(w, W, wm, clean, cx, cz);         // ab 1.81: Basalthöhle mit dem Schwefelloch
        seaRuins(w, W, wm, cx, cz);                  // ab 2.36: versunkene Ruinen im Ozean
        decorateFeatureCaves(w, W, cx, cz);          // ab 1.75: Spinnweben, Nest, violettes Gras, Pilze (ab 1.76 ohne Bach)
        // ab 1.59: unter Wasser gibt es kein Gras, dort liegt Erde (die Ascheöde ist ab 1.89 entfernt)
        for (int z = 0; z < 16; ++z)
            for (int x = 0; x < 16; ++x) {
                uint8_t* col = &w[(size_t(16 + x) * W + (16 + z)) * H];
                for (int y = 0; y + 1 < H; ++y)
                    if (isGrassB(col[y]) && col[y + 1] == WATER) col[y] = DIRT;
            }
        // ab 1.62: Wildgras auf etwa jedem neunten Grasblock (jede Grassorte, auch auf den Inseln); fest aus der Lage, damit die
        // Zufallszahlen der übrigen Welt unverändert bleiben
        for (int z = 0; z < 16; ++z)
            for (int x = 0; x < 16; ++x) {
                uint8_t* col = &w[(size_t(16 + x) * W + (16 + z)) * H];
                int y = H - 2;
                while (y > 0 && col[y] == AIR) --y;
                if (y <= 0 || col[y + 1] != AIR) continue;
                const uint8_t g = col[y];
                if (g != GRASS && g != RUBY_GRASS && g != AZURE_GRASS && g != YELLOW_GRASS && g != RUST_GRASS) continue;
                uint32_t hh = uint32_t(cx * 16 + x) * 0x27d4eb2du ^ uint32_t(cz * 16 + z) * 0x165667b1u ^ uint32_t(seed_) * 0x9E3779B1u;
                hh ^= hh >> 15; hh *= 0x2c1b3c6du; hh ^= hh >> 12;
                if ((hh & 1023u) < 115u) col[y + 1] = WILD_GRASS;
            }
        sealFluids(w, W);  // ab 2.03
        // Mitte herauskopieren
        for (int y = 0; y < H; ++y)
            for (int z = 0; z < 16; ++z)
                for (int x = 0; x < 16; ++x) out[(y * 16 + z) * 16 + x] = w[(size_t(16 + x) * W + (16 + z)) * H + y];
        if (metaOut)  // ab 1.70: Zustand (Richtung der Möbel, Werkbank; Truhe mit Beute)
            for (int y = 0; y < H; ++y)
                for (int z = 0; z < 16; ++z)
                    for (int x = 0; x < 16; ++x) {
                        const uint8_t v = wm[(size_t(x) * 16 + z) * H + y];
                        if (!v) continue;
                        metaOut[(y * 16 + z) * 16 + x] = v;  // ab 1.73 ein Byte je Block
                    }
        if (biomeCols)
            for (int z = 0; z < 16; ++z)
                for (int x = 0; x < 16; ++x) biomeCols[z * 16 + x] = bases[1][1]->biome[x * 16 + z];
        trimCache(cx, cz);
    }

    // ---------- ab 2.36: versunkene Ruinen im Ozean (siehe Ruins.h) ----------
    std::unordered_map<int64_t, std::shared_ptr<const ruins::Plan>> ruinCache_;
    int seaFloor(int x, int z) {  // Höhe des Grunds unter dem Wasser, -1 = hier ist kein Wasser
        const int cx = x >= 0 ? x / 16 : -((-x + 15) / 16), cz = z >= 0 ? z / 16 : -((-z + 15) / 16);
        const uint8_t* col = &base(cx, cz).b[size_t((x - cx * 16) * 16 + (z - cz * 16)) * H];
        if (col[SEA_Y] != WATER) return -1;
        int y = SEA_Y;
        while (y > 1 && col[y] == WATER) --y;
        return y;
    }
    void seaRuins(std::vector<uint8_t>& w, int W, std::vector<uint8_t>& wm, int cx, int cz) {
        if (terrain_ < 11) return;
        const int X0 = cx * 16, Z0 = cz * 16;
        auto fl = [](int a) { return a >= 0 ? a / ruins::CELL : -((-a + ruins::CELL - 1) / ruins::CELL); };
        for (int gx = fl(X0 - ruins::REACH); gx <= fl(X0 + 15 + ruins::REACH); ++gx)
            for (int gz = fl(Z0 - ruins::REACH); gz <= fl(Z0 + 15 + ruins::REACH); ++gz) {
                const ruins::Site s = ruins::siteOf(uint32_t(seed_), gx, gz);
                if (!s.on || s.x + ruins::REACH < X0 || s.x - ruins::REACH > X0 + 15 || s.z + ruins::REACH < Z0 || s.z - ruins::REACH > Z0 + 15) continue;
                if (oceanAt(double(s.x), double(s.z)) < 0.30) continue;
                auto it = ruinCache_.find(key(gx, gz));
                if (it == ruinCache_.end()) {
                    if (ruinCache_.size() > 48) ruinCache_.clear();
                    auto p = std::make_shared<const ruins::Plan>(ruins::build(s, [this](int x, int z) { return seaFloor(x, z); }));
                    it = ruinCache_.emplace(key(gx, gz), std::move(p)).first;
                }
                for (const ruins::B& b : it->second->blocks) {
                    const int lx = b.x - X0, lz = b.z - Z0;
                    if (lx < 0 || lz < 0 || lx > 15 || lz > 15) continue;
                    uint8_t& c = w[(size_t(16 + lx) * W + size_t(16 + lz)) * H + size_t(b.y)];
                    if (c == BEDROCK || c == AIR) continue;
                    c = b.b;
                    wm[size_t(lx * 16 + lz) * H + size_t(b.y)] = b.m;
                }
            }
    }

    // ---------- ab 2.03: Wasser und Erdöl ruhen schon nach dem Erzeugen ----------
    // Wo eine Höhle an einen See, den Meeresgrund oder einen Erdölteich stößt, lag Flüssigkeit direkt neben (oder über) Luft und
    // floss gleich nach dem Laden los. Das veränderte den Chunk, der dann gespeichert werden musste: Beim Erkunden war das die
    // häufigste Ursache für veränderte Chunks (weit vor allem, was der Spieler selbst tut). Jetzt wird jede solche Luftzelle des
    // mittleren Chunks mit Gestein geschlossen (aus dem Boden darunter: Sand, Kies, Erde oder Stein). Liegt die freie Zelle im
    // Nachbarchunk, wird stattdessen die Flüssigkeitszelle am Rand geschlossen; so ist es an jeder Chunkgrenze dicht, egal was der
    // Nachbar sieht.
    static bool sealFluid(uint8_t b) { return b == WATER || b == OIL; }
    static bool sealFree(uint8_t b) { return b == AIR || b == WILD_GRASS; }
    static uint8_t sealMat(uint8_t below) {
        return (below == SAND || below == SANDSTONE || below == GRAVEL || below == DIRT) ? below : uint8_t(STONE);
    }
    static void sealFluids(std::vector<uint8_t>& w, int W) {
        auto at = [&](int lx, int y, int lz) -> uint8_t& { return w[(size_t(lx) * W + lz) * H + y]; };
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int lx = 16; lx < 32; ++lx)
            for (int lz = 16; lz < 32; ++lz)
                for (int y = 1; y < H - 1; ++y) {
                    uint8_t& b = at(lx, y, lz);
                    if (sealFree(b)) {
                        if (b == WILD_GRASS) continue;  // Wildgras am Ufer bleibt (das Wasser daneben steht auf gleicher Höhe)
                        bool wet = sealFluid(at(lx, y + 1, lz));
                        for (int d = 0; d < 4 && !wet; ++d) wet = sealFluid(at(lx + D4[d][0], y, lz + D4[d][1]));
                        if (wet) b = sealMat(at(lx, y - 1, lz));
                    } else if (sealFluid(b)) {
                        bool leak = false;  // freie Zelle im Nachbarchunk daneben
                        for (int d = 0; d < 4 && !leak; ++d) {
                            const int nx = lx + D4[d][0], nz = lz + D4[d][1];
                            if (nx >= 16 && nx < 32 && nz >= 16 && nz < 32) continue;
                            leak = at(nx, y, nz) == AIR;
                        }
                        if (leak) b = sealMat(at(lx, y - 1, lz));
                    }
                }
        // zweiter Blick: eine Flüssigkeitszelle über einer freien Zelle im eigenen Chunk ist oben schon erledigt (die freie Zelle wurde
        // geschlossen); nichts weiter zu tun
    }

    // ---------- ab 1.81 Schwefeltiefe ----------
    // Schwefelloch samt Raum (gleich in Oberwelt und Schwefeltiefe): Innenraum 9 x 5 x 9, Hülle aus Basalt (eine Schicht),
    // in der Mitte des Bodens eine Öffnung von 3 x 3, darunter 3 Blöcke Schwefelnebel; in den vier Ecken Schwefelkristalle.
    // set(lx, y, lz, block, meta) mit Koordinaten relativ zur Raummitte (0, Boden, 0); door: Seite des Durchgangs (-1 = keiner)
    template <class Set>
    static void portalRoom(const Set& set, int fy, int door, bool sulfurSide = false, bool open = false) {
        if (open) { portalOpen(set, fy, door); return; }  // ab 1.85 in der Schwefeltiefe frei stehend
        // ab 1.84 nach der Vorlage: eine Höhlenkammer mit rauen Basaltwänden und unebener Decke (mit leuchtenden Schwefeladern),
        // Boden aus Basaltziegeln, vier Ziegelpfeiler mit breiten Kapitellen und Kristallen, in der Mitte ein abgesenktes Becken mit
        // Ziegelrand und dem wirbelnden Nebel; ein paar Salzkrusten am Boden, eine Fackel am Eingang
        auto hsh = [](int x, int y, int z) { uint32_t h = uint32_t(x * 73856093) ^ uint32_t(y * 19349663) ^ uint32_t(z * 83492791) ^ 0x51A7u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return float(h & 1023u) / 1023.f; };
        for (int x = -6; x <= 6; ++x)
            for (int z = -6; z <= 6; ++z)
                for (int y = fy - 4; y <= fy + 7; ++y) {
                    const int ax = std::abs(x), az = std::abs(z), m = std::max(ax, az);
                    const bool outerCorner = (ax == 6 && az == 6) || (y == fy + 7 && m >= 5) || (y >= fy + 6 && ax >= 5 && az >= 5);
                    const float r = hsh(x, y, z);
                    uint8_t b = BASALT_B;
                    if (y < fy - 1) b = (ax <= 1 && az <= 1 && y >= fy - 3) ? uint8_t(SULFUR_MIST_B) : ((ax <= 2 && az <= 2 && y >= fy - 3) ? uint8_t(BASALT_BRICK_B) : uint8_t(BASALT_B));
                    else if (y == fy - 1) b = (ax <= 1 && az <= 1) ? uint8_t(SULFUR_MIST_B) : uint8_t(BASALT_BRICK_B);  // Nebel und abgesenkter Rand
                    else if (y == fy) b = (ax <= 2 && az <= 2) ? uint8_t(AIR) : (m <= 4 ? uint8_t(BASALT_BRICK_B) : uint8_t(BASALT_B));  // Ziegelboden
                    else if (m <= 4 && y <= fy + 5) b = AIR;                                           // Kammer
                    else if (m == 5 && y <= fy + 4 && r < 0.45f) b = AIR;                              // raue Wände
                    else if (m <= 4 && y == fy + 6 && r < 0.5f) b = AIR;                               // unebene Decke
                    else if (m <= 2 && y == fy + 7 && r < 0.25f) b = AIR;
                    else if (y >= fy + 5 && r > 0.86f) b = SULFUR_BLOCK_B;                             // leuchtende Adern in der Decke
                    if (outerCorner || (m == 6 && r < 0.25f) || (y == fy + 7 && r < 0.3f)) continue;   // außen rund und rau (dort bleibt, was war)
                    set(x, y, z, b, uint8_t(0));
                }
        // Pfeiler aus Basaltziegeln in den vier Ecken, oben ein breites Kapitell; an der Innenseite je ein Schwefelkristall
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2) {
                const int px = 4 * sx, pz = 4 * sz;
                for (int y = fy + 1; y <= fy + 6; ++y) set(px, y, pz, BASALT_BRICK_B, uint8_t(0));
                set(px - sx, fy + 5, pz, BASALT_BRICK_B, uint8_t(0)); set(px, fy + 5, pz - sz, BASALT_BRICK_B, uint8_t(0));
                set(px - sx, fy + 5, pz - sz, BASALT_BRICK_B, uint8_t(0));
                set(px, fy + 1, pz - sz, BASALT_BRICK_B, uint8_t(0)); set(px - sx, fy + 1, pz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));  // Sockel
                // Kristall vor der Innenseite (zur Kammermitte in x), am Pfeiler befestigt: Wand im Westen (sx < 0) bzw. Osten
                set(px - sx, fy + 3, pz, SULFUR_CRYSTAL_B, uint8_t(2 + (sx < 0 ? 3 : 1)));
            }
        // Salzkrusten am Boden und eine Fackel neben dem Eingang
        set(-3, fy + 1, 3, MARBLE_SLAB, uint8_t(0)); set(3, fy + 1, -3, MARBLE_SLAB, uint8_t(0)); set(-2, fy + 1, -4, MARBLE_SLAB, uint8_t(0));  // flache Krusten
        if (door >= 0) {  // Durchgang 3 breit, 3 hoch in der Wandmitte (durch beide Wandlagen)
            static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
            for (int t = 5; t <= 6; ++t)
                for (int a = -1; a <= 1; ++a)
                    for (int y = fy + 1; y <= fy + 3; ++y) {
                        const int x = DX[door] != 0 ? t * DX[door] : a, z = DZ[door] != 0 ? t * DZ[door] : a;
                        set(x, y, z, AIR, uint8_t(0));
                    }
            // Schwefelfackel auf dem Boden neben dem Durchgang (innen), nur in der Schwefeltiefe; ab 1.88 in der Oberwelt keine
            // gewöhnliche Fackel mehr (dort leuchten nur die Schwefelkristalle)
            const int tx = DX[door] != 0 ? 4 * DX[door] : 2, tz = DZ[door] != 0 ? 4 * DZ[door] : 2;
            if (sulfurSide) set(tx, fy + 1, tz, SULFUR_TORCH_B, uint8_t(0));
        }
    }
    // ab 1.85: das Schwefelloch der Schwefeltiefe steht frei auf der ebenen Fläche, ohne Kammer, Wände und Decke: ein Boden aus
    // Basaltziegeln (Radius 4) mit dem abgesenkten Nebelbecken in der Mitte, vier niedrige Ziegelpfeiler mit je einem
    // Schwefelkristall obenauf und eine Schwefelfackel. Darüber wird alles frei geräumt; das Gelände ringsum bleibt, wie es ist.
    template <class Set>
    static void portalOpen(const Set& set, int fy, int door) {
        for (int x = -8; x <= 8; ++x)
            for (int z = -8; z <= 8; ++z) {
                const int ax = std::abs(x), az = std::abs(z), m = std::max(ax, az);
                if (x * x + z * z <= 64) for (int y = fy + 1; y <= fy + 16; ++y) set(x, y, z, AIR, uint8_t(0));  // frei darüber
                if (m > 4) continue;
                set(x, fy, z, (ax <= 2 && az <= 2) ? uint8_t(AIR) : uint8_t(BASALT_BRICK_B), uint8_t(0));  // Ziegelboden, Becken offen
                set(x, fy - 1, z, (ax <= 1 && az <= 1) ? uint8_t(SULFUR_MIST_B) : uint8_t(BASALT_BRICK_B), uint8_t(0));
                if (m <= 2)
                    for (int y = fy - 4; y <= fy - 2; ++y)
                        set(x, y, z, (ax <= 1 && az <= 1 && y >= fy - 3) ? uint8_t(SULFUR_MIST_B) : uint8_t(BASALT_BRICK_B), uint8_t(0));
            }
        for (int sx = -1; sx <= 1; sx += 2)
            for (int sz = -1; sz <= 1; sz += 2) {
                const int px = 4 * sx, pz = 4 * sz;
                for (int y = fy + 1; y <= fy + 3; ++y) set(px, y, pz, BASALT_BRICK_B, uint8_t(0));
                set(px, fy + 4, pz, SULFUR_CRYSTAL_B, uint8_t(0));  // Kristall steht auf dem Pfeiler
                set(px - sx, fy + 1, pz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT)); set(px, fy + 1, pz - sz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));  // Sockel
            }
        if (door >= 0) {
            static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
            const int tx = DX[door] != 0 ? 4 * DX[door] : 2, tz = DZ[door] != 0 ? 4 * DZ[door] : 2;
            set(tx, fy + 1, tz, SULFUR_TORCH_B, uint8_t(0));
        }
    }
    // Basalthöhle in der Oberwelt: in etwa jedem 90. Chunk wird eine versucht; mindestens 10 Blöcke unter der Oberfläche,
    // über der Lava, ohne Wasser in der Nähe, und nur wenn eine Höhle nah genug ist: ein kurzer Gang (Basalt) führt hinein.
    void basaltCave(std::vector<uint8_t>& w, int W, std::vector<uint8_t>& wm, const std::vector<uint8_t>& clean, int cx, int cz) const {
        uint32_t h = poolHash(seed_, cx, cz, 0x5F0E1u);
        if (h % 90u != 0u) return;
        auto at = [&](int lx, int y, int lz) -> uint8_t& { return w[(size_t(16 + lx) * W + (16 + lz)) * H + y]; };
        auto metaAt = [&](int lx, int y, int lz) -> uint8_t& { return wm[(size_t(lx) * 16 + lz) * H + y]; };
        const uint8_t* col = &clean[(size_t(16 + 7) * W + (16 + 7)) * H];
        int surf = H - 1;
        while (surf > 0 && (col[surf] == AIR || col[surf] == WATER || isLeaves(col[surf]) || isLog(col[surf]))) --surf;
        const int yLo = 16, yHi = std::min(surf, SEA_Y) - 10 - 7;
        if (yHi < yLo) return;
        h = poolHash(int64_t(h), cx, cz, 0x77u);
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        const int start = yLo + int(h % uint32_t(yHi - yLo + 1));
        for (int k = 0; k <= yHi - yLo; ++k) {
            const int fy = yLo + (start - yLo + k) % (yHi - yLo + 1);
            bool bad = false;
            for (int x = 1; x <= 13 && !bad; ++x)
                for (int z = 1; z <= 13 && !bad; ++z)
                    for (int y = fy - 5; y <= fy + 7 && !bad; ++y) { const uint8_t b = at(x, y, z); if (isLiquid(b)) bad = true; }
            if (bad) continue;
            // Höhle in der Nähe: von einer Wandmitte bis zu 8 Blöcke nach außen eine freie Zelle in Bodenhöhe + 1..2
            int side = -1, len = 99;
            for (int sd = 0; sd < 4; ++sd)
                for (int t = 1; t <= 8; ++t) {
                    const int tx = 7 + DX[sd] * (6 + t), tz = 7 + DZ[sd] * (6 + t);
                    if (tx < 0 || tx > 15 || tz < 0 || tz > 15) break;
                    if (at(tx, fy + 1, tz) == AIR && at(tx, fy + 2, tz) == AIR) { if (t < len) { len = t; side = sd; } break; }
                }
            if (side < 0) continue;
            portalRoom([&](int x, int y, int z, uint8_t b, uint8_t m) { if (y > 0 && y < H && 7 + x >= 0 && 7 + x <= 15 && 7 + z >= 0 && 7 + z <= 15) { at(7 + x, y, 7 + z) = b; metaAt(7 + x, y, 7 + z) = m; } }, fy, side);
            for (int t = 0; t < len; ++t) {  // Gang zur Höhle, 3 breit und 3 hoch, in Basalt gefasst
                const int tx = 7 + DX[side] * (7 + t), tz = 7 + DZ[side] * (7 + t);
                for (int a = -2; a <= 2; ++a)
                    for (int y = fy; y <= fy + 4; ++y) {
                        const int qx = DX[side] != 0 ? tx : tx + a, qz = DZ[side] != 0 ? tz : tz + a;
                        if (qx < 0 || qx > 15 || qz < 0 || qz > 15) continue;
                        const bool inner = std::abs(a) <= 1 && y >= fy + 1 && y <= fy + 3;
                        uint8_t& b = at(qx, y, qz);
                        if (inner) b = AIR;
                        else if (b != AIR) b = BASALT_B;
                        metaAt(qx, y, qz) = 0;
                    }
            }
            return;
        }
    }
    // Ein Chunk der Schwefeltiefe (oder Grundgestein an der Grenze, Basalt hinter dem Ostrand)
    void generateSulfur(int cx, int cz, uint8_t* out, uint8_t* biomeCols, uint8_t* metaOut, int sdVer) const {
        std::memset(out, AIR, size_t(16) * 16 * H);
        if (biomeCols) std::memset(biomeCols, RIFT_EDGE, 256);
        auto put = [&](int lx, int y, int lz, uint8_t b, uint8_t m = 0) {
            if (lx < 0 || lx > 15 || lz < 0 || lz > 15 || y < 0 || y >= H) return;
            out[(y * 16 + lz) * 16 + lx] = b;
            if (metaOut) metaOut[(y * 16 + lz) * 16 + lx] = m;
        };
        auto get = [&](int lx, int y, int lz) -> uint8_t { return (lx < 0 || lx > 15 || lz < 0 || lz > 15 || y < 0 || y >= H) ? uint8_t(AIR) : out[(y * 16 + lz) * 16 + lx]; };
        if (!sulfur::inZoneChunk(cx)) {  // Grenze: alles Grundgestein (Oberwelt) bzw. Basalt (hinter dem Ostrand)
            const uint8_t fill = sulfur::borderChunk(cx) ? uint8_t(BEDROCK) : uint8_t(BASALT_B);
            for (int y = 0; y < H; ++y) for (int z = 0; z < 16; ++z) for (int x = 0; x < 16; ++x) put(x, y, z, fill);
            return;
        }
        const sulfur::Gen& g = sd_;
        const int ox = cx * 16, oz = cz * 16;
        const int P = sulfur::SD_POOL_Y;
        // Höhen mit einem Rand von 3 (Klippenkanten, Ufer, Treppen)
        int hh[22][22];
        for (int x = -3; x < 19; ++x) for (int z = -3; z < 19; ++z) hh[x + 3][z + 3] = g.height(ox + x, oz + z);
        auto HT = [&](int x, int z) { return hh[x + 3][z + 3]; };
        // ab 1.84 Sudbecken auf verschiedenen Stufen: am Hang bis zu drei runde Becken hintereinander, jedes tiefer als das vorige,
        // mit Salzrand; aus einer Kerbe im Rand fließt der Sud ins nächste Becken hinab. Die Fläche um ein Becken wird auf seine Höhe
        // gebracht (zum Tal hin entsteht so eine kleine Staumauer)
        int poolLvl[22][22], poolDepth[22][22]; bool saltRim[22][22];
        for (int i = 0; i < 22; ++i) for (int j = 0; j < 22; ++j) { poolLvl[i][j] = -1; poolDepth[i][j] = 0; saltRim[i][j] = false; }
        // Brücken (zwischengespeichert, die Nachbarchunks fragen dieselben ab); ein Becken liegt nie an einem Brückenende
        struct BrC { bool ok; sulfur::Gen::Bridge br; };
        static thread_local std::unordered_map<int64_t, BrC> brCache;
        if (brCache.size() > 8192) brCache.clear();
        auto bridgeAt = [&](bool alongZ, int line, int seg, sulfur::Gen::Bridge& br) {
            const int64_t key = (int64_t(alongZ) << 62) ^ (int64_t(uint32_t(line)) << 24) ^ int64_t(uint32_t(seg) & 0xFFFFFFu) ^ (int64_t(g.s) << 40) ^ (int64_t(sdVer >= 185) << 61);
            auto it = brCache.find(key);
            if (it == brCache.end()) { BrC c; c.ok = g.bridgeOn(alongZ, line, seg, c.br, sdVer); it = brCache.emplace(key, c).first; }
            br = it->second.br;
            return it->second.ok;
        };
        auto nearBridgeEnd = [&](float px, float pz, float r) {
            for (int alongZ = 0; alongZ < 2; ++alongZ) {
                const float v = alongZ ? px : pz, t = alongZ ? pz : px;
                const int line = sulfur::Gen::lineOf(int(std::floor(v)));
                if (std::fabs(v - float(line)) > r + 2.f) continue;
                for (int seg = int(std::floor((t - 180.f) / 80.f)); seg <= int(std::floor((t + 8.f) / 80.f)); ++seg) {
                    sulfur::Gen::Bridge br;
                    if (!bridgeAt(alongZ != 0, line, seg, br)) continue;
                    if (std::fabs(t - float(br.a)) < r + 5.f || std::fabs(t - float(br.b)) < r + 5.f) return true;
                }
            }
            return false;
        };
        for (int gx = int(std::floor((ox - 70) / 48.f)); gx <= int(std::floor((ox + 86) / 48.f)); ++gx)
            for (int gz = int(std::floor((oz - 70) / 48.f)); gz <= int(std::floor((oz + 86) / 48.f)); ++gz) {
                if (sulfur::hf(gx, gz, g.s + 70u) > 0.55f) continue;
                float cxp = gx * 48.f + 8.f + 32.f * sulfur::hf(gx, gz, g.s + 71u), czp = gz * 48.f + 8.f + 32.f * sulfur::hf(gx, gz, g.s + 72u);
                if (sulfur::Gen::portalDist(int(cxp), int(czp)) < 40.f) continue;
                int lvl = g.height(int(cxp), int(czp));
                if (lvl < P + 8 || lvl > 92) continue;
                float bdx = 0.f, bdz = 0.f; int bh = lvl;
                for (int k = 0; k < 8; ++k) {
                    const float dx = std::cos(k * 0.7853982f), dz = std::sin(k * 0.7853982f);
                    const int hq = g.height(int(cxp + dx * 14.f), int(czp + dz * 14.f));
                    if (hq < bh) { bh = hq; bdx = dx; bdz = dz; }
                }
                float rad = 3.5f + 3.f * sulfur::hf(gx, gz, g.s + 73u);
                const int n = bh < lvl - 3 ? 1 + int(sulfur::hf(gx, gz, g.s + 74u) * 2.99f) : 1;
                for (int pi = 0; pi < n; ++pi) {
                    if (nearBridgeEnd(cxp, czp, rad + 2.5f)) break;
                    float nrad = 0.f, ncx = 0.f, ncz = 0.f; int nlvl = -1;
                    if (pi + 1 < n) {
                        nrad = 3.f + 3.f * sulfur::hf(gx * 7 + pi, gz, g.s + 75u);
                        ncx = cxp + bdx * (rad + nrad + 2.5f); ncz = czp + bdz * (rad + nrad + 2.5f);
                        nlvl = g.height(int(ncx), int(ncz));
                        if (nlvl > lvl - 3 || nlvl < P + 2) nlvl = -1;
                    }
                    for (int x = -3; x < 19; ++x)
                        for (int z = -3; z < 19; ++z) {
                            const float dx = ox + x + 0.5f - cxp, dz = oz + z + 0.5f - czp, d = std::sqrt(dx * dx + dz * dz);
                            if (d >= rad + 2.5f) continue;
                            int& ht = hh[x + 3][z + 3];
                            if (ht > lvl + 12) continue;  // Felsnadel daneben bleibt stehen
                            ht = lvl;
                            const int ix = x + 3, iz = z + 3;
                            if (d < rad) { poolLvl[ix][iz] = lvl; poolDepth[ix][iz] = d < rad - 1.f ? 2 : 1; }
                            else if (d < rad + 1.3f) saltRim[ix][iz] = true;
                            // Kerbe zum nächsten Becken: der Sud läuft über den Rand hinab
                            if (nlvl >= 0 && d >= rad - 0.5f) {
                                const float along = dx * bdx + dz * bdz, side = std::fabs(-dx * bdz + dz * bdx);
                                if (along > 0.f && side < 0.9f) { poolLvl[ix][iz] = lvl; poolDepth[ix][iz] = 1; saltRim[ix][iz] = false; }
                            }
                        }
                    if (nlvl < 0) break;
                    cxp = ncx; czp = ncz; rad = nrad; lvl = nlvl;
                }
            }
        // 3D-Felder grob (alle 4 Blöcke) und dazwischen linear: Salzadern, Schwefeladern, zwei Felder für Gänge, Hallen
        constexpr int NF = 5, GX = 5, GY = H / 4 + 1;
        static thread_local std::vector<float> fld;
        fld.assign(size_t(NF) * GX * GX * GY, 0.f);
        auto FI = [&](int f, int i, int j, int k) -> float& { return fld[((size_t(f) * GX + i) * GX + j) * GY + k]; };
        for (int i = 0; i < GX; ++i)
            for (int j = 0; j < GX; ++j)
                for (int k = 0; k < GY; ++k) {
                    const float wx = float(ox + i * 4), wz = float(oz + j * 4), wy = float(k * 4);
                    FI(0, i, j, k) = sulfur::vnoise3(wx / 7.f, wy / 5.f, wz / 7.f, g.s + 80u);
                    FI(1, i, j, k) = sulfur::vnoise3(wx / 6.f, wy / 6.f, wz / 6.f, g.s + 81u);
                    FI(2, i, j, k) = sulfur::vnoise3(wx / 20.f, wy / 12.f, wz / 20.f, g.s + 90u);
                    FI(3, i, j, k) = sulfur::vnoise3(wx / 20.f, wy / 12.f, wz / 20.f, g.s + 91u);
                    FI(4, i, j, k) = sulfur::vnoise3(wx / 28.f, wy / 16.f, wz / 28.f, g.s + 92u);
                }
        auto F3 = [&](int f, int x, int y, int z) {
            const int i = x >> 2, j = z >> 2, k = y >> 2;
            const float fx = (x & 3) * 0.25f, fz = (z & 3) * 0.25f, fy = (y & 3) * 0.25f;
            auto L = [](float a, float b, float t) { return a + (b - a) * t; };
            const float c00 = L(FI(f, i, j, k), FI(f, i + 1, j, k), fx), c10 = L(FI(f, i, j + 1, k), FI(f, i + 1, j + 1, k), fx);
            const float c01 = L(FI(f, i, j, k + 1), FI(f, i + 1, j, k + 1), fx), c11 = L(FI(f, i, j + 1, k + 1), FI(f, i + 1, j + 1, k + 1), fx);
            return L(L(c00, c10, fz), L(c01, c11, fz), fy);
        };
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z) {
                const int wx = ox + x, wz = oz + z, top = HT(x, z);
                put(x, 0, z, BEDROCK);
                for (int y = 1; y <= top && y < H - 1; ++y) {
                    uint8_t b = BASALT_B;
                    if (y < top - 2 && F3(0, x, y, z) > 0.80f) b = MARBLE;                 // Salzadern (unter der Oberfläche)
                    else if (F3(1, x, y, z) > (y < top - 3 ? 0.815f : 0.86f)) b = SULFUR_BLOCK_B;  // Schwefeladern (selten auch an der Oberfläche)
                    put(x, y, z, b);
                }
                for (int y = top + 1; y <= P; ++y) put(x, y, z, SUD);
                if (poolLvl[x + 3][z + 3] >= 0) {  // ab 1.84 Becken am Hang
                    const int d = poolDepth[x + 3][z + 3];
                    for (int y = top - d + 1; y <= top; ++y) put(x, y, z, SUD);
                    put(x, top - d, z, d >= 2 ? uint8_t(BASALT_B) : uint8_t(MARBLE));
                }
                // Nachbarn: tiefste Höhe ringsum (Klippe), Sud in der Nähe (Ufer)
                int lowN = top, lowN2 = top;
                for (const auto& d : D4) lowN = std::min(lowN, HT(x + d[0], z + d[1]));
                for (int dx = -2; dx <= 2; ++dx) for (int dz = -2; dz <= 2; ++dz) lowN2 = std::min(lowN2, HT(x + dx, z + dz));
                const float cn = sulfur::fbm(wx / 8.f, wz / 8.f, g.s + 40u, 2);
                if (poolLvl[x + 3][z + 3] >= 0) continue;
                if (saltRim[x + 3][z + 3]) { put(x, top, z, MARBLE); if (sulfur::hf(wx, wz, g.s + 76u) < 0.5f) put(x, top + 1, z, MARBLE); continue; }
                if (top >= P - 1 && top <= P + 2 && lowN2 < P && cn > 0.30f) {          // Salz am Ufer (auch Inselränder)
                    put(x, top, z, MARBLE);
                    if (cn > 0.55f) put(x, top - 1, z, MARBLE);
                } else if (top - lowN >= 4) {                                           // Klippenkante: Salzkappe, darunter Salzzapfen
                    if (cn > 0.30f) {
                        const float hv = sulfur::hf(wx, wz, g.s + 41u);
                        const int drip = 1 + (hv < 0.72f ? 0 : 1 + int((hv - 0.72f) * 14.f));  // dünne Kappe, einzelne Zapfen hängen herab
                        for (int y = top, k = 0; k < drip && y > lowN; --y, ++k) put(x, y, z, MARBLE);
                    }
                } else if (top > P + 2 && cn > 0.84f) put(x, top, z, MARBLE);           // Salzflecken auf den Terrassen
                // Spitzen der Felsnadeln: leuchtend gelbgrün (Schwefel, obenauf ein Kristall)
                if (top >= 70) {
                    bool peak = true; int same = 0;
                    for (int dx = -1; dx <= 1 && peak; ++dx) for (int dz = -1; dz <= 1 && peak; ++dz) if (dx || dz) { const int hn = HT(x + dx, z + dz); if (hn > top) peak = false; else if (hn == top) ++same; }
                    if (peak && same <= 3 && top - lowN2 >= 6) { put(x, top, z, SULFUR_BLOCK_B); put(x, top - 1, z, SULFUR_BLOCK_B); put(x, top + 1, z, SULFUR_CRYSTAL_B, 0); }
                }
                // Kristalle: selten am Ufer und auf Terrassen
                if (get(x, top, z) != SUD && top + 1 > P && sulfur::hf(wx, wz, g.s + 42u) < (lowN2 < P ? 0.02f : 0.0015f)) put(x, top + 1, z, SULFUR_CRYSTAL_B);
                // (ab 1.84 keine Basalttreppen mehr an den Hängen: das Gelände ist fließend)
            }
        // Höhlen: gewundene Gänge (beide Gangfelder nahe 0,5) und Hallen (Sud gibt es unten in den Schwefelseen). Unter Sud an der Oberfläche
        // bleibt eine dicke Decke; an Klippen dürfen Gänge bis knapp unter die Oberkante reichen (Höhleneingänge)
        static thread_local std::vector<uint8_t> cave;
        cave.assign(size_t(16) * 16 * H, 0);
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z) {
                const int top = HT(x, z);
                int lowN = top; for (const auto& d : D4) lowN = std::min(lowN, HT(x + d[0], z + d[1]));
                int lowN3 = top; for (int dx = -3; dx <= 3; ++dx) for (int dz = -3; dz <= 3; ++dz) lowN3 = std::min(lowN3, HT(x + dx, z + dz));
                const bool wet = top < P || lowN < P || poolLvl[x + 3][z + 3] >= 0;
                if (sulfur::Gen::portalDist(ox + x, oz + z) < 14.f) continue;  // keine Höhle unter dem Raum mit dem Schwefelloch
                // an Terrassenkanten (nicht an den hohen Säulen) dürfen Gänge am Fuß der Klippe ins Freie führen
                // sonst bleiben Gänge unter dem Gelände ringsum (Säulen und schmale Grate werden nicht durchlöchert)
                const int yMax = wet ? std::min(top, lowN3) - 6 : ((top - lowN >= 5 && top - lowN <= 14) ? std::min(top - 1, lowN + 4) : std::min(top - 5, lowN3 - 3));
                for (int y = 5; y <= yMax && y < H - 2; ++y) {
                    const float a = F3(2, x, y, z) - 0.5f, b = F3(3, x, y, z) - 0.5f;
                    const bool tunnel = a * a + b * b < 0.0036f;
                    const bool hall = F3(4, x, y, z) > 0.735f && y < top - 7;
                    if (!tunnel && !hall) continue;
                    const uint8_t here = get(x, y, z);
                    if (here == AIR || here == SUD || here == BEDROCK) continue;
                    put(x, y, z, AIR);
                    cave[(size_t(x) * 16 + z) * H + y] = 1;
                }
            }
        // Schwefelseen ganz unten (wie die Lavaseen der Oberwelt, mit derselben Form): Sud bis Höhe 6, darunter und am Ufer Basalt,
        // darüber eine flache Halle; am Ufer wachsen Kristalle, weißes Salz säumt den See
        {
            const int T = lavafeat::TOP;
            lavafeat::forNear(int64_t(seed_) ^ 0x5D1F5EEDLL, ox, oz, ox + 15, oz + 15, [&](const lavafeat::Lake& L) {
                for (int x = 0; x < 16; ++x)
                    for (int z = 0; z < 16; ++z) {
                        const float m = lavafeat::metric(L, ox + x + 0.5f, oz + z + 0.5f);
                        if (m >= 1.45f) continue;
                        const int top = HT(x, z);
                        auto setc = [&](int y, uint8_t b) { if (y >= 2 && y < top - 4) put(x, y, z, b); };
                        if (m < 1.f) {
                            const int d = m < 0.7f ? L.depth : (m < 0.88f ? 2 : 1);
                            for (int y = T - d + 1; y <= T; ++y) setc(y, SUD);
                            if (get(x, T - d, z) == AIR || get(x, T - d, z) == SUD) setc(T - d, BASALT_B);
                        } else {
                            for (int y = T - L.depth; y <= T; ++y) { const uint8_t q = get(x, y, z); if (q == AIR || q == SUD) setc(y, BASALT_B); }
                            if (m < 1.2f) setc(T, MARBLE);  // Salzrand
                        }
                        const float k = std::sqrt(std::max(0.f, 1.f - (m / 1.45f) * (m / 1.45f)));
                        const int ctop = T + 1 + std::max(1, int(std::lround(float(L.air) * k)));
                        for (int y = T + 1; y <= ctop; ++y) if (y < top - 4) { put(x, y, z, AIR); cave[(size_t(x) * 16 + z) * H + y] = 1; }
                        if (m >= 1.f && m < 1.35f && sulfur::hf(ox + x, oz + z, g.s + 96u) < 0.06f && T + 1 < top - 4) put(x, T + 1, z, SULFUR_CRYSTAL_B, 0);
                    }
            });
        }
        // Schwefelkristalle in den Höhlen: am Boden, an der Decke und an den Wänden
        auto solidAt = [&](int x, int y, int z) { const uint8_t b = get(x, y, z); return b == BASALT_B || b == MARBLE || b == SULFUR_BLOCK_B; };
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z)
                for (int y = 7; y < H - 2; ++y) {
                    if (!cave[(size_t(x) * 16 + z) * H + y] || get(x, y, z) != AIR) continue;
                    const float r = sulfur::hf3(ox + x, y, oz + z, g.s + 95u);
                    // ab 1.83 nur noch halb so viele
                    if (r < 0.0175f && solidAt(x, y - 1, z)) { put(x, y, z, SULFUR_CRYSTAL_B, 0); continue; }
                    if (r > 0.9875f && solidAt(x, y + 1, z)) { put(x, y, z, SULFUR_CRYSTAL_B, 1); continue; }
                    if (r > 0.5f && r < 0.515f) {
                        static const int WD[4][3] = {{0, -1, 0}, {1, 0, 1}, {0, 1, 2}, {-1, 0, 3}};  // Wand im Norden, Osten, Süden, Westen
                        for (const auto& d : WD)
                            if (x + d[0] >= 0 && x + d[0] < 16 && z + d[1] >= 0 && z + d[1] < 16 && solidAt(x + d[0], y, z + d[1])) { put(x, y, z, SULFUR_CRYSTAL_B, uint8_t(2 + d[2])); break; }
                    }
                }
        // Brücken mit Bögen und Pfeilern
        auto bridges = [&](bool alongZ) {
            const int vLo = alongZ ? ox - 2 : oz - 2, vHi = alongZ ? ox + 17 : oz + 17;  // Querlage (Linie)
            const int tLo = alongZ ? oz : ox, tHi = tLo + 15;                         // Längslage
            for (int line = sulfur::Gen::lineOf(vLo); line <= vHi + 32; line += 32) {
                if (line - 1 > vHi || line + 1 < vLo) continue;
                for (int seg = int(std::floor((tLo - 180) / 80.f)); seg <= int(std::floor((tHi + 8) / 80.f)); ++seg) {
                    sulfur::Gen::Bridge br;
                    if (!bridgeAt(alongZ, line, seg, br)) continue;
                    if (br.b < tLo || br.a > tHi) continue;
                    for (int t = std::max(br.a, tLo); t <= std::min(br.b, tHi); ++t)
                        for (int q = -1; q <= 1; ++q) {
                            const int wx = alongZ ? line + q : t, wz = alongZ ? t : line + q;
                            const int lx = wx - ox, lz = wz - oz;
                            if (lx < 0 || lx > 15 || lz < 0 || lz > 15) continue;
                            const int deck = br.deck;
                            put(lx, deck, lz, BASALT_BRICK_B);
                            for (int y = deck + 1; y <= deck + 4; ++y) if (get(lx, y, lz) != AIR && t > br.a && t < br.b) put(lx, y, lz, AIR);
                            if (q != 0 && t > br.a && t < br.b) put(lx, deck + 1, lz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));  // Brüstung
                            // Pfeiler alle 12 Blöcke bis zum Grund, dazwischen ein Bogen
                            const int rel = t - br.a, k = rel % 12;
                            const bool pillar = k <= 1 && rel > 3 && br.b - t > 3;
                            int under;
                            if (pillar) under = 0;
                            else { const float u = float(k - 1) / 11.f; under = deck - 1 - int(1.f + 5.f * (1.f - std::sin(3.14159265f * std::min(1.f, std::max(0.f, u))))); }
                            for (int y = deck - 1; y >= 1; --y) {
                                if (!pillar && y < under) break;
                                const uint8_t b = get(lx, y, lz);
                                if (b != AIR && b != SUD) break;
                                put(lx, y, lz, BASALT_BRICK_B);
                            }
                        }
                }
            }
        };
        bridges(true);
        bridges(false);
        // ab 1.83 lange, flache Brücken aus Basaltziegeln quer über die großen Sudseen (zum Wandern): Linien alle 96 Blöcke; eine Brücke
        // überspannt einen ganzen See von Ufer zu Ufer, Deck 4 über dem Sud, 3 breit mit Brüstung, Pfeiler alle 8 Blöcke mit Bögen
        // dazwischen; an beiden Enden führen Treppen vom Ufer hinauf
        auto lakeBridges = [&](bool alongZ) {
            const int vLo = alongZ ? ox - 2 : oz - 2, vHi = alongZ ? ox + 17 : oz + 17;
            const int tLo = alongZ ? oz : ox, tHi = tLo + 15;
            const int first = int(std::floor((vLo - 16 - 2) / 96.f)) * 96 + 16;
            for (int line = first; line <= vHi + 2; line += 96) {
                if (line + 2 < vLo || line - 2 > vHi) continue;
                auto isLake = [&](int t) { const int wx = alongZ ? line : t, wz = alongZ ? t : line; return g.lake(wx, wz) < sulfur::Gen::LAKE_T && sulfur::Gen::portalDist(wx, wz) > 40.f; };
                // ab 1.88: jeder See, der (mit seinen Rampen) in diesen Chunk reicht, wird für sich geprüft. Bis 1.87 nur der erste,
                // den der Chunk fand: lagen auf einer Linie zwei Seen dicht hintereinander, fehlte im einen Chunk die Brücke, die der
                // Nachbarchunk baute, und sie endete mitten über dem Sud.
                for (int t0 = tLo - 9; t0 <= tHi + 9; ++t0) {
                if (!isLake(t0)) continue;
                int a = t0, b = t0;
                while (a > t0 - 320 && isLake(a - 1)) --a;
                while (b < t0 + 320 && isLake(b + 1)) ++b;
                t0 = b;  // der nächste See beginnt frühestens dahinter
                if (!isLake(a - 1) && !isLake(b + 1)) {} else continue;  // zu lang
                if (b - a < 20 || b - a > 300) continue;  // gleiche Wahl in jedem Chunk (hängt nur von a und b ab)
                if (sulfur::hf(line, a, g.s + 120u) > 0.6f) continue;  // nicht über jeden See
                const int deck = P + 4;
                for (int t = std::max(a - 8, tLo); t <= std::min(b + 8, tHi); ++t)
                    for (int q = -2; q <= 2; ++q) {
                        const int wx = alongZ ? line + q : t, wz = alongZ ? t : line + q;
                        const int lx = wx - ox, lz = wz - oz;
                        if (lx < 0 || lx > 15 || lz < 0 || lz > 15) continue;
                        const bool edge = q == -2 || q == 2;
                        if (t < a || t > b) {  // ab 1.84 Rampe am Ufer aus Basaltziegeln und -stufen (halbe Schritte, 8 Spalten)
                            const int k = t < a ? (t - (a - 9)) : ((b + 9) - t);  // 1..8
                            const int full = P + k / 2;                       // oberster ganzer Block
                            for (int yy = full; yy >= 1; --yy) { const uint8_t q2 = get(lx, yy, lz); if (yy <= P && q2 != AIR && q2 != SUD && !isCrossPlant(q2)) break; put(lx, yy, lz, BASALT_BRICK_B); }
                            const int above = (k & 1) ? full + 1 : full + 1;
                            if (k & 1) put(lx, full + 1, lz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));  // untere Stufe
                            for (int yy = above + ((k & 1) ? 1 : 0); yy <= above + 3; ++yy) put(lx, yy, lz, AIR);
                            if (edge && !(k & 1)) put(lx, full + 1, lz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));
                            continue;
                        }
                        put(lx, deck, lz, BASALT_BRICK_B);
                        for (int y = deck + 1; y <= deck + 4; ++y) put(lx, y, lz, AIR);
                        if (edge) put(lx, deck + 1, lz, PALM_PLANK_SLAB, uint8_t(SLAB_ALT_BIT));
                        const int rel = t - a, k = rel % 8;
                        const bool pillar = k <= 1;
                        const float u = float(k - 1) / 7.f;
                        const int under = pillar ? 0 : deck - 1 - int(0.5f + 1.6f * (1.f - std::sin(3.14159265f * std::min(1.f, std::max(0.f, u)))));
                        for (int y = deck - 1; y >= 1; --y) {
                            if (!pillar && y < under) break;
                            const uint8_t q2 = get(lx, y, lz);
                            if (q2 != AIR && q2 != SUD && q2 != SULFUR_CRYSTAL_B) break;
                            put(lx, y, lz, BASALT_BRICK_B);
                        }
                    }
                }
            }
        };
        lakeBridges(true);
        lakeBridges(false);
        // das einzige Schwefelloch der Dimension (Raum auf dem Plateau, Durchgang nach Süden)
        if (std::abs(ox + 8 - sulfur::SD_PORTAL_X) < 24 && std::abs(oz + 8 - sulfur::SD_PORTAL_Z) < 24)
            portalRoom([&](int x, int y, int z, uint8_t b, uint8_t m) { put(sulfur::SD_PORTAL_X + x - ox, y, sulfur::SD_PORTAL_Z + z - oz, b, m); }, sulfur::SD_PLATEAU, 2, true, sdVer >= 185);
        // ab 1.86 Basaltfestung (sehr selten), zuletzt: sie ersetzt Gelände, Becken und Brücken an ihrer Stelle (unabhängig vom
        // Stand des Chunks, damit eine Festung nie an der Grenze schon erkundeter Gebiete abbricht)
        fortress::apply(g, ox, oz, H, get, [&](int lx, int y, int lz, uint8_t b, uint8_t m) { put(lx, y, lz, b, m); },
                        [&](int lx, int y, int lz) -> uint8_t { return metaOut ? metaOut[(y * 16 + lz) * 16 + lx] : uint8_t(0); });
        // Ostrand und Westrand: hohe Wand (durchgehend)
        for (int x = 0; x < 16; ++x)
            if (ox + x < sulfur::SD_X0 + sulfur::SD_WALL || ox + x >= sulfur::SD_X1 - sulfur::SD_WALL)
                for (int z = 0; z < 16; ++z) for (int y = 1; y < H; ++y) put(x, y, z, BASALT_B);
        // ab 1.89 zuletzt: Schwefelkristalle ohne Halt (Boden, Decke oder Wand im selben Chunk wurde später ausgehöhlt) verschwinden
        for (int y = 1; y < H - 1; ++y)
            for (int z = 0; z < 16; ++z)
                for (int x = 0; x < 16; ++x) {
                    if (get(x, y, z) != SULFUR_CRYSTAL_B) continue;
                    const int f = metaOut ? crystalFace(metaOut[(y * 16 + z) * 16 + x]) : 0;
                    int sx = x, sy = y, sz = z;
                    if (f == 0) --sy; else if (f == 1) ++sy; else { int dx, dz; wallDirOffset(f - 2, dx, dz); sx += dx; sz += dz; }
                    if (sx < 0 || sx > 15 || sz < 0 || sz > 15) continue;  // Halt im Nachbarchunk: unbekannt
                    const uint8_t s = get(sx, sy, sz);
                    if (s == AIR || s == SUD || s == SULFUR_MIST_B || s == SULFUR_CRYSTAL_B || isCrossPlant(s)) put(x, y, z, AIR);
                }
    }

    // ---------- ab 1.70: unterirdische Räume ----------
    // Anfangs so selten wie die fliegenden Inseln (jeder 140. Chunk), ab 1.73 in jedem 62. Chunk wird ein Raum versucht (Inseln: etwa jeder 136.). Er liegt ganz im Chunk, mindestens
    // 12 Blöcke unter der Oberfläche und über der Lava. Wände und Decke aus einer Ziegelart (alle Gesteinsziegel und Steinziegel),
    // Boden aus Brettern einer Holzart, alle Möbel aus einer anderen (gemeinsamen) Holzart. Alles steht an den Wänden: Tisch (Fackel darauf) mit
    // Stühlen links und rechts, Werkbank, Ofen, Truhe (Zustand 1 = Beute wird beim ersten Öffnen erzeugt), dazu manchmal Kommode,
    // Bank oder Couch. Eine Tür (2 hoch) führt durch einen kurzen Gang in eine Höhle; ohne Höhle in der Nähe gibt es keinen Raum.
    static constexpr uint8_t ROOM_CHEST_META = 1;
    void undergroundRoom(std::vector<uint8_t>& w, int W, std::vector<uint8_t>& wm, const std::vector<uint8_t>& clean, int cx, int cz) const {
        uint32_t h = poolHash(seed_, cx, cz, 0x3c6ef372u);
        if (h % (terrain_ >= 9 ? 17u : 62u) != 0u) return;  // ab 2.03 (nur noch in festem Gestein mit Gang in eine echte Höhle, das gelingt seltener) wieder etwa so viele Räume wie vorher: 17 statt 56  // ab 1.72 etwa 50 % häufiger (vorher 140), ab 1.73 nochmals (vorher 93); ab 1.93 (Geländestand 9) 56: weniger tiefe Höhlen finden seltener einen Zugang
        auto rnd = [&]() { h = poolHash(int64_t(h), cx, cz, 0x1b873593u); return h; };
        auto R = [&](int n) { return int(rnd() % uint32_t(n)); };
        // ab 2.03 nur noch ganz in festem Gestein: Hülle und eine Schicht drumherum dürfen keine Höhle anschneiden (vorher standen
        // Räume oft mitten in einer Höhle und versperrten sie mit Ziegelwänden). Der Zugang ist immer ein kurzer Gang durch den Fels
        // in eine Höhle. Dafür werden bis zu 6 Lagen im Chunk versucht (vorher eine).
        int sx = 0, sz = 0, x0 = 0, z0 = 0;
        auto at = [&](int lx, int y, int lz) -> uint8_t& { return w[(size_t(16 + lx) * W + (16 + lz)) * H + y]; };
        auto metaAt = [&](int lx, int y, int lz) -> uint8_t& { return wm[(size_t(lx) * 16 + lz) * H + y]; };
        static const int DX[4] = {0, 1, 0, -1}, DZ[4] = {-1, 0, 1, 0};
        auto rock = [](uint8_t b) { return b != AIR && b != WATER && !isLava(b) && b != OIL && !isLeaves(b) && !isLog(b); };
        int bestY = -1, bestSide = -1, bestLen = 99, bestPos = 0;
        // ab 2.03: der Gang endet in einer richtigen Höhle, nicht in einer kleinen Luftblase. Gezählt wird nur die zusammenhängende
        // Luft im eigenen Chunk: Der Rand drumherum ist nur eine Vorschau, die Nachbarn können dort später anders aussehen.
        std::vector<int> cbStack; std::vector<uint8_t> cbSeen;
        auto caveBig = [&](int lx, int y, int lz) {
            constexpr size_t NEED = 160;
            cbSeen.assign(size_t(W) * W * H, 0); cbStack.clear();
            auto idx = [&](int x, int yy, int z) { return (size_t(16 + x) * W + size_t(16 + z)) * H + size_t(yy); };
            size_t n = 0;
            cbSeen[idx(lx, y, lz)] = 1; cbStack.push_back(lx); cbStack.push_back(y); cbStack.push_back(lz);
            static const int D6[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
            while (!cbStack.empty() && n < NEED) {
                const int z = cbStack.back(); cbStack.pop_back(); const int yy = cbStack.back(); cbStack.pop_back(); const int x = cbStack.back(); cbStack.pop_back();
                ++n;
                for (const auto& d : D6) {
                    const int qx = x + d[0], qy = yy + d[1], qz = z + d[2];
                    if (qx < 0 || qz < 0 || qx > 15 || qz > 15 || qy < 1 || qy >= H - 1) continue;
                    const size_t q = idx(qx, qy, qz);
                    if (cbSeen[q] || w[q] != AIR) continue;
                    cbSeen[q] = 1; cbStack.push_back(qx); cbStack.push_back(qy); cbStack.push_back(qz);
                }
            }
            return n >= NEED;
        };
        const int tries = 6;
        for (int attempt = 0; attempt < tries && bestY < 0; ++attempt) {
        sx = 5 + R(3); sz = 5 + R(3);              // Innenmaß 5..7
        x0 = 1 + R(15 - sx - 1 + 1 - 1); z0 = 1 + R(15 - sz - 1 + 1 - 1);  // Wände bleiben im Chunk (0..15)
        // Oberfläche über der Raummitte (unverändertes Gelände)
        const uint8_t* col = &clean[(size_t(16 + x0 + sx / 2) * W + (16 + z0 + sz / 2)) * H];
        int surf = H - 1;
        while (surf > 0 && (col[surf] == AIR || col[surf] == WATER || isLeaves(col[surf]) || isLog(col[surf]))) --surf;
        const int yLo = 13, yHi = std::min(surf, SEA_Y) - 12 - 4;
        if (yHi < yLo) continue;
        // ab 1.93 (Geländestand 9): nicht in eine Spinnen- oder Pilzhöhle hinein (deren Ausschmückung kommt danach und
        // überschrieb Möbel); mit Rand von 2 Blöcken
        std::vector<cavefeat::Feature> feats;
        if (terrain_ >= 9) cavefeat::forNear(seed_, cx * 16 + x0 - 3, cz * 16 + z0 - 3, cx * 16 + x0 + sx + 2, cz * 16 + z0 + sz + 2, [&](const cavefeat::Feature& f) { feats.push_back(f); });
        auto inFeature = [&](int fy) {
            for (const cavefeat::Feature& f : feats)
                for (int x = x0 - 3; x <= x0 + sx + 2; ++x)
                    for (int z = z0 - 3; z <= z0 + sz + 2; ++z) {
                        const int wx = cx * 16 + x, wz = cz * 16 + z;
                        if (cavefeat::ellipse(f, wx, wz) < 1.3f && fy + 6 >= cavefeat::floorAt(f, wx, wz) - 2 && fy - 2 <= cavefeat::ceilAt(f, wx, wz)) return true;
                        for (int y = fy - 1; y <= fy + 6; ++y) if (cavefeat::inTunnel(f, wx, y, wz, nullptr)) return true;
                    }
            return false;
        };
        const int y0start = yLo + R(yHi - yLo + 1);
        for (int k = 0; k <= yHi - yLo; ++k) {
            const int fy = yLo + (y0start - yLo + k) % (yHi - yLo + 1);  // Bodenhöhe
            bool bad = false;  // ab 2.03: Hülle und eine Schicht drumherum ganz aus Fels (keine Höhle, keine Flüssigkeit)
            for (int x = x0 - 2; x <= x0 + sx + 1 && !bad; ++x)
                for (int z = z0 - 2; z <= z0 + sz + 1 && !bad; ++z)
                    for (int y = fy - 1; y <= fy + 5 && !bad; ++y) if (!rock(at(x, y, z))) bad = true;
            if (bad || (!feats.empty() && inFeature(fy))) continue;
            for (int side = 0; side < 4; ++side) {
                const int len = (side == 0 || side == 2) ? sx : sz;
                for (int off = -1; off <= 1; ++off) {
                    const int pos = len / 2 + off;  // Tür etwa in der Wandmitte
                    int wx, wz;
                    if (side == 0) { wx = x0 + pos; wz = z0 - 1; } else if (side == 2) { wx = x0 + pos; wz = z0 + sz; }
                    else if (side == 3) { wx = x0 - 1; wz = z0 + pos; } else { wx = x0 + sx; wz = z0 + pos; }
                    for (int t = 1; t <= 9; ++t) {
                        const int tx = wx + DX[side] * t, tz = wz + DZ[side] * t;
                        if (tx < 0 || tx > 15 || tz < 0 || tz > 15) break;  // der Gang bleibt im Chunk
                        if (at(tx, fy + 1, tz) == AIR && at(tx, fy + 2, tz) == AIR) {
                            if (t < bestLen && caveBig(tx, fy + 1, tz)) { bestLen = t; bestY = fy; bestSide = side; bestPos = pos; }
                            break;
                        }
                        const uint8_t b1 = at(tx, fy + 1, tz), b2 = at(tx, fy + 2, tz);
                        if (b1 == WATER || isLava(b1) || b2 == WATER || isLava(b2) || b1 == OIL || b2 == OIL) break;
                    }
                }
            }
            if (bestY >= 0) break;
        }
        }
        if (bestY < 0) return;  // keine Höhle in der Nähe: kein Raum
        const int fy = bestY;
        static const uint8_t WALLS[8] = {SERP_BRICKS, GNEISS_BRICKS, FLUORITE_BRICKS, RHYOLITE_BRICKS, LIMONITE_BRICKS, STONE_BRICKS_B /* bis 1.81 Marmorziegel */, BLUESCHIST_BRICKS, STONE_BRICKS_B};
        static const uint8_t PL[WOOD_TYPES] = {PLANKS, RUBY_PLANKS, PALM_PLANKS, SPRUCE_PLANKS, AZURE_PLANKS, GOLD_PLANKS, RUST_PLANKS};
        const uint8_t wall = WALLS[R(8)];
        const int wood = R(WOOD_TYPES);  // Möbel (ab 1.90 auch Rostholz)
        // Boden immer aus einer anderen Holzart als die Möbel (Kontrast); zu ähnliche Paare (Eiche/Palme, Palme/Gold, ab 1.90 Rubin/Rost)
        // fallen weg. Ab 1.90 kann auch der Boden aus Rostholz sein.
        auto similar = [](int a, int b) {
            auto pair = [&](int p, int q) { return (a == p && b == q) || (a == q && b == p); };
            return a == b || pair(0, 2) || pair(2, 5) || pair(1, 6);
        };
        int floorWood = (wood + 1 + R(WOOD_TYPES - 1)) % WOOD_TYPES;
        while (similar(wood, floorWood)) floorWood = (floorWood + 1) % WOOD_TYPES;
        // Hülle: Boden (Bretter), Wände und Decke (Ziegel), innen Luft
        for (int x = x0 - 1; x <= x0 + sx; ++x)
            for (int z = z0 - 1; z <= z0 + sz; ++z)
                for (int y = fy; y <= fy + 4; ++y) {
                    const bool inX = x >= x0 && x < x0 + sx, inZ = z >= z0 && z < z0 + sz;
                    uint8_t b;
                    if (inX && inZ) b = y == fy ? PL[floorWood] : (y == fy + 4 ? wall : uint8_t(AIR));
                    else b = wall;
                    at(x, y, z) = b;
                    metaAt(x, y, z) = 0;
                }
        // Tür und Gang bis zur Höhle
        {
            int wx, wz;
            const int side = bestSide, pos = bestPos;
            if (side == 0) { wx = x0 + pos; wz = z0 - 1; } else if (side == 2) { wx = x0 + pos; wz = z0 + sz; }
            else if (side == 3) { wx = x0 - 1; wz = z0 + pos; } else { wx = x0 + sx; wz = z0 + pos; }
            for (int t = 0; t < bestLen; ++t) {
                const int tx = wx + DX[side] * t, tz = wz + DZ[side] * t;
                at(tx, fy + 1, tz) = AIR; at(tx, fy + 2, tz) = AIR;
                if (t > 0 && at(tx, fy, tz) == AIR) at(tx, fy, tz) = wall;  // Gangboden
            }
        }
        // Plätze an den Wänden: je Seite die Reihe direkt an der Wand, Blickrichtung in den Raum
        std::vector<uint8_t> used(size_t(sx) * sz, 0);
        auto U = [&](int x, int z) -> uint8_t& { return used[size_t(x - x0) * sz + (z - z0)]; };
        {   // vor der Tür frei lassen
            int dx = 0, dz = 0;
            if (bestSide == 0) { dx = x0 + bestPos; dz = z0; } else if (bestSide == 2) { dx = x0 + bestPos; dz = z0 + sz - 1; }
            else if (bestSide == 3) { dx = x0; dz = z0 + bestPos; } else { dx = x0 + sx - 1; dz = z0 + bestPos; }
            for (int a = -1; a <= 1; ++a) {
                const bool alongX = bestSide == 0 || bestSide == 2;
                const int qx = alongX ? dx + a : dx, qz = alongX ? dz : dz + a;
                if (qx >= x0 && qx < x0 + sx && qz >= z0 && qz < z0 + sz) U(qx, qz) = 1;
            }
            // und eine Zelle tiefer in den Raum hinein
            const int ix = dx - DX[bestSide], iz = dz - DZ[bestSide];
            if (ix >= x0 && ix < x0 + sx && iz >= z0 && iz < z0 + sz) U(ix, iz) = 1;
        }
        auto slot = [&](int side, int i, int& x, int& z) {  // i-ter Platz an der Wand 'side'
            if (side == 0) { x = x0 + i; z = z0; } else if (side == 2) { x = x0 + i; z = z0 + sz - 1; }
            else if (side == 3) { x = x0; z = z0 + i; } else { x = x0 + sx - 1; z = z0 + i; }
        };
        auto faceOf = [](int side) { return (side + 2) & 3; };  // vom Möbel in den Raum
        auto sideLen = [&](int side) { return (side == 0 || side == 2) ? sx : sz; };
        // n freie Plätze nebeneinander an einer Wand suchen (zufällige Wand und Lage); true = gefunden
        auto findRun = [&](int n, int& side, int& start) {
            const int s0 = R(4);
            for (int k = 0; k < 4; ++k) {
                side = (s0 + k) & 3;
                const int len = sideLen(side);
                if (len < n) continue;
                const int i0 = R(len - n + 1);
                for (int j = 0; j <= len - n; ++j) {
                    const int i = (i0 + j) % (len - n + 1);
                    bool ok = true;
                    for (int q = 0; q < n && ok; ++q) { int x, z; slot(side, i + q, x, z); if (U(x, z)) ok = false; }
                    if (ok) { start = i; return true; }
                }
            }
            return false;
        };
        auto put = [&](int x, int z, uint8_t b, uint8_t m) { at(x, fy + 1, z) = b; metaAt(x, fy + 1, z) = m; U(x, z) = 1; };
        int side, st;
        // Tisch mit Stühlen links und rechts (oder nur einem), Fackel auf dem Tisch
        const int chairs = 1 + R(2);
        if (findRun(chairs + 1, side, st) || findRun(2, side, st)) {
            const int len = sideLen(side);
            const int n = std::min(chairs + 1, len - st);
            const int ti = chairs == 2 && n == 3 ? st + 1 : st + (R(2) && n >= 2 ? 1 : 0);
            int tx, tz; slot(side, ti, tx, tz);
            put(tx, tz, furnBlock(FK_TABLE, wood), uint8_t(faceOf(side)));
            at(tx, fy + 2, tz) = TORCH; metaAt(tx, fy + 2, tz) = 0;
            for (int i = st; i < st + n; ++i) {
                if (i == ti) continue;
                int qx, qz; slot(side, i, qx, qz);
                // Stuhl schaut zum Tisch (entlang der Wand)
                const int along = (side == 0 || side == 2) ? (i < ti ? 1 : 3) : (i < ti ? 2 : 0);
                put(qx, qz, furnBlock(FK_CHAIR, wood), uint8_t(along));
            }
        }
        // Werkbank und Ofen nebeneinander, sonst einzeln
        if (findRun(2, side, st)) {
            int ax, az, bx2, bz2; slot(side, st, ax, az); slot(side, st + 1, bx2, bz2);
            const bool swap = R(2) != 0;
            put(swap ? bx2 : ax, swap ? bz2 : az, CRAFTING_TABLE, uint8_t(1 + faceOf(side)));
            put(swap ? ax : bx2, swap ? az : bz2, FURNACE, 0);
        } else {
            if (findRun(1, side, st)) { int x, z; slot(side, st, x, z); put(x, z, CRAFTING_TABLE, uint8_t(1 + faceOf(side))); }
            if (findRun(1, side, st)) { int x, z; slot(side, st, x, z); put(x, z, FURNACE, 0); }
        }
        // Truhe mit Beute
        if (findRun(1, side, st)) { int x, z; slot(side, st, x, z); put(x, z, uint8_t(CHEST_DIR + faceOf(side)), ROOM_CHEST_META); }
        // manchmal Kommode, Bank oder Couch (zwei Blöcke breit)
        for (int extra = 0; extra < 2; ++extra) {
            if (R(3) == 0) continue;
            static const int WIDE[3] = {FK_DRESSER, FK_BENCH, FK_COUCH};
            const int kind = WIDE[R(3)];
            if (!findRun(2, side, st)) break;
            const int f = faceOf(side), rd = (f + 1) & 3;
            int ax, az, bx2, bz2; slot(side, st, ax, az); slot(side, st + 1, bx2, bz2);
            // linke Hälfte so wählen, dass die rechte Hälfte (Richtung rd) die andere Zelle ist
            const bool aLeft = (ax + DX[rd] == bx2 && az + DZ[rd] == bz2);
            const int lx = aLeft ? ax : bx2, lz = aLeft ? az : bz2, rx = aLeft ? bx2 : ax, rz = aLeft ? bz2 : az;
            put(lx, lz, furnBlock(kind, wood), uint8_t(f));
            put(rx, rz, furnBlock(kind, wood), uint8_t(f | 4));
            if (kind == FK_DRESSER && R(2)) { at(lx, fy + 2, lz) = TORCH; metaAt(lx, fy + 2, lz) = 0; }
        }
    }

    // ---------- ab 1.69: unterirdische Seen und Erdölteiche ----------
    // Je Chunk entscheidet ein Hash aus Seed und Chunk, ob dort ein See (etwa jeder 12. Chunk, 10-20 Blöcke breit, bis 3 Blöcke tief,
    // mit einer flachen Höhle darüber) oder ein kleiner Erdölteich (etwa jeder 22. Chunk, 3-5 Blöcke breit) liegt. Mitte und
    // Höhe hängen nur vom Hash und vom unveränderten Grundgelände der Mittelspalte ab, das Ausheben überschreibt die Zellen
    // unabhängig von ihrem Inhalt: so passen die Teile über Chunk-Grenzen zusammen. Die Gebilde liegen tief genug, dass sie
    // weder die Oberfläche noch das Meer erreichen, und über der Lava (y >= 14).
    // Form (ab 1.69 Nachtrag): gedrehtes Oval mit welligem Rand (zwei Wellen um den Umfang), bei Seen meist mit einer zweiten,
    // kleineren Ausbuchtung daneben. So ist kein See kreisrund und keiner gleicht dem anderen.
    struct Pool { bool any = false, oil = false; int x = 0, z = 0, top = 0; float rx = 0.f, rz = 0.f; int depth = 0, air = 0;
                  float ang = 0.f, a2 = 0.f, p2 = 0.f, a3 = 0.f, p3 = 0.f; bool lobe = false; float lx = 0.f, lz = 0.f, ls = 0.f;
                  float ext = 0.f;  // so weit reicht die Form höchstens von der Mitte
    };
    // Abstand eines Punkts zur Form, auf 0..1 bezogen (< 1 = innen)
    static float poolDist(const Pool& p, float px, float pz) {
        auto one = [&](float cx, float cz, float sc) {
            const float dx = px - cx, dz = pz - cz;
            const float ca = std::cos(p.ang), sa = std::sin(p.ang);
            const float u = (dx * ca + dz * sa) / (p.rx * sc), v = (-dx * sa + dz * ca) / (p.rz * sc);
            const float th = std::atan2(v, u);
            const float r = 1.f + p.a2 * std::sin(2.f * th + p.p2) + p.a3 * std::sin(3.f * th + p.p3);
            return std::sqrt(u * u + v * v) / r;
        };
        float d = one(float(p.x), float(p.z), 1.f);
        if (p.lobe) d = std::min(d, one(p.x + p.lx, p.z + p.lz, p.ls));
        return d;
    }
    static uint32_t poolHash(int64_t seed, int X, int Z, uint32_t salt) {
        uint32_t h = uint32_t(X) * 0x8da6b343u ^ uint32_t(Z) * 0xd8163841u ^ uint32_t(seed) * 0x9E3779B1u ^ uint32_t(uint64_t(seed) >> 32) * 0x85ebca6bu ^ salt;
        h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
        return h;
    }
    Pool poolFor(int X, int Z, const std::vector<uint8_t>& clean, int W, int ox, int oz) const {
        Pool p;
        const uint32_t h = poolHash(seed_, X, Z, 0x51ed270bu);
        const bool lake = (h % 12u) == 0u, oil = !lake && ((h >> 8) % 11u) == 0u;  // ab 1.76 Erdöl doppelt so oft (vorher jeder 22.)
        if (!lake && !oil) return p;
        const uint32_t h2 = poolHash(seed_, X, Z, 0x2545f491u);
        p.oil = oil;
        p.x = X * 16 + 3 + int(h2 % 10u);
        p.z = Z * 16 + 3 + int((h2 >> 4) % 10u);
        const uint32_t h3 = poolHash(seed_, X, Z, 0x6a09e667u);
        auto f01 = [&](int sh) { return float((h3 >> sh) & 255u) / 255.f; };
        p.ang = f01(0) * 3.14159265f;
        p.p2 = f01(8) * 6.2831853f;
        p.p3 = f01(16) * 6.2831853f;
        if (lake) {  // Durchmesser etwa 10-20
            p.rx = 5.f + float((h2 >> 8) % 3u);              // lange Achse 5-7 (mit Ausbuchtung höchstens etwa 20 Blöcke lang)
            p.rz = p.rx * (0.55f + 0.35f * f01(24));         // kurze Achse: deutlich oval
            p.a2 = 0.08f + 0.12f * f01(4);
            p.a3 = 0.05f + 0.10f * f01(12);
            p.lobe = ((h2 >> 12) % 3u) != 0u;                // 2 von 3 Seen mit Ausbuchtung
            if (p.lobe) {  // zweite Ausbuchtung: der See wird bohnen-, birnen- oder herzförmig
                p.rx *= 0.85f; p.rz *= 0.85f;
                const float la = f01(20) * 6.2831853f, ld = p.rx * (0.9f + 0.3f * f01(28));
                p.lx = std::cos(la) * ld; p.lz = std::sin(la) * ld; p.ls = 0.55f + 0.20f * f01(2);
            }
            p.depth = 2 + int((h2 >> 16) % 2u);           // 2-3 Blöcke tief
            p.air = 3;
        } else {   // Erdölteich, ab 1.78 größer: 6-11 Blöcke breit (vorher 3-5), 2-3 tief, manchmal mit Ausbuchtung
            p.rx = 3.0f + float((h2 >> 8) % 4u) * 0.8f;
            p.rz = p.rx * (0.6f + 0.4f * f01(24));
            p.a2 = 0.08f + 0.10f * f01(4);
            p.a3 = 0.05f * f01(12);
            p.lobe = ((h2 >> 12) % 3u) == 0u;
            if (p.lobe) {
                p.rx *= 0.85f; p.rz *= 0.85f;
                const float la = f01(20) * 6.2831853f, ld = p.rx * (0.9f + 0.3f * f01(28));
                p.lx = std::cos(la) * ld; p.lz = std::sin(la) * ld; p.ls = 0.55f + 0.20f * f01(2);
            }
            p.depth = 2 + int((h2 >> 16) % 2u);
            p.air = 3;
        }
        p.ext = p.rx * (1.f + p.a2 + p.a3) + (p.lobe ? std::sqrt(p.lx * p.lx + p.lz * p.lz) + p.rx * p.ls * (1.f + p.a2 + p.a3) - p.rx : 0.f);
        p.ext = std::max(p.ext, p.rx * (1.f + p.a2 + p.a3));
        const int lx = p.x - ox, lz = p.z - oz;
        if (lx < 0 || lz < 0 || lx >= W || lz >= W) return p;
        const uint8_t* col = &clean[(size_t(lx) * W + lz) * H];
        int surf = H - 1;
        while (surf > 0 && (col[surf] == AIR || col[surf] == WATER || isLeaves(col[surf]) || isLog(col[surf]))) --surf;
        const int lo = 14 + p.depth, hi = std::min(surf, SEA_Y) - 10 - p.air - 3;  // tief unter Land und Meeresboden
        if (hi < lo) return p;
        p.top = lo + int((h2 >> 20) % uint32_t(hi - lo + 1));
        p.any = true;
        return p;
    }
    void undergroundPools(std::vector<uint8_t>& w, int W, const std::vector<uint8_t>& clean, int cx, int cz) const {
        const int ox = (cx - 1) * 16, oz = (cz - 1) * 16;
        for (int X = cx - 1; X <= cx + 1; ++X)
            for (int Z = cz - 1; Z <= cz + 1; ++Z) {
                const Pool p = poolFor(X, Z, clean, W, ox, oz);
                if (!p.any) continue;
                {   // ab 1.77 nicht in einer Spinnen- oder Pilzhöhle (der Rand des Sees schlösse sonst Teile des Raums mit Stein)
                    bool inFeature = false;
                    const int e = int(std::ceil(p.ext)) + 2;
                    cavefeat::forNear(seed_, p.x - e, p.z - e, p.x + e, p.z + e, [&](const cavefeat::Feature& f) {
                        for (int sx = -1; sx <= 1; ++sx) for (int sz = -1; sz <= 1; ++sz)
                            if (cavefeat::ellipse(f, p.x + sx * e, p.z + sz * e) < 1.35f) inFeature = true;
                    });
                    if (inFeature) continue;
                }
                const uint8_t liq = p.oil ? uint8_t(OIL) : uint8_t(WATER);
                const int x0 = std::max(cx * 16, int(std::floor(p.x - p.ext - 1))), x1 = std::min(cx * 16 + 15, int(std::ceil(p.x + p.ext + 1)));
                const int z0 = std::max(cz * 16, int(std::floor(p.z - p.ext - 1))), z1 = std::min(cz * 16 + 15, int(std::ceil(p.z + p.ext + 1)));
                for (int x = x0; x <= x1; ++x)
                    for (int z = z0; z <= z1; ++z) {
                        const float dd = poolDist(p, x + 0.5f, z + 0.5f), d2 = dd * dd;
                        if (d2 >= 1.f) continue;
                        const float k = std::sqrt(1.f - d2);  // 1 in der Mitte, 0 am Rand
                        const int dep = std::max(1, int(std::lround(float(p.depth) * std::min(1.f, k * 1.6f))));
                        const int ah = 1 + int(std::lround(float(p.air) * k));
                        uint8_t* col = &w[(size_t(x - ox) * W + (z - oz)) * H];
                        for (int y = p.top - dep + 1; y <= p.top; ++y) if (col[y] != BEDROCK) col[y] = liq;
                        for (int y = p.top + 1; y <= p.top + ah && y < H; ++y) if (col[y] != BEDROCK) col[y] = AIR;
                        const int fy = p.top - dep;  // fester Grund unter dem See
                        if (fy > 0 && (col[fy] == AIR || isLava(col[fy]))) col[fy] = STONE;
                    }
                // Rand auf Höhe der Oberfläche schließen (Höhlen daneben): sonst liefe der See beim ersten Anstoßen aus
                for (int x = x0 - 1; x <= x1 + 1; ++x)
                    for (int z = z0 - 1; z <= z1 + 1; ++z) {
                        if (x < cx * 16 || x > cx * 16 + 15 || z < cz * 16 || z > cz * 16 + 15) continue;
                        if (poolDist(p, x + 0.5f, z + 0.5f) < 1.f) continue;
                        uint8_t* col = &w[(size_t(x - ox) * W + (z - oz)) * H];
                        for (int y = p.top - p.depth; y <= p.top; ++y) if (col[y] == AIR || isLava(col[y])) col[y] = STONE;
                    }
            }
    }

    // Klima (Temperatur/Feuchtigkeit 0..1) und Biome eines Rechtecks; Arrays [x*zs + z]
    // ab 1.55: alle Biome 20 % größer, die Anteile bleiben gleich (nur der Maßstab der Rauschen ändert sich, die Schwellen
    // nicht). Gilt auch für alte Welten in den Chunks, die noch nicht verändert wurden.
    static constexpr double BIOME_ZOOM = 1.0 / 1.2;
    void climate(int x0, int z0, int xs, int zs, double* temp, double* humid, uint8_t* biome, double* ashOut = nullptr, double* desOut = nullptr) const {
        std::vector<double> t, h, n, a, ds, sn, rb, az, oc;
        if (biome) {
            const double S = ASH_SCALE * BIOME_ZOOM;
            ash_.gen(a, double(x0), double(z0), xs, zs, S, S, 0.5);  // ab 1.89 Rosthain (Rauschen der früheren Ascheöde, so groß wie die Wälder)
            if (ashOut) for (size_t i = 0; i < a.size(); ++i) ashOut[i] = a[i];
            des_.gen(ds, double(x0), double(z0), xs, zs, S, S, 0.5);
            if (desOut) for (size_t i = 0; i < ds.size(); ++i) desOut[i] = ds[i];
            snow_.gen(sn, double(x0), double(z0), xs, zs, S, S, 0.5);
            ruby_.gen(rb, double(x0), double(z0), xs, zs, S, S, 0.5);
            azure_.gen(az, double(x0), double(z0), xs, zs, S, S, 0.5);
            roughenEdges(x0, z0, xs, zs, a, ds, sn, rb, az);
            if (terrain_ >= 6) ocean_.gen(oc, double(x0), double(z0), xs, zs, oceanTuning().scale, oceanTuning().scale, 0.5);  // ab 1.90
        }
        temp_.gen(t, double(x0), double(z0), xs, zs, 0.025 * BIOME_ZOOM, 0.025 * BIOME_ZOOM, 0.25);
        hum_.gen(h, double(x0), double(z0), xs, zs, 0.05 * BIOME_ZOOM, 0.05 * BIOME_ZOOM, 0.33333333333333331);
        nz_.gen(n, double(x0), double(z0), xs, zs, 0.25 * BIOME_ZOOM, 0.25 * BIOME_ZOOM, 0.58823529411764708);
        int i1 = 0;
        for (int j1 = 0; j1 < xs; ++j1)
            for (int k1 = 0; k1 < zs; ++k1) {
                double d = n[i1] * 1.1 + 0.5;
                double d1 = 0.01, d2 = 1.0 - d1;
                double d3 = (t[i1] * 0.15 + 0.7) * d2 + d * d1;
                d1 = 0.002; d2 = 1.0 - d1;
                double d4 = (h[i1] * 0.15 + 0.5) * d2 + d * d1;
                d3 = 1.0 - (1.0 - d3) * (1.0 - d3);
                d3 = std::min(1.0, std::max(0.0, d3));
                d4 = std::min(1.0, std::max(0.0, d4));
                if (temp) temp[i1] = d3;
                if (humid) humid[i1] = d4;
                if (biome) biome[i1] = uint8_t(!oc.empty() && oceanFromRaw(oc[i1]) > OCEAN_BIOME ? OCEAN : overlayBiome(a[i1], ds[i1], sn[i1], rb[i1], az[i1], biomeLookup(d3, d4, tuning()), tuning()));
                ++i1;
            }
    }

    // Wüste, Schneebiom und Aschebiom kommen je aus einem eigenen, großräumigen Rauschen (Gebiete von ein paar hundert Blöcken).
    // Schwellen abgestimmt über 8 Welten zu je 4x4 km: Wüste, Schnee und Asche je etwa 10 % der Fläche (die kalten Gegenden des
    // Klimas bleiben zusätzlich Tundra und sind eingerechnet). Die Wüste des Klimas wird zur Savanne.
    static constexpr double ASH_SCALE = 0.0045;
    static double ashT() { return biomeTuning().ash; }
    // Wüste und Schnee berühren sich nie (ab 1.31): rund um jede Wüste liegt ein Gürtel ohne Schnee (Grasland/Savanne),
    // auch wenn dort das Schnee-Rauschen hoch oder das Klima kalt ist.
    static constexpr double DESERT_BUFFER = 0.30;  // in Rausch-Einheiten, etwa 25-40 Blöcke
    static bool nearDesert(double des, const BiomeTuning& bt = biomeTuning()) { return des > bt.desert - DESERT_BUFFER; }
    const BiomeTuning& tuning() const { return terrain_ >= 6 ? biomeTuning() : biomeTuningLegacy(); }  // ab 1.90
    // Rubinwald: eigenes Rauschen mit derselben Größe und Schwelle wie die Wüste (also ebenso selten und groß)
    static Biome overlayBiome(double ash, double des, double snow, double ruby, double azure, Biome climateBiome, const BiomeTuning& bt = biomeTuning()) {
        if (des > bt.desert) return DESERT;
        if (ruby > bt.ruby) return RUBY_FOREST;
        if (azure > bt.azure) return AZURE_FOREST;
        if (ash > bt.ash) return RUST_WOOD;  // ab 1.89 Rosthain (eigenes Rauschen, Größe wie Rubin- und Azurwald)
        if (nearDesert(des, bt)) return climateBiome;  // nie Schnee direkt an der Wüste: dort Wald oder Savanne
        if (snow > bt.snow) return TUNDRA;
        return climateBiome;                      // Wald oder Savanne
    }

    // ab 1.90 unregelmäßigere Biomgrenzen: zu jedem der fünf Biom-Rauschen ein feineres Rauschen (etwa fünfmal kleinere Gebilde)
    // dazu, je Biom an einer anderen Stelle abgetastet. Wo das Biom-Rauschen nahe an seiner Schwelle liegt, beult das die Grenze
    // in Buchten und Zungen aus; mitten im Biom ändert sich nichts.
    static constexpr double EDGE_FREQ = 16.0, EDGE_AMP = 0.05;
    static double& edgeAmp() { static double a = EDGE_AMP; return a; }  // zum Abstimmen (Werkzeug)
    void roughenEdges(int x0, int z0, int xs, int zs, std::vector<double>& a, std::vector<double>& ds, std::vector<double>& sn,
                      std::vector<double>& rb, std::vector<double>& az) const {
        thread_local std::vector<double> e;
        const double S = ASH_SCALE * BIOME_ZOOM * EDGE_FREQ, amp = edgeAmp();
        std::vector<double>* V[5] = {&a, &ds, &sn, &rb, &az};
        for (int k = 0; k < 5; ++k) {
            edge_.gen(e, double(x0) + 7919.0 * (k + 1), double(z0) - 6271.0 * (k + 1), xs, zs, S, S, 0.5);
            for (size_t i = 0; i < e.size(); ++i) (*V[k])[i] += amp * e[i];
        }
    }
    // Rohwerte für das Abstimmen der Biomanteile (Werkzeug außerhalb des Spiels): Asche, Wüste, Schnee, Rubin, Azur, Klima-Biom
    void biomeRaw(int x, int z, double out[5], Biome& climateBiome) const {
        std::vector<double> a, ds, sn, rb, az;
        const double S = ASH_SCALE * BIOME_ZOOM;
        ash_.gen(a, double(x), double(z), 1, 1, S, S, 0.5);
        des_.gen(ds, double(x), double(z), 1, 1, S, S, 0.5);
        snow_.gen(sn, double(x), double(z), 1, 1, S, S, 0.5);
        ruby_.gen(rb, double(x), double(z), 1, 1, S, S, 0.5);
        azure_.gen(az, double(x), double(z), 1, 1, S, S, 0.5);
        roughenEdges(x, z, 1, 1, a, ds, sn, rb, az);
        double t, h; uint8_t b;
        climate(x, z, 1, 1, &t, &h, &b);
        out[0] = a[0]; out[1] = ds[0]; out[2] = sn[0]; out[3] = rb[0]; out[4] = az[0];
        climateBiome = biomeLookup(t, h, tuning());
    }
    static Biome overlayFor(const double v[5], Biome climateBiome) { return overlayBiome(v[0], v[1], v[2], v[3], v[4], climateBiome); }

    Biome biomeAt(int x, int z) const {
        if (x >= sulfur::OW_EDGE) return RIFT_EDGE;  // ab 1.81 Grenze und Schwefelbruch (eigene Regeln im Spiel)
        // schnell: Biom aus dem schon berechneten Grundgelände des Chunks (ab 1.36), sonst einzeln berechnen
        const int bcx = x >= 0 ? x / 16 : -((-x + 15) / 16), bcz = z >= 0 ? z / 16 : -((-z + 15) / 16);
        auto it = cache_.find(key(bcx, bcz));
        if (it != cache_.end()) return Biome(it->second->biome[(x - bcx * 16) * 16 + (z - bcz * 16)]);
        double t, h; uint8_t b;
        climate(x, z, 1, 1, &t, &h, &b);
        return Biome(b);
    }

private:
    int64_t seed_;
    JRandom rnd_;
    Octaves n1_, n2_, n3_, n4_, n5_, n6_, n7_, n8_;  // Gelände unten/oben/Mischung, Sand/Kies, Stein, Skala, Tiefe, Baumdichte
    JRandom tempR_, humR_, n3R_;
    SimplexOctaves temp_, hum_, nz_;
    JRandom ashR_;
    SimplexOctaves ash_;  // eigenes, großräumiges Rauschen: wo es hoch ist, liegt das Aschebiom (über allen anderen Biomen)
    JRandom desR_;
    SimplexOctaves des_;  // ebenso für die Wüste
    JRandom snowR_;
    SimplexOctaves snow_; // ebenso für das Schneebiom (Tundra)
    JRandom rubyR_;
    SimplexOctaves ruby_; // ebenso für den Rubinwald
    JRandom azureR_;
    SimplexOctaves azure_; // ebenso für den Azurwald (ab 1.52)
    JRandom rivR_;
    SimplexOctaves riv_;  // Flüsse: wo dieses Rauschen nahe 0 ist, verläuft ein Fluss (schmale, gewundene Linien)
    SimplexOctaves rivWA_, rivWB_;  // Verschiebung der Abtastpunkte: die Flüsse schlängeln sich
    JRandom mntR_;
    SimplexOctaves mnt_;  // ab 1.63: Berggebiete (eigenes Rauschen, damit das übrige Gelände gleich bleibt)
    Octaves mnt3_;        // ab 1.63: grobes 3D-Rauschen für Felswände, Überhänge und Bögen in den Bergen
    JRandom edgeR_;
    SimplexOctaves edge_;  // ab 1.90 feines Rauschen, das die Biomgrenzen unregelmäßiger macht (je Biom an anderer Stelle abgetastet)
    JRandom oceanR_;
    SimplexOctaves ocean_; // ab 1.90 Ozean: großräumiges Rauschen, wo es hoch ist, sinkt das Gelände tief unter den Meeresspiegel
    sulfur::Gen sd_{0};   // ab 1.81 Schwefeltiefe (im Konstruktor mit dem Seed belegt)
    bool mountains_ = true;
    int terrain_ = TERRAIN_LATEST;
    int worldMode_ = 0;  // ab 1.85 siehe setWorldMode
public:
    // ab 1.63 Berge: 0 = normales Gelände, 1 = mitten im Berggebiet (weicher Übergang). Großräumig (Gebiete von ein paar hundert Blöcken).
    static constexpr double MOUNTAIN_SCALE = 0.010, MOUNTAIN_LO = 0.55, MOUNTAIN_HI = 1.35;
    double mountainRaw(double x, double z) const {
        thread_local std::vector<double> v;  // ab 1.65: kein Speicheranlegen je Aufruf
        mnt_.gen(v, x, z, 1, 1, MOUNTAIN_SCALE, MOUNTAIN_SCALE, 0.5);
        return v[0];
    }
    // ab 1.64 Geländestand: 0 = wie bis 1.62, 1 = mit Bergen (1.63), 2 = dazu breitere, verschnörkeltere Flüsse (1.64), 3 = sanftere Gewässerböden (1.65),
    // 4 = seltenere Berge mit Ebenen dazwischen (1.66)
    static constexpr int TERRAIN_LATEST = 11;  // 11 ab 2.36: sanftere Flusstäler in den Bergen (valleyTop); 3 ab 1.65: sanftere Gewässerböden; 4 ab 1.66: weniger Berge, mehr Ebenen; 5 ab 1.71: Lichtungen; 6 ab 1.90: Ozeane; 7 ab 1.91: flachere Ozeane mit sanften Hängen; 8 ab 1.92: Ozean an den tiefsten Stellen 2 Blöcke tiefer; 9 ab 1.93: weniger tiefe Höhlengänge; 10 ab 2.01: sanfte Küsten
    // ab 1.90 Ozean (Geländestand 6): eigenes Rauschen. Wo es hoch ist, sinkt das Gelände um bis zu gut
    // 30 Blöcke unter den Meeresspiegel (weicher Übergang zur Küste); im Kern liegt das Biom Ozean.
    // Abgestimmt über 6 Welten zu je 9,6 x 9,6 km: es gibt etwa so viele Ozeane wie Gebiete jedes anderen Bioms, aber jeder ist im
    // Mittel doppelt so groß (flächengewichtet etwa 54 statt 26 Hektar); zusammen 2/9 der Fläche
    struct OceanTuning { double scale = 0.0045 / 1.2 * 1.3, lo = 0.680, hi = 1.130; };
    static OceanTuning& oceanTuning() { static OceanTuning t; return t; }
    static constexpr double OCEAN_DROP = 3.9, OCEAN_BIOME = 0.62;
    static constexpr int SHORE_SLOPE_R = 16;          // ab 1.91 so weit reicht die Uferböschung (Rand des 3x3-Puffers)
    static constexpr float SHORE_SLOPE = 1.2f, SHORE_SLOPE2 = 0.1f;  // Blöcke tiefer je Block vom Ufer, nach außen steiler (am Rand 30 tief)
    // ab 1.91 (Geländestand 7): weniger tief, und das 3D-Rauschen wird im Ozean gedämpft (vorher senkrechte Sandwände unter Wasser)
    struct OceanShape { double drop = 2.75, drop8 = 3.0, flat = 0.62, noiseDamp = 0.72; };  // drop8 ab 1.92 (Geländestand 8): +0,25 Zellen = 2 Blöcke
    static OceanShape& oceanShape() { static OceanShape s; return s; }
    // ab 2.01 (Geländestand 10) sanfte Küsten: Wo das Land an den Ozean grenzt, senkte der Ozean bisher nur den Grund. Berge und das
    // zerklüftende 3D-Rauschen wirkten dort fast ungebremst weiter, es entstanden senkrechte Sand- und Felswände und Tafeln mit
    // glatten Wänden direkt im Wasser. Jetzt wird Gelände über dem Meeresspiegel zum Ozean hin heruntergezogen (je Zelle über dem
    // Meer stärker), das Rauschen darüber gedämpft und die Berge klingen früher aus. Im Landesinneren (kein Ozean) ändert sich nichts.
    struct CoastShape { double pull = 6.0, noiseAbove = 0.85, mntFade = 0.85, seaCell = 8.0, gain = 5.0; };  // gain: schon am Rand des Ozeans voll
    static CoastShape& coastShape() { static CoastShape s; return s; }
    double oceanRaw(double x, double z) const {
        thread_local std::vector<double> v;
        ocean_.gen(v, x, z, 1, 1, oceanTuning().scale, oceanTuning().scale, 0.5);
        return v[0];
    }
    double oceanFromRaw(double raw) const {
        if (terrain_ < 6) return 0.0;
        double t = (raw - oceanTuning().lo) / (oceanTuning().hi - oceanTuning().lo);
        t = std::max(0.0, std::min(1.0, t));
        return t * t * (3.0 - 2.0 * t);
    }
    double oceanAt(double x, double z) const { return oceanFromRaw(oceanRaw(x, z)); }
    void setTerrain(int t) { terrain_ = std::max(0, std::min(TERRAIN_LATEST, t)); mountains_ = terrain_ >= 1; cache_.clear(); }
    // ab 1.85 die Schwefeltiefe ist eine eigene Welt: WM_OVERWORLD erzeugt überall Oberwelt (hinter der alten Grenze nur noch
    // Grundgestein als Weltrand), WM_SULFUR überall Schwefeltiefe. WM_AUTO (Werkzeuge, ältere Prüfungen) entscheidet nach x.
    enum WorldMode { WM_AUTO = 0, WM_OVERWORLD = 1, WM_SULFUR = 2 };
    void setWorldMode(int m) { worldMode_ = m; }
    fortress::Hall fortressHall(int x, int z) const { return fortress::hallNear(sd_, x, z); }  // ab 1.85
    int worldMode() const { return worldMode_; }
    int terrain() const { return terrain_; }
    void setMountains(bool m) { setTerrain(m ? TERRAIN_LATEST : 0); }
    bool mountains() const { return mountains_; }
    // ab 1.66 (Geländestand 4): seltenere Berggebiete (etwa 23 statt 33 % der Fläche berührt) und flache Ebenen um sie herum
    static constexpr double MOUNTAIN_LO4 = 0.90, MOUNTAIN_HI4 = 1.60, PLAIN_MID4 = 0.62, PLAIN_HALF4 = 0.30, PLAIN_FLAT4 = 0.45;
    double mountainFromRaw(double raw) const {
        if (!mountains_) return 0.0;
        const double lo = terrain_ >= 4 ? MOUNTAIN_LO4 : MOUNTAIN_LO, hi = terrain_ >= 4 ? MOUNTAIN_HI4 : MOUNTAIN_HI;
        double t = (raw - lo) / (hi - lo);
        t = std::max(0.0, std::min(1.0, t));
        return t * t * (3.0 - 2.0 * t);
    }
    double mountainAt(double x, double z) const { return mountains_ ? mountainFromRaw(mountainRaw(x, z)) : 0.0; }
    // 0..1: wie stark das Gelände hier zur Ebene geglättet wird (nur Geländestand 4; ein Band knapp außerhalb der Berggebiete)
    double plainFromRaw(double raw) const {
        if (terrain_ < 4) return 0.0;
        double p = 1.0 - std::fabs(raw - PLAIN_MID4) / PLAIN_HALF4;
        p = std::max(0.0, std::min(1.0, p));
        return p * p * (3.0 - 2.0 * p);
    }
private:
    std::unordered_map<int64_t, std::unique_ptr<BaseChunk>> cache_;
    std::unordered_map<int64_t, std::pair<uint8_t, int16_t>> entranceBiome_;  // Biom und (ab 1.80) Geländehöhe der Höhleneingänge je Gebiet (Zwischenspeicher)

    static int64_t key(int cx, int cz) { return (int64_t(cx) << 32) ^ uint32_t(cz); }

    const BaseChunk& base(int cx, int cz) {
        auto it = cache_.find(key(cx, cz));
        if (it == cache_.end()) {
            auto bc = std::make_unique<BaseChunk>();
            makeBase(cx, cz, *bc);
            it = cache_.emplace(key(cx, cz), std::move(bc)).first;
        }
        return *it->second;
    }

    void trimCache(int cx, int cz) {  // Basis-Chunks weit entfernt vom aktuellen Chunk wieder freigeben
        if (cache_.size() < 500) return;  // ca. 16 MB
        for (auto it = cache_.begin(); it != cache_.end();) {
            int ex = int(it->first >> 32), ez = int(uint32_t(it->first & 0xffffffffu));
            if (std::abs(ex - cx) > 10 || std::abs(ez - cz) > 10) it = cache_.erase(it); else ++it;
        }
    }

    // ---------- Gelände ----------
    static constexpr double MOUNTAIN_ROUGH = 3.5, MOUNTAIN_RISE = 1.0, MOUNTAIN_CAP_PULL = 8.0;  // Zellen zu 8 Blöcken Höhe
    static constexpr int MOUNTAIN_CAP_CELL = 12;  // ab y = 96 drückt es die Gipfel herunter
    static constexpr double MOUNTAIN_3D_XZ = 0.30, MOUNTAIN_3D_Y = 0.16, MOUNTAIN_3D_AMP = 18.0;
    void density(std::vector<double>& ad, int i, int j, int k, int l, int i1, int j1, const double* temp, const double* humid) {
        const double d = 684.412, d1 = 684.412;
        std::vector<double> f77, f76, f85, f84, f83;
        n6_.gen2D(f77, i, k, l, j1, 1.121, 1.121);
        n7_.gen2D(f76, i, k, l, j1, 200.0, 200.0);
        n3_.gen(f85, i, j, k, l, i1, j1, d / 80.0, d1 / 160.0, d / 80.0);
        n1_.gen(f84, i, j, k, l, i1, j1, d, d1, d);
        n2_.gen(f83, i, j, k, l, i1, j1, d, d1, d);
        std::vector<double> fm3;
        if (mountains_) mnt3_.gen(fm3, i, j, k, l, i1, j1, MOUNTAIN_3D_XZ, MOUNTAIN_3D_Y, MOUNTAIN_3D_XZ);
        ad.assign(size_t(l) * i1 * j1, 0.0);
        int k1 = 0, l1 = 0;
        const int i2 = 16 / l;
        for (int j2 = 0; j2 < l; ++j2) {
            int k2 = j2 * i2 + i2 / 2;
            for (int l2 = 0; l2 < j1; ++l2) {
                int i3 = l2 * i2 + i2 / 2;
                double d2 = temp[k2 * 16 + i3];
                double d3 = humid[k2 * 16 + i3] * d2;
                double d4 = 1.0 - d3;
                d4 *= d4; d4 *= d4;
                d4 = 1.0 - d4;
                double d5 = (f77[l1] + 256.0) / 512.0;
                d5 *= d4;
                if (d5 > 1.0) d5 = 1.0;
                double d6 = f76[l1] / 8000.0;
                if (d6 < 0.0) d6 = -d6 * 0.3;
                d6 = d6 * 3.0 - 2.0;
                if (d6 < 0.0) {
                    d6 /= 2.0;
                    if (d6 < -1.0) d6 = -1.0;
                    d6 /= 1.4;
                    d6 /= 2.0;
                    d5 = 0.0;
                } else {
                    if (d6 > 1.0) d6 = 1.0;
                    d6 /= 8.0;
                }
                if (d5 < 0.0) d5 = 0.0;
                d5 += 0.5;
                d6 = (d6 * double(i1)) / 16.0;
                double d7 = double(i1) / 2.0 + d6 * 4.0;
                // ab 1.63 Berge: im Berggebiet höher und viel zerklüfteter (das 3D-Rauschen bekommt mehr Gewicht: Steilwände,
                // Überhänge, Felsbögen, schwebende Brocken – wie die alten Klötzchen-Berge, nicht realistisch)
                const double mraw = mountains_ ? mountainRaw(double((i + j2) * 4), double((k + l2) * 4)) : -9.0;
                const double ocn = terrain_ >= 6 ? oceanAt(double((i + j2) * 4), double((k + l2) * 4)) : 0.0;  // ab 1.90 Ozean
                double mnt = mountainFromRaw(mraw) * (1.0 - ocn);
                const double coastW = terrain_ >= 10 ? std::min(1.0, ocn * coastShape().gain) : 0.0;  // ab 2.01: schon am Rand des Ozeans voll
                if (coastW > 0.0) mnt *= std::max(0.0, 1.0 - coastShape().mntFade * coastW);  // ab 2.01: Berge klingen vor der Küste aus
                if (terrain_ >= 4) d5 = std::max(0.35, d5 * (1.0 - PLAIN_FLAT4 * plainFromRaw(mraw)));  // ab 1.66: Ebenen
                d5 += mnt * MOUNTAIN_ROUGH;
                d7 += mnt * MOUNTAIN_RISE;
                if (ocn > 0.0 && terrain_ >= 7) {  // ab 1.91: flacher, sanft abfallend
                    d7 -= ocn * (terrain_ >= 8 ? oceanShape().drop8 : oceanShape().drop);
                    d5 = std::max(0.2, d5 * (1.0 - oceanShape().flat * ocn));
                } else if (ocn > 0.0) {  // 1.90 Ozean: tiefer und flacher Grund
                    d7 -= ocn * OCEAN_DROP;
                    d5 = std::max(0.35, d5 * (1.0 - 0.45 * ocn));
                }
                const double noiseK = terrain_ >= 7 ? 1.0 - oceanShape().noiseDamp * ocn : 1.0;
                ++l1;
                for (int j3 = 0; j3 < i1; ++j3) {
                    double d8;
                    double d5e = d5;
                    if (terrain_ >= 3 && mnt > 0.0) {  // ab 1.65: unter dem Meeresspiegel ohne die Berg-Zerklüftung (sanfte Gewässerböden)
                        double a5 = std::max(0.0, std::min(1.0, (double(j3) - 7.0) / 2.5));
                        d5e = d5 - mnt * MOUNTAIN_ROUGH * (1.0 - a5 * a5);
                    }
                    double d9 = ((double(j3) - d7) * 12.0) / d5e;
                    if (d9 < 0.0) d9 *= 4.0;
                    double d10 = f84[k1] / 512.0, d11 = f83[k1] / 512.0;
                    double d12 = (f85[k1] / 10.0 + 1.0) / 2.0;
                    if (d12 < 0.0) d8 = d10;
                    else if (d12 > 1.0) d8 = d11;
                    else d8 = d10 + (d11 - d10) * d12;
                    if (terrain_ >= 10 && ocn > 0.0 && double(j3) > coastShape().seaCell) {  // ab 2.01 sanfte Küsten (siehe CoastShape)
                        const double above = double(j3) - coastShape().seaCell;
                        const double cw = coastW;
                        const double kk = std::max(0.0, 1.0 - coastShape().noiseAbove * cw * std::min(1.0, above));
                        d8 = d8 * noiseK * kk - d9 - cw * coastShape().pull * above;
                    } else
                    d8 = d8 * noiseK - d9;
                    if (mnt > 0.0) {  // zerklüftet; ab Geländestand 3 (1.65) unter dem Meeresspiegel kaum noch (keine Steilwände unter Wasser)
                        double a3 = 1.0;
                        if (terrain_ >= 3) { a3 = std::max(0.0, std::min(1.0, (double(j3) - 7.0) / 2.5)); a3 *= a3; }
                        d8 += mnt * MOUNTAIN_3D_AMP * fm3[k1] * a3;
                    }
                    if (mnt > 0.0 && j3 > MOUNTAIN_CAP_CELL) d8 -= mnt * double(j3 - MOUNTAIN_CAP_CELL) * MOUNTAIN_CAP_PULL;  // Gipfel bleiben unter den Inseln
                    if (j3 > i1 - 4) {
                        double d13 = double(float(j3 - (i1 - 4)) / 3.0f);
                        d8 = d8 * (1.0 - d13) + -10.0 * d13;
                    }
                    ad[k1] = d8;
                    ++k1;
                }
            }
        }
    }

    // ab 1.55: Gewässer tiefer. Der Grund unter Wasser sinkt um gut die Hälfte seiner Tiefe (höchstens 5 Blöcke); Küstenlinie
    // und Land bleiben genau gleich, nur Meere und Seen werden tiefer.
    static constexpr double WATER_DEEPEN = 0.6;
    static void deepenWater(uint8_t* a, int terrain = 0) {
        const double deepen = terrain >= 3 ? 0.42 : WATER_DEEPEN;  // ab 1.65 flacher (kleine Gewässer bleiben flach, die Hänge steiler nur wenig)
        const int maxExtra = terrain >= 3 ? 4 : 5;
        for (int i = 0; i < 256; ++i) {
            uint8_t* col = &a[i * H];
            if (col[SEA_Y] != WATER) continue;
            int top = SEA_Y;
            while (top > 1 && col[top] == WATER) --top;  // oberster fester Block unter dem Wasser
            if (col[top] != STONE) continue;
            const int extra = std::min(maxExtra, int(double(SEA_Y - top) * deepen + 0.5));
            for (int y = top; y > top - extra && y > 4; --y) col[y] = WATER;
        }
    }
    void generateTerrain(int cx, int cz, uint8_t* blocks, const double* temp, const double* humid) {
        const int byte0 = 4, sea = 64, k = byte0 + 1, ysz = 17, l = byte0 + 1;
        std::vector<double> f;
        density(f, cx * byte0, 0, cz * byte0, k, ysz, l, temp, humid);
        for (int i1 = 0; i1 < byte0; ++i1)
            for (int j1 = 0; j1 < byte0; ++j1)
                for (int k1 = 0; k1 < 16; ++k1) {
                    const double d = 0.125;
                    double d1 = f[((i1 + 0) * l + (j1 + 0)) * ysz + (k1 + 0)];
                    double d2 = f[((i1 + 0) * l + (j1 + 1)) * ysz + (k1 + 0)];
                    double d3 = f[((i1 + 1) * l + (j1 + 0)) * ysz + (k1 + 0)];
                    double d4 = f[((i1 + 1) * l + (j1 + 1)) * ysz + (k1 + 0)];
                    double d5 = (f[((i1 + 0) * l + (j1 + 0)) * ysz + (k1 + 1)] - d1) * d;
                    double d6 = (f[((i1 + 0) * l + (j1 + 1)) * ysz + (k1 + 1)] - d2) * d;
                    double d7 = (f[((i1 + 1) * l + (j1 + 0)) * ysz + (k1 + 1)] - d3) * d;
                    double d8 = (f[((i1 + 1) * l + (j1 + 1)) * ysz + (k1 + 1)] - d4) * d;
                    for (int l1 = 0; l1 < 8; ++l1) {
                        const double d9 = 0.25;
                        double d10 = d1, d11 = d2;
                        double d12 = (d3 - d1) * d9, d13 = (d4 - d2) * d9;
                        for (int i2 = 0; i2 < 4; ++i2) {
                            int j2 = ((i2 + i1 * 4) << 11) | ((0 + j1 * 4) << 7) | (k1 * 8 + l1);
                            const double d14 = 0.25;
                            double d15 = d10, d16 = (d11 - d10) * d14;
                            for (int k2 = 0; k2 < 4; ++k2) {
                                uint8_t b = AIR;
                                if (k1 * 8 + l1 < sea) b = WATER;  // Eis in kalten Spalten entfällt
                                if (d15 > 0.0) b = STONE;
                                blocks[j2] = b;
                                j2 += H;
                                d15 += d16;
                            }
                            d10 += d12;
                            d11 += d13;
                        }
                        d1 += d5; d2 += d6; d3 += d7; d4 += d8;
                    }
                }
    }

    // ---------- Oberfläche (Gras/Sand/Kies/Sandstein, Grundgestein) ----------
    // Glattes Wertrauschen (0..1) für eine wellige statt fleckige Biomgrenze: Wellenlänge etwa 9 Blöcke plus feinere 4-Block-Welle
    static float edgeNoise(int wx, int wz) {
        auto h = [](int x, int z, uint32_t s) {
            uint32_t v = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + s * 2246822519u;
            v = (v ^ (v >> 13)) * 1274126177u;
            return float((v ^ (v >> 16)) & 0xFFFFFF) / float(0x1000000);
        };
        auto vn = [&](float x, float z, uint32_t s) {
            const int xi = int(std::floor(x)), zi = int(std::floor(z));
            float tx = x - xi, tz = z - zi;
            tx = tx * tx * (3.f - 2.f * tx); tz = tz * tz * (3.f - 2.f * tz);
            const float a = h(xi, zi, s), b = h(xi + 1, zi, s), c = h(xi, zi + 1, s), d = h(xi + 1, zi + 1, s);
            return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
        };
        return 0.7f * vn(wx / 9.f, wz / 9.f, 91u) + 0.3f * vn(wx / 4.f, wz / 4.f, 92u);
    }
    // Fleckiges Muster (fest je Weltposition), nur noch für die Kiesflecken an Stränden
    static float ashDither(int wx, int wz) {
        auto h = [](int x, int z, uint32_t s) {
            uint32_t v = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + s * 2246822519u;
            v = (v ^ (v >> 13)) * 1274126177u;
            return float((v ^ (v >> 16)) & 0xFFFFFF) / float(0x1000000);
        };
        const int gx = wx >= 0 ? wx / 3 : (wx - 2) / 3, gz = wz >= 0 ? wz / 3 : (wz - 2) / 3;
        return 0.65f * h(gx, gz, 77u) + 0.35f * h(wx, wz, 78u);
    }

    void replaceBlocks(int cx, int cz, uint8_t* a, const uint8_t* biomes, JRandom& rand, const double* ashV) {
        const int sea = 64;
        const double d = 0.03125;
        std::vector<double> sandN, gravelN, stoneN;
        n4_.gen(sandN, cx * 16, cz * 16, 0, 16, 16, 1, d, d, 1.0);
        n4_.gen(gravelN, cx * 16, 109, cz * 16, 16, 1, 16, d, 1.0, d);
        n5_.gen(stoneN, cx * 16, cz * 16, 0, 16, 16, 1, d * 2.0, d * 2.0, d * 2.0);
        // Hinweis: gravelN nutzt denselben Generator wie sandN
        for (int k = 0; k < 16; ++k)
            for (int l = 0; l < 16; ++l) {
                Biome bg = Biome(biomes[l * 16 + k]);
                bool flag = sandN[k + l * 16] + rand.nextDouble() * 0.2 > 0.0;
                bool flag1 = gravelN[k + l * 16] + rand.nextDouble() * 0.2 > 3.0;
                int i1 = int(stoneN[k + l * 16] / 3.0 + 3.0 + rand.nextDouble() * 0.25);
                if (i1 <= 0) i1 = 1;  // ab 1.40 keine kahlen Steinflecken mehr: immer mindestens eine dünne Boden-/Sandschicht
                int j1 = -1;
                uint8_t top = bg == DESERT || bg == OCEAN ? uint8_t(SAND) : uint8_t(GRASS);
                uint8_t filler = bg == DESERT || bg == OCEAN ? uint8_t(SAND) : uint8_t(DIRT);  // ab 1.90 Ozean: Sandgrund
                if (bg == OCEAN && ashDither(cx * 16 + l - 3301, cz * 16 + k + 5113) < 0.10f) top = filler = GRAVEL;  // vereinzelt Kies
                uint8_t b1 = top, b2 = filler;
                for (int k1 = 127; k1 >= 0; --k1) {
                    int l1 = (l * 16 + k) * H + k1;
                    // ab 1.62 Grundgestein nur noch eine flache Schicht ganz unten (y = 0); der Zufallswert wird weiter gezogen,
                    // damit der Rest der Welt gleich bleibt
                    if (rand.nextInt(5) >= 0 && k1 == 0) { a[l1] = BEDROCK; continue; }
                    uint8_t b3 = a[l1];
                    if (b3 == AIR) { j1 = -1; continue; }
                    if (b3 != STONE) continue;
                    if (j1 == -1) {
                        if (i1 <= 0) {
                            b1 = AIR;
                            b2 = STONE;
                        } else if (k1 >= sea - 4 && k1 <= sea + 1) {
                            b1 = top;
                            b2 = filler;
                            // Statt Kiesstränden (oben Luft, darunter Kies) gibt es Sandstrände;
                            // Kies nur noch als kleine Flecken darin (etwa ein Fünftel der Kiesstellen, fleckig verteilt)
                            if (flag1) {
                                const bool gravelPatch = ashDither(cx * 16 + l + 7919, cz * 16 + k - 104729) < 0.30f;
                                b1 = gravelPatch ? uint8_t(GRAVEL) : uint8_t(SAND);
                                b2 = gravelPatch ? uint8_t(GRAVEL) : uint8_t(SAND);
                            }
                            if (flag) b1 = SAND;
                            if (flag) b2 = SAND;
                        }
                        if (k1 < sea && b1 == AIR) b1 = WATER;
                        j1 = i1;
                        if (k1 >= sea - 1) a[l1] = b1; else a[l1] = b2;
                        continue;
                    }
                    if (j1 <= 0) continue;
                    --j1;
                    a[l1] = b2;
                    if (j1 == 0 && b2 == SAND) {
                        j1 = rand.nextInt(4);
                        b2 = SANDSTONE;
                    }
                }
            }
        // ab 1.89 ohne Ascheöde: kein Auffüllen mit Asche und kein Aschesaum mehr
    }

public:
    // bis 1.88 grauer Aschehimmel über der Ascheöde; ab 1.89 ohne Ascheöde immer 0 (die Abfragen im Spiel bleiben bestehen)
    double ashNoiseAt(int x, int z) const {
        double a = 0.0;
        uint8_t b;
        climate(x, z, 1, 1, nullptr, nullptr, &b, &a);
        return a;
    }
    float ashSkyAt(int, int) const { return 0.f; }
private:

    // ---------- Höhlen ----------
    void caveWorm(int64_t lseed, int cxT, int czT, uint8_t* a, double d, double d1, double d2, float f, float f1, float f2, int k, int i1, double d3) {
        const double d4 = double(cxT * 16 + 8), d5 = double(czT * 16 + 8);
        float f3 = 0.f, f4 = 0.f;
        JRandom random(lseed);
        if (i1 <= 0) {
            int j1 = 8 * 16 - 16;
            i1 = j1 - random.nextInt(j1 / 4);
        }
        bool flag = false;
        if (k == -1) { k = i1 / 2; flag = true; }
        int k1 = random.nextInt(i1 / 2) + i1 / 4;
        bool flag1 = random.nextInt(6) == 0;
        for (; k < i1; ++k) {
            double d6 = 1.5 + double(jsin(float(k) * 3.141593f / float(i1)) * f * 1.0f);
            double d7 = d6 * d3;
            float f5 = jcos(f2), f6 = jsin(f2);
            d += double(jcos(f1) * f5);
            d1 += double(f6);
            d2 += double(jsin(f1) * f5);
            if (flag1) f2 *= 0.92f; else f2 *= 0.7f;
            f2 += f4 * 0.1f;
            f1 += f3 * 0.1f;
            f4 *= 0.9f;
            f3 *= 0.75f;
            { float r1 = random.nextFloat(), r2 = random.nextFloat(), r3 = random.nextFloat(); f4 += (r1 - r2) * r3 * 2.0f; }
            { float r1 = random.nextFloat(), r2 = random.nextFloat(), r3 = random.nextFloat(); f3 += (r1 - r2) * r3 * 4.0f; }
            if (!flag && k == k1 && f > 1.0f) {  // Verzweigung in zwei Äste
                int64_t s1 = random.nextLong();
                float w1 = random.nextFloat() * 0.5f + 0.5f;
                caveWorm(s1, cxT, czT, a, d, d1, d2, w1, f1 - 1.570796f, f2 / 3.0f, k, i1, 1.0);
                int64_t s2 = random.nextLong();
                float w2 = random.nextFloat() * 0.5f + 0.5f;
                caveWorm(s2, cxT, czT, a, d, d1, d2, w2, f1 + 1.570796f, f2 / 3.0f, k, i1, 1.0);
                return;
            }
            if (!flag && random.nextInt(4) == 0) continue;
            double d8 = d - d4, d9 = d2 - d5, d10 = double(i1 - k), d11 = double(f + 2.0f + 16.0f);
            if ((d8 * d8 + d9 * d9) - d10 * d10 > d11 * d11) return;
            if (d < d4 - 16.0 - d6 * 2.0 || d2 < d5 - 16.0 - d6 * 2.0 || d > d4 + 16.0 + d6 * 2.0 || d2 > d5 + 16.0 + d6 * 2.0) continue;
            int l1 = floorD(d - d6) - cxT * 16 - 1;
            int i2 = floorD(d + d6) - cxT * 16 + 1;
            int j2 = floorD(d1 - d7) - 1;
            int k2 = floorD(d1 + d7) + 1;
            int l2 = floorD(d2 - d6) - czT * 16 - 1;
            int i3 = floorD(d2 + d6) - czT * 16 + 1;
            if (l1 < 0) l1 = 0;
            if (i2 > 16) i2 = 16;
            if (j2 < 1) j2 = 1;
            if (k2 > 120) k2 = 120;
            if (l2 < 0) l2 = 0;
            if (i3 > 16) i3 = 16;
            bool flag2 = false;
            for (int j3 = l1; !flag2 && j3 < i2; ++j3)
                for (int l3 = l2; !flag2 && l3 < i3; ++l3)
                    for (int i4 = k2 + 1; !flag2 && i4 >= j2 - 1; --i4) {
                        int j4 = (j3 * 16 + l3) * H + i4;
                        if (i4 < 0 || i4 >= H) continue;
                        if (a[j4] == WATER) flag2 = true;
                        if (i4 != j2 - 1 && j3 != l1 && j3 != i2 - 1 && l3 != l2 && l3 != i3 - 1) i4 = j2;
                    }
            if (flag2) continue;  // Höhlen brechen nicht in Gewässer
            for (int k3 = l1; k3 < i2; ++k3) {
                double d12 = ((double(k3 + cxT * 16) + 0.5) - d) / d6;
                for (int i4 = l2; i4 < i3; ++i4) {
                    double d13 = ((double(i4 + czT * 16) + 0.5) - d2) / d6;
                    int k4 = (k3 * 16 + i4) * H + k2;  // (Index liegt beim ersten Schritt einen Block höher)
                    bool flag3 = false, flag4 = false;
                    if (d12 * d12 + d13 * d13 < 1.0) {
                        for (int l4 = k2 - 1; l4 >= j2; --l4) {
                            double d14 = ((double(l4) + 0.5) - d1) / d7;
                            if (d14 > -0.7 && d12 * d12 + d14 * d14 + d13 * d13 < 1.0) {
                                uint8_t b0 = a[k4];
                                if (b0 == GRASS) flag3 = true;
                                // Auch durch Sand, Sandstein, Asche und Schnee: sonst hätten Wüste und Aschebiom
                                // kaum Höhleneingänge (Sand fällt hier nicht herunter)
                                if (b0 == STONE || b0 == DIRT || b0 == GRASS || b0 == SAND || b0 == SANDSTONE || b0 == SNOW) {
                                    // ab 1.78 wieder ohne Lava in den Höhlen (1.77 füllte ihren Grund bis Höhe 6 und ergab lange, gefüllte
                                    // Gänge): Lava gibt es nur in den Lavaseen (lavafeat)
                                    a[k4] = AIR;
                                    if (flag3 && a[k4 - 1] == DIRT) a[k4 - 1] = GRASS;
                                }
                            }
                            --k4;
                        }
                    }
                }
            }
            if (flag) break;
        }
    }

public:
    // ab 1.93 (Geländestand 9): etwa ein Drittel weniger Höhlen. Weggelassen werden vor allem Gänge, die tief beginnen und
    // das Labyrinth unter der Erde bilden; Gänge, die nahe der Oberfläche beginnen und so die natürlichen Eingänge ergeben,
    // bleiben fast alle. Die Zufallsfolge bleibt dieselbe (entschieden wird über einen eigenen Hash), alles andere im Chunk
    // entsteht also unverändert.
    // Ein Teil der tiefen Gänge wird stattdessen höher angelegt (liftP, Start auf liftY0 + 0..liftDY): so brechen mehr
    // gewöhnliche Höhlengänge zur Oberfläche durch, und Eingänge findet man auch dort, wo bisher kaum welche waren.
    struct CaveTuning { int splitY = 48; double deepSkip = 0.33, shallowSkip = 0.0, liftP = 0.15; int liftY0 = 52, liftDY = 20; bool off = false; };  // gemessen: 31 % weniger Höhlenluft, 36 % mehr Eingänge
    static CaveTuning& caveTuning() { static CaveTuning t; return t; }
private:
    // 0 weglassen, 1 behalten, 2 behalten, aber höher beginnen (startY wird dann gesetzt)
    int keepCave(int i1, int j1, int j, double& startY) const {
        if (terrain_ < 9) return 1;
        uint64_t h = uint64_t(int64_t(i1)) * 0x9E3779B97F4A7C15ull ^ uint64_t(int64_t(j1)) * 0xC2B2AE3D27D4EB4Full ^ uint64_t(j) * 0x165667B19E3779F9ull ^ uint64_t(seed_) * 0xD6E8FEB86659FD93ull;
        h ^= h >> 31; h *= 0x94D049BB133111EBull; h ^= h >> 29;
        const double u = double(h % 100000ull) / 100000.0;
        const CaveTuning& t = caveTuning();
        if (startY >= t.splitY) return u >= t.shallowSkip ? 1 : 0;
        if (u < t.deepSkip) return 0;
        if (u < t.deepSkip + t.liftP) { startY = double(t.liftY0 + int((h >> 20) % uint64_t(t.liftDY + 1))); return 2; }
        return 1;
    }
    void carveCaves(int cx, int cz, uint8_t* a) {
        if (caveTuning().off) return;  // (nur für Messwerkzeuge)
        const int range = 8;
        JRandom rand(seed_);
        int64_t l = rand.nextLong(), l1 = rand.nextLong();
        for (int i1 = cx - range; i1 <= cx + range; ++i1)
            for (int j1 = cz - range; j1 <= cz + range; ++j1) {
                int64_t l2 = int64_t(uint64_t(int64_t(i1)) * uint64_t(l));
                int64_t l3 = int64_t(uint64_t(int64_t(j1)) * uint64_t(l1));
                rand.setSeed(l2 ^ l3 ^ seed_);
                // Höhlen der umliegenden Gebiete
                int n = rand.nextInt(rand.nextInt(rand.nextInt(40) + 1) + 1);
                if (rand.nextInt(5) != 0) n = 0;  // 1 von 5 Gebieten bekommt ein Höhlensystem
                for (int j = 0; j < n; ++j) {
                    double d = double(i1 * 16 + rand.nextInt(16));
                    double d1 = double(rand.nextInt(rand.nextInt(120) + 8));
                    double d2 = double(j1 * 16 + rand.nextInt(16));
                    int k1 = 1;
                    const bool keep = keepCave(i1, j1, j, d1) != 0;  // ab 1.93 (kann d1 anheben)
                    if (rand.nextInt(4) == 0) {  // große Halle
                        int64_t sd = rand.nextLong();
                        float wd = 1.0f + rand.nextFloat() * 6.0f;
                        if (keep) caveWorm(sd, cx, cz, a, d, d1, d2, wd, 0.0f, 0.0f, -1, -1, 0.5);
                        k1 += rand.nextInt(4);
                    }
                    for (int l1b = 0; l1b < k1; ++l1b) {
                        float f = rand.nextFloat() * 3.141593f * 2.0f;
                        float f1 = ((rand.nextFloat() - 0.5f) * 2.0f) / 8.0f;
                        float f2 = rand.nextFloat() * 2.0f;
                        f2 += rand.nextFloat();
                        if (rand.nextInt(10) == 0) { float q1 = rand.nextFloat(), q2 = rand.nextFloat(); f2 *= q1 * q2 * 3.0f + 1.0f; }
                        int64_t sd = rand.nextLong();
                        if (keep) caveWorm(sd, cx, cz, a, d, d1, d2, f2, f, f1, 0, 0, 1.0);
                    }
                }
            }
    }

    // ---------- Zusätzliche Höhleneingänge in Wüste, Schneebiom und Aschebiom ----------
    // Bis 1.79 schräge Stollen (45-60 Grad) von y = 104 bis y = 28..45, in 30 % der Chunks: zu gleichförmig.
    // Ab 1.80 beginnt jeder Eingang an der Geländeoberfläche (Höhe aus dem Grundgelände des Ursprungs-Chunks) und hat eine
    // von drei Formen: ein gewundener, flach abfallender Gang wie die übrigen Höhlen, eine trichterförmige Senke, die unten in
    // einen solchen Gang übergeht, oder ein schmaler, hoher Spalt. Neigung, Richtung und Weite schwanken unterwegs, zwischendurch
    // gibt es ebene Stücke. Nur noch in 14 % der Chunks. Jeder Eingang hängt nur von Weltposition und Seed ab und wird von jedem
    // Chunk, den er berührt, gleich ausgehöhlt; waagerecht reicht er höchstens etwa 56 Blöcke weit.
    static bool carvable(uint8_t b) {
        return b == STONE || b == DIRT || b == GRASS || b == SAND || b == SANDSTONE || b == SNOW || b == GRAVEL ||
               b == COAL_ORE || b == IRON_ORE;
    }
    void carveBlob(int cx, int cz, uint8_t* a, double px, double py, double pz, double r, double ys = 1.15) {  // ys: Streckung nach oben und unten
        const int x0 = std::max(0, floorD(px - r) - cx * 16), x1 = std::min(15, floorD(px + r) - cx * 16);
        const int z0 = std::max(0, floorD(pz - r) - cz * 16), z1 = std::min(15, floorD(pz + r) - cz * 16);
        const int y0 = std::max(12, floorD(py - r * ys)), y1 = std::min(H - 2, floorD(py + r * ys));
        if (x0 > x1 || z0 > z1 || y0 > y1) return;
        for (int x = x0; x <= x1; ++x)  // Höhlen brechen nicht in Gewässer
            for (int z = z0; z <= z1; ++z)
                for (int y = y0; y <= std::min(H - 1, y1 + 1); ++y)
                    if (a[(x * 16 + z) * H + y] == WATER) return;
        for (int x = x0; x <= x1; ++x)
            for (int z = z0; z <= z1; ++z)
                for (int y = y0; y <= y1; ++y) {
                    const double dx = (x + cx * 16 + 0.5 - px) / r, dy = (y + 0.5 - py) / (r * ys), dz = (z + cz * 16 + 0.5 - pz) / r;
                    if (dx * dx + dy * dy + dz * dz >= 1.0) continue;
                    uint8_t& b = a[(x * 16 + z) * H + y];
                    if (carvable(b)) b = AIR;
                }
    }
public:  // (für die Prüfungen erreichbar)
    static constexpr int ENTRANCE_PCT = 14;  // Anteil der Chunks (in diesen Biomen), von denen ein Eingang ausgeht (bis 1.79: 30)
    static constexpr double ENTRANCE_REACH = 56.0;  // höchstens so weit waagerecht vom Startpunkt
    // Oberste feste Zelle einer Spalte im Grundgelände (ohne Flüsse und Höhlen); -1, wenn dort Wasser steht
    int entranceSurface(int ex, int ez) {
        const int ccx = floorD(ex / 16.0), ccz = floorD(ez / 16.0);
        double temp[256], humid[256];
        uint8_t biome[256];
        climate(ccx * 16, ccz * 16, 16, 16, temp, humid, biome);
        std::vector<uint8_t> blk(size_t(16) * 16 * H, AIR);
        generateTerrain(ccx, ccz, blk.data(), temp, humid);
        const uint8_t* col = &blk[size_t(((ex - ccx * 16) * 16 + (ez - ccz * 16)) * H)];
        for (int y = H - 1; y > 0; --y) {
            if (col[y] == WATER) return -1;
            if (col[y] != AIR) return y;
        }
        return -1;
    }
    void carveEntrances(int cx, int cz, uint8_t* a) {
        const int range = 4;
        for (int i1 = cx - range; i1 <= cx + range; ++i1)
            for (int j1 = cz - range; j1 <= cz + range; ++j1) {
                JRandom r(int64_t((uint64_t(int64_t(i1)) * 0x2545F4914F6CDD1DULL) ^ (uint64_t(int64_t(j1)) * 0x9E3779B97F4A7C15ULL) ^
                                  (uint64_t(seed_) * 0xD1B54A32D192ED03ULL) ^ 0x51ED27ULL));
                if (r.nextInt(100) >= ENTRANCE_PCT) continue;
                const int ex = i1 * 16 + r.nextInt(16), ez = j1 * 16 + r.nextInt(16);
                // grobe Prüfung: liegt der Eingang überhaupt in der Nähe dieses Chunks?
                const double ccx = cx * 16 + 8.0, ccz = cz * 16 + 8.0;
                if (std::fabs(ccx - ex) > ENTRANCE_REACH + 20.0 || std::fabs(ccz - ez) > ENTRANCE_REACH + 20.0) continue;
                uint8_t bio; int surf;
                {   // Biom und Höhe des Eingangs merken: jeder Eingang wird von vielen Nachbar-Chunks geprüft (ab 1.36, Leistung)
                    const int64_t ek = key(i1, j1);
                    auto it = entranceBiome_.find(ek);
                    if (it != entranceBiome_.end()) { bio = it->second.first; surf = it->second.second; }
                    else {
                        climate(ex, ez, 1, 1, nullptr, nullptr, &bio);
                        surf = (bio == DESERT || bio == TUNDRA) ? entranceSurface(ex, ez) : -1;
                        if (entranceBiome_.size() > 20000) entranceBiome_.clear();
                        entranceBiome_[ek] = {bio, int16_t(surf)};
                    }
                }
                if (bio != DESERT && bio != TUNDRA) continue;
                if (surf < SEA_Y - 2 || surf > H - 8) continue;
                carveEntrance(cx, cz, a, r, ex + 0.5, double(surf) + 1.0, ez + 0.5);
            }
    }
    void carveEntrance(int cx, int cz, uint8_t* a, JRandom& r, double px, double py, double pz) {
        const double sx = px, sz = pz;
        const int form = r.nextInt(100) < 50 ? 0 : (r.nextInt(100) < 55 ? 1 : 2);  // 0 Gang, 1 Senke, 2 Spalt
        float yaw = r.nextFloat() * 6.2831853f, dyaw = 0.f;
        const float yaw0 = yaw;
        const int bottom = int(py) - 16 - r.nextInt(16);  // 16..31 Blöcke unter der Oberfläche
        const double base = form == 2 ? 1.1 + r.nextFloat() * 0.3 : 1.7 + r.nextFloat() * 0.8;
        const float wob = r.nextFloat() * 6.2831853f, wobF = 0.18f + r.nextFloat() * 0.2f;
        if (form == 1) {  // Senke: weiter Trichter, der sich nach unten verengt und leicht versetzt
            const double top = 3.6 + r.nextFloat() * 1.6;
            const int depth = 6 + r.nextInt(6);
            const float dx = (r.nextFloat() - 0.5f) * 0.5f, dz = (r.nextFloat() - 0.5f) * 0.5f;
            for (int k = 0; k <= depth * 2; ++k) {
                const double t = double(k) / double(depth * 2);
                carveBlob(cx, cz, a, px, py, pz, top + (base - top) * t + 0.4 * std::sin(k * 0.9 + wob), 0.8);
                px += dx; pz += dz; py -= 0.5;
            }
        }
        float pitch = form == 1 ? 0.25f + r.nextFloat() * 0.2f : 0.30f + r.nextFloat() * 0.25f;  // abwärts, 15-30 Grad
        int flatLeft = 0;
        double travel = 0.0;
        for (int step = 0; step < 220 && py > bottom; ++step) {
            const double d = std::sqrt((px - sx) * (px - sx) + (pz - sz) * (pz - sz));
            if (d > ENTRANCE_REACH) break;
            const double rad = base * (1.0 + 0.22 * std::sin(float(step) * wobF + wob)) + (step < 4 ? 0.4 : 0.0);  // am Mund etwas weiter
            carveBlob(cx, cz, a, px, py, pz, rad, form == 2 ? 2.2 : 1.0);
            const float p = flatLeft > 0 ? 0.04f : pitch;
            px += std::cos(yaw) * std::cos(p) * 0.8;
            pz += std::sin(yaw) * std::cos(p) * 0.8;
            py -= std::sin(p) * 0.8;
            travel += 0.8;
            dyaw = dyaw * 0.85f + (r.nextFloat() - 0.5f) * 0.10f;  // gewunden wie die übrigen Höhlen
            if (yaw - yaw0 > 1.2f) dyaw = std::min(dyaw, -0.02f);  // aber nicht im Kreis zurück unter den Eingang
            if (yaw - yaw0 < -1.2f) dyaw = std::max(dyaw, 0.02f);
            yaw += dyaw;
            pitch = std::max(0.12f, std::min(0.62f, pitch + (r.nextFloat() - 0.5f) * 0.10f));
            if (flatLeft > 0) --flatLeft;
            else if (r.nextInt(40) == 0) flatLeft = 5 + r.nextInt(10);  // zwischendurch ein ebenes Stück
        }
        carveBlob(cx, cz, a, px, py, pz, 2.6 + r.nextFloat() * 1.6);  // Kammer am Ende
        (void)travel;
    }

public:
    // ---------- Fliegende Inseln (ab 1.60) ----------
    // Die Welt ist in Zellen von 112x112 Blöcken geteilt; in gut jeder dritten liegt eine Insel (Lage, Größe und Form fest aus
    // dem Seed). Jede Spalte fragt die Inseln der Nachbarzellen ab, daher passen sie über Chunk-Grenzen zusammen.
    struct Island {
        double x, z, R, ca, sa, ex, ez, a[3], p[3];
        int top;
        bool pond; double px, pz, pr;
        uint32_t seed;
    };
    static constexpr int ISL_CELL = 112;
    static uint32_t islHash(uint32_t a) { a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; a ^= a >> 16; return a; }
    bool islandInCell(int gx, int gz, Island& is) const {
        uint32_t h = islHash(uint32_t(gx) * 0x9E3779B1u ^ islHash(uint32_t(gz) + 0x632BE5u) ^ uint32_t(seed_ * 0x2545F491ll));
        auto rnd = [&]() { h = islHash(h + 0x6D2B79F5u); return double(h & 0xFFFFFF) / double(0x1000000); };
        if (rnd() > 0.36) return false;
        is.R = 6.0 + rnd() * 6.5;                                   // 6..12,5 Blöcke Radius
        const double m = 16.0 + is.R;
        is.x = gx * double(ISL_CELL) + m + rnd() * (ISL_CELL - 2 * m);
        is.z = gz * double(ISL_CELL) + m + rnd() * (ISL_CELL - 2 * m);
        const double ang = rnd() * 6.2831853;
        is.ca = std::cos(ang); is.sa = std::sin(ang);
        const double el = 1.0 + rnd() * 0.45;                       // leicht länglich
        is.ex = el; is.ez = 1.0 / std::sqrt(el);
        for (int k = 0; k < 3; ++k) { is.a[k] = (k == 0 ? 0.10 : 0.07) + rnd() * 0.10; is.p[k] = rnd() * 6.2831853; }
        is.top = ISLAND_TOP - (rnd() < 0.5 ? 0 : 1);
        is.pond = is.R >= 7.0 && rnd() < 0.65;
        const double pa = rnd() * 6.2831853, pd = rnd() * 0.3 * is.R;
        is.px = is.x + std::cos(pa) * pd; is.pz = is.z + std::sin(pa) * pd;
        is.pr = 1.7 + rnd() * std::min(1.6, is.R * 0.18);
        is.seed = h;
        return true;
    }
    // t: Abstand vom Mittelpunkt relativ zum Rand (0 Mitte .. 1 Rand), < 1 = auf der Insel
    static double islandT(const Island& is, double x, double z) {
        const double dx = x - is.x, dz = z - is.z;
        const double u = (dx * is.ca + dz * is.sa) / is.ex, v = (-dx * is.sa + dz * is.ca) / is.ez;
        const double th = std::atan2(v, u);
        const double rr = is.R * (1.0 + is.a[0] * std::sin(2 * th + is.p[0]) + is.a[1] * std::sin(3 * th + is.p[1]) + is.a[2] * std::sin(5 * th + is.p[2]));
        return std::sqrt(u * u + v * v) / std::max(1.0, rr);
    }
    void islandsNear(double x0, double z0, double x1, double z1, std::vector<Island>& out) const {
        const double M = 30.0;
        for (int gx = int(std::floor((x0 - M) / ISL_CELL)); gx <= int(std::floor((x1 + M) / ISL_CELL)); ++gx)
            for (int gz = int(std::floor((z0 - M) / ISL_CELL)); gz <= int(std::floor((z1 + M) / ISL_CELL)); ++gz) {
                Island is;
                if (islandInCell(gx, gz, is)) out.push_back(is);
            }
    }
    // Spalte einer Insel: Gras oben, 2-3 Erde, darunter Stein, nach unten zapfenartig zulaufend; kleiner Teich
    static bool islandColumn(const Island& is, int x, int z, int& top, int& bottom, int& pondDepth) {
        const double t = islandT(is, x + 0.5, z + 0.5);
        if (t >= 1.0) return false;
        const uint32_t hh = islHash(uint32_t(x) * 0x27d4eb2du ^ uint32_t(z) * 0x165667b1u ^ is.seed);
        top = is.top - (t > 0.86 ? 1 : 0);  // oben fast eben, nur der Rand eine Stufe tiefer
        const double depth = 2.0 + is.R * 1.5 * std::pow(1.0 - t, 0.8) + double((hh >> 4) % 4) + 1.5 * std::sin(x * 0.7 + is.p[0]) * std::cos(z * 0.6 + is.p[1]);
        bottom = top - std::max(1, int(depth));
        pondDepth = 0;
        if (is.pond) {
            const double pd = std::hypot(x + 0.5 - is.px, z + 0.5 - is.pz);
            if (pd < is.pr && t < 0.7) pondDepth = pd < is.pr - 1.0 ? 2 : 1;
        }
        return true;
    }
    void addIslands(int cx, int cz, uint8_t* a) const {
        std::vector<Island> isl;
        islandsNear(cx * 16.0, cz * 16.0, cx * 16.0 + 16, cz * 16.0 + 16, isl);
        for (const Island& is : isl)
            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z) {
                    int top, bottom, pond;
                    const int wx = cx * 16 + x, wz = cz * 16 + z;
                    if (!islandColumn(is, wx, wz, top, bottom, pond)) continue;
                    uint8_t* col = &a[(x * 16 + z) * H];
                    int ground = H - 1;
                    while (ground > 0 && col[ground] == AIR) --ground;
                    bottom = std::max(bottom, ground + 4);  // nie mit dem Gelände (Berge) verwachsen
                    if (bottom > top) continue;
                    const int dirtBot = top - 2 - int(islHash(uint32_t(wx * 31 + wz)) & 1);
                    for (int y = bottom; y <= top; ++y) {
                        uint8_t b = y == top ? uint8_t(YELLOW_GRASS) : (y >= dirtBot ? uint8_t(DIRT) : uint8_t(STONE));
                        if (b == STONE && (islHash(uint32_t(wx) * 73u ^ uint32_t(y) * 19349663u ^ uint32_t(wz) * 83492791u ^ is.seed) % 40) == 0) b = COAL_ORE;
                        // ab 1.67 Voltariterz: nur hier, in kleinen Nestern (2x2x2, etwa halb gefüllt); etwa dreimal so dicht wie die
                        // Edelsteine im Untergrund (gemessen: dort 0,13 % des Steins unter y 16, hier etwa 0,4 % des Inselsteins)
                        if (b == STONE && y < dirtBot - 1 &&
                            islHash(uint32_t(wx >> 1) * 2654435761u ^ uint32_t(y >> 1) * 40503u ^ uint32_t(wz >> 1) * 2246822519u ^ is.seed ^ 0x5A17u) % 30 == 0 &&
                            (islHash(uint32_t(wx) * 97u ^ uint32_t(y) * 7919u ^ uint32_t(wz) * 104729u ^ is.seed) & 1))
                            b = VOLTARITE_ORE;
                        col[y] = b;
                    }
                    for (int k = 0; k < pond; ++k) col[top - k] = WATER;  // Teich: Wasser bis zur Grasschicht, Boden Erde
                    if (pond > 0 && top - pond >= bottom) col[top - pond] = DIRT;
                }
    }
    // Bäume der Inseln, die in diesem Gebiet [k, k+16) x [l, l+16) stehen (Goldbäume mit den üblichen Kronenformen)
    template <class BB>
    void islandTrees(BB& w, int k, int l) const {
        std::vector<Island> isl;
        islandsNear(k, l, k + 16, l + 16, isl);
        for (const Island& is : isl) {
            JRandom r(int64_t(is.seed) * 0x5DEECE66DLL + 11);
            const int n = 2 + int(is.R * is.R * 0.07);
            for (int i = 0; i < n; ++i) {
                double x = 0, z = 0;
                bool ok = false;
                for (int tries = 0; tries < 12 && !ok; ++tries) {
                    const double ang = r.nextDouble() * 6.2831853, dd = std::sqrt(r.nextDouble()) * is.R * 0.8;
                    x = is.x + std::cos(ang) * dd; z = is.z + std::sin(ang) * dd;
                    ok = islandT(is, x, z) < 0.72 && (!is.pond || std::hypot(x - is.px, z - is.pz) > is.pr + 1.5);
                }
                const int tx = int(std::floor(x)), tz = int(std::floor(z));
                JRandom tr(int64_t(is.seed) ^ (int64_t(i) * 0x9E3779B97F4A7C15LL));
                if (!ok || tx < k || tx >= k + 16 || tz < l || tz >= l + 16) continue;
                const int y = w.height(tx, tz);
                if (y < ISLAND_LOW || w.get(tx, y - 1, tz) != YELLOW_GRASS) continue;
                GoldTreeBuf<BB> gb{w};
                treeCrownT(gb, tr, tx, y, tz);
            }
        }
    }

private:
    void makeBase(int cx, int cz, BaseChunk& bc) {
        JRandom rand(int64_t(uint64_t(int64_t(cx)) * 0x4f9939f508ULL + uint64_t(int64_t(cz)) * 0x1ef1565bd5ULL));
        double temp[256], humid[256];
        double ashV[256];
        climate(cx * 16, cz * 16, 16, 16, temp, humid, bc.biome.data(), ashV);
        generateTerrain(cx, cz, bc.b.data(), temp, humid);
        deepenWater(bc.b.data(), terrain_);
        carveRivers(cx, cz, bc.b.data(), ashV);
        replaceBlocks(cx, cz, bc.b.data(), bc.biome.data(), rand, ashV);
        carveCaves(cx, cz, bc.b.data());
        carveEntrances(cx, cz, bc.b.data());
        carveLavaLakes(cx, cz, bc.b.data());     // ab 1.76 Lavaseen (Oberfläche auf Höhe 6)
        carveFeatureCaves(cx, cz, bc.b.data());  // ab 1.75 Spinnen- und Pilzhöhlen
        addIslands(cx, cz, bc.b.data());  // ab 1.60
    }

public:
    // ---------- ab 1.75: Spinnen- und Pilzhöhlen (siehe CaveFeatures.h) ----------
    template <class Fn> void caveFeaturesNear(int x0, int z0, int x1, int z1, Fn fn) const { cavefeat::forNear(seed_, x0, z0, x1, z1, fn); }
    // ab 1.76 Lavaseen (siehe lavafeat): Lava bis Höhe 6, darunter und daneben Stein, darüber eine flache Höhle mit Steinufer
    // Liegt der See neben einer Pilzhöhle, wird er nicht erzeugt (ab 1.94 auch für den Spawn der Magmakrokodile abfragbar)
    bool lavaLakeReal(const lavafeat::Lake& L) const {
        const float ext = lavafeat::extent(L);
        bool nearMush = false;  // nie neben einer Pilzhöhle
        cavefeat::forNear(seed_, int(L.x - ext) - 14, int(L.z - ext) - 14, int(L.x + ext) + 14, int(L.z + ext) + 14, [&](const cavefeat::Feature& f) {
            if (f.kind != cavefeat::MUSHROOM) return;
            // ab 1.78 nur der Raum selbst zählt (vorher die Gänge mit: das sperrte große Gebiete für Lavaseen)
            const int bx0 = f.x - f.ax - 14, bz0 = f.z - f.az - 14, bx1 = f.x + f.ax + 14, bz1 = f.z + f.az + 14;
            if (!(L.x + ext < bx0 || L.x - ext > bx1 || L.z + ext < bz0 || L.z - ext > bz1)) nearMush = true;
        });
        return !nearMush;
    }
    void carveLavaLakes(int cx, int cz, uint8_t* a) const {
        const int X0 = cx * 16, Z0 = cz * 16;
        lavafeat::forNear(seed_, X0, Z0, X0 + 15, Z0 + 15, [&](const lavafeat::Lake& L) {
            if (!lavaLakeReal(L)) return;
            const int T = lavafeat::TOP;
            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z) {
                    const float m = lavafeat::metric(L, X0 + x + 0.5f, Z0 + z + 0.5f);
                    if (m >= 1.45f) continue;
                    uint8_t* col = &a[(x * 16 + z) * H];
                    auto setc = [&](int y, uint8_t b) { if (y >= 1 && y < H && (col[y] != BEDROCK || y >= 2)) col[y] = b; };
                    if (m < 1.f) {  // Lava, am Rand flacher; darunter fester Grund
                        const int d = m < 0.7f ? L.depth : (m < 0.88f ? 2 : 1);
                        for (int y = T - d + 1; y <= T; ++y) setc(y, LAVA);
                        if (col[T - d] == AIR || col[T - d] == WATER) setc(T - d, STONE);
                    } else {  // Ufer: Stein bis zur Lavaoberfläche (sonst liefe der See in eine Höhle daneben aus)
                        for (int y = T - L.depth; y <= T; ++y) if (col[y] == AIR || col[y] == WATER || isLava(col[y])) setc(y, STONE);
                    }
                    // flache Höhle darüber, zur Mitte am höchsten (Decke aus dem Gestein darüber)
                    const float k = std::sqrt(std::max(0.f, 1.f - (m / 1.45f) * (m / 1.45f)));
                    const int top = T + 1 + std::max(1, int(std::lround(float(L.air) * k)));
                    for (int y = T + 1; y <= top && y < H; ++y) if (col[y] != WATER && col[y] != BEDROCK) col[y] = AIR;
                }
        });
    }
    void carveFeatureCaves(int cx, int cz, uint8_t* a) const {
        const int X0 = cx * 16, Z0 = cz * 16;
        cavefeat::forNear(seed_, X0, Z0, X0 + 15, Z0 + 15, [&](const cavefeat::Feature& f) {
            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z) {
                    uint8_t* col = &a[(x * 16 + z) * H];
                    const int wx = X0 + x, wz = Z0 + z;
                    int surf = H - 1;
                    while (surf > 0 && (col[surf] == AIR || col[surf] == WATER)) --surf;
                    int water = H;
                    for (int y = 1; y < H; ++y) if (col[y] == WATER) { water = y; break; }
                    const int maxHall = std::min(surf - 5, water - 4);
                    const int maxEntr = maxHall;  // ab 1.75 kein Gang bis zur Oberfläche
                    auto clearCell = [&](int y) { if (y >= 2 && col[y] != WATER && !isLava(col[y]) && col[y] != BEDROCK) col[y] = AIR; };
                    const bool hall = cavefeat::ellipse(f, wx, wz) < 1.f;
                    if (hall) {
                        const int F = cavefeat::floorAt(f, wx, wz), C = cavefeat::ceilAt(f, wx, wz);
                        for (int y = F; y < C && y <= maxHall; ++y) if (!cavefeat::pillarAt(f, wx, wz, y)) clearCell(y);  // ab 1.77 Säulen je Höhe
                        if (cavefeat::inWater(f, wx, wz) && F - f.pondD - 1 >= 2 && F <= maxHall) {  // ab 1.76 Teich oder See
                            const int d = cavefeat::waterDepth(f, wx, wz);
                            for (int y = F - d; y <= F - 1; ++y) col[y] = WATER;
                            if (col[F - d - 1] == AIR || isLava(col[F - d - 1])) col[F - d - 1] = (d >= 2 ? uint8_t(GRAVEL) : uint8_t(STONE));
                        }
                    }
                    const int ylo = std::max(2, f.floorY - 14), yhi = std::min(H - 2, f.floorY + 70);
                    // ab 2.19: erst je Spalte die Gangstücke auswählen, die hier überhaupt liegen können (meist keins); das Ergebnis
                    // ist dasselbe wie bisher (siehe cavefeat::tunnelMask)
                    const uint64_t tm = cavefeat::tunnelMask(f, wx, wz);
                    for (int y = ylo; tm && y <= yhi; ++y) {
                        if (col[y] == AIR) continue;
                        int t = -1;
                        if (!cavefeat::inTunnel(f, tm, wx, y, wz, &t)) continue;
                        if (y > (t == 0 ? maxEntr : maxHall + 2)) continue;
                        clearCell(y);
                    }
                    if (f.kind == cavefeat::MUSHROOM) {
                        // ab 1.76 am Rand des Teichs bleibt fester Grund (sonst liefe er in einen Gang aus), und in der Nähe der
                        // Pilzhöhle gibt es keine Lava
                        const float pm = cavefeat::pondMetric(f, wx + 0.5f, wz + 0.5f);
                        if (pm >= 1.f && pm < 1.35f)
                            for (int y = std::max(2, f.floorY - f.pondD - 1); y <= f.floorY - 1; ++y) if (col[y] == AIR || col[y] == WATER) col[y] = STONE;
                        if (cavefeat::ellipse(f, wx, wz) < 2.2f)  // ab 1.77 weiter hinaus (die tiefen Höhlen haben jetzt Lavaseen)
                            for (int y = 1; y < std::min(H, f.floorY + f.hy + 8); ++y) if (isLava(col[y])) col[y] = STONE;
                    }
                }
        });
    }
    void decorateFeatureCaves(std::vector<uint8_t>& w, int W, int cx, int cz) const {
        const int X0 = cx * 16, Z0 = cz * 16, ox = (cx - 1) * 16, oz = (cz - 1) * 16;
        auto at = [&](int wx, int y, int wz) -> uint8_t& { thread_local uint8_t dummy; dummy = BEDROCK; const int lx = wx - ox, lz = wz - oz;
            if (lx < 0 || lz < 0 || lx >= W || lz >= W || y < 0 || y >= H) return dummy; return w[(size_t(lx) * W + lz) * H + y]; };
        auto solid = [&](uint8_t b) { return b != AIR && b != WATER && !isLava(b) && !isCrossPlant(b) && b != MUSH_STEM_B && b != MUSH_CAP_B; };
        auto mine = [&](int wx, int wz) { return wx >= X0 && wx < X0 + 16 && wz >= Z0 && wz < Z0 + 16; };
        cavefeat::forNear(seed_, X0, Z0, X0 + 15, Z0 + 15, [&](const cavefeat::Feature& f) {
            auto rnd = [&](int x, int y, int z, uint32_t salt) { return cavefeat::h01(cavefeat::hash(f.seed ^ salt, uint32_t(x), uint32_t(y), uint32_t(z))); };
            for (int wx = X0; wx < X0 + 16; ++wx)
                for (int wz = Z0; wz < Z0 + 16; ++wz) {
                    const bool hall = cavefeat::ellipse(f, wx, wz) < 1.f;
                    const int ylo = std::max(2, f.floorY - 4), yhi = std::min(H - 2, f.floorY + f.hy + 4);
                    for (int y = ylo; y <= yhi; ++y) {
                        uint8_t& b = at(wx, y, wz);
                        if (b != AIR) continue;
                        const bool inHall = hall && cavefeat::inHall(f, wx, y, wz);
                        // ab 1.76 die Gänge der Pilzhöhle bleiben kahl, ab 1.77 auch die der Spinnenhöhle (nur der Raum hat Spinnweben)
                        const bool inside = inHall;
                        if (!inside) continue;
                        uint8_t& below = at(wx, y - 1, wz);
                        uint8_t& above = at(wx, y + 1, wz);
                        if (f.kind == cavefeat::MUSHROOM) {
                            if (solid(below) && below != BEDROCK) {  // Boden: violettes Gras auf Erde, darauf hohes Gras und Leuchtpilze
                                below = VIOLET_GRASS_B;
                                uint8_t& b2 = at(wx, y - 2, wz);
                                if (solid(b2) && b2 != BEDROCK) b2 = DIRT;
                                const float r = rnd(wx, y, wz, 0x11u);
                                if (r < 0.07f) b = MUSHROOM_B;
                                else if (r < 0.24f) b = WILD_GRASS;
                            } else if (solid(above) && above != BEDROCK && rnd(wx, y, wz, 0x12u) < 0.07f) {  // Ranken an der Decke
                                const int len = 1 + int(rnd(wx, y, wz, 0x13u) * 3.f);
                                for (int k = 0; k < len && at(wx, y - k, wz) == AIR; ++k) at(wx, y - k, wz) = VIOLET_VINE_B;
                            }
                        } else {
                            const float r = rnd(wx, y, wz, 0x21u);
                            int sides = 0;
                            for (const auto& d : {std::array<int, 2>{1, 0}, std::array<int, 2>{-1, 0}, std::array<int, 2>{0, 1}, std::array<int, 2>{0, -1}}) if (solid(at(wx + d[0], y, wz + d[1]))) ++sides;
                            const bool floorC = solid(below), ceilC = solid(above);
                            if ((ceilC && r < 0.12f) || (sides >= 1 && r < 0.05f) || (floorC && r < 0.045f) || (sides >= 2 && r < 0.12f)) b = COBWEB_B;
                        }
                    }
                }
            if (f.kind == cavefeat::SPIDER) {  // Nest: Spinnweben am Rand (ab 1.77 ohne Eiersäcke)
                const int top = f.floorY + 2;
                for (int dx = -3; dx <= 3; ++dx)
                    for (int dz = -3; dz <= 3; ++dz) {
                        const int wx = f.nx + dx, wz = f.nz + dz;
                        if (!mine(wx, wz) || at(wx, top, wz) != AIR) continue;
                        const bool edge = std::max(std::abs(dx), std::abs(dz)) == 3, corner = std::abs(dx) == 3 && std::abs(dz) == 3;
                        if (corner || (edge && (dx + dz) % 3 == 0)) at(wx, top, wz) = COBWEB_B;
                    }
            }
            if (f.kind == cavefeat::MUSHROOM)  // Großpilze: heller Stiel, gewölbter violetter Hut
                for (int i = 0; i < f.nm; ++i) {
                    const int g = cavefeat::floorAt(f, f.mx[i], f.mz[i]);
                    if (cavefeat::inWater(f, f.mx[i], f.mz[i])) continue;
                    const int top = g + f.mh[i];
                    if (mine(f.mx[i], f.mz[i])) {
                        if (!solid(at(f.mx[i], g - 1, f.mz[i]))) at(f.mx[i], g - 1, f.mz[i]) = DIRT;
                        for (int y = g; y < top; ++y) { uint8_t& b = at(f.mx[i], y, f.mz[i]); if (b == AIR || isCrossPlant(b)) b = MUSH_STEM_B; }
                    }
                    // Hut in Stufen wie in der Vorlage: unten eine breite, flache Platte, darüber schmaler werdende Lagen, oben ein paar Buckel
                    const int r = f.mr[i];
                    for (int layer = 0; layer <= r - 1; ++layer) {
                        const int rr = layer == 0 ? r : r - layer, y = top + layer;
                        for (int dx = -rr; dx <= rr; ++dx)
                            for (int dz = -rr; dz <= rr; ++dz) {
                                if (dx * dx + dz * dz > rr * rr + rr) continue;
                                if (layer == r - 1 && layer > 0 && (cavefeat::hash(f.seed, uint32_t(i), uint32_t(dx + 9), uint32_t(dz + 9)) % 3u) == 0u) continue;  // Buckel oben
                                const int wx = f.mx[i] + dx, wz = f.mz[i] + dz;
                                if (!mine(wx, wz)) continue;
                                uint8_t& b = at(wx, y, wz);
                                if (b == AIR || isCrossPlant(b)) b = MUSH_CAP_B;
                            }
                    }
                }
        });
    }
    // ---------- Flüsse (ab 1.33) ----------
    // Ein eigenes Rauschen bildet ein Netz aus Linien (dort, wo es durch 0 geht). Entlang dieser Linien wird ein Flussbett bis
    // unter den Meeresspiegel gegraben (2-4 Blöcke tief) und mit Wasser gefüllt; zu beiden Seiten steigt das Ufer zum Gelände an
    // (in Bergen entstehen so Schluchten, ab 2.36 breite Täler, siehe valleyTop). Die Flüsse münden ins Meer, weil ihr Wasserspiegel der Meeresspiegel ist.
    // Im Aschebiom und an seinem Rand laufen sie aus.
    static constexpr double RIVER_SCALE = 0.0055, RIVER_BED = 0.046, RIVER_BANK = 0.130, RIVER_WARP = 45.0, RIVER_WARP_SCALE = 0.008;  // bis 1.41: Bett 0,040, Ufer 0,120, Verzerrung 30
    static constexpr double RIVER_WARP2 = 14.0, RIVER_WARP_SCALE2 = 0.015;                     // ab 1.42: feinere Schlingen
    // ab 1.64 (Geländestand 2): doppelt so breit (Bett und Tal), stärker gewunden
    static constexpr double RIVER_BED_B = 0.092, RIVER_BANK_B = 0.215, RIVER_WARP_B = 75.0, RIVER_WARP2_B = 42.0;
    static constexpr double RIVER_WARP3 = 16.0, RIVER_WARP_SCALE3 = 0.035;
    double rivBed() const { return terrain_ >= 2 ? RIVER_BED_B : RIVER_BED; }
    double rivBank() const { return terrain_ >= 2 ? RIVER_BANK_B : RIVER_BANK; }
    float riverStrength(double v, double /*früher Asche-Rauschen*/) const {
        const double r = std::fabs(v);
        const double BED = rivBed(), BANK = rivBank();
        if (r >= BANK) return 0.f;
        double s = r <= BED ? 1.0 : 1.0 - (r - BED) / (BANK - BED);
        // ab 1.89 ohne Ascheöde: Flüsse überall (vorher versiegten sie in der Asche)
        return float(s);
    }
    // Das Fluss-Rauschen ist sehr glatt: es wird nur auf einem 4er-Raster (an Weltkoordinaten ausgerichtet, also nahtlos über
    // Chunk-Grenzen) berechnet und dazwischen linear verbunden (ab 1.36, Leistung: 25 statt 256 Auswertungen je Chunk).
    double riverPoint(int x, int z) const {
        thread_local std::vector<double> wa, wb, one;  // ab 1.65: Puffer je Thread wiederverwenden
        rivWA_.gen(wa, double(x), double(z), 1, 1, RIVER_WARP_SCALE, RIVER_WARP_SCALE, 0.5);
        rivWB_.gen(wb, double(x) + 913.0, double(z) - 577.0, 1, 1, RIVER_WARP_SCALE, RIVER_WARP_SCALE, 0.5);
        // ab 1.42 schnörkeliger: stärkere großräumige Verzerrung und eine zweite, feinere Verzerrung für enge Schlingen
        thread_local std::vector<double> fa, fb;
        rivWA_.gen(fa, double(x) - 4211.0, double(z) + 1733.0, 1, 1, RIVER_WARP_SCALE2, RIVER_WARP_SCALE2, 0.5);
        rivWB_.gen(fb, double(x) + 2687.0, double(z) - 3119.0, 1, 1, RIVER_WARP_SCALE2, RIVER_WARP_SCALE2, 0.5);
        double wx = RIVER_WARP * wa[0] + RIVER_WARP2 * fa[0], wz = RIVER_WARP * wb[0] + RIVER_WARP2 * fb[0];
        if (terrain_ >= 2) {  // ab 1.64: stärker verzerrt (größere Bögen) und eine dritte, feine Verzerrung für enge Schlingen
            thread_local std::vector<double> ga, gb;
            rivWA_.gen(ga, double(x) + 7331.0, double(z) - 2213.0, 1, 1, RIVER_WARP_SCALE3, RIVER_WARP_SCALE3, 0.5);
            rivWB_.gen(gb, double(x) - 5519.0, double(z) + 6151.0, 1, 1, RIVER_WARP_SCALE3, RIVER_WARP_SCALE3, 0.5);
            wx = RIVER_WARP_B * wa[0] + RIVER_WARP2_B * fa[0] + RIVER_WARP3 * ga[0];
            wz = RIVER_WARP_B * wb[0] + RIVER_WARP2_B * fb[0] + RIVER_WARP3 * gb[0];
        }
        riv_.gen(one, double(x) + wx, double(z) + wz, 1, 1, RIVER_SCALE, RIVER_SCALE, 0.5);
        return one[0];
    }
    // ab 2.36 (Geländestand 11): Rasterpunkte des Fluss-Rauschens je Chunk (4 x 4) behalten, die Täler brauchen sie im weiten Umkreis
    struct RivPts { float v[16]; };
    mutable std::unordered_map<int64_t, RivPts> rivCache_;
    const RivPts& rivPts(int cx, int cz) const {
        auto it = rivCache_.find(key(cx, cz));
        if (it != rivCache_.end()) return it->second;
        if (rivCache_.size() > 6000)
            for (auto i = rivCache_.begin(); i != rivCache_.end();) {
                const int ex = int(i->first >> 32), ez = int(uint32_t(i->first & 0xffffffffu));
                if (std::abs(ex - cx) > 16 || std::abs(ez - cz) > 16) i = rivCache_.erase(i); else ++i;
            }
        RivPts p;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) p.v[i * 4 + j] = float(riverPoint(cx * 16 + i * 4, cz * 16 + j * 4));
        return rivCache_.emplace(key(cx, cz), p).first->second;
    }
    // Abstand jeder Spalte des Chunks zum nächsten Flussbett in Blöcken (VALLEY_R = weiter weg)
    static constexpr int VALLEY_CH = 4;             // so viele Chunks weit wird nach Flüssen gesucht
    static constexpr float VALLEY_R = 62.f;         // so weit reicht ein Tal
    bool riverDist(int cx, int cz, float* out) const {
        constexpr int N = (2 * VALLEY_CH + 1) * 4;
        thread_local std::vector<float> v, px;
        v.assign(size_t(N) * N, 0.f); px.clear();
        for (int a = -VALLEY_CH; a <= VALLEY_CH; ++a)
            for (int b = -VALLEY_CH; b <= VALLEY_CH; ++b) {
                const RivPts& p = rivPts(cx + a, cz + b);
                for (int i = 0; i < 4; ++i)
                    for (int j = 0; j < 4; ++j) v[size_t((a + VALLEY_CH) * 4 + i) * N + size_t((b + VALLEY_CH) * 4 + j)] = float(std::fabs(p.v[i * 4 + j]) - rivBed());
            }
        // Uferpunkte: wo das Rauschen zwischen zwei Rasterpunkten die Grenze des Betts überschreitet
        const float o = -float(VALLEY_CH * 16);
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j) {
                const float a = v[size_t(i) * N + j];
                for (int d = 0; d < 2; ++d) {
                    if ((d ? j : i) + 1 >= N) continue;
                    const float b = d ? v[size_t(i) * N + j + 1] : v[size_t(i + 1) * N + j];
                    if ((a <= 0.f) == (b <= 0.f)) continue;
                    const float t = a / (a - b);
                    px.push_back(o + 4.f * (float(i) + (d ? 0.f : t))); px.push_back(o + 4.f * (float(j) + (d ? t : 0.f)));
                }
            }
        if (px.empty()) return false;
        bool any = false;
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z) {
                float best = VALLEY_R * VALLEY_R;
                for (size_t k = 0; k < px.size(); k += 2) {
                    const float dx = px[k] - float(x), dz = px[k + 1] - float(z);
                    best = std::min(best, dx * dx + dz * dz);
                }
                out[x * 16 + z] = std::sqrt(best);
                any |= best < VALLEY_R * VALLEY_R;
            }
        return any;
    }
    // glattes Rauschen 0..1 mit etwa 24 Blöcken Wellenlänge: mal steigt das Ufer etwas früher, mal später an
    static float valleyNoise(int wx, int wz) {
        auto h = [](int x, int z) {
            uint32_t v = uint32_t(x) * 374761393u + uint32_t(z) * 668265263u + 77u * 2246822519u;
            v = (v ^ (v >> 13)) * 1274126177u;
            return float((v ^ (v >> 16)) & 0xFFFFFF) / float(0x1000000);
        };
        const float x = float(wx) / 24.f, z = float(wz) / 24.f;
        const int xi = int(std::floor(x)), zi = int(std::floor(z));
        float tx = x - float(xi), tz = z - float(zi);
        tx = tx * tx * (3.f - 2.f * tx); tz = tz * tz * (3.f - 2.f * tz);
        const float a = h(xi, zi), b = h(xi + 1, zi), c = h(xi, zi + 1), d = h(xi + 1, zi + 1);
        return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * tz;
    }
    // Höhe des Geländes im Abstand d vom Flussbett: am Wasser flach, dann immer steiler (aber nie als Wand), was darüber liegt, wird
    // zum Fluss hin zusammengedrückt statt abgeschnitten; am Rand des Tals bleibt der Berg, wie er ist
    static int valleyTop(int top, float d, float n) {
        const float w = d * (0.80f + 0.45f * n), base = float(SEA_Y) - 0.4f + 0.33f * w + 0.008f * w * w;
        if (float(top) <= base) return top;
        float k = std::min(1.f, d / VALLEY_R);
        k = k * k * (3.f - 2.f * k);
        return int(std::lround(base + (float(top) - base) * k));
    }
    void riverNoise(int x0, int z0, int xs, int zs, std::vector<double>& out) const {
        constexpr int G = 4;
        auto fl = [](int a) { return a >= 0 ? a / G : -((-a + G - 1) / G); };
        const int gx0 = fl(x0), gz0 = fl(z0), gx1 = fl(x0 + xs - 1) + 1, gz1 = fl(z0 + zs - 1) + 1;
        const int nx = gx1 - gx0 + 1, nz = gz1 - gz0 + 1;
        std::vector<double> grid(size_t(nx) * nz);
        for (int i = 0; i < nx; ++i)
            for (int j = 0; j < nz; ++j) grid[size_t(i) * nz + j] = riverPoint((gx0 + i) * G, (gz0 + j) * G);
        out.assign(size_t(xs) * zs, 0.0);
        for (int i = 0; i < xs; ++i)
            for (int j = 0; j < zs; ++j) {
                const int x = x0 + i, z = z0 + j, gi = fl(x) - gx0, gj = fl(z) - gz0;
                const double fx = double(x - fl(x) * G) / G, fz = double(z - fl(z) * G) / G;
                const double a = grid[size_t(gi) * nz + gj], b = grid[size_t(gi + 1) * nz + gj];
                const double c = grid[size_t(gi) * nz + gj + 1], d = grid[size_t(gi + 1) * nz + gj + 1];
                out[size_t(i) * zs + j] = (a * (1 - fx) + b * fx) * (1 - fz) + (c * (1 - fx) + d * fx) * fz;
            }
    }
private:
    void carveRivers(int cx, int cz, uint8_t* a, const double* ashV) {
        std::vector<double> rv;
        riverNoise(cx * 16, cz * 16, 16, 16, rv);
        // ab 2.36 (Geländestand 11): Täler mit echtem Abstand zum Flussbett statt mit dem Wert des Rauschens. Vorher stieg der Berg
        // auf den letzten Blöcken neben dem Fluss auf seine ganze Höhe an, es standen glatte, fast senkrechte Wände am Wasser.
        float dist[256];
        const bool valley = terrain_ >= 11 && riverDist(cx, cz, dist);
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z) {
                const int i = x * 16 + z;
                const float s = riverStrength(rv[i], ashV[i]);
                const bool slope = valley && std::fabs(rv[i]) > rivBed();
                if (slope ? dist[i] >= VALLEY_R : (s <= 0.f || (terrain_ >= 11 && std::fabs(rv[i]) > rivBed()))) continue;
                uint8_t* col = &a[i * H];
                int top = H - 1;
                while (top > 0 && col[top] != STONE) --top;  // oberster fester Block (das Gelände ist hier noch nur Stein/Wasser/Luft)
                if (top <= SEA_Y - 6) continue;               // schon tiefes Wasser
                // Profil: im Bett 3-6 Blöcke unter dem Meeresspiegel (bis 1.54: 2-4), am Ufer knapp darüber, dann zum Gelände hinauf
                const double r = std::fabs(rv[i]);
                int newTop;
                const double BED = rivBed(), BANK = rivBank();
                if (slope) {
                    if (top < SEA_Y) continue;
                    newTop = valleyTop(top, dist[i], valleyNoise(cx * 16 + x, cz * 16 + z));
                    for (int y = newTop + 1; y <= top; ++y) col[y] = y <= SEA_Y ? uint8_t(WATER) : uint8_t(AIR);
                    continue;
                }
                if (r <= BED) newTop = SEA_Y - 3 - int(std::lround(3.0 * (1.0 - r / BED)));
                else {
                    const double t = (r - BED) / (BANK - BED);         // 0 am Bett .. 1 am Rand des Tals
                    const double bank = SEA_Y - 1 + t * t * double(std::max(0, top - (SEA_Y - 1)));  // flach am Wasser, steiler zum Hang
                    newTop = int(std::lround(bank));
                }
                // im Aschebiom-Rand flacher auslaufen lassen
                newTop = int(std::lround(double(top) + (double(newTop) - double(top)) * s));
                if (newTop >= top) continue;
                for (int y = newTop + 1; y <= top; ++y) col[y] = y <= SEA_Y ? uint8_t(WATER) : uint8_t(AIR);
            }
    }

    // ---------- Erze, Bäume, Kakteen, Schnee (Arbeitspuffer w, Seite W) ----------
    struct Buf {
        uint8_t* w; int W; int ox, oz;
        uint8_t get(int x, int y, int z) const {
            int lx = x - ox, lz = z - oz;
            if (lx < 0 || lz < 0 || lx >= W || lz >= W || y < 0 || y >= H) return AIR;
            return w[(size_t(lx) * W + lz) * H + y];
        }
        void set(int x, int y, int z, uint8_t b) {
            int lx = x - ox, lz = z - oz;
            if (lx < 0 || lz < 0 || lx >= W || lz >= W || y < 0 || y >= H) return;
            w[(size_t(lx) * W + lz) * H + y] = b;
        }
        int height(int x, int z) const {  // erste Zelle über dem obersten Block
            for (int y = H - 1; y >= 0; --y) if (get(x, y, z) != AIR) return y + 1;
            return 0;
        }
    };

    static bool opaqueBlock(uint8_t b) { return opaqueBlockB(b); }

    // Erzader. hiddenKeep < 1: Erz, das ringsum von Gestein umschlossen ist (keine Luft daneben), bleibt nur mit dieser
    // Wahrscheinlichkeit (fest aus der Position, ändert die Zufallsfolge nicht); Erz an Höhlenwänden bleibt immer.
    static bool exposedToAir(const Buf& w, int x, int y, int z) {  // Luft oder Lava daneben (Höhle)
        auto o = [&](int a, int b2, int c) { const uint8_t v = w.get(a, b2, c); return v == AIR || isLava(v); };
        return o(x + 1, y, z) || o(x - 1, y, z) || o(x, y + 1, z) || o(x, y - 1, z) || o(x, y, z + 1) || o(x, y, z - 1);
    }
    static float posRand(int x, int y, int z) {
        uint32_t h = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ uint32_t(z) * 83492791u;
        h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
        return float(h & 0xFFFFFF) / 16777216.f;
    }
    void mineVein(Buf& w, JRandom& r, int i, int j, int k, int n, uint8_t ore, float hiddenKeep = 1.f, float exposedKeep = 1.f) {
        float f = r.nextFloat() * 3.141593f;
        double d = double(float(i + 8) + (jsin(f) * float(n)) / 8.0f);
        double d1 = double(float(i + 8) - (jsin(f) * float(n)) / 8.0f);
        double d2 = double(float(k + 8) + (jcos(f) * float(n)) / 8.0f);
        double d3 = double(float(k + 8) - (jcos(f) * float(n)) / 8.0f);
        double d4 = double(j + r.nextInt(3) + 2);
        double d5 = double(j + r.nextInt(3) + 2);
        for (int l = 0; l <= n; ++l) {
            double d6 = d + ((d1 - d) * double(l)) / double(n);
            double d7 = d4 + ((d5 - d4) * double(l)) / double(n);
            double d8 = d2 + ((d3 - d2) * double(l)) / double(n);
            double d9 = (r.nextDouble() * double(n)) / 16.0;
            double d10 = double(jsin((float(l) * 3.141593f) / float(n)) + 1.0f) * d9 + 1.0;
            double d11 = d10;
            int i1 = floorD(d6 - d10 / 2.0), j1 = floorD(d7 - d11 / 2.0), k1 = floorD(d8 - d10 / 2.0);
            int l1 = floorD(d6 + d10 / 2.0), i2 = floorD(d7 + d11 / 2.0), j2 = floorD(d8 + d10 / 2.0);
            for (int k2 = i1; k2 <= l1; ++k2) {
                double d12 = ((double(k2) + 0.5) - d6) / (d10 / 2.0);
                if (d12 * d12 >= 1.0) continue;
                for (int l2 = j1; l2 <= i2; ++l2) {
                    double d13 = ((double(l2) + 0.5) - d7) / (d11 / 2.0);
                    if (d12 * d12 + d13 * d13 >= 1.0) continue;
                    for (int i3 = k1; i3 <= j2; ++i3) {
                        double d14 = ((double(i3) + 0.5) - d8) / (d10 / 2.0);
                        if (d12 * d12 + d13 * d13 + d14 * d14 < 1.0 && w.get(k2, l2, i3) == STONE) {
                            if (hiddenKeep < 1.f || exposedKeep < 1.f) {
                                const float keep = exposedToAir(w, k2, l2, i3) ? exposedKeep : hiddenKeep;
                                if (keep < 1.f && posRand(k2, l2, i3) >= keep) continue;
                            }
                            w.set(k2, l2, i3, ore);
                        }
                    }
                }
            }
        }
    }

    // Eiche bzw. Birke (gleicher Ablauf, anderer Höhenbereich); der Ablauf steht in treeOakT
    bool treeOak(Buf& w, JRandom& r, int i, int j, int k, int minH) {
#ifdef WORLDGEN_STATS
        ++stAttempts;
        { uint8_t bb = w.get(i, j - 1, k); if (bb == WATER) ++stWater; else if (bb != GRASS && bb != DIRT) ++stNoGround; }
#endif
        return treeOakT(w, r, i, j, k, minH);
    }

    // Große Eiche: hoher Stamm, Krone aus Scheiben
    template <class B>
    bool treeBig(B& w, JRandom& r, int i, int j, int k) {
        int h = 9 + r.nextInt(5);
        if (j < 1 || j + h + 3 > H) return false;
        uint8_t below = w.get(i, j - 1, k);
        if (below != GRASS && below != DIRT) return false;
        for (int y = j; y < j + h + 2; ++y) {
            int rad = y < j + 3 ? 0 : 2;
            for (int x = i - rad; x <= i + rad; ++x)
                for (int z = k - rad; z <= k + rad; ++z) {
                    uint8_t t = w.get(x, y, z);
                    if (t != AIR && t != LEAVES) return false;
                }
        }
        w.set(i, j - 1, k, DIRT);
        static const int prof[] = {2, 3, 4, 4, 3, 2, 1};
        for (int s = 0; s < 7; ++s) {
            int y = j + h - 5 + s, rad = prof[s];
            for (int x = i - rad; x <= i + rad; ++x)
                for (int z = k - rad; z <= k + rad; ++z) {
                    int dx = x - i, dz = z - k;
                    if (dx * dx + dz * dz > rad * rad + 1) continue;
                    if (std::abs(dx) == rad && std::abs(dz) == rad && r.nextInt(2) == 0) continue;
                    if (!opaqueBlock(w.get(x, y, z))) w.set(x, y, z, LEAVES);
                }
        }
        for (int y = 0; y < h + 1; ++y) w.set(i, j + y, k, WOOD);
        return true;
    }

    // Nadelbaum
    bool treeSpruce(Buf& w, JRandom& r, int i, int j, int k) { return treeSpruceT(w, r, i, j, k); }

    void treeFor(Buf& w, JRandom& r, Biome bg, int x, int z) {
        int y = w.height(x, z);
        if (y > ISLAND_LOW) return;  // ab 1.60: auf Inseln wachsen nur ihre eigenen Goldbäume (islandTrees)
        switch (bg) {
            case RUBY_FOREST: {  // Rubinwald: dieselben Baumformen wie im Wald, aus Rubinholz und Rubinlaub
                RubyTreeBuf<Buf> rb{w};
                treeCrownT(rb, r, x, y, z);
                return;
            }
            case AZURE_FOREST: {  // Azurwald (ab 1.52): wie Wald und Rubinwald, aus Azurholz und Azurblättern
                AzureTreeBuf<Buf> ab{w};
                treeCrownT(ab, r, x, y, z);
                return;
            }
            case RUST_WOOD: {  // ab 1.89 Rosthain: wie der Wald, aus Rostholz und Rostlaub
                RustTreeBuf<Buf> rb{w};
                treeCrownT(rb, r, x, y, z);
                return;
            }
            case TAIGA:
            case TUNDRA: {  // Winterwald: Fichten, ab 1.49 aus Nadelholz
                SpruceTreeBuf<Buf> sb{w};
                treeSpruceT(sb, r, x, y, z);
                return;
            }
            default:  // ab 1.52 alle Laubbäume mit den 13 Kronenformen aus der Vorlage
                treeCrownT(w, r, x, y, z);
                return;
        }
    }

    // Kakteen gibt es ab 1.48 nicht mehr. Damit das restliche Gelände (das immer neu aus dem Seed entsteht) genau gleich bleibt,
    // läuft die alte Verteilung "im Kopf" weiter: gleiche Zufallszahlen, die gedachten Kakteen zählen nur für die eigenen Prüfungen.
    void cactus(Buf& w, JRandom& r, int i, int j, int k) {
        std::vector<std::array<int, 3>> ghost;
        auto get = [&](int x, int y, int z) -> uint8_t {
            for (const auto& g : ghost) if (g[0] == x && g[1] == y && g[2] == z) return CACTUS;
            return w.get(x, y, z);
        };
        for (int l = 0; l < 10; ++l) {
            int i1 = (i + r.nextInt(8)) - r.nextInt(8);
            int j1 = (j + r.nextInt(4)) - r.nextInt(4);
            int k1 = (k + r.nextInt(8)) - r.nextInt(8);
            if (get(i1, j1, k1) != AIR) continue;
            int l1 = 1 + r.nextInt(r.nextInt(3) + 1);
            for (int i2 = 0; i2 < l1; ++i2) {
                uint8_t below = get(i1, j1 + i2 - 1, k1);
                bool free = get(i1 - 1, j1 + i2, k1) == AIR && get(i1 + 1, j1 + i2, k1) == AIR &&
                            get(i1, j1 + i2, k1 - 1) == AIR && get(i1, j1 + i2, k1 + 1) == AIR;
                if ((below == SAND || below == CACTUS) && free) ghost.push_back({i1, j1 + i2, k1});
            }
        }
    }

    // ab 1.50: Gesteine als Blasen im Untergrund (ab 1.51 sieben Arten). Je Gebiet ROCK_BLOBS Blasen von jeder Art, jede mit 16-32 Blöcken
    // (rundlich, leicht unregelmäßig). Ersetzt wird nur Stein: Erze, Höhlen (Luft), Wasser und Lava bleiben, wie sie sind.
    static constexpr int ROCK_TYPES = 7, ROCK_BLOBS = 5;  // ab 1.51: 7 Gesteine je 5 Blasen (vorher 2 x 14): insgesamt etwas mehr als bisher
    void rockBlobs(Buf& w, int X, int Z) {
        const int k = X * 16, l = Z * 16;
        JRandom r(int64_t((uint64_t(int64_t(X)) * 0x9FB21C651E98DF25ULL + uint64_t(int64_t(Z)) * 0xC13FA9A902A6328FULL) ^ uint64_t(seed_) ^ 0x6E315ULL));
        static const uint8_t ROCKS[ROCK_TYPES] = {SERPENTINITE, GNEISS, FLUORITE, RHYOLITE, LIMONITE, RHODO_B /* ab 2.33; bis 1.81 weißer Marmor, danach frei */, BLUESCHIST};
        for (int n = 0; n < ROCK_TYPES * ROCK_BLOBS; ++n) {
            const uint8_t rock = ROCKS[n % ROCK_TYPES];  // reihum: alle gleich oft
            const int cx = k + 8 + r.nextInt(16), cz = l + 8 + r.nextInt(16);
            const int top = w.height(cx, cz) - 5;  // nicht bis an die Oberfläche
            if (top < 6) continue;
            const int cy = 2 + r.nextInt(top - 2);
            const int target = 16 + r.nextInt(17);  // 16..32 Blöcke
            const float r0 = std::cbrt(float(target) * 3.f / (4.f * 3.14159265f)) + 0.35f;
            const float rx = r0 * (0.8f + 0.4f * r.nextFloat()), ry = r0 * (0.7f + 0.3f * r.nextFloat()), rz = r0 * (0.8f + 0.4f * r.nextFloat());
            int placed = 0;
            const int ex = int(std::ceil(rx)), ey = int(std::ceil(ry)), ez = int(std::ceil(rz));
            for (int dy = -ey; dy <= ey; ++dy)
                for (int dx = -ex; dx <= ex; ++dx)
                    for (int dz = -ez; dz <= ez; ++dz) {
                        const float q = (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) + (dz * dz) / (rz * rz);
                        if (q > 1.f) continue;
                        if (q > 0.6f && posRand(cx + dx, cy + dy, cz + dz) < 0.35f) continue;  // unregelmäßiger Rand
                        if (w.get(cx + dx, cy + dy, cz + dz) != STONE) continue;
                        w.set(cx + dx, cy + dy, cz + dz, rock);
                        ++placed;
                    }
#ifdef ROCK_HOOK
            ROCK_HOOK(placed, target);
#else
            (void)placed;
#endif
        }
    }

    // ab 1.48: Oasen in der Wüste. Etwa jedes 2 x 2 x OASIS_CHANCE-te Wüstengebiet bekommt einen kleinen, unregelmäßigen See (Radius 3-4,
    // innen 2 Blöcke tief), rundherum einen etwa 2 Blöcke breiten Grasring (darunter Erde) und 2-4 Palmen am Ufer.
    // Der Mittelpunkt liegt nahe der Gebietsmitte, damit die Oase samt Palmkronen in die Reichweite der Verteilung passt.
    static constexpr int OASIS_CHANCE = 2;
    static float ringRel(int R, float ring) { return (R + 0.5f + ring) / (R + 0.5f); }
    JRandom oasisRand(int X, int Z) const {
        return JRandom(int64_t((uint64_t(int64_t(X)) * 0x7F4A7C159E3779B9ULL + uint64_t(int64_t(Z)) * 0xD6E8FEB86659FD93ULL) ^ uint64_t(seed_) ^ 0x0A515ULL));
    }
    void oasis(Buf& w, int X, int Z) {
        const int k = X * 16, l = Z * 16;
        JRandom r = oasisRand(X, Z);
        // nie zwei Oasen direkt nebeneinander: nur Gebiete mit geraden Koordinaten kommen in Frage, davon jedes OASIS_CHANCE-te
        if ((X & 1) || (Z & 1)) return;
        if (r.nextInt(OASIS_CHANCE) != 0) return;
        const int cx = k + 14 + r.nextInt(5), cz = l + 14 + r.nextInt(5);
        const int R = 3 + r.nextInt(2);
        const float p1 = r.nextFloat() * 6.2831853f, p2 = r.nextFloat() * 6.2831853f, a1 = 0.06f + 0.10f * r.nextFloat(), a2 = 0.04f + 0.06f * r.nextFloat();
        const float RING = 2.f;
        auto surface = [&](int x, int z) { for (int y = H - 1; y > 0; --y) if (w.get(x, y, z) != AIR) return y; return 0; };
        // Abstand vom Mittelpunkt, umgerechnet auf ein unregelmäßiges Ufer (1.0 = Uferlinie bei Radius R + 0,5)
        auto rel = [&](int dx, int dz) {
            const float th = std::atan2(float(dz), float(dx));
            const float m = 1.f + a1 * std::sin(2.f * th + p1) + a2 * std::sin(3.f * th + p2);
            return std::sqrt(float(dx * dx + dz * dz)) / ((R + 0.5f) * m);
        };
        const float ringR = ringRel(R, RING);   // äußere Kante des Grasrings
        const float BLEND = 1.0f;  // Übergang hinter dem Grasring: Böschung im Verhältnis 1:1 (in Einheiten von R + 0,5)
        const int ext = int(std::ceil((R + 0.5f) * (ringRel(R, RING) + BLEND) * (1.f + a1 + a2)));
        const int s = surface(cx, cz);
        if (s < SEA_Y || s > H - 16 || (w.get(cx, s, cz) != SAND && w.get(cx, s, cz) != SANDSTONE)) return;
        for (int dx = -ext; dx <= ext; ++dx)  // nur auf halbwegs ebenem, trockenem Wüstengrund (Dünen werden eingeebnet)
            for (int dz = -ext; dz <= ext; ++dz) {
                if (rel(dx, dz) > ringR) continue;
                const int x = cx + dx, z = cz + dz, h = surface(x, z);
                if (h < s - 3 || h > s + 4) return;
                const uint8_t top = w.get(x, h, z);
                if (top != SAND && top != SANDSTONE) return;
                if (biomeAt(x, z) != DESERT) return;
            }
        for (int dx = -ext; dx <= ext; ++dx)
            for (int dz = -ext; dz <= ext; ++dz) {
                const float d = rel(dx, dz);
                if (d > ringR + BLEND) continue;
                const int x = cx + dx, z = cz + dz;
                if (d > ringR) {  // Böschung: Sand darüber abtragen bzw. darunter auffüllen, je weiter außen desto mehr Spielraum
                    const int slack = 1 + int((d - ringR) * (R + 0.5f));
                    for (int y = s + slack + 1; y <= s + 8; ++y) { const uint8_t b = w.get(x, y, z); if (b == SAND || b == SANDSTONE) w.set(x, y, z, AIR); }
                    const int h = surface(x, z), lo = s - slack;
                    if (h < lo && w.get(x, h, z) != WATER) for (int y = h + 1; y <= lo; ++y) w.set(x, y, z, SAND);
                    continue;
                }
                for (int y = s + 1; y <= s + 8; ++y) w.set(x, y, z, AIR);        // Dünen auf Seehöhe abtragen
                for (int y = surface(x, z) + 1; y <= s; ++y) w.set(x, y, z, SAND);  // Mulden auffüllen
                if (d < 1.f) {  // See: am Ufer 1 Block, innen 2 Blöcke tief
                    const bool edge = rel(dx + 1, dz) >= 1.f || rel(dx - 1, dz) >= 1.f || rel(dx, dz + 1) >= 1.f || rel(dx, dz - 1) >= 1.f;
                    const int depth = edge ? 1 : 2;
                    for (int y = s - depth + 1; y <= s; ++y) w.set(x, y, z, WATER);
                    if (w.get(x, s - depth, z) == AIR || w.get(x, s - depth, z) == WATER) w.set(x, s - depth, z, SAND);  // nicht in eine Höhle
                } else {        // Grasring mit Erde darunter
                    w.set(x, s, z, GRASS);
                    w.set(x, s - 1, z, DIRT);
                    w.set(x, s - 2, z, DIRT);
                }
            }
        // Palmen auf dem Grasring (mindestens 3 Blöcke Abstand zueinander)
        const int want = 2 + r.nextInt(3);
        std::vector<std::pair<int, int>> palms;
        for (int tries = 0; tries < 24 && int(palms.size()) < want; ++tries) {
            const float ang = r.nextFloat() * 6.2831853f, rr = (R + 0.5f) + 0.6f + r.nextFloat() * (RING - 0.6f);
            const int dx = int(std::lround(std::cos(ang) * rr * 1.05f)), dz = int(std::lround(std::sin(ang) * rr * 1.05f));
            const float d = rel(dx, dz);
            if (d < 1.f || d > ringR) continue;
            bool near = false;
            for (auto& p : palms) if (std::abs(p.first - dx) < 3 && std::abs(p.second - dz) < 3) near = true;
            if (near) continue;
            palms.push_back({dx, dz});
            palmTree(w, cx + dx, s + 1, cz + dz, 4 + r.nextInt(3));
        }
    }
    static void palmTree(Buf& w, int x, int y0, int z, int height) { palmTreeT(w, x, y0, z, height); }

    // ab 1.49: Steinkreise in der Savanne (etwa so selten wie die Oasen: nur Gebiete mit ungeraden Koordinaten auf ebenem Grund).
    // Ein Ring (Radius 5-6) aus Steinpfeilern: 2-3 Tore aus zwei Pfeilern mit Deckstein an den vier Himmelsrichtungen,
    // dazwischen einzelne, teils abgebrochene Pfeiler und ein paar umgefallene Steine. Stein und Bruchstein gemischt.
    void stoneCircle(Buf& w, int X, int Z) {
        if (!(X & 1) || !(Z & 1)) return;
        const int k = X * 16, l = Z * 16;
        JRandom r(int64_t((uint64_t(int64_t(X)) * 0xA0761D6478BD642FULL + uint64_t(int64_t(Z)) * 0xE7037ED1A0B428DBULL) ^ uint64_t(seed_) ^ 0x5701EULL));
        const int cx = k + 14 + r.nextInt(5), cz = l + 14 + r.nextInt(5);  // jedes passende Gebiet versucht es (ebener Grund ist selten)
        const int R = 5 + r.nextInt(2);
        auto surface = [&](int x, int z) {  // oberster Boden (Bäume, Laub und Pflanzen zählen nicht)
            for (int y = H - 1; y > 0; --y) { const uint8_t b = w.get(x, y, z); if (b != AIR && !isLeaves(b) && !isLog(b) && !isCrossPlant(b)) return y; }
            return 0;
        };
        const int s = surface(cx, cz);
        if (s < SEA_Y || s > H - 12 || s >= ISLAND_LOW) return;
        for (int dx = -R - 2; dx <= R + 2; ++dx)  // ebene Savanne ohne Wasser
            for (int dz = -R - 2; dz <= R + 2; ++dz) {
                if (dx * dx + dz * dz > (R + 2) * (R + 2)) continue;
                const int x = cx + dx, z = cz + dz, h = surface(x, z);
                const uint8_t top = w.get(x, h, z);
                if (h < s - 3 || h > s + 3 || (top != GRASS && top != DIRT && top != SAND && top != GRAVEL)) return;
                if (biomeAt(x, z) != SAVANNA) return;
            }
#ifdef STONE_CIRCLE_HOOK
        STONE_CIRCLE_HOOK(cx, s, cz);
#endif
        auto stone = [&]() { return r.nextInt(5) < 3 ? uint8_t(STONE) : uint8_t(COBBLE); };
        // Pfeiler: steckt einen Block tief im Boden; false, wenn dort schon etwas steht (z.B. ein Baum)
        auto pillar = [&](int x, int z, int height) {
            const int g = surface(x, z);
            for (int y = g + 1; y <= g + height; ++y) if (w.get(x, y, z) != AIR) return -1;
            w.set(x, g, z, stone());
            for (int y = g + 1; y <= g + height; ++y) w.set(x, y, z, stone());
            return g + height;  // oberster Block
        };
        // Tore an den Himmelsrichtungen: zwei Pfeiler im Abstand 2 quer zur Richtung, oben ein Deckstein über drei Blöcke
        static const int D4[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
        const int gates = 2 + r.nextInt(2), first = r.nextInt(4);
        bool isGate[4] = {false, false, false, false};
        for (int g = 0; g < gates; ++g) isGate[(first + g) % 4] = true;
        for (int d = 0; d < 4; ++d) {
            if (!isGate[d]) continue;
            const int px = cx + D4[d][0] * R, pz = cz + D4[d][1] * R, tx = -D4[d][1], tz = D4[d][0];  // Mitte und Querrichtung
            const int ga = surface(px - tx, pz - tz), gb = surface(px + tx, pz + tz);
            const int topY = std::max(ga, gb) + 3 + r.nextInt(2);
            const int a = pillar(px - tx, pz - tz, topY - ga), b = pillar(px + tx, pz + tz, topY - gb);
            if (a < 0 || b < 0) continue;
            if (r.nextInt(4) == 0) continue;  // manches Tor hat seinen Deckstein verloren
            for (int q = -1; q <= 1; ++q)
                if (w.get(px + q * tx, topY + 1, pz + q * tz) == AIR) w.set(px + q * tx, topY + 1, pz + q * tz, stone());
        }
        // einzelne Pfeiler zwischen den Toren (die Plätze an den Himmelsrichtungen bleiben den Toren)
        const int n = 8 + r.nextInt(4);
        for (int i = 0; i < n; ++i) {
            const float ang = (i + 0.5f) * 6.2831853f / n + (r.nextFloat() - 0.5f) * 0.25f;
            const int x = cx + int(std::lround(std::cos(ang) * R)), z = cz + int(std::lround(std::sin(ang) * R));
            bool nearGate = false;
            for (int d = 0; d < 4; ++d)
                if (std::abs(x - (cx + D4[d][0] * R)) + std::abs(z - (cz + D4[d][1] * R)) <= 2) nearGate = true;
            if (nearGate) continue;
            const int roll = r.nextInt(10);
            const int height = roll < 3 ? 1 + r.nextInt(2) : 2 + r.nextInt(3);  // manche sind abgebrochen
            pillar(x, z, height);
            if (r.nextInt(3) == 0) {  // breiter Pfeiler: ein zweiter Block daneben, etwas niedriger
                const int ox = std::abs(std::cos(ang)) > std::abs(std::sin(ang)) ? 0 : 1, oz = 1 - ox;
                pillar(x + ox, z + oz, std::max(1, height - 1));
            }
        }
        // umgefallene Steine: 2-3 Blöcke lang auf dem Boden, im oder knapp außerhalb des Rings
        const int fallen = 1 + r.nextInt(3);
        for (int i = 0; i < fallen; ++i) {
            const float ang = r.nextFloat() * 6.2831853f, rr = R - 2 + r.nextFloat() * 4.f;
            const int x = cx + int(std::lround(std::cos(ang) * rr)), z = cz + int(std::lround(std::sin(ang) * rr));
            const int len = 2 + r.nextInt(2), ox = r.nextInt(2), oz = 1 - ox;
            for (int q = 0; q < len; ++q) {
                const int fx = x + q * ox, fz = z + q * oz, g = surface(fx, fz);
                if (w.get(fx, g + 1, fz) == AIR) w.set(fx, g + 1, fz, stone());
            }
        }
    }

    // Aschebiom: kleine, flache Lavaseen und verbrannte Büsche (eigener Zufallsgenerator je Gebiet)
    // ab 1.89 ohne Ascheöde: keine Lavaseen, kahlen Stämme und verbrannten Büsche mehr an der Oberfläche

    // Tiefes Erz (y 0..16) je Biom, ab 1.41 überall gleich häufig: Diamant unter Wald und Savanne (ab 1.90 auch unter dem Ozean), Frostium unter Schnee,
    // Glasit unter der Wüste, Feueropal unter der Asche, ab 1.42 Rubin unter dem Rubinwald.
    static uint8_t deepOre(Biome b) {
        switch (b) {
            case FOREST: case SAVANNA: return DIAMOND_ORE;
            case OCEAN: return DIAMOND_ORE;  // ab 1.90 auch unter dem Ozean
            case TUNDRA: return FROSTIUM_ORE;
            case DESERT: return GLASIT_ORE;
            case RUST_WOOD: return FIRE_OPAL_ORE;  // ab 1.89 Feueropal unter dem Rosthain (bis 1.88 Obsidianit unter der Ascheöde)
            case RUBY_FOREST: return RUBY_ORE;  // ab 1.42 so häufig wie die anderen
            case AZURE_FOREST: return AZURITE_ORE;  // ab 1.52 Azurit, so häufig wie die anderen Edelsteine
            default: return AIR;
        }
    }
    // ab 1.71: kleine Lichtungen im Wald. Die Welt ist in Zellen von 24 x 24 Blöcken geteilt; in etwa jeder dritten liegt eine runde
    // Lichtung (Halbmesser 3,5 bis 5 Blöcke), in der keine Bäume wachsen: im dichten Wald fehlen dort etwa zwei bis vier Bäume.
    // Nur aus Seed und Lage, daher über Chunk-Grenzen gleich.
    bool inClearing(int x, int z) const {
        constexpr int CELL = 24;
        const int gx = x >= 0 ? x / CELL : -((-x + CELL - 1) / CELL), gz = z >= 0 ? z / CELL : -((-z + CELL - 1) / CELL);
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                const uint32_t h = poolHash(seed_, gx + dx, gz + dz, 0x9b05688cu);
                if (h % 3u != 0u) continue;
                const float cx = float((gx + dx) * CELL) + 5.f + float((h >> 4) % 14u), cz = float((gz + dz) * CELL) + 5.f + float((h >> 10) % 14u);
                const float r = 3.5f + 1.5f * float((h >> 16) & 255u) / 255.f;
                const float ddx = float(x) + 0.5f - cx, ddz = float(z) + 0.5f - cz;
                if (ddx * ddx + ddz * ddz < r * r) return true;
            }
        return false;
    }
    void populate(std::vector<uint8_t>& wbuf, int W, int ox, int oz, int X, int Z) {
        Buf w{wbuf.data(), W, ox, oz};
        const int k = X * 16, l = Z * 16;
        Biome bg = biomeAt(k + 16, l + 16);
        JRandom rand(seed_);
        int64_t l1 = (rand.nextLong() / 2) * 2 + 1;
        int64_t l2 = (rand.nextLong() / 2) * 2 + 1;
        rand.setSeed(int64_t((uint64_t(int64_t(X)) * uint64_t(l1) + uint64_t(int64_t(Z)) * uint64_t(l2)) ^ uint64_t(seed_)));
        // Erze (ab 1.34): eingeschlossenes Erz bleibt nur zur Hälfte, dafür gibt es zusätzliche Adern direkt an Höhlenwänden.
        // So findet man in Höhlen mehr Erz, hinter massivem Stein weniger.
        // ab 1.38: an Höhlenwänden nur noch halb so viel Erz wie in 1.34-1.37, insgesamt aber gleich viel
        // (eingeschlossenes Erz wieder häufiger, Wand-Adern halbiert, normale Adern an Wänden ausgedünnt)
// ab 1.42 (die Zielwerte je Chunk): Kohle 168, Eisen 92, Gold 10; tiefes Erz 5 je Chunk im eigenen Biom.
// Eingeschlossenes Erz bleibt ganz, an Höhlenwänden nur die Hälfte (wie seit 1.38); dafür mehr Adern als früher.
#ifndef ORE_HK
#define ORE_HK 1.0f
#define ORE_EK 0.5f
#define ORE_NC 21
#define ORE_NI 21
#define ORE_NG_EXTRA 0.2f  // Gold: 2 Adern, mit dieser Wahrscheinlichkeit eine dritte
#define ORE_DEEP_P 0.27f
#endif
        constexpr float HIDDEN_KEEP = ORE_HK, EXPOSED_KEEP = ORE_EK;
        constexpr float RARE_EXPOSED_KEEP = 0.25f;  // ab 1.39: Diamant und Edelsteine an Höhlenwänden nur noch zu einem Viertel
        auto vein = [&](int count, int size, int ymax, uint8_t ore) {
            for (int n = 0; n < count; ++n) {
                int x = k + rand.nextInt(16);
                int y = rand.nextInt(ymax);
                int z = l + rand.nextInt(16);
                if (ore == DIAMOND_ORE) {  // ab 1.41: Diamant unter Wald/Savanne, ebenso häufig Frostium/Glasit/Feueropal in ihren Biomen
                    const uint8_t deep = deepOre(biomeAt(x + 8, z + 8));
                    if (deep == AIR) { mineVein(w, rand, x, y, z, size, ore, 0.f, 0.f); continue; }  // setzt nichts, gleiche Zufallszahlen
                    mineVein(w, rand, x, y, z, size, deep, HIDDEN_KEEP, RARE_EXPOSED_KEEP);
                    continue;
                }
                mineVein(w, rand, x, y, z, size, ore, HIDDEN_KEEP, ore == DIAMOND_ORE ? RARE_EXPOSED_KEEP : EXPOSED_KEEP);
            }
        };
        vein(ORE_NC, 16, 128, COAL_ORE);
        vein(ORE_NI, 8, 64, IRON_ORE);
        vein(2 + (rand.nextFloat() < ORE_NG_EXTRA ? 1 : 0), 8, 32, GOLD_ORE);
        vein(1, 7, 17, DIAMOND_ORE);  // y = 0..16
        JRandom wrand(int64_t((uint64_t(int64_t(X)) * 0x9E3779B97F4A7C15ULL + uint64_t(int64_t(Z)) * 0xC2B2AE3D27D4EB4FULL) ^ uint64_t(seed_) ^ 0x57A11ULL));
        // Adern an Höhlenwänden: in einer zufälligen Spalte von unten nach oben die erste Gesteinszelle mit Luft daneben suchen
        auto wallVein = [&](int count, int size, int ymin, int ymax, uint8_t ore, int biomeOnly) {
            for (int n = 0; n < count; ++n) {
                const int x = k + 8 + wrand.nextInt(16), z = l + 8 + wrand.nextInt(16);
                const int y0 = ymin + wrand.nextInt(std::max(1, ymax - ymin));
                const int surf = w.height(x, z) - 6;  // nur unter der Oberfläche (keine Erze an Berghängen)
                for (int y = y0; y < std::min(ymax, surf) && y < y0 + 24; ++y) {
                    if (w.get(x, y, z) != STONE || !exposedToAir(w, x, y, z)) continue;
                    if (biomeOnly >= 0 && int(biomeAt(x, z)) != biomeOnly) break;
                    mineVein(w, wrand, x - 8, y - 3, z - 8, size, ore);
                    break;
                }
            }
        };
        // ab 1.42 keine zusätzlichen Kohle-, Eisen- und Goldadern an Höhlenwänden mehr (die Menge kommt aus den normalen Adern)
        if (wrand.nextInt(4) == 0) {  // ab 1.39 jeder 4. Chunk (1.38: jeder 2.); ab 1.41 je Biom sein tiefes Erz
            const Biome ob = biomeAt(k + 16, l + 16);
            const uint8_t deep = deepOre(ob);
            if (deep != AIR) wallVein(1, 5, 0, 17, deep, deep == DIAMOND_ORE ? -1 : int(ob));
        }
        {   // Feueropal und Glasit: eigener Zufallsgenerator, damit die übrige Zufallsfolge unverändert bleibt.
            // Je Chunk mit 1/2 Wahrscheinlichkeit eine kleine Ader (bis 4 Blöcke) auf y = 0..16, aber nur unter dem passenden Biom:
            // Feueropal nur unter dem Rosthain, Glasit nur unter der Wüste (ab 1.90 Diamant auch unter dem Ozean).
            JRandom orand(int64_t((uint64_t(int64_t(X)) * 341873128712ULL + uint64_t(int64_t(Z)) * 132897987541ULL) ^ uint64_t(seed_) ^ 0x0B5D1A41ULL));
            if (orand.nextFloat() < ORE_DEEP_P) {  // tiefes Erz: eine weitere Ader (Diamant bzw. Frostium/Glasit/Feueropal/Rubin)
                int x = k + orand.nextInt(16), y = orand.nextInt(17), z = l + orand.nextInt(16);
                const uint8_t deep = deepOre(biomeAt(x + 8, z + 8));
                if (deep != AIR) mineVein(w, orand, x, y, z, 7, deep, 1.f, RARE_EXPOSED_KEEP);
            }
        }
        rockBlobs(w, X, Z);  // ab 1.50 Gesteine (eigener Zufallsgenerator)
        // Bäume: Dichte aus Rauschen und Biom
        double dn = 0.5;
        int i4 = int((n8_.point(double(k) * dn, double(l) * dn) / 8.0 + rand.nextDouble() * 4.0 + 4.0) / 3.0);
        int j4 = 0;
        if (rand.nextInt(10) == 0) ++j4;
        if (bg == FOREST || bg == RUBY_FOREST || bg == AZURE_FOREST || bg == RUST_WOOD) j4 += i4 + 5;  // Rubin-, Azurwald und Rosthain: so dicht wie der Wald
        if (bg == RAINFOREST) j4 += i4 + 5;
        if (bg == SEASONAL_FOREST) j4 += i4 + 2;
        if (bg == TAIGA) j4 += i4 + 5;
        if (bg == DESERT) j4 -= 20;
        if (bg == TUNDRA) j4 -= 20;
        if (bg == PLAINS) j4 -= 20;
        if (bg == TUNDRA) {  // Schneebiom (ab 1.32 mehr Tannen): überall lockere Tannengruppen, über Wald-Gegenden des Klimas dichter Tannenwald
            double tc, hc;
            climate(k + 16, l + 16, 1, 1, &tc, &hc, nullptr);
            const Biome under = biomeLookup(tc, hc);
            const bool woods = under == FOREST;  // feuchtes Klima: dichter Nadelwald
            j4 = std::max(j4, woods ? i4 + 7 : i4 + 3);
        }
        for (int j8 = 0; j8 < j4; ++j8) {
            int x = k + rand.nextInt(16) + 8;
            int z = l + rand.nextInt(16) + 8;
            if (terrain_ >= 5 && inClearing(x, z)) continue;  // ab 1.71 kleine Lichtungen (nur in neuen Welten)
            treeFor(w, rand, bg, x, z);
        }
        islandTrees(w, k + 8, l + 8);  // ab 1.60 (eigene Zufallszahlen je Insel)
        if (bg == DESERT)
            for (int n = 0; n < 10; ++n) {
                int x = k + rand.nextInt(16) + 8;
                int y = rand.nextInt(128);
                int z = l + rand.nextInt(16) + 8;
                cactus(w, rand, x, y, z);
            }
        if (bg == DESERT) oasis(w, X, Z);  // ab 1.48 (eigener Zufallsgenerator)
        if (bg == SAVANNA) stoneCircle(w, X, Z);  // ab 1.49 (eigener Zufallsgenerator)
        if (bg == FOREST || bg == SAVANNA) {  // Baumwolle (ab 1.35): im Wald, ab 1.42 ebenso oft in der Savanne (etwa jedes 4. Gebiet)
            JRandom crand(int64_t((uint64_t(int64_t(X)) * 0x632BE59BD9B4E019ULL + uint64_t(int64_t(Z)) * 0x85157AF5ULL) ^ uint64_t(seed_) ^ 0xC0770ULL));
            if (crand.nextInt(4) == 0) {
                for (int t = 0; t < 6; ++t) {  // ein paar Versuche, eine freie Graszelle zu finden
                    const int x = k + 8 + crand.nextInt(16), z = l + 8 + crand.nextInt(16);
                    const int y = w.height(x, z);
                    if (y < 2 || y + 2 >= H) continue;
                    if (w.get(x, y - 1, z) != GRASS || w.get(x, y, z) != AIR || w.get(x, y + 1, z) != AIR) continue;
                    if (biomeAt(x, z) != bg) break;
                    w.set(x, y, z, COTTON_LOWER);
                    w.set(x, y + 1, z, COTTON_UPPER);
                    break;
                }
            }
        }
        // Schnee: im Schneebiom wird die oberste feste Schicht zu Schnee (eine dünne Schneedecke)
        uint8_t colBiome[256];
        double colDes[256];
        climate(k + 8, l + 8, 16, 16, nullptr, nullptr, colBiome, nullptr, colDes);
        for (int a = 0; a < 16; ++a)
            for (int b = 0; b < 16; ++b) {
                int x = k + 8 + a, z = l + 8 + b, idx = a * 16 + b;
                int y = -1;
                for (int yy = H - 1; yy >= 0; --yy) {
                    uint8_t bl = w.get(x, yy, z);
                    if (bl != AIR && !isLeaves(bl) && !isLog(bl) && !isCotton(bl)) { y = yy; break; }
                }
                if (y <= 0) continue;
                uint8_t bl = w.get(x, y, z);
                if (bl == WATER || bl == SNOW || bl == BEDROCK || isLava(bl) || bl == YELLOW_GRASS || y >= ISLAND_LOW) continue;
                if (bl == SAND || bl == SANDSTONE || nearDesert(colDes[idx], tuning())) continue;  // nie Schnee auf Sand, in der Wüste oder an ihrem Rand
                if (colBiome[idx] == RUBY_FOREST || colBiome[idx] == AZURE_FOREST || colBiome[idx] == RUST_WOOD) continue;                                // das rötliche Gras des Rubinwalds bleibt frei
                if (isCotton(w.get(x, y + 1, z))) continue;                                // unter Baumwolle kein Schnee
                // ab 1.40 Schnee nur noch im Schneebiom (dort immer), nicht mehr in kalten Gegenden oder auf hohen Bergen anderer Biome
                const bool tundra = colBiome[idx] == TUNDRA;
                if (tundra && w.get(x, y + 1, z) == AIR) w.set(x, y, z, SNOW);
            }
    }
};

}  // namespace wgen
