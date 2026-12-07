#pragma once
// ab 2.03: Netzwerk für den Mehrspieler im WLAN. Eine TCP-Verbindung je Mitspieler (zuverlässig, in Reihenfolge), Nachrichten
// mit Länge und Art; dazu ein UDP-Rundruf, mit dem der Gastgeber sein Spiel im WLAN ankündigt. Alles nicht blockierend: das Spiel
// fragt die Sockets einmal je Bild ab, es gibt keinen eigenen Netz-Thread.
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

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

inline bool setNonBlocking(int fd) {
    const int fl = fcntl(fd, F_GETFL, 0);
    return fl >= 0 && fcntl(fd, F_SETFL, fl | O_NONBLOCK) == 0;
}

// ----- Verbindung: Rahmen = u32 Länge (Art + Inhalt), u8 Art, Inhalt -----
struct Conn {
    int fd = -1;
    bool connecting = false;  // Verbindungsaufbau läuft noch (Mitspieler)
    bool dead = false;
    std::vector<uint8_t> in, out;
    size_t outOff = 0;
    uint64_t bytesIn = 0, bytesOut = 0;
    ~Conn() { close(); }
    void close() { if (fd >= 0) { ::close(fd); fd = -1; } dead = true; }
    void adopt(int f) {
        fd = f; dead = false; connecting = false;
        setNonBlocking(fd);
        int one = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
#ifdef SO_NOSIGPIPE
        setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
    }
    // Verbindung zu einer IPv4-Adresse beginnen (kehrt sofort zurück; fertig, wenn poll() true liefert)
    bool connectTo(const std::string& ip, uint16_t port) {
        close();
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        if (inet_pton(AF_INET, ip.c_str(), &a.sin_addr) != 1) return false;
        const int f = socket(AF_INET, SOCK_STREAM, 0);
        if (f < 0) return false;
        adopt(f);
        const int r = ::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof a);
        if (r == 0) { connecting = false; return true; }
        if (errno == EINPROGRESS) { connecting = true; return true; }
        close();
        return false;
    }
    // läuft der Aufbau noch: true = jetzt verbunden; dead = gescheitert
    bool finishConnect() {
        if (!connecting || fd < 0) return !dead;
        fd_set w; FD_ZERO(&w); FD_SET(fd, &w);
        timeval tv{0, 0};
        if (select(fd + 1, nullptr, &w, nullptr, &tv) <= 0) return false;
        int err = 0; socklen_t len = sizeof err;
        getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len);
        if (err != 0) { close(); return false; }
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
        if (dead || fd < 0 || connecting) return;
        while (outOff < out.size()) {
#ifdef MSG_NOSIGNAL
            const ssize_t r = ::send(fd, out.data() + outOff, out.size() - outOff, MSG_NOSIGNAL);
#else
            const ssize_t r = ::send(fd, out.data() + outOff, out.size() - outOff, 0);
#endif
            if (r > 0) { outOff += size_t(r); bytesOut += uint64_t(r); continue; }
            if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            if (r < 0 && errno == EINTR) continue;
            close();
            return;
        }
        if (outOff == out.size()) { out.clear(); outOff = 0; }
        else if (outOff > (1u << 20)) { out.erase(out.begin(), out.begin() + long(outOff)); outOff = 0; }
        uint8_t buf[65536];
        for (int guard = 0; guard < 256; ++guard) {
            const ssize_t r = ::recv(fd, buf, sizeof buf, 0);
            if (r > 0) { in.insert(in.end(), buf, buf + r); bytesIn += uint64_t(r); continue; }
            if (r == 0) { close(); return; }
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;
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
    int fd = -1;
    ~Listener() { close(); }
    void close() { if (fd >= 0) { ::close(fd); fd = -1; } }
    bool open(uint16_t port) {
        close();
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) return false;
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(fd, 8) != 0) { close(); return false; }
        setNonBlocking(fd);
        return true;
    }
    int accept() {
        if (fd < 0) return -1;
        sockaddr_in a{}; socklen_t len = sizeof a;
        return ::accept(fd, reinterpret_cast<sockaddr*>(&a), &len);
    }
};

