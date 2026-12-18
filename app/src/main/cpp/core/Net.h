#pragma once
// ab 2.03: Netzwerk für den Mehrspieler im WLAN. Eine TCP-Verbindung je Mitspieler (zuverlässig, in Reihenfolge), Nachrichten
// mit Länge und Art; dazu ein UDP-Rundruf, mit dem der Gastgeber sein Spiel im WLAN ankündigt. Alles nicht blockierend: das Spiel
// fragt die Sockets einmal je Bild ab, es gibt keinen eigenen Netz-Thread.
// ab 2.17 laufen alle Aufrufe des Betriebssystems über netsys (NetSys.h): auf Android die üblichen Sockets, auf der Xbox Winsock.
#include "NetSys.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace net {

constexpr uint16_t TCP_PORT = 47777;  // Spiel
constexpr uint16_t UDP_PORT = 47778;  // Ankündigung im WLAN
constexpr uint32_t PROTO = 1;         // Fassung des Protokolls (dazu muss auch die Spielversion gleich sein)
constexpr uint32_t MAX_FRAME = 64u << 20;

// ----- Nachrichten zusammenbauen und lesen (little endian) -----
struct Out {
    std::vector<uint8_t> b;
    void u8(uint8_t v) { b.push_back(v); }
    void u16(uint16_t v) { b.push_back(uint8_t(v)); b.push_back(uint8_t(v >> 8)); }
    void u32(uint32_t v) { for (int k = 0; k < 4; ++k) b.push_back(uint8_t(v >> (8 * k))); }
    void i32(int32_t v) { u32(uint32_t(v)); }
    void f32(float v) { uint32_t u; std::memcpy(&u, &v, 4); u32(u); }
    void str(const std::string& s) { u16(uint16_t(std::min<size_t>(s.size(), 65535))); b.insert(b.end(), s.begin(), s.begin() + long(std::min<size_t>(s.size(), 65535))); }
    void bytes(const void* p, size_t n) { const uint8_t* q = static_cast<const uint8_t*>(p); b.insert(b.end(), q, q + n); }
    void blob(const std::vector<uint8_t>& v) { u32(uint32_t(v.size())); b.insert(b.end(), v.begin(), v.end()); }
};
struct In {
    const uint8_t* p = nullptr;
    const uint8_t* e = nullptr;
    bool ok = true;
    In(const std::vector<uint8_t>& v) : p(v.data()), e(v.data() + v.size()) {}
    bool need(size_t n) { if (!ok || size_t(e - p) < n) { ok = false; return false; } return true; }
    uint8_t u8() { if (!need(1)) return 0; return *p++; }
    uint16_t u16() { if (!need(2)) return 0; const uint16_t v = uint16_t(p[0] | (p[1] << 8)); p += 2; return v; }
    uint32_t u32() { if (!need(4)) return 0; uint32_t v = 0; for (int k = 0; k < 4; ++k) v |= uint32_t(p[k]) << (8 * k); p += 4; return v; }
    int32_t i32() { return int32_t(u32()); }
    float f32() { const uint32_t u = u32(); float v; std::memcpy(&v, &u, 4); return v; }
    std::string str() { const uint16_t n = u16(); if (!need(n)) return {}; std::string s(reinterpret_cast<const char*>(p), n); p += n; return s; }
    bool bytes(void* d, size_t n) { if (!need(n)) return false; std::memcpy(d, p, n); p += n; return true; }
    std::vector<uint8_t> blob() { const uint32_t n = u32(); if (!need(n)) return {}; std::vector<uint8_t> v(p, p + n); p += n; return v; }
    size_t left() const { return size_t(e - p); }
};


