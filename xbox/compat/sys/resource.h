#pragma once
// Xbox: setpriority senkt die Priorität des aufrufenden Threads (Welt- und LOD-Threads), wie auf Android
#define PRIO_PROCESS 0
int setpriority(int which, int who, int prio);  // UwpPlatform.cpp
