#pragma once
// Mac: wird vor dem Spielcode eingebunden (-include, nur die Dateien des Spiels). macOS ist ein POSIX-System, es fehlt fast nichts;
// anders ist nur die Priorität einzelner Threads. Das Spiel senkt sie unter Android mit
//   setpriority(PRIO_PROCESS, pid_t(syscall(SYS_gettid)), nice)
// (Welt- und LOD-Threads). Unter macOS würde derselbe Aufruf das ganze Programm treffen oder scheitern, und syscall() gilt
// dort als veraltet. Deshalb gehen beide Namen im Spielcode an die Gegenstücke aus MacPlatform.cpp, die nur den aufrufenden
// Thread einordnen (Dienstgüteklasse von macOS).
#include <sys/types.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>

int dvhMacSetPriority(int which, int who, int prio);  // MacPlatform.cpp
inline long dvhMacSyscall(long, ...) { return 0; }    // (SYS_gettid: die Nummer wird nicht gebraucht)
#define setpriority(which, who, prio) dvhMacSetPriority((which), int(who), (prio))
#define syscall dvhMacSyscall