// ----- eigene Adressen im WLAN (IPv4, ohne 127.x) -----
struct Iface { std::string ip; uint32_t bcast = 0; };  // bcast in Netzreihenfolge, 0 = keine
inline std::vector<Iface> localIfaces() {
    std::vector<Iface> v;
    ifaddrs* ifs = nullptr;
    if (getifaddrs(&ifs) != 0) return v;
    for (ifaddrs* i = ifs; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        char buf[INET_ADDRSTRLEN] = {};
        const auto* sa = reinterpret_cast<const sockaddr_in*>(i->ifa_addr);
        inet_ntop(AF_INET, &sa->sin_addr, buf, sizeof buf);
        Iface f; f.ip = buf;
        if ((i->ifa_flags & IFF_BROADCAST) && i->ifa_broadaddr) f.bcast = reinterpret_cast<const sockaddr_in*>(i->ifa_broadaddr)->sin_addr.s_addr;
        // WLAN zuerst (wlan0), Mobilfunk (rmnet) ans Ende
        const bool wlan = i->ifa_name && std::strncmp(i->ifa_name, "wlan", 4) == 0;
        if (wlan) v.insert(v.begin(), f); else v.push_back(f);
    }
    freeifaddrs(ifs);
    return v;
}
inline std::string localIp() { const auto v = localIfaces(); return v.empty() ? std::string() : v.front().ip; }

// ----- Ankündigung im WLAN: "DVH1", Protokoll, Spielversion, Name des Gastgebers, Name der Welt, Spielerzahl -----
struct Beacon {
    int fd = -1;
    ~Beacon() { close(); }
    void close() { if (fd >= 0) { ::close(fd); fd = -1; } }
    bool open() {
        close();
        fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (fd < 0) return false;
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
        setNonBlocking(fd);
        return true;
    }
    void announce(const std::string& version, const std::string& host, const std::string& world, int players, uint16_t port = UDP_PORT) {
        if (fd < 0 && !open()) return;
        Out o;
        o.bytes("DVH1", 4); o.u32(PROTO); o.str(version); o.str(host); o.str(world); o.u8(uint8_t(players)); o.u16(TCP_PORT);
        auto to = [&](uint32_t addr) {
            sockaddr_in a{};
            a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = addr;
            sendto(fd, o.b.data(), o.b.size(), 0, reinterpret_cast<sockaddr*>(&a), sizeof a);
        };
        to(htonl(INADDR_BROADCAST));
        for (const Iface& f : localIfaces()) if (f.bcast) to(f.bcast);
        to(htonl(INADDR_LOOPBACK));  // auch auf demselben Gerät zu finden (Prüfungen)
    }
};
struct Found { std::string ip, version, host, world; int players = 0; uint16_t port = TCP_PORT; double seen = 0.0; };
struct Scanner {
    int fd = -1;
    ~Scanner() { close(); }
    void close() { if (fd >= 0) { ::close(fd); fd = -1; } }
    bool open(uint16_t port = UDP_PORT) {
        close();
        fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (fd < 0) return false;
        int one = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
#ifdef SO_REUSEPORT
        setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &one, sizeof one);
#endif
        setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof one);
        sockaddr_in a{};
        a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_ANY);
        if (bind(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) { close(); return false; }
        setNonBlocking(fd);
        return true;
    }
    // neue Ankündigungen in die Liste (gleiche Adresse: aktualisiert); nach 4 s ohne Ankündigung fällt ein Spiel heraus
    void poll(std::vector<Found>& list, double t) {
        if (fd >= 0) {
            uint8_t buf[1024];
            for (int guard = 0; guard < 64; ++guard) {
                sockaddr_in a{}; socklen_t len = sizeof a;
                const ssize_t r = recvfrom(fd, buf, sizeof buf, 0, reinterpret_cast<sockaddr*>(&a), &len);
                if (r <= 0) break;
                std::vector<uint8_t> v(buf, buf + r);
                In in(v);
                char tag[4];
                if (!in.bytes(tag, 4) || std::memcmp(tag, "DVH1", 4) != 0) continue;
                Found f;
                if (in.u32() != PROTO) continue;
                f.version = in.str(); f.host = in.str(); f.world = in.str(); f.players = in.u8(); f.port = in.u16();
                if (!in.ok) continue;
                char ip[INET_ADDRSTRLEN] = {};
                inet_ntop(AF_INET, &a.sin_addr, ip, sizeof ip);
                f.ip = ip; f.seen = t;
                if (f.ip.rfind("127.", 0) == 0) { const std::string own = localIp(); if (!own.empty()) f.ip = own; }
                bool upd = false;
                for (Found& o : list) if (o.ip == f.ip && o.port == f.port) { o = f; upd = true; }
                if (!upd) list.push_back(f);
            }
        }
        for (size_t i = 0; i < list.size();) { if (t - list[i].seen > 4.0) list.erase(list.begin() + long(i)); else ++i; }
    }
};

inline bool validIp(const std::string& s) { in_addr a; return inet_pton(AF_INET, s.c_str(), &a) == 1; }

}  // namespace net
