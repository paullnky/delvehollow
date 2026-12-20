#pragma once
// ab 2.21 Wellen auf dem Wasser (Einstellung WELLEN unter GRAFIK, Vorgabe AN).
// Um den Spieler liegt ein Raster über der Wasseroberfläche: N x N Zellen, PER_BLOCK je Block (128 x 128 Blöcke), umlaufend wie
// die Höhenkarte (Weltzelle cx, cz -> Zelle cx & 255, cz & 255). Jede Zelle hat eine Auslenkung h und eine Geschwindigkeit v.
// Gerechnet wird die Wellengleichung (jede Zelle wird zu ihren acht Nachbarn hingezogen): Ein Stoß an einer Stelle läuft als
// Ring nach außen, Ringe überlagern sich, an Ufern und Pfeilern werden sie zurückgeworfen (dort gibt es kein Wasser: die Welle
// hat an der Wand keine Steigung), und mit der Zeit klingen sie ab. Stöße kommen vom Spieler und von Tieren im Wasser, von
// Spritzern (Eimer, hineinfallendes Wasser), vom Regen und von Wasser, das mit der Welt-Einstellung WASSER: REALISTISCH fließt.
// Diese Datei rechnet nur. Das Ergebnis geht als Textur an den Welt-Shader (r, g = Steigung der Oberfläche in x und z,
// b = Auslenkung): Er hellt und dunkelt die Flanken der Wellen, setzt Lichtfunken auf die Kämme und lässt mit RAYTRACING die
// Spiegelung mitschwanken. Die Blöcke bleiben, wo sie sind: die Wellen sind gezeichnet, nicht gebaut.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace ripple {

constexpr int N = 256;          // Zellen je Achse
constexpr int PER_BLOCK = 2;    // Zellen je Block
constexpr float STEP = 1.f / 30.f;  // ein Rechenschritt
constexpr float C2 = 0.26f;     // Kopplung an die Nachbarn je Schritt (unter 0,75: stabil); bestimmt das Tempo der Ringe
constexpr float DAMP = 0.986f;  // Abklingen je Schritt (ein Ring ist nach wenigen Sekunden verschwunden)
constexpr float PULL = 0.004f;  // Rückstellkraft zur ebenen Fläche je Schritt (ohne sie bliebe eine eingedrückte Fläche für immer tiefer)
static_assert((N & (N - 1)) == 0, "umlaufend per Bitmaske");

struct Field {
    std::vector<float> h = std::vector<float>(size_t(N) * N, 0.f), v = std::vector<float>(size_t(N) * N, 0.f);
    std::vector<uint8_t> wet = std::vector<uint8_t>(size_t(N) * N, 0);     // 1 = hier ist eine Wasseroberfläche
    std::vector<float> wm = std::vector<float>(size_t(N) * N, 0.f);         // dasselbe als 1.0 / 0.0 (zum Rechnen ohne Verzweigung)
    std::vector<uint8_t> px = std::vector<uint8_t>(size_t(N) * N * 4, 128);  // fertige Textur (RGBA)
    int ox = INT32_MIN, oz = INT32_MIN;  // Weltzelle der Ecke des Fensters (das Fenster reicht N Zellen weit)
    int wetOx = INT32_MIN, wetOz = INT32_MIN;  // Fenster, für das wet zuletzt bestimmt wurde
    float acc = 0.f;
    float energy = 0.f;  // größte Bewegung nach dem letzten Schritt (0 = glatt: nichts zu rechnen, nichts hochzuladen)
    bool dirty = true;   // px hat sich geändert

