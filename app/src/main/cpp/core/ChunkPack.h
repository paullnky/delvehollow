#pragma once
// ab 2.08: Ecken der Chunks für die Grafikeinheit packen (vorher im Haupt-Thread beim Hochladen, ab 2.08 im Mesh-Thread).
// Beim Laufen durch neues Gelände kostete das Packen den Haupt-Thread den größten Teil der Ladezeit und ließ die Bildrate
// einbrechen; jetzt kommt jedes Mesh schon gepackt an, und der Haupt-Thread füllt nur noch die Puffer.
#include "Mesher.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// ab 1.96: je Atlaskachel 1, wenn sie durchsichtige Stellen hat (Laub, Glas, Pflanzen); aus den Atlaspixeln bestimmt.
// Vorbelegt mit 1 (sicher: alles mit Alpha-Test), bis der Atlas da ist.
inline uint8_t g_tileCut[ATLAS_N * ATLAS_N];
inline bool g_tileCutInit = [] { std::fill(std::begin(g_tileCut), std::end(g_tileCut), uint8_t(1)); return true; }();
inline void computeTileCut(const std::vector<uint8_t>& atlas) {
    for (int ty = 0; ty < ATLAS_N; ++ty)
        for (int tx = 0; tx < ATLAS_N; ++tx) {
            uint8_t cut = 0;
            for (int y = 0; y < TILE_PX && !cut; ++y)
                for (int x = 0; x < TILE_PX; ++x)
                    if (atlas[(size_t(ty * TILE_PX + y) * ATLAS_PX + size_t(tx * TILE_PX + x)) * 4 + 3] < 128) { cut = 1; break; }
            g_tileCut[ty * ATLAS_N + tx] = cut;
        }
}

// ab 1.65 kompakte Ecken: Lage relativ zum Chunk in 1/256 Block (mit 32 Blöcken Rand, damit nichts negativ wird), Texturkoordinaten
// als 16 Bit, Helligkeiten als 8 Bit. Felder auf 4 Byte ausgerichtet: viele Handy-Grafikchips lesen nicht ausgerichtete Attribute falsch.
struct PackedVertex { uint16_t x, y, z; uint8_t lamp, lampC; uint16_t u, v; uint8_t shade, torch, sky, blue; uint8_t ao[4]; };  // lamp/lampC ab 1.74 (vorher frei); ao ab 2.04 (ab 2.05 je Ecke ein Byte Dunkelheit)
static_assert(sizeof(PackedVertex) == 20, "PackedVertex muss 20 Byte groß sein");
static_assert(offsetof(PackedVertex, u) == 8 && offsetof(PackedVertex, shade) == 12, "Attribute ausgerichtet");
constexpr float PV_OFF = 32.f, PV_SCALE = 256.f;
inline uint8_t aoByte(int halfSteps) { return uint8_t(std::lround(std::min(1.f, 0.07f * float(halfSteps)) * 255.f)); }  // ab 2.05

// ab 2.13 Flächen nach Richtung: Gruppe 0 = oben, unten und alles Schräge (Pflanzen, Fackeln ...), 1..4 = Flächen, die nach
// +x, -x, +z, -z zeigen. Liegt die Kamera ganz auf einer Seite eines Chunks, kann keine Fläche der Gegenrichtung zu ihr zeigen:
// diese Gruppen schickt das Spiel dann gar nicht erst an den Grafikchip (siehe faceClass in android_main.cpp).
constexpr int FACE_GROUPS = 5;
inline int faceGroup(const Vertex& a, const Vertex& b, const Vertex& c) {
    const float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
    const float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    const float l2 = nx * nx + ny * ny + nz * nz;
    if (l2 <= 0.f) return 0;
    if (nx * nx > 0.999f * l2) return nx > 0.f ? 1 : 2;  // (gegen den Uhrzeigersinn von vorn = Normale nach außen)
    if (nz * nz > 0.999f * l2) return nz > 0.f ? 3 : 4;
    return 0;
}