// ----- Verbindung: Rahmen = u32 Länge (Art + Inhalt), u8 Art, Inhalt -----
struct Conn {
    netsys::sock fd = netsys::BAD;
    bool connecting = false;  // Verbindungsaufbau läuft noch (Mitspieler)
    bool dead = false;
    std::vector<uint8_t> in, out;
    size_t outOff = 0;
    uint64_t bytesIn = 0, bytesOut = 0;
    ~Conn() { close(); }
    void close() { if (fd != netsys::BAD) { netsys::close(fd); fd = netsys::BAD; } dead = true; }
    void adopt(netsys::sock f) {
        fd = f; dead = false; connecting = false;
        netsys::nonBlocking(fd);
        netsys::tcpOptions(fd);  // ohne Verzögerung kleiner Pakete, ohne SIGPIPE
    }
    // Verbindung zu einer IPv4-Adresse beginnen (kehrt sofort zurück; fertig, wenn poll() true liefert)
    bool connectTo(const std::string& ip, uint16_t port) {
        close();
        uint32_t addr = 0;
        if (!netsys::parseIp(ip, addr)) return false;
        const netsys::sock f = netsys::tcp();
        if (f == netsys::BAD) return false;
        adopt(f);
        const int r = netsys::connect4(fd, addr, port);
        if (r == 0) { connecting = false; return true; }
        if (r == 1) { connecting = true; return true; }
        close();
        return false;
    }
    // läuft der Aufbau noch: true = jetzt verbunden; dead = gescheitert
    bool finishConnect() {
        if (!connecting || fd == netsys::BAD) return !dead;
        const int r = netsys::connectDone(fd);
        if (r == 0) return false;
        if (r < 0) { close(); return false; }
        connecting = false;
        return true;
    }
    void send(uint8_t type, const std::vector<uint8_t>& payload) {
        if (dead) return;
        const uint32_t n = uint32_t(payload.size() + 1);
        for (int k = 0; k < 4; ++k) out.push_back(uint8_t(n >> (8 * k)));
        out.push_back(type);
        out.insert(out.end(), payload.begin(), payload.end());
    }
    void send(uint8_t type, const Out& o) { send(type, o.b); }
    size_t pendingOut() const { return out.size() - outOff; }
    // Senden und Empfangen, so viel gerade geht
    void pump() {
        if (dead || fd == netsys::BAD || connecting) return;
        while (outOff < out.size()) {
            const long r = netsys::send(fd, out.data() + outOff, out.size() - outOff);
            if (r > 0) { outOff += size_t(r); bytesOut += uint64_t(r); continue; }
            if (r == netsys::WOULD_BLOCK) break;
            if (r == netsys::INTERRUPTED) continue;
            close();
            return;
        }
        if (outOff == out.size()) { out.clear(); outOff = 0; }
        else if (outOff > (1u << 20)) { out.erase(out.begin(), out.begin() + long(outOff)); outOff = 0; }
        uint8_t buf[65536];
        for (int guard = 0; guard < 256; ++guard) {
            const long r = netsys::recv(fd, buf, sizeof buf);
            if (r > 0) { in.insert(in.end(), buf, buf + r); bytesIn += uint64_t(r); continue; }
            if (r == 0) { close(); return; }
            if (r == netsys::WOULD_BLOCK) break;
            if (r == netsys::INTERRUPTED) continue;
            close();
            return;
        }
    }
    // nächste vollständige Nachricht
    bool next(uint8_t& type, std::vector<uint8_t>& payload) {
        if (in.size() < 5) return false;
        uint32_t n = 0;
        for (int k = 0; k < 4; ++k) n |= uint32_t(in[size_t(k)]) << (8 * k);
        if (n == 0 || n > MAX_FRAME) { close(); in.clear(); return false; }
        if (in.size() < size_t(n) + 4) return false;
        type = in[4];
        payload.assign(in.begin() + 5, in.begin() + 4 + long(n));
        in.erase(in.begin(), in.begin() + 4 + long(n));
        return true;
    }
};

// ----- Gastgeber: wartet auf Mitspieler -----
struct Listener {
    netsys::sock fd = netsys::BAD;
    ~Listener() { close(); }
    void close() { if (fd != netsys::BAD) { netsys::close(fd); fd = netsys::BAD; } }
    bool open(uint16_t port) {
        close();
        fd = netsys::tcp();
        if (fd == netsys::BAD) return false;
        netsys::reuseAddr(fd);
        if (!netsys::bindAny(fd, port) || !netsys::listen(fd, 8)) { close(); return false; }
        netsys::nonBlocking(fd);
        return true;
    }
    netsys::sock accept() {
        if (fd == netsys::BAD) return netsys::BAD;
        return netsys::accept(fd);
    }
};

