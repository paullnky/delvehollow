#pragma once
#include "Chunk.h"
#include "Furniture.h"
#include "Noise.h"
#include "WorldGen.h"
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <limits>
#include <memory>
#include <unordered_set>
#ifdef DVH_OKTA
#include "Okta.h"
#endif
#include <unordered_map>

// --- kleine Binär-Helfer (Little Endian) fürs Speichern ---
inline void putU32(std::vector<uint8_t>& o, uint32_t v) {
    for (int i = 0; i < 4; ++i) o.push_back(uint8_t(v >> (8 * i)));
}
inline bool getU32(const uint8_t*& p, const uint8_t* e, uint32_t& v) {
    if (e - p < 4) return false;
    v = 0;
    for (int i = 0; i < 4; ++i) v |= uint32_t(p[i]) << (8 * i);
    p += 4;
    return true;
}
inline void putF32(std::vector<uint8_t>& o, float f) { uint32_t v; std::memcpy(&v, &f, 4); putU32(o, v); }
inline bool getF32(const uint8_t*& p, const uint8_t* e, float& f) {
    uint32_t v;
    if (!getU32(p, e, v)) return false;
    std::memcpy(&f, &v, 4);
    return true;
}

constexpr int SEA_LEVEL = 63;  // höchste Wasserzelle (Meeresspiegel: Wasser bis y = 63)
constexpr int ROCK_Y = 100;    // nur für die Startpunkt-Suche: höher gelegene Stellen sind kein guter Start

struct RayHit {
    bool hit = false;
    int x = 0, y = 0, z = 0;      // getroffener Block (abbauen)
    int nx = 0, ny = 0, nz = 0;   // Flächennormale (neuer Block = x+nx, ...)
    int nliq = 0;                 // Wasser-/Lavazellen, die der Strahl vorher durchquert hat (zum Setzen in Flüssigkeiten)
    float fy = 0.f;               // ab 1.73: Höhe des Treffpunkts in der Zelle (0..1; umgedrehte Treppen)
    int liq[6][3] = {};
};

class World {
public:
    explicit World(uint32_t seed = 1337) : seed_(seed), gen_(int64_t(seed)) {}

