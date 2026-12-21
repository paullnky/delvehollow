#pragma once
// Mac: ALooper_pollOnce verarbeitet die Ereignisse von macOS (Fenster, Maus, Tastatur), fragt den Controller ab und liefert
// Befehle und Eingaben an das Spiel (MacApp.mm)
struct ALooper;
int ALooper_pollOnce(int timeoutMillis, int* outFd, int* outEvents, void** outData);