    static int idx(int cx, int cz) { return (cz & (N - 1)) * N + (cx & (N - 1)); }
    bool inWindow(int cx, int cz) const { return cx > ox && cx < ox + N - 1 && cz > oz && cz < oz + N - 1; }
    void clear() {
        std::fill(h.begin(), h.end(), 0.f); std::fill(v.begin(), v.end(), 0.f);
        std::fill(px.begin(), px.end(), uint8_t(128));
        energy = 0.f; dirty = true;
    }
    // Fenster dem Spieler nachführen. Zellen, die neu hineinkommen, lagen eben noch am anderen Ende: sie werden glatt.
    void recenter(float x, float z) {
        const int nx = int(std::floor(x * PER_BLOCK)) - N / 2, nz = int(std::floor(z * PER_BLOCK)) - N / 2;
        if (ox == INT32_MIN || std::abs(nx - ox) >= N || std::abs(nz - oz) >= N) { clear(); ox = nx; oz = nz; return; }
        auto wipeCol = [&](int cx) { for (int z2 = 0; z2 < N; ++z2) { const int i = z2 * N + (cx & (N - 1)); h[size_t(i)] = v[size_t(i)] = 0.f; } dirty = true; };
        auto wipeRow = [&](int cz) { const int r = (cz & (N - 1)) * N; for (int x2 = 0; x2 < N; ++x2) { h[size_t(r + x2)] = v[size_t(r + x2)] = 0.f; } dirty = true; };
        while (ox < nx) { wipeCol(ox); ++ox; }
        while (ox > nx) { --ox; wipeCol(ox); }
        while (oz < nz) { wipeRow(oz); ++oz; }
        while (oz > nz) { --oz; wipeRow(oz); }
    }
    // Wo ist Wasser? wetAt(Block x, Block z). Der äußerste Ring des Fensters gilt als Ufer (dort stößt es an sein anderes Ende).
    template <class F> void refreshWet(F&& wetAt) {
        for (int cz = oz; cz < oz + N; ++cz)
            for (int cx = ox; cx < ox + N; ++cx) {
                const bool w = inWindow(cx, cz) && wetAt(cx >> 1, cz >> 1);
                const int i = idx(cx, cz);
                wet[size_t(i)] = w ? 1 : 0;
                wm[size_t(i)] = w ? 1.f : 0.f;
                if (!w) h[size_t(i)] = v[size_t(i)] = 0.f;
            }
        wetOx = ox; wetOz = oz;
        dirty = true;
    }
    bool wetMoved(int cells) const { return wetOx == INT32_MIN || std::abs(ox - wetOx) >= cells || std::abs(oz - wetOz) >= cells; }
    // Stoß: drückt die Oberfläche um (x, z) in Blöcken ein; daraus läuft ein Ring. radius in Blöcken.
    void splash(float x, float z, float amount, float radius = 0.9f) {
        const float fx = x * PER_BLOCK, fz = z * PER_BLOCK, r = std::max(0.6f, radius * PER_BLOCK);
        const int R = int(std::ceil(r * 2.f)), cx0 = int(std::floor(fx)), cz0 = int(std::floor(fz));
        bool any = false;
        for (int dz = -R; dz <= R; ++dz)
            for (int dx = -R; dx <= R; ++dx) {
                const int cx = cx0 + dx, cz = cz0 + dz;
                if (!inWindow(cx, cz)) continue;
                const int i = idx(cx, cz);
                if (!wet[size_t(i)]) continue;
                const float ddx = float(cx) + 0.5f - fx, ddz = float(cz) + 0.5f - fz;
                const float q = (ddx * ddx + ddz * ddz) / (r * r);
                h[size_t(i)] -= amount * (1.f - q) * std::exp(-q);  // in der Mitte hinein, im Ring darum hinaus: in der Summe null
                any = true;
            }
        if (any) energy = std::max(energy, std::fabs(amount));
    }
    // Zeit weiterrechnen; true = die Textur (px) ist neu
    bool update(float dt) {
        acc = std::min(acc + dt, 4.f * STEP);
        bool stepped = false;
        while (acc >= STEP) {
            acc -= STEP;
            if (energy > 0.004f) { step(); stepped = true; }
            else if (energy > 0.f) { std::fill(h.begin(), h.end(), 0.f); std::fill(v.begin(), v.end(), 0.f); energy = 0.f; stepped = true; }
        }
        if (stepped || dirty) { pack(); dirty = false; return true; }
        return false;
    }
    // Ein Schritt. Ohne Verzweigung je Zelle (wm ist 1 oder 0), damit der Compiler mehrere Zellen auf einmal rechnet:
    // ein Nachbar ohne Wasser zählt wie die Zelle selbst (Wand), eine Zelle ohne Wasser bleibt bei 0.
    // ab 2.22 acht Nachbarn statt vier: die vier an den Kanten zählen 4/6, die vier über Eck 1/6. Mit nur vier Nachbarn liefen
    // Wellen schräg zum Raster schneller als entlang der Achsen (bei 4 Blöcken Wellenlänge 1,3 %, bei 2 Blöcken rund 6 %):
    // Ringe waren nicht ganz rund, und im Doppelspalt-Versuch (tools/dev/double-slit.cpp im Projektordner, Werte im CHANGELOG
    // unter 2.22) lagen die Streifen 5 bis 10 % zu weit auseinander. Entlang der Achsen rechnen beide Formen gleich, das Tempo
    // der Ringe bleibt also.
    // Ein Nachbar über Eck zählt nur, wenn mindestens eine der beiden Zellen zwischen ihm und der Zelle Wasser ist: durch eine
    // Wand aus Blöcken, die sich nur an den Ecken berühren, läuft keine Welle.
    void step() {
        constexpr float KE = C2 * 4.f / 6.f, KC = C2 / 6.f;
        for (int z = 0; z < N; ++z) {
            const size_t zz = size_t(z) * N, zu = size_t((z - 1) & (N - 1)) * N, zd = size_t((z + 1) & (N - 1)) * N;
            const float *hc = &h[zz], *hu = &h[zu], *hd = &h[zd], *mc = &wm[zz], *mu = &wm[zu], *md = &wm[zd];
            float* vc = &v[zz];
            auto cell = [&](int x, int xl, int xr) {
                const float c = hc[x];
                const float ml = mc[xl], mr = mc[xr], mt = mu[x], mb = md[x];
                const float edge = ml * (hc[xl] - c) + mr * (hc[xr] - c) + mt * (hu[x] - c) + mb * (hd[x] - c);
                const float diag = mu[xl] * std::max(ml, mt) * (hu[xl] - c) + mu[xr] * std::max(mr, mt) * (hu[xr] - c)
                                 + md[xl] * std::max(ml, mb) * (hd[xl] - c) + md[xr] * std::max(mr, mb) * (hd[xr] - c);
                vc[x] = (vc[x] + KE * edge + KC * diag - PULL * c) * DAMP * mc[x];
            };
            cell(0, N - 1, 1);
            for (int x = 1; x < N - 1; ++x) cell(x, x - 1, x + 1);
            cell(N - 1, N - 2, 0);
        }
        const size_t n = size_t(N) * N;
        float* hp = h.data();
        const float* vp = v.data();
        for (size_t i = 0; i < n; ++i) hp[i] += vp[i];
        if ((++stepNo & 7) == 0) {  // wie viel Bewegung noch da ist (jeden achten Schritt)
            float e = 0.f;
            for (size_t i = 0; i < n; ++i) e = std::max(e, std::max(std::fabs(hp[i]), std::fabs(vp[i]) * 3.f));
            energy = e;
        }
    }
    unsigned stepNo = 0;
    void pack() {
        for (int z = 0; z < N; ++z) {
            const size_t zz = size_t(z) * N, zu = size_t((z - 1) & (N - 1)) * N, zd = size_t((z + 1) & (N - 1)) * N;
            const float *hc = &h[zz], *hu = &h[zu], *hd = &h[zd], *mc = &wm[zz], *mu = &wm[zu], *md = &wm[zd];
            uint8_t* p = &px[zz * 4];
            auto cell = [&](int x, int xl, int xr) {
                const float c = hc[x], m = mc[x];
                const float gx = (mc[xr] * (hc[xr] - c) - mc[xl] * (hc[xl] - c)) * m, gz = (md[x] * (hd[x] - c) - mu[x] * (hu[x] - c)) * m;
                p[x * 4 + 0] = uint8_t(std::max(0.f, std::min(255.f, 128.5f + gx * 203.f)));   // (1,6 * 127)
                p[x * 4 + 1] = uint8_t(std::max(0.f, std::min(255.f, 128.5f + gz * 203.f)));
                p[x * 4 + 2] = uint8_t(std::max(0.f, std::min(255.f, 128.5f + c * 152.f)));    // (1,2 * 127)
                p[x * 4 + 3] = uint8_t(m * 255.f);
            };
            cell(0, N - 1, 1);
            for (int x = 1; x < N - 1; ++x) cell(x, x - 1, x + 1);
            cell(N - 1, N - 2, 0);
        }
    }
};

}  // namespace ripple
