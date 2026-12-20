#pragma once
// Chunks im Hintergrund erzeugen und meshen, damit das Bild beim Nachladen nicht ruckelt.
//  * Erzeugen: eigener Thread mit eigenem Generator (wgen::Gen). Er berührt die Welt nicht; der fertige Chunk wird
//    im Haupt-Thread mit World::insertGenerated übernommen. Das Ergebnis ist dasselbe wie beim direkten Erzeugen.
//  * Meshen: eigener Thread. Der Haupt-Thread gibt ihm eine Kopie der 3x3 Chunks (MeshSource, ca. 300 KB);
//    gemesht wird nur diese Kopie, die Welt kann sich währenddessen ändern.
// Ergebnisse tragen eine Epoche (neue Welt = neue Epoche, alte Ergebnisse werden verworfen) und beim Meshen eine
// laufende Nummer (ein älteres Mesh überschreibt nie ein neueres).
#include "Mesher.h"
#include "ChunkPack.h"  // ab 2.08 Packen im Mesh-Thread
#include "Lod.h"  // ab 2.00: Zusammenfassung fürs LOD im Erzeuger-Thread, ausgepackte LOD-Chunks
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <unordered_map>
#include <algorithm>

// Momentaufnahme der 3x3 Chunks um (cx, cz) fürs Meshen
// ab 1.66: gemeinsame, unveränderliche Schnappschüsse. Jeder Chunk wird nur kopiert, wenn er sich seit seinem letzten
// Schnappschuss geändert hat; die bis zu 9 Aufträge, die ihn als Nachbarn brauchen, teilen sich dieselbe Kopie
// (vorher 9 Kopien je Auftrag, ca. 440 KB). Höchstens CAP Schnappschüsse werden aufgehoben (die zuletzt benutzten).
struct SnapCache {
    struct E { uint32_t uid = 0, seq = 0; uint64_t use = 0; std::shared_ptr<const Chunk> c; };
    std::unordered_map<int64_t, E> m;
    uint64_t tick = 0;
    size_t copies = 0, hits = 0;  // (für Tests)
    static constexpr size_t CAP = 96;
    std::shared_ptr<const Chunk> get(const Chunk& c) {
        const int64_t k = (int64_t(c.cx) << 32) | uint32_t(c.cz);
        E& e = m[k];
        e.use = ++tick;
        if (e.c && e.uid == c.uid && e.seq == c.modSeq) { ++hits; return e.c; }
        e.c = std::make_shared<const Chunk>(c);
        e.uid = c.uid; e.seq = c.modSeq;
        ++copies;
        if (m.size() > CAP + CAP / 4) {  // die ältesten wegwerfen (laufende Aufträge behalten ihre Kopie über shared_ptr)
            std::vector<uint64_t> u;
            u.reserve(m.size());
            for (auto& kv : m) u.push_back(kv.second.use);
            std::nth_element(u.begin(), u.begin() + long(m.size() - CAP), u.end());
            const uint64_t cut = u[m.size() - CAP];
            for (auto it = m.begin(); it != m.end();) it = it->second.use < cut ? m.erase(it) : std::next(it);
        }
        return e.c;
    }
    void clear() { m.clear(); }
};

struct MeshSource {
    int cx = 0, cz = 0;
    std::shared_ptr<const Chunk> c[3][3];
    const Chunk* find(int x, int z) const {
        const int dx = x - cx + 1, dz = z - cz + 1;
        if (dx < 0 || dx > 2 || dz < 0 || dz > 2) return nullptr;
        return c[dx][dz].get();
    }
    static std::unique_ptr<MeshSource> snapshot(const World& w, int cx, int cz, SnapCache* cache = nullptr) {
        auto s = std::make_unique<MeshSource>();
        s->cx = cx; s->cz = cz;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz)
                if (const Chunk* n = w.find(cx + dx, cz + dz))
                    s->c[dx + 1][dz + 1] = cache ? cache->get(*n) : std::make_shared<const Chunk>(*n);
        return s;
    }
};