// ----- eigene Adressen im WLAN (IPv4, ohne 127.x) -----
using Iface = netsys::Iface;  // ip, bcast (in Netzreihenfolge, 0 = keine)
inline std::vector<Iface> localIfaces() { return netsys::ifaces(); }
inline std::string localIp() { const auto v = localIfaces(); return v.empty() ? std::string() : v.front().ip; }

// ----- Ankündigung im WLAN: "DVH1", Protokoll, Spielversion, Name des Gastgebers, Name der Welt, Spielerzahl -----
struct Beacon {
    netsys::sock fd = netsys::BAD;
    ~Beacon() { close(); }
    void close() { if (fd != netsys::BAD) { netsys::close(fd); fd = netsys::BAD; } }
    bool open() {
        close();
        fd = netsys::udp();
        if (fd == netsys::BAD) return false;
        netsys::broadcast(fd);
        netsys::nonBlocking(fd);
        return true;
    }
    void announce(const std::string& version, const std::string& host, const std::string& world, int players, uint16_t port = UDP_PORT) {
        if (fd == netsys::BAD && !open()) return;
        Out o;
        o.bytes("DVH1", 4); o.u32(PROTO); o.str(version); o.str(host); o.str(world); o.u8(uint8_t(players)); o.u16(TCP_PORT);
        auto to = [&](uint32_t addr) { netsys::sendTo(fd, o.b.data(), o.b.size(), addr, port); };
        to(netsys::ADDR_BROADCAST);
        for (const Iface& f : localIfaces()) if (f.bcast) to(f.bcast);
        to(netsys::ADDR_LOOPBACK);  // auch auf demselben Gerät zu finden (Prüfungen)
    }
};
struct Found { std::string ip, version, host, world; int players = 0; uint16_t port = TCP_PORT; double seen = 0.0; };
struct Scanner {
    netsys::sock fd = netsys::BAD;
    ~Scanner() { close(); }
    void close() { if (fd != netsys::BAD) { netsys::close(fd); fd = netsys::BAD; } }
    bool open(uint16_t port = UDP_PORT) {
        close();
        fd = netsys::udp();
        if (fd == netsys::BAD) return false;
        netsys::reuseAddr(fd);
        netsys::reusePort(fd);
        netsys::broadcast(fd);
        if (!netsys::bindAny(fd, port)) { close(); return false; }
        netsys::nonBlocking(fd);
        return true;
    }
    // neue Ankündigungen in die Liste (gleiche Adresse: aktualisiert); nach 4 s ohne Ankündigung fällt ein Spiel heraus
    void poll(std::vector<Found>& list, double t) {
        if (fd != netsys::BAD) {
            uint8_t buf[1024];
            for (int guard = 0; guard < 64; ++guard) {
                uint32_t from = 0;
                const long r = netsys::recvFrom(fd, buf, sizeof buf, from);
                if (r <= 0) break;
                std::vector<uint8_t> v(buf, buf + r);
                In in(v);
                char tag[4];
                if (!in.bytes(tag, 4) || std::memcmp(tag, "DVH1", 4) != 0) continue;
                Found f;
                if (in.u32() != PROTO) continue;
                f.version = in.str(); f.host = in.str(); f.world = in.str(); f.players = in.u8(); f.port = in.u16();
                if (!in.ok) continue;
                f.ip = netsys::ipStr(from); f.seen = t;
                if (f.ip.rfind("127.", 0) == 0) { const std::string own = localIp(); if (!own.empty()) f.ip = own; }
                bool upd = false;
                for (Found& o : list) if (o.ip == f.ip && o.port == f.port) { o = f; upd = true; }
                if (!upd) list.push_back(f);
            }
        }
        for (size_t i = 0; i < list.size();) { if (t - list[i].seen > 4.0) list.erase(list.begin() + long(i)); else ++i; }
    }
};

inline bool validIp(const std::string& s) { uint32_t a = 0; return netsys::parseIp(s, a); }

}  // namespace net