    uint32_t seed() const { return seed_; }
    float ashSkyAt(int x, int z) const { return gen_.ashSkyAt(x, z); }
    // ab 1.61: fliegende Inseln in einem Gebiet (Goldadler suchen sich dort Landeplätze)
    void islandsNear(double x0, double z0, double x1, double z1, std::vector<wgen::Gen::Island>& out) const { gen_.islandsNear(x0, z0, x1, z1, out); }  // grauer Himmel im Aschebiom (ab 1.43)
    bool torchesNear(int cx, int cz) const {  // gibt es Fackeln in den 3x3 Chunks um (cx, cz)?
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                const Chunk* c = find(cx + dx, cz + dz);
                if (c && !c->torches.empty()) return true;
            }
        return false;
    }
    bool lavaLightNear(int cx, int cz, int y) const {  // kann Lavalicht aus den 3x3 Chunks um (cx, cz) die Höhe y erreichen?
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                const Chunk* c = find(cx + dx, cz + dz);
                if (c && c->lavaTop >= 0 && y <= c->lavaTop + 15) return true;
            }
        return false;
    }
    bool loaded(int x, int z) const { return find(floorDiv(x, CX), floorDiv(z, CZ)) != nullptr; }

    // Oberster fester Block (Wasser zählt nicht) in einer geladenen Spalte, sonst -1
    int surfaceHeight(int wx, int wz) const {
        const Chunk* c = find(floorDiv(wx, CX), floorDiv(wz, CZ));
        if (!c) return -1;
        int lx = wx - c->cx * CX, lz = wz - c->cz * CZ;
        for (int y = CY - 1; y >= 0; --y) {
            uint8_t b = c->get(lx, y, lz);
            if (b != AIR && !isLiquid(b)) return y;
        }
        return -1;
    }

    static int floorDiv(int a, int b) {
        int q = a / b;
        if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
        return q;
    }

    // Holt den Chunk, erzeugt ihn bei Bedarf
    Chunk& chunk(int cx, int cz) {
        int64_t k = key(cx, cz);
        auto it = chunks_.find(k);
        if (it == chunks_.end()) {
            auto c = std::make_unique<Chunk>(cx, cz);
            const int sv = sdVerFor(cx, cz);  // ab 1.85: Stand des Generators der Schwefeltiefe für diesen Chunk
            gen_.generate(cx, cz, c->raw(), c->biome.data(), c->rawMeta(), sv);  // Gelände, Höhlen, Erze, Bäume
            c->compactMeta();  // ab 1.96
            noteSdVer(cx, cz, sv);
            unpark(k, *c);  // ab 1.99: ausgelagerter veränderter Chunk kommt zurück (Biom aus dem Generator, Blöcke aus dem Speicher)
            c->scanLights();  // ab 1.71 mit Fackeln
            c->markAll();
            it = chunks_.emplace(k, std::move(c)).first;
            markAround(cx, cz);
            netFlushPending(k);  // ab 2.03
            wakeFluids(cx, cz);  // ab 1.76
        }
        return *it->second;
    }
    // ab 1.76: Wasser (und Erdöl) aus der Weltentstehung, das an Luft grenzt (seitlich oder darunter, z. B. wo eine Höhle einen
    // See anschneidet), fließt ganz normal: es kommt beim Laden des Chunks in die Warteschlange. Ebenso Wasser in den Nachbarn,
    // das an die Luft dieses Chunks grenzt (vorher war dort noch nichts geladen).
    void wakeFluids(int cx, int cz) {
        Chunk* c = findMut(cx, cz);
        if (!c) return;
        static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        const int X0 = cx * CX, Z0 = cz * CZ;
        for (int lx = 0; lx < CX; ++lx)
            for (int lz = 0; lz < CZ; ++lz)
                for (int y = 1; y < CY - 1; ++y) {
                    uint8_t b = c->get(lx, y, lz);
                    if (b == EGG_SAC_B) { c->set(lx, y, lz, AIR); b = AIR; }  // ab 1.77 gibt es keine Eiersäcke mehr (alte Spielstände)
                    const int wx = X0 + lx, wz = Z0 + lz;
                    if (finiteWater_) {  // ab 2.20 Wasser mit Menge: volle Zellen ruhen, bis sich neben ihnen etwas ändert (siehe fwTick)
                        if (isFlowLiquid(b) && c->getMeta(lx, y, lz) > 0) waterNext_.push_back({wx, y, wz});
                        continue;
                    }
                    if (isFlowLiquid(b)) {  // ab 1.81 auch Schwefelsud
                        bool open = waterCanFill(c->get(lx, y - 1, lz));
                        for (auto& d : D4) {
                            if (open) break;
                            const int nx = wx + d[0], nz = wz + d[1];
                            if (loaded(nx, nz) && waterCanFill(get(nx, y, nz))) open = true;
                        }
                        if (open) waterNext_.push_back({wx, y, wz});
                    } else if (waterCanFill(b) && (lx == 0 || lz == 0 || lx == CX - 1 || lz == CZ - 1)) {
                        for (auto& d : D4) {
                            const int nx = wx + d[0], nz = wz + d[1];
                            if (floorDiv(nx, CX) == cx && floorDiv(nz, CZ) == cz) continue;
                            const uint8_t n = get(nx, y, nz);
                            if (isFlowLiquid(n)) waterNext_.push_back({nx, y, nz});
                        }
                    }
                }
    }

    // Fertig erzeugten Chunk übernehmen (aus dem Hintergrund-Thread). false = gab es schon (dann verworfen)
    bool insertGenerated(std::unique_ptr<Chunk> c) {
        const int cx = c->cx, cz = c->cz;
        const int64_t k = key(cx, cz);
        if (chunks_.count(k)) return false;
        if (unpark(k, *c)) c->scanLights();  // ab 1.99
        c->markAll();
        chunks_.emplace(k, std::move(c));
        markAround(cx, cz);
        netFlushPending(k);  // ab 2.03
        wakeFluids(cx, cz);  // ab 1.76
        return true;
    }
    // ---------- ab 2.03 Mehrspieler ----------
    // netLogOn: jede Blockänderung wird mitgeschrieben (der Gastgeber schickt sie an alle, ein Mitspieler an den Gastgeber).
    // Änderungen, die aus dem Netz kommen (netApply), werden nicht wieder mitgeschrieben. Liegt der Chunk beim Mitspieler noch
    // nicht im Speicher, wartet die Änderung, bis er geladen wird (kein Erzeugen im Haupt-Thread).
    struct NetChange { int32_t x; uint8_t y; int32_t z; uint8_t b, m; };
    bool netLogOn = false;
    bool netNoLoad = false;  // Mitspieler: Änderungen für ungeladene Chunks zurückhalten
    std::vector<NetChange> netLog;
    void netApply(int x, int y, int z, uint8_t b, uint8_t m) {
        if (y < 0 || y >= CY) return;
        const int cx = floorDiv(x, CX), cz = floorDiv(z, CZ);
        if (netNoLoad && !find(cx, cz)) { netPending_[key(cx, cz)].push_back({x, uint8_t(y), z, b, m}); return; }
        netApplying_ = true;
        set(x, y, z, b, m);
        netApplying_ = false;
    }
    size_t netPendingCount() const { size_t n = 0; for (const auto& kv : netPending_) n += kv.second.size(); return n; }
    void netClear() { netLog.clear(); netPending_.clear(); netLogOn = false; netNoLoad = false; }
    Chunk* findMut(int cx, int cz) {
        auto it = chunks_.find(key(cx, cz));
        return it == chunks_.end() ? nullptr : it->second.get();
    }

    const Chunk* find(int cx, int cz) const {
        auto it = chunks_.find(key(cx, cz));
        return it == chunks_.end() ? nullptr : it->second.get();
    }

    // Weltkoordinaten
    uint8_t get(int x, int y, int z) const {
        if (y < 0 || y >= CY) return AIR;
        const Chunk* c = find(floorDiv(x, CX), floorDiv(z, CZ));
        return c ? c->get(x - c->cx * CX, y, z - c->cz * CZ) : uint8_t(AIR);
    }

    uint8_t getMeta(int x, int y, int z) const {  // ab 1.53: Blockzustand (Richtung einer Treppe, Seite einer Stufe)
        if (y < 0 || y >= CY) return 0;
        const Chunk* c = find(floorDiv(x, CX), floorDiv(z, CZ));
        return c ? c->getMeta(x - c->cx * CX, y, z - c->cz * CZ) : uint8_t(0);
    }

    // ab 1.80: Spieler-Änderungen mitschreiben (das Spiel schaltet es nur beim Abbauen und Setzen ein)
    bool recordEdits = false;
    std::vector<std::array<int, 2>> editLog;
    // Block setzen; der Zustand wird dabei immer mit gesetzt (Standard 0), damit kein alter Zustand am neuen Block hängt
    void set(int x, int y, int z, uint8_t b, uint8_t meta = 0) {
        if (y < 0 || y >= CY) return;
        int cx = floorDiv(x, CX), cz = floorDiv(z, CZ);
        Chunk& c = chunk(cx, cz);
        int lx = x - cx * CX, lz = z - cz * CZ;
        const uint8_t old = c.get(lx, y, lz);
#ifdef DVH_EDIT_HOOK
        DVH_EDIT_HOOK(c, x, y, z, old, b, c.getMeta(lx, y, lz), meta);
#endif
        c.set(lx, y, lz, b);
        c.setMeta(lx, y, lz, meta);
        c.edited = true;
        if (netLogOn && !netApplying_) netLog.push_back({x, uint8_t(y), z, b, meta});  // ab 2.03 Mehrspieler
        if (recordEdits && editLog.size() < 64) editLog.push_back({x, z});  // ab 1.80: Änderungen durch den Spieler (Vorrang beim Neubau)
        if (isLightBlock(old) && !isLightBlock(b)) {
            auto& t = c.torches;
            t.erase(std::remove(t.begin(), t.end(), std::array<int, 3>{x, y, z}), t.end());
        }
        if (isLightBlock(b) && !isLightBlock(old)) c.torches.push_back({x, y, z});
        // Lava in der Nähe muss nachfließen (oder zurückweichen): diese Zelle und lavahaltige Nachbarn vormerken
        static const int N7[7][3] = {{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
        for (auto& d : N7) {
            const uint8_t nb = get(x + d[0], y + d[1], z + d[2]);
            if (isLava(nb)) lavaNext_.push_back({x + d[0], y + d[1], z + d[2]});
            else if (isFlowLiquid(nb)) waterNext_.push_back({x + d[0], y + d[1], z + d[2]});  // ab 1.68: Wasser fließt ebenso, ab 1.69 Erdöl
        }
        // Licht reicht bis zu 14 Blöcke weit: Nachbar-Chunks neu meshen, wenn eine Fackel oder Lava im Spiel ist
        // Himmelslicht (ab 1.32) breitet sich ebenfalls bis zu 14 Blöcke seitlich aus: ändert sich, ob die Zelle Licht durchlässt,
        // und liegt sie nicht tief unter der Oberfläche, bekommen auch die Nachbar-Chunks ein neues Mesh
        auto skyKind = [](uint8_t v) { return (v == AIR || isTorch(v) || isCrossPlant(v) || isLadder(v) || v == GLASS || v == DGLASS_B || isShaped(v) || isConnBlock(v) ||
                                               v == ANVIL || v == RESPAWN_CORE || v == GRAVE || isDoor(v)) ? 0 : (isLeaves(v) ? 1 : (v == WATER ? 2 : (isLava(v) ? 3 : 4))); };
        // (ab 2.20 nicht für jede Zelle, die Wasser mit Menge gerade füllt oder leert: sonst baute jeder Schritt neun Chunks neu)
        const bool skyChange = !quietFluid_ && skyKind(old) != skyKind(b) && y >= surfaceHeight(x, z) - 15;
        // ab 1.65 nur die betroffenen Höhenabschnitte: +-15 Blöcke (Lichtweite); fällt Himmelslicht neu hinein (oder nicht mehr),
        // ändert sich die ganze Säule darunter
        uint8_t mask = Chunk::sectionsNear(y);
        if (skyChange) mask |= uint8_t((2u << (y >> 4)) - 1u);
        c.dirtyMask |= mask;
        if (skyChange || isLightBlock(b) || isLightBlock(old) || isLava(b) || isLava(old) || torchesNear(cx, cz) || lavaLightNear(cx, cz, y))
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz)
                    if (dx || dz) markDirty(cx + dx, cz + dz, mask);
        // Nachbar-Chunks am Rand ebenfalls neu meshen
        if (lx == 0)      markDirty(cx - 1, cz, mask);
        if (lx == CX - 1) markDirty(cx + 1, cz, mask);
        if (lz == 0)      markDirty(cx, cz - 1, mask);
        if (lz == CZ - 1) markDirty(cx, cz + 1, mask);
    }

    // Speichert nur vom Spieler veränderte Chunks (RLE-komprimiert). Der Rest
    // wird beim Laden aus dem Seed neu erzeugt.
    // ab 1.53: Die Anzahl trägt das oberste Bit als Kennung des neuen Formats: Nach den Blöcken folgt je Chunk der Blockzustand
    // (nur die Bytes ungleich 0: Anzahl, dann je Byte Position (2 Byte) und Wert). Ohne Kennung (bis 1.52) werden die alten
    // gedrehten Treppen-IDs beim Laden in Grundform + Zustand umgerechnet.
    static constexpr uint32_t META_FLAG = 0x80000000u, ORIENT_FLAG = 0x40000000u;  // ab 1.60: Werkbank/Recycler-Richtung im Zustand
    static constexpr uint32_t META8_FLAG = 0x20000000u;  // ab 1.73: ein Byte Zustand je Block (vorher 4 Bit)
    static constexpr uint32_t SD182_FLAG = 0x10000000u;  // ab 1.82: Schwefeltiefe mit dem neuen Gelände (ältere Chunks dort werden neu erzeugt)
    static constexpr uint32_t SD183_FLAG = 0x08000000u;  // ab 1.83: nochmals neues Gelände der Schwefeltiefe
    static constexpr uint32_t SD184_FLAG = 0x04000000u;  // ab 1.84: fließende Hänge, Stufenbecken, neue Portalkammer
    static constexpr uint32_t RW189_FLAG = 0x02000000u;  // ab 1.89: Rosthain statt Ascheöde (IDs 29, 46, 47 tragen Rostholz)
    // ab 1.89: ältere Spielstände: Obsidianit-Erz (29) -> Feueropal-Erz, verbrannte Erde (46) -> Gras bzw. Erde, verbrannter Busch (47) -> Luft
    static void migrate189(uint8_t* d) {
        auto idx = [](int x, int y, int z) { return size_t((y * CZ + z) * CX + x); };  // wie Chunk::idx
        for (int y = 0; y < CY; ++y)
            for (int z = 0; z < CZ; ++z)
                for (int x = 0; x < CX; ++x) {
                    uint8_t& b = d[idx(x, y, z)];
                    if (b == 29) b = FIRE_OPAL_ORE;
                    else if (b == 47) b = AIR;
                    else if (b == 46) b = (y + 1 < CY && (d[idx(x, y + 1, z)] == AIR || d[idx(x, y + 1, z)] == 47)) ? uint8_t(GRASS) : uint8_t(DIRT);
                }
    }
    // ab 1.82: Bleichsalz (138) -> Salz (156); Bleichsalztreppe/-stufe (zweites Material der Rubinholztreppe bzw. Nadelholzstufe) ->
    // Salztreppe/-stufe; Basalt mit Schwefelkruste -> Basalt
    static void migrate182(uint8_t* d, uint8_t* m) {
        for (int i = 0; i < Chunk::SIZE; ++i) {
            const uint8_t b = d[i];
            if (b == BLEACH_SALT_B) { d[i] = MARBLE; m[i] = 0; }
            else if (b == RUBY_STAIRS && (m[i] & STAIR_ALT_BIT)) d[i] = MARBLE_STAIRS;
            else if (b == SPRUCE_PLANK_SLAB && (m[i] & SLAB_ALT_BIT)) { d[i] = MARBLE_SLAB; m[i] = uint8_t(m[i] & ~SLAB_ALT_BIT); }
            else if (b == BASALT_B) m[i] = 0;
        }
    }
    // ab 1.66: jeder Chunk wird nur neu kodiert, wenn er sich seit dem letzten Speichern geändert hat (modSeq);
    // sonst kommt sein fertiger Block aus dem Zwischenspeicher. Format unverändert.
    struct SaveBlob { uint32_t uid = 0, seq = 0; std::vector<uint8_t> data; };
    mutable std::unordered_map<int64_t, SaveBlob> saveCache_;
    mutable int saveEncoded = 0;  // (für Tests: zuletzt neu kodierte Chunks)
    static void encodeChunk(const Chunk& c, std::vector<uint8_t>& out) { encodeRaw(c.cx, c.cz, c.raw(), c.rawMeta(), out); }
    // ab 2.01 auch aus losen Blöcken und Zuständen (Laden, LOD)
    static void encodeRaw(int cx, int cz, const uint8_t* d, const uint8_t* md, std::vector<uint8_t>& out) {
        out.clear();
        putU32(out, uint32_t(cx));
        putU32(out, uint32_t(cz));
        const size_t rcPos = out.size();
        putU32(out, 0);
        uint32_t rc = 0;
        for (int i = 0; i < Chunk::SIZE;) {
            int j = i + 1;
            while (j < Chunk::SIZE && d[j] == d[i] && j - i < 65535) ++j;
            out.push_back(d[i]);
            out.push_back(uint8_t(j - i));
            out.push_back(uint8_t((j - i) >> 8));
            ++rc;
            i = j;
        }
        for (int k = 0; k < 4; ++k) out[rcPos + size_t(k)] = uint8_t(rc >> (8 * k));
        uint32_t nm = 0;
        for (int i = 0; i < Chunk::META_BYTES; ++i) if (md[i]) ++nm;
        putU32(out, nm);
        for (int i = 0; i < Chunk::META_BYTES; ++i)
            if (md[i]) { out.push_back(uint8_t(i)); out.push_back(uint8_t(i >> 8)); out.push_back(md[i]); }
    }
    void serialize(std::vector<uint8_t>& out) const {
        uint32_t n = 0;
        size_t bytes = 0;
        saveEncoded = 0;
        for (auto& kv : chunks_) {
            const Chunk& c = *kv.second;
            if (!c.edited) continue;
            ++n;
            SaveBlob& b = saveCache_[kv.first];
            if (b.seq != c.modSeq || b.uid != c.uid || b.data.empty()) { encodeChunk(c, b.data); b.seq = c.modSeq; b.uid = c.uid; ++saveEncoded; }
            bytes += b.data.size();
        }
        for (const auto& kv : parked_) { ++n; bytes += kv.second.size(); }  // ab 1.99 ausgelagerte (schon kodiert)
        out.reserve(out.size() + bytes + 4);
        putU32(out, n | META_FLAG | ORIENT_FLAG | META8_FLAG | SD182_FLAG | SD183_FLAG | SD184_FLAG | RW189_FLAG);
        for (auto& kv : chunks_) {
            if (!kv.second->edited) continue;
            const auto& d = saveCache_[kv.first].data;
            out.insert(out.end(), d.begin(), d.end());
        }
        for (const auto& kv : parked_) out.insert(out.end(), kv.second.begin(), kv.second.end());
    }
    // ab 1.99: ausgelagerte veränderte Chunks (Schlüssel -> Datensatz wie im Spielstand)
    std::unordered_map<int64_t, std::vector<uint8_t>> parked_;
    void park(int64_t k, const Chunk& c) {
        auto sc = saveCache_.find(k);
        if (sc != saveCache_.end() && sc->second.uid == c.uid && sc->second.seq == c.modSeq && !sc->second.data.empty()) parked_[k] = std::move(sc->second.data);
        else encodeChunk(c, parked_[k]);
        if (sc != saveCache_.end()) saveCache_.erase(sc);
        parked_[k].shrink_to_fit();
    }
    // Datensatz (aktuelles Format) in Blöcke und Zustände auspacken
    static bool decodeRecord(const std::vector<uint8_t>& b, uint8_t* blocks, uint8_t* meta) {
        if (b.size() < 12) return false;
        const uint8_t* p = b.data() + 8; const uint8_t* e = b.data() + b.size();
        uint32_t rc = 0;
        if (!getU32(p, e, rc)) return false;
        size_t n = 0;
        for (uint32_t r = 0; r < rc; ++r) {
            if (e - p < 3) return false;
            const uint32_t len = uint32_t(p[1]) | (uint32_t(p[2]) << 8);
            if (len == 0 || n + len > size_t(Chunk::SIZE)) return false;
            std::memset(blocks + n, p[0], len);
            n += len;
            p += 3;
        }
        if (n != size_t(Chunk::SIZE)) return false;
        uint32_t nm = 0;
        if (!getU32(p, e, nm) || e - p < std::ptrdiff_t(nm) * 3) return false;
        std::memset(meta, 0, Chunk::META_BYTES);
        for (uint32_t i = 0; i < nm; ++i, p += 3) { const uint32_t j = uint32_t(p[0]) | (uint32_t(p[1]) << 8); if (j < uint32_t(Chunk::META_BYTES)) meta[j] = p[2]; }
        return true;
    }
    // Datensatz in den Chunk schreiben; false = nichts ausgelagert oder Daten unbrauchbar
    bool unpark(int64_t k, Chunk& c) {
        auto it = parked_.find(k);
        if (it == parked_.end()) return false;
        std::vector<uint8_t> d(static_cast<size_t>(Chunk::SIZE)), m(static_cast<size_t>(Chunk::META_BYTES));
        const bool ok = decodeRecord(it->second, d.data(), m.data());
        if (ok) {
            std::memcpy(c.raw(), d.data(), Chunk::SIZE);
            std::memcpy(c.rawMeta(), m.data(), Chunk::META_BYTES);
            c.compactMeta();
            c.edited = true;
        }
        parked_.erase(it);
        return ok;
    }
    // ab 1.99 (LOD): ausgelagerte Chunks lesen, ohne sie zu laden
    template <class F> void forEachParked(F f) const { for (const auto& kv : parked_) f(int(kv.first >> 32), int(int32_t(uint32_t(kv.first & 0xffffffffu))), kv.second); }
    void parkedRecord(int cx, int cz, const std::vector<uint8_t>*& out) const { auto it = parked_.find(key(cx, cz)); out = it == parked_.end() ? nullptr : &it->second; }
    template <class F> void forEachChunk(F f) const { for (const auto& kv : chunks_) f(*kv.second); }

    // Liest erst alles und prüft es; verändert die Welt nur, wenn die Daten gültig sind. ab 2.01 werden die gespeicherten Chunks
    // nicht mehr alle sofort erzeugt (bei einer weit erkundeten Welt waren das Hunderte, die App reagierte dann beim Öffnen nicht
    // mehr), sondern nur geprüft, umgerechnet und kompakt ausgelagert; geladen werden sie erst, wenn man in die Nähe kommt.
    bool deserialize(const uint8_t*& p, const uint8_t* e) {
        struct Saved { int cx, cz; std::vector<uint8_t> data, meta; };
        std::vector<std::pair<int64_t, std::vector<uint8_t>>> list;
        uint32_t n;
        if (!getU32(p, e, n)) return false;
        const bool withMeta = (n & META_FLAG) != 0;  // ab 1.53
        const bool orientMeta = (n & ORIENT_FLAG) != 0;  // ab 1.60
        const bool meta8 = (n & META8_FLAG) != 0;  // ab 1.73
        const bool sd181ok = (n & SD182_FLAG) != 0;  // ab 1.82 (Spielstände aus 1.81 hatten eine ganz andere Schwefeltiefe)
        const bool rw189 = (n & RW189_FLAG) != 0;  // ab 1.89
        n &= ~(META_FLAG | ORIENT_FLAG | META8_FLAG | SD182_FLAG | SD183_FLAG | SD184_FLAG | RW189_FLAG);
        if (n > 100000) return false;
        for (uint32_t k = 0; k < n; ++k) {
            uint32_t ucx, ucz, rc;
            if (!getU32(p, e, ucx) || !getU32(p, e, ucz) || !getU32(p, e, rc)) return false;
            if (rc > uint32_t(Chunk::SIZE)) return false;
            Saved s{int(ucx), int(ucz), {}, {}};
            s.data.reserve(Chunk::SIZE);
            for (uint32_t r = 0; r < rc; ++r) {
                if (e - p < 3) return false;
                uint8_t v = p[0];
                uint32_t len = uint32_t(p[1]) | (uint32_t(p[2]) << 8);
                p += 3;
                uint8_t lb, ld;
                const bool ok = withMeta ? (validBlockId(v) || (!orientMeta && legacyOriented(v, lb, ld))) : (validBlockId(v) || legacyStair(v, lb, ld));
                if (!ok || len == 0 || s.data.size() + len > size_t(Chunk::SIZE)) return false;
                s.data.insert(s.data.end(), len, v);
            }
            if (s.data.size() != size_t(Chunk::SIZE)) return false;
            // bis 1.72 4 Bit je Block (zwei Blöcke je Byte); wird erst so gelesen und umgerechnet und am Ende auf ein Byte je Block verteilt
            const uint32_t metaBytes = meta8 ? uint32_t(Chunk::META_BYTES) : uint32_t(Chunk::META_BYTES_OLD);
            s.meta.assign(metaBytes, 0);
            if (withMeta) {
                uint32_t nm;
                if (!getU32(p, e, nm) || nm > metaBytes) return false;
                for (uint32_t k2 = 0; k2 < nm; ++k2) {
                    if (e - p < 3) return false;
                    const uint32_t i = uint32_t(p[0]) | (uint32_t(p[1]) << 8);
                    if (i >= metaBytes) return false;
                    s.meta[i] = p[2];
                    p += 3;
                }
            } else {  // bis 1.52: gedrehte Treppen hatten eigene IDs -> Grundform + Richtung im Zustand
                for (int i = 0; i < Chunk::SIZE; ++i) {
                    uint8_t base, dir;
                    if (legacyStair(s.data[size_t(i)], base, dir)) {
                        s.data[size_t(i)] = base;
                        s.meta[size_t(i >> 1)] = uint8_t(s.meta[size_t(i >> 1)] | (dir << ((i & 1) * 4)));
                    }
                }
            }
            if (!orientMeta)  // bis 1.59: Werkbank/Recycler mit Richtung in der ID -> Grundform + Zustand
                for (int i = 0; i < Chunk::SIZE; ++i) {
                    uint8_t base, m;
                    if (legacyOriented(s.data[size_t(i)], base, m)) {
                        s.data[size_t(i)] = base;
                        uint8_t& mb = s.meta[size_t(i >> 1)];
                        mb = uint8_t((mb & ~(15 << ((i & 1) * 4))) | (m << ((i & 1) * 4)));
                    }
                }
            if (!meta8) {  // ab 1.73: 4 Bit je Block -> ein Byte je Block
                std::vector<uint8_t> m8(size_t(Chunk::META_BYTES), 0);
                for (int i = 0; i < Chunk::SIZE; ++i) m8[size_t(i)] = uint8_t((s.meta[size_t(i >> 1)] >> ((i & 1) * 4)) & 15);
                s.meta.swap(m8);
            }
            // ab 1.82: Schwefeltiefe aus 1.81 neu erzeugen. ab 1.85 bleiben gespeicherte Chunks der Schwefeltiefe immer erhalten,
            // auch wenn sich das Gelände geändert hat (vorher wurden sie mit 1.83 und 1.84 noch einmal verworfen)
            if (!sd181ok && int(s.cx) * CX >= sulfur::OW_EDGE) continue;
            for (int i = 0; i < Chunk::SIZE; ++i)  // entfernte Blöcke (Eisenblock aus 1.24) verschwinden
                if (s.data[size_t(i)] == CACTUS) s.data[size_t(i)] = AIR;  // ab 1.48 Kakteen (die frühere Eisenblock-ID ist ab 1.63 der Geleeblock)
            if (!rw189) { migrate182(s.data.data(), s.meta.data()); migrate189(s.data.data()); }  // ab 1.89 nur für ältere Spielstände
            std::vector<uint8_t> rec;
            encodeRaw(s.cx, s.cz, s.data.data(), s.meta.data(), rec);
            rec.shrink_to_fit();
            list.push_back({key(s.cx, s.cz), std::move(rec)});
        }
        for (auto& kv : list) {
            auto it = chunks_.find(kv.first);
            if (it != chunks_.end()) {  // schon geladen (nur in Prüfungen): gleich hineinschreiben
                Chunk& c = *it->second;
                parked_[kv.first] = std::move(kv.second);
                if (unpark(kv.first, c)) { c.scanLights(); c.markAll(); markAround(c.cx, c.cz); }
            } else {
                parked_[kv.first] = std::move(kv.second);
                saveCache_.erase(kv.first);
            }
        }
        return true;
    }

    // ab 1.59: Verbindungen von Zaun/Scheibe und Form (lokal 0..1) für Auswahl und Anvisieren, auch für kleine Blöcke
    int connAt(int x, int y, int z, uint8_t b) const {
        return connMask(b, x, y, z, [&](int a, int b2, int c) { return get(a, b2, c); }, [&](int a, int b2, int c) { return int(getMeta(a, b2, c)); });
    }
    bool shapeAt(int x, int y, int z, uint8_t b, Box& o) const {
        Box bx[5];
        if (isFence(b)) { o = unionBoxes(bx, fenceBoxes(connAt(x, y, z, b), bx, false)); o.y0 = 0.f; o.y1 = 1.f; return true; }
        if (isGate(b)) { o = unionBoxes(bx, gateBoxes(getMeta(x, y, z), bx, false)); return true; }
        if (isFurniture(b)) {  // ab 1.69 Möbel und Sägetisch
            Box pb[6];
            const int n = furn::collision(isFurnB(b) ? furnKind(b) : int(FK_SAWTABLE), getMeta(x, y, z), pb);
            o = unionBoxes(pb, n);
            return true;
        }
        if (isPane(b)) {
            PanePart pp[6];
            Box pb[6];
            const int n = isFreePane(b) ? paneFreeParts(paneSegMask(b, getMeta(x, y, z)), pp) : paneParts(connAt(x, y, z, b), getMeta(x, y, z), pp);
            for (int i = 0; i < n; ++i) pb[i] = pp[i].b;
            o = unionBoxes(pb, n);
            return true;
        }
        return smallShape(b, o, getMeta(x, y, z));
    }
    // ab 1.73: Form einer Treppe (gerade oder Ecke, siehe stairShapeAt) und ihre Quader
    int stairShapeHere(int x, int y, int z, int meta) const {
        return stairShapeAt(x, y, z, meta, [this](int a, int b, int c) { return get(a, b, c); }, [this](int a, int b, int c) { return int(getMeta(a, b, c)); });
    }
    int stairBoxesAt(int x, int y, int z, Box out[3]) const {
        const int m = getMeta(x, y, z);
        return stairShapeBoxes(m, stairShapeHere(x, y, z, m), out);
    }
    // Kollisionsquader (lokal) von Zaun, Tor und Scheibe; -1 = kein solcher Block
    int connCollision(int x, int y, int z, uint8_t b, Box out[6]) const {  // ab 1.69 bis zu 6 Quader (freie Scheiben)
        if (isFence(b)) return fenceBoxes(connAt(x, y, z, b), out, true);
        if (isGate(b)) return gateOpen(getMeta(x, y, z)) ? 0 : gateBoxes(getMeta(x, y, z), out, true);
        if (isFurniture(b)) return furn::collision(isFurnB(b) ? furnKind(b) : int(FK_SAWTABLE), getMeta(x, y, z), out);  // ab 1.69
        if (isPane(b)) {
            PanePart pp[6];
            const int n = isFreePane(b) ? paneFreeParts(paneSegMask(b, getMeta(x, y, z)), pp) : paneParts(connAt(x, y, z, b), getMeta(x, y, z), pp);
            for (int i = 0; i < n; ++i) out[i] = pp[i].b;
            return n;
        }
        return -1;
    }

    // Strahl durch die Voxel (Amanatides & Woo). Richtung muss normiert sein.
    RayHit raycast(float ox, float oy, float oz,
                   float dx, float dy, float dz, float maxDist) const {
        const float INF = std::numeric_limits<float>::infinity();
        RayHit r;
        int x = (int)std::floor(ox), y = (int)std::floor(oy), z = (int)std::floor(oz);
        int sx = dx > 0 ? 1 : -1, sy = dy > 0 ? 1 : -1, sz = dz > 0 ? 1 : -1;
        float tdx = dx != 0 ? std::fabs(1.f / dx) : INF;
        float tdy = dy != 0 ? std::fabs(1.f / dy) : INF;
        float tdz = dz != 0 ? std::fabs(1.f / dz) : INF;
        float tmx = dx != 0 ? (dx > 0 ? (x + 1 - ox) : (ox - x)) * tdx : INF;
        float tmy = dy != 0 ? (dy > 0 ? (y + 1 - oy) : (oy - y)) * tdy : INF;
        float tmz = dz != 0 ? (dz > 0 ? (z + 1 - oz) : (oz - z)) * tdz : INF;
        int nx = 0, ny = 0, nz = 0;
        float t = 0;
        while (t <= maxDist) {
            uint8_t hb = get(x, y, z);
            if (isLiquid(hb) && r.nliq < 6) { r.liq[r.nliq][0] = x; r.liq[r.nliq][1] = y; r.liq[r.nliq][2] = z; ++r.nliq; }
            Box sb;
            if (hb != AIR && !isLiquid(hb) && shapeAt(x, y, z, hb, sb)) {  // kleiner Block: nur getroffen, wenn der Strahl seine Form schneidet
                const float bmin[3] = {x + sb.x0, y + sb.y0, z + sb.z0}, bmax[3] = {x + sb.x1, y + sb.y1, z + sb.z1};
                const float o[3] = {ox, oy, oz}, dv[3] = {dx, dy, dz};
                float t0 = 0.f, t1 = maxDist;
                int ax0 = -1;  // Achse, über die der Strahl in die Form eintritt
                for (int a = 0; a < 3 && t0 <= t1; ++a) {
                    if (std::fabs(dv[a]) < 1e-8f) { if (o[a] < bmin[a] || o[a] > bmax[a]) t1 = -1.f; continue; }
                    float ta = (bmin[a] - o[a]) / dv[a], tb = (bmax[a] - o[a]) / dv[a];
                    if (ta > tb) std::swap(ta, tb);
                    if (ta > t0) { t0 = ta; ax0 = a; }
                    t1 = std::min(t1, tb);
                }
                if (t0 <= t1) r.fy = std::min(1.f, std::max(0.f, oy + dy * t0 - float(y)));
                if (t0 > t1) hb = AIR;  // daneben: weiter durch die Zelle
                else if (isSlab(hb) && ax0 >= 0) {  // ab 1.53 Stufe: getroffene Fläche der Hälfte (auch die innere), nicht die Zellwand
                    nx = ny = nz = 0;
                    (ax0 == 0 ? nx : ax0 == 1 ? ny : nz) = dv[ax0] > 0 ? -1 : 1;
                }
            }
#ifdef DVH_OKTA
            float tIn = t;
            // Stumpfhollow: Der Block ist als abgestumpftes Oktaeder gezeichnet. Geht der Strahl nur durch eine abgeschnittene Ecke
            // seines Würfels, trifft er ihn nicht und läuft weiter.
            if (hb != AIR && g_oktaShaped && g_oktaShaped(hb) && g_oktaR.load(std::memory_order_relaxed) > 0 &&
                !okta::rayHitsCell(ox, oy, oz, dx, dy, dz, x, y, z, t, std::min(std::min(tmx, tmy), std::min(tmz, maxDist)), tIn)) hb = AIR;
#else
            const float tIn = t;
#endif
            if (hb != AIR && !isLiquid(hb) && hb != SULFUR_MIST_B) {  // Wasser und Lava sind nicht anwählbar (ab 1.81 auch das Schwefelloch)
                if (!shapeAt(x, y, z, hb, sb)) r.fy = std::min(1.f, std::max(0.f, oy + dy * tIn - float(y)));
                r.hit = true; r.x = x; r.y = y; r.z = z;
                r.nx = nx; r.ny = ny; r.nz = nz;
                return r;
            }
            if (tmx < tmy && tmx < tmz) { x += sx; t = tmx; tmx += tdx; nx = -sx; ny = nz = 0; }
            else if (tmy < tmz)         { y += sy; t = tmy; tmy += tdy; ny = -sy; nx = nz = 0; }
            else                        { z += sz; t = tmz; tmz += tdz; nz = -sz; nx = ny = 0; }
        }
        return r;
    }

    // ---------- Fließende Lava (alle 1,5 s ein Schritt, höchstens 3 Blöcke weit) ----------
    // Lava fällt nach unten; liegt sie auf festem Grund, breitet sie sich zur Seite aus (jede Stufe einen Block weiter).
    // Fließende Lava ohne Nachschub (keine Quelle/höhere Stufe daneben, nichts von oben) weicht Schritt für Schritt zurück.
    // Trifft Lava auf Wasser, wird daraus Stein. Nur in geladenen Chunks.
    // Liefert true, wenn sich in diesem Schritt etwas verändert hat.
    bool tickLava(float dt) {
        lavaClock_ += dt;
        if (lavaClock_ < LAVA_TICK) return false;
        lavaClock_ = 0.f;
        if (lavaNext_.empty()) return false;
        std::vector<std::array<int, 3>> cur;
        cur.swap(lavaNext_);
        std::sort(cur.begin(), cur.end());
        cur.erase(std::unique(cur.begin(), cur.end()), cur.end());
        const size_t MAXN = 4096;  // Obergrenze je Schritt, der Rest kommt im nächsten dran
        if (cur.size() > MAXN) { lavaNext_.insert(lavaNext_.end(), cur.begin() + MAXN, cur.end()); cur.resize(MAXN); }
        bool changed = false;
        for (auto& p : cur) changed |= lavaStep(p[0], p[1], p[2]);
        return changed;
    }

    // ---------- ab 1.68: fließendes Wasser (wie Lava, aber alle 0,5 s ein Schritt) ----------
    // Wasser hat keine eigenen Block-IDs für die Fließstufen mehr frei: die Stufe steht im Blockzustand (0 = Quelle, wie alle
    // Wasser aus der Weltentstehung; 1..3 = fließend). Es fällt nach unten, breitet sich auf festem Grund bis zu 3 Blöcke weit
    // aus und weicht ohne Nachschub zurück. Trifft es auf Lava, wird diese zu Stein.
    bool tickWater(float dt) {
        waterClock_ += dt;
        if (waterClock_ < (finiteWater_ ? FW_TICK : WATER_TICK)) return false;
        waterClock_ = 0.f;
        if (finiteWater_) return fwTick();  // ab 2.20 Welt-Einstellung WASSER: REALISTISCH
        if (waterNext_.empty()) return false;
        std::vector<std::array<int, 3>> cur;
        cur.swap(waterNext_);
        std::sort(cur.begin(), cur.end());
        cur.erase(std::unique(cur.begin(), cur.end()), cur.end());
        const size_t MAXN = 4096;
        if (cur.size() > MAXN) { waterNext_.insert(waterNext_.end(), cur.begin() + MAXN, cur.end()); cur.resize(MAXN); }
        bool changed = false;
        for (auto& p : cur) changed |= waterStep(p[0], p[1], p[2]);
        return changed;
    }
    int waterLevel(int x, int y, int z) const { return get(x, y, z) == WATER ? int(getMeta(x, y, z)) : -1; }  // -1 = kein Wasser
    int fluidLevel(uint8_t f, int x, int y, int z) const { return get(x, y, z) == f ? int(getMeta(x, y, z)) : -1; }  // ab 1.69 (Wasser, Erdöl)
    size_t waterPending() const { return waterNext_.size(); }
    // ---------- ab 2.20: Wasser mit Menge (Welt-Einstellung WASSER: REALISTISCH; die Regeln stehen bei fwTick) ----------
    void setFiniteWater(bool on) { finiteWater_ = on; }
    std::vector<std::array<int, 3>> fwSplashes;  // ab 2.21: hier ist in diesem Schritt Wasser aufgetroffen (für die Wellen; das Spiel leert die Liste)
    bool finiteWater() const { return finiteWater_; }
    // Menge der Flüssigkeit f in einer Zelle in Achteln (0 = keine)
    int fwVol(uint8_t f, int x, int y, int z) const { return get(x, y, z) == f ? FW_FULL - std::min(7, int(getMeta(x, y, z))) : 0; }
    // Höhe der Oberfläche in einer Zelle (0 = keine Flüssigkeit, 1 = Flüssigkeit auch darüber): fürs Schwimmen
    float fluidTop(int x, int y, int z) const {
        const uint8_t f = get(x, y, z);
        if (!isWaterLike(f)) return 0.f;
        if (get(x, y + 1, z) == f) return 1.f;
        const int m = getMeta(x, y, z);
        return finiteWater_ ? 0.9f * float(FW_FULL - std::min(7, m)) / float(FW_FULL) : 0.9f - 0.2f * float(std::min(3, m));
    }

    // Chunks weit weg vom Spieler freigeben. Unveränderte werden bei Bedarf identisch neu erzeugt. ab 1.99 werden auch vom Spieler
    // veränderte freigegeben (zwei Chunks weiter draußen, damit es am Rand nicht hin und her geht): ihr Inhalt wird so kodiert wie
    // im Spielstand (lauflängenkodiert, meist wenige KB statt 32 KB und mehr) und ausgelagert; kommt man zurück, wird der Chunk
    // erzeugt und mit dem gespeicherten Inhalt überschrieben. Der Spielstand schreibt ausgelagerte Chunks unverändert mit.
    static constexpr int PARK_MARGIN = 2;
    int unloadFar(int pcx, int pcz, int keepR) { return unloadFar(pcx, pcz, keepR, [](int, int) { return false; }); }
    // ab 2.03: keep(cx, cz) = true hält einen Chunk zusätzlich (Gastgeber im Mehrspieler: Umgebung der Mitspieler)
    template <class K> int unloadFar(int pcx, int pcz, int keepR, K keep) {
        int n = 0;
        for (auto it = chunks_.begin(); it != chunks_.end();) {
            const Chunk& c = *it->second;
            if (keep(c.cx, c.cz)) { ++it; continue; }
            // ab 1.97 kreisförmig wie das Laden (vorher ein Quadrat: in den Ecken blieben Chunks liegen)
            const int64_t dx = int64_t(c.cx) - pcx, dz = int64_t(c.cz) - pcz;
            const int64_t r = c.edited ? int64_t(keepR) + PARK_MARGIN : int64_t(keepR);
            if (dx * dx + dz * dz > r * r + r) {
                const int cx = c.cx, cz = c.cz;
                if (c.edited) park(it->first, c);
                it = chunks_.erase(it);
                markDirty(cx - 1, cz); markDirty(cx + 1, cz); markDirty(cx, cz - 1); markDirty(cx, cz + 1);
                ++n;
            } else {
                ++it;
            }
        }
        return n;
    }
    size_t loadedCount() const { return chunks_.size(); }
    size_t parkedCount() const { return parked_.size(); }  // ab 1.99
    size_t parkedBytes() const { size_t b = 0; for (const auto& kv : parked_) b += kv.second.size(); return b; }
    bool isParked(int cx, int cz) const { return parked_.count(key(cx, cz)) != 0; }
    size_t metaChunkCount() const { size_t n = 0; for (const auto& kv : chunks_) if (kv.second->hasMeta()) ++n; return n; }  // ab 1.96
    void markAllChunks() { for (auto& kv : chunks_) kv.second->markAll(); }  // ab 1.67: alles neu bauen (z. B. Leistungsmodus)

    // Welt neu beginnen (anderer Seed); alle erzeugten Chunks werden verworfen
    void reset(uint32_t seed) { *this = World(seed); }
    void setTerrain(int t) { gen_.setTerrain(t); }
    // ab 1.85: Oberwelt bzw. Schwefeltiefe (eigene Welt); 0 = nach x (Werkzeuge und ältere Prüfungen)
    void setWorldMode(int m) { gen_.setWorldMode(m); }
    int worldMode() const { return gen_.worldMode(); }
    bool isSulfurWorld() const { return gen_.worldMode() == wgen::Gen::WM_SULFUR; }
    fortress::Hall fortressHall(int x, int z) const { return gen_.fortressHall(x, z); }  // ab 1.85 Halle der Basaltfestung bei (x, z)
    // ab 1.85: Chunks, für die pred(cx) gilt, in eine andere Welt verschieben (alte Spielstände: die Schwefeltiefe lag in derselben Welt)
    template <class P> int moveChunksTo(World& dst, P pred) {
        int n = 0;
        for (auto it = chunks_.begin(); it != chunks_.end();) {
            if (pred(it->second->cx)) { dst.chunks_[it->first] = std::move(it->second); it = chunks_.erase(it); ++n; }
            else ++it;
        }
        for (auto it = parked_.begin(); it != parked_.end();) {  // ab 2.01 auch ausgelagerte
            if (pred(int(it->first >> 32))) { dst.parked_[it->first] = std::move(it->second); it = parked_.erase(it); ++n; }
            else ++it;
        }
        return n;
    }  // ab 1.64: Geländestand der Welt (0 bis 1.62, 1 = Berge (1.63), 2 = breitere Flüsse (1.64))
    int terrain() const { return gen_.terrain(); }
    bool lavaLakeReal(const lavafeat::Lake& L) const { return gen_.lavaLakeReal(L); }  // ab 1.94
    bool mountains() const { return gen_.mountains(); }

    // Startpunkt: von (0,0) nach außen suchen, bis eine Stelle mit Gras, Sand oder Schnee oben über dem Meeresspiegel liegt
    // (Ozeane und Wälder werden übersprungen). Die Suche läuft in Schritten, damit die App dabei nicht einfriert.
    struct SpawnSearch {
        int ring = 0, idx = 0;
        std::vector<std::pair<int, int>> cells;  // Chunks des aktuellen Rings
        double best = 1e18;
        bool found = false, done = false;
        int sx = 8, sy = SEA_LEVEL + 2, sz = 8;
        // ab 1.47: Suche um einen Mittelpunkt (Chunk ocx/ocz, Block tx/tz) und nur in einem bestimmten Biom (-1 = egal)
        int biome = -1, ocx = 0, ocz = 0, tx = 0, tz = 0;
    };

    // ab 1.47: Start-Biom suchen, ohne Chunks zu erzeugen (nur das Biom-Rauschen): Ringe auf einem 48er-Raster um 0/0,
    // bevorzugt eine Stelle, deren Umgebung (40 Blöcke in alle vier Richtungen) dasselbe Biom hat.
    struct BiomeFind {
        int biome = 0, ring = 0, idx = 0;
        bool done = false, found = false, edgeFound = false;
        int x = 0, z = 0, ex = 0, ez = 0;  // Treffer im Inneren bzw. erster Treffer am Rand
    };
    static constexpr int BIOME_STEP = 48, BIOME_RINGS = 110;  // bis etwa 5000 Blöcke weit
    static constexpr int BIOME_LAND = -2;  // ab 1.90: beliebiges Biom außer Ozean
    wgen::Biome biomeAt(int x, int z) const { return gen_.biomeAt(x, z); }
    template <class Fn> void caveFeaturesNear(int x0, int z0, int x1, int z1, Fn fn) const { gen_.caveFeaturesNear(x0, z0, x1, z1, fn); }  // ab 1.75
    bool findBiomeStep(BiomeFind& f, int maxPoints) {
        for (int n = 0; n < maxPoints && !f.done; ++n) {
            const int r = f.ring, side = 2 * r + 1, cnt = r == 0 ? 1 : 4 * (side - 1);
            int i = 0, j = 0;  // Punkt idx auf dem Rand des Quadrats mit Radius r
            if (r > 0) {
                const int k = f.idx, s = side - 1;
                if (k < s) { i = -r + k; j = -r; }
                else if (k < 2 * s) { i = r; j = -r + (k - s); }
                else if (k < 3 * s) { i = r - (k - 2 * s); j = r; }
                else { i = -r; j = r - (k - 3 * s); }
            }
            const int x = i * BIOME_STEP, z = j * BIOME_STEP;
            // ab 1.90: biome == BIOME_LAND sucht nur Land, also irgendein Biom außer dem Ozean (zufälliges Start-Biom)
            auto ok = [&](int qx, int qz) { const int b = int(biomeAt(qx, qz)); return f.biome == BIOME_LAND ? b != int(wgen::OCEAN) : b == f.biome; };
            if (ok(x, z)) {
                const int D = f.biome == BIOME_LAND ? 120 : 40;  // Land: nicht direkt am Ozean
                const bool inner = ok(x + D, z) && ok(x - D, z) && ok(x, z + D) && ok(x, z - D);
                if (inner) { f.x = x; f.z = z; f.found = true; f.done = true; break; }
                if (!f.edgeFound) { f.edgeFound = true; f.ex = x; f.ez = z; }
            }
            if (++f.idx >= cnt) {
                f.idx = 0;
                if (++f.ring > BIOME_RINGS) {  // nichts im Inneren gefunden: notfalls der erste Randtreffer
                    f.done = true;
                    if (f.edgeFound) { f.found = true; f.x = f.ex; f.z = f.ez; }
                }
            }
        }
        return f.done;
    }

    // Prüft höchstens maxChunks Chunks weiter; true, wenn die Suche fertig ist (gefunden oder aufgegeben)
    bool findSpawnStep(SpawnSearch& s, int maxChunks) {
        for (int n = 0; n < maxChunks && !s.done; ++n) {
            if (s.cells.empty()) {
                s.idx = 0;
                for (int dcx = -s.ring; dcx <= s.ring; ++dcx)
                    for (int dcz = -s.ring; dcz <= s.ring; ++dcz)
                        if (std::max(std::abs(dcx), std::abs(dcz)) == s.ring) s.cells.push_back({dcx, dcz});
            }
            const int dcx = s.ocx + s.cells[s.idx].first, dcz = s.ocz + s.cells[s.idx].second;
            Chunk& c = chunk(dcx, dcz);
            for (int lz = 2; lz < CZ; lz += 4)
                for (int lx = 2; lx < CX; lx += 4) {
                    int top = -1;
                    for (int y = CY - 1; y >= 0; --y)
                        if (c.get(lx, y, lz) != AIR) { top = y; break; }
                    if (top < SEA_LEVEL + 1 || top > ROCK_Y) continue;
                    uint8_t b = c.get(lx, top, lz);
                    if (b != GRASS && b != SAND && b != SNOW) continue;
                    if (c.get(lx, top + 1, lz) != AIR || c.get(lx, top + 2, lz) != AIR) continue;
                    int wx = dcx * CX + lx, wz = dcz * CZ + lz;
                    if (s.biome >= 0 && int(biomeAt(wx, wz)) != s.biome) continue;
                    double d = double(wx - s.tx) * (wx - s.tx) + double(wz - s.tz) * (wz - s.tz);
                    if (d < s.best) { s.best = d; s.sx = wx; s.sy = top + 1; s.sz = wz; s.found = true; }
                }
            if (++s.idx >= int(s.cells.size())) {  // Ring fertig
                s.cells.clear();
                s.idx = 0;
                if (s.found || ++s.ring > 24) s.done = true;
            }
        }
        return s.done;
    }

    bool findSpawn(int& sx, int& sy, int& sz) {
        SpawnSearch s;
        while (!findSpawnStep(s, 64)) {}
        if (s.found) { sx = s.sx; sy = s.sy; sz = s.sz; }
        return s.found;
    }

private:
    static constexpr float LAVA_TICK = 1.5f;

    bool lavaStep(int x, int y, int z) {
        uint8_t b = get(x, y, z);
        if (!isLava(b) || !loaded(x, z)) return false;
        bool changed = false;
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int lv = lavaLevel(b);
        if (lv > 0) {  // fließende Lava: Stufe aus der Umgebung neu bestimmen
            int want = 99;
            if (isLava(get(x, y + 1, z))) want = 1;  // von oben gespeist (fallende Lava)
            for (auto& d : H4) {
                uint8_t n = get(x + d[0], y, z + d[1]);
                if (isLava(n)) want = std::min(want, lavaLevel(n) + 1);
            }
            if (want > 3) { set(x, y, z, AIR); return true; }  // kein Nachschub: zurückweichen
            if (want != lv) { set(x, y, z, uint8_t(LAVA + want)); lv = want; changed = true; }
        }
        // nach unten fallen
        if (y > 0) {
            uint8_t below = get(x, y - 1, z);
            if (below == AIR || (isLava(below) && lavaLevel(below) > 1)) {
                set(x, y - 1, z, LAVA_FLOW1);
                return true;
            }
            if (below == WATER || below == OIL) { set(x, y - 1, z, STONE); return true; }
            if (below == SUD) { set(x, y - 1, z, BASALT_B); return true; }  // ab 1.81: Lava auf Schwefelsud wird Basalt
            if (isTorch(below) || isSaplingB(below)) { set(x, y - 1, z, LAVA_FLOW1); return true; }  // verbrennt
            if (isLava(below)) return changed;  // liegt auf Lava: nicht zur Seite ausbreiten
        }
        // zur Seite ausbreiten
        if (lv >= 3) return changed;
        const uint8_t next = uint8_t(LAVA + lv + 1);
        for (auto& d : H4) {
            const int nx = x + d[0], nz = z + d[1];
            if (!loaded(nx, nz)) continue;
            uint8_t n = get(nx, y, nz);
            if (n == AIR || isTorch(n) || isSaplingB(n) || (isLava(n) && lavaLevel(n) > lv + 1)) {
                set(nx, y, nz, next);
                changed = true;
            } else if (n == WATER || n == OIL || n == SUD) {
                set(nx, y, nz, n == SUD ? uint8_t(BASALT_B) : uint8_t(STONE));  // ab 1.81 Schwefelsud: Basalt
                changed = true;
            }
        }
        return changed;
    }

    static constexpr float WATER_TICK = 0.5f;
    static constexpr int WATER_MAX = 3;  // so weit wie Lava
    void setFluid(uint8_t f, int x, int y, int z, int lv) { set(x, y, z, f, uint8_t(lv)); waterNext_.push_back({x, y, z}); }
    static bool waterCanFill(uint8_t b) { return b == AIR || b == WILD_GRASS; }
    // Wasser und (ab 1.69) Erdöl: gleiche Regeln. Treffen sie auf Lava, wird daraus Stein; untereinander mischen sie sich nicht.
    bool waterStep(int x, int y, int z) {
        const uint8_t f = get(x, y, z);
        if (!isFlowLiquid(f) || !loaded(x, z)) return false;  // ab 1.81 auch Schwefelsud
        bool changed = false;
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int lv = getMeta(x, y, z);
        if (lv > 0) {  // fließend: Stufe aus der Umgebung neu bestimmen
            int want = 99;
            if (get(x, y + 1, z) == f) want = 1;  // von oben gespeist (fallend)
            for (auto& d : H4) {
                const int nl = fluidLevel(f, x + d[0], y, z + d[1]);
                if (nl >= 0) want = std::min(want, nl + 1);
            }
            if (want > WATER_MAX) { set(x, y, z, AIR); return true; }  // kein Nachschub: zurückweichen
            if (want != lv) { set(x, y, z, f, uint8_t(want)); lv = want; changed = true; }
        }
        if (y > 0) {  // nach unten fallen
            const uint8_t below = get(x, y - 1, z);
            const int bl = fluidLevel(f, x, y - 1, z);
            if (waterCanFill(below) || bl > 1) { setFluid(f, x, y - 1, z, 1); return true; }
            if (isLava(below)) { set(x, y - 1, z, f == SUD ? uint8_t(BASALT_B) : uint8_t(STONE)); return true; }
            if (bl >= 0 || isFlowLiquid(below)) return changed;  // liegt auf Flüssigkeit: nicht zur Seite ausbreiten
        }
        if (lv >= WATER_MAX) return changed;
        for (auto& d : H4) {
            const int nx = x + d[0], nz = z + d[1];
            if (!loaded(nx, nz)) continue;
            const uint8_t n = get(nx, y, nz);
            const int nl = fluidLevel(f, nx, y, nz);
            if (waterCanFill(n) || nl > lv + 1) { setFluid(f, nx, y, nz, lv + 1); changed = true; }
            else if (isLava(n)) { set(nx, y, nz, f == SUD ? uint8_t(BASALT_B) : uint8_t(STONE)); changed = true; }
        }
        return changed;
    }

    // ---------- ab 2.20: Wasser mit Menge (Welt-Einstellung WASSER: REALISTISCH) ----------
    // Jede Zelle mit Wasser (ebenso Erdöl und Schwefelsud) hält 1 bis 8 Achtel eines Blocks. Die Menge steht im Blockzustand
    // (0 = voll, wie alles Wasser aus der Weltentstehung; 7 = ein Achtel) und geht beim Fließen nicht verloren:
    //  * Wasser fällt, solange darunter Platz ist (ein Block je Schritt), und sammelt sich von unten nach oben.
    //  * Auf festem Grund oder vollem Wasser gleicht es sich mit den Nachbarn aus (bis auf ein Achtel Unterschied), läuft über
    //    Kanten ab, und der letzte Rest eines Rinnsals findet eine Kante in der Nähe.
    //  * Becken: Die Oberfläche eines zusammenhängenden Gewässers wird nach jeder Bewegung eingeebnet (fwLevelPools). Öffnet
    //    man die Wand eines Teichs, läuft er aus, sein Spiegel sinkt, und unten füllt sich, was tiefer liegt.
    //  * Gewässer mit mehr als FW_POOL Zellen Oberfläche (Meer, große Seen) gelten als unerschöpflich.
    //  * Ein letzter dünner Film auf festem Grund trocknet nach einiger Zeit weg.
    // Wasser aus der Weltentstehung, das schon an Luft grenzt (eine Höhle schneidet einen See an), bleibt stehen, bis sich
    // daneben etwas ändert: sonst liefen beim Laden einer Welt überall Seen in die Höhlen (siehe wakeFluids).
    static constexpr float FW_TICK = 0.25f;
    static constexpr int FW_FULL = 8;
    static constexpr size_t FW_POOL = 4096;
    bool finiteWater_ = false;
    bool quietFluid_ = false;  // gerade läuft ein Schritt des Wassers mit Menge (siehe set)
    std::vector<std::array<int, 3>> fwChanged_, fwOutlets_, fwFilms_, fwPool_;
    std::vector<int> fwVols_, fwOrder_;
    std::unordered_set<uint64_t> fwSeen_;
    uint32_t fwRand_ = 0x9E3779B9u;
    uint32_t fwTickNo_ = 0;  // (wechselt die Reihenfolge von Schritt zu Schritt: das Wasser breitet sich so nach allen Seiten gleich aus)
    uint32_t fwRnd() { fwRand_ ^= fwRand_ << 13; fwRand_ ^= fwRand_ >> 17; fwRand_ ^= fwRand_ << 5; return fwRand_; }
    static uint64_t fwKey(int x, int y, int z) { return (uint64_t(uint32_t(x) & 0x3FFFFFFu) << 34) | (uint64_t(uint32_t(z) & 0x3FFFFFFu) << 8) | uint64_t(uint32_t(y) & 0xFFu); }
    void fwPut(uint8_t f, int x, int y, int z, int vol) {
        if (vol <= 0) set(x, y, z, AIR);
        else set(x, y, z, f, uint8_t(FW_FULL - std::min(vol, FW_FULL)));
        fwChanged_.push_back({x, y, z});
    }
    // In diese freie Zelle fiele Wasser weiter nach unten (kein Boden, oder Wasser darunter mit Platz)
    bool fwDrop(uint8_t f, int x, int y, int z) const {
        if (y <= 0) return false;
        const uint8_t b = get(x, y - 1, z);
        return waterCanFill(b) || (b == f && fwVol(f, x, y - 1, z) < FW_FULL);
    }
    // Der Rest eines Rinnsals (ein Achtel): die nächste Kante über höchstens 4 freie Zellen suchen. Liefert die Richtung des
    // ersten Schritts (0..3 wie H4) oder -1.
    int fwCreepDir(uint8_t f, int x, int y, int z) const {
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int8_t first[9][9];
        std::memset(first, -1, sizeof first);
        struct Q { int8_t dx, dz, d; } q[81];
        int qh = 0, qt = 0;
        first[4][4] = 4;
        q[qt++] = Q{0, 0, 0};
        while (qh < qt) {
            const Q c = q[qh++];
            if (c.d >= 4) continue;
            for (int k = 0; k < 4; ++k) {
                const int dx = c.dx + H4[k][0], dz = c.dz + H4[k][1];
                if (dx < -4 || dx > 4 || dz < -4 || dz > 4 || first[dx + 4][dz + 4] >= 0) continue;
                const int nx = x + dx, nz = z + dz;
                if (!loaded(nx, nz) || !waterCanFill(get(nx, y, nz))) continue;
                const int8_t fs = c.d == 0 ? int8_t(k) : first[c.dx + 4][c.dz + 4];
                first[dx + 4][dz + 4] = fs;
                if (fwDrop(f, nx, y, nz)) return fs;
                q[qt++] = Q{int8_t(dx), int8_t(dz), int8_t(c.d + 1)};
            }
        }
        return -1;
    }
    bool fwStep(int x, int y, int z) {
        const uint8_t f = get(x, y, z);
        if (!isFlowLiquid(f) || !loaded(x, z)) return false;
        const int vIn = FW_FULL - std::min(7, int(getMeta(x, y, z)));
        int v = vIn;
        bool changed = false, onFluid = false;
        if (y > 0) {  // 1. fallen
            const uint8_t below = get(x, y - 1, z);
            if (isLava(below)) { set(x, y - 1, z, f == SUD ? uint8_t(BASALT_B) : uint8_t(STONE)); return true; }
            if (waterCanFill(below)) {  // alles einen Block tiefer
                fwPut(f, x, y, z, 0);
                fwPut(f, x, y - 1, z, v);
                if (fwSplashes.size() < 64 && !waterCanFill(get(x, y - 2, z))) fwSplashes.push_back({x, y - 1, z});  // aufgetroffen
                return true;
            }
            if (below == f) {
                onFluid = true;
                const int vb = fwVol(f, x, y - 1, z);
                if (vb < FW_FULL) {
                    const int t = std::min(v, FW_FULL - vb);
                    fwPut(f, x, y - 1, z, vb + t);
                    if (fwSplashes.size() < 64) fwSplashes.push_back({x, y - 1, z});
                    v -= t;
                    if (v == 0) { fwPut(f, x, y, z, 0); return true; }
                    changed = true;
                }
            }
        }
        // 2. zur Seite
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int nv[4] = {0, 0, 0, 0}, nv0[4];
        bool open[4] = {false, false, false, false}, spill[4] = {false, false, false, false};
        for (int k = 0; k < 4; ++k) {
            const int nx = x + H4[k][0], nz = z + H4[k][1];
            if (!loaded(nx, nz)) continue;
            const uint8_t n = get(nx, y, nz);
            if (isLava(n)) { set(nx, y, nz, f == SUD ? uint8_t(BASALT_B) : uint8_t(STONE)); changed = true; continue; }
            if (waterCanFill(n)) { open[k] = true; spill[k] = fwDrop(f, nx, y, nz); }
            else if (n == f) { open[k] = true; nv[k] = FW_FULL - std::min(7, int(getMeta(nx, y, nz))); }
        }
        for (int k = 0; k < 4; ++k) nv0[k] = nv[k];
        const int vSide = v;
        // (bei gleichen Nachbarn beginnt die Verteilung jedes Mal mit einer anderen Seite)
        const int o = int((uint32_t(x) * 7u + uint32_t(z) * 13u + uint32_t(y) * 3u + fwTickNo_) & 3u);
        // a) über eine Kante: alles, was da ist (bei mehreren Kanten geteilt)
        int edges = 0;
        for (int k = 0; k < 4; ++k) edges += spill[k] ? 1 : 0;
        for (int i = 0; i < 4 && v > 0 && edges > 0; ++i) {
            const int k = (i + o) & 3;
            if (spill[k]) { const int t = (v + edges - 1) / edges; nv[k] += t; v -= t; --edges; }
        }
        if (v != vSide) fwOutlets_.push_back({x, y, z});
        // b) angleichen: solange ein Nachbar mindestens zwei Achtel niedriger steht, bekommt der niedrigste eins. Liegt die Zelle
        // unter dem Spiegel (Wasser darüber), drückt das Wasser von oben nach: der Nachbar läuft voll, die Zelle selbst bleibt
        // voll, und es fehlt oben an der Oberfläche ihrer Säule (je Schritt höchstens deren oberste Zelle).
        const bool head = v > 0 && get(x, y + 1, z) == f;
        int topY = y, topV = 0, topV0 = 0;
        if (head) {
            topY = y + 1;
            while (topY + 1 < CY && get(x, topY + 1, z) == f) ++topY;
            topV = topV0 = fwVol(f, x, topY, z);
        }
        for (;;) {
            int best = -1;
            for (int i = 0; i < 4; ++i) {
                const int k = (i + o) & 3;
                if (open[k] && !spill[k] && nv[k] < FW_FULL && (best < 0 || nv[k] < nv[best])) best = k;
            }
            if (best < 0) break;
            if (head) { if (topV <= 0) break; ++nv[best]; --topV; }
            else { if (v - nv[best] < 2) break; ++nv[best]; --v; }
        }
        if (topV != topV0) { fwPut(f, x, topY, z, topV); changed = true; }
        // c) der letzte Rest auf festem Grund sucht eine Kante in der Nähe; findet er keine, ist er ein Film, der wegtrocknet
        if (v == 1 && vSide == 1 && !onFluid) {
            const int k = fwCreepDir(f, x, y, z);
            if (k >= 0 && open[k] && nv[k] == 0) { nv[k] = 1; v = 0; }
            else fwFilms_.push_back({x, y, z});
        }
        for (int k = 0; k < 4; ++k)
            if (nv[k] != nv0[k]) { fwPut(f, x + H4[k][0], y, z + H4[k][1], nv[k]); changed = true; }
        if (v != vIn) { fwPut(f, x, y, z, v); changed = true; }
        return changed;
    }
    // Gehört die Zelle zur Ebene eines Beckens? 1 = Oberfläche (Wasser ohne Wasser darüber), 2 = frei über vollem Wasser
    // (dorthin kann sich die Ebene ausbreiten), 0 = nein
    int fwBasinCell(uint8_t f, int x, int y, int z) const {
        const uint8_t b = get(x, y, z);
        if (b == f) return get(x, y + 1, z) == f ? 0 : 1;
        if (waterCanFill(b) && y > 0 && get(x, y - 1, z) == f && getMeta(x, y - 1, z) == 0) return 2;
        return 0;
    }
    // Becken einebnen. Für jede Oberflächen-Zelle, die sich in diesem Schritt bewegt hat: die zusammenhängende Ebene sammeln
    // (Oberfläche und freie Zellen über vollem Wasser, bis FW_POOL Zellen) und die Menge gleich verteilen. Was nicht aufgeht,
    // liegt zusammenhängend: beim Auslaufen am weitesten vom Abfluss (der Spiegel sinkt vom Abfluss her), der letzte Rest einer
    // Ebene dagegen am Abfluss (er läuft ganz ab), und ohne Abfluss an der Stelle, an der sich etwas bewegt hat.
    // Reicht die Ebene weiter (Meer) oder über das geladene Gebiet hinaus, ist das Gewässer unerschöpflich: Zellen unter seinem
    // Spiegel füllen sich nach, und was auf seine volle Oberfläche fällt, geht in ihm auf.
    void fwLevelPools() {
        if (fwChanged_.empty()) return;
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        std::vector<std::array<int, 3>> starts;
        starts.swap(fwChanged_);
        fwSeen_.clear();
        int pools = 0;
        size_t visited = 0;
        for (const auto& s0 : starts) {
            if (pools >= 8 || visited > 16000) break;
            const int y = s0[1];
            const uint8_t f = get(s0[0], y, s0[2]);
            if (!isFlowLiquid(f) || get(s0[0], y + 1, s0[2]) == f) continue;  // keine Oberfläche (mehr)
            if (!fwSeen_.insert(fwKey(s0[0], y, s0[2])).second) continue;       // schon mit einem anderen Start erfasst
            auto& P = fwPool_;
            P.clear();
            P.push_back({s0[0], y, s0[2]});
            bool big = false;
            for (size_t i = 0; i < P.size() && !big; ++i)
                for (const auto& d : H4) {
                    const int nx = P[i][0] + d[0], nz = P[i][2] + d[1];
                    if (!loaded(nx, nz)) { big = true; break; }
                    if (!fwBasinCell(f, nx, y, nz) || !fwSeen_.insert(fwKey(nx, y, nz)).second) continue;
                    if (P.size() >= FW_POOL) { big = true; break; }
                    P.push_back({nx, y, nz});
                }
            visited += P.size();
            ++pools;
            const int N = int(P.size());
            fwVols_.resize(size_t(N));
            int total = 0, hi = 0, wet = 0;
            for (int i = 0; i < N; ++i) {
                const int v = fwVol(f, P[size_t(i)][0], y, P[size_t(i)][2]);
                fwVols_[size_t(i)] = v; total += v; hi = std::max(hi, v);
                if (v > 0) ++wet;
            }
            if (big) {
                int n = 0;
                if (wet * 2 >= N) {  // die Oberfläche des großen Gewässers: nahe der Störung füllt sie sich sofort wieder bis zum Spiegel
                    for (int i = 0; i < N && n < 32; ++i)
                        if (fwVols_[size_t(i)] < hi) { fwPut(f, P[size_t(i)][0], y, P[size_t(i)][2], hi); ++n; }
                } else {             // Wasser auf seiner vollen Oberfläche: geht in ihm auf
                    for (int i = 0; i < N && n < 24; ++i)
                        if (fwVols_[size_t(i)] > 0) { fwPut(f, P[size_t(i)][0], y, P[size_t(i)][2], 0); ++n; }
                }
                continue;
            }
            if (N < 2) continue;
            // Bezugspunkt: ein Abfluss in dieser Ebene, sonst der Start
            int ax = s0[0], az = s0[2];
            bool outlet = false;
            for (const auto& o : fwOutlets_)
                if (o[1] == y && fwSeen_.count(fwKey(o[0], y, o[2]))) {
                    bool in = false;
                    for (int i = 0; i < N && !in; ++i) in = P[size_t(i)][0] == o[0] && P[size_t(i)][2] == o[2];
                    if (in) { ax = o[0]; az = o[2]; outlet = true; break; }
                }
            const int q = total / N, r = total - q * N;
            bool flat = true;
            for (int i = 0; i < N && flat; ++i) flat = fwVols_[size_t(i)] == q;
            if (flat) continue;
            // nach Abstand vom Bezugspunkt ordnen (nah zuerst)
            fwOrder_.resize(size_t(N));
            for (int i = 0; i < N; ++i) fwOrder_[size_t(i)] = i;
            std::sort(fwOrder_.begin(), fwOrder_.end(), [&](int a, int b) {
                const long long da = (long long)(P[size_t(a)][0] - ax) * (P[size_t(a)][0] - ax) + (long long)(P[size_t(a)][2] - az) * (P[size_t(a)][2] - az);
                const long long db = (long long)(P[size_t(b)][0] - ax) * (P[size_t(b)][0] - ax) + (long long)(P[size_t(b)][2] - az) * (P[size_t(b)][2] - az);
                if (da != db) return da < db;
                return P[size_t(a)][0] != P[size_t(b)][0] ? P[size_t(a)][0] < P[size_t(b)][0] : P[size_t(a)][2] < P[size_t(b)][2];
            });
            const bool nearGetsMore = !outlet || q == 0;
            for (int k = 0; k < N; ++k) {
                const int i = fwOrder_[size_t(k)];
                const int want = q + ((nearGetsMore ? k < r : k >= N - r) ? 1 : 0);
                if (want != fwVols_[size_t(i)]) fwPut(f, P[size_t(i)][0], y, P[size_t(i)][2], want);
            }
        }
        fwChanged_.clear();  // (was das Einebnen bewegt hat, löst kein weiteres Einebnen aus)
    }
    // Dünne Filme (ein Achtel auf festem Grund, nichts darüber, kein nachfließender Nachbar) trocknen im Lauf der Zeit weg
    void fwDryFilms() {
        static const int H4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        if (fwFilms_.size() > 4096) fwFilms_.erase(fwFilms_.begin(), fwFilms_.begin() + long(fwFilms_.size() - 4096));
        const size_t n = std::min<size_t>(fwFilms_.size(), 48);
        for (size_t i = 0; i < n && !fwFilms_.empty(); ++i) {
            const size_t j = fwRnd() % fwFilms_.size();
            const std::array<int, 3> p = fwFilms_[j];
            const uint8_t f = get(p[0], p[1], p[2]);
            bool film = isFlowLiquid(f) && loaded(p[0], p[2]) && getMeta(p[0], p[1], p[2]) == 7 && get(p[0], p[1] + 1, p[2]) != f && get(p[0], p[1] - 1, p[2]) != f;
            for (int k = 0; k < 4 && film; ++k) film = fwVol(f, p[0] + H4[k][0], p[1], p[2] + H4[k][1]) < 2;
            if (film && (fwRnd() & 31u) != 0u) continue;  // noch nicht
            if (film) set(p[0], p[1], p[2], AIR);
            fwFilms_[j] = fwFilms_.back();
            fwFilms_.pop_back();
        }
    }
    bool fwTick() {
        quietFluid_ = true;
        fwDryFilms();
        bool changed = false;
        if (!waterNext_.empty()) {
            std::vector<std::array<int, 3>> cur;
            cur.swap(waterNext_);
            // von unten nach oben: eine fallende Säule rückt so in einem Schritt geschlossen nach. In der Ebene wechselt die
            // Richtung der Reihenfolge von Schritt zu Schritt (sonst liefe das Wasser in eine Richtung schneller)
            ++fwTickNo_;
            const bool rx = (fwTickNo_ & 1u) != 0u, rz = (fwTickNo_ & 2u) != 0u;
            std::sort(cur.begin(), cur.end(), [rx, rz](const std::array<int, 3>& a, const std::array<int, 3>& b) {
                if (a[1] != b[1]) return a[1] < b[1];
                if (a[0] != b[0]) return rx ? a[0] > b[0] : a[0] < b[0];
                return rz ? a[2] > b[2] : a[2] < b[2];
            });
            cur.erase(std::unique(cur.begin(), cur.end()), cur.end());
            const size_t MAXN = 1500;
            if (cur.size() > MAXN) { waterNext_.insert(waterNext_.end(), cur.begin() + long(MAXN), cur.end()); cur.resize(MAXN); }
            fwChanged_.clear(); fwOutlets_.clear();
            for (const auto& p : cur) changed |= fwStep(p[0], p[1], p[2]);
            fwLevelPools();
        }
        quietFluid_ = false;
        return changed;
    }

    static int64_t key(int cx, int cz) { return (int64_t(cx) << 32) ^ uint32_t(cz); }

public:
    // ----- ab 1.85: Stand des Generators je Chunk der Schwefeltiefe. Ein einmal erzeugter Chunk wird später (auch nach einem
    // Update mit geändertem Gelände) wieder mit seinem eigenen Stand erzeugt, genau wie vorher; nur neue Chunks bekommen den neuesten.
    int sdVerFor(int cx, int cz) const {
        if (!sulfur::inZoneChunk(cx)) return sulfur::SD_VER_LATEST;
        auto it = sdVer_.find(key(cx, cz));
        return it == sdVer_.end() ? sulfur::SD_VER_LATEST : int(it->second);
    }
    void noteSdVer(int cx, int cz, int v) { if (sulfur::inZoneChunk(cx)) sdVer_.emplace(key(cx, cz), uint8_t(v)); }  // vorhandener Stand bleibt
    void forceSdVer(int cx, int cz, int v) { if (sulfur::inZoneChunk(cx)) sdVer_[key(cx, cz)] = uint8_t(v); }
    bool hasSdVer(int cx, int cz) const { return sdVer_.count(key(cx, cz)) != 0; }
    // Spielstände bis 1.84: alle Chunks, die es schon gab (gespeicherte), gelten als Stand 1.84
    void markSavedSdOld() {
        for (auto& kv : chunks_) if (kv.second->edited) forceSdVer(kv.second->cx, kv.second->cz, sulfur::SD_VER_OLDEST);
        for (auto& kv : parked_) forceSdVer(int(kv.first >> 32), int(int32_t(uint32_t(kv.first & 0xffffffffu))), sulfur::SD_VER_OLDEST);  // ab 2.01
    }
    void takeSdVerFrom(World& o) { sdVer_ = std::move(o.sdVer_); o.sdVer_.clear(); }  // ab 1.86: der Stand gehört zur Welt der Schwefeltiefe
    void serializeSdVer(std::vector<uint8_t>& out) const {
        putU32(out, uint32_t(sdVer_.size()));
        for (auto& kv : sdVer_) { putU32(out, uint32_t(uint64_t(kv.first) >> 32)); putU32(out, uint32_t(uint64_t(kv.first) & 0xFFFFFFFFu)); out.push_back(kv.second); }
    }
    bool deserializeSdVer(const uint8_t*& p, const uint8_t* e) {
        uint32_t n;
        if (!getU32(p, e, n) || n > 4000000u) return false;
        for (uint32_t i = 0; i < n; ++i) {
            uint32_t hi, lo;
            if (!getU32(p, e, hi) || !getU32(p, e, lo) || e - p < 1) return false;
            const uint8_t v = *p++;
            sdVer_[int64_t((uint64_t(hi) << 32) | lo)] = uint8_t(std::max(sulfur::SD_VER_OLDEST, std::min(sulfur::SD_VER_LATEST, int(v))));
        }
        return true;
    }
    std::unordered_map<int64_t, uint8_t> sdVer_;  // ab 1.85: Chunk -> Stand des Generators (nur Schwefeltiefe)
    void netFlushPending(int64_t k) {
        auto it = netPending_.find(k);
        if (it == netPending_.end()) return;
        std::vector<NetChange> v = std::move(it->second);
        netPending_.erase(it);
        netApplying_ = true;
        for (const NetChange& c : v) set(c.x, c.y, c.z, c.b, c.m);
        netApplying_ = false;
    }
    bool netApplying_ = false;
    std::unordered_map<int64_t, std::vector<NetChange>> netPending_;
private:

    // ab 1.54 alle acht Nachbarn: Licht (Himmel bis 8, Fackeln bis 14 Blöcke) reicht auch in die schräg angrenzenden Chunks.
    // Vorher wurden nur die vier direkten Nachbarn neu gemesht; ein Chunk, dessen schräger Nachbar erst später kam, behielt
    // falsches Himmelslicht in seinen Höhlen.
    void markAround(int cx, int cz) {
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz)
                if (dx || dz) markDirty(cx + dx, cz + dz);
    }
    void markDirty(int cx, int cz, uint8_t mask = 0xFF) {
        auto it = chunks_.find(key(cx, cz));
        if (it != chunks_.end()) { it->second->dirty = true; it->second->dirtyMask |= mask; }
    }

    uint32_t seed_;
    wgen::Gen gen_;
    std::vector<std::array<int, 3>> lavaNext_;  // Zellen, die im nächsten Lava-Schritt geprüft werden
    float lavaClock_ = 0.f;
    std::vector<std::array<int, 3>> waterNext_;  // ab 1.68: Wasserzellen für den nächsten Schritt
    float waterClock_ = 0.f;
    std::unordered_map<int64_t, std::unique_ptr<Chunk>> chunks_;
};