// Ein Arbeits-Thread mit Auftrags- und Ergebnis-Schlange
template <class Job, class Result>
class BgWorker {
public:
    using Fn = std::function<bool(Job&, Result&)>;  // false = kein Ergebnis
    // nice ab 2.08: > 0 = niedrigere Priorität als der Haupt-Thread (Laden im Hintergrund soll das Zeichnen nicht verdrängen)
    explicit BgWorker(Fn fn, int nice = 0) : fn_(std::move(fn)), nice_(nice) { th_ = std::thread([this] { run(); }); }
    ~BgWorker() {
        { std::lock_guard<std::mutex> l(m_); stop_ = true; }
        cv_.notify_all();
        if (th_.joinable()) th_.join();
    }
    BgWorker(const BgWorker&) = delete;
    BgWorker& operator=(const BgWorker&) = delete;

    void push(Job&& j) {
        { std::lock_guard<std::mutex> l(m_); jobs_.push_back(std::move(j)); }
        cv_.notify_one();
    }
    bool pop(Result& r) {
        std::lock_guard<std::mutex> l(m_);
        if (done_.empty()) return false;
        r = std::move(done_.front());
        done_.pop_front();
        return true;
    }
    size_t inFlight() {  // wartende + laufende + fertige, noch nicht abgeholte Aufträge
        std::lock_guard<std::mutex> l(m_);
        return jobs_.size() + (busy_ ? 1 : 0) + done_.size();
    }
    void clear() {  // offene Aufträge und fertige Ergebnisse verwerfen (der laufende wird über die Epoche verworfen)
        std::lock_guard<std::mutex> l(m_);
        jobs_.clear();
        done_.clear();
    }

private:
    void run() {
        if (nice_) setpriority(PRIO_PROCESS, pid_t(syscall(SYS_gettid)), nice_);  // ab 2.08 (gilt nur für diesen Thread)
        for (;;) {
            Job j;
            {
                std::unique_lock<std::mutex> l(m_);
                cv_.wait(l, [this] { return stop_ || !jobs_.empty(); });
                if (stop_) return;
                j = std::move(jobs_.front());
                jobs_.pop_front();
                busy_ = true;
            }
            Result r;
            const bool ok = fn_(j, r);
            std::lock_guard<std::mutex> l(m_);
            busy_ = false;
            if (ok) done_.push_back(std::move(r));
        }
    }
    Fn fn_;
    int nice_ = 0;
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<Job> jobs_;
    std::deque<Result> done_;
    bool busy_ = false, stop_ = false;
    std::thread th_;
};

struct GenJob { int cx = 0, cz = 0; uint32_t seed = 0, epoch = 0; int terrain = wgen::Gen::TERRAIN_LATEST; int sdVer = sulfur::SD_VER_LATEST; int worldMode = 0;
                lod::RawEntry cached;                             // ab 2.00: schon vom LOD erzeugt -> nur auspacken
                std::shared_ptr<const lod::TileColors> lodColors; // ab 2.00: LOD an -> Zusammenfassung gleich hier berechnen
};  // sdVer ab 1.85, worldMode ab 1.86 (Oberwelt oder Schwefeltiefe)  // Geländestand ab 1.64 (vorher erzeugte der Thread immer mit Bergen)
struct GenResult { uint32_t epoch = 0; std::unique_ptr<Chunk> chunk; std::shared_ptr<lod::ChunkSum> sum; bool fromCache = false; };
struct MeshJob { int cx = 0, cz = 0; uint32_t epoch = 0; uint64_t seq = 0; std::unique_ptr<MeshSource> src; uint8_t mask = 0xFF; uint8_t okta = 0; };  // mask ab 1.65: nur diese Abschnitte; okta: nur Stumpfhollow (DVH_OKTA), sonst immer 0
struct MeshResult { int cx = 0, cz = 0; uint32_t epoch = 0; uint64_t seq = 0; Mesh mesh; PackedChunk packed; uint8_t okta = 0; };  // packed ab 2.08 (mesh behält nur mask und vis)

