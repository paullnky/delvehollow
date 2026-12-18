#pragma once
// ab 2.17: Datei durch eine fertig geschriebene ersetzen (tmp -> path). Unter Android/Linux überschreibt rename() das Ziel in
// einem Schritt; unter Windows (Xbox) schlägt rename() fehl, wenn das Ziel schon da ist: dort zuerst das alte Ziel entfernen.
#include <cstdio>

inline bool replaceFile(const char* tmp, const char* path) {
    if (std::rename(tmp, path) == 0) return true;
#if defined(_WIN32)
    std::remove(path);
    return std::rename(tmp, path) == 0;
#else
    return false;
#endif
}
