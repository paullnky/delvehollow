#pragma once
// Laubzerfall: Laub hält sich nur, solange ein Baumstamm über höchstens LEAF_REACH Laubblöcke erreichbar ist.
// Wird ein Stamm abgebaut, verlieren die Blätter ihre Verbindung und verschwinden nach und nach.
// Unbekanntes (noch nicht erzeugte Chunks) gilt vorsichtshalber als "Stamm in der Nähe".
#include "BlockWorld.h"
#include <array>
#include <vector>

namespace growth {

constexpr int LEAF_REACH = 8;  // ab 1.62 (vorher 6): versetzte Kronen hängen nur noch über Laub am Stamm

inline bool chunkLoaded(const World& w, int x, int z) { return w.find(World::floorDiv(x, CX), World::floorDiv(z, CZ)) != nullptr; }

// Hat dieses Laub (x, y, z) noch Anschluss an einen Stamm?
inline bool leafHasLog(const World& w, int x, int y, int z, int reach = LEAF_REACH) {
    const int R = reach, S = 2 * R + 1;
    thread_local std::vector<uint8_t> vis;  // ab 1.65: Puffer je Thread wiederverwenden
    vis.assign(size_t(S) * S * S, 0);
    struct Node { int x, y, z, d; };
    thread_local std::vector<Node> q;
    q.clear();
    auto mark = [&](int px, int py, int pz) -> bool {  // true, wenn neu
        size_t i = (size_t(px - x + R) * S + (py - y + R)) * S + (pz - z + R);
        if (vis[i]) return false;
        vis[i] = 1;
        return true;
    };
    mark(x, y, z);
    q.push_back({x, y, z, 1});
    static const int D[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (size_t h = 0; h < q.size(); ++h) {
        const Node n = q[h];
        for (const auto& d : D) {
            const int nx = n.x + d[0], ny = n.y + d[1], nz = n.z + d[2];
            if (ny < 0 || ny >= CY) continue;
            if (!chunkLoaded(w, nx, nz)) return true;
            const uint8_t b = w.get(nx, ny, nz);
            if (isLog(b)) return true;
            if (isLeaves(b) && n.d < reach && mark(nx, ny, nz)) q.push_back({nx, ny, nz, n.d + 1});
        }
    }
    return false;
}

// Alle Laubblöcke im Quader [x0..x1] x [y0..y1] x [z0..z1], die keinen Anschluss an einen Stamm mehr haben.
inline void findOrphanLeaves(const World& w, int x0, int y0, int z0, int x1, int y1, int z1,
                             std::vector<std::array<int, 3>>& out, int reach = LEAF_REACH) {
    y0 = std::max(0, y0);
    y1 = std::min(CY - 1, y1);
    if (y0 > y1) return;
    const int ex0 = x0 - reach, ey0 = std::max(0, y0 - reach), ez0 = z0 - reach;
    const int ex1 = x1 + reach, ey1 = std::min(CY - 1, y1 + reach), ez1 = z1 + reach;
    const int NX = ex1 - ex0 + 1, NY = ey1 - ey0 + 1, NZ = ez1 - ez0 + 1;
    auto idx = [&](int x, int y, int z) { return (size_t(x - ex0) * NZ + (z - ez0)) * NY + (y - ey0); };
    thread_local std::vector<uint8_t> dist;  // ab 1.65: Puffer je Thread wiederverwenden
    dist.assign(size_t(NX) * NY * NZ, 255);
    thread_local std::vector<int32_t> q;
    q.clear();
    // Quellen: Stämme und nicht geladene Bereiche (vorsichtshalber wie Stämme behandelt). Je Spalte wird der Chunk nur einmal gesucht.
    for (int x = ex0; x <= ex1; ++x)
        for (int z = ez0; z <= ez1; ++z) {
            const Chunk* ch = w.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
            const int lx = ch ? x - ch->cx * CX : 0, lz = ch ? z - ch->cz * CZ : 0;
            for (int y = ey0; y <= ey1; ++y)
                if (!ch || isLog(ch->get(lx, y, lz))) {
                    dist[idx(x, y, z)] = 0;
                    q.push_back(int32_t(idx(x, y, z)));
                }
        }
    static const int D[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (size_t h = 0; h < q.size(); ++h) {
        const size_t i = size_t(q[h]);
        const int d = dist[i];
        if (d >= reach) continue;
        const int y = int(i % NY) + ey0, t = int(i / NY), z = t % NZ + ez0, x = t / NZ + ex0;
        for (const auto& s : D) {
            const int nx = x + s[0], ny = y + s[1], nz = z + s[2];
            if (nx < ex0 || nx > ex1 || ny < ey0 || ny > ey1 || nz < ez0 || nz > ez1) continue;
            const size_t ni = idx(nx, ny, nz);
            if (dist[ni] != 255 || !isLeaves(w.get(nx, ny, nz))) continue;
            dist[ni] = uint8_t(d + 1);
            q.push_back(int32_t(ni));
        }
    }
    for (int x = x0; x <= x1; ++x)
        for (int z = z0; z <= z1; ++z) {
            const Chunk* ch = w.find(World::floorDiv(x, CX), World::floorDiv(z, CZ));
            if (!ch) continue;
            const int lx = x - ch->cx * CX, lz = z - ch->cz * CZ;
            for (int y = y0; y <= y1; ++y)
                if (isLeaves(ch->get(lx, y, lz)) && dist[idx(x, y, z)] == 255) out.push_back({x, y, z});
        }
}

}  // namespace growth