// Beide Threads zusammen
class ChunkWorkers {
    // Zustand der Erzeuger-Threads (je einer mit eigenem Generator): steht vor den Workern, damit er schon existiert,
    // wenn die Threads starten
    struct GenState { std::unique_ptr<wgen::Gen> gen; uint32_t seed = 0; int terrain = wgen::Gen::TERRAIN_LATEST; };
    GenState gs_[2];

public:
    ChunkWorkers()
        : gen([this](GenJob& j, GenResult& r) { return doGen(gs_[0], j, r); }, BG_NICE),
          gen2([this](GenJob& j, GenResult& r) { return doGen(gs_[1], j, r); }, BG_NICE),
          mesh(meshFn, BG_NICE), mesh2(meshFn, BG_NICE), edit(meshFn) {}  // ab 2.08: Erzeugen und Meshen mit niedrigerer Priorität; Spieler-Änderungen nicht
    static constexpr int BG_NICE = 5;
    static bool meshFn(MeshJob& j, MeshResult& r) {
        const Chunk* c = j.src->find(j.cx, j.cz);
        if (!c) return false;
        buildMesh(*j.src, *c, r.mesh, j.mask, j.okta != 0);
        r.okta = j.okta;
        packMesh(r.mesh, j.cx, j.cz, r.packed);  // ab 2.08: hier statt im Haupt-Thread
        std::vector<Vertex>().swap(r.mesh.vertices); std::vector<Vertex>().swap(r.mesh.wvertices);  // nicht mehr gebraucht
        std::vector<uint32_t>().swap(r.mesh.indices); std::vector<uint32_t>().swap(r.mesh.windices);
        r.cx = j.cx; r.cz = j.cz; r.epoch = j.epoch; r.seq = j.seq;
        return true;
    }
    BgWorker<GenJob, GenResult> gen, gen2;  // ab 1.66 zwei Erzeuger-Threads (Weltgenerierung beim Laden und Reisen doppelt so schnell)
    void pushGen(GenJob&& j) { if (gen.inFlight() <= gen2.inFlight()) gen.push(std::move(j)); else gen2.push(std::move(j)); }
    size_t genInFlight() { return gen.inFlight() + gen2.inFlight(); }
    bool popGen(GenResult& r) { return gen.pop(r) || gen2.pop(r); }
    BgWorker<MeshJob, MeshResult> mesh, mesh2;  // ab 1.65 zwei Mesh-Threads (beim Laufen und Laden kommen Chunks schneller)
    BgWorker<MeshJob, MeshResult> edit;         // ab 1.65: eigener Thread nur für Änderungen durch den Spieler (Vorrang)
    void pushMesh(MeshJob&& j) {  // auf den weniger beschäftigten der beiden Mesh-Threads
        if (mesh.inFlight() <= mesh2.inFlight()) mesh.push(std::move(j)); else mesh2.push(std::move(j));
    }
    size_t meshInFlight() { return mesh.inFlight() + mesh2.inFlight(); }

private:
    static bool doGen(GenState& g, GenJob& j, GenResult& r) {  // läuft im Erzeuger-Thread; der Generator gehört nur ihm
        if (!g.gen || g.seed != j.seed || g.terrain != j.terrain) {
            g.gen = std::make_unique<wgen::Gen>(int64_t(j.seed)); g.seed = j.seed; g.terrain = j.terrain;
            g.gen->setTerrain(j.terrain);
        }
        g.gen->setWorldMode(j.worldMode);
        auto c = std::make_unique<Chunk>(j.cx, j.cz);
        r.fromCache = false;
        if (j.cached.rec && j.cached.biome && World::decodeRecord(*j.cached.rec, c->raw(), c->rawMeta())) {
            c->biome = *j.cached.biome;  // ab 2.00: vom LOD schon erzeugt (spart das zweite Erzeugen)
            r.fromCache = true;
        } else {
            g.gen->generate(j.cx, j.cz, c->raw(), c->biome.data(), c->rawMeta(), j.sdVer);
        }
        c->compactMeta();  // ab 1.96
        if (j.lodColors && j.lodColors->ready && !r.fromCache) {  // ab 2.00 (vorher im Haupt-Thread)
            r.sum = std::make_shared<lod::ChunkSum>();
            uint8_t il[256];
            lod::islandLow(j.cx, j.cz, [&](double a, double b, double cc, double d, std::vector<wgen::Gen::Island>& o) { g.gen->islandsNear(a, b, cc, d, o); }, il);
            const Chunk& cc = *c;
            lod::summarize(cc.raw(), cc.rawMeta(), cc.biome.data(), *j.lodColors, *r.sum, il);
        }
        c->scanLights();  // ab 1.71 mit Fackeln (Räume)
        c->markAll();
        r.epoch = j.epoch;
        r.chunk = std::move(c);
        return true;
    }
};
