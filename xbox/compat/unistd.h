#pragma once
// Xbox: die Teile von unistd.h, die das Spiel benutzt
#include <cstdint>
#include <cstdlib>   // _exit (beendet die App, wie auf Android)
int usleep(unsigned int us);  // UwpPlatform.cpp
long sysconf(int name);       // UwpPlatform.cpp
#ifndef _SC_PAGESIZE
#define _SC_PAGESIZE 30
#endif
