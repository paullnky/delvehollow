// Xbox: netsys (core/NetSys.h) mit Winsock. Verhält sich wie NetSysPosix.h auf Android: nicht blockierend, IPv4.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <cstring>
#include <mutex>

#include "NetSys.h"

namespace netsys {
namespace {
void startup() {
    static std::once_flag once;
    std::call_once(once, [] { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); });
}
SOCKET S(sock s) { return SOCKET(s); }
long result(int r) {
    if (r >= 0) return long(r);
    const int e = WSAGetLastError();
    if (e == WSAEWOULDBLOCK) return WOULD_BLOCK;
    if (e == WSAEINTR) return INTERRUPTED;
    return -1;
}
sockaddr_in addr4(uint32_t addr, uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = addr;
    return a;
}
}  // namespace

sock tcp() { startup(); const SOCKET s = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); return s == INVALID_SOCKET ? BAD : sock(s); }
sock udp() { startup(); const SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); return s == INVALID_SOCKET ? BAD : sock(s); }
void close(sock s) { ::closesocket(S(s)); }
bool nonBlocking(sock s) { u_long one = 1; return ::ioctlsocket(S(s), FIONBIO, &one) == 0; }
void tcpOptions(sock s) { BOOL one = TRUE; ::setsockopt(S(s), IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&one), sizeof one); }
void reuseAddr(sock s) { BOOL one = TRUE; ::setsockopt(S(s), SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&one), sizeof one); }
void reusePort(sock) {}  // unter Windows deckt SO_REUSEADDR das ab
void broadcast(sock s) { BOOL one = TRUE; ::setsockopt(S(s), SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&one), sizeof one); }
bool bindAny(sock s, uint16_t port) { const sockaddr_in a = addr4(htonl(INADDR_ANY), port); return ::bind(S(s), reinterpret_cast<const sockaddr*>(&a), sizeof a) == 0; }
bool listen(sock s, int backlog) { return ::listen(S(s), backlog) == 0; }
sock accept(sock s) {
    sockaddr_in a{}; int len = sizeof a;
    const SOCKET r = ::accept(S(s), reinterpret_cast<sockaddr*>(&a), &len);
    return r == INVALID_SOCKET ? BAD : sock(r);
}
int connect4(sock s, uint32_t addr, uint16_t port) {
    const sockaddr_in a = addr4(addr, port);
    if (::connect(S(s), reinterpret_cast<const sockaddr*>(&a), sizeof a) == 0) return 0;
    const int e = WSAGetLastError();
    return (e == WSAEWOULDBLOCK || e == WSAEINPROGRESS) ? 1 : -1;
}
int connectDone(sock s) {
    fd_set w, x; FD_ZERO(&w); FD_ZERO(&x); FD_SET(S(s), &w); FD_SET(S(s), &x);
    timeval tv{0, 0};
    if (::select(0, nullptr, &w, &x, &tv) <= 0) return 0;
    if (FD_ISSET(S(s), &x)) return -1;  // Windows meldet einen gescheiterten Aufbau über die Ausnahme-Menge
    int err = 0; int len = sizeof err;
    ::getsockopt(S(s), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len);
    return err != 0 ? -1 : 1;
}
long send(sock s, const void* p, size_t n) { return result(::send(S(s), static_cast<const char*>(p), int(n), 0)); }
long recv(sock s, void* p, size_t n) { return result(::recv(S(s), static_cast<char*>(p), int(n), 0)); }
void sendTo(sock s, const void* p, size_t n, uint32_t addr, uint16_t port) {
    const sockaddr_in a = addr4(addr, port);
    ::sendto(S(s), static_cast<const char*>(p), int(n), 0, reinterpret_cast<const sockaddr*>(&a), sizeof a);
}
long recvFrom(sock s, void* p, size_t n, uint32_t& addr) {
    sockaddr_in a{}; int len = sizeof a;
    const long r = result(::recvfrom(S(s), static_cast<char*>(p), int(n), 0, reinterpret_cast<sockaddr*>(&a), &len));
    addr = a.sin_addr.s_addr;
    return r;
}
bool parseIp(const std::string& ip, uint32_t& addr) {
    in_addr a{};
    if (::inet_pton(AF_INET, ip.c_str(), &a) != 1) return false;
    addr = a.s_addr;
    return true;
}
std::string ipStr(uint32_t addr) {
    in_addr a{}; a.s_addr = addr;
    char buf[INET_ADDRSTRLEN] = {};
    ::inet_ntop(AF_INET, &a, buf, sizeof buf);
    return buf;
}
// Eigene Adresse: ein UDP-Socket wird (ohne zu senden) mit einer Adresse außerhalb "verbunden"; das System wählt dabei die
// Schnittstelle, über die es ins Netz geht. Rundruf: das übliche Heimnetz /24 (dazu sendet Net.h immer auch an 255.255.255.255).
std::vector<Iface> ifaces() {
    std::vector<Iface> v;
    const sock s = udp();
    if (s == BAD) return v;
    const sockaddr_in to = addr4(0x08080808u, 53);  // 8.8.8.8 (gleich in beiden Byte-Reihenfolgen)
    if (::connect(S(s), reinterpret_cast<const sockaddr*>(&to), sizeof to) == 0) {
        sockaddr_in me{}; int len = sizeof me;
        if (::getsockname(S(s), reinterpret_cast<sockaddr*>(&me), &len) == 0 && me.sin_addr.s_addr != 0) {
            const uint32_t a = me.sin_addr.s_addr;
            if ((a & 0xFFu) != 127u) {
                Iface f;
                f.ip = ipStr(a);
                f.bcast = (a & 0x00FFFFFFu) | 0xFF000000u;  // x.y.z.255 (Netzreihenfolge im Speicher)
                v.push_back(f);
            }
        }
    }
    close(s);
    return v;
}

}  // namespace netsys
