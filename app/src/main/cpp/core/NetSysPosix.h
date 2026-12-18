#pragma once
// ab 2.17: netsys auf Android (und in den Prüfungen unter Linux): die üblichen Sockets, verhält sich wie Net.h bis 2.16
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>

namespace netsys {

inline sock tcp() { return ::socket(AF_INET, SOCK_STREAM, 0); }
inline sock udp() { return ::socket(AF_INET, SOCK_DGRAM, 0); }
inline void close(sock s) { ::close(s); }
inline bool nonBlocking(sock s) {
    const int fl = fcntl(s, F_GETFL, 0);
    return fl >= 0 && fcntl(s, F_SETFL, fl | O_NONBLOCK) == 0;
}
inline void tcpOptions(sock s) {
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
#ifdef SO_NOSIGPIPE
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
}
inline void reuseAddr(sock s) { int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); }
inline void reusePort(sock s) {
#ifdef SO_REUSEPORT
    int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEPORT, &one, sizeof one);
#else
    (void)s;
#endif
}
inline void broadcast(sock s) { int one = 1; setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof one); }
inline bool bindAny(sock s, uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_ANY);
    return ::bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0;
}
inline bool listen(sock s, int backlog) { return ::listen(s, backlog) == 0; }
inline sock accept(sock s) { sockaddr_in a{}; socklen_t len = sizeof a; return ::accept(s, reinterpret_cast<sockaddr*>(&a), &len); }
inline int connect4(sock s, uint32_t addr, uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = addr;
    if (::connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0) return 0;
    return errno == EINPROGRESS ? 1 : -1;
}
inline int connectDone(sock s) {
    fd_set w; FD_ZERO(&w); FD_SET(s, &w);
    timeval tv{0, 0};
    if (select(s + 1, nullptr, &w, nullptr, &tv) <= 0) return 0;
    int err = 0; socklen_t len = sizeof err;
    getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len);
    return err != 0 ? -1 : 1;
}
inline long sysResult(ssize_t r) {
    if (r >= 0) return long(r);
    if (errno == EAGAIN || errno == EWOULDBLOCK) return WOULD_BLOCK;
    if (errno == EINTR) return INTERRUPTED;
    return -1;
}
inline long send(sock s, const void* p, size_t n) {
#ifdef MSG_NOSIGNAL
    return sysResult(::send(s, p, n, MSG_NOSIGNAL));
#else
    return sysResult(::send(s, p, n, 0));
#endif
}
inline long recv(sock s, void* p, size_t n) { return sysResult(::recv(s, p, n, 0)); }
inline void sendTo(sock s, const void* p, size_t n, uint32_t addr, uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = addr;
    ::sendto(s, p, n, 0, reinterpret_cast<sockaddr*>(&a), sizeof a);
}
inline long recvFrom(sock s, void* p, size_t n, uint32_t& addr) {
    sockaddr_in a{}; socklen_t len = sizeof a;
    const long r = sysResult(::recvfrom(s, p, n, 0, reinterpret_cast<sockaddr*>(&a), &len));
    addr = a.sin_addr.s_addr;
    return r;
}
inline bool parseIp(const std::string& ip, uint32_t& addr) {
    in_addr a{};
    if (inet_pton(AF_INET, ip.c_str(), &a) != 1) return false;
    addr = a.s_addr;
    return true;
}
inline std::string ipStr(uint32_t addr) {
    in_addr a{}; a.s_addr = addr;
    char buf[INET_ADDRSTRLEN] = {};
    inet_ntop(AF_INET, &a, buf, sizeof buf);
    return buf;
}
inline std::vector<Iface> ifaces() {
    std::vector<Iface> v;
    ifaddrs* ifs = nullptr;
    if (getifaddrs(&ifs) != 0) return v;
    for (ifaddrs* i = ifs; i; i = i->ifa_next) {
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
        Iface f;
        f.ip = ipStr(reinterpret_cast<const sockaddr_in*>(i->ifa_addr)->sin_addr.s_addr);
        if ((i->ifa_flags & IFF_BROADCAST) && i->ifa_broadaddr) f.bcast = reinterpret_cast<const sockaddr_in*>(i->ifa_broadaddr)->sin_addr.s_addr;
        // WLAN zuerst (wlan0), Mobilfunk (rmnet) ans Ende
        const bool wlan = i->ifa_name && std::strncmp(i->ifa_name, "wlan", 4) == 0;
        if (wlan) v.insert(v.begin(), f); else v.push_back(f);
    }
    freeifaddrs(ifs);
    return v;
}

}  // namespace netsys
