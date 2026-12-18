#pragma once
// Xbox: ALooper_pollOnce verarbeitet die Fenster-Ereignisse, fragt den Controller ab und liefert Befehle/Eingaben (UwpApp.cpp)
struct ALooper;
int ALooper_pollOnce(int timeoutMillis, int* outFd, int* outEvents, void** outData);
