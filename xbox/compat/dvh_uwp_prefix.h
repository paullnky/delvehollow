#pragma once
// Wird vor jeder Spieldatei eingebunden (/FI). Ergänzt die POSIX-Kleinigkeiten, die MSVC nicht hat. Kein windows.h.
#include <cstdint>
#include <ctime>
#include <cmath>

typedef intptr_t ssize_t;
#if !defined(__MINGW32__)  // (nur für die Prüfung mit MinGW-Headern; MSVC hat kein pid_t)
typedef int pid_t;
#endif
typedef unsigned int useconds_t;

#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif
int clock_gettime(int clk, struct timespec* ts);  // UwpPlatform.cpp (QueryPerformanceCounter)

inline struct tm* localtime_r(const time_t* t, struct tm* out) { return localtime_s(out, t) == 0 ? out : nullptr; }