// Ecken eines Abschnitts packen: v[v0..v1) -> pv; Indizes idx[i0..i1) -> loc (ab v0 gezählt; mit split erst die ganz
// deckenden Dreiecke, dann die mit durchsichtigen Stellen, ab 1.96). ab 2.13 innerhalb beider Teile nach Richtungsgruppe
// geordnet; grp[0..5] / grp[6..11] = Anfänge der Gruppen 0..4 und Ende im deckenden bzw. im Teil mit Alpha-Test (ab Teilanfang)
inline void packSec(const std::vector<Vertex>& v, const std::vector<uint32_t>& idx, uint32_t v0, uint32_t v1, uint32_t i0, uint32_t i1,
                    float ox, float oz, bool split, std::vector<PackedVertex>& pv, std::vector<uint32_t>& loc, uint32_t& nSolid,
                    uint32_t* grp = nullptr) {
    pv.clear(); loc.clear(); nSolid = 0;
    if (grp) std::fill(grp, grp + 2 * (FACE_GROUPS + 1), 0u);
    if (i1 <= i0 || v1 <= v0) return;
    // ab 1.96: Dreiecke ganz deckender Kacheln nach vorn, die mit durchsichtigen Stellen dahinter. Die vorderen zeichnet ein
    // Programm ohne discard: so kann die Grafikeinheit verdeckte Pixel schon vor dem Fragment-Shader verwerfen.
    static thread_local std::vector<uint32_t> part[2][FACE_GROUPS];  // ab 2.08 je Thread; ab 2.13 je Teil und Richtungsgruppe
    for (auto& pp : part) for (auto& q : pp) q.clear();
    loc.reserve(i1 - i0);
    for (uint32_t i = i0; i + 2 < i1; i += 3) {
        bool cut = false;
        int gi = 0;
        if (split) {
            const Vertex &a = v[idx[i]], &b = v[idx[i + 1]], &c = v[idx[i + 2]];
            const int tx = std::min(ATLAS_N - 1, std::max(0, int((a.u + b.u + c.u) * (ATLAS_N / 3.f))));
            const int ty = std::min(ATLAS_N - 1, std::max(0, int((a.v + b.v + c.v) * (ATLAS_N / 3.f))));
            cut = g_tileCut[ty * ATLAS_N + tx] != 0;
            if (grp) gi = faceGroup(a, b, c);
        }
        auto& dst = part[cut ? 1 : 0][gi];
        dst.push_back(idx[i] - v0); dst.push_back(idx[i + 1] - v0); dst.push_back(idx[i + 2] - v0);
    }
    for (int pi = 0; pi < 2; ++pi) {
        const uint32_t base = uint32_t(loc.size());
        if (pi == 1) nSolid = base;
        for (int gi = 0; gi < FACE_GROUPS; ++gi) {
            if (grp) grp[pi * (FACE_GROUPS + 1) + gi] = uint32_t(loc.size()) - base;
            loc.insert(loc.end(), part[pi][gi].begin(), part[pi][gi].end());
        }
        if (grp) grp[pi * (FACE_GROUPS + 1) + FACE_GROUPS] = uint32_t(loc.size()) - base;
    }
    pv.resize(v1 - v0);
    auto q16 = [](float f) { return uint16_t(std::lround(std::min(1.f, std::max(0.f, f)) * 65535.f)); };
    auto q8 = [](float f) { return uint8_t(std::lround(std::min(1.f, std::max(0.f, f)) * 255.f)); };
    auto qp = [](float f) { return uint16_t(std::lround(std::min(255.99f, std::max(0.f, f + PV_OFF)) * PV_SCALE)); };
    for (uint32_t i = v0; i < v1; ++i) {
        const Vertex& a = v[i];
        pv[i - v0] = PackedVertex{qp(a.x - ox), qp(a.y), qp(a.z - oz), q8(a.lamp), uint8_t(std::lround(std::min(255.f, std::max(0.f, a.lampC))))  /* ab 1.79 Bit 5-7: Wassertiefe bzw. Leuchten */,
                                  q16(a.u), q16(a.v), q8(a.shade), q8(a.torch), q8(a.sky), q8(a.blue), {0, 0, 0, 0}};
        if (a.ao > 0.f) {  // ab 2.05 entpackt: Dunkelheit je Kachelecke (halbe Stufen zu je 7 Prozent)
            const uint32_t pk = uint32_t(a.ao);
            for (int k = 0; k < 4; ++k) pv[i - v0].ao[k] = aoByte(int((pk >> (4 * k)) & 15u));
        }
    }
}

// Ein gepackter Bereich (deckend+Alpha-Test bzw. Wasser) je Abschnitt
struct PackedPart {
    std::vector<PackedVertex> pv[Mesh::SECTIONS];
    std::vector<uint32_t> loc[Mesh::SECTIONS];
    uint32_t nSolid[Mesh::SECTIONS] = {};
    uint32_t grp[Mesh::SECTIONS][2 * (FACE_GROUPS + 1)] = {};  // ab 2.13 Richtungsgruppen (siehe packSec)
};
struct PackedChunk {
    PackedPart s, w;
    uint8_t mask = 0;  // gepackte Abschnitte (wie Mesh::mask)
};
// Alle gebauten Abschnitte eines Meshes packen (im Mesh-Thread)
inline void packMesh(const Mesh& m, int cx, int cz, PackedChunk& out) {
    const float ox = float(cx * CX), oz = float(cz * CZ);
    out.mask = m.mask;
    for (int s = 0; s < Mesh::SECTIONS; ++s) {
        if (!(m.mask >> s & 1)) {
            out.s.pv[s].clear(); out.s.loc[s].clear(); out.w.pv[s].clear(); out.w.loc[s].clear(); out.s.nSolid[s] = out.w.nSolid[s] = 0;
            std::fill(std::begin(out.s.grp[s]), std::end(out.s.grp[s]), 0u); std::fill(std::begin(out.w.grp[s]), std::end(out.w.grp[s]), 0u);
            continue;
        }
        packSec(m.vertices, m.indices, m.vsec[s], m.vsec[s + 1], m.sec[s], m.sec[s + 1], ox, oz, true, out.s.pv[s], out.s.loc[s], out.s.nSolid[s], out.s.grp[s]);
        packSec(m.wvertices, m.windices, m.wvsec[s], m.wvsec[s + 1], m.wsec[s], m.wsec[s + 1], ox, oz, false, out.w.pv[s], out.w.loc[s], out.w.nSolid[s]);
        out.w.nSolid[s] = uint32_t(out.w.loc[s].size());  // Wasser: alles in einem Bereich (eine Gruppe)
        std::fill(std::begin(out.w.grp[s]), std::end(out.w.grp[s]), 0u);
        for (int gi = 1; gi <= FACE_GROUPS; ++gi) out.w.grp[s][gi] = out.w.nSolid[s];
    }
}
