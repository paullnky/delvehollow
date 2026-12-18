#pragma once
// ab 2.17: die Netzwerk-Aufrufe des Betriebssystems hinter einer kleinen Schicht, damit Net.h auf Android (Sockets) und auf der
// Xbox (Winsock, xbox/src/NetWin.cpp) gleich arbeitet. Adressen immer IPv4 in Netzreihenfolge, Ports in Hostreihenfolge.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace netsys {

#if defined(DVH_UWP)
using sock = intptr_t;  // SOCKET; INVALID_SOCKET ist ~0 = -1
#else
using sock = int;
#endif
constexpr sock BAD = -1;
// Ergebnisse von send/recv/recvFrom außer der Anzahl Bytes (0 bei recv = Gegenseite hat geschlossen)
constexpr long WOULD_BLOCK = -2, INTERRUPTED = -3;

struct Iface { std::string ip; uint32_t bcast = 0; };  // bcast in Netzreihenfolge, 0 = keine

// 255.255.255.255 und 127.0.0.1 in Netzreihenfolge, so wie sie auf den Little-Endian-Geräten (ARM, x64) im Speicher stehen
constexpr uint32_t ADDR_BROADCAST = 0xFFFFFFFFu, ADDR_LOOPBACK = 0x0100007Fu;

sock tcp();
sock udp();
void close(sock s);
bool nonBlocking(sock s);
void tcpOptions(sock s);  // TCP_NODELAY, kein SIGPIPE
void reuseAddr(sock s);
void reusePort(sock s);   // wo es das gibt
void broadcast(sock s);
bool bindAny(sock s, uint16_t port);
bool listen(sock s, int backlog);
sock accept(sock s);
int connect4(sock s, uint32_t addr, uint16_t port);  // 0 verbunden, 1 läuft noch, -1 Fehler
int connectDone(sock s);                              // 1 verbunden, 0 noch nicht, -1 gescheitert
long send(sock s, const void* p, size_t n);
long recv(sock s, void* p, size_t n);
void sendTo(sock s, const void* p, size_t n, uint32_t addr, uint16_t port);
long recvFrom(sock s, void* p, size_t n, uint32_t& addr);
bool parseIp(const std::string& ip, uint32_t& addr);
std::string ipStr(uint32_t addr);
std::vector<Iface> ifaces();  // eigene IPv4-Adressen ohne 127.x, WLAN zuerst

}  // namespace netsys

#if !defined(DVH_UWP)
#include "NetSysPosix.h"
#endif
