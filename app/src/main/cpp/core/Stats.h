#pragma once
// Statistiken (ab 1.60): über alle Welten zusammen, gespeichert in stats.dat neben den Spielständen
#include <cstdint>
#include "FileReplace.h"  // ab 2.17
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

struct GameStats {
    static constexpr int MOBS = 24;            // Platz für weitere Tierarten (die ersten 16 stehen an der alten Stelle der Datei; ab 1.89 24)
    static constexpr int MOBS_OLD = 16;
    double playTime = 0;                       // Sekunden im Spiel (ohne Menü und Todesbildschirm)
    double walked = 0, swum = 0;               // Blöcke
    double ballooned = 0, climbed = 0;         // ab 1.66: mit dem Ballon geflogen (waagerecht), geklettert (Höhe, Leiter und Krallen)
    double rafted = 0;                         // ab 1.74: mit dem Floß gefahren
    double dmgTaken = 0, dmgDealt = 0;         // Lebenspunkte (ab 1.69 in den zehnfachen Einheiten)
    uint32_t mined = 0, placed = 0, crafted = 0, deaths = 0, jumps = 0, fish = 0, meals = 0;
    uint32_t kills[MOBS] = {0};
    uint32_t placedBy[256] = {0};              // gesetzte Blöcke je Sorte (meistgenutzter Block)

    uint32_t totalKills() const { uint32_t n = 0; for (uint32_t k : kills) n += k; return n; }
    int favoriteBlock() const {  // -1 = noch keiner
        int best = -1;
        for (int i = 1; i < 256; ++i) if (placedBy[i] > 0 && (best < 0 || placedBy[i] > placedBy[best])) best = i;
        return best;
    }

    void serialize(std::vector<uint8_t>& o) const {
        auto u32 = [&](uint32_t v) { for (int k = 0; k < 4; ++k) o.push_back(uint8_t(v >> (8 * k))); };
        auto f64 = [&](double d) { uint64_t v; std::memcpy(&v, &d, 8); for (int k = 0; k < 8; ++k) o.push_back(uint8_t(v >> (8 * k))); };
        o.insert(o.end(), {'F', 'C', 'S', '1'});
        f64(playTime); f64(walked); f64(swum); f64(dmgTaken); f64(dmgDealt);
        u32(mined); u32(placed); u32(crafted); u32(deaths); u32(jumps); u32(fish); u32(meals);
        for (int i = 0; i < MOBS_OLD; ++i) u32(kills[i]);
        for (uint32_t k : placedBy) u32(k);
        f64(ballooned); f64(climbed);  // ab 1.66 (ältere Dateien enden davor)
        f64(10.0);  // ab 1.69: Schadenswerte zehnfach (ältere Dateien enden davor und werden umgerechnet)
        f64(rafted);  // ab 1.74 (ältere Dateien enden davor)
        for (int i = MOBS_OLD; i < MOBS; ++i) u32(kills[i]);  // ab 1.81 weitere Tierarten
    }
    bool deserialize(const std::vector<uint8_t>& d) {
        size_t p = 0;
        auto u32 = [&](uint32_t& v) { if (p + 4 > d.size()) return false; v = uint32_t(d[p]) | uint32_t(d[p + 1]) << 8 | uint32_t(d[p + 2]) << 16 | uint32_t(d[p + 3]) << 24; p += 4; return true; };
        auto f64 = [&](double& x) { if (p + 8 > d.size()) return false; uint64_t v = 0; for (int k = 0; k < 8; ++k) v |= uint64_t(d[p + size_t(k)]) << (8 * k); std::memcpy(&x, &v, 8); p += 8; return true; };
        if (d.size() < 4 || std::memcmp(d.data(), "FCS1", 4) != 0) return false;
        p = 4;
        GameStats s;
        bool ok = f64(s.playTime) && f64(s.walked) && f64(s.swum) && f64(s.dmgTaken) && f64(s.dmgDealt) && u32(s.mined) && u32(s.placed) &&
                  u32(s.crafted) && u32(s.deaths) && u32(s.jumps) && u32(s.fish) && u32(s.meals);
        for (int i = 0; i < MOBS_OLD; ++i) ok = ok && u32(s.kills[i]);
        for (uint32_t& k : s.placedBy) ok = ok && u32(k);
        if (!ok) return false;
        if (p + 16 <= d.size()) { f64(s.ballooned); f64(s.climbed); }
        double scale = 1.0;
        if (p + 8 <= d.size()) f64(scale);
        if (p + 8 <= d.size()) f64(s.rafted);  // ab 1.74
        for (int i = MOBS_OLD; i < MOBS; ++i) if (p + 4 <= d.size()) u32(s.kills[i]);  // ab 1.81
        if (scale < 5.0) { s.dmgTaken *= 10.0; s.dmgDealt *= 10.0; }  // ab 1.69 zehnfache Einheiten
        *this = s;
        return true;
    }
    bool save(const std::string& path) const {
        std::vector<uint8_t> b;
        serialize(b);
        const std::string tmp = path + ".tmp";
        FILE* f = std::fopen(tmp.c_str(), "wb");
        if (!f) return false;
        const bool ok = std::fwrite(b.data(), 1, b.size(), f) == b.size();
        std::fclose(f);
        return ok && replaceFile(tmp.c_str(), path.c_str());  // ab 2.17 auch unter Windows
    }
    bool load(const std::string& path) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return false;
        std::vector<uint8_t> b;
        uint8_t buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) b.insert(b.end(), buf, buf + n);
        std::fclose(f);
        return deserialize(b);
    }
};
